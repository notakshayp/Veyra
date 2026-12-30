#include "src/ridgeline.h"
#include <cstdio>
int main(int argc,char**argv){
 seed=argc>1?U(strtoul(argv[1],nullptr,10)):7321;
 makeWorld();grow();ridgeline::build();
 int tested=0,hidden=0,errors=0;
 for(int station:{0,1,2,3,4,5}){
  arrive(station);float ex=player.x,ez=player.z,ey=ground(ex,ez)+1.7f;
  for(int i=0;i<woods;i++){
   auto&t=grove[i];float dx=t.x-ex,dz=t.z-ez,d=len(dx,dz);
   if(d<128||t.s<d*.0065f)continue;
   tested++;
   if(!ridgeline::blocked(t.x,t.z,t.y+1.32f*t.s,d,ey))continue;
   hidden++;
   for(int s:{-1,1}){
    bool hit=false;
    for(float f:{.25f,.5f,.75f}){
     float off=s*mix(4.f,t.s*.66f,f);
     float h=ground(ex+dx*f+dz*off/d,ez+dz*f-dx*off/d);
     if(h>mix(ey+6,t.y+t.s*1.2f,f)+1)hit=true;
    }
    if(!hit)errors++;
   }
  }
 }
 printf("seed %u, %d of %d potential crowns occluded, %d guard failures\n",seed,hidden,tested,errors);
 return !hidden||errors;
}
