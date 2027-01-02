#pragma once
// The game's drawing calls, recorded for RAKT.
//
// The renderer in src/ was written against about sixty OpenGL functions. This
// header gives those names a Metal meaning: it keeps the same bindings, turns
// every draw into a few words, and hands the finished list to RAKT once a
// frame. veyra/stage.blood encodes and submits it. No OpenGL is linked.
//
// Row 0 of every texture is the bottom of the picture, as before, so shaders
// and pixel addresses need no change. The picture is turned once, on its way
// to the window.
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#import <QuartzCore/QuartzCore.h>
#import <OpenGL/gl3.h> // names of constants and types only
#include <objc/runtime.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#include "../build/veyra.h" // written by blood build
void fail(const char*);
namespace gpu{
typedef unsigned U;typedef uint64_t W;
struct Field{const char*name;int at,base,comp,count,size;};
struct Slot{const char*name;int kind;};
struct Stage{uint64_t key;const char*name;int size,fields,slots;unsigned attr,outs;bool clips,kills;const Field*f;const Slot*t;};
}
#include "../build/programs.h"
namespace gpu{
// ---- What RAKT owns ---------------------------------------------------
// 0 device, 1 queue, 2 layer, 3 view, 4 width, 5 height, 6 present pipeline,
// 7..9 commands in flight, 10 GPU time of the last finished frame in ns,
// 11 time spent waiting for the window in ns.
static uint64_t state[18];
static id<MTLDevice> device;static id<MTLLibrary> library;
constexpr int flights=3;           // upload slots; two frames may be in flight
static uint64_t serial=flights;    // number of the frame being recorded
static std::vector<W> ops;
static NSMutableArray* keep=nil;   // objects this frame's list points at
static inline W ptr(id o){return (W)(__bridge void*)o;}
static void op(int code,std::initializer_list<W> a={}){ops.push_back(W(code)|W(a.size())<<8);ops.insert(ops.end(),a);}
static W bits(double d){W w;memcpy(&w,&d,8);return w;}
enum{Pass=1,EndPass,Pipe,Depth,View,Scissor,VBuf,FBuf,VTex,FTex,VSam,FSam,Draw,DrawIx,BlendC,Mips,CopyT,CopyB,ReadT,Visible,Spatial};
// ---- Upload space -----------------------------------------------------
struct Chunk{id<MTLBuffer> b=nil;size_t used=0,size=0;unsigned idle=0;};
static std::vector<Chunk> space[flights];
// The initial ASTC, terrain and weapon uploads can fill dozens of pages.
// Keep the ordinary frame working set warm, then drop cold pages only
// after their flight slot retires. Large single-use uploads never stay.
static void recycleUploads(std::vector<Chunk>&pages){
 size_t n=0;
 for(auto&c:pages){
  if(c.size>(4u<<20))continue;
  if(c.used)c.idle=0;
  else if(n>=2&&++c.idle>=8)continue;
  c.used=0;
  if(&pages[n]!=&c)pages[n]=c;
  n++;
 }
 pages.resize(n);
}
static size_t carve(size_t n,__strong id<MTLBuffer>&out){
 auto&s=space[serial%flights];n=(n+255)&~size_t(255);
 for(auto&c:s)if(c.used+n<=c.size){size_t at=c.used;c.used+=n;out=c.b;return at;}
 size_t size=n>(4u<<20)?n:(4u<<20);s.push_back({[device newBufferWithLength:size options:MTLResourceStorageModeShared],n,size});out=s.back().b;return 0;
}
// ---- Objects ----------------------------------------------------------
struct Tex{
 id<MTLTexture> t;GLenum target=0;MTLPixelFormat f=MTLPixelFormatInvalid;int w=0,h=0,d=1,texel=0;
 GLenum mn=GL_NEAREST_MIPMAP_LINEAR,mg=GL_LINEAR,ws=GL_REPEAT,wt=GL_REPEAT,wr=GL_REPEAT;float aniso=1;
 int levels=1;bool wantMips=false,mipsDue=false;id<MTLSamplerState> s;
 std::vector<std::vector<unsigned char>> raw; // levels waiting for their first use
};
// RAKT leaves at most one frame running when a submission returns.
static bool finished(uint64_t s){return s+2<=serial||(!state[7]&&s<serial);}
struct Buf{struct One{id<MTLBuffer> b;size_t cap;uint64_t last;};std::vector<One> all;int now=-1;};
struct Attr{bool on=false;U buf=0;int size=0,stride=0,div=0;GLenum type=0;bool norm=false,whole=false;size_t at=0;};
struct Array_{Attr a[16];U ebo=0;};
struct Frame{U color[2]={0,0};int colorKind=0;U depth=0;bool depthIsBuffer=false;bool draws=true;bool two=false;
 int smooth=1;id<MTLTexture> fine,fineD;}; // smooth: samples a pixel, kept on the chip and averaged when the pass ends, so all of it must be drawn in one pass
struct Shade{GLenum type;const Stage*s=nullptr;};
struct Loc{int v=-1,f=-1,vt=-1,ft=-1;const Field*field=nullptr;};
struct Prog{const Stage*v=nullptr,*f=nullptr;id<MTLFunction> vf,vc,ff;std::vector<unsigned char> vb,fb;std::vector<int> vu,fu;
 std::vector<Loc> loc;std::unordered_map<std::string,int> known;uint64_t stamp=1;uint64_t lastKey=0;id<MTLRenderPipelineState> lastPipe;};
static std::vector<Tex> texs(1),rbs(1);static std::vector<Buf> bufs(1);static std::vector<Array_> vaos(1);
static std::vector<Frame> fbs(1);static std::vector<Shade> shaders(1);static std::vector<Prog*> progs(1);
static U unit=0,bound[96][3],arrayB=0,vaoB=0,drawF=0,readF=0,renderB=0,progB=0;
static bool blend=false,depthTest=false,scissorOn=false,clipOn=false,depthMask=true;
static GLenum depthFunc=GL_LESS,bs[4]={GL_ONE,GL_ZERO,GL_ONE,GL_ZERO};
static int vp[4],sc[4];static float clearC[4],blendC[4];
static U screenT=0;static int screenW=0,screenH=0;
static GLenum lastError=0;
static void wrong(const char*m){static int told;if(told++<12)fprintf(stderr,"gpu: %s\n",m);lastError=GL_INVALID_OPERATION;}
static int kindOf(GLenum t){return t==GL_TEXTURE_2D?0:t==GL_TEXTURE_2D_ARRAY?1:2;}
static Tex&at(GLenum target){return texs[bound[unit][kindOf(target)]];}
template<class T>static void gen(std::vector<T>&v,GLsizei n,GLuint*o){for(int i=0;i<n;i++){o[i]=(U)v.size();v.emplace_back();}}
// ---- Passes -----------------------------------------------------------
static bool open_=false;static U openF=0;static bool dueColor=false,dueDepth=false,dueNotes=false;static bool shared_=false;
// What the open encoder already has.
static struct{W pipe,depth,vb[12],vo[12],fb,fo,vt[16],ft[16],vs[16],fs[16],vis;int vp[4],sc[4];uint64_t prog,stampV;float bc[4];}has;
static id<MTLBuffer> seenB;static W visNow=0;
static void upload(Tex&);
static void endPass();
// Close the encoder. Clears still waiting for their first draw keep waiting.
static void shut(){if(open_){op(EndPass);open_=false;}}
static Tex&colorOf(const Frame&f,int i){return texs[f.color[i]];}
static Frame&target(U f){
 if(!f){ // the window's own picture
  extern int windowW,windowH;if(!screenT){GLuint t;gen(texs,1,&t);screenT=t;}
  Tex&s=texs[screenT];if(s.w!=windowW||s.h!=windowH){if(s.t)[keep addObject:s.t];s=Tex();s.target=GL_TEXTURE_2D;s.f=MTLPixelFormatRGBA8Unorm;s.texel=4;s.w=windowW;s.h=windowH;s.mn=GL_LINEAR;}
  fbs[0].color[0]=screenT;}
 return fbs[f];
}
int windowW=16,windowH=16;
#ifdef FIELD_TEST
// Test builds only: the GPU's own clock at both ends of every pass.
static id<MTLCounterSampleBuffer> clockB;static int clockN=0;static std::vector<U> clockF;static std::unordered_map<U,std::vector<float>> passMs;
static void clockPass(MTLRenderPassDescriptor*p){
 static bool want=getenv("PASSES");if(!want)return;
 if(!clockB){for(id<MTLCounterSet> c in device.counterSets)if([c.name isEqualToString:MTLCommonCounterSetTimestamp]){auto d=[MTLCounterSampleBufferDescriptor new];d.counterSet=c;d.storageMode=MTLStorageModeShared;d.sampleCount=512;clockB=[device newCounterSampleBufferWithDescriptor:d error:nil];}if(!clockB){want=false;return;}}
 if(clockN>=128)return;auto a=p.sampleBufferAttachments[0];a.sampleBuffer=clockB;a.startOfVertexSampleIndex=4*clockN;a.endOfVertexSampleIndex=4*clockN+1;a.startOfFragmentSampleIndex=4*clockN+2;a.endOfFragmentSampleIndex=4*clockN+3;clockF.push_back(drawF);clockN++;
}
static void clockRead(){ // after a finished frame
 if(!clockN)return;NSData*d=[clockB resolveCounterRange:NSMakeRange(0,4*clockN)];auto t=(const uint64_t*)d.bytes;
 for(int i=0;i<clockN;i++){passMs[clockF[i]*2].push_back((t[4*i+1]-t[4*i])*1e-6f);passMs[clockF[i]*2+1].push_back((t[4*i+3]-t[4*i+2])*1e-6f);}
 clockN=0;clockF.clear();
}
static void clockTell(int frames){
 std::vector<std::pair<float,std::string>> r;for(auto&k:passMs){float s=0;for(float v:k.second)if(v<100)s+=v;Frame&f=fbs[k.first/2];Tex&t=f.color[0]&&f.draws?texs[f.color[0]]:texs[f.depth];char b[90];snprintf(b,sizeof b,"  %6.2f ms  target %2u %4dx%-4d %s x%.1f",s/frames,k.first/2,t.w,t.h,k.first&1?"pixels  ":"vertices",float(k.second.size())/frames);r.push_back({s,b});}
 std::sort(r.rbegin(),r.rend());for(size_t i=0;i<r.size()&&i<30;i++)puts(r[i].second.c_str());passMs.clear();
}
#endif
static bool paintsAll=false; // the draw that opens this pass covers every pixel
static void beginPass(){
 if(open_&&openF==drawF)return;shut();
 Frame&f=target(drawF);auto p=[MTLRenderPassDescriptor renderPassDescriptor];
 int n=f.draws?(f.two?2:1):0;
 for(int i=0;i<n;i++){Tex&t=colorOf(f,i);upload(t);auto a=p.colorAttachments[i];a.texture=t.t;
  bool clear=i?dueNotes||dueColor:dueColor;a.loadAction=clear?MTLLoadActionClear:paintsAll?MTLLoadActionDontCare:MTLLoadActionLoad;a.storeAction=MTLStoreActionStore;
  a.clearColor=i?MTLClearColorMake(0,0,0,0):MTLClearColorMake(clearC[0],clearC[1],clearC[2],clearC[3]);}
 if(f.depth){Tex&d=f.depthIsBuffer?rbs[f.depth]:texs[f.depth];upload(d);auto a=p.depthAttachment;a.texture=d.t;a.loadAction=dueDepth?MTLLoadActionClear:MTLLoadActionLoad;a.clearDepth=1;
  a.storeAction=MTLStoreActionStore;}
 if(f.smooth>1){Tex&t=colorOf(f,0);if(!dueColor||!dueDepth||!f.depth)fail("A smoothed target is drawn in one go, from a clear.");
  if(!f.fine||(int)f.fine.width!=t.w||(int)f.fine.height!=t.h){if(f.fine){[keep addObject:f.fine];[keep addObject:f.fineD];}auto make=[&](MTLPixelFormat k){auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:k width:t.w height:t.h mipmapped:NO];d.textureType=MTLTextureType2DMultisample;d.sampleCount=f.smooth;d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeMemoryless;return [device newTextureWithDescriptor:d];};f.fine=make(t.f);f.fineD=make(MTLPixelFormatDepth32Float);if(!f.fine||!f.fineD)fail("No room for the smoothed target.");}
  auto a=p.colorAttachments[0];a.resolveTexture=a.texture;a.texture=f.fine;a.storeAction=MTLStoreActionMultisampleResolve;auto b=p.depthAttachment;b.texture=f.fineD;b.storeAction=MTLStoreActionDontCare;}
 if(visNow)p.visibilityResultBuffer=seenB;
#ifdef FIELD_TEST
 clockPass(p);
#endif
 dueColor=dueDepth=dueNotes=false;
 [keep addObject:p];op(Pass,{ptr(p)});open_=true;openF=drawF;memset(&has,0,sizeof has);has.vp[2]=has.sc[2]=-1;has.bc[0]=-1;
}
static void endPass(){
 if(!open_&&(dueColor||dueDepth||dueNotes)){beginPass();}
 shut();
}
// ---- Textures ---------------------------------------------------------
static int full(const Tex&t){int n=1,m=t.w>t.h?t.w:t.h;if(t.target==GL_TEXTURE_3D&&t.d>m)m=t.d;while(m>1){m>>=1;n++;}return n;}
static bool mipped(GLenum m){return m!=GL_NEAREST&&m!=GL_LINEAR;}
static id<MTLTexture> make(Tex&t,int levels){
 auto d=[MTLTextureDescriptor new];d.textureType=t.target==GL_TEXTURE_2D_ARRAY?MTLTextureType2DArray:t.target==GL_TEXTURE_3D?MTLTextureType3D:MTLTextureType2D;
 d.pixelFormat=t.f;d.width=t.w;d.height=t.h;if(t.target==GL_TEXTURE_2D_ARRAY)d.arrayLength=t.d;else if(t.target==GL_TEXTURE_3D)d.depth=t.d;
 d.mipmapLevelCount=levels;d.storageMode=MTLStorageModePrivate;bool drawn=t.target==GL_TEXTURE_2D&&(t.raw.empty()||t.w==1);d.usage=MTLTextureUsageShaderRead|(drawn?MTLTextureUsageRenderTarget:0); // pictures that arrive with pixels are only read
#ifdef FIELD_TEST
 static int plain_=getenv("PLAIN")?atoi(getenv("PLAIN")):1;if(plain_==2||(plain_&&!drawn))d.allowGPUOptimizedContents=NO;
#else
 if(!drawn)d.allowGPUOptimizedContents=NO;
#endif
 auto r=[device newTextureWithDescriptor:d];if(!r)fail("Not enough graphics memory.");return r;
}
static void put(Tex&t,int level,int x,int y,int z,int w,int h,int d,const void*data){@autoreleasepool{
 shut();id<MTLBuffer> b;size_t row=size_t(w)*t.texel,n=row*h*d,o=carve(n,b);memcpy((char*)b.contents+o,data,n);
 bool arr=t.target==GL_TEXTURE_2D_ARRAY;
 for(int k=0;k<(arr?d:1);k++)op(CopyB,{ptr(b),o+k*row*h,row,row*h,W(w),W(h),W(arr?1:d),ptr(t.t),W(arr?z+k:0),W(level),W(x),W(y),W(arr?0:z)});
}}
// Give a texture its memory, its pending pixels and its smaller levels.
static void upload(Tex&t){@autoreleasepool{
 if(!t.w)return;
 if(!t.t){t.levels=t.wantMips?full(t):t.raw.size()>1?(int)t.raw.size():1;t.t=make(t,t.levels);}
 else if(t.wantMips&&t.levels==1&&full(t)>1){auto old=t.t;[keep addObject:old];t.levels=full(t);t.t=make(t,t.levels);shut();op(CopyT,{ptr(old),ptr(t.t),W(t.w),W(t.h),W(t.target==GL_TEXTURE_2D_ARRAY?t.d:1),W(t.target==GL_TEXTURE_3D?t.d:1)});}
 for(size_t l=0;l<t.raw.size();l++)if(!t.raw[l].empty()&&(int)l<t.levels){auto s=[&](int v){int r=v>>l;return r?r:1;};put(t,(int)l,0,0,0,s(t.w),s(t.h),t.target==GL_TEXTURE_3D?s(t.d):t.d,t.raw[l].data());}
 t.raw.clear();t.raw.shrink_to_fit();
 if(t.mipsDue){t.mipsDue=false;if(t.levels>1){shut();op(Mips,{ptr(t.t)});}}
}}
#include "spatial.h"
struct Kind{MTLPixelFormat f;int texel;};
static Kind kind(int internal){switch(internal){
 case GL_R8:return{MTLPixelFormatR8Unorm,1};case GL_R32F:return{MTLPixelFormatR32Float,4};case GL_RGBA16F:return{MTLPixelFormatRGBA16Float,8};
 case GL_RGBA32F:return{MTLPixelFormatRGBA32Float,16};case GL_RGBA16UI:return{MTLPixelFormatRGBA16Uint,8};
 case GL_DEPTH_COMPONENT24:return{MTLPixelFormatDepth32Float,4};case GL_RGBA8:case GL_RGB8:case 0x83F3:return{MTLPixelFormatRGBA8Unorm,4};}
 fail("Unknown texture format.");return{};}
