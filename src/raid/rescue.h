#pragma once
// How it starts and how it ends: a field laboratory somewhere on the island, a
// red light a long way off, and a helicopter with a ladder.
namespace raid{
constexpr float labX=3.1f,labZ=4.2f,labH=2.75f,doorAt=.75f,doorHalf=.72f,rampLong=2.3f;
constexpr float holdFor=165,arriveIn=32,hover=10.2f,ladderLong=9.3f; // seconds, and metres
static float labFloor=0;
static float beamUp=0;static int aboard=0;static float boarding=0;
static V3 inLab(float x,float z){float c=cosf(campYaw),s=sinf(campYaw),X=x-camp.x,Z=z-camp.z;return{X*c+Z*s,0,-X*s+Z*c};}
static V3 fromLab(V3 a){V3 p=camp+facing(campYaw).turn({a.x,0,a.z});p.y=labFloor+a.y;return p;}
static float labTop(float x,float z){ // its floor, and the ramp up to the door
 if(!lab)return -1e9f;V3 q=inLab(x,z);if(absf(q.x)<labX+.1f&&absf(q.z)<labZ+.1f)return labFloor;
 if(absf(q.x-doorAt)<doorHalf+.15f&&q.z<-labZ&&q.z>-labZ-rampLong)return mix(labFloor,ground(x,z),(-labZ-q.z)/rampLong);return -1e9f;}
struct Shaper{ // boxes and sheets into the shared prop mesh, in the frame of q
 V3 o;Q q;void face(V3 a,V3 b,V3 c,V3 d,int shade){V3 n=unit(armed::cross(b-a,c-a));unsigned k=unsigned(tv.size());V3 m=q.turn(n);for(V3 p:{a,b,c,d}){V3 w=o+q.turn(p);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=(signed char)shade;tv.push_back(v);}for(unsigned i:{0,1,2,0,2,3})ti.push_back(k+i);}
 void box(V3 c,V3 h,int shade,float turn=0){V3 p[8];float cs=cosf(turn),sn=sinf(turn);for(int i=0;i<8;i++){float x=i&1?h.x:-h.x,y=i&2?h.y:-h.y,z=i&4?h.z:-h.z;p[i]=c+V3{x*cs+z*sn,y,-x*sn+z*cs};}
  face(p[0],p[2],p[3],p[1],shade);face(p[4],p[5],p[7],p[6],shade);face(p[0],p[4],p[6],p[2],shade);face(p[1],p[3],p[7],p[5],shade);face(p[2],p[6],p[7],p[3],shade);face(p[0],p[1],p[5],p[4],shade);}};
static void buildLab(){
 enum{wood=19,iron=43,orange=69,grey=94,white=120,screen=-80,tube=-100,red=-60};
 float top=-1e9f;for(float x=-labX;x<=labX+.01f;x+=.62f)for(float z=-labZ;z<=labZ+.01f;z+=.60f){V3 p=camp+facing(campYaw).turn({x,0,z});top=mx(top,ground(p.x,p.z));}labFloor=top+.36f;
 Thing& t=thing[LabT];t={true,{camp.x,labFloor,camp.z},Q(),0,int(ti.size()),0,{}};Shaper s{{},facing(campYaw)};
 const float X=labX,Z=labZ,H=labH,w=.07f;
 s.box({0,-.06f,0},{X,.06f,Z},grey);s.box({0,-.95f,0},{X-.15f,.85f,Z-.15f},iron);
 s.face({doorAt-doorHalf,0,-Z},{doorAt-doorHalf,-1.1f,-Z-rampLong-1.5f},{doorAt+doorHalf,-1.1f,-Z-rampLong-1.5f},{doorAt+doorHalf,0,-Z},iron);
 // Walls of white panels over a grey skirting; two windows a side, the far pair broken.
 auto wall=[&](V3 a,V3 b,bool holes){V3 d=b-a;float L=size(d);int n=int(L/1.05f+.5f);for(int i=0;i<n;i++){V3 m=a+d*((i+.5f)/n);bool across=absf(d.x)>absf(d.z);V3 h=across?V3{L/n*.5f-.012f,0,w}:V3{w,0,L/n*.5f-.012f};bool hole=holes&&(i==1||i==n-2);
   s.box(m+V3{0,.45f,0},h+V3{0,.45f,0},grey);if(hole){s.box(m+V3{0,1.02f,0},h+V3{0,.12f,0},white);s.box(m+V3{0,H-.33f,0},h+V3{0,.33f,0},white);}else s.box(m+V3{0,.90f+(H-.90f)*.5f,0},h+V3{0,(H-.90f)*.5f,0},white);
   V3 e=a+d*(float(i)/n);s.box(e+V3{0,H*.5f,0},{.045f,H*.5f,.045f},iron);}};
 wall({-X,0,-Z},{-X,0,Z},true);wall({X,0,-Z},{X,0,Z},true);wall({-X,0,Z},{X,0,Z},false);wall({-X,0,-Z},{doorAt-doorHalf,0,-Z},false);wall({doorAt+doorHalf,0,-Z},{X,0,-Z},false);
 s.box({doorAt,H-.28f,-Z},{doorHalf,.28f,w},white);s.box({doorAt,H-.50f,-Z-.02f},{doorHalf+.06f,.05f,.10f},orange);for(float d:{-1.f,1.f})s.box({doorAt+d*(doorHalf+.03f),1.1f,-Z},{.05f,1.12f,.11f},iron);
 s.box({doorAt+1.25f,1.05f,-Z-.55f},{.62f,1.03f,.035f},orange,.95f); // the door, hanging open
 s.box({0,H+.05f,0},{X+.25f,.07f,Z+.25f},iron);s.box({0,H+.14f,0},{X+.05f,.04f,Z+.05f},white);for(float z:{-2.6f,0.f,2.6f})s.box({0,H-.09f,z},{X,.07f,.05f},iron);s.box({-X-.03f,1.9f,0},{.03f,.12f,Z},orange);s.box({X+.03f,1.9f,0},{.03f,.12f,Z},orange);
 s.box({-.9f,H-.20f,-1.3f},{.05f,.025f,.62f},tube);s.box({-.9f,H-.16f,-1.3f},{.10f,.02f,.70f},iron);s.box({.9f,H-.55f,1.35f},{.05f,.025f,.62f},iron,.5f);s.box({doorAt,H-.72f,-Z+.12f},{.09f,.06f,.05f},red);
 // Benches with what was on them.
 s.box({-X+.45f,.90f,-.6f},{.38f,.03f,2.6f},iron);for(float z:{-3.1f,-.6f,1.9f})s.box({-X+.45f,.44f,z},{.34f,.44f,.03f},grey);
 for(int i=0;i<3;i++){float z=-2.4f+1.55f*i;s.box({-X+.28f,1.22f,z},{.03f,.20f,.31f},iron,i==1?.25f:0);if(i!=1)s.box({-X+.318f,1.22f,z},{.004f,.17f,.28f},screen);s.box({-X+.28f,.97f,z},{.06f,.05f,.08f},iron);s.box({-X+.60f,.945f,z},{.09f,.012f,.22f},grey,.1f*i);}
 for(int i=0;i<9;i++)s.box({-X+.35f+.05f*(i%4),.985f,1.0f+.11f*i},{.018f,.055f,.018f},i%3?white:orange);
 s.box({X-.35f,.95f,-2.1f},{.28f,.95f,.55f},grey);s.box({X-.35f,.95f,-.85f},{.28f,.95f,.55f},white);s.box({X-.60f,1.0f,-.40f},{.03f,.88f,.50f},white,.7f);
 s.box({1.55f,.10f,-.55f},{.24f,.10f,.24f},iron,.6f);s.box({1.30f,.30f,-.55f},{.03f,.26f,.24f},orange,.6f); // a chair, gone over
 // The cot, and the stand beside it.
 s.box({X-.62f,.52f,2.55f},{.42f,.06f,1.0f},white);s.box({X-.62f,.62f,3.35f},{.34f,.06f,.18f},grey);for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})s.box({X-.62f+a*.38f,.24f,2.55f+b*.92f},{.02f,.24f,.02f},iron);s.box({X-1.28f,.95f,3.5f},{.014f,.95f,.014f},grey);s.box({X-1.28f,1.78f,3.5f},{.06f,.11f,.02f},white);
 for(int i=0;i<16;i++){float a=i*2.4f,r=.5f+.16f*i;s.box({clamp(.2f+r*cosf(a),-1.9f,2.0f),.006f,clamp(-.4f+r*sinf(a),-3.8f,3.8f)},{.10f,.003f,.14f},i%4?white:grey,a);} // paper
 t.n=int(ti.size())-t.first;dirty=true;
 auto post=[&](float x,float z,float r){V3 p=camp+facing(campYaw).turn({x,0,z});registerTrunk(p.x,p.z,r);};
 for(float z=-Z;z<=Z+.01f;z+=.30f){post(-X,z,.15f);post(X,z,.15f);}for(float x=-X;x<=X+.01f;x+=.30f){post(x,Z,.15f);if(absf(x-doorAt)>doorHalf+.06f)post(x,-Z,.15f);}
 for(float z=-3.1f;z<1.95f;z+=.45f)post(-X+.45f,z,.26f);for(float z:{-2.4f,-1.9f,-1.1f,-.6f})post(X-.35f,z,.26f);for(float z=1.7f;z<3.5f;z+=.4f)post(X-.62f,z,.30f);
 lab=true;solid::also=labTop;}
