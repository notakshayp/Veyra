// What the player hears, taken from the game's own mixer at 48 kHz. No speaker,
// no microphone. Prints level, clipping and how many voices were alive.
using namespace raid;namespace g=gifts;int bad=0;
foley::voices("assets/horde/voices.bin");foley::gunfire("assets/armed/shots.bin");loadField("assets/field");loadBoots("assets/field");while(!foley::ready.load())usleep(10000);
raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);raid::lengthOf=[](int id){return foley::spokenReady[id].load()?foley::spoken[id].size()/48000.f:0.f;};
if(soundscape::fieldMask!=511u){printf("Missing outdoor recording, mask %u\n",soundscape::fieldMask);bad++;}
std::string dir=outDir+"/sound";mkdir(dir.c_str(),0755);
base(1);printf("ids: Tumble %d PaleBreath %d Boom %d Shell %d Rush %d Distant %d Clap %d Creak %d ShotRifle %d Brass %d\n",foley::Tumble,foley::PaleBreath,foley::Boom,foley::Shell,foley::Rush,foley::Distant,foley::Clap,foley::Creak,foley::ShotRifle,foley::Brass);player.volume=.8f;quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;for(auto& d:dens)d.n=0;for(int w=0;w<armed::gunsN;w++)armed::have[w]=true;armed::take(0);armed::rest(.01f);director.start(Calm,900);
std::vector<short> tape;int most_=0;double busy=0,worstBlock=0;int blocks=0;
int pants=0;
auto run=[&](float s,auto each){for(int f=0;f<int(s*60);f++){each(f);g::self().hp=horde::health=100;::tick(1/60.f);
 for(unsigned e=foley::tail.load();e!=foley::head.load();e++){
  int k=foley::line[e%foley::Q].kind;
  if(k>=foley::BreatheSlow&&k<=foley::BreatheFear)pants++;
 }
 short b[1600]={};double t=CACurrentMediaTime();sound(b,800);fieldMix(b,800);bootsMix(b,800);t=(CACurrentMediaTime()-t)*1000;busy+=t;worstBlock=mx(worstBlock,t);blocks++;tape.insert(tape.end(),b,b+1600);int n=0;for(auto& v:foley::bus.v)n+=v.t!=nullptr;most_=std::max(most_,n);}};
auto keep=[&](const char* name){
 int peak=0,flat=0;double e=0;for(size_t i=0;i<tape.size();i++){int v=abs(int(tape[i]));peak=std::max(peak,v);e+=double(v)*v;if(i>4&&v>=32700&&abs(int(tape[i-2]))>=32700)flat++;}
 float rms=20*log10(sqrt(e/mx(1,tape.size()))/32768+1e-9),pk=20*log10(peak/32768.+1e-9);
 FILE* f=fopen((dir+"/"+name+".wav").c_str(),"wb");unsigned n=unsigned(tape.size()*2);auto w4=[&](unsigned v){fwrite(&v,4,1,f);};auto w2=[&](unsigned short v){fwrite(&v,2,1,f);};fwrite("RIFF",1,4,f);w4(36+n);fwrite("WAVEfmt ",1,8,f);w4(16);w2(1);w2(2);w4(48000);w4(192000);w2(4);w2(16);fwrite("data",1,4,f);w4(n);fwrite(tape.data(),2,tape.size(),f);fclose(f);
 printf("%-16s %5.1f s  rms %6.1f dB  peak %5.1f dB  clipped %d  voices %d\n",name,tape.size()/96000.f,rms,pk,flat,most_);bad+=flat>0;tape.clear();most_=0;};
