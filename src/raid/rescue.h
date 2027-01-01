#pragma once
// How it starts and how it ends: a bunker door that has shut behind you, with the
// laboratory somewhere under it, a red light a long way off, and a helicopter
// with a ladder.
namespace raid{
constexpr float doorHalf=1.05f,doorTall=2.15f,frontHalf=2.45f,frontTall=2.75f,backLong=5.6f;
constexpr float holdFor=165,arriveIn=32,hover=10.2f,ladderLong=9.3f; // seconds, and metres
static float labFloor=0;
static float beamUp=0;static int aboard=0;static float boarding=0;
static V3 inLab(float x,float z){float c=cosf(campYaw),s=sinf(campYaw),X=x-camp.x,Z=z-camp.z;return{X*c+Z*s,0,-X*s+Z*c};} // the door looks along -z
static V3 fromLab(V3 a){V3 p=camp+facing(campYaw).turn({a.x,0,a.z});p.y=ground(p.x,p.z)+a.y;return p;}
struct Shaper{ // boxes and sheets into the shared prop mesh, in the frame of q
 V3 o;Q q;void face(V3 a,V3 b,V3 c,V3 d,int shade){V3 n=unit(armed::cross(b-a,c-a));unsigned k=unsigned(tv.size());V3 m=q.turn(n);for(V3 p:{a,b,c,d}){V3 w=o+q.turn(p);Vert v{};v.x=w.x;v.y=w.y;v.z=w.z;v.n[0]=m.x*127;v.n[1]=m.y*127;v.n[2]=m.z*127;v.n[3]=(signed char)shade;tv.push_back(v);}for(unsigned i:{0,1,2,0,2,3})ti.push_back(k+i);}
 void box(V3 c,V3 h,int shade,float turn=0){V3 p[8];float cs=cosf(turn),sn=sinf(turn);for(int i=0;i<8;i++){float x=i&1?h.x:-h.x,y=i&2?h.y:-h.y,z=i&4?h.z:-h.z;p[i]=c+V3{x*cs+z*sn,y,-x*sn+z*cs};}
  face(p[0],p[2],p[3],p[1],shade);face(p[4],p[5],p[7],p[6],shade);face(p[0],p[4],p[6],p[2],shade);face(p[1],p[3],p[7],p[5],shade);face(p[2],p[6],p[7],p[3],shade);face(p[0],p[1],p[5],p[4],shade);}};
static void buildLab(){ // one old block of concrete in the grass, and a door that is shut
 enum{iron=43,grey=94,rust=-100,leaf=-118};float low=1e9f;for(float x=-frontHalf;x<=frontHalf+.01f;x+=.8f)for(float z:{-.3f,2.5f,backLong}){V3 p=fromLab({x,0,z});low=mn(low,p.y);}labFloor=mn(camp.y,low+.30f);
 Thing& t=thing[LabT];t={true,{camp.x,labFloor,camp.z},Q(),0,int(ti.size()),0,{}};Shaper s{{},facing(campYaw)};const float W=frontHalf,H=frontTall,D=doorHalf,T=doorTall,B=backLong;
 for(float a:{-1.f,1.f})s.box({a*(D+(W-D)*.5f),H*.5f-.9f,.30f},{(W-D)*.5f,H*.5f+.9f,.40f},grey);s.box({0,(H+T)*.5f,.30f},{D,(H-T)*.5f,.40f},grey);
 s.box({0,H*.5f-.9f,.70f+(B-.70f)*.5f},{W,H*.5f+.9f,(B-.70f)*.5f},grey);s.box({0,-.55f,.2f},{D,.56f,.30f},grey);
 // Two leaves of plate, rusted into each other: a few ribs, big hinges, a bar.
 for(float a:{-1.f,1.f}){s.box({a*D*.5f,T*.5f,.40f},{D*.5f-.010f,T*.5f,.06f},rust);for(float y:{.16f,1.07f,1.99f})s.box({a*D*.5f,y,.325f},{D*.5f-.04f,.05f,.028f},rust);s.box({a*(D*.5f),T*.5f,.33f},{.045f,T*.5f-.04f,.022f},rust);for(float y:{.45f,1.70f})s.box({a*(D-.07f),y,.31f},{.055f,.12f,.05f},rust);}
 s.box({.0f,1.20f,.285f},{D*.62f,.050f,.030f},rust,0);for(float a:{-1.f,1.f})s.box({a*D*.50f,1.20f,.295f},{.05f,.10f,.045f},rust);
 // What has grown over it since: grass and heather along the top, strands hanging
 // over the edges, and more of it climbing from the corners.
 RNG r{hash1(U(camp.x*8)*31u+U(camp.z*8))|1u};r.next();auto in=[&](float a,float b){return a+(b-a)*r.next();};
 auto leaf_=[&](V3 p,V3 out,float k){V3 up_=unit(V3{in(-.7f,.7f),-1,in(-.5f,.5f)}),side_=unit(armed::cross(up_,out+V3{in(-.5f,.5f),in(-.2f,.6f),in(-.5f,.5f)})),tip=p+up_*k*1.5f+out*(k*in(.1f,.7f));s.face(p,p+(tip-p)*.45f+side_*k*.55f,tip,p+(tip-p)*.45f-side_*k*.55f,leaf);};
 auto strand=[&](V3 p,V3 out,float l){V3 along=unit(armed::cross(out,{0,1,0}));float off=0,turn=in(0,6);for(float y=0;y<l;y+=in(.035f,.075f)){off+=in(-.016f,.016f);V3 q=p+along*(off+.03f*sinf(y*6+turn))+V3{0,-y,0}+out*in(.006f,.035f);float k=in(.030f,.062f)*(1-.45f*y/l);leaf_(q,out,k);if(in(0,1)<.5f)leaf_(q+along*in(-.06f,.06f),out,k*.9f);}};
 const int many=player.quality==0?34:62;
 for(int i=0;i<many;i++){float x=in(-1,1);x=(x<0?-1:1)*powf(absf(x),.62f)*W;bool middle=absf(x)<D*.8f;strand({x,H+.02f,-.10f},{0,0,-1},middle?in(.12f,.50f):in(.3f,1.9f));}
 for(float a:{-1.f,1.f})for(int i=0;i<many/2;i++)strand({a*W,H+.02f,in(-.05f,B)},{a,0,0},in(.25f,1.7f));
 for(int i=0;i<many;i++){float a=i&1?1.f:-1.f,x=a*(W-absf(in(-1,1)*in(0,1))*1.1f),h=in(.25f,1.35f);strand({x,h,-.10f},{0,0,-1},h+.15f);} // up from the ground at either side
 auto blade=[&](V3 p,float l,float w){float q=in(0,TAU);V3 side_{cosf(q)*w,0,sinf(q)*w},lean{in(-.35f,.35f)*l,l,in(-.35f,.35f)*l};V3 mid=p+V3{lean.x*.35f,l*.55f,lean.z*.35f},tip=p+lean*.96f;s.face(p-side_,mid-side_*.8f,tip,mid+side_*.8f,leaf);s.face(p-side_,mid+side_*.8f,tip,p+side_,leaf);};
 for(int i=0;i<many*9;i++){float edge=in(0,1)<.45f?in(-.08f,.25f):in(-.05f,B-.1f);V3 p{in(-W,W),H-.02f,edge};float clump=in(.10f,.42f);for(int k=0;k<3;k++)blade(p+V3{in(-.05f,.05f),0,in(-.05f,.05f)},clump*in(.6f,1.1f),in(.006f,.013f));}
 t.n=int(ti.size())-t.first;dirty=true;
 auto post=[&](float x,float z,float r_){V3 p=camp+facing(campYaw).turn({x,0,z});registerTrunk(p.x,p.z,r_);};
 for(float x=-W;x<=W+.01f;x+=.36f){post(x,-.02f,.34f);post(x,B-.3f,.34f);}for(float a:{-1.f,1.f})for(float z=.4f;z<B-.2f;z+=.42f)post(a*(W-.24f),z,.34f);
 lab=true;}
// ---- Waking up -----------------------------------------------------------------------
struct Wake{float t=-1;V3 stand,lie;float yaw=0;};static Wake wake_;constexpr float wakeFor=7.4f;
static bool waking(){return wake_.t>=0;}
static V3 standIn(int slot){static const V3 at[]={{.25f,0,-4.3f},{-1.25f,0,-4.9f},{1.7f,0,-5.0f},{.1f,0,-6.2f}};return at[slot&3];} // on the grass before the door
static void wakeUp(){int s=gifts::local;V3 a=standIn(s);wake_={0,fromLab(a),fromLab(a+V3{.1f,.24f,.55f}),campYaw};if(armed::on)armed::bring(false);black=1;foley::send(foley::Boom,.55f,.55f,0,2.5f,foley::Ambience,4,.15f);foley::send(foley::BreatheHard,.5f,.85f,0,.1f,foley::Dead,4,1.1f);foley::send(foley::Ping,.20f,.5f,0,.4f,foley::Ambience,3,.2f);}
static void wakeTick(float dt){
 auto& w=wake_;if(w.t<0)return;w.t+=dt;float t=w.t;
 // The lids come up twice before they stay; then he turns over and gets to his feet.
 float lids=mx(sm(.9f,1.5f,t)*(1-sm(1.7f,2.0f,t)),sm(2.2f,2.9f,t));black=mx(0,1-lids);horde::fade=black;
 float sit=sm(2.8f,4.0f,t),up_=sm(5.1f,7.0f,t),soft_=lowMotion?.5f:1.f;
 V3 p=lerp(w.lie,lerp(w.lie,w.stand,.4f)+V3{0,.55f,0},sit);p=lerp(p,w.stand+V3{0,1.66f,0},up_);p.y+=.03f*sinf(t*5)*(1-up_);
 Q lie=viewQ(w.yaw+PI-.5f,1.12f)*armed::spin({0,0,1},.55f*soft_),mid=viewQ(w.yaw+PI-.12f,.10f)*armed::spin({0,0,1},-.20f*soft_),on_=viewQ(w.yaw,-.02f); // the sky, the door that is shut, and the way out
 lie=lie*armed::spin({1,.4f,0},.05f*sinf(t*1.9f));showFrom(p,armed::slerp(armed::slerp(lie,mid,sit),on_,up_));vx=vz=0;gifts::self().at=w.stand;
 if(t>=wakeFor){w.t=-1;viewRoll=0;black=0;player.x=w.stand.x;player.z=w.stand.z;player.yaw=w.yaw;player.pitch=-.02f;resetMotion();armed::bring(true);armed::man::placed=false;}}
// ---- The light over the place ------------------------------------------------------------
static void beacon_(std::vector<float>& fx){
 if(beamUp<=.01f||phase==Quiet_)return;using namespace gifts;Canvas c{fx,armed::eyeAt(),armed::toWorld({0,0,-1}),7000};float d=len(pad.x-c.eye.x,pad.z-c.eye.z);
 // One column of red smoke, always climbing, thinner at the foot and leaning
 // with the wind higher up. By day it hides the sky behind it; at night the
 // burner under it lights it from below.
 const float sun_=sm(-.12f,.20f,sinf((player.hour-6)*PI/12)),tall=mix(6,430,beamUp),own=mix(.52f,.06f,sun_);const int m=player.quality==0?60:110;
 V3 foot=pad+V3{0,.15f,0};float climb=elapsed*.055f,least=d*.0030f,flick=.92f+.08f*sinf(elapsed*7.3f)*sinf(elapsed*4.1f);
 for(int i=0;i<m;i++){
  float f=(i+climb*m*.18f)/m;f-=fl(f);float y=f*(.30f+.70f*f),high=y*tall,gap=tall*(.30f+1.40f*f)/m,ends=sm(0,.012f,f)*(1-sm(.62f,1,f)); // closer together near the ground
  U seed_=hash1(U(i)*7919u+5u);float a=(seed_&1023)*TAU/1024,curl=(.10f+.022f*high)*(.5f+.5f*((seed_>>10&255)/255.f));
  V3 p=foot+V3{player.wind*(.05f*high+.00042f*high*high)+curl*sinf(a+elapsed*.35f),high,player.wind*.03f*high+curl*cosf(a-elapsed*.29f)};
  float r=mx(mx(.34f+.030f*high,least*(1+.9f*y)),gap*1.15f),glow_=mix(1.f,.16f,sm(0,.55f,y))*flick;
  V3 k=lerp(V3{1.15f,.020f,.012f}*(.30f+1.25f*glow_),V3{1.35f,.030f,.020f},sun_);
  auto thick=[&](float size_,float at_,float turn){if(at_>.004f)c.put({p.x,p.y,p.z,size_,0,0,0,0,k.x,k.y,k.z,at_,turn,0,.10f+.16f*y,own});};
  float solid=ends*mix(.80f,1.2f,sun_)*mix(.62f,1,sm(3,22,d));for(int n=0;n<(sun_>.4f?3:2);n++)thick(r*(1+.22f*n),mn(1,solid*(1-.16f*n)),a+n*2.1f+elapsed*.06f*(seed_&1?1:-1));}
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