// Daylight goes no further in than the door and the windows.
static float roomMid[12]={},roomHalf[12]={},roomCount=0;
static void roomsOff(){roomCount=0;}
static void roomUniforms(U id){glUniform1f(glGetUniformLocation(id,"roomN"),roomCount);if(roomCount>0){glUniform4fv(glGetUniformLocation(id,"roomMid[0]"),3,roomMid);glUniform4fv(glGetUniformLocation(id,"roomHalf[0]"),3,roomHalf);}}
static void rooms_(){roomCount=lab&&len(player.x-camp.x,player.z-camp.z)<60;if(!roomCount)return;V3 c=fromLab({0,labH*.5f,0});roomMid[0]=c.x;roomMid[1]=c.y;roomMid[2]=c.z;roomMid[3]=-campYaw;roomHalf[0]=labX;roomHalf[1]=labH*.5f+.04f;roomHalf[2]=labZ;roomHalf[3]=.13f;}
// ---- Waking up -----------------------------------------------------------------------
struct Wake{float t=-1;V3 stand,lie;float yaw=0;};static Wake wake_;constexpr float wakeFor=6.4f;
static bool waking(){return wake_.t>=0;}
static V3 standIn(int slot){static const V3 at[]={{.55f,0,1.9f},{-.75f,0,2.9f},{-.55f,0,.75f},{1.0f,0,.35f}};return at[slot&3];}
static void wakeUp(){int s=gifts::local;V3 a=standIn(s);wake_={0,fromLab(a),fromLab(a+V3{.1f,.20f,.55f}),campYaw};if(armed::on)armed::bring(false);black=1;foley::send(foley::BreatheHard,.5f,.85f,0,.1f,foley::Dead,4,1.1f);foley::send(foley::Ping,.20f,.5f,0,.4f,foley::Ambience,3,.2f);}
static void wakeTick(float dt){
 auto& w=wake_;if(w.t<0)return;w.t+=dt;float t=w.t;
 // The lids come up twice before they stay; then he turns over and gets to his feet.
 float lids=mx(sm(.9f,1.5f,t)*(1-sm(1.7f,2.0f,t)),sm(2.2f,2.9f,t));black=mx(0,1-lids);horde::fade=black;
 float sit=sm(2.9f,4.3f,t),up_=sm(4.3f,5.9f,t),soft_=lowMotion?.5f:1.f;
 V3 p=lerp(w.lie,lerp(w.lie,w.stand,.4f)+V3{0,.55f,0},sit);p=lerp(p,w.stand+V3{0,1.66f,0},up_);p.y+=.03f*sinf(t*5)*(1-up_);
 Q lie=viewQ(w.yaw+.5f,1.18f)*armed::spin({0,0,1},.55f*soft_),mid=viewQ(w.yaw-.45f,-.35f)*armed::spin({0,0,1},-.28f*soft_),on_=viewQ(w.yaw,-.02f);
 lie=lie*armed::spin({1,.4f,0},.05f*sinf(t*1.9f));showFrom(p,armed::slerp(armed::slerp(lie,mid,sit),on_,up_));vx=vz=0;gifts::self().at=w.stand;
 if(t>=wakeFor){w.t=-1;viewRoll=0;black=0;player.x=w.stand.x;player.z=w.stand.z;player.yaw=w.yaw;player.pitch=-.02f;resetMotion();armed::bring(true);armed::man::placed=false;}}
