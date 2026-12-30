#pragma once
// One soldier, one island, one stone. From the boat to the moment the light goes
// out. Included by game.h, which hands over the walk and gets it back unchanged.
#include "script.h"
#include "mind.h"
#include "props.h"
namespace raid{
enum Phase{Off,Boat,Camp,Crossing,Heart,Breaking,Quiet_,Dead};static Phase phase=Off;static bool on=false,quick=false;static ::State before;static float clock_=0,black=0,rubyLeft=1,wave=-1,flicker=0,hurry=0,stepped=0,trailed=0;static int seamsLeft=3,pointed=-1;static V3 camp,ruby,above;static float campYaw=0,shake_=0;static bool cine=false,lured=false;static U boltSeed=1;static float boltT=0;static float seamHp[3];
static bool hiddenOnWall[armed::gunsN];static bool holds(){for(int w=0;w<armed::gunsN;w++)if(armed::armed_have(w))return true;return false;}static int killedAt=0;
static Q facing(float yaw){return armed::spin({0,1,0},-yaw);} // the shelter's -z looks along yaw
static V3 atCamp(V3 a){return camp+facing(campYaw).turn(a);}
static const V3 hangs[armed::gunsN]={{.12f,-.045f,.055f},{-.02f,.030f,.050f},{.12f,-.020f,.055f},{.12f,-.020f,.055f},{.06f,-.020f,.055f}};
static armed::Pose pegPose(int w){ // lying on its pegs, muzzle to the left, top up
 Q f=facing(campYaw);Q lie=armed::man::fromAxes({0,0,-1},{0,1,0},{-1,0,0});V3 p=pegs[w]+hangs[w];return{atCamp(p),f*lie};}
static void hung(int pass){if(!thing[CampT].here||len(camp.x-player.x,camp.z-player.z)>60)return;for(int w=0;w<armed::gunsN;w++)if(armed::there(w)&&!armed::have[w]&&!hiddenOnWall[w])armed::man::hang(w,pegPose(w),pass);}
// ---- The place to land ----------------------------------------------------------------
static bool beach(RNG&r,V3 heart){
 auto in=[&](float a,float b){return a+(b-a)*r.next();};auto walked=[&](float x,float z){return !reached_||reached_[int((x+L0)/8)+int((z+L0)/8)*1024];};float best=-1e9f;V3 at{places[1].x,0,places[1].z};bool any_=false;
 for(int t=0;t<900;t++){float a=in(0,TAU),c=cos(a),s=sin(a),q=4000;for(;q>500;q-=10)if(relief(q*c,q*s)>1.4f)break;q-=6;float x=q*c,z=q*s;if(q<600||!walked(x,z))continue;float h=relief(x,z);if(h<1.3f||h>3.8f||slopeAt(x,z)>.16f)continue;
  bool flat=true;for(int k=0;k<10&&flat;k++){float b=k*TAU/10;for(float d:{4.f,9.f}){float g=relief(x+d*(float)cos(b),z+d*(float)sin(b));flat=flat&&g>.7f&&g<6.2f;}}if(!flat)continue;for(float d=15;d<70;d+=11){float g=relief(x-c*d,z-s*d);if(slopeAt(x-c*d,z-s*d)>.6f||g>30)flat=false;}if(!flat)continue;if(nearTrunk(x,z,5))continue;{float ex=heart.x-x,ez=heart.z-z,l=len(ex,ez),high_=0;for(float d=60;d<l;d+=50)high_=mx(high_,(relief(x+ex/l*d,z+ez/l*d)-h)/d);if(high_>.42f)continue;} // the red light must be in sight from here
  
  float far=len(x-heart.x,z-heart.z),v=in(0,1)-(far<1500?2:0)-(far>3300?1:0);if(v>best){best=v;at={x,0,z};any_=true;}}
 at.y=ground(at.x,at.z);camp=at;float sea=atan2(at.x,-at.z);campYaw=sea+PI+in(-.25f,.25f);return any_;} // its back to the land, its mouth to the water
static void heartOf(){ // the great hall of the dry cave
 const auto&h=hollows::halls[1][0];auto&s=hollows::site[1];float x=s.x+h.u,z=s.z-h.t;auto st=hollows::stand(x,z,s.base+h.y+2);ruby={x,st.floor,z};float top=relief(x,z);above={x,top+26,z};for(int i=0;i<8;i++){float a=TAU*i/8;above.y=mx(above.y,relief(x+30*(float)cos(a),z+30*(float)sin(a))+18);}}
// ---- Beginning and end ----------------------------------------------------------------
static void harm(float much,V3 from){using namespace horde;if(!on||cine||phase==Dead||photo)return;horde::health-=much;sinceHurt=0;hurt=mn(1,hurt+.45f);sting=1;foley::send(foley::Thud,.5f,.8f);float a=atan2(from.x-player.x,player.z-from.z)-player.yaw;armed::kickTurn.hit({armed::any(-1,1)*1.2f,(float)sin(a)*-1.6f,(float)sin(a)*1.4f});player.pitch=clamp(player.pitch+armed::any(-.03f,.02f),-1.45f,1.45f);if(horde::health<38)say(Hurt1);
 if(horde::health<=0){horde::health=0;raid::phase=Dead;clock_=0;armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);walkMode=0;hush();said[Dead1]=false;}}
