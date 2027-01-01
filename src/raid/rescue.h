#pragma once
// How it starts and how it ends: a bunker door that has shut behind you, with the
// laboratory somewhere under it, a red light a long way off, and a helicopter.
namespace raid{
constexpr float doorHalf=.99f,doorTall=2.07f,frontHalf=2.25f,frontTall=2.61f,backLong=7.2f,reveal=.62f;
constexpr float holdFor=165,arriveIn=32,hover=9.2f,above=7.2f; // seconds, and metres
static float labFloor=0;
static float beamUp=0;static int aboard=0;static float boarding=0;
static V3 inLab(float x,float z){float c=cosf(campYaw),s=sinf(campYaw),X=x-camp.x,Z=z-camp.z;return{X*c+Z*s,0,-X*s+Z*c};} // the door looks along -z
static V3 fromLab(V3 a){V3 p=camp+facing(campYaw).turn({a.x,0,a.z});p.y=ground(p.x,p.z)+a.y;return p;}
struct Shaper{ // boxes and sheets into the shared prop mesh, in the frame of q
 V3 o;Q q;void face(V3 a,V3 b,V3 c,V3 d,int shade){V3 n=unit(armed::cross(b-a,c-a));unsigned k=unsigned(tv.size());V3 m=q.turn(n);for(V3 p:{a,b,c,d}){V3 w=o+q.turn(p);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=(signed char)shade;tv.push_back(v);}for(unsigned i:{0,1,2,0,2,3})ti.push_back(k+i);}
 void box(V3 c,V3 h,int shade,float turn=0){V3 p[8];float cs=cosf(turn),sn=sinf(turn);for(int i=0;i<8;i++){float x=i&1?h.x:-h.x,y=i&2?h.y:-h.y,z=i&4?h.z:-h.z;p[i]=c+V3{x*cs+z*sn,y,-x*sn+z*cs};}
  face(p[0],p[2],p[3],p[1],shade);face(p[4],p[5],p[7],p[6],shade);face(p[0],p[4],p[6],p[2],shade);face(p[1],p[3],p[7],p[5],shade);face(p[2],p[6],p[7],p[3],shade);face(p[0],p[1],p[5],p[4],shade);}};
static void buildLab(){ // one poured block dug into the bank, older than anybody here; only its face shows
 labFloor=camp.y+.04f;Thing& t=thing[LabT];t={true,{camp.x,labFloor,camp.z},Q(),0,int(ti.size()),0,{}};const Q turn=facing(campYaw);const float W=frontHalf,H=frontTall,D=doorHalf,T=doorTall,B=backLong,R=reveal;
 RNG r{hash1(U(camp.x*8)*31u+U(camp.z*8))|1u};r.next();auto in=[&](float a,float b){return a+(b-a)*r.next();};const U kind_=r.v;
 auto n3=[&](V3 p,float s){return ::noise(p.x/s+p.y*.37f/s+17,p.z/s+p.y*.91f/s+5,kind_)+.0f;};
 auto land=[&](V3 p){V3 w=camp+turn.turn({p.x,0,p.z});return ground(w.x,w.z)-labFloor;};
 // Edges have gone round, and here and there a piece has gone altogether.
 auto worn_=[&](V3 p){float q=n3(p,.55f),big=n3(p*1.f+V3{9,3,1},1.3f);return .022f+.055f*q+.20f*sm(.66f,.90f,big);};
 auto shape=[&](V3 p){
  p=p+V3{.018f*(n3(p,1.1f)-.5f),.014f*(n3(p+V3{4,0,0},.9f)-.5f),.020f*(n3(p+V3{0,7,0},.8f)-.5f)};float e=worn_(p);
  V3 q{clamp(p.x,-W+e,W-e),mn(p.y,H-e),mx(p.z,e)};V3 d=p-q;float l=size(d);if(l>1e-4f&&p.z<B-1)p=q+d*(e/mx(l,e));
  // Round the mouth of the doorway as well.
  float ox=absf(p.x)-D,oy=p.y-T,m=worn_(p+V3{0,0,5})*.8f;if(p.z<R+.05f&&p.y<T+m&&ox<m){float side=mx(ox,oy),in_=p.z;if(side>=-.01f&&in_<m){float s=mx(0,m-side)*.5f*(1-in_/m);p.z+=s;}if(side<.02f&&in_<m){float s=(m-in_)*.45f;if(ox>oy)p.x+=(p.x<0?-1:1)*s;else p.y+=s;}}
  return p;};
 auto vert=[&](V3 p,V3 n,float open_,float stuff){V3 w=turn.turn(p),m=turn.turn(n);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=90;v.u=clamp(open_);v.v=stuff;tv.push_back(v);return unsigned(tv.size()-1);};
 // A sheet of small squares from o along a and b. Normals come from the shape itself.
 auto sheet=[&](V3 o,V3 a,V3 b,float cell,auto keep,auto dark,float stuff,bool bent){int nu=mx(1,int(size(a)/cell+.5f)),nv=mx(1,int(size(b)/cell+.5f));std::vector<V3> g((nu+1)*(nv+1));std::vector<unsigned> id(g.size(),~0u);V3 flat=unit(armed::cross(a,b));
  for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){V3 p=o+a*(float(i)/nu)+b*(float(j)/nv);g[i+j*(nu+1)]=bent?shape(p):p;}
  auto get=[&](int i,int j){unsigned& k=id[i+j*(nu+1)];if(k!=~0u)return k;auto G=[&](int x,int y){return g[std::min(std::max(x,0),nu)+std::min(std::max(y,0),nv)*(nu+1)];};V3 n=armed::cross(G(i+1,j)-G(i-1,j),G(i,j+1)-G(i,j-1));n=size(n)>1e-7f?unit(n):flat;V3 p=g[i+j*(nu+1)];return k=vert(p,n,dark(p),stuff);};
  for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){V3 c=o+a*((i+.5f)/nu)+b*((j+.5f)/nv);if(!keep(c))continue;unsigned p=get(i,j),q=get(i+1,j),s=get(i,j+1),u=get(i+1,j+1);for(unsigned k:{p,q,s,q,u,s})ti.push_back(k);}};
 auto all=[](V3){return true;};const float fine=player.quality==0?.15f:.09f;
 auto foot=[&](V3 p){return .30f+.70f*sm(-.02f,.55f,p.y-land(p));};
 auto deep=[&](V3 p){return mix(.55f,1,foot(p))*mix(1.f,.52f,sm(0,R,p.z))*mix(.62f,1,sm(T,T-.8f,p.y));};
 sheet({W,-1.1f,0},{-2*W,0,0},{0,H+1.1f,0},fine,[&](V3 c){return !(absf(c.x)<D&&c.y<T);},foot,0,true);           // the face
 sheet({W,H,0},{-2*W,0,0},{0,0,B},.16f,all,[&](V3 p){return .45f+.55f*sm(-.1f,.35f,p.y-land(p));},0,true);           // the roof, until the bank covers it
 for(float a:{-1.f,1.f}){V3 o=a<0?V3{-W,-1.1f,0}:V3{W,-1.1f,B};sheet(o,{0,0,a<0?B:-B},{0,H+1.1f,0},.16f,[&](V3 c){return c.y>land(c)-.5f;},foot,0,true);}
 for(float a:{-1.f,1.f}){V3 o=a<0?V3{-D,-.5f,R}:V3{D,-.5f,0};sheet(o,{0,0,a<0?-R:R},{0,T+.5f,0},.09f,all,deep,0,true);}sheet({-D,T,R},{0,0,-R},{2*D,0,0},.09f,all,[&](V3 p){return .34f*mix(1,.6f,sm(0,R,p.z));},0,true);
 sheet({D,.0f,-.10f},{-2*D,0,0},{0,0,R+.10f},.10f,all,[&](V3 p){return mix(.75f,.28f,sm(0,R,p.z));},0,false); // the sill
 // The door: two leaves of thick plate on heavy hinges, welded up once and long since rusted fast.
 auto plate=[&](V3 c,V3 h,float stuff){V3 X{h.x,0,0},Y{0,h.y,0},Z{0,0,h.z};auto d_=[&](V3 p){return deep({p.x,p.y,R*.8f})*mix(.72f,1,sm(D,D-.25f,absf(p.x)));};
  sheet(c+X-Y-Z,X*-2.f,Y*2.f,.25f,all,d_,stuff,false);sheet(c-X+Y+Z,Z*-2.f,X*2.f,.3f,all,[&](V3 p){return d_(p)*.9f;},stuff,false);sheet(c-X-Y-Z,X*2.f,Z*2.f,.3f,all,[&](V3 p){return d_(p)*.5f;},stuff,false);sheet(c-X-Y+Z,Z*-2.f,Y*2.f,.3f,all,[&](V3 p){return d_(p)*.7f;},stuff,false);sheet(c+X-Y-Z,Z*2.f,Y*2.f,.3f,all,[&](V3 p){return d_(p)*.7f;},stuff,false);};
 plate({0,T*.5f,R+.16f},{D+.05f,T*.5f+.05f,.02f},1); // nothing shows between the leaves but more of the same
 const float z=R-.02f;for(float a:{-1.f,1.f}){plate({a*(D*.5f+.004f),T*.5f+.012f,z+.05f},{D*.5f-.014f,T*.5f-.012f,.05f},1);
  for(float y:{.14f,T-.12f})plate({a*D*.5f,y,z-.018f},{D*.5f-.05f,.052f,.020f},1);plate({a*(D-.085f),T*.5f,z-.018f},{.042f,T*.5f-.18f,.020f},1);plate({a*.060f,T*.5f,z-.018f},{.036f,T*.5f-.18f,.020f},1);
  for(float y:{.46f,T-.46f}){plate({a*(D-.30f),y,z-.035f},{.24f,.045f,.018f},1);plate({a*(D-.035f),y,z-.050f},{.034f,.095f,.036f},1);}}
 plate({0,1.06f,z-.060f},{.46f,.040f,.018f},1);for(float a:{-1.f,1.f})plate({a*.40f,1.06f,z-.040f},{.038f,.085f,.030f},1);
 t.n=int(ti.size())-t.first;dirty=true;
 // What the island has done with it since: the same plants and stones as everywhere else.
 auto& grown=hollows::placed;grown.clear();auto grow=[&](V3 p,int mesh,float s,float b,float w,float range,float sink){V3 q=camp+turn.turn({p.x,0,p.z});grown.push_back({q.x,labFloor+p.y-sink,q.z,s,in(0,TAU),b,w,range,mesh});};
 auto onTop=[&](V3 p){return mx(H-.01f,land(p));};
 for(int i=0;i<520;i++){V3 p{in(-W+.04f,W-.04f),0,in(0,1)<.5f?in(.03f,.5f):in(.03f,4.f)};p.y=onTop(p);if(land(p)>H+.15f||n3(p,.7f)<.36f)continue;float tone=in(0,1);grow(p,hollows::NBlade,in(.13f,.34f),clamp(.35f+.4f*(tone-.5f)),(tone<.45f?2:1)+in(0,.999f),46,.015f);}
 for(int i=0;i<15;i++){V3 p{in(-W+.1f,W-.1f),0,in(.10f,2.6f)};p.y=onTop(p);float tone=in(0,1);if(i%3==0)grow(p,hollows::NFern,in(.28f,.52f),tone*.998f+hollows::NFern,(tone<.5f?hollows::NFernA:hollows::NFernB)+in(0,.999f),60,.03f);else grow(p,hollows::NDome,in(.16f,.34f),tone*.998f+hollows::NDome,(tone<.45f?hollows::NBilberry:hollows::NHeather)+in(0,.999f),70,.03f);}
 for(int i=0;i<64;i++){float a=i&1?1.f:-1.f,q=in(0,1);V3 p=i%4<2?V3{a*(W+in(-.25f,.9f)),0,in(-.75f,2.4f)}:V3{a*in(D+.05f,W+.3f),0,-in(.06f,.65f)};p.y=land(p);float tone=in(0,1);
  if(i%5<2)grow(p,hollows::NFern,in(.34f,.80f),tone*.998f+hollows::NFern,(tone<.5f?hollows::NFernA:hollows::NFernB)+in(0,.999f),74,.03f);else if(i%5==2)grow(p,hollows::NDome,in(.20f,.40f),tone*.998f+hollows::NDome,(tone<.5f?hollows::NBilberry:hollows::NHeather)+in(0,.999f),70,.03f);else grow(p,hollows::NRock,.06f+.30f*q*q*q,tone*.998f+hollows::NRock,.6f+.38f*in(0,1),80,.05f+.05f*q);}
 for(int i=0;i<9;i++){V3 p{in(-D,D),0,in(-.35f,R-.1f)};p.y=p.z>-.1f?.0f:land(p);grow(p,hollows::NRock,in(.02f,.07f),in(0,1)*.998f+hollows::NRock,.6f+.38f*in(0,1),30,.01f);}
 auto post=[&](float x,float z_,float r_){V3 p=camp+turn.turn({x,0,z_});registerTrunk(p.x,p.z,r_);};
 for(float x=-W;x<=W+.01f;x+=.32f)post(x,absf(x)<D?R+.05f:.20f,.30f);for(float a:{-1.f,1.f}){post(a*(D+.14f),.45f,.26f);for(float z_=.5f;z_<4.6f;z_+=.42f)post(a*(W-.22f),z_,.30f);}
 lab=true;}
