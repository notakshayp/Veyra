#pragma once
// One soldier, one island, one stone. From the boat to the moment the light goes
// out. Included by game.h, which hands over the walk and gets it back unchanged.
#include "script.h"
#include "ware.h"
namespace raid{static bool raidLives();}
#include "mind.h"
#include "props.h"
namespace raid{
enum Phase{Off,Boat,Camp,Crossing,Heart,Breaking,Quiet_,Dead};static Phase phase=Off;static bool on=false,quick=false;static ::State before;static float clock_=0,black=0,rubyLeft=1,wave=-1,flicker=0,hurry=0,stepped=0,trailed=0;static int seamsLeft=3,pointed=-1;static V3 camp,ruby,above;static float campYaw=0,shake_=0;static bool cine=false,lured=false;static U boltSeed=1;static float boltT=0;static float seamHp[3];
static bool hiddenOnWall[armed::gunsN];static bool holds(){for(int w=0;w<armed::gunsN;w++)if(armed::armed_have(w))return true;return false;}static int killedAt=0;
struct Breakwater{
 V3 origin;
 float age=1,cool=0;
 int casts=0,struck=0;
};
static Breakwater tide;

}
#include "stops.h"
namespace raid {
static Q facing(float yaw){return armed::spin({0,1,0},-yaw);} // the shelter's -z looks along yaw
static V3 atCamp(V3 a){return camp+facing(campYaw).turn(a);}
static armed::Pose pegPose(int w){ // on its left side, on the slope as it is
 V3 p=atCamp(lying[w]);float e=.22f,gy=[&]{return ground(p.x,p.z);}();V3 n=unit(V3{ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)}),f=facing(campYaw).turn({(float)cos(askew[w]),0,(float)sin(askew[w])});f=unit(f-n*armed::dot(f,n));V3 x=n,y=armed::cross(f,x);p.y=gy;Q q=armed::man::fromAxes(x,y,f);return{p+n*.030f-f*(w==1?.06f:.14f)-y*.03f,q};}
static void hung(int pass){if(!on||len(camp.x-player.x,camp.z-player.z)>90)return;for(int w=0;w<armed::gunsN;w++)if(armed::there(w)&&!armed::have[w]&&!hiddenOnWall[w])armed::man::hang(w,pegPose(w),pass);}
// ---- The place to land ----------------------------------------------------------------
static bool beach(RNG&r,V3 heart){
 auto in=[&](float a,float b){return a+(b-a)*r.next();};auto walked=[&](float x,float z){return !reached_||reached_[int((x+L0)/8)+int((z+L0)/8)*1024];};float best=-1e9f;V3 at{places[1].x,0,places[1].z};bool any_=false;
 for(int t=0;t<900;t++){float a=in(0,TAU),c=cos(a),s=sin(a),q=4000;for(;q>500;q-=10)if(relief(q*c,q*s)>1.4f)break;q-=6;float x=q*c,z=q*s;if(q<600||!walked(x,z))continue;float h=relief(x,z);if(h<1.15f||h>2.1f||slopeAt(x,z)>.14f)continue;
  bool flat=relief(x-c*2.2f,z-s*2.2f)<2.45f&&relief(x-c*3.f,z-s*3.f)<2.6f;for(int k=0;k<10&&flat;k++){float b=k*TAU/10;for(float d:{4.f,9.f}){float g=relief(x+d*(float)cos(b),z+d*(float)sin(b));flat=flat&&g>.35f&&g<4.6f;}}if(!flat)continue;for(float d=15;d<70;d+=11){float g=relief(x-c*d,z-s*d);if(slopeAt(x-c*d,z-s*d)>.6f||g>30)flat=false;}if(!flat)continue;if(nearTrunk(x,z,5))continue;{float ex=heart.x-x,ez=heart.z-z,l=len(ex,ez),high_=0;for(float d=60;d<l;d+=50)high_=mx(high_,(relief(x+ex/l*d,z+ez/l*d)-h)/d);if(high_>.42f)continue;} // the red light must be in sight from here
  
  float far=len(x-heart.x,z-heart.z),v=in(0,1)-(far<1500?2:0)-(far>3300?1:0);if(v>best){best=v;at={x,0,z};any_=true;}}
 at.y=ground(at.x,at.z);camp=at;float sea=atan2(at.x,-at.z);campYaw=sea+PI+in(-.25f,.25f);return any_;} // its back to the land, its mouth to the water
