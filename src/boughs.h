#pragma once
// Spruce, Scots pine, birch and standing deadwood, grown from maths.
// This half has no GL calls: it draws the foliage atlas, the bark maps and
// the meshes. timber.h uploads them, bakes the distant views and draws.
namespace timber {
constexpr int forms=18,cellPx=512,atlasW=2048,atlasH=1536,atlasMips=6,barkPx=512;
// 0 full spruce, 1 narrow gappy spruce, 2 old drooping spruce, 3 young
// spruce, 4 Scots pine, 5 birch, 6 twin-stem birch, 7 dead snag, 8 spruce
// flagged by the wind, 9 snapped trunk, 10 ancient spruce with a dead top,
// 11 birch thicket, 12 broad open spruce, 13 tiered spruce, 14 young pine,
// 15 old pine bent by the wind, 16 leaning birch, 17 short grey snag.
struct TreeVertex{float x,y,z,nx,ny,nz,u,v,ao,flex,phase,mat;};
struct TreeMesh{
 TreeVertex v[16000];U index[48000];int count,indices;
 int add(TreeVertex a){if(count>=16000)return 15999;v[count]=a;return count++;}
 void quad(int a,int b,int c,int d){if(indices>47990)return;int k[]={a,b,c,c,b,d};for(int i:k)index[indices++]=i;}
};
static TreeMesh nearMesh[forms],midMesh[forms];
static unsigned tree,far_,plain_,dark_; // GL programs, set by timber.h
// RGBA: coverage, lightness, and the needle's own slope across the card.
static unsigned char* sprig;
static int cx0,cy0;
// An antialiased tapered stroke, painted over whatever lies beneath it.
static void stroke(float x,float y,float X,float Y,float r,float R,float b,float B,float nx,float ny){
 float dx=X-x,dy=Y-y,l=len(dx,dy);
 if(l>26){int k=1+int(l/24);for(int i=0;i<k;i++){float s=float(i)/k,t=float(i+1)/k;stroke(x+dx*s,y+dy*s,x+dx*t,y+dy*t,mix(r,R,s),mix(r,R,t),mix(b,B,s),mix(b,B,t),nx,ny);}return;}
 float m=mx(r,R)+1,l2=mx(1e-4f,l*l);
 int x0=mx(3,fl(mn(x,X)-m)),x1=mn(cellPx-4,fl(mx(x,X)+m)+1),y0=mx(3,fl(mn(y,Y)-m)),y1=mn(cellPx-4,fl(mx(y,Y)+m)+1);
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
  float px=i-x,py=j-y,t=clamp((px*dx+py*dy)/l2),d=len(px-dx*t,py-dy*t);
  float a=clamp(mix(r,R,t)+.5f-d);if(a<=0)continue;
  auto p=sprig+4*((cy0+j)*atlasW+cx0+i);
  float A=p[0]/255.f,w=a/mx(a,A+a-A*a);
  p[0]=255*(A+a-A*a);
  p[1]=mix(p[1],255*clamp(mix(b,B,t)),w);p[2]=mix(p[2],255*clamp(.5f+.5f*nx),w);p[3]=mix(p[3],255*clamp(.5f+.5f*ny),w);
 }
}
// A shoot is a cylinder of needles. Paint the ones underneath first, dark,
// and the ones facing the eye last, each with the slope of the cylinder.
static void clothe(RNG& r,float x,float y,float X,float Y,float needleL,float needleR,float pitch,float step,float shade,float young){
 float dx=X-x,dy=Y-y,l=len(dx,dy);if(l<2)return;
 float ax=dx/l,ay=dy/l;
 // Taper individual spruce needles instead of building an opaque mat.
 // Keep the same woody axis and deterministic growth sequence.
 float fine=sm(16.f,9.f,needleL);
 needleR*=1.f-.18f*fine;
 for(int layer=0;layer<3;layer++){
  if(layer==1)stroke(x,y,X,Y,1.3f,.7f,shade*.34f,shade*.42f,0,0);
  for(float s=1;s<l;s+=step*(.6f+.8f*r.next())){
   float f=s/l,up=layer==0?-.95f+.7f*r.next():layer==1?-.35f+.7f*r.next():.3f+.7f*r.next();
   float side=(r.next()<.5f?-1.f:1.f)*__builtin_sqrtf(mx(0,1-up*up));
   float ang=pitch*(1.12f-.42f*f)*(.82f+.36f*r.next()),L=needleL*(.72f+.4f*r.next())*(1-.28f*f*f);
   float c=cos(ang)*L,q=sin(ang)*L*side,px=x+ax*s,py=y+ay*s;
   float b=shade*(.30f+.40f*(up*.5f+.5f)+.46f*r.next())+.24f*young*sm(.5f,1,f);
   if(layer!=1&&fine>.4f&&sin(x+3.f*y+s*11.f)>.51f)continue;
   stroke(px,py,px+ax*c-ay*q,py+ay*c+ax*q,needleR,needleR*.36f,b*.82f,b*1.14f,-ay*side*.85f,ax*side*.85f);
  }
 }
}
static void cell(int i){cx0=(i&3)*cellPx;cy0=(i>>2)*cellPx;}
static void leaf(RNG& r,float x,float y,float a,float L,float tone){
 // Triangular-ovate birch leaf with a toothed margin and a pale midrib.
 float ax=cos(a),ay=sin(a),tilt=1.2f*(r.next()-.5f),W=L*(.74f+.16f*r.next())*cos(tilt),lx=-ay,ly=ax;
 float nx=lx*sin(tilt)+ax*.5f*(r.next()-.5f),ny=ly*sin(tilt)+ay*.5f*(r.next()-.5f);
 tone*=.74f+.34f*r.next();
 int m=int(L+3);
 for(int j=mx(3,fl(y)-m);j<=mn(cellPx-4,fl(y)+m);j++)for(int i=mx(3,fl(x)-m);i<=mn(cellPx-4,fl(x)+m);i++){
  float px=i-x,py=j-y,t=(px*ax+py*ay)/L,q=px*lx+py*ly;if(t<0||t>1)continue;
  float w=.5f*W*2.62f*pow(t,.5f)*pow(1-t,.86f)*(1.f+.13f*(absf(fract(t*8.5f)*2-1)-.5f));
  float c=clamp(w+.5f-absf(q));if(c<=0)continue;
  float vein=sm(1.5f,.3f,absf(q))*.13f+.05f*sm(.24f,.03f,absf(fract(t*6.5f-absf(q)*.09f)-.5f));
  auto p=sprig+4*((cy0+j)*atlasW+cx0+i);float A=p[0]/255.f,o=c/mx(c,A+c-A*c),b=tone*(.9f+.16f*t)+vein;
  p[0]=255*(A+c-A*c);p[1]=mix(p[1],255*clamp(b),o);p[2]=mix(p[2],255*clamp(.5f+.5f*nx),o);p[3]=mix(p[3],255*clamp(.5f+.5f*ny),o);
 }
}
static void drawAtlas(){
 sprig=(unsigned char*)geology::takePages(size_t(atlasW)*atlasH*4);
 for(int i=0;i<atlasW*atlasH;i++){sprig[4*i]=sprig[4*i+1]=0;sprig[4*i+2]=sprig[4*i+3]=128;}
 RNG r{90731};
 // Spruce sprays from above, about 75 cm long. Base at the bottom.
 for(int kind=0;kind<2;kind++){
  cell(kind?8:0);float bend=kind?.10f:-.03f;
  auto axis=[&](float y){return 256+bend*(y-20)*(y-20)/470;};
  for(int pass=0;pass<2;pass++){
   int total=pass?(kind?14:17):6;
   for(int k=0;k<total;k++){
    float t=(k+.2f+.7f*r.next())/total,y=14+t*425,s=k%2?1.f:-1.f;
    float L=(pass?1.f:.86f)*228*pow(sin(PI*mn(1.f,.20f+.80f*pow(t,.8f))),.85f)*(.52f+.56f*r.next())*(kind&&s>0?.74f:1.f)+12;
    float a=.92f+.30f*r.next()-.28f*t,ox=axis(y),mx1=ox+s*L*.5f*sin(a+.14f),my=y+L*.5f*cos(a+.14f),X=ox+s*L*sin(a-.06f),Y=mn(500,y+L*cos(a-.06f));
    float shade=pass?.70f+.24f*r.next():.42f+.12f*r.next();int sub=int(L/33);
    for(int m=0;m<sub;m++){
     float f=(m+.6f+.6f*r.next())/(sub+1),bx=mix(ox,X,f),by=mix(y,Y,f),sl=(18+L*.25f)*(1-.4f*f)*(.5f+.8f*r.next()),sa=a+(m%2?.74f:-.84f)*(.8f+.4f*r.next());
     clothe(r,bx,by,bx+s*sl*sin(sa),mn(502,by+sl*cos(sa)),11,.70f,.86f,1.5f,shade*.94f,.9f);
    }
    clothe(r,ox,y,mx1,my,12,.72f,.86f,1.4f,shade,0);clothe(r,mx1,my,X,Y,12,.72f,.86f,1.4f,shade,1);
   }
   if(pass)for(int k=0;k<4;k++)clothe(r,axis(2+k*122),2+k*122,axis(124+k*122),124+k*122,13,.74f,.88f,1.3f,.8f,k==3);
  }
 }
 // Hanging secondary shoots, the comb below a mature bough. Attached at v=0.
 for(int kind=0;kind<2;kind++){cell(kind?9:1);int total=kind?23:34;
 for(int k=0;k<total;k++){
  float x=16+k*(480.f/total)+9*r.next(),env=.42f+.58f*sin(PI*(.12f+.8f*x/512)),L=470*env*(.42f+.58f*r.next());
  float shade=k%3?.70f+.2f*r.next():.42f,px=x,py=2,drift=.16f*(r.next()-.4f);
  int seg=4;
  for(int m=0;m<seg;m++){
   float X=px+L/seg*(drift+.14f*(r.next()-.5f)),Y=py+L/seg;
   clothe(r,px,py,X,Y,10,.66f,.78f,1.5f,shade,m==seg-1?1:0);
   if(r.next()<.72f){float s=r.next()<.5f?-1.f:1.f,sl=L*(.10f+.12f*r.next());clothe(r,mix(px,X,.5f),mix(py,Y,.5f),mix(px,X,.5f)+s*sl*.55f,mix(py,Y,.5f)+sl*.84f,10,.66f,.78f,1.6f,shade*.95f,1);}
   px=X;py=Y;
  }
 }
 }
 // A whole two metre bough from above, for the middle distance.
 cell(2);
 for(int k=0;k<44;k++){
  float t=(k+r.next())/44,y=6+t*446,s=k%2?1.f:-1.f,L=238*pow(mx(0,1-t),.72f)*sm(-.12f,.24f,t)*(.55f+.55f*r.next())+20;
  float a=.80f+.3f*r.next(),X=256+s*L*sin(a),Y=mn(502,y+L*cos(a)),shade=k%3?.7f+.22f*r.next():.44f;
  int sub=int(L/15);
  for(int m=0;m<sub;m++){
   float f=(m+.6f+.5f*r.next())/(sub+1),bx=mix(256.f,X,f),by=mix(y,Y,f),sl=L*.30f*(1-.45f*f)*(.6f+.6f*r.next()),sa=a+(m%2?.75f:-.8f);
   clothe(r,bx,by,bx+s*sl*sin(sa),mn(503,by+sl*cos(sa)),6.4f,.62f,.86f,1.7f,shade*.95f,.6f);
  }
  clothe(r,256,y,X,Y,7,.62f,.86f,1.6f,shade,.9f);
 }
 clothe(r,256,2,256,498,7,.62f,.9f,1.1f,.75f,1);
 // Scots pine: bottle-brush shoots with long paired needles.
 for(int kind=0;kind<2;kind++){cell(kind?11:3);int total=kind?11:15;
 for(int k=0;k<total;k++){
  float a=(k-(total-1)*.5f)*(kind?.24f:.205f)+.16f*(r.next()-.5f),R=(k%2?1.f:.72f)*(250+190*cos(a))*(.82f+.2f*r.next()),y0=10+36*r.next();
  float X=clamp(256+R*sin(a),44,468),Y=clamp(y0+R*cos(a),60,470),shade=k%3?.72f+.2f*r.next():.46f;
  stroke(256,2,mix(256.f,X,.5f),mix(y0,Y,.5f),2.6f,1.7f,.2f,.24f,0,0);
  clothe(r,mix(256.f,X,.34f),mix(y0,Y,.34f),X,Y,44,.80f,.70f,.95f,shade,.45f);
 }}
 // Birch spray: fine dark twigs carrying separate leaves.
 for(int kind=0;kind<2;kind++){cell(kind?10:4);
 stroke(256,2,262,470,2.2f,.8f,.16f,.2f,0,0);
 for(int k=0;k<(kind?14:21);k++){
  float t=(k+.4f+.5f*r.next())/(kind?14:21),y=20+t*420,s=k%2?1.f:-1.f,L=205*pow(sin(PI*mn(1.f,.2f+.78f*t)),.8f)*(.6f+.45f*r.next())+22;
  float a=.72f+.4f*r.next(),X=258+s*L*sin(a),Y=mn(480,y+L*cos(a));
  stroke(258,y,X,Y,1.2f,.6f,.18f,.24f,0,0);
  int q=2+int(L/25);
  for(int i=0;i<q;i++){float f=(i+.6f+.5f*r.next())/q,side=i%2?1.f:-1.f,bx=mix(258.f,X,f),by=mix(y,Y,f),d=PI*.5f-s*a+side*(.65f+.5f*r.next());
   leaf(r,bx,by,d,25+15*r.next(),.52f+.4f*r.next());}
 }
 }
 // Weeping birch threads.
 cell(5);
 for(int k=0;k<27;k++){
  float x=16+k*18.f+12*r.next(),L=480*(.35f+.65f*r.next())*(.6f+.4f*sin(PI*x/512)),px=x,py=2,d=.12f*(r.next()-.5f);int q=int(L/18);
  for(int i=0;i<q;i++){
   float X=px+18*(d+.16f*(r.next()-.5f)),Y=py+18;stroke(px,py,X,Y,1.f,.75f,.17f,.2f,0,0);
   if(i>0&&r.next()<.8f)leaf(r,X,Y+12*(r.next()-.5f),PI*.5f+(i%2?1:-1)*(.35f+.55f*r.next()),20+13*r.next(),.5f+.4f*r.next());
   px=X;py=Y;}
 }
 // A pine crown clump at middle distance.
 cell(6);
 for(int k=0;k<88;k++){
  float a=2.39996f*k,q=__builtin_sqrtf((k*37%88+r.next())/88),x=256+186*q*cos(a),y=232+168*q*sin(a),d=PI*.5f+1.4f*(r.next()-.5f)-(x-256)*.004f,L=48+36*r.next();
  float shade=(k<34?.42f:.68f+.24f*r.next())*(.8f+.2f*y/512);
  clothe(r,x,y,clamp(x+L*cos(d),24,488),clamp(y+L*sin(d),24,488),22,.7f,.8f,.8f,shade,.4f);
 }
 // Bare twigs with beard lichen.
 cell(7);
 for(int k=0;k<17;k++){
  float t=(k+r.next())/17,y=8+t*400,s=k%2?1.f:-1.f,L=(210*(1-t)+40)*(.5f+.6f*r.next()),a=.7f+.5f*r.next(),px=256,py=y;
  for(int m=0;m<4;m++){
   float X=px+s*L*.25f*sin(a),Y=py+L*.25f*cos(a);a+=.5f*(r.next()-.5f);
   stroke(px,py,X,Y,1.9f-.35f*m,1.6f-.35f*m,.42f,.5f,-.3f,0);
   if(r.next()<.8f){float b=a+(m%2?.8f:-.8f),l=L*(.12f+.2f*r.next());stroke(X,Y,X+s*l*sin(b),Y+l*cos(b),.9f,.6f,.45f,.55f,0,0);}
   if(r.next()<.5f)for(int h=0;h<7;h++){float u=X+9*(r.next()-.5f),w=14+22*r.next();stroke(u,Y,u+7*(r.next()-.5f),Y-w,.7f,.5f,.86f,.96f,0,0);}
   px=X;py=Y;}
 }
 stroke(256,2,254,470,2.6f,.9f,.4f,.5f,0,0);
}
// Shrink a picture whose alpha is a cut-out. Plain averages either fill the
// gaps or erase the needles, so each level is rescaled until every cell
// keeps the covered area it had at full size.
static void shrink(const unsigned char* a,int w,int h,unsigned char* b){
 for(int j=0;j<h/2;j++)for(int i=0;i<w/2;i++){
  const unsigned char* q[]={a+4*(2*j*w+2*i),a+4*(2*j*w+2*i+1),a+4*((2*j+1)*w+2*i),a+4*((2*j+1)*w+2*i+1)};
  int s=0,c[3]={};for(auto p:q){int o=p[0]+1;s+=p[0];for(int k=0;k<3;k++)c[k]+=o*p[k+1];}
  auto d=b+4*(j*(w/2)+i);d[0]=(s+2)/4;for(int k=0;k<3;k++)d[k+1]=(c[k]+(s+4)/2)/(s+4);
 }
}
static float covered(const unsigned char*a,int w,int x0,int y0,int cw,int ch,float gain){
 int n=0;for(int j=0;j<ch;j++)for(int i=0;i<cw;i++)n+=a[4*((y0+j)*w+x0+i)]*gain>127.5f;return float(n)/(cw*ch);}