// ---- The light over the place ------------------------------------------------------------
static void beacon_(std::vector<float>& fx){
 if(beamUp<=.01f||phase==Quiet_)return;using namespace gifts;Canvas c{fx,armed::eyeAt(),armed::toWorld({0,0,-1}),7000};float d=len(pad.x-c.eye.x,pad.z-c.eye.z),beat=.86f+.14f*sinf(elapsed*2.3f);
 const float sun_=sm(-.12f,.20f,sinf((player.hour-6)*PI/12)),lit=1-.92f*sun_; // at night it only shines; by day it hides what is behind it
 float tall=mix(8,560,beamUp),day=.35f+.65f*sm(-.12f,.20f,sinf((player.hour-6)*PI/12)),near_=mix(.45f,1,sm(4,40,d));V3 foot=pad+V3{0,.2f,0},top=pad+V3{player.wind*6,tall,0};
 // A column of lit red smoke with a hard bright core, so that it stands out
 // against a noon sky as well as at night.
 // Closer together near the ground, where somebody may be standing beside it.
 const int m=player.quality==0?40:64;float core=.22f+d*.0038f,halo=.9f+d*.0115f;
 auto thick=[&](V3 p,float r,V3 k,float a,float turn,float shine){if(a>.004f)c.put({p.x,p.y,p.z,r,0,0,0,0,k.x,k.y,k.z,a,turn,0,.16f,shine});}; // an early moment of the puff, while there is still body to it
 for(int i=0;i<m;i++){float f=(i+.5f)/m,y=f*f*.8f+f*.2f,gap=tall*(1.6f*f+.2f)/m,w=(1-.80f*y*y)*near_;V3 p=lerp(foot,top,y)+V3{sinf(y*19+elapsed*.5f),0,cosf(y*15-elapsed*.4f)}*(halo*.10f);
  thick(p,mx(halo,gap*.9f),V3{1.05f,.030f,.022f}*beat,.62f*w,i*.7f+elapsed*.05f,lit);for(int k=0;k<(lit<.6f?5:1);k++)thick(p+V3{0,gap*.2f*k,0},mx(core*(1+.16f*k),gap*.80f),V3{lit<.6f?1.5f:3.6f,.030f,.018f}*beat,mn(1,1.25f*w),i*1.3f+k*1.9f,lit);}
 V3 star=lerp(foot,top,.34f);c.sprite(star,1.1f+d*.0085f,0,V3{22,3.2f,2.0f}*(beat*beamUp*day),.95f,elapsed*.2f,{},0,mx(.35f,lit));c.sprite(star,5+d*.030f,0,V3{3.4f,.12f,.08f}*(beat*beamUp),.55f,-elapsed*.1f,{},0,mx(.25f,lit));
 if(d<130){static float puff=0;if((puff-=opticalDT)<0){puff=.07f;auto& b=armed::bit(0,foot+V3{armed::any(-.2f,.2f),.1f,armed::any(-.2f,.2f)},{player.wind*1.6f+armed::any(-.3f,.3f),armed::any(1.6f,3.f),armed::any(-.3f,.3f)},armed::any(2.5f,4.5f),armed::any(.15f,.35f));b.grow=armed::any(.6f,1.1f);b.drag=.5f;b.fall=-.12f;b.r=.62f;b.g=.07f;b.b=.05f;b.a=.42f;b.spin=armed::any(-.6f,.6f);}}}