static void heartOf(){ // the great hall of the dry cave
 const auto&h=hollows::halls[1][0];auto&s=hollows::site[1];float x=s.x+h.u,z=s.z-h.t;auto st=hollows::stand(x,z,s.base+h.y+2);ruby={x,st.floor,z};float top=relief(x,z);above={x,top+26,z};for(int i=0;i<8;i++){float a=TAU*i/8;above.y=mx(above.y,relief(x+30*(float)cos(a),z+30*(float)sin(a))+18);}}
// ---- Beginning and end ----------------------------------------------------------------
static void harm(float much,V3 from){using namespace horde;if(!on||cine||phase==Dead||photo)return;if(armed::rune(5))much*=.76f;
 route.belief=mx(.08f,route.belief-much*.008f);horde::health-=much;sinceHurt=0;hurt=mn(1,hurt+.45f);sting=1;foley::send(foley::Thud,.5f,.8f);
 if(director.breath<1){foley::send(much>20?foley::Pain:foley::Ache,.63f,1,0,.14f,foley::Dead,3);director.breath=2.4f;}float a=atan2(from.x-player.x,player.z-from.z)-player.yaw;armed::kickTurn.hit({armed::any(-1,1)*1.2f,(float)sin(a)*-1.6f,(float)sin(a)*1.4f});player.pitch=clamp(player.pitch+armed::any(-.03f,.02f),-1.45f,1.45f);if(horde::health<38)say(Hurt1);
 if(horde::health<=0){horde::health=0;raid::phase=Dead;clock_=0;armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);walkMode=0;hush();said[Dead1]=false;}}
static bool raidLives(){return on&&phase!=Dead&&!cine&&!photo;}
static float shot(V3 o,V3 d,float reach,bool rifle);
static void struckBy(float much,V3 from){harm(much*1.45f,from);}static void bleeds(V3,V3,float){}
static void seize(const Zed& z){
 if(director.immunity>0||!raidLives())return;
 if(z.mind.heavy){
  V3 shove=unit(me()-z.p);vx+=shove.x*3.6f;vz+=shove.z*3.6f;
 }else if(z.tint%6==0&&z.crawl<=0){
  director.grab=1.4f;director.immunity=7;announce("Grabbed     E to break free");
 }
}
static void hook(){horde::holdPlayer=seize;armed::struck=shot;armed::strike_=horde::swat;armed::stains=horde::soaked;horde::speak=horde::voice;horde::bite=struckBy;horde::bleed=nullptr;armed::layered_=true;}
static bool oldLamp=false;
static void ambience(float dt,float distance){
 auto&D=director;
 float near=1-sm(45,230,distance);
 unease::danger=mix(unease::danger,clamp(mx(D.fear,hunting/30.f)),mn(1,dt*2));
 float rain=sm(D.storm,D.storm+18,D.time)*(1-sm(D.storm+52,D.storm+87,D.time));
 player.rain=rain*.76f;player.wind=.33f+.31f*D.fear+.27f*rain;
 player.cloud=.49f+.39f*rain+.10f*D.fear;
 player.mist=.065f+.23f*D.fear+.16f*rain+.08f*near;
 float dusk=sm(0,1,mx(D.time/380.f,1-distance/mx(1,len(camp.x-ruby.x,camp.z-ruby.z))));
 player.hour=mx(player.hour,mn(player.hour+dt*.024f,17.35f+1.85f*dusk));
 if((D.lamp-=dt)<=0&&lampOn){D.lamp=.72f;noise(me(),34,.46f);}
 if((D.groan-=dt)<=0&&near>.05f){
  D.groan=10-6*near-.95f*(3-seamsLeft);
  voice(foley::Island,me()+unit(ruby-me())*7,(.43f+.12f*(3-seamsLeft))*near,.72f+.06f*seamsLeft);
 }
}
static void begin(){
 if(on||photo||islandAsked||!horde::ready)return;ware::load();tide=Breakwater();armed::charge=0;oldLamp=lampOn;before=player;savedWalk=&before;on=true;foley::mission=true;director=Director();called=hunting=0;horde::killed=horde::heads=0;raidAsked=false;horde::clear();horde::pools.clear();horde::on=true;horde::phase=horde::Off;horde::fade=0;hush();memset(said,0,sizeof said);for(int w=0;w<armed::gunsN;w++)armed::have[w]=hiddenOnWall[w]=false;if(armed::on)armed::bring(false);armed::next_=0;armed::curtain=false;
 RNG r{hash1(seed*13u+U(elapsed*1000)*7u+1)};r.next();director.random.v=r.v;director.start(Calm,director.draw(30,54));director.storm=director.draw(90,135);heartOf();beach(r,ruby);build(seed^U(r.next()*1e9f));settle_(camp,ruby,r,1);outposts(r);thing[RubyT]={true,ruby,Q(),.55f,thing[RubyT].first,thing[RubyT].n,{}};
 seamsLeft=3;for(auto&h:seamHp)h=1500;rubyLeft=1;wave=-1;cine=lured=false;killedAt=horde::killed;horde::health=100;horde::hurt=horde::sting=0;horde::sinceHurt=9;horde::humpX=1e9f;horde::chartAge=9;horde::todo_=0;armed::dice.v=hash1(U(elapsed*1000)+77u);hook();
 V3 p=atCamp({.0f,0,1.2f});player.x=p.x;player.z=p.z;player.yaw=campYaw;player.pitch=.02f;player.fixed=1;player.hour=17.35f;player.preset=0;player.cloud=.62f;player.mist=.07f;player.wind=.45f;player.rain=0;lampOn=false;walkMode=0;memset(keys,0,sizeof keys);resetMotion();
 phase=Boat;clock_=0;black=1;stepped=foot;if(quick){phase=Camp;black=0;}else for(int i=Boat1;i<=Boat5;i++)say(i);}
