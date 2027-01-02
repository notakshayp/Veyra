#pragma once
// Receiver-space front glass centre, housing scale and rail contact.
// Mounts stay clear of the pump, slide, optic, support hand and flare hinge.
struct RailLight {const char* part;V3 glass;float scale;V3 rail;};
static constexpr RailLight railLights[gunsN+1]={
 {"m4.light",     {.047f,.093f,.462f},1.f,  {.015f,.084f,.394f}},
 {"pistol.light", {0,.011f,.157f},     .64f, {0,.037f,.113f}},
 {"ak.light",     {.044f,.081f,.518f}, .94f, {.009f,.069f,.454f}},
 {"shotgun.light",{.039f,.072f,.622f}, .88f, {.006f,.078f,.562f}},
 {"smg.light",    {.041f,.077f,.316f}, .80f, {.011f,.071f,.262f}},
 {"flame.light",  {.063f,.113f,.490f},1.f,  {.016f,.091f,.422f}},
 {"flare.light",  {.031f,.039f,.105f}, .55f, {.009f,.038f,.068f}}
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
  V3 mid=l.glass+V3{0,0,-.068f*s},ax=unit(mid-l.rail);
  turn(l.rail,ax,unit(cross(ax,{0,0,1})),0,.012f*s,size(mid-l.rail),.012f*s,0);
  band(-.029f,.014f,-.021f,.020f,0);band(-.021f,.020f,-.006f,.020f,0);
  band(-.006f,.020f,-.004f,.020f,4);band(-.004f,.020f,0,.019f,1);
  band(0,.019f,0,.016f,0);band(0,.016f,-.002f,.015f,1);
  band(-.002f,.015f,-.002f,0,3);
  part.nv=int(verts.size())-part.base;part.ni=int(index_.size())-part.first;
  parts.push_back(part);
 }
}
