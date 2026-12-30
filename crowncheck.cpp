#include "src/plants.h"
#include "src/crown_ranges.h"
int main(int argc,char**argv){
 seed=argc>1?U(strtoul(argv[1],nullptr,10)):7321;
 makeWorld();grow();
 for(int i=0;i<woods;i++)if(blocks(grove[i]))registerTrunk(grove[i].x,grove[i].z,trunkRadius(grove[i]));
 trunkBlocked=hitsTrunk;
 static Instance submitted[130000];
 using namespace timber;
 CrownRanges range;
 for(int place=0;place<8;place++){
  if(place<6)arrive(place);
  else {auto&s=hollows::site[place-6];player.x=s.x;player.z=s.z-60;}
  range.collect(grove,woods,player.x,player.z,submitted);
  for(int k=0;k<3;++k){
   if(range.count[k]>woods)return 1;
   for(int j=0;j<12;j++){
    float x=player.x+resortDistance*cos(j*TAU/12),z=player.z+resortDistance*sin(j*TAU/12);
    auto visible=[&](const Instance&t){return len(t.x-x,t.z-z)<=crownReach[k];};
    int full=0,packed=0;
    for(int i=0;i<woods;i++)full+=visible(grove[i]);
    for(int i=0;i<range.count[k];i++)packed+=visible(submitted[i]);
    if(full!=packed){printf("FAIL place %d cascade %d %d of %d\n",place,k,packed,full);return 1;}
   }
  }
  printf("PASS place %d of %d trees submit %d / %d / %d\n",place,woods,range.count[0],range.count[1],range.count[2]);
 }
}
