// Run, walk and jump off cliffs. Nothing may stop the walker on the way down,
// a fall must take the time gravity gives it, and nobody ends up stuck.
#include "src/cover.h"
#include "src/solid.h"
#include <vector>
#include <algorithm>
#include <functional>
static int bad=0;static void check(bool ok,const char*s){printf("%s %s\n",ok?"PASS":"FAIL",s);if(!ok)bad++;}
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));makeWorld();clearTrunks();grow();for(int i=0;i<woods;i++){auto&a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
 trunkBlocked=hitsTrunk;player.quality=1;cover::makeMeshes();cover::newSeason();solidTop=solid::topAt;menu=0;
 RNG r{hash1(seed+91)};struct Edge{float x,z,a,drop;};std::vector<Edge> e;
 for(int k=0;k<4000000&&e.size()<240;k++){float x=(r.next()-.5f)*6800,z=(r.next()-.5f)*6800;float h=ground(x,z);if(h<waterAt(x,z)+12||inRock(x,z)||slopeAt(x,z)>.55f)continue;float a=r.next()*TAU,d=ground(x,z)-ground(x+9*cos(a),z+9*sin(a));if(d<13||ground(x+3*cos(a),z+3*sin(a))>h+.4f||nearTrunk(x,z,1))continue;e.push_back({x,z,a,d});}
 int stopped=0,under=0,nan_=0,air=0,stuck=0,slid=0,wild=0,splash=0;double worst=0,fastest=0,longest=0;std::vector<float> fell;std::vector<Edge> bads;
 for(size_t k=0;k<e.size();k++){auto&p=player;auto q=e[k];for(bool&b:keys)b=false;p.x=q.x;p.z=q.z;p.yaw=atan2(cos(q.a),-sin(q.a));p.pitch=0;resetMotion();float top=feet;keys['W']=true;keys[16]=k%2;bool flew=false,sl=false;float still=0,most=0;int i=0;float airT=0,maxAir=0;
  for(;i<60*20;i++){if(k%3==0&&i==25)leap=true;float X=p.x,Z=p.z,Y=feet;elapsed+=1.f/60;updateWalk(1.f/60);if(!(feet==feet)||!(p.x==p.x)||!(eyeHeight==eyeHeight)){nan_++;break;}
   float g=ground(p.x,p.z);if(!inRock(p.x,p.z)&&waterAt(p.x,p.z)<g&&(feet<g-1.25f||eyeHeight<g+.60f)){if(under<6||under%700==0)printf("   under: walker %zu at %.1f,%.1f feet %.2f ground %.2f eye %.2f lift %.1f air %d slide %.1f t %.2f\n",k,p.x,p.z,feet-g,g,eyeHeight-g,lift_,airborne,len(skidX,skidZ),i/60.f);under++;}if(airT>14&&airT<14.02f)printf("   long fall: walker %zu at %.1f,%.1f feet over ground %.1f lift %.1f rock %d\n",k,p.x,p.z,feet-g,lift_,inRock(p.x,p.z));flew|=airborne;sl|=sliding;airT=airborne?airT+1/60.f:0;maxAir=mx(maxAir,airT);fastest=mx((float)fastest,-lift_);
   if(len(p.x-X,p.z-Z)>.42f||absf(feet-Y)>1.2f&&!(waterAt(p.x,p.z)>g+1)){if(wild<8)printf("   wild: walker %zu at %.1f,%.1f moved %.2f, feet %.2f to %.2f ground %.2f lift %.1f slide %.1f rock %d t %.2f\n",k,p.x,p.z,len(p.x-X,p.z-Z),Y,feet,g,lift_,len(skidX,skidZ),inRock(p.x,p.z),i/60.f);wild++;}
   if(top-feet<q.drop*.6f&&len(p.x-X,p.z-Z)<.002f&&absf(feet-Y)<.002f)still+=1/60.f;else still=0;most=mx(most,still);}
  longest=mx((float)longest,maxAir);if(most>2.5f&&!nearTrunk(p.x+.5f*cos(q.a),p.z+.5f*sin(q.a),.5f)){stopped++;bads.push_back(q);}air+=flew;slid+=sl;fell.push_back(top-feet);splash+=waterAt(p.x,p.z)>ground(p.x,p.z)+1;
  // And can they move again from where they came to rest?
  keys['W']=false;keys[16]=false;for(int j=0;j<240;j++)updateWalk(1.f/60);float best=0;auto was=p;float f0=feet;for(int d=0;d<8&&best<3;d++){p=was;feet=f0;resetMotion();p.yaw=d*PI/4;keys['W']=true;for(int j=0;j<240;j++)updateWalk(1.f/60);keys['W']=false;best=mx(best,len(p.x-was.x,p.z-was.z));}if(best<2.2f)stuck++;}
 std::sort(fell.begin(),fell.end());printf("  %zu cliff edges: %d left the ground, %d slid, median drop %.0f m, deepest %.0f m, longest single fall %.1f s, fastest %.0f m/s, %d ended in water\n",e.size(),air,slid,fell[fell.size()/2],fell.back(),longest,fastest,splash);
 for(size_t i=0;i<bads.size()&&i<4;i++)printf("   stopped at %.1f,%.1f heading %.2f drop %.0f\n",bads[i].x,bads[i].z,bads[i].a,bads[i].drop);
 check(stopped<=(int)e.size()/50,"nothing stops a walker at a cliff edge");check(!nan_&&!under,"never inside the ground");check(!wild,"no sudden jumps in position");check(stuck<=2,"always able to move on afterwards");check(air>(int)e.size()*3/4,"cliffs are fallen from, not walked down");printf("   stopped %d under %d wild %d stuck %d\n",stopped,under,wild,stuck);
 // Free fall against the book: 20 m takes 2.02 s in vacuum, a little more in air.
 {arrive(1);feet=ground(player.x,player.z)+20;airborne=true;lift_=0;float t=0;while(airborne&&t<9){updateWalk(1.f/240);t+=1.f/240;}printf("  20 m falls in %.2f s\n",t);check(t>1.98f&&t<2.15f,"gravity is gravity");}
 // A running jump carries its speed.
 {arrive(1);for(bool&b:keys)b=false;keys['W']=keys[16]=true;for(int i=0;i<60;i++)updateWalk(1.f/60);float x=player.x,z=player.z;leap=true;updateWalk(1.f/60);keys['W']=keys[16]=false;while(airborne)updateWalk(1.f/60);float d=len(player.x-x,player.z-z);printf("  running jump %.1f m\n",d);check(d>1.8f,"a running jump keeps its speed");}
 // Into deep water from above.
 {bool found=false;for(int k=0;k<200000&&!found;k++){float x=(r.next()-.5f)*7000,z=(r.next()-.5f)*7000;if(waterAt(x,z)-ground(x,z)>9){for(bool&b:keys)b=false;player.x=x;player.z=z;resetMotion();feet=waterAt(x,z)+25;airborne=true;lift_=0;float deep=0,t=0;for(int i=0;i<900;i++){updateWalk(1.f/60);deep=mx(deep,dive);t+=1/60.f;}printf("  a 25 m drop goes %.1f m under, back up after the splash: %s\n",deep,dive<.05f?"yes":"no");check(deep>1.5f&&dive<.05f,"deep water breaks a fall");found=true;}}}
 // Standing still on a 50 degree slope must hold; nothing may creep.
 {int creep=0,n_=0;for(int k=0;k<900000&&n_<120;k++){float x=(r.next()-.5f)*6800,z=(r.next()-.5f)*6800,gx,gz;if(inRock(x,z)||ground(x,z)<waterAt(x,z)+4)continue;float s=downhill(x,z,gx,gz);if(s<1.2f||s>1.5f||nearTrunk(x,z,1))continue;for(bool&b:keys)b=false;player.x=x;player.z=z;resetMotion();if(feet-ground(x,z)>.05f)continue;n_++;for(int i=0;i<180;i++)updateWalk(1.f/60);creep+=len(player.x-x,player.z-z)>.1f;}printf("  %d of %d crept\n",creep,n_);check(creep==0,"standing still on a steep slope holds");}
 printf(bad?"%d FAILED\n":"Falling passes\n",bad);return bad!=0;
}
