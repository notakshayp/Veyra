#pragma once
// The crowd: who is where, what each one wants, and how they get at you.
#include "vary.h"
#include <chrono>
#include <algorithm>
namespace horde{
static int goreLevel=2;
static bool on=false;static RNG dice{0x7a3d};static float any(float a,float b){return a+(b-a)*dice.next();}
enum Mood{Gone,Chase,Climb,Swipe,Falling,Lying,Piece};
// What it knows, for those who are not simply after you: see raid/mind.h.
enum Will{Rest,Listen,Hunt,Call};struct Mind{bool on=false,sees=true,roams=false,caller=false;Will mood=Rest;float burn=0,wake=0,t=0,since=99,want=0,face=0,rise=0;int den=-1;
 bool heavy=false,sleeper=false,relay=false,charging=false,ambush=false;
 V3 checkpoint,divert;float checkIn=.91f,avoid=0,turnStep=0,knee=0,memory=48,burst=0,warning=-1,flank=0,prone=0;V3 heard,home,goal,look;};
struct Cut_{int from,to;};
struct Wound{V3 at;float r;};
struct Misstep{
 float travel=0,next=0,time=-1,span=0,weight=0,side=1;
 unsigned times=0;bool down=false;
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
 return roll<8?Brute:roll<21?Tall:roll<39?Stout:Regular;
}
static float strikeScale(BuildType type){
 return type==Brute?1.70f:type==Tall?1.26f:type==Stout?1.18f:1.f;
}
static float maxHealth(BuildType type){
 return type==Brute?245.f:type==Tall?140.f:type==Stout?165.f:100.f;
}
struct Zed{BuildType body=Regular;Misstep slip;int shirt=0;float bank=0,pivot=0,weightShift=0;Mood s=Gone;int who=0,kind=0,kindWas=0;float tall=1;V3 p,v;float yaw=0,lift=0,going=0,phase=0,pace=3,reachL=0,reachR=0,lean=0,tilt=0,crook=0,hp=100,t=0,limp=0,call=3,age=0,stuck=0,away=99,grab=0,swim=0,stun=0;bool hitDone=false,seen=false,fresh=true;unsigned tint=0;int wounds=0;Wound w[4];armed::Spring3 flinch;Pose b[bonesN];V3 was[bonesN];int fall=-1;float rest=0;
 Mind mind;Shape sh;Look_ skin;V3 J[bonesN];float leg=.8f,sole=.08f,toe=.02f,bias=1;Cut_ cut[3];int cuts=0,stains=0,keepA=0,keepB=0,pumpAt=0;Wound stain[4];float worn[bonesN]={},pump=0,crawl=0,crawlFor=0;V3 trail,turning;};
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
 if(inRock(x,z)){auto s=hollows::stand(x,z,y+.4f);if(s.under)return s.floor;}
 float g=ground(x,z);if(solidTop&&sq(x-player.x)+sq(z-player.z)<8){float t=solidTop(x,z);return mx(g,t);}
 int a=fl((x-humpX)/humpCell)+16,b=fl((z-humpZ)/humpCell)+16;if(a>=0&&b>=0&&a<32&&b<32)for(int k:humpAt[b*32+a]){auto&h=humps[k];float q=(sq(x-h.x)+sq(z-h.z))/sq(h.r);if(q<1)g=mx(g,h.y+h.h*__builtin_sqrtf(1-q));}return g;}
