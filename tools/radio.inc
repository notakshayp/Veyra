// Decode the shipped clips without opening a window or touching player data.
raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);
auto verify=[](const foley::Take&t){
 int peak=0;for(short s:t)peak=std::max(peak,abs(int(s)));
 if(peak<250||peak>=32767||t.size()<2000)fail("bad audio take");
};
int voices=0,fx=0;
for(int i=0;i<raid::linesN;i++){
 for(int j=0;j<i;j++)if(!strcmp(raid::lines[i].id,raid::lines[j].id))fail("duplicate cue");
 if(foley::spokenReady[i]){verify(foley::spoken[i]);++voices;}
}
for(auto&t:foley::pursuit)verify(t);
int throats=8;for(int i=0;i<8;i++)for(int j=0;j<foley::castSize[i];j++){verify(foley::cast[i][j]);++throats;}
for(auto&t:foley::studio)if(!t.empty()){verify(t);++fx;}
printf("%d voiced lines, %d effect mappings, %d creature takes including pursuit\n",voices,fx,throats);
if(voices<92||fx!=40||throats!=83)fail("incomplete sound bank");
auto file=fopen((outDir+"/radio.pcm").c_str(),"wb");if(!file)fail("cannot write audition");
for(int i=0;i<=raid::Dead1;i++)if(!foley::spokenReady[i])fail("missing mission dialogue");
for(int id:{raid::Lab1,raid::Lab2,raid::Lab3,raid::Lab4,raid::Lab5,raid::Lab6,raid::Lab7,raid::Out1,raid::Out2,raid::Out3}){
 const auto&t=foley::spoken[id];verify(t);
 printf("%s %.2f s\n",raid::lines[id].id,t.size()/48000.);
 if(fwrite(t.data(),2,t.size(),file)!=t.size())fail("short recording");
 std::vector<short> pause(19000);
 fwrite(pause.data(),2,pause.size(),file);
}
if(fclose(file))fail("cannot close recording");
if(!foley::gunfire("assets/armed/shots.bin")||!foley::armedReal.load()||!foley::attackLoaded)fail("missing gunfire");
for(auto&gun:foley::real)for(auto&take:gun){
 int peak=0;for(unsigned i=0;i<4800&&i<take.size();++i)peak=mx(peak,abs(int(take[i])));
 if(peak<9000||peak>=32767)fail("gun attack silent or clipped");
}
// Each family contains fewer than 20 distinct takes. A short bank must
// never repeat a padded copy or restart with the last sound it played.
for(int count:foley::uniqueReports){
 if(count<2||count>foley::takes)fail("gun take count");
 RNG random{711};foley::Bag bag;int previous=-1;
 for(int cycle=0;cycle<40;cycle++){
  unsigned used=0;
  for(int i=0;i<count;i++){
   int k=bag.draw(random,count);
   if(k<0||k>=count||k==previous||(used&(1u<<k)))fail("gunshot rotation");
   used|=1u<<k;previous=k;
  }
 }
}
if(getenv("MIXTEST")){
 foley::ready=true;foley::mission=true;soundscape::engine.c[soundscape::Gain]=.65f;
 FILE* mix=fopen((outDir+"/action.pcm").c_str(),"wb");if(!mix)fail("cannot open mix");
 raid::lengthOf=[](int id){return foley::spoken[id].size()/48000.f;};
 raid::hush();raid::say(raid::Lab2);raid::say(raid::Lab6);
 double dialog=0;int calls=0;
 for(int f=0;f<900;f++){
  raid::radio(1.f/60,f>=87&&f<340);
  if(raid::saying==raid::Lab6)calls++;

  if(f%69==0)foley::send(foley::PaleHunt,.62f,1,(f/69)%2?.5f:-.5f,2,foley::Dead,1,0,1,(f/69)%8);
  if(f==210||f==254||f==260||f==266||f==429||f==441||f==453||f==465)
   foley::report(f<429?foley::ShotRifle:f==429?foley::ShotPump:f==441?foley::ShotAk:f==453?foley::ShotPistol:foley::ShotSmg,1.18f,1,foley::Woodland);
  short data[1600]={};foley::bus.render(data,800);
  if(f>10&&f<62)for(auto q:data)dialog+=double(q)*q;
  if(fwrite(data,2,1600,mix)!=1600)fail("short mix");
 }
 if(calls<180||dialog<1e8)fail("Rao lost in the mixer or interrupted by combat");
 if(fclose(mix))fail("cannot close mix");
}
puts("PASS radio");return 0;
