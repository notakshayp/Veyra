#pragma once
// Included after the raid and horde headers. Only the simulation thread
// owns this history. No guest timestamps and no rewinding the live world.
namespace squad {
struct History {
 struct Target {
  unsigned generation=0;
  armed::Pose bones[horde::bonesN];
 };
 struct Sample {
  double time=0;
  Target targets[horde::most];
 };
 static constexpr double limit=.180;
 Sample ring[9]{};
 int next=0;
 double due=0;
 void reset(){
  for(auto& s:ring)s.time=0;
  next=0;due=0;
 }
 void record(double now){
  if(now<due)return;
  due=now+1./40;
  auto& s=ring[next];next=(next+1)%9;
  s.time=now;
  for(int i=0;i<horde::most;i++){
   auto& z=horde::zed[i];auto& t=s.targets[i];
   t.generation=raid::lives(z)&&z.mind.friendId<0?z.gen:0;
   if(t.generation)memcpy(t.bones,z.b,sizeof t.bones);
  }
 }
 const Sample* select(double now,double rtt)const{
  // Account for both legs, the crowd interval and guest smoothing. Use
  // only recent samples, even if the host stalls or a packet arrives late.
  double target=now-std::min(limit,rtt+.060),best=.045;
  const Sample* found=nullptr;
  for(const auto& s:ring){
   double off=std::abs(s.time-target);
   if(s.time>0&&s.time<=now&&now-s.time<=limit&&off<best){found=&s;best=off;}
  }
  return found;
 }
};
static History history;
static const History::Sample* selectedPose=nullptr;
static const armed::Pose* poseFor(int i){
 if(!selectedPose)return nullptr;
 const auto& t=selectedPose->targets[i];const auto& z=horde::zed[i];
 if(!t.generation||!raid::lives(z)||t.generation!=z.gen)return nullptr;
 return t.bones;
}
struct GuestTrace {
 GuestTrace(double now,double rtt,bool hitscan){
  selectedPose=hitscan?history.select(now,rtt):nullptr;
  horde::shotPose=selectedPose?poseFor:nullptr;
 }
 ~GuestTrace(){horde::shotPose=nullptr;selectedPose=nullptr;}
};
}
