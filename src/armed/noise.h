#pragma once
// The weapons' voices. They are struck with everything else in foley.h.
namespace armed{
static void sound(int kind,float gain,float rate){foley::send(foley::ShotRifle+kind,gain,rate,kind==9?0:kind==6?.5f:.12f,kind==9?mn(lastFar,40):.4f);}
static void report(float gain,float rate){foley::send(now==0?foley::ShotRifle:now==1?foley::ShotPistol:foley::ShotAk+now-2,gain,rate,.12f,.4f);} // each weapon's own shot
struct Moment{int gun;float at;int kind;float gain;};
static const Moment moments[]={{0,83,4,.85f},{0,101,5,1.15f},{0,22,4,.85f},{0,43,5,1.15f},{0,54,2,.85f},{0,156,10,.75f},{1,73,4,.75f},{1,97,5,1.f},{1,16,4,.75f},{1,43,5,1.f},{1,50,10,.55f},{1,153,10,.60f},{4,21,4,.80f},{4,40,5,1.05f},{4,58,10,.75f},{4,95,4,.80f},{4,112,5,1.05f},{4,154,10,.70f},{3,18,10,.95f},{3,57,5,.80f},{3,110,10,.95f},{2,27,4,.85f},{2,48,5,1.10f},{2,68,10,.90f},{2,117,4,.85f},{2,138,5,1.10f},{2,175,10,.80f}};
static void cue(float was,float is){for(auto&m:moments)if(m.gun==now&&was<m.at&&is>=m.at)sound(m.kind,m.gain);}
}
