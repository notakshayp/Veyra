#pragma once
#include "audio.h"
#include "gateway.h"
#include "forward.h"
#include "rewind.h"
#include "score.h"
namespace squad {
using armed::V3;
using armed::Pose;
using armed::Q;
static Link link;
static Gateway gateway;
static ForwardTarget forwardTarget;
static bool forwardHost(){return link.forwarded;}
static Radio radio;
static Scores scores;
static bool panelRequested=false;
static void (*hostActivity)(bool)=nullptr;
static U island=0,mission=0;
static double startedAt=0,endedAt=0;static bool leaveMission=false,removed=false;
// Who a guest is, for as long as their game stays open: a dropped connection
// gives back the runes and the score that went with it.
struct Who{Callsign name;uint64_t token;};static uint64_t myToken=0,tokens[4]{};
struct Kept{uint64_t token=0;gifts::Build build;int ammo[armed::gunsN]{};};static Kept kept[6];static int keptAt=0;
static const char* notice=nullptr;
static const char* fatal=nullptr;
static double nextEffects=0,nextCrowd=0,lastScene=0;
static bool connected(){return link.fd>=0;}
static bool linkWaiting(){return link.waiting;}
static bool canReply(){return link.canReply();}
static bool guest(){return connected()&&!link.server;}
static int count(){
 int n=1;for(int i=1;i<4;i++)if(link.peers[i].live)n++;
 return n;
}
static bool within(float x,float limit){return std::isfinite(x)&&absf(x)<=limit;}
static bool point(V3 p){return within(p.x,4000)&&within(p.y,4096)&&within(p.z,4000);}
static bool rotation(Q q){return absf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<.01f;}
// Fixed-size wire records contain no pointers, native bools or model data.
// The host selects the map, layout, objective, damage and infected state.
// The signal pistol shares a byte with the quiet step: out, loaded, how many
// spares, and how far the reload has come in sevenths.
static Byte flareByte(const armed::Signal& s){return s.held?Byte(2|(s.loaded?4:0)|std::clamp(s.spare,0,3)<<3|(s.u<0?0:1+std::clamp(int(s.u*7),0,6))<<5):Byte(0);}
static armed::Signal flareFrom(Byte b){armed::Signal s;s.held=b>>1&1;s.loaded=b>>2&1;s.spare=b>>3&3;int u=b>>5;s.u=u?(u-.5f)/7:-1;return s;}
struct Soldier {
 V3 at;float yaw,pitch,eye,aim,run,shoulder,step,frame;
 Pose weapon;
 U fire,footstep;
 Byte gun,act,air,quiet;
 bool valid()const{
  return point(at)&&within(yaw,1e5f)&&within(pitch,1.61f)&&within(eye-at.y,5)&&
    within(aim,1.01f)&&within(run,1.01f)&&within(shoulder,1.01f)&&within(step,1.1f)&&
    within(frame,2000)&&armed::size(weapon.p)<8&&rotation(weapon.q)&&
    gun<armed::gunsN&&armed::there(gun)&&act<=armed::Striking;
 }
};
struct Round{V3 origin,dir;U id;int gun,left;};
struct Command{Soldier soldier;Round shots[3];U signal,ticket,runId;int choice;U flares;};
struct Result{U hit,kill,head,fire,cast;};
struct Progress{
 gifts::Deck deck;float hp,fire,harvest,chain,shield;int streak;unsigned char fed[8]; // times a headshot has put rounds back, for each gun
 bool valid()const{ // ranks, gates, exclusions and the hand itself are all checked before use
  return deck.sound()&&within(hp,101)&&hp>=0&&within(fire,1.6f)&&fire>=.9f&&within(harvest,5)&&within(chain,4)&&within(shield,41)&&streak>=0&&streak<100000;
 }
};
constexpr int burstMost=28;
struct Bursts{U runId;int count;gifts::Event events[burstMost];};
static_assert(sizeof(Bursts)<=payload);
static U sentFx=0,fxTop=0;static uint64_t fxSeen=0;
// Events may arrive twice, late or out of order. Each is shown once.
static bool freshEvent(U id){
 if(!id)return false;if(id>fxTop){U d=id-fxTop;fxSeen=d>=64?0:fxSeen<<d;fxTop=id;fxSeen|=1;return true;}
 U back=fxTop-id;if(back>=64)return false;uint64_t bit=uint64_t(1)<<back;if(fxSeen&bit)return false;fxSeen|=bit;return true;
}
struct World {
 Progress builds[4];float storm;
 U map,runId,mask;
 Soldier team[4];Result results[4];
 int phase,killed,heads,stand,reward[3],won[3],aboard,mastery;
 rules::Set set;Byte down[4]; // tenths of a second until each is up again
 float hp,belief,held,limit,hour,rain,wind,cloud,mist,cool;
 V3 camp,pad;
 bool valid()const{
  if(!set.valid()||map!=paleKey||!runId||!(mask&1)||phase<raid::Camp||phase>raid::Dead||
     stand< -1||stand>2||aboard<0||aboard>15||mastery<0||mastery>3||
     !within(hp,101)||!within(belief,1.1f)||!within(held,1000)||!within(limit,1000)||
     !within(hour,25)||!within(rain,2)||!within(wind,2)||!within(cloud,2)||!within(mist,2)||
     !within(cool,30)||!point(camp)||!point(pad)||killed<0||heads<0)return false;
  for(int i=0;i<3;i++)if(reward[i]< -1||reward[i]>5)return false;
  for(int i=0;i<4;i++)if((mask&(1u<<i))&&(!team[i].valid()||!builds[i].valid()||!within(storm,1e7)))return false;
  return true;
 }
};
static_assert(sizeof(World)<=payload);
struct Infected {
 V3 at;U tint;uint16_t id;int16_t yaw;
 Byte look,skin,tall,mood,going,phase,time,prone,fall,flags,damage,gesture; // look: body 2, step 2, shirt 3 bits
};
constexpr int groupSize=32;
struct Pack{U runId;int count;Infected item[groupSize];};
static_assert(sizeof(Pack)<=payload);
struct Person{
 Soldier latest{},shown{};
 Result result{};
 uint64_t seq=0;
 U fired=0,signal=0,choose=0,wave=0,flares=0;int flaresSent=0;
 double updated=0,nextFire=0,protectedUntil=0,eligibleAt=0;
 bool interrupted(double now){
  if(!present||now-updated<.35){protectedUntil=0;return false;}
  if(!protectedUntil&&updated>=eligibleAt){
   protectedUntil=updated+5.35;
   eligibleAt=protectedUntil+10;
  }
  return now<protectedUntil;
 }
 int primary=0,secondary=1;
 int ammo[armed::gunsN]={30,17,30,7,32,60};
 double lastShot[armed::gunsN]{},refed[armed::gunsN]{};
 bool equipped(int gun)const{return gun>=0&&gun<armed::gunsN&&(gun!=armed::flame||gifts::wild);}
 bool present=false;float poured=0; // the projector's trigger, recovered from any one state
 void update(Soldier s){
  if(!present)shown=s;
  if(present&&s.fire!=latest.fire){
   if(s.gun!=armed::flame)raid::voice(s.gun==0?foley::ShotRifle:s.gun==1?foley::ShotPistol:foley::ShotAk+s.gun-2,s.at,.88f,1);
   V3 front{sinf(s.yaw)*cosf(s.pitch),sinf(s.pitch),-cosf(s.yaw)*cosf(s.pitch)};
   if(s.gun==armed::flame)poured=.17f;else{auto& spark=armed::bit(4,V3{s.at.x,s.eye-.12f,s.at.z}+front*.79f,{},.047f,.13f);
   spark.n=front;spark.r=21;spark.g=13;spark.b=6;spark.glow=1;}
  }
  if(present&&link.server&&s.footstep!=latest.footstep){
   raid::footNoise(s.at,s.run>.3f,s.quiet&1);
  }
  present=true;latest=s;updated=seconds();
 }
 void animate(int i,float dt){
  auto& c=armed::man::squadmates[i];c.visible=present&&i!=link.slot&&gifts::party[i].hp>0&&
   (!raid::gone_||(raid::aboard&(1<<i)))&&armed::size(latest.at-raid::me())<230;
  poured=mx(0,poured-dt);c.poured=poured;if(!c.visible){c.actor.placed=false;c.poured=0;return;}
  float t=1-expf(-dt*19);auto old=shown;shown=latest;
  if(armed::size(latest.at-old.at)<4)shown.at=armed::lerp(old.at,latest.at,t);
  shown.yaw=old.yaw+armed::man::round_(latest.yaw-old.yaw)*t;
  shown.pitch=mix(old.pitch,latest.pitch,t);
  if(old.gun==latest.gun)shown.weapon=armed::blend(old.weapon,latest.weapon,t);
  auto& s=shown;c.weapon=s.gun;
  Pose bones[52]{};armed::rigs[s.gun].sample(s.frame,bones);
  {auto now_=flareFrom(latest.quiet);auto& a=c.actor;if(now_.u>=0&&a.sig.held&&a.sig.u>=0)now_.u=mn(now_.u+.07f,a.sig.u+dt/armed::signalTakes*(now_.u>a.sig.u?1.5f:.7f));a.sig=now_;a.ink=i;if(a.sig.held&&s.gun==1)a.sigHand=armed::signalPose(a.sig,bones,1);}
  c.actor.solve(dt,{s.gun,int(s.footstep&1),armed::Act(s.act),bool(s.air),true,
     s.at.x,s.at.z,s.yaw,s.pitch,s.at.y,s.eye,s.step,s.aim,s.run,s.shoulder,0,0,0,s.weapon,bones,int(i)});
 }
};
struct Replica {V3 at;float yaw;uint64_t seq;double updated;};
static Person players[4];
static Replica ghosts[horde::most];
static Command input{};
static U roster=0;
static uint64_t stateSeq=0;
static Soldier mine(){
 return {raid::me(),player.yaw,player.pitch,eyeHeight,armed::aim,armed::run,armed::shouldered,
  stride,armed::head_,armed::root,input.soldier.fire,U(foot),Byte(armed::now),Byte(armed::act),
  Byte(airborne),Byte(Byte(keys['C']&&!keys[16])|flareByte(armed::signal_))};
}
static V3 nearest(V3 at){
 V3 best=raid::me();float d=armed::dot(best-at,best-at);
 for(int i=1;i<4;i++)if(players[i].present){
  auto p=players[i].latest.at;float r=armed::dot(p-at,p-at);
  if(r<d){d=r;best=p;}
 }
 return best;
}
static bool guestCanSee(float x,float z){
 for(int i=1;i<4;i++)if(players[i].present){
  auto& s=players[i].latest;float dx=x-s.at.x,dz=z-s.at.z,dist=len(dx,dz);
  if(dist<35.5f)return true;
  if(dist<125&&dx*sinf(s.yaw)-dz*cosf(s.yaw)>.38f*dist)return true;
 }
 return false;
}
static int combatants(){
 int n=1;
 for(int i=1;i<4;i++)if(players[i].present)++n;
 return n;
}
// A round that meets a friend first, when the mission allows it. The host decides.
static void strayed(int who,V3 o,V3 d,int gun){
 if(!rules::now.friendly||!link.server||gun==armed::flame)return;
 float far_=armed::trace(o,d,armed::guns[gun].range).far;int hit=-1;
 for(int i=0;i<4;i++){
  auto& b=gifts::party[i];if(i==who||!b.active||b.hp<=0||(i&&!players[i].present))continue;
  V3 at=i?players[i].latest.at:raid::me();
  for(float h=.35f;h<1.75f;h+=.28f){V3 to=at+V3{0,h,0}-o;float t=armed::dot(to,d);if(t<.6f||t>far_)continue;V3 off=to-d*t;if(armed::dot(off,off)<.075f){far_=t;hit=i;break;}}
 }
 if(hit>=0)gifts::hurt(hit,armed::guns[gun].harm*mx(1,armed::guns[gun].pellets*.5f)*.22f);
}
static void fire(V3 o,V3 d,int gun){
 strayed(link.slot,o,d,gun);
 U no=++input.soldier.fire;input.shots[no%3]={o,d,no,gun,armed::rounds[gun]};
}
static void remoteShot(Person& p,const Round& shot){
 int idx=int(&p-players);
 bool lifted=raid::cine&&(raid::aboard&(1<<idx));
 auto at=p.latest.at;
 if(lifted)at=at+armed::man::winch[idx].offset;
 if((!raid::raidLives()&&!lifted)||shot.gun<0||shot.gun>=armed::gunsN||!armed::there(shot.gun)||!point(shot.origin)||
    armed::size(shot.origin-at)>3.8f||!(absf(armed::size(shot.dir)-1)<.02f))return;
 auto& gun=armed::guns[shot.gun];double now=seconds();
 auto& build=gifts::party[idx];
 if(build.hp<=0||!p.equipped(shot.gun)||shot.left<0||shot.left>gun.mag||now+.065<p.nextFire)return;
 auto& remaining=p.ammo[shot.gun];auto& when=p.lastShot[shot.gun];
 // A fresh magazine needs time. Count accepted shots on the host and
 // reconcile the chamber only after a plausible reload gap.
 if(shot.left>=remaining){
  // Rounds put back by a headshot need no pause, and reach the guest a moment late.
  if(now-when<(.43/build.fire)&&now-p.refed[shot.gun]>1.5)return;
  remaining=gun.mag+(shot.gun!=armed::flame&&!gun.shells&&remaining>0);build.mag[shot.gun]=0;
 }
 if(remaining<=0)return;
 --remaining;when=now;
 if(shot.left==remaining+1&&shot.left==gun.mag)remaining=shot.left;
 strayed(idx,shot.origin,shot.dir,shot.gun);
 gifts::owner=idx;
 gifts::start(shot.origin,shot.dir,shot.gun);
 p.nextFire=std::max(p.nextFire,now-.025)+60./(gun.rpm*build.fire);
 auto local=horde::response;horde::response={};
 float harm=armed::harmNow,last=horde::lastHit;
 int weapon=armed::now,salvo=raid::director.salvo;
 armed::now=shot.gun;armed::harmNow=gun.harm;
 raid::director.salvo=armed::shots;
 raid::reportAt(shot.origin,shot.gun,1);
 raid::director.fired++;
 GuestTrace trace(now,link.peers[idx].rtt,shot.gun!=armed::flame);
 for(int j=0;j<gun.pellets;j++){
  auto d=shot.dir;
  if(j){V3 x=armed::unit(armed::cross(d,absf(d.y)>.9f?V3{1,0,0}:V3{0,1,0})),y=armed::cross(x,d);float a=armed::any(0,6.28f),q=(.024f+gun.spread*.30f)*__builtin_sqrtf(armed::dice.next());d=armed::unit(d+x*(q*cosf(a))+y*(q*sinf(a)));} // the same fan as in shoot()
  auto stop=armed::trace(shot.origin,d,gun.range);
  raid::shot(shot.origin,d,stop.far,shot.gun!=1);
 }
 gifts::finish(shot.gun,remaining==0);gifts::owner=gifts::local;
 auto r=horde::response;
 p.result.fire=shot.id;p.result.hit+=r.count+(r.marker!=horde::Response::None);
 p.result.kill+=r.kills;p.result.head+=r.heads;

 horde::response=local;horde::lastHit=last;armed::now=weapon;armed::harmNow=harm;raid::director.salvo=salvo;
}
static void command(int index,const Command& cmd,uint64_t seq){
 auto& p=players[index];double now=seconds();
 if(!inMission||cmd.runId!=mission||seq<=p.seq||!cmd.soldier.valid())return;
 auto& s=cmd.soldier;
 if(!raid::cine&&raid::phase!=raid::Quiet_){
  V3 start=p.present?p.latest.at:raid::camp;
  float dist=armed::size(s.at-start);
  if(!p.present&&dist>25)return;
  if(p.present&&dist>3+30*std::min(2.,now-p.updated))return;
 }
 auto& b=gifts::party[index];
 if(!p.equipped(s.gun)){
  if(armed::size(s.at-raid::pegPose(s.gun).p)>3.5f)return;
  (s.gun==1||s.gun==4?p.secondary:p.primary)=s.gun;p.ammo[s.gun]=armed::guns[s.gun].mag;
 }
 if(!p.seq)p.flares=cmd.flares;
 p.seq=seq;p.update(s);p.protectedUntil=0;gifts::linkGrace[index]=false;
 b.active=true;b.at=s.at;b.gun=s.gun;b.air=s.air;b.sprinting=s.run>.46f;
 if(b.hp<=0)return;
 if(cmd.ticket)b.choose(cmd.ticket,cmd.choice);
 for(int j=2;j>=0;j--){
  if(s.fire<=U(j))continue;
  U id=s.fire-j;auto& shot=cmd.shots[id%3];
  if(id>p.fired&&id==shot.id){p.fired=id;remoteShot(p,shot);}
 }
 if(p.signal!=cmd.signal){p.signal=cmd.signal;raid::signalPostAt(s.at);}
 if(p.flares!=cmd.flares){p.flares=cmd.flares;if(p.flaresSent<gifts::flaresEach){++p.flaresSent;V3 d=gifts::flareWay(cmd.flares,s.yaw);gifts::sendFlare(V3{s.at.x,s.eye-.10f,s.at.z}+d*.6f,d,index);}}

}
static void broadcast(Type t,const void* data,int size){
 for(int i=1;i<4;i++)if(link.peers[i].live)link.sendTo(i,t,data,size);
}
static Scoreboard standings(double now){
 Scoreboard board{};
 if(!link.live())return board;
 if(!link.server){
  board=scores.latest;
  // Show the host and our own seat immediately while awaiting the first board.
  board.mask|=1u|(1u<<link.slot);
  board.rows[link.slot].name=scores.mine;
  if(now-link.peers[0].last>2)for(auto& row:board.rows)row.ping=0;
  return board;
 }
 board.run=mission;
 for(int i=0;i<4;i++){
  auto& peer=link.peers[i];if(i&&!peer.live)continue;
  auto& row=board.rows[i];board.mask|=1u<<i;
  row.name=i?scores.names[i]:scores.mine;
  if(i&&peer.rtt>0&&now-peer.measuredAt<2.5)
   row.ping=uint16_t(std::max(1,int(peer.rtt*1000+.5)));
  auto& b=gifts::party[i];
  if(inMission&&b.active){
   row.kills=uint32_t(std::max(b.total,0));
   row.damage=uint32_t(std::clamp(b.damageDealt+.5,0.,double(UINT32_MAX)));
   auto brief=[](unsigned n){return uint16_t(std::min(n,65535u));};
   unsigned rounds=0;for(int g=0;g<armed::gunsN;g++)rounds+=b.expended[g];
   row.heads=brief(b.heads);row.runes=brief(b.level);row.rounds=brief(rounds);
  }
 }
 return board;
}
static void publishScores(){
 if(!link.live())return;
 double now=seconds();if(now<scores.next)return;
 if(link.server){
  scores.next=now+.25;
  if(count()>1){
   auto board=standings(now);
   broadcast(Standings,&board,sizeof board);
  }
 }else{
  // Retransmit a lost name without tying it to the 30 Hz input stream.
  scores.next=now+2;
  if(!myToken)randombytes_buf(&myToken,sizeof myToken);
  link.put(0,Identity,Who{scores.mine,myToken});
 }
}
static World snapshot(){
 World w{};w.map=island;w.runId=mission;w.team[0]=mine();w.mask=1;
 for(int i=1;i<4;i++)if(players[i].present){
  w.mask|=1u<<i;w.team[i]=players[i].latest;w.results[i]=players[i].result;
 }
 for(int i=0;i<4;i++){
  auto& b=gifts::party[i];w.builds[i]={b,b.hp,b.fire,b.harvest,b.chain,b.shield,int(mn(99999,b.streak)),{}};memcpy(w.builds[i].fed,b.fed,sizeof b.fed);
 }
 w.set=rules::now;for(int i=0;i<4;i++)w.down[i]=Byte(clamp(gifts::party[i].down*.1f,0,1)*(gifts::party[i].hp<=0?100:0));
 w.storm=gifts::stormTime;
 w.phase=raid::phase;w.hp=horde::health;w.killed=horde::killed;w.heads=horde::heads;
 auto& r=raid::route;w.belief=r.belief;w.held=r.held;w.stand=r.stand;w.limit=r.limit;
 for(int i=0;i<3;i++){w.reward[i]=r.posts[i].reward;w.won[i]=r.posts[i].won;}
 w.aboard=raid::aboard;w.mastery=armed::mastery;w.cool=raid::tide.cool;
 w.hour=player.hour;w.rain=player.rain;w.wind=player.wind;w.cloud=player.cloud;w.mist=player.mist;
 w.camp=raid::camp;w.pad=raid::pad;return w;
}
static Byte normalized(float a){return Byte(clamp(a)*255+.5f);}
static void sendCrowd(){
 Pack pack{};pack.runId=mission;
 auto flush=[&]{if(pack.count)broadcast(Crowd,&pack,offsetof(Pack,item)+pack.count*sizeof(Infected));pack.count=0;};
 for(int i=0;i<horde::most;i++){
  auto& z=horde::zed[i];if(!raid::lives(z)&&z.s!=horde::Falling)continue;
  auto& b=pack.item[pack.count++];
  b.at=z.p;b.tint=z.tint;b.id=i;b.yaw=int16_t(armed::man::round_(z.yaw)*10430);
  b.look=Byte((z.who&3)|z.kind<<2|z.shirt<<4);b.skin=Byte((z.sick?1:0)|(z.eaten?2:0)|(z.chilled?4:0)|(z.mind.dragged?8:0)|(z.who>>2&7)<<4);b.tall=normalized(z.tall-.5f);b.mood=z.s;
  b.going=normalized(z.going/12);b.phase=normalized(z.phase);b.time=normalized(z.t);
  // Chase has no strike clock. Send its one-shot pose in that slot and
  // the mirror bit in the unused top bit of skin, without growing the packet.
  if(z.s==horde::Chase){
   b.time=Byte((int(z.action.take)<<5)|int(clamp(z.action.phase)*31+.5f));
   if(z.action.flip)b.skin|=128;
  }
  // Use the existing spare byte for intent, leading shoulder and
  // takeoff progress. The host remains authoritative for all hits.
  int leap=z.mind.leap<0?0:1+int(clamp(z.mind.leap/1.6f)*30+.5f);
  b.gesture=Byte(int(z.mind.mood)|(z.mind.flank<0?4:0)|(leap<<3));
  b.prone=normalized(z.mind.prone);b.fall=normalized(z.slip.weight);
  b.flags=(z.slip.down?1:0)|(z.slip.side<0?2:0)|(z.crawl>0?4:0)|(z.mind.heavy?8:0)|
     (z.s==horde::Falling&&z.fall>=0&&horde::fall[z.fall].headHit?16:0);
  b.damage=normalized(z.hp/255);if(z.mind.friendId>=0)b.flags|=32;if(z.mind.frozen)b.flags|=64;if(gifts::wild&&z.mind.burn>0)b.flags|=128;
  if(pack.count==groupSize)flush();
 }
 flush();
}
static void crowdUpdate(const Message& m,int n){
 if(n<int(offsetof(Pack,item))||n>sizeof(Pack))return;
 Pack pack{};memcpy(&pack,m.data,n);
 if(pack.runId!=mission||pack.count<1||pack.count>groupSize||
    n!=offsetof(Pack,item)+pack.count*sizeof(Infected))return;
 double now=seconds();
 for(int j=0;j<pack.count;j++){
  auto& b=pack.item[j];if(b.id>=horde::most||!point(b.at)||b.look>>7||
    b.mood<horde::Chase||b.mood>horde::Falling)continue;
  auto& g=ghosts[b.id];if(g.seq>=m.seq)continue;
  auto& z=horde::zed[b.id];
  bool fresh=z.tint!=b.tint||z.s==horde::Gone||z.s==horde::Piece;
  if(fresh&&b.mood==horde::Falling)continue;
  if(fresh){
   if(z.fall>=0&&horde::fall[z.fall].who==b.id)horde::fall[z.fall].on=false;
   z=horde::Zed();z.s=horde::Chase;z.p=b.at;z.tint=b.tint;z.body=horde::buildType(z.tint);z.who=(b.look&3)|(b.skin>>4&7)<<2;if(z.who>=horde::castN)z.who=0;z.shirt=b.look>>4&7;
   z.mind.on=true;z.mind.sees=false;z.tall=.5f+b.tall/255.f;z.yaw=b.yaw/10430.f;
   auto save=horde::dice;horde::dice.v=hash1(z.tint);horde::vary(z);horde::dice=save;
   z.phase=b.phase/255.f;z.kindWas=z.kind=b.look>>2&3;
  }
  g={b.at,b.yaw/10430.f,m.seq,now};
  if(!raid::lives(z))continue;
  if(!fresh&&(b.damage+1<normalized(z.hp/255)||b.mood==horde::Falling)){
   bool head=b.flags&16;auto at=z.b[head?horde::Head:horde::Chest].p;auto dir=armed::unit(at-armed::eyeAt());
   if(horde::goreLevel)horde::wound(z,head?horde::Head:horde::Chest,at+V3{armed::any(-.10f,.10f),armed::any(-.12f,.10f),0}-dir*.10f,.05f);
   horde::spray(at,dir,head?1.5f:1,b.id);horde::voice(b.mood==horde::Falling?2:5,z,.8f);
   if(b.mood==horde::Falling){int before=horde::killed;horde::drop(b.id,at,dir,head?3.4f:2,head);horde::killed=before;continue;}
  }
  if(z.s!=b.mood&&b.mood==horde::Swipe)horde::voice(1,z,.8f);
  float drift=b.phase/255.f-z.phase;drift-=floorf(drift+.5f);
  z.phase+=drift*.45f;z.phase-=floorf(z.phase);
  z.s=horde::Mood(b.mood);z.hp=float(b.damage);z.kind=b.look>>2&3;z.sick=b.skin&1;z.eaten=b.skin&2;z.chilled=b.skin&4;z.mind.dragged=b.skin&8;z.going=b.going*12.f/255;
  if(z.s==horde::Chase){
   z.action.take=armed::motion::Take(b.time>>5);z.action.flip=(b.skin&128)!=0;
   z.action.phase=(b.time&31)/31.f;
  }else{z.action={};z.t=b.time/255.f;}
  z.mind.prone=b.prone/255.f;z.mind.heavy=b.flags&8;z.mind.friendId=(b.flags&32)?0:-1;z.mind.frozen=b.flags&64;z.mind.burn=gifts::wild&&(b.flags&128)?1:0;z.crawl=(b.flags&4)?1:0;
  z.mind.mood=horde::Will(b.gesture&3);z.mind.flank=b.gesture&4?-.7f:.7f;
  int leap=b.gesture>>3;z.mind.leap=leap?(leap-1)*(1.6f/30.f):-1.f;
  z.slip.down=b.flags&1;z.slip.weight=b.fall/255.f;z.slip.side=(b.flags&2)?-1:1;
  z.slip.span=z.slip.down?1.43f:.64f;z.slip.time=z.slip.weight>0?z.action.phase*z.slip.span:-1.f;
 }
}
static void animateCrowd(float dt){
 double now=seconds();horde::alive=0;
 for(int i=0;i<horde::most;i++){
  auto& z=horde::zed[i];if(!raid::lives(z))continue;
  auto& g=ghosts[i];if(!g.seq||now-g.updated>1.1){z.s=horde::Gone;continue;}
  float k=1-expf(-dt*21);auto next=armed::lerp(z.p,g.at,k);z.v=(next-z.p)*(1/mx(dt,.001f));z.p=next;
  z.yaw+=armed::man::round_(g.yaw-z.yaw)*k;z.age+=dt;z.t+=dt;
  if(z.mind.leap>=0)z.mind.leap+=dt;
  if(z.action.take!=armed::motion::Jog&&!z.mind.frozen){
   float span=z.action.take==armed::motion::Trip||z.action.take==armed::motion::Catch?
        z.slip.span:z.action.take==armed::motion::Reverse?.51f:z.action.take==armed::motion::Jump?1.5f:.38f;
   z.action.phase=mn(1,z.action.phase+dt/span);
   z.slip.time=z.action.phase*z.slip.span;
  }
  z.away=armed::size(z.p-raid::me());z.mind.look=z.p+V3{2*sinf(z.yaw),1.45f,-2*cosf(z.yaw)};
  if(z.away<30&&(z.call-=dt)<0){horde::voice(0,z,.86f);z.call=horde::any(3,11);}
  horde::alive++;
 }
}
static void resetRun(){
 for(auto& p:players)p=Person{};
 for(auto& g:ghosts)g=Replica{};
 for(auto& c:armed::man::squadmates)c={};
 link.ticker.clear(-1);history.reset();scores.resetRun(0);
 for(auto& protected_:gifts::linkGrace)protected_=false;
 input={};sentFx=fxTop=0;fxSeen=0;roster=0;nextEffects=nextCrowd=0;
}
static bool savedFirst=false;
static State home{};
static char homeName[28];
static void strikeStage();static bool advancedMenu();
static void launch(U map,U run){
 strikeStage();
 if(!inMission&&!pending){
  saveGame();home=player;savedFirst=firstWalk;
  if(hollows::stand(home.x,home.z,feet).under)home.fixed|=2;
  snprintf(homeName,sizeof homeName,"%s",worlds.empty()?"Veyra":worlds[0].name);
 }
 if(raid::on)raid::leave();
 resetRun();inMission=false;pending=true;mission=run;island=map;scores.resetRun(run);
 closeMenu();showMap=0;hintLater=false;
 if(seed!=map){snprintf(comingName,28,"The Pale Shore");sailTo(map);}
}
static void beginHost(U testMap=0){
 if(!link.server||pending||worldBusy||islandAsked)return;
 U run=randombytes_random()|1u;
 (void)testMap;rules::now=rules::wanted;launch(paleKey,run); // one island for everyone, every time
}
static void leave(const char* reason);
static void enter(){
 if(!pending||!link.live()||worldBusy||islandAsked)return;
 pending=false;raid::begin(mission);
 if(!raid::on){pending=true;leave("Mission unavailable");return;}
 inMission=true;startedAt=seconds();endedAt=0;gifts::local=gifts::owner=link.slot;gifts::client=guest();gifts::farHit=link.server?[](int who,bool dead){auto& r=players[who&3].result;++r.hit;r.kill+=dead;}:nullptr;horde::nearestSoldier=link.server?gifts::target:nullptr;
 gifts::fedElsewhere=link.server?[](int who,int gun,float share){auto& p=players[who&3];int full=armed::guns[gun].mag;p.ammo[gun]=std::max(p.ammo[gun],std::min(full,p.ammo[gun]+int(ceilf(full*share))));p.refed[gun]=seconds();}:nullptr;
 raid::mateAt=[](int i,float& yaw,float& pitch){auto& s=players[i&3].shown;yaw=s.yaw;pitch=s.pitch;return s.at;};
 raid::visibleToGuest=link.server?guestCanSee:nullptr;
 raid::staredByGuest=link.server?[](V3 at){for(int i=1;i<4;i++)if(players[i].present&&gifts::party[i].hp>0){auto& s=players[i].latest;V3 d=at+V3{0,1.3f,0}-V3{s.at.x,s.eye,s.at.z};float l=armed::size(d);if(l<75&&armed::dot(d*(1/mx(.1f,l)),V3{sinf(s.yaw)*cosf(s.pitch),sinf(s.pitch),-cosf(s.yaw)*cosf(s.pitch)})>.77f)return true;}return false;}:nullptr;
 raid::askFlare=guest()?[](V3 d){input.flares=gifts::flareCount(input.flares,d);}:nullptr;
 // Each player starts equipped so late arrivals can immediately defend themselves.
 for(bool& h:armed::have)h=true;
 armed::next_=0;if(raid::waking())raid::wakeUp();else armed::bring(true);armed::notifyShot=fire;
 if(guest()){
  auto spawn=raid::lab?raid::fromLab(raid::standIn(link.slot)):raid::atCamp({link.slot==1?-1.35f:link.slot==2?1.35f:0.f,0,link.slot==3?3.f:1.35f});
  if(!raid::waking()){player.x=spawn.x;player.z=spawn.z;resetMotion();}
  armed::struck=nullptr;armed::strike_=nullptr;horde::bite=nullptr;
 }
 input.runId=mission;input.soldier=mine();lastScene=seconds();
}
static void closeRoom();
static void leave(const char* reason=nullptr){
 closeRoom();
 if(hostActivity)hostActivity(false);
 gateway.stop();forwardTarget.reset();link.stop();radio.end();scores.clear();muting=online=false;notice=reason;fatal=nullptr;
 horde::nearestSoldier=nullptr;raid::visibleToGuest=nullptr;raid::staredByGuest=nullptr;raid::askFlare=nullptr;raid::mateAt=nullptr;armed::notifyShot=nullptr;gifts::farHit=nullptr;gifts::fedElsewhere=nullptr;for(auto& b:foley::burners)b.want.store(0);
 if(raid::on&&inMission)raid::leave();
 if(inMission||pending){
  returningHome=true;menu=1;showMap=0;turnTo(PageStart);
 }
 pending=inMission=false;mission=island=0;stateSeq=0;resetRun();
 if(reason)panelRequested=true;
}
static void restore(){
 if(!returningHome||worldBusy||islandAsked)return;
 if(seed!=home.key){snprintf(comingName,28,"%s",homeName);sailTo(home.key,&home);return;}
 player=home;startBelow=player.fixed&2;player.fixed&=1;firstWalk=savedFirst;
 resetMotion();returningHome=false;sel=firstWalk?RowNew:RowWalk;
}
static bool host(bool internet,bool tailnet=false,bool forwarded=false){
 if(tailnet||forwarded)internet=false;
 leave();if(!link.open(nullptr,!internet&&!forwarded,tailnet,forwarded)){notice=link.error;return false;}
 if(hostActivity)hostActivity(true);
 online=internet;if(internet)gateway.start(link.port);
 radio.active=radio.init();return true;
}
static bool receiveHost(){
 leave();if(!link.waitForHost()){notice=link.error;return false;}
 online=true;gateway.start(link.port);radio.active=radio.init();return true;
}
static bool join(const std::string& code){
 Invite invite;
 if(code.size()>4&&code[0]=='V'&&strchr("SGT",code[1])&&code[2]>='1'&&code[2]<='9'&&code[2]!=inviteAge&&code[3]=='-'){ // whatever its kind, a code of another generation speaks to another game
  notice="Different version. Everyone needs Veyra " VEYRA_VERSION ".";return false;}
 if(!invite.decode(code)){notice="That code is incomplete or invalid.";return false;}
 leave();if(!link.open(&invite)){notice=link.error;return false;}
 radio.active=radio.init();return true;
}
static void apply(const World& w,uint64_t seq){
 if(seq<=stateSeq||!w.valid())return;
 stateSeq=seq;lastScene=seconds();
 if(mission!=w.runId){
  if(islandAsked||worldBusy)return;
  rules::now=w.set;launch(w.map,w.runId);return;
 }
 if(!inMission||island!=w.map)return;
 if(armed::size(w.camp-raid::camp)>.1f||armed::size(w.pad-raid::pad)>.1f){
  fatal="Island mismatch. Use the same game build.";return;
 }
 roster=w.mask;
 for(int i=0;i<4;i++)if(i!=link.slot){
  if(w.mask&(1u<<i))players[i].update(w.team[i]);
  else if(players[i].present){players[i]={};radio.reset(i);}
 }
 auto& old=players[link.slot].result;auto& fresh=w.results[link.slot];
 if(fresh.hit>old.hit)horde::response.hit(fresh.kill>old.kill,fresh.head>old.head);
 old=fresh;
 auto& mine_=gifts::self();auto& progress=w.builds[link.slot];
 if(!(w.mask&(1u<<link.slot)))return;
 if(mine_.hp>progress.hp+.1f){horde::hurt=.51f;horde::sting=1;horde::sinceHurt=0;foley::send(foley::Thud,.47f,.8f);}
 // The paper answers only to the choice we asked for. A resync, a rejoin or a
 // repeated message changes the build in silence.
 if(input.ticket&&progress.deck.level==mine_.level+1&&input.ticket==mine_.serial&&input.choice>=0&&input.choice<mine_.offered()){
  int o=mine_.option[input.choice];raid::handTaken(o,o<gifts::Count?progress.deck.rank(o):0,mine_.option,mine_.offered(),input.choice);
 }
 if(input.ticket!=progress.deck.serial||!progress.deck.pending){input.ticket=0;raid::hand.sent=-1;}
 for(int i=0;i<4;i++){
  auto& b=gifts::party[i];const auto& u=w.builds[i];b.active=w.mask&(1u<<i);if(!b.active)continue;
  static_cast<gifts::Deck&>(b)=u.deck;b.hp=u.hp;b.fire=u.fire;b.harvest=u.harvest;b.shield=u.shield;b.streak=u.streak;
  b.chain=u.chain;b.at=w.team[i].at;b.down=w.down[i]*.1f;
  if(i==link.slot){for(int g=0;g<armed::gunsN;g++)if(u.fed[g]!=b.fed[g]){bool late=b.fedKnown;b.fed[g]=u.fed[g];if(late)gifts::feed(i,g,b.val(gifts::Headhunter));}b.fedKnown=true;}
 }
 {float d=w.storm-gifts::stormTime;gifts::stormTime+=absf(d)>.35f?d:d*.12f;} // drift towards the host's clock, never jump
 horde::health=mine_.hp;horde::killed=w.killed;horde::heads=w.heads;
 auto& r=raid::route;r.belief=armed::belief=w.belief;r.held=w.held;r.limit=w.limit;r.stand=w.stand;
 raid::aboard=w.aboard;raid::tide.cool=w.cool;
 if(armed::mastery!=(w.mastery&3)){r.rankTime=3.4f;armed::mastery=w.mastery&3;}
 for(int j=0;j<3;j++){
  auto& post=r.posts[j];post.won=w.won[j]!=0;
  post.reward=w.reward[j];
  raid::thing[raid::Post0+j].glow=post.reward>=0?0:post.won?1.2f:.18f;
 }
 raid::updateReload();raid::director.armed=true;raid::director.hall=raid::underground();
 player.hour=w.hour;player.rain=w.rain;player.wind=w.wind;player.cloud=w.cloud;player.mist=w.mist;
 if(raid::phase!=w.phase&&!raid::cine&&!(raid::phase==raid::Quiet_&&w.phase==raid::Breaking)){ // the ending runs by itself once it has begun
  raid::phase=raid::Phase(w.phase);raid::clock_=0;raid::hush();
  if(w.phase==raid::Heart)for(int k:{raid::Hold1,raid::Hold2,raid::Hold3})raid::say(k);
  if(w.phase==raid::Breaking){raid::depart(w.aboard);return;}
  if(w.phase==raid::Dead){
   armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);
  }
 }
}
static bool simple();static void hearLobby(int,Type,const Message&,int);static void pollLobby();static void tellLobby();static void toLobby();static bool lookBack(const char*);static void pollReturn();static void stopReturn();
static void pollSession(){
 pollReturn();
 if(!connected())return;
 bool waitingForHost=link.waiting;
 gateway.pollGateway();
 if(forwardHost())forwardTarget.poll();
 link.pump([](int i,Type type,const Message& msg,int n){
  if(type==Welcome||type==Bye){
   if(type==Bye&&link.server&&i>0&&inMission&&tokens[i]&&gifts::party[i].level){auto& k=kept[keptAt++%6];k.token=tokens[i];k.build=gifts::party[i];}
   tokens[i]=0;
   scores.resetSlot(i);radio.reset(i);players[i]={};gifts::linkGrace[i]=false;if(link.server&&i>0){gifts::party[i]={};gifts::party[i].rng=hash1(mission+i);}
   if(inMission)announce(type==Welcome?"A soldier joined":"A soldier left");
  }else if(link.server&&type==Identity){
   Who who;if(!msg.read(who,n)||!who.token)return;
   Message plain;plain.seq=msg.seq;memcpy(plain.data,&who.name,sizeof who.name);scores.identify(i,plain,sizeof who.name);
   if(tokens[i]!=who.token){tokens[i]=who.token;
    // Back before the old place was given up: move everything over and close it.
    for(int j=1;j<4;j++)if(j!=i&&tokens[j]==who.token&&link.peers[j].used){
     if(inMission){Kept& k=kept[keptAt++%6];k.token=who.token;k.build=gifts::party[j];}
     link.ticker.clear(j);link.peers[j]=Peer();tokens[j]=0;scores.resetSlot(j);radio.reset(j);players[j]={};gifts::linkGrace[j]=false;gifts::party[j]={};gifts::party[j].rng=hash1(mission+j);
    }
    if(inMission)for(auto& k:kept)if(k.token==who.token){auto& b=gifts::party[i];b=k.build;b.down=0;b.grace=3;b.active=false;k.token=0;announce("A soldier is back");break;}}
  }else if(type==Ready||type==Lobby||type==Removed)hearLobby(i,type,msg,n);
  else if(guest()&&type==Standings){
   auto old=scores.latest.mask;
   if(scores.receive(link.slot,mission,msg,n)){
    for(int j=1;j<4;j++)if((old&(1u<<j))&&!scores.latest.present(j))radio.reset(j);
   }
  }else if(type==Voice)radio.receive(link,i,msg,n);
  else if(link.server&&type==Input&&inMission){
   Command cmd;if(msg.read(cmd,n))command(i,cmd,msg.seq);
  }else if(guest()&&type==Scene){
   World state;if(msg.read(state,n))apply(state,msg.seq);
  }else if(guest()&&inMission&&type==Effects){
   Bursts events{};if(n<int(offsetof(Bursts,events))||n>int(sizeof events))return;
   memcpy(&events,msg.data,n);
   if(events.runId!=mission||events.count<1||events.count>burstMost||n!=offsetof(Bursts,events)+sizeof(gifts::Event)*events.count)return;
   for(int j=0;j<events.count;j++){
    auto& e=events.events[j];
    if(e.kind>=gifts::Effects||(e.body!=gifts::nobody&&e.body>=horde::most)||e.who>=4||e.card>gifts::Count||!point(e.a)||!point(e.b))continue;
    if(freshEvent(e.id))gifts::show(e);
   }
  }else if(guest()&&inMission&&type==Crowd)crowdUpdate(msg,n);
 });
 if(removed){removed=false;leave("The host removed you from the squad.");return;}
 if(!connected()){bool back=lookBack(link.error);auto why=link.error;leave(why);if(back){notice="Connection lost. Finding your squad...";}else stopReturn();return;}
 if(leaveMission){leaveMission=false;toLobby();}
 pollLobby();if(!connected())return;tellLobby();
 if(waitingForHost&&!link.waiting&&advancedMenu()){sel=RowVoice;online=false;notice=nullptr;}
 if(menu&&page==PageSquad&&sel==RowReply&&!canReply()){sel=RowVoice;notice=nullptr;}
 if(fatal){leave(fatal);return;}
 if(link.server&&inMission){
  raid::director.soldiers=combatants();
  double now=seconds();
  for(int i=1;i<4;i++)gifts::linkGrace[i]=link.peers[i].live&&players[i].interrupted(now);
 }
 publishScores();radio.flushGaps(link);radio.send(link);
}
static void publish(float dt){
 if(!inMission||!link.live())return;
 for(int i=0;i<4;i++)players[i].animate(i,dt);
 double now=seconds();gifts::relayed=link.server&&count()>1;
 if(guest()&&now-lastScene>(simple()?6:12)){bool back=lookBack("Lost connection to host");leave("Host stopped sending the mission.");if(back)notice="Connection lost. Finding your squad...";return;}
 // Stage the freshest state every tick. The socket worker paces Scene
 // and Input independently of rendering. Voice and effects stay separate.
 if(link.server){
  if(count()==1)return;
  history.record(now);
  auto w=snapshot();broadcast(Scene,&w,sizeof w);
  if(now>=nextEffects){
   nextEffects=now+1./30;
   // Everything new, with the last few again in case that packet was lost.
   for(int packet=0;packet<3&&gifts::emitted>sentFx;packet++){
    static Bursts pack;pack.runId=mission;pack.count=0;
    U start=sentFx>5?sentFx-5:1;if(gifts::emitted-start>=U(gifts::ringN))start=gifts::emitted-gifts::ringN+1;
    U j=start;for(;j<=gifts::emitted&&pack.count<burstMost;j++)pack.events[pack.count++]=gifts::outgoing[j%gifts::ringN];
    broadcast(Effects,&pack,offsetof(Bursts,events)+pack.count*sizeof(gifts::Event));sentFx=j-1;gifts::sentUpTo=sentFx;
   }
  }
  if(now>=nextCrowd){
   nextCrowd+=1./16;
   if(nextCrowd<=now)nextCrowd=now+1./16;
   sendCrowd();
  }
 }else{
  if(raid::hand.sent>=0&&!input.ticket&&gifts::self().pending){input.choice=raid::hand.sent;input.ticket=gifts::self().serial;}
  input.soldier=mine();link.put(0,Input,input);
 }
}
static bool action(int k){
 if(!guest()||!inMission)return false;
 if(k=='F')++input.signal;
 else return false;
 return true;
}
}
