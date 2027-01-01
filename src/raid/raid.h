#pragma once
// One soldier, one island, one stone. From the boat to the moment the light goes
// out. Included by game.h, which hands over the walk and gets it back unchanged.
#include "script.h"
#include "ware.h"
namespace raid{static bool raidLives();}
#include "mind.h"
#include "props.h"
namespace raid{
enum Phase{Off,Boat,Camp,Crossing,Heart,Breaking,Quiet_,Dead};static Phase phase=Off;static bool on=false,quick=false;static ::State before;static float clock_=0,black=0,rubyLeft=1,wave=-1,flicker=0,hurry=0,stepped=0,trailed=0;static int seamsLeft=3,pointed=-1;static V3 camp,ruby,above,beacon,landing;static float campYaw=0,shake_=0;static bool cine=false,lured=false;static U boltSeed=1;static float boltT=0;static float seamHp[3];
static void (*askFlare)(V3)=nullptr;static float flareSays=0;static char flareLine[48];
static void announceFlare(int left,bool none){flareSays=2.6f;if(none)snprintf(flareLine,48,"No flares left");else snprintf(flareLine,48,"%d flare%s left",left,left==1?"":"s");}
static V3 struckFrom; // where the last blow came from
static float nightfall=0,squall=0; // the hour and the weather this mission was given
static bool hiddenOnWall[armed::gunsN];static bool holds(){for(int w=0;w<armed::gunsN;w++)if(armed::armed_have(w))return true;return false;}static int killedAt=0;
struct Breakwater{
 V3 origin;
 float cool=0;
 int casts=0,struck=0;
};
static Breakwater tide;

}
namespace raid{static bool lowMotion=false,lowFlash=false,lowShake=false;}
#include "stops.h"
#include "powers.h"
#include "hand.h"
namespace raid {
static Q facing(float yaw){return armed::spin({0,1,0},-yaw);} // the shelter's -z looks along yaw
static V3 atCamp(V3 a){return camp+facing(campYaw).turn(a);}
static armed::Pose pegPose(int w){ // on its left side, on the slope as it is
 V3 p=atCamp(lying[w]);float e=.22f,gy=[&]{return ground(p.x,p.z);}();V3 n=unit(V3{ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)}),f=facing(campYaw).turn({(float)cos(askew[w]),0,(float)sin(askew[w])});f=unit(f-n*armed::dot(f,n));V3 x=n,y=armed::cross(f,x);p.y=gy;Q q=armed::man::fromAxes(x,y,f);return{p+n*.030f-f*(w==1?.06f:.14f)-y*.03f,q};}
static void hung(int pass){if(!on||len(camp.x-player.x,camp.z-player.z)>90)return;for(int w=0;w<armed::gunsN;w++)if(armed::there(w)&&!armed::have[w]&&!hiddenOnWall[w])armed::man::hang(w,pegPose(w),pass);}
// ---- The place to land ----------------------------------------------------------------
static bool beach(RNG&r,V3 heart){
 if(pinned()){camp={landingPlace.x,ground(landingPlace.x,landingPlace.z),landingPlace.z};campYaw=landingPlace.yaw;return true;}
 auto in=[&](float a,float b){return a+(b-a)*r.next();};auto walked=[&](float x,float z){return !reached_||reached_[int((x+L0)/8)+int((z+L0)/8)*1024];};float best=-1e9f;V3 at{places[1].x,0,places[1].z};bool any_=false;
 for(int t=0;t<900;t++){float a=in(0,TAU),c=cos(a),s=sin(a),q=4000;for(;q>500;q-=10)if(relief(q*c,q*s)>1.4f)break;q-=6;float x=q*c,z=q*s;if(q<600||!walked(x,z))continue;float h=relief(x,z);if(h<1.15f||h>2.1f||slopeAt(x,z)>.14f)continue;
  bool flat=relief(x-c*2.2f,z-s*2.2f)<2.45f&&relief(x-c*3.f,z-s*3.f)<2.6f;for(int k=0;k<10&&flat;k++){float b=k*TAU/10;for(float d:{4.f,9.f}){float g=relief(x+d*(float)cos(b),z+d*(float)sin(b));flat=flat&&g>.35f&&g<4.6f;}}if(!flat)continue;for(float d=15;d<70;d+=11){float g=relief(x-c*d,z-s*d);if(slopeAt(x-c*d,z-s*d)>.6f||g>30)flat=false;}if(!flat)continue;if(nearTrunk(x,z,5))continue;{float ex=heart.x-x,ez=heart.z-z,l=len(ex,ez),high_=0;for(float d=60;d<l;d+=50)high_=mx(high_,(relief(x+ex/l*d,z+ez/l*d)-h)/d);if(high_>.42f)continue;} // the red light must be in sight from here
  
  float far=len(x-heart.x,z-heart.z),v=in(0,1)-(far<1500?2:0)-(far>3300?1:0);if(v>best){best=v;at={x,0,z};any_=true;}}
 at.y=ground(at.x,at.z);camp=at;float sea=atan2(at.x,-at.z);campYaw=sea+PI+in(-.25f,.25f);return any_;} // its back to the land, its mouth to the water