static float shot(V3 o,V3 d,float reach,bool rifle);
static void hook(){brood::ready_();armed::struck=shot;brood::floorAt=[](float x,float z,float y){return horde::floorOf(x,z,y);};brood::mind=step_;wounded=harm;armed::layered_=true;}
static void begin(){
 if(on||photo||islandAsked||!brood::grown)return;brood::load(0);before=player;savedWalk=&before;on=true;raidAsked=false;brood::clear();hush();memset(said,0,sizeof said);for(int w=0;w<armed::gunsN;w++)armed::have[w]=hiddenOnWall[w]=false;if(armed::on)armed::bring(false);armed::next_=0;armed::curtain=false;
 RNG r{hash1(seed*13u+U(elapsed*1000)*7u+1)};r.next();heartOf();beach(r,ruby);build(seed^U(r.next()*1e9f));settle_(camp,ruby,r,1);thing[RubyT]={true,ruby,Q(),.55f,thing[RubyT].first,thing[RubyT].n,{}};thing[CampT]={true,{camp.x,camp.y-.02f,camp.z},facing(campYaw),.5f,thing[CampT].first,thing[CampT].n,{}};
 seamsLeft=3;for(auto&h:seamHp)h=1500;rubyLeft=1;wave=-1;cine=lured=false;killedAt=brood::killed;horde::health=100;horde::hurt=horde::sting=0;horde::sinceHurt=9;horde::humpX=1e9f;horde::chartAge=9;horde::todo_=0;armed::dice.v=hash1(U(elapsed*1000)+77u);hook();
 V3 p=atCamp({.0f,0,3.4f});player.x=p.x;player.z=p.z;player.yaw=campYaw;player.pitch=.02f;player.fixed=1;player.hour=17.35f;player.preset=0;player.cloud=.62f;player.mist=.07f;player.wind=.45f;player.rain=0;lampOn=false;walkMode=0;memset(keys,0,sizeof keys);resetMotion();
 phase=Boat;clock_=0;black=1;stepped=foot;if(quick){phase=Camp;black=0;}else for(int i=Boat1;i<=Boat5;i++)say(i);}
static void leave(){
 if(!on)return;on=false;phase=Off;cine=false;brood::clear();dens.clear();hush();for(auto&t:thing)t.here=false;armed::glowW=0;armed::layered_=false;armed::struck=nullptr;armed::strike_=nullptr;armed::stains=nullptr;armed::sparks=nullptr;brood::mind=nullptr;armed::bits.clear();armed::marks.clear();horde::hurtNow[0]=horde::hurtNow[1]=horde::hurtNow[2]=0;horde::hurt=horde::sting=0;if(armed::on)armed::bring(false);armed::gunHidden_=armed::curtain=false;armed::grabT=-1;armed::checks=0;for(bool&h:armed::have)h=true;
 before.volume=player.volume;before.sensitivity=player.sensitivity;before.grade=player.grade;before.quality=player.quality;startBelow=before.fixed&2;before.fixed&=1;player=before;savedWalk=&player;resetMotion();}
