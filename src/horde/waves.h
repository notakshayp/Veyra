#pragma once
// The fight: waves that grow, a body that can be hurt, and a way back to the
// walk as it was before. Included by game.h.
#include "draw.h"
namespace horde{
enum Phase{Off,Coming,Wave_,Lull,Fallen};static Phase phase=Off;static int wave=0,left_=0,sent=0,shotsAt=0;static float clock_=0,health=100,sinceHurt=9,hurt=0,sting=0,gasp=0,fade=0,drip=0;static ::State before;static V3 hurtFrom;
// Probe last tick's posed bodies along the weapon corridor. A pursuer
// behind the shoulder must never move the rifle or give away its position.
static float closeBody(V3 eye,V3 axis){
 if(!on||!armed::on)return 0;
 float weight=0;
 for(auto& z:zed){
  if(z.s<Chase||z.s>Falling||sq(z.p.x-eye.x)+sq(z.p.z-eye.z)>9.f)continue;
  for(int bone:{int(Head),int(Chest),int(LHand),int(RHand)}){
   V3 d=z.b[bone].p-eye;float depth=dot(d,axis);
   if(depth<.07f||depth>1.85f)continue;
   float radius=bone==Chest?.72f:bone==Head?.53f:.41f;
   float lateral=dot(d,d)-depth*depth;
   float cover=1-sm(.18f*radius*radius,radius*radius,lateral);
   weight=mx(weight,cover*(1-sm(.48f,1.85f,depth)));
  }
 }
 return weight;
}
static float zone(){return mn(1,.25f+.09f*wave);}
static int wanted_(){int most_=player.quality==0?120:player.quality==1?210:280;return mn(most_,30+20*wave);}
static void clear(){clothes=Wardrobe();response=Response();lastHit=9;for(auto&z:zed)z=Zed();for(auto&f:fall)f=Fall();alive=0;}
static void voice(int kind,const Zed&z,float gain){ // where it is, seen from the ears
 float x=z.p.x-player.x,y=z.p.z-player.z,c=cos(player.yaw),s=sin(player.yaw),side_=c*x+s*y,front=s*x-c*y,d=len(x,y);static float last=0;
 if(z.mind.on){
  if(d>30)return;
  int which=kind==6?((z.tint&3)==0?foley::PaleHear:foley::PaleHunt):kind==3?foley::Tumble:kind==4?foley::PaleHear:kind==5?foley::PaleHurt:kind==2?foley::PaleDie:kind==1?foley::Attack:z.mind.mood==Hunt?foley::PaleHunt:foley::PaleBreath;
  static float alert=-1,cry=-1;
  if(kind==6){if(elapsed>=alert&&elapsed-alert<.76f)return;alert=elapsed;}
  if(kind==1){if(elapsed>=cry&&elapsed-cry<.27f)return;cry=elapsed;}
  if(kind==0||kind==4){
   if(elapsed>=last&&elapsed-last<(d>10?.83f:.46f))return;
   last=elapsed;
  }
  float rate=clamp((.94f+((z.tint>>12)%8)*.018f)/z.tall,.89f,1.14f);
  foley::send(which,gain*(kind==1?.53f+.18f*sm(5,1,d):kind==6?.48f:kind==3?.32f:.36f),rate,side_,front,foley::Dead,kind==1?4:kind==6?2:1,0,1,int(((z.tint>>3)+(kind==0?unsigned(z.age*.34f):0))%8));
  if(kind==3&&d<10&&z.tint%4==0)foley::send(foley::Choke,.23f,rate,side_,front,foley::Dead,1,.19f,1,int(z.tint%8));
  return;
 }
 if(kind>3)return;
 if(kind==0){if(elapsed-last<.16f+.004f*alive&&elapsed>=last)return;last=elapsed;}if(d>70)return;
 static const float loud[]={.52f,.62f,.55f,.34f};foley::send(kind==3?foley::Tumble:foley::Groan+kind,loud[kind]*gain,(kind==3?1.f:z.who>=1&&z.who<=2?1.12f:.86f)+any(-.07f,.07f),side_,front);}
static void blood(V3 at_,V3 d,float amount){ // a dark mist on the far side, drops that fall
 using namespace armed;for(int i=0,n=int(4+4*amount);i<n;i++){Bit&q=bit(0,at_+d*.06f,d*any(.6f,3.6f)+V3{any(-.8f,.8f),any(-.2f,1.1f),any(-.8f,.8f)},any(.22f,.55f),any(.025f,.06f));q.grow=any(.35f,.8f);q.drag=6;q.fall=2.5f;q.r=.050f;q.g=.005f;q.b=.004f;q.a=any(.35f,.6f);q.spin=any(-1,1);}
 for(int i=0,n=int(6+8*amount);i<n;i++){Bit&q=bit(2,at_,d*any(1,6)+V3{any(-1.6f,1.6f),any(0,2.4f),any(-1.6f,1.6f)},any(.4f,.9f),any(.004f,.012f));q.fall=9.8f;q.drag=.4f;q.r=.045f;q.g=.003f;q.b=.003f;q.a=.95f;}
 V3 g=at_+d*any(.5f,1.6f);if(!inRock(g.x,g.z)&&at_.y-ground(g.x,g.z)<2.6f){float e=.2f;Bit m=Bit();m.kind=3;m.n=armed::unit({ground(g.x-e,g.z)-ground(g.x+e,g.z),2*e,ground(g.x,g.z-e)-ground(g.x,g.z+e)});m.p={g.x,ground(g.x,g.z)+.012f,g.z};m.size=any(.07f,.17f)*(.7f+.4f*amount);m.turn=any(0,6.28f);m.r=.050f;m.g=.004f;m.b=.004f;m.a=.9f;m.life=1e9f;if(marks.size()<140)marks.push_back(m);else marks[markAt++%140]=m;}
 foley::send(foley::Flesh,.40f/(1+.06f*size(at_-eyeAt())),any(.85f,1.15f),0,mn(30,size(at_-eyeAt())));}
static void bitten(float much,V3 from){
 if(phase==Off||phase==Fallen||photo)return;health-=much;sinceHurt=0;hurt=mn(1,hurt+.45f);sting=1;hurtFrom=from;foley::send(foley::Thud,.5f,.8f);float a=atan2(from.x-player.x,player.z-from.z)-player.yaw;armed::kickTurn.hit({any(-1,1)*1.2f,(float)sin(a)*-1.6f,(float)sin(a)*1.4f});player.pitch=clamp(player.pitch+any(-.03f,.02f),-1.45f,1.45f);
 if(health<=0){health=0;phase=Fallen;clock_=0;armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);walkMode=0;}}
