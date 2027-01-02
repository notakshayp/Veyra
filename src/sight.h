#pragma once
// Screen centre is the camera ray used by shoot(). Use the world lens for
// angular dispersion, independent of the lens used to draw the hands.
static bool combatCue(){
 if(raid::riding&&raid::cine)return !menu&&!showMap&&!photo;
 if(raid::on&&raid::visionOpen())return !menu&&!photo&&!showMap&&!islandAsked&&!worldBusy;
 if(raid::on&&raid::flareSays>0)return true;
 return raid::raidLives()&&(raid::phase==raid::Camp||raid::phase==raid::Crossing||raid::phase==raid::Heart)
  &&!armed::man::whole&&!raid::droneOn&&!menu&&!showMap&&!islandAsked&&!worldBusy&&raid::black<.45f;
}
#include "cards.h"
// A compass tape, small and plain, as on an old instrument. A red line on it is
// where the smoke stands. No arrows, no numbers, nobody else.
constexpr float stripY=24;
static bool stripShown(){return raid::raidLives()&&!raid::waking()&&!raid::loose.on&&!raid::visionOpen();}
static void drawStrip(){
 if(!stripShown())return;const float cx=ux*.5f,half=mn(118,ux*.12f),span=62*PI/180,y=stripY;Type t=sans(.5f,.3f);t.halo=4;
 auto tick=[&](float way,float tall,float wide,Color ink){float off=armed::man::round_(way-player.yaw);if(absf(off)>=span)return;float bend=sinf(off/span*PI*.5f),x=cx+bend*half,a=1-sm(.60f,1,absf(off)/span);if(a<=.02f)return;rule(x+.9f,y+.7f,x+.9f,y+tall+.7f,wide+.3f,{0,0,0,.62f*ink.a*a});rule(x,y,x,y+tall,wide,fade(ink,a));};
 for(int k=0;k<72;k++)tick(k*TAU/72,k%6==0?6:k%2==0?4:2.5f,1,{.97f,.96f,.92f,k%6==0?1.f:.72f});
 static const char*const quarter[]={"N","E","S","W"};for(int k=0;k<4;k++){float off=armed::man::round_(k*PI/2-player.yaw);if(absf(off)>=span)continue;float a=1-sm(.60f,1,absf(off)/span);t.around={0,0,0,.9f*a};type(cx+sinf(off/span*PI*.5f)*half,y+18,quarter[k],11,fade(cream,.9f*a),t);}
 if(raid::beamUp>.02f){armed::V3 d=raid::pad-raid::me();tick(atan2(d.x,-d.z),9,1.8f,{.95f,.20f,.13f,1});}
 rule(cx,y-6,cx,y-.5f,2.9f,{0,0,0,.36f});rule(cx,y-5.4f,cx,y-1,1.3f,cream);
}
// A camera export carries a small device stamp. Keep each character on
// its own cell so the digits stay still as the time rolls over.
static void recorderStamp(){
 if(!worn()||cam::overlay==cam::Off||(raid::droneOn&&!raid::riding)||raid::loose.on)return;
 if(!raid::recordStart){
  time_t now=time(nullptr);
  raid::recordStart=now-now%86400+time_t(player.hour*3600+.5)-time_t(raid::recordSeconds);
 }
 time_t at=raid::recordStart+time_t(raid::recordSeconds);
 auto utc=gmtime(&at);if(!utc)return;
 char t[32];Color white={.99f,.99f,.97f,.97f};
 if(cam::overlay==cam::Classic){
  strftime(t,sizeof t,"%Y-%m-%d  %H:%M:%S",utc);
  Type a=sans(1,.9f);a.halo=7;a.around={0,0,0,.88f};
  type(ux-34,44,t,14,white,a);type(ux-34,63,"BODY 04   TIDE STATION",12,fade(white,.86f),a);
  if(fmodf(elapsed,1.6f)<1.05f)disc(39,39,4.6f,{.92f,.13f,.10f,.88f});
  a.align=0;type(51,44,"REC",14,white,a);return;
 }
 strftime(t,sizeof t,"%Y-%m-%d T%H:%M:%SZ",utc);
 float scale=clamp(uy/768.f,.90f,1.22f);
 float right=ux-22*scale,y=21*scale;
 Type a=sans(.5f);a.halo=5.6f;a.around={0,0,0,.95f};
 float cell=10.7f*scale,size=17*scale,end=right-40*scale;
 float start=end-cell*strlen(t);
 for(int i=0;t[i];i++){
  if(t[i]==' ')continue;
  char ch[2]={t[i],0};
  type(start+(i+.5f)*cell,y+13*scale,ch,size,white,a);
 }
 // Fit the wider letters of the device name between the same margins.
 char device[32];snprintf(device,sizeof device,"VEYRA BODY 4  V%06u",paleKey+U(gifts::local));
 a.align=0;a.track=(end-start-measure(device,size))/(strlen(device)-1);
 type(start,y+32*scale,device,size,white,a);
 // Paired amber strokes form a split V beside the serial.
 auto stroke=[&](float x,float h,float u,float v,float weight,Color c){
  rule(right+x*scale,y+h*scale,right+u*scale,y+v*scale,weight*scale,c);
 };
 for(int i=0;i<2;i++){
  Color c=i?Color{1,.79f,.12f,.97f}:Color{0,0,0,.82f};
  float width=i?2.2f:3.5f;
  stroke(-32,4,-17,30,width,c);stroke(-17,30,-2,4,width,c);
  stroke(-22,4,-17,13,width,c);stroke(-17,13,-12,4,width,c);
 }
}
static void drawCombat(){
 veilA=1;shiftX=shiftY=0;
 recorderStamp();if(raid::cine)return;
#ifdef COUNTING
 if(!strcmp(trial::off,"icon")){box(-20,-20,ux+40,uy+40,0,{0,0,0,1});float s_=uy*.98f;auto&m=put(13,(ux-s_)*.5f,(uy-s_)*.5f,s_,s_,{1.f,.16f,.07f,1});m.p=float(gifts::Count+gifts::BloodGod+1);m.q=1;m.r=7.3f;m.a=.8f;return;}
 if(!strcmp(trial::off,"runes")){for(int o=0;o<gifts::Count+gifts::Fusions;o++){int c=o%11,r=o/11;drawMark(o,1,o>=gifts::Count?4:int(gifts::cards[o].gate),ux*(.055f+.089f*c),uy*(.075f+.163f*r),uy*.088f,1,1,0);}return;}
#endif
 auto&r=raid::route;auto&D=raid::director;
 drawStrip();const float top=stripShown()?66:50;
 const float cx=ux*.5f;
 auto cue=[&](float y,const char*msg,float left=1,bool warm=false){
  float a=sm(0,.45f,left);Type t=sans(.5f,.6f);
  t.halo=6;t.around={0,0,0,.84f*a};
  type(cx,y,msg,15,fade(warm?Color{1,.79f,.47f,1}:cream,a),t);
 };
 char msg[160];
 if(D.grab>0&&!raid::visionOpen()){cue(uy*.60f,"E    Break free",1,true);return;}
 drawCards();
 if(raid::flareSays>0){raid::flareSays-=opticalDT;float a=clamp(raid::flareSays*2);auto k=gifts::flareInk(gifts::local);Type t=sans(.5f);t.halo=6;t.around={0,0,0,.8f*a};float w=measure(raid::flareLine,16);disc(cx-w*.5f-14,uy*.79f-5.5f,5,{k.x,k.y,k.z,a});type(cx,uy*.79f,raid::flareLine,16,fade(cream,a),t);}
 if(raid::visionOpen())return; // nothing else is written on the air
 if(raid::phase==raid::Camp&&!armed::busy()&&raid::prompt()>=0)cue(uy*.64f,"E    Pick up");
 if(raid::waking())return;
 if(raid::phase==raid::Heart){
  int d=int(len(raid::me().x-raid::pad.x,raid::me().z-raid::pad.z)),left=int(ceilf(r.limit));
  if(left<=0)snprintf(msg,sizeof msg,d>30?"Get back to the smoke     /     %d m":"Hold on",d);
  else if(d>30)snprintf(msg,sizeof msg,"Get back to the smoke     /     Helicopter in %d:%02d",left/60,left%60);
  else snprintf(msg,sizeof msg,"Hold out     /     Helicopter in %d:%02d",left/60,left%60);
  cue(top,msg);return;
 }
 if(r.stand>=0){
  float range=armed::size(r.posts[r.stand].pos-raid::me());
  const char*name=raid::stopNames[r.stand];
  if(range>=28)snprintf(msg,sizeof msg,"Return to %s",name);
  else if(D.beat!=raid::Surge)snprintf(msg,sizeof msg,"%s     /     Prepare for the surge",name);
  else{
   int remaining=std::max(0,6+r.targets-horde::killed);
   if(remaining&&r.held<18)snprintf(msg,sizeof msg,"%s     /     Hold %d s     /     %d kills left",name,int(ceilf(18-r.held)),remaining);
   else if(remaining)snprintf(msg,sizeof msg,"%s     /     %d more kills or hold %d s",name,remaining,int(ceilf(32-r.held)));
   else snprintf(msg,sizeof msg,"%s     /     Hold %d s",name,int(ceilf(mx(0,18-r.held))));
  }
  cue(top,msg);return;
 }
 for(int i=0;i<3;i++){
  auto&p=r.posts[i];if(!p.present||p.reward>=0)continue;
  int d=int(armed::size(p.pos-raid::me()));
  if(d<65){
   snprintf(msg,sizeof msg,"%s     /     %d m     /     %s",raid::stopNames[i],d,p.won?"Collect your rune":d<22?"F   Sound the alarm":"Optional defense");
   cue(top,msg);return;
  }
 }
 // The signal plume and compass already tell this story.
}