static void again(){if(!on)return;leave();quick=true;begin();quick=false;}
// ---- The stone -------------------------------------------------------------------------
static void boltAt(std::vector<float>&fx,V3 a,V3 b,float wide,float hot,int parts,float wander,U key){RNG r{hash1(key)};r.next();V3 was=a;for(int i=1;i<=parts;i++){float t=float(i)/parts;V3 p=armed::lerp(a,b,t);float w=wander*(float)sin(PI*mn(1,t*1.05f+.02f));p=p+V3{(r.next()*2-1)*w,(r.next()*2-1)*w*.3f,(r.next()*2-1)*w};V3 d=p-was;float l=size(d);if(l<.01f)continue;V3 u=d*(1/l);for(int s=0;s<2;s++){float ww=s?wide*6.f:wide,h=s?hot*.10f:hot;for(float v:{p.x,p.y,p.z,ww,u.x,u.y,u.z,1.f,s?1.0f*h:1.6f*h,s?.02f*h:.24f*h,s?.05f*h:.30f*h,s?.55f:1.f,0.f,l*1.06f,0.f,1.f})fx.push_back(v);}was=p;}}
static void sparks(std::vector<float>&fx){ // the light that stands over the island
 if(!on||rubyLeft<=0)return;float f=flicker*rubyLeft;U k=boltSeed;V3 sky{above.x+90,above.y+5200,above.z-60};float d=len(player.x-above.x,player.z-above.z),w=clamp(.35f+d*.0011f,.4f,3.4f);
 bool under_=inRock(player.x,player.z)&&hollows::stand(player.x,player.z,feet).under;if(!under_){for(float v:{sky.x,sky.y,sky.z,w*5.5f,.0173f,.9998f,-.0115f,1.f,.75f*rubyLeft,.020f*rubyLeft,.045f*rubyLeft,.30f,0.f,5200.f,0.f,1.f})fx.push_back(v);for(int i=0;i<3;i++)boltAt(fx,above,sky,w*(i?.5f:1.f),f*(i?3.f:7.f),64,46+20*i,k+i*71u);if(f>.8f)boltAt(fx,armed::lerp(above,sky,.10f+.25f*((k&255)/255.f)),above+V3{((k>>8&255)/255.f-.5f)*900,500,((k>>16&255)/255.f-.5f)*900},w*.4f,3*f,14,40,k+997u);}
 float e=size(V3{player.x,eyeHeight,player.z}-ruby);if(e<70){auto top=ruby+V3{0,rubyTall*.92f,0};auto st=hollows::stand(ruby.x,ruby.z,ruby.y+2);V3 roof{ruby.x,mn(st.roof,ruby.y+17)-.1f,ruby.z};boltAt(fx,top,roof,.045f,6*f,9,.6f,k+5u);for(int i=0;i<2;i++){float a=(k>>(i*9)&511)*.0123f;boltAt(fx,top-V3{0,1.2f,0},ruby+V3{7.5f*(float)cos(a),.2f+(k>>20&7)*.9f,7.5f*(float)sin(a)},.022f,4*f,8,.7f,k+31u*i+9u);}}}
static void chips(V3 p,V3 d,int n){for(int i=0;i<n*4;i++){armed::Bit&b=armed::bit(2,p,d*-armed::any(.5f,4)+V3{armed::any(-3,3),armed::any(.5f,4),armed::any(-3,3)},armed::any(.6f,1.6f),armed::any(.008f,.030f));b.fall=9.8f;b.spin=armed::any(-9,9);b.r=1.5f;b.g=.03f;b.b=.09f;b.a=1;b.glow=1;}}
static void hitSeam(int i,V3 p,V3 d,float much){seamHp[i]-=much;chips(p,d,4);foley::send(foley::RubyHit,.55f,armed::any(.85f,1.2f)*(1+.25f*(3-seamsLeft)));if(seamHp[i]>0)return;seamsLeft--;chips(p,d,26);foley::send(foley::Boom,.55f,1.5f);horde::sting=.6f;noise(ruby,400,2.2f);for(int k=0,made=0;k<50&&made<3+2*(3-seamsLeft);k++){float a=any(0,TAU),r=any(7,13),x=ruby.x+r*(float)cos(a),z=ruby.z+r*(float)sin(a);auto st=hollows::stand(x,z,ruby.y+1);if(!st.under||st.wall||absf(st.floor-ruby.y)>2)continue;static const int who[]={brood::Hound,brood::Walker,brood::Springer,brood::Skitter};int b=spawn(who[int(any(0,3.99f))],x,z,any(0,TAU));if(b<0)break;auto&q=beast[b];q.p.y=st.floor;q.mind.rise=1;q.mind.wake=2;q.mind.mood=Beast::Hunt;q.mind.heard=me();made++;}
 if(seamsLeft<=0){phase=Breaking;cine=true;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);foley::send(foley::RubyHit,1,.45f);}}
