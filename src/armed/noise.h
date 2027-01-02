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
struct Moment{int gun;float at;int kind;float gain;};
static const Moment moments[]={{0,83,4,.85f},{0,101,5,1.15f},{0,22,4,.85f},{0,43,5,1.15f},{0,54,2,.85f},{0,156,10,.75f},{1,73,4,.75f},{1,97,5,1.f},{1,16,4,.75f},{1,43,5,1.f},{1,50,10,.55f},{1,153,10,.60f},{4,21,4,.80f},{4,40,5,1.05f},{4,58,10,.75f},{4,95,4,.80f},{4,112,5,1.05f},{4,154,10,.70f},{3,18,10,.95f},{3,57,5,.80f},{3,110,10,.95f},{2,27,4,.85f},{2,48,5,1.10f},{2,68,10,.90f},{2,117,4,.85f},{2,138,5,1.10f},{2,175,10,.80f}};
static void cue(float was,float is){for(auto&m:moments)if(m.gun==(now==flame?0:now)&&was<m.at&&is>=m.at){
 sound(m.kind,m.gain);
 if(!views::handheld()||raid_soft()||act!=Reloading)continue;
 // Drive the stock from the same animation frame as the magazine and
 // bolt audio. This also tracks faster reloads and single-shell inserts.
 float w=mn(1.25f,heft())*(side()?.65f:1.f);
 if(m.kind==4)kickAt.hit(V3{.025f,-.095f,-.032f}*w);
 if(m.kind==5){kickAt.hit(V3{-.056f,.21f,.09f}*w);kickTurn.hit(V3{.22f,.07f,-.19f}*w);}
 if(m.kind==10||m.kind==2)kickAt.hit(V3{.02f,.042f,-.16f}*w);
}}
}
