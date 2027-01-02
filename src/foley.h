#pragma once
#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <cstring>
// Every small sound that used to be missing, or was the same one each time.
// Twenty takes of each are struck from noise, springs and loose grains once,
// off to the side while the island loads. A shuffle bag deals them out, so
// none comes back before all the others were heard, and each is played at its
// own pitch, level and place. The game thread sends events; the audio thread
// only plays, never allocates and never waits.
namespace foley {
constexpr int takes=20;constexpr float sr=48000;
enum Kind{ // ground under a boot
 Moss,Sand,Stone,Cave,Snow,Mud,Litter,Grounds,
 // things that happen
 Landing=Grounds,Splash,Surface,Creak,Rustle,Twig,Pebble,Cloth,LampOn,LampOff,Paper,PaperShut,Pin,Whoosh,Tick,Pick,
 // the weapons, in the order armed::sound counts them
 ShotRifle,ShotPistol,Action,Sling,MagOut,MagIn,Brass,Dry,Swing,Thud,Rack,
 // the horde: three sets of recorded voices, then what is struck here
 Groan,Snarl,Cry,Flesh,Tumble,
 // Mission performances, stone impacts and the remaining firearm families
 PaleBreath,PaleHear,PaleHunt,PaleHurt,PaleDie,PaleCall,Rip,RubyHit,Boom,ShotAk,ShotPump,ShotSmg,Jet,
 KeyDown,Carrier,KeyUp,Bolt,PumpGrip,Shell,HitSand,HitWood,HitRock,HitWater,HitBone,Island,
 BreatheSlow,BreatheHard,BreatheFast,BreatheFear,Effort,Pain,Ache,Recover,
 BootSand,BareSand,BootRock,BareRock,BootGrass,BareGrass,BootWater,
 FlyRight,Rush,Distant,Attack,Choke,
 // struck here once more: fire, glass, current, pressure and stone
 Valve,Pilot,Whump,Sputter,Sizzle,Kindle,VenomWet,FrostLock,Crust,Glass,Suck,Zap,Clap,Fold,Hollow_,Surge_,Furnace,Scythe,Focus,
 Latch,ThornTick,FallHiss,MeteorHit,Stomp_,RiseUp,RailCrack,Ping,Echo_,Rally,Chop,Kinds,Made=Valve,Spoken=Kinds};
static const char*const mine[Kinds-PaleBreath]={"breath","hear","hunt","hurt","die","call","rip","ruby","boom","shot-ak","shot-shotgun","shot-smg","jet"}; // the names their recordings go by
typedef std::vector<short> Take;static Take spoken[128];static bool direct[128];static std::atomic<bool> spokenReady[128];static Take own_[Kinds-PaleBreath][takes];static std::atomic<int> ownN[Kinds-PaleBreath];
// Published together after loading and never modified by the audio thread.
static Take studio[Kinds],cast[8][10];
static constexpr int castSize[8]={10,9,10,9,9,9,9,10};
static Take pursuit[8];
static std::atomic<bool> castReady{false};
static Take bank[Kinds][takes];static std::atomic<bool> ready{false};
// ---- Making them -------------------------------------------------------------
struct Maker{
 unsigned x;std::vector<float> o;
 float u(){x^=x<<13;x^=x>>17;x^=x<<5;return (x>>8)*(1.f/16777216.f);}
 float w(){return 2*u()-1;}
 float in(float a,float b){return a+(b-a)*u();}
 void open(float sec){o.assign(size_t(sec*sr),0.f);}
 // Breath of noise between two frequencies, with a rise and a fall in seconds.
 void hiss(float at,float len,float gain,float lo,float hi,float rise,float fall){
  float a=1-expf(-TAU*hi/sr),b=1-expf(-TAU*lo/sr),p=0,q=0,h=0;int s=int(at*sr),n=int(len*sr);
  for(int i=0;i<n&&s+i<(int)o.size();i++){float t=i/sr,e=t<rise?t/rise:expf(-(t-rise)/fall);p+=a*(w()-p);q+=a*(p-q);h+=b*(q-h);if(s+i>=0)o[s+i]+=gain*e*(q-h);}}
 // Something struck: a decaying tone that may fall or rise as it dies.
 void ring(float at,float hz,float fall,float gain,float bend=0){
  int s=int(at*sr);float ph=u();for(int i=0;s+i<(int)o.size();i++){float t=i/sr,e=expf(-t/fall);if(e<.0005f)break;ph+=(hz+bend*(1-expf(-t*22)))/sr;if(s+i>=0)o[s+i]+=gain*e*mn(1,i/18.f)*sinf(TAU*ph);}}
 // Loose grains: many tiny strikes, thick where the weight is.
 void grains(float at,float len,int count,float lo,float hi,float fall,float gain,float lean=1){
  for(int k=0;k<count;k++){float q=powf(u(),lean),e=sinf(PI*mn(1,q*1.25f+.05f));ring(at+len*q,lo*powf(hi/lo,u()),fall*in(.5f,1.7f),gain*e*u()*u());}}
 void clicks(float at,float len,int count,float lo,float hi,float gain){for(int i=0;i<count;i++){float t=at+len*powf(i/float(count),.8f+.4f*u());ring(t,in(lo,hi),in(.0015f,.004f),gain*in(.4f,1));hiss(t,.004f,gain*.7f,1200,6000,.0002f,.0012f);}}
 // Push the peaks together, as air and ears do beside something this loud.
 void crush(float k){float m=1e-6f;for(float v:o)m=mx(m,absf(v));for(float&v:o)v=tanhf(v/m*k);}
 // One round: the snap of the bullet, the punch of the gas, the body of the
 // barrel, then the hills handing it back, later and duller each time.
 void shot(float body,float snap,float tail){open(1.7f);float a=.0015f;o[72]+=3.2f;o[74]-=2.6f;hiss(a,.012f,7.5f*snap,1800,15000,.00015f,.0016f);hiss(a,.06f,6.f,500,in(6500,9000),.0004f,in(.0080f,.0115f));hiss(a,.16f,4.4f,90,in(1300,1900),.0012f,in(.026f,.036f));
  ring(a,in(118,136)*body,.030f,2.6f,-58*body);ring(a+.001f,in(58,68)*body,.062f,2.4f,-18);ring(a+.002f,in(330,420)*body,.010f,.9f,-120);crush(2.6f);
  std::vector<float> dry(o.begin(),o.begin()+size_t(.11f*sr));for(int e=0;e<7;e++){float t=in(.05f,.10f)+e*in(.055f,.115f),g=tail*.30f*expf(-e*.46f)*in(.6f,1.2f),k=.30f/(1+e*.8f),z=0,y=0;int s=int(t*sr);for(size_t i=0;i<dry.size()&&s+i<o.size();i++){z+=k*(dry[i]-z);y+=k*(z-y);o[s+i]+=g*y;}}
  hiss(.03f,1.6f,.34f*tail,70,in(700,1000),.06f,in(.24f,.34f));hiss(.02f,.8f,.22f*tail,300,2600,.03f,.11f);}
 void done(Take&t,float peak){float m=1e-6f;for(float v:o)m=mx(m,absf(v));t.resize(o.size());int n=(int)o.size(),tail=mn(1400,n/3);
  for(int i=0;i<n;i++){float e=i>n-tail?(n-i)/float(tail):1;t[i]=short(32000*clamp(o[i]/m*peak*e,-1,1));}}
};
static void make(){
 if(ready.load())return;Maker m;
 for(int k=0;k<takes;k++)for(int g=0;g<Kinds;g=g+1==KeyDown?int(Made):g+1){
  m.x=0x9e3779b9u^(unsigned(k+1)*2654435761u)^(unsigned(g+3)*40503u);for(int i=0;i<6;i++)m.u();
  Take&t=bank[g][k];float heel=m.in(.003f,.034f),toe=heel+m.in(.10f,.19f),press=m.in(.7f,1.2f);
  switch(g){
  case Moss:m.open(.42f);m.ring(heel,m.in(56,128),m.in(.018f,.040f),m.in(.35f,.85f),m.in(-26,6));m.hiss(heel,.20f,1.1f*press,120,m.in(700,1500),.016f,.040f);m.hiss(toe,.18f,.6f,180,m.in(900,2100),.030f,.035f);m.grains(heel,.24f,int(m.in(4,14)),500,1700,.0022f,.10f);m.done(t,m.in(.42f,.60f));break;
  case Sand:m.open(.44f);m.ring(heel,m.in(78,118),.016f,.35f);m.hiss(heel,.16f,1.f,420,m.in(2600,4800),.012f,.034f);m.hiss(toe,.20f,.8f*press,600,m.in(3200,6000),.032f,.042f);m.grains(heel,.30f,int(m.in(60,130)),1700,6200,.0009f,.12f);m.done(t,m.in(.40f,.58f));break;
  case Stone:m.open(.34f);m.ring(heel,m.in(120,190),.014f,.55f);m.ring(heel+.001f,m.in(620,1250),.0052f,.42f);m.ring(heel+.0014f,m.in(1500,2900),.0030f,.26f);m.hiss(heel,.05f,.8f,500,5200,.0008f,.0065f);m.hiss(toe,.10f,.32f*press,700,4200,.014f,.018f);m.grains(heel+.01f,.22f,int(m.in(3,16)),1900,5600,.0016f,.20f);m.done(t,m.in(.46f,.64f));break;
  case Cave:m.open(.44f);m.ring(heel,m.in(72,176),m.in(.014f,.034f),m.in(.40f,.8f),m.in(-24,8));m.ring(heel+.001f,m.in(380,980),.0075f,.36f);m.hiss(heel,.07f,.8f,300,3400,.0014f,.012f);m.hiss(toe,.14f,.42f*press,400,3000,.020f,.026f);m.grains(heel+.012f,.32f,int(m.in(10,34)),900,3900,.0024f,.22f,1.3f);if(m.u()<.3f)m.ring(toe+m.in(.05f,.12f),m.in(1300,2400),.004f,.30f);m.done(t,m.in(.46f,.64f));break;
  case Snow:m.open(.48f);m.ring(heel,m.in(70,104),.022f,.4f);m.grains(heel,.17f,int(m.in(90,170)),520,2300,.0026f,.24f,.8f);m.grains(toe,.16f,int(m.in(50,110)),700,3000,.0021f,.19f,.8f);m.hiss(heel,.22f,.5f,700,m.in(2400,3800),.030f,.050f);if(m.u()<.55f)m.ring(heel+m.in(.02f,.07f),m.in(480,760),.030f,.10f,m.in(60,210));m.done(t,m.in(.44f,.62f));break;
  case Mud:m.open(.46f);m.ring(heel,m.in(50,118),m.in(.020f,.044f),m.in(.45f,.9f),m.in(-28,4));m.hiss(heel,.16f,.9f,110,m.in(600,1200),.010f,.040f);for(int b=0,n=int(m.in(3,9));b<n;b++)m.ring(m.in(heel+.02f,toe+.12f),m.in(260,720),m.in(.006f,.018f),m.in(.08f,.34f),m.in(120,520));m.hiss(toe,.14f,.5f*press,500,2600,.024f,.020f);m.done(t,m.in(.44f,.60f));break;
  case Litter:m.open(.44f);m.ring(heel,m.in(56,140),m.in(.014f,.032f),m.in(.25f,.6f),m.in(-24,6));m.hiss(heel,.18f,.9f,160,m.in(1100,2300),.012f,.032f);m.grains(heel,.32f,int(m.in(26,72)),1300,6400,.0011f,.24f,1.2f);m.grains(toe,.14f,int(m.in(8,26)),900,3800,.0018f,.18f);if(m.u()<.22f){float a=m.in(heel+.02f,toe);m.ring(a,m.in(700,1300),.006f,.55f);m.hiss(a,.03f,.8f,900,6000,.0004f,.004f);}m.done(t,m.in(.42f,.60f));break;
  case Landing:m.open(.60f);{float a=m.in(.003f,.020f),b=a+m.in(.018f,.075f);m.ring(a,m.in(44,104),m.in(.030f,.070f),m.in(.5f,.9f),m.in(-26,2));m.ring(b,m.in(58,132),m.in(.022f,.050f),m.in(.35f,.9f),m.in(-26,2));}m.hiss(.004f,.26f,1.2f,60,m.in(420,900),.004f,.050f);m.hiss(.03f,.30f,.35f,400,2600,.016f,.060f);m.grains(.02f,.36f,int(m.in(8,30)),700,3200,.002f,.14f,1.6f);m.done(t,m.in(.60f,.78f));break;
  case Splash:m.open(1.5f);m.ring(.004f,m.in(52,84),.070f,.7f,-10);m.hiss(.002f,.5f,1.4f,160,m.in(2600,5200),.010f,m.in(.09f,.16f));m.hiss(.10f,1.2f,.5f,700,m.in(4200,7600),.09f,m.in(.18f,.32f));for(int b=0,n=int(m.in(14,34));b<n;b++)m.ring(.06f+1.1f*m.u()*m.u(),m.in(330,1500),m.in(.008f,.026f),m.in(.03f,.20f),m.in(80,620));m.done(t,.72f);break;
  case Surface:m.open(1.1f);m.hiss(.01f,.8f,1.f,260,m.in(2200,4600),.05f,m.in(.10f,.18f));for(int b=0,n=int(m.in(12,26));b<n;b++)m.ring(.03f+.9f*m.u(),m.in(700,2600),m.in(.006f,.018f),m.in(.03f,.16f),m.in(60,500));m.done(t,.50f);break;
  case Creak:{float len=m.in(.7f,1.9f);m.open(len+.3f);float f0=m.in(150,420),f1=f0*m.in(2.1f,2.7f),slip=m.in(16,42),ph=0,drift=0,to=0;for(int i=0;i<int(len*sr);i++){float q=i/(len*sr);if(i%2400==0)to=m.w();drift+=.0006f*(to-drift);ph+=slip*(1+.7f*drift+.5f*q)/sr;if(ph>=1){ph-=1;float a=sinf(PI*q);m.ring(i/sr,f0*(1+.05f*m.w()),.014f,.5f*a*m.in(.5f,1));m.ring(i/sr,f1*(1+.05f*m.w()),.007f,.24f*a*m.u());}}m.done(t,.55f);}break;
  case Rustle:{float len=m.in(.7f,2.1f);m.open(len+.2f);int n=int(m.in(5,12));for(int b=0;b<n;b++){float a=len*m.u()*.8f;m.hiss(a,.4f,m.in(.2f,1),m.in(900,1800),m.in(3400,7000),m.in(.03f,.12f),m.in(.05f,.13f));}m.grains(0,len,int(m.in(20,70)),1800,6000,.0012f,.10f);m.done(t,.42f);}break;
  case Twig:{m.open(.5f);int n=1+int(2.4f*m.u());float a=.004f;for(int b=0;b<n;b++){m.ring(a,m.in(520,1150),m.in(.005f,.011f),.8f);m.ring(a+.0006f,m.in(1500,2800),.0035f,.5f);m.hiss(a,.04f,1.2f,700,m.in(5000,8500),.0003f,.0045f);a+=m.in(.025f,.10f);}m.done(t,.62f);}break;
  case Pebble:{m.open(2.2f);float a=.004f,gap=m.in(.10f,.24f),g=1;int n=int(m.in(3,11));float f=m.in(1100,2600);for(int b=0;b<n&&a<2;b++){float r=m.in(.86f,1.16f);m.ring(a,f*r,m.in(.004f,.010f),.6f*g);m.ring(a+.0004f,f*r*m.in(1.7f,2.4f),.0035f,.32f*g);m.ring(a,m.in(170,330),.010f,.35f*g);m.hiss(a,.03f,.5f*g,900,6000,.0004f,.004f);a+=gap*m.in(.7f,1.2f);gap*=m.in(.68f,.97f);g*=m.in(.62f,.95f);}m.done(t,.60f);}break;
  case Cloth:m.open(.5f);for(int b=0,n=int(m.in(2,5));b<n;b++)m.hiss(m.in(0,.2f),.3f,m.in(.3f,1),500,m.in(1800,3600),m.in(.02f,.06f),m.in(.03f,.07f));m.done(t,.30f);break;
  case LampOn:case LampOff:{m.open(.12f);bool on=g==LampOn;float a=.003f;m.ring(a,m.in(1700,2300)*(on?1:.82f),.0040f,.7f);m.ring(a,m.in(3600,4600),.0022f,.35f);m.hiss(a,.02f,.9f,1200,8000,.0002f,.0018f);a+=m.in(.016f,.028f);m.ring(a,m.in(1100,1500)*(on?1.1f:.8f),.0050f,.5f);m.hiss(a,.02f,.5f,900,6000,.0002f,.002f);m.done(t,.40f);}break;
  case Paper:case PaperShut:{bool shut=g==PaperShut;m.open(.62f);int n=int(m.in(3,6));for(int b=0;b<n;b++)m.hiss(m.in(0,shut?.16f:.30f),.22f,m.in(.3f,1),900,m.in(4200,7600),m.in(.010f,.05f),m.in(.02f,.06f));m.grains(.01f,shut?.2f:.38f,int(m.in(24,60)),2200,7600,.0008f,.22f);if(shut)m.ring(.16f,m.in(150,230),.016f,.30f);m.done(t,.34f);}break;
  case Pin:m.open(.16f);m.ring(.003f,m.in(420,560),.016f,.6f,-60);m.ring(.003f,m.in(1400,1900),.0045f,.3f);m.hiss(.002f,.02f,.4f,700,4000,.0003f,.003f);m.done(t,.36f);break;
  case Whoosh:{float len=m.in(1.3f,1.8f);m.open(len+.4f);float lp=0,bp=0,peak=m.in(.34f,.46f);for(int i=0;i<(int)m.o.size();i++){float q=i/(len*sr),e=q<peak?q/peak:mx(0,1-(q-peak)/(1.2f-peak));e=e*e*(3-2*e);float f=2*sinf(PI*(170+720*e)/sr);lp+=f*bp;bp+=f*(m.w()-lp-.85f*bp);m.o[i]+=e*bp;}m.ring(len*peak,m.in(52,66),.20f,.18f);m.done(t,.46f);}break;
  case Tick:m.open(.05f);m.ring(.002f,m.in(900,1250),.0045f,.6f);m.hiss(.001f,.01f,.3f,1500,6000,.0002f,.0012f);m.done(t,.16f);break;
  case ShotRifle:m.shot(1,1,1);m.done(t,.97f);break;
  case ShotPistol:m.shot(1.22f,.8f,.78f);m.done(t,.90f);break;
  case Action:m.open(.12f);{float a=.002f;m.hiss(a,.02f,1.f,1400,9000,.0002f,.0016f);m.ring(a,m.in(1700,2300),.0060f,.7f);m.ring(a,m.in(3900,5100),.0040f,.4f);a+=m.in(.020f,.028f);m.ring(a,m.in(1200,1600),.0075f,.8f);m.hiss(a,.02f,.9f,900,7000,.0002f,.0022f);m.ring(a,m.in(380,460),.012f,.4f);}m.done(t,.60f);break;
  case Sling:m.open(.42f);m.hiss(.01f,.3f,.8f,300,m.in(1800,2800),.04f,.07f);m.hiss(.10f,.2f,.5f,700,4200,.02f,.04f);m.grains(.02f,.25f,14,1500,5200,.004f,.35f);m.done(t,.42f);break;
  case MagOut:m.open(.34f);m.ring(.003f,m.in(1300,1700),.006f,.8f);m.hiss(.002f,.02f,.9f,1200,8000,.0002f,.0018f);m.hiss(.03f,.16f,.7f,500,m.in(2600,3600),.03f,.03f);m.ring(.10f,m.in(520,680),.014f,.35f);m.grains(.04f,.14f,18,1400,4600,.003f,.3f);m.done(t,.55f);break;
  case MagIn:m.open(.36f);m.hiss(.002f,.05f,.5f,500,3200,.01f,.016f);m.ring(.045f,m.in(210,270),.022f,1.f,-40);m.ring(.046f,m.in(880,1120),.010f,.8f);m.ring(.046f,m.in(2100,2700),.005f,.5f);m.hiss(.045f,.03f,1.2f,500,7000,.0003f,.0034f);m.ring(.075f,m.in(1500,1900),.005f,.35f);m.done(t,.75f);break;
  case Brass:{m.open(.5f);float a=.002f,g_=1,f0=m.in(4300,6100);for(int b=0;b<4;b++){m.ring(a,f0*m.in(.97f,1.03f),.045f*g_,.6f*g_);m.ring(a,f0*1.52f,.030f*g_,.3f*g_);a+=m.in(.045f,.10f)*g_;g_*=.62f;}m.done(t,.35f);break;}
  case Dry:m.open(.08f);m.ring(.002f,m.in(1900,2400),.0040f,.8f);m.ring(.002f,m.in(700,900),.0060f,.5f);m.hiss(.001f,.012f,.6f,1500,9000,.0002f,.0012f);m.done(t,.45f);break;
  case Swing:{float len=.30f;m.open(len+.05f);float lp=0,bp=0;for(int i=0;i<(int)m.o.size();i++){float q=i/(len*sr),e=q<1?sinf(PI*q):0;float f=2*sinf(PI*(260+900*e)/sr);lp+=f*bp;bp+=f*(m.w()-lp-.7f*bp);m.o[i]+=e*e*bp;}m.done(t,.40f);break;}
  case Thud:m.open(.30f);m.ring(.002f,m.in(130,210),.020f,1.f,-50);m.hiss(.001f,.06f,1.6f,300,m.in(2600,4200),.0006f,.010f);m.grains(.01f,.22f,int(m.in(16,40)),1200,5200,.0012f,.4f,1.6f);m.done(t,.60f);break;
  case Rack:m.open(.46f);m.hiss(.002f,.09f,.8f,700,m.in(3600,4800),.012f,.022f);m.ring(.075f,m.in(980,1250),.009f,.7f);m.hiss(.075f,.02f,.9f,900,8000,.0003f,.0026f);m.hiss(.19f,.05f,.6f,800,4600,.008f,.012f);m.ring(.235f,m.in(300,380),.020f,.8f);m.ring(.236f,m.in(1500,1900),.007f,.9f);m.hiss(.235f,.03f,1.4f,700,9000,.0002f,.0030f);m.done(t,.72f);break;
  case ShotAk:m.shot(m.in(.86f,.96f),m.in(.9f,1.1f),m.in(1.f,1.2f));m.done(t,.95f);break;
  case ShotPump:m.shot(m.in(.62f,.72f),m.in(.7f,.9f),m.in(1.2f,1.5f));m.done(t,.96f);break;
  case ShotSmg:m.shot(m.in(1.15f,1.3f),m.in(.8f,1.f),m.in(.7f,.9f));m.done(t,.88f);break;
  case Rip:m.open(.60f);m.ring(.001f,m.in(70,120),.030f,1.2f,-40);m.grains(.004f,m.in(.16f,.30f),int(m.in(60,110)),240,1900,.0035f,.55f,.8f);m.hiss(.002f,.30f,1.2f,300,m.in(2200,3600),.02f,.07f);m.clicks(.01f,.12f,int(m.in(2,5)),700,1500,.9f);m.done(t,m.in(.65f,.8f));break;
  case RubyHit:m.open(2.2f);for(int b=0;b<9;b++)m.ring(.001f,m.in(420,640)*(1+b*m.in(.55f,.78f)),m.in(.18f,.85f)/(1+.25f*b),m.in(.4f,1)/(1+.4f*b));m.hiss(.001f,.05f,.8f,2500,12000,.0003f,.006f);m.done(t,m.in(.5f,.65f));break;
  case Jet:m.open(.39f);m.hiss(.001f,.34f,2.4f,45,m.in(380,650),.022f,.09f);m.hiss(.002f,.25f,1.1f,220,2100,.019f,.061f);m.grains(.03f,.28f,32,620,3600,.003f,.085f);m.crush(1.45f);m.done(t,.85f);break;
  case Boom:m.open(5.5f);m.ring(.002f,m.in(30,38),1.5f,2.6f,-10);m.ring(.002f,m.in(58,70),.7f,1.4f,-24);m.hiss(.001f,.4f,2.6f,40,1800,.0006f,.06f);m.hiss(.05f,5,1.2f,22,260,.25f,1.3f);m.hiss(.3f,4.5f,.25f,300,2600,1.1f,1.1f);m.crush(2.f);m.done(t,.96f);break;
  case Flesh:m.open(.26f);m.ring(.001f,m.in(90,150),.020f,1.f,-40);m.hiss(.001f,.05f,1.7f,250,m.in(1600,2800),.0008f,.011f);m.hiss(.012f,.16f,.7f,500,m.in(2600,4200),.010f,.026f);for(int b=0;b<5;b++)m.ring(m.in(.01f,.10f),m.in(260,900),m.in(.004f,.010f),m.in(.10f,.35f),m.in(-300,200));m.done(t,.62f);break;
  case Tumble:m.open(.60f);m.ring(.003f,m.in(48,82),.050f,1.f,-16);m.ring(m.in(.04f,.10f),m.in(60,110),.035f,.7f,-20);m.hiss(.002f,.30f,1.1f,90,m.in(700,1300),.006f,.060f);m.hiss(.05f,.30f,.35f,500,2800,.03f,.07f);m.grains(.02f,.34f,int(m.in(10,30)),800,3200,.002f,.12f,1.5f);m.done(t,.66f);break;
  // Fire. A valve, a catch, the pressure arriving, and its end.
  case Valve:m.open(.16f);m.ring(.002f,m.in(1500,1900),.006f,.8f);m.ring(.0032f,m.in(410,520),.014f,.5f);m.hiss(.002f,.03f,.8f,1400,8000,.0002f,.003f);m.hiss(.02f,.12f,.35f,3000,9000,.02f,.03f);m.done(t,.42f);break;
  case Pilot:m.open(.34f);m.clicks(.002f,.05f,3,2600,5200,.6f);m.hiss(.04f,.26f,1.2f,180,m.in(1300,1900),.012f,.05f);m.ring(.045f,m.in(88,120),.04f,.7f,-24);m.done(t,.5f);break;
  case Whump:m.open(.62f);m.ring(.004f,m.in(58,74),.09f,1.5f,-16);m.hiss(.002f,.5f,2.f,60,m.in(700,1100),.020f,.11f);m.hiss(.01f,.4f,.6f,900,4200,.03f,.10f);m.crush(1.5f);m.done(t,.8f);break;
  case Sputter:{m.open(.95f);float a=.004f;for(int b=0;b<int(m.in(5,9));b++){float g_=1-b*.09f;m.hiss(a,.10f,1.1f*g_,120,m.in(1100,2400),.004f,.018f);m.ring(a,m.in(70,130),.016f,.5f*g_,-20);a+=m.in(.030f,.085f);}m.hiss(.05f,.85f,.42f,2600,8200,.05f,.20f);m.done(t,.62f);break;}
  case Sizzle:m.open(.50f);m.hiss(.002f,.46f,.7f,2400,9500,.02f,m.in(.09f,.16f));m.grains(.01f,.42f,int(m.in(30,60)),1700,7600,.0012f,.55f,1.2f);m.done(t,.40f);break;
  case Kindle:m.open(.66f);m.hiss(.004f,.5f,1.f,300,m.in(1700,2700),.05f,.13f);m.grains(.05f,.52f,int(m.in(26,48)),700,4200,.0022f,.7f,.9f);m.ring(.02f,m.in(70,98),.05f,.4f,-12);m.done(t,.56f);break;
  case Furnace:m.open(1.5f);m.ring(.03f,m.in(44,58),.34f,1.f,-8);m.hiss(.01f,1.4f,1.7f,36,m.in(420,700),.12f,.34f);m.hiss(.06f,1.1f,.4f,700,2900,.10f,.24f);m.grains(.1f,1.1f,30,500,2600,.003f,.28f);m.crush(1.4f);m.done(t,.78f);break;
  case Hollow_:m.open(1.3f);for(int i=0;i<int(.11f*sr);i++)m.o[i]+=.5f*sq(i/(.11f*sr))*m.w()*.5f;m.ring(.115f,m.in(46,58),.24f,2.f,-14);m.ring(.116f,m.in(108,132),.10f,1.f,-40);m.hiss(.114f,.9f,1.9f,50,m.in(900,1500),.002f,.14f);m.crush(1.8f);m.done(t,.9f);break;
  case Fold:m.open(.62f);m.ring(.002f,m.in(78,104),.055f,1.7f,-34);m.ring(.004f,m.in(180,240),.022f,.8f,-70);m.hiss(.001f,.22f,1.7f,120,m.in(1700,2600),.001f,.030f);m.grains(.02f,.45f,int(m.in(24,50)),900,4200,.0018f,.36f,1.6f);m.done(t,.84f);break;
  // Wet, cold, glass.
  case VenomWet:m.open(.40f);m.hiss(.001f,.05f,1.f,300,2600,.001f,.010f);for(int b=0;b<7;b++)m.ring(m.in(.004f,.22f),m.in(240,620),m.in(.008f,.02f),m.in(.2f,.7f),m.in(200,700));m.hiss(.06f,.3f,.22f,1200,3800,.06f,.07f);m.done(t,.5f);break;
  case FrostLock:{m.open(.95f);float a=.004f;for(int b=0;b<int(m.in(9,16));b++){m.ring(a,m.in(1500,3400),m.in(.012f,.05f),m.in(.2f,.7f),m.in(-200,500));m.ring(a,m.in(420,800),.008f,.4f);m.hiss(a,.02f,.4f,2500,9000,.0003f,.002f);a+=m.in(.012f,.075f)*(1+b*.09f);}m.ring(.16f,m.in(620,760),.22f,.16f,m.in(60,150));m.done(t,.55f);break;}
  case Crust:m.open(.34f);m.clicks(.003f,.24f,int(m.in(6,12)),1700,5200,.7f);m.grains(.002f,.28f,26,2200,7000,.002f,.5f,1.3f);m.done(t,.44f);break;
  case Glass:m.open(1.25f);m.hiss(.001f,.05f,2.2f,1600,12000,.0002f,.004f);m.ring(.001f,m.in(240,330),.018f,1.f,-60);for(int b=0;b<20;b++){float a=.9f*m.u()*m.u();m.ring(.002f+a,m.in(1900,7200),m.in(.02f,.14f),m.in(.1f,.55f)*(1-a*.7f));}m.grains(.05f,1.f,44,2600,8200,.004f,.4f,1.4f);m.done(t,.86f);break;
  // Air going where it should not.
  case Suck:{m.open(1.7f);float lp=0,bp=0;for(int i=0;i<(int)m.o.size();i++){float q=i/(1.45f*sr),e=q<1?q*q*q:0;float f=2*sinf(PI*(130+900*e)/sr);lp+=f*bp;bp+=f*(m.w()-lp-.42f*bp);m.o[i]+=e*bp*1.3f;}m.ring(.01f,m.in(38,46),.9f,.35f,18);m.done(t,.72f);break;}
  case Surge_:m.open(1.6f);m.ring(.002f,m.in(40,50),.34f,1.7f,-8);m.hiss(.001f,1.4f,2.2f,45,m.in(600,900),.035f,.26f);m.hiss(.02f,1.1f,.8f,500,3600,.09f,.20f);m.grains(.05f,1.f,46,500,2400,.004f,.30f,1.2f);m.crush(1.6f);m.done(t,.92f);break;
  case FallHiss:{m.open(1.0f);float lp=0,bp=0;for(int i=0;i<(int)m.o.size();i++){float q=i/(.9f*sr),e=q<1?q*q:0;float f=2*sinf(PI*(2600-1900*q)/sr);if(q>1)f=.01f;lp+=f*bp;bp+=f*(m.w()-lp-.5f*bp);m.o[i]+=e*bp;}m.done(t,.62f);break;}
  case MeteorHit:m.open(2.6f);m.ring(.001f,m.in(34,42),.62f,2.6f,-9);m.ring(.002f,m.in(82,110),.10f,1.6f,-40);m.hiss(.001f,.3f,3.f,60,3400,.0006f,.045f);m.hiss(.03f,2.4f,1.1f,30,420,.08f,.5f);m.grains(.06f,1.9f,90,420,3600,.004f,.7f,1.8f);m.crush(2.1f);m.done(t,.97f);break;
  case Stomp_:m.open(.95f);m.ring(.001f,m.in(46,60),.15f,2.f,-20);m.hiss(.001f,.2f,1.5f,60,1300,.0008f,.035f);m.grains(.03f,.8f,52,700,3600,.003f,.5f,1.5f);m.done(t,.88f);break;
  case RiseUp:{m.open(1.6f);for(int b=0;b<6;b++){float a=.06f+b*m.in(.16f,.22f);m.hiss(a,.12f,.5f,200,1400,.03f,.03f);m.ring(a+.03f,m.in(120,220),.012f,.5f);}float lp=0,bp=0;for(int i=0;i<(int)m.o.size();i++){float q=i/(1.4f*sr),e=q<1?q*(1-q)*4*q:0;float f=2*sinf(PI*(420+260*sinf(q*9))/sr);lp+=f*bp;bp+=f*(m.w()-lp-.30f*bp);m.o[i]+=.7f*e*bp;}m.done(t,.62f);break;}
  // Current and steel.
  case Zap:{m.open(.30f);float a=.001f;int n=int(m.in(4,8));for(int b=0;b<n;b++){m.hiss(a,.012f,1.9f-b*.16f,1500,13000,.0001f,.0012f);m.ring(a,m.in(900,2300),.0035f,.5f);a+=m.in(.003f,.018f);}m.ring(.001f,m.in(190,260),.010f,.5f);m.done(t,.58f);break;}
  case Clap:m.open(2.3f);m.hiss(.001f,.03f,5.f,900,15000,.0001f,.0022f);m.hiss(.002f,.10f,3.f,200,5200,.0006f,.018f);m.ring(.003f,m.in(56,70),.16f,1.7f,-16);for(int b=0;b<5;b++)m.hiss(.09f+b*m.in(.12f,.26f),.6f,.7f/(1+b*.5f),50,m.in(260,620),.04f,.16f);m.crush(1.9f);m.done(t,.95f);break;
  case RailCrack:m.open(.85f);m.hiss(.001f,.016f,5.f,2200,16000,.0001f,.0012f);m.ring(.001f,m.in(1500,1900),.020f,1.1f,-900);m.ring(.002f,m.in(74,92),.07f,1.2f,-24);m.hiss(.01f,.7f,.5f,1200,6400,.01f,.13f);m.crush(1.7f);m.done(t,.90f);break;
  case Ping:m.open(.55f);{float f=m.in(2300,3300);m.hiss(.001f,.01f,1.4f,2500,12000,.0001f,.0009f);float ph=0;for(int i=48;i<(int)m.o.size();i++){float q=(i-48)/sr;ph+=f*(1-.46f*(1-expf(-q*5)))/sr;m.o[i]+=.8f*expf(-q/.09f)*sinf(TAU*ph);}}m.done(t,.56f);break;
  case Echo_:m.open(.42f);m.hiss(.001f,.14f,2.f,500,2100,.0008f,.020f);m.hiss(.012f,.3f,.6f,300,1300,.006f,.06f);m.done(t,.52f);break;
  // Small mechanical things that mean one thing each.
  case Scythe:m.open(.55f);{float lp=0,bp=0;for(int i=0;i<int(.24f*sr);i++){float q=i/(.24f*sr),e=sinf(PI*q);float f=2*sinf(PI*(1500+3400*q)/sr);lp+=f*bp;bp+=f*(m.w()-lp-.35f*bp);m.o[i]+=e*e*bp;}}m.ring(.17f,m.in(3300,4100),.07f,.5f,-300);m.hiss(.168f,.05f,.9f,1200,8000,.0004f,.006f);m.done(t,.62f);break;
  case Focus:m.open(.10f);m.ring(.002f,m.in(2500,2900),.007f,.6f);m.ring(.010f,m.in(1250,1450),.011f,.6f);m.done(t,.34f);break;
  case Latch:m.open(.22f);m.hiss(.002f,.03f,.7f,700,5200,.004f,.006f);m.ring(.034f,m.in(330,420),.018f,.9f);m.ring(.035f,m.in(1200,1500),.007f,.6f);m.hiss(.034f,.02f,.8f,900,7000,.0002f,.0018f);m.done(t,.46f);break;
  case ThornTick:m.open(.18f);for(int b=0;b<3;b++){float a=.002f+b*m.in(.012f,.030f);m.ring(a,m.in(760,1300),.0055f,.8f);m.ring(a,m.in(260,360),.009f,.5f);m.hiss(a,.012f,.6f,900,6000,.0002f,.0016f);}m.done(t,.46f);break;
  case Chop:m.open(1.02f);for(int b=0;b<11;b++){float a=.006f+b*.0926f;m.hiss(a,.085f,b%2?.80f:1.f,26,170,.012f,.030f);m.hiss(a,.060f,.34f,240,1500,.004f,.016f);}m.hiss(0,1.0f,.16f,900,5200,.02f,9);m.ring(0,612,9,.018f);m.crush(1.3f);break;
  case Rally:m.open(.62f);for(int b=0;b<4;b++){float a=.004f+b*m.in(.07f,.11f);m.hiss(a,.05f,.8f,500,4600,.004f,.010f);m.ring(a+.006f,m.in(700,1500),.010f,.6f);m.ring(a+.007f,m.in(190,260),.018f,.5f);}m.done(t,.5f);break;
  case Pick:m.open(.12f);m.ring(.002f,m.in(560,700),.014f,.6f);m.ring(.012f,m.in(840,1050),.018f,.4f);m.hiss(.001f,.012f,.3f,1200,5000,.0002f,.0015f);m.done(t,.22f);break;
  }}
 ready.store(true,std::memory_order_release);
}
static void load(){if(ready.load())return;static std::atomic<bool> once{false};if(once.exchange(true))return;std::thread(make).detach();}
// Recorded takes for the kinds that are not struck here. Called once, before any is asked for.
static bool voices(const std::string&file){FILE*f=fopen(file.c_str(),"rb");if(!f)return false;char m[4];unsigned n=0;bool ok=fread(m,4,1,f)==1&&!memcmp(m,"VOX1",4)&&fread(&n,4,1,f)==1&&n==3;for(unsigned s=0;s<n&&ok;s++){unsigned c=0;ok=fread(&c,4,1,f)==1&&c>0&&c<=takes;std::vector<Take> a(ok?c:0);for(auto&t:a){unsigned l=0;ok=ok&&fread(&l,4,1,f)==1&&l<480000;if(!ok)break;t.resize(l);ok=fread(t.data(),2,l,f)==l;}for(int i=0;i<takes&&ok;i++)bank[Groan+s][i]=a[i%c];}fclose(f);return ok;}
// Real gunfire, when the game has it, in place of the shots made above.
static int uniqueReports[5];
static Take real[5][takes];static int realOf(int kind){return kind==ShotRifle?0:kind==ShotPistol?1:kind>=ShotAk&&kind<=ShotSmg?kind-ShotAk+2:-1;}static std::atomic<bool> armedReal{false};
// Bake the outdoor crack into each unique take before publishing the bank.
// The audio callback still plays one voice, even for full-auto bursts.
static bool attackLoaded=false;
static bool attacks(const std::string& file,Take (&pair)[2]){
 std::string path=file.substr(0,file.find_last_of('/')+1)+"report.bin";
 FILE* f=fopen(path.c_str(),"rb");if(!f)return false;
 char magic[4];unsigned n=0;
 bool ok=fread(magic,4,1,f)==1&&!memcmp(magic,"CRK1",4)&&fread(&n,4,1,f)==1&&n==21600;
 for(auto&t:pair)if(ok){t.resize(n);ok=fread(t.data(),2,n,f)==n;}
 fclose(f);return ok;
}
static void layerAttack(Take&t,const Take&dry,unsigned gun,unsigned index){
 const float rates[]={1.06f,1.31f,.89f,.76f,1.19f},gains[]={.96f,.77f,1.03f,1.07f,.80f};
 float rate=rates[gun]*(.975f+.0125f*((index*3)%5));
 // The source already contains a strong low-frequency thump. Leave
 // room for the close mic's initial snap and a later reflection.
 static constexpr float body[]={.67f,.58f,.75f,.90f,.53f};
 static constexpr float bite[]={1.07f,1.16f,.97f,.89f,1.12f};
 float low=0,mid=0,air=0;
 for(size_t i=0;i<t.size();++i){
  float p=i*rate;size_t j=size_t(p);if(j+1>=dry.size())break;
  float x=t[i],mic=mix(dry[j],dry[j+1],p-j);
  low+=.033f*(x-low);mid+=.21f*(x-mid);air+=.12f*(mic-air);
  float snap=sm(.023f,.001f,float(i)/sr),env=sm(.145f,.045f,float(i)/sr);
  float weight=sm(0,4320,dry.size()-p);
  float close=low*body[gun]+(mid-low)*(.94f-.13f*env)+(x-mid)*bite[gun]*(1+.38f*snap);
  float outdoor=(mic-air)*1.03f+air*(.64f-.21f*env);
  float out=mix(x,close+gains[gun]*outdoor,weight);
  if(absf(out)>23300)out=copysignf(23300+8300*tanhf((absf(out)-23300)/8300),out);
  t[i]=short(out);
 }
}
static bool gunfire(const std::string&file){
 FILE*f=fopen(file.c_str(),"rb");if(!f)return false;
 Take pair[2];attackLoaded=attacks(file,pair);
 char m[4];unsigned n=0;
 bool ok=fread(m,4,1,f)==1&&!memcmp(m,"SHT1",4)&&fread(&n,4,1,f)==1&&n==5;
 for(unsigned s=0;s<n&&ok;s++){
  unsigned c=0;ok=fread(&c,4,1,f)==1&&c>0&&c<=takes;std::vector<Take> a(ok?c:0);
  for(unsigned j=0;j<a.size();++j){
   unsigned l=0;ok=fread(&l,4,1,f)==1&&l>0&&l<480000;if(!ok)break;
   Take&t=a[j];t.resize(l);ok=fread(t.data(),2,l,f)==l;
   if(ok&&attackLoaded)layerAttack(t,pair[j%2],s,j);
  }
  if(ok)uniqueReports[s]=int(c);
  for(int i=0;i<takes&&ok;i++)real[s][i]=a[i%c];
 }
 fclose(f);if(ok)armedReal.store(true,std::memory_order_release);return ok;
}
// ---- From the game thread to the audio thread ----------------------------------
enum Channel { Guns, Dead, Speech, Ambience };
static std::atomic<float> volume[4]={{1},{1},{1},{1}};
static std::atomic<bool> mission{false};
static std::atomic<float> duck{1},hushed{1}; // hushed: the birds have stopped
enum Room{Shore,Woodland,Valley,Hollow};
static int throatFor(int k){
 switch(k){
 case PaleBreath:return 0;case PaleHear:return 1;case PaleHunt:return 2;case Attack:return 3;
 case PaleHurt:return 4;case PaleDie:return 5;case Choke:return 6;case PaleCall:return 7;
 default:return -1;
 }
}
static std::atomic<unsigned> radioEpoch{0};
static std::atomic<float> radioLoss{0};
struct Event{unsigned epoch;int kind;float gain,rate,side,front,far;int bus,priority,delay;float filter;int throat;};
constexpr unsigned Q=256;static Event line[Q];static std::atomic<unsigned> head{0},tail{0};
static unsigned gunDrops=0;
// Single producer. The last sixteen slots are reserved for foreground cues.
static void send(int kind,float gain,float rate=1,float side=0,float front=0,int channel=-1,int priority=-1,float delay=0,float filter=1,int throat=-1){
 if(kind<0||kind>=Kinds+128||gain<=0)return;
 bool gun=realOf(kind)>=0;
 if(channel<0)channel=kind>=Spoken?Speech:gun||((kind>=ShotRifle&&kind<=Rack)||(kind>=Bolt&&kind<=HitWater)||(kind>=Made&&kind<Kinds))?Guns:(kind>=Groan&&kind<ShotAk)||kind>=BreatheSlow?Dead:Ambience;
 if(priority<0)priority=gun?5:channel==Speech?3:channel==Guns?2:channel==Dead?1:0;
 unsigned h=head.load(std::memory_order_relaxed);
 if(h-tail.load(std::memory_order_acquire)>=(priority>=5?Q:priority>=3?Q-8:Q-16)){if(gun&&priority==5)++gunDrops;return;}
 line[h%Q]={radioEpoch.load(),kind,gain,rate,side,front,len(side,front),channel,priority,int(delay*sr),filter,throat};head.store(h+1,std::memory_order_release);}
static void report(int kind,float gain,float rate,Room room){
 send(kind,gain,rate,.12f,.4f);
 if(!mission.load())return;
 struct Tail{float time,vol,tone;};
 static const Tail tap[4][4]={
  {{.054f,.10f,.45f},{.082f,.08f,.32f}},
  {{.035f,.15f,.19f},{.087f,.095f,.14f},{.135f,.06f,.11f}},
  {{.178f,.27f,.38f},{.324f,.18f,.23f},{.57f,.11f,.14f}},
  {{.022f,.29f,.56f},{.048f,.24f,.37f},{.093f,.19f,.31f},{.162f,.17f,.24f}}};
 // Scatter the early returns so automatic fire does not impose a
 // second mechanical rhythm on the valley. Never advance gameplay RNG.
 static RNG reflections{0x748c2d01u};
 float wall=.89f+.22f*reflections.next();
 int i=0;for(auto t:tap[room]){if(!t.vol)break;
  float distance=wall*(.96f+.08f*reflections.next());
  send(kind,gain*t.vol*(1.1f-.22f*reflections.next()),rate*(.954f+.035f*reflections.next()),
       (i%2?-1:1)*(1.1f+reflections.next()),i<2?.7f:-.7f,Guns,1,t.time*distance,t.tone);++i;}

}
static std::atomic<int> under{-1};static std::atomic<float> share{0}; // the ground under the next step, and how much of it is this kind
// ---- Audio thread ----------------------------------------------------------------
struct Bag{unsigned char left[takes];int n=0,last=-1,capacity=0;
 int draw(RNG&r,int count=takes){
  if(!n||capacity!=count){capacity=n=count;for(int i=0;i<count;i++)left[i]=i;}
  int i=int(n*r.next())%n;if(n==count&&left[i]==last)i=(i+1)%n;last=left[i];left[i]=left[--n];return last;}};
static Bag bags[Kinds],directReports[5];
struct Voice{unsigned epoch=0;int kind=0,bus=0,priority=0,delay=0;const Take*t;double p;float rate,gain,k,z,zz,room;float duck=1,duckTo=1,body=0,bass=0,floor_=0;bool shot=false;place::Spatial ear;float side,front;};
// A projector's voice is made as it goes, so there is no sample to restart and
// no seam to hear: pressure in the throat, turbulence outside it, and a slow
// flutter that never quite repeats. The game thread moves the targets.
struct Burner{std::atomic<float> want{0},side{0},front{.3f},far{0};};static Burner burners[4];
struct Burning{float level=0,push=0,lo=0,lo2=0,mid=0,mid2=0,hi=0,flut=0,flutTo=0,bed=0,low=0;unsigned x=0x1234567;int left=0;place::Spatial ear;
 void add(Burner& b,float gain,short* dst,int n){
  float want=b.want.load();if(want<=0&&level<.0004f){level=push=0;return;}
  float far=b.far.load(),cut=1/(1+.05f*far),loud=gain/(1+.11f*far);ear.aim(b.side.load(),b.front.load(),1,n);
  for(int i=0;i<n;i++){
   // Up in a twentieth of a second, and down a little slower as pressure bleeds.
   level+=(want-level)*(want>level?.0011f:.00042f);push+=(want-push)*(want>push?.0040f:.00020f);
   x^=x<<13;x^=x>>17;x^=x<<5;float w=(x>>8)*(2.f/16777216.f)-1;
   if(--left<0){left=700+int(x%2600);flutTo=((x>>9)&1023)/1023.f;}flut+=(flutTo-flut)*.0011f;
   lo+=.010f*(w-lo);lo2+=.013f*(lo-lo2);bed+=.0022f*(w-bed);low+=.0060f*(lo2-low);              // the furnace under it
   mid+=.085f*(w-mid);mid2+=.030f*(mid-mid2);hi+=.36f*(w-hi);
   float body=(lo2-low)*(15.5f+8*flut)+bed*2.6f,air=(mid-mid2)*(1.75f+1.10f*flut),spit=(w-hi)*.11f*(1-.6f*flut);
   float s=tanhf((body+air*push+spit*push)*1.15f)*level*loud*.62f*cut+0.f;float L=0,R=0;ear.add(s,L,R);
   if(i<4096)place::send[i]+=.22f*s;
   dst[2*i]=soundscape::engine.quantize(dst[2*i]/32767.f+L);dst[2*i+1]=soundscape::engine.quantize(dst[2*i+1]/32767.f+R);
  }
 }
};
struct Player{
 Burning fires[4];
 Voice v[48]{};RNG r{};bool seeded=false;float g=0,pressure=0,ring=0,angle=0,radioMix=1;unsigned shots=0;
 // Give the closest vocalisations room to finish. A large simultaneous wake
 // should not cut off the last syllable on every adjacent frame.
 // A bag for each behaviour, with a two-take exclusion across refills.
 // The last eight hunt entries come from the pursuit library.
 struct Rotation{
  unsigned left=0;int last=-1,older=-1;
  int next(int n,int preferred,RNG& random){
   if(!left)left=(1u<<n)-1;
   int first=int(random.next()*n);
   if(preferred>=0&&random.next()<.36f&&(left&(1u<<(preferred%n))))first=preferred%n;
   for(int j=0;j<n;j++){
    int pick=(first+j)%n;
    if(!(left&(1u<<pick))||pick==last||pick==older)continue;
    left^=1u<<pick;older=last;return last=pick;
   }
   return first;
  }
 } rotation[8];
 Voice* slot(const Event&e){
  Voice *empty=nullptr,*low=nullptr,*same=nullptr;int count=0;
  int limit=e.priority==5?8:e.bus==Speech?1:e.bus==Guns?7:e.bus==Dead?6:4;
  auto cheaper=[](Voice&q,Voice*old){
   return !old||q.priority<old->priority||(q.priority==old->priority&&q.p/mx(1,q.t->size())>old->p/mx(1,old->t->size()));};
  for(auto&q:v){
   if(!q.t){if(!empty)empty=&q;continue;}
   if(q.kind==e.kind&&q.priority==e.priority){count++;if(cheaper(q,same))same=&q;}
   if(q.priority<=e.priority&&cheaper(q,low))low=&q;
  }
  if(e.bus==Dead&&throatFor(e.kind)>=0&&count>=(e.kind==Attack?3:2))return nullptr;
  return count>=limit?same:empty?empty:low;
 }
 void render(short*dst,int n){
  if(!ready.load(std::memory_order_acquire)||n<1)return;if(!seeded){r.v=hash1(seed+90127u);seeded=true;}
  bool active=mission.load();float levels[4];if(!active)for(auto&q:v)if(q.t&&q.kind==Boom&&(q.gain*=.94f)<.0015f)q.t=nullptr; // thunder does not follow anybody home
  for(int i=0;i<4;i++)levels[i]=active?volume[i].load():1;if(active)levels[Ambience]*=hushed.load();
  unsigned t=tail.load(std::memory_order_relaxed),h=head.load(std::memory_order_acquire);
  while(t!=h){
   Event e=line[t++%Q];Voice*b=slot(e);if(!b)continue;
   bool gun=realOf(e.kind)>=0;
   *b=Voice();b->shot=gun&&e.priority==5;b->epoch=e.epoch;b->bus=e.bus;b->kind=e.kind;b->priority=e.priority;b->delay=e.delay;
   if(b->shot){
    shots++;if(active)pressure=1;
    for(auto&q:v)if(q.t&&q.shot)q.duckTo=.22f;
   }
   int take=e.kind>=Kinds?0:bags[e.kind].draw(r);
   // Echoes and remote fire must not consume the local shooter's takes.
   // Draw from the actual recording count, excluding padded copies.
   if(b->shot&&armedReal.load(std::memory_order_acquire)){
    int family=realOf(e.kind);take=directReports[family].draw(r,uniqueReports[family]);
   }
   int own=e.kind>=PaleBreath&&e.kind<Kinds?ownN[e.kind-PaleBreath].load():0;
   if(e.kind>=Spoken){int i=e.kind-Spoken;if(spokenReady[i].load())b->t=&spoken[i];}
   else if(own)b->t=&own_[e.kind-PaleBreath][take%own];
   else if(active&&castReady.load(std::memory_order_acquire)&&throatFor(e.kind)>=0){
    int row=throatFor(e.kind);
    bool chase=row==2;
    int pick=rotation[row].next(castSize[row]+(chase?8:0),e.throat,r);
    if(chase&&pick>=castSize[row])b->t=&pursuit[pick-castSize[row]];
    else b->t=&cast[row][pick];
    if(b->t->empty())b->t=&cast[row][take%8];
   }
   else if(active&&castReady.load(std::memory_order_acquire)&&!studio[e.kind].empty())b->t=&studio[e.kind];
   else if(e.kind>=Made)b->t=&bank[e.kind][take];
   else if(e.kind>=KeyDown)b->t=nullptr;
   else if(gun&&armedReal.load())b->t=&real[realOf(e.kind)][take];
   else if(e.kind>=PaleBreath&&e.kind<=PaleCall){
    static const int sources[]={Groan,Snarl,Groan,Cry,Cry,Snarl};
    b->t=&bank[sources[e.kind-PaleBreath]][take];
   }else b->t=&bank[e.kind][take];
   b->rate=e.rate*(.93f+.14f*r.next());b->gain=e.gain*(.82f+.30f*r.next())/(1+.10f*e.far);
   b->k=clamp(1.f/(1+.045f*e.far),.05f,1.f);b->room=clamp(.35f+.05f*e.far,0,1.2f);b->side=e.side;b->front=e.front;
   if(e.kind>=Kinds){b->rate=1;b->gain=e.gain;b->k=1;b->room=0;b->front=.4f;}
   else if(gun){b->k=e.filter;b->room=b->shot?.18f:.30f;b->gain=e.gain*(.94f+.10f*r.next());b->rate=e.rate*(.985f+.03f*r.next());
    if(active&&b->shot)b->gain*=1.09f;
    if(e.priority==3){
     b->gain*=.73f/(1+.14f*e.far);
     b->k*=clamp(1/(1+.10f*e.far),.09f,.88f);
    }
    if(e.kind==ShotPump&&e.delay>0&&e.delay<1300)ring=.55f;
   }else if(e.kind>=PaleBreath&&e.kind<ShotAk){
    b->gain=e.gain*(.88f+.2f*r.next())/(1+.042f*e.far);b->k=clamp(1.f/(1+.012f*e.far),.12f,1.f);
   }
  }
  pressure=active?mx(0,pressure-n/(sr*.40f)):0;duck.store(1-.53f*pressure);
  // Attenuate beds briefly under the dry shot. Keep attacks and dialogue
  // legible while preserving the terrain reflections.
  if(active)levels[Dead]*=1-.17f*pressure;
  tail.store(t,std::memory_order_release);
  bool talking=false;
  for(auto&q:v)if(q.t){
   if(q.bus==Speech){
    if(q.epoch!=radioEpoch.load()){q.t=nullptr;continue;}
    talking|=q.kind>=Spoken&&q.delay<n&&levels[Speech]>.001f;
    q.duckTo=q.kind>=Spoken&&!direct[q.kind-Spoken]&&r.next()<radioLoss.load()*.21f?.035f:1;
   }
   q.ear.aim(q.side,q.front,1,n);
  }
  float G=soundscape::engine.c[soundscape::Gain],dg=(G-g)/n;
  for(int i=0;i<4;i++)fires[i].add(burners[i],G*levels[Guns],dst,n);
  for(int i=0;i<n;i++){g+=dg;float L=0,R=0,s_=0;
   radioMix+=((talking?.53f:1.f)-radioMix)*(talking?.003f:.00017f);
   for(auto&q:v){if(!q.t)continue;if(q.delay>0){--q.delay;continue;}size_t k=size_t(q.p);if(k+1>=q.t->size()){q.t=nullptr;continue;}float f=float(q.p-k),x=((*q.t)[k]*(1-f)+(*q.t)[k+1]*f)*(q.gain*q.duck*levels[q.bus]/32768.f);q.duck+=(q.duckTo-q.duck)*.0011f;q.p+=q.rate;
    if(q.bus==Guns)x*=q.shot?.32f+.68f*radioMix:radioMix;
    if(active&&q.shot){
     // A short high shelf on the attack of the real sample only.
     q.body+=.17f*(x-q.body);
     // Let the initial crack through, then the lower pressure wave.
     // Band-limit the extra body and keep it out of reflected voices.
     q.bass+=.032f*(x-q.bass);q.floor_+=.008f*(q.bass-q.floor_);
     float strike=mx(0,1.f-float(k)/660.f),tail=mx(0,1.f-float(k)/3400.f);
     x+=(x-q.body)*(.17f+.42f*strike)+(q.bass-q.floor_)*tail*(q.kind==ShotPump?.48f:.23f);
    }
    q.z+=q.k*(x-q.z);q.zz+=q.k*(q.z-q.zz);q.ear.add(q.zz,L,R);s_+=q.room*q.zz;}
   if(ring>0&&active){angle+=.39f;if(angle>TAU)angle-=TAU;L+=.018f*ring*sinf(angle)*levels[Guns];R+=.015f*ring*sinf(angle)*levels[Guns];ring=mx(0,ring-1/(sr*1.5f));}
   if(i<4096)place::send[i]+=s_;
   if(L!=0||R!=0){auto knee=[](float x){float a=absf(x);return a<.6f?x:(x<0?-1:1)*(.6f+.38f*tanhf((a-.6f)/.38f));};L=knee(L);R=knee(R); // a burst leans on the ceiling, it does not hit it
    dst[2*i]=soundscape::engine.quantize(dst[2*i]/32767.f+L*g);dst[2*i+1]=soundscape::engine.quantize(dst[2*i+1]/32767.f+R*g);}}
 }
};
static Player bus;
// ---- Game thread: what is underfoot, and what stirs nearby ---------------------------
static RNG luck{0x51ed270bu};
static void ground_(float above,float rock,float path,float grass,float tree,float cave,float y){
 auto&p=player;int k=-1;float s=0;float sl=slopeAt(p.x,p.z);
 if(cave>.45f){k=Cave;s=.90f;}
 else if(perch>.06f||sl>.60f){k=Stone;s=.86f;}
 else if(y>505+60*n(p.x,p.z,140,91)){k=Snow;s=.94f;}
 // High ground is moss and bare stone by turns, a few strides of each.
 else if(rock>.55f){bool bare=n(p.x,p.z,5,49)>-.05f;k=bare?Stone:Moss;s=bare?.84f:.72f;}
 else if(above<2.6f&&waterAt(p.x,p.z)<1){k=Sand;s=.74f;}
 else if(p.wet>.5f&&grass>.3f&&luck.next()<.30f+.5f*p.rain){k=Mud;s=.70f;}
 else if(tree>.30f&&path<.6f){k=Litter;s=.80f;}
 else if(path<.5f&&n(p.x,p.z,9,47)>.12f){k=Moss;s=.66f;}
 under.store(k,std::memory_order_relaxed);share.store(s,std::memory_order_relaxed);
}
static void world(float dt,bool paused,float tree,float cave,float rock,float y,float depth){
 static float creak=9,rustle=4,twig=50,pebble=24,fall=0;static bool air=false,wet_=false,under_=false,lamp=false,map=false;static int menuWas=1,selWas=0;static U came=0;
 auto away=[&](float a,float b,float&s,float&f){float d=a+(b-a)*luck.next(),q=TAU*luck.next();s=d*cos(q);f=d*sin(q);};float s,f;
 // Hands and paper.
 if(lampOn!=lamp){lamp=lampOn;send(lamp?LampOn:LampOff,.34f,1,.1f,.1f);}
 if((showMap!=0)!=map){map=showMap;send(map?Paper:PaperShut,.42f,1,0,.4f);}
 if(menu!=menuWas){menuWas=menu;send(Pick,.30f);selWas=sel;}else if(menu&&sel!=selWas){selWas=sel;send(Tick,.24f);}
 if(cameraArrival!=came){came=cameraArrival;air=false;fall=0;wet_=depth>.5f;under_=submerged>.5f;return;}
 if(paused)return;
 // Falling, landing, going in and coming up.
 if(airborne){air=true;fall=mn(fall,lift_);}else if(air&&depth>.62f){air=false;float hit=clamp(-fall/16.f);fall=0;wet_=true;send(Splash,.36f+.55f*hit,1.08f-.36f*hit);if(hit>.45f)send(Landing,.40f*hit,.7f);
 }else if(air){air=false;float hit=clamp((-fall-1.6f)/6.f);fall=0;if(hit>.02f){send(Landing,.30f+.55f*hit,1.08f-.22f*hit);int k=under.load();if(k>=0)send(k,.45f+.4f*hit,.92f);if(hit>.25f)send(Cloth,.30f);}}
 bool in=depth>.62f;if(in&&!wet_&&len(vx,vz)+absf(lift_)>1.2f)send(Splash,.34f+.30f*clamp(len(vx,vz)/4),1);wet_=in||(wet_&&depth>.35f);
 bool down=submerged>.5f;if(down!=under_){under_=down;send(down?Splash:Surface,down?.30f:.42f,down?.8f:1);}
 // Loose ground running away under the boots.
 {static float scree=0;float s=len(skidX,skidZ);if(s>1.2f&&!airborne){scree-=dt*s;if(scree<0){scree=.55f+.5f*luck.next();int k=under.load();send(k==Snow||k==Sand||k==Litter?k:luck.next()<.5f?Pebble:Stone,.20f+.03f*mn(s,8),.8f+.4f*luck.next(),.6f*(luck.next()-.5f),.4f);}}}
 // The wood moves when the wind does; loose stone lets go by itself.
 float hushed=unease::ease(player.x,player.z),blow=player.wind*(.4f+.8f*place::gustAt(player.x,player.z));
 creak-=dt*tree*blow*hushed;if(creak<0){creak=5+16*luck.next();away(7,26,s,f);send(Creak,.30f*tree,.8f+.5f*luck.next(),s,f);}
 rustle-=dt*(tree+.15f)*blow*hushed*(1-cave);if(rustle<0){rustle=2.2f+7*luck.next();if(tree>.15f){away(3,16,s,f);send(Rustle,.24f*tree+.05f,.85f+.3f*luck.next(),s,f);}}
 twig-=dt*tree*hushed;if(twig<0){twig=45+110*luck.next();away(16,38,s,f);send(Twig,.42f,.8f+.4f*luck.next(),s,f);}
 float loose=mx(cave*.9f,rock*sm(180,420,y));pebble-=dt*loose;if(pebble<0){pebble=16+48*luck.next();away(cave>.4f?4:12,cave>.4f?17:44,s,f);send(Pebble,.44f,.72f+.6f*luck.next(),s,f);}
}
}
