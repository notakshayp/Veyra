#pragma once
// Everything between the raw geometry pass and the developed picture:
// sun shadow cascades, ambient occlusion with contact shadows, and the
// temporal resolve that turns jittered frames into a clean, sharper image.
// Texture units: 16 depth, 17 resolved frame, 18 raw lighting, 19 occlusion.
static int ow,oh; // size of the resolved picture
namespace falls{extern U rillProgram;}namespace life{extern U prog;}namespace horde{static U program_();}namespace ware{static U program_();}namespace armed{namespace man{static U program_();}}
static float rotorWash[4]={}; // a helicopter's wind on the ground: x, z, reach, strength
namespace light{
 constexpr int cascades=3;
 static const float radius[cascades]={24,92,430},range[cascades]={110,230,900};
 static float box[cascades][4],sunDir[3];
 static U depthT,rawT,noteT,rawF,composeF,occT,occF,past[2],pastF[2],occlude,compose,resolve;
 static int frame,now,sm;static bool fresh=true,remap;
 static float jx,jy,cam[13];
 static float halton(int i,int b){float f=1,r=0;while(i>0){f/=b;r+=f*(i%b);i/=b;}return r;}
 static void target(U t,int unit,int w,int h,int internal,int fmt,int type,int filter){
  glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,fmt,type,0);
 }
 static void attach(U f,U colour,U depth){
  glBindFramebuffer(GL_FRAMEBUFFER,f);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour,0);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the lighting targets.");
 }
 static void init(){
  occlude=program(quad_vert,occlude_frag);compose=program(quad_vert,compose_frag);resolve=program(quad_vert,resolve_frag);
  U* t[]={&depthT,&rawT,&noteT,&occT,&past[0],&past[1]};for(U*x:t)glGenTextures(1,x);
  U* f[]={&rawF,&composeF,&occF,&pastF[0],&pastF[1]};for(U*x:f)glGenFramebuffers(1,x);
 }
 // Called after the scene target exists. sceneT is the texture water,
 // rain and the lens read; geometry is lit into rawT first.
 static void resize(U sceneT,U sceneF,bool sceneChanged,bool resolveChanged){
  if(!depthT)init();
  if(sceneChanged){
   target(depthT,16,rw,rh,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_NEAREST);
   target(rawT,18,rw,rh,GL_RGBA16F,GL_RGBA,GL_FLOAT,GL_NEAREST);
   target(noteT,53,rw,rh,GL_RGBA16UI,GL_RGBA_INTEGER,GL_UNSIGNED_SHORT,GL_NEAREST);
   target(occT,19,(rw+1)/2,(rh+1)/2,GL_RGBA16F,GL_RGBA,GL_FLOAT,GL_NEAREST);
   attach(rawF,rawT,depthT);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,noteT,0);{const GLenum both[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,both);}
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the lighting notes.");
   attach(composeF,sceneT,0);attach(sceneF,sceneT,depthT);attach(occF,occT,0);
  }
  // Retain temporal history across world scale changes and keep the
  // lighting textures when only the MetalFX input resolution changes.
  if(resolveChanged){
   for(U p:past)target(p,17,ow,oh,GL_RGBA16F,GL_RGBA,GL_FLOAT,GL_LINEAR);
   for(int i=0;i<2;i++)attach(pastF[i],past[i],0);
   fresh=true;
  }
  glActiveTexture(GL_TEXTURE0);
 }
 // Beside daylight a headlamp is a weak thing. Its power follows the scale the
 // eye has settled on, so it means the same in a cave at noon and at midnight.
 static float lampDay(){float s=.7846f*(float)sin((player.hour-6)*PI/12);float d=clamp((s+.115f)/.28f);return 1-.87f*d*d*(3-2*d);}
 // Keep the daylight profile. Twilight widens the reflector and extends
 // the throw continuously, including when the lamp was already switched on.
 constexpr float lampRange=54.f;
 static float nightPower(float dayGain){return clamp((dayGain-.13f)/.87f);}
 static float lampReach(float power){return mix(38.f,lampRange,power);}
 static float lampShadowRadius(){return lampReach(nightPower(lampDay()))+2.f;}
 static void uniforms(U id,int pass,int cascade){
  bool world=pass==0&&(
   id==birdProgram||id==vaultProgram||id==fallProgram||id==falls::rillProgram||id==life::prog||id==armed::man::program_()||id==horde::program_()||id==ware::program_()||id==land||id==timber::tree||id==timber::far_||id==timber::plain_||cover::owns(id)||id==sky||id==sea||id==under||id==spray||id==precipitation);
  glUniform4f(glGetUniformLocation(id,"jitter"),world?jx:0,world?jy:0,frame&63,cascade);
  glUniform4fv(glGetUniformLocation(id,"sunBox"),cascades,box[0]);
  glUniform3fv(glGetUniformLocation(id,"shadowSun"),1,sunDir);
  glUniform1i(glGetUniformLocation(id,"depthTex"),16);glUniform4fv(glGetUniformLocation(id,"rotorWash"),1,rotorWash);
  float gain=lampDay(),power=nightPower(gain);
  float ly=lampYaw,lp=lampPitch+lampBob+mix(-.061f,-.037f,power),le=cos(lp);
  glUniform4f(glGetUniformLocation(id,"torchAt"),player.x+.05f*sin(player.yaw)+.07f*cos(player.yaw),eyeHeight+.17f,player.z-.05f*cos(player.yaw)+.07f*sin(player.yaw),lampGlow*gain);
  glUniform4f(glGetUniformLocation(id,"torchCast"),lampGlow>.003f?1:0,lampReach(power),power,lampRange+2.f);
  glUniform3f(glGetUniformLocation(id,"torchDir"),sin(ly)*le,sin(lp),-cos(ly)*le);
 }
 // Fit each cascade round the eye, snapped to whole texels so shadow
 // edges stay put while walking.
 static void fit(int c){
  float h=(player.hour-6)*PI/12,l[3]={cos(h),.7846f*sin(h),.62f*sin(h)};
  if(l[1]<=-.06f)for(float&v:l)v=-v;
  if(c==0)memcpy(sunDir,l,sizeof l);
  const float*s=sunDir;
  float m=mx(.0001f,len(s[2],s[0])),a[3]={s[2]/m,0,-s[0]/m};
  float b[3]={s[1]*a[2]-s[2]*a[1],s[2]*a[0]-s[0]*a[2],s[0]*a[1]-s[1]*a[0]};
  // Push the box forward so little of it is spent behind the walker.
  float f=c?.42f*radius[c]:.3f*radius[c],e[3]={player.x+sin(player.yaw)*f,eyeHeight,player.z-cos(player.yaw)*f};
  float texel=2*radius[c]/sm,A=e[0]*a[0]+e[1]*a[1]+e[2]*a[2],B=e[0]*b[0]+e[1]*b[1]+e[2]*b[2];
  box[c][0]=fl(A/texel)*texel;box[c][1]=fl(B/texel)*texel;
  box[c][2]=e[0]*s[0]+e[1]*s[1]+e[2]*s[2];box[c][3]=radius[c];
 }
 static void nextFrame(){
  ++frame;int n=1+frame%(ow>rw?24:12);
  jx=(2*halton(n,2)-1)/rw;jy=(2*halton(n,3)-1)/rh;
 }
 // Ambient occlusion and contact shadows, then combine with the raw light.
 static void shadeContacts(){
  glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);
  float canopy=::sm(.28f,.72f,forest(player.x,player.z))*::sm(310.f,180.f,eyeHeight);
  auto common=[&](U id){glUseProgram(id);glUniform4f(glGetUniformLocation(id,"geo"),jx,jy,canopy,0);
   glUniform1i(glGetUniformLocation(id,"rawTex"),18);glUniform1i(glGetUniformLocation(id,"occTex"),19);};
  glActiveTexture(GL_TEXTURE0+16);glBindTexture(GL_TEXTURE_2D,depthT);
  glActiveTexture(GL_TEXTURE0+18);glBindTexture(GL_TEXTURE_2D,rawT);
  glActiveTexture(GL_TEXTURE0+19);glBindTexture(GL_TEXTURE_2D,occT);
  glActiveTexture(GL_TEXTURE0+53);glBindTexture(GL_TEXTURE_2D,noteT);
  glBindFramebuffer(GL_FRAMEBUFFER,occF);glViewport(0,0,(rw+1)/2,(rh+1)/2);common(occlude);quad(occlude);
  glBindFramebuffer(GL_FRAMEBUFFER,composeF);glViewport(0,0,rw,rh);common(compose);quad(compose);
  glActiveTexture(GL_TEXTURE0);
 }
 static void temporal(){
  float a=cos(player.yaw),b=sin(player.yaw),e=cos(player.pitch),f=sin(player.pitch),zoom=lensNow();
  float c[13]={player.x,eyeHeight,player.z,b*e,f,-a*e,a,0,b,-b*f,e,a*f,zoom};rolled(c+6,c+9);
  // A jump or a cut starts a new history.
  bool cut=fresh||len(c[0]-cam[0],c[2]-cam[2])>4||c[3]*cam[3]+c[4]*cam[4]+c[5]*cam[5]<.6f;
  const float*w=cut?c:cam;
  int next=now^1;glUseProgram(resolve);
  auto v3=[&](const char*n,const float*v){glUniform3fv(glGetUniformLocation(resolve,n),1,v);};
  v3("pEye",w);v3("pFront",w+3);v3("pSide",w+6);v3("pUp",w+9);
  glUniform4f(glGetUniformLocation(resolve,"geo"),jx,jy,w[12],cut);
  static float last=0;glUniform1f(glGetUniformLocation(resolve,"before"),cut?elapsed:last);last=elapsed;glActiveTexture(GL_TEXTURE0+53);glBindTexture(GL_TEXTURE_2D,noteT);
  glUniform1i(glGetUniformLocation(resolve,"pastTex"),17);
  glActiveTexture(GL_TEXTURE0+16);glBindTexture(GL_TEXTURE_2D,depthT);
  glActiveTexture(GL_TEXTURE0+17);glBindTexture(GL_TEXTURE_2D,past[now]);
  glBindFramebuffer(GL_FRAMEBUFFER,pastF[next]);glViewport(0,0,ow,oh);quad(resolve);
  now=next;glActiveTexture(GL_TEXTURE0+17);glBindTexture(GL_TEXTURE_2D,past[now]);glActiveTexture(GL_TEXTURE0);
  memcpy(cam,c,sizeof c);fresh=false;
 }
}
