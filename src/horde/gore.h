#pragma once
// What a round does besides killing. A joint that has taken enough lets go, and
// what hung from it flies off. Blood leaves along the shot, falls, and stays: on
// the ground, on the one who was hit and on whoever stood in the way.
#include "fall.h"
namespace horde{
using armed::Bit;using armed::bit;
static V3 inside_(const Zed&z,int b,V3 world){return z.b[b].q.back().turn(world-z.b[b].p)*(1/z.tall)+z.J[b];}
static void stain(Zed&z,int b,V3 world,float r){int k=z.stains<4?z.stains++:int(dice.next()*3.99f);z.stain[k]={inside_(z,b,world),r};}
static void drop_(V3 p,V3 v,float s){Bit&b=bit(1,p,v,any(.9f,1.9f),s);b.fall=9.8f;b.drag=.35f;b.length=clamp(size(v)*.016f,.012f,.085f);b.r=.115f;b.g=.0045f;b.b=.0035f;b.a=.96f;b.fluid=b.leavesMark=true;}
// A bounded trail of small stains. Reuse old entries during long fights.
struct Pool{V3 p,n;float size,most,turn,age=0;};static std::vector<Pool> pools;static size_t dropAt=0;
static void splat(V3 p,V3 n,float s,float most_=0){
 if(!goreLevel)return;
 Pool q{p,n,s,mx(s,most_),any(0,6.28f)};
 constexpr size_t cap=1280;
 if(pools.size()<cap){pools.push_back(q);dropAt=0;}
 else pools[dropAt++%cap]=q;
}
static void soaked(std::vector<float>&fx){if(!goreLevel)return;static std::vector<std::pair<float,int>> near__;near__.clear();for(size_t i=0;i<pools.size();i++){auto&q=pools[i];float d=len(q.p.x-player.x,q.p.z-player.z);if(q.age<90&&d<45&&q.size*340>d)near__.push_back({d/(.35f+q.size),(int)i});}size_t n=near__.size()<220?near__.size():220;std::partial_sort(near__.begin(),near__.begin()+n,near__.end());
 for(size_t i=n;i-->0;){auto&q=pools[near__[i].second];for(float v:{q.p.x,q.p.y,q.p.z,q.size,q.n.x,q.n.y,q.n.z,5.f,mix(.126f,.036f,sm(0,45,q.age)),.0065f,.0045f,.93f*(1-sm(40,90,q.age)),q.turn,0.f,sm(0,60,q.age),0.f})fx.push_back(v);}}
static V3 leaning(V3 p){float e=.15f;return unit({ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)});}
static void onGround(V3 p,float s,float most_=0){p.y=floorOf(p.x,p.z,p.y);if(waterAt(p.x,p.z)<=p.y)splat(p,leaning(p),s,most_);}
static void spray(V3 p,V3 d,float much,int not_){ // out along the shot, some of it back
 if(!goreLevel)return;
 much*=goreLevel==1?.24f:1.f;
 {V3 e_=armed::eyeAt();float near_=1-sm(1.2f,goreLevel>=3?5.6f:3.8f,size(p-e_));if(near_>0){armed::stained=mn(1,armed::stained+much*.34f*near_);
   float faces=dot(unit(p-e_),V3{(float)sin(player.yaw),0,-(float)cos(player.yaw)});if(faces>.1f&&near_>.18f){if(cam::blood<.02f)cam::seed=fl(any(1,90));cam::blood=mn(.58f,cam::blood+much*.075f*near_*(.4f+.6f*faces));}
   // Close to, some of it comes back at whoever fired.
   if(goreLevel>=3)for(int i=0,n=int(12*near_*much);i<n;i++)drop_(p,unit(e_-p+V3{any(-.7f,.7f),any(-.5f,.7f),any(-.7f,.7f)})*any(2.2f,6.5f)+V3{0,any(.2f,1.4f),0},any(.0020f,.0062f));}}
 if(waterAt(p.x,p.z)>p.y)much*=.33f;
 V3 x=unit(cross(absf(d.y)<.9f?V3{0,1,0}:V3{1,0,0},d)),y=cross(d,x);int n=int((player.quality==0?14:24)*much);for(int i=0;i<n;i++){float a=any(0,6.28f),w=any(0,1);w=w*w*.75f;bool back_=i%5==4;V3 v=(d*(back_?-.45f:1)+x*(w*(float)cos(a))+y*(w*(float)sin(a)))*(any(1.5f,back_?3.5f:9.5f)*(.7f+.3f*much))+V3{0,any(0,1.8f),0};drop_(p,v,any(.0022f,.0068f)*(.8f+.35f*much));
  if(i%7==3){Bit&tail=armed::bits.back();tail.length*=1.35f;tail.size*=1.20f;tail.drag=.95f;}
 }
 for(int i=0;i<int(3+3*much);i++){Bit&b=bit(0,p+d*any(0,.12f),d*any(.5f,3.2f)*much+V3{any(-.6f,.6f),any(-.2f,.7f),any(-.6f,.6f)},any(.25f,.60f),any(.03f,.07f)*much);b.fluid=true;b.size*=1.20f;b.grow=any(.36f,.83f);b.drag=4.4f;b.fall=2.7f;b.r=.135f;b.g=.009f;b.b=.006f;b.a=any(.37f,.62f);b.spin=any(-2,2);}
 for(int i=0;i<int(3*much);i++){Bit&b=bit(2,p,d*any(1,5)+V3{any(-1.2f,1.2f),any(.3f,2.2f),any(-1.2f,1.2f)},any(.6f,1.1f),any(.003f,.009f));b.fall=9.8f;b.spin=any(-9,9);b.r=.050f;b.g=.007f;b.b=.006f;b.a=1;} // clots: small, nearly black
 for(int k=0;k<most;k++){Zed&z=zed[k];if(z.s==Gone||z.s==Piece||k==not_)continue;V3 to=z.b[Chest].p-p;float l=size(to);if(l>3.6f)continue;int tries=int((l<1.4f?4:2)*mn(1.6f,much)+.5f);for(int i=0;i<tries;i++){V3 way=i&1?unit(unit(to)+V3{any(-.45f,.45f),any(-.45f,.55f),any(-.45f,.45f)}):unit(d+x*any(-.6f,.6f)+y*any(-.6f,.6f));if(dot(way,d)<-.25f&&l>.9f)continue;Hit h;if(through(z,p,way,3.6f,h)&&h.far>.02f)stain(z,h.bone,h.at,any(.08f,.17f)*(1.25f-.24f*h.far)*(.7f+.4f*much));}}} // whoever is within reach of it wears it
