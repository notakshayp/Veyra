#pragma once
#include "director.h"
namespace gifts{static void allyAI(horde::Zed&,float);}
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
 if(director.beat==Relief&&!director.hall)limit=mn(limit,director.scaled(6,2)); // the ones in earshot have already come
 int response=radius>82?director.scaled(24,8):radius>60?director.scaled(17,6):director.scaled(8,3);
 trail={at,radius,11.f,int(mn(limit,trail.left+response))};
}
static bool lives(const Zed&z){return z.s>=horde::Chase&&z.s<=horde::Swipe;}
static bool meGone=false;static V3 meLay; // where he lies, once the camera is no longer on him
static V3 me(){return meGone?meLay:V3{player.x,feet,player.z};}
static void voice(int kind,V3 p,float gain,float rate=1){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);if(len(x,y)>=180)return;
 // Remote shots are world sources. Reserve the dry foreground transient
 // and weapon ducking for the weapon in the listener's own hands.
 if(foley::realOf(kind)>=0)foley::send(kind,gain,rate,c*x+s*y,s*x-c*y,foley::Guns,3);
 else foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
static void seize(const Zed&);static bool (*staredByGuest)(V3)=nullptr;
static bool stared(const Zed&z){ // whether anybody has it in view
 V3 d=z.p+V3{0,1.3f,0}-V3{player.x,eyeHeight,player.z};float l=size(d);
 if(l<75&&armed::dot(d*(1/mx(.1f,l)),V3{sinf(player.yaw)*cosf(player.pitch),sinf(player.pitch),-cosf(player.yaw)*cosf(player.pitch)})>.77f&&horde::canSee(z.p.x,z.p.y+1.4f,z.p.z))return true;
 return staredByGuest&&staredByGuest(z.p);}
static void rouse(Zed&z,V3 at,float k){ // it heard something, there
 if(!lives(z)||!z.mind.on||z.mind.friendId>=0)return;auto&m=z.mind;m.wake=mn(2.2f,m.wake+k);m.heard=at+V3{any(-1,1),0,any(-1,1)}*(.06f*size(at-z.p));m.since=0;if(m.mood==horde::Rest&&m.wake>.22f){m.mood=horde::Listen;m.t=any(5.f,9.f);horde::voice(4,z,.8f);}
 if(m.wake>=1&&(m.mood==horde::Rest||m.mood==horde::Listen)){m.relay=true;m.sleeper=false;m.mood=m.caller?horde::Call:horde::Hunt;m.t=m.caller?1.7f:0;if(m.caller){voice(foley::PaleCall,z.p,1.04f);}else horde::voice(0,z,.81f);}}
static void hearStep(Zed&z,V3 at){
 auto&m=z.mind;
 V3 delta=at-m.stepAt;delta.y=0;
 float age=m.stepAge;m.stepAge=0;m.stepAt=at;
 // Reject overlapping squad members, a turn, or a broken trail.
 float speed=size(delta)/mx(.01f,age);
 if(age<.105f||age>.55f||speed<3.f||speed>10.f){m.steady=0;m.course={};return;}
 V3 v=delta*(1.f/age);
 if(m.steady&&dot(v,m.course)<.84f*speed*size(m.course))m.steady=0;
 m.course=m.steady?lerp(m.course,v,.45f):v;m.steady=int(mn(8,m.steady+1));
}
static void noise(V3 at,float reach,float loud,bool step=false){if(loud>=1)broadcast(at,reach);for(auto&z:zed)if(lives(z)){float d=size(z.p-at);if(d<reach){
  rouse(z,at,loud*(1-d/reach));
  if(step&&z.mind.on&&z.mind.friendId<0)hearStep(z,at);
 }}
 for(auto&d:dens)if(!d.out&&d.n>0){float r=len(d.x-at.x,d.z-at.z);if(r<reach)d.hear(at,loud*(1-r/reach));}}
