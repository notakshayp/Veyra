// Winch dynamics at several render rates, independent of the mission clock.
{
 V3 samples[3];int test=0;
 for(int rate:{24,60,120}){
  armed::man::Winch line;float slack=0,taut=0,swingOut=0,swingBack=0;
  bool endpoints=true;
  for(int j=1;j<=rate*5;j++){
   float t=float(j)/rate;reel(line,{},V3{0,8,0},V3{1,0,0},0,t);
   float bow=size(line.node[line.links/2]-lerp(line.harness,line.hook,.5f));
   if(t<1)slack=mx(slack,bow);if(t>1.7f)taut=mx(taut,bow);
   swingOut=mx(swingOut,line.offset.x);swingBack=mn(swingBack,line.offset.x);
   if(j==rate*2)samples[test]=line.offset;
   endpoints&=size(line.node[0]-line.harness)<.001f&&size(line.node[line.links]-line.hook)<.001f;
  }
  printf("winch %d Hz bow %.2f loaded %.2f excursion %.2f to %.2f m\n",rate,slack,taut,swingOut,swingBack);
  say_(endpoints&&slack>.4f&&taut<.18f&&swingOut>.7f&&swingBack<-.1f,"line takes up slack and rider swings back");
  test++;
 }
 say_(size(samples[0]-samples[2])<.04f&&size(samples[1]-samples[2])<.04f,"lift trajectory agrees at 24, 60 and 120 Hz");
}
// The real beginning and end: anywhere on the island, and the flight home.
{bool far_=true,dry=true,apart=true,clear_=true,land=true;V3 last{};float lo=1e9f,hi=0;homeGround=false;
 for(U s=1;s<=14;s++){raid::leave();raid::quick=true;raid::begin(s*104729u);raid::quick=false;V3 a=camp,b=pad;float d=armed::size(V3{b.x-a.x,0,b.z-a.z});lo=mn(lo,d);hi=mx(hi,d);far_&=d>900&&d<1600;for(V3 p:{a,b})dry&=ground(p.x,p.z)>waterAt(p.x,p.z)+.5f&&!inRock(p.x,p.z);dry&=slopeAt(b.x,b.z)<.25f;dry&=slopeAt(a.x,a.z)<.19f&&a.y<131&&b.y<151;apart&=s==1||armed::size(a-last)>120;last=a;
  for(int i=0;i<4;i++){V3 p=fromLab(standIn(i));clear_&=!nearTrunk(p.x,p.z,.45f)&&slopeAt(p.x,p.z)<.5f;}land&=route.posts[0].present&&route.posts[1].present;}
 sprintf(t,"fourteen starts, %.0f to %.0f m from the light",lo,hi);say_(far_,t);say_(apart,"and no two in the same place");say_(dry,"each slab lies on low, level ground, and so does the smoke");say_(clear_,"four people have room to wake up beside it");say_(land,"and there are places to make a stand on the way");
 raid::leave();raid::begin(4242);V3 c1=camp,p1=pad;int t1=trunkCount;raid::leave();raid::begin(4242);say_(armed::size(camp-c1)<.01f&&armed::size(pad-p1)<.01f&&trunkCount==t1,"everybody in a squad gets the same slab and the same light");
 raid::leave();gifts::local=0;raid::begin();say_(waking()&&!armed::on,"you come to on the floor, without a gun in your hands");float low_=9,tilt_=0;for(int i=0;i<60*8;i++){::tick(1/60.f);if(waking()){low_=mn(low_,eyeHeight-ground(player.x,player.z));tilt_=mx(tilt_,absf(viewRoll));}}
 say_(low_<.5f&&tilt_>.3f,"flat on your back");say_(!waking()&&armed::on&&viewRoll==0&&absf(feet-ground(player.x,player.z))<.5f,"and then on your feet, armed");say_(said[Lab1]&&subtitleSize>=0,"the call has begun");
 {V3 s_=fromLab({0,0,-slabLong-1.2f});player.x=s_.x;player.z=s_.z;resetMotion();float least=9;for(int i=0;i<60*3;i++){player.yaw=campYaw+PI;player.pitch=0;keys['W']=true;::tick(1/60.f);if(onSlab(player.x,player.z,-.45f))least=mn(least,feet-slab_.top);}keys['W']=false;sprintf(t,"you step up onto the slab and stand on it (%.2f m)",least);say_(least>-.06f&&least<.3f,t);}
 for(int i=0;i<60*40&&beamUp<1;i++)::tick(1/60.f);say_(beamUp>=1,"the red light goes up");
 raid::leave();raid::quick=true;raid::begin(77);raid::quick=false;player.x=pad.x+12;player.z=pad.z;startBelow=false;resetMotion();phase=Crossing;run(.3f);say_(phase==raid::Heart&&absf(route.limit-holdFor)<1,"under the light the wait begins");
 int peak=0,seen_=0;float first_=-1;for(int j=0;j<60*(int(holdFor)+2);j++){if(route.limit<1&&player.x<pad.x+40){player.x=pad.x+55;resetMotion();}gifts::self().hp=horde::health=100;gifts::self().grace=1; /* he stands there unarmed: this is about the helicopter */if(director.grab>0)raid::use();::tick(1.f/60);peak=std::max(peak,hunting);if(flight_.here&&first_<0)first_=route.limit;seen_|=flight_.here&&size(flight_.p-pad)<hover+2;}
 sprintf(t,"held on, at most %d after you, first seen %.0f s before it came",peak,first_);say_(peak>=(director.soloNormal()?24:60)&&route.limit==0&&seen_&&phase==raid::Heart,t);say_(!cine,"it waits for you to come back to the smoke");
 player.x=pad.x+1.5f;player.z=pad.z;resetMotion();gifts::self().hp=horde::health=100;for(int i=0;i<60*3&&!cine;i++){gifts::self().hp=horde::health=100;gifts::self().grace=1;::tick(1/60.f);}say_(cine&&aboard==1&&phase==Breaking,"and takes you when you do");
 V3 here_=me();int ring=0;for(auto& z:horde::zed)ring+=lives(z)&&len(z.p.x-here_.x,z.p.z-here_.z)<75;sprintf(t,"with %d of them closing in",ring);say_(ring>=80,t);
 bool put_=true,over=true,drawn_=true,taut=false;
 bool meshOk=true;int inspected=0,grips=0;float bentMost=0;
 unsigned initialShots=armed::shots;bool matched=false,tilted=false;
 armed::rounds[armed::now]=armed::guns[armed::now].mag;
 float liftHeight=0,lowShot=1e5f,highShot=-1e5f,largestStep=0;V3 previousShip=flight_.p;
 float hp_=gifts::self().hp;int close_=0;for(int i=0;i<60*6;i++){
 if(i==100){float a=ride.pan;::look(12,4);tilted=ride.pan!=a;}
 if(i==145||i==160)armed::trigger(i==145);
 ::tick(1/60.f);largestStep=mx(largestStep,size(flight_.p-previousShip));previousShip=flight_.p;
 if(gone_)break;
 auto& sling=armed::man::winch[4];
 if(ride.clipped&&sling.attached){
  using namespace armed::cable;
  vertices.clear();elements.clear();buildCables();
  constexpr int stride=Tube::sides+1;
  meshOk&=vertices.size()>=stride*(sling.links+1)&&!elements.empty();
  for(unsigned index:elements)meshOk&=index<vertices.size();
  for(const auto& v:vertices)meshOk&=std::isfinite(v.x+v.y+v.z);
  // The upper end is in world space and can pass behind us. Check the
  // actual ferrule centre against the socket on the moving airframe.
  if(meshOk){
   Q view=(viewQ(player.yaw,player.pitch)*armed::spin({0,0,1},viewRoll)).back();
   V3 socket=view.turn(pulley(flight_,gifts::local)-armed::eyeAt());
   // Braid is a distinct vertex finish. Find the cable without assuming
   // a particular tessellation of the carabiner or the cabin floor.
   size_t first=0;
   while(first<vertices.size()&&vertices[first].t[3]!=Braid*40)++first;
   if(first+stride*(sling.links+1)>vertices.size())meshOk=false;
   else for(int j=0;j<=sling.links;j++,first+=stride){
    const auto& v=vertices[first];const auto& o=vertices[first+Tube::sides/2];
    V3 a{v.x,v.y,v.z},b{o.x,o.y,o.z};
    meshOk&=absf(size(a-b)-.021f)<.0005f;
    if(j==sling.links)meshOk&=size((a+b)*.5f-socket)<.002f;
   }
  }
  if(armed::man::cableHold()>.99f){
   using namespace armed::man;
   auto* joints=armed::man::local.near__;
   V3 wrist=joints[ArmL+armed::man::Hand].p;
   V3 forearm=unit(wrist-joints[ArmL+Fore1].p);
   V3 palmAxis=unit(joints[ArmL+Finger+6].p-wrist);
   float angle=acosf(clamp(dot(forearm,palmAxis),-1,1))*180/PI;
   bentMost=mx(bentMost,angle);++grips;
  }
  ++inspected;
 }
 taut|=sling.attached&&sling.grip>.95f&&sling.load>.8f;
 liftHeight=mx(liftHeight,sling.offset.y);
 lowShot=mn(lowShot,drone[1]);highShot=mx(highShot,drone[1]);
 put_&=size(me()-here_)<.3f;over&=droneOn&&drone[1]-ground(drone[0],drone[2])>1.1f;
 drawn_&=armed::on&&armed::shown()&&riding;
 if(sling.offset.y>2&&armed::shots>initialShots)
  matched|=size(armed::eyeAt()-V3{drone[0],drone[1],drone[2]})<.01f;
 int n=0;for(auto& z:horde::zed)n+=lives(z)&&len(z.p.x-here_.x,z.p.z-here_.z)<14;close_=mx(close_,n);}
 sprintf(t,"support wrist stays aligned through %d grip frames (peak %.1f degrees)",grips,bentMost);
 say_(grips>90&&bentMost<25,t);
 say_(meshOk&&inspected>180,"round cable terminates at the moving hoist throughout the lift");
 say_(put_&&drawn_,"the ground actor stays anchored while the rider sees the weapon");
 say_(tilted&&matched&&ride.clipped,"look and fire from the rising harness after the clip engages");
 say_(taut&&liftHeight>6,"the harness takes the load and rises clear of the island");
 say_(largestStep<.15f,"no sudden jump from the hover height at takeoff");
 say_(over&&highShot-lowShot>6,"the camera tracks the ascent and clears the terrain");say_(gifts::self().hp>=hp_-.1f,"and nothing can hurt you now");sprintf(t,"%d of them get within reach",close_);say_(close_>=10,t);
 run(1);auto& carried=armed::man::winch[4];
 say_(gone_&&armed::on&&cine&&carried.attached&&size(carried.hook-carried.harness)>4.f,
      "the loaded line and weapon stay in place as the aircraft accelerates");
 {using namespace armed::cable;
  float old=ride.tilt;::look(0,10);rider=false;vertices.clear();elements.clear();buildCables();
  say_(rider&&ride.tilt!=old&&!elements.empty(),"the suspended rider can look down at the vest in flight");
  ride.tilt=old;
 }
 bool suspended=true;
 for(int i=0;i<60*12&&phase==Breaking;i++){
  ::tick(1/60.f);
  suspended&=carried.attached&&absf(size(carried.hook-carried.harness)-slingLength)<.01f&&
    size(carried.hook-pulley(flight_,0))<.01f&&drone[1]<carried.hook.y-3.f;
 }
 say_(suspended,"the rider remains under the moving pulley at constant cable length");
 say_(phase==Quiet_&&cine&&menu&&page==PageFallen&&black<.01f,"the result comes up over the island, not over black");
 V3 was_=flight_.p,eye0=armed::eyeAt();run(6);int left_=0;for(auto& z:horde::zed)left_+=lives(z)&&len(z.p.x-pad.x,z.p.z-pad.z)<90;sprintf(t,"the camera stays under the aircraft (%.0f m away) and %d of the dead are left there",size(flight_.p-pad),left_);say_(size(flight_.p-was_)>100&&size(armed::eyeAt()-eye0)>100&&size(armed::eyeAt()-carried.hook)<5.6f&&thing[HullT].here&&carried.attached&&left_>=60,t);
 menu=0;raid::leave();say_(!droneOn&&!cine&&!riding&&harnessGrip==0&&viewRoll==0&&!armed::man::winch[4].attached&&armed::man::winch[4].grip==0,"and the camera comes back to you");
 // Dead is dead.
 raid::leave();homeGround=true;raid::quick=true;raid::begin();raid::quick=false;run(.5f);V3 stood=me();gifts::self().grace=0;harm(500,me()+V3{1,0,0});run(.05f);say_(phase==raid::Dead&&loose.on&&armed::man::corpses[0].here&&!armed::on,"a killing blow drops the body and looses the camera");run(5);sprintf(t,"the camera comes to rest %.1f m from him",size(loose.p-stood));say_(loose.still&&size(loose.p-stood)<14&&loose.p.y-ground(loose.p.x,loose.p.z)>.33f&&loose.p.y-ground(loose.p.x,loose.p.z)<1.1f&&viewRoll!=0,t);say_(size(me()-stood)<.5f&&gifts::self().hp<=0,"he does not get up");run(6);say_(menu&&page==PageFallen,"and that is the end of it");menu=0;
 raid::again();run(.3f);say_(!loose.on&&!armed::man::corpses[0].here&&viewRoll==0&&gifts::self().hp>0,"a new try starts clean");}
