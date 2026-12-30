#include "src/fieldaudio.h"
#include "src/boots.h"
#include <chrono>
#include <cmath>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>

// Build with mkdir -p build/soundtest && clang++ -O3 -std=c++17 soundtest.cpp -o build/soundtest/test.
// Run from the source root. Outputs 48 kHz interleaved signed 16-bit PCM.
struct Stats{
 double sum[2],rms[2],cross;
 int peak,peakdiff,clip,old[2],ns;
 void analyse(short* buf,int frames){
  for(int i=0;i<frames;i++){
   for(int j=0;j<2;j++){
    int v=buf[2*i+j];
    peak=std::max(peak,std::abs(v));
    peakdiff=std::max(peakdiff,std::abs(v-old[j]));old[j]=v;
    if(std::abs(v)>=32767)clip++;
    sum[j]+=v;rms[j]+=double(v)*v;
   }
   cross+=double(buf[2*i])*buf[2*i+1];
  }
  ns+=frames;
 }
 void summary(const char* label,double t,int steps){
  double left=10*log10(rms[0]/ns/1073741824),right=10*log10(rms[1]/ns/1073741824);
  printf("%-17s RMS %6.2f %6.2f dBFS peak %6.2f  corr %.2f  mean %.2f/max %.4f  clips %d cpu %.2f%%  steps %d\n",
   label,left,right,20*log10(peak/32768.),cross/sqrt(rms[0]*rms[1]),(sum[0]+sum[1])/(ns*2.),peakdiff/32768.,clip,100*t/(ns/48000.),steps);
  assert(!clip);
 }
};
void scenario(const char* label,int arrival,float vol,float storm,int moving,int sec=10,int reverse=0){
 arrive(arrival);player.rain=storm;player.wet=storm;player.wind=.45f+storm*.55f;
 player.volume=vol;if(reverse)player.yaw+=PI;
 int last=foot;
 keys['W']=moving!=0;keys[16]=moving==2;
 if(moving==3) {
  player.z=1300;player.yaw=0;
  while(ground(player.x,player.z)>-.27f && player.x<-150)player.x+=.075f;
 }
 if(moving==4){keys['W']=false;arrive(1);}
 if(moving==5)keys[16]=true;
 char path[128];snprintf(path,sizeof path,"build/soundtest/%s.pcm",label);FILE* f=fopen(path,"wb");assert(f);
 double runtime=0;
 Stats meter{};
 for(int i=0;i<sec*60;i++){
  if(moving==3){
   float above=ground(player.x,player.z)-waterAt(player.x,player.z);
   player.yaw=clamp(4*(above+.3f),-.9f,.9f);
  }
  if(moving==4){
   if(i==120)arrive(2);
   if(i==240)arrive(3);
   if(i==360)player.rain=1;
   if(i==420)player.volume=0;
   if(i==480)player.volume=1;
   if(i==540)arrive(5);
  }
  if(moving==5){if(i%37==0)arrive(rand()%6);player.wind=1;}
  updateWalk(1.f/60);
  short data[1600];
  auto begin=std::chrono::steady_clock::now();
  syncSound(1.f/60,moving==4&&i>565);
  sound(data,113);sound(data+226,687);
  if(moving==4&&i==479)for(short value:data)assert(value==0);
  runtime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
  meter.analyse(data,800);fwrite(data,sizeof data,1,f);
 }
 if(moving==3)assert(foot>last+3);fclose(f);meter.summary(label,runtime,foot-last);
 printf("  %.1f %.1f panned %.2f, ocean %.2f foam %.2f lake %.2f tree %.2f grass %.2f rock %.2f gravel %.2f wade %.2f\n",player.x,player.z,soundscape::engine.c[soundscape::Bearing],soundscape::coast.sea,soundscape::coast.nearby,soundscape::coast.lake,soundscape::engine.c[soundscape::Trees],soundscape::engine.c[soundscape::Grass],soundscape::engine.c[soundscape::Rock],soundscape::engine.c[soundscape::Grit],soundscape::engine.c[soundscape::Wading]);
}
// ---- The place itself: direction, echo, reverb, water overhead ------
static double db(double v){return 20*log10(v+1e-12);}
static void require(bool ok,const char* what){printf("  %s %s\n",ok?"PASS":"FAIL",what);assert(ok);}
static void direction(){
 // A noise source to the right: louder and earlier in the right ear.
 for(int turn=-1;turn<=1;turn+=2){
  place::Spatial s{};soundscape::Noise r{99};static float l[9600],q[9600];double L=0,R=0;
  s.aim(turn,0,1,1);for(int i=0;i<9600;i++){l[i]=q[i]=0;s.aim(turn,0,1,64);s.add(r.bipolar(),l[i],q[i]);if(i>500){L+=l[i]*l[i];R+=q[i]*q[i];}}
  int best=0;double top=-1;for(int d=-40;d<=40;d++){double c=0;for(int i=600;i<9000;i++)c+=l[i+d]*q[i];if(c>top){top=c;best=d;}}
  double level=10*log10(R/L);printf("source %s: R-L %+.1f dB, right ear leads by %+d samples\n",turn>0?"right":"left ",level,best);
  require(level*turn>4&&level*turn<16&&best*turn>22&&best*turn<36,"both cues point the same way");
 }
 // Sweeping round the head must not click.
 place::Spatial s{};float worst=0,ol=0,orr=0;for(int i=0;i<96000;i++){float a=0,b=0;if(!(i%800))s.aim(sin(i*.0002),cos(i*.0002),1,800);s.add(sin(i*.045f),a,b);if(i>900)worst=std::max(worst,std::max(std::fabs(a-ol),std::fabs(b-orr)));ol=a;orr=b;}
 printf("moving source, largest step %.3f of a 0.045 step tone\n",worst);require(worst<.075f,"smooth motion");
}
static void clear(){for(int i=0;i<place::Fields;i++)place::put(i,0);place::land={};soundscape::engine={};soundscape::publish(soundscape::Gain,1);}
static void echoes(){
 clear();place::put(place::Echo0,.80f);place::put(place::Echo0+1,.5f);place::put(place::Echo0+2,1);place::put(place::Decay,.3f);place::put(place::Dull,.4f);place::put(place::Pre,.02f);
 static short b[2048*200];int n=sizeof b/sizeof(short)/2;
 for(int k=0;k<n;k+=1024){soundscape::bootOnset=-1;for(int i=0;i<64&&k==96*1024;i++)place::send[i]=sin(i*.35f)*sin(PI*i/64);
  float g=1;soundscape::engine.c[soundscape::Gain]=g;place::land.render(b+2*k,1024);}
 int at=0,peak=0;double L=0,R=0;for(int i=96*1024+9600;i<n;i++){int v=abs(b[2*i])+abs(b[2*i+1]);if(v>peak){peak=v;at=i;}L+=sq(b[2*i]);R+=sq(b[2*i+1]);}
 double t=(at-96*1024)/48000.;printf("echo of a click off a cliff 137 m to the right: %.3f s, peak %.1f dBFS, R-L %+.1f dB\n",t,db(peak/65536.),10*log10(R/L));
 require(t>.795&&t<.84&&R>L*1.8,"arrives on time from the right side");
}
static void tail(){
 for(float want:{.6f,2.4f}){
  place::Room room{};room.wet=1;room.dull=.35f;room.shape(want);soundscape::Noise r{7};static float x[48000*5];
  for(int i=0;i<48000*5;i++){float l=0,q=0;room.run(room.diffuse(i<480?r.bipolar():0),l,q);x[i]=l;}
  auto energy=[&](int a,int n){double e=0;for(int i=a;i<a+n;i++)e+=x[i]*x[i];return e;};
  int a=14400,w=9600,b=a+int(want*.35f*48000);double t60=(b-a)/48000.*60/(10*log10(energy(a,w)/energy(b,w)));
  // A ringing or fluttering tail repeats itself. A natural one does not.
  double e=energy(a,w),rep=0;for(int d=40;d<4800;d++){double c=0;for(int i=a;i<a+w;i++)c+=x[i]*x[i+d];rep=std::max(rep,std::fabs(c)/e);}
  printf("reverb asked %.1f s, decays in %.2f s, strongest self-similarity %.2f\n",want,t60,rep);
  require(t60>want*.35&&t60<want*1.25&&rep<.62,"dense tail without a pitch");
 }
}
// A long sit in one spot with the full chain, as the device plays it.
static void sit(const char* label,int spot,float hour,float rain,int seconds,float dive=0){
 player=State();player.hour=hour;player.fixed=1;player.rain=player.wet=rain;player.wind=.35f+.5f*rain;arrive(spot);
 keys['W']=keys[16]=false;soundscape::engine={};soundscape::coast={};place::land={};
 loadField("assets/field");loadBoots("assets/field");
 Stats m{};double cpu=0,synth=0,game=0,early=0,late=0;char path[128];snprintf(path,sizeof path,"build/soundtest/sit-%s.pcm",label);FILE*f=fopen(path,"wb");
 for(int i=0;i<seconds*60;i++){
  short b[1600];elapsed+=1.f/60;if(dive>0)eyeHeight=waterAt(player.x,player.z)+(i>seconds*30?-dive:.4f);
  auto a=std::chrono::steady_clock::now();syncSound(1.f/60,false);auto c=std::chrono::steady_clock::now();
  sound(b,800);auto d=std::chrono::steady_clock::now();fieldMix(b,800);bootsMix(b,800);auto e=std::chrono::steady_clock::now();synth+=std::chrono::duration<double>(d-c).count();
  game+=std::chrono::duration<double>(c-a).count();cpu+=std::chrono::duration<double>(e-c).count();
  if(i>60){m.analyse(b,800);float hi=0;for(int j=2;j<800;j++)hi+=sq((b[2*j]-2.f*b[2*j-2]+b[2*j-4])/32768.f);(i>seconds*30+30?late:early)+=hi;}
  if(i<60*40)fwrite(b,sizeof b,1,f);
 }
 fclose(f);
 printf("%-10s %5.1f dBFS RMS, peak %5.1f, step %.4f, enclosure %.2f, audio %.2f%%, game %.3f ms\n",
  label,10*log10((m.rms[0]+m.rms[1])/2/m.ns/1073741824),db(m.peak/32768.),m.peakdiff/32768.,place::survey.enclosure,100*cpu/seconds,game/seconds/60*1000);
 require(!m.clip,"no clipping");
 // The original synth takes 0.19% of an idle M5 core. Use it as the ruler,
 // so a busy machine does not fail the budget.
 require(cpu/seconds<.02||cpu/synth*.0019<.02,"under two percent of a core");printf("  audio cost %.2f%% of an idle core\n",cpu/synth*.19);
 if(dive>0){printf("  treble under water %+.1f dB\n",10*log10(late/early));require(late<early*.02,"muffled under water");}
}
int main(){
 makeWorld();scenario("headland",0,.48,0,0);scenario("surf",1,.48,0,0);scenario("reverse",1,.48,0,0,10,1);
 scenario("lake",2,.48,0,0);scenario("forest",3,.48,0,0);scenario("mountain",5,.48,0,0);
 scenario("walk",3,.48,0,1);scenario("run",4,.48,0,2);
 scenario("wading",1,.48,0,3);scenario("rain",2,.48,1,0);
 scenario("transitions",1,.48,0,4);scenario("stress",1,1,1,5,40);
 direction();echoes();tail();
 player.volume=.48f;
 sit("headland",0,10,0,120);sit("strand",1,15,0,120);sit("wood-dawn",3,6.4f,0,120);sit("wood-noon",3,13,0,120);
 sit("wood-rain",3,13,1,60);sit("wood-night",3,.5f,0,180);sit("tarn",2,11,0,120);sit("divide",4,12,0,120);sit("scar",5,12,0,120);
 sit("dive",2,12,0,20,.6f);
 puts("PASS all sound checks");
}
