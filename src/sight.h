#pragma once
// Screen centre is the camera ray used by shoot(). Use the world lens for
// angular dispersion, independent of the lens used to draw the hands.
static bool combatCue(){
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
 if(armed::on&&submerged<.4f&&!armed::busy()&&!armed::gunHidden_&&!armed::curtain&&armed::run<.5f&&raid::director.grab<=0){
  float aim=armed::aim;
  float cone=armed::dispersion(armed::now,len(vx,vz),airborne,aim,armed::heat);
  float gap=3.75f+mn(16,.5f*uy*cone/lensNow())+armed::punch*(3-aim);
  float alpha=(1-sm(.24f,.5f,armed::run))*(1-sm(.35f,.96f,aim));
  if(alpha>.01f)for(int s:{-1,1}){
   stroke(s,0,gap,5,.72f*px,fade(cream,.91f*alpha));
   stroke(0,s,gap,5,.72f*px,fade(cream,.91f*alpha));
  }
  // The M4's illuminated sight replaces the centre dot once shouldered.
  if(armed::now!=0||aim<.86f){
   disc(cx,cy,1.96f*px,{0,0,0,.72f});
   disc(cx,cy,1.14f*px,{1,.98f,.87f,.99f});
  }
 }
 using Hit=horde::Response;
 auto&hit=horde::response;
 if(hit.life<=0||hit.marker==Hit::None)return;
 bool head=hit.marker==Hit::Headshot,kill=hit.marker==Hit::Kill;
 float left=hit.life/hit.duration,alpha=sm(0,.48f,left);
 Color ink=head?Color{1,.70f,.23f,alpha}:kill?Color{1,.22f,.14f,alpha}:Color{1,1,1,alpha};
 float gap=6+4*(1-left*left);
 for(int x:{-1,1})for(int y:{-1,1}){
  stroke(x*.7071f,y*.7071f,gap,kill?9:6,(kill||head?1.12f:.85f)*px,ink);
  if(head)stroke(x*.7071f,y*.7071f,gap+9,3.5f,px,ink);
 }
}
static void drawCombat(){
 veilA=1;shiftX=shiftY=0;drawSight();
 auto&r=raid::route;auto&D=raid::director;
 const float cx=ux*.5f;
 auto cue=[&](float y,const char*msg,float left=1,bool warm=false){
  float a=sm(0,.45f,left);Type t=sans(.5f,.6f);
  t.halo=6;t.around={0,0,0,.84f*a};
  type(cx,y,msg,15,fade(warm?Color{1,.79f,.47f,1}:cream,a),t);
 };
 char msg[160];
 if(D.grab>0){cue(uy*.60f,"E    Break free",1,true);return;}
 if(r.choice>=0){
  int j=r.choice*2;
  snprintf(msg,sizeof msg,"Bind a rune       1    %s        2    %s",raid::runes[j],raid::runes[j+1]);
  cue(uy*.64f,msg,1,true);
 }else if(r.rewardTime>0){
  snprintf(msg,sizeof msg,"%s bound",raid::runes[r.reward]);cue(uy*.64f,msg,r.rewardTime,true);
 }else if(r.readyTime>0&&r.waveReady)cue(uy*.64f,"X    Breakwater ready",r.readyTime,true);
 else if(raid::phase==raid::Camp&&!armed::busy()&&raid::prompt()>=0)cue(uy*.64f,"E    Pick up");
 const char*perks[]={"Steadier aim","Faster reload","More damage"};
 if(r.rankTime>0&&armed::mastery>0&&armed::mastery<=3){
  const char*effects[]={"23% less recoil","24% faster reload","35% more damage"};
  snprintf(msg,sizeof msg,"Rune %d     /     %s",armed::mastery,effects[armed::mastery-1]);
  cue(78,msg,r.rankTime,true);
 }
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
  auto&p=r.posts[i];if(!p.present||p.reward>=0||i==r.choice)continue;
  int d=int(armed::size(p.pos-raid::me()));
  if(d<65){
   snprintf(msg,sizeof msg,"%s     /     %d m     /     %s",raid::stopNames[i],d,p.won?"Collect your rune":d<22?"F   Sound the alarm":"Optional defense");
   cue(50,msg);return;
  }
 }
 if(raid::phase==raid::Camp){
  if(!raid::holds())cue(50,"Find a weapon on the beach");
  else if(raid::clock_<12)cue(50,"Follow the red beam to the cave",12-raid::clock_);
 }else if(r.guideTime>0){
  auto&c=hollows::site[1];int d=int(len(player.x-c.x,player.z-c.z));
  if(D.hall)cue(50,"Find the stone in the main chamber",r.guideTime);
  else{
   snprintf(msg,sizeof msg,"%s     /     Cave entrance   %d m",d<45?"Enter the cave":"Follow the red beam",d);
   cue(50,msg,r.guideTime);
  }
  int n=armed::mastery;
  if(n<3&&r.rankTime<=0&&raid::milestones[n]>horde::killed){
   int left=raid::milestones[n]-horde::killed;
   snprintf(msg,sizeof msg,"%s in %d %s",perks[n],left,left==1?"kill":"kills");
   cue(78,msg,r.guideTime,true);
  }
 }
}
