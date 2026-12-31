#pragma once
// Direct, ephemeral, host-owned UDP room. No directory, discovery service or relay.
// All wire integers are little endian (the shipped client is arm64 macOS).
#include <sodium.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <ifaddrs.h>
#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <array>
#include <string>
#include <cstring>
#include <chrono>
#include <type_traits>
#include <cmath>

namespace squad {
using Byte=unsigned char;
using Key=std::array<Byte,32>;
using Ticket=std::array<Byte,16>;
inline double seconds(){
 using namespace std::chrono;
 return duration<double>(steady_clock::now().time_since_epoch()).count();
}
struct Address {
 sockaddr_in6 addr{};
 Address(){addr.sin6_len=sizeof addr;addr.sin6_family=AF_INET6;}
 void ip4(uint32_t be){
  addr.sin6_addr={};auto a=addr.sin6_addr.s6_addr;
  a[10]=a[11]=255;memcpy(a+12,&be,4);
 }
 uint32_t v4()const{uint32_t x;memcpy(&x,addr.sin6_addr.s6_addr+12,4);return ntohl(x);}
 bool local()const{
  if(!IN6_IS_ADDR_V4MAPPED(&addr.sin6_addr))return !global6();
  auto x=v4();return (x>>24)==10||(x>>24)==127||(x>>20)==0xac1||(x>>16)==0xc0a8||
    (x>>22)==0x191||(x>>16)==0xa9fe;
 }
 bool global6()const{return (addr.sin6_addr.s6_addr[0]&0xe0)==0x20;}
 bool valid()const{
  if(!addr.sin6_port)return false;
  if(IN6_IS_ADDR_V4MAPPED(&addr.sin6_addr))return (v4()>>24)>0&&(v4()>>24)<224;
  return global6()||IN6_IS_ADDR_LOOPBACK(&addr.sin6_addr);
 }
 bool operator==(const Address& b)const{
  return addr.sin6_port==b.addr.sin6_port&&IN6_ARE_ADDR_EQUAL(&addr.sin6_addr,&b.addr.sin6_addr);
 }
};
inline Address interfaceAddress(bool ipv6){
 Address a; ifaddrs *list=nullptr;if(getifaddrs(&list))return a;
 int best=-1;
 for(auto p=list;p;p=p->ifa_next){
  if(!p->ifa_addr||!(p->ifa_flags&IFF_UP)||(p->ifa_flags&(IFF_LOOPBACK|IFF_POINTOPOINT)))continue;
  Address b;
  if(ipv6&&p->ifa_addr->sa_family==AF_INET6){
   b.addr.sin6_addr=((sockaddr_in6*)p->ifa_addr)->sin6_addr;
   if(!b.global6())continue;
  }else if(!ipv6&&p->ifa_addr->sa_family==AF_INET){
   b.ip4(((sockaddr_in*)p->ifa_addr)->sin_addr.s_addr);
   if((b.v4()>>16)==0xa9fe)continue;
  }else continue;
  int rank=!strcmp(p->ifa_name,"en0")?3:!strncmp(p->ifa_name,"en",2)?2:1;
  if(rank>best){best=rank;a=b;}
 }
 freeifaddrs(list);return a;
}
struct Invite {
 Address target;
 Ticket pass{};
 bool reverse=false;
 std::string encode() const{
  if(!target.valid())return {};
  Byte raw[34];bool four=IN6_IS_ADDR_V4MAPPED(&target.addr.sin6_addr);
  memcpy(raw,pass.data(),16);memcpy(raw+16,&target.addr.sin6_port,2);
  memcpy(raw+18,target.addr.sin6_addr.s6_addr+(four?12:0),four?4:16);
  char out[60];sodium_bin2base64(out,sizeof out,raw,four?22:34,sodium_base64_VARIANT_URLSAFE_NO_PADDING);
  return std::string(reverse?"VG6-":"VS6-")+out;
 }
 bool decode(const std::string& s){
  reverse=s.compare(0,4,"VG6-")==0;
  if((s.size()!=34&&s.size()!=50)||(!reverse&&s.compare(0,4,"VS6-")))return false;
  Byte raw[34];size_t n;
  if(sodium_base642bin(raw,sizeof raw,s.data()+4,s.size()-4,nullptr,&n,nullptr,sodium_base64_VARIANT_URLSAFE_NO_PADDING)||!(n==22||n==34))return false;
  memcpy(pass.data(),raw,16);memcpy(&target.addr.sin6_port,raw+16,2);
  if(n==22){uint32_t x;memcpy(&x,raw+18,4);target.ip4(x);}
  else memcpy(target.addr.sin6_addr.s6_addr,raw+18,16);
  return target.valid()&&encode()==s;
 }
};
enum Type:Byte {Hello=1, Welcome, Full, Ping, Bye, Input, Scene, Crowd, Voice, Effects, Knock};
constexpr int payload=1100;
struct Message {
 uint64_t seq;
 Byte kind;
 Byte data[payload];
 template<class T> bool read(T& x,int n)const{
  static_assert(std::is_trivially_copyable<T>::value);
  if(n!=sizeof x)return false;memcpy(&x,data,n);return true;
 }
};
struct Packet {
 Byte nonce[crypto_secretbox_NONCEBYTES],cipher[crypto_secretbox_MACBYTES+9+payload];
 static constexpr int overhead=crypto_secretbox_NONCEBYTES+crypto_secretbox_MACBYTES+9;
};
static_assert(offsetof(Message,data)==9);
struct Peer {
 Address addr;
 Key rx{},tx{},pub{},remote{};
 bool used=false,live=false;
 double last=0,pulse=0,quotaAt=0;
 int quota=0;
 uint64_t sent=0,top=0,mask=0;
 bool fresh(uint64_t seq){
  if(!seq)return false;
  if(seq>top){uint64_t d=seq-top;mask=d>=64?0:mask<<d;top=seq;}
  if(top-seq>=64)return false;
  uint64_t bit=uint64_t(1)<<(top-seq);
  if(mask&bit)return false;mask|=bit;return true;
 }
};
struct WelcomeBody{Key guest,host;Byte slot;};
struct Link {
 int fd=-1,slot=-1;
 bool server=false,lanOnly=false,waiting=false;
 // A reachable guest can ask the host to send first. Slot zero still runs the game.
 struct Call { Address to;Key key{};double until=0,next=0; } calls[3];
 bool dialFailed=false;
 uint16_t port=0;
 Peer peers[4]{};
 Key entry{},secret{};
 Ticket ticket{};
 double opened=0,helloAt=0;
 const char* error=nullptr;
 Link()=default;
 Link(const Link&)=delete;
 ~Link(){stop();}
 bool live()const{return fd>=0&&slot>=0;}
 void send(const Address& to,const Key& key,Type kind,uint64_t seq,const void* data,int n){
  if(fd<0||n<0||n>payload)return;
  Message m;m.seq=seq;m.kind=kind;if(n)memcpy(m.data,data,n);
  Packet p;randombytes_buf(p.nonce,sizeof p.nonce);
  crypto_secretbox_easy(p.cipher,(Byte*)&m,9+n,p.nonce,key.data());
  sendto(fd,&p,Packet::overhead+n,0,(const sockaddr*)&to.addr,sizeof to.addr);
 }
 void sendTo(int i,Type kind,const void* data=nullptr,int n=0){
  auto& p=peers[i];if(p.used)send(p.addr,p.tx,kind,++p.sent,data,n);
 }
 template<class T>void put(int i,Type kind,const T& d){
  static_assert(sizeof d<=payload&&std::is_trivially_copyable<T>::value);
  sendTo(i,kind,&d,sizeof d);
 }
 void stop(const char* why=nullptr){
  if(fd>=0){for(int i=0;i<4;i++)if(peers[i].live)sendTo(i,Bye);close(fd);}
  for(auto& p:peers){sodium_memzero(&p,sizeof p);p=Peer();}
  sodium_memzero(secret.data(),secret.size());sodium_memzero(entry.data(),entry.size());
  sodium_memzero(ticket.data(),ticket.size());fd=slot=-1;error=why;port=0;server=waiting=dialFailed=false;
  for(auto& c:calls)c=Call{};
 }
 bool open(const Invite* join=nullptr,bool local=false){
  stop();if(join&&join->reverse){error="Choose Host online to accept a friend code.";return false;}
  if(sodium_init()<0){error="Network encryption unavailable";return false;}
  fd=socket(AF_INET6,SOCK_DGRAM,0);int dual=0,buf=512*1024;
  Address bindTo;
  socklen_t len=sizeof bindTo.addr;
  if(fd<0||setsockopt(fd,IPPROTO_IPV6,IPV6_V6ONLY,&dual,sizeof dual)||
    fcntl(fd,F_SETFL,O_NONBLOCK)<0||::bind(fd,(sockaddr*)&bindTo.addr,len)||
    getsockname(fd,(sockaddr*)&bindTo.addr,&len)){
    stop("Could not start the game socket");return false;
  }
  setsockopt(fd,SOL_SOCKET,SO_RCVBUF,&buf,sizeof buf);
  port=bindTo.addr.sin6_port;opened=seconds();helloAt=0;server=!join;lanOnly=local;
  if(join){
   ticket=join->pass;auto& p=peers[0];p.addr=join->target;p.used=true;
   crypto_kx_keypair(p.pub.data(),secret.data());
  }else{randombytes_buf(ticket.data(),ticket.size());slot=0;}
  crypto_generichash(entry.data(),entry.size(),ticket.data(),ticket.size(),nullptr,0);
  return true;
 }
 bool waitForHost(){
  if(!open())return false;
  server=false;waiting=true;slot=-1;
  crypto_kx_keypair(peers[0].pub.data(),secret.data());
  return true;
 }
 bool dial(const Invite& invite){
  if(!invite.reverse||!server||lanOnly||!invite.target.valid())return false;
  double now=seconds();
  for(auto& p:peers)if(p.used&&p.addr==invite.target)return false;
  Call* selected=nullptr;
  for(auto& c:calls){
   if(c.to==invite.target){selected=&c;break;}
   if(c.until<=now)selected=&c;
  }
  if(!selected)return false;
  auto& c=*selected;c.to=invite.target;c.next=0;c.until=now+12;dialFailed=false;
  crypto_generichash(c.key.data(),c.key.size(),invite.pass.data(),invite.pass.size(),nullptr,0);
  return true;
 }
 std::string code(Address addr)const{
  if(!server&&!waiting)return {};if(!addr.addr.sin6_port)addr.addr.sin6_port=port;
  return Invite{addr,ticket,waiting}.encode();
 }
 void accept(const Address& from,const Key& guest,double now){
  int free=0;
  for(int i=3;i>=1;i--){
   auto& p=peers[i];if(!p.used)free=i;
   else if(p.addr==from){
    if(p.remote!=guest||p.live)return;free=i;break;
   }
  }
  if(!free){send(from,entry,Full,0,guest.data(),32);return;}
  auto& p=peers[free];
  if(!p.used){
   Key sk;crypto_kx_keypair(p.pub.data(),sk.data());
   int err=crypto_kx_server_session_keys(p.rx.data(),p.tx.data(),p.pub.data(),sk.data(),guest.data());
   sodium_memzero(sk.data(),sk.size());if(err)return;
   p.addr=from;p.used=true;p.last=now;p.remote=guest;
  }
  WelcomeBody w{guest,p.pub,(Byte)free};send(from,entry,Welcome,0,&w,sizeof w);
 }
 template<class Handler>void pump(Handler handle){
  if(fd<0)return;
  double now=seconds();
  if(server)for(auto& c:calls)if(c.until){
   if(now>=c.until){c=Call{};dialFailed=true;continue;}
   if(now>=c.next){send(c.to,c.key,Knock,0,ticket.data(),ticket.size());c.next=now+.4;}
  }
  if(!waiting&&slot<0&&now>=helloAt){
   helloAt=now+.4;auto& p=peers[0];send(p.addr,entry,Hello,0,p.pub.data(),32);
  }
  for(int k=0;k<384;k++){
   Packet packet;Address from;socklen_t len=sizeof from.addr;
   auto count=recvfrom(fd,&packet,sizeof packet,0,(sockaddr*)&from.addr,&len);
   if(count<0)break;
   if(count<Packet::overhead||(lanOnly&&!from.local()))continue;
   int n=int(count)-Packet::overhead,i=0;
   if(server){for(i=1;i<4;i++)if(peers[i].used&&peers[i].addr==from)break;}
   else if(!waiting&&!(peers[0].addr==from))continue;
   auto& p=peers[i%4];Message msg;
   auto unlock=[&](const Key& key){return !crypto_secretbox_open_easy((Byte*)&msg,packet.cipher,n+9+crypto_secretbox_MACBYTES,packet.nonce,key.data());};
   if(waiting){
    if(n==sizeof(Ticket)&&unlock(entry)&&msg.kind==Knock){
     memcpy(ticket.data(),msg.data,n);
     crypto_generichash(entry.data(),entry.size(),ticket.data(),ticket.size(),nullptr,0);
     p.addr=from;p.used=true;waiting=false;opened=now;helloAt=0;
    }
    continue;
   }
   if(i<4&&p.used&&slot>=0&&unlock(p.rx)){
    if(!p.fresh(msg.seq))continue;
    if(now-p.quotaAt>=1){p.quota=0;p.quotaAt=now;}
    if(++p.quota>(server?220:1600))continue;
    p.last=now;
    if(msg.kind==Bye){
     if(!server){stop("The host ended the game");return;}
     p=Peer();handle(i,Bye,msg,0);continue;
    }
    if(!p.live){p.live=true;for(auto& c:calls)if(c.to==from)c=Call{};handle(i,Welcome,msg,0);}
    if(msg.kind>=Input&&msg.kind<=Effects)handle(i,Type(msg.kind),msg,n);
   }else if((i==4||!p.live)&&unlock(entry)){
    if(server&&msg.kind==Hello&&n==32){
     Key guest;memcpy(guest.data(),msg.data,32);accept(from,guest,now);
    }else if(!server&&slot<0){
     if(msg.kind==Full&&n==32&&!sodium_memcmp(peers[0].pub.data(),msg.data,32)){stop("Squad full (4 players)");return;}
     WelcomeBody w;
     if(msg.kind==Welcome&&msg.read(w,n)&&w.guest==p.pub&&w.slot>=1&&w.slot<=3&&
        !crypto_kx_client_session_keys(p.rx.data(),p.tx.data(),p.pub.data(),secret.data(),w.host.data())){
      sodium_memzero(secret.data(),secret.size());slot=w.slot;p.live=true;p.last=now;sendTo(0,Ping);handle(0,Welcome,msg,0);
     }
    }
   }
  }
  if(!waiting&&slot<0&&now-opened>12){stop("Host unreachable. Check the invite and network.");return;}
  for(int i=0;i<4;i++){
   auto& p=peers[i];if(!p.used||slot<0)continue;
   if(now-p.last>(p.live?12:4)){
    if(!server){stop("Lost connection to host");return;}
    p=Peer();Message msg{};handle(i,Bye,msg,0);
   }else if(p.live&&now>p.pulse){p.pulse=now+.8;sendTo(i,Ping);}
  }
 }
};
}
