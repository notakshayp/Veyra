#pragma once
#ifdef __APPLE__
#include <sys/mman.h>
#endif
// Mountains shaped the way water and gravity shape them. Included by world.h.
// Rivers cut an implicit stream-power network into the raw massif, dipping
// beds of hard and soft rock turn into cliffs and benches, and whatever falls
// off a face gathers below it as scree at its angle of repose. Every pass is
// deterministic, so the walker, the route survey and the renderer agree.
#ifndef _WIN32
#include <atomic>
#include <thread>
#include <queue>
#include <vector>
#endif
namespace geology{
// Tuned against the slope mix of real alpine ground: a fifth gentle, most
// of it middling, a quarter sheer.
constexpr float tall=2.05f,S1=1.8f,WALL=2.6f,S2=1.75f,CREEP=.03f,SK=.55f,DIP=.5f,SCARP=1.7f;
constexpr float foot=128;           // Ground below this level is never touched.
static float debris[N*N],drain[N*N];// Loose scree in metres, upstream cells.
static unsigned char geo[N*N*4];    // Crag, scree, drainage, exposure.
// Work space for shaping the island: hundreds of megabytes, needed for two
// seconds. Taken straight from the system and given straight back. It starts
// out as zeros.
inline void* takePages(size_t n){
#ifdef __APPLE__
 void* p=mmap(nullptr,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)abort();return p;
#else
 return calloc(n,1);
#endif
}
inline void dropPages(void* p,size_t n){
#ifdef __APPLE__
 if(p)munmap(p,n);
#else
 (void)n;free(p);
#endif
}
template<class T,size_t C> struct Scratch{
 T* p;Scratch():p((T*)takePages(C*sizeof(T))){}~Scratch(){dropPages(p,C*sizeof(T));}
 Scratch(const Scratch&)=delete;operator T*()const{return p;}
};
template<class T> struct Pages{ // the same for std::vector
 using value_type=T;Pages(){}template<class O>Pages(const Pages<O>&){}
 T* allocate(size_t n){return (T*)takePages(n*sizeof(T));}void deallocate(T* q,size_t n){dropPages(q,n*sizeof(T));}
 template<class O>bool operator==(const Pages<O>&)const{return true;}template<class O>bool operator!=(const Pages<O>&)const{return false;}
};
template<class F> void rows(int a,int b,F f){
#ifdef _WIN32
 for(int j=a;j<b;j++)f(j);
#else
 std::atomic<int> next{a};
 auto work=[&]{for(;;){int j=next.fetch_add(16);if(j>=b)return;for(int e=j+16<b?j+16:b;j<e;j++)f(j);}};
 std::thread t[7];for(auto&x:t)x=std::thread(work);work();for(auto&x:t)x.join();
#endif
}
// Beds dip gently to the south-east and roll in broad folds. The shader
// repeats this function so drawn strata follow the carved ones.
inline float bedding(float x,float y,float z){
 return y+.17f*x-.11f*z+31*sin(x*.0021f+1.9f*sin(z*.0013f+.7f))+19*sin(z*.0037f+1.3f*sin(x*.0019f));
}
// Hard and soft beds of uneven thickness. Returns the height offset that
// steepens a hard bed into a cliff and flattens the soft bed above it.
inline float ledge(float s,float period,U key){
 float u=s/period;int i=fl(u);
 auto edge=[&](int k){return k+.62f*(rand2(k,3,key)-.5f);};
 float a=edge(i),b=edge(i+1);
 if(u<a){b=a;a=edge(--i);}else if(u>b){a=b;b=edge(++i+1);}
 float t=(u-a)/(b-a),cut=.30f+.38f*rand2(i,9,key);
 float step=sm(cut,1.f,t);
 // A third of the beds barely show, so the steps never fall into a rhythm.
 float r=rand2(i,5,key);
 return (step-t)*(b-a)*period*clamp(1.5f*r-.42f,.04f,1.f);
}
// Massive beds make the big cliffs, thin ones only roughen some faces.
// Cover comes and goes, so no mountain wears a full set of stripes.
template<class V> static void strata(const V& soft){
 rows(1,N-1,[&](int j){for(int i=1;i<N-1;i++){
  int k=i+j*N;float h=H[k];if(h<150)continue;
  float x=i*4-L,z=j*4-L,mask=sm(158,265,h);
  float s=bedding(x,h,z);
  float whole=sm(-.38f,.62f,fb(z,x,520)+.28f*soft[k]+.35f*n(x,z,83,1204));
  float thin=sm(.02f,.62f,fb(x,-z,310)+.4f*n(z,x,57,1205));
  float broken=n(x,z,118,1202),shatter=n(z,x,37,1203);
  H[k]=h+mask*(1.05f*whole*ledge(s+23*broken+7*shatter,57,1201)
              +.62f*thin*ledge(s-11*broken+6*shatter,19,3307));
 }});
}
static void facet(float R,float most,float lo,U key,float hollow,float gentle);
#ifndef _WIN32
// A square grid on which mountains rise and rivers cut them down.
struct Massif{
 using Floats=std::vector<float,Pages<float>>;using Ints=std::vector<int,Pages<int>>;
 int n;float cell;Floats h,up,area,soft,dipX,dipZ;Ints land,rcv,line,first,next;std::vector<unsigned char,Pages<unsigned char>> firm;
 Massif(int n,float cell):n(n),cell(cell),h(n*n),up(n*n),area(n*n),soft(n*n),dipX(n*n),dipZ(n*n),rcv(n*n),line(n*n),first(n*n),next(n*n),firm(n*n){}
 int dir(int v)const{const int d[]={1,-1,n,-n,n+1,n-1,-n+1,-n-1};return d[v];}
 void survey(){
  land.clear();
  for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){int k=i+j*n;if(firm[k])land.push_back(k);}
  // Uneven rock. Tough plugs stand up as massifs, crushed fault belts
  // open into long valleys, so spurs never come out evenly spaced.
  rows(0,n,[&](int j){for(int i=0;i<n;i++)if(firm[i+j*n]){
   float x=i*cell-L,z=j*cell-L;
   float a=1.5f*::n(x,z,940,4021)+.9f*::n(z,-x,390,4055)+.55f*::n(x,z,150,4077);
   float fault=mx(sm(.13f,0,absf(::n(x+90*::n(z,x,310,4103),z,1350,4101))),.8f*sm(.10f,0,absf(::n(z,x+70*::n(x,z,270,4107),1010,4105))));
   soft[i+j*n]=a-1.35f*fault;
   float turn=-.57f+2.1f*::n(x,z,2300,4201)+.5f*::n(z,x,640,4202);dipX[i+j*n]=cos(turn);dipZ[i+j*n]=sin(turn);}});
 }
 // Raise closed hollows just enough to spill, so every cell drains out.
 void drainable(){
  std::vector<unsigned char> seen(n*n);
  using P=std::pair<float,int>;std::vector<P> store;store.reserve(200000);
  std::priority_queue<P,std::vector<P>,std::greater<P>> q(std::greater<P>(),std::move(store));
  for(int k:land)for(int v=0;v<8;v++)if(!firm[k+dir(v)]){q.push({h[k],k});seen[k]=1;break;}
  while(!q.empty()){
   auto a=q.top();q.pop();
   for(int v=0;v<8;v++){int b=a.second+dir(v);if(seen[b]||!firm[b])continue;
    seen[b]=1;h[b]=mx(h[b],a.first+.01f*cell*(.1f+.1f*rand2(b,1)));q.push({h[b],b});}
  }
 }
 // Implicit dh/dt = U - K A^m S with a limiting hillslope. It is stable for
 // any step length, so a few dozen steps grow a full branching valley system.
 void step(int turn,float rise,float power,float steepest,float creep){
  int count=land.size();
  rows(0,(count+2047)/2048,[&](int c){
   for(int m=c*2048,e=c*2048+2048<count?c*2048+2048:count;m<e;m++){
    int k=land[m],best=k;float s=0;h[k]+=rise*up[k];
    first[k]=-1;area[k]=cell*cell;(void)s;(void)best;}});
  rows(0,(count+2047)/2048,[&](int c){
   for(int m=c*2048,e=c*2048+2048<count?c*2048+2048:count;m<e;m++){
    int k=land[m],best=k;float s=0;
    // A little chance in the choice of outlet keeps channels from locking
    // to the eight grid directions on smooth ground.
    U r=hash1(k*7u+turn*7919u);
    for(int v=0;v<8;v++){float f=(h[k]-h[k+dir(v)])*(v<4?1.f:.7071f)*(.55f+((r>>(v*4))&15)*.06f);if(f>s){s=f;best=k+dir(v);}}
    rcv[k]=best;}});
  for(int k:land){int b=rcv[k];if(b!=k&&firm[b]){next[k]=first[b];first[b]=k;}}
  int w=0;
  for(int k:land)if(rcv[k]==k||!firm[rcv[k]]){
   int from=w;line[w++]=k;
   for(int p=from;p<w;p++)for(int a=first[line[p]];a>=0;a=next[a])line[w++]=a;
  }
  for(int p=w-1;p>=0;p--){int k=line[p],b=rcv[k];if(b!=k&&firm[b])area[b]+=area[k];}
  for(int p=0;p<w;p++){
   int k=line[p],b=rcv[k];if(b==k)continue;
   float x=k%n*cell-L,z=k/n*cell-L,a=h[k];
   // Hard beds resist, so knickpoints and hanging benches form themselves.
   float hard=.5f+.5f*sin(bedding(x,a,z)*.062f);
   float gap=cell*((b-k==1||k-b==1||b-k==n||k-b==n)?1.f:1.41421f);
   float f=power*(.7f+.6f*(1-hard))*exp(-.62f*soft[k])*pow(area[k],.45f)/gap;
   a=(a+f*h[b])/(1+f);
   float tone=.66f+.88f*sm(-.9f,1.25f,soft[k]);
   // Tilted beds make lopsided mountains: a long slope down the dip and a
   // broken face where the layers are cut off. The tilt turns across the island.
   int e=b-k,ex=(e+1+n+n)%n-1,ez=e-ex>n/2?1:e-ex<-n/2?-1:0;
   float away=(ex*dipX[k]+ez*dipZ[k])*(ex&&ez?.7071f:1.f);
   tone*=mix(DIP,SCARP,sm(.55f,-.55f,away));
   h[k]=mx(h[b]+.0005f,mn(a,h[b]+steepest*tone*(.75f+.5f*hard)*gap));
  }
  if(creep>0){
   Floats& out=spare;out.resize(h.size());
   rows(1,n-1,[&](int j){for(int i=1;i<n-1;i++){int k=i+j*n;out[k]=firm[k]?h[k]+creep*(h[k-1]+h[k+1]+h[k-n]+h[k+n]-4*h[k]):h[k];}});
   rows(1,n-1,[&](int j){memcpy(&h[j*n+1],&out[j*n+1],(n-2)*sizeof(float));});
  }
 }
 Floats spare;
 float at(float u,float v)const{ // Catmull-Rom, so refined slopes stay smooth
  u=clamp(u,1,n-3);v=clamp(v,1,n-3);int i=(int)u,j=(int)v;u-=i;v-=j;
  auto w=[](float t,float*o){o[0]=t*(-.5f+t*(1-.5f*t));o[1]=1+t*t*(-2.5f+1.5f*t);o[2]=t*(.5f+t*(2-1.5f*t));o[3]=t*t*(-.5f+.5f*t);};
  float a[4],b[4],r=0;w(u,a);w(v,b);
  for(int y=0;y<4;y++)for(int x=0;x<4;x++)r+=a[x]*b[y]*h[i+x-1+(j+y-1)*n];
  return r;}
};
// Ice widens what rivers cut. Every channel that once held a glacier gets a
// flat floor and walls that steepen upward. Where two troughs meet back to
// back only a narrow ridge is left, and channel heads open into cirques.
static void glaciate(Massif& m){
 Massif::Floats was=m.h;
 for(int k:m.land){
  float A=m.area[k];if(A<52000)continue;
  float x=k%m.n*m.cell-L,z=k/m.n*m.cell-L,F=was[k];
  float ice=sm(foot+18,foot+120,F)*(.62f+.38f*sm(-.35f,.35f,n(x,z,1100,5101)));
  float W=(66+46*pow(A/1e5f,.42f))*(.86f+.30f*n(z,x,420,5102));W=clamp(W,58,250);
  F-=ice*mn(34,.16f*W);int r=int(1.7f*W/m.cell)+1,i0=k%m.n,j0=k/m.n;
  for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
   int I=i0+i,J=j0+j;if(I<1||J<1||I>m.n-2||J>m.n-2)continue;int b=I+J*m.n;if(!m.firm[b])continue;
   float d=len(i,j)*m.cell/W;if(d>1.7f)continue;
   float wall=d<1?.10f*d+.92f*d*d*d:1.02f+WALL*(d-1);
   float y=F+W*wall;
   if(y<was[b])m.h[b]=mn(m.h[b],mix(was[b],y,ice));
  }
 }
}
static void ranges(){
 // 16 m: whole valleys. The envelope of the old massif sets the uplift,
 // so ranges, passes and lowland stay where the map shows them.
 Massif big(513,16);
 std::vector<float> env(513*513),tmp(513*513);
 for(int j=0;j<513;j++)for(int i=0;i<513;i++){float h=H[i*4+j*4*N];int k=i+j*513;big.h[k]=h;big.firm[k]=h>foot;env[k]=mx(0,h-foot+20);}
 for(int t=0;t<5;t++){ // broad blur, about 300 m
  for(int j=0;j<513;j++)for(int i=0;i<513;i++){float a=0;for(int e=-6;e<=6;e++){int x=i+e;x=x<0?0:x>512?512:x;a+=env[x+j*513];}tmp[i+j*513]=a/13;}
  for(int j=0;j<513;j++)for(int i=0;i<513;i++){float a=0;for(int e=-6;e<=6;e++){int y=j+e;y=y<0?0:y>512?512:y;a+=tmp[i+y*513];}env[i+j*513]=a/13;}
 }
 for(int k=0;k<513*513;k++)big.up[k]=clamp(.62f*env[k]/330+.38f*(big.h[k]-foot)/330,.10f,2.3f);
 big.survey();big.drainable();
 float crown=0;for(int k=0;k<N*N;k++)crown=mx(crown,H[k]);
 for(int t=0;t<34;t++){ // steer the uplift so the summit keeps its old height
  float now=0;for(int k:big.land)now=mx(now,big.h[k]);
  big.step(t,9.f*clamp(1+5.5f*(crown*tall-now)/crown,.2f,3.6f),.066f,S1,.02f);
 }
 // Long gentle skirts below, the climb saved for the upper two thirds.
 {float span=crown*tall-foot;for(int k:big.land){float t=clamp((big.h[k]-foot)/span);big.h[k]=foot+span*t*mix(SK,1.f,sm(.02f,.40f,t));}}
 glaciate(big);big.drainable();
 for(int t=0;t<3;t++)big.step(60+t,0,.030f,S2,CREEP);
 // 8 m and 4 m: tributaries, then gullies. Wander the sampling position so
 // no channel keeps a straight run along the coarse grid.
 auto refine=[](Massif&a,Massif&b,float wander,float rough){
  rows(0,b.n,[&](int j){for(int i=0;i<b.n;i++){
   int k=i+j*b.n;float x=i*b.cell-L,z=j*b.cell-L;
   float old=H[(int)(i*b.cell/4)+(int)(j*b.cell/4)*N];
   b.firm[k]=old>foot;b.h[k]=old;
   if(!b.firm[k])continue;
   float wx=x+wander*(::n(x,z,wander*6,771)+.5f*::n(z,x,wander*2.6f,772)),wz=z+wander*(::n(z,x,wander*6,773)+.5f*::n(x,z,wander*2.6f,774));
   float h=a.at((wx+L)/a.cell,(wz+L)/a.cell);
   h+=rough*(::n(x,z,wander*3.1f,775)+.55f*::n(z,x,wander*1.3f,776))*sm(foot,foot+90,h);
   b.h[k]=mix(old,mx(foot,h),sm(foot,foot+46,old));
   b.up[k]=clamp(a.up[mn(a.n-1,int((x+L)/a.cell+.5f))+a.n*(int)mn(a.n-1,int((z+L)/a.cell+.5f))]);
  }});
  b.survey();b.drainable();
 };
 Massif mid(1025,8);refine(big,mid,15,5);
 for(int t=0;t<7;t++)mid.step(100+t,2.6f,.046f,S2,CREEP);
 Massif top(N,4);refine(mid,top,7.5f,2.4f);
 for(int t=0;t<4;t++)top.step(200+t,1.2f,.046f,S2*1.1f,CREEP);
 // Expose the beds, then let a last rain notch the cliffs into buttresses.
 rows(0,N,[&](int j){memcpy(H+j*N,&top.h[j*N],N*sizeof(float));});
 facet(210,150,250,8801,.42f,.62f);facet(84,60,230,8807,.50f,.50f);
 // Give back the height the faces took, more the higher the ground.
 rows(0,N,[&](int j){for(int i=0;i<N;i++){float&h=H[i+j*N];if(h>190){float t=h-190;h=190+t*(1+.34f*sm(0,260,t));}}});
 strata(top.soft);
 rows(0,N,[&](int j){memcpy(&top.h[j*N],H+j*N,N*sizeof(float));});
 top.drainable();
 for(int t=0;t<2;t++)top.step(300+t,0,.060f,2.6f,0);
 rows(0,N,[&](int j){for(int i=0;i<N;i++){int k=i+j*N;H[k]=top.h[k];drain[k]=top.firm[k]?top.area[k]/16:1;}});
}
#endif
// Steep faces shed blocks. Loose rock slides until it rests near 35 degrees.
static void collapse(int turns){
 Scratch<float,N*N> dh,dl;
 rows(0,N,[&](int j){memset(debris+j*N,0,N*sizeof(float));memset(dh+j*N,0,N*sizeof(float));memset(dl+j*N,0,N*sizeof(float));});
 for(int t=0;t<turns;t++){
  rows(2,N-2,[&](int j){for(int i=2;i<N-2;i++){
   int k=i+j*N;float h=H[k],a=0,l=0;
   if(h<foot-20){dh[k]=dl[k]=0;continue;}
   // Symmetric exchange across each edge conserves rock exactly.
   const int d[]={1,-1,N,-N};
   for(int e:d){
    int b=k+e;float drop=h-H[b],up=drop>0?1.f:-1.f;int from=drop>0?k:b;drop=absf(drop);
    float loose=mn(debris[from]*.25f,mx(0,drop-2.75f)*.21f);
    float hard=mx(0,drop-7.6f)*.10f*sm(foot,foot+70,H[from]);
    a-=up*(loose+hard);l-=up*(loose+(up<0?hard:0));
   }
   dh[k]=a;dl[k]=l;}});
  rows(2,N-2,[&](int j){for(int i=2;i<N-2;i++){int k=i+j*N;H[k]+=dh[k];debris[k]=mx(0,debris[k]+dl[k]);}});
 }
}
// A cairned footpath climbs from the valley to the two high viewpoints and
// on to a summit. It follows the cheapest natural line, then a narrow bench
// is cut so a walker can always follow it.
static float path[N*N];                 // Metres to the footpath, capped.
struct Lookout{float x,z;bool ok;};static Lookout lookout[2]; // The Divide, West Scar
static float px[3000],py[3000],pz[3000];static int pathCount;
inline float trailAt(float x,float z){
 float u=clamp(x*.25f+1024,0,2047.999f),v=clamp(z*.25f+1024,0,2047.999f);
 int i=(int)u,j=(int)v;auto a=path+i+j*N;return mix(mix(a[0],a[1],u-i),mix(a[N],a[N+1],u-i),v-j);}
