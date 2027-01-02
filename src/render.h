#pragma once
#ifdef __APPLE__
#include "health.h"
#endif
#include <vector>
#include <atomic>
#ifdef __APPLE__
#include <malloc/malloc.h>
#endif
#include "cover.h"
#include "pressure.h"
#include "footprint.h"
#include "../build/packed.h"
#include "../assets/widths.h"
static float extremeScale(int w,int h){return mn(1.f,sqrtf((3840.f*2160.f)/(float(w)*h)));}
static int width=1260,height=760,rw,rh,sw,mw,mh;
static float mirrorHeight,frameRate;
static U birdProgram,vaultProgram,fallProgram,spray,precipitation,land,landSolid,sky,sea,post,present,ui,under,quadVA,landVA,landV,landI,nInd;
static U ldrTex,ldrF;
static bool wantSpatial=false,usedSpatial=false;
static float surfaceBias=0;
static float surfaceMipBias(int scene,int resolved){
 if(scene<=0||resolved<=scene)return 0;
 return mx(-.45f,.62f*log2f(float(scene)/resolved));
}
static int spatialWidth(int quality){return quality==0?1080:quality==1?1440:1680;}
static bool canUpscale(int quality,int pixels,bool still){
 return !still&&quality!=extremeQuality&&pixels>spatialWidth(quality);
}
static bool supportsSpatial(){
#ifdef VEYRA_RAKT
 return gpu::spatialSupported();
#else
 return false;
#endif
}
// Zero is the window. The offline shot tool renders into its own target.
static U screenF;
static float ownShare=0; // how much of the time the graphics chip works on this game
static float frameWork=0;static int thermal=0; // million GPU cycles a frame, and how hot macOS says it is, 0 to 3
static float comicWanted=0; // the drawn look
static bool baseM1=false;
static float ease=1,patience=14,easeTop=1; // share of the full picture size drawn now
static float prevCam[9],shutterOpen;
static U tex[14],worldF,reflectF,shadowF,depth1,depth2;
void fail(const char*);
U shader(U type,const char *src){
 U id=glCreateShader(type);const char *lines[]={"#version 410 core\n",type==GL_FRAGMENT_SHADER?"#define PIXELS\n":"",common_glsl,src};
 glShaderSource(id,4,lines,0);glCompileShader(id);int good;glGetShaderiv(id,GL_COMPILE_STATUS,&good);
 if(!good){static char log[6000];glGetShaderInfoLog(id,sizeof log,0,log);fail(log);}
 return id;
}
// Asking the driver for a uniform by name hundreds of times a frame is slow.
// Names are literals and programs live as long as the game, so remember.
static GLint knownUniform(U p,const char* name){
 struct Known{U p;const char* name;GLint at;};static Known known[4096];
 U h=(p*2654435761u^U(size_t(name)>>2)*40503u)>>7&4095;
 for(int k=0;k<4096;k++,h=(h+1)&4095){Known&e=known[h];if(e.p==p&&e.name==name)return e.at;if(!e.name){e={p,name,glGetUniformLocation(p,name)};return e.at;}}
 return glGetUniformLocation(p,name);
}
#define glGetUniformLocation knownUniform
U program(const char *v,const char *f){
 U p=glCreateProgram(),a=shader(GL_VERTEX_SHADER,v),b=shader(GL_FRAGMENT_SHADER,f);
 glAttachShader(p,a);glAttachShader(p,b);glBindFragDataLocation(p,0,"color");glBindFragDataLocation(p,0,"reading");glLinkProgram(p);int good;glGetProgramiv(p,GL_LINK_STATUS,&good);
 if(!good){static char log[6000];int at=sprintf(log,"%.70s\n",f);glGetProgramInfoLog(p,sizeof log-at,0,log+at);fail(log);}
 glDeleteShader(a);glDeleteShader(b);glUseProgram(p);
 const char* names[]={"elev","biomes","grain","mirrorTex","sceneTex","leaves","shadows","glyph","soils"};
 for(int i=0;i<9;i++)glUniform1i(glGetUniformLocation(p,names[i]),i);
 glUniform1i(glGetUniformLocation(p,"detailMap"),15);glUniform1i(glGetUniformLocation(p,"geoMap"),38);glUniform1i(glGetUniformLocation(p,"sunMap"),39);
 const char* wet[]={"shoreMap","rockMap","foamMap","waves"};
 for(int i=0;i<4;i++)glUniform1i(glGetUniformLocation(p,wet[i]),34+i);
 glUniform1i(glGetUniformLocation(p,"rockLight"),49);glUniform1i(glGetUniformLocation(p,"noteTex"),53);glUniform1i(glGetUniformLocation(p,"floraMap"),54);glUniform1i(glGetUniformLocation(p,"moorMap"),56);glUniform1i(glGetUniformLocation(p,"crownMap"),57);
 return p;
}
void texture(int slot,int w,int h,int internal,int fmt,int type,void* data,bool mip=false){
 glActiveTexture(GL_TEXTURE0+slot);glBindTexture(GL_TEXTURE_2D,tex[slot]);
 int wrap=(slot==2||slot>=8)?GL_REPEAT:GL_CLAMP_TO_EDGE;
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,fmt,type,data);
 if(mip)glGenerateMipmap(GL_TEXTURE_2D);
 // Ground is mostly seen at a glancing angle. 0x84FE is maximum anisotropy.
 if(mip&&(slot==2||slot>=8))glTexParameterf(GL_TEXTURE_2D,0x84FE,8.f);
}
void frame(U F,int slot,int w,int h,U depth){
 glBindFramebuffer(GL_FRAMEBUFFER,F);
 if(slot==6){
  texture(slot,w,h,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,0);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,tex[slot],0);
  glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
 }else{
  texture(slot,w,h,GL_RGBA16F,GL_RGBA,GL_FLOAT,0);
  // Mip chains feed lens glare and blurred reflections.
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glGenerateMipmap(GL_TEXTURE_2D);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[slot],0);
  glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
 }
 if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the render targets.");
}
static int shadowIndices;
// Rings of square cells round the walker, each twice as coarse as the last.
// The far rings are wide, so ridges two kilometres off are still drawn every
// 8 m. The index buffer is cut into blocks and only those in view are drawn.
static void archiveSettings(float*);static float lensNow();static bool worn();namespace surf{extern float view[4];}
struct Block_{float x0,z0,x1,z1;int first,count,level;}; // in cells
constexpr int rings=8,ringWide[rings]={96,96,96,96,128,192,192,192};
static std::vector<Block_> blocks_;static std::vector<GLsizei> drawN;static std::vector<const void*> drawAt;
void mesh(){
 std::vector<float> v;std::vector<U> ix;nInd=0;
 for(int l=0;l<rings;l++){
  if(l==3)shadowIndices=(int)ix.size();
  int M=ringWide[l],hole=l?ringWide[l-1]/2:0,base=(int)v.size()/4,W=2*M+1;
  for(int j=-M;j<=M;j++)for(int i=-M;i<=M;i++){v.push_back(i);v.push_back(j);v.push_back(.25f*(1<<l));v.push_back(M);}
  for(int b=-M;b<M;b+=32)for(int a=-M;a<M;a+=32){
   Block_ q{(float)a,(float)b,(float)(a+32),(float)(b+32),(int)ix.size(),0,l};
   // Columns of eight, so the GPU can reuse the row it has just shaded.
   for(int c=a;c<a+32&&c<M;c+=8)for(int j=b;j<b+32&&j<M;j++)for(int i=c;i<c+8&&i<M;i++){
    if(l&&i>=-hole&&i<hole&&j>=-hole&&j<hole)continue;
    U k=base+(j+M)*W+i+M;U t[]={k,k+W,k+1,k+1,k+W,k+W+1};ix.insert(ix.end(),t,t+6);}
   q.count=(int)ix.size()-q.first;if(q.count)blocks_.push_back(q);
  }
 }
 nInd=(int)ix.size();
 glGenVertexArrays(1,&landVA);glBindVertexArray(landVA);glGenBuffers(1,&landV);glGenBuffers(1,&landI);
 glBindBuffer(GL_ARRAY_BUFFER,landV);glBufferData(GL_ARRAY_BUFFER,v.size()*4,v.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,0,16,0);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,landI);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*4,ix.data(),GL_STATIC_DRAW);
}
// Highest ground in every 64 m square, to skip blocks that lie deep under
// the sea and, in the mirror, everything below the waterline.
static float summit_[128*128];static U summitOf=~0u;
static float highest(float x0,float z0,float x1,float z1){
 if(summitOf!=landingRevision){summitOf=landingRevision;for(int j=0;j<128;j++)for(int i=0;i<128;i++){float h=-1e9f;for(int b=0;b<=16;b++)for(int a=0;a<=16;a++)h=mx(h,H[i*16+a+(j*16+b)*N]);summit_[i+j*128]=h;}}
 auto cell=[](float v){int i=fl((v+L)/64);return i<0?0:i>127?127:i;};
 float h=-1e9f;for(int j=cell(z0);j<=cell(z1);j++)for(int i=cell(x0);i<=cell(x1);i++)h=mx(h,summit_[i+j*128]);return h;
}
void use(U);
// Does this square of ground lie over a cave?
static bool overCave(float x0,float z0,float x1,float z1){
 for(int i=0;i<2;i++){auto s=hollows::site[i];auto&e=hollows::extent[i];if(x1>s.x+e.u0-3&&x0<s.x+e.u1+3&&z1>s.z-e.t1-3&&z0<s.z-e.t0+3)return true;}return false;
}
// RAKT emits a Metal draw for each entry. Join adjacent index ranges
// without changing triangle order or joining across a material boundary.
static void terrainRun(std::vector<GLsizei>& counts,std::vector<const void*>& starts,const Block_& q){
 size_t at=size_t(q.first)*sizeof(U);
 if(!counts.empty()&&size_t(starts.back())+size_t(counts.back())*sizeof(U)==at)
  counts.back()+=q.count;
 else{starts.push_back((const void*)at);counts.push_back(q.count);}
}
static ViewWedge cameraWedge(int pass){
 float v=pass!=1?lensNow():surf::view[3]>.5f?1.25f:lensNow()*1.14f;
 return ViewWedge::camera(player.yaw,player.pitch,viewRoll,v*1.04f,float(width)/height);
}
// The part of the land a camera at the walker can see, near blocks first.
static void drawLand(int pass){
 glBindVertexArray(landVA);
 static std::vector<GLsizei> holedN;static std::vector<const void*> holedAt;holedN.clear();holedAt.clear();
 auto&p=player;auto cone=cameraWedge(pass);
 drawN.clear();drawAt.clear();
 for(auto&q:blocks_){
  float s=.25f*(1<<q.level),ax=fl(p.x/s)*s-p.x,az=fl(p.z/s)*s-p.z,cx=ax+.5f*(q.x0+q.x1)*s,cz=az+.5f*(q.z0+q.z1)*s,r=23.f*s+2;
  // Include the outer row of vertices morphed by land.vert.
  if(!cone.intersects(cx,cz,r+1.5f*s))continue;
  if(surf::view[3]<.5f&&highest(p.x+ax+q.x0*s-s,p.z+az+q.z0*s-s,p.x+ax+q.x1*s+s,p.z+az+q.z1*s+s)<(pass==1?mirrorHeight-1.5f:-14.f))continue;
  bool holed=overCave(p.x+ax+(q.x0-2)*s,p.z+az+(q.z0-2)*s,p.x+ax+(q.x1+2)*s,p.z+az+(q.z1+2)*s);
  terrainRun(holed?holedN:drawN,holed?holedAt:drawAt,q);
 }
 if(drawN.size()){use(landSolid);glMultiDrawElements(GL_TRIANGLES,drawN.data(),GL_UNSIGNED_INT,drawAt.data(),(GLsizei)drawN.size());}
 if(holedN.size()){use(land);glMultiDrawElements(GL_TRIANGLES,holedN.data(),GL_UNSIGNED_INT,holedAt.data(),(GLsizei)holedN.size());}
}
namespace timber{void prepare(U);void loadBark(const char*); }namespace falls{void start();}
#ifdef __APPLE__
#endif

