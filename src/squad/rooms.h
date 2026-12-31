#pragma once
// A short code in place of a long invite. The code never leaves the two Macs:
// a slow hash turns it into the room's name and into the key that seals the
// notes. A note says where a player can be reached and holds a single-use pass.
#include "link.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
namespace squad {
struct Note {
 Ticket pass{};
 Address at[6]{};int count=0;
 void add(const Address& a){
  if(!a.valid()||count>=6)return;
  for(int i=0;i<count;i++)if(at[i]==a)return;
  at[count++]=a;
 }
 bool operator==(const Note& b)const{
  if(count!=b.count||pass!=b.pass)return false;
  for(int i=0;i<count;i++)if(!(at[i]==b.at[i]))return false;
  return true;
 }
};
struct RoomKeys{std::string name;Key seal{};};
constexpr char codeLetters[]="23456789ABCDEFGHJKMNPQRSTUVWXYZ"; // none that look alike
constexpr int codeLength=6;
inline std::string newCode(){
 std::string s;for(int i=0;i<codeLength;i++)s+=codeLetters[randombytes_uniform(sizeof codeLetters-1)];
 return s;
}
inline std::string cleanCode(const std::string& s){ // however it was typed or copied
 std::string out;
 for(unsigned char c:s){c=(unsigned char)toupper(c);if(c&&strchr(codeLetters,c)&&out.size()<codeLength)out+=char(c);}
 return out;
}
// Text that is a room code and nothing else, so that joining can fill itself in.
inline std::string codeIn(const std::string& s){
 std::string out;
 for(unsigned char c:s){
  if(isspace(c)||c=='-')continue;
  c=(unsigned char)toupper(c);if(!c||!strchr(codeLetters,c)||out.size()>=codeLength)return {};
  out+=char(c);
 }
 return out.size()==codeLength?out:std::string();
}
inline std::string shownCode(const std::string& s){return s.size()>3?s.substr(0,3)+"-"+s.substr(3):s;}
inline RoomKeys deriveRoom(const std::string& code){
 static const Byte salt[crypto_pwhash_SALTBYTES]={'v','e','y','r','a',' ','r','o','o','m','s',' ','0','0','1','.'};
 Byte raw[48];RoomKeys k;
 if(sodium_init()<0||crypto_pwhash(raw,sizeof raw,code.data(),code.size(),salt,crypto_pwhash_OPSLIMIT_INTERACTIVE,
    crypto_pwhash_MEMLIMIT_INTERACTIVE,crypto_pwhash_ALG_ARGON2ID13))return k;
 char hex[33];sodium_bin2hex(hex,sizeof hex,raw,16);k.name=hex;memcpy(k.seal.data(),raw+16,32);
 sodium_memzero(raw,sizeof raw);return k;
}
inline std::string sealNote(const Note& n,const Key& key){
 Byte plain[2+16+6*18];int at=0;plain[at++]=1;plain[at++]=Byte(n.count);
 memcpy(plain+at,n.pass.data(),16);at+=16;
 for(int i=0;i<n.count;i++){memcpy(plain+at,&n.at[i].addr.sin6_addr,16);memcpy(plain+at+16,&n.at[i].addr.sin6_port,2);at+=18;}
 std::string out(crypto_secretbox_NONCEBYTES+crypto_secretbox_MACBYTES+at,0);auto* p=(Byte*)&out[0];
 randombytes_buf(p,crypto_secretbox_NONCEBYTES);
 crypto_secretbox_easy(p+crypto_secretbox_NONCEBYTES,plain,at,p,key.data());return out;
}
inline bool openNote(const std::string& s,const Key& key,Note& n){
 constexpr size_t extra=crypto_secretbox_NONCEBYTES+crypto_secretbox_MACBYTES;
 Byte plain[2+16+6*18];n=Note{};
 if(s.size()<extra+18||s.size()>extra+sizeof plain)return false;
 auto* p=(const Byte*)s.data();size_t size=s.size()-extra;
 if(crypto_secretbox_open_easy(plain,p+crypto_secretbox_NONCEBYTES,s.size()-crypto_secretbox_NONCEBYTES,p,key.data()))return false;
 if(plain[0]!=1||plain[1]>6||size!=size_t(18+18*plain[1]))return false;
 memcpy(n.pass.data(),plain+2,16);
 for(int i=0;i<plain[1];i++){Address a;memcpy(&a.addr.sin6_addr,plain+18+18*i,16);memcpy(&a.addr.sin6_port,plain+34+18*i,2);n.add(a);}
 return n.count>0;
}
// What the platform's web code reports. It answers on threads of its own.
struct RoomNews{enum Kind{Opened,Dropped,Told}kind;int status=0;std::string body;unsigned visit=0;};
struct RoomInbox{
 std::mutex guard;std::vector<RoomNews> list;
 void put(RoomNews n){std::lock_guard<std::mutex> l(guard);if(list.size()<64)list.push_back(std::move(n));}
 std::vector<RoomNews> take(){std::lock_guard<std::mutex> l(guard);auto out=std::move(list);list.clear();return out;}
};
static RoomInbox roomInbox;
struct RoomLine{
 void (*host)(const std::string& name,const std::string& owner,unsigned visit)=nullptr;
 void (*tell)(const std::string& note)=nullptr;
 void (*ask)(const std::string& name,const std::string& note,unsigned visit)=nullptr;
 void (*hush)()=nullptr;
};
static RoomLine roomLine;
struct Room {
 enum State{None,Naming,Opening,Open,Looking,Meeting,Failed}state=None;
 std::string code;const char* problem=nullptr;bool hosting=false;
 struct Derived{RoomKeys keys;std::atomic<bool> done{false};};
 std::shared_ptr<Derived> working;RoomKeys keys;
 std::string owner;Note told{};unsigned visit=0;double since=0,retryAt=0,readyAt=0;int tries=0;
 bool active()const{return state!=None&&state!=Failed;}
 void derive(){
  working=std::make_shared<Derived>();state=Naming;
  std::thread([w=working,c=code]{w->keys=deriveRoom(c);w->done=true;}).detach();
 }
 void begin(bool host,const std::string& c,double now){
  stop();hosting=host;code=host?newCode():c;since=now;tries=0;problem=nullptr;
  if(host){Byte b[16];randombytes_buf(b,16);char hex[33];sodium_bin2hex(hex,sizeof hex,b,16);owner=hex;}
  derive();
 }
 void stop(){
  if(roomLine.hush)roomLine.hush();
  ++visit;state=None;working.reset();sodium_memzero(keys.seal.data(),32);keys=RoomKeys();told=Note{};code.clear();owner.clear();problem=nullptr;readyAt=retryAt=0;
 }
 void fail(const char* why){auto c=code;stop();code=c;state=Failed;problem=why;}
 static const char* reason(int status){
  switch(status){
  case 404:return "No game with that code. Check it with your host.";
  case 409:return "Different versions. Everyone needs the newest Veyra.";
  case 429:return "Too many tries. Wait a minute, then try again.";
  default:return "Cannot reach the room service. Check your internet.";
  }
 }
 // here: where this Mac can be reached so far. settled: nothing more is expected soon.
 void poll(Link& link,const Note& here,bool settled,double now){
  if(!active())return;
  if(state==Naming){
   if(!working||!working->done)return;
   keys=working->keys;working.reset();
   if(keys.name.empty()){fail("Could not prepare the room.");return;}
   state=hosting?Opening:Looking;retryAt=now;readyAt=now+2.5;
  }
  for(auto& n:roomInbox.take()){
   if(n.visit!=visit)continue;
   if(hosting){
    if(n.kind==RoomNews::Opened){state=Open;tries=0;told=Note{};problem=nullptr;}
    else if(n.kind==RoomNews::Dropped){
     if(n.status==409&&state!=Open&&!told.count&&tries<3){int t=tries+1;++visit;code=newCode();derive();tries=t;return;} // somebody has that code
     state=Opening;++tries;retryAt=now+std::min(30.,1.5*(1<<std::min(tries,5)));
     problem=tries>1?reason(n.status):nullptr;
    }else{
     Note guest;if(!openNote(n.body,keys.seal,guest))continue;
     for(int i=0;i<guest.count;i++)link.dial(Invite{guest.at[i],guest.pass,true,false},true);
    }
   }else if(state==Looking&&n.kind==RoomNews::Told){
    Note host;
    if(n.status==200&&openNote(n.body,keys.seal,host)){link.meet(host.pass,host.at,host.count);state=Meeting;}
    else if((n.status==404&&tries<2)||(n.status!=404&&n.status!=409&&n.status!=429&&tries<3)){++tries;retryAt=now+1.2;}
    else{fail(reason(n.status));return;}
   }
  }
  if(hosting){
   if(state==Opening&&retryAt&&now>=retryAt){retryAt=0;++visit;if(roomLine.host)roomLine.host(keys.name,owner,visit);else fail(reason(0));}
   if(state==Open&&here.count&&!(here==told)){told=here;if(roomLine.tell)roomLine.tell(sealNote(here,keys.seal));}
  }else if(state==Looking&&retryAt&&now>=retryAt&&(settled||now>=readyAt)){
   retryAt=0;++visit;if(roomLine.ask)roomLine.ask(keys.name,sealNote(here,keys.seal),visit);else fail(reason(0));
  }
 }
};
}
