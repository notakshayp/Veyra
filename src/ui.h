#pragma once
// The interface. Included by game.h, after the state it shows. Everything is
// drawn as instanced shapes in one call, over glass that blurs the finished
// picture. When nothing is on screen the whole module returns at once.
struct Color{float r,g,b,a;};
static Color fade(Color c,float a){c.a*=a;return c;}
static Color blend(Color a,Color b,float t){return {mix(a.r,b.r,t),mix(a.g,b.g,t),mix(a.b,b.b,t),mix(a.a,b.a,t)};}
const Color cream{.976f,.969f,.929f,1},soft{.842f,.853f,.794f,1},ink{.070f,.106f,.094f,1},accent{.965f,.780f,.560f,1},
 smoke{.060f,.052f,.055f,1},paperC{.965f,.948f,.892f,1},sepiaC{.215f,.165f,.125f,1},rust{.690f,.220f,.115f,1},ember{.945f,.390f,.120f,1};
struct Mark{float x,y,w,h,a,b,c,d;Color fill,edge;float kind,p,q,r;};
static Mark marks[7000];static int countM;static U uiVA,uiVB,glassP,glassT[2],glassF[2],chartT,chartF;static float chartKey[6];
static float ux=1280,uy=768,unitPx=2;
// Backing pixels per point and the system's reduce motion switch, both set
// by the platform. Tests skip animation so that captures never catch a fade.
#ifdef _WIN32
static float uiDensity=1;
#else
static float uiDensity=2;
#endif
static bool uiCalm;
#ifdef FIELD_TEST
static bool uiInstant=true;
#else
static bool uiInstant=false;
#endif
struct Ease{
 float v;
 void run(bool on,float dt){float s=uiInstant?1:dt/(uiCalm?.10f:.18f);v=clamp(v+(on?s:-s));}
 float at()const{float k=1-v;return 1-k*k*k;}
 float slide(float far)const{return uiCalm?0:far*(1-at());}
 bool busy()const{return v>0&&v<1;}
};
static Ease menuE,mapE,toastE,hintE,barE,statE;
static float veilA=1,shiftX,shiftY;
static bool uiBare; // tests can hide everything but the glass to measure it
static Mark& put(float kind,float x,float y,float w,float h,Color c){
 static Mark spare;Mark&m=countM<7000?marks[countM++]:spare;if(uiBare&&kind!=2&&kind!=3&&kind!=9)c.a=0;
 m={x+shiftX,y+shiftY,w,h,0,0,1,1,fade(c,veilA),{0,0,0,0},kind,0,0,0};return m;
}
static void box(float x,float y,float w,float h,float radius,Color c,Color edge={0,0,0,0},float line=0){auto&m=put(1,x,y,w,h,c);m.p=radius;m.q=line;m.edge=fade(edge,veilA);}
static void rule(float x0,float y0,float x1,float y1,float half,Color c,int clip=0){
 auto&m=put(4+clip,mn(x0,x1),mn(y0,y1),absf(x1-x0),absf(y1-y0),c);m.a=x0+shiftX;m.b=y0+shiftY;m.c=x1+shiftX;m.d=y1+shiftY;m.p=half;}
static void disc(float x,float y,float r,Color c,Color ring={0,0,0,0},float line=0,int clip=0){auto&m=put(5+clip,x-r,y-r,2*r,2*r,c);m.p=r;m.q=line;m.edge=ring;}
static Mark& glass(float x,float y,float w,float h,float r){
 auto&s=put(2,x,y,w,h,{.01f,.018f,.016f,.46f});s.p=r;s.q=17;s.r=9;
 auto&m=put(3,x,y,w,h,smoke);m.p=r;return m;
}
// Type. Lengths are in ems of the drawn size, with kerning for ASCII pairs.
static int nextGlyph(const char*&s){
 unsigned c=(unsigned char)*s++;
 if(c<128)return c<32||c>126?'?'-32:c-32;
 int more=c>=0xe0?2:1;c&=more==2?15:31;while(more--&&*s)c=c<<6|((unsigned char)*s++&63);
 const unsigned extra[]={0xB7,0xB0,0x2013,0x2019,0x2190,0x2191,0x2192,0x2193,0xD7,0x2039,0x203A,0x2032};
 for(int i=0;i<12;i++)if(extra[i]==c)return 95+i;
 return '?'-32;
}
static float measure(const char*s,float size,int face=0,float track=0){
 float w=0;int last=-1;
 while(*s){int g=nextGlyph(s);if(last>0&&g>0&&last<95&&g<95)w+=kerning[face][last*95+g]*.001f*size;w+=glyphs[face*glyphSet+g].adv*size+track;last=g;}
 return w-track;
}
struct Type{int face=0;float track=0,align=0,slope=0,halo=0;Color around{0,0,0,0};int clip=0;};
static float type(float x,float y,const char*s,float size,Color c,Type t={}){
 float w=measure(s,size,t.face,t.track),k=size/glyphEm;x-=w*t.align;int last=-1;
 while(*s){
  int i=nextGlyph(s);if(last>0&&i>0&&last<95&&i<95)x+=kerning[t.face][last*95+i]*.001f*size;last=i;
  auto&g=glyphs[t.face*glyphSet+i];
  if(g.w){
   auto&m=put(t.clip,x+g.ox*k,y-g.oy*k,g.w*k,g.h*k,c);
   m.a=g.u/float(glyphW);m.b=g.v/float(glyphH);m.c=(g.u+g.w)/float(glyphW);m.d=(g.v+g.h)/float(glyphH);
   m.p=t.slope;m.q=t.halo;m.r=y+shiftY;m.edge=t.around;
  }
  x+=g.adv*size+t.track;
 }
 return w;
}
static Type serif(float track=0,float align=0){Type t;t.face=1;t.track=track;t.align=align;return t;}
static Type letters(float align=0){Type t;t.face=2;t.align=align;return t;} // the letters the marks are named in
static Type sans(float align=0,float track=0){Type t;t.align=align;t.track=track;return t;}

// ---- Menu -------------------------------------------------------------
// One panel for every page. On the start screen it is a band of glass down the
// left side; over a paused walk it is a card just tall enough for its rows.
struct Plate{float x,y,w,h;};
static float menuX,menuYy,menuW,menuH,menuPad;static Plate rowAt_[rowCount];
static bool slider(int i){return (i>=RowTune&&i<=RowTuneEnd)||(i>=RowGuns&&i<=RowBed)||i==RowHour||i==RowSound||i==RowLook||i==RowTalkVolume||i==RowAimSpeed;}
static bool stepper(int i){return (i>=RowHard&&i<=RowFriendly)||i==RowInvert||(page==PageSettings&&(i==RowVoice||i==RowListen))||(i>=RowMode&&i<=RowShake)||i==RowCamLook||i==RowText||i==RowGore||i==RowDay||i==RowWeather||i==RowLamp||i==RowScreen||i==RowColour||i==RowDetail||i==RowStats;}
static bool camPage(){return page==PageCamera||page==PageLens||page==PagePicture;}
static bool roomy(){return page==PageSettings||camPage();}
#define slideX 236.f
#define slideW 206.f
static float slideAt(int i){auto&p=player;if(i>=RowTune&&i<=RowTuneEnd){int n=i-RowTune;auto&k=cam::knob[n];return (cam::dial[n]-k.lo)/(k.hi-k.lo);}if(i>=RowGuns&&i<=RowBed)return foley::volume[i-RowGuns].load();if(i==RowTalkVolume)return talkVolume;if(i==RowAimSpeed)return (aimSpeed-.2f)/1.8f;return i==RowHour?p.hour/24:i==RowSound?p.volume:(p.sensitivity-.00055f)/(.006f-.00055f);}
static void slideTo(int i,float t){auto&p=player;t=clamp(t);if(i>=RowTune&&i<=RowTuneEnd){int n=i-RowTune;auto&k=cam::knob[n];cam::dial[n]=cam::snap(n,mix(k.lo,k.hi,t));writeDials();return;}if(i>=RowGuns&&i<=RowBed)foley::volume[i-RowGuns]=t;else if(i==RowTalkVolume)talkVolume=t;else if(i==RowAimSpeed)aimSpeed=mix(.2f,2.f,t);else if(i==RowHour)p.hour=mn(23.99f,t*24);else if(i==RowSound)p.volume=t;else p.sensitivity=mix(.00055f,.006f,t);}
// Those whose work is in the game. Their licences ask for their names; the full
// texts travel inside the app, in CREDITS.md and beside each set of files.
static const char*const thanks[][2]={{"Soldier and weapons","DanlyVostok, SpatialNeglect, bobeer, DJMaesen (CC BY 4.0)"},{"The horde","Microsoft Rocketbox, 2020 Microsoft (MIT)"},{"Movement","Ian Mason (CC BY 4.0), CMU Graphics Lab"},{"Horde voices","artisticdude (CC0)"},{"Gunshots","The Free Firearm Sound Library (CC0)"},{"Sea, wind and rain","Luftrum (CC BY 3.0), Dsw4 and others"},{"Radio and creatures","Made with OpenAI Sound"},{"Ground","Poly Haven (CC0)"},{"Lettering","Liberation Sans, Noto Serif, UnifrakturCook (OFL)"},{"Engine","RAKT (MIT)"},{"Voice and privacy","Opus (BSD), libsodium (ISC)"}};
constexpr int thanksN=sizeof thanks/sizeof *thanks;static float thankStep(){return clamp((uy-230)/thanksN,32,42);}
static double caretClock(){static double t=0;t+=opticalDT;return t;}
// One plain line about whatever is chosen.
static const char* helpOf(int i){
 if(i>=RowBind&&i<=RowBindEnd)return "Press Return, then the new key. If the key is taken, the two trade places.";
 switch(i){
 case RowGore:return "How much blood there is, and whether bodies come apart.";
 case RowText:return "The size of the words spoken on the radio.";
 case RowShake:return "How hard shots and blows move the picture.";
 case RowFlash:return "Soften muzzle flashes and sudden changes in brightness.";
 case RowMotion:return "Calm holds the runes still while you read them.";
 case RowScreen:return "Cmd F works anywhere.";
 case RowColour:return cam::wanted?"Switch View to Clear to see this grade.":"Cinema softens highlights and keeps detail in deep shadows.";
 case RowDetail:return "Extreme renders up to 4K. Frame rate may drop in combat.";
 case RowComic:return "Realistic, or drawn like an anime.";
 case RowMount:return "Port glass is the default. Views 17 to 24 follow you.";
 case RowOverlay:return "Footage stamps the time and camera ID. Classic adds a blinking REC light.";
 case RowWorn:return "Seen through a camera on your chest, or with clear eyes. N switches in play.";
 case RowCamLook:return "Choosing a preset turns on the body camera. N toggles it in play.";
 case RowTune+cam::Fov:return "Field of view for Body camera. Clear uses the selected camera position.";
 case RowSpatial:return !supportsSpatial()?"MetalFX is unavailable on this device.":player.quality==extremeQuality?"Extreme uses native rendering. Choose another quality to upscale.":wantSpatial&&!usedSpatial?"Uses MetalFX when the output is larger than the input.":"Upscales the picture before the HUD. Try Balanced for faster play.";
 case RowDenoise:return "Calms fine shimmer in clear view. Body camera grain has its own control.";
 case RowBlur:return "Softens fast movement and focus changes.";
 case RowStats:return "Shows frames a second in the corner. H switches it.";
 case RowRig:return "Lens, light, grain, signal and body movement.";
 case RowSound:return "Everything together.";
 case RowGuns:return "Shots, reloads and hits.";
 case RowDead:return "Everything the zombies say.";
 case RowBed:return "Sea, wind, rain and footsteps.";
 case RowVoices:return "Rao, Finch and dispatch on the radio.";
 case RowTalkVolume:return "How loud your friends are.";
 case RowVoice:return "Hold to talk uses the key in Controls. It is off until you choose it.";
 case RowListen:return "Turn everyone off without leaving.";
 case RowFriends:return "Turn off one person at a time, while you are in a squad.";
 case RowLook:return "How far the view turns with the mouse.";
 case RowAimSpeed:return "The same, while looking down the sights.";
 case RowInvert:return "Push forward to look down, or up.";
 case RowResetTab:return "Puts only this page back as it came.";
 case RowHard:return rules::wanted.hard==rules::Story?"Blows hurt less and they fall sooner.":rules::wanted.hard==rules::Nightmare?"Blows hurt more and they take more stopping.":"As the island was meant to be.";
 case RowSize:return "How many come at once.";
 case RowSky:return "The hour and the weather you land in.";
 case RowFriendly:return "Whether your rounds can hurt your squad.";
 case RowCredits:return "Everyone whose work is in the game.";
 }
 return "";
}
static bool helped(){return page==PageSettings||page==PageMission;}
static bool wideMenu(){return page==PageSquad||page==PageTunnelGuide||page==PageCredits||roomy()||page==PageJoin||page==PageLobby||page==PageMission;}
static bool evacReport(){
#ifdef VEYRA_SQUAD
 if(squad::inMission)return false;
#endif
 return page==PageFallen&&raid::on&&raid::phase==raid::Quiet_;
}
static float evacWidth(){return mn(1100,ux-68);}
static float headOf(){return page==PageTunnelGuide?422:page==PageSquad?145:page==PageStart?150:page==PagePause?96:page==PageName?166:page==PageSettings?142:page==PageJoin||page==PageLobby||page==PageMission?122:page==PageFallen?92:88;}
static Plate tabPlate[5];
static float tallOf(int i,float row_){
 if(i==RowCode)return 82;if(i==RowInvite)return 60;if(i==RowReady)return 52;
 return roomy()&&i!=RowBack?row_:43;}
