#define GL_SILENCE_DEPRECATION
#include <mach/mach.h>
#import <Cocoa/Cocoa.h>
#ifdef VEYRA_RAKT
#include "../rakt/gl.h"
#else
#import <OpenGL/gl3.h>
#endif
#import <AudioToolbox/AudioToolbox.h>
#import <QuartzCore/QuartzCore.h>
#import <ImageIO/ImageIO.h>
#include "game.h"
#ifdef VEYRA_SQUAD
#include "squad/mac.h"
#endif
#include "raid/speech.h"
#include <sstream>
#include "fieldaudio.h"
#include "boots.h"
#include <algorithm>
static NSString *dataFolder;
static NSWindow *mainWin;
// Request consistent scheduling only during a foreground mission. Release
// the activity even if occlusion stops the display link delivering frames.
static void playingActivity(bool playing){
 static id token=nil;
 NSProcessInfo* process=NSProcessInfo.processInfo;
 if(playing&&!token){
  token=[process beginActivityWithOptions:(NSActivityUserInitiatedAllowingIdleSystemSleep|NSActivityLatencyCritical)
                                  reason:@"Real-time gameplay"];
 }else if(!playing&&token){
  [process endActivity:token];token=nil;
 }
}
static bool ready,grabbed;
static AudioQueueRef aq;
static char fullPath[2048];
#ifdef FIELD_TEST
static float cpuMs;
#endif
static void record(NSString*s){
#ifdef FIELD_TEST
 FILE *log=fopen([[dataFolder stringByAppendingPathComponent:@"runtime.log"] fileSystemRepresentation],"a");
 if(log){fprintf(log,"%s\n",[s UTF8String]);fclose(log);}
#endif
}
void fail(const char*m){
 NSString*s=[NSString stringWithUTF8String:m];record(s);
 NSAlert *a=[NSAlert new];[a setMessageText:@"Veyra could not start the renderer"];[a setInformativeText:s];[a runModal];exit(1);
}
static void queueAudio(void*, AudioQueueRef q,AudioQueueBufferRef b){
 sound((short*)b->mAudioData,1024);fieldMix((short*)b->mAudioData,1024);bootsMix((short*)b->mAudioData,1024);b->mAudioDataByteSize=4096;
#ifdef VEYRA_SQUAD
 squad::radio.mix((int16_t*)b->mAudioData,1024);
#endif
#ifdef FIGHT_TEST
 // Keep the unattended benchmark inaudible, after it has done all the mixing.
 memset(b->mAudioData,0,4096);
#endif
 AudioQueueEnqueueBuffer(q,b,0,0);
}
void startAudio(){
 AudioStreamBasicDescription fmt={48000,kAudioFormatLinearPCM,kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked,4,1,4,2,16,0};
 if(AudioQueueNewOutput(&fmt,queueAudio,0,0,0,0,&aq)){record(@"No audio output");return;}
 for(int i=0;i<3;i++){AudioQueueBufferRef b;if(!AudioQueueAllocateBuffer(aq,4096,&b))queueAudio(0,aq,b);}
 record([NSString stringWithFormat:@"audio start %d",AudioQueueStart(aq,0)]);
}
static int vk(NSEvent* e){
 switch(e.keyCode){case 123:return 37;case 124:return 39;case 125:return 40;case 126:return 38;case 53:return 27;case 36:case 76:return 13;case 48:return 9;case 49:return 32;}
 NSString*c=e.charactersIgnoringModifiers.uppercaseString;return c.length?[c characterAtIndex:0]:-1;
}
// The first movement after the mouse is taken can carry the whole way it had
// come across the desk, and would throw the view at the sky.
static double lookAfter=0;static void turnBy(double x,double y){if(CACurrentMediaTime()<lookAfter)return;look(std::max(-420.,std::min(420.,x)),std::max(-420.,std::min(420.,y)));}
#include "pointer.h"
static void cursor(bool hide){
 if(grabbed==hide)return;
 grabbed=hide;lookAfter=CACurrentMediaTime()+.20;
 if(hide){[NSCursor hide];CGAssociateMouseAndMouseCursorPosition(false);}
 else{CGAssociateMouseAndMouseCursorPosition(true);[NSCursor unhide];}
}
#ifndef FIELD_TEST
// Photographs from photo mode go to Pictures/Veyra, named by date and time.
static void writePhoto(const unsigned char* rgba,int w,int h){
 NSMutableData *flip=[NSMutableData dataWithLength:(size_t)w*h*4];
 auto to=(unsigned char*)flip.mutableBytes;
 for(int j=0;j<h;j++)memcpy(to+(size_t)j*w*4,rgba+(size_t)(h-1-j)*w*4,(size_t)w*4);
 NSURL *folder=[[[NSFileManager defaultManager]URLsForDirectory:NSPicturesDirectory inDomains:NSUserDomainMask].firstObject URLByAppendingPathComponent:@"Veyra"];
 NSDateFormatter *f=[NSDateFormatter new];f.locale=[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];f.dateFormat=@"yyyy-MM-dd 'at' HH.mm.ss";
 NSURL *file=[folder URLByAppendingPathComponent:[NSString stringWithFormat:@"Veyra %@.png",[f stringFromDate:[NSDate date]]]];
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
  bool ok=[[NSFileManager defaultManager]createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:nil];
  CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGDataProviderRef from=CGDataProviderCreateWithCFData((__bridge CFDataRef)flip);
  CGImageRef image=CGImageCreate(w,h,8,32,(size_t)w*4,space,(CGBitmapInfo)kCGImageAlphaNoneSkipLast,from,0,false,kCGRenderingIntentDefault);
  CGImageDestinationRef out=ok?CGImageDestinationCreateWithURL((__bridge CFURLRef)file,CFSTR("public.png"),1,0):nullptr;
  if(out){CGImageDestinationAddImage(out,image,0);ok=CGImageDestinationFinalize(out);CFRelease(out);}else ok=false;
  CGImageRelease(image);CGDataProviderRelease(from);CGColorSpaceRelease(space);
  dispatch_async(dispatch_get_main_queue(),^{announce(ok?"Saved in Pictures, Veyra folder":"The photo could not be saved");});
 });
}
#endif
#ifdef FIELD_TEST
void capture(const char*name){
 auto buf=(unsigned char*)malloc(width*height*3);
 glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,buf);
 FILE *f=fopen([[dataFolder stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.ppm",name]]fileSystemRepresentation],"wb");
 if(f){fprintf(f,"P6\n%d %d\n255\n",width,height);for(int j=height-1;j>=0;j--)fwrite(buf+j*width*3,3,width,f);fclose(f);}
 free(buf);
}
#endif
#if defined(FIELD_TEST) && defined(FIELD_REEL)
#include "reel.h"
#endif
#if defined(FIELD_TEST)&&defined(VEYRA_RAKT)
// From the moment a frame reads its input to the moment it reaches the shownAt.
#include <mutex>
static std::mutex glassLock;static std::vector<std::pair<double,double>> shownAt; // when shown, how long after the input
static void onGlass(double at,double late){std::lock_guard<std::mutex> hold(glassLock);shownAt.push_back({at,late});}
static std::vector<float> began,ended;static double readBefore;
static NSString* glassReport(double from){std::lock_guard<std::mutex> hold(glassLock);std::vector<double> l,g;double last=0;for(auto&x:shownAt)if(x.first>from){l.push_back(x.second*1000);if(last)g.push_back((x.first-last)*1000);last=x.first;}
 shownAt.clear();if(g.size()<9)return @"  glass: too few";std::sort(l.begin(),l.end());int twice=0;for(double v:g)twice+=v>20;std::sort(g.begin(),g.end());
 std::sort(began.begin(),began.end());std::sort(ended.begin(),ended.end());size_t c=began.size();
 return [NSString stringWithFormat:@"  glass: gpu began %.1f/%.1f ended %.1f/%.1f after input, %zu shown, input to glass median %.1f p95 %.1f ms, gaps median %.1f p99 %.1f, %d held a refresh too long, clock %.0f MHz busy %.2f, %.1f Mcycles, ease %.2f",c?began[c/2]:0,c?began[c*95/100]:0,c?ended[c/2]:0,c?ended[c*95/100]:0,l.size(),l[l.size()/2],l[l.size()*95/100],g[g.size()/2],g[g.size()*99/100],twice,health::now().gpuMHz,health::now().gpuBusy,frameWork,ease];}
#endif
#if defined(FIELD_TEST) && defined(VEYRA_RAKT) && defined(FIGHT_TEST)
#include "../tools/steady.h"
#include "../tools/fight.h"
#endif
#ifdef VEYRA_RAKT
static CAMetalDisplayLink* glassLink;
// RAKT puts its own surface inside this view. Input stays here.
@interface Field : NSView<NSWindowDelegate,CAMetalDisplayLinkDelegate>
@end
@implementation Field
- (NSView*)hitTest:(NSPoint)p{return [super hitTest:p]?self:nil;}
#define SHOW gpu::submit(true)
#else
@interface Field : NSOpenGLView<NSWindowDelegate>
@end
@implementation Field
#define SHOW [self.openGLContext flushBuffer]
#endif
- (BOOL)acceptsFirstResponder{return YES;}
- (void)resetCursorRects{[self addCursorRect:self.bounds cursor:stonePointer()];}
- (void)keyDown:(NSEvent*)e{
#ifdef VEYRA_SQUAD
 if(squad::keyDown(e))return;
#endif
 if(typing()&&!(e.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagControl))){ // writing a name
  if(e.keyCode==51){uiErase();return;}
  NSString*t=[[e.characters stringByApplyingTransform:NSStringTransformToLatin reverse:NO]stringByApplyingTransform:NSStringTransformStripDiacritics reverse:NO];
  unichar c=t.length?[t characterAtIndex:0]:0;if(c>=32&&c<127){uiText(t.UTF8String);return;}
 }
 if(e.isARepeat)return;
 if(e.keyCode==103||((e.modifierFlags&NSEventModifierFlagCommand)&&e.keyCode==3)){[mainWin toggleFullScreen:nil];return;}
 keyEvent(vk(e),true);
}
- (void)keyUp:(NSEvent*)e{keyEvent(vk(e),false);}
- (void)flagsChanged:(NSEvent*)e{keyEvent(16,e.modifierFlags&NSEventModifierFlagShift);}
- (void)point:(NSEvent*)e phase:(int)phase{
 if(!ready)return;
 NSPoint a=[self convertPoint:e.locationInWindow fromView:nil];
 uiPointer(a.x/self.bounds.size.width,1-a.y/self.bounds.size.height,phase);
}
- (void)mouseMoved:(NSEvent*)e{if(grabbed)turnBy(e.deltaX,e.deltaY);else [self point:e phase:PointMove];}
- (void)mouseDragged:(NSEvent*)e{if(grabbed)turnBy(e.deltaX,e.deltaY);else [self point:e phase:PointDrag];}
// The press that dismisses a menu or takes the cursor never fires.
- (void)mouseDown:(NSEvent*)e{if(!grabbed){[self point:e phase:PointDown];}else if(ready&&raid::on&&raid::loose.on)raid::watchNext();else if(ready&&raid::on&&raid::visionClick()){}else if(ready&&armed::on)armed::trigger(true);}
- (void)mouseUp:(NSEvent*)e{armed::wantFire=false;if(!grabbed)[self point:e phase:PointUp];}
- (void)rightMouseDown:(NSEvent*)e{if(grabbed&&ready)armed::wantAim=armed::on;}
- (void)rightMouseUp:(NSEvent*)e{armed::wantAim=false;}
- (void)rightMouseDragged:(NSEvent*)e{if(grabbed)turnBy(e.deltaX,e.deltaY);}
- (void)scrollWheel:(NSEvent*)e{if(ready&&grabbed&&armed::on){static double last=0;if(e.momentumPhase==NSEventPhaseNone&&fabs(e.scrollingDeltaY)>(e.hasPreciseScrollingDeltas?6:.2)&&e.timestamp-last>.35){last=e.timestamp;armed::swap(1-armed::next_);}return;}if(ready)uiWheel(e.hasPreciseScrollingDeltas?e.scrollingDeltaY*.045f:e.scrollingDeltaY);}
- (void)windowDidResignKey:(NSNotification*)n{playingActivity(false);cursor(false);
#ifdef VEYRA_SQUAD
 squad::scores.held=false;squad::radio.focused=false;squad::radio.pressed=false;
#endif
 memset(keys,0,sizeof keys);armed::wantFire=armed::wantAim=false;walkMode=0;if(ready){if(raid::on&&!menu&&!photo&&!raid::cine&&raid::phase!=raid::Dead)openMenu();saveGame();syncSound(1,true);soundscape::publish(soundscape::Gain,0);}}
- (void)windowWillClose:(NSNotification*)n{cursor(false);if(ready){saveGame();}[NSApp terminate:nil];}
#ifdef VEYRA_RAKT
-(void)metalDisplayLink:(CAMetalDisplayLink*)l needsUpdate:(CAMetalDisplayLinkUpdate*)u{gpu::given=u.drawable;gpu::dueAt=u.targetPresentationTimestamp;
#ifdef FIGHT_TEST
 {static double sum=0;static int n=0;sum+=gpu::dueAt-CACurrentMediaTime();if(++n==600){fprintf(stderr,"handed out %.1f ms before it is due\n",sum/n*1000);fflush(stderr);sum=n=0;}}
#endif
[self updateFrame:l];gpu::given=nil;}
#endif
- (void)drawRect:(NSRect)r{if(ready)[self updateFrame:nil];}
- (void)updateFrame:(id)timer{
 if(!ready)return;
#ifdef VEYRA_RAKT
#ifdef START_TEST
 gpu::dueAt=CACurrentMediaTime();gpu::given=nil; // the check needs no screen: it reads the picture before it would be shown
#else
 if(!gpu::given)return; // only the link hands out pictures
#endif
#endif
 static double last=CACurrentMediaTime();
 health::start();health::wanted=stats==2;
#ifdef FIGHT_TEST
 health::wanted=true;
#endif
 if(quitGame){[mainWin close];return;}
#ifndef FIELD_TEST
 bool background=!mainWin.keyWindow||mainWin.isMiniaturized||!(mainWin.occlusionState&NSWindowOcclusionStateVisible);
 playingActivity(!background&&raid::on&&!menu&&!photo&&!showMap&&!raid::choosing());
#ifdef VEYRA_SQUAD
 squad::radio.focused=!background&&!menu&&squad::inMission;
 if(!squad::connected()&&squad::microphone)squad::stopMic();
#ifndef START_TEST
 if(background&&squad::connected()){cursor(false);return;}
#endif
#endif
#ifdef START_TEST
 background=false;
#endif
 if(background){cursor(false);last=CACurrentMediaTime();return;}
 {bool marks=!menu&&raid::on&&raid::choosing();static bool were=false; // the marks are taken by hand: give the pointer back, in the middle
  if(marks&&!were){cursor(false);NSRect r=[mainWin convertRectToScreen:mainWin.contentView.frame];CGWarpMouseCursorPosition(CGPointMake(NSMidX(r),NSMaxY(NSScreen.screens[0].frame)-(NSMinY(r)+r.size.height*.30)));CGAssociateMouseAndMouseCursorPosition(true);[stonePointer() set];}
  were=marks;cursor(!menu&&!showMap&&!marks);}fullScreen=mainWin.styleMask&NSWindowStyleMaskFullScreen;
#endif
#ifdef VEYRA_RAKT
 double now=gpu::dueAt;float dt=now-last; // from one picture's moment on screen to the next
#else
 double now=CACurrentMediaTime();float dt=now-last;
#endif
#ifndef FIELD_TEST
 if((menu||showMap)&&!raid::droneOn&&!uiMoving()&&dt<.029f&&timer)return;
#endif
 if(dt<.011f&&timer)return;
 last=now;
 // The clock reads a little early or late each refresh, and stepping the
 // walker by those readings makes near grass judder. Step by whole
 // refreshes and pay the difference back slowly.
 if(timer&&dt>.0125f&&dt<.0215f){static float owed=0;owed=clamp(owed+dt-1.f/60,-.01f,.01f);float pay=clamp(owed*.08f,-.0004f,.0004f);dt=1.f/60+pay;owed-=pay;}
#ifndef VEYRA_RAKT
 [self.openGLContext makeCurrentContext];
#endif
 // Cocoa reports layout in points. The back buffer and final UI pass use pixels.
 NSRect pixels=[self convertRectToBacking:self.bounds];
 width=(int)round(pixels.size.width);height=(int)round(pixels.size.height);
 uiDensity=pixels.size.height/mx(1,self.bounds.size.height);
 if(width<16||height<16)return;
#ifdef VEYRA_RAKT
 gpu::resize(width,height);
#endif
#ifdef START_TEST
 { // the real start, from the title to the first shots, with what is on the screen written beside the save
  static int n=0;static double t0=0;n++;auto shot_=[&](const char*w){std::vector<unsigned char> b(size_t(width)*height*4),f(b.size());glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,b.data());for(int j=0;j<height;j++)memcpy(&f[size_t(j)*width*4],&b[size_t(height-1-j)*width*4],width*4);CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(f.data(),width,height,8,width*4,cs,kCGImageAlphaNoneSkipLast);CGImageRef im=CGBitmapContextCreateImage(c);NSURL*u=[NSURL fileURLWithPath:[dataFolder stringByAppendingFormat:@"/start-%s.jpg",w]];CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)u,CFSTR("public.jpeg"),1,0);CGImageDestinationAddImage(d,im,0);CGImageDestinationFinalize(d);CFRelease(d);CGImageRelease(im);CGContextRelease(c);CGColorSpaceRelease(cs);
   int spoken_=0;for(auto&r:foley::spokenReady)spoken_+=r.load();FILE*o=fopen([dataFolder stringByAppendingPathComponent:@"start.txt"].fileSystemRepresentation,"a");fprintf(o,"%-8s t %.1f key %u raid on %d phase %d at %.1f %.1f %.1f hour %.1f pitch %.2f | guns loaded %d out %d now %d hidden %d curtain %d act %d rounds %d shots %d shown %d | gun frames %u | voices ready %d mission sound %d volumes %.2f %.2f %.2f %.2f master %.2f saying %d | horde ready %d cast %d gore %d menu %d\n",w,CACurrentMediaTime()-t0,player.key,raid::on,int(raid::phase),player.x,feet,player.z,player.hour,player.pitch,armed::loaded,armed::on,armed::now,armed::gunHidden_,armed::curtain,int(armed::act),armed::rounds[0],armed::shots,armed::shown(),armed::layersDrawn,spoken_,int(foley::mission.load()),foley::volume[0].load(),foley::volume[1].load(),foley::volume[2].load(),foley::volume[3].load(),player.volume,raid::saying,horde::ready,horde::castN,horde::goreLevel,menu);fclose(o);};
  if(n==1)t0=CACurrentMediaTime();double t=CACurrentMediaTime()-t0;static int stage=0;static bool g_dealt=false;if(menu&&stage>1&&stage<9)closeMenu(); /* another window came to the front */if(raid::on&&raid::phase!=raid::Dead){gifts::self().hp=horde::health=100;}
  if(stage==0&&t>5){shot_("title");cycle(RowWalk,1);stage=1;}else if(stage==1&&t>8){shot_("land");stage=2;}else if(stage==2&&t>18){shot_("beach");armed::wantFire=true;stage=3;}else if(stage==3&&t>18.25){shot_("firing");stage=4;}else if(stage==4&&t>19){armed::wantFire=false;player.yaw+=1.6f;stage=5;}else if(stage==5&&t>22){shot_("around");player.yaw+=1.6f;stage=6;}else if(stage==6&&t>26){shot_("sea");g_dealt=gifts::self().deal();stage=7;}
  else if(stage==7&&(raid::hand.ready()||t>60)){static double t7=0;if(!t7)t7=t; // the pointer is given back over the marks, moves the light, takes one by a click, and is put away again
   static int had=0;static float q=0;if(!q){q=1;had=gifts::self().level;float s_,g_,y_;spread_(s_,g_,y_);int k=gifts::self().offered();float x=ux*.5f+(0-(k-1)*.5f)*g_;uiPointer(x/ux,y_/uy,PointMove);bool lit=raid::hand.focus==0;bool ours=NSCursor.currentCursor==stonePointer();
    FILE*o=fopen([dataFolder stringByAppendingPathComponent:@"start.txt"].fileSystemRepresentation,"a");fprintf(o,"runes    dealt %d choosing %d pointer free %d stone %d first lit %d\n",g_dealt,raid::choosing(),!grabbed,ours,lit);fclose(o);}
   if(t>t7+1){shot_("runes");float s_,g_,y_;spread_(s_,g_,y_);int k=gifts::self().offered();uiPointer((ux*.5f-(k-1)*.5f*g_)/ux,y_/uy,PointDown);FILE*o=fopen([dataFolder stringByAppendingPathComponent:@"start.txt"].fileSystemRepresentation,"a");fprintf(o,"taken    pending %d level %d to %d\n",int(gifts::self().pending),had,int(gifts::self().level));fclose(o);t0=CACurrentMediaTime()-29;stage=8;}}
  else if(stage==8&&t>32&&(!raid::choosing()||t>60)){FILE*o=fopen([dataFolder stringByAppendingPathComponent:@"start.txt"].fileSystemRepresentation,"a");fprintf(o,"after    choosing %d pointer free %d\n",raid::choosing(),!grabbed);fclose(o);shot_("after");t0=CACurrentMediaTime()-32;stage=9;menu=1;turnTo(PageCamera);}
  else if(stage==9&&t>34){shot_("camera");
#ifdef VEYRA_SQUAD
   raid::leave();menu=1;rootPage=PageStart;turnTo(PageStart);cycle(RowHost,1);stage=10;}
  else if(stage==10&&(t>50||(t>40&&squad::room.state==squad::Room::Open))){FILE*o=fopen([dataFolder stringByAppendingPathComponent:@"start.txt"].fileSystemRepresentation,"a");fprintf(o,"lobby    page %d connected %d room %d code %d ways %d staged %d problem %s\n",page,squad::connected(),int(squad::room.state),int(squad::room.code.size()),squad::room.told.count,squad::staged,squad::room.problem?squad::room.problem:"none");fclose(o);shot_("lobby");
#endif
   [NSApp terminate:nil];return;}
 }
