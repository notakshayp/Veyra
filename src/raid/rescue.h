#pragma once
// How it starts and how it ends: a hatch in a slab that has shut behind you, with
// the laboratory somewhere under it, a red light a long way off, and a helicopter.
namespace raid{
constexpr float slabHalf=2.05f,slabLong=2.65f,slabTop=.27f;
constexpr float holdFor=165,arriveIn=32,hover=7.55f,above=7.2f; // seconds, and metres
static float labFloor=0;
static float beamUp=0;static int aboard=0;static float boarding=0;
static V3 inLab(float x,float z){float c=cosf(campYaw),s=sinf(campYaw),X=x-camp.x,Z=z-camp.z;return{X*c+Z*s,0,-X*s+Z*c};} // the door looks along -z
static V3 fromLab(V3 a){V3 p=camp+facing(campYaw).turn({a.x,0,a.z});p.y=ground(p.x,p.z)+a.y;return p;}
struct Shaper{ // boxes and sheets into the shared prop mesh, in the frame of q
 V3 o;Q q;void face(V3 a,V3 b,V3 c,V3 d,int shade){V3 n=unit(armed::cross(b-a,c-a));unsigned k=unsigned(tv.size());V3 m=q.turn(n);for(V3 p:{a,b,c,d}){V3 w=o+q.turn(p);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=(signed char)shade;tv.push_back(v);}for(unsigned i:{0,1,2,0,2,3})ti.push_back(k+i);}
 void box(V3 c,V3 h,int shade,float turn=0){V3 p[8];float cs=cosf(turn),sn=sinf(turn);for(int i=0;i<8;i++){float x=i&1?h.x:-h.x,y=i&2?h.y:-h.y,z=i&4?h.z:-h.z;p[i]=c+V3{x*cs+z*sn,y,-x*sn+z*cs};}
  face(p[0],p[2],p[3],p[1],shade);face(p[4],p[5],p[7],p[6],shade);face(p[0],p[4],p[6],p[2],shade);face(p[1],p[3],p[7],p[5],shade);face(p[2],p[6],p[7],p[3],shade);face(p[0],p[1],p[5],p[4],shade);}};
static void buildLab(){ // one poured slab lying in the grass, older than anybody here, with a hatch in it that is shut
 float mean=0;for(float x:{-1.f,0.f,1.f})for(float z:{-1.f,0.f,1.f}){V3 w=camp+facing(campYaw).turn({x*slabHalf,0,z*slabLong});mean+=ground(w.x,w.z)/9;}
 labFloor=mean;Thing& t=thing[LabT];t={true,{camp.x,labFloor,camp.z},Q(),0,int(ti.size()),0,{}};const Q turn=facing(campYaw);const float W=slabHalf,L=slabLong,H=slabTop;
 slab_={true,camp.x,camp.z,cosf(campYaw),sinf(campYaw),W-.05f,L-.05f,labFloor+H};
 RNG r{hash1(U(camp.x*8)*31u+U(camp.z*8))|1u};r.next();auto in=[&](float a,float b){return a+(b-a)*r.next();};const U kind_=r.v;
 auto n3=[&](V3 p,float s){return ::noise(p.x/s+p.y*.37f/s+17,p.z/s+p.y*.91f/s+5,kind_)+.0f;};
 auto land=[&](V3 p){V3 w=camp+turn.turn({p.x,0,p.z});return ground(w.x,w.z)-labFloor;};
 // Edges have gone round, and here and there a piece has gone altogether.
 auto worn_=[&](V3 p){float q=n3(p,.55f),big=n3(p*1.f+V3{9,3,1},1.1f);return .020f+.045f*q+.17f*sm(.62f,.90f,big);};
 auto shape=[&](V3 p){
  p=p+V3{.030f*(n3(p,.9f)-.5f),.022f*(n3(p+V3{4,0,0},1.3f)-.5f),.030f*(n3(p+V3{0,7,0},.8f)-.5f)};float e=worn_(p);
  V3 q{clamp(p.x,-W+e,W-e),mn(p.y,H-e),clamp(p.z,-L+e,L-e)};V3 d=p-q;float l=size(d);if(l>1e-4f)p=q+d*(e/mx(l,e));return p;};
 auto vert=[&](V3 p,V3 n,float open_,float stuff){V3 w=turn.turn(p),m=turn.turn(n);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=90;v.u=clamp(open_);v.v=stuff;tv.push_back(v);return unsigned(tv.size()-1);};
 // A sheet of small squares from o along a and b. Normals come from the shape itself.
 auto sheet=[&](V3 o,V3 a,V3 b,float cell,auto keep,auto dark,float stuff,bool bent){int nu=mx(1,int(size(a)/cell+.5f)),nv=mx(1,int(size(b)/cell+.5f));std::vector<V3> g((nu+1)*(nv+1));std::vector<unsigned> id(g.size(),~0u);V3 flat=unit(armed::cross(a,b));
  for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){V3 p=o+a*(float(i)/nu)+b*(float(j)/nv);g[i+j*(nu+1)]=bent?shape(p):p;}
  auto get=[&](int i,int j){unsigned& k=id[i+j*(nu+1)];if(k!=~0u)return k;auto G=[&](int x,int y){return g[std::min(std::max(x,0),nu)+std::min(std::max(y,0),nv)*(nu+1)];};V3 n=armed::cross(G(i+1,j)-G(i-1,j),G(i,j+1)-G(i,j-1));n=size(n)>1e-7f?unit(n):flat;V3 p=g[i+j*(nu+1)];return k=vert(p,n,dark(p),stuff);};
  for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){V3 c=o+a*((i+.5f)/nu)+b*((j+.5f)/nv);if(!keep(c))continue;unsigned p=get(i,j),q=get(i+1,j),s=get(i,j+1),u=get(i+1,j+1);for(unsigned k:{p,q,s,q,u,s})ti.push_back(k);}};
 auto all=[](V3){return true;};const float fine=player.quality==0?.14f:.085f;
 auto foot=[&](V3 p){return .34f+.66f*sm(-.05f,.20f,p.y-land(p));};
 sheet({W,H,-L},{-2*W,0,0},{0,0,2*L},fine,all,foot,0,true);
 sheet({W,-.7f,-L},{-2*W,0,0},{0,H+.7f,0},fine,all,foot,0,true);sheet({-W,-.7f,L},{2*W,0,0},{0,H+.7f,0},fine,all,foot,0,true);
 sheet({-W,-.7f,-L},{0,0,2*L},{0,H+.7f,0},fine,all,foot,0,true);sheet({W,-.7f,L},{0,0,-2*L},{0,H+.7f,0},fine,all,foot,0,true);
 // The hatch: a steel frame let into the slab and two leaves of thick plate, rusted fast.
 auto plate=[&](V3 c,V3 h,float stuff){V3 X{h.x,0,0},Y{0,h.y,0},Z{0,0,h.z};auto up_=[&](V3){return .96f;};auto side_=[&](V3 p){return mix(.35f,.8f,sm(H-.01f,H+.05f,p.y));};
  sheet(c+X+Y-Z,X*-2.f,Z*2.f,.12f,all,up_,stuff,false);sheet(c+X-Y-Z,X*-2.f,Y*2.f,.3f,all,side_,stuff,false);sheet(c-X-Y+Z,X*2.f,Y*2.f,.3f,all,side_,stuff,false);sheet(c-X-Y-Z,Z*2.f,Y*2.f,.3f,all,side_,stuff,false);sheet(c+X-Y+Z,Z*-2.f,Y*2.f,.3f,all,side_,stuff,false);};
 const float hw=.80f,hl=.98f,y=H+.012f;const V3 o{.12f,0,-.35f};
 for(float a:{-1.f,1.f}){plate(o+V3{a*(hw+.055f),y,0},{.055f,.030f,hl+.11f},1);plate(o+V3{0,y,a*(hl+.055f)},{hw,.030f,.055f},1);
  plate(o+V3{a*(hw*.5f+.002f),y-.004f,0},{hw*.5f-.008f,.022f,hl-.010f},1);                                            // a leaf
  for(float z:{-.62f,.62f}){plate(o+V3{a*(hw-.13f),y+.030f,z},{.13f,.013f,.045f},1);plate(o+V3{a*(hw+.012f),y+.036f,z},{.026f,.026f,.075f},1);} // its hinges
  plate(o+V3{a*.15f,y+.048f,.12f},{.014f,.010f,.11f},1);for(float z:{.02f,.22f})plate(o+V3{a*.15f,y+.030f,z},{.014f,.014f,.012f},1);}          // and its handle
 plate(o+V3{0,y+.034f,-.40f},{.34f,.016f,.040f},1);for(float a:{-1.f,1.f})plate(o+V3{a*.27f,y+.040f,-.40f},{.030f,.026f,.065f},1); // the bar across both
 t.n=int(ti.size())-t.first;dirty=true;
 // What the island has done with it since: the same plants and stones as everywhere else.
 auto& grown=hollows::placed;grown.clear();auto grow=[&](V3 p,int mesh,float s,float b,float w,float range,float sink){V3 q=camp+turn.turn({p.x,0,p.z});grown.push_back({q.x,labFloor+p.y-sink,q.z,s,in(0,TAU),b,w,range,mesh});};
 auto hatch=[&](V3 p,float m){return absf(p.x-o.x)<hw+.13f+m&&absf(p.z-o.z)<hl+.13f+m;};
 // Grass has the edges and every low place where soil has gathered; ferns and heather lean in over the sides.
 for(int i=0;i<1500;i++){V3 p{in(-W+.03f,W-.03f),H-.012f,in(-L+.03f,L-.03f)};if(hatch(p,.02f))continue;float edge=mn(W-absf(p.x),L-absf(p.z)),low_=n3(p,.62f)*.65f+n3(p+V3{3,0,8},.23f)*.35f;if(low_<mix(.40f,.60f,sm(.05f,.75f,edge)))continue;float tone=in(0,1);grow(p,hollows::NBlade,in(.09f,.27f)*mix(1.25f,.8f,sm(0,.6f,edge)),clamp(.35f+.4f*(tone-.5f)),(tone<.45f?2:1)+in(0,.999f),46,.015f);}
 for(int i=0;i<150;i++){float q=in(0,1);bool long_=in(0,1)<L/(L+W);float a=i&1?1.f:-1.f;V3 p=long_?V3{a*(W+in(-.10f,.75f)),0,in(-L-.3f,L+.3f)}:V3{in(-W-.3f,W+.3f),0,a*(L+in(-.10f,.75f))};if(p.z<-L-.1f&&absf(p.x)<1.6f&&i%3)continue;
  bool over=absf(p.x)<W-.02f&&absf(p.z)<L-.02f;p.y=over?H-.01f:land(p);if(n3(p,1.5f)<.44f)continue;float tone=in(0,1);
  if(i%5<2)grow(p,hollows::NFern,in(.30f,.72f),tone*.998f+hollows::NFern,(tone<.5f?hollows::NFernA:hollows::NFernB)+in(0,.999f),74,.03f);else if(i%5<4)grow(p,hollows::NDome,in(.18f,.42f),tone*.998f+hollows::NDome,(tone<.45f?hollows::NBilberry:hollows::NHeather)+in(0,.999f),70,.03f);else grow(p,hollows::NRock,.05f+.26f*q*q*q,tone*.998f+hollows::NRock,.6f+.38f*in(0,1),80,.05f+.05f*q);}
 lab=true;}