static std::vector<unsigned char> pixels(const Tex&t,GLenum fmt,GLenum type,const void*src,size_t n,bool opaque){
 std::vector<unsigned char> o(n*t.texel);auto a=(const unsigned char*)src;
 if(t.f==MTLPixelFormatRGBA16Float&&type==GL_FLOAT){auto f=(const float*)src;auto h=(__fp16*)o.data();for(size_t i=0;i<n*4;i++)h[i]=f[i];}
 else if(t.f==MTLPixelFormatRGBA8Unorm&&fmt==GL_RGB)for(size_t i=0;i<n;i++){o[4*i]=a[3*i];o[4*i+1]=a[3*i+1];o[4*i+2]=a[3*i+2];o[4*i+3]=255;}
 else{memcpy(o.data(),src,o.size());if(opaque&&t.f==MTLPixelFormatRGBA8Unorm)for(size_t i=0;i<n;i++)o[4*i+3]=255;}
 return o;
}
static void image(GLenum target,int level,int internal,int w,int h,int d,GLenum fmt,GLenum type,const void*data){@autoreleasepool{
 Tex&t=at(target);auto k=kind(internal);
 if(!level){if(t.t)[keep addObject:t.t];t.t=nil;t.target=target;t.f=k.f;t.texel=k.texel;t.w=w;t.h=h;t.d=d;t.levels=1;t.mipsDue=false;t.wantMips=false;t.raw.clear();}
 if(data){if((int)t.raw.size()<=level)t.raw.resize(level+1);t.raw[level]=pixels(t,fmt,type,data,size_t(w)*h*d,internal==GL_RGB8);}
}}
static void part(GLenum target,int level,int x,int y,int z,int w,int h,int d,GLenum fmt,GLenum type,const void*data){@autoreleasepool{
 Tex&t=at(target);bool rgb=fmt==GL_RGB;upload(t);
 // Matching float rows already have Metal's layout. put copies into the
 // frame's own staging buffer before this call returns.
 if(t.f==MTLPixelFormatRGBA32Float&&fmt==GL_RGBA&&type==GL_FLOAT){
  put(t,level,x,y,z,w,h,d,data);return;
 }
 auto p=pixels(t,fmt,type,data,size_t(w)*h*d,rgb);put(t,level,x,y,z,w,h,d,p.data());
}}
// A picture that stays packed on the chip, sixteen bytes for four by four points, with all its smaller sizes.
static bool packed(GLenum target,int w,int h,int levels,const unsigned char*data,size_t n){@autoreleasepool{
 Tex&t=at(target);if(t.t)[keep addObject:t.t];t.t=nil;t.target=target;t.f=MTLPixelFormatASTC_4x4_LDR;t.texel=0;t.w=w;t.h=h;t.d=1;t.wantMips=t.mipsDue=false;t.levels=levels;t.raw={std::vector<unsigned char>(1,0)};t.t=make(t,levels);t.raw.clear();size_t o=0;shut();
 for(int l=0;l<levels;l++){int a=w>>l?w>>l:1,b=h>>l?h>>l:1;size_t row=size_t((a+3)/4)*16,all=row*((b+3)/4);if(o+all>n)return false;id<MTLBuffer> u;size_t at_=carve(all,u);memcpy((char*)u.contents+at_,data+o,all);op(CopyB,{ptr(u),at_,row,all,W(a),W(b),W(1),ptr(t.t),W(0),W(l),W(0),W(0),W(0)});o+=all;}
 return true;}}
