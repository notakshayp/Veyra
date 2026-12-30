#pragma once
// Fixed thermals, anchored in the world. Survey each circuit once per island
// so the birds can bank above the highest rock or stand of trees on it.
namespace flight {
struct Loop { float x,z,r,clearance; int count; float y; };
static Loop paths[]={
 {-873,-751,33,17,2}, {-1390,603,38,18,4}, {-288,1748,34,16,5},
 {-197,1234,29,14,3}, {-1483,-35,26,16,3}, {-1054,685,44,19,2},
 {-266,143,28,17,2}, {-1315,-258,68,24,3}, {490,705,53,15,3},
 {1144,-331,50,22,3}, {260,-1152,59,18,2}, {-1780,507,48,17,3}
};
static void survey(){
 for(auto &a:paths){
  float top=waterAt(a.x,a.z);
  for(int k=0;k<96;k++)for(float dr=-8;dr<=8;dr+=2){
   float x=a.x+(a.r+dr)*cos(TAU*k/96),z=a.z+(a.r+dr)*sin(TAU*k/96);
   float land=ground(x,z);top=mx(top,land+(land>waterAt(x,z)&&land<225?19:0));
  }
  a.y=top+a.clearance;
 }
}
static void draw(){
 if(unease::danger>.6f||player.rain>.85f||player.hour<5.5f||player.hour>18.5f)return;
 bool first=true;
 for(auto &a:paths){
  if(len(player.x-a.x,player.z-a.z)>600)continue;
  if(first){use(birdProgram);glBindVertexArray(quadVA);first=false;}
  glUniform4f(glGetUniformLocation(birdProgram,"thermal"),a.x,a.y,a.z,a.r);
  glDrawArraysInstanced(GL_TRIANGLES,0,60,a.count);
 }
}
}