static float shot(V3 o,V3 d,float reach,bool rifle){
 noise(o,rifle?125:78,rifle?1.15f:1.f);say(Shot1);float stop=brood::shot(o,d,reach,rifle),far=mn(stop,reach);
 if(seamsLeft>0&&thing[RubyT].here&&size(o-ruby)<70){float f;for(int i=0;i<3;i++)if(seamHp[i]>0&&horde::ball(o,d,ruby+seams[i],ruby+seams[i]*.4f+V3{0,seams[i].y*.6f,0},.62f,f)&&f<far){hitSeam(i,o+d*f,d,rifle?54:44);return f;}if(horde::ball(o,d,ruby,ruby+V3{0,rubyTall*.9f,0},rubyTall*.15f,f)&&f<far){chips(o+d*f,d,3);return f;}}
 return stop;}
// ---- A frame -----------------------------------------------------------------------------
static void film(float dt){ // the camera lets go of him, rises through the hill and looks at the whole island
 clock_+=dt;static V3 from;static float y0,p0;static bool blown;if(clock_<=dt*1.5f){from={player.x,eyeHeight,player.z};y0=player.yaw;p0=player.pitch;blown=false;armed::on=false;}
 float t=clock_;auto&p=player;V3 out=unit(V3{ruby.x-camp.x,0,ruby.z-camp.z}*-1.f);if(t<2.6f){V3 to=ruby+V3{0,rubyTall*.5f,0};float k=sm(0,2.4f,t);p.yaw=y0+armed::man::round_(atan2(to.x-from.x,from.z-to.z)-y0)*k;p.pitch=mix(p0,atan2(to.y-from.y,len(to.x-from.x,to.z-from.z)),k);eyeHeight=from.y;shake_=.012f*t;rubyLeft=mx(.25f,1-.2f*t);p.yaw+=shake_*(float)sin(t*61);p.pitch+=shake_*(float)sin(t*47);if(t>2.3f)black=mn(1,black+dt*4);return;}
 float u=clamp((t-2.6f)/13.f),k=u*u*(3-2*u);if(t<3.6f)black=mx(0,1-(t-2.7f)*1.6f);V3 c=above+out*mix(70,760,k)+V3{0,mix(30,430,k),0};float g=ground(c.x,c.z);c.y=mx(c.y,g+12);p.x=c.x;p.z=c.z;eyeHeight=c.y;feet=c.y-1.7f;V3 look_=armed::lerp(above+V3{0,150,0},above+V3{0,-60,0},sm(.15f,.8f,u))-c;p.yaw=atan2(look_.x,-look_.z);p.pitch=atan2(look_.y,len(look_.x,look_.z));vx=vz=0;
 if(t<6.2f){rubyLeft=.5f+.5f*(float)sin(t*23)*(float)sin(t*7);if(rubyLeft<0)rubyLeft=0;if(int(t*3)!=int((t-dt)*3))foley::send(foley::Thunder,.55f,armed::any(.8f,1.2f));}
 else if(!blown){blown=true;rubyLeft=0;wave=0;foley::send(foley::Boom,1.f,1);horde::sting=.0f;hush();}
 if(t>15.8f)black=mn(1,black+dt*.8f);if(t>17.6f){cine=false;armed::on=holds();armed::man::placed=false;V3 q=ruby+V3{3.5f,0,6.f};p.x=q.x;p.z=q.z;for(int i=0;i<40&&hollows::stand(p.x,p.z,ruby.y+1).wall;i++){p.x=ruby.x+(6+i*.15f)*(float)cos(i*.7f);p.z=ruby.z+(6+i*.15f)*(float)sin(i*.7f);}startBelow=true;p.yaw=atan2(ruby.x-p.x,p.z-ruby.z);p.pitch=0;resetMotion();phase=Quiet_;clock_=0;rubyLeft=0;thing[RubyT].glow=0;p.cloud=.15f;p.hour=6.4f;for(int i=After1;i<=After4;i++)say(i);}}