#endif
#ifdef FIELD_TEST
 static int lastW=0,lastH=0;
 if(width!=lastW||height!=lastH){lastW=width;lastH=height;record([NSString stringWithFormat:@"Drawable %d x %d pixels",width,height]);
#ifdef VEYRA_RAKT
 record(@(gpu::layout(self).c_str()));
#endif
 }
#endif
#ifdef FIELD_TEST
#ifdef FIELD_REEL
 reelStep();SHOW;return;
#endif
#if defined(FIGHT_TEST) && defined(VEYRA_RAKT)
 if(fightFrame(now,dt)){ready=false;[NSApp terminate:nil];return;}
 SHOW;return;
#endif
 static int frameNo=0;static double start=0;static float worst=0;
 frameNo++;
 if(frameNo==3){menu=0;ttl=0;}
 if(frameNo==6){arrive(1);player.hour=15;}
 if(frameNo==9){arrive(2);player.hour=10.1;}
 if(frameNo==12){arrive(3);player.hour=13.5;}
 if(frameNo==15){arrive(4);player.hour=16.5;}
 if(frameNo==18){arrive(5);player.hour=15.7;}
 if(frameNo==21){arrive(0);player.hour=0.15;player.yaw=0;player.pitch=.25;}
 if(frameNo==24){arrive(1);player.hour=12.5;player.rain=.97;player.preset=3;player.cloud=.98;player.mist=.37;player.wet=1;}
 if(frameNo==27){showMap=1;}
 if(frameNo==30){showMap=0;player=State();arrive(0);player.fixed=1;player.hour=6.84;player.yaw=1.25;player.pitch=-.05;player.cloud=.17;}
 if(frameNo==33){player=State();arrive(0);player.fixed=1;player.grade=5;}
 if(frameNo==36)player.grade=6;
 if(frameNo==39){player=State();arrive(3);player.pitch=-.38f;player.preset=1;player.cloud=.07;}
 if(frameNo==42){player.preset=3;player.cloud=.928;player.rain=1;player.wet=1;player.mist=.28;}
 if(frameNo==45){arrive(1);player.pitch=-.45;}
 if(frameNo==48){arrive(2);player.pitch=-.34;}
 if(frameNo==51){player=State();arrive(4);showMap=1;zoomMap=true;}
 if(frameNo==54){showMap=zoomMap=false;player=State();arrive(0);player.fixed=1;}
 static float durations[1000],gpuTimes[1000],cpuTimes[1000],stageSum[stages];int moment=frameNo-70;
 static float x0,z0;
 if(moment>=0){
  int area=moment/420,step=moment%420;
#ifdef FIELD_LONG
  if(area>=4){
   static float times[5400];static double begin;
   int j=moment-1680;
   if(j==0){arrive(0);player.preset=0;player.fixed=0;keys['W']=true;keys[16]=false;begin=now;}
   if(j>0)times[j-1]=dt;
   if(j==5400){
    std::sort(times,times+5400);
    record([NSString stringWithFormat:@"Continuous 5400 frames at %dx%d, %.3fs, %.2f fps, median %.2fms p95 %.2fms p99 %.2fms worst %.2fms, feet %d, GL %d",rw,rh,now-begin,5400/(now-begin),times[2700]*1000,times[5130]*1000,times[5346]*1000,times[5399]*1000,foot,glGetError()]);
    ready=false;[NSApp terminate:nil];return;
   }
   if(j==1600)player.preset=3;
   if(j==3400)player.preset=1;
   player.yaw=.68+1.3*sin(j*.002f);player.pitch=-.12f+.21f*sin(j*.0031f);
   step=-1;
  }
#endif
  if(step==0){keys['W']=false;keys[16]=false;arrive(area==0?0:area==1?3:area==2?1:2);if(area==2){player.preset=3;player.cloud=.9;player.rain=.96;}else if(area==3){player.preset=1;player.rain=0;player.cloud=.18;}}
#ifdef VEYRA_RAKT
  if(step>20){double b,e;memcpy(&b,&gpu::state[16],8);memcpy(&e,&gpu::state[17],8);began.push_back((b-readBefore)*1000);ended.push_back((e-readBefore)*1000);}
  if(step==20)began.clear(),ended.clear();
#endif
  if(getenv("HORDE")){static int was=-1;if(step==0&&was!=area){was=area;if(horde::on)horde::leave();horde::begin();horde::wave=5;horde::phase=horde::Wave_;horde::left_=400;for(int i=0;i<atoi(getenv("HORDE"));i++){float a=horde::any(0,TAU),d=horde::any(6,45);horde::add(player.x+d*sin(a),player.z-d*cos(a),horde::any(2.5f,4.5f));}}horde::health=100;}
  if(getenv("GUN")){if(step==0&&!armed::on)armed::bring(true);if(step==60)armed::trigger(true);if(step==300)armed::trigger(false);armed::wantAim=step>180&&step<300;if(step>=60&&step<300)keys[16]=false;if(step==300)keys[16]=true;}
  if(step==20){start=now;keys['W']=true;keys[16]=true;worst=0;x0=player.x;z0=player.z;}
  if(step>20){worst=mx(worst,dt);durations[step-21]=dt;gpuTimes[step-21]=gpuMs;cpuTimes[step-21]=cpuMs;for(int k=0;k<stages;k++)stageSum[k]+=stageMs[k];}
  if(step==20)for(int k=0;k<stages;k++)stageSum[k]=0;
  if(step==419){
   std::sort(durations,durations+399);std::sort(gpuTimes,gpuTimes+399);std::sort(cpuTimes,cpuTimes+399);
   record([NSString stringWithFormat:@"Scene %d 399 frames at %dx%d, %.2f fps, median %.2fms p95 %.2fms p99 %.2fms worst %.2fms displacement %.2f m, GPU median %.2fms p95 %.2fms, CPU median %.2fms p99 %.2fms max %.2fms, GL %d",area,rw,rh,399/(now-start),durations[199]*1000,durations[379]*1000,durations[395]*1000,worst*1000,len(player.x-x0,player.z-z0),gpuTimes[199],gpuTimes[379],cpuTimes[199],cpuTimes[395],cpuTimes[398],glGetError()]);
   record([NSString stringWithFormat:@"  stages ms: shadow %.2f reflect %.2f land %.2f plants %.2f sky %.2f water %.2f post %.2f",stageSum[0]/399,stageSum[1]/399,stageSum[2]/399,stageSum[3]/399,stageSum[4]/399,stageSum[5]/399,stageSum[6]/399]);
#ifdef VEYRA_RAKT
   record(glassReport(start));
#endif
   if(area==3){
#ifndef FIELD_LONG
    ready=false;[NSApp terminate:nil];return;
#endif
   }
  }
 }