// ---- Waking up -----------------------------------------------------------------------
struct Wake{float t=-1;V3 stand,lie;float yaw=0,out=0;};static Wake wake_;constexpr float wakeFor=7.4f;
static bool waking(){return wake_.t>=0;}
static void wakeUp(){int s=gifts::local;V3 a=standIn(s);wake_={0,fromLab(a),fromLab(a+V3{.1f,.24f,.55f}),campYaw,atan2f(pad.x-camp.x,camp.z-pad.z)};if(armed::on)armed::bring(false);black=1;foley::send(foley::Boom,.55f,.55f,0,2.5f,foley::Ambience,4,.15f);foley::send(foley::Cloth,.18f,.92f,0,.1f,foley::Ambience,2,.42f);foley::send(foley::Ping,.20f,.5f,0,.4f,foley::Ambience,3,.2f);}
static void wakeTick(float dt){
 auto& w=wake_;if(w.t<0)return;w.t+=dt;float t=w.t;
 // The lids come up twice before they stay; then he turns over and gets to his feet.
 float lids=mx(sm(.9f,1.5f,t)*(1-sm(1.7f,2.0f,t)),sm(2.2f,2.9f,t));black=mx(0,1-lids);horde::fade=black;
 float sit=sm(2.8f,4.0f,t),up_=sm(5.1f,7.0f,t),soft_=lowMotion?.30f:.62f;
 V3 p=lerp(w.lie,lerp(w.lie,w.stand,.4f)+V3{0,.55f,0},sit);p=lerp(p,w.stand+V3{0,1.66f,0},up_);p.y+=.03f*sinf(t*5)*(1-up_);
 Q lie=viewQ(w.yaw+PI-.5f,1.12f)*armed::spin({0,0,1},.55f*soft_),mid=viewQ(w.yaw+PI-.12f,-.16f)*armed::spin({0,0,1},-.20f*soft_),on_=viewQ(w.out,-.02f); // the sky, the hatch that is shut, and the way out
 lie=lie*armed::spin({1,.4f,0},.05f*sinf(t*1.9f));showFrom(p,armed::slerp(armed::slerp(lie,mid,sit),on_,up_));vx=vz=0;gifts::self().at=w.stand;
 if(t>=wakeFor){w.t=-1;viewRoll=0;black=0;player.x=w.stand.x;player.z=w.stand.z;player.yaw=w.out;player.pitch=-.02f;resetMotion();armed::bring(true);armed::man::placed=false;}}