static void sound_(int kind,V3 p,float gain,float rate){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
// ---- What comes off ----
static void loose_(const Zed&z,int c,int e,V3 v,V3 turn){int k=-1;for(int i=0;i<most;i++)if(zed[i].s==Gone){k=i;break;}if(k<0)return;Zed&q=zed[k];q=z;q.s=Piece;q.keepA=c;q.keepB=e;{int n=1;Cut_ keep_[3]={};for(int i=0;i<z.cuts&&n<3;i++)if(z.cut[i].from>c&&z.cut[i].to<=e)keep_[n++]=z.cut[i];q.cuts=n>1?n:0;for(int i=0;i<3;i++)q.cut[i]=keep_[i];}q.v=v;q.turning=turn;q.rest=0;q.fresh=true;q.fall=-1;q.pump=0;q.lift=1;q.p=z.b[c].p;q.mind.den=-1;}
static void sever(Zed&z,int c,V3 d,float force){
 int e=c<=LHand?LHand+1:c<=RHand?RHand+1:c<=LToe?LToe+1:RToe+1;if(c==Head)e=c+1;if(goreLevel<2||lost(z,c)||z.cuts>=3)return;V3 at_=z.b[c].p;sound_(foley::Rip,at_,.62f,any(.85f,1.15f));if(c!=Head)loose_(z,c,e,d*(force*any(.7f,1.3f))+V3{any(-.8f,.8f),any(1.2f,3.2f),any(-.8f,.8f)}+z.v*.6f,V3{any(-1,1),any(-1,1),any(-1,1)}*any(5,13));
 z.cut[z.cuts++]={c,e};z.pump=c==Head?3.4f:mx(z.pump,2.6f);z.pumpAt=c;spray(at_,unit(d+V3{0,.35f,0}),1.3f,int(&z-zed));
 if(goreLevel>=3&&c!=Head){ // what the joint was made of
  for(int i=0;i<11;i++){Bit&q=bit(2,at_,d*any(.4f,4.2f)+V3{any(-2.f,2.f),any(.6f,3.6f),any(-2.f,2.f)}+z.v*.5f,any(.9f,1.9f),any(.007f,.022f));q.fall=9.8f;q.spin=any(-10,10);bool bone_=i%4==0;q.r=bone_?.36f:.105f;q.g=bone_?.28f:.009f;q.b=bone_?.20f:.008f;q.a=1;}
  armed::plume_(at_,unit(d+V3{any(-.4f,.4f),any(.1f,.7f),any(-.4f,.4f)}),any(.18f,.32f),any(.16f,.24f),{.055f,.005f,.004f},.72f);onGround(at_,.10f,any(.22f,.42f));}}
static void burst(Zed&z,V3 d){if(goreLevel<2||lost(z,Head)||dice.next()>(goreLevel<3?armed::now==3?.38f:0.f:armed::now==3?z.away<9?.90f:.55f:armed::now==2?.45f:armed::now==1?.12f:armed::now==4?.18f:.32f))return;V3 at_=headTop(z);sever(z,Head,d,0);spray(at_,d,2.2f,int(&z-zed));spray(at_,unit(V3{any(-.5f,.5f),1,any(-.5f,.5f)}),1.1f,int(&z-zed));
 for(int i=0;i<16;i++){Bit&b=bit(2,at_,d*any(.5f,5)+V3{any(-3,3),any(.5f,4.5f),any(-3,3)},any(1,2.2f),any(.010f,.028f));b.fall=9.8f;b.spin=any(-11,11);bool bone_=i%3==0;b.r=bone_?.42f:.13f;b.g=bone_?.33f:.010f;b.b=bone_?.24f:.010f;b.a=1;}}
static bool limbJoint(int c){
 return c==LUp||c==LFore||c==RUp||c==RFore||c==LThigh||c==LCalf||c==RThigh||c==RCalf;
}
static void hurt_(Zed&z,int b,V3 at_,V3 d,float left,float scale){
 if(!goreLevel)return;
 stain(z,b,at_,any(.053f,.112f));spray(at_,d,(b==Head?1.4f:1.f)*(.70f+.25f*left),int(&z-zed));
 int c=b==LHand?LFore:b==RHand?RFore:b;
 bool leg=c==LThigh||c==LCalf||c==RThigh||c==RCalf;
 if(goreLevel<2||z.cuts>=3||lost(z,c)||!limbJoint(c))return;
 // A second hit across the same joint counts, but never across the body.
 int other=(c==LUp||c==RUp||c==LThigh||c==RThigh)?c+1:c-1;
 float impulse=armed::harmNow*left*mn(2.4f,scale);
 z.worn[c]+=impulse*any(.90f,1.12f);
 float limit=(leg?86.f:68.f)*(goreLevel==3?1.f:1.55f)*(z.body==Brute?1.65f:z.body==Stout?1.22f:1.f);
 if(z.worn[c]+.65f*z.worn[other]<limit)return;
 sever(z,c,d,any(1.5f,3.2f)*left*mn(1.5f,scale));
 // Taking a leg used to restore a wounded attacker to at least 70 HP.
 if(leg&&z.s>=Chase&&z.s<=Swipe&&z.crawl<=0){z.crawl=1;z.crawlFor=0;z.pump=3;z.s=Chase;z.limp=0;}
}
// What enough rounds, or one shotgun close by, do to a trunk: it parts at the
// waist, and the upper half goes where the shot sent it.
static void ruin(Zed&z,int b,V3 at_,V3 d,float left){
 if(goreLevel<3||b>=LThigh||b==Head||lost(z,Chest)||z.s==Piece)return;
 bool trunk=b<=Chest||b==LClav||b==RClav;if(!trunk)return;
 z.torn+=armed::harmNow*left*(armed::now==3&&z.away<9?3.0f:armed::now==2?1.25f:1.f);
 bool dead=z.hp<=0||z.s==Falling||z.s==Lying;if(!dead||z.torn<(z.body==Brute?980.f:z.body==Stout?620.f:430.f))return;
 V3 mid=z.b[Chest].p;if(z.cuts<2&&any(0,1)<.3f)sever(z,any(0,1)<.5f?LUp:RUp,unit(d+V3{any(-.8f,.8f),.4f,any(-.8f,.8f)}),any(2.f,4.5f));if(z.cuts>=3)z.cuts=2;
 sound_(foley::Rip,mid,.85f,any(.70f,.88f));sound_(foley::Flesh,mid,.7f,.7f);
 loose_(z,Chest,RHand+1,d*(any(1.2f,2.4f)*(armed::now==3?1.7f:1.f))+V3{any(-.5f,.5f),any(.9f,2.0f),any(-.5f,.5f)}+z.v*.5f,V3{any(-1,1),any(-.4f,.4f),any(-1,1)}*any(1.5f,4.f));
 {int n=0;for(int i=0;i<z.cuts;i++)if(!(z.cut[i].from>Chest&&z.cut[i].to<=RHand+1))z.cut[n++]=z.cut[i];z.cuts=n;}
 z.cut[z.cuts++]={Chest,RHand+1};z.pump=2.2f;z.pumpAt=Chest;
 for(int i=0;i<3;i++)spray(mid,unit(d+V3{any(-.6f,.6f),any(.0f,.8f),any(-.6f,.6f)}),1.5f,int(&z-zed));
 for(int i=0;i<4;i++)armed::plume_(mid,unit(d*.8f+V3{any(-.7f,.7f),any(.1f,.9f),any(-.7f,.7f)}),any(.30f,.52f),any(.20f,.30f),{.052f,.0045f,.0035f},.74f);
 for(int i=0;i<14;i++){Bit&q=bit(2,mid,d*any(.5f,4.f)+V3{any(-2.4f,2.4f),any(.5f,3.8f),any(-2.4f,2.4f)},any(1.f,2.f),any(.012f,.034f));q.fall=9.8f;q.spin=any(-8,8);bool bone_=i%5==0;q.r=bone_?.30f:.085f;q.g=bone_?.23f:.009f;q.b=bone_?.16f:.008f;q.a=1;}
 onGround(mid,.30f,any(.65f,1.05f));cam::blood=mn(.62f,cam::blood+.24f*(1-sm(1.5f,5.f,z.away)));
}
static void bled(float dt){ // necks and stumps go on for a while; what flew off lands; the ground drinks
 for(auto&z:zed){if(z.s==Gone)continue;
  if(z.pump>0){z.pump-=dt;float beat=mx(0,(float)sin(z.pump*11.f)),s=z.pump/3.4f;if(lost(z,z.pumpAt)&&any(0,1)<dt*95*beat*(.4f+s)){int c=z.pumpAt,p=parent[c];V3 at_=z.b[p].at((z.J[c]-z.J[p])*z.tall),d=unit(at_-z.b[p].p);for(int i=0;i<3;i++)drop_(at_,d*(any(1.2f,3.4f)*(.35f+s))+V3{any(-.35f,.35f),any(0,.5f),any(-.35f,.35f)}+z.v*.7f,any(.003f,.008f));}}
  if(z.s==Piece&&z.lift>0){z.v.y-=9.8f*dt;float turn=size(z.turning);V3 mid;int n=0;for(int i=z.keepA;i<z.keepB;i++)mid=mid+z.b[i].p,n++;mid=mid*(1.f/n);Q dq=turn>.01f?spin(z.turning,turn*dt):Q();V3 a_=z.b[z.keepA].p,e_=z.b[z.keepB-1].p,along=unit(e_-a_),down=unit(V3{e_.x-a_.x+.01f,floorOf(e_.x,e_.z,e_.y)-floorOf(a_.x,a_.z,a_.y),e_.z-a_.z+.004f}),ax=cross(along,down);float off_=z.keepB-z.keepA>1?size(ax):0;if(z.rest>.35f&&off_>.06f)dq=spin(unit(ax),mn(dt*6.f,(float)asin(clamp(off_))))*dq;float low=9;for(int i=z.keepA;i<z.keepB;i++){z.b[i].p=mid+dq.turn(z.b[i].p-mid)+z.v*dt;z.b[i].q=dq*z.b[i].q;low=mn(low,z.b[i].p.y-.04f-floorOf(z.b[i].p.x,z.b[i].p.z,z.b[i].p.y));}
   if(low<0){for(int i=z.keepA;i<z.keepB;i++)z.b[i].p.y-=low;if(z.v.y<-1.2f)onGround(z.b[z.keepA].p,any(.05f,.11f));z.v={z.v.x*.55f,z.v.y<-1?-z.v.y*.22f:0,z.v.z*.55f};z.turning=z.turning*.45f;if(size(z.v)<.35f&&turn<1.4f&&(off_<.10f||z.rest>4))z.lift=0;}for(int i=0;i<bonesN;i++)if(i<z.keepA||i>=z.keepB)z.b[i]={z.b[z.keepA].at((z.J[i]-z.J[z.keepA])*z.tall),z.b[z.keepA].q};z.p=z.b[z.keepA].p;} // its skin still remembers the bones next to it
 
  if(z.s==Lying&&z.rest<dt*1.5f)onGround((z.b[Hips].p+z.b[Chest].p)*.5f,.12f,any(.24f,.47f));
  if(z.s>=Chase&&z.s<=Swipe&&(z.crawl>0||z.pump>0)&&size(z.b[Hips].p-z.trail)>(z.crawl>0?.18f:.55f)){z.trail=z.b[Hips].p;onGround(z.trail+V3{any(-.1f,.1f),0,any(-.1f,.1f)},z.crawl>0?any(.12f,.22f):any(.05f,.11f),z.crawl>0?.24f:0);}}
 for(auto&z:zed)if(z.s!=Gone&&z.soaking<z.soak)z.soaking+=(z.soak-z.soaking+.03f)*mn(1,dt*1.5f);
 armed::stained=mx(0,armed::stained-dt/75);cam::blood=mx(0,cam::blood-dt/(9.f+14.f*cam::blood)*(1+2.5f*cam::wet));
 for(auto&q:pools){q.age+=dt;if(q.size<q.most)q.size=mn(q.most,q.size+(q.most-q.size+.02f)*dt*.22f);
  if(q.age<4&&q.n.y>.65f&&q.n.y<.995f&&q.size>.1f){
   float downhill=dt*q.size*.12f;
   q.p.x+=q.n.x*downhill;q.p.z+=q.n.z*downhill;q.p.y=floorOf(q.p.x,q.p.z,q.p.y);
  }
 }
 for(size_t i=0;i<armed::bits.size();){Bit&b=armed::bits[i];if(b.kind==1&&b.leavesMark&&b.v.y<0){float g=floorOf(b.p.x,b.p.z,b.p.y);if(b.p.y<g+.01f){if(waterAt(b.p.x,b.p.z)<=g&&any(0,1)<.5f)splat({b.p.x,g,b.p.z},leaning(b.p),b.size*any(2.1f,5.6f));armed::bits[i]=armed::bits.back();armed::bits.pop_back();continue;}}i++;}}
}
