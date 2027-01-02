#pragma once
// What a round does: where it goes, what it strikes, what it throws about.
namespace armed{
struct Bit{V3 p,v;float life,age,size,grow,drag,fall,turn,spin,glow,r,g,b,a,length;int kind;V3 n;
 // Keep simulation and depth sorting independent of the surface shader.
 bool fluid=false,leavesMark=false,localBore=false;
 int material()const{return fluid?(kind==1?15:16):kind;}
};
static std::vector<Bit> bits;static std::vector<Bit> marks;static int markAt=0;
struct Case{V3 p,v;Q q;V3 w;float life;bool pistol,lying;};static Case cases[16];static int caseAt=0,freshCase=-1;static bool newFlash=false;static float flashNow=0;static V3 flashPlace,boreLaunch;
static RNG dust{0x51f15e};static float loosely(float a,float b){return a+(b-a)*dust.next();} // never the dice that aim
static Bit& bit(int kind,V3 p,V3 v,float life,float size){if(bits.size()>1500)bits.erase(bits.begin(),bits.begin()+40);bits.push_back(Bit());Bit&b=bits.back();b=Bit();b.kind=kind;b.p=p;b.v=v;b.life=life;b.size=size;b.a=1;b.r=b.g=b.b=1;b.turn=loosely(0,6.28f);return b;}
// A plume of earth standing on the surface, and a rolling fireball.
static Bit& plume_(V3 p,V3 n,float size_,float life,V3 c,float a){Bit&b=bit(12,p,{0,0,0},life,size_);b.n=n;b.r=c.x;b.g=c.y;b.b=c.z;b.a=a;b.grow=size_*.10f;return b;}
static Bit& fireball(V3 p,V3 v,float size_,float life,float from_,float heat){Bit&b=bit(8,p,v,life,size_);b.r=from_;b.g=heat;b.a=1;b.grow=size_*.55f;b.drag=2.2f;b.fall=-.7f;b.glow=1;return b;}
enum Stuff{Air,Soil,Stone,Wood,Water,Sand,Snow};
struct Strike{V3 p,n;float far;Stuff stuff;};
static void impactSound(const Strike&);static void caseSound();
static Stuff inside(V3 p,bool&cave){
 cave=false;if(inRock(p.x,p.z)){auto s=hollows::stand(p.x,p.z,p.y);if(p.y<s.floor||p.y>s.roof){cave=true;return Stone;}if(s.under)return p.y<waterAt(p.x,p.z)?Water:Air;}
 float g=ground(p.x,p.z);if(p.y<g){float sl=slopeAt(p.x,p.z);return sl>.72f?Stone:g>505?Snow:waterAt(p.x,p.z)<1&&g<3.2f?Sand:gravel(p.x,p.z)<2.5f?Stone:Soil;}
 if(p.y<waterAt(p.x,p.z))return Water;if(p.y<g+7.5f&&nearTrunk(p.x,p.z,-.24f))return Wood;
 if(solidTop&&len(p.x-player.x,p.z-player.z)<9&&p.y<solidTop(p.x,p.z))return Stone;return Air;}
static Strike trace(V3 o,V3 d,float range){
 float was=0;bool c;for(float t=.6f;t<range;){V3 p=o+d*t;Stuff s=inside(p,c);if(s!=Air){float a=was,b=t;for(int i=0;i<11;i++){float m=.5f*(a+b);if(inside(o+d*m,c)!=Air)b=m;else a=m;}p=o+d*b;s=inside(p,c);V3 n{0,1,0};
    if(s==Wood){const Trunk*k=nearTrunk(p.x,p.z,-.2f);if(k)n=unit({p.x-k->x,0,p.z-k->z});}else if(s==Water)n={0,1,0};else if(c)n=d*-1;else{float e=.18f;n=unit({ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)});}return{o+d*a,n,a,s};}
  was=t;t+=mx(.22f,mn(1.6f,t*.012f));}
 return{o+d*range,{0,1,0},range,Air};}