static void heartOf(){ // the great hall of the dry cave
 const auto&h=hollows::halls[lair][0];auto&s=hollows::site[lair];float x=s.x+h.u,z=s.z-h.t;auto st=hollows::stand(x,z,s.base+h.y+2);ruby={x,st.floor,z};float top=relief(x,z);landing={x,top,z};above={x,top+26,z};for(int i=0;i<8;i++){float a=TAU*i/8;above.y=mx(above.y,relief(x+30*(float)cos(a),z+30*(float)sin(a))+18);}
 // The storm comes in through the open roof, not through the hill.
 if(lair==0&&seed==paleKey)landing={-1481.5f,st.floor+3.f,-150.5f};
 // Keep the finale over the stone. The trail should instead end at the walkable mouth.
 auto door=caveDoor(lair);
 beacon=door.on?V3{door.x,door.y+.08f,door.z}:above;
}
static void ways_(){ // the road round the lake, and the ways in under the hill
 roadN=0;if(pinned()){road[roadN++]=camp;for(auto&q:standsAt)road[roadN++]={q.x,q.y,q.z};road[roadN++]=beacon;}
 mouthN=0;auto&S_=hollows::site[lair];for(auto&m:worthy::ways()[lair==0?0:4].at)if(mouthN<8){float u=m.x,t=m.z;hollows::bend(lair,u,t);float x=S_.x+u,z=S_.z-t;auto st=hollows::stand(x,z,S_.base+4);mouthWay[mouthN++]={x,st.floor,z};}
 roofOpen=lair==0&&seed==paleKey;roofAt={-1481.5f,70,-150.5f};
}
// ---- Beginning and end ----------------------------------------------------------------
static void die(){
 if(phase==Dead)return;
 horde::health=0;phase=Dead;clock_=0;armed::wantFire=armed::wantAim=false;
 memset(keys,0,sizeof keys);walkMode=0;hush();said[Dead1]=false;
}
static void harm(float much,V3 from){using namespace horde;if(!on||cine||phase==Dead||photo)return;int id=gifts::nearestPlayer(from);if(id<0)return;if(id==gifts::local)struckFrom=from;
 gifts::hurt(id,much*rules::bite()*(1+mn(.44f,director.time/1500.f)));
 if(!gifts::living())die();
 if(id!=gifts::local)return;
 route.belief=mx(.08f,route.belief-much*.008f);horde::health=gifts::self().hp;sinceHurt=0;hurt=mn(1,hurt+.45f);sting=1;foley::send(foley::Thud,.5f,.8f);
 {float side_=(cosf(player.yaw)*(from.x-player.x)+sinf(player.yaw)*(from.z-player.z));int k=0;for(int i=1;i<3;i++)if(horde::rakeNow[i*4+2]<horde::rakeNow[k*4+2])k=i; // the oldest gives way
  float*r=horde::rakeNow+k*4;r[0]=clamp(.5f+(side_>0?1:-1)*armed::any(.10f,.30f),.12f,.88f);r[1]=(side_>0?1.f:-1.f)*armed::any(.35f,1.05f);r[2]=1;r[3]=clamp(much/16,.45f,1)+int(armed::any(1,60));}
 if(director.breath<1){foley::send(much>20?foley::Pain:foley::Ache,.63f,1,0,.14f,foley::Dead,3);director.breath=2.4f;}float a=atan2(from.x-player.x,player.z-from.z)-player.yaw,soft_=lowShake?.35f:1.f;armed::kickTurn.hit({armed::any(-1,1)*1.2f*soft_,(float)sin(a)*-1.6f*soft_,(float)sin(a)*1.4f*soft_});player.pitch=clamp(player.pitch+armed::any(-.03f,.02f)*soft_,-1.45f,1.45f);if(horde::health>0&&horde::health<38&&horde::health+much>=38)remark(Hurt1);
}
}
#include "last.h"
namespace raid{
static bool raidLives(){return on&&phase!=Dead&&!cine&&!photo;}
static float shot(V3 o,V3 d,float reach,bool rifle);
static void thrown(const Zed& z,V3 way){ // somebody landed on you
 if(!raidLives()||gifts::nearestPlayer(z.p)!=gifts::local)return;float soft_=lowShake?.35f:1.f;
 vx+=way.x*5.2f;vz+=way.z*5.2f;armed::kickTurn.hit({-2.4f*soft_,armed::any(-1,1)*2.f*soft_,armed::any(-1,1)*2.4f*soft_});armed::jolt.hit({-.9f*soft_,armed::any(-.5f,.5f)*soft_,0});armed::aim=0;foley::send(foley::Flesh,.7f,.75f,0,.2f,foley::Dead,4);}
static void struckBy(float much,V3 from){harm(much*1.45f,from);}static void bleeds(V3,V3,float){}
static void seize(const Zed& z){
 if(gifts::self().ghost>0||z.mind.friendId>=0||director.immunity>0||!raidLives())return;
 if(z.mind.heavy){
  V3 shove=unit(me()-z.p);vx+=shove.x*3.6f;vz+=shove.z*3.6f;
 }else if(z.tint%6==0&&z.crawl<=0){
  director.grab=1.4f;director.immunity=7;announce("Grabbed     E to break free");
 }
}
static void hook(){horde::knocked=thrown;horde::holdPlayer=seize;armed::struck=shot;armed::strike_=horde::swat;armed::stains=horde::soaked;horde::speak=horde::voice;horde::bite=struckBy;horde::bleed=nullptr;armed::layered_=true;}
// ---- Breath -----------------------------------------------------------------------------
// There is no bar for it. Nine seconds of flat running and the chest burns, the
// edges of things go soft, and the legs give what they have left.
static float tired=0,lungs=1,rested=0;static bool spent_=false;
static bool down_(){return gifts::down();}
static float legs(){return 1.f;} // nobody is ever slowed for being out of breath
static void breathe(float dt){
 bool run=keys[16]&&len(vx,vz)>3.4f&&!airborne;float deep=1+3.f*gifts::self().val(gifts::Haste);
 if(run&&!spent_){lungs=mx(.45f,lungs-dt/(40.f*deep));rested=0;}else{rested+=dt;if(rested>.5f)lungs+=dt/(len(vx,vz)<.6f?4.2f:6.8f);}
 lungs=clamp(lungs);if(lungs<=0)spent_=true;if(lungs>.42f)spent_=false;
 float want=mx(spent_?1.f-.45f*lungs:0,sm(.42f,.02f,lungs)*.85f);tired+=(want-tired)*(1-expf(-dt*(want>tired?1.6f:.8f)));if(tired<.003f)tired=0;
}
static bool oldLamp=false;
static void ambience(float dt,float distance){
 auto&D=director;
 float near=1-sm(45,230,distance);
 unease::danger=mix(unease::danger,clamp(mx(D.fear,hunting/30.f)),mn(1,dt*2));
 float rain=sm(D.storm,D.storm+18,D.time)*(1-sm(D.storm+52,D.storm+87,D.time));
 player.rain=mx(rain*.76f,squall*.72f);player.wind=.33f+.31f*D.fear+.27f*mx(rain,squall);
 player.cloud=mn(.96f,(nightfall>20?.44f:.66f)+.24f*mx(rain,squall*1.15f)+.08f*D.fear);
 player.mist=.065f+.23f*D.fear+.16f*rain+.08f*near;
 float dusk=sm(0,1,mx(D.time/380.f,1-distance/mx(1,len(camp.x-ruby.x,camp.z-ruby.z))));
 player.hour=mx(player.hour,mn(player.hour+dt*.024f,17.35f+1.85f*dusk));
 if((D.groan-=dt)<=0&&near>.05f){
  D.groan=10-6*near-.95f*(3-seamsLeft);
  voice(foley::Island,me()+unit(ruby-me())*7,(.43f+.12f*(3-seamsLeft))*near,.72f+.06f*seamsLeft);
 }
}
static void setSky(){
 nightfall=squall=0;int sky=rules::now.sky;if(sky==rules::Any)sky=int(hash1(U(elapsed*1000)+91u)%3);
 if(sky==rules::Night){nightfall=22.2f;player.hour=21.7f;player.cloud=.42f;lampOn=true;}
 if(sky==rules::Storm){squall=1;player.hour=16.6f;player.cloud=.97f;player.rain=.82f;player.mist=.26f;player.wind=.92f;player.preset=3;}
}
static void begin(U sessionSeed=0){
 gifts::clearFlares();clearDead();nextStalk=armed::any(55,85);nextWake=24;dread=0;
 if(!on&&!sessionSeed){rules::now=rules::wanted;rules::now.wild=wildWanted;}
 if(on||photo||islandAsked||!horde::ready)return;ware::load();gifts::init(sessionSeed?sessionSeed:hash1(seed+U(elapsed*1000)),true);tide=Breakwater();armed::charge=0;oldLamp=lampOn;before=player;savedWalk=&before;on=true;foley::mission=true;director=Director();called=hunting=0;horde::killed=horde::heads=0;raidAsked=false;lowMotion=calmPaper;lowFlash=calmFlash;armed::softShake=lowShake=calmShake;horde::clear();horde::pools.clear();horde::on=true;horde::phase=horde::Off;horde::fade=0;hush();radioRest=0;trail={};hand=Hand();still=0;tired=0;lungs=1;spent_=false;memset(said,0,sizeof said);telling=Telling();for(int w=0;w<armed::gunsN;w++)armed::have[w]=hiddenOnWall[w]=false;if(armed::on)armed::bring(false);armed::next_=0;armed::curtain=false;for(bool&h:armed::have)h=true;armed::bring(true); // every gun is carried from the start, the M4 in your hands
 RNG r{sessionSeed?sessionSeed:hash1(seed*13u+U(elapsed*1000)*7u+1)};r.next();director.random.v=r.v;director.start(Calm,director.draw(8,14));director.storm=director.draw(90,135);heartOf();RNG place_{layoutKey};place_.next();beach(place_,ruby);build(seed^layoutKey);ways_();settle_(camp,ruby,r,1);outposts(place_);thing[RubyT]={true,ruby,Q(),.55f,thing[RubyT].first,thing[RubyT].n,{}};
 seamsLeft=3;for(auto&h:seamHp)h=1500;rubyLeft=1;wave=-1;cine=lured=false;killedAt=horde::killed;horde::health=100;horde::hurt=horde::sting=0;horde::sinceHurt=9;horde::humpX=1e9f;horde::chartAge=9;horde::todo_=0;armed::dice.v=hash1(U(elapsed*1000)+77u);hook();
 V3 p=atCamp({.0f,0,1.2f});player.x=p.x;player.z=p.z;player.yaw=campYaw;player.pitch=.02f;player.fixed=1;player.hour=17.35f;player.preset=0;player.cloud=.66f;player.mist=.07f;player.wind=.45f;player.rain=0;lampOn=false;walkMode=0;memset(keys,0,sizeof keys);resetMotion();setSky();
 gifts::self().at=me();phase=Camp;clock_=0;black=quick||sessionSeed?0:.92f;stepped=foot;}
static void leave(){
 if(!on)return;cam::blood=cam::wet=cam::fuzz=cam::freeX=cam::freeY=0;memset(horde::rakeNow,0,sizeof horde::rakeNow);gifts::init(0,false);gifts::clearFlares();clearDead();armed::storm={};tide=Breakwater();armed::charge=0;easeTop=1;ease=mx(ease,.68f);on=false;armed::pickup=armed::exertion=0;armed::reloadRate=1;armed::mastery=0;armed::inscribed=0;clearPosts();route=CrossingState();hand=Hand();still=0;lampOn=oldLamp;unease::danger=0;armed::stained=armed::belief=armed::runePower=0;foley::mission=false;horde::holdPlayer=nullptr;horde::knocked=nullptr;staredByGuest=nullptr;dread=0;director=Director();phase=Off;cine=false;horde::clear();horde::on=false;horde::fade=0;horde::pools.clear();horde::speak=nullptr;horde::bite=nullptr;dens.clear();hush();for(auto&t:thing)t.here=false;armed::glowW=0;armed::layered_=false;armed::struck=nullptr;armed::strike_=nullptr;armed::stains=nullptr;armed::sparks=nullptr;armed::bits.clear();armed::marks.clear();horde::hurtNow[0]=horde::hurtNow[1]=horde::hurtNow[2]=0;horde::hurt=horde::sting=0;if(armed::on)armed::bring(false);armed::gunHidden_=armed::curtain=false;armed::grabT=-1;armed::checks=0;for(bool&h:armed::have)h=true;
 before.volume=player.volume;before.sensitivity=player.sensitivity;before.grade=player.grade;before.quality=player.quality;startBelow=before.fixed&2;before.fixed&=1;player=before;savedWalk=&player;resetMotion();}
static void again(){if(!on)return;leave();quick=true;begin();quick=false;} // the same island, the same beach
// ---- The stone -------------------------------------------------------------------------
static void veil(std::vector<float>&fx,V3 at,float height,float radius,float power){
 if(height<=.01f)return;
 for(float v:{at.x,at.y,at.z,radius,0.f,1.f,0.f,7.f,1.5f,.17f,.14f,power,0.f,height,elapsed,1.f})fx.push_back(v);
 if(size(me()-at)>95)return;
 for(int i=0;i<25;i++){
  float t=elapsed*(.047f+.014f*(i%6))+i*.618034f;t-=fl(t);
  float a=i*2.4f+elapsed*.6f+t*2.7f,r=radius*(.15f+.65f*t)*(.6f+.065f*(i%6));
  V3 p=at+V3{cosf(a)*r,t*mn(8,height),sinf(a)*r};
  for(float v:{p.x,p.y,p.z,.014f+.005f*(i%4),0.f,1.f,0.f,2.f,3.f,.58f,.15f,power*sinf(PI*t),a,0.f,0.f,1.f})fx.push_back(v);
 }
}
#include "storm.h"
static void sparks(std::vector<float>&fx){
 if(!on||rubyLeft<=0)return;
 gifts::drawEffects(fx);
 float d=len(player.x-beacon.x,player.z-beacon.z);
 float p=rubyLeft*(.87f+.13f*sinf(elapsed*1.7f));
 if(!underground())stormFx(fx,above+V3{0,620,0},beacon,p);
 if(size(V3{player.x,eyeHeight,player.z}-ruby)<70){
  auto st=hollows::stand(ruby.x,ruby.z,ruby.y+2);
  V3 top=ruby+V3{0,rubyTall*.93f,0};
  veil(fx,top,mn(17,st.roof-top.y),1.9f,p*1.1f);
 }
}
static void chips(V3 p,V3 d,int n){for(int i=0;i<n*4;i++){armed::Bit&b=armed::bit(2,p,d*-armed::any(.5f,4)+V3{armed::any(-3,3),armed::any(.5f,4),armed::any(-3,3)},armed::any(.6f,1.6f),armed::any(.008f,.030f));b.fall=9.8f;b.spin=armed::any(-9,9);b.r=1.5f;b.g=.03f;b.b=.09f;b.a=1;b.glow=1;}}
static void hitSeam(int i,V3 p,V3 d,float much){
 if(route.limit>0){chips(p,d,1);return;}
 horde::response.confirm(horde::Response::Body);seamHp[i]-=much*power();chips(p,d,4);foley::send(foley::RubyHit,.55f,armed::any(.85f,1.2f)*(1+.25f*(3-seamsLeft)));if(seamHp[i]>0)return;seamsLeft--;chips(p,d,26);foley::send(foley::Boom,.55f,1.5f);horde::sting=.6f;noise(ruby,400,2.2f);director.pack=0;director.stand=seamsLeft==1?60:seamsLeft==2?15:0;
 if(seamsLeft==1){route.limit=60;announce("Hold the hall for one minute");}
 if(seamsLeft==2)announce("Two seams remain");
 if(seamsLeft<=0){phase=Breaking;unease::danger=0;cine=true;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);foley::send(foley::RubyHit,1,.45f);}}
