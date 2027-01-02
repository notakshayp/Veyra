#pragma once
// The soldier who carries the weapon. His legs and trunk follow recorded steps
// chosen by how fast and which way the walker goes; his feet are put on the real
// ground; his arms reach for the very weapon the player sees, held as recorded.
// His own space: x left, y up, z ahead. All places are kept from an anchor near him.
namespace armed{namespace man{
enum{Hip,Waist,Spine1,Spine2,Neck1,Neck2,Head,ArmL,ArmR=28,LegL=49,LegR=55,Pouch=61,Bones=69};
static float cableHold(){return raid::harnessGrip*(1-mx(aim,shouldered))*(1-sm(.02f,.58f,lift.x));}
enum{Clav,Up1,Up2,Fore1,Fore2,Hand,Finger};enum{Thigh1,Thigh2,Calf1,Calf2,Foot_,Toe_};
struct Piece{int mat,group,nv,ni,first,base;};struct Grip{V3 palm,his;int k[16];Q c[16];};
struct Feat{V3 v[13];Q q[6];}; // middle of the hips, then knee, ankle, toe and shoulder, elbow, wrist, left first; turns of hips, spine, chest, head, feet
struct Gait{std::string name;float time;V3 v;std::vector<float> d;float low,flat;Q mean[4];float speed()const{return size(v)*.87f;}};
constexpr int steps_=48,kinds=4,wide=63;
static std::vector<Piece> pieces_;static std::vector<Vert> vtx;static std::vector<unsigned> idx;static std::vector<Gait> gaits;static V3 bind[Bones];static Grip grip[2];static bool ready=false;
static float legLong=.8f;constexpr float handSize=.93f;
// Retarget once in bind space. Extend the legs above the boots, translating
// the entire upper body rigidly so that arm lengths and glove fits survive.
constexpr float extraLeg=.082f,headScale=.94f;
constexpr V3 eyeBind{0,1.71127f+extraLeg,.10428f};
constexpr V3 rightEyeBind{-.03250f*headScale,eyeBind.y,eyeBind.z};
static V3 stature(V3 p){
 p.y+=extraLeg*clamp((p.y-.30f)/.62f);
 return p;
}
static V3 headFit(V3 p){return eyeBind+(p-eyeBind)*headScale;}
static bool webbing(const Piece&p){return p.group==1&&p.mat==2;}
static Q fromAxes(V3 x,V3 y,V3 z){float m[3][3]={{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}},t=m[0][0]+m[1][1]+m[2][2];Q q;
 if(t>0){float s=__builtin_sqrtf(t+1)*2;q={(m[2][1]-m[1][2])/s,(m[0][2]-m[2][0])/s,(m[1][0]-m[0][1])/s,s/4};}
 else{int i=m[0][0]>m[1][1]?(m[0][0]>m[2][2]?0:2):(m[1][1]>m[2][2]?1:2),j=(i+1)%3,k=(i+2)%3;float s=__builtin_sqrtf(mx(1e-9f,m[i][i]-m[j][j]-m[k][k]+1))*2,o[4];o[i]=s/4;o[j]=(m[j][i]+m[i][j])/s;o[k]=(m[k][i]+m[i][k])/s;o[3]=(m[k][j]-m[j][k])/s;q={o[0],o[1],o[2],o[3]};}
 return q;}
static Q along(V3 z,V3 x){z=unit(z);x=x-z*dot(x,z);x=unit(x);return fromAxes(x,cross(z,x),z);} // z this way, x as near to that as it can be
static Q arc(V3 a,V3 b){a=unit(a);b=unit(b);float d=dot(a,b);if(d<-.9999f)return spin(cross(a,absf(a.x)<.8f?V3{1,0,0}:V3{0,1,0}),PI);V3 c=cross(a,b);Q q{c.x,c.y,c.z,1+d};float l=1/__builtin_sqrtf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);return{q.x*l,q.y*l,q.z*l,q.w*l};}
static float round_(float a){return a-TAU*fl(a/TAU+.5f);}
static float slant(Q q){return asin(clamp(q.turn({0,0,1}).y,-1,1));}
static Feat key(const Gait&g,int kind,int i){const float*f=&g.d[(size_t(kind)*steps_+size_t((i%steps_+steps_)%steps_))*wide];Feat o;for(int k=0;k<13;k++)o.v[k]={f[k*3],f[k*3+1],f[k*3+2]};for(int k=0;k<6;k++)o.q[k]={f[39+k*4],f[40+k*4],f[41+k*4],f[42+k*4]};return o;}
static Feat at(const Gait&g,int kind,float phase){
 float f=(phase-fl(phase))*steps_;int i=int(f);f-=i;Feat a[4];for(int k=0;k<4;k++)a[k]=key(g,kind,i-1+k);float h=f*f,c=h*f,w[4]={-.5f*c+h-.5f*f,1.5f*c-2.5f*h+1,-1.5f*c+2*h+.5f*f,.5f*c-.5f*h};Feat o;
 for(int k=0;k<13;k++){V3 s;for(int j=0;j<4;j++)s=s+a[j].v[k]*w[j];o.v[k]=s;}for(int k=0;k<6;k++)o.q[k]=slerp(a[1].q[k],a[2].q[k],f);return o;}
static Feat mix_(const Feat&a,const Feat&b,float t){if(t<=0)return a;if(t>=1)return b;Feat o;for(int k=0;k<13;k++)o.v[k]=lerp(a.v[k],b.v[k],t);for(int k=0;k<6;k++)o.q[k]=slerp(a.q[k],b.q[k],t);return o;}
static void close_();
static bool read(const std::string&dir){
 FILE*f=fopen((dir+"/soldier.bin").c_str(),"rb");if(!f)return false;char m[4];unsigned n[2];bool ok=fread(m,4,1,f)==1&&!memcmp(m,"SOL1",4)&&fread(n,8,1,f)==1&&n[0]<40&&n[1]==Bones;
 pieces_.assign(ok?n[0]:0,Piece());for(auto&p:pieces_){unsigned c[4]={};ok=ok&&fread(c,16,1,f)==1;p={(int)c[0],(int)c[1],(int)c[2],(int)c[3],0,0};}
 for(int b=0;b<Bones&&ok;b++){char s[16];ok=fread(s,16,1,f)==1&&fread(&bind[b],12,1,f)==1;}
 for(auto&h:grip){ok=ok&&fread(&h.palm,12,1,f)==1&&fread(&h.his,12,1,f)==1;for(int k=0;k<16&&ok;k++){ok=fread(&h.k[k],4,1,f)==1&&fread(&h.c[k],16,1,f)==1&&h.k[k]>=0&&h.k[k]<38;}}
 for(auto&p:pieces_){
  if(!ok)break;
  if(p.nv<1||p.ni<1||p.nv>1000000||p.ni>3000000){ok=false;break;}
  // The glasses share a material with the webbing but belong to the head.
  if(webbing(p)){ok=fseek(f,long(p.nv)*36+long(p.ni)*4,SEEK_CUR)==0;continue;}
  p.base=(int)vtx.size();p.first=(int)idx.size();vtx.resize(vtx.size()+p.nv);idx.resize(idx.size()+p.ni);ok=fread(&vtx[p.base],36,p.nv,f)==(size_t)p.nv&&fread(&idx[p.first],4,p.ni,f)==(size_t)p.ni;for(int i=0;i<p.ni;i++)idx[p.first+i]+=p.base;}
 fclose(f);if(!ok)return false;
 pieces_.erase(std::remove_if(pieces_.begin(),pieces_.end(),webbing),pieces_.end());
 for(auto&b:bind)b=stature(b);
 bind[Head]=headFit(bind[Head]);
 for(auto&v:vtx){
  V3 at=stature({v.x,v.y,v.z});
  float h=0;for(int j=0;j<4;j++)if(v.bone[j]==Head)h+=v.share[j]/255.f;
  at=lerp(at,headFit(at),h);
  v.x=at.x;v.y=at.y;v.z=at.z;
 }
 close_();f=fopen((dir+"/moves.bin").c_str(),"rb");if(!f)return false;unsigned h[3];ok=fread(m,4,1,f)==1&&!memcmp(m,"MOV1",4)&&fread(h,12,1,f)==1&&h[0]==9&&h[1]==kinds&&h[2]==steps_;
 for(unsigned i=0;i<(ok?h[0]:0);i++){Gait g;char s[17]={};ok=ok&&fread(s,16,1,f)==1&&fread(&g.time,4,1,f)==1&&fread(&g.v,12,1,f)==1;g.name=s;g.d.resize(size_t(kinds)*steps_*wide);ok=ok&&fread(g.d.data(),4,g.d.size(),f)==g.d.size();if(!ok)break;
  // Where the ankle is when the foot is flat, and how the foot points then.
  g.low=9;for(int k=0;k<kinds;k++)for(int j=0;j<steps_;j++){auto a=key(g,k,j);g.low=mn(g.low,mn(a.v[2].y,a.v[5].y));}float sum=0;int c=0;for(int k=0;k<kinds;k++)for(int j=0;j<steps_;j++){auto a=key(g,k,j);for(int s=0;s<2;s++)if(a.v[2+3*s].y<g.low+.012f){sum+=slant(a.q[4+s]);c++;}}g.flat=sum/mx(1,c);
  for(int q=0;q<4;q++){Q m=key(g,0,0).q[q];float x=0,y=0,z=0,w=0;for(int k=0;k<kinds;k++)for(int j=0;j<steps_;j++){Q a=key(g,k,j).q[q];float s=a.x*m.x+a.y*m.y+a.z*m.z+a.w*m.w<0?-1:1;x+=a.x*s;y+=a.y*s;z+=a.z*s;w+=a.w*s;}float l=1/__builtin_sqrtf(x*x+y*y+z*z+w*w);g.mean[q]={x*l,y*l,z*l,w*l};}
  gaits.push_back(g);}
 fclose(f);legLong=size(bind[LegL+Thigh1]-bind[LegL+Calf1])+size(bind[LegL+Calf1]-bind[LegL+Foot_]);return ok;}
// ---- One frame -----------------------------------------------------------------
struct Bend{V3 mid;Q upper,lower;V3 end;}; // two bones to a place, the joint between them leaning towards the pole
static Bend reach(V3 a,V3 to,V3 pole,V3 ba,V3 bm,V3 be,V3 bpole){
 float l1=size(bm-ba),l2=size(be-bm);V3 d=to-a;float r=size(d),most=(l1+l2)*.9985f,least=absf(l1-l2)*1.05f+.02f;V3 n=unit(d);if(r>most){r=most;}if(r<least)r=least;V3 end=a+n*r;V3 q=pole-n*dot(pole,n);q=size(q)>1e-4f?unit(q):unit(cross(n,V3{1,0,0}));
 float x=(l1*l1-l2*l2+r*r)/(2*r),h=__builtin_sqrtf(mx(0,l1*l1-x*x));V3 mid=a+n*x+q*h,hinge=cross(q,n);
 V3 bn=unit(be-ba),bq=bpole-bn*dot(bpole,bn),bh=cross(unit(bq),bn);return{mid,along(mid-a,hinge)*along(bm-ba,bh).back(),along(end-mid,hinge)*along(be-bm,bh).back(),end};}
}}
#include "hold.h"
namespace armed{namespace man{
struct Plant{V3 p;float yaw=0;float t=1,last=.3f;V3 from,to;float yaw0=0,yaw1=0;}; // where a standing foot rests, or is on its way to
// Where one recorded motion gives way to another there is a cut. The old motion
// is carried over it, and what is left between the two fades away.
struct Carry{V3 seen,went,rest;bool any=false;V3 go(V3 to,float dt,float most,float fade,bool anew){
 if(anew||!any){any=true;seen=to;went=rest={0,0,0};return to;}rest=rest*(float)exp(-dt*fade);V3 now_=to+rest,off=now_-(seen+went);float l=size(off);if(l>most){V3 fix=off*((l-most*.5f)/l);rest=rest-fix;now_=now_-fix;}went=now_-seen;seen=now_;return now_;}};
struct CarryQ{Q seen,rest;bool any=false;Q go(Q to,float dt,float most,float fade,bool anew){if(anew||!any){any=true;seen=to;rest=Q();return to;}rest=slerp(rest,Q(),1-exp(-dt*fade));Q now_=rest*to,d=seen*now_.back();float c=absf(d.w);if(c<cos(most*.5f)){rest=slerp(Q(),d,1-most*.5f/acos(mn(1,c)))*rest;now_=rest*to;}seen=now_;return now_;}};
static float floorAt(float x,float z,float near_){float g=inRock(x,z)?hollows::stand(x,z,near_).floor:ground(x,z);if(solidTop){float t=solidTop(x,z);if(t>g&&t<near_+.5f)g=t;}return absf(g-near_)>.55f?near_:g;}
static void put(float*o,Q q,V3 p,V3 b,float s=1){V3 c[3]={q.turn({s,0,0}),q.turn({0,s,0}),q.turn({0,0,s})};V3 t=p-(c[0]*b.x+c[1]*b.y+c[2]*b.z);float r[12]={c[0].x,c[1].x,c[2].x,t.x,c[0].y,c[1].y,c[2].y,t.y,c[0].z,c[1].z,c[2].z,t.z};memcpy(o,r,sizeof r);}
static Q yawQ(float yaw){return spin({0,1,0},PI-yaw);} // his front towards a heading
static Q nod(float up){return spin({1,0,0},-up);}
static bool wanted(){return on&&ready&&submerged<.35f&&swimBlend(waterAt(player.x,player.z)-feet)<.55f;}
// The immutable meshes and animation clips are shared. Each soldier owns his
// IK, stride history, recoil pose, and current/previous skinning palettes.
struct Winch {
 static constexpr int links=18;
 V3 offset{},previous{},hook{},chest{},harness{},pull{},swing{},velocity{},node[links+1]{};
 float grip=0,load=0,time=0,lockTime=.89f;
 bool attached=false,inside=false;
};
static Winch winch[5]; // four remote slots and the local view
struct Driver{
 int gun,foot;
 Act action;
 bool airborne,other;
 float x,z,yaw,pitch,feet,eye,stride,aim,run,shouldered,pickup,dip,lift;
 Pose root;
 const Pose* pose;
 int slot=4;
};
struct Actor{
 Signal sig;Reach sigHand;int ink=0; // the signal pistol, when it is out, and what the left hand does about it
 float claspIs=0;
 Plant plant[2];motion::Stop stopLegs;
 V3 anchor,anchorWas,vel,lead;float hipYaw=0,moving=0,back_=0,ground_=0,sink=0,phaseNow=0,airborne_=0,eyeLow=0,farHand=0;bool backward=false,turning=false,placed=false;int kind=0;U arrival=~0u;
 Pose bone[Bones];float mats[Bones*12],matsWas[Bones*12],gunMats[8*12],gunWas[8*12];bool fresh_=true;Spring3 loose;RNG luck{77};V3 footAt[2];bool footDown[2];
 Carry legs_[2],knees_[2],wrists[2];CarryQ feet_[2],hands_[2];
 float dtNow=.016f;Pose near__[Bones];float viewMats[Bones*12]; // the same arms again, in the player's own view
 V3 was_[2];
 float lx=0,lz=0;
 float heading=0;
 float heard=0;
 float slow=0;
 Carry hips_;
 float sole[2];
 V3 held_[2],off_[2];
 bool down_[2];
 V3 hv,hp;
 void remember(){
  memcpy(matsWas,mats,sizeof mats);memcpy(gunWas,gunMats,sizeof gunMats);anchorWas=anchor;
 }
 void arms(Pose W,int first,Pose*bone_,const Driver& input){
 const auto* pose=input.pose;int now=input.gun;float aim=input.aim,pickup=input.pickup;
 auto side=[&]{return now==1;};
 Q chest=bone_[Spine2].q;
for(int s=0;s<2;s++){int b=s?ArmR:ArmL;auto&h=grip[s];Pose kw=W*pose[first+h.k[0]];Q hq=kw.q*h.c[0];V3 palm=kw.at(h.palm),wrist;float cl=s?0:claspIs;
 if(!s&&pickup>0){
  float opening=sm(.17f,.48f,pickup);
  palm=palm+W.q.turn({.07f*opening,-.065f*opening,.045f*opening});cl*=1-opening;
 }
 Pose gun=W*pose[bars[now].bone];const bool feeding=!s&&sig.held&&now==1&&sigHand.w>0;const Clasp clasp=feeding?grasp(sigHand,clasps[now]):clasps[now];if(cl>0)hq=slerp(hq,gun.q*clasp.hand,cl);
 // Retarget the firing glove around the original knuckle anchor. The
 // source hand is longer and hangs across this model's bent wrist.
 if(s&&!side()&&now!=3&&claspIs>0){
  V3 forward=gun.q.turn({.23f,.64f,.74f});
  V3 alongHand=hq.turn(bind[b+Finger+6]-bind[b+Hand]);
  Q correction=arc(alongHand,forward);
  hq=slerp(hq,correction*hq,.86f*claspIs);
 }
 if(s&&now==3){
  // Offset the retargeted palm from the backstrap, including during
  // cycling. Keep this in the receiver frame, independent of the slide.
  Pose receiver=W*pose[0];
  V3 knuckle=bind[b+Finger+6]-bind[b+Hand];
  V3 tip=hq.turn(knuckle*handSize-h.his*handSize);
  // Pivot the wrist around the middle knuckle rather than sliding the
  // fingers along the handle. Bend the wrist less in low ready.
  V3 forward=receiver.q.turn({.25f,mix(.315f,.215f,aim),.935f});
  Q turn=arc(hq.turn(knuckle),forward);
  Q pivot=slerp(Q(),turn,claspIs);
  hq=pivot*hq;
  palm=palm+tip-pivot.turn(tip)+receiver.q.turn({-.004f,-.004f,-.005f})*claspIs;
 }
 if(bone_==bone){
  // Smooth the free hand, then lock to the animated rail as it closes.
  // Filtering after the constraint lets the glove trail the moving pump.
  Q smooth=hands_[s].go(hq,dtNow,.45f,12,fresh_);
  hq=slerp(smooth,hq,cl);
 }
 wrist=palm-hq.turn(h.his*handSize);if(cl>0)wrist=lerp(wrist,gun.at(clasp.wrist),cl);if(bone_==bone){V3 c0=bone_[Spine2].p;wrist=lerp(c0+wrists[s].go(wrist-c0,dtNow,.07f,12,fresh_),wrist,cl);}
   // Release the fore-end to catch the line. The harness bears the load
   // while the support arm temporarily returns for a shot or a reload.
   float catch_=!s&&bone_==near__&&raid::riding?cableHold():0;
   Q cable;
   if(catch_>0){
    // A vertical power grip. Turn the palm inward before the fingers close.
    if(!clasps[1].ready)fit(1);
    cable=spin({0,1,0},-player.yaw)*spin({1,0,0},player.pitch)*spin({0,1,0},PI-.28f);
    hq=slerp(hq,cable*clasps[1].hand,catch_);
    // Draw the connector to the sternum and take a higher grip as it loads.
    float t=winch[4].time,clip=winch[4].lockTime;
    float seat=sm(.38f,clip,t)-sm(clip+.15f,clip+.78f,t);
    V3 hand=lerp({-.198f,.044f,-.49f},{-.148f,.028f,-.341f},seat);
    hand.x-=.21f*sm(4.55f,5.2f,t);
    V3 target=V3{player.x-anchor.x,eyeHeight,player.z-anchor.z}+toWorld(hand);
    wrist=lerp(wrist,target,catch_);
   }
   V3 c=bone_[Spine2].at(bind[b+Clav]-bind[Spine2]);Q cq=slerp(Q(),arc(chest.turn(bind[b+Up1]-bind[b+Clav]),wrist-c),.20f)*chest;V3 sh=c+cq.turn(bind[b+Up1]-bind[b+Clav]);
   // The support shoulder protracts as the stock comes into the pocket.
   if(!s&&cl>0&&!side())sh=sh+chest.turn({-.019f,.002f,.049f+aim*.016f})*cl;
   if(s&&!side()&&bone_==near__)sh=sh+chest.turn({-.016f,0,-.036f});
   // Draw the supporting elbow under the fore-end as the shoulder
   // bears the stock. The pistol retains its two-handed triangle.
   float tuck=sm(.1f,.9f,aim);
   float support=side()?0.f:cl*(1.f-tuck);
   V3 pole=chest.turn({s?-.48f+.12f*tuck:.29f-.13f*tuck-.10f*support,-1.f-.15f*support,(s?-.72f:-.08f)-.86f*mx(0,.25f-unit(wrist-sh).y)});
   if(s&&!side()){
    // The pump has no butt. The arm carries the weight clear of the torso.
    V3 back=now==3?V3{-.93f,-.95f,-.57f}:V3{-.51f,-1.f,-.88f};
    pole=lerp(pole,yawQ(input.yaw).turn(back),claspIs);
   }
   if(bone_==bone){V3 n=unit(wrist-sh),q=unit(pole-n*dot(pole,n)),l=chest.back().turn(q);was_[s]=fresh_?l:lerp(was_[s],l,1-exp(-dtNow*15));pole=chest.turn(was_[s]);}V3 bp=bind[b+Fore1]-lerp(bind[b+Up1],bind[b+Hand],.5f);auto A=reach(sh,wrist,pole,bind[b+Up1],bind[b+Fore1],bind[b+Hand],bp);
   // The shoulder glides on the ribs as the forearm extends. Resolve
   // short reaches here so that the palm stays registered to the moving rail.
   if(cl>.01f&&size(wrist-A.end)>.0001f){
    V3 missing=wrist-A.end;
    sh=sh+missing*mn(cl,.066f/size(missing));
    cq=arc(cq.turn(bind[b+Up1]-bind[b+Clav]),sh-c)*cq;
    A=reach(sh,wrist,pole,bind[b+Up1],bind[b+Fore1],bind[b+Hand],bp);
   }
   if(bone_==bone)farHand=mx(farHand,size(wrist-A.end));
   if(catch_>0){
    // Let the elbow lead the grip. Share the wrist correction with all
    // fifteen finger joints so closing the hand never breaks its pose.
    V3 along=hq.turn(bind[b+Finger+6]-bind[b+Hand]);
    Q align=slerp(Q(),arc(along,A.end-A.mid),.75f*catch_);
    hq=align*hq;cable=align*cable;
   }
   Q sw=arc(cq.turn(bind[b+Fore1]-bind[b+Up1]),A.mid-sh)*cq,hf=arc(hq.turn(bind[b+Hand]-bind[b+Fore1]),A.end-A.mid)*hq;
   bone_[b+Clav]={c,cq};bone_[b+Up1]={sh,slerp(sw,A.upper,.35f)};bone_[b+Up2]={lerp(sh,A.mid,size(bind[b+Up2]-bind[b+Up1])/size(bind[b+Fore1]-bind[b+Up1])),slerp(sw,A.upper,.80f)};bone_[b+Fore1]={A.mid,slerp(A.lower,hf,.12f)};bone_[b+Fore2]={lerp(A.mid,A.end,size(bind[b+Fore2]-bind[b+Fore1])/size(bind[b+Hand]-bind[b+Fore1])),slerp(A.lower,hf,.60f)};bone_[b+Hand]={A.end,hq};
   for(int f=0;f<5;f++)for(int j=0;j<3;j++){int q=b+Finger+f*3+j,o=j?q-1:b+Hand;bone_[q].p=bone_[o].at((bind[q]-bind[o])*handSize);bone_[q].q=(W*pose[first+h.k[1+f*3+j]]).q*h.c[1+f*3+j];if(cl>0)bone_[q].q=slerp(bone_[q].q,gun.q*clasp.finger[f*3+j],cl);
    if(catch_>0){
     Q curl=clasps[1].finger[f*3+j];
     if(f)curl=spin({0,1,0},-.30f*(j+1))*curl;
     bone_[q].q=slerp(bone_[q].q,cable*curl,sm(.05f,.97f,catch_));
    }
    if(s&&now==3&&f==0&&j<2&&claspIs>0){
     // The thumb crosses the narrow backstrap below the wider receiver.
     const V3 around[]={{.005f,.002f,-.035f},{.025f,.004f,.003f}};
     V3 toward=(W*pose[0]).at(around[j])-bone_[q].p;
     Q swivel=arc(bone_[q].q.turn(bind[q+1]-bind[q]),toward);
     bone_[q].q=slerp(Q(),swivel,claspIs)*bone_[q].q;
    }
   }
 }
}
void solve(float dt,const Driver& p){
 if(!ready)return;
 dtNow=dt;int now=p.gun;auto side=[&]{return now==1;};
 auto act=p.action;float aim=p.aim,run=p.run,feet=p.feet,shouldered=p.shouldered,pickup=p.pickup;
 bool airborne=p.airborne;auto root=p.root;const auto* pose=p.pose;int foot=p.foot;
 float stride=p.stride,eyeHeight=p.eye;
 if(!clasps[now].ready)fit(now);{bool hold_=(act==Rest||act==Firing||act==Striking||(pickup>0&&pickup<.31f));
 float target=hold_?1.f:0.f;
 if(act==Reloading&&now!=3&&!p.other&&!queue_.empty()){
  auto&cut=queue_.front();float remaining=(cut.b-head_)/mx(1,cut.rate);
  if(queue_.size()==1)target=1-sm(.015f,.17f,remaining);
 }
 claspIs+=(target-claspIs)*(1-exp(-dt*(hold_?19:23)));if(claspIs<.004f)claspIs=0;if(claspIs>.997f)claspIs=1;}
 const float own=p.other||whole||views::chase()||raid::droneOn||photo?0:sm(.55f,1.25f,-p.pitch);V3 mv{(p.x-lx)/mx(dt,1e-4f),0,(p.z-lz)/mx(dt,1e-4f)};lx=p.x;lz=p.z;
 if(arrival!=cameraArrival||!placed||size(mv)>40){arrival=cameraArrival;placed=true;vel=mv={0,0,0};hipYaw=p.yaw;moving=back_=sink=0;ground_=feet;for(auto&f:plant)f.t=2;fresh_=true;lead={0,0,-.10f};eyeLow=0;backward=turning=false;}
 V3 was=anchor;anchor={fl(p.x*4)*.25f,0,fl(p.z*4)*.25f};V3 shift=was-anchor;for(auto&f:plant){f.p=f.p+shift;f.from=f.from+shift;f.to=f.to+shift;} // the feet stay where they are in the world
 vel=lerp(vel,mv,1-exp(-dt*13));float v=len(vel.x,vel.z);airborne_+=((airborne?1.f:0.f)-airborne_)*(1-exp(-dt*(airborne?9:16)));
 float go=sm(.22f,.75f,v);moving+=(go-moving)*(1-exp(-dt*(go>moving?13:9)));if(moving<.002f)moving=0;
 if(v>.35f)heading=atan2(vel.x,-vel.z);float turn_=round_(heading-p.yaw);if(v>.3f){if(!backward&&absf(turn_)>1.95f)backward=true;else if(backward&&absf(turn_)<1.45f)backward=false;}back_+=((backward?1.f:0.f)-back_)*(1-exp(-dt*10));
 float toF=clamp(turn_,-.98f,.98f),toB=clamp(round_(turn_-PI),-.98f,.98f);
 // Hips turn towards the way he goes; the chest stays with the weapon.
 if(moving>.3f){float want=p.yaw+(backward?toB:toF);hipYaw+=round_(want-hipYaw)*(1-exp(-dt*9));turning=false;}
 else{float off=round_(p.yaw-hipYaw);if(absf(off)>.75f)turning=true;if(turning){hipYaw+=off*(1-exp(-dt*7));if(absf(off)<.10f)turning=false;}if(absf(off)>1.15f)hipYaw=p.yaw-(off>0?1.15f:-1.15f);}
 hipYaw=round_(hipYaw);float hipOff=round_(hipYaw-p.yaw);
 // His step keeps time with the footfalls that are heard. When something breaks
 // the rhythm he catches up over a few frames instead of skipping there.
 {float ph=((foot&1)?0:.5f)+.5f*stride,d=ph-heard;d-=fl(d+.5f);heard=ph;if(d<0||d>.12f)d=0;float was_=phaseNow;if(!airborne){phaseNow+=d;float off=ph-phaseNow;off-=fl(off+.5f);phaseNow+=clamp(off*(1-exp(-dt*7)),-1.6f*dt,1.6f*dt);phaseNow-=fl(phaseNow);}if(phaseNow<was_-.5f)kind=int(luck.next()*3.999f);}
 // ---- The recorded steps, the two nearest in speed --------------------------------
 static const int fw[]={1,2,5,6,7},bw[]={3,4,8};
 struct Leg{V3 knee[2],ankle[2],toe;};auto way=[&](const int*g,int n,float a,Feat&F,Q*mean,V3*kn,V3*an,float*lift){
  int i=0;while(i<n-2&&v>gaits[g[i+1]].speed())i++;auto&A=gaits[g[i]];auto&B=gaits[g[i+1]];float t=clamp((v-A.speed())/(B.speed()-A.speed()));Feat f[2]={at(A,kind,phaseNow),at(B,kind,phaseNow)};const Gait*gs[2]={&A,&B};V3 K[2][2],N[2][2];float L[2][2];
  float r=a-hipOff;V3 go_{-(float)sin(r),0,(float)cos(r)};
  for(int q=0;q<2;q++){V3 d=unit(gs[q]->v);d.y=0;d=unit(d);float pair=size(gs[q]->v)*gs[q]->time*legLong,k=clamp(2*stepLong/mx(.2f,pair),.25f,1.75f)*mix(1.f,.55f,airborne_);
   for(int s=0;s<2;s++){auto lay=[&](V3 a_){float along_=a_.x*d.x+a_.z*d.z;V3 side_{a_.x-d.x*along_,0,a_.z-d.z*along_};V3 o=side_+go_*(along_*k);o.y=a_.y;return o;};K[q][s]=lay(f[q].v[1+3*s]);N[q][s]=lay(f[q].v[2+3*s]);L[q][s]=f[q].v[2+3*s].y-gs[q]->low;
    f[q].q[4+s]=f[q].q[4+s]*spin({1,0,0},gs[q]->flat);}f[q].v[0].y-=gs[q]->low;}
  F=mix_(f[0],f[1],t);for(int q=0;q<4;q++)mean[q]=slerp(A.mean[q],B.mean[q],t);for(int s=0;s<2;s++){kn[s]=lerp(K[0][s],K[1][s],t);an[s]=lerp(N[0][s],N[1][s],t);lift[s]=mix(L[0][s],L[1][s],t);}};
 auto&I=gaits[0];slow+=dt/I.time;Feat F=at(I,0,slow);F.v[0].y-=I.low;Q mean[4];for(int q=0;q<4;q++)mean[q]=I.mean[q];V3 kn[2],an[2];float lift[2];for(int s=0;s<2;s++){kn[s]=F.v[1+3*s];an[s]=F.v[2+3*s];lift[s]=0;F.q[4+s]=F.q[4+s]*spin({1,0,0},I.flat);}V3 rest_[2]={an[0],an[1]};
 // The recorded idle is a low, wide guard. Bring the feet under the hips
 // in relaxed ready and keep the original stride as movement takes over.
 for(auto&foot:rest_){foot.x*=.82f;foot.z*=.76f;}
 Q restQ[2]={F.q[4],F.q[5]};
 if(moving>0){Feat G;Q m2[4];V3 k2[2],a2[2];float l2[2];way(fw,5,turn_,G,m2,k2,a2,l2);
  if(back_>.01f){Feat H;Q m3[4];V3 k3[2],a3[2];float l3[2];way(bw,3,turn_,H,m3,k3,a3,l3);G=mix_(G,H,back_);for(int q=0;q<4;q++)m2[q]=slerp(m2[q],m3[q],back_);for(int s=0;s<2;s++){k2[s]=lerp(k2[s],k3[s],back_);a2[s]=lerp(a2[s],a3[s],back_);l2[s]=mix(l2[s],l3[s],back_);}}
  F=mix_(F,G,moving);for(int q=0;q<4;q++)mean[q]=slerp(mean[q],m2[q],moving);for(int s=0;s<2;s++){kn[s]=lerp(kn[s],k2[s],moving);an[s]=a2[s];lift[s]=l2[s]*moving;}}
 // The imported knees guide the bend. Foot locking, floor refinement and
 // weapon grips still solve on the actual soldier, including remote players.
 float stop=stopLegs.update(v,dt,phaseNow,motion::available&&!fresh_&&!airborne&&
     !backward&&absf(turn_)<.95f&&aim<.35f);
 float strideMix=motion::available?sm(1.95f,3.3f,v)*(1-back_)*(1-airborne_)*
     sm(1.12f,.35f,absf(turn_))*(1-stop):0;
 if(strideMix>0||stop>0){
  auto blend=[&](motion::Take track,float phase,float strength,bool flip){
   if(strength<.001f)return;
   motion::Sample take(track,phase);
   V3 hip=take.hip();if(flip)hip.x=-hip.x;
   hip.y-=.075f/.838f;
   F.v[0]=lerp(F.v[0],hip,strength*.72f);
   F.q[0]=slerp(F.q[0],take.joint(0,flip),strength*.65f);
   F.q[2]=slerp(F.q[2],take.joint(2,flip),strength*(1-aim)*.38f);
   for(int j=0;j<2;j++){
    int i=2*(flip?1-j:j);
    V3 knee=take.leg(i),ankle=take.leg(i+1);
    if(flip){knee.x=-knee.x;ankle.x=-ankle.x;}
    kn[j]=lerp(kn[j],knee,strength);
    an[j]=lerp(an[j],ankle,strength);
    lift[j]=mix(lift[j],mx(0,ankle.y),strength);
    F.q[4+j]=slerp(F.q[4+j],take.joint(15+4*j,flip),strength*.58f);
   }
  };
  float fast=sm(3.55f,5.35f,v);
  blend(motion::Jog,phaseNow,.51f*strideMix*(1-fast),false);
  blend(motion::Sprint,phaseNow,.57f*strideMix*fast,false);
  blend(motion::Brake,stopLegs.phase(),.78f*stop,stopLegs.mirror);
 }
 // ---- Trunk, first as if he stood at the anchor -----------------------------------
 Q aimQ=yawQ(p.yaw),hipQ=yawQ(hipYaw);float footH=bind[LegL+Foot_].y,a=aim*aim*(3-2*aim),r=run*run*(3-2*run);
 float rush=sm(3.4f,7.4f,v)*(1-back_)*(1-airborne_); // a sprint leans into itself
 bone[Hip].q=aimQ*nod(-.13f*rush*(1-own))*aimQ.back()*hipQ*F.q[0];float seat=side()||now==3?0.f:claspIs*(1-r);
 float weld=seat*mx(a,shouldered*.7f);
 float held=side()?.075f:now==3?mix(.401f,.474f,a)*(1-r):mix(.34f-.095f*a,.17f,r); // the off shoulder leads
 Q chest=aimQ*nod(p.pitch*(p.pitch<0?mix(.30f,.03f,own):.55f)-(.079f+.121f*a)*(1-r)-.25f*rush*(1-own))*spin({0,1,0},-held)*slerp(mean[2],F.q[2],mix(.55f,.18f,a));
 // Turn the jaw clear of the comb. Keep the eye target on the actual
 // mesh as the neck rotates, including during an aim transition.
 Q head=aimQ*spin({0,1,0},-.217f*weld)*nod(p.pitch*.90f-.106f+.05f*weld)
       *slerp(Q(),F.q[3]*mean[3].back(),.35f)*spin({0,0,1},side()?0:.387f*weld);
 // Lean from the rib cage and roll the neck toward the stock. Do this
 // through the chain, preserving the distance between adjacent joints.
 Q incline=aimQ*spin({0,0,1},.121f*weld)*aimQ.back();
 chest=incline*chest;
 bone[Waist].q=slerp(bone[Hip].q,chest,.28f);bone[Spine1].q=slerp(bone[Hip].q,chest,.62f);bone[Spine2].q=chest;Q nodIn=aimQ*spin({0,0,1},.19f*weld)*nod(-.24f*weld)*aimQ.back();
 bone[Neck1].q=nodIn*slerp(chest,head,.40f);bone[Neck2].q=nodIn*slerp(chest,head,.75f);bone[Head].q=head;
 // Follow the ground under the boots, and let a landing press him down.
 ground_=airborne?feet:ground_+(feet-ground_)*(1-exp(-dt*15));V3 sway=hipQ.turn({F.v[0].x,0,F.v[0].z})*legLong;float tall=F.v[0].y*legLong+footH+bind[Hip].y-bind[LegL+Thigh1].y+(.048f-.032f*weld)*(1-moving)-.022f*weld+mn(0,p.dip)*.8f;
 auto chain=[&](V3 hip){bone[Hip].p=hip;const int up[]={Hip,Waist,Spine1,Spine2,Neck1,Neck2,Head};for(int k=1;k<7;k++)bone[up[k]].p=bone[up[k-1]].at(bind[up[k]]-bind[up[k-1]]);};
 {V3 o=hips_.go({sway.x,tall,sway.z},dt,.022f+.004f*v,10,fresh_);sway.x=o.x;tall=o.y;sway.z=o.z;}{V3 back_off=aimQ.turn({0,0,-.115f*own});sway.x+=back_off.x;sway.z+=back_off.z;}chain(V3{sway.x,tall,sway.z});V3 e=bone[Head].at(eyeBind-bind[Head]);
 // His eyes are the player's: the rest of him is placed below them.
 {V3 l=aimQ.back().turn({e.x,0,e.z});l.z-=.115f-.085f*own;float k=fresh_?1:1-exp(-dt*9);lead=lerp(lead,l,k);}V3 out=aimQ.turn({lead.x,0,lead.z}),under{p.x-anchor.x-out.x,ground_,p.z-anchor.z-out.z};
 // ---- Feet ------------------------------------------------------------------------
 V3 foot_[2];Q footQ[2];float weight[2];float low=9;
 for(int s=0;s<2;s++){auto&f=plant[s];V3 want=under+hipQ.turn({rest_[s].x*legLong,0,rest_[s].z*legLong});
  if(f.t>1.5f){f.p=want;f.yaw=hipYaw;f.t=1;}
  if(f.t<1){f.t=mn(1,f.t+dt/f.last);float k=f.t*f.t*(3-2*f.t);f.p=lerp(f.from,f.to,k);f.yaw=f.yaw0+round_(f.yaw1-f.yaw0)*k;}
  else if(moving<.25f&&!airborne&&plant[1-s].t>=1){V3 d=want-f.p,o=under+hipQ.turn({rest_[1-s].x*legLong,0,rest_[1-s].z*legLong})-plant[1-s].p;float bad=len(d.x,d.z)/.13f+absf(round_(hipYaw-f.yaw))/.42f,other=len(o.x,o.z)/.13f+absf(round_(hipYaw-plant[1-s].yaw))/.42f;
   if(bad>1&&bad>=other){f.from=f.p;f.to=want;f.yaw0=f.yaw;f.yaw1=hipYaw;f.t=0;f.last=clamp(.36f-.05f*bad,.22f,.34f);}}
  V3 g=under+hipQ.turn({an[s].x*legLong,0,an[s].z*legLong});{V3 o=legs_[s].go({g.x-under.x,lift[s]*legLong,g.z-under.z},dt,.075f+.014f*v,11,fresh_);g.x=under.x+o.x;g.z=under.z+o.z;lift[s]=mx(0,o.y)/legLong;}V3 w=lerp(f.p,g,mx(moving,.74f*stop));if(moving>.5f){f.p=w;f.yaw=hipYaw;f.t=1;}
  float up=lift[s]*legLong+(f.t<1?.075f*(float)sin(PI*f.t)*(1-moving):0),h=mix(floorAt(w.x+anchor.x,w.z+anchor.z,ground_),ground_,airborne_);up+=airborne_*(s?.10f:.17f);
  if(fresh_)sole[s]=h;else sole[s]+=(h-sole[s])*(1-exp(-dt*(24+11*v)));h=sole[s];
  V3 abs_=w+anchor;{bool d_=up<.035f&&moving>.3f&&!airborne&&!fresh_;if(d_&&down_[s]){off_[s]=held_[s]-abs_;off_[s].y=0;float l=size(off_[s]);if(l>.16f)off_[s]=off_[s]*(.16f/l);}else off_[s]=off_[s]*(float)exp(-dt*11);if(!d_||!down_[s])held_[s]=abs_+off_[s];down_[s]=d_;if(fresh_)off_[s]={0,0,0};w=w+off_[s];}
  Q flat=along(bind[LegL+6*s+Toe_]-bind[LegL+6*s+Foot_],{1,0,0});float his=slant(flat);
  Q q=slerp(yawQ(f.yaw)*restQ[s],hipQ*F.q[4+s],moving)*spin({1,0,0},-his)*flat.back();q=feet_[s].go(q,dt,.42f,12,fresh_);
  // The sole lies on the slope while it is down, and leaves it as the foot lifts.
  float on_=clamp(1-up/.10f)*(1-airborne_);if(on_>0){float n=.16f,hx=floorAt(w.x+anchor.x+n,w.z+anchor.z,h)-floorAt(w.x+anchor.x-n,w.z+anchor.z,h),hz=floorAt(w.x+anchor.x,w.z+anchor.z+n,h)-floorAt(w.x+anchor.x,w.z+anchor.z-n,h);V3 u{clamp(-hx/(2*n),-.8f,.8f),1,clamp(-hz/(2*n),-.8f,.8f)};q=slerp(Q(),arc({0,1,0},u),on_)*q;}
  w.y=h+footH+up;V3 toe=w+q.turn(bind[LegL+6*s+Toe_]-bind[LegL+6*s+Foot_]);float sunk_=h+bind[LegL+6*s+Toe_].y-toe.y;if(sunk_>0)w.y+=sunk_;foot_[s]=w;footQ[s]=q;weight[s]=clamp(1.25f-up/.07f);footAt[s]=w+anchor;footDown[s]=up<.03f;low=mn(low,h);}
 // Hips come down until the lower foot can stand.
 V3 hip=under+V3{sway.x,tall,sway.z};float need=0;for(int s=0;s<2;s++){V3 j=hip+bone[Hip].q.turn(bind[LegL+6*s+Thigh1]-bind[Hip]),d=foot_[s]-j;float flat_=len(d.x,d.z),most=legLong*.992f;float drop=flat_<most?-d.y-__builtin_sqrtf(most*most-flat_*flat_):-d.y;need=mx(need,drop*mx(weight[s],airborne_));}
 need=clamp(need,0,.38f);sink+=(need-sink)*(1-exp(-dt*(need>sink?26:12)));hip.y-=sink;chain(hip);
 for(int s=0;s<2;s++){int b=LegL+6*s;V3 j=bone[Hip].at(bind[b+Thigh1]-bind[Hip]);V3 k=under+knees_[s].go(hipQ.turn({kn[s].x*legLong,0,kn[s].z*legLong}),dt,.07f+.012f*v,11,fresh_);k.y=hip.y-(F.v[0].y-kn[s].y)*legLong;V3 m=lerp(j,foot_[s],.5f),pole=unit(k-m)*.6f+hipQ.turn({s?-.06f:.06f,.35f,.85f});
  auto L=reach(j,foot_[s],pole,bind[b+Thigh1],bind[b+Calf1],bind[b+Foot_],{0,0,1});Q swing=arc(bone[Hip].q.turn(bind[b+Calf1]-bind[b+Thigh1]),L.mid-j)*bone[Hip].q;
  bone[b+Thigh1]={j,slerp(swing,L.upper,.45f)};bone[b+Thigh2]={bone[b+Thigh1].p+(L.mid-j)*(size(bind[b+Thigh2]-bind[b+Thigh1])/size(bind[b+Calf1]-bind[b+Thigh1])),L.upper};bone[b+Calf1]={L.mid,L.lower};
  Q ft=arc(footQ[s].turn(bind[b+Foot_]-bind[b+Calf1]),L.end-L.mid)*footQ[s];bone[b+Calf2]={lerp(L.mid,L.end,size(bind[b+Calf2]-bind[b+Calf1])/size(bind[b+Foot_]-bind[b+Calf1])),slerp(L.lower,ft,.35f)};bone[b+Foot_]={L.end,footQ[s]};
  V3 t=bone[b+Foot_].at(bind[b+Toe_]-bind[b+Foot_]);float down=mx(0,-(slant(footQ[s]))),near_=clamp(1-(t.y-bind[b+Toe_].y-floorAt(t.x+anchor.x,t.z+anchor.z,ground_))/.06f)*(1-airborne_);bone[b+Toe_]={t,footQ[s]*spin({1,0,0},-mn(.75f,down)*near_)};}
 // ---- Arms, reaching for the weapon -------------------------------------------------
 e=bone[Head].at(eyeBind-bind[Head]);eyeLow=e.y;
 {float ca=cos(p.yaw),sa=sin(p.yaw),ce=cos(p.pitch),se=sin(p.pitch);V3 fr{sa*ce,se,-ca*ce},sd{ca,0,sa},u{-sa*se,ce,ca*se};Pose eye{{p.x-anchor.x,e.y,p.z-anchor.z},fromAxes(sd,u,fr*-1)};Pose hold{lerp(side()?V3{0,-.03f,-.02f}:V3{.0f,-.049f,.074f},side()?V3{0,0,.02f}:V3{0,-.012f,.004f},a),Q()}; // seen from outside, the stock belongs in the shoulder
  Pose W=eye*hold*root;
  // Pin a long gun to the pocket inside the deltoid. Shotgun has a pistol
  // grip. Let both hands carry it through the pump stroke.
  if(now==0||now==2||now==4||now==flame){
   V3 butt=(now==0||now==flame)?V3{0,.050f,-.255f}:now==2?V3{0,.022f,-.277f}:V3{0,.042f,-.274f};
   V3 joint=bone[Spine2].at(bind[ArmR+Up1]-bind[Spine2]);
   V3 pocket=joint+chest.turn({.066f+.014f*weld,.032f+.043f*weld,.093f});
   // Allow room for the plate and collar as the stock slides inboard.
   pocket=pocket+(W*pose[0]).q.turn({0,0,mix((now==0||now==flame)?.089f:.065f,.066f,weld)});
   // In ready stance tip the barrel down about the butt. During aiming,
   // position the optic under the model's right eye in the camera basis.

   float down=(1-mx(a,shouldered))*.13f*seat;
   Q lower=eye.q*spin({1,0,0},-down)*eye.q.back();
   V3 centre=(W*pose[0]).at(butt);
   W.p=centre+lower.turn(W.p-centre);W.q=lower*W.q;
   V3 rightEye=bone[Head].at(rightEyeBind-bind[Head]);
   V3 through=pocket+(W*pose[0]).q.turn(guns[now].sight-butt);
   V3 miss=rightEye-through;
   V3 axis=(W*pose[0]).q.turn({0,0,1});
   V3 correction=miss-axis*dot(miss,axis);
   correction=correction*mn(1,.13f/mx(.001f,size(correction)));
   pocket=pocket+correction*weld;
   V3 gap=pocket-(W*pose[0]).at(butt);
   float weight=(1-sm(.03f,.72f,run))*(1-sm(.01f,.52f,p.lift))*(1-sm(.0f,.22f,pickup));
   weight*=1-sm(.22f,.53f,size(gap));
   W.p=W.p+gap*(weight*mn(1,.235f/mx(.001f,size(gap))));
  }
  // A stockless pump and the sidearm extend in front of the face. Keep
  // the support hand attached to the moving forend in the original rig.
  if(now==3||side()){
   Pose weapon=W*pose[0];
   V3 forward=weapon.q.turn({0,0,1});
   V3 eyeToSight=bone[Head].at(rightEyeBind-bind[Head])-weapon.at(guns[now].sight);
   float engaged=claspIs*(1-r);
   V3 shift=eyeToSight-forward*dot(eyeToSight,forward);
   W.p=W.p+shift*(a*engaged);
   if(now==3){
    // Restore reach below the chest in the external rig as the camera grip rises.
    V3 low=eye.q.turn({.039f,-.125f,-.030f});
    // Relax the barrel at rest, pivoting at the rear hand.
    float drop=.15f*(1-mx(a,shouldered))*engaged;
    Q lower=eye.q*spin({1,0,0},-drop)*eye.q.back();
    W.p=weapon.p+lower.turn(W.p-weapon.p);W.q=lower*W.q;
    W.p=W.p+(low*(1-a)+forward*(.071f+.065f*a))*engaged;
   }
  }
  int first=rigs[now].find("L_arm");farHand=0;
  for(int g=0;g<8;g++){Pose q=W*pose[g];put(gunMats+g*12,q.q,q.p,{0,0,0});}
  arms(W,first,bone,p);if(!p.other){for(int b=0;b<Bones;b++)near__[b]=bone[b];Pose view{{p.x-anchor.x,eyeHeight,p.z-anchor.z},eye.q};float up_=eyeHeight-e.y;for(int b:{(int)Spine2,(int)Spine1})near__[b].p.y+=up_;V3 back_way=view.q.turn({0,-.014f,-.021f});near__[Spine2].p=near__[Spine2].p+back_way;
  arms(view*root,first,near__,p);
  Pose in=view.back();for(int b=0;b<Bones;b++){Pose q=in*near__[b];put(viewMats+b*12,q.q,q.p,bind[b],(b>=ArmL+Hand&&b<ArmR)||(b>=ArmR+Hand&&b<LegL)?handSize:1);}}}

 // Loose pouches lag a little behind the hips.
 {V3 h=bone[Hip].p+anchor,nv=(h-hp)*(1/mx(dt,1e-3f));hp=h;if(size(nv)>30)nv=hv={0,0,0};V3 ac=hipQ.back().turn(nv-hv);hv=nv;loose.go({clamp(ac.z*.035f,-.3f,.3f),0,clamp(-ac.x*.035f,-.3f,.3f)},17,.28f,dt);V3 l=loose.at();
  for(int k=0;k<4;k++){Q q=bone[Hip].q*spin({1,0,0},clamp(l.x,-.35f,.35f)*(k==1||k==2?.45f:1))*spin({0,0,1},clamp(l.z,-.35f,.35f));V3 at_=bone[Hip].at(bind[Pouch+k*2]-bind[Hip]);bone[Pouch+k*2]={at_,slerp(bone[Hip].q,q,.5f)};bone[Pouch+k*2+1]={bone[Pouch+k*2].at(bind[Pouch+k*2+1]-bind[Pouch+k*2]),q};}}
 // Release the foregrip, catch the cable and let the legs trail under load.
 const auto& w=winch[p.slot];
 if(w.grip>0&&!w.inside){
  auto swivel=[&](int first,int end,V3 pivot,Q q){
   for(int b=first;b<end;b++){auto& j=bone[b];j.p=pivot+q.turn(j.p-pivot);j.q=q*j.q;}
  };
  V3 axis=aimQ.turn({1,0,0}),pivot=bone[ArmR+Up1].p;
  Q lower=spin(axis,(.92f+.08f*sinf(w.time*3))*w.grip);
  swivel(ArmR+Up1,LegL,pivot,lower);
  auto moveGun=[&](V3 about,Q rotation){
   for(int g=0;g<8;g++)for(int j=0;j<4;j++){
    float* m=gunMats+12*g+j;V3 center=j==3?about:V3{};
    V3 v=center+rotation.turn(V3{m[0],m[4],m[8]}-center);m[0]=v.x;m[4]=v.y;m[8]=v.z;
   }
  };
  moveGun(pivot,lower);
  // The harness bears the load. Centre of mass trails the moving hook.
  V3 chestAt=bone[Spine2].p+w.chest;
  V3 hang=unit(V3{0,1,0}+w.pull*.69f-w.velocity*.105f);
  Q rockBody=slerp(Q(),arc({0,1,0},hang),w.load)*
       spin({0,1,0},w.load*(dot(w.swing,axis)*.32f+.14f*sinf(w.time*2.7f)));
  swivel(0,Bones,chestAt,rockBody);moveGun(chestAt,rockBody);
  V3 sh=bone[ArmL+Up1].p,target=chestAt+w.pull*.44f;
  auto bent=reach(sh,target,aimQ.turn({.72f,.03f,.51f}),bind[ArmL+Up1],bind[ArmL+Fore1],bind[ArmL+Hand],{0,0,-1});
  swivel(ArmL+Up1,ArmR,sh,slerp(Q(),arc(bone[ArmL+Fore1].p-sh,bent.mid-sh),w.grip));
  V3 elbow=bone[ArmL+Fore1].p;
  swivel(ArmL+Fore1,ArmR,elbow,slerp(Q(),arc(bone[ArmL+Hand].p-elbow,bent.end-bent.mid),w.grip));
  swivel(Neck1,ArmL,bone[Neck1].p,spin(axis,-.45f*w.grip));
  for(int j=0;j<2;j++){
   int b=LegL+6*j;V3 across=hipQ.turn({1,0,0});float rock=sinf(3*w.time+PI*j)+.45f*dot(w.velocity,hipQ.turn({0,0,1}));
   swivel(b,b+6,bone[b].p,spin(across,-(.36f+.16f*rock+.22f*j)*w.load));
   swivel(b+Calf1,b+6,bone[b+Calf1].p,spin(across,(.56f+.18f*rock+.31f*j)*w.load));
  }
 }
 for(int b=0;b<Bones;b++)put(mats+b*12,bone[b].q,bone[b].p,bind[b],(b>=ArmL+Hand&&b<ArmR)||(b>=ArmR+Hand&&b<LegL)?handSize:1);
 if(fresh_){memcpy(matsWas,mats,sizeof mats);memcpy(gunWas,gunMats,sizeof gunMats);anchorWas=anchor;fresh_=false;}
}
};
}}
#include "corpse.h"
namespace armed{namespace man{
static Actor local{};
// The winch moves the visible actor, including old-frame motion vectors.
// The host continues to test boarding against the actual pad position.
static void releaseWinches(){for(auto& w:winch)w=Winch{};}
static auto& anchor=local.anchor;
static auto& anchorWas=local.anchorWas;
static auto& vel=local.vel;
static auto& moving=local.moving;
static auto& sink=local.sink;
static auto& eyeLow=local.eyeLow;
static auto& farHand=local.farHand;
static auto& placed=local.placed;
static auto& bone=local.bone;
static auto& mats=local.mats;
static auto& matsWas=local.matsWas;
static auto& gunMats=local.gunMats;
static auto& gunWas=local.gunWas;
static auto& luck=local.luck;
static auto& footAt=local.footAt;
static auto& footDown=local.footDown;
static auto& viewMats=local.viewMats;
static auto& near__=local.near__;
static auto& claspIs=local.claspIs;
static auto& hipYaw=local.hipYaw;
static auto& phaseNow=local.phaseNow;
static auto& back_=local.back_;
static auto& ground_=local.ground_;
static auto& turning=local.turning;
static auto& plant=local.plant;
static auto& backward=local.backward;
static auto& airborne_=local.airborne_;
static auto& fresh_=local.fresh_;
static void step(float dt){
 if(!on)return;
 local.sig=signal_;local.ink=signalInk;if(signal_.held){static Pose b[52];memcpy(b,pose,sizeof b);local.sigHand=signalPose(signal_,b,sinceShot);}
 local.solve(dt,{now,foot,act,airborne||winch[4].offset.y>.16f,false,player.x,player.z,player.yaw,player.pitch,feet,
  eyeHeight,stride,aim,run,shouldered,pickup,dip.x,lift.x,root,pose});
}
#ifdef VEYRA_SQUAD
struct Companion{Actor actor;int weapon=0;bool visible=false;float poured=0;};
static Companion squadmates[4];
#endif

}
static void luck_(){man::luck={77};dice={0x2545F491};}
}