// ---- The helicopter --------------------------------------------------------------------------
struct Flight{V3 p;float yaw=0,nose=0,bank=0,sway=0,side=0,drop=0;bool here=false;};
static Flight flight_;static float rotor=0;static V3 comesFrom(){U s=hash1(U(pad.x*8)*31u+U(pad.z*8));float a=(s&1023)*TAU/1024;return{cosf(a),0,sinf(a)};}
static V3 goesTo(){V3 o{pad.x,0,pad.z};return size(o)>300?unit(o):V3{1,0,0};}
static Flight flightAt(float left,bool leaving,float t){ // left: seconds until it is here
 Flight f;V3 above_=pad+V3{0,hover,0};float bob=.16f*sinf(elapsed*1.3f);f.sway=.035f*sinf(elapsed*1.1f);f.side=.03f*sinf(elapsed*.83f+1);
 if(!leaving){if(left>arriveIn)return f;f.here=true;float s=clamp(1-left/arriveIn),k=1-(1-s)*(1-s)*(1-s);V3 from=pad+comesFrom()*1250+V3{0,190,0};f.p=lerp(from,above_,k);f.p.y+=26*sinf(PI*k)+bob*k;V3 d=comesFrom()*-1.f;f.yaw=atan2(d.x,-d.z);float fast=(1-s)*(1-s);f.nose=-.20f*fast+.16f*sm(.45f,.8f,s)*(1-sm(.88f,1,s));f.drop=sm(4.5f,.3f,left);f.sway+=.10f*fast;return f;}
 f.here=true;f.drop=1;V3 in=comesFrom()*-1.f,go=goesTo();float a=atan2(in.x,-in.z),b=atan2(go.x,-go.z),turn=sm(1.5f,6.5f,t),run=mx(0,t-3.2f);
 f.yaw=a+armed::man::round_(b-a)*turn;f.p=above_+V3{0,bob+mn(95,1.9f*mx(0,t-1.1f)*mx(0,t-1.1f)*.55f+2*mx(0,t-9)),0}+go*(1.45f*run*run*(run<12?1:0)+(run>=12?1.45f*144+34.8f*(run-12):0));f.p.y=mx(f.p.y,mx(ground(f.p.x,f.p.z),waterAt(f.p.x,f.p.z))+ladderLong+7);
 f.nose=-.19f*sm(3.2f,6,t);f.bank=.16f*sinf(PI*clamp((t-1.5f)/5));f.sway+=.34f*sm(3.4f,7.5f,t)+.07f*sinf(t*1.7f);f.side+=.16f*sinf(t*1.15f)*sm(1,4,t);return f;}