static void leave(){
 if(!on)return;tide=Breakwater();armed::charge=0;easeTop=1;ease=mx(ease,.68f);on=false;armed::pickup=armed::exertion=0;armed::reloadRate=1;armed::inscribed=0;clearPosts();route=CrossingState();lampOn=oldLamp;unease::danger=0;armed::stained=armed::belief=armed::runePower=0;foley::mission=false;horde::holdPlayer=nullptr;director=Director();phase=Off;cine=false;horde::clear();horde::on=false;horde::fade=0;horde::pools.clear();horde::speak=nullptr;horde::bite=nullptr;dens.clear();hush();for(auto&t:thing)t.here=false;armed::glowW=0;armed::layered_=false;armed::struck=nullptr;armed::strike_=nullptr;armed::stains=nullptr;armed::sparks=nullptr;armed::bits.clear();armed::marks.clear();horde::hurtNow[0]=horde::hurtNow[1]=horde::hurtNow[2]=0;horde::hurt=horde::sting=0;if(armed::on)armed::bring(false);armed::gunHidden_=armed::curtain=false;armed::grabT=-1;armed::checks=0;for(bool&h:armed::have)h=true;
 before.volume=player.volume;before.sensitivity=player.sensitivity;before.grade=player.grade;before.quality=player.quality;startBelow=before.fixed&2;before.fixed&=1;player=before;savedWalk=&player;resetMotion();}
