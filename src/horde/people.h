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
struct Person{char name[17];V3 J[bonesN];Lod lod[4];float leg,sole,toe;V3 eye;float lipY;};
constexpr int peopleN=32;static Person people[peopleN];static int castN=7;
static bool human=false; // real people, each whole and different; otherwise the older seven, reshaped by numbers
static std::vector<Vert> vtx;static std::vector<unsigned> idx;static bool ready=false;
struct Clip{std::string name;float time;V3 v;std::vector<float> d;float speed()const{return size(v)*.87f;}};
constexpr int steps_=48,kinds=4,wide=88;static std::vector<Clip> clips;enum{Sway,Shuffle,Hurry,Jog,Run,Sprint,clipsN};
}
#include "sculpt.h"
#include "crown.h"
namespace horde{
static bool read(const std::string&dir){
 FILE*f=fopen((dir+"/horde.bin").c_str(),"rb");if(!f)return false;char m[4];unsigned n[3];bool ok=fread(m,4,1,f)==1&&(!memcmp(m,"HRD1",4)||!memcmp(m,"HRD2",4))&&fread(n,12,1,f)==1&&n[0]>0&&n[0]<=peopleN&&n[1]==4&&n[2]==bonesN;if(ok){human=m[3]=='2';castN=int(n[0]);ok=human||castN==7;}
 for(int who_=0;who_<castN&&ok;who_++){auto&p=people[who_];ok=fread(p.name,16,1,f)==1&&fread(p.J,sizeof p.J,1,f)==1&&(!human||fread(&p.eye,12,1,f)==1);p.name[16]=0;for(auto&l:p.lod){unsigned c[3];ok=ok&&fread(c,12,1,f)==1;l={(int)c[0],(int)c[1],(int)c[2],0,0};}
  p.leg=size(p.J[LThigh]-p.J[LCalf])+size(p.J[LCalf]-p.J[LFoot]);p.sole=p.J[LFoot].y;p.toe=p.J[LToe].y;}
 for(int who_=0;who_<castN;who_++)for(auto&l:people[who_].lod){if(!ok)break;l.base=(int)vtx.size();l.first=(int)idx.size();
  if(l.ns<0||l.nh<0||l.ns%3||l.nh%3||l.nv<0||l.nv>100000||l.ns>400000||l.nh>400000-l.ns){ok=false;break;}
  int ni=l.ns+l.nh;vtx.resize(vtx.size()+l.nv);idx.resize(idx.size()+ni);ok=fread(&vtx[l.base],36,l.nv,f)==(size_t)l.nv&&fread(&idx[l.first],4,ni,f)==(size_t)ni;for(int i=0;i<ni;i++){if(idx[l.first+i]>=unsigned(l.nv)){ok=false;break;}idx[l.first+i]+=l.base;}}
 fclose(f);if(!ok)return false;
 if(human){
  // Measure the seam on the source face before refining or sculpting.
  // Both dental arches and the facial masks share this local height.
  for(int i=0;i<castN;i++){
   auto &p=people[i];const auto &l=p.lod[0];float sum=0;int count=0;
   for(int j=l.base;j<l.base+l.nv;j++){
    const auto &v=vtx[j];
    if(v.u>.70f&&v.v>.2013f&&v.v<.2027f&&absf(v.x)<.001f&&v.z-p.J[Head].z>.092f){
     sum+=v.y-p.J[Head].y;count++;
    }
   }
   p.lipY=count==2?.5f*sum:(p.J[Head].z<0?.025f:.021f);
  }
  roundSkulls();sculptCast();
 }
 // This pair of wide trousers has isolated pelvis influences at the
 // shins. Bind each cuff to its own leg at every LOD before GPU upload.
 if(!human)for(auto& l:people[1].lod)for(int i=l.base;i<l.base+l.nv;i++){
  auto& v=vtx[i];if(v.y>.66f||v.y<.145f)continue;
  int leg=v.x>0?LThigh:RThigh;
  for(int j=0;j<4;j++)if(v.share[j]&&(v.bone[j]<leg||v.bone[j]>leg+3))
   v.bone[j]=leg+(v.y<people[1].J[LCalf].y?1:0);
 }
 // Split the few triangles welded across both hems along their centre.
 if(!human)for(auto& l:people[1].lod)for(int i=l.first;i<l.first+l.ns;i+=3){
  int positive=0;float top=0;
  for(int k=0;k<3;k++){auto& v=vtx[idx[i+k]];positive+=v.x>=0;top=mx(top,v.y);}
  if(top>.62f||positive==0||positive==3)continue;
  for(int k=0;k<3;k++){
   auto& index=idx[i+k];Vert v=vtx[index];if((v.x>=0)==(positive>=2))continue;
   v.x=-v.x;for(int j=0;j<4;j++)if(v.share[j]&&v.bone[j]>=LThigh)v.bone[j]+=positive>=2?-4:4;
   index=vtx.size();vtx.push_back(v);
  }
 }
 f=fopen((dir+"/moves.bin").c_str(),"rb");if(!f)return false;ok=fread(m,4,1,f)==1&&!memcmp(m,"MOV2",4)&&fread(n,12,1,f)==1&&n[0]==clipsN&&n[1]==kinds&&n[2]==steps_;
 for(int i=0;i<clipsN&&ok;i++){Clip c;char s[17]={};ok=fread(s,16,1,f)==1&&fread(&c.time,4,1,f)==1&&fread(&c.v,12,1,f)==1;c.name=s;c.d.resize(size_t(kinds)*steps_*wide);ok=ok&&fread(c.d.data(),4,c.d.size(),f)==c.d.size();clips.push_back(c);}
 fclose(f);
 if(ok&&!armed::motion::load(dir))fprintf(stderr,"Veyra: using base gaits, motion.bin unavailable or invalid\n");
 return ok;}
struct Still_{V3 hip;float clear;Q q[bonesN];};
static void at(const Clip&c,int kind,float phase,Still_&o){
 float f=(phase-fl(phase))*steps_;int i=int(f)%steps_;f-=int(f);const float*a=&c.d[(size_t(kind)*steps_+i)*wide],*b=&c.d[(size_t(kind)*steps_+(i+1)%steps_)*wide];
 o.hip={mix(a[0],b[0],f),mix(a[1],b[1],f),mix(a[2],b[2],f)};o.clear=mix(a[3],b[3],f);
 for(int k=0;k<bonesN;k++){const float*p=a+4+k*4,*q=b+4+k*4;float s=p[0]*q[0]+p[1]*q[1]+p[2]*q[2]+p[3]*q[3]<0?-1:1,x=mix(p[0],q[0]*s,f),y=mix(p[1],q[1]*s,f),z=mix(p[2],q[2]*s,f),w=mix(p[3],q[3]*s,f),l=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);o.q[k]={x*l,y*l,z*l,w*l};}}
static Q near_(Q a,Q b,float t){float s=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-t:t,p=1-t,x=a.x*p+b.x*s,y=a.y*p+b.y*s,z=a.z*p+b.z*s,w=a.w*p+b.w*s,l=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);return{x*l,y*l,z*l,w*l};} // quick, good for small turns
static void mix_(Still_&a,const Still_&b,float t){if(t<=0)return;a.hip=lerp(a.hip,b.hip,t);a.clear=mix(a.clear,b.clear,t);for(int k=0;k<bonesN;k++)a.q[k]=near_(a.q[k],b.q[k],t);}
}