static void layoutMenu(){
 bool band=rootPage==PageStart;menuX=band?0:34;menuW=roomy()?band?676:648:wideMenu()?462:band?404:326;menuPad=band?54:27;
 for(auto&r:rowAt_)r={0,0,0,0};
 auto&rows=rowsOf(page);float y=headOf(),row_=clamp((uy-headOf()-150)/mx(1,float(rows.size())-1),24,38);
 if(page==PageCredits)y+=thanksN*thankStep()+8;
 for(int i:rows){if(i==RowBack||(i==RowResetTab&&roomy()))y+=8;float h=tallOf(i,row_);rowAt_[i]={menuX+menuPad-14,y,menuW-2*menuPad+28,h};y+=h;}
 menuH=y+(helped()?52:20);menuYy=band?mx(12,(uy-menuH)*.46f):mx(12,(uy-menuH)*.5f);
 if(evacReport()){
  menuYy=mx(12,uy-menuH-38);
  float left=(ux-evacWidth())*.5f;
  for(auto&r:rowAt_)if(r.w>0)r.x+=left-menuX;
  menuX=left;
 }
 for(auto&r:rowAt_)if(r.w>0)r.y+=menuYy;
 {float x=menuX+menuPad-14,w=(menuW-2*menuPad+28)/tabsN;for(int i=0;i<5;i++)tabPlate[i]=page==PageSettings&&i<tabsN?Plate{x+w*i,menuYy+80,w,38}:Plate{0,0,0,0};}
}
static const char* valueOf(int i,char*a){
 if(i>=RowTune&&i<=RowTuneEnd){cam::say(i-RowTune,a);return a;}
 if(i==RowCamLook)return cam::lookName[cam::lookNow()];if(i==RowCamLens||i==RowCamPicture)return "";if(i==RowTuneCopy)return elapsed-dialsCopied<2.5f&&elapsed>=dialsCopied?"Copied":"";if(i==RowTuneReset)return "";
 auto&p=player;int t=(int)(p.hour*60);
 switch(i){
 case RowHour:sprintf(a,"%02d:%02d",t/60,t%60);return a;
 case RowMode:return wayNames[wayChosen];
 case RowSpatial:return !supportsSpatial()?"Unavailable":p.quality==extremeQuality?"Native":!wantSpatial?"Off":usedSpatial?"On":"On (idle)";
 case RowDenoise:return denoise?"On":"Off";
 case RowBlur:return smear?"On":"Off";
 case RowMount:return views::rig().name;
 case RowOverlay:return cam::overlayName[cam::overlay];
 case RowWorn:return cam::wanted?"Body camera":"Clear";
 case RowComic:return comicWanted>0?"Anime":"Realistic";
 case RowRig:return "";
 case RowMotion:return calmPaper||uiCalm?"Calm":"Full";
 case RowFlash:return calmFlash?"Soft":"Full";
 case RowShake:return calmShake?"Soft":"Full";
 case RowDay:return p.fixed?"Held":"Moving";
 case RowWeather:return climates[p.preset];
 case RowLamp:return lampOn?"On":"Off";
 case RowScreen:return fullScreen?"On":"Off";
 case RowColour:return grades[p.grade];
 case RowDetail:return budgets[p.quality];
 case RowStats:return meters[stats];
 case RowTalkVolume:case RowGuns:case RowDead:case RowVoices:case RowBed:sprintf(a,"%d%%",int(slideAt(i)*100+.5f));return a;
 case RowAimSpeed:sprintf(a,"%d%%",int(aimSpeed*100+.5f));return a;
 case RowInvert:return invertLook?"On":"Off";
 case RowHard:return rules::hardName[rules::wanted.hard];
 case RowSize:return rules::sizeName[rules::wanted.size];
 case RowSky:return rules::skyName[rules::wanted.sky];
 case RowFriendly:return rules::wanted.friendly?"On":"Off";
 case RowMission:{
#ifdef VEYRA_SQUAD
  auto&q=squad::lobbyRules();
#else
  auto&q=rules::wanted;
#endif
  snprintf(a,48,"%s, %s",rules::hardName[q.hard],rules::skyName[q.sky]);return a;}
 case RowText:return subtitleSize<0?"Off":subtitleSize==0?"Small":subtitleSize==1?"Medium":"Large";
#ifdef VEYRA_SQUAD
 case RowCallsign:return squad::nameValue();
 case RowPaste:if(squad::typedInvite.empty())return "Cmd + V";
  snprintf(a,48,"...%s",squad::typedInvite.substr(squad::typedInvite.size()>8?squad::typedInvite.size()-8:0).c_str());return a;
 case RowInvite:return squad::seconds()<squad::codeCopied?"Copied":squad::room.state==squad::Room::Open?squad::shownCode(squad::room.code).c_str()[0]?(snprintf(a,48,"%s",squad::shownCode(squad::room.code).c_str()),a):"":"Opening...";
 case RowVoice:if(!squad::connected())return talkWanted?"Hold to talk":"Off";return squad::radio.mode==squad::Mode::Muted?"Off":squad::radio.mode==squad::Mode::Hold?"Hold to talk":"Automatic";
 case RowMute0:case RowMute1:case RowMute2:case RowMute3:return squad::friendState(i-RowMute0);
 case RowListen:return squad::radio.listening?"On":"Off";
 case RowPlayitDownload:case RowPlayitTunnels:return "playit.gg";
 case RowTarget:return squad::forwardTarget.dns?"Checking...":squad::forwardTarget.endpoint.valid()?"Set":"Cmd + V";
 case RowLookup:case RowReply:
  if(squad::link.observed().valid())return "Found";
  return squad::link.lookup.enabled?"Checking...":"Optional";
 case RowAlternate:return squad::gateway.ipv6.valid()?"Available":"Unavailable";
 case RowCopy:
  if(squad::forwardHost())return squad::forwardTarget.endpoint.valid()?"Ready":"Needs address";
  if(!squad::inviteCode().empty()){
   if(!squad::online)return "Ready";
   return squad::gateway.mapped.valid()?"Mapped":squad::link.observed().valid()?"Unverified":"IPv6";
  }
  return !squad::online?"No local address":squad::gateway.reason?"No public route":"Checking...";
#endif
 case RowGore:return horde::goreLevel>=3?"Extreme":horde::goreLevel==2?"Full":horde::goreLevel?"Reduced":"Off";
 case RowSound:sprintf(a,"%d%%",int(p.volume*100+.5f));return a;
 case RowLook:sprintf(a,"%.1f\xC3\x97",p.sensitivity/.0023f);return a;
 case RowAgain:return "";
 case RowWalk:if(hordeOn()||(rootPage==PageStart&&wayChosen==PaleShore))return "";return worlds.empty()?"":worlds[0].name;
 }
 if(i>=RowBind&&i<=RowBindEnd)return binding==i-RowBind?"Press a key":keyName(binds[i-RowBind].key);
 if(i>=RowWorld&&i<RowRename&&i-RowWorld+worldTop==0)return "Here";
 return "";
}
static const char* labelOf(int i,bool band){
 static const char*names[]={"Continue","New game","Map","Photo mode","Worlds","Settings","Controls","Quit","Time","Daylight","Weather","Weapon light","Full screen","Colour","Quality","Frame rate","Master volume","Mouse speed","The Pale Shore","Play again","Mission settings","Guns","Zombies","Radio story","Surroundings","Gore","Subtitles"};
#ifdef VEYRA_SQUAD
 if(i>=RowSquad&&i<RowTune)return squad::label(i);
 if(i==RowHorde&&squad::inMission)return squad::guest()?"Disconnect":"End co-op";
 if(i>=RowRemove1&&i<=RowRemove3){static char who[3][40];int k=i-RowRemove1;snprintf(who[k],40,"Remove %s",squad::standings(squad::seconds()).label(k+1));return who[k];}
 if(i==RowReady)return squad::readyMine?"Wait, not yet":"Ready";
#endif
 if(i==RowHorde&&hordeOn())return page==PageFallen?"Main menu":"Leave the mission";
 if(i>=RowBind&&i<=RowBindEnd)return binds[i-RowBind].name;
 switch(i){case RowHost:return "Host game";case RowEnter:case RowGo:return "Join game";case RowCode:return "Code";case RowInvite:return "Copy code";case RowMission:return "Mission";case RowHard:return "Difficulty";case RowSize:return "Horde size";case RowSky:return "Time and weather";case RowFriendly:return "Friendly fire";case RowLeaveRoom:return page==PageLobby?"Leave squad":"Leave the squad";case RowLobby:return "Back to the lobby";case RowTalkVolume:return "Voice chat";case RowAimSpeed:return "Aiming speed";case RowInvert:return "Invert look";case RowResetTab:return "Reset this page";}
 if(i==RowWalk&&rootPage==PageStart)return wayChosen==PaleShore?"Play solo":firstWalk?"Start walking":"Continue";
 if(i==RowMode)return "Play";
 if(i==RowColour)return "Clear view colour";
 if(i==RowSpatial)return "MetalFX upscaling";
 if(i==RowDenoise)return "Noise reduction";
 if(i==RowBlur)return "Motion blur";
 if(i==RowMount)return "Camera position";
 if(i==RowTune+cam::Fov&&page==PageSettings)return "Bodycam field of view";
 if(i==RowWorn)return "View";
 if(i==RowOverlay)return "Recording overlay";
 if(i==RowComic)return "Art style";if(i==RowCredits)return "Credits";
 if(i==RowRig)return "Advanced camera";
 if(i==RowCamLook)return "Bodycam preset";if(i==RowCamLens)return "Lens and light";if(i==RowCamPicture)return "Picture and signal";if(i==RowTuneCopy)return "Copy my settings";
 if(i>=RowTune&&i<=RowTuneEnd)return cam::knob[i-RowTune].name;
 if(i==RowTuneReset)return "Reset the camera";
 if(i==RowMotion)return "Rune motion";
 if(i==RowFlash)return "Flashes";
 if(i==RowShake)return "Camera shake";
 if(i<RowWorld)return i==RowQuit&&!band?"Save and quit":i==RowNew&&page==PageWorlds?"New world":names[i];
 if(i<RowRename){size_t k=size_t(i-RowWorld+worldTop);return k<worlds.size()?worlds[k].name:"";}
 return i==RowRename?"Rename this world":i==RowCreate?(renaming?"Keep this name":"Create world"):i==RowShuffle?"Suggest another name":"Back";
}
static float markY,markH=41,fromY,fromH=41,markT=1,goalY=-1;static int markPage=-1;
#ifdef VEYRA_SQUAD
static float helpX(Plate q){return q.x+q.w-24;}
static void drawTunnelGuide(float x,float y,float right){
 type(x-1,y+51,"Host with Playit",36,cream,letters());
 type(x,y+81,"Only you need Playit. Friends just need Veyra.",15,soft);
 rule(x,y+101,right,y+101,1,fade(soft,.35f));
 auto step=[&](int n,const char* title,const char* line,const char* extra){
  float top=y+132+70*(n-1);
  char number[2]={char('0'+n),0};
  disc(x+12,top-6,11,fade(accent,.13f));
  type(x+12,top-1,number,14,accent,sans(.5f));
  type(x+36,top,title,18.5f,cream,serif());
  type(x+36,top+21,line,14,soft);
  if(extra)type(x+36,top+40,extra,14,soft);
 };
 char local[64];snprintf(local,sizeof local,"Local address   127.0.0.1    Port   %u",unsigned(squad::forwardPort));
 step(1,"Link your Mac","Open Playit, sign in and link this Mac.","Keep Playit running while you host.");
 step(2,"Create one UDP tunnel","Tunnels  /  New tunnel  /  Custom UDP",local);
 step(3,"Paste the public address","In Playit, copy the address with its port.","In Host via UDP tunnel, press Cmd + V.");
 step(4,"Share only the Veyra code","Choose Copy internet code and send it.","Friends join in Play co-op. Press Y to accept.");
 if(squad::helpLinkFailed)type(x,y+407,"Open playit.gg in your browser.",14,accent);
 else rule(x,y+403,right,y+403,1,fade(soft,.35f));
}
#endif
static void drawMenu(float dt){
 layoutMenu();float X=menuX,Y=menuYy,L=X+menuPad;char a[48];bool band=rootPage==PageStart;
 veilA=menuE.at();shiftX=menuE.slide(-16);shiftY=0;
 if(band)glass(X-30,-30,menuW+30,uy+60,0);else glass(X,Y,evacReport()?evacWidth():menuW,menuH,18);
 if(page==PageStart){{auto&m=put(13,L+184,Y-34,150,150,{1.f,.16f,.07f,1});m.p=float(gifts::Count+gifts::BloodGod+1);m.q=1;m.r=fmodf(elapsed,600);m.a=.45f;m.b=0;m.c=gifts::wild?1.f:0.f;}type(L-3,Y+72,"Veyra",82,cream,letters());type(L+1,Y+104,wayLines[wayChosen],mn(14.5f,14.5f*(menuW-menuPad-22)/mx(1,measure(wayLines[wayChosen],14.5f,1))),soft,serif());}
#ifdef VEYRA_SQUAD
 else if(page==PageTunnelGuide)drawTunnelGuide(L,Y,X+menuW-menuPad);
 else if(page==PageSquad){
  char line[110];
  type(L-1,Y+51,squad::muting?"Mute players":squad::connected()?"Your squad":"Play co-op",36,cream,letters());
  const char* status=squad::status(line,sizeof line);
  type(L,Y+83,status,mn(15,15.f*(menuW-2*menuPad)/mx(1,measure(status,15))),cream);
  const char* text=squad::detail();float size=mn(13.5f,13.5f*(menuW-2*menuPad)/mx(1,measure(text,13.5f)));
  type(L,Y+107,text,size,soft);
  rule(L,Y+126,X+menuW-menuPad,Y+126,1,fade(soft,.35f));
 }
 else if(page==PagePause&&squad::inMission){type(L-1,Y+51,"Squad",34,cream,letters());type(L,Y+76,"The game is still running.",13.5f,ember);}
 else if(page==PageJoin||page==PageLobby){
  char line[96];type(L-1,Y+53,page==PageJoin?"Join game":"Your squad",38,cream,letters());
  const char*t=page==PageJoin?squad::joinLine():squad::lobbyLine(line,sizeof line);
  type(L,Y+86,t,mn(16,16.f*(menuW-2*menuPad)/mx(1,measure(t,16))),page==PageLobby&&squad::countdown()>0?ember:cream);
 }
#endif
 else type(L-1,Y+53,page==PageMission?"Mission":page==PageCamera?"Camera":page==PageLens?"Lens and light":page==PagePicture?"Picture":page==PagePause?"Paused":page==PageSettings?"Settings":page==PageControls?"Controls":page==PageCredits?"Credits":page==PageWorlds?"Worlds":page==PageFallen?(raid::phase==raid::Quiet_?"Extracted":"You died"):renaming?"Rename":"New world",35,cream,letters());
 if(page==PageSettings)for(int i=0;i<tabsN;i++){auto&q=tabPlate[i];bool on=tabAt(i)==tab;float mid=q.x+q.w*.5f;
  type(mid,q.y+24,tabNames[tabAt(i)],16,on?cream:soft,sans(.5f));rule(q.x+3,q.y+36,q.x+q.w-3,q.y+36,on?1.4f:.5f,on?ember:fade(soft,.35f));}
 if(helped()){const char*t=helpOf(sel);if(*t){float room=menuW-2*menuPad;type(L,Y+menuH-22,t,mn(14,14*room/mx(1,measure(t,14))),soft);}}
 if(page==PageCredits)for(int i=0;i<thanksN;i++){float y=Y+headOf()+8+i*thankStep(),room=menuW-2*menuPad;type(L,y,thanks[i][0],12,accent,serif(.6f));type(L,y+16,thanks[i][1],mn(13.5f,13.5f*room/mx(1,measure(thanks[i][1],13.5f))),cream);}
 if(page==PageName){ // one line to write on
  float x=L-14,y=Y+headOf()-60,w=menuW-2*menuPad+28;type(L,y-13,renaming?"A new name for this world":"Give it a name",14,soft);
  box(x,y,w,44,9,{.02f,.03f,.028f,.42f},fade(cream,.35f),1);const char*t=typed[0]?typed:offered;float size=mn(20.f,20*(w-34)/mx(1,measure(t,20,1)));type(L,y+29,t,size,typed[0]?cream:fade(soft,.62f),serif());
  float at=L+(typed[0]?measure(typed,size,1)+(typed[strlen(typed)-1]==' '?0:0):0)+2;if(uiInstant||fract(float(caretClock()))<.55f)rule(at,y+12,at,y+32,.7f,accent);
 }
 if(page==PageWorlds&&(int)worlds.size()>worldsShown){char m[40];snprintf(m,sizeof m,"%d to %d of %d",worldTop+1,int(mn(worldTop+worldsShown,(int)worlds.size())),(int)worlds.size());type(X+menuW-menuPad,Y+53,m,13,soft,sans(1));}
 // The highlight glides to the chosen row, but never from one page to another.
 Plate to=rowAt_[sel];if(to.w<=0){sel=rowsOf(page)[0];to=rowAt_[sel];}
 if(markPage!=page+8*rootPage){markPage=page+8*rootPage;markY=fromY=goalY=to.y;markH=fromH=to.h;markT=1;}
 if(to.y!=goalY){fromY=markY;fromH=markH;goalY=to.y;markT=0;}
 markT=uiInstant||uiCalm?1:mn(1,markT+dt/.18f);{float k=1-markT;k=1-k*k*k;markY=mix(fromY,to.y,k);markH=mix(fromH,to.h,k);}
 // An ember lies behind the chosen row, and burns at its edge.
 if(sel!=RowCode)box(to.x,markY,to.w,markH,4,{.50f,.085f,.040f,.50f},{1.f,.36f,.16f,.42f},1);if(sel!=RowCode)box(to.x,markY,3,markH,1.5f,{1.f,.42f,.18f,1});
 for(int i:rowsOf(page)){
  Plate q=rowAt_[i];float on=clamp(1-absf(markY+markH*.5f-q.y-q.h*.5f)/q.h),R=q.x+q.w-14,mid=q.y+q.h*.5f;bool big=!roomy()||i==RowBack;if(page==PageMission&&i!=RowBack)big=false;
  Color main=blend(blend(cream,soft,.35f),Color{1,.965f,.90f,1},on),side_=blend(soft,accent,on);
#ifdef VEYRA_SQUAD
  if(i==RowCode){ // six places to write in
   float w=mn(54,(q.w-28-50)/6),x=L;auto&c=squad::typedCode;bool here=sel==RowCode&&!squad::connected();
   for(int k=0;k<6;k++){bool next=here&&k==int(c.size());box(x,q.y+12,w,56,6,{.02f,.02f,.022f,.55f},next?ember:fade(cream,.30f),next?1.6f:1);
    if(k<int(c.size())){char one[2]={c[k],0};type(x+w*.5f,q.y+51,one,30,cream,sans(.5f));}else if(next&&(uiInstant||fract(float(caretClock()))<.55f))rule(x+w*.5f,q.y+28,x+w*.5f,q.y+52,.9f,ember);
    x+=w+(k==2?22:7);if(k==2)rule(x-19,q.y+40,x-10,q.y+40,1,soft);}
   continue;}
  if(i==RowInvite){type(L,mid+5.4f,"COPY CODE",15,main,serif(1.5f));type(R,mid+9,valueOf(i,a),26,on>.5f?cream:accent,sans(1,1.5f));continue;}
#endif
  const char*name=labelOf(i,band);float size=big?18.5f:16.5f;
  if(i>=RowWorld&&i<RowRename)size=mn(size,size*(q.w-28-(i-RowWorld+worldTop?0:50))/mx(1,measure(name,size,1)));
  if(big&&!(i>=RowWorld&&i<RowRename)){char caps[64];size_t n_=0;for(;name[n_]&&n_<63;n_++)caps[n_]=name[n_]>='a'&&name[n_]<='z'?char(name[n_]-32):name[n_];caps[n_]=0; // cut in stone
   const char*v_=valueOf(i,a);float room=q.w-34-(*v_?measure(v_,14)+16:0),s_=15;s_=mn(s_,s_*room/mx(1,measure(caps,s_,1,1.5f)));type(L,mid+5.4f,caps,s_,main,serif(1.5f*s_/15));}
  else type(L,mid+(big?6.2f:5.4f),name,big?size:size-.5f,main,sans());
  const char*v=valueOf(i,a);bool steps=stepper(i);float shove=steps?10*on:0,w=measure(v,14);
#ifdef VEYRA_SQUAD
  if(squad::hasGuide(i)){
   float cx=helpX(q);
   disc(cx,mid,10.5f,fade(main,.06f),fade(main,.72f),1.f);
   type(cx,mid+4.8f,"?",14,main,sans(.5f));
   shove=33;
  }
  if(i==RowCallsign&&squad::editingName&&squad::replaceName)
   box(R-w-4,mid-11,w+8,22,3,fade(accent,.20f));
#endif
  type(R-shove,mid+5.2f,v,14,side_,sans(1));
#ifdef VEYRA_SQUAD
  if(i==RowCallsign&&squad::editingName&&!squad::replaceName&&(uiInstant||fract(float(caretClock()))<.6f))
   rule(R+3,mid-8,R+3,mid+9,.8f,main);
#endif
  if(steps&&on>.05f){type(R-shove-w-7,mid+4.7f,"\xE2\x80\xB9",16,fade(accent,on),sans(1));type(R+3,mid+4.7f,"\xE2\x80\xBA",16,fade(accent,on),sans(1));}
  if(slider(i)){
   float x=L+slideX,k=slideAt(i);rule(x,mid,x+slideW,mid,1.1f,fade(main,.30f));
   if(i!=RowHour)rule(x,mid,x+slideW*k,mid,1.1f,main);
   disc(x+slideW*k,mid,4.6f+1.2f*on,main);
  }
 }
}

