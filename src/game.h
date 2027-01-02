#pragma once
#include "render.h"
#include <vector>
#include "ascent.h"
#include "worthy.h"
#include <random>
#include <thread>
#include <string>
#include <strings.h>
static bool zoomMap;
#include "sound.h"
#include "rules.h"
#include "armed/noise.h"
static bool quitGame=false;
static const char* savePath;
static const State* savedWalk=&player; // photo mode moves the camera, never the saved walk
static bool firstWalk;
#ifdef VEYRA_SQUAD
namespace squad {
 static bool connected(),guest(),linkWaiting(),canReply(),forwardHost();
 static bool muting=false,online=false,inMission=false,pending=false,returningHome=false;
 static bool staging();static bool removable(int);
 static bool temporary(){return pending||inMission||returningHome||staging();}
}
#endif
static const char* climates[]={"Passing fronts","Clear","Low cloud","Rain","Sea mist"};
static const char* grades[]={"Natural","Nordic","Amber film","Silver","Vivid","Field camera","Cinema","Camcorder","Fujifilm","Anamorphic"};
constexpr int looks=10;static bool lampKnown;
static const char* meters[]={"Off","Simple","Full"};
static const char* budgets[]={"Light","Balanced","Fine","Extreme"};
constexpr int budgetCount=sizeof budgets/sizeof *budgets;
static_assert(budgetCount==extremeQuality+1);
static char notification[140];
static float ttl,autosave;
static void keepWorlds(const State&);static bool borrowedNow();static void readChoices();static bool borrowed=false;
void saveGame(){
#ifdef VEYRA_SQUAD
 if(squad::temporary())return;
#endif

 if(borrowedNow())return;
 if(!savePath||worldBusy||firstWalk)return; // nor a world nobody has entered, nor half of one
 auto f=fopen(savePath,"wb");if(!f)return;
 // Bit 1 of `fixed` remembers a walker who is under the rock. The file
 // keeps its size and older versions read it as before.
 State s=*savedWalk;s.fixed=(s.fixed&1)|(hollows::stand(s.x,s.z,feet).under?2:0);
 fwrite(&s,sizeof(State),1,f);fclose(f);keepWorlds(s);
}
struct Pin{bool on,water;float x,z,y;const char*name;float yaw,pitch;bool below=false;};
static Pin pin;
static bool landingClear(float x,float z,bool below,float&floor){
 auto q=hollows::stand(x,z,below?-1e9f:1e9f);
 if(q.wall||q.under!=below||q.roof-q.floor<1.92f)return false;
 floor=q.floor;
 if(!below&&(nearTrunk(x,z,.42f)||waterAt(x,z)>floor+1.f))return false;
 for(int j=0;j<8;j++){
  float u=x+.28f*cos(j*PI/4),v=z+.28f*sin(j*PI/4);
  auto t=hollows::stand(u,v,floor);
  if(t.wall||absf(t.floor-floor)>.42f||t.roof-mx(floor,t.floor)<1.87f)return false;
  if(solidTop&&solidTop(u,v)>floor+.35f)return false;
 }
 return true;
}
// Look along the tested, bent route. Previewing a destination must never
// reset the player's vertical layer, velocity or jump.
static Pin caveDoor(int i){
 auto site=hollows::site[i];
 for(auto&w:worthy::ways())if(w.site==i&&w.at.front().z<-7&&worthy::open(w)){
  for(int j=0;j<3;j++)for(float f:{0.f,.25f,.50f,.75f}){
   auto a=w.at[j],b=w.at[j+1];
   float u=mix(a.x,b.x,f),t=mix(a.z,b.z,f);
   hollows::bend(i,u,t);hollows::bend(i,b.x,b.z);
   float x=site.x+u,z=site.z-t,y;
   bool below=j>0&&hollows::stand(x,z,-1e9f).under;
   if(landingClear(x,z,below,y))
    return {true,false,x,z,y,site.name,atan2f(b.x-u,b.z-t),.02f,below};
  }
 }
 return {};
}
static bool toDoor(int i){
 Pin q=caveDoor(i);if(!q.on)return false;
 player.x=q.x;player.z=q.z;player.pitch=q.pitch;player.yaw=q.yaw;
 startBelow=q.below;resetMotion();return true;
}
// After a save has been read back. The island may have changed since.
static void settleIn(){
 // Trees grow where none stood when an older save was made. Nobody should wake
 // inside a trunk, so step out to the side with the nearest open ground.
 for(int k=0;k<6;k++){const Trunk*t=nearTrunk(player.x,player.z,.30f);if(!t)break;float dx=player.x-t->x,dz=player.z-t->z,d=len(dx,dz);if(d<.01f){dx=1;dz=0;d=1;}player.x=t->x+dx/d*(t->r+.36f);player.z=t->z+dz/d*(t->r+.36f);if(k==5||!nearTrunk(player.x,player.z,.30f))resetMotion();}
 auto&p=player;float nx,nz;
 if(inRock(p.x,p.z)){
  // Saved in or near one of the caves, perhaps by a version that dug them
  // differently. Keep the spot if there is room to stand and a way to leave
  // it, otherwise go to the door.
  auto s=standing(p.x,p.z);bool stay=!s.wall&&s.roof-s.floor>=1.95f&&s.floor>=waterAt(p.x,p.z)-8&&wallTop(p.x,p.z,nx,nz)<feet+stepUp;int ways=0;
  for(int k=0;k<12&&stay;k++){float X=p.x,Z=p.z;bool ok=true;for(int q=0;q<14&&ok;q++)ok=stepOn(p.x+.09f*cos(k*PI/6),p.z+.09f*sin(k*PI/6));ways+=ok;p.x=X;p.z=Z;}
  if(!stay||ways<2)toDoor(len(p.x-hollows::site[0].x,p.z-hollows::site[0].z)<len(p.x-hollows::site[1].x,p.z-hollows::site[1].z)?0:1);
 }else if(ground(p.x,p.z)>waterAt(p.x,p.z)&&slopeAt(p.x,p.z)>=.91f)arrive(0);
}
static void recall(bool resume);static bool developer();
static void readDials();
void boot(const char* path){
 savePath=path;auto f=fopen(path,"rb");bool resume=false;
 if(f){
  State a;
  if(fread(&a,sizeof a,1,f)==1&&a.id==player.id&&a.quality>=0&&a.quality<budgetCount&&a.grade>=0&&a.grade<looks&&a.preset>=0&&a.preset<5&&absf(a.x)<=3998&&absf(a.z)<=3998&&a.hour>=0&&a.hour<24&&absf(a.pitch)<1.56f&&absf(a.yaw)<1e6&&a.volume>=0&&a.volume<=1){
   startBelow=a.fixed&2;a.fixed&=1;player=a;resume=true;
  }
  fclose(f);
 }
 readChoices();readDials();
 // One good island for now. Whoever last stood on another one keeps that save;
 // the game itself always opens here.
 if(!developer()&&player.key!=paleKey){
  if(FILE*g=fopen((std::string(path)+".older").c_str(),"rb"))fclose(g);else if(resume)if(FILE*g=fopen((std::string(path)+".older").c_str(),"wb")){fwrite(&player,sizeof player,1,g);fclose(g);}
  player.key=paleKey;resume=false;startBelow=false;
 }
 seed=player.key;hollows::behind=true;makeWorld();initRenderer();uploadWorld();hollows::await();
 firstWalk=!resume;if(!resume)arrive(0);else resetMotion();
 recall(resume);
 // An island that has changed shape may leave a saved walker on a cliff.
 if(resume)settleIn();
}
void announce(const char* s){sprintf(notification,"%s",s);ttl=2.2f;}
#include "studio.h"
// The menu: a start screen, a pause menu, and the short pages they share.
constexpr int worldsShown=7;
enum Row{RowWalk,RowNew,RowMap,RowPhoto,RowWorlds,RowSettings,RowControls,RowQuit,
 RowHour,RowDay,RowWeather,RowLamp,RowScreen,RowColour,RowDetail,RowStats,RowSound,RowLook,RowHorde,RowAgain,RowMix,RowGuns,RowDead,RowVoices,RowBed,RowGore,RowText,
 RowWorld,RowRename=RowWorld+worldsShown,RowCreate,RowShuffle,RowBack,
 RowMode,RowBlur,RowDenoise,RowSpatial,RowMount,RowWorn,RowOverlay,RowComic,RowRig,RowMotion,RowFlash,RowShake,RowSquad,RowCallsign,RowTailnet,RowOnline,RowLan,RowPaste,RowJoin,RowCopy,RowStart,RowLeave,RowVoice,RowListen,RowAlternate,RowReceive,RowDial,RowFriends,RowMute0,RowMute1,RowMute2,RowMute3,RowLookup,RowReply,RowForward,RowTarget,RowPlayitDownload,RowPlayitTunnels,RowTune,RowTuneEnd=RowTune+cam::Dials-1,RowTuneReset,RowTuneCopy,RowCamLook,RowCamLens,RowCamPicture,RowCredits,
 RowHost,RowEnter,RowCode,RowGo,RowReady,RowInvite,RowMission,RowHard,RowSize,RowSky,RowFriendly,RowRemove1,RowRemove2,RowRemove3,RowLeaveRoom,RowLobby,
 RowTalkVolume,RowAimSpeed,RowInvert,RowResetTab,RowBind,RowBindEnd=RowBind+12,rowCount};