void initUI();void initCover();void initOptics();void initSea();void meterScene(float);static float opticalDT=.016f;
void initRenderer(){
 glGenTextures(14,tex);glGenVertexArrays(1,&quadVA);
 // Reuse both shared corners of each streak and splash. The full-screen
 // triangle uses DrawArrays and ignores this index buffer.
 const unsigned short rainCorners[]={0,1,2,2,1,3};
 U rainIx;glBindVertexArray(quadVA);glGenBuffers(1,&rainIx);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,rainIx);
 glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof rainCorners,rainCorners,GL_STATIC_DRAW);
 glBindVertexArray(0);
 glGenFramebuffers(1,&worldF);glGenFramebuffers(1,&reflectF);glGenFramebuffers(1,&shadowF);
 glGenRenderbuffers(1,&depth1);glGenRenderbuffers(1,&depth2);
 birdProgram=program(bird_vert,bird_frag);
 vaultProgram=program(vault_vert,vault_frag);fallProgram=program(fall_vert,fall_frag);
 precipitation=program(rain_vert,rain_frag);land=program(land_vert,land_frag);landSolid=program(land_vert,(std::string("#define SOLID\n")+land_frag).c_str());sky=program(quad_vert,sky_frag);sea=program(quad_vert,water_frag);
 post=program(quad_vert,finish_frag);ui=program(ui_vert,ui_frag);
 present=program(quad_vert,present_frag);glUniform1i(glGetUniformLocation(present,"ldrTex"),15);
 glGenTextures(1,&ldrTex);glGenFramebuffers(1,&ldrF);
 mesh();initUI();initOptics();initCover();initSea();falls::start();
 timber::prepare(tex[5]);