static float shot(V3 o,V3 d,float reach,bool rifle){
 if(director.salvo!=armed::shots){
  director.salvo=armed::shots;director.fired++;if(reportAt(o,armed::now,1)&&phase==Crossing)remark(Shot1);
 }
 float prev=horde::lastHit;horde::lastHit=1e5f;
 float normal=armed::harmNow;armed::harmNow*=mix(.73f,1.27f,route.belief)*power();
 float stop=armed::now==armed::flame?gifts::flameCone(o,d,reach):horde::shot(o,d,reach,rifle),far=mn(stop,reach);armed::harmNow=normal;
 if(horde::lastHit>1e4f)horde::lastHit=prev;
 else if(director.hit!=armed::shots){director.hit=armed::shots;director.landed++;}
 if(seamsLeft>0&&thing[RubyT].here&&size(o-ruby)<70){float f;for(int i=0;i<3;i++)if(seamHp[i]>0&&horde::ball(o,d,ruby+seams[i],ruby+seams[i]*.4f+V3{0,seams[i].y*.6f,0},.62f,f)&&f<far){hitSeam(i,o+d*f,d,rifle?54:44);return f;}if(horde::ball(o,d,ruby,ruby+V3{0,rubyTall*.9f,0},rubyTall*.15f,f)&&f<far){chips(o+d*f,d,3);return f;}}
 return stop;}