static float washed=0; // how much of the smoke the rotor is beating flat
// ---- The light over the place ------------------------------------------------------------
static void beacon_(std::vector<float>& fx){
 if(beamUp<=.01f||(phase==Quiet_&&!cine))return;using namespace gifts;Canvas c{fx,armed::eyeAt(),armed::toWorld({0,0,-1}),7000};float d=len(pad.x-c.eye.x,pad.z-c.eye.z);
 // One column of red smoke, always climbing, thinner at the foot and leaning
 // with the wind higher up. By day it hides the sky behind it; at night the
 // burner under it lights it from below.
 const float sun_=sm(-.12f,.20f,sinf((player.hour-6)*PI/12)),tall=mix(6,430,beamUp)*mix(1,.011f,washed*(2-washed)),own=mix(.52f,.06f,sun_);const int m=player.quality==0?60:110;
 V3 foot=pad+V3{0,.15f,0};float climb=elapsed*.055f,least=d*.0030f,flick=.92f+.08f*sinf(elapsed*7.3f)*sinf(elapsed*4.1f);
 for(int i=0;i<m;i++){
  float f=(i+climb*m*.18f)/m;f-=fl(f);float y=f*(.30f+.70f*f),high=y*tall,gap=tall*(.30f+1.40f*f)/m,ends=sm(0,.012f,f)*(1-sm(.62f,1,f)); // closer together near the ground
  U seed_=hash1(U(i)*7919u+5u);float a=(seed_&1023)*TAU/1024,curl=(.1f+.017f*high);
  // Adjacent billows share a wind field. The centreline must not zigzag
  // independently at every marker, especially against a clear sky.
  float roll=.037f*high-elapsed*.47f,whirl=.014f*high-elapsed*.24f;
  float jitter=.12f*sinf(a);
  V3 p=foot+V3{player.wind*(.05f*high+.00042f*high*high)+curl*(sinf(whirl)+.39f*sinf(roll)+jitter),high,player.wind*.03f*high+curl*(cosf(whirl)+.42f*cosf(roll)-jitter)}+V3{cosf(a),0,sinf(a)}*(washed*f*13); // thrown outward along the ground
  float r=(1+3.4f*washed)*mx(mx(.46f+.046f*high,least*(1+1.1f*y)),gap*1.27f),glow_=mix(1.f,.16f,sm(0,.55f,y))*flick;
  V3 k=lerp(V3{1.15f,.020f,.012f}*(.30f+1.25f*glow_),V3{.64f,.039f,.027f}*(.81f+.16f*cosf(roll)),sun_);
  auto thick=[&](float size_,float at_,float turn){if(at_>.004f)c.put({p.x,p.y,p.z,size_,0,0,0,0,k.x,k.y,k.z,at_,turn,0,.08f+.23f*y+.04f*sinf(a+roll),own});};
  float solid=(droneOn?.30f:1.f)*ends*mix(1,.07f,washed*(2-washed))*mix(.80f,1.2f,sun_)*mix(.62f,1,sm(3,22,d));for(int n=0;n<(sun_>.4f&&d>420?3:2);n++)thick(r*(1+.12f*n),mn(1,solid*(1-.07f*n)),a+n*2.1f+elapsed*.06f*(seed_&1?1:-1));}
 if(d<130&&washed<.3f){static float puff=0;if((puff-=opticalDT)<0){puff=.07f;auto& b=armed::bit(0,foot+V3{armed::any(-.2f,.2f),.1f,armed::any(-.2f,.2f)},{player.wind*1.6f+armed::any(-.3f,.3f),armed::any(1.6f,3.f),armed::any(-.3f,.3f)},armed::any(2.5f,4.5f),armed::any(.15f,.35f));b.grow=armed::any(.6f,1.1f);b.drag=.5f;b.fall=-.12f;b.r=.62f;b.g=.07f;b.b=.05f;b.a=.42f;b.spin=armed::any(-.6f,.6f);}}}
