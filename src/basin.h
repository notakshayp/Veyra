#pragma once
// A drowned ridge on the west side of Mirror Tarn. Everything goes into
// the height field, so contours, footing, shadows and water all agree.
// Leave the landing and its northbound swimming channel intact.
namespace tarn {
inline float stand(float x,float z){
 float u=heart.flip*(x-LX)*(830/LRX),v=(z-LZ)*(660/LRZ);
 return mx(bump(u,v,-353,87,240,203),bump(u,v,-159,-100,197,138));
}
inline void carve(){
 // On a lake of its own the drowned ridge has its own rocks: some missing, the
 // rest shifted, wider or lower. Numbers are drawn once, for all threads.
 float dx[6]={},dz[6]={},grow_[6]={1,1,1,1,1,1},lift[6]={};if(heart.own){RNG r{hash1(seed*13+505)};r.next();for(int k=0;k<6;k++){dx[k]=(r.next()-.5f)*(k<2?150:230);dz[k]=(r.next()-.5f)*(k<4?120:60)+(k>3?50:0);grow_[k]=.7f+.75f*r.next();lift[k]=r.next()<.30f?-60:(r.next()-.5f)*14;}}
 geology::rows(1,N-1,[&](int j){
  float z=j*4-L,v=(z-LZ)*(660/LRZ);
  if(v< -590||v>510)return;
  for(int i=1;i<N-1;i++){
   float x=i*4-L,u=heart.flip*(x-LX)*(830/LRX);
   if(u< -660||u>630||basin(x,z)>.97f)continue;
   int k=i+j*N;
   float& h=H[k];
   float guard=sm(100,210,len(u-100,v-375))*sm(9,30,geology::path[k]);
   if(guard<=0||h>LH+42)continue;
   float a=u+27*fb(x,z,91)+6*n(x,z,17,4310),b=v+29*fb(z,x,107)+5*n(z,x,21,4311);
   // Two sets of joints break the headland into an uneven peninsula,
   // a low island and a few rocks sticking through the water.
   auto spur=[&](int q_,float X,float Z,float width,float depth,float crest,float slope){
    if(lift[q_]<-50)return -99.f; // this one was never there
    X+=dx[q_];Z+=dz[q_];width*=grow_[q_];depth*=grow_[q_];crest+=lift[q_];
    float t=(a-X)+slope*(b-Z),w=(b-Z)-slope*(a-X);
    float q=mx(absf(t)/width,absf(w)/depth)+.27f*mn(absf(t)/width,absf(w)/depth);
    return crest-(crest+5)*(.40f*q+.60f*q*q)+.035f*w;
   };
   float y=mx(spur(0,-458,146,184,115,48,.56f),spur(1,-335,84,135,72,30,.47f));
   y=mx(y,spur(2,-252,22,57,39,12,.65f));
   y=mx(y,spur(3,-149,-106,99,53,17,.47f));
   y=mx(y,spur(4,-58,-152,42,20,7,.7f));
   y=mx(y,spur(5,33,-215,26,17,4,.53f));
   float scallop=sm(150,350,u)*sm(575,405,u)*sm(370,245,absf(v));
   float edge=sm(20,3,absf(h-LH));
   float delta=9*scallop*(fb(x,z,145)+.44f*fb(z,x,54))+3.5f*fb(x,z,57)*sm(315,85,v);
   float bed=h+edge*delta;
   float crown=LH+y+(3.8f*fb(z,x,37)+1.25f*n(x,z,10,4340))*sm(-8,4,y);
   float weight=guard*sm(.97f,.81f,basin(x,z));
   h=mix(h,mx(bed,crown),weight);
  }
 });
}
}