// ---- A frame -----------------------------------------------------------------------------
static void film(float dt){ // the camera lets go of him, rises through the hill and looks at the whole island
 clock_+=dt;static V3 from;static float y0,p0;static bool blown;if(clock_<=dt*1.5f){from={player.x,eyeHeight,player.z};y0=player.yaw;p0=player.pitch;blown=false;armed::on=false;}
 float t=clock_;auto&p=player;V3 out=unit(V3{ruby.x-camp.x,0,ruby.z-camp.z}*-1.f);if(t<2.6f){V3 to=ruby+V3{0,rubyTall*.5f,0};float k=sm(0,2.4f,t);p.yaw=y0+armed::man::round_(atan2(to.x-from.x,from.z-to.z)-y0)*k;p.pitch=mix(p0,atan2(to.y-from.y,len(to.x-from.x,to.z-from.z)),k);eyeHeight=from.y;shake_=(lowShake?.003f:.012f)*t;rubyLeft=mx(.25f,1-.2f*t);p.yaw+=shake_*(float)sin(t*61);p.pitch+=shake_*(float)sin(t*47);if(t>2.3f)black=mn(1,black+dt*4);return;}
 float u=clamp((t-2.6f)/13.f),k=u*u*(3-2*u);if(t<3.6f)black=mx(0,1-(t-2.7f)*1.6f);V3 c=above+out*mix(70,760,k)+V3{0,mix(30,430,k),0};float g=ground(c.x,c.z);c.y=mx(c.y,g+12);p.x=c.x;p.z=c.z;eyeHeight=c.y;feet=c.y-1.7f;V3 look_=armed::lerp(above+V3{0,150,0},above+V3{0,-60,0},sm(.15f,.8f,u))-c;p.yaw=atan2(look_.x,-look_.z);p.pitch=atan2(look_.y,len(look_.x,look_.z));vx=vz=0;
 if(t<6.2f){rubyLeft=.36f*(1-sm(2.6f,6.2f,t));}
 else if(!blown){blown=true;dens.clear();rubyLeft=0;wave=0;foley::send(foley::Boom,1.f,1);horde::sting=.0f;hush();}
 if(t>15.8f)black=mn(1,black+dt*.8f);if(t>17.6f){cine=false;armed::on=holds();armed::man::placed=false;V3 q=ruby+V3{3.5f,0,6.f};p.x=q.x;p.z=q.z;for(int i=0;i<40&&hollows::stand(p.x,p.z,ruby.y+1).wall;i++){p.x=ruby.x+(6+i*.15f)*(float)cos(i*.7f);p.z=ruby.z+(6+i*.15f)*(float)sin(i*.7f);}startBelow=true;p.yaw=atan2(ruby.x-p.x,p.z-ruby.z);p.pitch=0;resetMotion();phase=Quiet_;clock_=0;rubyLeft=0;thing[RubyT].glow=0;p.cloud=.15f;p.hour=6.4f;for(int i=After1;i<=After4;i++)say(i);}}
