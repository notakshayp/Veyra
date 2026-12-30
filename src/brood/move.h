#pragma once
// How they move. Nothing is recorded. A foot stands where it stands until its
// turn comes, then swings to where the body will be; everything above follows
// from where the feet are, how fast the body goes and how the ground lies.
namespace brood{
struct Step{V3 now,from,to,fold;float late=0;bool up=false,swings=false;};
struct Beast{enum Mood{Rest,Listen,Hunt,Leap,Call};struct Mind{Mood mood=Rest;float wake=0,t=0,since=99,cool=0,blow=0,face=0,rise=0;bool roams=false,struck=false;int den=-1;V3 heard,home,goal,air;}mind;
 bool here=false;int body=0;float tall=1;V3 p,v;float yaw=0,phase=0,pace=0,age=0,away=99,hop=0,lean=0,roll=0,gape=0,gapeTo=0,crouch=0,reach=0;Step feet[10];bool set=false,fresh=true;unsigned luck=1;float jerkIn=1,jerkFor=0;V3 jerk,jerked,look;float eyeYaw=0,eyePitch=0;Pose b[boneMax];float glow=0,crook=0;
 struct Hole{V3 at;float r;};struct Cut_{int from,to;};Hole hole[4],stain[6];Cut_ cut[5];int holes=0,stains=0,cuts=0,keepA=0,keepB=0,pumpAt=0,fall=-1;bool piece=false,dead=false,rests=false;float hp=100,crawl=0,crawlFor=0;V3 trail;float pump=0,stun=0,worn[boneMax]={};V3 turning,root;
 float dice(){luck=luck*1664525u+1013904223u;return (luck>>8)*(1.f/16777216.f);}float in(float a,float c){return a+(c-a)*dice();}};
constexpr int most=160;static Beast beast[most];static int alive=0;
static float (*floorAt)(float,float,float)=nullptr;
static float standOn(float x,float z,float y){return floorAt?floorAt(x,z,y):ground(x,z);}
static Q yawQ(float yaw){return spin({0,1,0},PI-yaw);}
struct Beat{float duty,stride,hop,flex,nod,quick;}; // share of the time a foot is down, leg lengths a step, height of the flight, bend of the back
static Beat beat(const Body&B,float s){ // s: 0 at a walk, 1 flat out
 switch(B.kind){case Skitter:return{mix(.62f,.50f,s),mix(.55f,.95f,s),0,.02f,.02f,9};case Springer:return{mix(.46f,.30f,s),mix(1.3f,2.6f,s),mix(.10f,.34f,s),.16f,.22f,3.2f};
  case Hound:return{mix(.66f,.34f,s),mix(.85f,2.6f,s),.12f*s,mix(.03f,.24f,s),mix(.02f,.16f,s),3.6f};case Walker:return{mix(.66f,.44f,s),mix(.82f,1.45f,s),.05f*s,.03f,.03f,2.6f};default:return{.70f,.55f,0,.03f,.03f,1.4f};}}
static float topSpeed(Kind k){static const float v[]={3.6f,6.4f,8.6f,4.2f,1.1f};return v[k];}
static void creep(Beast&,float);
static void pose(Beast&z,float dt){
 if(z.crawl>0){creep(z,dt);return;}
 const Body&B=bodies[z.body];const float S=z.tall,L=B.leg*S;z.age+=dt;float v=len(z.v.x,z.v.z),fast=clamp((v-.25f*topSpeed(B.kind))/(.75f*topSpeed(B.kind)));Beat g=beat(B,fast);Q Y=yawQ(z.yaw);V3 ahead=Y.turn({0,0,1});
 // ---- When does each foot go ----
 float f=v>.06f?mn(g.quick,v/(g.stride*L)):0,worst=0;const int n=(int)B.limbs.size();auto home=[&](int i){V3 t=Y.turn(B.limbs[i].tip*S);return V3{z.p.x+t.x,0,z.p.z+t.z};};
 if(!z.set){z.set=true;for(int i=0;i<n;i++){V3 h=home(i);h.y=standOn(h.x,h.z,z.p.y);z.feet[i].now=z.feet[i].from=z.feet[i].to=h;z.feet[i].up=false;}z.look=z.p+ahead*6+V3{0,B.high*S,0};}
 if(z.hop>0){for(int i=0;i<n;i++){auto&l=B.limbs[i];V3 t=Y.turn(l.tip*S+(l.front?V3{0,.12f,.34f}:V3{0,.10f,-.46f})*L);z.feet[i].now=lerp(z.feet[i].now,z.p+t,1-exp(-dt*16));z.feet[i].up=true;z.feet[i].swings=false;z.feet[i].to=z.feet[i].now;}f=0;}
 for(int i=0;i<n;i++){V3 h=home(i);worst=mx(worst,len(h.x-z.feet[i].now.x,h.z-z.feet[i].now.z));}bool mid_=false;for(int i=0;i<n;i++)mid_|=z.feet[i].up;if(z.hop<=0&&v<=.06f&&(mid_||worst>.16f*L))f=mn(1.6f,.9f*g.quick);z.phase+=f*dt;z.phase-=fl(z.phase);
 float mean=0,front=0,rear=0,left=0,right=0;int nf=0,nr=0;
 for(int i=0;i<n;i++){auto&l=B.limbs[i];auto&s=z.feet[i];float shift=l.phase;if(B.kind==Hound){static const float run[]={.50f,.02f,.62f,.14f};float w=run[i%4],d=w-shift;d-=fl(d+.5f);shift+=d*sm(.25f,.7f,fast);}float q=z.phase+shift;q-=fl(q);bool swing=f>0&&q>g.duty&&(s.swings||(q-g.duty)/(1-g.duty)<.5f);
  if(swing){float u=clamp((q-g.duty)/(1-g.duty));if(!s.swings){s.up=s.swings=true;s.from=s.now;s.late=u;}float left_=(1-u)*(1-g.duty)/f,lead=.5f*g.duty/f;V3 t=home(i)+V3{z.v.x,0,z.v.z}*(left_+lead);t.y=standOn(t.x,t.z,z.p.y+.5f*L);if(absf(t.y-z.p.y)>.8f*L)t.y=z.p.y+clamp(t.y-z.p.y,-.8f*L,.8f*L);s.to=t;u=clamp((u-s.late)/(1-s.late));float k=u*u*(3-2*u);s.now=lerp(s.from,s.to,k);s.now.y=mix(s.from.y,s.to.y,sm(0,.75f,u))+l.lift*S*(1+.7f*fast)*(float)sin(PI*__builtin_powf(u,.8f));}
  else if(s.up&&z.hop<=0){s.swings=false;s.now=lerp(s.now,s.to,1-exp(-dt*45));if(size(s.now-s.to)<.02f*L){s.up=false;s.now=s.to;}} // the last of a step is never skipped
  V3 h=home(i);float gy=standOn(h.x,h.z,z.p.y);mean+=gy;if(l.front)front+=gy,nf++;else rear+=gy,nr++;(l.tip.x>0?left:right)+=gy;if(z.hop<=0&&!s.up&&f==0&&absf(s.now.y-gy)>.6f*L)s.now=h,s.now.y=gy;}
 mean/=n;float slope=0,bank=0;if(nf&&nr){front/=nf;rear/=nr;float base=0,c=0;for(auto&l:B.limbs){base+=(l.front?1.f/nf:-1.f/nr)*l.tip.z;c+=absf(l.tip.x);}slope=atan2(front-rear,base*S);bank=atan2(left-right,c*S);}
 z.lean+=(slope-z.lean)*(1-exp(-dt*9));z.roll+=(clamp(bank,-.6f,.6f)-z.roll)*(1-exp(-dt*9));
 // ---- The body over the feet ----
 bool four=nf>0;float beatNow=TAU*z.phase,fly=0,tip=0;
 if(B.kind==Springer||B.kind==Hound){float a=(z.phase+(B.kind==Springer?-.52f:-.30f));a-=fl(a);float w=1-g.duty+.10f;fly=a<w?4*(a/w)*(1-a/w):0;fly*=g.hop*(v>.1f)*B.leg;tip=(float)sin(TAU*(z.phase-(B.kind==Springer?.40f:.34f)))*g.nod*mn(1,v);}
 else if(B.kind==Walker||B.kind==Caller)fly=(-.018f*(float)cos(2*beatNow)-.012f)*mn(1,v)*(1+fast);else fly=.006f*(float)sin(2*beatNow)*mn(1,v*2);
 float breath=(float)sin(z.age*(1.3f+1.8f*fast)+z.body);V3 J0=B.J[0]*S;float sideways=four?0:(float)sin(beatNow)*.030f*mn(1,v);
 Q tilt=four?spin({0,0,1},z.roll)*spin({1,0,0},-z.lean+tip):spin({1,0,0},.05f+.16f*fast);Q pel=Y*tilt;V3 up_{0,J0.y*(four?.985f:.955f)*(1-.30f*z.crouch)+fly*S+.004f*breath-z.mind.rise*z.mind.rise*(B.high+.2f)*S,0};V3 at=V3{z.p.x,mix(z.p.y,mean,z.hop>0?0:.7f),z.p.z}+Y.turn({sideways,0,J0.z})+up_;
 Q add[boneMax];for(int i=0;i<B.nb;i++)add[i]=Q();
 for(int k=0;k<B.spineN;k++){float share=1.f/B.spineN;if(four)add[B.spine[k]]=spin({1,0,0},((float)sin(TAU*(z.phase-.12f)+.5f*k)*g.flex*mn(1,v)+.02f*breath)*share*1.6f)*spin({0,1,0},(float)sin(beatNow+k*.8f)*.05f*share*mn(1,v));
  else add[B.spine[k]]=spin({1,0,0},(.03f*breath+.22f*fast)*share)*spin({0,1,0},(float)sin(beatNow)*.24f*share*mn(1,v))*spin({0,0,1},(float)cos(beatNow)*.05f*share*mn(1,v));}
 // They hold still and then they do not: small sudden turns of the head.
 z.jerkIn-=dt;if(z.jerkIn<0){if(z.jerkFor<=0&&dt>0){z.jerkFor=z.in(.08f,.5f);z.jerk={z.in(-.18f,.18f),z.in(-.35f,.35f),z.in(-.62f,.62f)};}z.jerkFor-=dt;if(z.jerkFor<=0){z.jerk={0,0,0};z.jerkIn=z.in(.5f,4.5f);if(z.dice()<.35f)z.jerkIn=z.in(.05f,.16f);}}
 z.jerked=lerp(z.jerked,z.jerk,1-exp(-dt*34));z.gape+=(z.gapeTo-z.gape)*(1-exp(-dt*12));
 // ---- Out from the hips, bone by bone ----
 z.b[0]={at,pel};int limbAt[boneMax];for(int i=0;i<B.nb;i++)limbAt[i]=-1;for(int i=0;i<n;i++)limbAt[B.limbs[i].b[0]]=i;bool done[boneMax]={};done[0]=true;
 float shake=.04f*(float)sin(z.age*31+z.body)*(z.gapeTo>.3f);
 for(int i=1;i<B.nb;i++){if(done[i])continue;int p=B.parent[i];Pose P=z.b[p];V3 here=P.at((B.J[i]-B.J[p])*S);
  if(limbAt[i]>=0){auto&l=B.limbs[limbAt[i]];auto&s=z.feet[limbAt[i]];int a=l.b[0],b=l.b[1],c=l.b[2];float q=z.phase+l.phase;q-=fl(q);float peel=s.up?.75f*(float)sin(PI*clamp(((q-g.duty)/(1-g.duty)-s.late)/(1-s.late)))*(B.kind==Skitter?.2f:1):0;
   float e=.12f*S;V3 u{clamp((standOn(s.now.x-e,s.now.z,s.now.y)-standOn(s.now.x+e,s.now.z,s.now.y))/(2*e),-.7f,.7f),1,clamp((standOn(s.now.x,s.now.z-e,s.now.y)-standOn(s.now.x,s.now.z+e,s.now.y))/(2*e),-.7f,.7f)};Q lie=slerp(Q(),armed::man::arc({0,1,0},u),s.up?.3f:.85f);
   Q fq=lie*Y*spin({1,0,0},peel);V3 tip_=s.now+V3{0,B.limbs[limbAt[i]].tip.y*S,0},ankle=tip_+fq.turn((B.J[c]-l.tip)*S);
   {float need=(absf(size(B.J[b]-B.J[a])-size(B.J[c]-B.J[b]))*1.15f+.30f*size(B.J[c]-B.J[a])+.03f)*S;V3 d=ankle-here;float r=size(d),k=sm(1.5f*need,.4f*need,r);if(k>0){d=d+V3{0,-need*k,0};r=size(d);ankle=here+d*(mx(r,need)/mx(r,1e-4f));}} // a folded leg passes under the hip, not through it
   {float M=(size(B.J[b]-B.J[a])+size(B.J[c]-B.J[b]))*S;V3 d=ankle-here;float r=size(d)/M;if(r>.92f)ankle=here+d*((.92f+.07f*(1-(float)exp(-(r-.92f)/.07f)))/r);} // and never snaps straight
   V3 mid=lerp(B.J[a],B.J[c],.5f),bp=B.J[b]-mid,pole=(four?z.b[0].q:Y).turn(bp);{Q R=four?z.b[0].q:Y;V3 n=unit(ankle-here),w=unit(bp)+V3{l.tip.x>0?.30f:-.30f,0,0},m=R.back().turn(n);w=w-m*dot(w,m);w=unit(w);w=s.fold.x==0&&s.fold.y==0&&s.fold.z==0?w:unit(lerp(s.fold,w,1-exp(-dt*20)));s.fold=w;pole=R.turn(w);} // a knee leans outward and never flips over
   auto R=armed::man::reach(here,ankle,pole,B.J[a]*S,B.J[b]*S,B.J[c]*S,bp);
   z.b[a]={here,R.upper};z.b[b]={R.mid,R.lower};z.b[c]={R.end,fq};done[a]=done[b]=done[c]=true;continue;}
  Q A=add[i];
  for(int k=0;k<2;k++)if(i==B.arm[k]){float side=k?1:-1,sw=(float)sin(beatNow+(k?0:PI))*(.10f+.42f*fast)*mn(1,v)+.02f*breath;Q hang=Y*spin({0,0,1},side*-.02f)*spin({1,0,0},sw-.10f*fast-z.reach*1.15f);z.b[i]={here,slerp(P.q*A,hang,.92f)};done[i]=true;int fa=i+1,ha=i+2;z.b[fa]={z.b[i].at((B.J[fa]-B.J[i])*S),z.b[i].q*spin({1,0,0},-.12f-.35f*fast-.25f*mx(0,-sw)-z.reach*.35f)};done[fa]=true;if(ha<B.nb&&B.parent[ha]==fa&&!B.finger[ha]){z.b[ha]={z.b[fa].at((B.J[ha]-B.J[fa])*S),z.b[fa].q*spin({1,0,0},.10f+.08f*breath+z.reach*.5f)};done[ha]=true;}}
  if(done[i])continue;
  if(i==B.head||(B.neckN&&(i==B.neck[0]||(B.neckN>1&&i==B.neck[1])))){V3 to=(pel.back()).turn(z.look-here);float yw=clamp(atan2(to.x,mx(to.z,.01f)),-1.1f,1.1f),pt=clamp(atan2(-to.y,mx(.2f,len(to.x,to.z))),-.8f,.9f);float share=i==B.head?.45f:.55f/B.neckN;A=spin({0,1,0},yw*share)*spin({1,0,0},pt*share);if(i==B.head&&(B.kind==Walker||B.kind==Hound))A=A*spin({0,0,1},z.crook*(B.crafted?.75f:1));if(i==B.head)A=A*spin({1,0,0},z.jerked.x+shake)*spin({0,1,0},z.jerked.y)*spin({0,0,1},z.jerked.z);}
  if(i==B.jaw)A=spin({1,0,0},(B.over?-1:1)*(z.gape*.30f+.012f*breath));if(i==B.jaw2)A=spin({0,1,0},-.10f-z.gape*.75f);
  if(B.finger[i]){float w=(float)sin(z.age*(1.1f+.23f*(i%5))+i*1.7f);bool right=B.J[i].x<0;A=spin({0,0,1},(right?-1:1)*-(B.finger[i]==1?.10f+.10f*w+z.reach*-.2f:.26f+.14f*w));}
  z.b[i]={here,P.q*A};}
 z.glow=B.ember*(.55f+.45f*(float)sin(z.age*2.1f)*(float)sin(z.age*.7f+1));
}
// Without legs it does not stop. It lies down, reaches, and pulls itself along.
static void creep(Beast&z,float dt){
 const Body&B=bodies[z.body];const float S=z.tall;z.age+=dt;z.crawlFor+=dt;float in=mn(1,z.crawlFor/.75f);in=in*in*(3-2*in);float v=len(z.v.x,z.v.z);Q Y=yawQ(z.yaw);V3 ahead=Y.turn({0,0,1});static Q old_[boneMax];for(int i=0;i<B.nb;i++)old_[i]=z.b[i].q;V3 oldAt=z.b[0].p;
 float f=v>.04f?clamp(v/(.62f*S),.5f,2.2f):0;z.phase+=f*dt;z.phase-=fl(z.phase);float pull=(float)sin(TAU*z.phase);
 float lay=.115f*S;V3 hip=z.p-ahead*(.50f*S);hip.y=standOn(hip.x,hip.z,z.p.y)+lay;V3 sh=z.p+ahead*(.12f*S);sh.y=standOn(sh.x,sh.z,z.p.y)+(.235f+.030f*absf(pull))*S;V3 along=unit(sh-hip);float lift=asin(clamp(along.y,-.9f,.9f));
 Q pel=Y*spin({0,1,0},.16f*pull)*spin({1,0,0},PI*.5f-lift-.06f);for(int i=0;i<boneMax;i++){if(i>=B.nb)break;}
 z.b[0]={hip,pel};bool done[boneMax]={};done[0]=true;float k_=1-exp(-dt*9);
 z.jerkIn-=dt;if(z.jerkIn<0){z.jerk={z.in(-.2f,.2f),z.in(-.4f,.4f),z.in(-.5f,.5f)};z.jerkIn=z.in(.15f,1.6f);}z.jerked=lerp(z.jerked,z.jerk,1-exp(-dt*26));
 for(int i=1;i<B.nb;i++){if(done[i])continue;int p=B.parent[i];Pose P=z.b[p];V3 here=P.at((B.J[i]-B.J[p])*S);Q A;
  for(int k=0;k<B.spineN;k++)if(i==B.spine[k])A=spin({1,0,0},-.10f)*spin({0,1,0},-.10f*pull);for(int k=0;k<B.neckN;k++)if(i==B.neck[k])A=spin({1,0,0},-.42f);if(i==B.head)A=spin({1,0,0},-.30f+z.jerked.x)*spin({0,1,0},z.jerked.y)*spin({0,0,1},z.crook+z.jerked.z);
  bool legs=false;for(auto&l:B.limbs)if(i==l.b[0]){float side=l.tip.x>0?1:-1;z.b[i]={here,P.q*spin({1,0,0},.10f)*spin({0,0,1},side*(.10f+.05f*pull))};int a=i;for(int n=1;n<3;n++){int c=l.b[n];z.b[c]={z.b[a].at((B.J[c]-B.J[a])*S),z.b[a].q*spin({1,0,0},n==1?.16f+.10f*side*pull:.75f)};done[c]=true;a=c;}done[i]=true;legs=true;}
  if(legs)continue;
  for(int k=0;k<2;k++)if(i==B.arm[k]){float side=k?-1.f:1.f,ph=z.phase+(k?.5f:0);ph-=fl(ph);float reach_=ph<.62f?1-ph/.62f:sm(0,1,(ph-.62f)/.38f),up=ph<.62f?0:(float)sin(PI*(ph-.62f)/.38f);int fa=i+1,ha=i+2;bool hand=ha<B.nb&&B.parent[ha]==fa&&!B.finger[ha];
    V3 to=z.p+ahead*((.10f+.66f*reach_)*S)+Y.turn({side*(.24f+.05f*up)*S,0,0});to.y=standOn(to.x,to.z,z.p.y)+(.035f+.16f*up)*S;V3 end=hand?B.J[ha]:B.J[fa]+unit(B.J[fa]-B.J[i])*.30f,mid=lerp(B.J[i],end,.5f);V3 bp=B.J[fa]-mid;if(size(bp)<.004f)bp={0,0,-.02f};
    auto R=armed::man::reach(here,to,Y.turn({side*.8f,.75f,-.15f}),B.J[i]*S,B.J[fa]*S,end*S,bp);z.b[i]={here,R.upper};z.b[fa]={R.mid,R.lower};done[i]=done[fa]=true;if(hand){z.b[ha]={R.end,Y*spin({1,0,0},-PI*.5f+.25f+.5f*up)};done[ha]=true;}}
  if(done[i])continue;if(B.finger[i])A=spin({1,0,0},B.finger[i]==1?.12f:.35f);z.b[i]={here,P.q*A};}
 if(in<1){V3 at=lerp(oldAt,z.b[0].p,mn(1,k_+in*.35f));Pose to[boneMax];memcpy(to,z.b,sizeof(Pose)*B.nb);for(int i=0;i<B.nb;i++){z.b[i].q=slerp(old_[i],to[i].q,mn(1,k_+in*.30f));int p=B.parent[i];z.b[i].p=i?z.b[p].at((B.J[i]-B.J[p])*S):at;}}
}
static int add(int body,float x,float z,float yaw){for(int i=0;i<most;i++)if(!beast[i].here){Beast&q=beast[i];q=Beast();q.here=true;q.body=body;q.luck=hash1(i*77u+body*13u+unsigned(x*31)+7);q.tall=q.in(.92f,1.08f);q.p={x,standOn(x,z,1e6f),z};q.yaw=yaw;q.phase=q.dice();q.jerkIn=q.in(0,2);{static const float hp_[]={34,95,150,280,460};q.hp=hp_[bodies[body].kind];}q.crook=(q.dice()<.5f?-1:1)*q.in(.15f,.75f);alive++;return i;}return -1;}
static void still_();static void clear(){for(auto&b:beast)b.here=false;alive=0;still_();}
// Straight on at a steady speed, turning no faster than such a body can.
static void go(Beast&z,float speed,float yaw,float dt){if(z.crawl>0)speed=mn(speed,.95f)*(.55f+.45f*absf((float)sin(TAU*z.phase)));float d=yaw-z.yaw;d-=TAU*fl(d/TAU+.5f);z.yaw+=clamp(d,-3.2f*dt,3.2f*dt);z.pace+=(speed-z.pace)*(1-exp(-dt*3));V3 to{(float)sin(z.yaw)*z.pace,0,-(float)cos(z.yaw)*z.pace};z.v=lerp(z.v,to,1-exp(-dt*8));z.p.x+=z.v.x*dt;z.p.z+=z.v.z*dt;float g=standOn(z.p.x,z.p.z,z.p.y+.6f);z.p.y+=(g-z.p.y)*(1-exp(-dt*14));}
}
#include "gore.h"
#include "draw.h"
