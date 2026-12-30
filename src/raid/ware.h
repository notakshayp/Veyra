#pragma once
// Crystal: a mesh of thorns and the two rows that say where it stands.
#include "../armed/soldier.h"
namespace ware{
using armed::V3;using armed::Q;using armed::Vert;using armed::unit;using armed::cross;using armed::dot;
enum{Ruby=4};constexpr int most=2,wideT=8,unitWare=67,unitWareWas=68;struct Body{std::vector<Vert> v[1];std::vector<unsigned> t[1];};
static U prog,rowsT[2];static V3 anchor,anchorWas;static bool ready=false;
static void thorn(Body&B,int bone,V3 a,V3 dir,float len,float r,int stuff,float curve=0,V3 bow={0,-1,0},int top=0,int sides=6){ // a tooth, a claw or a crystal
 dir=unit(dir);V3 x=unit(cross(absf(dir.y)<.9f?V3{0,1,0}:V3{1,0,0},dir)),y=cross(dir,x);bool gem=stuff==Ruby;const int rings=gem?3:4;for(int l=0;l<1;l++){auto&V=B.v[l];auto&T=B.t[l];int n=l==0?sides:gem?sides:4;unsigned base=(unsigned)V.size();
  for(int k=0;k<=rings;k++){float s=float(k)/rings,rad=gem?(k==0?.55f:k==1?1.f:k==2?.86f:0.f):(1-s)*(1+.35f*s),at_=gem?(k==0?-.15f:k==1?.12f:k==2?.68f:1.f):s;V3 c=a+dir*(len*at_)+bow*(curve*len*at_*at_);
   for(int i=0;i<n;i++){float q=TAU*(i+.5f*(k&1)*(gem?0:1))/n;V3 d=x*(float)cos(q)+y*(float)sin(q),p=c+d*(r*rad),nn=unit(d+dir*(gem?(k<2?0:.6f):.25f));Vert o{};o.x=p.x;o.y=p.y;o.z=p.z;o.n[0]=(signed char)(127*nn.x);o.n[1]=(signed char)(127*nn.y);o.n[2]=(signed char)(127*nn.z);o.n[3]=(signed char)(127*clamp(.35f+s*1.2f));o.t[1]=60;o.bone[0]=(unsigned char)bone;o.share[0]=255;o.u=stuff;o.v=s;V.push_back(o);}}
  for(int k=0;k<rings;k++)for(int i=0;i<n;i++){unsigned p=base+k*n+i,q=base+k*n+(i+1)%n;for(unsigned j:{p,q,p+n,q,q+n,p+n})T.push_back(j);}}}
static void load(){if(ready)return;prog=program(ware_vert,ware_frag);glGenTextures(2,rowsT);static float none[wideT*most*4];for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitWare+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,wideT,most,0,GL_RGBA,GL_FLOAT,none);}glActiveTexture(GL_TEXTURE0);ready=true;}
static void bind_(){use(prog);glUniform1i(glGetUniformLocation(prog,"rows"),unitWare);glUniform1i(glGetUniformLocation(prog,"rowsWas"),unitWareWas);glUniform4f(glGetUniformLocation(prog,"stood"),anchor.x,0,anchor.z,armed::man::shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),anchorWas.x,0,anchorWas.z,0);for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitWare+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);}}
static U program_(){return ready?prog:~0u;}
}
