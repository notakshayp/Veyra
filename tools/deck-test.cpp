// The hidden tree on its own: no renderer, no island. Seeded drafts, every
// exclusion both ways, every fusion from a legal sequence of picks.
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <vector>
#include <set>
#include <string>
typedef unsigned U;
static U hash1(U x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
namespace armed{struct V3{float x=0,y=0,z=0;};constexpr int gunsN=6;}
#define VEYRA_OFFLINE_ELEMENTS
#include "../src/raid/deck.h"
using namespace gifts;
static int bad=0,checks=0;
static void say(bool ok,const char* w){checks++;if(!ok){bad++;printf("FAIL %s\n",w);}}
#define SAY(c,...) do{char t_[240];snprintf(t_,sizeof t_,__VA_ARGS__);say(c,t_);}while(0)
// Take one named option through the public door: put it in the hand, choose it.
static bool pick(Build& b,int o){
 b.rest=1e3f;if(!b.allowed(o,b.alone))return false;
 b.option[0]=(unsigned char)o;b.option[1]=b.option[2]=none;b.pending=1;++b.serial;
 return b.choose(b.serial,0);
}
static bool seek(Build b,int goal,int depth,std::vector<int>& path){ // a legal sequence that ends on goal
 if(b.allowed(goal,b.alone)){path.push_back(goal);return true;}
 if(!depth)return false;
 std::vector<int> order;
 auto want=[&](int k){if(std::find(order.begin(),order.end(),k)==order.end())order.push_back(k);};
 if(goal>=Count){want(pairs[goal-Count].a);want(pairs[goal-Count].b);}
 for(int k=0;k<Count;k++)if(b.has(k)&&b.rank(k)<2)want(k);
 for(int k=0;k<Count;k++)if(goal>=Count){for(int g:{int(pairs[goal-Count].a),int(pairs[goal-Count].b)})if(cards[g].needs>>familyOf(k)&1&&cards[k].gate==Starter&&cards[k].group==Free)want(k);}
  else if((!cards[goal].needs||(cards[goal].needs>>familyOf(k)&1))&&cards[k].gate==Starter)want(k);
 for(int k:{int(Haste),int(Frenzy),int(Executioner)})want(k);
 for(int k:order){Build c=b;if(!pick(c,k))continue;path.push_back(k);if(seek(c,goal,depth-1,path))return true;path.pop_back();}
 return false;
}
int main(){
 // As the game comes: nothing that burns or carries a current is ever dealt.
 {int hot_=0,hands_=0;for(int i=0;i<3000;i++){Build b;b.rng=hash1(9000+i);b.alone=i&1;for(int v=0;v<maxPicks;v++){if(!b.deal())break;hands_++;for(int q=0;q<b.offered();q++){int o=b.option[q];hot_+=o<Count?charged(o):charged(pairs[o-Count].a)||charged(pairs[o-Count].b);}b.choose(b.serial,i%b.offered());}}SAY(!hot_&&hands_>30000,"%d hot marks in %d hands in the playable deck",hot_,hands_);}
 {Build b;SAY(!b.legal(Inferno,true)&&!b.legal(Thunder,false),"retired powers cannot be picked");
  b.set(Thunder,1);b.level=1;SAY(!b.sound(),"squad builds containing retired powers are rejected");}
 wild=true;
 // The table itself.
 for(int k=0;k<Count;k++)for(int r=0;r<3;r++){SAY(cards[k].hint[r]&&strlen(cards[k].hint[r])<=28,"%s rank %d copy",cards[k].name,r+1);SAY(!r||std::string(cards[k].hint[r])!=cards[k].hint[r-1]||cards[k].a[r]!=cards[k].a[r-1]||cards[k].b[r]!=cards[k].b[r-1],"%s rank %d changes something",cards[k].name,r+1);}
 for(int k=0;k<Count;k++)SAY((cards[k].gate==Advanced)==(cards[k].needs!=0),"%s prerequisite",cards[k].name);
 {const std::set<int> want[]={{},{Inferno,Venom,Thunder,Frostbite},{Piercing,Ricochet,DoubleTap},{Thorns,IronSkin,Retaliation},{Trailblazer,Thunderstep,Phantom},{GravityWell,Meteor,Judgement,Necromancy,SpectralTwin,TimeFracture},{Breakwater,Hellgate,Static,BloodMoon,Ghost,Aftershock}};
  for(int g=1;g<Groups;g++){std::set<int> got;for(int k=0;k<Count;k++)if(cards[k].group==g)got.insert(k);SAY(got==want[g],"group %d members",g);}}
 // Every card at every rank, reached legally.
 for(int k=0;k<Count;k++){Build b;b.alone=false;std::vector<int> p;bool ok=seek(b,k,5,p);SAY(ok,"%s can be reached",cards[k].name);if(!ok)continue;
  for(int o:p)say(pick(b,o),"path pick");SAY(b.rank(k)==1,"%s I",cards[k].name);SAY(pick(b,k)&&b.rank(k)==2,"%s II",cards[k].name);SAY(pick(b,k)&&b.rank(k)==3&&!b.legal(k,false),"%s III and no further",cards[k].name);SAY(b.sound(),"%s state is sound",cards[k].name);}
 // Exclusions in both orders, with everything else about the gate satisfied.
 for(int x=0;x<Count;x++)for(int y=0;y<Count;y++)if(x!=y&&cards[x].group!=Free&&cards[x].group==cards[y].group)for(int r=1;r<=3;r++){
  Build b;b.alone=false;b.set(x,r);b.set(Haste,3);b.level=r+3;
  bool flare=((x==Breakwater&&y==Hellgate)||(x==Hellgate&&y==Breakwater))&&r>=2;
  SAY(b.shut(y)!=flare,"%s %d against %s",cards[x].name,r,cards[y].name);
 }
 {Build b;b.set(Breakwater,2);b.level=2;SAY(b.legal(Hellgate,true),"Hellgate opens beside Breakwater II");for(int k:{Static,BloodMoon,Ghost,Aftershock})SAY(!b.legal(k,true),"%s stays shut",cards[k].name);
  pick(b,Hellgate);SAY(b.distinct()==2&&b.sound(),"the pair takes two slots");}
 {Build a,b;a.set(Inferno,1);a.level=1;SAY(!a.legal(Venom,false)&&b.legal(Venom,false),"an exclusion belongs to one player");}
 // Twelve fusions from legal picks, never by mere ownership, one a run.
 for(int f=0;f<Fusions;f++){Build b;b.alone=false;std::vector<int> p;bool ok=seek(b,Count+f,9,p);SAY(ok&&p.size()>=fusionPick,"%s has a legal sequence of %d",pairs[f].name,int(p.size()));if(!ok)continue;
  printf("  %-15s",pairs[f].name);for(int o:p){if(o<Count){printf(" %s %d,",cards[o].name,b.rank(o)+1);}SAY(!b.fused(f),"%s is not free",pairs[f].name);int d=b.distinct();say(pick(b,o),"fusion pick");if(o>=Count)SAY(b.distinct()==d,"no slot spent");}
  printf(" then fused at pick %d\n",b.level);SAY(b.fused(f)&&b.sound(),"%s chosen",pairs[f].name);for(int g=0;g<Fusions;g++)SAY(!b.legalFusion(g),"second fusion refused");}
 {Build b;for(int k:{Inferno,Inferno,Volatile,Volatile,Haste})SAY(pick(b,k),"the example path: %s",cards[k].name);SAY(pick(b,Count+Supernova)&&pick(b,Inferno)&&b.level==7&&b.rank(Inferno)==3,"and its last two picks");
  {bool even=true;for(int i=2;i<maxPicks;i++)even&=threshold[i]-threshold[i-1]==threshold[1]-threshold[0];SAY(even,"every vision after the first costs the same");}}
 // Rewards and stale input.
 {Build b;for(int n=0;n<5;n++)b.gain(unitKill);b.progressOffer(.1f,true);SAY(!b.pending,"nothing at 5 kills");b.gain(unitKill);b.progressOffer(.1f,true);SAY(b.pending==1&&b.offered()==3,"the first at 6");
  unsigned t=b.serial;SAY(!b.choose(t-1,0)&&!b.choose(t,3)&&!b.choose(t,-1),"stale and wild input refused");SAY(b.choose(t,1)&&!b.choose(t,1)&&b.level==1,"one choice, once");
  for(int n=0;n<79;n++)b.gain(unitKill);b.progressOffer(1,true);SAY(!b.pending,"no second one straight away");b.progressOffer(pickGap-2,true);SAY(!b.pending,"still none just before the gap ends");b.progressOffer(1.5f,true);SAY(b.pending==1,"then exactly one");
  int earned=0;for(int i=0;i<maxPicks;i++)earned+=b.progress>=threshold[i]*unitKill;SAY(earned==5,"five earned by 85 kills on any mix");
  Build d;d.gain(unitPost);SAY(d.progress==10*unitKill,"a defence is worth ten");}
 {static int seen_[maxPicks][Tiers]={};for(int s_=0;s_<3000;s_++){Build b;b.rng=hash1(s_*7+3);unsigned r=hash1(s_+99);b.progress=60000;for(int k=0;k<maxPicks;k++){b.progressOffer(99,true);if(!b.pending)break;for(int i=0;i<b.offered();i++)seen_[k][b.tierOf(b.option[i])]++;r=hash1(r+1);b.choose(b.serial,r%b.offered());}}
  printf("rarity by vision, per cent   white green blue violet red\n");float up=0;bool grows=true;for(int k=0;k<maxPicks;k++){float n=0;for(int v:seen_[k])n+=v;if(n<1)break;printf("  %2d ",k+1);for(int v:seen_[k])printf("%6.0f",100*v/n);printf("\n");float rare=(seen_[k][Rare]+seen_[k][Dread]+seen_[k][Fused])/n;if(k==0||k==5||k==10){grows&=rare>=up;up=rare;}}
  SAY(grows&&seen_[0][Rare]==0,"rare marks come later, and more often the deeper you go");}
 // Seeded runs: thousands of whole drafts.
 int full=0,fusedN=0,scarce=0,identical=0;long hands=0;int seen[Count+Fusions]{};
 for(int solo=0;solo<2;solo++)for(int s=0;s<6000;s++){
  Build b;b.rng=hash1(s*2+solo+77);b.alone=solo;unsigned r=hash1(s*31+5);unsigned char last[3]={none,none,none};int wait=0;
  while(true){
   b.progress=60000;b.progressOffer(61,solo);if(!b.pending)break;hands++;int n=b.offered();if(n<3)scarce++;
   if(b.level==0){SAY(familyOf(b.option[0])<=Empty||familyOf(b.option[0])==Streak,"first slot attacks");SAY(familyOf(b.option[1])==Defense||familyOf(b.option[1])==Move,"second slot survives or moves");SAY(familyOf(b.option[2])!=familyOf(b.option[0])&&familyOf(b.option[2])!=familyOf(b.option[1]),"third looks elsewhere");}
   bool up=false,canUp=false,canFus=false,part=false,canPart=false;for(int k=0;k<Count;k++){canUp|=b.has(k)&&b.rank(k)<3;canPart|=!b.has(k)&&b.legal(k,solo)&&b.partner(k)>=0;}for(int f=0;f<Fusions;f++)canFus|=b.legalFusion(f);
   for(int i=0;i<n;i++){int o=b.option[i];seen[o]++;SAY(b.allowed(o,solo),"offer is legal");up|=o<Count&&b.has(o);part|=o<Count&&!b.has(o)&&b.partner(o)>=0;
    if(o<Count&&!b.has(o)){if(cards[o].gate==Branch)SAY(b.level>=2&&b.master(~0u),"no early branch");if(cards[o].gate==Advanced)SAY(b.level>=3&&b.master(cards[o].needs),"no early ultimate");}
    if(o>=Count)SAY(b.level>=5,"no early fusion");for(int j=0;j<i;j++)SAY(b.option[j]!=o,"no duplicate");}
   if(b.level&&canUp)SAY(up,"a rank-up is always there");
   wait=canPart&&!part?wait+1:0;SAY(wait<2||canFus,"a feasible partner within two hands");
   bool same=n==3;for(int i=0;i<3;i++){bool f=false;for(int j=0;j<3;j++)f|=b.option[i]==last[j];same&=f;}int legal=0;for(int k=0;k<Count;k++)legal+=b.legal(k,solo);if(same&&legal>3)identical++;memcpy(last,b.option,3);
   r=hash1(r+1);SAY(b.choose(b.serial,r%n),"choice accepted");SAY(b.sound()&&b.distinct()<=maxCards&&b.level<=maxPicks,"state stays sound");
  }
  full+=b.level==maxPicks;fusedN+=b.fusion!=none;
 }
 printf("12000 random drafts: %ld hands, %d reached ten picks, %d fused, %d short hands, %d repeated hands\n",hands,full,fusedN,scarce,identical);
 SAY(identical<hands/500,"hands do not repeat");
 for(int k=0;k<Count+Fusions;k++)SAY(seen[k],"%s is offered in some run",k<Count?cards[k].name:pairs[k-Count].name);
 {Build b;b.alone=false;b.set(Vampire,2);b.level=2;b.rng=9;b.progress=60000;b.progressOffer(61,false);b.option[0]=Sacrifice;unsigned t=b.serial;b.progressOffer(.1f,true);bool clean=true;for(int i=0;i<b.offered();i++)clean&=b.option[i]!=Sacrifice;SAY(clean&&b.serial!=t&&b.rank(Vampire)==2,"a lost squad redraws the hand and keeps the build");}
 {Deck d;d.set(Inferno,1);d.level=1;SAY(d.sound(),"plain state");d.level=2;SAY(!d.sound(),"forged level");d.level=2;d.set(Venom,1);SAY(!d.sound(),"forged pair of elements");Deck e;e.fusion=0;e.level=1;SAY(!e.sound(),"forged fusion");}
 printf("deck: %d checks, %d failed\n",checks,bad);return bad!=0;
}