static bool gone_=false,shownEnd=false;constexpr float cutAt=5.6f; // the ending: they have left; the result is up
// ---- The helicopter --------------------------------------------------------------------------
struct Flight{V3 p;float yaw=0,nose=0,bank=0;bool here=false;};
static Flight flight_;static float rotor=0;static V3 comesFrom(){U s=hash1(U(pad.x*8)*31u+U(pad.z*8));float a=(s&1023)*TAU/1024;return{cosf(a),0,sinf(a)};}
static V3 goesTo(){V3 o{pad.x,0,pad.z};return size(o)>300?unit(o):V3{1,0,0};}
static Flight flightAt(float left,bool leaving,float t){ // left: seconds until it is here
 Flight f;V3 above_=pad+V3{0,hover,0};float bob=.13f*sinf(elapsed*1.3f)+.07f*sinf(elapsed*2.9f+1);V3 drift{.24f*sinf(elapsed*.71f)+.08f*sinf(elapsed*1.9f),0,.22f*sinf(elapsed*.53f+2)+.07f*sinf(elapsed*1.7f)};const float idleNose=.045f+.014f*sinf(elapsed*.9f),idleBank=.022f*sinf(elapsed*.71f+1.2f)+.008f*sinf(elapsed*2.3f);
 if(!leaving){if(left>arriveIn)return f;f.here=true;float s=clamp(1-left/arriveIn),k=1-(1-s)*(1-s)*(1-s);V3 from=pad+comesFrom()*1250+V3{0,190,0};f.p=lerp(from,above_,k);
  // It comes round in a long curve, leans into it, rears back to lose its speed and then lets itself down.
  V3 d=comesFrom()*-1.f,over{-d.z,0,d.x};auto wide=[](float k){return 900*k*(1-k)*(1-k);};auto aim=[](float s){float u=mn(1,mx(0,1-s)),k=1-u*u*u;return atan2f(900*(1-k)*(1-3*k),1250);};float settle=sm(.97f,1,k);
  f.p=f.p+over*wide(k)+drift*settle;f.p.y+=26*sinf(PI*k)+bob*k+7*(1-sm(.80f,.985f,s));f.p.y=mx(f.p.y,ground(f.p.x,f.p.z)+hover*.8f+20*sm(.02f,.3f,1-k));
  f.yaw=atan2(d.x,-d.z)+aim(s);float fast=(1-s)*(1-s);f.bank=clamp((aim(s-.02f)-aim(s+.02f))*3.2f,-.42f,.42f)+idleBank*settle;
  f.nose=-.17f*fast*(1-sm(.35f,.6f,s))+.27f*sm(.42f,.70f,s)*(1-sm(.80f,.95f,s))-.05f*sinf(PI*clamp((s-.90f)/.08f))+idleNose*sm(.85f,1,s);return f;}
 f.here=true;V3 in=comesFrom()*-1.f,go=goesTo();float a=atan2(in.x,-in.z),b=atan2(go.x,-go.z),turn=sm(1.5f,6.5f,t),run=mx(0,t-3.2f);
 f.yaw=a+armed::man::round_(b-a)*turn;const float still=1-sm(3,7,t);f.p=above_+drift*still+V3{0,bob+mn(95,1.12f*mx(0,t-1.5f)*mx(0,t-1.5f)/(1+.022f*t*t)),0}+go*(1.45f*run*run*(run<12?1:0)+(run>=12?1.45f*144+34.8f*(run-12):0));f.p.y=mx(f.p.y,mx(ground(f.p.x,f.p.z),waterAt(f.p.x,f.p.z))+mix(hover*.8f,17,sm(1.5f,5.2f,t)));
 f.nose=-.25f*sm(3.0f,5.6f,t)*(1-.45f*sm(8,13,t))+idleNose*still;f.bank=-(armed::man::round_(b-a)>0?1.f:-1.f)*mn(.24f,.16f+.05f*absf(armed::man::round_(b-a)))*sinf(PI*clamp((t-1.3f)/5.4f))+idleBank*still+.02f*sinf(t*1.3f)*(1-still);return f;}
