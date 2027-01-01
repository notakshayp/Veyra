#pragma once
// Direct, ephemeral, host-owned UDP room. No relay. rooms.h finds the other Mac by a short code.
// All wire integers are little endian (the shipped client is arm64 macOS).
#include "tailnet.h"
#include "send-clock.h"
#include "stun.h"
#include <bitset>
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
 bool tail()const{return IN6_IS_ADDR_V4MAPPED(&addr.sin6_addr)&&tailIPv4(v4());}
 static Address endpoint(PublicEndpoint ep){
  Address a;a.ip4(ep.ip);a.addr.sin6_port=ep.port;return a;
 }
 sockaddr_in socket4()const{
  sockaddr_in v{};v.sin_len=sizeof v;v.sin_family=AF_INET;
  v.sin_addr.s_addr=htonl(v4());v.sin_port=addr.sin6_port;return v;
 }
 // Playit may use a distinct 127.x.y.z address for each forwarded guest.
 // The listening socket stays bound to 127.0.0.1 only.
 bool loopback4()const{return IN6_IS_ADDR_V4MAPPED(&addr.sin6_addr)&&(v4()>>24)==127;}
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
constexpr uint16_t tailPort=47831,forwardPort=47832;
// Every kind of code carries the same generation. It goes up whenever a packet
// changes shape, so that two builds that would misread each other never meet.
constexpr char inviteAge='8';
struct Invite {
 Address target;
 Ticket pass{};
 bool reverse=false,tailnet=false;
 std::string encode() const{
  if(!target.valid()||(tailnet&&(!target.tail()||reverse||target.addr.sin6_port!=htons(tailPort))))return {};
  Byte raw[34];bool four=IN6_IS_ADDR_V4MAPPED(&target.addr.sin6_addr);
  memcpy(raw,pass.data(),16);memcpy(raw+16,&target.addr.sin6_port,2);
  memcpy(raw+18,target.addr.sin6_addr.s6_addr+(four?12:0),four?4:16);
  char out[60];sodium_bin2base64(out,sizeof out,raw,four?22:34,sodium_base64_VARIANT_URLSAFE_NO_PADDING);
  return std::string("V")+(tailnet?'T':reverse?'G':'S')+inviteAge+'-'+out;
 }
 bool decode(const std::string& s){
  auto kind=[&](char k){return s.size()>4&&s[0]=='V'&&s[1]==k&&s[2]==inviteAge&&s[3]=='-';};
  tailnet=kind('T');
  reverse=kind('G');
  if((s.size()!=34&&s.size()!=50)||(!tailnet&&!reverse&&!kind('S')))return false;
  Byte raw[34];size_t n;
  if(sodium_base642bin(raw,sizeof raw,s.data()+4,s.size()-4,nullptr,&n,nullptr,sodium_base64_VARIANT_URLSAFE_NO_PADDING)||!(n==22||n==34))return false;
  memcpy(pass.data(),raw,16);memcpy(&target.addr.sin6_port,raw+16,2);
  if(n==22){uint32_t x;memcpy(&x,raw+18,4);target.ip4(x);}
  else memcpy(target.addr.sin6_addr.s6_addr,raw+18,16);
  return target.valid()&&encode()==s;
 }
};
enum Type:Byte {Hello=1, Welcome, Full, Ping, Bye, Input, Scene, Crowd, Voice, Effects, Knock, Waiting, Declined, Identity, Standings, Ready, Lobby, Removed};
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
 uint64_t sent=0,top=0;
 std::bitset<1024> seen{};
 double probeAt=0,rtt=0,measuredAt=0;
 uint64_t probe=0;
 bool fresh(uint64_t seq){
  if(!seq)return false;
  if(seq>top){seen<<=std::min<uint64_t>(seq-top,seen.size());top=seq;}
  auto age=top-seq;
  if(age>=seen.size()||seen[age])return false;
  seen.set(age);return true;
 }
 void echo(uint64_t token,double now){
  if(!probe||token!=probe)return;
  probe=0;
  double elapsed=now-probeAt;
  if(elapsed<=0||elapsed>.8)return;
  measuredAt=now;
  rtt=rtt>0?rtt*.8+elapsed*.2:elapsed;
 }
};
struct WelcomeBody{Key guest,host;Byte slot;};
struct Link {
 int fd=-1,slot=-1;
 bool server=false,lanOnly=false,waiting=false,tailnet=false,forwarded=false;
 TailInterface tunnel{};
 SendClock ticker;
 PublicLookup lookup;
 Ticket replyTicket{};
 Key replyKey{};
 bool replying=false;
 bool canReply()const{
  return !pathsN&&fd>=0&&!server&&!waiting&&!lanOnly&&!awaitingApproval&&slot<0&&
    IN6_IS_ADDR_V4MAPPED(&peers[0].addr.addr.sin6_addr)&&!peers[0].addr.local();
 }
 void endLookup(){
  lookup.clear();replying=false;
  sodium_memzero(replyTicket.data(),replyTicket.size());
  sodium_memzero(replyKey.data(),replyKey.size());
 }
 bool prepareLookup(){
  if(fd<0||lanOnly||(!server&&!waiting&&!canReply()))return false;
  if(canReply()&&!replying){
   randombytes_buf(replyTicket.data(),replyTicket.size());
   crypto_generichash(replyKey.data(),replyKey.size(),replyTicket.data(),replyTicket.size(),nullptr,0);
   replying=true;
  }
  if(replying)opened=seconds();
  return true;
 }
 bool checkAddress(){
  if(!prepareLookup())return false;
  lookup.start(seconds());return true;
 }
 Address observed()const{
  auto a=Address::endpoint(lookup.observed);
  return a.valid()&&!a.local()?a:Address{};
 }
 void pollLookup(double now){
  if(!lookup.enabled)return;
  lookup.tick(now,[this](PublicEndpoint ep,const Binding::Bytes& bytes){
   auto a=Address::endpoint(ep);
   if(!a.valid()||a.local())return false;
   return sendto(fd,bytes.data(),bytes.size(),0,(sockaddr*)&a.addr,sizeof a.addr)==ssize_t(bytes.size());
  });
 }
 std::string replyCode()const{
  if(!replying||!canReply()||!observed().valid())return {};
  return Invite{observed(),replyTicket,true,false}.encode();
 }

