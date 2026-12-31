#pragma once
// Include after the shared rendering functions. Unit 14 is private to these
// two passes. All adaptation state stays in GPU memory, even during resize.
namespace optics {
 static U meter, history[2], framebuffer[2];
 static int current, stepUniform;
 constexpr int unit=14;
 // Sample in traversable air. Probing through a wall or down into the
 // solid hill makes a walk over a cave roof open the iris.
 static float anticipate(){
  const float here=vault::underRock;
  if(here>.999f||!inRock(player.x,player.z))return here;
  auto probe=[&](float dx,float dz){
   float cover=0;
   for(int i=1;i<=3;i++){
    float x=player.x+dx*(1.45f*i),z=player.z+dz*(1.45f*i);
    auto s=standing(x,z);
    if(s.wall||absf(s.floor-feet)>1.2f||s.roof<eyeHeight+.05f)break;
    float y=mx(s.floor+1.3f,eyeHeight);
    if(y>=s.roof)break;
    cover+=sm(.48f,.025f,hollows::daylight(x,y,z))*(i==1?.45f:i==2?.35f:.20f);
   }
   return cover;
  };
  float view=probe(sin(player.yaw),-cos(player.yaw));
  float speed=len(vx,vz),travel=0;
  if(speed>.05f)travel=probe(vx/speed,vz/speed)*sm(.05f,1.2f,speed);
  return here+(1-here)*(.30f*view+.55f*travel);
 }
}
void initOptics(){
 using namespace optics;
 meter=program(quad_vert,meter_frag);
 glUniform1i(glGetUniformLocation(meter,"exposureTex"),unit);
 stepUniform=glGetUniformLocation(meter,"meterSeconds");
 glUseProgram(post);
 glUniform1i(glGetUniformLocation(post,"exposureTex"),unit);
 glGenTextures(2,history);
 glGenFramebuffers(2,framebuffer);
 glActiveTexture(GL_TEXTURE0+unit);
 const float initial[4]={0,0,0,0};
 for(int i=0;i<2;++i){
  glBindTexture(GL_TEXTURE_2D,history[i]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,initial);
  glBindFramebuffer(GL_FRAMEBUFFER,framebuffer[i]);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,history[i],0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
   fail("Could not prepare the exposure history.");
 }
 current=0;
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 glBindTexture(GL_TEXTURE_2D,history[current]);
 glActiveTexture(GL_TEXTURE0);
}
void meterScene(float dt){
 using namespace optics;
 glDisable(GL_BLEND);
 glDisable(GL_DEPTH_TEST);
 int next=current^1;
 glActiveTexture(GL_TEXTURE0+unit);
 glBindTexture(GL_TEXTURE_2D,history[current]);
 glBindFramebuffer(GL_FRAMEBUFFER,framebuffer[next]);
 glViewport(0,0,1,1);
 glUseProgram(meter);
 glUniform1f(stepUniform,dt);
 glUniform1f(glGetUniformLocation(meter,"approach"),anticipate());
 glUniform1f(glGetUniformLocation(meter,"arrival"),light::fresh?1.f:0.f);
 glUniform1f(glGetUniformLocation(meter,"strain"),worn()?.45f*cam::dial[cam::Range]:0.f);
 quad(meter);
 current=next;
 glBindFramebuffer(GL_FRAMEBUFFER,0);
 glViewport(0,0,width,height);
 glBindTexture(GL_TEXTURE_2D,history[current]);
 glUseProgram(post);
}