#endif
#if defined(FIELD_TEST) && defined(FIELD_FINE)
 player.quality=2;
#endif
 double cpuStart=CACurrentMediaTime();
#ifdef VEYRA_RAKT
#ifdef FIELD_TEST
 readBefore=gpu::readAt;
#endif
 gpu::readAt=cpuStart;
#endif
 tick(dt);
#ifdef FIELD_TEST
 // Settle the iris on hard test cuts. Normal play adapts continuously.
 if(frameNo<=50&&frameNo%3==0){float zero[4]={};glActiveTexture(GL_TEXTURE0+optics::unit);
 glBindTexture(GL_TEXTURE_2D,optics::history[optics::current]);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_FLOAT,zero);}
#endif
 display();
#ifdef VEYRA_RAKT
 double workSeconds=CACurrentMediaTime()-cpuStart;
#endif
#ifdef FIELD_TEST
#ifndef VEYRA_RAKT
 glFlush();
#endif
 cpuMs=(CACurrentMediaTime()-cpuStart)*1000;
 if(frameNo<=53&&frameNo%3==2){
  const char* tags[]={"menu","coast","beach","lake","forest","pass","scar","night","rain","mapui","dawn","lens","cinema","dry","wet","wetBeach","wetLake","ridgeMap"};
  capture(tags[frameNo/3]);record([NSString stringWithFormat:@"%s : error=%d, grass=%d, pines=%d + %d + %d, stones=%d",tags[frameNo/3],glGetError(),(cover::held[0]+cover::held[1]+cover::held[2]),timber::seen.n[0],timber::planted,0,cover::stones()]);
 }
