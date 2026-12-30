  // Geometry only. Compare the stock, support hand and eye on the same tick.
  for(int gun=0;gun<armed::gunsN;gun++){
   base(1);armed::next_=gun;armed::bring(true);
   for(int ads=0;ads<2;ads++){
    armed::wantAim=ads;
    for(int i=0;i<(ads?42:120);i++)::tick(1/60.f);
    auto G=armed::root*armed::pose[0];
    auto elbow=[](int arm){auto u=near__[arm+Up1].p-near__[arm+Fore1].p,v=near__[arm+Hand].p-near__[arm+Fore1].p;
     return acosf(clamp(armed::dot(armed::unit(u),armed::unit(v)),-1,1))*57.29578f;};
    auto target=(armed::root*armed::pose[bars[gun].bone]).at(clasps[gun].wrist);
    V3 hand=near__[ArmL+Hand].p+anchor-V3{player.x,eyeHeight,player.z};
    float error=size(armed::toWorld(target)-hand);
    auto sight=G.at(armed::guns[gun].sight);
    snprintf(say,sizeof say,"%s %s: support %.2f mm off target, elbow angles %.1f/%.1f, external reach error %.2f mm",
      armed::guns[gun].name,ads?"aim":"ready",error*1000,elbow(ArmL),elbow(ArmR),farHand*1000);
    check(error<.003f&&farHand<.012f&&elbow(ArmL)>72&&elbow(ArmL)<165&&elbow(ArmR)>45&&elbow(ArmR)<165,say);
    if(ads)check(sight.x*sight.x+sight.y*sight.y<.003f*.003f,"sights align within 3 mm of view axis");
   }
   armed::trigger(true);::tick(.040f);armed::trigger(false);
   bool liveFlash=false;for(const auto&b:armed::bits)liveFlash|=b.kind==4&&b.age==0;
   check(armed::flashNow>.1f&&liveFlash,"first muzzle flash survives a 40 ms frame");
   ::tick(.04f);check(armed::flashNow<=.001f,"muzzle light decays after the shot");
   armed::wantAim=false;
   for(int i=0;i<80;i++)::tick(1.f/60);
   armed::reload();
   bool released=false,filled=false;
   for(int i=0;i<240;i++){
    ::tick(1.f/60);
    released|=armed::act==armed::Reloading&&claspIs<.1f;
    filled|=armed::refill>.8f;
   }
   check(released&&filled&&claspIs>.99f&&armed::rounds[gun]>=armed::guns[gun].mag,
     "support hand frees during reload, returns after refill");
  }
  armed::next_=0;
