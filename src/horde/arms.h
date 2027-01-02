#pragma once
// Included in horde. Work from the posed shoulder in world space.
// The solver supplies the elbow plane. Keep twist from the motion clip.
static float sweepAt(float t){
#ifdef VEYRA_BLOOD
 return vport::checked(veyra_sweep(t));
#else
 return (sm(0,.16f,t)-2*sm(.16f,.52f,t))*sm(.81f,.53f,t);
#endif
}
static void followArms(Zed& z,Q R,float lead,float flight,float dt){
 auto& memory=z.arms;
 if(z.away>17||z.swim>.25f||z.s==Climb||z.slip.weight>.01f||
    z.mind.prone>0||z.mind.rise>0||z.mind.frozen){memory.valid=false;return;}
 bool attack=z.s==Swipe;
 float close=sm(17,10,z.away);
 float live=close*sm(.02f,.20f,z.kick.age)*(1-sm(.05f,.28f,z.stun));
 float pounce=flight*sm(4.9f,1.65f,z.away);
 V3 target;
 if(attack||pounce>0)target=targetAt(z.p);
 float variety=float((z.tint>>12)&255)/255;
 for(int k=0;k<2;k++){
  float side=k?-1.f:1.f;
  bool first=side==lead;
  int u=k?RUp:LUp;
  auto& b=z.b;
  V3 shoulder=b[u].p;
  float t=z.t-(first?0.f:.145f+.042f*variety);
  float swing=attack?sm(.012f,.155f,t)*sm(.69f,.44f,t):0.f;
  float pull=live*mx(swing,pounce);
  if(pull>.001f){
   float cross=attack?sweepAt(t):0.f;
   float load=attack?sm(0,.15f,t)*sm(.32f,.15f,t):0.f;
   float follow=attack?sm(.34f,.52f,t):0.f;
   // Sweep from outside the ear down past the opposite collarbone.
   // Keep the palm beside the face when the player backs into the wrist.
   float lane=side*((first?.055f:.19f)+cross*(first?.46f+.12f*variety:.19f));
   float height=(first?1.41f:1.14f)+.12f*variety+.19f*cross-.13f*follow;
   V3 goal=target+R.turn({lane,height,-.14f-.19f*follow});
   V3 cock=shoulder+R.turn(first?V3{side*.30f,.12f+.11f*variety,.13f}:
                                     V3{side*.105f,-.26f,.24f});
   goal=lerp(goal,cock,load);
   if(z.away<1.17f){
    float shield=sm(1.17f,.71f,z.away);
    goal=lerp(goal,target+R.turn({side*.47f,1.14f+.14f*cross,-.11f}),shield);
   }
   // Drive the elbow down and out. Preserve flex even if the target
   // is beyond the arm, then unfold only through the contact beat.
   float extend=attack?sm(.17f,.335f,t)*sm(.58f,.37f,t):sm(.12f,.86f,pounce);
   V3 pole=R.turn({side*(first?.62f:.43f),-.88f+.38f*load,-.42f});
   float scale=z.tall;
   float length=(size(z.J[u+1]-z.J[u])+size(z.J[u+2]-z.J[u+1]))*scale;
   float limit=length*(first?.77f+.20f*extend:.62f+.235f*extend);
   V3 path=goal-shoulder;
   if(dot(path,path)>limit*limit)goal=shoulder+unit(path)*limit;
   auto arm=armed::man::reach(shoulder,goal,pole,
     z.J[u]*scale,z.J[u+1]*scale,z.J[u+2]*scale,{0,0,-.02f});
   for(int j=0;j<2;j++){
    auto& q=b[u+j].q;
    V3 dir=j?arm.end-arm.mid:arm.mid-shoulder;
    q=near_(q,armed::man::arc(q.turn(z.J[u+j+1]-z.J[u+j]),dir)*q,pull);
   }
   Q wrist=R*spin({0,1,0},side*(.12f-.31f*cross))*
           spin({1,0,0},.22f*follow-.13f*load)*R.back();
   b[u+2].q=near_(b[u+2].q,wrist*b[u+1].q,pull);
  }
  // Store local rotations, not positions. The chest can turn freely
  // while the elbow and wrist arrive a little later than the upper arm.
  for(int j=0;j<3;j++){
   auto& joint=b[u+j];Q local=R.back()*joint.q;
   Q& was=memory.q[3*k+j];
   if(memory.valid&&dt>0&&dt<.12f){
    float speed=(attack?42.f:30.f)-j*5.f;
    float lag=live*expf(-dt*speed);
    local=near_(local,was,lag);
   }
   was=local;joint.q=R*local;
   if(j<2)b[u+j+1].p=joint.at((z.J[u+j+1]-z.J[u+j])*z.tall);
  }
 }
 memory.valid=dt>0;
}
