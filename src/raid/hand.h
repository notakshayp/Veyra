#pragma once
// What the island shows. When the squad has done enough, everything stops, the
// world swims, and three marks burn in the air. Nobody moves until every one of
// them has taken a mark. The host decides what is shown and when it is over;
// here is only how it is met: a look to choose, a click or a number to take.
namespace raid {
struct Hand{
 unsigned serial=0;float t=0,in=0,lean=0,soak=9,dusk=0;int sent=-1,focus=0,seen=0;
 // What was just taken, kept while the others burn out.
 int taken=-1,rank=0,from=0;unsigned char others[3]{};int count=0;
 bool ready()const{return in>.72f&&t>.55f&&sent<0;}
};
static Hand hand;
static float still=0;         // 0: the world runs. 1: it has stopped
static float waitedFor=0;     // how long the slowest of a squad has been waited for
static bool holding(){return gifts::holding()&&raidLives();}
static bool visionOpen(){return still>.02f;}
static float flowing(){float k=1-still;return k<.03f?0:k*k*(3-2*k);}
static void handTaken(int option,int rank_,const unsigned char* offer,int n,int at){
 hand.taken=option;hand.rank=rank_;hand.from=at;hand.soak=0;hand.count=n;for(int i=0;i<3;i++)hand.others[i]=i<n?offer[i]:gifts::none;
 hand.sent=-1;hand.in=0;++hand.seen;foley::send(foley::Hollow_,.70f,.72f,0,.3f);foley::send(foley::RubyHit,.34f,.55f,0,.3f);
}
static bool take(int n){
 auto& b=gifts::self();auto& h=hand;if(!b.pending||!h.ready()||n<0||n>=b.offered())return false;
 if(gifts::client){h.sent=n;return true;} // the squad layer carries it to the host
 unsigned char offer[3];memcpy(offer,b.option,3);int count=b.offered(),o=offer[n];
 if(b.choose(b.serial,n))handTaken(o,o<gifts::Count?b.rank(o):0,offer,count,n);
 return true;
}
static void visionLook(float dx){if(hand.ready())hand.lean=clamp(hand.lean+dx*.0052f,-1.f,1.f);}
static bool choosing(){return holding()&&still>.3f&&gifts::self().pending;} // a pointer is wanted
static void pointAt(int i){int n=gifts::self().offered();if(i>=0&&i<n&&hand.sent<0){hand.focus=i;hand.lean=(i+.5f)*2/n-1;}}
static bool visionClick(){if(still<.5f)return visionOpen();take(hand.focus);return true;}
static void visionTick(float dt){
 auto& b=gifts::self();auto& h=hand;bool on_=holding();
 if(on_&&still<=0){waitedFor=0;foley::send(foley::Suck,.62f,.55f,0,.4f);foley::send(foley::Hollow_,.52f,.50f,0,-.6f,foley::Guns,3,.30f);armed::wantFire=armed::wantAim=armed::pulled=false;horde::sting=0;
  // The stone speaks first, once in a while.
  if(phase!=Heart&&!talking()&&h.seen%2==0)for(int k=Reactions;k<Ask1;k++)if(lines[k].who=='X'&&!said[k]){say(k);break;}}
 float was=still;still=clamp(still+(on_?dt/.60f:-dt/.50f));if(lowMotion&&on_&&still>.3f)still=mx(still,.98f);
 if(was>0&&still<=0&&on){director.immunity=mx(director.immunity,1.6f);if(!gifts::client)for(auto& q:gifts::party)if(q.active)q.grace=mx(q.grace,1.4f);foley::send(foley::Surge_,.40f,.8f,0,.4f);}
 h.soak+=dt;h.dusk+=dt;
 if(!b.pending||!on_){h.in=mx(0,h.in-dt*3);h.t=0;h.sent=-1;}
 else{
  if(h.serial!=b.serial){h.serial=b.serial;h.t=h.in=h.lean=0;h.sent=-1;h.focus=b.offered()/2;}
  if(still>.55f){h.t+=dt;h.in=clamp(h.in+dt/(lowMotion?.2f:1.15f));}
  int n=b.offered();h.focus=n<2?0:int(clamp((h.lean*.5f+.5f)*n,0,n-.01f));
 }
 if(on_)waitedFor+=dt;
 // One absent friend must not hold the others for ever.
 if(on_&&!gifts::client&&gifts::members()>1&&waitedFor>45)for(auto& q:gifts::party)if(q.active&&q.pending)q.choose(q.serial,0);
}
// True when the press was meant for the marks.
static bool handKey(int key){
 if(menu||(!visionOpen()&&!holding()))return false;auto& h=hand;int n=gifts::self().offered();
 if(key>='1'&&key<='3'){take(key-'1');return true;}
 if(key==37||key=='A'){h.lean=clamp((h.focus-1+.5f)*2/mx(1,n)-1,-1.f,1.f);return true;}
 if(key==39||key=='D'){h.lean=clamp((h.focus+1+.5f)*2/mx(1,n)-1,-1.f,1.f);return true;}
 if(key==13||key==32||key=='E'){take(h.focus);return true;}
 return key!=27&&key!='V';
}
}
