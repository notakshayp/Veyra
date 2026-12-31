// Adds an old blackletter to the lettering atlas as a third face, in rows below
// what is there, without touching a cell of the first two. Run once:
//   build/blackletter assets/source/fonts/UnifrakturCook-Bold.ttf
#import <CoreText/CoreText.h>
#import <Foundation/Foundation.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../assets/widths.h"
struct P{double x,y;};struct Seg{P a,b;};struct Cell{int w=0,h=0,ox=0,oy=0,u=0,v=0;double adv=0;std::vector<unsigned char> px;};
typedef std::pair<std::vector<Seg>,std::pair<P,P>> Lines;
static void flatten(void* info,const CGPathElement* e){auto&s=*(Lines*)info;P&cur=s.second.first,&start=s.second.second;auto to=[&](P p){if(p.x!=cur.x||p.y!=cur.y)s.first.push_back({cur,p});cur=p;};auto pt=[&](int i){return P{e->points[i].x,e->points[i].y};};
 if(e->type==kCGPathElementMoveToPoint)cur=start=pt(0);else if(e->type==kCGPathElementAddLineToPoint)to(pt(0));
 else if(e->type==kCGPathElementAddQuadCurveToPoint){P a=cur,b=pt(0),c=pt(1);for(int i=1;i<=12;i++){double t=i/12.,k=1-t;to({k*k*a.x+2*k*t*b.x+t*t*c.x,k*k*a.y+2*k*t*b.y+t*t*c.y});}}
 else if(e->type==kCGPathElementAddCurveToPoint){P a=cur,b=pt(0),c=pt(1),d=pt(2);for(int i=1;i<=16;i++){double t=i/16.,k=1-t;to({k*k*k*a.x+3*k*k*t*b.x+3*k*t*t*c.x+t*t*t*d.x,k*k*k*a.y+3*k*k*t*b.y+3*k*t*t*c.y+t*t*t*d.y});}}else to(start);}
int main(int argc,char**argv){@autoreleasepool{
 const int faces=int(sizeof glyphs/sizeof glyphs[0])/glyphSet;if(faces!=2){fprintf(stderr,"the atlas already has %d faces\n",faces);return 1;}
 std::vector<unsigned char> atlas(size_t(glyphW)*glyphH);FILE*f=fopen("assets/text.bin","rb");if(!f||fread(atlas.data(),1,atlas.size(),f)!=atlas.size())return 1;fclose(f);
 auto font=CTFontCreateWithGraphicsFont(CGFontCreateWithDataProvider(CGDataProviderCreateWithFilename(argv[1])),glyphEm,0,0);if(!font)return 1;
 std::vector<Cell> cells(95);
 for(int k=0;k<95;k++){UniChar u=32+k;CGGlyph g;auto&c=cells[k];if(!CTFontGetGlyphsForCharacters(font,&u,&g,1)){c.adv=-1;continue;}CGSize adv;CTFontGetAdvancesForGlyphs(font,kCTFontOrientationHorizontal,&g,&adv,1);c.adv=adv.width/glyphEm;
  Lines s;if(auto p=CTFontCreatePathForGlyph(font,g,0))CGPathApply(p,&s,flatten);if(s.first.empty())continue;double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(auto&q:s.first)for(P p:{q.a,q.b}){x0=fmin(x0,p.x);x1=fmax(x1,p.x);y0=fmin(y0,p.y);y1=fmax(y1,p.y);}
  int l=floor(x0)-glyphSpread,r=ceil(x1)+glyphSpread,t=ceil(y1)+glyphSpread,b=floor(y0)-glyphSpread;c.w=r-l;c.h=t-b;c.ox=l;c.oy=t;c.px.resize(c.w*c.h);
  for(int j=0;j<c.h;j++)for(int i=0;i<c.w;i++){double x=l+i+.5,y=t-j-.5,best=1e18;int wind=0;for(auto&q:s.first){double dx=q.b.x-q.a.x,dy=q.b.y-q.a.y,v=((x-q.a.x)*dx+(y-q.a.y)*dy)/(dx*dx+dy*dy);v=fmin(1,fmax(0,v));double ex=x-q.a.x-v*dx,ey=y-q.a.y-v*dy;best=fmin(best,ex*ex+ey*ey);if((q.a.y<=y)!=(q.b.y<=y)){double cx=q.a.x+(y-q.a.y)*dx/dy;if(cx>x)wind+=dy>0?1:-1;}}
   c.px[i+j*c.w]=(unsigned char)lround(255*fmin(1,fmax(0,.5+.5*sqrt(best)*(wind?1:-1)/glyphSpread)));}}
 std::vector<Cell*> order;for(auto&c:cells)if(c.w)order.push_back(&c);std::sort(order.begin(),order.end(),[](Cell*a,Cell*b){return a->h>b->h;});
 int x=0,y=glyphH,row=0;for(auto c:order){if(x+c->w>glyphW){x=0;y+=row;row=0;}c->u=x;c->v=y;x+=c->w;row=std::max(row,c->h);}int H=(y+row+63)/64*64;atlas.resize(size_t(glyphW)*H);
 for(auto c:order)for(int j=0;j<c->h;j++)for(int i=0;i<c->w;i++)atlas[size_t(c->v+j)*glyphW+c->u+i]=c->px[i+j*c->w];
 std::string rows,kern="{";char t[120];for(int k=0;k<glyphSet;k++){Glyph g=glyphs[glyphSet+k];if(k<95&&cells[k].adv>=0){auto&c=cells[k];g={short(c.u),short(c.v),short(c.w),short(c.h),short(c.ox),short(c.oy),float(c.adv)};}snprintf(t,sizeof t,"{%d,%d,%d,%d,%d,%d,%.5ff},",g.u,g.v,g.w,g.h,g.ox,g.oy,g.adv);rows+=t;}
 for(int i=0;i<95*95;i++)kern+="0,";kern+="},";
 std::string h;f=fopen("assets/widths.h","rb");char b[4096];size_t n;while((n=fread(b,1,sizeof b,f))>0)h.append(b,n);fclose(f);
 auto swap=[&](const std::string&a,const std::string&c){size_t at=h.find(a);if(at==std::string::npos){fprintf(stderr,"cannot place %s\n",a.c_str());exit(1);}h.replace(at,a.size(),c);};
 swap("glyphH="+std::to_string(glyphH),"glyphH="+std::to_string(H));swap("};\n// Pair spacing",rows+"};\n// Pair spacing");swap("kerning[2]","kerning[3]");size_t end=h.rfind("};");h.insert(end,kern);
 f=fopen("assets/text.bin","wb");fwrite(atlas.data(),1,atlas.size(),f);fclose(f);f=fopen("assets/widths.h","wb");fwrite(h.data(),1,h.size(),f);fclose(f);printf("atlas %dx%d, third face added\n",glyphW,H);
}}
