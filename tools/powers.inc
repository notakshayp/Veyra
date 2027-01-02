// Every card at every rank and all twelve fusions, set off in the real world
// through the same calls a trigger makes. Then the ways it could be abused.
using namespace raid;namespace g=gifts;int bad=0,checks=0;
auto say=[&](bool ok,const char* f,auto... v){checks++;bad+=!ok;if(!ok||getenv("LOUD")){char t[260];if constexpr(sizeof...(v))snprintf(t,sizeof t,f,v...);else snprintf(t,sizeof t,"%s",f);printf("%s %s\n",ok?"PASS":"FAIL",t);}};
base(1);quick=true;raid::begin(4242);quick=false;raid::hush();phase=Crossing;
for(int w=0;w<armed::gunsN;w++)armed::have[w]=true;armed::take(0);armed::bring(true);
auto& b=g::self();V3 home=atCamp({0,0,6});player.x=home.x;player.z=home.z;player.yaw=atan2(pad.x-home.x,home.z-pad.z);player.pitch=0;resetMotion();horde::survey();
// Fresh state, keeping the seed of the world but nothing of the last case.
auto fresh=[&](std::initializer_list<std::pair<int,int>> own={},int fused_=-1){g::init(991,true);horde::clear();for(auto& d:dens)d.n=0;hunting=1;for(auto& o:own)b.set(o.first,o.second);if(fused_>=0)b.fusion=fused_;b.level=b.spent();b.at=me();horde::pools.clear();armed::now=0;b.barrier=b.guardian=b.judgement=99;};
auto place=[&](float d,float side_=0,float hp=5000,int type=horde::Regular){float s=sinf(player.yaw),c=cosf(player.yaw);V3 p{player.x+s*d+c*side_,0,player.z-c*d+s*side_};auto* z=raid::spawn(p.x,p.z);z->who=0;z->tint=4242;while(horde::buildType(z->tint)!=type)++z->tint;z->body=horde::BuildType(type);z->lean=z->tilt=z->crook=0;{auto keep=horde::dice;horde::dice.v=hash1(z->tint);horde::vary(*z);horde::dice=keep;}z->phase=0;z->mind.heavy=type==horde::Brute||type==horde::Stout;z->p.y=horde::floorOf(p.x,p.z,feet+2);z->hp=z->full=hp;z->mind.mood=horde::Hunt;z->mind.heard=me();z->yaw=atan2(player.x-p.x,p.z-player.z);horde::pose(*z,0);z->fresh=false;return z;};
auto pull=[&](Zed& z,int gun=0,bool empty=false,int bone=horde::Chest,V3 from=armed::eyeAt()){armed::now=gun;V3 at=bone==horde::Head?horde::headTop(z)-V3{0,.05f,0}:z.b[bone].p+V3{0,.13f*z.tall,0};V3 d=unit(at-from);armed::harmNow=armed::guns[gun].harm;g::owner=0;g::start(from,d,gun);float was=z.hp;if(gun==armed::flame)g::flameCone(from,d,12);else for(int k=0;k<armed::guns[gun].pellets;k++)horde::shot(from,d,200,gun!=1);g::finish(gun,empty);g::owner=0;return was-z.hp;};
auto run=[&](float t){for(float s=0;s<t;s+=1/60.f){g::ageFx(1/60.f);g::simulate(1/60.f);b.hp=mx(b.hp,.01f);}};
auto spend=[&](int gun){b.expended[gun]=armed::guns[gun].mag;};
auto empty_=[&](int gun){spend(gun);auto* z=place(25,14);(void)z;g::owner=0;g::start(armed::eyeAt(),{0,1,0},gun);g::finish(gun,true);z->s=horde::Gone;};
auto kill=[&](Zed& z,int gun=0,bool head=false){z.hp=1;pull(z,gun,false,head?horde::Head:horde::Chest);if(z.fall>=0){horde::fall[z.fall].on=false;z.fall=-1;z.s=horde::Lying;z.p.y-=60;for(auto& q:z.b)q.p.y-=60;}};
auto streak=[&](int n){for(int i=0;i<n;i++)kill(*place(11,(i%5)*.9f-2));};
float plain[armed::gunsN]={};for(int w=0;w<armed::gunsN;w++){fresh();auto* z=place(w==armed::flame?5:9);if(w==armed::flame){float h=z->hp;pull(*z,w);run(.5f);plain[w]=h-z->hp;}else plain[w]=pull(*z,w);}
say(plain[0]>30&&plain[3]>plain[0]&&plain[5]>5,"plain weapons work: %.0f %.0f %.0f %.0f %.0f %.0f",plain[0],plain[1],plain[2],plain[3],plain[4],plain[5]);
bool tested[48]={};auto each=[&](int id,auto f){for(int r=1;r<=3;r++)f(r);tested[id]=true;const char* w=g::cards[id].name;(void)w;};
float seen_[4]={};auto rises=[&](int id,const char* what,bool strict=true){bool up=strict?seen_[1]<seen_[2]&&seen_[2]<seen_[3]:seen_[1]<=seen_[2]&&seen_[2]<=seen_[3]&&seen_[3]>seen_[1];say(up,"%s %s grows %.2f %.2f %.2f",g::cards[id].name,what,seen_[1],seen_[2],seen_[3]);};
// ---- Guns
{
 bool blocked=true;
 for(int k:{g::Ignite,g::Nova,g::Arc,g::Rail,g::Fissure,g::Jolt,g::Judge,g::Fall,g::Land,g::Print}){
  auto before=g::emitted;g::emit(k,home);blocked&=g::emitted==before;
 }
 say(blocked&&!g::retiredEffect(g::Rebound)&&!g::retiredEffect(g::Hit),"no elemental effects in the playable deck");
 for(int i=0;i<=12;i+=4){
  fresh();b.level=i;
  float x=pull(*place(9))/plain[0];
  say(absf(x-(1+.12f*(i/4)))<.015f,"choice %d boosts regular shots to x%.2f",i,x);
 }
 int was=horde::goreLevel;
 for(int g_=0;g_<=3;g_++){
  fresh();horde::goreLevel=g_;auto* z=place(7);armed::harmNow=54;
  auto hit=[&](int joint,float k){horde::hurt_(*z,joint,z->b[joint].p,{0,0,-1},1,k);};
  hit(horde::LUp,1);
  say(!horde::lost(*z,horde::LUp),"one standard M4 round leaves arm intact at gore %d",g_);
  hit(horde::LFore,1);
  say(horde::lost(*z,horde::LFore)==(g_==3)&&!horde::lost(*z,horde::RFore),"damage carries across the same elbow at gore %d",g_);
  z->hp=12;hit(horde::RCalf,2);hit(horde::RCalf,2);
  say((z->crawl>0)==(g_>=2)&&z->hp==12,"leg hits respect gore %d and never heal",g_);
 }
 fresh();horde::goreLevel=3;
 auto* guestTarget=place(7);g::client=true;
 g::Event event{};event.kind=g::Hit;event.a=guestTarget->b[horde::RFore].p;event.b={0,0,-1};
 event.extra=horde::RFore;event.body=int(guestTarget-zed);event.step=1;event.rank=(guestTarget->tint+1)&255;
 g::show(event);say(!guestTarget->cuts,"late limb event ignores a replaced body");
 event.rank=guestTarget->tint&255;g::show(event);g::show(event);
 say(guestTarget->cuts==1&&horde::lost(*guestTarget,horde::RFore),"guest applies a replicated cut once");
 g::client=false;horde::goreLevel=was;
 fresh();g::wild=true; // exercise the archived effects only in this offline suite
}
each(g::SteadyHand,[&](int r){fresh({{g::SteadyHand,r}});say(absf(g::kick()-(.8f-.2f*r))<.001f,"Steady Hand %d recoil",r);});
each(g::QuickHands,[&](int r){fresh({{g::QuickHands,r}});updateReload();say(absf(armed::reloadRate-1-.30f*r)<.001f,"Quick Hands %d reload",r);armed::reloadRate=1;});
each(g::StoppingPower,[&](int r){
 fresh({{g::StoppingPower,r}});auto* z=place(9);pull(*z);seen_[r]=z->stun;
 say(z->stun>=.38f,"Stopping Power %d interrupts a charge",r);
});rises(g::StoppingPower,"longer stagger");
each(g::Frenzy,[&](int r){fresh({{g::Frenzy,r}});run(.1f);seen_[r]=b.fire;say(absf(b.fire-1-.20f*r)<.001f,"Frenzy %d rate %.2f",r,b.fire);});
each(g::Executioner,[&](int r){fresh({{g::Executioner,r}});seen_[r]=pull(*place(9))/plain[0];say(absf(seen_[r]-1-.25f*r)<.04f,"Executioner %d x%.3f",r,seen_[r]);});
each(g::HollowPoint,[&](int r){fresh();float p=pull(*place(9,0,5000,horde::Brute));fresh({{g::HollowPoint,r}});seen_[r]=pull(*place(9,0,5000,horde::Brute))/p;float light=pull(*place(9,3))/plain[0];say(absf(light-1)<.03f,"Hollow Point %d leaves others alone",r);});rises(g::HollowPoint,"against heavies");
{
 // Trace through an aligned crowd, with and without the upgrade.
 auto lineShot=[&](int gun,int rank,float reach,int expected){
  fresh();if(rank)b.set(g::Piercing,rank);
  V3 start=armed::eyeAt()-V3{0,.35f,0},dir=unit(V3{sinf(player.yaw),0,-cosf(player.yaw)});
  Zed* row[9];
  for(int i=0;i<9;i++){
   auto* z=row[i]=place(5+i*1.4f);
   float lift=start.y-z->b[horde::Chest].p.y-.10f;
   for(auto& q:z->b)q.p.y+=lift;
   z->p.y+=lift;
  }
  auto* ally=place(4);ally->mind.friendId=0;
  armed::now=gun;armed::harmNow=armed::guns[gun].harm;g::owner=0;
  g::start(start,dir,gun);horde::shot(start,dir,reach,gun!=1);g::finish(gun,false);
  bool correct=ally->hp==ally->full;float total=0,prev=0;
  for(int i=0;i<9;i++){
   float hit=row[i]->full-row[i]->hp;
   correct&=(hit>0)==(i<expected);
   if(!rank&&i>0&&i<expected)correct&=hit<prev;
   total+=hit;prev=hit;
  }
  say(correct,"gun %d, Piercing %d hits the nearest %d at range %.0f and skips allies",gun,rank,expected,reach);
  return total;
 };
 lineShot(1,0,200,2);lineShot(0,0,200,4);lineShot(0,0,7,2);
 each(g::Piercing,[&](int r){seen_[r]=lineShot(1,r,200,r+3);lineShot(0,r,200,r+5);});
 rises(g::Piercing,"total force");
}
{
 fresh();closeMenu();showMap=0;leap=false;
 auto press=[](int k){keyEvent(k,true);keyEvent(k,false);};
 say(b.deal(),"offer powers");unsigned serial=b.serial;
 for(int i=0;i<100;i++)visionTick(1.f/60);
 press(27);press('O');
 say(menu&&!photo&&b.pending,"pausing a choice cannot strand it in photo mode");
 press(27);director.grab=.8f;
 say(!menu&&choosing()&&hand.ready()&&b.serial==serial&&combatCue(),"resume the same hand while grabbed");
 press(32);
 say(!leap&&!b.pending&&b.level==1,"space chooses one mark without jumping");
 director.grab=0;for(int i=0;i<70;i++)visionTick(1.f/60);
 say(!visionOpen()&&flowing()==1,"resume combat after picking");
 hand=Hand();
}
{
 fresh();foley::tail.store(foley::head.load());
 auto count=foley::head.load();g::emit(g::Rebound,me(),me()+V3{1,0,0},g::Ricochet);
 say(foley::head.load()==count,"a rebound emits no synthetic bounce sound");
}
each(g::Ricochet,[&](int r){fresh({{g::Ricochet,r}});auto* a=place(8);auto* c=place(8,5);auto* d=place(8,r==1?9.5f:9);pull(*a);run(.6f);seen_[r]=(c->hp<c->full)+(d->hp<d->full);say(c->hp<c->full,"Ricochet %d reaches the next one",r);say(r<3||d->hp<d->full,"Ricochet III rebounds twice");});
each(g::DoubleTap,[&](int r){fresh({{g::DoubleTap,r}});auto* z=place(9,0,1e6f);float h=z->hp;for(int i=0;i<24;i++)pull(*z);float direct=h-z->hp;run(.3f);seen_[r]=h-z->hp-direct;int n=int(b.val(g::DoubleTap));say(b.volleys==24&&seen_[r]>direct/n*.5f,"Double Tap %d echoes every %d",r,n);});rises(g::DoubleTap,"echo damage");
// ---- Elements and modifiers
each(g::Inferno,[&](int r){fresh({{g::Inferno,r}});auto* z=place(9);for(int i=0;i<5;i++)pull(*z);float h=z->hp;say(z->mind.burn>0&&g::alight[z-zed].on,"Inferno %d catches",r);run(6);seen_[r]=h-z->hp;say(z->mind.burn<=0&&!g::alight[z-zed].on,"Inferno %d goes out, and so does its light",r);});rises(g::Inferno,"burn");
each(g::Venom,[&](int r){fresh({{g::Venom,r}});auto* a=place(9);Zed* c[4];for(int i=0;i<4;i++)c[i]=place(9,1.7f*(i+1));pull(*a);run(5.5f);seen_[r]=0;for(auto* z:c)seen_[r]+=z->hp<z->full;say(a->hp<a->full-plain[0]&&seen_[r]==r-1,"Venom %d passes to %.0f",r,seen_[r]);});
each(g::Thunder,[&](int r){fresh({{g::Thunder,r}});auto* a=place(9);Zed* c[5];for(int i=0;i<5;i++)c[i]=place(9,1.6f*(i+1));pull(*a);run(.6f);seen_[r]=0;for(auto* z:c)seen_[r]+=z->hp<z->full;say(seen_[r]==r,"Thunder %d jumps to %.0f",r,seen_[r]);});
each(g::Frostbite,[&](int r){fresh({{g::Frostbite,r}});auto* z=place(9);pull(*z);run(.12f);say(z->chilled&&z->mind.slow,"Frostbite %d chills",r);int n=1;while(!z->mind.frozen&&n<9){pull(*z);n++;}say(r==1?n==9:n==5-r+1,"Frostbite %d freezes after %d",r,n);if(r>1){run(3);say(!z->mind.frozen,"and thaws");}});
each(g::Corrosion,[&](int r){fresh({{g::Corrosion,r}});auto* z=place(9);for(int i=0;i<9;i++)pull(*z);seen_[r]=g::status(*z).stacks;float hit=pull(*z)/plain[0];say(seen_[r]==2*r&&absf(hit-1-.14f*r)<.05f,"Corrosion %d stops at %.0f stacks, x%.2f",r,seen_[r],hit);run(6);say(!z->eaten,"and wears off");});
each(g::Volatile,[&](int r){fresh({{g::Volatile,r}});auto* w=place(11,2.2f);int n=0;while(w->hp==w->full&&n<12){kill(*place(11));n++;run(.05f);}seen_[r]=n;say(n==7-r,"Volatile %d bursts on kill %d",r,n);});
// ---- Empty magazine
each(g::Breakwater,[&](int r){fresh({{g::Breakwater,r}});float R=b.val(g::Breakwater);auto* a=place(R-.8f);auto* c=place(R+1.2f);int casts=tide.casts;empty_(0);run(1);say(tide.casts==casts+1&&a->hp<a->full&&size(a->v)>.5f&&c->hp==c->full,"Breakwater %d moves what stands within %.0f m",r,R);});
each(g::Hellgate,[&](int r){fresh({{g::Hellgate,r}});empty_(0);int n=0;float span=0;for(auto& z:g::zones)if(z.left>0){n++;span=z.left;}seen_[r]=n*span;say(n==2*int(b.val(g::Hellgate)),"Hellgate %d opens %d",r,n);});rises(g::Hellgate,"burning ground");
each(g::Static,[&](int r){fresh({{g::Static,r}});auto* z=place(3);auto* f=place(6.4f,1);empty_(0);seen_[r]=z->stun;say(z->stun>=.45f&&(f->stun>0)==(r==3),"Static %d holds for %.1f",r,z->stun);});rises(g::Static,"stun");
each(g::BloodMoon,[&](int r){fresh({{g::BloodMoon,r}});for(int i=0;i<4;i++)kill(*place(11,i));b.hp=40;b.regen=9;empty_(0);seen_[r]=b.hp-40;say(absf(seen_[r]-8*r)<.1f,"Blood Moon %d gives %.0f for four",r,seen_[r]);b.hp=40;empty_(0);say(b.hp==40,"and nothing for none");});
each(g::Ghost,[&](int r){fresh({{g::Ghost,r}});auto* z=place(9);empty_(0);say(absf(b.ghost-r)<.01f&&g::nearestPlayer(z->p)<0,"Ghost %d hides",r);run(r+.1f);say(g::nearestPlayer(z->p)==0,"until it does not");});
each(g::Aftershock,[&](int r){fresh({{g::Aftershock,r}});empty_(0);auto* z=place(9,0,1e6f);int n=0;while(n<9&&pull(*z)>plain[0]*1.3f)n++;say(n==(r==1?2:r==2?3:5),"Aftershock %d lifts %d shots",r,n);});
// ---- Defence
each(g::Thorns,[&](int r){fresh({{g::Thorns,r}});auto* z=place(1.5f);run(2.2f);seen_[r]=z->full-z->hp;say(seen_[r]>0&&(z->stun>0)==(r==3),"Thorns %d hurts",r);});rises(g::Thorns,"damage");
each(g::IronSkin,[&](int r){fresh({{g::IronSkin,r}});g::hurt(0,20);seen_[r]=100-b.hp;say(absf(seen_[r]-20*(1-.12f*r))<.01f,"Iron Skin %d takes %.1f of 20",r,seen_[r]);});
each(g::Vampire,[&](int r){fresh({{g::Vampire,r}});b.hp=50;kill(*place(9));say(absf(b.hp-50-b.val(g::Vampire))<.01f,"Vampire %d gives %.1f",r,b.hp-50);b.hp=10;for(int i=0;i<20;i++)kill(*place(11,i*.4f-4));say(b.hp<=34.1f,"Vampire %d cannot outrun its purse (%.0f)",r,b.hp);});
each(g::SecondWind,[&](int r){fresh({{g::SecondWind,r}});g::hurt(0,500);say(b.hp==b.val(g::SecondWind)&&b.second,"Second Wind %d rises with %.0f",r,b.hp);b.grace=0;if(r<3)b.set(g::SecondWind,r+1);g::hurt(0,500);say(b.hp==0,"once, and raising the rank does not give it back");});
each(g::Sanctuary,[&](int r){fresh({{g::Sanctuary,r}});b.barrier=0;run(.1f);seen_[r]=b.shield;say(b.shield==16+8*r,"Sanctuary %d shields %.0f",r,b.shield);g::hurt(0,45);say(b.shield==0&&b.barrier>=10,"breaks and rests");run(3);say(b.shield==0,"and does not return at once");});
each(g::Retaliation,[&](int r){fresh({{g::Retaliation,r}});auto* z=place(2);auto* f=place(4.2f,.4f);g::hurt(0,5);say(z->stun>0&&(z->hp<z->full)==(r>1)&&(f->stun>0)==(r==3),"Retaliation %d answers",r);float s=z->stun;z->stun=0;g::hurt(0,5);say(z->stun==0,"but not twice at once (%.1f)",s);});
// ---- Movement
each(g::Haste,[&](int r){fresh({{g::Haste,r}});say(absf(g::speed()-1-.08f*r)<.001f,"Haste %d",r);});
each(g::Featherweight,[&](int r){fresh({{g::Featherweight,r}});say(absf(g::lift()-1-.12f*r)<.001f,"Featherweight %d",r);});
each(g::Momentum,[&](int r){fresh({{g::Momentum,r}});b.charge=1;auto* z=place(9);float x=pull(*z)/plain[0],y=pull(*z)/plain[0];say(absf(x-1-.30f*r)<.04f&&absf(y-1)<.04f,"Momentum %d x%.2f, once",r,x);});
each(g::Trailblazer,[&](int r){fresh({{g::Trailblazer,r}});int n=0;for(int i=0;i<60;i++){b.sprinting=true;b.at=b.at+V3{sinf(player.yaw),0,-cosf(player.yaw)}*.11f;b.at.y=ground(b.at.x,b.at.z);g::maintain(0,1/60.f);}for(auto& z:g::zones)n+=z.left>0&&z.kind==g::Print;seen_[r]=n*b.val(g::Trailblazer)*b.alt(g::Trailblazer);say(n>=2,"Trailblazer %d leaves %d",r,n);});rises(g::Trailblazer,"heat");
each(g::Thunderstep,[&](int r){fresh({{g::Thunderstep,r}});auto* z=place(3);auto* f=place(5.4f,1);auto leap_=[&](float h){b.at=me()+V3{0,h,0};b.air=true;g::maintain(0,.016f);b.wasAir=true;b.high=b.at.y;b.at=me();b.air=false;g::maintain(0,.016f);};leap_(.3f);say(z->stun==0,"a small step is nothing");leap_(1.1f);say(z->stun>.5f&&(z->hp<z->full)==(r>1)&&(f->stun>0)==(r==3),"Thunderstep %d lands",r);});
each(g::Phantom,[&](int r){fresh({{g::Phantom,r}});kill(*place(9),0,true);b.sprinting=true;say(absf(b.phase-b.val(g::Phantom))<.01f&&g::nearestPlayer(me())<0,"Phantom %d slips away",r);b.sprinting=false;say(g::nearestPlayer(me())==0,"only while running");});
// ---- Streaks
each(g::Bloodlust,[&](int r){fresh({{g::Bloodlust,r}});streak(6);g::maintain(0,.01f);seen_[r]=b.fire;run(3);say(b.fire==1,"Bloodlust %d ends with the chain",r);});rises(g::Bloodlust,"rate");
each(g::Reaper,[&](int r){fresh({{g::Reaper,r}});auto* w=place(6,3,100);w->hp=30;auto* s=place(6,-3,100);int n=0;while(raid::lives(*w)&&n<20){kill(*place(12,(n%5)-2));n++;run(.02f);}say(n==int(b.val(g::Reaper))&&s->hp==100,"Reaper %d culls the weak at %d and spares the rest",r,n);});
each(g::Deadeye,[&](int r){fresh({{g::Deadeye,r}});int n=0;while(!b.primed&&n<9){kill(*place(9),0,true);n++;}auto* a=place(9);auto* c=place(9,1.6f);pull(*a);say(n==6-r&&c->hp<c->full&&!b.primed,"Deadeye %d primes after %d",r,n);});
each(g::Harvest,[&](int r){fresh({{g::Harvest,r}});streak(3);updateReload();say(absf(armed::reloadRate-1-b.val(g::Harvest))<.001f,"Harvest %d x%.2f",r,armed::reloadRate);armed::reloadRate=1;});
each(g::Rampage,[&](int r){fresh({{g::Rampage,r}});streak(7);auto* z=place(9);seen_[r]=pull(*z)/plain[0];say(absf(seen_[r]-1-.15f*r)<.04f,"Rampage %d x%.2f",r,seen_[r]);});
each(g::Overkill,[&](int r){fresh({{g::Overkill,r}});auto* a=place(9);a->hp=2;pull(*a);seen_[r]=b.excess;auto* z=place(9);float x=pull(*z);say(b.excess==0&&x>plain[0]+seen_[r]*.8f&&seen_[r]<=b.alt(g::Overkill),"Overkill %d carries %.0f",r,seen_[r]);fresh({{g::Overkill,r}});kill(*place(9),0,true);say(b.excess==0,"nothing from a headshot");});rises(g::Overkill,"carried");
// ---- Major powers
each(g::GravityWell,[&](int r){fresh({{g::GravityWell,r}});auto* a=place(9);auto* c=place(9,2.8f);pull(*a);float v=0;for(int i=0;i<60;i++){run(1/60.f);V3 in=unit(a->p-c->p);v=mx(v,dot(c->v,in));}say(v>.8f&&b.well>10,"Gravity Well %d draws them in at %.1f",r,v);});
each(g::Meteor,[&](int r){fresh({{g::Meteor,r}});auto* z=place(12);streak(6);int marks_=0;for(auto& q:g::zones)marks_+=q.left>0&&q.kind==g::Fall;run(1.1f);seen_[r]=z->full-z->hp;int after=0;for(auto& q:g::zones)after+=q.left>0&&q.kind==g::Print;say(marks_==1&&(after>0)==(r==3),"Meteor %d falls once",r);});
each(g::Judgement,[&](int r){fresh({{g::Judgement,r}});b.judgement=0;auto* z=place(10,0,900);place(8,2,300);run(.4f);seen_[r]=900-z->hp;say(absf(seen_[r]-b.val(g::Judgement))<1&&b.judgement>b.alt(g::Judgement)-1,"Judgement %d strikes the toughest for %.0f",r,seen_[r]);});rises(g::Judgement,"strike");
each(g::Necromancy,[&](int r){fresh({{g::Necromancy,r}});kill(*place(9));auto& f=g::allies[0];say(f.index>=0&&absf(f.left-(3+3*r))<.1f&&zed[f.index].mind.friendId==0,"Necromancy %d raises one",r);auto* z=&zed[int(mx(0,f.index))];int n0=b.progress;z->hp=1;V3 e=armed::eyeAt();horde::shot(e,unit(z->b[horde::Chest].p-e),100,true);say(raid::lives(*z)&&b.progress==n0,"who cannot be shot for credit");});
each(g::SpectralTwin,[&](int r){fresh({{g::SpectralTwin,r}});auto* z=place(9);float h=z->hp;float d=pull(*z);run(.3f);seen_[r]=(h-z->hp-d)/plain[0];say(seen_[r]>.2f&&absf(b.twin+.3f-b.val(g::SpectralTwin))<.08f,"Spectral Twin %d adds %.2f",r,seen_[r]);});
each(g::TimeFracture,[&](int r){fresh({{g::TimeFracture,r}});auto* z=place(6);auto* f=place(16);g::hurt(0,75);run(.15f);say(z->mind.dragged&&!f->mind.dragged&&g::speed()==1,"Time Fracture %d slows only the near",r);run(b.val(g::TimeFracture)+.2f);say(!z->mind.dragged,"and lets go");b.hp=40;b.grace=0;g::hurt(0,20);say(b.slow==0,"no second one while still hurt");});
// ---- Support
each(g::Brotherhood,[&](int r){fresh({{g::Brotherhood,r}});auto* z=place(9);float a=pull(*z)/plain[0];for(int i=0;i<3;i++)place(4,i*1.6f-1.6f)->p.y-=0;auto* q=place(9,6);float c=pull(*q)/plain[0];say(absf(a-1)<.03f&&absf(c-1-.10f*r)<.03f,"Brotherhood %d alone needs three near (x%.2f)",r,c);
 fresh({{g::Brotherhood,r}});g::party[1].active=true;g::party[1].at=me()+V3{4,0,0};c=pull(*place(9))/plain[0];say(absf(c-1-.10f*r)<.03f,"or one friend");});