// ---- Map --------------------------------------------------------------
static float chartE=8196,chartX,chartZ,wantE=8196,wantX,wantZ; // width in metres, centre
static bool wasZoom,wasMap;
static float sheetX,sheetY,sheetS;
static void holdChart(float&e,float&x,float&z){e=clamp(e,420,8196);float m=(8196-e)*.5f;x=clamp(x,-m,m);z=clamp(z,-m,m);}
static void layoutMap(){sheetS=mn(uy-56,820);sheetX=(ux-sheetS)*.5f;sheetY=(uy-sheetS)*.5f;}
void zoomChart(float k,float fx,float fy){
 float mxp=.5f,myp=.5f;if(fx>=0){mxp=clamp((fx*ux-sheetX)/sheetS);myp=clamp((fy*uy-sheetY)/sheetS);}
 float e=clamp(wantE/k,420,8196),x=wantX+(mxp-.5f)*(wantE-e),z=wantZ+(myp-.5f)*(wantE-e);
 holdChart(e,x,z);wantE=e;wantX=x;wantZ=z;wasZoom=zoomMap=e<4000;
}
static void panChart(float dx,float dz){wantX+=dx;wantZ+=dz;holdChart(wantE,wantX,wantZ);}
static float wantStep(){return wantE*.12f;}
static float chartU(float x){return sheetX+((x-chartX)/chartE+.5f)*sheetS;}
static float chartV(float z){return sheetY+((z-chartZ)/chartE+.5f)*sheetS;}
static float chartX_(float x){return chartX+((x-sheetX)/sheetS-.5f)*chartE;}
static float chartZ_(float y){return chartZ+((y-sheetY)/sheetS-.5f)*chartE;}
static Plate goPlate; // the Teleport button, for the pointer
struct Spot{float x,z,w,h;};static Spot taken[96];static int takenN;
static float clash(Spot a){float s=0;for(int i=0;i<takenN;i++){auto&b=taken[i];float w=mn(a.x+a.w,b.x+b.w)-mx(a.x,b.x),h=mn(a.z+a.h,b.z+b.h)-mx(a.z,b.z);if(w>0&&h>0)s+=w*h;}return s;}
// The survey steps from cell to cell. Smooth those steps into the line a
// walker would take, then space the points evenly.
struct Way{float x,z;};
static Way way[2200];static int wayN;static float summitX,summitZ,summitY;
static void tracePath(){
 static U rev=~0u,isle;static int cells=-1;
 ascent::surveyRidge();
 if(rev==ascent::revision&&isle==ascent::island&&cells==ascent::count)return;
 rev=ascent::revision;isle=ascent::island;cells=ascent::count;wayN=0;
 int n=ascent::count;if(n<2)return;
 static Way raw[4096],soft_[4096];
 for(int i=0;i<n;i++)raw[i]={ascent::x(ascent::trail[i]),ascent::z(ascent::trail[i])};
 summitX=raw[0].x;summitZ=raw[0].z;summitY=H[ascent::trail[0]];
 for(int pass=0;pass<3;pass++){
  for(int i=0;i<n;i++){
   int r=(int)mn(9,mn(i,n-1-i));float x=0,z=0,w=0;
   for(int j=-r;j<=r;j++){float k=r+1-absf(j);x+=raw[i+j].x*k;z+=raw[i+j].z*k;w+=k;}
   soft_[i]={x/w,z/w};
  }
  memcpy(raw,soft_,sizeof(Way)*n);
 }
 float carry=0;way[wayN++]=raw[0];
 for(int i=1;i<n&&wayN<2199;i++){
  float dx=raw[i].x-raw[i-1].x,dz=raw[i].z-raw[i-1].z,l=len(dx,dz);if(l<1e-4f)continue;
  for(float s=6-carry;s<=l&&wayN<2199;s+=6)way[wayN++]={raw[i-1].x+dx*s/l,raw[i-1].z+dz*s/l};
  carry=carry+l;carry-=6*fl(carry/6);
 }
 way[wayN++]=raw[n-1];
}
static void mapLabel(float x,float y,float gap,const char*s,float size,Color c){
 float w=measure(s,size,1),h=size*.95f,best=1e9f;Spot at{};
 const float dx[]={gap,-gap-w,-w*.5f,-w*.5f,gap*.8f,gap*.8f},dy[]={h*.36f,h*.36f,gap+h*.72f,-gap+h*.02f,-gap*.75f,gap+h*.4f};
 for(int i=0;i<6;i++){
  Spot q{x+dx[i]-2,y+dy[i]-h*.82f,w+4,h};
  float cost=clash(q)*4+i;
  if(q.x<sheetX+15||q.x+q.w>sheetX+sheetS-15||q.z<sheetY+15||q.z+q.h>sheetY+sheetS-15)cost+=4000;
  if(cost<best){best=cost;at=q;}
 }
 if(best>3000)return;
 taken[takenN++]=at;
 Type t;t.face=1;t.slope=.19f;t.halo=6.5f;t.around=fade(paperC,.86f);t.clip=16;
 type(at.x+2,at.z+h*.82f,s,size,c,t);
}
static void moveChart(float dt){
 auto&p=player;layoutMap();
 if(!wasMap){wasZoom=zoomMap;wantE=zoomMap?840:8196;wantX=zoomMap?p.x:0;wantZ=zoomMap?p.z:0;holdChart(wantE,wantX,wantZ);chartE=wantE;chartX=wantX;chartZ=wantZ;}
 if(zoomMap!=wasZoom){wasZoom=zoomMap;wantE=zoomMap?840:8196;wantX=p.x;wantZ=p.z;holdChart(wantE,wantX,wantZ);}
 float k=uiInstant||uiCalm?1:1-exp(-dt*17);
 chartE=mix(chartE,wantE,k);chartX=mix(chartX,wantX,k);chartZ=mix(chartZ,wantZ,k);
 if(absf(chartE-wantE)<.5f){chartE=wantE;if(len(chartX-wantX,chartZ-wantZ)<.2f){chartX=wantX;chartZ=wantZ;}}
}
// Everything with a name, found by pointing at it. The map itself stays bare.
struct Known{float x,z;const char*name;int kind;}; // 0 a place, 1 and 2 the caves, 3 the overlook, 4 the summit
static int known(Known*k){
 int n=0;tracePath();
 for(int j=0;j<2;j++)k[n++]={hollows::site[j].x,hollows::site[j].z,hollows::site[j].name,1+j};
 if(outlook::count>1)k[n++]={outlook::spot.x,outlook::spot.z,outlook::spot.name,3};
 if(wayN>1)k[n++]={summitX,summitZ,"The summit",4};
 for(int i=0;i<6;i++){auto s=landingSpot(i);k[n++]={s.x,s.z,places[i].name,0};}
 return n;
}
static bool nearest(float x,float y,Known&out){
 Known k[12];int n=known(k);float best=15;bool hit=false;
 for(int i=0;i<n;i++){float d=len(chartU(k[i].x)-x,chartV(k[i].z)-y);if(d<best){best=d;out=k[i];hit=true;}}return hit;
}
static float pointX=-1,pointY=-1;static bool panning;
static void drawMap(){
 auto&p=player;
 veilA=mapE.at();shiftX=0;shiftY=0;bool still=mapE.v>=1;
 {auto&m=put(9,0,0,ux,uy,{.72f,.74f,.73f,.86f});if(still){m.a=sheetX+10;m.b=sheetY+10;m.c=sheetX+sheetS-10;m.d=sheetY+sheetS-10;}}
 shiftY=mapE.slide(12);
 {auto&m=put(2,sheetX,sheetY+3,sheetS,sheetS,{0,0,0,.42f});m.p=16;m.q=16;m.r=2;}
 {auto&m=put(10,sheetX,sheetY,sheetS,sheetS,{1,1,1,1});m.p=16;}
 auto inside=[&](float x,float y){return x>sheetX+4&&x<sheetX+sheetS-4&&y>sheetY+4&&y<sheetY+sheetS-4;};
 float px=chartU(p.x),py=chartV(p.z);takenN=0;taken[takenN++]={px-9,py-9,18,18};
 Known k;if(!panning&&inside(pointX,pointY)&&nearest(pointX,pointY,k)){float x=chartU(k.x),y=chartV(k.z);if(inside(x,y)){disc(x,y,3.4f,sepiaC,paperC,1.4f,16);taken[takenN++]={x-4,y-4,8,8};mapLabel(x,y,9,k.name,15.5f,{.16f,.115f,.08f,1});}}
 {auto&c=put(6+16,px-46,py-46,92,92,fade(ember,.80f));c.p=46;c.q=p.yaw;}
 {auto&m=put(2+16,px-6,py-6,12,12,{.1f,.05f,.02f,.5f});m.p=6;m.q=3;m.r=1.2f;}
 disc(px,py,6.4f,ember,{1,.985f,.95f,1},2.1f,16);
 // The chosen spot, with its button beside it.
 goPlate={0,0,0,0};
 if(pin.on){float x=chartU(pin.x),y=chartV(pin.z);
  if(inside(x,y)){
   {auto&m=put(2+16,x-8,y-8,16,16,{.1f,.05f,.02f,.5f});m.p=8;m.q=4;m.r=1.6f;}
   disc(x,y,7.2f,accent,ink,1.8f,16);disc(x,y,2.3f,ink,ink,.1f,16);
   const char*s="Go here";float w=measure(s,15)+30,hh=34,bx=clamp(x-w*.5f,sheetX+10,sheetX+sheetS-w-10),by=y-hh-15<sheetY+10?y+15:y-hh-15;
   {auto&m=put(2,bx,by+2,w,hh,{0,0,0,.40f});m.p=11;m.q=7;m.r=2;}
   box(bx,by,w,hh,11,accent);type(bx+w*.5f,by+22.4f,s,15,ink,sans(.5f));goPlate={bx,by,w,hh};}}
}

