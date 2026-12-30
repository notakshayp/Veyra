#pragma once
// What a round does besides killing. A joint that has taken enough lets go, and
// what hung from it flies off. Blood leaves along the shot, falls, and stays: on
// the ground, on the one who was hit and on whoever stood in the way.
#include "fall.h"
namespace horde{
using armed::Bit;using armed::bit;
static V3 inside_(const Zed&z,int b,V3 world){return z.b[b].q.back().turn(world-z.b[b].p)*(1/z.tall)+z.J[b];}
static void stain(Zed&z,int b,V3 world,float r){int k=z.stains<4?z.stains++:int(dice.next()*3.99f);z.stain[k]={inside_(z,b,world),r};}
static void drop_(V3 p,V3 v,float s){Bit&b=bit(1,p,v,any(.9f,1.9f),s);b.fall=9.8f;b.drag=.35f;b.length=clamp(size(v)*.016f,.012f,.085f);b.r=.115f;b.g=.0045f;b.b=.0035f;b.a=.96f;b.spin=7;} // spin 7 marks what may stain the ground
// What has soaked into the ground is never taken back: by the end the way he
// came can be read from it. The small drops make room for others, the pools do not.
struct Pool{V3 p,n;float size,most,turn,age=0;};static std::vector<Pool> pools;static size_t dropAt=0;
static void splat(V3 p,V3 n,float s,float most_=0){if(!goreLevel)return;Pool q{p,n,s,mx(s,most_),any(0,6.28f)};if(q.most<.16f){static std::vector<size_t> small;if(pools.empty())small.clear();if(small.size()<700){small.push_back(pools.size());pools.push_back(q);}else{size_t k=small[dropAt++%700];if(k<pools.size()&&pools[k].most<.16f)pools[k]=q;else pools.push_back(q);}}else if(pools.size()<9000)pools.push_back(q);}
static void soaked(std::vector<float>&fx){if(!goreLevel)return;static std::vector<std::pair<float,int>> near__;near__.clear();for(size_t i=0;i<pools.size();i++){auto&q=pools[i];float d=len(q.p.x-player.x,q.p.z-player.z);if(d<75&&q.size*420>d)near__.push_back({d/(.35f+q.size),(int)i});}size_t n=near__.size()<340?near__.size():340;std::partial_sort(near__.begin(),near__.begin()+n,near__.end());
 for(size_t i=n;i-->0;){auto&q=pools[near__[i].second];for(float v:{q.p.x,q.p.y,q.p.z,q.size,q.n.x,q.n.y,q.n.z,5.f,mix(.048f,.013f,sm(0,60,q.age)),.0014f,.0013f,.98f,q.turn,0.f,sm(0,60,q.age),0.f})fx.push_back(v);}}
static V3 leaning(V3 p){float e=.15f;return unit({ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)});}
static void onGround(V3 p,float s,float most_=0){p.y=floorOf(p.x,p.z,p.y);if(waterAt(p.x,p.z)<=p.y)splat(p,leaning(p),s,most_);}
static void spray(V3 p,V3 d,float much,int not_){ // out along the shot, some of it back
 if(!goreLevel)return;
 if(size(p-armed::eyeAt())<3.5f)armed::stained=mn(1,armed::stained+much*.28f);
 much*=goreLevel==1?.24f:1.f;
 if(waterAt(p.x,p.z)>p.y)much*=.33f;
 V3 x=unit(cross(absf(d.y)<.9f?V3{0,1,0}:V3{1,0,0},d)),y=cross(d,x);int n=int((player.quality==0?14:24)*much);for(int i=0;i<n;i++){float a=any(0,6.28f),w=any(0,1);w=w*w*.75f;bool back_=i%5==4;V3 v=(d*(back_?-.45f:1)+x*(w*(float)cos(a))+y*(w*(float)sin(a)))*(any(1.5f,back_?3.5f:9.5f)*(.7f+.3f*much))+V3{0,any(0,1.8f),0};drop_(p,v,any(.0022f,.0068f)*(.8f+.35f*much));
  if(i%7==3){Bit&tail=armed::bits.back();tail.length*=2.4f;tail.size*=1.4f;tail.drag=.95f;}
 }
 for(int i=0;i<int(3+3*much);i++){Bit&b=bit(0,p+d*any(0,.12f),d*any(.5f,3.2f)*much+V3{any(-.6f,.6f),any(-.2f,.7f),any(-.6f,.6f)},any(.25f,.60f),any(.03f,.07f)*much);b.grow=any(.35f,.8f);b.drag=5;b.fall=1.2f;b.r=.085f;b.g=.006f;b.b=.005f;b.a=any(.35f,.65f);b.spin=any(-2,2);}
 for(int i=0;i<int(4*much);i++){Bit&b=bit(2,p,d*any(1,5)+V3{any(-2,2),any(.5f,3.5f),any(-2,2)},any(.8f,1.6f),any(.006f,.017f));b.fall=9.8f;b.spin=any(-9,9);b.r=.14f;b.g=.012f;b.b=.010f;b.a=1;} // scraps
 for(int k=0;k<most;k++){Zed&z=zed[k];if(z.s==Gone||z.s==Piece||k==not_)continue;V3 to=z.b[Chest].p-p;float l=size(to);if(l>3.6f)continue;int tries=int((l<1.4f?4:2)*mn(1.6f,much)+.5f);for(int i=0;i<tries;i++){V3 way=i&1?unit(unit(to)+V3{any(-.45f,.45f),any(-.45f,.55f),any(-.45f,.45f)}):unit(d+x*any(-.6f,.6f)+y*any(-.6f,.6f));if(dot(way,d)<-.25f&&l>.9f)continue;Hit h;if(through(z,p,way,3.6f,h)&&h.far>.02f)stain(z,h.bone,h.at,any(.08f,.17f)*(1.25f-.24f*h.far)*(.7f+.4f*much));}}} // whoever is within reach of it wears it
