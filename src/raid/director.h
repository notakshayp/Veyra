#pragma once
// Pacing knows about pressure and terrain, never individual targets.
namespace raid {
enum Beat { Calm, Build, Surge, Relief };
struct Director {
 Beat beat=Calm;
 int soldiers=1;
 // A lone player needs a break between packs to reload and move.
 bool soloNormal()const{return soldiers==1&&!gifts::client&&rules::now.hard==rules::Normal;}
 // Keep a rifle reload viable. Dormant dens still wake independently.
 // The live cap is a reinforcement target, never a cull of existing hunters.
 // The last two minutes increase pressure in stages. The existing live
 // budget and the breaks between packs still apply through extraction.
 int finalPush()const{return hall&&stand>0?(stand<=45?2:stand<=105?1:0):0;}
 int arrivalGoal()const{
  if(!soloNormal())return goal;
  int limit=hall?24+5*finalPush():26;
  return int(mn(limit,(hall?.40f:.46f)*goal));
 }
 int packSize()const{return soloNormal()?(hall?4+finalPush():beat==Surge?4:3):
                         (beat==Surge||hall?scaled(14,8):scaled(9,5));}
 float packInterval()const{return soloNormal()?(hall?2.45f-.18f*finalPush():beat==Surge?2.f:2.35f):
                               (hall?.34f:beat==Surge?.36f:.62f);}
 // The winch timer keeps running through the gaps. Anyone on the
 // field keeps pursuing. No lull during the last push or the lift.
 bool betweenPacks()const{
  return soloNormal()&&hall&&stand>14&&fmodf(stand,18.f)<4.f;
 }
 float struckRest=0;
 int scaled(int solo,int perFriend)const{return solo+perFriend*(soldiers-1);}
 int ceiling(int quality)const{
  return quality==0?scaled(100,36):quality==1?scaled(144,48):scaled(160,56);
 }
 int hallGoal()const{return int(mn(cap,scaled(104,36)+finalPush()*scaled(8,3)));}
 float age=0, left=42, span=42, quiet=0, time=0, budget=1, frame=16, adapt=0, fear=0;
 int heardCalls=0,good=0;float wallBed=0,painRest=0,groan=0,storm=0,wall=0,pack=0, side=0, alert=0, grab=0, immunity=0, stand=0;
 int fired=0, landed=0, kills=0, salvo=-1, hit=-1, arrivals=0, cap=100, goal=0, bursts=0;
 int pushed=0;bool spent=false; // how many this surge has sent, and whether that was all of them
 bool broke=false;bool hall=false, big=false, mouth=false, stress=false, armed=false;
 RNG random{177};
 float draw(float a,float b){return mix(a,b,random.next());}
 void start(Beat b,float seconds){
  beat=b;span=left=seconds;age=pack=0;
  if(b==Surge){++bursts;pushed=0;}spent=false;
 }
 void observe(float dt,float ms,int quality){
  if(ms>0&&ms<150)frame+=(ms-frame)*mn(1,dt*3);
  adapt+=dt;
  if(adapt>=.75f){
   adapt=0;
   if(frame>35)budget=mx(.42f,budget-.11f);
   else if(frame>29&&budget>.62f)budget=mx(.62f,budget-.045f);
   else if(frame<25)budget=mn(1,budget+.045f);
  }
  cap=int(ceiling(quality)*budget*rules::many());
 }
 void tick(float dt,float hp,int down,float distance,bool pressure,bool pinch,bool woods){
  time+=dt;age+=dt;left-=dt;pack-=dt;alert-=dt;grab-=dt;immunity-=dt;
  quiet=pressure?0:quiet+dt;
  bool hard=hp<40, easy=hp>78&&(quiet>24||(fired>8&&landed>.53f*fired&&down-kills>5));
  stress|=hard;
  if(beat==Calm&&age>=6&&(pressure||pinch||distance<100||easy))left=0;
  if(beat==Build&&age>=7&&(easy||pinch))left=mn(left,2.f);
  if(beat==Surge&&age>=30&&hard&&!hall)left=0;
  if(beat==Surge&&age>=14&&spent&&!hall)left=0; // a push that has been beaten is over
  if(left<=0){
   switch(beat){
    case Calm:big=woods||distance<150||stand>0;start(Build,draw(8,hard?15:12));break;
    case Build:broke=true;start(Surge,draw(30,hard?39:big?75:58));break;
    case Surge:start(Relief,stress?15:draw(6,10));kills=down;break;
    case Relief:stress=false;start(Calm,draw(8,16));break;
   }
  }
  float target=beat==Surge?1:beat==Build?.12f+.88f*age/span:beat==Calm?.07f*age/span:0;
  fear+=(target-fear)*mn(1,dt*(beat==Relief?.16f:3.f));
  int want=beat==Surge?scaled(mouth||big?160:128,52):
      beat==Build?scaled(76,28):beat==Relief?scaled(10,4):scaled(38,16);
  if(hall)want=stand>0?hallGoal():scaled(48,18);
  if(stress&&!hall)want=int(want*.78f);
  goal=int(mn(cap,want*rules::many()));
 }
};
static Director director;
struct Hearing{float wake,turn;};
static Hearing reachOf(int gun){
 static const Hearing range[]={{72,160},{23,70},{80,175},{94,190},{45,120},{52,125}};
 return range[gun>=0&&gun<6?gun:0];
}
static float strength(Hearing h,float d){
 if(d<=h.wake)return 1.12f;
 if(d<=h.turn)return mix(.82f,.28f,(d-h.wake)/(h.turn-h.wake));
 return 0;
}
}