static void keepCoverage(unsigned char*a,int w,int x0,int y0,int cw,int ch,float want){
 float lo=.2f,hi=6;for(int k=0;k<11;k++){float m=.5f*(lo+hi);if(covered(a,w,x0,y0,cw,ch,m)<want)lo=m;else hi=m;}
 float g=.5f*(lo+hi);for(int j=0;j<ch;j++)for(int i=0;i<cw;i++){auto p=a+4*((y0+j)*w+x0+i);p[0]=mn(255,p[0]*g+.5f);}
}
// Bark: R lightness, GB slope, A height. One tile spans about 60 cm.
static unsigned char (*bark)[barkPx*barkPx*4];
static float cellHash(int x,int y,int k){return (hash1(x*73856093u^y*19349663u^U(k)*83492791u)>>8)*(1.f/16777216.f);}
static float tiled(float u,float v,int pu,int pv,int k){
 int x=fl(u),y=fl(v);float a=u-x,b=v-y;a=a*a*(3-2*a);b=b*b*(3-2*b);auto w=[](int i,int p){return (i%p+p)%p;};
 return mix(mix(cellHash(w(x,pu),w(y,pv),k),cellHash(w(x+1,pu),w(y,pv),k),a),mix(cellHash(w(x,pu),w(y+1,pv),k),cellHash(w(x+1,pu),w(y+1,pv),k),a),b);}