static void sound_(int kind,V3 p,float gain,float rate){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
// ---- What comes off ----
static void loose_(const Zed&z,int c,int e,V3 v,V3 turn){int k=-1;for(int i=0;i<most;i++)if(zed[i].s==Gone){k=i;break;}if(k<0)return;Zed&q=zed[k];q=z;q.s=Piece;q.keepA=c;q.keepB=e;q.cuts=0;q.v=v;q.turning=turn;q.rest=0;q.fresh=true;q.fall=-1;q.pump=0;q.lift=1;q.p=z.b[c].p;q.mind.den=-1;}
static void sever(Zed&z,int c,V3 d,float force){
 int e=c<=LHand?LHand+1:c<=RHand?RHand+1:c<=LToe?LToe+1:RToe+1;if(c==Head)e=c+1;if(goreLevel<2||lost(z,c)||z.cuts>=3)return;V3 at_=z.b[c].p;sound_(foley::Rip,at_,.62f,any(.85f,1.15f));if(c!=Head)loose_(z,c,e,d*(force*any(.7f,1.3f))+V3{any(-.8f,.8f),any(1.2f,3.2f),any(-.8f,.8f)}+z.v*.6f,V3{any(-1,1),any(-1,1),any(-1,1)}*any(5,13));
 z.cut[z.cuts++]={c,e};z.pump=c==Head?3.4f:mx(z.pump,2.6f);z.pumpAt=c;spray(at_,unit(d+V3{0,.35f,0}),1.3f,int(&z-zed));}
static void burst(Zed&z,V3 d){if(goreLevel<2||lost(z,Head)||dice.next()<.35f)return;V3 at_=headTop(z);sever(z,Head,d,0);spray(at_,d,2.2f,int(&z-zed));spray(at_,unit(V3{any(-.5f,.5f),1,any(-.5f,.5f)}),1.1f,int(&z-zed));
 for(int i=0;i<16;i++){Bit&b=bit(2,at_,d*any(.5f,5)+V3{any(-3,3),any(.5f,4.5f),any(-3,3)},any(1,2.2f),any(.010f,.028f));b.fall=9.8f;b.spin=any(-11,11);bool bone_=i%3==0;b.r=bone_?.42f:.13f;b.g=bone_?.33f:.010f;b.b=bone_?.24f:.010f;b.a=1;}}
static void hurt_(Zed&z,int b,V3 at_,V3 d,float left,bool){
 if(!goreLevel)return;
 stain(z,b,at_,any(.09f,.16f));spray(at_,d,(b==Head?1.4f:1.f)*(.70f+.25f*left),int(&z-zed));int c=b==LHand?LFore:b==RHand?RFore:b;bool limb=c==LUp||c==LFore||c==RUp||c==RFore||c==LThigh||c==LCalf||c==RThigh||c==RCalf;if(!limb||goreLevel<2)return;z.worn[c]+=armed::harmNow*left*any(.8f,1.25f);if(z.worn[c]<(c>=LThigh?92.f:72.f))return;sever(z,c,d,any(1.5f,4.f)*left);
 if(c>=LThigh&&z.s>=Chase&&z.s<=Swipe&&z.crawl<=0){z.crawl=1;z.crawlFor=0;z.hp=mx(z.hp,70);z.pump=3;z.s=Chase;z.limp=0;}}
static void bled(float dt){ // necks and stumps go on for a while; what flew off lands; the ground drinks
 for(auto&z:zed){if(z.s==Gone)continue;
  if(z.pump>0){z.pump-=dt;float beat=mx(0,(float)sin(z.pump*11.f)),s=z.pump/3.4f;if(lost(z,z.pumpAt)&&any(0,1)<dt*95*beat*(.4f+s)){int c=z.pumpAt,p=parent[c];V3 at_=z.b[p].at((z.J[c]-z.J[p])*z.tall),d=unit(at_-z.b[p].p);for(int i=0;i<3;i++)drop_(at_,d*(any(1.2f,3.4f)*(.35f+s))+V3{any(-.35f,.35f),any(0,.5f),any(-.35f,.35f)}+z.v*.7f,any(.003f,.008f));}}
  if(z.s==Piece&&z.lift>0){z.v.y-=9.8f*dt;float turn=size(z.turning);V3 mid;int n=0;for(int i=z.keepA;i<z.keepB;i++)mid=mid+z.b[i].p,n++;mid=mid*(1.f/n);Q dq=turn>.01f?spin(z.turning,turn*dt):Q();V3 a_=z.b[z.keepA].p,e_=z.b[z.keepB-1].p,along=unit(e_-a_),down=unit(V3{e_.x-a_.x+.01f,floorOf(e_.x,e_.z,e_.y)-floorOf(a_.x,a_.z,a_.y),e_.z-a_.z+.004f}),ax=cross(along,down);float off_=z.keepB-z.keepA>1?size(ax):0;if(z.rest>.35f&&off_>.06f)dq=spin(unit(ax),mn(dt*6.f,(float)asin(clamp(off_))))*dq;float low=9;for(int i=z.keepA;i<z.keepB;i++){z.b[i].p=mid+dq.turn(z.b[i].p-mid)+z.v*dt;z.b[i].q=dq*z.b[i].q;low=mn(low,z.b[i].p.y-.04f-floorOf(z.b[i].p.x,z.b[i].p.z,z.b[i].p.y));}
   if(low<0){for(int i=z.keepA;i<z.keepB;i++)z.b[i].p.y-=low;if(z.v.y<-1.2f)onGround(z.b[z.keepA].p,any(.05f,.11f));z.v={z.v.x*.55f,z.v.y<-1?-z.v.y*.22f:0,z.v.z*.55f};z.turning=z.turning*.45f;if(size(z.v)<.35f&&turn<1.4f&&(off_<.10f||z.rest>4))z.lift=0;}for(int i=0;i<bonesN;i++)if(i<z.keepA||i>=z.keepB)z.b[i]={z.b[z.keepA].at((z.J[i]-z.J[z.keepA])*z.tall),z.b[z.keepA].q};z.p=z.b[z.keepA].p;} // its skin still remembers the bones next to it
 
  if(z.s==Lying&&z.rest<dt*1.5f)onGround((z.b[Hips].p+z.b[Chest].p)*.5f,.12f,any(.75f,1.25f));
  if(z.s>=Chase&&z.s<=Swipe&&(z.crawl>0||z.pump>0)&&size(z.b[Hips].p-z.trail)>(z.crawl>0?.18f:.55f)){z.trail=z.b[Hips].p;onGround(z.trail+V3{any(-.1f,.1f),0,any(-.1f,.1f)},z.crawl>0?any(.12f,.22f):any(.05f,.11f),z.crawl>0?.24f:0);}}
 armed::stained=mx(0,armed::stained-dt/60);
 for(auto&q:pools){q.age+=dt;if(q.size<q.most)q.size+=(q.most-q.size+.02f)*dt*.22f;
  if(q.age<4&&q.n.y>.65f&&q.n.y<.995f&&q.size>.1f){
   float downhill=dt*q.size*.36f;
   q.p.x+=q.n.x*downhill;q.p.z+=q.n.z*downhill;q.p.y=floorOf(q.p.x,q.p.z,q.p.y);
  }
 }
 for(size_t i=0;i<armed::bits.size();){Bit&b=armed::bits[i];if(b.kind==1&&b.spin==7&&b.v.y<0){float g=floorOf(b.p.x,b.p.z,b.p.y);if(b.p.y<g+.01f){if(waterAt(b.p.x,b.p.z)<=g&&any(0,1)<.5f)splat({b.p.x,g,b.p.z},leaning(b.p),b.size*any(5.f,13.f));armed::bits[i]=armed::bits.back();armed::bits.pop_back();continue;}}i++;}}
}