static id<MTLSamplerState> sampler(Tex&t){
 if(t.s)return t.s;static std::unordered_map<uint64_t,id<MTLSamplerState>> all;
 uint64_t k=t.mn&0xff|uint64_t(t.mg&0xff)<<8|uint64_t(t.ws)<<16|uint64_t(t.wt)<<32|uint64_t(t.wr&0xff)<<48|uint64_t(t.aniso)<<56;
 auto&s=all[k];if(!s){auto d=[MTLSamplerDescriptor new];auto w=[](GLenum m){return m==GL_REPEAT?MTLSamplerAddressModeRepeat:MTLSamplerAddressModeClampToEdge;};
  d.sAddressMode=w(t.ws);d.tAddressMode=w(t.wt);d.rAddressMode=w(t.wr);d.magFilter=t.mg==GL_NEAREST?MTLSamplerMinMagFilterNearest:MTLSamplerMinMagFilterLinear;
  d.minFilter=t.mn==GL_NEAREST||t.mn==GL_NEAREST_MIPMAP_NEAREST||t.mn==GL_NEAREST_MIPMAP_LINEAR?MTLSamplerMinMagFilterNearest:MTLSamplerMinMagFilterLinear;
  d.mipFilter=!mipped(t.mn)?MTLSamplerMipFilterNotMipmapped:t.mn==GL_LINEAR_MIPMAP_LINEAR||t.mn==GL_NEAREST_MIPMAP_LINEAR?MTLSamplerMipFilterLinear:MTLSamplerMipFilterNearest;
  d.maxAnisotropy=t.aniso;s=[device newSamplerStateWithDescriptor:d];}
 return t.s=s;
}
// ---- Pipelines --------------------------------------------------------
static MTLVertexFormat vertexFormat(const Attr&a){
 if(a.type==GL_FLOAT){static const MTLVertexFormat f[]={MTLVertexFormatFloat,MTLVertexFormatFloat2,MTLVertexFormatFloat3,MTLVertexFormatFloat4};return f[a.size-1];}
 if(a.size==4){if(a.type==GL_SHORT)return a.norm?MTLVertexFormatShort4Normalized:MTLVertexFormatShort4;if(a.type==GL_BYTE)return a.norm?MTLVertexFormatChar4Normalized:MTLVertexFormatChar4;if(a.type==GL_UNSIGNED_BYTE)return a.norm?MTLVertexFormatUChar4Normalized:MTLVertexFormatUChar4;}
 fail("Unknown vertex format.");return MTLVertexFormatInvalid;
}
static MTLBlendFactor factor(GLenum f){switch(f){case GL_ZERO:return MTLBlendFactorZero;case GL_ONE:return MTLBlendFactorOne;case GL_SRC_ALPHA:return MTLBlendFactorSourceAlpha;
 case GL_ONE_MINUS_SRC_ALPHA:return MTLBlendFactorOneMinusSourceAlpha;case GL_CONSTANT_ALPHA:return MTLBlendFactorBlendAlpha;case GL_ONE_MINUS_CONSTANT_ALPHA:return MTLBlendFactorOneMinusBlendAlpha;}fail("Unknown blend factor.");return MTLBlendFactorOne;}