// ---- Waking up -----------------------------------------------------------------------
struct Wake{float t=-1;V3 stand,lie;float yaw=0,out=0;};static Wake wake_;constexpr float wakeFor=7.4f;
static bool waking(){return wake_.t>=0;}
static void wakeUp(){int s=gifts::local;V3 a=standIn(s);wake_={0,fromLab(a),fromLab(a+V3{.1f,.24f,.55f}),campYaw,atan2f(pad.x-camp.x,camp.z-pad.z)};if(armed::on)armed::bring(false);black=1;foley::send(foley::Boom,.55f,.55f,0,2.5f,foley::Ambience,4,.15f);foley::send(foley::BreatheHard,.5f,.85f,0,.1f,foley::Dead,4,1.1f);foley::send(foley::Ping,.20f,.5f,0,.4f,foley::Ambience,3,.2f);}
static void wakeTick(float dt){
 auto& w=wake_;if(w.t<0)return;w.t+=dt;float t=w.t;
 // The lids come up twice before they stay; then he turns over and gets to his feet.
 float lids=mx(sm(.9f,1.5f,t)*(1-sm(1.7f,2.0f,t)),sm(2.2f,2.9f,t));black=mx(0,1-lids);horde::fade=black;
 float sit=sm(2.8f,4.0f,t),up_=sm(5.1f,7.0f,t),soft_=lowMotion?.5f:1.f;
 V3 p=lerp(w.lie,lerp(w.lie,w.stand,.4f)+V3{0,.55f,0},sit);p=lerp(p,w.stand+V3{0,1.66f,0},up_);p.y+=.03f*sinf(t*5)*(1-up_);
 Q lie=viewQ(w.yaw+PI-.5f,1.12f)*armed::spin({0,0,1},.55f*soft_),mid=viewQ(w.yaw+PI-.12f,.10f)*armed::spin({0,0,1},-.20f*soft_),on_=viewQ(w.out,-.02f); // the sky, the door that is shut, and the way out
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
  U seed_=hash1(U(i)*7919u+5u);float a=(seed_&1023)*TAU/1024,curl=(.10f+.022f*high)*(.5f+.5f*((seed_>>10&255)/255.f));
  V3 p=foot+V3{player.wind*(.05f*high+.00042f*high*high)+curl*sinf(a+elapsed*.35f),high,player.wind*.03f*high+curl*cosf(a-elapsed*.29f)}+V3{cosf(a),0,sinf(a)}*(washed*f*13); // thrown outward along the ground
  float r=(1+3.4f*washed)*mx(mx(.34f+.030f*high,least*(1+.9f*y)),gap*1.15f),glow_=mix(1.f,.16f,sm(0,.55f,y))*flick;
  V3 k=lerp(V3{1.15f,.020f,.012f}*(.30f+1.25f*glow_),V3{.74f,.040f,.034f},sun_);
  auto thick=[&](float size_,float at_,float turn){if(at_>.004f)c.put({p.x,p.y,p.z,size_,0,0,0,0,k.x,k.y,k.z,at_,turn,0,.10f+.16f*y,own});};
  float solid=(droneOn?.30f:1.f)*ends*mix(1,.07f,washed*(2-washed))*mix(.80f,1.2f,sun_)*mix(.62f,1,sm(3,22,d));for(int n=0;n<(sun_>.4f?d>420?6:3:2);n++)thick(r*(1+.12f*n),mn(1,solid*(1-.07f*n)),a+n*2.1f+elapsed*.06f*(seed_&1?1:-1));}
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
 f.yaw=a+armed::man::round_(b-a)*turn;const float still=1-sm(3,7,t);f.p=above_+drift*still+V3{0,bob+mn(95,1.9f*mx(0,t-1.1f)*mx(0,t-1.1f)*.55f+2*mx(0,t-9)),0}+go*(1.45f*run*run*(run<12?1:0)+(run>=12?1.45f*144+34.8f*(run-12):0));f.p.y=mx(f.p.y,mx(ground(f.p.x,f.p.z),waterAt(f.p.x,f.p.z))+17);
 f.nose=-.25f*sm(3.0f,5.6f,t)*(1-.45f*sm(8,13,t))+idleNose*still;f.bank=-(armed::man::round_(b-a)>0?1.f:-1.f)*mn(.24f,.16f+.05f*absf(armed::man::round_(b-a)))*sinf(PI*clamp((t-1.3f)/5.4f))+idleBank*still+.02f*sinf(t*1.3f)*(1-still);return f;}