static void sweep(float dt){ // the ring that crosses the island, and what it leaves of them
 if(wave<0)return;float was=wave;wave+=dt*230;for(int i=0;i<int(300*dt*60/60+1)&&wave<4200;i++){for(int q=0;q<9;q++){float a=armed::any(0,TAU),x=above.x+wave*(float)cos(a),z=above.z+wave*(float)sin(a);if(absf(x)>4000||absf(z)>4000)continue;float g=mx(ground(x,z),waterAt(x,z)),d=len(x-player.x,z-player.z);if(d>2600)continue;armed::Bit&b=armed::bit(0,{x,g+4,z},{(float)cos(a)*60,armed::any(6,20),(float)sin(a)*60},armed::any(.7f,1.5f),armed::any(12,30)*(1+wave*.0006f));b.grow=16;b.drag=1.6f;b.r=.70f;b.g=.27f;b.b=.25f;b.a=.40f;b.glow=.0f;}}
 for(auto&z:beast)if(z.here&&!z.piece){float d=len(z.p.x-above.x,z.p.z-above.z);if(d<wave&&d>=was-40){for(int i=0;i<18;i++){V3 q=z.b[int(armed::any(0,bodies[z.body].nb-.01f))].p;armed::Bit&b=armed::bit(0,q,{armed::any(-1,3),armed::any(.2f,2.4f),armed::any(-1,3)},armed::any(1,3),armed::any(.04f,.14f));b.grow=.5f;b.drag=1.5f;b.r=b.g=b.b=.16f;b.a=.6f;}z.here=false;brood::alive--;}}
 if(wave>4300){wave=-1;dens.clear();}}
static int prompt(){ // what is within reach and looked at
 if(!on||!thing[CampT].here||armed::grabbing()||cine)return -1;V3 e{player.x,eyeHeight,player.z},d{(float)(sin(player.yaw)*cos(player.pitch)),(float)sin(player.pitch),-(float)(cos(player.yaw)*cos(player.pitch))};int best=-1;float b=.90f;for(int w=0;w<armed::gunsN;w++)if(armed::there(w)&&!armed::have[w]){V3 t=pegPose(w).p-e;float l=size(t);if(l>1.75f)continue;float c=armed::dot(unit(t),d);if(c>b){b=c;best=w;}}return best;}
