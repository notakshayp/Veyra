#pragma once
#include <random>
#include <ctime>
// A lab, an island full of them, and a helicopter that will not wait for long.
// From the moment you wake to the flight home. Included by game.h, which hands over the walk and gets it back unchanged.
#include "script.h"
#include "ware.h"
namespace raid{static bool raidLives();}
#include "mind.h"
#include "props.h"
namespace raid{
enum Phase{Off,Boat,Camp,Crossing,Heart,Breaking,Quiet_,Dead};static Phase phase=Off;static bool on=false,quick=false;static ::State before;static float clock_=0,black=0,hurry=0,stepped=0,trailed=0;static V3 camp,pad; // where you wake, and where you are fetched from
static float campYaw=0,shake_=0;static bool cine=false;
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
#include "rescue_places.h"
static void ways_(){ // the road round the lake, on the ground the tests know
 roadN=0;mouthN=0;auto&S_=hollows::site[0];for(auto&m:worthy::ways()[0].at)if(mouthN<8){float u=m.x,t=m.z;hollows::bend(0,u,t);float x=S_.x+u,z=S_.z-t;auto st=hollows::stand(x,z,S_.base+4);mouthWay[mouthN++]={x,st.floor,z};} // the falls cave is still there, and they will follow you in
 roofOpen=seed==paleKey;roofAt={-1481.5f,70,-150.5f};if(pinned()){road[roadN++]=camp;for(auto&q:standsAt)road[roadN++]={q.x,q.y,q.z};road[roadN++]=pad;}
}
// ---- Beginning and end ----------------------------------------------------------------
static void die(){
 if(phase==Dead)return;
 horde::health=0;phase=Dead;clock_=0;armed::wantFire=armed::wantAim=false;
 memset(keys,0,sizeof keys);walkMode=0;hush();said[Dead1]=false;
}
static void harm(float much,V3 from){using namespace horde;if(!on||cine||phase==Dead||photo)return;int id=gifts::nearestPlayer(from);if(id<0)return;if(id==gifts::local)struckFrom=from;
 // Solo already faces more heavies over time. Keep the late damage
 // ramp from turning one missed reload into a two-hit finish.
 float escalation=mn(director.soloNormal()?.16f:.44f,director.time/1500.f);
 gifts::hurt(id,much*rules::bite()*(1+escalation));
 if(!gifts::living())die();
 if(id!=gifts::local)return;
 route.belief=mx(.08f,route.belief-much*.008f);horde::health=gifts::self().hp;sinceHurt=0;hurt=mn(1,hurt+.45f);sting=1;foley::send(foley::Thud,.5f,.8f);
 {float side_=(cosf(player.yaw)*(from.x-player.x)+sinf(player.yaw)*(from.z-player.z));int k=0;for(int i=1;i<3;i++)if(horde::rakeNow[i*4+2]<horde::rakeNow[k*4+2])k=i; // the oldest gives way
  float*r=horde::rakeNow+k*4;r[0]=clamp(.5f+(side_>0?1:-1)*armed::any(.10f,.30f),.12f,.88f);r[1]=(side_>0?1.f:-1.f)*armed::any(.35f,1.05f);r[2]=1;r[3]=clamp(much/16,.45f,1)+int(armed::any(1,60));}
 if(director.painRest<=0){foley::send(much>20?foley::Pain:foley::Ache,.32f,1,0,.14f,foley::Dead,3);director.painRest=5.5f;}float a=atan2(from.x-player.x,player.z-from.z)-player.yaw,soft_=lowShake?.35f:1.f;armed::kickTurn.hit({armed::any(-1,1)*1.2f*soft_,(float)sin(a)*-1.6f*soft_,(float)sin(a)*1.4f*soft_});player.pitch=clamp(player.pitch+armed::any(-.03f,.02f)*soft_,-1.45f,1.45f);if(horde::health>0&&horde::health<38&&horde::health+much>=38)remark(Hurt1);
}
}
#include "last.h"
#include "rescue.h"
namespace raid{
static bool raidLives(){return on&&phase!=Dead&&!cine&&!photo;}
static float shot(V3 o,V3 d,float reach,bool rifle);
static void thrown(const Zed& z,V3 way){ // somebody landed on you
 if(!raidLives()||gifts::nearestPlayer(z.p)!=gifts::local)return;float soft_=lowShake?.35f:1.f;
 vx+=way.x*5.2f;vz+=way.z*5.2f;armed::kickTurn.hit({-2.4f*soft_,armed::any(-1,1)*2.f*soft_,armed::any(-1,1)*2.4f*soft_});armed::jolt.hit({-.9f*soft_,armed::any(-.5f,.5f)*soft_,0});armed::aim=0;foley::send(foley::Flesh,.7f,.75f,0,.2f,foley::Dead,4);}
static void struckBy(float much,V3 from){
 if(director.soloNormal()&&director.struckRest>0)return;
 auto& self=gifts::self();float before=self.hp+self.shield;
 harm(much*1.45f,from);
 if(director.soloNormal()&&self.hp+self.shield<before){
  director.struckRest=.48f;
  // Defer reinforcements when cornered. This never despawns a threat
  // and the final push still runs on schedule.
  if(self.hp<45&&(!director.hall||director.stand>14))
   director.pack=mx(director.pack,4.f);
  self.regen=mn(self.regen,2.25f);
 }
}
static void bleeds(V3,V3,float){}
static void seize(const Zed& z){
 if(gifts::self().ghost>0||z.mind.friendId>=0||director.immunity>0||!raidLives())return;
 if(z.mind.heavy){
  V3 shove=unit(me()-z.p);vx+=shove.x*3.6f;vz+=shove.z*3.6f;
 }else if(z.tint%6==0&&z.crawl<=0){
  director.grab=director.soloNormal()?.96f:1.4f;director.immunity=director.soloNormal()?9:7;announce("Grabbed     E to break free");
 }
}
static void hook(){horde::knocked=thrown;horde::holdPlayer=seize;armed::struck=shot;armed::strike_=horde::swat;armed::stains=horde::soaked;horde::speak=horde::voice;horde::bite=struckBy;horde::bleed=nullptr;armed::layered_=true;}
// ---- Breath -----------------------------------------------------------------------------
// Sprint is a burst. The weapon rig signals fatigue without a HUD meter.
// Holding Shift at low reserve cannot start another dash.
static float tired=0,lungs=1,rested=0;
static bool down_(){return gifts::down();}
static float legs(){
 if(!keys[16])return 1.f;
#ifdef VEYRA_BLOOD
 return vport::checked(veyra_stride(lungs,rules::now.hard));
#else
 return mix(rules::now.hard==rules::Nightmare?.61f:rules::now.hard==rules::Story?.84f:.68f,1.f,sm(0,.52f,lungs));
#endif
}
static void breathe(float dt){
 float speed=len(vx,vz);
 bool trying=keys[16]&&(keys['W']||keys['A']||keys['S']||keys['D']||speed>3);
 if(trying){
  float seconds=rules::now.hard==rules::Nightmare?9.5f:rules::now.hard==rules::Story?15.f:director.soloNormal()?12.5f:11.f;
  if(speed>3.f)lungs=mx(0, lungs-dt/(seconds*(1+2*gifts::self().val(gifts::Haste))));
  rested=0;
 }else if(!airborne){
  rested+=dt;
  if(rested>.65f)lungs=mn(1,lungs+dt/(speed<.6f?3.6f:5.4f));
 }
 float want=sm(.62f,.03f,lungs);
 tired+=(want-tired)*(1-expf(-dt*(want>tired?2.7f:1.45f)));
 if(tired<.003f)tired=0;
}
static bool oldLamp=false;
static void ambience(float dt,float distance){
 auto&D=director;
 float near=1-sm(45,230,distance);
 unease::danger=mix(unease::danger,clamp(mx(D.fear,hunting/30.f)),mn(1,dt*2));
 float rain=sm(D.storm,D.storm+18,D.time)*(1-sm(D.storm+52,D.storm+87,D.time));
 player.rain=mx(rain*.76f,squall*.72f);player.wind=.33f+.31f*D.fear+.27f*mx(rain,squall);
 const bool clearDay=rules::now.sky==rules::ClearDay;
 player.cloud=clearDay?.18f+.57f*rain+.045f*D.fear:mn(.96f,(nightfall>20?.44f:.66f)+.24f*mx(rain,squall*1.15f)+.08f*D.fear);
 player.mist=clearDay?.031f+.062f*D.fear+.18f*rain+.03f*near:.065f+.23f*D.fear+.16f*rain+.08f*near;
 float dusk=sm(0,1,mx(D.time/380.f,1-distance/mx(1,len(camp.x-pad.x,camp.z-pad.z))));
 player.hour=mx(player.hour,mn(player.hour+dt*.024f,clearDay?14.6f+1.7f*dusk:17.35f+1.85f*dusk));
 (void)near;
}
static void setSky(){
 nightfall=squall=0;int sky=rules::now.sky;if(sky==rules::Any)sky=int(hash1(U(elapsed*1000)+91u)%3);
 if(sky==rules::ClearDay){player.hour=14.6f;player.cloud=.18f;player.mist=.031f;}
 if(sky==rules::Night){nightfall=22.2f;player.hour=21.7f;player.cloud=.42f;lampOn=true;}
 if(sky==rules::Storm){squall=1;player.hour=16.6f;player.cloud=.97f;player.rain=.82f;player.mist=.26f;player.wind=.92f;player.preset=3;}
}
// The recording clock advances with mission ticks, independently of
// accelerated weather, phase transitions, camera changes and kills.
static time_t recordStart=0;
static double recordSeconds=0;
static void begin(U sessionSeed=0){
 gifts::clearFlares();clearDead();nextStalk=armed::any(55,85);nextWake=24;dread=0;
 if(!on&&!sessionSeed)rules::now=rules::wanted;
 if(on||photo||islandAsked||!horde::ready)return;ware::load();gifts::init(sessionSeed?sessionSeed:hash1(seed+U(elapsed*1000)),true);tide=Breakwater();armed::charge=0;oldLamp=lampOn;before=player;savedWalk=&before;on=true;foley::mission=true;director=Director();called=hunting=0;horde::killed=horde::heads=0;raidAsked=false;lowMotion=calmPaper;lowFlash=calmFlash;armed::softShake=lowShake=calmShake;horde::clear();horde::pools.clear();horde::on=true;horde::phase=horde::Off;horde::fade=0;hush();resetAir(sessionSeed?sessionSeed:U(elapsed*1000));radioRest=0;trail={};hand=Hand();still=0;tired=rested=0;lungs=1;memset(said,0,sizeof said);telling=Telling();for(int w=0;w<armed::gunsN;w++)armed::have[w]=hiddenOnWall[w]=false;if(armed::on)armed::bring(false);armed::next_=0;armed::curtain=false;for(bool&h:armed::have)h=true;armed::bring(true); // every gun is carried from the start, the M4 in your hands
 RNG r{sessionSeed?sessionSeed:hash1(seed*13u+U(elapsed*1000)*7u+1+U(std::random_device{}()))};r.next();director.random.v=r.v;director.start(Calm,director.draw(8,14));director.storm=director.draw(90,135);RNG place_{layoutKey};place_.next();build();if(pinned()){camp={landingPlace.x,ground(landingPlace.x,landingPlace.z),landingPlace.z};campYaw=landingPlace.yaw;pad={standsAt[2].x+38,0,standsAt[2].z+46};if(nearPad)pad=atCamp({0,0,-9});pad.y=ground(pad.x,pad.z);}else choosePlaces(r);ways_();settle_(camp,pad,r,1);outposts(homeGround?place_:r);beamUp=0;aboard=0;boarding=0;wake_=Wake();flight_=Flight();droneOn=gone_=shownEnd=false;riding=false;harnessGrip=0;
 cine=false;killedAt=horde::killed;horde::health=100;horde::hurt=horde::sting=0;horde::sinceHurt=9;horde::humpX=1e9f;horde::chartAge=9;horde::todo_=0;armed::dice.v=hash1(U(elapsed*1000)+77u);hook();
 V3 p=lab?fromLab(standIn(gifts::local)):atCamp({.0f,0,1.2f});player.x=p.x;player.z=p.z;player.yaw=campYaw;player.pitch=.02f;player.fixed=1;player.hour=17.35f;player.preset=0;player.cloud=.66f;player.mist=.07f;player.wind=.45f;player.rain=0;lampOn=false;walkMode=0;memset(keys,0,sizeof keys);resetMotion();setSky();
 recordStart=0;recordSeconds=0;
 gifts::self().at=me();phase=Camp;clock_=0;black=quick||sessionSeed?0:.92f;stepped=foot;
 if(!homeGround){for(int i=0;i<6;i++)horde::onGround(fromLab({armed::any(-1.5f,1.5f),.4f,armed::any(-4.2f,-.8f)}),armed::any(.14f,.38f));if(!quick)wakeUp();else beamUp=1;if(!quick)gap=1.18f;for(int k=Lab1;k<=Lab7&&!quick;k++)say(k);if(quick)said[Lab7]=true;}}
static void leave(){armed::man::releaseWinches();wake_.t=-1;rotorWash[3]=0;droneOn=gone_=shownEnd=false;riding=false;harnessGrip=0;
 if(!on)return;hush();cam::blood=cam::wet=cam::fuzz=cam::freeX=cam::freeY=0;memset(horde::rakeNow,0,sizeof horde::rakeNow);gifts::init(0,false);gifts::clearFlares();clearDead();armed::storm={};tide=Breakwater();armed::charge=0;easeTop=1;wake_=Wake();ease=mx(ease,.68f);on=false;armed::pickup=armed::exertion=0;armed::reloadRate=1;armed::mastery=0;armed::inscribed=0;clearPosts();route=CrossingState();hand=Hand();still=0;lampOn=oldLamp;unease::danger=0;armed::stained=armed::belief=armed::runePower=0;foley::mission=false;horde::holdPlayer=nullptr;horde::knocked=nullptr;staredByGuest=nullptr;dread=0;director=Director();phase=Off;cine=false;horde::clear();horde::on=false;horde::fade=0;horde::pools.clear();horde::speak=nullptr;horde::bite=nullptr;dens.clear();for(auto&t:thing)t.here=false;armed::glowW=0;armed::layered_=false;armed::struck=nullptr;armed::strike_=nullptr;armed::stains=nullptr;armed::sparks=nullptr;armed::bits.clear();armed::marks.clear();horde::hurtNow[0]=horde::hurtNow[1]=horde::hurtNow[2]=0;horde::hurt=horde::sting=0;if(armed::on)armed::bring(false);armed::gunHidden_=armed::curtain=false;armed::grabT=-1;armed::checks=0;for(bool&h:armed::have)h=true;
 before.volume=player.volume;before.sensitivity=player.sensitivity;before.grade=player.grade;before.quality=player.quality;startBelow=before.fixed&2;before.fixed&=1;player=before;savedWalk=&player;resetMotion();}
static void again(){if(!on)return;leave();quick=true;begin();quick=false;static unsigned nextCall;int exchanges[]={7,3,6};tell(exchanges[nextCall++%3]);} // the same island, the same beach
static void sparks(std::vector<float>&fx){if(!on)return;gifts::drawEffects(fx);beacon_(fx);drawCables(fx);}
static float shot(V3 o,V3 d,float reach,bool rifle){
 if(director.salvo!=armed::shots){
  director.salvo=armed::shots;director.fired++;if(reportAt(o,armed::now,1)&&phase==Crossing)remark(Shot1);
 }
 float prev=horde::lastHit;horde::lastHit=1e5f;
 float normal=armed::harmNow;armed::harmNow*=mix(.73f,1.27f,route.belief)*power();
 float stop=armed::now==armed::flame?gifts::flameCone(o,d,reach):horde::shot(o,d,reach,rifle),far=mn(stop,reach);armed::harmNow=normal;
 if(horde::lastHit>1e4f)horde::lastHit=prev;
 else if(director.hit!=armed::shots){director.hit=armed::shots;director.landed++;}
 return stop;}
// ---- A frame -----------------------------------------------------------------------------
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
 recordSeconds+=dt;
 clock_+=cine?0:dt;horde::fade=black;
 // Rain finds the glass, a swim fills it, a roof lets it dry. The link gives way
 // under a blow, near the stone, and for a blink now and then.
 {static float next_=9,burst_=0;float open_=underground()?0.f:player.rain;cam::wet+=(mn(1,submerged>.5f?1.f:open_*1.25f)-cam::wet)*mn(1,dt*(open_>cam::wet||submerged>.5f?.55f:.16f));
  if((next_-=dt)<0){next_=armed::any(11,29);burst_=armed::any(.10f,.26f);}burst_-=dt;
  float to_=mx(mx(burst_>0?.20f:0,horde::hurtNow[1]*.52f),still*.5f);if(lowFlash)to_*=.35f;cam::fuzz+=(to_-cam::fuzz)*mn(1,dt*(to_>cam::fuzz?30:6));}
 for(int i=0;i<3;i++)horde::rakeNow[i*4+2]=mx(0,horde::rakeNow[i*4+2]-dt/3.6f);
 float under_=len(player.x-pad.x,player.z-pad.z);if(waking()&&!cine){wakeTick(dt);}
 {bool shown_=said[Lab6]&&(saying!=Lab6||left_<3.2f)&&!waking();if(homeGround||phase==Crossing||phase==Heart||clock_>40)shown_=true;if(shown_&&beamUp<=0){foley::send(foley::Whump,.5f,.6f);}beamUp=mn(1,beamUp+(shown_?dt/2.6f:0));}
 if(!cine)shipTick(dt);
 armed::firePlace=gifts::emberAt;armed::fireW=gifts::emberLight;armed::fireCold=gifts::emberCold;
 armed::sparks=sparks;armed::glowW=0;if(flight_.here&&(phase==Heart||cine)){armed::glowPlace=flight_.p+V3{0,-.4f,0};armed::glowW=fmodf(elapsed,1.1f)<.55f?3.4f:.7f;float dark_=sm(.10f,-.06f,sinf((player.hour-6)*PI/12));if(dark_>.05f){armed::glowPlace=flight_.p+shipQ(flight_).turn({0,-.6f,-7.5f});armed::glowW=700+30*dark_;}}
 if(gone_&&clock_>cutAt+4.5f){armed::glowPlace=pad+V3{0,2.2f,0};armed::glowW=(46+7*sinf(elapsed*9.1f)*sinf(elapsed*5.3f))*sm(cutAt+4.5f,cutAt+7,clock_);} // what is left is the burner, and those round it
 else if(beamUp>.1f&&!cine&&size(me()-pad)<70){armed::glowPlace=pad+V3{0,.9f,0};armed::glowW=beamUp*(6.2f+1.3f*sinf(elapsed*9.1f)*sinf(elapsed*5.3f));} // the burner under the smoke
 if(!cine&&phase!=Boat)player.hour=mn(mx(19.2f,nightfall),player.hour+dt*.0017f);
 if(phase==Boat||phase==Quiet_||phase==Dead||phase==Breaking){foley::radioLoss=0;radio(dt);}
 // Camera settings apply to a guest as well as the host.
 // Fine must resolve more terrain than Balanced even with the wide lens.
 easeTop=player.quality>=2?(baseM1?.77f:.89f):player.quality==1?.87f:.95f;
 if(cine){film(dt);if(!replica)people_(dt,&pad);return;}
 if(replica&&phase!=Quiet_&&phase!=Dead){
  if((phase==Camp||phase==Crossing||phase==Heart)&&!waking())breathe(dt);
  radio(dt);progress(dt);return;
 }
 if(phase==Camp||phase==Crossing||phase==Heart){
  auto&D=director;
  D.struckRest=mx(0,D.struckRest-dt);
  D.mouth=false;D.hall=phase==Heart;D.armed=holds()&&!waking();
  if(D.armed){
   D.observe(dt,opticalDT*1000,player.quality);
   D.tick(dt,horde::health,horde::killed,under_,horde::sinceHurt<5||horde::lastHit<4,
    D.mouth||slopeAt(player.x,player.z)>.48f,forest(player.x,player.z)>.46f);
   breathe(dt);armed::exertion=mix(armed::exertion,mx(tired,mx(sm(60,10,horde::health),.55f*sm(3,7,len(vx,vz)))),mn(1,dt*1.45f));
   // No periodic player vocal. Footfalls and the weapon rig already
   // follow movement. Leave space for approaching enemies.
   D.painRest=mx(0,D.painRest-dt);
   crossing(dt);ambience(dt,under_);
   for(int i=0;i<3;i++){
    auto&p=route.posts[i];
    // Ember light follows the grain of the object, with a double pulse on victory.
    float beat=.5f+.5f*sinf(elapsed*(route.stand==i?5.f:1.6f));
    thing[Post0+i].glow=p.reward>=0?0:p.won?1.2f+.9f*beat:.18f+.34f*beat;
   }
   if(route.limit>0){
    route.limit=mx(0,route.limit-dt);D.stand=mx(1,route.limit);D.big=true;D.goal=D.hallGoal(); // it is on its way, whoever is there to meet it
   }else if(D.stand>0)D.stand-=dt;
  }
  const V3* alarm=route.stand>=0?&route.posts[route.stand].pos:
                    (D.hall&&D.stand>0?&pad:nullptr);
  for(auto&l:lines_)l.age+=dt;if(armed::on&&armed::sinceShot<1.5f&&!down_())firedAlong(gifts::local,armed::eyeAt(),unit(armed::aimed()),armed::now==armed::flame); // where the muzzle goes next, they have learned to mind
hots=0;for(auto&b:gifts::blazes)if(b.left>.15f&&hots<56)hot[hots++]={b.p,b.r};
  people_(dt,alarm);
  {static float hush_=1;bool holding_=D.beat==Build&&D.left<4.2f&&!D.hall&&hunting<14;hush_+=((holding_?.12f:1.f)-hush_)*mn(1,dt*(holding_?1.5f:3.f));foley::hushed=hush_;
   if(D.broke){D.broke=false;if(D.armed){hush_=1;float a=armed::any(0,TAU);for(int i=0;i<3;i++)foley::send(i?foley::PaleHunt:foley::PaleCall,i?.62f:.95f,armed::any(.80f,1.02f),9*sinf(a+i*2.1f),9*cosf(a+i*2.1f),foley::Dead,3,i*.42f);foley::send(foley::Rush,.72f,.82f,0,6,foley::Dead,2,.5f);}}}
  bool loud=hunting>=8||D.stand>0;
  {if(phase==Crossing&&!talking()&&clock_>3)tell(0);if(horde::killed-killedAt>=1)tell(2);
   if(phase==Crossing){
    if(gifts::self().level>0)tell(4);
    if(clock_>32&&hunting==0)tell(3);
    if(clock_>66)tell(5);
    if(clock_>100&&under_<260)tell(6);
   }
   storyTick(dt,hunting>=3||D.stand>0||gifts::holding());}
  foley::radioLoss=.15f;
  // Drop stray transmissions immediately under fire, even before a full surge.
  bool stray=saying>=Lost||(queued&&queue_[0]>=Lost);
  radio(dt,loud||(stray&&(hunting>=3||horde::sinceHurt<1||armed::sinceShot<.4f)));
  // Consume events even when the channel is occupied. A late comment
  // about an old kill or a weapon already put away makes no sense.
  if(horde::heads!=D.good){
   D.good=horde::heads;
   if(!loud&&phase==Crossing&&horde::response.chain>=3)react(25);
  }
  if(called!=D.heardCalls){
   D.heardCalls=called;
   if(!loud&&!said[Caller1])remark(Reactions+35);
  }
 }
 intercept(dt,(phase==Crossing||(phase==Camp&&!waking()&&clock_>10))&&hunting<3&&director.stand<=0
           &&director.beat!=Surge&&!gifts::holding()&&horde::sinceHurt>6&&armed::sinceShot>2,
           player.rain>.24f,horde::health<45,horde::lastHit<20);
 // What he gives away by moving.
 if(foot!=stepped&&phase!=Dead){stepped=foot;float v=len(vx,vz);if(v>.3f)footNoise(me(),keys[16]&&v>3.f,keys['C']&&!keys[16]);}{static bool air=false;if(airborne)air=true;else if(air){air=false;noise(me(),15,.40f);}static armed::Act last=armed::Rest;if(armed::act!=last&&armed::act==armed::Reloading)noise(me(),10,.30f);last=armed::act;}
 switch(phase){
 case Boat:phase=Camp;break;
 case Camp:
  if(!waking())black=mx(0,black-dt*1.1f);if(waking())break;
  if(len(player.x-camp.x,player.z-camp.z)>16){
   if(holds()){phase=Crossing;clock_=0;}
   else if(!talking())say(NoGun);
  }
  break;
 case Crossing:case Heart:{
  if(phase==Crossing&&size(horde::targetAt(pad)-pad)<26){hush();phase=Heart;clock_=0;route.limit=holdFor;for(int k:{Hold1,Hold2,Hold3})say(k);noise(pad,140,1.4f);}
  if(phase==Heart){
   auto& r=route;if(r.limit<62&&r.limit>45)say(Hold4);if(r.limit<5.5f)say(Hold5);
   if(r.limit<=0){ // it is over you, and it does not hang there for ever
    boarding+=dt;if(boarding>5)say(Hold6);int alive=0,here=0,who=0;for(int i=0;i<4;i++){auto& b=gifts::party[i];if(!b.active||b.hp<=0)continue;++alive;V3 p=i==gifts::local?me():b.at;if(len(p.x-pad.x,p.z-pad.z)<30){++here;who|=1<<i;}}
    if(alive&&here&&boarding>1.2f&&(here==alive||boarding>28))depart(who);}
   break;
  }
  if(hunting>=8||talking())break;
  float c=cos(player.yaw),s=sin(player.yaw);
  for(auto&z:zed)if(lives(z)&&z.away<30){
   V3 d=z.p-me();float f=(s*d.x-c*d.z)/mx(.1f,len(d.x,d.z));
   if(z.mind.mood==horde::Call){remark(Caller1);continue;}
   if(f<.93f||z.away>16||!horde::canSee(z.p.x,z.p.y+1.5f,z.p.z))continue;
   if(z.crawl>0)remark(Crawl1);
   else if(!hunting&&z.mind.mood==horde::Rest)tell(1);
  }
  break;}
 case Breaking:break;
 case Quiet_:black=1;if(clock_>.6f&&!menu){menu=1;showMap=0;turnTo(PageFallen);clock_=-1e6f;}break;
 case Dead:if(clock_>3.6f)black=mn(1,black+dt*.72f);if(clock_>2.3f)say(Dead1);if(clock_>5.2f&&!menu){menu=1;showMap=0;turnTo(PageFallen);}break;
 default:break;}}
}
