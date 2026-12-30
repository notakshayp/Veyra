#pragma once
// Music, made as it is played. Two layers share one clock. The calm one is a
// slow pad with a few soft struck notes over it: it comes for a couple of
// minutes, leaves, and lets the island be heard. The dark one lies under it
// and is silent until something in the game asks for it with dread().
namespace music {
static std::atomic<float> level{.45f},fear{0},duck{1};
static std::atomic<int> landscape{0}; // shore, forest, heights, cave, heart, dawn
static std::atomic<bool> gapBefore{false};
static void dread(float amount){fear.store(clamp(amount));}
constexpr float sr=48000;
struct Tone{float ph,step,g,goal,k;};
struct Struck{float ph[4],step[4],amp[4],fall[4],pan,on;int age;bool live;};
// Chords as semitones above the root, all from one open, unhurried scale.
static const int chords[7][4]={{0,7,14,16},{-5,2,11,14},{-3,4,12,16},{5,12,16,21},{-7,0,9,12},{2,9,14,17},{-5,7,11,16}};
static const int scale[10]={12,14,16,19,21,24,26,28,31,33};
struct Player{
 RNG r;bool seeded;Tone pad[4][3];int chord,next_;float chordLeft,lpL,lpR,lp2L,lp2R,breath;
 Struck note[8];float noteLeft;int phrase,at;
 float shown,want,sceneLeft;bool playing;float gain,gFear;
 int beatSamples=0,bar=0,placeId=-1;
 float drive=0,pulse=0,scrape=0,choir=0,airGap=1;
 float dPh[5],dLfo[3],bowPh[5],bowE,bowLeft,bowF,nz,nz2;
 place::Room room;
 static float hz(float semis){return 146.83f*exp(semis*.0577622650f);} // D
 void retune(){const int*c=chords[chord];for(int v=0;v<4;v++)for(int d=0;d<3;d++){auto&t=pad[v][d];t.step=hz(c[v]-(v==0?12:0))*(1+(d-1)*.0021f+.0006f*(r.next()-.5f))/sr;}}
 void start(){r.v=hash1(seed+77003u);seeded=true;chord=0;chordLeft=16;retune();for(auto&v:pad)for(auto&t:v)t.ph=r.next();playing=false;sceneLeft=14+16*r.next();noteLeft=6;phrase=0;at=4;bowLeft=8;}
 void strike(float semis,float v){Struck*b=&note[0];for(auto&q:note){if(!q.live){b=&q;break;}if(q.age>b->age)b=&q;}
  float f=hz(semis);static const float part[]={1,2.002f,3.009f,4.021f},lv[]={1,.34f,.12f,.045f};for(int k=0;k<4;k++){b->ph[k]=0;b->step[k]=f*part[k]/sr;b->amp[k]=v*lv[k];b->fall[k]=exp(-1.f/(sr*(3.4f/(1+.9f*k))*(1.2f-.012f*semis)));}b->pan=.55f*(r.next()-.5f);b->on=0;b->age=0;b->live=true;}
 void render(short*dst,int n){
  if(!seeded)start();float dt=n/sr,vol=level.load(std::memory_order_relaxed),master=soundscape::engine.c[soundscape::Gain],f=fear.load(std::memory_order_relaxed);
  int area=landscape.load();bool mission=foley::mission.load(),silence=gapBefore.load();
  if(area!=placeId){placeId=area;if(area==5)bar=beatSamples=0;}
  // Come, stay a while, go. Silence is part of it.
  sceneLeft-=dt;if(sceneLeft<=0){playing=!playing;sceneLeft=playing?100+80*r.next():55+80*r.next();}
  want=playing?1:0;float goalG=vol*vol*sqrt_(master)*.50f*foley::duck.load()*duck.load(std::memory_order_relaxed);
  chordLeft-=dt;if(chordLeft<=0){int c;do c=int(7*r.next())%7;while(c==chord);chord=c;chordLeft=13+9*r.next();next_=1;}
  noteLeft-=dt;if(noteLeft<=0){
   if(phrase<=0){phrase=2+int(4*r.next());noteLeft=5+10*r.next();}
   else{int step=int(5*r.next())-2;at=int(clamp(at+step,0,9));if(!mission&&shown>.25f&&f<.7f)strike(scale[at],.10f+.09f*r.next());phrase--;noteLeft=.9f+2.1f*r.next()*(1+r.next());}}
  bowLeft-=dt;if(bowLeft<=0){bowLeft=9+15*r.next();bowE=1;bowF=hz(-1+int(3*r.next())*6+.4f*r.next());}
  if(vol<.004f&&gain<.0002f){gain=0;return;}
  room.shape(5.2f);room.wet=.42f;room.dull=.24f;
  static float half[4];float dg=(goalG-gain)/n*mn(1,n/9000.f),up=1.f/(sr*11),down=1.f/(sr*14);float dF=(f-gFear)*mn(1,n/96000.f)/n;
  // The pad glides to its next chord by letting each voice sink and rise again.
  for(int i=0;i<n;i++){
   gain+=dg;gFear+=dF;shown+=want>shown?up:want<shown?-down:0;shown=clamp(shown);
   if(mission&&--beatSamples<=0){
    beatSamples=36000; // 80 bpm, four parts share one clock
    if(area==5&&bar<16){
     const int endNotes[]={7,-1,14,12,-1,9,-1,-1,16,-1,12,7,-1,2,0,-1};
     if(endNotes[bar]>=0)strike(endNotes[bar],.18f);
    }
    drive=area==5?0:f;
    ++bar;
   }
   float L=0,R=0;breath+=.043f/sr;if(breath>=1)breath-=1;float swell=.72f+.28f*sinf(TAU*breath),calm=mission?(area==5?1.f:0.f):shown*(1-gFear);
   static float dip=1;if(next_){dip-=1.f/(sr*3.2f);if(dip<=0){dip=0;retune();next_=0;}}else dip=mn(1,dip+1.f/(sr*4.5f));
   if(calm>.0004f){float e=dip*dip*(3-2*dip)*swell;
    for(int v=0;v<4;v++){float a=v==0?.20f:.13f-.018f*v;for(int d=0;d<3;d++){auto&t=pad[v][d];t.ph+=t.step;if(t.ph>=1)t.ph-=1;float x=t.ph<.5f?4*t.ph-1:3-4*t.ph;x=x*(1.5f-.5f*x*x)*.8f;float s=a*x*e;L+=s*(d==0?1.25f:d==1?1:.5f);R+=s*(d==2?1.25f:d==1?1:.5f);}}
    lpL+=.050f*(L-lpL);lpR+=.050f*(R-lpR);lp2L+=.050f*(lpL-lp2L);lp2R+=.050f*(lpR-lp2R);L=lp2L*calm*.5f;R=lp2R*calm*.5f;}
   for(auto&q:note)if(q.live){q.on=mn(1,q.on+1.f/300);float s=0;for(int k=0;k<4;k++){q.ph[k]+=q.step[k];if(q.ph[k]>=1)q.ph[k]-=1;q.amp[k]*=q.fall[k];s+=q.amp[k]*sinf(TAU*q.ph[k]);}s*=q.on*calm;L+=s*(1-q.pan);R+=s*(1+q.pan);if(++q.age>int(sr*14))q.live=false;}
   if(gFear>.0004f){ // Two low notes a hair apart, a slow breath of air, something bowed far away.
    static const float dn[]={-29,-28.35f,-17,-22.6f,-10.9f},da[]={.30f,.26f,.10f,.07f,.045f};float s=0,t=0;
    for(int k=0;k<5;k++){dPh[k]+=hz(dn[k])/sr;if(dPh[k]>=1)dPh[k]-=1;float x=sinf(TAU*dPh[k]);x+=.30f*sinf(2*TAU*dPh[k])*(k<2);(k&1?t:s)+=da[k]*x;}
    for(int k=0;k<3;k++){dLfo[k]+=(.021f+.013f*k)/sr;if(dLfo[k]>=1)dLfo[k]-=1;}
    float a=.65f+.35f*sinf(TAU*dLfo[0]),b=.65f+.35f*sinf(TAU*dLfo[1]);nz+=.010f*((2*r.next()-1)-nz);nz2+=.010f*(nz-nz2);float air=nz2*2.6f*(.4f+.6f*sinf(PI*dLfo[2]));
    float bow=0;if(bowE>0){bowE-=1.f/(sr*7);float e=sinf(PI*clamp(bowE));static const float pr[]={1,1.483f,2.11f,2.76f,3.93f};for(int k=0;k<5;k++){bowPh[k]+=bowF*pr[k]*(1+.0022f*sinf(TAU*dLfo[k%3]*37))/sr;if(bowPh[k]>=1)bowPh[k]-=1;bow+=e*e*.036f/(1+.5f*k)*sinf(TAU*bowPh[k]);}}
    L+=.62f*gFear*(s*a+t*.6f*b+air+bow*.7f);R+=.62f*gFear*(t*b+s*.6f*a+air*.9f+bow);}
   if(mission&&area!=5){
    const float tint[]={.47f,.78f,.59f,.87f,1.f};
    float hue=tint[area],ph=1-beatSamples/36000.f;
    pulse+=(sm(.28f,.88f,drive)-pulse)*.00013f;
    scrape+=(sm(.42f,.99f,drive)-scrape)*.00008f;
    choir+=((bar%16==0&&drive>.32f?1.f:0.f)-choir)*.00005f;
    float tap=sinf(TAU*ph*39)*ph*expf(-ph*10)*3.7f*pulse;
    float steel=(sinf(TAU*bowPh[2])+sinf(TAU*bowPh[4]))*scrape*hue*(.015f+.013f*sinf(TAU*ph));
    float hum=choir*.045f*(sinf(TAU*4*dPh[2])+.45f*sinf(TAU*8*dPh[2]));
    L+=tap+steel+hum;R+=tap-steel*.7f+hum*.83f;
   }
   float wl=0,wr=0;room.run((L+R)*.5f,wl,wr);(void)half;
   airGap+=clamp((silence?0.f:1.f)-airGap,-.001f,.0005f);
   L=(L+wl)*gain*airGap;R=(R+wr)*gain*airGap;
   if(L!=0||R!=0){dst[2*i]=soundscape::engine.quantize(dst[2*i]/32767.f+L);dst[2*i+1]=soundscape::engine.quantize(dst[2*i+1]/32767.f+R);}
  }
 }
 static float sqrt_(float x){return x<=0?0:__builtin_sqrtf(x);}
};
static Player player_;
static void mix_(short*dst,int n){if(n>0)player_.render(dst,n);}
// Kept beside the saved walk, so the walk's own file keeps its size.
static void keep(const char*walk,bool write){char p[2048];if(!walk||strlen(walk)+8>sizeof p)return;snprintf(p,sizeof p,"%s.music",walk);FILE*f=fopen(p,write?"wb":"rb");if(!f)return;float v=level.load();if(write)fwrite(&v,4,1,f);else if(fread(&v,4,1,f)==1&&v>=0&&v<=1)level.store(v);fclose(f);}
}
