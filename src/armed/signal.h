#pragma once
// The signal pistol borrows the sidearm's hands, as the projector borrows the
// rifle's. It is no seventh gun: it comes out for a flare and goes away again,
// and the sidearm's own rounds never know of it. Everything it does is a pure
// function of how far its reload has come, so a friend's looks just the same.
constexpr float signalTakes=1.65f; // seconds to break it open, feed it and close it
struct Signal{bool held=false,loaded=true;int spare=2;float u=-1;};
static Signal signal_;static bool signalNext=false,signalReady=false;static int signalBack=0;static float signalAfter=0;
static bool (*signalShot)(V3 from,V3 along)=nullptr;
static const V3 signalPaint[4]={{.014f,.19f,.025f},{.014f,.078f,.38f},{.56f,.100f,.002f},{.16f,.028f,.38f}};static int signalInk=0;
static float ease_(float a,float b,float x){x=clamp((x-a)/(b-a));return x*x*(3-2*x);}
static float signalOpen(float u){ // pushed down by the hand, a bounce at the stop, thrown shut by the wrist
 if(u<0)return 0;float d=ease_(.13f,.235f,u),s=ease_(.845f,.895f,u);return d*(1+.07f*sinf(clamp((u-.235f)/.09f)*6.28f)*(1-clamp((u-.235f)/.09f)))*(1-s);}
// What the left hand is at: something round it closes on, which way the far end
// of that points, and how tightly. w says how much of this there is.
struct Reach{float w=0;V3 at,tip{0,0,1},into{-.86f,.42f,0};float r=.0115f,curl=1;};
// Where the barrel, hammer and flares are, in the pistol's own frame. Tracks:
// 2 barrel, 4 chambered, 5 hammer, 6 and 7 spares.
static Reach signalPose(const Signal& s,Pose*bones,float struck){
 const V3 hinge{0,.029f,.092f},peg{0,.046f,-.026f};
 auto about=[](V3 c,Q q){return Pose{c-q.turn(c),q};};
 const Pose gun=bones[0],barrel=about(hinge,spin({1,0,0},.98f*signalOpen(s.u)));
 float fallen=s.loaded&&s.u<0?0.f:s.u<0?clamp(struck*30):1-ease_(.13f,.20f,s.u); // opening it cocks it
 bones[2]=gun*barrel;bones[4]=bones[2];bones[5]=gun*about(peg,spin({1,0,0},.42f*fallen));bones[6]=bones[7]=bones[2];
 Reach h;if(s.u<0||s.spare<1)return h;
 const float u=s.u;const V3 foot{.032f,.028f,s.spare>1?.069f:.099f};const Q level=spin({1,0,0},PI/2);
 // Out of the clip sideways, round behind the open breech, and home.
 float out=ease_(.355f,.425f,u),round=ease_(.40f,.585f,u),home=ease_(.615f,.70f,u);
 V3 at=foot+V3{.030f*out,.020f*out,0};at=lerp(at,V3{0,.055f,-.074f},round)+V3{.030f,.004f,0}*(4*round*(1-round));at=lerp(at,V3{0,.055f,.013f},home);
 Q turn=slerp(Q(),level,round);Pose shell=barrel*Pose{at-turn.turn(foot),turn};bones[s.spare>1?7:6]=gun*shell;
 // The palm first, on top of the barrel; then the flare, held by the middle and
 // at last by its rim, so that the thumb sends it in.
 V3 top=barrel.at({.004f,.055f+.019f,.128f}),axis=barrel.q.turn({0,0,1});
 float take=ease_(.235f,.345f,u),grip=mix(.040f,-.016f,ease_(.60f,.70f,u));
 V3 held=shell.at(foot+V3{0,grip,0}),cap=shell.q.turn({0,1,0});
 h.at=lerp(top,held,take)+V3{.026f,.010f,0}*(4*take*(1-take));h.tip=unit(lerp(axis,cap,take));h.r=mix(.004f,.0115f,take);h.curl=mix(.34f,1.f,take)-.35f*sinf(PI*take);
 h.into=lerp(V3{-.88f,.30f,.12f},V3{-.36f,.90f,0},take);
 h.at=h.at+V3{.055f,-.050f,-.030f}*ease_(.71f,.80f,u); // away, before it shuts
 h.w=ease_(.0f,.115f,u)*(1-ease_(.765f,.93f,u));return h;}
static bool signalPart(const char*n,const Signal& s){
 if(strncmp(n,"flare.",6))return false;n+=6;
 return !strcmp(n,"live")?s.loaded:!strcmp(n,"spare1")?s.spare>0:!strcmp(n,"spare2")?s.spare>1:true;}
static bool signalPistol(const std::string& dir){
 FILE* f=fopen((dir+"/flare.bin").c_str(),"rb");if(!f)return false;
 char tag[4];unsigned many=0;bool ok=fread(tag,4,1,f)==1&&!memcmp(tag,"FLG1",4)&&fread(&many,4,1,f)==1&&many&&many<9;
 std::vector<Part> ps;std::vector<Vert> vs;std::vector<unsigned> is;
 for(unsigned k=0;ok&&k<many;k++){
  char s[16];unsigned c[2];ok=fread(s,16,1,f)==1&&fread(c,8,1,f)==1&&c[0]>2&&c[0]<60000&&c[1]>2&&c[1]<200000&&c[1]%3==0;if(!ok)break;
  Part p{};memcpy(p.name,s,16);p.nv=c[0];p.ni=c[1];p.base=int(verts.size()+vs.size());p.first=int(index_.size()+is.size());
  std::vector<Vert> v(c[0]);std::vector<unsigned> i(c[1]);ok=fread(v.data(),sizeof(Vert),c[0],f)==c[0]&&fread(i.data(),4,c[1],f)==c[1];
  for(auto& a:v)ok=ok&&a.bone[0]<8&&a.share[0]==255&&a.u>=10&&a.u<24&&size({a.x,a.y,a.z})<1;
  for(auto& a:i){ok=ok&&a<c[0];a+=p.base;}
  ps.push_back(p);vs.insert(vs.end(),v.begin(),v.end());is.insert(is.end(),i.begin(),i.end());}
 fclose(f);if(!ok)return false;
 verts.insert(verts.end(),vs.begin(),vs.end());index_.insert(index_.end(),is.begin(),is.end());parts.insert(parts.end(),ps.begin(),ps.end());
 return signalReady=true;}
