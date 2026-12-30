#pragma once
// Accept only supplied recordings. Subtitles keep their own reading time
// when a line has no recorded performance.
#import <AudioToolbox/AudioToolbox.h>
namespace raid{
static bool readSound(NSString*path,std::vector<float>&out){
 ExtAudioFileRef f=nullptr;if(ExtAudioFileOpenURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],&f)!=noErr)return false;AudioStreamBasicDescription d{};d.mSampleRate=48000;d.mFormatID=kAudioFormatLinearPCM;d.mFormatFlags=kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked;d.mBitsPerChannel=32;d.mChannelsPerFrame=1;d.mFramesPerPacket=1;d.mBytesPerFrame=d.mBytesPerPacket=4;
 bool ok=ExtAudioFileSetProperty(f,kExtAudioFileProperty_ClientDataFormat,sizeof d,&d)==noErr;out.clear();while(ok&&out.size()<48000*40){float b[4096];AudioBufferList l{};l.mNumberBuffers=1;l.mBuffers[0]={1,sizeof b,b};UInt32 n=4096;if(ExtAudioFileRead(f,&n,&l)!=noErr){ok=false;break;}if(!n)break;out.insert(out.end(),b,b+n);}ExtAudioFileDispose(f);return ok&&out.size()>2000;}
static void overRadio(std::vector<float>&v,char who,U key){ // a small speaker, a poor line
 float m=1e-6f;for(float x:v)m=mx(m,absf(x));size_t a=0,b=v.size();while(a<b&&absf(v[a])<.02f*m)a++;while(b>a&&absf(v[b-1])<.02f*m)b--;v=std::vector<float>(v.begin()+a,v.begin()+b);RNG r{hash1(key+7)};auto w=[&]{return r.next()*2-1;};
 if(who=='X'){ // the stone borrows his voice and gets it nearly right
  std::vector<float> o(size_t(v.size()*1.35f)+48000,0.f);for(int k=0;k<3;k++){static const float rate[]={.80f,.60f,1.19f},g[]={1.f,.8f,.22f};for(size_t i=0;i<o.size();i++){double p=(i-k*900.)*rate[k];if(p<0)continue;size_t q=size_t(p);if(q+1<v.size())o[i]+=g[k]*(v[q]+(v[q+1]-v[q])*float(p-q));}}for(int e=0;e<9;e++){size_t d=size_t(48000*(.031f+.037f*e+.011f*r.next()));float g=.42f*expf(-e*.28f);for(size_t i=o.size();i-->d;)o[i]+=g*o[i-d]*.5f;}v.swap(o);float z=0;for(float&x:v){z+=.35f*(x-z);x=z;}}
 else{float l1=0,l2=0,h1=0,h2=0,env=0;const float lo=1-expf(-TAU*2900/48000),hi=1-expf(-TAU*380/48000);size_t lead=6200,tail=5200;v.insert(v.begin(),lead,0.f);v.insert(v.end(),tail,0.f);for(size_t i=0;i<v.size();i++){float x=v[i]/m;l1+=lo*(x-l1);l2+=lo*(l1-l2);h1+=hi*(l2-h1);h2+=hi*(h1-h2);x=l2-h1-.4f*(h1-h2);env=mx(absf(x),env*.9994f);x=x/(env*.75f+.12f)*.55f;x=tanhf(x*1.9f)*.62f;float open=i<900||i>v.size()-900?0:1;x+=open*.014f*w()+(i%9001<40?.03f*w()*open:0);if(i<1500)x+=.35f*w()*expf(-float(i)/260);if(i>v.size()-3400)x+=.30f*w()*expf(-float(i-(v.size()-3400))/420);v[i]=x;}}
 m=1e-6f;for(float x:v)m=mx(m,absf(x));for(float&x:v)x*=.80f/m;for(int i=0;i<200&&i<int(v.size());i++)v[v.size()-1-i]*=i/200.f;}
static void store(foley::Take&t,const std::vector<float>&v){t.resize(v.size());for(size_t i=0;i<v.size();i++)t[i]=short(32000*clamp(v[i],-1,1));}
static NSString* ownFile(NSString*folder,const char*name){for(NSString*e in @[@"wav",@"aiff",@"aif",@"m4a",@"mp3",@"caf",@"flac"]){NSString*p=[folder stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.%@",name,e]];if([NSFileManager.defaultManager fileExistsAtPath:p])return p;}return nil;}
static void prepareSpeech(NSString*data){
 NSString*mine=[data stringByAppendingPathComponent:@"Sounds"],*voices=[mine stringByAppendingPathComponent:@"voices"],*things=[mine stringByAppendingPathComponent:@"creatures"];NSFileManager*fm=NSFileManager.defaultManager;for(NSString*p in @[voices,things])[fm createDirectoryAtPath:p withIntermediateDirectories:YES attributes:nil error:nil];
 {NSMutableString*t=[NSMutableString stringWithString:@"Your own sounds for The Pale Shore\n\nPut a recording here and the game uses it in place of the built-in take, from the next start.\nwav, aiff, m4a, mp3, caf or flac, any length up to 40 seconds. No radio effect needed: the game adds it.\n\nvoices/  one file for each line, for example voices/boat1.wav\n\n"];for(auto&l:lines)[t appendFormat:@"  %-9s %s  %s\n",l.id,l.who=='R'?"Rao  ":l.who=='F'?"Finch":"Stone",l.text];[t appendString:@"\ncreatures/  one or more takes of each noise, numbered, for example creatures/hunt-1.wav, creatures/hunt-2.wav\n\n  breath    left alone\n  hear      it has noticed a sound\n  hunt      it is coming\n  hurt      it is hit\n  die       it dies\n  call      the screamer's alarm\n  rip       a limb comes off\n  ruby      a shot on the stone\n  boom      the stone breaks\n"];[t writeToFile:[mine stringByAppendingPathComponent:@"READ ME.txt"] atomically:YES encoding:NSUTF8StringEncoding error:nil];}
 lengthOf=[](int id){return foley::spokenReady[id].load(std::memory_order_acquire)?foley::spoken[id].size()/48000.f:0.f;};
 std::thread([voices,things]{pthread_setname_np("voices");@autoreleasepool{
  for(int k=0;k<foley::Kinds-foley::PaleBreath;k++){int n=0;std::vector<float> v;for(int i=1;i<=foley::takes;i++){char name[32];snprintf(name,32,"%s-%d",foley::mine[k],i);NSString*p=ownFile(things,name);if(!p&&i==1)p=ownFile(things,foley::mine[k]);if(!p||!readSound(p,v))continue;float m=1e-6f;for(float x:v)m=mx(m,absf(x));for(float&x:v)x*=.85f/m;store(foley::own_[k][n++],v);}foley::ownN[k].store(n,std::memory_order_release);}
  NSString*cast=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"horde/radio"];
  for(int id=0;id<linesN;id++)@autoreleasepool{
   NSString*p=ownFile(voices,lines[id].id);if(!p)p=ownFile(cast,lines[id].id);
   std::vector<float> v;
   if(p&&readSound(p,v)){
    overRadio(v,lines[id].who,id);store(foley::spoken[id],v);foley::spokenReady[id].store(true,std::memory_order_release);
   }
  }
 }}).detach();}
}
