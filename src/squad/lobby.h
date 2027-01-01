#pragma once
// Where a squad gathers: a code, up to four people standing on the island, and
// a start that waits for all of them. Included after game.h.
#include "rooms.h"
namespace squad {
static Room room;
static bool advanced=false;    // the older ways to connect; hidden, never removed
static std::string typedCode;  // the code a friend is entering
static bool readyMine=false;static Byte readyMask=0;static float countLeft=-1;
static double lobbyBeat=0,voteBeat=0,lastPoll=0;
struct Gathering{Byte mask,ready,count,playing;rules::Set set;};
static Gathering gathered{};static uint64_t gatherSeq=0;
static bool byCode(){return room.hosting?room.active():room.state==Room::Meeting||room.state==Room::Looking||room.state==Room::Naming;}
static bool simple(){return !advanced&&!room.code.empty();}
static bool inLobby(){return link.live()&&!inMission&&!pending;}
static Byte presentMask(){
 if(!link.live())return 0;if(!link.server)return Byte(gathered.mask|1u<<link.slot);
 Byte m=1;for(int i=1;i<4;i++)if(link.peers[i].live)m|=1u<<i;return m;
}
static bool isReady(int i){return i==link.slot?readyMine:link.server?readyMask>>i&1:gathered.ready>>i&1;}
static const rules::Set& lobbyRules(){return guest()&&gatherSeq?gathered.set:rules::wanted;}
static float countdown(){return link.server?countLeft:gathered.count?gathered.count*.1f:-1;}
static void forgetVotes(){readyMine=false;readyMask=0;countLeft=-1;gathered.ready=0;gathered.count=0;}

// ---- The place they stand --------------------------------------------------------
static bool staged=false;static State stageBefore{};static bool stageLamp=false,stageArmed=false,stageCurtain=false;
static V3 stand(int i){
 // The first two places are the middle ones, so that a pair stands together.
 static const float side[]={.72f,1.74f,-.24f,2.98f},far_[]={4.1f,4.25f,4.65f,4.75f};
 float s=sinf(player.yaw),c=cosf(player.yaw),r=side[i],d=far_[i];
 V3 p{player.x+s*d+c*r,0,player.z-c*d+s*r};p.y=ground(p.x,p.z);return p;
}
static void setStage(){
 if(staged||raid::on||worldBusy||islandAsked||photo)return;
 staged=true;stageBefore=player;stageLamp=lampOn;stageArmed=armed::on;stageCurtain=armed::curtain;
 if(hollows::stand(player.x,player.z,feet).under)stageBefore.fixed|=2;
 if(seed==paleKey){player.x=-355;player.z=1816.2f;player.yaw=-.06f;}
 player.pitch=-.045f;player.hour=17.6f;player.fixed=1;player.cloud=.6f;player.mist=.08f;player.rain=0;startBelow=false;
 resetMotion();armed::curtain=true;if(armed::loaded&&!armed::on)armed::bring(true);
}
static void strikeStage(){
 if(!staged)return;staged=false;
 for(auto& c:armed::man::squadmates)c={};
 if(!stageArmed&&armed::on&&!raid::on)armed::bring(false);
 armed::curtain=stageCurtain;lampOn=stageLamp;
 auto volume=player.volume;auto look=player.sensitivity;auto grade=player.grade;auto quality=player.quality;
 player=stageBefore;player.volume=volume;player.sensitivity=look;player.grade=grade;player.quality=quality;
 startBelow=player.fixed&2;player.fixed&=1;resetMotion();
}
static void poseStage(float dt){
 if(!staged)return;
 armed::wantFire=armed::wantAim=false;if(armed::loaded&&armed::on)armed::tick(dt);
 Byte here=presentMask();
 for(int i=0;i<4;i++){
  auto& c=armed::man::squadmates[i];c.visible=here>>i&1;
  if(!c.visible){c.actor.placed=false;continue;}
  c.weapon=0;Pose bones[52]{};auto& idle=armed::guns[0].idle;
  float t=elapsed*.23f+i*.37f;t-=floorf(t);armed::rigs[0].sample(mix(idle.a,idle.b,t),bones);
  V3 at=stand(i);float face=atan2f(player.x-at.x,at.z-player.z)+(i==1?-.10f:i==2?.13f:i==3?-.2f:.04f);
  c.actor.solve(dt,{0,0,armed::Rest,false,true,at.x,at.z,face,-.13f+.02f*sinf(elapsed*.7f+i),at.y,at.y+1.70f,0,0,0,0,0,0,0,armed::root,bones});
 }
}

// ---- Coming together -------------------------------------------------------------
static void toLobby(){ // everyone out of the mission, nobody out of the squad
 if(!link.live())return;
 for(auto& b:foley::burners)b.want.store(0);
 if(raid::on&&inMission)raid::leave();
 horde::nearestSoldier=nullptr;raid::visibleToGuest=nullptr;raid::staredByGuest=nullptr;raid::askFlare=nullptr;armed::notifyShot=nullptr;gifts::farHit=nullptr;gifts::fedElsewhere=nullptr;
 bool was=inMission||pending;pending=inMission=false;mission=island=0;stateSeq=0;resetRun();forgetVotes();
 if(was&&seed==home.key){player=home;startBelow=player.fixed&2;player.fixed&=1;resetMotion();}
 radio.pressed=false;menu=1;showMap=0;rootPage=PageStart;turnTo(advanced?PageSquad:PageLobby);
}
static void roomSettled(){ // what a code needs before it can be looked up
 link.checkAddress();
}
static bool hostRoom(){
 if(!host(true))return false;
 advanced=false;link.requireApproval=false;room.begin(true,{},seconds());roomSettled();forgetVotes();
 menu=1;turnTo(PageLobby);return true;
}
static std::string returnCode;static double returnUntil=0,returnNext=0; // finding the way back after a lost connection
static bool joinRoom(const std::string& code){
 if(codeIn(code).empty()){notice="A code has six letters and numbers.";return false;}
 std::string c=codeIn(code);if(!receiveHost())return false;
 link.byRoom=true;advanced=false;room.begin(false,c,seconds());roomSettled();forgetVotes();return true;
}
static void readyUp(){
 if(!inLobby())return;readyMine=!readyMine;voteBeat=lobbyBeat=0;
 foley::send(readyMine?foley::Pin:foley::Tick,.34f,readyMine?1.f:.8f);
}
static void removeFriend(int i){
 if(!link.server||i<1||i>3||!link.peers[i].used)return;
 link.sendTo(i,Removed);link.sendTo(i,Removed);link.ticker.clear(i);link.peers[i]=Peer();
 scores.resetSlot(i);radio.reset(i);players[i]={};readyMask&=~(1u<<i);countLeft=-1;
}
static void pollLobby(){
 double now=seconds();float dt=float(std::min(.1,now-lastPoll));lastPoll=now;
 if(room.active()&&link.fd>=0&&(room.hosting||link.waiting)){
  Note here;here.pass=link.ticket;
  Address lan=interfaceAddress(false);lan.addr.sin6_port=link.port;
  here.add(gateway.mapped);here.add(link.observed());here.add(gateway.ipv6);here.add(lan);
#ifdef COUNTING
  if(getenv("SQUAD_TEST")){here=Note{};here.pass=link.ticket;Address self;self.ip4(htonl(INADDR_LOOPBACK));self.addr.sin6_port=link.port;here.add(self);}
#endif
  room.poll(link,here,link.observed().valid()||link.lookup.failure,now);
  if(room.state==Room::Failed){auto why=room.problem;auto code=room.code;leave(why);typedCode=code;return;}
 }
 if(!room.hosting&&room.state==Room::Meeting&&link.live()&&page==PageJoin&&menu&&!inMission){turnTo(PageLobby);}
 if(!link.live()||inMission||pending)return;
 if(link.server){
  Byte here=presentMask();readyMask&=here;if(readyMine)readyMask|=1;else readyMask&=~1;
  bool all=readyMask==here&&!worldBusy&&!islandAsked;
  if(!all)countLeft=-1;
  else if(countLeft<0){countLeft=3;lobbyBeat=0;}
  else{int was=int(ceilf(countLeft));countLeft-=dt;if(int(ceilf(countLeft))!=was&&countLeft>0)foley::send(foley::Tick,.4f,1.1f);}
  if(all&&countLeft<=0&&countLeft>-1){forgetVotes();beginHost();return;}
 }
}
static void tellLobby(){
 if(!link.live())return;double now=seconds();
 if(link.server){
  if(now<lobbyBeat)return;lobbyBeat=now+.2;
  Gathering g{presentMask(),readyMask,Byte(countLeft>0?mx(1,countLeft*10):0),Byte(inMission||pending),rules::wanted};g.set.wild=wildWanted;
  broadcast(Lobby,&g,sizeof g);
 }else if(!inMission&&!pending&&now>=voteBeat){voteBeat=now+.25;Byte v=readyMine;link.put(0,Ready,v);}
}
static void hearLobby(int i,Type type,const Message& msg,int n){
 if(type==Ready&&link.server){Byte v;if(msg.read(v,n)&&v<2&&!inMission){if(v)readyMask|=1u<<i;else readyMask&=~(1u<<i);}}
 else if(type==Lobby&&guest()){
  Gathering g;if(!msg.read(g,n)||msg.seq<=gatherSeq||g.mask>15||!(g.mask&1)||!g.set.valid())return;
  gatherSeq=msg.seq;int was=(gathered.count+9)/10,is=(g.count+9)/10;gathered=g;if(is&&is!=was)foley::send(foley::Tick,.4f,1.1f);
  if(!g.playing&&inMission&&seconds()-startedAt>4)leaveMission=true;
 }else if(type==Removed&&guest())removed=true;
}
// The connection fell away in the middle of things: try the same code again.
static bool lookBack(const char* why){
 if(room.hosting||room.code.empty()||room.state!=Room::Meeting||!why||strcmp(why,"Lost connection to host"))return false;
 returnCode=room.code;returnUntil=seconds()+45;returnNext=seconds()+.5;return true;
}
static void pollReturn(){
 if(returnCode.empty()||worldBusy||islandAsked||returningHome)return;double now=seconds();
 if(link.live()){returnCode.clear();return;}
 if(now>returnUntil){returnCode.clear();if(!connected())notice="The host could not be found again.";return;}
 if(!connected()&&now>=returnNext){auto c=returnCode;returnNext=now+4;if(joinRoom(c)){returnCode=c;typedCode=c;menu=1;turnTo(PageJoin);}}
}
static void stopReturn(){returnCode.clear();}
}