static void puff(V3 p,V3 n,Stuff s){
 V3 a=unit(cross(absf(n.y)<.9f?V3{0,1,0}:V3{1,0,0},n)),b=cross(n,a);auto cone=[&](float up,float out){float q=loosely(0,6.28f),r=out*__builtin_sqrtf(dust.next());return n*up+a*(r*(float)cos(q))+b*(r*(float)sin(q));};
 if(s==Water){for(int i=0;i<9;i++){Bit&w=bit(0,p,cone(loosely(1.8f,4.6f),.7f),loosely(.35f,.6f),loosely(.05f,.12f));w.grow=.5f;w.fall=9.8f;w.r=w.g=w.b=.62f;w.a=.42f;}for(int i=0;i<12;i++){Bit&w=bit(2,p,cone(loosely(2,6),1.3f),loosely(.4f,.8f),loosely(.006f,.014f));w.fall=9.8f;w.r=w.g=w.b=.7f;w.a=.7f;}return;}
 float c[3]={.105f,.082f,.055f};if(s==Stone)c[0]=.25f,c[1]=.245f,c[2]=.235f;if(s==Wood)c[0]=.26f,c[1]=.18f,c[2]=.10f;if(s==Sand)c[0]=.125f,c[1]=.105f,c[2]=.080f;if(s==Snow)c[0]=c[1]=c[2]=.80f;
 if(s==Wood)for(int i=0;i<9;i++){Bit&q=bit(1,p,cone(loosely(2.f,7.f),1.1f)+V3{0,loosely(-1.5f,1.5f),0},loosely(.25f,.5f),.0042f);q.fall=9.8f;q.length=loosely(.010f,.022f);q.r=.42f;q.g=.30f;q.b=.17f;} // splinters, along the grain
 bool soft=s==Soil||s==Sand||s==Snow;V3 off=p+n*.05f+unit(eyeAt()-p)*.10f; // a tall quick jet, then a slow cloud that the wind takes
 // The ground jumps: one solved plume along the surface normal, leaning back up
 // the shot, and a thin cloud that the wind takes.
 V3 col{c[0]*.95f,c[1]*.95f,c[2]*.95f},lean=unit(n*1.6f+unit(eyeAt()-p)*.35f+V3{loosely(-.25f,.25f),0,loosely(-.25f,.25f)});float big=s==Sand?.46f:s==Soil?.42f:s==Snow?.50f:s==Stone?.27f:.20f;
 plume_(p-n*.02f,lean,big*loosely(.85f,1.2f),s==Sand||s==Snow?.95f:.72f,col,s==Stone||s==Wood?.66f:.80f);
 for(int i=0;i<(soft?3:2);i++){Bit&q=bit(0,off+n*(big*.5f),n*loosely(.5f,1.3f)+cone(0,.35f),loosely(.9f,1.9f),loosely(.10f,.17f));q.grow=loosely(.35f,.7f);q.drag=2.6f;q.fall=-.05f;q.r=col.x;q.g=col.y;q.b=col.z;q.a=loosely(.20f,.34f);q.spin=loosely(-.5f,.5f);}
 if(s==Soil)for(int i=0;i<5;i++){Bit&q=bit(2,off,cone(loosely(1.5f,4.5f),loosely(.5f,1.8f)),loosely(.7f,1.4f),loosely(.010f,.024f));q.fall=6;q.drag=1.8f;q.r=.060f;q.g=.066f;q.b=.026f;q.spin=loosely(-9,9);}
 for(int i=0,n_=s==Soil?20:9;i<n_;i++){Bit&q=bit(2,p+n*.02f,cone(loosely(1.4f,6.2f),loosely(.6f,2.2f)),loosely(.5f,1.2f),loosely(.006f,.020f));q.fall=9.8f;q.drag=.5f;float k=loosely(.45f,1.f);q.r=c[0]*k;q.g=c[1]*k;q.b=c[2]*k;q.spin=loosely(-14,14);}
 if(s==Stone)for(int i=0,n_=int(loosely(4,11));i<n_;i++){Bit&q=bit(1,p,cone(loosely(2,9),loosely(1.5f,4)),loosely(.08f,.30f),.0022f);q.fall=7;q.drag=1.2f;q.glow=1;q.r=26;q.g=13;q.b=4;q.length=.022f;}
 Bit m=Bit();m.kind=3;m.p=p;m.n=n;m.size=s==Soil||s==Sand||s==Snow?loosely(.045f,.07f):loosely(.026f,.040f);m.turn=loosely(0,6.28f);float k=s==Stone?1.25f:.55f;m.r=c[0]*k;m.g=c[1]*k;m.b=c[2]*k;m.a=.92f;m.life=1e9f;if(marks.size()<140)marks.push_back(m);else marks[markAt++%140]=m;}