static void sweep(float dt){ // the ring that crosses the island, and what it leaves of them
 if(wave<0)return;float was=wave;wave+=dt*230;for(int i=0;i<int(300*dt*60/60+1)&&wave<4200;i++){for(int q=0;q<9;q++){float a=armed::any(0,TAU),x=above.x+wave*(float)cos(a),z=above.z+wave*(float)sin(a);if(absf(x)>4000||absf(z)>4000)continue;float g=mx(ground(x,z),waterAt(x,z)),d=len(x-player.x,z-player.z);if(d>2600)continue;armed::Bit&b=armed::bit(0,{x,g+4,z},{(float)cos(a)*60,armed::any(6,20),(float)sin(a)*60},armed::any(.7f,1.5f),armed::any(12,30)*(1+wave*.0006f));b.grow=16;b.drag=1.6f;b.r=.70f;b.g=.27f;b.b=.25f;b.a=.40f;b.glow=.0f;}}
 for(auto&z:zed)if(z.s!=horde::Gone){float d=len(z.p.x-above.x,z.p.z-above.z);if(d<wave&&d>=was-40){for(int i=0;i<18;i++){V3 q=z.b[int(armed::any(0,horde::bonesN-.01f))].p;armed::Bit&b=armed::bit(0,q,{armed::any(-1,3),armed::any(.2f,2.4f),armed::any(-1,3)},armed::any(1,3),armed::any(.04f,.14f));b.grow=.5f;b.drag=1.5f;b.r=b.g=b.b=.16f;b.a=.6f;}z.s=horde::Gone;}}
 if(wave>4300){wave=-1;dens.clear();}}