// ---- Small things -----------------------------------------------------
static float hintLife;static int hintFoot;static char toastText[140];
void beginHint(){hintLife=26;hintFoot=foot;}
static void drawToast(){
 veilA=toastE.at();shiftX=0;shiftY=toastE.slide(6);
 float w=measure(toastText,15)+34;glass(28,uy-68,w,38,12);type(45,uy-44,toastText,15,cream);
}
static void drawHint(){
 veilA=hintE.at();shiftX=0;shiftY=hintE.slide(6);
 const char*k[]={"W A S D","Shift","Mouse","Esc"},*v[]={"walk","run","look","menu"};
 float w=0;for(int i=0;i<4;i++)w+=measure(k[i],13.5f)+7+measure(v[i],13.5f)+(i<3?26:0);
 float x=(ux-w)*.5f;glass(x-22,uy-74,w+44,40,20);
 for(int i=0;i<4;i++){x+=type(x,uy-49.3f,k[i],13.5f,cream)+7;x+=type(x,uy-49.3f,v[i],13.5f,soft)+26;}
}
static void drawPlace(float y){
 char m[180];auto&p=player;int t=(int)(p.hour*60);
 if(stats==1)sprintf(m,"%d fps  \xC2\xB7  %d late  \xC2\xB7  %02d:%02d  \xC2\xB7  %d m",int(frameRate+.5f),pace_::late,t/60,t%60,int(mx(underfoot(p.x,p.z),waterAt(p.x,p.z))+.5f));
 else sprintf(m,"%02d:%02d  \xC2\xB7  %d m up  \xC2\xB7  %.0f, %.0f",t/60,t%60,int(mx(underfoot(p.x,p.z),waterAt(p.x,p.z))+.5f),p.x,p.z);
 float w=measure(m,13.5f)+32;if(stats==1)glass(ux-w-24,y,w,34,11);type(stats==1?ux-w-8:ux-310,y+21.7f,m,13.5f,stats==1?cream:soft);
}
// How the walk is running, for anyone who wants to know. Everything comes from
// this Mac's own counters; a line whose counter is missing is left out.
static void drawStats(){
 veilA=statE.at();shiftX=shiftY=0;if(stats<2){drawPlace(22);return;}
 const Color good=accent,bad={.96f,.55f,.36f,1};char a[12][48];const char*n[12];bool hot[12]={};int k=0;
 auto line=[&](const char*name,bool alarm,const char*f,auto... v){n[k]=name;hot[k]=alarm;snprintf(a[k++],48,f,v...);};
 line("Late frames, last 10 s",pace_::late>12,"%d of %d",pace_::late,pace_::seen);line("Slowest frame",pace_::worst>34,"%.0f ms",pace_::worst);
#ifdef __APPLE__
#ifdef VEYRA_RAKT
 if(gpu::glassMs>0)line("From input to screen",gpu::glassMs>60,"%.0f ms",gpu::glassMs.load());
#endif
 auto h=health::now();static const char*warmth[]={"Cool","Warm","Hot","Too hot"};
 if(h.clock)line("Graphics chip",h.gpuBusy>.97f,"%.0f%% busy at %.0f MHz",h.gpuBusy*100,h.gpuMHz);if(h.power)line("Graphics power",false,"%.1f W",h.gpuW);
 // Busy, but not with this walk: another program is taking the chip's time and heat.
 if(h.clock&&ownShare>0){float rest=mx(0,h.gpuBusy-ownShare);line("Used by other apps",rest>.25f,"%.0f%%",rest*100);}
 if(h.heat)line("Chip temperature",h.cpuC>90,"%.0f \xC2\xB0""C",h.cpuC);line("Heat, says macOS",h.state>1,"%s",warmth[int(clamp(h.state,0,3))]);
#endif
 line("Picture drawn at",false,"%d \xC3\x97 %d",rw,rh);if(usedSpatial)line("MetalFX input",false,"%d \xC3\x97 %d",ow,oh);line("Size held back for heat",ease<.80f,ease>.995f?"No":"%.0f%%",(1-ease)*100);
 const float W=306,H=150+k*22,X=ux-W-24,Y=22;glass(X,Y,W,H,16);char m[24];sprintf(m,"%d",int(frameRate+.5f));
 float w=type(X+20,Y+45,m,35,frameRate<54?bad:cream,serif());type(X+28+w,Y+44,"frames a second",13.5f,soft);
 // One stroke for each of the last frames; the line marks a frame on time.
 const int bars=133;float base=Y+103,x=X+20;rule(x,base-16.7f*.95f,X+W-20,base-16.7f*.95f,.4f,fade(cream,.30f));
 for(int i=0;i<bars;i++){float ms=pace_::back(bars-1-i);if(ms<=0)continue;float t=mn(48,ms)*.95f;box(x+i*2,base-t,1.4f,t,0,ms>20.5f?bad:fade(good,.75f));}
 for(int i=0;i<k;i++){float y=Y+128+i*22;type(X+20,y,n[i],13.5f,soft);type(X+W-20,y,a[i],13.5f,hot[i]?bad:cream,sans(1));}
 drawPlace(Y+H-32);
}
// Optional accessibility captions. All combat information lives in the scene.
static void drawCaptions(){
 veilA=1;shiftX=shiftY=0;float cx=ux*.5f;if(raid::saying>=0){float point=17+4*subtitleSize;auto&l=raid::lines[raid::saying];const char*who=l.who=='R'?"RAO":l.who=='D'?"DISPATCH":l.who=='F'?"FINCH":l.who=='Y'?"YOU":l.who=='L'?"UNKNOWN":"STONE";Type t=serif(0,.5f);t.halo=8;t.around={0,0,0,.62f};Type k=sans(.5f,1.6f);k.halo=6;k.around={0,0,0,.55f};Color c=l.who=='X'?Color{.98f,.46f,.44f,1}:cream;std::string s=l.text;std::vector<std::string> rows;float most_=mn(ux-120,760);while(!s.empty()){size_t cut=s.size();if(measure(s.c_str(),point,1)>most_){cut=0;for(size_t i=0;i<s.size();i++)if(s[i]==' '){if(measure(s.substr(0,i).c_str(),point,1)>most_)break;cut=i;}if(!cut)cut=s.size();}rows.push_back(s.substr(0,cut));s=cut<s.size()?s.substr(cut+1):"";}
  float y=uy-86-(point+5)*(rows.size()-1.f);if(*who)type(cx,y-28,who,11.5f,soft,k);for(auto&r:rows){type(cx,y,r.c_str(),point,c,t);y+=point+5;}}
}
static void drawPhotoBar(){
 veilA=barE.at();shiftX=0;shiftY=barE.slide(10);char a[6][40];auto&p=player;
 for(int i=1;i<3;i++){
  shiftY=0;rule(ux*i/3,0,ux*i/3,uy,.35f,fade(cream,.30f));rule(0,uy*i/3,ux,uy*i/3,.35f,fade(cream,.30f));
 }
 if(photoDial==1){disc(ux*.5f,uy*.5f,11,{0,0,0,0},{0,0,0,0});for(int i=0;i<4;i++){float s=i&1?1.f:-1.f,q=i&2?1.f:-1.f;rule(ux*.5f+s*13,uy*.5f+q*13,ux*.5f+s*7,uy*.5f+q*13,.7f,cream);rule(ux*.5f+s*13,uy*.5f+q*13,ux*.5f+s*13,uy*.5f+q*7,.7f,cream);}}
 shiftY=barE.slide(10);
 int t=(int)(p.hour*60+.5f)%1440;const char*names[]={"LENS","FOCUS","APERTURE","EXPOSURE","TIME","LOOK"};
 sprintf(a[0],"%.0f mm",focals[focalAt]);
 if(photoFocus>999)sprintf(a[1],"%sInfinity",photoAuto?"Auto  ":"");else sprintf(a[1],photoFocus<10?"%s%.1f m":"%s%.0f m",photoAuto?"Auto  ":"",photoFocus);
 sprintf(a[2],stopsF[stopAt]==(int)stopsF[stopAt]?"f/%.0f":"f/%.1f",stopsF[stopAt]);
 {int w=evAt<0?-evAt:evAt;if(!evAt)sprintf(a[3],"0 EV");else sprintf(a[3],"%s%.1f EV",evAt<0?"\xE2\x80\x93":"+",w/3.f);}
 sprintf(a[4],"%02d:%02d",t/60,t%60);sprintf(a[5],"%s",grades[p.grade]);
 float cell=118,w=6*cell+20,x=(ux-w)*.5f,y=uy-116;
 glass(x,y,w,92,16);
 static float slot=0,from=0,run=1;static int goal=0;
 if(goal!=photoDial){from=slot;goal=photoDial;run=0;}run=uiInstant||uiCalm?1:mn(1,run+opticalDT/.18f);{float k=1-run;slot=mix(from,goal,1-k*k*k);}
 box(x+10+slot*cell+2,y+9,cell-4,46,9,accent);
 for(int i=0;i<6;i++){
  float on=clamp(1-absf(slot-i)),m=x+10+(i+.5f)*cell;
  type(m,y+26,names[i],9.5f,blend(soft,ink,on),sans(.5f,1.2f));type(m,y+45.5f,a[i],15,blend(cream,ink,on),sans(.5f));
 }
 type(ux*.5f,y+77.5f,"\xE2\x86\x90 \xE2\x86\x92 choose     \xE2\x86\x91 \xE2\x86\x93 change     WASD, Q E move     Space hold focus     Return save     O leave",12,soft,sans(.5f));
}
static bool uiMoving(){return menuE.busy()||mapE.busy()||markT<1||(showMap&&(chartE!=wantE||chartX!=wantX||chartZ!=wantZ));}

