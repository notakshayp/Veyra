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
base(1);
{
 auto x=player.x,z=player.z,y=feet;
 for(int i=0;i<2;i++){
  Pin door=caveDoor(i);
  float floor;
  expect(door.on&&landingClear(door.x,door.z,door.below,floor),"cave destination is clear");
 }
 expect(player.x==x&&player.z==z&&feet==y,"previewing a cave leaves the player in place");
 const auto&room=hollows::halls[1][0];auto site=hollows::site[1];
 expect(dropPin(site.x+room.u,site.z-room.t)&&pin.below,"a pin in a chamber selects its floor");
 teleport();expect(underground(),"chamber arrival is below the surface");
}
base(1);quick=true;begin();quick=false;hush();armed::take(0);
{
 auto saved=director;bool light=lampOn;
 horde::clear();dens.clear();director.armed=true;director.start(Surge,45);lampOn=true;
 auto*b=spawn(player.x+6,player.z);b->p.y=feet;
 for(int i=0;i<80;i++){ambience(.5f,800);people_(.5f);}
 expect(!hunting&&director.arrivals==saved.arrivals&&b->mind.wake==0,"lamp and surge cannot create an alert");
 V3 last=me();reportAt(last,0);player.z+=8;think(*b,.1f);
 expect(!b->mind.sees&&size(b->mind.heard-last)<1,"a hunter remembers the sound instead of tracking silent movement");
 think(*b,20);expect(b->mind.mood==horde::Listen,"the hunt expires without further contact");
 player.z=last.z;director=saved;lampOn=light;trail={};horde::clear();
 hush();radioRest=0;bool firstLine=react(25);
 hush();expect(!react(30),"leave space between reactions");
 radioRest=0;expect(firstLine&&!react(25),"a repeated event cannot replay a line or its variants");
}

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
 horde::clear();pack(10,me(),100);
 for(auto&z:zed)if(lives(z)){
  at++;if(z.away<35||horde::canSee(z.p.x,z.p.y+2.3f,z.p.z))bad++;
 }
}
printf("checked %d arrivals over twelve bearings\n",at);expect(at>72,"packs arrive beyond the near zone and out of view");
arrive(3);horde::clear();director=Director();director.start(Surge,55);director.cap=110;
int total=0;for(int i=0;i<16&&total<110;i++)total+=pack(int(mn(10,110-total)),me(),100);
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
#ifdef VEYRA_RAKT
{
 FramePressure control;
 auto feed=[&](int n,double seconds,double cpu,double gpu){
  for(int i=0;i<n;i++)control.observe(seconds,cpu,gpu,true);
 };
 feed(120,.033,.005,7);
 expect(!control.shadows&&!control.detail,"late display with low work keeps visual quality");
 feed(25,.022,.005,21);
 expect(control.shadows&&!control.detail,"sustained GPU pressure requests cheaper shadows");
 feed(240,.016,.006,0);
 expect(control.shadows,"missing GPU samples cannot trigger recovery");
 feed(205,.016,.006,7);
 expect(!control.shadows&&!control.detail,"sustained spare capacity restores detail");
 feed(24,.022,.019,9);
 expect(control.detail&&!control.shadows,"CPU pressure biases only distant characters");
 control.observe(.016,.005,8,false);
 expect(!control.shadows&&!control.detail,"leaving the mission clears quality history");
}
#endif
{
 using namespace horde;
 int first=stageRows();bool ok=first==total;
 for(int i=0;i<total;i++)ok=ok&&rowFor[i].now==i&&rowFor[i].previous<0;
 expect(ok,"new spawns have no borrowed motion");
 int saved=total-1;auto old=zed[1].s;
 zed[1].s=Gone;
 int second=stageRows();
 expect(second==first-1&&rowFor[saved].now==saved-1&&rowFor[saved].previous==saved,
  "sparse crowd keeps correct prior rows when a slot disappears");
 zed[1].s=old;zed[1].fresh=true;
 int third=stageRows();
 ok=third==first&&rowFor[saved].previous==saved-1&&rowFor[1].previous<0;
 for(auto row:order)ok=ok&&row.now>=0&&row.now<third&&row.previous<second;
 expect(ok,"reused slot has no ghost and all four render lists are in range");
 size_t was=size_t(2)*most*wideT*16,now=size_t(third)*wideT*16;
 printf("Crowd pose upload %d active: %zu -> %zu bytes/frame, %.1f%% lower. Instance list %zu -> %zu bytes.\n",
        third,was,now,100.-100.*now/was,order.size()*4,order.size()*sizeof(Rows));
 expect(now<was/4,"pose transfers fall by at least 75% at 110 hunters");
 // Exercise all row offsets, including the last slot and an empty frame.
 static Zed oldZed[most];std::copy(zed,zed+most,oldZed);
 for(int i=0;i<most;i++){zed[i]=oldZed[i%total];zed[i].fresh=true;}
 ok=stageRows()==most;
 for(int i=0;i<most-1;i++)zed[i].s=Gone;
 ok=ok&&stageRows()==1&&rowFor[most-1].now==0&&rowFor[most-1].previous==most-1;
 zed[most-1].s=Gone;
 ok=ok&&stageRows()==0&&order.empty();
 std::copy(oldZed,oldZed+most,zed);
 ok=ok&&stageRows()==total&&rowFor[0].previous<0;
 expect(ok,"full, last-slot, empty, then repopulated frames keep valid pose history");
}
int outfits[8]={};bool unique=true;
for(int i=0;i<total;i++){
 auto&z=zed[i];unique&=z.who<3&&z.who>=0&&z.shirt>=0&&z.shirt<8;
 if(unique)outfits[z.shirt]++;
}
expect(unique&&*std::min_element(outfits,outfits+8)>0,"civilian rigs only and all eight shirt colors represented");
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
