#include "src/fieldaudio.h"
#include "src/boots.h"
#include <algorithm>
#include <cassert>
struct Meter{
 double sqr=0,hal=0;float peak=0,last[2]={}; int count=0;
 void add(short *buf,int n){
  for(int i=0;i<2*n;i++){
   float x=buf[i]/32768.f;
   float &smooth=last[i&1];smooth+=.25f*(x-smooth);
   sqr+=x*x;peak=mx(peak,absf(x));hal+=sq(x-smooth);++count;
  }
 }
 void stats(const char* label){printf("%s RMS %6.2f  HP @2.2k %6.2f peak %6.2f dBFS\n",label,10*log10(sqr/count),10*log10(hal/count),20*log10(peak));}
};
int main(int argc,char **argv) {
 using namespace soundscape;
 makeWorld();
 for(int j=0;j<5;j++){
  const char* which[]={"meadow","wood","shore","water","still"};
  char path[255];snprintf(path,255,"build/v2/audio/%s-%s.pcm",which[j],argv[1]);FILE* out=fopen(path,"wb");assert(out);
  loadField("assets/field");loadBoots("assets/field");assert(hasBoots && fieldMask==15);
  engine={};coast={};foot=0;
  arrive(j==2?1:j==3?2:3);player.wind=.35f;
  if(j==0||j==4){player.x=-715;player.z=980;player.yaw=0;}
  if(j==2||j==3){
   player.yaw=j==2?PI*.5f:0;
   for(int k=0;k<5000 && ground(player.x,player.z)-waterAt(player.x,player.z)>.37f;k++){
    player.x+=.1f*sin(player.yaw);player.z-=.1f*cos(player.yaw);
   }
  }
  printf("%s (%.1f,%.1f) sea %.2f\n",which[j],player.x,player.z,ground(player.x,player.z)-waterAt(player.x,player.z));
  Meter full,syn,fld,step;
  for(int i=-120;i<14*60;i++) {
   keys['W']=j!=4&&i>45&&i<720;keys[16]=false;
   updateWalk(1/60.f);syncSound(1/60.f,false);
   short buf[1600],a[1600],b[1600];
   sound(buf,800);memcpy(a,buf,sizeof(a));fieldMix(buf,800);memcpy(b,buf,sizeof(b));bootsMix(buf,800);
   if(i>=0)fwrite(buf,sizeof(buf),1,out);
   if(i%180==0&&i>=0)printf("t %d foot %d grass %.2f tree %.2f water %.2f depth %.2f\n",i/60,foot,engine.c[Grass],engine.c[Trees],engine.c[Wading],waterAt(player.x,player.z)-ground(player.x,player.z));
   if(i>=60&&i<720){
    full.add(buf,800);syn.add(a,800);
    for(int k=0;k<1600;k++){buf[k]-=b[k];b[k]-=a[k];}
    fld.add(b,800);step.add(buf,800);
   }
  }
  full.stats("mix");syn.stats("syn");fld.stats("field");step.stats("boots");
  fclose(out);
 }
}
