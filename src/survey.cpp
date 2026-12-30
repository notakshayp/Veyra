#include "walk.h"
#include "connect.h"
#include <chrono>
int main(int argc,char**argv){
 if(argc>1)seed=(U)strtoul(argv[1],nullptr,10);
 auto t=std::chrono::steady_clock::now();makeWorld();
 printf("Seed %u  generation %.3fs\n",seed,std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count());
 bool ok=survey::paths(argc>2);
 auto file=fopen("build/map.ppm","wb");
 if(!file){perror("build/map.ppm");return 2;}
 fprintf(file,"P6\n1024 1024\n255\n");
 float maxH=-200;int dry=0,steep=0,xi=0,zj=0;
 for(int j=0;j<N-1;j+=2)for(int i=0;i<N-1;i+=2){
  float x=i*4-L,z=j*4-L,h=relief(x,z),dep=waterAt(x,z)-h;float sl=slopeAt(x,z);
  if(h>maxH){maxH=h;xi=x;zj=z;}dry+=dep<0;steep+=dep<0&&sl>.88f;
  float l=clamp(.77f+(relief(x+4,z+4)-h)*.052f,.36f,1.18f);
  float r=dep>0?38:mix(148,226,sm(23,670,h)),g=dep>0?87:mix(159,224,sm(122,700,h)),b=dep>0?100:mix(103,228,sm(14,730,h));
  if(dep>0)l=.75f+.6f*sm(100,0,dep);
  else l*=1-.39f*forest(x,z)*sm(220,118,h);
  if(dep<=0&&gravel(x,z)<5){r=250;g=202;b=115;}
  for(auto p:survey::spawns)if(len(x-p.x,z-p.z)<35){r=250;g=65;b=25;l=1;}
  for(float a:{r,g,b})fputc((int)clamp(a*l,0,255),file);
 }
 fclose(file);
 printf("Dry %.3f km²  peak %.1f m at %d %d   steep %.1f%%\n",dry*.000064,maxH,xi,zj,100.f*steep/dry);
 return ok?0:1;
}
