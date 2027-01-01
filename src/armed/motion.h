#pragma once
// Common 21-body-joint bake. Local X left, Y up, Z forward. See tools/bake-ajian.py.
#include "rig.h"
namespace armed::motion {
enum Take { Jog, Sprint, Brake, Reverse, Sidestep, Trip, Catch, Jump, Count };
constexpr int frames=48;
struct Frame { V3 hip;float clear;Q q[21];V3 leg[4]; };
static_assert(sizeof(Frame)==400&&Count<=8);
static Frame bank[Count][frames];
static bool available=false;
static bool load(const std::string& dir){
 available=false;
 FILE* f=fopen((dir+"/motion.bin").c_str(),"rb");if(!f)return false;
 unsigned h[4];
 bool ok=fread(h,sizeof h,1,f)==1&&!memcmp(h,"AJM1",4)&&h[1]==Count&&h[2]==frames&&h[3]==100&&
         fread(bank,sizeof bank,1,f)==1&&fgetc(f)==EOF;
 fclose(f);
 if(!ok)return false;
 for(auto& track:bank)for(auto& a:track){
  auto sane=[](V3 v){return dot(v,v)<9.f;};
  if(!sane(a.hip)||!(a.clear>=0&&a.clear<1))return false;
  for(auto v:a.leg)if(!sane(v))return false;
  for(auto q:a.q){
   float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
   if(!(n>.998f&&n<1.002f))return false;
  }
 }
 available=true;return true;
}
struct Sample {
 const Frame *a,*b;float f;
 Sample(Take take,float t){
  bool loop=take==Jog||take==Sprint;
  float x=loop?(t-fl(t))*frames:clamp(t)*(frames-1);
  int i=int(x);f=x-i;i=i<frames?i:0;
  a=&bank[take][i];b=i+1<frames?a+1:loop?bank[take]:a;
 }
 V3 hip()const{return lerp(a->hip,b->hip,f);}
 V3 leg(int i)const{return lerp(a->leg[i],b->leg[i],f);}
 Q joint(int j,bool mirror=false)const{
  // Reflect across the sagittal plane and swap four-joint limb chains.
  if(mirror&&j>=5)j=((j-5)&4)?j-4:j+4;
  Q p=a->q[j],q=b->q[j];
  float k=p.x*q.x+p.y*q.y+p.z*q.z+p.w*q.w<0?-f:f;
  float x=(1-f)*p.x+k*q.x,y=(1-f)*p.y+k*q.y,z=(1-f)*p.z+k*q.z,w=(1-f)*p.w+k*q.w;
  float r=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);
  return {x*r,mirror?-y*r:y*r,mirror?-z*r:z*r,w*r};
 }
};
// Trigger once on a real deceleration. A hard stop never changes input speed.
struct Stop {
 float age=1,peak=0,weight=0;bool mirror=false;
 float update(float speed,float dt,float phase,bool allow){
  if(!allow){*this=Stop{};return 0;}
  age=mn(1,age+dt);
  if(age>=.39f&&peak>3.3f&&speed<peak*.64f){
   age=0;weight=sm(3.3f,6.2f,peak);mirror=phase>.5f;peak=0;
  }
  peak=mx(speed,peak-dt*5.f);
  float t=clamp(age/.39f);
  return weight*sm(0,.24f,t)*sm(1,.54f,t)*(1-sm(2.3f,5.f,speed));
 }
 float phase()const{return clamp(age/.39f);}
};
}