static float tread(float x,float z,float y){return mx(floorOf(x,z,y),waterAt(x,z)-1.30f);} // they keep their heads above water, just
// ---- The way to the player ------------------------------------------------------------
// A small chart of how far every spot is on foot, spread out from the player.
// Steep ground, deep water and tall stone cost more or are closed.
constexpr int chart=80;constexpr float cell=1.5f;static float high[chart*chart],cost[chart*chart],far_[chart*chart];static int chartX=1<<30,chartZ=1<<30,todo_=0;static float chartAge=9;static int goX,goZ;
static void draftChart(float dt){
 int cx=fl(player.x/cell)-chart/2,cz=fl(player.z/cell)-chart/2;static int workX,workZ;static float hi[chart*chart];chartAge+=dt;
 if(todo_==0&&(chartAge>1.1f||abs(cx-chartX)>6||abs(cz-chartZ)>6)){workX=cx;workZ=cz;todo_=1;}
 if(todo_>0){int from_=(todo_-1)*4,to=mn(chart,from_+4);for(int j=from_;j<to;j++)for(int i=0;i<chart;i++){float x=(workX+i+.5f)*cell,z=(workZ+j+.5f)*cell;int oi=workX+i-chartX,oj=workZ+j-chartZ;hi[j*chart+i]=oi>=0&&oj>=0&&oi<chart&&oj<chart?high[oj*chart+oi]:tread(x,z,1e6f);}
  todo_=to>=chart?0:todo_+1;if(todo_)return;
  memcpy(high,hi,sizeof high);chartX=workX;chartZ=workZ;chartAge=0;goX=fl(player.x/cell)-chartX;goZ=fl(player.z/cell)-chartZ;
  for(int k=0;k<chart*chart;k++){far_[k]=1e9f;int i=k%chart,j=k/chart;float x=(chartX+i+.5f)*cell,z=(chartZ+j+.5f)*cell,deep=waterAt(x,z)-high[k];cost[k]=1+mn(2.4f,mx(0,deep)*1.7f);}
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
 if(z.body==Stout){
  s.shoulders*=1.09f;s.hips*=1.17f;s.belly=in(.078f,.116f);s.deep=in(1.18f,1.26f);s.limb*=1.12f;
 }else if(z.body==Tall){
  s.legs*=1.075f;s.trunk*=1.035f;s.arms*=1.085f;s.shoulders*=.98f;
 }else if(z.body==Brute){
  s.shoulders*=1.24f;s.hips*=1.18f;s.belly=in(.105f,.145f);s.deep=in(1.25f,1.32f);
  s.limb*=1.23f;s.arms*=1.05f;s.trunk*=1.045f;
 }
 z.sh=s;for(int b=0;b<bonesN;b++)z.J[b]=warp(s,P.J[b]);z.leg=size(z.J[LThigh]-z.J[LCalf])+size(z.J[LCalf]-z.J[LFoot]);z.sole=z.J[LFoot].y;z.toe=z.J[LToe].y;{float h=z.J[Head].y+.20f*s.head,want=z.body==Tall?in(2.06f,2.20f):z.body==Brute?in(1.94f,2.09f):clamp(h*z.tall,1.63f,2.06f);z.tall=want/h;} // grown people, all of them
 auto&k=z.skin;static const float tones[][3]={
  {1.12f,1.02f,.93f},{.90f,.85f,.82f},{1.12f,.93f,.78f},{.82f,.65f,.53f},
  {1.16f,.91f,.81f},{.66f,.49f,.39f},{.43f,.30f,.24f},{.55f,.43f,.38f},{1.22f,1.14f,1.08f}};
 int a=int(in(0,8.99f)),b=int(in(0,8.99f));float t=in(0,1),l=in(.72f,1.15f);for(int i=0;i<3;i++)k.tone[i]=mix(tones[a][i],tones[b][i],t*.6f)*l;k.dye=in(.25f,.86f);k.wear=dice.next();k.rot=odds(.42f)?in(.1f,.69f):0;k.mouth=odds(.6f)?in(.3f,1.f):0;k.hands=odds(.5f)?in(.3f,1.f):0;k.weave=dice.next();k.bald=odds(.16f);k.hair=dice.next();
 z.bias=mid(.93f,1.075f);
 if(odds(.18f))z.lean=in(.13f,.205f);
 if(odds(.2f))z.tilt=in(-.13f,.13f);
 z.crook=in(-.26f,.26f);
}
static int add(float x,float z,float pace,bool mission=false){
 int k=-1;for(int i=0;i<most;i++)if(zed[i].s==Gone){k=i;break;}if(k<0){float old=-1;for(int i=0;i<most;i++)if(zed[i].s==Lying&&zed[i].rest>old&&zed[i].away>14){old=zed[i].rest;k=i;}if(k<0)return -1;}
 Zed&q=zed[k];q=Zed();q.s=Chase;
 // The other rigs include theatrical costumes. Keep them in the source
 // library but cast only civilians in the island population.
 q.who=int(dice.next()*2.99999f);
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
static void spacing(int* ids,int count){
 Neighbours grid;
 for(int it=0;it<(count>160?7:5);it++){
  bool moved=false;grid.index(ids,count);
  for(int a=0;a<count;a++){
   Zed&z=zed[ids[a]];if(!z.mind.on)continue;
   grid.nearby(z.p,[&](int id){
    if(id>=ids[a])return;
    Zed&o=zed[id];float x=z.p.x-o.p.x,u=z.p.z-o.p.z,l2=x*x+u*u;
    if(l2>.62f||absf(z.p.y-o.p.y)>1.45f)return;
    if(l2<1.e-7f){x=.001f;u=0;l2=.000001f;}
    float l=sqrtf(l2),k=(.59f+.30f*(mx(0,z.sh.hips-1)+mx(0,o.sh.hips-1))-l)*.51f/l;if(k<=0)return;
    z.p.x+=x*k;z.p.z+=u*k;o.p.x-=x*k;o.p.z-=u*k;moved=true;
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
    z.p.x=target.x+x*.98f/l;z.p.z=target.z+u*.98f/l;moved=true;
   }
  }
  if(!moved)break;
 }
}
// Style stays with a body across the run and never consumes encounter RNG.
static int gaitOf(const Zed&z){return z.mind.heavy?3:int((z.tint>>7)%5);}
static void trip(Zed&z,bool down){
 auto&q=z.slip;if(q.time>=0||z.crawl>0||z.swim>.2f||z.s!=Chase||z.mind.prone>0||z.mind.rise>0)return;
 q.time=0;q.down=down;q.span=down?1.43f:.64f;q.side=z.phase<.5f?1:-1;
 q.travel=0;q.times++;q.next=32+float(hash1(z.tint+q.times)%90);
}
static float footing(Zed&z,float dt,int ahead,float pace){
 auto&q=z.slip;
 if(!z.mind.on||z.crawl>0||z.s==Climb||z.swim>.2f){q.time=-1;q.weight=0;return 1;}
 if(q.time<0&&z.s==Chase&&z.mind.mood==Hunt&&z.going>3.1f&&z.lift==0&&
    z.away>3.3f&&z.away<31&&z.stun<=0&&pace>2.8f){
  if(q.next==0)q.next=3.f+float(hash1(z.tint)%9800)*.01f;
  float crowded=mn(2,ahead)*.65f;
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
 {auto t=std::chrono::steady_clock::now();auto lap=[&](int k){auto n=std::chrono::steady_clock::now();took[k]=std::chrono::duration<float,std::milli>(n-t).count();t=n;};survey();lap(0);draftChart(dt);lap(1);}static int list[most];int n=0;for(int i=0;i<most;i++)if(zed[i].s>=Chase&&zed[i].s<=Swipe)list[n++]=i;alive=n;int biting=0;
 Neighbours grid;grid.index(list,n);
 for(int a=0;a<n;a++)if(zed[list[a]].s==Swipe)biting++;
 for(int a=0;a<n;a++){Zed&z=zed[list[a]];z.age+=dt;z.t+=dt;
  V3 target=targetAt(z.p),to{target.x-z.p.x,0,target.z-z.p.z};
  bool other=target.x!=player.x||target.z!=player.z;
  float d=size(to),rise=(other?target.y:mx(feet,eyeHeight-1.72f))-z.p.y;z.away=d;
  const bool free_=z.mind.on&&!z.mind.sees;V3 want=free_?unit(V3{z.mind.goal.x-z.p.x,0,z.mind.goal.z-z.p.z}):other?unit(to):heading(z);z.stun=mx(0,z.stun-dt);float pace=(z.mind.on?z.mind.want:z.pace)*(z.crawl>0?0:1)*(z.stun>.04f?.22f:1)*(1-.45f*z.limp)*(z.age<1.2f?.4f+.5f*z.age:1);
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
  // Room for the others: harder in front, softer behind, so a crowd flows and packs without a pile of one place.
  V3 push{0,0,0};int ahead=0;grid.nearby(z.p,[&](int id){if(list[a]==id)return;Zed&o=zed[id];float x=z.p.x-o.p.x,y=z.p.z-o.p.z,q=x*x+y*y;if(q>1.10f||absf(o.p.y-z.p.y)>1.2f)return;float l=__builtin_sqrtf(mx(q,1e-4f)),need=.66f*(z.tall*z.sh.hips+o.tall*o.sh.hips)*.5f;if(l<need){float k=(need-l)*.5f;z.p.x+=x/l*k*mn(1,dt*14);z.p.z+=y/l*k*mn(1,dt*14);}float s=(1.05f-l)*2.1f;push=push+V3{x/l,0,y/l}*s;if(-(x*want.x+y*want.z)>l*.55f)ahead++;});
  if(z.mind.on)pace*=footing(z,dt,ahead,pace);
  if(z.crawl>0)pace=mn(z.mind.on?z.mind.want:z.pace,.95f)*(z.stun>0?.3f:1)*(.55f+.45f*absf((float)sin(TAU*z.phase)));
  if(ahead&&d<9){float side_=(list[a]*2654435761u>>16&1)?1.f:-1.f;want=unit(want+V3{-want.z,0,want.x}*(side_*.75f*mn(2,ahead)));} // go round to an open side
  if(d<2.2f&&!free_)pace*=clamp((d-.95f)/.9f,0,1);V3 go=want*pace+push*1.25f;float top=mx(pace,free_?.45f:1.f)*1.15f,l=size(go);if(l>top)go=go*(top/l);
  if(z.s==Climb)go=want*1.1f;if(z.s==Swipe){
   go=go*.35f;
   if(z.mind.on)go=go+unit(to)*(sm(.08f,.23f,z.t)*sm(.41f,.25f,z.t)*2.6f);
  }
  if(z.slip.down&&z.slip.weight>0)go=go*(1-z.slip.weight);
  float wade=clamp(waterAt(z.p.x,z.p.z)-z.p.y,0,1.4f);go=go*mix(1.f,.50f,wade/1.4f);
  z.v.x+=(go.x-z.v.x)*(1-exp(-dt*5.5f));z.v.z+=(go.z-z.v.z)*(1-exp(-dt*5.5f));
  // Ground, stone and trunks.
  V3 was=z.p;float X=z.p.x+z.v.x*dt,Z=z.p.z+z.v.z*dt;if(const Trunk*k=nearTrunk(X,Z,.02f)){float x=X-k->x,y=Z-k->z,q=mx(.02f,len(x,y));float r=k->r+.03f;X=k->x+x/q*r;Z=k->z+y/q*r;float s=(z.v.x*-y+z.v.z*x)>0?1:-1;X+=-y/q*s*z.pace*.5f*dt;Z+=x/q*s*z.pace*.5f*dt;}
  float g=tread(X,Z,z.p.y),up=g-z.p.y;
  if(up>2.6f&&z.s!=Climb){X=was.x;Z=was.z;g=tread(X,Z,z.p.y);z.stuck+=dt;}
  else if(up>.62f&&z.crawl<=0){z.s=z.s==Swipe?Swipe:Climb;z.p.y+=mn(up,2.5f*dt);X=mix(was.x,X,.25f);Z=mix(was.z,Z,.25f);z.lift=0;}
  else{if(z.s==Climb)z.s=Chase;if(up>-.32f&&z.lift<=0){z.p.y+=up*(1-exp(-dt*16));z.lift=0;}else{z.lift-=9.8f*dt;z.p.y+=z.lift*dt;if(z.p.y<=g){z.p.y=g;if(z.lift<-7)z.stuck=0;z.lift=0;}}}
  {float x=X-target.x,y=Z-target.z,q=len(x,y),keep=.98f;if(q<keep&&absf(rise)<1.7f){q=mx(q,.02f);X=target.x+x/q*keep;Z=target.z+y/q*keep;}} // nobody stands inside you
  z.p.x=X;z.p.z=Z;{float gone=len(X-was.x,Z-was.z)/mx(dt,1e-4f);z.going+=(gone-z.going)*(1-exp(-dt*9));}
  float previous=z.yaw;
  V3 face=d<3.2f&&!free_?unit(to):V3{z.v.x,0,z.v.z};if(free_&&pace<.1f){z.yaw+=clamp(armed::man::round_(z.mind.face-z.yaw),-1.f,1.f)*(1-exp(-dt*(z.mind.mood==Listen?6.f:1.6f)));face={0,0,0};}if(size(face)>.2f){float y=atan2(face.x,-face.z);float diff=armed::man::round_(y-z.yaw);
   // Limit pivots, including when a hunter overshoots the last noise.
   float maxTurn=(d<3.2f&&!free_?6.5f:4.4f)*dt;
   z.yaw+=clamp(diff*(1-exp(-dt*(d<3.2f&&!free_?9:6))),-maxTurn,maxTurn);
  }
  float angular=armed::man::round_(z.yaw-previous)/mx(.001f,dt);
  z.pivot=mix(z.pivot,angular,1-exp(-dt*10));
  z.bank=mix(z.bank,clamp(z.going*z.pivot*.017f,-.22f,.22f),1-exp(-dt*8));
  z.weightShift=mix(z.weightShift,clamp((pace-z.going)*.027f,-.080f,.10f),1-exp(-dt*9));
  // Within arm's reach they strike.
  float extra=z.body==Tall?.22f:z.body==Brute?.12f:0.f;
  bool near__=!free_&&d<(z.crawl>0?1.25f:1.45f+extra)&&absf(rise)<1.5f;z.grab+=((!free_&&absf(rise)<2.4f?1-sm(1.6f,3.15f,d):0.f)-z.grab)*(1-exp(-dt*5));
  if(z.s!=Swipe&&near__&&z.t>.35f&&biting<(z.mind.on?7:5)&&z.stun<=0&&
   (!z.mind.on||(z.mind.warning>=(z.body==Brute?1.25f:.92f)&&z.mind.prone<=0&&z.mind.rise<=0&&
    (sin(z.yaw)*to.x-cos(z.yaw)*to.z)>.60f*d))){z.s=Swipe;z.t=0;z.hitDone=false;biting++;if(speak)speak(1,z,.9f);}
  if(z.s==Swipe){if(z.t>.34f&&!z.hitDone){z.hitDone=true;if(d<1.65f+extra&&absf(rise)<1.6f&&bite&&z.stun<=0&&(!z.mind.on||
     (sin(z.yaw)*to.x-cos(z.yaw)*to.z)>.55f*d)){
     bite(any(5,8.5f)*strikeScale(z.body),z.p);
     if(!other&&z.mind.on&&holdPlayer)holdPlayer(z);
    }}if(z.t>.95f){z.s=Chase;z.t=any(-.25f,.15f);}}
  z.call-=dt;if(z.call<0){z.call=any(3.5f,11)*(free_?2.6f:1);if(speak)speak(0,z,free_?.6f:1);}
 }
 if(n&&zed[list[0]].mind.on)spacing(list,n);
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
  Q tip=R*spin({1,0,0},.52f*k)*spin({0,0,1},sg*.20f*k)*R.back();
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
static void pose(Zed&z,float dt){
 if(z.crawl>0){creep(z,dt);return;}auto&P=z;float v=z.going/z.tall;
 if(z.mind.on){
  float turn=absf(z.pivot);
  z.mind.turnStep=mix(z.mind.turnStep,clamp(turn*.24f,0,.78f),mn(1,dt*13));
  v=mx(v,z.mind.turnStep*(1-sm(0,.9f,v)));
 }
 const float fit=v*z.bias;static Still_ A,B_;int g=Shuffle;while(g<Sprint-1&&fit>clips[g+1].speed())g++;auto&c0=clips[g];auto&c1=clips[g+1];float t=clamp((fit-c0.speed())/(c1.speed()-c0.speed())),pair=mix(size(c0.v)*c0.time,size(c1.v)*c1.time,t)*P.leg;
 int gait=gaitOf(z);
 const float tempos[]={1.04f,.92f,1.10f,.86f,.98f};
 float intensity=sm(1.6f,4.2f,v)*(1-z.swim);
 float rate=mix(1,tempos[gait],intensity);
 if(gait==4)rate*=1+.14f*sinf(TAU*z.phase)*intensity;
 float before=z.phase;z.phase+=dt*v*rate/mx(.4f,pair);z.phase-=fl(z.phase);if(z.phase<before-.5f){z.kindWas=z.kind;z.kind=int(dice.next()*3.999f);}
 at(c0,z.kind,z.phase,A);at(c1,z.kind,z.phase,B_);mix_(A,B_,t);if(z.kindWas!=z.kind&&z.phase<.22f){static Still_ C;at(c0,z.kindWas,z.phase,C);at(c1,z.kindWas,z.phase,B_);mix_(C,B_,t);float w=z.phase/.22f;mix_(A,C,1-w*w*(3-2*w));} // one take of the step runs into the next
 float move=sm(.12f,.55f,v);if(move<1){at(clips[Sway],0,z.age*.14f+z.crook,B_);mix_(A,B_,1-move);}
 // Let the recorded run drive both legs and arms. A sprint leads with the
 // opposite arm. Preserve its elbow bend and the timing of the foot strike.
 float sprint=sm(2.15f,4.35f,v)*(1-z.swim);
 float counter=clamp((A.q[RThigh].turn({0,-1,0}).z-A.q[LThigh].turn({0,-1,0}).z)*.98f,-1,1);
 if(sprint>.001f){
  const float sways[]={.032f,.077f,.024f,.065f,.088f};
  float roll=sways[gait]*sprint*sinf(TAU*z.phase+.3f);
  float leading=(z.tint&64)?1.f:-1.f;
  Q torso=spin({0,1,0},-counter*.135f*sprint)*spin({0,0,1},roll);
  A.q[Spine]=near_(Q(),torso,.54f)*A.q[Spine];A.q[Chest]=torso*A.q[Chest];
  for(int s=0;s<2;s++){
   int u=s?RUp:LUp;float side=s?-1.f:1.f,drive=counter*side;
   float strength=(s?z.reachR:z.reachL);
   // Pumping arms, a loose shoulder, high guard, a heavy wide swing, or
   // one reaching arm. Preserve the captured foot phase for each take.
   float gate=side==leading?1.f:0.f;
   if(gait!=0){
    V3 lateral{side,0,0};
    float swing=gait==1?.68f:gait==2?.26f:gait==3?.48f:.36f;
    V3 up=unit({side*(gait==3?.46f:.18f),-1,drive*swing+.10f});
    V3 fore=unit({side*.21f,gait==2?.62f+drive*.34f:-.16f+drive*.51f,1});
    if(gait==1&&gate){up=unit({side*.35f,-1,.08f});fore=unit({side*.17f,-1,drive*.43f});}
    if(gait==4&&gate){up=unit({side*.40f,-.36f,.86f});fore=unit({side*.21f,.13f+drive*.27f,1});}
    float weight=sprint*(gait==1?.56f:.42f);
    for(int i=u;i<=u+2;i++){
     auto goal=armed::man::arc(A.q[i].turn(lateral),i==u?up:fore)*A.q[i];
     A.q[i]=near_(A.q[i],goal,weight);
    }
   }
   Q arm=torso*spin({1,0,0},-(.105f+.18f*strength)*drive*sprint);
   Q elbow=torso*spin({1,0,0},-(.12f+.16f*strength)*drive*sprint+.08f*sprint);
   A.q[u]=arm*A.q[u];A.q[u+1]=elbow*A.q[u+1];A.q[u+2]=elbow*A.q[u+2];
  }
 }
 // A body gone wrong: bent, tilted, dragging a leg, jolted by what hits it.
 const float leans[]={.062f,.16f,.03f,.104f,.198f};
 // Weight shifts lead the feet on acceleration. Arms lag a turn by
 // different amounts, with the outside shoulder swinging farther forward.
 float upright=(1-z.swim)*(1-z.slip.weight)*(1-z.grab);
 Q bank=spin({0,0,1},z.bank*upright)*armed::man::nod(-z.weightShift*upright);
 A.q[Spine]=near_(Q(),bank,.47f)*A.q[Spine];
 for(int b:{(int)Chest,(int)LClav,(int)RClav,LUp+0,RUp+0,LFore+0,RFore+0})A.q[b]=bank*A.q[b];
 for(int u:{LUp+0,RUp+0}){
  Q lag=spin({0,1,0},z.pivot*upright*(u==LUp?.032f:.041f));
  A.q[u]=lag*A.q[u];A.q[u+1]=lag*A.q[u+1];
 }
 V3 f=z.flinch.at();Q bend=armed::man::nod(-mix(z.lean,leans[gait]+z.lean*.28f,sprint)-(z.s==Climb?.35f:0)+f.x)*spin({0,0,1},z.tilt+f.z)*spin({0,1,0},z.crook*.35f+f.y);for(int b:{(int)Chest,(int)LClav,(int)LUp,(int)LFore,(int)LHand,(int)RClav,(int)RUp,(int)RFore,(int)RHand})A.q[b]=bend*A.q[b];A.q[Spine]=near_(Q(),bend,.5f)*A.q[Spine];
 Q R=armed::man::yawQ(z.yaw);V3 look=R.back().turn((z.mind.on&&!z.mind.sees?z.mind.look:V3{player.x,eyeHeight-.12f,player.z})-(z.p+V3{0,1.55f*z.tall,0}));look=unit(look);look.z=mx(look.z,.25f);Q gaze=armed::man::along(look,V3{1,0,0});Q loll=spin({0,0,1},z.tilt*1.28f+.034f*(float)sin(z.age*2.1f+z.crook*9));
 A.q[Head]=near_(bend*A.q[Head],gaze*loll,.72f-.25f*sprint);A.q[Neck]=near_(bend*A.q[Neck],A.q[Head],.45f);
 if(z.limp>0){A.q[LCalf]=near_(A.q[LCalf],A.q[LThigh],z.limp*(1-.90f*sprint));A.hip.y-=.02f*z.limp;}
 z.swim+=((waterAt(z.p.x,z.p.z)-z.p.y>1.15f?1.f:0.f)-z.swim)*(1-exp(-dt*4));if(z.swim>.02f){for(int s=0;s<2;s++){int u=s?RUp:LUp;float a=z.age*4.2f+s*PI+z.crook*5;V3 side_{s?-1.f:1.f,0,0},o=unit({s?-.45f:.45f,.25f+.55f*(float)sin(a),.75f+.3f*(float)cos(a)});A.q[u]=near_(A.q[u],armed::man::arc(A.q[u].turn(side_),o)*A.q[u],z.swim);A.q[u+1]=near_(A.q[u+1],armed::man::arc(A.q[u+1].turn(side_),unit(o+V3{0,-.35f,.4f}))*A.q[u+1],z.swim);}}
 // Reach for you: both arms close in, and a strike throws them forward in turn.
 float reachIn=sm(.04f,.27f,z.t)*(1-sm(.48f,.87f,z.t));float want=z.s==Swipe?.44f+.56f*reachIn:z.grab*.44f;if(want>.01f||z.s==Climb){V3 aim_=R.back().turn(V3{player.x,mx(feet+1.05f,mn(feet+1.45f,z.p.y+2.f)),player.z}-z.p)*(1/z.tall);for(int s=0;s<2;s++){int u=s?RUp:LUp;V3 sh=P.J[u]+V3{0,A.hip.y*P.leg-P.J[Hips].y,0};V3 d=unit(aim_-sh);d=unit(d+V3{s?-.18f:.18f,0,0});float beat=z.s==Swipe?(float)sin(clamp((z.t-(s?.0f:.13f))/.62f)*PI):0;V3 up_=unit(d+V3{0,.55f*(1-beat)+.10f*(float)sin(z.age*7+s*2),0}),fo=unit(d+V3{s?.22f:-.22f,-.10f*(1-beat)-.5f*beat,.35f*beat});if(z.s==Climb){up_=unit(V3{s?-.25f:.25f,.9f+.3f*(float)sin(z.age*8+s*3),.7f});fo=unit(V3{0,.35f,1});want=1;}
   V3 side_{s?-1.f:1.f,0,0};A.q[u]=near_(A.q[u],armed::man::arc(A.q[u].turn(side_),up_)*A.q[u],want);A.q[u+1]=near_(A.q[u+1],armed::man::arc(A.q[u+1].turn(side_),fo)*A.q[u+1],want);A.q[u+2]=near_(A.q[u+2],A.q[u+1],.6f*want);}}
 // Wrists stay firm, and a raised arm brings its shoulder along.
 for(int k=0;k<2;k++){int h=k?RHand:LHand,u=k?RUp:LUp,c=k?RClav:LClav;A.q[h]=near_(A.q[h],A.q[h-1],.62f);V3 side_{k?-1.f:1.f,0,0};Q lift_=armed::man::arc(A.q[Chest].turn(side_),A.q[u].turn(side_));A.q[c]=near_(A.q[Chest],lift_*A.q[Chest],.30f);}
 if(z.mind.knee>0){
  z.mind.knee=mx(0,z.mind.knee-dt);float drop_=sinf(PI*z.mind.knee*2);
  for(int b:{(int)LThigh,(int)RThigh}){
   float f=drop_*((b==LThigh)==bool(z.tint&1)?1.12f:.61f);
   A.q[b]=spin({1,0,0},-f)*A.q[b];A.q[b+1]=spin({1,0,0},f)*A.q[b+1];
  }
 }
 // Bones, from the hips out.
 float s=z.tall;z.b[Hips]={R.turn({A.hip.x*P.leg*s,0,A.hip.z*P.leg*s}),R*A.q[0]};for(int b=1;b<bonesN;b++){int a=parent[b];z.b[b]={z.b[a].p+z.b[a].q.turn((P.J[b]-P.J[a])*s),R*A.q[b]};}
 // The lower foot stands on the ground, or as far above it as the recording says.
 float low=1e9f;for(int k=0;k<2;k++){int f_=k?RFoot:LFoot;low=mn(low,mn(z.b[f_].p.y-P.sole*s,z.b[f_+1].p.y-P.toe*s));}V3 lift{z.p.x,z.p.y-low+A.clear*P.leg*s,z.p.z};for(auto&b:z.b)b.p=b.p+lift;
 // Close by, each foot finds its own ground.
 if(z.away<13&&z.lift>=0&&z.swim<.3f){float dh[2],m=0;for(int k=0;k<2;k++){V3 q=z.b[k?RFoot:LFoot].p;dh[k]=clamp(floorOf(q.x,q.z,z.p.y)-z.p.y,-.42f,.42f);m=mn(m,dh[k]);}if(m<0)for(auto&b:z.b)b.p.y+=m;
  for(int k=0;k<2;k++){float e=dh[k]-m;if(e<.012f)continue;int h=k?RThigh:LThigh;V3 to=z.b[h+2].p+V3{0,e,0},fwd=R.turn({0,0,1});auto L=armed::man::reach(z.b[h].p,to,fwd,P.J[h]*s,P.J[h+1]*s,P.J[h+2]*s,{0,0,1});V3 d=L.end-z.b[h+2].p;z.b[h].q=L.upper;z.b[h+1]={L.mid,L.lower};z.b[h+2].p=L.end;z.b[h+3].p=z.b[h+3].p+d;}}
 if(z.slip.weight>0)catchFall(z,R);
 if(z.mind.prone>0){
  float k=sm(0,1,z.mind.prone);V3 root=z.b[Hips].p;
  Q lay=R*spin({1,0,0},1.50f*k)*R.back();
  for(auto&b:z.b){b.p=root+lay.turn(b.p-root);b.p.y-=(root.y-z.p.y-.21f)*k;b.q=lay*b.q;}
 }
 if(z.mind.rise>0){float d=z.mind.rise*z.mind.rise*2.3f;for(auto&b:z.b)b.p.y-=d;}}
}