static bool hordeOn();
static bool pickingPower();
// Two ways to use one island. The choice is remembered apart from every save, and
// touching it never ends anything: it is read when the next walk begins.
enum Way_{QuietWalk,PaleShore};static int wayChosen=PaleShore;
static const char*const wayNames[]={"Quiet Walk","The Pale Shore"};
static const char*const wayLines[]={"The island, its weather and nobody else.","The Pale Shore   /   Outbreak"};
namespace horde{extern int goreLevel;}
static bool calmPaper=false,calmFlash=false,calmShake=false,smear=true; // smear: motion blur
// ---- Settings that are kept --------------------------------------------------
// One line of text for each, so that a newer game can add more without losing any.
static int subtitleSize=1; // the story is read as well as heard
static float aimSpeed=1;static bool invertLook=false;static std::atomic<float> talkVolume{1};static int talkWanted=0;
struct Bind{const char* name;unsigned char usual,key;};
static Bind binds[]={{"Forward",'W','W'},{"Back",'S','S'},{"Left",'A','A'},{"Right",'D','D'},{"Jump",32,32},{"Reload",'R','R'},{"Strike or pick up",'E','E'},{"Sound the alarm",'F','F'},{"Quiet steps",'C','C'},{"Headlight",'L','L'},{"Last weapon",'Q','Q'},{"Talk to squad",'V','V'},{"Flare pistol",'X','X'}};
constexpr int bindsN=sizeof binds/sizeof *binds;static_assert(bindsN==RowBindEnd-RowBind+1);
static int binding=-1; // the row that waits for a key
static const char* keyName(int k){static char a[2]={};if(k==32)return "Space";if(k==9)return "Tab";a[0]=char(k);return a;}
static int meant(int k){ // the key as pressed becomes the key the game knows
 for(auto&b:binds)if(b.key==k)return b.usual;
 for(auto&b:binds)if(b.usual==k)return 0; // given away to something else
 return k;
}
static bool rebind(int n,int k){ // two actions never share one key: they trade
 if(n<0||n>=bindsN||!((k>='A'&&k<='Z')||k==32))return false;
 for(auto s="NMOGHTPBZ";*s;s++)if(k==*s)return false; // these belong to something else
 for(auto&b:binds)if(b.key==k)b.key=binds[n].key;
 binds[n].key=(unsigned char)k;return true;
}
static void writePrefs(){
 if(!savePath||!*savePath)return;std::string to=std::string(savePath)+".prefs",tmp=to+".new";FILE*f=fopen(tmp.c_str(),"wb");if(!f)return;
 fprintf(f,"veyra 1\nguns %.3f\nhorde %.3f\nradio %.3f\nplace %.3f\ntalk %.3f\nsubtitles %d\nstats %d\naim %.3f\ninvert %d\nmic %d\nhard %d\nsize %d\nsky %d\nfriendly %d\n",
  foley::volume[0].load(),foley::volume[1].load(),foley::volume[2].load(),foley::volume[3].load(),talkVolume.load(),subtitleSize,stats,aimSpeed,int(invertLook),talkWanted,rules::wanted.hard,rules::wanted.size,rules::wanted.sky,rules::wanted.friendly);
 fprintf(f,"mount %d\noverlay %d\n",views::selected,cam::overlay);
 fprintf(f,"quality %d\nmetalfx %d\ngrade %d\n",player.quality,int(wantSpatial),player.grade);
 for(int i=0;i<bindsN;i++)fprintf(f,"key%d %d\n",i,binds[i].key);
 bool ok=!ferror(f);if(!fclose(f)&&ok)rename(tmp.c_str(),to.c_str());
}
static void readPrefs(){
 if(!savePath||!*savePath)return;FILE*f=fopen((std::string(savePath)+".prefs").c_str(),"rb");if(!f)return;char n[24];float v;
 if(fscanf(f,"%23s %f",n,&v)!=2||strcmp(n,"veyra")){fclose(f);return;}
 unsigned char was[bindsN];for(int i=0;i<bindsN;i++)was[i]=binds[i].key;
 while(fscanf(f,"%23s %f",n,&v)==2){if(!(v>=-1&&v<=255))continue;std::string s=n;int k=int(v);auto part=[&](std::atomic<float>&a){a=clamp(v);};auto pick=[&](unsigned char&c,int most){if(k>=0&&k<most)c=(unsigned char)k;};
  if(s=="guns")part(foley::volume[0]);else if(s=="horde")part(foley::volume[1]);else if(s=="radio")part(foley::volume[2]);else if(s=="place")part(foley::volume[3]);else if(s=="talk")part(talkVolume);
  else if(s=="subtitles"){if(k>=-1&&k<=2)subtitleSize=k;}else if(s=="stats"){if(k>=0&&k<3)stats=k;}else if(s=="aim")aimSpeed=mn(2,mx(.2f,v));else if(s=="invert")invertLook=k>0;else if(s=="mic")talkWanted=k==1;
  else if(s=="metalfx")wantSpatial=k==1;
  else if(s=="overlay"){if(k==v&&k>=0&&k<cam::OverlayCount)cam::overlay=k;}
  else if(s=="mount"){if(k==v&&k>=0&&k<views::count)views::selected=k;}
  else if(s=="grade"){if(v==k&&k>=0&&k<looks)player.grade=k;}
  else if(s=="quality"){if(k==v&&k>=0&&k<budgetCount)player.quality=k;}
  else if(s=="hard")pick(rules::wanted.hard,3);else if(s=="size")pick(rules::wanted.size,3);else if(s=="sky")pick(rules::wanted.sky,rules::SkyCount);else if(s=="friendly")pick(rules::wanted.friendly,2);
  else if(s.compare(0,3,"key")==0){int i=atoi(n+3);if(i>=0&&i<bindsN&&((k>='A'&&k<='Z')||k==32))binds[i].key=(unsigned char)k;}}
 fclose(f);for(int i=0;i<bindsN;i++)for(int j=0;j<i;j++)if(binds[i].key==binds[j].key){for(int q=0;q<bindsN;q++)binds[q].key=was[q];return;}
}
static bool developer(){static const bool d=getenv("VEYRA_DEVELOPER")!=nullptr;return d;} // unseen worlds stay behind this for now
static void writePrefs();
static void writeChoices(){
 writePrefs();if(!savePath||!*savePath)return;std::string to=std::string(savePath)+".choices";FILE*f=fopen(to.c_str(),"wb");if(!f)return;
 // Bit 1 of v[5] belonged to the retired elemental trial. Never read or reuse it.
 unsigned v[6]={0x31484356,unsigned(wayChosen),calmPaper,calmFlash,unsigned(calmShake)|unsigned(3-horde::goreLevel)<<1,unsigned(!smear)|unsigned(!cam::wanted)<<2|unsigned(comicWanted>0)<<3|unsigned(!denoise)<<4};fwrite(v,sizeof v,1,f);fclose(f);
}
// How the body camera is set up, apart from the rest: one number for each part.
static void writeDials(){if(!savePath||!*savePath)return;FILE*f=fopen((std::string(savePath)+".lens").c_str(),"wb");if(!f)return;fwrite(cam::dial,sizeof cam::dial,1,f);fclose(f);}
static void readDials(){cam::resetDials();if(!savePath||!*savePath)return;
 if(FILE*f=fopen((std::string(savePath)+".lens").c_str(),"rb")){
  float v[cam::Dials];
  if(fread(v,sizeof v,1,f)!=1){fclose(f);return;}
  for(int i=0;i<cam::Dials;i++)if(v[i]>=cam::knob[i].lo-.001f&&v[i]<=cam::knob[i].hi+.001f)cam::dial[i]=v[i];
  // Upgrade only the stock 0.66/0.67 optics. The first three handling dials
  // belong to the player and may differ from the factory values.
  bool stock=v[cam::Fov]==125.f;
  for(int i=cam::Fov+1;i<cam::Dials&&stock;i++)stock=v[i]==cam::look_[cam::defaultLook][i];
  if(stock)cam::dial[cam::Fov]=cam::look_[cam::defaultLook][cam::Fov];
  fclose(f);return;}
 // Set in 0.41: how it moves is kept, how it looked is not.
 if(FILE*f=fopen((std::string(savePath)+".camera").c_str(),"rb")){float v[4];if(fread(v,sizeof v,1,f)==1)for(int i=0;i<3;i++)if(v[i+1]>=0&&v[i+1]<=2)cam::dial[i]=v[i+1];fclose(f);}}
