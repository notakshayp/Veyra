// The app icon and the installer's window, drawn from maths: dark stone, a rune
// cut into it, and what burns at the bottom of the cut.
// usage: build/brand   writes assets/Veyra.png, assets/installer.png (@2x) and build/pointer.png
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#include <cmath>
#include <dispatch/dispatch.h>
#include <vector>
#include "../src/pointer.h"
#include "letter-v.h"
struct F{float r,g,b;};static F operator*(F a,float k){return{a.r*k,a.g*k,a.b*k};}static F operator+(F a,F b){return{a.r+b.r,a.g+b.g,a.b+b.b};}static F operator*(F a,F b){return{a.r*b.r,a.g*b.g,a.b*b.b};}
static float cl(float x,float a=0,float b=1){return x<a?a:x>b?b:x;}static float mx_(float a,float b,float t){return a+(b-a)*t;}static float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static float h2(int x,int y){unsigned n=unsigned(x)*374761393u+unsigned(y)*668265263u;n=(n^(n>>13))*1274126177u;return((n^(n>>16))&0xffffff)/float(0xffffff);}
static float no(float x,float y){int i=floorf(x),j=floorf(y);float u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);return mx_(mx_(h2(i,j),h2(i+1,j),u),mx_(h2(i,j+1),h2(i+1,j+1),u),v);}
static float fb(float x,float y,int n){float s=0,a=.5f,t=0;for(int i=0;i<n;i++){s+=a*no(x,y);t+=a;x=x*2.03f+7.1f;y=y*2.03f+3.7f;a*=.52f;}return s/t;}
static float ridge(float x,float y){float s=0,a=.55f;for(int i=0;i<5;i++){s+=a*(1-fabsf(2*no(x,y)-1));x=x*2.1f+3;y=y*2.1f+9;a*=.5f;}return s;}
// Stone as a height, in units of the picture's height.
static float rock(float x,float y){return .030f*fb(x*3.1f,y*3.1f,3)+.020f*powf(ridge(x*2.3f+4,y*2.3f),2)+.0060f*fb(x*19,y*19,4)+.0016f*fb(x*70,y*70,2)-.010f*(1-ss(0,.045f,fabsf(fb(x*2.7f+11,y*2.7f+5,4)-.5f)));}
static const float cuts[][4]={{-.285f,-.290f,-.133f,-.062f},{-.133f,-.062f,0,.262f},{0,.262f,.133f,-.062f},{.133f,-.062f,.285f,-.290f},{-.133f,-.062f,.133f,-.062f},{0,-.062f,0,.088f}};
static float rune(float x,float y,float&heart){float wob=.0065f*(fb(x*17+3,y*17,3)-.5f)*2,best=9;heart=9;for(int i=0;i<6;i++){auto c=cuts[i];float vx=c[2]-c[0],vy=c[3]-c[1],h=cl(((x-c[0])*vx+(y-c[1])*vy)/(vx*vx+vy*vy)),l=hypotf(x-c[0]-vx*h,y-c[1]-vy*h);
  bool end=i==0||i==3||i==5;float e=i==0?h:i==3?1-h:i==5?1-h:1,w=.0365f*(end?mx_(.30f,1,ss(0,.55f,e)):1)*(i>3?.74f:1);best=fminf(best,l-w+wob);heart=fminf(heart,l/w);}return best;}