static Q shipQ(const Flight& f){return facing(f.yaw)*armed::spin({1,0,0},f.nose)*armed::spin({0,0,1},f.bank);}
static bool loadShip(){ // hull, rotor, tail rotor
 static std::vector<Vert> v[3];static std::vector<unsigned> x[3];static bool tried=false,good=false;
 if(!tried){tried=true;std::string dir=shipFolder+"/hind.bin";FILE* f=fopen(dir.c_str(),"rb");if(f){char m[4];U n;good=fread(m,4,1,f)==1&&!memcmp(m,"HEL1",4)&&fread(&n,4,1,f)==1&&n==3;for(int k=0;good&&k<3;k++){U c[2];good=fread(c,8,1,f)==1&&c[0]>2&&c[0]<60000&&c[1]>2&&c[1]<300000&&c[1]%3==0;if(!good)break;v[k].resize(c[0]);x[k].resize(c[1]);good=fread(v[k].data(),sizeof(Vert),c[0],f)==c[0]&&fread(x[k].data(),4,c[1],f)==c[1];for(U i:x[k])good=good&&i<c[0];}fclose(f);}}
 if(good)for(int k=0;k<3;k++){Thing& t=thing[HullT+k];unsigned b=unsigned(tv.size());t={false,{},Q(),0,int(ti.size()),int(x[k].size()),{}};for(auto& a:v[k])tv.push_back(a);for(U i:x[k])ti.push_back(b+i);}
 dirty=true;
 static bool painted=false;if(!painted&&good&&ware::ready&&ware::prog){painted=true;if(!armed::man::packed(shipFolder+"/hind_a.pic",shipSkin[0],armed::unitA)||!armed::man::packed(shipFolder+"/hind_n.pic",shipSkin[1],armed::unitN))shipSkin[0]=0;}return good;}