static V3 wants;static void lean(float dt){if(armed::grabT<0||armed::grabT>.62f)return;V3 d=wants-V3{player.x,eyeHeight,player.z};float l=len(d.x,d.z),k=1-exp(-dt*7);if(l>.60f){player.x+=d.x/l*(l-.60f)*k;player.z+=d.z/l*(l-.60f)*k;}d=wants-V3{player.x,eyeHeight+.10f,player.z};player.yaw+=armed::man::round_(atan2(d.x,-d.z)-player.yaw)*k;player.pitch+=(atan2(d.y,len(d.x,d.z))-player.pitch)*k;} // he steps up to it and looks at what he takes
static bool use(){int w=prompt();if(w<0)return false;wants=pegPose(w).p;hiddenOnWall[w]=false;armed::grab(w,pegPose(w));return true;}
static void tick(float dt){
 if(!on)return;dt=mn(dt,.05f);clock_+=cine?0:dt;radio(dt);{horde::hurt=mx(0,horde::hurt-dt*(horde::health<35?.18f:.55f));horde::sting=mx(0,horde::sting-dt*4);horde::sinceHurt+=dt;if(phase!=Dead&&horde::sinceHurt>4.5f)horde::health=mn(100,horde::health+dt*13);}
 horde::hurtNow[0]=mx(horde::hurt,sm(55,8,horde::health)*.8f);horde::hurtNow[1]=horde::sting;horde::hurtNow[2]=black;
 boltT-=dt;if(boltT<0){boltT=armed::any(.03f,.13f);boltSeed=armed::dice.v*1664525u+7;flicker=armed::any(.45f,1.f)*(armed::any(0,1)<.12f?1.7f:1);armed::dice.next();}float under_=len(player.x-above.x,player.z-above.z);
 static float thunder=6;thunder-=dt;if(thunder<0&&rubyLeft>0&&!cine){thunder=armed::any(7,19);float c=cos(player.yaw),s=sin(player.yaw),x=above.x-player.x,y=above.z-player.z,l=mx(1,len(x,y)),q=clamp(l*.03f,3,26);foley::send(foley::Thunder,.62f,armed::any(.75f,1.1f),(c*x+s*y)/l*q,(s*x-c*y)/l*q);}
 armed::sparks=sparks;{float e=size(V3{player.x,eyeHeight,player.z}-ruby),c=len(player.x-camp.x,player.z-camp.z);if(e<60&&rubyLeft>0){armed::glowPlace=ruby+V3{0,rubyTall*.55f,0};armed::glowW=(4.2f+2.6f*flicker)*rubyLeft;thing[RubyT].glow=(.10f+.30f*flicker)*rubyLeft;}else if(c<14){armed::glowPlace=atCamp({-1.10f,.66f,.20f});armed::glowW=100+1.5f*(1+.05f*(float)sin(elapsed*13)*(float)sin(elapsed*7.3f));}else armed::glowW=0;}
 if(!cine)player.hour=mn(19.2f,player.hour+dt*.0017f);if(phase==Quiet_)player.hour=6.4f+clock_*.004f;
 if(cine)film(dt);sweep(dt);if(cine){for(auto&z:beast)if(z.here)z.mind.wake=0;return;}
 lean(dt);horde::survey();horde::draftChart(dt);people_(dt);
 // What he gives away by moving.
 if(foot!=stepped&&phase!=Dead){stepped=foot;float v=len(vx,vz);if(v>5.f)noise(me(),24,.34f);else if(v>2.05f)noise(me(),8,.20f);else if(v>.3f)noise(me(),2.6f,.12f);}{static bool air=false;if(airborne)air=true;else if(air){air=false;noise(me(),15,.40f);}static armed::Act last=armed::Rest;if(armed::act!=last&&armed::act==armed::Reloading)noise(me(),10,.30f);last=armed::act;}
 {static float told=9;if(brood::lastHit<told)foley::send(brood::lastKill?foley::Pick:foley::Tick,brood::lastKill?.30f:.22f,brood::lastKill?.72f:1.5f);told=brood::lastHit;}
 switch(phase){
 case Boat:black=1;if(!talking()||clock_>70||hurry>0){hurry=0;hush();phase=Camp;clock_=0;say(Camp1);}break;
 case Camp:black=mx(0,black-dt*.45f);if(holds()){say(Camp2);say(Camp3);}if(len(player.x-camp.x,player.z-camp.z)>16){if(holds()){phase=Crossing;clock_=0;say(Go1);say(Go2);}else say(NoGun);}else if(len(player.x-camp.x,player.z-camp.z)<9)said[NoGun]=talking()&&said[NoGun];break;
 case Crossing:case Heart:{float c=cos(player.yaw),s=sin(player.yaw);for(auto&z:beast)if(z.here&&!z.dead&&!z.piece&&z.away<42){V3 d=z.p-me();float f=(s*d.x-c*d.z)/mx(.1f,len(d.x,d.z));int k=bodies[z.body].kind;if(f>.90f&&z.mind.mood==Beast::Rest&&k!=brood::Skitter&&!said[Seen]){say(Seen);say(Blind);}if(f>.85f&&k==brood::Caller&&z.away<38)say(Caller1);if(f>.9f&&k==brood::Walker&&said[Blind]&&!talking())say(Tall);if(z.crawl>0)say(Crawl1);}
   if(brood::killed-killedAt>24&&!talking())say(Blood1);if(under_<420)say(Near1);bool below=inRock(player.x,player.z)&&hollows::stand(player.x,player.z,feet).under;auto&d=hollows::site[1];if(len(player.x-d.x,player.z-d.z)<45){say(Mouth1);say(Mouth2);}float e=size(me()-ruby);if(phase==Crossing&&below&&e<34){phase=Heart;clock_=0;say(Heart1);}if(phase==Heart&&seamsLeft<3&&!lured){lured=true;say(Lure1);}if(phase==Heart&&seamsLeft==1)say(Lure2);break;}
 case Breaking:break;
 case Quiet_:black=mx(0,black-dt*.4f);if(clock_>75&&!talking()&&!menu){menu=1;showMap=0;turnTo(PageFallen);clock_=-1e6f;}break;
 case Dead:black=mn(1,black+dt*.45f);if(clock_>2.2f)say(Dead1);if(clock_>6.5f&&!menu){menu=1;showMap=0;turnTo(PageFallen);}break;
 default:break;}}
}
