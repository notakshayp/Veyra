#pragma once
// What a round does: where it goes, what it strikes, what it throws about.
namespace armed{
struct Bit{V3 p,v;float life,age,size,grow,drag,fall,turn,spin,glow,r,g,b,a,length;int kind;V3 n;};
static std::vector<Bit> bits;static std::vector<Bit> marks;static int markAt=0;
struct Case{V3 p,v;Q q;V3 w;float life;bool pistol,lying;};static Case cases[16];static int caseAt=0;static bool newFlash=false;static float flashNow=0;static V3 flashPlace;
static Bit& bit(int kind,V3 p,V3 v,float life,float size){if(bits.size()>1500)bits.erase(bits.begin(),bits.begin()+40);bits.push_back(Bit());Bit&b=bits.back();b=Bit();b.kind=kind;b.p=p;b.v=v;b.life=life;b.size=size;b.a=1;b.r=b.g=b.b=1;b.turn=any(0,6.28f);return b;}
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
 V3 a=unit(cross(absf(n.y)<.9f?V3{0,1,0}:V3{1,0,0},n)),b=cross(n,a);auto cone=[&](float up,float out){float q=any(0,6.28f),r=out*__builtin_sqrtf(dice.next());return n*up+a*(r*(float)cos(q))+b*(r*(float)sin(q));};
 if(s==Water){for(int i=0;i<9;i++){Bit&w=bit(0,p,cone(any(1.8f,4.6f),.7f),any(.35f,.6f),any(.05f,.12f));w.grow=.5f;w.fall=9.8f;w.r=w.g=w.b=.62f;w.a=.42f;}for(int i=0;i<12;i++){Bit&w=bit(2,p,cone(any(2,6),1.3f),any(.4f,.8f),any(.006f,.014f));w.fall=9.8f;w.r=w.g=w.b=.7f;w.a=.7f;}return;}
 float c[3]={.105f,.082f,.055f};if(s==Stone)c[0]=.25f,c[1]=.245f,c[2]=.235f;if(s==Wood)c[0]=.26f,c[1]=.18f,c[2]=.10f;if(s==Sand)c[0]=.20f,c[1]=.17f,c[2]=.13f;if(s==Snow)c[0]=c[1]=c[2]=.80f;
 bool soft=s==Soil||s==Sand||s==Snow;V3 off=p+n*.05f+unit(eyeAt()-p)*.10f; // a tall quick jet, then a slow cloud that the wind takes
 for(int i=0;i<(soft?11:8);i++){bool jet=i<(soft?6:3);Bit&q=bit(0,off,cone(jet?any(3.2f,soft?9.5f:5.5f):any(.4f,1.8f),jet?.45f:1.1f),jet?any(.35f,.8f):any(.8f,2.1f),any(.05f,.11f));q.grow=jet?any(.35f,.8f):any(.5f,1.2f);q.drag=jet?5.5f:4.f;q.fall=jet?2.2f:.25f;float l=any(1.15f,1.9f);q.r=c[0]*l;q.g=c[1]*l;q.b=c[2]*l;q.a=jet?any(.55f,.85f):any(.25f,.45f);q.spin=any(-1,1);}
 if(s==Soil)for(int i=0;i<9;i++){Bit&q=bit(2,off,cone(any(1.5f,4.5f),any(.5f,1.8f)),any(.7f,1.4f),any(.010f,.024f));q.fall=6;q.drag=1.8f;bool dry=i%3==0;q.r=dry?.34f:.085f;q.g=dry?.27f:.13f;q.b=dry?.12f:.03f;q.spin=any(-9,9);}
 for(int i=0,n_=s==Soil?13:9;i<n_;i++){Bit&q=bit(2,p+n*.02f,cone(any(1.4f,6.2f),any(.6f,2.2f)),any(.5f,1.2f),any(.006f,.020f));q.fall=9.8f;q.drag=.5f;float k=any(.45f,1.f);q.r=c[0]*k;q.g=c[1]*k;q.b=c[2]*k;q.spin=any(-14,14);}
 if(s==Stone)for(int i=0,n_=int(any(4,11));i<n_;i++){Bit&q=bit(1,p,cone(any(2,9),any(1.5f,4)),any(.08f,.30f),.0022f);q.fall=7;q.drag=1.2f;q.glow=1;q.r=26;q.g=13;q.b=4;q.length=.022f;}
 Bit m=Bit();m.kind=3;m.p=p;m.n=n;m.size=s==Soil||s==Sand||s==Snow?any(.045f,.07f):any(.026f,.040f);m.turn=any(0,6.28f);float k=s==Stone?1.25f:.55f;m.r=c[0]*k;m.g=c[1]*k;m.b=c[2]*k;m.a=.92f;m.life=1e9f;if(marks.size()<140)marks.push_back(m);else marks[markAt++%140]=m;}
