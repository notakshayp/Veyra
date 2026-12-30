// The camera plays the game at a fixed 60 Hz. Exactly 800 stereo frames per tick.
foley::voices("assets/horde/voices.bin");foley::gunfire("assets/armed/shots.bin");
loadField("assets/field");loadBoots("assets/field");while(!foley::ready.load())std::this_thread::sleep_for(std::chrono::milliseconds(10));
raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);
raid::lengthOf=[](int id){return foley::spokenReady[id].load()?foley::spoken[id].size()/48000.f:0.f;};
base(1);raid::quick=true;raid::begin();raid::quick=false;raid::hush();
armed::V3 pocket=raid::atCamp({raid::lying[0].x,0,raid::lying[0].z+1.1f});
player.x=pocket.x;player.z=pocket.z;resetMotion();
armed::V3 target=raid::pegPose(0).p-armed::V3{player.x,eyeHeight,player.z};
player.yaw=atan2(target.x,-target.z);player.pitch=atan2(target.y,len(target.x,target.z));
player.quality=1;raid::director.start(raid::Build,4);raid::director.big=true;
bool contact=getenv("CONTACT")||(desktop&&![NSFileManager.defaultManager fileExistsAtPath:@"build/signal.flag"]);
auto&dd=raid::director;std::vector<float> times;int peak=0,visible=0,runPeak=0;
std::vector<unsigned char> frame(width*height*4);
FILE *pic=fopen("build/look/pixels.rgba","wb"),*snd=fopen("build/look/mix.pcm","wb");
if(!pic||!snd)fail("cannot open capture");
for(int f=0;f<(contact?1860:1620);f++)@autoreleasepool{
 if(f==2){raid::say(raid::Boat4,false);raid::say(raid::Boat5,false);dd.start(raid::Calm,35);}
 if(f==34&&!raid::use())fail("weapon out of reach");
 if(f==35){raid::phase=raid::Crossing;player.pitch=-.08f;player.yaw=atan2(raid::ruby.x-player.x,player.z-raid::ruby.z);}
 if(contact){
  if(f==510){
   horde::clear();raid::hush();raid::phase=raid::Crossing;arrive(3);
   player.hour=17.6f;dd.start(raid::Surge,42);dd.big=true;lampOn=true;
  }
  if(f>526)steady(f,7.5f,true);
  if(armed::charge==armed::fullCharge&&raid::tide.cool<=0){
   int close=0;for(auto&z:horde::zed)close+=raid::lives(z)&&z.away<5;
   if(close>=3&&raid::releaseWave())printf("Breakwater %.2f hit %d, charge %d\n",f/60.f,raid::tide.struck,armed::charge);
  }
 }else{
 if(f==480){
  horde::clear();raid::hush();raid::phase=raid::Crossing;
  player.x=raid::ruby.x+9;player.z=raid::ruby.z+2;startBelow=true;resetMotion();
  player.yaw=atan2(-9.f,2.f);player.pitch=atan2(raid::ruby.y+2.3f-eyeHeight,9.22f);
  lampOn=true;dd.start(raid::Calm,31);raid::said[raid::Near1]=raid::said[raid::Mouth1]=raid::said[raid::Mouth2]=true;
 }
 if(f==481&&raid::phase!=raid::Heart)fail("did not enter hall");
 if(f==940||f==1060){
  int k=f==940?0:1;auto p=raid::ruby+raid::seams[k];
  raid::hitSeam(k,p,{-1,0,0},2500);
 }
 if(f>1130)steady(f,6.8f,true);
 }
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
printf("best chain %d, releases %d, headshots %d, rounds %d\n",horde::response.best,raid::tide.casts,horde::heads,armed::shots);
printf("peak hunting %d, sight cone %d, running in cone %d, killed %d\n",peak,visible,runPeak,horde::killed);
if(!times.empty())printf("GPU median %.2f p95 %.2f ms\n",times[times.size()/2],times[times.size()*95/100]);
puts("CAPTURE COMPLETE");return 0;