#ifndef _WIN32
struct Search{
 enum{n=1025};std::vector<float> cost;std::vector<int> from;
 static float X(int k){return k%n*8.f-L;}static float Z(int k){return k/n*8.f-L;}
 static float Y(int k){return H[(k%n)*2+(k/n)*2*N];}
 static int key(float x,float z){return int((x+L)/8+.5f)+int((z+L)/8+.5f)*n;}
 void run(const std::vector<int>& start,float reach,float lowest=0){
  cost.assign(n*n,1e9f);from.assign(n*n,-1);
  using P=std::pair<float,int>;std::priority_queue<P,std::vector<P>,std::greater<P>> q;
  for(int k:start){cost[k]=0;from[k]=k;q.push({0,k});}
  const int d[]={1,-1,n,-n,n+1,n-1,-n+1,-n-1};
  while(!q.empty()){
   auto a=q.top();q.pop();int k=a.second;if(a.first>cost[k])continue;if(a.first>reach)break;
   float y=Y(k);
   for(int v=0;v<8;v++){int b=k+d[v];int i=b%n;if(i<2||i>n-3||b<2*n||b>=n*(n-2))continue;
    float Yb=Y(b),step=v<4?8.f:11.3137f,g=absf(Yb-y)/step;
    if(Yb<lowest||Yb<waterAt(X(b),Z(b))+3||g>1.35f)continue;
    // Steep steps and traverses across a steep face both cost effort.
    float side=absf(Y(b+(v<4?(v<2?n:1):d[v]==n+1||d[v]==-n-1?n-1:n+1))-Y(b-(v<4?(v<2?n:1):d[v]==n+1||d[v]==-n-1?n-1:n+1)))/(2*step);
    float c=a.first+step*(1+sq(sq(g/.36f))+1.5f*side*side);
    if(c<cost[b]){cost[b]=c;from[b]=k;q.push({c,b});}}
  }
 }
};
static bool sees(float x,float z,float X,float Z,float Y){
 float h=relief(x,z)+3;for(float f=.004f;f<1;f*=1.08f)if(relief(mix(x,X,f),mix(z,Z,f))>mix(h,Y,f))return false;return true;}