static float (*struck)(V3,V3,float,bool)=nullptr;static void (*strike_)()=nullptr;static void (*stains)(std::vector<float>&)=nullptr,(*sparks)(std::vector<float>&)=nullptr; // bodies in the way, when there are any: see horde/fall.h
static float harmNow=54; // what this round does to flesh
static int lastStuff=0;static float lastFar=0;
// Evaluate at trigger time, after movement. Short bursts stay tight, a
// shoulder stock reins in sustained fire and the SMG tolerates strafing.
static float dispersion(int w,float speed,bool air,float scope,float bloom){
 float motion=mn(1,speed/3.f)*(w==4?.39f:w==1?.66f:w==3?.76f:1.12f);
 float error=guns[w].spread*(.49f+motion+(air?1.38f:0))+
             (w==4?.008f:w==2?.016f:.011f)*bloom*bloom;
 // Keep a settled first shot on the reticle. Movement and burst heat
 // still affect the cone. The shotgun's other pellets use their own fan.
 float focus=sm(.05f,.97f,scope);
 float spread=error*mix(.79f,.031f,focus);
 float unsteady=clamp(bloom*2+speed*.41f+(air?1.f:0.f));
 return spread*mix(1,unsteady,focus)*(mastery>=1?.76f:1.f);
}
static void (*notifyShot)(V3,V3,int)=nullptr;
static void shoot(){
 auto&g=guns[now];auto&p=player;cool=mx(cool,-.012f)+60/g.rpm;sinceShot=0;shots++;if(!endless)rounds[now]--;
 memcpy(from,pose,sizeof pose);queue_.assign({g.fire});head_=g.fire.a;act=Firing;fade=0;fadeFor=.018f;
 // Down the middle of the view, a little off when moving or firing long.
 float open=dispersion(now,len(vx,vz),airborne,aim,heat),q=any(0,6.28f),r=open*__builtin_sqrtf(dice.next());V3 d=unit(toWorld({r*(float)cos(q),r*(float)sin(q),-1}));harmNow=g.harm;if(notifyShot)notifyShot(eyeAt(),d,now);Strike s=trace(eyeAt(),d,g.range);if(struck){float f=struck(eyeAt(),d,s.far,!side());if(f<s.far-.01f){s.p=eyeAt()+d*f;s.far=f;s.stuff=Air;}}
 for(int k=1;k<g.pellets;k++){float a=any(0,6.28f),b=(.024f+open*.38f)*__builtin_sqrtf(dice.next());V3 e=unit(toWorld({b*(float)cos(a),b*(float)sin(a),-1}));Strike t=trace(eyeAt(),e,g.range);bool body=false;if(struck){float f=struck(eyeAt(),e,t.far,!side());if(f<t.far-.01f)body=true;}if(!body&&t.stuff!=Air)puff(t.p,t.n,t.stuff);}
 V3 mz=onWeapon(g.muzzle);if(s.stuff!=Air)puff(s.p,s.n,s.stuff);lastStuff=s.stuff;lastFar=s.far;
 // Keep the first streak visible even at 25 fps. Its tail starts at the
 // muzzle, and its tip never travels through the surface hit by trace().
 V3 to=s.p-mz;float distance=size(to);
 if(distance>5){
  float streak=mn(6.5f,distance*.34f);
  Bit&t=bit(1,mz,{},.18f,.0075f); // fly() resolves the muzzle after the pose update
  t.n=s.p;t.length=streak;t.glow=1;bool hot=!side()&&shots%3==0;
  t.r=hot?29:8;t.g=hot?16:5.5f;t.b=hot?7:3.5f;t.a=(hot?.88f:.42f)*(1-.46f*aim);
 }
 // Flash, smoke, brass.
 // Spawn at the muzzle after recoil is evaluated. A slow frame previously
 // consumed the entire flash before the first draw.
 static const float plume[]={.135f,.078f,.15f,.18f,.097f};
 float dim=any(.82f,1.14f);flashNow=dim;flashPlace=mz;newFlash=true;
 {Bit&f=bit(4,mz+d*.018f,{0,0,0},.030f,plume[now]*dim*(1-.63f*aim));
  f.glow=1;f.r=side()?15:21;f.g=f.r*.69f;f.b=f.r*.30f;}
 for(int i=0;i<2;i++){Bit&m=bit(0,mz+d*any(.02f,.12f),d*any(.8f,2.4f)+V3{any(-.2f,.2f),any(.05f,.35f),any(-.2f,.2f)}+V3{vx,0,vz}*.8f,any(.45f,1.1f),any(.018f,.035f));m.grow=any(.22f,.42f);m.drag=5;m.fall=-.25f;m.r=m.g=m.b=.42f;m.a=any(.045f,.095f)*(1-.5f*aim)*(1-.82f*player.rain);m.spin=any(-1,1);}
 {Case&c=cases[caseAt++%16];Pose w=root*pose[0];c.p=eyeAt()+toWorld(w.at(g.port));V3 out=w.q.turn({-1,.42f,.28f});c.v=toWorld(out)*any(2.6f,3.8f)+V3{vx,0,vz}+V3{0,any(.3f,.9f),0};c.q=spin({any(-1,1),any(-1,1),any(-1,1)},any(0,3));c.w={any(-26,26),any(-26,26),any(-26,26)};c.life=1.6f;c.pistol=now==1;c.lying=false;}
 // The shove: straight back into the shoulder, muzzle up, a random twist.
 float steady=mix(1.f,.48f,aim)*(mastery>=1?.77f:1.f),side_=any(-1,1);kickAt.hit(V3{side_*.05f,.10f*(side()?1.6f:1),g.push*1.63f}*steady);kickTurn.hit({g.flip*1.14f*steady,side_*.50f*steady*(side()?1.4f:1),any(-1,1)*.95f*steady});
 float ramp=sm(.10f,.80f,heat);
 heat=mn(1,heat+(side()?.24f:now==2?.19f:now==4?.128f:.15f));
 float grow=side()||now==3?1.f:.58f+.63f*ramp;
 climbTo+=g.climb*grow*mix(1.f,.51f,aim)*(mastery>=1?.77f:1.f)*any(.94f,1.06f);
 p.yaw+=(side_*(.13f+.28f*ramp)+.23f*ramp*sinf(heat*8.f))*g.climb*.34f*mix(1.f,.46f,aim)*(mastery>=1?.77f:1.f);
 punch=1;report(side()?1.05f:now==3?1.30f:1.18f,any(.97f,1.03f));sound(2,.20f,any(.9f,1.1f));impactSound(s);
}
static void butt(){if(strike_)strike_();}
static void fly(float dt){
 if(still)return;
 bool fresh=newFlash;newFlash=false;
 if(fresh)flashPlace=onWeapon(guns[now].muzzle+V3{0,0,.018f});
 else flashNow=mx(0,flashNow-dt*45);

 for(size_t i=0;i<bits.size();){Bit&b=bits[i];if(fresh&&b.age==0){
   if(b.kind==4){
    b.p=flashPlace;
    b.n=unit(onWeapon(guns[now].muzzle+V3{0,0,.25f})-flashPlace);
    i++;continue;
   }
   if(b.kind==1&&b.length>1){
    V3 path=b.n-flashPlace;
    float travel=mx(.01f,size(path)-b.length);
    b.v=unit(path)*mn(490,travel/.055f);
    b.life=mn(.18f,travel/mx(.001f,size(b.v)));
    b.p=flashPlace+unit(path)*b.length;
    i++;continue;
   }
  }
  b.age+=dt;if(b.age>=b.life){bits[i]=bits.back();bits.pop_back();continue;}float k=exp(-b.drag*dt);b.v=b.v*k;b.v.y-=b.fall*dt;if(b.kind==0){b.v.x+=player.wind*.86f*dt*1.6f;b.v.z+=player.wind*.51f*dt*1.6f;}b.p=b.p+b.v*dt;b.size+=b.grow*dt*(b.kind==0?exp(-b.age*1.4f):1);b.turn+=b.spin*dt;
  if(b.kind==2&&b.v.y<0&&b.r!=.115f){float g=ground(b.p.x,b.p.z);if(b.p.y<g+.01f){b.p.y=g+.01f;b.v={b.v.x*.3f,-b.v.y*.28f,b.v.z*.3f};b.spin*=.4f;}}i++;}
 for(auto&c:cases){if(c.life<=0)continue;c.life-=dt;if(c.lying)continue;c.v.y-=9.8f*dt;c.p=c.p+c.v*dt;c.q=spin({1,0,0},c.w.x*dt)*spin({0,1,0},c.w.y*dt)*spin({0,0,1},c.w.z*dt)*c.q;float g=inRock(c.p.x,c.p.z)?hollows::stand(c.p.x,c.p.z,feet).floor:ground(c.p.x,c.p.z);if(c.p.y<g+.02f){if(c.v.y<-1.2f){c.p.y=g+.02f;c.v={c.v.x*.45f,-c.v.y*.30f,c.v.z*.45f};c.w=c.w*.6f;if(dice.next()<.5f){
    caseSound();
   }}else c.lying=true;}}
}
}
