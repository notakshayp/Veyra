#pragma once
#include "sound.h"

// 48 kHz, interleaved stereo output. All file IO happens before starting
// audio. The callback only reads the sample bank and its own mixer state.
namespace fieldaudio {
struct Pair {
 float l,r;
 Pair operator+(Pair b)const{return {l+b.l,r+b.r};}
 Pair operator*(float x)const{return {l*x,r*x};}
 Pair pan(float b)const{return {l*(1-b),r*(1+b)};}
};
static short bank[16000000]; // 15,393,200 samples across the nine PCM recordings
static int used;
struct Tape {
 const short* data;
 int frames,channels,rate;
 bool read(const char* folder,const char* file){
  // These are packed PCM WAV assets, with a standard 44-byte header.
  // Leave the synthesizer running for a missing or mismatched file.
  static char path[4096];if(!folder)return false;
  auto base=strlen(folder),name=strlen(file);
  if(base+name+2>sizeof path)return false;
  memcpy(path,folder,base);path[base]='/';memcpy(path+base+1,file,name+1);
  auto f=fopen(path,"rb");if(!f)return false;
  unsigned char h[44]={};
  auto word=[&](int i)->unsigned{return h[i]+(unsigned(h[i+1])<<8);};
  auto dword=[&](int i)->unsigned{return word(i)+(word(i+2)<<16);};
  bool valid=fread(h,1,44,f)==44&&dword(0)==0x46464952&&dword(8)==0x45564157
   &&dword(12)==0x20746d66&&dword(16)==16&&word(20)==1&&word(34)==16&&dword(36)==0x61746164;
  unsigned ch=word(22),hz=dword(24),bytes=dword(40);
  valid=valid&&(ch==1||ch==2)&&hz>=16000&&hz<=48000&&bytes%(2*ch)==0
   &&bytes>=2*ch*hz*3&&bytes<=sizeof bank-2u*used;
  if(valid)valid=fread(bank+used,1,bytes,f)==bytes;
  fclose(f);if(!valid)return false;
  data=bank+used;used+=bytes/2;channels=ch;rate=hz;frames=bytes/(2*ch);
  return true;
 }
 Pair sample(double p)const{
  int i=(int)p;float f=float(p-i);const short* a=data+i*channels;
  float l=mix(a[0],a[channels],f),r=channels==1?l:mix(a[1],a[3],f);
  return {l/32768.f,r/32768.f};
 }
};
static Tape tape[9];
struct Head {
 Tape* clip;
 double cursor,other,step;
 float fadeStart,invLength;
 RNG rng;
 void prepare(){
  float n=clip->frames-8;
  // Different endpoints and overlap lengths on every circuit. Keep some
  // of the original recording playing during every transition.
  float end=n*(.86f+.13f*rng.next());
  float overlap=n*(.083f+.113f*rng.next());
  fadeStart=end-overlap;invLength=1.f/overlap;
  other=2.+n*.23f*rng.next();
 }
 void start(Tape& t,U s,float rate,float offset){
  clip=&t;rng.v=s;
  if(!t.frames)return;
  cursor=t.frames*offset;step=t.rate*double(rate)/48000.;prepare();
 }
 Pair next(){
  if(!clip||!clip->frames)return {};
  Pair a=clip->sample(cursor);
  if(cursor>=fadeStart){
   float x=sat01(float(cursor-fadeStart)*invLength);
   x=x*x*(3-2*x);
   Pair b=clip->sample(other);
   // Equal-power fade for uncorrelated noise. The edge derivatives
   // vanish, which also avoids gain clicks on short rain crossfades.
   float norm=1.f/__builtin_sqrtf(x*x+(1-x)*(1-x));
   a=(a*(1-x)+b*x)*norm;
   other+=step;
   if(x>=1){cursor=other;prepare();return a;}
  }
  cursor+=step;return a;
 }
 static float sat01(float x){return x<0?0:x>1?1:x;}
};
// Isolate the small breaking curls from the lake tape for movement in
// either type of water. Offsets refer to the packaged 43-second take.
// The attack and tail overlap naturally on quick alternating contacts.
struct Wash {
 double cursor,rate;
 float age,duration,level,side;
 Pair rumble;
 void begin(RNG &rng,int index,float motion,float pan,bool stroke){
  static const float onset[]={3.75f,16.34f,18.24f,20.93f,24.1f,27.57f,29.25f,30.38f,31.91f,33.44f};
  auto &t=tape[1];
  cursor=(onset[index]+.15f*rng.next())*t.rate;
  rate=(.91f+.22f*rng.next())*t.rate/48000.;
  rumble={};
  age=0;duration=(stroke?.85f:.56f)*(.87f+.26f*rng.next());
  level=(stroke?.4f:.56f)*(.82f+.36f*rng.next())*clamp(motion*1.55f)*(1+.16f*motion);
  side=pan*(.18f+.11f*rng.next());
 }
 Pair next(){
  auto &t=tape[1];
  if(age>=duration||cursor+2>=t.frames)return {};
  float t0=age/duration;
  float env=soundscape::pulse(t0,0,.21f,1);
  Pair raw=t.sample(cursor);
  // Broad low-frequency surges belong to the lake itself, not a boot.
  rumble=rumble*.953f+raw*.047f;
  Pair p=(raw+rumble*(-.96f)).pan(side)*(env*level);
  age+=1.f/48000;cursor+=rate;
  return p;
 }
};
// Sparse, world-anchored bird phrases. The two populations use independent
// clocks and avoid the last cut. A gunshot scatters them for several seconds.
struct Flock {
 place::Spatial location;
 double pos,end,step;
 float wait,level,angle,fade;
 int last=-1;
 void plan(Tape& t,bool sea,float amount,float s,float c,int frames,RNG& rng){
  if(!t.frames)return;
  wait-=frames/48000.f;
  if(foley::mission.load()&&foley::duck.load()<.82f)wait=mx(wait,sea?10.f:6.f);
  if(wait<=0&&amount>.065f&&pos>=end){
   struct Cut{float start,end,gain;};
   static constexpr Cut gull[]={{.05f,1.8f,3.1f},{7.8f,9.48f,.29f},{10.5f,11.98f,.32f},{12.75f,14.54f,.24f}};
   static constexpr Cut song[]={{2.42f,4.95f,.69f},{5.63f,6.94f,.48f},{7.56f,9.5f,.58f},{9.61f,12.26f,1.23f},{12.85f,15.28f,.36f},{15.32f,17.94f,.28f}};
   int count=sea?4:6,k=int(rng.next()*count)%count;
   if(k==last)k=(k+1+int(rng.next()*(count-1))%(count-1))%count;
   last=k;auto cut=sea?gull[k]:song[k];
   float pan=angle;
   angle=TAU*rng.next();if(absf(pan-angle)<.75f)angle+=1.6f;
   level=cut.gain*(.62f+.48f*rng.next());
   pos=cut.start*t.rate;end=mn(float(t.frames-2),cut.end*t.rate);
   step=(.86f+.28f*rng.next())*t.rate/48000.;fade=0;
   wait=sea?9+19*rng.next():4+10*rng.next();
  }
  float ca=cos(angle),sa=sin(angle);
  location.aim(ca*c+sa*s,ca*s-sa*c,1,frames);
 }
 void mixIn(Tape& t,Pair& out,float amount){
  float value=0;
  if(pos<end){
   fade=mn(1,fade+.001f);
   value=t.sample(pos).l*level*amount*fade*clamp(float(end-pos)*.001f);
   pos+=step;
  }
  location.add(value,out.l,out.r);
 }
};
struct Mixer {
 Head brook,pine,insects;
 place::Spatial creek;
 Flock landBirds,seaBirds;
 RNG birds;
 float quiet=1;
 Head beach,offshore,shore,shower,canopy,air,needles[4];
 place::Spatial seaL,seaR,swell,lapL,lapR,wood[4];
 Pair smooth1,smooth2,windLow,windBody,rainBody;float hush[4],sough[4],soft[4];
 Wash wakes[4];
 RNG random;
 float nextStroke;
 int side,lastTake,voice;
 float prev[soundscape::NumControls];
 void start(){
  birds.v=hash1(seed+49173);
  landBirds.wait=1.7f+birds.next()*2;seaBirds.wait=3.7f+birds.next()*3;
  brook.start(tape[4],275517,.975f,.24f);
  pine.start(tape[5],82031,1.f,.08f);
  insects.start(tape[8],73217,1.012f,.14f);
  random.v=hash1(seed+19951);side=1;lastTake=-1;
  beach.start(tape[0],347821,1.f,.037f);
  offshore.start(tape[0],87427,.792f,.486f);
  shore.start(tape[1],720169,.931f,.17f);
  shower.start(tape[2],992041,1.019f,.023f);
  canopy.start(tape[2],173507,.866f,.48f);
  air.start(tape[3],84531,.971f,.067f);
  for(int k=0;k<4;k++)needles[k].start(tape[3],5119u*k+3301,.80f+.085f*k,.11f+.22f*k);
 }
 void add(short* dst,int n){
  using namespace soundscape;
  // sound() just updated engine.c from the atomic mailbox on this
  // same audio thread. Interpolate between blocks for click-free turns.
  float delta[NumControls];
  for(int k=0;k<NumControls;k++)delta[k]=(engine.c[k]-prev[k])/n;
  // Place the shoreline round the head. The two channels of the recording
  // stand apart by the width of water in view, nearest stretch between them.
  const float* c=engine.c;
  float side=c[Bearing],front=c[Front],m=len(side,front);
  front+=mx(0,.35f-m);m=mx(.001f,len(side,front));side/=m;front/=m;
  creek.aim(c[BrookPan],c[BrookFront],1,n);
  float birdLevel=foley::mission.load()?foley::hushed.load():1;
  if(foley::mission.load()&&foley::duck.load()<.82f)birdLevel=0;
  landBirds.plan(tape[6],false,c[DayBird]*birdLevel,c[HeadS],c[HeadC],n,birds);
  seaBirds.plan(tape[7],true,c[SeaBird]*birdLevel,c[HeadS],c[HeadC],n,birds);
  float spread=.38f+.92f*clamp(c[Width]);
  auto stand=[&](place::Spatial& s,float turn){float a=cos(turn),b=sin(turn);s.aim(side*a+front*b,front*a-side*b,1,n);};
  stand(seaL,-spread);stand(seaR,spread);stand(lapL,-spread*1.1f);stand(lapR,spread*1.1f);stand(swell,0);
  for(int k=0;k<4;k++){float a=.4f+k*PI*.5f,x=cos(a),z=sin(a);wood[k].aim(x*c[HeadC]+z*c[HeadS],x*c[HeadS]-z*c[HeadC],1,n);}
  for(int j=0;j<n;j++){
   for(int k=0;k<NumControls;k++)prev[k]+=delta[k];
   float g=prev[Gain],w=clamp(prev[Air]);
   Pair near=beach.next(),far=offshore.next(),lake=shore.next();
   Pair rainL=shower.next(),rainR=canopy.next(),wind=air.next();
   // Low-pass a second section of the same shore at a slower rate.
   // Its independent swells stay present at the cliff as spray fades.
   float k=.118f+.073f*prev[Shore];
   smooth1=smooth1*(1-k)+far*k;
   smooth2=smooth2*(1-k)+smooth1*k;
   float drive=.74f+.34f*w;
   Pair sea={};
   seaL.add(near.l*.74f*prev[Shore]*drive,sea.l,sea.r);seaR.add(near.r*.74f*prev[Shore]*drive,sea.l,sea.r);
   // The offshore swell stays wide. Part of it leans towards the open water.
   sea=sea+smooth2*(.34f*prev[Surf]*drive);
   swell.add((smooth2.l+smooth2.r)*.33f*prev[Surf]*drive,sea.l,sea.r);
   // Breakers belong at the beach. Reduce this close layer when afloat.
   Pair edge={};lapL.add(lake.l*.39f*prev[Tarn],edge.l,edge.r);lapR.add(lake.r*.39f*prev[Tarn],edge.l,edge.r);
   Pair water=sea*(1-.34f*prev[Swim])+edge;
   if(fieldMask&2){
    float motion=prev[WaterMotion];
    bool stride=j==bootOnset&&prev[Wading]>.08f;
    bool stroke=prev[Swim]>.55f;
    nextStroke-=motion/48000;
    if(motion>.1f&&(stride||(stroke&&nextStroke<0))){
     int take=int(10*random.next());
     if(take==lastTake)take=(take+1)%10;
     lastTake=take;
     side=stride?(engine.lastFoot&1?-1:1):-side;
     wakes[voice].begin(random,take,motion,float(side),stroke);
     voice=(voice+1)&3;
     nextStroke=.92f+.34f*random.next();
    }
    for(auto &wave:wakes){Pair s=wave.next();water=water+s;if(j<4096)place::send[j]+=.35f*(s.l+s.r);}
   }
   // Rain was recorded in mono. Offset two timebases across the ears
   // so the diffuse bed surrounds the listener through long storms.
   Pair showerPair={.94f*rainL.l+.33f*rainR.l,.33f*rainL.r+.94f*rainR.r};
   // What the rain lands on: duller through a canopy, bright on open water,
   // crisp on stone. Split near 2 kHz and rebalance the two halves.
   rainBody=rainBody*.75f+showerPair*.25f;
   float wetness=clamp(prev[Tarn]*.7f+prev[Wading]),canopied=clamp(prev[Trees]);
   Pair crisp=showerPair+rainBody*(-1);
   Pair falling=rainBody*(1+.14f*canopied-.18f*wetness)+crisp*(1-.50f*canopied+.20f*wetness+.12f*prev[Rock]);
   Pair weather=falling*(.69f*prev[Rain]*(1-.16f*canopied));
   // The grass microphone was among the stems. At ear height much of
   // the near-field treble recedes. Bring it back gently in tall stands.
   float close=clamp(prev[Stems]+.18f*prev[Trees]);
   float windK=(.104f+.074f*close+.057f*w)*(1-.24f*prev[High]);
   float gusting=.62f+.60f*prev[Gust];
   windLow=windLow*(1-windK)+wind*windK;
   windBody=windBody*(1-windK)+windLow*windK;
   Pair breeze=windBody*.91f+windLow*.21f+wind*(.04f+.05f*close);
   weather=weather+breeze.pan(.21f*prev[WindPan])*(.46f*w*gusting*(1+.30f*prev[High])*(1-.20f*canopied)*(.79f+.21f*close+.26f*prev[Grass]));
   for(int k=0;k<4;k++){
    float amount=prev[Wood0+k];if(amount<.002f)continue;
    Pair s=needles[k].next();float x=s.l+s.r;
    hush[k]+=.034f*(x-hush[k]);float dull=.085f+.075f*amount;
    sough[k]+=dull*(x-hush[k]-sough[k]);soft[k]+=dull*(sough[k]-soft[k]);
    wood[k].add(soft[k]*(.30f*w*amount),weather.l,weather.r);
   }
   float rush=brook.next().l*prev[Brook];
   creek.add(.87f*rush,water.l,water.r);
   float canopyWind=(.057f+.22f*w+.15f*canopied)*gusting*prev[Outside];
   weather=weather+pine.next().pan(.31f*prev[WindPan])*canopyWind;
   weather=weather+insects.next().pan(-.28f*prev[WindPan])*(.14f*prev[NightField]);
   quiet+=(birdLevel-quiet)*.0012f;
   landBirds.mixIn(tape[6],weather,prev[DayBird]*quiet);
   seaBirds.mixIn(tape[7],weather,prev[SeaBird]*quiet);
   if(g<.000015f)continue;
   Pair sum=(water+weather)*g;
   dst[2*j]=engine.quantize(dst[2*j]/32767.f+sum.l);
   dst[2*j+1]=engine.quantize(dst[2*j+1]/32767.f+sum.r);
  }
  for(int k=0;k<NumControls;k++)prev[k]=engine.c[k];
 }
};
static Mixer mixer;
}
static void loadField(const char* folder){
 using namespace fieldaudio;
 const char* files[]={"ocean.wav","lake.wav","rain.wav","wind.wav","brook.wav","pines.wav","birds.wav","gulls.wav","night.wav"};
 soundscape::fieldMask=0;used=0;
 for(int k=0;k<9;k++){
  tape[k]={};
  if(tape[k].read(folder,files[k]))soundscape::fieldMask|=1u<<k;
 }
 mixer={};mixer.start();
}
static void fieldMix(short* dst,int frames){
 if(soundscape::fieldMask&&frames>0)fieldaudio::mixer.add(dst,frames);
}
