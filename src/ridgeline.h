#pragma once
#include "plants.h"
// A conservative lower envelope. At a witness on the line of sight,
// every sample contributing to the terrain must clear the highest
// possible ray, including the eye's movement before the next gather.
// No test under a cave roof or at a mouth. Never cull a shadow caster.
namespace ridgeline {
constexpr int side=(N-1)/4;
static float floor16[side*side],floor80[side*side];
static bool ready;
static void build(){
 for(int z=0;z<side;z++)for(int x=0;x<side;x++){
  float h=1e6f;
  for(int j=0;j<=4;j++)for(int i=0;i<=4;i++)h=mn(h,H[(4*z+j)*N+4*x+i]);
  floor16[z*side+x]=h;
 }
 for(int z=2;z<side-2;z++)for(int x=2;x<side-2;x++){
  float low=1e6f;
  for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)low=mn(low,floor16[(z+j)*side+x+i]);
  floor80[z*side+x]=low;
 }
 ready=true;
}
inline bool blocked(float x,float z,float top,float distance,float eyeY){
 if(!ready||distance<128)return false;
 float dx=x-player.x,dz=z-player.z;
 // Use only terrain within 720 m, where even the coarser transition
 // rings sample well inside the 32 m guard around a witness tile.
 for(float f:{.25f,.5f,.75f}){
  if(f*distance>720)break;
  float sx=player.x+dx*f,sz=player.z+dz*f;
  int i=fl((sx+L)/16),j=fl((sz+L)/16);
  if(i<2||j<2||i>=side-2||j>=side-2)continue;
  float low=floor80[j*side+i];
  if(low<mix(eyeY+10,top,f)+8)continue;
  bool rock=false;
  for(int h=0;h<2;h++){
   auto& a=hollows::site[h];auto& box=hollows::extent[h];
   if(sx>a.x+box.u0-50&&sx<a.x+box.u1+50&&sz>a.z-box.t1-50&&sz<a.z-box.t0+50)rock=true;
  }
  if(!rock)return true;
 }
 return false;
}
}
