// Render deterministic examples through the same three stages as AudioQueue.
#include "src/fieldaudio.h"
#include "src/boots.h"
#include <cstdio>
#include <cassert>
int main(){
 makeWorld();loadField("assets/field");loadBoots("assets/field");
 assert(soundscape::hasBoots && soundscape::fieldMask==15);
 int start[]={1,3,2,0};
 const char *name[]={"shore","grove","water","ridge"};
 for(int j=0;j<4;j++){
  char path[64];snprintf(path,sizeof(path),"build/%s.pcm",name[j]);FILE* out=fopen(path,"wb");assert(out);
  arrive(start[j]);player.volume=.48f;player.rain=j==2?.96f:0;player.wet=player.rain;
  player.wind=j==2?.96f:j==3?.73f:.33f;
  for(int frame=-120;frame<12*60;frame++){
   keys['W']=(j==1&&frame>54&&frame<555);
   if(j==0&&frame>120&&frame<600)player.yaw+=.00655f;
   updateWalk(1.f/60);syncSound(1.f/60,false);
   short s[1600];sound(s,800);fieldMix(s,800);bootsMix(s,800);
   if(frame>=0)fwrite(s,1,sizeof(s),out);
  }
  fclose(out);
 }
}
