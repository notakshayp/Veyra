#pragma once
// They cannot see. Everything they know of the player is what they heard, and
// where. Left in peace they stand, sway and wander. A sound makes them listen;
// enough of it brings them, to the place it came from. How they walk, run, climb
// and strike is horde/crowd.h; here is only what they want.
namespace raid{
using horde::Zed;using horde::zed;using horde::most;using armed::V3;using armed::Q;using armed::any;using armed::size;using armed::unit;
struct Den{float x,z;int n;bool caller=false,out=false;float wake=0;};static std::vector<Den> dens;static int hunting=0,called=0;
static bool lives(const Zed&z){return z.s>=horde::Chase&&z.s<=horde::Swipe;}
static V3 me(){return{player.x,feet,player.z};}
static void voice(int kind,V3 p,float gain,float rate=1){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);if(len(x,y)<95)foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
static void rouse(Zed&z,V3 at,float k){ // it heard something, there
 if(!lives(z)||!z.mind.on)return;auto&m=z.mind;m.wake=mn(2.2f,m.wake+k);m.heard=at+V3{any(-1,1),0,any(-1,1)}*(.06f*size(at-z.p));m.since=0;if(m.mood==horde::Rest&&m.wake>.22f){m.mood=horde::Listen;m.t=any(2.2f,4.f);horde::voice(0,z,.8f);}
 if(m.wake>=1&&(m.mood==horde::Rest||m.mood==horde::Listen)){m.mood=m.caller?horde::Call:horde::Hunt;m.t=m.caller?1.7f:0;if(m.caller)voice(foley::PaleCall,z.p,.95f);else horde::voice(1,z,1);}}
static void noise(V3 at,float reach,float loud){for(auto&z:zed)if(lives(z)){float d=size(z.p-at);if(d<reach)rouse(z,at,loud*(1-d/reach));}
 for(auto&d:dens)if(!d.out&&d.n>0){float r=len(d.x-at.x,d.z-at.z);if(r<reach)d.wake=mn(2,d.wake+loud*(1-r/reach));}}
static bool free_(float x,float z){return !nearTrunk(x,z,.35f)&&waterAt(x,z)-ground(x,z)<.5f&&slopeAt(x,z)<1.0f;}
static Zed* spawn(float x,float z,bool caller=false){ // most shamble, some run
 float q=any(0,1);int k=horde::add(x,z,mix(1.5f,4.7f,q*q));if(k<0)return nullptr;auto&b=zed[k];b.mind=horde::Mind();b.mind.on=true;b.mind.sees=false;b.mind.caller=caller;b.mind.home=b.mind.goal=b.p;b.mind.t=any(0,8);b.yaw=b.mind.face=any(0,TAU);b.away=len(x-player.x,z-player.z);horde::pose(b,0);return &b;}
static void think(Zed&z,float dt){
 auto&m=z.mind;const float S=z.tall;V3 to=me()-z.p;float flat=len(to.x,to.z),d=size(to);m.t-=dt;m.since+=dt;m.wake=mx(0,m.wake-dt*(m.mood==horde::Hunt?.05f:.14f));if(m.rise>0)m.rise=mx(0,m.rise-dt*.9f);bool there=raidLives();
 if(there&&d<1.7f&&m.mood<=horde::Listen)rouse(z,me(),1.4f); // it felt you
 V3 ahead=armed::man::yawQ(z.yaw).turn({(float)sin(z.age*.4f+z.crook*9)*3,-.5f,5});
 switch(m.mood){
 case horde::Rest:m.sees=false;if(m.t<0){m.roams=!m.roams&&any(0,1)<.6f;m.t=m.roams?any(5,14):any(3,13);if(m.roams){for(int i=0;i<6;i++){V3 g=m.home+V3{any(-16,16),0,any(-16,16)};if(free_(g.x,g.z)){m.goal=g;break;}}}else m.face=z.yaw+any(-1.4f,1.4f);}
   m.want=0;if(m.roams){V3 g=m.goal-z.p;if(len(g.x,g.z)<1.2f)m.t=mn(m.t,0);m.want=.55f+.45f*(z.crook+.5f);}m.look=z.p+V3{0,1.45f*S,0}+ahead;break;
 case horde::Listen:{m.sees=false;m.want=0;m.goal=z.p;V3 h=m.heard-z.p;m.face=atan2(h.x,-h.z);m.look=m.heard+V3{0,1.2f,0};if(m.t<0){m.mood=horde::Rest;m.t=any(3,9);m.roams=false;m.wake*=.5f;}break;}
 case horde::Hunt:{hunting++;bool close_=there&&flat<13&&absf(to.y)<6;m.sees=close_||(there&&m.since<2.5f&&flat<60);if(close_)m.since=mn(m.since,4.f),m.heard=me();m.want=z.pace;m.goal=m.heard;m.look=m.heard+V3{0,1.4f,0};V3 h=m.heard-z.p;
   if(m.since>14){m.mood=horde::Listen;m.t=any(2.5f,5);m.home=z.p;break;}if(!m.sees&&len(h.x,h.z)<2.2f&&m.t<0){m.t=any(1.2f,2.8f);m.heard=z.p+V3{any(-9,9),0,any(-9,9)};horde::voice(0,z,1);}break;}
 case horde::Call:hunting++;m.sees=false;m.want=0;m.goal=z.p;m.face=atan2(to.x,-to.z);m.look=z.p+V3{0,9,0}+ahead*.3f;if(m.t<0){m.mood=horde::Hunt;m.caller=false;called++;noise(z.p,150,.9f);int n=int(any(3,6.9f));for(int i=0,made=0;i<40&&made<n;i++){float a=any(0,TAU),r=any(3,9),x=z.p.x+r*(float)cos(a),q=z.p.z+r*(float)sin(a);if(!free_(x,q))continue;Zed*b=spawn(x,q);if(!b)break;made++;b->mind.rise=1;b->mind.wake=1.6f;b->mind.mood=horde::Hunt;b->mind.heard=me();b->mind.since=0;for(int s=0;s<7;s++){armed::Bit&e=armed::bit(0,{x+any(-.3f,.3f),b->p.y+.05f,q+any(-.3f,.3f)},{any(-1,1),any(.5f,2.2f),any(-1,1)},any(.5f,1.1f),any(.08f,.18f));e.grow=any(.4f,.9f);e.drag=3;e.r=.16f;e.g=.12f;e.b=.09f;e.a=.6f;}}}break;}}
// ---- Where they are ------------------------------------------------------------------
static void people_(float dt){hunting=0;for(auto&z:zed)if(lives(z)&&z.mind.on)think(z,dt);for(auto&d:dens){if(d.n<=0)continue;float r=len(d.x-player.x,d.z-player.z);d.wake=mx(0,d.wake-dt*.03f);
   if(!d.out&&r<205&&(r>58||d.wake>0)){d.out=true;int made=0;for(int t=0;t<60&&made<d.n;t++){float a=any(0,TAU),q=1.5f+any(0,1)*(3+1.4f*d.n),x=d.x+q*(float)cos(a),z=d.z+q*(float)sin(a);if(!free_(x,z))continue;Zed*k=spawn(x,z,d.caller&&!made);if(!k)break;made++;k->mind.den=int(&d-dens.data());if(d.wake>.9f)rouse(*k,me(),1.5f);}d.n=made;}
   else if(d.out&&r>250){int n=0;for(auto&z:zed)if(lives(z)&&z.mind.den==int(&d-dens.data())){n++;z.s=horde::Gone;}d.n=n;d.out=false;}}}
static void settle_(V3 camp,V3 heart,RNG&r,int soldiers){ // more people, more of them
 dens.clear();auto in=[&](float a,float b){return a+(b-a)*r.next();};V3 way=heart-camp;float L=len(way.x,way.z);auto roomy=[&](float x,float z,float gap){if(absf(x)>3900||absf(z)>3900||relief(x,z)<1.2f||relief(x,z)>520||slopeAt(x,z)>.62f||waterAt(x,z)>relief(x,z)||inRock(x,z)||len(x-camp.x,z-camp.z)<95||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024]))return false;for(auto&d:dens)if(len(d.x-x,d.z-z)<gap)return false;return true;};
 int want=int(330*(.6f+.4f*soldiers));for(int t=0;t<60000&&(int)dens.size()<want;t++){bool near_way=dens.size()%8==0;float f=in(.08f,1.f),x,z;if(near_way){float s=in(-1,1);s=s*absf(s)*260;x=camp.x+way.x*f-way.z/L*s;z=camp.z+way.z*f+way.x/L*s;}else{x=in(-3850,3850);z=in(-3850,3850);}if(!roomy(x,z,near_way?80:105))continue;
  float k=r.next();dens.push_back({x,z,int(in(2,8.9f))+(k>.62f&&k<.74f?7:0),k>.84f});}
 for(int i=0;i<5;i++)for(int t=0;t<60;t++){float a=in(0,TAU),q=in(35,80),x=heart.x+q*(float)cos(a),z=heart.z+q*(float)sin(a);if(inRock(x,z)||slopeAt(x,z)>.8f)continue;dens.push_back({x,z,5,i==0});break;}}
}
