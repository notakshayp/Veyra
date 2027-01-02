#pragma once
// The crowd: who is where, what each one wants, and how they get at you.
#include "vary.h"
#include <chrono>
#include <algorithm>
namespace horde{
int goreLevel=3; // 0 none, 1 reduced, 2 full, 3 extreme: bodies come apart where they are hit
static bool on=false;static RNG dice{0x7a3d};static float any(float a,float b){return a+(b-a)*dice.next();}
enum Mood{Gone,Chase,Climb,Swipe,Falling,Lying,Piece};
// What it knows, for those who are not simply after you: see raid/mind.h.
enum Will{Rest,Listen,Hunt,Call};struct Mind{int friendId=-1;bool frozen=false,slow=false,dragged=false;float jolt=0;bool on=false,sees=true,roams=false,caller=false;Will mood=Rest;float burn=0,wake=0,t=0,since=99,want=0,face=0,rise=0;int den=-1;
 bool heavy=false,sleeper=false,relay=false,charging=false,ambush=false;
 // Last audible steps, plus a short, committed line through an intersection.
 V3 stepAt{},course{},cutTo{},swipeDir{};float stepAge=9,commit=0,carry=0;int steady=0;
 int step_=-1;bool direct=true;float dodge=0,wary=0,nerve=0,hide=0;V3 aside; // how it comes at you
 V3 checkpoint,divert;float checkIn=.91f,avoid=0,turnStep=0,knee=0,memory=48,burst=0,warning=-1,flank=0,prone=0,leap=-1,leapRest=0;float airTime=.64f,land=0;bool stalk=false,struck=false;V3 leapTo;V3 heard,home,goal,look;};
struct Cut_{int from,to;};
struct Wound{V3 at;float r;};
struct Misstep{
 float travel=0,next=0,time=-1,span=0,weight=0,side=1;
 unsigned times=0;bool down=false;float balance=0;V3 shove{};
};
// Deal each eight-person group a shuffled set of shirt colors. Keep
// appearance independent of encounter RNG and stable across render LODs.
struct Wardrobe{
 unsigned slot=0,lot=0;int colors[8]={},last=-1;
 int take(unsigned tint){
  if(slot==0){
   lot=hash1(tint+lot+1);
   for(int i=0;i<8;i++){
    int j=hash1(lot+i)%(i+1);
    colors[i]=colors[j];colors[j]=i;
   }
   if(colors[0]==last)std::swap(colors[0],colors[4]);
  }
  last=colors[slot];slot=(slot+1)%8;
  return last;
 }
};
static Wardrobe clothes;
// Build and temperament share one stable roll across host and replicas.
enum BuildType : unsigned char { Regular, Stout, Tall, Brute };
static BuildType buildType(unsigned tint){
 unsigned roll=hash1(tint^0x32ca5bf1u)%100;
 return roll<10?Brute:roll<23?Tall:roll<45?Stout:Regular;
}
static float strikeScale(BuildType type){
 return type==Brute?1.70f:type==Tall?1.26f:type==Stout?1.18f:1.f;
}
static float maxHealth(BuildType type){
 return type==Brute?245.f:type==Tall?140.f:type==Stout?165.f:100.f;
}
struct ImpactKick{V3 dir{};float age=1,power=0,side=0;int bone=Chest;};
struct ActionPose{
 armed::motion::Take take=armed::motion::Jog; // Jog selects the normal gait blend
 float phase=0,duration=.36f,cool=0;bool flip=false;
};
struct ArmMemory{Q q[6];bool valid=false;};
struct Zed{ArmMemory arms;ActionPose action;ImpactKick kick;bool leftKnee=false;float jaw=0,snarl=0,scowl=0,squint=0,curl=0,flare=0,clench=0;BuildType body=Regular;unsigned gen=0;float full=100,missed=0,char_=0,frost=0,venom=0,acid=0,cold=0;float veil=-1; /* when a shot to the head ended it */ bool chilled=false,sick=false,eaten=false; /* what stands on the skin */ Misstep slip;int shirt=0;float bank=0,pivot=0,weightShift=0;Mood s=Gone;int who=0,kind=0,kindWas=0;float tall=1;V3 p,v;float yaw=0,lift=0,going=0,phase=0,pace=3,reachL=0,reachR=0,lean=0,tilt=0,crook=0,room=1,bump=0,hp=100,t=0,limp=0,call=3,age=0,stuck=0,away=99,grab=0,swim=0,stun=0;bool hitDone=false,seen=false,fresh=true;unsigned tint=0;int wounds=0;Wound w[4];armed::Spring3 flinch;Pose b[bonesN];V3 was[bonesN];int fall=-1;float rest=0;
 Mind mind;Shape sh;Look_ skin;V3 J[bonesN];float leg=.8f,sole=.08f,toe=.02f,bias=1;Cut_ cut[3];int cuts=0,stains=0,keepA=0,keepB=0,pumpAt=0;Wound stain[4];float worn[bonesN]={},torn=0,soak=0,soaking=0,pump=0,crawl=0,crawlFor=0;V3 trail,turning;};
// The tint is a persistent seed shared by host and guest. No per-frame
// dice rolls and no extra protocol field for the body language.
enum Temper { Rusher, Interceptor, Flanker, Stalker, Drifter };
static Temper temperOf(const Zed&z){
 unsigned h=hash1(z.tint^0x7a31u)%100;
 if(z.mind.heavy)return Rusher;
 return h<31?Rusher:h<56?Interceptor:h<76?Flanker:h<87?Stalker:Drifter;
}
// One reaction per burst of pellets. Only the host moves the root.
static void reactToHit(Zed& z,int bone,V3 point,V3 dir,float power){
 auto& k=z.kick;if(k.age<.045f)return;
 Q local=armed::man::yawQ(z.yaw).back();
 float side=clamp(local.turn(point-z.b[Chest].p).x/.22f,-1,1);
 if(bone>=LClav&&bone<=RHand)side=bone<RClav?1.f:-1.f;
 if(bone>=LThigh){side=bone<RThigh?1.f:-1.f;z.leftKnee=bone<RThigh;z.mind.knee=.5f;}
 float mass=z.body==Brute?.52f:z.body==Stout?.76f:1.f;
 float strength=clamp(power,.32f,1.50f)*mass*(k.age<.15f?.62f:1.f);
 k={len(dir.x,dir.z)>.001f?unit({dir.x,0,dir.z}):V3{},0,strength,side,bone};
}
static V3 recoilStep(const ImpactKick& k,float dt){
 if(k.age>=.15f)return {};
 return k.dir*(.21f*k.power*(sm(0,.15f,k.age+dt)-sm(0,.15f,k.age)));
}
constexpr int most=460;static float took[3];static Zed zed[most];static int alive=0,killed=0;
// A remote soldier can be the nearest audible target on a hosted island.
static V3 (*nearestSoldier)(V3)=nullptr;
static V3 targetAt(V3 at){return nearestSoldier?nearestSoldier(at):V3{player.x,feet,player.z};}
static void (*holdPlayer)(const Zed&)=nullptr;
static void (*bodyFalls)(int,V3,V3,float)=nullptr;static void (*speak)(int,const Zed&,float)=nullptr;static void (*bite)(float,V3)=nullptr;
// ---- Boulders round about, as smooth humps -----------------------------------------
struct Hump{float x,z,y,r,h;};static std::vector<Hump> humps;static std::vector<int> humpAt[32*32];static float humpX=1e9f,humpZ=1e9f;constexpr float humpCell=5;
static void survey(){
 if(sq(player.x-humpX)+sq(player.z-humpZ)<36)return;humpX=player.x;humpZ=player.z;humps.clear();for(auto&c:humpAt)c.clear();
 using namespace cover;Layer&l=layers[int(Stones)];int x0=fl((humpX-62)/l.size),x1=fl((humpX+62)/l.size),z0=fl((humpZ-62)/l.size),z1=fl((humpZ+62)/l.size);
 for(int Z=z0;Z<=z1;Z++)for(int X=x0;X<=x1;X++){Tile&t=tend(l,X,Z,0);Instance*v=l.items(t);for(int i=0;i<t.count;i++){int mesh=int(v[i].b);if(mesh!=Rock||v[i].s<.42f)continue;
  Hump h{v[i].x,v[i].z,v[i].y,v[i].s*.98f,v[i].s*(.62f+.5f*v[i].w)*.92f};int k=(int)humps.size();humps.push_back(h);int a0=fl((h.x-h.r-humpX)/humpCell)+16,a1=fl((h.x+h.r-humpX)/humpCell)+16,b0=fl((h.z-h.r-humpZ)/humpCell)+16,b1=fl((h.z+h.r-humpZ)/humpCell)+16;for(int b=mx(0,b0);b<=mn(31,b1);b++)for(int a=mx(0,a0);a<=mn(31,a1);a++)humpAt[b*32+a].push_back(k);}}}
static float floorOf(float x,float z,float y){ // the ground or the stone on it
 if(inRock(x,z)){auto s=hollows::stand(x,z,y+.4f);if(s.under||(!s.wall&&s.floor<relief(x,z)-2))return s.floor;} // under the hill, or over a hole in it
 float g=ground(x,z);if(onSlab(x,z))g=mx(g,slab_.top);if(solidTop&&sq(x-player.x)+sq(z-player.z)<8){float t=solidTop(x,z);return mx(g,t);}
 int a=fl((x-humpX)/humpCell)+16,b=fl((z-humpZ)/humpCell)+16;if(a>=0&&b>=0&&a<32&&b<32)for(int k:humpAt[b*32+a]){auto&h=humps[k];float q=(sq(x-h.x)+sq(z-h.z))/sq(h.r);if(q<1)g=mx(g,h.y+h.h*__builtin_sqrtf(1-q));}return g;}
static float tread(float x,float z,float y){return mx(floorOf(x,z,y),waterAt(x,z)-1.30f);} // they keep their heads above water, just
// ---- The way to the player ------------------------------------------------------------
// A small chart of how far every spot is on foot, spread out from the player.
// Steep ground, deep water and tall stone cost more or are closed.
constexpr int chart=80;constexpr float cell=1.5f;static float high[chart*chart],cost[chart*chart],far_[chart*chart];static int chartX=1<<30,chartZ=1<<30,todo_=0;static float chartAge=9;static int goX,goZ;
// Under the hill the chart is drawn at the level the player stands on. Rock is shut.
static bool below_=false;
static float footing_(float x,float z){if(!below_||!inRock(x,z))return below_?mn(tread(x,z,1e6f),9e3f):tread(x,z,1e6f);auto s=hollows::stand(x,z,feet+.6f);return s.wall||(!s.under&&s.floor>feet+4.5f)?1e5f:mx(s.floor,waterAt(x,z)-1.3f);}
static void draftChart(float dt){
 {bool now=inRock(player.x,player.z)&&feet<relief(player.x,player.z)-5;if(now!=below_){below_=now;chartX=chartZ=1<<30;todo_=0;chartAge=9;}}
 int cx=fl(player.x/cell)-chart/2,cz=fl(player.z/cell)-chart/2;static int workX,workZ;static float hi[chart*chart];chartAge+=dt;
 if(todo_==0&&(chartAge>1.1f||abs(cx-chartX)>6||abs(cz-chartZ)>6)){workX=cx;workZ=cz;todo_=1;}
 if(todo_>0){int from_=(todo_-1)*4,to=mn(chart,from_+4);for(int j=from_;j<to;j++)for(int i=0;i<chart;i++){float x=(workX+i+.5f)*cell,z=(workZ+j+.5f)*cell;int oi=workX+i-chartX,oj=workZ+j-chartZ;hi[j*chart+i]=oi>=0&&oj>=0&&oi<chart&&oj<chart?high[oj*chart+oi]:footing_(x,z);}
  todo_=to>=chart?0:todo_+1;if(todo_)return;
  memcpy(high,hi,sizeof high);chartX=workX;chartZ=workZ;chartAge=0;goX=fl(player.x/cell)-chartX;goZ=fl(player.z/cell)-chartZ;
  for(int k=0;k<chart*chart;k++){far_[k]=1e9f;int i=k%chart,j=k/chart;float x=(chartX+i+.5f)*cell,z=(chartZ+j+.5f)*cell,deep=waterAt(x,z)-high[k];cost[k]=high[k]>5e4f?1e6f:1+mn(2.4f,mx(0,deep)*1.7f);}
  typedef std::pair<float,int> E;static std::vector<E> heap;heap.clear();auto push=[&](float d,int k){heap.push_back({d,k});std::push_heap(heap.begin(),heap.end(),std::greater<E>());};
  if(goX>=0&&goZ>=0&&goX<chart&&goZ<chart){int k=goZ*chart+goX;far_[k]=0;push(0,k);}
  while(!heap.empty()){std::pop_heap(heap.begin(),heap.end(),std::greater<E>());auto e=heap.back();heap.pop_back();if(e.first>far_[e.second])continue;int i=e.second%chart,j=e.second/chart;
   for(int q=0;q<8;q++){static const int dx[]={1,-1,0,0,1,1,-1,-1},dz[]={0,0,1,-1,1,-1,1,-1};int a=i+dx[q],b=j+dz[q];if(a<0||b<0||a>=chart||b>=chart)continue;int k=b*chart+a;if(cost[k]>1e5f)continue;float run_=cell*(q<4?1:1.414f),up=(high[e.second]-high[k])/run_; // climbing towards the player
    float steep=up>0?1+up*up*2.6f:1+up*up*.6f;if(up>2.6f)steep+=14;float d=e.first+run_*cost[k]*steep;if(d<far_[k]){far_[k]=d;push(d,k);}}}
 }}
static float wayFrom(float x,float z){int i=fl(x/cell)-chartX,j=fl(z/cell)-chartZ;return i<0||j<0||i>=chart||j>=chart?1e9f:far_[j*chart+i];}
static V3 heading(const Zed&z){ // downhill on that chart, smoothed, or straight at the player from outside it
 V3 to{player.x-z.p.x,0,player.z-z.p.z};float d=size(to);if(d<4.5f)return unit(to);int i=fl(z.p.x/cell)-chartX,j=fl(z.p.z/cell)-chartZ;if(i<2||j<2||i>=chart-2||j>=chart-2||far_[j*chart+i]>1e8f)return unit(to);
 float here=far_[j*chart+i];V3 g{0,0,0};for(int b=-2;b<=2;b++)for(int a=-2;a<=2;a++){if(!a&&!b)continue;float f=far_[(j+b)*chart+i+a];if(f>1e8f)continue;float l=len(a,b);float drop=(here-f)/(l*cell);if(drop>0)g=g+V3{a/l,0,b/l}*(drop*drop);}
 return size(g)>1e-3f?unit(unit(g)+unit(to)*.25f):unit(to);}
// ---- Arrivals --------------------------------------------------------------------------
static bool canSee(float x,float y,float z){ // from the player's eye, only the land counts
 float ex=player.x,ey=eyeHeight,ez=player.z,dx=x-ex,dy=y-ey,dz=z-ez,d=len(dx,dz);V3 f{(float)sin(player.yaw),0,-(float)cos(player.yaw)};if((dx*f.x+dz*f.z)/mx(d,.1f)<.58f)return false;
 for(float t=.08f;t<.97f;t+=mx(.02f,1.8f/d))if(ground(ex+dx*t,ez+dz*t)>ey+dy*t)return false;return true;}
// Everything about one of them that is its own.
static void vary(Zed&z){
 auto&P=people[z.who];auto in=[&](float a,float b){return any(a,b);};auto odds=[&](float p){return dice.next()<p;};auto mid=[&](float a,float b){return a+(b-a)*.5f*(dice.next()+dice.next());};Shape s;s.hipY=P.J[LThigh].y;s.neckY=P.J[Neck].y;s.headY=mx(P.J[Head].y,s.neckY+.03f);s.shX=absf(P.J[LUp].x);s.shY=P.J[LUp].y;s.shZ=P.J[LUp].z;s.thX=absf(P.J[LThigh].x);
 // Keep the skeleton close to the captured human proportions. Correlate
 // reach with leg length, and shoulder/hip breadth with body mass.
 s.legs=mid(.955f,1.045f);s.trunk=mid(.96f,1.04f);s.neck=mid(.975f,1.025f);
 s.arms=mix(mid(.95f,1.05f),s.legs,.36f);
 s.shoulders=mid(.95f,1.05f);s.hips=mid(.96f,1.04f);s.head=mid(.965f,1.035f);
 float fat=in(-1,1);fat=fat*absf(fat);
 s.deep=1+.13f*fat;s.limb=1+.095f*fat+in(-.025f,.025f);
 s.belly=fat>.15f?in(0,.04f)*fat:0;s.hips*=1+.045f*fat;s.shoulders*=1+.022f*fat;
 s.f[0]=in(-.06f,.06f);s.f[1]=in(-.05f,.05f);s.f[2]=in(-.04f,.04f);
 s.f[3]=in(-.004f,.006f);s.f[4]=in(-.003f,.005f);s.f[5]=in(-.003f,.005f);s.f[6]=in(-.004f,.008f);
 // Modify the actual bind skeleton and the skin parameters together.
 // Sizes that people really come in. Heavier, taller, thinner or broader than the
 // next one, never stretched: past these limits a body stops looking like a person.
 if(z.body==Stout){float w=in(.55f,1.f);s.shoulders*=1.03f;s.hips*=1.06f;s.belly=.050f*w;s.deep=1.f+.08f*w;s.limb*=1.03f;
  s.fat[0]=.055f+.027f*w;s.fat[1]=.024f*w;s.fat[2]=.017f*w;s.fat[3]=.0062f*w;
 }else if(z.body==Tall){s.legs*=1.045f;s.trunk*=1.02f;s.arms*=1.045f;s.shoulders*=.98f;s.deep*=.95f;s.limb*=.96f;s.fat[0]=-.007f;s.fat[1]=-.004f;s.fat[2]=-.003f;s.fat[3]=-.0016f;
 }else if(z.body==Regular){float w=in(-1,1);if(w<-.25f){float g=(-w-.25f)*1.33f;s.fat[0]=-.012f*g;s.fat[1]=-.005f*g;s.fat[2]=-.0032f*g;s.fat[3]=-.0018f*g;}else if(w>.2f){float g=(w-.2f)*1.25f;s.fat[0]=.032f*g;s.fat[1]=.010f*g;s.fat[2]=.007f*g;s.fat[3]=.0028f*g;}
 }else if(z.body==Brute){float w=in(0,1);s.shoulders*=1.13f;s.hips*=1.05f;s.belly=in(.010f,.026f)+.018f*w;s.deep=in(1.25f,1.27f)-.10f;s.limb*=1.08f;s.arms*=1.02f;s.trunk*=1.02f;
  s.fat[0]=.010f+.034f*w;s.fat[1]=.026f;s.fat[2]=.017f;s.fat[3]=.003f*w;}

 if(z.who==1&&s.fat[0]>.072f){s.fat[0]=.072f+mx(0,s.fat[0]-.072f)*.35f;s.belly*=.6f;} // an open shirt hangs; it cannot be stretched as far
 if(human){
  // The imported profile supplies the landmarks. Keep small individual
  // differences on top. Preserve hand/foot contact by moving the joints too.
  for(float&v:s.f)v*=.50f;
  for(float&v:s.fat)v*=.62f;
  s.fat[3]*=.43f;s.belly*=.52f;
  s.legs=mix(1,s.legs,.73f);s.trunk=mix(1,s.trunk,.72f);s.arms=mix(1,s.arms,.74f);
  s.head=mix(1,s.head,.67f);s.deep=mix(1,s.deep,.69f);s.limb=mix(1,s.limb,.70f);
  if(z.body==Tall){s.shoulders=mn(.955f,s.shoulders*.934f);s.deep=mn(.97f,s.deep);s.hips*=.945f;s.neck*=1.055f;}
  if(z.body==Brute){s.shoulders=mx(1.11f,s.shoulders*1.025f);s.neck*=.93f;}
  if(z.body==Stout){s.hips*=1.038f;s.trunk*=.971f;s.legs*=.982f;}
  if(z.body==Regular){
   float build=clamp(fat*1.65f,-1,1);
   s.shoulders*=1+.068f*build;s.hips*=1+.042f*build;
   s.deep*=1+.033f*build;s.neck*=1-.049f*build;
  }
 }
 z.sh=s;for(int b=0;b<bonesN;b++)z.J[b]=warp(s,P.J[b]);
 z.leg=size(z.J[LThigh]-z.J[LCalf])+size(z.J[LCalf]-z.J[LFoot]);z.sole=z.J[LFoot].y;z.toe=z.J[LToe].y;
 {float h=z.J[Head].y+.20f*s.head,want=z.body==Tall?in(1.92f,2.04f):z.body==Brute?in(1.92f,2.03f):clamp(h*z.tall,1.60f,1.90f);if(human)want=h*(1+in(-.022f,.022f))*(z.body==Tall?in(1.045f,1.08f):z.body==Brute?in(1.05f,1.085f):in(.965f,1.03f));
  // The longer bind skeleton already accounts for part of their height.
  // Keep full height inside the range the hit and reach tests use.
  if(human){
   float baseHeight=P.J[Head].y+.20f;
   if(z.body==Tall)want=clamp(want,1.037f*baseHeight,1.103f*baseHeight);
   if(z.body==Brute)want=clamp(want,1.042f*baseHeight,1.114f*baseHeight);
  }
  z.tall=want/h;}
 auto&k=z.skin;static const float tones[][3]={
  {1.12f,1.02f,.93f},{.90f,.85f,.82f},{1.12f,.93f,.78f},{.82f,.65f,.53f},
  {1.16f,.91f,.81f},{.66f,.49f,.39f},{.43f,.30f,.24f},{.55f,.43f,.38f},{1.22f,1.14f,1.08f}};
 int a=int(in(0,8.99f)),b=int(in(0,8.99f));float t=in(0,1),l=in(.72f,1.15f);for(int i=0;i<3;i++)k.tone[i]=mix(tones[a][i],tones[b][i],t*.6f)*l;k.dye=in(.25f,.86f);k.wear=dice.next();k.rot=odds(.42f)?in(.1f,.69f):0;k.mouth=odds(.6f)?in(.3f,1.f):0;k.hands=odds(.5f)?in(.3f,1.f):0;k.weave=dice.next();k.bald=odds(z.who==0?.42f:.10f);k.hair=dice.next();if(human)k.bald=0;
 z.bias=human?mid(.90f,1.10f):mid(.93f,1.075f);
 if(odds(.18f))z.lean=in(.13f,.205f);
 if(odds(.2f))z.tilt=in(-.13f,.13f);
 z.crook=in(-.26f,.26f);
}
static int add(float x,float z,float pace,bool mission=false){
 int k=-1;for(int i=0;i<most;i++)if(zed[i].s==Gone){k=i;break;}if(k<0){float old=-1;for(int i=0;i<most;i++)if(zed[i].s==Lying&&zed[i].rest>old&&zed[i].away>14){old=zed[i].rest;k=i;}if(k<0)return -1;}
 static unsigned born=0;Zed&q=zed[k];q=Zed();q.gen=++born;q.s=Chase;
 // The other rigs include theatrical costumes. Keep them in the source
 // library but cast only civilians in the island population.
 if(human){ // whoever is seen least round here comes next, so nobody meets a twin
  float seen_[peopleN]={};for(auto&o:zed)if(o.s!=Gone&&&o!=&q&&o.who<castN)seen_[o.who]+=60/(12+len(o.p.x-x,o.p.z-z));float least=1e9f;for(int k=0;k<castN;k++){float w=seen_[k]+dice.next()*.8f+(strstr(people[k].name,"Police")?5.f:strstr(people[k].name,"Medical")||strstr(people[k].name,"Constr")?1.2f:0.f);if(w<least)least=w,q.who=k;}
 }else{float cast=dice.next();q.who=cast<.035f?5:cast<.36f?0:cast<.68f?1:2;
  // One officer at a time, and never two of anybody side by side.
  int near_[6]={},police=0;for(auto&o:zed)if(o.s!=Gone&&&o!=&q){police+=o.who==5;if(sq(o.p.x-x)+sq(o.p.z-z)<49&&o.who<6)near_[o.who]++;}
  if(q.who==5&&police)q.who=int(dice.next()*2.999f);if(q.who<3)for(int k=0;k<3;k++)if(near_[k]<near_[q.who])q.who=k;}
 q.tall=any(.93f,1.085f);q.p={x,floorOf(x,z,1e6f),z};q.yaw=atan2(player.x-x,z-player.z);q.phase=dice.next();q.kind=q.kindWas=int(dice.next()*3.999f);q.pace=pace;q.reachL=dice.next()<.62f?any(.45f,1):any(0,.3f);q.reachR=dice.next()<.62f?any(.45f,1):any(0,.3f);q.lean=any(.01f,.15f);q.tilt=any(-.073f,.073f);q.limp=dice.next()<.22f?any(.15f,.5f):0;q.call=any(.2f,6);q.tint=unsigned(dice.next()*16777215);
 if(mission)q.body=buildType(q.tint);
 if(mission||nearestSoldier){auto save=dice;dice.v=hash1(q.tint);vary(q);dice=save;}else vary(q);q.shirt=clothes.take(q.tint);alive++;return k;}
static bool arrivals(int n,float pace0,float pace1){ // a pack, out of sight, somewhere they can come from, never twice running from the same side
 static float side_=0;side_+=2.399f;for(int tries=0;tries<26;tries++){float a=side_+any(-.6f,.6f)+tries*.35f,d=any(32,56),x=player.x+d*cos(a),z=player.z+d*sin(a);if(absf(x)>3950||absf(z)>3950||inRock(x,z))continue;float g=ground(x,z);if(waterAt(x,z)-g>.5f||slopeAt(x,z)>1.1f)continue;float w=wayFrom(x,z);if(w>260)continue;if(canSee(x,g+1.4f,z)&&(tries<18||d<48))continue;
  for(int i=0;i<n;i++){float q=any(0,TAU),r=2.8f*__builtin_sqrtf(dice.next())+.4f*__builtin_sqrtf(float(n));float X=x+r*cos(q),Z=z+r*sin(q);if(nearTrunk(X,Z,.4f)||waterAt(X,Z)-ground(X,Z)>1.2f)continue;add(X,Z,any(pace0,pace1));}return true;}
 return false;}
// ---- One frame of wanting --------------------------------------------------------------
// A final position solve keeps the cores apart even at the centre of a charge.
// Neighbours in one of nine two-metre cells. Rebuild each solve pass
// so a dense pack cannot drift through a bucket boundary unnoticed.
struct Neighbours {
 int first[2048],next[most];
 static int key(int x,int z){return int((unsigned(x)*73856093u^unsigned(z)*19349663u)&2047);}
 void index(const int* ids,int n){
  std::fill(first,first+2048,-1);
  for(int i=n-1;i>=0;--i){
   int id=ids[i];const auto& p=zed[id].p;
   int h=key(int(fl(p.x*.5f)),int(fl(p.z*.5f)));
   next[id]=first[h];first[h]=id;
  }
 }
 template<typename F> void nearby(V3 p,F visit)const{
  int x=int(fl(p.x*.5f)),z=int(fl(p.z*.5f)),seen[9],n=0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
   int h=key(x+i,z+j);
   if(first[h]<0||std::find(seen,seen+n,h)!=seen+n)continue;
   seen[n++]=h;
   for(int id=first[h];id>=0;id=next[id])visit(id);
  }
 }
};
// What a body takes up: hips and legs where it stands, and a chest that is
// carried further ahead of them the faster it runs. Two circles, by its build.
static V3 facing(const Zed&z){return {sinf(z.yaw),0,-cosf(z.yaw)};}
struct Room{V3 at,fore;float r,q;};
static Room roomOf(const Zed&z){
 float going=mn(z.going,8.f)*(1-z.slip.weight),r=z.tall*(.265f*mx(z.sh.shoulders,z.sh.hips)+.75f*mx(0,z.sh.fat[0]))+.009f*going,out=z.crawl>0?0:.13f+.055f*going;
 return {z.p,z.p+facing(z)*out,r,r*.88f};
}
static float weightOf(const Zed&z){return z.body==Brute?2.6f:z.body==Stout?1.6f:1.f;}
// How far two of them are into each other, and which way out for the first.
static float press(const Room&a,const Room&b,V3&out){
 float most_=-1e9f;auto one=[&](V3 p,float r,V3 q,float s){float x=p.x-q.x,y=p.z-q.z,l=len(x,y),d=r+s-l;if(d>most_){most_=d;out=l>1e-4f?V3{x/l,0,y/l}:V3{1,0,0};}};
 one(a.at,a.r,b.at,b.r);one(a.fore,a.q,b.at,b.r);one(a.at,a.r,b.fore,b.q);one(a.fore,a.q,b.fore,b.q);return most_;
}
static void trip(Zed&,bool);
// A runner striking a slower back or flank can take its feet away.
// Use incoming momentum once per pair, never the solver's repeated pushes.
static void shoulderCheck(Zed& receiver,const Zed& runner,V3 n,float closing){
 auto& m=receiver.mind;auto& q=receiver.slip;
 if(!m.on||m.frozen||m.friendId>=0||runner.mind.friendId>=0||m.heavy||
    receiver.body==Brute||receiver.s!=Chase||runner.s!=Chase||receiver.away>24||
    receiver.away<1.55f||receiver.stun>0||receiver.lift!=0||m.leap>=0||
    q.time>=0||q.balance>0||runner.slip.time>=0||runner.mind.frozen)return;
 V3 forward=facing(receiver);
 float back=dot(forward,n),speed=dot(runner.v,n);
 if(back<-.30f||speed<2.35f||closing<1.65f)return;
 float side=dot(V3{-forward.z,0,forward.x},n);
 float severity=closing*clamp(weightOf(runner)/weightOf(receiver),.65f,1.6f);
 // Feet under the hips offer better support than a single planted foot.
 float base=2.05f+.58f*absf(cosf(TAU*receiver.phase))+.40f*(receiver.going<1);
 if(severity<base)return;
 bool down=severity>base+1.65f+.85f*(1-clamp(back));
 trip(receiver,down);
 if(q.time<0)return;
 if(absf(side)>.08f)q.side=side>0?1:-1;
 q.balance=3.2f;q.shove=n*mn(2.65f,.54f*severity);
 receiver.stun=mx(receiver.stun,.09f);
}
static void spacing(int* ids,int count,float dt){
 static Neighbours grid;static Room room[most];static V3 from[most];const float most_=3.4f*dt+.004f; // nobody is moved faster than a hard shove
 for(int a=0;a<count;a++){from[ids[a]]=zed[ids[a]].p;room[ids[a]]=roomOf(zed[ids[a]]);}
 for(int it=0;it<(count>160?8:7);it++){
  bool moved=false;grid.index(ids,count);
  for(int a=0;a<count;a++){
   Zed&z=zed[ids[a]];if(!z.mind.on)continue;
   grid.nearby(z.p,[&](int id){
    if(id>=ids[a])return;
    Zed&o=zed[id];float x=z.p.x-o.p.x,u=z.p.z-o.p.z,l2=x*x+u*u;
    if(l2>3.6f||absf(z.p.y-o.p.y)>1.45f)return;
    V3 out;float d=press(room[ids[a]],room[id],out);if(d<=.002f)return;
    // The heavier one gives less, and whoever runs into a back gives most.
    float mine=weightOf(o),yours=weightOf(z);V3 h=facing(z),k=facing(o);
    if(dot(out,h)<-.35f&&dot(out,k)<-.35f)mine*=2.2f;else if(dot(out,h)>.35f&&dot(out,k)>.35f)yours*=2.2f;
    float all=mine+yours;V3 a_=out*(d*.62f*mine/all),b_=out*(-d*.62f*yours/all);
    z.p=z.p+a_;o.p=o.p+b_;auto&r=room[ids[a]];auto&q=room[id];r.at=r.at+a_;r.fore=r.fore+a_;q.at=q.at+b_;q.fore=q.fore+b_;moved=true;
    // Meeting hard: both of them feel it in the shoulders.
    if(!it&&z.bump<=0&&o.bump<=0&&z.away<40){V3 v_=o.v-z.v;float hit=dot(v_,out);if(hit>1.3f){
     if(hit>1.65f){
      if(dot(o.v,out)>-dot(z.v,out))shoulderCheck(z,o,out,hit);
      else shoulderCheck(o,z,out*-1,hit);
     }
     float k_=mn(1,hit*.17f);V3 s_{-h.z,0,h.x};float g=dot(out,s_)>0?1.f:-1.f;z.flinch.hit({2.6f*k_*yours/all*2,g*1.5f*k_,g*4.2f*k_*mine/all*2});o.flinch.hit({1.8f*k_,-g*1.5f*k_,-g*4.2f*k_*yours/all*2});z.bump=o.bump=.38f;}}
   });
  }
  // Solve the player's space after every pair, including the last pair
  // that can push an earlier body back across the player's boundary.
  for(int a=0;a<count;a++){
   auto& z=zed[ids[a]];
   if(!z.mind.on)continue;
   V3 target=targetAt(z.p);float x=z.p.x-target.x,u=z.p.z-target.z,l=len(x,u);
   if(l<.98f&&absf(z.p.y-target.y)<1.7f){
    if(l<.0001f){x=1;u=0;l=1;}
    V3 to{target.x+x*.98f/l-z.p.x,0,target.z+u*.98f/l-z.p.z};z.p=z.p+to;auto&r=room[ids[a]];r.at=r.at+to;r.fore=r.fore+to;moved=true;
   }
  }
  if(!moved)break;
 }
 // Being held up is felt in the legs: the push comes off the speed as well.
 for(int a=0;a<count;a++){auto&z=zed[ids[a]];if(!z.mind.on)continue;V3 to=z.p-from[ids[a]];to.y=0;float l=size(to);if(l<1e-5f)continue;
  V3 target=targetAt(z.p);if(l>most_&&len(from[ids[a]].x-target.x,from[ids[a]].z-target.z)>1.f){to=to*(most_/l);l=most_;z.p.x=from[ids[a]].x+to.x;z.p.z=from[ids[a]].z+to.z;}
  V3 n_=to*(1/l);float into=dot(z.v,n_);if(into<0)z.v=z.v-n_*(into*mn(1,l/(.012f)));}
}
// Someone right in front: 1 with nobody there, 0 at their back. The arms know.
static float lastLeap=0;static void (*knocked)(const Zed&,V3)=nullptr;
static void elbows(float dt){
 static Neighbours grid;static int list[most];int n=0;for(int i=0;i<most;i++)if(zed[i].s>=Chase&&zed[i].s<=Swipe)list[n++]=i;grid.index(list,n);
 for(int a=0;a<n;a++){auto&z=zed[list[a]];if(z.away>60){z.room=1;continue;}V3 h=facing(z);float free=1,lead=.05f*mn(z.going,8.f);
  grid.nearby(z.p,[&](int id){if(id==list[a])return;auto&o=zed[id];float x=o.p.x-z.p.x,y=o.p.z-z.p.z;if(absf(o.p.y-z.p.y)>1.3f)return;float f=x*h.x+y*h.z,l=absf(x*-h.z+y*h.x);if(f<.1f||f>2.1f||l>.62f)return;free=mn(free,mx(sm(.95f+lead,1.55f+lead,f),sm(.40f,.62f,l)));});
  z.room+=(free-z.room)*(1-exp(-dt*(free<z.room?11.f:4.f)));}
}
// Style stays with a body across the run and never consumes encounter RNG.
static int gaitOf(const Zed&z){return z.mind.heavy?3:z.body==Tall?1:z.mind.charging?2:int((z.tint>>7)%5);}
static void trip(Zed&z,bool down){
 auto&q=z.slip;if(q.time>=0||z.crawl>0||z.swim>.2f||z.s!=Chase||z.mind.prone>0||z.mind.rise>0)return;
 q.time=0;q.shove={};q.down=down;q.span=down?1.43f:.64f;q.side=z.phase<.5f?1:-1;
 q.travel=0;q.times++;q.next=20+float(hash1(z.tint+q.times)%62);
}
static float footing(Zed&z,float dt,int ahead,float pace){
 auto&q=z.slip;q.balance=mx(0,q.balance-dt);
 if(!z.mind.on||z.crawl>0||z.s==Climb||z.swim>.2f){q.time=-1;q.weight=0;return 1;}
 if(q.time<0&&q.balance<=0&&z.mind.leap<0&&z.s==Chase&&z.mind.mood==Hunt&&z.going>3.1f&&z.lift==0&&
    z.away>3.3f&&z.away<31&&z.stun<=0&&pace>2.8f){
  if(q.next==0){
   // A clumsy gait catches a toe much sooner on a turn. Spread the first
   // stumble across the group, without changing the encounter RNG.
   float u=float(hash1(z.tint)%9800)/9800.f;
   q.next=temperOf(z)==Drifter?4.f+u*14.f:7.f+u*68.f;
  }
  float crowded=mn(3,ahead)*1.05f; // a press of bodies brings some of them down
  q.travel+=dt*z.going*(1+crowded+z.limp+z.mind.turnStep);
  if(q.travel>=q.next)trip(z,!z.mind.heavy&&hash1(z.tint+q.times+17)%5<2);
 }
 if(q.time<0)return 1;
 float last=q.time/q.span;q.time+=dt;float t=q.time/q.span;
 if(t>=1){q.time=-1;q.weight=0;return 1;}
 q.weight=sm(0,.30f,t)*(1-sm(q.down?.55f:.36f,1,t));
 if(q.down&&last<.29f&&t>=.29f&&speak)speak(3,z,.88f);
 // Cannot swing during a fall. Carry forward momentum into the plant.
 z.stun=mx(z.stun,.036f);
 return 1-q.weight*(q.down?.99f:.67f);
}
static void crowd(float dt){
 {auto t=std::chrono::steady_clock::now();auto lap=[&](int k){auto n=std::chrono::steady_clock::now();took[k]=std::chrono::duration<float,std::milli>(n-t).count();t=n;};survey();lap(0);draftChart(dt);lap(1);}static int list[most];static V3 started[most];int n=0;for(int i=0;i<most;i++)if(zed[i].s>=Chase&&zed[i].s<=Swipe){list[n++]=i;started[i]=zed[i].p;}alive=n;int biting=0;
 Neighbours grid;grid.index(list,n);
 lastLeap-=dt;for(int a=0;a<n;a++)if(zed[list[a]].s==Swipe)biting++;
 for(int a=0;a<n;a++){Zed&z=zed[list[a]];if(z.mind.frozen){z.v={};z.going=0;continue;}z.age+=dt;z.t+=dt;
  V3 target=targetAt(z.p),to{target.x-z.p.x,0,target.z-z.p.z};
  bool other=target.x!=player.x||target.z!=player.z;
  float d=size(to),rise=(other?target.y:mx(feet,eyeHeight-1.72f))-z.p.y;z.away=d;
  const bool free_=z.mind.on&&!z.mind.sees;V3 want=free_&&!(z.mind.direct&&!other&&z.mind.mood==Hunt&&wayFrom(z.p.x,z.p.z)<1e8f)?unit(V3{z.mind.goal.x-z.p.x,0,z.mind.goal.z-z.p.z}):other?unit(to):heading(z);z.stun=mx(0,z.stun-dt);float pace=(z.mind.on?z.mind.want:z.pace)*(z.crawl>0?0:1)*(z.stun>.04f?.22f:1)*(1-.45f*z.limp)*(z.age<1.2f?.4f+.5f*z.age:1);
  // Blind pursuit can run directly into the uphill side of a rock.
  // Sample both shoulders, then stick with the better route for a few strides.
  auto&m=z.mind;
  if(m.on&&m.mood==Hunt&&d>4&&pace>.8f&&z.stun<=0){
   m.avoid-=dt;m.checkIn-=dt;
   if(m.checkIn<=0){
    if(z.age>1.5f&&len(z.p.x-m.checkpoint.x,z.p.z-m.checkpoint.z)<.45f){
     float best=-1e6f;
     for(float angle:{1.f,-1.f,1.64f,-1.64f,2.36f,-2.36f}){
      V3 dir=spin({0,1,0},angle).turn(want);
      float score=dot(want,dir)+.12f*angle*m.flank;
      for(float f:{.55f,1.2f,2.f}){
       V3 p=z.p+dir*f;float rise=tread(p.x,p.z,z.p.y)-z.p.y;
       score-=absf(rise)*.54f+(nearTrunk(p.x,p.z,.18f)?8:0)+(rise>1.9f?12:0);
      }
      if(score>best){best=score;m.divert=dir;}
     }
     m.avoid=1.35f;
    }
    m.checkIn=.92f;m.checkpoint=z.p;
   }
   if(m.avoid>0)want=m.divert;
  }
  // Room for the others. A runner sees the back in front of him coming up,
  // drifts towards the open side and slows to that pace before he meets it.
  V3 push{0,0,0};int ahead=0;float allowed=99,sideways=0;z.bump-=dt;
  const Room mine=roomOf(z);grid.nearby(z.p,[&](int id){if(list[a]==id)return;Zed&o=zed[id];float x=z.p.x-o.p.x,y=z.p.z-o.p.z,q=x*x+y*y;if(q>4.4f||absf(o.p.y-z.p.y)>1.2f)return;
   V3 out;float gap=-press(mine,roomOf(o),out);float f=-(x*want.x+y*want.z),side_=x*-want.z+y*want.x; // side_: which side of them we are on
   if(gap<.55f)push=push+out*((.55f-mx(-.25f,gap))*(z.mind.on?1.35f:2.1f));
   if(f>.25f&&absf(side_)<mine.r+.34f){
    if(gap<.9f){allowed=mn(allowed,mx(0,dot(o.v,want))+mx(0,gap)*4.2f+.12f);sideways+=(side_>=0?1.f:-1.f)*(1.2f-mn(1.2f,mx(0,gap)))*(absf(side_)<.06f?.4f:1);}
    if(gap<.35f)ahead++;
   }});
  if(z.mind.on)pace*=footing(z,dt,ahead,pace);
  if(z.crawl>0)pace=mn(z.mind.on?z.mind.want:z.pace,.95f)*(z.stun>0?.3f:1)*(.55f+.45f*absf((float)sin(TAU*z.phase)));
  if(allowed<pace&&z.crawl<=0){float side_=absf(sideways)>.3f?(sideways>0?1.f:-1.f):(list[a]*2654435761u>>16&1)?1.f:-1.f;want=unit(want+V3{-want.z,0,want.x}*(side_*(d<9?1.05f:.55f)*mn(1,(pace-allowed)*.45f)));if(z.mind.on)pace=mx(allowed,mn(pace,.35f));} // go round to an open side
  // A hunter closing on a retreating runner keeps its stride into reach.
  bool chaseRun=m.on&&rules::now.hard!=rules::Story&&m.mood==Hunt&&m.stepAge<.48f&&m.steady>=2&&dot(m.course,to)>2.f*d;
  if(d<2.2f&&!free_&&!chaseRun)pace*=clamp((d-.95f)/.9f,0,1);V3 go=want*pace+push*1.25f;float top=mx(pace,free_?.45f:1.f)*1.15f,l=size(go);if(l>top)go=go*(top/l);
  if(z.mind.slow)go=go*.52f;if(z.mind.dragged)go=go*.24f;
  // Out of the line of fire: low, sideways, and fast enough to matter.
  float quickly=5.5f;if(z.mind.dodge>0&&z.s==Chase&&z.crawl<=0){z.mind.dodge-=dt;go=go*.45f+z.mind.aside*5.4f;quickly=13;}
  // A runner gathers itself, then throws itself where you were. It does not
  // steer in the air: step aside and it lands on its face.
  m.leapRest-=dt;m.land=mx(0,m.land-dt);
  if(m.leap>=0){
   float beforeLeap=m.leap;m.leap+=dt;
   // Trigger once on crossing the takeoff beat, even at uneven dt.
   if(beforeLeap<.36f&&m.leap>=.36f){
    // Commit once. Cover the gap to arm's reach, not half a metre
    // beyond the player. The vertical impulse follows the same clock.
    m.airTime=clamp(.42f+.026f*d,.49f,.59f);
    m.leapTo=unit(to)*clamp((d-.76f)/m.airTime,4.3f,10.4f);
    z.lift=4.9f*m.airTime+clamp(rise,-.45f,.55f)/m.airTime;
    z.p.y+=.012f;m.struck=false;
    z.v.x=m.leapTo.x;z.v.z=m.leapTo.z;
   }
   if(m.leap<.36f){go=go*mix(.65f,.09f,sm(.02f,.26f,m.leap));quickly=12;}
   else if(z.lift!=0&&m.leap<1.6f){
    go=m.leapTo*(m.struck?.12f:1.f);quickly=m.struck?16.f:40.f;
    // Catch on the way in. There is no second bite after landing.
    if(!m.struck&&d<1.46f&&absf(rise)<1.7f&&z.stun<=0&&dot(to,m.leapTo)>0){
     m.struck=true;if(bite)bite(any(9,13)*strikeScale(z.body),z.p);
     if(knocked)knocked(z,unit(m.leapTo));
    }
   }else{
    m.leap=-1;m.leapRest=any(6,11);m.land=.32f;
    if(!m.struck){trip(z,false);z.stun=mx(z.stun,.75f);}
   }
  }
  if(z.s==Climb)go=want*1.1f;if(z.s==Swipe){
   go=go*.35f;
   // Commit through the swing. Sidestepping or stunning still beats it.
   if(m.carry>0&&z.stun<=0&&z.crawl<=0&&z.t<.44f)
    go=m.swipeDir*(m.carry*sm(.44f,.28f,z.t));
   if(z.mind.on&&z.stun<=0)go=go+unit(to)*(sm(.08f,.23f,z.t)*sm(.41f,.25f,z.t)*2.6f);
  }
  // A plant absorbs the hit before the next stride can take over.
  if(z.kick.age<.15f&&m.leap<0){
   V3 out=z.kick.dir;
   go=go-out*(mn(0,dot(go,out))*sm(.15f,.09f,z.kick.age));
  }
  if(z.slip.down&&z.slip.weight>0){go=go*(1-z.slip.weight);quickly=mx(quickly,16.f*z.slip.weight);}
  if(z.slip.time>=0&&z.slip.time<.30f)go=go+z.slip.shove*sm(.30f,.04f,z.slip.time);
  float wade=clamp(waterAt(z.p.x,z.p.z)-z.p.y,0,1.4f);go=go*mix(1.f,.50f,wade/1.4f);
  z.v.x+=(go.x-z.v.x)*(1-exp(-dt*quickly));z.v.z+=(go.z-z.v.z)*(1-exp(-dt*quickly));
  // Ground, stone and trunks.
  V3 kick=m.leap<0?recoilStep(z.kick,dt):V3{};
  V3 was=z.p;float X=z.p.x+z.v.x*dt+kick.x,Z=z.p.z+z.v.z*dt+kick.z;if(const Trunk*k=nearTrunk(X,Z,.02f)){float x=X-k->x,y=Z-k->z,q=mx(.02f,len(x,y));float r=k->r+.03f;X=k->x+x/q*r;Z=k->z+y/q*r;float s=(z.v.x*-y+z.v.z*x)>0?1:-1;X+=-y/q*s*z.pace*.5f*dt;Z+=x/q*s*z.pace*.5f*dt;}
  float g=tread(X,Z,z.p.y),up=g-z.p.y;
  if(up>(z.swim>.3f?4.2f:2.6f)&&z.s!=Climb){X=was.x;Z=was.z;g=tread(X,Z,z.p.y);z.stuck+=dt;}
  else if(up>.62f&&z.crawl<=0){z.s=z.s==Swipe?Swipe:Climb;z.p.y+=mn(up,2.5f*dt);X=mix(was.x,X,.25f);Z=mix(was.z,Z,.25f);z.lift=0;}
  else{if(z.s==Climb)z.s=Chase;float gone=len(X-was.x,Z-was.z);if(up>-mx(.32f,gone*2.6f+.12f)&&z.lift<=0&&m.leap<.36f){z.p.y+=up*(1-exp(-dt*(up<0?40:16)));z.p.y=mn(z.p.y,g+.09f);z.lift=0;} // down a steep hill the feet follow the hill
  else{z.lift-=9.8f*dt;z.p.y+=z.lift*dt;if(z.p.y<=g){z.p.y=g;if(z.lift<-7)z.stuck=0;z.lift=0;}}}
  {float x=X-target.x,y=Z-target.z,q=len(x,y),keep=.98f;if(q<keep&&absf(rise)<1.7f){q=mx(q,.02f);X=target.x+x/q*keep;Z=target.z+y/q*keep;}} // nobody stands inside you
  z.p.x=X;z.p.z=Z;started[list[a]]=was;if(!z.mind.on){float gone=len(X-was.x,Z-was.z)/mx(dt,1e-4f);z.going+=(gone-z.going)*(1-exp(-dt*9));}
  float previous=z.yaw;
  V3 face=m.leap>=.36f?m.leapTo:d<3.2f&&!free_?unit(to):V3{z.v.x,0,z.v.z};if(free_&&pace<.1f){z.yaw+=clamp(armed::man::round_(z.mind.face-z.yaw),-1.f,1.f)*(1-exp(-dt*(z.mind.mood==Listen?6.f:1.6f)));face={0,0,0};}if(size(face)>.2f){float y=atan2(face.x,-face.z);float diff=armed::man::round_(y-z.yaw);
   // A runner that has overshot must catch its weight on the outside leg.
   if(m.on&&m.mood==Hunt&&z.s==Chase&&z.going>2.55f&&absf(diff)>1.18f&&
      z.action.cool<=0&&m.leap<0&&m.dodge<=0&&z.slip.time<0&&z.stun<=0&&z.away<25){
    z.action={armed::motion::Reverse,0,.51f,.85f,diff<0};
   }
   // Limit pivots, including when a hunter overshoots the last noise.
   float maxTurn=(d<3.2f&&!free_?6.5f:4.4f)*dt;
   z.yaw+=clamp(diff*(1-exp(-dt*(d<3.2f&&!free_?9:6))),-maxTurn,maxTurn);
  }
  float angular=armed::man::round_(z.yaw-previous)/mx(.001f,dt);
  z.pivot=mix(z.pivot,angular,1-exp(-dt*10));
  z.bank=mix(z.bank,clamp(z.going*z.pivot*.017f,-.22f,.22f),1-exp(-dt*8));
  z.weightShift=mix(z.weightShift,clamp((pace-z.going)*.027f,-.080f,.10f),1-exp(-dt*9));
  bool jumper=m.charging||(!m.heavy&&temperOf(z)==Interceptor&&rules::now.hard!=rules::Story);
  if(!chaseRun&&m.on&&jumper&&m.since<.78f&&m.leap<0&&m.leapRest<=0&&m.mood==Hunt&&m.friendId<0&&!m.stalk&&z.s==Chase&&z.crawl<=0&&z.stun<=0&&z.swim<.1f&&z.slip.time<0&&d>3.3f&&d<6.4f&&absf(rise)<1.1f&&z.going>4.2f&&z.room>.55f&&lastLeap<=0&&(sin(z.yaw)*to.x-cos(z.yaw)*to.z)>.86f*d){
   m.leap=0;m.struck=false;lastLeap=rules::now.hard==rules::Story?5.5f:rules::now.hard==rules::Nightmare?1.6f:3.f;if(speak)speak(1,z,1.25f);}
  // Within arm's reach they strike.
  float extra=z.body==Tall?.22f:z.body==Brute?.12f:0.f;
  bool near__=!free_&&d<(z.crawl>0?1.25f:1.45f+extra)&&absf(rise)<1.5f;z.grab+=((!free_&&absf(rise)<2.4f?(1-sm(1.6f,3.15f,d))*z.room:0.f)-z.grab)*(1-exp(-dt*5));
  if(m.friendId<0&&m.leap<0&&m.land<.17f&&z.s!=Swipe&&near__&&z.t>.35f&&biting<(z.mind.on?7:5)&&z.stun<=0&&
   (!z.mind.on||(z.mind.warning>=(z.body==Brute?1.25f:.92f)&&z.mind.prone<=0&&z.mind.rise<=0&&
    (sin(z.yaw)*to.x-cos(z.yaw)*to.z)>.60f*d))){z.s=Swipe;z.t=0;z.hitDone=false;
    m.swipeDir=unit(to);m.carry=chaseRun?mn(5.6f,z.going):0;biting++;if(speak)speak(1,z,.9f);}
  if(z.s==Swipe){if(z.t>.34f&&!z.hitDone){z.hitDone=true;if(d<1.65f+extra&&absf(rise)<1.6f&&z.mind.friendId<0&&bite&&z.stun<=0&&(!z.mind.on||
     (sin(z.yaw)*to.x-cos(z.yaw)*to.z)>.55f*d)){
     bite(any(5,8.5f)*strikeScale(z.body),z.p);
     if(!other&&z.mind.on&&holdPlayer)holdPlayer(z);
    }}if(z.t>.88f){z.s=Chase;z.t=any(-.12f,.22f);}}
  z.call-=dt;if(z.call<0){z.call=any(3.5f,11)*(free_?2.6f:1);if(speak)speak(0,z,free_?.6f:1);}
 }
 if(n&&zed[list[0]].mind.on){spacing(list,n,dt);
  // The feet answer to where the body really went, not to where it wished to go.
  for(int a=0;a<n;a++){auto&z=zed[list[a]];if(z.mind.frozen)continue;V3 w=started[list[a]];float gone=len(z.p.x-w.x,z.p.z-w.z)/mx(dt,1e-4f);z.going+=(gone-z.going)*(1-exp(-dt*9));}}
}
// ---- One frame of moving ---------------------------------------------------------------
// Without a leg it does not stop. It lies down, reaches, and pulls itself along.
static void creep(Zed&z,float dt){
 const float s=z.tall;z.crawlFor+=dt;float v=z.going,f=v>.04f?clamp(v/(.62f*s),.5f,2.2f):0;z.phase+=f*dt;z.phase-=fl(z.phase);float pull=(float)sin(TAU*z.phase);Q R=armed::man::yawQ(z.yaw);V3 ahead=R.turn({0,0,1}),hip=z.p-ahead*(.45f*s),sh=z.p+ahead*(.12f*s);hip.y=floorOf(hip.x,hip.z,z.p.y)+.12f*s;sh.y=floorOf(sh.x,sh.z,z.p.y)+(.25f+.03f*absf(pull))*s;
 V3 y=unit(sh-hip),f_=unit(V3{0,-1,0}-y*dot(y,V3{0,-1,0}));Q body=armed::man::fromAxes(cross(y,f_),y,f_),q[bonesN];float k_=1-exp(-dt*(z.crawlFor<.7f?7.f:16.f));Q up_=R*armed::man::nod(.10f)*spin({0,1,0},z.crook*.6f+.18f*(float)sin(z.age*1.9f))*spin({0,0,1},z.tilt*2.f+.15f*(float)sin(z.age*3.1f));
 for(int b=0;b<bonesN;b++)q[b]=body;q[Hips]=body*spin({0,0,1},.14f*pull);q[Spine]=body*spin({0,0,1},.05f*pull);q[Chest]=body*spin({0,0,1},-.10f*pull);q[Neck]=near_(body,up_,.45f);q[Head]=near_(body,up_,.88f);q[LClav]=q[RClav]=q[Chest];
 for(int k=0;k<2;k++){int t=k?RThigh:LThigh;float g=k?-1.f:1.f;q[t]=body*spin({0,0,1},g*(.10f+.06f*pull))*spin({1,0,0},.10f);q[t+1]=q[t]*spin({1,0,0},.20f+.12f*g*pull);q[t+2]=q[t+1]*spin({1,0,0},.8f);q[t+3]=q[t+2];}
 Pose was=z.b[Hips];z.b[Hips]={lerp(was.p,hip,mn(1,k_*1.5f)),near_(was.q,q[Hips],k_)};for(int b=1;b<bonesN;b++){int a=parent[b];V3 here=z.b[a].at((z.J[b]-z.J[a])*s);bool arm_=b==LUp||b==RUp;if(arm_){bool r=b==RUp;float g=r?-1.f:1.f,ph=z.phase+(r?.5f:0);ph-=fl(ph);float out=ph<.62f?1-ph/.62f:sm(0,1,(ph-.62f)/.38f),lift=ph<.62f?0:(float)sin(PI*(ph-.62f)/.38f);V3 to=z.p+ahead*((.16f+.60f*out)*s)+R.turn({g*(.24f+.05f*lift)*s,0,0});to.y=floorOf(to.x,to.z,z.p.y)+(.045f+.17f*lift)*s;auto L=armed::man::reach(here,to,R.turn({g*.8f,.8f,-.2f}),z.J[b]*s,z.J[b+1]*s,z.J[b+2]*s,{0,0,-.02f});
   z.b[b]={here,near_(z.b[b].q,L.upper,k_)};z.b[b+1]={z.b[b].at((z.J[b+1]-z.J[b])*s),near_(z.b[b+1].q,L.lower,k_)};z.b[b+2]={z.b[b+1].at((z.J[b+2]-z.J[b+1])*s),near_(z.b[b+2].q,L.lower,k_)};b+=2;continue;}
  z.b[b]={here,near_(z.b[b].q,q[b],k_)};}}
