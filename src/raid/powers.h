#pragma once
// What the powers do. Runs on the host alone. Every wound knows the attack that
// began it, how many steps removed it is, and whom that attack already reached,
// so nothing can set itself off again or be paid for twice.
#include "effects.h"
#include "flare.h"
namespace gifts {
using raid::lives;
using horde::zed;
using horde::Zed;
constexpr int maxDepth=2,maxVictims=8;
constexpr float assistWindow=6,assistShare=.20f;
static float now_=0;                         // active seconds of this run, host only
struct Status{
 unsigned gen=0;float burn=0,heat=0,poison=0,frozen=0,chill=0,acid=0,hop=0,near_=0;
 int ice=0,stacks=0,hops=0,hits=0,burnBy=0,burnGun=0,burnDepth=0,venomBy=0,venomGun=0,venomDepth=0,iceBy=0;
 unsigned burnRoot=0,venomRoot=0,volley=0,burst=0;bool dead=false;
 float dealt[4]{},when[4]{-99,-99,-99,-99},held[4]{-99,-99,-99,-99};int tools[4]{};
};
static Status states[horde::most];
static Status& status(Zed& z){auto& s=states[&z-zed];if(s.gen!=z.gen){s=Status{};s.gen=z.gen;}return s;}
// ---- Attacks and their reach ---------------------------------------------------------
struct Chain{unsigned id=0;int n=0;unsigned hit[maxVictims]{};};
static Chain chains[96];static unsigned attack=0;
static unsigned root=0;static int depth=0;   // the attack now being resolved
static unsigned begin_(){++attack;chains[attack%96]=Chain{attack};return attack;}
static bool admit(Zed& z){                   // one more body for this attack, or no
 auto& c=chains[root%96];if(c.id!=root)return false; // so old that its record is gone
 for(int i=0;i<c.n;i++)if(c.hit[i]==z.gen)return false;
 if(c.n>=maxVictims)return false;c.hit[c.n++]=z.gen;return true;
}
struct Scope{unsigned r;int d,o;Scope(unsigned r_,int d_,int o_):r(root),d(depth),o(owner){root=r_;depth=d_;owner=o_;}~Scope(){root=r;depth=d;owner=o;}};
struct Area{V3 at;float left=0;int kind=0,who=0,gun=0;float r=0,dps=0,span=0;unsigned root=0;int depth=0;unsigned char fused=0;};
static Area zones[64];static unsigned zone=0;static unsigned zoneDrops=0;
static float cadence=0;
struct Ally{int index=-1;unsigned gen=0;float left=0,bite=0;};
static Ally allies[4];
static bool hunting_();
static void (*farHit)(int,bool)=nullptr;               // a guest's shot landed later than it was fired
static void remoteHit(int who,bool dead){if(farHit)farHit(who,dead);}
static int living(){int n=0;for(auto& b:party)n+=b.active&&b.hp>0;return n;}
static int members(){int n=0;for(auto& b:party)n+=b.active;return n;}
// Separate from card and respawn grace. The session clears this on
// the first valid input, slot replacement or leaving multiplayer.
static bool linkGrace[4]{};
static int nearestPlayer(V3 at,bool hide=true){
 float best=1e9f;int id=-1;
 for(int i=0;i<4;i++){
  auto& b=party[i];if(!b.active||b.hp<=0||linkGrace[i]||(hide&&(b.ghost>0||(b.phase>0&&b.sprinting))))continue;
  float d=size((i==local?raid::me():b.at)-at);if(d<best){best=d;id=i;}
 }
 return id;
}
static V3 target(V3 p){int i=nearestPlayer(p);return i<0?p+V3{0,8,0}:i==local?raid::me():party[i].at;}
static void heal(Build& b,float n){if(b.active&&b.hp>0)b.hp=mn(100,b.hp+n);}
// Everything a kill gives back comes out of one purse that refills slowly.
static float restore(Build& b,float n){if(!b.active||b.hp<=0||b.hp>=100)return 0;n=mn(n,mn(b.mend,100-b.hp));b.mend-=n;b.hp+=n;return n;}
static bool last(const Build& b){return b.has(LastStand)&&b.stand;}
static V3 chest(Zed& z){return z.p+V3{0,1.09f*z.tall,0};}
static V3 core(Zed& z){return z.b[horde::Chest].p;}
static bool hostile(Zed& z){return lives(z)&&z.mind.friendId<0;}
static bool clear(V3 a,V3 b){float d=size(b-a);return d<.7f||armed::trace(a,unit(b-a),d).far>d-.12f;}
static bool open_(V3 p){return !(inRock(p.x,p.z)&&hollows::stand(p.x,p.z,p.y+.5f).under);} // sky overhead
static Zed* closest(V3 at,float reach,Zed* skip=nullptr,bool toughest=false){
 Zed* best=nullptr;float score=0;
 for(auto& z:zed)if(&z!=skip&&hostile(z)){
  float r=size(chest(z)-at);if(r>=reach)continue;
  float value=toughest?z.hp:reach-r;if(value>score||(value==score&&best&&z.gen<best->gen)){score=value;best=&z;}
 }
 return best;
}
// The nearest few in a circle that can be reached from its middle, near ones first.
static int around(V3 p,float r,Zed** out,int most_,bool seen=true){
 struct Q{float d;Zed* z;};static Q q[horde::most];int n=0;
 for(auto& z:zed)if(hostile(z)){float d=size(z.p-p);if(d<r)q[n++]={d,&z};}
 std::sort(q,q+n,[](const Q& a,const Q& b){return a.d<b.d||(a.d==b.d&&a.z->gen<b.z->gen);});
 int m=0;for(int i=0;i<n&&m<most_;i++)if(!seen||clear(p+V3{0,.7f,0},chest(*q[i].z)))out[m++]=q[i].z;return m;
}
static void touched(Zed& z,float hurt_,int gun,bool control=false){
 auto& s=status(z);if(now_-s.when[owner]>assistWindow)s.dealt[owner]=0;
 s.dealt[owner]+=hurt_;s.when[owner]=now_;s.tools[owner]=gun;if(control)s.held[owner]=now_;
}
static void fireOn(Zed& z,int gun,float span,float dps,V3 at,int bone){
 auto& s=status(z);if(waterAt(z.p.x,z.p.z)>core(z).y)return;
 bool fresh=s.burn<=0;
 if(fresh||dps>=s.heat){s.burnBy=owner;s.burnGun=gun;s.burnRoot=root;s.burnDepth=depth;}
 s.heat=fresh?dps:mx(s.heat,dps);s.burn=mx(span,s.burn);z.mind.burn=s.burn;touched(z,0,gun,true);
 if(fresh)emit(Ignite,at,{},Count,bone,int(&z-zed),dps>30?2:1);
}
static void poison(Zed& z,int gun,float span,int hops){
 auto& s=status(z);if(s.poison<=0||span>s.poison){s.venomBy=owner;s.venomGun=gun;s.venomRoot=root;s.venomDepth=depth;s.poison=span;s.hops=hops;s.hop=1.05f;}
 z.sick=true;touched(z,0,gun,true);
}
static void area(V3 p,int kind,int gun,float span,float r,float dps,unsigned char fused_=0){
 Area* a=nullptr;for(auto& q:zones)if(q.left>0&&q.kind==kind&&kind==Print&&q.who==owner&&size(q.at-p)<.6f){q.left=mx(q.left,span);return;}
 for(int i=0;i<64&&!a;i++){auto& q=zones[(zone+i)%64];if(q.left<=0){a=&q;zone=(zone+i+1)%64;}}
 if(!a){++zoneDrops;for(auto& q:zones)if(q.kind==Print&&(!a||q.left<a->left))a=&q;if(!a)return;} // footprints give way, never a damaging circle
 *a={p,span,kind,owner,gun,r,dps,span,root,depth,fused_};
}
// ---- Things on their way ----------------------------------------------------------
// Fire needs time to cross the air, current jumps one body at a time.
enum Errand{Scald,Echo,Bounce,Hop};
struct Later{float in=0;int kind=0,body=0;unsigned gen=0;float harm=0;int gun=0,who=0;unsigned root=0;int depth=0;V3 at,dir;int bone=0,left=0;float reach=0;};
static Later later[320];static int laterN=0;static unsigned laterDrops=0;
static void send(float in,int kind,Zed& z,float harm,int gun,V3 at,V3 dir,int bone=horde::Chest,int left=0,float reach=0){
 if(laterN>=320){++laterDrops;return;}later[laterN++]={in,kind,int(&z-zed),z.gen,harm,gun,owner,root,depth,at,dir,bone,left,reach};
}
static void feed(int who,int gun,float share){
 if(who<0||who>3||gun<0||gun>=armed::gunsN||gun==armed::flame)return;
 if(who!=local){++party[who].fed[gun];if(fedElsewhere)fedElsewhere(who,gun,share);return;}
 int full=armed::guns[gun].mag;armed::rounds[gun]=std::max(armed::rounds[gun],std::min(full,armed::rounds[gun]+int(ceilf(full*share))));
 armed::locked[gun]=false;if(gun==armed::now)armed::refill=1;foley::send(foley::Action,.40f,1.25f,.1f,.3f,foley::Guns,2);
}
struct Death{V3 p,core,dir;int who,gun,index,burnBy,iceBy;unsigned gen,root;int depth;bool head,burn,frozen,direct;float dealt[4];float when[4],held[4],full;};
static Death deaths[horde::most];static int written=0,read=0;static unsigned deathDrops=0;
static void fatal(Zed& z,int gun,bool head,V3 dir,bool direct){
 auto& s=status(z);if(s.dead)return;s.dead=true;
 if(written-read>=horde::most){++deathDrops;return;}
 auto& d=deaths[written++%horde::most];d={z.p,core(z),dir,owner,gun,int(&z-zed),s.burnBy,s.iceBy,z.gen,root,depth,head,s.burn>0,s.frozen>0,direct,{},{},{},z.full};
 memcpy(d.dealt,s.dealt,sizeof d.dealt);memcpy(d.when,s.when,sizeof d.when);memcpy(d.held,s.held,sizeof d.held);
}
static bool wound(Zed& z,float harm,int gun,V3 from,float shove=2.2f){
 if(!hostile(z)||harm<=0)return false;
 touched(z,harm,gun);float prior=z.hp;z.hp-=harm;
 party[owner].recordDamage(prior,z.hp);
 if(z.hp>0)return false;
 V3 dir=unit(z.p-from);fatal(z,gun,false,dir,false);
 horde::drop(int(&z-zed),core(z),dir,shove);return true;
}
// Secondary harm: counts against the attack's eight, and stops there.
static bool spread(Zed& z,float harm,int gun,V3 from,float shove=2.2f){if(!hostile(z)||!admit(z))return false;wound(z,harm,gun,from,shove);return true;}
static void stagger(Zed& z,V3 from,float force,float span){
 float mass=z.body==horde::Brute?.42f:z.body==horde::Stout?.70f:1.f;V3 o=unit(V3{z.p.x-from.x,0,z.p.z-from.z});
 z.v=z.v+o*(force*mass);z.stun=mx(z.stun,span*(mass<.5f?.6f:1.f));V3 l=armed::man::yawQ(z.yaw).back().turn(o);z.flinch.hit({-l.z*force*.8f,0,-l.x*force*.6f});
 if(z.s==horde::Swipe){z.s=horde::Chase;z.t=-.3f;}
}
static bool ready(Build& b,float cool){if(b.payoff>0)return false;b.payoff=cool;return true;}
static void meteor(V3 at,int w,float in,float r,float harm,bool embers){
 V3 p=at;if(!open_(p))return;p.y=horde::floorOf(p.x,p.z,p.y+1);if(waterAt(p.x,p.z)>p.y+.8f)return;
 emit(Fall,p,{in,r,0},Meteor);area(p,Fall,w,in,r,harm,embers);
}
static void credit(const Death& d){ // one kill, whoever made it, brings all of them closer
 if(d.who<4&&party[d.who].active){auto& a=party[d.who];if(d.head&&d.direct&&a.has(Headhunter)&&!a.alt(Headhunter))feed(d.who,d.gun,a.val(Headhunter));++a.kills[d.gun];++a.total;++a.mag[d.gun];}
 earn(unitKill);
}
static void resolve(){
 // Secondary kills enter the queue once. Bound cascade work per update.
 for(int budget=48;read<written&&budget--;){
  auto d=deaths[read++%horde::most];auto& b=party[d.who];int w=d.gun;if(!b.active)continue;
  credit(d);Scope scope(d.root,d.depth,d.who);
  b.streak=b.chain>0?b.streak+1:1;b.chain=2.65f;
  if(d.head&&d.direct){
   ++b.heads;if(b.has(Deadeye)&&b.heads%int(b.val(Deadeye))==0){b.primed=true;if(owner==local)foley::send(foley::Focus,.30f,1,0,.2f,foley::Guns,2);}
   if(b.has(Phantom)){b.phase=b.val(Phantom);emit(Fray,b.at,{},Phantom);}
  }
  float want=b.val(Vampire)*(b.fused(BloodGod)&&b.streak>=3?2.f:1.f);
  if(want>0&&restore(b,want)>.2f)emit(Mend,d.core,b.at+V3{0,1.1f,0},Vampire);
  if(b.has(FieldMedic)){bool alone=members()==1;for(int i=0;i<4;i++){auto& a=party[i];if(!a.active||(&a==&b&&!alone)||size(a.at-b.at)>18||a.field>0)continue;
   if(restore(a,b.val(FieldMedic)*(alone?.6f:1.f))>.2f){a.field=.5f;emit(Mend,d.core,a.at+V3{0,1.1f,0},FieldMedic);}}}
  if(b.streak>=3){
   if(b.has(Harvest))b.harvest=4;
   if(b.has(WarCry)&&b.calledFor<=0){b.calledFor=11;for(int i=0;i<4;i++)if(party[i].active)party[i].haste=b.val(WarCry);foley::send(foley::Rally,.45f,1,0,.4f,foley::Guns,3);}
  }
  if(d.depth>=maxDepth)continue;
  depth=d.depth+1;
  if(b.has(Meteor)&&b.streak>=6&&b.streak%6==0&&b.well<=0){
   auto z=closest(d.p,17);V3 at=z?z->p:d.p;if(open_(at)){b.well=9;meteor(at,w,.85f,b.val(Meteor),b.alt(Meteor),b.rank(Meteor)>2);}
  }
  if(b.has(Reaper)&&++b.reaped>=int(b.val(Reaper))){
   b.reaped=0;Zed* z[24];int n=around(b.at,9.5f,z,24),k=0;for(int i=0;i<n&&k<4;i++)if(z[i]->hp<b.alt(Reaper)*z[i]->full&&admit(*z[i])){emit(Reap,b.at+V3{0,1.2f,0},core(*z[i]),Reaper,0,nobody,b.rank(Reaper));wound(*z[i],1e4f,w,b.at,1.4f);++k;}
  }
  // A frozen body always breaks. Only somebody's Shatter makes that dangerous:
  // the one who froze it comes first, then the one who fired.
  if(d.frozen){
   int by=party[d.iceBy].active&&party[d.iceBy].fused(Shatter)?d.iceBy:b.fused(Shatter)?d.who:-1;bool go=by>=0&&ready(party[by],.9f);
   emit(Break,d.core,d.dir,Frostbite,horde::Chest,d.index,go?1:0);
   if(go){owner=by;Zed* z[24];int n=around(d.p,5.6f,z,24),k=0;for(int i=0;i<n&&k<5;i++){V3 to=unit(z[i]->p-d.p);if(dot(to,unit(V3{d.dir.x,0,d.dir.z}))<.45f)continue;if(spread(*z[i],92,w,d.p,3.f)){stagger(*z[i],d.p,2.5f,.4f);++k;}}owner=d.who;}
  }
  int nova=d.burn?(party[d.burnBy].active&&party[d.burnBy].fused(Supernova)?d.burnBy:b.fused(Supernova)?d.who:-1):-1;
  bool pops=d.direct&&b.has(Volatile)&&++b.bursts>=int(b.val(Volatile));if(pops)b.bursts=0;
  if(nova>=0&&ready(party[nova],1.1f)){
   owner=nova;emit(Nova,d.core,{},Volatile,0,nobody,3);Zed* z[24];int n=around(d.p,4.6f,z,24),k=0;for(int i=0;i<n&&k<4;i++)if(spread(*z[i],44,w,d.p,2.8f)){++k;if(hostile(*z[i]))fireOn(*z[i],w,party[nova].val(Inferno),party[nova].alt(Inferno),core(*z[i]),horde::Chest);}owner=d.who;
  }else if(pops){
   emit(Burst,d.core,{},Volatile,0,nobody,b.rank(Volatile));Zed* z[24];int n=around(d.p,3.4f,z,24),k=0;for(int i=0;i<n&&k<5;i++)if(spread(*z[i],b.alt(Volatile),w,d.p,3.4f)){stagger(*z[i],d.p,3,.3f);++k;}
  }
  if(b.has(Necromancy)&&b.raise<=0&&allies[d.who].left<=0){
   int k=horde::add(d.p.x,d.p.z,5,true);
   if(k>=0){
    auto& z=zed[k];z.p=d.p;z.full=z.hp=200;z.mind.on=true;z.mind.friendId=d.who;z.mind.rise=.8f;
    z.mind.goal=z.p;z.shirt=6;horde::pose(z,0);
    allies[d.who]={k,z.gen,b.val(Necromancy),0};b.raise=30;emit(Rise,d.p,{},Necromancy);
   }
  }
 }
}
// ---- One pull of the trigger ----------------------------------------------------
struct Volley{V3 dir,eye;int hits=0,bodies=0;float copies[2]{};bool echo=false,beat=true,rebound=false,blast=false,pulled=false;unsigned id=0,seen[24]{};V3 through[8];int reached=0;};
static Volley volley;
static float sustained(Build& b){ // additive, and capped
 float k=b.val(Executioner);
 if(b.chain>0)k+=b.val(Rampage)*mn(1,b.streak/6.f);
 if(b.has(Brotherhood)){int n=0;for(auto& a:party)if(&a!=&b&&a.active&&a.hp>0&&size(a.at-b.at)<14)n+=3;if(members()==1)for(auto& z:zed)if(hostile(z)&&size(z.p-b.at)<8)++n;if(n>=3)k+=b.val(Brotherhood);}
 if(last(b))k+=b.val(LastStand);
 return mn(harmCap,k);
}
static void start(V3 eye,V3 dir,int gun){
 raid::firedAlong(owner,eye,dir,gun==armed::flame);
 if(client)return;
 auto& b=party[owner];b.gun=gun;++b.expended[gun];root=begin_();depth=0;
 volley=Volley();volley.dir=dir;volley.eye=eye;volley.id=root;
 // The projector is one long exposure. Every fifth lick of it counts as a shot.
 volley.beat=gun!=armed::flame||b.expended[gun]%5==0;
 b.boost=(1+sustained(b))*(1+.01f*b.damageBonus());b.situation=1;
 if(b.charge>=1&&volley.beat){b.situation+=b.val(Momentum);b.charge=0;}
 if(b.charges>0&&volley.beat){--b.charges;b.situation+=b.alt(Aftershock);if(owner==local)foley::send(foley::Action,.34f,.72f,.1f,.3f,foley::Guns,2);}
 volley.blast=b.primed&&volley.beat;if(volley.blast)b.primed=false;
 if(b.has(DoubleTap)&&volley.beat&&++b.volleys%unsigned(b.val(DoubleTap))==0)volley.echo=true;
 if(b.has(SpectralTwin)&&b.echo<=0&&hunting_()){b.twin=b.val(SpectralTwin);b.echo=24;}
 if(b.twin>0&&volley.beat){volley.copies[0]=b.alt(SpectralTwin);if(b.fused(FiringSquad))volley.copies[1]=.24f;}
}
static float scale(int i){
 auto& b=party[owner];auto& z=zed[i];auto& s=status(z);
 float m=b.situation;if(z.mind.heavy)m+=b.val(HollowPoint);m+=.07f*s.stacks;
 return b.boost*mn(situationCap,m);
}
static void bounce(Zed& from,float harm,int gun,float reach,int left){
 auto& b=party[owner];Zed* z[8];int n=around(from.p,reach,z,8);V3 a=core(from);
 for(int i=0;i<n;i++){auto& t=*z[i];if(&t==&from||!clear(a,core(t))||!admit(t))continue;
  emit(Rebound,a,core(t),Ricochet,horde::Chest,int(&t-zed),b.rank(Ricochet));send(.02f+size(core(t)-a)/110,Bounce,t,harm,gun,a,{},horde::Chest,left-1,reach);return;}
}
static void conduct(Zed& from,float harm,int gun,int jumps,int step){ // one leap; the next leaves from there
 if(jumps<=0)return;Zed* z[10];int n=around(from.p,7,z,10);V3 a=core(from);
 for(int i=0;i<n;i++){auto& t=*z[i];if(&t==&from||!clear(a,core(t))||!admit(t))continue;
  emit(Arc,a,core(t),Thunder,horde::Chest,int(&t-zed),1,step);send(.05f,Hop,t,harm,gun,a,{},horde::Chest,jumps-1,float(step+1));return;}
}
static void contact(int i,bool head,float force,const Contact& c){
 auto& z=zed[i];auto& b=party[owner];auto& s=status(z);int w=b.gun;
 bool first=s.volley!=volley.id;s.volley=volley.id;++volley.hits;if(first)++volley.bodies;
 touched(z,force,w);
 // A limb can come off on the fourth pellet. Forward that impact even
 // after the usual cosmetic limit, using the two spare bytes of Hit.
 bool cut=false;
 if(relayed&&horde::limbJoint(c.bone))for(int j=0;j<z.cuts;j++)cut|=z.cut[j].from==c.bone;
 if(volley.hits<=3||cut)emit(head?Head:Hit,c.at,volley.dir,Count,c.bone,i,cut?int(z.tint&255):0,cut);
 if(first&&volley.reached<8)volley.through[volley.reached++]=c.at;
 if(lives(z)&&c.bone==horde::LUp)z.flinch.hit({-2.5f,8,-4});
 if(lives(z)&&c.bone==horde::RUp)z.flinch.hit({-2.5f,-8,4});
 bool counts=first&&volley.beat;                          // a fan of pellets is one hit on one body
 if(w==armed::flame&&!b.has(Inferno))fireOn(z,w,1.9f,13,c.at,c.bone);
 if(b.has(Inferno)&&first){if(now_-s.when[owner]>2.5f)s.hits=0;s.hits+=counts;fireOn(z,w,b.val(Inferno),b.rank(Inferno)>2&&s.hits<4?34.f:b.alt(Inferno),c.at,c.bone);}
 if(b.has(Venom)&&counts)poison(z,w,b.alt(Venom),int(b.val(Venom)));
 if(b.has(Corrosion)&&counts){s.stacks=int(mn(b.val(Corrosion),s.stacks+1));s.acid=5;z.eaten=true;touched(z,0,w,true);emit(Etch,c.at,{},Corrosion);}
 if(b.has(Frostbite)&&counts&&s.frozen<=0){
  s.chill=1.7f;z.chilled=true;touched(z,0,w,true);int need=int(b.val(Frostbite));s.iceBy=owner;
  if(need&&++s.ice>=need){s.ice=0;s.frozen=b.alt(Frostbite)*(z.body==horde::Brute?.6f:1.f);z.mind.frozen=true;emit(Frost,c.at,volley.dir,Frostbite,c.bone,i,2);}
  else emit(Frost,c.at,volley.dir,Frostbite,c.bone,i,1);
 }
 if(head&&first&&b.alt(Headhunter)>0)feed(owner,w,1);
 if(b.has(StoppingPower)&&counts&&lives(z)){float hold=w==3?.5f:1;stagger(z,c.at-volley.dir,b.val(StoppingPower)*(w==3?1.5f:1),b.alt(StoppingPower)*(hold+.5f));}
 V3 dir=volley.dir;
 if(!lives(z)){fatal(z,w,head,dir,true);if(b.has(Overkill)&&!head&&z.hp<0)b.excess=mn(b.alt(Overkill),-z.hp*b.val(Overkill));}
 else if(first){
  if(b.excess>0){float more=b.excess;b.excess=0;emit(Knock,c.at-dir*.3f,dir,Overkill);wound(z,more,w,volley.eye);}
  if(volley.echo)send(.085f,Echo,z,force*.85f,w,volley.eye,dir,c.bone);
 }
 if(!first)return;
 if(hostile(z))for(int k=0;k<2;k++)if(volley.copies[k]>0){
  V3 side_=unit(cross(dir,{0,1,0}))*(k?.62f:-.62f),from=volley.eye+side_+dir*.7f-V3{0,.12f,0};if(!clear(from,core(z)))continue;
  emit(Twin,from,core(z),SpectralTwin,c.bone,i,k);send(.05f+.05f*k,Echo,z,force*volley.copies[k],w,from,dir,c.bone);
 }
 if(volley.blast){volley.blast=false;emit(Blast,c.at,dir,Deadeye,c.bone,i,b.rank(Deadeye));Scope sc(root,depth+1,owner);Zed* q[24];int n=around(c.at,2.9f,q,24,false),k=0;for(int j=0;j<n&&k<5;j++)if(q[j]!=&z&&spread(*q[j],b.alt(Deadeye),w,c.at-dir,3))++k;if(hostile(z))wound(z,b.alt(Deadeye)*.5f,w,c.at-dir);}
 if(!counts)return;
 if(b.has(GravityWell)&&b.well<=0&&!volley.pulled){volley.pulled=true;b.well=16;emit(Pull,z.p+V3{0,.8f,0},{b.val(GravityWell),b.alt(GravityWell),0},GravityWell,b.fused(PlagueCore),nobody,b.rank(GravityWell));area(z.p,Pull,w,b.alt(GravityWell),b.val(GravityWell),0,b.fused(PlagueCore)?1:b.fused(Singularity)?2:0);}
 if(volley.bodies>1)return;                                // what follows starts from the first body alone
 {auto& ch=chains[root%96];if(ch.id==root&&ch.n<maxVictims)ch.hit[ch.n++]=z.gen;}
 Scope sc(root,depth+1,owner);float base=armed::guns[w].harm*(w==3?3:1);
 if(b.has(Ricochet))bounce(z,base*.85f*b.boost,w,b.val(Ricochet),int(b.alt(Ricochet)));
 if(b.has(Thunder)&&!b.fused(Railgun))conduct(z,b.alt(Thunder),w,int(b.val(Thunder)),0);
}
// The gas crosses the same air as in fire.h, so nobody burns before it arrives.
static float flameCone(V3 origin,V3 dir,float reach){
 auto& b=party[owner];int count=0;
 for(auto& z:zed)if(hostile(z)){
  V3 v=core(z)-origin;float d=dot(v,dir);
  if(d<-.2f||d>reach+.25f||size(v-dir*d)>jetRadius(mx(0,d))+.27f*mx(1,z.sh.hips)||!clear(origin,core(z)))continue;
  // Enter on the side that faces the nozzle, at the height the stream has there.
  V3 in=origin+dir*mx(.3f,d);int bone=horde::Chest;float near_=1e9f;for(int k:{int(horde::Chest),int(horde::Spine),int(horde::LUp),int(horde::RUp),int(horde::LFore),int(horde::RFore),int(horde::LThigh),int(horde::RThigh),int(horde::Head)})if(!horde::lost(z,k)){float r=size(z.b[k].p-in);if(r<near_){near_=r;bone=k;}}
  V3 at=z.b[bone].p+unit(origin-z.b[bone].p)*.12f;
  float scaled=armed::guns[armed::flame].harm*scale(int(&z-zed));send(jetTime(mx(0,d)),Scald,z,scaled,armed::flame,at,dir,bone);
  horde::lastHit=0;if(++count>=(b.has(Piercing)?14:10))break;
 }
 V3 end=origin+dir*reach;
 if(reach<11.9f&&b.trail<=0){auto cave=false;auto s=armed::inside(end+dir*.15f,cave);if(s!=armed::Water&&s!=armed::Air){V3 p=end;p.y=horde::floorOf(p.x,p.z,p.y+.4f);if(end.y-p.y<1.1f){emit(Print,p,{0,1.5f,0},Count);area(p,Print,armed::flame,1.5f,.95f,13);}b.trail=.3f;}}
 return reach;
}
static void run(Later& e){
 auto& z=zed[e.body];if(z.gen!=e.gen||!hostile(z))return;Scope sc(e.root,e.depth,e.who);auto& b=party[e.who];if(!b.active)return;
 switch(e.kind){
 case Scald:{
  bool beat=volley.beat;auto keep=volley;volley=Volley();volley.dir=e.dir;volley.eye=e.at-e.dir;volley.id=e.root;volley.beat=(e.root%5)==0;(void)beat;int g=b.gun;b.gun=armed::flame;
  float prior=z.hp;z.hp-=e.harm;b.recordDamage(prior,z.hp);
  bool dead=z.hp<=0;if(e.who==local)horde::response.hit(dead,false);else remoteHit(e.who,dead);
  if(z.body!=horde::Brute&&(e.root%7)==(z.gen%7)){z.flinch.hit({armed::any(-5,3),armed::any(-6,6),armed::any(-4,4)});if(z.tint%3==0)z.stun=mx(z.stun,.14f);}
  if(dead)horde::drop(e.body,e.at,e.dir,1.25f);
  contact(e.body,false,e.harm,{e.at,e.dir*-1,e.bone});b.gun=g;volley=keep;break;}
 case Echo:wound(z,e.harm,e.gun,e.at);if(hostile(z))z.flinch.hit({-1.6f,0,0});break;
 case Bounce:{
  wound(z,e.harm,e.gun,e.at);if(hostile(z)&&b.has(Inferno))fireOn(z,e.gun,b.val(Inferno),34,core(z),horde::Chest);
  if(b.fused(ChainReaction)&&ready(b,.35f))conduct(z,b.alt(Thunder),e.gun,3,0);
  if(e.left>0)bounce(z,e.harm*.82f,e.gun,e.reach,e.left);break;}
 case Hop:z.flinch.hit({armed::any(-4,4),armed::any(-4,4),armed::any(-4,4)});wound(z,e.harm,e.gun,e.at);conduct(z,e.harm*.92f,e.gun,e.left,int(e.reach));break;
 }
}
static void finish(int gun,bool empty){
 if(client)return;
 auto& b=party[owner];
 if(b.fused(Railgun)&&volley.beat&&volley.reached>=2&&ready(b,.30f)){ // one line, with a fork where it truly passed through
  Scope sc(root,1,owner);V3 a=volley.eye+volley.dir*.8f-V3{0,.12f,0};V3 z1=volley.through[volley.reached-1]+volley.dir*1.2f;emit(Rail,a,z1,Piercing,0,nobody,volley.reached);
  for(int i=0;i<volley.reached&&i<5;i++){Zed* q[6];int n=around(volley.through[i]-V3{0,1.1f,0},4.2f,q,6);for(int j=0;j<n;j++){auto& z=*q[j];if(status(z).volley==volley.id||!admit(z))continue;emit(Arc,volley.through[i],core(z),Thunder,horde::Chest,int(&z-zed),2,i);send(.03f+.035f*i,Hop,z,b.alt(Thunder)+14,gun,volley.through[i],{},horde::Chest,0,0);break;}}
 }
 resolve();
 if(!empty)return;
 // A real magazine has to have gone. Dry clicks, one shell at a time, a swap or
 // the same message twice cannot load this again.
 int need=int(ceilf(armed::guns[gun].mag*.70f));if(b.expended[gun]<need)return;b.expended[gun]=0;
 root=begin_();depth=0;Scope sc(root,1,owner);int kills=b.mag[gun];b.mag[gun]=0;
 if(b.has(Breakwater)){
  ++raid::tide.casts;raid::noise(b.at,60+3*b.val(Breakwater),2.1f);float R=b.val(Breakwater),span=.16f+R*.045f;
  if(owner==local){raid::director.grab=0;raid::director.immunity=1.2f;}
  emit(Shove,b.at,{R,span,0},Breakwater,b.fused(SolarFlare),nobody,b.rank(Breakwater));area(b.at,Shove,gun,span,R,b.alt(Breakwater),b.fused(SolarFlare));
 }
 if(b.has(Hellgate)&&!b.fused(SolarFlare)){
  int n=int(b.val(Hellgate));float yaw=atan2f(volley.dir.x,-volley.dir.z);
  for(int j=0;j<n;j++){float a=yaw+(n<3?(j?.42f:-.42f):(j-(n-1)*.5f)*.52f);V3 o{sinf(a),0,-cosf(a)},from=b.at+o*1.5f,to=b.at+o*4.3f;emit(Fissure,from,{to.x,b.alt(Hellgate),to.z},Hellgate,0,nobody,b.rank(Hellgate));for(float f:{.25f,.85f}){V3 p=lerp(from,to,f);p.y=horde::floorOf(p.x,p.z,b.at.y+.6f);if(waterAt(p.x,p.z)<=p.y+.05f||!open_(p))area(p,Fissure,gun,b.alt(Hellgate),1.05f,26);}}
 }
 if(b.has(Static)){Zed* z[24];int n=around(b.at,b.val(Static),z,24),k=0;for(int i=0;i<n;i++){z[i]->stun=mx(z[i]->stun,b.alt(Static)*(z[i]->body==horde::Brute?.55f:1.f));z[i]->mind.jolt=z[i]->stun;touched(*z[i],0,gun,true);if(k<6){emit(Jolt,b.at,z[i]->p,Static,0,int(z[i]-zed));++k;}spread(*z[i],14,gun,b.at,1);}if(!n)emit(Jolt,b.at,b.at+V3{armed::any(-2,2),0,armed::any(-2,2)},Static);}
 if(b.has(BloodMoon)&&kills){float n=mn(b.alt(BloodMoon),b.val(BloodMoon)*kills),was=b.hp;heal(b,n);if(b.hp>was)emit(Mend,b.at+V3{0,1.5f,0},b.at+V3{0,1.0f,0},BloodMoon);}
 if(b.has(Ghost)){b.ghost=b.val(Ghost);emit(Fray,b.at,{},Ghost);}
 if(b.has(Aftershock)){b.charges=int(b.val(Aftershock));if(owner==local)foley::send(foley::Bolt,.5f,.70f,.1f,.3f,foley::Guns,3,.05f);}
 resolve();
}
static void hurt(int id,float damage_){
 if(id<0)return;
 auto& b=party[id];if(linkGrace[id]||b.grace>0||b.hp<=0)return;
 Scope sc(begin_(),1,id);damage_*=1-mn(.45f,b.val(IronSkin)+(last(b)?b.alt(LastStand):0));
 if(b.has(IronSkin)&&id==local)foley::send(foley::HitWood,.20f,.7f,0,.2f,foley::Dead,2);
 float absorb=mn(b.shield,damage_);if(absorb>0){b.shield-=absorb;if(b.shield<=0){b.shield=0;emit(Shed,b.at+V3{0,1.1f,0},{},Sanctuary);if(b.has(Sanctuary))b.barrier=b.alt(Sanctuary);}}
 float prior=b.hp;b.hp=mx(0,b.hp-(damage_-absorb));b.regen=3.2f;
 if(b.has(Retaliation)&&b.retort<=0){b.retort=2.5f;auto n=closest(b.at+V3{0,1,0},b.val(Retaliation)+1);V3 face=n?unit(n->p-b.at):V3{0,0,1};emit(Knock,b.at+V3{0,.9f,0},face,Retaliation,0,nobody,b.rank(Retaliation));Zed* z[24];int m=around(b.at,b.val(Retaliation),z,24);for(int i=0;i<m;i++){if(b.rank(Retaliation)<3&&dot(unit(z[i]->p-b.at),face)<.2f)continue;stagger(*z[i],b.at,4.4f,.6f);if(b.alt(Retaliation)>0)spread(*z[i],b.alt(Retaliation),b.gun,b.at);}}
 if(b.hp<=0&&b.has(SecondWind)&&!b.second){b.hp=b.val(SecondWind);b.second=true;b.grace=2;if(id==local)foley::send(foley::Recover,.22f,1.1f,0,.2f,foley::Dead,5);emit(Veil,b.at,{},SecondWind,id);}
 if(b.hp<=0){b.down=7;b.streak=0;}
 else if(prior>=30&&b.hp<30&&!b.low){ // once, until you are well clear of it again
  b.low=true;
  if(b.has(TimeFracture)&&b.time<=0){b.slow=b.val(TimeFracture);b.time=30;emit(Drag,b.at,{11,b.slow,0},TimeFracture,0,nobody,b.rank(TimeFracture));}
  if(b.has(Sacrifice)&&b.sacrifice<=0){b.sacrifice=22;for(int i=0;i<4;i++)if(party[i].active&&party[i].hp>0){heal(party[i],b.val(Sacrifice));if(i!=id)emit(Thread,b.at+V3{0,1.1f,0},party[i].at+V3{0,1.1f,0},Sacrifice,i);}}
 }
 resolve();
}
static void stealth(float dt){
 static float wait=0;if((wait-=dt)>0||raid::phase!=raid::Crossing)return;wait=.25f;
 Build* lead=nullptr;float best=1e9f;for(auto& b:party)if(b.active&&b.hp>0){float d=len(b.at.x-raid::pad.x,b.at.z-raid::pad.z);if(d<best)best=d,lead=&b;}if(!lead)return;
 bool unheard=true;for(auto& z:horde::zed)if(raid::lives(z)&&z.mind.friendId<0&&z.mind.mood>=horde::Hunt&&len(z.p.x-lead->at.x,z.p.z-lead->at.z)<quietReach){unheard=false;break;}
 if(int won=ground_.won(best,unheard))earn(won);
}
static bool hunting_(){return raid::hunting>0;}
static void shield(int id,float n,int card){auto& b=party[id];b.shield=mn(40,mx(n,b.shield));emit(Veil,b.at,{},card,id);}
static void maintain(int id,float dt){
 auto& b=party[id];Scope sc(root,1,id);
 if(!b.active)return;
 if(b.hp<=0){
  b.down=mx(0,b.down-dt);return; // dead is dead: this only times how long the others are told
 }
 for(auto t:{&b.grace,&b.regen,&b.chain,&b.haste,&b.harvest,&b.ghost,&b.phase,&b.slow,&b.retort,&b.well,&b.guardian,&b.trail,&b.thorns,&b.judgement,&b.twin,&b.echo,&b.raise,&b.sacrifice,&b.time,&b.payoff,&b.field,&b.calledFor})*t=mx(0,*t-dt);
 if(b.shield<=0)b.barrier=mx(0,b.barrier-dt);
 if(b.chain<=0)b.streak=0;
 b.mend=mn(24,b.mend+dt*5.f);
 // Recover at a walk. Kill-based healing still works at full speed.
 if(!b.regen)heal(b,dt*(!b.sprinting||rules::now.hard==rules::Story?9.f:rules::now.hard==rules::Normal?3.f:0.f));
 if(b.hp>48)b.low=false;
 bool edge=members()>1?living()==1:(b.hp<30||(b.stand&&b.hp<52));
 if(edge&&!b.stand&&b.has(LastStand)&&id==local)foley::send(foley::Cloth,.14f,.94f,0,.2f,foley::Ambience,2);b.stand=edge;
 b.fire=1+mn(rateCap,b.val(Frenzy)+(b.haste>0?.16f:0)+(b.chain>0?b.val(Bloodlust)*mn(1,b.streak/5.f):0));
 if(b.has(Sanctuary)&&b.shield<=0&&!b.barrier)shield(id,b.val(Sanctuary),Sanctuary);
 if(b.has(Guardian)&&!b.guardian){
  int need=id;for(int i=0;i<4;i++){auto& a=party[i];if(i!=id&&a.active&&a.hp>0&&(need==id||a.hp+a.shield<party[need].hp+party[need].shield))need=i;}
  if(party[need].hp<100||hunting_()){shield(need,b.val(Guardian),Guardian);b.guardian=b.alt(Guardian);}
 }
 if(b.has(Momentum)&&b.sprinting&&b.charge<1){b.charge=mn(1,b.charge+dt*.8f);if(b.charge>=1&&id==local)foley::send(foley::Sling,.26f,.85f,.1f,.2f,foley::Guns,1);}
 if(b.has(Trailblazer)&&b.sprinting&&!b.air&&!b.trail){
  b.trail=.30f;b.wasStep=!b.wasStep;V3 v=unit(V3{b.at.x-b.lastStep.x,0,b.at.z-b.lastStep.z}),side_{-v.z,0,v.x};b.lastStep=b.at;V3 p=b.at-v*.35f+side_*(b.wasStep?.14f:-.14f);p.y=horde::floorOf(p.x,p.z,b.at.y+.4f);
  if(waterAt(p.x,p.z)<=p.y+.03f||!open_(p)){root=begin_();emit(Print,p,{-v.x,b.val(Trailblazer),-v.z},Trailblazer,0,nobody,b.rank(Trailblazer));area(p,Print,b.gun,b.val(Trailblazer),.8f,b.alt(Trailblazer));}
 }
 if(b.air)b.high=b.wasAir?mx(b.high,b.at.y):b.at.y;
 else if(b.wasAir&&b.high-b.at.y>.50f&&b.has(Thunderstep)&&b.brace<=0){
  b.brace=2.4f;root=begin_();float R=b.val(Thunderstep);emit(Stomp,b.at,{R,0,0},Thunderstep,0,nobody,b.rank(Thunderstep));Zed* z[24];int n=around(b.at,R,z,24);for(int i=0;i<n;i++){stagger(*z[i],b.at,3.6f,1.0f);if(b.alt(Thunderstep)>0)spread(*z[i],b.alt(Thunderstep),b.gun,b.at,3);}
  if(b.fused(Armageddon)&&b.judgement<=0){
   b.judgement=12;float turn=armed::any(0,6.28f);V3 took[3];int k=0;
   for(int i=0;i<9&&k<3;i++){float a=turn+i*2.1f,r=4.5f+(i/3)*2.2f;V3 p=b.at+V3{cosf(a)*r,0,sinf(a)*r};auto t=closest(p,3.5f);if(t)p=t->p;p.y=horde::floorOf(p.x,p.z,b.at.y+.8f);bool apart=true;for(int j=0;j<k;j++)apart&=size(took[j]-p)>4.4f;if(!apart||absf(p.y-b.at.y)>5||(waterAt(p.x,p.z)>p.y+.3f&&open_(p)))continue;took[k]=p;
    emit(Fissure,b.at,{p.x,999,p.z},Thunderstep);
    if(open_(p))meteor(p,b.gun,.75f+.34f*k,3.2f,120,false);else{emit(Fissure,b.at,{p.x,1.6f,p.z},Thunderstep);area(p,Fall,b.gun,.75f+.34f*k,3.0f,110,2);}++k;}
  }
 }
 b.brace=mx(0,b.brace-dt);b.wasAir=b.air;
 if(b.has(Thorns)&&!b.thorns){
  b.thorns=.9f;Zed* z[8];int n=around(b.at,b.val(Thorns),z,8),k=0;root=begin_();
  bool field=b.fused(ElectricField)&&n&&b.brace<=0;
  for(int i=0;i<n&&k<3;i++,k++){if(field){emit(Jolt,b.at,z[i]->p,Static,0,int(z[i]-zed));z[i]->stun=mx(z[i]->stun,.85f);z[i]->mind.jolt=.85f;touched(*z[i],0,b.gun,true);}else emit(Splinter,b.at+V3{0,1.05f,0},core(*z[i]),Thorns);if(b.alt(Thorns)>0)stagger(*z[i],b.at,1.2f,b.alt(Thorns));spread(*z[i],10+4*b.rank(Thorns),b.gun,b.at,1);}
  if(field)b.thorns=2.2f;
 }
 if(b.has(Judgement)&&!b.judgement){
  Zed* best=nullptr;for(auto& z:zed)if(hostile(z)&&size(z.p-b.at)<34&&open_(z.p)&&z.mind.mood==horde::Hunt&&(!best||z.hp>best->hp||(z.hp==best->hp&&z.gen<best->gen)))best=&z;b.judgement=.4f;
  if(best&&best->hp>60){root=begin_();b.judgement=b.alt(Judgement);emit(Judge,core(*best),{},Judgement,horde::Chest,int(best-zed),b.rank(Judgement));send(.09f,Echo,*best,b.val(Judgement),b.gun,b.at,{0,-1,0});}
 }
}
static void allyAI(Zed& z,float dt){
 int id=z.mind.friendId;auto& f=allies[id];auto& b=party[id];
 if(!b.active||f.gen!=z.gen||(f.left-=dt)<=0){heave(z.p,{0,1,0},1.2f,9);z.s=horde::Gone;return;}
 Scope sc(root,1,id);auto t=closest(chest(z),20,&z);auto& m=z.mind;
 m.rise=mx(0,m.rise-dt);m.sees=false;m.goal=t?t->p:b.at;m.look=m.goal+V3{0,1.3f,0};
 float r=size(m.goal-z.p);m.want=r>1.2f?6:0;
 if((f.bite-=dt)<=0&&t&&r<1.8f){
  f.bite=.74f;z.s=horde::Swipe;z.t=0;z.hitDone=true;root=begin_();
  if(b.fused(Hellhound))fireOn(*t,b.gun,b.val(Inferno),b.alt(Inferno),core(*t),horde::Chest);else emit(Knock,core(*t),t->p-z.p,Necromancy);
  wound(*t,56,b.gun,z.p);
 }
}
static bool playing(){return raid::phase==raid::Camp||raid::phase==raid::Crossing||raid::phase==raid::Heart;}
static void zonesTick(float step){
 for(auto& a:zones)if(a.left>0){
  a.left-=step;auto& b=party[a.who];if(!b.active){a.left=0;continue;}Scope sc(a.root,mx(1,a.depth),a.who);
  switch(a.kind){
  case Print:case Fissure:{ // ground that burns: exposure by the second, not a fresh attack each tick
   for(auto& z:zed)if(hostile(z)&&size(z.p-a.at)<a.r+.35f&&absf(z.p.y-a.at.y)<1.2f){if(status(z).burn<=0)fireOn(z,a.gun,1.7f,14,z.b[z.gen&1?horde::LFoot:horde::RFoot].p,z.gen&1?horde::LCalf:horde::RCalf);wound(z,a.dps*step,a.gun,a.at,1);}break;}
  case Shove:{
   float u=clamp(1-a.left/a.span),front=a.r*(1-sq(1-u));
   for(auto& z:zed)if(hostile(z)){auto& s=status(z);float d=size(z.p-a.at);if(s.burst==a.root||d>front+.3f||d>a.r||!clear(a.at+V3{0,.8f,0},chest(z)))continue;s.burst=a.root;
    float push=1-.6f*d/a.r;stagger(z,a.at,(3.6f+.62f*a.r)*push,b.rank(Breakwater)>1?1.15f:.75f);touched(z,0,a.gun,true);if(b.rank(Breakwater)>2&&!z.mind.heavy&&push>.55f)horde::trip(z,true);
    if(a.fused)fireOn(z,a.gun,3,24,z.b[horde::LCalf].p,horde::LCalf);spread(z,a.dps*push,a.gun,a.at,3);++raid::tide.struck;}
   if(a.left<=0&&a.fused)for(int j=0;j<9;j++){float t=j*TAU/9;V3 p=a.at+V3{cosf(t),0,sinf(t)}*(a.r*.82f);p.y=horde::floorOf(p.x,p.z,a.at.y+.7f);if(absf(p.y-a.at.y)>4||(waterAt(p.x,p.z)>p.y+.05f&&open_(p)))continue;emit(Print,p,{0,2.6f,0},Hellgate);area(p,Print,a.gun,2.6f,1.3f,24);}break;}
  case Fall:if(a.left<=0){emit(Land,a.at,{a.r,0,0},Meteor);Zed* z[24];int n=around(a.at,a.r,z,24,false);for(int i=0;i<n;i++){stagger(*z[i],a.at,5,.7f);spread(*z[i],a.dps*(1-.45f*size(z[i]->p-a.at)/a.r),a.gun,a.at,4.4f);}if(a.fused==1){emit(Print,a.at,{0,3.2f,0},Meteor);area(a.at,Print,a.gun,3.2f,1.6f,22);}raid::noise(a.at,70,1.6f);}break;
  case Pull:{
   int caught=0;for(auto& z:zed)if(hostile(z)&&size(z.p-a.at)<a.r&&clear(a.at+V3{0,.8f,0},chest(z))){
    V3 to=a.at-z.p;float d=size(to);V3 in=unit(V3{to.x,0,to.z});V3 swirl{-in.z,0,in.x};float mass=z.body==horde::Brute?.4f:1;z.v=z.v+(in*5.2f+swirl*1.7f)*(mass*mn(1,d*.8f)*step*7);z.stun=mx(z.stun,.2f);touched(z,0,a.gun,true);
    if(a.fused==1&&status(z).poison<=0&&caught<6){poison(z,a.gun,3.4f,0);++caught;}}
   if(a.left<=0){if(a.fused==2){emit(Reverse,a.at+V3{0,.8f,0},{},Volatile);Zed* z[24];int n=around(a.at,a.r+.6f,z,24);for(int i=0;i<n;i++){stagger(*z[i],a.at,6.5f,.6f);spread(*z[i],150,a.gun,a.at,4.6f);}}else if(a.fused==1)emit(Cough,a.at+V3{0,.5f,0},{a.r*.55f,0,0},Venom);}break;}
  }
 }
}
static void stealth(float dt);
static void simulate(float dt){
 now_+=dt;auto& me_=self();me_.at=raid::me();me_.gun=armed::now;me_.air=airborne;
 me_.sprinting=keys[16]&&len(vx,vz)>3&&!airborne;
 int solo=members()==1;crowdShare=1+.72f*(members()-1);
 {int most_=0;for(auto& b:party)if(b.active)most_=std::max(most_,int(b.progress));bool now=false;
  for(int i=0;i<4;i++){maintain(i,dt);auto& b=party[i];if(!b.active||!playing())continue;b.progress=(unsigned short)most_;b.wait(dt,solo);now|=b.due();}
  if(now&&raid::on&&!airborne&&(raid::phase!=raid::Camp||horde::killed>raid::killedAt))for(auto& b:party)if(b.active&&!b.pending&&b.level<maxPicks)b.deal();}
 stealth(dt);
 for(int i=0;i<laterN;)if((later[i].in-=dt)<=0){Later e=later[i];later[i]=later[--laterN];run(e);}else ++i;
 cadence+=dt;
 if(cadence>=.10f){
  float step=cadence;cadence=0;zonesTick(step);
  for(auto& z:zed)if(hostile(z)){
   auto& s=status(z);
   if(s.burn>0){
    s.burn=waterAt(z.p.x,z.p.z)>core(z).y?0:s.burn-step*(1+.35f*(player.rain>.5f&&open_(z.p)));z.mind.burn=mx(0,s.burn);
    Scope sc(s.burnRoot,s.burnDepth,s.burnBy);if(s.burn>0)wound(z,step*s.heat,s.burnGun,z.p-z.v,1.1f);
   }else z.mind.burn=0;
   if(!hostile(z))continue;
   if(s.poison>0){
    Scope sc(s.venomRoot,mx(1,s.venomDepth),s.venomBy);s.poison-=step;s.hop-=step;
    if(s.hops>0&&s.hop<=0&&s.poison>.5f){s.hop=1.05f;Zed* q[6];int n=around(z.p,3.1f,q,6);for(int i=0;i<n;i++)if(q[i]!=&z&&status(*q[i]).poison<=0&&admit(*q[i])){emit(Drip,core(z),core(*q[i]),Venom,horde::Chest,int(q[i]-zed));poison(*q[i],s.venomGun,mn(3.2f,s.poison*.85f),s.hops-1);s.hops=0;break;}}
    wound(z,step*17,s.venomGun,z.p-z.v,1);
   }
   z.sick=s.poison>0;
   if((s.acid-=step)<=0){s.stacks=0;s.acid=0;}z.eaten=s.stacks>0;
   s.chill=mx(0,s.chill-step);z.chilled=s.chill>0;
   if(s.frozen>0){s.frozen-=step;if(s.frozen<=0&&hostile(z)){s.frozen=0;s.chill=.8f;Scope sc(root,1,s.iceBy);emit(Thaw,core(z),{},Frostbite,horde::Chest,int(&z-zed));}}
   z.mind.frozen=s.frozen>0;z.mind.slow=s.chill>0&&!z.mind.frozen;z.mind.jolt=mx(0,z.mind.jolt-step);z.mind.dragged=false;
   for(auto& b:party)if(b.active&&b.slow>0&&size(b.at-z.p)<11)z.mind.dragged=true;
  }
 }
 resolve();owner=local;horde::health=self().hp;
}
// The skin follows what the body is going through. The same on every machine.
static void weather_(float dt){
 for(auto& z:zed)if(z.s!=horde::Gone){
  auto go=[&](float& v,float to,float up_,float down_){v+=clamp(to-v,-dt*down_,dt*up_);};
  bool live=raid::lives(z);go(z.frost,z.mind.frozen?1.f:z.chilled&&live?.38f:0.f,3.4f,live?1.1f:.25f);go(z.venom,z.sick&&live?1.f:0.f,1.2f,.5f);go(z.acid,z.eaten&&live?1.f:z.acid,.8f,0);
 }
}
static void init(unsigned seed_,bool active){
 reset(seed_,active);relayed=false;now_=cadence=stormTime=0;written=read=cursor=0;zone=emitted=sentUpTo=dropped=zoneDrops=laterDrops=deathDrops=0;laterN=0;attack=root=0;depth=0;
 for(auto& a:allies)a={};for(auto& s:states)s={};for(auto& z:zones)z={};for(auto& v:visuals)v={};
 for(auto& e:outgoing)e={};for(auto& c:chains)c={};douse();
 beginShot=active?start:nullptr;endShot=active?finish:nullptr;damage=active?scale:nullptr;impact=active?contact:nullptr;
 horde::nearestSoldier=active?target:nullptr;
}
}