static float (*struck)(V3,V3,float,bool)=nullptr;static void (*strike_)()=nullptr;static void (*stains)(std::vector<float>&)=nullptr,(*sparks)(std::vector<float>&)=nullptr; // bodies in the way, when there are any: see horde/fall.h
static float harmNow=54; // what this round does to flesh
static int lastStuff=0;static float lastFar=0;
// Evaluate at trigger time, after movement. Short bursts stay tight, a
// shoulder stock reins in sustained fire and the SMG tolerates strafing.
static float dispersion(int w,float speed,bool air,float scope,float bloom){
 float motion=mn(1,speed/3.f)*(w==4?.62f:w==1?.90f:w==3?.86f:1.80f);
 float error=guns[w].spread*(.49f+motion+(air?1.38f:0))+
             (w==4?.008f:w==2?.016f:.011f)*bloom*bloom;
 // Keep a settled first shot on the reticle. Movement and burst heat
 // still affect the cone. The shotgun's other pellets use their own fan.
 float focus=sm(.05f,.97f,scope);
 float spread=error*mix(.79f,.031f,focus);
 float unsteady=clamp(bloom*2+speed*.41f+(air?1.f:0.f));
 return spread*mix(1,unsteady,focus)*(mastery>=1?.76f:1.f);
}
// Probe the outside edge of the ready grip independently of the shot.
// Use the uncorrected grip so drawing back never clears its own contact.
static float guardRoom(){
 V3 d=unit(aimed()),e=eyeAt();
 for(float t=.30f;t<1.f;t+=.115f){
  V3 p=e+toWorld({.22f-.105f*t,-.13f,0})+d*t;
  bool cave=false;
  Stuff s=inside(p,cave);
  if((s!=Air&&s!=Water)||(nearTrunk(p.x,p.z,-.17f)&&p.y<ground(p.x,p.z)+7.5f))
   return 1-sm(.34f,1.f,t);
 }
 return 0;
}
static float roomAhead(){
 V3 d=unit(aimed()),e=eyeAt();
 // With a separate fore-end probe use a barrel radius of 5 cm. The
 // trunk index already includes 20 cm of clearance for the player.
 float margin=views::port()?-.15f:.02f;
 for(float t=.35f;t<1.15f;t+=.1f)
  if(nearTrunk(e.x+d.x*t,e.z+d.z*t,margin)&&e.y+d.y*t<ground(e.x,e.z)+6)return t;
 auto s=trace(eyeAt()-d*.35f,d,1.62f);return s.stuff==Stone||s.stuff==Wood||s.stuff==Soil?mx(0,s.far-.35f):9;}
