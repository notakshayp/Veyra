// Run the real meter on a controlled sequence without the world or a save.
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/CGLRenderers.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <initializer_list>
#include "build/packed.h"
#include "tools/gl_test.h"
int main(){
 CGLPixelFormatAttribute attrs[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,kCGLPFAAllowOfflineRenderers,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj pf;GLint n;CGLContextObj ctx;
 if(CGLChoosePixelFormat(attrs,&pf,&n)||!pf||CGLCreateContext(pf,0,&ctx)||CGLSetCurrentContext(ctx))return 2;
 GLuint va,fbo,tex[3];glGenVertexArrays(1,&va);glBindVertexArray(va);
 glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
 glGenTextures(3,tex);
 for(int i=2;i>=0;--i){
  glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,tex[i]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,nullptr);
 }
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[2],0);
 if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 3;
 glViewport(0,0,1,1);
 GLuint p=linkPair(meter_frag);glUseProgram(p);
 auto loc=[&](const char*s){return glGetUniformLocation(p,s);};
 glUniform1i(loc("sceneTex"),0);glUniform1i(loc("exposureTex"),1);
 glUniform3f(loc("sun"),0,.78f,.62f);
 float state[4]={};bool ok=true;
 auto draw=[&](float y,float cover,float ahead,bool cut){
  float pixel[]={y,y,y,1};
  for(int i=0;i<2;i++){
   glActiveTexture(GL_TEXTURE0+i);
   glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_FLOAT,i?state:pixel);
  }
  glUniform1f(loc("underRock"),cover);glUniform1f(loc("approach"),ahead);glUniform1f(loc("arrival"),cut);
  glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,state);
  ok&=std::isfinite(state[0])&&fabs(state[1]-log2f(y))<.01f;
  return state[0];
 };
 for(int hz:{30,60,120}){
  glUniform1f(loc("meterSeconds"),1.f/hz);
  float outside=draw(.25,0,0,true);
  float lead=draw(.25,0,.65,false);
  ok&=lead>outside;
  float ev=lead;
  for(int f=0;f<hz;f++){
   float next=draw(.001,1,1,false);
   ok&=next>=ev-.0001f&&next-ev<7.f/hz;ev=next;
  }
  float gap=state[2]-ev;
  float exit=draw(.25,0,0,false);
  ok&=gap>=0&&gap<.25&&exit<ev&&exit>outside;
  draw(.25,0,0,true);float jump=draw(.001,1,1,true);
  ok&=fabs(jump-state[2])<.001&&fabs(jump-4.8)<.01;
  printf("%d Hz, lead %+.3f EV, remaining at 1s %.3f EV, cut %.3f EV, %s\n",hz,lead-outside,gap,jump,ok?"PASS":"FAIL");
 }
 // Reconstruction test
 // A 2 m foreground ledge against illuminated fog 24 m away.
 // A straight bilinear upsample would leak 25% across this boundary.
 float depth[32],fog[32]={},out[128];
 for(int i=0;i<32;i++)depth[i]=.5f*(2.000015f-.150001f/(i%8<4?2.f:24.f));
 for(int i=0;i<8;i++){fog[4*i]=i%4<2?0:1;fog[4*i+3]=i%4<2?1:.5f;}
 glActiveTexture(GL_TEXTURE0+2);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,8,4,0,GL_RGBA,GL_FLOAT,nullptr);
 glActiveTexture(GL_TEXTURE0);glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,8,4,0,GL_RED,GL_FLOAT,depth);
 glActiveTexture(GL_TEXTURE0+1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,4,2,0,GL_RGBA,GL_FLOAT,fog);
 p=linkPair(mist_frag);glUseProgram(p);glUniform1i(loc("behind"),0);glUniform1i(loc("haze"),1);
 glViewport(0,0,8,4);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(0,0,8,4,GL_RGBA,GL_FLOAT,out);
 for(int i=0;i<32;i++){
  float target=i%8<4?0:1;
  ok&=fabs(out[4*i]-target)<.005&&fabs(out[4*i+3]-(1-.5*target))<.005;
 }
 printf("Mist across a depth edge %.6f / %.6f, %s\n",out[12],out[16],ok?"PASS":"FAIL");
 return ok&&glGetError()==GL_NO_ERROR?0:1;
}
