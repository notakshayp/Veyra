  // Geometry only. Compare the stock, support hand and eye on the same tick.
  for(int gun=0;gun<armed::gunsN;gun++){
   base(1);armed::next_=gun;armed::bring(true);
   for(int ads=0;ads<2;ads++){
    armed::wantAim=ads;
    for(int i=0;i<(ads?42:120);i++)::tick(1/60.f);
    auto G=armed::root*armed::pose[0];
    if(ads){
     // Project the actual skinned triangles, including the support thumb.
     // A correctly aligned sight transform alone can still hide a target.
     armed::place();
     auto clear=[&](auto&mesh,auto&indices,auto&piece,const float*mat){
      std::vector<V3> pos(piece.nv);
      for(int i=0;i<piece.nv;i++){
       auto&v=mesh[piece.base+i];V3 p{0,0,0};
       for(int j=0;j<4;j++)if(v.share[j]){
        const float*m=mat+12*v.bone[j];
        auto q=[&](int k){return m[k]*v.x+m[k+1]*v.y+m[k+2]*v.z+m[k+3];};
        p=p+V3{q(0),q(4),q(8)}*(v.share[j]/255.f);
       }
       pos[i]=p;
      }
      auto crossZ=[](V3 a,V3 b){return a.x*b.y-a.y*b.x;};
      for(int i=piece.first;i<piece.first+piece.ni;i+=3){
       V3 a=pos[indices[i]-piece.base],b=pos[indices[i+1]-piece.base],c=pos[indices[i+2]-piece.base];
       if(a.z>-.015f||b.z>-.015f||c.z>-.015f)continue;
       float u=crossZ(a,b),v=crossZ(b,c),w=crossZ(c,a);
       if((u>0&&v>0&&w>0)||(u<0&&v<0&&w<0))return false;
      }
      return true;
     };
     bool open=true;
     for(auto&p:armed::parts)if(!strncmp(p.name,armed::guns[gun].parts,strlen(armed::guns[gun].parts)))
      open&=clear(armed::verts,armed::index_,p,armed::bones);
     for(auto&p:pieces_)if(p.group==2||p.group==4)open&=clear(vtx,idx,p,viewMats);
     check(open,"hands and sights leave the centre ray clear");
    }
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
   for(auto&b:armed::bits)if(b.age==0&&b.kind==1&&b.length>1){
    V3 tail=b.p-armed::unit(b.v)*b.length;
    check(size(tail-armed::flashPlace)<.001f&&size(b.v)*b.life<=size(b.n-b.p)+.002f,
      "tracer starts at the flashed muzzle and ends by the impact");
   }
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
