#include <algorithm>
#include <chrono>
#include <vector>
#include <cstring>
#include "src/cover.h"
// Walk across refresh boundaries at a sprint, turning as we go. Everything
// that appears or retires must do so beyond the radius at which the shader
// has already faded it, so grass, plants and stones never pop. Compares
// every byte of each instance, so a change of tint or phase counts too.
using namespace cover;
static bool lessRoot(const Instance& x,const Instance& y){return memcmp(&x,&y,sizeof(Instance))<0;}
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));
 makeWorld();clearTrunks();grow();
 for(int i=0;i<woods;i++){auto&a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
 trunkBlocked=hitsTrunk;int fail=0;
 for(int q=0;q<3;q++){
  player.quality=q;newSeason();
  std::vector<double> refresh,frame;int pops=0,changed=0,most=0;float worst=0;
  for(int walk=0;walk<4;walk++){
   const int from[]={0,1,3,4};arrive(from[walk]);float yaw=player.yaw;
   std::vector<Instance> before,now,delta;
   for(int i=0;i<34;i++)sowAhead();
   for(int step=0;step<24;step++){
    // 38 frames at 5.95 m/s between refreshes, growing a little each frame.
    for(int f=0;f<38;f++){
     player.x+=sin(yaw)*.1f;player.z-=cos(yaw)*.1f;eyeHeight=ground(player.x,player.z)+1.69f;
     auto a=std::chrono::steady_clock::now();sowAhead();
     frame.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());
    }
    auto a=std::chrono::steady_clock::now();player.yaw=yaw;gather(1.667f);
    refresh.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());
    int n=0;for(int m=0;m<All;m++)n+=held[m];most=std::max(most,n);
    gather(1.667f,true);now.clear();
    // The same blade, fern or stone has a coarser mesh further off: compare once.
    // Distant tufts are drawn only past 10 m, where the shader starts to raise them.
    for(int m=0;m<All;m++)for(int i=0;i<held[m];i++){auto v=bucket[m][i];if(m==Tuft)v.b=-1-v.b;now.push_back(v);}
    std::sort(now.begin(),now.end(),lessRoot);
    if(step){
     delta.clear();std::set_symmetric_difference(before.begin(),before.end(),now.begin(),now.end(),std::back_inserter(delta),lessRoot);
     changed+=delta.size();
     for(auto& v:delta){
      float d=len(v.x-player.x,v.z-player.z);if(v.b<0&&d<10)continue;
      if(d<v.ao){pops++;worst=mx(worst,v.ao-d);}
     }
    }
    before.swap(now);
   }
  }
  std::sort(refresh.begin(),refresh.end());std::sort(frame.begin(),frame.end());
  printf("Seed %u quality %d: %d changes, %d inside view (worst %.2f m), up to %d drawn. Refresh median %.2f ms max %.2f ms. Growing per frame median %.3f ms p99 %.3f ms max %.2f ms.\n",
   seed,q,changed,pops,worst,most,refresh[refresh.size()/2],refresh.back(),frame[frame.size()/2],frame[frame.size()*99/100],frame.back());
  if(pops||!changed)fail=1;
 }
 return fail;
}