// Build the recovery in joint space. Blend rotations and rebuild the chain
// from the pelvis so the upper body never stretches independently of the legs.
static void catchFall(Zed&z,Q R){
 const auto&q=z.slip;if(q.weight<=0)return;
 float k=q.weight,s=z.tall,sg=q.side;
 auto&b=z.b;
 if(!q.down){
  // A late toe catch. One arm goes out to balance, the other goes forward.
  float caught=z.action.take==armed::motion::Catch&&armed::motion::available?sm(25,13,z.away):0;
  float dip=.52f-.29f*caught+.21f*sm(1.78f,2.14f,(z.J[Head].y+.2f*z.sh.head)*s);
  Q tip=R*spin({1,0,0},dip*k)*spin({0,0,1},sg*.20f*k)*R.back();
  for(int i=Spine;i<=RHand;i++){
   b[i].q=tip*b[i].q;
   if(i==LUp||i==RUp||i==LFore||i==RFore){
    float side=i<=LHand?1:-1;
    V3 out=R.turn(unit({.62f*side,.08f,side==sg?.93f:.34f}));
    b[i].q=near_(b[i].q,armed::man::arc(b[i].q.turn({side,0,0}),out)*b[i].q,k*.85f);
   }
   int a=parent[i];b[i].p=b[a].at((z.J[i]-z.J[a])*s);
  }
  return;
 }
 float t=q.time/q.span;
 float rise=sm(.51f,.94f,t);
 b[Hips].p=lerp(b[Hips].p,z.p+R.turn({.048f*sg,.407f+.088f*rise,.02f})*s,k);
 auto bendTo=[&](int i,float pitch,float twist=0.f){
  b[i].q=near_(b[i].q,R*spin({1,0,0},pitch)*spin({0,1,0},twist),k);
 };
 // A long-legged runner must fold deeper to put its palms on the ground.
 float fold=sm(1.76f,2.12f,(z.J[Head].y+.20f*z.sh.head)*s)*(1-rise);
 bendTo(Hips,.24f+.16f*fold);bendTo(Spine,1.15f+.24f*fold-.38f*rise);
 bendTo(Chest,1.32f+.18f*fold-.55f*rise,.16f*sg);bendTo(Neck,.84f+.14f*fold);bendTo(Head,.7f-.4f*rise);
 for(int side=0;side<2;side++){
  int h=side?RThigh:LThigh;
  bool lead=(side?-1:1)==sg;
  bendTo(h,lead?-.98f-.42f*rise-.14f*fold:-.63f-.17f*fold);
  bendTo(h+1,lead?1.27f-.94f*rise+.13f*fold:1.53f);
  bendTo(h+2,lead?.66f-.61f*rise:1.04f);bendTo(h+3,.24f);
  bendTo(side?RClav:LClav,1.20f-.42f*rise);
 }
 for(int i=1;i<bonesN;i++){
  int a=parent[i];b[i].p=b[a].at((z.J[i]-z.J[a])*s);
  if(i!=LUp&&i!=RUp)continue;
  float side=i==LUp?1:-1;
  V3 point=z.p+R.turn({side*.33f,0,(.64f+side*sg*.082f)*s});
  point.y=clamp(floorOf(point.x,point.z,z.p.y),z.p.y-.13f,z.p.y+.16f)+.055f;
  auto arm=armed::man::reach(b[i].p,point,R.turn({side,.1f,-.55f}),
    z.J[i]*s,z.J[i+1]*s,z.J[i+2]*s,{0,0,-.02f});
  b[i].q=near_(b[i].q,arm.upper,k);b[i+1].q=near_(b[i+1].q,arm.lower,k);
  b[i+2].q=near_(b[i+2].q,arm.lower,k);
 }
 float low=0;for(int i=1;i<bonesN;i++)low=mn(low,b[i].p.y-z.p.y-.025f);
 if(low<0)for(auto&joint:b)joint.p.y-=low;
}
static float attackDrive(float t){
#ifdef VEYRA_BLOOD
 return vport::checked(veyra_attack(t));
#else
 return sm(.15f,.34f,t)-sm(.39f,.82f,t)-.55f*(sm(0,.14f,t)-sm(.14f,.26f,t));
#endif
}
static void expression(Zed&z,float dt){
 if(!human||z.away>7)return;
 auto&m=z.mind;float seed=float(z.tint&127)/127.f;
 float howl=m.mood==Call?1.f:m.leap>=0?sm(.0f,.32f,m.leap):0.f;
 float open=z.s==Swipe?sm(.04f,.24f,z.t)*sm(.77f,.40f,z.t):0;
 float alert=m.mood==Hunt||!m.on?1.f:.27f;
 float jaw=.018f+.048f*seed+.019f*sinf(z.age*(2.8f+seed)+seed*28.f);
 // Let the snarl lead the reaching hand by a step. The strike takes
 // over as the runner brakes. Leave allies and idle walkers alone.
 float rush=m.on&&m.sees&&m.friendId<0&&m.mood==Hunt&&z.s==Chase?
    sm(2.3f,5.1f,z.going)*sm(6.6f,2.1f,z.away)*(1-z.swim)*(1-z.slip.weight):0;
 float effort=mx(mx(howl,open),rush*(.70f+.30f*seed)),attack=mx(effort,clamp(z.stun*3));
 // A short compression on impact, then the mouth catches up. Use local
 // time and tint so nearby runners never share one expression cycle.
 float side=(z.tint&256)?1.f:-1.f;
 float hit=clamp(z.kick.power*2.f)*sm(.19f,.045f,z.kick.age);
 float cycle=z.age*(.20f+.13f*seed)+float((z.tint>>10)&255)/256.f;
 float tick=(cycle-fl(cycle))/(.20f+.13f*seed);
 float twitch=sm(.0f,.058f,tick)*sm(.208f,.066f,tick);
 float draw=z.s==Swipe?sm(.0f,.09f,z.t)*sm(.32f,.12f,z.t):0;
 float tense=clamp(alert*(.5f+.5f*sinf(z.age*(4.3f+seed)+seed*39.f)));
 float k=z.fresh?1.f:1-expf(-dt*26.f);
 float close=sm(6.6f,2.4f,z.away);
 z.squint=mix(z.squint,clamp(.11f+.18f*tense+.59f*draw+.71f*twitch+.89f*hit-.17f*howl)*close,k);
 z.curl=mix(z.curl,side*(.18f+.38f*tense+.41f*attack)*close,k);
 z.flare=mix(z.flare,clamp(.24f*tense+.82f*effort+.5f*draw)*close,k);
 z.clench=mix(z.clench,clamp(.20f*tense+.81f*draw+.92f*hit)*close,k);
 // The lower jaw trails the initial snarl, catches on impact, and
 // rebounds once. These curves use pose time, never the combat RNG.
 float release=clamp(z.kick.power*1.6f)*sm(.05f,.145f,z.kick.age)*sm(.36f,.15f,z.kick.age);
 float drag=sm(.016f,.11f,z.t)*(z.s==Swipe?1.f:0.f);
 float gape=(jaw+.026f*tense)*alert+(.217f+.054f*seed)*attack*(1.f-.13f*draw*drag);
 z.jaw=mix(z.jaw,(gape*(1.f-.66f*hit)+.059f*release)*close,k);
 z.snarl=mix(z.snarl,(.19f*alert+.23f*tense+.58f*attack+.15f*draw)*close,k);
 z.scowl=mix(z.scowl,(.41f+seed*.29f+.28f*effort)*close,k);
}
#include "performance.h"
#include "arms.h"
static void pose(Zed&z,float dt,bool remote=false){
 if(z.mind.frozen&&!z.fresh)return;
 if(!remote)chooseTake(z,dt);
 expression(z,dt);
 if(z.crawl>0){z.arms.valid=false;creep(z,dt);return;}auto&P=z;float v=z.going/z.tall;
 if(z.mind.on){
  float turn=absf(z.pivot);
  z.mind.turnStep=mix(z.mind.turnStep,clamp(turn*.24f,0,.78f),mn(1,dt*13));
  v=mx(v,z.mind.turnStep*(1-sm(0,.9f,v)));
 }
 const float fit=v*z.bias;static Still_ A,B_;int g=Shuffle;while(g<Sprint-1&&fit>clips[g+1].speed())g++;auto&c0=clips[g];auto&c1=clips[g+1];float t=clamp((fit-c0.speed())/(c1.speed()-c0.speed())),pair=mix(size(c0.v)*c0.time,size(c1.v)*c1.time,t)*P.leg;
 int gait=gaitOf(z);
 const float tempos[]={1.02f,.98f,1.05f,.96f,1.01f};
 float intensity=sm(1.6f,4.2f,v)*(1-z.swim);
 float rate=mix(1,tempos[gait],intensity);
 rate*=1+(.045f+.05f*float(z.tint>>5&7)/7)*sinf(TAU*z.phase+float(z.tint&7))*intensity;
 float before=z.phase;z.phase+=dt*mn(gait==3?1.78f:2.38f,v*rate/mx(.4f,pair));z.phase-=fl(z.phase);if(z.phase<before-.5f){z.kindWas=z.kind;z.kind=int(dice.next()*3.999f);}
 at(c0,z.kind,z.phase,A);at(c1,z.kind,z.phase,B_);mix_(A,B_,t);if(z.kindWas!=z.kind&&z.phase<.22f){static Still_ C;at(c0,z.kindWas,z.phase,C);at(c1,z.kindWas,z.phase,B_);mix_(C,B_,t);float w=z.phase/.22f;mix_(A,C,1-w*w*(3-2*w));} // one take of the step runs into the next
 float move=sm(.12f,.55f,v);if(move<1){at(clips[Sway],0,z.age*.14f+z.crook,B_);mix_(A,B_,1-move);}
 float actionWeight=layerTake(z,A,v);
 // Rest with a slack asymmetric guard. Reach only near a real target.
 if(move<1&&z.mind.on&&z.s!=Swipe){
  float idle=(1-move)*(1-z.grab)*(1-actionWeight);
  for(int k=0;k<2;k++){
   int u=k?RUp:LUp;float side=k?-1.f:1.f,lead=(z.tint&1)==unsigned(k)?.39f:.05f;
   for(int j=u;j<=u+2;j++){
    V3 line={side,0,0},dir=unit({side*(z.mind.heavy?.34f:.16f),-1,(j==u?-.16f:.14f)+lead+.08f*sinf(z.age*2+k)});
    A.q[j]=near_(A.q[j],armed::man::arc(A.q[j].turn(line),dir)*A.q[j],idle*.94f);
   }
  }
 }
 // Let the recorded run drive both legs and arms. A sprint leads with the
 // opposite arm. Preserve its elbow bend and the timing of the foot strike.
 // They do not run like athletes. They throw themselves at a sound and the legs
 // try to keep up: chest far ahead of the hips, arms that reach, trail or fly,
 // a head that never settles, and no two strides quite the same.
 float sprint=sm(2.0f,4.6f,v)*(1-z.swim),frenzy=sm(4.2f,7.4f,v)*(1-z.swim);
 unsigned way=hash1(z.tint^0x51f3u);int hands=int(way%10);float own=float(way>>8&255)/255,own2=float(way>>16&255)/255,beat=TAU*z.phase;
 float counter=clamp((A.q[RThigh].turn({0,-1,0}).z-A.q[LThigh].turn({0,-1,0}).z)*.98f,-1,1);
 // Two slow drifts that never line up with the feet.
 float roll_=(.55f*sinf(beat+own*6)+.45f*sinf(z.age*(2.3f+own)+own2*9)),yaw_=(.6f*sinf(beat+1.2f+own2*2)+.4f*sinf(z.age*(1.7f+own2)+own*7));
 if(sprint>.001f){
  float heavy=gait==3?1.f:0.f,loose=(human?.24f+.34f*own:.55f+.75f*own)*(1-.45f*heavy);
  Q torso=spin({0,1,0},(-counter*.17f+yaw_*.13f*loose)*sprint)*spin({0,0,1},roll_*.105f*loose*sprint);
  A.q[Spine]=near_(Q(),torso,.45f)*A.q[Spine];A.q[Chest]=torso*A.q[Chest];
  A.hip.y-=(.020f+.030f*own2)*sprint;A.hip.x+=.018f*roll_*sprint;
  for(int k=0;k<2;k++){
   int u=k?RUp:LUp;float side=k?-1.f:1.f,mine=float(way>>(k?20:4)&15)/15,swing=counter*side,slow=sinf(z.age*(3.1f+1.7f*mine)+mine*11+k*2.f),lag=sinf(beat+(k?PI:0)-.9f-mine);
   V3 upper,fore;float hold;
   bool reaches=hands<3||(hands<6&&(hands&1)==k); // both, or only one of them
   // Seven people do not run alike. Some reach with both arms, or with one; some
   // run hard, as they did in life; some let the arms trail, hold a wound, or
   // snatch at the air with one hand and then the other as the feet come down.
   int style=human?int(way>>12)%7:-1;bool first_=((way>>9)&1)==unsigned(k);float grip=.52f;
   if(style>=2){
    V3 pumpU=unit({side*(.20f+.08f*mine),-cosf(swing*.95f-.12f),sinf(swing*.95f-.12f)}),pumpF=unit({-side*(.06f+.10f*mine),-.30f+.34f*swing,.86f+.18f*swing});
    if(style==2||(style==4&&!first_)){upper=pumpU;fore=pumpF;hold=.62f;grip=1;}
    else if(style==3){upper=unit({side*(.24f+.05f*slow),-.92f,-.34f+.16f*lag});fore=unit({side*(.10f+.06f*slow),-.84f,-.06f+.30f*lag});hold=.60f;grip=1;}
    else if(style==4){upper=unit({side*.16f,-.94f,.20f+.05f*lag});fore=unit({-side*(.46f+.05f*slow),-.10f+.06f*lag,.80f});hold=.62f;grip=1;}
    else if(style==5){float g_=.5f+.42f*sinf(beat+(k?PI:0)+.5f*mine);upper=unit(lerp(pumpU,V3{side*(.16f+.10f*mine),-.06f+.26f*(own2-.5f),1.f},g_));fore=unit(lerp(pumpF,V3{side*.02f,.10f+.10f*slow,1.f},g_));hold=.66f;grip=1;}
    else{float back=.35f+.55f*mine;upper=unit({side*(.42f+.20f*slow),-.80f+.24f*absf(lag),-.18f*back+.90f*(swing*.6f+lag*.4f)});fore=unit({side*(.22f+.22f*slow-.20f*lag),-.62f+.42f*lag,.42f+.80f*(lag*.6f+swing*.4f)});hold=.50f;grip=.9f;}
   }else if(human?style==0||first_:reaches){ // out in front, higher and lower with every stride, fingers first
    float up_=.02f+.26f*slow+.20f*lag-.12f*heavy+(human?.34f*(own2-.5f):0);upper=unit({side*(.20f+.16f*mine),up_-.10f,1.f});fore=unit({side*(.02f-.16f*mine),up_+.12f+.22f*lag,1.f});hold=.60f+.24f*frenzy;
   }else if(hands<9){ // flung: the whole arm late, swinging from the shoulder like something tied on
    float back=.35f+.55f*mine;upper=unit({side*(.50f+.34f*slow),-.74f+.34f*absf(lag),-.18f*back+1.05f*(swing*.55f+lag*.45f)});fore=unit({side*(.34f+.42f*slow-.35f*lag),-.60f+.58f*lag,.34f+.95f*(lag*.7f+swing*.3f)});hold=.46f+.20f*frenzy;
   }else{upper=unit({side*.26f,-cosf(swing*.8f-.1f),sinf(swing*.8f-.1f)});fore=unit({-side*.05f,-.42f+.3f*lag,.85f+.3f*swing});hold=.40f;}
   for(int i=u;i<=u+2;i++)A.q[i]=near_(A.q[i],armed::man::arc(A.q[i].turn({side,0,0}),i==u?upper:fore)*A.q[i],hold*sprint*z.room*(1-.48f*sm(14,5,z.away))*(human?mx(grip,style==0||style==1?.74f:0.f):1.f));
   // Longer, wilder legs at full stretch: the thigh drives through, the shin whips.
   int h=k?RThigh:LThigh;V3 thigh=A.q[h].turn({0,-1,0});float fwd=clamp(thigh.z*1.4f,-1,1);
   float drive=frenzy*(1-.6f*heavy)*(.13f*fwd+.05f*(mine-.5f))*(human?.5f:1.f);A.q[h]=spin({1,0,0},-drive)*A.q[h];A.q[h+1]=spin({1,0,0},drive*(fwd>0?-.35f:.85f))*A.q[h+1];
   A.q[h]=spin({0,0,1},side*(.030f+.045f*mine)*sprint)*A.q[h]; // feet land wide, never on one line
  }
 }
 const float leans[]={.34f,.38f,.50f,.27f,.43f}; // from the ankles: chest over and past the feet
 // Weight shifts lead the feet on acceleration. Arms lag a turn by
 // different amounts, with the outside shoulder swinging farther forward.
 float upright=(1-z.swim)*(1-z.slip.weight)*(1-z.grab);
 Q bank=spin({0,0,1},z.bank*upright)*armed::man::nod(-z.weightShift*upright);
 A.q[Spine]=near_(Q(),bank,.47f)*A.q[Spine];
 for(int b:{(int)Chest,(int)LClav,(int)RClav,LUp+0,RUp+0,LFore+0,RFore+0})A.q[b]=bank*A.q[b];
 // The whole of him falls forward from the ankles and the legs keep catching it.
 if(sprint>.001f){Q tip=armed::man::nod(-(.13f*sprint+(.13f+.10f*own)*frenzy)*upright*(human?.62f:1.f));for(int b=Hips;b<=RHand;b++)if(b!=Head&&b!=Neck)A.q[b]=tip*A.q[b];Q half=armed::man::nod(-(.05f*sprint+.07f*frenzy)*upright);A.q[LThigh]=half*A.q[LThigh];A.q[RThigh]=half*A.q[RThigh];A.q[LCalf]=half*A.q[LCalf];A.q[RCalf]=half*A.q[RCalf];}
 for(int u:{LUp+0,RUp+0}){
  Q lag=spin({0,1,0},z.pivot*upright*(u==LUp?.032f:.041f));
  A.q[u]=lag*A.q[u];A.q[u+1]=lag*A.q[u+1];
 }
 V3 f=z.flinch.at();Q bend=armed::man::nod(-mix(z.lean,leans[gait]*(human?.80f+.42f*own2:1.f)+z.lean*.45f,sprint)-(z.s==Climb?.35f:0)+f.x)*spin({0,0,1},z.tilt*(1-.35f*sprint)+f.z)*spin({0,1,0},z.crook*.35f+f.y);for(int b:{(int)Chest,(int)LClav,(int)LUp,(int)LFore,(int)LHand,(int)RClav,(int)RUp,(int)RFore,(int)RHand})A.q[b]=bend*A.q[b];A.q[Spine]=near_(Q(),bend,.5f)*A.q[Spine];
 Q R=armed::man::yawQ(z.yaw);V3 look=R.back().turn((z.mind.on&&!z.mind.sees?z.mind.look:V3{player.x,eyeHeight-.12f,player.z})-(z.p+V3{0,1.55f*z.tall,0}));look=unit(look);look.z=mx(look.z,.25f);Q gaze=armed::man::along(look,V3{1,0,0});Q loll=spin({0,0,1},z.tilt*1.28f+.034f*(float)sin(z.age*2.1f+z.crook*9));
 A.q[Head]=near_(bend*A.q[Head],gaze*loll*spin({0,0,1},(.13f*roll_-.10f*yaw_)*sprint)*spin({1,0,0},(.05f*sinf(beat*2+own*5)-.07f)*sprint),.72f-.16f*sprint);A.q[Neck]=near_(bend*A.q[Neck],A.q[Head],.45f);
 if(z.limp>0){A.q[LCalf]=near_(A.q[LCalf],A.q[LThigh],z.limp*(1-.90f*sprint));A.hip.y-=.02f*z.limp;}
 z.swim+=((waterAt(z.p.x,z.p.z)-z.p.y>1.15f?1.f:0.f)-z.swim)*(1-exp(-dt*4));if(z.swim>.02f){for(int s=0;s<2;s++){int u=s?RUp:LUp;float a=z.age*4.2f+s*PI+z.crook*5;V3 side_{s?-1.f:1.f,0,0},o=unit({s?-.45f:.45f,.25f+.55f*(float)sin(a),.75f+.3f*(float)cos(a)});A.q[u]=near_(A.q[u],armed::man::arc(A.q[u].turn(side_),o)*A.q[u],z.swim);A.q[u+1]=near_(A.q[u+1],armed::man::arc(A.q[u+1].turn(side_),unit(o+V3{0,-.35f,.4f}))*A.q[u+1],z.swim);}}
 // No room to reach: the arms fold and the hands come up against whoever is in front.
 if(z.room<.99f&&z.s!=Swipe&&z.s!=Climb){float shut=(1-z.room)*(1-z.swim)*.93f;for(int k=0;k<2;k++){int u=k?RUp:LUp;float side=k?-1.f:1.f,m_=.5f+.5f*sinf(z.age*(2.6f+z.crook)+k*2.4f+z.crook*20);
  V3 upper=unit({side*(.20f+.10f*m_),-1.f,-.10f+.16f*m_}),fore=unit({-side*(.10f+.18f*m_),.62f+.30f*m_,.52f-.16f*m_});
  A.q[u]=near_(A.q[u],armed::man::arc(A.q[u].turn({side,0,0}),upper)*A.q[u],shut);A.q[u+1]=near_(A.q[u+1],armed::man::arc(A.q[u+1].turn({side,0,0}),fore)*A.q[u+1],shut);A.q[u+2]=near_(A.q[u+2],A.q[u+1],.7f*shut);}}
 // Held up behind somebody they do not wait: the chest goes into the back in
 // front, in heaves that never fall together, and the shoulders work for a gap.
 if(z.room<.99f&&z.s!=Swipe&&z.s!=Climb&&z.mind.mood==Hunt){float w=(1-z.room)*(1-z.swim),t=z.age*(1.5f+.9f*absf(z.crook)*4)+z.crook*31,h=mx(0,sinf(t))*mx(0,sinf(t*.37f+z.crook*17)*.5f+.7f);
  Q heave=armed::man::nod(-(.07f+.21f*h)*w)*spin({0,1,0},.24f*w*sinf(t*.71f+z.crook*9))*spin({0,0,1},.09f*w*sinf(t*1.13f));
  A.q[Spine]=near_(Q(),heave,.55f)*A.q[Spine];for(int b:{(int)Chest,(int)LClav,(int)LUp,(int)LFore,(int)LHand,(int)RClav,(int)RUp,(int)RFore,(int)RHand})A.q[b]=heave*A.q[b];}
 // Throwing itself aside: the hips drop, the chest goes over the way it is going.
 if(z.mind.dodge>0&&z.crawl<=0){float w=sm(0,.12f,z.mind.dodge)*(1-z.swim),lean=dot(z.mind.aside,V3{-cosf(z.yaw),0,-sinf(z.yaw)});Q over=spin({0,0,1},-.42f*lean*w)*armed::man::nod(-.30f*w);A.hip.y-=.13f*w;
  A.q[Spine]=near_(Q(),over,.6f)*A.q[Spine];for(int b:{(int)Chest,(int)LClav,(int)LUp,(int)LFore,(int)LHand,(int)RClav,(int)RUp,(int)RFore,(int)RHand,(int)Neck})A.q[b]=over*A.q[b];}
 // Each pursuer carries a distinct silhouette before the strike. Load
 // one shoulder, let the head lead, and carry the wrist across the body.
 float attack=z.s==Swipe?attackDrive(z.t):0.f;
 float load_=mx(0,-attack)*1.8f,drive=mx(0,attack);
 float lead=(z.tint&2)?-1.f:1.f;
 float gather=0,flight=0;
 float settle=sm(.32f,.225f,z.mind.land)*sm(0,.225f,z.mind.land);
 if(z.mind.leap>=0){
  float t=z.mind.leap;
  gather=sm(0,.28f,t)*sm(.43f,.30f,t);
  float u=(t-.36f)/z.mind.airTime;
  flight=sm(-.08f,.22f,u)*sm(1.05f,.73f,u);
 }
 if(z.mind.on&&z.mind.mood==Hunt&&z.mind.friendId<0&&z.away<26&&z.s!=Climb){
  auto role=temperOf(z);
  float near=sm(26,12,z.away)*(1-z.swim)*(1-z.slip.weight);
  float hitch=role==Drifter?sm(.55f,.98f,sinf(z.age*4.7f+own*13)*.7f+sinf(z.age*8.1f)*.3f):0;
  float roll=role==Flanker?z.mind.flank*.13f:role==Drifter?lead*(.13f+.13f*hitch):lead*.034f;
  float arch=role==Rusher?.14f:role==Interceptor?.20f:role==Stalker?.05f:.09f;
  // The last planted step loads one shoulder. Counter-rotate the neck
  // to keep the gaze on the target, then let the ribs lead the hand.
  float closing=sm(7.f,2.f,z.away)*sm(1.6f,4.f,v)*(1-gather)*(1-flight);
  // Load the leading shoulder when the opposite thigh drives forward.
  // The second half-step catches the falling torso. Use the actual thigh
  // separation so this stays in phase across all recorded gait blends.
  float plant=closing*sm(-.55f,.86f,lead*counter);
  float rush=closing*near*z.room*(1-actionWeight)*sm(.055f,.25f,z.kick.age);
  if(rush>.001f&&z.s==Chase&&z.mind.sees){
   float stroke=counter*lead;
   float dip=.12f+.15f*absf(stroke);
   Q lurch=spin({0,0,1},lead*(.065f+.09f*stroke)*rush)*spin({1,0,0},dip*rush);
   A.q[Spine]=near_(Q(),lurch,.72f)*A.q[Spine];
   A.q[Chest]=lurch*A.q[Chest];
   A.q[Neck]=spin({1,0,0},.21f*rush)*A.q[Neck];
   A.q[Head]=near_(A.q[Head],gaze*spin({0,0,1},-lead*.13f),rush*.63f);
   // Throw the off elbow back, then fold it under the ribs on recovery.
   int u=lead>0?RUp:LUp;
   V3 line{-lead,0,0};
   V3 elbow=unit({-lead*(.39f+.18f*own),-.68f,-.43f-.61f*stroke});
   V3 wrist=unit({lead*.16f,-.23f-.40f*stroke,.83f-.23f*stroke});
   for(int i=u;i<=u+2;i++)
    A.q[i]=near_(A.q[i],armed::man::arc(A.q[i].turn(line),i==u?elbow:wrist)*A.q[i],rush*.88f);
  }
  float coil=lead*closing*(.10f+.09f*own2)+lead*.12f*plant;
  float tuck=near*(arch+.095f*plant+.26f*gather+.18f*flight+.23f*settle+.23f*drive-.11f*load_+.15f*hitch);
  Q chest=spin({0,1,0},near*(lead*(.30f*load_-.32f*drive)+coil*(1-drive)))*
          spin({0,0,1},(roll+.08f*lead*attack)*near)*spin({1,0,0},tuck);
  A.q[Spine]=near_(Q(),chest,.62f)*A.q[Spine];
  for(int i:{int(Chest),int(LClav),int(RClav)})A.q[i]=chest*A.q[i];
  A.q[Neck]=near_(Q(),chest,.44f)*A.q[Neck];
  A.q[Head]=spin({0,1,0},-.36f*coil*near)*spin({0,0,1},near*(roll*.55f-lead*.11f*attack))*
            spin({1,0,0},near*(.075f-.19f*drive+.18f*hitch))*A.q[Head];
  // Flex both knees on the plant, then let the trailing shin fold back.
  for(int i:{int(LThigh),int(RThigh)}){
   float trail=(i==LThigh)==(lead>0)?1.f:0.f;
   float loaded=gather*(1-.60f*actionWeight)+.88f*settle;
   A.q[i]=spin({1,0,0},-.48f*loaded+flight*(trail*.49f-.28f))*A.q[i];
   A.q[i+1]=spin({1,0,0},.57f*loaded+flight*(.31f+.64f*trail))*A.q[i+1];
  }
 }
 float reachIn=z.s==Swipe?sm(0,.15f,z.t)*sm(.83f,.50f,z.t):0;
 // Start one arm reaching on approach. The second hand follows the strike.
 float closing=z.s==Chase&&z.mind.on&&z.mind.sees&&z.mind.mood==Hunt&&
    z.mind.friendId<0&&z.mind.leap<0&&z.slip.weight==0&&z.stun<=0?
    sm(4.6f,1.8f,z.away)*sm(1.4f,3.8f,v)*z.room*(1-z.swim):0.f;
 float grasp=sm(-.58f,.78f,lead*counter);
 float guard=mx(z.grab*.41f,closing*(.38f+.45f*grasp));
 float want=mx(guard,mx(reachIn,mx(gather*.46f,flight)));
 want*=1-.93f*sm(-.021f,.054f,z.kick.age)*sm(.32f,.12f,z.kick.age)*clamp(z.kick.power*1.5f);
 if(want>.01f||z.s==Climb){
  V3 target=targetAt(z.p);target.y=clamp(target.y+1.47f,z.p.y+.75f,z.p.y+2.f);
  V3 aim_=R.back().turn(target-z.p)*(1/z.tall);
  for(int k=0;k<2;k++){
   int u=k?RUp:LUp;float side=k?-1.f:1.f;
   bool first=side==lead;
   float hit=first?drive:reachIn*sm(.26f,.50f,z.t)*sm(.76f,.52f,z.t);
   V3 sh=P.J[u]+V3{0,A.hip.y*P.leg-P.J[Hips].y,0};
   V3 d=unit(aim_-sh);
   float back=load_*(first?1.f:.26f)+gather;
   float swing=first?.34f:.15f;
   float hook=first?closing*grasp:0;
   V3 upper=unit(d+V3{side*(.42f+.45f*back-swing*hit),-.30f+.40f*hook+.54f*hit+.17f*flight-.37f*gather,-.99f*back});
   V3 fore=unit(d+V3{-side*(.14f+swing*hit),.39f+.36f*back-.55f*hit+.14f*flight,.20f});
   float amount=want*(first?1.f:.60f+.40f*hit);
   // The trailing hand starts under the ribs and uncurls after the lead.
   if(!first)amount*=1-.54f*reachIn*sm(.38f,.16f,z.t);
   // In a grapple, flex the elbow and reach around the shoulders.
   // Ease out with the attack so releasing the grip cannot snap the wrists.
   if(!first&&closing>0)amount*=1-.63f*closing;
   if(human&&z.s!=Climb&&z.away<1.17f){
    float close=sm(1.17f,.72f,z.away);
    upper=unit(lerp(upper,unit(V3{side*(.60f+.25f*hit),-.78f,.14f}),close));
    fore=unit(lerp(fore,unit(V3{side*.085f,.08f+.26f*hit,.94f}),close));
    amount=mx(amount,close*.98f*sm(.01f,.19f,want));
   }
   if(z.s==Climb){upper=unit(V3{side*.25f,.9f+.3f*sinf(z.age*8+k*3),.7f});fore=unit(V3{0,.35f,1});amount=1;}
   V3 side_{side,0,0};
   A.q[u]=near_(A.q[u],armed::man::arc(A.q[u].turn(side_),upper)*A.q[u],amount);
   A.q[u+1]=near_(A.q[u+1],armed::man::arc(A.q[u+1].turn(side_),fore)*A.q[u+1],amount);
   A.q[u+2]=near_(A.q[u+2],spin({1,0,0},.31f*hit-.19f*back)*A.q[u+1],amount);
  }
 }
 // Wrists stay firm, and a raised arm brings its shoulder along.
 for(int k=0;k<2;k++){int h=k?RHand:LHand,u=k?RUp:LUp,c=k?RClav:LClav;A.q[h]=near_(A.q[h],A.q[h-1], .34f-.19f*sprint);V3 side_{k?-1.f:1.f,0,0};Q lift_=armed::man::arc(A.q[Chest].turn(side_),A.q[u].turn(side_));A.q[c]=near_(A.q[Chest],lift_*A.q[Chest],.30f);}
 if(z.mind.knee>0){
  z.mind.knee=mx(0,z.mind.knee-dt);float drop_=sinf(PI*z.mind.knee*2);
  for(int b:{(int)LThigh,(int)RThigh}){
   float f=drop_*((b==LThigh)==z.leftKnee?1.12f:.61f);
   A.q[b]=spin({1,0,0},-f)*A.q[b];A.q[b+1]=spin({1,0,0},f)*A.q[b+1];
  }
 }
 // Transfer the blow from the contact side through the ribs, then
 // the head. Release the elbow and wrist on separate, later beats.
 if(z.kick.age<.43f){
  const auto& k=z.kick;V3 d=R.back().turn(k.dir);
  float t=k.age,side=k.side;
  bool low=k.bone>=LThigh,arm=k.bone>=LClav&&k.bone<=RHand;
  float power=k.power*(low?.56f:arm?.79f:1.f);
  float shock=sm(-.022f,.045f,t)*sm(.27f,.072f,t);
  float recover=sm(.105f,.23f,t)*sm(.43f,.24f,t);
  float rib=power*(shock-.31f*recover);
  // A low torso strike still carries the spine away from the shot.
  // The abdomen folds on the return, after the initial recoil.
  bool gut=k.bone==Hips||k.bone==Spine;
  float pitch=low?-.33f*rib:gut?power*(.32f*shock-.37f*recover):.42f*rib;
  Q jolt=spin({1,0,0},d.z*pitch)*spin({0,1,0},-side*d.z*.56f*rib)*
         spin({0,0,1},(-d.x*.49f+side*(low?-.40f:.14f))*rib);
  A.q[Spine]=near_(Q(),jolt,.71f)*A.q[Spine];
  A.q[Chest]=jolt*A.q[Chest];
  float trail=power*(sm(.021f,.096f,t)*sm(.31f,.12f,t)-.33f*recover);
  Q whip=spin({1,0,0},d.z*(.49f*trail-.15f*rib))*spin({0,1,0},-side*d.z*.34f*trail);
  A.q[Neck]=near_(jolt,whip,.45f)*A.q[Neck];
  A.q[Head]=whip*A.q[Head];
  for(int u:{int(LUp),int(RUp)}){
   float sign=u==LUp?1.f:-1.f;
   float same=clamp(side*sign);
   float release=mn(1.f,k.power*(.63f+same*(arm?.68f:.45f)));
   A.q[u-1]=jolt*A.q[u-1];
   V3 lateral{sign,0,0};
   for(int j=0;j<3;j++){
    float delay=.024f*j+.027f*(1-same);
    float weight=release*sm(delay-.022f,delay+.068f,t)*sm(.42f,.132f+delay,t);
    V3 line=unit({sign*(.16f+same*.46f+.17f*shock),-.94f+.39f*same*shock,
                  (j==0?-.28f:.71f)+d.z*same*.35f+d.x*sign*.20f});
    Q q=near_(Q(),jolt,.64f-.24f*j)*A.q[u+j];
    A.q[u+j]=near_(q,armed::man::arc(q.turn(lateral),line)*q,weight);
   }
  }
 }
 // Bones, from the hips out.
 float s=z.tall;z.b[Hips]={R.turn({A.hip.x*P.leg*s,0,A.hip.z*P.leg*s}),R*A.q[0]};for(int b=1;b<bonesN;b++){int a=parent[b];z.b[b]={z.b[a].p+z.b[a].q.turn((P.J[b]-P.J[a])*s),R*A.q[b]};}
 // The lower foot stands on the ground, or as far above it as the recording says.
 float low=1e9f;for(int k=0;k<2;k++){int f_=k?RFoot:LFoot;low=mn(low,mn(z.b[f_].p.y-P.sole*s,z.b[f_+1].p.y-P.toe*s));}
 // The root already follows a ballistic arc. Adding the capture's
 // foot clearance here made the same takeoff happen twice.
 float pelvis=-low+A.clear*P.leg*s;
 if(z.mind.leap>=0||settle>0){
  pelvis=mix(-low,.91f*P.leg*s,flight);
 }
 V3 lift{z.p.x,z.p.y+pelvis,z.p.z};for(auto&b:z.b)b.p=b.p+lift;
 // Close by, each foot finds its own ground.
 if(z.away<13&&z.lift>=0&&z.mind.leap<0&&z.swim<.3f){float dh[2],m=0;for(int k=0;k<2;k++){V3 q=z.b[k?RFoot:LFoot].p;dh[k]=clamp(floorOf(q.x,q.z,z.p.y)-z.p.y,-.42f,.42f);m=mn(m,dh[k]);}if(m<0)for(auto&b:z.b)b.p.y+=m;
  for(int k=0;k<2;k++){float e=dh[k]-m;if(e<.012f)continue;int h=k?RThigh:LThigh;V3 to=z.b[h+2].p+V3{0,e,0},fwd=R.turn({0,0,1});auto L=armed::man::reach(z.b[h].p,to,fwd,P.J[h]*s,P.J[h+1]*s,P.J[h+2]*s,{0,0,1});V3 d=L.end-z.b[h+2].p;z.b[h].q=L.upper;z.b[h+1]={L.mid,L.lower};z.b[h+2].p=L.end;z.b[h+3].p=z.b[h+3].p+d;}}
 followArms(z,R,lead,flight,dt);
 if(z.slip.weight>0)catchFall(z,R);
 if(z.mind.prone>0){
  float k=sm(0,1,z.mind.prone);V3 root=z.b[Hips].p;
  Q lay=R*spin({1,0,0},1.50f*k)*R.back();
  for(auto&b:z.b){b.p=root+lay.turn(b.p-root);b.p.y-=(root.y-z.p.y-.21f)*k;b.q=lay*b.q;}
 }
 if(z.mind.rise>0){float d=z.mind.rise*z.mind.rise*2.3f;for(auto&b:z.b)b.p.y-=d;}}
}