struct Plate{float edge,id;};
static Plate plates(float u,float v,int pu,int pv,int k){
 int x=fl(u),y=fl(v);float a=9,b=9,id=0;
 for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
  int X=((x+i)%pu+pu)%pu,Y=((y+j)%pv+pv)%pv;
  float dx=x+i+.1f+.8f*cellHash(X,Y,k)-u,dy=y+j+.1f+.8f*cellHash(X,Y,k+1)-v,d=dx*dx+dy*dy;
  if(d<a){b=a;a=d;id=cellHash(X,Y,k+2);}else if(d<b)b=d;}
 return {__builtin_sqrtf(b)-__builtin_sqrtf(a),id};
}
static void drawBark(){
 bark=(unsigned char(*)[barkPx*barkPx*4])geology::takePages(size_t(4)*barkPx*barkPx*4);
 static float high[barkPx*barkPx],tone[barkPx*barkPx];
 for(int kind=0;kind<4;kind++){
  float depth=kind==1?6.f:kind==0?4.6f:kind==2?1.6f:4.2f;
  for(int j=0;j<barkPx;j++)for(int i=0;i<barkPx;i++){
   float u=i/float(barkPx),v=j/float(barkPx),grit=tiled(u*64,v*64,64,64,3)*.6f+tiled(u*128,v*128,128,128,4)*.4f;
   float wu=.5f*(tiled(u*9,v*9,9,9,5)-.5f)+.24f*(tiled(u*27,v*27,27,27,6)-.5f),h=0,c=.5f;
   if(kind==0){ // spruce: small round scales, lifting at their lower edge
    Plate p=plates(u*23+1.2f*wu,v*19+wu,23,19,20),q=plates(u*51+wu*2,v*39,51,39,30);
    float drift=tiled(u*5,v*4,5,4,33);
    h=.34f*sm(.0f,.36f,p.edge)*(.3f+.7f*p.id)+.30f*sm(.0f,.3f,q.edge)*q.id+.22f*grit;
    c=.26f+.22f*p.id*sm(.0f,.3f,p.edge)+.14f*q.id+.24f*grit+.16f*(drift-.5f);
   }else if(kind==1){ // pine: tall plates between deep furrows, layered flakes
    Plate p=plates(u*11+1.5f*wu,v*4.f+.8f*wu,11,4,40),q=plates(u*27+2*wu,v*15,27,15,50);
    float worn=tiled(u*8,v*5,8,5,51),g=sm(-.03f,.42f,p.edge+.16f*(grit-.5f)+.10f*(q.id-.3f)+.22f*(worn-.45f));
    h=.55f*g+.26f*(.35f+.65f*g)*q.id*sm(.0f,.16f,q.edge)+.10f*grit;c=.17f+g*(.17f+.12f*p.id)+.26f*q.id*(.4f+.6f*g)+.16f*grit;
   }else if(kind==2){ // birch: papery white, dark lenticels, curling strips
    float strip=tiled(u*3,v*22,3,22,60),peel=sm(.62f,.78f,tiled(u*4+wu,v*9,4,9,61)),row=v*46+1.5f*(tiled(u*5,v*46,5,46,64)-.5f);int k=fl(row);
    float L=cellHash((k+46)%46,0,62),run=u*(2+int(L*4)),at=fract(run+cellHash((k+46)%46,1,63)+.33f*cellHash(int(run),k,65)),dash=sm(.06f+.22f*L,.18f*L,absf(at-.5f))*sm(.42f,.12f,absf(fract(row)-.5f))*(L>.38f);
    h=.5f+.24f*strip+.3f*peel-.5f*dash+.05f*grit;c=clamp(.80f+.14f*strip-.17f*peel+.08f*(grit-.5f)-.68f*dash);
   }else{ // weathered grey wood: long grain and drying cracks
    float g=tiled(u*42+.7f*wu,v*3,42,3,70)*.6f+tiled(u*90,v*7,90,7,71)*.4f,cr=sm(.055f,.0f,absf(fract(u*7+.55f*wu+.16f*tiled(u*7,v*2,7,2,72))-.5f))*sm(.35f,.62f,tiled(u*7,v*4,7,4,73));
    h=.6f*g-.7f*cr+.12f*grit;c=clamp(.40f+.34f*g+.12f*grit-.42f*cr);
   }
   high[i+j*barkPx]=h;tone[i+j*barkPx]=c;
  }
  for(int j=0;j<barkPx;j++)for(int i=0;i<barkPx;i++){
   auto at=[&](int a,int b){return high[((a+barkPx)&(barkPx-1))+((b+barkPx)&(barkPx-1))*barkPx];};
   float dx=(at(i-1,j)-at(i+1,j))*depth,dy=(at(i,j-1)-at(i,j+1))*depth,q=1/__builtin_sqrtf(1+dx*dx+dy*dy);
   auto p=bark[kind]+4*(i+j*barkPx);
   p[0]=255*clamp(tone[i+j*barkPx]);p[1]=255*(.5f+.5f*dx*q);p[2]=255*(.5f+.5f*dy*q);p[3]=255*clamp(at(i,j));
  }
 }
}
struct V3{float x,y,z;};
static V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 operator*(V3 a,float s){return {a.x*s,a.y*s,a.z*s};}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 unit(V3 a){return a*(1/mx(1e-6f,__builtin_sqrtf(dot(a,a))));}
static V3 ring(float a,float y=0){return {(float)cos(a),y,(float)sin(a)};}
// Materials: 0..3 bark of spruce, pine, birch, dead wood. 4..7 the matching foliage.
struct Grower{
 TreeMesh *full,*mid;RNG r;int kind;float bendX,bendZ,crownLow,wave;float (*reach)(float);
 float rnd(){return r.next();}
 V3 stem(float h){float k=h*(1-.45f*h);return {bendX*k+.35f*bendX*(float)sin(wave+7*h)*h,h,bendZ*k+.35f*bendZ*(float)cos(wave+6*h)*h};}
 float girth(float h){return (kind==2?.0125f:kind==1?.0175f:.0165f)*pow(mx(0,1-.985f*h),kind==1?.62f:.84f)+.0007f;}
 void trunk(float top,V3 lean={0,0,0},float thick=1){
  const float hs[]={-.07f,-.012f,.006f,.022f,.05f,.10f,.19f,.32f,.47f,.63f,.79f,.91f,1.f},hm[]={-.06f,.012f,.06f,.36f,.70f,1.f};
  for(int L=0;L<2;L++){
   TreeMesh&m=L?*mid:*full;int S=L?6:14,R=L?6:13;int first=m.count;float ph=TAU*rnd();
   for(int j=0;j<R;j++){
    float h=(L?hm[j]:hs[j]);if(h>.05f)h=.05f+(h-.05f)*(top-.05f)/.95f;
    V3 c=stem(h)+lean*h;float g=girth(h)*thick,foot=exp(-(h+.01f)*62)*(kind==2?.0055f:.0095f)*thick;if(h<-.012f)foot=.012f*thick;
    for(int k=0;k<=S;k++){
     float a=k*TAU/S,lobe=1+.55f*cos(5*a+ph)+.3f*cos(3*a+2*ph),w=g+mn(foot,.016f)*lobe;
     float ao=(.42f+.58f*sm(-.01f,.09f,h))*(1-.38f*sm(crownLow,crownLow+.2f,h)*(kind!=1));
     m.add({c.x+w*(float)cos(a),h,c.z+w*(float)sin(a),(float)cos(a),.05f,(float)sin(a),(L?1.f:2.f)*k/S,h,ao,0,0,float(kind)});
    }
   }
   for(int j=0;j<R-1;j++)for(int k=0;k<S;k++){int a=first+j*(S+1)+k;m.quad(a,a+1,a+S+1,a+S+2);}
  }
 }
 // Short buttresses plunge below the lowest ring. Generate once on the
 // near mesh only, with no extra draw or collision volume.
 void roots(int form){
  // A snapped side shoot under the live crown. Leave the far outline
  // alone and avoid consuming the deterministic branch generator.
  if(crownLow>.12f){
   float h=.56f*crownLow,a=TAU*cellHash(form,2,1351);
   V3 start=stem(h),out=ring(a);
   V3 snag[3]={start,start+out*.026f+V3{0,.004f,0},start+out*.046f+V3{0,-.002f,0}};
   limb(*full,snag,3,.0042f,.0026f,a,.03f,5,.52f);
  }
  for(int k=0;k<5;k++){
   float t=cellHash(form,k,1349),a=1.25664f*k+.63f*t;
   auto u=ring(a),v=ring(a+.32f-.64f*t);
   float l=.054f+.041f*t;
   V3 r[4]={u*.009f+V3{0,.029f,0},u*.023f+V3{0,.009f,0},
     u*(l*.63f)+V3{0,-.001f,0},v*l+V3{0,-.032f,0}};
   limb(*full,r,4,.0125f,.0024f,t,0,5,.73f);
  }
 }
 void limb(TreeMesh&m,const V3*p,int n,float w0,float w1,float phase,float flex,int sides=3,float ao=.62f){
  int first=m.count;float run=0;
  for(int j=0;j<n;j++){
   V3 t=unit(p[j+1<n?j+1:j]-p[j?j-1:0]),a=unit(cross(t,{.13f,.98f,.21f})),b=cross(a,t);float w=mix(w0,w1,j/float(n-1));
   if(j)run+=__builtin_sqrtf(dot(p[j]-p[j-1],p[j]-p[j-1]));
   for(int k=0;k<=sides;k++){float q=k*TAU/sides;V3 o=a*cos(q)+b*sin(q),v=p[j]+o*w;m.add({v.x,v.y,v.z,o.x,o.y,o.z,.5f*k/sides,run,ao,flex*j/(n-1),phase,float(kind)});}
  }
  for(int j=0;j<n-1;j++)for(int k=0;k<sides;k++){int a=first+j*(sides+1)+k;m.quad(a,a+1,a+sides+1,a+sides+2);}
 }
 // Lighting treats the crown as a soft volume: normals lean outward from
 // the stem, and light dies away towards the middle.
 int point(TreeMesh&m,V3 p,V3 face,int cellId,float u,float v,float phase,float flex,float ao,int mat){
  V3 c=stem(clamp(p.y));float dx=p.x-c.x,dz=p.z-c.z,q=len(dx,dz);
  V3 out=unit(V3{dx,.32f*mx(.02f,q)+.030f,dz});if(face.y<0)face=face*-1.f;
  V3 n=unit(out*.78f+face*.42f);
  float depth=clamp(q/mx(.012f,reach(p.y)));
  ao*=(.42f+.58f*sm(.08f,.90f,depth))*(.80f+.20f*sm(crownLow-.05f,crownLow+.42f,p.y));
  float U0=((cellId&3)+.012f+.976f*u)*.25f,V0=((cellId>>2)+.008f+.98f*v)/3;
  return m.add({p.x,p.y,p.z,n.x,n.y,n.z,U0,V0,ao,flex,phase,float(mat)});
 }
 // A ribbon of foliage along a path. wide is the full width at each row.
 void ribbon(TreeMesh&m,const V3*c,const V3*side,const float*wide,int n,int cellId,float phase,float flex0,float flex1,float ao,int mat,float v0=0,float v1=1){
  int first=m.count;bool flip=rnd()<.5f;const int twin[]={8,9,2,11,10,5,6,7};if(cellId<8&&rnd()<.45f)cellId=twin[cellId];
  for(int j=0;j<n;j++){
   V3 t=unit(c[j+1<n?j+1:j]-c[j?j-1:0]),face=unit(cross(side[j],t));float f=j/float(n-1);
   for(int k=0;k<2;k++)point(m,c[j]+side[j]*(wide[j]*(k-.5f)),face,cellId,flip?1-k:k,mix(v0,v1,f),phase,mix(flex0,flex1,f),ao*(.80f+.2f*f),mat);
  }
  for(int j=0;j<n-1;j++){int a=first+2*j;m.quad(a,a+1,a+2,a+3);}
 }
 void spray(TreeMesh&m,V3 a,V3 dir,float L,float W,float roll,float sag,int cellId,float phase,float flex,float ao,int mat,int rows=3){
  dir=unit(dir);V3 s=unit(cross(dir,{0.02f,1,.01f})),u=cross(s,dir);s=s*cos(roll)+u*sin(roll);
  V3 c[4],side[4];float w[4];
  for(int j=0;j<rows;j++){float f=j/float(rows-1);c[j]=a+dir*(L*f)+V3{0,-sag*L*f*f,0};side[j]=s;w[j]=W;}
  ribbon(m,c,side,w,rows,cellId,phase,flex*.6f,flex,ao,mat);
 }
};
static float spruceReach0(float h){return .19f*pow(mx(0,1-h),.80f)+.012f;}
static float spruceReach1(float h){return .125f*pow(mx(0,1-h),.70f)+.012f;}
static float spruceReach2(float h){return .215f*pow(mx(0,1-h),.92f)+.014f;}
static float spruceReach3(float h){return .27f*pow(mx(0,1-h),.95f)+.02f;}
static float pineReach(float h){return .205f*__builtin_sqrtf(mx(.02f,1-sq((h-.72f)/.33f)))+.01f;}
static float birchReach(float h){return .20f*pow(mx(.001f,sin(PI*clamp(.10f+.88f*h))),.8f)+.012f;}
static float bareReach(float h){return .1f;}
static float flagReach(float h){return .165f*pow(mx(0,1-h),.55f)+.02f;}
static float oldReach(float h){return .185f*pow(mx(0,1-h),.60f)+.012f;}
static float bushReach(float h){return .30f*pow(mx(.001f,sin(PI*clamp(.06f+.90f*h))),.7f)+.02f;}
struct Habit{float low,gap,droop,comb,scale;int boughs;float (*reach)(float);U key;};
static void spruce(int id,Habit a){
 Grower g{&nearMesh[id],&midMesh[id],{a.key},0};g.reach=a.reach;g.crownLow=a.low;g.bendX=.022f*(g.rnd()-.5f);g.bendZ=.022f*(g.rnd()-.5f);g.wave=TAU*g.rnd();
 g.trunk(.985f);g.roots(id);
 for(int b=0;b<a.boughs;b++){
  if(id==10&&b%5==2)continue;
  float t=(b+.15f+.7f*g.rnd())/a.boughs,h=a.low+(.962f-a.low)*pow(t,.95f),az=2.39996f*b+1.1f*(g.rnd()-.5f);
  float L=a.reach(h)*(.70f+.46f*g.rnd())*mix(.74f,1.f,sm(a.low-.02f,a.low+.13f,h)),low=1-h;
  // Ice and wind kill every bud on the weather side; what lives streams away from it.
  if(id==8){float lee=.5f+.5f*(float)cos(az);if(h>.16f&&lee<.38f)continue;L*=mix(h<.16f?1.f:.35f,1.45f,lee);}
  if(id==10&&h>.80f)continue;
  // Whole sectors thin out where a neighbour or a storm took the light.
  int sector=int(fract(az/TAU)*6);if(cellHash(sector,int(h*8),a.key)<a.gap){if(g.rnd()<.55f)continue;L*=.5f;}
  float rise=mix(-.20f,.86f,pow(h,1.5f))+.26f*(g.rnd()-.5f),sag=-a.droop*low*(.7f+.6f*g.rnd()),tip=.34f*low+.08f*g.rnd(),swing=.34f*(g.rnd()-.5f);
  // Whorls have a sheltered side and an exposed side. Change the
  // sweep, not the count of sprays. Both meshes follow the same limb.
  float exposure=(float)cos(az+.9f*id+3.1f*h);
  rise+=.18f*exposure*low;
  sag-=.25f*low*cellHash(sector,int(h*5),a.key+77);
  swing+=.21f*exposure;
  V3 root=g.stem(h),out=ring(az),side={-out.z,0,out.x};
  auto at=[&](float f){return root+out*(L*(f-.06f*f*f))+side*(L*swing*f*f)+V3{0,L*(rise*f+sag*f*f+tip*f*f*f),0};};
  float ph=g.rnd(),shade=.86f+.18f*g.rnd();
  if(L>.026f){V3 p[4];int n=L>.07f?4:3;for(int j=0;j<n;j++)p[j]=at(.86f*j/(n-1));g.limb(*g.full,p,n,.0125f*L+.0007f,.0008f,ph,.35f,3);}
  // Side sprays leave the bough at about 55 degrees and hang like eaves.
  int m=int(clamp(L/(.034f*a.scale),1,5)+.5f);
  for(int k=0;k<2*m;k++){
   float s=k%2?1.f:-1.f,f=.20f+.72f*((k>>1)+.25f+.5f*g.rnd())/m,l=mn((.060f+.030f*g.rnd())*a.scale,.62f*L+.012f*a.scale)*mix(1.f,.66f,f);
   V3 tan=unit(at(f+.02f)-at(f-.02f)),d=tan*.60f+side*(s*(.80f+.12f*g.rnd()))+V3{0,-.10f-.34f*low*g.rnd(),0};
   g.spray(*g.full,at(f),d,l,l*.92f,s*(.22f+.55f*g.rnd()*low),.10f+.34f*low,0,ph+.1f*k,1,shade,4,3);
  }
  V3 tan=unit(at(.98f)-at(.80f));
  g.spray(*g.full,at(.74f),tan,.26f*L+.045f*a.scale,(.055f+.010f*g.rnd())*a.scale,.6f*(g.rnd()-.5f),-.06f,0,ph,1,shade*1.05f,4,3);
  float H=a.comb*a.scale*(.034f+.030f*g.rnd())*sm(.02f,.10f,L)*sm(.95f,.55f,h);
  if(H>.007f){ // the comb hangs in a swinging sheet below the bough
   int n=L>.1f?4:3,first=g.full->count,comb=g.rnd()<.5f?1:9;float lean=.5f*(g.rnd()-.5f);
   for(int j=0;j<n;j++){float f=mix(.14f,.97f,j/float(n-1));V3 p=at(f),q=p+V3{0,-H*(1.08f-.45f*f),0}+side*(H*lean);
    g.point(*g.full,p+V3{0,-.0004f,0},side,comb,j/float(n-1),0,ph,.4f,shade*.9f,4);g.point(*g.full,q,side,comb,j/float(n-1),1,ph,1.3f,shade*.82f,4);}
   for(int j=0;j<n-1;j++){int q=first+2*j;g.full->quad(q,q+1,q+2,q+3);}
  }
  // The same bough, simplified for the middle distance.
  V3 c[3],s[3];float w[3],roll=.5f*(g.rnd()-.5f);
  for(int j=0;j<3;j++){c[j]=at(mn(1.f,j*.54f))+(j==2?tan*(.10f*L+.010f):V3{0,0,0});s[j]=unit(side+V3{0,roll,0});w[j]=(.86f*L+.030f*a.scale);}
  g.ribbon(*g.mid,c,s,w,3,2,ph,.3f,1,shade,4);
  float D=mx(H*1.02f,.018f*a.scale*sm(.97f,.6f,h));
  if(D>.006f){int f0=g.mid->count;
   for(int j=0;j<2;j++){V3 p=at(j?.98f:.10f),q=p+V3{0,-D*(j?.7f:1.1f),0};g.point(*g.mid,p+V3{0,.004f,0},side,1,j,0,ph,.4f,shade*.9f,4);g.point(*g.mid,q,side,1,j,1,ph,1.2f,shade*.82f,4);}
   g.mid->quad(f0,f0+1,f0+2,f0+3);}
 }
 if(id==10)for(int k=0;k<18;k++){ // the old top died long ago
  float h=.78f+.20f*(k+g.rnd())/18,L=(.030f+.055f*g.rnd())*(1.25f-h);V3 o=ring(2.39996f*k+g.rnd()),c0=g.stem(h);V3 p[3]={c0,c0+o*(L*.5f)+V3{0,.10f*L,0},c0+o*L+V3{0,-.25f*L,0}};g.kind=3;g.limb(*g.full,p,3,.0024f,.0006f,g.rnd(),.1f,3,.9f);if(k%3==0)g.limb(*g.mid,p,3,.0024f,.0006f,g.rnd(),.1f,3,.9f);g.kind=0;
  if(k%2)g.spray(*g.full,p[1],o,L,L*.8f,1.6f*(g.rnd()-.5f),.1f,7,g.rnd(),.3f,1.1f,7,2);}
 // Leader and its ring of upswept shoots.
 if(id!=10)
 for(int k=0;k<3;k++)for(int L=0;L<2;L++){if(L&&k==2)continue;V3 e=g.stem(1);e.y=1.002f;V3 c[2]={g.stem(.915f),e},s[2]={ring(k*PI/3+.3f),ring(k*PI/3+.3f)};float w[2]={.040f*a.scale,.032f*a.scale};
  g.ribbon(L?*g.mid:*g.full,c,s,w,2,0,.3f*k,.5f,1,1.05f,4,.45f,1);}
 // Shaded lower twigs die but stay on the stem for decades.
 for(int k=0;k<16;k++){
  float h=mix(.045f,a.low+.12f,(k+g.rnd())/16),L=.040f+.050f*g.rnd();V3 o=ring(2.39996f*k+g.rnd()),c0=g.stem(h);
  V3 p[3]={c0,c0+o*(L*.5f)+V3{0,-.10f*L,0},c0+o*L+V3{0,-.35f*L,0}};g.kind=3;g.limb(*g.full,p,3,.0016f,.0005f,g.rnd(),.1f,3,.5f);g.kind=0;
  if(k%2==0)g.spray(*g.full,p[1],o+V3{0,-.3f,0},L*.9f,L*.8f,1.2f*(g.rnd()-.5f),.1f,7,g.rnd(),.3f,.9f,7,2);
 }
}
static void pine(int id,U key,float low=.47f,float bx=.075f,float bz=-.045f,float wide=1,int boughs=34){
 const float span=.92f-low;auto usual=[&](float h){return .47f+(h-low)/span*.45f;};
 Grower g{&nearMesh[id],&midMesh[id],{key},1};g.reach=pineReach;g.crownLow=low;g.bendX=bx;g.bendZ=bz;g.wave=2.1f;
 g.trunk(.93f);g.roots(id);
 for(int b=0;b<boughs;b++){
  float t=(b+.2f+.6f*g.rnd())/boughs,h=low+span*t,az=2.39996f*b+.9f*(g.rnd()-.5f),L=wide*(id==15?.55f+.75f*(.5f+.5f*(float)cos(az)):1)*pineReach(mn(.97f,usual(h)+.05f))*(.66f+.46f*g.rnd());
  if(b<8&&g.rnd()<.35f)continue;
  V3 root=g.stem(h),out=ring(az),side={-out.z,0,out.x};float rise=mix(.12f,.95f,t)+.3f*(g.rnd()-.5f),kink=.5f*(g.rnd()-.5f);
  // Keep a broken crown below the top of the relief atlas. Leave
  // room for the sprays above each leader instead of clipping the tips.
  float top=.903f+.052f*cellHash(b,id,key+1);
  rise=mn(rise,.14f+(top-h)/mx(L,.01f));
  kink+=.24f*(float)cos(az+.73f*id);
  auto at=[&](float f){return root+out*(L*f)+side*(L*(kink*f*f+.05f*(float)sin(9*f+b)))+V3{0,L*(rise*f-.18f*f*f+.03f*(float)sin(11*f+2*b)),0};};
  float ph=g.rnd();V3 p[5];for(int j=0;j<5;j++)p[j]=at(j*.25f);g.limb(*g.full,p,5,.026f*L+.0011f,.0011f,ph,.3f,4,.72f);
  V3 q[3]={at(0),at(.5f),at(.95f)};g.limb(*g.mid,q,3,.026f*L+.0011f,.001f,ph,.3f,3,.72f);
  int clumps=4+int(L/.055f);
  for(int k=0;k<clumps;k++){
   float f=k==0?1.f:.42f+.56f*g.rnd(),s=k%2?1.f:-1.f;V3 a=at(f),d=unit(out*(.5f*g.rnd()+.2f)+side*(s*(k?.8f*g.rnd()+.2f:.1f))+V3{0,.35f+.45f*g.rnd(),0});
   float l=k?.030f+.035f*g.rnd():.012f;
   V3 e=a+d*mn(l,mx(.002f,(.951f-a.y)/mx(.10f,d.y)));if(k){V3 w[2]={a,e};g.limb(*g.full,w,2,.0012f,.0007f,ph,.6f,3,.7f);}
   for(int c=0;c<4;c++){float A=TAU*g.rnd();V3 o=unit(d*.65f+ring(A,.25f+.7f*g.rnd())*.75f);float z=.052f+.022f*g.rnd();
    g.spray(*g.full,e-o*(.18f*z),o,z,z*1.02f,1.5f*(g.rnd()-.5f),.06f,3,ph+.17f*c,1,.86f+.16f*g.rnd(),5,2);}
   for(int c=0;c<2;c++){float A=az+c*1.57f+g.rnd()*.5f,z=.088f+.024f*g.rnd();V3 s0=ring(A,.25f*(g.rnd()-.5f));V3 cc[2]={e+V3{0,-.42f*z,0},e+V3{0,.52f*z,0}},ss[2]={s0,s0};float w[2]={z*1.1f,z*1.1f};
    g.ribbon(*g.mid,cc,ss,w,2,6,ph,.8f,1,.95f,5);}
  }
 }
 for(int k=0;k<9;k++){float h=mn(.16f+.034f*k,low),L=.03f+.05f*g.rnd();V3 o=ring(2.4f*k),c0=g.stem(h),p[3]={c0,c0+o*(L*.5f)+V3{0,.05f*L,0},c0+o*L+V3{0,-.2f*L,0}};g.kind=3;g.limb(*g.full,p,3,.0024f,.0008f,g.rnd(),.1f,3,.8f);g.kind=1;}
}
static void birch(int id,U key,bool twin,bool bush=false){
 Grower g{&nearMesh[id],&midMesh[id],{key},2};g.reach=bush?bushReach:birchReach;g.crownLow=bush?.05f:.24f;g.bendX=.05f*(g.rnd()-.3f);g.bendZ=.05f*(g.rnd()-.5f);g.wave=TAU*g.rnd();if(id==16)g.bendX=.12f;
 for(int st=0;st<(bush?4:twin?2:1);st++){
  V3 lean=bush?ring(1.7f*st+.4f)*(.17f+.05f*st):twin?V3{st?.12f:-.10f,0,st?-.05f:.06f}:V3{0,0,0};float top=bush?.95f-.10f*st:st?.86f:.97f;g.trunk(top,lean,bush?.85f:twin?.78f:1);
  int total=bush?15:twin?30:44;
  for(int b=0;b<total;b++){
   float t=(b+.15f+.7f*g.rnd())/total,h=((bush?.10f:.24f)+(bush?.85f:.71f)*t)*top,az=2.39996f*b+1.3f*(g.rnd()-.5f)+st,L=(bush?.6f*bushReach(h/top):birchReach(h/top))*(twin?.82f:1)*(.62f+.52f*g.rnd());
   V3 root=g.stem(h)+lean*h,out=ring(az),side={-out.z,0,out.x};float rise=.95f+.5f*h+.3f*(g.rnd()-.5f),sag=-(1.0f+.5f*g.rnd())*(1-.45f*h),kink=.5f*(g.rnd()-.5f);
   auto at=[&](float f){return root+out*(L*f)+side*(L*kink*f*f)+V3{0,L*(rise*f+sag*f*f),0};};
   float ph=g.rnd(),shade=.88f+.18f*g.rnd();V3 p[4];for(int j=0;j<4;j++)p[j]=at(j*.32f);g.kind=L>.12f?2:3;g.limb(*g.full,p,4,.013f*L+.0007f,.0006f,ph,.5f,3,.8f);g.kind=2;
   int m=3+int(L/.045f);
   for(int k=0;k<m;k++){float f=.32f+.66f*(k+.6f*g.rnd())/m,s=k%2?1.f:-1.f,l=.058f+.030f*g.rnd();V3 d=out*.6f+side*(s*(.4f+.5f*g.rnd()))+V3{0,.30f-.55f*g.rnd(),0};
    g.spray(*g.full,at(f),d,l,l*.9f,1.3f*(g.rnd()-.5f),.36f,4,ph+.13f*k,1.7f,shade,6,3);}
   for(int k=0;k<2;k++){float f=k?.95f:.66f,w=.045f+.02f*g.rnd(),H=(.060f+.055f*g.rnd())*(1-.4f*h);V3 s0=ring(TAU*g.rnd()),c[3],s[3];float ww[3];for(int j=0;j<3;j++){c[j]=at(f)+V3{0,.004f-H*j*.5f,0}+out*(.012f*j);s[j]=s0;ww[j]=w;}
    g.ribbon(*g.full,c,s,ww,3,5,ph+k,.8f,2.4f,shade*.92f,6);}
   for(int k=0;k<3;k++){float f=.45f+.27f*k,z=.080f+.030f*g.rnd();V3 s0=ring(az+1.2f*k+.6f*g.rnd(),.3f*(g.rnd()-.5f)),c[2]={at(f)+V3{0,.42f*z,0},at(f)+V3{0,-.55f*z,0}},s[2]={s0,s0};float w[2]={z,z};g.ribbon(*g.mid,c,s,w,2,k==1?4:5,ph,1,1.8f,shade*.95f,6);}
  }
 }
}
static void snag(int id,U key,float top=.80f){
 Grower g{&nearMesh[id],&midMesh[id],{key},3};g.reach=bareReach;g.crownLow=.9f;g.bendX=.03f;g.bendZ=.02f;g.wave=1;
 g.trunk(top);
 for(int k=0;k<34;k++){float h=.14f+(top-.18f)*(k+g.rnd())/34,L=(.03f+.12f*g.rnd()*g.rnd())*(1.15f-h);V3 o=ring(2.39996f*k+g.rnd()),c0=g.stem(h);
  V3 p[4];for(int j=0;j<4;j++){float f=j/3.f;p[j]=c0+o*(L*f)+V3{.10f*L*(float)sin(5*f+k),-.42f*L*f*f+.05f*L*f,.10f*L*(float)cos(4*f+k)};}
  g.limb(*g.full,p,4,.0030f,.0006f,g.rnd(),.1f,4,.9f);if(k%2==0){V3 q[2]={p[0],p[3]};g.limb(*g.mid,q,2,.003f,.0007f,0,.1f,3,.9f);}
  if(k%2)g.spray(*g.full,p[2],p[3]-p[1],L*.8f,L*.7f,2.4f*(g.rnd()-.5f),.1f,7,g.rnd(),.3f,1.2f,7,2);}
}
// Broken by a gale a third of the way up. What is left is splinters, a few
// stubs and the shelf fungi that moved in.
static void snapped(int id,U key){
 Grower g{&nearMesh[id],&midMesh[id],{key},0};g.reach=bareReach;g.crownLow=.9f;g.bendX=.012f;g.bendZ=-.01f;g.wave=2;g.kind=3;
 const float top=.36f;g.trunk(top);
 for(int L=0;L<2;L++){TreeMesh&m=L?*g.mid:*g.full;int S=L?6:14; // long torn spears round the break
  for(int k=0;k<S;k++){float a=(k+.5f)*TAU/S,w=g.girth(top)*1.02f,hi=top+.012f+.085f*pow(cellHash(k*(L?2:1),3,key),2.2f)*(1+.8f*(float)cos(a)),b=.55f*TAU/S;V3 c=g.stem(top-.02f),d=g.stem(top);
   auto put=[&](float t,float q,float h){return m.add({(h>top?d.x:c.x)+q*(float)cos(t),h,(h>top?d.z:c.z)+q*(float)sin(t),(float)cos(a),.15f,(float)sin(a),t*2,h*3,.9f,0,0,3});};
   int A=put(a-b,w,top-.02f),B=put(a+b,w,top-.02f),C=put(a-.15f*b,w*.93f,hi),D=put(a+.15f*b,w*.93f,hi);m.quad(A,B,C,D);}}
 for(int k=0;k<11;k++){float h=.06f+.27f*g.rnd(),L=.012f+.045f*g.rnd()*g.rnd();V3 o=ring(2.39996f*k+g.rnd()),c0=g.stem(h),p[3]={c0,c0+o*(g.girth(h)+L*.5f),c0+o*(g.girth(h)+L)+V3{0,-.2f*L,0}};g.limb(*g.full,p,3,.0030f,.0013f,g.rnd(),0,4,.8f);if(k%3==0)g.limb(*g.mid,p,3,.003f,.0013f,g.rnd(),0,3,.8f);}
 for(int k=0;k<6;k++){float h=.07f+.24f*g.rnd(),a=1.1f+1.5f*g.rnd(),w=g.girth(h),z=.008f+.010f*g.rnd();V3 c=g.stem(h);auto&m=*g.full;int mid=m.add({c.x+w*.8f*(float)cos(a),h+z*.35f,c.z+w*.8f*(float)sin(a),0,1,0,.5f,.5f,1,0,0,3}),last=0;
  for(int q=0;q<=6;q++){float t=a+(q/6.f-.5f)*2.4f*z/w*.8f,R=w*.92f+z*(float)sin(PI*q/6);int e=m.add({c.x+R*(float)cos(t),h,c.z+R*(float)sin(t),(float)cos(t)*.4f,.8f,(float)sin(t)*.4f,q/6.f,.4f,1,0,0,3});if(q){int k3[]={mid,last,e};if(m.indices<47990)for(int i:k3)m.index[m.indices++]=i;}last=e;}}
}
static void growTreeMeshes(){
 spruce(0,{.10f,.10f,.62f,1.f,1.f,104,spruceReach0,61121});
 spruce(1,{.17f,.24f,.44f,.75f,.9f,96,spruceReach1,7433});
 spruce(2,{.15f,.16f,1.02f,1.45f,1.05f,96,spruceReach2,18211});
 spruce(3,{.035f,.05f,.30f,.35f,1.75f,62,spruceReach3,90289});
 pine(4,33391);birch(5,51287,false);birch(6,77023,true);snag(7,12983);
 spruce(8,{.05f,.10f,.50f,.8f,1.15f,92,flagReach,44017});snapped(9,55103);
 spruce(10,{.20f,.20f,1.10f,1.6f,1.0f,92,oldReach,66029});birch(11,71143,false,true);
 spruce(12,{.13f,.20f,.84f,1.2f,1.12f,98,spruceReach2,30871});spruce(13,{.21f,.36f,.50f,.8f,1.28f,72,spruceReach0,92317});
 pine(14,60413,.27f,.02f,.018f,.80f,38);pine(15,14779,.40f,.17f,-.06f,1.32f,30);birch(16,38609,false);snag(17,25117,.52f);
}
static void growModels(){
 drawAtlas();drawBark();growTreeMeshes();
}
}