static bool fireFlare(V3 from,V3 along){ // yours to spend: three for each landing
 if(!raidLives()||gifts::down())return false;
 if(gifts::flaresLeft<=0){announceFlare(0,true);return false;}
 --gifts::flaresLeft;announceFlare(gifts::flaresLeft,false);
 if(askFlare)askFlare(along);else gifts::sendFlare(from,along,gifts::local);return true;}
static void flareKey(){ // the signal pistol comes out, or goes back
 if(!raidLives()||gifts::down()||cine)return;
 if(armed::signalOut()){armed::signalAway();return;}
 if(gifts::flaresLeft<=0){announceFlare(0,true);return;}
 armed::signalShot=fireFlare;armed::signalInk=gifts::local;
 if(armed::signalDraw(gifts::flaresLeft)){flareSays=2.6f;snprintf(flareLine,48,"%d flare%s. Click to fire",gifts::flaresLeft,gifts::flaresLeft==1?"":"s");return;}
 if(!armed::signalReady&&gifts::flareWait<=0){gifts::flareWait=1.6f;fireFlare(armed::eyeAt(),gifts::flareUp(player.yaw));}} // a copy without the model still has its flares
static int prompt(){ // what is within reach and looked at
 if(!on||cine)return -1;V3 e{player.x,eyeHeight,player.z},d{(float)(sin(player.yaw)*cos(player.pitch)),(float)sin(player.pitch),-(float)(cos(player.yaw)*cos(player.pitch))};int best=-1;float b=.93f;for(int w=0;w<armed::gunsN;w++)if(armed::there(w)&&!armed::have[w]){V3 t=pegPose(w).p-e;float l=size(t);if(l>3.0f)continue;float c=armed::dot(unit(t),d);if(c>b){b=c;best=w;}}return best;}
static bool use(){
 if(director.grab>0){
  director.grab=0;ttl=0;armed::strike();foley::send(foley::Effort,.50f,1,0,.1f,foley::Dead,3);
  for(auto&z:zed)if(lives(z)&&z.away<2.3f){
   z.v=unit(z.p-me())*5;z.stun=.8f;z.s=horde::Chase;z.t=-.45f;z.flinch.hit({-6,2,1});
  }
  return true;
 }
 int w=prompt();if(w<0)return false;bool first=!holds();armed::take(w);
 armed::wantFire=armed::pulled=armed::wantAim=false;
 // Use the gun's recorded draw, bringing it up within half a second.
 armed::now=armed::next_=w;auto cut=armed::guns[w].draw;
 float seconds=first?.52f:.42f;cut.rate=(cut.b-cut.a)/seconds;
 armed::rigs[w].sample(cut.a,armed::pose);armed::play({cut},armed::Drawing,.02f);
 armed::man::placed=false;armed::inspect=first;armed::pickup=seconds;return true;}