static void shipTick(float dt){
 flight_=phase==Heart?flightAt(route.limit,false,0):cine?flightAt(0,gone_,clock_-cutAt+1.5f):Flight();auto& f=flight_;for(int k:{HullT,RotorT,TailT})thing[k].here=f.here;{float w=f.here?1-sm(14,44,size(f.p-pad)):0;washed+=(w-washed)*mn(1,dt*(w>washed?1.6f:.10f));}{float w=f.here?1-sm(7,24,f.p.y-mx(ground(f.p.x,f.p.z),waterAt(f.p.x,f.p.z))):0;rotorWash[0]=f.p.x;rotorWash[1]=f.p.z;rotorWash[2]=27;rotorWash[3]=w*1.25f;}if(!f.here)return;
 rotor=fmodf(rotor+dt*27,TAU*5);Q q=shipQ(f);auto set=[&](int k,V3 p,Q r){thing[k].p=p;thing[k].q=r;};
 set(HullT,f.p,q);set(RotorT,f.p+q.turn({-.005f,3.40f,.08f}),q*armed::spin({0,1,0},rotor));set(TailT,f.p+q.turn({-.50f,2.92f,10.62f}),q*armed::spin({1,0,0},rotor*4.2f));
 static float beat=0;if((beat-=dt)<=0){beat=.96f;V3 d=f.p-armed::eyeAt();float l=size(d),c=cosf(player.yaw),s=sinf(player.yaw);foley::send(foley::Chop,mn(.95f,26/(14+l*.55f)),1,7*(c*d.x+s*d.z)/mx(1,l),7*(s*d.x-c*d.z)/mx(1,l),foley::Ambience,6,mn(2.f,l/343));}
 float low=f.p.y-ground(f.p.x,f.p.z),by=1-sm(8,34,size(f.p-me()));if(low<26){player.wind=mx(player.wind,.95f*by);
  static float dust=0;if((dust-=dt)<0){dust=.03f;float a=armed::any(0,TAU),r=armed::any(2,9);V3 p{f.p.x+r*cosf(a),0,f.p.z+r*sinf(a)};p.y=mx(ground(p.x,p.z),waterAt(p.x,p.z))+.1f;auto& b=armed::bit(0,p,{cosf(a)*armed::any(6,12),armed::any(.3f,1.4f),sinf(a)*armed::any(6,12)},armed::any(.6f,1.3f),armed::any(.15f,.4f));b.grow=armed::any(1.2f,2.4f);b.drag=1.6f;b.fall=-.2f;b.r=.42f;b.g=.38f;b.b=.30f;b.a=.16f*(1-player.rain*.7f);b.spin=armed::any(-2,2);}}}
