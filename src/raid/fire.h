#pragma once
// Fire that has somewhere to come from. Each player's projector owns one jet:
// gas leaves the nozzle where the nozzle is at that instant and then belongs to
// the world, so a fast turn bends the stream instead of swinging a club. The
// same travel time drives the damage in powers.h. Nothing here touches combat
// or its random numbers; a guest builds the same picture from what it is told.
namespace gifts {
using armed::size;using armed::unit;using armed::dot;using armed::cross;using armed::lerp;
static float stormTime=0;
static float hashed(unsigned k){return float(hash1(k)&0xffffff)/16777216.f;}
static float spread_(unsigned k){return 2*hashed(k)-1;}
// ---- One stream of instanced quads, one budget -------------------------------------
struct Canvas{
 std::vector<float>& fx;V3 eye,ahead;int budget;
 void put(std::initializer_list<float> v){if(budget<=0)return;--budget;for(float f:v)fx.push_back(f);}
 bool behind(V3 p,float slack)const{return dot(p-eye,ahead)<-slack;}
 void sprite(V3 p,float r,int kind,V3 c,float a,float turn=0,V3 axis={},float length=0,float glow=1){
  if(a>.004f)put({p.x,p.y,p.z,r,axis.x,axis.y,axis.z,float(kind),c.x,c.y,c.z,a,turn,length,stormTime,glow});}
 // A rolling scrap of burning gas.
 void puff(V3 p,float r,float age,float seed,float a,float turn,float keep=1){sprite(p,r,8,{clamp(age),seed,keep},a,turn);}
 // A lick of flame rooted at p, leaning along axis. heat 0..1, seed picks its shape.
 void lick(V3 p,V3 axis,float tall,float wide,float seed,float heat,float a){
  if(a>.01f&&tall>.01f)put({p.x,p.y,p.z,tall,axis.x,axis.y,axis.z,11.f,seed,heat,a,wide,0,0,stormTime,1});}
};
static float packed(float a,float b){return floorf(clamp(a)*255.f)+clamp(b)*.996f;}
static void turnOf(V3 t,float& u,float& v){t=unit(t);u=atan2f(t.x,t.z);v=asinf(clamp(t.y,-1,1));}
// Two nodes of one strip share their place, width and direction exactly, so
// neighbouring pieces meet without a seam at any angle or quality.
struct Node{V3 p,t;float w,s,age,light;};
static void strip(Canvas& c,const Node* n,int count,int kind,float seed){
 for(int i=0;i+1<count;i++){
  auto&a=n[i];auto&b=n[i+1];if(size(b.p-a.p)<1e-4f||(c.behind(a.p,2)&&c.behind(b.p,2)))continue;
  float au,av,bu,bv;turnOf(a.t,au,av);turnOf(b.t,bu,bv);
  float bits=seed+floorf(clamp(a.light)*31+.5f)*32.f+floorf(clamp(b.light)*31+.5f)*1024.f+floorf(clamp((b.s-a.s)*100,0,511)+.5f)*32768.f;
  c.put({a.p.x,a.p.y,a.p.z,a.w,b.p.x,b.p.y,b.p.z,float(kind),au,av,bu,bv,b.w,packed(a.age,b.age),bits,a.s});
 }
}
// ---- The stream ------------------------------------------------------------------
// Pressure spends itself in the air: x(t)=reach*(1-exp(-t/tau)).
constexpr float jetReach=13.3f,jetTau=.30f,jetLife=.74f,jetStep=1/50.f;
static float jetTime(float d){return -jetTau*logf(mx(.03f,1-d/jetReach));}
static float jetRadius(float d){return .30f+.082f*d;}         // what it can burn
struct Parcel{V3 p,v,hit,n;float age,wall,went,s;unsigned seed;bool first,split;};
struct Plume{
 static constexpr int most=48;
 Parcel q[most];int n=0;float carry=0,s=0,fed=9,power=0,sizzle=0,soot=0;V3 last,aim;bool on=false,fresh=true;unsigned seed=1;
 void clear(){*this=Plume();}
 void push(V3 p,V3 d,V3 own,float late,bool head){
  if(n==most){memmove(q,q+1,sizeof(Parcel)*(most-1));--n;}
  auto& a=q[n++];a=Parcel();a.p=p;a.v=d*(jetReach/jetTau)+own*.35f;a.seed=hash1(seed+=2654435761u);a.first=head;a.s=s;s+=jetStep*17;
  auto stop=armed::trace(p-d*.45f,d,jetReach+.4f);
  a.wall=stop.stuff==armed::Air?99:mx(0,stop.far-.45f);a.hit=stop.p;a.n=stop.n;
  a.v=a.v+V3{spread_(a.seed),spread_(a.seed+1),spread_(a.seed+2)}*.9f;
  step(a,late);
 }
 static void step(Parcel& a,float dt){
  a.age+=dt;float k=expf(-dt/jetTau);V3 was=a.p;
  if(!a.split){
   a.p=a.p+a.v*(jetTau*(1-k));a.v=a.v*k;a.went+=size(a.p-was);
   if(a.went>=a.wall){ // stone takes the thrust and the gas goes round it
    a.split=true;a.p=a.hit+a.n*.07f;float speed=mn(9,size(a.v)*.45f+2);
    V3 in=unit(a.v),along=in-a.n*dot(in,a.n),out=unit(cross(a.n,absf(a.n.y)>.8f?V3{1,0,0}:V3{0,1,0}));
    V3 up_=cross(out,a.n);float q=6.2832f*hashed(a.seed+5);
    a.v=(along*.7f+out*cosf(q)+up_*(sinf(q)+.25f)+a.n*.12f)*speed;
   }
  }else{a.p=a.p+a.v*dt;a.v=a.v*expf(-dt*4.2f);float g=horde::floorOf(a.p.x,a.p.z,a.p.y);if(a.p.y<g+.06f){a.p.y=g+.06f;a.v.y=absf(a.v.y)*.2f;}}
  float loose=sm(.30f,.74f,a.age),sag=sm(.04f,.20f,a.age)*(1-sm(.26f,.46f,a.age));a.p=a.p+V3{player.wind*1.5f*loose,(1.1f+3.0f*loose)*loose-1.5f*sag,player.wind*.8f*loose}*dt;
 }
 void update(bool firing,V3 nozzle,V3 dir,V3 own,float dt){
  bool started=firing&&!on;on=firing;fed=firing?0:fed+dt;power+=((firing?1.f:0.f)-power)*(1-expf(-dt*(firing?16.f:11.f)));
  int keep=0;for(int i=0;i<n;i++){step(q[i],dt);if(q[i].age<jetLife*(q[i].split?.8f:1.f))q[keep++]=q[i];else if(keep<n&&i+1<n)q[i+1].first|=q[i].first;}n=keep;
  if(started){last=nozzle;aim=dir;carry=jetStep;s=0;}
  if(firing){ // by time, not by frame: the same gas at 30 and at 120
   float from=carry;carry+=dt;int k=0;
   while(carry>=jetStep&&k<8){
    carry-=jetStep;float f=clamp(1-carry/mx(dt,1e-4f));
    push(lerp(last,nozzle,f),unit(lerp(aim,dir,f)),own,mn(carry,dt),started&&!k);++k;
   }(void)from;last=nozzle;aim=dir;
  }
 }
};
static Plume plumes[4];
// ---- What is alight --------------------------------------------------------------
// A body burns from where it was struck. Every flame after the first waits for
// the heat to reach it, so no two of them go up the same way.
struct Catch{unsigned tag=0;int bone=horde::Chest;V3 at;float lit=-9,out=-9;bool on=false;unsigned seed=0;};
static Catch alight[horde::most];
static V3 onBody(const horde::Zed& z,int b,V3 local_){return z.b[b].at((local_-z.J[b])*z.tall);}
static void catchFire(int k,V3 world,int bone){
 if(k<0||k>=horde::most)return;auto& z=horde::zed[k];auto& a=alight[k];
 if(a.on&&a.tag==z.tint)return;
 a=Catch();a.tag=z.tint;a.bone=bone>=0&&bone<horde::bonesN?bone:int(horde::Chest);a.on=true;a.lit=stormTime;a.seed=hash1(z.tint+17);
 V3 l=z.b[a.bone].q.back().turn(world-z.b[a.bone].p)*(1/z.tall);float far=size(l);if(far>.28f)l=l*(.28f/far);a.at=z.J[a.bone]+l;
}
struct Blaze{V3 p,n;float r,left,span;unsigned seed;int who;bool wet;};
static Blaze blazes[56];static int blazeAt=0;
static V3 slope(V3 p){float e=.35f;return unit({horde::floorOf(p.x-e,p.z,p.y)-horde::floorOf(p.x+e,p.z,p.y),2*e,horde::floorOf(p.x,p.z-e,p.y)-horde::floorOf(p.x,p.z+e,p.y)});}
static bool groundFire(V3 p,float r,float span,int who){ // true when something is there to burn
 p.y=horde::floorOf(p.x,p.z,p.y+.5f);
 if(waterAt(p.x,p.z)>p.y+.02f&&!inRock(p.x,p.z))return false;
 for(auto& b:blazes)if(b.left>0&&b.who==who&&size(b.p-p)<.55f*mx(r,b.r)){b.left=mx(b.left,span);b.span=mx(b.span,span);b.r=mx(b.r,r);return true;}
 blazes[blazeAt++%56]={p,slope(p),r,span,span,hash1(unsigned(blazeAt)*77+unsigned(p.x*31)),who,player.rain>.25f&&!raid::underground()};
 return true;
}
static float fireRandom(float a,float b){static RNG r{90211u};return a+(b-a)*r.next();} // looks only
static void steam(V3 p,V3 n,int count){
 for(int i=0;i<count;i++){auto& b=armed::bit(0,p+n*.05f,n*fireRandom(.5f,1.6f)+V3{fireRandom(-.5f,.5f),fireRandom(.4f,1.3f),fireRandom(-.5f,.5f)},fireRandom(.5f,1.1f),fireRandom(.06f,.13f));
  b.grow=.8f;b.drag=2.4f;b.fall=-.5f;b.r=b.g=b.b=.62f;b.a=.20f;b.spin=fireRandom(-1,1);}
}
static void scorch(V3 p,V3 n,float r){
 armed::Bit m=armed::Bit();m.kind=3;m.p=p;m.n=n;m.size=r;m.turn=fireRandom(0,6.28f);m.r=.030f;m.g=.024f;m.b=.019f;m.a=.62f;m.life=1e9f;
 if(armed::marks.size()<140)armed::marks.push_back(m);else armed::marks[armed::markAt++%140]=m;
}
// ---- A frame -----------------------------------------------------------------------
static bool pours(int i,V3& nozzle,V3& dir,V3& own){ // is this player's trigger down, and where does it come out
 own={0,0,0};
 if(i==local){
  if(!armed::on||armed::now!=armed::flame||down())return false;
  nozzle=armed::onWeapon(armed::guns[armed::flame].muzzle);dir=unit(armed::eyeAt()+armed::toWorld({0,0,-1})*11-nozzle);own={vx,0,vz};
  return armed::sinceShot<.115f&&armed::act==armed::Firing&&armed::rounds[armed::flame]>=0;
 }
#ifdef VEYRA_SQUAD
 auto& c=armed::man::squadmates[i];if(!c.visible||c.weapon!=armed::flame||!c.actor.placed)return false;
 V3 m=armed::guns[armed::flame].muzzle;const float* g=c.actor.gunMats;
 auto at=[&](V3 v){return V3{g[0]*v.x+g[1]*v.y+g[2]*v.z+g[3],g[4]*v.x+g[5]*v.y+g[6]*v.z+g[7],g[8]*v.x+g[9]*v.y+g[10]*v.z+g[11]}+c.actor.anchor;};
 nozzle=at(m);dir=unit(at(m+V3{0,0,1})-nozzle);
 return c.poured>0;
#else
 return false;
#endif
}
static V3 emberAt;static float emberLight=0;
static void burnAll(float dt){
 emberLight=0;V3 eye=armed::eyeAt();
 auto glow=[&](V3 p,float w){float s=w/(4+dot(p-eye,p-eye));if(s>emberLight/(4+dot(emberAt-eye,emberAt-eye))){emberAt=p;emberLight=w;}};
 for(int i=0;i<4;i++){
  auto& f=plumes[i];V3 m,d,own;bool was=f.on,on=pours(i,m,d,own);if(!on)m=f.last;f.update(on,m,d,own,dt);
  {float x=m.x-player.x,y=m.z-player.z,c=cosf(player.yaw),s=sinf(player.yaw),side_=i==local?.10f:c*x+s*y,front=i==local?.45f:s*x-c*y,far=i==local?0:len(x,y);auto& b=foley::burners[i];
   b.want.store(on&&far<120?1.f:0.f);b.side.store(side_);b.front.store(front);b.far.store(far);float g=i==local?1.f:.9f;
   if(on&&!was&&far<90){foley::send(foley::Valve,.40f*g,1,side_,front,foley::Guns,3);foley::send(foley::Pilot,.44f*g,1,side_,front,foley::Guns,3,.018f);foley::send(foley::Whump,.62f*g,1,side_,front,foley::Guns,4,.052f);}
   if(!on&&was&&far<90){foley::send(foley::Sputter,.50f*g,1,side_,front,foley::Guns,3,.03f);if(i==local)foley::send(foley::Pebble,.07f,2.1f,side_,front,foley::Guns,1,.95f);}}
  if(on){
   // A nozzle pushed against stone has nowhere to send its fire but sideways.
   {float run=99;for(int j=0;j<f.n;j++)if(!f.q[j].split)run=mn(run,f.q[j].wall);glow(m+d*mn(4.2f,mx(.8f,run*.7f)),4.4f+.7f*sinf(stormTime*41)+.5f*sinf(stormTime*67+1));}
   // What has burnt rises off the far end as black, rolling smoke.
   if((f.soot-=dt)<0&&f.n>6){f.soot=player.quality==0?.11f:.065f;auto&a=f.q[int(fireRandom(0,mx(1,f.n*.34f)))];if(a.age>.30f){auto& s=armed::bit(0,a.p+V3{fireRandom(-.3f,.3f),.25f,fireRandom(-.3f,.3f)},V3{fireRandom(-.3f,.3f),fireRandom(1.4f,2.7f),fireRandom(-.3f,.3f)}+a.v*.18f,fireRandom(1.1f,2.0f),fireRandom(.26f,.46f));s.grow=.85f;s.drag=.9f;s.fall=-.5f;s.r=.022f;s.g=.020f;s.b=.018f;s.a=fireRandom(.30f,.48f);s.spin=fireRandom(-.7f,.7f);}}
   for(auto& a:f.q)if(&a<f.q+f.n&&a.split&&a.age<.75f&&(f.sizzle-=dt)<0){
    f.sizzle=.055f;auto s=armed::Air;bool cave;s=armed::inside(a.hit-a.n*.12f,cave);
    bool damp=cave||player.wet>.35f;
    if(s==armed::Water){steam(a.hit,{0,1,0},3);break;}
    if(damp)steam(a.hit,a.n,2);
    if(fireRandom(0,1)<.45f)scorch(a.hit+V3{fireRandom(-.3f,.3f),0,fireRandom(-.3f,.3f)}*(a.n.y>.6f?1.f:0.f),a.n,fireRandom(.16f,.42f));
    break;}
   if(player.rain>.2f&&!raid::underground()&&f.n>8&&fireRandom(0,1)<dt*14){auto& a=f.q[int(fireRandom(2,f.n-1))];steam(a.p+V3{0,.2f,0},{0,1,0},1);}
  }
 }
 for(int k=0;k<horde::most;k++){
  auto& a=alight[k];auto& z=horde::zed[k];
  // The message that lit it may have been lost, or sent before we joined.
  if(!a.on){if(client&&raid::lives(z)&&z.mind.burn>0&&(z.missed+=dt)>.25f)catchFire(k,z.b[horde::Chest].p,horde::Chest);continue;}z.missed=0;
  if(z.s==horde::Gone||z.s==horde::Piece||z.tint!=a.tag){a=Catch();continue;}
  bool live=raid::lives(z)&&z.mind.burn>0&&waterAt(z.p.x,z.p.z)<z.b[horde::Chest].p.y;
  if(!live&&a.out<0){a.out=stormTime;if(waterAt(z.p.x,z.p.z)>z.b[horde::Chest].p.y-.1f){a.out-=2;steam(z.b[horde::Chest].p,{0,1,0},7);}}
  if(live)a.out=-9;
  if(a.out>0&&stormTime-a.out>(raid::lives(z)?.5f:2.6f)){a.on=false;continue;}
  z.char_=mn(1,z.char_+dt*(live?.42f:.1f));
  if(live&&z.away<26)glow(z.b[horde::Chest].p,1.15f+.3f*sinf(stormTime*17+k));
  float rate=live?9.f:3.f;if(z.away<30&&fireRandom(0,1)<dt*rate){
   auto p=z.b[fireRandom(0,1)<.5f?horde::Chest:horde::Spine].p;auto& b=armed::bit(1,p+V3{fireRandom(-.2f,.2f),fireRandom(0,.4f),fireRandom(-.2f,.2f)},V3{fireRandom(-.7f,.7f),fireRandom(.9f,2.6f),fireRandom(-.7f,.7f)}-z.v*.12f,fireRandom(.35f,.9f),.0035f);
   b.fall=-.6f;b.drag=1.1f;b.length=.03f;b.glow=1;b.r=9;b.g=2.6f;b.b=.35f;
   if(fireRandom(0,1)<.4f){auto& s=armed::bit(0,p+V3{0,.5f,0},V3{0,fireRandom(.8f,1.5f),0}-z.v*.1f,fireRandom(.7f,1.4f),fireRandom(.07f,.12f));s.grow=.5f;s.drag=1.2f;s.fall=-.4f;s.r=s.g=s.b=.05f;s.a=.26f;}
  }
 }
 // One garment at a time, whichever is close, not a crackle per body.
 static float crackle=0;if((crackle-=dt)<0){int best=-1;float d=22;for(int k=0;k<horde::most;k++)if(alight[k].on&&alight[k].out<0&&horde::zed[k].away<d&&fireRandom(0,1)<.7f){d=horde::zed[k].away;best=k;}
  crackle=best<0?.1f:fireRandom(.13f,.30f);if(best>=0)raid::voice(foley::Sizzle,horde::zed[best].p,.24f,fireRandom(.62f,.95f));}
 for(auto& b:blazes)if(b.left>0){b.left-=dt*(b.wet?1.5f:1.f);glow(b.p+V3{0,.4f,0},.9f*sm(0,.5f,b.left)*mn(1.4f,b.r)+.2f*sinf(stormTime*13+b.r*9));}
}
static void drawJet(Canvas& c,Plume& f,int quality_){
 if(!f.n)return;static Node node[Plume::most+1];
 V3 m,d,own;int who=int(&f-plumes);bool on=pours(who,m,d,own);
 float far=size(f.q[f.n-1].p-c.eye);if(far>140)return;
 int strips=0;
 for(int k=0;k<strips;k++){
  int n=0;auto flush=[&]{
   if(n>1){for(int i=0;i<n;i++){V3 a=node[int(mx(0,i-1))].p,b=node[int(mn(n-1,i+1))].p;V3 t=b-a;node[i].t=size(t)>1e-4f?unit(t):V3{0,1,0};}strip(c,node,n,9,float(who*7+k*3+1));}n=0;};
  for(int i=0;i<f.n;i++){ // oldest first, so the strip runs from the far end back to the nozzle
   auto& a=f.q[i];if(a.split){flush();continue;} // round an obstacle there is no stream left, only what rolls and licks
   float u=a.age/jetLife,w=mn(.98f,.028f+.092f*mn(a.went,9.5f));
   float phase=2.094f*k+a.s*.55f;V3 dir=size(a.v)>.1f?unit(a.v):V3{0,1,0},x=unit(cross(dir,absf(dir.y)>.9f?V3{1,0,0}:V3{0,1,0})),y=cross(x,dir);
   float off=w*(k?.46f:.0f);
   node[n++]={a.p+(x*cosf(phase)+y*sinf(phase))*off,{},w*(k?.8f:1.f),a.s,u,k?.72f:1.f};
   if(a.first||(i+1<f.n&&f.q[i+1].first))flush();
  }
  if(on&&n&&n<Plume::most&&!f.q[f.n-1].split)node[n++]={m,{},.021f,f.s,0,k?.72f:1.f};
  flush();
 }
 // The body of it: solved gas, each scrap where that gas now is and as old as it
 // is. Young gas is fast, so the gaps between parcels are filled along the way.
 {struct Q_{float d;V3 p;float w,u,seed,a,turn;};static Q_ g[260];int n=0;auto lay=[&](V3 p,float w,float u,unsigned sd,float a){if(n<260&&!c.behind(p,w))g[n++]={size(p-c.eye),p,w,u,hashed(sd)*31,a,spread_(sd+3)*3.1f+spread_(sd+5)*1.1f*u};};
  auto wide=[](const Parcel& a){float u=a.age/jetLife;return a.split?.30f+.62f*u:.030f+.036f*mn(a.went,3.f)+.100f*mx(0,mn(a.went,11.f)-2.2f);};
  for(int i=0;i<f.n;i++){auto& a=f.q[i];float u=clamp(a.age/jetLife);
   lay(a.p+V3{spread_(a.seed+13),spread_(a.seed+14),spread_(a.seed+15)}*(wide(a)*.30f),wide(a)*(1.f+.35f*hashed(a.seed+16)),u,a.seed,a.split?.9f:1.f);
   V3 to_;float w1,u1;if(i+1<f.n&&!f.q[i+1].first&&!a.split&&!f.q[i+1].split){to_=f.q[i+1].p;w1=wide(f.q[i+1]);u1=f.q[i+1].age/jetLife;}else if(i+1==f.n&&on&&!a.split){to_=m;w1=.026f;u1=0;}else continue;
   float gap=size(to_-a.p);int k=int(mn(quality_==0?3:7,gap/mx(.03f,.55f*mn(wide(a),w1))));for(int j=1;j<=k;j++){float t=float(j)/(k+1),w=mix(wide(a),w1,t);unsigned sd=a.seed+j*7919u;lay(lerp(a.p,to_,t)+V3{spread_(sd),spread_(sd+1),spread_(sd+2)}*(w*.28f),w*(1.f+.3f*hashed(sd+4)),mix(u,u1,t),sd,1);}}
  std::sort(g,g+n,[](const Q_& a,const Q_& b){return a.d>b.d;});for(int i=0;i<n;i++)c.puff(g[i].p,g[i].w,.05f+.74f*g[i].u,g[i].seed,g[i].a*(.78f-.20f*g[i].u)*sm(.18f,.55f,g[i].d),g[i].turn,g[i].u<.12f?1.15f:1.f);}
 // Loose tongues break away once the pressure is gone, and a few hot grains fall out.
 int every=quality_==0?7:4;
 for(int i=0;i<f.n;i++){
  auto& a=f.q[i];float u=a.age/jetLife;if(u<.22f&&!a.split)continue;
  if(int(a.seed%every)==0){
   float turn=spread_(a.seed+9);V3 up_=unit(V3{spread_(a.seed+3)*.8f,1.f,spread_(a.seed+4)*.8f}+unit(a.v+V3{0,.01f,0})*(1.2f*(1-u)));
   float s=(.28f+.62f*hashed(a.seed+6))*(a.split?.9f:sm(.2f,.6f,u));
   c.lick(a.p+V3{turn,spread_(a.seed+21)*.5f,spread_(a.seed+2)}*(.10f+.42f*u),up_,s*1.7f,s*.58f,hashed(a.seed)*31,1-.55f*u,sinf(PI*clamp(u*1.05f))*.86f);
  }
  if(a.seed%4==1){V3 p=a.p+V3{spread_(a.seed+7),spread_(a.seed+8)*.6f-u*u*1.2f,spread_(a.seed+11)}*(.12f+.55f*u);c.sprite(p,.0045f+.004f*hashed(a.seed+12),1,{12,3.6f,.5f},.9f*(1-u),0,unit(a.v+V3{0,-.2f,0}),.05f+.1f*(1-u));}
  if(0)c.sprite(a.p+V3{0,.5f*u,0},.25f+.55f*(u-.4f),0,{.050f,.042f,.036f},.30f*(1-u)*2,a.seed%7+u*2,{},0,0);
 }

}
static const int climbs[]={horde::Chest,horde::Spine,horde::LUp,horde::RUp,horde::Neck,horde::LThigh,horde::RThigh,horde::LFore,horde::RFore,horde::Head};
static void drawBurning(Canvas& c,int quality_){
 static std::vector<std::pair<float,int>> near_;near_.clear();
 for(int k=0;k<horde::most;k++)if(alight[k].on){auto& z=horde::zed[k];float d=size(z.b[horde::Chest].p-c.eye);if(d<70&&!c.behind(z.b[horde::Chest].p,1.5f))near_.push_back({d,k});}
 std::sort(near_.begin(),near_.end());int full=0;
 for(auto& q:near_){
  auto& a=alight[q.second];auto& z=horde::zed[q.second];float t=stormTime-a.lit,gone=a.out>0?stormTime-a.out:0,fadeOut=a.out>0?1-sm(0,raid::lives(z)?.45f:2.3f,gone):1;
  V3 root=onBody(z,a.bone,a.at),drag=V3{0,1,0}-z.v*(.17f/(1+.05f*size(z.v)));
  int most_=q.first>32?2:q.first>15||full>7?4:quality_==0?6:9;++full;
  auto flame=[&](V3 p,float grown,float scale,unsigned s){
   float beat=.78f+.22f*sinf(stormTime*(6+3*hashed(s))+9*hashed(s+1));
   V3 axis=unit(drag+V3{spread_(s+2)*.32f,0,spread_(s+3)*.32f});
   c.lick(p,axis,(.30f+.95f*grown)*scale*beat,(.10f+.27f*grown)*scale,hashed(s)*41,.55f+.45f*fadeOut,mn(1,grown*1.6f)*fadeOut*.95f);
   if(q.first<18)c.lick(p+V3{spread_(s+4)*.07f,.02f,spread_(s+5)*.07f},axis,(.18f+.50f*grown)*scale,(.07f+.15f*grown)*scale,hashed(s+6)*41,1,mn(1,grown*1.4f)*fadeOut*.8f);
  };
  flame(root,sm(0,.35f,t),1.f,a.seed);
  int shown=1;
  for(int i=0;i<10&&shown<most_;i++){
   int b=climbs[i];if(b==a.bone||horde::lost(z,b))continue;
   int child=b==horde::Neck||b==horde::Head||b==horde::LFore||b==horde::RFore?b:b+1;
   V3 p=lerp(z.b[b].p,z.b[child].p,.35f+.4f*hashed(a.seed+i));
   float climb=p.y-root.y,path=size(p-root)*(climb>0?.85f:2.3f)+.22f*hashed(a.seed+i*3); // heat goes up first
   float grown=sm(0,.7f,t-path*1.15f);if(grown<=.02f)continue;
   V3 out=z.b[b].q.turn({spread_(a.seed+i*5),0,hashed(a.seed+i*7)<.55f?1.f:-1.f});
   flame(p+unit(out)*(b==horde::Chest||b==horde::Spine?.17f:.06f)*z.tall,grown,(b==horde::Chest||b==horde::Spine)?1.05f:.66f,a.seed+i*11);++shown;
  }
  if(a.out>0&&!raid::lives(z)&&q.first<25)for(int i=0;i<4;i++){V3 p=z.b[climbs[int(i)]].p+V3{0,.10f,0};c.sprite(p,.012f,2,{5*fadeOut,.8f*fadeOut,.05f},.8f*fadeOut,float(i),{});}
 }
}
static void drawGround(Canvas& c,int quality_){
 for(auto& b:blazes){
  if(b.left<=0)continue;float d=size(b.p-c.eye);if(d>90||c.behind(b.p,b.r+1))continue;
  float born=b.span-b.left,a=sm(0,.18f,born)*sm(0,.7f,b.left);int n=int((d>30?3:quality_==0?5:8)*mn(1.5f,.6f+.5f*b.r));
  for(int i=0;i<n;i++){
   float q=i*2.39996f+hashed(b.seed)*6,r=b.r*__builtin_sqrtf((i+.4f)/n)*(.72f+.38f*hashed(b.seed+i));V3 p=b.p+V3{cosf(q)*r,0,sinf(q)*r};
   float g=horde::floorOf(p.x,p.z,b.p.y);if(absf(g-b.p.y)>.75f*mx(.6f,b.r)||(waterAt(p.x,p.z)>g&&!inRock(p.x,p.z)))continue; // it stops at a ledge
   p.y=g-.03f;float beat=.7f+.3f*sinf(stormTime*(5+4*hashed(b.seed+i))+i*2),s=(.22f+.36f*hashed(b.seed+i*3))*mn(1.3f,.45f+b.r*.5f)*beat*a;
   c.lick(p,unit(V3{player.wind*.45f+spread_(b.seed+i)*.2f,1,player.wind*.25f+spread_(b.seed+i*2)*.2f}),s*2.5f,s*.78f,hashed(b.seed+i*5)*37,.62f+.3f*a,a);
  }
 }
}
static void douse(){for(auto& b:foley::burners)b.want.store(0);for(auto& p:plumes)p.clear();for(auto& a:alight)a=Catch();for(auto& b:blazes)b=Blaze();emberLight=0;}
}
