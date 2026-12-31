  {
   using Result=horde::Response;
   auto oldRoute=route;auto oldDice=armed::dice;
   int kills=horde::killed,heads=horde::heads,charge=armed::charge;
   bool settled=true;
   for(int w=0;w<armed::gunsN;w++)
    settled&=armed::dispersion(w,0,false,1,0)==0&&armed::dispersion(w,3,false,0,1)>0;
   say_(settled,"settled sights put the first ray on centre for all weapons");
   say_(combatCue(),"the combat overlay is active after pickup");
   countM=0;drawSight();int idleMarks=countM;
   say_(idleMarks==0,"nothing marks the centre of the view until a round lands");
   auto*target=place_(7);
   auto&hit=horde::response;
   V3 d{0,0,-1},origin=horde::headTop(*target)-d*100;
   horde::shot(origin,d,90,true);hit.finish(.016f);
   say_(hit.marker==Result::None&&lives(*target),"cover stops the shot before the target at 100 m");
   horde::shot(origin+V3{2,0,0},d,120,true);hit.finish(.016f);
   say_(hit.marker==Result::None&&lives(*target),"no marker on a distant miss");
   horde::shot(origin,d,120,true);hit.finish(.016f);
   say_(hit.marker==Result::Headshot&&!lives(*target),"confirmed headshot at 100 m");
   {bool was=cam::wanted;cam::wanted=false;countM=0;drawSight();say_(countM==idleMarks+16,"gold split hit marker drawn in the clear view");cam::wanted=was;}
   { // the hands lead and the chest follows
    bool was=cam::wanted;float ease_=easeTop,yaw_=player.yaw,pitch_=player.pitch;easeTop=mn(easeTop,.9f);cam::wanted=true;cam::freeX=cam::freeY=0;bool menu_=menu;menu=0;
    if(worn()){countM=0;int m=countM;drawSight();say_(countM==m,"nothing drawn over the body view when a round lands");}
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
   target->hp=1;horde::shot(chest-d*80,d,90,true);hit.finish(.016f);
   say_(hit.marker==Result::Kill&&!lives(*target),"fatal body hit has its own marker");
   horde::clear();countM=0;
   gifts::Build check;
   for(int n=0;n<90;n++)check.gain(gifts::unitKill);
   check.progressOffer(.1f,true);
   int earned=0;for(int t:gifts::threshold)earned+=90>=t;
   say_(check.pending==1&&earned==4,"90 kills on any weapons bring four visions, one at a time");
   auto ticket=check.serial;
   say_(check.choose(ticket,2)&&!check.choose(ticket,0)&&check.level==1,"duplicate choice ignored");
   check.progressOffer(gifts::pickGap-1,true);say_(!check.pending,"there is always play between two visions");
   horde::killed=kills;horde::heads=heads;armed::charge=charge;armed::mastery=0;
   route=oldRoute;updateReload();armed::dice=oldDice;
  }