static Q shipQ(const Flight& f){return facing(f.yaw)*armed::spin({1,0,0},f.nose)*armed::spin({0,0,1},f.bank);}
static V3 winch(const Flight& f){return f.p+shipQ(f).turn({-1.5f,2.05f,-.3f});} // -z is ahead, as for everybody
static Q ladderQ(const Flight& f){return facing(f.yaw)*armed::spin({1,0,0},-f.sway)*armed::spin({0,0,1},f.side);}
static bool loadShip(){ // hull, rotor, tail rotor; then the ladder, which is ours
 static std::vector<Vert> v[3];static std::vector<unsigned> x[3];static bool tried=false,good=false;
 if(!tried){tried=true;std::string dir=shipFolder+"/heli.bin";FILE* f=fopen(dir.c_str(),"rb");if(f){char m[4];U n;good=fread(m,4,1,f)==1&&!memcmp(m,"HEL1",4)&&fread(&n,4,1,f)==1&&n==3;for(int k=0;good&&k<3;k++){U c[2];good=fread(c,8,1,f)==1&&c[0]>2&&c[0]<60000&&c[1]>2&&c[1]<300000&&c[1]%3==0;if(!good)break;v[k].resize(c[0]);x[k].resize(c[1]);good=fread(v[k].data(),sizeof(Vert),c[0],f)==c[0]&&fread(x[k].data(),4,c[1],f)==c[1];for(U i:x[k])good=good&&i<c[0];}fclose(f);}}
 if(good)for(int k=0;k<3;k++){Thing& t=thing[HullT+k];unsigned b=unsigned(tv.size());t={false,{},Q(),0,int(ti.size()),int(x[k].size()),{}};for(auto a:v[k]){a.x=-a.x;a.z=-a.z;a.n[0]=-a.n[0];a.n[2]=-a.n[2];tv.push_back(a);}for(U i:x[k])ti.push_back(b+i);}
 Thing& l=thing[LadderT];l={false,{},Q(),0,int(ti.size()),0,{}};Shaper s{{},Q()};for(float a:{-.21f,.21f})for(int i=0;i<9;i++)s.box({a,-ladderLong*(i+.5f)/9,0},{.016f,ladderLong/18,.016f},69);for(float y=.45f;y<ladderLong;y+=.34f)s.box({0,-y,0},{.22f,.017f,.017f},94);l.n=int(ti.size())-l.first;dirty=true;return good;}