#endif
 SHOW;
#ifdef VEYRA_RAKT
 pressure.observe(dt,workSeconds,gpu::gpuMs,raid::on&&!raid::cine&&!photo&&!menu&&!showMap&&!worldBusy);
#endif
}
@end
@interface Delegate : NSObject<NSApplicationDelegate>
@property(nonatomic,strong) Field* view;
@end
@implementation Delegate
-(void)applicationDidFinishLaunching:(NSNotification*)n{
#ifdef VEYRA_SQUAD
 squad::setupMac();
#endif
#if defined(VEYRA_COOP_PLAYTEST)
 dataFolder=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Veyra Co-op Playtest"];
 [[NSFileManager defaultManager] createDirectoryAtPath:dataFolder withIntermediateDirectories:YES attributes:nil error:nil];
#elif defined(FIELD_TEST)
 dataFolder=[[[NSBundle mainBundle] bundlePath]stringByDeletingLastPathComponent];
#else
 dataFolder=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Veyra"];
 [[NSFileManager defaultManager] createDirectoryAtPath:dataFolder withIntermediateDirectories:YES attributes:nil error:nil];
#ifdef VEYRA_RAKT
 {// Its own folder. The first launch copies the walk across.
  NSString*from=dataFolder;NSFileManager*f=[NSFileManager defaultManager];dataFolder=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Veyra RAKT"];
  if(![f fileExistsAtPath:dataFolder]){[f createDirectoryAtPath:dataFolder withIntermediateDirectories:YES attributes:nil error:nil];for(NSString*n in @[@"walk.bin"])[f copyItemAtPath:[from stringByAppendingPathComponent:n] toPath:[dataFolder stringByAppendingPathComponent:n] error:nil];}
 }
#endif
#endif
 NSMenu*bar=[NSMenu new];NSMenuItem*app=[NSMenuItem new];[bar addItem:app];[NSApp setMainMenu:bar];NSMenu *sub=[NSMenu new];
 [sub addItemWithTitle:@"Quit Veyra" action:@selector(terminate:) keyEquivalent:@"q"];app.submenu=sub;
 NSRect screen=NSScreen.mainScreen.visibleFrame;
 NSRect box1=NSMakeRect(0,0,mn(screen.size.width-40,1280),mn(screen.size.height-55,768));
 mainWin=[[NSWindow alloc]initWithContentRect:box1 styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 mainWin.title=@"Veyra";
#ifdef VEYRA_RAKT
 mainWin.title=@"Veyra on RAKT";
#ifdef VEYRA_SQUAD
#ifdef VEYRA_COOP_PLAYTEST
 mainWin.title=@"Veyra " VEYRA_VERSION "  ·  Co-op playtest";
#else
 mainWin.title=@"Veyra " VEYRA_VERSION "  ·  The Pale Shore";
#endif
 // Keep the session alive when a display link stops while the host copies a code.
 [NSTimer scheduledTimerWithTimeInterval:1./30. repeats:YES block:^(NSTimer*){
  if(ready&&squad::connected()&&(!mainWin.keyWindow||mainWin.isMiniaturized||
     !(mainWin.occlusionState&NSWindowOcclusionStateVisible))){
   if(squad::inMission&&!worldBusy&&!islandAsked&&!squad::pending)tick(1.f/30);
   else squad::pollSession();
  }
 }];
#endif
#ifdef FIGHT_TEST
 mainWin.title=@"Veyra | The Pale Shore performance test";
#endif
#endif
 mainWin.releasedWhenClosed=NO;mainWin.minSize=NSMakeSize(880,575);
#ifdef VEYRA_RAKT
 self.view=[[Field alloc]initWithFrame:box1];self.view.wantsLayer=YES;mainWin.contentView=self.view;mainWin.delegate=self.view;
#else
 NSOpenGLPixelFormatAttribute attrs[]={NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion4_1Core,NSOpenGLPFADoubleBuffer,NSOpenGLPFAAccelerated,NSOpenGLPFAColorSize,24,NSOpenGLPFADepthSize,24,0};
 NSOpenGLPixelFormat *fmt=[[NSOpenGLPixelFormat alloc]initWithAttributes:attrs];
 if(!fmt)fail("OpenGL 4.1 is required.");
 self.view=[[Field alloc]initWithFrame:box1 pixelFormat:fmt];self.view.wantsBestResolutionOpenGLSurface=YES;mainWin.contentView=self.view;mainWin.delegate=self.view;
#endif
 [mainWin center];mainWin.acceptsMouseMovedEvents=YES;[mainWin makeFirstResponder:self.view];[mainWin makeKeyAndOrderFront:nil];
#ifndef FIELD_TEST
 [NSApp activateIgnoringOtherApps:YES];
#endif
#ifdef VEYRA_RAKT
 gpu::open(self.view);
#else
 [self.view.openGLContext makeCurrentContext];GLint swap=1;[self.view.openGLContext setValues:&swap forParameter:NSOpenGLContextParameterSwapInterval];
#endif
#ifndef FIELD_TEST
 photoWriter=writePhoto;flipScreen=[]{[mainWin toggleFullScreen:nil];};
#endif
 uiCalm=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
 [NSWorkspace.sharedWorkspace.notificationCenter addObserverForName:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification*n){uiCalm=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;}];
 record([NSString stringWithFormat:@"GPU %s, %s",glGetString(GL_RENDERER),glGetString(GL_VERSION)]);
 strcpy(fullPath,[[dataFolder stringByAppendingPathComponent:@"walk.bin"]fileSystemRepresentation]);
 toClipboard=[](const char* t){NSPasteboard* b=NSPasteboard.generalPasteboard;[b clearContents];[b setString:@(t) forType:NSPasteboardTypeString];};
#ifdef FIELD_TEST
 boot("");savePath=nullptr;
#else
#ifdef VEYRA_RAKT
 // Rendering only. Do not change the director's crowd cap or saved tier.
 baseM1=[gpu::device.name isEqualToString:@"Apple M1"];
#endif
 boot(fullPath);
#endif
 surfaceMaps([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"soil"]fileSystemRepresentation]);
 armed::load([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"armed"]fileSystemRepresentation]);
 foley::gunfire([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"armed/shots.bin"]fileSystemRepresentation]);
 {std::string h=[[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"horde"]fileSystemRepresentation];raid::shipFolder=h;horde::load(h);foley::voices(h+"/voices.bin");}
