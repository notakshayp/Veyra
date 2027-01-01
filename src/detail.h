#pragma once
// These two maps occupy unit 15 at different times. No new material
// samplers required. Downsample directional detail before the pixel footprint
// exceeds a texel, keeping thin gullies and waves stable in motion.
static U ridgeTex,waveTex;
static float seaWaves[256*256][4];
static void detailMap(U &id,int side,int fmt,int scalar,void *data,int wrap){
 if(!id)glGenTextures(1,&id);
 glActiveTexture(GL_TEXTURE0+15);glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexImage2D(GL_TEXTURE_2D,0,fmt,side,side,0,GL_RGBA,scalar,data);
 glGenerateMipmap(GL_TEXTURE_2D);
 glActiveTexture(GL_TEXTURE0);
}
static void ridgeMap(){
 auto map=(unsigned char*)geology::takePages(size_t(N)*N*4);
 if(!map)fail("Out of memory creating relief.");
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){
  int k=i+j*N;const float *h=H+k;auto dest=map+4*k;
  float dx=0,dz=0,shelter=0;
  if(i>4&&j>4&&i<N-5&&j<N-5){
   // Scharr derivative: diagonals are included to avoid favouring x and z.
   dx=(10*(h[-1]-h[1])+3*(h[N-1]-h[N+1]+h[-N-1]-h[1-N]))/128;
   dz=(10*(h[-N]-h[N])+3*(h[-N-1]-h[N-1]+h[-N+1]-h[N+1]))/128;
   shelter=((h[-4]+h[4]+h[-4*N]+h[4*N])*.25f-*h)*.058f
          +((h[2*N+2]+h[2*N-2]+h[2-2*N]+h[-2*N-2])*.25f-*h)*.104f;
  }
  float inv=.5f/__builtin_sqrtf(1+dx*dx+dz*dz);
  dest[0]=255*(.5f+dx*inv)+.5f;dest[1]=255*(2*inv)+.5f;
  dest[2]=255*(.5f+dz*inv)+.5f;dest[3]=255*clamp(.5f+shelter);
 }
 detailMap(ridgeTex,N,GL_RGBA8,GL_UNSIGNED_BYTE,map,GL_CLAMP_TO_EDGE);
 geology::dropPages(map,size_t(N)*N*4);
}
// Crag, scree, drainage and exposure from geology.h, on unit 38.
static U geoTex;
static void geologyMap(){
 detailMap(geoTex,N,GL_RGBA8,GL_UNSIGNED_BYTE,geology::geo,GL_CLAMP_TO_EDGE);
 glActiveTexture(GL_TEXTURE0+38);glBindTexture(GL_TEXTURE_2D,geoTex);glActiveTexture(GL_TEXTURE0);
}
static void waveMap(){
 // Periodic Fourier basis with random phases and a spread of directions.
 // RG are surface slopes and B is elevation. A tracks crest curvature.
 // Each band is sampled at its own orientation, scale and phase speed.
 if(waveTex)return;
 constexpr int W=256;
 auto waves=seaWaves;
 float sine[W],cosine[W];
 for(int i=0;i<W;i++){sine[i]=sin(TAU*i/W);cosine[i]=cos(TAU*i/W);}
 RNG r{0x471129};
 for(int k=0;k<156;k++){
  float angle=(r.next()+r.next()-1)*1.34f, freq=3.7f+24*sq(r.next());
  int a=int(cos(angle)*freq+.5f),b=fl(sin(angle)*freq+.5f),phase=int(r.next()*W);
  float m=len(a,b),amp=.125f/(1+.017f*m);
  for(int j=0;j<W;j++)for(int i=0;i<W;i++){
   int index=(a*i+b*j+phase)&255;auto v=waves[i+j*W];
   v[0]+=cosine[index]*(a/m)*amp;v[1]+=cosine[index]*(b/m)*amp;
   v[2]+=sine[index]*(6/m)*amp;v[3]+=sine[index]*(m/16)*amp;
  }
 }
 detailMap(waveTex,W,GL_RGBA16F,GL_FLOAT,waves,GL_REPEAT);
}

// Ring centres remain where the foot or hand touched the water. The
// disturbance expands and dissipates independently after the player stops.
// Six player events and a separate bounded budget for nearby waders.
static float drops[9][4]={};
static void pushWake(){
 static float last;static int n,oldStep;
 auto &p=player;float dep=waterAt(p.x,p.z)-ground(p.x,p.z);
 bool swimming=swimBlend(dep)>.5f;
 if(!menu&&!showMap&&submerged<.4f&&dep>.015f&&pace>.03f&&
    (swimming?elapsed-last>.46f:foot!=oldStep)){
  float sign=(n&1)?-1:1;
  float w=sign*(swimming?.36f:.139f),f=swimming?.46f:.17f;
  drops[n][0]=p.x+cos(p.yaw)*w+sin(p.yaw)*f;
  drops[n][1]=p.z+sin(p.yaw)*w-cos(p.yaw)*f;
  drops[n][2]=elapsed;drops[n][3]=sm(.01f,.18f,dep)*(.38f+.62f*pace);
  n=(n+1)%6;last=elapsed;
 }
 oldStep=foot;
 glUseProgram(sea);
 glUniform4fv(glGetUniformLocation(sea,"wake[0]"),9,drops[0]);
}
