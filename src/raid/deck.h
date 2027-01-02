#pragma once
// The hidden tree. One definition per card holds its gate, its exclusive
// group, its numbers and the words printed for every rank. Card ids and
// fusion ids are part of the wire format: add at the end, never reorder.
#include <cstdint>
#include <cstring>
namespace gifts {
enum Id {
 Frenzy,Executioner,HollowPoint,Piercing,Ricochet,DoubleTap,
 Inferno,Venom,Thunder,Frostbite,Corrosion,Volatile,
 Breakwater,Hellgate,Static,BloodMoon,Ghost,Aftershock,
 Thorns,IronSkin,Vampire,SecondWind,Sanctuary,Retaliation,
 Haste,Featherweight,Momentum,Trailblazer,Thunderstep,Phantom,
 Bloodlust,Reaper,Deadeye,Harvest,Rampage,Overkill,
 GravityWell,Meteor,Judgement,Necromancy,SpectralTwin,TimeFracture,
 Brotherhood,FieldMedic,Guardian,WarCry,Sacrifice,LastStand,
 SteadyHand,QuickHands,Headhunter,StoppingPower,Count
};
enum Family {Gun,Element,Empty,Defense,Move,Streak,Major,Support,Families};
constexpr Family familyOf(int id){return id>LastStand?Gun:Family(id/6);} // what came later belongs to the gun
enum Gate : unsigned char {Starter,Branch,Advanced};
enum Group : unsigned char {Free,Elemental,Path,Armor,Specialty,Power,Response,Groups};
constexpr unsigned of(int f){return 1u<<f;}
// Keep the retired powers available to the offline test and capture tools only.
#ifdef VEYRA_OFFLINE_ELEMENTS
static bool wild=false;
#else
static constexpr bool wild=false;
#endif
constexpr bool charged(int k){return k==Inferno||k==Thunder||k==Hellgate||k==Static||k==Trailblazer||k==Thunderstep||k==Meteor||k==Judgement;}
// needs: families of which one card must stand at rank II for an Advanced card.
struct Card {
 const char *name;Gate gate;Group group;unsigned needs;
 const char *hint[3];
 float a[3],b[3]; // what the ranks change, read through val() and alt()
 bool crew=false;   // means nothing without a friend, so solo never sees it
};
static constexpr Card cards[]={
 {"Frenzy",Starter,Free,0,{"Fire 20% faster","Fire 40% faster","Fire 60% faster"},{.20f,.40f,.60f},{}},
 {"Executioner",Starter,Free,0,{"Shots hit 25% harder","Shots hit 50% harder","Shots hit 75% harder"},{.25f,.50f,.75f},{}},
 {"Hollow Point",Starter,Free,0,{"Heavies take 40% more","Heavies take 80% more","Heavies take 120% more"},{.40f,.80f,1.20f},{}},
 {"Piercing",Starter,Path,0,{"Punch through 2 more","Punch through 3 more","4 more at full force"},{2,3,4},{.87f,.94f,1.f}},
 {"Ricochet",Starter,Path,0,{"Bounce to 1 more target","Bounce to 2 more targets","Bounce to 3 more targets"},{8,10,12},{1,2,3}},
 {"Double Tap",Starter,Path,0,{"Every 5th shot echoes","Every 3rd shot echoes","Every 2nd shot echoes"},{5,3,2},{}},

 {"Inferno",Starter,Elemental,0,{"Hits set cloth alight","Burn lasts longer","Steady fire burns hotter"},{3,4.5f,4.5f},{34,34,56}},
 {"Venom",Starter,Elemental,0,{"Hits poison","Poison jumps once","Poison jumps twice"},{0,1,2},{4,4,4.5f}},
 {"Thunder",Starter,Elemental,0,{"Jump to one","Jump to two","Jump to three"},{1,2,3},{50,60,70}},
 {"Frostbite",Starter,Elemental,0,{"Hits chill and slow","Four hits freeze","Three hits freeze"},{0,4,3},{2.25f,2.25f,2.7f}},
 {"Corrosion",Starter,Free,0,{"Hits soften, 2 stacks","Hits soften, 4 stacks","Hits soften, 6 stacks"},{2,4,6},{.07f,.07f,.07f}},
 {"Volatile",Branch,Free,0,{"Every 6th kill bursts","Every 5th kill bursts","Every 4th kill bursts"},{6,5,4},{90,115,145}},

 {"Breakwater",Starter,Response,0,{"Empty: shove 4 m","Shove reaches 6 m","Shove reaches 9 m"},{4,6,9},{38,58,82}},
 {"Hellgate",Branch,Response,0,{"Empty: two hot fissures","Fissures form an arc","The arc burns longer"},{2,5,7},{3.4f,3.8f,5.5f}},
 {"Static",Starter,Response,0,{"Empty: jolt within 3.5 m","The jolt holds longer","The jolt reaches 7 m"},{3.5f,4.5f,7},{.95f,1.7f,2.2f}},
 {"Blood Moon",Starter,Response,0,{"Empty: heal 2 per kill","Empty: heal 4 per kill","Empty: heal 6 per kill"},{2,4,6},{16,28,40}},
 {"Ghost",Branch,Response,0,{"Empty: unseen for 1 s","Empty: unseen for 2 s","Empty: unseen for 3 s"},{1,2,3},{}},
 {"Aftershock",Branch,Response,0,{"Empty: next 2 hit harder","Empty: next 3 hit harder","Empty: next 5 hit harder"},{2,3,5},{1,1.1f,1.25f}},

 {"Thorns",Starter,Armor,0,{"Close foes get hurt","Reaches further","Staggers them too"},{2.4f,3.2f,3.6f},{0,0,.55f}},
 {"Iron Skin",Starter,Armor,0,{"Take 12% less","Take 24% less","Take 36% less"},{0.12f,0.24f,0.36f},{}},
 {"Vampire",Starter,Free,0,{"Kills restore 3 health","Kills restore 5 health","Kills restore 8 health"},{3,5,8},{}},
 {"Second Wind",Advanced,Free,of(Defense),{"Once: survive with 45 health","Once: survive with 65 health","Once: survive with 85 health"},{45,65,85},{}},
 {"Sanctuary",Branch,Free,0,{"A shield of 24 returns","A shield of 32 returns","A shield of 40 returns"},{24,32,40},{14,12,10}},
 {"Retaliation",Starter,Armor,0,{"Hurt: stagger them","Hurt: wound them too","Reaches wider"},{3,3,4.8f},{0,65,90}},

 {"Haste",Starter,Free,0,{"Move 8% faster","Move 16% faster","Move 24% faster"},{0.08f,0.16f,0.24f},{}},
 {"Featherweight",Starter,Free,0,{"Leap 12% higher","Leap 24% higher","Leap 36% higher"},{0.12f,0.24f,0.36f},{}},
 {"Momentum",Starter,Free,0,{"Sprint: next shot +30%","Sprint: next shot +60%","Sprint: next shot +90%"},{0.30f,0.60f,0.90f},{}},
 {"Trailblazer",Branch,Specialty,0,{"Sprint leaves embers","A longer trail","Hotter footprints"},{1.5f,2.5f,2.5f},{32,32,55}},
 {"Thunderstep",Branch,Specialty,0,{"Hard landings stagger","Landings wound","Landings reach 6 m"},{3.4f,4.2f,6},{0,75,110}},
 {"Phantom",Branch,Specialty,0,{"Headshot: slip away 1 s","Headshot: slip away 1.7 s","Headshot: slip away 2.4 s"},{1,1.7f,2.4f},{}},

 {"Bloodlust",Starter,Free,0,{"Streaks fire 12% faster","Streaks fire 24% faster","Streaks fire 36% faster"},{0.12f,0.24f,0.36f},{}},
 {"Reaper",Branch,Free,0,{"Cull the weak: 14 kills","Cull the weak: 12 kills","Cull the weak: 10 kills"},{14,12,10},{.35f,.40f,.45f}},
 {"Deadeye",Branch,Free,0,{"5 headshots: one bursts","4 headshots: one bursts","3 headshots: one bursts"},{5,4,3},{135,165,200}},
 {"Harvest",Starter,Free,0,{"3 kills: reload 20% faster","3 kills: reload 40% faster","3 kills: reload 60% faster"},{0.20f,0.40f,0.60f},{}},
 {"Rampage",Starter,Free,0,{"Streaks hit up to 15% harder","Streaks hit up to 30% harder","Streaks hit up to 45% harder"},{0.15f,0.30f,0.45f},{}},
 {"Overkill",Branch,Free,0,{"Carry 35% of excess","Carry 55% of excess","Carry 80% of excess"},{.35f,.55f,.80f},{65,95,130}},

 {"Gravity Well",Advanced,Power,of(Element),{"A hit pulls foes in","The pull lasts longer","The pull reaches 7 m"},{4,4.5f,7},{1.4f,2.3f,2.5f}},
 {"Meteor",Advanced,Power,of(Move)|of(Streak),{"6-kill streak: a strike","The strike lands wider","Embers linger after it"},{3.2f,4.8f,4.8f},{190,235,275}},
 {"Judgement",Advanced,Power,of(Gun)|of(Element),{"Lightning picks the worst","It strikes harder","It strikes sooner"},{180,260,300},{10,9,6}},
 {"Necromancy",Advanced,Power,of(Element)|of(Defense),{"One rises for 6 s","One rises for 9 s","One rises for 12 s"},{6,9,12},{}},
 {"Spectral Twin",Advanced,Power,of(Gun),{"A twin fires for 3 s","The twin stays 5 s","The twin hits harder"},{3,5,5},{.5f,.5f,.75f}},
 {"Time Fracture",Advanced,Power,of(Defense)|of(Move),{"Low health: slow them 2 s","Low health: slow them 3.5 s","Low health: slow them 5 s"},{2,3.5f,5},{}},

 {"Brotherhood",Starter,Free,0,{"Hit 10% harder together","Hit 20% harder together","Hit 30% harder together"},{0.10f,0.20f,0.30f},{}},
 {"Field Medic",Starter,Free,0,{"Kills heal friends 2","Kills heal friends 4","Kills heal friends 6"},{2,4,6},{}},
 {"Guardian",Branch,Free,0,{"Shield the weakest, 24","Shield the weakest, 32","Shield the weakest, 40"},{24,32,40},{12,11,10}},
 {"War Cry",Branch,Free,0,{"Streak: squad fires fast 2 s","Streak: squad fires fast 3 s","Streak: squad fires fast 4 s"},{2,3,4},{.16f,.16f,.16f}},
 {"Sacrifice",Branch,Free,0,{"Low health: squad heals 10","Low health: squad heals 17","Low health: squad heals 24"},{10,17,24},{},true},
 {"Last Stand",Advanced,Free,of(Support)|of(Defense),{"Last one up: +16%","Last one up: +32%","Last one up: +48%"},{0.16f,0.32f,0.48f},{.12f,.18f,.24f}},
 // Felt with the very next shot
 {"Steady Hand",Starter,Free,0,{"Guns kick 40% less","Guns kick 60% less","Guns kick 80% less"},{.4f,.6f,.8f},{}},
 {"Quick Hands",Starter,Free,0,{"Reload 30% faster","Reload 60% faster","Reload 90% faster"},{0.30f,0.60f,0.90f},{}},
 {"Headhunter",Branch,Free,0,{"Headshot kill: half a mag","Headshot kill: a full mag","Any headshot: a full mag"},{.5f,1,1},{0,0,1}},
 {"Stopping Power",Starter,Free,0,{"Shots knock them back","Shots stop them running","Shots throw them back"},{1.8f,3,4.2f},{.26f,.42f,.55f}}
};
static_assert(sizeof cards/sizeof *cards==Count&&Count==52);
enum Fusion {Supernova,ChainReaction,Shatter,PlagueCore,SolarFlare,BloodGod,
 Armageddon,FiringSquad,ElectricField,Hellhound,Railgun,Singularity,Fusions};
struct Pair {Id a,b;const char *name,*hint;};
static constexpr Pair pairs[]={
 {Inferno,Volatile,"Supernova","The burning dead light others"},
 {Thunder,Ricochet,"Chain Reaction","Rebounds carry current"},
 {Frostbite,Executioner,"Shatter","The frozen break into shards"},
 {Venom,GravityWell,"Plague Core","The pull shares its poison"},
 {Breakwater,Hellgate,"Solar Flare","The shove sets ground alight"},
 {Vampire,Bloodlust,"Blood God","Streaks heal more and quicken you"},
 {Thunderstep,Meteor,"Armageddon","Hard landings call three strikes"},
 {SpectralTwin,DoubleTap,"Firing Squad","The twin fires from both sides"},
 {Thorns,Static,"Electric Field","Close attackers seize up"},
 {Necromancy,Inferno,"Hellhound","The risen strike with fire"},
 {Piercing,Thunder,"Railgun","One charged line through them all"},
 {GravityWell,Volatile,"Singularity","The pull ends in a blast"}
};
static_assert(sizeof pairs/sizeof *pairs==Fusions);
static const char* const numerals[]={"","I","II","III"};
using armed::V3;

// ---- Limits, in one place --------------------------------------------------------
constexpr int maxPicks=12,maxCards=5,fusionPick=6,branchPick=2,advancedPick=4;
constexpr float pickGap=22;            // active seconds between one choice and the next hand
constexpr float rateCap=.70f,harmCap=1.f,situationCap=2.75f;
constexpr int unitKill=4,unitAssist=2,unitPost=40;  // progress counts quarters
// Ground gained towards the cave with nothing hunting the squad is worth a kill
// every so many metres. Each metre counts once in a run.
constexpr float quietStep=13,quietReach=40;
// The squad earns together and evenly: the first vision after six kills between
// them, and one more for every sixteen after that. More hands, more to do.
static constexpr int threshold[maxPicks]={6,22,38,54,70,86,102,118,134,150,166,182};
static float crowdShare=1; // how much each of these is worth for a squad of this size
// How rare a mark is: how deep it lies, and how far it has already been taken.
enum Tier{Common,Uncommon,Rare,Dread,Fused,Tiers};
inline float tierOdds(int tier,int level){static const float base_[]={1.f,.50f,.15f,.035f,1},rise_[]={-.035f,.045f,.065f,.055f,0};return std::max(.02f,base_[tier]+rise_[tier]*level);}
constexpr unsigned char none=255;

struct Deck{
 unsigned serial=0;
 unsigned char packed[(Count+3)/4]{};       // two bits a card
 unsigned char option[3]{none,none,none}; // a card id, or Count + a fusion
 unsigned char pending=0,level=0,fusion=none;
 unsigned short progress=0;
 int damageBonus()const{return 12*(level/4);}
 int rank(int k)const{return packed[k>>2]>>(2*(k&3))&3;}
 void set(int k,int r){auto& p=packed[k>>2];int s=2*(k&3);p=(unsigned char)((p&~(3<<s))|(r&3)<<s);}
 bool has(int k)const{return rank(k)>0;}
 bool fused(int f)const{return fusion==f;}
 float val(int k)const{int r=rank(k);return r?cards[k].a[r-1]:0;}
 float alt(int k)const{int r=rank(k);return r?cards[k].b[r-1]:0;}
 int distinct()const{int n=0;for(int k=0;k<Count;k++)n+=has(k);return n;}
 int spent()const{int n=fusion!=none;for(int k=0;k<Count;k++)n+=rank(k);return n;}
 bool master(unsigned families)const{for(int k=0;k<Count;k++)if((families>>familyOf(k)&1)&&rank(k)>=2)return true;return false;}
 int offered()const{if(!pending)return 0;int n=0;while(n<3&&option[n]!=none)n++;return n;}
 // An owned card in the same group shuts the rest of it. The one way round is
 // Breakwater with Hellgate, once whichever came first stands at rank II.
 bool shut(int k)const{
  auto g=cards[k].group;if(g==Free)return false;
  for(int j=0;j<Count;j++)if(j!=k&&has(j)&&cards[j].group==g){
   bool flare=(k==Breakwater&&j==Hellgate)||(k==Hellgate&&j==Breakwater);
   if(!flare||rank(j)<2)return true;
  }
  return false;
 }
 bool legal(int k,bool solo)const{
  if(k<0||k>=Count||level>=maxPicks||(!wild&&charged(k)))return false;
  int r=rank(k);if(r)return r<3;
  auto& c=cards[k];
  if(distinct()>=maxCards||shut(k)||(solo&&c.crew))return false;
  if(c.gate==Starter)return true;
  if(c.gate==Branch)return level+1>=branchPick&&master(~0u);
  return level+1>=advancedPick&&master(c.needs);
 }
 bool legalFusion(int f)const{
  return f>=0&&f<Fusions&&fusion==none&&level<maxPicks&&level+1>=fusionPick&&
   (wild||(!charged(pairs[f].a)&&!charged(pairs[f].b)))&&rank(pairs[f].a)>=2&&rank(pairs[f].b)>=2;
 }
 bool allowed(int o,bool solo)const{return o>=Count?legalFusion(o-Count):legal(o,solo);}
 int partner(int k)const{ // the owned card this one could later be joined to
  if(fusion!=none)return -1;
  for(auto& p:pairs){if(p.a==k&&has(p.b))return p.b;if(p.b==k&&has(p.a))return p.a;}
  return -1;
 }
 bool sound()const{ // what may arrive over the wire
  if(level>maxPicks||pending>1||distinct()>maxCards||spent()!=level||progress>60000)return false;
  if(!wild)for(int k=0;k<Count;k++)if(charged(k)&&has(k))return false;
  if(fusion!=none&&(fusion>=Fusions||rank(pairs[fusion].a)<2||rank(pairs[fusion].b)<2))return false;
  for(auto g=int(Elemental);g<Groups;g++){
   int n=0;for(int k=0;k<Count;k++)n+=has(k)&&cards[k].group==g;
   bool flare=g==Response&&n==2&&has(Breakwater)&&has(Hellgate);
   if(n>1&&!flare)return false;
  }
  if(pending)for(int i=0;i<3;i++){
   if(option[i]==none)continue;
   if(option[i]>=Count+Fusions||!allowed(option[i],false))return false;
   for(int j=0;j<i;j++)if(option[j]==option[i])return false;
  }
  return true;
 }
};
static_assert(sizeof(Deck)==28);

struct Build:Deck{
 double damageDealt=0; // Actual zombie health removed, including fractional damage.
 void recordDamage(float before,float after){
  if(active&&before>0&&after<before)damageDealt+=before-std::max(0.f,after);
 }
 unsigned kills[armed::gunsN]{},rng=123,events=0,eligible=0,volleys=0;
 int total=0,heads=0,streak=0,charges=0,mag[armed::gunsN]{},expended[armed::gunsN]{},gun=0,bursts=0,reaped=0;
 float hp=100,shield=0,regen=0,down=0,grace=0,chain=0,haste=0,harvest=0,
       ghost=0,phase=0,charge=0,slow=0,retort=0,well=0,barrier=0,guardian=0,
       trail=0,thorns=0,judgement=0,twin=0,echo=0,raise=0,sacrifice=0,time=0,
       high=0,payoff=0,boost=1,situation=1,fire=1,excess=0,rest=0,mend=24,field=0,calledFor=0,brace=0;
 bool second=false,active=false,sprinting=false,air=false,wasAir=false,
      primed=false,wasStep=false,low=false,stand=false,alone=true;
 V3 at,lastStep;
 unsigned char declined[Count+Fusions]{},fed[armed::gunsN]{},lastHand[3]{none,none,none};
 bool fedKnown=false;       // a guest has heard how often its guns were fed
 int overdue=0;             // hands since a feasible partner was last shown
 float sinceOffer=0,took[maxPicks]{};
 unsigned roll(){rng=hash1(rng+0x9e3779b9u);return rng;}
 // The legal pool comes first and weights second. An empty slot stays empty.
 int pull(const unsigned char* used,int n,int which,unsigned families=~0u){
  float w[Count],sum=0;
  for(int k=0;k<Count;k++){
   w[k]=0;
   if(!legal(k,alone)||!(families>>familyOf(k)&1))continue;
   bool taken=false;for(int i=0;i<n;i++)taken|=used[i]==k;
   if(taken)continue;
   if(which==5&&cards[k].group!=Path)continue;         // an opening choice that changes the shot itself
   if(which==1&&!has(k))continue;                       // a rank to raise
   if(which==2&&(has(k)||(partner(k)<0&&!opens(k))))continue; // a partner, or a way to one
   if(which==3&&has(k))continue;                        // something else
   if(which==4&&(has(k)||partner(k)<0))continue;
   w[k]=tierOdds(tierOf(k),level)/(1+declined[k])*(familyOf(k)==Gun?1.35f:1.f); // what is felt with the next shot comes up more
   if(which==2&&partner(k)>=0)w[k]*=3;
   if(which==3){bool near_=false;for(int j=0;j<Count;j++)near_|=has(j)&&familyOf(j)==familyOf(k);w[k]*=near_?.7f:1.f;}
   sum+=w[k];
  }
  if(sum<=0)return none;
  float at_=sum*float(roll()%100000)/100000.f;
  for(int k=0;k<Count;k++)if(w[k]>0&&(at_-=w[k])<0)return k;
  for(int k=Count-1;k>=0;k--)if(w[k]>0)return k;
  return none;
 }
 // A starter whose family unlocks a major power that joins with something owned.
 bool opens(int k)const{
  for(auto& p:pairs)for(int side=0;side<2;side++){
   int mine=side?p.b:p.a,want=side?p.a:p.b;
   if(!wild&&charged(want))continue;
   if(has(mine)&&!has(want)&&cards[want].gate==Advanced&&!shut(want)&&!master(cards[want].needs)&&(cards[want].needs>>familyOf(k)&1))return true;
  }
  return false;
 }
 bool deal(){
  unsigned char hand[3]={none,none,none};int n=0;
  auto add=[&](int o){if(o!=none&&n<3)hand[n++]=o;};
  for(int attempt=0;attempt<6;attempt++){
   n=0;hand[0]=hand[1]=hand[2]=none;
   if(!level){
    add(pull(hand,n,5,of(Gun)));
    add(pull(hand,n,0,of(Defense)|of(Move)));
    unsigned rest_=~0u;for(int i=0;i<n;i++)rest_&=~of(familyOf(hand[i]));
    add(pull(hand,n,0,rest_));
   }else{
    // Every pair that is ready competes for real. One that was turned down
    // twice comes back every other hand instead of blocking a slot for good.
    int ready[Fusions],m=0;for(int f=0;f<Fusions;f++)if(legalFusion(f)&&(declined[Count+f]<2||(serial&1)))ready[m++]=f;
    for(int i=0;i<m&&n<2;i++){int j=i+roll()%(m-i);std::swap(ready[i],ready[j]);add(Count+ready[i]);}
    add(pull(hand,n,1));
    // Overdue means the partner itself, not a card on the way to one.
    int missing=overdue>=1?pull(hand,n,4):int(none);
    if(missing==none&&roll()%100<60)missing=pull(hand,n,2);
    add(missing);
    add(pull(hand,n,3));
   }
   while(n<3){int k=pull(hand,n,0);if(k==none)break;add(k);}
   auto same=[&]{for(int i=0;i<3;i++){bool f=false;for(int j=0;j<3;j++)f|=hand[i]==lastHand[j];if(!f)return false;}return true;};
   if(!same())break;
  }
  if(!n){pending=0;return false;}
  bool shown=false,possible=false;
  for(int k=0;k<Count;k++)possible|=!has(k)&&legal(k,alone)&&partner(k)>=0;
  for(int i=0;i<n;i++)shown|=hand[i]<Count&&!has(hand[i])&&partner(hand[i])>=0;
  overdue=possible&&!shown?overdue+1:0;
  memcpy(option,hand,3);memcpy(lastHand,hand,3);++serial;pending=1;sinceOffer=0;
  return true;
 }
 bool due()const{return !pending&&level<maxPicks&&progress>=threshold[level]*unitKill*crowdShare&&(!level||rest>=pickGap);}
 // Called as active mission time passes, on the host alone.
 void progressOffer(float dt,bool solo){
  wait(dt,solo);
  if(due())deal();
 }
 bool choose(unsigned ticket,int n){
  if(!pending||serial!=ticket||n<0||n>=offered()||!allowed(option[n],alone))return false;
  int o=option[n];
  for(int i=0;i<offered();i++)if(i!=n&&declined[option[i]]<8)declined[option[i]]++;
  if(o>=Count)fusion=(unsigned char)(o-Count);else set(o,rank(o)+1);
  took[level]=rest;++level;pending=0;rest=0;
  option[0]=option[1]=option[2]=none;return true;
 }