static void again(){if(!on)return;leave();quick=true;begin();quick=false;}
// ---- The stone -------------------------------------------------------------------------
static void ray(std::vector<float>&fx,V3 foot,V3 top,float core,float power){V3 d=top-foot;float l=size(d);d=d*(1/l);for(int k=0;k<4;k++){static const float wide[]={1.f,2.6f,7.f,20.f},hot[]={2.6f,.95f,.26f,.075f};float h=hot[k]*power;for(float v:{top.x,top.y,top.z,core*wide[k],d.x,d.y,d.z,6.f,(k?1.f:1.25f)*h,(k?.012f:.20f)*h,(k?.030f:.24f)*h,k<2?.92f:1.f,0.f,l,0.f,k==0?.25f:k==1?.45f:1.f})fx.push_back(v);}}
// Each arc is two strips in world space. Depth and perspective come from
// the same pass as tracers. The ring travels from the caster, not the eye.
static void arcLight(std::vector<float>&fx,V3 a,V3 b,float strength,float thickness){
 V3 d=b-a;float l=size(d);if(l<.0001f)return;d=d*(1.f/l);
 for(int j=0;j<2;j++){
  float v=strength*(j?.20f:1.f);
  for(float x:{b.x,b.y,b.z,thickness*(j?4.f:1.f),d.x,d.y,d.z,1.f,.32f*v,2.4f*v,4.6f*v,.92f,0.f,l,0.f,1.f})fx.push_back(x);
 }
}
static void ripples(std::vector<float>&fx){
 if(tide.age>=.56f)return;
 float t=tide.age/.56f,r=1.2f+8.4f*(1-(1-t)*(1-t));
 float f=sm(0,.08f,t)*(1-sm(.24f,1,t));
 auto edge=[&](float a){return tide.origin+V3{cosf(a)*r,.20f+.12f*sinf(7*a+t*12),sinf(a)*r};};
 V3 p=edge(0);
 for(int i=1;i<=48;i++){V3 q=edge(i*TAU/48);arcLight(fx,p,q,f*(.66f+.3f*sinf(i*3.3f)),.027f);p=q;}
}
static bool releaseWave(){
 if(!raidLives()||!holds()||!armed::on||tide.cool>0||armed::charge<armed::fullCharge||
    (phase!=Crossing&&phase!=Heart&&phase!=Camp))return false;
 tide.origin=me()+V3{0,.50f,0};tide.age=0;tide.cool=9;tide.casts++;
 armed::charge=0;armed::waveBlocked=true;armed::waveGlow=1;armed::kickAt.hit({0,.21f,.82f});armed::kickTurn.hit({1.5f,0,.55f});
 director.grab=0;director.immunity=mx(director.immunity,1.2f);
 noise(tide.origin,88,2.3f);
 foley::send(foley::Boom,.82f,1.18f,0,.2f,foley::Guns,4);
 foley::send(foley::RubyHit,.55f,.79f,0,.2f,foley::Guns,3,.056f);
 for(auto&z:zed)if(lives(z)){
  V3 chest=z.p+V3{0,.86f,0},v=chest-tide.origin;float r=size(v);
  if(r>9||r<.01f||absf(v.y)>3.6f)continue;
  if(armed::trace(tide.origin,unit(v),r).far<r-.15f)continue;
  float force=(1-sm(1.6f,10,r))*(z.mind.heavy?.61f:1.f);
  v.y=0;v=unit(v);
  z.s=horde::Chase;z.t=-.35f;z.v=v*(4.f+12*force);
  z.stun=mx(z.stun,.64f+force*.87f);z.flinch.hit({-11*force,3,-2});
  z.mind.knee=.30f*force;tide.struck++;
  z.hp-=62.f*force;
  if(z.hp<=0)horde::drop(int(&z-zed),chest,v,4.2f);
 }
 // The wave can finish a wounded enemy but cannot recharge itself.
 for(int i=0;i<70;i++){
  float a=TAU*i/70.f,y=.34f+3.2f*absf(sinf(i*51.3f));
  V3 d{cosf(a),0,sinf(a)};
  auto&q=armed::bit(1,tide.origin+d*1.28f,d*(10+2*y)+V3{0,y,0},.27f+y*.09f,.009f);
  q.glow=1;q.r=.29f;q.g=2.6f;q.b=5.6f;q.length=.23f;q.fall=8;q.drag=1.4f;
 }
 return true;
}
static void sparks(std::vector<float>&fx){
 ripples(fx); // one still line, from the hill to the sky; and in the hall from the stone to the roof
 if(!on||rubyLeft<=0)return;float d=len(player.x-above.x,player.z-above.z),beat=.94f+.06f*(float)sin(elapsed*1.7f),p=rubyLeft*beat;bool under_=inRock(player.x,player.z)&&hollows::stand(player.x,player.z,feet).under;if(!under_)ray(fx,above,above+V3{0,6000,0},.55f+d*.00105f,p*(.75f+.5f*(1-(float)sm(-.2f,.5f,(float)sin((player.hour-6)*PI/12)))+.4f));
 float e=size(V3{player.x,eyeHeight,player.z}-ruby);if(e<70){auto st=hollows::stand(ruby.x,ruby.z,ruby.y+2);V3 top=ruby+V3{0,rubyTall*.93f,0};ray(fx,top,{ruby.x,mn(st.roof,ruby.y+17)+.4f,ruby.z},.050f,p*1.1f);}}
