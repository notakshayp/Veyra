// One island, two ways to use it, and nobody's place lost between them.
setbuf(stdout,nullptr);using namespace raid;int bad=0;auto say=[&](bool ok,const char* w){bad+=!ok;printf("%s %s\n",ok?"PASS":"FAIL",w);};
unsetenv("VEYRA_DEVELOPER");base(0);char home[600];snprintf(home,600,"%s/ways.bin",outDir.c_str());for(const char* t:{"",".choices",".worlds"})remove((std::string(home)+t).c_str());savePath=home;worldInline=true;
auto sail=[&]{for(int i=0;i<9&&(islandAsked||worldBusy);i++)::tick(1/60.f);};
firstWalk=true;menu=1;turnTo(PageStart);bool shown=false;for(int r:rowsOf(PageStart))shown|=r==RowMode;printf("start rows %d, first %d, sel %d, developer %d\n",int(rowsOf(PageStart).size()),rowsOf(PageStart)[0],sel,int(developer()));say(!shown&&sel==RowWalk,"the first button lands you; there is nothing to choose");for(int r:rowsOf(PageStart))if(r==RowNew)say(false,"random islands stay out of sight");
smear=true;cycle(RowBlur,1);smear=true;readChoices();say(!smear,"motion blur can be turned off and stays off");cycle(RowBlur,1);recall(false);closeMenu();enterWorld("Veyra");
player.x=player.x+30;player.hour=9.25f;resetMotion();float x=player.x,z=player.z,h=player.hour;player.fixed=1;wayChosen=PaleShore;
V3 first;std::vector<float> fp;auto print=[&]{std::vector<float> v={camp.x,camp.y,camp.z,campYaw,ruby.x,ruby.y,ruby.z,beacon.x,beacon.z,above.y,landing.y,rubyTall};for(auto& p:route.posts){v.push_back(p.pos.x);v.push_back(p.pos.y);v.push_back(p.pos.z);}for(auto& s:seams)v.push_back(s.x),v.push_back(s.y);for(int i=1;i<=trunkCount;i+=97)v.push_back(trunks[i].x),v.push_back(trunks[i].z);v.push_back(float(trunkCount));return v;};
startRaid();for(int i=0;i<4;i++)::tick(1/60.f);say(raid::on&&seed==paleKey,"the mission begins on the same island");fp=print();
bool same=true;for(int i=0;i<3;i++){raid::again();for(int k=0;k<20+i*31;k++)::tick(1/60.f);same&=print()==fp;}say(same,"three restarts move neither beach, stand, stone nor tree");
for(U s:{1u,99u,777777u}){raid::leave();quick=true;raid::begin(s);quick=false;same&=print()==fp;}say(same,"nor do other sessions");
{bool flat=true;for(int w=0;w<armed::gunsN;w++){V3 p=pegPose(w).p;flat&=absf(p.y-ground(p.x,p.z))<.25f&&!nearTrunk(p.x,p.z,.2f)&&waterAt(p.x,p.z)<ground(p.x,p.z);}for(V3 o:{V3{0,0,1.2f},V3{-1.35f,0,1.35f},V3{1.35f,0,1.35f},V3{0,0,3}}){V3 p=atCamp(o);flat&=roomToStand(p.x,p.z);}say(flat,"six weapons and four arrivals have clear, dry ground");}
{bool dry=true;for(auto& p:route.posts)dry&=p.present&&ground(p.pos.x,p.pos.z)>waterAt(p.pos.x,p.pos.z)+.5f&&slopeAt(p.pos.x,p.pos.z)<.3f;say(dry,"three dry, level stands");}
{phase=Crossing;armed::have[0]=true;bool in=true;for(int go=0;go<2;go++){auto way=worthy::ways()[4];(void)way;}for(auto& w:worthy::ways())if(w.site==0&&(w.needs==1||w.needs==7)){if(!worthy::open(w))continue;in&=worthy::passage(0,w.at,false,w.needs>1);in&=worthy::passage(0,w.at,true,w.needs==1);}say(in,"the falls cave can be walked both ways, in and out");
 player.x=ruby.x+6;player.z=ruby.z+1;startBelow=true;resetMotion();::tick(1/60.f);say(underground()&&armed::storm.w==0,"below ground there is no storm in the sky");}
raid::leave();for(int i=0;i<3;i++)::tick(1/60.f);say(!raid::on&&seed==paleKey&&len(player.x-x,player.z-z)<1&&absf(player.hour-h)<.2f,"leaving gives back the same spot and hour");
say(!armed::on&&!horde::alive&&!combatCue()&&!foley::mission.load()&&armed::storm.w==0&&gifts::emberLight==0&&!gifts::running,"and nothing of the fight stays behind");
// Somebody whose walk is on an older island.
if(!simulate){State old=player;old.key=42;sailTo(42,nullptr);sail();float ox=player.x+=0,oz=player.z;snprintf(comingName,28,"Kestrel");say(seed==42,"an older island still opens");size_t n=worlds.size();State kept=worlds.empty()?player:worlds[0].s;
 startRaid();for(int i=0;i<12;i++)::tick(1/60.f);say(raid::on&&seed==paleKey&&worlds.size()==n,"its walker is taken to Veyra for the mission");saveGame();say(worlds[0].s.key==kept.key&&worlds[0].s.x==kept.x,"without touching the older world's save");
 raid::leave();for(int i=0;i<14;i++)::tick(1/60.f);say(seed==42&&len(player.x-ox,player.z-oz)<1.5f&&!raid::on,"and is brought home to it");}
for(const char* t:{"",".choices",".worlds",".worlds.new"})remove((std::string(home)+t).c_str());savePath=nullptr;worldInline=false;
printf("ways: %d failed\n",bad);return bad!=0;
