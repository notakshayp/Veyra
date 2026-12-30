// Verify the map spur on foot using normal speed, slope and stone collision.
#include "src/cover.h"
#include "src/solid.h"
#include "src/ascent.h"
#include "src/connect.h"
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));
 makeWorld();survey::registerTrees();cover::makeMeshes();cover::newSeason();solidTop=solid::topAt;
 ascent::surveyRidge();
 if(!ascent::count||!outlook::count||woods==130000)return 1;
 int top=ascent::trail[0];auto& p=player;auto v=outlook::spot;
 p.x=ascent::x(top);p.z=ascent::z(top);resetMotion();
 float oldView=outlook::lakeVisible(p.x,p.z,eyeHeight),walked=0;
 keys['W']=true;
 for(int i=outlook::count-2;i>=0;i--){
  auto q=outlook::path[i];int frames=0;
  while(len(p.x-q.x,p.z-q.z)>.28f){
   if(++frames>700){printf("FAIL %u stuck at %.1f %.1f heading to %.1f %.1f\n",seed,p.x,p.z,q.x,q.z);return 1;}
   float x=p.x,z=p.z;p.yaw=atan2(q.x-x,z-q.z);
   // Nothing holds a walker back from an edge any more, so look before stepping:
   // of the ways that still lead on, take the one with the gentlest ground.
   {float best=1e9f,turn=0,gx,gz;for(int k=0;k<13;k++){float o=(k&1?1:-1)*((k+1)/2)*.2f,X=x+sin(p.yaw+o)*.7f,Z=z-cos(p.yaw+o)*.7f,s=downhill(X,Z,gx,gz),drop=support(x,z)-support(X,Z),c=mx(0,s-1.35f)*6+mx(0,drop-.75f)*8+absf(o)*.35f;if(c<best){best=c;turn=o;}}p.yaw+=turn;}
   updateWalk(1.f/60);walked+=len(p.x-x,p.z-z);
  }
 }
 float reach=outlook::lakeVisible(v.x,v.z,ground(v.x,v.z)+1.69f);
 bool ok=walkable(v.x,v.z)&&!nearTrunk(v.x,v.z,1)&&len(p.x-v.x,p.z-v.z)<.4f&&(seed!=7321||reach>.8f);
 printf("%s %u: %d trees, %.1f m spur, lake samples %.0f%% -> %.0f%%, view %.0f,%.0f yaw %.3f pitch %.3f elevation %.1f m\n",ok?"PASS":"FAIL",seed,woods,walked,100*oldView,100*reach,v.x,v.z,v.yaw,v.pitch,ground(v.x,v.z));
 return !ok;
}