static bool softShake=false;static bool raid_soft(){return softShake;}
static void (*notifyShot)(V3,V3,int)=nullptr;
static void shoot(){
 auto&g=guns[now];auto&p=player;cool=mx(cool,-.012f)+60/(g.rpm*gifts::rate());bool lightPilot=sinceShot>.24f;sinceShot=0;shots++;if(!endless)rounds[now]--;
 memcpy(from,pose,sizeof pose);queue_.assign({g.fire});head_=g.fire.a;act=Firing;fade=0;fadeFor=.018f;
 // Down the middle of the view, a little off when moving or firing long.
 float open=dispersion(now,len(vx,vz),airborne,aim,heat),q=any(0,6.28f),r=open*__builtin_sqrtf(dice.next());V3 d=unit(aimed(r*(float)cos(q),r*(float)sin(q)));harmNow=g.harm;if(gifts::beginShot)gifts::beginShot(eyeAt(),d,now);if(notifyShot)notifyShot(eyeAt(),d,now);Strike s=trace(eyeAt(),d,g.range);if(struck){float f=struck(eyeAt(),d,s.far,!side());if(f<s.far-.01f){s.p=eyeAt()+d*f;s.far=f;s.stuff=Air;}}
 for(int k=1;k<g.pellets;k++){float a=any(0,6.28f),b=(.024f+open*.38f)*__builtin_sqrtf(dice.next());V3 e=unit(aimed(b*(float)cos(a),b*(float)sin(a)));Strike t=trace(eyeAt(),e,g.range);bool body=false;if(struck){float f=struck(eyeAt(),e,t.far,!side());if(f<t.far-.01f)body=true;}if(!body&&t.stuff!=Air)puff(t.p,t.n,t.stuff);}
 if(gifts::endShot)gifts::endShot(now,rounds[now]==0&&!endless);
 V3 mz=onWeapon(g.muzzle);
 if(now==flame){
  (void)lightPilot; // the stream has a voice of its own: see raid/fire.h
  flashPlace=mz+d*mn(s.far,1.55f);flashNow=.58f;heat=mn(1,heat+.11f);
  kickAt.hit({0,.016f,.079f});kickTurn.hit({.065f,any(-.04f,.04f),.03f});return;
 }
 if(s.stuff!=Air)puff(s.p,s.n,s.stuff);lastStuff=s.stuff;lastFar=s.far;
 // The ray already dealt damage. Only occasional long rifle shots burn visibly.
 if(!side()&&now!=3&&shots%5==0&&size(s.p-mz)>20.f){
  Bit&t=bit(13,mz,{},.12f,.0036f);
  t.n=s.p;t.length=.38f;t.glow=1;t.r=9;t.g=3.8f;t.b=1.45f;t.a=.52f;
 }
 // Flash, smoke, brass.
 // Spawn at the muzzle after recoil is evaluated. A slow frame previously
 // consumed the entire flash before the first draw.
 static const float plume[]={.098f,.060f,.118f,.150f,.070f};
 float dim=any(.82f,1.14f);flashNow=dim;flashPlace=mz;boreLaunch=d;newFlash=true;
 // One pulse anchored to the final barrel pose. Let the gas project past
 // the front sight even at full aim, with a dimmer second exposure.
 {Bit&f=bit(4,mz+d*.006f,{0,0,0},.034f,plume[now]*1.48f*dim*(1-.23f*aim));
  f.localBore=true;f.glow=1;f.r=side()?12:16;f.g=f.r*.72f;f.b=f.r*.38f;}
 // A fast pressure jet and a slower rolling wisp. The latter hangs in
 // world space rather than tracking the weapon or filling the optic.
 // Negative length tags powder only, never impact dust or weather.
 int clouds=now==3?3:lightPilot||heat<.38f?2:1+(shots&1);
 for(int i=0;i<clouds;i++){
  bool jet=i==0;
  float bore=plume[now]/.098f,age=jet?loosely(.16f,.26f):loosely(.35f,.54f);
  V3 offset=d*(jet?.09f:.025f);
  V3 drift={loosely(-.21f,.21f),loosely(.12f,.38f),loosely(-.21f,.21f)};
  Bit& q_=bit(0,mz+offset,d*(jet?loosely(4.5f,6.9f):loosely(.64f,1.22f))+drift+V3{vx,0,vz}*.25f,
              age,(jet?.056f:.041f)*bore);
  q_.localBore=true;q_.length=jet?-1.f:-2.f;q_.n=offset;
  q_.grow=(jet?.72f:.42f)*bore;q_.drag=jet?7.6f:2.7f;q_.fall=jet?-.42f:-.90f;
  q_.r=.38f;q_.g=.41f;q_.b=.44f;
  q_.a=(jet?.083f:.048f)*loosely(.85f,1.1f)*(1-.55f*aim)*(1-.68f*player.rain)*(1-.29f*heat);
  q_.spin=loosely(-1.6f,1.6f);
 }
 {freshCase=caseAt++%16;Case&c=cases[freshCase];Pose w=root*pose[0];c.p=eyeAt()+toWorld(w.at(g.port));V3 out=w.q.turn({-1,.42f,.28f});c.v=toWorld(out)*any(2.6f,3.8f)+V3{vx,0,vz}+V3{0,any(.3f,.9f),0};c.q=spin({any(-1,1),any(-1,1),any(-1,1)},any(0,3));c.w={any(-26,26),any(-26,26),any(-26,26)};c.life=1.6f;c.pistol=now==1;c.lying=false;}
 // A short axial shove and a slower rotation about the firing hand.
 // Each family keeps its own impulse, and long bursts settle into the stock.
 static constexpr float push[]={1.94f,2.04f,1.86f,1.74f,1.93f};
 static constexpr float rise[]={2.16f,1.91f,2.07f,1.59f,2.45f};
 float steady=(now==3?.76f:1.f)*mix(1.42f,.86f,aim)*(mastery>=1?.77f:1.f)*gifts::kick();
 float side_=any(-1,1),roll=any(-1,1),brace_=lightPilot?1.f:.81f+.09f*heat;
 float torque=side_*.49f+.21f*sinf(float(shots)*1.78f);
 kickAt.hit(V3{torque*.065f,.076f*(side()?1.45f:1),g.push*push[now]*brace_}*steady);
 kickTurn.hit(V3{g.flip*rise[now]*brace_,torque*(side()?1.2f:.88f),
                -.68f*torque+.44f*roll}*(steady*(raid_soft()?.65f:1.f)));
 // The head feels it too: a sharp nod and a tilt that are gone in a tenth of a second.
 jolt.hit({(now==3?.62f:now==2?.42f:side()?.30f:.29f)*(raid_soft()?.35f:1),any(-1,1)*(now==3?.30f:.13f)*(raid_soft()?.35f:1)*gifts::kick(),0});
 float ramp=sm(.10f,.80f,heat);
 heat=mn(1,heat+(side()?.24f:now==2?.19f:now==4?.128f:.15f));
 float grow=side()||now==3?1.f:.58f+.63f*ramp;
 climbTo+=g.climb*1.12f*grow*mix(1.f,.51f,aim)*(mastery>=1?.77f:1.f)*any(.94f,1.06f);
 p.yaw+=(side_*(.13f+.28f*ramp)+.23f*ramp*sinf(heat*8.f))*g.climb*.34f*mix(1.f,.46f,aim)*(mastery>=1?.77f:1.f);
 punch=1;report(side()?1.05f:now==3?1.30f:1.18f,any(.97f,1.03f));
 cycleSound(any(.9f,1.1f)); impactSound(s);
}
// One flare, one pull. Then the barrel drops, the case jumps out and the next
// goes in; when it is shut again, or there is none left, the old gun returns.
static bool signalTick(float dt,bool pull){
 auto&s=signal_;if(act==Hiding||act==Drawing)return false;
 if(s.u>=0){
  float was=s.u;s.u+=dt/signalTakes;auto past=[&](float t){return was<t&&s.u>=t;};
  if(past(.10f))sound(10,.60f,1.15f);
  if(past(.235f)){kickAt.hit({0,-.20f,.03f});kickTurn.hit({-.9f,0,.25f});sound(4,.55f,.8f);Case&c=cases[caseAt++%16];Pose w=root*pose[2];c.p=eyeAt()+toWorld(w.at({0,.055f,.006f}));c.v=toWorld(w.q.turn({-.15f,.35f,-1}))*1.1f+V3{vx,.1f,vz};c.q=spin({any(-1,1),any(-1,1),any(-1,1)},any(0,3));c.w={any(-16,16),any(-16,16),any(-16,16)};c.life=1.6f;c.pistol=false;c.lying=false;}
  if(past(.36f))sound(2,.45f,.9f);if(past(.70f))kickTurn.hit({-.45f,0,0});if(past(.79f))kickTurn.hit({-2.6f,.2f,-.5f});
  if(past(.69f)){sound(5,.70f,.85f);kickAt.hit({0,.03f,-.10f});}
  if(past(.89f)){sound(10,.85f,.85f);kickAt.hit({0,.22f,.06f});kickTurn.hit({3.4f,-.2f,.4f});}
  if(s.u>=1){s.u=-1;s.loaded=true;--s.spare;signalAfter=.30f;}
  return false;}
 if(pull&&s.loaded&&cool<=0&&!busy()&&run<.5f&&submerged<.4f){
  V3 d=unit(aimed()),mz=onWeapon({0,.055f,.177f});if(!signalShot||!signalShot(mz,d)){signalAway();return true;}
  s.loaded=false;signalAfter=.48f;cool=.3f;sinceShot=0;memcpy(from,pose,sizeof pose);queue_.assign({guns[1].fire});head_=guns[1].fire.a;act=Firing;fade=0;fadeFor=.018f;
  // A fat slow push and a cough of white smoke, not a crack.
  flashNow=.9f;flashPlace=mz;newFlash=false;
  for(int i=0;i<9;i++){Bit&q=bit(0,mz+d*loosely(.02f,.30f),d*loosely(.8f,5.f)+V3{loosely(-.4f,.4f),loosely(.05f,.5f),loosely(-.4f,.4f)}+V3{vx,0,vz}*.8f,loosely(.8f,2.1f),loosely(.04f,.08f));q.grow=loosely(.35f,.7f);q.drag=3.6f;q.fall=-.2f;q.r=q.g=q.b=.62f;q.a=loosely(.12f,.22f)*(1-.5f*aim);q.spin=loosely(-1,1);}
  {V3 c=signalPaint[signalInk&3];for(int i=0;i<14;i++){Bit&q=bit(1,mz,d*loosely(5.f,15.f)+V3{loosely(-1.6f,1.6f),loosely(-1.f,2.f),loosely(-1.6f,1.6f)},loosely(.12f,.35f),.006f);q.fall=6;q.glow=1;q.r=3+26*c.x;q.g=3+26*c.y;q.b=3+26*c.z;q.length=.06f;}}
  float steady=mix(1.2f,.9f,aim);kickAt.hit(V3{any(-.05f,.05f),.20f,.70f}*steady);kickTurn.hit({5.2f*steady,any(-.5f,.5f),any(-.9f,.9f)});jolt.hit({.42f*(raid_soft()?.35f:1),any(-.12f,.12f),0});climbTo+=.030f;punch=1;sound(2,.35f,.8f);return true;}
 if(signalAfter>0){signalAfter-=dt;if(signalAfter<=0){if(!s.loaded&&s.spare>0)s.u=0;else signalAway();}}
 return false;}
