// Executed in the actual camera world, including terrain, bodies and movement.
using namespace raid;
if(getenv("SOLO_RUN")){
#include "solo.inc"
}
if(getenv("RUN_ROUTE")){
#include "run-route.inc"
}
int bad=0;
auto expect=[&](bool ok,const char*what){bad+=!ok;printf("%s %s\n",ok?"PASS":"FAIL",what);};
{
 expect(rowsOf(PageMission)==std::vector<int>{RowHard,RowSize,RowSky,RowFriendly,RowBack},"mission settings omit the elemental trial");
 rules::Set oldHost;oldHost.reserved=1;
 expect(!oldHost.valid()&&rules::Set{}.valid(),"a legacy squad cannot turn elemental powers back on");
 if(getenv("SIMULATE")){
  // Changing the optical zoom without rotating must expose the extra trees.
  const float priorLens=photoLens,priorRoll=viewRoll;
  viewRoll=0;photoLens=.46f;
  float tight=timber::horizontalExtent();
  photoLens=1.8f;
  float wide=timber::horizontalExtent();
  viewRoll=.22f;
  float corner=timber::horizontalExtent();
  expect(wide>3*tight&&wide>=photoLens*float(width)/height&&corner>wide,"tree bounds follow zoom and include rolled corners");
  viewRoll=priorRoll;photoLens=priorLens;
  // Generate the same branch layouts used in the distant crown atlas.
  timber::growTreeMeshes();
  float top=0;bool complete=true;int largest=0,mostIndices=0;
  for(int form=0;form<timber::forms;form++)for(auto mesh:{timber::nearMesh+form,timber::midMesh+form}){
   complete&=mesh->count>0&&mesh->count<16000&&mesh->indices<47990;
   largest=std::max(largest,mesh->count);mostIndices=std::max(mostIndices,mesh->indices);
   for(int i=0;i<mesh->indices;i++)complete&=mesh->index[i]<unsigned(mesh->count);
   if(form==4||form==14||form==15)for(int i=0;i<mesh->count;i++)top=mx(top,mesh->v[i].y);
   mesh->count=mesh->indices=0;
  }
  printf("Largest tree mesh %d vertices, maximum %d indices\n",largest,mostIndices);
  expect(complete,"all near and mid tree meshes fit the buffer and have valid indices");
  printf("Pine crown maximum height %.4f\n",top);
  expect(top<=1.02f,"near and middle Scots pines fit the vertical span of the distant atlas");
 }
 if(getenv("SIMULATE")){
  auto prev=player;float clockBefore=elapsed;int count=horde::alive;
  auto saved=horde::zed[0];auto& z=horde::zed[0];z=horde::Zed{};
  int oldMenu=menu;bool mapBefore=showMap,holdBefore=photoHold;menu=0;showMap=false;photoHold=false;
  horde::alive=1;player.x=LX;player.z=LZ+2;
  z.s=horde::Chase;z.p={LX,LH-.35f,LZ};z.going=2.7f;z.phase=.22f;z.mind.leap=-1;
  z.b[horde::LFoot].p=z.p;
  elapsed=15.f;wading();
  bool hit=drops[6][3]>0&&drops[6][0]==LX&&drops[6][1]==LZ&&drops[0][3]==0;
  elapsed+=.5f;z.p.y=LH+.1f;wading();
  expect(hit&&drops[7][3]==0,"wading creates a foot ripple without overwriting player wakes or splashing dry ground");
  z=saved;horde::alive=count;player=prev;elapsed=clockBefore;menu=oldMenu;showMap=mapBefore;photoHold=holdBefore;
  memset(drops,0,sizeof drops);
 }
 const auto savedQuality=player.quality;
 const char* path=savePath;savePath=nullptr;
 player.quality=1;cycle(RowDetail,1);cycle(RowDetail,1);
 expect(player.quality==extremeQuality&&sane(player)&&cover::level()==2,"Extreme is selectable and safe for saved worlds and foliage");
 cycle(RowDetail,1);bool wraps=player.quality==0;cycle(RowDetail,-1);
 expect(wraps&&player.quality==extremeQuality,"Quality wraps both ways between Light and Extreme");
 State badTier=player;badTier.quality=budgetCount;
 expect(!sane(badTier),"Unknown quality levels are rejected");
 expect(extremeScale(2560,1536)==1&&extremeScale(3840,2160)==1&&extremeScale(7680,4320)==.5f,"Extreme uses backing pixels up to the 4K pixel budget");
 expect(canUpscale(1,2560,false)&&!canUpscale(1,1440,false)&&!canUpscale(1,2560,true)&&!canUpscale(extremeQuality,2560,false),"MetalFX bypasses native sizes, photo mode and Extreme");
 expect(spatialWidth(0)<spatialWidth(1)&&spatialWidth(1)<spatialWidth(2),"MetalFX increases input resolution from Light through Fine");
 int tabWas=tab,gradeWas=player.grade;bool cameraWas=cam::wanted;
 tab=TabPicture;auto& options=rowsOf(PageSettings);
 player.grade=5;cycle(RowColour,1);
 expect(player.grade==6&&cam::wanted==cameraWas,"developer colour grades remain independent of body camera");
 if(developer())expect(std::count(options.begin(),options.end(),RowRig)==1&&rowsOf(PageCamera).size()>1,"developer camera menu remains available");
 else{
  expect(options==std::vector<int>{RowScreen,RowDetail,RowSpatial,RowWorn,RowOverlay,RowBlur,RowResetTab,RowBack},"public picture page only exposes basic controls");
  expect(rowsOf(PageCamera).size()==1&&rowsOf(PageLens).size()==1&&rowsOf(PagePicture).size()==1,"camera tuning pages are hidden");
 }
 {
  int original=views::selected;float iron=views::iron;
  bool active=views::engaged;views::engaged=true;
  views::selected=0;cycle(RowMount,-1);
  bool ok=views::selected==views::count-1;int external=0;
  for(int i=0;i<views::count;i++){
   cycle(RowMount,1);ok&=views::selected==i;ok&=views::port()==(i==24&&views::active());
   if(views::rig().back>0)++external;
   if(views::rig().degrees>0)for(float ratio:{1.33f,1.78f,2.4f}){
    views::iron=0;float f=views::lens(ratio);ok&=f>=.37f&&f<=1.32f;
    views::iron=1;ok&=absf(views::lens(ratio)-.568f)<1e-5f;
   }
  }
  expect(ok&&external==8&&views::count==25&&std::count(options.begin(),options.end(),RowMount)==int(developer()),
         "25 camera mounts wrap both ways and converge on the sight lens");
  views::engaged=active;views::selected=original;views::iron=iron;
 }
 {
  auto held=armed::act;float sight=armed::aim;bool wanted=armed::wantAim;
  armed::aim=0;armed::wantAim=false;armed::act=armed::Reloading;
  bool ok=true;
  for(int hz:{30,60,120}){
   cam::Focus motor;float peak=0;
   for(int i=0;i<hz;i++){
    motor.update(1.f/hz,0,0,true);
    peak=mx(peak,motor.value);
    ok&=motor.value>=0&&motor.value<=1;
   }
   ok&=peak>.7f&&motor.value==0;
   motor.update(1.f/hz,0,0,false);
   ok&=motor.value==0;
  }
  cam::Focus motor;
  motor.update(.08f,0,0,true);ok&=motor.value>.3f;
  armed::wantAim=true;motor.update(.016f,0,0,true);
  expect(ok&&motor.value==0,"Port glass settles at 30, 60 and 120 Hz and releases focus on aim");
  armed::wantAim=wanted;armed::aim=sight;armed::act=held;
 }
 {
  auto was=player;auto top=solidTop;
  float eye=eyeHeight,fx=cam::freeX,fy=cam::freeY;
  player.x=LX;player.z=LZ;player.yaw=player.pitch=cam::freeX=cam::freeY=0;
  eyeHeight=ground(LX,LZ)+30;
  solidTop=[](float x,float){return x>player.x+.12f?eyeHeight+1:-1e8f;};
  bool caught=armed::guardRoom()>.95f&&armed::roomAhead()>1.1f;
  solidTop=nullptr;
  expect(caught&&armed::guardRoom()==0,"Fore-end catches a right edge and releases with the centre line clear");
  solidTop=top;player=was;eyeHeight=eye;cam::freeX=fx;cam::freeY=fy;
 }
 player.grade=gradeWas;tab=tabWas;
 bool spatialWas=wantSpatial;wantSpatial=true;cycle(RowSpatial,1);
 expect(wantSpatial,"Extreme retains the previous MetalFX choice");
 wantSpatial=spatialWas;player.quality=savedQuality;savePath=path;
}
{
 armed::Picture slopes{2,1,{1,2,3,4,5,6,7,8}},maps{2,1,{17,18,19,20,21,22,23,24}};
 expect(armed::packWeapon(slopes,maps)&&slopes.px==std::vector<unsigned char>({1,2,17,18,5,6,21,22}),"Weapon packing retains both slopes, roughness and metalness");
 maps.w=1;maps.h=2;
 expect(!armed::packWeapon(slopes,maps),"Mismatched weapon map dimensions fail before upload");
 expect(surfaceMipBias(2560,2560)==0&&surfaceMipBias(0,1)==0&&surfaceMipBias(920,1440)<0&&surfaceMipBias(300,1440)==-.45f,"Detail correction is bounded and disabled at native size");
#ifdef VEYRA_RAKT
 std::vector<gpu::Chunk> pages(6);
 for(auto&c:pages)c.size=4u<<20;
 pages.back().size=12u<<20;
 gpu::recycleUploads(pages);bool oversized=pages.size()==5;
 for(int i=0;i<7;i++){pages.back().used=128;gpu::recycleUploads(pages);}
 expect(oversized&&pages.size()==3&&pages.back().idle==0,"Cold upload pages expire while active pages and two spares survive");
#endif
}
{
 float saved[cam::Dials];memcpy(saved,cam::dial,sizeof saved);
 bool ok=true;
 for(int i=0;i<cam::Looks;i++){
  cam::wear(i);ok&=cam::lookNow()==i;
  for(int j=0;j<cam::Dials;j++)ok&=cam::dial[j]>=cam::knob[j].lo&&cam::dial[j]<=cam::knob[j].hi;
  for(int j=0;j<cam::Fov;j++)ok&=cam::dial[j]==saved[j];
 }
 memcpy(cam::dial,saved,sizeof saved);
 expect(ok,"all body camera presets round trip and preserve movement");
 cam::resetDials();
 expect(cam::lookNow()==cam::defaultLook && cam::dial[cam::Sway]==1.2f &&
  cam::dial[cam::Free]==1.7f && cam::dial[cam::Weight]==2 && cam::dial[cam::Fov]==140,
  "camera reset restores the 140 degree lens and all three handling dials");
 {
  float iron=views::iron;int mount=views::selected;bool active=views::engaged;
  views::selected=views::defaultMount;views::engaged=true;
  bool wide=true,sighted=true,continuous=true;
  for(float r:{4.f/3,1.6f,16.f/9,21.f/9}){
   views::iron=0;float d=r*r/(1+r*r);
   wide&=absf(atanf(bodyProjection(r)*r*wideMap(d))*360/PI-140)<.01f;
   float last=0;
   for(int j=0;j<=100;j++){float x=j*.01f,y=x*wideMap(x*x);continuous&=j==0||y>last;last=y;}
   views::iron=1;float zoom=bodyProjection(r);
   cam::dial[cam::Fov]=125;sighted&=absf(zoom-bodyProjection(r))<.0001f;
   cam::dial[cam::Fov]=140;
  }
  expect(wide&&continuous,"140 degree body camera opens smoothly from 4:3 to 21:9");
  expect(sighted,"aiming restores the previous sight projection");
  views::iron=iron;views::selected=mount;views::engaged=active;
 }
 memcpy(cam::dial,saved,sizeof saved);
 int overlay=cam::overlay;cam::overlay=cam::Footage;
 cycle(RowOverlay,-1);bool off=cam::overlay==cam::Off;
 cycle(RowOverlay,1);
 expect(off&&cam::overlay==cam::Footage&&memcmp(saved,cam::dial,sizeof saved)==0,
  "recording overlay wraps independently of handling and optics");
 cam::overlay=overlay;
}
{
 RNG audit{414};bool ok=true;
 for(int row=0;row<8;row++){
  int n=foley::castSize[row]+(row==2?8:0);
  foley::Player::Rotation rot;int last=-1,prev=-1;
  for(int cycle=0;cycle<80;cycle++){
   unsigned mask=0;
   for(int j=0;j<n;j++){
    int k=rot.next(n,j%8,audit);
    if(k<0||k>=n){ok=false;break;}
    ok&=k!=last&&k!=prev&&!(mask&(1u<<k));prev=last;last=k;mask|=1u<<k;
   }
   ok&=mask==((1u<<n)-1);
  }
 }
 expect(ok,"eight vocal banks exhaust each bag and avoid the previous two takes");
}
#include "motion.inc"
Director test;float still=0,first=0,maxQuiet=0;int bursts=0;
for(int f=0;f<1800*60;f++){
 Beat prev=test.beat;test.tick(1.f/60,f%2700<400?24:90,f/120,850,false,false,true);
 if(test.beat==Build||test.beat==Surge)still=0;else still+=1.f/60;
 maxQuiet=mx(maxQuiet,still);
 if(prev!=test.beat&&prev==Surge){bad+=test.beat!=Relief;bursts++;}
 if(test.beat==Surge&&!first)first=f/60.f;
}
printf("%d surges, first %.2fs, longest quiet %.2fs\n",bursts,first,maxQuiet);
expect(first>0&&first<=36&&bursts>=15&&maxQuiet<=32,"pace, rest and first contact");
{
 int last=0;
 for(int n=1;n<=4;n++){
  Director test;test.soldiers=n;test.start(Surge,44);test.big=true;
  test.observe(.016f,16,1);test.tick(.016f,100,0,150,false,false,true);
  printf("squad %d peak %d hall %d\n",n,test.goal,test.hallGoal());
  expect(test.goal==144+48*(n-1)&&test.goal>last,"more players increase peak crowd");
  last=test.goal;
  for(int i=0;i<400;i++)test.observe(.05f,48,1);
  expect(test.cap<last&&test.cap>=int(.41f*last),"pressure reduces new arrivals");
 }
}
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
 auto old=director;auto mode=rules::now;auto saved=gifts::self();float hp=horde::health;
 rules::now.hard=rules::Normal;director.soldiers=1;
 auto& b=gifts::self();b.hp=100;b.grace=b.shield=0;
 V3 source=me()+V3{1,0,0};
 struckBy(6,source);float firstHit=b.hp;struckBy(6,source);
 expect(firstHit<100&&b.hp==firstHit&&director.struckRest>.2f&&b.regen<2.6f,
        "simultaneous claws deal one hit on solo Normal");
 for(int i=0;i<28;i++)raid::tick(1.f/60);
 struckBy(6,source);
 expect(b.hp==firstHit,"solo recovery still holds just before 480 ms");
 for(int i=0;i<2;i++)raid::tick(1.f/60);
 struckBy(6,source);
 expect(b.hp<firstHit,"another strike can land after the recovery window");
 director.soldiers=2;float before=b.hp;struckBy(6,source);struckBy(6,source);
 expect(before-b.hp>14,"the solo recovery window cannot block squad damage");
 director=old;rules::now=mode;gifts::self()=saved;horde::health=hp;
}
{
 auto saved=director;bool light=lampOn;
 auto mode=rules::now;rules::now.hard=rules::Nightmare;
 float ox=vx,oz=vz;bool held=keys[16],air=airborne;
 vx=7.85f;vz=0;keys[16]=true;airborne=false;
 for(int i=0;i<240;i++)breathe(1.f/60);
 expect(legs()>.99f,"retain the initial four-second escape");
 for(int i=0;i<600;i++)breathe(1.f/60);
 expect(legs()<.65f&&legs()>.55f&&lungs==0,"a held sprint settles to a jog");
 keys[16]=false;vx=0;for(int i=0;i<285;i++)breathe(1.f/60);
 expect(lungs>.99f&&legs()==1,"resting restores sprint reserve");
 keys[16]=held;airborne=air;vx=ox;vz=oz;tired=rested=0;lungs=1;
 // A flanker can extrapolate heard movement but can be wrong-footed.
 Zed probe{};auto&m=probe.mind;probe.p=me()+V3{11,0,0};probe.pace=6;
 m.mood=horde::Hunt;m.on=true;m.charging=true;m.wary=5;m.heard=me();m.since=0;
 for(int i=4;i>=0;i--){if(i<4)m.stepAge=.25f;hearStep(probe,me()+V3{0,0,1.5f*i});}
 tactics(probe,.016f,11,me());auto cut=m.goal;
 expect(m.commit>0&&cut.z<me().z-3,"repeated audible steps lead to a cutoff");
 m.stepAge=.25f;hearStep(probe,me()+V3{1.6f,0,0});
 tactics(probe,.016f,11,me());
 expect(m.steady==1&&size(cut-m.goal)<.01f,"a sharp turn can fool a committed flanker");
 m.since=1;m.heard=me()+V3{0,0,3};m.warning=1;
 think(probe,.016f);
 expect(!m.direct&&m.commit==0&&size(m.goal-m.heard)<.01f,"silent movement leaves only a last known position");
 rules::now=mode;
 horde::clear();dens.clear();director.armed=true;director.start(Surge,45);lampOn=true;
 {
  auto& test=zed[0];auto old=test;
  bool guns=armed::on;armed::on=true;
  V3 eye=armed::eyeAt(),axis{0,0,-1};
  auto probe=[&](){return horde::closeBody(eye,axis);};
  test.s=horde::Chase;test.p=eye-axis;
  for(auto& j:test.b)j.p=test.p;
  expect(probe()==0,"an attacker behind the camera never moves your rifle");
  test.p=eye+axis*.5f;test.b[horde::Chest].p=test.p;
  expect(probe()>.95f,"a close chest shortens the hold");
  test.b[horde::Chest].p=test.p+V3{1,0,0};
  expect(probe()==0,"clear aim beside a passing runner");
  test.b[horde::LHand].p=test.p;
  expect(probe()>.95f,"a hand reaching across the muzzle counts");
  test.s=horde::Lying;expect(probe()==0,"a fallen body releases the hold");
  test=old;armed::on=guns;
 }
 auto*b=spawn(player.x+6,player.z);b->p.y=feet;
 for(int i=0;i<80;i++){ambience(.5f,800);people_(.5f);}
 expect(!hunting&&director.arrivals==saved.arrivals&&b->mind.wake==0,"lamp and surge cannot create an alert");
 V3 last=me();reportAt(last,0);player.z+=8;think(*b,.1f);
 expect(!b->mind.sees&&size(b->mind.heard-last)<1,"a hunter remembers the sound instead of tracking silent movement");
 think(*b,20);expect(b->mind.mood==horde::Hunt,"a hunter keeps searching for at least 20 seconds");
 think(*b,20);expect(b->mind.mood==horde::Listen,"the hunt expires without further contact");
 player.z=last.z;trail={};stepsToPatrol=0;
 for(int i=0;i<40;i++)footNoise(me(),false,true);
 expect(!trail.left&&!stepsToPatrol,"silent steps never summon patrols");
 for(int i=0;i<4;i++)footNoise(me(),true,false);
 expect(trail.left==18,"running draws a pack");
 trail={};reportAt(me(),3);expect(trail.left==24,"one shotgun blast draws a larger response");
 director=saved;lampOn=light;trail={};horde::clear();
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
{
 using namespace horde;
 auto before_=horde::dice;auto mode_=rules::now;rules::now.hard=rules::Nightmare;
 bool roles[5]={};V3 goal[5]{};bool stable=true;
 for(unsigned i=1;i<500;i++){
  Zed probe{};auto&m=probe.mind;probe.p=me()+V3{16,0,0};probe.pace=6;probe.tint=i;probe.age=3;
  m.mood=Hunt;m.on=true;m.wary=9;m.heard=me();m.since=0;m.flank=.73f;
  int role=temperOf(probe);if(roles[role])continue;
  roles[role]=true;
  for(int j=4;j>=0;j--){if(j<4)m.stepAge=.25f;hearStep(probe,me()+V3{0,0,1.5f*j});}
  tactics(probe,.016f,16,me());goal[role]=m.goal;
  stable&=m.commit>0?role==Interceptor||role==Flanker:true;
 }
 for(bool seen:roles)stable&=seen;
 expect(stable&&goal[Interceptor].z<goal[Flanker].z-1.f&&size(goal[Rusher]-me())<.1f&&size(goal[Drifter]-me())>.5f,
   "five stable temperaments with distinct direct, leading, wide and wandering targets");
 if(human){
  int slings=0;bool connected=true,rigid=true,portrait=true;int nearTris=0,otherTris=0,globes=0;
  for(int i=0;i<castN;i++){
   const auto& p=people[i];
   for(auto& l:p.lod){
    connected&=l.ns%3==0&&l.nh%3==0;
    for(int k=l.first;k<l.first+l.ns+l.nh;k++)
     connected&=idx[k]>=unsigned(l.base)&&idx[k]<unsigned(l.base+l.nv);
    (&l==p.lod?nearTris:otherTris)+=(l.ns+l.nh)/3;
   }
   auto& l=p.lod[0];
   int upper=0,lower=0,locks=0,band=0;
   portrait&=p.lipY>.012f&&p.lipY<.039f;
   for(int k=l.base;k<l.base+l.nv;k++){
    const auto& v=vtx[k];
    if(v.u>=8){
     auto m=weightsFor(v,p);
     int sum=0;
     for(int j=0;j<4;j++){sum+=v.share[j];portrait&=v.bone[j]<bonesN;}
     portrait&=sum==255&&!(m.jaw||m.lip||m.brow||m.cheek);
     band++;
    }else if(v.u>=2){
     auto m=weightsFor(v,p);
     portrait&=v.bone[0]==Head&&v.share[0]==255&&std::isfinite(v.x+v.y+v.z);
     if(v.u<3){lower++;portrait&=m.jaw==255;}
     else if(v.u<4){upper++;portrait&=m.jaw==0;}
     else if(v.u<5){locks++;portrait&=m.jaw==0;}
    }
    if(v.u>.58f&&v.u<.74f&&v.v>.37f&&v.v<.52f&&absf(v.y-p.J[Head].y-p.eye.y)<.021f){
     auto w=weightsFor(v,p);rigid&=!(w.jaw||w.lip||w.brow||w.cheek);globes++;
    }
   }
   if(band>=250)slings++;
   portrait&=upper>0&&lower>0&&locks>0;
   for(int j=1;j<4;j++){
    auto &far=p.lod[j];
    for(int k=far.base;k<far.base+far.nv;k++)portrait&=vtx[k].u<2;
   }
  }
  expect(slings==8,"eight fitted slings with normalized skin weights");
  expect(portrait,"all 21 close models have rooted locks and independent dental arches only at the nearest level");
  printf("Cast %d, close triangles %d, remaining levels %d, eye vertices %d\n",castN,nearTris,otherTris,globes);
  expect(connected&&nearTris>0,"body and hair indices stay within each LOD after refining skulls");
  expect(rigid&&globes>castN,"eyelid muscles leave the corneal surface rigid");
  Zed calm{};calm.s=Chase;calm.away=1;calm.age=.92f;calm.tint=23;
  Zed wounded=calm,mirror=calm,distant=calm;
  wounded.kick.power=1;wounded.kick.age=.03f;mirror.tint|=256;distant.away=12;
  for(auto z:{&calm,&wounded,&mirror,&distant})expression(*z,1.f/60);
  expect(wounded.squint>calm.squint+.4f&&wounded.clench>calm.clench+.5f&&
    mirror.curl*calm.curl<0&&distant.squint==0&&distant.curl==0,"impact squeeze, asymmetric curl and far expression cutoff");
  Zed release=wounded;release.kick.age=.145f;release.fresh=true;
  expression(release,1.f/60);
  expect(release.jaw>wounded.jaw+.03f,"jaw releases after the impact compression");
  {
   armed::Bit smoke{},mist{},spark{},remote{};
   spark.kind=remote.kind=1;mist.fluid=remote.fluid=true;
   expect(smoke.material()==0&&spark.material()==1&&mist.material()==16&&
     remote.material()==15&&!remote.leavesMark,"blood has distinct shading and no replicated ground events");
   auto saveDust=armed::dust;auto old=std::move(armed::bits);armed::bits.clear();
   drop_(me(),V3{0,-1,0},.004f);
   expect(armed::bits.size()==1&&armed::bits[0].material()==15&&armed::bits[0].leavesMark,"local droplets retain ground collision");
   armed::bits=std::move(old);armed::dust=saveDust;
  }
  float leastJacobian=1e6f,mostOffset=0;int n=0;bool geometry=true;
  for(int i=0;i<castN;i++){
   const auto& p=people[i];auto a=profile(i);
   for(auto& l:p.lod)for(int k=l.base;k<l.base+l.nv;k++){
    const auto& v=vtx[k];V3 r=V3{v.x,v.y,v.z}-p.J[Head];
    if(absf(r.x)>.115f||r.y<-.07f||r.y>.2f||r.z<.01f)continue;
    auto axis=[&](V3 d){return (sculpt(r+d,a,p.eye)-sculpt(r-d,a,p.eye))*500.f;};
    V3 x=axis({.001f,0,0}),y=axis({0,.001f,0}),z=axis({0,0,.001f});
    leastJacobian=mn(leastJacobian,dot(cross(x,y),z));
    mostOffset=mx(mostOffset,size(sculpt(r,a,p.eye)-r));n++;
   }
   Zed broad{},lean{};broad.who=lean.who=i;broad.body=Brute;lean.body=horde::Tall;
   horde::dice.v=100+i;vary(broad);horde::dice.v=100+i;vary(lean);
   geometry&=broad.sh.shoulders>lean.sh.shoulders*1.15f&&broad.sh.deep>lean.sh.deep*1.10f;
  }
  printf("sampled %d facial points, minimum local determinant %.3f, peak offset %.1f mm\n",n,leastJacobian,mostOffset*1000);
  expect(n>10000&&leastJacobian>.10f&&mostOffset<.025f,"head profiles preserve local orientation at sampled points");
  expect(geometry,"broad and lean builds have different shoulder and torso dimensions on every rig");
 }
 rules::now.hard=rules::Normal;expect(absf(rules::bite()-.92f)<.0001f,"Normal softens incoming strikes by eight percent");
 rules::now.hard=rules::Story;expect(rules::bite()==.55f,"Story damage stays fixed");
 rules::now.hard=rules::Nightmare;expect(rules::bite()==1.5f,"Nightmare damage stays fixed");
 horde::dice=before_;
 {
  auto collide=[](float speed,BuildType type){
   Zed a{},b{};a.mind.on=b.mind.on=true;a.s=b.s=Chase;a.away=5;
   a.body=type;a.phase=.23f;b.v={0,0,-speed};
   shoulderCheck(a,b,{0,0,-1},speed);
   return a.slip;
  };
  auto slow=collide(1,Regular),brush=collide(3,Regular),slam=collide(6,Regular);
  expect(slow.time<0&&brush.time==0&&!brush.down&&slam.down&&slam.shove.z<0&&
         collide(6,Brute).time<0,"shoulder checks distinguish passing, stumbling, falling and a braced brute");
  float worst=0,least=10;
  for(int i=0;i<castN;i++)for(int hand:{-1,1}){
   Zed z{};z.who=i;z.tint=hand>0?4:6;z.mind.on=z.mind.sees=true;z.mind.mood=Hunt;
   z.s=Swipe;z.p=me()+V3{0,0,1.04f};z.away=1.04f;z.yaw=0;z.grab=.9f;vary(z);
   int h=hand>0?LHand:RHand;V3 last;float start=0,end=0;
   for(int k=0;k<=52;k++){
    z.t=k/60.f;z.age=3+z.t;pose(z,1.f/60);z.fresh=false;
    V3 wrist=z.b[h].p;
    if(k==11)start=wrist.x;
    if(k==29)end=wrist.x;
    if(k>0)worst=mx(worst,size(wrist-last));last=wrist;
   }
   least=mn(least,absf(start-end));
  }
  printf("Wrist travel %.3f m min, %.3f m worst frame at 60 Hz\n",least,worst);
  expect(least>.22f&&worst<.25f,"both leading hands sweep across the target without a one-frame snap");
 }
 horde::dice=before_;
 bool valid=true;float peakMotion=0,clearance=100;int heads=0;
 for(int i=0;i<castN;i++){
  Zed z{};z.who=i;z.tint=i+123;z.mind.on=true;z.mind.mood=Hunt;z.p=me()+V3{0,0,-1.3f};z.away=1.3f;z.s=Swipe;
  horde::vary(z);float closed=0,open=0;
  for(int k=0;k<=53;k++){
   z.age=z.t=k/60.f;horde::pose(z,1.f/60);z.fresh=false;
   if(k==0)closed=z.jaw;if(k==21)open=z.jaw;
   for(int b=1;b<bonesN;b++){
    int p=horde::parent[b];
    float error=absf(size(z.b[b].p-z.b[p].p)-size(z.J[b]-z.J[p])*z.tall);
    valid&=error<.003f;
    if(k>0&&b==Head)peakMotion=mx(peakMotion,size(z.b[b].p-z.was[b]));
    z.was[b]=z.b[b].p;
   }
  }
  heads+=open>closed+.11f&&z.jaw<open-.10f;
  if(human){
   z.away=.66f;z.p=me()+V3{0,0,-z.away};z.grab=.44f;
   for(int k=9;k<=31;k++){
    z.age=z.t=k/60.f;horde::pose(z,1.f/60);
    for(int b:{int(LHand),int(RHand)})clearance=mn(clearance,size(z.b[b].p-(me()+V3{0,1.55f,0})));
   }
  }
 }
 if(human)expect(clearance>.20f,"close grapples reach around the camera");
 printf("facial cycles %d/%d, peak single-frame head displacement %.4f m\n",heads,castN,peakMotion);
 expect(valid&&heads==castN&&peakMotion<.14f,"all cast members snarl and release without stretching bones");
 horde::clear();
 int i=horde::add(player.x,player.z-5,6,true);auto& jumper=zed[i];
 jumper.p.y=feet;jumper.mind.on=true;jumper.mind.mood=Hunt;jumper.mind.leap=.351f;
 jumper.mind.heard=me();jumper.mind.goal=me();jumper.mind.want=6;jumper.age=3;
 horde::crowd(.029f);
 expect(size(jumper.mind.leapTo)>6&&jumper.lift>0,"uneven delta crossing 360 ms launches once");
 horde::clear();
 int id=horde::add(player.x,player.z-1.32f,6,true);auto& victim=zed[id];
 victim.mind.on=victim.mind.sees=true;victim.mind.mood=Hunt;victim.mind.want=6;
 victim.p.y=feet;victim.s=Swipe;victim.age=3;victim.t=.21f;victim.stun=.22f;
 victim.body=Regular;victim.v={};victim.mind.leap=-1;
 horde::reactToHit(victim,Chest,victim.b[Chest].p,{0,0,-1},1.f);
 {
  auto sample=[&](int b,float age){
   Zed copy=victim;copy.kick={};copy.yaw=0;
   reactToHit(copy,b,copy.b[Chest].p,{0,0,-1},1);
   copy.kick.age=age;pose(copy,0,true);return copy;
  };
  Zed left=sample(LFore,.11f),right=sample(RFore,.11f),settled=sample(LFore,.46f);
  Zed low=sample(LCalf,.08f),high=sample(Chest,.08f),rest=sample(RFore,.46f);
  expect(size(left.b[LHand].p-right.b[LHand].p)>.12f&&size(left.b[RHand].p-right.b[RHand].p)>.12f,
    "left and right arm impacts break different reaches");
  expect(size(high.b[Head].p-low.b[Head].p)>.09f&&low.leftKnee,"leg hit buckles below the chest reaction");
  expect(size(settled.b[LHand].p-rest.b[LHand].p)<.001f,"both arms leave the hit layer cleanly");
 }
 float startZ=victim.p.z;
 for(int k=0;k<9;k++){horde::crowd(1.f/60);victim.kick.age+=1.f/60;}
 printf("mid-swing pushback %.3f m\n",startZ-victim.p.z);
 expect(victim.p.z<startZ-.12f&&victim.p.z>startZ-.33f,"a hit displaces a striking attacker through ordinary movement");
 horde::clear();horde::dice=before_;rules::now=mode_;
}
if(getenv("RING_TEST")){
 for(int moving=0;moving<2;moving++){
  int sides[3]={},far=0;
  for(int i=0;i<32;i++){
   player.yaw=i*TAU/32;vx=moving*6*sinf(player.yaw);vz=-moving*6*cosf(player.yaw);
   director=Director();director.random.v=3291+i;horde::dice.v=186+i;
   horde::clear();pack(12,me(),100);
   for(auto&z:zed)if(lives(z)){
    float d=(z.p.x-player.x)*sinf(player.yaw)-(z.p.z-player.z)*cosf(player.yaw);
    sides[d>z.away*.45f?0:d<z.away*-.45f?2:1]++;far+=z.away>=96;
   }
  }
  printf("%s front %d side %d rear %d distant %d\n",moving?"running":"stopped",sides[0],sides[1],sides[2],far);
 }
 return 0;
}
int at=0;
for(int i=0;i<12;i++){
 player.yaw=i*PI/6;
 horde::clear();pack(10,me(),100);
 for(auto&z:zed)if(lives(z)){
  at++;float wood=0;for(float t=6;t<z.away-2;t+=6)wood+=forest(player.x+(z.p.x-player.x)*t/z.away,player.z+(z.p.z-player.z)*t/z.away)*6;if(z.away<35||(z.away<95&&wood<21&&horde::canSee(z.p.x,z.p.y+2.3f,z.p.z)))bad++; // behind land, behind trees, or far off and climbing out of the ground
 }
}
printf("checked %d arrivals over twelve bearings\n",at);expect(at>72,"packs arrive beyond the near zone and out of view");
arrive(3);horde::clear();director=Director();director.start(Surge,55);director.cap=110;
int total=0;for(int i=0;i<16&&total<110;i++)total+=pack(int(mn(10,110-total)),me(),100);
expect(total==110,"110 active hunters");
if(getenv("FULL_SQUAD")){
 director.soldiers=4;director.observe(.01f,16,1);
 for(int i=0;i<28&&total<director.cap;i++)total+=pack(int(mn(14,director.cap-total)),me(),100);
 expect(total==288,"full squad gets 288 live hunters");
}
int builds[4]={};bool proportions=true;
for(auto& z:zed)if(lives(z)){
 builds[z.body]++;
 float height=(z.J[horde::Head].y+.20f*z.sh.head)*z.tall;
 proportions&=absf(z.hp-horde::maxHealth(z.body)*(1+1.12f*clamp(director.time/850.f+horde::killed/(360.f*director.soldiers))))<.01f&&z.body==horde::buildType(z.tint);
 const float own_=horde::people[z.who].J[horde::Head].y+.20f; // everybody is measured against the person they were
 if(z.body==horde::Tall)proportions&=horde::human?height>own_*1.025f&&height<own_*1.11f:height>=1.919f&&height<=2.041f;
 if(z.body==horde::Brute)proportions&=(horde::human?height>own_*1.03f&&z.sh.shoulders>1.02f:z.sh.shoulders>1.05f&&z.sh.deep>=1.14f)&&z.hp>200;
 if(z.body==horde::Stout)proportions&=z.sh.fat[0]>=(horde::human?.022f:.055f)&&z.hp>150;
}
printf("builds regular %d stout %d tall %d brute %d\n",builds[0],builds[1],builds[2],builds[3]);
expect(proportions&&*std::min_element(builds,builds+4)>0,"four distinct silhouettes and health profiles");
float nearMe=99,nearPair=99,fast=0;int stuck=0;std::vector<float> costs;
V3 origin[horde::most];for(int i=0;i<horde::most;i++)origin[i]=zed[i].p;
for(int f=0;f<600;f++){
 auto start=CACurrentMediaTime();gifts::self().hp=horde::health=100;hunting=0;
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
 if(total==110)expect(now<was/4,"pose transfers fall by at least 75% at 110 hunters");
 else expect(now==size_t(total)*wideT*16&&now<was/3,"one pose row per active full-squad hunter");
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
 auto&z=zed[i];unique&=(horde::human?z.who<horde::castN:z.who<3||z.who==5)&&z.who>=0&&z.shirt>=0&&z.shirt<8;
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
 printf("recovery type %d tall %.2f low %.3f end %.3f time %.2f\n",int(runner->body),runner->tall,low,runner->b[horde::Head].p.y-runner->p.y,runner->slip.time);
 expect(low<(full?1.05f:mx(1.65f,.87f*(runner->b[horde::Head].p.y-runner->p.y)))&&runner->slip.time<0&&runner->b[horde::Head].p.y-runner->p.y>1.2f,
   full?"runner falls and regains feet":"toe catch and recovery");
}
expect(drift<.012f,"fall preserves joint lengths");
// Exercise the solo control path without a window or saved preferences.
{
 auto press=[](int key){keyEvent(key,true);keyEvent(key,false);};
 horde::clear();hush();closeMenu();showMap=0;photo=false;
 wakeUp();press(13);
 expect(!waking()&&!menu&&beamUp>0&&queued==1&&queue_[0]==Lab6,"skip clears the footage and retains Rao's pickup call");
 hush();
#ifdef VEYRA_BLOOD
 auto prior=lengthOf;lengthOf=[](int){return 2.f;};
 telling=Telling();radioRest=0;memset(said,0,sizeof said);
 unsigned mask=0;
 for(int n=0;n<12;n++){
  intercept(7,true,true,false,false);
  if(queued==1&&queue_[0]>=Lost&&queue_[0]<linesN)mask|=1u<<(queue_[0]-Lost);
  hush();radioRest=0;
 }
 intercept(7,true,true,false,false);
 expect(mask==4095&&!queued,"the twelve transmissions give way to silence");
 lengthOf=prior;
#endif
 depart(1);raid::tick(.016f);
 expect(saying==Out1,"extraction audio starts while the helicopter is in flight");
 clock_=1;press(32);raid::tick(.016f);
 expect(menu&&page==PageFallen&&phase==Quiet_,"skip departure into the extraction report");
 cycle(RowAgain,1);expect(!menu&&!cine&&on&&!waking(),"retry immediately after extraction");
 phase=raid::Dead;clock_=1.5f;press(13);raid::tick(.016f);
 expect(menu&&page==PageFallen&&phase==raid::Dead,"skip death without accidentally selecting retry");
 cycle(RowHorde,1);
 expect(!on&&!talking()&&(developer()?!menu:menu&&page==PageStart),"leave a run with radio silent");
}
leave();printf("hunt: %d failed\n",bad);return bad!=0;