struct Feed{int n;struct{U buf;int stride,div;size_t base;}b[8];int from[16];}; // vertex buffers one draw reads
#ifdef FIELD_TEST
// Test builds only: other versions of the shaders (METAL2=a:b:c), drawn in turns
// within one run, so that a warm machine slows all of them alike.
static std::vector<id<MTLLibrary>> others;static std::vector<std::string> otherNames;static int variant=0;
static id<MTLFunction> swap(id<MTLFunction> f,bool clip){
 if(!variant||!f)return f;auto c=[MTLFunctionConstantValues new];[c setConstantValue:&clip type:MTLDataTypeBool atIndex:0];NSError*e=nil;auto r=[others[variant-1] newFunctionWithName:f.name constantValues:c error:&e];return r?r:f;
}
#endif
static id<MTLBuffer> none_;static int built=0;static double buildMs=0;
static id<MTLRenderPipelineState> pipeline(Prog&p,const Array_&va,Feed&feed){
 feed.n=0;uint64_t key=1469598103934665603ull;auto mix_=[&](uint64_t v){key=(key^v)*1099511628211ull;key^=key>>29;};
 for(int i=0;i<16;i++)if(p.v->attr>>i&1){auto&a=va.a[i];feed.from[i]=-1;if(!a.on){mix_(99);continue;}
  int k=0;for(;k<feed.n;k++){auto&b=feed.b[k];if(b.buf==a.buf&&b.stride==a.stride&&b.div==a.div)break;}
  if(k==feed.n){feed.b[feed.n++]={a.buf,a.stride,a.div,a.at};}else if(a.at<feed.b[k].base)feed.b[k].base=a.at;
  feed.from[i]=k;}
 for(int i=0;i<16;i++)if((p.v->attr>>i&1)&&feed.from[i]>=0){auto&a=va.a[i];auto&b=feed.b[feed.from[i]];mix_(i|W(feed.from[i])<<8|W(vertexFormat(a))<<16|W(a.stride)<<32|W(a.div)<<56);mix_(a.at-b.base);}
 Frame&f=target(drawF);int n=f.draws?(f.two?2:1):0;for(int i=0;i<n;i++)mix_(colorOf(f,i).f);mix_(n);mix_((f.depth?1:0)|f.smooth<<1);
 mix_(p.v->clips&&clipOn);mix_(blend);if(blend)for(auto b:bs)mix_(b);
#ifdef FIELD_TEST
 mix_(variant);
#endif
 if(p.lastPipe&&p.lastKey==key)return p.lastPipe;
 static std::unordered_map<uint64_t,id<MTLRenderPipelineState>> all;uint64_t whole=key^(uint64_t)(size_t)&p*0x9e3779b97f4a7c15ull;auto&s=all[whole];
 if(!s){
  auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=p.v->clips&&clipOn?p.vc:p.vf;d.fragmentFunction=n||p.f->kills?p.ff:nil; // depth alone needs no colour
#ifdef FIELD_TEST
  d.vertexFunction=swap(d.vertexFunction,p.v->clips&&clipOn);d.fragmentFunction=swap(d.fragmentFunction,false);
#endif
  auto v=[MTLVertexDescriptor vertexDescriptor];
  for(int i=0;i<16;i++)if(p.v->attr>>i&1){int k=feed.from[i];if(k<0){v.attributes[i].format=MTLVertexFormatFloat4;v.attributes[i].bufferIndex=9;v.layouts[9].stride=16;v.layouts[9].stepFunction=MTLVertexStepFunctionConstant;v.layouts[9].stepRate=0;continue;}
   v.attributes[i].format=vertexFormat(va.a[i]);v.attributes[i].offset=va.a[i].at-feed.b[k].base;v.attributes[i].bufferIndex=1+k;
   v.layouts[1+k].stride=feed.b[k].stride;v.layouts[1+k].stepFunction=feed.b[k].div?MTLVertexStepFunctionPerInstance:MTLVertexStepFunctionPerVertex;v.layouts[1+k].stepRate=feed.b[k].div?feed.b[k].div:1;}
  d.vertexDescriptor=v;
  for(int i=0;i<n;i++){auto a=d.colorAttachments[i];a.pixelFormat=colorOf(f,i).f;
   if(!(p.f->outs>>i&1)){a.writeMask=MTLColorWriteMaskNone;continue;}
   if(blend&&!i){a.blendingEnabled=YES;a.sourceRGBBlendFactor=factor(bs[0]);a.destinationRGBBlendFactor=factor(bs[1]);a.sourceAlphaBlendFactor=factor(bs[2]);a.destinationAlphaBlendFactor=factor(bs[3]);}}
  if(f.depth)d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;d.rasterSampleCount=f.smooth;
  d.label=[NSString stringWithFormat:@"%s+%s",p.v->name,p.f->name];
  NSError*e=nil;double t0=CACurrentMediaTime();s=[device newRenderPipelineStateWithDescriptor:d error:&e];built++;buildMs+=(CACurrentMediaTime()-t0)*1000;
  if(!s){static char m[900];snprintf(m,sizeof m,"%s + %s: %s",p.v->name,p.f->name,e.localizedDescription.UTF8String);fail(m);}}
 p.lastKey=key;p.lastPipe=s;return s;
}
static id<MTLDepthStencilState> depthState(bool test,GLenum fn,bool write){
 static id<MTLDepthStencilState> all[64];int k=(test?fn&7:7)|(test&&write?8:0);auto&s=all[k];
 if(!s){auto d=[MTLDepthStencilDescriptor new];d.depthCompareFunction=(MTLCompareFunction)(test?fn&7:7);d.depthWriteEnabled=test&&write;s=[device newDepthStencilStateWithDescriptor:d];}
 return s;
}
// ---- Drawing ----------------------------------------------------------
static id<MTLTexture> blank(int kind_){
 static Tex b[4];Tex&t=b[kind_];if(!t.t){t.target=kind_==1?GL_TEXTURE_2D_ARRAY:kind_==2?GL_TEXTURE_3D:GL_TEXTURE_2D;t.f=kind_==3?MTLPixelFormatRGBA16Uint:MTLPixelFormatRGBA8Unorm;t.texel=kind_==3?8:4;t.w=t.h=t.d=1;t.raw={std::vector<unsigned char>(8,0)};upload(t);}
 return t.t;
}
static bool ready(){
 Prog&p=*progs[progB];
 // Work that cannot sit inside a pass comes first: uploads and mip chains.
 for(int s=0;s<2;s++){auto st=s?p.f:p.v;auto&u=s?p.fu:p.vu;for(int i=0;i<st->slots;i++){int k=st->t[i].kind;U id=bound[u[i]][k==3?0:k];if(id)upload(texs[id]);if(!id||!texs[id].t)blank(k);}}
 Feed feed;auto pipe=pipeline(p,vaos[vaoB],feed);
 // A full-screen step paints over everything, so the old picture need not be read back.
 static const Stage*quad_=nullptr;if(!quad_)for(auto&s:stages_)if(!strcmp(s.name,"v_quad"))quad_=&s;
 {Frame&f=target(drawF);paintsAll=p.v==quad_&&!p.f->kills&&!blend&&!scissorOn&&f.draws&&!f.two&&!f.depth&&vp[0]==0&&vp[1]==0&&vp[2]>=texs[f.color[0]].w&&vp[3]>=texs[f.color[0]].h;}
 beginPass();paintsAll=false;
 if(has.pipe!=ptr(pipe)){has.pipe=ptr(pipe);op(Pipe,{has.pipe});}
 W ds=ptr(depthState(depthTest&&fbs[drawF].depth,depthFunc,depthMask));if(has.depth!=ds){has.depth=ds;op(Depth,{ds});}
 if(memcmp(has.vp,vp,sizeof vp)){memcpy(has.vp,vp,sizeof vp);op(View,{bits(vp[0]),bits(vp[1]),bits(vp[2]),bits(vp[3])});}
 Frame&f=fbs[drawF];Tex&any=f.draws&&f.color[0]?texs[f.color[0]]:f.depthIsBuffer?rbs[f.depth]:texs[f.depth];
 int r[4]={0,0,any.w,any.h};if(scissorOn){int x1=sc[0]+sc[2],y1=sc[1]+sc[3];r[0]=sc[0]<0?0:sc[0];r[1]=sc[1]<0?0:sc[1];r[2]=(x1<any.w?x1:any.w)-r[0];r[3]=(y1<any.h?y1:any.h)-r[1];if(r[2]<=0||r[3]<=0)return false;}
 if(memcmp(has.sc,r,sizeof r)){memcpy(has.sc,r,sizeof r);op(Scissor,{W(r[0]),W(r[1]),W(r[2]),W(r[3])});}
 if(blend&&(bs[0]==GL_CONSTANT_ALPHA||bs[1]==GL_ONE_MINUS_CONSTANT_ALPHA)&&memcmp(has.bc,blendC,sizeof blendC)){memcpy(has.bc,blendC,sizeof blendC);op(BlendC,{bits(blendC[0]),bits(blendC[1]),bits(blendC[2]),bits(blendC[3])});}
 if(has.vis!=visNow){has.vis=visNow;op(Visible,{visNow?1ull:0ull,visNow?visNow-8:0});}
 if(has.prog!=progB||has.stampV!=p.stamp){has.prog=progB;has.stampV=p.stamp;id<MTLBuffer> b;size_t o=carve(p.vb.size(),b);memcpy((char*)b.contents+o,p.vb.data(),p.vb.size());op(VBuf,{ptr(b),o,0});has.vb[0]=ptr(b);
  o=carve(p.fb.size(),b);memcpy((char*)b.contents+o,p.fb.data(),p.fb.size());op(FBuf,{ptr(b),o,0});}
 for(int s=0;s<2;s++){auto st=s?p.f:p.v;auto&u=s?p.fu:p.vu;W*ht=s?has.ft:has.vt,*hs=s?has.fs:has.vs;
  for(int i=0;i<st->slots;i++){int k=st->t[i].kind;U id=bound[u[i]][k==3?0:k];static Tex plain;Tex&t=id&&texs[id].t?texs[id]:plain;W tw=ptr(&t==&plain?blank(k):t.t),sw=ptr(sampler(t));
   if(ht[i]!=tw){ht[i]=tw;op(s?FTex:VTex,{tw,W(i)});}if(hs[i]!=sw){hs[i]=sw;op(s?FSam:VSam,{sw,W(i)});}}}
 auto bind=[&](int slot,W b,size_t o){if(has.vb[slot]!=b||has.vo[slot]!=o){has.vb[slot]=b;has.vo[slot]=o;op(VBuf,{b,o,W(slot)});}};
 for(int k=0;k<feed.n;k++){auto&b=bufs[feed.b[k].buf];if(b.now<0){wrong("a draw reads an empty buffer");return false;}b.all[b.now].last=serial;bind(1+k,ptr(b.all[b.now].b),feed.b[k].base);}
 for(int i=0;i<16;i++)if((p.v->attr>>i&1)&&feed.from[i]<0){bind(9,ptr(none_),0);break;}
 return true;
}
static void draw(GLenum mode,int first,int n,int inst){@autoreleasepool{if(mode!=GL_TRIANGLES)fail("Only triangles are drawn.");if(n<=0||inst<=0)return;if(ready())op(Draw,{W(first),W(n),W(inst)});}}
static void drawIx(GLenum mode,int n,GLenum type,const void*o,int inst){@autoreleasepool{
 if(mode!=GL_TRIANGLES)fail("Only triangles are drawn.");if(n<=0||inst<=0)return;auto&e=bufs[vaos[vaoB].ebo];if(e.now<0){wrong("a draw has no indices");return;}
 if(ready()){e.all[e.now].last=serial;op(DrawIx,{W(n),W(type==GL_UNSIGNED_INT?1:0),ptr(e.all[e.now].b),W((size_t)o),W(inst)});}
}}
// Clearing part of a target means drawing over it: one shadow square at a time.
static id<MTLRenderPipelineState> wipe_;
static void wipe(){
 if(!wipe_){auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[library newFunctionWithName:@"wipe_v"];d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;NSError*e=nil;wipe_=[device newRenderPipelineStateWithDescriptor:d error:&e];if(!wipe_)fail(e.localizedDescription.UTF8String);}
 beginPass();has.pipe=ptr(wipe_);op(Pipe,{has.pipe});has.depth=ptr(depthState(true,GL_ALWAYS,true));op(Depth,{has.depth});
 int full_[4]={sc[0],sc[1],sc[2],sc[3]};memcpy(has.vp,full_,sizeof full_);op(View,{bits(sc[0]),bits(sc[1]),bits(sc[2]),bits(sc[3])});memcpy(has.sc,full_,sizeof full_);op(Scissor,{W(sc[0]),W(sc[1]),W(sc[2]),W(sc[3])});op(Draw,{0,3,1});
}
static void clear(GLbitfield m){
 Frame&f=target(drawF);if(scissorOn){if(m&GL_COLOR_BUFFER_BIT&&f.draws)fail("Partial colour clears are not used.");wipe();return;}
 shut();if(m&GL_COLOR_BUFFER_BIT&&f.draws)dueColor=true;if(m&GL_DEPTH_BUFFER_BIT&&f.depth)dueDepth=true;
}
static void goTo(U f){if(f==drawF)return;endPass();drawF=f;}
// ---- Programs ---------------------------------------------------------
static uint64_t hash(const char*s){uint64_t h=0xcbf29ce484222325ull;for(;*s;s++)h=(h^(unsigned char)*s)*0x100000001b3ull;return h;}
static void link(Prog&p){
 auto with=[&](bool on){auto c=[MTLFunctionConstantValues new];[c setConstantValue:&on type:MTLDataTypeBool atIndex:0];return [library newFunctionWithName:@(p.v->name) constantValues:c error:nil];};
 p.vf=with(false);if(p.v->clips)p.vc=with(true);p.ff=[library newFunctionWithName:@(p.f->name)];if(!p.vf||!p.ff)fail("A shader is missing from the Metal library.");
 p.vb.assign(p.v->size,0);p.fb.assign(p.f->size,0);p.vu.assign(p.v->slots,0);p.fu.assign(p.f->slots,0);
 auto slot=[&](const char*n)->Loc&{auto it=p.known.find(n);if(it==p.known.end()){p.known[n]=(int)p.loc.size();p.loc.emplace_back();return p.loc.back();}return p.loc[it->second];};
 for(int s=0;s<2;s++){auto st=s?p.f:p.v;for(int i=0;i<st->fields;i++){auto&l=slot(st->f[i].name);(s?l.f:l.v)=st->f[i].at;l.field=&st->f[i];}
  for(int i=0;i<st->slots;i++){auto&l=slot(st->t[i].name);(s?l.ft:l.vt)=i;}}
}
static int locate(U id,const char*n){auto&p=*progs[id];std::string s=n;if(s.size()>3&&!s.compare(s.size()-3,3,"[0]"))s.resize(s.size()-3);auto it=p.known.find(s);return it==p.known.end()?-1:it->second;}
template<class T>static void set(int at,int comp,int count,const T*v){
 if(at<0||!progB)return;auto&p=*progs[progB];auto&l=p.loc[at];
 if(!l.field){if(l.vt>=0)p.vu[l.vt]=int(v[0]);if(l.ft>=0)p.fu[l.ft]=int(v[0]);return;}
 auto&f=*l.field;if(count>f.count)count=f.count;if(comp>f.comp)comp=f.comp;bool news=false;
 for(int s=0;s<2;s++){int o=s?l.f:l.v;if(o<0)continue;auto b=(s?p.fb:p.vb).data()+o;
  for(int i=0;i<count;i++)for(int c=0;c<comp;c++){unsigned char w[4];if(f.base){int x=int(v[i*comp+c]);memcpy(w,&x,4);}else{float x=float(v[i*comp+c]);memcpy(w,&x,4);}auto d=b+i*f.size+4*c;if(memcmp(d,w,4)){memcpy(d,w,4);news=true;}}}
 if(news)p.stamp++;
}
// ---- Frames -----------------------------------------------------------
static float gpuMs=0,waitMs=0;
static void submit(bool present){@autoreleasepool{
 endPass();U s=screenT;W shown=present&&s&&texs[s].t?ptr(texs[s].t):0;
 if(ops.empty()&&!shown)return;
 int bad=veyra_stage_run(state,18,ops.data(),ops.size(),shown);if(bad<0){static char m[80];snprintf(m,sizeof m,"RAKT could not draw the frame (%d).",bad);fail(m);}
 gpuMs=state[10]*1e-6f;waitMs=state[11]*1e-6f;ops.clear();[keep removeAllObjects];
 // The oldest frame has finished by now, so its upload space is free again.
 serial++;recycleUploads(space[serial%flights]);
}}
static void finish(){submit(false);if(veyra_stage_wait(state,18)<0)wrong("a frame failed on the GPU");gpuMs=state[10]*1e-6f;}

