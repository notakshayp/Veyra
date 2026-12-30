// Count what stands or lies where nature would not have put it. Reads the
// finished island and changes nothing. Usage: placeaudit SEED
#include "src/cover.h"
#include "src/solid.h"
#include <vector>
#include <algorithm>
#include <functional>
using namespace cover;
struct Worst{float bad,x,z;};
static void tell(const char*what,long n,long of,std::vector<Worst>&w){std::sort(w.begin(),w.end(),[](const Worst&a,const Worst&b){return a.bad>b.bad;});printf("%-46s %7ld of %-8ld %5.1f%%",what,n,of,100.*n/mx(1,(float)of));for(size_t i=0;i<w.size()&&i<3;i++)printf("  [%.2f @ %.0f,%.0f]",w[i].bad,w[i].x,w[i].z);puts("");}
int main(int argc,char**argv){
 if(argc>1)seed=U(strtoul(argv[1],nullptr,10));makeWorld();clearTrunks();grow();for(int i=0;i<woods;i++){auto&a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
 trunkBlocked=hitsTrunk;player.quality=1;makeMeshes();newSeason();
 // ---- Trees
 std::vector<int> grid(512*512,-1),next_(woods);auto cell=[](float v){int i=int((v+4096)/16);return i<0?0:i>511?511:i;};long big=0;for(int i=0;i<woods;i++){if(!blocks(grove[i]))continue;big++;int c=cell(grove[i].x)+512*cell(grove[i].z);next_[i]=grid[c];grid[c]=i;}
 std::vector<Worst> lone,air,steep,pathy,rocky;long nl=0,na=0,ns=0,np=0,odd=0,open_=0;
 for(int i=0;i<woods;i++){auto&t=grove[i];if(!blocks(t))continue;float near_=1e9f;int around=0;for(int b=-3;b<=3;b++)for(int a=-3;a<=3;a++){int X=cell(t.x)+a,Z=cell(t.z)+b;if(X<0||Z<0||X>511||Z>511)continue;for(int k=grid[X+512*Z];k>=0;k=next_[k])if(k!=i){float d=len(grove[k].x-t.x,grove[k].z-t.z);near_=mn(near_,d);around+=d<40;}}
  if(near_>28){nl++;lone.push_back({mn(near_,99),t.x,t.z});if(forest(t.x,t.z)<.06f)odd++;}if(forest(t.x,t.z)<.06f)open_++;
  float R=trunkRadius(t),low=1e9f;for(int k=0;k<8;k++)low=mn(low,ground(t.x+R*cos(k*PI/4),t.z+R*sin(k*PI/4)));float gap=t.y-low;if(gap>.10f){na++;air.push_back({gap,t.x,t.z});}
  float sl=slopeAt(t.x,t.z);if(sl>.55f){ns++;steep.push_back({sl,t.x,t.z});}if(gravel(t.x,t.z)<3.6f){np++;pathy.push_back({4-gravel(t.x,t.z),t.x,t.z});}}
 printf("island %u: %d trees and saplings, %ld full trees\n",seed,woods,big);tell("trees with no other tree within 28 m",nl,big,lone);printf("   of those, %ld stand on open ground by a flat 0.4%% chance; %ld trees in all come from that rule\n",odd,open_);
 tell("trunks showing air under the downhill side",na,big,air);tell("full trees on slopes over 29 degrees",ns,big,steep);tell("full trees at the very edge of the path",np,big,pathy);
 // ---- Stones, from one tile in nine
 std::vector<Worst> hang,solo,inside,tree_;long st=0,nh=0,nsolo=0,nin=0,nt=0,flat=0,flow=0,nflow=0,logs=0,nlog=0;std::vector<Worst> fl_,lg;Layer&L=layers[Stones];Layer&H_=layers[Herbs];Layer&S_=layers[Shrubs];
 for(int Z=-460;Z<460;Z+=3)for(int X=-460;X<460;X+=3){float cx=(X+.5f)*8,cz=(Z+.5f)*8;if(relief(cx,cz)<waterAt(cx,cz)-1)continue;
  static Instance s[9*80];int n=0;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){Tile&t=tend(L,X+a,Z+b,0);Instance*v=L.items(t);for(int i=0;i<t.count;i++)if(n<720&&v[i].s>.24f)s[n++]=v[i];}
  for(int i=0;i<n;i++){auto&o=s[i];if(fl(o.x/8)!=X||fl(o.z/8)!=Z||o.s<.30f)continue;st++;int mesh=Rock+3*int(hash1(U(int(o.x*64))*31u+U(int(o.z*64)))%rockShapes)+1;auto&m=models[mesh];
   float low[8];for(float&v:low)v=1e9f;float far_=0;static P3 p[4096];int nv=m.nv<4096?m.nv:4096;for(int k=0;k<nv;k++){p[k]=solid::settle(o,mesh,m.v[k]);far_=mx(far_,len(p[k].x-o.x,p[k].z-o.z));}
   for(int k=0;k<nv;k++){float dx=p[k].x-o.x,dz=p[k].z-o.z,d=len(dx,dz);if(d<.62f*far_)continue;int q=int((atan2(dz,dx)+PI)/TAU*7.999f);low[q]=mn(low[q],p[k].y-ground(p[k].x,p[k].z));}
   float gap=0;for(float v:low)if(v<1e8f)gap=mx(gap,v);if(gap>.12f&&gap>.16f*o.s){nh++;hang.push_back({gap,o.x,o.z});}
   float sl=len(relief(o.x+3,o.z)-relief(o.x-3,o.z),relief(o.x,o.z+3)-relief(o.x,o.z-3))/6,coast=ground(o.x,o.z)-waterAt(o.x,o.z);
   if(o.s>.55f&&coast>8&&sl<.16f){flat++;int kin=0;for(int j=0;j<n;j++)if(j!=i&&s[j].s>.30f&&len(s[j].x-o.x,s[j].z-o.z)<7)kin++;if(!kin){nsolo++;solo.push_back({o.s,o.x,o.z});}}
   for(int j=0;j<n;j++)if(j!=i&&s[j].s>o.s&&len(s[j].x-o.x,s[j].z-o.z)<.45f*s[j].s){nin++;inside.push_back({s[j].s,o.x,o.z});break;}
   if(nearTrunk(o.x,o.z,.45f*o.s)){nt++;tree_.push_back({o.s,o.x,o.z});}}
  if((X+Z)%4==0&&n){Tile&t=tend(H_,X,Z,0);Instance*v=H_.items(t);for(int i=0;i<t.count;i++){flow++;for(int j=0;j<n;j++)if(s[j].s>.30f&&len(s[j].x-v[i].x,s[j].z-v[i].z)<.62f*s[j].s){nflow++;fl_.push_back({s[j].s,v[i].x,v[i].z});break;}}}
  if(X%2==0&&Z%2==0){Tile&t=tend(S_,X/2,Z/2,0);Instance*v=S_.items(t);for(int i=0;i<t.count;i++){int k=int(v[i].b);if(k!=Log&&k!=Deadfall&&k!=Shrub)continue;logs++;for(int j=0;j<n;j++)if(s[j].s>.45f&&len(s[j].x-v[i].x,s[j].z-v[i].z)<.7f*s[j].s){nlog++;lg.push_back({s[j].s,v[i].x,v[i].z});break;}}}
 }
 printf("%ld stones over 30 cm looked at (one ninth of the island)\n",st);tell("stones with air under one side",nh,st,hang);tell("large stones alone on flat open ground",nsolo,flat,solo);tell("stones mostly inside a bigger one",nin,st,inside);tell("stones grown into a trunk",nt,st,tree_);tell("flowers and ferns growing inside a stone",nflow,flow,fl_);tell("logs and shrubs running through a boulder",nlog,logs,lg);
 return 0;
}
