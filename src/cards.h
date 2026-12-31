#pragma once
// The marks the island shows, and the list of what has been taken. Their state
// lives in raid/hand.h; this only draws it.
static const char* lockWords(int option,const gifts::Deck& d){
 using namespace gifts;if(option>=Count)return "Your one fusion";if(d.has(option))return nullptr;
 switch(cards[option].group){case Elemental:return "Locks other elements";case Path:return "Locks other shot paths";case Armor:return "Locks other armour";case Specialty:return "Locks other footwork";case Power:return "Your one major power";
  case Response:return option==Breakwater||option==Hellgate?"Locks most empty calls":"Locks other empty calls";default:return d.distinct()==maxCards-1?"Your last new mark":nullptr;}
}
// White, green, blue, violet, and the red of the storm for what is joined.
static const Color tierInk[]={{.86f,.84f,.78f,1},{.36f,.80f,.46f,1},{.30f,.56f,1.f,1},{.66f,.30f,.98f,1},{1.f,.16f,.07f,1}};
static void capitals(char* to,size_t n,const char* s){size_t i=0;for(;s[i]&&i+1<n;i++)to[i]=s[i]>='a'&&s[i]<='z'?char(s[i]-32):s[i];to[i]=0;}
static Type gothic(float align=.5f){Type t;t.face=2;t.align=align;return t;}
// Words cut in capitals, two lines if they must.
static void carved(const char* s,float x,float y,float size,float wide,Color c,float ink){
 char a[96];capitals(a,sizeof a,s);Type t=serif(size*.085f,.5f);t.halo=9;t.around={0,0,0,.80f*ink};c.a*=ink;
 if(measure(a,size,1,t.track)<=wide){type(x,y,a,size,c,t);return;}
 int best=-1;float score=1e9f;for(int i=0;a[i];i++)if(a[i]==' '){a[i]=0;float l=measure(a,size,1,t.track),r=measure(a+i+1,size,1,t.track);a[i]=' ';if(mx(l,r)<score){score=mx(l,r);best=i;}}
 if(best<0){type(x,y,a,size,c,t);return;}a[best]=0;size*=mn(1,wide/mx(1,score));type(x,y,a,size,c,t);type(x,y+size*1.55f,a+best+1,size,c,t);
}
static void drawMark(int option,int rank_,int tier,float x,float y,float size,float come,float look,float gone){
 using namespace gifts;bool f=option>=Count;Color ink=tierInk[tier];float breath=raid::lowMotion?0:sinf(elapsed*.83f+x*.01f),drift=raid::lowMotion?0:sinf(elapsed*.47f+x*.02f);
 float s=size*1.34f*(1+.07f*look+.012f*breath);x+=drift*size*.018f;float cy=y+breath*size*.014f;
 auto& m=put(13,x-s*.5f,cy-s*.5f,s,s,{ink.r,ink.g,ink.b,1});m.p=float(option+1);m.q=come;m.r=fmodf(elapsed,600);m.a=look;m.b=gone;
 float words=sm(.45f,1,come)*(1-sm(0,.5f,gone))*(.58f+.42f*look);if(words<.01f)return;
 char name[48];if(f)snprintf(name,sizeof name,"%s",pairs[option-Count].name);else snprintf(name,sizeof name,"%s %s",cards[option].name,rank_>1?numerals[rank_]:"");
 Type t=gothic();t.halo=10;t.around={0,0,0,.85f*words};float big=mn(size*.158f,size*1.02f/mx(.1f,measure(name,1,2)));
 type(x,y+size*.66f,name,big,{mix(ink.r,1,.45f),mix(ink.g,1,.45f),mix(ink.b,1,.45f),words},t);
 carved(f?pairs[option-Count].hint:cards[option].hint[std::max(1,rank_)-1],x,y+size*.80f,size*.054f,size*1.02f,{.90f,.88f,.84f,1},words);
}
static void spread_(float&size,float&gap,float&y){size=mn(uy*.40f,ux*.235f);gap=mn(size*1.30f,(ux-size*1.2f)*.5f);y=uy*.43f;}
// Which mark the pointer is on, its name and words included. -1: none.
static int markAt(float px,float py){int n=gifts::self().offered();float s,g,y;spread_(s,g,y);if(py<y-s*.66f||py>y+s*1.02f)return -1;for(int i=0;i<n;i++)if(absf(px-ux*.5f-(i-(n-1)*.5f)*g)<mn(s*.62f,g*.5f))return i;return -1;}
static void drawCards(){
 using namespace gifts;auto& b=self();auto& h=raid::hand;veilA=1;
 if(down()&&!raid::visionOpen()){static const char* helper=nullptr;helper=nullptr;
#ifdef VEYRA_SQUAD
  static squad::Scoreboard who;who=squad::standings(squad::seconds());for(int i=0;i<4;i++)if(i!=local&&party[i].active&&party[i].hp>0&&size(party[i].at-b.at)<2.6f)helper=who.label(i);
#endif
  char line[80];int s_=int(ceilf(mx(0,b.down)*(helper?.25f:1)));if(helper)snprintf(line,sizeof line,"%s is getting you up   %d",helper,mx(1,s_));else snprintf(line,sizeof line,"You are down   %d s",mx(1,s_));
  type(ux*.5f,uy*.62f,line,19,cream,sans(.5f));if(!helper)type(ux*.5f,uy*.62f+24,"A friend beside you gets you up sooner",14,soft,sans(.5f));return;}
#ifdef VEYRA_SQUAD
 if(!raid::visionOpen())for(int i=0;i<4;i++)if(i!=local&&party[i].active&&party[i].hp<=0&&party[i].down>0&&size(party[i].at-raid::me())<14){
  static squad::Scoreboard who;who=squad::standings(squad::seconds());char line[80];bool near_=size(party[i].at-raid::me())<2.6f;snprintf(line,sizeof line,near_?"Getting %s up":"%s is down. Stand beside them",who.label(i));type(ux*.5f,uy*.70f,line,16,near_?accent:cream,sans(.5f));break;}
#endif
 bool leaving=h.soak<1.1f&&h.taken>=0;if(!raid::visionOpen()&&!leaving)return;
 float size,gap,y;spread_(size,gap,y);
 auto at=[&](int i,int n){return ux*.5f+(i-(n-1)*.5f)*gap;};
 static float glow_[3];
 if(leaving&&!b.pending){for(int i=0;i<h.count;i++){if(h.others[i]==none)continue;bool mine=i==h.from,f=h.others[i]>=Count;float gone=mine?sm(.45f,1.1f,h.soak):sm(0,.45f,h.soak);
   int r=f?0:mine?h.rank:std::min(3,b.rank(h.others[i])+1);drawMark(h.others[i],r,f?int(Fused):std::min(int(Dread),int(cards[h.others[i]].gate)+r-1),at(i,h.count),y-(mine?h.soak*size*.05f:0),size*(mine?1+.12f*sm(0,.6f,h.soak):1),1,mine?1.f:0.f,gone);}}
 else if(b.pending&&h.in>.01f){int n=b.offered();
  for(int i=0;i<n;i++){int o=b.option[i];float want=h.sent>=0?float(h.sent==i):float(h.focus==i);glow_[i]+=(want-glow_[i])*(uiInstant?1:1-expf(-opticalDT*9));
   drawMark(o,o<Count?b.rank(o)+1:0,b.tierOf(o),at(i,n),y,size,clamp(h.in*1.5f-i*.17f),glow_[i],0);}
  if(h.seen<2&&h.t>1.6f){float a=sm(1.6f,2.6f,h.t);Type t=serif(1.6f,.5f);t.halo=7;t.around={0,0,0,.8f*a};type(ux*.5f,uy*.925f,"POINT TO ONE. TAKE IT.",12.5f,{.86f,.82f,.76f,.8f*a},t);}
 }else if(raid::holding()&&!b.pending&&raid::still>.6f){Type t=serif(1.6f,.5f);t.halo=7;t.around={0,0,0,.8f};type(ux*.5f,uy*.62f,"THE OTHERS ARE STILL SEEING",12.5f,{.86f,.82f,.76f,.75f},t);}
}
// On request only: what you carry, what it shut, and what it could become.
static void drawBuild(){
 using namespace gifts;auto& b=self();veilA=menuE.at();shiftX=0;shiftY=0;float W=mn(420,ux-menuX-menuW-70),X=ux-W-34;if(W<250)return;
 int rows=b.distinct()+(b.fusion!=none);float H=112+mx(1,rows)*44+58;H=mn(H,uy-40);float Y=(uy-H)*.5f;glass(X,Y,W,H,18);
 type(X+27,Y+50,"What you carry",32,cream,gothic(0));char a[96];snprintf(a,sizeof a,"%d of %d choices made",b.level,maxPicks);type(X+27,Y+74,a,13.5f,soft);
 float y=Y+112;if(!rows)type(X+27,y,"Nothing yet. The island has not noticed you.",14,soft);
 for(int k=0;k<Count;k++)if(b.has(k)){snprintf(a,sizeof a,"%s %s",cards[k].name,numerals[b.rank(k)]);type(X+27,y,a,17,cream,serif());type(X+27,y+18,cards[k].hint[b.rank(k)-1],13,soft);
  const char* g=lockWords(k,Deck());if(cards[k].group!=Free&&g)type(X+W-27,y,g,12,soft,sans(1));int p=b.partner(k);if(p>=0){for(auto& q:pairs)if((q.a==k&&q.b==p)){snprintf(a,sizeof a,"With %s: %s",cards[p].name,q.name);type(X+W-27,y+18,a,12,accent,sans(1));}}y+=44;}
 if(b.fusion!=none){type(X+27,y,pairs[b.fusion].name,17,accent,serif());type(X+27,y+18,pairs[b.fusion].hint,13,soft);y+=44;}
 int left=maxCards-b.distinct();if(left)snprintf(a,sizeof a,"Room for %d more",left);else snprintf(a,sizeof a,"No room for another");type(X+27,Y+H-26,a,13,soft);
}