static F fire(float t){return{1.9f*powf(t,1.15f),1.05f*powf(t,3.2f),.42f*powf(t,6.5f)};}
// k: size of the rune, (cx,cy) its place, burn: how much light it gives
static F slab(float x,float y,float cx,float cy,float k,float burn,float dim){
 const float e=.0016f;auto H=[&](float a,float b){float he,d=rune((a-cx)/k,(b-cy)/k,he)*k;return rock(a,b)-.036f*k*(1-ss(-.030f*k,.006f*k,d));};
 float h=H(x,y),nx=-(H(x+e,y)-h)/e,ny=-(H(x,y+e)-h)/e,l=1/sqrtf(nx*nx+ny*ny+1);nx*=l;ny*=l;float nz=l;
 float heart,d=rune((x-cx)/k,(y-cy)/k,heart);float g=fb(x*7+30,y*7,4),v=fb(x*2.1f+60,y*2.1f,3);F base=F{.0145f,.0130f,.0150f}*(.55f+.9f*g)+F{.0060f,.0022f,.0015f}*v;
 float sun=cl(nx*-.50f+ny*-.62f+nz*.60f),sky=.5f-.5f*ny;F c=base*F{1.35f,1.30f,1.36f}*(sun*2.1f+sky*.42f);
 float sp=powf(cl(nx*-.33f+ny*-.42f+nz*.85f),26);c=c+F{.030f,.027f,.030f}*sp*(.3f+g);
 // light out of the cut on the stone round it, stronger where the stone faces it
 float fall=expf(-fmaxf(d,0)*13)*1.05f+expf(-fmaxf(d,0)*4.6f)*.30f;c=c+base*F{17.f,1.55f,.40f}*fall*burn*(.55f+.9f*cl(nz-.3f));c=c+F{.11f,.006f,.002f}*expf(-fmaxf(d,0)*6.5f)*burn*.55f;
 float in=1-ss(-.0055f,.0025f,d);if(in>0){float flow=fb(x/k*23+5,y/k*23,4),crust=ss(.50f,.72f,fb(x/k*31+80,y/k*31+7,4)),t=cl(1.08f-heart*.62f)*(.72f+.5f*flow);F m=fire(cl(t*(1-.42f*crust)))*(1.15f*burn);F wall=base*F{22,1.8f,.5f}*burn;float q=ss(1.02f,.70f,heart);c=c*(1-in)+(wall*(1-q)+m*q)*in;}
 c=c*dim;auto tone=[](float v){v=v*1.25f;return powf(cl((v*(2.51f*v+.03f))/(v*(2.43f*v+.59f)+.14f)),1/2.2f);};return{tone(c.r),tone(c.g),tone(c.b)};}
// The installer lies on the island's own cliff: a photographed face, relit, with the rune cut into it.
static std::vector<unsigned char> face_,relief_;
static void loadStone(){for(int k=0;k<2;k++){auto&v=k?relief_:face_;v.resize(1024*1024*3);FILE*f=fopen(k?"assets/soil/mossy_rock_nor_gl.rgb":"assets/soil/mossy_rock_diff.rgb","rb");if(!f||fread(v.data(),1,v.size(),f)!=v.size()){fprintf(stderr,"no stone\n");exit(1);}fclose(f);}}
static F look(const std::vector<unsigned char>&v,float x,float y){x=x*1024-.5f;y=y*1024-.5f;int i=floorf(x),j=floorf(y);float u=x-i,w=y-j;auto at=[&](int a,int b){a&=1023;b&=1023;auto q=&v[(b*1024+a)*3];return F{q[0]/255.f,q[1]/255.f,q[2]/255.f};};return (at(i,j)*(1-u)+at(i+1,j)*u)*(1-w)+(at(i,j+1)*(1-u)+at(i+1,j+1)*u)*w;}
static F cliff(float x,float y,float cx,float cy,float k){
 const float e=.0011f,sc=920.f/1024;float U=x*sc+.62f,V=y*sc+.47f;F a=look(face_,U,V),m=look(relief_,U,V);float l=mx_(.115f,powf(.30f*a.r+.52f*a.g+.18f*a.b,2.2f),.42f); // the blotches calmed, the grain and the cracks kept
 F base=F{l*.92f,l*.90f,l*.97f}*.34f+F{powf(a.r,2.2f),powf(a.g,2.2f),powf(a.b,2.2f)}*.035f; // lichen gone to ash, only a breath of its colour left
 auto cut=[&](float p,float q){float h;float d=rune((p-cx)/k,(q-cy)/k,h)*k;return -.040f*k*(1-ss(-.030f*k,.007f*k,d));};
 float h=cut(x,y),nx=(m.r*2-1)*1.25f-(cut(x+e,y)-h)/e,ny=-(m.g*2-1)*1.25f-(cut(x,y+e)-h)/e,nz=fmaxf(m.b*2-1,.2f),n=1/sqrtf(nx*nx+ny*ny+nz*nz);nx*=n;ny*=n;nz*=n;
 float heart,d=rune((x-cx)/k,(y-cy)/k,heart),sun=cl(nx*-.55f+ny*-.60f+nz*.58f);F c=base*F{1.02f,1.f,1.10f}*(sun*sun*1.55f+.16f);
 float sp=powf(cl(nx*-.36f+ny*-.40f+nz*.84f),30);c=c+F{.05f,.048f,.052f}*sp;
 // Two pools of ember light where the icons lie, bright enough that a name reads on them in black or in white.
 for(float px:{-.3587f,.3587f}){float q=hypotf((x-px)*.92f,(y-.245f)*1.05f),g=expf(-q*q*30);c=c+(base*.9f+F{.040f,.040f,.040f})*F{2.1f,1.30f,1.0f}*g*(.40f+.60f*sun);}
 float fall=expf(-fmaxf(d,0)*13)*1.0f+expf(-fmaxf(d,0)*4.8f)*.22f;c=c+(base+F{.010f,.010f,.010f})*F{13.f,1.0f,.25f}*fall*(.45f+.9f*sun);c=c+F{.10f,.006f,.002f}*expf(-fmaxf(d,0)*7)*.5f;
 float in=1-ss(-.0030f,.0014f,d);if(in>0){float flow=fb(x/k*23+5,y/k*23,4),crust=ss(.50f,.72f,fb(x/k*31+80,y/k*31+7,4)),t=cl(1.08f-heart*.62f)*(.72f+.5f*flow);F f_=fire(cl(t*(1-.42f*crust)));F wall=base*F{16,1.6f,.45f};float q=ss(1.02f,.70f,heart);c=c*(1-in)+(wall*(1-q)+f_*q)*in;}
 c=c*mx_(1.08f,.34f,ss(.30f,.86f,hypotf(x*.72f,y)));auto tone=[](float v){v=v*1.30f;return powf(cl((v*(2.51f*v+.03f))/(v*(2.43f*v+.59f)+.14f)),1/2.2f);};return{tone(c.r),tone(c.g),tone(c.b)};}
