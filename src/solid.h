#pragma once
// Stones, logs and stumps the walker can bump into, step over and stand on.
// Each one close by is turned into a small height map of its own drawn
// shape, so boots meet the surface the eye sees.
namespace solid{
using cover::P3;
constexpr int side=56;
struct Block{float x,z,x0,z0,cell,top;int w,h;bool used;float y[side*side];};
static Block block[96];static int count;static float atX=1e9f,atZ=1e9f;static U era;
// The same steps as the dead wood and stone branch of cover.vert.
static P3 settle(const Instance& o,int mesh,const Vertex& a){
 auto fr=[](float v){return v-fl(v);};
 float v=fr(o.b),x=a.x,y=a.y,z=a.z;
 bool stone=mesh>=cover::Rock&&mesh<cover::Meshes;
 if(stone){
  if(fr(v*23.7f)>.5f)x=-x;
  float t=(v-.5f)*.5f,c=cos(t),s=sin(t),X=c*x-s*y;y=s*x+c*y;x=X;
  y*=.62f+.5f*o.w;x*=1+.25f*(fr(v*7.7f)-.5f);
 }
 float c=cos(o.a),s=sin(o.a),X=o.x+(c*x-s*z)*o.s,Z=o.z+(s*x+c*z)*o.s;
 int kind=fl(o.w);
 float base=stone?o.y:mesh==cover::Deadfall?o.y+a.x*o.s*(fr(o.w)-.5f)*1.6f:relief(X,Z)+o.y-relief(o.x,o.z)+(mesh==cover::Log?o.s*(kind==30?.022f:.014f):0);
 return {X,base+y*o.s,Z};
}
static void shape(Block& b,const Instance& o,int mesh){
 const auto& m=cover::models[mesh];static P3 p[4096];int n=m.nv<4096?m.nv:4096;
 float lo[2]={1e9f,1e9f},hi[2]={-1e9f,-1e9f};b.top=-1e9f;
 for(int i=0;i<n;i++){p[i]=settle(o,mesh,m.v[i]);lo[0]=mn(lo[0],p[i].x);lo[1]=mn(lo[1],p[i].z);hi[0]=mx(hi[0],p[i].x);hi[1]=mx(hi[1],p[i].z);b.top=mx(b.top,p[i].y);}
 b.x=o.x;b.z=o.z;b.cell=mx(.045f,mx(hi[0]-lo[0],hi[1]-lo[1])/(side-3));
 b.x0=lo[0]-b.cell;b.z0=lo[1]-b.cell;b.w=(int)mn(side,int((hi[0]-lo[0])/b.cell)+3);b.h=(int)mn(side,int((hi[1]-lo[1])/b.cell)+3);
 for(float& y:b.y)y=-1e9f;
 for(int t=0;t+2<m.ni;t+=3){
  if(m.ix[t]>=n||m.ix[t+1]>=n||m.ix[t+2]>=n)continue;
  P3 A=p[m.ix[t]],B=p[m.ix[t+1]],C=p[m.ix[t+2]];
  float d=(B.x-A.x)*(C.z-A.z)-(C.x-A.x)*(B.z-A.z);if(absf(d)<1e-9f)continue;
  int i0=int((mn(A.x,mn(B.x,C.x))-b.x0)/b.cell),i1=int((mx(A.x,mx(B.x,C.x))-b.x0)/b.cell)+1,j0=int((mn(A.z,mn(B.z,C.z))-b.z0)/b.cell),j1=int((mx(A.z,mx(B.z,C.z))-b.z0)/b.cell)+1;
  for(int j=j0<0?0:j0;j<=j1&&j<b.h;j++)for(int i=i0<0?0:i0;i<=i1&&i<b.w;i++){
   float x=b.x0+i*b.cell-A.x,z=b.z0+j*b.cell-A.z,u=(x*(C.z-A.z)-(C.x-A.x)*z)/d,v=((B.x-A.x)*z-x*(B.z-A.z))/d;
   if(u<-.02f||v<-.02f||u+v>1.02f)continue;
   float& y=b.y[i+j*side];y=mx(y,A.y+u*(B.y-A.y)+v*(C.y-A.y));
  }
 }
}
static void around(float x,float z){
 using namespace cover;
 if(era==season&&sq(x-atX)+sq(z-atZ)<1)return;
 if(era!=season){count=0;era=season;}
 atX=x;atZ=z;for(int i=0;i<count;i++)block[i].used=false;
 for(int k:{int(Shrubs),int(Stones)}){
  Layer& l=layers[k];int x0=fl((x-10)/l.size),x1=fl((x+10)/l.size),z0=fl((z-10)/l.size),z1=fl((z+10)/l.size);
  for(int Z=z0;Z<=z1;Z++)for(int X=x0;X<=x1;X++){
   Tile& t=tend(l,X,Z,0);Instance* v=l.items(t);
   for(int i=0;i<t.count;i++){
    int mesh=int(v[i].b);if(mesh<Log)continue;
    // Smaller stones roll under a boot. Logs reach half their length.
    if(mesh>=Meshes&&mesh!=Deadfall)continue;float reach=mesh==Rock?1.25f*v[i].s:mesh==Log||mesh==Deadfall?.55f*v[i].s:.9f*v[i].s;
    if(mesh==Rock&&v[i].s<.30f||sq(v[i].x-x)+sq(v[i].z-z)>sq(3.2f+reach))continue;
    bool have=false;for(int b=0;b<count&&!have;b++)if(block[b].x==v[i].x&&block[b].z==v[i].z)have=block[b].used=true;
    if(have)continue;
    int slot=-1;for(int b=0;b<count;b++)if(!block[b].used&&sq(block[b].x-x)+sq(block[b].z-z)>64){slot=b;break;}
    if(slot<0){if(count==96)continue;slot=count++;}
    if(mesh==Rock)mesh=Rock+3*int(hash1(U(int(v[i].x*64))*31u+U(int(v[i].z*64)))%rockShapes)+1;
    shape(block[slot],v[i],mesh);block[slot].used=true;
   }
  }
 }
}
// Highest solid surface at a point, or far below ground where there is none.
static float (*also)(float,float)=nullptr; // a floor somebody built
static float topAt(float x,float z){
 around(player.x,player.z);float best=also?also(x,z):-1e9f;
 for(int k=0;k<count;k++){
  const Block& b=block[k];float u=(x-b.x0)/b.cell,v=(z-b.z0)/b.cell;if(u<0||v<0||u>=b.w-1||v>=b.h-1||b.top<best)continue;
  int i=int(u),j=int(v);u-=i;v-=j;const float* a=b.y+i+j*side;
  float w[4]={(1-u)*(1-v),u*(1-v),(1-u)*v,u*v},c[4]={a[0],a[1],a[side],a[side+1]},s=0,y=0;
  for(int q=0;q<4;q++)if(c[q]>-1e8f){s+=w[q];y+=w[q]*c[q];}
  if(s>.45f&&y/s<feet+6)best=mx(best,y/s); // a stone on the hill is no wall in the cave below
 }
 return best;
}
}