static void chips(V3 p,V3 d,int n){for(int i=0;i<n*4;i++){armed::Bit&b=armed::bit(2,p,d*-armed::any(.5f,4)+V3{armed::any(-3,3),armed::any(.5f,4),armed::any(-3,3)},armed::any(.6f,1.6f),armed::any(.008f,.030f));b.fall=9.8f;b.spin=armed::any(-9,9);b.r=1.5f;b.g=.03f;b.b=.09f;b.a=1;b.glow=1;}}
static void hitSeam(int i,V3 p,V3 d,float much){
 if(route.limit>0){chips(p,d,1);return;}
 seamHp[i]-=much;chips(p,d,4);foley::send(foley::RubyHit,.55f,armed::any(.85f,1.2f)*(1+.25f*(3-seamsLeft)));if(seamHp[i]>0)return;seamsLeft--;chips(p,d,26);foley::send(foley::Boom,.55f,1.5f);horde::sting=.6f;noise(ruby,400,2.2f);director.pack=0;director.stand=seamsLeft==1?60:seamsLeft==2?15:0;
 if(seamsLeft==1){route.limit=60;announce("Hold the hall for one minute");}
 if(seamsLeft==2)announce("Two seams remain");
 if(seamsLeft<=0){phase=Breaking;unease::danger=0;cine=true;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);foley::send(foley::RubyHit,1,.45f);}}
static float shot(V3 o,V3 d,float reach,bool rifle){
 if(director.salvo!=armed::shots){
  director.salvo=armed::shots;director.fired++;reportAt(o,armed::now,route.has(1)?.46f:1);say(Shot1);
 }
 float prev=horde::lastHit;horde::lastHit=1e5f;
 float normal=armed::harmNow;armed::harmNow*=mix(.73f,1.27f,route.belief);
 float stop=horde::shot(o,d,reach,rifle),far=mn(stop,reach);armed::harmNow=normal;
 if(horde::lastHit>1e4f)horde::lastHit=prev;
 else if(director.hit!=armed::shots){director.hit=armed::shots;director.landed++;}
 if(seamsLeft>0&&thing[RubyT].here&&size(o-ruby)<70){float f;for(int i=0;i<3;i++)if(seamHp[i]>0&&horde::ball(o,d,ruby+seams[i],ruby+seams[i]*.4f+V3{0,seams[i].y*.6f,0},.62f,f)&&f<far){hitSeam(i,o+d*f,d,rifle?54:44);return f;}if(horde::ball(o,d,ruby,ruby+V3{0,rubyTall*.9f,0},rubyTall*.15f,f)&&f<far){chips(o+d*f,d,3);return f;}}
 return stop;}
