// Two independent game processes. No GPU, input device, speaker or mic.
if(simulate&&getenv("SQUAD_TEST")){
 const char* path=getenv("SQUAD_TEST");bool server=getenv("SQUAD_HOST");
 auto check=[](bool good,const char* reason){if(!good){fprintf(stderr,"FAIL %s\n",reason);exit(2);}printf("PASS %s\n",reason);};
 setbuf(stdout,nullptr);
 auto initial=player;
 menu=1;turnTo(PageStart);cycle(RowSquad,1);check(page==PageSquad,"co-op page");
 bool reverse=getenv("REVERSE_INVITE");
 if(server!=reverse){
  if(reverse){
   check(squad::link.waitForHost(),"guest listens for callback");
   squad::online=true;squad::radio.active=squad::radio.init();
  }else{cycle(RowLan,1);check(squad::link.server,"host menu opens local socket");}
  squad::Address addr;addr.ip4(htonl(INADDR_LOOPBACK));
  std::string code=squad::link.code(addr);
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
 bool verified=false;int restarted=0;
 bool started=false,met=false,alive=false,moved=false,hit=false,fired=false,second=false;
 armed::V3 origin{};float movedBy=0;int age=0,other=server?1:0;auto start=squad::seconds();
 long energy=0;int target=-1;U firstRun=0;
 float wave[960];for(int j=0;j<960;j++)wave[j]=.21f*sinf(j*.1f);
 while(squad::seconds()-start<30){
  if(server&&!started&&squad::count()==2){
   squad::beginHost(seed);started=true;firstRun=squad::mission;
  }
  tick(.02f);
  if(!squad::connected()){fprintf(stderr,"disconnected %s\n",squad::notice?squad::notice:"");break;}
  if(squad::inMission&&squad::players[other].present){
   if(!firstRun)firstRun=squad::mission;
   if(!met){
    origin=squad::players[other].latest.at;met=true;printf("slot %d map %u, camp %.1f %.1f\n",squad::link.slot,seed,raid::camp.x,raid::camp.z);
    check(squad::link.slot==(server?0:1),"assigned slot");
    check(armed::man::squadmates[other].visible,"teammate visible");
    if(server){
     armed::V3 pos=raid::atCamp({-1.35f,0,-6.f});auto* z=raid::spawn(pos.x,pos.z);
     check(raid::director.soldiers==2,"crowd scales as guest enters play");
     check(z,"spawn target");target=int(z-horde::zed);
     z->mind.t=30;z->mind.mood=horde::Rest;z->mind.roams=false;
    }
   }
   if(firstRun!=squad::mission){
    second=true;
    if(++restarted>(server?45:22)){
     break;
    }
    usleep(15000);continue;
   }
   age++;
   radio.pressed=true;radio.capture(wave);
   int16_t pcm[1920]{};radio.mix(pcm,960);for(int16_t v:pcm)energy+=abs(int(v));
   auto& c=armed::man::squadmates[other];
   for(float v:c.actor.mats)if(!std::isfinite(v))return 4;
   for(float v:c.actor.gunMats)if(!std::isfinite(v))return 5;
   movedBy=mx(movedBy,armed::size(squad::players[other].latest.at-origin));moved=movedBy>.7f;
   if(!server){
    if(age==10){keyEvent('4',true);keyEvent('4',false);}
    if(age>=50)armed::wantAim=true;
    if(age>87&&age<180&&age%15==0&&!horde::killed){
     for(auto& z:horde::zed)if(raid::lives(z)){
      auto d=armed::lerp(z.b[horde::Head].p,horde::headTop(z),.65f)-armed::eyeAt();player.yaw=atan2(d.x,-d.z);player.pitch=atan2(d.y,len(d.x,d.z));
      armed::wantAim=true;armed::trigger(true);fired=true;break;
     }
    }else armed::wantFire=false;
    if(horde::response.life>0)hit=true;
   }else{
    if(squad::players[1].latest.gun==3)fired=true;
    if(squad::players[1].result.hit)hit=true;
   }
   keys['S']=age>=137&&age<190;
   if(age==170&&server)raid::harm(17,raid::camp);
   if(horde::health<96)alive=true;
   if(!verified&&((age>=200&&hit&&horde::killed&&alive&&moved&&energy>100000)||age>=330)){
    printf("gun %d shots %u acknowledged %u target %d\n",armed::now,squad::input.soldier.fire,squad::players[1].result.fire,target);
    printf("age %d shared kills %d hits %d health %.1f audio %ld\n",age,horde::killed,hit,horde::health,energy);
    check(fired,"shotgun switch");check(hit&&horde::killed>0,"guest shot and host kill confirmation");
    check(energy>100000,"remote voice decoded");check(alive,"shared health");printf("remote travel %.2f metres\n",movedBy);check(moved,"remote movement");verified=true;
   }
   if(!server&&verified)keys['C']=true;
   if(server&&verified&&squad::players[1].latest.quiet)squad::beginHost(seed);
  }
  usleep(19500);
 }
 check(met&&second,"joint restart");squad::leave();squad::restore();
 check(!raid::on&&!squad::connected()&&player.key==initial.key&&player.x==initial.x,"exit restores solo");
 return 0;
}