static void hooks(){speak=voice;bite=bitten;bleed=blood;armed::strike_=swat;armed::struck=shot;}
static void newWave(){wave++;phase=Wave_;sent=0;left_=int(mn(640,22+17.f*wave+1.6f*wave*wave));clock_=0;char a[48];sprintf(a,"Wave %d",wave);announce(a);ttl=2.6f;}
static void begin(){
 if(!ready||on||photo||islandAsked)return;before=player;savedWalk=&before;clear();on=true;phase=Coming;wave=0;killed=heads=shotsAt=sent=left_=0;drip=0;health=100;hurt=sting=0;sinceHurt=9;fade=0;clock_=0;hooks();armed::man::placed=false;if(!armed::on)armed::bring(true);armed::rounds[0]=armed::guns[0].mag;armed::rounds[1]=armed::guns[1].mag;humpX=1e9f;chartAge=9;todo_=0;dice.v=hash1(U(elapsed*1000)+77u);announce("They have heard you");ttl=3.2f;}
static void leave(){ // back to the walk, exactly where it was left
 if(!on)return;clear();on=false;phase=Off;hurtNow[0]=hurtNow[1]=hurtNow[2]=0;armed::struck=nullptr;armed::strike_=nullptr;hurt=sting=fade=0;armed::bits.clear();armed::marks.clear();if(armed::on)armed::bring(false);before.volume=player.volume;before.sensitivity=player.sensitivity;before.grade=player.grade;before.quality=player.quality;startBelow=before.fixed&2;before.fixed&=1;player=before;savedWalk=&player;resetMotion();}