// ---- The last of it, seen from the air ------------------------------------------------------
// Nobody is shown climbing in. A camera in the air sees them stand under it with
// the horde closing in; the picture breaks up; then it is flying off, and the
// place where they stood belongs to the dead. That picture stays behind the result.
static V3 stoodAt;
static void gather(){ // the whole horde, close enough to matter and far enough to have to run
 int want=player.quality==0?90:player.quality==1?120:150;auto place=[](float& x,float& z){for(int k=0;k<24;k++){float a=armed::any(0,TAU),r=armed::any(15,47);x=stoodAt.x+r*cosf(a);z=stoodAt.z+r*sinf(a);if(free_(x,z))return true;}return false;};
 auto hunt=[](horde::Zed& z){z.mind.mood=horde::Hunt;z.mind.wake=2;z.mind.sees=true;z.mind.since=0;z.mind.prone=0;z.mind.sleeper=false;};
 for(auto& z:zed)if(lives(z)&&z.mind.on&&z.mind.friendId<0){float d=len(z.p.x-stoodAt.x,z.p.z-stoodAt.z);if(d>150)continue;float x,z_;if(d<15&&place(x,z_)){z.p={x,horde::floorOf(x,z_,1e6f),z_};z.v={};z.grab=0;z.s=horde::Chase;z.yaw=atan2f(stoodAt.x-x,z_-stoodAt.z);}hunt(z);}
 for(int k=0;k<220&&horde::alive<want;k++){float x,z_;if(!place(x,z_))continue;if(auto* b=spawn(x,z_)){b->yaw=atan2f(stoodAt.x-x,z_-stoodAt.z);hunt(*b);}}}