 // A reachable guest can ask the host to send first. Slot zero still runs the game.
 struct Call { Address to;Key key{};double until=0,next=0;bool quiet=false; } calls[18]; // three friends, six ways to reach each
 bool dialFailed=false;
 // A friend who came by a room code knows several ways to the host and tries
 // them all at once. The first that carries a whole answer is kept.
 Address paths[8];int pathsN=0;Key knockKey{};
 // The host may hear of this friend before the room has answered them. Their
 // first knocks are then left alone: the answer knows every way in, and more follow.
 bool byRoom=false;
 void addPath(const Address& a){
  if(!a.valid()||pathsN>=8)return;
  for(int i=0;i<pathsN;i++)if(paths[i]==a)return;
  paths[pathsN++]=a;
 }
 void meet(const Ticket& pass,const Address* at,int n){
  if(fd<0||!waiting)return;
  knockKey=entry;ticket=pass;crypto_generichash(entry.data(),entry.size(),ticket.data(),ticket.size(),nullptr,0);
  pathsN=0;for(int i=0;i<n;i++)addPath(at[i]);
  peers[0].addr=paths[0];peers[0].used=true;waiting=false;opened=seconds();helloAt=0;
 }
 // Keep requests outside the roster until approved. The guest still has
 // to complete the normal encrypted welcome exchange afterwards.
 struct Request{Address addr;Key guest{};double until=0;};
 Request requests[3]{};
 bool requireApproval=false,awaitingApproval=false;
 const Request* request()const{
  double now=seconds();
  for(auto& r:requests)if(r.until>now)return &r;
  return nullptr;
 }
 void review(const Address& addr,const Key& guest,double now){
  Request* empty=nullptr;
  for(auto& r:requests){
   if(r.until<=now){if(!empty)empty=&r;continue;}
   if(r.guest==guest){send(addr,entry,Waiting,0,guest.data(),32);return;}
   if(r.addr==addr)return;
  }
  if(!empty){send(addr,entry,Full,0,guest.data(),32);return;}
  *empty={addr,guest,now+30};
  send(addr,entry,Waiting,0,guest.data(),32);
 }
 void decide(bool approve){
  auto* r=request();if(!r)return;
  Request copy=*r;
  for(auto& pending:requests)if(&pending==r)pending={};
  if(approve)accept(copy.addr,copy.guest,seconds(),true);
  else send(copy.addr,entry,Declined,0,copy.guest.data(),32);
 }
 uint16_t port=0;
 Peer peers[4]{};
 Key entry{},secret{};
 Ticket ticket{};
 double opened=0,helloAt=0,nextCheck=0,missingSince=0;
 const char* error=nullptr;
 Link()=default;
 Link(const Link&)=delete;
 ~Link(){stop();}
 bool live()const{return fd>=0&&slot>=0;}
 void send(const Address& to,const Key& key,Type kind,uint64_t seq,const void* data,int n,int paced=-1){
  if(fd<0||n<0||n>payload)return;
  Message m;m.seq=seq;m.kind=kind;if(n)memcpy(m.data,data,n);
  Packet p;randombytes_buf(p.nonce,sizeof p.nonce);
  crypto_secretbox_easy(p.cipher,(Byte*)&m,9+n,p.nonce,key.data());
  sockaddr_in v4{};
  const sockaddr* dst=(const sockaddr*)&to.addr;socklen_t len=sizeof to.addr;
  if(tailnet||forwarded){
   if((tailnet&&!to.tail())||(forwarded&&!to.loopback4()))return;
   v4=to.socket4();dst=(const sockaddr*)&v4;len=sizeof v4;
  }
  if(paced>=0)ticker.stage(fd,paced,dst,len,&p,Packet::overhead+n);
  else sendto(fd,&p,Packet::overhead+n,0,dst,len);
 }
 void sendTo(int i,Type kind,const void* data=nullptr,int n=0){
  auto& p=peers[i];if(p.used)send(p.addr,p.tx,kind,++p.sent,data,n,(kind==Input||kind==Scene)?i:-1);
 }
 template<class T>void put(int i,Type kind,const T& d){
  static_assert(sizeof d<=payload&&std::is_trivially_copyable<T>::value);
  sendTo(i,kind,&d,sizeof d);
 }
 void stop(const char* why=nullptr){
  ticker.stop();endLookup();
  if(fd>=0){for(int i=0;i<4;i++)if(peers[i].live)sendTo(i,Bye);close(fd);}
  for(auto& p:peers){sodium_memzero(&p,sizeof p);p=Peer();}
  sodium_memzero(secret.data(),secret.size());sodium_memzero(entry.data(),entry.size());
  sodium_memzero(ticket.data(),ticket.size());fd=slot=-1;error=why;port=0;server=waiting=dialFailed=tailnet=lanOnly=forwarded=byRoom=false;tunnel={};pathsN=0;sodium_memzero(knockKey.data(),knockKey.size());
  for(auto& c:calls)c=Call{};
  for(auto& r:requests)r={};
  requireApproval=awaitingApproval=false;missingSince=nextCheck=0;
 }
 bool open(const Invite* join=nullptr,bool local=false,bool useTailnet=false,bool forward=false){
  stop();if(join&&join->reverse){error="Choose Host online to accept a friend code.";return false;}
  if(sodium_init()<0){error="Network encryption unavailable";return false;}
  tailnet=join?join->tailnet:useTailnet;
  if(forward){
   if(join||local||tailnet){stop("Invalid tunnel mode.");return false;}
   sockaddr_in bound{};
   bound.sin_family=AF_INET;bound.sin_len=sizeof bound;
   bound.sin_addr.s_addr=htonl(INADDR_LOOPBACK);bound.sin_port=htons(forwardPort);
   fd=socket(AF_INET,SOCK_DGRAM,0);
   if(fd<0||fcntl(fd,F_SETFL,O_NONBLOCK)<0||bind(fd,(sockaddr*)&bound,sizeof bound)){
    stop("Cannot bind local tunnel port 47832.");return false;
   }
   forwarded=true;port=bound.sin_port;
  }else if(tailnet){
   tunnel=TailInterface::current();nextCheck=seconds()+2;
   if(!tunnel.valid()||(join&&!join->target.tail())){
    stop("Connect Tailscale on this Mac, then retry.");return false;
   }
   // Never fall back to a wildcard socket or another network.
   sockaddr_in bindTo{};bindTo.sin_family=AF_INET;bindTo.sin_len=sizeof bindTo;
   bindTo.sin_addr=tunnel.ip;bindTo.sin_port=join?0:htons(tailPort);
   socklen_t len=sizeof bindTo;
   fd=socket(AF_INET,SOCK_DGRAM,0);
   if(fd<0||setsockopt(fd,IPPROTO_IP,IP_BOUND_IF,&tunnel.index,sizeof tunnel.index)||
      fcntl(fd,F_SETFL,O_NONBLOCK)<0||::bind(fd,(sockaddr*)&bindTo,len)||
      getsockname(fd,(sockaddr*)&bindTo,&len)){
    stop("Cannot open the Tailscale game port.");return false;
   }
   port=bindTo.sin_port;
  }else{
   fd=socket(AF_INET6,SOCK_DGRAM,0);int dual=0;
   Address bindTo;
   socklen_t len=sizeof bindTo.addr;
   if(fd<0||setsockopt(fd,IPPROTO_IPV6,IPV6_V6ONLY,&dual,sizeof dual)||
      fcntl(fd,F_SETFL,O_NONBLOCK)<0||::bind(fd,(sockaddr*)&bindTo.addr,len)||
      getsockname(fd,(sockaddr*)&bindTo.addr,&len)){
    stop("Could not start the game socket");return false;
   }
   port=bindTo.addr.sin6_port;
  }
  int buf=512*1024;setsockopt(fd,SOL_SOCKET,SO_RCVBUF,&buf,sizeof buf);
  opened=seconds();helloAt=0;server=!join;lanOnly=local||tailnet||forwarded;
  requireApproval=server&&(tailnet||forwarded);
  if(join){ // The invite supplies the remote endpoint, never our bind address.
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
 bool dial(const Invite& invite,bool quiet=false){
  if(!invite.reverse||!server||lanOnly||!invite.target.valid())return false;
  double now=seconds();
  for(auto& p:peers)if(p.used&&p.addr==invite.target)return false;
  Call* selected=nullptr;
  for(auto& c:calls){
   if(c.to==invite.target){selected=&c;break;}
   if(c.until<=now)selected=&c;
  }
  if(!selected)return false;
  auto& c=*selected;c.to=invite.target;c.next=0;c.until=now+(quiet?20:12);c.quiet=quiet;dialFailed=false;
  crypto_generichash(c.key.data(),c.key.size(),invite.pass.data(),invite.pass.size(),nullptr,0);
  return true;
 }
 std::string code(Address addr)const{
  if(!server&&!waiting)return {};
  if(forwarded&&(!addr.valid()||addr.local()||!IN6_IS_ADDR_V4MAPPED(&addr.addr.sin6_addr)))return {};
  if(tailnet){addr.ip4(tunnel.ip.s_addr);addr.addr.sin6_port=port;}
  if(!addr.addr.sin6_port)addr.addr.sin6_port=port;
  return Invite{addr,ticket,waiting,tailnet}.encode();
 }
 void accept(const Address& from,const Key& guest,double now,bool approved=false){
  int free=0;
  for(int i=3;i>=1;i--){
   auto& p=peers[i];if(!p.used)free=i;
   else if(p.remote==guest){ // the same friend, perhaps by another way
    if(p.live)return;free=i;break;
   }else if(p.addr==from){
    if(p.remote!=guest||p.live)return;free=i;break;
   }
  }
  if(!free){send(from,entry,Full,0,guest.data(),32);return;}
  auto& p=peers[free];
  if(!p.used){
   if(requireApproval&&!approved){review(from,guest,now);return;}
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
  pollLookup(now);
  if(tailnet&&now>=nextCheck){
   nextCheck=now+2;
   auto active=TailInterface::current();
   if(active.index==tunnel.index&&active.ip.s_addr==tunnel.ip.s_addr)missingSince=0;
   else if(!missingSince)missingSince=now;
   else if(now-missingSince>=6){stop("Tailscale changed. Reconnect and rehost.");return;}
  }
  if(requireApproval)for(auto& r:requests)if(r.until&&now>=r.until){
   send(r.addr,entry,Declined,0,r.guest.data(),32);r={};
  }
  if(server)for(auto& c:calls)if(c.until){
   if(now>=c.until){dialFailed|=!c.quiet;c=Call{};continue;}
   if(now>=c.next){send(c.to,c.key,Knock,0,ticket.data(),ticket.size());c.next=now+.4;}
  }
  if(!waiting&&slot<0&&now>=helloAt){
   helloAt=now+(replying?1.:.4);auto& p=peers[0];
   if(pathsN)for(int i=0;i<pathsN;i++)send(paths[i],entry,Hello,0,p.pub.data(),32);
   else send(p.addr,entry,Hello,0,p.pub.data(),32);
  }
  for(int k=0;k<384;k++){
   Packet packet;Address from;socklen_t len=sizeof from.addr;
   sockaddr_in v4{};
   bool ipv4Only=tailnet||forwarded;
   sockaddr* source=ipv4Only?(sockaddr*)&v4:(sockaddr*)&from.addr;
   if(ipv4Only)len=sizeof v4;
   auto count=recvfrom(fd,&packet,sizeof packet,0,source,&len);
   if(count>=0&&ipv4Only){
    from.ip4(v4.sin_addr.s_addr);from.addr.sin6_port=v4.sin_port;
    if((tailnet&&!from.tail())||(forwarded&&!from.loopback4()))continue;
   }
   if(count<0)break;
   if(lookup.enabled&&IN6_IS_ADDR_V4MAPPED(&from.addr.sin6_addr)&&
      lookup.receive({htonl(from.v4()),from.addr.sin6_port},(const Byte*)&packet,count,now)){
    if(!observed().valid())lookup.fail("Address check returned a private route.");
    continue;
   }
   if(count<Packet::overhead||(lanOnly&&!from.local()))continue;
   int n=int(count)-Packet::overhead,i=0;
   if(server){for(i=1;i<4;i++)if(peers[i].used&&peers[i].addr==from)break;}
   else if(!waiting&&!(peers[0].addr==from)&&!replying&&!pathsN)continue;
   Message msg;
   auto unlock=[&](const Key& key){return !crypto_secretbox_open_easy((Byte*)&msg,packet.cipher,n+9+crypto_secretbox_MACBYTES,packet.nonce,key.data());};
   // A new friend is known by their keys until they have settled on one way in.
   if(server&&i==4)for(int k=1;k<4;k++)if(peers[k].used&&!peers[k].live&&unlock(peers[k].rx)){peers[k].addr=from;i=k;break;}
   auto& p=peers[i%4];
   if(pathsN&&!server&&slot<0){
    if(n==sizeof(Ticket)&&unlock(knockKey)&&msg.kind==Knock&&!sodium_memcmp(msg.data,ticket.data(),ticket.size())){
     int had=pathsN;addPath(from);if(pathsN>had)helloAt=0;continue;
    }
    bool known=false;for(int k=0;k<pathsN;k++)known|=paths[k]==from;
    if(!known)continue;
   }
   if(replying&&!server&&slot<0){
    // A different source port may be used for traffic to this guest.
    // Only switch after a response matching both private invitations.
    if(n==sizeof(Ticket)&&unlock(replyKey)&&msg.kind==Knock&&
       !sodium_memcmp(msg.data,ticket.data(),ticket.size())){
     p.addr=from;helloAt=0;opened=now;endLookup();continue;
    }
    if(!(p.addr==from))continue;
   }
   if(waiting){
    if(!byRoom&&n==sizeof(Ticket)&&unlock(entry)&&msg.kind==Knock){
     memcpy(ticket.data(),msg.data,n);
     crypto_generichash(entry.data(),entry.size(),ticket.data(),ticket.size(),nullptr,0);
     p.addr=from;p.used=true;waiting=false;opened=now;helloAt=0;endLookup();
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
     ticker.clear(i);p=Peer();handle(i,Bye,msg,0);continue;
    }
    if(!p.live){p.live=true;dialFailed=false;for(auto& c:calls)if(c.to==from)c=Call{};handle(i,Welcome,msg,0);}
    if(msg.kind==Ping&&n==sizeof(uint64_t)){
     uint64_t token;memcpy(&token,msg.data,sizeof token);
     if(server)p.echo(token,now);
     else put(0,Ping,token);
    }
    if((msg.kind>=Input&&msg.kind<=Effects)||(msg.kind>=Identity&&msg.kind<=Removed))handle(i,Type(msg.kind),msg,n);
   }else if((i==4||!p.live)&&unlock(entry)){
    if(server&&msg.kind==Hello&&n==32){
     Key guest;memcpy(guest.data(),msg.data,32);accept(from,guest,now);
    }else if(!server&&slot<0){
     if(n==32&&!sodium_memcmp(peers[0].pub.data(),msg.data,32)){
      if(msg.kind==Waiting){if(!awaitingApproval)opened=now;awaitingApproval=true;endLookup();continue;}
      if(msg.kind==Declined){stop("The host declined the request.");return;}
     }
     if(msg.kind==Full&&n==32&&!sodium_memcmp(peers[0].pub.data(),msg.data,32)){stop("Squad full (4 players)");return;}
     WelcomeBody w;
     if(msg.kind==Welcome&&msg.read(w,n)&&w.guest==p.pub&&w.slot>=1&&w.slot<=3&&
        !crypto_kx_client_session_keys(p.rx.data(),p.tx.data(),p.pub.data(),secret.data(),w.host.data())){
      endLookup();if(pathsN){p.addr=from;pathsN=0;}sodium_memzero(secret.data(),secret.size());slot=w.slot;awaitingApproval=false;p.live=true;p.last=now;sendTo(0,Ping);handle(0,Welcome,msg,0);
     }
    }
   }
  }
  if(!waiting&&slot<0&&now-opened>(awaitingApproval?31:pathsN?25:replying?100:canReply()?25:12)){stop(awaitingApproval?"Host approval timed out.":tailnet?"Check Tailscale access to the host.":pathsN?"Your internet connections would not link up directly.":"Host unreachable. Check the invite and network.");return;}
  for(int i=0;i<4;i++){
   auto& p=peers[i];if(!p.used||slot<0)continue;
   if(now-p.last>(p.live?12:4)){
    if(!server){stop("Lost connection to host");return;}
    ticker.clear(i);p=Peer();Message msg{};handle(i,Bye,msg,0);
   }else if(p.live&&now>p.pulse){
    p.pulse=now+.8;
    if(server){p.probe=p.sent+1;p.probeAt=now;put(i,Ping,p.probe);}
    else sendTo(i,Ping);
   }
  }
 }
};
}
