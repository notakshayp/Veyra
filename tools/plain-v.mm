// Puts the plain V in place of the third face's own, in a new row of the atlas.
// usage, once: clang++ -std=c++17 -O2 tools/plain-v.mm -o build/plain-v && build/plain-v
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../assets/widths.h"
#include "letter-v.h"
int main(){
 std::vector<unsigned char> atlas(size_t(glyphW)*glyphH);FILE*f=fopen("assets/text.bin","rb");if(!f||fread(atlas.data(),1,atlas.size(),f)!=atlas.size())return 1;fclose(f);
 const int k=2*glyphSet+('V'-32),n=int(sizeof letterV/sizeof letterV[0]);double x0=9,x1=-9,y0=9,y1=-9;for(auto&p:letterV){x0=fmin(x0,p[0]);x1=fmax(x1,p[0]);y0=fmin(y0,p[1]);y1=fmax(y1,p[1]);}
 int l=int(floor(x0*glyphEm))-glyphSpread,r=int(ceil(x1*glyphEm))+glyphSpread,t=int(ceil(y1*glyphEm))+glyphSpread,b=int(floor(y0*glyphEm))-glyphSpread,w=r-l,h=t-b,H=(glyphH+h+63)/64*64;atlas.resize(size_t(glyphW)*H);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){double x=l+i+.5,y=t-j-.5,best=1e18;bool in=false;for(int a=0;a<n;a++){double ax=letterV[a][0]*glyphEm,ay=letterV[a][1]*glyphEm,bx=letterV[(a+1)%n][0]*glyphEm,by=letterV[(a+1)%n][1]*glyphEm,dx=bx-ax,dy=by-ay,v=fmin(1,fmax(0,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)));best=fmin(best,hypot(x-ax-v*dx,y-ay-v*dy));if((ay<=y)!=(by<=y)&&ax+(y-ay)*dx/dy>x)in=!in;}
  atlas[size_t(glyphH+j)*glyphW+i]=(unsigned char)lround(255*fmin(1,fmax(0,.5+.5*best*(in?1:-1)/glyphSpread)));}
 std::string s;f=fopen("assets/widths.h","rb");char c[4096];size_t m;while((m=fread(c,1,sizeof c,f))>0)s.append(c,m);fclose(f);
 size_t at=s.find("glyphs[]={")+10;for(int i=0;i<k;i++)at=s.find("},",at)+2;size_t end=s.find("},",at)+2;char row[120];snprintf(row,sizeof row,"{%d,%d,%d,%d,%d,%d,%.5ff},",0,glyphH,w,h,l,t,letterV_wide);s.replace(at,end-at,row);
 std::string a="glyphH="+std::to_string(glyphH);s.replace(s.find(a),a.size(),"glyphH="+std::to_string(H));
 f=fopen("assets/text.bin","wb");fwrite(atlas.data(),1,atlas.size(),f);fclose(f);f=fopen("assets/widths.h","wb");fwrite(s.data(),1,s.size(),f);fclose(f);printf("atlas %dx%d, V replaced\n",glyphW,H);}
