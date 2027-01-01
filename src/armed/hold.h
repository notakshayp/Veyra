#pragma once
// Support hand targets follow the moving pump, the fixed handguard or
// the firing hand, depending on the weapon. All in the weapon's frame:
// x left, y up, z forward.
namespace armed{namespace man{
struct Clasp{V3 wrist;Q hand,finger[15];bool ready=false;};static Clasp clasps[gunsN];
// What the front hand closes on, as a rounded bar: half its width and height, the
// height of its middle, where along it the palm goes, and the piece it moves with.
struct Bar{float hx,hy,cy,where;int bone;};static const Bar bars[gunsN]={{.0265f,.0270f,.0870f,.296f,0},{},{.0165f,.0290f,.0760f,.248f,0},{.0245f,.0300f,.0520f,.310f,1},{.020f,.026f,.058f,.190f,0},{.0265f,.027f,.087f,.286f,0}};static const Bar*bar=bars;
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
 // Place the metacarpals lengthwise under the rail. Resolve the row of
 // knuckles first. Closing only the fingertips can leave joints inside it.
 float where=bar->where,tilt=.34f;
 // On short fore-ends the wrist sits lower beneath the knuckles.
 float ahead=w==3?1.11f:w==4?1.04f:w==2?.95f:.84f;
 V3 N{-sinf(tilt),cosf(tilt),0},across{-cosf(tilt),-sinf(tilt),0};
 V3 D=across*cosf(ahead)+V3{0,0,1}*sinf(ahead);
 Q under=spin({1,0,0},w==3?-.57f:w==4?-.66f:w==2?-.50f:-.36f);
 D=under.turn(D);N=under.turn(N);
 Q q=fromAxes(cross(N,D),N,D)*fromAxes(t,n,f).back();
 float hx=bar->hx,hy=bar->hy,cy=bar->cy;
 auto rootAt=[&](int k){return q.turn((bind[F+3*k]-bind[H])*handSize);};
 clasp.hand=q;
 clasp.wrist=V3{.002f,cy-hy-.014f,where}-rootAt(2);
 for(int k=1;k<5;k++){
  float clear=guard(clasp.wrist+rootAt(k));
  clasp.wrist.y-=mx(0,.011f-clear);
 }
 // Wrap each joint over the rounded corners, preserving phalanx length.
 // The index closes farther down the handguard than the little finger.
 for(int k=0;k<5;k++){
  Q have=q;V3 at_=clasp.wrist+rootAt(k);
  for(int j=0;j<3;j++){
   int b=F+k*3+j;
   V3 link=(j<2?bind[b+1]-bind[b]:(bind[b]-bind[b-1])*.85f)*handSize;
   float L=size(link);
   V3 toward;
   if(k==0){
    // Keep the thumb on the side of the rail, clear of the top accessory.
    toward={hx+.013f,cy+hy*(j==0?-.44f:j==1?.34f:.58f),at_.z+.023f};
   }else{
    float x=-hx-.010f;
    float y=cy+hy*(j==0?-.91f:j==1?.08f:.78f);
    toward={x,y,at_.z+(.021f-.005f*k)};
    if(j==0&&at_.x<x+.008f)toward.y+=.016f;
    if(j==2&&at_.y>cy+.001f)toward.x+=.010f;
   }
   V3 v=unit(toward-at_)*L;
   for(int pass=0;pass<12;pass++){
    float worst=0;V3 push{};
    for(int h=1;h<=5;h++){
     V3 p=at_+v*(h*.2f);
     float depth=.010f-guard(p);
     if(depth<=worst)continue;
     worst=depth;
     V3 a{clamp(p.x,-hx+.009f,hx-.009f),clamp(p.y-cy,-hy+.009f,hy-.009f)+cy,p.z};
     push=unit(p-a)*(depth*5/h);
    }
    if(worst<.0001f)break;
    v=unit(v+push)*L;
   }
   have=arc(have.turn(link),v)*have;
   clasp.finger[k*3+j]=have;at_=at_+v;
  }
 }
 if(getenv("CLASPSAY")){auto pt=[&](const char*n,V3 p){printf("clasp %d %-8s x %.3f y %.3f z %.3f off %.3f\n",w,n,p.x,p.y,p.z,guard(p));};pt("wrist",clasp.wrist);for(int k=0;k<5;k++){V3 a=clasp.wrist+q.turn((bind[F+k*3]-bind[H])*handSize);pt("root",a);for(int j=0;j<3;j++){V3 b=(j<2?bind[F+k*3+j+1]-bind[F+k*3+j]:(bind[F+k*3+2]-bind[F+k*3+1])*.85f)*handSize;a=a+clasp.finger[k*3+j].turn(b);pt("  joint",a);}}}
 clasp.ready=true;}
// The left hand about something round, held by nothing but itself: see signal.h.
static Clasp grasp(const Reach& h,const Clasp& rest_){
 const int H=ArmL+Hand,F=ArmL+Finger;V3 f=unit(bind[F+6]-bind[H]),t=bind[F+3]-bind[F+12];t=unit(t-f*dot(t,f));V3 n=cross(f,t);
 V3 T=unit(h.tip)*-1,D=unit(h.into-T*dot(h.into,T)),N=cross(D,T); // the thumb lies towards the near end
 Clasp c;Q q=fromAxes(T,N,D)*fromAxes(t,n,f).back();c.hand=q;
 c.wrist=h.at-N*(h.r+.011f)-D*.016f-q.turn((bind[F+6]-bind[H])*handSize);
 const V3 thumb[]={h.at-D*(h.r+.017f)+T*.030f-N*.004f,h.at-D*(h.r+.011f)+T*.014f+N*.004f,h.at-D*(h.r+.002f)+T*.002f+N*(h.r+.004f)};
 for(int k=0;k<5;k++){Q have=q;V3 joint=c.wrist+q.turn((bind[F+3*k]-bind[H])*handSize);
  for(int j=0;j<3;j++){int b=F+3*k+j;V3 link=(j<2?bind[b+1]-bind[b]:(bind[b]-bind[b-1])*.85f)*handSize;
   if(!k)have=arc(have.turn(link),thumb[j]-joint)*have;
   else have=spin(T,-h.curl*(j==0?.60f+.06f*k:j==1?1.12f:.66f))*have;
   c.finger[k*3+j]=have;joint=joint+have.turn(link);}}
 float w=h.w;c.wrist=lerp(rest_.wrist,c.wrist,w);c.hand=slerp(rest_.hand,c.hand,w);for(int i=0;i<15;i++)c.finger[i]=slerp(rest_.finger[i],c.finger[i],w);c.ready=true;return c;}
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
