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
  armed::take(0);armed::have[armed::flame]=true;raid::phase=raid::Crossing;player.quality=1;
  // The worst moment asked for: four players' worth of crowd and four builds at once.
  {namespace g=gifts;raid::director.soldiers=4;for(int i=0;i<4;i++){auto& b=g::party[i];b.active=true;b.at=raid::me()+armed::V3{float(i*2-3),0,2};}
   auto own=[](int i,int a,int b_,int f){auto& b=g::party[i];b.set(a,3);b.set(b_,3);b.fusion=f;b.level=7;};own(0,g::Inferno,g::Volatile,g::Supernova);own(1,g::Thunder,g::Ricochet,g::ChainReaction);own(2,g::Frostbite,g::Executioner,g::Shatter);own(3,g::Breakwater,g::Hellgate,g::SolarFlare);}
  started=window=clock;player.hour=17.5f;record(@"FIGHT START 30s warmup + 3 x 60s");
 }
 menu=0;auto&D=raid::director;D.soldiers=4;
 {namespace g=gifts;for(int i=1;i<4;i++){auto& b=g::party[i];b.hp=100;b.pending=0;b.at=raid::me()+armed::V3{float(i*2-4)*1.6f,0,1.5f};if(f%(7+i)==0){horde::Zed* z=nullptr;for(auto& q:horde::zed)if(g::hostile(q)&&q.away<30&&int(q.gen%3)==i-1&&(!z||q.away<z->away))z=&q;if(z){auto e=b.at+armed::V3{0,1.6f,0},d=armed::unit(g::core(*z)-e);int keep=armed::now;float harm=armed::harmNow;armed::now=0;armed::harmNow=54;g::owner=i;g::start(e,d,0);horde::shot(e,d,90,true);g::finish(0,++b.events%30==0);g::owner=0;armed::now=keep;armed::harmNow=harm;}}}g::self().hp=100;g::self().pending=0;for(auto& b:g::party)b.progress=0;}
 if(f%1500==750)armed::swap(armed::now==armed::flame?0:armed::flame);
 if(D.beat!=raid::Surge){D.start(raid::Surge,65);D.big=true;}
 // The warm-up ramp and the end of a push are for people. Here it never lets go.
 raid::phase=raid::Crossing;D.time=mx(D.time,900);D.pushed=0;D.spent=false;D.age=mn(D.age,20);
 if(raid::trail.left<60){float a=f*.013f;raid::trail.at=raid::me()+armed::V3{62*cosf(a),0,62*sinf(a)};raid::trail.reach=34;raid::trail.left=400;}raid::trail.ttl=60;
 if(D.grab>0)raid::use();
 if(player.hour>18.32f)lampOn=true;
 horde::health=100;steady(f++,7,true);
 // Backing away for ten minutes ends in the sea, where nobody follows.
 {static armed::V3 post=armed::V3{raid::camp.x,0,raid::camp.z-60};float x=player.x-post.x,z=player.z-post.z,l=len(x,z);if(l>16){player.x=post.x+x*16/l;player.z=post.z+z*16/l;}}
 gpu::readAt=CACurrentMediaTime();tick(dt);display();
 if(last>0){gaps.push_back((clock-last)*1000);gpuTimes.push_back(gpu::gpuMs);}
 last=clock;peak=std::max(peak,raid::hunting);
 int count=0;for(auto&z:horde::zed)if(raid::lives(z)&&z.going>3.3f&&horde::canSee(z.p.x,z.p.y+1.6f,z.p.z))++count;
 runners=std::max(runners,count);
 double seconds=clock-window;
 if(seconds>=(windows?60:30)&&!gaps.empty()){
  std::sort(gaps.begin(),gaps.end());std::sort(gpuTimes.begin(),gpuTimes.end());int n=(int)gaps.size();
  record([NSString stringWithFormat:@"Fight %d %.2f s %dx%d -> %dx%d, %.2f fps, dt %.2f/%.2f/%.2f ms, GPU %.2f/%.2f ms, 1%% low %.1f fps, hunters %d running in cone %d shots %d heat %d",windows,seconds,rw,rh,width,height,n/seconds,gaps[n/2],gaps[n*95/100],gaps[n*99/100],gpuTimes[n/2],gpuTimes[n*95/100],[&]{double s=0;int k=std::max(1,n/100);for(int i=0;i<k;i++)s+=gaps[n-1-i];return 1000.*k/s;}(),peak,runners,armed::shots-shots,thermal]);
  record(glassReport(window));shots=armed::shots;window=clock;gaps.clear();gpuTimes.clear();peak=runners=0;
  if(++windows>3){record(@"FIGHT END");return true;}
 }
 return false;
}
