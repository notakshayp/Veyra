#pragma once
// The weapons' voices. They are struck with everything else in foley.h.
namespace armed{
static void sound(int kind,float gain,float rate){int which=foley::ShotRifle+kind;
 if(foley::mission.load()){
  if(kind==10)which=now==3?foley::PumpGrip:foley::Bolt;
  if(kind==5&&now==3)which=foley::Shell;
 }
 foley::send(which,gain,rate,kind==9?0:kind==6?.5f:.12f,kind==9?mn(lastFar,40):.4f);}
static void report(float gain,float rate){
 float x=player.x,z=player.z;foley::Room room=foley::Shore;
 if(foley::mission.load()){
  if(inRock(x,z)&&hollows::stand(x,z,feet).under)room=foley::Hollow;
  else if(forest(x,z)>.36f)room=foley::Woodland;
  else if(feet>5||mx(ground(x+70,z),ground(x-70,z))>feet+14||mx(ground(x,z+70),ground(x,z-70))>feet+14)room=foley::Valley;
 }
 if(rune(1))gain*=.55f;
 foley::report(now==0?foley::ShotRifle:now==1?foley::ShotPistol:foley::ShotAk+now-2,gain,rate,room);
} // each weapon's own shot
static void cycleSound(float rate){
 // Let the action cycle after the blast. Keep the muzzle transient clear.
 static constexpr float cycle[]={.038f,.052f,.047f,.070f,.030f};
 static constexpr float metal[]={.29f,.34f,.32f,.20f,.24f};
 foley::send(foley::Action,metal[now],rate*(side()?1.13f:now==2?.78f:.94f),
             .19f,.25f,foley::Guns,2,cycle[now]);
}
static void caseSound(){if(foley::mission.load()){
     int k=foley::under.load();
     foley::send(k==foley::Sand||k==foley::Moss?k:foley::Brass,.17f,k==foley::Cave?.83f:1.1f,.85f,.2f,foley::Guns);
    }else sound(6,.10f,any(.9f,1.2f));}
static void impactSound(const Strike&s){if(foley::mission.load()&&s.stuff!=Air&&s.far<145){
  const int material[]={0,foley::Mud,foley::HitRock,foley::HitWood,foley::HitWater,foley::HitSand,foley::Snow};
  // A close ricochet passes the right or left ear before the reflection.
  if(s.stuff==Stone&&s.far>1.8f&&s.far<7&&((shots*13u)%5u)==1)
   foley::send(foley::FlyRight,.22f,1,shots%2?1.2f:-1.2f,-.1f,foley::Guns,2,s.far/343+.026f);
  // Keep the surface audible out to the crossing's longer sight lines.
  float range=mn(s.far,22+sqrtf(mx(0,s.far-22))*1.6f);
  foley::send(material[s.stuff],.52f,1.23f,0,range,foley::Guns,2,s.far/343);
 }else if(s.stuff!=Air&&s.far<70)sound(9,.42f/(1+s.far*.05f),s.stuff==Wood?.8f:s.stuff==Stone?1.25f:1);}
// All times below are frames of the playing cut. In particular the
// shotgun can repeat the shell cut or interrupt it without a phantom click.
static void cue(float was,float is){
 int gun=now==flame?0:now;
 auto crossed=[&](float at){return at>0&&was<at&&is>=at;};
 if(act==Drawing){
  static constexpr float handle[]={156,153,175,110,154};
  if(crossed(handle[gun]))sound(10,side()?.60f:.73f);
 }
 if(gun==3&&crossed(18))sound(10,.95f);
 if(act!=Reloading)return;
 Feed mark=feedTrack(now,rounds[now]==0);
 float w=raid_soft()?0.f:(side()?.68f:1.f)*(views::handheld()?mn(1.25f,heft()):1.f);
 static constexpr float pitch[]={1.f,1.15f,.88f,.95f,1.08f};
 if(crossed(mark.out)){
  sound(4,side()?.74f:.87f,pitch[gun]);
  kickAt.hit(V3{.025f,-.108f,-.038f}*w);
 }
 if(crossed(mark.in)){
  sound(5,gun==3?.84f:side()?.98f:1.10f,pitch[gun]);
  kickAt.hit(V3{-.056f,.22f,.12f}*w);
  kickTurn.hit(V3{.26f,.07f,-.22f}*w);
  if(gun!=3)foley::send(foley::Action,.26f,pitch[gun]*.74f,-.12f,.25f,foley::Guns,2,.029f);
 }
 if(crossed(mark.release)){
  sound(10,side()?.63f:.83f,pitch[gun]);
  kickAt.hit(V3{.02f,.042f,-.18f}*w);
 }
}
}