static void tick(float dt,bool replica=false){
 if(!on)return;dt=mn(dt,.05f);deadTick(dt);
 if(phase==Camp||phase==Crossing||phase==Heart)visionTick(dt);else still=0;
 if(float k=flowing();k<1){if(k<=0){radio(dt);return;}dt*=k;}
 tide.cool=mx(0,tide.cool-dt);
 {using namespace armed;static int heard_=0;static float puff_=0;if(vents!=heard_){heard_=vents;foley::send(foley::Sizzle,.62f,.70f,.2f,.4f,foley::Guns,3);foley::send(foley::Valve,.55f,.8f,.2f,.4f,foley::Guns,3);}
  if(venting&&on&&now==flame&&act!=Hiding&&(puff_-=dt)<0){puff_=.035f;V3 p=onWeapon({.015f,.10f,.30f});Bit&q=bit(0,p,toWorld({any(.1f,.5f),any(.7f,1.5f),any(-.3f,.1f)}),any(.4f,.9f),any(.012f,.026f));q.grow=any(.20f,.42f);q.drag=2.4f;q.fall=-.5f;q.r=q.g=q.b=.62f;q.a=.17f*boil;q.spin=any(-1,1);}}
 if(phase==Camp||phase==Crossing||phase==Heart){
  gifts::ageFx(dt);gifts::weather_(dt);
  if(!replica)gifts::simulate(dt);
  if(!replica&&!gifts::living())die();
 }
 clock_+=cine?0:dt;horde::fade=black;
 // Rain finds the glass, a swim fills it, a roof lets it dry. The link gives way
 // under a blow, near the stone, and for a blink now and then.
 {static float next_=9,burst_=0;float open_=underground()?0.f:player.rain;cam::wet+=(mn(1,submerged>.5f?1.f:open_*1.25f)-cam::wet)*mn(1,dt*(open_>cam::wet||submerged>.5f?.55f:.16f));
  if((next_-=dt)<0){next_=armed::any(11,29);burst_=armed::any(.10f,.26f);}burst_-=dt;float by=1-sm(20,190,len(player.x-ruby.x,player.z-ruby.z));
  float to_=mx(mx(burst_>0?.20f:0,horde::hurtNow[1]*.52f),mx(.16f*by+.10f*by*sinf(elapsed*3.1f)*sinf(elapsed*7.7f),still*.5f));if(lowFlash)to_*=.35f;cam::fuzz+=(to_-cam::fuzz)*mn(1,dt*(to_>cam::fuzz?30:6));}
 for(int i=0;i<3;i++)horde::rakeNow[i*4+2]=mx(0,horde::rakeNow[i*4+2]-dt/3.6f);
 flicker=.65f+.13f*sinf(elapsed*1.8f);
 float under_=len(player.x-above.x,player.z-above.z);
 stormTick(dt,rubyLeft);armed::storm={above.x,above.y+620,above.z,underground()?0.f:rubyLeft};armed::stormNow={stormLight,landing.x,landing.y,landing.z};
 armed::firePlace=gifts::emberAt;armed::fireW=gifts::emberLight;armed::fireCold=gifts::emberCold;
 armed::sparks=sparks;{float e=size(V3{player.x,eyeHeight,player.z}-ruby),c=len(player.x-camp.x,player.z-camp.z);if(e<60&&rubyLeft>0){armed::glowPlace=ruby+V3{0,rubyTall*.55f,0};armed::glowW=(2.1f+.70f*seamsLeft+2.6f*flicker+9.f*stormLight)*rubyLeft;thing[RubyT].glow=(.10f+.30f*flicker+1.6f*stormLight)*rubyLeft;}else armed::glowW=0;(void)c;}
 // Bind the actual damage volumes to the crystal. The last fracture goes
 // dark while sealed, then relights in sync with its impact sound.
 for(int i=0;i<3;i++){
  float pulse=.86f+.14f*sinf(elapsed*3+i);
  float hot=route.limit>0?.055f+.085f*pulse:(1.f+.65f*(1-seamHp[i]/1500))*pulse;
  fissures[i*4]=seams[i].x;fissures[i*4+1]=seams[i].y;fissures[i*4+2]=seams[i].z;
  fissures[i*4+3]=seamHp[i]>0?hot*rubyLeft:0;
 }
 if(!cine&&phase!=Boat)player.hour=mn(mx(19.2f,nightfall),player.hour+dt*.0017f);if(phase==Quiet_)player.hour=6.4f+clock_*.004f;
 if(phase==Boat||phase==Quiet_||phase==Dead){foley::radioLoss=0;radio(dt);}
 if(cine)film(dt);sweep(dt);if(cine){for(auto&z:zed)z.mind.wake=0;return;}
 if(replica&&phase!=Quiet_&&phase!=Dead){
  radio(dt);progress(dt);return;
 }
 easeTop=player.quality==2?.72f:player.quality==1?.87f:.95f;
 if(phase==Camp||phase==Crossing||phase==Heart){
  auto&D=director;auto&mouth=hollows::site[lair];
  D.mouth=len(player.x-mouth.x,player.z-mouth.z)<85;
  D.hall=underground();D.armed=holds();
  if(D.armed){
   D.observe(dt,opticalDT*1000,player.quality);
   D.tick(dt,horde::health,horde::killed,under_,horde::sinceHurt<5||horde::lastHit<4,
    D.mouth||slopeAt(player.x,player.z)>.48f,forest(player.x,player.z)>.46f);
   breathe(dt);armed::exertion=mix(armed::exertion,mx(tired,mx(sm(60,10,horde::health),.55f*sm(3,7,len(vx,vz)))),mn(1,dt*1.45f));
   if((D.breath-=dt)<0){
    D.breath=tired>.35f?mix(1.9f,1.05f,tired):D.draw(2.5f,4.4f);
    if(armed::exertion>.27f||D.fear>.55f){
     int cue=armed::exertion>.78f?foley::BreatheFast:armed::exertion>.36f?foley::BreatheHard:foley::BreatheFear;
     foley::send(cue,.17f+.30f*armed::exertion,1,.09f,.2f,foley::Dead,tired>.5f?3:2);
    }else if(D.beat==Relief&&D.age<4)foley::send(foley::Recover,.19f,1,0,.2f,foley::Dead,2);
    else if(!talking()&&D.beat==Calm&&D.draw(0,1)<.22f)foley::send(foley::BreatheSlow,.09f,1,0,.2f,foley::Dead,1);
   }
   crossing(dt);ambience(dt,under_);
   for(int i=0;i<3;i++){
    auto&p=route.posts[i];
    // Ember light follows the grain of the object, with a double pulse on victory.
    float beat=.5f+.5f*sinf(elapsed*(route.stand==i?5.f:1.6f));
    thing[Post0+i].glow=p.reward>=0?0:p.won?1.2f+.9f*beat:.18f+.34f*beat;
   }
   if(route.limit>0){
    if(size(horde::targetAt(ruby)-ruby)<36&&(D.hall||gifts::members()>1))route.limit=mx(0,route.limit-dt);
    D.stand=route.limit;D.big=true;D.goal=D.hallGoal();
    if(route.limit<=0){announce("Break the last seam");foley::send(foley::RubyHit,.75f,1.32f);}
   }else if(D.stand>0)D.stand-=dt;
  }
  const V3* alarm=route.stand>=0?&route.posts[route.stand].pos:
                    (D.hall&&D.stand>0?&ruby:nullptr);
  for(auto&l:lines_)l.age+=dt;if(armed::on&&armed::sinceShot<1.5f&&!down_())firedAlong(gifts::local,armed::eyeAt(),unit(armed::aimed()),armed::now==armed::flame); // where the muzzle goes next, they have learned to mind
hots=0;for(auto&b:gifts::blazes)if(b.left>.15f&&hots<56)hot[hots++]={b.p,b.r};
  people_(dt,alarm);
  {static float hush_=1;bool holding_=D.beat==Build&&D.left<4.2f&&!D.hall&&hunting<14;hush_+=((holding_?.12f:1.f)-hush_)*mn(1,dt*(holding_?1.5f:3.f));foley::hushed=hush_;
   if(D.broke){D.broke=false;if(D.armed){hush_=1;float a=armed::any(0,TAU);for(int i=0;i<3;i++)foley::send(i?foley::PaleHunt:foley::PaleCall,i?.62f:.95f,armed::any(.80f,1.02f),9*sinf(a+i*2.1f),9*cosf(a+i*2.1f),foley::Dead,3,i*.42f);foley::send(foley::Rush,.72f,.82f,0,6,foley::Dead,2,.5f);}}}
  bool loud=hunting>=8||D.stand>0;
  {float way=len(player.x-beacon.x,player.z-beacon.z)/mx(1,len(camp.x-beacon.x,camp.z-beacon.z));
   if(black<.2f)tell(0);if(len(player.x-camp.x,player.z-camp.z)>14||clock_>40)tell(1);if(way<.93f)tell(2);if(horde::killed-killedAt>=1)tell(4);if(gifts::self().level>0)tell(5);if(way<.62f)tell(6);if(way<.34f)tell(7);
   storyTick(dt,hunting>=3||D.stand>0||gifts::holding());}
  foley::radioLoss=1-sm(40,410,under_);
  radio(dt,loud);
  // Consume events even when the channel is occupied. A late comment
  // about an old kill or a weapon already put away makes no sense.
  if(horde::heads!=D.good){
   D.good=horde::heads;
   if(!loud&&phase==Crossing&&horde::response.chain>=3)react(25);
  }
  if(called!=D.heardCalls){
   D.heardCalls=called;
   if(!loud&&!said[Caller1])react(34);
  }
 }
 // What he gives away by moving.
 if(foot!=stepped&&phase!=Dead){stepped=foot;float v=len(vx,vz);if(v>.3f)footNoise(me(),v>5.f,keys['C']&&!keys[16]);}{static bool air=false;if(airborne)air=true;else if(air){air=false;noise(me(),15,.40f);}static armed::Act last=armed::Rest;if(armed::act!=last&&armed::act==armed::Reloading)noise(me(),10,.30f);last=armed::act;}
 switch(phase){
 case Boat:black=1;if(!talking()||clock_>70||hurry>0){hurry=0;hush();phase=Camp;clock_=0;say(Camp2);}break;
 case Camp:
  black=mx(0,black-dt*1.1f);
  if(len(player.x-camp.x,player.z-camp.z)>16){
   if(holds()){phase=Crossing;clock_=0;}
   else if(!talking())say(NoGun);
  }
  break;
 case Crossing:case Heart:{
  bool below=underground();float e=size(me()-ruby);
  if(phase==Crossing&&((below&&e<34)||(gifts::members()>1&&size(horde::targetAt(ruby)-ruby)<34))){
   hush();phase=Heart;clock_=0;say(Heart1);
  }
  if(phase==Heart){
   if(seamsLeft==2&&!lured){lured=true;say(Lure1);}
   if(seamsLeft==1)say(Lure2);
   break;
  }
  if(!below&&len(player.x-beacon.x,player.z-beacon.z)<60)tell(8);
  if(!below&&under_>70&&under_<260&&!said[Mouth1]&&!hunting)remark(Near1);
  if(hunting>=8||talking())break;
  float c=cos(player.yaw),s=sin(player.yaw);
  for(auto&z:zed)if(lives(z)&&z.away<30){
   V3 d=z.p-me();float f=(s*d.x-c*d.z)/mx(.1f,len(d.x,d.z));
   if(z.mind.mood==horde::Call){remark(Caller1);continue;}
   if(f<.93f||z.away>16||!horde::canSee(z.p.x,z.p.y+1.5f,z.p.z))continue;
   if(z.crawl>0)remark(Crawl1);
   else if(!hunting&&z.mind.mood==horde::Rest)tell(3);
  }
  break;}
 case Breaking:break;
 case Quiet_:black=mx(0,black-dt*.4f);if(clock_>26&&clock_<32&&!talking())say(Reactions+58+int(director.landed*2>=director.fired));if(clock_>75&&!talking()&&!menu){menu=1;showMap=0;turnTo(PageFallen);clock_=-1e6f;}break;
 case Dead:if(clock_>6.2f)black=mn(1,black+dt*.5f);if(clock_>3.2f)say(Dead1);if(clock_>9.f&&!menu){menu=1;showMap=0;turnTo(PageFallen);}break;
 default:break;}}
}
