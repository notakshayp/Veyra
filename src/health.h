#pragma once
// What the machine is doing: heat, clock, load and power of the graphics
// chip. macOS has no public call for these, so the system libraries that hold
// them are opened by name and every part is optional: whatever is missing is
// simply not shown. Nothing here needs special rights or leaves this Mac.
// Read on a thread of its own, once a second, and only while it is on show.
#import <Foundation/Foundation.h>
#include <IOKit/IOKitLib.h>
#include <dlfcn.h>
#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <algorithm>
namespace health{
struct Reading{float gpuC=0,cpuC=0,gpuMHz=0,gpuTop=0,gpuBusy=0,gpuW=0,cpuW=0;int state=0;bool power=false,heat=false,clock=false;};
static std::atomic<bool> wanted{false};
static std::atomic<float> cell[9];static std::atomic<int> flags{0};
typedef CFTypeRef Any;
struct Reports{
 CFDictionaryRef(*group)(CFStringRef,CFStringRef,uint64_t,uint64_t,uint64_t);
 void(*merge)(CFDictionaryRef,CFDictionaryRef,CFTypeRef);
 Any(*subscribe)(void*,CFMutableDictionaryRef,CFMutableDictionaryRef*,uint64_t,CFTypeRef);
 CFDictionaryRef(*sample)(Any,CFMutableDictionaryRef,CFTypeRef);
 CFDictionaryRef(*delta)(CFDictionaryRef,CFDictionaryRef,CFTypeRef);
 CFStringRef(*groupOf)(CFDictionaryRef),(*sub)(CFDictionaryRef),(*name)(CFDictionaryRef),(*unit)(CFDictionaryRef),(*stateName)(CFDictionaryRef,int);
 int64_t(*value)(CFDictionaryRef,int),(*residency)(CFDictionaryRef,int);int(*states)(CFDictionaryRef);
 Any sub_=nullptr;CFMutableDictionaryRef chans=nullptr;CFDictionaryRef last=nullptr;double lastAt=0;std::vector<float> mhz;
 bool open(){
  void*h=dlopen("/usr/lib/libIOReport.dylib",RTLD_LAZY);if(!h)return false;bool ok=true;
  auto get=[&](auto&f,const char*n){f=reinterpret_cast<std::decay_t<decltype(f)>>(dlsym(h,n));ok&=f!=nullptr;};
  get(group,"IOReportCopyChannelsInGroup");get(merge,"IOReportMergeChannels");get(subscribe,"IOReportCreateSubscription");get(sample,"IOReportCreateSamples");get(delta,"IOReportCreateSamplesDelta");
  get(groupOf,"IOReportChannelGetGroup");get(sub,"IOReportChannelGetSubGroup");get(name,"IOReportChannelGetChannelName");get(unit,"IOReportChannelGetUnitLabel");get(stateName,"IOReportStateGetNameForIndex");
  get(value,"IOReportSimpleGetIntegerValue");get(residency,"IOReportStateGetResidency");get(states,"IOReportStateGetCount");if(!ok)return false;
  CFDictionaryRef a=group(CFSTR("Energy Model"),nullptr,0,0,0),b=group(CFSTR("GPU Stats"),CFSTR("GPU Performance States"),0,0,0);
  if(!a&&!b)return false;if(a&&b)merge(a,b,nullptr);
  chans=CFDictionaryCreateMutableCopy(nullptr,0,a?a:b);if(a)CFRelease(a);if(b)CFRelease(b);
  CFMutableDictionaryRef out=nullptr;sub_=subscribe(nullptr,chans,&out,0,nullptr);if(out)CFRelease(out);
  clocks();return sub_!=nullptr;
 }
 // The clock steps of the graphics cores, from the power manager's table.
 void clocks(){
  io_iterator_t it;if(IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("AppleARMIODevice"),&it))return;
  io_object_t o;while((o=IOIteratorNext(it))){io_name_t n;IORegistryEntryGetName(o,n);
   if(!strcmp(n,"pmgr")){CFTypeRef d=IORegistryEntryCreateCFProperty(o,CFSTR("voltage-states9"),nullptr,0);
    if(d&&CFGetTypeID(d)==CFDataGetTypeID()){auto p=(const uint32_t*)CFDataGetBytePtr((CFDataRef)d);long c=CFDataGetLength((CFDataRef)d)/8;for(long i=0;i<c;i++)if(p[2*i])mhz.push_back(p[2*i]>50000000?p[2*i]*1e-6f:p[2*i]*1e-3f);}
    if(d)CFRelease(d);}
   IOObjectRelease(o);}
  IOObjectRelease(it);
 }
 void read(Reading&r){
  if(!sub_)return;CFDictionaryRef now=sample(sub_,chans,nullptr);double at=CFAbsoluteTimeGetCurrent();if(!now)return;
  if(last){CFDictionaryRef d=delta(last,now,nullptr);double dt=std::max(.05,at-lastAt);
   CFArrayRef list=d?(CFArrayRef)CFDictionaryGetValue(d,CFSTR("IOReportChannels")):nullptr;
   for(CFIndex i=0;list&&i<CFArrayGetCount(list);i++){auto c=(CFDictionaryRef)CFArrayGetValueAtIndex(list,i);NSString*g=(__bridge NSString*)groupOf(c),*n=(__bridge NSString*)name(c);
    if([g isEqualToString:@"Energy Model"]){NSString*u=(__bridge NSString*)unit(c);double s=[u hasPrefix:@"mJ"]?1e-3:[u hasPrefix:@"uJ"]?1e-6:[u hasPrefix:@"nJ"]?1e-9:0,w=value(c,0)*s/dt;
     if([n isEqualToString:@"GPU Energy"]){r.gpuW=w;r.power=true;}else if([n hasSuffix:@"CPU Energy"]){r.cpuW+=w;r.power=true;}}
    else if([n isEqualToString:@"GPUPH"]){int k=states(c);double all=0,on=0,sum=0;int step=0;for(int q=0;q<k;q++){double v=residency(c,q);NSString*s=(__bridge NSString*)stateName(c,q);all+=v;if([s isEqualToString:@"OFF"]||[s isEqualToString:@"IDLE"]||[s isEqualToString:@"DOWN"])continue;on+=v;if(step<(int)mhz.size())sum+=v*mhz[step];step++;}
     if(all>0&&!mhz.empty()){r.gpuBusy=on/all;r.gpuMHz=on>0?sum/on:0;r.gpuTop=mhz.back();r.clock=true;}}}
   if(d)CFRelease(d);CFRelease(last);}
  last=now;lastAt=at;
 }
};
// Temperature sensors, by the name the chip gives each of them.
struct Heat{
 CFTypeRef client=nullptr;CFArrayRef(*services)(CFTypeRef);CFTypeRef(*event)(CFTypeRef,int64_t,int32_t,int64_t);double(*number)(CFTypeRef,int32_t);CFTypeRef(*property)(CFTypeRef,CFStringRef);
 void open(){
  void*h=dlopen("/System/Library/Frameworks/IOKit.framework/IOKit",RTLD_LAZY);if(!h)return;
  auto create=(CFTypeRef(*)(CFAllocatorRef))dlsym(h,"IOHIDEventSystemClientCreate");auto match=(int(*)(CFTypeRef,CFDictionaryRef))dlsym(h,"IOHIDEventSystemClientSetMatching");
  services=(decltype(services))dlsym(h,"IOHIDEventSystemClientCopyServices");event=(decltype(event))dlsym(h,"IOHIDServiceClientCopyEvent");number=(decltype(number))dlsym(h,"IOHIDEventGetFloatValue");property=(decltype(property))dlsym(h,"IOHIDServiceClientCopyProperty");
  if(!create||!match||!services||!event||!number||!property)return;
  client=create(kCFAllocatorDefault);if(client)match(client,(__bridge CFDictionaryRef)@{@"PrimaryUsagePage":@(0xff00),@"PrimaryUsage":@5});
 }
 void read(Reading&r,std::vector<std::pair<std::string,float>>*all=nullptr){
  if(!client)return;CFArrayRef s=services(client);if(!s)return;float die=0,dies=0,gpu=0,gpus=0;
  for(CFIndex i=0;i<CFArrayGetCount(s);i++){CFTypeRef c=CFArrayGetValueAtIndex(s,i),e=event(c,15,0,0);if(!e)continue;double t=number(e,15<<16);CFRelease(e);
   CFTypeRef p=property(c,CFSTR("Product"));NSString*n=p?(__bridge NSString*)p:@"";if(all)all->push_back({n.UTF8String,(float)t});
   if(t>5&&t<130){if([n containsString:@"GPU"]){gpu=std::max(gpu,(float)t);gpus++;}else if([n containsString:@"tdie"]||[n containsString:@"ACC"]||[n containsString:@"SOC"]){die=std::max(die,(float)t);dies++;}}
   if(p)CFRelease(p);}
  CFRelease(s);if(dies)r.cpuC=die;if(gpus)r.gpuC=gpu;r.heat=dies||gpus;
 }
};
static void keep(const Reading&r){const float v[]={r.gpuC,r.cpuC,r.gpuMHz,r.gpuTop,r.gpuBusy,r.gpuW,r.cpuW,(float)r.state};for(int i=0;i<8;i++)cell[i].store(v[i]);flags=(r.power?1:0)|(r.heat?2:0)|(r.clock?4:0);}
static Reading now(){Reading r;r.gpuC=cell[0];r.cpuC=cell[1];r.gpuMHz=cell[2];r.gpuTop=cell[3];r.gpuBusy=cell[4];r.gpuW=cell[5];r.cpuW=cell[6];r.state=int(cell[7].load());int f=flags;r.power=f&1;r.heat=f&2;r.clock=f&4;return r;}
static std::atomic<bool> live{false};
// One reading a second. Temperatures take longest, so only when on show.
static void start(){
 if(live.exchange(true))return;
 std::thread([]{@autoreleasepool{pthread_setname_np("health");pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
  static Reports a;static Heat h;a.open();bool hot=false;Reading r;a.read(r);
  while(live){usleep(1000000);@autoreleasepool{Reading q;a.read(q);if(wanted){if(!hot){h.open();hot=true;}h.read(q);}q.state=(int)NSProcessInfo.processInfo.thermalState;keep(q);}}}}).detach();
}
}