static Q shipQ(const Flight& f){return facing(f.yaw)*armed::spin({1,0,0},f.nose)*armed::spin({0,0,1},f.bank);}
// The fairlead and the attached end of each cable use one airframe socket.
static V3 outlet(int slot){return {(slot&1)?-1.52f:1.52f,1.44f,(slot&2)?-1.10f:-1.91f};}
static V3 pulley(const Flight& f,int slot){return f.p+shipQ(f).turn(outlet(slot));}
static void hoists(){
 Thing& t=thing[HoistT];t={false,{},Q(),0,int(ti.size()),0,{}};
 for(int i=0;i<4;i++){
  V3 at=outlet(i);float side=at.x<0?-1:1;
  Shaper s{at,Q()};
  s.box({-.43f*side,.32f,0},{.45f,.081f,.105f},44);
  s.box({-.64f*side,.18f,0},{.26f,.35f,.19f},41);
  s.box({0,.22f,0},{.152f,.168f,.188f},38);
  s.box({0,.10f,0},{.155f,.022f,.19f},68);
  s.box({0,.034f,0},{.063f,.049f,.074f},89);
 }
 t.n=int(ti.size())-t.first;
}
static bool loadShip(){ // hull, rotor, tail rotor
 static std::vector<Vert> v[3];static std::vector<unsigned> x[3];static bool tried=false,good=false;
 if(!tried){tried=true;std::string dir=shipFolder+"/hind.bin";FILE* f=fopen(dir.c_str(),"rb");if(f){char m[4];U n;good=fread(m,4,1,f)==1&&!memcmp(m,"HEL1",4)&&fread(&n,4,1,f)==1&&n==3;for(int k=0;good&&k<3;k++){U c[2];good=fread(c,8,1,f)==1&&c[0]>2&&c[0]<60000&&c[1]>2&&c[1]<300000&&c[1]%3==0;if(!good)break;v[k].resize(c[0]);x[k].resize(c[1]);good=fread(v[k].data(),sizeof(Vert),c[0],f)==c[0]&&fread(x[k].data(),4,c[1],f)==c[1];for(U i:x[k])good=good&&i<c[0];}fclose(f);}}
 if(good)for(int k=0;k<3;k++){Thing& t=thing[HullT+k];unsigned b=unsigned(tv.size());t={false,{},Q(),0,int(ti.size()),int(x[k].size()),{}};for(auto& a:v[k])tv.push_back(a);for(U i:x[k])ti.push_back(b+i);}
 if(good)hoists();
 dirty=true;
 static bool painted=false;if(!painted&&good&&ware::ready&&ware::prog){painted=true;if(!armed::man::packed(shipFolder+"/hind_a.pic",shipSkin[0],armed::unitA)||!armed::man::packed(shipFolder+"/hind_n.pic",shipSkin[1],armed::unitN))shipSkin[0]=0;}return good;}
static void shipTick(float dt){
 // Track the aircraft past the score reveal. Settle into a held shot
 // offshore instead of flying outside the streamed world on a long pause.
 float coast=clock_-cutAt;
 float endTime=clamp((coast-17.f)/6.f);
 float flightTime=mn(17.f,coast)+6.f*(endTime-endTime*endTime*endTime+.5f*endTime*endTime*endTime*endTime);
 flight_=phase==Heart?flightAt(route.limit,false,0):cine?flightAt(0,gone_,flightTime+1.5f):Flight();auto& f=flight_;for(int k:{HullT,RotorT,TailT,HoistT})thing[k].here=f.here;{float w=f.here?1-sm(14,44,size(f.p-pad)):0;washed+=(w-washed)*mn(1,dt*(w>washed?1.6f:.10f));}{float w=f.here?1-sm(7,24,f.p.y-mx(ground(f.p.x,f.p.z),waterAt(f.p.x,f.p.z))):0;rotorWash[0]=f.p.x;rotorWash[1]=f.p.z;rotorWash[2]=27;rotorWash[3]=w*1.25f;}if(!f.here)return;
 rotor=fmodf(rotor+dt*27,TAU*5);Q q=shipQ(f);auto set=[&](int k,V3 p,Q r){thing[k].p=p;thing[k].q=r;};
 set(HullT,f.p,q);set(HoistT,f.p,q);set(RotorT,f.p+q.turn({-.005f,3.40f,.08f}),q*armed::spin({0,1,0},rotor));set(TailT,f.p+q.turn({-.50f,2.92f,10.62f}),q*armed::spin({1,0,0},rotor*4.2f));
 static float beat=0;if((beat-=dt)<=0){beat=.96f;V3 d=f.p-armed::eyeAt();float l=size(d),c=cosf(player.yaw),s=sinf(player.yaw);foley::send(foley::Chop,mn(.95f,26/(14+l*.55f)),1,7*(c*d.x+s*d.z)/mx(1,l),7*(s*d.x-c*d.z)/mx(1,l),foley::Ambience,6,mn(2.f,l/343));}
 float low=f.p.y-ground(f.p.x,f.p.z),by=1-sm(8,34,size(f.p-me()));if(low<26){player.wind=mx(player.wind,.95f*by);
  static float dust=0;if((dust-=dt)<0){dust=.03f;float a=armed::any(0,TAU),r=armed::any(2,9);V3 p{f.p.x+r*cosf(a),0,f.p.z+r*sinf(a)};p.y=mx(ground(p.x,p.z),waterAt(p.x,p.z))+.1f;auto& b=armed::bit(0,p,{cosf(a)*armed::any(6,12),armed::any(.3f,1.4f),sinf(a)*armed::any(6,12)},armed::any(.6f,1.3f),armed::any(.15f,.4f));b.grow=armed::any(1.2f,2.4f);b.drag=1.6f;b.fall=-.2f;b.r=.42f;b.g=.38f;b.b=.30f;b.a=.16f*(1-player.rain*.7f);b.spin=armed::any(-2,2);}}}