#ifndef FIGHT_TEST
 raid::prepareSpeech(dataFolder);
#else
 raid::loadStudio([NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"horde"]);
#endif
 loadField([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"field"]fileSystemRepresentation]);
 loadBoots([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"field"]fileSystemRepresentation]);
 record([NSString stringWithFormat:@"Recordings active %u / 15",soundscape::fieldMask]);
 record([NSString stringWithFormat:@"Boot bank ready %d",soundscape::hasBoots]);ready=true;
#if !defined(FIELD_REEL) || !defined(FIELD_TEST)
 startAudio();
#endif
#ifdef VEYRA_RAKT
 {gpu::linked=true;CAMetalDisplayLink* link=glassLink=[[CAMetalDisplayLink alloc]initWithMetalLayer:(__bridge CAMetalLayer*)(void*)gpu::state[2]];

#ifdef START_TEST
  [NSTimer scheduledTimerWithTimeInterval:1./60 repeats:YES block:^(NSTimer*t){[self.view updateFrame:t];}];
#else
  link.delegate=self.view;
#endif
  link.preferredFrameLatency=1;link.preferredFrameRateRange=CAFrameRateRangeMake(30,60,60);
  [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
#ifdef FIELD_TEST
  gpu::onGlass=onGlass;
#endif
 }
#else
 if(@available(macOS 14.0,*)){
  CADisplayLink* link=[self.view displayLinkWithTarget:self.view selector:@selector(updateFrame:)];
  link.preferredFrameRateRange=CAFrameRateRangeMake(30,60,60);
  [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
 }else{
  [NSTimer scheduledTimerWithTimeInterval:1./120. target:self.view selector:@selector(updateFrame:) userInfo:nil repeats:YES];
 }
#endif
}
- (void)applicationWillTerminate:(NSNotification*)n{playingActivity(false);cursor(false);
#ifdef VEYRA_RAKT
 [glassLink invalidate];gpu::linked=true;gpu::onGlass=nullptr;
#endif
#ifdef VEYRA_SQUAD
 squad::hosting(false);squad::stopMic();squad::gateway.stop();squad::link.stop();
#endif
if(ready){saveGame();}if(aq)AudioQueueDispose(aq,true);
#ifdef VEYRA_RAKT
 gpu::finish();
#endif
 // All is saved and stopped. Leave at once: the usual way out takes the
 // game's memory apart while the display may still be reporting a last frame,
 // or a world is half made on its own thread.
 fflush(nullptr);_exit(0);
}
@end
int main(){@autoreleasepool{[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];Delegate *d=[Delegate new];NSApp.delegate=d;[NSApp run];(void)d;}}
