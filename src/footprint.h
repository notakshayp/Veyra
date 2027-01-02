#pragma once
#include <cmath>

// Horizontal projection of a perspective frustum. Bound all four rolled
// corners, independently of the elevation of the terrain beneath them.
struct ViewWedge {
 float x,z,slope,edge;
 ViewWedge(float fx,float fz,float width,float depth):
     x(fx),z(fz),slope(depth>.03f?width/depth:-1.f),edge(sqrtf(1+slope*slope)){}
 static ViewWedge camera(float yaw,float pitch,float roll,float vertical,float aspect){
  float horizontal=vertical*aspect,c=fabsf(cosf(roll)),s=fabsf(sinf(roll));
  return {sinf(yaw),-cosf(yaw),horizontal*c+vertical*s,
          cosf(pitch)-fabsf(sinf(pitch))*(vertical*c+horizontal*s)};
 }
 // Match lampSpace in common.glsl. A steeply tilted light, like a camera
 // aimed down at the ground, may see in every horizontal direction.
 static ViewWedge lamp(const float* axis){
  float h=sqrtf(axis[0]*axis[0]+axis[2]*axis[2]);
  if(h<.05f)return {0,0,1,-1};
  return {axis[0]/h,axis[2]/h,1.32f,h-1.32f*fabsf(axis[1])};
 }
 bool intersects(float dx,float dz,float radius)const{
  if(slope<0)return true;
  float d=dx*x+dz*z;
  return d>=-radius&&fabsf(dx*z-dz*x)<=slope*d+edge*radius;
 }
};
