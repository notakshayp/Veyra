#include "../src/squad/audio.h"
#include "../src/squad/gateway.h"
#include <cassert>
#include <cstdio>
using namespace squad;
int main(){
 Link host,guests[4];assert(host.open(nullptr,true));
 Address here;here.ip4(htonl(INADDR_LOOPBACK));
 Invite invite;assert(invite.decode(host.code(here)));assert(!invite.decode("VS1-BAD"));
 Gateway gateway;gateway.port=host.port;
 Gateway::result(nullptr,0,0,0,htonl(0x64400101),kDNSServiceProtocol_UDP,host.port,htons(40001),180,&gateway);
 assert(!gateway.mapped.valid()&&gateway.reason);
 Gateway::result(nullptr,0,0,0,htonl(0xcb007111),kDNSServiceProtocol_UDP,host.port,htons(40002),180,&gateway);
 assert(gateway.mapped.valid()&&!gateway.reason);
 Invite test;assert(test.decode(host.code(gateway.mapped)));assert(ntohs(test.target.addr.sin6_port)==40002);
 auto pump=[&](Link& l){l.pump([](int,Type,const Message&,int){});};
 assert(guests[0].open(&invite));
 for(int n=0;n<100&&!host.peers[1].live;n++){pump(guests[0]);pump(host);usleep(1000);}
 assert(guests[0].live()&&host.peers[1].live);
 for(int i=1;i<4;i++){
  assert(guests[i].open(&invite));
  for(int n=0;n<60;n++){pump(guests[i]);pump(host);usleep(1000);}
  assert(guests[i].live()==(i<3));
 }
 assert(guests[3].error);puts(guests[3].error);
 Radio mic,relay,ears;assert(mic.init()&&relay.init()&&ears.init());
 mic.focused=mic.active=ears.active=true;mic.mode=Mode::Hold;
 float pcm[960];long energy=0;for(int n=0;n<15;n++){
  for(int j=0;j<960;j++)pcm[j]=.2f*sin(j*.09f);
  mic.pressed=n>2;mic.capture(pcm);mic.send(guests[0]);usleep(1500);
  host.pump([&](int i,Type t,const Message& m,int s){if(t==Voice)relay.receive(host,i,m,s);});
  usleep(1500);guests[1].pump([&](int i,Type t,const Message& m,int s){if(t==Voice)ears.receive(guests[1],i,m,s);});
  int16_t out[1920]{};ears.mix(out,960);for(auto x:out)energy+=abs(x);
  if(n<3)assert(!energy);
 }
 assert(energy>100000&&ears.heard[1]==12);
 guests[0].stop();usleep(1500);pump(host);assert(!host.peers[1].used);
 host.stop();usleep(1500);pump(guests[1]);assert(!guests[1].live());
 Link owner,friend1,friend2;assert(owner.open()&&friend1.waitForHost()&&friend2.waitForHost());
 Invite callback;
 assert(callback.decode(friend1.code(here))&&callback.reverse&&owner.dial(callback));
 assert(callback.decode(friend2.code(here))&&callback.reverse&&owner.dial(callback));
 for(int i=0;i<100&&!owner.peers[2].live;i++){pump(owner);pump(friend1);pump(friend2);usleep(1000);}
 assert(owner.server&&owner.slot==0&&owner.peers[1].live&&owner.peers[2].live);
 assert(friend1.live()&&friend2.live()&&friend1.slot!=friend2.slot&&!friend1.server&&!friend2.server);
 owner.put(friend1.slot,Scene,uint32_t(789));bool got=false;
 for(int i=0;i<100&&!got;i++){
  friend1.pump([&](int i,Type t,const Message& msg,int n){uint32_t v=0;got=t==Scene&&msg.read(v,n)&&v==789;});
  if(!got)usleep(500);
 }
 if(!got)fprintf(stderr,"slot %d other %d used %d sent %llu received %llu portmatch %d\n",friend1.slot,friend2.slot,owner.peers[friend1.slot].used,owner.peers[friend1.slot].sent,friend1.peers[0].top,owner.peers[friend1.slot].addr.addr.sin6_port==friend1.port);
 assert(got);puts("PASS two simultaneous reverse invites preserve host role and transfer game data");
 puts("PASS direct invites, mapped port, shared-address rejection, four slots, PTT, Opus, mix and disconnect");
}
