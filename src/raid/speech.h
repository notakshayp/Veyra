#pragma once
// Accept only supplied recordings. Subtitles keep their own reading time
// when a line has no recorded performance.
#import <AudioToolbox/AudioToolbox.h>
namespace raid{
static bool readSound(NSString*path,std::vector<float>&out){
 ExtAudioFileRef f=nullptr;if(ExtAudioFileOpenURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],&f)!=noErr)return false;AudioStreamBasicDescription d{};d.mSampleRate=48000;d.mFormatID=kAudioFormatLinearPCM;d.mFormatFlags=kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked;d.mBitsPerChannel=32;d.mChannelsPerFrame=1;d.mFramesPerPacket=1;d.mBytesPerFrame=d.mBytesPerPacket=4;
 bool ok=ExtAudioFileSetProperty(f,kExtAudioFileProperty_ClientDataFormat,sizeof d,&d)==noErr;out.clear();while(ok&&out.size()<48000*40){float b[4096];AudioBufferList l{};l.mNumberBuffers=1;l.mBuffers[0]={1,sizeof b,b};UInt32 n=4096;if(ExtAudioFileRead(f,&n,&l)!=noErr){ok=false;break;}if(!n)break;out.insert(out.end(),b,b+n);}ExtAudioFileDispose(f);return ok&&out.size()>2000;}