// ---- Pointer. Positions are fractions of the window from the top left.
static float downX,downY,downCX,downCZ;static int dragRow=-1;static bool moved;
static int rowAt(float x,float y){for(int i:rowsOf(page)){auto&r=rowAt_[i];if(x>=r.x&&x<=r.x+r.w&&y>=r.y&&y<r.y+r.h)return i;}return -1;}
enum{PointMove,PointDown,PointDrag,PointUp};
static int markAt(float px,float py);
static void uiPointer(float fx,float fy,int phase){
 float x=pointX=fx*ux,y=pointY=fy*uy;
 if(photo||islandAsked)return;
 if(!menu&&!showMap&&raid::on&&raid::choosing()){int i=markAt(x,y);if(phase==PointMove||phase==PointDrag)raid::pointAt(i);else if(phase==PointDown&&i>=0){raid::pointAt(i);raid::take(i);}return;}
#ifdef VEYRA_SQUAD
 if(menu&&squad::scores.held)return;
 if(menu&&squad::link.request()&&x>=ux-228&&x<=ux-28&&y>=72&&y<=113){
  if(phase==PointDown)squad::link.decide(x<ux-128);
  return;
 }
#endif
 if(menu){
  layoutMenu();int r=rowAt(x,y);
#ifdef VEYRA_SQUAD
  if(squad::editingName&&phase==PointMove)return;
  if(phase==PointDown&&page==PageSquad&&squad::hasGuide(r)&&absf(x-helpX(rowAt_[r]))<=20){
   dragRow=-1;squad::showGuide();return;
  }
#endif
  if(phase==PointDown)for(int i=0;i<tabsN;i++){auto&q=tabPlate[i];if(q.w>0&&x>=q.x&&x<q.x+q.w&&y>=q.y&&y<q.y+q.h){tab=tabAt(i);binding=-1;sel=rowsOf(page)[0];return;}}
  if(phase==PointMove){if(r>=0&&binding<0)sel=r;return;}
  if(phase==PointUp){if(dragRow>=0)writePrefs();dragRow=-1;return;}
  float s=(x-menuX-menuPad-slideX)/slideW;
  if(phase==PointDrag){if(dragRow>=0)slideTo(dragRow,s);return;}
  if(!wideMenu()&&rootPage==PagePause&&(x<menuX||x>menuX+menuW||y<menuYy||y>menuYy+menuH)){closeMenu();return;}
  if(r<0)return;
  sel=r;char a[48];
  if(slider(r)){if(s>-.08f&&s<1.08f){dragRow=r;slideTo(r,s);}}
  else{float left=rowAt_[r].x+rowAt_[r].w-24-measure(valueOf(r,a),14);cycle(r,stepper(r)&&x<left&&x>left-30?-1:1);} // the arrow before the value
  return;
 }
 if(!showMap)return;
 auto within=[&](Plate q){return q.w>0&&x>=q.x&&x<=q.x+q.w&&y>=q.y&&y<=q.y+q.h;};static float lastClick=-9,lastX,lastY;
 bool on=x>=sheetX&&x<=sheetX+sheetS&&y>=sheetY&&y<=sheetY+sheetS;
 if(phase==PointMove)return;
 if(phase==PointDown){
  if(within(goPlate)){panning=false;teleport();return;}
  panning=on;moved=false;downX=x;downY=y;downCX=wantX;downCZ=wantZ;
  if(!on)showMap=0;
  return;
 }
 if(phase==PointDrag&&panning){
  if(len(x-downX,y-downY)>4)moved=true;
  if(moved){float m=chartE/sheetS,e=wantE;wantX=downCX-(x-downX)*m;wantZ=downCZ-(y-downY)*m;holdChart(e,wantX,wantZ);chartX=wantX;chartZ=wantZ;}
 }
 if(phase==PointUp&&panning){
  panning=false;if(moved)return;
  bool twice=elapsed-lastClick<.45f&&len(x-lastX,y-lastY)<7&&pin.on;lastClick=elapsed;lastX=x;lastY=y;if(twice){lastClick=-9;teleport();return;}
  // A named place is found by its name; the caves and the overlook by their door.
  Known k;if(nearest(x,y,k)){
   if(k.kind==1||k.kind==2){pin=caveDoor(k.kind-1);return;}
   if(k.kind==3){auto&o=outlook::spot;pin={true,false,o.x,o.z,ground(o.x,o.z),o.name,o.yaw,o.pitch};return;}
   if(dropPin(k.x,k.z)){pin.name=k.name;return;}
  }
  if(!dropPin(chartX_(x),chartZ_(y)))announce("Nowhere to stand there");
 }
}
static void uiWheel(float notches){
 if(showMap)zoomChart(pow(1.18f,notches),pointX/ux,pointY/uy);
 else if(menu&&page==PageWorlds){static float spare;spare+=notches;if(absf(spare)>=1){worldTop=int(clamp(float(worldTop-(spare>0?1:-1)),0,mx(0,int(worlds.size())-worldsShown)));spare=0;}}
 else if(photo&&!photoHold){static float spare;spare+=notches;if(absf(spare)>=1){int keep=photoDial;photoDial=0;turnDial(spare>0?1:-1);photoDial=keep?keep:0;spare=0;}}
}