#ifdef __APPLE__
 malloc_zone_pressure_relief(nullptr,0); // and what the allocator kept for itself
#endif
 texture(7,glyphW,glyphH,GL_R8,GL_RED,GL_UNSIGNED_BYTE,glyphData,true);
}
static float lastX=1e5,lastZ=1e5;
void surfaceMaps(const char*dir){
 std::vector<unsigned char> pixels(1024*1024*3);
 timber::loadBark(dir);
 const char*names[]={"mossy_rock","aerial_grass_rock","rock_ground_02","forest_ground_06"};
 for(int i=0;i<8;i++){
  char file[2048];sprintf(file,"%s/%s_%s.rgb",dir,names[i/2],i==7?"nr":i%2?"nor_gl":"diff");
  auto f=fopen(file,"rb");if(!f||fread(pixels.data(),1,pixels.size(),f)!=pixels.size())fail("Surface map missing. Please keep Veyra.app intact.");
  fclose(f);glActiveTexture(GL_TEXTURE0+8);glBindTexture(GL_TEXTURE_2D_ARRAY,tex[8]);
  if(!i){
   glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,1024,1024,8,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
#ifdef VEYRA_RAKT
   // Reserve the full chain before the first slice upload. Otherwise we
   // allocate and copy all eight full-size layers again to add mip levels.
   gpu::at(GL_TEXTURE_2D_ARRAY).wantMips=true;
#endif
  }
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i,1024,1024,1,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
 }
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,8.f);glGenerateMipmap(GL_TEXTURE_2D_ARRAY);glActiveTexture(GL_TEXTURE0);
}
#include "detail.h"
void quad(U id);static float passId,waterY;
#include "photo.h"
#include "light.h"
void use(U id);
#include "sea.h"
#include "vault.h"
#include "falls.h"
#include "life.h"
#include "flora.h"
#include "uplands.h"
#include "flight.h"
static int cascadeId;
// Same indices and tessellation as the main view. Test whole terrain
// blocks conservatively in XZ, even on overhangs and when looking down.
static void shadowLand(float r){
 glBindVertexArray(landVA);
 use(overCave(player.x-r,player.z-r,player.x+r,player.z+r)?land:landSolid);
 const bool lamp=cascadeId==3;
 const float lampRadius=lamp?light::lampShadowRadius():0;
 auto cone=ViewWedge::lamp(light::beam);
 // The horizontal axis of shpos is independent of the height field.
 const float *l=light::sunDir,*box=light::box[0];
 float inv=1.f/mx(.0001f,len(l[2],l[0])),ax=l[2]*inv,az=-l[0]*inv;
 drawN.clear();drawAt.clear();
 for(const auto& q:blocks_){
  if(q.first>=shadowIndices)break;
  float s=.25f*(1<<q.level);
  float x=(fl(player.x/s)+.5f*(q.x0+q.x1))*s;
  float z=(fl(player.z/s)+.5f*(q.z0+q.z1))*s;
  // One extra cell for the land.vert rim morph, plus rounding slack.
  float halfX=(.5f*(q.x1-q.x0)+1)*s+.05f,halfZ=(.5f*(q.z1-q.z0)+1)*s+.05f;
  if(lamp){
   // Retain the extra two metres for the brow offset and shadow filter.
   float dx=mx(0,absf(x-player.x)-halfX),dz=mx(0,absf(z-player.z)-halfZ);
   if(dx*dx+dz*dz>lampRadius*lampRadius)continue;
   if(!cone.intersects(x-light::emitter[0],z-light::emitter[2],len(halfX,halfZ)))continue;
  }else if(absf(ax*x+az*z-box[0])>box[3]+absf(ax)*halfX+absf(az)*halfZ)continue;
  terrainRun(drawN,drawAt,q);
 }
 if(!drawN.empty())glMultiDrawElements(GL_TRIANGLES,drawN.data(),GL_UNSIGNED_INT,drawAt.data(),(GLsizei)drawN.size());
}

