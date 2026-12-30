#include "src/fieldaudio.h"
#include "src/boots.h"
#include "src/music.h" // Offline score previews only
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <thread>
#include <vector>
// The small sounds and the music. Run from the source root.
// Every kind must hold twenty takes that really differ, nothing may clip, the
// calm layer must stay well under the island, and the dark one must be silent
// until it is asked for.
static int bad=0;static void check(bool ok,const char*s){printf("%s %s\n",ok?"PASS":"FAIL",s);if(!ok)bad++;}
static double db(double v){return 20*log10(v+1e-12);}
int main(int argc,char**argv){
 makeWorld();arrive(3);loadField("assets/field");loadBoots("assets/field");
 while(!foley::ready.load())std::this_thread::sleep_for(std::chrono::milliseconds(5));
 const char*names[]={"moss","sand","stone","cave","snow","mud","forest floor","landing","splash","surfacing","creak","rustle","twig","pebble","cloth","lamp on","lamp off","map open","map shut","pin","whoosh","menu tick","menu pick","rifle","pistol","action","sling","magazine out","magazine in","brass","dry click","swing","bullet strike","rack","groan","snarl","cry","flesh","tumble","pale breath","pale hearing","pale hunting","pale hurt","pale dying","the call","a limb","ruby","the break","ak shot","shotgun shot","smg shot"};static_assert(sizeof names/sizeof*names==foley::KeyDown,"a name for every procedural or base kind");check(foley::voices("assets/horde/voices.bin"),"the recorded voices load");check(foley::gunfire("assets/armed/shots.bin"),"the real gunfire loads");
 double worst=0;for(int g=0;g<foley::KeyDown;g++){if(g>=foley::PaleBreath&&g<=foley::PaleCall)continue;double most=0,peak=0;size_t bytes=0;for(int a=0;a<foley::takes;a++){auto&A=foley::bank[g][a];bytes+=A.size()*2;for(short v:A)peak=mx((float)peak,absf(v/32768.f));for(int b=a+1;b<foley::takes;b++){auto&B=foley::bank[g][b];size_t n=A.size()<B.size()?A.size():B.size();double x=0,y=0,z=0;for(size_t i=0;i<n;i++){x+=double(A[i])*B[i];y+=double(A[i])*A[i];z+=double(B[i])*B[i];}most=mx((float)most,(float)fabs(x/sqrt(y*z+1)));}}
  printf("  %-13s 20 takes, likest pair %.2f, peak %.2f, %.0f KB\n",names[g],most,peak,bytes/1024.);if(g<foley::Pin||g==foley::Whoosh)worst=mx((float)worst,(float)most);if(peak>.99||peak<.05)check(false,"levels");}
 check(worst<.80,"no two takes of any step or island sound are alike");
 // A bag never deals the same take twice running and always deals all twenty.
 {foley::Bag b{};RNG r{77};int last=-1;bool ok=true;for(int round=0;round<50;round++){int seen=0;for(int i=0;i<20;i++){int k=b.draw(r);ok&=k!=last;last=k;seen|=1<<k;}ok&=seen==(1<<20)-1;}check(ok,"every take is heard before any comes back");}
 // Walk each kind of ground and note what the boots are given.
 player.volume=.6f;player.fixed=1;auto run=[&](float sec,bool walk,std::vector<short>&out){keys['W']=walk;double t=0;for(int i=0;i<int(sec*60);i++){updateWalk(1.f/60);elapsed+=1.f/60;syncSound(1.f/60,false);short s[1600]={};auto a=std::chrono::steady_clock::now();sound(s,800);fieldMix(s,800);bootsMix(s,800);t+=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count();out.insert(out.end(),s,s+1600);}keys['W']=false;return t/sec;};
 auto rms=[](const std::vector<short>&v){double s=0;for(short x:v)s+=double(x)*x;return sqrt(s/v.size())/32768;};auto top=[](const std::vector<short>&v){int m=0;for(short x:v)m=m>abs(x)?m:abs(x);return m/32768.;};
 menu=0;music::level.store(0);
 struct P{const char*n;int kind;std::function<bool()> go;};
 auto seek=[&](std::function<bool(float,float)> f){RNG r{31};for(int k=0;k<400000;k++){float x=(r.next()-.5f)*7000,z=(r.next()-.5f)*7000;if(ground(x,z)>waterAt(x,z)+.4f&&slopeAt(x,z)<.35f&&!nearTrunk(x,z,1)&&f(x,z)){player.x=x;player.z=z;resetMotion();return true;}}return false;};
 bool heard[foley::Grounds]={};int steps[6]={};(void)steps;
 auto visit=[&](const char*n,std::function<bool(float,float)> f){if(!seek(f)){printf("  no %s here\n",n);return;}int got[8]={};std::vector<short> a;for(int k=0;k<12;k++){int was=foot;run(.75f,true,a);if(foot!=was){int u=foley::under.load();got[u+1]++;if(u>=0)heard[u]=true;}}
  printf("  %-12s recorded %d moss %d sand %d stone %d cave %d snow %d mud %d litter %d   %.1f dB\n",n,got[0],got[1],got[2],got[3],got[4],got[5],got[6],got[7],db(rms(a)));check(top(a)<.999,"does not clip");};
 visit("forest",[](float x,float z){return forest(x,z)>.6f;});visit("beach",[](float x,float z){float h=ground(x,z);return waterAt(x,z)<1&&h<1.8f;});visit("snow",[](float x,float z){return ground(x,z)>640;});visit("high moor",[](float x,float z){float h=ground(x,z);return h>330&&h<430;});visit("meadow",[](float x,float z){return ground(x,z)<90&&ground(x,z)>20&&forest(x,z)<.1f;});
 {auto s=hollows::site[0];player.x=s.x+4;player.z=s.z-52;startBelow=true;resetMotion();std::vector<short> a;int cave=0;for(int k=0;k<12;k++){run(.75f,true,a);cave+=foley::under.load()==foley::Cave;}printf("  cave: %d of 12 readings\n",cave);check(cave>5,"boots know they are in a cave");}
 player.wet=player.rain=1;visit("wet meadow",[](float x,float z){return ground(x,z)<90&&ground(x,z)>20&&forest(x,z)<.1f;});player.wet=player.rain=0;
 check(heard[foley::Litter]&&heard[foley::Sand]&&heard[foley::Snow]&&heard[foley::Mud],"forest, beach, snow and mud each have their own step");
 // A jump and a dive.
 arrive(2);{std::vector<short> a;run(1,false,a);unsigned h=foley::head.load();leap=true;run(2,false,a);check(foley::head.load()>h,"landing makes a sound");}
 // Music alone, then the dark layer.
 arrive(2);std::vector<short> quiet,calm,dark;player.volume=.48f;music::level.store(0);run(30,false,quiet);
 auto solo=[&](float lv,float d,float sec,std::vector<short>&o){static music::Player p;p=music::Player();music::level.store(lv);music::dread(d);p.start();p.playing=d==0;p.sceneLeft=1e6;soundscape::engine.c[soundscape::Gain]=.48f;auto a=std::chrono::steady_clock::now();for(int i=0;i<int(sec*60);i++){short s[1600]={};p.render(s,800);o.insert(o.end(),s,s+1600);}return std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()/sec;};
 double c1=solo(.45f,0,90,calm),c2=solo(.45f,1,90,dark);auto tail=[](std::vector<short>v){return std::vector<short>(v.begin()+v.size()/3,v.end());};calm=tail(calm);dark=tail(dark);
 printf("  island %.1f dB   calm music %.1f dB peak %.1f   dark layer %.1f dB peak %.1f   music cost %.2f%% %.2f%% of a core\n",db(rms(quiet)),db(rms(calm)),db(top(calm)),db(rms(dark)),db(top(dark)),c1*100,c2*100);
 check(rms(calm)>.0006&&db(rms(calm))<db(rms(quiet))-4,"calm music sits under the island");check(rms(dark)>.0006&&top(dark)<.6,"the dark layer works when asked for");
 {std::vector<short> a;static music::Player p;p=music::Player();music::level.store(.45f);music::dread(0);p.start();p.playing=false;p.sceneLeft=1e6;for(int i=0;i<600;i++){short s[1600]={};p.render(s,800);a.insert(a.end(),s,s+1600);}check(rms(a)==0,"and both are silent when neither is wanted");}
 {std::vector<short> a;music::level.store(.45f);menu=0;arrive(3);double c=run(20,true,a);printf("  all sound together costs %.1f%% of a core\n",c*100);check(c<.25,"sound stays cheap");check(top(a)<.999,"nothing clips");}
 // The worst of a fight: a rifle on full automatic, forty of the dead, and the sea.
 {foley::mission=true;arrive(1);music::level.store(.45f);player.volume=.6f;std::vector<short> crowd,gun,all;RNG r{9};auto fight=[&](bool dead,bool shots,std::vector<short>&o){for(int f=0;f<60*8;f++){elapsed+=1.f/60;if(dead&&f%4==0)foley::send(foley::Groan+int(r.next()*2.99f),.55f,.8f+.4f*r.next(),(r.next()-.5f)*24,(r.next()-.5f)*24);if(dead&&f%9==0)foley::send(foley::Tumble,.34f,1,(r.next()-.5f)*12,4);if(shots&&f%4==0)foley::send(foley::ShotRifle,.95f);syncSound(1.f/60,false);short s[1600]={};sound(s,800);fieldMix(s,800);bootsMix(s,800);o.insert(o.end(),s,s+1600);}};fight(true,false,crowd);fight(false,true,gun);fight(true,true,all);
  int flat=0;for(size_t i=2;i<all.size();i++)flat+=abs(all[i])>32700&&all[i]==all[i-2];printf("  the dead %.1f dB, the rifle %.1f dB, both %.1f dB, peak %.3f, %d flattened samples\n",db(rms(crowd)),db(rms(gun)),db(rms(all)),top(all),flat);check(top(all)<.999&&flat<20,"a full fight does not distort");check(rms(crowd)<rms(gun),"the rifle stays above the crowd");}
 {
  unsigned old=foley::bus.shots;short s[1600]={};
  for(int t=0;t<100;t++){
   for(int i=0;i<340;i++)foley::send(foley::Moss,.12f);
   foley::report(foley::ShotRifle,1,1,foley::Room(t%4));
   foley::bus.render(s,800);
  }
  check(foley::gunDrops==0&&foley::bus.shots-old==100,"100 own shots survive 34,000 competing events");
  foley::mission=false;
 }
 check(!music::player_.seeded,"walk and mission audio never started the score player");
 if(argc>1){for(int w=0;w<3;w++){std::vector<short>&v=w==0?calm:w==1?dark:quiet;char n[300];snprintf(n,300,"%s/%s.pcm",argv[1],w==0?"calm":w==1?"dark":"island");FILE*f=fopen(n,"wb");fwrite(v.data(),2,v.size(),f);fclose(f);}}
 printf(bad?"%d FAILED\n":"All sounds pass\n",bad);return bad!=0;
}
