#pragma once
// The pale people. Nobody modelled them: a number becomes a skeleton, the
// skeleton is given flesh and a face as one smooth volume, and the surface of
// that volume is found and hung on the same bones. Another number, somebody else. Their own space: x left, y up, z ahead.
#include "../armed/soldier.h"
#include <thread>
#include <unordered_map>
#include <functional>
#include <mutex>
#include <atomic>
#include <algorithm>
namespace brood{
using armed::V3;using armed::Q;using armed::Pose;using armed::Vert;using armed::unit;using armed::cross;using armed::dot;using armed::lerp;using armed::slerp;using armed::spin;using armed::size;
enum Kind{Walker,Caller,kindsN};static const char*const names[kindsN]={"walker","screamer"};
constexpr int boneMax=64,lods=4,bodiesN=16; // sixteen are grown for each island; dress, colouring, build and features differ again from one to the next
struct Prim{int bone;V3 a,b;float r0,r1,swell,k;V3 flat;bool cut;float gore;int form=0,stage=0;V3 X,Y,Z;}; // form 1: an egg of radii flat; 2: the gap between two lids; stage 1: laid on after stage 0 was cut
struct Limb{int b[3];V3 tip,knee;float phase,lift;bool front;};
struct Lod{int first=0,n=0;};
struct Body{Kind kind=Walker;int nb=0,parent[boneMax]={};V3 J[boneMax];float soft[boneMax]={};std::vector<Prim> flesh;std::vector<Limb> limbs;
 int spine[4]={},spineN=0,neck[2]={},neckN=0,head=0,jaw=-1,jaw2=-1,arm[2]={-1,-1};unsigned char finger[boneMax]={};
 bool man=false;V3 hO,hX,hU,hF;float hS=1,hair=0,bald=0,splitAt=0;
 V3 skin{.5f,.46f,.42f};float vein=.5f,blood=0,grain=0;float leg=1,high=1,wide=.5f;Lod lod[lods];int tris[lods]={};
 std::vector<Vert> v[lods];std::vector<unsigned> t[lods];};
static Body bodies[bodiesN];static std::vector<Vert> vtx;static std::vector<unsigned> idx;static bool ready=false;static std::atomic<bool> grown{false};static float growMs=0;
// ---- Mathematics -------------------------------------------------------------------
static float grit(int x,int y,int z){U h=U(x)*73856093u^U(y)*19349663u^U(z)*83492791u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;return (h&0xffffff)*(1.f/16777215.f);}
static float cloud(V3 p){int x=fl(p.x),y=fl(p.y),z=fl(p.z);float u=p.x-x,v=p.y-y,w=p.z-z;u=u*u*(3-2*u);v=v*v*(3-2*v);w=w*w*(3-2*w);auto l=[&](int j,int k){return mix(grit(x,y+j,z+k),grit(x+1,y+j,z+k),u);};return mix(mix(l(0,0),l(1,0),v),mix(l(0,1),l(1,1),v),w)*2-1;}
static float span(const Prim&q,V3 p){ // a cone with round ends and a belly of muscle
 if(q.form){V3 w=p-q.a;w={dot(w,q.X),dot(w,q.Y),dot(w,q.Z)};if(q.form==1){V3 n{w.x/q.flat.x,w.y/q.flat.y,w.z/q.flat.z};float k=size(n);if(k<1e-3f)return -mn(q.flat.x,mn(q.flat.y,q.flat.z));return k*(k-1)/size(V3{n.x/q.flat.x,n.y/q.flat.y,n.z/q.flat.z});}
  w=w*(1/q.r0);float side=w.x/.0125f,up=q.b.x*(1-side*side)+q.b.z*side,low=q.b.y*(1-side*side)+q.b.z*side;return mx(mx(mx(w.y-up,low-w.y),.004f-w.z),size(w)-.022f)*q.r0;}
 V3 d=p-q.a,e=q.b-q.a;d={d.x/q.flat.x,d.y/q.flat.y,d.z/q.flat.z};e={e.x/q.flat.x,e.y/q.flat.y,e.z/q.flat.z};float l=dot(e,e),t=l>1e-9f?clamp(dot(d,e)/l):0,r=mix(q.r0,q.r1,t);if(q.swell!=0){float s=__builtin_sqrtf(t)*(1-t);r+=q.swell*2.6f*s;}
 return (size(d-e*t)-r)*mn(q.flat.x,mn(q.flat.y,q.flat.z));}
struct Look{float d,gore,dark;};
static Look field(const Body&B,const int*list,int n,V3 p,bool fine=true){
 float d=1;for(int i=0;i<n;i++){auto&q=B.flesh[list[i]];if(q.cut||q.stage)continue;float e=span(q,p),h=mx(q.k-absf(d-e),0)/q.k;d=mn(d,e)-h*h*q.k*.25f;}
 if(fine&&d<.05f)d-=.0007f*cloud(p*58.f)+.0004f*cloud(p*133.f);float gore=0,dark=0;
 for(int s=0;s<(B.man?2:1);s++){if(s)for(int i=0;i<n;i++){auto&q=B.flesh[list[i]];if(q.cut||q.stage!=s)continue;float e=span(q,p),h=mx(q.k-absf(d-e),0)/q.k;d=mn(d,e)-h*h*q.k*.25f;}
 for(int i=0;i<n;i++){auto&q=B.flesh[list[i]];if(!q.cut||q.stage!=s)continue;float e=-span(q,p),h=mx(q.k-absf(d-e),0)/q.k;d=mx(d,e)+h*h*q.k*.25f;if(q.gore>=0)gore=mx(gore,q.gore*sm(-.016f,.001f,e));else dark=mx(dark,-q.gore*sm(q.stage?-.0016f:-.026f,.001f,e));}} // below nothing: not a wound but a darkness
 return{d,gore,dark};}
// ---- The surface of a volume ----------------------------------------------------------
struct Hold_{unsigned char b[4],w[4];};
static Hold_ hang(const Body&B,const unsigned char (*far_)[boneMax],V3 p){ // which bones carry this point
 float d[boneMax],r[boneMax];for(int b=0;b<B.nb;b++)d[b]=9,r[b]=.02f;for(auto&q:B.flesh)if(!q.cut){float e=span(q,p);if(e<d[q.bone]){d[q.bone]=e;r[q.bone]=mx(q.r0,q.r1);}}
 int n=0;for(int b=1;b<B.nb;b++)if(d[b]<d[n])n=b;float s=(.006f+.30f*r[n])*B.soft[n],w[boneMax];for(int b=0;b<B.nb;b++)w[b]=far_[n][b]>2?0:exp(-(d[b]-d[n])/s)*(far_[n][b]==2?.35f:1);
 Hold_ h{};float sum=0,k[4];for(int i=0;i<4;i++){int m=0;for(int b=1;b<B.nb;b++)if(w[b]>w[m])m=b;h.b[i]=(unsigned char)m;k[i]=w[m];sum+=w[m];w[m]=0;}int left=255;for(int i=3;i>0;i--){h.w[i]=(unsigned char)(255*k[i]/sum+.5f);left-=h.w[i];}h.w[0]=(unsigned char)mx(0,left);return h;}
static float bare(const Body&,int,V3);
static void nets(Body&B,int level,float h,const unsigned char (*far_)[boneMax],float from=-9,float to=9){ // from..to: only this stretch of its height
 V3 lo{9,9,9},hi{-9,-9,-9};for(auto&q:B.flesh)if(!q.cut)for(V3 e:{q.a,q.b}){float r=mx(q.r0,q.r1)+q.swell+.05f;lo={mn(lo.x,e.x-r),mn(lo.y,e.y-r),mn(lo.z,e.z-r)};hi={mx(hi.x,e.x+r),mx(hi.y,e.y+r),mx(hi.z,e.z+r)};}
 constexpr int K=8,C=K+1;const float bs=K*h;int nx=int((hi.x-lo.x)/bs)+1,ny=int((hi.y-lo.y)/bs)+1,nz=int((hi.z-lo.z)/bs)+1;const float thin=level>2?h*.24f:level>1?h*.30f:0; // far away, thin limbs are drawn a little thicker or they would vanish
 struct Block{int x,y,z;std::vector<float> f;};std::vector<Block> blocks;std::vector<int> list,all(B.flesh.size());for(size_t i=0;i<all.size();i++)all[i]=(int)i;const float half=bs*.8661f;
 std::mutex lock_m;auto scan=[&](int z0,int step){std::vector<int> list;std::vector<Block> mine;for(int z=z0;z<nz;z+=step)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){V3 c{lo.x+(x+.5f)*bs,lo.y+(y+.5f)*bs,lo.z+(z+.5f)*bs};if(c.y+bs*.5f<from||c.y-bs*.5f>to)continue;list.clear();float near_=9;for(int i:all){auto&q=B.flesh[i];float d=span(q,c);if(d<half+q.k+.05f)list.push_back(i);if(!q.cut)near_=mn(near_,d);}if(near_>half+.03f||list.empty())continue;
  if(field(B,list.data(),(int)list.size(),c,false).d<-(half+.03f))continue;Block b{x,y,z,{}};b.f.resize(C*C*C);for(int k=0;k<C;k++)for(int j=0;j<C;j++)for(int i=0;i<C;i++)b.f[(k*C+j)*C+i]=field(B,list.data(),(int)list.size(),{c.x+(i-K*.5f)*h,c.y+(j-K*.5f)*h,c.z+(k-K*.5f)*h},level<2).d-thin;mine.push_back(std::move(b));}
  std::lock_guard<std::mutex> hold(lock_m);for(auto&b:mine)blocks.push_back(std::move(b));};
 if(level<2){std::vector<std::thread> crew;for(int k=0;k<10;k++)crew.emplace_back(scan,k,10);for(auto&c:crew)c.join();std::sort(blocks.begin(),blocks.end(),[](const Block&a,const Block&b){return a.z!=b.z?a.z<b.z:a.y!=b.y?a.y<b.y:a.x<b.x;});}else scan(0,1);
 std::unordered_map<long long,int> at;auto key=[](int x,int y,int z){return ((long long)(x+4)<<42)|((long long)(y+4)<<21)|(z+4);};auto&V=B.v[level];auto&T=B.t[level];std::vector<V3> P;const int first=(int)V.size();
 for(auto&b:blocks)for(int k=0;k<K;k++)for(int j=0;j<K;j++)for(int i=0;i<K;i++){float f[8];int m=0;for(int c=0;c<8;c++){f[c]=b.f[((k+(c>>2))*C+j+(c>>1&1))*C+i+(c&1)];m|=(f[c]<0)<<c;}if(m==0||m==255)continue;
  V3 s;int n=0;static const int E[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};for(auto&e:E){float a=f[e[0]],c=f[e[1]];if((a<0)==(c<0))continue;float t=a/(a-c);V3 u{float(e[0]&1),float(e[0]>>1&1),float(e[0]>>2)},v{float(e[1]&1),float(e[1]>>1&1),float(e[1]>>2)};s=s+lerp(u,v,t);n++;}
  s=s*(1.f/n);at[key(b.x*K+i,b.y*K+j,b.z*K+k)]=(int)P.size();P.push_back({lo.x+(b.x*K+i+s.x)*h,lo.y+(b.y*K+j+s.y)*h,lo.z+(b.z*K+k+s.z)*h});}
 for(auto&b:blocks)for(int k=0;k<K;k++)for(int j=0;j<K;j++)for(int i=0;i<K;i++){float a=b.f[(k*C+j)*C+i];int X=b.x*K+i,Y=b.y*K+j,Z=b.z*K+k;
  for(int ax=0;ax<3;ax++){float c=b.f[((k+(ax==2))*C+j+(ax==1))*C+i+(ax==0)];if((a<0)==(c<0))continue;int o[4][3];for(int q=0;q<4;q++){int u=q==1||q==2?0:-1,v=q>1?0:-1;o[q][0]=ax==0?X:ax==1?X+v:X+u;o[q][1]=ax==0?Y+u:ax==1?Y:Y+v;o[q][2]=ax==0?Z+v:ax==1?Z+u:Z;}
   int id[4];bool ok=true;for(int q=0;q<4&&ok;q++){auto f=at.find(key(o[q][0],o[q][1],o[q][2]));ok=f!=at.end();if(ok)id[q]=f->second;}if(!ok)continue;if(a<0){for(int q:{0,1,2,0,2,3})T.push_back(first+id[q]);}else for(int q:{0,2,1,0,3,2})T.push_back(first+id[q]);}}
 V.resize(first+P.size());auto finish=[&](size_t from_,size_t to_){std::vector<int> list,wide;for(size_t i=from_;i<to_;i++){V3 p=P[i];const float e=.0022f;list.clear();for(int q:all)if(span(B.flesh[q],p)<B.flesh[q].k+.07f)list.push_back(q);const int*l=list.data();int n=(int)list.size();auto g=[&](V3 q){return V3{field(B,l,n,{q.x+e,q.y,q.z}).d-field(B,l,n,{q.x-e,q.y,q.z}).d,field(B,l,n,{q.x,q.y+e,q.z}).d-field(B,l,n,{q.x,q.y-e,q.z}).d,field(B,l,n,{q.x,q.y,q.z+e}).d-field(B,l,n,{q.x,q.y,q.z-e}).d};};
  V3 G=g(p);float gl=size(G);V3 nn=gl>1e-7f?G*(1/gl):V3{0,1,0};if(level<2)for(int s=0;s<2;s++){float d=field(B,l,n,p).d;d=clamp(d,-h*.6f,h*.6f);p=p-nn*d;}if(level<2){G=g(p);gl=size(G);if(gl>1e-7f)nn=G*(1/gl);}
  Look k=field(B,l,n,p);float ao=1;wide.clear();for(int q:all)if(!B.flesh[q].cut&&span(B.flesh[q],p)<.19f)wide.push_back(q);for(float s:{.015f,.04f,.09f,.17f}){float d=field(B,wide.data(),(int)wide.size(),p+nn*s,false).d;ao-=clamp((s-d)/s)*(s<.03f?.16f:.27f);}ao=clamp(ao*1.1f,.12f,1);float deep=0;{float d=field(B,l,n,p-nn*.030f,false).d;deep=clamp(1+(d-.0f)/.030f);} // thin parts let light through
  Hold_ w=hang(B,far_,p);Vert o{};o.x=p.x;o.y=p.y;o.z=p.z;o.n[0]=(signed char)(127*nn.x);o.n[1]=(signed char)(127*nn.y);o.n[2]=(signed char)(127*nn.z);o.n[3]=(signed char)(127*ao);o.t[0]=(signed char)(127*clamp(k.gore));o.t[1]=(signed char)(127*deep);float ink_=k.dark;o.t[2]=(signed char)(127*clamp(ink_));o.t[3]=(signed char)(127*clamp(bare(B,w.b[0],p),-1.f,1.f));memcpy(o.bone,w.b,4);memcpy(o.share,w.w,4);o.u=0;o.v=0;V[first+i]=o;}};
 if(P.size()<4000){finish(0,P.size());return;}std::vector<std::thread> crew;const size_t part=P.size()/10+1;for(size_t f=0;f<P.size();f+=part)crew.emplace_back(finish,f,f+part<P.size()?f+part:P.size());for(auto&c:crew)c.join();
}
// ---- Hard and wet parts -------------------------------------------------------------------
enum Stuff_{Skin_,Tooth,Eye_,Slime,Ruby,Hair};
static void thorn(Body&B,int bone,V3 a,V3 dir,float len,float r,int stuff,float curve=0,V3 bow={0,-1,0},int top=2,int sides=6){ // a tooth, a claw or a crystal
 dir=unit(dir);V3 x=unit(cross(absf(dir.y)<.9f?V3{0,1,0}:V3{1,0,0},dir)),y=cross(dir,x);bool gem=stuff==Ruby;const int rings=gem?3:4;for(int l=0;l<=top;l++){auto&V=B.v[l];auto&T=B.t[l];int n=l==0?sides:gem?sides:4;unsigned base=(unsigned)V.size();
  for(int k=0;k<=rings;k++){float s=float(k)/rings,rad=gem?(k==0?.55f:k==1?1.f:k==2?.86f:0.f):(1-s)*(1+.35f*s),at_=gem?(k==0?-.15f:k==1?.12f:k==2?.68f:1.f):s;V3 c=a+dir*(len*at_)+bow*(curve*len*at_*at_);
   for(int i=0;i<n;i++){float q=TAU*(i+.5f*(k&1)*(gem?0:1))/n;V3 d=x*(float)cos(q)+y*(float)sin(q),p=c+d*(r*rad),nn=unit(d+dir*(gem?(k<2?0:.6f):.25f));Vert o{};o.x=p.x;o.y=p.y;o.z=p.z;o.n[0]=(signed char)(127*nn.x);o.n[1]=(signed char)(127*nn.y);o.n[2]=(signed char)(127*nn.z);o.n[3]=(signed char)(127*clamp(.35f+s*1.2f));o.t[1]=60;o.bone[0]=(unsigned char)bone;o.share[0]=255;o.u=stuff;o.v=s;V.push_back(o);}}
  for(int k=0;k<rings;k++)for(int i=0;i<n;i++){unsigned p=base+k*n+i,q=base+k*n+(i+1)%n;for(unsigned j:{p,q,p+n,q,q+n,p+n})T.push_back(j);}}}

}
#include "shapes.h"
namespace brood{static int bodyOf(int kind,float luck){int n=0;for(auto&B:bodies)n+=B.kind==kind;int k=int(luck*n*.9999f);for(int i=0;i<bodiesN;i++)if(bodies[i].kind==kind&&!k--)return i;return 0;}}
