// clang++ -std=c++17 -O2 tools/footprint-test.cpp -o build/footprint-test
#include "../src/footprint.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main(){
 int tested=0,rejected=0;
 for(float yaw:{0.f,.37f,2.74f,-2.f})
 for(int tilt=-89;tilt<90;tilt+=2){
  float pitch=tilt*.01745329252f;
  float a=cosf(yaw),b=sinf(yaw),c=cosf(pitch),s=sinf(pitch);
  float axis[]={b*c,s,-a*c};
  for(int i=-6;i<=6;i++)
  for(float aspect:{1.f,1.59f,2.33f,3.55f})
  for(float lens:{.29f,.568f,1.32f,1.74f,2.2f}){
   bool lamp=i==0&&lens==1.32f;
   float roll=.22f*i;
   auto view=lamp?ViewWedge::lamp(axis):ViewWedge::camera(yaw,pitch,roll,lens,aspect);
   // Project points on the boundary independently using the shader basis.
   for(float u:{-1.f,0.f,1.f})for(float v:{-1.f,0.f,1.f}){
    float x=u*lens*(lamp?1.f:aspect),y=v*lens;
    float right=x*cosf(roll)-y*sinf(roll);
    float forward=c-s*(x*sinf(roll)+y*cosf(roll));
    float dx=forward*b+right*a,dz=-forward*a+right*b;
    assert(view.intersects(dx,dz,.0001f));
    // Centre outside, edge touching the frustum.
    assert(view.intersects(dx+.3f,dz-.4f,.5001f));
    tested++;
   }
   if(!view.intersects(-b,a,.001f))rejected++;
  }
 }
 assert(rejected>0);
 std::printf("%d boundary samples retained, %d behind-camera rejects\n",tested,rejected);
}