static void(*toClipboard)(const char*)=nullptr; // belongs to the platform
static float dialsCopied=-9;
static std::string dialsText(){std::string t=std::string("Veyra camera: ")+cam::lookName[cam::lookNow()]+"\n"+views::rig().name+"\nOverlay "+cam::overlayName[cam::overlay]+"\n";char a[96],v[32];for(int i=0;i<cam::Dials;i++){cam::say(i,v);snprintf(a,sizeof a,"%s %s\n",cam::knob[i].name,v);t+=a;}return t;}
static void readChoices(){
 readPrefs();
 if(!savePath||!*savePath)return;FILE*f=fopen((std::string(savePath)+".choices").c_str(),"rb");if(!f)return;unsigned v[6];
 if(fread(v,sizeof v,1,f)==1&&v[0]==0x31484356&&v[1]<2){wayChosen=int(v[1]);calmPaper=v[2]&1;calmFlash=v[3]&1;calmShake=v[4]&1;horde::goreLevel=3-int(v[4]>>1&3);smear=!(v[5]&1);denoise=!(v[5]&16);cam::wanted=!(v[5]>>2&1);comicWanted=float(v[5]>>3&1);if(!developer())wayChosen=PaleShore;}fclose(f);
}
enum Page{PageStart,PagePause,PageSettings,PageControls,PageWorlds,PageName,PageFallen,PageMix,PageSquad,PageTunnelGuide,PageCamera,PageLens,PagePicture,PageCredits,PageJoin,PageLobby,PageMission};
static int page=PageStart,rootPage=PageStart; // the root is where Back leads
// Every world that was ever played, the latest first: worlds[0] is this one.
struct World{char name[28];State s;};
static std::vector<World> worlds;static int worldTop=0;
static char typed[25]="",offered[28]="";static bool renaming=false; // the name being typed, and the one suggested
static bool typing(){return menu&&page==PageName;}
enum Tab{TabGame,TabPicture,TabSound,TabVoice,TabControls};static int tab=TabGame;
#ifdef VEYRA_SQUAD
static const char*const tabNames[]={"Game","Picture","Sound","Voice","Controls"};constexpr int tabsN=5;static int tabAt(int i){return i;}
#else
static const char*const tabNames[]={"Game","Picture","Sound","Voice","Controls"};constexpr int tabsN=4;static int tabAt(int i){return i<3?i:TabControls;}
#endif
static const std::vector<int>& rowsOf(int k){
 using Rows=std::vector<int>;
 static const Rows back={RowBack};
 if(k==PageCredits||k==PageControls)return back;
 if(k==PageSettings){
  static Rows t[5],dev,studio;if(t[0].empty()){
   t[TabGame]={RowGore,RowText,RowShake,RowFlash,RowMotion,RowCredits};
   t[TabPicture]={RowScreen,RowDetail,RowSpatial,RowWorn,RowOverlay,RowBlur};
   studio={RowScreen,RowDetail,RowSpatial,RowMount,RowComic,RowWorn,RowColour,RowCamLook,RowTune+cam::Fov,RowBlur,RowDenoise,RowStats,RowRig,RowResetTab,RowBack};
   t[TabSound]={RowSound,RowGuns,RowDead,RowBed,RowVoices};
#ifdef VEYRA_SQUAD
   t[TabSound].push_back(RowTalkVolume);
#endif
   t[TabVoice]={RowVoice,RowListen,RowFriends};
   t[TabControls]={RowLook,RowAimSpeed,RowInvert};for(int i=RowBind;i<=RowBindEnd;i++)t[TabControls].push_back(i);
   dev=t[TabGame];dev.insert(dev.end(),{RowHour,RowDay,RowWeather,RowLamp,RowBack});
   for(auto&r:t){if(&r!=&t[TabVoice])r.push_back(RowResetTab);r.push_back(RowBack);}}
  if(developer()&&tab==TabPicture)return studio;
  return tab==TabGame&&developer()?dev:t[tab];}
 if(k==PageMission){static const Rows r={RowHard,RowSize,RowSky,RowFriendly,RowBack};return r;}
#ifdef VEYRA_SQUAD
 static const Rows host={RowCopy,RowLookup,RowAlternate,RowDial,RowStart,RowVoice,RowListen,RowFriends,RowLeave},
  lan={RowCopy,RowStart,RowVoice,RowListen,RowFriends,RowLeave},
  guide={RowPlayitDownload,RowPlayitTunnels,RowBack},
  tunnel={RowTarget,RowCopy,RowStart,RowVoice,RowListen,RowFriends,RowLeave},
  tunnelGame={RowTarget,RowCopy,RowVoice,RowListen,RowFriends,RowLeave,RowBack},
  crew={RowWalk,RowSettings,RowFriends,RowLeaveRoom},crewHost={RowWalk,RowInvite,RowSettings,RowFriends,RowLobby,RowLeaveRoom},
  voices={RowMute0,RowMute1,RowMute2,RowMute3,RowBack},
  ready={RowCallsign,RowOnline,RowPaste,RowJoin,RowLan,RowForward,RowTailnet,RowReceive,RowBack},
  end={RowLobby,RowLeaveRoom},visitor={RowLeaveRoom},
  accepting={RowCopy,RowLookup,RowAlternate,RowLeave},trying={RowReply,RowVoice,RowListen,RowLeave},waiting={RowVoice,RowListen,RowFriends,RowLeave},talk={RowVoice,RowListen,RowFriends,RowLeave,RowBack},
  server={RowCopy,RowLookup,RowAlternate,RowDial,RowVoice,RowListen,RowFriends,RowLeave,RowBack},
  serverLan={RowCopy,RowVoice,RowListen,RowFriends,RowLeave,RowBack};
 if(k==PageTunnelGuide)return guide;
 if(k==PageJoin){static const Rows enter={RowCode,RowGo,RowCallsign,RowBack},wait={RowBack};return squad::connected()?wait:enter;}
 if(k==PageLobby){static Rows r;r={RowReady};if(!squad::guest())r.push_back(RowInvite);r.push_back(RowMission);r.push_back(RowCallsign);
  for(int i=1;i<4;i++)if(squad::removable(i))r.push_back(RowRemove1+i-1);
  r.push_back(RowSettings);r.push_back(RowLeaveRoom);return r;}
 if(k==PageSquad){
  if(squad::muting)return voices;
  if(!squad::connected())return ready;
  if(squad::linkWaiting())return accepting;
  if(squad::canReply())return trying;
  if(squad::forwardHost())return squad::inMission?tunnelGame:tunnel;
  if(squad::guest())return squad::inMission?talk:waiting;
  if(squad::inMission)return squad::online?server:serverLan;
  return squad::online?host:lan;
 }
 static const Rows door={RowWalk,RowHost,RowEnter,RowSettings,RowQuit},dev={RowWalk,RowMode,RowHost,RowEnter,RowWorlds,RowSettings,RowQuit};
 if(k==PageStart)return developer()?dev:door;
 if(k==PagePause&&squad::inMission)return squad::guest()?crew:crewHost;
 if(k==PageFallen&&squad::inMission)return squad::guest()?visitor:end;
#else
 static const Rows door={RowWalk,RowSettings,RowQuit},dev={RowWalk,RowMode,RowWorlds,RowSettings,RowQuit};if(k==PageStart)return developer()?dev:door;
#endif
 static const Rows pause={RowWalk,RowHorde,RowMap,RowPhoto,RowWorlds,RowSettings,RowQuit},naming={RowCreate,RowShuffle,RowBack},
  after={RowAgain,RowMission,RowHorde},fight={RowWalk,RowSettings,RowPhoto,RowHorde},picking={RowWalk,RowSettings,RowHorde};
 static std::vector<int> list[worldsShown+1];
 if(k==PageCamera||k==PageLens||k==PagePicture){if(!developer())return back;static std::vector<int> r[3];if(r[0].empty()){
   r[0]={RowCamLook,RowOverlay,RowCamLens,RowCamPicture,RowTune+cam::Sway,RowTune+cam::Free,RowTune+cam::Weight,RowTuneCopy,RowTuneReset,RowBack};
   for(int i=cam::Fov;i<cam::Detail;i++)r[1].push_back(RowTune+i);for(int i=cam::Detail;i<cam::Dials;i++)r[2].push_back(RowTune+i);r[1].push_back(RowBack);r[2].push_back(RowBack);}return r[k-PageCamera];}
 if(k==PageName)return naming;if(k==PageFallen)return after;if(k==PagePause)return pickingPower()?picking:hordeOn()?fight:pause;
 if(k==PageWorlds){int n=int(mn(worldsShown,mx(0,int(worlds.size())-worldTop)));auto&l=list[n];if(l.empty()){for(int i=0;i<n;i++)l.push_back(RowWorld+i);if(n)l.push_back(RowRename);if(developer())l.push_back(RowNew);l.push_back(RowBack);}return l;}
 return back;
}
static void suggest();
static void turnTo(int k){if(k==PageFallen)rootPage=k;int from=page;page=k;if(k==PageStart||k==PagePause)rootPage=k;if(k==PageWorlds)worldTop=0;if(k==PageName){typed[0]=0;suggest();}
 binding=-1;
 struct Way{int from,row;};static const Way ways[]={{PageCredits,RowCredits},{PageLens,RowCamLens},{PagePicture,RowCamPicture},{PageCamera,RowRig},{PageSettings,RowSettings},{PageWorlds,RowWorlds},{PageMission,RowMission},{PageJoin,RowEnter},{PageSquad,RowFriends}};
 sel=rowsOf(k)[0];if(from==PageName&&k==rootPage)sel=RowWalk;else for(auto&w:ways)if(w.from==from&&from!=k)for(int r:rowsOf(k))if(r==w.row)sel=r;}
