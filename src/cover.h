#pragma once
#include <vector>
#include "plants.h"
#include "ridgeline.h"
// Ground cover: grass, wild plants, forest litter, stones and dead wood.
// Everything here is plain arithmetic with no graphics calls, so the offline
// checks can run it. coverdraw.h uploads and draws the result.
namespace cover{
enum Mesh{Blade,BladeLow,Tuft,Fern,Dome,Shrub,Sprig,Litter,Stick,Log,Stump,Rock,Meshes=Rock+45,
 // Drawn like one of the above: fewer rows to a blade, fewer fronds to a fern,
 // a whole fallen tree, the roots that show round an old one.
 BladeMid=Meshes,BladeFar,DomeFar,FernFar,Deadfall,Roots,Wrack,LogFar,DeadfallFar,All};
// Solids: 30 driftwood, 31 fallen wood, 32 whole trees, 33 roots, 34 kelp.
inline int actsAs(int m){return m<Meshes?m:m==BladeMid?int(Blade):m==BladeFar?int(BladeLow):m==FernFar?int(Fern):m==DomeFar?int(Dome):int(Log);}
constexpr int rockShapes=15; // each at three levels of detail
static U programs[6];       // grass, leafy cards, solids
inline bool owns(U id){return id&&(id==programs[0]||id==programs[1]||id==programs[2]||id==programs[3]||id==programs[4]||id==programs[5]);}
// Texture cells painted by paintAtlas(). cover.frag holds the same table.
enum Cell{TuftA,TuftB,TuftDry,TuftSedge,FernA,FernB,Bilberry,Heather,Juniper,Willow,
 Cotton,Yellow,Harebell,Daisy,Orchid,Umbel,Leaves,Kelp,Moss,Needles,Twigs,Cells};
struct Rect{int x,y,w,h;};
static const Rect cells[Cells]={{0,0,512,256},{512,0,512,256},{0,256,512,256},{512,256,512,256},
 {1024,0,256,512},{1280,0,256,512},{1536,0,256,256},{1792,0,256,256},{1536,256,256,256},{1792,256,256,256},
 {0,512,128,256},{128,512,128,256},{256,512,128,256},{384,512,128,256},{512,512,128,256},{640,512,128,256},
 {0,768,256,256},{256,768,256,256},{512,768,256,256},{1024,512,512,512},{1536,512,512,512}};
// ---------------------------------------------------------------- models
struct Model{
 Vertex* v=nullptr;unsigned short* ix=nullptr;int nv=0,ni=0,cv=0,ci=0;
 int vert(Vertex a){
  if(nv==cv){cv=cv?cv*2:256;v=(Vertex*)realloc(v,cv*sizeof(Vertex));}
  v[nv]=a;return nv++;
 }
 void tri(int a,int b,int c){
  if(ni+3>ci){ci=ci?ci*2:768;ix=(unsigned short*)realloc(ix,ci*2);}
  ix[ni++]=a;ix[ni++]=b;ix[ni++]=c;
 }
 void quad(int a,int b,int c,int d){tri(a,b,c);tri(c,b,d);}
};
static Model models[All];
struct P3{float x,y,z;};
inline P3 operator+(P3 a,P3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline P3 operator-(P3 a,P3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline P3 operator*(P3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(P3 a,P3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline P3 cross(P3 a,P3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline P3 unit(P3 a){return a*(1/mx(1e-6f,__builtin_sqrtf(dot(a,a))));}
// A ribbon of grass is only an index, a height and a side. The vertex
// shader grows it, so no two clumps repeat a shape.
static void bladeModel(Model& m,int blades,const float* rows,int n){
 for(int i=0;i<blades;i++){
  int last[2]={0,0};
  for(int j=0;j<n;j++){
   int a=m.vert({float(i),rows[j],-1,0,0,0,-1,rows[j]}),b=m.vert({float(i),rows[j],1,0,0,0,1,rows[j]});
   if(j)m.quad(last[0],last[1],a,b);
   last[0]=a;last[1]=b;
  }
  m.tri(last[0],last[1],m.vert({float(i),1,0,0,0,0,0,1}));
 }
}
// Fractured boulder. Weathered faces are the smooth maximum of a set of
// joint planes, with bedding ledges cut into the sides and chipped corners.
struct Boulder{
 float p[18][4];int n;float dip[2],step,phase;U key;
 P3 at(P3 d)const{
  float s=0;
  for(int i=0;i<n;i++){float c=(p[i][0]*d.x+p[i][1]*d.y+p[i][2]*d.z)/p[i][3];if(c>0){c*=c;c*=c;float e=c*c;s+=e*e*c;}} // 20th power: worn, not razor, edges
  float r=pow(s,-1/20.f);P3 q=d*r;
  float side=1-sm(.55f,.92f,absf(d.y)),bed=(q.y+dip[0]*q.x+dip[1]*q.z)*step+phase;
  int k=fl(bed);float f=bed-k;
  float in=mix(rand2(k,3,key),rand2(k+1,3,key),sm(.62f,.98f,f));
  float shrink=1-.17f*in*side;
  q.x*=shrink;q.z*=shrink;
  float g=noise(q.x*2.3f+9,q.z*2.3f+q.y*1.9f,key+5)-.5f,h=noise(q.x*6.1f+q.y*3.3f,q.z*6.1f-q.y*2.7f,key+9)-.5f;
  return q*(1+.075f*g+.032f*h);
 }
};
static Boulder boulder(int shape){
 // Three of each habit: 0 block, 1 slab, 2 bedded, 3 rounded by ice, 4 tall.
 RNG r{hash1(7919u*shape+4177)};Boulder b;b.n=0;b.key=shape*977+31;int habit=shape%5,turn_=shape/5;
 auto add=[&](P3 d,float dist){d=unit(d);b.p[b.n][0]=d.x;b.p[b.n][1]=d.y;b.p[b.n][2]=d.z;b.p[b.n++][3]=dist;};
 float yaw=r.next()*TAU,flat=habit==1?.36f+.06f*turn_:habit==4?.92f+.16f*turn_:habit==3?.74f:.56f+.20f*r.next();
 {float tip=habit==4?.62f:.16f;add({tip*(r.next()-.5f),1,tip*(r.next()-.5f)},flat);} // a tall one never ends in a level top
 add({.1f,-1,.1f},.62f);
 for(int i=0;i<4;i++){float a=yaw+i*PI/2+.5f*(r.next()-.5f);add({(float)cos(a),.34f*(r.next()-.35f),(float)sin(a)},habit==1?.86f+.30f*r.next():habit==4?.50f+.24f*r.next():.68f+.34f*r.next());}
 for(int i=0;i<(habit==3?12:habit==4?11:turn_==1?7:8);i++){float a=r.next()*TAU;add({(float)cos(a),1.5f*r.next()-.35f,(float)sin(a)},habit==3?.84f+.08f*r.next():(turn_==2?.70f:.80f)+.20f*r.next());}
 b.dip[0]=.34f*(r.next()-.5f);b.dip[1]=.34f*(r.next()-.5f);b.step=habit==2?1.7f+.5f*turn_:habit==3?.6f:3.1f+1.3f*r.next();b.phase=r.next()*9;
 return b;
}
static void rockModel(Model& m,const Boulder& b,int res){
 const P3 axes[6][3]={{{1,0,0},{0,1,0},{0,0,1}},{{-1,0,0},{0,0,1},{0,1,0}},{{0,1,0},{0,0,1},{1,0,0}},{{0,-1,0},{1,0,0},{0,0,1}},{{0,0,1},{1,0,0},{0,1,0}},{{0,0,-1},{0,1,0},{1,0,0}}};
 for(auto& ax:axes){
  int base=m.nv;
  for(int j=0;j<=res;j++)for(int i=0;i<=res;i++){
   float u=tan((i*2.f/res-1)*PI/4),v=tan((j*2.f/res-1)*PI/4);
   P3 d=unit(ax[0]+ax[1]*u+ax[2]*v),q=b.at(d);
   P3 t=unit(cross(d,absf(d.y)<.9f?P3{0,1,0}:P3{1,0,0})),s=cross(d,t);
   float e=.75f/res;
   P3 n=unit(cross(b.at(unit(d+t*e))-b.at(unit(d-t*e)),b.at(unit(d+s*e))-b.at(unit(d-s*e))));
   if(dot(n,d)<0)n=n*-1;
   m.vert({q.x,q.y,q.z,n.x,n.y,n.z,0,0});
  }
  for(int j=0;j<res;j++)for(int i=0;i<res;i++){int k=base+i+j*(res+1);m.quad(k,k+1,k+res+1,k+res+2);}
 }
}
// Tapered limb with lumps and a broken end at both sides. v runs along it.
static void limb(Model& m,P3 a,P3 b,P3 bow,float ra,float rb,int sides,int rings,float rough,U key){
 P3 t=unit(b-a),s=unit(cross(t,absf(t.y)<.9f?P3{0,1,0}:P3{1,0,0})),w=cross(s,t);int base=m.nv;
 for(int j=0;j<=rings;j++){
  float f=j/float(rings);P3 c=a+(b-a)*f+bow*(4*f*(1-f));
  for(int i=0;i<=sides;i++){
   float g=(i%sides)*TAU/sides,u=cos(g),v=sin(g);
   float lump=1+rough*(noise(f*rings*.9f,2+(i%sides)*1.7f,key)-.5f);
   float R=mix(ra,rb,f)*lump;
   P3 end=t*(j==0?-1.f:j==rings?1.f:0.f)*(rough*ra*2.6f*rand2(i%sides,j,key));
   P3 n=s*u+w*v,q=c+n*R+end;
   m.vert({q.x,q.y,q.z,n.x,n.y,n.z,i/float(sides),f});
  }
 }
 for(int j=0;j<rings;j++)for(int i=0;i<sides;i++){int k=base+i+j*(sides+1);m.quad(k,k+1,k+sides+1,k+sides+2);}
 for(int e=0;e<2;e++){ // splintered heartwood inside the break; v above one marks it
  int ring=base+(e?rings*(sides+1):0);float R=e?rb:ra;P3 n=t*(e?1.f:-1.f),c=(e?b:a)-n*(R*.35f);
  int mid=m.vert({c.x,c.y,c.z,n.x,n.y,n.z,.5f,2});
  for(int i=0;i<sides;i++){
   Vertex p=m.v[ring+i],q=m.v[ring+i+1];
   p.nx=q.nx=n.x;p.ny=q.ny=n.y;p.nz=q.nz=n.z;p.v=q.v=3;int A=m.vert(p),B=m.vert(q);m.tri(mid,A,B);
  }
 }
}
// A branch the way a tree makes one. The trunk swells into a collar, the wood
// tapers and bends at every fork, and what broke off long ago left a stub.
static void bough(Model& m,P3 at,P3 way,float len,float r,RNG& g,U key,int forks,bool stub){
 P3 d=unit(way);auto wob=[&](float k){return P3{k*(g.next()-.5f),k*(g.next()-.5f),k*(g.next()-.5f)};};
 limb(m,at-d*(r*1.1f),at+d*(r*2.6f),wob(r*.3f),r*2.1f,r*1.05f,7,3,.30f,key);
 if(stub){P3 e=at+d*(len*.30f)+wob(len*.06f);limb(m,at+d*(r*2.0f),e,wob(len*.03f),r*1.08f,r*.80f,7,3,.62f,key+1);return;}
 P3 a=at+d*(r*2.1f),d1=unit(d+wob(.5f)),b=a+d1*(len*.42f);limb(m,a,b,wob(len*.07f),r*1.06f,r*.70f,6,4,.34f,key+2);
 P3 d2=unit(d1+wob(1.1f)),c=b+d2*(len*.33f);limb(m,b-d1*(r*.25f),c,wob(len*.07f),r*.72f,r*.40f,5,3,.38f,key+3);
 P3 d3=unit(d2+wob(1.3f)),e=c+d3*(len*.27f);limb(m,c-d2*(r*.12f),e,wob(len*.05f),r*.40f,r*.10f,4,3,.45f,key+4);
 for(int k=0;k<forks;k++){float f=.25f+.6f*g.next();P3 o=b+(c-b)*f,q=unit(d2+wob(2.6f));float l=len*(.14f+.18f*g.next());P3 t=o+q*(l*.55f);
  limb(m,o-q*(r*.1f),t,wob(l*.2f),r*.34f,r*.18f,4,2,.4f,key+7+2*k);limb(m,t,t+unit(q+wob(1.4f))*(l*.45f),wob(l*.1f),r*.18f,r*.05f,3,2,.4f,key+8+2*k);}
}
// One leafy card from a to b, bent once, soft normal pointing out of the plant.
static void card(Model& m,P3 a,P3 b,P3 sag,P3 across,float w0,float w1,P3 heart,float ao0,float ao1,float pick,int rows=2,float fold=0){
 int last=0;
 for(int j=0;j<=rows;j++){
  float f=j/float(rows);P3 c=a+(b-a)*f+sag*(4*f*(1-f));float w=mix(w0,w1,f)*.5f,ao=mix(ao0,ao1,f);
  P3 n=unit(unit(c-heart)+P3{0,.55f,0})*ao;
  P3 l=c-across*w-P3{0,fold*w,0},r=c+across*w-P3{0,fold*w,0};
  int k=m.vert({l.x,l.y,l.z,n.x,n.y,n.z,pick,f});
  if(fold>0){m.vert({c.x,c.y,c.z,n.x,n.y,n.z,pick+.5f,f});m.vert({r.x,r.y,r.z,n.x,n.y,n.z,pick+.999f,f});if(j){m.quad(last,last+1,k,k+1);m.quad(last+1,last+2,k+1,k+2);}}
  else{m.vert({r.x,r.y,r.z,n.x,n.y,n.z,pick+.999f,f});if(j)m.quad(last,last+1,k,k+1);}
  last=k;
 }
}
static void makeMeshes(){
 if(models[0].nv)return;
 const float fine[]={0,.24f,.48f,.70f,.87f},low[]={0,.45f,.80f};
 {const float mid[]={0,.56f};bladeModel(models[BladeMid],28,mid,2);}bladeModel(models[Blade],28,fine,5);bladeModel(models[BladeLow],14,low,3);{const float bare[]={0,.58f};bladeModel(models[BladeFar],14,bare,2);}
 for(int k=0;k<2;k++){ // crossed, root spread follows the ground
  float c=cos(k*PI/2+.3f),s=sin(k*PI/2+.3f);auto& m=models[Tuft];
  int q[6];for(int j=0;j<3;j++)for(int i=0;i<2;i++){float x=i?.5f:-.5f;q[j*2+i]=m.vert({x*c,j*.5f,x*s,-s,0,c,float(i),j*.5f});}
  m.quad(q[0],q[1],q[2],q[3]);m.quad(q[2],q[3],q[4],q[5]);
 }
 {RNG r{5113};auto& m=models[Fern]; // a shuttlecock of arching fronds
  for(int i=0;i<11;i++){
   float a=i*2.39996f+.5f*r.next(),reach=.72f+.36f*r.next(),up=(i<8?.50f:.72f)+.2f*r.next();
   P3 d{(float)cos(a),0,(float)sin(a)},side{-d.z,0,d.x},tip=d*reach+P3{0,up*.34f,0};
   card(m,d*.03f,tip,P3{0,up*.52f,0}+d*(-.04f),side,.26f,.30f,{0,-.25f,0},.42f,1,float(i%2),5,.30f);
   if(i<8)card(models[FernFar],d*.03f,tip,P3{0,up*.52f,0}+d*(-.04f),side,.30f,.33f,{0,-.25f,0},.42f,1,float(i%2),2);
  }}
 for(int big=0;big<2;big++){auto& m=models[big?Shrub:Dome];RNG r{big?9001u:3307u};int n=big?46:20;
  for(int i=0;i<n;i++){
   float a=i*2.39996f+.7f*r.next(),q=(i+.5f)/n,lean=(.25f+1.02f*q)+.25f*(r.next()-.5f);
   P3 d{(float)(cos(a)*sin(lean)),(float)cos(lean),(float)(sin(a)*sin(lean))};
   float rad=.30f*q*(big?1.3f:1.f),L=(big?.62f:.74f)*(.75f+.45f*r.next());
   P3 root{(float)cos(a)*rad,(big?.02f+.30f*r.next()*(1-q*.6f):0.f),(float)sin(a)*rad};
   P3 side=unit(cross(d,P3{(float)(r.next()-.5f),.25f,(float)(r.next()-.5f)}));
   card(m,root,root+d*L,P3{0,-.03f,0},side,L*.72f,L*.80f,{0,-.18f,0},.34f,1,float(int(r.next()*4)),2);
   if(!big)card(models[DomeFar],root,root+d*L,P3{0,-.03f,0},side,L*.72f,L*.80f,{0,-.18f,0},.34f,1,float(i&3),1); // the same cushion without the fold in each leaf
  }}
 {RNG r{771};auto& m=models[Sprig];
  for(int i=0;i<6;i++){ // base point in pos.xz, card corner in uv; the shader turns it to the eye
   float a=i*2.39996f,q=__builtin_sqrtf((i+.4f)/6)*.5f,x=cos(a)*q,z=sin(a)*q,h=.62f+.42f*r.next(),f=r.next()*2-1,g=r.next(),w=r.next();
   int k=m.nv;for(int j=0;j<2;j++)for(int s=0;s<2;s++)m.vert({x,h,z,f,g,w,float(s),float(j)});
   m.quad(k,k+1,k+2,k+3);
  }}
 {auto& m=models[Litter]; // shares the finest terrain lattice, 25 cm
  for(int j=0;j<=7;j++)for(int i=0;i<=7;i++)m.vert({float(i-3),0,float(j-3),0,1,0,0,0});
  for(int j=0;j<7;j++)for(int i=0;i<7;i++){int k=i+j*8;m.quad(k,k+8,k+1,k+9);}}
 {auto& m=models[Stick];
  limb(m,{-.5f,.03f,0},{.5f,.02f,.05f},{0,.03f,.07f},.017f,.008f,5,5,.5f,17);
  limb(m,{-.08f,.045f,.06f},{.20f,.05f,.27f},{0,.03f,0},.008f,.004f,4,2,.4f,18);
  limb(m,{.14f,.04f,.06f},{.33f,.10f,-.13f},{0,.02f,0},.007f,.003f,4,2,.4f,19);}
 {auto& m=models[Log]; // unit length, radius .05
  limb(m,{-.5f,0,0},{.5f,.004f,.03f},{0,.003f,.035f},.042f,.025f,14,22,.44f,41);
  // Boughs leave at a slant towards the crown, most of them on the free side.
  const float at[]={-.27f,-.08f,.06f,.19f,.30f,.40f};RNG r{12};int k=0;
  for(float x:at){float a=(.35f+r.next()*2.4f)*(k%3==2?-.55f:1),R=mix(.042f,.025f,x+.5f),f=x+.5f,zc=.03f*f+.035f*4*f*(1-f),yc=.004f*f+.003f*4*f*(1-f),s=sin(a),c=cos(a);
   bough(m,{x,yc+.80f*R*s,zc+.80f*R*c},{.62f+.3f*r.next(),s,c},.13f+.13f*r.next(),.0105f*(1.25f-.6f*f),r,500+20*k,2,k==0||k==3);k++;}}
 {auto& m=models[Stump];int sides=18;
  const float hs[]={-.35f,0,.16f,.42f,.72f,1};
  for(int j=0;j<6;j++)for(int i=0;i<=sides;i++){
   float a=(i%sides)*TAU/sides,flare=1+.85f*sq(1-sm(-.2f,.55f,hs[j]))*(1+.55f*cos(5*a+1));
   float R=.40f*flare*(1+.10f*(rand2(i%sides,j,7)-.5f)),h=hs[j]*(j==5?.82f+.36f*rand2(i%sides,1,71):1);
   m.vert({R*(float)cos(a),h,R*(float)sin(a),(float)cos(a),.15f*(j<2),(float)sin(a),i/float(sides),hs[j]*.2f});}
  for(int j=0;j<5;j++)for(int i=0;i<sides;i++){int k=i+j*(sides+1);m.quad(k,k+1,k+sides+1,k+sides+2);}
  int mid=m.vert({0,.74f,0,0,1,0,.5f,2});
  for(int i=0;i<sides;i++){Vertex p=m.v[5*(sides+1)+i],q=m.v[5*(sides+1)+i+1];p.nx=q.nx=p.nz=q.nz=0;p.ny=q.ny=1;p.v=q.v=3;int A=m.vert(p),B=m.vert(q);m.tri(mid,A,B);}}
 {auto& m=models[Deadfall];RNG r{4409}; // one long, along x. Root plate at one end, broken crown at the other
  limb(m,{-.475f,0,0},{.5f,.004f,.012f},{0,.004f,.012f},.0235f,.0065f,11,22,.22f,91);
  // Roots fork and bend back; the thick ones broke when the plate tipped up.
  for(int k=0;k<15;k++){float a=k*TAU/15+.4f*(r.next()-.5f),l=.040f+.052f*r.next(),ca=cos(a),sa=sin(a),w=k%3?.0052f:.0095f;
   P3 b{-.468f,.012f*ca,.012f*sa},m1{-.482f-.008f*r.next(),l*.6f*ca,l*.6f*sa};float a2=a+.7f*(r.next()-.5f);P3 e{-.480f-.034f*r.next(),l*(float)cos(a2),l*(float)sin(a2)};
   limb(m,b,m1,{-.004f,.004f*(r.next()-.5f),.004f*(r.next()-.5f)},w,w*.62f,5,3,.5f,100+k);limb(m,m1,e,{-.008f*r.next(),.010f*(r.next()-.5f),.010f*(r.next()-.5f)},w*.62f,.0009f,4,4,.5f,120+k);}
  {const int A=22,B=4;int base=m.nv; // earth still held by the roots, a rough shallow dish
   for(int j=0;j<=B;j++)for(int k=0;k<=A;k++){float a=k*TAU/A,f=j/float(B),R=(.040f+.020f*rand2(k%A/2,2,93)+.008f*rand2(k%A,4,93))*pow(f,.8f);m.vert({-.488f+.018f*f*f+.007f*(rand2(k%A,j,95)-.5f)*(j>0),R*(float)cos(a),R*(float)sin(a),-1+.5f*f,.6f*f*(float)cos(a),.6f*f*(float)sin(a),R*(float)cos(a),4.f+R*(float)sin(a)});}
   for(int j=0;j<B;j++)for(int k=0;k<A;k++){int q=base+k+j*(A+1);m.quad(q,q+1,q+A+1,q+A+2);m.quad(q+1,q,q+A+2,q+A+1);}}
  for(int k=0;k<19;k++){float x=-.16f+.63f*(k+r.next())/19,a=r.next()*TAU,f=x+.5f,R=mix(.0235f,.0065f,f+.02f),l=(.030f+.085f*sq(r.next()))*(1.2f-absf(x));if(sin(a)<-.35f)a+=PI;
   P3 way{.75f,(float)sin(a),(float)cos(a)};bough(m,{x,.004f+.8f*R*(float)sin(a),.006f+.8f*R*(float)cos(a)},way,l,mn(.0046f,R*.42f),r,700+30*k,k%3?1:2,k%4==1);}}
 {auto& m=models[LogFar]; // the same trunks a stone's throw off
  limb(m,{-.5f,0,0},{.5f,.004f,.03f},{0,.003f,.035f},.042f,.025f,8,7,.38f,41);
  const float at[]={-.22f,.02f,.17f,.31f,.40f};RNG r{12};
  for(float x:at){float a=.2f+r.next()*2.6f,l=.05f+.07f*r.next();limb(m,{x,.026f,.02f},{x+.03f,.03f+l*(float)sin(a),l*(float)cos(a)+.02f},{0,0,0},.010f,.005f,4,2,.5f,int(x*90)+60);}}
 {auto& m=models[DeadfallFar];RNG r{4409}; // one long, along x. Root plate at one end, broken crown at the other
  limb(m,{-.475f,0,0},{.5f,.004f,.012f},{0,.004f,.012f},.0235f,.0065f,7,9,.22f,91);
  // Roots fork and bend back; the thick ones broke when the plate tipped up.
  for(int k=0;k<15;k++){float a=k*TAU/15+.4f*(r.next()-.5f),l=.040f+.052f*r.next(),ca=cos(a),sa=sin(a),w=k%3?.0052f:.0095f;
   P3 b{-.468f,.012f*ca,.012f*sa},m1{-.482f-.008f*r.next(),l*.6f*ca,l*.6f*sa};float a2=a+.7f*(r.next()-.5f);P3 e{-.480f-.034f*r.next(),l*(float)cos(a2),l*(float)sin(a2)};
   limb(m,b,m1,{-.004f,.004f*(r.next()-.5f),.004f*(r.next()-.5f)},w,w*.62f,5,3,.5f,100+k);limb(m,m1,e,{-.008f*r.next(),.010f*(r.next()-.5f),.010f*(r.next()-.5f)},w*.62f,.0009f,4,4,.5f,120+k);}
  {const int A=22,B=4;int base=m.nv; // earth still held by the roots, a rough shallow dish
   for(int j=0;j<=B;j++)for(int k=0;k<=A;k++){float a=k*TAU/A,f=j/float(B),R=(.040f+.020f*rand2(k%A/2,2,93)+.008f*rand2(k%A,4,93))*pow(f,.8f);m.vert({-.488f+.018f*f*f+.007f*(rand2(k%A,j,95)-.5f)*(j>0),R*(float)cos(a),R*(float)sin(a),-1+.5f*f,.6f*f*(float)cos(a),.6f*f*(float)sin(a),R*(float)cos(a),4.f+R*(float)sin(a)});}
   for(int j=0;j<B;j++)for(int k=0;k<A;k++){int q=base+k+j*(A+1);m.quad(q,q+1,q+A+1,q+A+2);m.quad(q+1,q,q+A+2,q+A+1);}}
  for(int k=0;k<12;k++){float x=-.10f+.58f*(k+r.next())/17,a=r.next()*TAU,l=(.018f+.075f*sq(r.next()))*(1.15f-absf(x));if(cos(a)<-.45f)a+=PI;P3 c{x,.004f,.006f};limb(m,c,c+P3{.45f*l,l*(float)cos(a),l*(float)sin(a)},{0,.10f*l,0},.0036f,.0010f,4,3,.5f,140+k);}}
 {auto& m=models[Wrack];RNG r{8837}; // torn kelp in a heap: leathery straps with thickness, curled and lying over each other
  for(int k=0;k<20;k++){
   // The last tide combed them one way; the undertow dragged some back.
   float a=(r.next()-.5f)*(k%4?1.5f:4.6f)+(k%3?0:PI),turn=(r.next()-.5f)*(k%4?3.2f:7.f),len_=.62f+.72f*r.next(),x=-.34f*len_*(float)cos(a)+.42f*(r.next()-.5f),z=-.34f*len_*(float)sin(a)+.46f*(r.next()-.5f),wide=.0085f+.0155f*sq(r.next()),up=.006f+.050f*sq(r.next()),ph=r.next()*TAU,lift0=.004f+.040f*sq(k/20.f)*(1-len(x,z));
   const int R=16,S=3;int base=m.nv;
   for(int j=0;j<=R;j++){float f=j/float(R);
    // a round stalk opens into a strap with a ruffled edge, and ends in a tatter
    float w=wide*mix(.24f,1.f,sm(.06f,.34f,f))*(1-.72f*sm(.80f,1,f)),thick=mix(.0055f,.0020f,sm(.05f,.35f,f)),y=lift0+up*(float)sin(PI*mn(1.f,f*1.25f))*(.6f+.4f*(float)sin(f*8+ph))+.004f,roll=.9f*(float)sin(f*5.2f+ph)*sm(.2f,.7f,f);
    P3 side{-(float)sin(a),0,(float)cos(a)},n0{0,1,0};P3 s=side*(float)cos(roll)+n0*(float)sin(roll),n=n0*(float)cos(roll)-side*(float)sin(roll);
    for(int i=0;i<=2*S-1;i++){float g=i*TAU/(2*S),u=cos(g),v=sin(g),ruf=.30f*w*absf(u)*(float)sin(f*31+ph+(u>0?0:1.9f))*sm(.25f,.5f,f);
     P3 q=P3{x,y,z}+s*(w*u)+n*(thick*v+ruf);q.y=mx(q.y,.0035f);P3 N=unit(n*(v+(v>=0?.35f:-.35f))+s*(.35f*u));m.vert({q.x,q.y,q.z,N.x,N.y,N.z,u*.5f+.5f,f});}
    x+=cos(a)*len_/R;z+=sin(a)*len_/R;a+=(turn+5.5f*(r.next()-.5f))/R;}
   const int W=2*S;for(int j=0;j<R;j++)for(int i=0;i<W;i++){int q=base+i+j*W,p=base+(i+1)%W+j*W;m.quad(q,p,q+W,p+W);}}
  // Air bladders and a few holdfasts with their claws.
  for(int k=0;k<9;k++){float a=r.next()*TAU,d=.08f+.26f*r.next(),R=.008f+.007f*r.next();P3 c{d*(float)cos(a),R+.012f+.03f*r.next(),d*(float)sin(a)};limb(m,c-P3{R*.9f,0,0},c+P3{R*.9f,R*.4f,0},{0,R*.5f,0},R*.55f,R*.5f,6,3,.2f,900+k);}
  for(int k=0;k<2;k++){P3 c{.12f*(r.next()-.5f),.018f,.12f*(r.next()-.5f)};for(int q=0;q<6;q++){float a=q*TAU/6+r.next();limb(m,c,c+P3{.035f*(float)cos(a),-.010f,.035f*(float)sin(a)},{0,.008f,0},.0050f,.0018f,4,2,.4f,930+q+7*k);}}}
 {auto& m=models[Roots];RNG r{7103}; // surface roots of an old tree, drawn over the ground they follow
  for(int k=0;k<8;k++){float a=k*TAU/8+.55f*(r.next()-.5f),x=.20f*(float)cos(a),z=.20f*(float)sin(a),w=.060f+.022f*r.next();int base=m.nv;const int R=7,S=5;float len_=.62f+.42f*r.next();
   for(int j=0;j<=R;j++){float f=j/float(R),wd=mix(w,.012f,pow(f,.7f)),up=.034f*(1-f)*(1-f)-.010f-.050f*sm(.72f,1,f)+.014f*(r.next()-.4f)*(j>0);P3 side{-(float)sin(a),0,(float)cos(a)};
    for(int i=0;i<=S;i++){float g=PI*i/S;P3 n=side*(float)cos(g)+P3{0,(float)sin(g),0};m.vert({x+n.x*wd,up+n.y*wd*1.05f,z+n.z*wd,n.x,n.y,n.z,i/float(S)*.5f,f*3});}
    x+=cos(a)*len_/R;z+=sin(a)*len_/R;a+=.50f*(r.next()-.5f);}
   for(int j=0;j<R;j++)for(int i=0;i<S;i++){int q=base+i+j*(S+1);m.quad(q,q+1,q+S+1,q+S+2);}}}
 const int res[]={15,6,3};
 for(int s=0;s<rockShapes;s++){Boulder b=boulder(s);for(int l=0;l<3;l++)rockModel(models[Rock+3*s+l],b,res[l]);}
}
// ----------------------------------------------------------------- atlas
// Painted at twice the size the cells are laid out in, so that a petal is still
// a petal at arm's length.
constexpr int fine=2,AW=2048*fine,AH=1024*fine;
inline Rect cellAt(int c){Rect r=cells[c];return {r.x*fine,r.y*fine,r.w*fine,r.h*fine};}
static unsigned char* paint;
struct Ink{float r,g,b;};
inline Ink operator*(Ink a,float s){return {a.r*s,a.g*s,a.b*s};}
inline Ink blend(Ink a,Ink b,float t){return {mix(a.r,b.r,t),mix(a.g,b.g,t),mix(a.b,b.b,t)};}
static Rect clipTo;
inline void dab(int x,int y,Ink c,float a){
 if(a<=0||x<2||y<0||x>=clipTo.w-2||y>=clipTo.h-2)return;
 auto t=paint+4*((clipTo.y+y)*AW+clipTo.x+x);a=mn(a,1);
 t[0]=mix(t[0],255*clamp(c.r),a);t[1]=mix(t[1],255*clamp(c.g),a);t[2]=mix(t[2],255*clamp(c.b),a);
 t[3]=mx(t[3],255*a);
}
static void stroke(float x,float y,float X,float Y,float r0,float r1,Ink a,Ink b){
 x*=fine;y*=fine;X*=fine;Y*=fine;r0*=fine;r1*=fine;
 float dx=X-x,dy=Y-y,l=mx(1e-4f,dx*dx+dy*dy),R=mx(r0,r1)+1;
 int x0=fl(mn(x,X)-R),x1=fl(mx(x,X)+R)+1,y0=fl(mn(y,Y)-R),y1=fl(mx(y,Y)+R)+1;
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
  float t=clamp(((i-x)*dx+(j-y)*dy)/l),d=len(i-x-dx*t,j-y-dy*t);
  dab(i,j,blend(a,b,t),mix(r0,r1,t)+.5f-d);
 }
}
// A pointed or rounded leaf, darker on one half and pale along the rib.
static void leaf(float x,float y,float a,float L,float W,Ink c,float blunt=1){
 x*=fine;y*=fine;L*=fine;W*=fine;
 float dx=cos(a),dy=sin(a);int R=int(L+W)+2;
 for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){
  float X=fl(x)+i,Y=fl(y)+j,u=((X-x)*dx+(Y-y)*dy)/L,v=(Y-y)*dx-(X-x)*dy;
  if(u<0||u>1||absf(v)>W+1)continue;
  float w=W*pow(mx(0,(float)sin(PI*pow(u,.62f))),blunt),d=w-absf(v);
  if(d<-.5f)continue;
  float rib=1-sm(.3f*fine,1.3f*fine,absf(v));
  dab(int(X),int(Y),c*(.80f+.28f*(v>0)+.35f*rib),d+.5f);
 }
}
// Curved blade in short segments. x and y in pixels, bend sideways.
static void blade(float x,float h,float lean,float curl,float w,Ink a,Ink b,int n=9){
 float px=x,py=0;
 for(int i=1;i<=n;i++){float t=i/float(n),X=x+lean*t+curl*t*t*t,Y=h*(t-.16f*sq(t)*absf(curl)/mx(40,h));
  stroke(px,py,X,Y,w*(1-.8f*(t-1.f/n)),w*(1-.8f*t),blend(a,b,t-1.f/n),blend(a,b,t));px=X;py=Y;}
}
static void begin(int c){clipTo=cellAt(c);}
static void paintTuft(int c,U key,int count,float dry,float tall,float w,bool heads){
 // Red is ripeness, green lightness, blue marks seed heads. The shader
 // colours them to suit the season and the ground they stand on.
 begin(c);RNG r{key};
 for(int i=0;i<count;i++){
  float f=i/float(count),x=256+(r.next()+r.next()-1)*225,edge=1-.55f*sq((x-256)/235);
  float h=(70+175*r.next()*tall)*edge,light=.30f+.52f*f+.18f*r.next(),d=clamp(dry+.55f*(r.next()-.5f));
  float lean=(x-256)*.22f+46*(r.next()-.5f),curl=(x>256?1:-1)*70*sq(r.next())+34*(r.next()-.5f);
  Ink a{d*.6f,light*.55f,0},b{clamp(d+.28f),light*1.15f,0};
  blade(x,mn(246,h),lean,curl,w*(.75f+.6f*r.next()),a,b);
  if(heads&&i%7==0){float H=mn(236,h*.62f+118),X=x+lean*.5f;blade(x,H,lean*.5f,curl*.2f,.8f,{.7f,.5f,0},{.9f,.7f,0});
   for(int k=0;k<16;k++){float t=k/16.f,u=X+(r.next()-.5f)*(7-4*t),v=H-15+t*26;stroke(u,v,u+(r.next()-.5f)*4,v+4,1.5f*(1-.4f*t),.6f,{.9f,.62f+.3f*r.next(),1},{.95f,.8f,1});}}
 }
}
static void paintFern(int c,U key,Ink green,Ink old){
 begin(c);RNG r{key};float cx=128;
 for(int k=0;k<34;k++){
  float t=(k+.5f)/34,y=34+t*456,W=112*pow(mx(0.f,(float)sin(PI*pow(1-t*.97f,1.55f))),.72f)*(.9f+.16f*r.next());
  Ink tone=blend(green,old,clamp(.5f*sq(1-t)+.30f*(r.next()-.35f)))*(.78f+.42f*r.next());
  for(int s=-1;s<=1;s+=2){
   float rise=.30f+.20f*t,X=cx+s*W,Y=y+W*rise;
   stroke(cx,y,X,Y,1.1f,.5f,tone*.75f,tone*.9f);
   int n=mx(2,W/5.2f);
   for(int i=0;i<n;i++){float f=(i+.4f)/n,bx=mix(cx,X,f),by=mix(y,Y,f),l=(8.5f*(1-f*.72f)+1.5f)*(.55f+.45f*sm(0,30,W));
    float a=atan2(Y-y,X-cx);
    leaf(bx,by,a+s*1.05f,l,2.5f*(1-.4f*f),tone*(.92f+.2f*r.next()),.8f);leaf(bx,by,a-s*1.05f,l,2.5f*(1-.4f*f),tone*(.82f+.2f*r.next()),.8f);}
  }
 }
 stroke(cx,0,cx,490,2.6f,.8f,old*.8f,green*.9f);
}
typedef void (*Bud)(RNG&,float,float,float);
static void twigs(RNG& r,float x,float y,float a,float L,float w,int depth,Ink wood,Bud tip,float gap=9){
 float X=x+cos(a)*L,Y=y+sin(a)*L;stroke(x,y,X,Y,w,w*.7f,wood,wood*1.15f);
 int n=int(L/gap)+1;for(int i=0;i<n;i++){float f=(i+r.next())/n;tip(r,mix(x,X,f),mix(y,Y,f),a);}
 if(depth>0)for(int i=0;i<3;i++){float f=.35f+.3f*i;twigs(r,mix(x,X,f),mix(y,Y,f),a+(i%2?1:-1)*(.38f+.4f*r.next())*(i==2?.3f:1),L*(.55f+.25f*r.next()),w*.7f,depth-1,wood,tip,gap);}
}
static void fallen(RNG& r,float R,float& x,float& y){
 float a=r.next()*TAU,q=__builtin_sqrtf(r.next())*R*(.62f+.76f*(noise(cos(a)*2+5,sin(a)*2+5,77)-.25f));q=mn(q,R);x=cos(a)*q;y=sin(a)*q;}
static void paintAtlas(){
 if(paint)return;
 paint=(unsigned char*)calloc(AW*AH,4);
 paintTuft(TuftA,1201,150,.30f,.78f,1.7f,false);paintTuft(TuftB,1303,140,.46f,.95f,1.6f,true);
 paintTuft(TuftDry,1409,130,.82f,1,1.5f,true);paintTuft(TuftSedge,1511,120,.22f,1.05f,2.0f,false);
 paintFern(FernA,2203,{.25f,.345f,.135f},{.37f,.33f,.155f});paintFern(FernB,2309,{.30f,.365f,.15f},{.47f,.34f,.17f});
 {begin(Bilberry);RNG r{31};auto t=[](RNG& r,float x,float y,float a){float s=r.next()<.5f?-1:1,k=r.next();
   leaf(x,y,a+s*(.6f+.7f*r.next()),13+8*r.next(),4.6f+2*r.next(),k>.86f?Ink{.52f,.22f,.12f}:blend({.20f,.29f,.115f},{.34f,.40f,.165f},r.next()),.62f);};
  for(int i=0;i<5;i++)twigs(r,128+(i-2)*14,0,PI/2+(i-2)*.24f+.1f*(r.next()-.5f),92+30*r.next(),1.8f,2,{.30f,.27f,.13f},t);}
 {begin(Heather);RNG r{47};
  for(int i=0;i<34;i++){float x=128+(r.next()+r.next()-1)*96,h=110+136*r.next()*(1-.4f*sq((x-128)/110)),lean=(x-128)*.38f+22*(r.next()-.5f),px=x,py=0,bloom=r.next();
   for(int k=1;k<=26;k++){float t=k/26.f,X=x+lean*t*t,Y=mn(248,h*t);stroke(px,py,X,Y,1.3f,1.f,{.28f,.20f,.13f},{.30f,.24f,.14f});
    for(int s=-1;s<=1;s+=2){float l=4.5f+3*r.next();bool f=t>.52f&&bloom>.35f;
     Ink c=f?blend({.44f,.29f,.34f},{.60f,.45f,.48f},r.next()):blend({.24f,.28f,.14f},{.40f,.39f,.20f},r.next());
     if(f&&bloom<.72f)c=blend(c,{.46f,.37f,.25f},.8f);
     stroke(X,Y,X+s*l*.8f,Y+l*.7f,f?2.1f:1.2f,f?1.4f:.6f,c*.85f,c);}
    px=X;py=Y;}}}
 {begin(Juniper);RNG r{53};auto t=[](RNG& r,float x,float y,float a){for(int k=0;k<5;k++){float b=a+(r.next()-.5f)*2.5f,l=8+7*r.next(),v=.7f+.6f*r.next();
   stroke(x,y,x+cos(b)*l,y+sin(b)*l,1.25f,.5f,Ink{.18f,.25f,.15f}*v,Ink{.33f,.41f,.27f}*v);}};
  for(int i=0;i<5;i++)twigs(r,128+(i-2)*11,0,PI/2+(i-2)*.30f+.1f*(r.next()-.5f),100+26*r.next(),2.2f,2,{.27f,.20f,.14f},t,6);}
 {begin(Willow);RNG r{59};auto t=[](RNG& r,float x,float y,float a){float s=r.next()<.5f?-1:1;
   leaf(x,y,a+s*(.4f+.6f*r.next()),19+12*r.next(),4.4f+1.6f*r.next(),blend({.30f,.38f,.22f},{.52f,.55f,.36f},r.next()),1);};
  for(int i=0;i<4;i++)twigs(r,128+(i-1.5f)*12,0,PI/2+(i-1.5f)*.32f,98+28*r.next(),1.9f,2,{.35f,.27f,.16f},t);}
 {RNG r{61};Ink st{.30f,.38f,.15f}; // single flowers on their stalks
  begin(Cotton);blade(64,196,8,6,1.6f,st,{.45f,.40f,.2f});for(int k=0;k<120;k++){float a=r.next()*TAU,q=22*__builtin_sqrtf(r.next());float x=78+cos(a)*q*.85f,y=206+sin(a)*q*1.15f;stroke(x,y,x+cos(a)*8,y+sin(a)*8-3,1.5f,.4f,Ink{.80f,.79f,.74f}*(.82f+.3f*r.next()),{.95f,.94f,.90f});}
  begin(Yellow);blade(64,200,-6,8,1.4f,st,st);for(int k=0;k<3;k++)leaf(64,26+30*k,k%2?.6f:2.5f,30,6,{.26f,.38f,.13f});for(int k=0;k<11;k++){float a=k*TAU/11+.2f*r.next();leaf(66,208,a,21,5.5f,Ink{.88f,.68f,.08f}*(.85f+.25f*r.next()),.5f);}stroke(66,208,67,209,5,5,{.72f,.48f,.05f},{.72f,.48f,.05f});
  begin(Harebell);blade(64,190,12,14,1.1f,st,{.36f,.40f,.22f});for(int k=0;k<4;k++){float x=66+(k%2?18:-13)+k*3,y=226-k*30;stroke(70,y-6,x,y+4,.8f,.7f,st,st);for(int i=0;i<5;i++)leaf(x,y+4,-PI/2+(i-2)*.30f,24,5.2f,Ink{.42f,.44f,.78f}*(.82f+.3f*r.next()),.45f);}
  begin(Daisy);blade(64,196,5,-6,1.4f,st,st);for(int k=0;k<4;k++)leaf(64,14+18*k,k%2?.45f:2.7f,26,5,{.25f,.36f,.14f});for(int k=0;k<17;k++){float a=k*TAU/17;leaf(64,206,a,23,3.7f,Ink{.88f,.88f,.84f}*(.88f+.14f*r.next()),.45f);}stroke(64,206,64.5f,206,6.5f,6.5f,{.85f,.62f,.10f},{.70f,.47f,.06f});
  begin(Orchid);blade(64,240,3,4,1.9f,st,{.42f,.30f,.30f});for(int k=0;k<4;k++)leaf(64,6+10*k,k%2?.75f:2.3f,58-7*k,9,{.27f,.40f,.16f});
  // A spike of separate flowers, the far side first and in shade: each has its
  // own shadow, five petals paler at the rim, and a dark spotted throat.
  {struct F{float t,a;};F f_[26];for(int k=0;k<26;k++)f_[k]={k/26.f,k*2.39996f};std::sort(f_,f_+26,[](const F&p,const F&q){return sin(p.a)>sin(q.a);});
   for(auto&f:f_){float near_=.5f-.5f*(float)sin(f.a),young=sm(.72f,1,f.t),x=65+cos(f.a)*14.5f*(1-.70f*f.t),y=112+f.t*128-3*near_,R=(8.2f-4.9f*f.t)*(.80f+.4f*r.next()),lit=mix(.66f,1.f,near_)*(.88f+.24f*r.next());
    stroke(65,y-4,x,y,.9f,.7f,st,st);stroke(x,y-1.5f,x+.5f,y-1.5f,R*.40f,R*.40f,{.34f,.20f,.33f},{.34f,.20f,.33f});
    Ink in=Ink{.74f,.47f,.69f}*lit,out=blend({.92f,.74f,.88f},{.98f,.87f,.94f},r.next())*lit;if(young>.3f){in=blend(in,{.38f,.36f,.26f},young);out=blend(out,{.50f,.47f,.36f},young);}
    float turn_=r.next()*.6f;for(int i=0;i<5;i++){float a=turn_+i*TAU/5;leaf(x,y,a,R,R*.34f,in,.55f);stroke(x+cos(a)*R*.55f,y+sin(a)*R*.55f,x+cos(a)*R*.86f,y+sin(a)*R*.86f,R*.10f,R*.13f,out,out);}
    stroke(x,y,x+.3f,y,R*.16f,R*.16f,{.34f,.12f,.30f},{.34f,.12f,.30f});}}
  begin(Umbel); // Angelica and yarrow: rays from one point, each with a flat head of tiny white flowers.
  blade(64,150,3,3,1.8f,st,{.36f,.44f,.20f});leaf(63,46,2.45f,40,12,{.24f,.38f,.13f});leaf(64,74,.65f,36,11,{.27f,.41f,.15f});
  // The head is a loose dome seen from a little above: small clusters with air
  // between them, the far ones first and dimmer, the near ones lower.
  for(int k=0;k<31;k++){float f=k/30.f,a=k*2.39996f+.5f*r.next(),q=__builtin_sqrtf(mn(1.f,(k*7%31+.5f)/31)),deep=1-2*f,X=66+(46*q+4*r.next())*(float)cos(a),Y=200+15*deep+11*(1-q*q)+5*(r.next()-.5f),lit=mix(.98f,.74f,sm(-.6f,1,deep))*(.92f+.10f*r.next()),R=4.2f+2.6f*r.next();
   if(k%3==0)stroke(66,152,X,Y-2,.55f,.35f,{.27f,.36f,.17f},{.36f,.44f,.23f}); // a few rays, with air between
   for(int m=0;m<15;m++){float b=r.next()*TAU,p=R*__builtin_sqrtf(r.next()),x=X+cos(b)*p,y=Y+.62f*(float)sin(b)*p,g=lit*(.70f+.22f*r.next()+.08f*(float)sin(b));stroke(x,y,x+.5f,y+.4f,1.15f,.8f,{g*.97f,g,g*.91f},{g*.95f,g*.98f,g*.87f});}}}
 float x,y;
 {begin(Leaves);RNG r{67};for(int k=0;k<120;k++){fallen(r,106,x,y);leaf(x+128,y+128,r.next()*TAU,8+5*r.next(),2.8f+1.4f*r.next(),blend({.24f,.17f,.10f},r.next()<.25f?Ink{.46f,.36f,.15f}:Ink{.36f,.26f,.16f},r.next()),.7f);}}
 {begin(Kelp);RNG r{71};for(int k=0;k<30;k++){fallen(r,80,x,y);x+=128;y+=128;float a=r.next()*TAU,c=(r.next()-.5f)*.5f;Ink t=blend({.085f,.075f,.045f},{.23f,.175f,.085f},r.next());
   for(int i=0;i<14;i++){float X=x+cos(a)*9,Y=y+sin(a)*9,w=(1.6f+2.6f*r.next())*sin(PI*(i+1.5f)/16);stroke(x,y,X,Y,w,w,t*(.8f+.5f*r.next()),t);x=X;y=Y;a+=c+.5f*(r.next()-.5f);}}}
 {begin(Moss);RNG r{73};for(int k=0;k<2600;k++){fallen(r,118,x,y);x+=128;y+=128;float a=r.next()*TAU,l=3+4*r.next();Ink c=blend({.17f,.20f,.075f},{.36f,.39f,.145f},r.next());stroke(x,y,x+cos(a)*l,y+sin(a)*l,1.5f,.7f,c*.75f,c);}}
 {begin(Needles);RNG r{79};for(int k=0;k<5200;k++){fallen(r,240,x,y);x+=256;y+=256;float a=r.next()*TAU,l=6+7*r.next(),t=r.next();
   Ink c=blend({.20f,.16f,.125f},t<.72f?Ink{.39f,.315f,.235f}:Ink{.30f,.30f,.19f},r.next());stroke(x,y,x+cos(a)*l,y+sin(a)*l,.85f,.6f,c*.85f,c);}}
 {begin(Twigs);RNG r{83};
  for(int k=0;k<1500;k++){fallen(r,240,x,y);x+=256;y+=256;float a=r.next()*TAU,l=6+7*r.next();Ink c=blend({.20f,.16f,.125f},{.38f,.305f,.23f},r.next());stroke(x,y,x+cos(a)*l,y+sin(a)*l,.85f,.6f,c,c);}
  for(int k=0;k<46;k++){fallen(r,205,x,y);x+=256;y+=256;float a=r.next()*TAU,w=1.2f+2.2f*sq(r.next());int n=4+int(9*r.next());Ink c=blend({.22f,.165f,.12f},{.45f,.37f,.28f},r.next());
   for(int i=0;i<n;i++){float X=x+cos(a)*11,Y=y+sin(a)*11;stroke(x,y,X,Y,w,w*.93f,c*(.85f+.3f*r.next()),c);if(r.next()<.3f)stroke(X,Y,X+cos(a+.8f)*13,Y+sin(a+.8f)*13,w*.55f,.5f,c,c*.9f);x=X;y=Y;a+=.35f*(r.next()-.5f);w*=.94f;}}
  for(int k=0;k<5;k++){fallen(r,195,x,y);x+=256;y+=256;float a=r.next()*TAU,dx=cos(a),dy=sin(a); // spruce cones: rows of scales
   for(int i=0;i<13;i++)for(int s=-2;s<=2;s++){float t=i/12.f,w=8.5f*pow((float)sin(PI*(.10f+.84f*t)),.7f),u=(t-.5f)*34,v=s*w*.34f;leaf(x+dx*u-dy*v,y+dy*u+dx*v,a+s*.3f,6.5f,2.8f,Ink{.36f,.285f,.215f}*(.55f+.55f*r.next()+.12f*(2-absf(s))),.6f);}}}
}
// Box filter premultiplied colour, then lift each cell's alpha so the share
// of opaque texels stays put. Distant leaves neither thin out nor fill in.
static unsigned char* shrinkAtlas(const unsigned char* a,int w,int h,int level){
 auto o=(unsigned char*)malloc(size_t(w/2)*(h/2)*4);
 for(int j=0;j<h/2;j++)for(int i=0;i<w/2;i++){
  float c[4]={};for(int k=0;k<4;k++){auto t=a+4*((2*j+(k>>1))*w+2*i+(k&1));float q=t[3]+.75f;c[3]+=t[3];for(int z=0;z<3;z++)c[z]+=t[z]*q;}
  auto t=o+4*(j*(w/2)+i);float q=c[3]+3;for(int z=0;z<3;z++)t[z]=mn(255,c[z]/q+.5f);t[3]=c[3]*.25f+.5f;}
 for(int c=0;c<Cells;c++){
  static float goal[Cells];Rect f=cellAt(c),r{f.x>>level,f.y>>level,f.w>>level,f.h>>level};
  if(level==1){int n=0;for(int j=0;j<f.h;j++)for(int i=0;i<f.w;i++)n+=paint[4*((f.y+j)*AW+f.x+i)+3]>=128;goal[c]=n/float(f.w*f.h);}
  float lo=.4f,hi=5;
  for(int it=0;it<8;it++){float s=(lo+hi)*.5f;int n=0;for(int j=0;j<r.h;j++)for(int i=0;i<r.w;i++)n+=o[4*((r.y+j)*(w/2)+r.x+i)+3]*s>=128;(n/float(r.w*r.h)<goal[c]?lo:hi)=s;}
  for(int j=0;j<r.h;j++)for(int i=0;i<r.w;i++){auto t=o+4*((r.y+j)*(w/2)+r.x+i)+3;*t=mn(255,*t*hi);}
 }
 return o;
}
// ------------------------------------------------------------- placement
struct Site{float y,h,slope,woods,sward,shoreline,open;bool fresh;};
static Site look(float x,float z){
 Site s;s.y=ground(x,z);float w=waterAt(x,z);s.h=s.y-w;s.fresh=w>0;s.slope=slopeAt(x,z);
 float road=sm(1.9f,3.37f,gravel(x,z));
 s.woods=forest(x,z)*(shape.wild?sm(35,69,len(x-places[0].x,z-places[0].z)):sm(35,69,len(x+345,z-1816)))*sm(319,240,s.y);
 // Above the tree line a thin, short turf hangs on between rock and scree.
 float alpine=.52f*sm(690,430,s.y)*sm(-.22f,.10f,n(x,z,19,1207)+.5f*n(x,z,5.3f,1208));
 if(s.y>170){int i=clamp(x*.25f+1024.5f,0,2047),j=clamp(z*.25f+1024.5f,0,2047);auto g=geology::geo+4*(i+j*N);alpine*=(1-.85f*g[1]/255.f)*(1-g[0]/255.f*.9f);}
 s.sward=sm(s.fresh?-.32f:2.1f,s.fresh?.62f:5.1f,s.h)*sm(.83f,.26f,s.slope)*mx(sm(315,165,s.y),alpine)*road;
 s.shoreline=s.fresh?0:sm(.2f,.7f,s.h)*sm(5.2f,2.6f,s.h);
 if(hollows::clear(x,z)||onSlab(x,z,-.02f))s.sward=s.woods=s.shoreline=0;
 s.open=(1-s.woods)*s.sward;
 return s;
}
// Big things keep clear of the six places where a walk can begin.
static bool clearing(float x,float z,float r){
 for(int i=0;i<6;i++){Place p=landingSpot(i);if(sq(p.x-x)+sq(p.z-z)<sq(r))return true;}
 return false;
}
struct Tile{int x,z;U gen;int count,tried;bool done;float jitter;};
struct Layer{
 float size;int ring,cap;float range;           // metres, tiles, items, metres
 void (*sow)(Layer&,Tile&,Instance*,float);     // grow a tile until its density suits a distance
 Tile* tiles;Instance* pool;
 Tile& tile(int x,int z){return tiles[(x&(ring-1))+(z&(ring-1))*ring];} // ring is a power of two
 Instance* items(Tile& t){return pool+(&t-tiles)*cap;}
};
static U season=1;
static const float thick[3]={.85f,1,1.16f},stretch[3]={.92f,1,1.08f}; // by quality
static int level(){return std::min(player.quality,2);} // Extreme retains Fine placement and density.
// Density falls with distance. Candidates come in a fixed order, so each
// one has the single radius at which it retires and nothing pops.
struct Falloff{float peak,flat,soft;};
inline float reach(Falloff f,float rank,float cover){float q=f.peak*cover/mx(rank,1e-4f);return q<=1?0:__builtin_sqrtf(sq(f.flat)+f.soft*(q-1));}
inline float needed(Falloff f,float d){return f.peak/(1+mx(0,d*d-sq(f.flat))/f.soft);}
// The stones on and round one tile, so that whatever grows there can keep out
// of them. Filled once a tile, then asked for every plant.
struct Bed{struct Lie{float x,z,r;};Lie at[96];int n;void look(float x0,float z0,float size,float least);bool taken(float x,float z,float room=0)const{for(int i=0;i<n;i++)if(sq(at[i].x-x)+sq(at[i].z-z)<sq(at[i].r+room))return true;return false;}};
static thread_local Bed bed; // one for each hand that sows
// Share a moisture field across fine blades, distant grass and ferns.
// Fresh pockets stay green while exposed slopes cure to straw.
static float meadowAge(float x,float z,float lift,float marsh,float shade){
 return .40f+.47f*n(x,z,17,745)+.19f*n(z,x,3,731)+.15f*sm(90,260,lift)-.21f*marsh-.17f*shade;
}
static void sowBlades(Layer& l,Tile& t,Instance* out,float dist){
 Falloff f{21.f*thick[level()],8.5f,66};float area=l.size*l.size;int want=mn(l.cap*1.f,needed(f,dist)*area+1);if(t.tried<want)bed.look(t.x*l.size,t.z*l.size,l.size,.24f);
 for(;t.tried<want&&t.count<l.cap;t.tried++){
  RNG r{hash1(t.x*95467u+t.z*7919u+t.tried*26699u+seed)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size,id=r.next(),q=r.next(),tall=r.next(),ripe=r.next();
  float lift=ground(x,z),h=lift-waterAt(x,z);if(h<-.24f||lift>690||bed.taken(x,z,-.03f))continue;
  Site s=look(x,z);if(s.sward<.05f)continue;
  // Grass grows in colonies: broad drifts, knee-high patches and bare gaps.
  float drift=n(x,z,13.f,44),patch=.55f+.34f*drift+.30f*n(x,z,2.9f,88)+.22f*n(x,z,1.1f,993)+.22f*(q-.5f);
  float shade=s.woods*clamp(.60f+.55f*n(x,z,6.3f,275)+.25f*n(z,x,1.6f,118));
  float cover=clamp(.80f+.42f*n(z,x,4.1f,577)+.2f*n(x,z,1.7f,61))*s.sward*(1-.72f*shade);
  float rank=(t.tried+t.jitter)/area,draw=reach(f,rank,cover);
  if(draw<4)continue;
  float marsh=s.fresh?sm(18,2,h):0;
  float reedBed=marsh*sm(2.8f,.1f,h)*sm(-.31f,.28f,drift+.35f*(patch-.52f));
  int form=marsh>q?4:shade>.28f+.4f*q?3:patch>.80f?2:patch>.42f?1:0;
  const float heights[]={.15f,.255f,.45f,.21f,.56f};
  float height=heights[form]*(.62f+.72f*tall)*(.82f+.42f*clamp(patch))*(.45f+.55f*s.sward);
  // Gaps between reed beds expose stones below the waterline.
  height*=1.f+marsh*(.51f*reedBed-.19f-.25f*sm(.40f,.05f,patch));
  float age=clamp(meadowAge(x,z,lift,marsh,shade)+.18f*(ripe-.5f)+(form==0?-.08f:form==2?.14f:form==3?-.16f:form==4?-.1f:0));
  out[t.count++]={x,lift,z,height,r.next()*TAU,age,form+.999f*id,mn(draw,l.range*stretch[level()]*(.86f+.14f*id))};
 }
}
static void sowTufts(Layer& l,Tile& t,Instance* out,float dist){
 Falloff f{2.9f*thick[level()],34,2500};float area=l.size*l.size;int want=mn(l.cap*1.f,needed(f,dist)*area+1);
 for(;t.tried<want&&t.count<l.cap;t.tried++){
  RNG r{hash1(t.x*48611u+t.z*22279u+t.tried*15731u+seed+17)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size,id=r.next(),q=r.next(),tall=r.next();
  float lift=ground(x,z),h=lift-waterAt(x,z);if(h<0||lift>690)continue;
  Site s=look(x,z);if(s.sward<.12f)continue;
  float patch=.55f+.34f*n(x,z,13.f,44)+.30f*n(x,z,2.9f,88)+.26f*(q-.5f);
  float cover=clamp(.86f+.36f*n(z,x,4.1f,577))*s.sward*(1-.72f*s.woods);
  float rank=(t.tried+t.jitter)/area,draw=reach(f,rank,cover);if(draw<16)continue;
  float marsh=s.fresh?sm(18,2,h):0,age=clamp(meadowAge(x,z,lift,marsh,s.woods*.60f)+.18f*(r.next()-.5f)+(patch>.8f?.12f:0));
  int cell=marsh>q?TuftSedge:age>.62f?TuftDry:q<.5f?TuftA:TuftB;
  float height=(marsh>q?.66f:patch>.8f?.56f:patch>.42f?.40f:.29f)*(.72f+.56f*tall)*(.5f+.5f*s.sward);
  out[t.count++]={x,lift,z,height,r.next()*PI,age,cell+.999f*id,mn(draw,l.range*stretch[level()]*(.80f+.2f*id))};
 }
}
static void byReach(Instance* a,int n){ // shell sort, farthest reaching first
 for(int g=n/2;g>0;g/=2)for(int i=g;i<n;i++){Instance v=a[i];int j=i;for(;j>=g&&a[j-g].ao<v.ao;j-=g)a[j]=a[j-g];a[j]=v;}
}
// Drifts. Each kind has its own ground and its own patches: broad sweeps that
// thin raggedly at the edge, with a second kind mixed through some. flora.h
// paints the far meadows from this same function.
struct Bloom{int cell;float amount,size,spread,range;};
static void drifts(float x,float z,float lift,float h,bool fresh,Bloom* out){
 float wet=fresh?sm(26,3,h):sm(.10f,.55f,n(z,x,44,1801)+.3f*n(x,z,9,1802)),high=sm(110,260,lift);
 auto drift=[&](float size,float cut,int key){float v=n(x,z,size,key)+.42f*n(z,x,size*.31f,key+1)+.24f*n(x,z,size*.09f,key+2);return sm(cut,cut+.30f,v);};
 const Bloom kinds[]={
  {Yellow,1.25f*drift(34,.10f,1610)*(1-.5f*high)*(.45f+.55f*wet),.17f,.12f,112},
  {Daisy,1.25f*drift(27,.13f,1620)*(1-wet*.7f)*(1-high*.6f),.17f,.11f,112},
  {Harebell,1.3f*drift(23,.11f,1630)*(1-wet)*(.55f+.45f*high),.18f,.12f,100},
  {Orchid,1.35f*drift(19,.18f,1640)*(.35f+.65f*wet)*(1-high),.20f,.14f,104},
  {Umbel,.17f*drift(41,.26f,1650)*(.5f+.5f*wet)*(1-high),.40f,.20f,126}};
 memcpy(out,kinds,sizeof kinds);
}
static void sowHerbs(Layer& l,Tile& t,Instance* out,float){
 if(t.done)return;t.done=true;float k=stretch[level()];bed.look(t.x*l.size,t.z*l.size,l.size,.20f);
 struct Spot{float x,z,lift,id,big,a,tone,h,open,slope;};static thread_local std::vector<Spot> flowers;flowers.clear();
 Site s_=look((t.x+.5f)*l.size,(t.z+.5f)*l.size);
 // How the wood has fared changes over metres, not from plant to plant. Ask at
 // the nodes of a small grid and read between them.
 constexpr int G=4;Stand node[(G+1)*(G+1)];float dampAt[(G+1)*(G+1)];bool known=false;
 auto fared=[&](float x,float z,float& seep){
  if(!known){known=true;for(int j=0;j<=G;j++)for(int i=0;i<=G;i++){float X=(t.x+i/float(G))*l.size,Z=(t.z+j/float(G))*l.size;node[i+j*(G+1)]=standAt(X,Z,forest(X,Z),ground(X,Z));dampAt[i+j*(G+1)]=n(Z,X,37,1211)+.4f*n(X,Z,11,1212);}}
  float u=mn(G-.001f,mx(0,(x/l.size-t.x)*G)),v=mn(G-.001f,mx(0,(z/l.size-t.z)*G));int i=int(u),j=int(v);u-=i;v-=j;int q=i+j*(G+1);
  auto at=[&](float a,float b,float c,float d){return (a*(1-u)+b*u)*(1-v)+(c*(1-u)+d*u)*v;};const Stand&A=node[q],&B=node[q+1],&C=node[q+G+1],&D=node[q+G+2];
  seep=at(dampAt[q],dampAt[q+1],dampAt[q+G+1],dampAt[q+G+2]);return Stand{at(A.gap,B.gap,C.gap,D.gap),at(A.old,B.old,C.old,D.old),at(A.pole,B.pole,C.pole,D.pole)};};
 for(int i=0;i<340&&t.count<l.cap;i++){
  RNG r{hash1(t.x*30011u+t.z*60013u+i*7873u+seed+29)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size,q=r.next(),id=r.next()*.999f,big=r.next(),a=r.next()*TAU,tone=r.next();
  float lift=ground(x,z),h=lift-waterAt(x,z);if(h<.5f||lift>345||bed.taken(x,z,.05f))continue;
  Site s=look(x,z);
  if(s.sward<.2f&&!(lift>200&&s.slope<.6f))continue;
  // Each species keeps to its own drifts, with ragged edges.
  // Ferns want damp and half shade, bilberry the thin soil of old woods, and
  // under tight young poles there is next to nothing.
  float seep_=0;Stand st{0,0,0};if(s.woods>.01f)st=fared(x,z,seep_);
  float fern=s.woods*sm(.02f,.46f,n(x,z,15,1201)+.34f*n(x,z,3.4f,1202)+.45f*seep_+.22f*st.gap-.10f)*(1-.92f*st.pole);
  float berry=s.woods*sm(-.02f,.42f,n(z,x,11,1301)+.3f*n(x,z,2.6f,1302)-.25f*seep_+.22f*st.old)*(1-fern)*(1-.85f*st.pole);
  float ling=(1-s.woods)*sm(.10f,.52f,n(x,z,46,1401)+.30f*n(x,z,7,1402)+.26f*n(x,z,2.2f,1403)+.32f*sm(40,190,lift)-.12f)*sm(6,16,h);
  float bog=(1-s.woods)*sm(.30f,.62f,n(z,x,33,1501)+.3f*n(x,z,5,1502))*sm(.16f,.05f,s.slope)*(1-ling);
  auto put=[&](int mesh,int cell,float size,float range){out[t.count++]={x,lift,z,size,a,tone*.998f+mesh,cell+id,mn(l.range,range*(.8f+.3f*big))*k};};
  if(st.gap>.5f&&q>1-.055f*sm(.12f,.42f,n(x,z,13,1221)))put(Sprig,Orchid,.50f+.32f*big,92); // tall pink spikes, the first to find a clearing
  else if(q<.51f*fern){
   int variety=tone<.6f?FernA:FernB;
   tone=clamp(.31f*tone+.86f*meadowAge(x,z,lift,seep_,s.woods));
   put(Fern,variety,(.46f+.56f*big)*(1.10f-.26f*tone),74);
  }
  else if(q<.51f*fern+.62f*berry)put(Dome,Bilberry,.18f+.17f*big,40);
  else if(q<.51f*fern+.62f*berry+.92f*ling)put(Dome,Heather,.22f+.32f*sq(big),70);
  else if(q>1-.20f*bog)put(Sprig,Cotton,.30f+.12f*big,92);
  else if(s.open>.22f&&s.slope<.75f)flowers.push_back({x,z,lift,id,big,a,tone,h,s.open,s.slope});
 }
 for(auto&f:flowers){
  if(t.count>=l.cap)break;
  Bloom kinds[5];drifts(f.x,f.z,f.lift,f.h,s_.fresh,kinds);
  float sum=0;for(auto&k_:kinds)sum+=k_.amount;if(sum<.02f)continue;
  // Bare swathes between herb colonies keep the slopes readable at a distance.
  float patch=sm(-.26f,.31f,n(f.x,f.z,22,1419)+.31f*n(f.x,f.z,4,1421));
  float pick=f.tone*mx(1.f,sum)*mix(3.9f,1.42f,patch); // even a full drift leaves room for the grass
  for(auto&k_:kinds){if(pick<k_.amount*.92f){
    out[t.count++]={f.x,f.lift,f.z,k_.size+k_.spread*f.big,f.a,fract(f.tone*7.31f)*.998f+Sprig,k_.cell+f.id,mn(l.range,k_.range*(.8f+.3f*f.big))*k*(level()<2?.88f:1.f)};break;}
   pick-=k_.amount;}
 }
 byReach(out,t.count);
}
static void sowShrubs(Layer& l,Tile& t,Instance* out,float){
 if(t.done)return;t.done=true;float k=stretch[level()];bed.look(t.x*l.size,t.z*l.size,l.size,.34f);
 for(int i=0;i<34&&t.count<l.cap;i++){
  RNG r{hash1(t.x*71993u+t.z*39119u+i*5077u+seed+53)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size,q=r.next(),id=r.next()*.999f,big=r.next(),a=r.next()*TAU,tone=r.next();
  float lift=ground(x,z),h=lift-waterAt(x,z);if(hollows::clear(x,z)||h<.35f||lift>515)continue;
  Site s=look(x,z);
  auto put=[&](int mesh,int cell,float size,float range){
   if(mesh!=Stick&&(clearing(x,z,mesh==Shrub?3.2f:5.5f)||nearTrunk(x,z,mesh==Log?1.1f:.5f)||bed.taken(x,z,mesh==Log?.34f*size:mesh==Shrub?.30f*size:.15f)))return;
   out[t.count++]={x,lift,z,size,a,tone*.998f+mesh,cell+id,mn(l.range,range*(.8f+.3f*big))*k};};
  // Whole trees come down in the gaps and among the old. Most lie the way the
  // worst winds blow, and each rests on the two highest points beneath it.
  if(s.woods>.30f&&lift<240&&i<14){Stand st=standAt(x,z,forest(x,z),lift);
   if(q<.022f+.17f*st.gap+.12f*st.old+.035f*st.pole){float L=8+9*big*(.6f+.4f*st.old),dir=.52f+.75f*(tone-.5f)*(tone>.16f&&tone<.84f?1.f:5.f)+(id<.18f?PI:0),c=cos(dir),d=sin(dir),A=ground(x-.47f*L*c,z-.47f*L*d),B=ground(x+.45f*L*c,z+.45f*L*d),r0=.0235f*L;bool ok=absf(B-A)<.42f*L&&gravel(x,z)>2.6f;float most=-9;
    for(int k=-4;k<=4&&ok;k++){float f=k*.11f,X=x+f*L*c,Z=z+f*L*d,g=ground(X,Z)-mix(A,B,(f+.47f)/.92f);most=mx(most,g);if(g>.55f||bed.taken(X,Z,.25f)||nearTrunk(X,Z,.12f)||hollows::clear(X,Z,1)||clearing(X,Z,4))ok=false;}
    if(ok){out[t.count++]={x,mix(A,B,.47f/.92f)+mx(0,most)+r0*.62f,z,L,dir,tone*.998f+Deadfall,32+clamp((B-A)/(.92f*L)/1.6f+.5f)*.999f,mn(l.range,190)*k};continue;}}}
  float thicket=sm(.16f,.6f,n(x,z,38,1701)+.4f*n(x,z,9,1702)),damp=s.fresh?sm(12,2.5f,h):sm(.42f,.7f,n(z,x,41,1801));
  // Low, wind-pruned juniper just above the forest. Leave the bare
  // spines and the path clear. These clumps add no collision trunks.
  if(lift>300){
   float pocket=sm(-.12f,.44f,n(x,z,54,7934)+.45f*n(z,x,9,7935));
   float lee=sm(-3,14,relief(x+26,z+8)-lift);
   float grow=pocket*lee*sm(515,338,lift)*sm(.78f,.35f,s.slope)*sm(3,7,gravel(x,z));
   if(q<.42f*grow)put(Shrub,Juniper,(.36f+.70f*big)*sm(590,305,lift),185);
   continue;
  }
  if(s.shoreline>.4f){
   if(q<.055f*s.shoreline)put(Log,30,.9f+2.6f*big*big,120);          // driftwood
   else if(q<.12f)put(Stick,30,.35f+.5f*big,34);
   continue;
  }
  if(s.sward<.25f)continue;
  if(s.woods>.35f){
   if(q<.030f*s.woods)put(Log,31,2.6f+4.2f*big,130);
   else if(q<.058f*s.woods)put(Stump,31,.34f+.32f*big,90);
   else if(q<.42f*s.woods)put(Stick,31,.45f+.85f*big,42);
   else if(q>.965f)put(Shrub,Juniper,.40f+.55f*big,150);
  }else if(q<.17f*thicket*s.open)put(Shrub,tone<.16f+.7f*damp?Willow:Juniper,.38f+.75f*big*big+.15f*thicket,190);
 }
 byReach(out,t.count);
}
static void sowLitter(Layer& l,Tile& t,Instance* out,float){
 if(t.done)return;t.done=true;
 for(int i=0;i<34&&t.count<l.cap;i++){
  RNG r{hash1(t.x*15683u+t.z*88397u+i*3571u+seed+71)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size,q=r.next(),id=r.next()*.999f,big=r.next(),a=r.next()*TAU,tone=r.next();
  float lift=ground(x,z),h=lift-waterAt(x,z);if(h<.3f)continue;
  Site s=look(x,z);int cell=-1;float size=.62f+.24f*big;
  if(s.fresh&&h<1.65f&&s.slope<.54f&&q<.27f*sm(1.65f,.32f,h)){
   cell=q<.067f?Twigs:Needles;size*=.67f;
  }else if(s.shoreline>.3f){ // wrack line, where the last high tide left it
   continue; // the beaches are clean: no torn weed anywhere
  }else if(s.woods>.12f&&s.slope<.7f){
   float under=sm(.12f,.5f,s.woods);
   float pocket=sm(-.38f,.3f,n(x,z,5.f,1952));
   if(q<(.25f+.32f*pocket)*under)cell=Needles;else if(q<(.45f+.25f*pocket)*under)cell=Twigs;else if(q<.86f*under&&n(x,z,4.3f,1951)>.12f)cell=Moss;
  }
  if(cell>=0)out[t.count++]={x,lift,z,size,a,tone*.998f+Litter,cell+id,l.range*stretch[level()]*(.78f+.22f*big)};
 }
 byReach(out,t.count);
}
static void rock(Tile& t,Layer& l,Instance* out,float x,float z,float size,RNG& r){
 if(t.count>=l.cap||hollows::clear(x,z)||onSlab(x,z,.05f))return;
 float k=stretch[level()],lift=ground(x,z),turn=r.next()*TAU,tone=r.next(),squat=r.next();
 // A stone lies in the ground, not on a point of it. Sink it until its lower
 // side is covered, and let the hill bury the upper one.
 float y=lift-size*.20f;if(size>.16f){float R=.80f*size,low=1e9f,high=-1e9f;for(int q=0;q<8;q++){float g=ground(x+R*cos(q*PI/4),z+R*sin(q*PI/4));low=mn(low,g);high=mx(high,g);}y=mn(y,low-size*.17f);if(lift-y>.92f*size)return;}
 out[t.count++]={x,y,z,size,turn,tone*.998f+Rock,.62f+squat*.37f,mn(l.range,mn(26+size*190,250.f))*k};
}
// The size a stone in this square metre would have, before anything is asked of
// the ground: the first four draws of its dice.
static bool stoneIn(int X,int Z,float&x,float&z,float&size){
 RNG r{hash1(98657u*X+Z+seed+5434)};float a=r.next();if(a>.44f)return false;x=X+r.next();z=Z+r.next();size=pow(r.next(),4.);return a<.30f&&size>.12f;
}
static bool crowdedBy(int X,int Z,float x,float z,float size){
 float mine=0,a,b,s;if(!stoneIn(X,Z,a,b,mine))return false;
 for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)if((i||j)&&stoneIn(X+i,Z+j,a,b,s)&&(s>mine||(s==mine&&(i>0||(i==0&&j>0))))){float other=.024f+s*1.1f;if(len(a-x,b-z)<.72f*(other+size))return true;}
 return false;
}
static void sowStones(Layer& l,Tile& t,Instance* out,float){
 if(t.done)return;t.done=true;int n0=int(l.size);
 for(int i=0;i<laidN;i++){auto&q=laid[i];if(fl(q.x/l.size)!=t.x||fl(q.z/l.size)!=t.z||t.count>=l.cap||coveAt(q.x,q.z,2)>.1f)continue;float R=.8f*q.s,low=1e9f;for(int k=0;k<8;k++)low=mn(low,ground(q.x+R*cos(k*PI/4),q.z+R*sin(k*PI/4)));
  // Its shape follows from where it lies, so nudge it until the dice agree.
  float x=q.x;for(int k=0;k<200;k++,x+=1/64.f)if(int(hash1(U(int(x*64))*31u+U(int(q.z*64)))%rockShapes)==q.shape)break;
  out[t.count++]={x,mn(ground(q.x,q.z)-.18f*q.s,low-.12f*q.s),q.z,q.s,q.turn,.4f*.998f+Rock,q.squat,mn(l.range,250.f)*stretch[level()]};}
 for(int j=0;j<n0;j++)for(int i=0;i<n0;i++){
  int X=t.x*n0+i,Z=t.z*n0+j;RNG r{hash1(98657u*X+Z+seed+5434)};
  float a=r.next();if(a>.44f)continue;
  float x=X+r.next(),z=Z+r.next(),coast=ground(x,z)-waterAt(x,z);if(coast< -1||coveAt(x,z,2)>.1f)continue;
  float steep=slopeAt(x,z);if(steep>.98f)continue; // loose stones do not cling to a cliff
  float macro=len(relief(x+3,z)-relief(x-3,z),relief(x,z+3)-relief(x,z-3))/6;if(macro>.86f)continue;
  // Why would stones be here? They fall from faces above and gather at their
  // foot, waves and streams wash them clean, ice left trains of them, and
  // elsewhere the turf has long closed over all but a few.
  float above=0;if(macro<.72f){float dx=relief(x+3,z)-relief(x-3,z),dz=relief(x,z+3)-relief(x,z-3),m=len(dx,dz);if(m>.12f){dx/=m;dz/=m;for(float d:{14.f,30.f,58.f})above=mx(above,sm(.62f,1.05f,(relief(x+dx*(d+7),z+dz*(d+7))-relief(x+dx*(d-7),z+dz*(d-7)))/14)*(1.15f-d/75));}}
  float train=sm(.30f,.56f,n(x*.42f+z*.9f,z*.42f-x*.9f,17,977)*.7f+.6f*n(x,z,64,978)),shore=.82f*sm(5,1,coast);
  float k=mn(1.35f,shore+.95f*above+.62f*train+.34f*sm(.25,.84,steep)+.10f*sm(.15f,.59f,n(x,z,21,976)));
  // On exposed turf, let a few glacial stones break through in
  // clusters. Reuse the same ground, path, slab and planting checks.
  if(coast>6&&macro<.42f&&a<.067f){
   float seams=sm(.16f,.48f,n(x,z,31,3291)+.42f*n(x,z,7,3292));
   k=mx(k,.69f*seams);
  }
  if(a>.012f+.3f*k)continue;
  float size=.024f+pow(r.next(),4.)*(.24f+1.06f*k);
  if(size>.28f&&(gravel(x,z)<2.8f||macro>.70f))continue;
  if(size>.14f){bool set=false;for(int i=0;i<glades;i++)set|=sq(glade[i].x-x)+sq(glade[i].z-z)<sq(mn(14.f,glade[i].r));if(set)continue;}
  // Two big stones do not share one place. The larger keeps it. Neighbours are
  // asked by the same dice, so every tile gives the same answer.
  if(size>.22f&&(nearTrunk(x,z,.55f*size)||crowdedBy(X,Z,x,z,size)))continue;
  rock(t,l,out,x,z,size,r);
  // Blocks shed smaller pieces, mostly downhill, so stones come in families.
  if(size>.24f){
   float dx=relief(x+2,z)-relief(x-2,z),dz=relief(x,z+2)-relief(x,z-2),m=mx(.4f,len(dx,dz));
   int kin=2+int(r.next()*5+3*sm(.3f,.8f,steep));
   for(int c=0;c<kin;c++){float g=r.next()*TAU,d=size*(.95f+1.5f*r.next()),fall=size*2.1f*r.next()*sm(.12f,.7f,steep);
    float u=x+cos(g)*d-dx/m*fall,v=z+sin(g)*d-dz/m*fall,s=size*(.07f+.34f*sq(r.next()));if(gravel(u,v)>2.4f&&len(u-x,v-z)>.80f*(size+s))rock(t,l,out,u,v,mx(.03f,s),r);}
  }
 }
 byReach(out,t.count);
}
static void sowPebbles(Layer& l,Tile& t,Instance* out,float dist){
 Falloff f{9.f*thick[level()],5,16};float area=l.size*l.size;int want=mn(l.cap*1.f,needed(f,dist)*area+1);
 for(;t.tried<want&&t.count<l.cap;t.tried++){
  RNG r{hash1(t.x*62071u+t.z*10753u+t.tried*9203u+seed+97)};r.next();
  float x=(t.x+r.next())*l.size,z=(t.z+r.next())*l.size;
  float lift=ground(x,z),h=lift-waterAt(x,z);if(h<-.81f)continue;
  // Small inland spill fans on bare slopes and trail edges. Reuse the
  // shoreline pebble pool, keeping the tile and instance caps unchanged.
  float bank=sm(6,2.2f,h)*sm(-.81f,-.14f,h);
  if(h>6){
   float path=gravel(x,z);
   float edge=sm(1.1f,2.f,path)*sm(3.8f,2.2f,path);
   float talus=sm(90,250,lift)*sm(-.09f,.46f,n(x,z,15,2191));
   bank=mx(.33f*edge,.50f*talus);
   if(bank<.04f)continue;
  }
  float cover=bank*clamp(.45f+.75f*n(x,z,3.1f,2101)+.5f*n(z,x,.9f,2102));
  float draw=reach(f,(t.tried+t.jitter)/area,cover);if(draw<2.5f)continue;
  float size=.012f+.058f*r.next()*sq(r.next())+.01f*r.next(),turn=r.next()*TAU,tone=r.next(),squat=r.next();
  out[t.count++]={x,lift-size*.12f,z,size,turn,tone*.998f+Rock,.6f+squat*.39f,mn(draw,l.range*stretch[level()]*.95f)};
 }
}
enum{Lawn,Meadow,Herbs,Shrubs,Floor,Stones,Shingle,Layers};
static Layer layers[Layers]={
 {4,64,430,58,sowBlades,0,0},{8,128,235,330,sowTufts,0,0},{8,64,330,126,sowHerbs,0,0},{16,64,34,215,sowShrubs,0,0},
 {4,16,30,19,sowLitter,0,0},{8,128,60,250,sowStones,0,0},{4,16,180,18,sowPebbles,0,0}};
static float rangeOf(const Layer& l){return l.range*stretch[level()];}
inline float tileDistance(const Layer& l,int x,int z){
 float dx=mx(0,absf((x+.5f)*l.size-player.x)-.5f*l.size),dz=mx(0,absf((z+.5f)*l.size-player.z)-.5f*l.size);return len(dx,dz);}
static Tile& tend(Layer& l,int x,int z,float dist){
 Tile& t=l.tile(x,z);
 if(t.gen!=season||t.x!=x||t.z!=z){t.gen=season;t.x=x;t.z=z;t.count=t.tried=0;t.done=false;t.jitter=rand2(x,z,seed+313);}
 l.sow(l,t,l.items(t),dist);return t;
}
void Bed::look(float x0,float z0,float size,float least){
 n=0;Layer& l=layers[Stones];if(!l.tiles)return;
 for(int j=fl((z0-3)/l.size);j<=fl((z0+size+3)/l.size);j++)for(int i=fl((x0-3)/l.size);i<=fl((x0+size+3)/l.size);i++){Tile& t=tend(l,i,j,0);Instance* v=l.items(t);
  for(int k=0;k<t.count&&n<96;k++){float s=v[k].s;if(s<least)continue;if(v[k].x<x0-s-2||v[k].x>x0+size+s+2||v[k].z<z0-s-2||v[k].z>z0+size+s+2)continue;at[n++]={v[k].x,v[k].z,.80f*s};}}
}
static void newSeason(){
 ++season;
 for(auto& l:layers)if(!l.tiles){l.tiles=(Tile*)calloc(size_t(l.ring)*l.ring,sizeof(Tile));l.pool=(Instance*)calloc(size_t(l.ring)*l.ring*l.cap,sizeof(Instance));}
}
constexpr float slack=4.65f; // farthest a sprint carries the walker between refreshes
// Sow a slice of every layer ahead of need, so a refresh finds it ready.
static void sowAhead(){
 static int slice;slice=(slice+1)&15;
 for(auto& l:layers){
  float R=rangeOf(l)+slack+4;int x0=fl((player.x-R)/l.size),x1=fl((player.x+R)/l.size),z0=fl((player.z-R)/l.size),z1=fl((player.z+R)/l.size);
  for(int z=z0;z<=z1;z++)if(((z+int(&l-layers)*3)&15)==slice)for(int x=x0;x<=x1;x++){float d=tileDistance(l,x,z);if(d<R)tend(l,x,z,mx(0,d-slack-4));}
 }
}
// After a jump nothing here has been sown. Every tile grows from its own dice,
// so all cores can share the work: stones first, since the rest asks for them.
static void sowHere(){
 struct Job{int k,x,z;float d;};static std::vector<Job> jobs;
 for(int turn=0;turn<2;turn++){jobs.clear();
  for(int k=0;k<Layers;k++){if((k==Stones)!=(turn==0))continue;Layer& l=layers[k];
   float R=turn?rangeOf(l)+slack+4:mx(rangeOf(l),rangeOf(layers[Shrubs]))+slack+l.size+8;
   for(int z=fl((player.z-R)/l.size);z<=fl((player.z+R)/l.size);z++)for(int x=fl((player.x-R)/l.size);x<=fl((player.x+R)/l.size);x++){float d=tileDistance(l,x,z);if(d<R)jobs.push_back({k,x,z,mx(0,d-slack-4)});}}
  geology::rows(0,int(jobs.size()),[&](int i){auto&j=jobs[i];tend(layers[j.k],j.x,j.z,j.d);});}
}
// ------------------------------------------------------ visible instances
static Instance* bucket[All];static int held[All],room[All];
inline void show(int mesh,const Instance& v){
 if(held[mesh]==room[mesh]){room[mesh]=room[mesh]?room[mesh]*2:512;bucket[mesh]=(Instance*)realloc(bucket[mesh],room[mesh]*sizeof(Instance));}
 bucket[mesh][held[mesh]++]=v;
}
static int stones(){int n=0;for(int m=Rock;m<Meshes;m++)n+=held[m];return n;}
// A blade needs its full curve only underfoot. Past that the extra rows are
// smaller than a pixel at the size a frame is really drawn.
static float bladeNear(){return player.quality>=2?4.7f:player.quality==1?3.6f:2.6f;}
static float bladeLow(){return player.quality>=2?16.f:player.quality==1?10.5f:9.f;}
static float bladeMid(){return player.quality>=2?11.f:player.quality==1?9.f:7.f;}
static void gather(float aspect,bool everything=false){
 auto& p=player;for(int& h:held)h=0;
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch),hf=mx(.685f,lensNow()*1.12f)*aspect*(viewRoll!=0?1.35f:1.f);
 for(int i=0;i<woods;i++){auto&o=grove[i];if(o.s*o.w<9.5f)continue;float X=o.x-p.x,Z=o.z-p.z,D=len(X,Z);if(D>34*stretch[level()]+slack||(!everything&&D>6&&b*X-a*Z<-3))continue;
  show(Roots,{o.x,o.y+.1f,o.z,(.62f+.062f*o.s)*o.w,o.a+1,o.b*.998f+Roots,33,34*stretch[level()]});}
 for(int i=0;i<2;i++){ // what grows on and under the rock
  auto&s=hollows::site[i];auto&x=hollows::extent[i];if(p.x-s.x<x.u0-80||p.x-s.x>x.u1+80||s.z-p.z<x.t0-80||s.z-p.z>x.t1+80)continue;
  for(auto&n:hollows::nooks[i]){float X=n.x-p.x,Z=n.z-p.z,D=len(X,Z);if(D>n.r*stretch[level()]+slack)continue;
   float F=b*X-a*Z,S=absf(a*X+b*Z),up=n.y-eyeHeight,deep=F*e+f*up;if(!everything&&D>9&&(deep<-3||S>mx(0,deep)*hf+3+absf(f)*absf(up)))continue;
   Instance v{n.x,n.y,n.z,n.s,n.a,n.b,n.w,n.r*stretch[level()]};int mesh=n.mesh;
   if(mesh==Blade&&D>4.5f+slack)mesh=D>13+slack?BladeLow:BladeMid;
   if(mesh==Fern&&D>14)mesh=FernFar;
   if(mesh==Rock){float size=n.s/mx(1,D);mesh=Rock+3*int(hash1(U(int(n.x*64))*31u+U(int(n.z*64)))%rockShapes)+(size>.045f&&n.s>.10f?0:size>.010f?1:2);}
   show(mesh,v);}
 }
 for(auto&n:hollows::placed){float D=len(n.x-p.x,n.z-p.z);if(D>n.r*stretch[level()]+slack)continue;int mesh=n.mesh;
  if(mesh==Blade&&D>4.5f+slack)mesh=D>13+slack?BladeLow:BladeMid;if(mesh==Fern&&D>14)mesh=FernFar;if(mesh==Dome&&D>12)mesh=DomeFar;
  if(mesh==Rock){float size=n.s/mx(1,D);mesh=Rock+3*int(hash1(U(int(n.x*64))*31u+U(int(n.z*64)))%rockShapes)+(size>.045f&&n.s>.10f?0:size>.010f?1:2);}
  show(mesh,{n.x,n.y,n.z,n.s,n.a,n.b,n.w,n.r*stretch[level()]});}
 for(int k=0;k<Layers;k++){
  // Chips of a boulder may lie a few metres outside its own tile.
  Layer& l=layers[k];float spill=k==Stones?5.f:0,R=rangeOf(l)+slack+spill;bool solid=k==Stones||k==Shrubs;
  int x0=fl((p.x-R)/l.size),x1=fl((p.x+R)/l.size),z0=fl((p.z-R)/l.size),z1=fl((p.z+R)/l.size);
  for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
   float d=tileDistance(l,x,z);if(d>=R)continue;
   float X=(x+.5f)*l.size-p.x,Z=(z+.5f)*l.size-p.z,F=b*X-a*Z,S=absf(a*X+b*Z);
   float pad=l.size*.75f+3.2f+.13f*len(X,Z),lift=relief(X+p.x,Z+p.z)-eyeHeight;
   float deep=mx(F*e+f*lift,F*e-absf(f)*absf(lift));
   bool seen=everything||(deep+pad>=0&&S<=mx(0,deep)*hf+pad*1.6f+absf(f)*absf(lift));
   // Casters behind the eye still throw shadows into view.
   if(!seen&&!(solid&&d<50)&&!(k==Herbs&&d<14))continue;
   // Skip an entire herb tile only beyond its shadow and mirror ranges.
   if(!everything&&!solid&&d>132&&l.size<=16){
    float top=-1e5f;
    int ix=fl((x*l.size+L)*.25f),iz=fl((z*l.size+L)*.25f),end=int(l.size*.25f)+2;
    if(ix>0&&iz>0&&ix+end<N&&iz+end<N){
     for(int j=-1;j<=end;j++)for(int i=-1;i<=end;i++)top=mx(top,H[(iz+j)*N+ix+i]);
     if(ridgeline::blocked(p.x+X,p.z+Z,top+8,len(X,Z),eyeHeight))continue;
    }
   }
   Tile& t=tend(l,x,z,mx(0,d-slack));Instance* v=l.items(t);
   bool sorted=k==Herbs||k==Shrubs||k==Floor||k==Stones; // farthest reaching first
   for(int i=0;i<t.count;i++){
    if(v[i].ao+slack+spill<=d){if(sorted)break;continue;}
    float vx_=v[i].x-p.x,vz_=v[i].z-p.z,D=len(vx_,vz_);if(D>v[i].ao+slack)continue;
    if(k==Lawn&&coveAt(v[i].x,v[i].z,-1.2f)>.5f)continue; // trodden flat where the guns lie
    // A tile is let in whole. What of it lies well outside the view, however the
    // eye may move before the next look, need not reach the graphics chip.
    if(!everything&&!solid&&D>9&&!(k==Herbs&&D<16)&&f>-.6f&&f<.6f){float ahead=b*vx_-a*vz_;if(ahead<-4.5f||absf(a*vx_+b*vz_)>mx(0,ahead)*hf/mx(.6f,e-absf(f)*.685f)+.13f*D+4.6f)continue;}
    if(k==Lawn)show(D<bladeNear()?Blade:D<bladeMid()?BladeMid:D<bladeLow()?BladeLow:BladeFar,v[i]);
    else if(k==Meadow){if(D>10-slack)show(Tuft,v[i]);}
    else{
     int mesh=int(v[i].b);
     if(mesh==Rock){
      int shape=int(hash1(U(int(v[i].x*64))*31u+U(int(v[i].z*64)))%rockShapes);
      float size=v[i].s/mx(1,D);mesh=Rock+3*shape+(size>.045f&&v[i].s>.10f?0:size>.010f?1:2);
     }
     if(mesh==Fern&&D>14)mesh=FernFar;
     if(mesh==Dome&&D>(player.quality>=2?16.f:7.f))mesh=DomeFar;
     if(D>15+3.2f*v[i].s&&(mesh==Log||mesh==Deadfall))mesh=mesh==Log?LogFar:DeadfallFar;
     // Near by, kelp is a heap of real straps. They settle flat with distance.
     if(mesh==Litter&&int(v[i].w)==Kelp&&D<13+slack){Instance s=v[i];s.w=34+fract(s.w);s.ao=13;s.s*=1.18f;show(Wrack,s);}
     show(mesh,v[i]);
    }
   }
  }
 }
}
}
