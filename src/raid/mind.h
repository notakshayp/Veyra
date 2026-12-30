#pragma once
// They have no eyes. Everything they know of the player is what they heard, and
// where. Left in peace they stand, sway and wander. A sound makes them listen;
// enough of it brings them, to the place it came from.
namespace raid{
using brood::Beast;using brood::Body;using brood::beast;using brood::bodies;using armed::V3;using armed::Q;using armed::any;using armed::size;using armed::unit;
struct Den{float x,z;int kind,n;bool out=false;float wake=0;};static std::vector<Den> dens;static int hunting=0,called=0;static float calm=0;
static void (*wounded)(float,V3)=nullptr;
static V3 me(){return{player.x,feet,player.z};}
static void voice(int kind,V3 p,float gain,float rate=1){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);if(len(x,y)<95)foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
static float pitchOf(const Beast&z){static const float r[]={1.55f,1.15f,.92f,.80f,.62f};return r[bodies[z.body].kind]*(.92f+.16f*((z.luck>>5&255)/255.f));}
static void rouse(Beast&z,V3 at,float k){ // it heard something, there
 if(z.dead||z.piece)return;auto&m=z.mind;m.wake=mn(2.2f,m.wake+k);m.heard=at+V3{any(-1,1),0,any(-1,1)}*(.06f*size(at-z.p));m.since=0;if(m.mood==Beast::Rest&&m.wake>.22f){m.mood=Beast::Listen;m.t=any(2.2f,4.f);z.gapeTo=0;voice(foley::PaleHear,z.p,.42f,pitchOf(z));}
 if(m.wake>=1&&(m.mood==Beast::Rest||m.mood==Beast::Listen)){bool caller=bodies[z.body].kind==brood::Caller;m.mood=caller?Beast::Call:Beast::Hunt;m.t=caller?2.6f:0;voice(caller?foley::PaleCall:foley::PaleHunt,z.p,caller?.95f:.62f,caller?1:pitchOf(z));}}
static void noise(V3 at,float reach,float loud){for(auto&z:beast)if(z.here&&!z.dead){float d=size(z.p-at);if(d<reach)rouse(z,at,loud*(1-d/reach)*(bodies[z.body].kind==brood::Caller?1.3f:1));}
 for(auto&d:dens)if(!d.out&&d.n>0){float r=len(d.x-at.x,d.z-at.z);if(r<reach)d.wake=mn(2,d.wake+loud*(1-r/reach));}}
static int spawn(int kind,float x,float z,float yaw){int b=kind*brood::variants+int(any(0,brood::variants-.01f));int k=brood::add(b,x,z,yaw);if(k>=0){auto&q=beast[k];q.mind=Beast::Mind();q.mind.home=q.p;q.mind.t=any(0,8);}return k;}
static bool free_(float x,float z){return !nearTrunk(x,z,.35f)&&waterAt(x,z)-ground(x,z)<.5f&&slopeAt(x,z)<1.0f;}
static float strengthOf(int k){static const float d[]={5,17,14,20,0};return d[k];}
static void think(Beast&z,float dt){
 auto&m=z.mind;auto&B=bodies[z.body];const int kind=B.kind;const float S=z.tall,top=brood::topSpeed(B.kind);V3 to=me()-z.p;float flat=len(to.x,to.z),d=size(to);m.t-=dt;m.since+=dt;m.cool-=dt;m.wake=mx(0,m.wake-dt*(m.mood==Beast::Hunt?.05f:.14f));float want=0,yaw=z.yaw;bool there=player.x==player.x&&horde::phase!=horde::Fallen;
 if(z.stun>0){brood::go(z,0,z.yaw,dt);z.reach+=(0-z.reach)*(1-exp(-dt*6));return;}
 if(there&&d<1.7f&&m.mood<=Beast::Listen)rouse(z,me(),1.4f); // it felt you
 auto towards=[&](V3 at){V3 h=at-z.p;if(size(at-me())<3&&flat<54){horde::Zed q;q.p=z.p;V3 w=horde::heading(q);h={w.x,0,w.z};}return (float)atan2(h.x,-h.z);};
 switch(m.mood){
 case Beast::Rest:{if(m.t<0){m.roams=!m.roams&&any(0,1)<(kind==brood::Hound||kind==brood::Skitter?.75f:kind==brood::Caller?.0f:.45f);m.t=m.roams?any(4,11):any(3,14);if(m.roams){for(int i=0;i<6;i++){V3 g=m.home+V3{any(-15,15),0,any(-15,15)};if(free_(g.x,g.z)){m.goal=g;break;}}}else m.face=z.yaw+any(-1.2f,1.2f);if(any(0,1)<.30f)voice(foley::PaleBreath,z.p,.30f,pitchOf(z));}
   if(m.roams){V3 g=m.goal-z.p;if(len(g.x,g.z)<1.2f)m.t=mn(m.t,0);want=top*(kind==brood::Skitter?.35f:kind==brood::Walker?.17f:.20f);yaw=atan2(g.x,-g.z);}else yaw=m.face;z.look=z.p+brood::yawQ(z.yaw).turn({(float)sin(z.age*.4f+z.body)*3,-1.2f+B.high*S*.8f,5});z.gapeTo=0;z.crouch+=(0-z.crouch)*(1-exp(-dt*3));break;}
 case Beast::Listen:{z.look=m.heard+V3{0,1,0};V3 h=m.heard-z.p;float turn=armed::man::round_(atan2(h.x,-h.z)-z.yaw);if(absf(turn)>1.0f)yaw=z.yaw+turn;z.crouch+=(.35f-z.crouch)*(1-exp(-dt*7));if(m.t<0){m.mood=Beast::Rest;m.t=any(3,9);m.roams=false;m.face=z.yaw;m.wake*=.5f;}break;}
 case Beast::Hunt:{hunting++;z.crouch+=(0-z.crouch)*(1-exp(-dt*5));bool close_=there&&flat<8.5f&&absf(to.y)<5;V3 at=close_?me():m.heard;V3 h=at-z.p;float r=len(h.x,h.z);z.look=(close_?V3{player.x,eyeHeight,player.z}:at+V3{0,1,0});if(close_)m.since=mn(m.since,4.f),m.heard=me();
   if(m.since>13){m.mood=Beast::Listen;m.t=any(2.5f,5);m.home=z.p;break;}
   if(!close_&&r<2.2f){if(m.t<0){m.t=any(1.2f,2.8f);m.heard=z.p+V3{any(-9,9),0,any(-9,9)};voice(foley::PaleBreath,z.p,.40f,pitchOf(z));}}
   want=top*(kind==brood::Walker?mix(.55f,.95f,(z.luck>>9&255)/255.f):kind==brood::Caller?.5f:mix(.72f,1.f,(z.luck>>9&255)/255.f));yaw=towards(at);float reach_=(kind==brood::Walker?1.45f:kind==brood::Hound?1.35f:kind==brood::Springer?1.15f:.80f)*S+.25f;
   if(kind==brood::Springer&&close_&&flat>3.0f&&flat<8.f&&m.cool<0){m.mood=Beast::Leap;m.t=.34f;m.cool=any(2.4f,4.4f);voice(foley::PaleHunt,z.p,.6f,pitchOf(z)*1.1f);break;}
   if(there&&flat<reach_&&absf(to.y)<1.9f){want=0;yaw=atan2(to.x,-to.z);if(m.cool<0){m.cool=any(.85f,1.35f);m.blow=.30f;}}
   if(m.blow>0){m.blow-=dt;z.reach+=(1-z.reach)*(1-exp(-dt*22));if(m.blow<=0&&there&&flat<reach_+.55f){if(wounded)wounded(strengthOf(kind)*any(.8f,1.2f),z.p+V3{0,1,0});voice(foley::Flesh,z.p,.5f,.8f);}}else z.reach+=((flat<4&&there?.55f:.12f)-z.reach)*(1-exp(-dt*5));
   if(any(0,1)<dt*.16f)voice(any(0,1)<.5f?foley::PaleHunt:foley::PaleBreath,z.p,.42f,pitchOf(z));break;}
 case Beast::Leap:{hunting++;if(m.t>0){z.crouch+=(1-z.crouch)*(1-exp(-dt*22));yaw=atan2(to.x,-to.z);if(m.t-dt<=0){float T=clamp(flat/8.2f,.38f,.85f);m.air={to.x/T,(to.y+.25f)/T+4.9f*T,to.z/T};z.p.y+=.05f;}break;}
   z.crouch=0;m.air.y-=9.8f*dt;z.p=z.p+m.air*dt;z.v={m.air.x,0,m.air.z};z.hop=1;float g=brood::standOn(z.p.x,z.p.z,z.p.y);if(there&&!m.struck&&flat<1.15f&&absf(to.y)<1.6f){m.struck=true;if(wounded)wounded(strengthOf(kind)*1.15f,z.p+V3{0,.8f,0});voice(foley::Flesh,z.p,.6f,.8f);m.air.x*=.2f;m.air.z*=.2f;}
   if(z.p.y<=g&&m.air.y<0){z.p.y=g;z.hop=0;m.struck=false;m.mood=Beast::Hunt;m.t=0;z.set=false;voice(foley::Tumble,z.p,.35f,1.3f);}return;}
 case Beast::Call:{hunting++;z.look=z.p+V3{0,9,0};z.reach+=(1-z.reach)*(1-exp(-dt*4));if(m.t<0){m.t=any(15,21);noise(z.p,150,.8f);called++;static const int who[]={brood::Skitter,brood::Skitter,brood::Skitter,brood::Hound,brood::Springer,brood::Walker};int n=int(any(4,7.9f));for(int i=0,made=0;i<40&&made<n;i++){float a=any(0,TAU),r=any(3,9),x=z.p.x+r*(float)cos(a),q=z.p.z+r*(float)sin(a);if(!free_(x,q))continue;int k=spawn(who[int(any(0,5.99f))],x,q,any(0,TAU));if(k<0)break;made++;auto&b=beast[k];b.mind.rise=1;b.mind.wake=1.6f;b.mind.mood=Beast::Hunt;b.mind.heard=me();for(int s=0;s<7;s++){armed::Bit&d2=armed::bit(0,{x+any(-.3f,.3f),b.p.y+.05f,q+any(-.3f,.3f)},{any(-1,1),any(.5f,2.2f),any(-1,1)},any(.5f,1.1f),any(.08f,.18f));d2.grow=any(.4f,.9f);d2.drag=3;d2.r=.16f;d2.g=.12f;d2.b=.09f;d2.a=.6f;}}voice(foley::PaleCall,z.p,.95f);}
   if(flat<2.2f&&there&&m.cool<0){m.cool=1.4f;if(wounded)wounded(12,z.p+V3{0,1,0});}break;}}
 for(auto&o:beast)if(&o!=&z&&o.here&&!o.dead&&!o.piece){float x=z.p.x-o.p.x,y=z.p.z-o.p.z,q=x*x+y*y,r=.5f*(bodies[z.body].wide+bodies[o.body].wide)*(kind==brood::Skitter?.6f:1);if(q<r*r&&q>1e-5f){q=__builtin_sqrtf(q);float p=(r-q)*mn(1,dt*6);z.p.x+=x/q*p;z.p.z+=y/q*p;}}
 if(const Trunk*t=nearTrunk(z.p.x,z.p.z,.05f)){float x=z.p.x-t->x,y=z.p.z-t->z,q=mx(.01f,len(x,y)),r=t->r+.25f;if(q<r){z.p.x=t->x+x/q*r;z.p.z=t->z+y/q*r;}}
 if(kind==brood::Caller)want*=.0f;brood::go(z,want,yaw,dt);
 if(m.rise>0){m.rise=mx(0,m.rise-dt*.9f);}}
static void step_(Beast&z,float dt){think(z,dt);}
// ---- Where they live ---------------------------------------------------------------
static void people_(float dt){hunting=0;for(auto&d:dens){if(d.n<=0)continue;float r=len(d.x-player.x,d.z-player.z);d.wake=mx(0,d.wake-dt*.03f);
   if(!d.out&&r<165&&(r>55||d.wake>0)){d.out=true;int made=0;for(int t=0;t<60&&made<d.n;t++){float a=any(0,TAU),q=1.5f+any(0,1)*(3+1.4f*d.n),x=d.x+q*(float)cos(a),z=d.z+q*(float)sin(a);if(!free_(x,z))continue;int k=spawn(d.kind,x,z,any(0,TAU));if(k<0)break;made++;beast[k].mind.den=int(&d-dens.data());if(d.wake>.9f)rouse(beast[k],me(),1.5f);}d.n=mx(made,0);}
   else if(d.out&&r>235){int n=0;for(auto&z:beast)if(z.here&&!z.piece&&!z.dead&&z.mind.den==int(&d-dens.data())){n++;z.here=false;brood::alive--;}d.n=n;d.out=false;}}}
static void settle_(V3 camp,V3 heart,RNG&r,int soldiers){ // more people, more of them
 dens.clear();auto in=[&](float a,float b){return a+(b-a)*r.next();};V3 way=heart-camp;float L=len(way.x,way.z);auto roomy=[&](float x,float z,float gap){if(absf(x)>3900||absf(z)>3900||relief(x,z)<1.2f||relief(x,z)>520||slopeAt(x,z)>.62f||waterAt(x,z)>relief(x,z)||inRock(x,z)||len(x-camp.x,z-camp.z)<170||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024]))return false;for(auto&d:dens)if(len(d.x-x,d.z-z)<gap)return false;return true;};
 int want=int(58*(.6f+.4f*soldiers));for(int t=0;t<9000&&(int)dens.size()<want;t++){bool near_way=dens.size()%5<3;float f=in(.08f,1.f),x,z;if(near_way){float s=in(-1,1);s=s*absf(s)*260;x=camp.x+way.x*f-way.z/L*s;z=camp.z+way.z*f+way.x/L*s;}else{x=in(-3300,3300);z=in(-3300,3300);}if(!roomy(x,z,near_way?85:150))continue;
  float k=r.next();Den d{x,z,0,0};if(k<.32f){d.kind=brood::Skitter;d.n=int(in(5,9.9f));}else if(k<.50f){d.kind=brood::Springer;d.n=int(in(1,3.9f));}else if(k<.70f){d.kind=brood::Hound;d.n=int(in(2,4.9f));}else if(k<.92f){d.kind=brood::Walker;d.n=int(in(1,4.9f));}else{d.kind=brood::Caller;d.n=1;}dens.push_back(d);}
 for(int i=0;i<5;i++)for(int t=0;t<60;t++){float a=in(0,TAU),q=in(35,80),x=heart.x+q*(float)cos(a),z=heart.z+q*(float)sin(a);if(inRock(x,z)||slopeAt(x,z)>.8f)continue;dens.push_back({x,z,i==0?brood::Caller:i<3?brood::Walker:brood::Hound,i==0?1:3});break;}}
}
