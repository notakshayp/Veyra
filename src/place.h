#pragma once
// Included by sound.h. The sound of the place itself: where things are around
// the head and how the land answers. The game thread
// surveys the terrain and publishes numbers. The audio thread owns all state,
// never allocates and never waits.
namespace place {
// ---- A point source heard by two ears -----------------------------------
// Woodworth delay between the ears, a small level difference, and a one-pole
// shadow that dulls the far ear. Sources behind lose a little edge in both.
struct Spatial {
 float line[64],dl,dr,gl,gr,kl,kr,l,r,step[6];int w;bool set;
 void aim(float side,float front,float gain,int n){
  float m=len(side,front),focus=mn(1,m),s=m>.0001f?side/m:0,f=m>.0001f?front/m:1;
  s*=focus;float lateral=atan2(s,__builtin_sqrtf(mx(0,1-s*s)))+s,back=focus*mx(0,-f);
  float shade=1-.34f*back;
  float goal[6]={18+6.1f*lateral,18-6.1f*lateral,gain*(1-.30f*s),gain*(1+.30f*s),
                 shade*(s>0?1-.80f*s*(1.6f-.6f*s):1),shade*(s<0?1+.80f*s*(1.6f+.6f*s):1)};
  float* now[6]={&dl,&dr,&gl,&gr,&kl,&kr};
  for(int i=0;i<6;i++){if(!set)*now[i]=goal[i];step[i]=(goal[i]-*now[i])/n;}
  set=true;
 }
 float tap(float d)const{int i=int(d);float f=d-i;return line[(w-i)&63]*(1-f)+line[(w-i-1)&63]*f;}
 void add(float x,float& L,float& R){
  w=(w+1)&63;line[w]=x;
  dl+=step[0];dr+=step[1];gl+=step[2];gr+=step[3];kl+=step[4];kr+=step[5];
  l+=kl*(gl*tap(dl)-l);r+=kr*(gr*tap(dr)-r);L+=l;R+=r;
 }
};
// ---- What the game thread publishes ---------------------------------------
enum Field { Wet, Decay, Dull, Pre, Echo0, Submerged=Echo0+12, Fields };
constexpr int echoes=3;
static int slots[64];
static void put(int i,float v){__atomic_store_n(slots+i,int(v*65536),__ATOMIC_RELAXED);}
static float get(int i){return __atomic_load_n(slots+i,__ATOMIC_RELAXED)*(1.f/65536);}
static float send[4096]; // dry close sounds, filled earlier in the same callback

// ---- The land's reply --------------------------------------------------------
struct Smear { // all-pass diffuser
 float z[768];int i;
 float run(float x,int d,float g){float y=z[(i-d+768)%768],v=x+g*y;z[i]=v;if(++i==768)i=0;return y-g*v;}
};
struct Room {
 // Eight slowly breathing delays with mutually prime lengths. The unitary
 // feedback matrix keeps the tail dense, so no pitch or flutter stands out.
 static constexpr int lines=8,size=8192;
 float buf[lines][size],damp[lines],gain[lines],lfo,wet,dull,low;int w;
 Smear in[4];
 void shape(float t60){static const int d[]={1433,1759,2039,2423,2801,3253,3761,4339};
  for(int i=0;i<lines;i++)gain[i]=exp(-6.9078*d[i]/(48000.*mx(.12f,t60)));}
 float diffuse(float x){x=in[0].run(x,149,.64f);x=in[1].run(x,227,.62f);x=in[2].run(x,389,.6f);return in[3].run(x,563,.57f);}
 void run(float x,float& L,float& R){
  static const int d[]={1433,1759,2039,2423,2801,3253,3761,4339};
  float y[lines],sum=0;
  lfo+=.23f/48000;if(lfo>=1)lfo-=1;
  for(int i=0;i<lines;i++){
   float p=d[i];
   if(i<4){float q=lfo+i*.25f;q-=int(q);p+=7*(q<.5f?4*q-1:3-4*q);}
   int k=int(p);float f=p-k;
   float s=buf[i][(w-k)&(size-1)]*(1-f)+buf[i][(w-k-1)&(size-1)]*f;
   damp[i]+=dull*(s-damp[i]);y[i]=damp[i]*gain[i];sum+=y[i];
  }
  sum*=2.f/lines;
  for(int i=0;i<lines;i++)buf[i][w]=(i&1?-x:x)*.35f+y[i]-sum;
  w=(w+1)&(size-1);
  L+=wet*(y[0]-y[2]+y[4]-y[6]);R+=wet*(y[1]-y[3]+y[5]-y[7]);
 }
};
struct Cliff { // one distant face: late, dull and off to its own side
 float cur,next,fade,gain,a,b,k;Spatial ear;
};
#include "echoes.h"
struct Land {
 static constexpr int reach=1<<18;
 float past[reach];int w;Room room;Cliff cliff[echoes];
 float pre,g,under,m1[2],m2[2];
 void render(short* out,int n){
  n=n<4096?n:4096;if(n<1)return;
  float G=soundscape::engine.c[soundscape::Gain],dg=(G-g)/n;
  // Reverb controls glide over about a third of a second.
  float ease=mn(1,n/16000.f);
  room.wet=mix(room.wet,get(Wet),ease);room.dull=mix(room.dull,mx(.05f,get(Dull)),ease);
  room.shape(mx(.2f,get(Decay)));
  float preGoal=clamp(get(Pre),.004f,.4f)*48000,preStep=(preGoal-pre)*ease*.2f/n;
  if(!pre){pre=preGoal;preStep=0;}
  for(int e=0;e<echoes;e++){
   Cliff&c=cliff[e];float d=get(Echo0+4*e)*48000;
   // A new face fades in at its own distance. Sliding a delay would bend pitch.
   if(!c.cur)c.cur=c.next=mx(480,d);
   if(c.fade<=0&&absf(d-c.cur)>.02f*c.cur&&d>400){c.next=d;c.fade=1;}
   c.gain=mix(c.gain,get(Echo0+4*e+1),ease);c.k=.30f/(1+c.cur/34000);
   c.ear.aim(get(Echo0+4*e+2),get(Echo0+4*e+3),1,n);
  }
  static float caveL[4096],caveR[4096];memset(caveL,0,n*sizeof(float));memset(caveR,0,n*sizeof(float));hollow.render(caveL,caveR,send,n);
  float wetDown=get(Submerged),du=(wetDown-under)*mn(1,n/3800.f)/n;
  for(int i=0;i<n;i++){
   g+=dg;pre+=preStep;under+=du;
   float L=0,R=0,dry=send[i];send[i]=0;
   past[w]=room.diffuse(dry);
   int k=int(pre);float f=pre-k;
   room.run(past[(w-k)&(reach-1)]*(1-f)+past[(w-k-1)&(reach-1)]*f,L,R);
   for(auto&c:cliff){
    float s=past[(w-int(c.cur))&(reach-1)];
    if(c.fade>0){c.fade-=1.f/19200;float q=clamp(1-c.fade);q=q*q*(3-2*q);
     s=s*(1-q)+past[(w-int(c.next))&(reach-1)]*q;if(c.fade<=0)c.cur=c.next;}
    c.a+=c.k*(s*c.gain-c.a);c.b+=c.k*(c.a-c.b);c.ear.add(c.b,L,R);
   }
   w=(w+1)&(reach-1);
   L+=caveL[i];R+=caveR[i];
   float x[2]={out[2*i]/32767.f+L*g,out[2*i+1]/32767.f+R*g};
   for(int j=0;j<2;j++){
    // Under water only the low rumble reaches the ears.
    m1[j]+=.052f*(x[j]-m1[j]);m2[j]+=.052f*(m1[j]-m2[j]);
    float y=under>.0005f?mix(x[j],m2[j]*1.12f,clamp(under)):x[j];
    if(L!=0||R!=0||under>.0005f)out[2*i+j]=soundscape::engine.quantize(y);
   }
  }
  g=G;
 }
};
static Land land;
// ---- Game thread -------------------------------------------------------------
struct Survey {
 static constexpr int rays=16;
 float horizon[rays],wall[rays],face[rays];int step,ready;
 float enclosure,mean;
 struct Reflector{float delay,gain,x,z;} echo[echoes];
 void ray(){
  auto&p=player;int i=step;float a=i*TAU/rays+.13f,c=cos(a),s=sin(a);
  float ear=mx(relief(p.x,p.z),waterAt(p.x,p.z))+1.6f,top=-1,prev=ear,last=0;
  horizon[i]=0;wall[i]=0;face[i]=0;
  for(float d=13;d<1250;d*=1.17f){
   float x=p.x+c*d,z=p.z+s*d;if(absf(x)>4000||absf(z)>4000)break;
   float h=mx(relief(x,z),waterAt(x,z)),ang=(h-ear)/d,steep=(h-prev)/(d-last);
   if(ang>top)top=ang;
   // Only a steep face that stands clear above the ground between answers.
   float q=clamp(steep*1.15f-.45f)*clamp((ang-.05f)*3.2f);
   if(q>face[i]&&d>45){face[i]=q;wall[i]=d;}
   prev=h;last=d;
  }
  horizon[i]=clamp(top*1.9f);
  if(++step<rays)return;
  step=0;ready=1;
  float e=0,m=0,q=0;
  for(int k=0;k<rays;k++){e+=horizon[k];float v=horizon[k]*(.2f+face[k]);m+=v*(wall[k]>0?wall[k]:320);q+=v;}
  enclosure=e/rays;mean=q>.01f?m/q:300;
  // Three clearest faces, kept at least 70 ms and one spoke apart.
  bool used[rays]={};
  for(auto&o:echo){
   int best=-1;float bs=.03f;
   for(int k=0;k<rays;k++)if(!used[k]){float v=face[k]/(1+wall[k]/210);if(v>bs){bs=v;best=k;}}
   if(best<0){o.gain=0;continue;}
   used[best]=used[(best+1)%rays]=used[(best+rays-1)%rays]=true;
   for(int k=0;k<rays;k++)if(absf(wall[k]-wall[best])<12)used[k]=true;
   float b=best*TAU/rays+.13f;o={2*wall[best]/343,mn(.34f,.62f*bs),cos(b),sin(b)};
  }
 }
};
static Survey survey;
static float gustAt(float x,float z){
 // The same travelling front that bends the grass in the vertex shader.
 float w=player.wind,wave=x*.37f+z*.14f-elapsed*(.86f+1.26f*w);
 return clamp(.63f+.23f*sin(wave+1.36f*sin(.19f*z+elapsed*.24f))+.14f*sin(.84f*x-.32f*z-elapsed*3.21f));
}
static void sync(float dt,bool paused,float tree,float sea,float above,float y){
 auto&p=player;static float px=1e9f,pz;
 bool jumped=len(p.x-px,p.z-pz)>40;px=p.x;pz=p.z;
 if(jumped||!survey.ready){survey.step=0;for(int i=0;i<Survey::rays;i++)survey.ray();}
 else survey.ray();
 float e=survey.enclosure,wood=tree;
 // Moor: almost nothing. Wood: short and soft. Bowl: long, late and dark.
 float bowl=sm(.10f,.52f,e);
 put(Wet,(.02f+.36f*bowl)*(1-.45f*wood)+.19f*wood);
 put(Decay,mix(.42f+2.35f*bowl,.62f+.5f*bowl,.8f*wood));
 put(Dull,mix(.40f-.17f*bowl,.27f,wood));
 put(Pre,mix(mn(.30f,survey.mean/343*(.35f+.65f*bowl)),.014f,.85f*wood));
 float c=cos(p.yaw),s=sin(p.yaw);
 for(int i=0;i<echoes;i++){auto&o=survey.echo[i];
  put(Echo0+4*i,o.delay);put(Echo0+4*i+1,o.gain*(1-.75f*wood)*(1-.5f*p.rain));
  put(Echo0+4*i+2,o.x*c+o.z*s);put(Echo0+4*i+3,o.x*s-o.z*c);}
 listen();
 // Whatever takes the eyes under takes the ears too.
 put(Submerged,sm(.02f,.20f,waterAt(p.x,p.z)-eyeHeight));
}
}
