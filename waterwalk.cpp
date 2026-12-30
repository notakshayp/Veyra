// CLI-only end-to-end input checks. Start at real landing sites and move
// using ordinary keys, never setting the player's coordinates in a trial.
#include "src/connect.h"
#include "src/ascent.h"
using namespace survey;
static bool shore(int i,int hz){
 arrive(i);
 auto &p=player;
 float x=p.x,z=p.z,dt=1.f/hz;
 p.yaw=i==1?shape.wild?places[1].yaw-.45f:PI*.5f:0;
 keys[16]=keys['W']=true;
 float maxDepth=0,minEye=10,maxSpeed=0,deep=0;
 bool waded=false,ok=true;
 auto advance=[&](){
  int prev=foot;
  float eye=eyeHeight;
  elapsed+=dt;updateWalk(dt);
  float depth=waterAt(p.x,p.z)-ground(p.x,p.z),above=eyeHeight-waterAt(p.x,p.z);
  maxSpeed=mx(maxSpeed,absf(eyeHeight-eye)/dt);
  maxDepth=mx(maxDepth,depth);minEye=mn(minEye,above);
  if(depth>.35f&&depth<.92f&&prev!=foot)waded=true;
  if(depth>=1.55f){
   ok&=foot==prev&&above>.30f&&above<.47f&&absf(restingEye(p.x,p.z)-waterAt(p.x,p.z)-.37f)<.001f;
   deep+=dt;
  }
 };
 for(int n=0;n<60*hz&&deep<12;++n)advance();
 float outward=len(p.x-x,p.z-z);
 keys['W']=false;
 int atRest=foot;
 for(int n=0;n<3*hz;n++)advance();
 ok&=foot==atRest&&len(vx,vz)<.001f;
 keys['W']=true;
 for(int n=0;n<75*hz&&len(p.x-x,p.z-z)>.52f;n++){
  p.yaw=atan2(x-p.x,p.z-z);advance();
 }
 keys['W']=keys[16]=false;
 for(int n=0;n<hz;n++)advance();
 float error=len(p.x-x,p.z-z);
 ok&=waded&&maxDepth>=2&&deep>20&&minEye>.30f&&maxSpeed<3.5f&&error<.4f&&foot>atRest&&ground(p.x,p.z)>waterAt(p.x,p.z)+.5f;
 printf("%s %s %d Hz, %.1f m out, depth %.2f m, eye clearance %.2f m, peak vertical speed %.2f m/s, %.1f s afloat, %.2f m return error\n",ok?"PASS":"FAIL",places[i].name,hz,outward,maxDepth,minEye,maxSpeed,deep,error);
 return ok;
}
// Explore connected alpine ridges by the grade along each step. A steep
// side slope can be traversed with switchbacks. Leave a steering margin
// and keep the route above the treeline.
static bool alpine(){
 arrive(4);
 auto &p=player;int root=index({p.x,p.z});
 ascent::surveyRidge();if(ascent::count<2)return false;
 int highest=ascent::trail[0];
 std::vector<Point> path;
 for(int j=ascent::count-2;j>=0;--j)path.push_back(point(ascent::trail[j]));
 float dist=0,t=0,high=ground(p.x,p.z);
 bool ok=true;
 keys['W']=true;
 for(auto a:path){
  int frames=0;
  while(len(a.x-p.x,a.z-p.z)>.16f){
   if(++frames>900){ok=false;break;}
   float x=p.x,z=p.z;
   p.yaw=atan2(a.x-x,z-a.z);updateWalk(1.f/60);
   high=mx(high,ground(p.x,p.z));dist+=len(p.x-x,p.z-z);t+=1.f/60;
   ok&=!hitsTrunk(p.x,p.z)&&ground(p.x,p.z)>200;
  }
  if(!ok)break;
 }
 keys['W']=false;
 ok&=high>600&&high-H[root]>260&&absf(H[highest]-high)<1;
 printf("%s The Divide %.1f to %.1f m (target %.1f m), %.0f m walked, %.1f min, end %.1f %.1f\n",ok?"PASS":"FAIL",H[root],high,H[highest],dist,t/60,p.x,p.z);
 return ok;
}
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));
 printf("World %u\n",seed);
 makeWorld();registerTrees();bool ok=true;
 for(int hz:{20,60,120})for(int i:{1,2})ok&=shore(i,hz);
 ok&=alpine();
 return ok?0:1;
}
