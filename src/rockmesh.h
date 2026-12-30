#pragma once
// Turns the rock of hollows.h into triangles, into footing for the boots and
// into light. Nothing here touches the GPU, so the walking tests use it too.
namespace hollows {
struct Vert{float x,y,z;signed char n[4];unsigned char a[4];}; // a: shelter, edge, cave share, spare
struct Chunk{int first,count;float lo[3],hi[3];};
struct Mesh{std::vector<Vert> v;std::vector<U> ix;std::vector<Chunk> chunk;};
static Mesh near_[2],middle[2],far_[2];
struct Column{float top,floor,roof;}; // relative to the site. roof 1e3: open sky. floor -1e3: no cave here
static std::vector<Column> column[2];static int colU[2],colT[2];
struct Lattice{ // one byte per node: 0 rock, 1 air
 int nu,nt,ny;float c;unsigned char* s;size_t bytes;const Box* e;
 unsigned char at(int a,int b,int y)const{return s[(size_t(b)*nu+a)*ny+y];}
};
static void pickNear(int i,float u,float t,float y,float r,Pick& k){
 k.np=k.nb=0;
 for(int j=0;j<(int)prims[i].size()&&k.np<64;j++)if(prim(prims[i][j],u,t,y)<r*1.25f+3.4f)k.p[k.np++]=j;
 for(int j=0;j<(int)boulders[i].size()&&k.nb<64;j++){auto&b=boulders[i][j];if(sq(b.u-u)+sq(b.t-t)+sq(b.y-y)<sq(r+b.far+.4f))k.b[k.nb++]=j;}
}
// Nothing floats, and no pocket is sealed inside the rock. Every column is cut
// into runs of rock and air, touching runs are joined, and whatever hangs on
// to neither the hill nor the open air is turned into its surroundings.
static void settleRock(Lattice& g){
 struct Run{int from,to;};std::vector<Run> run;std::vector<int> first(size_t(g.nu)*g.nt+1);std::vector<unsigned char> air;
 for(size_t q=0;q<size_t(g.nu)*g.nt;q++){first[q]=(int)run.size();const unsigned char* s=g.s+q*g.ny;int y=0;
  while(y<g.ny){int b=y;unsigned char v=s[y];const void* e;while(y+8<=g.ny){unsigned long long w;memcpy(&w,s+y,8);if(w!=v*0x0101010101010101ull)break;y+=8;}while(y<g.ny&&s[y]==v)y++;(void)e;run.push_back({b,y});air.push_back(v);}}
 first.back()=(int)run.size();std::vector<int> up(run.size());std::vector<long long> size(run.size());for(size_t k=0;k<run.size();k++){up[k]=(int)k;size[k]=run[k].to-run[k].from;}
 auto root=[&](int k){while(up[k]!=k)k=up[k]=up[up[k]];return k;};
 auto join=[&](size_t p,size_t q){int a=first[p],b=first[q];while(a<first[p+1]&&b<first[q+1]){if(air[a]==air[b]&&run[a].from<run[b].to&&run[b].from<run[a].to){int x=root(a),z=root(b);if(x!=z){if(size[x]<size[z])std::swap(x,z);up[z]=x;size[x]+=size[z];}}if(run[a].to<run[b].to)a++;else b++;}};
 for(int b=0;b<g.nt;b++)for(int a=0;a<g.nu;a++){size_t q=size_t(b)*g.nu+a;if(a+1<g.nu)join(q,q+1);if(b+1<g.nt)join(q,q+g.nu);}
 long long keep=(long long)(90/(g.c*g.c*g.c)); // pieces up to 90 cubic metres go
 for(size_t q=0;q<size_t(g.nu)*g.nt;q++)for(int k=first[q];k<first[q+1];k++)if(size[root(k)]<keep)memset(g.s+q*g.ny+run[k].from,!air[k],run[k].to-run[k].from);
}
struct Cellv{float x[3];int first,count;}; // planes kept for the corner normals
struct Work{
 bool active=false;int bu,bt,by;Pick pick;std::vector<short> at;std::vector<Cellv> cell;std::vector<float> planes;
 std::vector<Vert> v;std::vector<U> ix;
};
template<class F> static void each(int n,F f){
#ifdef _WIN32
 for(int j=0;j<n;j++)f(j);
#else
 std::atomic<int> next{0};auto work=[&]{for(;;){int j=next.fetch_add(4);if(j>=n)return;for(int e=j+4<n?j+4:n;j<e;j++)f(j);}};
 std::thread t[9];for(auto&x:t)x=std::thread(work);work();for(auto&x:t)x.join();
#endif
}
static void build(int i,float c,Lattice& g,Mesh& out,bool distant){
 const Box& e=extent[i];const int B=16;
 int Bu=int((e.u1-e.u0)/c)/B+1,Bt=int((e.t1-e.t0)/c)/B+1,By=int((e.y1-e.y0)/c)/B+1;
 g={Bu*B+1,Bt*B+1,By*B+1,c,nullptr,0,&e};g.bytes=size_t(g.nu)*g.nt*g.ny;g.s=(unsigned char*)geology::takePages(g.bytes);
 std::vector<Work> w(size_t(Bu)*Bt*By);
 auto U_=[&](float k){return e.u0+k*c;};auto T_=[&](float k){return e.t0+k*c;};auto Y_=[&](float k){return e.y0+k*c;};
 float R=B*c*.866f;
 auto block=[&](int a,int b,int y)->Work&{return w[(size_t(b)*Bu+a)*By+y];};
 // Which side of the rock each node is on. Blocks far from any surface get
 // one answer for all of their nodes.
 each(Bu*Bt,[&](int q){int a=q%Bu,b=q/Bu;for(int y=0;y<By;y++){
  Work& k=block(a,b,y);k.bu=a;k.bt=b;k.by=y;float cu=U_((a+.5f)*B),ct=T_((b+.5f)*B),cy=Y_((y+.5f)*B);
  pickNear(i,cu,ct,cy,R,k.pick);
  Plan P=planAt(i,cu,ct);float hi=mx(P.top,P.low),lo=mn(P.top,P.low);
  for(int s=0;s<4;s++){Plan Q=planAt(i,cu+(s&1?R:-R),ct+(s&2?R:-R));hi=mx(hi,mx(Q.top,Q.low));lo=mn(lo,mn(Q.top,Q.low));}
  bool skyward=cy-R>hi+1.5f,buried=cy+R<lo-2.5f&&!k.pick.np&&!k.pick.nb;
  if(!skyward||k.pick.nb)k.active=!buried;
  int n=a==Bu-1?B+1:B,m=b==Bt-1?B+1:B,h=y==By-1?B+1:B;
  for(int t=0;t<m;t++)for(int u=0;u<n;u++){unsigned char* s=g.s+(size_t(b*B+t)*g.nu+a*B+u)*g.ny+y*B;
   if(!k.active){memset(s,skyward,h);continue;}
   for(int v=0;v<h;v++)s[v]=rockAt(i,U_(a*B+u),T_(b*B+t),Y_(y*B+v),k.pick)<0;}
 }});
 // Slivers thinner than a cell only make splinters.
 for(int pass=0;pass<2;pass++){std::vector<std::vector<size_t>> flip(w.size());
  each((int)w.size(),[&](int q){Work& k=w[q];if(!k.active)return;for(int a=0;a<B;a++)for(int b=0;b<B;b++)for(int y=0;y<B;y++){
   int A=k.bu*B+a,T=k.bt*B+b,Y=k.by*B+y;if(!A||!T||!Y||A>=g.nu-1||T>=g.nt-1||Y>=g.ny-1)continue;size_t n=(size_t(T)*g.nu+A)*g.ny+Y,su=g.ny,st=size_t(g.nu)*g.ny;unsigned char v=g.s[n];
   bool U1=g.s[n-su]==v,U2=g.s[n+su]==v,T1=g.s[n-st]==v,T2=g.s[n+st]==v,Y1=g.s[n-1]==v,Y2=g.s[n+1]==v;
   if((!U1&&!U2)||(!T1&&!T2)||(!Y1&&!Y2))flip[q].push_back(n);}});
  for(auto&f:flip)for(size_t n:f)g.s[n]^=1;}
 settleRock(g);
 // One vertex in every cell the surface passes through, placed where the
 // planes of rock measured on the cell's edges meet.
 each((int)w.size(),[&](int q){Work& k=w[q];if(!k.active)return;bool any=false;
  std::vector<float> edge;std::vector<int> known;
  auto surfaceOn=[&](int a,int b,int y,int ax)->float*{ // crossing point and normal on a lattice edge
   int id=((a*(B+2)+b)*(B+2)+y)*3+ax;if(known.empty())known.assign((B+2)*(B+2)*(B+2)*3,-1);
   if(known[id]>=0)return edge.data()+known[id];
   float p[3]={float(k.bu*B+a),float(k.bt*B+b),float(k.by*B+y)},lo=0,hi=1;bool air=g.at(p[0],p[1],p[2]);
   auto f=[&](float s){float r[3]={p[0],p[1],p[2]};r[ax]+=s;return rockAt(i,U_(r[0]),T_(r[1]),Y_(r[2]),k.pick);};
   for(int s=0;s<5;s++){float m=.5f*(lo+hi);if((f(m)<0)==air)lo=m;else hi=m;}
   float r[3]={p[0],p[1],p[2]};r[ax]+=.5f*(lo+hi);float u=U_(r[0]),t=T_(r[1]),yy=Y_(r[2]),d=c*.17f;
   float n[3]={rockAt(i,u-d,t,yy,k.pick)-rockAt(i,u+d,t,yy,k.pick),rockAt(i,u,t-d,yy,k.pick)-rockAt(i,u,t+d,yy,k.pick),rockAt(i,u,t,yy-d,k.pick)-rockAt(i,u,t,yy+d,k.pick)};
   float l=__builtin_sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l<1e-6f){n[ax]=air?-1:1;l=1;}
   known[id]=(int)edge.size();for(float v:{r[0],r[1],r[2],n[0]/l,n[1]/l,n[2]/l})edge.push_back(v);
   return edge.data()+known[id];
  };
  for(int a=0;a<B;a++)for(int b=0;b<B;b++)for(int y=0;y<B;y++){
   int A=k.bu*B+a,T=k.bt*B+b,Y=k.by*B+y,m=0;for(int s=0;s<8;s++)m|=g.at(A+(s&1),T+(s>>1&1),Y+(s>>2))<<s;
   if(m==0||m==255)continue;
   if(!any){k.at.assign(B*B*B,-1);any=true;}
   Cellv v;v.first=(int)k.planes.size()/3;v.count=0;float pt[12][6],mean[3]={0,0,0};int n=0;
   for(int ax=0;ax<3;ax++)for(int s=0;s<4;s++){
    int o[3]={0,0,0};o[(ax+1)%3]=s&1;o[(ax+2)%3]=s>>1;int s0=o[0]|o[1]<<1|o[2]<<2,s1=s0|(1<<ax);
    if((m>>s0&1)==(m>>s1&1))continue;const float* f=surfaceOn(a+o[0],b+o[1],y+o[2],ax);memcpy(pt[n++],f,24);
   }
   for(int s=0;s<n;s++)for(int d=0;d<3;d++)mean[d]+=pt[s][d]/n;
   float x[3]={mean[0],mean[1],mean[2]};
   for(int it=0;it<14;it++){float g3[3]={0,0,0};for(int s=0;s<n;s++){float d=0;for(int j=0;j<3;j++)d+=(pt[s][j]-x[j])*pt[s][3+j];for(int j=0;j<3;j++)g3[j]+=d*pt[s][3+j];}
    for(int j=0;j<3;j++)x[j]+=g3[j]/n*1.5f+(mean[j]-x[j])*.02f;}
   const int o3[3]={A,T,Y};for(int j=0;j<3;j++)v.x[j]=clamp(x[j],o3[j]+.02f,o3[j]+.98f);
   for(int s=0;s<n;s++){for(int j=3;j<6;j++)k.planes.push_back(pt[s][j]);v.count++;}
   k.at[(a*B+b)*B+y]=(short)k.cell.size();k.cell.push_back(v);
  }});
 // Join the cells round every crossed edge. A corner takes its normal from
 // the planes that face the same way as its triangle, so breaks stay sharp.
 each((int)w.size(),[&](int q){Work& k=w[q];if(!k.active)return;
  std::vector<int> made; // up to six normals per cell, chained
  struct Key{int cell,next;signed char n[3];};std::vector<Key> keys;std::vector<std::pair<long long,int>> head;
  static thread_local std::vector<int> bucket;bucket.assign(4096,-1);
  auto corner=[&](int A,int T,int Y,const float* fn)->int{
   Work& o=block(A/B,T/B,Y/B);int ci=o.at.empty()?-1:o.at[((A%B)*B+T%B)*B+Y%B];if(ci<0)return -1;
   const Cellv& v=o.cell[ci];float n[3]={0,0,0};
   for(int s=0;s<v.count;s++){const float* p=o.planes.data()+3*(v.first+s);float d=p[0]*fn[0]+p[1]*fn[1]+p[2]*fn[2];if(d>.38f)for(int j=0;j<3;j++)n[j]+=p[j]*d;}
   float l=__builtin_sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l<.01f){n[0]=n[1]=n[2]=0;for(int s=0;s<v.count;s++)for(int j=0;j<3;j++)n[j]+=o.planes[3*(v.first+s)+j];l=__builtin_sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l<.01f){memcpy(n,fn,12);l=1;}}
   signed char b[3]={(signed char)(n[0]/l*126),(signed char)(n[2]/l*126),(signed char)(-n[1]/l*126)}; // to world axes
   int code=((A*73856093)^(T*19349663)^(Y*83492791))&0x7fffffff,h=code&4095;
   for(int e=bucket[h];e>=0;e=keys[e].next)if(keys[e].cell==code&&abs(keys[e].n[0]-b[0])+abs(keys[e].n[1]-b[1])+abs(keys[e].n[2]-b[2])<14)return e;
   Vert r;float u=U_(v.x[0]),t=T_(v.x[1]),y=Y_(v.x[2]);r.x=site[i].x+u;r.y=site[i].base+y;r.z=site[i].z-t;memcpy(r.n,b,3);r.n[3]=0;
   // Shelter: how much of the space just in front is air. Edge: how much
   // rock is missing round the point, which marks worn corners and cracks.
   auto air=[&](float dx,float dy,float dz){int a_=int(v.x[0]+dx/c+.5f),b_=int(v.x[1]+dz/c+.5f),c_=int(v.x[2]+dy/c+.5f);
    a_=a_<0?0:a_>=g.nu?g.nu-1:a_;b_=b_<0?0:b_>=g.nt?g.nt-1:b_;c_=c_<0?0:c_>=g.ny?g.ny-1:c_;return g.at(a_,b_,c_);};
   int open=0,all=0,round=0;
   for(int s=0;s<14;s++){float z=1-2*(s+.5f)/14,rr=__builtin_sqrtf(1-z*z),ph=s*2.39996f,dx=rr*cos(ph),dz=rr*sin(ph),dot=dx*n[0]/l+dz*n[1]/l+z*n[2]/l;
    round+=air(dx*.62f,z*.62f,dz*.62f);
    float hx=dx+n[0]/l,hz=dz+n[1]/l,hy=z+n[2]/l;(void)dot;for(float d:{.34f,.8f,1.7f}){open+=air(hx*d,hy*d,hz*d);all++;}}
   r.a[0]=(unsigned char)(255*open/all);r.a[1]=(unsigned char)(255*round/14);r.a[2]=r.a[3]=0;
   Key nk;nk.cell=code;nk.next=bucket[h];memcpy(nk.n,b,3);bucket[h]=(int)keys.size();keys.push_back(nk);k.v.push_back(r);return (int)k.v.size()-1;
  };
  for(int a=0;a<B;a++)for(int b=0;b<B;b++)for(int y=0;y<B;y++){
   int A=k.bu*B+a,T=k.bt*B+b,Y=k.by*B+y;unsigned char s0=g.at(A,T,Y);const int p[3]={A,T,Y};
   for(int ax=0;ax<3;ax++){
    int o[3]={A,T,Y};o[ax]++;if(g.at(o[0],o[1],o[2])==s0)continue;int b1=(ax+1)%3,b2=(ax+2)%3;if(!p[b1]||!p[b2])continue;
    const Cellv* cv[4];int cc[4][3];bool ok=true;
    for(int s=0;s<4;s++){int r[3]={A,T,Y};if(s==1||s==2)r[b1]--;if(s>=2)r[b2]--;memcpy(cc[s],r,12);Work& n=block(r[0]/B,r[1]/B,r[2]/B);
     int ci=n.at.empty()?-1:n.at[((r[0]%B)*B+r[1]%B)*B+r[2]%B];if(ci<0){ok=false;break;}cv[s]=&n.cell[ci];}
    if(!ok)continue;
    // Rock buried under the turf is never seen.
    float ly=0,lu=0,lt=0;for(int s=0;s<4;s++){lu+=.25f*U_(cv[s]->x[0]);lt+=.25f*T_(cv[s]->x[1]);ly+=.25f*Y_(cv[s]->x[2]);}
    {Plan P=planAt(i,lu,lt);float land=relief(site[i].x+lu,site[i].z-lt)-site[i].base;
     // Between the turf and the rock below it there is a gap nobody can see.
     if(P.cut>1.7f&&ly<land-.12f&&ly>mn(P.top,P.land-.3f)-1.f&&!(ax==2&&s0))continue;
     if(P.cut>2.4f&&ly<land-.55f&&(!k.pick.np||cavity(i,lu,lt,ly,k.pick.p,k.pick.np)>2.1f)&&!k.pick.nb)continue;
     if(distant&&P.cut>1.1f&&ly<land-1.2f)continue;}
    bool flip=s0; // the air side sees the front
    // Split along the shorter diagonal.
    auto gap=[&](int x,int z){float d=0;for(int j=0;j<3;j++)d+=sq(cv[x]->x[j]-cv[z]->x[j]);return d;};
    int tri[2][3]={{0,1,2},{0,2,3}};if(gap(1,3)<gap(0,2)){int alt[2][3]={{0,1,3},{1,2,3}};memcpy(tri,alt,sizeof tri);}
    for(auto&f:tri){
     const float*x=cv[f[0]]->x,*z=cv[f[1]]->x,*q3=cv[f[2]]->x;float e1[3],e2[3],n[3];for(int j=0;j<3;j++){e1[j]=z[j]-x[j];e2[j]=q3[j]-x[j];}
     for(int j=0;j<3;j++)n[j]=e1[(j+1)%3]*e2[(j+2)%3]-e1[(j+2)%3]*e2[(j+1)%3];float l=__builtin_sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l<1e-7f)continue;
     float sg=flip?-1.f:1.f;for(int j=0;j<3;j++)n[j]*=sg/l;
     int v[3];bool good=true;for(int j=0;j<3;j++){v[j]=corner(cc[f[j]][0],cc[f[j]][1],cc[f[j]][2],n);good&=v[j]>=0;}
     if(good){k.ix.push_back(v[0]);k.ix.push_back(v[flip?2:1]);k.ix.push_back(v[flip?1:2]);}
    }
   }
  }});
 // Gather blocks into columns of ground about ten metres across.
 out.v.clear();out.ix.clear();out.chunk.clear();size_t nv=0,ni=0;for(auto&k:w){nv+=k.v.size();ni+=k.ix.size();}out.v.reserve(nv);out.ix.reserve(ni);
 int G=distant?8:2;
 for(int b=0;b<Bt;b+=G)for(int a=0;a<Bu;a+=G){Chunk ch{(int)out.ix.size(),0,{1e9f,1e9f,1e9f},{-1e9f,-1e9f,-1e9f}};
  for(int b2=b;b2<b+G&&b2<Bt;b2++)for(int a2=a;a2<a+G&&a2<Bu;a2++)for(int y=0;y<By;y++){Work& k=block(a2,b2,y);U base=(U)out.v.size();
   for(auto&v:k.v){const float p[3]={v.x,v.y,v.z};for(int j=0;j<3;j++){ch.lo[j]=mn(ch.lo[j],p[j]);ch.hi[j]=mx(ch.hi[j],p[j]);}out.v.push_back(v);}
   for(U x:k.ix)out.ix.push_back(base+x);}
  ch.count=(int)out.ix.size()-ch.first;if(ch.count)out.chunk.push_back(ch);}
}
// ---- Footing -------------------------------------------------------------------------
static void footing_(int i,const Lattice& g){
 const Box& e=extent[i];colU[i]=g.nu;colT[i]=g.nt;column[i].assign(size_t(g.nu)*g.nt,Column{-1e3f,-1e3f,1e3f});Pick all=pickAll(i);
 geology::rows(0,g.nt,[&](int b){for(int a=0;a<g.nu;a++){
  Column& o=column[i][a+size_t(b)*g.nu];const unsigned char* s=g.s+(size_t(b)*g.nu+a)*g.ny;float u=e.u0+a*g.c,t=e.t0+b*g.c;Pick k;bool have=false;
  auto exact=[&](int y){ // between node y-1 and y
   if(!have){pickNear(i,u,t,e.y0+y*g.c,6,k);have=true;}
   float lo=y-1,hi=y;bool air=s[y-1];for(int q=0;q<4;q++){float m=.5f*(lo+hi);if((rockAt(i,u,t,e.y0+m*g.c,k)<0)==air)lo=m;else hi=m;}return e.y0+.5f*(lo+hi)*g.c;};
  int y=g.ny-1;while(y>0&&s[y])y--;if(y<=0)continue;o.top=exact(y+1<g.ny?y+1:y);have=false;
  // A wedged block can part a passage into two. The boots use the lower one.
  Plan P=planAt(i,u,t);int way=P.lane<2.2f?int((P.floor+1.1f-e.y0)/g.c):-1,best=0,bf=0,br=0;
  while(y>0){while(y>0&&!s[y])y--;if(y<=0)break;int r=y;while(y>0&&s[y])y--;int l=way>y&&way<=r?9999:r-y;if(l>best&&y>0){best=l;bf=y;br=r;}}
  best=mn(best,br-bf);
  if(best*g.c>1.0f){o.floor=exact(bf+1);have=false;o.roof=exact(br+1);}
 }});
}
// ---- Queries ---------------------------------------------------------------------------
inline int at(float x,float z,float& u,float& t){
 for(int i=0;i<2;i++){u=x-site[i].x;t=site[i].z-z;auto&e=extent[i];if(u>e.u0+1&&u<e.u1-1&&t>e.t0+1&&t<e.t1-1&&!column[i].empty())return i;}
 return -1;
}
// Where someone whose boots are at height `feet` stands, and what is over
// their head. A step no higher than `reach` is taken; anything else is wall.
struct Stand{float floor,roof;bool rock,under,wall;};
inline Stand stand(float x,float z,float feet,float reach=.46f){
 float u,t;int i=at(x,z,u,t);float land=ground(x,z);if(i<0)return {land,1e6f,false,false,false};
 const Box& e=extent[i];float B=site[i].base,fu=(u-e.u0)/cell,ft=(t-e.t0)/cell;int a=int(fu),b=int(ft);fu-=a;ft-=b;
 const Column* c=column[i].data()+a+size_t(b)*colU[i];float cut=planAt(i,u,t).cut;
 float h[4],r[4],w[4]={(1-fu)*(1-ft),fu*(1-ft),(1-fu)*ft,fu*ft};bool under[4],rock[4];
 for(int k=0;k<4;k++){const Column& q=c[(k&1)+(k>>1)*colU[i]];
  float top=q.top+B;rock[k]=true;
  if(cut>0&&q.floor<-999&&land>top+2.2f&&feet<land-1.f){h[k]=top;r[k]=land-.3f;under[k]=true;continue;}
  if(cut>0&&land>top){top=land;rock[k]=false;}
  if(q.floor>-999&&feet<q.roof+B-.2f&&feet<top-1.f){h[k]=q.floor+B;r[k]=q.roof+B;under[k]=true;rock[k]=true;}
  else{h[k]=top;r[k]=1e6f;under[k]=false;}
  if(feet>-1e8f&&feet<top-2.6f&&!under[k])h[k]=1e3f; // solid at this level
 }
 // Nearby nodes at one level blend into a slope. A step between them is a step.
 // Solid nodes make a wall; what the boots rest on is the open floor beside it.
 int m=0;float shut=0;for(int k=1;k<4;k++)if((h[k]<999)==(h[m]<999)?w[k]>w[m]:h[k]<999)m=k;for(int k=0;k<4;k++)if(h[k]>999)shut+=w[k];
 float s=0,y=0;Stand o{h[m],r[m],rock[m],under[m],shut>.5f};
 for(int k=0;k<4;k++)if(absf(h[k]-h[m])<.34f){s+=w[k];y+=w[k]*h[k];o.roof=mn(o.roof,r[k]);}
 // At an exact cell edge all open corners can have zero weight.
 // Keep a finite wall instead of passing a NaN into the mover.
 if(s>1e-6f)o.floor=y/s;
 else{o.floor=land;o.wall=true;}
 (void)reach;return o;
}
// The opening and the bare rock round it, for anything that wants turf.
static bool (*takenBy)(float,float)=nullptr; // ground taken by a building
inline bool clear(float x,float z,float radius=0){if(takenBy&&takenBy(x,z))return true;
 float u,t;int i=at(x,z,u,t);if(i<0)return false;Plan p=planAt(i,u,t);if(p.cut<.6f+radius)return true;
 float land=relief(x,z)-site[i].base;const Column& c=column[i][int((u-extent[i].u0)/cell+.5f)+size_t(int((t-extent[i].t0)/cell+.5f))*colU[i]];
 return c.top>land-.12f-.2f*radius;
}
// ---- Light -------------------------------------------------------------------------------
// How much of the sky reaches every point of the two hills, and from which
// side. Rays run through the rock itself, and what they strike passes on a
// share of its own light, so a bend is dark, a shaft lights the floor below
// it and pale daylight creeps a little way round a corner.
struct Glow{int nu,ny,nt;float c;std::vector<float> l;}; // four floats: average and direction
static Glow glow[2];static float enclosed_[2];
static void illuminateRock(int i,const Lattice& g){
 const Box& e=extent[i];Glow& o=glow[i];const float c=1.28f;const int K=int(c/g.c+.5f);o.c=c;
 o.nu=(g.nu-1)/K;o.nt=(g.nt-1)/K;o.ny=(g.ny-1)/K;int nu=o.nu,nt=o.nt,ny=o.ny;size_t n=size_t(nu)*nt*ny;
 std::vector<unsigned char> air(n);std::vector<float> E(n,0),next(n*4,0);
 auto id=[&](int a,int y,int b){return (size_t(b)*ny+y)*nu+a;};
 each(nt,[&](int b){for(int y=0;y<ny;y++)for(int a=0;a<nu;a++){int s=0;for(int p=0;p<2;p++)for(int q=0;q<2;q++)for(int r=0;r<2;r++)s+=g.at(a*K+1+2*p,b*K+1+2*q,y*K+1+2*r);
  // Land that no rock was built for still blocks the light.
  float u=e.u0+(a+.5f)*c,t=e.t0+(b+.5f)*c,Y=e.y0+(y+.5f)*c;Plan P=planAt(i,u,t);if(P.cut>.6f&&Y<relief(site[i].x+u,site[i].z-t)-site[i].base&&Y>P.top-1.5f)s=0;air[id(a,y,b)]=s>=3;}});
 constexpr int rays=72;static float dir[rays][3];for(int k=0;k<rays;k++){float z=1-2*(k+.5f)/rays,r=__builtin_sqrtf(1-z*z),p=k*2.3999632f;dir[k][0]=r*cos(p);dir[k][1]=z;dir[k][2]=r*sin(p);}
 for(int pass=0;pass<3;pass++){
  each(nt,[&](int b){for(int y=0;y<ny;y++)for(int a=0;a<nu;a++){size_t q=id(a,y,b);if(!air[q])continue;
   float s[4]={0,0,0,0};
   for(int k=0;k<rays;k++){const float* d=dir[k];float X=a+.5f,Y=y+.5f,Z=b+.5f,L=0;size_t last=q;
    for(int st=0;st<160;st++){X+=d[0]*.7f;Y+=d[1]*.7f;Z+=d[2]*.7f;
     if(X<0||Z<0||X>=nu||Z>=nt||Y>=ny){L=d[1]>0?1.f:.16f;break;}if(Y<0){L=0;break;}
     size_t r=id(int(X),int(Y),int(Z));if(!air[r]){L=.36f*E[last];break;}last=r;}
    s[0]+=L;s[1]+=L*d[0];s[2]+=L*d[1];s[3]+=L*d[2];}
   for(int j=0;j<4;j++)next[4*q+j]=s[j]/rays*(j?3.f:1.f);}});
  for(size_t q=0;q<n;q++)E[q]=next[4*q];
 }
 // Two gentle passes inside the air, then carry the edge values into the
 // rock so that a wall never samples the darkness behind it.
 auto soften=[&](bool fill){std::vector<float> was=next;std::vector<unsigned char> had=air;
  each(nt,[&](int b){for(int y=0;y<ny;y++)for(int a=0;a<nu;a++){size_t q=id(a,y,b);if(had[q]!=!fill)continue;float s[4]={0,0,0,0},w=0;
   for(int dz=-1;dz<=1;dz++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int A=a+dx,Y=y+dy,T=b+dz;if(A<0||Y<0||T<0||A>=nu||Y>=ny||T>=nt)continue;size_t r=id(A,Y,T);if(!had[r])continue;
    float k=(dx?1:2)*(dy?1:2)*(dz?1:2);w+=k;for(int j=0;j<4;j++)s[j]+=k*was[4*r+j];}
   if(w>0){for(int j=0;j<4;j++)next[4*q+j]=s[j]/w;if(fill)air[q]=2;}}});
  if(fill)for(auto&v:air)v=v>0;};
 soften(false);for(int k=0;k<9;k++)soften(true);
 o.l.swap(next);
}
// Share of the open sky's light at a point, 0 deep inside to 1 outside.
inline float daylight(float x,float y,float z){
 float u,t;int i=at(x,z,u,t);if(i<0)return 1;const Box&e=extent[i];const Glow&o=glow[i];if(o.l.empty())return 1;y-=site[i].base;
 float U=clamp((u-e.u0)/o.c-.5f,0,o.nu-1.01f),Y=clamp((y-e.y0)/o.c-.5f,0,o.ny-1.01f),T=clamp((t-e.t0)/o.c-.5f,0,o.nt-1.01f);if(y>e.y1-1)return 1;
 int a=int(U),b=int(Y),c=int(T);U-=a;Y-=b;T-=c;float s=0;
 for(int k=0;k<8;k++)s+=((k&1)?U:1-U)*((k&2)?Y:1-Y)*((k&4)?T:1-T)*o.l[4*((size_t(c+(k>>2))*o.ny+b+(k>>1&1))*o.nu+a+(k&1))];
 return clamp(s*1.9f);
}
static U built=0;
static void furnish(int i);
static void dig(){
 for(int i=0;i<2;i++){Lattice g,h,k;build(i,cell,g,near_[i],false);footing_(i,g);illuminateRock(i,g);geology::dropPages(g.s,g.bytes);
  build(i,.64f,k,middle[i],false);geology::dropPages(k.s,k.bytes);build(i,1.02f,h,far_[i],true);geology::dropPages(h.s,h.bytes);furnish(i);}
}
// The game digs behind its own back while shaders compile and trees are
// painted. Anything that needs the caves waits for them first.
static bool behind=false;
#ifndef _WIN32
static struct Digger{std::thread t;~Digger(){if(t.joinable())t.join();}} digger; // leaving early waits for it
static void await(){if(digger.t.joinable())digger.t.join();}
#else
static void await(){}
#endif
static void quarry(){
 built++;
#ifndef _WIN32
 await();if(behind){digger.t=std::thread(dig);return;}
#endif
 dig();
}
}