static CGContextRef canvas(int W,int H){auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);auto c=CGBitmapContextCreate(nullptr,W,H,8,W*4,cs,kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(cs);return c;}
static void paint(CGContextRef c,float cx,float cy,float k,float burn,bool vig){int W=CGBitmapContextGetWidth(c),H=CGBitmapContextGetHeight(c);auto p=(unsigned char*)CGBitmapContextGetData(c);size_t row=CGBitmapContextGetBytesPerRow(c);
 dispatch_apply(H,DISPATCH_APPLY_AUTO,^(size_t j){for(int i=0;i<W;i++){F s{0,0,0};for(int a=0;a<4;a++){float x=(i+.25f+.5f*(a&1)-W*.5f)/H,y=(j+.25f+.5f*(a>>1)-H*.5f)/H,r=vig?hypotf(x*.62f,y):hypotf(x,y);s=s+slab(x,y,cx,cy,k,burn,vig?mx_(1,.42f,ss(.25f,.75f,r)):mx_(1.12f,.62f,ss(.20f,.70f,r)));}auto q=p+j*row+i*4;q[0]=255*cl(s.r*.25f);q[1]=255*cl(s.g*.25f);q[2]=255*cl(s.b*.25f);q[3]=255;}});}
static void save(CGContextRef c,NSString*to,double dpi){auto i=CGBitmapContextCreateImage(c);auto d=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:to],CFSTR("public.png"),1,nullptr);CGImageDestinationAddImage(d,i,(__bridge CFDictionaryRef)@{(id)kCGImagePropertyDPIWidth:@(dpi),(id)kCGImagePropertyDPIHeight:@(dpi)});CGImageDestinationFinalize(d);CFRelease(d);CGImageRelease(i);}
static void words(CGContextRef c,CTFontRef f,NSString*s,double x,double y,CGFloat*rgba,double track,CGColorRef halo,double blur){
 auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);auto col=CGColorCreate(cs,rgba);auto a=[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)f,(id)kCTForegroundColorAttributeName:(__bridge id)col,(id)kCTKernAttributeName:@(track)}];
 auto l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);double w=CTLineGetTypographicBounds(l,0,0,0)-track;CGContextSaveGState(c);if(halo)CGContextSetShadowWithColor(c,CGSizeZero,blur,halo);CGContextSetTextPosition(c,x-w*.5,y);CTLineDraw(l,c);CGContextRestoreGState(c);CFRelease(l);CGColorRelease(col);CGColorSpaceRelease(cs);}
