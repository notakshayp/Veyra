#pragma once
#include <vector>
#include <algorithm>
#include "plants.h"

// Offline survey only. Grid edges run along the 4 m height samples, so the
// bilinear macro height is linear on each edge. The planner leaves margins
// for steering, acceleration, small undulations and collision radii.
namespace survey{
struct Point {float x,z;};
static Point spawns[6];
static int parent[N*N],q[N*N];
inline Point point(int k){return {float(k%N*4-L),float(k/N*4-L)};}
inline int index(Point p){return fl(p.x/4+.5f)+1024+(fl(p.z/4+.5f)+1024)*N;}
static bool validNode(int k){
 auto a=point(k);
 return H[k]>waterAt(a.x,a.z)+.3f&&slopeAt(a.x,a.z)<.855f&&!nearTrunk(a.x,a.z,.56f)&&!hollows::clear(a.x,a.z,1); // bedrock steps need hands, so routes go round
}
static bool clearLine(Point a,Point b){
 float d=len(a.x-b.x,a.z-b.z);
 int steps=1+(int)(d*1.9f);
 for(int j=1;j<steps;j++){
  float t=float(j)/steps;
  if(nearTrunk(mix(a.x,b.x,t),mix(a.z,b.z,t),.5f))return false;
 }
 return true;
}
static bool clearStep(int a,int b){
 if(absf(H[a]-H[b])>3.16f)return false;
 auto x=point(a),y=point(b);
 return clearLine(x,y);
}
static int link(Point a,bool connected){
 int k=index(a),choice=-1;
 float best=1.e6f;
 for(int j=-2;j<=2;++j)for(int i=-2;i<=2;i++){
  int b=k+j*N+i;
  if((connected&&parent[b]<=0)||!validNode(b))continue;
  auto v=point(b);float d=len(v.x-a.x,v.z-a.z);
  if(d>=best)continue;
  bool safe=true;
  for(int t=0;t<=20;t++){
   float x=mix(a.x,v.x,t/20.f),z=mix(a.z,v.z,t/20.f);
   if(nearTrunk(x,z,.24f)||ground(x,z)<waterAt(x,z)+.16f||slopeAt(x,z)>.8f){safe=false;break;}
  }
  if(safe){best=d;choice=b;}
 }
 return choice;
}
static void registerTrees(){
 grow();clearTrunks();
 for(int i=0;i<woods;i++){auto&v=grove[i];if(blocks(v))registerTrunk(v.x,v.z,trunkRadius(v));}
 trunkBlocked=hitsTrunk;
}
static int explore(){
 int root=link(spawns[0],false);
 if(root<0)return -1;
 int head=0,tail=0;
 q[tail++]=root;parent[root]=root;
 while(head<tail){
  int k=q[head++];
  for(int d:{-1,1,-N,N}){
   int a=k+d;
   if(a<=N||a>=N*N-N||parent[a])continue;
   if(!validNode(a)){parent[a]=-1;continue;}
   if(!clearStep(k,a))continue;
   parent[a]=k;q[tail++]=a;
  }
 }
 printf("Connected %.2f km² using the conservative 4 m grid (%d nodes)\n",tail*.000016,tail);
 return root;
}
// Simulate ordinary input, including acceleration, body motion, climb speed
// loss and trunk collisions. No changes to position after leaving spawn.
static bool follow(int i,int root,float dt){
 int dest=link(spawns[i],true);
 if(dest<0){printf("%s no grid connection\n",places[i].name);return false;}
 std::vector<Point> route;
 for(int k=dest;;k=parent[k]){
  route.push_back(point(k));if(k==root)break;
 }
 std::reverse(route.begin(),route.end());
 int grid=(int(route.size())-1)*4;route.push_back(spawns[i]);
 arrive(0);keys['W']=true;
 double walked=0;int frames=0;
 auto &p=player;
 bool success=true;
 for(Point v:route){
  int count=0;
  while(len(p.x-v.x,p.z-v.z)>.17f){
   float x=p.x,z=p.z;
   p.yaw=atan2(v.x-x,z-v.z);updateWalk(dt);
   walked+=len(x-p.x,z-p.z);++frames;
   if(++count>16/dt||ground(p.x,p.z)<waterAt(p.x,p.z)-.76f||hitsTrunk(p.x,p.z)){
    printf("Blocked near %.2f %.2f heading to %.2f %.2f\n",p.x,p.z,v.x,v.z);
    success=false;break;
   }
  }
  if(!success)break;
 }
 keys['W']=false;
 for(int j=0;j<int(.6f/dt);j++)updateWalk(dt);
 float miss=len(p.x-spawns[i].x,p.z-spawns[i].z);
 success=success&&miss<.50f;
 printf("%s  %s  grid %d m  simulated %.1f m  %.1f min  endpoint %.2f m  %d Hz\n",success?"PASS":"FAIL",places[i].name,grid,walked,frames*dt/60.,miss,int(.5+1/dt));
 return success;
}
static bool safety(){
 auto &p=player;bool all=true;
 // Sprint straight toward the sea and hold. Require the original wading interval, then a smooth handoff to swimming.
 arrive(1);p.yaw=shape.wild?places[1].yaw-.45f:PI*.5f;keys['W']=keys[16]=true;float depth=-1.e4f;
 bool waded=false,swam=false;
 for(int i=0;i<1800;i++){
  int previous=foot;updateWalk(1.f/60);
  float d=waterAt(p.x,p.z)-ground(p.x,p.z);
  depth=mx(depth,d);waded|=d>.6f&&d<=.76f;
  if(d>=1.5f){swam=true;all&=foot==previous&&eyeHeight-waterAt(p.x,p.z)>.30f;}
 }
 printf("Wading %s, swimming %s, maximum water depth %.3f m\n",waded?"yes":"no",swam?"yes":"no",depth);
 all&=waded&&swam;
 keys['W']=keys[16]=false;
 // Verify that frame rate has little effect on displacement after a
 // two-second input and a second of coasting to rest at the headland.
 for(int sprint=0;sprint<2;sprint++){
  float minimum=1e6f,maximum=0;
  for(int hz:{20,30,60,120,144}){
   arrive(0);float fromX=p.x,fromZ=p.z;
   keys['W']=true;keys[16]=sprint;
   for(int i=0;i<2*hz;i++)updateWalk(1.f/hz);
   keys['W']=keys[16]=false;
   for(int i=0;i<hz;i++)updateWalk(1.f/hz);
   float d=len(p.x-fromX,p.z-fromZ);
   minimum=mn(minimum,d);maximum=mx(maximum,d);
   all&=len(vx,vz)<.001f;
  }
  printf("%s 2 s then rest 1 s, 20–144 Hz  %.3f–%.3f m\n",sprint?"Sprint":"Walk",minimum,maximum);
  all&=minimum>0&&maximum-minimum<.05f;
 }
 int blocked=0,steep=0,collisions=0;
 for(int j=-2200;j<2400;j+=7)for(int i=-2400;i<2400;i+=7){
  float x=i,z=j;
  if(support(x+1,z)-support(x,z)>scramble+.02f&&ground(x,z)>100){
   ++steep;p.x=x;p.z=z;blocked+=!stepOn(x+1,z);
  }
 }
 int young=0;
 for(int k=0;k<woods;k++){
  const auto&t=grove[k];if(!blocks(t)){young++;continue;}p.x=t.x-.6f;p.z=t.z;
  collisions+=!stepOn(t.x,t.z);
 }
 printf("Steep approaches blocked %d/%d  trunk centres blocked %d/%d\n",blocked,steep,collisions,woods-young);
 return all&&blocked==steep&&steep>0&&collisions==woods-young&&woods>young;
}
static bool paths(bool extra){
 registerTrees();bool all=true;
 for(int i=0;i<6;i++){
  arrive(i);float x=player.x,z=player.z;
  spawns[i]={x,z};
  bool safe=walkable(x,z)&&ground(x,z)>waterAt(x,z)+.35f&&!hitsTrunk(x,z);
  printf("%s %s  %.0f %.0f  %.2f m  grade %.2f\n",safe?"OK":"UNSAFE",places[i].name,x,z,ground(x,z),slopeAt(x,z));
  all&=safe;
 }
 int root=explore();
 if(root<0){printf("No route from headland\n");return false;}
 for(int i=1;i<6;i++){
  all&=follow(i,root,1.f/60);
  if(extra)for(int fps:{20,30,120})all&=follow(i,root,1.f/fps);
 }
 all&=safety();return all;
}
}