static void tick(float dt,bool replica=false){
 if(!on)return;dt=mn(dt,.05f);clock_+=dt;static float slow=1;slow+=((phase==Fallen?.22f:1.f)-slow)*(1-exp(-dt*5));float d=dt*slow;
 for(auto&z:zed)if(z.s>=Chase&&z.s<=Falling&&!z.fresh)for(int b=0;b<bonesN;b++)z.was[b]=z.b[b].p;
 if(!replica)crowd(d);elbows(d);for(auto&z:zed)if(z.s>=Chase&&z.s<=Swipe){z.flinch.go({0,0,0},15,.55f,d);float was=z.phase;pose(z,d,replica);z.kick.age+=d;if(z.away<16&&z.going>.8f&&((was<.5f)!=(z.phase<.5f))&&dice.next()<.55f){int k=foley::under.load();if(z.mind.on){
   float x=z.p.x,y=z.p.z;
   k=waterAt(x,y)>z.p.y+.02f?foley::Splash:inRock(x,y)?foley::Cave:z.p.y<3?foley::Sand:slopeAt(x,y)>.45f?foley::Stone:foley::Moss;
   float s=cos(player.yaw)*(x-player.x)+sin(player.yaw)*(y-player.z),f=sin(player.yaw)*(x-player.x)-cos(player.yaw)*(y-player.z);
   int shoe=k==foley::Splash?foley::BootWater:k==foley::Sand?foley::BootSand:k==foley::Moss?foley::BootGrass:foley::BootRock;
   if(!(z.tint&1)&&k!=foley::Splash)++shoe;
   if(foley::castReady.load())k=shoe;
   foley::send(k,z.tint&1?.19f:.12f,z.tint&1?.94f:1.14f,s,f,foley::Dead,1);
   if(z.going>4&&z.away<8)foley::send(foley::Cloth,.21f,1,s,f,foley::Dead,0);
  }else if(k>=0)foley::send(k,.17f,any(.8f,1.1f),cos(player.yaw)*(z.p.x-player.x)+sin(player.yaw)*(z.p.z-player.z),sin(player.yaw)*(z.p.x-player.x)-cos(player.yaw)*(z.p.z-player.z));}}
 bodies(d);bled(d);feel(dt);response.finish(dt);lastHit+=dt;sinceHurt+=dt;hurt=mx(0,hurt-dt*(health<35?.18f:.55f));sting=mx(0,sting-dt*4);if(!gifts::running&&!replica&&phase!=Fallen&&sinceHurt>3.2f)health=mn(100,health+dt*18);
 hurtNow[0]=mx(hurt,sm(55,8,health)*.8f);hurtNow[1]=sting;hurtNow[2]=fade;
 switch(phase){
 case Coming:if(clock_>2.4f)newWave();break;
 case Wave_:{int room=wanted_()-alive;drip-=dt;if(sent<left_&&room>0&&drip<0){int n=int(mn(left_-sent,mn(room,5+any(0,5.f+wave*1.2f))));float fast=mn(1,.38f+.09f*wave);auto t0=std::chrono::steady_clock::now();if(arrivals(n,mix(1.6f,2.9f,fast),mix(3.0f,4.9f,fast)))sent=0;took[2]=std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-t0).count();int have=0;for(auto&z:zed)have+=z.s>=Chase&&z.s<=Swipe;sent=killed-shotsAt+have;drip=any(.30f,1.0f)/(1+.12f*wave);}
  if(sent>=left_&&alive==0){phase=Lull;clock_=0;shotsAt=killed;announce(wave==1?"Quiet. For now":"Quiet again");ttl=2.6f;}break;}
 case Lull:if(clock_>6)newWave();break;
 case Fallen:fade=mn(1,fade+dt*.45f);if(clock_>3.4f&&!menu){menu=1;showMap=0;turnTo(PageFallen);}break;
 default:break;}}
float rakeNow[12]={}; // three wounds across the view: place, slant and side, how old, how deep
float dreamNow[4]={0,0,0,1}; // the vision, the breath, the run, and whether the picture may smear
float hurtNow[4]={0,0,0,0}; // for finish.frag: how red, how sharp just now, how dark
static void again(){if(!on)return;leave();begin();}
}
