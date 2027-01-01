#pragma once
// The end of somebody. Nobody is got up again: the body goes down where it
// stood, short of a limb, and the camera that was strapped to it breaks loose,
// bounces, rolls and lies recording whatever it happens to face. After that the
// dead watch those who are left.
namespace raid{
struct Loose{bool on=false;float t=0,rest=0,knock=0;V3 p,v,body;Q q,to;V3 w;int watching=-1;float yaw=0,pitch=0;bool still=false;};
static Loose loose;static bool wasAlive[4]={};
static bool bodyGone(int i){return armed::man::corpses[i&3].here;}
static void clearDead(){loose=Loose();viewRoll=0;meGone=false;for(auto& c:armed::man::corpses)c=armed::man::Corpse();for(bool& a:wasAlive)a=false;}
static Q viewQ(float yaw,float pitch){return armed::spin({0,1,0},-yaw)*armed::spin({1,0,0},pitch);} // -z is ahead
// The glass has some width, and looks wide: it must clear everything close round it.
static float restsAt(V3 p){float f=armed::man::under(p.x,p.z,p.y);for(int k=0;k<8;k++){float a=k*TAU/8;for(float r:{.22f,.45f}){float g=armed::man::under(p.x+r*cosf(a),p.z+r*sinf(a),p.y+.3f);f=mx(f,g-r*.25f);}}return f+.36f;}
static void breakLoose(V3 push){
 auto& c=loose;c=Loose();c.on=true;c.body=me();meGone=true;meLay=c.body;c.p=armed::eyeAt();c.q=viewQ(player.yaw,player.pitch);float soft_=lowMotion||lowShake?.45f:1.f;
 V3 side_={cosf(player.yaw),0,sinf(player.yaw)};c.v=push*armed::any(1.7f,2.7f)+side_*armed::any(-1.3f,1.3f)+V3{0,armed::any(1.5f,2.5f),0}+V3{vx,0,vz}*.4f;
 c.w=V3{armed::any(-1,1),armed::any(-.5f,.5f),armed::any(-1,1)};c.w=unit(c.w)*(armed::any(7.f,11.f)*soft_);
 cam::blood=mx(cam::blood,.52f);cam::seed=fl(armed::any(1,90));cam::fuzz=.75f;foley::send(foley::Cloth,.5f,.8f,0,.2f,foley::Dead,4);}
static void rollLoose(float dt){
 auto& c=loose;if(!c.on||dt<=0)return;c.t+=dt;c.knock=mx(0,c.knock-dt*3);
 int n=1+int(dt*240);float h=dt/n;
 for(int i=0;i<n&&!c.still;i++){
  c.v.y-=9.8f*h;c.p=c.p+c.v*h;float s=size(c.w);if(s>.01f)c.q=armed::spin(c.w,s*h)*c.q;
  float floor_=restsAt(c.p);if(waterAt(c.p.x,c.p.z)>floor_&&!inRock(c.p.x,c.p.z)){c.v=c.v*expf(-h*3);}
  if(nearTrunk(c.p.x,c.p.z,.08f)&&c.p.y<floor_+5){c.v.x*=-.4f;c.v.z*=-.4f;c.p=c.p+V3{c.v.x,0,c.v.z}*(h*2);}
  if(c.p.y<floor_){
   c.p.y=floor_;float e=.15f;V3 nn=unit(V3{ground(c.p.x-e,c.p.z)-ground(c.p.x+e,c.p.z),2*e,ground(c.p.x,c.p.z-e)-ground(c.p.x,c.p.z+e)});if(inRock(c.p.x,c.p.z))nn={0,1,0};
   float into=armed::dot(c.v,nn);if(into<0){V3 along=c.v-nn*into;float hit=-into;c.v=along*(hit>1.2f?.74f:.985f)+nn*(hit>1.1f?hit*.36f:0);
    // It rolls the way it slides; a corner that catches turns it another way.
    V3 want=armed::cross(nn,along)*(1/.095f);c.w=lerp(c.w,want,hit>1.2f?.55f:.06f);
    if(hit>1.2f){c.w=c.w+V3{armed::any(-1,1),armed::any(-1,1),armed::any(-1,1)}*(hit*1.5f);c.knock=mn(1,hit*.28f);cam::fuzz=mx(cam::fuzz,lowFlash?.15f:mn(.8f,hit*.22f));cam::blood=mn(.62f,cam::blood+.05f);foley::send(foley::Thud,mn(.7f,.16f*hit),1.5f,0,.15f,foley::Dead,4);foley::send(foley::Bolt,mn(.45f,.10f*hit),armed::any(.6f,.8f),0,.15f,foley::Dead,3);}}
   c.v=c.v*expf(-h*4.2f);c.w=c.w*expf(-h*2.4f);
   if(size(c.v)<.42f||c.t>2.4f){ // it comes to lie one of a few ways
    c.still=true;V3 d=c.body-c.p;float to=atan2(d.x,-d.z),r=armed::any(0,1);float yaw_,pitch_,roll_;
    if(r<.42f){yaw_=to+armed::any(-.7f,.7f);pitch_=armed::any(.50f,.95f);roll_=armed::any(.5f,1.2f);}      // the sky, and the edge of the hill
    else if(r<.80f){yaw_=to+armed::any(-.18f,.18f);pitch_=armed::any(.02f,.12f);roll_=armed::any(.9f,1.5f);} // on its side, along the grass to him
    else{yaw_=to+armed::any(-.5f,.5f);pitch_=armed::any(.22f,.42f);roll_=armed::any(2.4f,3.0f);}             // nearly upside down
    if(armed::any(0,1)<.5f)roll_=-roll_;c.to=viewQ(yaw_,pitch_)*armed::spin({0,0,1},roll_);}}}
 if(c.still){c.rest+=dt;c.q=armed::slerp(c.q,c.to,1-expf(-dt*(c.rest<1.2f?4.5f:9)));float f=restsAt(c.p);c.p.y=mx(f,c.p.y+(f-c.p.y)*mn(1,dt*6));}
}
static void showFrom(V3 p,Q q){ // the whole picture is taken from here
 V3 f=q.turn({0,0,-1}),s=q.turn({1,0,0}),u=q.turn({0,1,0});auto& v=player;
 v.pitch=asinf(clamp(f.y,-.9999f,.9999f));float flat=len(f.x,f.z);if(flat>.02f)v.yaw=atan2(f.x,-f.z);
 V3 level{cosf(v.yaw),0,sinf(v.yaw)},up{-sinf(v.yaw)*sinf(v.pitch),cosf(v.pitch),cosf(v.yaw)*sinf(v.pitch)};
 viewRoll=atan2(armed::dot(s,up),armed::dot(s,level));if(absf(viewRoll)<1e-4f)viewRoll=1e-4f;(void)u;
 v.x=p.x;v.z=p.z;eyeHeight=p.y;feet=p.y-.1f;}
// Behind the shoulder of somebody who is still standing.
static V3 (*mateAt)(int,float&,float&)=nullptr;
static int nextAlive(int from){for(int k=1;k<=4;k++){int i=(from+k+4)&3;if(i!=gifts::local&&gifts::party[i].active&&gifts::party[i].hp>0)return i;}return -1;}
static void watchNext(){if(loose.on&&loose.watching>=0)loose.watching=nextAlive(loose.watching);}
static bool watching(){return loose.on&&loose.watching>=0;}
static void deadTick(float dt){
 if(!on)return;
 for(int i=0;i<4;i++){auto& b=gifts::party[i];bool alive=b.active&&b.hp>0;
  if(wasAlive[i]&&b.active&&b.hp<=0&&!armed::man::corpses[i].here){
   V3 from=i==gifts::local?struckFrom:b.at+V3{armed::any(-1,1),0,armed::any(-1,1)};V3 at_=i==gifts::local?me():b.at;V3 push=unit(V3{at_.x-from.x+.01f,0,at_.z-from.z});
   const armed::man::Actor* live=i==gifts::local?&armed::man::local:nullptr;float yaw_=i==gifts::local?player.yaw:0;
#ifdef VEYRA_SQUAD
   if(i!=gifts::local){live=&armed::man::squadmates[i].actor;yaw_=live->heading;}
#endif
   if(armed::man::ready){auto& c=armed::man::corpses[i];c.fall(live,at_,yaw_,push,hash1(U(at_.x*64)*31u+U(at_.z*64)+U(i)*977u));
    if(horde::goreLevel>0){V3 j=c.stump();horde::spray(j,unit(push+V3{0,.5f,0}),1.9f,-1);horde::spray(at_+V3{0,1.2f,0},push,1.3f,-1);horde::sound_(foley::Rip,j,.9f,.8f);horde::sound_(foley::Flesh,j,.7f,.7f);
     for(int k=0;k<18;k++){armed::Bit& q=armed::bit(2,j,push*armed::any(.3f,3.f)+V3{armed::any(-1.8f,1.8f),armed::any(.5f,3.4f),armed::any(-1.8f,1.8f)},armed::any(.8f,1.8f),armed::any(.008f,.026f));q.fall=9.8f;q.spin=armed::any(-9,9);bool bone_=k%4==0;q.r=bone_?.36f:.105f;q.g=bone_?.28f:.009f;q.b=bone_?.20f:.008f;q.a=1;}}}
   if(i==gifts::local){armed::wantFire=armed::wantAim=false;if(armed::on)armed::bring(false);breakLoose(push);}}
  wasAlive[i]=alive;}
 for(int i=0;i<4;i++){auto& c=armed::man::corpses[i];if(!c.here)continue;bool young=c.t<4.5f;c.tick(dt);
  if(young&&horde::goreLevel>0){V3 j=c.stump();float s=mx(0,1-c.t/4.5f);if(armed::any(0,1)<dt*70*s*mx(.15f,sinf(c.t*10)))for(int k=0;k<3;k++)horde::drop_(j,V3{armed::any(-1,1),armed::any(.3f,2.4f)*s,armed::any(-1,1)},armed::any(.003f,.008f));
   static float pool[4]={};if(c.t<.1f)pool[i]=0;if(c.t>.7f&&(pool[i]-=dt)<0){pool[i]=.8f;horde::onGround(j+V3{armed::any(-.1f,.1f),.1f,armed::any(-.1f,.1f)},.16f,armed::any(.5f,.9f));}}}
 if(!loose.on)return;
 rollLoose(dt);
 if(loose.watching>=0&&!(gifts::party[loose.watching].active&&gifts::party[loose.watching].hp>0))loose.watching=nextAlive(loose.watching);
 else if(loose.watching<0&&loose.t>6.5f)loose.watching=nextAlive(gifts::local);
 if(loose.watching<0||!mateAt){showFrom(loose.p,loose.q);return;}
 float yaw_=0,pitch_=0;V3 at_=mateAt(loose.watching,yaw_,pitch_);static int who=-1;if(who!=loose.watching||loose.t-dt<6.5f){who=loose.watching;loose.yaw=yaw_;loose.pitch=pitch_;resetMotion();}
 loose.yaw+=armed::man::round_(yaw_-loose.yaw)*(1-expf(-dt*5));loose.pitch+=(pitch_*.6f-.10f-loose.pitch)*(1-expf(-dt*5));
 Q q=viewQ(loose.yaw,loose.pitch);V3 head=at_+V3{0,1.62f,0},back_=q.turn({.42f,.18f,2.5f});float free_=1;for(float f=.2f;f<=1;f+=.1f){V3 w=head+back_*f;if(w.y<armed::man::under(w.x,w.z,w.y)+.25f||nearTrunk(w.x,w.z,.1f)){free_=f-.1f;break;}}
 cam::blood=mx(0,cam::blood-dt*.5f);showFrom(head+back_*free_,q);
}
}
