// Local-only network regression. No router requests or external DNS.
#include "../src/squad/gateway.h"
#include <cassert>
#include <cstdio>
using namespace squad;
static void noop(int,Type,const Message&,int){}
static Address local(uint16_t port){
 Address a;a.ip4(htonl(INADDR_LOOPBACK));a.addr.sin6_port=port;return a;
}
static std::array<Byte,32> response(const Binding::Bytes& request){
 std::array<Byte,32> b{};
 memcpy(b.data(),request.data(),20);
 b[0]=1;b[3]=12;b[21]=0x20;b[23]=8;b[25]=1;
 Byte endpoint[]={0xad,0x9c,203,0,113,11};
 for(int i=0;i<6;i++)b[26+i]=endpoint[i]^request[4+(i<2?i:i-2)];
 return b;
}
static void checkBinding(){
 Binding b;b.begin();
 auto p=response(b.request);
 auto match=b.parse(p.data(),p.size());
 assert(match.ip==htonl(0xcb00710b)&&ntohs(match.port)==44444);
 for(size_t i=0;i<p.size();i++)assert(!b.parse(p.data(),i).valid());
 for(int i:{0,1,3,4,10,20,23,25}){
  p[i]^=1;assert(!b.parse(p.data(),p.size()).valid());p[i]^=1;
 }
 PublicLookup l;l.enabled=true;l.service={htonl(0xc0000201),htons(3478)};
 auto send=[](PublicEndpoint,const Binding::Bytes&){return true;};
 l.tick(1,send);assert(l.attempts==1);p=response(l.binding.request);
 assert(!l.receive({l.service.ip,htons(3479)},p.data(),p.size(),1));
 assert(l.receive(l.service,p.data(),p.size(),1)&&l.observed==match);
 assert(!l.receive(l.service,p.data(),p.size(),1));
 l.tick(21,send);assert(!l.receive(l.service,p.data(),p.size(),21));
 l.tick(32,send);assert(l.failure&&!l.enabled&&!l.observed.valid());
 puts("PASS binding responses, source and transaction checks, truncation, refresh and expiry");
}
static void checkSamePort(){
 Link host,service;
 assert(host.open()&&service.open());
 auto& l=host.lookup;
 l.service={htonl(INADDR_LOOPBACK),service.port};l.enabled=true;l.attempts=1;l.next=seconds()+2;
 l.binding.begin();
 auto p=response(l.binding.request);
 auto a=local(host.port);
 assert(sendto(service.fd,p.data(),p.size(),0,(sockaddr*)&a.addr,sizeof a.addr)==ssize_t(p.size()));
 for(int i=0;i<100&&!host.observed().valid();i++){host.pump(noop);usleep(500);}
 Invite inv;assert(inv.decode(host.code(host.observed())));
 assert(inv.target.v4()==0xcb00710b&&inv.target.addr.sin6_port==htons(44444));
 host.stop();assert(!host.observed().valid()&&!host.lookup.enabled);
 assert(host.open(nullptr,true)&&!host.checkAddress());
 puts("PASS encrypted session socket receives simulated public endpoint and clears it on leave");
}
static void checkReply(){
 Link host,guest;
 assert(host.open());
 Address publicIP;publicIP.ip4(htonl(0xcb007103));publicIP.addr.sin6_port=htons(22317);
 Invite invite;
 assert(invite.decode(host.code(publicIP))&&guest.open(&invite));
 // Never send to the documentation address. The guest starts from a
 // different expected port, as happens with some home routers.
 guest.helloAt=seconds()+10;
 assert(guest.prepareLookup());
 guest.lookup.observed={htonl(0xcb007108),htons(19001)};
 Invite reply;assert(reply.decode(guest.replyCode())&&reply.reverse);
 assert(reply.pass!=invite.pass);
 reply.target=local(guest.port);
 Link other;assert(other.open()&&other.dial(reply));other.pump(noop);
 usleep(2000);guest.pump(noop);
 assert(guest.replying&&guest.peers[0].addr==publicIP);
 assert(host.dial(reply));
 for(int i=0;i<200&&!host.peers[1].live;i++){
  host.pump(noop);guest.pump(noop);usleep(500);
 }
 assert(guest.live()&&host.peers[1].live&&!guest.replying&&guest.replyCode().empty());
 assert(guest.peers[0].addr==local(host.port));
 puts("PASS reply code tied to original host, alternate source port and authenticated join");
}
static void checkFour(){
 Link host,guest[4];
 assert(host.open()&&!host.lanOnly&&!host.tailnet);
 auto shared=host.code(local(host.port));
 Invite invite;
 for(int i=0;i<3;i++){
  assert(invite.decode(shared)&&guest[i].open(&invite));
 }
 for(int n=0;n<300&&!host.peers[3].live;n++){
  for(int i=0;i<3;i++)guest[i].pump(noop);
  host.pump(noop);usleep(1000);
 }
 for(int i=0;i<3;i++)assert(guest[i].live()&&host.peers[i+1].live);
 assert(guest[3].open(&invite));
 for(int n=0;n<100&&guest[3].fd>=0;n++){
  guest[3].pump(noop);host.pump(noop);usleep(1000);
 }
 assert(guest[3].fd<0&&guest[3].error&&strstr(guest[3].error,"full"));
 puts("PASS one direct host, one invite, three concurrent guests, fifth player refused");
}
static void checkErrors(){
 Gateway g;g.port=htons(51000);
 for(auto error:{kDNSServiceErr_NATPortMappingDisabled,kDNSServiceErr_NATPortMappingUnsupported,
  kDNSServiceErr_DoubleNAT,kDNSServiceErr_PolicyDenied,kDNSServiceErr_ServiceNotRunning}){
  Gateway::result(nullptr,0,0,error,0,0,g.port,0,0,&g);
  assert(!g.mapped.valid()&&g.reason&&strcmp(g.reason,mappingError(error))==0);
 }
 Gateway::result(nullptr,0,0,0,htonl(0x64400001),kDNSServiceProtocol_UDP,g.port,g.port,180,&g);
 assert(!g.mapped.valid()&&strstr(g.reason,"CGNAT"));
 puts("PASS mapping errors distinguish service access, router settings and shared addresses");
}
int main(){
 assert(sodium_init()>=0);
 checkBinding();checkSamePort();checkReply();checkErrors();checkFour();
}
