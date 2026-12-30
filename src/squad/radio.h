#pragma once
// One instance per speaker. Decoded Opus PCM, 48 kHz mono, 20 ms blocks.
// The sender gates capture. Only the receiving player hears the radio effect.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace squad {
constexpr int samples=960;
enum class Mode {Muted,Hold,Automatic};
struct Gate {
 int hang=0;
 float floor=.0015f;
 bool transmit(Mode mode,bool pressed,const float* block){
  if(mode!=Mode::Automatic){hang=0;return mode==Mode::Hold&&pressed;}
  float power=0;
  for(int i=0;i<samples;i++)power+=block[i]*block[i];
  float rms=std::sqrt(power/samples);
  if(rms>std::max(.008f,3.1f*floor))hang=12;
  else if(hang)hang--;
  else floor+=.045f*(std::min(.012f,rms)-floor);
  return hang>0;
 }
};
struct Receiver {
 float low=0,high=0,edge=0,volume=0,click=0,noise=0;
 uint32_t rng;
 bool active=false;
 explicit Receiver(uint32_t id):rng(id*31337u+197u){}
 void filter(float* block,bool speaking,bool muted,float amount=.65f){
  if(muted){
   std::fill(block,block+samples,0.f);
   low=high=edge=volume=click=noise=0;active=false;return;
  }
  amount=std::clamp(amount,0.f,1.f);
  if(speaking!=active){click=speaking?.062f:.043f;active=speaking;}
  for(int i=0;i<samples;i++){
   float x=speaking?block[i]:0;
   if(!speaking&&volume<.0001f&&click<.00001f){block[i]=0;low=high=edge=0;continue;}
   volume+=((speaking?1.f:0.f)-volume)*(speaking?.025f:.0028f);
   low+=.36f*(x-low);high+=.031f*(low-high);edge+=.39f*(low-high-edge);
   rng=rng*1664525u+1013904223u;
   float white=float(rng>>8)/8388608.f-1.f;
   noise+=.53f*(white-noise);
   float carrier=noise*(click+.009f*volume);
   click*=.997f;
   float radio=.73f*std::tanh(2.2f*edge)+carrier;
   block[i]=std::clamp(x*volume+amount*(radio-x*volume),-.96f,.96f);
  }
 }
};
}
