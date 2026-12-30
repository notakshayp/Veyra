#pragma once
// Island space, four metres per sample. Neither surface changes collision.
// Sheet 0: linear diffuse colour times three, perceptual roughness.
// Sheet 1: relief normal XZ, hemispherical sky visibility, crown height / 24.
namespace uplands {
struct Cell {unsigned char r,g,b,a;};
static unsigned char byte(float f){return 255*clamp(f)+.5f;}
static void build(Cell* soil,Cell* canopy){
 constexpr int area=N*N;
 std::vector<float> top(area),lift(area);
 for(int t=0;t<woods;t++){
  auto& g=grove[t];if(g.ao==Dead||g.ao==Snapped)continue;
  float x=(g.x+L)*.25f,z=(g.z+L)*.25f;
  float radius=.25f*(1.85f+.32f*g.s*g.w);
  int reach=int(radius)+1;
  for(int j=int(z)-reach;j<=int(z)+reach;j++)for(int i=int(x)-reach;i<=int(x)+reach;i++){
   if(i<0||j<0||i>=N||j>=N)continue;
   float cover=clamp(1-(sq(i-x)+sq(j-z))/sq(radius));
   int k=j*N+i;top[k]=mx(top[k],g.s*(.55f*cover+.45f*__builtin_sqrtf(cover)));
  }
 }
 geology::rows(0,N,[&](int j){for(int i=0;i<N;i++){
  int k=j*N+i;float h=H[k],x=i*4-L,z=j*4-L;
  soil[k]={21,24,18,180};canopy[k]={128,128,255,0};
  if(!i||!j||i>=N-1||j>=N-1||h< -6||h>550)continue;
  auto b=atlas+4*k;auto g=geology::geo+4*k;
  float slope=len(H[k-1]-H[k+1],H[k-N]-H[k+N])*.125f;
  float bowl=clamp(((H[k-1]+H[k+1]+H[k-N]+H[k+N])*.25f-h)*.55f,-1,1);
  float crag=g[0]/255.f,scree=g[1]/255.f,drain=g[2]/255.f,expose=g[3]/255.f;
  float coast=h-waterAt(x,z);
  float patch=n(x,z,32,331),grain=n(x,z,11,879),fine=rand2(i,j,seed+412)-.5f;
  float wet=clamp(.26f+.62f*drain+.32f*bowl+.4f*(.5f-expose)+.3f*patch+.19f*grain);
  float crowns=sm(.5f,6.f,top[k]),stand=b[1]/255.f;
  float heath=sm(.42f,.68f,expose+.24f*patch-.12f*bowl);
  float r=.108f,gc=.118f,bl=.044f,rough=.83f;
  auto layer=[&](float w,float R,float G,float B,float A){
   w=clamp(w);r=mix(r,R,w);gc=mix(gc,G,w);bl=mix(bl,B,w);rough=mix(rough,A,w);
  };
  layer(heath,.092f,.055f,.040f,.89f);
  layer(sm(.16f,.46f,slope)*sm(.78f,.52f,slope)*sm(-.36f,.42f,patch),.098f,.082f,.026f,.86f);
  layer(sm(.42f,.7f,wet),.070f,.128f,.040f,.76f);
  layer(sm(.63f,.88f,wet+.22f*grain),.036f,.027f,.018f,.65f);
  layer(sm(.78f,.97f,wet)*sm(.12f,.03f,slope),.024f,.034f,.037f,.21f);
  float stones=sm(.49f,.78f,crag*.61f+scree*.76f+slope*.52f+grain*.28f+fine*.25f);
  layer(stones,.137f,.133f,.121f,.77f);
  float fan=sm(.28f,.66f,drain)*sm(12,1,coast);
  layer(fan,.15f,.13f,.106f,.75f);
  float burn=sm(.54f,.87f,drain+.10f*grain+.06f*bowl);
  layer(burn,.034f,.049f,.051f,.27f);
  layer(sm(5.8f,1.f,coast+.65f*grain),.19f,.173f,.139f,.74f);
  layer(sm(1.5f,-.2f,coast),.058f,.054f,.051f,.31f);
  layer(sm(44,0,b[2])*(.32f+.21f*patch),.137f,.108f,.078f,.81f);
  layer(clamp(crowns*.88f+stand*.46f),.020f,.044f,.018f,.84f);
  float tone=1+.30f*grain+.20f*patch+.34f*fine;
  soil[k]={byte(3*r*tone),byte(3*gc*tone),byte(3*bl*tone),byte(rough)};
  lift[k]=top[k]*.5f+(stones*(1.2f+fine)+.4f*grain-.64f*burn);
 }});
 geology::rows(1,N-1,[&](int j){for(int i=1;i<N-1;i++){
  int k=j*N+i;if(H[k]<-6||H[k]>550)continue;
  float x=(lift[k-1]-lift[k+1])*.125f,z=(lift[k-N]-lift[k+N])*.125f;
  float m=.5f/__builtin_sqrtf(1+x*x+z*z),occlusion=0;
  for(int d:{1,-1,N,-N}){
   float horizon=H[k+d]-H[k]+lift[k+d]-lift[k];
   if(i>2&&j>2&&i<N-3&&j<N-3)horizon=mx(horizon,(H[k+2*d]-H[k]+lift[k+2*d]-lift[k])*.5f);
   occlusion+=clamp(horizon*.2f);
  }
  canopy[k]={byte(.5f+x*m),byte(.5f+z*m),byte(1-.115f*occlusion-.28f*sm(0,6,top[k])),byte(top[k]/24)};
 }});
}
#ifndef UPLANDS_TEST
static U soilT,crownT;
static void upload(){
 std::vector<Cell> soil(N*N),canopy(N*N);build(soil.data(),canopy.data());
 detailMap(soilT,N,GL_RGBA8,GL_UNSIGNED_BYTE,soil.data(),GL_CLAMP_TO_EDGE);
 detailMap(crownT,N,GL_RGBA8,GL_UNSIGNED_BYTE,canopy.data(),GL_CLAMP_TO_EDGE);
 glActiveTexture(GL_TEXTURE0+56);glBindTexture(GL_TEXTURE_2D,soilT);
 glActiveTexture(GL_TEXTURE0+57);glBindTexture(GL_TEXTURE_2D,crownT);glActiveTexture(GL_TEXTURE0);
}
#endif
}
