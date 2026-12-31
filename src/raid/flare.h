#pragma once
// Flares. One colour for each player, seen from anywhere on the island. Each
// lights the ground beneath it, and calls everything that can hear.
namespace gifts{
constexpr float flareRise=1.55f,flareLife=27;constexpr int flaresEach=3;
struct Lit{V3 from,to;float age=99;int who=0;bool burst=false;float spent=0;};
static Lit lit[6];static int litAt=0;static int flaresLeft=flaresEach;static float flareWait=0;
static V3 flareInk(int who){static const V3 c[]={{.22f,1.f,.30f},{.22f,.50f,1.f},{1.f,.62f,.12f},{.80f,.28f,1.f}};return c[who&3];}
static V3 flareNow(const Lit& f){
 if(f.age<flareRise){float u=f.age/flareRise;u=1-(1-u)*(1-u);return lerp(f.from,f.to,u);}
 float t=f.age-flareRise;return f.to+V3{player.wind*1.1f*t+.6f*sinf(t*.7f+f.who),-.85f*t,.35f*player.wind*t+.6f*cosf(t*.53f)};}
static float flareGlow(const Lit& f){ // guttering as it dies
 if(f.age>=flareLife)return 0;float u=f.age<flareRise?.30f:sm(flareRise,flareRise+.35f,f.age)*(1-sm(flareLife-5,flareLife,f.age));
 return u*(.90f+.10f*sinf(f.age*37)+.07f*sinf(f.age*23.7f+f.who))*(f.age>flareLife-6&&sinf(f.age*19)*sinf(f.age*31)>.55f?.35f:1);}
static void lightFlare(V3 from,V3 to,int who){auto& f=lit[litAt++%6];f=Lit();f.from=from;f.to=to;f.who=who;f.age=0;cue(foley::Whoosh,from,.95f);cue(foley::Whump,from,.42f);}
static void ageFlares(float dt){
 flareWait=mx(0,flareWait-dt);armed::flareW=0;float best=0;
 for(auto& f:lit){if(f.age>=flareLife)continue;f.age+=dt;V3 p=flareNow(f);
  if(!f.burst&&f.age>=flareRise){f.burst=true;cue(foley::Kindle,p,1.f);if(!client)raid::noise({p.x,ground(p.x,p.z),p.z},135,1.35f);}
  f.spent+=dt*(f.age<flareRise?60:9);while(f.spent>1){f.spent-=1;V3 c=flareInk(f.who);auto& b=armed::bit(0,p+V3{fireRandom(-.1f,.1f),fireRandom(-.1f,.1f),fireRandom(-.1f,.1f)},{player.wind*1.2f,.5f,.2f},fireRandom(2.6f,5.f),fireRandom(.12f,.28f));b.grow=.55f;b.drag=.5f;b.fall=-.04f;b.r=.22f+.16f*c.x;b.g=.22f+.16f*c.y;b.b=.22f+.16f*c.z;b.a=.30f;}
  if(f.burst&&fireRandom(0,1)<dt*26){auto& b=armed::bit(1,p,{fireRandom(-1.4f,1.4f),fireRandom(-2.f,.4f),fireRandom(-1.4f,1.4f)},fireRandom(.5f,1.3f),.012f);V3 c=flareInk(f.who);b.fall=3;b.glow=1;b.r=9*c.x+2;b.g=9*c.y+2;b.b=9*c.z+2;b.length=.10f;}
  float w=flareGlow(f),d=size(p-armed::eyeAt()),s=w/(1+d*d/5200);if(s>best&&w>.02f){best=s;armed::flarePlace=p;armed::flareW=w;armed::flareHue=f.who;}}
}
static void drawFlares(Canvas& c){
 for(auto& f:lit){float w=flareGlow(f);if(w<=0)continue;V3 p=flareNow(f),k=flareInk(f.who),hot=k*.93f+V3{.07f,.07f,.07f};float d=size(p-c.eye);
  c.sprite(p,.22f+d*.0042f,0,hot*(15*w),.95f,f.age);c.sprite(p,1.6f+d*.022f,0,k*(4.2f*w),.50f,f.age*.3f);c.sprite(p,7.f+d*.055f,0,k*(1.1f*w),.24f,-f.age*.2f);}
}
static void clearFlares(){for(auto& f:lit)f.age=99;flaresLeft=flaresEach;flareWait=0;armed::flareW=0;}
// Where it goes: up, and a little the way you look. Under a roof, to the roof.
static bool sendFlare(V3 at,float yaw,int who){
 V3 from=at+V3{sinf(yaw)*.5f,1.7f,-cosf(yaw)*.5f};float up=48;auto s=hollows::stand(at.x,at.z,at.y);if(s.under)up=mx(1.5f,s.roof-from.y-1.4f);
 V3 to=from+V3{sinf(yaw)*up*.30f,up,-cosf(yaw)*up*.30f};auto keep=owner;owner=who;emit(FlareUp,from,to,Count,who);owner=keep;return true;}
}
