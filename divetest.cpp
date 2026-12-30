#include "src/connect.h"
// Dive while looking down, stay under, then let go and float back up.
int main(int argc,char**argv){if(argc>1)seed=U(strtoul(argv[1],nullptr,10));makeWorld();survey::registerTrees();int bad=0;
 for(int place:{1,2})for(int hz:{20,60,120}){arrive(place);auto&p=player;p.yaw=place==1?PI*.5f:0;keys['W']=true;float dt=1.f/hz,deep=0,minClear=9;
  for(int n=0;n<90*hz&&waterAt(p.x,p.z)-ground(p.x,p.z)<6;n++){elapsed+=dt;updateWalk(dt);}
  p.pitch=-.7f;for(int n=0;n<8*hz;n++){elapsed+=dt;updateWalk(dt);deep=mx(deep,waterAt(p.x,p.z)-eyeHeight);minClear=mn(minClear,eyeHeight-ground(p.x,p.z));}
  float under=submerged;keys['W']=false;float t=0;for(;t<40&&dive>0;t+=dt){elapsed+=dt;updateWalk(dt);}
  for(int n=0;n<3*hz;n++){elapsed+=dt;updateWalk(dt);}
  float up=eyeHeight-waterAt(p.x,p.z);bool ok=deep>1.5f&&under>.99f&&minClear>.3f&&submerged==0&&absf(up-.37f)<.08f;bad+=!ok;
  printf("%s %s %d Hz deepest %.2f m, clearance %.2f m, surfaced in %.1f s at %.2f m\n",ok?"PASS":"FAIL",places[place].name,hz,deep,minClear,t,up);p.pitch=0;}
 return bad;}
