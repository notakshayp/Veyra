#pragma once
#include "director.h"
// They cannot see. Everything they know of the player is what they heard, and
// where. Left in peace they stand, sway and wander. A sound makes them listen;
// enough of it brings them, to the place it came from. How they walk, run, climb
// and strike is horde/crowd.h; here is only what they want.
namespace raid{
using horde::Zed;using horde::zed;using horde::most;using armed::V3;using armed::Q;using armed::any;using armed::size;using armed::unit;
struct Den{float x,z;int n;bool caller=false,out=false;float wake=0;V3 heard{};
 void hear(V3 p,float gain){if(gain>0){wake=mn(2,wake+gain);heard=p;}}
};static std::vector<Den> dens;static int hunting=0,called=0;
// Offscreen arrivals spend a bounded response to actual sound. Pacing
// limits the response, and never supplies a target or an alert by itself.
struct Trail{V3 at;float reach=0,ttl=0;int left=0;};
static Trail trail;
static void broadcast(V3 at,float radius){
 if(radius<36)return;
 int limit=radius>82?director.scaled(130,52):radius>60?director.scaled(110,40):director.scaled(28,12);
 int response=radius>82?director.scaled(24,8):radius>60?director.scaled(17,6):director.scaled(8,3);
 trail={at,radius,11.f,int(mn(limit,trail.left+response))};
}
static bool lives(const Zed&z){return z.s>=horde::Chase&&z.s<=horde::Swipe;}
static V3 me(){return{player.x,feet,player.z};}
static void voice(int kind,V3 p,float gain,float rate=1){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);if(len(x,y)<180)foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
static void rouse(Zed&z,V3 at,float k){ // it heard something, there
 if(!lives(z)||!z.mind.on)return;auto&m=z.mind;m.wake=mn(2.2f,m.wake+k);m.heard=at+V3{any(-1,1),0,any(-1,1)}*(.06f*size(at-z.p));m.since=0;if(m.mood==horde::Rest&&m.wake>.22f){m.mood=horde::Listen;m.t=any(5.f,9.f);horde::voice(4,z,.8f);}
 if(m.wake>=1&&(m.mood==horde::Rest||m.mood==horde::Listen)){m.relay=true;m.sleeper=false;m.mood=m.caller?horde::Call:horde::Hunt;m.t=m.caller?1.7f:0;if(m.caller){voice(foley::PaleCall,z.p,1.04f);}else horde::voice(0,z,.81f);}}
static void noise(V3 at,float reach,float loud){if(loud>=1)broadcast(at,reach);for(auto&z:zed)if(lives(z)){float d=size(z.p-at);if(d<reach)rouse(z,at,loud*(1-d/reach));}
 for(auto&d:dens)if(!d.out&&d.n>0){float r=len(d.x-at.x,d.z-at.z);if(r<reach)d.hear(at,loud*(1-r/reach));}}
// Only real movement attracts a patrol. Silent steps never spend this budget.
static float stepsToPatrol=0;
static void footNoise(V3 at,bool sprint,bool quiet){
 if(quiet&&!sprint)return;
 noise(at,sprint?39.f:12.f,sprint?.88f:.38f);
 if(!director.armed||director.beat==Relief||director.hall||hunting>director.scaled(18,8))return;
 stepsToPatrol+=sprint?3.f:1.f;
 if(stepsToPatrol>=9){
  stepsToPatrol=0;
  if(trail.left<=0)trail={at,sprint?74.f:56.f,6.f,sprint?director.scaled(18,6):director.scaled(10,4)};
 }
}
static bool reportAt(V3 at,int gun,float scale=1){
 Hearing h=reachOf(gun);h.wake*=scale;h.turn*=scale;broadcast(at,h.wake);bool woke=false;
 for(auto&z:zed)if(lives(z)){
  float k=strength(h,size(z.p-at));if(k>0){auto mood=z.mind.mood;rouse(z,at,k);woke|=mood!=z.mind.mood;}
 }
 for(auto&d:dens)if(!d.out&&d.n>0)d.hear(at,strength(h,len(d.x-at.x,d.z-at.z)));
 return woke;
}
static bool free_(float x,float z){return !nearTrunk(x,z,.35f)&&waterAt(x,z)-ground(x,z)<.5f&&slopeAt(x,z)<1.0f;}
static Zed* spawn(float x,float z,bool caller=false){
 float q=any(0,1);
 float speed=q<.14f?any(2.5f,3.4f):q<.64f?any(4.1f,5.35f):any(5.4f,6.85f);
 int k=horde::add(x,z,speed,true);if(k<0)return nullptr;auto&b=zed[k];b.mind=horde::Mind();b.mind.on=true;b.mind.memory=any(22,32);b.mind.charging=q>=.84f;
 b.mind.heavy=b.body==horde::Brute||b.body==horde::Stout;b.mind.flank=any(-1,1);
 b.hp=horde::maxHealth(b.body);
 if(b.body==horde::Brute){b.pace=any(3.35f,4.15f);b.mind.memory+=6;b.mind.charging=false;}
 if(b.body==horde::Stout){b.pace=any(3.2f,4.7f);b.mind.charging=false;}
 if(b.body==horde::Tall)b.pace=any(5.45f,6.55f);
 b.mind.sees=false;b.mind.caller=caller;b.mind.home=b.mind.goal=b.p;b.mind.t=any(0,3);b.yaw=b.mind.face=any(0,TAU);b.away=len(x-player.x,z-player.z);horde::pose(b,0);return &b;}
// Every live arrival passes this test, including every member of a pack.
static bool (*visibleToGuest)(float,float)=nullptr;
static bool hidden(float x,float z,bool below,float&y){
 float dx=x-player.x,dz=z-player.z,r=len(dx,dz);
 if(r<35.5f||absf(x)>3990||absf(z)>3990||(visibleToGuest&&visibleToGuest(x,z)))return false;
 float front=(dx*sin(player.yaw)-dz*cos(player.yaw))/r;
 if(below){
  if(!inRock(x,z))return false;
  auto st=hollows::stand(x,z,feet+1);
  if(!st.under||st.wall||st.roof-st.floor<2.4f||absf(st.floor-feet)>15)return false;
  y=st.floor;
  if(front>-.09f){
   bool occluded=false;
   for(float t=3;t<r-2;t+=2){
    float a=t/r;auto w=hollows::stand(player.x+dx*a,player.z+dz*a,mix(feet,y,a)+1);
    if(w.wall){occluded=true;break;}
   }
   if(!occluded)return false;
  }
 }else{
  if(inRock(x,z)||nearTrunk(x,z,.35f)||waterAt(x,z)-ground(x,z)>1.24f||slopeAt(x,z)>1)return false;y=horde::tread(x,z,feet);
  // Include a body-width margin even on an ultrawide screen.
  float hf=lensNow()*mx(1,float(width)/mx(1,height))*1.08f;
  float halfWidth=__builtin_sqrtf(mx(0,1-front*front))*r;
  if(front>-.09f&&(front>.53f||halfWidth<=(mx(0,front*r)+absf(y-eyeHeight)+3)*hf+2.5f)){
   bool behind=false;
   for(float t=3;t<r-3;t+=2){
    float a=t/r;if(ground(player.x+dx*a,player.z+dz*a)>mix(eyeHeight,y+2.6f,a)+.6f){behind=true;break;}
   }
   if(!behind)return false;
  }
 }
 for(auto&b:zed)if(lives(b)&&sq(b.p.x-x)+sq(b.p.z-z)<1.7f)return false;
 return true;
}
static bool underground(){return inRock(player.x,player.z)&&hollows::stand(player.x,player.z,feet).under;}
static int pack(int n,V3 source,float radius,bool rise=false){
 auto&d=director;bool below=underground();int made=0;
 d.side+=2.39996f;
 for(int trial=0;trial<(below?48:68)&&made<n;trial++){
  float a=player.yaw+d.side+trial*.53f,r=d.draw(38,below?54:58);
  for(int j=0;j<(below?6:10)&&made<n;j++){
   float x=source.x+sin(a)*r+d.draw(-6,6),z=source.z-cos(a)*r+d.draw(-6,6),y;
   if(len(x-source.x,z-source.z)>radius||!hidden(x,z,below,y)||size(V3{x,y,z}-source)>radius)continue;
   auto*b=spawn(x,z,!rise&&d.arrivals%29==17);
   if(!b)return made;b->p.y=y;b->mind.home=b->p;
   if(!made)voice(foley::Snarl,b->p,1.7f,.84f);
   ++made;++d.arrivals;b->mind.rise=rise?1.f:0;
   rouse(*b,source,1.3f);
   horde::pose(*b,0);
  }
 }
 return made;
}
static void think(Zed&z,float dt){
 auto&m=z.mind;const float S=z.tall;V3 target=horde::targetAt(z.p),to=target-z.p;float flat=len(to.x,to.z),d=size(to);m.t-=dt;m.since+=dt;m.wake=mx(0,m.wake-dt*(m.mood==horde::Hunt?.035f:.12f));if(m.rise>0)m.rise=mx(0,m.rise-dt*.9f);bool there=raidLives();
 if(m.burn>0){
  if(int(m.burn*9)!=int((m.burn-dt)*9)){
   auto&c=armed::bit(2,z.b[horde::Chest].p,{any(-.3f,.3f),any(.5f,2),any(-.3f,.3f)},.33f,.018f);
   c.r=2;c.g=.44f;c.b=.02f;c.glow=c.a=1;
  }
  z.hp-=19.f*mn(dt,m.burn);m.burn-=dt;
  if(z.hp<=0){horde::drop(int(&z-zed),z.b[horde::Chest].p,{0,-1,0},.8f);return;}
 }
 if(!m.sleeper)m.prone=mx(0,m.prone-dt*1.6f);
 if(m.warning>=0)m.warning+=dt;
 if(there&&d<1.7f&&m.mood<=horde::Listen)rouse(z,target,1.4f); // it felt you
 V3 ahead=armed::man::yawQ(z.yaw).turn({(float)sin(z.age*.4f+z.crook*9)*3,-.5f,5});
 switch(m.mood){
 case horde::Rest:m.sees=false;if(m.sleeper){m.want=0;m.goal=z.p;break;}if(m.t<0){m.roams=!m.roams;m.t=m.roams?any(5,14):any(.55f,1.8f);if(m.roams){for(int i=0;i<6;i++){V3 g=m.home+V3{any(-16,16),0,any(-16,16)};if(free_(g.x,g.z)){m.goal=g;break;}}}else m.face=z.yaw+any(-1.4f,1.4f);}
   m.want=0;if(m.roams){V3 g=m.goal-z.p;if(len(g.x,g.z)<1.2f)m.t=mn(m.t,0);m.want=.86f+.68f*(z.crook+.5f);}m.look=z.p+V3{0,1.45f*S,0}+ahead;break;
 case horde::Listen:{m.sees=false;m.want=0;m.goal=z.p;V3 h=m.heard-z.p;m.face=atan2(h.x,-h.z);if(len(h.x,h.z)>6&&m.wake>.12f){m.goal=m.heard;m.want=1.25f;}m.look=m.heard+V3{0,1.2f,0};if(m.t<0){m.mood=horde::Rest;m.t=any(1,4);m.roams=false;m.wake*=.5f;}break;}
 case horde::Hunt:{
  hunting++;
  if(m.relay){
   m.relay=false;
   for(auto&o:zed)if(&o!=&z&&lives(o)&&o.mind.mood<=horde::Listen&&size(o.p-z.p)<15){
    rouse(o,m.heard,1.04f);o.mind.relay=false;
   }
  }
  if(there&&flat<19&&m.warning<0){horde::voice(6,z,1.08f);m.warning=0;}
  if(flat>26)m.warning=-1;
  bool contact=there&&d<(z.body==horde::Tall?2.65f:2.2f);
  m.sees=contact;
  if(contact){m.since=0;m.heard=target;}
  if(m.since>m.memory){
   m.mood=horde::Listen;m.t=any(3,6);m.home=z.p;m.want=0;m.wake=.12f;break;
  }
  m.want=z.pace;m.goal=m.heard;m.look=m.heard+V3{0,1.4f,0};
  float remaining=size(m.heard-z.p);
  if(m.charging&&remaining<32&&remaining>5&&m.burst<4.f){m.burst+=dt;m.want=8.35f;}
  if(m.prone>0||m.rise>0)m.want=0;
  if(!m.sees&&remaining>14&&m.since<4&&absf(m.flank)>.4f){
   V3 dir=unit(V3{m.heard.x-z.p.x,0,m.heard.z-z.p.z});
   m.goal=m.goal+V3{-dir.z,0,dir.x}*(m.flank*mn(10,remaining*.24f));
  }
  if(!m.sees&&len(m.heard.x-z.p.x,m.heard.z-z.p.z)<.60f&&m.t<0){
   m.t=any(1.2f,2.8f);m.heard=z.p+V3{any(-9,9),0,any(-9,9)};horde::voice(0,z,1);
  }
  break;}
 case horde::Call:
  hunting++;m.sees=false;m.want=0;m.goal=z.p;m.face=atan2(to.x,-to.z);m.look=z.p+V3{0,9,0}+ahead*.3f;
  if(m.t<0){
   m.mood=horde::Hunt;m.caller=false;called++;
   // Pass on the last heard position. The scream itself is not a new target
   // for a hunter already on a trail.
   for(auto&o:zed)if(lives(o)&&o.mind.mood<=horde::Listen){
    float reach=size(o.p-z.p);
    if(reach<185)rouse(o,m.heard,2.35f*(1-reach/185));
   }
   for(auto&den:dens)if(!den.out){
    float reach=len(den.x-z.p.x,den.z-z.p.z);
    if(reach<185)den.hear(m.heard,2.35f*(1-reach/185));
   }
   if(director.beat!=Relief)pack(int(mn(director.scaled(14,5),mx(0,director.cap-horde::alive))),m.heard,185,true);
  }break;
 }}
static void people_(float dt,const V3*alarm=nullptr){
 if((trail.ttl-=dt)<=0)trail={};
 hunting=0;auto&D=director;
 float sectors[4]={};D.wall-=dt;D.wallBed-=dt;
 for(auto&z:zed)if(lives(z)&&z.mind.on){
  auto closest=horde::targetAt(z.p);if(len(z.p.x-closest.x,z.p.z-closest.z)>255&&z.mind.den<0){z.s=horde::Gone;continue;}
  think(z,dt);
  if(z.mind.mood==horde::Hunt&&z.away>30&&z.away<175){
   float theta=atan2(z.p.x-player.x,player.z-z.p.z)-player.yaw;
   int bin=int(fl((theta+PI*.25f)*4/TAU))&3;
   sectors[bin]+=30.f/z.away;
  }
 }
 if(!raidLives())return;
 if(D.wallBed<=0&&hunting>22){
  D.wallBed=D.draw(3.3f,6.1f);
  int k=int(std::max_element(sectors,sectors+4)-sectors);
  if(sectors[k]>4){
   float a=k*PI*.5f;
   foley::send(foley::Rush,mn(.72f,.013f*hunting),.94f,7*sin(a),7*cos(a),foley::Dead,1);
  }
 }
 if(D.wall<=0){
  // One distant voice at a time. Weight by the approaching group, and
  // choose a new direction and gap independently from the encounter RNG.
  static RNG voices{43651u};
  D.wall=1.65f+2.60f*voices.next();
  float total=0;for(float n:sectors)if(n>2)total+=n;
  float at=voices.next()*total;
  for(int k=0;k<4;k++)if(sectors[k]>2&&(at-=sectors[k])<0){
   float a=k*PI*.5f+.68f*(voices.next()-.5f);
   foley::send(foley::PaleHunt,mn(.41f,.066f*__builtin_sqrtf(sectors[k])),.94f+.13f*voices.next(),9*sin(a),9*cos(a),foley::Dead,1);
   break;
  }
 }
 int room=int(mn(D.cap-hunting,D.cap+28-horde::alive));
 if(D.armed&&D.pack<=0&&(alarm||trail.left>0)&&room>0){
  int need=int(mn(room,D.goal-hunting));
  if(need>0){
   int n=int(mn(need,D.beat==Surge||D.hall?D.scaled(14,4):D.scaled(9,3)));
   if(alarm)pack(n,*alarm,110,D.arrivals%5==2);
   else trail.left-=pack(int(mn(n,trail.left)),trail.at,trail.reach,D.arrivals%5==2);
  }
  D.pack=D.hall?.34f:D.beat==Surge?.36f:.62f;
 }
 if(D.hall)return;
 for(auto&d:dens){
  if(d.n<=0)continue;auto nearDen=horde::targetAt({d.x,feet,d.z});float r=len(d.x-nearDen.x,d.z-nearDen.z);d.wake=mx(0,d.wake-dt*.17f);
  if(!d.out&&r<205&&r>38&&horde::alive<D.cap+32&&((int(elapsed*60)+int(&d-dens.data()))%15==0)){
   int made=0;
   for(int t=0;t<40&&made<d.n&&horde::alive<D.cap+32;t++){
    float a=any(0,TAU),q=1.5f+any(0,1)*(3+1.4f*d.n),x=d.x+q*cos(a),z=d.z+q*sin(a),y;
    if(!hidden(x,z,false,y))continue;
    Zed*k=spawn(x,z,d.caller&&!made);if(!k)break;
    k->mind.den=int(&d-dens.data());made++;
    if(d.wake>.25f)rouse(*k,d.heard,d.wake);
    else if(!k->mind.caller&&any(0,1)<.14f){k->mind.sleeper=true;k->mind.prone=1;}
   }
   if(made){d.out=true;d.n=made;}
  }else if(d.out&&r>250){
   int n=0;
   for(auto&z:zed)if(lives(z)&&z.mind.den==int(&d-dens.data())){
    if(z.away<220){z.mind.den=-1;continue;}n++;z.s=horde::Gone;
   }
   d.n=n;d.out=false;
  }
 }
}
static void settle_(V3 camp,V3 heart,RNG&r,int soldiers){ // more people, more of them
 trail={};stepsToPatrol=0;dens.clear();auto in=[&](float a,float b){return a+(b-a)*r.next();};V3 way=heart-camp;float L=len(way.x,way.z);auto roomy=[&](float x,float z,float gap){if(absf(x)>3900||absf(z)>3900||relief(x,z)<1.2f||relief(x,z)>520||slopeAt(x,z)>.62f||waterAt(x,z)>relief(x,z)||inRock(x,z)||len(x-camp.x,z-camp.z)<95||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024]))return false;for(auto&d:dens)if(len(d.x-x,d.z-z)<gap)return false;return true;};
 int want=int(510*(.6f+.4f*soldiers));for(int t=0;t<60000&&(int)dens.size()<want;t++){bool near_way=dens.size()%4==0;float f=in(.08f,1.f),x,z;if(near_way){float s=in(-1,1);s=s*absf(s)*260;x=camp.x+way.x*f-way.z/L*s;z=camp.z+way.z*f+way.x/L*s;}else{x=in(-3850,3850);z=in(-3850,3850);}if(!roomy(x,z,near_way?66:99))continue;
  float k=r.next();dens.push_back({x,z,int(in(5,12.9f))+(k>.62f&&k<.74f?7:0),k>.84f});}
 for(int i=0;i<5;i++)for(int t=0;t<60;t++){float a=in(0,TAU),q=in(35,80),x=heart.x+q*(float)cos(a),z=heart.z+q*(float)sin(a);if(inRock(x,z)||slopeAt(x,z)>.8f)continue;dens.push_back({x,z,5,i==0});break;}}
}
