#pragma once
#include "walk.h"

// Veyra | 48 kHz stereo. Each voice is generated at the sample rate, never
// restarted when the weather changes. The callback owns all synthesis state.
namespace soundscape {
enum Control { Gain, Air, Trees, Grass, Surf, Shore, Tarn, Bearing, Rain,
               Wading, Grit, Rock, Speed, Damp, WindPan, Stems, Swim, WaterMotion,
               Front, Width, High, HeadS, HeadC, Gust, Wood0, Wood1, Wood2, Wood3, Fall, FallPan, InRock, Brook, BrookPan, BrookFront, DayBird, SeaBird, Outside, NightField, NumControls };
static int mailbox[NumControls], latestStep;
// Optional recording stems. Set before starting the device, then read-only.
// Keep physical close-up cues but thin out layers already in the recordings.
static bool hasBoots;
static int bootOnset; // Offset within the just-rendered audio block, or -1.
static unsigned fieldMask; // 1 ocean, 2 lake, 4 rain, 8 wind, 16 brook, 32 canopy, 64 birds, 128 gulls, 256 insects
inline float overlay(unsigned bit){return (fieldMask&bit)?.2f:1.f;}
// Synthetic droplets and pebble ticks only stand in for a missing
// recording. Over real water or rain they read as a dripping tap.
inline float plinks(unsigned bit){return (fieldMask&bit)?0.f:1.f;}
static void publish(int which,float f){
 __atomic_store_n(&mailbox[which],(int)(65536.f*f),__ATOMIC_RELAXED);
}
struct Coast {
 float sea,nearby,lake,dirX,dirZ,width,age,prevX,prevZ;bool valid;
 void survey(float x,float z,float h){
  // Weight the visible water directions by distance, including vertical
  // separation. A high sea cliff should hear the distant swell, not spray.
  prevX=x;prevZ=z;age=0;valid=true;
  float dx=0,dz=0,ocean=0,foam=0,lap=0;
  for(int i=0;i<28;i++){
   float angle=i*(TAU/28),a=cos(angle),b=sin(angle);
   for(float d=.75f;d<500;d=d*1.34f+.7f){
    float u=x+d*a,v=z+d*b,w=waterAt(u,v),sample=relief(u,v);
    if(sample>h+4+d*.18f)break; // rocky ridges screen distal breakers
    if(sample>w-.07f)continue;
    float range=len(d,h-w);
    float atten=w>0?1.f/(1.f+sq(range/29)):1.f/(1.f+sq(range/141));
    if(w>0)lap+=atten;
    else {ocean+=atten;foam+=1.f/(1.f+sq(range/26));}
    dx+=a*atten;dz+=b*atten;
    break;
   }
  }
  sea=clamp(ocean/12);nearby=clamp(foam/11);lake=clamp(lap/12);
  // How much of the horizon the water fills: a gap in the land or all round.
  width=1-clamp(len(dx,dz)/mx(.05f,ocean+lap));
  float den=mx(4,ocean+lap);dirX=dx/den;dirZ=dz/den;
 }
};
static Coast coast;
// Measure the two authored creek beds in world space. Include height so
// the cave below a river doesn't sound like the bank above it.
struct Stream {
 float x=0,z=0,gain=0;
 void survey(float px,float py,float pz){
  auto origin=hollows::site[0];gain=x=z=0;
  float u=px-origin.x,t=origin.z-pz;
  if(absf(u)>200||absf(t)>340)return;
  for(auto &course:hollows::creek)for(auto &node:course){
   float dx=node.u-u,dz=t-node.t,r=len(dx,dz);
   float d=len(mx(0,r-node.w),py-origin.base-node.y);
   float weight=sm(44,3,d)/(1+sq(d/15));
   if(weight>gain){gain=weight;float span=mx(r,2.f);x=dx/span;z=dz/span;}
  }
 }
};
static Stream streamBed;
struct Band {
 float lo,bp;
 // Stable state-variable bandpass. Pole frequency k = 2sin(pi*f/48000).
 float tick(float v,float k,float damping) {
  lo+=k*bp;bp+=k*(v-lo-damping*bp);return bp;
 }
};
struct Noise {
 U x;
 float u(){x^=x<<13;x^=x>>17;x^=x<<5;return (x>>8)*(1.f/16777216.f);}
 float bipolar(){return 2*u()-1;}
};
struct Drift {
 float a,b,t,rate;
 float tick(Noise& rng,float speed){
  if(t>=1||!rate){t=0;rate=speed*(.69f+.61f*rng.u());a=b;b=rng.bipolar();}
  t+=rate;return mix(a,b,t*t*(3-2*t));
 }
};
// Every gust, breaker and wavelet has an onset, a spreading front and a
// quiet interval. No constant noise floor or sampled loops.
inline float pulse(float t,float begin,float peak,float end){
 return sm(begin,peak,t)*sm(end,peak,t);
}
struct Event {
 float age,duration,pause,power,bias;
 void tick(Noise& r,float width,float gap){
  if(!duration||age>duration+pause){
   duration=width*(.78f+.48f*r.u());pause=gap*(.22f+1.45f*r.u());
   age=0;power=.42f+.67f*r.u();bias=r.bipolar();
  }
  age+=64.f/48000;
 }
 float time()const{return age/duration;}
};
// A fixed-size bank of transient resonances. Each colliding particle has
// two inharmonic modes. Water bubbles chirp slightly upwards as they shed
// energy. Soil and shingle instead stop quickly under contact pressure.
struct Particle {
 float u,v,k,loss,rise,attack,a,b,k2,l2,gain;
 int n;
 void start(float freq,float damping,float amp,float ratio,bool water){
  k=freq;loss=damping;rise=water?.00037f:0;
  k2=mn(.827f,k*ratio);l2=mn(.49f,1.63f*loss);
  u=a=attack=0;v=amp;b=amp*(water?.28f:.62f);gain=water?.24f:.43f;
  n=(int)mn(1900,11/(k*loss));
 }
 float emit(){
  if(n<=0)return 0;
  if(n<20){v*=.79f;u*=.79f;}
  --n;
  u+=k*v;v-=k*(u+loss*v);
  a+=k2*b;b-=k2*(a+l2*b);
  k=mn(.8f,k*(1+rise));
  attack+=gain*(1-attack);
  return attack*(u+a);
 }
};
struct Grains {
 Particle notes[18];int count;
 void add(Noise& r,float pitch,float damp,float amp,bool water=false){
  if(count==18||amp<.00002f)return;
  notes[count++].start(pitch,damp,amp,1.48f+r.u()*.97f,water);
 }
 void bubble(Noise& r,float level,float size){
  // Minnaert-style inverse radius response, mapped to sample-rate radians.
  // Smaller trapped pockets radiate a higher, shorter plink.
  float radius=size*(.57f+2.4f*sq(r.u()));
  float pitch=clamp(.427f/radius,.032f,.525f);
  add(r,pitch,.078f+.195f*r.u(),level*(.21f+.79f*sq(r.u())),true);
 }
 float output(){
  float s=0;
  for(int i=count-1;i>=0;--i){
   s+=notes[i].emit();
   if(!notes[i].n){--count;if(i!=count)notes[i]=notes[count];}
  }
  return s;
 }
};
struct Footfall {
 float t,rate,pan,scale,rock,grit,water,turf,wet,run,soleAt,releaseAt,heel,stone;
 float impact,press,push,slide,brush,burst,flight;
 float knee,edge,small,thick,fine,sub;
 Band thud,sole,slap,scrub,earth;
 Grains debris;
 void begin(Noise& r,const float* c,int event){
  run=c[Speed];rock=c[Rock];water=c[Wading];turf=c[Grass];wet=c[Damp];
  grit=c[Grit]*(1-water);pan=(event&1?-1.f:1.f)*(.13f+.038f*r.u());
  t=0;rate=(1.f+.53f*run)*(.91f+.17f*r.u())/48000;
  scale=(.79f+.28f*r.u())*(1.18f+.04f*run);
  soleAt=.047f+.036f*r.u();releaseAt=.195f+.051f*r.u();
  heel=(.015f+.004f*r.u()+rock*.003f)*(1-water*.15f);
  stone=.034f+.023f*r.u()+rock*.018f;
  impact=.079f+.063f*r.u()+rock*.034f;
  press=.048f+.049f*r.u();push=.008f+.019f*r.u();
 }
 float tick(Noise& r){
  if(t>.44f){slide=brush=burst=flight=0;return 0;}
  t+=rate;
  float heelContact=pulse(t,0,.0038f,.024f);
  float side=pulse(t,.009f,.027f,soleAt+.027f);
  float flatten=pulse(t,soleAt-.009f,soleAt+.004f,soleAt+.059f);
  float toe=pulse(t,releaseAt-.064f,releaseAt,releaseAt+.069f);
  float lift=pulse(t,releaseAt-.005f,releaseAt+.033f,releaseAt+.093f);
  float skid=pulse(t,.013f,.071f,.154f);
  // Force and contact area lag one another. The heel first loads the
  // ground. A broader rubber sole rolls forward before the toes pull free.
  float force=impact*heelContact+press*flatten+push*toe;
  slide=.29f*heelContact+.59f*side+.55f*skid+.48f*flatten+.84f*toe;
  brush=turf*(.31f*side+.29f*skid+.66f*toe+lift);
  burst=water*(side+.33f*skid+.58f*toe);
  flight=water*pulse(t,releaseAt+.015f,releaseAt+.067f,releaseAt+.205f);
  float particleLoad=slide*(.0032f+.016f*grit+.0034f*rock);
  if(!hasBoots&&r.u()<particleLoad){
   float radius=r.u(),level=(.004f+.017f*grit+.008f*rock)*(.35f+.82f*sq(r.u()));
   debris.add(r,.077f+.33f*sq(radius),.15f+.23f*r.u(),level*(1-.31f*wet));
   small=1;
  }
  if(!hasBoots&&r.u()<.009f*lift*grit){
   debris.add(r,.059f+.25f*r.u(),.12f+.16f*r.u(),.014f*r.u());
  }
  float w=r.bipolar(),f=r.bipolar();
  // Rubber and the compressed air beneath it excite different low modes.
  // Short body impulses are kept above the very low bass lost on a laptop.
  float hit=thud.tick(force*1.24f+w*(.115f*side+.196f*heelContact+.063f*flatten),heel,.51f);
  float pad=sole.tick(force*.55f+f*(.11f*side+.081f*flatten),stone,.74f);
  float tread=slap.tick(w*(.064f*heelContact+.051f*flatten+.011f*side),.081f+rock*.046f,1.07f);
  knee+=.36f*(hit+pad+tread-knee);
  small*=.981f;
  // Loose particles move in correlated clusters between contact peaks.
  if(r.u()<.0011f+.0019f*slide)thick=.31f+.69f*r.u();
  thick*=.9981f;
  float scuff=scrub.tick(f,.113f+small*.094f+.063f*grit,1.04f);
  float crunch=earth.tick(w,.069f+.026f*thick,.97f);
  fine+=.25f*(crunch*.61f+scuff*.51f-fine);
  float gritMotion=.077f+.055f*grit+.043f*rock;
  edge=slide*fine*gritMotion*(.45f+thick+small*.86f);
  float shoe=scale*(knee*(1-water*.58f)+edge+debris.output()*1.34f);
  sub+=.0054f*(shoe-sub);
  float step=2.62f*(shoe-sub);
  return step/(1.f+.88f*absf(step));
 }
};
struct Local {
 float approach,crash,spray,drain,lap,gust;
};
struct Ear {
 Noise r;
 Band draft,air,tree,stem,leaf,swell,surf,foam,bore,undertow,drizzle,splatter;
 Grains drops,stones;
 float smoothAir,roll1,roll2,hush,sway,flick,reed,spatter;
 float patter,leafFreq,leafDecay,bend;
 Local now,inc;
 void follow(Local goal){
  inc.approach=(goal.approach-now.approach)/64;
  inc.crash=(goal.crash-now.crash)/64;
  inc.spray=(goal.spray-now.spray)/64;
  inc.drain=(goal.drain-now.drain)/64;
  inc.lap=(goal.lap-now.lap)/64;
  inc.gust=(goal.gust-now.gust)/64;
 }
 float cascadeLow=0,cascadeHigh=0;
 float emit(const float*c,float windPhase,float crust,float water,float scatter){
  now.approach+=inc.approach;now.crash+=inc.crash;now.spray+=inc.spray;
  now.drain+=inc.drain;now.lap+=inc.lap;now.gust+=inc.gust;
  // Approaching fronts darken with distance. The curling crest opens a
  // brighter band. When it recedes, rolling shingle replaces the breaker.
  float w=r.bipolar(),s=r.bipolar(),f=r.bipolar();
  float wave=now.approach,lip=now.crash,runup=now.spray,returning=now.drain;
  float wash=swell.tick(w,.016f+.006f*wave,.97f);
  float curl=surf.tick(w,.033f+.022f*lip,1.06f);
  float white=foam.tick(s,.073f+.046f*runup,1.34f);
  float spill=bore.tick(f,.15f+.087f*runup,1.17f);
  cascadeLow=wash+.51f*curl;
  cascadeHigh=.56f*white+.44f*spill;
  float suck=undertow.tick(s,.028f+.023f*returning,1.2f);
  if(r.u()<.0018f)hush=r.u();
  hush*=.9978f;
  float sea=wave*(.35f*wash+.083f*curl)+lip*(.46f*curl+.17f*wash+.13f*white);
  sea+=runup*(.12f*white+.025f*spill)*(.74f+.58f*hush);
  sea+=returning*(.127f*suck+.044f*white)*(.63f+.5f*hush);
  if(r.u()<.0039f*returning){
   float crumb=(.0032f+.011f*sq(r.u()))*plinks(1);
   stones.add(r,.082f+.27f*sq(r.u()),.17f+.32f*r.u(),crumb);
  }
  sea*=1.46f*overlay(1);
  float lap=now.lap;
  sea+=overlay(2)*lap*(.247f*suck+.148f*white+.052f*spill);
  float shoreDrops=plinks(lap>runup?2:1);
  if(shoreDrops>0&&r.u()<.0019f*(runup+lap)+.0011f*returning)
   drops.bubble(r,(.023f+.018f*lap)*shoreDrops,1.85f+2.8f*lap);
  // The field mixer supplies actual wavelets when the bank is loaded.
  // A dry footfall and synthetic drips under that layer sound like taps.
  if(!(fieldMask&2)&&r.u()<.0022f*water+.001f*scatter)
   drops.bubble(r,.026f+.012f*water,2.4f+water*2);
  sea+=overlay(2)*(water*(.31f*suck+.20f*white+.068f*spill)+scatter*(.074f*white+.035f*spill));
  // Wind traverses the listener. No air, tree or grass bed during a lull.
  float breeze=now.gust;
  float waft=draft.tick(f,.018f+.009f*breeze,1.04f);
  float branch=tree.tick(f,.051f+.033f*windPhase,1.1f);
  float gust=air.tick(f,.030f+.017f*breeze,1.07f);
  smoothAir+=.12f*(waft*.22f+gust*.062f+branch*.082f*c[Trees]-smoothAir);
  float wind=overlay(8)*1.49f*breeze*smoothAir;
  // Seed heads and blades bend, scrape and spring back in little groups.
  // Steps drive a separate near-field pass through the grass.
  float push=plinks(8)*breeze*(c[Grass]+c[Trees]*.36f);
  float touch=hasBoots?0.f:crust*(1-.36f*c[Damp]);
  if(r.u()<.00068f*push+.00169f*touch){
   bend=.45f+.55f*r.u();leafFreq=.118f+.24f*r.u();leafDecay=.9983f+.00125f*r.u();
  }
  bend*=leafDecay;
  sway+=.006f*(bend-sway);
  if(r.u()<sway*.011f){
   flick=.45f+.55f*r.u();
   if(touch>.05f)stones.add(r,.16f+.265f*r.u(),.37f,.0016f*touch*r.u());
  }
  flick*=.978f;
  float blades=stem.tick(s,.11f+.093f*sway,1.06f);
  float husk=leaf.tick(f,.088f+leafFreq,.91f);
  reed+=.46f*(blades*.54f+husk*.47f-reed);
  float brush=(push*.05f+touch*.12f)*reed*(.11f+.81f*sway+.6f*flick);
  // Rain is made of small diffuse impacts and occasional larger drops.
  float rain=c[Rain];
  if(r.u()<rain*(.0018f+.0017f*c[Trees])){
   patter=.24f+.72f*r.u();
   if(plinks(4)>0)drops.bubble(r,.019f+.039f*sq(r.u()),.97f+1.2f*r.u());
  }
  if(r.u()<rain*.00016f)spatter=.31f+.69f*r.u();
  patter*=.985f;spatter*=.9985f;
  float roof=drizzle.tick(w,.081f,1.11f);
  float rainlet=splatter.tick(s,.194f+.092f*patter,1.21f);
  float wet=overlay(4)*rain*(.128f*roof+.066f*rainlet)*(.48f+.94f*patter+.52f*spatter);
  float total=wind+sea+brush+wet+drops.output()+stones.output();
  roll1+=.48f*(total-roll1);roll2+=.46f*(roll1-roll2);
  return roll2;
 }
};
struct Mixer {
 Noise rng;
 Ear ears[2];
 Footfall footfall;
 Band groundSwell;
 Event breaker[2],breeze,squall,ripple[2];
 Drift eddy,cluster;
 float c[NumControls],delta[NumControls],turbulence;
 float taps[1024],frost[2],offshore,offDelta;
 int lastFoot,phase,write;
 void init(){
  rng.x=0xbd3431f9u;ears[0].r.x=0x10863be1u;ears[1].r.x=0x8bac0451u;
  footfall.t=1;
  breaker[0]={.54f,5.24f,2.12f,.86f,-.41f};
  breaker[1]={3.7f,5.1f,2.7f,.42f,.62f};
  breeze={.27f,3.62f,2.6f,.69f,.72f};
  ripple[0]={.10f,1.52f,.87f,.88f,.45f};
 }
 void controls(){
  int event=__atomic_load_n(&latestStep,__ATOMIC_ACQUIRE);
  for(int i=0;i<NumControls;i++){
   float target=__atomic_load_n(mailbox+i,__ATOMIC_RELAXED)*(1.f/65536.f);
   delta[i]=(target-c[i])*(i==Gain?.046f:.013f)*(1.f/64);
  }
  if(event!=lastFoot){lastFoot=event;footfall.begin(rng,c,event);}
  float w=clamp(c[Air]),bearing=c[Bearing],drive=.69f+w*.58f;
  breaker[0].tick(rng,5.57f,2.33f);breaker[1].tick(rng,4.61f,3.71f);
  breeze.tick(rng,3.87f,4.94f-4.4f*w);
  squall.tick(rng,1.39f,5.33f-3.97f*w);
  ripple[0].tick(rng,1.8f,.84f);ripple[1].tick(rng,1.08f,1.43f);
  float drift=eddy.tick(rng,.0014f),field=cluster.tick(rng,.0032f);
  turbulence=.5f+.49f*drift;
  float offshoreSum=0;
  for(int j=0;j<2;j++){
   float pan=j?1.f:-1.f;
   Local target={};
   for(int i=0;i<2;i++){
    auto& e=breaker[i];
    // A wave travels diagonally across the beach. Its collapsing lip
    // passes one ear before the other. Foam thins as the runup slows.
    float a=e.time()+pan*e.bias*.032f;
    float side=clamp(bearing+e.bias*.24f+pan*.09f*drift,-1,1);
    float power=drive*e.power*(i?.59f:1.f)*(1+pan*side*.61f);
    float sea=power*c[Surf],edge=power*c[Shore];
    float crest=pulse(a,.27f,.343f,.505f)+.29f*pulse(a,.382f,.432f,.564f);
    float roll=pulse(a,.011f,.287f,.62f);
    target.approach+=sea*roll;
    target.crash+=(.25f*sea+.75f*edge)*crest;
    target.spray+=edge*pulse(a,.308f,.481f,.744f)*(1+.22f*field);
    target.drain+=edge*pulse(a,.514f,.721f,.99f);
    offshoreSum+=sea*(roll+.46f*crest);
    auto& r=ripple[i];
    float l=r.time()+pan*r.bias*.055f;
    target.lap+=c[Tarn]*(1+pan*bearing*.49f)*r.power*
       (pulse(l,.09f,.32f,.58f)+.58f*pulse(l,.48f,.61f,.97f));
   }
   float angle=c[WindPan];
   float cross=breeze.time()+pan*angle*.052f;
   float small=squall.time()+pan*angle*.083f;
   float push=breeze.power*pulse(cross,.052f,.38f,.93f);
   float passing=squall.power*pulse(small,.18f,.41f,.90f);
   target.gust=c[Air]*(push+.47f*passing)*(1+.22f*drift+.18f*field)*
     (1+pan*angle*(.23f-.37f*cross));
   ears[j].follow(target);
  }
  offDelta=(offshoreSum*.5f-offshore)/64;
 }
 short quantize(float v){
  float a=absf(v);
  if(a>.76f)v=(v<0?-1.f:1.f)*(.76f+.239f*(a-.76f)/(a-.521f));
  return (short)(32767.f*clamp(v,-.999f,.999f));
 }
 void render(short* out,int frames){
  if(!rng.x)init();
  bootOnset=-1;
  for(int i=0;i<frames;i++){
   if(!phase){int prev=lastFoot;controls();if(lastFoot!=prev)bootOnset=i;}
   phase=(phase+1)&63;
   for(int j=0;j<NumControls;j++)c[j]+=delta[j];
   offshore+=offDelta;
   float shared=groundSwell.tick(rng.bipolar(),.0137f,.94f);
   float tide=overlay(1)*offshore*shared*.49f;
   float step=footfall.tick(rng);
   // Keep some weight under the recorded contact. The underlying shoe
   // vanishes as feet go under, well before the transition to swimming.
   taps[write]=step*(hasBoots?.15f:1.f)*(1-.98f*footfall.water);
   // A small ground reflection and a wider delayed patch on uneven rock.
   for(int j=0;j<2;j++){
    float pan=j?1.f:-1.f;
    int delay=footfall.pan*pan<0?4:0;
    float heel=taps[(write-delay)&1023]*(1+pan*footfall.pan);
    // Keep a faint, late, low-passed reflection only. Short delays
    // comb-filter every step into a metallic ring.
    float echo=taps[(write-(j?193:159))&1023]*.025f+
               taps[(write-(j?597:693))&1023]*(.018f+.03f*c[Rock]);
    frost[j]+=.08f*(echo-frost[j]);
    float atEar=1+pan*footfall.pan*.92f;
    float bed=ears[j].emit(c,turbulence,footfall.brush*atEar*(hasBoots?.37f:1.f),
                             footfall.burst*atEar,footfall.flight*atEar);
    // A shared low rumble and separate spray at each ear. This survives
    // crossfading to the recorded ocean and lake beds.
    bed+=c[Fall]*(shared*.22f+(1+.57f*pan*c[FallPan])*(.19f*ears[j].cascadeLow+.082f*ears[j].cascadeHigh));
    *out++=quantize(c[Gain]*(tide+bed+heel+frost[j]));
   }
   write=(write+1)&1023;
  }
 }
};
static Mixer engine;
}
#include "place.h"
#include "foley.h"
void syncSound(float dt,bool paused){
 using namespace soundscape;
 float x=player.x,z=player.z,level=underfoot(x,z),onStone=mx(0,feet-level),y=level+onStone,above=y-waterAt(x,z);
 coast.age+=dt;
 if(coast.age>.13f||len(x-coast.prevX,z-coast.prevZ)>2.5f||!coast.valid){coast.survey(x,z,y);streamBed.survey(x,y,z);}
 float quiet=unease::ease(x,z),tree=quiet*forest(x,z)*sm(220,100,y)*sm(3,9,above);
 float rock=mx(sm(.26f,.77f,slopeAt(x,z)),sm(172,309,y));
 float path=sm(3.7f,1.7f,gravel(x,z));
 float grass=sm(2.4f,7,above)*(1-rock)*(1-path);
 float speed=len(vx,vz);
 // Match the large and small patches that drive the visible sward. Stems
 // brushing the ankles vary over a few metres, even in one grass biome.
 float patch=.57f+.49f*n(x,z,10,44)+.27f*n(x,z,3,88);
 float cave=1-sm(.02f,.42f,hollows::daylight(x,eyeHeight,z)),openAir=1-.93f*cave;
 publish(Fall,0);publish(FallPan,0); // the falls have a voice of their own in echoes.h
 publish(InRock,cave);
 float sun=sin((player.hour-6)*PI/12),day=sm(-.09f,.15f,sun);
 float outside=openAir*(1-clamp(submerged));
 float wildlife=day*outside*quiet*(1-clamp(player.rain*1.46f))*(1-.68f*player.wind);
 publish(Outside,outside);
 publish(NightField,(1-day)*outside*sm(385,145,y)*clamp(.33f+.6f*grass+.48f*tree+.4f*coast.lake)*
         (1-clamp(player.rain*1.3f))*(1-.8f*coast.sea));
 publish(DayBird,wildlife*sm(470,170,y)*clamp(.27f*grass+1.6f*tree+.12f)*(1-.6f*coast.sea));
 publish(SeaBird,wildlife*clamp(coast.sea*1.55f+.5f*coast.lake));
 publish(Brook,streamBed.gain*outside*(1+.25f*player.rain));
 publish(BrookPan,streamBed.x*cos(player.yaw)+streamBed.z*sin(player.yaw));
 publish(BrookFront,streamBed.x*sin(player.yaw)-streamBed.z*cos(player.yaw));
 publish(Stems,openAir*grass*sm(.28f,1.05f,patch)*(1-.48f*tree));
 // Calculate motion from actual displacement so pausing, hitting an
 // obstacle or choosing another starting point cannot trigger a stroke.
 static float lastX,lastZ;
 static bool tracking;
 float dist=len(x-lastX,z-lastZ);
 float actual=tracking&&!paused&&dt>0&&dist<6.2f*dt+.01f?dist/dt:0.f;
 tracking=true;lastX=x;lastZ=z;
 publish(Swim,swimBlend(-above));
 // Arms only stroke while swimming on. A glide to a stop is silent.
 bool trying=keys['W']||keys['A']||keys['S']||keys['D']||walkMode;
 publish(WaterMotion,trying?sm(.02f,.22f,-above)*clamp(actual,0,2.2f):0);
 publish(Gain,clamp(player.volume)*(paused?.19f:1.f));
 publish(Air,openAir*clamp(.95f*sm(7,34,airborne?-lift_:0.f)+(.16f+.81f*player.wind+.39f*sm(78,800,y))*(1-.39f*tree),.1f,1.3f));
 publish(Trees,tree*openAir);publish(Grass,grass*openAir);
 publish(WindPan,.91f*cos(player.yaw+unease::danger*1.8f)+.4f*sin(player.yaw+unease::danger*1.8f));
 publish(Surf,coast.sea);publish(Shore,coast.nearby*surfPulse);publish(Tarn,coast.lake);
 publish(Bearing,coast.dirX*cos(player.yaw)+coast.dirZ*sin(player.yaw));
 publish(Front,coast.dirX*sin(player.yaw)-coast.dirZ*cos(player.yaw));publish(Width,coast.width);
 publish(HeadS,sin(player.yaw));publish(HeadC,cos(player.yaw));publish(High,sm(150,650,y));
 publish(Gust,place::gustAt(x,z));
 // Pines sough where they stand. Each quarter hears its own passing gust.
 for(int k=0;k<4;k++){float a=.4f+k*PI*.5f,u=x+16*cos(a),v=z+16*sin(a);
  publish(Wood0+k,openAir*unease::ease(u,v)*forest(u,v)*sm(240,130,relief(u,v))*(.25f+.95f*place::gustAt(u,v)));}
 place::sync(dt,paused,tree,coast.sea,above,y);
 publish(Rain,openAir*clamp(player.rain));publish(Wading,sm(.04f,-.12f,above));
 publish(Grit,mx(cave*.55f,mx(path,mx(sm(4,1,above)*.61f,rock*.59f))));
 publish(Rock,mx(cave,mx(rock,sm(.06f,.2f,onStone))));publish(Speed,sm(1.9f,5.5f,speed));publish(Damp,player.wet);
 if(foot!=__atomic_load_n(&latestStep,__ATOMIC_RELAXED))foley::ground_(above,rock,path,grass,tree,cave,y);
 foley::world(dt,paused,tree,cave,rock,y,-above);
 __atomic_store_n(&latestStep,foot,__ATOMIC_RELEASE);
}
void sound(short* stereo,int frames){soundscape::engine.render(stereo,frames);}
