#pragma once
// How the front hand holds the rifle. The recording leaves it beside the
// magazine, touching nothing. Here the palm is laid on the handguard and every
// finger joint bends until the finger meets the metal, so the hold follows from
// the two shapes. All in the weapon's frame: x left, y up, z forward.
namespace armed{namespace man{
struct Clasp{V3 wrist;Q hand,finger[15];bool ready=false;};static Clasp clasps[gunsN];
// What the front hand closes on, as a rounded bar: half its width and height, the
// height of its middle, where along it the palm goes, and the piece it moves with.
struct Bar{float hx,hy,cy,where;int bone;};static const Bar bars[gunsN]={{.0265f,.0270f,.0870f,.285f,0},{},{.0165f,.0290f,.0760f,.248f,0},{.0245f,.0300f,.0520f,.259f,1},{.020f,.026f,.058f,.190f,0}};static const Bar*bar=bars;
static float claspIs=0; // 1 while this hold is used, 0 while the recorded hand works
static float guard(V3 p){const float hx=bar->hx,hy=bar->hy,r=.009f;float x=absf(p.x)-(hx-r),y=absf(p.y-bar->cy)-(hy-r);return len(mx(x,0),mx(y,0))+mn(mx(x,y),0)-r;} // how far a point is from the handguard, a rounded bar
static void fit(int w){bar=&bars[w];Clasp&clasp=clasps[w];
 const int H=ArmL+Hand,F=ArmL+Finger;V3 f=unit(bind[F+6]-bind[H]),t=bind[F+3]-bind[F+12];t=unit(t-f*dot(t,f));V3 n=cross(f,t); // along the fingers, towards the thumb, out of the palm
 if(w==1){
  // The pistol's second hand wraps the knuckles of the firing hand, well
  // below the slide. Use the middle knuckle as the anchor, so the wrist
  // stays behind the fingers even when the hand mesh changes.
  V3 D=unit({-.18f,.045f,1.f}),N=unit(cross(D,{0,1,0})),T=cross(N,D);
  Q q=fromAxes(T,N,D)*fromAxes(t,n,f).back();
  clasp.hand=q;
  clasp.wrist=V3{.044f,-.018f,.027f}-q.turn((bind[F+6]-bind[H])*handSize);
  for(int k=0;k<5;k++){
   Q have=q;
   V3 joint=clasp.wrist+q.turn((bind[F+3*k]-bind[H])*handSize);
   for(int j=0;j<3;j++){
    int b=F+3*k+j;
    V3 link=(j<2?bind[b+1]-bind[b]:(bind[b]-bind[b-1])*.85f)*handSize;
    if(k==0){
     const V3 thumb[]={{.037f,.019f,-.008f},{.028f,.024f,.020f},{.022f,.022f,.047f}};
     have=arc(have.turn(link),thumb[j]-joint)*have;
    }else{
     float bend=j==0?.72f+.09f*k:j==1?1.03f:.81f;
     have=spin(T,-bend)*have;
    }
    clasp.finger[k*3+j]=have;
    joint=joint+have.turn(link);
   }
  }
  clasp.ready=true;return;
 }
 float where=bar->where,tilt=w==3?.33f:w==4?.56f:.68f,ahead=w==3?.43f:.52f,thick=.0140f;if(const char*e=getenv("CLASP"))sscanf(e,"%f,%f,%f,%f",&where,&tilt,&ahead,&thick);
 V3 N{-(float)sin(tilt),(float)cos(tilt),0},side{-(float)cos(tilt),-(float)sin(tilt),0},D=unit(side*(float)cos(ahead)+V3{0,0,1}*(float)sin(ahead)),T=cross(N,D);
 Q q=fromAxes(T,N,D)*fromAxes(t,n,f).back();V3 middle{0,bar->cy,where},palm=middle;for(int i=0;i<60;i++){float d=guard(palm)-thick;palm=palm+N*d*.9f;}
 clasp.hand=q;clasp.wrist=palm-q.turn((bind[F+6]-bind[H])*(.80f*handSize)); // the heel of the fingers lies under the bar
 { // pushed in until the web between thumb and finger is against the metal: no daylight inside the fist
  const V3 heel=q.turn((bind[F+6]-bind[H])*(.80f*handSize)),web=q.turn((lerp(bind[F],bind[F+3],.45f)-bind[H])*handSize);for(int i=0;i<60;i++){float d=guard(clasp.wrist+web)-.0135f;clasp.wrist=clasp.wrist+side*clamp(d*.5f,-.004f,.004f);float e=mn(guard(clasp.wrist+heel),guard(clasp.wrist+heel*.72f))-thick*.94f;clasp.wrist=clasp.wrist+N*clamp(e*.6f,-.004f,.004f);}}
 V3 curl=q.turn(t)*-1;const float fat=.0100f;
 for(int k=1;k<5;k++){Q have=q;V3 at_=clasp.wrist+q.turn((bind[F+k*3]-bind[H])*handSize);
  for(int j=0;j<3;j++){int b=F+k*3+j;V3 bone_=j<2?bind[b+1]-bind[b]:(bind[b]-bind[b-1])*.85f;bone_=bone_*handSize;bool free_=false;float a=-.35f,most=j==0?1.45f:j==1?1.75f:1.25f;
   for(;a<most;a+=.02f){V3 v=(spin(curl,a)*have).turn(bone_);float near_=9;for(int s=3;s<=6;s++)near_=mn(near_,guard(at_+v*(s/6.f)));if(near_>fat+.001f)free_=true;else if(free_&&near_<fat)break;}if(!free_)a=j==0?.25f:.55f; // it began against the metal: a relaxed bend
   if(j==2)a=mn(a,.95f);have=spin(curl,a)*have;clasp.finger[k*3+j]=have;at_=at_+have.turn(bone_);}}
 // The thumb goes up the near side and over the top: a hand that means to keep it.
 {Q have=q;V3 at_=clasp.wrist+q.turn((bind[F]-bind[H])*handSize);const float top=bar->cy+bar->hy;
  // Stay along the side of the AK gas tube, clear of the rear sight.
  const V3 aims[3]={{bar->hx+.0120f,bar->cy+bar->hy*.03f,0},
    {bar->hx+.0055f,top-(w==2?.0140f:.0060f),0},
    {w==2?bar->hx+.007f:bar->hx*.30f,top+(w==2?-.008f:.0060f),0}};
  for(int j=0;j<3;j++){V3 b=(j<2?bind[F+j+1]-bind[F+j]:(bind[F+2]-bind[F+1])*.8f)*handSize;float l=size(b);V3 to{aims[j].x,aims[j].y,at_.z};float side_=len(to.x-at_.x,to.y-at_.y);to.z+=j==0?__builtin_sqrtf(mx(l*l-side_*side_,.10f*l*l)):.30f*l;have=arc(have.turn(b),to-at_)*have;clasp.finger[j]=have;at_=at_+have.turn(b);}}
 if(getenv("CLASPSAY")){auto pt=[&](const char*n,V3 p){printf("clasp %d %-8s x %.3f y %.3f z %.3f off %.3f\n",w,n,p.x,p.y,p.z,guard(p));};pt("wrist",clasp.wrist);for(int k=0;k<5;k++){V3 a=clasp.wrist+q.turn((bind[F+k*3]-bind[H])*handSize);pt("root",a);for(int j=0;j<3;j++){V3 b=(j<2?bind[F+k*3+j+1]-bind[F+k*3+j]:(bind[F+k*3+2]-bind[F+k*3+1])*.85f)*handSize;a=a+clasp.finger[k*3+j].turn(b);pt("  joint",a);}}}
 clasp.ready=true;}
// ---- The two armholes, closed ---------------------------------------------------
// Sleeves and trunk are drawn apart, in views of their own, and each was left
// open where they part, as is the neck without its head. A shallow dome of cloth
// goes over each hole, for the player's own view only (groups 3 and 4).
static void close_(){
 for(int g=0;g<3;g++){
  std::vector<int> of;std::vector<V3> at_;std::unordered_map<unsigned long long,int> known;auto id=[&](unsigned v){auto&p=vtx[v];auto k=[](float a){return (unsigned long long)(long(a*5000+(a<0?-.5f:.5f))+(1<<20));};unsigned long long h=k(p.x)|k(p.y)<<21|k(p.z)<<42;auto f=known.find(h);if(f!=known.end())return f->second;int n=(int)of.size();known[h]=n;of.push_back((int)v);return n;};
  struct Edge{int a,b,piece;};std::vector<Edge> e;std::unordered_map<unsigned long long,int> seen;for(size_t q=0;q<pieces_.size();q++){auto&p=pieces_[q];if(p.group!=g)continue;for(int i=0;i<p.ni;i+=3){int c[3];for(int k=0;k<3;k++)c[k]=id(idx[p.first+i+k]);for(int k=0;k<3;k++){int a=c[k],b=c[(k+1)%3];if(a==b)continue;seen[(unsigned long long)a<<32|unsigned(b)]=1;e.push_back({a,b,(int)q});}}}
  std::unordered_map<int,Edge> next;for(auto&x:e)if(!seen.count((unsigned long long)x.b<<32|unsigned(x.a)))next[x.a]=x;
  while(!next.empty()){int s=next.begin()->first,c=s;std::vector<Edge> loop;while(true){auto n=next.find(c);if(n==next.end())break;loop.push_back(n->second);c=n->second.b;next.erase(n);if(c==s)break;}
   if(c!=s||loop.size()<20)continue;V3 m;float round__=0;for(auto&x:loop){Vert&v=vtx[of[x.a]],&w=vtx[of[x.b]];m=m+V3{v.x,v.y,v.z};round__+=size(V3{v.x-w.x,v.y-w.y,v.z-w.z});}m=m*(1.f/loop.size());if(round__<.6f||(g?absf(m.x)<.15f:m.y>1.6f))continue;
   int host=loop[0].piece;Piece cap{g?pieces_[host].mat:2,g==2?4:3,0,0,(int)idx.size(),(int)vtx.size()};V3 out=unit({m.x>0?1.f:-1.f,-.5f,0});if(g==2)out=out*-1;if(g==0)out={0,1,.35f};const int rings=4,n=(int)loop.size();
   for(int r=0;r<=rings;r++)for(int i=0;i<n;i++){Vert v=vtx[of[loop[i].a]];float k=float(r)/rings;V3 p=lerp({v.x,v.y,v.z},m,k)+out*((g==2?.004f:g?.020f:.045f)*(1-(1-k)*(1-k)));v.x=p.x;v.y=p.y;v.z=p.z;V3 nn=lerp({v.n[0]/127.f,v.n[1]/127.f,v.n[2]/127.f},out,mn(1,k*1.4f));nn=unit(nn);v.n[0]=(signed char)(127*nn.x);v.n[1]=(signed char)(127*nn.y);v.n[2]=(signed char)(127*nn.z);v.u+=.03f*k;v.v+=.03f*k;
     if(k>0){float w=0;for(int q=0;q<4;q++)w+=v.share[q];(void)w;int b=m.x>0?ArmL+Up1:ArmR+Up1;if(r==rings){memset(v.share,0,4);v.bone[0]=g<2?(unsigned char)Spine2:(unsigned char)b;v.share[0]=255;}}
     vtx.push_back(v);}
   for(int r=0;r<rings;r++)for(int i=0;i<n;i++){unsigned a=cap.base+r*n+i,b=cap.base+r*n+(i+1)%n,c_=a+n,d=b+n;for(unsigned q:{b,a,c_,b,c_,d})idx.push_back(q);}
   cap.nv=(int)vtx.size()-cap.base;cap.ni=(int)idx.size()-cap.first;pieces_.push_back(cap);}
 }}
}}
