// A short film played by the game itself: six weapons, a card taken, what it does.
// Frames come from the game's own framebuffer and sound from its own mixer.
if(getenv("SHOW")){
 using namespace raid;namespace g=gifts;
 foley::voices("assets/horde/voices.bin");foley::gunfire("assets/armed/shots.bin");loadField("assets/field");loadBoots("assets/field");while(!foley::ready.load())usleep(10000);
 raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);raid::lengthOf=[](int id){return foley::spokenReady[id].load()?foley::spoken[id].size()/48000.f:0.f;};
 char cmd[900];snprintf(cmd,sizeof cmd,"ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s %dx%d -r 30 -i - -vf vflip -c:v h264_videotoolbox -b:v 7M -pix_fmt yuv420p '%s/show.mp4'",width,height,outDir.c_str());
 FILE* pic=popen(cmd,"w");FILE* snd=fopen((outDir+"/show.pcm").c_str(),"wb");if(!pic||!snd)fail("cannot open the film");
 std::vector<unsigned char> px(size_t(width)*height*4);int F=0;player.volume=.8f;
 auto one=[&]{@autoreleasepool{g::self().hp=horde::health=100;horde::hurt=horde::sting=0;horde::sinceHurt=9;director.grab=0;::tick(1/60.f);short b[1600]={};sound(b,800);fieldMix(b,800);bootsMix(b,800);fwrite(b,2,1600,snd);
  if(F++%2==0){display();glFinish();glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,px.data());fwrite(px.data(),1,px.size(),pic);}}};
 auto scene=[&](int gun,float hour,const char* name){printf("%5.1f s  %s\n",F/60.f,name);fflush(stdout);base(1);quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;horde::clear();for(auto& d:dens)d.n=0;armed::have[gun]=true;armed::next_=gun;armed::take(gun);armed::now=armed::next_=gun;armed::rest(.001f);armed::fade=1;armed::man::placed=false;
  director=Director();director.start(Calm,500);memset(said,1,sizeof said);player.volume=.8f;player.hour=hour;player.cloud=.45f;V3 p=atCamp({4.5f,0,3});player.x=p.x;player.z=p.z;resetMotion();player.yaw=atan2(pad.x-player.x,player.z-pad.z);player.pitch=-.04f;for(int i=0;i<14;i++){step();}iris();};
 auto people=[&](int n,float near_,float wide){float s=sinf(player.yaw),c=cosf(player.yaw);int made=0;for(int i=0;i<900&&made<n;i++){float d=near_+i*.10f,o=wide*sinf(i*2.39996f);V3 p{player.x+s*d+c*o,0,player.z-c*d+s*o};if(!raid::free_(p.x,p.z))continue;bool ok=true;for(auto& z:horde::zed)if(raid::lives(z)&&len(z.p.x-p.x,z.p.z-p.z)<1.5f)ok=false;if(ok)if(auto* z=raid::spawn(p.x,p.z)){z->mind.mood=horde::Hunt;z->mind.since=0;z->mind.memory=99;z->mind.heard=me();z->yaw=atan2(player.x-z->p.x,z->p.z-player.z);made++;}}};
 auto fight=[&](float seconds,float quick_){for(int i=0;i<int(seconds*60);i++){for(auto& z:horde::zed)if(raid::lives(z)&&z.mind.mood==horde::Hunt){z.mind.since=0;z.mind.heard=me();}steady(i,quick_,false);one();}armed::wantFire=armed::wantAim=false;};
 auto wait_=[&](float s){for(int i=0;i<int(s*60);i++)one();};
 auto real=[&](float seconds,float quick_,bool shoots,bool moves=false){for(int i=0;i<int(seconds*60);i++)@autoreleasepool{for(auto& z:horde::zed)if(raid::lives(z)&&z.mind.mood==horde::Hunt){z.mind.since=0;z.mind.memory=99;z.mind.heard=me();}
   static int looked=0;if(g::self().pending&&seconds>1){if(++looked==105){raid::hand.lean=.7f;}if(looked>150&&raid::hand.ready()){raid::visionClick();looked=0;}}else looked=0;if(shoots&&!raid::visionOpen())steady(i,quick_,moves);else armed::wantFire=armed::wantAim=false;if(g::self().hp<45)g::self().hp=45;director.grab=0;
   ::tick(1/60.f);short b[1600]={};sound(b,800);fieldMix(b,800);bootsMix(b,800);fwrite(b,2,1600,snd);if(F++%2==0){display();glFinish();glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,px.data());fwrite(px.data(),1,px.size(),pic);}}
  armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);};
 if(getenv("MEET")){
  scene(0,14.8f,"standing, then they hear you");people(9,6,4);for(auto&z:horde::zed)if(raid::lives(z)){z.mind.mood=horde::Rest;z.mind.t=9;}for(int i=0;i<150;i++)@autoreleasepool{one();}
  scene(0,15.6f,"running at you");people(30,34,12);real(6.f,6,false);scene(0,16.6f,"fighting them");people(26,22,10);real(9,7,true);
  scene(4,20.8f,"in the headlight");lampOn=true;people(18,16,6);real(8,6.5f,true);pclose(pic);fclose(snd);printf("%5.1f s  end\nproof complete\n",F/60.f);return 0;}
 scene(0,17.35f,"the old beach, the M4 in hand");real(2.5f,8,false);
 scene(0,17.2f,"they come: running, spreading, dodging");people(26,30,13);real(9,6.5f,true);
 scene(4,17.2f,"let them get close");people(14,17,7);real(1.8f,6,false);real(6,4.5f,true);
 scene(0,17.6f,"the island shows its marks in the middle of it");people(16,15,8);real(1.6f,7,true);{auto& b=g::self();b.option[0]=g::Inferno;b.option[1]=g::Thunder;b.option[2]=g::Haste;b.pending=1;b.serial=901;hand=Hand();}
 for(int i=0;i<190;i++){if(i==80)hand.lean=-.7f;if(i==130)hand.lean=0;if(i==188)raid::visionClick();real(1/60.f,7,false);}real(1.2f,7,false);printf("       took Thunder %d\n",g::self().rank(g::Thunder));g::self().set(g::Thunder,3);real(5,7.5f,true);
 scene(5,18.0f,"the projector, its needle, and the valve");people(30,12,6);real(9.5f,7,true);
 {scene(0,17.8f,"beside the stone: they follow, by the falls and through the roof");V3 in=hallFloor()+V3{9,0,5};player.x=in.x;player.z=in.z;startBelow=true;resetMotion();lampOn=true;player.yaw=atan2(roofAt.x-player.x,player.z-roofAt.z);player.pitch=.22f;int n=0;for(int i=0;i<80&&n<26;i++){float a=i*2.4f;V3 p=(i%3?roofAt:mouthWay[0])+V3{cosf(a)*(10+i*.2f),0,sinf(a)*(10+i*.2f)};if(waterAt(p.x,p.z)>ground(p.x,p.z)+.4f||slopeAt(p.x,p.z)>1)continue;if(auto*z=raid::spawn(p.x,p.z)){z->p.y=relief(p.x,p.z);z->mind.mood=horde::Hunt;z->mind.since=0;z->mind.heard=me();n++;}}
  for(int i=0;i<12;i++)step();iris();real(5.5f,7,false);real(7,7,true);}
 pclose(pic);fclose(snd);printf("%5.1f s  end\nproof complete\n",F/60.f);return 0;
}
