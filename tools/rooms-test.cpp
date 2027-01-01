// Codes, notes, and friends who come by several ways at once. Loopback only.
#include "../src/squad/rooms.h"
#include <cassert>
#include <cstdio>
using namespace squad;
static Address loop(uint16_t port){Address a;a.ip4(htonl(INADDR_LOOPBACK));a.addr.sin6_port=port;return a;}
static Address six(uint16_t port){Address a;a.addr.sin6_addr=in6addr_loopback;a.addr.sin6_port=port;return a;}
int main(){
 assert(sodium_init()>=0);
 assert(cleanCode(" krt-7qm ")=="KRT7QM"&&shownCode("KRT7QM")=="KRT-7QM"&&codeIn("krt 7qm")=="KRT7QM");
 assert(codeIn("hello world").empty()&&codeIn("KRT7Q").empty()&&codeIn("KRT7QMX").empty()&&codeIn("KRT70M").empty());
 for(int i=0;i<200;i++){auto c=newCode();assert(codeIn(c)==c);}
 double t=seconds();auto a=deriveRoom("KRT7QM"),b=deriveRoom("KRT7QN");double took=(seconds()-t)/2;
 assert(a.name.size()==32&&a.name!=b.name&&a.seal!=b.seal&&deriveRoom("KRT7QM").name==a.name);
 Note n;randombytes_buf(n.pass.data(),16);n.add(loop(htons(4000)));n.add(loop(htons(4000)));n.add(six(htons(4001)));assert(n.count==2);
 auto s=sealNote(n,a.seal);Note m;assert(openNote(s,a.seal,m)&&m==n&&!openNote(s,b.seal,m));
 for(size_t i=0;i<s.size();i++){auto bad=s;bad[i]^=1;assert(!openNote(bad,a.seal,m));}
 for(size_t i=0;i<s.size();i++)assert(!openNote(s.substr(0,i),a.seal,m));
 printf("PASS codes and sealed notes, %.0f ms to prepare a room\n",took*1000);
 auto pump=[](Link& l){l.pump([](int,Type,const Message&,int){});};
 Link host,guest[4];assert(host.open());
 Address dead=loop(htons(9)); // nobody answers here
 for(int g=0;g<4;g++){
  assert(guest[g].waitForHost());
  Address ways[]={dead,loop(host.port),six(host.port)};auto pass=guest[g].ticket;
  assert(host.dial(Invite{loop(guest[g].port),pass,true,false},true)&&host.dial(Invite{six(guest[g].port),pass,true,false},true));
  guest[g].meet(host.ticket,ways,3);
  for(int i=0;i<1500&&!guest[g].live()&&guest[g].fd>=0;i++){pump(guest[g]);pump(host);usleep(1000);}
  for(int i=0;i<60;i++){for(auto& x:guest)pump(x);pump(host);usleep(1000);}
  int used=0,live=0;for(int i=1;i<4;i++){used+=host.peers[i].used;live+=host.peers[i].live;}
  if(g<3)assert(guest[g].live()&&used==g+1&&live==g+1);
  else assert(!guest[g].live()&&guest[g].error&&live==3);
 }
 puts("PASS three friends by several ways take one place each, a fourth is told it is full");
 uint32_t v=0;host.put(guest[1].slot,Scene,uint32_t(77));
 for(int i=0;i<300&&v!=77;i++){guest[1].pump([&](int,Type k,const Message& x,int size){if(k==Scene)x.read(v,size);});usleep(1000);}
 assert(v==77);
 Link lone;assert(lone.waitForHost());
 // The host cannot be reached, but reaches us from an address nobody listed.
 host.stop();assert(host.open());Address only[]={dead};auto pass=lone.ticket;
 assert(host.dial(Invite{loop(lone.port),pass,true,false},true));lone.meet(host.ticket,only,1);
 for(int i=0;i<1500&&!lone.live();i++){pump(lone);pump(host);usleep(1000);}
 assert(lone.live());puts("PASS a host nobody can reach still reaches its friend");
 // The host hears of a friend first and knocks before the room has answered them.
 host.stop();lone.stop();assert(host.open()&&lone.waitForHost());lone.byRoom=true;pass=lone.ticket;
 assert(host.dial(Invite{loop(lone.port),pass,true,false},true));
 for(int i=0;i<700;i++){pump(host);pump(lone);usleep(1000);}
 assert(lone.waiting&&!lone.live());Address late[]={loop(host.port)};lone.meet(host.ticket,late,1);
 for(int i=0;i<1500&&!lone.live();i++){pump(lone);pump(host);usleep(1000);}
 assert(lone.live());lone.stop();assert(!lone.byRoom);puts("PASS an early knock waits for the room's answer");
}
