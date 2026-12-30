// Walk every passage of both caves with ordinary input: in at the mouth, down
// each branch, across the water, and out by the high ways.
#include "src/cover.h"
#include "src/solid.h"
#include "src/connect.h"
#include "src/worthy.h"
int main(int argc,char**argv){
 seed=argc>1?U(strtoul(argv[1],nullptr,10)):7321;makeWorld();survey::registerTrees();
 cover::makeMeshes();cover::newSeason();solidTop=solid::topAt;
 int bad=0;auto& p=player;
 for(auto&w:worthy::ways())if(worthy::open(w))for(int attempt=0;attempt<(w.at[0].z<-7?3:2);attempt++){
  bool back=attempt==1,jump=attempt==2;
  // Look a couple of metres ahead, as anyone walking a passage does.
  std::vector<survey::Point> at;for(size_t q=0;q+1<w.at.size();q++){auto a=w.at[q],b=w.at[q+1];int m=1+int(len(b.x-a.x,b.z-a.z)/2);for(int j=0;j<m;j++)at.push_back({mix(a.x,b.x,j/float(m)),mix(a.z,b.z,j/float(m))});}at.push_back({w.at.back().x,w.at.back().z});
  auto exitZ=at[0];(void)exitZ;for(auto&m:at)hollows::bend(w.site,m.x,m.z);
  if(jump)printf("jumping entrance • ");if(back)std::reverse(at.begin(),at.end());auto s=hollows::site[w.site];
  bool outside=(at[0].z<-7);startBelow=!outside&&!(back&&w.needs==7&&w.site==0);{float lo=hollows::stand(s.x+at[0].x,s.z-at[0].z,-1e9f).floor;(void)lo;}
  p.x=s.x+at[0].x;p.z=s.z-at[0].z;resetMotion();for(bool&k:keys)k=false;keys['W']=true;
  float path=0,low=1e4f,swam=0;size_t k=1;int frames=0,stuck=0;float best=1e9f;std::string why;
  int tries=0;bool again=false;
  for(;k<at.size();){
   // Held up at a corner: step back to the middle of the way and go round it.
   size_t to=again?k-1:k;float x=s.x+at[to].x,z=s.z-at[to].z,d=len(p.x-x,p.z-z);
   if(again&&(d<.35f||stuck>200)){again=false;best=1e9f;stuck=0;continue;}
   if(!again&&stuck>70&&tries<8){tries++;again=true;best=1e9f;stuck=0;continue;}
   if(!again&&d<.85f){k++;tries=0;best=1e9f;stuck=0;continue;}
   // Face the mark; when held up, feel along the wall and try a jump.
   float side=stuck>25?((stuck/40+tries)%2?.8f:-.8f):0;p.yaw=atan2(x-p.x,p.z-z)+side;if(stuck%90==60||(jump&&frames%51==12&&path<22))leap=true;
   float X=p.x,Z=p.z;updateWalk(1.f/60);elapsed+=1.f/60;path+=len(p.x-X,p.z-Z);if(waterAt(p.x,p.z)-feet>1.3f)swam+=len(p.x-X,p.z-Z);
   auto here=hollows::stand(p.x,p.z,feet);low=mn(low,here.roof-eyeHeight);
   if(d<best-.05f){best=d;stuck=0;}else stuck++;
   if(++frames>60*240||stuck>60*14){char b[200];snprintf(b,sizeof b,"stopped %.1f m short of mark %d at %.1f %.1f, boots %.1f floor %.1f roof %.1f",d,int(k),p.x-s.x,s.z-p.z,feet-s.base,here.floor-s.base,here.roof-s.base);why=b;break;}
  }
  bool ok=k==at.size()&&low>.12f;bad+=!ok;
  if(!ok&&argc>2&&k<at.size()){float x=s.x+at[k].x-p.x,z=s.z-at[k].z-p.z,l=len(x,z);printf("   ahead:");for(int q=0;q<9;q++){auto a=hollows::stand(p.x+x/l*q*.2f,p.z+z/l*q*.2f,feet);if(a.wall)printf(" [wall]");else printf(" [%.2f up, %.2f room]",a.floor-feet,mn(99,a.roof-a.floor));}puts("");float X=p.x,Z=p.z;printf("   heading %.0f; free ways:",57.3f*atan2(x,-z));for(int q=0;q<16;q++){float c=.05f*sin(q*PI/8),e=-.05f*cos(q*PI/8);bool ok=stepOn(X+c,Z+e);p.x=X;p.z=Z;if(ok)printf(" %.0f",q*22.5f);}float nx,nz,top=wallTop(X+x/l*.05f,Z+z/l*.05f,nx,nz);printf("; wall %.2f from %.0f; climbing %d pushing %.2f airborne %d speed %.2f\n",top>-1e8f?top-feet:-9,57.3f*atan2(nx,-nz),climbing,pushing,airborne,len(vx,vz));}
  printf("%s seed %u %s%s, %.0f m, %.0f m of it swimming, least headroom %.2f %s\n",ok?"PASS":"FAIL",seed,w.name,back?" and back":"",path,swam,low,why.c_str());
 }
 return bad;
}
