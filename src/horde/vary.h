#pragma once
// Seven bodies, and nobody like another. Each one is stretched, widened, bent
// and coloured by its own numbers. The same function moves the skin (horde.vert)
// and the joints under it, so the recorded steps fit whoever wears them.
#include "people.h"
namespace horde{
struct Shape{float legs=1,trunk=1,neck=1,arms=1,shoulders=1,hips=1,head=1,deep=1,limb=1,belly=0,f[7]={};float fat[4]={}; /* belly, chest and back, limbs, face: metres of flesh, or less than none */ float hipY=.9f,neckY=1.45f,headY=1.52f,shX=.17f,shY=1.4f,shZ=0,thX=.09f;};
static V3 warp(const Shape&s,V3 p){
 float ax=absf(p.x),sg=p.x<0?-1.f:1.f,arm=sm(s.shX,s.shX+.10f,ax),leg=sm(s.hipY-.02f,s.hipY-.18f,p.y)*(1-arm),k=sm(s.neckY,s.headY,p.y)*(1-arm);
 float y=mix(p.y,s.shY+(p.y-s.shY)*s.limb,arm),z=mix(p.z,s.shZ+(p.z-s.shZ)*s.limb,arm);ax=mix(ax,s.thX+(ax-s.thX)*s.limb,leg);
 {float hy=p.y-s.headY,j=(float)exp(-sq((hy-.025f)/.045f))*k,c=(float)exp(-sq((hy-.085f)/.040f))*k,b=(float)exp(-sq((hy-.145f)/.045f))*k,front=sm(.02f,.09f,p.z);ax*=1+s.f[0]*j+s.f[1]*c+s.f[2]*b;z+=front*(s.f[3]*j+s.f[4]*c+s.f[5]*b);y-=s.f[6]*j;}
 float q=mix(s.hipY,s.neckY,.30f),bump=(float)exp(-sq((p.y-q)/.13f))*(1-arm);z+=s.belly*bump*sm(-.02f,.10f,p.z);ax*=1+s.belly*1.5f*bump;
 float t=sm(s.hipY,mix(s.hipY,s.neckY,.7f),p.y),side=mix(mix(s.hips,s.shoulders,t),s.head,k),x=mn(ax,s.shX)*side+mx(0,ax-s.shX)*mix(side,s.arms,arm);
 return{sg*x,mn(y,s.hipY)*s.legs+(clamp(y,s.hipY,s.neckY)-s.hipY)*s.trunk+(clamp(y,s.neckY,s.headY)-s.neckY)*s.neck+mx(0,y-s.headY)*s.head,z*mix(mix(s.deep,s.limb,leg),s.head,k)*(1-arm)+z*arm};}
struct Look_{float tone[3]={1,1,1},rot=0,mouth=0,hands=0,weave=0,dye=.3f,wear=0,bald=0,hair=0;}; // skin, how far gone, blood on mouth and hands, pattern of the cloth
}
