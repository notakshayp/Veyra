// clang++ -O3 -std=c++17 bootstest.cpp -o build/boots/test && build/boots/test
#include "src/fieldaudio.h"
#include "src/boots.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
void exercise(const char* label,int start,bool moving,bool run,bool wet,bool wade=false,bool stress=false){
 arrive(start);
 player.volume=stress?1.f:.48f;player.rain=wet?1.f:0;player.wet=player.rain;
 player.wind=wet?.97f:.35f;
 if(wade)while(ground(player.x,player.z)>-.24f&&player.x<0)player.x+=.08f;
 keys['W']=moving;keys[16]=run;
 const int seconds=20;
 int steps=foot,initial=boots::bus.total;
 double energy=0;
 int peak=0,near=0,seen[2]={};
 float earth=0,under=0;
 for(int i=0;i<seconds*60;++i){
  if(wade)player.yaw=clamp(4.f*(ground(player.x,player.z)+.3f),-.9f,.9f);
  if(stress&&i%43==0)arrive((i/43)%6);
  updateWalk(1.f/60);syncSound(1.f/60,false);
  short block[1600];
  for(int j=0;j<2;j++){
   int n=j?681:119;short* p=block+(j?238:0);
   sound(p,n);fieldMix(p,n);bootsMix(p,n);
   if(soundscape::bootOnset>=0){
    assert(soundscape::bootOnset<64);
    auto& voice=boots::bus.voices[(boots::bus.next+3)&3];
    seen[0]|=1<<voice.a;seen[1]|=1<<voice.b;
    earth+=sq(voice.stone);under+=soundscape::engine.c[soundscape::Wading];
   }
  }
  for(short sample:block){int s=abs((int)sample);peak=std::max(s,peak);near+=s>=32767;energy+=double(s)*s;}
 }
 int fired=boots::bus.total-initial;
 printf("%-12s %3d contacts, %2d + %2d takes, %3.0f%% grit  %3.0f%% wading   RMS %.2f dBFS peak %.2f clips %d\n",
  label,fired,__builtin_popcount(seen[0]),__builtin_popcount(seen[1]),100*earth/std::max(1,fired),100*under/std::max(1,fired),
  10*log10(energy/(seconds*96000.0*32768*32768)),20*log10(peak/32768.),near);
 assert(!near&&fired==foot-steps);if(!moving)assert(!fired);
 if(fired>=32)assert(seen[0]==65535&&seen[1]==65535);
}
// A moving swimmer should displace water without firing shoes. Waiting
// or pausing should let the last wake decay, including after a fast swim.
void swimming(float x,float z){
 using namespace soundscape;
 arrive(2);player.x=x;player.z=z;player.yaw=0;
 player.rain=player.wet=0;player.wind=.4f;player.volume=.48f;
 keys['W']=false;keys[16]=false;
 auto &field=fieldaudio::mixer;
 int initial=boots::bus.total,steps=foot,strokes=0;
 for(int frame=0;frame<720;frame++){
  bool pause=frame>=420&&frame<540;
  keys['W']=frame>=120&&frame<540;
  keys[16]=frame>=300&&frame<540;
  if(!pause)updateWalk(1.f/60);
  assert(swimBlend(waterAt(player.x,player.z)-ground(player.x,player.z))==1);
  syncSound(1.f/60,pause);
  short s[1600];
  int old=field.voice;
  sound(s,800);fieldMix(s,800);bootsMix(s,800);
  if(field.voice!=old){
   assert(frame>=120&&frame<480);
   ++strokes;
  }
  if(frame>=510)for(auto &wash:field.wakes)assert(wash.age>=wash.duration);
 }
 assert(strokes>=3&&foot==steps&&boots::bus.total==initial);
 printf("%s swim  %d wakes, zero shoe contacts. Pausing and stopping let the wake decay.\n",waterAt(x,z)>0?"Tarn":"Sea",strokes);
}
int main(){
 makeWorld();loadField("assets/field");
 loadBoots("missing");assert(!soundscape::hasBoots);
 loadBoots("assets/field");assert(soundscape::hasBoots);
 printf("Recording bitmask %u\n",soundscape::fieldMask);
 exercise("meadow",3,true,false,false);
 exercise("stone",5,true,false,false);
 exercise("beach",1,true,false,false);
 exercise("wading",1,true,false,false,true);
 exercise("rain",3,true,true,true);
 exercise("still",2,false,false,false);
 exercise("stress",0,true,true,true,false,true);
 swimming(LX,LZ);
 swimming(425,2010);
}
