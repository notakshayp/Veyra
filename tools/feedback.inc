  {
   using Result=horde::Response;
   auto oldRoute=route;auto oldDice=armed::dice;
   int kills=horde::killed,heads=horde::heads,charge=armed::charge;
   bool settled=true;
   for(int w=0;w<armed::gunsN;w++)
    settled&=armed::dispersion(w,0,false,1,0)==0&&armed::dispersion(w,3,false,0,1)>0;
   say_(settled,"settled sights put the first ray on centre for all weapons");
   say_(combatCue(),"the combat overlay is active after pickup");
   auto cleanView=[](){
    auto& h=horde::response;auto saved=h;countM=0;drawCombat();int with=countM;
    h=Result{};countM=0;drawCombat();h=saved;return countM==with;
   };
   auto*target=place_(7);
   auto&hit=horde::response;
   V3 d{0,0,-1},origin=horde::headTop(*target)-d*100;
   horde::shot(origin,d,90,true);hit.finish(.016f);
   say_(hit.marker==Result::None&&lives(*target),"cover stops the shot before the target at 100 m");
   horde::shot(origin+V3{2,0,0},d,120,true);hit.finish(.016f);
   say_(hit.marker==Result::None&&lives(*target),"no marker on a distant miss");
   horde::shot(origin,d,120,true);hit.finish(.016f);
   say_(hit.marker==Result::Headshot&&!lives(*target),"confirmed headshot at 100 m");
   {bool was=cam::wanted;cam::wanted=false;say_(cleanView(),"no overlay on a confirmed hit in clear view");cam::wanted=was;}
   { // every number of the camera, and what a look is
    bool fits=true;for(int k=0;k<cam::Looks;k++)for(int i=0;i<cam::Dials;i++)fits&=cam::look_[k][i]>=cam::knob[i].lo-1e-4f&&cam::look_[k][i]<=cam::knob[i].hi+1e-4f&&absf(cam::snap(i,cam::look_[k][i])-cam::look_[k][i])<cam::knob[i].step*.3f;say_(fits,"every look can be reached with its sliders");
    float keep[cam::Dials];memcpy(keep,cam::dial,sizeof keep);bool named=true;for(int k=0;k<cam::Looks;k++){cam::wear(k);named&=cam::lookNow()==k;}cam::dial[cam::Flare]=1.9f;named&=cam::lookNow()==cam::Looks;say_(named,"a look knows its name, and one changed is your own");
    // Port adds up to five degrees when the sight is lowered. The field
    // mount reports the unmodified dial value at every curvature.
    int mount=views::selected;views::selected=0;
    bool wide_=true;for(float c:{0.f,1.f,2.f}){cam::dial[cam::Curve]=c;cam::dial[cam::Fov]=100;float a,b,d;bend(a,b,d);float r=float(width)/height,q=r*r/(1+r*r),seen=atanf(camLens()*r*(a+b*q+d*q*q))*360/PI;wide_&=absf(seen-100)<.6f;}say_(wide_,"the field of view is what it says at any curve");
    views::selected=views::defaultMount;
    cam::dial[cam::Fov]=100;cam::dial[cam::Curve]=.9f;
    if(views::port()){
     float a,b,c;bend(a,b,c);float r=float(width)/height,q=r*r/(1+r*r);
     float seen=atanf(camLens()*r*(a+b*q+c*q*q))*360/PI;
     say_(absf(seen-(105-5*views::iron))<.6f,"Port glass widens the field until sighted");
    }
    views::selected=mount;
    bool stable=true;
    for(int look=0;look<cam::Looks;look++){
     cam::wear(look);float a,b,c;bend(a,b,c);
     // At 40% of the diagonal radius, central magnification changes by <3%.
     stable&=a>0&&b>=0&&c>=0&&absf(a+b+c-1)<.0001f;
     stable&=(b*.16f+c*.0256f)<.03f*a;
    }
    say_(stable,"all camera presets keep a stable centre and reach the full corner");
    float s60,s120;cam::dial[cam::Shutter]=4;s60=cam::open(1/60.f)/60;s120=cam::open(1/120.f)/120;say_(absf(s60-1/125.f)<1e-5f&&absf(s120-1/125.f)<1e-5f,"the shutter stays open as long at any frame rate");
    say_(dialsText().find("Shutter speed 1/125")!=std::string::npos&&dialsText().find("Film grain")!=std::string::npos,"the numbers can be copied out");memcpy(cam::dial,keep,sizeof keep);
   }
   {float was=comicWanted;cycle(RowComic,1);bool flips=comicWanted!=was&&strcmp(valueOf(RowComic,(char*)std::string(64,0).data()),was>0?"Anime":"Realistic")!=0;cycle(RowComic,1);say_(flips&&comicWanted==was,"the art style switches there and back");}
   {bool all=true;for(int w=0;w<armed::gunsN;w++)if(w!=armed::flame)all&=armed::armed_have(w)&&armed::nth(w)==w;say_(all,"every gun is carried, each on its own number");say_(!armed::armed_have(armed::flame)&&!armed::there(armed::flame),"the flamethrower cannot be equipped");}
   { // marks are taken with a pointer
    auto save=gifts::self();auto hand_=raid::hand;auto& b=gifts::self();b.pending=true;b.option[0]=0;b.option[1]=1;b.option[2]=2;int n=b.offered();float s,g,y;spread_(s,g,y);bool right=n>1;for(int i=0;i<n;i++)right&=markAt(ux*.5f+(i-(n-1)*.5f)*g,y)==i;
    right&=markAt(4,y)==-1&&markAt(ux*.5f,uy-3)==-1;say_(right,"the pointer finds each mark and nothing between them and the rim");
    raid::hand.sent=-1;raid::pointAt(n-1);int f=int(clamp((raid::hand.lean*.5f+.5f)*n,0,n-.01f));say_(raid::hand.focus==n-1&&f==n-1,"the mark under the pointer is the one lit");raid::pointAt(-1);say_(raid::hand.focus==n-1,"leaving a mark forgets nothing");
    gifts::self()=save;raid::hand=hand_;
   }
   { // the hands lead and the chest follows
    bool was=cam::wanted;float ease_=easeTop,yaw_=player.yaw,pitch_=player.pitch;easeTop=mn(easeTop,.9f);cam::wanted=true;cam::freeX=cam::freeY=0;bool menu_=menu;menu=0;
    if(worn()){say_(cleanView(),"nothing drawn over the body view when a round lands");}
    if(armed::strapped()&&!armed::busy()){
     float y0=player.yaw;V3 before=unit(armed::aimed());look(300,0);float want=300*player.sensitivity*mix(1.f,aimZoom*.86f,armed::aim)*horde::cling();
     say_(absf(player.yaw+cam::freeX-y0-want)<1e-4f&&cam::freeX>0,"the hands take their share of the mouse and none is lost");
     say_(armed::size(unit(armed::aimed())-before)>.01f,"the barrel answers the mouse in the same frame");
     V3 at=unit(armed::aimed());float far_=0;for(int i=0;i<90;i++){armed::followHands(1/60.f);far_=mx(far_,armed::size(unit(armed::aimed())-at));}
     say_(far_<.004f&&absf(cam::freeX)<.002f,"the chest comes round and the aim stays where it was put");
     float end[2];for(int k=0;k<2;k++){player.yaw=y0;cam::freeX=.06f;int n=k?60:15;for(int i=0;i<n;i++)armed::followHands(.5f/n);end[k]=cam::freeX;}
     say_(absf(end[0]-end[1])<1e-4f,"the chest follows the same at 30 and at 120 frames a second");
     cam::dial[cam::Free]=0;cam::freeX=0;y0=player.yaw;look(100,0);say_(cam::freeX==0&&player.yaw!=y0,"free aim at nothing leaves an ordinary mouse");cam::dial[cam::Free]=1;
    }else say_(false,"body view ready for the aiming checks");
    cam::freeX=cam::freeY=0;cam::wanted=was;easeTop=ease_;player.yaw=yaw_;player.pitch=pitch_;menu=menu_;
   }
   hit.finish(.30f);horde::shot(origin,d,120,true);hit.finish(.016f);
   say_(hit.marker==Result::None,"a corpse cannot issue another marker");
   target=place_(7);V3 chest=target->b[horde::Chest].p;
   target->hp=250;
   horde::shot(chest-d*80,d,90,true);hit.finish(.016f);
   say_(hit.marker==Result::Body&&target->hp<250&&lives(*target),"body hit at 80 m");
   {auto base=*target,jolt=base;float travel=0;
    for(int i=0;i<12;i++){travel+=dot(d,horde::recoilStep(jolt.kick,1.f/60));jolt.kick.age+=1.f/60;}
    auto pellet=*target;V3 push=pellet.kick.dir;float power=pellet.kick.power;
    horde::reactToHit(pellet,horde::LUp,chest,{-1,0,0},1.5f);
    say_(dot(push,pellet.kick.dir)>.99f&&power==pellet.kick.power,"a simultaneous pellet cannot stack or reverse a reaction");
    jolt.kick.age=.074f;base.kick.age=1;horde::pose(base,1.f/60);horde::pose(jolt,1.f/60);
    say_(travel>.065f&&travel<.34f&&dot(d,jolt.b[horde::Head].p-base.b[horde::Head].p)>.02f,"body hit drives the root and throws the head back");
   }
   target->hp=1;horde::shot(chest-d*80,d,90,true);hit.finish(.016f);
   say_(hit.marker==Result::Kill&&!lives(*target),"fatal body hit reported internally");
   horde::clear();countM=0;
   gifts::Build check;
   for(int n=0;n<90;n++)check.gain(gifts::unitKill);
   check.progressOffer(.1f,true);
   int earned=0;for(int t:gifts::threshold)earned+=90>=t;
   say_(check.pending==1&&earned==6,"90 kills on any weapons bring six visions, one at a time");
   auto ticket=check.serial;
   say_(check.choose(ticket,2)&&!check.choose(ticket,0)&&check.level==1,"duplicate choice ignored");
   check.progressOffer(gifts::pickGap-1,true);say_(!check.pending,"there is always play between two visions");
   horde::killed=kills;horde::heads=heads;armed::charge=charge;armed::mastery=0;
   route=oldRoute;updateReload();armed::dice=oldDice;
  }
