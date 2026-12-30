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
 for(int n=0;n<20;n++){pump(guests[0]);pump(host);}
 assert(guests[0].live()&&host.peers[1].live);
 for(int i=1;i<4;i++){
  assert(guests[i].open(&invite));
  for(int n=0;n<20;n++){pump(guests[i]);pump(host);}
  assert(guests[i].live()==(i<3));
 }
 assert(guests[3].error);puts(guests[3].error);
 Radio mic,relay,ears;assert(mic.init()&&relay.init()&&ears.init());
 mic.focused=mic.active=ears.active=true;mic.mode=Mode::Hold;
 float pcm[960];long energy=0;for(int n=0;n<15;n++){
  for(int j=0;j<960;j++)pcm[j]=.2f*sin(j*.09f);
  mic.pressed=n>2;mic.capture(pcm);mic.send(guests[0]);
  host.pump([&](int i,Type t,const Message& m,int s){if(t==Voice)relay.receive(host,i,m,s);});
  guests[1].pump([&](int i,Type t,const Message& m,int s){if(t==Voice)ears.receive(guests[1],i,m,s);});
  int16_t out[1920]{};ears.mix(out,960);for(auto x:out)energy+=abs(x);
  if(n<3)assert(!energy);
 }
 assert(energy>100000&&ears.heard[1]==12);
 guests[0].stop();pump(host);assert(!host.peers[1].used);
 host.stop();pump(guests[1]);assert(!guests[1].live());
 puts("PASS direct invites, mapped port, shared-address rejection, four slots, PTT, Opus, mix and disconnect");
}