auto none=[](int){};auto hold=[&](int w){horde::clear();for(auto& d:dens)d.n=0;armed::wantFire=false;if(armed::now!=w)armed::take(w);run(3,none);tape.clear();if(armed::now!=w||armed::act!=armed::Rest){bad++;printf("FAIL wanted gun %d, holding %d (act %d)\n",w,armed::now,int(armed::act));}armed::rounds[w]=armed::guns[w].mag;};auto still_=[&]{horde::clear();};
player.volume=.8f;raid::leave();run(1.5f,none);tape.clear();run(4,none);keep("before-the-fight");quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;for(auto& d:dens)d.n=0;for(int w=0;w<armed::gunsN;w++)armed::have[w]=true;armed::take(0);armed::rest(.01f);director.start(Calm,900);run(1.5f,none);tape.clear();
// Every gun: three taps, a burst, a reload.
for(int w=0;w<armed::gunsN;w++){g::wild=w==armed::flame;hold(w);most_=0;run(6.5f,[&](int f){bool a=armed::guns[w].automatic;if(f==10||f==55||f==100)armed::trigger(true);if(f==14||f==59||f==104)armed::wantFire=false;if(f==150)armed::trigger(true);if(a?f==200:f%22==0&&f>150&&f<230)armed::trigger(true);if(f==205||f>230)armed::wantFire=false;if(f==250)armed::reload();});char n[32];snprintf(n,32,"gun-%d-%s",w,armed::guns[w].called);for(char* c=n;*c;c++)if(*c==' ')*c='-';keep(n);}
// The Kiln held for four seconds: is there any seam or repeated grain in it?
hold(armed::flame);printf("holding %s (%d), %d in it\n",armed::guns[armed::now].called,armed::now,armed::rounds[armed::now]);std::map<int,int> heard_;run(5.6f,[&](int f){for(auto& v:foley::bus.v)if(v.t&&v.p<900)heard_[v.kind]++;if(f==100)printf("at 1.7 s: now %d act %d rounds %d want %.2f\n",armed::now,int(armed::act),armed::rounds[armed::now],foley::burners[0].want.load());if(f==20)armed::trigger(true);if(f==255)armed::wantFire=false;});
(void)heard_;
{std::vector<float> env;for(size_t i=96000;i+960<96000*4;i+=960){double e=0;for(int k=0;k<960;k++)e+=double(tape[i+k])*tape[i+k];env.push_back(sqrt(e/960));}double m=0;for(float v:env)m+=v/env.size();double s=0,peak=0;int at=0;for(float v:env)s+=sq(v-m);for(int lag=4;lag<100;lag++){double c=0;for(size_t i=0;i+lag<env.size();i++)c+=(env[i]-m)*(env[i+lag]-m);c/=s;if(c>peak)peak=c,at=lag;}printf("kiln sustain: strongest repeat %.2f at %d ms, level varies %.0f%%\n",peak,at*10,100*sqrt(s/env.size())/m);if(peak>.55){bad++;puts("FAIL the flame repeats itself");}}keep("kiln-hold");
// Cues side by side at the same distance.
int last=-1;run(26,[&](int f){const int cue_[]={foley::HitRock,foley::HitWood,foley::HitSand,foley::Snow,foley::Flesh,foley::HitBone,foley::Kindle,foley::VenomWet,foley::FrostLock,foley::Glass,foley::Suck,foley::Zap,foley::RubyHit,foley::Fold,foley::Hollow_,foley::Surge_,foley::Furnace,foley::Clap,foley::RailCrack,foley::Ping,foley::Scythe,foley::MeteorHit,foley::Stomp_,foley::Latch,foley::ThornTick,foley::RiseUp};int k=f/60;if(k!=last&&k<26){last=k;foley::send(cue_[k],.8f,1,.3f,3,foley::Guns,3);}});keep("cues");
// A crowd, a radio line and four people firing, all at once.
armed::take(armed::flame);armed::have[0]=true;armed::swap(0);run(2,none);g::wild=false;tape.clear();raid::say(raid::Go1,false);director.start(Surge,60);
run(16,[&](int f){if(f==0)for(int i=0;i<60;i++){float a=i*.7f;V3 p=me()+V3{cosf(a)*(12+i*.3f),0,sinf(a)*(12+i*.3f)};if(auto* z=raid::spawn(p.x,p.z)){z->mind.mood=horde::Hunt;z->mind.since=0;z->mind.heard=me();}}
 if(horde::alive<45)for(int i=0;i<4;i++){float a=f*.31f+i*1.7f;V3 p=me()+V3{cosf(a)*13,0,sinf(a)*13};if(auto* z=raid::spawn(p.x,p.z)){z->mind.mood=horde::Hunt;z->mind.since=0;z->mind.heard=me();}} steady(f,7,true);if(f==500){armed::wantFire=false;armed::swap(armed::flame);}if(f==640)printf("  late in the fight: %s (act %d, trigger %d, rounds %d), flame at %.2f\n",armed::guns[armed::now].called,int(armed::act),int(armed::wantFire),armed::rounds[armed::now],foley::burners[0].want.load());if(f%5==0)raid::voice(foley::ShotRifle,me()+V3{4,0,3},.8f);if(f%7==0)raid::voice(foley::ShotSmg,me()+V3{-5,0,2},.8f);if(f%9==0)raid::voice(foley::ShotAk,me()+V3{2,0,-6},.8f);if(f%80==40)foley::send(foley::Boom,.5f,1.2f,2,6);if(f==700)raid::say(raid::Go1,false);});keep("busy-fight");
printf("mixer: mean %.3f ms, worst %.3f ms for 16.7 ms of sound, %u shots dropped\n",busy/blocks,worstBlock,foley::gunDrops);
raid::leave();run(1.2f,none);for(int s_=0;s_<5;s_++){std::map<int,int> k;for(auto& v:foley::bus.v)if(v.t)k[v.kind]++;printf("  +%d s:",s_);for(auto& q:k)printf(" kind %d x%d",q.first,q.second);printf("  burners %.2f %.2f, on %d, hunters %d\n",foley::burners[0].want.load(),foley::burners[1].want.load(),int(raid::on),horde::alive);run(1,none);}tape.clear();run(4,none);bool quiet=true;for(auto& f:foley::burners)quiet&=f.want.load()==0;for(auto& v:foley::bus.v)quiet&=!v.t||v.kind<foley::Grounds||v.kind==foley::Creak||v.kind==foley::Rustle||v.kind==foley::Twig||v.kind==foley::Pebble;keep("after-leaving");printf("%s nothing of the fight is still sounding after leaving\n",quiet?"PASS":"FAIL");bad+=!quiet;
quick=true;raid::begin(7021);quick=false;raid::hush();keys[16]=keys['W']=true;
 run(14,none);keys[16]=keys['W']=false;run(4,none);keep("sprint-recovery");
 printf("Automatic panting events across the sound suite: %d\n",pants);bad+=pants!=0;
 raid::leave();
printf("sounds: %d failed\n",bad);return bad!=0;