namespace timber{static void plant();}namespace raid{static void draw(int);static void dishes();static void prepare();static void hung(int);}namespace horde{static void draw(int);static void prepare();static U program_();extern float faces[];extern int facesN;void findFaces();extern float hurtNow[4],dreamNow[4],rakeNow[12];}namespace armed{namespace man{static void draw(int);static U program_();static bool casts();static bool whole=false;static float watch[3]={PI,2.6f,1.7f};}} // whole: he is watched from outside, from this angle, distance and height
void replantCover();
void uploadWorld(){
 hollows::await();flight::survey();vault::rebuild();falls::rebuild();ridgeMap();waveMap();geologyMap();surf::chart();
 glActiveTexture(GL_TEXTURE0+37);glBindTexture(GL_TEXTURE_2D,waveTex);glActiveTexture(GL_TEXTURE0);
 grow();timber::plant();lastX=1e5;clearTrunks();
 for(int i=0;i<woods;i++){auto &a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
 trunkBlocked=hitsTrunk;replantCover();flora::paint();uplands::upload();
#ifdef __APPLE__
 malloc_zone_pressure_relief(nullptr,0);
#endif
 texture(0,N,N,GL_R32F,GL_RED,GL_FLOAT,H);
 texture(1,N,N,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,atlas,true);
 texture(2,512,512,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,tile,true);
}

// The reflection is drawn on every second frame. Ripples hide the lag, and the
// water looks it up through the camera that drew it.
static float seen_[10];static bool mirrorDrawn;
static void rememberMirror(){auto&p=player;float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);float v[10]={b*e,f,-a*e,a,0,b,-b*f,e,a*f,lensNow()};rolled(v+3,v+6);memcpy(seen_,v,sizeof v);}
// In a rainstorm surface ripples already blur the reflection. Reproject
// through the stored camera for one more frame only while the lens and
// viewing direction are steady. Keep the live weapon light independent.
static bool wetNight(){
 return player.quality==1&&worn()&&easeTop<1&&!photoHold&&player.rain>.5f
        &&light::lampDay()>.95f&&lampGlow>.003f;
}
static bool mirrorDue(){
 static U cameTo=~0u;static float level_=-9;static int wide=0,tall=0;static int age=2;auto&p=player;
 float dot_=seen_[0]*sin(p.yaw)*cos(p.pitch)+seen_[1]*sin(p.pitch)-seen_[2]*cos(p.yaw)*cos(p.pitch);
 bool reuse=wetNight()&&dot_>.999f&&absf(seen_[9]-lensNow())<.002f;
 bool must=age>=(reuse?2:1)||cameTo!=cameraArrival||level_!=mirrorHeight||wide!=mw||tall!=mh||surf::view[3]>.5f||surf::mirrorFresh<.99f||(!reuse&&seen_[9]!=lensNow())||dot_<.9985f||photoHold;
 cameTo=cameraArrival;level_=mirrorHeight;wide=mw;tall=mh;age=must?0:age+1;return must;
}
static void armedUniforms(U);
void use(U id){
 auto &p=player;glUseProgram(id);
 float h=(p.hour-6)*PI/12,c=cos(h),s=sin(h);
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);
 // A diver has no use for a mirror. That pass then looks up from the
 // surface through a wide lens, and the water bends its picture.
 bool dive=surf::view[3]>.5f;
 float g=passId==1&&!dive?-1:1;
 glUniform3f(glGetUniformLocation(id,"eye"),p.x,g<0?2*mirrorHeight-eyeHeight:passId==1?mirrorHeight+.06f:eyeHeight,p.z);
 glUniform4fv(glGetUniformLocation(id,"dive"),1,surf::view);
 glUniform3f(glGetUniformLocation(id,"front"),b*e,f*g,-a*e);
 {float sd[3]={a,0,b},u_[3]={-b*f,e,a*f};rolled(sd,u_);glUniform3f(glGetUniformLocation(id,"side"),sd[0],sd[1]*g,sd[2]);glUniform3f(glGetUniformLocation(id,"up"),u_[0],u_[1]*g,u_[2]);}
 glUniform3fv(glGetUniformLocation(id,"seenFront"),1,seen_);glUniform3fv(glGetUniformLocation(id,"seenSide"),1,seen_+3);glUniform3fv(glGetUniformLocation(id,"seenUp"),1,seen_+6);glUniform1f(glGetUniformLocation(id,"seenLens"),seen_[9]);
 glUniform3f(glGetUniformLocation(id,"sun"),c,.7846f*s,.62f*s);
 glUniform4f(glGetUniformLocation(id,"viewp"),(float)width/height,passId==1&&dive?1.25f:lensNow()*(passId==1?1.14f:1.f),elapsed,passId);
 vault::uniforms(id);falls::uniforms(id);glUniform4f(glGetUniformLocation(id,"tarnAt"),LX,LZ,LRX,LRZ);armedUniforms(id);
 glUniform4f(glGetUniformLocation(id,"weather"),p.cloud,p.rain,p.wet,p.mist);
 glUniform4f(glGetUniformLocation(id,"params"),p.wind,waterY,p.quality,worn()?10.f:float(p.grade));
 glUniform4f(glGetUniformLocation(id,"other"),p.hour,1.f/rw,1.f/rh,id==sea?mirrorHeight:eyeHeight);
 glUniform1f(glGetUniformLocation(id,"surfaceBias"),passId==0&&comicWanted<=0?surfaceBias:0.f);
 light::uniforms(id,(int)passId,cascadeId);glUniform1f(glGetUniformLocation(id,"drawn"),comicWanted);