// Left to itself a window keeps three finished pictures in line, and since the
// game makes one for every one shown, the line never shortens: a steady 60 a
// second, each four or five refreshes old, and the walk feels heavy. In play a
// CAMetalDisplayLink hands over each drawable instead, one frame ahead, and
// says when it will be seen. While it runs the layer must not be asked itself.
static bool linked;static id<CAMetalDrawable> given;
static double readAt=0,dueAt=0; // when this frame looked at the mouse and keys, and when it will be seen
static std::atomic<float> glassMs{0}; // from input to screen, as it really turned out
static void(*onGlass)(double,double);
// Display link targets can stay 16.7 ms apart even when the compositor
// drops a drawable. Publish only the most recent actual presentation.
static std::atomic<double> presentedAt{0};
}
@interface VeyraLayer:CAMetalLayer
@end
@implementation VeyraLayer
-(id<CAMetalDrawable>)nextDrawable{
 id<CAMetalDrawable> d=gpu::given?:gpu::linked?nil:[super nextDrawable];gpu::given=nil;if(!d)return d;
 double t=gpu::readAt;
 [d addPresentedHandler:^(id<MTLDrawable> q){double at=q.presentedTime;if(at<=0||t<=0)return;
  double prev=gpu::presentedAt.load();
  while(at>prev&&!gpu::presentedAt.compare_exchange_weak(prev,at)){}
  gpu::glassMs=float((at-t)*1000);if(gpu::onGlass)gpu::onGlass(at,at-t);}];return d;
}
@end
namespace gpu{
static void open(NSView*view){@autoreleasepool{
 NSString*path=nil;for(NSString*p in @[[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"veyra.metal"],@"build/veyra.metal"])if([NSFileManager.defaultManager fileExistsAtPath:p]){path=p;break;}
#ifdef FIELD_TEST
 if(getenv("METAL"))path=@(getenv("METAL"));
#endif
 if(!path)fail("The Metal shaders are missing. Please keep Veyra.app intact.");
 if(veyra_stage_open(state,18,(W)(__bridge void*)view)!=1)fail("RAKT could not open the graphics device.");
 if(view){object_setClass((__bridge id)(void*)state[2],VeyraLayer.class);auto inner=(__bridge NSView*)(void*)state[3];inner.frame=view.bounds;} // RAKT opens it at a size of its own
 device=(__bridge id<MTLDevice>)(void*)state[0];keep=[NSMutableArray new];
 NSError*e=nil;auto o=[MTLCompileOptions new];o.languageVersion=MTLLanguageVersion3_0;
 if(@available(macOS 15.0,*)){o.mathMode=MTLMathModeFast;o.mathFloatingPointFunctions=MTLMathFloatingPointFunctionsFast;}
 library=[device newLibraryWithSource:[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil] options:o error:&e];if(!library)fail(e.localizedDescription.UTF8String);
#ifdef FIELD_TEST
 if(getenv("METAL2"))for(NSString*n in [@(getenv("METAL2")) componentsSeparatedByString:@":"]){auto l=[device newLibraryWithSource:[NSString stringWithContentsOfFile:n encoding:NSUTF8StringEncoding error:nil] options:o error:&e];if(!l)fail(e.localizedDescription.UTF8String);others.push_back(l);otherNames.push_back(n.lastPathComponent.stringByDeletingPathExtension.UTF8String);}
#endif
 auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[library newFunctionWithName:@"window_v"];d.fragmentFunction=[library newFunctionWithName:@"window_f"];d.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
 static id<MTLRenderPipelineState> window;window=[device newRenderPipelineStateWithDescriptor:d error:&e];if(!window)fail(e.localizedDescription.UTF8String);state[6]=ptr(window);
 seenB=[device newBufferWithLength:4096 options:MTLResourceStorageModeShared];float nought[4]={0,0,0,1};none_=[device newBufferWithBytes:nought length:16 options:MTLResourceStorageModeShared];
}}
static void resize(int w,int h){windowW=w;windowH=h;if(state[2])veyra_stage_size(state,18,w,h);}
#ifdef FIELD_TEST
static std::string layout(NSView*outer){auto v=(__bridge NSView*)(void*)state[3];auto l=(__bridge CAMetalLayer*)(void*)state[2];char b[200];snprintf(b,sizeof b,"surface %.0fx%.0f in a view of %.0fx%.0f, drawable %.0fx%.0f, hidden %d, sync %d",v.frame.size.width,v.frame.size.height,outer.bounds.size.width,outer.bounds.size.height,l.drawableSize.width,l.drawableSize.height,v.hidden,l.displaySyncEnabled);return b;}
#endif
static void close(){if(state[0]){finish();veyra_stage_close(state,18);}}
// ---- The OpenGL names -------------------------------------------------
static inline void ActiveTexture(GLenum t){unit=t-GL_TEXTURE0;}
static inline void BindTexture(GLenum t,GLuint id){bound[unit][kindOf(t)]=id;if(id)texs[id].target=t;}
static inline void GenTextures(GLsizei n,GLuint*o){gen(texs,n,o);}
static inline void DeleteTextures(GLsizei n,const GLuint*o){for(int i=0;i<n;i++){if(texs[o[i]].t)[keep addObject:texs[o[i]].t];texs[o[i]]=Tex();}}
static inline void TexParameteri(GLenum t,GLenum p,GLint v){Tex&x=at(t);x.s=nil;switch(p){case GL_TEXTURE_MIN_FILTER:x.mn=v;break;case GL_TEXTURE_MAG_FILTER:x.mg=v;break;case GL_TEXTURE_WRAP_S:x.ws=v;break;case GL_TEXTURE_WRAP_T:x.wt=v;break;case GL_TEXTURE_WRAP_R:x.wr=v;break;}}
static inline void TexParameterf(GLenum t,GLenum p,GLfloat v){if(p==0x84FE){at(t).aniso=v;at(t).s=nil;}}
static inline void TexImage2D(GLenum t,GLint l,GLint in,GLsizei w,GLsizei h,GLint,GLenum f,GLenum y,const void*d){image(t,l,in,w,h,1,f,y,d);}
static inline void TexImage3D(GLenum t,GLint l,GLint in,GLsizei w,GLsizei h,GLsizei d,GLint,GLenum f,GLenum y,const void*p){image(t,l,in,w,h,d,f,y,p);}
static inline void TexSubImage2D(GLenum t,GLint l,GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum k,const void*d){part(t,l,x,y,0,w,h,1,f,k,d);}
static inline void TexSubImage3D(GLenum t,GLint l,GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,GLenum f,GLenum k,const void*p){part(t,l,x,y,z,w,h,d,f,k,p);}
static inline void GenerateMipmap(GLenum t){Tex&x=at(t);x.wantMips=true;x.mipsDue=true;if(x.t)upload(x);}
static inline void PixelStorei(GLenum,GLint){}
static inline void GenBuffers(GLsizei n,GLuint*o){gen(bufs,n,o);}
static inline void DeleteBuffers(GLsizei n,const GLuint*o){for(int i=0;i<n;i++){auto&b=bufs[o[i]];for(auto&x:b.all)[keep addObject:x.b];b=Buf();}}
static inline void BindBuffer(GLenum t,GLuint b){if(t==GL_ELEMENT_ARRAY_BUFFER)vaos[vaoB].ebo=b;else arrayB=b;}
static inline void BufferData(GLenum t,GLsizeiptr n,const void*d,GLenum use){@autoreleasepool{
 auto&b=bufs[t==GL_ELEMENT_ARRAY_BUFFER?vaos[vaoB].ebo:arrayB];if(n<=0)return;int k=-1;
 for(int i=0;i<(int)b.all.size();i++)if(b.all[i].cap>=(size_t)n&&(!b.all[i].last||finished(b.all[i].last))){k=i;break;}
 if(k<0){size_t cap=use==GL_STATIC_DRAW?n:n+n/4+256;// drop copies that have become too small
  for(size_t i=0;i<b.all.size();)if(b.all[i].cap<(size_t)n){[keep addObject:b.all[i].b];b.all.erase(b.all.begin()+i);}else i++;
  k=(int)b.all.size();b.all.push_back({[device newBufferWithLength:cap options:MTLResourceStorageModeShared],cap,0});}
 if(d)memcpy(b.all[k].b.contents,d,n);b.all[k].last=serial;b.now=k;
}}
static inline void GenVertexArrays(GLsizei n,GLuint*o){gen(vaos,n,o);}
static inline void BindVertexArray(GLuint v){vaoB=v;}
static inline void EnableVertexAttribArray(GLuint i){vaos[vaoB].a[i].on=true;}
static inline void VertexAttribPointer(GLuint i,GLint n,GLenum t,GLboolean norm,GLsizei s,const void*o){auto&a=vaos[vaoB].a[i];a.buf=arrayB;a.size=n;a.type=t;a.norm=norm;a.whole=false;a.stride=s;a.at=(size_t)o;}
static inline void VertexAttribIPointer(GLuint i,GLint n,GLenum t,GLsizei s,const void*o){VertexAttribPointer(i,n,t,0,s,o);}
static inline void VertexAttribDivisor(GLuint i,GLuint d){vaos[vaoB].a[i].div=d;}
static inline void GenFramebuffers(GLsizei n,GLuint*o){gen(fbs,n,o);}
static inline void DeleteFramebuffers(GLsizei n,const GLuint*o){for(int i=0;i<n;i++){if(drawF==o[i])goTo(0);fbs[o[i]]=Frame();}}
static inline void BindFramebuffer(GLenum t,GLuint f){if(t!=GL_READ_FRAMEBUFFER)goTo(f);if(t!=GL_DRAW_FRAMEBUFFER)readF=f;}
static inline void FramebufferTexture2D(GLenum,GLenum a,GLenum,GLuint t,GLint){endPass();auto&f=fbs[drawF];if(a==GL_DEPTH_ATTACHMENT){f.depth=t;f.depthIsBuffer=false;}else f.color[a-GL_COLOR_ATTACHMENT0]=t;}
static inline void GenRenderbuffers(GLsizei n,GLuint*o){gen(rbs,n,o);}
static inline void DeleteRenderbuffers(GLsizei n,const GLuint*o){for(int i=0;i<n;i++){if(rbs[o[i]].t)[keep addObject:rbs[o[i]].t];rbs[o[i]]=Tex();}}
static inline void BindRenderbuffer(GLenum,GLuint r){renderB=r;}
static inline void RenderbufferStorage(GLenum,GLenum in,GLsizei w,GLsizei h){Tex&r=rbs[renderB];if(r.t)[keep addObject:r.t];r=Tex();r.target=GL_TEXTURE_2D;auto k=kind(in);r.f=k.f;r.texel=k.texel;r.w=w;r.h=h;}
static inline void FramebufferRenderbuffer(GLenum,GLenum,GLenum,GLuint r){endPass();fbs[drawF].depth=r;fbs[drawF].depthIsBuffer=true;}
static inline GLenum CheckFramebufferStatus(GLenum){auto&f=fbs[drawF];return f.color[0]||f.depth?GL_FRAMEBUFFER_COMPLETE:0;}
static inline void DrawBuffer(GLenum b){fbs[drawF].draws=b!=GL_NONE;}
static inline void DrawBuffers(GLsizei n,const GLenum*){fbs[drawF].two=n==2;}
static inline void ReadBuffer(GLenum){}
static inline void ClearColor(GLfloat r,GLfloat g,GLfloat b,GLfloat a){clearC[0]=r;clearC[1]=g;clearC[2]=b;clearC[3]=a;}
static inline void Clear(GLbitfield m){clear(m);}
static inline void ClearBufferuiv(GLenum,GLint,const GLuint*){shut();dueNotes=true;}
static inline void BlitFramebuffer(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum){
 endPass();auto&a=fbs[readF],&b=fbs[drawF];Tex&s=texs[a.depth],&d=texs[b.depth];upload(s);upload(d);op(CopyT,{ptr(s.t),ptr(d.t),W(s.w),W(s.h),1,1});}
static inline void Viewport(GLint x,GLint y,GLsizei w,GLsizei h){vp[0]=x;vp[1]=y;vp[2]=w;vp[3]=h;}
static inline void Scissor_(GLint x,GLint y,GLsizei w,GLsizei h){sc[0]=x;sc[1]=y;sc[2]=w;sc[3]=h;}
static inline void toggle(GLenum c,bool on){switch(c){case GL_BLEND:blend=on;break;case GL_DEPTH_TEST:depthTest=on;break;case GL_SCISSOR_TEST:scissorOn=on;break;case GL_CLIP_DISTANCE0:clipOn=on;break;default:wrong("unknown switch");}}
static inline void Enable(GLenum c){toggle(c,true);}
static inline void Disable(GLenum c){toggle(c,false);}
static inline void DepthFunc(GLenum f){depthFunc=f;}
static inline void DepthMask(GLboolean m){depthMask=m;}
static inline void BlendFunc(GLenum s,GLenum d){bs[0]=bs[2]=s;bs[1]=bs[3]=d;}
static inline void BlendFuncSeparate(GLenum a,GLenum b,GLenum c,GLenum d){bs[0]=a;bs[1]=b;bs[2]=c;bs[3]=d;}
static inline void BlendColor(GLfloat r,GLfloat g,GLfloat b,GLfloat a){blendC[0]=r;blendC[1]=g;blendC[2]=b;blendC[3]=a;}
static inline void DrawArrays(GLenum m,GLint f,GLsizei n){draw(m,f,n,1);}
static inline void DrawArraysInstanced(GLenum m,GLint f,GLsizei n,GLsizei i){draw(m,f,n,i);}
static inline void DrawElements(GLenum m,GLsizei n,GLenum t,const void*o){drawIx(m,n,t,o,1);}
static inline void DrawElementsInstanced(GLenum m,GLsizei n,GLenum t,const void*o,GLsizei i){drawIx(m,n,t,o,i);}
static inline void MultiDrawElements(GLenum m,const GLsizei*n,GLenum t,const void*const*o,GLsizei k){for(int i=0;i<k;i++)drawIx(m,n[i],t,o[i],1);}
static inline GLuint CreateShader(GLenum t){shaders.push_back({t});return (U)shaders.size()-1;}
static inline void ShaderSource(GLuint id,GLsizei n,const char*const*src,const GLint*){auto&s=shaders[id];uint64_t k=hash(src[n-1]);char want=s.type==GL_VERTEX_SHADER?'v':'f';for(auto&x:stages_)if(x.key==k&&x.name[0]==want){s.s=&x;return;}static char m[160];snprintf(m,sizeof m,"This shader was not translated: %.90s",src[n-1]);fail(m);}
static inline void CompileShader(GLuint){}
static inline void GetShaderiv(GLuint,GLenum,GLint*v){*v=1;}
static inline void GetShaderInfoLog(GLuint,GLsizei,GLsizei*,char*s){*s=0;}
static inline GLuint CreateProgram(){progs.push_back(new Prog);return (U)progs.size()-1;}
static inline void AttachShader(GLuint p,GLuint s){auto&x=shaders[s];(x.type==GL_VERTEX_SHADER?progs[p]->v:progs[p]->f)=x.s;}
static inline void BindFragDataLocation(GLuint,GLuint,const char*){}
static inline void LinkProgram(GLuint p){link(*progs[p]);}
static inline void GetProgramiv(GLuint,GLenum,GLint*v){*v=1;}
static inline void GetProgramInfoLog(GLuint,GLsizei,GLsizei*,char*s){*s=0;}
static inline void DeleteShader(GLuint){}
static inline void UseProgram(GLuint p){progB=p;}
static inline GLint GetUniformLocation(GLuint p,const char*n){return locate(p,n);}
static inline void Uniform1i(GLint l,GLint v){set(l,1,1,&v);}
static inline void Uniform1f(GLint l,GLfloat a){set(l,1,1,&a);}
static inline void Uniform2f(GLint l,GLfloat a,GLfloat b){float v[]={a,b};set(l,2,1,v);}
static inline void Uniform3f(GLint l,GLfloat a,GLfloat b,GLfloat c){float v[]={a,b,c};set(l,3,1,v);}
static inline void Uniform4f(GLint l,GLfloat a,GLfloat b,GLfloat c,GLfloat d){float v[]={a,b,c,d};set(l,4,1,v);}
static inline void Uniform3fv(GLint l,GLsizei n,const GLfloat*v){set(l,3,n,v);}
static inline void Uniform4fv(GLint l,GLsizei n,const GLfloat*v){set(l,4,n,v);}
// Only the question "did any water show?" is asked during play.
struct Ask{uint64_t when=0;bool timer=false;};static std::vector<Ask> asks(1);static U asking=0;
static inline void GenQueries(GLsizei n,GLuint*o){gen(asks,n,o);}
static inline void BeginQuery(GLenum t,GLuint q){asks[q].timer=t==GL_TIME_ELAPSED;if(asks[q].timer)return;asking=q;asks[q].when=serial;if(!visNow)endPass(); /* the pass must know from its start */((W*)seenB.contents)[q&255]=0;visNow=W(q&255)*8+8;}
static inline void EndQuery(GLenum t){if(t!=GL_TIME_ELAPSED)visNow=0;}
static inline void GetQueryObjectuiv(GLuint q,GLenum p,GLuint*v){bool done=!asks[q].timer&&finished(asks[q].when);*v=p==GL_QUERY_RESULT_AVAILABLE?done:done&&((W*)seenB.contents)[q&255]!=0;}
static inline void GetQueryObjectiv(GLuint q,GLenum p,GLint*v){GLuint u;GetQueryObjectuiv(q,p,&u);*v=u;}
static inline void GetQueryObjectui64v(GLuint,GLenum,GLuint64*v){*v=0;}
static inline GLenum GetError(){auto e=lastError;lastError=0;return e;}
static inline const GLubyte*GetString(GLenum n){static std::string s;s=device?device.name.UTF8String:"";return (const GLubyte*)(n==GL_RENDERER?s.c_str():"RAKT on Metal");}
static inline void Flush(){submit(false);}
static inline void Finish(){finish();}
static inline void ReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum fmt,GLenum type,void*out){@autoreleasepool{
 endPass();Tex&t=texs[target(readF).color[0]];upload(t);size_t row=(size_t(w)*t.texel+255)&~size_t(255);auto b=[device newBufferWithLength:row*h options:MTLResourceStorageModeShared];
 op(ReadT,{ptr(t.t),W(x),W(y),W(w),W(h),ptr(b),row});[keep addObject:b];finish();
 for(int j=0;j<h;j++){auto s=(const unsigned char*)b.contents+j*row;
  if(type==GL_FLOAT){auto d=(float*)out+size_t(j)*w*4;if(t.f==MTLPixelFormatRGBA16Float)for(int i=0;i<w*4;i++)d[i]=((const __fp16*)s)[i];else memcpy(d,s,size_t(w)*16);}
  else if(fmt==GL_RGB){auto d=(unsigned char*)out+size_t(j)*w*3;for(int i=0;i<w;i++)memcpy(d+3*i,s+4*i,3);}
  else memcpy((unsigned char*)out+size_t(j)*w*4,s,size_t(w)*4);}
}}
#ifdef FIELD_TEST
// Test builds only: the picture as the window's own pipeline draws it, top row first.
static std::vector<unsigned char> windowPicture(U picture,int w,int h){
 auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeShared;auto t=[device newTextureWithDescriptor:d];
 endPass();auto p=[MTLRenderPassDescriptor renderPassDescriptor];p.colorAttachments[0].texture=t;p.colorAttachments[0].loadAction=MTLLoadActionDontCare;p.colorAttachments[0].storeAction=MTLStoreActionStore;[keep addObject:p];
 op(Pass,{ptr(p)});op(Pipe,{state[6]});op(FTex,{ptr(texs[picture].t),0});op(Draw,{0,3,1});op(EndPass);finish();
 std::vector<unsigned char> o(size_t(w)*h*4);[t getBytes:o.data() bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];return o;
}
// Test builds only: who holds the graphics memory, in megabytes.
static void holdings(const char*when){
 double t=0,b=0,u=0,r=0,big=0;int bn=0,un=0;for(auto&x:texs){if(x.t)t+=x.t.allocatedSize;for(auto&v:x.raw)r+=v.size();}for(auto&x:rbs)if(x.t)t+=x.t.allocatedSize;
 for(auto&x:bufs)for(size_t i=0;i<x.all.size();i++){b+=x.all[i].cap;bn++;if((int)i!=x.now)big+=x.all[i].cap;}for(auto&f:space)for(auto&c:f){u+=c.size;un++;}
 printf("held %-10s textures %.0f  buffers %.0f in %d (idle copies %.0f)  uploads %.0f in %d  waiting pixels %.0f  device says %.0f\n",when,t/1048576,b/1048576,bn,big/1048576,u/1048576,un,r/1048576,device.currentAllocatedSize/1048576.);
}
// Test builds only: the average of every texture, to find a broken pass.
static void census(){
 for(U id=1;id<texs.size();id++){Tex&t=texs[id];if(!t.t||t.target!=GL_TEXTURE_2D)continue;size_t row=(size_t(t.w)*t.texel+255)&~size_t(255);auto b=[device newBufferWithLength:row*t.h options:MTLResourceStorageModeShared];
  endPass();op(ReadT,{ptr(t.t),0,0,W(t.w),W(t.h),ptr(b),row});[keep addObject:b];finish();double sum[4]={};int bad=0;long n=0;
  for(int j=0;j<t.h;j+=3)for(int i=0;i<t.w;i+=3){auto q=(const unsigned char*)b.contents+j*row+size_t(i)*t.texel;n++;for(int c=0;c<4;c++){float v=0;
   if(t.f==MTLPixelFormatRGBA16Float)v=((const __fp16*)q)[c];else if(t.f==MTLPixelFormatRGBA8Unorm)v=q[c]/255.f;else if(t.f==MTLPixelFormatRGBA16Uint)v=((const unsigned short*)q)[c];else if(t.f==MTLPixelFormatRGBA32Float)v=((const float*)q)[c];else if(!c)v=t.texel==4?*(const float*)q:q[0]/255.f;
   if(v==v&&v<1e9f&&v>-1e9f)sum[c]+=v;else bad++;}}
  int u=-1;for(int k=0;k<96;k++)if(bound[k][0]==id)u=k;printf("tex %3u unit %2d %5dx%-5d format %3d levels %2d  mean %.4f %.4f %.4f %.4f  bad %d\n",id,u,t.w,t.h,(int)t.f,t.levels,sum[0]/n,sum[1]/n,sum[2]/n,sum[3]/n,bad);}
}
#endif
}
// Every OpenGL name the game uses, and nothing else.
#define glActiveTexture gpu::ActiveTexture
#define glAttachShader gpu::AttachShader
#define glBeginQuery gpu::BeginQuery
#define glBindBuffer gpu::BindBuffer
#define glBindFragDataLocation gpu::BindFragDataLocation
#define glBindFramebuffer gpu::BindFramebuffer
#define glBindRenderbuffer gpu::BindRenderbuffer
#define glBindTexture gpu::BindTexture
#define glBindVertexArray gpu::BindVertexArray
#define glBlendColor gpu::BlendColor
#define glBlendFunc gpu::BlendFunc
#define glBlendFuncSeparate gpu::BlendFuncSeparate
#define glBlitFramebuffer gpu::BlitFramebuffer
#define glBufferData gpu::BufferData
#define glCheckFramebufferStatus gpu::CheckFramebufferStatus
#define glClear gpu::Clear
#define glClearBufferuiv gpu::ClearBufferuiv
#define glClearColor gpu::ClearColor
#define glCompileShader gpu::CompileShader
#define glCreateProgram gpu::CreateProgram
#define glCreateShader gpu::CreateShader
#define glDeleteBuffers gpu::DeleteBuffers
#define glDeleteFramebuffers gpu::DeleteFramebuffers
#define glDeleteRenderbuffers gpu::DeleteRenderbuffers
#define glDeleteShader gpu::DeleteShader
#define glDeleteTextures gpu::DeleteTextures
#define glDepthFunc gpu::DepthFunc
#define glDepthMask gpu::DepthMask
#define glDisable gpu::Disable
#define glDrawArrays gpu::DrawArrays
#define glDrawArraysInstanced gpu::DrawArraysInstanced
#define glDrawBuffer gpu::DrawBuffer
#define glDrawBuffers gpu::DrawBuffers
#define glDrawElements gpu::DrawElements
#define glDrawElementsInstanced gpu::DrawElementsInstanced
#define glEnable gpu::Enable
#define glEnableVertexAttribArray gpu::EnableVertexAttribArray
#define glEndQuery gpu::EndQuery
#define glFinish gpu::Finish
#define glFlush gpu::Flush
#define glFramebufferRenderbuffer gpu::FramebufferRenderbuffer
#define glFramebufferTexture2D gpu::FramebufferTexture2D
#define glGenBuffers gpu::GenBuffers
#define glGenFramebuffers gpu::GenFramebuffers
#define glGenQueries gpu::GenQueries
#define glGenRenderbuffers gpu::GenRenderbuffers
#define glGenTextures gpu::GenTextures
#define glGenVertexArrays gpu::GenVertexArrays
#define glGenerateMipmap gpu::GenerateMipmap
#define glGetError gpu::GetError
#define glGetProgramInfoLog gpu::GetProgramInfoLog
#define glGetProgramiv gpu::GetProgramiv
#define glGetQueryObjectiv gpu::GetQueryObjectiv
#define glGetQueryObjectui64v gpu::GetQueryObjectui64v
#define glGetQueryObjectuiv gpu::GetQueryObjectuiv
#define glGetShaderInfoLog gpu::GetShaderInfoLog
#define glGetShaderiv gpu::GetShaderiv
#define glGetString gpu::GetString
#define glGetUniformLocation gpu::GetUniformLocation
#define glLinkProgram gpu::LinkProgram
#define glMultiDrawElements gpu::MultiDrawElements
#define glPixelStorei gpu::PixelStorei
#define glReadBuffer gpu::ReadBuffer
#define glReadPixels gpu::ReadPixels
#define glRenderbufferStorage gpu::RenderbufferStorage
#define glScissor gpu::Scissor_
#define glShaderSource gpu::ShaderSource
#define glTexImage2D gpu::TexImage2D
#define glTexImage3D gpu::TexImage3D
#define glTexParameterf gpu::TexParameterf
#define glTexParameteri gpu::TexParameteri
#define glTexSubImage2D gpu::TexSubImage2D
#define glTexSubImage3D gpu::TexSubImage3D
#define glUniform1f gpu::Uniform1f
#define glUniform1i gpu::Uniform1i
#define glUniform2f gpu::Uniform2f
#define glUniform3f gpu::Uniform3f
#define glUniform3fv gpu::Uniform3fv
#define glUniform4f gpu::Uniform4f
#define glUniform4fv gpu::Uniform4fv
#define glUseProgram gpu::UseProgram
#define glVertexAttribDivisor gpu::VertexAttribDivisor
#define glVertexAttribIPointer gpu::VertexAttribIPointer
#define glVertexAttribPointer gpu::VertexAttribPointer
#define glViewport gpu::Viewport
