#pragma once
#ifdef _WIN32
extern "C"{
__declspec(dllimport) double sin(double),cos(double),sqrt(double),floor(double),pow(double,double),exp(double),atan2(double,double),tan(double);
__declspec(dllimport) int sprintf(char*,const char*,...);
__declspec(dllimport) void* fopen(const char*,const char*);
__declspec(dllimport) unsigned long long fread(void*,unsigned long long,unsigned long long,void*),fwrite(const void*,unsigned long long,unsigned long long,void*);
__declspec(dllimport) int fclose(void*);
__declspec(dllimport) char* getenv(const char*);
__declspec(dllimport) unsigned long long strlen(const char*);
void* memset(void* p,int v,unsigned long long n){auto q=(volatile char*)p;while(n--)*q++=v;return p;}
void* memcpy(void* p,const void* s,unsigned long long n){auto q=(volatile char*)p;auto r=(const char*)s;while(n--)*q++=*r++;return p;}
int _fltused=0;
}
#else
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#endif
typedef unsigned int U;
const float PI=3.14159265f,TAU=PI*2;
inline float mn(float a,float b){return a<b?a:b;}
inline float mx(float a,float b){return a>b?a:b;}
inline float clamp(float a,float b=0,float c=1){return mn(mx(a,b),c);}
inline float absf(float a){return a<0?-a:a;}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float sq(float a){return a*a;}
inline float len(float a,float b){return __builtin_sqrtf(a*a+b*b);}
// The view seen turned about its own axis: only when nobody holds the camera.
static float viewRoll=0;
static void rolled(float*side,float*up){if(viewRoll==0)return;float c=__builtin_cosf(viewRoll),s=__builtin_sinf(viewRoll);for(int i=0;i<3;i++){float a=side[i],b=up[i];side[i]=a*c+b*s;up[i]=b*c-a*s;}}
inline float sm(float a,float b,float x){x=clamp((x-a)/(b-a));return x*x*(3-2*x);}
inline int fl(float a){return (int)a-(a<(int)a);}
inline float fract(float a){return a-fl(a);}
inline U hash1(U x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
inline float rand2(int x,int z,U key=0){return (hash1(x*17881u+z*0xb5211243u+key)>>8)*(1.f/16777216.f);}
struct RNG{U v;float next(){v=v*1664525u+1013904223u;return (v>>8)*(1.f/16777216.f);}};
#ifdef COUNTING
namespace trial{static const char* skip="",*off="";} // parts left out, one at a time, to see what they cost
#endif
constexpr U paleKey=7321; // Veyra: the one island both ways of playing share
static U seed=paleKey;
// Where the boat puts you off: the old beach, as it always was. Only the few
// steps where the guns lie are kept free of big stones and trunks.
constexpr float coveX=-355.f,coveZ=1815.f,coveR=4.2f; // the green headland over the sea, where the walks always began
#define VEYRA_VERSION "0.70.3"
static bool denoise=true;
// What stands between the eye and the picture: a camera worn on the chest, and
// whatever has landed on its glass.
static float lensNow();
namespace raid{static bool droneOn=false,riding=false;static float harnessGrip=0,stow=0;static float drone[5]={},droneLens=.5f;} // a camera in the air: x, y, z, yaw and pitch, and its own lens
namespace cam{
// Everything about it can be set by the player: the lens, the picture, and how
// it hangs on the body. A look is one row of these numbers.
enum Dial{Sway,Free,Weight, Fov,Curve,Flare,Glow,Fringe,Rim,Soft,Grease, Detail,Sharp,Expose,Range,Shutter,Grain,Contrast,Tone,White,Signal,Squeeze,Dials};
enum Unit{Percent,Degrees,Stops,Speed,Kelvin};
struct Knob{const char*name;float lo,hi,step;Unit unit;};
static const Knob knob[Dials]={{"Body movement",0,2,.1f,Percent},{"Free aim",0,2,.1f,Percent},{"Weapon weight",0,2,.1f,Percent},
 {"Field of view",80,140,1,Degrees},{"Fisheye",0,2,.05f,Percent},{"Lens flare",0,2,.1f,Percent},{"Glow",0,2,.1f,Percent},{"Colour fringes",0,2,.1f,Percent},{"Dark corners",0,2,.1f,Percent},{"Soft edges",0,2,.1f,Percent},{"Dirt on the glass",0,2,.1f,Percent},
 {"Resolution",.7f,1.4f,.05f,Percent},{"Sharpness",0,2,.1f,Percent},{"Exposure",-2,2,.1f,Stops},{"Slow auto exposure",0,2,.1f,Percent},{"Shutter speed",0,8,1,Speed},{"Film grain",0,2,.1f,Percent},{"Contrast",.5f,1.5f,.05f,Percent},{"Colour",0,2,.05f,Percent},{"White balance",3500,9500,100,Kelvin},{"Signal glitches",0,2,.1f,Percent},{"Static and blocks",0,2,.1f,Percent}};
static const int speeds[9]={30,48,60,90,125,180,250,500,1000};
constexpr int Looks=8, defaultLook=7;
enum Overlay {Footage,Classic,Off,OverlayCount};
static int overlay=Footage;
static const char*const overlayName[OverlayCount]={"Footage","Classic","Off"};
static const char*const lookName[Looks+1]={"4K stream","Patrol","Night shift","Sprint 60","Clean","Cinema","Raw body camera","Ultra-wide 140","Your own"};
// The first three belong to the body and are left alone by a change of look.
static constexpr float look_[Looks][Dials]={
 {1,1,1, 96,1,1,1,1,1,1,1, 1,1,.3f,1,4,2,1,1,6500,1.3f,.3f}, // as the owner set it, 31 December 2026
 // Optical changes only. Preserve the player's control and comfort settings.
 {1,1,1, 109,.90f,.6f,.7f,.4f,.8f,.4f,.5f, .95f,.8f,0,.9f,4,.8f,1.05f,.90f,6300,.3f,0},
 {1,1,1, 99,.75f,.9f,1.1f,.5f,1.1f,.7f,.8f, .90f,.7f,.1f,1.4f,2,1.2f,1.f,.75f,6000,.6f,.2f},
 {1,1,1, 100,.65f,.3f,.4f,0,.5f,0,0, .85f,.9f,0,.6f,6,.6f,1.0f,.95f,6500,0,0},
 {1,1,1, 96,.4f,.4f,.5f,0,.3f,0,0, 1.05f,1,0,.5f,6,0,1,1,6500,0,0},
 {1,1,1, 95,.3f,1.8f,1.6f,.6f,1.3f,.8f,.4f, 1,.8f,0,.8f,1,1.4f,1.1f,.95f,6100,0,0},
 {1,1,1, 112,1.6f,.7f,1.6f,2,2,2,2, .85f,1.6f,.2f,2,2,2,1.05f,.6f,6800,2,1},
 {1.2f,1.7f,2, 140,.90f,.6f,.7f,.4f,.8f,.4f,.5f, .95f,.8f,0,.9f,4,.8f,1.05f,.90f,6300,.3f,0}};
static float dial[Dials];
static void resetDials(){for(int i=0;i<Dials;i++)dial[i]=look_[defaultLook][i];}
static const bool initialized=[](){resetDials();return true;}();
static int lookNow(){for(int k=0;k<Looks;k++){bool same=true;for(int i=Fov;i<Dials;i++)same&=absf(dial[i]-look_[k][i])<knob[i].step*.3f;if(same)return k;}return Looks;}
static void wear(int k){for(int i=Fov;i<Dials;i++)dial[i]=look_[k][i];}
static float snap(int i,float v){auto&k=knob[i];return clamp(k.lo+fl((v-k.lo)/k.step+.5f)*k.step,k.lo,k.hi);}
static void say(int i,char*a){auto&k=knob[i];float v=dial[i];if(k.unit==Percent)sprintf(a,"%d%%",int(v*100+.5f));else if(k.unit==Degrees)sprintf(a,"%d\xC2\xB0",int(v+.5f));else if(k.unit==Kelvin)sprintf(a,"%d K",int(v+.5f));else if(k.unit==Speed)sprintf(a,"1/%d",speeds[int(v+.5f)]);else sprintf(a,absf(v)<.05f?"0":"%+.1f",v);}
static float open(float dt){return dt>1e-4f?mn(1.6f,1/(speeds[int(clamp(dial[Shutter],0,8)+.5f)]*dt)):0;} // the share of a frame the shutter stays open
static float zoom=0,freeX=0,freeY=0; // how far the gun points away from where the chest does, in radians
static bool wanted=true;static float blood=0,wet=0,fuzz=0,seed=3,roll=0,x=0,y=0,shock=0,haste=0;}
inline float coveAt(float x,float z,float more=0){return seed==paleKey?sm(coveR+2.5f+more,coveR+more,len(x-coveX,z-coveZ)):0;}
inline float noise(float x,float z,U k=0){
 int a=fl(x),b=fl(z);x-=a;z-=b;x=x*x*(3-2*x);z=z*z*(3-2*z);
 return mix(mix(rand2(a,b,k),rand2(a+1,b,k),x),mix(rand2(a,b+1,k),rand2(a+1,b+1,k),x),z);}
inline float n(float x,float z,float s,U k=0){return noise((.8f*x+.6f*z)/s,(.8f*z-.6f*x)/s,k+seed)*2-1;}
inline float fb(float x,float z,float s){return .55f*n(x,z,s)+.26f*n(z,-x,s*.486f,312)+.128f*n(x,z,s*.237f,640)+.062f*n(z,x,s*.118f,98);}
inline float bump(float x,float z,float a,float b,float w,float d){return sq(mx(0,1-sq((x-a)/w)-sq((z-b)/d)));}
const int N=2049,D=4,L=4096;
const float LH=43;
// The tarn: where it lies and how far its oval reaches. Only a world that draws
// its own (the top bit of its number is set) ever moves these.
static float LX=-1450,LZ=300,LRX=830,LRZ=660;
struct Heart{bool own=false;float x=0,z=0,flip=1,ripple=0;}; // how far lake, falls and high path moved together
static Heart heart;
inline float basin(float x,float z){return sq((x-LX)/LRX)+sq((z-LZ)/LRZ);}
inline float fallsZ(){return heart.own?LZ-4*int(.15f*LRZ):-96;} // the cliff stands in the north shore
inline float waterAt(float x,float z){return basin(x,z)<1?LH:0;}
// ---- The shape of an island --------------------------------------------------
// The first three islands share one map, drawn by hand. Any other seed draws a
// map of its own round the tarn and its two caves, which every island keeps.
struct Mass{float x,z,w,d,h;};
struct Shape{
 bool wild=false;Mass mass[8],islet[4],head[2];int masses=0,islets=0;
 float ox=0,oz=0,R=3230,wave[4][2]={},ridge=500,tall=1070,roll=1; // coast centre and radius, its lobes, spacing and height of the crests
 struct Inlet{float x,z,dx,dz,w;}inlet[2];int inlets=0;
 char names[6][28]={};
};
static Shape shape;
static bool landFits=true,hasty=false; // hasty: do not dig caves under land that will not do
inline bool handmade(U s){return s==7321||s==42||s==420;}
static void draftIsland(){
 shape=Shape();heart=Heart();LX=-1450;LZ=300;LRX=830;LRZ=660;if(handmade(seed))return;auto&s=shape;s.wild=true;RNG r{hash1(seed*7+1301)};auto in=[&](float a,float b){return a+(b-a)*r.next();};
 if(seed>>31){RNG q{hash1(seed*11+77)};q.next();auto at=[&](float a,float b){return a+(b-a)*q.next();};heart.own=true;
  heart.x=8*fl(at(-20,325));heart.z=8*fl(at(-52,120));heart.flip=q.next()<.5f?-1:1;heart.ripple=at(9,27);LRX=at(630,1010);LRZ=at(530,770);LX+=heart.x;LZ+=heart.z;}
 const float cx=heart.own?LX+200:-1000,cz=heart.own?LZ:260; // the tarn and the caves lie round here
 float mood=r.next();s.tall=mix(620,1240,mood)*in(.94f,1.06f);s.ridge=in(410,640);s.roll=in(.75f,1.5f);
 s.R=in(2820,3060);s.ox=in(-160,60);s.oz=in(-170,170);for(int k=0;k<4;k++){s.wave[k][0]=in(.35f,1)*(k==0?250:k==1?235:k==2?170:95);s.wave[k][1]=in(0,TAU);}
 // The range behind the falls holds the high path, so it stays in the north-west.
 s.mass[s.masses++]={in(-1620,-1300),in(-1560,-1380),in(1750,2080),in(1330,1500),in(.90f,1.06f)};
 if(heart.own){s.mass[0].x+=heart.x;s.mass[0].z+=fallsZ()+96;}
 for(int tries=0,want=int(in(3,6.99f));tries<400&&s.masses<=want;tries++){
  float a=in(0,TAU),q=in(900,2750);Mass m{q*(float)cos(a),q*(float)sin(a),in(760,1650),in(760,1650),in(.45f,1.f)};
  if(len((m.x-cx)/(m.w+950),(m.z-cz)/(m.d+720))<1)continue; // room for the lake
  bool room=true;for(int i=0;i<s.masses;i++)room&=len(m.x-s.mass[i].x,m.z-s.mass[i].z)>.52f*(mn(m.w,m.d)+mn(s.mass[i].w,s.mass[i].d));if(room)s.mass[s.masses++]=m;}
 for(int tries=0,want=r.next()<.45f?2:1;tries<300&&s.inlets<want;tries++){ // the sea reaches in along a line
  float a=in(0,TAU),wide=in(300,s.inlets?430:680),tip=in(500,1700),b=a+in(-.5f,.5f);Shape::Inlet v{tip*(float)cos(a),tip*(float)sin(a),(float)cos(b),(float)sin(b),wide};
  bool ok=true;for(float t=0;t<3600;t+=120)ok&=len((v.x+t*v.dx-cx)/(1430+wide),(v.z+t*v.dz-cz)/(1000+wide))>1;
  for(int i=0;i<s.inlets;i++)ok&=v.dx*s.inlet[i].dx+v.dz*s.inlet[i].dz<.3f;if(ok)s.inlet[s.inlets++]=v;}
 for(int k=0,want=int(in(0,4.99f));k<want&&s.islets<4;k++){float a=in(0,TAU),q=in(3250,3480);s.islet[s.islets++]={q*(float)cos(a),q*(float)sin(a),in(90,330),in(20,95),0};}
 for(auto&h:s.head){float a=in(0,TAU);h={2950*(float)cos(a),2950*(float)sin(a),in(480,820),in(480,820),.36f};}
 static const char*first[]={"Heron","Petrel","Otter","Selkie","Gannet","Curlew","Marten","Plover","Tern","Raven","Osprey","Skerry"},*land[]={"Head","Point","Ness","Bluff"},*sand[]={"Pale","Grey","Long","Lost","Salt","Amber"},*bay[]={"Strand","Sands","Bay","Shingle"},
  *wood[]={"Rowan","Hazel","Alder","Larch","Willow","Aspen"},*copse[]={"Wood","Thicket","Hollow","Holt"},*pass_[]={"The Saddle","The Gap","The Stair","The Threshold"},*wall_[]={"North Scar","Long Edge","Grey Shoulder","Cold Shelf"};
 auto one=[&](auto&l){return l[int(r.next()*.999f*(sizeof l/sizeof*l))];};
 snprintf(s.names[0],28,"%s %s",one(first),one(land));snprintf(s.names[1],28,"%s %s",one(sand),one(bay));snprintf(s.names[2],28,"Mirror Tarn");snprintf(s.names[3],28,"%s %s",one(wood),one(copse));snprintf(s.names[4],28,"%s",one(pass_));snprintf(s.names[5],28,"%s",one(wall_));
}
inline float trailDistance(float x,float z);
inline float gravel(float x,float z){return mn(trailDistance(x,z),absf(x-heart.x-(-585+z*.13f+93*n(z,0,340,419)+20*n(z,5,88,922)+2*n(4,z,16,31))));}
float generate(float x,float z){
 float u=x+116*fb(x,z,680),v=z+120*fb(z,-x,785);
 float base=65+31*fb(x,z,440)+10*fb(z,x,128)+2*fb(x,z,32);
 const bool wild=shape.wild;float peaks=0;
 if(wild){base+=(shape.roll-1)*31*fb(x,z,440);for(int i=0;i<shape.masses;i++){auto&m=shape.mass[i];peaks=mx(peaks,m.h*bump(u,v,m.x,m.z,m.w,m.d));}}else{
 peaks=mx(mx(bump(u,v,-1490,-1450,1980,1440),.86f*bump(u,v,1690,-910,1450,1910)),mx(.74f*bump(u,v,-2590,1130,1230,1850),.68f*bump(u,v,1420,1840,1060,1390)));
 peaks=mx(peaks,.64f*bump(u,v,340,-2380,2110,1180));
 peaks+=.35f*bump(u,v,-880,2520,1500,950);}
 float ridges=0,amp=.58f,weight=1,rx=u/(wild?shape.ridge:500),rz=v/(wild?shape.ridge:500);
 for(int i=0;i<7;i++){float t=1-absf(2*noise(rx,rz,seed+771*i)-1);t=t*t*weight;ridges+=t*amp;weight=clamp(.36f+t*1.5f);amp*=.454f;float a=rx;rx=1.68f*rx-1.23f*rz;rz=1.23f*a+1.68f*rz;}
 float crag=.34f+ .66f*ridges;
 float mass=peaks*((wild?shape.tall:1070)*crag+22*fb(z,x,49)+7*fb(x,z,18));
 float h=base+mass;
 float coast=3230-len(u,v*1.04f)+390*fb(x,z,720)+100*fb(x,z,210);
 float dx=x-425-135*n(z,85,740,43), dz=mn(z-1620,0);
 float fjord=len(dx,dz*.51f)-(690+125*fb(x,z,390)+30*fb(z,x,61));
 float dist=mn(coast,fjord),headland=wild?0:.36f*bump(x,z,-310,1920,660,510);
 if(wild){
  float X=x-shape.ox,Z=z-shape.oz,a=atan2(Z,X),R=shape.R;for(int k=0;k<4;k++)R+=shape.wave[k][0]*(float)cos((k+2)*a+shape.wave[k][1]);
  float west=sm(-.1f,.75f,-(float)cos(a+.12f));if(!heart.own)R=mn(3420,mx(R,mix(2150,3080,west)));
  else{float lx=LX-shape.ox,lz=LZ-shape.oz;R=mn(3420,mx(R,mix(2150,mx(2150,len(lx,lz)+.72f*mx(LRX,LRZ)+520),sm(.1f,.8f,(float)cos(a-(float)atan2(lz,lx))))));} // the tarn is never washed away
  dist=R-len(X,Z)+330*fb(x,z,720)+100*fb(x,z,210);
  for(int i=0;i<shape.inlets;i++){auto&q=shape.inlet[i];float ax=x-q.x,az=z-q.z,t=ax*q.dx+az*q.dz,side=ax*q.dz-az*q.dx+.42f*q.w*n(t,40+i*90,760,43+i);
   dist=mn(dist,len(side,mn(t,0)*.55f)-(q.w*mix(.62f,1.12f,sm(0,2200,t))+110*fb(x,z,390)+30*fb(z,x,61)));}
  for(int i=0;i<shape.islets;i++){auto&q=shape.islet[i];dist=mx(dist,q.w*(1+.5f*fb(x,z,170))-len(x-q.x,(z-q.z)*(1+.3f*(i&1))));if(dist>0)headland=mx(headland,.3f*bump(x,z,q.x,q.z,q.w*1.5f,q.w*1.5f));}
  for(auto&q:shape.head)headland=mx(headland,q.h*bump(x,z,q.x,q.z,q.w,q.d));
 }
 float cliff=sm(.05f,.44f,peaks+.35f*fb(x,z,720)+headland);
 float shore=dist*(.142f+cliff*.72f)+31*cliff*sm(8,20,dist)+2.9f*fb(z,x,47);
 float f=sm(-24,96,dist);
 h=mix(shore,mn(h,shore+mass*sm(0,460,dist)),f);
 h=mx(-145,h);
 float b=basin(x,z);
 if(b<1.28f){
  float lake=LH+43*(b-.38f)+8*fb(x,z,275)+3*fb(z,x,50);
  // Bays and points of its own, but never across the falls or the landing.
  if(heart.own)lake+=heart.ripple*fb(x,z,390)*sm(110,280,len(x-LX+30,z-fallsZ()))*sm(90,240,len(x-LX-heart.flip*.12f*LRX,z-LZ-.6f*LRZ));
  h=mix(lake,mx(h,LH+7),sm(.58f,1.22f,b));
 }
 // The back way out of Raven Hollow comes up here and must find open ground.
 if(wild&&!heart.own){float e=sm(120,42,len(x+313,z+84));if(e>0)h=mix(h,mn(h,46.2f+.02f*len(x+313,z+84)+.8f*fb(x,z,40)),e);}
 return h;
}
static float H[N*N];
static unsigned char atlas[N*N*4];
static const int T=512;
static unsigned char tile[T*T*4];
// Periodic gradient noise on the 512 texel tile. Octaves use co-prime
// lattice counts so no two octaves share grid lines, and a little value
// noise fills the zero crossings gradient noise leaves at lattice points.
inline float lattice(int x,int z,int p,int k){return (hash1(U((x%p+p)%p)*73856093u^U((z%p+p)%p)*19349663u^U(k)*83492791u)>>8)*(1.f/16777216.f);}
inline float periodic(float u,float v,int p,int k){
 int x=fl(u),z=fl(v);float fx=u-x,fz=v-z;
 auto g=[&](int i,int j,float dx,float dz){float a=lattice(i,j,p,k)*TAU;return cos(a)*dx+sin(a)*dz;};
 auto val=[&](int i,int j){return lattice(i,j,p,k+977)-.5f;};
 float sx=fx*fx*fx*(fx*(fx*6-15)+10),sz=fz*fz*fz*(fz*(fz*6-15)+10);
 float grad=mix(mix(g(x,z,fx,fz),g(x+1,z,fx-1,fz),sx),mix(g(x,z+1,fx,fz-1),g(x+1,z+1,fx-1,fz-1),sx),sz);
 float value=mix(mix(val(x,z),val(x+1,z),sx),mix(val(x,z+1),val(x+1,z+1),sx),sz);
 return clamp(.5f+1.18f*grad+.42f*value);
}
void makeTile(){
 // Match the first three channels to the statistics every shader was
 // tuned against: mean and spread of the original value-noise tile.
 static float raw[3][T*T];
 const int periods[]={5,9,17,31,59,113,211};
 const float mean[]={.5973f,.3976f,.4996f},spread[]={.1302f,.1494f,.2161f};
 for(int j=0;j<T;j++)for(int i=0;i<T;i++){
  float u=i/(float)T,v=j/(float)T;float a=0,b=0,amp=.47f;
  for(int o=0;o<7;o++){int p=periods[o];a+=periodic(u*p,v*p,p,p+80)*amp;b+=absf(periodic(u*p,v*p,p,p+313)*2-1)*amp;amp*=.56f;}
  int k=i+j*T;raw[0][k]=a;raw[1][k]=b;
  raw[2][k]=periodic(u*64,v*64,64,47)+.48f*periodic(u*89,v*89,89,48);
  tile[4*k+3]=255*rand2(i,j);
 }
 for(int c=0;c<3;c++){
  double m=0,q=0;for(int k=0;k<T*T;k++){m+=raw[c][k];q+=raw[c][k]*raw[c][k];}
  m/=T*T;float sd=__builtin_sqrtf(float(q/(T*T)-m*m));
  for(int k=0;k<T*T;k++)tile[4*k+c]=255*clamp(mean[c]+(raw[c][k]-float(m))*spread[c]/sd);
 }
}
inline float relief(float x,float z){
 float u=clamp(x*.25f+1024,0,2047.999f),v=clamp(z*.25f+1024,0,2047.999f);
 int i=(int)u,j=(int)v;auto a=H+i+j*N;return mix(mix(a[0],a[1],u-i),mix(a[N],a[N+1],u-i),v-j);}
inline float fine(float x,float z){
 float u=x*4,v=z*4;int i=fl(u),j=fl(v);u-=i;v-=j;
 auto pix=[](int a,int b){return tile[4*((a&511)+(b&511)*T)+2];};
 return mix(mix(pix(i,j),pix(i+1,j),u),mix(pix(i,j+1),pix(i+1,j+1),u),v)/255.f-.5f;}
inline float crag(float x,float z,float h,float blocks_=1);
struct Slab_{bool on=false;float x=0,z=0,c=1,s=0,W=0,L=0,top=0;};static Slab_ slab_; // the roof of the bunker, lying in the grass
static bool onSlab(float x,float z,float more=0){if(!slab_.on)return false;float X=x-slab_.x,Z=z-slab_.z;return absf(X*slab_.c+Z*slab_.s)<slab_.W+more&&absf(-X*slab_.s+Z*slab_.c)<slab_.L+more;}
inline float ground(float x,float z){float h=relief(x,z);return h+.18f*fine(x,z)+.052f*fine(x*3,z*3)+crag(x,z,h);}
inline float slopeAt(float x,float z){return len(ground(x+1,z)-ground(x-1,z),ground(x,z+1)-ground(x,z-1))*.5f;}
#include "geology.h"
#include "basin.h"
#include "hollows.h"
// Trees on the sheltered side of a spur. Audio, ground cover, the canopy
// and the terrain seen from the summit all use this field.
inline float forest(float x,float z){
 float base=fb(x,z,262)+.26f*fb(z,x,54)+.33f*bump(x-heart.x,z-heart.z,-1000,690,940,650);
 float h=relief(x,z);
 if(h<=4||h>440)return sm(.085f,.51f,base);
 float lee=.5f*(relief(x+48,z+12)+relief(x+19,z+40))-h;
 float ribbon=n(x+.38f*z,z*.42f,115,8124);
 float patch=.23f*clamp(lee*.06f,-1,1)+.14f*ribbon+.37f*tarn::stand(x,z);
 return sm(.075f,.50f,base+patch*sm(55,157,len(x-heart.x+1050,z-heart.z-805)));
}
inline float trailDistance(float x,float z){return geology::trailAt(x,z);}
// Ledges and joints on bare rock, a few metres across. common.glsl repeats
// this exactly so boots, boulders and the drawn surface meet.
// Joint-bounded blocks. Two sets of cracks cut the rock; each block sits a
// little higher or lower than its neighbours and leans its own way.
inline float blockRelief(float x,float z,float size){
 float px=(.82f*x+.57f*z)/size,pz=(.82f*z-.57f*x)/size;
 px+=1.1f*fine(x*.083f,z*.083f);pz+=1.1f*fine(z*.071f+19,x*.071f);
 float u=px-.5f,v=pz-.5f;int i=fl(u),j=fl(v);u-=i;v-=j;
 auto fr=[](float a){return a-fl(a);};
 float a=9,b=9,id=0,tx=0,tz=0;
 for(int k=0;k<4;k++){
  int X=k&1,Z=k>>1;float r=tile[4*(((i+X)&511)+((j+Z)&511)*T)+3]/255.f;
  float dx=X+.6f*(r-.5f)-u,dz=Z+.6f*(fr(r*36.29f)-.5f)-v,m=mx(absf(dx),absf(dz)*1.3f)+.18f*(absf(dx)+absf(dz));
  if(m<a){b=a;a=m;id=r;tx=dx;tz=dz;}else if(m<b)b=m;
 }
 float up=fr(id*53.58f)-.5f,lx=fr(id*23.27f)-.5f,lz=fr(id*21.66f)-.5f;
 return size*(.30f*up-.42f*(lx*tx+lz*tz)-.13f*sm(.10f,0,b-a));
}
inline float crag(float x,float z,float h,float blocks_){
 float u=clamp(x*.25f+1024,0,2047.999f),v=clamp(z*.25f+1024,0,2047.999f);
 int i=(int)u,j=(int)v;auto g=geology::geo+4*(i+j*N);
 float all=mix(mix(g[0],g[4],u-i),mix(g[4*N],g[4*N+4],u-i),v-j)/255.f;
 if(all<=0)return 0;
 float broken=sm(.06f,.40f,all)*(.35f+.65f*sm(-.16f,.14f,fine(x*.031f+5,z*.031f)))*blockRelief(x,z,1.9f)*blocks_;
 float k=mx(0,(all-.45f)/.55f);if(k<=0)return broken;
 float a=fine(x*.11f,z*.11f),b=fine(z*.23f+71,x*.23f),c=fine(x*.61f,z*.61f+37);
 float s=geology::bedding(x,h,z)/7.3f+.85f*a+.22f*b,f=s-fl(s);
 return broken+k*(3.6f*(sm(.5f,1,f)-f+.22f)+3.f*(absf(a)-.2f)+2.2f*(absf(b)-.2f)+.9f*c);
}
#include "unease.h"
#include "rockmesh.h"
#include "nooks.h"
static unsigned char*reached_=nullptr;constexpr float L0=4096; // ground that can be walked to from the lake, in squares of eight metres
struct Place{const char* name;float x,z,yaw,pitch;};
static void namePlaces();
void makeWorld(){
 draftIsland();
 makeTile();
 geology::rows(0,N,[&](int j){for(int i=0;i<N;i++)H[i+j*N]=generate(i*4-L,j*4-L);});
 // Relax the lowland and foothills. High ground keeps more of its raw
 // crags as a starting surface for the rivers.
 auto talus=(float*)geology::takePages(sizeof H),raw=(float*)geology::takePages(sizeof H);
 memcpy(raw,H,sizeof H);
 for(int pass=0;pass<17;pass++){
  geology::rows(1,N-1,[&](int j){for(int i=1;i<N-1;++i){
   int k=i+j*N;float a=H[k],delta=0;
   for(int v=0;v<4;v++){
    float d=H[k+(v==0?1:v==1?-1:v==2?N:-N)]-a;
    delta+=d-clamp(d,-1.45f,1.45f);
   }
   talus[k]=a+.204f*delta;
  }});
  geology::rows(1,N-1,[&](int j){memcpy(H+j*N+1,talus+j*N+1,(N-2)*sizeof(float));});
 }
 geology::rows(0,N,[&](int j){for(int i=0;i<N;i++){int k=i+j*N;H[k]=mix(H[k],raw[k],.55f*sm(190,420,H[k]));}});
 geology::dropPages(talus,sizeof H);geology::dropPages(raw,sizeof H);
 geology::carve();
 tarn::carve();
 hollows::carve();namePlaces();if(hasty&&!landFits)return;unease::choose();hollows::quarry();
 geology::rows(0,N,[](int j){for(int i=0;i<N;i++){
  float x=i*4-L,z=j*4-L,h=H[i+j*N];auto p=atlas+(i+j*N)*4;
  float occ=0;
  for(int s=1;s<=64;s*=4)if(i>=s&&i+s<N&&j>=s&&j+s<N){
    auto a=H+i+j*N;occ+=clamp((a[-s]+a[s]+a[-s*N]+a[s*N]-4*h)/(s*4),-1,1)*.135f;}
  p[0]=255*clamp(.8f-occ);p[1]=255*forest(x,z);p[2]=255*clamp(mn(unease::faded(x,z),h<205?gravel(x,z):trailDistance(x,z))/12);p[3]=255*clamp(.5f+.63f*fb(x,z,131)+.29f*fb(x,z,25));
 }});
}

static const Place charted[]={{"Kestrel Head",-323,1810,.68f,-.11f},{"Black Strand",-238,1300,.55f,-.02f},{"Mirror Tarn",-1350,695,-.27f,.02f},{"Juniper Wood",-1050,805,.35f,0},{"The Divide",-540,-712,2.54f,-.145f},{"West Scar",-1652,-812,2.65f,-.22f}};
static Place places[6]={charted[0],charted[1],charted[2],charted[3],charted[4],charted[5]};
// An island with its own map has to be searched for its headland, its beach
// and its wood. The tarn, the pass and the scar are found as on the others.
static void namePlaces(){
 landFits=true;
 for(int i=0;i<6;i++)places[i]=charted[i];reached_=nullptr;if(!shape.wild)return;
 if(heart.own){for(int i=2;i<6;i++){places[i].x+=heart.x;places[i].z+=i>3?fallsZ()+96:heart.z;}places[2].x=LX+heart.flip*.12f*LRX;places[2].z=LZ+.6f*LRZ;places[2].yaw*=heart.flip;}
 for(int i=0;i<6;i++)places[i].name=shape.names[i];
 float best[3]={-1e9f,-1e9f,-1e9f};RNG r{hash1(seed+90)};
 auto open=[](float x,float z,float&yaw){float sea=0,sx=0,sz=0;for(int k=0;k<16;k++)for(float d:{60.f,140.f,300.f,520.f}){float c=cos(k*PI/8),s=sin(k*PI/8);if(relief(x+d*c,z+d*s)<0){sea++;sx+=c;sz+=s;}}yaw=atan2(sx,-sz);return sea/64;};
 // Only ground that can be walked to from the tarn counts, never an islet.
 enum{G=1024};static unsigned char near_[G*G];static int todo[G*G];memset(near_,0,sizeof near_);int a=0,b=0;
 auto high=[](int k){return H[2*(k%G)+2*(k/G)*N];};const float from[][2]={{places[2].x,places[2].z},{places[3].x,places[3].z},{-800+heart.x,96+heart.z},{-640+heart.x,760+heart.z},{-560+heart.x,-300+heart.z}};
 if(heart.own){ // all that can be walked to from the shore of the tarn, on the full grid
  std::vector<unsigned char> seen(size_t(N)*N);std::vector<int> go;go.reserve(1<<20);
  auto good=[](int k){float x=k%N*4-L,z=k/N*4-L;return H[k]>waterAt(x,z)+.3f&&slopeAt(x,z)<.80f;};
  int c0=int((places[2].x+L)/4+.5f)+int((places[2].z+L)/4+.5f)*N;for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){int k=c0+i+j*N;if(good(k)){seen[k]=1;go.push_back(k);}}
  for(size_t q=0;q<go.size();q++){int k=go[q];for(int d:{1,-1,N,-N}){int m=k+d;if(m<=N||m>=N*N-N||m%N<3||m%N>N-4||seen[m]||absf(H[m]-H[k])>3.1f||!good(m))continue;seen[m]=1;go.push_back(m);}}
  int most=int(go.size());for(int k:go){int I=(k%N)>>1,J=(k/N)>>1;if(I<G&&J<G)near_[I+J*G]=1;}
  auto joins=[&](float x,float z,int r){int c=int((x+L)/8)+int((z+L)/8)*G;for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(near_[c+i+j*G])return true;return false;};
  landFits=most>400000&&hollows::found&&joins(hollows::site[0].x+hollows::mir[0]*25,hollows::site[0].z+17,7)&&joins(hollows::site[1].x,hollows::site[1].z+16,7)&&joins(hollows::site[1].x-hollows::mir[1]*52,hollows::site[1].z-146,7);
  if(!landFits&&hasty)return;
 }else for(auto&f:from){if(b>90000)break;memset(near_,0,sizeof near_);a=b=0;int k0=int((f[0]+L)/8)+int((f[1]+L)/8)*G;near_[k0]=1;todo[b++]=k0;
 while(a<b){int k=todo[a++];for(int d:{1,-1,int(G),-int(G)}){int q=k+d,i=q%G;if(q<G||q>=G*(G-1)||i<2||i>G-3||near_[q])continue;float x=i*8.f-L,z=q/G*8.f-L,h=high(q);if(h<waterAt(x,z)+.9f||absf(h-high(k))>4.4f)continue;near_[q]=1;todo[b++]=q;}}}
 reached_=near_;auto reached=[&](float x,float z){return near_[int((x+L)/8)+int((z+L)/8)*G]!=0;};
 for(float z=-3500;z<3500;z+=22)for(float x=-3500;x<3500;x+=22){float h=relief(x,z);if(!reached(x,z)||h<1||h>210||waterAt(x,z)>0)continue;float steep=len(relief(x+8,z)-relief(x-8,z),relief(x,z+8)-relief(x,z-8))/16;if(steep>.34f)continue;
  float yaw=0,jit=.05f*r.next();
  if(h>24&&h<95){float sea=open(x,z,yaw);if(sea>.32f&&sea<.8f){float v=sea+.004f*mn(h,70)-steep+jit;if(v>best[0]){best[0]=v;places[0].x=x;places[0].z=z;places[0].yaw=yaw;places[0].pitch=-.11f;}}}
  if(h>1.1f&&h<3.4f&&steep<.13f){float sea=open(x,z,yaw);int flat=0;for(int k=0;k<12;k++){float q=relief(x+55*cos(k*PI/6),z+55*sin(k*PI/6));flat+=q>.4f&&q<6;}int out=-1;float most=0; // straight out to swimming depth, without a bar in the way
   for(int k=0;k<24;k++){float c=cos(k*PI/12),s=sin(k*PI/12),fall=0;bool ok=true;for(float d=20;d<330&&ok;d+=20){float q=relief(x+d*c,z+d*s);ok=q<(d<60?h+.3f:d<130?1.2f:-1.f);fall-=mx(q,-9);}if(ok&&fall>most){most=fall;out=k;}}
   if(out>=0)yaw=atan2(cos(out*PI/12),-sin(out*PI/12));float v=sea>.2f&&out>=0?.09f*flat-2*steep+jit:-1e9f;if(v>best[1]){best[1]=v;places[1].x=x;places[1].z=z;places[1].yaw=yaw+.45f;places[1].pitch=-.02f;}}
  if(h>12&&h<170&&len(x-LX,z-LZ)>900){float k=0;for(int q=0;q<8;q++)k+=forest(x+60*cos(q*PI/4),z+60*sin(q*PI/4));k=k/8-steep+jit;if(k>best[2]){best[2]=k;places[3].x=x;places[3].z=z;places[3].yaw=r.next()*TAU;places[3].pitch=0;}}
 }
}