// ---- Drawing ----------------------------------------------------------
void initUI(){
 glGenVertexArrays(1,&uiVA);glBindVertexArray(uiVA);glGenBuffers(1,&uiVB);glBindBuffer(GL_ARRAY_BUFFER,uiVB);
 for(int i=0;i<5;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,0,sizeof(Mark),(void*)(long long)(16*i));glVertexAttribDivisor(i,1);}
 glassP=program(quad_vert,glass_frag);glGenTextures(2,glassT);glGenFramebuffers(2,glassF);
 glUseProgram(ui);glUniform1i(glGetUniformLocation(ui,"veilTex"),43);glUniform1i(glGetUniformLocation(ui,"chartTex"),42);glUniform1i(glGetUniformLocation(ui,"fieldPaper"),41);glUniform1i(glGetUniformLocation(ui,"fieldInk"),40);
}
static void softenScene(){
 static int w,h;int W=mx(16,width/8),H_=mx(16,height/8);
 auto bind=[&](int unit,U t){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);};
 if(w!=W||h!=H_){
  w=W;h=H_;
  for(int i=0;i<2;i++){
   bind(42+i,glassT[i]);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
   glBindFramebuffer(GL_FRAMEBUFFER,glassF[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,glassT[i],0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the interface glass.");
  }
 }
 bind(42,glassT[0]);bind(43,glassT[1]);bind(15,ldrTex);
 glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glViewport(0,0,w,h);glUseProgram(glassP);
 int veil=glGetUniformLocation(glassP,"veil"),src=glGetUniformLocation(glassP,"veilTex");
 // Average down, then two rounds of blur for a wide, creamy softness.
 glUniform1i(src,15);glUniform4f(veil,0,0,w,h);glBindFramebuffer(GL_FRAMEBUFFER,glassF[1]);quad(glassP);
 for(int i=0;i<2;i++){
  float s=i?1.9f:1;
  glUniform1i(src,43);glUniform4f(veil,s/w,0,0,0);glBindFramebuffer(GL_FRAMEBUFFER,glassF[0]);quad(glassP);
  glUniform1i(src,42);glUniform4f(veil,0,s/h,0,0);glBindFramebuffer(GL_FRAMEBUFFER,glassF[1]);quad(glassP);
 }
 glActiveTexture(GL_TEXTURE0);glBindFramebuffer(GL_FRAMEBUFFER,screenF);glViewport(0,0,width,height);
}
// The drawn sheet costs a few dozen fetches per pixel, so it is engraved
// once into a texture and redrawn only when the view of the island moves.
static void flush(){
 glBindVertexArray(uiVA);glBindBuffer(GL_ARRAY_BUFFER,uiVB);
 glBufferData(GL_ARRAY_BUFFER,countM*sizeof(Mark),marks,GL_STREAM_DRAW);glDrawArraysInstanced(GL_TRIANGLES,0,6,countM);
}
static void engraveChart(){
 int side=(int)(sheetS*unitPx+.5f);float key[6]={chartE,chartX,chartZ,(float)side,(float)seed,(float)landingRevision};
 if(!memcmp(key,chartKey,sizeof key))return;
 if(!chartT){glGenTextures(1,&chartT);glGenFramebuffers(1,&chartF);}
 if(key[3]!=chartKey[3]){
  glActiveTexture(GL_TEXTURE0+42);glBindTexture(GL_TEXTURE_2D,chartT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
  glBindFramebuffer(GL_FRAMEBUFFER,chartF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,chartT,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the map sheet.");
 }
 memcpy(chartKey,key,sizeof key);
 glBindFramebuffer(GL_FRAMEBUFFER,chartF);glViewport(0,0,side,side);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
 countM=0;veilA=1;shiftX=shiftY=0;auto&m=put(7,0,0,sheetS,sheetS,{1,1,1,1});
 float e=chartE/8196;m.a=chartX/8196+.5f-e*.5f;m.b=chartZ/8196+.5f-e*.5f;m.c=m.a+e;m.d=m.b+e;
 use(ui);glUniform4f(glGetUniformLocation(ui,"panel"),sheetS,sheetS,unitPx,chartE/sheetS);
 glUniform4f(glGetUniformLocation(ui,"sheet"),0,0,sheetS,sheetS);flush();
 glBindFramebuffer(GL_FRAMEBUFFER,screenF);glViewport(0,0,width,height);
}
#include "sight.h"
// ---- After it is over ----------------------------------------------------------
static void drawResults(){
 veilA=menuE.at();shiftX=shiftY=0;bool won=raid::phase==raid::Quiet_;float X=menuX+menuW+40,W=mn(720,ux-X-34);if(W<360)return;
 struct Line{const char*name;unsigned kills,heads,damage,runes;bool me;};Line l[4];int n=0;float t=raid::director.time;
#ifdef VEYRA_SQUAD
 static squad::Scoreboard board;if(squad::inMission){board=squad::standings(squad::seconds());if(!squad::endedAt)squad::endedAt=squad::seconds();t=float(squad::endedAt-squad::startedAt);
  for(int i=0;i<4;i++)if(board.present(i)){auto&r=board.rows[i];l[n++]={board.label(i),r.kills,r.heads,r.damage,r.runes,i==squad::link.slot};}}
#endif
 if(!n){auto&b=gifts::self();l[n++]={"You",unsigned(mx(0,b.total)),unsigned(mx(0,b.heads)),unsigned(b.damageDealt+.5),unsigned(b.level),true};}
 if(evacReport()){
  shiftX=menuE.slide(-16);
  float y=menuYy,x=menuX+menuW+42,right=menuX+evacWidth()-34,cell=(right-x)/4;
  rule(x-32,y+28,x-32,y+menuH-28,.6f,fade(soft,.32f));
  type(x,y+52,"The Pale Shore",29,cream,letters());
  char row[80];snprintf(row,sizeof row,"%d:%02d",int(t)/60,int(t)%60);
  type(right,y+52,row,24,cream,sans(1));
  rule(x,y+73,right,y+73,.55f,fade(soft,.35f));
  const char* titles[]={"Kills","Headshots","Accuracy","Best streak"};
  unsigned scores[]={l[0].kills,l[0].heads,unsigned(mn(100,100.f*raid::director.landed/mx(1,raid::director.fired))+.5f),unsigned(horde::response.best)};
  for(int j=0;j<4;j++){
   snprintf(row,sizeof row,j==2?"%u%%":"%u",scores[j]);
   type(x+cell*j,y+127,row,36,cream);
   type(x+cell*j,y+151,titles[j],15,soft);
  }
  snprintf(row,sizeof row,"%s    /    %s horde",rules::hardName[rules::now.hard],rules::now.size==rules::Usual?"Normal":rules::now.size==rules::Huge?"Huge":"Smaller");
  type(x,y+menuH-29,row,14,soft);
  snprintf(row,sizeof row,"%u damage    /    %u %s",l[0].damage,l[0].runes,l[0].runes==1?"rune":"runes");
  type(right,y+menuH-29,row,14,soft,sans(1));
  shiftX=0;return;
 }
 int best=0;for(int i=1;i<n;i++)if(l[i].kills>l[best].kills)best=i;
 float H=166+n*50+58,Y=(uy-H)*.5f;glass(X,Y,W,H,18);char a[80];int s_=int(t);
 type(X+30,Y+54,won?"Extraction report":"Last transmission",32,cream,letters());
 snprintf(a,sizeof a,"%s difficulty, %s horde",rules::hardName[rules::now.hard],rules::now.size==rules::Usual?"normal":rules::now.size==rules::Huge?"huge":"smaller");type(X+30,Y+82,a,15,soft);
 snprintf(a,sizeof a,"%d:%02d",s_/60,s_%60);type(X+W-30,Y+54,a,28,cream,sans(1));type(X+W-30,Y+82,"survived",14,soft,sans(1));
 float right=X+W-30,step=mn(108,(W-230)/4);const char*const head[]={"Kills","Headshots","Damage","Runes"};
 for(int k=0;k<4;k++)type(right-step*(3-k),Y+124,head[k],13.5f,soft,sans(1));rule(X+30,Y+136,right,Y+136,.6f,fade(soft,.35f));
 for(int i=0;i<n;i++){float y=Y+170+i*50;if(l[i].me&&n>1)box(X+16,y-30,W-32,44,5,fade(ember,.13f));type(X+30,y,l[i].name,mn(19,19*(W-260-step*2)/mx(1,measure(l[i].name,19))),l[i].me?cream:soft);
  unsigned v[]={l[i].kills,l[i].heads,l[i].damage,l[i].runes};for(int k=0;k<4;k++){snprintf(a,sizeof a,"%u",v[k]);type(right-step*(3-k),y,a,19,k==0&&i==best&&n>1&&l[i].kills?ember:cream,sans(1));}}
 float y=Y+H-26;
 if(n==1&&horde::response.best>1&&W>=410){
  snprintf(a,sizeof a,"Best streak   %d",horde::response.best);type(right,y,a,15,ember,sans(1));
 }
 if(n==1&&raid::director.fired>0){snprintf(a,sizeof a,"Accuracy   %d%%",int(mn(100,100.f*raid::director.landed/raid::director.fired)+.5f));type(X+30,y,a,14.5f,soft);}
 else if(n>1&&l[best].kills){snprintf(a,sizeof a,"Most kills: %s",l[best].name);type(X+30,y,a,14.5f,soft);}
}
#ifdef VEYRA_SQUAD
// Names above the people standing there, and the places still open.
static bool onScreen(armed::V3 p,float&x,float&y){
 float a=player.yaw,b=player.pitch;armed::V3 d{p.x-player.x,p.y-eyeHeight,p.z-player.z};
 float f=(sinf(a)*d.x-cosf(a)*d.z)*cosf(b)+d.y*sinf(b),r=cosf(a)*d.x+sinf(a)*d.z,u=d.y*cosf(b)-(sinf(a)*d.x-cosf(a)*d.z)*sinf(b);
 if(f<.3f)return false;float v=lensNow();x=ux*.5f+r/(f*v)*uy*.5f;y=uy*.5f-u/(f*v)*uy*.5f;return true;}
static void drawGathered(){
 veilA=menuE.at();shiftX=shiftY=0;auto board=squad::standings(squad::seconds());unsigned here=squad::presentMask();
 for(int i=0;i<4;i++){armed::V3 at=squad::stand(i);float x,y;Type t=sans(.5f);t.halo=6;t.around={0,0,0,.6f};
  if(here>>i&1){if(!onScreen(at+armed::V3{0,2.06f,0},x,y))continue;bool set=squad::isReady(i);
   const char*n=i==squad::link.slot&&!squad::scores.mine.text[0]?"You":board.label(i);type(x,y-20,n,18,cream,t);{auto k=gifts::flareInk(i);disc(x-measure(n,18)*.5f-13,y-26,5,{k.x,k.y,k.z,1});} // the colour of their flares
   char p[40];int ping=board.rows[i].ping;if(set)snprintf(p,sizeof p,"Ready");else if(i&&ping)snprintf(p,sizeof p,"Not ready   %d ms",ping);else snprintf(p,sizeof p,"Not ready");
   type(x,y,p,14,set?Color{.62f,.90f,.55f,1}:soft,t);}
  else if(!squad::guest()&&onScreen(at+armed::V3{0,.95f,0},x,y))type(x,y,"Open spot",14,fade(cream,.55f),t);}
 float c=squad::countdown();if(c>0){char a[8];snprintf(a,sizeof a,"%d",int(ceilf(c)));Type t=letters(.5f);t.halo=10;t.around={0,0,0,.7f};type((menuX+menuW+ux)*.5f,uy*.30f,a,120,cream,t);}
}
#endif
#ifdef VEYRA_SQUAD
#include "squad/board.h"
#endif
void drawUI(){
 if(photoHold){if(--photoHold==0)developStill();return;}
 float dt=opticalDT;
 // One unit is one point, shrinking only when a small window needs it.
 uy=clamp(height/uiDensity,706,1000);uy=mx(uy,1000.f*height/width);ux=uy*width/height;unitPx=height/uy;
 if(hintLife>0&&!menu&&!showMap&&!photo){hintLife-=dt;if(foot-hintFoot>7)hintLife=mn(hintLife,1);}
 bool bar=photo&&photoIdle<4&&ttl<=0;
 if(ttl>0)memcpy(toastText,notification,sizeof toastText);
 bool deciding=false,boardVisible=false;
#ifdef VEYRA_SQUAD
 boardVisible=squad::scores.held&&squad::link.live()&&!islandAsked;
 deciding=boardVisible||squad::link.request()!=nullptr;
#endif
 // The pointer becomes live immediately on resume. Never leave a clickable
 // hand behind the outgoing pause overlay, even for one frame.
 if(!menu&&pickingPower())menuE.v=0;
 bool combat=combatCue()&&arriving<=0&&photoBlink<=0&&menuE.v<=0&&mapE.v<=0;
 if(!deciding&&!combat&&raid::on&&!menu&&!photo&&!showMap&&!islandAsked&&menuE.v<=0&&arriving<=0&&photoBlink<=0&&
    (subtitleSize<0||raid::saying<0)){wasMap=false;return;}
 menuE.run(menu,dt);mapE.run(showMap,dt);toastE.run(!raid::on&&ttl>0&&!menu&&!showMap,dt);hintE.run(!raid::on&&hintLife>.5f&&!menu&&!showMap&&!photo,dt);barE.run(bar,dt);statE.run(!raid::on&&stats&&!photo,dt);
 if(!deciding&&!combat&&menuE.v+mapE.v+toastE.v+hintE.v+barE.v+statE.v+photoBlink+arriving<=0&&!islandAsked&&!(raid::on&&subtitleSize>=0&&raid::saying>=0&&!photo)){wasMap=false;return;}
 if(mapE.v>0){moveChart(dt);engraveChart();}
 countM=0;
 if(deciding||menuE.v+mapE.v+toastE.v+hintE.v+barE.v+statE.v>0||islandAsked)softenScene();
 if(combat)drawCombat();
 if(combat&&views::labelTime>0){
  veilA=sm(0,.32f,views::labelTime);shiftX=shiftY=0;
  Type label=sans(0,.35f);label.halo=5;label.around={0,0,0,.86f};
  type(32,worn()?96:65,views::rig().name,15,cream,label);veilA=1;
 }
 // H previously changed the preference but showed nothing in a mission.
 // Plain text avoids blurring a second copy of the world behind a counter.
 if(combat&&stats&&!raid::waking()){
  veilA=1;shiftX=shiftY=0;char report[112];Type t=sans(0);t.halo=5;t.around={0,0,0,.8f};
#ifdef VEYRA_RAKT
  if(stats==2)snprintf(report,sizeof report,"%d fps    GPU %.1f ms    %d x %d",int(frameRate+.5f),gpu::gpuMs,rw,rh);
  else
#endif
  snprintf(report,sizeof report,"%d fps",int(frameRate+.5f));
  type(32,worn()?68:36,report,13,cream,t);
 }
 if(raid::on&&raid::cine&&raid::phase==raid::Breaking&&!menu&&!photo){
  float t=raid::clock_-raid::cutAt-6.25f;
  if(t>0){
   // Leave the bottom of the recording clear for the final radio line.
   float x=ux*.5f,y=uy*.40f;
   veilA=sm(0,.42f,t)*(1-sm(2.78f,3.34f,t));shiftX=shiftY=0;
   box(0,0,ux,uy,0,{0,0,0,.47f});
   auto& mark=put(13,x-105,y-105,210,210,{1.f,.16f,.07f,1});
   mark.p=float(gifts::Count+gifts::BloodGod+1);mark.q=sm(0,.72f,t);mark.r=fmodf(elapsed,600);mark.a=.5f;
   veilA*=sm(.58f,1.18f,t);type(x,y+158,"Veyra",86,cream,letters(.5f));veilA=1;
  }
 }
 if(raid::on&&subtitleSize>=0&&!photo&&!menu&&!showMap)drawCaptions();
 if(!raid::on&&statE.v>0)drawStats();
 if(barE.v>0)drawPhotoBar();
 if(!raid::on&&hintE.v>0)drawHint();
 if(!raid::on&&toastE.v>0)drawToast();
 if(menuE.v>0)drawMenu(dt);
 if(menuE.v>0&&page==PagePause&&raid::on)drawBuild();
 if(menuE.v>0&&page==PageFallen&&raid::on)drawResults();
#ifdef VEYRA_SQUAD
 if(menuE.v>0&&squad::staging())drawGathered();
#endif
 if(mapE.v>0){drawMap();wasMap=true;}else wasMap=false;
 if(islandAsked){
  veilA=1;shiftX=shiftY=0;put(9,0,0,ux,uy,{.50f,.52f,.51f,.90f});float x=ux*.5f,y=uy*.5f;
  {char m[60];snprintf(m,sizeof m,freshWorld?"Making %s":"Sailing to %s",comingName);float size=mn(36.f,36*(ux-120)/measure(m,36,1));type(x,y-6,m,size,cream,serif(-.3f,.5f));}
  type(x,y+24,freshWorld?"Raising mountains, cutting rivers, planting woods":"Back in a moment",14.5f,soft,sans(.5f));
  // An uncalibrated film leader. Never imply a percentage for world generation.
  for(int i=-15;i<=15;i++){
   float dx=i*6.f,h=i%5?3.f:8.f;
   float sweep=uiCalm?0:sm(.62f,1.f,cosf(worldSince*3.4f-i*.18f));
   rule(x+dx,y+57,x+dx,y+57-h-4*sweep,1.2f,fade(cream,.32f+.62f*sweep));
  }
 }
 if(arriving>0){veilA=1;shiftX=shiftY=0;float d=mn(1.f,arriving*1.35f);box(0,0,ux,uy,0,{.012f,.014f,.013f,d*d*(3-2*d)});}
#ifdef VEYRA_SQUAD
 if(boardVisible)drawSquadBoard(squad::standings(squad::seconds()),squad::link.slot);
 if(auto* req=squad::link.request();req&&!islandAsked){
  char ip[INET_ADDRSTRLEN]{},line[96];auto peer=req->addr.socket4();
  inet_ntop(AF_INET,&peer.sin_addr,ip,sizeof ip);
  if(squad::forwardHost())snprintf(line,sizeof line,"Join request via game tunnel");
  else snprintf(line,sizeof line,"Join request from %s",ip);
  veilA=1;shiftX=shiftY=0;
  glass(ux-344,28,316,85,12);
  type(ux-326,57,line,15,cream);
  rule(ux-326,69,ux-46,69,1,fade(soft,.35f));
  type(ux-212,96,"Y  Approve",14,cream);
  type(ux-119,96,"N  Decline",14,soft);
 }
#endif
 if(photoBlink>0){veilA=1;shiftX=shiftY=0;box(0,0,ux,uy,0,{0,0,0,.8f*photoBlink});}
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDisable(GL_DEPTH_TEST);
 use(ui);glUniform4f(glGetUniformLocation(ui,"panel"),ux,uy,unitPx,chartE/mx(1,sheetS));
 glUniform4f(glGetUniformLocation(ui,"sheet"),sheetX,sheetY+(mapE.v>0?mapE.slide(12):0),sheetS,sheetS);
 if(combat&&armed::paperAtlas){glActiveTexture(GL_TEXTURE0+41);glBindTexture(GL_TEXTURE_2D,armed::paperAtlas);glActiveTexture(GL_TEXTURE0+40);glBindTexture(GL_TEXTURE_2D,armed::inkAtlas);glActiveTexture(GL_TEXTURE0);}
 if(mapE.v>0){glActiveTexture(GL_TEXTURE0+42);glBindTexture(GL_TEXTURE_2D,chartT);glActiveTexture(GL_TEXTURE0);}
 flush();glDisable(GL_BLEND);
}
