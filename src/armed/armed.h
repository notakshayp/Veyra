#pragma once
// Six weapons and the hands that work them. The hands follow recorded motion;
// everything that answers the player (recoil, sway, steps, landings, aiming)
// is a spring laid over it, so no two shots or steps look the same.
#include "rig.h"
#include "motion.h"
#include "../raid/deck.h"
namespace armed{
static float pickup=0,exertion=0,reloadRate=1;static bool inspect=false;
static unsigned inscribed=0;
static int mastery=0; // earned afresh on each crossing
static bool rune(int i){return (inscribed&(1u<<i))!=0;}
static float stained=0,belief=0,runePower=0;
static float runeFlash=0,refill=0,waveGlow=0;
static int charge=0;static bool waveBlocked=false;
constexpr int fullCharge=6;
static bool on=false;           // weapons drawn; the peaceful walk never sees any of this
static bool armed_have(int);static bool wantFire,wantAim;   // the two mouse buttons
static bool pulled;             // a press since the last frame, however short
static void trigger(bool down){wantFire=down;if(down)pulled=true;}
static bool endless=false;      // never reload at all
struct Cut{float a,b,rate;};    // a stretch of the recording, in its own frames, 30 a second
struct Gun{const char*name;float rpm;bool automatic;int mag;Cut idle,fire,reload[2],empty,hide,draw,hit;
 V3 hip,muzzle,port,sight;float sightBack;V3 hipTurn,show,showTurn;float climb,push,flip,spread,zoom,range;const char*parts="m4.";int pellets=1;float harm=54,lockAt=0,lockBack=0;const char*called="M4";bool shells=false;}; // shells: loaded one at a time, and the wait can be cut short
// Points are in the bind frame (x left, y up, z forward). For the open
// sights, allow a sliver of daylight above the front post on a settled aim.
static Gun guns[gunsN]={
 {"M4A1",820,true,30,{178,205,30},{0,8,46},{{69,104,41},{59,69,38}},{9,69,39},{135,143,40},{143,177,33},{206,222,30},{.098f,-.184f,-.238f},{0,.084f,.548f},{-.022f,.088f,.105f},{.0008f,.1528f,.200f},.342f,{.004f,.030f,0},{-.034f,.046f,-.085f},{.08f,.10f,-.13f},.0066f,.62f,1.6f,.0085f,.565f,420,"m4.",1,54,55,-.072f,"M4"},
 {"Pistol",480,false,17,{179,204,30},{0,9,44},{{65,100,41},{57,64,36}},{9,64,38},{131,142,42},{142,177,34},{205,224,32},{.075f,-.140f,-.400f},{0,.0535f,.236f},{-.012f,.060f,.055f},{0,.0800f,-.030f},.403f,{0,.012f,0},{-.015f,.030f,-.02f},{0,0,0},.0125f,.70f,3.2f,.0110f,.75f,160,"pistol.",1,43,50,-.047f,"pistol"},
 {"AK-74",640,true,30,{198,222,30},{0,6,40},{{99,153,40},{0,0,0}},{6,96,42},{153,166,42},{168,198,33},{222,243,30},{.092f,-.176f,-.280f},{0,.0664f,.622f},{-.020f,.080f,.090f},{0,.1220f,.210f},.37f,{.004f,.030f,0},{-.034f,.046f,-.085f},{.08f,.10f,-.13f},.0088f,.82f,2.0f,.0098f,.62f,420,"ak.",1,68,0,0,"AK"},
 {"Shotgun",72,false,7,{128,159,30},{0,34,40},{{34,48,38},{48,77,44}},{77,89,38},{89,101,38},{101,128,30},{159,180,30},{.092f,-.176f,-.300f},{0,.0800f,.676f},{-.019f,.070f,.150f},{0,.1200f,.220f},.446f,{.004f,.030f,0},{-.034f,.046f,-.085f},{.08f,.10f,-.13f},.0300f,1.70f,4.8f,.0300f,.79f,70,"shotgun.",9,30,0,0,"shotgun",true},
 {"SMG",720,true,32,{180,212,30},{0,6,48},{{81,129,40},{0,0,0}},{6,81,40},{129,138,40},{138,177,33},{213,234,32},{.092f,-.176f,-.300f},{0,.0645f,.335f},{-.020f,.066f,.110f},{0,.1360f,-.010f},.185f,{.004f,.030f,0},{-.034f,.046f,-.085f},{.08f,.10f,-.13f},.0045f,.44f,1.2f,.0105f,.69f,220,"smg.",1,38,0,0,"SMG"},
 []{Gun g=guns[0];g.name=g.called="Flamethrower";g.parts="flame.";g.rpm=600;g.mag=60;g.harm=19;g.range=12;g.muzzle.z=.674f;g.zoom=.86f;
 g.hip={.123f,-.186f,-.25f};g.sight={0,.162f,.18f};g.spread=.004f;g.lockBack=0;g.empty.rate=31;return g;}()};
static bool there(int w){return w>=0&&w<gunsN&&rigs[w].nb>0&&(w!=flame||gifts::wild);}
static int now=0,next_=0;static int rounds[gunsN]={30,17,30,7,32,60};static bool locked[gunsN];static bool side(){return now==1;} // the one held in a pistol's way
enum Act{Rest,Firing,Reloading,Hiding,Drawing,Striking};static Act act=Rest;
static std::vector<Cut> queue_;static float head_=0;static Pose pose[52],from[52];static float fade=1,fadeFor=.1f;static bool first[gunsN]={true,true,true,true,true,true};static int lastHeld=1;
// The projector heats as it burns. The needle on its side has weight: it lags,
// overshoots and trembles, and past the red the valve shuts until it has cooled.
static float boil=0,needle=0,needleV=0;static bool venting=false;static int vents=0;
static bool raid_soft();
static motion::Stop stopHands;
static Spring snag;
static Spring3 shoulderLag;
static bool chestRig(){return views::port()||(worn()&&views::selected==0&&views::handheld());}
static float sideGuard=0,contact=0,closeTo=0;
static float crowding=0,retention=0,tuck=0; // space taken ahead, smoothed pull into the shoulder
static float brace=0,shouldered=0;static float sinceShot=9,cool=0,aim=0,heat=0,run=0,elapsedIdle=0,wasYaw,wasPitch,climbed=0,climbTo=0,sway_=0;static int shots=0;static float punch=0;
static Spring3 workAt,workTurn;
static Spring3 jolt,kickAt,kickTurn,lag,step_,tilt;static Spring dip,lift,sunk;static V3 runAt[2]={{0,-.032f,-.060f},{-.02f,-.02f,.02f}},runTurn[2]={{-.31f,.41f,.14f},{-.10f,.22f,.10f}};/* across the chest at a run */static Pose root;static float bones[56*12];
static RNG dice{0x2545F491};static float any(float a,float b){return a+(b-a)*dice.next();}
static void play(std::initializer_list<Cut> c,Act a,float over){memcpy(from,pose,sizeof pose);fade=0;fadeFor=mx(.001f,over);queue_.assign(c);head_=queue_[0].a;act=a;}
// The nth of those he carries; and one along, either way.
static int slot(int i){return i;} // every gun you find is yours to keep
static int nth(int n){if(gifts::running){for(int i=0;i<gunsN;i++)if(armed_have(i)&&slot(i)==n)return i;return -1;}for(int i=0;i<gunsN;i++)if(armed_have(i)&&n--==0)return i;return -1;}static int along_(int by){int w=next_;for(int i=0;i<gunsN;i++){w=(w+by+gunsN)%gunsN;if(armed_have(w))return w;}return next_;}
static void rest(float over=.16f){play({guns[now].idle},Rest,over);head_=mix(guns[now].idle.a,guns[now].idle.b,dice.next());}
static void sound(int kind,float gain,float rate=1);static void report(float gain,float rate);static void cycleSound(float rate);static void butt();static void shoot();
static int signalLeft=0;static bool grabbing();static void swap(int to){if(!armed_have(to)||grabbing())return;if(act==Hiding){next_=to;signalNext=false;return;}if(to==now&&!signal_.held)return;if(!signal_.held)lastHeld=now;signalNext=false;signal_.u=-1;next_=to;play({guns[now].hide},Hiding,.05f);sound(3,.30f);}
static void reload(){auto&g=guns[now];if(signal_.held||(now==flame&&rounds[now]>=g.mag)||endless||act==Reloading||act==Hiding||act==Drawing||rounds[now]>=g.mag+1||(rounds[now]>=g.mag&&locked[now]))return;
 if(g.shells){bool empty_=rounds[now]<=0;play({g.reload[0]},Reloading,.12f);for(int i=rounds[now];i<g.mag;i++)queue_.push_back(g.reload[1]);queue_.push_back(g.empty);if(empty_)queue_.push_back({14,34,34});return;}
 bool dry=rounds[now]<=0;if(dry)play({g.empty},Reloading,.10f);else if(g.reload[1].b>0)play({g.reload[0],g.reload[1]},Reloading,.12f);else play({g.reload[0]},Reloading,.12f);sound(3,.24f,side()?1.21f:.94f);}
// The signal pistol, out and away. What was held comes back by itself.
static void signalReset(){signal_=Signal();signalNext=false;signalAfter=0;}
static bool signalOut(){return signalNext;}
static void signalAway(){if(!signal_.held&&!signalNext)return;next_=signalBack;signalNext=false;signal_.u=-1;if(act!=Hiding){play({guns[now].hide},Hiding,.05f);sound(3,.30f);}}
static bool signalDraw(int left){if(!on||!signalReady||!there(1)||left<1||grabbing())return false;
 signalBack=act==Hiding?next_:now;next_=1;signalNext=true;signalAfter=0;wantFire=pulled=false;signalLeft=left;if(act!=Hiding){play({guns[now].hide},Hiding,.05f);sound(3,.30f);}return true;}
// The support wrist travels farther on the pistol wind-up. Give it
// two extra frames of blend at 60 Hz without delaying contact.
static void strike(){if(signal_.u>=0)return;if(act==Hiding||act==Drawing||act==Striking)return;play({guns[now].hit},Striking,side()?.155f:.12f);sound(8,.5f);}
static void bring(bool yes){ // take the weapons out, or put them away
 if(yes==on)return;if(yes&&!loaded)return;on=yes;signalReset();
 workAt=workTurn=Spring3{};snag={};shoulderLag={};sideGuard=contact=closeTo=0;
 crowding=retention=tuck=brace=shouldered=0;heat=climbed=climbTo=punch=refill=runeFlash=waveGlow=0;charge=0;waveBlocked=false;sinceShot=9;cool=0;wantFire=wantAim=pulled=false;aim=0;aimZoom=1;if(yes){for(int i=0;i<gunsN&&!armed_have(next_);i++)next_=(next_+1)%gunsN;if(!armed_have(next_)){on=false;return;}now=next_;for(int i=0;i<gunsN;i++)rounds[i]=guns[i].mag,locked[i]=false;rigs[now].sample(guns[now].draw.a,pose);play({guns[now].draw},Drawing,.001f);first[now]=false;sound(3,.35f);}}
// Taking one from a wall: the hands go out to where it hangs, lift it off, draw
// it in, work the action and turn it over once before it is carried.
static bool have[gunsN]={true,true,true,true,true,true};static float grabT=-1,checks=0;static int grabWhat=0;static Pose grabWhere;extern bool gunHidden_;static bool grabbing(){return grabT>=0||checks>0;}
static void take(int w);
static bool busy(){return act==Hiding||act==Drawing||act==Reloading||act==Striking||grabT>=0||checks>0||signal_.u>=0;}
static bool armed_have(int w){return there(w)&&have[w];}
static void take(int w){if(!there(w))return;stopHands={};
 if(gifts::running)for(int i=0;i<gunsN;i++)if(slot(i)==slot(w))have[i]=false;
 have[w]=true;rounds[w]=guns[w].mag;locked[w]=false;first[w]=false;if(!on){next_=w;bring(true);return;}swap(w);}bool gunHidden_=false;
static void grab(int w,Pose where){if(grabbing())return;signalReset();grabWhat=w;grabWhere=where;grabT=0;wantFire=wantAim=pulled=false;aim=0;if(!on)aimZoom=1;on=true;now=next_=w;rounds[w]=guns[w].mag;locked[w]=false;first[w]=true;gunHidden_=true;rigs[w].sample(guns[w].idle.a,pose);memcpy(from,pose,sizeof pose);queue_.assign({guns[w].idle});head_=guns[w].idle.a;act=Rest;fade=1;sound(3,.30f,.9f);}
// ---- One frame ------------------------------------------------------------------
static void cue(float was,float is); // sounds that belong to moments of the recording
// Reload accents use authored frames, also used by the mechanism sounds.
// Inserting the magazine and dropping the bolt happen at different times
// on a tactical reload and an empty one. Shotgun shells repeat one cut.
struct Feed {float out,in,release;};
static Feed feedTrack(int gun,bool empty){
 static constexpr Feed tracks[5][2]={
  {{83,101,0},{22,43,54}},{{73,97,0},{16,43,50}},{{117,138,0},{27,48,68}},
  {{0,57,0},{0,57,0}},{{95,112,0},{21,40,58}}
 };
 return tracks[gun==flame?0:gun][empty];
}
static void workPose(Pose& d,float dt){
 V3 offset{},turn{};
 if(act==Reloading&&!signal_.held&&now!=flame){
  auto& g=guns[now];auto c=queue_.front();
  const auto mark=feedTrack(now,rounds[now]==0);
  float t=head_,speed=c.rate;
  auto pulse=[&](float event,float before,float after){
   return sm(event-before*speed,event,t)*sm(event+after*speed,event,t);
  };
  if(g.shells){
   // Tuck the stock inside the elbow, then let the thumb press each round.
   float thumb=c.a==g.reload[1].a?pulse(mark.in,.19f,.25f):0;
   float cradle=c.a==g.reload[0].a?sm(c.a,c.b,t):c.a==g.reload[1].a?1.f:
                c.a==g.empty.a?sm(c.b,c.a,t):0;
   offset=V3{-.016f,.028f,-.022f}*cradle+V3{.005f,.009f,.008f}*thumb;
   turn=V3{.018f,-.055f,-.12f}*cradle+V3{.026f,0,.051f}*thumb;
  }else if(c.a==g.empty.a||c.a==g.reload[0].a){
   float lift_=sm(c.a,mark.out,t)*sm(c.b,mark.in,t);
   float strip=pulse(mark.out,.13f,.16f),seat=pulse(mark.in,.125f,.145f);
   float rack=mark.release?pulse(mark.release,.19f,.12f):0;
   // Roll the well into view, give under the pull, then catch the
   // new magazine. All tracks pivot about the firing hand.
   offset=V3{-.022f,.044f,-.026f}*lift_+V3{-.008f,-.015f,-.012f}*strip+
          V3{.007f,.019f,.013f}*seat+V3{.011f,.008f,-.014f}*rack;
   turn=V3{.033f,-.076f,-.176f}*lift_+V3{-.034f,.02f,-.041f}*strip+
        V3{.042f,.03f,.066f}*seat+V3{-.044f,.049f,.082f}*rack;
   if(side()){offset=offset*.72f;turn=turn*.68f;}
  }
 }
 float speed=clamp(34.f*reloadRate,30.f,62.f);
 workAt.go(offset,speed,.84f,dt);workTurn.go(turn,speed,.76f,dt);
 V3 p=workAt.at(),r=workTurn.at();
 if(dot(p,p)+dot(r,r)<1.e-10f)return;
 float strength=raid_soft()?.54f:1.f;
 V3 pivot=d.at({0,.023f,0});
 Q q=angles(r.x*strength,r.y*strength,r.z*strength);
 d.p=pivot+q.turn(d.p-pivot)+p*strength;d.q=q*d.q;
}
static void advance(float dt){
 float left=dt;int guard=0;
 while(left>0&&guard++<8){Cut&c=queue_[0];float was=head_,to=c.b,can=(to-head_)/c.rate,d=mn(can,left);head_+=d*c.rate;left-=d;if(act==Reloading||act==Drawing||act==Hiding||(act==Firing&&guns[now].shells))cue(was,head_);if(head_<to-1e-3f)break;
  if(queue_.size()>1){bool again=act==Reloading;auto&s_=guns[now];if(again&&s_.shells){if(c.a==s_.reload[1].a){if(gifts::running)gifts::self().mag[now]=0;refill=1;rounds[now]=int(mn(s_.mag,rounds[now]+1));locked[now]=false;}bool joined=queue_[1].a==c.b||c.a==s_.reload[1].a;queue_.erase(queue_.begin());head_=queue_[0].a;if(!joined){memcpy(from,pose,sizeof pose);fade=0;fadeFor=.12f;}continue;}memcpy(from,pose,sizeof pose);fade=0;fadeFor=again?.14f:.1f;queue_.erase(queue_.begin());head_=queue_[0].a;continue;}
  switch(act){
  case Rest:head_=c.a;memcpy(from,pose,sizeof pose);fade=0;fadeFor=.25f;break;
  case Hiding:{heat=refill=0;now=next_;signal_.held=signalNext;if(signal_.held){signal_.loaded=true;signal_.spare=signalLeft-1;signal_.u=-1;rigs[now].sample(guns[now].draw.a+3,pose);play({Cut{guns[now].draw.a+3,guns[now].draw.a+10,24}},Drawing,.001f);sound(3,.42f,.86f);break;}auto&g=guns[now];rigs[now].sample(g.draw.a+6,pose);bool slow=first[now];first[now]=false;Cut quick{g.draw.a+3,g.draw.a+8.5f,30};if(slow)play({Cut{g.draw.a+3,g.draw.b,g.draw.rate*1.1f}},Drawing,.001f);else play({quick},Drawing,.001f);sound(3,.36f,1.1f);break;}
  case Reloading:if(gifts::running)gifts::self().mag[now]=0;if(!guns[now].shells){refill=1;rounds[now]=guns[now].mag+(now!=flame&&rounds[now]>0?1:0);}locked[now]=false;rest(.18f);break;
  default:rest(act==Drawing?.20f:act==Striking?.18f:.09f);}
 }
 fade=mn(1,fade+dt/fadeFor);
 static Pose p[52];rigs[now].sample(head_,p,queue_[0].a,queue_[0].b);float k=fade*fade*(3-2*fade);int nb=rigs[now].nb;for(int b=0;b<nb;b++)pose[b]=k>=1?p[b]:blend(from[b],p[b],k);
 // The part that locks back when the last round is gone, and does not otherwise.
 int bolt=2;{Pose shut=pose[0];bool open_=rounds[now]<=0&&act!=Firing&&!(act==Reloading&&head_>guns[now].lockAt);float back=guns[now].lockBack;if(signal_.held)signalPose(signal_,pose,sinceShot);else if(back!=0)if(act==Rest||act==Firing||act==Striking||(act==Reloading&&rounds[now]>0))if(act!=Firing){pose[bolt]=shut;if(open_)pose[bolt].p=shut.at({0,0,back});}}
}
static bool still=false; // held for a picture
static float armZoom();static Pose reachFor(Pose D,Pose,float dt){ // the weapon's own place while it comes off the wall, seen from the eye
 auto&p=player;float ca=cos(p.yaw),sa=sin(p.yaw),ce=cos(p.pitch),se=sin(p.pitch);V3 fr{sa*ce,se,-ca*ce},sd{ca,0,sa},u{-sa*se,ce,ca*se};V3 d=grabWhere.p-V3{p.x,eyeHeight,p.z};float k=armZoom()/lensNow();Pose W;W.p={dot(d,sd)*k,dot(d,u)*k,-dot(d,fr)};
 V3 X=grabWhere.q.turn({1,0,0}),Y=grabWhere.q.turn({0,1,0}),Z=grabWhere.q.turn({0,0,1});auto to=[&](V3 v){return V3{dot(v,sd),dot(v,u),-dot(v,fr)};};V3 a=to(X),b=to(Y),c=to(Z);{float m[3][3]={{a.x,b.x,c.x},{a.y,b.y,c.y},{a.z,b.z,c.z}},t=m[0][0]+m[1][1]+m[2][2];Q q;if(t>0){float s=__builtin_sqrtf(t+1)*2;q={(m[2][1]-m[1][2])/s,(m[0][2]-m[2][0])/s,(m[1][0]-m[0][1])/s,s/4};}else{int i=m[0][0]>m[1][1]?(m[0][0]>m[2][2]?0:2):(m[1][1]>m[2][2]?1:2),j=(i+1)%3,e=(i+2)%3;float s=__builtin_sqrtf(mx(1e-9f,m[i][i]-m[j][j]-m[e][e]+1))*2,o[4];o[i]=s/4;o[j]=(m[j][i]+m[i][j])/s;o[e]=(m[e][i]+m[i][e])/s;o[3]=(m[e][j]-m[j][e])/s;q={o[0],o[1],o[2],o[3]};}W.q=q;}
 float was=grabT;grabT+=dt;const float A=.50f,B=.66f,C=1.35f;Pose low=D;low.p=low.p+V3{0,-.42f,.10f};
 if(grabT<A){float t=grabT/A;t=t*t*(3-2*t);return blend(low,W,t);}
 if(was<A){gunHidden_=false;have[grabWhat]=true;sound(10,.55f,1.1f);kickAt.hit({0,-.25f,-.2f});}
 if(grabT<B){float t=(grabT-A)/(B-A);Pose o=W;o.p=o.p+V3{0,.035f*t,.05f*t};return o;}
 if(was<B)sound(3,.5f,.85f);if(grabT<C){float t=(grabT-B)/(C-B);t=t*t*(3-2*t);Pose o=W;o.p=o.p+V3{0,.035f,.05f};Pose r=blend(o,D,t);r.p=r.p+V3{0,.05f*(float)sin(PI*t),.06f*(float)sin(PI*t)};return r;}
 grabT=-1;auto&g=guns[grabWhat];play({Cut{g.draw.a+(grabWhat?grabWhat==1?6.f:2.f:11.f),g.draw.b,g.draw.rate*.92f}},Drawing,.22f);first[grabWhat]=false;checks=3.1f;return D;}
static V3 toWorld(V3 v);static V3 eyeAt();static float armZoom();static float guardRoom();static float roomAhead(); // shot.h: metres of free air where the barrel points
// Hands and chest are two things. The mouse moves the gun at once and the body
// comes round after it, so where a round goes follows the hand exactly, and
// only the picture arrives a little later.
static bool strapped(){return (::worn()||views::handheld())&&on;}
static float heft(){return cam::dial[cam::Weight]*(views::handheld()?views::rig().weight*(1-.86f*sm(.36f,1,aim)):1.f);}
static void turnHands(float&dx,float&dy){ // takes its share of a movement of the mouse
 if(!strapped()||(!::worn()&&views::handheld())||busy()||cam::dial[cam::Free]<.01f)return;float k=mn(1.5f,cam::dial[cam::Free]),share_=mix(.46f,.20f,aim)*mn(1.f,k),X=mix(.082f,.0085f,aim)*k,Y=mix(.056f,.0070f,aim)*k;
 float nx=clamp(cam::freeX+dx*share_,-X,X),ny=clamp(cam::freeY+dy*share_,-Y,Y);dx-=nx-cam::freeX;dy-=ny-cam::freeY;cam::freeX=nx;cam::freeY=ny;}
static void followHands(float dt){auto&p=player;float t=strapped()&&!busy()?1-expf(-dt*mix(3.6f,8.f,aim)):1;float x=cam::freeX*t,y=cam::freeY*t;p.yaw+=x;p.pitch=clamp(p.pitch+y,-1.48f,1.48f);cam::freeX-=x;cam::freeY-=y;}
static V3 aimed(float x=0,float y=0){return toWorld({x+tanf(cam::freeX),y+tanf(cam::freeY),-1});} // where the barrel points, and a little off it
static float wander_(float t,float seed){float i=fl(t),f=t-i;f=f*f*(3-2*f);auto h=[&](float k){return float(hash1(U(int(k))*2654435761u+U(seed*977))&0xffff)/32767.5f-1;};return mix(h(i),h(i+1),f);}
static float leaves=0; // how much of the sky the trees close by keep from the gun
static void underTrees(float dt){float q=0;int a=int(fl(player.x/8)),b=int(fl(player.z/8));for(int i=-1;i<2;i++)for(int j=-1;j<2;j++)for(int k=trunkHead[trunkCell(a+i,b+j)];k;k=trunks[k].next){auto&t=trunks[k];if(t.r>.09f)q+=.62f*(1-sm(1.2f,5.5f,len(t.x-player.x,t.z-player.z)));}leaves+=(mn(1.f,q)-leaves)*(1-expf(-dt*3));}
// A gun has weight. It is slow to come up out of a run, and whoever is firing
// one stands their ground: small guns let you move, long ones hardly do.
static float burden=0;static bool signalTick(float dt,bool pull=true); // shot.h
static float tread_(){static const float hold_[gunsN]={.60f,.88f,.55f,.57f,.76f,.62f},sight_[gunsN]={.84f,.93f,.81f,.82f,.88f,.84f};
 return mix(1.32f,sight_[now],aim)*mix(1.f,hold_[now],burden);}
static void tick(float dt){
 underTrees(dt);
 if(!on||still)return;if(gifts::down())pulled=wantFire=wantAim=false;auto&p=player;auto&g=guns[now];dt=mn(dt,.05f);sinceShot+=dt;cool-=dt;{static float hit=0;static Act last=Rest;if(act==Striking&&last!=Striking)hit=.17f;last=act;if(hit>0){hit-=dt;if(hit<=0)butt();}}
 // Raise on a trigger press and retain the cheek weld through a short burst.
 bool firingStance=wantAim||wantFire||pulled||sinceShot<.38f;
 shouldered+=((firingStance&&!busy()?1.f:0.f)-shouldered)*(1-exp(-dt*(firingStance?20.f:6.f)));
 bool trying=wantAim&&signal_.u<0&&act!=Reloading&&act!=Hiding&&act!=Drawing&&act!=Striking&&submerged<.4f;bool running=keys[16]&&len(vx,vz)>2.6f&&!wantFire&&!trying&&!airborne;
 float raise=side()?.130f:now==4?.165f:now==3?.255f:now==2?.250f:.218f;
 {bool firing_=(wantFire||pulled||sinceShot<.26f)&&!busy()&&rounds[now]>0;burden+=((firing_?1.f:0.f)-burden)*(1-exp(-dt*(firing_?13.f:4.5f)));}
 aim=clamp(aim+(trying?dt/raise:-dt/.122f));{bool now_=wantFire||pulled||trying;run+=((running&&!busy()&&!now_?1.f:0.f)-run)*(1-exp(-dt*(now_?(side()?9.f:now==4?5.8f:now==2?3.3f:now==3?3.4f:3.7f):9)));} // a sprint ends when there is something to shoot, as fast as the gun comes up
 // Pulling the trigger. A click a moment too early still counts.
 static float early=0;early-=dt;if(pulled)early=.14f;bool pull=g.automatic?wantFire||pulled:early>0;pulled=false;
 if(signal_.held){if(pull&&signalTick(dt))early=0;else if(!pull)signalTick(dt,false);pull=false;}
 if(pull&&g.shells&&act==Reloading&&rounds[now]>0&&cool<=0)rest(.10f);
 if(pull&&now==flame&&venting){if(sinceShot>.4f&&early>0){sound(7,.45f);early=0;}}
 else if(pull&&cool<=0&&!busy()&&run<.5f&&submerged<.4f){if(rounds[now]>0||endless){early=0;shoot();}else if(sinceShot>.12f){if(early>-1&&!locked[now]){sound(7,.5f);locked[now]=true;}early=0;reload();}}
 if(rounds[now]<=0&&!endless&&act==Rest&&sinceShot>.22f)reload(); // never the signal pistol: see reload()
 advance(act==Reloading?dt*reloadRate:dt);
 {bool lit=now==flame&&sinceShot<.16f;boil=clamp(boil+(lit?dt/6.5f:-dt/(sinceShot>.3f?4.6f:9.f)));if(submerged>.4f)boil=mx(0,boil-dt);
  if(boil>=1&&!venting){venting=true;++vents;kickTurn.hit({.10f,.05f,.06f});}if(boil<.34f)venting=false;
  float want=boil+(lit?.030f*sinf(elapsed*31)+.018f*sinf(elapsed*47.3f):0)+(venting?.05f*sinf(elapsed*39):0);needleV+=((want-needle)*150-needleV*9.5f)*mn(dt,.03f);needle=clamp(needle+needleV*mn(dt,.03f),-.03f,1.06f);}
 heat=mx(0,heat-dt*(sinceShot>.125f?(side()?6.4f:now==2?3.0f:4.8f):.82f));
 refill=mx(0,refill-dt*2.35f);runeFlash=mx(0,runeFlash-dt*3.8f);waveGlow=mx(0,waveGlow-dt*1.85f);
 {static V3 had;jolt.go({0,0,0},46,.42f,dt);V3 j=jolt.at();p.pitch=clamp(p.pitch+(j.x-had.x),-1.48f,1.48f);p.yaw+=j.y-had.y;had=j;} // before the hands are placed
 // The view climbs with each shot, and settles most of the way back.
 {float was=climbed;climbed=mix(climbed,climbTo,1-exp(-dt*34));p.pitch=clamp(p.pitch+climbed-was,-1.48f,1.48f);if(sinceShot>.11f){float d=climbTo*(1-exp(-dt*(side()?17.f:now==3?8.6f:now==2?11.f:14.f)));climbTo-=d;}}
 float settle=now==3?22.f:now==2?27.f:side()?34.f:now==4?36.f:31.f;
 // Sharper return to battery after a short burst. This is the hand rig
 // only. Spread, climb, shot timing and projectile direction stay unchanged.
 settle*=1.f+.12f*sm(.043f,.115f,sinceShot)*(1.f-.55f*heat);
 {float loose_=strapped()?mn(1.f,heft()):0;kickAt.go({0,0,0},settle*1.18f,mix(.76f,.68f,loose_),dt);
  kickTurn.go({0,0,0},settle*mix(1.06f,.96f,loose_),mix(.66f,.55f,loose_),dt);} // a little of every shot is left over
 followHands(dt);const float W=strapped()?heft():0.f;static const float light_[gunsN]={1.f,1.34f,.92f,.84f,1.20f,.70f};
 // The weapon is heavy: it trails the eye when the eye turns, then catches up.
 float dy=p.yaw-wasYaw,dp=p.pitch-wasPitch;wasYaw=p.yaw;wasPitch=p.pitch;if(absf(dy)>1)dy=0;float loose=mix(.64f,mix(.07f,.17f,mn(1.f,W)),aim)*(1+.55f*W/light_[now]);
 lag.go({clamp(dy/mx(dt,.004f)*.020f,-.11f,.11f)*loose,clamp(dp/mx(dt,.004f)*.018f,-.09f,.09f)*loose,0},mix(13.f,10.5f*light_[now],mn(1.f,W)),mix(.72f,.43f,mn(1.f,W)),dt);
 float side_=vx*cos(p.yaw)+vz*sin(p.yaw),speed=len(vx,vz);tilt.go({side_*.010f*loose,0,-side_*.0125f*loose},9,.8f,dt);
 static bool air=false;static float fall=0;if(airborne){air=true;fall=mn(fall,lift_);}else if(air){air=false;dip.v-=clamp(-fall*.085f,.05f,.9f);fall=0;}dip.go(airborne?.012f:0,15,.55f,dt);
 // Steps: down and out with each foot, a figure of eight in the hands.
 float w=mn(1,speed/1.9f)*(airborne?0:1)*mix(1.f,.16f,aim),amp=mix(1.f,2.1f,run);const float late=gait-.62f*mn(1.f,W);amp*=1+.45f*W*(1+.35f*wander_(gait*.5f,21));V3 s{(float)sin(late)*.0062f*amp*w,-absf((float)cos(late))*.0070f*amp*w+.0035f*w,0};
 // Use the same footfall clock as the third-person legs. Only the hands carry
 // these small accelerations. Never move the camera, reticle or shot direction.
 static U lastArrival=~0u;
 float phase=((foot&1)?0.f:.5f)+.5f*stride;
 float stop=stopHands.update(speed,dt,phase,motion::available&&lastArrival==cameraArrival&&
       !airborne&&submerged<.1f&&!busy()&&!trying&&!wantFire&&act==Rest);
 lastArrival=cameraArrival;
 float strideMix=motion::available&&!airborne?sm(2.6f,5.5f,speed)*run:0;
 if(strideMix>0||stop>0){
  float free=(1-aim)*(1-shouldered)*(raid_soft()?.25f:1.f);
  if(strideMix>0){
   motion::Sample fast(motion::Sprint,phase);
   V3 hip=fast.hip();Q spine=fast.joint(2);
   s=lerp(s,V3{hip.x*.37f+spine.turn({0,0,1}).x*.0175f,(hip.y-.991f)*.31f,0},strideMix*free*.57f);
  }
  if(stop>0){
   motion::Sample brake(motion::Brake,stopHands.phase());
   V3 hip=brake.hip();
   s=s+V3{(stopHands.mirror?-1.f:1.f)*hip.x*.20f,(hip.y-1.f)*.092f,0}*(stop*free);
  }
 }
 step_.go(s,30,1,dt);
 elapsedIdle+=dt*(1+exertion*.54f);float br=mix(1.f,.30f,aim)*(1+.60f*exertion);V3 breath{(float)sin(elapsedIdle*.83f)*.0016f*br,(float)sin(elapsedIdle*1.62f+.6f)*.0021f*br,0};
 if(W>0){float q=W*mix(1.f,.34f,aim)*(1+.8f*exertion);breath=breath+V3{.0024f*wander_(elapsed*.71f,31)+.0008f*wander_(elapsed*2.9f,32),.0021f*wander_(elapsed*.64f,33)+.0007f*wander_(elapsed*3.1f,34),0}*q;}
 V3 l=lag.at(),t=tilt.at(),k=kickAt.at(),kt=kickTurn.at(),st=step_.at();
 // Where the weapon should be: at the hip, across the chest at a run, or with
 // its sight exactly before the eye. The recording's own drift is taken out
 // when aiming, so the mark never leaves the middle.
 float a=aim*aim*(3-2*aim),r=run*run*(3-2*run);Pose G=pose[0];
 // Reloading lifts the work into view.
 lift.go(act==Reloading||(signal_.u>=0&&signal_.u<.83f)||(checks>0&&checks<1.25f)?1:0,checks>0?6.f:9.5f,.85f,dt);V3 hipAt=g.hip+g.show*lift.x,turnBy=g.hipTurn+g.showTurn*lift.x;if(signal_.held){hipAt=hipAt+V3{-.030f,-.100f,-.095f}*lift.x;turnBy=turnBy+V3{.34f,.16f,.34f}*lift.x;}
 // Start low enough to see over the optic. Pivot up into the same firing
 // line as the sights. Keep the recorded reload, strike and draw tracks.
 float carry=(1-sm(.01f,.82f,lift.x))*(1-sm(.04f,.83f,run));
 // Register the firing hand to the shoulder pocket. The stock comes
 // back and up before firing, and the off hand stays on its own rail.
 // The short SMG rail needs more room for the support elbow at low ready.
 static const V3 offsets[]={{.004f,-.004f,.045f},{-.004f,.005f,.006f},
   {.008f,.004f,.054f},{.010f,-.009f,.026f},{.005f,-.001f,0},{.006f,.005f,.023f}};
 const float press=shouldered*(1-a);
 hipAt=hipAt+(offsets[now]+V3{-.012f,.006f,.008f}*press)*carry;
 // Let the stock sit closer to the shoulder. The support wrist,
 // receiver and casings all use this placement. Never resize the world.
 if(!signal_.held&&now!=flame&&grabT<0){
  static constexpr V3 pocket[]={{-.037f,.032f,.036f},{-.039f,.049f,.070f},
    {-.034f,.032f,.043f},{-.035f,.061f,.030f},{-.025f,.022f,.043f}};
  hipAt=hipAt+pocket[now]*(carry*(1-.19f*press));
 }
 float pitchDown=side()?.044f:now==3?.038f:.031f;
 turnBy=turnBy+V3{-pitchDown*(1-.97f*press),.046f-.033f*press,-.064f*(1-press)}*carry;
 Pose hip=Pose{hipAt,angles(turnBy.x,turnBy.y,turnBy.z)}*G;Pose runP=side()?Pose{g.hip+runAt[1],angles(runTurn[1].x,runTurn[1].y,runTurn[1].z)}*G:Pose{g.hip+runAt[0],angles(runTurn[0].x,runTurn[0].y,runTurn[0].z)}*G;// Align the actual barrel, including the recorded idle turn, with the
 // centre ray at a representative fighting distance. Keep the grip as
 // the pivot. Never force a reload, pump stroke or sprint into this pose.
 bool presenting=(act==Rest||act==Firing)&&pickup<=0&&grabT<0;
 brace=clamp(brace+dt*(presenting?7.f:-10.f));
 float braceWeight=carry*(1-sm(0,.52f,run))*sm(0,1,brace);
 if(braceWeight>0&&pickup<=0&&grabT<0){
  V3 port=hip.at(g.muzzle),axis=unit(V3{0,0,side()?-12.f:-20.f}-port);
  float down=(1-press)*(side()?.028f:now==3?.042f:.023f);
  Q aligned=angles(atan2f(axis.y,len(axis.x,axis.z))-down,atan2f(-axis.x,-axis.z),-.036f*(1-press))*Q{0,1,0,0};
  hip.q=slerp(hip.q,aligned,braceWeight*(1-sm(.01f,.7f,lift.x)));
 }
 // On a chest camera the gun stays in the bottom of the picture at a run, lower than ready and swung across.
 if(strapped()&&!side())runP=Pose{g.hip+V3{-.012f,.004f-.012f*W,-.012f},angles(-.13f,.30f,.12f-.05f*W)}*G;
 if(views::handheld()&&grabT<0){
  // Move the common grip, forearms and weapon as one. During a hard turn
  // the stock stays against the chest and the muzzle dips out of view.
  const auto& mount=views::rig();
  const float free=carry*(1-press)*(raid_soft()?.32f:1.f);
  float turn=sm(.029f,.132f,absf(l.x))*mount.weight*free;
  hip.p=hip.p+V3{mount.carryX,mount.carryY,0}*(carry*(1-.72f*press));
  hip.p=hip.p+V3{-.21f*l.x*mount.weight*free,-.068f*turn,.026f*turn};
  hip.q=angles(-.175f*turn,.36f*l.x*free,-.85f*l.x*free)*hip.q;
  // Show the length of the rail by canting around the optic. The
  // authored sight pose still takes over as the stock comes up.
  if(views::port()&&!signal_.held&&now!=flame){
   float k=carry*(1-.91f*press)*(side()?.52f:1.f);
   V3 centre=hip.at(g.sight);
   Q lean=angles(.133f*k,.171f*k,-.10f*k);
   hip.p=centre+lean.turn(hip.p-centre);hip.q=lean*hip.q;
  }
  // Bring the receiver closer to the lens. The wider projection retains
  // the size of the near sight but gives the fore-end real depth.
  if(chestRig()&&!signal_.held&&now!=flame&&!side()){
   float amount=views::port()?1.f:.64f;
   hip.p=hip.p+V3{-.017f,.011f,.047f}*(carry*amount);
  }
  runP.p.y-=.052f*mount.motion;
  // Carry across the chest. The wrists turn around the grip a little
  // later than the shoulder. Let the existing run blend return to aim.
  if((worn()||views::port())&&!signal_.held&&r>.001f){
   float travel=mn(1.25f,W)*mount.motion*(raid_soft()?.22f:1.f);
   float loose=wander_(gait*.23f,72)*(views::port()?.32f:.14f);
   float swing=sinf(late-.34f+loose)*w*travel*(1+loose);
   float drift=clamp(l.x*2.8f,-.16f,.16f)*travel;
   float impact=cosf(2*late-.48f+loose)*w*travel;
   float mass=side()?.73f:now==3?1.13f:1.f;
   V3 pivot=runP.at({0,.028f,0});
   Q rock=angles(.078f*mount.motion+.038f*impact,
                 .106f*swing+.47f*drift,-.105f*swing-.66f*drift);
   runP.p=pivot+rock.turn(runP.p-pivot)+
    V3{(.026f*swing-.14f*drift)*mass,
       (side()?.073f:.064f)*mount.motion+.013f*impact,
       .023f*cosf(late)*travel*w};
   runP.q=rock*runP.q;
  }
 }
 hip=blend(hip,runP,r);
 Q face{0,1,0,0};Pose eyes;eyes.q=face;eyes.p=V3{0,0,-g.sightBack}-face.turn(g.sight);Pose D=blend(hip,eyes,a);D.p.y-=.007f*(float)sin(PI*a);D=Pose{{0,0,0},angles(0,0,(float)sin(PI*a)*-.025f)}*D;
 // Up to the eye by the way arms go: out, up and in, and a touch too far.
 if(views::handheld()&&grabT<0&&!signal_.held){
  // Set the butt first. Then bring the front sight up and roll it level.
  // Offset the common root around the wrist, leaving every grip intact.
  const float mass=side()?.68f:now==3||now==2?1.12f:1.f;
  const float work=mn(1.35f,W)*mass*(raid_soft()?.35f:1.f);
  const float mid=4*a*(1-a)*work;
  const float stow=(1-a)*carry*(1-press)*work;
  float service=sm(.03f,.96f,lift.x)*(1-a)*work;
  V3 grip=D.at({0,.024f,0});
  Q q=angles(-.072f*mid-.023f*stow,.045f*mid+.035f*service,
             -.15f*mid-.041f*stow+.075f*service);
  D.p=grip+q.turn(D.p-grip)+V3{-.013f*mid-.018f*service,
        -.012f*mid+.009f*service,.052f*mid*(1-a)+.017f*service};
  D.q=q*D.q;
 }
 if(W>0){float mid=sinf(PI*a)*mn(1.4f,W)*(views::handheld()?.50f:1.f);D.p=D.p+V3{.020f,-.018f,.026f}*mid;static bool up=false;bool there_=aim>.96f;if(there_&&!up&&(!views::handheld()||!raid_soft())){kickAt.hit(V3{-.05f,.10f,.16f}*mn(1.4f,W));kickTurn.hit(V3{.10f,-.07f,.10f}*mn(1.4f,W));}up=there_;}
 // The fore-end follows the shoulder with its own inertia. Keep the
 // root rigid so that the support hand, magazine and muzzle stay joined.
 if(chestRig()&&grabT<0&&!signal_.held){
  float stride=sm(1.1f,6.f,speed)*(airborne?0.f:1.f);
  float pace=late-.26f-.16f*wander_(gait*.32f,49);
  float drive=stride*(.52f+.48f*r);
  V3 target={.042f*sinf(pace)*drive-.49f*l.x+.14f*t.x,
    .016f*cosf(2*pace-.45f)*drive+.37f*l.y+.41f*dip.x,
    .026f*sinf(pace-.5f)*drive+.18f*t.z};
  shoulderLag.go(target,side()?16.f:12.8f, .63f,dt);
  float weight=(1-a)*(1-sm(.05f,.91f,lift.x))*(1-.76f*press)*
    (raid_soft()?.16f:1.f)*mn(1,cam::dial[cam::Sway])*(views::port()?1.f:.72f);
  V3 follow=shoulderLag.at()*weight;
  Q roll=angles(follow.y*1.3f,-follow.x*1.58f,-follow.x*.98f+follow.z);
  V3 stock=D.at({0,.015f,-.124f});
  D.p=stock+roll.turn(D.p-stock)+V3{follow.x,follow.y,follow.z*.68f};
  D.q=roll*D.q;
 }else shoulderLag={};
 workPose(D,dt);
 // No room for the barrel: it comes back into the body and the muzzle goes up.
 {float want=strapped()&&!busy()?1-sm(.38f,1.10f,roomAhead()):0;closeTo+=(want-closeTo)*(1-expf(-dt*(want>closeTo?13.f:7.f)));}
 if(closeTo>.004f){float c=closeTo*(side()?.55f:1.f);D.p=D.p+V3{.018f*c,-.050f*c,.135f*c};D.q=angles(.62f*c,.10f*c,-.16f*c)*D.q;}
 // Shorten the reach, keeping both hands attached. Preserve the sight
 // line at full ADS and let authored actions take over without a pop.
 float targetHold=presenting?crowding:0;
 retention+=(targetHold-retention)*(1-expf(-dt*(targetHold>retention?18.f:8.f)));
 tuck=retention*(1-a)*(1-clamp(closeTo))*carry;
 if(tuck>.001f){
  float pull=tuck*(side()?.62f:1.f);
  D.p=D.p+V3{-.030f*pull,.008f*pull,.104f*pull};
  D.q=angles(.018f*pull,.032f*pull,-.140f*pull)*D.q;
 }
 // A brush along the fore-end folds the wrists inward. A separate,
 // damped kick lets them overshoot once on contact or a hard stop.
 if(views::port()){
  float wall=presenting&&!signal_.held?guardRoom():0;
  sideGuard+=(wall-sideGuard)*(1-expf(-dt*(wall>sideGuard?19.f:8.f)));
  float hit=mx(wall,mx(closeTo,targetHold));
  snag.v+=mx(0,hit-contact)*(2.0f+.6f*wander_(elapsed*2,83));
  contact=hit;
  snag.go(0,19,.43f,dt);
  float free=(1-a)*carry*(side()?.56f:1.f);
  float fold=sideGuard*free*(1-closeTo);
  float knock=(snag.x+.047f*stop*wander_(elapsed*1.6f,84))*free*(raid_soft()?0.f:1.f);
  V3 pivot=D.at({0,.028f,0});
  Q deflect=angles(.18f*fold+knock,.14f*fold+.60f*knock,-.24f*fold-1.4f*knock);
  D.p=pivot+deflect.turn(D.p-pivot)+V3{-.055f*fold,-.023f*fold,.11f*fold+.24f*knock};
  D.q=deflect*D.q;
 }else{snag={};sideGuard=contact=0;}
 sunk.go(submerged>.4f?1:0,7,.9f,dt);D.p.y-=.45f*sunk.x; // swimming takes both hands
 Pose shake{V3{st.x+t.x*.5f+breath.x-l.x*.10f,st.y+dip.x+breath.y+l.y*.06f,0}+V3{k.x,k.y,k.z},angles(-l.y+kt.x+st.y*.9f,-l.x*1.05f+kt.y+st.x*1.3f,t.z+kt.z-l.x*.55f+st.x*2.2f)};
 // Turn about the hands, not about the eye, except when the eye is on the sight.
 V3 hub=lerp(D.at({0,.03f,.02f}),D.at(g.sight),a*.85f);Pose about{hub,Q()};shake=about*shake*about.back();
 if(cam::freeX!=0||cam::freeY!=0||W>0){ // the hands lead: the gun turns where it points, at the size its own lens shows
  float z=armZoom()/lensNow(),fx=atanf(tanf(cam::freeX)*z),fy=atanf(tanf(cam::freeY)*z),q=W*mix(1.f,.22f,aim);
  Pose turn_{V3{sinf(fx)*.10f*(1-a),sinf(fy)*.08f*(1-a),0},angles(fy+.0055f*q*wander_(elapsed*.83f,41),-fx+.0060f*q*wander_(elapsed*.77f,42),-fx*.55f*(1-a)+.0050f*q*wander_(elapsed*.52f,43))};Pose eye_{lerp(hub,V3{0,0,0},a),Q()};shake=eye_*turn_*eye_.back()*shake;
 }
 if(checks>0){checks-=dt;}
 if(pickup>0){
  float before=pickup;pickup=mx(0,pickup-dt);
  float lower=sm(0,.48f,pickup),check=inspect?sinf(PI*clamp(pickup/.28f)):0;
  D.p=D.p+V3{-.065f*lower,-.39f*lower+.018f*check,-.08f*lower};
  D.q=angles(-.36f*lower,.13f*lower,-.27f*lower+.23f*check)*D.q;
  if(inspect&&before>.17f&&pickup<=.17f)sound(2,.52f,.90f);
  if(before>.093f&&pickup<=.093f)kickAt.hit({0,-.16f,.10f});
 }
 if(grabT>=0)D=reachFor(D,G,dt);
 // Sling the weapon by its rear grip. Fire and aim bring the muzzle back on axis.
 if(raid::riding){
  float down=raid::harnessGrip*(1-mx(a,shouldered))*(1-sm(.02f,.64f,lift.x));
  float sway=raid_soft()?0.f:down*sinf(elapsed*3.6f);
  D.p=D.p+V3{.14f,-.53f,-.055f}*raid::stow;
  D.p=D.p+V3{.082f*down+.014f*sway,-.045f*down,-.028f*down};
  D.q=angles(-.29f*down,.08f*down,-.43f*down+.11f*sway)*D.q;
 }
 root=shake*D*G.back();
 punch=mx(0,punch-dt*9);aimZoom=mix(1.f,g.zoom,a)*(1-(now==3?.011f:.003f)*punch*punch);
}
static V3 toWorld(V3 v){auto&p=player;float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);V3 fr{b*e,f,-a*e},sd{a,0,b},u{-b*f,e,a*f};return sd*v.x+u*v.y-fr*v.z;}
static V3 eyeAt(){
 if(raid::riding&&raid::droneOn)return {raid::drone[0],raid::drone[1],raid::drone[2]};
 return {player.x,eyeHeight,player.z};
}
// Tangent of half the vertical view angle for each rig at rest and on
// sight. Only the view model uses this lens. Muzzle, brass, sight and
// hand projections share it, including on the way up from the rack.
static float armZoom(){
 static constexpr float lens[gunsN][2]={{.438f,.404f},{.417f,.389f},{.444f,.409f},{.407f,.366f},{.430f,.397f},{.465f,.435f}};
 float own=mix(lens[now][0],lens[now][1],aim*aim*(3-2*aim));
 // Tighter ready framing eases out while the hands work below the
 // magazine well. The sight and the wall pickup retain their calibration.
 own*=1.f-(side()?.03f:.065f)*(1-sm(0,1,aim))-(side()?.035f:.072f)*tuck;
 if(now!=flame&&!signal_.held){
  float ready=(1-sm(.0f,1.f,aim))*(1-sm(.02f,.84f,lift.x))*(1-sm(.08f,.92f,run));
  own*=1-(side()?.176f:.126f)*ready*(1-.6f*tuck);
 }
 if(views::handheld())own/=mix(views::rig().size,1.f,sm(0,1,aim));
 if(chestRig()&&!side()&&now!=flame&&!signal_.held){
  float carry=(1-sm(.01f,.82f,lift.x))*(1-sm(.04f,.83f,run))*(1-sm(0,1,aim));
  // Compensate the flatter body lens at the handguard.
  own*=1+carry*(worn()?(views::port()?.046f:.028f):(views::port()?.154f:.10f));
 }
 if(grabT<0)return own;float k=grabT<.66f?1:1-(grabT-.66f)/.69f;k=k*k*(3-2*k);return mix(own,lensNow(),k);} // at the wall his hands are seen through the same lens as the wall
// A point on the weapon, moved to where the world's own lens would show it.
static V3 onWeapon(V3 local){V3 v=(root*pose[0]).at(local);float k=lensNow()/armZoom();return eyeAt()+toWorld({v.x*k,v.y*k,v.z});}
static void place(){ // every bone, ready for the shader
 auto&g=rigs[now];for(int b=0;b<g.nb;b++){Pose m=root*pose[b];const float*i=&g.inv[b*12];float*o=&bones[b*12];Q q=m.q;V3 c[3]={q.turn({1,0,0}),q.turn({0,1,0}),q.turn({0,0,1})};
  for(int r=0;r<3;r++){float R[3]={r==0?c[0].x:r==1?c[0].y:c[0].z,r==0?c[1].x:r==1?c[1].y:c[1].z,r==0?c[2].x:r==1?c[2].y:c[2].z},t=r==0?m.p.x:r==1?m.p.y:m.p.z;for(int k=0;k<4;k++)o[r*4+k]=R[0]*i[k]+R[1]*i[4+k]+R[2]*i[8+k]+(k==3?t:0);}}
}
}
#include "soldier.h"
#include "shot.h"
#include "draw.h"