int main(){@autoreleasepool{
 [NSApplication sharedApplication];
 {const int N=1024;auto full=canvas(824,824);paint(full,0,.012f,1.06f,.70f,false);auto c=canvas(N,N);CGRect r=CGRectMake(100,100,824,824);auto path=CGPathCreateWithRoundedRect(r,185,185,nullptr);
  auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGFloat dark[]={0,0,0,.42};auto sh=CGColorCreate(cs,dark);CGContextSaveGState(c);CGContextSetShadowWithColor(c,CGSizeMake(0,-11),24,sh);CGContextAddPath(c,path);CGContextSetRGBFillColor(c,.04,.035,.04,1);CGContextFillPath(c);CGContextRestoreGState(c);
  CGContextSaveGState(c);CGContextAddPath(c,path);CGContextClip(c);auto i=CGBitmapContextCreateImage(full);CGContextDrawImage(c,r,i);CGContextAddPath(c,path);CGContextSetLineWidth(c,7);CGContextSetRGBStrokeColor(c,1,.90,.80,.17);CGContextStrokePath(c);CGContextRestoreGState(c);save(c,@"assets/Veyra.png",72);}
 {const int W=1440,H=920;auto c=canvas(W,H);loadStone();
  auto p=(unsigned char*)CGBitmapContextGetData(c);size_t row=CGBitmapContextGetBytesPerRow(c);
  dispatch_apply(H,DISPATCH_APPLY_AUTO,^(size_t j){for(int i=0;i<W;i++){F s{0,0,0};for(int a=0;a<4;a++){float x=(i+.25f+.5f*(a&1)-W*.5f)/H,y=(j+.25f+.5f*(a>>1)-H*.5f)/H;s=s+cliff(x,y,0,-.305f,.40f);}auto q=p+j*row+i*4;q[0]=255*cl(s.r*.25f);q[1]=255*cl(s.g*.25f);q[2]=255*cl(s.b*.25f);q[3]=255;}});
  auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGFloat em[]={1,.20,.06,.9},bk[]={0,0,0,.95};auto ember=CGColorCreate(cs,em),black=CGColorCreate(cs,bk);
  auto d=CGDataProviderCreateWithFilename("assets/source/fonts/UnifrakturCook-Bold.ttf");auto g=CGFontCreateWithDataProvider(d);const double E=126;auto big=CTFontCreateWithGraphicsFont(g,E,0,0),mid=CTFontCreateWithGraphicsFont(g,40,0,0);
  CGFloat bone[]={.965,.93,.87,1},pale[]={.90,.84,.76,.95};
  {auto l=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:@"eyra" attributes:@{(id)kCTFontAttributeName:(__bridge id)big}]);double rest=CTLineGetTypographicBounds(l,0,0,0),x0=W*.5-(letterV_wide*E+rest)*.5,y0=H-418;CFRelease(l);
   CGContextSaveGState(c);CGContextSetShadowWithColor(c,CGSizeMake(0,-3),16,black);CGContextBeginPath(c);bool first=true;for(auto&q:letterV){if(first)CGContextMoveToPoint(c,x0+q[0]*E,y0+q[1]*E);else CGContextAddLineToPoint(c,x0+q[0]*E,y0+q[1]*E);first=false;}CGContextClosePath(c);CGContextSetRGBFillColor(c,bone[0],bone[1],bone[2],1);CGContextFillPath(c);CGContextRestoreGState(c);words(c,big,@"eyra",x0+letterV_wide*E+rest*.5,y0,bone,0,black,16);}
  // the way across, cut like the rest
  double y=H-640;CGContextSetLineCap(c,kCGLineCapSquare);CGContextSetLineJoin(c,kCGLineJoinMiter);for(int k=0;k<3;k++){CGContextSaveGState(c);CGContextSetShadowWithColor(c,CGSizeZero,k?12:26,ember);CGContextSetLineWidth(c,k==0?14:k==1?9:3);if(k<2)CGContextSetRGBStrokeColor(c,1,.22,.07,1);else CGContextSetRGBStrokeColor(c,1,.80,.58,1);CGContextMoveToPoint(c,610,y);CGContextAddLineToPoint(c,822,y);CGContextMoveToPoint(c,772,y+44);CGContextAddLineToPoint(c,826,y);CGContextAddLineToPoint(c,772,y-44);CGContextStrokePath(c);CGContextRestoreGState(c);}
  words(c,mid,@"Drag to Applications",W*.5,H-866,pale,.5,black,10);save(c,@"assets/installer.png",144);}
 {auto c=canvas(1500,560);[NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:c flipped:NO]];for(int k=0;k<2;k++){for(int d=0;d<2;d++){d?CGContextSetRGBFillColor(c,.72,.76,.78,1):CGContextSetRGBFillColor(c,.10,.12,.15,1);CGContextFillRect(c,CGRectMake(k*750+d*375,0,375,560));
   [emberPointer(k).image drawInRect:NSMakeRect(k*750+d*375+20,190,340,340)];[emberPointer(k).image drawInRect:NSMakeRect(k*750+d*375+150,60,88,88)];}}save(c,@"build/pointer.png",72);}
}}
