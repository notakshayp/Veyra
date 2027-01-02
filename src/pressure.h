#pragma once
// A display callback can arrive late even on a light frame. Match the CPU
// work before submission to the older command buffer retired by RAKT.
// Keep the quality decisions out of simulation, input and collision.
struct FramePressure {
 bool shadows=false,detail=false;
#ifdef VEYRA_RAKT
 uint64_t samples[36]={};
 unsigned used=0,spare=0;
 double previousCpu=0;
 void observe(double interval,double cpu,double gpu,bool playing){
  if(!playing){*this=FramePressure();return;}
  double completed=previousCpu;previousCpu=cpu;
  if(!(interval>0&&interval<.1&&completed>0&&completed<.25&&gpu>0&&gpu<250)){
   used=spare=0;return;
  }
  samples[used++]=uint64_t(interval*1e6+.5);
  samples[used++]=uint64_t(completed*1e6+.5);
  samples[used++]=uint64_t(gpu*1000+.5);
  if(used<36)return;
  used=0;
  const unsigned hit=veyra_pressure(samples,36);
  // Twelve samples per decision. Wait for ~3 s of consistently spare
  // capacity before restoring either pass, even after a brief hitch.
  if(hit&1)shadows=true;
  if(hit&2)detail=true;
  if(hit!=4)spare=0;
  else if(++spare>=15){shadows=detail=false;spare=0;}
 }
#endif
};
static FramePressure pressure;

// The Balanced bodycam has two more existing working sizes available
// when the GPU cannot maintain the display cadence. Count actual frame
// gaps, ignoring startup, menus and sleeps. A slow queue alone is normal.
struct DisplayBudget {
 double previous=0;
 unsigned frames=0,late=0,spare=0,level=0;
 float work=0;
 void observe(double at,float gpuMs,bool active){
  if(!active){*this=DisplayBudget();return;}
  if(at<=previous)return;
  double dt=at-previous;previous=at;
  if(dt>.1){frames=late=spare=0;work=0;return;}
  late+=dt>.021;work+=gpuMs;
  if(++frames<30)return;
  if(late>=2&&work>frames*16.f){
   if(level<2)++level;
   spare=0;
  }else if(!late&&work<frames*14.f){
   // Twelve clean seconds before spending the saved time again.
   if(level&&++spare>=24){--level;spare=0;}
  }else spare=0;
  frames=late=0;work=0;
 }
};
