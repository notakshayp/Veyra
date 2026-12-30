#pragma once
// The dead: seven people, each in four weights, all on the same 21 bones, and
// the recorded steps that move them. Turns are kept as in the recordings, from
// a figure standing with arms straight out: x left, y up, z the way it faces.
#include "../armed/soldier.h"
namespace horde{
using armed::V3;using armed::Q;using armed::Pose;using armed::Vert;using armed::unit;using armed::cross;using armed::dot;using armed::lerp;using armed::slerp;using armed::spin;using armed::size;
enum Bone{Hips,Spine,Chest,Neck,Head,LClav,LUp,LFore,LHand,RClav,RUp,RFore,RHand,LThigh,LCalf,LFoot,LToe,RThigh,RCalf,RFoot,RToe,bonesN};
static const int parent[bonesN]={-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19};
struct Lod{int nv,ns,nh,first,base;};
struct Person{char name[17];V3 J[bonesN];Lod lod[4];float leg,sole,toe;};
constexpr int peopleN=7;static Person people[peopleN];static std::vector<Vert> vtx;static std::vector<unsigned> idx;static bool ready=false;
struct Clip{std::string name;float time;V3 v;std::vector<float> d;float speed()const{return size(v)*.87f;}};
constexpr int steps_=48,kinds=4,wide=88;static std::vector<Clip> clips;enum{Sway,Shuffle,Hurry,Jog,Run,Sprint,clipsN};
static bool read(const std::string&dir){
 FILE*f=fopen((dir+"/horde.bin").c_str(),"rb");if(!f)return false;char m[4];unsigned n[3];bool ok=fread(m,4,1,f)==1&&!memcmp(m,"HRD1",4)&&fread(n,12,1,f)==1&&n[0]==peopleN&&n[1]==4&&n[2]==bonesN;
 for(auto&p:people){if(!ok)break;ok=fread(p.name,16,1,f)==1&&fread(p.J,sizeof p.J,1,f)==1;p.name[16]=0;for(auto&l:p.lod){unsigned c[3];ok=ok&&fread(c,12,1,f)==1;l={(int)c[0],(int)c[1],(int)c[2],0,0};}
  p.leg=size(p.J[LThigh]-p.J[LCalf])+size(p.J[LCalf]-p.J[LFoot]);p.sole=p.J[LFoot].y;p.toe=p.J[LToe].y;}
 for(auto&p:people)for(auto&l:p.lod){if(!ok)break;l.base=(int)vtx.size();l.first=(int)idx.size();int ni=l.ns+l.nh;if(l.nv<0||ni<0||l.nv>100000||ni>400000){ok=false;break;}vtx.resize(vtx.size()+l.nv);idx.resize(idx.size()+ni);ok=fread(&vtx[l.base],36,l.nv,f)==(size_t)l.nv&&fread(&idx[l.first],4,ni,f)==(size_t)ni;for(int i=0;i<ni;i++)idx[l.first+i]+=l.base;}
 fclose(f);if(!ok)return false;
 f=fopen((dir+"/moves.bin").c_str(),"rb");if(!f)return false;ok=fread(m,4,1,f)==1&&!memcmp(m,"MOV2",4)&&fread(n,12,1,f)==1&&n[0]==clipsN&&n[1]==kinds&&n[2]==steps_;
 for(int i=0;i<clipsN&&ok;i++){Clip c;char s[17]={};ok=fread(s,16,1,f)==1&&fread(&c.time,4,1,f)==1&&fread(&c.v,12,1,f)==1;c.name=s;c.d.resize(size_t(kinds)*steps_*wide);ok=ok&&fread(c.d.data(),4,c.d.size(),f)==c.d.size();clips.push_back(c);}
 fclose(f);return ok;}
struct Still_{V3 hip;float clear;Q q[bonesN];};
static void at(const Clip&c,int kind,float phase,Still_&o){
 float f=(phase-fl(phase))*steps_;int i=int(f)%steps_;f-=int(f);const float*a=&c.d[(size_t(kind)*steps_+i)*wide],*b=&c.d[(size_t(kind)*steps_+(i+1)%steps_)*wide];
 o.hip={mix(a[0],b[0],f),mix(a[1],b[1],f),mix(a[2],b[2],f)};o.clear=mix(a[3],b[3],f);
 for(int k=0;k<bonesN;k++){const float*p=a+4+k*4,*q=b+4+k*4;float s=p[0]*q[0]+p[1]*q[1]+p[2]*q[2]+p[3]*q[3]<0?-1:1,x=mix(p[0],q[0]*s,f),y=mix(p[1],q[1]*s,f),z=mix(p[2],q[2]*s,f),w=mix(p[3],q[3]*s,f),l=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);o.q[k]={x*l,y*l,z*l,w*l};}}
static Q near_(Q a,Q b,float t){float s=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-t:t,p=1-t,x=a.x*p+b.x*s,y=a.y*p+b.y*s,z=a.z*p+b.z*s,w=a.w*p+b.w*s,l=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);return{x*l,y*l,z*l,w*l};} // quick, good for small turns
static void mix_(Still_&a,const Still_&b,float t){if(t<=0)return;a.hip=lerp(a.hip,b.hip,t);a.clear=mix(a.clear,b.clear,t);for(int k=0;k<bonesN;k++)a.q[k]=near_(a.q[k],b.q[k],t);}
}
