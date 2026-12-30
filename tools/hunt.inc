// Executed in the actual camera world, including terrain, bodies and movement.
using namespace raid;
int bad=0;
auto expect=[&](bool ok,const char*what){bad+=!ok;printf("%s %s\n",ok?"PASS":"FAIL",what);};
Director test;float still=0,first=0,maxQuiet=0;int bursts=0;
for(int f=0;f<1800*60;f++){
 Beat prev=test.beat;test.tick(1.f/60,f%2700<400?24:90,f/120,850,false,false,true);
 if(test.beat==Build||test.beat==Surge)still=0;else still+=1.f/60;
 maxQuiet=mx(maxQuiet,still);
 if(prev!=test.beat&&prev==Surge){bad+=test.beat!=Relief;bursts++;}
 if(test.beat==Surge&&!first)first=f/60.f;
}
printf("%d surges, first %.2fs, longest quiet %.2fs\n",bursts,first,maxQuiet);
expect(first>0&&first<=240&&bursts>=8&&maxQuiet<=75,"pace, rest and first contact");
base(1);quick=true;begin();quick=false;hush();armed::take(0);
const int heard[5][3]={{2,2,1},{2,1,0},{2,2,1},{2,2,1},{2,1,0}};
for(int gun=0;gun<5;gun++){
 horde::clear();int j=0;
 for(float d:{20.f,70.f,160.f}){auto*z=spawn(player.x+d,player.z);z->p.y=feet;}
 reportAt(me(),gun);
 for(auto&z:zed)if(lives(z))expect(int(z.mind.mood)==heard[gun][j++],"wake / investigate / ignore");
}
horde::clear();dens.clear();
int at=0;
for(int i=0;i<12;i++){
 player.yaw=i*PI/6;
 horde::clear();pack(10);
 for(auto&z:zed)if(lives(z)){
  at++;if(z.away<35||horde::canSee(z.p.x,z.p.y+2.3f,z.p.z))bad++;
 }
}
printf("checked %d arrivals over twelve bearings\n",at);expect(at>72,"packs arrive beyond the near zone and out of view");
arrive(3);horde::clear();director=Director();director.start(Surge,55);director.cap=110;
int total=0;for(int i=0;i<16&&total<110;i++)total+=pack(int(mn(10,110-total)));
expect(total==110,"110 active hunters");
float nearMe=99,nearPair=99,fast=0;int stuck=0;std::vector<float> costs;
V3 origin[horde::most];for(int i=0;i<horde::most;i++)origin[i]=zed[i].p;
for(int f=0;f<600;f++){
 auto start=CACurrentMediaTime();horde::health=100;hunting=0;
 for(auto&z:zed)if(lives(z))think(z,1.f/60);
 horde::tick(1.f/60);costs.push_back((CACurrentMediaTime()-start)*1000);
 int run=0;
 for(int i=0;i<total;i++){
  auto&z=zed[i];nearMe=mn(nearMe,len(z.p.x-player.x,z.p.z-player.z));run+=z.going>3.3f;
  for(int j=0;j<i;j++)nearPair=mn(nearPair,size(z.p-zed[j].p));
 }
 fast=mx(fast,run);
}
for(int i=0;i<total;i++)if(size(origin[i]-zed[i].p)<2){
 auto&z=zed[i];++stuck;printf("STALLED %d at %.1f %.1f %.1f mood %d pace %.1f goal %.1f %.1f\n",i,z.p.x,z.p.y,z.p.z,int(z.mind.mood),z.pace,z.mind.goal.x,z.mind.goal.z);
}
std::sort(costs.begin(),costs.end());
printf("10s sprint: CPU median %.3f p95 %.3f ms, %.0f running, %d stuck, closest pair %.3f m, player %.3f m\n",costs[300],costs[570],fast,stuck,nearPair,nearMe);
expect(nearPair>.48f&&nearMe>.96f&&!stuck&&fast>=35,"spacing and progress");
int styles[5]={},caught=0,down=0;float low=9,drift=0;
for(int i=0;i<total;i++){
 auto&z=zed[i];styles[horde::gaitOf(z)]++;
 if(z.slip.times)(z.slip.down?down:caught)++;
}
printf("gaits %d/%d/%d/%d/%d, %d recovered steps, %d falls\n",styles[0],styles[1],styles[2],styles[3],styles[4],caught,down);
expect(*std::min_element(styles,styles+5)>0,"all five running styles");
horde::clear();
auto*runner=spawn(player.x+5,player.z);runner->away=5;runner->mind.mood=horde::Hunt;
runner->mind.prone=runner->mind.rise=0;runner->s=horde::Chase;runner->going=4;
for(bool full:{false,true}){
 horde::trip(*runner,full);expect(runner->slip.time==0,"trip accepted");
 low=9;
 for(int f=0;f<108;f++){
  horde::footing(*runner,1/60.f,0,0);horde::pose(*runner,1/60.f);
  low=mn(low,runner->b[horde::Head].p.y-runner->p.y);
  for(int i=1;i<horde::bonesN;i++){
   int a=horde::parent[i];float dist=size(runner->b[i].p-runner->b[a].p);
   drift=mx(drift,absf(dist-size(runner->J[i]-runner->J[a])*runner->tall));
  }
 }
 expect(low<(full?1.05f:1.65f)&&runner->slip.time<0&&runner->b[horde::Head].p.y-runner->p.y>1.2f,
   full?"runner falls and regains feet":"toe catch and recovery");
}
expect(drift<.012f,"fall preserves joint lengths");
leave();printf("hunt: %d failed\n",bad);return bad!=0;
