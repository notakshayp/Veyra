// Offscreen layout check with a simulated roster. No desktop capture.
if(selftest&&!simulate&&getenv("SQUAD_BOARD")){
 // Rows of the camera keep their own names in the build that friends play.
 {bool named=true;for(int q:{PageCamera,PageLens,PagePicture})for(int i:rowsOf(q))if(i!=RowBack)named&=strcmp(labelOf(i,false),"Back")!=0;for(int i=0;i<cam::Dials;i++)named&=!strcmp(labelOf(RowTune+i,false),cam::knob[i].name);puts(named?"PASS camera rows keep their names":"FAIL camera rows keep their names");if(!named)return 1;}

 setup("start");turnTo(PageSquad);squad::selectRow(RowCallsign);
 squad::typeName("Akshay");uiInstant=true;
 for(int i=0;i<4;i++)step();
 save("squad-name");
 squad::finishName(true);sel=RowForward;step();save("tunnel-menu");
 squad::showGuide();step();save("tunnel-guide");
 squad::selectRow(RowBack);base(0);
 if(!squad::link.open(nullptr,true))return 2;
 auto now=squad::seconds();
 const char* names[]={"Akshay","Mira","Dev","Field Scout"};
 for(int i=0;i<4;i++){
  auto& peer=squad::link.peers[i];peer.live=i>0;peer.last=peer.measuredAt=now;peer.rtt=.018*i+.010*i*i;
  squad::scores.names[i]=squad::Callsign::from(names[i]);
  auto& b=gifts::party[i];b.active=true;b.total=38-i*6;b.damageDealt=4215-i*715;
 }
 squad::inMission=true;keyEvent(9,true);
 display();glFlush();save("squad-board");
 keyEvent(9,false);squad::inMission=false;squad::link.stop();return 0;
}
// Two independent game processes. No GPU, input device, speaker or mic.
if(simulate&&getenv("SQUAD_TEST")){
 const char* path=getenv("SQUAD_TEST");bool server=getenv("SQUAD_HOST");
 const char* ending=getenv("SQUAD_END");if(ending)raid::nearPad=true;
 auto check=[](bool good,const char* reason){if(good&&!reason)return;if(!good){if(!reason)reason="somebody dead got up";fprintf(stderr,"FAIL %s\n",reason);exit(2);}printf("PASS %s\n",reason);};
 setbuf(stdout,nullptr);
 auto initial=player;
 if(server){
  // Test the same control path used by the menu without asking the OS
  // for a router mapping, a microphone, or a live network.
  if(!squad::TailInterface::current().valid()){
   menu=1;turnTo(PageSquad);cycle(RowTailnet,1);
   check(!squad::connected()&&!squad::online&&!squad::gateway.ref&&squad::notice,
         "missing Tailscale stays offline without router mapping");
  }
  squad::Person friend_;friend_.present=true;friend_.updated=10;
  check(!friend_.interrupted(10.2)&&friend_.interrupted(10.5)&&friend_.interrupted(15.0)&&
        !friend_.interrupted(15.4),"bounded five second input grace");
  friend_.updated=15.5;
  check(!friend_.interrupted(15.5)&&!friend_.interrupted(16.2),"resume and cooldown");
  auto& z=horde::zed[0];auto before=z;
  z=horde::Zed{};z.s=horde::Chase;z.gen=77;
  for(auto& bone:z.b)bone.p={0,0,-8};
  z.b[horde::Head].p.y=1.7f;z.b[horde::Neck].p.y=1.5f;z.b[horde::Chest].p.y=1.1f;
  squad::history.record(100);
  for(auto& bone:z.b)bone.p.x+=2.f;
  armed::V3 from{0,1.78f,0},dir{0,0,-1};
  horde::Hit h{};
  check(!horde::through(z,from,dir,12,h),"moving target has left the original aim point");
  {
   squad::GuestTrace trace(100.14,.08,true);
   check(horde::shotPose&&horde::shotPose(0)&&horde::through(z,from,dir,12,h,horde::shotPose(0))&&h.head&&h.at.x>1.9f,
         "rewound headshot attaches to the moving zombie");
   check(!horde::through(z,from,dir,4,h,horde::shotPose(0)),"nearer terrain still blocks the shot");
   z.gen++;
   check(!horde::shotPose(0),"never reuse an earlier spawn");
  }
  check(!horde::shotPose&&!squad::history.select(100.19,.21),"180 ms limit and restored host aim");
  z=before;squad::history.reset();
 }
 menu=1;turnTo(PageStart);cycle(RowSquad,1);check(page==PageSquad,"co-op page");
 cycle(RowCallsign,1);squad::typeName("Cancel");keyEvent(27,true);keyEvent(27,false);
 check(!squad::editingName&&!squad::scores.mine.text[0]&&page==PageSquad,"cancel name edit");
 cycle(RowCallsign,1);squad::typeName(server?"  North  Star  ":"Raven_2");keyEvent(13,true);keyEvent(13,false);
 auto named=[](const squad::Scoreboard& b){
  return b.mask==3&&!strcmp(b.label(0),"North Star")&&!strcmp(b.label(1),"Raven_2");
 };
 check(!strcmp(squad::scores.mine.text,server?"North Star":"Raven_2"),"set squad name before joining");
 bool reverse=getenv("REVERSE_INVITE");
 bool forward=getenv("FORWARDED_INVITE")&&!reverse;
 if(forward&&server){
  auto clickHelp=[](int row){
   layoutMenu();auto q=rowAt_[row];
   float x=helpX(q)/ux,y=(q.y+q.h*.5f)/uy;
   uiPointer(x,y,PointDown);uiPointer(x,y,PointUp);
  };
  clickHelp(RowForward);
  check(page==PageTunnelGuide&&sel==RowBack&&!squad::connected(),"help never starts a host");
  static int opened=0;
  squad::openPlayit=[](bool tunnels){opened|=tunnels?2:1;return tunnels;};
  cycle(RowPlayitDownload,1);check(squad::helpLinkFailed,"manual fallback when browser unavailable");
  cycle(RowPlayitTunnels,1);
  check(opened==3&&!squad::helpLinkFailed&&page==PageTunnelGuide,"explicit Playit links stay in guide");
  keyEvent(27,true);keyEvent(27,false);
  check(page==PageSquad&&sel==RowForward&&!squad::connected(),"escape returns to tunnel option");
  cycle(RowForward,1);
  check(squad::forwardHost()&&squad::link.requireApproval&&!squad::gateway.ref,"tunnel menu binds only to loopback");
  clickHelp(RowTarget);
  check(page==PageTunnelGuide&&squad::forwardHost(),"paste row help stays in room");
  cycle(RowBack,1);
  check(sel==RowTarget&&page==PageSquad&&squad::forwardHost(),"back keeps the room open");
  squad::pasteText=[](){return std::string("udp://203.0.113.73:31101");};
  cycle(RowTarget,1);squad::Invite test;
  check(test.decode(squad::inviteCode())&&test.target.v4()==0xcb007149&&ntohs(test.target.addr.sin6_port)==31101,
        "host uses forwarded address and public port");
  auto inviteBefore=squad::inviteCode();
  sel=RowTarget;keyEvent('?',true);keyEvent('?',false);
  check(page==PageTunnelGuide,"keyboard tunnel guide");
  keyEvent(27,true);keyEvent(27,false);
  check(page==PageSquad&&sel==RowTarget&&squad::inviteCode()==inviteBefore,"guide preserves invite");
 }
 if(server!=reverse){
  if(reverse){
   check(squad::link.waitForHost(),"guest listens for callback");
   squad::online=true;squad::radio.active=squad::radio.init();
  }else if(!forward){cycle(RowLan,1);check(squad::link.server,"host menu opens local socket");}
  squad::Address addr;addr.ip4(htonl(INADDR_LOOPBACK));
  std::string code=squad::link.code(addr);
  if(forward){
   // Simulate the helper's local hop. The separate four-person test
   // also forwards datagrams through a per-guest proxy.
   squad::Invite endpoint;check(endpoint.decode(squad::inviteCode()),"forwarded invite");
   addr.addr.sin6_port=squad::link.port;endpoint.target=addr;code=endpoint.encode();
  }
  FILE* out=fopen(path,"w");if(!out)return 3;fputs(code.c_str(),out);fclose(out);
 }else{
  std::string raw;
  for(int t=0;t<2000&&raw.empty();t++){
   FILE*f=fopen(path,"r");if(f){char s[96]{};if(fgets(s,sizeof s,f))raw=s;fclose(f);}usleep(10000);
  }
  if(reverse){
   // Exercise the actual menu action without asking for an internet mapping.
   check(squad::link.open(),"host opens callback socket");
   squad::online=true;squad::radio.active=squad::radio.init();
   static std::string fakeClipboard;fakeClipboard=raw;
   squad::pasteText=[](){return fakeClipboard;};
   cycle(RowDial,1);check(!squad::notice,"host pastes guest code");
  }else{squad::typeCode(raw);cycle(RowJoin,1);check(squad::connected(),"join with invite");}
 }
 auto& radio=squad::radio;
 radio.focused=true;radio.mode=squad::Mode::Hold;radio.pressed=true;
 bool verified=false,paired=false;int restarted=0;
 bool interrupt=getenv("SQUAD_BLIP"),paused=false,shielded=false,resumed=false;
 uint64_t priorSeq=0;float priorHp=0;
 bool started=false,met=false,alive=false,moved=false,hit=false,fired=false,second=false;
 bool lobby=false;double lobbyAt=0;
 armed::V3 origin{};float movedBy=0;int age=0,other=server?1:0;auto start=squad::seconds();
 long energy=0;int target=-1;U firstRun=0;
 float wave[960];for(int j=0;j<960;j++)wave[j]=.21f*sinf(j*.1f);
 while(squad::seconds()-start<(ending?75:30)){
  if(forward&&server&&squad::link.request()){
   check(!squad::link.peers[1].live,"no guest admitted without approval");
   keyEvent('Y',true);keyEvent('Y',false);
  }
  if(!lobby&&squad::link.live()&&named(squad::standings(squad::seconds()))){
   keyEvent(9,true);check(squad::scores.held&&!showMap,"hold Tab in lobby with both player names");keyEvent(9,false);
   check(!squad::scores.held,"release Tab closes the board");lobby=true;lobbyAt=squad::seconds();
  }
  if(server&&lobby&&squad::seconds()-lobbyAt>.5&&!started&&squad::count()==2){
   squad::beginHost(seed);started=true;firstRun=squad::mission;
  }
  tick(.02f);
  if(!squad::connected()){fprintf(stderr,"disconnected %s\n",squad::notice?squad::notice:"");break;}
  if(server&&second&&!squad::link.peers[1].live){
   auto after=squad::standings(squad::seconds());
   check(after.mask==1&&!after.rows[1].name.text[0]&&!after.rows[1].kills&&!after.rows[1].damage,
         "departed guest and stats removed");
   break;
  }
  if(squad::inMission&&squad::players[other].present){
   if(!firstRun)firstRun=squad::mission;
   if(!met){
    origin=squad::players[other].latest.at;met=true;printf("slot %d map %u, camp %.1f %.1f\n",squad::link.slot,seed,raid::camp.x,raid::camp.z);
    check(lobby,"both names synchronized before the mission");
    check(squad::link.slot==(server?0:1),"assigned slot");
    check(armed::man::squadmates[other].visible,"teammate visible");
    squad::selectRow(RowFriends);
    squad::selectRow(RowMute0+other);
    check(squad::muting&&radio.speakers[other].muted&&!radio.speakers[squad::link.slot].muted,
          "mute one teammate");
    squad::selectRow(RowMute0+other);squad::selectRow(RowBack);closeMenu();
    check(!squad::muting&&!radio.speakers[other].muted,"restore local audio");
    if(server){
     armed::V3 pos=raid::atCamp({-1.35f,0,-6.f});auto* z=raid::spawn(pos.x,pos.z);
     check(raid::director.soldiers==2,"crowd scales as guest enters play");
     auto hp=gifts::party[1].hp;
     gifts::linkGrace[1]=true;gifts::hurt(1,50);
     check(gifts::party[1].hp==hp&&gifts::nearestPlayer(gifts::party[1].at)!=1,"grace protects only the missing guest");
     gifts::linkGrace[1]=false;
     check(z,"spawn target");target=int(z-horde::zed);
     z->hp=8;for(int k=0;k<18;k++)gifts::party[1].gain(gifts::unitKill); // the next one earns the first page
     z->mind.t=30;z->mind.mood=horde::Rest;z->mind.roams=false;
    }
   }
   if(firstRun!=squad::mission){
    if(!second){
     auto fresh=squad::standings(squad::seconds());
     check(named(fresh)&&fresh.rows[1].kills==0&&fresh.rows[1].damage==0,"restart keeps names and clears stats");
     second=true;
    }
    if(!server&&++restarted>22)break;
    usleep(15000);continue;
   }
   age++;
   radio.pressed=true;radio.capture(wave);
   int16_t pcm[1920]{};radio.mix(pcm,960);for(int16_t v:pcm)energy+=abs(int(v));
   auto& c=armed::man::squadmates[other];
   for(float v:c.actor.mats)if(!std::isfinite(v))return 4;
   for(float v:c.actor.gunMats)if(!std::isfinite(v))return 5;
   movedBy=mx(movedBy,armed::size(squad::players[other].latest.at-origin));moved=movedBy>.7f;
   // Both are shown their marks at once, and the world waits for both.
   if(gifts::self().pending){armed::wantAim=armed::wantFire=false;paired|=gifts::party[0].pending&&gifts::party[1].pending;if(raid::hand.ready()){keyEvent('2',true);keyEvent('2',false);}}
   if(!server){
    if(age==10){
     auto pos=raid::atCamp({.6f,0,1.f});player.x=pos.x;player.z=pos.z;resetMotion();armed::take(armed::flame);
    }
    if(age>=50&&!gifts::self().pending)armed::wantAim=true;
    if(age>87&&age<180&&age%15==0&&!horde::killed){
     horde::Zed* near_=nullptr;for(auto& z:horde::zed)if(raid::lives(z)&&(!near_||z.away<near_->away))near_=&z;
     if(near_){auto& z=*near_;
      auto d=gifts::chest(z)-armed::eyeAt();player.yaw=atan2(d.x,-d.z);player.pitch=atan2(d.y,len(d.x,d.z));
      armed::wantAim=true;armed::trigger(true);fired=true;
     }
    }else armed::wantFire=false;
    if(horde::response.life>0)hit=true;
   }else{
    if(squad::players[1].latest.gun==armed::flame)fired=true;
    if(squad::players[1].result.hit)hit=true;
   }
   keys['S']=age>=137&&age<420&&fabsf(player.x-raid::camp.x)+fabsf(player.z-raid::camp.z)<9&&!raid::visionOpen();
   if(age==170&&server)gifts::hurt(0,17);
   if(gifts::party[0].hp<96&&gifts::party[1].hp>99)alive=true;
   if(!verified&&((age>=200&&hit&&horde::killed&&alive&&moved&&energy>100000&&gifts::party[1].level==1)||age>=520)){
    printf("gun %d shots %u acknowledged %u target %d\n",armed::now,squad::input.soldier.fire,squad::players[1].result.fire,target);
    printf("age %d squad kills %d hits %d health %.1f audio %ld\n",age,horde::killed,hit,horde::health,energy);
    keyEvent(9,true);
    auto board=squad::standings(squad::seconds());
    check(squad::scores.held&&!menu&&!showMap&&named(board),"Tab shows names during play without pausing");
    keyEvent(9,false);
    check(!squad::scores.held&&!board.rows[0].ping&&board.rows[1].ping>0,"host and guest ping");
    printf("board guest kills %u damage %u ping %u ms\n",board.rows[1].kills,board.rows[1].damage,unsigned(board.rows[1].ping));
    check(board.rows[1].kills==1&&board.rows[0].kills==0&&board.rows[1].damage==8&&board.rows[0].damage==0,
          "host attributes guest kill and damage, no credit to host");
    check(fired,"flamethrower switch");check(hit&&horde::killed>0,"guest shot and host kill confirmation");
    check(energy>100000,"remote voice decoded");check(alive,"independent health");
    check(gifts::party[1].level==1&&gifts::party[0].level==1,"both take a mark of their own");
    if(!server)check(squad::fxTop>0,"guest received host VFX");
    printf("remote travel %.2f metres\n",movedBy);check(moved,"remote movement");check(paired,"they were shown at the same moment");verified=true;
   }
   if(ending&&verified){ // the flare pistol in a friend's hands, a death that lasts, and the way out
    static int since=0;++since;static bool sawPistol=false,sawFlare=false,sawDown=false,watched=false,rode=false,done=false;bool death=!strcmp(ending,"death");
    horde::clear();for(auto& d:raid::dens)d.n=0;keys['C']=false;armed::wantFire=armed::wantAim=false;raid::director.grab=0;gifts::self().pending=0;
    if(!server){if(since==5){armed::wantAim=false;keyEvent('X',true);keyEvent('X',false);}if(since==60){player.pitch=.5f;player.yaw=1.1f;armed::trigger(true);}if(since==63)armed::trigger(false);}
    else{sawPistol|=armed::man::squadmates[1].actor.sig.held&&armed::man::squadmates[1].actor.ink==1;for(auto& f:gifts::lit)if(f.age<5&&f.who==1){armed::V3 d=armed::unit(f.to-f.from);sawFlare|=armed::dot(d,armed::V3{sinf(1.1f)*cosf(.5f),sinf(.5f),-cosf(1.1f)*cosf(.5f)})>.97f;}}
    if(death&&server&&since==130){gifts::party[1].grace=0;gifts::hurt(1,900);}
    if(death&&since>150){sawDown|=gifts::party[1].hp<=0&&armed::man::corpses[1].here;if(!server)watched|=raid::watching();if(since<560&&since>160)check(gifts::party[1].hp<=0,nullptr);}
    int go=death?600:190;if(server&&since==go){raid::phase=raid::Crossing;armed::V3 p=raid::pad;player.x=p.x+1;player.z=p.z;resetMotion();}
    if(!server&&!death&&since>=go&&since<go+4){armed::V3 p=raid::pad;player.x=p.x-1;player.z=p.z+1;resetMotion();}
    if(server&&since>go&&raid::phase==raid::Heart)raid::route.limit=mn(raid::route.limit,2.5f);
    if(raid::cine&&!rode){rode=true;printf("aboard %d\n",raid::aboard);check(raid::aboard==(death?1:3),death?"the living leave, the dead stay":"both are aboard");}
    if(rode&&!done&&raid::clock_>2){int n=gifts::self().hp>0;for(auto& c:armed::man::squadmates)n+=c.visible;done=true;check(raid::droneOn&&n==(death?1:2),"and stand there, seen from the air");}
    if(raid::phase==raid::Quiet_||since>1900){check(rode&&done,"the ending plays for both");if(server){check(sawPistol,"a friend's flare pistol is seen, in their colour");check(sawFlare,"and the flare goes where they pointed it");}if(death){check(sawDown,"the dead lie where they fell and are not got up");if(!server)check(watched,"and watch the one who is left");}
     if(raid::phase==raid::Quiet_){fflush(stdout);usleep(server?1500000:200000);squad::leave();return 0;}}
   }else
   if(interrupt&&verified&&!server&&!paused){
    paused=true;auto seat=squad::link.slot;auto run=squad::mission;
    usleep(5000000);
    check(seat==squad::link.slot&&run==squad::mission,"guest held position for a five-second interruption");
   }
   if(interrupt&&server&&gifts::linkGrace[1]&&!shielded){
    shielded=true;priorSeq=squad::players[1].seq;priorHp=gifts::party[1].hp;
    gifts::hurt(1,200);
    check(squad::link.peers[1].live&&gifts::party[1].hp==priorHp,"protected guest from lethal hit during interruption");
   }
   if(shielded&&!resumed&&squad::players[1].seq>priorSeq){
    resumed=true;
    check(!gifts::linkGrace[1]&&squad::link.peers[1].live&&gifts::party[1].hp>=priorHp&&
          gifts::party[1].level==1,"same slot and upgrade after resuming, grace removed");
   }
   if(!server&&verified&&!ending)keys['C']=true;
   if(server&&verified&&!ending&&squad::players[1].latest.quiet)squad::beginHost(seed);
  }
  usleep(19500);
 }
 if(interrupt)check(server?shielded&&resumed:paused,"interrupted session continued");
 if(server)check(!squad::link.peers[1].live,"host saw guest departure");
 check(met&&second,"joint restart");check(!gifts::party[1].level&&!gifts::party[1].distinct()&&!gifts::party[1].progress,"fresh deck on restart");squad::leave();squad::restore();
 check(!squad::scores.latest.mask&&!squad::scores.held&&squad::scores.mine.text[0],"leaving clears the board and keeps my name");
 check(!raid::on&&!squad::connected()&&player.key==initial.key&&player.x==initial.x,"exit restores solo");
 return 0;
}
