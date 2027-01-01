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
 if(raid::phase==raid::Heart){
  if(r.limit>0){
   bool inside=D.hall&&armed::size(raid::me()-raid::ruby)<36;
   snprintf(msg,sizeof msg,"%s     /     %d s",inside?"Hold the hall":"Return to the hall",int(ceilf(r.limit)));
  }else snprintf(msg,sizeof msg,"Break the glowing seams     /     %d left",raid::seamsLeft);
  cue(50,msg);return;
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
  cue(50,msg);return;
 }
 for(int i=0;i<3;i++){
  auto&p=r.posts[i];if(!p.present||p.reward>=0)continue;
  int d=int(armed::size(p.pos-raid::me()));
  if(d<65){
   snprintf(msg,sizeof msg,"%s     /     %d m     /     %s",raid::stopNames[i],d,p.won?"Collect your rune":d<22?"F   Sound the alarm":"Optional defense");
   cue(50,msg);return;
  }
 }
 if(raid::phase==raid::Camp){
  if(!raid::holds())cue(50,"Find a weapon in the grass");
  else if(raid::clock_<12)cue(50,"Follow the storm to the cave",12-raid::clock_);
 }else if(r.guideTime>0){
  auto&c=raid::beacon;int d=int(len(player.x-c.x,player.z-c.z));
  if(D.hall)cue(50,"Find the stone in the main chamber",r.guideTime);
  else{
   snprintf(msg,sizeof msg,"%s     /     Cave entrance   %d m",d<45?"Enter the cave":"Follow the storm",d);
   cue(50,msg,r.guideTime);
  }
 }
}
