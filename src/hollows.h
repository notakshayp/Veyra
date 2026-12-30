#pragma once
#include <vector>
// Two caves cut through solid rock. The land above them stays a height field
// that can be walked; here the rock underneath is a volume. Passages are laid
// out as a plan of tubes, halls and shafts. The rock then breaks the way real
// rock does: along bedding planes and joints, whole blocks at a time, so
// ledges, slabs and overhangs come from which blocks have fallen out.
// Local axes: u east, t north, y up, in metres from each site.
namespace hollows {
struct Site{float x,z,base,hand;const char* name;};
static Site site[]={{-1480,-96,LH,1,"Veil Falls"},{-260,64,45,1,"Raven Hollow"}};
struct Box{float u0,u1,t0,t1,y0,y1;};
// Heights are above the lake for the first and above the doorstep for the second.
static Box extent[]={{-58,90,-20,186,-7,43},{-62,46,-8,142,-23,21}};
constexpr float cell=.32f,coarse=.64f;
inline float rnd3(int a,int b,int c,U k){return (hash1(U(a)*73856093u^U(b)*19349663u^U(c)*83492791u^k*2654435761u)>>8)*(1.f/16777216.f);}
// Smooth noise in three dimensions, -1 to 1.
static float vn(float x,float y,float z,U k){
 int a=fl(x),b=fl(y),c=fl(z);x-=a;y-=b;z-=c;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 auto v=[&](int i,int j,int l){return rnd3(a+i,b+j,c+l,k);};
 return 2*mix(mix(mix(v(0,0,0),v(1,0,0),x),mix(v(0,1,0),v(1,1,0),x),y),mix(mix(v(0,0,1),v(1,0,1),x),mix(v(0,1,1),v(1,1,1),x),y),z)-1;
}
// ---- The plan ----------------------------------------------------------------
// Passage nodes: place, floor, half width, height, lean of the walls.
struct Node{float u,t,y,w,h,lean;};
struct Path{std::vector<Node> n;float box;bool walk=true;}; // box: 0 worn round, 1 square-shouldered
struct Hall{float u,t,y,ru,rt,h,turn;};
struct Shaft{float u,t,y0,y1,ru,rt,turn,flare,lean;};
struct Pillar{float u,t,r,lean;};
struct Boulder{float u,t,y,a,b,c;float m[9];float far;float cut[7][4];};
struct Creek{float u,t,w,y;}; // half width and water level
static std::vector<Path> paths[2];static std::vector<Hall> halls[2];static std::vector<Shaft> shafts[2];
static std::vector<Pillar> pillars[2];static std::vector<Boulder> boulders[2];
static std::vector<Creek> creek[2]; // 0: to the lip of the falls. 1: into the skylight.
struct Pool{float u,t,ru,rt,bed;};static std::vector<Pool> pools[2];
static std::vector<Node> river; // the lake's own water, reaching in under the hill
// Where each fall lands and how much comes down, for the ears.
struct Landing{float x,y,z,power,flow;};static Landing landing[2];
// Two caves are cut from one plan, but in a world that draws its own neither is
// the same twice. Each may be turned left for right, its passages wander, its
// halls stretch, and some ways down were never opened. Both ends stay put.
static float mir[2]={1,1};static bool bent=false;static U bendKey=0;static bool found=true;
static void bend(int i,float&u,float&t){
 if(bent){float m=sm(15,36,t)*(i?sm(12,34,len(u+46,t-120)):sm(14,36,len(u-74,t-104))*sm(172,140,t)),a=vn(u/34,1.3f+i*9,t/34,bendKey),b=vn(u/34,7.9f+i*9,t/34,bendKey+1);u+=7.5f*m*a;t+=5.f*m*b;}
 u*=mir[i];
}
struct Mark{float u,t;};static Mark cone[2],lime,black,deep; // spots the rest of the furnishing asks about
static void plan_();
static void lay(){
 static const Box box[]={{-58,90,-20,186,-7,43},{-62,46,-8,142,-23,21}};RNG r_{hash1(seed*19+4021)};r_.next();
 bent=heart.own;bendKey=hash1(seed+611)&0xffff;if(!bent)mir[1]=1;mir[0]=bent&&r_.next()<.5f?-1:1;for(int i=0;i<2;i++){extent[i]=box[i];if(mir[i]<0){extent[i].u0=-box[i].u1;extent[i].u1=-box[i].u0;}}
 plan_();
 auto at=[](int i,float u,float t){bend(i,u,t);return Mark{u,t};};cone[0]=at(0,5,59);cone[1]=at(1,-17,86);lime=at(0,24.5f,131);black=at(0,-10,125);deep=at(1,12.2f,124.2f);
 if(!bent)return;
 auto in=[&](float a,float b){return a+(b-a)*r_.next();};
 // Raven Hollow has two ways down and a crawl round the side; Veil Falls a low
 // way with a climbing crack, and slots for the light. Not every world has all.
 float w=r_.next();if(w<.30f)paths[1][1].n.clear();else if(w<.55f){paths[1][2].n.clear();paths[1][3].n.clear();}else if(w<.78f)paths[1][3].n.clear();
 if(r_.next()<.35f)paths[0][6].n.clear();if(r_.next()<.4f)paths[0][2].n.clear();if(r_.next()<.4f)paths[0][3].n.clear();
 for(int i=0;i<2;i++){
  for(auto&p:paths[i]){float k=in(1.f,1.28f),tall=in(.94f,1.2f);bool door=&p==&paths[0][0]||&p==&paths[0][1]||&p==&paths[1][0];for(auto&q:p.n){bend(i,q.u,q.t);q.lean*=mir[i];if(!door){q.w*=k;q.h*=tall;}}}
  for(auto&q:halls[i]){bend(i,q.u,q.t);q.turn=q.turn*mir[i]+in(-.25f,.25f);q.ru*=in(.90f,1.10f);q.rt*=in(.90f,1.10f);q.h*=in(.82f,1.03f);}
  for(auto&q:shafts[i]){bend(i,q.u,q.t);q.turn*=mir[i];float k=in(.8f,1.15f);if(q.ru>2){q.ru*=k;q.rt*=k;}}
  for(auto&q:pillars[i]){bend(i,q.u,q.t);q.lean*=mir[i];q.r*=in(.85f,1.2f);}
  for(auto&q:pools[i])bend(i,q.u,q.t);
 }
 for(auto&q:river)bend(0,q.u,q.t);
}
static void plan_(){
 for(int i=0;i<2;i++){paths[i].clear();halls[i].clear();shafts[i].clear();pillars[i].clear();boulders[i].clear();creek[i].clear();pools[i].clear();}
 // Veil Falls. A ledge behind the water, a throat with the river in it, a
 // collapsed hall open to the sky, then the way divides.
 auto& v=paths[0];
 v.push_back({{{16,-9,1.6f,2.2f,4.0f,0},{11.5f,-3.5f,1.65f,2.6f,4.6f,0},{8,.5f,1.6f,3.1f,5.8f,.15f},{1,5,1.45f,3.7f,8.6f,.2f},{-8,6.5f,1.3f,2.6f,5.4f,-.2f}},.3f});
 v.push_back({{{2,4,1.5f,5.4f,8.2f,.28f},{4,15,1.6f,5.0f,6.6f,.22f},{0,28,1.8f,3.9f,4.9f,-.16f},{2,44,2.1f,4.9f,7.4f,.1f},{7,50,2.2f,4,7,0}},.35f});
 v.push_back({{{-8,7,1.9f,1.4f,2.8f,.2f},{-16,1.5f,2.3f,1.3f,2.5f,.3f}},.7f,false});           // a crack of daylight on the west side
 v.push_back({{{6,17,7.6f,1.5f,2.3f,.3f},{12,9,8.6f,1.3f,2.4f,.4f},{15,1,9.3f,1.5f,2.0f,.4f}},.8f,false}); // and a slot above the mouth
 v.push_back({{{-9,60,0,3,6,0},{-17,67,.3f,2.7f,5.2f,.25f},{-28,81,-.75f,2.0f,4.6f,-.3f},{-27,97,-.7f,1.9f,3.7f,.35f},{-17,112,-.6f,2.5f,4.9f,.1f},{-12,121,0,3,6,0}},.45f}); // follows the water
 v.push_back({{{-3,125,1.0f,2.5f,4.5f,0},{3,126,1.3f,1.7f,2.8f,.1f},{11,129,1.7f,1.35f,2.55f,-.2f},{18,130,2.1f,1.7f,3.1f,0},{23.5f,129,2.6f,2.2f,4,0}},.6f});   // the low way
 v.push_back({{{24.5f,128,2.6f,2,4.5f,0},{27,123,3.0f,1.35f,5.4f,.25f},{35,112,6.4f,1.25f,6.0f,-.2f},{44,99,11.0f,1.6f,5.0f,.1f},{48,95,12.3f,2.0f,4.2f,0}},.8f}); // a crack that climbs
 v.push_back({{{12,57,2.1f,4,7,0},{20,60,2.2f,3.8f,6.2f,.1f},{31,68,4.8f,2.6f,5.0f,-.2f},{42,81,9.0f,2.3f,4.6f,.2f},{48,95,12.4f,2.5f,4.4f,.1f},{60,101,14.4f,2.4f,3.9f,-.1f},{71,104,15.0f,2.3f,3.4f,.15f},{84,106,15.0f,2.6f,4.4f,0}},.7f}); // the high way out
 halls[0]={{2,58,1.9f,23,17,18.5f,.2f},{-10,125,.9f,18.5f,13,9.8f,-.25f},{24.5f,130,2.6f,7.4f,6.4f,5.9f,.4f}};
 shafts[0]={{-2,59,14.5f,44,7.4f,6.0f,.25f,.34f,-.66f}}; // leans to the noon sun
 pillars[0]={{9.6f,5.2f,1.25f,.10f},{14,69,1.9f,-.05f},{-19,53,1.6f,.08f}};
 pools[0]={{-10.5f,60,13.5f,14.5f,-3.9f},{-16,125,12,9.5f,-5.2f},{27,132.6f,2.7f,1.9f,1.95f}};
 river={{-9,58,-1.9f,3.4f,0,0},{-5,45,-1.8f,2.3f,0,0},{-4,28,-1.6f,1.9f,0,0},{-3,13,-1.7f,2.4f,0,0},{-4,2,-2.4f,3.2f,0,0},{-3,-7,-4.f,4,0,0}};
 // Raven Hollow. A rift barely wider than a pair of shoulders, two ways down,
 // one great dark nave, and beyond it a room where nothing is heard.
 auto& r=paths[1];
 r.push_back({{{0,-3,.2f,2.4f,13,.0f},{.5f,5,.0f,1.75f,14,.10f},{3.2f,14,-.9f,1.45f,12.5f,-.12f},{-1,23,-2.3f,1.6f,8.6f,.16f},{-2,33,-4.0f,2.6f,6.8f,0}},.7f});
 r.push_back({{{-3,34,-4.2f,2.0f,4.4f,.1f},{-14,40,-6.6f,1.25f,2.9f,.25f},{-22,50,-9.4f,1.3f,3.3f,-.25f},{-19,63,-12.3f,1.7f,5.4f,.2f},{-12,71,-13.6f,2.5f,6,0},{-5,76,-14.2f,3,7,0}},.8f}); // the squeeze
 r.push_back({{{0,34,-4.2f,2.0f,8.2f,-.1f},{9,42,-6.4f,1.5f,10.5f,.12f},{17,54,-9.6f,1.6f,11.5f,-.14f},{15,67,-12.4f,2.2f,10,.1f},{8,73,-13.6f,3.0f,8,0},{2,77,-14.3f,3,8,0}},.8f}); // the rift
 r.push_back({{{17,57,-10.2f,1.3f,3.0f,.1f},{27,70,-12.2f,1.25f,2.7f,-.2f},{28,88,-13.6f,1.4f,3.0f,.2f},{19,104,-14.8f,1.3f,2.7f,-.1f},{8,107,-15.2f,1.7f,3.4f,0},{5.5f,104,-15.1f,1.6f,3.4f,0}},.7f}); // the crawl round the side
 r.push_back({{{-1,85,-14.4f,3,6,0},{0,92,-14.4f,2.4f,5.2f,.1f},{5,103,-15.1f,1.5f,3.4f,-.15f},{9,113,-15.6f,1.6f,3.2f,.1f},{10.5f,119.5f,-16.1f,2.4f,4,0}},.7f});
 r.push_back({{{-8,80,-14.2f,3,6,0},{-15,83,-13.4f,2.6f,4.8f,0},{-25,88,-11.0f,2.0f,3.6f,.2f},{-34,96,-7.0f,1.9f,3.4f,-.2f},{-41,107,-2.6f,1.8f,3.3f,.1f},{-46,118,.6f,1.9f,3.6f,.15f},{-49,126,2,2.2f,5,0}},.7f}); // the way out
 halls[1]={{-2,79,-14.4f,18.5f,13.5f,17.5f,.15f},{11,122,-16.2f,9.6f,8.4f,5.4f,-.3f}};
 shafts[1]={{-3,84,-3.5f,24,9.f,2.1f,.30f,.45f,-.78f},{7,72,-2,24,.95f,3.4f,.9f,.2f,0}};
 pillars[1]={{10.5f,84,1.7f,.04f},{-8,88.5f,1.3f,-.06f}};
}
// ---- What the plan says about each column of ground ----------------------------
struct Plan{float low,top,line,floor,bank,cut,lane,land;};
static std::vector<Plan> plan[2];static int planU[2],planT[2];
static float smoothMax(float a,float b,float k){float h=clamp(.5f+.5f*(a-b)/k);return mix(b,a,h)+k*h*(1-h);}
static float smoothMin(float a,float b,float k){float h=clamp(.5f+.5f*(b-a)/k);return mix(b,a,h)-k*h*(1-h);}
// Outside shape of the hill. low: the ground in front of the cliff. top: the
// ground behind it. line: how far north the cliff stands.
static void hill(int i,float u,float t,float nat,float& low,float& top,float& line){
 float x=site[i].x+u,z=site[i].z-t,B=site[i].base;u*=mir[i];
 if(i==0){
  float side=mx(0,absf(u+2)-17);
  line=5+3.8f*n(x,40,19,701)+1.7f*n(x,9,7,702)+.0115f*sq(side)+4.6f*sm(14,6.5f,absf(u+1));
  line+=(9*sm(.02f,.55f,n(x,77,26,712))+4*sm(.1f,.6f,n(x,31,11,713)))*sm(13,27,absf(u-1));
  float rough=1.5f*n(x,z,44,703)+.8f*n(x,z,17,704)+.35f*n(x,z,7,705);
  top=B+24.4f+.036f*mx(t,0)+rough*sm(2,14,absf(u+1)+mx(0,t-20))-1.02f*mx(0,-u-35)*(1+.12f*n(x,z,13,706))-.46f*mx(0,u-43)*(1+.10f*n(x,z,21,707));
  top-=(10.5f+5*n(x,z,19,714))*sm(31,66,u)*sm(66,28,t)+(7+4*n(x,z,15,715))*sm(-17,-40,u)*sm(50,18,t);
  top=smoothMax(nat,mix(nat,top,sm(206,176,t)),3);
  // Dry banks beside the plunge pool, whatever the shore does here.
  float right=sm(4,11,u)*sm(100,72,u)*sm(-40,-21,t),left=sm(-9,-15,u)*sm(-44,-26,u)*sm(-15,-3,t);
  low=mix(nat,mx(nat,B+1.55f+.05f*mx(0,u-12)+.35f*n(x,z,9,708)+.16f*n(x,z,3.3f,709)),right);
  low=mix(low,B+1.4f+.6f*n(x,z,5,710),left);
  float d=len((u+2.5f)/11.5f,(t+6)/10.f)+.13f*n(x,z,6,711);
  low=mix(low,B-4.6f,sm(1.12f,.45f,d));
  low=mix(low,mn(low,B-3.6f),sm(8,-1,u+.2f*(t+30))*sm(-13,-24,t));
 }else{
  line=6+2.6f*n(x,40,13,721)+1.3f*n(x,9,5,722)+.010f*sq(mx(0,absf(u)-13));
  float ridge=sm(-46,-17,u)*sm(48,20,u)*sm(136,92,t),rough=2.1f*n(x,z,23,723)+1.f*n(x,z,9,724)+.4f*n(x,z,4,725);
  top=mix(nat,mx(nat,B-.5f)+11.6f+rough,ridge);
  // On an island with its own map the hill may stand higher here. The way out at
  // the back still has to come out: a shallow dell leads from it to the open.
  if(shape.wild){float e=sm(46,15,len(u+53,(t-142)*.8f));top=mix(top,mn(top,B+1.7f+.045f*mx(0,t-128)+.25f*rough),e);}
  float door=sm(17,6,absf(u))*sm(-22,-8,t);
  low=mix(nat,B+.18f*n(x,z,5,726),door);
 }
}
inline float natural(int i,float x,float z);
static float pathSide(const std::vector<Node>& n,float u,float t,Node& at){ // distance to the centre line
 float best=1e9f;
 for(size_t k=0;k+1<n.size();k++){
  auto&a=n[k];auto&b=n[k+1];float du=b.u-a.u,dt=b.t-a.t,s=clamp(((u-a.u)*du+(t-a.t)*dt)/(du*du+dt*dt)),d=len(u-a.u-s*du,t-a.t-s*dt);
  if(d<best){best=d;at={0,0,mix(a.y,b.y,s),mix(a.w,b.w,s),mix(a.h,b.h,s),0};}
 }
 return best;
}
static float creekSide(int c,float u,float t,Creek& at){
 float best=1e9f;auto&n=creek[c];
 for(size_t k=0;k+1<n.size();k++){
  auto&a=n[k];auto&b=n[k+1];float du=b.u-a.u,dt=b.t-a.t,l=du*du+dt*dt,s=clamp(((u-a.u)*du+(t-a.t)*dt)/mx(l,1e-6f)),d=len(u-a.u-s*du,t-a.t-s*dt);
  if(d<best){best=d;at={0,0,mix(a.w,b.w,s),mix(a.y,b.y,s)};}
 }
 return best;
}
static Plan planAt(int i,float u,float t){
 u=clamp((u-extent[i].u0)/coarse,0,planU[i]-1.01f);t=clamp((t-extent[i].t0)/coarse,0,planT[i]-1.01f);
 int a=int(u),b=int(t);u-=a;t-=b;const Plan* p=plan[i].data()+a+b*planU[i];const Plan* q=p+planU[i];Plan r;
 const float*x=&p->low,*y=&q->low;float*o=&r.low;for(int k=0;k<8;k++)o[k]=mix(mix(x[k],x[k+8],u),mix(y[k],y[k+8],u),t);
 return r;
}
// ---- Passages as distances -------------------------------------------------------
struct Prim{int kind;float a[6],b[6],du,dt,inv,nu,nt,box;};
static std::vector<Prim> prims[2];
static void listPrims(int i){
 prims[i].clear();
 for(auto&p:paths[i])for(size_t k=0;k+1<p.n.size();k++){
  Prim q;q.kind=0;memcpy(q.a,&p.n[k],24);memcpy(q.b,&p.n[k+1],24);q.du=q.b[0]-q.a[0];q.dt=q.b[1]-q.a[1];
  float l=len(q.du,q.dt);q.inv=1/(l*l);q.nu=q.dt/l;q.nt=-q.du/l;q.box=p.box;prims[i].push_back(q);
 }
 for(auto&h:halls[i]){Prim q{};q.kind=1;memcpy(q.a,&h,24);q.nu=cos(h.turn);q.nt=sin(h.turn);prims[i].push_back(q);}
 for(auto&h:shafts[i]){Prim q{};q.kind=2;memcpy(q.a,&h,24);q.nu=cos(h.turn);q.nt=sin(h.turn);q.b[0]=h.flare;q.b[1]=h.lean;prims[i].push_back(q);}
}
// Below zero inside the passage. y is relative to the site.
static float prim(const Prim& q,float u,float t,float y){
 float U=u-q.a[0],T=t-q.a[1];
 if(q.kind==0){
  float s=clamp((U*q.du+T*q.dt)*q.inv);U-=s*q.du;T-=s*q.dt;
  float yf=mix(q.a[2],q.b[2],s),w=mix(q.a[3],q.b[3],s),h=mix(q.a[4],q.b[4],s),l=mix(q.a[5],q.b[5],s)*(y-yf-.4f*h);
  U-=l*q.nu;T-=l*q.nt;
  float v=(y-yf-.38f*h)/(.62f*h);if(v<0)v*=.62f;
  float r=len(U,T)/(w*(1-.16f*mx(0,v)));
  float a=r*r,b=v*v,round=__builtin_sqrtf(a+b),square=__builtin_sqrtf(__builtin_sqrtf(a*a+b*b));
  return (mix(round,square,q.box)-1)*mn(w,.6f*h);
 }
 if(q.kind==2)T-=q.b[1]*(y-q.a[2]);
 float X=q.nu*U+q.nt*T,Z=q.nu*T-q.nt*U;
 if(q.kind==1){
  float v=(y-q.a[2]-.18f*q.a[5])/(.82f*q.a[5]);if(v<0)v*=.5f;
  float r=__builtin_sqrtf(sq(X/q.a[3])+sq(Z/q.a[4])+v*v);return (r-1)*mn(mn(q.a[3],q.a[4]),q.a[5])*.85f;
 }
 float g=1+q.b[0]*sm(q.a[2]+5,q.a[3]-12,y)*sm(0,1,1.f);float ru=q.a[4]*g,rt=q.a[5]*g;
 // Narrow slots stay a true distance across their short side.
 float r=(__builtin_sqrtf(sq(X/ru)+sq(Z/rt))-1)*mn(ru,rt);
 return mx(r,(q.a[2]-y)*.8f);
}
static float cavity(int i,float u,float t,float y,const int* ids,int n){
 float d=1e3f;for(int k=0;k<n;k++){float e=prim(prims[i][ids?ids[k]:k],u,t,y);d=e<d+1.6f?smoothMin(d,e,1.5f):d;}
 return d;
}
static float floorPlan(int i,float u,float t){
 float s=0,w=0,x=site[i].x+u,z=site[i].z-t;
 for(auto&q:prims[i])if(q.kind<2){
  float d,y,U=u-q.a[0],T=t-q.a[1];
  if(q.kind==0){float k=clamp((U*q.du+T*q.dt)*q.inv);d=len(U-k*q.du,T-k*q.dt)-mix(q.a[3],q.b[3],k);y=mix(q.a[2],q.b[2],k);if(q.a[2]>7&&q.a[1]<20&&i==0)continue;}
  else{float X=q.nu*U+q.nt*T,Z=q.nu*T-q.nt*U;d=(len(X/q.a[3],Z/q.a[4])-1)*mn(q.a[3],q.a[4]);y=q.a[2];}
  float e=float(exp(-.95f*clamp(d,-9,40)));s+=e*y;w+=e;
 }
 float y=w>1e-9f?s/w:0;
 y+=.24f*n(x,z,5.3f,741)+.13f*n(x,z,2.1f,742)+.05f*n(x,z,.9f,743);
 if(i==0){
  // Breakdown under the skylight: a cone of what used to be the roof.
  y=mx(y,2.0f+4.3f*sm(11.5f,1.5f,len(u-cone[0].u,(t-cone[0].t)*1.15f)+1.6f*n(x,z,5,744)));
  Node at;float d=pathSide(river,u,t,at)+.8f*n(x,z,6,745);y=mix(y,at.y,sm(at.w+1.5f,at.w-.7f,d));
 }else y+=1.9f*sm(8,1.5f,len(u-cone[1].u,t-cone[1].t)+n(x,z,4,744)); // collapse at the foot of the way out
 for(auto&p:pools[i]){float d=len((u-p.u)/p.ru,(t-p.t)/p.rt)+.10f*n(x,z,5,746);y=mix(y,mn(y,p.bed),sm(1.06f,.66f,d));}
 return y;
}
// ---- Fracture ----------------------------------------------------------------------
// The block of rock a point belongs to. Everything in one block moves
// together: the plan is asked about the block's centre, not about the point.
struct Bit{float u,t,y,off,id;};
struct Bed{float lo,hi,c,s,sx,sz,ox,oz,hard,skew;};
struct Set{float T,sx,sx2,sz,sz2,dip,dipT,turn;};
// 0: massive beds, metres thick. 1: the smaller blocks they shed.
static const Set sets[2]={{3.3f,4.6f,5.2f,3.8f,4.4f,.10f,-.16f,.57f},{1.05f,1.5f,2.0f,1.2f,1.5f,.10f,-.16f,.57f}};
static Bed beds[2][160];
static void layBeds(){
 for(int set=0;set<2;set++){
  auto edge=[&](int k){return (k-60+.80f*(rnd3(k,set,1,seed)-.5f))*sets[set].T;};
  for(int k=0;k<160;k++){auto&b=beds[set][k];b.lo=edge(k);b.hi=edge(k+1);
   float a=sets[set].turn+.80f*(rnd3(k,set,2,seed)-.5f);b.c=cos(a);b.s=sin(a);
   b.sx=sets[set].sx+sets[set].sx2*rnd3(k,set,3,seed);b.sz=sets[set].sz+sets[set].sz2*rnd3(k,set,4,seed);
   b.ox=20*rnd3(k,set,5,seed);b.oz=20*rnd3(k,set,6,seed);b.hard=rnd3(k,set,8,seed)-.5f;b.skew=.95f*(rnd3(k,set,9,seed)-.5f);}
 }
}
static void between(float q,int a,int c,U key,int& i,float& lo,float& hi){
 i=fl(q);auto e=[&](int j){return j+.66f*(rnd3(j,a,c,key)-.5f);};lo=e(i);hi=e(i+1);if(q<lo){i--;hi=lo;lo=e(i);}else if(q>=hi){i++;lo=hi;hi=e(i+1);}
}
static Bit layered(int set,float u,float t,float y){
 // Cracks wander as they cross the rock. None of them is a ruled line.
 {float k=set?.55f:1,a=vn(u/2.9f,y/2.3f,t/2.9f,81+set),b=vn(u/2.9f+7,y/2.3f,t/2.9f,83+set);u+=k*(.62f*a+.20f*vn(u/.95f,y/.8f,t/.95f,85));t+=k*(.62f*b+.20f*vn(u/.95f,y/.8f,t/.95f+5,86));y+=k*.50f*vn(u/3.4f,y/2.f,t/3.4f+9,87+set);}
 const Set& S=sets[set];float yb=y+S.dip*u+S.dipT*t+.5f*vn(u/19,0,t/19,71+set);
 int k=fl(yb/S.T)+60;k=k<1?1:k>158?158:k;if(yb<beds[set][k].lo)k--;else if(yb>=beds[set][k].hi)k++;
 const Bed& b=beds[set][k];float X=b.c*u+b.s*t,Z=b.c*t-b.s*u,l,h;int zi,xi;X+=b.skew*Z;
 between(Z/b.sz+b.oz,k,7,seed+set,zi,l,h);float zc=(.5f*(l+h)-b.oz)*b.sz,ez=mn(Z/b.sz+b.oz-l,h-Z/b.sz-b.oz)*b.sz;
 between(X/b.sx+b.ox+.5f*(zi&1),k,zi*31+11,seed+set,xi,l,h);float xq=X/b.sx+b.ox+.5f*(zi&1),ex=mn(xq-l,h-xq)*b.sx;float xc=(.5f*(l+h)-b.ox-.5f*(zi&1))*b.sx;
 float id=rnd3(xi,zi,k,seed+17+set),a=fract(id*57.31f)-.5f,c=fract(id*133.7f)-.5f,d=fract(id*311.9f)-.5f;
 float dy=yb-.5f*(b.lo+b.hi);Bit o;{float X0=xc-b.skew*zc;o.u=b.c*X0-b.s*zc;o.t=b.c*zc+b.s*X0;}o.y=y-dy;o.id=id;
 // A face is a plane of its own, never quite in line with the next one.
 o.off=(set?.8f:1.05f)*(id-.5f)+(set?.45f:.8f)*b.hard+(set?.34f:.20f)*(a*(X-xc)+c*(Z-zc)+d*dy);
 // Weather takes the edges first and the corners most of all.
 {float r=set?.34f:.85f,A=set?.30f:.62f,ey=mn(yb-b.lo,b.hi-yb);auto w=[&](float e){return sq(mx(0,1-e/r));};o.off-=A*(w(ex)+w(ez)+.8f*w(ey));}
 return o;
}
// Basalt that cooled slowly stands in long columns, five and six sided. Above
// them the flow chilled fast, and the columns lean and fan.
static Bit columns(float u,float t,float y,float fan){
 {float a=.20f*vn(u/2.3f,y/3.1f,t/2.3f,88),b=.20f*vn(u/2.3f+4,y/3.1f,t/2.3f,89);u+=a;t+=b;}
 const float S=1.12f;float lu=.05f*y+fan*(y+6)*.62f*vn(u/13,y/21,t/13,72),lt=-.03f*y+fan*(y+6)*.62f*vn(u/13,y/21,t/13,73);
 float X=(u+lu)/S,Z=(t+lt)/S/.866f;int j=fl(Z);float best=9,bu=0,bt=0;U id=0;
 for(int b=j-1;b<=j+2;b++){float sh=.5f*(b&1);int i=fl(X-sh);
  for(int a=i-1;a<=i+2;a++){U h=hash1(U(a)*73856093u^U(b)*19349663u^seed*31u);
   float cx=a+sh+.40f*((h&1023)/1023.f-.5f),cz=b+.40f*(((h>>10)&1023)/1023.f-.5f),d=sq(X-cx)+sq((Z-cz)*.866f);if(d<best){best=d;bu=cx;bt=cz;id=h;}}}
 float nd=9;for(int b=j-1;b<=j+2;b++){float sh=.5f*(b&1);int i=fl(X-sh);for(int a=i-1;a<=i+2;a++){U h=hash1(U(a)*73856093u^U(b)*19349663u^seed*31u);float cx=a+sh+.40f*((h&1023)/1023.f-.5f),cz=b+.40f*(((h>>10)&1023)/1023.f-.5f);if(cx==bu&&cz==bt)continue;nd=mn(nd,sq(X-cx)+sq((Z-cz)*.866f));}}
 float arris=mx(0,1-(__builtin_sqrtf(nd)-__builtin_sqrtf(best))*S/.34f);
 float r=(id>>20)/4096.f,r2=fract(r*37.7f),T0=1.4f+1.8f*r2,q=y/T0+7*r;int k=fl(q);float mid=(k+.5f-7*r)*T0;
 Bit o;o.u=bu*S-lu;o.t=bt*S*.866f-lt;o.y=mid;o.id=fract(r*13.1f+k*.37f);
 o.off=(r-.5f)*.34f+(o.id-.5f)*.16f-(r2>.93f?.7f:0)-.24f*sq(arris);
 return o;
}
static float worn(int i,float y){return i?0:sm(3.4f,.9f,y);} // water has rounded the lowest beds
// Where the point stands for the rock round it. Whole faces belong to a
// massive block; in broken zones the small blocks take over.
static Bit block(int i,float u,float t,float y){
 Bit o{u,t,y,0,.5f};
 if(i){
  float flow=1.2f+2.6f*n(site[1].x+u,site[1].z-t,17,751),fan=sm(5,12,y+flow*.5f);Bit b=columns(u,t,y,fan);
  o.u=mix(b.u,u,.30f);o.t=mix(b.t,t,.30f);o.y=mix(b.y,y,.30f);o.id=b.id;o.off=b.off+.55f*vn(u/5.5f,y/8,t/5.5f,74)+.10f*vn(u*1.3f,y*.9f,t*1.3f,75);
  return o;
 }
 Bit M=layered(0,u,t,y),m=layered(1,u,t,y);float broken=sm(-.10f,.42f,vn(u/8.5f,y/5.5f,t/8.5f,76)),w=1-worn(0,y);
 float a=.27f*w,b=.36f*broken*w;
 o.u=u+a*(M.u-u);o.t=t+a*(M.t-t);o.y=y+a*(M.y-y);o.u+=b*(m.u-u);o.t+=b*(m.t-t);o.y+=b*(m.y-y);
 o.id=m.id;o.off=w*(.62f*M.off+(.10f+.62f*broken)*m.off)+.55f*vn(u/3.7f,y/2.6f,t/3.7f,79)+.24f*vn(u/1.3f,y/1.0f,t/1.3f,77)+.09f*vn(u/.55f,y/.5f,t/.55f,78);
 return o;
}
// ---- Rock or air --------------------------------------------------------------------
struct Pick{int p[64],np,b[64],nb;};
static float boulder(const Boulder& k,float u,float t,float y){
 u-=k.u;t-=k.t;y-=k.y;const float*m=k.m;
 float X=(m[0]*u+m[1]*y+m[2]*t)/k.a,Y=(m[3]*u+m[4]*y+m[5]*t)/k.b,Z=(m[6]*u+m[7]*y+m[8]*t)/k.c;
 // A joint block with its corners knocked off, each by a break of its own.
 float d=mx(mx(absf(X),absf(Y)),absf(Z));for(auto&c:k.cut)d=mx(d,c[0]*X+c[1]*Y+c[2]*Z+c[3]);
 return (d-1)*mn(mn(k.a,k.b),k.c);
}
// Above zero in rock, below zero in air. y is relative to the site.
static float rockAt(int i,float u,float t,float y,const Pick& k){
 Bit b=block(i,u,t,y);Plan P=planAt(i,u,t),Q=planAt(i,b.u,b.t);
 // Beds near the foot of the cliff are cut back; the hard cap overhangs.
 float prof=i?-.7f*sm(4,.5f,b.y)+.4f*sm(6,10,b.y):-2.1f*sm(6.2f,1.4f,b.y)+1.3f*sm(15,21,b.y);
 float ext=mx(P.low-y,mn(P.top+.20f*b.off-y,Q.line+prof+.95f*b.off));
 float c=1e3f;
 if(k.np)c=cavity(i,b.u,b.t,b.y,k.p,k.np)+.95f*vn(b.u/7.5f,b.y/6.f,b.t/7.5f,61)+b.off+(i?0:.35f*worn(i,y)*vn(u/2.3f,y/1.1f,t/2.3f,62));
 float slab=(b.id-.5f)*(i?.20f:.16f);
 c=mx(c,mix(Q.floor,P.floor,i?.45f:.7f)+slab-y);
 float g=mn(ext,c);
 // Turf that has not been cut away always has a roof of rock beneath it.
 if(P.cut>.1f&&y>P.land-3)g=mx(g,mn(mn(y-P.land+2.1f,P.land-.3f-y),(P.cut-.1f)*1.5f));
 if(y<14)for(auto&q:pillars[i]){float d=len(b.u-q.u-q.lean*y,b.t-q.t);if(d<q.r*2.2f)g=mx(g,q.r*(1+.05f*sq((y-4)*.45f))-d+.4f*b.off);}
 for(int j=0;j<k.nb;j++){float d=boulder(boulders[i][k.b[j]],u,t,y);if(d<.4f)g=mx(g,-d-.05f+.09f*vn(u*1.3f,y*1.5f,t*1.3f,63));}
 // Whatever else falls, the way through stays wide enough to walk. A little
 // rock worn back along the line that water and feet have always taken.
 if(P.lane<3)g=mn(g,mx(mx(P.lane-1.02f+.14f*vn(u*.9f,y*.7f,t*.9f,64),y-P.floor-2.5f+.2f*vn(u*.7f,0,t*.7f,65)),mix(Q.floor,P.floor,.8f)+.6f*slab-y));
 return g;
}
static Pick pickAll(int i){Pick k;k.np=(int)mn(64,prims[i].size());k.nb=0;for(int j=0;j<k.np;j++)k.p[j]=j;return k;}
// ---- Streams, boulders and the plan grid ----------------------------------------------
static void flow(int i,int c,std::vector<Creek> route,float from){
 for(auto&q:route)bend(i,q.u,q.t);
 auto& out=creek[c];out.clear();int m=(int)route.size();
 for(int k=0;k+1<m;k++){
  auto&a=route[k?k-1:0];auto&b=route[k];auto&d=route[k+1];auto&e=route[k+2<m?k+2:m-1];float l=len(d.u-b.u,d.t-b.t);int steps=int(l/.8f)+1;
  for(int j=0;j<steps;j++){float s=j/float(steps),s2=s*s,s3=s2*s;
   auto cr=[&](float A,float B,float C,float D_){return .5f*(2*B+(C-A)*s+(2*A-5*B+4*C-D_)*s2+(3*B-A-3*C+D_)*s3);};
   Creek q{cr(a.u,b.u,d.u,e.u),cr(a.t,b.t,d.t,e.t),mix(b.w,d.w,s),0};float bend=.6f*sm(0,8,len(q.u-route[0].u,q.t-route[0].t))*sm(0,7,len(q.u-route[m-1].u,q.t-route[m-1].t));
   q.u+=bend*n(q.t+site[i].z,q.u,5.1f,761);q.w*=1+.22f*n(q.t,q.u,4.3f,762);out.push_back(q);}
 }
 out.push_back(route[m-1]);float w=from;
 for(auto&q:out){float a,b,c2;hill(i,q.u,q.t,relief(site[i].x+q.u,site[i].z-q.t),a,b,c2);float x=q.t>c2+1?b-site[i].base-.85f:w;w=mn(w,x);q.y=w;}
 // Even it out from the bottom up, then let it fall in short steps where a
 // bed of harder rock crosses, with slack water between.
 for(int k=(int)out.size()-2;k>=0;k--)out[k].y=mn(out[k].y,out[k+1].y+.16f*len(out[k].u-out[k+1].u,out[k].t-out[k+1].t)+.02f);
 for(auto&q:out){float wob=.33f*n(q.u*3,q.t,11,763),s=q.y/.55f+wob,f=s-fl(s);q.y=mn(q.y+.3f,.55f*(fl(s)+sm(0,.42f,f)-wob));}
}
static void drop(int i,float u,float t,float lift,float a,float b,float c,float yaw,float tilt,float roll){
 Boulder k{u,t,floorPlan(i,u,t)+lift,a,b,c};float cy=cos(yaw),sy=sin(yaw),cp=cos(tilt),sp=sin(tilt),cr=cos(roll),sr=sin(roll);
 float m[9]={cy*cr+sy*sp*sr,cp*sr,-sy*cr+cy*sp*sr, -cy*sr+sy*sp*cr,cp*cr,sy*sr+cy*sp*cr, sy*cp,-sp,cy*cp};memcpy(k.m,m,sizeof m);
 k.far=__builtin_sqrtf(a*a+b*b+c*c);
 RNG r{hash1(U(int(u*97+3e4f))*31u^U(int(t*89+3e4f))*17u^seed)};r.next();
 for(int j=0;j<7;j++){float q=1.8f*(j+r.next())/7-.9f,p=r.next()*TAU,s=__builtin_sqrtf(1-q*q);float x[3]={s*cos(p),q,s*sin(p)};for(int e=0;e<3;e++)k.cut[j][e]=x[e];k.cut[j][3]=1-(.68f+.42f*r.next());}
 boulders[i].push_back(k);
}
static void litter(int i){
 RNG r{hash1(seed*17u+i*991u)};r.next();
 auto any=[&](float u,float t,float s,float sink){{float d=1e9f;Node q;for(auto&p:paths[i])if(p.walk)d=mn(d,pathSide(p.n,u,t,q));if(d<s*1.05f+.95f)return;}float a=s*(.75f+.7f*r.next()),b=s*(.45f+.45f*r.next()),c=s*(.7f+.6f*r.next());drop(i,u,t,b*(1-sink),a,b,c,r.next()*TAU,.7f*(r.next()-.5f),.6f*(r.next()-.5f));};
 // Fallen blocks lean along the walls and leave the middle of the way clear.
 for(auto&p:paths[i])for(size_t k=0;k+1<p.n.size();k++){
  auto&a=p.n[k];auto&b=p.n[k+1];if(!p.walk)continue;float l=len(b.u-a.u,b.t-a.t);int m=int(l*.55f);
  for(int j=0;j<m;j++){float s=r.next(),w=mix(a.w,b.w,s),side=r.next()<.5f?-1.f:1.f,big=mn(.52f*w-.42f,.18f+.75f*sq(r.next()));if(w<1.5f||big<.15f)continue;
   float o=side*(w-big*.35f);size_t had=boulders[i].size();any(mix(a.u,b.u,s)+(b.t-a.t)/l*o,mix(a.t,b.t,s)-(b.u-a.u)/l*o,big,.35f);
   // Out of doors the way is a bank that falls off on both sides. A stone on
   // its edge lies as low as the ground there, or it would hang in the air.
   if(boulders[i].size()>had){Boulder&k=boulders[i].back();float lo,hi,li;hill(i,k.u,k.t,natural(i,site[i].x+k.u,site[i].z-k.t),lo,hi,li);
    if(k.t<li+2){float bank=floorPlan(i,k.u,k.t)-1.5f*mx(0,absf(o)-mx(1.3f,w*.55f)),y0=mx(lo-site[i].base,bank);k.y=mn(k.y,y0+k.b*.35f);}}}
 }
 // Placed by hand, in the terms of the plan as it was first drawn.
 auto put=[&](int c,float u,float t,float lift,float a,float b,float d,float yaw,float tilt,float roll){bend(c,u,t);drop(c,u,t,lift,a,b,d,yaw*mir[c],tilt,roll*mir[c]);};
 auto some=[&](float u,float t,float s,float sink){bend(i,u,t);any(u,t,s,sink);};
 if(i==0){
  // The mouth is half hidden by what came off the cliff above it.
  put(0,17.2f,.6f,1.5f,3.5f,2.1f,2.5f,.5f,.16f,-.22f);put(0,20.8f,-7.4f,.9f,2.4f,1.6f,1.9f,1.3f,-.2f,.12f);
  put(0,11.2f,-9.9f,.35f,1.3f,.9f,1.05f,2.1f,.1f,.3f);put(0,14.4f,4.2f,2.9f,2.1f,1.3f,1.7f,.2f,-.35f,.3f);
  put(0,-14.5f,-1.5f,.7f,3.1f,2.0f,2.4f,.8f,.2f,.15f);put(0,-20.5f,-5.5f,-.2f,2.3f,1.7f,1.9f,2.2f,-.15f,.2f);put(0,-11.4f,-6.6f,-.9f,1.6f,1.1f,1.3f,1.1f,.2f,-.2f);
  put(0,8.1f,-7.4f,-.1f,.85f,.6f,.7f,.3f,.1f,.1f);
  {float a,b,l;hill(0,-3.4f*mir[0],0,natural(0,site[0].x-3.4f*mir[0],site[0].z),a,b,l);put(0,-3.7f,l-1.5f,0,2.3f,1.0f,2.9f,.25f,.18f,-.10f);boulders[0].back().y=11.6f;put(0,1.9f,l-1.f,0,1.6f,.8f,2.2f,-.4f,.25f,.12f);boulders[0].back().y=6.2f;}put(0,-6.2f,-3.0f,-1.7f,1.7f,1.5f,1.4f,.9f,.3f,.1f); // struck by the water
  for(int k=0;k<34;k++){float a=r.next()*TAU,d=10.5f*__builtin_sqrtf(r.next()),s=.32f+1.55f*r.next()*r.next();some(4.6f+d*cos(a),59+d*.85f*sin(a),s,.45f);}
  for(int k=0;k<9;k++)some(14+9*r.next(),-14+12*r.next(),.25f+.5f*r.next(),.4f);
 }else{
  put(1,1.4f,7.5f,8.6f,1.9f,1.1f,1.5f,.4f,.3f,.25f);put(1,2.7f,11.6f,6.7f,1.7f,.9f,1.2f,1.4f,-.25f,-.2f); // wedged between the walls
  put(1,4.6f,-3.4f,.5f,1.5f,1.0f,1.2f,.8f,.1f,.2f);put(1,-4.2f,-4.6f,.3f,1.1f,.7f,.9f,2.0f,-.2f,.1f);put(1,6.4f,1.5f,1.2f,1.8f,1.3f,1.4f,2.4f,.3f,.2f);
  for(int k=0;k<20;k++){float a=r.next()*TAU,d=7*__builtin_sqrtf(r.next());some(-18+d*cos(a),87+d*.8f*sin(a),.3f+1.1f*r.next()*r.next(),.4f);}
  for(int k=0;k<14;k++){float a=r.next()*TAU;some(-2+14.5f*cos(a),79+10*sin(a),.3f+1.0f*r.next()*r.next(),.4f);}
 }
}
static void makePlan(int i){
 const Box& e=extent[i];planU[i]=int((e.u1-e.u0)/coarse)+2;planT[i]=int((e.t1-e.t0)/coarse)+2;plan[i].assign(size_t(planU[i])*planT[i],Plan());
 float B=site[i].base;
 geology::rows(0,planT[i],[&](int j){for(int a=0;a<planU[i];a++){
  float u=e.u0+a*coarse,t=e.t0+j*coarse,x=site[i].x+u,z=site[i].z-t,land=relief(x,z);Plan& p=plan[i][a+j*planU[i]];
  float low,top,line,l2,x1,x2;hill(i,u,t,natural(i,x,z),low,top,line);p.lane=9;p.land=land-B;{Node w0;for(auto&q:paths[i])if(q.walk)p.lane=mn(p.lane,pathSide(q.n,u,t,w0));}hill(i,u+.5f,t,natural(i,x,z),x1,x2,l2);
  p.line=(t-line)/__builtin_sqrtf(1+sq((l2-line)*2));float tall=top-low;
  p.floor=floorPlan(i,u,t);float hole=cavity(i,u,t,land-B,nullptr,(int)prims[i].size());
  float wob=2.3f*n(x,z,9,771)+1.2f*n(x,z,3.4f,772),bare=.5f+.42f*n(x,z,4.7f,773)+.18f*n(x,z,1.7f,774);
  // Bare rock along the edge of the cliff, round every opening and beside
  // the stream. Elsewhere the rock stays under the turf.
  float away=mn(mx(0,p.line)+30*(1-sm(1.5f,5,tall)),hole);
  p.bank=1e3f;float turfless=9;
  if(i==0)for(int c=0;c<2;c++){Creek q;float d=creekSide(c,u,t,q)+.35f*n(x,z,2.3f,775);if(q.y>8){away=mn(away,d-q.w-.6f);turfless=mn(turfless,.5f*(d-q.w-2.4f));
   float bed=q.y-.42f-.25f*n(x,z,3.1f,776);p.bank=mn(p.bank,bed+1.05f*mx(0,d-.86f*q.w)-.16f*sm(q.w,0,d));}}
  float top2=top-B+mix(bare,-1.15f,sm(4.6f,9.4f,away+wob*sm(0,3,away)));
  p.top=mn(top2,p.bank);Node way;
  p.low=low-B+mix(-.10f+.6f*bare,-1.2f,sm(.5f,4.f,-p.line+wob*.6f+20*(1-sm(1.5f,4,tall))));
  // The ledge behind the water is bedrock, whatever the shore does.
  if(i==0&&t<24)for(int q=0;q<2;q++){float d=pathSide(paths[0][q].n,u,t,way);p.low=mx(p.low,p.floor-1.5f*mx(0,d-mx(1.3f,way.w*.55f)));}
  if(i==0&&pathSide(paths[0][0].n,u,t,way)>way.w*.6f+1.2f)p.low=mix(p.low,low-B-1.2f,sm(1.25f,.95f,len((u*mir[0]+2.5f)/11.5f,(t+6)/10.f))*sm(3,1,p.line));
  if(i==1)p.low=mix(low-B-.9f,p.low,sm(2.6f,6.5f,p.lane+.8f*n(x,z,3.1f,777)));
  p.cut=mn(mn(hole-.15f,turfless),p.bank+B-land+.12f);
  if(p.line<.6f&&land>low+1.1f&&tall>1.5f)p.cut=mn(p.cut,-1.f);
  // On the doorstep of the second cave the turf itself is the floor.
  if(i==1&&p.line<0&&land<low+1.1f)p.cut=mx(p.cut,mn(2,-2*p.line));
  // Wherever turf ends, rock comes up to meet its edge, so nothing shows between.
  if(p.cut>-.9f&&p.cut<1.3f&&p.bank>land-B)p.top=mx(p.top,mn(land-B+.10f+.12f*n(x,z,1.7f,778),p.line>-.5f?1e3f:p.top));
 }});
}
static float* natural_[2];static int nat0[2][2];constexpr int natN=72;
inline float natural(int i,float x,float z){ // the ground before anyone dug
 float u=clamp((x+L)*.25f-nat0[i][0],0,natN-1.01f),v=clamp((z+L)*.25f-nat0[i][1],0,natN-1.01f);int a=int(u),b=int(v);auto p=natural_[i]+a+b*natN;
 return mix(mix(p[0],p[1],u-a),mix(p[natN],p[natN+1],u-a),v-b);
}
// A place for Raven Hollow: a level doorstep, a rise to cut it into, and open
// ground behind where the far way comes out. Anywhere on the island will do.
static void settle(){
 site[0].x=-1480+heart.x;site[0].z=fallsZ();site[1].x=-260;site[1].z=64;found=true;if(!heart.own)return;
 RNG r{hash1(seed*23+909)};r.next();float best=1e9f;found=false;
 for(int side=0;side<2;side++)for(float z=-2720;z<=2720;z+=56)for(float x=-2720;x<=2720;x+=56){
  float dice=r.next(),X=4*fl(x/4),Z=4*fl(z/4),B=relief(X,Z);if(B<30||B>165||basin(X,Z)<2.2f||basin(X,Z-140)<1.7f||len(X-site[0].x,Z-site[0].z)<520)continue;
  float m=side?-1:1,v=9*dice;
  for(float t:{-4.f,-14.f,-26.f})for(float u:{-14.f,0.f,14.f})v+=.55f*absf(relief(X+u,Z-t)-B);
  for(float t:{30.f,60.f,95.f})for(float u:{-34.f,0.f,34.f}){float h=relief(X+u*m,Z-t)-B;v+=.35f*mx(0,h-7)+.5f*mx(0,-5-h);}
  for(float t:{128.f,146.f,170.f})for(float u:{-66.f,-50.f,-34.f}){float h=relief(X+u*m,Z-t)-B;v+=.8f*mx(0,h-2.5f)+.5f*mx(0,-3-h);}
  if(v>=best)continue;bool dry=true;for(int k=0;k<10&&dry;k++)dry=relief(X+190*(float)cos(k*PI/5),Z-60+190*(float)sin(k*PI/5))>9&&geology::path[int((X+L)/4)+int((Z+L)/4)*N]>30;
  if(dry){best=v;site[1].x=X;site[1].z=Z;mir[1]=m;found=v<34;}}
}
inline void carve(){
 settle();site[1].base=mx(26,relief(site[1].x,site[1].z));lay();layBeds();
 for(int i=0;i<2;i++){
  auto a=site[i];if(!natural_[i])natural_[i]=(float*)malloc(sizeof(float)*natN*natN);
  nat0[i][0]=int((a.x+L)/4)-natN/2;nat0[i][1]=int((a.z+L)/4)-natN+18;
  for(int j=0;j<natN;j++)for(int k=0;k<natN;k++)natural_[i][k+j*natN]=H[k+nat0[i][0]+(j+nat0[i][1])*N];
  for(int j=2;j<natN-2;j++)for(int k=2;k<natN-2;k++){
   int q=k+nat0[i][0]+(j+nat0[i][1])*N;float u=(k+nat0[i][0])*4-L-a.x,t=a.z-((j+nat0[i][1])*4-L),low,top,line,x1,x2,l2;
   hill(i,u,t,H[q],low,top,line);hill(i,u+.5f,t,H[q],x1,x2,l2);
   // Hold the step back so the coarse grid never shows in front of the rock.
   float back=(t-line)/__builtin_sqrtf(1+sq((l2-line)*2)),tall=top-low;float h=back>5.4f*sm(1,4,tall)?top:low;
   float edge=sm(2,9,j)*sm(natN-3,natN-10,j)*sm(2,9,k)*sm(natN-3,natN-10,k),near_=edge*sm(28,12,absf(back))*sm(1,5,tall);
   float was=H[q];H[q]=mix(H[q],h,edge);auto g=geology::geo+4*q;
   float changed=sm(.5f,3,absf(H[q]-was));
   g[0]=(unsigned char)mix(g[0],mn(g[0],96.f),mx(near_,changed));if(near_>.05f)g[0]=(unsigned char)(g[0]*(1-near_));g[1]=(unsigned char)(g[1]*(1-.6f*changed));
  }
  listPrims(i);
 }
 // Streams start where the hill meets the mountain.
 flow(0,0,{{-10,174,.8f},{-14,158,1.2f},{-5,138,1.5f},{9,118,1.4f},{6,99,1.8f},{-1,84,2.3f},{9.5f,72,1.6f},{14.5f,58,1.5f},{9,42,1.8f},{0,28,2.1f},{-2.5f,15,3.1f},{-1,8,4.3f},{-1,1,4.7f}},1e3f);
 {Creek q;float u=-1,t=84;bend(0,u,t);creekSide(0,u,t,q);flow(0,1,{{-1,84,1.6f},{-9,78,1.4f},{-15.5f,68,1.4f},{-15.f,57.5f,1.5f},{-10.5f,52.5f,1.8f},{-5.f,50.f,1.9f}},q.y);}
 for(int f=0;f<2;f++){auto&a=creek[f].back();auto&b=creek[f][creek[f].size()-20];float l=len(a.u-b.u,a.t-b.t);landing[f]={site[0].x+a.u+(a.u-b.u)/l*3,LH,site[0].z-a.t-(a.t-b.t)/l*3,f?.40f:1.f,1};}
 for(int i=0;i<2;i++){makePlan(i);litter(i);}
}
}
