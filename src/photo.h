#pragma once
// The optical half of photo mode: lens, focus and depth of field. The camera
// itself is steered by studio.h. Units 42 and 43 are shared with the glass
// behind interface panels, which is never drawn in the same frame.
static bool photo;            // photo mode is open
static int photoHold;         // frames left while a still converges
static float photoLens;       // tangent of half the vertical field, 0 for the walking lens
static float photoEV;         // exposure compensation in stops
static float photoFocus=12,photoStop=8;
constexpr int photoSettle=34; // frames held so the temporal resolve is clean
// The one lens every camera calculation shares.
static float aimZoom=1; // looking down a sight narrows the view a little
#include "views.h"
static bool worn(){return !views::chase()&&cam::wanted&&easeTop<1&&!photo&&!photoHold;} // the camera on the chest, in a mission
// The field of view asked for is the one seen across the middle of the bent
// picture, so more fisheye never shows less of the world.
static void bend(float&a,float&b,float&c){
 float k=cam::dial[cam::Curve]*(raid::droneOn&&!raid::riding?.35f:1.f);
 if(views::port())k=mn(1.75f,k*(1.26f-.26f*views::iron));
 // Leave more of the sight picture rectilinear. The fourth-order
 // term carries most of the bend, with unit scale at the corners.
 b=.048f*k;c=.131f*k;a=1-b-c;
}
// Open the sides of the body lens while keeping the original sight calibration.
// The middle stays rectilinear. The shoulder of the curve rolls off before
// the corners, leaving a little sensor margin for roll and strap travel.
static float wideOpen(){
 return sm(125.f,140.f,cam::dial[cam::Fov])*(1-views::iron);
}
static float wideMap(float r2){
 return mix(.76f,.94f,sm(.15f,.79f,r2)); // mirrored in finish.frag
}
static float bodyProjection(float r){
 float a,b,c;bend(a,b,c);
 float d=r*r/(1+r*r),radial=a+b*d+c*d*d;
 float bonus=views::port()?5.f:0.f;
 float field=mn(125.f,cam::dial[cam::Fov]+bonus*(1-views::iron));
 float original=clamp(tanf(field*PI/360)/(r*radial),.35f,1.30f);
 if(cam::dial[cam::Fov]<=125.f)return original;
 float tangent=mix(original*r*radial,tanf(cam::dial[cam::Fov]*PI/360),1-views::iron);
 return mn(2.35f,tangent/(r*mix(radial,wideMap(d),wideOpen())));
}
static float camLens(){return bodyProjection(float(width)/height);}
static float lensNow(){return photoLens>0?photoLens:raid::droneOn&&!raid::riding?raid::droneLens:aimZoom*(worn()&&!keys['Z']?camLens():keys['Z']?.244f:views::active()?views::lens(float(width)/height):player.grade==5?.684f:player.grade==9?.640f:player.grade==8?.535f:.568f);}
namespace optic{
 static U shader,shots[3],frames[3];static int w[3],h[3],stills;
 static void size(int i,int W,int H_){
  if(!shots[i]){glGenTextures(1,&shots[i]);glGenFramebuffers(1,&frames[i]);}
  if(w[i]==W&&h[i]==H_)return;
  w[i]=W;h[i]=H_;glActiveTexture(GL_TEXTURE0+42);glBindTexture(GL_TEXTURE_2D,shots[i]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,W,H_,0,GL_RGBA,GL_FLOAT,0);
  glBindFramebuffer(GL_FRAMEBUFFER,frames[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,shots[i],0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the photo lens.");
 }
 // Reads the resolved frame on unit 17 and returns the unit finish should
 // develop from. Costs nothing outside photo mode.
 static int blur(int ow,int oh,float jx,float jy){
  if(!photo||photoStop>=16)return 17;
  if(!shader)shader=program(quad_vert,photo_frag);
  bool still=photoHold>0;int k=still?1:2;
  size(0,ow,oh);size(1,ow/k,oh/k);if(!still)size(2,ow,oh);
  auto bind=[](int unit,int i){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,shots[i]);};
  auto run=[&](int to,float stage,int from,float samples){
   glUniform4f(glGetUniformLocation(shader,"optic"),photoFocus,.012f/photoLens,photoStop,stage);
   glUniform4f(glGetUniformLocation(shader,"dial"),samples,.030f*oh,still?photoHold*1.7f:0,k);
   glUniform1i(glGetUniformLocation(shader,"photoTex"),from);
   glBindFramebuffer(GL_FRAMEBUFFER,frames[to]);glViewport(0,0,w[to],h[to]);quad(shader);
  };
  glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glUseProgram(shader);
  glUniform4f(glGetUniformLocation(shader,"shake"),jx,jy,0,0);glUniform1i(glGetUniformLocation(shader,"softTex"),43);
  run(0,0,17,0);bind(42,0);
  // Radii are in full-size pixels. The live view takes 88 samples;
  // a still turns the spiral every frame and averages the results.
  stills=still&&photoHold<photoSettle/2?stills+1:0;
  if(stills>1){glEnable(GL_BLEND);glBlendColor(0,0,0,1.f/stills);glBlendFunc(GL_CONSTANT_ALPHA,GL_ONE_MINUS_CONSTANT_ALPHA);}
  run(1,1,42,still?180:88);glDisable(GL_BLEND);
  bind(43,1);
  if(!still){run(2,2,42,0);bind(43,2);}
  glActiveTexture(GL_TEXTURE0);return 43;
 }
}
