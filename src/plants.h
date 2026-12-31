#pragma once
#include "walk.h"
struct Vertex{float x,y,z,nx,ny,nz,u,v;};
struct Instance{float x,y,z,s,a,b,w,ao;};
// Where the trees stand. timber.h draws them; cover.h grows grass, wild
// plants, litter and stones.
#include "boughs.h"
static Instance grove[130000];static int woods; // ao: how the tree has fared, below
enum Fate{Sapling,Pole,Prime,Giant,Dead,Snapped,Windswept};
// What has happened to a stand. Each is 0 to 1 and lies in patches.
struct Stand{float gap,old,pole;};
static Stand standAt(float x,float z,float k,float h){
 Stand s;float inside=sm(.34f,.62f,k);
 // Storms open holes the size of a few crowns. Light pours in and seedlings follow.
 s.gap=inside*sm(.36f,.56f,n(x,z,43,6201)+.42f*n(z,x,15,6202)+.14f*n(x,z,5,6203));
 // Some hollows have never burned or blown down.
 s.old=sm(.62f,.86f,k)*sm(.02f,.30f,n(x,z,170,6211)+.35f*n(z,x,60,6212))*sm(190,120,h)*(1-s.gap);
 // And where a whole gap closed at once, thin poles stand shoulder to shoulder.
 s.pole=inside*sm(.10f,.34f,n(z,x,96,6221)+.40f*n(x,z,33,6222))*(1-s.gap)*(1-s.old);
 return s;
}
inline float trunkRadius(const Instance& t){return .2f+.022f*t.s*t.w;}
inline bool blocks(const Instance& t){return t.s>=2.4f;} // anything younger bends aside
// Would a seed have found soil here? Bare faces and ledges have none, unless a
// crack or a hollow has gathered some. 0 none, 1 plenty.
static float soilAt(float x,float z){
 float macro=len(relief(x+3,z)-relief(x-3,z),relief(x,z+3)-relief(x,z-3))/6,cup=(relief(x+5,z)+relief(x-5,z)+relief(x,z+5)+relief(x,z-5))*.25f-relief(x,z);
 float bare=0;{float u=clamp(x*.25f+1024,0,2046.f),v=clamp(z*.25f+1024,0,2046.f);bare=geology::geo[4*(int(u)+int(v)*N)]/255.f;}
 return clamp(1.15f-1.25f*sm(.42f,.74f,macro)-.95f*sm(.30f,.70f,bare)+.55f*clamp(cup));
}
// How deep the foot must go so that no side of it hangs in the air.
static float seat(float x,float z,float r){float low=ground(x,z);for(int k=0;k<8;k++)low=mn(low,ground(x+r*cos(k*PI/4),z+r*sin(k*PI/4)));return low;}
// ---- Places worth finding ----------------------------------------------------
// Each is composed by hand and then finds its own best ground, so every island
// has them somewhere. Nothing marks them on the map.
struct Glade{float x,z,r;};static Glade glade[8];static int glades;
struct Laid{float x,z,s,turn;int shape;float squat;};static Laid laid[24];static int laidN; // stones that belong to them
struct Wonder{const char*name;float x,z;};static Wonder wonder[8];static int wonders;
template<class S> static bool bestSpot(S score,float step,U key,float&bx,float&bz){float best=0;RNG r{hash1(seed*31u+key)};for(float z=-3300;z<3300;z+=step)for(float x=-3300;x<3300;x+=step){float u=x+step*(r.next()-.5f),v=z+step*(r.next()-.5f);if(hollows::clear(u,v,30))continue;bool near_=false;for(int i=0;i<wonders;i++)near_|=len(wonder[i].x-u,wonder[i].z-v)<260;if(near_)continue;float s=score(u,v);if(s>best){best=s;bx=u;bz=v;}}return best>0;}
template<class A> static void compose(A put){
 glades=laidN=wonders=0;float x,z;auto flat=[](float u,float v){return len(relief(u+6,v)-relief(u-6,v),relief(u,v+6)-relief(u,v-6))/12;};
 // One old pine, bent by a lifetime of wind, where the land falls away.
 if(bestSpot([&](float u,float v){float h=relief(u,v);if(h<95||h>285||flat(u,v)>.30f||gravel(u,v)<5)return 0.f;float fall=0,most=-99;for(int k=0;k<12;k++){float a=k*TAU/12,q=relief(u+70*cos(a),v+70*sin(a));fall+=clamp((h-q)/45,-1,1);most=mx(most,q-h);}return fall-.06f*mx(0,most)+2.2f*sm(1500,300,len(u-LX,v-LZ))-1.5f*forest(u,v);},38,6401,x,z)){
  put(x,z,11.5f,1.25f,115,1.02f);glade[glades++]={x,z,42};wonder[wonders++]={"the wind-bent pine",x,z};
  laid[laidN++]={x+2.6f,z+1.4f,.72f,1.1f,6,.7f};laid[laidN++]={x-3.4f,z+2.2f,.46f,2.7f,3,.8f};}
 // Nine birches in a ring, close enough to the tarn to hear it.
 if(bestSpot([&](float u,float v){float q=basin(u,v),h=relief(u,v)-LH;if(q<.75f||q>2.2f||h<1.6f||h>9||gravel(u,v)<16)return 0.f;float s=flat(u,v);if(s>.13f)return 0.f;float shore=1e9f;for(int k=0;k<12;k++)for(float d:{18.f,30.f,46.f})if(relief(u+d*cos(k*TAU/12),v+d*sin(k*TAU/12))<LH-.1f)shore=mn(shore,d);return shore>50?0.f:2-s*7-shore*.015f;},17,6402,x,z)){
  for(int k=0;k<9;k++){float a=k*TAU/9+.17f*sin(k*5.1f),d=8.4f+.7f*sin(k*3.7f);put(x+d*cos(a),z+d*sin(a),6.8f+1.5f*sin(k*2.3f+1),.92f,k%3==1?116:105,k*2.1f);}
  glade[glades++]={x,z,17};wonder[wonders++]={"the birch ring",x,z};laid[laidN++]={x+.6f,z-.4f,.52f,.8f,1,.62f};}
 // A block the ice carried and dropped, with the birch that grew in its lee.
 if(bestSpot([&](float u,float v){float h=relief(u,v);if(h<22||h>110||forest(u,v)>.10f||gravel(u,v)<14||waterAt(u,v)>h-3)return 0.f;float s=flat(u,v);if(s>.10f)return 0.f;float open=0;for(int k=0;k<8;k++)open+=forest(u+60*cos(k*PI/4),v+60*sin(k*PI/4))<.1f;return open*.2f+1-s*6+.4f*n(u,v,300,6403);},34,6403,x,z)){
  laid[laidN++]={x,z,3.3f,.6f,3,.95f};laid[laidN++]={x+4.6f,z+2.1f,1.05f,2.2f,10,.7f};laid[laidN++]={x+3.4f,z-3.6f,.62f,4.0f,5,.8f};laid[laidN++]={x-4.4f,z+2.9f,.48f,5.1f,8,.7f};
  put(x-3.9f,z-3.1f,7.6f,1.f,116,2.4f);glade[glades++]={x,z,30};wonder[wonders++]={"the wanderer stone",x,z};}
 // Where a fire or a flood passed long ago the dead still stand, silver, in grass.
 if(bestSpot([&](float u,float v){float h=relief(u,v);if(h<14||h>150||gravel(u,v)<16)return 0.f;float s=flat(u,v);if(s>.16f)return 0.f;float round_=0;for(int k=0;k<8;k++)round_+=forest(u+46*cos(k*PI/4),v+46*sin(k*PI/4));return round_/8<.62f?0.f:round_/8+1-s*4;},26,6404,x,z)){
  RNG r{hash1(seed+6404)};for(int k=0;k<17;k++){float a=k*2.39996f,d=4.2f*__builtin_sqrtf(k+.6f);put(x+d*cos(a)+1.4f*(r.next()-.5f),z+d*sin(a)+1.4f*(r.next()-.5f),5.5f+6.5f*r.next(),.85f+.3f*r.next(),k%5==2?109:k%2?107:117,TAU*r.next());}
  glade[glades++]={x,z,22};wonder[wonders++]={"the silver glade",x,z};}
}
static void grow(){
 woods=0;static int cell_[2048*2048/4];memset(cell_,0,sizeof cell_);static int next_[130001];
 auto at=[](float x,float z){int i=int((x+4096)/8),j=int((z+4096)/8);i=i<0?0:i>1023?1023:i;j=j<0?0:j>1023?1023:j;return i+j*1024;};
 // A crown shades out what tries to grow under it, except its own seedlings.
 auto crowded=[&](float x,float z,float s,float w){float reach=(s*w*.15f+3.6f);int a=int((x+4096-reach)/8),b=int((x+4096+reach)/8),c=int((z+4096-reach)/8),d=int((z+4096+reach)/8);
  for(int j=c<0?0:c;j<=d&&j<1024;j++)for(int i=a<0?0:a;i<=b&&i<1024;i++)for(int t=cell_[i+j*1024];t;t=next_[t]){auto&o=grove[t-1];float big=mx(o.s*o.w,s*w),small=mn(o.s*o.w,s*w),room=small<3.2f?.35f+.035f*big:.115f*(big+small);if(sq(o.x-x)+sq(o.z-z)<sq(room))return true;}return false;};
 auto add=[&](float x,float z,float h,float s,float w,float fate,RNG& r){if(woods>=130000||crowded(x,z,s,w))return;{float R=.2f+.022f*s*w,y=s>=2.4f?mx(h-.10f-.55f*R-.35f,seat(x,z,R)-.04f):h-.1f;grove[woods]={x,mn(h-.1f,y),z,s,r.next()*TAU,r.next(),w,fate};}int c=at(x,z);next_[woods+1]=cell_[c];cell_[c]=++woods;};
 compose([&](float x,float z,float s,float w,int form,float turn){if(woods>=130000)return;float R=.2f+.022f*s*w,h=ground(x,z);grove[woods]={x,mn(h-.1f,seat(x,z,R)-.04f),z,s,turn,rand2(int(x*8),int(z*8),77),w,float(form)};int c=at(x,z);next_[woods+1]=cell_[c];cell_[c]=++woods;});
 auto kept=[](float x,float z){for(int i=0;i<glades;i++)if(sq(glade[i].x-x)+sq(glade[i].z-z)<sq(glade[i].r))return true;return false;};
 // Giants first, then the rest of the canopy, then whatever fits between.
 for(int wave=0;wave<3;wave++){float step=wave==0?9.5f:wave==1?5.7f:3.3f;int m=int(3677/step);
  for(int i=-m;i<m;i++)for(int j=-m;j<m;j++){
   RNG r{hash1(i*37667u+j+seed+wave*7919u)};float x=(i+r.next())*step,z=(j+r.next())*step,luck=r.next();
   if(wave==2&&luck>.62f)continue;
   float h=ground(x,z);if(kept(x,z)||hollows::clear(x,z,4)||h>425||h<waterAt(x,z)+5||gravel(x,z)<3||h>188&&gravel(x,z)<6)continue;
   float k=forest(x,z);
   // Loose stands climb the lower slopes and thin out at the tree line.
   float shelter=clamp(.5f+.025f*(relief(x+36,z+13)-h)+.29f*n(x,z,120,6122));
   float limit=289+120*shelter+25*n(z,x,85,6133),edge=sm(limit,145,h);
   float climb=.22f*sm(84,140,h)*sm(limit,limit-105,h)*sm(-.05f,.38f,n(x,z,170,6101)+.45f*n(z,x,44,6102));
   // In the open a tree stands alone only where something gave it a start: damp
   // ground by water, the lee of a rise, a hollow. Its own seedlings follow it.
   float lone=0;if(k<.06f&&climb<=0){if(luck>.03f*edge)continue;float damp=sm(1.75f,1.08f,basin(x,z)),lee=sm(1.5f,7,relief(x+18,z+6)-h),cup=sm(.5f,2.6f,(relief(x+16,z)+relief(x-16,z)+relief(x,z+16)+relief(x,z-16))*.25f-h);
    float family=sm(.30f,.62f,n(x,z,58,6151)+.35f*n(z,x,17,6152));lone=edge*(.0010f+.0075f*family*(.35f+damp+lee+cup));if(luck>lone)continue;}
   float soil=soilAt(x,z);if(r.next()>soil*1.6f)continue;
   if((shape.wild?len(x-places[0].x,z-places[0].z):len(x+345,z-1816))<59||len(x+1346,z-679)<16||coveAt(x,z,4)>0||slopeAt(x,z)>.67f)continue;
   Stand s=standAt(x,z,k,h);float thin=(1-.54f*sm(162,limit,h))*(.90f+.22f*shelter),q=r.next(),big=r.next(),exposed=sm(150,235,h)*(1-shelter)+sm(.75f,1.f,h/limit);
   // Dying is part of it: more among the old, and in the crush of the poles.
   auto fate=[&](float alive,float odds){return q<odds*.55f?float(Dead):q<odds?float(Snapped):alive;};
   if(wave==0){if(luck<.62f*s.old*edge)add(x,z,h,(14.5f+9.5f*big)*thin,.86f+.28f*r.next(),fate(Giant,.13f),r);}
   else if(wave==1){
    float open=mx(lone,mx(k*.87f*edge,climb));if(luck>open*(1-.93f*s.gap)*(1-.42f*s.old))continue;
    float size=(3.4f+big*7.4f+k*3.5f)*thin;
    if(s.gap>.4f){add(x,z,h,size*.95f,.7f+.5f*r.next(),fate(Prime,.45f),r);continue;} // survivors at the rim
    if(exposed>.45f&&h>120){add(x,z,h,mn(size,3.0f+4.2f*big),.85f+.5f*r.next(),q<.12f?float(Dead):float(Windswept),r);continue;}
    add(x,z,h,s.pole>.5f?size*(.62f+.25f*big):size,(.68f+r.next()*.58f)*(1-.30f*s.pole),fate(s.pole>.5f?Pole:Prime,s.pole>.5f?.075f:.030f),r);
   }else{
    float pole=.30f*s.pole,young=.46f*s.gap*sm(-.35f,.35f,n(x,z,9,6231)),under=.035f*k*(1-s.pole)+.05f*sm(.10f,.30f,k)*sm(.62f,.35f,k);
    if(luck<pole*edge)add(x,z,h,(4.6f+4.2f*big)*thin,.44f+.20f*r.next(),fate(Pole,.13f),r);
    else if(luck<(pole+young)*edge)add(x,z,h,.55f+3.4f*big*big*(.5f+.5f*s.gap),.95f+.4f*r.next(),Sapling,r);
    else if(luck<(pole+young+under)*edge)add(x,z,h,.5f+1.9f*big*big,1.f+.4f*r.next(),Sapling,r);
   }
  }}
}
