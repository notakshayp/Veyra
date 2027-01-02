  // Geometry only. Compare the stock, support hand and eye on the same tick.
  bool plate=false,bulk=false;
  for(auto&p:pieces_){plate|=p.mat==0&&p.group==1;bulk|=webbing(p);}
  check(plate&&!bulk,"chest armor present, external webbing omitted");
  // Include the flare gun. Measure the generated mesh, including its clamp.
  for(int gun=0;gun<=armed::gunsN;gun++){
   const auto& lamp=armed::railLights[gun];
   V3 muzzle=gun==armed::gunsN?V3{0,.055f,.177f}:armed::guns[gun].muzzle;
   bool compact=false;
   for(auto& part:armed::parts)if(!strcmp(part.name,lamp.part)){
    compact=part.nv>0&&part.ni>0&&lamp.glass.x==0&&lamp.railY>lamp.glass.y;
    for(int i=0;i<part.nv;i++){
     auto& v=armed::verts[part.base+i];
     compact&=fabsf(v.x)<=.010f&&v.y<muzzle.y&&v.z<muzzle.z;
    }
   }
   sprintf(say,"%s centred below bore, at most 20 mm wide and behind muzzle",lamp.part);
   check(compact,say);
  }
  for(int gun=0;gun<armed::gunsN;gun++){
   // Only the offline rig check can equip the retired projector.
   gifts::wild=gun==armed::flame;
   base(1);armed::next_=gun;armed::bring(true);
   for(int ads=0;ads<2;ads++){
    armed::wantAim=ads;
    for(int i=0;i<(ads?42:120);i++)::tick(1/60.f);
    auto G=armed::root*armed::pose[0];
    {
     auto beam=armed::weaponLight(false);
     auto mount=armed::railLights[gun];
     bool housing=false;
     for(auto& part:armed::parts)if(!strcmp(part.name,mount.part))housing=part.nv>0&&part.ni>0;
     V3 end=armed::onWeapon(armed::boreTip());
     auto roll=armed::spin(armed::toWorld({0,0,1}),viewRoll);
     V3 forward=roll.turn(armed::unit(end-armed::onWeapon(armed::boreTip()-V3{0,0,1})));
     V3 lens=armed::eyeAt()+roll.turn(armed::onWeapon(mount.glass)-armed::eyeAt());
     check(housing&&size(beam.p-lens)<.001f&&dot(beam.axis,forward)>.999f,
           "lamp is on the rail and parallel to the rendered barrel");
     auto other=armed::weaponLight(true);
     check(dot(other.axis,armed::unit({gunMats[2],gunMats[6],gunMats[10]}))>.999f,"world light follows the actor weapon");
    }
    if(ads){
     // Project the actual skinned triangles, including the support thumb.
     // A correctly aligned sight transform alone can still hide a target.
     armed::place();
     {
      const float*m=gunMats;
      V3 t=armed::guns[gun].sight;
      auto coord=[&](int i){return t.x*m[i]+t.y*m[i+1]+t.z*m[i+2]+m[i+3];};
      V3 axis=armed::unit({m[2],m[6],m[10]});
      V3 delta=bone[Head].at(rightEyeBind-bind[Head])-V3{coord(0),coord(4),coord(8)};
      float err=size(armed::cross(delta,axis));
      sprintf(say,"weapon %d exterior right eye to sight axis %.2f mm",gun,err*1000);
      check(err<.003f&&armed::dot(delta,axis)<0,say);
     }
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
    if(gun==3){
     V3 d=bone[ArmR+Hand].q.turn(bind[ArmR+Finger+6]-bind[ArmR+Hand]);
     V3 u=bone[ArmR+Hand].p-bone[ArmR+Fore1].p;
     float bend=acosf(clamp(armed::dot(armed::unit(d),armed::unit(u)),-1,1))*57.29578f;
     snprintf(say,sizeof say,"shotgun %s firing wrist %.1f degrees",ads?"aim":"ready",bend);
     check(bend<35,say);
    }
    if(ads)check(sight.x*sight.x+sight.y*sight.y<.003f*.003f,"sights align within 3 mm of view axis");
   }
   armed::trigger(true);::tick(.040f);armed::trigger(false);
   bool liveFlash=false;for(const auto&b:armed::bits)liveFlash|=b.kind==4&&b.age==0;
   if(gun==armed::flame)check(armed::flashNow>.1f&&!liveFlash,"projector has continuous light without a ballistic flash");
   else check(armed::flashNow>.1f&&liveFlash,"first muzzle flash survives a 40 ms frame");
   for(auto&b:armed::bits)if(b.age==0){
    if(b.kind==1)check(b.length<.1f,"splinters stay short");
    if(b.kind==13)check(b.length<.5f&&size(b.p-armed::flashPlace)>7.f&&size(b.v)>700.f&&size(b.v)*b.life<=size(b.n-b.p)+.002f,
      "tracer lights downrange and ends by the impact");
   }
   if(gun!=armed::flame){
    int powder=0;bool pulse=false,thin=true;
    for(const auto& b:armed::bits)if(b.localBore){
     if(b.kind==4)pulse=b.size>.05f&&b.life>1.f/60&&b.life<.04f&&b.glow==1;
     if(b.kind==0&&b.length<0){powder++;thin&=b.a<.1f&&b.life<.56f;}
    }
    check(pulse&&thin&&powder>0&&powder<=3,"short barrel pulse and bounded powder density");
    auto matches=[&](V3 tip){
     for(auto& b:armed::bits)if(b.localBore&&b.kind==4)
      return size(b.p-tip)<.001f&&size(b.p-armed::flashPlace)<.001f&&absf(size(b.n)-1)<.001f;
     return false;
    };
    float y=eyeHeight;eyeHeight-=.17f;
    armed::seatFlash(false);
    check(matches(armed::onWeapon(armed::boreTip())),"flash follows a displaced camera");
    eyeHeight=y;
    armed::seatFlash(true);
    V3 v=armed::boreTip();const auto*m=gunMats;
    auto component=[&](int k){return m[k]*v.x+m[k+1]*v.y+m[k+2]*v.z+m[k+3];};
    check(matches(anchor+winch[4].offset+V3{component(0),component(4),component(8)}),
      "exterior flash uses the actor barrel");
    armed::seatFlash(false);
   }
   ::tick(.04f);if(gun==armed::flame)for(int i=0;i<6;i++)::tick(.040f);
   check(armed::flashNow<=.001f,"muzzle light decays after the shot");
   if(gun==3){
    // Sample every frame of the stroke, including the fast return.
    float worst=0,slide=0,offset=0;
    for(int frame=0;frame<52;++frame){
     ::tick(1.f/60);
     auto receiver=armed::pose[0],fore=armed::pose[bars[gun].bone];
     V3 relative=receiver.back().at(fore.p);
     if(!frame)offset=relative.z;
     slide=mx(slide,absf(relative.z-offset));
     V3 target=(armed::root*fore).at(clasps[gun].wrist);
     V3 hand=near__[ArmL+Hand].p+anchor-V3{player.x,eyeHeight,player.z};
     float nearError=size(armed::toWorld(target)-hand);
     if(nearError>.006f)printf("Pump near frame %d, %.2f mm\n",frame,nearError*1000);
     worst=mx(worst,nearError);
     auto*m=gunMats+12*bars[gun].bone;
     V3 w=clasps[gun].wrist;
     auto point=[&](int k){return m[k]*w.x+m[k+1]*w.y+m[k+2]*w.z+m[k+3];};
     float farError=size(bone[ArmL+Hand].p-V3{point(0),point(4),point(8)});
     if(farError>.006f)printf("Pump external frame %d, %.2f mm\n",frame,farError*1000);
     worst=mx(worst,farError);
    }
    snprintf(say,sizeof say,"shotgun slide %.1f mm, worst wrist separation in both views %.2f mm",slide*1000,worst*1000);
    check(slide>.07f&&worst<.006f,say);
   }
   armed::wantAim=false;
   for(int i=0;i<80;i++)::tick(1.f/60);
   if(gun!=armed::flame){
    auto& g=armed::guns[gun];
    for(bool dry:{false,true}){
     auto track=armed::feedTrack(gun,dry);
     auto clip=g.shells?g.reload[1]:dry?g.empty:g.reload[0];
     check(track.in>clip.a&&track.in<=clip.b&&
       (g.shells||(track.out>clip.a&&track.out<track.in))&&
       (!track.release||(track.release>track.in&&track.release<=clip.b)),
       "work and sound markers belong to the active reload cut");
    }
   }
   armed::reload();
   float travel=0;
   bool released=false,filled=false;
   for(int i=0;i<240;i++){
    ::tick(1.f/60);
    travel=mx(travel,size(armed::workAt.at()));
    released|=armed::act==armed::Reloading&&claspIs<.1f;
    filled|=armed::refill>.8f;
   }
   if(gun!=armed::flame)check(travel>.012f&&travel<.105f&&size(armed::workAt.at())<.001f,
     "magazine or shell motion settles back into the grip");
   check(released&&filled&&claspIs>.99f&&armed::rounds[gun]>=armed::guns[gun].mag,
     "support hand frees during reload, returns after refill");
  }
  gifts::wild=false;armed::next_=0;
