#pragma once
// The weapons' models and animations, read once from armed/kit.bin, and a small
// player for them. Rigid turns are quaternions; space is x right, y up, z back.
#include <vector>
#include <unordered_map>
#include <string>
#include <cstring>
#include <cstdio>
namespace armed{
struct V3{float x=0,y=0,z=0;V3 operator+(V3 b)const{return{x+b.x,y+b.y,z+b.z};}V3 operator-(V3 b)const{return{x-b.x,y-b.y,z-b.z};}V3 operator*(float k)const{return{x*k,y*k,z*k};}};
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}static V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float size(V3 a){return __builtin_sqrtf(dot(a,a));}static V3 unit(V3 a){float l=size(a);return l>1e-9f?a*(1/l):V3{0,1,0};}static V3 lerp(V3 a,V3 b,float t){return a+(b-a)*t;}
struct Q{float x=0,y=0,z=0,w=1;Q operator*(Q b)const{return{w*b.x+x*b.w+y*b.z-z*b.y,w*b.y-x*b.z+y*b.w+z*b.x,w*b.z+x*b.y-y*b.x+z*b.w,w*b.w-x*b.x-y*b.y-z*b.z};}Q back()const{return{-x,-y,-z,w};}
 V3 turn(V3 v)const{V3 u{x,y,z},t=cross(u,v)*2;return v+t*w+cross(u,t);}};
static Q spin(V3 axis,float a){float s=sin(a*.5f);axis=unit(axis);return{axis.x*s,axis.y*s,axis.z*s,(float)cos(a*.5f)};}
static Q angles(float pitch,float yaw,float roll){return spin({0,1,0},yaw)*spin({1,0,0},pitch)*spin({0,0,1},roll);}
static Q slerp(Q a,Q b,float t){float d=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w,s=d<0?-1:1;d=absf(d);float p=1-t,q=t;if(d<.9995f){float o=acos(d),k=1/sin(o);p=sin((1-t)*o)*k;q=sin(t*o)*k;}q*=s;Q r{a.x*p+b.x*q,a.y*p+b.y*q,a.z*p+b.z*q,a.w*p+b.w*q};float l=1/__builtin_sqrtf(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w);return{r.x*l,r.y*l,r.z*l,r.w*l};}
struct Pose{V3 p;Q q;V3 at(V3 v)const{return p+q.turn(v);}Pose operator*(Pose b)const{return{at(b.p),q*b.q};}Pose back()const{Q i=q.back();return{i.turn(p)*-1,i};}};
static Pose blend(Pose a,Pose b,float t){return{lerp(a.p,b.p,t),slerp(a.q,b.q,t)};}
struct Vert{float x,y,z;signed char n[4],t[4];float u,v;unsigned char bone[4],share[4];};static_assert(sizeof(Vert)==36,"weapon vertex");
struct Part{char name[17];int mat,nv,ni,first,base;};
struct Rig{std::vector<std::string> bone;int nb=0,nf=0;std::vector<float> inv,frames;
 int find(const char*n)const{for(int i=0;i<nb;i++)if(bone[i]==n)return i;return 0;}
 Pose key(int f,int b)const{const float*k=&frames[size_t(f)*nb*7+b*7];return{{k[0],k[1],k[2]},{k[3],k[4],k[5],k[6]}};}
 // Between two recorded frames the motion follows a curve through its
 // neighbours, never reaching outside the stretch lo..hi being played.
 void sample(float f,Pose*out,float lo=0,float hi=1e9f)const{int a=mx(0,int(lo)),z=int(mn(nf-1,hi+.001f));f=clamp(f,a,mx(a,z-.001f));int i=int(f);f-=i;int j0=i>a?i-1:i,j2=i<z?i+1:i,j3=i+2<=z?i+2:j2;float g=f*f,h=g*f,w0=-.5f*h+g-.5f*f,w1=1.5f*h-2.5f*g+1,w2=-1.5f*h+2*g+.5f*f,w3=.5f*h-.5f*g;
  for(int b=0;b<nb;b++){const float*p[4]={&frames[size_t(j0)*nb*7+b*7],&frames[size_t(i)*nb*7+b*7],&frames[size_t(j2)*nb*7+b*7],&frames[size_t(j3)*nb*7+b*7]};float o[7];for(int k=0;k<7;k++)o[k]=w0*p[0][k]+w1*p[1][k]+w2*p[2][k]+w3*p[3][k];float l=1/__builtin_sqrtf(o[3]*o[3]+o[4]*o[4]+o[5]*o[5]+o[6]*o[6]);out[b]={{o[0],o[1],o[2]},{o[3]*l,o[4]*l,o[5]*l,o[6]*l}};}}};