static void butt(){if(strike_)strike_();}
static V3 boreTip(){return guns[now].muzzle+V3{0,0,.006f};}
// Resolve the point on the weapon that is actually visible. The world
// actor and the close first-person mesh have different projections.
static V3 weaponPoint(V3 v,bool exterior){
 if(!exterior||!man::placed)return onWeapon(v);
 const auto& a=man::local;const float* m=a.gunMats;
 auto row=[&](int i){return m[i]*v.x+m[i+1]*v.y+m[i+2]*v.z+m[i+3];};
 return a.anchor+man::winch[4].offset+V3{row(0),row(4),row(8)};
}
struct Emitter{V3 p,axis;};
static Emitter weaponLight(bool exterior){
 V3 glass=railLights[signal_.held&&now==1?gunsN:now].glass;
 V3 origin=weaponPoint(glass,exterior);
 V3 ahead=weaponPoint(glass+V3{0,0,1},exterior);
 // The body camera can roll independently of the player, while the
 // first-person layer remains fixed within the image.
 if(!exterior&&viewRoll!=0){
  Q roll=spin(toWorld({0,0,1}),viewRoll);
  return {eyeAt()+roll.turn(origin-eyeAt()),unit(roll.turn(ahead-origin))};
 }
 return {origin,unit(ahead-origin)};
}
// World particles draw in the final camera, while first-person meshes use
// the arm lens. Resolve only our own shot, after the camera has settled.
static void seatFlash(bool exterior){
 if(!on||now==flame||signal_.held||sinceShot>.035f)return;
 auto point=[&](V3 v){return weaponPoint(v,exterior);};
 V3 start=flashPlace,tip=point(boreTip()),axis=unit(point(boreTip()+V3{0,0,.25f})-tip);
 if(freshCase>=0){
  auto& c=cases[freshCase];
  c.p=point(guns[now].port)+c.v*mn(.022f,1.6f-c.life);
  freshCase=-1;
 }
 for(auto& b:bits)if(b.localBore){
  if(b.kind==4){flashPlace=b.p=tip;b.n=axis;}
  else{
   // Rotate the outgoing jet once. Smoke is free to drift after emission.
   Q q=man::arc(unit(boreLaunch),axis);
   b.p=tip+q.turn(b.p-start);
   b.v=q.turn(b.v);b.localBore=false;
  }
 }
}
static void fly(float dt){
 if(still)return;
 bool fresh=newFlash;newFlash=false;
 if(fresh)flashPlace=onWeapon(boreTip());
 else flashNow=mx(0,flashNow-dt*(now==flame?3.f:45.f));

 for(size_t i=0;i<bits.size();){Bit&b=bits[i];if(fresh&&b.age==0){
   if(b.kind==0&&b.length<0)b.p=flashPlace+b.n;
   if(b.kind==4&&b.localBore){
    b.p=flashPlace;
    b.n=unit(onWeapon(guns[now].muzzle+V3{0,0,.25f})-flashPlace);
    i++;continue;
   }

   if(b.kind==13){
    V3 path=b.n-flashPlace;float span=size(path),start=mn(span,8.f);
    b.v=unit(path)*780.f;b.life=mn(.12f,(span-start)/780.f);
    b.p=flashPlace+unit(path)*start;
    i++;continue;
   }
  }
  b.age+=dt;if(b.age>=b.life){bits[i]=bits.back();bits.pop_back();continue;}float k=exp(-b.drag*dt);b.v=b.v*k;b.v.y-=b.fall*dt;if(b.kind==0){b.v.x+=player.wind*.86f*dt*1.6f;b.v.z+=player.wind*.51f*dt*1.6f;}b.p=b.p+b.v*dt;b.size+=b.grow*dt*(b.kind==0||b.kind==8||b.kind==12?exp(-b.age*1.4f):1);b.turn+=b.spin*dt;
  if(b.kind==2&&b.v.y<0&&b.r!=.115f){float g=ground(b.p.x,b.p.z);if(b.p.y<g+.01f){b.p.y=g+.01f;b.v={b.v.x*.3f,-b.v.y*.28f,b.v.z*.3f};b.spin*=.4f;}}i++;}
 for(auto&c:cases){if(c.life<=0)continue;c.life-=dt;if(c.lying)continue;c.v.y-=9.8f*dt;c.p=c.p+c.v*dt;c.q=spin({1,0,0},c.w.x*dt)*spin({0,1,0},c.w.y*dt)*spin({0,0,1},c.w.z*dt)*c.q;float g=inRock(c.p.x,c.p.z)?hollows::stand(c.p.x,c.p.z,feet).floor:ground(c.p.x,c.p.z);if(c.p.y<g+.02f){if(c.v.y<-1.2f){c.p.y=g+.02f;c.v={c.v.x*.45f,-c.v.y*.30f,c.v.z*.45f};c.w=c.w*.6f;if(dice.next()<.5f){
    caseSound();
   }}else c.lying=true;}}
}
}