each(g::FieldMedic,[&](int r){fresh({{g::FieldMedic,r}});auto& a=g::party[1];a.active=true;a.at=me()+V3{3,0,0};a.hp=50;kill(*place(9));say(absf(a.hp-50-2*r)<.01f,"Field Medic %d mends a friend by %.1f",r,a.hp-50);kill(*place(9));say(absf(a.hp-50-2*r)<.01f,"at a limited rate");fresh({{g::FieldMedic,r}});b.hp=50;kill(*place(9));say(b.hp>50,"and yourself a little when alone");});
each(g::Guardian,[&](int r){fresh({{g::Guardian,r}});auto& a=g::party[1];a.active=true;a.at=me();a.hp=30;b.guardian=0;run(.05f);say(a.shield==b.val(g::Guardian)&&b.shield==0,"Guardian %d covers the weakest with %.0f",r,a.shield);});
each(g::WarCry,[&](int r){fresh({{g::WarCry,r}});g::party[1].active=true;g::party[1].at=me();streak(3);say(absf(g::party[1].haste-b.val(g::WarCry))<.01f,"War Cry %d carries",r);g::party[1].haste=0;b.streak=0;b.chain=0;streak(3);say(g::party[1].haste==0,"once per breath");});
each(g::Sacrifice,[&](int r){fresh({{g::Sacrifice,r}});auto& a=g::party[1];a.active=true;a.at=me();a.hp=40;g::hurt(0,75);say(absf(a.hp-40-b.val(g::Sacrifice))<.01f,"Sacrifice %d gives %.0f",r,a.hp-40);b.sacrifice=0;b.grace=0;b.hp=29;a.hp=40;g::hurt(0,2);say(a.hp==40,"and rearms only above the line");});
each(g::LastStand,[&](int r){fresh({{g::LastStand,r}});g::party[1].active=true;g::party[1].hp=0;g::party[1].down=9;run(.05f);seen_[r]=pull(*place(9))/plain[0];say(absf(seen_[r]-1-.16f*r)<.04f,"Last Stand %d x%.2f",r,seen_[r]);g::party[1].hp=50;run(.05f);say(!b.stand,"ends when a friend is up");});
{int n=0;for(bool t:tested)n+=t;say(n==48,"all 48 cards exercised, %d",n);}
// ---- The twelve
{fresh({{g::Inferno,2},{g::Volatile,2}},g::Supernova);auto* a=place(9);auto* c=place(9,2);pull(*a);run(.12f);a->hp=1;run(.2f);say(!lives(*a)&&c->mind.burn>0,"Supernova: the burning dead light a neighbour");fresh({{g::Inferno,2},{g::Volatile,2}});a=place(9);c=place(9,2);pull(*a);run(.12f);a->hp=1;run(.2f);say(c->mind.burn<=0,"but never without being chosen");}
{fresh({{g::Thunder,2},{g::Ricochet,2}},g::ChainReaction);auto* a=place(9);Zed* c[6];for(int i=0;i<6;i++)c[i]=place(9,1.8f*(i+1));pull(*a);run(.9f);int n=0;for(auto* z:c)n+=z->hp<z->full;say(n>=4,"Chain Reaction reaches %d",n);}
{fresh({{g::Frostbite,2},{g::Executioner,2}},g::Shatter);auto* a=place(8);auto* c=place(10,.6f);while(!a->mind.frozen)pull(*a);kill(*a);say(c->hp<c->full,"Shatter throws shards on");auto* back=place(5,3);float h=back->hp;run(1);auto* d=place(8,-4);while(!d->mind.frozen)pull(*d);kill(*d);say(back->hp==h,"in a fan, not a ring");}
{fresh({{g::Venom,2},{g::GravityWell,2}},g::PlagueCore);auto* a=place(9);auto* c=place(9,3);pull(*a);run(.6f);say(c->sick,"Plague Core shares its dose");}
{fresh({{g::Breakwater,3},{g::Hellgate,2}},g::SolarFlare);auto* a=place(6);empty_(0);run(1.1f);int n=0;for(auto& q:g::zones)n+=q.left>0&&q.kind==g::Print;say(a->mind.burn>0&&n>3,"Solar Flare lights what it shoves and %d patches",n);}
{fresh({{g::Vampire,2},{g::Bloodlust,2}},g::BloodGod);b.hp=20;b.regen=99;streak(3);say(b.hp>=27.9f&&g::speed()>1.1f,"Blood God heals %.0f and quickens",b.hp-20);}
{fresh({{g::Thunderstep,2},{g::Meteor,2}},g::Armageddon);b.judgement=0;b.at=me()+V3{0,2,0};b.air=true;g::maintain(0,.016f);b.at=me();b.air=false;g::maintain(0,.016f);std::vector<V3> at;for(auto& q:g::zones)if(q.left>0&&q.kind==g::Fall)at.push_back(q.at);bool apart=true;for(size_t i=0;i<at.size();i++)for(size_t j=0;j<i;j++)apart&=size(at[i]-at[j])>4;say(at.size()>=2&&at.size()<=3&&apart,"Armageddon calls %d strikes, apart",int(at.size()));}
{auto twin=[&](bool f){fresh({{g::SpectralTwin,2},{g::DoubleTap,2}},f?int(g::FiringSquad):-1);auto* z=place(9);float h=z->hp,d=pull(*z);run(.4f);return h-z->hp-d;};float x=twin(false),y=twin(true);say(y>x*1.4f,"Firing Squad adds a second line %.0f to %.0f",x,y);}
{fresh({{g::Thorns,2},{g::Static,2}},g::ElectricField);auto* z=place(1.5f);run(.1f);say(z->stun>.5f&&z->mind.jolt>0,"Electric Field seizes");}
{fresh({{g::Necromancy,2},{g::Inferno,2}},g::Hellhound);kill(*place(9));auto& f=g::allies[0];auto* z=place(9,1);zed[f.index].p=z->p+V3{1,0,0};f.bite=0;g::allyAI(zed[f.index],.02f);say(z->mind.burn>0,"Hellhound sets fire to what it strikes");}
{fresh({{g::Piercing,2},{g::Thunder,2}},g::Railgun);auto* a=place(6);auto* c=place(8);for(auto* z:{a,c}){float up=eyeHeight-.48f-z->b[horde::Chest].p.y;for(auto& q:z->b)q.p.y+=up;z->p.y+=up;}Zed* s=place(8,3);V3 e=armed::eyeAt()-V3{0,.38f,0},d=unit(V3{sinf(player.yaw),0,-cosf(player.yaw)});armed::now=0;armed::harmNow=54;g::start(e,d,0);horde::shot(e,d,200,true);g::finish(0,false);run(.4f);say(s->hp<s->full,"Railgun forks from a body it passed");}
{fresh({{g::GravityWell,2},{g::Volatile,2}},g::Singularity);auto* a=place(9);auto* c=place(9,2.5f);pull(*a);run(2);float h=c->hp;run(.6f);say(c->hp<h-60,"Singularity ends in a blast of %.0f",h-c->hp);}
// ---- Friends
{fresh();auto& a=g::party[1];a.active=true;a.at=me()+V3{2,0,0};a.set(g::Frostbite,2);a.set(g::Executioner,2);a.fusion=g::Shatter;a.level=5;auto* z=place(8);auto* c=place(10,.5f);auto as=[&](int who){armed::now=0;armed::harmNow=54;V3 e=armed::eyeAt(),d=unit(z->b[horde::Chest].p-e);g::owner=who;g::start(e,d,0);horde::shot(e,d,100,true);g::finish(0,false);g::owner=0;};
 for(int i=0;i<8&&!z->mind.frozen;i++)as(1);say(z->mind.frozen,"a friend freezes it");z->hp=1;as(0);say(c->hp<c->full&&b.progress==g::unitKill&&a.progress==g::unitKill,"you finish it: their Shatter, and the kill counts once for both of you (%d, %d)",b.progress,a.progress);}
{fresh();auto& a=g::party[1];a.active=true;a.at=me();auto* z=place(9,0,100);g::owner=1;g::root=g::begin_();g::fireOn(*z,0,9,200,g::core(*z),horde::Chest);g::owner=0;run(1);say(!lives(*z)&&a.progress==g::unitKill&&b.progress==g::unitKill&&a.total==1&&b.total==0,"a kill by fire belongs to whoever lit it and brings both closer");}
{g::Trail_ w;int won=w.won(900,true);for(float d=899;d>=800;d-=1)won+=w.won(d,true);int paid=int(100/g::quietStep)*g::unitKill;say(won==paid,"a hundred quiet metres are paid once (%d)",won);for(int k=0;k<5;k++)won+=w.won(850,true)+w.won(800,true);say(won==paid,"walking them again is worth nothing");for(float d=799;d>=700;d-=1)won+=w.won(d,false);say(won==paid,"nor is ground gained while hunted");}
{fresh();for(int i=1;i<4;i++){g::party[i].active=true;g::party[i].at=me();g::party[i].hp=100;}raid::phase=raid::Crossing;g::earn(4000);run(.2f);int n=0;for(auto& q:g::party)n+=q.pending;say(n==4,"all four are shown their marks at the same moment (%d)",n);say(raid::holding(),"and the world waits for the last of them");for(int i=0;i<3;i++)g::party[i].choose(g::party[i].serial,0);say(raid::holding(),"three are not enough");g::party[3].choose(g::party[3].serial,0);say(!raid::holding(),"four are");for(int i=1;i<4;i++)g::party[i].active=false;}
// ---- Abuse
{fresh({{g::Breakwater,3}});int c=tide.casts;for(int i=0;i<12;i++){auto* z=place(9);pull(*z,3,true);}say(tide.casts-c<=2,"a pump loaded one shell at a time cannot farm the wave (%d in 12)",tide.casts-c);
 fresh({{g::Breakwater,3}});c=tide.casts;for(int i=0;i<59;i++)pull(*place(6),5,false);pull(*place(6),5,true);say(tide.casts==c+1,"a real tank does it once");g::finish(5,true);g::finish(5,true);say(tide.casts==c+1,"and a repeated message adds nothing");}
{fresh({{g::Frostbite,3},{g::Corrosion,3}});auto* z=place(6);pull(*z,3);say(g::status(*z).ice==1&&g::status(*z).stacks==1,"nine pellets count as one hit (%d)",g::status(*z).ice);fresh({{g::Frostbite,3}});z=place(5);for(int i=0;i<10;i++){pull(*z,5);run(.1f);}run(.6f);say(g::status(*z).ice+3*z->mind.frozen<=3,"and one second of flame counts as two, not ten");}
{fresh({{g::Executioner,3},{g::Rampage,3},{g::Brotherhood,3},{g::LastStand,3}});streak(8);for(int i=0;i<3;i++)place(4,i*1.5f);b.stand=true;b.hp=20;float x=pull(*place(12,3))/plain[0];say(absf(x-2.72f)<.01f,"full progression x1.36 with sustained damage capped at x2 (x%.2f)",x);b.set(g::Frenzy,3);b.set(g::Bloodlust,3);b.haste=9;b.chain=9;g::maintain(0,.01f);say(absf(b.fire-1.7f)<.001f,"rate stops at +70%% (x%.2f)",b.fire);}
{fresh({{g::Volatile,3},{g::Inferno,3},{g::Reaper,3}},g::Supernova);for(int i=0;i<90;i++){auto* z=place(7+(i/10)*.8f,(i%10)*.8f-4,40);(void)z;}int before=horde::killed;auto* t=place(7,.2f,1);kill(*t);int one=horde::killed-before;run(.5f);int most_=0;for(auto& c:g::chains)most_=mx(most_,c.n);say(one<=1+g::maxVictims*2&&most_<=g::maxVictims,"one shot into ninety brings down %d and stops",one);say(g::written-g::read==0,"no deaths left unanswered");
 int p0=b.progress,k0=horde::killed;for(int i=0;i<60;i++){for(auto& z:zed)if(g::hostile(z)){kill(z);break;}run(.05f);}run(6);say(b.progress-p0==(horde::killed-k0)*g::unitKill,"each body is worth one kill however it fell: %d for %d",(b.progress-p0)/g::unitKill,horde::killed-k0);}
{fresh();auto* z=place(9);kill(*z);int p=b.progress;pull(*z);pull(*z);say(b.progress==p,"a corpse pays nothing");}
{fresh({{g::Vampire,2}});b.gain(400);b.second=true;armed::take(2);armed::take(1);say(b.progress==400&&b.rank(g::Vampire)==2,"changing weapons keeps the run");raid::again();say(!g::self().progress&&!g::self().distinct()&&!g::self().second,"starting again does not");}
{for(int w:{0,1,2,3,4,5}){fresh({{g::Inferno,1},{g::Corrosion,1},{g::Breakwater,1}});auto* z=place(5);for(int i=0;i<5;i++)pull(*z,w);run(.5f);int c=tide.casts;empty_(w);say(z->mind.burn>0&&z->eaten&&tide.casts==c+1,"%s carries the same powers",armed::guns[w].called);}}
say(!g::zoneDrops&&!g::laterDrops&&!g::deathDrops,"nothing was dropped: %u %u %u",g::zoneDrops,g::laterDrops,g::deathDrops);
raid::leave();bool quiet=true;for(auto& p:g::plumes)quiet&=!p.n;for(auto& a:g::alight)quiet&=!a.on;for(auto& f:foley::burners)quiet&=f.want.load()==0;say(quiet,"leaving puts every fire and its voice out");
printf("powers: %d checks, %d failed\n",checks,bad);return bad!=0;