static void depart(int who){
 aboard=who;phase=Breaking;unease::danger=0;cine=true;gone_=shownEnd=false;clock_=0;hush();armed::wantFire=armed::wantAim=false;memset(keys,0,sizeof keys);loose.on=false;viewRoll=0;lampOn=false;director.grab=0;vx=vz=0;
 stoodAt={};int n=0;for(int i=0;i<4;i++)if(who>>i&1){V3 p=i==gifts::local?me():gifts::party[i].at;stoodAt=stoodAt+p;++n;}stoodAt=n?stoodAt*(1.f/n):pad;
 if(!gifts::client)gather();say(Out1);}
static void fromAbove(V3 p,V3 way,float roll){ // the walker keeps his place: only the picture is taken from here
 auto keep=player;float eye_=eyeHeight,feet_=feet;float yaw_=atan2f(way.x,-way.z),pitch_=asinf(clamp(way.y,-.99f,.99f));showFrom(p,viewQ(yaw_,pitch_)*armed::spin({0,0,1},roll+1e-4f));
 drone[0]=player.x;drone[1]=eyeHeight;drone[2]=player.z;drone[3]=player.yaw;drone[4]=player.pitch;player=keep;eyeHeight=eye_;feet=feet_;droneOn=true;}
static void film(float dt){
 clock_+=dt;float t=clock_;horde::hurt=horde::sting=0;cam::blood=mx(0,cam::blood-dt*2);horde::health=100;director.grab=0;
 if(!gone_&&t>=cutAt){gone_=true;if(armed::on)armed::bring(false);foley::send(foley::Whump,.55f,.7f);}
 if(!gifts::client)for(auto& z:zed)if(lives(z)&&!gone_){V3 d{z.p.x-stoodAt.x,0,z.p.z-stoodAt.z};float l=size(d);if(l<5.5f&&l>.1f){z.v=z.v*expf(-dt*6);z.p=z.p+d*(dt*3*(5.5f-l)/l);}} // the wind of it holds them off, just
 shipTick(dt);auto& f=flight_;V3 go=goesTo(),side_{-go.z,0,go.x},up{0,1,0},from,way;float soft_=lowShake?.3f:1.f;
 auto round=[](V3 d,float a){return V3{d.x*cosf(a)-d.z*sinf(a),0,d.x*sinf(a)+d.z*cosf(a)};};
 if(!gone_){ // over them, sinking in a slow circle
  V3 o=stoodAt-pad;o.y=0;o=size(o)>3?unit(o):side_;o=round(o,.35f-.055f*t);from=pad+o*(27-.5f*t)+up*(15.5f+.45f*t);way=unit(lerp(pad+up*6,stoodAt,.34f)-from);droneLens=.52f;
 }else{ // from behind the dead, after it; then up, until they are all there is to see
  float b=t-cutAt,k=sm(3.4f,9.6f,b);V3 mid=pad;droneLens=mix(.66f,.56f,sm(4,9,b));float s=6*sm(.3f,2,b);player.x=pad.x+go.x*s;player.z=pad.z+go.z*s;feet=ground(player.x,player.z);eyeHeight=feet+1.66f; // they crowd the place it left from
  V3 low=pad-go*(31-1.2f*b)+side_*10+up*(6.2f+.7f*b);V3 back_=round(go*-1.f,.045f*mx(0,b-4)),high=mid+back_*23+up*(12.5f+.05f*mn(60,b));from=lerp(low,high,k);
  way=unit(lerp(unit(f.p-up*2.2f-from),unit(back_*-1.f-up*.12f),sm(4.8f,9.4f,b)));if(f.here&&size(f.p-pad)>1500){for(int q:{HullT,RotorT,TailT})thing[q].here=false;}}
 from.y=mx(from.y,mx(ground(from.x,from.z),waterAt(from.x,from.z))+2.4f);float q=.0045f*soft_;way=unit(way+V3{q*sinf(t*2.1f),q*sinf(t*1.7f+1),q*sinf(t*1.3f+2)});
 static int cut=0;int shot_=gone_?2:1;if(shot_!=cut||t<=dt*1.5f){cut=shot_;resetMotion();}
 fromAbove(from,way,.012f*soft_*sinf(t*.9f));
 float near_=absf(t-cutAt),rip=1-sm(.05f,.42f,near_);cam::fuzz=lowFlash?0:mn(1,rip*.95f+.02f);black=t<.35f?1-t/.35f:1-sm(lowFlash?.05f:.03f,lowFlash?.40f:.10f,near_);horde::fade=black; // one camera lost, the next one found
 if(t>cutAt+.9f)say(Out2);if(t>cutAt+4.6f)say(Out3);
 if(t>cutAt+9.6f&&!shownEnd){shownEnd=true;phase=Quiet_;if(!menu){menu=1;showMap=0;turnTo(PageFallen);}}}
}
