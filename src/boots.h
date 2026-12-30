#pragma once
#include "sound.h"

// Contact-level mono recordings, 48 kHz PCM, from BigSoundBank. Each shuffle
// bag uses every take before it can repeat. Separate bags let the ground
// composition vary independently of gait, foot, camera heading or weather.
namespace boots {
constexpr int variants=16,length=19968;
static short bank[2][variants][length];
struct Bag {
 int indices[variants],remaining,last;
 int draw(RNG& r){
  if(!remaining){
   for(int i=0;i<variants;++i)indices[i]=i;
   remaining=variants;
  }
  int i=int(remaining*r.next());
  if(remaining==variants&&indices[i]==last)i=(i+1)%variants;
  last=indices[i];indices[i]=indices[--remaining];return last;
 }
};
struct Voice {
 int a,b;
 float cursor,rate,grass,stone,level,pan,filter,soft,run;
 float round,air,release,attack;
 float delay[8];
 int pos;
 bool active;
 const foley::Take* own;float ownGain,ownPos,ownRate,ownZ,ownK;
 void begin(RNG& rng,Bag* bag,int event,const float* c){
  using namespace soundscape;
  a=bag[0].draw(rng);b=bag[1].draw(rng);
  run=c[Speed];float wet=c[Damp],under=c[Wading],rock=c[Rock];
  float earth=mx(c[Grit],mx(rock,1-c[Grass]));
  // Tall-grass takes contain a full brush of dry seed heads. On an
  // ordinary meadow keep the low, compressed tread, with only an
  // occasional soft sweep as the walker crosses a taller patch.
  float stems=c[Stems],brush=stems*(.37f+.63f*rng.next());
  float blend=clamp(.022f+.88f*earth+.09f*rock+(rng.next()-.5f)*.04f);
  grass=__builtin_sqrtf(1-blend);stone=__builtin_sqrtf(blend);
  level=(.32f+.13f*rng.next())*(.76f+.31f*brush+.15f*earth)*(1+.18f*run)*(1-.16f*wet)*(1-under);
  pan=(event&1?-1:1)*(.055f+.048f*rng.next());
  rate=.807f+.164f*rng.next()+.105f*run-.044f*wet;
  filter=(.156f+.067f*brush+.166f*earth+.043f*rng.next())*(1-.27f*wet);
  air=.037f+.08f*brush+.14f*earth;
  attack=530+1730*rng.next();
  release=(14100+2900*brush+2800*rng.next())*(1-.24f*run);
  // The ground itself: its own twenty takes, over a quieter recorded tread.
  own=nullptr;{int k=foley::under.load(std::memory_order_relaxed);if(k>=0&&foley::ready.load(std::memory_order_acquire)){float s=foley::share.load(std::memory_order_relaxed);
   own=&foley::bank[k][foley::bags[k].draw(rng)];ownGain=s*(.30f+.12f*rng.next())*(1+.24f*run)*(1-.10f*wet)*(1-under);ownPos=0;ownRate=.90f+.20f*rng.next()+.06f*run;ownZ=0;ownK=.42f+.30f*rng.next()-.14f*wet;level*=1-.78f*s;}}
  cursor=soft=round=0;pos=0;for(float &s:delay)s=0;active=true;
 }
 void add(float &left,float &right){
  if(!active)return;
  float mine=0;if(own){size_t q=size_t(ownPos);if(q+1>=own->size())own=nullptr;else{float f=float(ownPos-q),x=((*own)[q]*(1-f)+(*own)[q+1]*f)*(1.f/32768);ownPos+=ownRate;ownZ+=ownK*(x-ownZ);mine=ownZ*ownGain;}}
  int k=int(cursor);
  if(k>=length-1||cursor>release+12){if(!own){active=false;return;}left+=(1-pan)*mine;right+=(1+pan)*mine;return;}
  float f=cursor-k;
  auto sample=[&](int surface,int take){
   const short* p=bank[surface][take]+k;
   return (p[0]+(p[1]-p[0])*f)*(1.f/32768);
  };
  float raw=grass*sample(0,a)+stone*sample(1,b);
  soft+=filter*(raw-soft);
  round+=filter*(soft-round);
  float out=level*mix(round,soft,air)*sm(0,attack,cursor)*sm(release,release*.41f,cursor)+mine;
  delay[pos]=out;float other=delay[(pos+4)&7];pos=(pos+1)&7;
  left+=(1-pan)*(pan<0?out:other);
  right+=(1+pan)*(pan>0?out:other);
  cursor+=rate;
 }
};
struct Player {
 Voice voices[4];
 Bag bag[2];
 RNG random;
 int next,total;
 float prevGain;
 void render(short* dst,int frames){
  using namespace soundscape;
  float delta=(engine.c[Gain]-prevGain)/frames;
  for(int i=0;i<frames;++i){
   if(i==bootOnset){
    voices[next].begin(random,bag,engine.lastFoot,engine.c);
    next=(next+1)&3;++total;
   }
   float l=0,r=0;
   for(auto &v:voices)v.add(l,r);
   if(i<4096)place::send[i]+=.5f*(l+r);
   prevGain+=delta;
   if(prevGain>.000015f&&(l!=0||r!=0)){
    dst[2*i]=engine.quantize(dst[2*i]/32767.f+l*prevGain);
    dst[2*i+1]=engine.quantize(dst[2*i+1]/32767.f+r*prevGain);
   }
  }
  prevGain=engine.c[Gain];
 }
};
static Player bus;
}
static void loadBoots(const char* folder){
 using namespace boots;
 soundscape::hasBoots=false;
 static char path[4096];
 const char* file="/boots.bin";
 if(!folder||strlen(folder)+strlen(file)+1>sizeof path)return;
 memcpy(path,folder,strlen(folder));memcpy(path+strlen(folder),file,strlen(file)+1);
 auto f=fopen(path,"rb");if(!f)return;
 unsigned header[4]={};
 bool ok=fread(header,1,sizeof header,f)==sizeof header&&header[0]==0x31545956u
  &&header[1]==48000&&header[2]==variants&&header[3]==length;
 if(ok)ok=fread(bank,1,sizeof bank,f)==sizeof bank;
 fclose(f);
 bus={};bus.random.v=hash1(seed+7223);foley::load();
 soundscape::hasBoots=ok;
}
static void bootsMix(short* stereoBuffer,int frames){
 bool combat=foley::mission.load();
 if(combat){
  static float previous=1;float level=foley::volume[foley::Ambience].load()*foley::duck.load();
  for(int i=0;i<frames;i++){previous+=(level-previous)*.004f;for(int j=0;j<2;j++)stereoBuffer[2*i+j]=short(stereoBuffer[2*i+j]*previous);}
 }
 if(soundscape::hasBoots&&frames>0)boots::bus.render(stereoBuffer,frames);
 if(frames>0)foley::bus.render(stereoBuffer,frames);
 // Last in the chain: the land's reply and the muffling of a dive.
 place::land.render(stereoBuffer,frames);
 music::mix_(stereoBuffer,frames);
 if(combat)for(int i=0;i<frames;i++){
  float peak=mx(absf(stereoBuffer[i*2]),absf(stereoBuffer[i*2+1]));
  if(peak>26800){
   float scale=(26800+5050*tanhf((peak-26800)/5050))/peak;
   stereoBuffer[i*2]*=scale;stereoBuffer[i*2+1]*=scale;
  }
 } // it belongs to no place, so nothing echoes it
}
