#pragma once
// What the powers look like. The host sends short events: what, where, who and
// which body. Everybody grows the dust, glass and sparks for themselves. Each
// event moves matter in its own way. None of them is a coloured ring.
#include "fire.h"
namespace gifts {
enum Effect {Hit,Head,Ignite,Burst,Nova,Arc,Rebound,Twin,Rail,Frost,Thaw,Break,Drip,Cough,Pull,Reverse,Shove,Fissure,
 Jolt,Judge,Fall,Land,Stomp,Splinter,Knock,Mend,Thread,Veil,Shed,Rise,Reap,Blast,Print,Fray,Drag,Etch,FlareUp,Effects};
struct Event{V3 a,b;unsigned id;unsigned char kind,who,card,extra;unsigned short body;unsigned char rank,step;};
static_assert(sizeof(Event)==36);
constexpr unsigned short nobody=0xffff;
struct Visual{Event e;float left,life,spent;};
static Visual visuals[128];
constexpr int ringN=128;
static Event outgoing[ringN];
static unsigned emitted=0,dropped=0,sentUpTo=0;
static int cursor=0;
static V3 blast;static float blastLeft=0,blastPower=0;static bool blastCold=false,emberCold=false; // the light a violent thing throws on everything round it
static void flare(V3 p,float power,float span,bool cold=false){if(raid::lowFlash)power*=.4f;if(power*span>blastPower*blastLeft){blast=p;blastPower=power;blastLeft=span;blastCold=cold;}}
static bool cosmetic(int k){return k==Hit||k==Etch||k==Mend||k==Splinter||k==Print||k==Fray||k==Drag;}
static void cue(int kind,V3 p,float gain,float rate=1){raid::voice(kind,p,gain,rate*fireRandom(.96f,1.04f));}
// ---- What lies underfoot -----------------------------------------------------------
struct Ground_{V3 c;float drag,fall;bool wet,snow;};
static Ground_ groundAt(V3& p){
 if(inRock(p.x,p.z)&&hollows::stand(p.x,p.z,p.y+.5f).under){p.y=hollows::stand(p.x,p.z,p.y+.5f).floor;return{{.15f,.145f,.135f},3.2f,3.f,false,false};}
 float w=waterAt(p.x,p.z),g=ground(p.x,p.z);
 if(w>g+.03f){p.y=w;return{{.55f,.60f,.62f},.8f,9.4f,true,false};}
 p.y=horde::floorOf(p.x,p.z,p.y);
 if(g>505)return{{.72f,.75f,.80f},3.f,1.6f,false,true};
 if(g<3.2f&&w<1)return{{.150f,.122f,.092f},3.4f,1.5f,false,false};
 if(slopeAt(p.x,p.z)>.72f)return{{.24f,.235f,.225f},3.f,3.f,false,false};
 return{{.090f,.074f,.044f},3.4f,2.2f,false,false};
}
// Dirt, sand, grass or water, thrown the way it was struck.
static void heave(V3 p,V3 out,float force,int n){
 auto s=groundAt(p);float lift_=s.wet?1.5f:1.f;
 if(n>=3&&!s.wet)armed::plume_(p-V3{0,.03f,0},unit(V3{0,1,0}+out*.45f),(.20f+.075f*force)*__builtin_sqrtf(n/6.f)*fireRandom(.8f,1.2f),fireRandom(.7f,1.1f),s.c*1.4f,.9f);
 for(int i=0;i<n;i++){
  V3 v=out*(force*fireRandom(.45f,1.25f))+V3{fireRandom(-.5f,.5f),fireRandom(.35f,1.2f)*lift_*(.5f+.3f*force),fireRandom(-.5f,.5f)};
  if(i%3==0){auto& b=armed::bit(0,p+V3{fireRandom(-.15f,.15f),.05f,fireRandom(-.15f,.15f)},v*.8f,fireRandom(.45f,1.0f),fireRandom(.07f,.15f));b.grow=.55f;b.drag=s.drag;b.fall=s.fall;b.r=s.c.x*1.4f;b.g=s.c.y*1.4f;b.b=s.c.z*1.4f;b.a=s.wet?.30f:.42f;b.spin=fireRandom(-1,1);}
  else{auto& b=armed::bit(2,p+V3{fireRandom(-.2f,.2f),.04f,fireRandom(-.2f,.2f)},v,fireRandom(.45f,.95f),fireRandom(.006f,s.wet?.013f:.020f));b.fall=9.8f;b.drag=.5f;b.spin=fireRandom(-14,14);bool blade=!s.wet&&!s.snow&&i%3==1&&s.c.x<.1f;b.r=blade?.09f:s.c.x*.9f;b.g=blade?.13f:s.c.y*.9f;b.b=blade?.03f:s.c.z*.9f;b.a=.9f;}
 }
}
static void chips(V3 p,V3 d,int n,float speed,V3 c,float glow,float size0,float size1,float fall=9.8f){
 for(int i=0;i<n;i++){auto& b=armed::bit(2,p,d*(speed*fireRandom(.3f,1.1f))+V3{fireRandom(-1,1),fireRandom(-.4f,1.3f),fireRandom(-1,1)}*(speed*.35f),fireRandom(.5f,1.2f),fireRandom(size0,size1));
  b.fall=fall;b.drag=.4f;b.spin=fireRandom(-13,13);b.r=c.x;b.g=c.y;b.b=c.z;b.a=.92f;b.glow=glow;}
}
static void streaks(V3 p,V3 d,int n,float speed,V3 c,float life,float fan=.5f){
 for(int i=0;i<n;i++){auto& b=armed::bit(1,p,(d+V3{fireRandom(-1,1),fireRandom(-1,1),fireRandom(-1,1)}*fan)*(speed*fireRandom(.4f,1.1f)),life*fireRandom(.6f,1.3f),.0026f);
  b.fall=6;b.drag=1.6f;b.glow=1;b.length=.035f;b.r=c.x;b.g=c.y;b.b=c.z;}
}
static void smoke(V3 p,V3 v,int n,float r,V3 c,float a,float life){
 for(int i=0;i<n;i++){auto& b=armed::bit(0,p+V3{fireRandom(-r,r),fireRandom(-r,r)*.5f,fireRandom(-r,r)},v+V3{fireRandom(-.5f,.5f),fireRandom(-.1f,.6f),fireRandom(-.5f,.5f)},life*fireRandom(.7f,1.3f),r*fireRandom(.6f,1.1f));
  b.grow=r*1.6f;b.drag=2.4f;b.fall=-.1f;b.r=c.x;b.g=c.y;b.b=c.z;b.a=a;b.spin=fireRandom(-1,1);}
}
static V3 bodyPoint(const Event& e,V3 other){return e.body<horde::most&&horde::zed[e.body].s!=horde::Gone?horde::zed[e.body].b[e.extra<horde::bonesN?e.extra:int(horde::Chest)].p:other;}
// ---- The instant it happens ------------------------------------------------------
static float lifeOf(const Event& e){
 switch(e.kind){
 case Arc:return .47f;case Rebound:return .15f;case Twin:return .20f;case Rail:return .42f;case Pull:return mx(.4f,e.b.y);case Reverse:return .30f;
 case Shove:return mx(.2f,e.b.y);case Fissure:return mx(.5f,e.b.y>900?2.f:float(e.step)*.1f);case Jolt:return .30f;case Judge:return .46f;case Fall:return mx(.3f,e.b.x);
 case Thread:return .55f;case Drip:return .5f;case Veil:return .55f;case Reap:return .34f;case Fray:return .8f;case Drag:return mx(.5f,e.b.y);case Stomp:return .5f;case Cough:return 2.6f;default:return .2f;}
}
static void lightFlare(V3,V3,int);
// Gate incoming squad effects as well as locally generated events.
static bool retiredEffect(int k){
 switch(k){
  case Ignite:case Nova:case Arc:case Rail:case Fissure:case Jolt:case Judge:case Fall:case Land:case Print:return !wild;
  default:return false;
 }
}
static void show(Event e){
 if(retiredEffect(e.kind))return;
 float life=lifeOf(e);bool mine=e.who==local;V3 p=e.a,d=e.b;unsigned s=hash1(e.id*31+e.kind);(void)s;
 switch(e.kind){
 case FlareUp:lightFlare(e.a,e.b,e.extra&3);break;
 case Hit:case Head:{ // a small tear in the direction of the shot
  V3 out=unit(d);bool head_=e.kind==Head;float far_=size(p-armed::eyeAt());
  if(client&&e.body<horde::most&&e.extra<horde::bonesN){
   auto& z=horde::zed[e.body];
   if(raid::lives(z))horde::reactToHit(z,e.extra,p,out,1.f);
   // A later crowd snapshot can arrive first. Match both the body and joint
   // before applying a cosmetic cut and respect this viewer's gore setting.
   if(!head_&&e.step==1&&horde::limbJoint(e.extra)&&z.s>=horde::Chase&&z.s<=horde::Falling&&
      (z.tint&255)==e.rank&&size(z.b[e.extra].p-p)<2.f)
    horde::sever(z,e.extra,out,3.f);
  }
  // Dust knocked out of the cloth, back along the shot. It is there with the
  // blood turned off as well, so a hit can always be seen.
  smoke(p-out*.06f,out*-.9f+V3{0,.25f,0},2,.045f,{.20f,.175f,.150f},.30f,.26f);
  if(!horde::goreLevel)break;
  // A round leaves a hole in front and a jet behind: fast, narrow and gone in a
  // fifth of a second, then a fine mist that hangs where it was.
  {float reach=(head_?.34f:.25f)*fireRandom(.8f,1.25f);V3 lean=unit(out+V3{fireRandom(-.18f,.18f),fireRandom(-.05f,.25f),fireRandom(-.18f,.18f)});
   // Use moving droplets for replicated hits too. These visual-only
   // particles never place local stains or advance the horde random stream.
   auto sprayJet=[](V3 start,V3 dir,float scale,float life){
    auto& b=armed::bit(0,start,dir*(scale*9.f),life,scale*.23f);
    b.fluid=true;b.grow=scale*1.7f;b.drag=5;b.fall=2.1f;
    b.r=.125f;b.g=.008f;b.b=.005f;b.a=.66f;
   };
   sprayJet(p+out*.10f,lean,reach,.22f);
   sprayJet(p-out*.03f,unit(out*-1.f+V3{fireRandom(-.3f,.3f),fireRandom(.0f,.4f),fireRandom(-.3f,.3f)}),reach*.80f,.17f);
   sprayJet(p-out*.05f,out*-.42f,reach*.70f,.13f);}
  for(int i=0,n=far_<25?head_?4:3:2;i<n;i++){auto& b=armed::bit(0,p+out*fireRandom(.10f,.40f),out*fireRandom(.6f,2.6f)+V3{fireRandom(-.35f,.35f),fireRandom(-.1f,.4f),fireRandom(-.35f,.35f)},fireRandom(.28f,.55f),fireRandom(.035f,.075f));b.fluid=true;b.grow=.42f;b.drag=5.f;b.fall=1.8f;b.r=.115f;b.g=.008f;b.b=.007f;b.a=.42f;b.spin=fireRandom(-1,1);}
  if(far_<30)for(int i=0,n=head_?9:6;i<n;i++){bool back_=i%3==0;auto& b=armed::bit(1,p+out*(back_?-.05f:.05f),out*(back_?-fireRandom(.8f,2.6f):fireRandom(2.5f,8.f))+V3{fireRandom(-1.3f,1.3f),fireRandom(-.4f,2.2f),fireRandom(-1.3f,1.3f)},fireRandom(.25f,.6f),fireRandom(.0016f,.0040f));b.fall=9.8f;b.drag=.7f;b.fluid=true;b.length=fireRandom(.02f,.06f);b.r=.106f;b.g=.006f;b.b=.005f;b.a=.95f;}
  break;}
 case Ignite:
  catchFire(e.body,p,e.extra);streaks(p,V3{0,1,0},5,2.4f,{9,2.4f,.3f},.35f,.7f);cue(foley::Kindle,p,e.rank>1?.62f:.50f);break;
 case Burst: // grit folds outward. No flame: this is pressure
  heave(p-V3{0,.9f,0},{0,1,0},2.2f,8);smoke(p,{0,.4f,0},8,.22f,{.20f,.17f,.14f},.50f,.55f);chips(p,{0,1,0},16,5.2f,{.12f,.09f,.07f},0,.006f,.020f);cue(foley::Fold,p,.95f);break;
 case Nova:{ // a breath in, then a ragged front
  for(int i=0;i<14;i++){float a=6.2832f*fireRandom(0,1);V3 o{cosf(a),fireRandom(-.2f,.6f),sinf(a)};auto& b=armed::bit(1,p+o*1.3f,o*-8.f,.15f,.004f);b.glow=1;b.length=.06f;b.r=9;b.g=2.4f;b.b=.3f;}
  for(int i=0;i<6;i++){V3 o{fireRandom(-1,1),fireRandom(0,.9f),fireRandom(-1,1)};armed::fireball(p+o*.35f,o*3.4f,fireRandom(.55f,.95f),fireRandom(.5f,.95f),.02f,1.1f);}flare(p,2.2f,.30f);streaks(p,{0,.4f,0},18,7.5f,{11,3.2f,.4f},.5f,1.1f);smoke(p+V3{0,.4f,0},{0,1,0},6,.34f,{.05f,.042f,.036f},.44f,1.1f);for(int i=0;i<4;i++){float a=i*1.57f+fireRandom(0,1);groundFire(p+V3{cosf(a),0,sinf(a)}*fireRandom(.7f,2.2f),.5f,1.0f,e.who);}
  cue(foley::Hollow_,p,1.05f,.86f);break;}
 case Arc:{flare(lerp(p,d,.72f)+V3{0,.25f,0},3.6f,.17f,true);streaks(d,unit(d-p)+V3{0,.35f,0},7,3.0f,{9.f,7.4f,5.2f},.30f,.9f);smoke(d,{0,.55f,0},2,.045f,{.20f,.195f,.19f},.30f,.8f);
  if(e.body<horde::most&&raid::lives(horde::zed[e.body])){auto& z=horde::zed[e.body];z.flinch.hit({-2.6f,1.9f*spread_(e.id),3.4f*spread_(e.id+3)});z.mind.jolt=mx(z.mind.jolt,.30f);}} cue(foley::Zap,d,.52f,1+.07f*e.step);break;
 case Rebound:if(wild)streaks(p,unit(d-p),7,8,{12,6,1.1f},.18f,.28f);break; // the destination hit supplies the sound
 case Twin:cue(foley::Echo_,p,.34f,1.2f);break;
 case Rail:flare(lerp(p,d,.6f),2.f,.10f,true);cue(foley::RailCrack,p,.90f);break;
 case Frost:{ // lands at the seam that was hit, then travels; the skin itself is in horde.frag
  chips(p,{0,.5f,0},e.rank>1?10:4,1.5f,{.55f,.68f,.76f},.12f,.004f,.010f,3);smoke(p,{0,-.1f,0},2,.10f,{.62f,.70f,.76f},.22f,.8f);if(e.rank>1)cue(foley::FrostLock,p,.70f);break;}
 case Thaw:chips(p,{0,-.2f,0},7,.8f,{.42f,.52f,.58f},0,.004f,.008f);cue(foley::Crust,p,.30f);break;
 case Break:{ // unequal glass, thrown with the shot
  V3 out=unit(d);int n=e.rank?40:14;for(int i=0;i<n;i++){float big=fireRandom(0,1);big*=big;auto& b=armed::bit(2,p+V3{fireRandom(-.22f,.22f),fireRandom(-.6f,.45f),fireRandom(-.22f,.22f)},out*(e.rank?fireRandom(2.5f,10.f):fireRandom(.4f,2.4f))+V3{fireRandom(-1.6f,1.6f),fireRandom(-.4f,2.6f),fireRandom(-1.6f,1.6f)},fireRandom(.8f,1.9f),.010f+.050f*big);
   b.fall=9.8f;b.spin=fireRandom(-16,16);b.r=.46f+.3f*big;b.g=.62f+.25f*big;b.b=.74f+.2f*big;b.a=.80f;b.glow=.16f;}
  smoke(p,out*1.2f,e.rank?5:2,.20f,{.60f,.68f,.74f},.34f,.6f);cue(foley::Glass,p,e.rank?1.f:.55f,e.rank?.92f:1.15f);break;}
 case Drip:for(int i=0;i<5;i++){auto& b=armed::bit(2,p,unit(d-p)*fireRandom(1.6f,3.2f)+V3{0,fireRandom(.6f,1.8f),0},.6f,fireRandom(.006f,.013f));b.fall=5;b.r=.10f;b.g=.17f;b.b=.028f;b.a=.9f;}cue(foley::VenomWet,d,.42f);break;
 case Cough:cue(foley::VenomWet,p,.62f,.7f);break;
 case Pull:cue(foley::Suck,p,.80f,e.rank>1?.86f:1.f);break;
 case Reverse: // everything that was falling in stops, and leaves
  heave(p-V3{0,.6f,0},{0,1,0},4,16);smoke(p,{0,.3f,0},8,.34f,{.19f,.17f,.15f},.5f,.7f);for(int i=0;i<20;i++){float a=6.2832f*i/20+fireRandom(0,.3f);V3 o{cosf(a),fireRandom(.02f,.4f),sinf(a)};auto& b=armed::bit(1,p+o*.4f,o*fireRandom(9,17),.26f,.006f);b.r=.32f;b.g=.27f;b.b=.21f;b.length=.028f;b.drag=3;}
  cue(foley::Boom,p,.62f,1.35f);break;
 case Shove:cue(foley::Surge_,p,1.0f,e.rank>2?.84f:1.f);if(e.extra)cue(foley::Furnace,p,.72f);
  if(mine){float k=raid::lowShake?.35f:1.f;armed::kickAt.hit(V3{-.045f,-.18f,.40f}*k);armed::kickTurn.hit(V3{-.62f,.12f,-.28f}*k);}break;
 case Fissure:if(e.b.y<=900)cue(foley::Furnace,p,.40f,1.1f);break;
 case Jolt:flare(p,1.4f,.10f,true);cue(foley::Zap,p,.75f,.72f);break;
 case Judge:flare(p+V3{0,1.5f,0},5.f,.22f,true);streaks(p,{0,1,0},9,6,{8,9,11},.22f,.9f);heave(p-V3{0,1,0},{0,1,0},2.4f,5);cue(foley::Clap,p,1.05f);break;
 case Fall:cue(foley::FallHiss,p,.72f);break;
 case Land:{ // the ground goes up first, the fire rolls out of it, the smoke stays
  auto g=groundAt(p);float R=e.b.x;V3 dirt=g.c*1.35f;armed::plume_(p-V3{0,.1f,0},{0,1,0},R*1.05f,2.3f,dirt,1);for(int i=0;i<5;i++){float a=i*1.257f+fireRandom(0,.6f);V3 o{cosf(a),0,sinf(a)};armed::plume_(p+o*(R*.28f),unit(V3{0,1,0}+o*.8f),R*fireRandom(.42f,.68f),fireRandom(1.3f,2.0f),dirt,1);}
  for(int i=0;i<9;i++){V3 o{fireRandom(-1,1),fireRandom(.15f,1.2f),fireRandom(-1,1)};armed::fireball(p+o*(R*.16f),o*(R*1.1f),R*fireRandom(.30f,.50f),fireRandom(.65f,1.25f),0,1.15f);}
  for(int i=0;i<8;i++){auto& b=armed::bit(0,p+V3{fireRandom(-1,1),fireRandom(.4f,1.6f),fireRandom(-1,1)}*(R*.24f),{fireRandom(-.6f,.6f),fireRandom(1.2f,3.f),fireRandom(-.6f,.6f)},fireRandom(3.f,5.5f),R*fireRandom(.22f,.36f));b.grow=R*.42f;b.drag=1.0f;b.fall=-.25f;b.r=.085f;b.g=.074f;b.b=.066f;b.a=.62f;b.spin=fireRandom(-.25f,.25f);}
  for(int i=0;i<22;i++){float a=6.2832f*i/22+fireRandom(0,.2f);V3 o{cosf(a),.06f,sinf(a)};auto& b=armed::bit(0,p+o*(R*.3f)+V3{0,.15f,0},o*fireRandom(9,15),fireRandom(.7f,1.2f),.32f);b.grow=1.5f;b.drag=3.6f;b.fall=-.1f;b.r=dirt.x;b.g=dirt.y;b.b=dirt.z;b.a=.50f;}
  chips(p+V3{0,.3f,0},{0,1,0},34,13,{3.4f,.62f,.05f},1,.010f,.034f);streaks(p+V3{0,.3f,0},{0,1,0},26,15,{14,4.2f,.6f},.9f,1.0f);
  for(int i=0;i<16;i++){auto& b=armed::bit(2,p,V3{fireRandom(-6,6),fireRandom(6,14),fireRandom(-6,6)},2.6f,fireRandom(.04f,.13f));b.fall=9.8f;b.spin=fireRandom(-8,8);b.r=g.c.x*.8f;b.g=g.c.y*.8f;b.b=g.c.z*.8f;}
  blast=p+V3{0,1.2f,0};blastLeft=.55f;blastPower=2.0f;blastCold=false;scorch(p,slope(p),1.35f);groundFire(p,.8f,1.4f,e.who);cue(foley::MeteorHit,p,1.35f);cue(foley::Boom,p,.75f,1.1f);
  float near_=size(p-raid::me());if(near_<16&&!raid::lowShake)armed::kickAt.hit({0,-.20f*(1-near_/16),.14f*(1-near_/16)});break;}
 case Stomp:{int n=e.rank*3+7;for(int i=0;i<n;i++){float a=6.2832f*(i+fireRandom(-.3f,.3f))/n;V3 o{cosf(a),.15f,sinf(a)};heave(p+o*fireRandom(.4f,.9f),o,1.7f+.55f*e.b.x*.5f,3);}cue(foley::Stomp_,p,.85f);break;}
 case Splinter:for(int i=0;i<6;i++){auto& b=armed::bit(1,p+V3{0,fireRandom(-.3f,.2f),0},(unit(d-p)+V3{fireRandom(-.18f,.18f),fireRandom(-.1f,.2f),fireRandom(-.18f,.18f)})*fireRandom(7,12),.14f,.005f);b.r=.21f;b.g=.14f;b.b=.075f;b.length=.022f;}cue(foley::ThornTick,p,.36f);break;
 case Knock:{V3 o=unit(d);for(int i=0;i<6;i++){V3 w=armed::spin({0,1,0},fireRandom(-.65f,.65f)).turn(o);heave(p+w*.7f,w,3.1f,3);}cue(foley::Thud,p,.72f,.7f);break;}
 case Mend:{V3 way=d-p;float far=size(way),t=clamp(far/9.f,.14f,.55f);for(int i=0;i<5;i++){auto& b=armed::bit(2,p+V3{fireRandom(-.12f,.12f),fireRandom(-.2f,.2f),fireRandom(-.12f,.12f)},way*(1/t)*fireRandom(.85f,1.05f),t*.9f,fireRandom(.004f,.009f));b.r=.085f;b.g=.008f;b.b=.007f;b.a=.8f;}if(mine)foley::send(foley::Recover,.13f,1,0,.2f,foley::Dead,2);break;}
 case Thread:break; // A medic can trigger several heals per burst.
 case Veil:cue(foley::Latch,p,.42f,e.card==Guardian?.84f:1.f);break;
 case Shed:chips(p,{0,.3f,0},13,2.2f,{.60f,.68f,.74f},.15f,.006f,.018f,5);cue(foley::Crust,p,.62f,.86f);break;
 case Rise:{heave(p,{0,1,0},1.6f,14);smoke(p+V3{0,.5f,0},{0,.5f,0},6,.30f,{.16f,.14f,.12f},.45f,1.4f);cue(foley::RiseUp,p,.70f);break;}
 case Reap:cue(foley::Scythe,p,.66f);break;
 case Blast:{V3 o=unit(d);if(wild)streaks(p,o,16,13,{13,6,1.4f},.22f,.36f);smoke(p,o*2.2f,5,.18f,{.15f,.12f,.10f},.5f,.6f);chips(p,o,10,7,{.12f,.09f,.075f},0,.006f,.016f);cue(foley::Fold,p,.9f,1.28f);break;}
 case Print:{V3 q=p;groundFire(q,.24f,mx(.4f,e.b.y),e.who);auto& b=armed::bit(1,q+V3{0,.05f,0},V3{e.b.x,.8f,e.b.z}*1.2f,.4f,.003f);b.glow=1;b.r=8;b.g=2;b.b=.2f;b.length=.03f;cue(foley::Sizzle,p,.17f);break;}
 case Etch:for(int i=0;i<3;i++){auto& b=armed::bit(2,p,{fireRandom(-.3f,.3f),fireRandom(-.5f,0),fireRandom(-.3f,.3f)},.6f,fireRandom(.004f,.007f));b.fall=3;b.r=.30f;b.g=.29f;b.b=.19f;}cue(foley::Sizzle,p,.20f,1.5f);break;
 default:break;}
 if(life>.21f||e.kind==Rebound||e.kind==Twin)visuals[cursor++%128]={e,life,life,0};
}
static void ageFlares(float);static void drawFlares(Canvas&);
static void emit(int kind,V3 a,V3 b={},int card=Count,int extra=0,int body=nobody,int rank=0,int step=0){
 if(retiredEffect(kind))return;
 if(cosmetic(kind)&&emitted-sentUpTo>ringN/3){++dropped;return;} // never crowd out a critical event
 if(emitted-sentUpTo>=ringN-1&&!client)++dropped;
 Event e{a,b,++emitted,(unsigned char)kind,(unsigned char)owner,(unsigned char)card,(unsigned char)extra,(unsigned short)body,(unsigned char)rank,(unsigned char)step};
 outgoing[e.id%ringN]=e;show(e);
}
// Some effects keep pushing matter about while they last.
static bool relayed=false; // someone is listening to the ring
static void ageFx(float dt){
 ageFlares(dt);
 if(!relayed)sentUpTo=emitted;
 stormTime+=dt;
 for(auto& v:visuals)if(v.left>0){
  v.left=mx(0,v.left-dt);auto& e=v.e;float u=1-v.left/v.life;
  if(e.kind==Shove){ // the front lifts what it reaches, in broken pieces
   float r=e.b.x*(1-sq(1-u));v.spent+=dt*(player.quality==0?110:200)*(.5f+.1f*e.b.x);
   while(v.spent>1){v.spent-=1;float a=fireRandom(0,6.2832f);if(.5f+.5f*sinf(a*3+e.id)+.3f*sinf(a*7+e.id*2)<.34f)continue;V3 o{cosf(a),0,sinf(a)},p=e.a+o*r;if(absf(p.y-raid::me().y)>40)continue;heave(p,o,3.1f*(1.25f-u),3);if(fireRandom(0,1)<.35f){auto g=groundAt(p);smoke(p+V3{0,.15f,0},o*(3.4f*(1.2f-u)),1,.20f+.03f*r,g.c*1.5f,.34f,.55f);}if(e.extra&&u>.2f&&fireRandom(0,1)<.30f)groundFire(p,.55f,1.1f,e.who);}
  }else if(e.kind==Fissure&&e.b.y<=900){
   v.spent+=dt*9;while(v.spent>1){v.spent-=1;V3 p=lerp(e.a,V3{e.b.x,e.a.y,e.b.z},fireRandom(0,mn(1,u*8)));groundFire(p,.5f,.7f,e.who);}
  }else if(e.kind==Fall){V3 from=e.a+V3{13*spread_(hash1(e.id*131+7)),46,13*spread_(hash1(e.id*131+7)+4)},p=lerp(from,e.a,u*u);flare(p,1.5f,.05f);v.spent+=dt*70;while(v.spent>1){v.spent-=1;auto& b=armed::bit(0,p+V3{fireRandom(-.3f,.3f),fireRandom(-.3f,.3f),fireRandom(-.3f,.3f)},{0,.6f,0},fireRandom(1.8f,3.2f),fireRandom(.4f,.7f));b.grow=.7f;b.drag=1;b.fall=-.1f;b.r=.10f;b.g=.085f;b.b=.075f;b.a=.55f;auto& k=armed::bit(1,p,unit(from-e.a)*fireRandom(4,14)+V3{fireRandom(-3,3),fireRandom(-3,3),fireRandom(-3,3)},fireRandom(.3f,.8f),.005f);k.glow=1;k.r=12;k.g=3.6f;k.b=.4f;k.length=.05f;k.fall=4;}
  }else if(e.kind==Cough){v.spent+=dt*11;while(v.spent>1){v.spent-=1;V3 p=e.a+V3{fireRandom(-1,1),fireRandom(.1f,.9f),fireRandom(-1,1)}*(e.b.x*.6f);smoke(p,{0,-.05f,0},1,.34f,{.115f,.135f,.045f},.20f,1.6f);}}
 }
 if(wild)burnAll(dt);else emberLight=0;
 emberCold=false;
 if(blastLeft>0){float w=blastPower*mn(1,blastLeft*7);if(w>emberLight*.6f){emberCold=blastCold;emberAt=blast;emberLight=mx(emberLight,w);}blastLeft-=dt;if(blastLeft<=0)blastPower=0;}
}
// ---- Drawing -----------------------------------------------------------------------
// A stepped path with both ends pinned. The seed holds for the whole flash.
static int jagged(Node* n,int most_,V3 a,V3 b,float bend,float w0,float w1,unsigned seed,float light){
 V3 way=b-a;float l=size(way);if(l<1e-3f)return 0;way=way*(1/l);V3 x=unit(cross(way,absf(way.y)>.8f?V3{1,0,0}:V3{0,1,0})),y=cross(way,x);
 int k=1;while(k*2+1<=most_)k*=2;static float ox[130],oy[130],oz[130];ox[0]=oy[0]=oz[0]=ox[k]=oy[k]=oz[k]=0;float amp=bend;
 for(int step=k;step>1;step/=2){for(int i=step/2;i<k;i+=step){unsigned s=seed+unsigned(i)*2654435761u;int p=i-step/2,q=i+step/2;ox[i]=.5f*(ox[p]+ox[q])+spread_(s)*amp;oy[i]=.5f*(oy[p]+oy[q])+spread_(s+1)*amp;oz[i]=.5f*(oz[p]+oz[q])+spread_(s+2)*amp*.35f;}amp*=.56f;}
 for(int i=0;i<=k;i++){float f=float(i)/k;n[i]={a+way*(l*f+oz[i])+x*ox[i]+y*oy[i],{},mix(w0,w1,f),f*l*.11f,0,light};}
 n[0].p=a;n[k].p=b;for(int i=0;i<=k;i++)n[i].t=unit(n[int(mn(k,i+1))].p-n[int(mx(0,i-1))].p);return k+1;
}
static void fork(Canvas& c,V3 a,V3 b,int colour,float w,float bend,unsigned seed,float light,int twigs){
 static Node n[70];float l=size(b-a);int k=jagged(n,l>9?66:l>2.2f?34:18,a,b,bend,w,w*.8f,seed,light);if(!k)return;strip(c,n,k,10,float(colour));
 for(int j=0;j<twigs;j++){int i=2+int(hashed(seed+j*41)*(k-5));V3 from=n[i].p,out=unit(n[i].t+V3{spread_(seed+j*3),spread_(seed+j*5),spread_(seed+j*9)}*1.25f);static Node m[34];
  float far=(colour==0||colour==5?l:mn(l,3.2f))*(.10f+.26f*hashed(seed+j*19));int q=jagged(m,18,from,from+out*far,bend*.42f,w*.62f,w*.25f,seed+j*77,light*.55f);for(int r=0;r<q;r++)m[r].light*=1-.9f*r/(q-1);strip(c,m,q,10,float(colour));}
}
// Current looks for the shortest way out of a body: a hand, a shoulder, the head.
static V3 leaves(const horde::Zed& z,V3 to){V3 best=z.b[horde::Chest].p;float d=1e9f;for(int b:{(int)horde::LHand,(int)horde::RHand,(int)horde::LFore,(int)horde::RFore,(int)horde::LUp,(int)horde::RUp,(int)horde::Head,(int)horde::Chest}){float l=size(z.b[b].p-to)+(b==horde::Chest?.12f:0);if(l<d){d=l;best=z.b[b].p;}}return best+unit(to-best)*.05f;}
// One leap between two bodies. A single channel, struck three times along the
// same crooked way: the first stroke is the light, the others are what is left.
// Then the current runs over whoever it reached, down to the ground.
static void leap(Canvas& c,const Event& e,float t,unsigned s,int q){
 V3 a=e.a,b=e.b;horde::Zed* to=e.body<horde::most&&raid::lives(horde::zed[e.body])&&size(horde::zed[e.body].b[horde::Chest].p-b)<2.2f?&horde::zed[e.body]:nullptr;
 if(to)b=leaves(*to,a);{float near_=.8f;horde::Zed* z=nullptr;for(auto& o:horde::zed)if(&o!=to&&o.s!=horde::Gone){float d=size(o.b[horde::Chest].p-e.a);if(d<near_)near_=d,z=&o;}if(z)a=leaves(*z,b);}
 float L=size(b-a);if(L<.05f)return;
 // Strokes at 0, 55 and 120 ms, each shorter lived and dimmer than the last.
 const float at[]={0,.055f,.120f},hot[]={1.f,.50f,.30f},fade_[]={.030f,.026f,.040f};float light=0;int stroke=0;for(int k=0;k<3;k++)if(t>=at[k]){light=hot[k]*expf(-mx(0,t-at[k]-.017f)/fade_[k]);stroke=k;}
 if(raid::lowFlash)light*=.55f;
 if(light>.03f){
  static Node n[70],m[34];int k=jagged(n,L>4?66:34,a,b,.115f*L+.07f,.026f,.020f,s,light);if(!k)return;
  // The way stays; only its smallest kinks are new with each stroke.
  for(int i=1;i<k-1;i++){unsigned h=s+unsigned(i)*911u+unsigned(stroke)*7919u;float r=.013f+.004f*L;n[i].p=n[i].p+V3{spread_(h),spread_(h+1),spread_(h+2)}*r;float bow=sinf(PI*i/(k-1));n[i].p.y+=bow*L*.055f*spread_(s+5);n[i].w*=.45f+1.0f*hashed(h+3)*hashed(s+i/5*17);n[i].light=clamp(light*(.62f+.55f*hashed(s+i/4*31)));}
  for(int i=0;i<k;i++)n[i].t=unit(n[int(mn(k-1,i+1))].p-n[int(mx(0,i-1))].p);
  int shown=t<.017f?mx(3,k*2/3):k;
  // Air lit by the channel, wide and faint, then the channel itself.
  if(q){static Node g[20];int w=0;for(int i=0;i<shown&&w<20;i+=mx(1,(k-1)/12)){g[w]=n[i];float f=float(i)/(k-1);g[w].w=(.20f+.05f*L)*(.55f+.8f*hashed(s+w*23));g[w].light=light*(.35f+.65f*hashed(s+w*29+stroke))*(.45f+.55f*sinf(PI*clamp(f*.9f+.05f)));++w;}for(int i=0;i<w;i++)g[i].t=unit(g[int(mn(w-1,i+1))].p-g[int(mx(0,i-1))].p);strip(c,g,w,10,10);}
  strip(c,n,shown,10,1);
  // Feelers that found nothing: short, hair thin, gone with the first stroke.
  int twigs=stroke?1:q==0?2:q==1?4:6;for(int j=0;j<twigs;j++){int i=2+int(hashed(s+j*41)*(k-5));V3 out=unit(n[i].t*1.1f+V3{spread_(s+j*3),spread_(s+j*5)-.25f,spread_(s+j*9)});float far=(.16f+.34f*hashed(s+j*19))*mn(1.5f,.4f+.3f*L);int r_=jagged(m,18,n[i].p,n[i].p+out*far,far*.20f,.010f,.003f,s+j*77,light*.55f);for(int r=0;r<r_;r++)m[r].light*=1-.95f*r/(r_-1);strip(c,m,r_,10,1);}
 }
 // Over the skin: threads that jump from joint to joint, and out through a foot.
 if(to&&t>.02f){float left=1-sm(.20f,.46f,t);int beat=int(t/.036f);auto& z=*to;static const int way[][3]={{horde::Chest,horde::LUp,horde::LFore},{horde::Chest,horde::RUp,horde::RHand},{horde::Chest,horde::Hips,horde::LCalf},{horde::Hips,horde::RThigh,horde::RFoot},{horde::Head,horde::Neck,horde::RUp},{horde::LThigh,horde::LCalf,horde::LFoot}};
  V3 side=unit(c.eye-z.b[horde::Chest].p);static Node m[34];int lines=q==0?2:3;for(int j=0;j<lines;j++){unsigned h=s+unsigned(beat)*131u+unsigned(j)*37u;if(hashed(h)>.30f+.62f*left)continue;auto& w=way[int(hashed(h+1)*5.99f)];float glow=left*(.35f+.65f*hashed(h+2));if(raid::lowFlash)glow*=.5f;
   for(int i=0;i<2;i++){auto skin=[&](int bone,unsigned r){float fat=bone==horde::Chest||bone==horde::Hips?.15f:bone==horde::Head?.11f:.065f;return z.b[bone].p+unit(side+V3{spread_(r),spread_(r+1)*.5f,spread_(r+2)}*.8f)*(fat*z.tall)+V3{0,bone==horde::Head?.08f:0,0};};
    int r_=jagged(m,10,skin(w[i],h+w[i]),skin(w[i+1],h+w[i+1]),.055f,.0050f,.0035f,h+i*13,glow*.8f);strip(c,m,r_,10,11);}
   if(w[2]==horde::LFoot||w[2]==horde::RFoot){V3 f=z.b[w[2]].p;V3 g=f+V3{spread_(h+7)*.55f,0,spread_(h+8)*.55f};g.y=horde::floorOf(g.x,g.z,f.y+.4f)+.015f;int r_=jagged(m,10,f,g,.07f,.005f,.002f,h+91,glow*.7f);strip(c,m,r_,10,11);}}
 }
}
static void beam(Canvas& c,V3 a,V3 b,int colour,float w0,float w1,float l0,float l1){V3 t=b-a;if(size(t)<.01f)return;t=unit(t);Node n[2]={{a,t,w0,0,0,l0},{b,t,w1,0,0,l1}};strip(c,n,2,10,float(colour));}
static void drawEffects(std::vector<float>& fx){
 int q=std::min(2,player.quality);bool tight=player.quality!=extremeQuality&&opticalDT>.034f;
 Canvas c{fx,armed::eyeAt(),armed::toWorld({0,0,-1}),tight?620:q==0?760:q==1?1150:1600};
 if(wild)for(auto& p:plumes)drawJet(c,p,tight?0:q);
 drawFlares(c);
 for(int j=0;j<128;j++){
  auto& v=visuals[(cursor+127-j)%128];if(v.left<=0)continue;auto& e=v.e;V3 a=e.a,b=e.b;float t=v.life-v.left,u=t/v.life;
  if(size(a-c.eye)>190||(c.behind(a,9)&&c.behind(b,9)))continue;unsigned s=hash1(e.id*131+7);
  switch(e.kind){
  case Arc:leap(c,e,t,s,q);break;
  case Jolt:{float light=1-sm(.12f,.30f,t);b.y=horde::floorOf(b.x,b.z,b.y)+.12f;a.y=horde::floorOf(a.x,a.z,a.y)+.12f;fork(c,a,b,1,.050f,.10f+.07f*size(b-a),s+unsigned(t/.05f)*13,light,q==0?2:5);break;}
  case Rebound:{float f=clamp(t/.06f);V3 tip=lerp(a,b,f);if(!wild){c.sprite(tip,.0035f,1,{5,3.9f,2.6f},.7f*(1-sm(.06f,.12f,t)),0,unit(b-a),mn(1.6f,size(b-a)*f));break;}beam(c,lerp(a,b,mx(0,f-.55f)),tip,4,.004f,.013f,.15f,1-sm(.06f,.15f,t));break;}
  case Twin:{float f=clamp(t/.05f);if(!wild){c.sprite(lerp(a,b,f),.0035f,1,{5,3.9f,2.6f},.6f*(1-u),0,unit(b-a),mn(1.6f,size(b-a)*f));break;}beam(c,lerp(a,b,mx(0,f-.4f)),lerp(a,b,f),3,.004f,.011f,.1f,.9f*(1-u));
   if(u<.8f&&(e.who!=local||armed::aim<.6f)){V3 w=unit(b-a);beam(c,a-w*.62f,a,3,.013f,.008f,.0f,.42f*(1-u));beam(c,a-w*.42f-V3{0,.10f,0},a-w*.36f,3,.010f,.010f,.1f,.30f*(1-u));}break;}
  case Rail:{if(e.who==local&&armed::on)a=armed::onWeapon(armed::guns[armed::now].muzzle);float core_=1-sm(.03f,.13f,t),haze=1-u;beam(c,a,b,2,.022f,.050f,.35f*core_,core_);fork(c,a,b,1,.030f,.035f,s+unsigned(t/.04f)*7,.55f*haze*haze,q==0?1:4);break;}
  case Judge:{ // a leader feels its way down; the return stroke is the light
   V3 top=a+V3{7*spread_(s),42,7*spread_(s+1)};static Node n[70];int k=jagged(n,66,top,a,4.6f,.16f,.11f,s,1);
   if(t<.09f){int shown=2+int((k-2)*t/.09f);for(int i=0;i<k;i++){n[i].light=.20f;n[i].w=.06f;}strip(c,n,shown,10,5);}
   else{float l=(1-sm(.12f,.34f,t))+.45f*sm(.24f,.26f,t)*(1-sm(.28f,.42f,t));for(int i=0;i<k;i++)n[i].light=l;strip(c,n,k,10,5);if(t<.3f)for(int j2=0;j2<6;j2++){int i=8+int(hashed(s+j2*13)*(k-20));fork(c,n[i].p,n[i].p+V3{7*spread_(s+j2),-4.5f*hashed(s+j2*5),7*spread_(s+9+j2)},5,.075f,.8f,s+j2*31,l*.5f,1);}}
   break;}
  case Pull:{ // grit on curved paths, faster as it nears the middle
   int n=q==0?16:30;float R=e.b.x;for(int i=0;i<n;i++){float f=hashed(s+i)+t*(.75f+.5f*hashed(s+i*3));f-=fl(f);float r=R*powf(1-f,.62f),ang=6.2832f*hashed(s+i*7)+2.3f*f*f+.4f*t,h=(.08f+.55f*hashed(s+i*9))*(.4f+f);
    V3 p=a+V3{cosf(ang)*r,h-.6f,sinf(ang)*r};float r2=mx(0,r-.16f-.42f*f),a2=ang+.10f+.22f*f;V3 q2=a+V3{cosf(a2)*r2,h-.58f,sinf(a2)*r2};float g=horde::floorOf(p.x,p.z,p.y)+.05f;p.y=mx(p.y,g);q2.y=mx(q2.y,g);
    float lit=sm(0,.15f,f)*(1-sm(.93f,1,f))*sm(0,.12f,u)*(1-sm(.93f,1,u));if(size(q2-p)>.01f)c.sprite(q2,.006f+.007f*hashed(s+i*4),1,e.extra?V3{.12f,.17f,.05f}:V3{.24f,.20f,.15f},.85f*lit,0,unit(q2-p),size(q2-p),0);}
   break;}
  case Fissure:{float run=clamp(t/.32f),light=(e.b.y>900?.8f:1.f)*(1-sm(.72f,1,u))*(.82f+.18f*sinf(stormTime*9+s%9));static Node n[70];V3 to{b.x,a.y,b.z};int k=jagged(n,9,a,lerp(a,to,mx(.05f,run)),.34f,.055f,.02f,s,light);for(int i=0;i<k;i++){n[i].p.y=horde::floorOf(n[i].p.x,n[i].p.z,a.y+.6f)+.025f;}
    for(int i=0;i<k;i++)n[i].t=unit(n[int(mn(k-1,i+1))].p-n[int(mx(0,i-1))].p);for(int i=0;i<k;i++)n[i].w*=2.1f;strip(c,n,k,10,9);if(e.b.y<=900){for(int i=0;i<k;i++)n[i].w*=.5f;strip(c,n,k,10,8);}break;}
  case Stomp:{int n=5+e.rank;for(int i=0;i<n;i++){float an=6.2832f*(i+.5f*hashed(s+i))/n;static Node m[24];float l=e.b.x*(.35f+.4f*hashed(s+i*3))*clamp(t/.10f);V3 o{cosf(an),0,sinf(an)};int k=jagged(m,6,a+o*.2f,a+o*mx(.3f,l),.16f,.05f,.006f,s+i*7,.9f*(1-sm(.7f,1,u)));for(int r=0;r<k;r++)m[r].p.y=horde::floorOf(m[r].p.x,m[r].p.z,a.y+.5f)+.02f;strip(c,m,k,10,9);}break;}
  case Fall:{ // a slanted hot mass with a rolling tail; its shadow arrives first
   float f=u*u;V3 from=a+V3{13*spread_(s),46,13*spread_(s+4)},p=lerp(from,a,f),w=unit(a-from);
   for(int i=14;i>=0;i--){float back=.55f*i*(1+.10f*i);V3 q=p-w*back+V3{spread_(s+i*3),spread_(s+i*5),spread_(s+i*7)}*(.05f*i);if(dot(q-from,w)<0)continue;c.puff(q,.62f+.075f*i,clamp(.02f+.052f*i),float(i*3+s%17),.95f,stormTime*(i%2?2.f:-2.f)+i,i<2?1.5f:1.1f);}
   c.sprite(a+V3{0,.03f,0},e.b.y*(.55f+.25f*u),3,{.02f,.018f,.016f},.55f*u,0,slope(a));break;}
  case Thread:{static Node n[70];V3 mid=lerp(a,b,.5f)+V3{0,.5f,0};int k=12;float run=clamp(u*1.7f),light=(1-sm(.6f,1,u))*.9f;for(int i=0;i<k;i++){float f=run*i/(k-1);n[i]={lerp(lerp(a,mid,f),lerp(mid,b,f),f),{},.008f,0,0,light*(i==k-1?1.f:.35f+.65f*i/(k-1))};}for(int i=0;i<k;i++)n[i].t=unit(n[int(mn(k-1,i+1))].p-n[int(mx(0,i-1))].p);strip(c,n,k,10,6);break;}
  case Drip:{for(int i=0;i<3;i++){float f=clamp(u*1.4f-i*.13f);if(f<=0||f>=1)continue;V3 p=lerp(a,b,f)+V3{0,.45f*sinf(PI*f),0};c.sprite(p,.045f+.022f*i,0,{.070f,.105f,.022f},.62f*sinf(PI*f),float(i),{},0,0);}break;}
  case Veil:{if(e.who==local&&e.extra==local)break;V3 at_=a;for(int k=0;k<2;k++){static Node n[70];float side_=k?1.f:-1.f,run=clamp(u*2.4f),light=.42f*(1-sm(.5f,1,u));int m=9;for(int i=0;i<m;i++){float ang=side_*(.15f+2.75f*run*i/(m-1))+PI*.0f;n[i]={at_+V3{sinf(ang)*.46f,.95f+.18f*sinf(ang*2+s%7),cosf(ang)*.46f},{},.16f,0,0,light*sinf(PI*(i+.5f)/m)};}for(int i=0;i<m;i++)n[i].t=unit(n[int(mn(m-1,i+1))].p-n[int(mx(0,i-1))].p);strip(c,n,m,10,7);}break;}
  case Reap:{V3 to=unit(b-a);for(int k=0;k<1;k++){static Node n[70];int m=8;float run=clamp(u*2.2f);V3 side_{-to.z,0,to.x};for(int i=0;i<m;i++){float f=run*i/(m-1);n[i]={lerp(a,b,f)+side_*(.55f*sinf(PI*f))+V3{0,.35f*sinf(PI*f)-.3f*f,0},{},.022f*sinf(PI*(i+.6f)/m),0,0,.7f*(1-sm(.45f,1,u))};}for(int i=0;i<m;i++)n[i].t=unit(n[int(mn(m-1,i+1))].p-n[int(mx(0,i-1))].p);strip(c,n,m,10,7);}break;}
  case Fray:{for(int i=0;i<7;i++){V3 p=a+V3{spread_(s+i)*.25f,.4f+1.1f*hashed(s+i*2),spread_(s+i*3)*.25f}+V3{player.wind,.15f,.4f*player.wind}*(1.6f*t);c.sprite(p,.10f+.25f*u,0,{.14f,.145f,.15f},.30f*(1-u),float(i)+t,{},0,0);}break;}
  case Drag:{ // time drags: the rain hangs in long threads round the slowed
   float R=e.b.x,hold=sm(0,.1f,u)*(1-sm(.88f,1,u));int n=q==0?16:34;for(int i=0;i<n;i++){float an=6.2832f*hashed(s+i),r=R*(.35f+.65f*__builtin_sqrtf(hashed(s+i*3))),h=3.4f*(hashed(s+i*5)-t*.06f*(1+hashed(s+i*8)));h-=3.4f*fl(h/3.4f);V3 p=a+V3{cosf(an)*r,h-.2f,sinf(an)*r};c.sprite(p+V3{0,.32f,0},.0035f,1,{.42f,.48f,.54f},.42f*hold,0,{0,1,0},.32f,0);}break;}
  default:break;}
 }
 if(wild){drawBurning(c,tight?0:q);drawGround(c,tight?0:q);}
}
}