// Shape H to a bench along a traced line and record it for later passes.
// Cells near an earlier path, given as a guard, already have their height.
static void bench(const Search& s,int goal,float pad,const float* guard=nullptr){
 std::vector<int> cells;for(int k=goal;;k=s.from[k]){cells.push_back(k);if(s.from[k]==k)break;}
 int c=cells.size();std::vector<float> x(c),y(c),z(c),t(c);
 for(int i=0;i<c;i++){int k=cells[i];x[i]=s.X(k);z[i]=s.Z(k);y[i]=s.Y(k);}
 // Round the grid's corners off the line, then ease its gradient.
 for(int pass=0;pass<3;pass++){t=x;for(int i=1;i<c-1;i++)x[i]=.25f*(t[i-1]+2*t[i]+t[i+1]);t=z;for(int i=1;i<c-1;i++)z[i]=.25f*(t[i-1]+2*t[i]+t[i+1]);}
 for(int i=0;i<c;i++)y[i]=relief(x[i],z[i]);
 for(int pass=0;pass<4;pass++){t=y;for(int i=1;i<c-1;i++)y[i]=.25f*(t[i-1]+2*t[i]+t[i+1]);}
 // The viewpoint keeps the height it was chosen for.
 std::vector<unsigned char> set(c);set[0]=set[c-1]=1;y[0]=relief(x[0],z[0]);
 if(guard){for(int i=0;i<c;i++){int k=int((x[i]+L)/4+.5f)+int((z[i]+L)/4+.5f)*N;if(guard[k]<7){set[i]=1;y[i]=relief(x[i],z[i]);}}}
 for(int pass=0;pass<500;pass++)for(int m=0;m<c-1;m++){int i=pass&1?c-2-m:m;
  float lim=.46f*len(x[i+1]-x[i],z[i+1]-z[i]),d=y[i+1]-y[i],o=d-clamp(d,-lim,lim);
  // Finished ground stays put and the free side moves.
  if(set[i]&&set[i+1])continue;
  if(set[i+1])y[i]+=o;else if(set[i])y[i+1]-=o;else{y[i]+=.5f*o;y[i+1]-=.5f*o;}}
 Scratch<float,N*N> near_,level;
 for(int i=0;i<c;i++){int a=int((x[i]+L)/4),b=int((z[i]+L)/4);for(int v=-13;v<=13;v++)for(int u=-13;u<=13;u++){int A=a+u,B=b+v;if(A>=0&&B>=0&&A<N&&B<N)near_[A+B*N]=1e9f;}}
 for(int i=0;i<c-1;i++){
  float dx=x[i+1]-x[i],dz=z[i+1]-z[i],l2=mx(.01f,dx*dx+dz*dz);int a=int((x[i]+L)/4),b=int((z[i]+L)/4);
  for(int v=-11;v<=11;v++)for(int u=-11;u<=11;u++){int A=a+u,B=b+v;if(A<1||B<1||A>N-2||B>N-2)continue;
   float X=A*4-L-x[i],Z=B*4-L-z[i],f=clamp((X*dx+Z*dz)/l2),d=len(X-f*dx,Z-f*dz);int k=A+B*N;
   if(d<near_[k]){near_[k]=d;level[k]=mix(y[i],y[i+1],f);}}
 }
 for(int i=0;i<c;i++){int a=int((x[i]+L)/4),b=int((z[i]+L)/4);for(int v=-11;v<=11;v++)for(int u=-11;u<=11;u++){
  int A=a+u,B=b+v;if(A<1||B<1||A>N-2||B>N-2)continue;int k=A+B*N;float d=near_[k];if(d>1e8f)continue;near_[k]=1e9f;
  float end=mn(len(A*4-L-x[0],B*4-L-z[0]),44),half=mix(6.6f,pad,sm(44,14,end));
  float dh=level[k]-H[k],w=sm(half+5+mn(16,absf(dh)*.8f),half,d)*sm(foot-60,foot-20,mx(level[k],H[k]))*(guard?sm(5,12,guard[k]):1.f);
  H[k]+=dh*w;debris[k]*=1-w;path[k]=mn(path[k],d);
 }}
 for(int i=c-1;i>=0&&pathCount<3000;i--){px[pathCount]=x[i];py[pathCount]=y[i];pz[pathCount++]=z[i];}
}
// Weather the brow in front of a viewpoint so that no rim hides the view.
static void openBrow(const Lookout& a,float yaw){
 if(!a.ok)return;
 float h=relief(a.x,a.z),fx=sin(yaw),fz=-cos(yaw);int I=int((a.x+L)/4),J=int((a.z+L)/4);
 for(int j=J-30;j<=J+30;j++)for(int i=I-30;i<=I+30;i++){
  if(i<1||j<1||i>N-2||j>N-2)continue;
  int k=i+j*N;float x=i*4-L-a.x,z=j*4-L-a.z,d=len(x,z),over=H[k]-(h+.4f-.13f*d);
  if(over<=0||d<5||d>112)continue;
  float w=sm(.30f,.68f,(x*fx+z*fz)/d)*sm(112,70,d)*sm(4.5f,12,path[k]);
  H[k]-=over*w;debris[k]*=1-w;
 }
}
static void footpaths(){
 Search s;std::vector<int> valley;
 for(float x=-1000;x<-632;x+=8){int k=s.key(x+heart.x,96+heart.z);if(s.Y(k)>50&&s.Y(k)<108)valley.push_back(k);}
 if(valley.empty())return;
 s.run(valley,16000);
 // The summit is the best high ground of the western massif for its effort.
 int summit=-1;float high=-1e9f;
 for(int k=0;k<s.n*s.n;k++)if(s.cost[k]<1e8f&&s.X(k)<150+heart.x&&len(s.X(k)-heart.x+900,s.Z(k)-heart.z+1200)<1500){
  float h=s.Y(k)-.012f*s.cost[k];if(h>high){high=h;summit=k;}}
 if(summit<0)return;
 Search r;r.run({summit},60000,228);
 // How much of the view towards the fjord is open, and whether the spot
 // stands proud of its surroundings instead of in a gully.
 auto prospect=[](float X,float Z,float yaw){
  float h=relief(X,Z),open=0;
  for(int a=-3;a<=3;a++){float dx=sin(yaw+a*.17f),dz=-cos(yaw+a*.17f),top=-1;
   for(float d=14;d<1400;d*=1.2f)top=mx(top,(relief(X+dx*d,Z+dz*d)-h+2.5f)/d);
   open+=sm(.06f,-.10f,top)*(a?1.f:2.f);}
  float ring=0;for(int a=0;a<8;a++)ring+=relief(X+44*cos(a*PI/4),Z+44*sin(a*PI/4))*.125f;
  return open*.125f+clamp((h-ring)*.03f,-.5f,.5f);};
 auto pick=[&](float x,float z,float lo,float hi,bool outlook){
  float yaw=outlook?2.65f:2.54f;
  int best=-1;float score=1e9f;
  for(int j=-62;j<=62;j++)for(int i=-62;i<=62;i++){
   int k=s.key(x+i*8,z+j*8);float h=s.Y(k),d=len(i,j)*8;
   if(d>500||s.cost[k]>1e8f||h<lo||h>hi||(!outlook&&r.cost[k]>1e8f))continue;
   float X=s.X(k),Z=s.Z(k),slope=len(relief(X+9,Z)-relief(X-9,Z),relief(X,Z+9)-relief(X,Z-9))/18;
   float v=d+.022f*s.cost[k]+(outlook?0:.010f*r.cost[k])+130*slope*slope+.25f*absf(h-(lo+hi)*.5f);v+=420;if(v-630>=score)continue;v-=460*prospect(X,Z,yaw);if(v>=score)continue;
   if(outlook){if(!sees(X,Z,400+heart.x,1100+heart.z,0))v+=170;if(!sees(X,Z,LX,LZ,LH))v+=110;}
   if(v<score){score=v;best=k;}
  }
  return best;};
 int divide=pick(-540+heart.x,-712+fallsZ()+96,246,370,false),scar=pick(-1652+heart.x,-812+fallsZ()+96,240,430,true);
 if(getenv("GEO"))printf("summit %.0f %.0f h %.0f, divide %.0f %.0f cost %.0f + %.0f h %.0f, scar cost %.0f h %.0f\n",s.X(summit),s.Z(summit),s.Y(summit),divide<0?0:s.X(divide),divide<0?0:s.Z(divide),divide<0?0:s.cost[divide],divide<0?0:r.cost[divide],divide<0?0:s.Y(divide),scar<0?0:s.cost[scar],scar<0?0:s.Y(scar));
 lookout[0].ok=lookout[1].ok=false;
 if(divide>=0)lookout[0]={s.X(divide),s.Z(divide),true};
 if(scar>=0)lookout[1]={s.X(scar),s.Z(scar),true};
 if(scar>=0)bench(s,scar,12);
 // Search again after each cut, so later paths share the finished ones
 // where that is easier instead of crossing them at another height.
 s.run(valley,16000);if(divide>=0&&s.cost[divide]>1e8f)divide=-1;
 if(divide<0)return;
 bench(s,divide,12);
 openBrow(lookout[0],2.54f);openBrow(lookout[1],2.65f);
 Scratch<float,N*N> guard;memcpy(guard,path,sizeof path);
 r.run({summit},60000,226);
 if(r.cost[divide]<1e8f)bench(r,divide,12,guard);
}
#endif
// Pack what the materials need to know about how each place was made.
static void describe(){
 Scratch<float,N*N> wet;
 rows(1,N-1,[&](int j){for(int i=1;i<N-1;i++){int k=i+j*N;auto d=drain+k;wet[k]=.3f*d[0]+.1f*(d[1]+d[-1]+d[N]+d[-N])+.075f*(d[N+1]+d[N-1]+d[1-N]+d[-N-1]);}});
 rows(0,N,[&](int j){for(int i=0;i<N;i++){int k=i+j*N;auto g=geo+4*k;float h=H[k];g[0]=g[1]=g[2]=0;g[3]=128;
  if(i<14||j<14||i>N-15||j>N-15)continue;
  auto a=H+k;float slope=len(a[1]-a[-1],a[N]-a[-N])*.125f;
  // Up to .45 the ground is only fractured. Above that it stands in ledges.
  float bare=sm(3.2f,.5f,debris[k])*sm(8,17,path[k]);
  g[0]=255*clamp(mx(.45f*sm(.40f,.74f,slope)*sm(150,250,h),.45f*sm(.78f,.86f,slope)*sm(140,215,h)+.55f*sm(.80f,1.26f,slope)*sm(140,215,h))*bare);
  g[1]=255*sm(.12f,1.5f,debris[k]);
  g[2]=255*clamp(__builtin_log2f(1+wet[k])*(1/17.f));
  float ring=(a[12]+a[-12]+a[12*N]+a[-12*N]+a[8*N+8]+a[8*N-8]+a[8-8*N]+a[-8*N-8])*.125f;
  g[3]=255*clamp(.5f+(h-ring)*.011f);
 }});
}
// Ice and frost plane a mountain from several sides at once. Each face is
// scooped a little hollow, and where two meet they leave a sharp edge. Here
// every face starts from the slope of the land at one scattered point; the
// ground is the lowest of the faces around it. Gentle tops give no face of
// their own, so the walls run up until they meet in a crest or a horn.
static void facet(float R,float most,float lo,U key,float hollow,float gentle){
 struct Face{float x,z,h,gx,gz;bool on;};
 int n=int(2*L/R)+3;std::vector<Face> face(n*n);
 rows(0,n,[&](int j){for(int i=0;i<n;i++){
  float x=(i-1+.12f+.76f*rand2(i,j,key))*R-L,z=(j-1+.12f+.76f*rand2(i,j,key+1))*R-L,e=.30f*R;
  Face&f=face[i+j*n];f={x,z,relief(x,z),(relief(x+e,z)-relief(x-e,z))/(2*e),(relief(x,z+e)-relief(x,z-e))/(2*e),true};
  f.on=f.h<lo+90||len(f.gx,f.gz)>gentle;}});
 Scratch<float,N*N> next;float c=hollow/R;
 rows(0,N,[&](int j){for(int i=0;i<N;i++){
  int k=i+j*N;float h=H[k];next[k]=h;if(h<lo-130||i<4||j<4||i>N-5||j>N-5)continue;
  float x=i*4-L,z=j*4-L,best=1e9f;int a=fl((x+L)/R)+1,b=fl((z+L)/R)+1;
  for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++){
   int A=a+u,B=b+v;if(A<0||B<0||A>=n||B>=n)continue;const Face&f=face[A+B*n];if(!f.on)continue;
   float dx=x-f.x,dz=z-f.z;best=mn(best,f.h+f.gx*dx+f.gz*dz+c*(dx*dx+dz*dz));}
  if(best>1e8f)continue;
  float d=best-h;d=most*d/(most+absf(d)); // eases off, never clips to a step
  // Begin at a different height everywhere, or a level shelf would show.
  float from=lo+85*::n(x,z,390,8901)+45*::n(z,x,150,8902);
  next[k]=h+sm(from,from+190,h)*d;}});
 rows(0,N,[&](int j){memcpy(H+j*N,next+j*N,N*sizeof(float));});
}
// A lone height sample far above its neighbours would stand as a perfect
// pyramid. Weather needles down to what broken rock can hold up.
static void blunt(){
 Scratch<float,N*N> next;
 for(int pass=0;pass<14;pass++){
  rows(3,N-3,[&](int j){for(int i=3;i<N-3;i++){
   int k=i+j*N;auto a=H+k;float h=*a,to=h;
   if(h>6&&path[k]>10){
    float near=(a[1]+a[-1]+a[N]+a[-N]+a[N+1]+a[N-1]+a[1-N]+a[-N-1])*.125f;
    float wide=(a[3]+a[-3]+a[3*N]+a[-3*N]+a[2*N+2]+a[2*N-2]+a[2-2*N]+a[-2*N-2])*.125f;
    // Along a ridge at least one line through the point stays high. A needle
    // falls away on every line.
    float cross=mx(mx(mn(a[2],a[-2]),mn(a[2*N],a[-2*N])),mx(mn(a[2*N+2],a[-2*N-2]),mn(a[2*N-2],a[2-2*N])));
    float lone=sm(2,7,h-cross);
    to=mn(to,mix(h,near+2.4f,lone));to=mn(to,mix(h,wide+6.5f,lone));
   }
   next[k]=mix(h,to,.7f);
  }});
  rows(3,N-3,[&](int j){memcpy(H+j*N+3,next+j*N+3,(N-6)*sizeof(float));});
 }
}
static void carve(){
 rows(0,N,[](int j){for(int i=0;i<N;i++)path[i+j*N]=60;});pathCount=0;
#ifndef _WIN32
 ranges();
#endif
 collapse(22);blunt();
 facet(30,11,210,8813,.60f,.35f);
#ifndef _WIN32
 footpaths();
#endif
 describe();
}
}
