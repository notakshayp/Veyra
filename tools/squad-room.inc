// Two games meet by a short code, through a room service running on this Mac.
if(simulate&&getenv("SQUAD_ROOM")){
 const char* path=getenv("SQUAD_TEST");bool server=getenv("SQUAD_HOST");setbuf(stdout,nullptr);
 auto check=[](bool good,const char* what){if(!good){fprintf(stderr,"FAIL %s\n",what);exit(2);}printf("PASS %s\n",what);};
 squad::setupLine();static std::string board;squad::copyText=[](const std::string& s){board=s;};squad::pasteText=[]{return board;};
 auto until=[&](double most,auto done){double t=squad::seconds();while(squad::seconds()-t<most){tick(.016f);if(done())return true;usleep(4000);}return false;};
 auto tap=[](int k){keyEvent(k,true);keyEvent(k,false);};
 menu=1;turnTo(PageStart);squad::scores.mine=squad::Callsign::from(server?"Akshay":"Pavan");
 for(int r:rowsOf(PageStart))check(r!=RowForward&&r!=RowTailnet&&r!=RowLan&&r!=RowSquad,"nothing technical on the start screen");
 if(server){
  rules::wanted.hard=rules::Nightmare;rules::wanted.sky=rules::Night;rules::wanted.friendly=1;
  sel=RowHost;tap(13);check(page==PageLobby&&squad::connected(),"Host game opens the lobby");
  check(until(12,[]{return squad::room.state==squad::Room::Open&&squad::room.told.count;}),"the room opens and gets its code");
  cycle(RowInvite,1);check(squad::codeIn(board)==squad::room.code,"the code is copied");
  usleep(300000);FILE* f=fopen(path,"w");fputs(squad::room.code.c_str(),f);fclose(f);
  check(until(25,[]{return squad::link.peers[1].live&&squad::scores.names[1].text[0];}),"a friend arrives without being let in by hand");
  check(squad::staging()&&armed::man::squadmates[0].visible&&until(2,[]{return armed::man::squadmates[1].visible;}),"both stand on the island");
  sel=RowReady;tap(13);until(1.2,[]{return false;});check(squad::readyMine&&!squad::pending&&!squad::inMission&&squad::countdown()<0,"it waits for everybody");
  check(until(15,[]{return squad::countdown()>0;}),"with all ready it counts down");tap(13);
  check(until(1,[]{return squad::countdown()<0;})&&!squad::inMission,"anyone can stop the countdown");until(.8,[]{return false;});tap(13);
  check(until(12,[]{return squad::inMission;})&&!squad::staging(),"then the mission starts for the host");
  check(rules::now.hard==rules::Nightmare&&player.hour>21,"with the settings chosen in the lobby");
  check(until(8,[]{return squad::players[1].present;}),"the friend is in it");
  auto& b=gifts::party[1];b.deal();check(b.choose(b.serial,0)&&b.level==1,"the friend takes a rune");check(b.sound(),"which is a legal one");b.total=17;b.at=gifts::party[0].at;auto hp=b.hp;
  {armed::V3 at=squad::players[1].latest.at,o=at+armed::V3{0,1.2f,6};squad::strayed(0,o,armed::V3{0,0,-1},0);check(b.hp<hp,"friendly fire hurts when it is on");rules::now.friendly=0;hp=b.hp;squad::strayed(0,o,armed::V3{0,0,-1},0);check(b.hp==hp,"and not when it is off");}
  gifts::hurt(1,900);check(b.hp<=0&&b.down>11,"a friend goes down");double t=squad::seconds();
  check(until(9,[&]{return gifts::party[1].hp>0;})&&squad::seconds()-t<7,"and is up sooner with somebody beside them");
  static int back=0;auto old=squad::link.peers[1].remote;
  check(until(40,[&]{for(int i=1;i<4;i++)if(squad::link.peers[i].live&&squad::link.peers[i].remote!=old&&squad::players[i].present)back=i;return back>0;}),"a dropped friend comes back by themselves");
  check(gifts::party[back].level==1&&gifts::party[back].total==17,"with the runes and score kept");
  check(until(14,[]{int n=0;for(int i=1;i<4;i++)n+=squad::link.peers[i].used;return n==1;}),"and takes one place, not two");
  until(2.5,[]{return false;});menu=1;turnTo(PageFallen);cycle(RowLobby,1);check(page==PageLobby&&squad::inLobby()&&!raid::on,"back to the lobby with the squad");
  check(until(8,[]{return squad::readyMask>>back&1;}),"the friend is there too, and ready");
  cycle(RowRemove1+back-1,1);check(until(3,[]{return !squad::link.peers[back].used;})&&squad::link.live(),"the host can remove somebody");
  cycle(RowLeaveRoom,1);check(!squad::connected()&&page==PageStart,"leaving leads to the start screen");
 }else{
  std::string code;for(int i=0;i<3000&&code.empty();i++){if(FILE* f=fopen(path,"r")){char s[32]{};if(fgets(s,32,f))code=s;fclose(f);}usleep(10000);}
  cycle(RowEnter,1);check(page==PageJoin&&sel==RowCode,"Join game asks for a code");squad::typeRoom("AAA");tap(13);cycle(RowGo,1);check(!squad::connected()&&squad::notice,"half a code goes nowhere");
  squad::typedCode="222222";cycle(RowGo,1);check(until(20,[]{return !squad::connected();}),"it stops looking");tick(.016f);check(squad::notice&&page==PageJoin,"a wrong code says so");printf("  it says: %s\n",squad::notice);
  board=squad::shownCode(code);cycle(RowBack,1);cycle(RowEnter,1);check(squad::typedCode==code&&sel==RowGo,"a copied code fills itself in");
  double t=squad::seconds();tap(13);check(until(25,[]{return squad::link.live();}),"the code leads to the host");printf("  joined in %.1f s\n",squad::seconds()-t);
  check(until(3,[]{return page==PageLobby&&squad::gatherSeq;}),"and into the lobby");check(squad::lobbyRules().hard==rules::Nightmare,"which shows the host's mission");
  until(4,[]{return false;});check(!squad::inMission,"nothing starts yet");sel=RowReady;tap(13);
  check(until(20,[]{return squad::inMission;}),"the mission starts here too");check(rules::now.hard==rules::Nightmare&&rules::now.friendly,"under the same rules");
  check(until(20,[]{return gifts::self().hp<=0&&gifts::self().down>0;}),"going down shows how long");check(until(10,[]{return gifts::self().hp>0;}),"and getting up");
  until(1,[]{return false;});close(squad::link.fd);squad::link.fd=socket(AF_INET6,SOCK_DGRAM,0);fcntl(squad::link.fd,F_SETFL,O_NONBLOCK); // the network goes away
  check(until(20,[]{return !squad::inMission;}),"a lost host is noticed");
  check(until(35,[]{return squad::inMission;}),"and found again");check(until(5,[]{return gifts::self().level>=1;}),"runes and all");
  check(until(30,[]{return squad::inLobby()&&page==PageLobby;}),"the host brings everyone back to the lobby");
  sel=RowReady;tap(13);check(until(10,[]{return !squad::connected();})&&squad::notice&&strstr(squad::notice,"removed"),"being removed is said plainly");
 }
 puts("ROOM TEST COMPLETE");return 0;
}
