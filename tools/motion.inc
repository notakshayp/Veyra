// Production samples and transitions on the loaded skeleton.
{
 namespace mo=armed::motion;
 using namespace horde;
 bool sound=mo::available;
 float seam=1;
 for(int take=0;take<mo::Count;take++){
  for(int i=0;i<=96;i++){
   mo::Sample s(mo::Take(take),i/96.f);
   for(int j=0;j<bonesN;j++)for(bool mirrored:{false,true}){
    auto q=s.joint(j,mirrored);
    sound&=absf(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<.0001f;
    if(take<2&&i==95){
     auto e=mo::Sample(mo::Take(take),0).joint(j,mirrored);
     seam=mn(seam,absf(q.x*e.x+q.y*e.y+q.z*e.z+q.w*e.w));
    }
   }
  }
 }
 printf("motion bank %zu bytes, worst loop half-step dot %.5f\n",sizeof mo::bank,seam);
 expect(sound&&seam>.985f,"eight baked takes are loaded, normalized and seamless at both gait wraps");
 mo::Stop stop;float peak=0;
 for(int i=0;i<65;i++)peak=mx(peak,stop.update(i<24?6.f:0.f,1.f/60,.67f,true));
 expect(peak>.95f&&stop.phase()==1&&stop.mirror,"sprint braking settles once on the leading leg");
 stop.update(6,.02f,0,true);
 expect(stop.update(0,.04f,0,false)==0&&stop.peak==0,"weapon and movement resets clear stop inertia");
 Zed z{};z.mind.on=true;z.mind.mood=Hunt;z.s=Chase;z.going=6;z.away=5;
 z.mind.leap=.36f;chooseTake(z,.016f);
 bool pounce=z.action.take==mo::Jump&&absf(z.action.phase-.35f)<.001f;
 z.mind.leap=1.22f;chooseTake(z,.04f);pounce&=absf(z.action.phase-.67f)<.001f;
 z.mind.leap=-1;chooseTake(z,.04f);
 expect(pounce&&z.action.phase>.67f,"leap hits launch on time and waits for ground before settling");
 z.action={};z.mind.dodge=.32f;z.mind.aside={-1,0,0};chooseTake(z,.016f);
 expect(z.action.take==mo::Sidestep&&z.action.flip,"sidestep mirrors for a leftward dodge");
 z.mind.dodge=0;trip(z,false);z.slip.time=.3f;chooseTake(z,.016f);
 expect(z.action.take==mo::Catch&&z.action.phase>.4f,"short trip uses the rush recovery");
 z.slip={};trip(z,true);chooseTake(z,.016f);
 expect(z.action.take==mo::Trip,"long fall leads into palm contact");
 z.slip={};z.s=Swipe;chooseTake(z,.016f);
 expect(z.action.take==mo::Jog,"attack interrupts an outstanding step");
 auto saved=horde::dice;
 z.s=Chase;z.age=5;z.p=me()+V3{0,0,-5};z.p.y=feet;z.who=9;z.tint=11;
 horde::vary(z);z.yaw=PI;
 auto before=z.p;float gap=0;
 for(int i=0;i<96;i++){
  horde::pose(z,1.f/60);z.fresh=false;
  for(int j=1;j<bonesN;j++){
   int par=horde::parent[j];
   gap=mx(gap,absf(size(z.b[j].p-z.b[par].p)-size(z.J[j]-z.J[par])*z.tall));
  }
 }
 expect(gap<.003f&&size(z.p-before)<1e-5f,"retargeting preserves skeleton lengths and never adds root travel");
 // Same poses, no scene render. Alternate order to distribute CPU warm-up.
 double timing[2]={};
 for(int k=0;k<8;k++)for(int pass=0;pass<2;pass++){
  int enabled=(k+pass)&1;mo::available=enabled;auto trial=z;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<1200;i++){
   trial.away=2.f+float(i%20);trial.age+=1.f/60;trial.going=3.f+(i%38)*.1f;
   horde::pose(trial,1.f/60);
  }
  timing[enabled]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 }
 mo::available=sound;
 printf("equivalent 100 pose calls (ms), base %.3f, layered %.3f\n",timing[0]/96,timing[1]/96);
 horde::dice=saved;
}
{
 auto save=rules::now;rules::now.hard=rules::Normal;
 Director d;d.goal=100;d.start(Surge,55);
 expect(d.arrivalGoal()==26&&d.packSize()==4&&d.packInterval()>=2.f,"solo Normal spaces out reinforcement packs");
 d.hall=true;d.stand=150;
 expect(d.arrivalGoal()==24&&d.packSize()==4,"extraction opens with four at a time");
 d.stand=80;expect(d.arrivalGoal()==29&&d.packSize()==5,"later reinforcements build gradually");
 d.stand=37;
 expect(d.betweenPacks()&&d.arrivalGoal()==34&&d.packSize()==6,"solo extraction has reload windows");
 d.stand=1;expect(!d.betweenPacks(),"last push continues until the rope");
 d.hall=false;
 d.soldiers=2;
 expect(d.arrivalGoal()==100&&d.packSize()==22&&d.packInterval()==.36f,"squad surge keeps its original pressure");
 d.soldiers=1;rules::now.hard=rules::Nightmare;
 expect(d.arrivalGoal()==100&&d.packSize()==14&&d.packInterval()==.36f,"Nightmare keeps full surge speed");
 rules::now=save;
}
