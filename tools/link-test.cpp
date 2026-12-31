#include "../src/squad/audio.h"
#include "../src/squad/score.h"
#include "../src/squad/gateway.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace squad;
static void checkTunnel(){
 char a[]="utun82",b[]="utun83",en[]="en0";
 ifaddrs v4{},v6{};sockaddr_in addr{};sockaddr_in6 other{};
 addr.sin_family=AF_INET;other.sin6_family=AF_INET6;
 inet_pton(AF_INET,"100.73.8.10",&addr.sin_addr);
 inet_pton(AF_INET6,"fd7a:115c:a1e0::42",&other.sin6_addr);
 v4.ifa_addr=(sockaddr*)&addr;v6.ifa_addr=(sockaddr*)&other;
 v4.ifa_flags=v6.ifa_flags=IFF_UP|IFF_POINTOPOINT;v4.ifa_name=en;v6.ifa_name=b;
 const char* name=nullptr;
 auto detect=[&]{return TailInterface::find(&v4,&name).s_addr;};
 assert(!detect());v4.ifa_name=a;assert(!detect());v4.ifa_next=&v6;assert(!detect());
 v6.ifa_name=a;assert(detect()==addr.sin_addr.s_addr&&name==a);
 v4.ifa_flags=0;assert(!detect());v4.ifa_flags=IFF_UP|IFF_POINTOPOINT;
 inet_pton(AF_INET,"100.100.100.100",&addr.sin_addr);assert(!detect());
 inet_pton(AF_INET,"192.168.1.2",&addr.sin_addr);assert(!detect());
 assert(tailIPv4(0x64400001)&&tailIPv4(0x647ffffe)&&!tailIPv4(0x643fffff)&&!tailIPv4(0x64800000));
 Invite t,parsed;t.target.ip4(htonl(0x64400005));t.target.addr.sin6_port=htons(tailPort);t.tailnet=true;
 auto code=t.encode();
 assert(code.substr(0,4)=="VT8-"&&parsed.decode(code)&&parsed.tailnet&&!parsed.reverse);
 assert(parsed.target==t.target&&parsed.target.socket4().sin_port==htons(47831));
 Invite valid=parsed;
 t.reverse=true;assert(t.encode().empty());t.reverse=false;t.target.ip4(htonl(INADDR_LOOPBACK));assert(t.encode().empty());
 t.tailnet=false;code=t.encode();code[1]='T';assert(!parsed.decode(code));
 if(!TailInterface::current().valid()){
  Link blocked;assert(!blocked.open(nullptr,false,true)&&blocked.fd<0&&!blocked.server);
  assert(!blocked.open(&valid)&&blocked.fd<0);
 }
 puts("PASS paired Tailscale interface, address bounds, invite and no fallback");
}
static void checkScores(){
  Scores s;Message m{};
  s.mine=Callsign::from("  Nova    Moon!   ");
  assert(!strcmp(s.mine.text,"Nova Moon"));
  auto name=Callsign::from("abcdefghijklmnopq");
  assert(!strcmp(name.text,"abcdefghijklmnop")&&name.valid());
  auto post=[&](const auto& record,uint64_t seq){
   m.seq=seq;memcpy(m.data,&record,sizeof record);return int(sizeof record);
  };
  s.identify(1,m,post(name,4));
  s.identify(1,m,post(s.mine,3));
  assert(!strcmp(s.names[1].text,name.text));
  name.text[16]='x';s.identify(1,m,post(name,5));
  assert(s.nameSeq[1]==4);
  Scoreboard b{};b.run=91;b.mask=15;b.rows[1].name=s.names[1];
  b.rows[2].kills=5;b.rows[2].damage=327;b.rows[2].ping=75;
  assert(s.receive(2,91,m,post(b,20)));
  assert(!s.receive(2,91,m,post(b,19)));
  assert(!s.receive(2,92,m,post(b,21)));
  assert(!s.receive(2,91,m,post(b,22)-1));
  b.mask=3;assert(!s.receive(2,91,m,post(b,23)));
  b.mask=15;b.rows[1].name=name;assert(!s.receive(2,91,m,post(b,24)));
  assert(s.latest.rows[2].kills==5&&s.latest.rows[2].damage==327);
  s.resetRun(92);assert(!s.latest.rows[2].kills&&!s.latest.rows[2].damage&&s.latest.rows[1].name.text[0]);
  s.resetSlot(1);assert(!s.names[1].text[0]&&!s.latest.present(1)&&!s.nameSeq[1]);
  s.clear();assert(!s.latest.mask&&!s.seq&&!strcmp(s.mine.text,"Nova Moon"));
  puts("PASS name limits, stale and malformed score updates, slot reuse and reset");
}
static void checkWindow(){
 Peer p;assert(!p.fresh(0)&&p.fresh(11)&&p.fresh(1100)&&p.fresh(77));
 assert(!p.fresh(77)&&!p.fresh(76)&&p.fresh(1012)&&!p.fresh(1100));
 assert(p.fresh(1101)&&!p.fresh(1012)&&p.fresh(18446744073709551615ull));
 assert(!p.fresh(11)&&!p.fresh(UINT64_MAX)&&p.fresh(UINT64_MAX-1023));
 p.probe=42;p.probeAt=12;p.echo(32,12.1);assert(!p.rtt);p.echo(42,12.1);assert(std::abs(p.rtt-.1)<.001);
 puts("PASS 1024 positions, large gaps, duplicates and round-trip echo");
}
static void checkAdmission(Address here){
 Link owner,guest;assert(owner.open(nullptr,true));owner.requireApproval=true;
 Invite invite;assert(invite.decode(owner.code(here)));
 auto pump=[](Link& l){l.pump([](int,Type,const Message&,int){});};
 for(bool yes:{false,true}){
  assert(guest.open(&invite));
  for(int i=0;i<100&&!guest.awaitingApproval;i++){pump(guest);pump(owner);usleep(1000);}
  assert(owner.request()&&guest.awaitingApproval&&!guest.live()&&!owner.peers[1].used);
  owner.decide(yes);
  for(int i=0;i<150&&guest.fd>=0&&!owner.peers[1].live;i++){pump(guest);pump(owner);usleep(1000);}
  if(!yes)assert(guest.fd<0&&guest.error&&!owner.peers[1].used);
  else assert(guest.live()&&owner.peers[1].live&&!guest.awaitingApproval);
 }
 assert(!owner.request());
 // A shared build machine can stall for longer than a packet lives. There the
 // same promises are checked without a stopwatch: a burst becomes one update,
 // updates keep arriving, and never faster than the sender's 30 a second.
 bool stalls=getenv("SHARED_MACHINE")!=nullptr;
 int received=0,last=0;
 auto poll=[&]{guest.pump([&](int,Type kind,const Message& m,int n){
  if(kind==Scene){received++;assert(m.read(last,n));}
 });};
 for(int tries=stalls?20:1;tries--;){
  owner.ticker.clear(1);poll();received=last=0;
  for(int n=1;n<=40;n++)owner.put(1,Scene,n);
  usleep(120000);poll();
  if(received==1&&last==40)break;
 }
 assert(received==1&&last==40);
 auto start=seconds();
 while(stalls?received<12&&seconds()-start<10:seconds()-start<.55){
  owner.put(1,Scene,42);poll();usleep(3000);
 }
 double took=seconds()-start;
 printf("Received %d distinct paced updates in %.0f ms\n",received-1,took*1000);
 assert(last==42&&received>10&&received<(stalls?took*30+4:23));
 owner.ticker.clear(1);poll();int baseline=received;
 usleep(80000);poll();assert(received==baseline);
 puts("PASS approval, decline, frame burst coalescing and sender shutdown");
}
int main(){
 checkWindow();checkTunnel();checkScores();
 Link host,guests[4];assert(host.open(nullptr,true));
 Address here;here.ip4(htonl(INADDR_LOOPBACK));checkAdmission(here);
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
 Scores names;
 for(int i=0;i<3;i++)guests[i].put(0,Identity,Callsign::from("Guest "+std::to_string(i+1)));
 for(int i=0;i<100;i++){
  host.pump([&](int slot,Type kind,const Message& msg,int bytes){
   if(kind==Identity)names.identify(slot,msg,bytes);
  });
  if(names.nameSeq[1]&&names.nameSeq[2]&&names.nameSeq[3])break;
  usleep(1000);
 }
 Scoreboard b4{};b4.mask=15;b4.rows[0].name=Callsign::from("Owner");
 for(int i=1;i<=3;i++){
  assert(std::string(names.names[i].text)=="Guest "+std::to_string(i));
  b4.rows[i].name=names.names[i];b4.rows[i].kills=3*i;b4.rows[i].damage=24*i;b4.rows[i].ping=10*i;
 }
 for(int i=1;i<=3;i++)host.put(i,Standings,b4);
 for(int j=0;j<3;j++){
  Scores view;
  for(int k=0;k<200&&!view.latest.mask;k++){
   guests[j].pump([&](int slot,Type kind,const Message& msg,int bytes){
    if(kind==Standings)assert(view.receive(guests[j].slot,0,msg,bytes));
   });usleep(1000);
  }
  assert(view.latest.mask==15&&!strcmp(view.latest.label(0),"Owner"));
  for(int i=1;i<=3;i++)assert(!strcmp(view.latest.label(i),b4.label(i))&&view.latest.rows[i].kills==3*i&&
   view.latest.rows[i].damage==24*i&&view.latest.rows[i].ping==10*i);
 }
 puts("PASS all three guests see the same four names, kills, damage and ping");
 Radio mic,relay,ears;assert(mic.init()&&relay.init()&&ears.init());
 mic.focused=mic.active=ears.active=true;mic.mode=Mode::Hold;
 relay.mute(1,true);
 float pcm[960];long energy=0;for(int n=0;n<15;n++){
  for(int j=0;j<960;j++)pcm[j]=.2f*sin(j*.09f);
  mic.pressed=n>2;mic.capture(pcm);mic.send(guests[0]);usleep(1500);
  host.pump([&](int i,Type t,const Message& m,int s){if(t==Voice)relay.receive(host,i,m,s);});
  usleep(1500);guests[1].pump([&](int i,Type t,const Message& m,int s){if(t==Voice)ears.receive(guests[1],i,m,s);});
  int16_t out[1920]{};ears.mix(out,960);for(auto x:out)energy+=abs(x);
  if(n<3)assert(!energy);
 }
 assert(energy>100000&&ears.heard[1]==12);
 assert(relay.heard[1]==12&&!relay.speakers[1].inbox.count());
 relay.reset(1);assert(!relay.speakers[1].muted&&!relay.heard[1]);
 ears.mute(1,true);int16_t silence[1920]{};ears.mix(silence,960);
 for(auto x:silence)assert(x==0);
 assert(!ears.speakers[1].inbox.count()&&!ears.speakers[0].muted);
 Message m{};Frame f{};f.speaker=1;
 int bytes=opus_encode_float(mic.encoder,pcm,samples,f.opus,voiceBytes);
 assert(bytes>0);
 ears.mute(1,false);ears.mix(silence,960);
 auto packet=[&](int number){
  f.number=number;int n=offsetof(Frame,opus)+bytes;
  memcpy(m.data,&f,n);ears.receive(guests[1],0,m,n);
 };
 packet(14);packet(13);packet(14);
 Block b;assert(ears.speakers[1].inbox.pop(b)&&b.frame.number==13);
 assert(ears.speakers[1].inbox.pop(b)&&b.frame.number==14);
 assert(!ears.speakers[1].inbox.pop(b));
 packet(16);usleep(25000);ears.flushGaps(guests[1]);
 assert(ears.speakers[1].inbox.pop(b)&&b.frame.number==16);
 puts("PASS local mute still relays, unmute, slot reset and Opus reorder");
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