static void shipTick(float dt){
 bool leaving=phase==Breaking;flight_=phase==Heart||leaving?flightAt(route.limit,leaving,clock_):Flight();auto& f=flight_;for(int k:{HullT,RotorT,TailT,LadderT})thing[k].here=f.here;if(!f.here)return;
 rotor+=dt*31;Q q=shipQ(f);auto set=[&](int k,V3 p,Q r){thing[k].p=p;thing[k].q=r;};
 set(HullT,f.p,q);set(RotorT,f.p+q.turn({0,3.22f,.25f}),q*armed::spin({0,1,0},rotor));set(TailT,f.p+q.turn({-.16f,2.9f,8.5f}),q*armed::spin({1,0,0},rotor*4.1f));
 set(LadderT,winch(f),ladderQ(f));thing[LadderT].grow=mx(.03f,f.drop);if(f.drop<=.01f)thing[LadderT].here=false;
 static float beat=0;if((beat-=dt)<=0){beat=.96f;V3 d=f.p-armed::eyeAt();float l=size(d),c=cosf(player.yaw),s=sinf(player.yaw);foley::send(foley::Chop,mn(.95f,26/(14+l*.55f)),1,7*(c*d.x+s*d.z)/mx(1,l),7*(s*d.x-c*d.z)/mx(1,l),foley::Ambience,6,mn(2.f,l/343));}
 float low=f.p.y-ground(f.p.x,f.p.z),by=1-sm(8,34,size(f.p-me()));if(low<26){player.wind=mx(player.wind,.95f*by);
  static float dust=0;if((dust-=dt)<0){dust=.03f;float a=armed::any(0,TAU),r=armed::any(2,9);V3 p{f.p.x+r*cosf(a),0,f.p.z+r*sinf(a)};p.y=mx(ground(p.x,p.z),waterAt(p.x,p.z))+.1f;auto& b=armed::bit(0,p,{cosf(a)*armed::any(6,12),armed::any(.3f,1.4f),sinf(a)*armed::any(6,12)},armed::any(.6f,1.3f),armed::any(.15f,.4f));b.grow=armed::any(1.2f,2.4f);b.drag=1.6f;b.fall=-.2f;b.r=.42f;b.g=.38f;b.b=.30f;b.a=.16f*(1-player.rain*.7f);b.spin=armed::any(-2,2);}}}
// Everybody who got there hangs on, each a little above the next.
static void hangOn(){
 using namespace armed::man;int row=0;for(int i=0;i<4;i++){auto& h=riders[i];h.here=phase==Breaking&&(aboard>>i&1)&&flight_.here;if(!h.here)continue;
  V3 grip_=winch(flight_)+ladderQ(flight_).turn({0,-(ladderLong-3.0f-1.72f*row),0});h.hang(grip_,ladderQ(flight_),flight_.yaw,i,clock_,row&1);++row;}}
// ---- The last of it, seen from outside ------------------------------------------------------
static void depart(int who){aboard=who;phase=Breaking;unease::danger=0;cine=true;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);if(armed::on)armed::bring(false);loose.on=false;viewRoll=0;say(Out1);}
static void film(float dt){
 clock_+=dt;float t=clock_;horde::hurt=horde::sting=0;cam::blood=mx(0,cam::blood-dt);cam::fuzz=mn(cam::fuzz,.04f);horde::health=100;shipTick(dt);hangOn();auto& f=flight_;V3 go=goesTo(),side_{-go.z,0,go.x};V3 hands=winch(f)+ladderQ(f).turn({0,-(ladderLong-3.6f),0});V3 from,at;float soft_=lowShake?.3f:1.f;static V3 stay;
 if(t<4.8f){from=pad+side_*5.4f-go*2.6f+V3{0,1.5f+.25f*t,0};at=lerp(hands,f.p,.18f);}                     // from the grass, looking up at them
 else if(t<12.2f){float k=(t-4.8f)/7.4f;from=hands+side_*mix(5.2f,8.5f,k)+go*mix(4.6f,-3.5f,sm(0,1,k))+V3{0,mix(.4f,2.2f,k),0};at=hands+V3{0,.9f,0};stay=f.p+go*55+side_*34+V3{0,12,0};} // beside the ladder, over the island
 else{from=stay;at=lerp(hands,f.p,.5f);}                                                                     // and away
 from.y=mx(from.y,mx(ground(from.x,from.z),waterAt(from.x,from.z))+1.3f);V3 d=unit(at-from);float yaw_=atan2(d.x,-d.z),pitch_=asinf(clamp(d.y,-.99f,.99f)),q=.006f*soft_*(1-sm(20,120,size(at-from)));
 static int cut=0;int shot_=t<4.8f?0:t<12.2f?1:2;if(shot_!=cut||t<=dt*1.5f){cut=shot_;resetMotion();}
 showFrom(from,viewQ(yaw_+q*sinf(t*23),pitch_+q*sinf(t*29))*armed::spin({0,0,1},.02f*soft_*sinf(t*1.3f)+1e-4f));
 if(t>1.9f)say(Out2);if(t>7.5f)say(Out3);if(t>11.5f)say(Out4);
 black=t<.35f?1-t/.35f:t>17.2f?mn(1,black+dt*.7f):mx(0,black-dt*3);horde::fade=black;
 if(t>19.2f){cine=false;viewRoll=0;phase=Quiet_;clock_=0;dens.clear();horde::clear();for(auto& h:armed::man::riders)h.here=false;}}
}
