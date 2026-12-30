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
