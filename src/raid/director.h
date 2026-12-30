#pragma once
// Pacing knows about pressure and terrain, never individual targets.
namespace raid {
enum Beat { Calm, Build, Surge, Relief };
struct Director {
 Beat beat=Calm;
 float age=0, left=42, span=42, quiet=0, time=0, budget=1, frame=16, adapt=0, fear=0;
 int lastGun=-1,heardCalls=0,good=0;unsigned visited=0;float wallBed=0,breath=0,chatter=12,lamp=0,groan=0,storm=0,wall=0,pack=0, answer=0, side=0, alert=0, grab=0, immunity=0, stand=0;
 int fired=0, landed=0, kills=0, salvo=-1, hit=-1, arrivals=0, cap=100, goal=0, bursts=0;
 bool hall=false, big=false, mouth=false, stress=false, armed=false;
 RNG random{177};
 float draw(float a,float b){return mix(a,b,random.next());}
 void start(Beat b,float seconds){
  beat=b;span=left=seconds;age=pack=answer=0;
  if(b==Surge)++bursts;
 }
 void observe(float dt,float ms,int quality){
  if(ms>0&&ms<150)frame+=(ms-frame)*mn(1,dt*3);
  adapt+=dt;
  if(adapt>=.75f){
   adapt=0;
   if(frame>18)budget=mx(.42f,budget-.11f);
   else if(frame<16.95f)budget=mn(1,budget+.035f);
  }
  cap=int((quality==0?72:quality==1?110:120)*budget);
 }
 void tick(float dt,float hp,int down,float distance,bool pressure,bool pinch,bool woods){
  time+=dt;age+=dt;left-=dt;pack-=dt;answer-=dt;alert-=dt;grab-=dt;immunity-=dt;
  quiet=pressure?0:quiet+dt;
  bool hard=hp<40, easy=hp>78&&(quiet>24||(fired>8&&landed>.53f*fired&&down-kills>5));
  stress|=hard;
  if(beat==Calm&&age>=30&&(quiet>=70||(age>=30&&(pinch||distance<100||easy))))left=0;
  if(beat==Build&&age>=15&&(easy||pinch))left=mn(left,2.f);
  if(beat==Surge&&age>=30&&hard&&!hall)left=0;
  if(left<=0){
   switch(beat){
    case Calm:big=woods||distance<150||stand>0;start(Build,draw(16,hard?30:23));break;
    case Build:start(Surge,draw(30,hard?39:big?75:58));break;
    case Surge:start(Relief,stress?30:draw(15,22));kills=down;break;
    case Relief:stress=false;start(Calm,draw(30,mn(70,74-span)));break;
   }
  }
  float target=beat==Surge?1:beat==Build?.12f+.88f*age/span:beat==Calm?.07f*age/span:0;
  fear+=(target-fear)*mn(1,dt*(beat==Relief?.16f:3.f));
  int want=beat==Surge?(mouth?106:big?92:56):beat==Build?12:beat==Relief?0:8;
  if(hall)want=stand>0?80:24;
  if(stress&&!hall)want=int(want*.78f);
  goal=int(mn(cap,want));
 }
};
static Director director;
struct Hearing{float wake,turn;};
static Hearing reachOf(int gun){
 static const Hearing range[]={{72,160},{23,70},{80,175},{94,190},{45,120}};
 return range[gun>=0&&gun<5?gun:0];
}
static float strength(Hearing h,float d){
 if(d<=h.wake)return 1.12f;
 if(d<=h.turn)return mix(.82f,.28f,(d-h.wake)/(h.turn-h.wake));
 return 0;
}
}