 int tierOf(int option)const{return option>=Count?int(Fused):std::min(int(Dread),int(cards[option].gate)+rank(option));}
 // Time passes for everyone; the host deals to the whole squad at once.
 void wait(float dt,bool solo){rest+=dt;sinceOffer+=dt;bool changed=alone!=solo;alone=solo;if(pending&&changed)for(int i=0;i<offered();i++)if(!allowed(option[i],alone)){pending=0;deal();break;}}
 void gain(int quarters){progress=(unsigned short)std::min(60000,int(progress)+quarters);}
};
static Build party[4];
static int local=0,owner=0;
static Build& self(){return party[local];}
static bool running=false,client=false;
// Ground won by whoever is furthest ahead, paid to all of them once.
struct Trail_{float nearest=-1,quiet=0;int won(float distance,bool unheard){if(nearest<0)nearest=distance;float w=nearest-distance;if(w<=0)return 0;nearest=distance;if(!unheard||w>12)return 0;quiet+=w;int n=int(quiet/quietStep);quiet-=n*quietStep;return n*unitKill;}};
static Trail_ ground_;
static void reset(unsigned seed_,bool playing){
 local=owner=0;running=playing;client=false;ground_=Trail_();crowdShare=1;
 for(int i=0;i<4;i++){party[i]=Build{};party[i].rng=hash1(seed_+i);party[i].active=playing&&!i;}
}
static bool holding(){if(!running)return false;for(auto& b:party)if(b.active&&b.pending)return true;return false;}
static void earn(int quarters){for(auto& b:party)if(b.active)b.gain(quarters);}
static bool down(){return running&&self().hp<=0;}
static float rate(){return running?self().fire:1;}
static float kick(){return running?1-self().val(SteadyHand):1;}
// Rounds put back by a headshot. `share` of a magazine, never past full.
static void (*fedElsewhere)(int who,int gun,float share)=nullptr; // the host's count of a guest's rounds
static float speed(){auto& b=self();return down()?0:running?1+b.val(Haste)+.12f*(b.fused(BloodGod)&&b.chain>0&&b.streak>=3):1;}
static float lift(){return running?1+self().val(Featherweight):1;}
// The place a round struck, so that every effect starts where it really did.
struct Contact{V3 at,normal;int bone;};
static void (*beginShot)(V3,V3,int)=nullptr;
static void (*endShot)(int,bool)=nullptr;
static void (*impact)(int,bool,float,const Contact&)=nullptr;
static float (*damage)(int)=nullptr;
}