// ---- A frame -----------------------------------------------------------------------------
static void film(float dt){ // the camera lets go of him, rises through the hill and looks at the whole island
 clock_+=dt;static V3 from;static float y0,p0;static bool blown;if(clock_<=dt*1.5f){from={player.x,eyeHeight,player.z};y0=player.yaw;p0=player.pitch;blown=false;armed::on=false;}
 float t=clock_;auto&p=player;V3 out=unit(V3{ruby.x-camp.x,0,ruby.z-camp.z}*-1.f);if(t<2.6f){V3 to=ruby+V3{0,rubyTall*.5f,0};float k=sm(0,2.4f,t);p.yaw=y0+armed::man::round_(atan2(to.x-from.x,from.z-to.z)-y0)*k;p.pitch=mix(p0,atan2(to.y-from.y,len(to.x-from.x,to.z-from.z)),k);eyeHeight=from.y;shake_=.012f*t;rubyLeft=mx(.25f,1-.2f*t);p.yaw+=shake_*(float)sin(t*61);p.pitch+=shake_*(float)sin(t*47);if(t>2.3f)black=mn(1,black+dt*4);return;}
 float u=clamp((t-2.6f)/13.f),k=u*u*(3-2*u);if(t<3.6f)black=mx(0,1-(t-2.7f)*1.6f);V3 c=above+out*mix(70,760,k)+V3{0,mix(30,430,k),0};float g=ground(c.x,c.z);c.y=mx(c.y,g+12);p.x=c.x;p.z=c.z;eyeHeight=c.y;feet=c.y-1.7f;V3 look_=armed::lerp(above+V3{0,150,0},above+V3{0,-60,0},sm(.15f,.8f,u))-c;p.yaw=atan2(look_.x,-look_.z);p.pitch=atan2(look_.y,len(look_.x,look_.z));vx=vz=0;
 if(t<6.2f){rubyLeft=.36f*(1-sm(2.6f,6.2f,t));}
 else if(!blown){blown=true;dens.clear();rubyLeft=0;wave=0;foley::send(foley::Boom,1.f,1);horde::sting=.0f;hush();}
 if(t>15.8f)black=mn(1,black+dt*.8f);if(t>17.6f){cine=false;armed::on=holds();armed::man::placed=false;V3 q=ruby+V3{3.5f,0,6.f};p.x=q.x;p.z=q.z;for(int i=0;i<40&&hollows::stand(p.x,p.z,ruby.y+1).wall;i++){p.x=ruby.x+(6+i*.15f)*(float)cos(i*.7f);p.z=ruby.z+(6+i*.15f)*(float)sin(i*.7f);}startBelow=true;p.yaw=atan2(ruby.x-p.x,p.z-ruby.z);p.pitch=0;resetMotion();phase=Quiet_;clock_=0;rubyLeft=0;thing[RubyT].glow=0;p.cloud=.15f;p.hour=6.4f;for(int i=After1;i<=After4;i++)say(i);}}
