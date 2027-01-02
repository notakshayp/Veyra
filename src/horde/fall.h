#pragma once
// Dying. A body turns into thirteen points held together by its bones and
// falls with the speed it had and the shove it got. No two fall alike.
#include "crowd.h"
namespace horde{
enum Point{HipL,HipR,ShL,ShR,Skull,ElL,ElR,WrL,WrR,KnL,KnR,AnL,AnR,pointsN};
static const int pointBone[pointsN]={LThigh,RThigh,LUp,RUp,Head,LFore,RFore,LHand,RHand,LCalf,RCalf,LFoot,RFoot};
static const float fat[pointsN]={.115f,.115f,.105f,.105f,.10f,.045f,.045f,.035f,.035f,.062f,.062f,.050f,.050f},heavy[pointsN]={.35f,.35f,.4f,.4f,1.1f,2.2f,2.2f,3.2f,3.2f,1.f,1.f,1.9f,1.9f}; // heavy: how easily it is moved
struct Rope{unsigned char a,b;float l;bool only;}; // only: may be longer, never shorter
struct Fall{bool on=false;int who=-1;V3 p[pointsN],o[pointsN];Rope r[30];int n=0;float t=0,calm=0;Pose from[bonesN];V3 org;float h[pointsN];V3 up[pointsN];float hush=0;bool headHit=false;float spinHit=0,previousStep=1/240.f;};
constexpr int falls_=26;static Fall fall[falls_];
static V3 headTop(const Zed&z){return z.b[Head].p+z.b[Head].q.turn({0,.10f*z.tall,.025f*z.tall});}
static bool lost(const Zed&z,int b){for(int k=0;k<z.cuts;k++)if(b>=z.cut[k].from&&b<z.cut[k].to)return true;return z.s==Piece&&(b<z.keepA||b>=z.keepB);}
static void drop(int k,V3 at_,V3 dir,float shove,bool headHit=false){
 Zed&z=zed[k];if(z.s==Falling||z.s>=Lying||z.s==Gone)return;if(headHit&&z.veil<0)z.veil=elapsed;int f=-1;for(int i=0;i<falls_;i++)if(!fall[i].on){f=i;break;}if(f<0){float old=-1;for(int i=0;i<falls_;i++)if(fall[i].t>old){old=fall[i].t;f=i;}zed[fall[f].who].s=Lying;zed[fall[f].who].fall=-1;}
 Fall&F=fall[f];F=Fall();F.on=true;F.who=k;z.s=Falling;z.fall=f;z.rest=0;killed++;auto&P=z;float s=z.tall;F.org=z.p;memcpy(F.from,z.b,sizeof z.b);
 // Start in the solver's quarter-frame units. Inheriting a whole frame
 // of velocity here used to launch the corpse at four times its speed.
 F.headHit=headHit;F.spinHit=clamp(dot(dir,z.b[Head].q.turn({1,0,0}))+.34f*((z.tint&1)?1:-1),-1,1);
 float dt=1/240.f;for(int i=0;i<pointsN;i++){int b=pointBone[i];F.p[i]=i==Skull?headTop(z):z.b[b].p;V3 v=z.fresh?z.v:(z.b[b].p-z.was[b])*60.f;float l=size(v);if(l>9)v=v*(9/l);v=lerp(z.v*.72f,v,.30f);if(v.y>.4f)v.y=.4f;
  float near_1=exp(-sq(size(F.p[i]-at_)/.42f));V3 push{dir.x,z.mind.on&&armed::now==3?clamp(dir.y+.24f,.10f,.38f):mn(dir.y,.05f),dir.z};v=v+push*(shove*near_1*(i==Skull?1.15f:1))+V3{any(-.35f,.35f),0,any(-.35f,.35f)};if(headHit){
   V3 across{-dir.z,0,dir.x};
   if(i==Skull)v=v+dir*(1.45f*shove)+across*(F.spinHit*2.4f);
   if(i==ShL||i==ShR)v=v+dir*((i==ShL?1.f:-1.f)*F.spinHit*2.6f)-V3{0,.64f,0};
   if(i==HipL||i==HipR)v.y-=1.7f;
   if(i==WrR||i==WrL)v.y-=2.65f;
   if(i==KnL||i==KnR)v=v+armed::man::yawQ(z.yaw).turn({0,0,i==KnL?1.7f:1.25f});
  }
  F.o[i]=F.p[i]-v*dt;F.h[i]=-1e9f;}
 auto J=[&](int i){return i==Skull?P.J[Head]+V3{0,.10f,.025f}:P.J[pointBone[i]];};auto off=[&](int i){return i>=ElL&&lost(z,i==WrL?(int)LFore:i==WrR?(int)RFore:i==AnL?(int)LCalf:i==AnR?(int)RCalf:pointBone[i]);};auto tie=[&](int a,int b,bool only=false,float k_=1){if(off(a)||off(b)){if(only)return;k_*=.06f;} /* nothing props itself on a limb that is gone */ F.r[F.n++]={(unsigned char)a,(unsigned char)b,size(J(a)-J(b))*s*k_,only};};
 tie(HipL,HipR);tie(ShL,ShR);tie(HipL,ShL);tie(HipR,ShR);tie(HipL,ShR);tie(HipR,ShL);tie(ShL,Skull);tie(ShR,Skull);tie(HipL,Skull,true,.86f);tie(HipR,Skull,true,.86f);
 tie(ShL,ElL);tie(ElL,WrL);tie(ShR,ElR);tie(ElR,WrR);tie(HipL,KnL);tie(KnL,AnL);tie(HipR,KnR);tie(KnR,AnR);
 tie(ShL,WrL,true,.42f);tie(ShR,WrR,true,.42f);tie(HipL,AnL,true,.46f);tie(HipR,AnR,true,.46f);tie(ShL,KnL,true,.52f);tie(ShR,KnR,true,.52f); // limbs fold, but not into nothing
 if(!off(KnL)&&!off(KnR))F.r[F.n++]={KnL,KnR,.13f*s,true};if(!off(AnL)&&!off(AnR))F.r[F.n++]={AnL,AnR,.12f*s,true};F.r[F.n++]={ElL,HipL,.20f*s,true};F.r[F.n++]={ElR,HipR,.20f*s,true};if(bodyFalls)bodyFalls(k,at_,dir,shove);}
static void standUp(Fall&F,Zed&z){ // bones from points
 auto&P=z;float s=z.tall;V3 hip=(F.p[HipL]+F.p[HipR])*.5f,sh=(F.p[ShL]+F.p[ShR])*.5f,hx=unit(F.p[HipL]-F.p[HipR]),sx=unit(F.p[ShL]-F.p[ShR]),y=unit(sh-hip);
 V3 Jh=(P.J[LThigh]+P.J[RThigh])*.5f,Js=(P.J[LUp]+P.J[RUp])*.5f;auto upright=[&](V3 x,V3 y_){V3 z_=unit(cross(x,y_));x=unit(x-y_*dot(x,y_));return armed::man::fromAxes(x,y_,z_);};V3 yb=unit(Js-Jh);Q bindB=upright({1,0,0},yb);
 Q ph=upright(hx,y)*bindB.back(),pc=upright(sx,y)*bindB.back();Pose*b=z.b;b[Hips]={hip+ph.turn((P.J[Hips]-Jh)*s),ph};b[Spine]={b[Hips].at((P.J[Spine]-P.J[Hips])*s),near_(ph,pc,.35f)};b[Chest]={b[Spine].at((P.J[Chest]-P.J[Spine])*s),pc};b[Neck].p=sh+pc.turn((P.J[Neck]-Js)*s);
 V3 toSkull=F.p[Skull]-b[Neck].p;Q hq=armed::man::arc(pc.turn(P.J[Head]+V3{0,.10f,.025f}-P.J[Neck]),toSkull)*pc;b[Neck].q=near_(pc,hq,.6f);b[Head]={b[Neck].at((P.J[Head]-P.J[Neck])*s),hq};
 for(int k=0;k<2;k++){int c=k?RClav:LClav,a0=k?ShR:ShL,a1=k?ElR:ElL,a2=k?WrR:WrL;V3 side_{k?-1.f:1.f,0,0};b[c]={b[Chest].at((P.J[c]-P.J[Chest])*s),pc};V3 u=unit(F.p[a1]-F.p[a0]),l=unit(F.p[a2]-F.p[a1]);Q uq=armed::man::arc(pc.turn(side_),u)*pc;V3 h=cross(u,l);if(size(h)>.12f){V3 want=unit(h)*(k?-1.f:1.f),have=uq.turn({0,1,0});want=unit(want-u*dot(want,u));have=unit(have-u*dot(have,u));uq=near_(uq,armed::man::arc(have,want)*uq,mn(1,(size(h)-.12f)*2)*.6f);}
  Q lq=armed::man::arc(uq.turn(side_),l)*uq;b[c+1]={F.p[a0],uq};b[c+2]={F.p[a1],lq};b[c+3]={F.p[a2],lq};
  int t=k?RThigh:LThigh,h0=k?HipR:HipL,h1=k?KnR:KnL,h2=k?AnR:AnL;V3 tb=P.J[t+1]-P.J[t],cb=P.J[t+2]-P.J[t+1];Q tq=armed::man::arc(ph.turn(tb),F.p[h1]-F.p[h0])*ph,cq=armed::man::arc(tq.turn(cb),F.p[h2]-F.p[h1])*tq;b[t]={F.p[h0],tq};b[t+1]={F.p[h1],cq};Q fq=cq*spin({1,0,0},.55f*mn(1,F.t*2));b[t+2]={F.p[h2],fq};b[t+3]={F.p[h2]+fq.turn((P.J[t+3]-P.J[t+2])*s),fq};}
 z.p=hip;}
static void bodies(float dt){
 for(auto&F:fall){if(!F.on)continue;Zed&z=zed[F.who];F.t+=dt;const int sub=4;float h=mx(.00001f,dt/sub);
  // Verlet stores displacement. Scale it when a frame misses a refresh.
  if(absf(h-F.previousStep)>1.e-6f)for(int i=0;i<pointsN;i++)F.o[i]=F.p[i]-(F.p[i]-F.o[i])*(h/F.previousStep);
  F.previousStep=h;
  // The ground under each point, once a frame, and which way it leans.
  for(int i=0;i<pointsN;i++){V3 p=F.p[i];F.h[i]=floorOf(p.x,p.z,p.y);if(i%4==0||F.t<dt*1.5f){float e=.22f;V3 u=unit({floorOf(p.x-e,p.z,p.y)-floorOf(p.x+e,p.z,p.y),2*e,floorOf(p.x,p.z-e,p.y)-floorOf(p.x,p.z+e,p.y)});for(int j=i;j<mn(pointsN,i+4);j++)F.up[j]=u;}}
  float slack=mx(0,1-F.t*(F.headHit?13.f:3.2f)); // for a moment the muscles still hold
  float flesh=F.t<.9f?.035f:.016f; // a body is not a frame of sticks: what spins inside it soon moves as one
  for(int q=0;q<sub;q++){V3 mean{0,0,0};for(int i=0;i<pointsN;i++)mean=mean+(F.p[i]-F.o[i])*(1.f/pointsN);for(int i=0;i<pointsN;i++){float deep=waterAt(F.p[i].x,F.p[i].z)-F.p[i].y;V3 v=lerp(F.p[i]-F.o[i],mean,flesh)*(deep>0?.985f:.9988f);F.o[i]=F.p[i];F.p[i]=F.p[i]+v+V3{0,-9.8f*h*h*(deep>0?.15f:1),0};}
   for(int it=0;it<5;it++){for(int j=0;j<F.n;j++){auto&r=F.r[j];V3 d=F.p[r.b]-F.p[r.a];float l=mx(1e-4f,size(d));if(r.only&&l>=r.l)continue;float wa=heavy[r.a],wb=heavy[r.b],e=(l-r.l)/l/(wa+wb)*(r.only?.5f:1);F.p[r.a]=F.p[r.a]+d*(e*wa);F.p[r.b]=F.p[r.b]-d*(e*wb);}
    // Nobody stays kneeling: while the hips are high the knees slide away from under them.
    if(it==0&&F.t>.4f&&F.t<3)for(int k=0;k<2;k++){int a=k?HipR:HipL,m=k?KnR:KnL,c=k?AnR:AnL;float up=F.p[a].y-F.h[a];if(up>.26f&&F.p[ShL].y-F.h[ShL]<.45f){V3 o=F.p[m]-(F.p[ShL]+F.p[ShR])*.5f;o.y=0;o=unit(o)*(.0011f*mn(1,(up-.26f)*5));F.p[m]=F.p[m]+o;F.p[c]=F.p[c]+o*1.5f;F.p[a].y-=.0012f;}}
    // Knees and elbows bend one way only.
    V3 y=unit((F.p[ShL]+F.p[ShR]-F.p[HipL]-F.p[HipR])),fh=unit(cross(unit(F.p[HipL]-F.p[HipR]),y)),fs=unit(cross(unit(F.p[ShL]-F.p[ShR]),y));for(int k=0;k<2;k++){int a=k?HipR:HipL,m=k?KnR:KnL,c=k?AnR:AnL;V3 mid=(F.p[a]+F.p[c])*.5f;float s=dot(F.p[m]-mid,fh);if(s<.01f){V3 e=fh*((.01f-s)*.5f);F.p[m]=F.p[m]+e;F.p[a]=F.p[a]-e*.25f;F.p[c]=F.p[c]-e*.5f;}a=k?ShR:ShL;m=k?ElR:ElL;c=k?WrR:WrL;mid=(F.p[a]+F.p[c])*.5f;s=dot(F.p[m]-mid,fs);if(s>.03f){V3 e=fs*((s-.03f)*.35f);F.p[m]=F.p[m]-e;F.p[c]=F.p[c]+e*.5f;}}
    for(int i=0;i<pointsN;i++){V3 n=F.up[i];float g=F.h[i]+fat[i]*z.tall;float in=(g-F.p[i].y)*n.y;if(in>0){F.p[i]=F.p[i]+n*in;V3 v=F.p[i]-F.o[i];V3 t=v-n*dot(v,n);float grip_=mn(1,.32f+in*9)*(i>=KnL&&F.t>.35f?.30f:1);F.o[i]=F.p[i]-t*(1-grip_*(slack>0?.35f:.62f))-n*(-dot(v,n)*.08f);}if(const Trunk*k=it==0?nearTrunk(F.p[i].x,F.p[i].z,-.2f):nullptr){float x=F.p[i].x-k->x,y_=F.p[i].z-k->z,q=mx(.01f,len(x,y_)),r=k->r-.2f+fat[i];if(q<r){
     // Depenetration must not become a fresh impulse on the next substep.
     V3 move{x*(r/q-1),0,y_*(r/q-1)};F.p[i]=F.p[i]+move;F.o[i]=F.o[i]+move;
    }}}}
   // A joint projection can turn horizontal recoil into a whole-body launch.
   // Preserve spin and individual joint motion, limiting only upward drift.
   float up=0;for(int i=0;i<pointsN;i++)up+=(F.p[i].y-F.o[i].y)/pointsN;
   float excess=up-h*(F.t<.2f?.88f:.16f);
   if(excess>0)for(int i=0;i<pointsN;i++)F.o[i].y+=excess;
  }
  float move=0;for(int i=0;i<pointsN;i++)move=mx(move,size(F.p[i]-F.o[i])/h);F.calm=move<.22f?F.calm+dt:0;standUp(F,z);
  if(F.t<.065f){float k=F.t/.065f;k=k*k*(3-2*k);V3 slide_=z.b[Hips].p-F.from[Hips].p;for(int b=0;b<bonesN;b++)z.b[b].q=slerp(F.from[b].q,z.b[b].q,k);(void)slide_;}
  if(F.headHit&&F.t<.34f){
   // Fast extension then a slack return. Keep the head attached to the neck.
   float shock=sm(0,.046f,F.t)*(1-sm(.055f,.20f,F.t));
   float settle=sm(.08f,.18f,F.t)*(1-sm(.18f,.34f,F.t));
   Q q=spin({1,0,0},-.46f*shock+.24f*settle)*spin({0,1,0},F.spinHit*.45f*shock);
   z.b[Neck].q=z.b[Neck].q*near_(Q(),q,.43f);
   z.b[Head].p=z.b[Neck].at((z.J[Head]-z.J[Neck])*z.tall);
   z.b[Head].q=z.b[Head].q*q;
  }
  if(speak&&F.hush<=0&&F.t>.2f){float in=0;for(int i:{(int)HipL,(int)HipR,(int)ShL,(int)ShR})if(F.p[i].y<F.h[i]+fat[i]*z.tall+.02f)in++;if(in>=2){speak(3,z,1);F.hush=1;}}
  if((F.calm>.45f&&F.t>1.f)||F.t>5.5f){z.s=Lying;z.fall=-1;F.on=false;}}
 for(auto&z:zed)if(z.s==Lying||z.s==Piece){z.rest+=dt;z.away=len(z.p.x-player.x,z.p.z-player.z);if(z.s==Piece||!z.mind.on){if(z.rest>75||(z.away>95&&z.rest>6)||(z.s==Piece&&z.rest>12&&z.away>28))z.s=Gone;}}
 // Keep the 52 most recent settled bodies, even if the player doubles back.
 int lying=0;Zed*old=nullptr;
 for(auto&z:zed)if(z.s==Lying&&z.mind.on){++lying;if(!old||old->rest<z.rest)old=&z;}
 if(lying>52)old->s=Gone;
}
// Near a target the view turns a little slower, so a small hand movement is enough.
static float clinging=1;static float cling(){return on?clinging:1;}
static void feel(float dt){float a=cos(player.yaw),b=sin(player.yaw),e=cos(player.pitch),f=sin(player.pitch),best=9;V3 d{b*e,f,-a*e},o{player.x,eyeHeight,player.z};for(auto&z:zed){if(z.s<Chase||z.s>Swipe||z.away>45)continue;for(int k:{(int)Head,(int)Chest}){V3 t=z.b[k].p+V3{0,k==Head?.07f:.12f,0}-o;float l=mx(.5f,size(t)),c=clamp(dot(t,d)/l,-1,1);best=mn(best,__builtin_sqrtf(mx(0,1-c*c))*l*(c>0?1:9));}}
 float want=best<.55f?mix(.81f,1.f,sm(.12f,.55f,best)):1;clinging+=(want-clinging)*(1-exp(-dt*18));}
// ---- Rounds through bodies ------------------------------------------------------------
struct Hit{int who,bone;float far;V3 at,n;float worth;bool head;};
static bool ball(V3 o,V3 d,V3 a,V3 b,float r,float&far){ // the ray against a rounded rod
 V3 u=b-a,w=o-a;float uu=dot(u,u),du=dot(d,u),dw=dot(d,w),uw=dot(u,w),D=mx(1e-6f,uu-du*du),s=clamp((uw-du*dw)/D,0,1),t=mx(0,dot(a+u*s-o,d));V3 c=o+d*t-(a+u*s);float q=dot(c,c);if(q>r*r)return false;far=mx(0,t-__builtin_sqrtf(r*r-q));return true;}
static void burst(Zed&,V3);static void hurt_(Zed&,int,V3,V3,float,float);
// Only guest hitscan queries can supply earlier bone transforms. Damage,
// severed limbs and effects still belong to the current zombie.
static const Pose* (*shotPose)(int)=nullptr;
static bool through(const Zed&z,V3 o,V3 d,float most_,Hit&h,const Pose* prior=nullptr){
 const Pose* pose=prior?prior:z.b;
 V3 mid=(pose[Hips].p+pose[Head].p)*.5f;float t=dot(mid-o,d);if(t<-1||t>most_+1||size(o+d*t-mid)>1.25f)return false;float s=z.tall,f;h.far=most_;bool got=false;auto rod=[&](int bone,V3 a,V3 b,float r,float worth,bool head){if(lost(z,bone))return;if(ball(o,d,a,b,r*s+mn(.045f,.0018f*t),f)&&f<h.far){h.far=f;h.bone=bone;h.worth=worth;h.head=head;got=true;}};
 rod(Head,pose[Head].p+pose[Head].q.turn({0,.03f,.01f}),pose[Head].p+pose[Head].q.turn({0,.10f*z.tall,.025f*z.tall}),.115f,9,true);rod(Neck,pose[Neck].p,pose[Head].p,.065f,2.2f,false);float chest=mx(1,z.sh.shoulders),waist=mx(1,z.sh.hips)+z.sh.belly+3.f*mx(0,z.sh.fat[0]);chest+=2.2f*mx(0,z.sh.fat[1]);
 rod(Chest,pose[Chest].p,(pose[LUp].p+pose[RUp].p)*.5f,.165f*chest,1,false);
 rod(Hips,pose[Hips].p,pose[Chest].p,.145f*waist,.9f,false);
 for(int k=0;k<2;k++){int a=k?RUp:LUp,t_=k?RThigh:LThigh;rod(a,pose[a].p,pose[a+1].p,.058f,.5f,false);rod(a+1,pose[a+1].p,pose[a+2].p,.045f,.4f,false);rod(t_,pose[t_].p,pose[t_+1].p,.085f,.6f,false);rod(t_+1,pose[t_+1].p,pose[t_+2].p,.060f,.5f,false);}
 if(got){h.at=o+d*h.far;h.n=d*-1;
  if(prior)h.at=z.b[h.bone].p+z.b[h.bone].q.turn(pose[h.bone].q.back().turn(h.at-pose[h.bone].p));
 }return got;}
static int heads=0;static float lastHit=9;
// Aggregate pellets and penetrations until the sound pass. A subsequent
// body hit from the same shot must not erase a headshot.
struct Response{
 enum Result{None,Body,Kill,Headshot};
 Result marker=None;
 float life=0,duration=0;
 int count=0,kills=0,heads=0,chain=0,best=0;float window=0;
 void confirm(Result result){
  // A pellet or an automatic follow-up must not erase a killing hit.
  if(result<marker&&life>duration*.40f)return;
  marker=result;
  duration=life=result==Headshot?.265f:result==Kill?.205f:.145f;
 }
 void hit(bool dead,bool head){
  ++count;if(!dead)return;
  ++kills;heads+=head;chain=window>0?chain+1:1;
  window=2.45f;best=std::max(best,chain);
 }
 void finish(float dt){
  window=mx(0,window-dt);if(window<=0)chain=0;
  life=mx(0,life-dt);
  if(life==0)marker=None;
  if(!count)return;
  confirm(heads?Headshot:kills?Kill:Body);
  if(foley::mission.load()){
   // A tight mechanical return, pitched up slightly across a streak.
   // Aggregate pellets and penetrations, capped at two cues per frame.
   float lift=mn(1.f,mx(0.f,(chain-1)*.20f));
   if(kills&&(heads||chain>1))
    foley::send(heads?foley::Bolt:foley::Brass,.13f+.10f*lift,1.01f+.22f*lift,0,.3f,foley::Guns,3,.068f);
   // One tactile close layer behind the shot, never a UI beep.
   foley::send(heads?foley::HitBone:kills?foley::Thud:foley::Flesh,
    heads?.70f:kills?.56f:.36f,heads?1.31f+.12f*lift:kills?.81f+.10f*lift:1.09f,0,.15f,foley::Guns,4,.022f);
  }
  count=kills=heads=0;
 }
};
static Response response;
static void (*bleed)(V3,V3,float)=nullptr;
static void ruin(Zed&z,int bone,V3 at_,V3 d,float left); // gore.h
static void wound(Zed&z,int bone,V3 at_,float r){V3 l=z.b[bone].q.back().turn(at_-z.b[bone].p)*(1/z.tall)+z.J[bone];
 z.soak=mn(1,z.soak+(armed::now==3?.075f:armed::now==1||armed::now==4?.15f:.20f)); // every round leaves the clothes wetter
 // At the top level a round leaves a real hole, and the next one beside it a larger one.
 if(goreLevel>=3){bool trunk=bone<=Chest||bone==LClav||bone==RClav;float most_=trunk?.150f:bone==Head?.075f:.060f;r=(trunk?.074f:.050f)*(armed::now==3?1.25f:armed::now==1||armed::now==4?.86f:1.f)*any(.88f,1.12f);
  for(int k=0;k<z.wounds;k++){V3 o=z.w[k].at-l;if(size(o)<z.w[k].r*.75f+.02f){z.w[k].at=lerp(z.w[k].at,l,.30f);z.w[k].r=mn(most_,__builtin_sqrtf(z.w[k].r*z.w[k].r+r*r*.75f));return;}}
  r=mn(r,most_);}
z.w[z.wounds<4?z.wounds:int(dice.next()*3.99f)]={l,r};if(z.wounds<4)z.wounds++;}
// A shot along d. It goes on through the first bodies, weaker each time, and
// comes back with how far it got before the world, or a body, stopped it.
static float shot(V3 o,V3 d,float reach_,bool rifle){
 if(!on)return reach_;
 // In a packed line keep the nearest impacts, regardless of spawn order.
 Hit h[12];int n=0,far=0;
 for(int i=0;i<most;i++){
  auto& z=zed[i];if(z.s==Gone||z.s==Piece||z.mind.friendId>=0)continue;
  Hit q;q.who=i;
  if(!through(z,o,d,n==12?h[far].far:reach_,q,shotPose?shotPose(i):nullptr))continue;
  if(n<12){h[n]=q;if(q.far>h[far].far)far=n;++n;}
  else{h[far]=q;for(int j=0;j<n;j++)if(h[j].far>h[far].far)far=j;}
 }
 if(!n)return reach_;
 std::sort(h,h+n,[](const Hit&a,const Hit&b){return a.far<b.far;});
 // Count the first body too. Only aligned hits before the traced surface qualify.
 const auto& build=gifts::party[gifts::owner];
 const bool upgraded=gifts::running&&build.has(gifts::Piercing);
 const int pass=(rifle?4:2)+(upgraded?int(build.val(gifts::Piercing)):0);
 const float retention=upgraded?build.alt(gifts::Piercing):(rifle?.70f:.62f);
 float left=rifle?1:.80f;
 for(int i=0;i<n&&i<pass;i++){Zed&z=zed[h[i].who];auto&q=h[i];if(goreLevel)wound(z,q.bone,q.at,q.head?any(.055f,.085f):any(.040f,.070f));if(bleed)bleed(q.at,d,left*(q.head?1.5f:1));
  float scale=(gifts::damage&&z.s<=Swipe)?gifts::damage(q.who):1.f;
  hurt_(z,q.bone,q.at,d,left,scale);
  if(z.s==Falling||z.s==Lying){if(z.fall>=0){Fall&F=fall[z.fall];for(int j=0;j<pointsN;j++){float k=exp(-sq(size(F.p[j]-q.at)/.25f));F.o[j]=F.o[j]-d*(k*left*F.previousStep*2.2f);}F.calm=0;}if(goreLevel>=3)ruin(z,q.bone,q.at,d,left);continue;}
  float prior=z.hp;z.hp-=scale*left*q.worth*(rifle?armed::harmNow:armed::harmNow*1.21f);lastHit=0;z.stun=mx(z.stun,rifle?.22f:.16f);
  float force=armed::now==3?1.40f:armed::now==2?1.19f:armed::now==1?.84f:1.f;
  if(z.mind.on&&armed::rune(2)){force+=.45f;z.stun=mx(z.stun,.37f);}
  if(z.kick.age>=.045f){
   reactToHit(z,q.bone,q.at,d,left*force);
   V3 out=z.kick.dir;z.v=z.v-out*mn(0,dot(z.v,out))+out*(.94f*z.kick.power);
  }
  if(q.bone>=LThigh)z.limp=mn(.75f,z.limp+.3f);
  if(z.mind.on){
   if(q.head)z.hp=0;
   
   if(q.bone>=LThigh)z.stun=mx(z.stun,.44f);
   if(z.hp>0&&speak)speak(5,z,1);
   foley::send(q.head?foley::HitBone:foley::Flesh,.52f,q.head?1.3f:.9f,0,mn(24,z.away),foley::Dead,2);
   if(!q.head)foley::send(foley::Cloth,.32f,.85f,0,mn(16,z.away),foley::Dead,1);
  }
  if(gifts::running&&!gifts::client)gifts::party[gifts::owner].recordDamage(prior,z.hp);
  response.hit(z.hp<=0,q.head);
  if(z.hp<=0){if(q.head)z.veil=elapsed,heads++,burst(z,d);drop(h[i].who,q.at,d,left*(z.mind.on&&armed::now==3?1.95f:1.f)*(rifle?q.head?3.4f:4.2f:q.head?2.2f:2.8f),q.head);if(speak&&dice.next()<.6f)speak(2,z,1);}
  if(goreLevel>=3)ruin(z,q.bone,q.at,d,left);
  if(gifts::impact)gifts::impact(q.who,q.head,prior-z.hp,{q.at,q.n,q.bone});
  left*=retention;}
 return h[(n<pass?n:pass)-1].far+(n<pass?1e9f:0);}
static void swat(){ // the butt of the rifle: everyone close in front is thrown back
 if(!on)return;V3 f{(float)sin(player.yaw),0,-(float)cos(player.yaw)};int k=0;for(int i=0;i<most&&k<5;i++){auto&z=zed[i];if(z.s<Chase||z.s>Swipe||z.mind.friendId>=0)continue;V3 d=z.p-V3{player.x,feet,player.z};float l=len(d.x,d.z);if(l>2.2f||absf(d.y)>1.6f||(d.x*f.x+d.z*f.z)<l*.45f)continue;k++;float prior=z.hp;z.hp-=60;
  if(gifts::running&&!gifts::client){
   auto& b=gifts::self();b.recordDamage(prior,z.hp);
   if(z.hp<=0)++b.total; // Swats bypass the weapon progression queue.
  }
  V3 at_=z.b[Chest].p;z.v=z.v+f*5.5f;z.stun=.6f;z.s=Chase;z.t=-.7f;z.flinch.hit({-7,any(-4,4),any(-2,2)});response.hit(z.hp<=0,false);if(z.hp<=0)drop(i,at_,f,5.f);lastHit=0;}}
}
