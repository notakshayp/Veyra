#pragma once
namespace views {
// Only offset the rendering eye. Input, firing, collision and audio always use
// the playing eye. Draw the existing third-person skinned actor in the world.
struct Camera {
 float x=player.x,z=player.z,y=eyeHeight,yaw=player.yaw,pitch=player.pitch;
 bool moved=false;
 Camera(){
  using namespace armed;
  static bool last=false;
  static float room=0;
  static int previous=-1;
  external=false;
  if(!active()||worldBusy||!on||curtain||man::whole||keys['Z']||!man::wanted()||!man::placed){
   if(last)light::fresh=true;
   last=false;previous=-1;return;
  }
  const auto &r=rig();
  V3 origin{x,y,z},forward=toWorld({0,0,-1});
  V3 offset=toWorld({r.lateral,r.height,r.back});
  if(chestRig()){
   // The strap sits on the ribcage. Translate the actual rendering eye
   // with the sternum for parallax against close objects and faces.
   float gaitWeight=sm(.5f,6.5f,len(vx,vz))*(airborne?0.f:1.f);
   float comfort=mn(1,cam::dial[cam::Sway])*(raid_soft()?.12f:.63f);
   float shift=.029f*sinf(gait-.42f)*gaitWeight-.12f*cam::b_.roll.x;
   float heave=.019f*cosf(2*gait-.72f)*gaitWeight+.003f*sinf(cam::b_.breath*TAU);
   V3 move={shift,heave,-.031f*gaitWeight+.25f*cam::b_.lean.x};
   offset=offset+toWorld(V3{-.024f,-.076f,-.046f}+move*comfort);
  }
  // Looking at the boots must not rotate the lowered camera behind the sternum.
  if(!chase()){
   float down=sm(.25f,1.18f,-pitch);
   offset=lerp(offset,V3{r.lateral*cosf(yaw),r.height,r.lateral*sinf(yaw)},down);
  }
  float distance=size(offset),fraction=1;
  if(chase()){
   // Sweep the spring arm, compress immediately, ease back out of cover.
   V3 direction=unit(offset);bool cave=false;
   for(float t=.12f;t<distance+.21f;t+=.14f){
    V3 q=origin+direction*t;
    if(inside(q,cave)!=Air||nearTrunk(q.x,q.z,.06f)){
     fraction=clamp((t-.23f)/distance);break;
    }
   }
   if(previous!=selected)room=fraction;
   room=mn(fraction,room+mn(.075f,opticalDT)*2.8f);
   fraction=room*(1-sm(.04f,.77f,iron));
   external=fraction*r.back>.57f;
   if(!external)fraction=0;
  }else{
   bool cave=false;
   fraction=1-iron;
   if(distance>.001f&&inside(origin+offset*fraction,cave)!=Air)fraction=0;
  }
  if(last!=external)light::fresh=true;
  previous=selected;last=external;
  if(fraction<=0)return;
  moved=true;
  // Converge the offset lens toward the firing line at engagement range.
  // Fully sighted shots return to the calibrated eye and bore position.
  V3 eye=origin+offset*fraction;
  float target=external?clamp(trace(origin,forward,13.f).far,2.f,13.f):11.f;
  V3 line=forward*target-offset*fraction;
  // On the high trail, tilt down enough to keep the feet in the shot.
  if(external&&r.height>.3f)line=line-toWorld({0,(r.height-.24f)*.22f*target*fraction,0});
  player.x=eye.x;player.z=eye.z;eyeHeight=eye.y;
  player.yaw=atan2f(line.x,-line.z);player.pitch=atan2f(line.y,len(line.x,line.z));
 }
 void restore(){
  if(moved){player.x=x;player.z=z;eyeHeight=y;player.yaw=yaw;player.pitch=pitch;moved=false;}
  external=false;
 }
 ~Camera(){restore();}
};
}