static void openMenu(){menu=1;showMap=0;turnTo(PagePause);sel=RowWalk;}
static void(*flipScreen)()=nullptr;static bool fullScreen=false; // the window belongs to the platform
void beginHint();
static bool hintLater=false; // the keys are shown once, on arrival
void closeMenu(){menu=0;ttl=0;if(rootPage==PageStart){page=rootPage=PagePause;}if(firstWalk){firstWalk=false;hintLater=true;}}
// The last frames as they really arrived, for the performance display.
namespace pace_{
 static float log_[600];static int at_=0,late=0,seen=0;static float worst=0;
 static float back(int i){return log_[(at_+599-i)%600];}
 static void add(float dt){ // a frame that misses its turn leaves the last one standing
  log_[at_]=dt*1000;at_=(at_+1)%600;late=seen=0;worst=0;float t=0;
  for(int i=0;i<600;i++){float ms=back(i);if(ms<=0||(t+=ms)>10000)break;seen++;worst=mx(worst,ms);if(ms>20.5f)late+=int(ms/16.67f-.23f);}
 }
}
// ---- Going anywhere -------------------------------------------------------
// The map takes a click anywhere. The pin settles on the nearest spot with room
// to stand, or on open water, where the walker arrives swimming.

static bool roomToStand(float x,float z){
 if(absf(x)>3980||absf(z)>3980||inRock(x,z))return false;
 float h=ground(x,z)-waterAt(x,z);if(h<.25f||slopeAt(x,z)>.62f)return false;
 return !nearTrunk(x,z,.70f);
}
static void openView(float x,float z,float&yaw,float&pitch){ // face the widest view
 float ear=mx(ground(x,z),waterAt(x,z))+1.7f,best=1e9f;yaw=player.yaw;pitch=-.03f;
 for(int k=0;k<24;k++){float a=k*TAU/24,top=-.5f,mean=0;int n=0;for(float d=6;d<1400;d*=1.35f){float u=x+sin(a)*d,v=z-cos(a)*d;if(absf(u)>4000||absf(v)>4000)break;float e=(mx(relief(u,v),waterAt(u,v))-ear)/d;top=mx(top,e);mean+=e;n++;}
  // Neither a wall in the face nor an empty sea: some land to look at, some way off.
  float s=absf(top-.10f)+.25f*mx(0,top-.3f)-.10f*(n?mean/n:0);if(s<best){best=s;yaw=a;pitch=clamp(top*.35f-.05f,-.16f,.10f);}}
}
// Where a new game opens: of the named places, the one that sees most of its
// world, facing that way. Far land and water count, high land more, and a hill
// in the face hides whatever lies behind it. Some sky must show, and the two
// high places are left out: they mostly face walls of rock.
static void openGrandly(){
 float best=-1;State pick=player;
 for(int i=0;i<4;i++){arrive(i);float x=player.x,z=player.z,ear=eyeHeight,see[32],top[32];
  for(int k=0;k<32;k++){float a=k*TAU/32,up=-9,sum=0;for(float d=8;d<3600;d*=1.13f){float u=x+sin(a)*d,v=z-cos(a)*d;if(absf(u)>4000||absf(v)>4000)break;float e=(mx(relief(u,v),waterAt(u,v))-ear)/d;if(e>up-.0004f){if(d>170)sum+=relief(u,v)>waterAt(u,v)?1+9*clamp(e,0,.35f):.55f;up=mx(up,e);}}see[k]=sum-90*mx(0,up-.30f)-(up<.02f?6.f:0.f);top[k]=up;}
  for(int k=0;k<32;k++){float s=see[k]+.8f*(see[(k+1)&31]+see[(k+31)&31])+.5f*(see[(k+2)&31]+see[(k+30)&31]);if(s>best){best=s;pick=player;pick.yaw=k*TAU/32;pick.pitch=clamp(top[k]*.30f-.03f,-.12f,.09f);}}}
 player.x=pick.x;player.z=pick.z;player.yaw=pick.yaw;player.pitch=pick.pitch;resetMotion();
}
static bool dropPin(float x,float z){
 x=clamp(x,-3960,3960);z=clamp(z,-3960,3960);Pin p{true,false,x,z,0,nullptr,0,0};
 float u,t;int cave=hollows::at(x,z,u,t);
 if(cave>=0){
  if(landingClear(x,z,true,p.y)){
   p.below=true;p.yaw=player.yaw;pin=p;
  }else{
   p=caveDoor(cave);
   if(!p.on||len(x-p.x,z-p.z)>32)return false;
   pin=p;
  }
  foley::send(foley::Pin,.40f);return true;
 }
 float deep=waterAt(x,z)-ground(x,z);
 if(!inRock(x,z)&&deep>1.5f)p.water=true;
 else{bool ok=false;for(float r=0;r<=260&&!ok;r+=r<24?1.5f:5){int n=r==0?1:int(mx(8,TAU*r/(r<24?1.8f:6)));for(int k=0;k<n&&!ok;k++){float u=x+r*cos(k*TAU/n),v=z+r*sin(k*TAU/n);if(roomToStand(u,v)){p.x=u;p.z=v;ok=true;}}}
  if(!ok)return false;}
 p.y=mx(ground(p.x,p.z),waterAt(p.x,p.z));openView(p.x,p.z,p.yaw,p.pitch);pin=p;foley::send(foley::Pin,.40f);return true;
}
static float arriving=0; // a short dark breath while the new place is made ready
static void teleport(){
 if(!pin.on)return;
 arriving=1;foley::send(foley::Whoosh,.40f);player.x=pin.x;player.z=pin.z;player.yaw=pin.yaw;player.pitch=pin.pitch;startBelow=pin.below;
 resetMotion();closeMenu();showMap=0;char a[96];
 if(pin.name){sprintf(a,"%s",pin.name);announce(a);}pin.on=false;
}
// ---- Other worlds ----------------------------------------------------------
// A new game draws a world from a number nobody has seen, looks it over, and
// draws another if it is not fit to walk. That takes about ten seconds, on a
// thread of its own, so the window stays alive.
static const U approved[]={90210,777,11,606,404,6174}; // walked end to end by the checks; the fallback
static U islandAsked;static int islandWait;static bool freshWorld,returning,worldInline=false;static State returnTo;static char comingName[28];
static bool sane(const State&a){return a.id==player.id&&a.quality>=0&&a.quality<budgetCount&&a.grade>=0&&a.grade<looks&&a.preset>=0&&a.preset<5&&absf(a.x)<=3998&&absf(a.z)<=3998&&a.hour>=0&&a.hour<24&&absf(a.pitch)<1.56f&&absf(a.yaw)<1e6&&a.volume>=0&&a.volume<=1;}
static bool readPlace(const char*tail,State&a){
 if(!savePath)return false;FILE*f=fopen((std::string(savePath)+tail).c_str(),"rb");if(!f)return false;
 bool ok=fread(&a,sizeof a,1,f)==1&&sane(a);fclose(f);return ok;
}
// ---- Names ---------------------------------------------------------------
static void nameFor(U k,char*out){ // a name that goes with the number, for anyone who does not want to think of one
 if(handmade(k)){snprintf(out,28,"%s",k==7321?"Veyra":k==42?"Kestrel":"Juniper");return;}
 static const char*a[]={"Heron","Amber","Selkie","Rowan","Petrel","Silver","Raven","Hazel","Tern","Hollow","Curlew","Winter","Otter","Larch","Osprey","Quiet","Marten","Ember","Alder","Morning"},
  *b[]={"Skerry","Fell","Sound","Holm","Reach","Haven","Isle","Water","Moor","Strand","Rise","Vale"};
 RNG r{hash1(k*29+5)};r.next();int i=int(r.next()*19.99f),j=int(r.next()*11.99f);snprintf(out,28,"%s %s",a[i],b[j]);
}
static bool nameTaken(const char*n){for(auto&w:worlds)if(!strcasecmp(w.name,n))return true;return false;}
static void suggest(){static std::random_device dice;char was[28];memcpy(was,offered,28);for(int k=0;k<40;k++){nameFor(dice()|0x80000000u,offered);if(!nameTaken(offered)&&strcmp(was,offered))break;}}
static void uiText(const char*s){ // printable letters only: they are all the lettering has
 if(!typing())return;size_t n=strlen(typed);for(;*s&&n<sizeof typed-1;s++)if(*s>=32&&*s<127&&(*s!=' '||n))typed[n++]=*s;typed[n]=0;sel=RowCreate;}
