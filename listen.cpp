// Render the device mix without a speaker or a save. Compile against either tag.
// listen OUT.pcm x z yaw under [hour rain walk]
#include <src/fieldaudio.h>
#include <src/boots.h>
#include <cstdio>
#include <cmath>
int main(int argc,char **argv){
 if(argc<6)return 2;
 makeWorld();arrive(2);player.wind=.35f;player.hour=argc>6?atof(argv[6]):14.2f;player.volume=.72f;player.rain=player.wet=argc>7?atof(argv[7]):0;
 player.x=atof(argv[2]);player.z=atof(argv[3]);player.yaw=atof(argv[4]);
#ifdef TWO_LEVELS
 startBelow=atoi(argv[5])!=0;
#endif
 resetMotion();loadField("assets/field");loadBoots("assets/field");
 if(!soundscape::hasBoots||soundscape::fieldMask!=15)return 3;
 auto f=fopen(argv[1],"wb");if(!f)return 4;bool go=argc>8&&atoi(argv[8]);
 double sum=0;int peak=0;
 for(int frame=-150;frame<480;frame++){
  elapsed+=1.f/60;keys['W']=go&&frame>0;if(go&&frame>0)updateWalk(1.f/60);syncSound(1.f/60,false);
  short b[1600];sound(b,800);fieldMix(b,800);bootsMix(b,800);
  if(frame<0)continue;
  for(int j=0;j<1600;j++){
   int s=frame*800+j/2;float fade=sm(0,6000,s)*sm(384000,374400,s);
   b[j]=short(b[j]*fade);peak=mx(peak,abs(int(b[j])));sum+=double(b[j])*b[j];
  }
  if(fwrite(b,sizeof b,1,f)!=1)return 5;
 }
 fclose(f);printf("Peak %d, RMS %.1f dBFS\n",peak,10*log10(sum/(768000.*32768.*32768.)));
 return !peak||peak>=32767;
}
