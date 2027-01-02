#pragma once
// Receiver-space lens centre and underside of the fixed rail, in metres.
// Keep the clamp ahead of the shotgun pump and behind the flare hinge.
struct RailLight {const char* part;V3 glass;float scale;float railY;};
static constexpr RailLight railLights[gunsN+1]={
 {"m4.light",     {0,.048f,.462f}, .475f,.062f},
 {"pistol.light", {0,.023f,.157f}, .350f,.034f},
 {"ak.light",     {0,.036f,.508f}, .475f,.053f},
 {"shotgun.light",{0,.031f,.622f}, .460f,.045f},
 {"smg.light",    {0,.013f,.317f}, .400f,.026f},
 {"flame.light",  {0,.019f,.490f}, .475f,.033f},
 {"flare.light",  {0,.012f,.102f}, .235f,.022f}
};
// Build once into the existing skinned kit, including world and shadow passes.
// UV band 30..34 selects anodised alloy, wear rings, rubber, glass and brass.
static void fitRailLights(){
 for(int w=0;w<=gunsN;w++){
  if(w==gunsN ? !signalReady : !rigs[w].nb)continue;
  const auto& l=railLights[w];
  Part part{};strcpy(part.name,l.part);part.base=int(verts.size());part.first=int(index_.size());
  auto vertex=[](V3 p,V3 n,V3 t,int mat,float u,float v){
   Vert r{};r.x=p.x;r.y=p.y;r.z=p.z;r.share[0]=255;
   r.n[0]=n.x*127;r.n[1]=n.y*127;r.n[2]=n.z*127;r.n[3]=127;
   r.t[0]=t.x*127;r.t[1]=t.y*127;r.t[2]=t.z*127;r.t[3]=127;
   r.u=30+mat+.75f*u;r.v=v;verts.push_back(r);
  };
  auto quad=[](unsigned a,unsigned b,unsigned c,unsigned d){
   index_.insert(index_.end(),{a,b,c,a,c,d});
  };
  auto turn=[&](V3 origin,V3 axis,V3 radial,float z,float r,float end,float radius,int mat){
   const int sides=16;unsigned k=unsigned(verts.size());
   for(int j=0;j<=sides;j++){
    float u=float(j)/sides,a=u*TAU;
    V3 out=radial*cosf(a)+cross(axis,radial)*sinf(a);
    V3 n=unit(out*(end-z)+axis*(r-radius)),t=cross(axis,out);
    vertex(origin+axis*z+out*r,n,t,mat,u,z);
    vertex(origin+axis*end+out*radius,n,t,mat,u,end);
    if(j){quad(k,k+2,k+3,k+1);k+=2;}
   }
  };
  float s=l.scale;
  auto band=[&](float z,float r,float end,float radius,int mat){
   turn(l.glass,{0,0,1},{1,0,0},s*z,s*r,s*end,s*radius,mat);
  };
  // Rubber tail switch, battery tube, clamp, cooling fins and recessed lens.
  band(-.116f,0,-.116f,.010f,2);band(-.116f,.010f,-.111f,.014f,2);
  band(-.111f,.014f,-.108f,.016f,1);band(-.108f,.016f,-.099f,.016f,0);
  band(-.099f,.016f,-.097f,.014f,0);band(-.097f,.014f,-.029f,.014f,0);
  for(float z:{-.081f,-.062f,-.038f,-.032f}){
   band(z,.014f,z+.001f,.016f,1);band(z+.001f,.016f,z+.004f,.016f,0);
   band(z+.004f,.016f,z+.005f,.014f,0);
  }
  V3 mid=l.glass+V3{0,0,-.068f*s};
  turn(mid,{0,1,0},{1,0,0},0,.012f*s,l.railY-mid.y,.012f*s,0);
  band(-.029f,.014f,-.021f,.020f,0);band(-.021f,.020f,-.006f,.020f,0);
  band(-.006f,.020f,-.004f,.020f,4);band(-.004f,.020f,0,.019f,1);
  band(0,.019f,0,.016f,0);band(0,.016f,-.002f,.015f,1);
  band(-.002f,.015f,-.002f,0,3);
  part.nv=int(verts.size())-part.base;part.ni=int(index_.size())-part.first;
  parts.push_back(part);
 }
}