// ---- Riding the winch ------------------------------------------------------
// Keep the ground simulation in place while the lens follows the harness.
static V3 stoodAt;
struct Ride {
 float heading=0,startPitch=0,pan=0,tilt=0;
 float doorHeading=0;
 bool clipped=false;
};
static Ride ride;
static void gather(){ // the whole horde, close enough to matter and far enough to have to run
 int want=player.quality==0?90:player.quality==1?120:150;auto place=[](float& x,float& z){for(int k=0;k<24;k++){float a=armed::any(0,TAU),r=armed::any(15,47);x=stoodAt.x+r*cosf(a);z=stoodAt.z+r*sinf(a);if(free_(x,z))return true;}return false;};
 // The rotor is the last sound on the ground. New arrivals otherwise
 // chase an unset point, and existing interceptors keep their old cut.
 auto hunt=[](horde::Zed& z){
  auto& m=z.mind;
  m.heard=m.goal=stoodAt;m.commit=0;m.course={};m.steady=0;
  m.mood=horde::Hunt;m.wake=2;m.sees=true;m.since=0;m.prone=0;m.sleeper=false;
 };
 for(auto& z:zed)if(lives(z)&&z.mind.on&&z.mind.friendId<0){float d=len(z.p.x-stoodAt.x,z.p.z-stoodAt.z);if(d>150)continue;float x,z_;if(d<15&&place(x,z_)){z.p={x,horde::floorOf(x,z_,1e6f),z_};z.v={};z.grab=0;z.s=horde::Chase;z.yaw=atan2f(stoodAt.x-x,z_-stoodAt.z);}hunt(z);}
 for(int k=0;k<220&&horde::alive<want;k++){float x,z_;if(!place(x,z_))continue;if(auto* b=spawn(x,z_)){b->yaw=atan2f(stoodAt.x-x,z_-stoodAt.z);hunt(*b);}}}
static void depart(int who){
 ride={player.yaw,player.pitch};ride.doorHeading=player.yaw;riding=(who&(1<<gifts::local))!=0;harnessGrip=0;
 armed::pulled=false;
 aboard=who;phase=Breaking;unease::danger=0;cine=true;gone_=shownEnd=false;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);loose.on=false;viewRoll=0;lampOn=false;director.grab=0;vx=vz=0;
 stoodAt={};int n=0;for(int i=0;i<4;i++)if(who>>i&1){V3 p=i==gifts::local?me():gifts::party[i].at;stoodAt=stoodAt+p;++n;}stoodAt=n?stoodAt*(1.f/n):pad;
 if(!gifts::client)gather();say(Out1);}
static void fromAbove(V3 p,V3 way,float roll){ // the walker keeps his place: only the picture is taken from here
 auto keep=player;float eye_=eyeHeight,feet_=feet;float yaw_=atan2f(way.x,-way.z),pitch_=asinf(clamp(way.y,-.99f,.99f));showFrom(p,viewQ(yaw_,pitch_)*armed::spin({0,0,1},roll+1e-4f));
 drone[0]=player.x;drone[1]=eyeHeight;drone[2]=player.z;drone[3]=player.yaw;drone[4]=player.pitch;player=keep;eyeHeight=eye_;feet=feet_;droneOn=true;}
