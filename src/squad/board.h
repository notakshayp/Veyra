#pragma once
// Included by ui.h after the normal in-game type and glass helpers.
static void drawSquadBoard(const squad::Scoreboard& board,int me){
 const int count=__builtin_popcount(board.mask&15u);
 if(!count)return;
 const float w=680,h=120+count*50.f,x=(ux-w)*.5f,y=(uy-h)*.37f;
 const float left=x+28,right=x+w-28;
 const float kills=right-216,damage=right-94;
 const Color dim={.72f,.77f,.70f,1},line=fade(cream,.15f);
 veilA=1;shiftX=shiftY=0;
 glass(x,y,w,h,14);
 box(x,y,w,h,14,{.027f,.048f,.042f,.77f},line,.8f);
 type(left,y+41,"Squad",32,cream,serif(-.2f));
 char buf[40];
 snprintf(buf,sizeof buf,"%d / 4   CONNECTED",count);
 type(right,y+37,buf,12,accent,sans(1,1.1f));
 rule(left,y+57,right,y+57,.55f,line);
 auto header=[&](float at,const char* text,float align){
  type(at,y+82,text,11.5f,dim,sans(align,1.4f));
 };
 header(left, "PLAYER",0);header(kills,"KILLS",1);header(damage,"DAMAGE",1);header(right,"PING",1);
 int row=0;
 for(int i=0;i<4;i++)if(board.present(i)){
  const auto& r=board.rows[i];
  float top=y+95+50*row++;
  bool mine=i==me;
  if(mine){
   box(x+14,top,w-28,46,6,fade(accent,.13f));
   box(x+14,top+8,3,30,1.5f,accent);
  }
  float baseline=top+29;
  snprintf(buf,sizeof buf,"%02d",i+1);
  type(left,baseline-1,buf,12,mine?accent:dim,sans(0,.55f));
  const char* name=board.label(i);
  float size=mn(19.f,19.f*201.f/mx(1.f,measure(name,19)));
  type(left+33,baseline,name,size,mine?accent:cream);
  const char* badge=i==0?(mine?"HOST · YOU":"HOST"):mine?"YOU":squad::radio.speakers[i].muted?"MUTED":"";
  type(left+316,baseline-2,badge,10.5f,mine?accent:dim,sans(1,.8f));
  auto number=[&](float at,uint32_t n){
   snprintf(buf,sizeof buf,"%u",n);
   type(at,baseline,buf,18,cream,sans(1));
  };
  number(kills,r.kills);number(damage,r.damage);
  if(i&&!r.ping)snprintf(buf,sizeof buf,"–");
  else snprintf(buf,sizeof buf,"%u ms",unsigned(r.ping));
  type(right,baseline-1,buf,15,r.ping>150?Color{1,.68f,.46f,1}:dim,sans(1));
 }
}
