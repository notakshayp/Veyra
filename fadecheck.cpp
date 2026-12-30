#include "src/plants.h"
#include "src/tree_fade.h"
#include <vector>
int main(int argc,char**argv){
 seed=argc>1?U(strtoul(argv[1],nullptr,10)):7321;makeWorld();grow();arrive(3);
 long considered[2]={},kept[2]={},visible[2]={};
 std::vector<Instance> near;
 for(int i=0;i<woods;i++)if(len(grove[i].x-player.x,grove[i].z-player.z)<52)near.push_back(grove[i]);
 for(int j=0;j<64;j++){
  float x=player.x+3.8f*cos(j*TAU/64),z=player.z+3.8f*sin(j*TAU/64);
  for(auto&t:near)for(int mirror=0;mirror<2;mirror++){
   if(!mirror&&len(t.x-player.x,t.z-player.z)>=33)continue;
   ++considered[mirror];float limit=mirror?30:28;
   bool draw=timber::modelVisible(t,x,z,limit);
   float keep=1-sm(limit-8,limit,len(t.x-x,t.z-z));
   if(keep>0&&!draw)return 1;
   kept[mirror]+=draw;visible[mirror]+=keep>0;
  }
 }
 for(int k=0;k<2;k++){
  if(!visible[k]||kept[k]>=considered[k])return 2;
  printf("%u %s radial candidates %ld -> %ld, nonzero weight %ld, PASS\n",seed,k?"mirror":"main",considered[k],kept[k],visible[k]);
 }
}
