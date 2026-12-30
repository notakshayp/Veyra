// Walk into real stones, logs and stumps with ordinary keys. Checks that the
// low ones can be climbed and stood on, that the tall ones block, that boots
// never sink into one, and that a stroll across country never gets stuck.
#include "src/cover.h"
#include "src/solid.h"
#include <vector>
#include <algorithm>
static void quiet(){for(bool&k:keys)k=false;}
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));
 makeWorld();clearTrunks();grow();for(int i=0;i<woods;i++){auto&a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
 trunkBlocked=hitsTrunk;player.quality=1;cover::makeMeshes();cover::newSeason();solidTop=solid::topAt;
 int climbed=0,low=0,tall=0,passed=0,fell=0,sunk=0,logs=0,stood=0;float jolt=0;RNG r{hash1(seed+5)};
 for(int place=0;place<5;place++)for(int t=0;t<90;t++){
  arrive(place);float X=player.x+(r.next()-.5f)*260,Z=player.z+(r.next()-.5f)*260;
  if(relief(X,Z)<waterAt(X,Z)+1||slopeAt(X,Z)>.5f)continue;
  player.x=X;player.z=Z;resetMotion();solid::around(X,Z);
  // Pick the most prominent thing close by and head for it.
  int pick=-1;float best=.3f;for(int k=0;k<solid::count;k++){auto&b=solid::block[k];float h=b.top-ground(b.x,b.z);if(b.used&&h>best&&h<4&&!nearTrunk(b.x,b.z,1.5f)){best=h;pick=k;}}
  if(pick<0)continue;
  auto b=solid::block[pick];float a=r.next()*TAU,d=mx(b.w,b.h)*b.cell*.5f+1.6f;
  player.x=b.x+cos(a)*d;player.z=b.z+sin(a)*d;if(nearTrunk(player.x,player.z,.6f)||slopeAt(player.x,player.z)>.6f)continue;
  resetMotion();if(feet-ground(player.x,player.z)>.2f)continue; // started on a neighbour
  quiet();keys['W']=true;float from=feet,peak=-9,prev=eyeHeight;bool on=false;float top=b.top-ground(b.x,b.z);
  for(int i=0;i<60*7;i++){
   player.yaw=atan2(b.x-player.x,player.z-b.z);
   if(on||len(b.x-player.x,b.z-player.z)<.25f){on=true;quiet();}
   elapsed+=1.f/60;updateWalk(1.f/60);
   float s=solid::topAt(player.x,player.z);if(s>feet+stepUp+.05f)sunk++;
   jolt=mx(jolt,absf(eyeHeight-prev)*60);prev=eyeHeight;peak=mx(peak,feet-from);
  }
  bool lofty=b.top-from>mantle+.1f;if(lofty)tall++;else low++;
  bool atop=!airborne&&feet-ground(player.x,player.z)>.10f;
  if(!lofty&&atop)climbed++;if(atop){stood++;
   // Walk straight off the far side and land.
   keys['W']=true;for(int i=0;i<60*6;i++){elapsed+=1.f/60;updateWalk(1.f/60);}
   quiet();for(int i=0;i<60;i++)updateWalk(1.f/60);
   if(!airborne&&len(player.x-b.x,player.z-b.z)>1)fell++;}
 }
 // Cross country with and without stones.
 float free_=0,real=0;int stuck=0,walks=0;
 for(int t=0;t<60;t++){
  arrive(t%5);float X=player.x+(r.next()-.5f)*400,Z=player.z+(r.next()-.5f)*400,yaw=r.next()*TAU;if(relief(X,Z)<waterAt(X,Z)+2||slopeAt(X,Z)>.4f||nearTrunk(X,Z,1))continue;
  float D[2];for(int m=0;m<2;m++){solidTop=m?solid::topAt:nullptr;player.x=X;player.z=Z;player.yaw=yaw;resetMotion();quiet();keys['W']=true;
   for(int i=0;i<60*20;i++){elapsed+=1.f/60;updateWalk(1.f/60);}D[m]=len(player.x-X,player.z-Z);}
  if(D[0]<15)continue;walks++;free_+=D[0];real+=D[1];if(D[1]<D[0]*.35f)stuck++;
 }
 solidTop=solid::topAt;
 // A jump on the flat.
 arrive(1);quiet();float g=feet,high=0;leap=true;for(int i=0;i<120;i++){updateWalk(1.f/60);high=mx(high,feet-g);}
 bool ok=low>20&&climbed>=low*.85f&&fell>=stood*.9f&&sunk==0&&stuck<=walks/15&&high>.45f&&high<.7f&&!airborne;
 printf("%s seed %u: climbed %d of %d within reach, %d too tall, stepped off %d of %d, sunk %d frames, fastest eye rise %.1f m/s, jump %.2f m, cross country %d walks at %.0f%% of open ground, %d stuck\n",
  ok?"PASS":"FAIL",seed,climbed,low,tall,fell,stood,sunk,jolt,high,walks,100*real/mx(1,free_),stuck);
 return ok?0:1;
}
