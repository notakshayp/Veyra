// Written by rakt/metalize.py from shaders/. Edit the GLSL, not this file.
#include <metal_stdlib>
using namespace metal;
// Only the mirrored view is cut at the waterline.
constant bool CLIPS [[function_constant(0)]];
// Whole programs fold into one function, so nothing travels through memory.
#define INLINE __attribute__((always_inline))
// GLSL's texture calls and the few functions Metal names differently.
// Vertex stages have no derivatives, so their lookups read level zero.
// Kinds that start with R repeat. A kilometre from the middle of the island
// their coordinates are large, and the sampler then keeps too few bits to
// blend between texels. Taking whole turns off first keeps all of them. Where
// the sampler works out the detail level itself, all four pixels of a quad
// take off the same turns, so their differences stay true.
#define FETCH(N) \
inline int2 textureSize(N a,int l){return int2(a.t.get_width(uint(l)),a.t.get_height(uint(l)));}\
inline float4 texelFetch(N a,int2 p,int l){return a.t.read(uint2(p),uint(l));}
#define FLAT(N,WRAP) struct N{texture2d<float> t;sampler s;};FETCH(N)\
inline float4 textureLod(N a,float2 p,float l){return a.t.sample(a.s,WRAP(p),level(l));}
#define LAYER(N,WRAP) struct N{texture2d_array<float> t;sampler s;};\
inline float4 textureLod(N a,float3 p,float l){return a.t.sample(a.s,WRAP(p.xy),uint(max(0.,p.z+.5)),level(l));}
#define SOLIDS(N) struct N{texture3d<float> t;sampler s;};\
inline int3 textureSize(N a,int l){return int3(a.t.get_width(uint(l)),a.t.get_height(uint(l)),a.t.get_depth(uint(l)));}\
inline float4 textureLod(N a,float3 p,float l){return a.t.sample(a.s,p,level(l));}
#define KEEP(p) (p)
#define TURNS(p) fract(p)
#define SAME(p) (p-floor(quad_broadcast_first(p)))
FLAT(Tex2D,KEEP) FLAT(RTex2D,TURNS) FLAT(VTex2D,KEEP) FLAT(VRTex2D,TURNS)
LAYER(TexArray,KEEP) LAYER(RTexArray,TURNS) LAYER(VTexArray,KEEP) LAYER(VRTexArray,TURNS)
SOLIDS(Tex3D) SOLIDS(VTex3D)
inline float4 texture(VTex2D a,float2 p){return textureLod(a,p,0.);}
inline float4 texture(VRTex2D a,float2 p){return textureLod(a,p,0.);}
#define SMOOTH2(N,WRAP,TURN) \
inline float4 texture(N a,float2 p){return a.t.sample(a.s,WRAP(p));}\
inline float4 texture(N a,float2 p,float b){return a.t.sample(a.s,WRAP(p),bias(b));}\
inline float4 textureGrad(N a,float2 p,float2 x,float2 y){return a.t.sample(a.s,TURN(p),gradient2d(x,y));}
#define SMOOTH3(N,WRAP,TURN) \
inline float4 texture(N a,float3 p){return a.t.sample(a.s,WRAP(p.xy),uint(max(0.,p.z+.5)));}\
inline float4 texture(N a,float3 p,float b){return a.t.sample(a.s,WRAP(p.xy),uint(max(0.,p.z+.5)),bias(b));}\
inline float4 textureGrad(N a,float3 p,float2 x,float2 y){return a.t.sample(a.s,TURN(p.xy),uint(max(0.,p.z+.5)),gradient2d(x,y));}
SMOOTH2(Tex2D,KEEP,KEEP) SMOOTH2(RTex2D,SAME,TURNS)
SMOOTH3(TexArray,KEEP,KEEP) SMOOTH3(RTexArray,SAME,TURNS)
inline float4 texture(Tex3D a,float3 p){return a.t.sample(a.s,p);}
struct TexU{texture2d<uint> t;sampler s;};
inline uint4 texelFetch(TexU a,int2 p,int l){return a.t.read(uint2(p),uint(l));}
inline int2 textureSize(TexU a,int l){return int2(a.t.get_width(uint(l)),a.t.get_height(uint(l)));}
template<typename T> inline T mod(T a,T b){return a-b*floor(a/b);}
inline float2 mod(float2 a,float b){return a-b*floor(a/b);}
inline float3 mod(float3 a,float b){return a-b*floor(a/b);}
inline float4 mod(float4 a,float b){return a-b*floor(a/b);}
inline float atan(float y,float x){return atan2(y,x);}
#define dFdx dfdx
#define dFdy dfdy
#define inversesqrt rsqrt
template<typename T> inline auto lessThan(T a,T b){return a<b;}
template<typename T> inline auto greaterThan(T a,T b){return a>b;}
template<typename T> inline auto lessThanEqual(T a,T b){return a<=b;}
template<typename T> inline auto greaterThanEqual(T a,T b){return a>=b;}
template<typename T> inline auto equal(T a,T b){return a==b;}
inline float radians(float d){return d*.01745329251994;}
// The finished picture, turned the right way up for the window, and a square
// that clears depth.
struct Window{float4 at [[position]];float2 uv;};
vertex Window window_v(uint i [[vertex_id]]){float2 p=float2((i<<1)&2,i&2);return{float4(p*2.-1.,0.,1.),p};}
fragment float4 window_f(Window in [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler s(filter::linear,address::clamp_to_edge);return float4(t.sample(s,in.uv).rgb,1.);}
vertex float4 wipe_v(uint i [[vertex_id]]){return float4(float2((i<<1)&2,i&2)*2.-1.,1.,1.);}
