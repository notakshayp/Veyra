// Evaluate the production GLSL on an offscreen OpenGL context. This tests
// actual shader output in linear space, independent of lens and exposure.
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#include <OpenGL/OpenGL.h>
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "build/packed.h"
#include "tools/gl_test.h"
int main(){
 CGLPixelFormatAttribute attrs[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,kCGLPFAAllowOfflineRenderers,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj pf;GLint n;CGLContextObj ctx;
 if(CGLChoosePixelFormat(attrs,&pf,&n)||!pf||CGLCreateContext(pf,0,&ctx)||CGLSetCurrentContext(ctx))return 2;
 GLuint va,fbo,tex;glGenVertexArrays(1,&va);glBindVertexArray(va);
 glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,nullptr);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 3;
 glBindTexture(GL_TEXTURE_2D,0);glViewport(0,0,1,1);
 GLuint prog=linkPair(R"GLSL(
 uniform float metres;
 out vec4 value;
 void main(){
  vec3 L;vec3 d=vec3(0.,0.,-1.);
  float on= torchOn(d*metres,L).r;
  float off=torchOn(vec3(metres,0.,0.),L).r;
  value=vec4(on,torchHaze(d,metres).r,off,throwMetres());
 }
 )GLSL");
 auto draw=[&](GLuint p,float light,float d,float mist,float rain,float dive,float* out){
  glUseProgram(p);auto loc=[&](const char* s){return glGetUniformLocation(p,s);};
  glUniform4f(loc("torchAt"),0,0,0,light);glUniform3f(loc("torchDir"),0,0,-1);
  glUniform4f(loc("weather"),.24,rain,0,mist);glUniform4f(loc("dive"),0,0,0,dive);
  glUniform4f(loc("viewp"),1,.568f,0,0);glUniform3f(loc("front"),0,0,-1);
  glUniform3f(loc("sun"),.9f,-.416f,0);glUniform1f(loc("metres"),d);
  glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,out);
 };
 bool ok=true;
 for(int k=0;k<4;k++){
  float fog=k==1,rain=k==2,dive=k==3,previous=1e6f;
  float m[4];draw(prog,0,4,fog,rain,dive,m);ok&=m[0]==0&&m[1]==0&&m[2]==0;
  float target=k==0?38.f:k==1?17.1f:k==2?24.32f:8.f;
  ok&=fabs(m[3]-target)<.01;
  for(int i=1;i<=50;i++){
   draw(prog,1,i,fog,rain,dive,m);
   ok&=m[0]>=0&&m[0]<=previous&&m[2]==0&&std::isfinite(m[1]);
   if(i>target)ok&=m[0]==0&&m[1]==0;
   if(i<target-.1f)ok&=m[0]>0;
   previous=m[0];
  }
  printf("Profile %d, %.2f m, %s\n",k,m[3],ok?"PASS":"FAIL");
 }
 GLuint sky=linkPair(sky_frag);float a[4],b[4];
 // The sky also knows the caves, whose light is a 3D map. Each map needs a unit
 // of its own, as in the game, or the draw is refused and nothing is tested.
 glUseProgram(sky);GLint uniforms;glGetProgramiv(sky,GL_ACTIVE_UNIFORMS,&uniforms);
 for(int i=0,unit=0;i<uniforms;i++){char name[96];GLint size;GLenum type;glGetActiveUniform(sky,i,sizeof name,nullptr,&size,&type,name);
  bool map=type==GL_SAMPLER_2D||type==GL_SAMPLER_3D||type==GL_SAMPLER_2D_ARRAY||type==GL_SAMPLER_2D_SHADOW||type==GL_SAMPLER_2D_ARRAY_SHADOW||type==GL_UNSIGNED_INT_SAMPLER_2D;
  for(int k=0;map&&k<size;k++)glUniform1i(glGetUniformLocation(sky,name)+k,unit++);}
 while(glGetError());
 for(float mist:{.0f,.94f}){
  draw(sky,0,900,mist,0,0,a);draw(sky,1,900,mist,0,0,b);
  ok&=!memcmp(a,b,sizeof a)&&std::isfinite(a[0])&&a[0]>0&&glGetError()==GL_NO_ERROR;
 }
 printf("Sky with lamp on and off, %s.\n",ok?"PASS":"FAIL");
 return ok&&glGetError()==GL_NO_ERROR?0:1;
}