// Only real movement attracts a patrol. Silent steps never spend this budget.
static float stepsToPatrol=0;
static void footNoise(V3 at,bool sprint,bool quiet){
 if(quiet&&!sprint)return;
 noise(at,sprint?39.f:12.f,sprint?.88f:.38f,sprint);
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
 float speed=q<.09f?any(2.5f,3.4f):q<.44f?any(4.6f,5.9f):any(6.0f,7.7f); // most of them sprint
 int k=horde::add(x,z,speed,true);if(k<0)return nullptr;auto&b=zed[k];b.mind=horde::Mind();b.mind.on=true;b.mind.memory=any(22,32);b.mind.charging=q>=.84f;
 b.mind.heavy=b.body==horde::Brute||b.body==horde::Stout;b.mind.flank=any(-1,1);
 // Escalate health and pressure with run time and average kills.
 float stage=clamp(director.time/850.f+horde::killed/(360.f*director.soldiers));
 if(b.body==horde::Regular&&any(0,1)<stage*.34f){
  int want=any(0,1)<.48f?horde::Brute:horde::Tall;
  while(horde::buildType(++b.tint)!=want){}
  b.body=horde::buildType(b.tint);auto save=horde::dice;horde::dice.v=hash1(b.tint);horde::vary(b);horde::dice=save;
  b.mind.heavy=b.body==horde::Brute;
 }
 b.hp=horde::maxHealth(b.body)*(1+stage*1.12f)*rules::tough();
 if(b.body==horde::Brute){b.pace=any(3.9f,5.0f);b.mind.memory+=6;b.mind.charging=false;}
 if(b.body==horde::Stout){b.pace=any(3.5f,5.3f);b.mind.charging=false;}
 if(b.body==horde::Tall)b.pace=any(6.1f,7.4f);
 b.pace*=1+.18f*stage;b.mind.memory+=10*stage;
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
   if(!behind){ // among trees, or so far off that they are only climbing out of the ground
    float wood=0;for(float t=6;t<r-2;t+=6)wood+=forest(player.x+dx*t/r,player.z+dz*t/r)*6;
    if(wood<22&&r<96)return false;
   }
  }
 }
 for(auto&b:zed)if(lives(b)&&sq(b.p.x-x)+sq(b.p.z-z)<1.7f)return false;
 return true;
}
static bool underground(){return inRock(player.x,player.z)&&(hollows::stand(player.x,player.z,feet).under||feet<relief(player.x,player.z)-6);} // the open hall counts
static int pack(int n,V3 source,float radius,bool rise=false){
 auto&d=director;bool below=underground();int made=0;
 // There is no safe side. The ring round a soldier is cut into eight, and each
 // small group rises wherever the ring is thinnest, measured on the ground and
 // not by where anybody looks: turning, or running one way, moves the gap nowhere.
 // In a squad every soldier takes a turn at being the one they come for.
 float going=len(vx,vz),course=atan2(vx,-vz);bool running=going>3.2f&&!below&&d.soldiers==1;
 V3 from=below?source:lerp(source,me(),.75f);
 if(!below&&d.soldiers>1){float a=d.draw(0,TAU);from=horde::targetAt(from+V3{sinf(a)*60,0,cosf(a)*60});}
 constexpr int sides=8;float ring[sides]={};
 for(auto&z:zed)if(lives(z)&&z.mind.friendId<0&&z.mind.mood==horde::Hunt){float x=z.p.x-from.x,u=z.p.z-from.z,l=len(x,u);if(l>105)continue;
  float t=atan2(x,-u)*sides/TAU;int k=int(fl(t+.5f));ring[(k+sides*4)%sides]+=l<14?.6f:1.f;}
 // What is behind a runner drops out of the fight, so more has to stand ahead.
 if(running)for(int k=0;k<sides;k++){
  // A multiplier alone cannot distinguish eight empty sectors. Give
  // diagonal approaches a head start even on the very first pack.
  float c=cosf(k*TAU/sides-course);
  ring[k]=ring[k]*(1.f-.42f*c)+.34f*absf(c-.59f);
 }
 bool shut[sides]={};
 while(made<n){
  int side_=-1;float least=1e9f;for(int k=0;k<sides;k++)if(!shut[k]){float q=ring[k]+d.draw(0,1.2f);if(q<least)least=q,side_=k;}
  if(side_<0)break;
  int want=int(mn(n-made,d.soldiers>1?5:4)),got=0;float facing=cos(side_*TAU/sides-course);bool ahead_=running&&facing>.55f;
  float reach_=below?radius:mx(radius,ahead_?128.f:74.f);
  for(int trial=0;trial<9&&got<want;trial++){
   float a=(side_+((trial&1?1:-1)*.12f*((trial+1)/2)))*TAU/sides,r=ahead_?(trial<5?d.draw(42,70):d.draw(96,112)):trial>5?d.draw(62,112):d.draw(37,below?54:62);if(r>=reach_)reach_=r+8;
   for(int j=0;j<(below?6:9)&&got<want;j++){
    float x=from.x+sin(a)*r+d.draw(-6,6),z=from.z-cos(a)*r+d.draw(-6,6),y;
    if(len(x-from.x,z-from.z)>reach_||!hidden(x,z,below,y)||size(V3{x,y,z}-from)>reach_*1.2f)continue;
    auto*b=spawn(x,z,!rise&&d.arrivals%29==17);
    if(!b)return made;b->p.y=y;b->mind.home=b->p;
    if(!made)voice(foley::Snarl,b->p,1.7f,.84f);
    bool far_=len(x-player.x,z-player.z)>90;
    ++made;++got;++d.arrivals;b->mind.rise=rise||far_?1.f:0;
    rouse(*b,d.soldiers>1&&!below?from:source,1.3f);
    // Only a position and a short prediction, never a live waypoint.
    if(running&&facing>.12f&&rules::now.hard!=rules::Story){
     auto role=horde::temperOf(*b);
     float t=role==horde::Interceptor?2.4f:role==horde::Flanker?1.65f:0.f;
     b->mind.heard=b->mind.heard+V3{vx,0,vz}*t;
    }
    horde::pose(*b,0);
   }
  }
  ring[side_]+=got;if(got<want)shut[side_]=true;
 }
 return made;
}
// ---- How they come at you --------------------------------------------------------------
// The last round each soldier fired, for whoever is standing in its way.
struct Line_{V3 from,way;float age=9;bool fire=false;};static Line_ lines_[4];
static void firedAlong(int who,V3 from,V3 way,bool flame){if(who>=0&&who<4)lines_[who]={from,way,0,flame};}
struct Hot{V3 p;float r;};static Hot hot[56];static int hots=0; // ground that burns, filled by raid.h
using horde::Rusher;using horde::Flanker;using horde::Interceptor;using horde::Drifter;using horde::Stalker;
// The way in under the hill: past the falls, or straight down the open roof.
static V3 mouthWay[8];static int mouthN=0;static V3 roofAt;static bool roofOpen=false;
// Getting to somebody who has gone inside. True while it is still on its way in.
static bool wayIn(Zed&z,V3 target){
 if(len(target.x-player.x,target.z-player.z)>.5f||!underground())return false;
 auto&m=z.mind;bool inside=inRock(z.p.x,z.p.z)&&z.p.y<relief(z.p.x,z.p.z)-5,level=absf(z.p.y-feet)<7;
 if(inside&&level&&horde::wayFrom(z.p.x,z.p.z)<1e8f)return false;                // the chart knows the rest
 m.direct=false;unsigned h=hash1(z.tint^0x51c7u);
 if(!inside&&roofOpen&&z.p.y>feet+12){m.goal=roofAt+V3{float(h%5)-2,0,float(h/7%5)-2}*.8f;return true;}
 if(!mouthN)return false;int best=0;float d=1e9f;for(int i=0;i<mouthN;i++){float q=len(z.p.x-mouthWay[i].x,z.p.z-mouthWay[i].z)+(!inside&&i>1?60:0);if(q<d)d=q,best=i;}
 // Outside, to the first step of the path; from there one step after the other.
 if(z.mind.step_<0||(!inside&&d>14&&best==0))m.step_=inside?best:0;
 if(len(z.p.x-mouthWay[m.step_].x,z.p.z-mouthWay[m.step_].z)<2.2f&&m.step_<mouthN-1)++m.step_;
 m.goal=mouthWay[m.step_];return true;
}
static void tactics(Zed&z,float dt,float flat,V3 target){
 auto&m=z.mind;m.direct=true;m.wary-=dt;unsigned h=hash1(z.tint^0x51c7u);float agile=z.mind.heavy?0:z.body==horde::Tall?.9f:.35f+.6f*float(h%100)/100;V3 to=target-z.p;to.y=0;to=unit(to);V3 side{-to.z,0,to.x};
 bool mine=len(target.x-player.x,target.z-player.z)<.5f,below=mine&&underground();
 // In somebody's sights: get off the line.
 if(m.wary<=0&&z.stun<=0&&z.crawl<=0&&z.s==horde::Chase)for(auto&l:lines_){
  if(l.age>(l.fire?.25f:.30f))continue;V3 rel=z.p+V3{0,1.1f*z.tall,0}-l.from;float along=dot(rel,l.way);if(along<(l.fire?2.5f:5.f)||along>(l.fire?17.f:52.f))continue;
  V3 off=rel-l.way*along;off.y=0;float miss=size(off),room=l.fire?.9f+.20f*along:.55f+.022f*along;if(miss>room||armed::any(0,1)>agile*(l.fire?.24f:.10f)*(dt*60))continue;
  V3 out=miss>.08f?off*(1/miss):side*((h>>7&1)?1.f:-1.f);out=unit(out-l.way*dot(out,l.way)*.6f);out.y=0;out=unit(out);
  for(int k=0;k<2;k++){V3 q=z.p+out*1.5f;if(!nearTrunk(q.x,q.z,.3f)&&absf(horde::tread(q.x,q.z,z.p.y)-z.p.y)<1.1f)break;out=out*-1.f;}
  m.aside=out;m.dodge=armed::any(.26f,.44f);m.wary=armed::any(.8f,2.1f)*(l.fire?.5f:1);break;
 }
 if(flat<4.2f||below)return; // close enough that nothing clever is left
 V3 goal=m.heard;bool plain=true;int temper=temperOf(z);
 bool empty_=mine&&armed::act==armed::Reloading;V3 look{(float)sin(player.yaw),0,-(float)cos(player.yaw)};float watched=mine?dot(look,to)*-1.f:0; // 1: looked straight at
 if(empty_&&flat<24){m.want*=1.16f;m.nerve=9;}                           // that sound means now
 else if(temper==Rusher){
  // Follow the shortest navigable line. No weave or anticipation.
  goal=m.heard;
 }else if(temper==Drifter&&flat>7){
  // Pick one side for an entire stride sequence. The next choice depends
  // on the creature, not the frame count, and converges near contact.
  unsigned step=unsigned(z.age/(1.15f+.13f*float(h%5)));
  float j=float(hash1(h+step)&255)/127.5f-1;
  goal=m.heard+side*(j*mn(10.f,(flat-6)*.72f));plain=false;
  m.want*=.90f+.12f*absf(j);
 }else if(temper==Flanker&&m.nerve<6&&flat<46&&flat>6){
  m.nerve+=dt;
  float sign_=m.flank>=0?1.f:-1.f;
  goal=m.heard+side*(sign_*mn(11.f,(flat-5.f)*.58f));
  plain=false;
 }else if(temper==Stalker&&m.nerve<11&&flat<30&&flat>9){                  // hangs back while it is watched
  m.nerve+=dt;if(watched>.80f){m.hide=mn(1,m.hide+dt*3);goal=z.p+side*((h>>9&1)?6.f:-6.f)+to*(flat>17?3.f:-1.5f);m.want=mn(m.want,2.6f);plain=false;}else{m.hide=mx(0,m.hide-dt*2);m.want*=1.18f;}
 }else if(flat>9&&!m.heavy){goal=goal+side*(sinf(z.age*(1.1f+.5f*agile)+h%31)*(1.6f+1.6f*agile));plain=flat>40;} // never quite straight
 // Flankers cross the line of repeated footfalls. Once committed they
 // run through the old intersection even if the player changes direction.
 // Rushers follow close behind. A quiet player leaves no new samples.
 if(!m.stalk&&!m.heavy&&rules::now.hard!=rules::Story&&m.mood==horde::Hunt){
  if(m.commit>0){goal=m.cutTo;plain=false;}
  else if(m.stepAge<.47f&&m.steady>=2&&flat<40.f){
   V3 relative=m.stepAt-z.p;relative.y=0;
   float range=size(relative);V3 axis=relative*(1.f/mx(.1f,range));
   float away=dot(axis,m.course),speed=size(m.course);
   bool cross=away<.82f*speed;
   if(cross&&(temper==Interceptor||temper==Flanker||m.charging)){
#ifdef VEYRA_BLOOD
    float lead=vport::checked(veyra_intercept(range,z.pace-away,m.steady));
#else
    float lead=mn(m.steady<4?.72f:1.65f,range/mx(4,z.pace-away));
#endif
    float side=m.flank*mn(.9f,range*.07f);
    if(temper==Interceptor)lead=mn(1.95f,lead*1.18f);
    if(temper==Flanker&&range>7){
     // Cut across one shoulder rather than stacking at the same point.
     side=(m.flank<0?-1.f:1.f)*mn(4.f,.37f*(range-7));
     lead*=.79f;
    }
    goal=m.heard+m.course*(lead+m.stepAge)+V3{-axis.z,0,axis.x}*side;
    m.cutTo=goal;m.commit=clamp(lead*.45f,.22f,.62f);plain=false;
    m.want=mx(m.want,z.pace);
   }else if(!cross||flat<9){
    goal=m.heard+m.course*m.stepAge;plain=false;m.want=mx(m.want,z.pace);
   }
  }
 }
 // Fire is gone round, not through: the straightest way that stays out of it.
 if(hots){V3 way_=unit(V3{goal.x-z.p.x,0,goal.z-z.p.z});auto burns=[&](V3 w){float worst=0;for(int i=0;i<hots;i++){V3 o=hot[i].p-z.p;o.y=0;float along=dot(o,w),r=hot[i].r+.75f;if(size(o)>9+r||along<-r*.3f)continue;V3 off=o-w*clamp(along,0.f,9.f);worst=mx(worst,r-size(off));}return worst;};
  if(burns(way_)>0){float best=1e9f;V3 pick=way_;for(float a:{.4f,-.4f,.8f,-.8f,1.2f,-1.2f,1.6f,-1.6f}){V3 w=armed::spin({0,1,0},a*(m.flank>=0?1:-1)).turn(way_);float c=absf(a)+6*mx(0,burns(w));if(c<best)best=c,pick=w;}goal=z.p+pick*6.f;plain=false;}}
 m.goal=goal;m.direct=plain;
}
static void think(Zed&z,float dt){
 auto&m=z.mind;const float S=z.tall;V3 target=horde::targetAt(z.p),to=target-z.p;float flat=len(to.x,to.z),d=size(to);m.t-=dt;m.since+=dt;m.stepAge+=dt;m.commit=mx(0,m.commit-dt);m.wake=mx(0,m.wake-dt*(m.mood==horde::Hunt?.035f:.12f));if(m.rise>0)m.rise=mx(0,m.rise-dt*.9f);bool there=raidLives();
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
  if(m.since>m.memory*(director.beat==Relief&&d>24?.35f:1.f)){
   m.mood=horde::Listen;m.t=any(3,6);m.home=z.p;m.want=0;m.wake=.12f;break;
  }
  m.want=z.pace;m.goal=m.heard;m.look=m.heard+V3{0,1.4f,0};
  float remaining=size(m.heard-z.p);
  if(m.charging&&remaining<32&&remaining>5&&m.burst<4.f){m.burst+=dt;m.want=8.35f;}
  else if(m.stepAge>2)m.burst=mx(0,m.burst-dt*.70f);
  if(m.stalk){ // it stands still for as long as it is looked at
   bool seen_=stared(z);z.call=2;m.warning=-1;m.charging=false;
   if(flat<3.4f){m.stalk=false;m.warning=.9f;horde::voice(1,z,1.3f);foley::send(foley::PaleCall,.5f,1.12f,0,.3f,foley::Dead,3);}
   else if(seen_){m.want=0;z.v=z.v*.2f;m.heard=target;m.since=0;}
   else{m.want=mn(7.2f,4.2f+flat*.10f);m.heard=target;m.since=0;}
  }
  if(m.prone>0||m.rise>0)m.want=0;
  // A quiet turn should break prediction. Once the last sound goes
  // stale, leave the live player path field and search its origin.
  if(!m.sees&&wayIn(z,target)){}
  else if(!m.sees&&!m.stalk&&m.since>.78f){m.direct=false;m.commit=0;}
  else if(!m.sees&&remaining>46&&m.since<4){ // a front, not a file
   V3 dir=unit(V3{m.heard.x-z.p.x,0,m.heard.z-z.p.z});m.direct=false;
   m.goal=m.goal+V3{-dir.z,0,dir.x}*(m.flank*mn(22,remaining*.34f));
  }else if(!m.sees)tactics(z,dt,flat,target);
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
   if(director.beat!=Relief){
    int extras=director.soloNormal()?int(clamp(director.arrivalGoal()-hunting,0,5)):director.scaled(14,5);
    if(extras)pack(int(mn(extras,mx(0,director.cap-horde::alive))),m.heard,185,true);
   }
  }break;
 }}
