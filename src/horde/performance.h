#pragma once
// Included inside horde, after the movement simulation and before posing.
// Authored motion supplies weight shifts. Never add its travel to the actor.
namespace motion=armed::motion;
static_assert(bonesN==21&&LClav==5&&RClav==9&&LThigh==13&&RThigh==17);
static float pouncePhase(float t){
#ifdef VEYRA_BLOOD
 return vport::checked(veyra_pounce_phase(t));
#else
 return t<.36f?.35f*clamp(t/.36f):mn(.67f,.35f+.5f*(t-.36f));
#endif
}
static void chooseTake(Zed& z,float dt){
 auto& a=z.action;auto& m=z.mind;
 a.cool=mx(0,a.cool-dt);
 if(z.s==Swipe&&a.take==motion::Jump&&a.phase>=.6f&&a.phase<1){
  a.phase=mn(1,a.phase+dt/.72f);return;
 }
 if(z.s!=Chase||z.crawl>0||z.swim>.2f||m.rise>0||m.prone>0){
  a.take=motion::Jog;a.phase=0;return;
 }
 if(m.leap>=0&&m.leap<1.46f){
  a.take=motion::Jump;float t=m.leap<.36f?m.leap:.36f+.64f*(m.leap-.36f)/m.airTime;
  a.phase=pouncePhase(t);a.flip=(z.tint&2)!=0;
  return;
 }
 if(a.take==motion::Jump&&a.phase<.67f)a.phase=.67f;
 if(z.slip.time>=0&&z.slip.span>0){
  a.take=z.slip.down?motion::Trip:motion::Catch;
  a.phase=clamp(z.slip.time/z.slip.span);a.flip=z.slip.side<0;return;
 }
 if(a.take==motion::Trip||a.take==motion::Catch)a.take=motion::Jog;
 if(a.take!=motion::Jog){
  a.phase+=dt/(a.take==motion::Jump?.86f:a.take==motion::Reverse?.51f:a.duration);
  if(a.phase>=1)a.take=motion::Jog;
 }
 // Latch the side at the plant. A changed heading cannot swap legs mid-step.
 if(m.dodge>0&&a.take!=motion::Sidestep&&a.take!=motion::Jump){
  a.take=motion::Sidestep;a.phase=0;a.duration=mx(.22f,m.dodge+.045f);
  a.flip=dot(m.aside,V3{cosf(z.yaw),0,sinf(z.yaw)})<0;
 }
}
static float applyTake(const Zed& z,Still_& A,float speed,ActionPose a){
 if(!motion::available||!human||z.away>=25||z.s==Climb||z.swim>=.2f||
    z.mind.prone>0||z.mind.rise>0||z.mind.friendId>=0)return 0;
 float near=sm(25,13,z.away)*sm(.2f,0,z.swim);
 bool running=a.take==motion::Jog;
 float w=near;
 if(running){
  w*=sm(1.8f,3.25f,speed)*(.51f+.16f*float(z.tint&7)/7.f)*(1-z.grab);
  if(w<.001f)return 0;
  a.phase=z.phase;
  // Sample a single speed-matched loop at either extreme.
  a.flip=false;
 }else{
  float u=a.phase;
  w*=sm(0,.18f,u)*sm(1,.76f,u);
  if(a.take==motion::Trip)w*=.75f; // hand-to-ground IK takes over at the bottom
  if(w<.001f)return 0;
 }
 float sprint=running?sm(3.45f,4.95f,speed):0;
 motion::Sample take(sprint>=1?motion::Sprint:a.take,a.phase);
 motion::Sample fast(motion::Sprint,a.phase);
 bool crossFade=sprint>0&&sprint<1;
 for(int i=0;i<bonesN;i++){
  Q target=take.joint(i,a.flip);
  if(crossFade)target=near_(target,fast.joint(i),sprint);
  // Preserve the reaching silhouette, neck tracking and shoulder asymmetry.
  float blend=i>=LThigh?1.f:i==Hips?.88f:i<=Head?.62f:.66f;
  if(z.s==Swipe&&!running&&i>Hips&&i<LThigh)blend*=sm(.12f,0,z.t);
  if(running&&i>=LThigh)blend*=1-.25f*sprint;
  A.q[i]=near_(A.q[i],target,w*blend);
 }
 V3 hip=take.hip();if(a.flip)hip.x=-hip.x;
 if(crossFade)hip=lerp(hip,fast.hip(),sprint);
 A.hip=lerp(A.hip,hip,w*.68f);
 float air=mix(take.a->clear,take.b->clear,take.f);
 if(crossFade)air=mix(air,mix(fast.a->clear,fast.b->clear,fast.f),sprint);
 A.clear=mix(A.clear,air,w);
 return running?0:w;
}
static float layerTake(const Zed& z,Still_& A,float speed){
 // Cross-fade actions against the same stride on entry and release.
 if(z.action.take!=motion::Jog)
  applyTake(z,A,speed,{});
 return applyTake(z,A,speed,z.action);
}