static float radioSample(const foley::Take&v,size_t i){
 return i<v.size()?v[i]*(1.f/32768):0;
}
static void overRadio(std::vector<float>&v,char who,U key){ // a small speaker, a poor line
 float m=1e-6f;for(float x:v)m=mx(m,absf(x));
 if(v.size()<480||m<.00001f){v.clear();return;}
 // Protect the intake of breath and word endings in otherwise quiet takes.
 size_t a=0,b=v.size();while(a<b&&absf(v[a])<.012f*m)a++;while(b>a&&absf(v[b-1])<.012f*m)b--;
 a-=std::min(a,size_t(3600));b=std::min(v.size(),b+5400);v=std::vector<float>(v.begin()+a,v.begin()+b);
 RNG r{hash1(key+7)};auto w=[&]{return r.next()*2-1;};
 if(who=='X'){
  // The mouth sounds familiar. Its reflection arrives before the voice.
  std::vector<float> o(size_t(v.size()*1.10f)+30000,0.f);
  for(int k=0;k<3;k++){
   static const float rate[]={.966f,.841f,1.011f},g[]={1.f,.25f,.15f};
   static const int shift[]={2100,2790,0};
   for(size_t i=shift[k];i<o.size();i++){
    double p=(i-shift[k])*rate[k];size_t q=size_t(p);
    if(q+1>=v.size())break;
    o[i]+=g[k]*(v[q]+(v[q+1]-v[q])*float(p-q));
   }
  }
  for(int e=0;e<7;e++){
   size_t d=size_t(48000*(.049f+.031f*e+.011f*r.next()));float g=.17f*expf(-e*.31f);
   for(size_t i=o.size();i-->d;)o[i]+=g*o[i-d];
  }
  v.swap(o);float z=0;for(float&x:v){z+=.54f*(x-z);x=z;}
 }else if(who!='Y'){
  float lo=0,mid=0,hi=0,high=0,env=.08f,hiss=0;
  float treble=1-expf(-TAU*(who=='F'?5350:4690)/48000),bass=1-expf(-TAU*198/48000);
  size_t lead=4600+int(r.next()*2400),tail=7300;
  const auto&ptt=foley::studio[foley::KeyDown];
  const auto&air=foley::studio[foley::Carrier];
  const auto&release=foley::studio[foley::KeyUp];
  v.insert(v.begin(),lead,0.f);v.insert(v.end(),tail,0.f);
  size_t close=v.size()-tail;size_t skip=size_t(r.next()*air.size());
  float flutter=0,burst=0;
  float keyGain=.11f+.12f*r.next(),endGain=.12f+.10f*r.next();
  float keyRate=.85f+.28f*r.next(),endRate=.91f+.2f*r.next();
  for(size_t i=0;i<v.size();i++){
   float x=v[i]/m;lo+=treble*(x-lo);mid+=treble*(lo-mid);
   hi+=bass*(mid-hi);high+=bass*(hi-high);
   x=.85f*(mid-hi-.21f*(hi-high))+.15f*x;env=mx(absf(x),env*.99991f);
   x=tanhf(x*1.12f/(env*.39f+.60f))*.86f;
   // Squelch gates the receiver bed, never the spoken tail.
   float gate=mn(1,mn(i/820.f,(v.size()-1-i)/1100.f));
   if(r.next()<.00018f)burst=.5f+r.next()*.5f;
   burst*=.994f;hiss+=.50f*(w()-hiss);flutter+=.0012f*(w()-flutter);
   float carrier=air.empty()?0:radioSample(air,(i+skip)%air.size());
   float noise=(.013f+.085f*burst+.035f*absf(flutter))*hiss+.042f*carrier;
   float click=i<lead?keyGain*radioSample(ptt,size_t(i*keyRate))*(1-sm(lead-1100,lead,i)):0;
   if(i>=close)click+=endGain*radioSample(release,size_t((i-close)*endRate));
   // Tiny breaks at the edges differ for every transmission.
   if(i<2000||i>close)noise+=hiss*.11f*expf(-float(i<2000?i:i-close)/1200);
   v[i]=x+gate*(noise+click);
  }
 }
 m=1e-6f;for(float x:v)m=mx(m,absf(x));for(float&x:v)x*=.82f/m;
 for(size_t i=0;i<std::min(size_t(240),v.size());i++){v[i]*=i/240.f;v[v.size()-1-i]*=i/240.f;}
}
static void store(foley::Take&t,const std::vector<float>&v){t.resize(v.size());for(size_t i=0;i<v.size();i++)t[i]=short(32000*clamp(v[i],-1,1));}
static NSString* ownFile(NSString*folder,const char*name){for(NSString*e in @[@"wav",@"aiff",@"aif",@"m4a",@"mp3",@"caf",@"flac"]){NSString*p=[folder stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.%@",name,e]];if([NSFileManager.defaultManager fileExistsAtPath:p])return p;}return nil;}
static void loadStudio(NSString*base){
 using namespace foley;
 struct Asset{int kind;const char*file;};
 static const Asset clips[]={
  {KeyDown,"key"},{Carrier,"air"},{KeyUp,"release"},{MagOut,"out"},{MagIn,"in"},{Bolt,"bolt"},{Rack,"bolt"},
  {PumpGrip,"pump"},{Shell,"shell"},{Brass,"brass"},{HitSand,"sand"},{HitWood,"wood"},{HitRock,"stone"},
  {HitWater,"water"},{Cloth,"cloth"},{Rip,"rip"},{Flesh,"flesh"},{HitBone,"bone"},{Tumble,"thump"},
  {RubyHit,"seam"},{Boom,"boom"},{Island,"groan"},
  {BreatheSlow,"calm"},{BreatheHard,"winded"},{BreatheFast,"exhausted"},{BreatheFear,"afraid"},
  {Effort,"effort"},{Pain,"pain"},{Ache,"ache"},{Recover,"recover"},{BootSand,"bootsand"},{BareSand,"baresand"},
  {BootRock,"bootrock"},{BareRock,"barerock"},{BootGrass,"bootgrass"},{BareGrass,"baregrass"},
  {BootWater,"bootwater"},{FlyRight,"flyR"},{Rush,"rush"},{Distant,"distant"}
 };
 NSString*folder=[base stringByAppendingPathComponent:@"foley"];
 auto get=[&](const char*key,Take&take){
  NSString*path=[folder stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.wav",key]];
  std::vector<float> samples;if(readSound(path,samples))store(take,samples);
 };
 for(auto&a:clips)get(a.file,studio[a.kind]);
 const char*actions[]={"idle","hear","hunt","attack","hurt","die","choke","call"};
 for(int i=0;i<8;i++)for(int j=0;j<castSize[i];j++){
  char key[32];snprintf(key,sizeof key,"%s%d",actions[i],j+1);get(key,cast[i][j]);
 }
 for(int j=0;j<8;j++){
  char key[32];snprintf(key,sizeof key,"pursuit%d",j+1);get(key,pursuit[j]);
  auto&t=pursuit[j];int peak=1;
  for(short x:t)peak=std::max(peak,abs(int(x)));
  float gain=mn(6,24300.f/peak);for(short&x:t)x=short(x*gain);
 }
 castReady.store(true,std::memory_order_release);
}
static void loadCast(NSString*base,NSString*voices){
 NSString*cast=[base stringByAppendingPathComponent:@"radio"];
 for(int id=0;id<linesN;id++)@autoreleasepool{
  NSString*p=voices?ownFile(voices,lines[id].id):nil;if(!p)p=ownFile(cast,lines[id].id);
  std::vector<float> v;if(!p||!readSound(p,v))continue;
  overRadio(v,lines[id].who,id);if(v.size()<480)continue;
  store(foley::spoken[id],v);foley::direct[id]=lines[id].who=='X'||lines[id].who=='Y'||essential(id);foley::spokenReady[id].store(true,std::memory_order_release);
 }
}
static void prepareSpeech(NSString*data){
 NSString*mine=[data stringByAppendingPathComponent:@"Sounds"],*voices=[mine stringByAppendingPathComponent:@"voices"],*things=[mine stringByAppendingPathComponent:@"creatures"];NSFileManager*fm=NSFileManager.defaultManager;for(NSString*p in @[voices,things])[fm createDirectoryAtPath:p withIntermediateDirectories:YES attributes:nil error:nil];
 {NSMutableString*t=[NSMutableString stringWithString:@"Your own sounds for The Pale Shore\n\nPut a recording here and the game uses it in place of the built-in take, from the next start.\nwav, aiff, m4a, mp3, caf or flac, any length up to 40 seconds. No radio effect needed: the game adds it.\n\nvoices/  one file for each line, for example voices/boat1.wav\n\n"];for(auto&l:lines)[t appendFormat:@"  %-9s %s  %s\n",l.id,l.who=='R'?"Rao  ":l.who=='F'?"Finch":l.who=='L'?"Lost ":l.who=='Y'?"Four ":"Stone",l.text];[t appendString:@"\ncreatures/  one or more takes of each noise, numbered, for example creatures/hunt-1.wav, creatures/hunt-2.wav\n\n  breath    left alone\n  hear      it has noticed a sound\n  hunt      it is coming\n  hurt      it is hit\n  die       it dies\n  call      the screamer's alarm\n  rip       a limb comes off\n  ruby      a shot on the stone\n  boom      the stone breaks\n"];[t writeToFile:[mine stringByAppendingPathComponent:@"READ ME.txt"] atomically:YES encoding:NSUTF8StringEncoding error:nil];}
 lengthOf=[](int id){return foley::spokenReady[id].load(std::memory_order_acquire)?foley::spoken[id].size()/48000.f:0.f;};
 std::thread([voices,things]{pthread_setname_np("voices");@autoreleasepool{
  for(int k=0;k<foley::KeyDown-foley::PaleBreath;k++){int n=0;std::vector<float> v;for(int i=1;i<=foley::takes;i++){char name[32];snprintf(name,32,"%s-%d",foley::mine[k],i);NSString*p=ownFile(things,name);if(!p&&i==1)p=ownFile(things,foley::mine[k]);if(!p||!readSound(p,v))continue;float m=1e-6f;for(float x:v)m=mx(m,absf(x));for(float&x:v)x*=.85f/m;store(foley::own_[k][n++],v);}foley::ownN[k].store(n,std::memory_order_release);}
  NSString*base=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"horde"];
  loadStudio(base);loadCast(base,voices);
 }}).detach();}
}