static std::vector<Part> parts;static std::vector<Vert> verts;static std::vector<unsigned> index_;constexpr int flame=5,gunsN=6;static const char*const rigNames[gunsN]={"rifle","pistol","ak","shotgun","smg","flame"};static Rig rigs[gunsN];static bool loaded=false;
#include "projector.h"
#include "signal.h"
#include "rail.h"
static bool loadKit(const std::string&dir){
 FILE*f=fopen((dir+"/kit.bin").c_str(),"rb");if(!f)return false;char m[4];unsigned n[2];bool ok=fread(m,4,1,f)==1&&!memcmp(m,"KIT2",4)&&fread(n,8,1,f)==1&&n[0]<64&&n[1]>=2&&n[1]<=gunsN;
 parts.assign(ok?n[0]:0,Part());for(auto&p:parts){unsigned c[3];char s[16];ok=ok&&fread(s,16,1,f)==1&&fread(c,12,1,f)==1;memcpy(p.name,s,16);p.name[16]=0;p.mat=c[0];p.nv=c[1];p.ni=c[2];}
 unsigned r[gunsN][2]={};int slot[gunsN]={};const int many=ok?int(n[1]):0;for(int k=0;k<many&&ok;k++){char s[17]={};ok=fread(s,16,1,f)==1&&fread(r[k],8,1,f)==1;slot[k]=-1;for(int i=0;i<gunsN;i++)if(!strcmp(s,rigNames[i]))slot[k]=i;ok=ok&&slot[k]>=0;}
 for(auto&p:parts){if(!ok)break;p.base=(int)verts.size();p.first=(int)index_.size();verts.resize(verts.size()+p.nv);index_.resize(index_.size()+p.ni);ok=fread(&verts[p.base],36,p.nv,f)==(size_t)p.nv&&fread(&index_[p.first],4,p.ni,f)==(size_t)p.ni;for(int i=0;i<p.ni;i++)index_[p.first+i]+=p.base;}
 for(int k=0;k<many&&ok;k++){auto&g=rigs[slot[k]];g.nb=r[k][0];g.nf=r[k][1];ok=g.nb<=52;for(int b=0;b<g.nb&&ok;b++){char s[17]={};ok=fread(s,16,1,f)==1;g.bone.push_back(s);}
  g.inv.resize(g.nb*12);g.frames.resize(size_t(g.nb)*g.nf*7);ok=ok&&fread(g.inv.data(),4,g.inv.size(),f)==g.inv.size()&&fread(g.frames.data(),4,g.frames.size(),f)==g.frames.size();}
 fclose(f);if(!ok)return false;signalPistol(dir);if(!projector(dir))return false;fitRailLights();return true;}
// A weight on a spring. How fast it swings and how soon it settles are given
// in plain terms, and long frames are cut up, so it can never blow up.
struct Spring{float x=0,v=0;void go(float to,float speed,float settle,float dt){for(int n=1+int(dt*240),i=0;i<n;i++){float h=dt/n;v+=(speed*speed*(to-x)-2*settle*speed*v)*h;x+=v*h;}}};
struct Spring3{Spring a,b,c;void go(V3 t,float s,float d,float dt){a.go(t.x,s,d,dt);b.go(t.y,s,d,dt);c.go(t.z,s,d,dt);}V3 at()const{return{a.x,b.x,c.x};}void hit(V3 v){a.v+=v.x;b.v+=v.y;c.v+=v.z;}};
}