// A short slack phase, then a damped pendulum with a shortening radius.
// Integrate in seconds so a slow frame cannot kick the load across the hull.
static void reel(armed::man::Winch& line,V3 belt,V3 hook,V3 along,int i,float t){
 line.lockTime=.89f+.085f*i;
 const float start=line.lockTime+.04f;
 float u=sm(start,5.48f,t),lower=.51f+.49f*sm(-.05f,start,t);
 V3 side{-along.z,0,along.x},up{0,1,0},drop=hook-belt;
 float sign=(i&1)?-1.f:1.f;
 if(line.time<=start&&t>start)line.velocity=along*(sign*1.82f)+side*.62f;
 float remaining=mx(0,t-mx(start,line.time));
 while(remaining>.00001f){
  float dt=mn(remaining,1.f/120),at=t-remaining;
  float length=mx(1.3f,size(drop)*(1-sm(start,5.48f,at)));
  V3 gust=side*(.78f*sinf(3.2f*at+i))+along*(.34f*cosf(4.6f*at+i));
  line.velocity=line.velocity+(gust-line.swing*(9.81f/length)-line.velocity*.48f)*dt;
  line.swing=line.swing+line.velocity*dt;remaining-=dt;
 }
 line.time=t;line.grip=sm(.04f,start-.38f,t);line.load=sm(start,start+.55f,t);
 V3 axis=unit(drop);
 // Remove motion along the cable. The arc raises the rider slightly at its ends.
 V3 transverse=line.swing-axis*dot(line.swing,axis);
 transverse=transverse*(line.load*(1-sm(.72f,.995f,u)));
 float reach=mx(.01f,size(drop)*(1-u));
 float arcRise=dot(transverse,transverse)/mx(.2f,reach+__builtin_sqrtf(mx(0,reach*reach-dot(transverse,transverse))));
 line.offset=drop*u+transverse+axis*arcRise;
 line.hook=hook;
 float slack=1-sm(start-.10f,start+.50f,t);
 line.harness=lerp(hook,belt+line.offset,lower)+along*(sign*1.35f*sinf(PI*lower))+side*(slack*.46f*sinf(t*7.5f+i));
 line.attached=size(hook-line.harness)>.045f;
 // The middle of the line bows downwind, with a smaller travelling ripple.
 // Wind deflection falls off as tension builds and the free length shortens.
 float span=size(hook-line.harness);
 V3 wind=along*(sign*(1.04f*slack+.095f))+side*(.34f*slack+.050f);
 for(int k=0;k<=line.links;k++){
  float v=float(k)/line.links;
  float ripple=sinf(4.15f*t-4.6f*v+i);
  V3 bow=wind*(1+.37f*ripple)+side*((.26f*slack+.038f)*sinf(10.8f*t+10.f*v))-up*(.24f*slack);
  line.node[k]=lerp(line.harness,hook,v)+bow*(4*v*(1-v)*sm(.25f,5.6f,span));
 }
 line.pull=unit(line.node[1]-line.node[0]);
}
static void retrieve(const Flight& f,float t){
 for(int i=0;i<4;i++)if(aboard&(1<<i)){
  const bool own=i==gifts::local;
  auto& line=armed::man::winch[own?4:i];
  line.previous=line.offset;line.attached=false;
  if(gone_){line.inside=true;continue;}
  const auto* actor=&armed::man::local;
#ifdef VEYRA_SQUAD
  if(!own)actor=&armed::man::squadmates[i].actor;
#else
  if(!own)continue;
#endif
  if(!actor->placed)continue;
  line.chest=armed::man::yawQ(actor->hipYaw).turn({.090f,.045f,.155f});
  V3 belt=actor->anchor+actor->bone[armed::man::Spine2].p+line.chest;
  V3 hook=pulley(f,i);
  reel(line,belt,hook,comesFrom(),i,t);
 }
}
// The weight below the drum lags the helicopter. A small travelling bow
// bends the slack line without moving the fairlead or stretching the hook.
static V3 freeCable(V3 hook,float payout,float v){
 V3 wind=comesFrom(),side{-wind.z,0,wind.x};
 float t=elapsed,span=mx(.2f,hook.y-pad.y-1.24f)*payout;
 float x=.105f*sinf(1.62f*t)+.031f*sinf(3.13f*t+.3f);
 float z=.069f*cosf(1.4f*t+.8f);
 V3 drop=unit(V3{0,-1,0}+wind*x+side*z);
 V3 bow=wind*(.042f+.019f*sinf(3.8f*t-3*v))+side*(.021f*cosf(4.6f*t-3.5f*v));
 return hook+(drop*v+bow*(4*v*(1-v)))*span;
}
static void buildCables(){
 namespace rope=armed::cable;
 bool lowering=phase==Heart&&flight_.here&&route.limit<3.45f;
 if(!lowering&&!cine)return;
 const V3 eye=armed::eyeAt();
 const Q view=(viewQ(player.yaw,player.pitch)*armed::spin({0,0,1},viewRoll)).back();
 auto project=[&](V3 p){return view.turn(p-eye);};
 constexpr int links=armed::man::Winch::links;
 V3 path[links+1];
 if(lowering){
  V3 hook=pulley(flight_,gifts::local);
  float u=sm(3.45f,.26f,route.limit);
  for(int i=0;i<=links;i++)path[i]=project(freeCable(hook,u,1-float(i)/links));
  if(u>.001f)rope::line(path,links+1,.011f);
  rope::clasp(path[0],view.turn({0,-1,0}));
  return;
 }
 for(auto& w:armed::man::winch)if(w.attached&&(&w!=&armed::man::winch[4]||!riding)){
  for(int i=0;i<=links;i++)path[i]=project(w.node[i]);
  rope::line(path,links+1,.011f);
  rope::clasp(path[0],unit(path[0]-path[1]));
 }
 if(!riding||!armed::man::ready)return;
 const auto& w=armed::man::winch[4];
 float t=clock_,sit=sm(4.32f,5.82f,t),clip=w.lockTime;
 float pan=clamp(ride.pan,-1.27f,1.27f)*sm(3.7f,5.55f,t);
 Q body=view*armed::man::yawQ(player.yaw-pan);
 V3 lens{0,1.79f+.004f*sinf(t*4),.158f+.095f*sit};
 rope::body(body,lens,w.load,sit,t);
 auto vest=[&](V3 p){return body.turn(p-lens);};
 V3 plate{.085f,1.421f,.212f};
 V3 ring=vest(plate);
 // Two sewn loops retain the cross pin of the chest D-ring.
 for(float sign:{-1.f,1.f}){
  V3 a=vest(plate+V3{sign*.021f,-.021f,-.018f});
  V3 b=vest(plate+V3{sign*.065f,-.114f,-.063f});
  rope::barrel(a,unit(b-a),size(b-a),.016f,rope::Rubber);
 }
 rope::Tube eyelet;
 for(int i=0;i<=24;i++){
  float a=TAU*i/24;
  eyelet.ring(vest(plate+V3{.034f*cosf(a),.017f*sinf(a),.019f*sinf(a)}),
              body.turn({-.034f*sinf(a),.017f*cosf(a),.019f*cosf(a)}),.005f,rope::Steel);
 }
 if(sit>.001f)rope::cabin(body,lens+V3{0,0,1.38f*(1-sit)},sit);
 if(gone_||!w.attached)return;
 // Catch the weight, bring its open gate over the chest ring, then lift.
 float take=sm(.015f,.44f,t),seat=sm(.46f,clip,t),release=sm(4.72f,5.08f,t);
 float hold=sm(.33f,.94f,armed::man::cableHold());
 float scale=lensNow()/armed::armZoom();
 V3 palm=rope::palm();palm.x*=scale;palm.y*=scale;
 V3 up=unit(body.turn({.15f,.91f,.39f}));
 V3 down=unit(lerp(view.turn({0,-1,0}),up*-1,seat));
 V3 locked=ring-down*.141f;
 V3 clasp=lerp(palm+down*.081f,locked,seat);
 // Haul the freed clasp straight up to the drum. The guide follows
 // the actual grip centre in the weapon lens, including during recoil.
 V3 end=project(w.hook);
 V3 shoulder=body.turn({.39f,.12f,.32f});
 float windIn=sm(5.08f,5.39f,t);
 clasp=lerp(lerp(clasp,shoulder,release),end,windIn);
 V3 support=lerp(shoulder,palm,hold);
 support=lerp(support,lerp(clasp,end,.25f),release);
 for(int i=0;i<=links;i++){
  float v=float(i)/links;
  V3 free=project(freeCable(w.hook,1,1-v));
  float u=clamp((v-.166667f)/.833333f);
  V3 target=lerp(clasp,support,clamp(v*6));
  if(i>3){
   V3 bend=view.turn(w.node[i]-lerp(w.harness,w.hook,v));
   target=lerp(support,end,u)+bend*(u*(1-u)*2);
  }
  path[i]=lerp(free,target,take);
 }
 path[links]=end;
 rope::line(path,links+1,.0105f);
 float gate=sm(clip-.37f,clip-.16f,t)-sm(clip-.085f,clip+.012f,t);
 rope::clasp(path[0],down,gate+sm(4.68f,4.82f,t)-sm(4.86f,5.03f,t),
             sm(clip,clip+.12f,t)*(1-sm(4.56f,4.68f,t)));
}
static void film(float dt){
 clock_=mn(cutAt+23.f,clock_+dt);float t=mn(clock_,cutAt+9.6f);horde::hurt=horde::sting=0;cam::blood=mx(0,cam::blood-dt*2);horde::health=100;director.grab=0;
 if(!gone_&&t>=cutAt){gone_=true;if(armed::on)armed::bring(false);foley::send(foley::Whump,.55f,.7f);}
 if(!gifts::client)for(auto& z:zed)if(lives(z)&&!gone_){V3 d{z.p.x-stoodAt.x,0,z.p.z-stoodAt.z};float l=size(d);if(l<5.5f&&l>.1f){z.v=z.v*expf(-dt*6);z.p=z.p+d*(dt*3*(5.5f-l)/l);}} // the wind of it holds them off, just
 shipTick(dt);auto& f=flight_;retrieve(f,t);
 // Follow the winch, then keep looking out of the open door as the shore recedes.
 // Neither the ground actor nor the simulation origin follows the camera.
 int slot=gifts::local;
 if(!(aboard&(1<<slot))){slot=0;while(slot<3&&!(aboard&(1<<slot)))++slot;}
 auto& line=armed::man::winch[slot==gifts::local?4:slot];
 const float clip=line.lockTime,soft=lowShake?.24f:1.f;
 float load=sm(clip,clip+.48f,t),lift=sm(clip,5.48f,t);
 if(!ride.clipped&&t>=clip){
  ride.clipped=true;
  foley::send(foley::Cloth,.48f,.90f,-.2f,.24f,foley::Guns,4);
  foley::send(foley::Latch,.96f,1.12f,-.22f,.16f,foley::Guns,6,.032f);
  foley::send(foley::Bolt,.49f,.78f,-.18f,.22f,foley::Guns,5,.104f);
 }
 harnessGrip=riding&&!gone_?line.grip*(1-sm(4.84f,5.40f,t)):0;
 stow=riding?sm(4.95f,cutAt,t):0;
 float since=mx(0,t-clip),jerk=.62f*soft*expf(-since*5.3f)*sinf(23*since);
 float shake=soft*(lowMotion?.19f:.56f);
 float motor=shake*(.003f+.004f*load)*sinf(31*t);
 V3 up{0,1,0},side{cosf(ride.heading),0,sinf(ride.heading)};
 float swing=dot(line.swing,side)*line.load*(1-lift);
 V3 origin=slot==gifts::local?me():gifts::party[slot].at;
 V3 eye=origin+up*(eyeHeight-feet)+line.offset;
 V3 door=pulley(f,slot)+shipQ(f).turn({(slot&1)?-.21f:.21f,-.24f,0});
 eye=lerp(eye,door,sm(4.08f,5.45f,t));
 eye=eye+side*(shake*.038f*sinf(3.3f*t)*load)+up*(motor+.053f*jerk);
 eye.y=mx(eye.y,mx(ground(eye.x,eye.z),waterAt(eye.x,eye.z))+1.15f);
 // Follow the clip into the chest ring, glance out under load, then sit.
 float pitch=mix(ride.startPitch,-1.15f,sm(.12f,clip-.03f,t))
             +.51f*sm(clip+.23f,1.95f,t)-.44f*sm(1.95f,3.14f,t)
             -.13f*sm(3.4f,5.6f,t)+.40f*sm(6.3f,13.f,t);
 float doorYaw=f.yaw+((slot&1)?-.5f:.5f)*PI;
 // Unwrap the cabin heading before interpolation across the +/- pi boundary.
 ride.doorHeading+=armed::man::round_(doorYaw-ride.doorHeading);
 if(t>4.42f)ride.pan=mix(ride.pan,clamp(ride.pan,-1.27f,1.27f),1-expf(-dt*5.f));
 float settle=sm(4.42f,6.35f,t);
 float yaw=mix(ride.heading,ride.doorHeading,settle)+ride.pan+shake*(.11f*swing+.052f*sinf(2.9f*t)*load);
 pitch=clamp(pitch+ride.tilt-.087f*jerk+motor+.036f*shake*load*sinf(3.7f*t),-1.48f,.82f);
 float roll=shake*(.078f*swing+.042f*sinf(3.4f*t)*load+.068f*jerk)+motor*.55f;
 // The winch carries us. Do not draw the outside of the cabin around the lens.
 if(t>4.45f)for(int k:{HullT,RotorT,TailT,HoistT})thing[k].here=false;
 player.yaw=yaw;player.pitch=pitch;
 droneLens=.78f;fromAbove(eye,viewQ(yaw,pitch).turn({0,0,-1}),roll);
 cam::fuzz=0;black=0;
 if(t>cutAt-.75f)say(Out2);if(t>cutAt+2.84f)say(Out3);if(t>cutAt+7.12f)say(Out4);
 horde::fade=black;
 if(t>=cutAt+9.6f&&!shownEnd){shownEnd=true;phase=Quiet_;if(!menu){menu=1;showMap=0;turnTo(PageFallen);}}}
}
