#pragma once
// Screen centre is the camera ray used by shoot(). Use the world lens for
// angular dispersion, independent of the lens used to draw the hands.
static bool combatCue(){if(raid::on&&raid::flareSays>0)return true;
 return raid::raidLives()&&(raid::phase==raid::Camp||raid::phase==raid::Crossing||raid::phase==raid::Heart)
  &&!armed::man::whole&&!menu&&!showMap&&!islandAsked&&!worldBusy&&raid::black<.45f;
}
static void drawSight(){
 float cx=ux*.5f,cy=uy*.5f,px=mx(1,1/unitPx);
 auto stroke=[&](float x,float y,float gap,float length,float weight,Color ink){
  float a=cx+x*gap,b=cy+y*gap,c=a+x*length,d=b+y*length;
  rule(a,b,c,d,weight+.74f*px,{.002f,.004f,.006f,ink.a*.76f});
  rule(a,b,c,d,weight,ink);
 };
 // Nothing marks the centre of the view: a gun is aimed with its own sights.
 // Only a round that lands says so.
 using Hit=horde::Response;
 auto&hit=horde::response;
 if(hit.life<=0||hit.marker==Hit::None||worn())return; // nothing is drawn over what a camera records
 bool head=hit.marker==Hit::Headshot,kill=hit.marker==Hit::Kill;
 float left=hit.life/hit.duration,alpha=sm(0,.48f,left);
 Color ink=head?Color{1,.70f,.23f,alpha}:kill?Color{1,.22f,.14f,alpha}:Color{1,1,1,alpha};
 float gap=5+(head?10:kill?7:4)*left*left;
 for(int x:{-1,1})for(int y:{-1,1}){
  stroke(x*.7071f,y*.7071f,gap,head?11:kill?9:6,(kill||head?1.12f:.85f)*px,ink);
  if(head)stroke(x*.7071f,y*.7071f,gap+9,3.5f,px,ink);
 }
}
#include "cards.h"
// Which way you face, along the top: the quarters of the sky, the way out in red
// and everybody else in the colour of their flares.
constexpr float stripY=30;
static bool stripShown(){return raid::raidLives()&&!raid::waking()&&!raid::loose.on&&!raid::visionOpen();}
static void drawStrip(){
 if(!stripShown())return;const float cx=ux*.5f,half=mn(300,ux*.22f),span=70*PI/180,y=stripY;Type t=sans(.5f,.4f);t.halo=6;
 auto edge=[&](float x){return 1-sm(.72f,1,absf(x-cx)/half);};auto at=[&](float way){return cx+armed::man::round_(way-player.yaw)/span*half;};
 static const char*const quarter[]={"N","NE","E","SE","S","SW","W","NW"};
 for(int k=0;k<24;k++){float way=k*TAU/24;if(absf(armed::man::round_(way-player.yaw))>span)continue;float x=at(way),a=edge(x);if(a<.03f)continue;
  if(k%3==0){bool main_=k%6==0;t.around={0,0,0,.84f*a};type(x,y+(main_?6:5),quarter[k/3],main_?19:14,fade(main_?cream:soft,a),t);}
  else{char n[6];snprintf(n,sizeof n,"%d",k*15);t.around={0,0,0,.7f*a};rule(x,y-6,x,y-1,1.3f,fade(cream,.60f*a));type(x,y+10,n,10.5f,fade(soft,.85f*a),t);}}
 rule(cx,y-15,cx,y-9,2.2f,cream); // straight ahead
 auto mark=[&](armed::V3 p,Color ink,float size_,bool far_){armed::V3 d=p-raid::me();float off=armed::man::round_(atan2(d.x,-d.z)-player.yaw);bool out=absf(off)>span*.94f;float x=cx+clamp(off/span,-.94f,.94f)*half,yy=y+22;
  if(out){float s=off>0?1:-1;rule(x-4*s,yy-5,x+3*s,yy,2.4f,ink);rule(x+3*s,yy,x-4*s,yy+5,2.4f,ink);}else disc(x,yy,size_,ink,{0,0,0,.55f},1.2f);
  if(far_){char n[16];snprintf(n,sizeof n,"%d m",int(len(d.x,d.z)));t.around={0,0,0,.84f};type(x,yy+18,n,13,ink,t);}};
 for(int i=0;i<4;i++){auto&b=gifts::party[i];if(i==gifts::local||!b.active||b.hp<=0)continue;auto k=gifts::flareInk(i);mark(b.at,{k.x,k.y,k.z,1},3.6f,false);}
 if(raid::beamUp>.02f)mark(raid::pad,{1,.25f,.17f,1},5.2f,true);
}
static void drawCombat(){
 veilA=1;shiftX=shiftY=0;drawSight();
 if(worn()){ // what such a camera writes over its own picture
  static char day[16]={};if(!day[0]){time_t now=time(nullptr);strftime(day,sizeof day,"%Y-%m-%d",localtime(&now));}
  static float began=-1;static int wasRun=0;if(began<0||horde::killed<wasRun)began=elapsed;wasRun=horde::killed;int s=(int(player.hour*60)*60+int(elapsed-began))%86400;char t[64];Type a=sans(1,.9f);a.halo=7;a.around={0,0,0,.88f};Color ink{.97f,.98f,.96f,.96f};
  snprintf(t,sizeof t,"%s  %02d:%02d:%02d",day,s/3600,s/60%60,s%60);type(ux-34,44,t,14,ink,a);type(ux-34,63,"BODY 04   TIDE STATION",12,{ink.r,ink.g,ink.b,.86f},a);
  if(fmodf(elapsed,1.6f)<1.05f)disc(39,39,4.6f,{.92f,.13f,.10f,.88f});Type b=sans(0,.9f);b.halo=7;b.around=a.around;type(51,44,"REC",14,ink,b);
 }
#ifdef COUNTING
 if(!strcmp(trial::off,"icon")){box(-20,-20,ux+40,uy+40,0,{0,0,0,1});float s_=uy*.98f;auto&m=put(13,(ux-s_)*.5f,(uy-s_)*.5f,s_,s_,{1.f,.16f,.07f,1});m.p=float(gifts::Count+gifts::BloodGod+1);m.q=1;m.r=7.3f;m.a=.8f;return;}
 if(!strcmp(trial::off,"runes")){for(int o=0;o<gifts::Count+gifts::Fusions;o++){int c=o%11,r=o/11;drawMark(o,1,o>=gifts::Count?4:int(gifts::cards[o].gate),ux*(.055f+.089f*c),uy*(.075f+.163f*r),uy*.088f,1,1,0);}return;}
#endif
 auto&r=raid::route;auto&D=raid::director;
 drawStrip();const float top=stripShown()?96:50;
 const float cx=ux*.5f;
 auto cue=[&](float y,const char*msg,float left=1,bool warm=false){
  float a=sm(0,.45f,left);Type t=sans(.5f,.6f);
  t.halo=6;t.around={0,0,0,.84f*a};
  type(cx,y,msg,15,fade(warm?Color{1,.79f,.47f,1}:cream,a),t);
 };
 char msg[160];
 if(D.grab>0){cue(uy*.60f,"E    Break free",1,true);return;}
 drawCards();
 if(raid::flareSays>0){raid::flareSays-=opticalDT;float a=clamp(raid::flareSays*2);auto k=gifts::flareInk(gifts::local);Type t=sans(.5f);t.halo=6;t.around={0,0,0,.8f*a};float w=measure(raid::flareLine,16);disc(cx-w*.5f-14,uy*.79f-5.5f,5,{k.x,k.y,k.z,a});type(cx,uy*.79f,raid::flareLine,16,fade(cream,a),t);}
 if(raid::visionOpen())return; // nothing else is written on the air
 if(raid::phase==raid::Camp&&!armed::busy()&&raid::prompt()>=0)cue(uy*.64f,"E    Pick up");
 if(raid::waking())return;
 if(raid::phase==raid::Heart){
  int d=int(len(raid::me().x-raid::pad.x,raid::me().z-raid::pad.z)),left=int(ceilf(r.limit));
  if(left<=0)snprintf(msg,sizeof msg,d>4?"Get to the ladder     /     %d m":"Hold on",d);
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
 if(raid::beamUp>0&&(raid::phase==raid::Camp||r.guideTime>0)){
  snprintf(msg,sizeof msg,"Get to the red smoke");
  cue(top,msg,raid::phase==raid::Camp?1:r.guideTime);
 }
}