// ---- What makes the quiet worse -----------------------------------------------
static float nextStalk=75,nextWake=24,wakeCheck=0,dread=0; // dread: how near one of the quiet ones is
static bool concealedApproach(float&x,float&z){
 // Try a wooded shoulder or a blind bend first, then the wider ring.
 float side=any(0,1)<.5f?-1.f:1.f;
 for(int t=0;t<24;t++){float a=player.yaw+(t<14?side*(t%2?1:-1)*any(.63f,1.73f):any(-PI,PI)),r=any(37,58),y;x=player.x+r*sinf(a);z=player.z-r*cosf(a);if(!inRock(x,z)&&slopeAt(x,z)<.7f&&waterAt(x,z)<=ground(x,z)&&hidden(x,z,false,y))return true;}
 return false;}
static void unquiet(float dt){
 auto&D=director;nextStalk-=dt;nextWake-=dt;float close=1e9f;
 float haste=rules::now.hard==rules::Nightmare?.65f:rules::now.hard==rules::Story?1.7f:1;
 for(auto&z:zed)if(lives(z)&&z.mind.stalk)close=mn(close,z.away);
 dread+=((close<34?1-close/34:0)-dread)*mn(1,dt*1.8f);
 if(nextStalk<=0){nextStalk=8;float x,z;
  if((D.beat==Calm||D.beat==Relief)&&!D.hall&&hunting<4&&close>1e8f&&D.armed&&concealedApproach(x,z))if(auto*k=spawn(x,z)){
   k->mind.stalk=true;k->mind.mood=horde::Hunt;k->mind.heard=horde::targetAt(k->p);k->mind.since=0;k->mind.memory=60;nextStalk=any(75,130)*haste;foley::send(foley::Twig,.5f,.9f,2*sinf(k->yaw),-4,foley::Ambience,3);}}
 if((wakeCheck-=dt)<=0){wakeCheck=.4f;if(nextWake<=0)for(auto&z:zed)if(z.s==horde::Lying&&z.mind.on&&z.rest>7&&z.torn<70&&!horde::lost(z,horde::Head)&&!horde::lost(z,horde::LUp)&&!horde::lost(z,horde::RUp)){
  V3 at=horde::targetAt(z.p);float d=len(z.p.x-at.x,z.p.z-at.z);if(d>2.6f||d<.8f||any(0,1)>.45f)continue;
  z.s=horde::Chase;z.t=-.3f;z.hp=60;z.full=mx(z.full,60);z.crawl=1;z.crawlFor=0;z.stun=.25f;z.v={};z.lift=0;auto keep=z.mind;z.mind=horde::Mind();z.mind.on=true;z.mind.mood=horde::Hunt;z.mind.heard=at;z.mind.goal=at;z.mind.memory=40;z.mind.home=keep.home;z.mind.warning=.5f;
  horde::voice(1,z,1.35f);nextWake=any(28,55)*haste;if(size(at-me())<.5f&&d<1.9f)seize(z);break;}}
}
static void people_(float dt,const V3*alarm=nullptr){
 unquiet(dt);
 if((trail.ttl-=dt)<=0)trail={};
 hunting=0;auto&D=director;
 float sectors[4]={};D.wall-=dt;D.wallBed-=dt;
 for(auto&z:zed)if(lives(z)&&z.mind.on){
  if(z.mind.friendId>=0){gifts::allyAI(z,dt);continue;}
  auto closest=horde::targetAt(z.p);if(len(z.p.x-closest.x,z.p.z-closest.z)>255&&z.mind.den<0){z.s=horde::Gone;continue;}
  // Whoever a runner has long left behind gives up its place to somebody ahead.
  if(D.beat==Surge&&!D.hall&&z.mind.den<0&&z.mind.mood==horde::Hunt&&!z.mind.sees&&(int(elapsed*60)+int(&z-zed))%30==0&&len(z.p.x-closest.x,z.p.z-closest.z)>88){
   float y;if(hidden(z.p.x+1.9f,z.p.z,false,y)&&len(vx,vz)>3.2f&&(z.p.x-player.x)*vx+(z.p.z-player.z)*vz<0){z.s=horde::Gone;if(D.pushed>0)D.pushed--;continue;}}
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
 if(D.armed&&D.pack<=0&&!D.betweenPacks()&&(alarm||trail.left>0)&&room>0){
  // The island warms to you. Early pushes are small enough to clear and later
  // ones are not. Each has an end, so killing it buys room to move.
  float warm=alarm?1.f:mix(.28f,1.f,mx(sm(40,780,D.time),sm(40,520,horde::killed/float(D.soldiers))));
  int goal_=int(D.arrivalGoal()*warm),most_=int(goal_*1.35f)+6;bool full=!alarm&&D.beat==Surge&&D.pushed>=most_;
  int need=full?0:int(mn(room,goal_-hunting));if(full&&hunting<=D.scaled(5,3))D.spent=true;
  if(need>0){
   int n=int(mn(need,D.packSize()));
   if(alarm)pack(n,*alarm,110,D.arrivals%5==2);
   else{int came=pack(int(mn(n,trail.left)),trail.at,trail.reach,D.arrivals%5==2);trail.left-=came;D.pushed+=came;}
  }
  D.pack=D.packInterval();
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
static V3 road[6];static int roadN=0; // the way people actually walk
static void settle_(V3 camp,V3 heart,RNG&r,int soldiers){ // more people, more of them
 trail={};stepsToPatrol=0;dens.clear();auto in=[&](float a,float b){return a+(b-a)*r.next();};V3 way=heart-camp;float L=len(way.x,way.z);auto roomy=[&](float x,float z,float gap){if(absf(x)>3900||absf(z)>3900||relief(x,z)<1.2f||relief(x,z)>520||slopeAt(x,z)>.62f||waterAt(x,z)>relief(x,z)||inRock(x,z)||len(x-camp.x,z-camp.z)<95||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024]))return false;for(auto&d:dens)if(len(d.x-x,d.z-z)<gap)return false;return true;};
 int want=int(510*(.6f+.4f*soldiers)),beside=0; // beside the way: by its length, not by the island's size
for(int t=0;t<60000&&(int)dens.size()<want;t++){bool near_way=dens.size()%4==0&&beside<int(L*.026f);float f=in(.08f,1.f),x,z;if(near_way){float s=in(-1,1);s=s*absf(s)*260;V3 a=camp,b=heart;if(roadN>1){float q=f*(roadN-1);int i=int(mn(roadN-2,q));a=road[i];b=road[i+1];f=q-i;}V3 w=b-a;float l=mx(1,len(w.x,w.z));x=a.x+w.x*f-w.z/l*s;z=a.z+w.z*f+w.x/l*s;}else{x=in(-3850,3850);z=in(-3850,3850);}if(!roomy(x,z,near_way?66:99))continue;
  float k=r.next();beside+=near_way;dens.push_back({x,z,int(in(5,12.9f))+(k>.62f&&k<.74f?7:0),k>.84f});}
 for(int i=0;i<5;i++)for(int t=0;t<60;t++){float a=in(0,TAU),q=in(35,80),x=heart.x+q*(float)cos(a),z=heart.z+q*(float)sin(a);if(inRock(x,z)||slopeAt(x,z)>.8f)continue;dens.push_back({x,z,5,i==0});break;}}
}
