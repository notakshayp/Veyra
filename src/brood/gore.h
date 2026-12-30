#pragma once
// What a round does to them. A wound is pressed into the flesh. A joint that has
// taken enough lets go, and what hung from it flies off with the speed it had.
// Blood leaves along the shot, falls, and stays on the ground, on the one who
// was hit and on whoever stood in the way.
namespace brood{
using armed::Bit;using armed::bit;using armed::any;
static float (*speak)(int,V3,float)=nullptr;static float onPlayer=0; // how much of it is on the player's own hands
static int endOf(const Body&B,int c){int e=c+1;while(e<B.nb){int p=B.parent[e];bool in_=false;for(int k=e;k>=0;k=k?B.parent[k]:-1){if(k==c){in_=true;break;}if(k<c)break;}(void)p;if(!in_)break;e++;}return e;} // a limb's bones follow one another
static bool lost(const Beast&z,int b){for(int k=0;k<z.cuts;k++)if(b>=z.cut[k].from&&b<z.cut[k].to)return true;return z.piece&&(b<z.keepA||b>=z.keepB);}
static V3 inside_(const Beast&z,int b,V3 world){return z.b[b].q.back().turn(world-z.b[b].p)*(1/z.tall)+bodies[z.body].J[b];}
static void stain(Beast&z,int b,V3 world,float r){int k=z.stains<6?z.stains++:int(z.dice()*5.99f);z.stain[k]={inside_(z,b,world),r};}
// ---- Where a line meets one of them ----
struct Meet{int who=-1,bone=0;float far=1e9f;V3 at;};
static bool meets(const Beast&z,V3 o,V3 d,float most_,float fat,Meet&h){
 auto&B=bodies[z.body];V3 c=z.b[0].p;float t=dot(c-o,d),R=B.high*z.tall*1.25f+.4f;if(t<-R||t>most_+R||size(o+d*mx(0,t)-c)>R)return false;bool got=false;float f;
 for(auto&q:B.flesh){if(q.cut||mx(q.r0,q.r1)<.009f||lost(z,q.bone))continue;Pose P=z.b[q.bone];V3 J=B.J[q.bone];float w=mx(q.flat.x,q.flat.y);if(horde::ball(o,d,P.at((q.a-J)*z.tall),P.at((q.b-J)*z.tall),(.5f*(q.r0+q.r1)*mn(w,1.15f)+q.swell*.5f)*z.tall+fat+.012f+mn(.09f,.0032f*mx(0,t)),f)&&f<most_&&f<h.far){h.far=f;h.bone=q.bone;got=true;}}
 if(got)h.at=o+d*h.far;return got;}
// ---- Blood in the air ----
static void drop_(V3 p,V3 v,float s){Bit&b=bit(1,p,v,any(.9f,1.9f),s);b.fall=9.8f;b.drag=.35f;b.length=clamp(size(v)*.016f,.012f,.085f);b.r=.115f;b.g=.0045f;b.b=.0035f;b.a=.96f;b.spin=7;} // spin 7 marks what may stain the ground
// What has soaked into the ground is never taken back: by the end the way he
// came can be read from it. The small drops make room for others, the pools do not.
struct Pool{V3 p,n;float size,most,turn;};static std::vector<Pool> pools;static size_t dropAt=0;
static void splat(V3 p,V3 n,float s,float most=0){Pool q{p,n,s,mx(s,most),any(0,6.28f)};if(q.most<.16f){static std::vector<size_t> small;if(small.size()<700){small.push_back(pools.size());pools.push_back(q);}else{size_t k=small[dropAt++%700];if(k<pools.size()&&pools[k].most<.16f)pools[k]=q;else pools.push_back(q);}}else if(pools.size()<9000)pools.push_back(q);}
static void soaked(std::vector<float>&fx){static std::vector<std::pair<float,int>> near_;near_.clear();for(size_t i=0;i<pools.size();i++){auto&q=pools[i];float d=len(q.p.x-player.x,q.p.z-player.z);if(d<75&&q.size*420>d)near_.push_back({d/(.35f+q.size),(int)i});}size_t n=near_.size()<340?near_.size():340;std::partial_sort(near_.begin(),near_.begin()+n,near_.end());
 for(size_t i=n;i-->0;){auto&q=pools[near_[i].second];for(float v:{q.p.x,q.p.y,q.p.z,q.size,q.n.x,q.n.y,q.n.z,5.f,.026f,.0014f,.0013f,.98f,q.turn,0.f,0.f,0.f})fx.push_back(v);}}
static V3 leaning(V3 p){float e=.15f;return unit({ground(p.x-e,p.z)-ground(p.x+e,p.z),2*e,ground(p.x,p.z-e)-ground(p.x,p.z+e)});}
static void spray(V3 p,V3 d,float much,int not_){ // out along the shot, some of it back
 V3 x=unit(cross(absf(d.y)<.9f?V3{0,1,0}:V3{1,0,0},d)),y=cross(d,x);int n=int(26*much);for(int i=0;i<n;i++){float a=any(0,6.28f),w=any(0,1);w=w*w*.75f;bool back_=i%5==4;V3 v=(d*(back_?-.45f:1)+x*(w*(float)cos(a))+y*(w*(float)sin(a)))*(any(1.5f,back_?3.5f:9.5f)*(.7f+.3f*much))+V3{0,any(0,1.8f),0};drop_(p,v,any(.0022f,.0068f)*(.8f+.35f*much));}
 for(int i=0;i<int(3+3*much);i++){Bit&b=bit(0,p+d*any(0,.12f),d*any(.5f,3.2f)*much+V3{any(-.6f,.6f),any(-.2f,.7f),any(-.6f,.6f)},any(.25f,.60f),any(.03f,.07f)*much);b.grow=any(.35f,.8f);b.drag=5;b.fall=1.2f;b.r=.105f;b.g=.007f;b.b=.006f;b.a=any(.35f,.65f);b.spin=any(-2,2);}
 for(int i=0;i<int(4*much);i++){Bit&b=bit(2,p,d*any(1,5)+V3{any(-2,2),any(.5f,3.5f),any(-2,2)},any(.8f,1.6f),any(.006f,.017f));b.fall=9.8f;b.spin=any(-9,9);b.r=.14f;b.g=.012f;b.b=.010f;b.a=1;} // scraps
 // Whoever is within reach of it wears it.
 for(int k=0;k<most;k++){Beast&z=beast[k];if(!z.here||k==not_)continue;V3 to=z.b[0].p+V3{0,.2f,0}-p;float l=size(to);if(l>3.6f)continue;int tries=int((l<1.4f?5:3)*mn(1.6f,much)+.5f);for(int i=0;i<tries;i++){V3 way=i&1?unit(unit(to)+V3{any(-.45f,.45f),any(-.45f,.55f),any(-.45f,.45f)}):unit(d+x*any(-.6f,.6f)+y*any(-.6f,.6f));if(dot(way,d)<-.25f&&l>.9f)continue;Meet h;if(meets(z,p,way,3.6f,.02f,h)&&h.far>.02f)stain(z,h.bone,h.at,any(.07f,.15f)*(1.25f-.24f*h.far)*(.7f+.4f*much));}}
 V3 me{player.x-p.x,eyeHeight-.35f-p.y,player.z-p.z};float l=size(me);if(l<2.4f)onPlayer=mn(1,onPlayer+.16f*much*(1-l/2.4f)*(1.1f-dot(unit(me),d)*-.6f));}
// ---- What comes off ----
static int loose_(const Beast&z,int c,int e,V3 v,V3 turn){int k=-1;for(int i=0;i<most;i++)if(!beast[i].here){k=i;break;}if(k<0)for(int i=0;i<most;i++)if(beast[i].piece&&(k<0||beast[i].age>beast[k].age))k=i;if(k<0)return -1;Beast&q=beast[k];if(q.here)alive--;q=z;alive++;q.piece=true;q.keepA=c;q.keepB=e;q.cuts=0;q.v=v;q.turning=turn;q.age=0;q.fresh=true;q.rests=false;q.dead=true;q.fall=-1;q.pump=0;q.root=bodies[z.body].J[c];return k;}
static void cry_(int kind,V3 p,float gain,float rate){float x=p.x-player.x,y=p.z-player.z,c=cos(player.yaw),s=sin(player.yaw);foley::send(kind,gain,rate,c*x+s*y,s*x-c*y);}
static float voiceOf(const Beast&z){return .84f*(.88f+.28f*((z.luck>>5&255)/255.f));}
static void sever(Beast&z,int c,V3 d,float force,bool flies=true){
 auto&B=bodies[z.body];int e=endOf(B,c);if(lost(z,c)||z.cuts>=5)return;V3 at=z.b[c].p;cry_(foley::Rip,at,.62f,any(.85f,1.15f));if(flies){V3 w=d*(force*any(.7f,1.3f))+V3{any(-.8f,.8f),any(1.2f,3.2f),any(-.8f,.8f)}+z.v*.6f;loose_(z,c,e,w,V3{any(-1,1),any(-1,1),any(-1,1)}*any(5,13));}
 z.cut[z.cuts++]={c,e};z.pump=mx(z.pump,2.6f);z.pumpAt=c;spray(at,unit(d+V3{0,.35f,0}),1.3f,int(&z-beast));}
static void burst(Beast&z,V3 d){ // the head
 auto&B=bodies[z.body];int c=B.head;if(lost(z,c))return;cry_(foley::Rip,z.b[c].p,.75f,.8f);V3 at=z.b[c].p+z.b[c].q.turn({0,.06f*z.tall,.02f});if(B.jaw>=0&&any(0,1)<.75f)loose_(z,B.jaw,B.jaw+1,d*any(1,3)+V3{any(-1.5f,1.5f),any(1.5f,3.5f),any(-1.5f,1.5f)},V3{any(-1,1),any(-1,1),any(-1,1)}*14);
 z.cut[int(mn(4,z.cuts))]={c,endOf(B,c)};z.cuts=mn(5,z.cuts+1);z.pump=3.4f;z.pumpAt=c;spray(at,d,2.4f,int(&z-beast));spray(at,unit(V3{any(-.5f,.5f),1,any(-.5f,.5f)}),1.2f,int(&z-beast));
 for(int i=0;i<16;i++){Bit&b=bit(2,at,d*any(.5f,5)+V3{any(-3,3),any(.5f,4.5f),any(-3,3)},any(1,2.2f),any(.010f,.028f));b.fall=9.8f;b.spin=any(-11,11);bool bone_=i%3==0;b.r=bone_?.42f:.13f;b.g=bone_?.33f:.010f;b.b=bone_?.24f:.010f;b.a=1;}}
// The view slows a little as it passes over one: on a trackpad that is the
// difference between hunting for them and hitting them.
static float clinging=1;static void feel(float dt){float a=cos(player.yaw),b=sin(player.yaw),e=cos(player.pitch),f=sin(player.pitch),best=9;V3 d{b*e,f,-a*e},o{player.x,eyeHeight,player.z};for(auto&z:beast){if(!z.here||z.dead||z.piece||z.away>48)continue;auto&B=bodies[z.body];for(int k:{B.head,B.spine[B.spineN-1],0}){V3 t=z.b[k].p-o;float l=mx(.5f,size(t)),c=clamp(dot(t,d)/l,-1,1);best=mn(best,__builtin_sqrtf(mx(0,1-c*c))*l*(c>0?1:9)-0);}}
 float want=best<.60f?mix(.50f,1.f,sm(.10f,.60f,best)):1;clinging+=(want-clinging)*(1-exp(-dt*18));}
// ---- Falling: every joint a weight, every bone a rope ----
constexpr int fallsN=28,ptsN=boneMax+12;struct Tie{unsigned char a,b;float l;bool only;};struct Fall{bool on=false;int who=-1,n=0,pts=0;float t=0,calm=0;V3 p[ptsN],o[ptsN],rest[ptsN];unsigned char of[ptsN];short main_[boneMax],second[boneMax];bool in_[boneMax];Tie tie[ptsN*4];Q local[boneMax];float h[ptsN],r[ptsN];};
static Fall falling[fallsN];
static void fell(int who,V3 at,V3 d,float force){
 Beast&z=beast[who];auto&B=bodies[z.body];int f=-1;for(int i=0;i<fallsN;i++)if(!falling[i].on){f=i;break;}if(f<0){f=0;for(int i=1;i<fallsN;i++)if(falling[i].t>falling[f].t)f=i;beast[falling[f].who].fall=-1;beast[falling[f].who].rests=true;}
 Fall&F=falling[f];F.on=true;F.who=who;F.t=F.calm=0;F.n=F.pts=0;z.fall=f;z.dead=true;z.rests=false;const float S=z.tall;int at_[boneMax];for(int i=0;i<B.nb;i++){at_[i]=-1;F.in_[i]=!B.finger[i]&&i!=B.jaw;F.main_[i]=F.second[i]=-1;F.local[i]=i?z.b[B.parent[i]].q.back()*z.b[i].q:Q();}
 auto put=[&](int bone,V3 rest,V3 now_,float r){int k=F.pts++;F.of[k]=(unsigned char)bone;F.rest[k]=rest;F.p[k]=now_;V3 v=z.v*.8f;float n=exp(-sq(size(now_-at)/(.30f*B.leg+.15f)));const float up_=clamp((now_.y-z.p.y)/(B.high*S));v=v+d*(force*n*.75f)+V3{d.x,0,d.z}*(force*.62f*up_*up_+.9f*up_)+V3{any(-.3f,.3f),any(-.1f,.2f),any(-.3f,.3f)};F.o[k]=now_-v*(1/60.f);F.r[k]=r*S;return k;};
 for(int i=0;i<B.nb;i++)if(F.in_[i]){float r=.012f;for(auto&q:B.flesh)if(!q.cut&&q.bone==i)r=mx(r,.80f*mx(q.r0,q.r1));at_[i]=put(i,B.J[i],z.b[i].p,r);}
 auto tie=[&](int a,int b,bool only,float k=1){if(a<0||b<0||F.n>=ptsN*4)return;F.tie[F.n++]={(unsigned char)a,(unsigned char)b,size(F.rest[a]-F.rest[b])*S*k,only};};
 for(int i=0;i<B.nb;i++)if(F.in_[i]){int kids[8],n=0;for(int j=i+1;j<B.nb&&n<8;j++)if(F.in_[j]&&B.parent[j]==i)kids[n++]=j;
   if(!n){V3 tip=B.J[i]+(i==B.head?V3{0,.13f,.02f}:unit(B.J[i]-B.J[B.parent[i]>0?B.parent[i]:0])*.07f);for(auto&l:B.limbs)if(l.b[2]==i)tip=l.tip;F.main_[i]=(short)put(i,tip,z.b[i].at((tip-B.J[i])*S),i==B.head?.07f:.012f);tie(at_[i],F.main_[i],false);}
   for(int a=0;a<n;a++){tie(at_[i],at_[kids[a]],false);for(int b=0;b<a;b++)tie(at_[kids[a]],at_[kids[b]],false);}
   if(n){int best=0;for(int a=1;a<n;a++)if(size(B.J[kids[a]]-B.J[i])>size(B.J[kids[best]]-B.J[i]))best=a;F.main_[i]=(short)at_[kids[best]];float w=0;for(int a=0;a<n;a++)if(a!=best){float c=size(cross(unit(B.J[kids[a]]-B.J[i]),unit(B.J[kids[best]]-B.J[i])));if(c>w)w=c,F.second[i]=(short)at_[kids[a]];}if(w<.35f)F.second[i]=-1;}
   int g=i?B.parent[i]:-1;if(g>=0&&F.main_[i]>=0)tie(at_[g],F.main_[i],true,(i==B.neck[0]||i==B.neck[1]||i==B.head)?.90f:[&]{for(auto&l:B.limbs)if(i==l.b[1])return .90f;return .62f;}());}
 for(int k=0;k<B.spineN;k++)if(k)tie(at_[B.spine[k-1]>0?B.parent[B.spine[k-1]]:0],at_[B.spine[k]],true,.90f);if(B.spineN)tie(at_[0],at_[B.spine[B.spineN-1]],true,.92f);if(B.spineN)for(auto&l:B.limbs){tie(at_[B.spine[B.spineN-1]],at_[l.b[1]],true,.78f);tie(at_[0],at_[l.b[2]],true,.80f);}} // a body does not fold shut
static void bodiesFall(float dt){
 for(auto&F:falling){if(!F.on)continue;Beast&z=beast[F.who];auto&B=bodies[z.body];const float S=z.tall;F.t+=dt;for(int i=0;i<F.pts;i++)F.h[i]=standOn(F.p[i].x,F.p[i].z,F.p[i].y);const int sub=3;float h=dt/sub;
  for(int s=0;s<sub;s++){V3 mean;for(int i=0;i<F.pts;i++)mean=mean+(F.p[i]-F.o[i])*(1.f/F.pts);for(int i=0;i<F.pts;i++){V3 v=lerp(F.p[i]-F.o[i],mean,F.t<.8f?.03f:.015f)*.9985f;F.o[i]=F.p[i];F.p[i]=F.p[i]+v+V3{0,-9.8f*h*h,0};}
   for(int it=0;it<6;it++){for(int j=0;j<F.n;j++){auto&t=F.tie[j];V3 e=F.p[t.b]-F.p[t.a];float l=mx(1e-4f,size(e));if(t.only&&l>=t.l)continue;V3 c=e*((l-t.l)/l*.5f*(t.only?.45f:1));F.p[t.a]=F.p[t.a]+c;F.p[t.b]=F.p[t.b]-c;}
    for(int i=0;i<F.pts;i++){float in=F.h[i]+F.r[i]-F.p[i].y;if(in>0){F.p[i].y+=in;V3 v=F.p[i]-F.o[i];float g=mn(1,(F.t>.35f&&F.r[i]<.030f?.10f:.42f)+in*(F.r[i]<.030f?3.f:12.f));F.o[i].x=F.p[i].x-v.x*(1-g);F.o[i].z=F.p[i].z-v.z*(1-g);F.o[i].y=F.p[i].y-mx(-.0004f,mn(0,v.y));}}}}
  float move=0;for(int i=0;i<F.pts;i++)move=mx(move,size(F.p[i]-F.o[i])/h);F.calm=move<.25f?F.calm+dt:0;
  int at_[boneMax];for(int i=0;i<B.nb;i++)at_[i]=-1;for(int i=0;i<F.pts;i++)if(at_[F.of[i]]<0)at_[F.of[i]]=i;
  for(int i=0;i<B.nb;i++){int p=B.parent[i];Q from=i?z.b[p].q*F.local[i]:z.b[0].q;V3 here=i?z.b[p].at((B.J[i]-B.J[p])*S):F.p[at_[0]];if(!F.in_[i]){z.b[i]={here,from};continue;}int m=F.main_[i],w=F.second[i];here=F.p[at_[i]];V3 r1=unit(F.rest[m]-B.J[i]),d1=unit(F.p[m]-here);Q q;if(w>=0){V3 r2=unit(cross(r1,F.rest[w]-B.J[i])),d2=unit(cross(d1,F.p[w]-here));q=armed::man::fromAxes(d1,d2,cross(d1,d2))*armed::man::fromAxes(r1,r2,cross(r1,r2)).back();}else q=armed::man::arc(from.turn(r1),d1)*from;z.b[i]={here,q};}
  z.p=z.b[0].p;z.p.y=F.h[at_[0]];if((F.calm>.4f&&F.t>.9f)||F.t>5){F.on=false;z.fall=-1;z.rests=true;z.away=0;{V3 c=(z.b[0].p+z.b[B.spine[B.spineN-1]].p)*.5f;c.y=standOn(c.x,c.z,c.y);splat(c,leaning(c),.12f,any(.80f,1.25f));for(int k=0;k<z.cuts;k++){V3 q=z.b[B.parent[z.cut[k].from]].p;q.y=standOn(q.x,q.z,q.y);splat(q,leaning(q),.08f,any(.35f,.7f));}}}}
 for(auto&z:beast)if(z.here&&z.piece&&!z.rests){z.v.y-=9.8f*dt;float turn=size(z.turning);V3 c=z.b[z.keepA].p,mid;int n=0;for(int i=z.keepA;i<z.keepB;i++)mid=mid+z.b[i].p,n++;mid=mid*(1.f/n);Q dq=turn>.01f?spin(z.turning,turn*dt):Q();V3 shift=z.v*dt;float low=9;for(int i=z.keepA;i<z.keepB;i++){z.b[i].p=mid+dq.turn(z.b[i].p-mid)+shift;z.b[i].q=dq*z.b[i].q;low=mn(low,z.b[i].p.y-.018f-standOn(z.b[i].p.x,z.b[i].p.z,z.b[i].p.y));}(void)c;if(z.age<1.2f&&any(0,1)<dt*30)drop_(z.b[z.keepA].p,z.v*.4f+V3{any(-.6f,.6f),any(0,.8f),any(-.6f,.6f)},any(.002f,.005f));
   if(low<0){for(int i=z.keepA;i<z.keepB;i++)z.b[i].p.y-=low;if(z.v.y<-1.2f)splat(z.b[z.keepA].p,leaning(z.b[z.keepA].p),any(.05f,.11f));z.v={z.v.x*.55f,z.v.y<-1?-z.v.y*.22f:0,z.v.z*.55f};z.turning=z.turning*.45f;if(size(z.v)<.35f&&turn<1.4f)z.rests=true;}z.p=z.b[z.keepA].p;}
 // Necks and stumps go on for a while, in beats, weaker each time.
 for(auto&z:beast){if(!z.here||z.pump<=0)continue;z.pump-=dt;float beat_=mx(0,(float)sin(z.age*11.f)),s=z.pump/3.4f;if(lost(z,z.pumpAt)&&any(0,1)<dt*95*beat_*(.4f+s)){int c=z.pumpAt,p=bodies[z.body].parent[c];V3 at=z.b[p].at((bodies[z.body].J[c]-bodies[z.body].J[p])*z.tall),d=unit(at-z.b[p].p);for(int i=0;i<3;i++)drop_(at,d*(any(1.2f,3.4f)*(.35f+s))+V3{any(-.35f,.35f),any(0,.5f),any(-.35f,.35f)}+z.v*.7f,any(.003f,.008f));}}
 for(auto&q:pools)if(q.size<q.most)q.size+=(q.most-q.size+.02f)*dt*.22f;
 for(auto&z:beast)if(z.here&&!z.dead&&!z.piece&&(z.crawl>0||z.pump>0||z.cuts)&&size(z.b[0].p-z.trail)>(z.crawl>0?.16f:.55f)){z.trail=z.b[0].p;V3 q=z.b[0].p+V3{any(-.1f,.1f),0,any(-.1f,.1f)};q.y=standOn(q.x,q.z,q.y);splat(q,leaning(q),z.crawl>0?any(.12f,.22f):any(.05f,.11f),z.crawl>0?.24f:0);} // it leaves a road behind it
 onPlayer=mx(0,onPlayer-dt*.012f);
 for(auto&z:beast)if(z.here&&z.dead){z.age+=z.piece||z.rests?dt:0;float d=len(z.p.x-player.x,z.p.z-player.z);if(z.rests&&(z.age>90||(d>90&&z.age>8))){z.here=false;alive--;}}}
// Drops that reach the ground stay there.
static void landed(){for(size_t i=0;i<armed::bits.size();){Bit&b=armed::bits[i];if(b.kind==1&&b.spin==7&&b.v.y<0){float g=ground(b.p.x,b.p.z);if(b.p.y<g+.01f){if(waterAt(b.p.x,b.p.z)<=g&&any(0,1)<.5f)splat({b.p.x,g,b.p.z},leaning(b.p),b.size*any(5.f,13.f));armed::bits[i]=armed::bits.back();armed::bits.pop_back();continue;}}i++;}}
// ---- A round ----
static int killed=0;static float lastHit=9;static bool lastKill=false;static void (*noticed)(V3,float)=nullptr;
static float shot(V3 o,V3 d,float reach_,bool rifle){
 static Meet h[10];int n=0;for(int i=0;i<most&&n<10;i++){Beast&z=beast[i];if(!z.here||z.piece)continue;Meet q;q.far=reach_;if(meets(z,o,d,reach_,0,q)){q.who=i;h[n++]=q;}}if(!n)return reach_;std::sort(h,h+n,[](const Meet&a,const Meet&b){return a.far<b.far;});float left=rifle?1:.8f;int pass=mn(n,rifle?3:1);
 for(int i=0;i<pass;i++){Beast&z=beast[h[i].who];auto&B=bodies[z.body];int b=h[i].bone;V3 at=h[i].at;float base=armed::harmNow*left;bool head=b==B.head||b==B.jaw,limb=false;int c=b;
  if(z.holes<4||true){int k=z.holes<4?z.holes++:int(z.dice()*3.99f);z.hole[k]={inside_(z,b,at),.034f*any(.8f,1.35f)};}stain(z,b,at,any(.09f,.16f)*1);
  z.joltAt=inside_(z,b,at);z.jolt=.030f*(head?1.1f:1);z.joltT=0;{V3 l=yawQ(z.yaw).back().turn(d);float k=(armed::harmNow/54)*left;z.flinch.hit(V3{-l.z*4.2f,any(-1,1)*2.4f+(at.x>z.p.x?1.f:-1.f)*1.2f,l.x*3.6f}*k);}
  spray(at,d,(head?1.5f:1.f)*(.75f+.25f*left),h[i].who);cry_(foley::Flesh,at,.48f,1);if(!z.dead&&any(0,1)<.5f)cry_(foley::PaleHurt,at,.55f,voiceOf(z));lastHit=0;lastKill=false;
  while(c>0&&B.finger[c])c=B.parent[c];if(c==B.arm[0]-1||c==B.arm[1]-1)c++;bool spine_=c==0||c==B.head||c==B.jaw;for(int k=0;k<B.spineN;k++)spine_|=c==B.spine[k];for(int k=0;k<B.neckN;k++)spine_|=c==B.neck[k];limb=!spine_;
  if(limb){z.worn[c]+=base*any(.8f,1.25f);float holds=c==B.arm[0]+2||c==B.arm[1]+2?50:88;if(z.worn[c]>holds)sever(z,c,d,any(1.5f,4.f)*left);}
  if(z.dead){if(z.fall>=0){Fall&F=falling[z.fall];for(int k=0;k<F.pts;k++)F.o[k]=F.o[k]-d*(exp(-sq(size(F.p[k]-at)/.22f))*left*.035f);F.calm=0;}else if(z.rests){fell(h[i].who,at,d,2.2f*left);}if(head&&any(0,1)<.6f)burst(z,d);left*=.62f;continue;}
  z.hp-=base*(head?4.2f:limb?.55f:1);z.stun=mx(z.stun,rifle?.20f:.14f);z.v=z.v*.45f+V3{d.x,0,d.z}*(left*.9f);z.jerk={any(-.5f,.5f),any(-.6f,.6f),any(-.6f,.6f)};z.jerkFor=.12f;z.jerkIn=-1;
  int legs=0;for(auto&l:B.limbs)legs+=lost(z,l.b[0])||lost(z,l.b[1]);if(B.limbs.size()<=2){if(legs&&z.crawl<=0&&z.hp>0){z.crawl=1;z.crawlFor=0;z.hp=mx(z.hp,90);z.pump=3;}}else if(legs>=(B.limbs.size()>4?4:2))z.hp=mn(z.hp,0);
  if(z.hp<=0){killed++;lastKill=true;if(head)burst(z,d);else cry_(foley::PaleDie,at,.6f,voiceOf(z));fell(h[i].who,at,d,(rifle?2.3f:1.6f)*left);}left*=.62f;}
 return h[pass-1].far+(n<pass?1e9f:0);}
static void blows(){V3 f{(float)sin(player.yaw),0,-(float)cos(player.yaw)};int k=0;for(int i=0;i<most&&k<5;i++){auto&z=beast[i];if(!z.here||z.dead||z.piece)continue;V3 d=z.p-V3{player.x,feet,player.z};float l=len(d.x,d.z);if(l>2.2f||absf(d.y)>1.8f||(d.x*f.x+d.z*f.z)<l*.4f)continue;k++;z.hp-=60;z.v=z.v+f*5;z.stun=.5f;lastHit=0;V3 at=z.b[bodies[z.body].spine[0]].p;spray(at,f,.6f,i);if(z.hp<=0){killed++;lastKill=true;fell(i,at,f,3.4f);}}}
static void still_(){for(auto&f:falling)f.on=false;onPlayer=0;pools.clear();}
static void ready_(){armed::struck=shot;armed::strike_=blows;armed::stains=soaked;}
}