static void sweep(float dt){ // the ring that crosses the island, and what it leaves of them
 if(wave<0)return;float was=wave;wave+=dt*230;for(int i=0;i<int(300*dt*60/60+1)&&wave<4200;i++){for(int q=0;q<9;q++){float a=armed::any(0,TAU),x=above.x+wave*(float)cos(a),z=above.z+wave*(float)sin(a);if(absf(x)>4000||absf(z)>4000)continue;float g=mx(ground(x,z),waterAt(x,z)),d=len(x-player.x,z-player.z);if(d>2600)continue;armed::Bit&b=armed::bit(0,{x,g+4,z},{(float)cos(a)*60,armed::any(6,20),(float)sin(a)*60},armed::any(.7f,1.5f),armed::any(12,30)*(1+wave*.0006f));b.grow=16;b.drag=1.6f;b.r=.70f;b.g=.27f;b.b=.25f;b.a=.40f;b.glow=.0f;}}
 for(auto&z:zed)if(z.s!=horde::Gone){float d=len(z.p.x-above.x,z.p.z-above.z);if(d<wave&&d>=was-40){for(int i=0;i<18;i++){V3 q=z.b[int(armed::any(0,horde::bonesN-.01f))].p;armed::Bit&b=armed::bit(0,q,{armed::any(-1,3),armed::any(.2f,2.4f),armed::any(-1,3)},armed::any(1,3),armed::any(.04f,.14f));b.grow=.5f;b.drag=1.5f;b.r=b.g=b.b=.16f;b.a=.6f;}z.s=horde::Gone;}}
 if(wave>4300){wave=-1;dens.clear();}}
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
static void tick(float dt){
 if(!on)return;dt=mn(dt,.05f);tide.age+=dt;tide.cool=mx(0,tide.cool-dt);
 if(armed::waveBlocked&&tide.cool<=0&&armed::charge>=armed::fullCharge&&raidLives())
  foley::send(foley::RubyHit,.33f,1.44f,0,.4f,foley::Guns,3);
 armed::waveBlocked=tide.cool>0;
 clock_+=cine?0:dt;horde::fade=black;
 flicker=.65f+.13f*sinf(elapsed*1.8f);
 float under_=len(player.x-above.x,player.z-above.z);
 armed::sparks=sparks;{float e=size(V3{player.x,eyeHeight,player.z}-ruby),c=len(player.x-camp.x,player.z-camp.z);if(e<60&&rubyLeft>0){armed::glowPlace=ruby+V3{0,rubyTall*.55f,0};armed::glowW=(2.1f+.70f*seamsLeft+2.6f*flicker)*rubyLeft;thing[RubyT].glow=(.10f+.30f*flicker)*rubyLeft;}else armed::glowW=0;(void)c;}
 // Bind the actual damage volumes to the crystal. The last fracture goes
 // dark while sealed, then relights in sync with its impact sound.
 for(int i=0;i<3;i++){
  float pulse=.86f+.14f*sinf(elapsed*3+i);
  float hot=route.limit>0?.055f+.085f*pulse:(1.f+.65f*(1-seamHp[i]/1500))*pulse;
  fissures[i*4]=seams[i].x;fissures[i*4+1]=seams[i].y;fissures[i*4+2]=seams[i].z;
  fissures[i*4+3]=seamHp[i]>0?hot*rubyLeft:0;
 }
 if(!cine&&phase!=Boat)player.hour=mn(19.2f,player.hour+dt*.0017f);if(phase==Quiet_)player.hour=6.4f+clock_*.004f;
 if(phase==Boat||phase==Quiet_||phase==Dead){foley::radioLoss=0;radio(dt);}
 if(cine)film(dt);sweep(dt);if(cine){for(auto&z:zed)z.mind.wake=0;return;}
 easeTop=player.quality==2?.88f:player.quality==1?.87f:.95f;
 if(phase==Camp||phase==Crossing||phase==Heart){
  auto&D=director;auto&mouth=hollows::site[1];
  D.mouth=len(player.x-mouth.x,player.z-mouth.z)<85;
  D.hall=underground();D.armed=holds();
  if(D.armed){
   D.observe(dt,opticalDT*1000,player.quality);
   D.tick(dt,horde::health,horde::killed,under_,horde::sinceHurt<5||horde::lastHit<4,
    D.mouth||slopeAt(player.x,player.z)>.48f,forest(player.x,player.z)>.46f);
   armed::exertion=mix(armed::exertion,mx(sm(60,10,horde::health),sm(3,7,len(vx,vz))),mn(1,dt*1.45f));
   if((D.breath-=dt)<0){
    D.breath=D.draw(2.5f,4.4f);
    if(armed::exertion>.27f||D.fear>.55f){
     int cue=armed::exertion>.78f?foley::BreatheFast:armed::exertion>.36f?foley::BreatheHard:foley::BreatheFear;
     foley::send(cue,.17f+.23f*armed::exertion,1,.09f,.2f,foley::Dead,2);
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
    if(D.hall&&size(me()-ruby)<36)route.limit=mx(0,route.limit-dt);
    D.stand=route.limit;D.big=true;D.goal=int(mn(80,D.cap));
    if(route.limit<=0){announce("Break the last seam");foley::send(foley::RubyHit,.75f,1.32f);}
   }else if(D.stand>0)D.stand-=dt;
  }
  bool loud=D.beat==Surge||D.stand>0;
  foley::radioLoss=1-sm(40,410,under_);
  radio(dt,loud);
  D.chatter-=dt;
  if(!loud&&D.armed&&!talking()&&gap<=0){
   int group=-1;
   auto firstVisit=[&](int bit,bool yes){if(!yes||(D.visited&(1u<<bit)))return false;D.visited|=1u<<bit;return true;};
   if(D.lastGun!=armed::now&&armed::now>=0&&armed::now<5){D.lastGun=armed::now;group=D.lastGun+((D.visited&(1u<<(10+D.lastGun)))?5:0);D.visited|=1u<<(10+D.lastGun);}
   else if(D.chatter<=0){
    if(phase==Heart)group=seamsLeft==1?55:52;
    else if(horde::health<38)group=31;
    else if(called>D.heardCalls){group=34;D.heardCalls=called;}
    else if(D.beat==Build&&D.left>5)group=19;
    else if(D.beat==Relief&&D.age<8)group=22;
    else if(horde::heads>D.good+2){group=25;D.good=horde::heads;}
    else if(firstVisit(1,player.rain>.4f))group=37;
    else if(firstVisit(2,player.hour>18.5f))group=49;
    else if(firstVisit(3,forest(player.x,player.z)>.52f))group=10;
    else if(firstVisit(4,feet>230))group=13;
    else if(firstVisit(5,feet<2.7f))group=16;
    else if(D.quiet>24)group=28;
   }
   if(group>=0){react(group,group<10?1:3);D.chatter=22+float((D.arrivals*7)%15);}
  }
  people_(dt);
 }
 // What he gives away by moving.
 if(foot!=stepped&&phase!=Dead){stepped=foot;float v=len(vx,vz);if(v>5.f)noise(me(),24,.34f);else if(v>2.05f)noise(me(),8,.20f);else if(v>.3f)noise(me(),2.6f,.12f);}{static bool air=false;if(airborne)air=true;else if(air){air=false;noise(me(),15,.40f);}static armed::Act last=armed::Rest;if(armed::act!=last&&armed::act==armed::Reloading)noise(me(),10,.30f);last=armed::act;}
 switch(phase){
 case Boat:black=1;if(!talking()||clock_>70||hurry>0){hurry=0;hush();phase=Camp;clock_=0;say(Camp1);}break;
 case Camp:black=mx(0,black-dt*.45f);if(holds()){say(Camp2);say(Camp3);}if(len(player.x-camp.x,player.z-camp.z)>16){if(holds()){phase=Crossing;clock_=0;say(Go1);say(Go2);}else say(NoGun);}else if(len(player.x-camp.x,player.z-camp.z)<9)said[NoGun]=talking()&&said[NoGun];break;
 case Crossing:case Heart:{float c=cos(player.yaw),s=sin(player.yaw);for(auto&z:zed)if(lives(z)&&z.away<42){V3 d=z.p-me();float f=(s*d.x-c*d.z)/mx(.1f,len(d.x,d.z));if(f>.90f&&z.mind.mood==horde::Rest&&!said[Seen]){say(Seen);say(Blind);}if(z.mind.mood==horde::Call&&z.away<38)say(Caller1);if(f>.9f&&said[Blind]&&!talking())say(Tall);if(z.crawl>0)say(Crawl1);}
   if(horde::killed-killedAt>24&&!talking())say(Blood1);if(under_<420)say(Near1);bool below=inRock(player.x,player.z)&&hollows::stand(player.x,player.z,feet).under;auto&d=hollows::site[1];if(len(player.x-d.x,player.z-d.z)<45){say(Mouth1);say(Mouth2);}float e=size(me()-ruby);if(phase==Crossing&&below&&e<34){phase=Heart;clock_=0;say(Heart1);}if(phase==Heart&&seamsLeft<3&&!lured){lured=true;say(Lure1);}if(phase==Heart&&seamsLeft==1)say(Lure2);break;}
 case Breaking:break;
 case Quiet_:black=mx(0,black-dt*.4f);if(clock_>26&&clock_<32&&!talking())say(Reactions+58+int(director.landed*2>=director.fired));if(clock_>75&&!talking()&&!menu){menu=1;showMap=0;turnTo(PageFallen);clock_=-1e6f;}break;
 case Dead:black=mn(1,black+dt*.45f);if(clock_>2.2f)say(Dead1);if(clock_>6.5f&&!menu){menu=1;showMap=0;turnTo(PageFallen);}break;
 default:break;}}
}
