// The camera plays the game at a fixed 60 Hz. Exactly 800 stereo frames per tick.
foley::voices("assets/horde/voices.bin");foley::gunfire("assets/armed/shots.bin");
loadField("assets/field");loadBoots("assets/field");while(!foley::ready.load())std::this_thread::sleep_for(std::chrono::milliseconds(10));
base(1);raid::quick=true;raid::begin();raid::quick=false;raid::hush();
armed::V3 pocket=raid::atCamp({raid::lying[0].x,0,raid::lying[0].z+1.1f});
player.x=pocket.x;player.z=pocket.z;resetMotion();
armed::V3 target=raid::pegPose(0).p-armed::V3{player.x,eyeHeight,player.z};
player.yaw=atan2(target.x,-target.z);player.pitch=atan2(target.y,len(target.x,target.z));
player.quality=1;raid::director.start(raid::Build,4);raid::director.big=true;
auto&dd=raid::director;std::vector<float> times;int peak=0,visible=0,runPeak=0;
std::vector<unsigned char> frame(width*height*4);
FILE *pic=fopen("build/look/pixels.rgba","wb"),*snd=fopen("build/look/mix.pcm","wb");
if(!pic||!snd)fail("cannot open capture");
for(int f=0;f<1320;f++)@autoreleasepool{
 if(f==2)raid::say(raid::Boat4,false);
 if(f==34&&!raid::use())fail("weapon out of reach");
 if(f==144||f==308||f==472){
  int index=(f-144)/164;auto&p=raid::route.posts[index];
  if(!p.present)fail("missing stop in film");
  horde::clear();raid::phase=raid::Crossing;
  player.x=p.pos.x+6;player.z=p.pos.z+8;resetMotion();player.yaw=atan2(-6.f,8.f);
  player.pitch=atan2(p.pos.y+.9f-eyeHeight,10.f);lampOn=true;
  dd.start(raid::Calm,40);raid::route.stand=-1;
 }
 // Jump in time for the film only. The mission test separately holds each stand.
 if(f==558){dd.start(raid::Surge,42);raid::route.held=18;raid::route.targets=horde::killed-6;}
 if(f==664)raid::chooseRune('1');
 if(f==720){raid::phase=raid::Crossing;arrive(3);player.hour=17.6f;dd.start(raid::Surge,42);dd.big=true;lampOn=true;}
 if(f>735)steady(f,6.8f,true);
 if(dd.grab>0)raid::use();
 horde::health=100;
 tick(1.f/60);short samples[1600]={};sound(samples,800);fieldMix(samples,800);bootsMix(samples,800);
 if(f%2==0){
  display();glFinish();
#ifdef VEYRA_RAKT
  times.push_back(gpu::gpuMs);
#endif
  glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);glPixelStorei(GL_PACK_ALIGNMENT,1);
  glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,frame.data());fwrite(frame.data(),1,frame.size(),pic);
 }
 fwrite(samples,2,1600,snd);
 int seen=0,running=0;
 for(auto&z:horde::zed)if(raid::lives(z)&&z.mind.mood==horde::Hunt&&horde::canSee(z.p.x,z.p.y+1.6f,z.p.z)){
  ++seen;running+=z.going>3.3f;
 }
 peak=std::max(peak,raid::hunting);visible=std::max(visible,seen);runPeak=std::max(runPeak,running);
 if(f%180==0)printf("time %d, active %d, seen %d, shot %d\n",f/60,raid::hunting,seen,armed::shots);
}
fclose(pic);fclose(snd);std::sort(times.begin(),times.end());
printf("peak hunting %d, sight cone %d, running in cone %d, killed %d\n",peak,visible,runPeak,horde::killed);
if(!times.empty())printf("GPU median %.2f p95 %.2f ms\n",times[times.size()/2],times[times.size()*95/100]);
puts("CAPTURE COMPLETE");return 0;