#ifdef __APPLE__
#endif
}
void quad(U id){use(id);glBindVertexArray(quadVA);glDrawArrays(GL_TRIANGLES,0,3);}
static float lastYaw=10000,lastPitch=10000;
#include "sunlight.h"
#include "timber.h"
// Sort the trees again when the view has moved. Shadow casters behind the
// camera stay, and the reflected view counts as visible.
void cullPlants(bool refresh){
 auto &p=player;timber::sunrise();
 if(refresh)timber::gatherCasters();
 // The sight can change FOV without turning. Reuse a wider list on
 // the way in, but always replenish it before revealing more at the edges.
 static float coverage=0;
 float extent=timber::horizontalExtent();
 if(!refresh&&extent<=coverage&&extent>.72f*coverage&&absf(p.yaw-lastYaw)<.085f&&absf(p.pitch-lastPitch)<.085f)return;
 coverage=extent;
 lastYaw=p.yaw;lastPitch=p.pitch;timber::gather();
}
#ifdef FIELD_TEST
// Non-blocking GPU stage timers. Results arrive a few frames late.
// 0 shadow, 1 reflection, 2 land, 3 plants, 4 sky, 5 water and rain, 6 post.
constexpr int stages=7;
static U gpuQuery[4][stages];static int gpuSlot,gpuStage=-1;static float gpuMs,stageMs[stages];
static void stage(int k){
 if(!gpuQuery[0][0])glGenQueries(4*stages,gpuQuery[0]);
 if(gpuStage>=0)glEndQuery(GL_TIME_ELAPSED);
 gpuStage=k;if(k>=0)glBeginQuery(GL_TIME_ELAPSED,gpuQuery[gpuSlot][k]);
}
static void gpuEnd(){
#ifdef VEYRA_RAKT
 gpuMs=gpu::gpuMs;return; // RAKT reports the whole frame
#endif
 stage(-1);gpuSlot=(gpuSlot+1)&3;
 // Generated names become live queries only after the slot has been used.
 static int issued=0;if(++issued<4)return;
 int ready=0;glGetQueryObjectiv(gpuQuery[gpuSlot][stages-1],GL_QUERY_RESULT_AVAILABLE,&ready);
 if(ready){
  gpuMs=0;
  for(int k=0;k<stages;k++){GLuint64 ns=0;glGetQueryObjectui64v(gpuQuery[gpuSlot][k],GL_QUERY_RESULT,&ns);stageMs[k]=ns*1e-6f;gpuMs+=stageMs[k];}
 }
}
#define STAGE(k) stage(k)
#else
#define STAGE(k)
#endif
#include "coverdraw.h"
#include "solid.h"
#ifdef __APPLE__
#endif
void initCover(){cover::init();}
void replantCover(){cover::replant();solidTop=solid::topAt;}
void objects(int pass){
 passId=pass;
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDisable(GL_BLEND);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 
 // Plants first, nearest and largest occluders leading. Their depth lets
 // the costly ground shader skip pixels hidden behind trunks and grass.
 if(!pass)STAGE(3);
 flight::draw();
#ifdef __APPLE__
#endif
 if(pass==1)glEnable(GL_CLIP_DISTANCE0);vault::draw(pass);if(pass==1)glDisable(GL_CLIP_DISTANCE0);armed::man::draw(pass);
#ifdef COUNTING
 if(!strstr(trial::off,"crowd"))
#endif
 horde::draw(pass==1?1:0);raid::draw(pass);raid::hung(pass);
#ifdef COUNTING
 if(!strstr(trial::off,"trees"))
#endif
 timber::draw(pass);
 if(pass==1)glEnable(GL_CLIP_DISTANCE0);cover::draw(pass);if(pass==1)glDisable(GL_CLIP_DISTANCE0);
 if(!pass)STAGE(2);

#ifdef COUNTING
 const char* off_=trial::off;if(strstr(off_,"land"))return;
#endif
 if(pass==1)glEnable(GL_CLIP_DISTANCE0);drawLand(pass);if(pass==1)glDisable(GL_CLIP_DISTANCE0);
 if(!pass)STAGE(4);

#ifdef COUNTING
 if(strstr(off_,"sky"))return;
#endif
 if(pass!=2){glDepthFunc(GL_LEQUAL);quad(sky);glDepthFunc(GL_LESS);}
}
// One cascade a frame: the close one every second frame, the others every
// fourth. Each keeps the box it was drawn with, so walking never shifts it.
void sunShadows(){
 passId=2;glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDisable(GL_BLEND);glEnable(GL_SCISSOR_TEST);
 // Under sustained load, stagger updates instead of drawing two sun
 // tiles on the same frame. The weapon light still tracks every frame.
 static const int turn[]={0,1,0,2},stagger[]={0,1,-1,0,2,-1};
 // In a torch-lit storm start staggering the much dimmer moonlight
 // before the GPU saturates. The close tile gets every third frame.
 bool busy=wetNight()||(pressure.shadows&&player.quality==1&&easeTop<1&&!photoHold&&worn());
 int tile=busy?stagger[light::frame%6]:turn[light::frame&3];
 for(int c=0;c<light::cascades;c++){
  if(!light::fresh&&!light::remap&&tile!=c&&!(c==0&&!busy&&armed::man::casts()))continue;
  light::fit(c);cascadeId=c;
  glViewport(c*light::sm,0,light::sm,light::sm);glScissor(c*light::sm,0,light::sm,light::sm);glClear(GL_DEPTH_BUFFER_BIT);
  vault::draw(2,light::radius[c]);timber::casters(c);cover::cast(c);
#ifdef __APPLE__
#endif
  if(c==0){armed::man::draw(2);horde::draw(2);raid::draw(2);raid::hung(2);shadowLand(100);}else if(c==1){horde::draw(3);}
 }
 if(lampGlow>.003f&&surf::view[3]<.5f){
  // The lamp moves with the head, so its square is drawn anew every frame.
  cascadeId=3;glViewport(3*light::sm,0,light::sm,light::sm);glScissor(3*light::sm,0,light::sm,light::sm);glClear(GL_DEPTH_BUFFER_BIT);
  // vault::draw culls sites at 1.7 times its box size.
  vault::draw(2,light::lampShadowRadius()/1.7f);timber::lampCasters();cover::cast(0);
#ifdef __APPLE__
#endif
  shadowLand(100);
 }
 glDisable(GL_SCISSOR_TEST);cascadeId=0;light::remap=false;
}
void drawUI();
static std::atomic<int> worldBusy{0}; // 1 while a new world is being drawn on its own thread, 2 when it is ready
static float worldSince=0;
#include "armed/armed.h"
void drawUI();
static bool worn();static void bend(float&,float&,float&);
#include "chest.h"
#include "mount.h"
void display(){
auto&p=player;
 views::Camera camera;
 struct Outside{State p;float eye;bool on;~Outside(){if(on){player.x=p.x;player.z=p.z;player.yaw=p.yaw;player.pitch=p.pitch;eyeHeight=eye;}}}outside{p,eyeHeight,((armed::man::whole&&!menu)||raid::droneOn)&&!photo&&!showMap&&!worldBusy};
 if(outside.on&&raid::droneOn){auto d=raid::drone;p.x=d[0];eyeHeight=d[1];p.z=d[2];p.yaw=d[3];p.pitch=d[4];}
 else if(outside.on){auto&w=armed::man::watch;float y=p.yaw+w[0],g=feet;p.x+=w[1]*sin(y);p.z-=w[1]*cos(y);eyeHeight=mx(g+w[2],mx(ground(p.x,p.z),waterAt(p.x,p.z))+.3f);p.yaw=y+PI;p.pitch=atan2(g+1.05f-eyeHeight,w[1]);}
 bool exterior=views::external||(outside.on&&!raid::riding)||photo;
 armed::seatFlash(exterior);
 // All passes use the same emitter, including the shadow atlas and lake.
 if(lampGlow>.003f){
  // Retain a torch on the peaceful, unarmed island walk.
  auto at=armed::on?armed::weaponLight(exterior):armed::Emitter{armed::eyeAt(),armed::toWorld({0,0,-1})};
  light::emitter[0]=at.p.x;light::emitter[1]=at.p.y;light::emitter[2]=at.p.z;
  light::beam[0]=at.axis.x;light::beam[1]=at.axis.y;light::beam[2]=at.axis.z;
 }
 // Between two worlds the last picture of the old one stays, dimmed and soft.
 if(worldBusy){
  glBindFramebuffer(GL_FRAMEBUFFER,screenF);glViewport(0,0,width,height);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
  glActiveTexture(GL_TEXTURE0+15);glBindTexture(GL_TEXTURE_2D,ldrTex);glActiveTexture(GL_TEXTURE0);glUseProgram(present);glUniform1f(glGetUniformLocation(present,"upscaled"),0);quad(present);drawUI();return;}
#ifdef __APPLE__
#endif
 // A fanless Mac can only shed about four watts. Ask for more and macOS keeps
 // lowering the clock of the graphics chip until the walk drags, so the picture
 // gives way first, by a few percent, and grows back once there is room. The
 // temporal resolve fills in what is left out. Milliseconds are a poor guide:
 // a chip with time to spare slows itself down and takes just as long. The
 // cycles a frame needs do not change with heat, so those are what is counted.
#if defined(FIELD_TEST)&&!defined(FIELD_EASE)
 static bool eases=getenv("EASE");
#else
 constexpr bool eases=true;
#endif
 static float calm=0,span=0,late=0,ownMs=0;static int shown=0;
 // easeTop also identifies a live mission for the chest camera. Bypass the
 // adaptive controller here without changing that signal or the chosen lens.
 const bool extreme=p.quality==extremeQuality;
 const bool spatial=wantSpatial&&canUpscale(p.quality,width,photoHold||photo)&&supportsSpatial();
 if(extreme){ease=1;calm=0;}
 if(!extreme&&eases&&!menu&&!showMap&&!photo&&opticalDT<.1f){
  calm+=opticalDT;span+=opticalDT;shown++;late+=opticalDT>.0190f;
#ifdef VEYRA_RAKT
  ownMs+=gpu::gpuMs;
#endif
 
  // Half the frames late is a drop to 30 that the eye sees at once: do not wait for the two seconds to be over.
  // A startup spike can take Fine below Balanced for a whole minute.
  // Reserve emergency scaling for missed deadlines or thermal pressure.
  bool fineMission=easeTop<1&&p.quality==2;
  bool balancedM1=baseM1&&easeTop<1&&p.quality==1;
  // An in-flight Metal buffer can span two display ticks even when
  // presentation is on time. Require missed deadlines for deep cuts.
  bool emergency=thermal>=2||(shown>=12&&late>.13f*shown);
  bool saturated=shown>=18&&ownMs>21.f*shown;
  float least=fineMission?(emergency?.58f:saturated?.65f:.70f):
    easeTop<1&&p.quality==0?.56f:worn()?.66f:easeTop<1&&p.quality==1?.58f:p.quality==2?.60f:p.quality==1?.68f:.78f;
  if(balancedM1&&spatial&&emergency&&!worn())least=.51f; // same 632 px emergency floor
  if(balancedM1&&!emergency)least=mx(least,.74f);
  if(ease>easeTop)ease=easeTop;
  bool overloaded=late>.5f*shown||ownMs>16.35f*shown;
  if(balancedM1&&!emergency&&late<.04f*shown)overloaded=false;
  if(span>.40f&&shown>9&&overloaded&&ownMs>14.2f*shown&&ease>least+.001f){
   ease=mx(least,ease-(balancedM1&&!emergency?.065f:.10f));
   if(calm<20)patience=mn(60,patience*1.5f);
   calm=0;span=late=ownMs=0;shown=0;
  }
  if(span>2){
#ifdef __APPLE__
   auto h=health::now();thermal=h.state;if(h.clock){frameWork=h.gpuBusy*h.gpuMHz*span/shown;
    // That is everything on the chip. Other programs are not the game's to pay for.
    ownShare=ownMs/(span*1000);
    if(ownMs>0)frameWork=mn(frameWork,ownMs/shown*h.gpuMHz*.001f);}
#endif
   float most=thermal>=2?12.5f:14.6f; // million cycles: 60 frames a second at the clock a warm chip can hold
   float share=late/shown;bool heavy=frameWork>most*1.03f,behind=share>.12f;
   if((heavy||(behind&&(frameWork<=0||frameWork>most*.8f)))&&ease>(behind?least:mx(least,.74f))+.001f){ease=mx(behind?least:mx(least,.74f),ease-(frameWork>most*1.15f||share>.4f?.07f:.035f));if(calm<20)patience=mn(60,patience*1.5f);calm=0;}
   else if(!behind&&ease<easeTop-.001f&&frameWork<most*.92f){
    // Recover a few percent at a time. Require genuine GPU headroom
    // when frame counters are unavailable, especially after a thermal drop.
    bool spare=ownMs>0&&ownMs/shown<14.6f&&thermal<2;
    float wait=fineMission&&spare?(ease<.70f?3.f:8.f):patience;
    if(balancedM1&&spare&&share<.02f)wait=ease<.74f?3.f:7.f;
    if(calm>wait){ease=mn(easeTop,ease+.035f);calm=0;}
   }
   span=late=ownMs=0;shown=0;}
 }else span=late=ownMs=0,shown=0;
 // Tape resolves about 760 points across. Drawing much more under it is
 // wasted, so the camcorder look pays for itself.
 const bool taped=p.grade==7;
 // Leave the full-resolution UI and still photography alone.
 static DisplayBudget budget;
#ifdef VEYRA_RAKT
 budget.observe(gpu::presentedAt.load(),gpu::gpuMs,eases&&ease<=.68f&&easeTop<1&&p.quality==1&&worn()&&
                !photoHold&&!photo&&!menu&&!showMap&&!worldBusy);
#endif
 bool lean=baseM1&&easeTop<1&&!photoHold&&p.quality==1;
 // When the ordinary controller has bottomed out, reuse the M1 scene
 // scale only after the compact resolve has also missed deadlines.
 bool relief=budget.level>0;
 bool smallWorld=lean||(relief&&budget.level==2);
 float scale=mn(1.f,(smallWorld&&!spatial?.88f:1.f)*(taped?.80f:1.f)*ease*(p.quality==0?1020.f:p.quality==1?1240.f:1480.f)*(worn()?1.10f*cam::dial[cam::Detail]:1.f)*(comicWanted>0?.80f:1.f)/width); // flat paint needs fewer pixels
 // Limit allocation on large Retina displays by area, keeping the aspect ratio.
 if(extreme)scale=extremeScale(width,height);
 if(photoHold)scale=1; // a still is drawn at the window's own resolution
 int w=mx(4,width*scale),h=mx(4,height*scale);
 // A 1536 square shadow tile still costs full price at 719 scene pixels.
 // Reduce only the mission's shadow atlas under sustained GPU pressure.
 int shadowSize=p.quality>=2?2048:p.quality==1?1536:1024;
 if(easeTop<1&&!photoHold&&p.quality==1)shadowSize=ease<=.68f?1024:ease<=.78f?1280:1536;
 // Spend the Fine budget on the scene. A full 4 x 2048 atlas and
 // native gun layer used to push the terrain below Balanced's resolution.
 if(easeTop<1&&!photoHold&&p.quality==2)shadowSize=ease<=.71f?1024:ease<=.79f?1280:1536;
 if(lean)shadowSize=mn(shadowSize,1024);
 if(!extreme&&pressure.shadows&&!photoHold&&easeTop<1){
  int cap=p.quality?1280:768;
  if(shadowSize>cap)shadowSize=cap;
 }
 // Resolution changes never invalidate a shadow tile of the same size.
 if(sw!=shadowSize){
  sw=light::sm=shadowSize;
  frame(shadowF,6,sw*4,sw,0);light::remap=true;
  glActiveTexture(GL_TEXTURE0);
 }
 float os=extreme?scale:mn(1.f,(photoHold?2880.f:p.quality==0||lean?1440.f:p.quality==1?(worn()?1940.f*mn(1.15f,cam::dial[cam::Detail]):1840.f):easeTop<1?(ease<=.71f?1740.f:1940.f):2560.f)*(photoHold?1:.4f+.6f*ease)/width) /* present.frag takes it to the window's own pixels */;
 // A stable resolve size keeps history and MetalFX alive when scene detail changes.
 // In a prolonged fight the post chain can dominate even after the scene
 // shrinks. Keep two stable input sizes with hysteresis to avoid churn.
 static bool compact=false;
 if(!spatial||!lean||ease>=.80f)compact=false;
 else if(ease<.68f)compact=true;
 if(spatial)os=float(compact?1216:spatialWidth(p.quality))/width;
 if(relief)os=mn(os,1216.f/width);
 int outW=mx(w,int(width*os)),outH=outW==w?h:int(height*os);
 int mirrorW=p.quality==0?w/4:mn(w/2,extreme?1280:720),mirrorH=mx(1,mirrorW*h/w);
 bool sceneChanged=rw!=w||rh!=h,resolveChanged=ow!=outW||oh!=outH;
 if(sceneChanged){
  rw=w;rh=h;frame(worldF,4,rw,rh,depth1);
  lastX=1e5;
 }
 if(mw!=mirrorW||mh!=mirrorH){
  mw=mirrorW;mh=mirrorH;frame(reflectF,3,mw,mh,depth2);
  glActiveTexture(GL_TEXTURE0);
 }
 if(sceneChanged||resolveChanged){
  ow=outW;oh=outH;surfaceBias=surfaceMipBias(rw,ow);
  light::resize(tex[4],worldF,sceneChanged,resolveChanged);
 }
 if(resolveChanged){
  glActiveTexture(GL_TEXTURE0+15);glBindTexture(GL_TEXTURE_2D,ldrTex);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,ow,oh,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
  glBindFramebuffer(GL_FRAMEBUFFER,ldrF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ldrTex,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the display target.");
  glActiveTexture(GL_TEXTURE0);
 }
 mirrorHeight=waterY=basin(p.x,p.z)<2.96f?LH:0;
 bool moved=len(p.x-lastX,p.z-lastZ)>timber::resortDistance;
 float rest=eyeHeight;eyeHeight+=surf::ride(opticalDT);
#ifdef __APPLE__
#endif
 if(moved){
  lastX=p.x;lastZ=p.z;
 }
 static U lastArrival;
 if(lastArrival!=cameraArrival){light::fresh=true;lastArrival=cameraArrival;}
 horde::prepare();raid::prepare();cullPlants(moved);cover::update();light::nextFrame();vault::underRock=1-sm(.01f,.45f,hollows::daylight(p.x,eyeHeight,p.z));vault::findSun(moved);
 glActiveTexture(GL_TEXTURE0+15);glBindTexture(GL_TEXTURE_2D,ridgeTex);
 STAGE(0);
 {
  glBindFramebuffer(GL_FRAMEBUFFER,shadowF);
  glActiveTexture(GL_TEXTURE0+6);glBindTexture(GL_TEXTURE_2D,0);
#ifdef COUNTING
  if(!strstr(trial::off,"shadow"))
#endif
  sunShadows();
  glActiveTexture(GL_TEXTURE0+6);glBindTexture(GL_TEXTURE_2D,tex[6]);
 }
 STAGE(1);
 // No water in sight, no reflection to draw. It returns with the first
 // visible drop and fades in over a few frames.
 bool mirror=surf::wantMirror()&&mirrorDue();if(mirror)rememberMirror();
 if(mirror){glBindFramebuffer(GL_FRAMEBUFFER,reflectF);glViewport(0,0,mw,mh);objects(1);}
 glBindFramebuffer(GL_FRAMEBUFFER,light::rawF);glViewport(0,0,rw,rh);{const GLuint none[4]={0,0,0,0};glClearBufferuiv(GL_COLOR,1,none);}
 glActiveTexture(GL_TEXTURE0+3);glBindTexture(GL_TEXTURE_2D,tex[3]);if(mirror)glGenerateMipmap(GL_TEXTURE_2D);
 objects(0);
 STAGE(5);

#ifdef COUNTING
 if(!strstr(trial::off,"contacts"))
#endif
 {light::shadeContacts();}
 falls::begin();
 glBindFramebuffer(GL_FRAMEBUFFER,worldF);glViewport(0,0,rw,rh);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);passId=0;
 falls::water();

#ifdef COUNTING
 if(!strstr(trial::off,"sea"))
#endif
 surf::draw(opticalDT);

#ifdef COUNTING
 if(!strstr(trial::off,"falls"))
#endif
 {falls::spray();life::draw();falls::haze();}
 raid::dishes();

 if(p.rain>.013f&&surf::view[3]<.5f){
  glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
  glDepthMask(GL_FALSE);use(precipitation);glBindVertexArray(quadVA);
  glDrawElementsInstanced(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,0,p.quality==0?4900:p.quality==1?9500:13900);
  glDepthMask(GL_TRUE);glDisable(GL_BLEND);
 }
 STAGE(6);
 glDisable(GL_DEPTH_TEST);
 glActiveTexture(GL_TEXTURE0+4);glBindTexture(GL_TEXTURE_2D,tex[4]);glGenerateMipmap(GL_TEXTURE_2D);

#ifdef COUNTING
 if(!strstr(trial::off,"meter"))
#endif
 {meterScene(opticalDT);}

#ifdef COUNTING
 if(!strstr(trial::off,"post"))
#endif
 light::temporal();
 int developed=optic::blur(ow,oh,light::jx,light::jy);armed::draw();
 // Develop at render resolution, then upscale to the window.
 {
  float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);
  float now[9]={b*e,f,-a*e,a,0,b,-b*f,e,a*f};rolled(now+3,now+6);
  // A cut, a teleport or a menu leaves no trail.
  bool cut=prevCam[0]*now[0]+prevCam[1]*now[1]+prevCam[2]*now[2]<.9f||menu||showMap;
  const float* was=cut?now:prevCam;
  glBindFramebuffer(GL_FRAMEBUFFER,ldrF);glViewport(0,0,ow,oh);
  glUseProgram(post);glUniform1i(glGetUniformLocation(post,"resolvedTex"),developed);glUniform1f(glGetUniformLocation(post,"compensation"),photoEV);glUniform4fv(glGetUniformLocation(post,"hurt"),1,horde::hurtNow);glUniform1i(glGetUniformLocation(post,"armTex"),armed::unitLayer);glUniform1f(glGetUniformLocation(post,"armOn"),armed::layered());
  glUniform3f(glGetUniformLocation(post,"prevFront"),was[0],was[1],was[2]);
  glUniform3f(glGetUniformLocation(post,"prevSide"),was[3],was[4],was[5]);
  glUniform3f(glGetUniformLocation(post,"prevUp"),was[6],was[7],was[8]);
  glUniform1f(glGetUniformLocation(post,"shutter"),horde::dreamNow[3]<=0?0.f:p.grade==8?.38f:(worn()?cam::open(opticalDT):easeTop<1?.20f:.5f));
  glUniform4fv(glGetUniformLocation(post,"rake"),3,horde::rakeNow);{const float*d=horde::dreamNow;glUniform4f(glGetUniformLocation(post,"dream"),d[0],d[1],d[2],fmodf(elapsed,600));}
  horde::findFaces();glUniform1i(glGetUniformLocation(post,"facesN"),horde::facesN);if(horde::facesN)glUniform4fv(glGetUniformLocation(post,"faces[0]"),horde::facesN,horde::faces);
  if(worn()||views::active())cam::carry(opticalDT);cam::lens(post,cut);glUniform1f(glGetUniformLocation(post,"comic"),comicWanted);
  float archive[4];archiveSettings(archive);glUniform4fv(glGetUniformLocation(post,"archive"),1,archive);
  quad(post);
  memcpy(prevCam,now,sizeof now);
 }
 glBindFramebuffer(GL_FRAMEBUFFER,screenF);glViewport(0,0,width,height);
 U picture=ldrTex;
#ifdef VEYRA_RAKT
 if(spatial)picture=gpu::spatial(ldrTex,width,height);
#endif
 usedSpatial=picture!=ldrTex;
 glActiveTexture(GL_TEXTURE0+15);glBindTexture(GL_TEXTURE_2D,picture);glActiveTexture(GL_TEXTURE0);

 glUseProgram(present);glUniform1f(glGetUniformLocation(present,"upscaled"),usedSpatial);glUniform1f(glGetUniformLocation(present,"denoise"),denoise&&comicWanted<=0?1.f:0.f);glUniform4f(glGetUniformLocation(present,"fuzz"),worn()?mn(1.f,cam::fuzz*cam::dial[cam::Signal]):0.f,comicWanted>0?0.f:cam::dial[cam::Squeeze],comicWanted>0?0.f:cam::dial[cam::Grain],cam::dial[cam::Sharp]);
 quad(present);
#ifdef __APPLE__
#endif
 eyeHeight=rest;armed::man::after();camera.restore();
#ifdef __APPLE__
#endif

#ifdef COUNTING
 if(!strstr(trial::off,"ui"))
#endif
 {drawUI();}
#ifdef FIELD_TEST
 gpuEnd();
#endif
}
#include "optics.h"
