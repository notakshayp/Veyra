#pragma once
// This target only exists with FIELD_TEST. No cursor capture, saves or player files.
// The same simple driver as the film camera, on the actual display link.
static bool fightFrame(double clock,float dt){
 static double started=0,window=0,last=0;
 static int f=0,peak=0,runners=0,shots=0,windows=0;
 static std::vector<float> gaps,gpuTimes;
 if(!started){
  record(@"Balanced with adaptive detail, scripted play. Silent output after mixing.");
  menu=0;firstWalk=false;player.quality=1;raid::quick=true;raid::begin();raid::quick=false;
  if(!raid::on){record(@"FAIL mission did not start");return true;}
  armed::take(0);raid::phase=raid::Crossing;arrive(3);player.quality=1;
  started=window=clock;player.hour=17.5f;record(@"FIGHT START 30s warmup + 10 x 60s");
 }
 menu=0;auto&D=raid::director;
 if(D.beat!=raid::Surge){D.start(raid::Surge,65);D.big=true;}
 if(D.grab>0)raid::use();
 if(player.hour>18.32f)lampOn=true;
 horde::health=100;steady(f++,7,true);
 if(armed::charge==armed::fullCharge&&raid::tide.cool<=0)raid::releaseWave();
 gpu::readAt=CACurrentMediaTime();tick(dt);display();
 if(last>0){gaps.push_back((clock-last)*1000);gpuTimes.push_back(gpu::gpuMs);}
 last=clock;peak=std::max(peak,raid::hunting);
 int count=0;for(auto&z:horde::zed)if(raid::lives(z)&&z.going>3.3f&&horde::canSee(z.p.x,z.p.y+1.6f,z.p.z))++count;
 runners=std::max(runners,count);
 double seconds=clock-window;
 if(seconds>=(windows?60:30)&&!gaps.empty()){
  std::sort(gaps.begin(),gaps.end());std::sort(gpuTimes.begin(),gpuTimes.end());int n=(int)gaps.size();
  record([NSString stringWithFormat:@"Fight %d %.2f s %dx%d -> %dx%d, %.2f fps, dt %.2f/%.2f/%.2f ms, GPU %.2f/%.2f ms, hunters %d running in cone %d shots %d heat %d",windows,seconds,rw,rh,width,height,n/seconds,gaps[n/2],gaps[n*95/100],gaps[n*99/100],gpuTimes[n/2],gpuTimes[n*95/100],peak,runners,armed::shots-shots,thermal]);
  record(glassReport(window));shots=armed::shots;window=clock;gaps.clear();gpuTimes.clear();peak=runners=0;
  if(++windows>10){record(@"FIGHT END");return true;}
 }
 return false;
}
