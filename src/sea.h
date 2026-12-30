#pragma once
// Everything the sea needs beyond its shaders. A travel-time chart makes
// swell bend round the coast, shorten and pile up as the water shoals; the
// same wave is evaluated here so a swimmer rises and falls with it.
// Texture units: 34 travel chart, 35 rocks at the waterline, 36 foam, 37 waves.
namespace surf{
 constexpr float period=6.4f;
 static float travel[N*N];
 static U sprayVA,chartT,rockT,foamT,rawLoc,seen[3];
 static bool asked[3];static int slot,hold=12;
 static float rockAt[2],lift;float mirrorFresh;
 float view[4]; // waterline height at the eye, its slope in x and z, 1 when below
 static void bind(U&id,int unit,int wrap,int mini){
  if(!id)glGenTextures(1,&id);
  glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mini);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 }
 // Seconds a crest needs to reach the shore from every point at sea. Solved
 // as an eikonal equation with four sweep directions, so rays refract.
 static void chart(){
  auto slow=(float*)geology::takePages(size_t(N)*N*sizeof(float));auto out=(float*)geology::takePages(size_t(N)*N*16);
  if(!slow||!out)fail("Out of memory charting the coast.");
  for(int k=0;k<N*N;k++){
   float h=-H[k];travel[k]=h>0?1e6f:0;if(h<=0)continue;
   float e=h>40?1.f:float(exp(-.1966f*mx(h,.22f)));
   slow[k]=.4004f/__builtin_sqrtf(h>40?1.f:(1-e)/(1+e)); // 4 m over 9.99 m/s
  }
  for(int j=1;j<N-1;j++)for(int i=1;i<N-1;i++){
   int k=i+j*N;float h=-H[k];if(h<=0)continue;
   const int d[]={1,-1,N,-N};
   for(int v:d)if(H[k+v]>=0)travel[k]=mn(travel[k],slow[k]*h/(h+H[k+v]));
  }
  for(int pass=0;pass<8;pass++){
   bool fx=pass&1,fz=pass&2;
   for(int jj=1;jj<N-1;jj++)for(int ii=1;ii<N-1;ii++){
    int i=fx?N-1-ii:ii,j=fz?N-1-jj:jj,k=i+j*N;if(H[k]>=0)continue;
    float a=mn(travel[k-1],travel[k+1]),b=mn(travel[k-N],travel[k+N]),f=slow[k];
    if(mn(a,b)>50)continue;
    float t=absf(a-b)>=f?mn(a,b)+f:.5f*(a+b+__builtin_sqrtf(2*f*f-sq(a-b)));
    if(t<travel[k])travel[k]=t;
   }
  }
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){
   int k=i+j*N;auto o=out+4*k;float gx=0,gz=0;
   if(i&&j&&i<N-1&&j<N-1){
    gx=mn(travel[k-1],60)-mn(travel[k+1],60);gz=mn(travel[k-N],60)-mn(travel[k+N],60);
    if(H[k]>=0||len(gx,gz)<.001f){gx=H[k+1]-H[k-1];gz=H[k+N]-H[k-N];}
   }
   float l=mx(1e-4f,len(gx,gz));o[1]=clamp(-H[k],-60,200);o[2]=gx/l;o[3]=gz/l;
  }
  // Headlands meet a crest before the bays do, and no set arrives in one line.
  for(int j=0;j<N;j++)for(int i=0;i<N;i++){
   int k=i+j*N;float x=i*4-L,z=j*4-L;travel[k]=mn(travel[k],60);
   if(absf(H[k])<26)travel[k]+=period*(.55f*n(x,z,310,71)+.13f*n(x,z,97,72));
   out[4*k]=travel[k];
  }
  bind(chartT,34,GL_CLAMP_TO_EDGE,GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,N,N,0,GL_RGBA,GL_FLOAT,out);
  glActiveTexture(GL_TEXTURE0);geology::dropPages(slow,size_t(N)*N*sizeof(float));geology::dropPages(out,size_t(N)*N*16);hold=12;
 }
 // Foam. R is a web of bubble rafts whose values are spread evenly, so a
 // threshold covers exactly that share of the water: dense foam is nearly
 // solid, old foam only the cell walls. G holds bubbles, B broad patches.
 static void foamMap(){
  constexpr int W=512;static float web[W*W];static unsigned char px[W*W*4];
  auto cells=[](float u,float v,int p,int key,float&f1,float&f2){
   int x=fl(u*p),z=fl(v*p);f1=f2=9;
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
    int a=((x+i)%p+p)%p,b=((z+j)%p+p)%p;
    float d=len(x+i+rand2(a,b,key)-u*p,z+j+rand2(a,b,key+99)-v*p);
    if(d<f1){f2=f1;f1=d;}else if(d<f2)f2=d;
   }};
  for(int j=0;j<W;j++)for(int i=0;i<W;i++){
   float u=(i+.5f)/W,v=(j+.5f)/W,a,b,s=0;
   float du=.021f*(periodic(u*7,v*7,7,900)-.5f)+.007f*(periodic(u*23,v*23,23,901)-.5f);
   float dv=.021f*(periodic(u*7,v*7,7,902)-.5f)+.007f*(periodic(u*23,v*23,23,903)-.5f);
   const int p[]={11,27,58};const float w[]={.52f,.31f,.17f};
   for(int o=0;o<3;o++){cells(u+du+2,v+dv+2,p[o],40+o,a,b);s+=w[o]*pow(mx(0,1-mn(1.f,(b-a)*1.7f)),1.5f);}
   float patch=.62f*periodic(u*4,v*4,4,911)+.38f*periodic(u*11,v*11,11,912);
   web[i+j*W]=s+.42f*(patch-.5f);
   cells(u+2,v+2,97,51,a,b);
   auto t=px+4*(i+j*W);t[1]=255*clamp(1.15f-1.5f*a);t[2]=255*clamp(patch);t[3]=255;
  }
  static int count[4096];float lo=1e9f,hi=-1e9f;
  for(float v:web){lo=mn(lo,v);hi=mx(hi,v);}
  for(float v:web)count[int(4095*(v-lo)/(hi-lo))]++;
  for(int k=1;k<4096;k++)count[k]+=count[k-1];
  for(int k=0;k<W*W;k++)px[4*k]=255.f*count[int(4095*(web[k]-lo)/(hi-lo))]/(W*W);
  bind(foamT,36,GL_REPEAT,GL_LINEAR_MIPMAP_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,W,0,GL_RGBA,GL_UNSIGNED_BYTE,px);glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameterf(GL_TEXTURE_2D,0x84FE,8.f);glActiveTexture(GL_TEXTURE0);
 }
 static void init(){
  under=program(quad_vert,under_frag);spray=program(spray_vert,spray_frag);glGenVertexArrays(1,&sprayVA);
  glUseProgram(sea);glUniform1i(glGetUniformLocation(sea,"rawTex"),18);
  foamMap();glGenQueries(3,seen);
 }
 // Distance to the nearest boulder at the waterline, 128 m round the eye.
 static void rocks(){
  constexpr int W=512;static unsigned char px[W*W];memset(px,0,sizeof px);
  rockAt[0]=fl(player.x*.25f)*4.f-64;rockAt[1]=fl(player.z*.25f)*4.f-64;
  for(int m=cover::Rock;m<cover::Meshes;m++)for(int k=0;k<cover::held[m];k++){
   auto&o=cover::bucket[m][k];float w=waterAt(o.x,o.z)+.05f,t=(w-o.y)/(.69f*o.s);
   if(absf(t)>=.97f)continue;
   float r=o.s*mn(o.w,1.2f)*.97f*__builtin_sqrtf(1-t*t),X=(o.x-rockAt[0])*4,Z=(o.z-rockAt[1])*4,R=(r+1.6f)*4;
   if(r<.05f||X<-R||Z<-R||X>W+R||Z>W+R)continue;
   for(int j=mx(0,fl(Z-R));j<=mn(W-1,Z+R);j++)for(int i=mx(0,fl(X-R));i<=mn(W-1,X+R);i++){
    float d=1-mx(0,len(i+.5f-X,j+.5f-Z)*.25f-r)/1.6f;
    if(d>0){auto&c=px[i+j*W];int b=255*d;if(b>c)c=b;}
   }
  }
  bind(rockT,35,GL_CLAMP_TO_EDGE,GL_LINEAR);glPixelStorei(0x0CF5,1);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R8,W,W,0,GL_RED,GL_UNSIGNED_BYTE,px);glActiveTexture(GL_TEXTURE0);
 }
 // The shader's wave, on the CPU. Keep the constants in step with common.glsl.
 static float grainR(float u,float v){
  u=u*512-.5f;v=v*512-.5f;int i=fl(u),j=fl(v);u-=i;v-=j;
  auto p=[](int a,int b){return tile[4*((a&511)+(b&511)*T)]/255.f;};
  return mix(mix(p(i,j),p(i+1,j),u),mix(p(i,j+1),p(i+1,j+1),u),v);
 }
 static float swell(float x,float z,float span,float a,float speed){
  float c=cos(a),s=sin(a),u=((c*x+s*z)-elapsed*speed)/span*256-.5f,v=(c*z-s*x)/span*256-.5f;
  int i=fl(u),j=fl(v);u-=i;v-=j;auto p=[](int a,int b){return seaWaves[(a&255)+(b&255)*256][2];};
  return mix(mix(p(i,j),p(i+1,j),u),mix(p(i,j+1),p(i+1,j+1),u),v)*span/37.699f;
 }
 static float height(float x,float z){
  float wind=player.wind,base=waterAt(x,z),h=base-relief(x,z);
  float q=(.44f+.94f*wind)*sm(-.1f,base>0?.25f:3.2f,h);
  if(base>0)return q*(.012f*swell(x,z,38.7f,.41f,2.98f)+.009f*swell(x,z,16.2f,1.11f,2.08f));
  float e=q*(.046f*swell(x,z,171,-1.28f,6.52f)+.033f*swell(x,z,89.3f,-.57f,4.53f)+.027f*swell(x,z,49.7f,1.11f,3.55f));
  if(h>8||h<-2)return e;
  float u=clamp(x*.25f+1024,0,2047.99f),v=clamp(z*.25f+1024,0,2047.99f);int i=u,j=v;auto a=travel+i+j*N;
  float t=elapsed+mix(mix(a[0],a[1],u-i),mix(a[N],a[N+1],u-i),v-j);
  float s=(t+1.1f*sin(.137f*t)+.7f*sin(.071f*t+1.3f))/period,m=fl(s+.5f);s-=m;
  float r=grainR(x/61+fract(m*.381f)*7.13f,z/61+fract(m*.217f)*3.7f);
  float A=(.30f+.98f*wind)*(.80f+.34f*sin(m*.83f))*(.5f+clamp((r-.36f)*2.1f));
  float Hs=A*clamp(pow(mx(h,.3f)/5,-.25f),.8f,1.5f)*sm(8,4,h),Hb=.78f*mx(h,0)+.05f;
  float top=Hs*Hb/pow(Hs*Hs*Hs*Hs+Hb*Hb*Hb*Hb,.25f),shal=sm(4,.8f,h);
  float c=__builtin_sqrtf(9.8f*clamp(h+.35f*A,.12f,6.f)),X=-s*period*c;
  float w=X>0?mix(.15f*period*c,.85f*top+.15f,shal):mix(.17f*period*c,3.1f*top+.5f,shal);
  return e+top*(float(exp(-1.7f*(__builtin_sqrtf(sq(X/w)+.06f)-.245f)))-.13f)*sm(.5f,.3f,absf(s));
 }
 // Carry the eye on the wave, and find the waterline in front of the lens.
 static float ride(float dt){
  auto&p=player;float base=waterAt(p.x,p.z),depth=base-underfoot(p.x,p.z);
  // The nearest wave breaks about 1.4 s before it reaches the sand.
  {float u=clamp(p.x*.25f+1024,0,2047),v=clamp(p.z*.25f+1024,0,2047),t=elapsed+travel[int(u)+int(v)*N];
   float s=(t+1.1f*sin(.137f*t)+.7f*sin(.071f*t+1.3f))/period+.22f,since=(s-fl(s))*period;
   surfPulse=.72f+.72f*(1-exp(-since*6))*exp(-since/1.7f);}
  view[0]=base;view[1]=view[2]=view[3]=0;
  if(depth<.2f){lift=0;return 0;}
  float e=height(p.x,p.z),swim=swimBlend(depth)*(1-submerged);
  float want=mx(swim*e,(1-submerged)*(base+e+.24f-eyeHeight));
  lift=mix(lift,want,1-exp(-dt*9));
  float y=eyeHeight+lift;
  view[0]=base+e;view[1]=(height(p.x+.4f,p.z)-e)*2.5f;view[2]=(height(p.x,p.z+.4f)-e)*2.5f;
  view[3]=submerged>.001f&&y<base+e+.3f;
  return lift;
 }
 static bool ownWater=false; // pools under the hill want the mirror too
 static bool wantMirror(){return hold>0&&view[3]<.5f||view[3]>.5f;}
 static void draw(float dt){
  mirrorFresh=wantMirror()?mn(1.f,mirrorFresh+dt*5):0;
  glUseProgram(sea);glUniform4f(glGetUniformLocation(sea,"rockAt"),rockAt[0],rockAt[1],1/128.f,view[3]>.5f?0:mirrorFresh);
  pushWake();
  bool ask=!asked[slot];if(ask)glBeginQuery(GL_ANY_SAMPLES_PASSED,seen[slot]);
  float base=waterY;waterY=0;quad(sea);
  if(eyeHeight>LH||base>1){waterY=LH;quad(sea);}
  if(ask){glEndQuery(GL_ANY_SAMPLES_PASSED);asked[slot]=true;}
  slot=(slot+1)%3;--hold;
  if(asked[slot]){
   GLuint ok=0,any=0;glGetQueryObjectuiv(seen[slot],GL_QUERY_RESULT_AVAILABLE,&ok);
   if(ok){glGetQueryObjectuiv(seen[slot],GL_QUERY_RESULT,&any);asked[slot]=false;if(any)hold=20;}
  }
  // Clots of spray, only near a sea shore and above water.
  if(player.quality>0&&view[3]<.5f&&base<1&&eyeHeight<60){
   waterY=0;use(spray);glBindVertexArray(sprayVA);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
   glDrawArraysInstanced(GL_TRIANGLES,0,6,player.quality==1?3600:8000);glDepthMask(GL_TRUE);glDisable(GL_BLEND);waterY=base;
  }
  if(view[3]>.5f){
   waterY=base;glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
   quad(under);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
  }
 }
}
void initSea(){surf::init();}