static void uiErase(){size_t n=strlen(typed);if(typing()&&n)typed[n-1]=0;}
static void chosenName(char*out){snprintf(out,28,"%s",typed);for(size_t n=strlen(out);n&&out[n-1]==' ';)out[--n]=0;if(!out[0])snprintf(out,28,"%s",offered);}
// ---- The list of worlds --------------------------------------------------
static void writeWorlds(){
 if(!savePath)return;std::string to=std::string(savePath)+".worlds",part=to+".new";FILE*f=fopen(part.c_str(),"wb");if(!f)return;
 unsigned head[2]={0x31575956,(unsigned)worlds.size()};bool ok=fwrite(head,sizeof head,1,f)==1&&(worlds.empty()||fwrite(worlds.data(),sizeof(World),worlds.size(),f)==worlds.size());ok=!fclose(f)&&ok;
 if(ok){
#ifdef _WIN32
  remove(to.c_str());
#endif
  rename(part.c_str(),to.c_str());}
}
static void keepWorlds(const State&s){if(!worlds.empty()&&worlds[0].s.key==s.key){worlds[0].s=s;writeWorlds();}}
static State whereNow(){State a=player;a.fixed=(a.fixed&1)|(hollows::stand(a.x,a.z,feet).under?2:0);return a;}
static void enterWorld(const char*name){ // to the front of the list, new or not
 for(size_t i=0;i<worlds.size();i++)if(worlds[i].s.key==seed){World w=worlds[i];w.s=whereNow();worlds.erase(worlds.begin()+i);worlds.insert(worlds.begin(),w);writeWorlds();return;}
 World w{};snprintf(w.name,28,"%s",name);w.s=whereNow();worlds.insert(worlds.begin(),w);writeWorlds();
}
static void recall(bool resume){
 worlds.clear();worldTop=0;if(!savePath)return;
 if(FILE*f=fopen((std::string(savePath)+".worlds").c_str(),"rb")){unsigned head[2];if(fread(head,sizeof head,1,f)==1&&head[0]==0x31575956&&head[1]<10000)for(unsigned i=0;i<head[1];i++){World w;if(fread(&w,sizeof w,1,f)!=1)break;w.name[27]=0;if(sane(w.s))worlds.push_back(w);}fclose(f);}
 else for(const char*tail:{".last",".home"}){State a;if(!readPlace(tail,a)||(resume&&a.key==seed))continue;World w{};nameFor(a.key,w.name);w.s=a;worlds.push_back(w);} // from before worlds had names
 if(resume){char n[28];nameFor(seed,n);enterWorld(n);}
}
static void sailTo(U to,const State*back=nullptr){
 if(islandAsked)return;saveGame();returning=back!=nullptr;if(back)returnTo=*back;freshWorld=!to;
 islandAsked=to?to:1;islandWait=0;worldSince=0;
}
static bool centred=false,raidAsked=false;static bool middling(U);
static U unseen(){static std::random_device dice;U k;bool used;do{do k=dice()|0x80000000u;while(centred&&!middling(k));used=k==seed;for(auto&w:worlds)used|=w.s.key==k;}while(used);return k;}
static void newGame(){renaming=false;turnTo(PageName);}
static void createWorld(){
 char n[28];chosenName(n);
 if(renaming){renaming=false;if(!worlds.empty()){snprintf(worlds[0].name,28,"%s",n);writeWorlds();}turnTo(PageWorlds);return;}
 snprintf(comingName,28,"%s",n);bool first=firstWalk;closeMenu();showMap=0;firstWalk=first;sailTo(0);firstWalk=false;
}
static void chooseWorld(int i){
 i+=worldTop;if(i<0||i>=(int)worlds.size())return;closeMenu();showMap=0;if(worlds[i].s.key==seed)return;
 snprintf(comingName,28,"%s",worlds[i].name);State a=worlds[i].s;sailTo(a.key,&a);
}
static void raiseWorld(){ // touches only the land, never the pictures
 if(!freshWorld){makeWorld();hollows::await();return;}
 hasty=true; // land that does not join up is dropped before its caves are dug
 for(int k=0,dug=0;;k++){bool last=dug>=6||k>60;seed=last?approved[hash1(unseen())%6]:unseen();makeWorld();if(!landFits)continue;hollows::await();dug++;if(last||worthy::island())break;}
 hasty=false;centred=false;
}
static void landfall(){
 if(!islandAsked)return;
 if(!worldBusy){
  if(++islandWait<3)return; // let the word reach the screen first
  worldBusy=1;seed=islandAsked;if(worldInline){raiseWorld();worldBusy=2;}else std::thread([]{pthread_setname_np("world");raiseWorld();worldBusy=2;}).detach();
 }
 if(worldBusy!=2)return;
 worldBusy=0;islandAsked=0;memset(keys,0,sizeof keys);player.key=seed;uploadWorld();pin.on=false;arrive(0);
 if(returning){player.x=returnTo.x;player.z=returnTo.z;player.yaw=returnTo.yaw;player.pitch=returnTo.pitch;startBelow=returnTo.fixed&2;resetMotion();settleIn();}
 else if(freshWorld){openGrandly();player.hour=8.6f;player.preset=0;}
 returning=false;arriving=1;
#ifdef VEYRA_SQUAD
 if(squad::temporary())return;
#endif
 if(borrowed)return;
 enterWorld(comingName);saveGame();announce(comingName);ttl=3.4f;
}
static void visitOverlook(){
 ascent::surveyRidge();if(!outlook::count)return;
 auto a=outlook::spot;player.x=a.x;player.z=a.z;player.pitch=a.pitch;player.yaw=a.yaw;
 resetMotion();closeMenu();showMap=0;announce(a.name);
}
static void visitHollow(int i){
 if(!toDoor(i)){announce("No clear entrance");return;}closeMenu();showMap=0;announce(hollows::site[i].name);
}
#include "horde/waves.h"
#include "raid/raid.h"
static void archiveSettings(float* a){
 a[0]=raid::waking()&&!photo?sm(raid::wakeFor-.12f,4.48f,raid::wake_.t):0.f;
 a[1]=raid::lowFlash?.22f:1.f;a[2]=raid::lowMotion||raid::lowShake?0.f:1.f;a[3]=raid::wake_.t;
}
static bool hordeOn(){return raid::on;}
static bool pickingPower(){return raid::on&&(raid::holding()||raid::visionOpen());}
// The stone belongs in the middle. If this island keeps its caves near its edge
// another is raised that does not.
static bool middling(U k){if(!(k>>31))return false;RNG q{hash1(k*11+77)};q.next();float x=8*fl(-20+345*q.next()),z=8*fl(-52+172*q.next());return x>40&&x<560&&z>-300&&z<260;}
// Someone standing on another island is taken to Veyra for the mission and brought
// back to the same spot at the same hour. Nothing of theirs is written meanwhile.
static State lentFrom;
static void startRaid(){
 if(!armed::loaded){announce("The weapons are missing from this copy");return;}
 raidAsked=true;if(seed==paleKey)return;
 saveGame();lentFrom=whereNow();borrowed=true;snprintf(comingName,28,"The Pale Shore");sailTo(paleKey);
}
static void giveBack(){if(!borrowed||raid::on||islandAsked||worldBusy||raidAsked)return;borrowed=false;State a=lentFrom;char n[28];nameFor(a.key,n);for(auto&w:worlds)if(w.s.key==a.key)snprintf(n,28,"%s",w.name);snprintf(comingName,28,"%s",n);sailTo(a.key,&a);}
// The quiet way in: Veyra, where it was last left, or its first beach.
static void startWalk(){
 closeMenu();showMap=0;if(seed==paleKey||developer())return;
 snprintf(comingName,28,"Veyra");for(auto&w:worlds)if(w.s.key==paleKey){State a=w.s;snprintf(comingName,28,"%s",w.name);sailTo(paleKey,&a);return;}
 sailTo(paleKey);
}
static bool borrowedNow(){return borrowed;}
static const State* hordeKept(){return raid::on?&raid::before:nullptr;}
#ifdef VEYRA_SQUAD
#include "squad/game.h"
#include "squad/lobby.h"
#include "squad/menu.h"
#endif
static int squadHome(){
#ifdef VEYRA_SQUAD
 if(rootPage==PageStart&&squad::inLobby()&&!squad::advanced)return PageLobby;
#endif
 return rootPage;
}
static void resetTab(){
 auto&p=player;
 if(tab==TabGame){horde::goreLevel=3;subtitleSize=1;calmPaper=calmFlash=calmShake=false;raid::lowMotion=raid::lowFlash=raid::lowShake=armed::softShake=false;}
 if(tab==TabPicture){
  p.quality=1;wantSpatial=false;cam::wanted=true;cam::overlay=cam::Footage;smear=true;
  // Reset only the settings shown on this page. Keep the saved lens and weapon handling.
  if(developer()){views::selected=views::defaultMount;p.grade=0;comicWanted=0;cam::resetDials();denoise=true;stats=0;writeDials();}
 }
 if(tab==TabSound){p.volume=.5f;for(auto&v:foley::volume)v=1;talkVolume=1;}
 if(tab==TabControls){p.sensitivity=.0037f;aimSpeed=1;invertLook=false;for(auto&b:binds)b.key=b.usual;}
 writeChoices();
}
void cycle(int i,int d){
 if(i>=RowBind&&i<=RowBindEnd){binding=i-RowBind;return;}
#ifdef VEYRA_SQUAD
 if(squad::simpleRow(i,d))return;
 if(i==RowSquad||page==PageSquad||page==PageTunnelGuide){squad::selectRow(i,d);return;}
 if(squad::inMission){
  if(i==RowHorde||i==RowQuit){squad::leave();if(i==RowQuit)quitGame=true;return;}
  if(i==RowPhoto||i==RowHour||i==RowDay||i==RowWeather)return;
 }
#endif
 auto&p=player;
 if(i>=RowTune&&i<=RowTuneEnd){int n=i-RowTune;cam::dial[n]=cam::snap(n,cam::dial[n]+d*cam::knob[n].step);writeDials();return;}
 switch(i){
 case RowWalk:if(rootPage==PageStart){if(wayChosen==PaleShore&&!hordeOn()){closeMenu();showMap=0;hintLater=false;startRaid();}else startWalk();return;}showMap=0;closeMenu();return;
 case RowMode:wayChosen^=1;writeChoices();break;
 case RowSpatial:if(supportsSpatial()&&p.quality!=extremeQuality){wantSpatial=!wantSpatial;writePrefs();}break;
 case RowDenoise:denoise=!denoise;writeChoices();break;
 case RowBlur:smear=!smear;writeChoices();break;
 case RowComic:comicWanted=1-comicWanted;writeChoices();return;
 case RowMount:{
  views::selected=(views::selected+views::count+d)%views::count;
  // Complete outstanding free aim without changing the shooter's bearing.
  p.yaw+=cam::freeX;p.pitch=clamp(p.pitch+cam::freeY,-1.48f,1.48f);
  cam::freeX=cam::freeY=0;cam::b_={};light::fresh=true;writePrefs();
  if(!menu){if(raid::on)views::labelTime=1.65f;else{announce(views::rig().name);ttl=1.4f;}}return;}
 case RowOverlay:cam::overlay=(cam::overlay+cam::OverlayCount+d)%cam::OverlayCount;writePrefs();return;
 case RowWorn:cam::wanted=!cam::wanted;writeChoices();if(!menu)announce(cam::wanted?"Body camera":"Clear view");break;
 case RowMotion:calmPaper=!calmPaper;raid::lowMotion=calmPaper;writeChoices();break;
 case RowFlash:calmFlash=!calmFlash;raid::lowFlash=calmFlash;writeChoices();break;
 case RowShake:calmShake=!calmShake;armed::softShake=raid::lowShake=calmShake;writeChoices();break;
 case RowHour:p.hour+=d*1.5f;if(p.hour>=24)p.hour-=24;if(p.hour<0)p.hour+=24;break;
 case RowDay:p.fixed=!p.fixed;break;
 case RowWeather:p.preset=(p.preset+5+d)%5;if(!menu)announce(climates[p.preset]);break;
 case RowLamp:lampKnown=true;lampOn=!lampOn;if(!menu&&!photo)announce(lampOn?"Headlight on":"Headlight off");break;
 case RowMap:showMap=true;menu=0;break;
 case RowPhoto:enterPhoto();break;
 case RowColour:p.grade=(p.grade+looks+d)%looks;writePrefs();if(!menu)announce(grades[p.grade]);break;
 case RowDetail:p.quality=(p.quality+budgetCount+d)%budgetCount;writePrefs();if(!menu)announce(budgets[p.quality]);break;
 case RowStats:stats=(stats+3+d)%3;writePrefs();if(!menu&&!stats)announce("Performance display off");break;
 case RowSound:p.volume=clamp(p.volume+.05f*d);break;
 case RowLook:p.sensitivity=clamp(p.sensitivity+d*.00023f,.00055f,.006f);break;
 case RowHorde:if(hordeOn()){raid::leave();if(developer())closeMenu();else{menu=1;showMap=0;turnTo(PageStart);}}else{closeMenu();showMap=0;startRaid();}return;
 case RowAgain:closeMenu();raid::again();return;
 case RowQuit:if(hordeOn())raid::leave();saveGame();quitGame=true;break;
 case RowScreen:if(flipScreen)flipScreen();break;
 case RowMix:turnTo(PageMix);return;
 case RowRig:if(developer())turnTo(PageCamera);return;
 case RowMission:turnTo(PageMission);return;
 case RowHard:rules::wanted.hard=(unsigned char)((rules::wanted.hard+3+d)%3);writePrefs();break;
 case RowSize:rules::wanted.size=(unsigned char)((rules::wanted.size+3+d)%3);writePrefs();break;
 case RowSky:rules::wanted.sky=(unsigned char)((rules::wanted.sky+rules::SkyCount+d)%rules::SkyCount);writePrefs();break;
 case RowFriendly:rules::wanted.friendly^=1;writePrefs();break;
 case RowTalkVolume:talkVolume=clamp(talkVolume.load()+d*.05f);writePrefs();break;
 case RowAimSpeed:aimSpeed=mn(2,mx(.2f,aimSpeed+d*.05f));writePrefs();break;
 case RowInvert:invertLook=!invertLook;writePrefs();break;
 case RowResetTab:resetTab();return;
 case RowTuneReset:
  cam::resetDials();cam::overlay=cam::Footage;cam::wanted=true;
  if(views::selected!=views::defaultMount)cycle(RowMount,views::defaultMount-views::selected);
  writeDials();writeChoices();return;
 case RowTuneCopy:if(toClipboard)toClipboard(dialsText().c_str());dialsCopied=elapsed;return;
 case RowCamLook:{int n=cam::lookNow();n=n==cam::Looks?(d>0?0:cam::Looks-1):(n+d+cam::Looks)%cam::Looks;cam::wear(n);if(!cam::wanted){cam::wanted=true;writeChoices();}writeDials();return;}
 case RowCamLens:turnTo(PageLens);return;
 case RowCamPicture:turnTo(PagePicture);return;
 case RowGuns:case RowDead:case RowVoices:case RowBed:{auto&a=foley::volume[i-RowGuns];a=clamp(a.load()+d*.05f);writePrefs();}break;
 case RowGore:horde::goreLevel=(horde::goreLevel+4+d)%4;writeChoices();
  if(!horde::goreLevel){armed::stained=0;armed::bits.clear();horde::pools.clear();}break;
 case RowText:subtitleSize=(subtitleSize+5+d)%4-1;writePrefs();break;
 case RowSettings:turnTo(PageSettings);break;
 case RowControls:turnTo(PageControls);break;
 case RowCredits:turnTo(PageCredits);return;
 case RowWorlds:turnTo(PageWorlds);break;
 case RowRename:renaming=true;turnTo(PageName);if(!worlds.empty())snprintf(typed,sizeof typed,"%s",worlds[0].name);break;
 case RowCreate:createWorld();return;
 case RowShuffle:typed[0]=0;suggest();break;
 case RowBack:if(page==PageName&&renaming){renaming=false;turnTo(PageWorlds);}else turnTo(page==PageLens||page==PagePicture?PageCamera:page==PageCamera||page==PageCredits?PageSettings:squadHome());break;
 case RowNew:newGame();return;
 default:if(i>=RowWorld&&i<RowRename)chooseWorld(i-RowWorld);break;
 }
}
static bool slider(int),stepper(int);
static void turnTab(int d){int at=0;for(int i=0;i<tabsN;i++)if(tabAt(i)==tab)at=i;tab=tabAt((at+tabsN+d)%tabsN);binding=-1;sel=rowsOf(PageSettings)[0];}
void zoomChart(float amount,float fx,float fy);static void panChart(float dx,float dz);static float wantStep();
static int armedHint=2;
void keyEvent(int k,bool down){
 if(k<0||k>255)return;
 if(binding>=0){ // the next key pressed is the answer
  if(down&&k!=16){int n=binding;binding=-1;if(k!=27&&k!=13&&!rebind(n,k))binding=n;else writePrefs();}
  return;}
#ifdef VEYRA_SQUAD
 if(squad::entering()){if(!menu)k=meant(k);}else
#endif
 if(!menu&&!photo&&!showMap)k=meant(k);if(!k)return;
#ifdef VEYRA_SQUAD
 if(k==9&&(squad::connected()||squad::scores.held)){
  squad::scores.held=down&&squad::link.live();return;
 }
 if(down&&squad::editingName){
  if(k==13)squad::finishName(true);
  else if(k==27)squad::finishName(false);
  return;
 }
 if(down&&squad::requestKey(k))return;
 if(k=='V'&&squad::connected()){squad::radio.pressed=down&&!menu;return;}
 if(down&&menu){
  if(page==PageSquad&&(k=='?'||k=='/')&&squad::hasGuide(sel)){squad::showGuide();return;}
  if(page==PageTunnelGuide&&(k=='?'||k=='/')){squad::selectRow(RowBack);return;}
  if((page==PageSquad||page==PageTunnelGuide)&&k==27){squad::selectRow(RowBack);return;}
 }
 if(down&&squad::connected()&&k=='O')return;
 if(down&&!menu&&!keys[k]&&squad::action(k)){keys[k]=true;return;}
#endif
 if(islandAsked){keys[k]=false;return;} // nobody is anywhere yet
 if(!down){keys[k]=false;return;}
 if(keys[k])return;
 keys[k]=true;
 if(typing()&&k!=27&&k!=13&&k!=38&&k!=40)return; // letters are for the name
 // Escape still pauses. A choice must consume Space before jump, and O before photo mode.
 if(raid::on&&!photo&&!showMap&&raid::handKey(k))return;
 if(k=='L'&&!showMap&&!photoHold){cycle(RowLamp,1);return;}
 if(photo){photoKey(k);return;}
 if(k==27){if(showMap)showMap=0;else if(menu){if(page!=rootPage)cycle(RowBack,1);else if(page==PagePause)closeMenu();}else openMenu();walkMode=0;ttl=0;saveGame();return;}
 bool title=menu&&rootPage==PageStart; // nothing but the menu's own keys there
 if((k=='M'||k==9)&&!title&&!hordeOn()){showMap=!showMap;menu=0;walkMode=0;return;}
 if(k== 'H'){cycle(RowStats,1);return;}
 if(showMap){
  if(k=='G'){zoomMap=!zoomMap;return;}
  if(k=='='||k=='+')zoomChart(1.5f,-1,-1);
  if(k=='-')zoomChart(1/1.5f,-1,-1);
  if(k==13)teleport();
  {float s=wantStep();if(k==37)panChart(-s,0);if(k==39)panChart(s,0);if(k==38)panChart(0,-s);if(k==40)panChart(0,s);}
  return;
 }
 if(k=='O'&&!title){if(!pickingPower())enterPhoto();return;}
 if(menu){
  bool turns=slider(sel)||stepper(sel);auto&r=rowsOf(page);int n=int(r.size()),at=0;for(int i=0;i<n;i++)if(r[i]==sel)at=i;
  if(page==PageWorlds){ // the list slides under the last row and the first
   if((k==40||k=='S')&&sel==RowWorld+worldsShown-1&&worldTop+worldsShown<(int)worlds.size()){worldTop++;return;}
   if((k==38||k=='W')&&sel==RowWorld&&worldTop){worldTop--;return;}}
  if(k==40||k=='S')sel=r[(at+1)%n];
  if(k==38||k=='W')sel=r[(at+n-1)%n];
  if(page==PageSettings&&(k=='Q'||k=='E'||k==9)){turnTab(k=='Q'?-1:1);return;}
  if(k==13||k==32||((k==37||k==39||k=='A'||k=='D')&&turns))cycle(sel,k==37||k=='A'?-1:1);
  return;
 }
 // Consume the press here, so it cannot also select Retry or queue a jump.
 if(raid::on&&!menu&&!photo&&!showMap&&(k==13||k==32)){
#ifdef VEYRA_SQUAD
  if(!squad::inMission)
#endif
  {
   if(raid::waking()){raid::wake_.t=raid::wakeFor;raid::wakeTick(0);raid::hush();raid::gap=.36f;raid::say(raid::Lab6,false);raid::beamUp=1;return;}
   if(raid::phase==raid::Breaking&&raid::clock_>.8f){
    raid::hush();raid::said[raid::Out2]=raid::said[raid::Out3]=true;
    raid::clock_=raid::cutAt+9.61f;return;
   }
   if(raid::phase==raid::Dead&&raid::clock_>1.2f){
    raid::hush();raid::said[raid::Dead1]=true;raid::clock_=9.1f;return;
   }
  }
 }
 if(raid::on&&raid::phase==raid::Boat&&(k==32||k==13||k=='E')){raid::hurry=1;return;}
 if(k==32){leap=true;return;}
 if(developer()&&(k=='['||k==']')&&!showMap&&!raid::cine&&!raid::loose.on){cycle(RowMount,k==']'?1:-1);return;}
 if(raid::on&&k=='N'){cycle(RowWorn,1);return;}
 if(raid::on&&k=='F'){raid::signalPost();return;}
 if(raid::on&&k=='C')return;
 if(raid::on&&gifts::down())return;
 if(raid::on&&raid::waking())return;
 if(raid::on&&k=='X'){raid::flareKey();return;}
 if(raid::on&&k=='E'&&raid::use())return;
 if(k=='G'&&!hordeOn()){if(!armed::loaded)announce("The weapons are missing from this copy");else{armed::bring(!armed::on);if(armed::on&&armedHint-->0){announce("Click to fire. Right click to aim. R reloads, 1 and 2 switch");ttl=6;}}return;}
 if(armed::on){
  if(k=='R'){armed::reload();return;}
  if(k>='1'&&k<='6'){int w=armed::nth(k-'1');if(w>=0)armed::swap(w);return;}
  if(k=='Q'&&armed::signalOut()){armed::signalAway();return;}
  if(k=='Q'){armed::swap(armed::armed_have(armed::lastHeld)&&armed::lastHeld!=armed::now?armed::lastHeld:armed::along_(1));return;}
  if(k=='E'){armed::strike();return;}
 }
 if(k=='V'){walkMode=!walkMode;announce(walkMode?"Walking on. S to stop":"Manual walking");}
 if(k=='T')cycle(RowHour,keys[16]?-1:1);
 if(k=='P'){cycle(RowDay,1);announce(player.fixed?"Time held":"Time flows");}
 if(k=='C')cycle(RowWeather,1);
 if(k=='F')cycle(RowColour,1);
 if(k=='Q'&&keys[16])cycle(RowDetail,1); // Shift too: Q sits beside W and A
 if(k=='B'){player.volume=player.volume>.01f?0:.5f;announce(player.volume>0?"Sound on":"Sound off");}
 if(k=='R'){saveGame();announce("Place saved");}
}
void look(float dx,float dy){
 if(menu||showMap||photoHold||islandAsked||raid::loose.on||raid::waking())return;
 if(raid::cine){
  if(raid::riding&&!raid::shownEnd){
   float k=player.sensitivity*mix(1.f,aimZoom*aimSpeed,armed::aim);
   raid::ride.pan+=dx*k;
   if(raid::gone_)raid::ride.pan=clamp(raid::ride.pan,-1.27f,1.27f);
   raid::ride.tilt=clamp(raid::ride.tilt+(invertLook?dy:-dy)*k,-1.3f,1.55f);
  }
  return;
 }
 if(raid::on&&raid::visionOpen()){raid::visionLook(dx);return;}
 float slow=photo?lensNow()/.568f:keys['Z']?.5f:mix(1.f,aimZoom*.86f*aimSpeed,armed::aim)*horde::cling();if(invertLook)dy=-dy;
 float turn_=dx*player.sensitivity*slow,tip_=-dy*player.sensitivity*slow;if(!photo)armed::turnHands(turn_,tip_);
 player.yaw+=turn_;player.pitch=clamp(player.pitch+tip_,-1.48f,1.48f);
}
void climate(float dt){
 auto&p=player;
 float c=.17f+.78f*noise(elapsed*.0058f,18.37f,seed);
 float r=sm(.625f,.9f,c);
 float m=sm(.53f,.95f,c)*.24f+.025f;
 if(p.preset){c=p.preset==1?.045f:p.preset==2?.86f:p.preset==3?.978f:.74f;r=p.preset==3?.97f:0;m=p.preset==4?.93f:p.preset==2?.19f:p.preset==3?.36f:.01f;}
 float a=1-exp(-dt*.78f);
 p.cloud=mix(p.cloud,c,a);p.rain=mix(p.rain,r,a);p.mist=mix(p.mist,m,a);p.wind=mix(p.wind,mn(1.f,.34f+.46f*c+.24f*r),a);
 p.wet=mix(p.wet,p.rain,1-exp(-dt*(p.rain>p.wet?.16f:.022f)));
}
// Track contacts locally, including remote poses. No simulation RNG or
// network messages. Sample at most one new splash every 135 ms.
static void wading(){
 static float next=0;static int write=0;
 if(menu||showMap||photoHold||!horde::alive||elapsed<next)return;
 next=elapsed+.135f;
 int best=-1;float range=11.f*11.f;
 for(int i=0;i<horde::most;i++){
  auto& z=horde::zed[i];
  if(z.s<horde::Chase||z.s>horde::Swipe||z.going<.37f||z.mind.leap>=0)continue;
  float d=sq(z.p.x-player.x)+sq(z.p.z-player.z);
  if(d>=range||waterAt(z.p.x,z.p.z)-z.p.y<.045f)continue;
  bool recent=false;
  for(int k=6;k<9;k++)if(elapsed-drops[k][2]<.28f&&
    sq(drops[k][0]-z.p.x)+sq(drops[k][1]-z.p.z)<.49f)recent=true;
  if(!recent){best=i;range=d;}
 }
 if(best<0)return;
 auto& z=horde::zed[best];
 bool left=z.phase<.5f;
 auto p=z.b[z.swim>.5f?(left?horde::LHand:horde::RHand):(left?horde::LFoot:horde::RFoot)].p;
 if(p.y>waterAt(p.x,p.z)+.12f||sq(p.x-z.p.x)+sq(p.z-z.p.z)>2.25f)return;
 float* w=drops[6+write];write=(write+1)%3;
 w[0]=p.x;w[1]=p.z;w[2]=elapsed;w[3]=sm(11.f,6.f,__builtin_sqrtf(range))*clamp(.27f+.15f*z.going);
}
void tick(float dt){
#ifdef VEYRA_SQUAD
 squad::pollSession();
 squad::restore();
 if(squad::panelRequested){squad::panelRequested=false;menu=1;showMap=0;rootPage=PageStart;turnTo(squad::advanced?PageSquad:PageJoin);}
 if(squad::pending&&!islandAsked&&!worldBusy)squad::enter();
#endif
 if(raid::cine||raid::loose.on||raid::phase==raid::Boat||!armed::on||armed::curtain||worldBusy)views::engaged=false;
 landfall();if(worldBusy){opticalDT=mn(dt,.05f);worldSince+=opticalDT;return;}
 if(hintLater&&!menu&&!islandAsked){hintLater=false;beginHint();}
 static int n;static float seconds;
 if(!menu&&!showMap&&dt<2)pace_::add(dt);arriving=mx(0,arriving-mn(dt,.034f)/.45f);
 seconds+=dt;++n;if(seconds>.6f){frameRate=n/seconds;n=0;seconds=0;}
 dt=clamp(dt,.0001f,.12f);if(photoHold)dt=.0001f; // the world waits for the shutter
 opticalDT=dt;elapsed+=dt;ttl-=dt;views::labelTime=mx(0,views::labelTime-dt);
 {float run=clamp((len(vx,vz)-4.2f)/3.5f);float*d=horde::dreamNow;d[0]=raid::on&&!menu?raid::still:0;d[1]=0;d[2]=smear&&raid::on&&!menu?run:0;d[3]=smear;}
 if(!raid::on)climate(dt);else player.wet=mix(player.wet,player.rain,1-exp(-dt*(player.rain>player.wet?.16f:.022f)));
 // The lamp is strapped to the head: it trails a quick look by a moment and
 // nods with each step. Its light swells over a tenth of a second.
 {float k=1-exp(-dt*13);float turn=player.yaw-lampYaw;turn-=TAU*fl(turn/TAU+.5f);
  lampYaw=absf(turn)>1.2f?player.yaw:lampYaw+turn*k;lampPitch=mix(lampPitch,player.pitch,k);
  lampBob=.011f*pace*sin(2*gait);lampGlow=mix(lampGlow,lampOn?1.f:0.f,1-exp(-dt*(lampOn?22:34)));if(raid::on&&raid::dread>.05f&&!raid::lowFlash){float q=sinf(elapsed*41)*sinf(elapsed*17.3f)+sinf(elapsed*7.1f);if(q>1.5f-raid::dread)lampGlow*=1-.65f*raid::dread;}if(lampGlow<.002f)lampGlow=0;
  // Once, on the first dark evening, say that it exists.
  if(!lampKnown&&!lampOn&&!menu&&!showMap&&!photo&&ttl<=0&&sin((player.hour-6)*PI/12)<-.10f){lampKnown=true;announce("L turns on your headlight");ttl=4.5f;}}
 if(photo)photoTick(dt);
 else if((!menu||(raid::on&&raid::cine))&&!showMap){ // behind the result the island goes on
  if(!player.fixed)player.hour+=dt/100;
  if(player.hour>=24)player.hour-=24;
  look((keys[39]-keys[37])*dt*660,(keys[40]-keys[38])*dt*530);
  if(raidAsked&&!islandAsked&&!worldBusy&&seed==paleKey)raid::begin();
  giveBack();
  leapBoost=__builtin_sqrtf(gifts::lift());marching=armed::on;const float live_=raid::on?raid::flowing():1;if(!raid::cine&&!raid::loose.on&&!raid::waking()&&raid::phase!=raid::Boat&&live_>.05f)updateWalk((raid::phase==raid::Dead?dt*.05f:dt)*live_,(raid::on&&keys['C']&&!keys[16]?.49f:1.f)*(armed::on?gifts::speed()*(raid::director.grab>0?.32f:1.f)*armed::tread_()*(armed::act==armed::Reloading?.92f:1.f):1.f)*(raid::on?raid::legs():1.f));if(live_>.05f){
   views::engaged=armed::on&&!raid::cine&&!raid::loose.on&&!raid::waking()&&raid::phase!=raid::Boat&&!armed::curtain;
   armed::crowding=horde::closeBody(armed::eyeAt(),armed::unit(armed::aimed()));
   armed::tick(dt*live_);views::iron=sm(0,1,armed::aim);armed::man::step(dt*live_);armed::fly(dt*live_);}
#ifdef VEYRA_SQUAD
  if(!squad::inMission)
#endif
  {raid::tick(dt);if(!raid::on||raid::flowing()>0)horde::tick(dt*(raid::on?raid::flowing():1));}
  autosave+=dt;if(autosave>18){saveGame();autosave=0;}
 }
#ifdef VEYRA_SQUAD
 if(squad::inMission){
  if(menu)squad::radio.pressed=false;
  if(squad::guest())squad::animateCrowd(dt);
  raid::tick(dt,squad::guest());if(raid::flowing()>0)horde::tick(dt*raid::flowing(),squad::guest());squad::publish(dt);
 }
#endif
#ifdef VEYRA_SQUAD
 {bool want=menu&&page!=PageStart&&page!=PageJoin&&squad::inLobby()&&!squad::advanced;if(want)squad::setStage();else if(!squad::inLobby())squad::strikeStage();if(squad::staging())squad::poseStage(dt);}
 squad::radio.loud=talkVolume.load();
#endif
 wading();
 syncSound(dt,menu||showMap);
}
#include "ui.h"
