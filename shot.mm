#define COUNTING 1
#include <map>
#include <sys/stat.h>
#include <array>
#include <chrono>
#include <memory>
#include <mach/mach.h>
// Windowless test renderer: screenshots and GPU stage timings, no game window.
// build/shot OUTDIR [--shots a,b,c] [--view name:x,z,yaw,pitch,hour[,preset[,cloud[,rain]]]]
//   [--scout count:seed[:low:high]] random walkable places between two heights, one contact sheet
//   [--film name:frames:seconds] one contact sheet of a still camera over time
//   [--kiln] ready, aim and firing stills from the camp pickup
//   [--bench] [--size WxH] [--quality q] [--settle n] [--crop fx,fy,fw,fh] [--walk name:frames]
// The scene list matches the field test. --crop saves native pixels, 2x enlarged.
#define GL_SILENCE_DEPRECATION
#define FIELD_TEST
#import <Cocoa/Cocoa.h>
#ifdef VEYRA_RAKT
#include <memory>
#include "rakt/gl.h"
#else
#import <OpenGL/gl3.h>
#import <OpenGL/OpenGL.h>
#endif
#import <ImageIO/ImageIO.h>
#include "src/health.h"
#include "src/game.h"
#ifdef VEYRA_SQUAD
#include "src/squad/line.h"
#endif
#include "src/fieldaudio.h"
#include "src/boots.h"
#include "src/music.h" // Offline score previews only
#include "src/raid/speech.h"
#include <algorithm>
#include <string>
#include <vector>
#include <sstream>
void fail(const char*m){fprintf(stderr,"FAIL %s\n",m);exit(1);}
static std::string outDir;static float cropBox[4]={0,0,0,0};
static void save(const std::string& name){
 std::vector<unsigned char> buf(size_t(width)*height*4),flip(size_t(width)*height*4);
 glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);glPixelStorei(GL_PACK_ALIGNMENT,1);
 glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
 for(int j=0;j<height;j++)memcpy(&flip[size_t(j)*width*4],&buf[size_t(height-1-j)*width*4],width*4);
 CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
 auto write=[&](CGImageRef img,const std::string& path,CFStringRef type){
  NSURL *u=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
  CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)u,type,1,0);
  CGImageDestinationAddImage(d,img,(__bridge CFDictionaryRef)@{(__bridge id)kCGImageDestinationLossyCompressionQuality:@.9});
  CGImageDestinationFinalize(d);CFRelease(d);};
 CGContextRef src=CGBitmapContextCreate(flip.data(),width,height,8,width*4,cs,kCGImageAlphaNoneSkipLast);
 CGImageRef full=CGBitmapContextCreateImage(src);
 auto scaled=[&](CGImageRef im,int w,int h,CGInterpolationQuality q){
  CGContextRef c=CGBitmapContextCreate(0,w,h,8,w*4,cs,kCGImageAlphaNoneSkipLast);CGContextSetInterpolationQuality(c,q);
  CGContextDrawImage(c,CGRectMake(0,0,w,h),im);CGImageRef r=CGBitmapContextCreateImage(c);CGContextRelease(c);return r;};
 const int wide=getenv("FULL")?width:1600;CGImageRef small=scaled(full,wide,wide*height/width,kCGInterpolationHigh);write(small,outDir+"/"+name+".jpg",CFSTR("public.jpeg"));CGImageRelease(small);
 if(cropBox[2]>0){
  CGImageRef part=CGImageCreateWithImageInRect(full,CGRectMake(cropBox[0]*width,cropBox[1]*height,cropBox[2]*width,cropBox[3]*height));
  CGImageRef big=scaled(part,2*(int)CGImageGetWidth(part),2*(int)CGImageGetHeight(part),kCGInterpolationNone);
  write(big,outDir+"/"+name+"-crop.jpg",CFSTR("public.jpeg"));CGImageRelease(big);CGImageRelease(part);
 }
 CGImageRelease(full);CGContextRelease(src);CGColorSpaceRelease(cs);
}
// Contact sheet: every tile is one moment, read left to right, top to bottom.
static void sheet(const std::string& name,int count,int columns,std::vector<std::vector<unsigned char>>& tiles,int tw,int th){
 int rows=(count+columns-1)/columns,W=tw*columns,H1=th*rows;std::vector<unsigned char> all(size_t(W)*H1*4,255);
 for(int k=0;k<count;k++)for(int j=0;j<th;j++)memcpy(&all[(size_t(k/columns*th+j)*W+k%columns*tw)*4],&tiles[k][size_t(j)*tw*4],tw*4);
 CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(all.data(),W,H1,8,W*4,cs,kCGImageAlphaNoneSkipLast);CGImageRef im=CGBitmapContextCreateImage(c);
 NSURL*u=[NSURL fileURLWithPath:[NSString stringWithUTF8String:(outDir+"/"+name+".jpg").c_str()]];CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)u,CFSTR("public.jpeg"),1,0);
 CGImageDestinationAddImage(d,im,(__bridge CFDictionaryRef)@{(__bridge id)kCGImageDestinationLossyCompressionQuality:@.9});CGImageDestinationFinalize(d);CFRelease(d);CGImageRelease(im);CGContextRelease(c);CGColorSpaceRelease(cs);
}
static std::vector<unsigned char> grab(int tw,int th){
 std::vector<unsigned char> b(size_t(width)*height*4),t(size_t(tw)*th*4);glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,b.data());
 float x0=cropBox[2]>0?cropBox[0]:0,y0=cropBox[2]>0?cropBox[1]:0,w=cropBox[2]>0?cropBox[2]:1,h=cropBox[2]>0?cropBox[3]:1;
 for(int j=0;j<th;j++)for(int i=0;i<tw;i++){int X0=(x0+w*i/tw)*width,X1=std::max(X0+1,int((x0+w*(i+1)/tw)*width)),Y0=(y0+h*j/th)*height,Y1=std::max(Y0+1,int((y0+h*(j+1)/th)*height));int s[3]={},n=0;
  for(int y=Y0;y<Y1&&y<height;y++)for(int x=X0;x<X1&&x<width;x++){auto*q=&b[(size_t(height-1-y)*width+x)*4];for(int k=0;k<3;k++)s[k]+=q[k];n++;}
  for(int k=0;k<3;k++)t[(size_t(j)*tw+i)*4+k]=s[k]/std::max(1,n);t[(size_t(j)*tw+i)*4+3]=255;}
 return t;
}
static void iris(){ // settle auto exposure at once on a hard cut
 float zero[4]={};glActiveTexture(GL_TEXTURE0+optics::unit);glBindTexture(GL_TEXTURE_2D,optics::history[optics::current]);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_FLOAT,zero);
}
static int quality=1;
static void base(int place){if(raid::on)raid::leave();if(horde::on)horde::leave();armed::man::whole=false;armed::on=armed::still=false;armed::bits.clear();armed::marks.clear();worldBusy=0;islandAsked=0;firstWalk=false;hintLater=false;leavePhoto();player=State();player.quality=quality;player.fixed=1;menu=showMap=0;page=rootPage=PagePause;sel=RowWalk;pin.on=false;pointX=pointY=-1;zoomMap=false;lampOn=false;lampGlow=0;lampKnown=true;ttl=0;walkMode=0;memset(keys,0,sizeof keys);arrive(place);}
static void lamp(){lampOn=true;lampGlow=1;lampYaw=player.yaw;lampPitch=player.pitch;}
static void weather(int preset,float cloud,float rain,float wet,float mist){auto&p=player;if(getenv("WIND"))p.wind=atof(getenv("WIND"));p.preset=preset;p.cloud=cloud;p.rain=rain;p.wet=wet;p.mist=mist;}
static float heldDive=0;
static void under_(float d){heldDive=d;dive=d;submerged=sm(.3f,.56f,d);eyeHeight=restingEye(player.x,player.z)-d;}
static void wade(float depth,float yaw){auto&p=player;for(int i=0;i<4000&&waterAt(p.x,p.z)-relief(p.x,p.z)<depth;i++){p.x+=.1f*sin(yaw);p.z-=.1f*cos(yaw);}resetMotion();}
// The flattest high ground, filled with snow in full sun.
static void snowfield(){
 float best=9;for(float z=-3600;z<3600;z+=16)for(float x=-3600;x<3600;x+=16){if(relief(x,z)<640)continue;float s=slopeAt(x,z);if(s<best){best=s;player.x=x;player.z=z;}}
 player.pitch=-.42f;player.hour=12;weather(1,.03f,0,0,0);resetMotion();
}
#include "tools/steady.h"
static void wantOff(){armed::wantFire=armed::wantAim=false;}
static bool setup(const std::string& n){
 heldDive=0;
 auto&p=player;stats=0;hintLife=0;firstWalk=false;wasMap=false;
 if(n=="menu"){base(0);openMenu();}
 else if(n=="start"||n=="startSettings"||n=="startWorlds"||n=="naming"){base(0);menu=1;turnTo(PageStart);if(n!="start")turnTo(n=="startSettings"?PageSettings:n=="naming"?PageName:PageWorlds);}
 else if(n=="opening"){base(0);openGrandly();p.hour=8.6f;}
 else if(n=="first"){base(0);firstWalk=true;menu=1;turnTo(PageStart);}
 else if(n=="settings"||n=="controls"||n=="worlds"){base(0);openMenu();turnTo(n=="settings"?PageSettings:n=="controls"?PageControls:PageWorlds);}
 else if(n=="manyWorlds"){base(0);worlds.clear();for(const char*w:{"Kaveri","Night 7","Heron Skerry","Grandmother's valley","Veyra","Amber Fell","Selkie Sound","Quiet Water","Rowan Holm"}){World q{};snprintf(q.name,28,"%s",w);worlds.push_back(q);}openMenu();turnTo(PageWorlds);sel=RowWorld+1;}
 else if(n.substr(0,3)=="gun"){base(getenv("AT")?atoi(getenv("AT")):0);using namespace armed;if(const char*h=getenv("FLARE")){signalInk=atoi(h)&3;}still=on=false;next_=getenv("WEAPON")?atoi(getenv("WEAPON")):n.find("Pistol")!=std::string::npos;bring(true);if(getenv("FLARE"))signal_.held=signalNext=true;auto&g=guns[now];if(const char*h=getenv("SIGHT"))sscanf(h,"%f,%f,%f,%f",&g.sight.x,&g.sight.y,&g.sight.z,&g.sightBack);if(const char*h=getenv("HIP"))sscanf(h,"%f,%f,%f,%f,%f,%f",&g.hip.x,&g.hip.y,&g.hip.z,&g.hipTurn.x,&g.hipTurn.y,&g.hipTurn.z);if(const char*h=getenv("SHOW"))sscanf(h,"%f,%f,%f,%f,%f,%f",&g.show.x,&g.show.y,&g.show.z,&g.showTurn.x,&g.showTurn.y,&g.showTurn.z);rest(.001f);head_=g.idle.a;armed::fade=1;for(int i=0;i<30;i++){armed::tick(1/60.f);}
  float at_=n.find("@")!=std::string::npos?atof(n.c_str()+n.find("@")+1):-1;if(at_>=0){queue_.assign({Cut{at_,at_+1,.001f}});head_=at_;act=Striking;armed::fade=1;wantAim=false;}
  if(const char*h=getenv("HOUR"))p.hour=atof(h);if(getenv("LAMP"))lampOn=lampGlow=1;if(n.find("Run")!=std::string::npos){if(const char*h=getenv("RUNP")){auto&A=runAt[now],&B=runTurn[now];sscanf(h,"%f,%f,%f,%f,%f,%f",&A.x,&A.y,&A.z,&B.x,&B.y,&B.z);}for(int i=0;i<60;i++){keys[16]=1;vx=3.4f;vz=0;gait+=.18f;armed::tick(1/60.f);}keys[16]=0;vx=0;still=true;}
  if(n.find("Aim")!=std::string::npos){wantAim=true;for(int i=0;i<40;i++)armed::tick(1/60.f);}
  if(n.find("Fire")!=std::string::npos){p.pitch=-.10f;rounds[now]=9;wantFire=true;for(int i=0;i<13;i++){armed::tick(1/60.f);fly(1/60.f);}cool=0;armed::pulled=true;armed::tick(1/60.f);fly(.004f);wantFire=false;still=true;}if(at_>=0){queue_.assign({Cut{at_,at_+1,.001f}});head_=at_;act=Striking;armed::fade=1;if(at_>9&&at_<135){lift.x=1;act=Reloading;}armed::tick(1e-4f);still=true;}if(n.find("Hit")!=std::string::npos){armed::bits.clear();armed::marks.clear();still=false;rounds[now]=30;if(const char*l=getenv("LOOK"))sscanf(l,"%f,%f",&p.yaw,&p.pitch);if(getenv("TREE")){float best=9e9f;const Trunk*to=nullptr;for(float X=-14;X<14;X+=.35f)for(float Z=-14;Z<14;Z+=.35f)if(const Trunk*k=nearTrunk(p.x+X,p.z+Z,0)){float d=len(k->x-p.x,k->z-p.z);if(d>2.5f&&d<best&&k->r>.42f)best=d,to=k;}if(to){p.yaw=atan2(to->x-p.x,-(to->z-p.z));p.pitch=.02f;printf("tree at %.1f\n",best);}}wasYaw=p.yaw;wasPitch=p.pitch;wantFire=true;for(int i=0,m=getenv("LEN")?atoi(getenv("LEN")):24;i<m;i++){armed::tick(1/60.f);fly(1/60.f);}for(int i=0;i<4;i++){wantFire=false;armed::tick(1/60.f);fly(1/60.f);}still=true;printf("hit %d at %.1f\n",lastStuff,lastFar);}ttl=0;}
 else if(n.substr(0,5)=="horde"){ // HERD=how many, nearest, farthest, half the angle, speed. FRAMES of chase, then what you see
  base(getenv("AT")?atoi(getenv("AT")):0);if(const char*h=getenv("HOUR"))p.hour=atof(h);if(getenv("LAMP"))lamp();p.pitch=getenv("PITCH")?atof(getenv("PITCH")):0;if(const char*h=getenv("TURN"))p.yaw+=atof(h);horde::begin();armed::rest(.001f);armed::fade=1;horde::phase=horde::Coming;horde::clock_=-1e6f;horde::dice.v=5;
  float c=20,d0=4,d1=16,w=.7f,v=3.4f;if(const char*h=getenv("HERD"))sscanf(h,"%f,%f,%f,%f,%f",&c,&d0,&d1,&w,&v);for(int i=0;i<int(c);i++){float a=p.yaw+horde::any(-w,w),d=d0+(d1-d0)*sqrt(horde::dice.next());int k=horde::add(p.x+d*sin(a),p.z-d*cos(a),v*horde::any(.75f,1.25f));if(k>=0){if(getenv("WHO"))horde::zed[k].who=atoi(getenv("WHO"));horde::zed[k].age=2;horde::zed[k].v=horde::unit({p.x-horde::zed[k].p.x,0,p.z-horde::zed[k].p.z})*v;horde::zed[k].going=v;}}
  int N=getenv("FRAMES")?atoi(getenv("FRAMES")):20;horde::bite=nullptr;for(int i=0;i<N;i++)tick(1/60.f);if(n.find("Dead")!=std::string::npos){for(int i=0;i<horde::most;i++)if(horde::zed[i].s==horde::Chase){auto&z=horde::zed[i];horde::V3 d=horde::unit(z.p-horde::V3{p.x,feet,p.z});d.y=0;int b=i%3?horde::Chest:horde::Head;horde::wound(z,b,z.b[b].p,.06f);horde::drop(i,z.b[b].p,d,4);}for(int i=0;i<150;i++)tick(1/60.f);}if(n.find("Hud")!=std::string::npos){horde::phase=horde::Wave_;horde::wave=4;horde::left_=63;horde::killed=41;horde::shotsAt=20;horde::health=42;horde::hurt=.6f;horde::sting=.5f;horde::hurtNow[0]=.6f;horde::hurtNow[1]=.5f;}if(n.find("End")!=std::string::npos){horde::wave=4;horde::killed=112;horde::phase=horde::Fallen;horde::hurtNow[0]=1;horde::hurtNow[2]=.8f;menu=1;turnTo(PageFallen);}if(n.find("Menu")!=std::string::npos){horde::leave();openMenu();sel=RowHorde;}if(n.find("Row")!=std::string::npos){ // the seven side by side at FAR metres, running on the spot
   float d=getenv("FAR")?atof(getenv("FAR")):2.6f,gap=getenv("GAP")?atof(getenv("GAP")):.9f;for(auto&z:horde::zed)z=horde::Zed();for(int i=0;i<7;i++){float q=(i-3)*gap,c=cos(p.yaw),s_=sin(p.yaw);int k=horde::add(p.x+s_*d+c*q,p.z-c*d+s_*q,3.4f);auto&z=horde::zed[k];z.who=i;z.tall=1;z.phase=i*.143f;z.limp=0;z.away=d;z.yaw=p.yaw+PI+(getenv("FACE")?atof(getenv("FACE")):0);for(int f=0;f<30;f++){z.going=getenv("PACE")?atof(getenv("PACE")):3.4f;z.age+=1/60.f;horde::pose(z,1/60.f);}}armed::on=false;}
  ttl=0;int near__=0;for(auto&z:horde::zed)near__+=z.s!=horde::Gone&&z.away<3;printf("horde alive %d, close %d\n",horde::alive,near__);armed::still=true;}
 else if(n.substr(0,4)=="raid"){ // the mission, from a chosen moment: raidCamp raidWall raidGrab raidOut raidRuby raidFilm
  base(0);if(raid::on)raid::leave();raid::quick=true;raid::begin();raid::quick=false;raid::black=0;raid::hush();printf("camp %.0f %.0f, ruby %.0f %.1f %.0f, light from %.0f, %d dens\n",raid::camp.x,raid::camp.z,raid::ruby.x,raid::ruby.y,raid::ruby.z,raid::above.y,(int)raid::dens.size());
  auto stand=[&](raid::V3 q,raid::V3 at){player.x=q.x;player.z=q.z;resetMotion();raid::V3 d=at-raid::V3{q.x,eyeHeight,q.z};player.yaw=atan2(d.x,-d.z);player.pitch=atan2(d.y,len(d.x,d.z));};int N=getenv("FRAMES")?atoi(getenv("FRAMES")):20;
  if(n=="raidWall"||n=="raidGrab"){stand(raid::atCamp({0,0,.9f}),raid::atCamp(raid::lying[getenv("WEAPON")?atoi(getenv("WEAPON")):0]));}
  if(n=="raidOut"){raid::V3 q=raid::atCamp({5,0,3});stand(q,raid::above+raid::V3{0,420,0});}
  if(n=="raidRuby"||n=="raidFilm"){auto&h=hollows::site[1];float a=getenv("TURN")?atof(getenv("TURN")):.8f,d=getenv("FAR")?atof(getenv("FAR")):13;(void)h;player.x=raid::ruby.x+d*(float)cos(a);player.z=raid::ruby.z+d*(float)sin(a);startBelow=true;resetMotion();raid::V3 t=raid::ruby+raid::V3{0,3.2f,0}-raid::V3{player.x,eyeHeight,player.z};player.yaw=atan2(t.x,-t.z);player.pitch=atan2(t.y,len(t.x,t.z));armed::have[0]=true;armed::bring(true);raid::phase=raid::Heart;memset(raid::said,1,sizeof raid::said);}
  for(int i=0;i<(n=="raidFilm"?5:N);i++)tick(1/60.f);if(n=="raidGrab"){raid::use();for(int i=0,m=getenv("MORE")?atoi(getenv("MORE")):0;i<m;i++)tick(1/60.f);}if(n=="raidFilm"){for(auto&s:raid::seamHp)s=0;raid::seamsLeft=1;raid::seamHp[0]=1;raid::hitSeam(0,raid::ruby,{0,0,1},5);for(int i=0;i<N;i++)tick(1/60.f);}printf("eye %.1f %.1f %.1f, alive %d, prompt %d\n",player.x,eyeHeight,player.z,horde::alive,raid::prompt());}
 else if(n.substr(0,5)=="crowd"){ // N of them side by side, each made at random from SEED: FAR GAP FACE, SPEED, FRAMES before the picture; GUN=1 to shoot at them, WHO to fix the model
  base(getenv("AT")?atoi(getenv("AT")):1);if(const char*h=getenv("HOUR"))p.hour=atof(h);if(getenv("LAMP"))lamp();if(const char*c=getenv("SKY"))weather(1,atof(c),0,0,.03f);p.pitch=getenv("PITCH")?atof(getenv("PITCH")):-.12f;
  horde::clear();horde::pools.clear();horde::on=true;horde::phase=horde::Off;horde::bite=nullptr;horde::dice.v=hash1(getenv("SEED")?atoi(getenv("SEED")):5);float d=getenv("FAR")?atof(getenv("FAR")):3.2f,gap=getenv("GAP")?atof(getenv("GAP")):.9f,face=getenv("FACE")?atof(getenv("FACE")):0,v=getenv("SPEED")?atof(getenv("SPEED")):0;int N=getenv("FRAMES")?atoi(getenv("FRAMES")):60,many=getenv("N")?atoi(getenv("N")):6;
  if(getenv("GUN")){armed::bring(true);armed::rest(.001f);armed::fade=1;armed::man::placed=false;armed::struck=horde::shot;armed::strike_=horde::swat;armed::stains=horde::soaked;}
  for(int i=0;i<many;i++){float q=(i-(many-1)*.5f)*gap,c=cos(p.yaw),s_=sin(p.yaw);int k=horde::add(p.x+s_*d+c*q,p.z-c*d+s_*q,v);if(k<0)break;auto&z=horde::zed[k];if(const char*w=getenv("WHO")){z.who=(atoi(w)+i*(strchr(w,'+')!=nullptr))%7;z.cuts=0;horde::vary(z);}z.mind.on=true;z.mind.sees=false;z.away=d;z.yaw=z.mind.face=p.yaw+PI+face;z.mind.want=0;z.mind.goal=z.p;z.mind.look={player.x,eyeHeight,player.z};
   for(int f=0;f<N;f++){z.going=v;z.age+=1/60.f;horde::pose(z,1/60.f);}}
  horde::hooks();horde::bite=nullptr;armed::struck=horde::shot;}
 else if(n.substr(0,3)=="man"){ // the soldier: KEYS held for some frames (^ is Shift, a aims, f fires), then seen from CAM=angle,distance,height, or from his own eyes
  base(getenv("AT")?atoi(getenv("AT")):0);if(const char*h=getenv("HOUR"))p.hour=atof(h);if(getenv("LAMP"))lamp();if(const char*h=getenv("SPOT"))sscanf(h,"%f,%f,%f",&p.x,&p.z,&p.yaw),resetMotion();p.pitch=getenv("PITCH")?atof(getenv("PITCH")):0;
  armed::still=false;armed::luck_();armed::next_=getenv("WEAPON")?atoi(getenv("WEAPON")):n.find("Pistol")!=std::string::npos;
  if(n.back()>='0'&&n.back()<'0'+armed::gunsN&&n.find("@")==std::string::npos)armed::next_=n.back()-'0';
  armed::bring(true);armed::rest(.001f);armed::fade=1;armed::man::placed=false;int more=n.find("@")!=std::string::npos?atoi(n.c_str()+n.find("@")+1):0;const char*k=getenv("KEYS");
  if(n.find("Aim")!=std::string::npos)k="a";
  int N=getenv("FRAMES")?atoi(getenv("FRAMES")):150;float spin_=getenv("SPIN")?atof(getenv("SPIN")):0;for(int i=0;i<N+more;i++){if(i>20&&k)for(const char*c=k;*c;c++){if(*c=='^')keys[16]=true;else if(*c=='a')armed::wantAim=true;else if(*c=='f')armed::wantFire=true;else if(*c=='j'){if(i==N-14)leap=true;}else if(*c=='r'){if(i==N-30)armed::reload();}else if(*c==' '){if(i==N-14)leap=true;}else keys[(int)*c]=true;}if(i>N-40)p.yaw+=spin_/60;tick(1/60.f);}
  if(n.find("Down")==std::string::npos){memset(keys,0,sizeof keys);armed::wantAim=armed::wantFire=false;}{auto&m=armed::man::footAt;printf("%s speed %.2f step %.2f moving %.2f sink %.3f hand short %.3f eye %.2f his %.2f feet %.3f %.3f kick %d\n",n.c_str(),len(vx,vz),stepLong,armed::man::moving,armed::man::sink,armed::man::farHand,eyeHeight-feet,armed::man::eyeLow-feet,m[0].y-feet,m[1].y-feet,(int)armed::act);}
  if(n.find("Down")==std::string::npos){float g=.6f,d=3.0f,h=1.35f;if(const char*c=getenv("CAM"))sscanf(c,"%f,%f,%f",&g,&d,&h);enterPhoto();float y=walker.yaw+g;player.x=walker.x+d*sin(y);player.z=walker.z-d*cos(y);float up=feet+h;player.yaw=y+PI;{float to_=getenv("AIMAT")?atof(getenv("AIMAT")):.95f;player.pitch=atan2(feet+to_-up,d);}eyeHeight=up;photoIdle=99;}}
 else if(n=="mapTarn"){base(2);showMap=1;}
 else if(n=="mapName"){base(1);showMap=1;layoutMap();chartE=8196;chartX=chartZ=0;auto s4=landingSpot(3);pointX=chartU(s4.x)+3;pointY=chartV(s4.z)+3;}
 else if(n=="coast")base(0);
 else if(n=="beach"){base(1);p.hour=15;}
 else if(n=="lake"){base(2);p.hour=10.1f;}
 else if(n=="forest"){base(3);p.hour=13.5f;}
 else if(n=="pass"){base(4);p.hour=16.5f;}
 else if(n=="scar"){base(5);p.hour=15.7f;}
 else if(n=="night"){base(0);p.hour=.15f;p.yaw=0;p.pitch=.25f;}
 else if(n=="rain"){base(1);p.hour=12.5f;weather(3,.98f,.97f,1,.37f);}
 else if(n=="mapui"){base(1);showMap=1;}
 // Interface screens over the hardest backgrounds: snow, night, forest.
 else if(n=="menuNight"){setup("night");openMenu();turnTo(PageSettings);sel=RowSound;}
 else if(n=="menuSnow"){base(0);snowfield();openMenu();turnTo(PageSettings);sel=RowHour;}
 else if(n=="mapPin"){base(1);showMap=1;dropPin(600,-300);}
 else if(n=="mapPinSea"){base(1);showMap=1;zoomMap=true;dropPin(player.x+90,player.z+150);}
 else if(n=="mapSnow"){base(0);snowfield();showMap=1;}
 else if(n=="hudSnow"){base(0);snowfield();stats=1;announce("Passing fronts");beginHint();}
 else if(n=="menuForest"){setup("forest");openMenu();turnTo(PageSettings);sel=RowColour;}
 else if(n=="menuRain"){setup("rain");openMenu();turnTo(PageSettings);sel=RowWeather;}
 else if(n=="mapNight"){setup("night");showMap=1;}
 else if(n=="mapMid"){base(2);showMap=1;chartE=0;}
 else if(n=="hud"){base(1);stats=1;announce("Passing fronts");beginHint();}
 else if(n=="meters"){base(3);stats=2;health::wanted=true;health::start();for(int i=0;i<600;i++)pace_::add(i%97==5?.034f:.0167f);usleep(3200000);}
 else if(n=="photo"||n=="photoBar"){base(3);p.hour=15.6f;weather(1,.12f,0,0,.03f);enterPhoto();focalAt=6;stopAt=0;applyDials();photoIdle=n=="photo"?99:0;photoDial=1;}
 else if(n=="photoStill"){setup("photo");photoHold=photoSettle+1;}
 else if(n=="ridgeMap"){base(4);showMap=1;zoomMap=true;}
 else if(n=="dawn"){base(0);p.hour=6.84f;p.yaw=1.25f;p.pitch=-.05f;p.cloud=.17f;}
 else if(n=="sunset"){base(1);p.hour=17.55f;p.yaw=-1.1f;p.pitch=.03f;weather(1,.2f,0,0,.02f);}
 else if(n=="mist"){base(4);p.hour=7.4f;weather(4,.5f,0,0,.9f);}
 else if(n=="overlook"||n=="inversion"||n=="lampRidge"||n=="darkRidge"||n=="spurMap"){
  base(4);visitOverlook();ttl=0;p.hour=16.4f;weather(1,.22f,0,0,.04f);
  if(n=="inversion"){p.hour=7.35f;weather(0,.36f,0,.47f,.32f);}
  if(n=="lampRidge"||n=="darkRidge"){p.hour=23.6f;if(n=="lampRidge")lamp();}
  if(n=="spurMap"){showMap=1;zoomMap=1;chartE=0;}
 }
 else if(n=="falls"||n=="mouth"||n=="well"||n=="grotto"||n=="grottoOff"||n=="fallsWide"||n=="raven"||n=="veilMap"||n=="curtain"||n=="ravenArch"||n=="pool"){
  base(2);visitHollow(n=="raven"||n=="ravenArch");ttl=0;p.hour=14.2f;weather(1,.18f,0,.15f,.055f);
  if(n=="veilMap"){showMap=zoomMap=true;chartE=0;}
  if(n=="fallsWide"){p.x=-1442;p.z=-59;p.yaw=-.775f;p.pitch=.14f;}
  if(n=="pool"){p.x=-1480;p.z=-126;p.yaw=3.10f;p.pitch=.02f;}
  if(n=="curtain"){p.x=-1476;p.z=-104;p.yaw=-2.72f;p.pitch=.18f;}
  if(n=="mouth"){p.x=-1482;p.z=-78;p.yaw=.07f;p.pitch=.34f;}
  if(n=="well"){p.x=-1479;p.z=-158;p.yaw=.42f;p.pitch=.12f;}
  if(n=="ravenArch"){p.x=-254;p.z=37;p.yaw=-.61f;p.pitch=.12f;}
  if(n=="grotto"||n=="grottoOff"){
   p.z=-137;p.x=-1480;p.yaw=-.15f;p.pitch=-.08f;
   if(n=="grotto")lamp();
  }
  resetMotion();
 }
 else if(n=="lampWood"){base(3);p.hour=23.4f;weather(1,.1f,0,0,.03f);lamp();}
 else if(n=="darkWood"){base(3);p.hour=23.4f;weather(1,.1f,0,0,.03f);}
 else if(n=="lampBeach"){base(1);p.hour=23.4f;weather(1,.2f,0,0,.03f);p.pitch=-.12f;lamp();}
 else if(n=="lampFog"){base(3);p.hour=23.8f;p.yaw+=.6f;weather(4,.6f,0,.2f,.93f);lamp();}
 else if(n=="lampRain"){base(3);p.hour=23.4f;p.pitch=-.16f;weather(3,.95f,.97f,1,.36f);lamp();}
 else if(n=="lampRock"){base(4);p.hour=22.9f;p.yaw=.9f;weather(1,.1f,0,0,.02f);lamp();}
 else if(n=="vhs"){base(2);p.grade=7;p.hour=10.1f;}
 else if(n=="vhsWood"){base(3);p.grade=7;p.hour=13.5f;}
 else if(n=="vhsNight"){base(3);p.hour=23.4f;p.grade=7;weather(1,.1f,0,0,.03f);lamp();}
 else if(n=="vhsBeach"){base(1);p.hour=17.2f;p.grade=7;}
 else if(n.rfind("fuji",0)==0||n.rfind("wide",0)==0){int k=n[0]=='f'?8:9;std::string rest=n.substr(4);if(!setup(rest))return false;p.grade=k;}
 else if(n=="suncliff"){base(0);p.hour=16.4f;float a=(p.hour-6)*PI/12;p.yaw=atan2(cos(a),-.62f*sin(a))+.22f;p.pitch=.22f;weather(1,.06f,0,0,.02f);}
 else if(n=="sunface"){base(0);p.hour=17.1f;float a=(p.hour-6)*PI/12;p.yaw=atan2(cos(a),-.62f*sin(a));p.pitch=.10f;weather(1,.10f,0,0,.02f);}
 else if(n=="lens"){base(0);p.grade=5;}
 else if(n=="cinema"){base(0);p.grade=6;}
 else if(n=="dry"){base(3);p.pitch=-.38f;weather(1,.07f,0,0,.01f);}
 else if(n=="wet"){base(3);p.pitch=-.38f;weather(3,.928f,1,1,.28f);}
 else if(n=="wetBeach"){base(1);p.pitch=-.45f;weather(3,.928f,1,1,.28f);}
 else if(n=="wetLake"){base(2);p.pitch=-.34f;weather(3,.928f,1,1,.28f);}
 // Water studies: swash is at the waterline, surf looks along the break.
 else if(n=="surf"){base(1);p.hour=15;wade(.02f,PI*.5f);p.yaw=.62f;p.pitch=-.1f;}
 else if(n=="surfLow"){base(1);p.hour=16.2f;wade(.35f,PI*.5f);p.yaw=1.5f;p.pitch=-.06f;}
 else if(n=="swash"){base(1);p.hour=15;wade(-.7f,PI*.5f);p.yaw=1.45f;p.pitch=-.42f;}
 else if(n=="shallows"){base(2);p.hour=12.5f;weather(1,.1f,0,0,.01f);wade(.3f,0);p.yaw=-.2f;p.pitch=-.5f;}
 else if(n=="float"){base(1);p.hour=15;wade(4,PI*.5f);p.yaw=-1.5f;p.pitch=0;}
 else if(n=="dive"){base(1);p.hour=13;weather(1,.1f,0,0,.01f);wade(5,PI*.5f);p.yaw=-1.3f;p.pitch=-.12f;under_(2.6f);}
 else if(n=="diveUp"){base(1);p.hour=13;weather(1,.1f,0,0,.01f);wade(6,PI*.5f);p.yaw=.4f;p.pitch=.75f;under_(3.4f);}
 else if(n=="diveLake"){base(2);p.hour=12.5f;weather(1,.1f,0,0,.01f);wade(5,0);p.yaw=2.9f;p.pitch=-.05f;under_(2.4f);}
 else if(n=="line"){base(2);p.hour=12.5f;weather(1,.1f,0,0,.01f);wade(4,0);p.yaw=2.6f;p.pitch=0;under_(.37f);}
 else return false;
 return true;
}
static bool simOnly=false;static float heldEye=0; // a camera held at a height, for angles no walker has
static void step(float dt=1.f/60){tick(dt);if(simOnly)return;if(heldDive>0)under_(heldDive);if(heldEye>0)eyeHeight=heldEye;display();glFlush();}
#ifdef VEYRA_RAKT
#include "rakt/entries.h"
#endif
int main(int argc,char**argv){gifts::wild=wildWanted=!getenv("PLAIN");cam::wanted=!getenv("CLEAR");@autoreleasepool{
#ifdef FIELD_TEST_SOFTWARE
 setenv("OFFLINE_GL","1",1);
#endif
 // Double-clickable, save-free Metal capture on a Mac desktop.
 bool desktop=argc<2&&[NSBundle.mainBundle.bundlePath.pathExtension isEqualToString:@"app"];
 bool kilnStills=desktop&&[NSBundle.mainBundle.bundleIdentifier isEqualToString:@"local.mountains.veyra.kilnstills"];
 if(kilnStills){
  NSString* build=NSBundle.mainBundle.bundlePath.stringByDeletingLastPathComponent;
  if(chdir(build.stringByDeletingLastPathComponent.fileSystemRepresentation))return 2;
  if(!freopen("build/kiln-stills.log","w",stdout))return 2;
  dup2(1,2);setbuf(stdout,nullptr);puts("Kiln still images");
  static char app[]="KilnStills",dir[]="build/look";
  static char* args[]={app,dir,nullptr};argc=2;argv=args;desktop=false;
 }
 if(desktop){
  NSString*build=[NSBundle.mainBundle.bundlePath stringByDeletingLastPathComponent];
  if(chdir(build.stringByDeletingLastPathComponent.fileSystemRepresentation))return 2;
  bool cost=[NSFileManager.defaultManager fileExistsAtPath:@"build/crowd.flag"];
  if(cost)setenv("CROWD","1",1);
  if(!freopen(cost?"build/crowd-run.log":"build/capture.log","w",stdout))return 2;dup2(1,2);setbuf(stdout,nullptr);
  static char folder[]="build/look",name[]="shot-rakt";static char* args[]={name,folder,nullptr};
  argc=2;argv=args;puts("Desktop camera");
 }
 if(argc<2){puts("usage: shot OUTDIR [options]");return 2;}
 outDir=argv[1];[[NSFileManager defaultManager]createDirectoryAtPath:[NSString stringWithUTF8String:argv[1]] withIntermediateDirectories:YES attributes:nil error:nil];
 width=desktop?(getenv("CROWD")?1240:960):2560;height=desktop?(getenv("CROWD")?744:540):1536;int settle=14;bool customSize=false,customQuality=false;bool bench=false;std::vector<std::string> shots,views,walks,timed,films,scouts;std::vector<int> cuts;bool contrast=false,selftest=false,stress=false;
 for(int i=2;i<argc;i++){std::string a=argv[i],b=i+1<argc?argv[i+1]:"";
  if(a=="--kiln")kilnStills=true;
  else if(a=="--bench")bench=true;
  else if(a=="--contrast")contrast=true;
  else if(a=="--selftest")selftest=true;
  else if(a=="--stress")stress=true;
  else{i++;
   if(a=="--cuts"){std::stringstream s(b);std::string t;while(std::getline(s,t,','))cuts.push_back(atoi(t.c_str()));}
   else if(a=="--time"){std::stringstream s(b);std::string t;while(std::getline(s,t,','))timed.push_back(t);}
   else if(a=="--shots"){std::stringstream s(b);std::string t;while(std::getline(s,t,','))shots.push_back(t);}
   else if(a=="--view")views.push_back(b);else if(a=="--walk")walks.push_back(b);else if(a=="--film")films.push_back(b);else if(a=="--scout")scouts.push_back(b);
   else if(a=="--size"){customSize=sscanf(b.c_str(),"%dx%d",&width,&height)==2;}
   else if(a=="--seed")player.key=seed=U(strtoul(b.c_str(),nullptr,10));
   else if(a=="--quality"){quality=atoi(b.c_str());customQuality=true;}else if(a=="--settle")settle=atoi(b.c_str());
   else if(a=="--crop")sscanf(b.c_str(),"%f,%f,%f,%f",cropBox,cropBox+1,cropBox+2,cropBox+3);
   else{fprintf(stderr,"unknown option %s\n",a.c_str());return 2;}}
 }
 if(kilnStills){if(!customSize){width=1920;height=1080;}if(!customQuality)quality=2;}
 if(selftest&&getenv("CATALOG")){
#include "tools/catalog.inc"
 }
 if(selftest&&getenv("RADIO")){
#include "tools/radio.inc"
 }
 U screenT=0;const bool simulate=selftest&&getenv("SIMULATE")&&(getenv("SQUAD_TEST")||getenv("RAID")||getenv("MANY")||getenv("FALLS")||getenv("MAN")||getenv("ARMS")||getenv("HUNT")||getenv("UNQUIET")||getenv("POWERS")||getenv("PACE")||getenv("WAYS")||getenv("SOUNDS")||getenv("PRESS")||getenv("BRAINS"));
 if(simulate){simOnly=true;ware::ready=true;
  puts("Simulation only. No renderer or GPU timing.");
  savePath=nullptr;seed=player.key;hollows::behind=true;makeWorld();hollows::await();grow();clearTrunks();cover::newSeason();
  for(int i=0;i<woods;i++){auto&a=grove[i];if(blocks(a))registerTrunk(a.x,a.z,trunkRadius(a));}
  trunkBlocked=hitsTrunk;arrive(0);
  armed::loaded=armed::loadKit("assets/armed");armed::man::ready=armed::man::read("assets/armed");horde::ready=horde::read(getenv("HORDE")?getenv("HORDE"):"assets/horde");
  if(!armed::loaded||!armed::man::ready||!horde::ready)fail("missing simulation assets");
 }else{
#ifdef VEYRA_RAKT
 gpu::open(nil);
#else
 // A still can also be rendered on a headless Mac. Never use this
 // fallback for performance measurements or the shipping game.
 bool offline=getenv("OFFLINE_GL")!=nullptr;
 if(offline&&bench)fail("GPU benchmarks require an accelerated renderer");
 CGLPixelFormatAttribute at[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,offline?kCGLPFAAllowOfflineRenderers:kCGLPFAAccelerated,kCGLPFAColorSize,(CGLPixelFormatAttribute)24,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj pf;GLint n;CGLContextObj ctx;
 if(CGLChoosePixelFormat(at,&pf,&n)||!pf||CGLCreateContext(pf,0,&ctx))fail("no GL context");
 CGLSetCurrentContext(ctx);
 if(offline){setbuf(stdout,nullptr);printf("Offscreen stills on %s\n",glGetString(GL_RENDERER));}
#endif
 double t0=CACurrentMediaTime();
 boot("");savePath=nullptr;surfaceMaps("assets/soil");armed::load("assets/armed");horde::load(getenv("HORDE")?getenv("HORDE"):"assets/horde");
#ifndef VEYRA_RAKT
 if(offline&&(!armed::man::ready||!armed::loaded))fail("missing camera textures, run tools/decode-preview.py first");
#endif
 glGenTextures(1,&screenT);glGenFramebuffers(1,&screenF);
 glActiveTexture(GL_TEXTURE0+70);glBindTexture(GL_TEXTURE_2D,screenT);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glActiveTexture(GL_TEXTURE0);
 glBindFramebuffer(GL_FRAMEBUFFER,screenF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,screenT,0);
 printf("load %.2f s\n",CACurrentMediaTime()-t0);for(int f=0;f<2;f++){auto&q=falls::fall[f];printf("fall %d drops %.1f m in %.2f s, %.1f wide\n",f,q.y-q.hitY,q.time,q.wide);}
 }
#include "tools/kiln.inc"
#include "tools/show.inc"
#include "tools/perf.inc"
#include "tools/proof.inc"
#ifdef VEYRA_SQUAD
#include "tools/model-proof.inc"
#include "tools/squad-room.inc"
#include "tools/squad-play.inc"
#endif
 auto shoot=[&](const std::string& name){step();iris();for(int i=1;i<settle;i++)step();save(name);
  {std::vector<float> px(size_t(rw)*rh*4);glBindFramebuffer(GL_READ_FRAMEBUFFER,light::rawF);glReadPixels(0,0,rw,rh,GL_RGBA,GL_FLOAT,px.data());int bad=0;for(float f:px)if(!(f<1e9f&&f>-1e9f))bad++;glBindFramebuffer(GL_READ_FRAMEBUFFER,worldF);glReadPixels(0,0,rw,rh,GL_RGBA,GL_FLOAT,px.data());int bad2=0;for(float f:px)if(!(f<1e9f&&f>-1e9f))bad2++;if(bad||bad2)printf("INVALID PIXELS %s: %d solid, %d after water\n",name.c_str(),bad,bad2);}
#ifdef VEYRA_RAKT
  if(getenv("CENSUS"))gpu::census();
#endif
  if(getenv("LOGS"))for(int m:{int(cover::Log),int(cover::Deadfall),int(cover::Wrack)})for(int k=0;k<cover::held[m]&&k<400;k++){auto&o=cover::bucket[m][k];float d=len(o.x-player.x,o.z-player.z);if(d<40)printf("  %s %.1f %.1f long %.1f turned %.2f, %.0f m\n",m==cover::Log?"log":m==cover::Deadfall?"fallen":"kelp",o.x,o.z,o.s,o.a,d);}
  int e=glGetError();printf("%s  GL %d  at %.0f %.0f eye %.1f  grass %d near %d mid %d far %d stones %d\n",name.c_str(),e,player.x,player.z,eyeHeight,(cover::held[0]+cover::held[1]+cover::held[2]),timber::seen.n[0],timber::planted,0,cover::stones());};
#ifdef VEYRA_RAKT
 if(getenv("WINDOW")){ // which way up, and which colours, the window gets
  setup("beach");for(int i=0;i<8;i++)step();save("window-want");auto b=gpu::windowPicture(screenT,width,height);long off=0;std::vector<unsigned char> a(b.size());glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,a.data());
  for(int j=0;j<height;j++)for(int i=0;i<width;i++){auto*p=&a[(size_t(height-1-j)*width+i)*4],*q=&b[(size_t(j)*width+i)*4];off+=abs(p[0]-q[2])+abs(p[1]-q[1])+abs(p[2]-q[0]);}
  printf("%s the window shows the picture upright in its own colours, average difference %.3f of 255\n",off<width*height*3?"PASS":"FAIL",double(off)/(width*height*3.));
  printf("pipelines after loading %d in %.0f ms\n",gpu::built,gpu::buildMs);
  for(const char*n:{"coast","lake","forest","pass","falls","grotto","mouth","raven","diveLake","rain","lampWood","night","menu","mapui","photoBar","vhs"}){int b0=gpu::built;double m0=gpu::buildMs,worst=0;setup(n);for(int i=0;i<12;i++){double t=CACurrentMediaTime();step();worst=fmax(worst,(CACurrentMediaTime()-t)*1000);}printf("first visit %-9s new pipelines %2d in %5.1f ms, longest frame %5.1f ms\n",n,gpu::built-b0,gpu::buildMs-m0,worst);}
 }
#endif
#ifdef VEYRA_RAKT
 if(getenv("CAVES"))for(int i=0;i<2;i++){ // walk in through both mouths and log what the eye sees
  base(4);weather(1,.18f,0,.15f,.055f);player.hour=14.2f;for(int k=0;k<20;k++)step();CaveEntry way(i);for(int k=0;k<90;k++)step();
  std::vector<float> y;std::vector<unsigned char> b(size_t(width)*height*4);int n=0;
  while(way.steer()&&n<900){step();if(n%4==0){glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,b.data());double v=0;for(size_t k=0;k<b.size();k+=16)v+=.2126*b[k]+.7152*b[k+1]+.0722*b[k+2];y.push_back(v/(b.size()/16));}
   if(n%40==0){save("in"+std::to_string(i)+"-"+std::to_string(100+n/40));printf("  cave %d %4.1f s daylight %.2f brightness %.0f at %.2f,%.2f,%.3f,%.3f\n",i,n/60.f,hollows::daylight(player.x,eyeHeight,player.z),y.back(),player.x,player.z,player.yaw,player.pitch);}n++;}
  for(int k=0;k<240;k++){step();if(k%80==79)save("in"+std::to_string(i)+"-9"+std::to_string(k/80));}
 }
#endif
#ifdef VEYRA_RAKT
 // TOUR="name:seconds:turn:speed;..." records walks as video, one file each.
 // A name is a shot, or @x,z,yaw,pitch,hour for any spot on the island.
 if(getenv("TOUR")){std::stringstream all(getenv("TOUR"));std::string leg;int id=0;
  while(std::getline(all,leg,';')){char nm[96];float secs=6,turn=0,go=1,tilt=0;if(sscanf(leg.c_str(),"%95[^:]:%f:%f:%f:%f",nm,&secs,&turn,&go,&tilt)<1)continue;
   if(nm[0]=='@'){base(0);float x,z,yaw,pitch,hour=14,under=0;sscanf(nm+1,"%f,%f,%f,%f,%f,%f",&x,&z,&yaw,&pitch,&hour,&under);startBelow=under>0;player.x=x;player.z=z;player.yaw=yaw;player.pitch=pitch;player.hour=hour;weather(1,.2f,0,0,.02f);resetMotion();}
   else if(!strncmp(nm,"enter",5)){base(4);weather(1,.18f,0,.15f,.055f);player.hour=nm[6]==0?10.5f:14.2f;}
   else if(!setup(nm)){printf("unknown leg %s\n",nm);continue;}
   if(getenv("PLAYED"))elapsed=atof(getenv("PLAYED"));std::unique_ptr<CaveEntry> way;if(!strncmp(nm,"enter",5))way.reset(new CaveEntry(nm[5]-'0'));step();iris();for(int i=0;i<60;i++)step();char cmd[700];snprintf(cmd,sizeof cmd,"ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s %dx%d -r 60 -i - -vf vflip -c:v h264_videotoolbox -b:v 24M -pix_fmt yuv420p '%s/%02d.mp4'",width,height,argv[1],id);
   FILE* out=popen(cmd,"w");std::vector<unsigned char> b(size_t(width)*height*4);float x0=player.x,z0=player.z;
   for(int i=0;i<int(secs*60);i++){player.yaw+=turn/60;player.pitch+=tilt/60;if(way){if(!way->steer())way.reset();}else keys['W']=go>0;step();glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,b.data());fwrite(b.data(),1,b.size(),out);}
   keys['W']=false;pclose(out);printf("leg %02d %s from %.0f,%.0f to %.0f,%.0f yaw %.2f\n",id,nm,x0,z0,player.x,player.z,player.yaw);fflush(stdout);id++;}
 }
#endif
 // LOOKAT="x,z,metres;..." stands downhill of a spot and faces it, for audits.
 if(getenv("LOOKAT")){std::stringstream all(getenv("LOOKAT"));std::string q;int id=0;while(std::getline(all,q,';')){float x,z,d=6;if(sscanf(q.c_str(),"%f,%f,%f",&x,&z,&d)<2)continue;base(0);
   float gx=relief(x+3,z)-relief(x-3,z),gz=relief(x,z+3)-relief(x,z-3),m=len(gx,gz);if(m<.05f){gx=0;gz=-1;m=1;}float best=1e9f,bx=x,bz=z;for(int k=-3;k<=3;k++){float a=atan2(-gz/m,-gx/m)+k*.35f,u=x+d*cos(a),v=z+d*sin(a);float c=absf(k)*.1f+slopeAt(u,v)+(nearTrunk(u,v,.8f)?5:0);if(c<best){best=c;bx=u;bz=v;}}
   player.x=bx;player.z=bz;player.yaw=atan2(x-bx,bz-z);player.hour=13.2f;weather(1,.15f,0,0,.02f);resetMotion();player.pitch=atan2(ground(x,z)+.5f-(ground(bx,bz)+1.69f),d);shoot("look"+std::to_string(id++));}}
 for(auto&s:shots){if(!setup(s)){printf("unknown shot %s\n",s.c_str());continue;}shoot(s);}
 for(auto&v:views){size_t c=v.find(':');base(0);float x,z,yaw,pitch,hour=15,pre=1,cl=.2f,ra=0,under=0,torch=0,high=0;
  int k=sscanf(v.c_str()+c+1,"%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f",&x,&z,&yaw,&pitch,&hour,&pre,&cl,&ra,&under,&torch,&high);if(k<4){puts("bad view");continue;}
  player.x=x;player.z=z;player.yaw=yaw;player.pitch=pitch;player.hour=hour;weather((int)pre,cl,ra,ra,pre==4?.9f:.02f);startBelow=under>0;resetMotion();if(torch>0)lamp();heldEye=high;shoot(v.substr(0,c));heldEye=0;}
 for(auto&sc:scouts){int count=12,sd=1;float lo=3,hi=2000;sscanf(sc.c_str(),"%d:%d:%f:%f",&count,&sd,&lo,&hi);RNG r{hash1(sd*7919u+77)};
  std::vector<std::vector<unsigned char>> tiles;int tw=640,th=tw*height/width;
  for(int k=0;k<count;k++){base(0);float x,z;int tries=0;
   do{x=(r.next()-.5f)*7400;z=(r.next()-.5f)*7400;}while(++tries<20000&&(relief(x,z)<waterAt(x,z)+2||relief(x,z)<lo||relief(x,z)>hi||slopeAt(x,z)>.85f||nearTrunk(x,z,1.2f)));
   player.x=x;player.z=z;player.yaw=r.next()*TAU;player.pitch=-.12f-.10f*r.next();player.hour=9+8*r.next();weather(1,.12f+.25f*r.next(),0,0,.02f);resetMotion();
   step();iris();for(int i=0;i<16;i++)step();tiles.push_back(grab(tw,th));
   printf("  %d.%d  --view p:%.0f,%.0f,%.2f,%.2f,%.1f  height %.0f slope %.2f\n",k/3+1,k%3+1,x,z,player.yaw,player.pitch,player.hour,relief(x,z),slopeAt(x,z));}
  sheet("scout"+std::to_string(sd),count,3,tiles,tw,th);}
 for(auto&f:films){char nm[64];int count=9;float gap=.8f;if(sscanf(f.c_str(),"%63[^:]:%d:%f",nm,&count,&gap)<1||!setup(nm))continue;
  step();iris();for(int i=0;i<30;i++)step();int cols=count>4?3:2,tw=cols==3?660:900,th=tw*(cropBox[2]>0?cropBox[3]*height/(cropBox[2]*width):float(height)/width);
  std::vector<std::vector<unsigned char>> tiles;for(int k=0;k<count;k++){tiles.push_back(grab(tw,th));for(int i=0;i<int(gap*60);i++)step();}
  sheet(std::string(nm)+"-film",count,cols,tiles,tw,th);printf("film %s\n",nm);}
 // Consecutive frames while walking, for judging motion and stability.
 for(auto&w:walks){size_t c=w.find(':');std::string s=w.substr(0,c);int frames=atoi(w.c_str()+c+1);if(!setup(s))continue;
  step();iris();for(int i=0;i<settle;i++)step();keys['W']=true;
  for(int i=0;i<frames;i++){player.yaw+=.004f;step();save(s+"-walk"+std::to_string(i));}keys['W']=false;}
 // Clicks, keys, sliders, saves and photo mode, driven like the real shell.
 if(const char*r=getenv("REEL")){ // REEL="keys:frames,keys:frames" films him from outside, frame after frame
  setup(getenv("SCENE")?getenv("SCENE"):"manDown");armed::still=false;memset(keys,0,sizeof keys);armed::man::whole=getenv("OWN")==nullptr;if(const char*c=getenv("CAM"))sscanf(c,"%f,%f,%f",armed::man::watch,armed::man::watch+1,armed::man::watch+2);iris();for(int i=0;i<30;i++){tick(1/60.f);display();}
  int n=0;std::stringstream ss(r);std::string t;while(std::getline(ss,t,',')){size_t c=t.find(':');int f=atoi(t.c_str()+c+1);memset(keys,0,sizeof keys);armed::wantAim=armed::wantFire=false;float turn=0;bool hunt=false;for(char k:t.substr(0,c)){if(k=='^')keys[16]=true;else if(k=='a')armed::wantAim=true;else if(k=='f')armed::trigger(true);else if(k=='j')leap=true;else if(k=='<')turn=-2.2f;else if(k=='>')turn=2.2f;else if(k=='r')armed::reload();else if(k=='k')hunt=true;else if(k=='2')armed::swap(1);else if(k=='1')armed::swap(0);else keys[(int)k]=true;}
   for(int i=0;i<f;i++){if(hunt)steady(i,9);if(const char*mk=getenv("MARK")){ // hold the sight on bone PART of beast number WHO
     static int part[8],who_[8],n_=0,from_[8];if(!n_){std::stringstream q(mk);std::string t;while(std::getline(q,t,',')&&n_<8){sscanf(t.c_str(),"%d:%d:%d",&who_[n_],&part[n_],&from_[n_]);n_++;}}int cur=-1;for(int q=0;q<n_;q++)if(n>=from_[q])cur=q;if(cur>=0){auto&z=horde::zed[who_[cur]];int q_=part[cur],pb=q_>=0?q_:q_==-1?horde::LCalf:q_==-2?horde::RFore:q_==-3?horde::Head:q_==-4?horde::Chest:horde::RCalf;auto t=z.b[pb].p+(q_==-3?z.b[pb].q.turn({0,.08f,0}):armed::V3{0,q_==-4?.12f:0,0})-armed::V3{player.x,eyeHeight,player.z};float y=atan2(t.x,-t.z),e=atan2(t.y,len(t.x,t.z));player.yaw+=armed::man::round_(y-player.yaw)*.25f;player.pitch+=(e-player.pitch)*.25f;}}if(const char*fw=getenv("FOLLOW")){ // beside the first of them: how far, from which side, how high to look
     float d=2.4f,a=1.4f,h=0;sscanf(fw,"%f,%f,%f",&d,&a,&h);auto&z=horde::zed[0];float q=z.yaw+a;player.x=z.p.x+d*(float)sin(q);player.z=z.p.z-d*(float)cos(q);player.yaw=q+PI;resetMotion();player.pitch=atan2(z.p.y+h-(ground(player.x,player.z)+1.69f),d);}
    player.yaw+=turn/60;tick(1/60.f);display();save("reel"+std::to_string(10000+n++));}}
  if(getenv("SAY"))for(int k=0;k<horde::most;k++){auto&z=horde::zed[k];if(z.s==horde::Gone)continue;printf("zed %d state %d crawl %.0f hp %.0f cuts %d keep %d-%d lift %.0f rest %.1f:",k,z.s,z.crawl,z.hp,z.cuts,z.keepA,z.keepB,z.lift,z.rest);for(int q=0;q<z.cuts;q++)printf(" cut %d-%d",z.cut[q].from,z.cut[q].to);for(int b:{0,2,4,13,14,15,16,17,18,19,20})printf(" b%d %.2f",b,z.b[b].p.y-horde::floorOf(z.b[b].p.x,z.b[b].p.z,z.b[b].p.y));puts("");}
  armed::man::whole=false;return 0;}
#ifdef VEYRA_RAKT
 if(selftest&&getenv("VERSUS")){ // what he costs, the choices taken in turn so that heat falls on all alike
  for(int place:{3,1}){base(place);player.hour=10;player.pitch=-.12f;armed::bring(true);for(int i=0;i<100;i++)tick(1/60.f);std::vector<float> ms[5];static const char*nm[]={"empty hands","weapon only","soldier, shadow every second frame","soldier","soldier from outside"};
   for(int round=0;round<14;round++)for(int c=0;c<5;c++){armed::on=c>0;armed::man::placed=c>1;armed::man::halfShade=c==2;armed::man::whole=c==4;for(int i=0;i<8;i++){if(c>1){tick(1/60.f);}display();glFinish();if(i>3)ms[c].push_back(gpu::gpuMs);}}
   for(int c=0;c<5;c++){auto&v=ms[c];std::sort(v.begin(),v.end());printf("versus place %d %-36s median %.2f ms, p90 %.2f\n",place,nm[c],v[v.size()/2],v[v.size()*9/10]);}}
  return 0;}
 if((selftest||desktop)&&getenv("CROWD")){ // what a crowd costs: the same frame with and without it, turn about
  for(int place:{1,3}){setenv("AT",place==1?"1":"3",1);setup("horde");armed::still=false;horde::bite=nullptr;for(int i=0;i<40;i++)tick(1/60.f);std::vector<float> ms[3],cpu[3];int tris=0,near_=0;static const char*nm[]={"nobody","the crowd","the crowd, a third"};
   for(int round=0;round<16;round++)for(int c=0;c<3;c++){horde::on=c>0;static horde::Mood keep[horde::most];for(int k=0;k<horde::most;k++){keep[k]=horde::zed[k].s;if(c==2&&k%3)horde::zed[k].s=horde::Gone;}
    for(int i=0;i<7;i++){horde::on=true;double t=CACurrentMediaTime();if(c==1)horde::tick(1/600.f);double t2=CACurrentMediaTime();horde::on=c>0;if(c==1){cpu[1].push_back((t2-t)*1000);}if(c)horde::shown_=true;display();glFinish();if(i>3)ms[c].push_back(gpu::gpuMs);if(c==1){tris=horde::trianglesDrawn;}}
    for(int k=0;k<horde::most;k++)horde::zed[k].s=keep[k];horde::on=true;}
   for(int c=0;c<3;c++){auto&v=ms[c];std::sort(v.begin(),v.end());printf("crowd place %d %-20s median %.2f ms, p90 %.2f\n",place,nm[c],v[v.size()/2],v[v.size()*9/10]);}auto&v=cpu[1];std::sort(v.begin(),v.end());for(auto&z:horde::zed)near_+=z.s!=horde::Gone&&z.away<10;printf("crowd of %d, %d within 10 m, %d triangles in view, thinking %.2f ms (worst %.2f)\n",horde::alive,near_,tris,v[v.size()/2],v.back());}
  return 0;}
#endif
 if(selftest&&getenv("WAVES")){ int only=atoi(getenv("WAVES"))-1; // the whole fight, played by the steady player, in four places
  using namespace horde;for(int place:{1,3,0,2})for(int go=0;go<2;go++){if(only>=0&&go!=only)continue;base(place);player.hour=11;begin();dice.v=go*77+place;float t=0,low=100,ms=0;int seen=0,most_=0,w0=0,k0=0;printf("waves place %d %s:",place,go?"walking":"standing");for(int f=0;f<60*300&&phase!=Fallen;f++){steady(f,go?9:6.5f,go);auto q=CACurrentMediaTime();::tick(1/60.f);ms=mx(ms,(CACurrentMediaTime()-q)*1000);t+=1/60.f;low=mn(low,horde::health);most_=mx(most_,alive);if(phase==Lull&&w0!=wave){printf(" [%d: %.0fs, %d down, most at once %d, health low %.0f]",wave,t,killed-k0,most_,low);w0=wave;k0=killed;low=100;most_=0;}seen=wave;}
   printf(" %s in wave %d after %.0f s, %d down, %d heads, worst frame %.1f ms\n",phase==Fallen?"fell":"still up",seen,t,killed,heads,ms);if(phase==Wave_){int c=0;for(auto&z:zed)if(z.s>=Chase&&z.s<=Swipe&&c++<3)printf("   left over: %.0f m off, %.1f m higher, mood %d, going %.1f, way %.0f, stuck %.0f, water there %.1f\n",z.away,z.p.y-feet,z.s,z.going,wayFrom(z.p.x,z.p.z),z.stuck,waterAt(z.p.x,z.p.z)-z.p.y);printf("   wave: %d to come, %d sent, %d alive; the player stands in %.1f m of water\n",left_,sent,alive,waterAt(player.x,player.z)-feet);}memset(keys,0,sizeof keys);wantOff();leave();closeMenu();}
  return 0;}
 if(selftest&&getenv("FALLS")){ // three hundred deaths: none may fly, fold up, sink or twitch for ever
  using namespace horde;int bad=0;auto check=[&](bool ok,const char*what){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",what);};char say[200];check(ready,"the horde loads");
  int upside=0,n=0,late=0,under=0;float flew=0,stretch=0,went=0,lastT=0;RNG r{5};for(int round=0;round<16;round++){base(round%4==0?1:round%4==1?3:round%4==2?0:2);player.hour=10;begin();clock_=-1e6f;bite=nullptr;dice.v=round*991+3;int who[20],c=0;for(int i=0;i<20;i++){float a=r.next()*TAU,d=5+9*r.next();int k=add(player.x+d*cos(a),player.z+d*sin(a),2+3*r.next());if(k>=0)who[c++]=k;}for(int i=0;i<45;i++)::tick(1/60.f);
   V3 at0[20];for(int i=0;i<c;i++){auto&z=zed[who[i]];V3 d=unit(z.p-V3{player.x,feet,player.z});d.y=0;at0[i]=z.p;int b=i%3==0?Head:i%3==1?Chest:LThigh;drop(who[i],z.b[b].p,unit(d),i%2?4.2f:3.4f,b==Head);}
   float highest[20]={};for(int f=0;f<400;f++){::tick(1/60.f);for(int i=0;i<c;i++){auto&z=zed[who[i]];if(z.s!=Falling)continue;highest[i]=mx(highest[i],z.b[Hips].p.y-floorOf(z.b[Hips].p.x,z.b[Hips].p.z,z.b[Hips].p.y));for(int k=1;k<bonesN;k++){if(lost(z,k))continue;float want=size(z.J[k]-z.J[parent[k]])*z.tall,have=size(z.b[k].p-z.b[parent[k]].p);if(z.b[Hips].q.w==z.b[Hips].q.w&&f>12)stretch=mx(stretch,absf(have-want));}if(f>60&&z.b[Head].p.y-floorOf(z.b[Head].p.x,z.b[Head].p.z,z.b[Head].p.y)<z.b[Hips].p.y-floorOf(z.b[Hips].p.x,z.b[Hips].p.z,z.b[Hips].p.y)-.25f)upside++;}}
   for(int i=0;i<c;i++){auto&z=zed[who[i]];n++;if(highest[i]>2)printf("fall %d/%d from %.2f %.2f %.2f peak %.2f displacement %.2f %.2f %.2f\n",round,i,at0[i].x,at0[i].y,at0[i].z,highest[i],z.p.x-at0[i].x,z.p.y-at0[i].y,z.p.z-at0[i].z);if(z.s==Falling)late++;flew=mx(flew,highest[i]);went=mx(went,len(z.b[Hips].p.x-at0[i].x,z.b[Hips].p.z-at0[i].z));if(z.b[Hips].p.y<floorOf(z.b[Hips].p.x,z.b[Hips].p.z,z.b[Hips].p.y)-.06f)under++;}leave();}
  sprintf(say,"%d fell: hips never above %.2f m, slid at most %.1f m",n,flew,went);check(n>200&&flew<2.0f&&went<7,say);sprintf(say,"bones keep their length to %.0f mm",stretch*1000);check(stretch<.14f,say);sprintf(say,"%d frames upside down a second after, %d never came to rest, %d lie under the ground",upside,late,under);check(upside<n&&late<n/25&&under<=n/40,say);
  // The crowd: a minute of siege with nobody shooting must reach the player and stay sound.
  base(1);begin();bool sane=true;float far0=0;int most_=0,bites=0;static int hits;hits=0;float ms=0;for(int f=0;f<2400;f++){horde::health=100;keys['W']=f%500<200;player.yaw+=.004f;auto t=CACurrentMediaTime();horde::tick(1/60.f);{float q=(CACurrentMediaTime()-t)*1000;if(q>2)printf("  frame %d thought %.2f ms: survey %.2f chart %.2f arrivals %.2f\n",f,q,took[0],took[1],took[2]);ms=mx(ms,q);}::updateWalk(1/60.f);if(sinceHurt<.02f)hits++;most_=mx(most_,alive);for(auto&z:zed)if(z.s!=Gone)for(auto&b:z.b)if(!(absf(b.p.x)<5000&&absf(b.p.y)<2500&&b.q.w==b.q.w))sane=false;}memset(keys,0,sizeof keys);
  int close_=0,stuck_=0,inside=0;for(auto&z:zed)if(z.s>=Chase&&z.s<=Swipe){close_+=z.away<4;stuck_+=z.age>25&&z.away>15;inside+=z.away<.8f;}sprintf(say,"forty seconds of wave %d: up to %d at once, %d within 4 m, %d stuck far off, %d inside the player, struck %d times, worst frame of thought %.2f ms",wave,most_,close_,stuck_,inside,hits,ms);check(sane&&close_>3&&stuck_<=most_/8&&!inside&&hits>5,say);
  horde::health=8;for(int f=0;f<900&&phase!=Fallen;f++)horde::tick(1/60.f);check(phase==Fallen,"enough blows end it");for(int f=0;f<300;f++)::tick(1/60.f);check(menu&&page==PageFallen,"and the end offers another go");leave();closeMenu();check(!on&&!armed::on&&savedWalk==&player,"leaving gives the walk back");printf("horde: %d failed\n",bad);return bad!=0;}
 if(desktop||getenv("COMBAT_REEL")){
#include "tools/combat.inc"
 }
 if(selftest&&getenv("POWERS")){
#include "tools/powers.inc"
 }
 if(selftest&&getenv("BRAINS")){
#include "tools/brains.inc"
 }
 if(selftest&&getenv("PRESS")){
#include "tools/press.inc"
 }
 if(selftest&&getenv("SOUNDS")){
#include "tools/sounds.inc"
 }
 if(selftest&&getenv("WAYS")){
#include "tools/ways.inc"
 }
 if(selftest&&getenv("PACE")){
#include "tools/pace.inc"
 }
 if(selftest&&getenv("UNQUIET")){
#include "tools/unquiet.inc"
 }
 if(selftest&&getenv("HUNT")){
#include "tools/hunt.inc"
 }
 if(selftest&&getenv("RAID")){ // the whole story, played through by hand of the machine
  using namespace raid;int bad=0;auto say_=[&](bool ok,const char*w){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",w);};char t[220];auto run=[&](float s){for(int i=0;i<int(s*60);i++)::tick(1/60.f);};auto alive_=[&]{int n=0;for(auto&z:zed)n+=lives(z);return n;};
  base(3);float x0=player.x,z0=player.z,h0=player.hour;raid::begin();say_(raid::on&&phase==Camp&&armed::have[0],"it begins on the sand with the M4 in hand");{bool all=true;for(int w=0;w<armed::gunsN;w++)if(armed::there(w))all&=armed::armed_have(w)&&armed::rounds[w]>0;say_(all,"and with every other gun carried and loaded");}run(1);say_(black<.02f&&armed::on&&armed::now==0,"the picture is there within a second");run(4);say_((said[Ask1]||said[Go1])&&voiced(0),"the story opens within seconds, and its first answer is a recorded voice");for(int k=0;k<tales;k++)if(k<5||k==8)say_(voiced(k),"every answer in a conversation that can come up is recorded");
  sprintf(t,"camp stands %.0f m from the stone, %.1f m above the sea, slope %.2f",len(camp.x-ruby.x,camp.z-ruby.z),camp.y,slopeAt(camp.x,camp.z));say_(ground(camp.x,camp.z)>waterAt(camp.x,camp.z)+.6f&&coveAt(camp.x,camp.z)>.9f&&slopeAt(camp.x,camp.z)<.4f,t);sprintf(t,"the stone stands in the cave, %.0f m from the middle of the map, %d groups about",len(ruby.x,ruby.z),(int)dens.size());say_(ruby.y<relief(ruby.x,ruby.z)-9&&dens.size()>40,t);
  auto stand=[&](V3 q,V3 at){player.x=q.x;player.z=q.z;resetMotion();V3 d=at-V3{q.x,eyeHeight,q.z};player.yaw=atan2(d.x,-d.z);player.pitch=atan2(d.y,len(d.x,d.z));};
  for(int w=1;w<armed::gunsN;w++)armed::have[w]=false; // laid down, to try taking them up again
  for(int w=1;w<armed::gunsN;w++){if(!armed::there(w))continue;{V3 g=atCamp({lying[w].x,0,lying[w].z+1.1f});stand(g,pegPose(w).p);}run(.1f);sprintf(t,"the %s can be reached",armed::guns[w].called);say_(prompt()==w,t);keyEvent('E',true);keyEvent('E',false);run(.60f);say_(armed::pickup<=0&&armed::act==armed::Rest,"draw complete within 600 ms");run(1.f);say_(armed::have[w]&&armed::on&&armed::now==w&&armed::act==armed::Rest,"and is in his hands");}
  {
   hush();say(Go1,false);radio(.02f);radio(.02f,true);
   say_(saying<0&&queued==0,"a surge cuts off Rao");
   say(Heart1,false);radio(.02f,true);say_(saying==Heart1,"the stone can still speak");hush();
   auto saved=director;phase=Crossing;director.armed=true;
   for(int i=0;i<3;i++){
    auto&p=route.posts[i];say_(p.present,"dry reachable stop");
    stand(p.pos,p.pos+V3{0,1,-5});director.start(Calm,42);crossing(.01f);
    say_(route.stand<0&&director.beat==Calm,"walking past a post stays quiet");
    keyEvent('F',true);keyEvent('F',false);
    say_(route.stand==i&&director.beat==Build,"signalling explicitly starts the defence");
    int before_=gifts::self().progress;p.stood[0]=7;
    director.start(Surge,40);route.held=17.95f;route.targets=horde::killed-6;crossing(.1f);
    say_(p.won&&gifts::self().progress==before_+gifts::unitPost,"a defence is worth ten kills to whoever stood there");
   }
   float b=route.belief;harm(21,me()+V3{1,0,0});say_(route.belief<b,"damage weakens belief");
   b=route.belief;horde::heads++;crossing(.01f);say_(route.belief>b,"headshots restore belief");
   {auto& b=gifts::self();gifts::earn(200);b.progressOffer(.1f,true);say_(b.pending==1&&b.level==0,"three defences bring one vision, not three");
    float x=player.x;hand.serial=0;for(int i=0;i<20;i++)visionTick(1/60.f);say_(!hand.ready(),"a shot being fired cannot take a mark by accident");
    for(int i=0;i<90;i++)visionTick(1/60.f);say_(flowing()==0,"the world has stopped");
    auto* z=spawn(player.x+3,player.z+1);if(z){V3 was=z->p;for(int i=0;i<30;i++)::tick(1/60.f);say_(size(z->p-was)<.01f&&player.x==x,"nothing moves while the marks burn");z->s=horde::Gone;}
    visionLook(-900);visionTick(.01f);say_(hand.focus==0,"looking left chooses the left one");keys['2']=true;keyEvent('2',true);say_(b.level==0,"a held key repeats nothing");keyEvent('2',false);
    keyEvent('2',true);say_(b.level==1&&!b.pending,"a fresh press takes the mark");keyEvent('2',false);unsigned rank=b.spent();keyEvent('2',true);keyEvent('2',false);say_(b.spent()==int(rank),"and only once");
    for(int i=0;i<60;i++)visionTick(1/60.f);say_(flowing()==1,"and the world goes on");b=gifts::Build();b.active=true;}
   route=CrossingState();armed::reloadRate=1;armed::inscribed=0;armed::runePower=0;
   gifts::self().hp=horde::health=100;director=saved;phase=Camp;hush();
  }
  // Alone with one of each, quiet and loud.
  auto place_=[&](float d,bool caller=false){horde::clear();for(auto&q:dens)q.n=0;V3 p=atCamp({0,0,3.f+d});if(waterAt(p.x,p.z)-ground(p.x,p.z)>.3f)p=camp*2.f-p;player.x=p.x+d*(float)cos(campYaw);player.z=p.z+d*(float)sin(campYaw);resetMotion();player.yaw=atan2(p.x-player.x,player.z-p.z);player.pitch=0;Zed*k=spawn(p.x,p.z,caller);k->pace=3;k->limp=0;k->mind.t=99;return k;};
  armed::take(0);run(1);
#include "tools/feedback.inc"
  Zed*k=place_(7);run(6);sprintf(t,"standing still seven metres away, it does not know (mood %d)",(int)k->mind.mood);say_(lives(*k)&&k->mind.mood==horde::Rest,t);
  player.pitch=.9f;armed::trigger(true);run(.1f);armed::trigger(false);run(.2f);say_(k->mind.mood==horde::Hunt,"one shot and it comes");float hp=horde::health,low_=100;for(int i=0;i<420;i++){::tick(1/60.f);low_=mn(low_,horde::health);}sprintf(t,"and reaches you: health %.0f, at the lowest %.0f",hp,low_);say_(low_<hp||phase==raid::Dead,t);
  if(phase==raid::Dead){raid::again();run(.5f);}gifts::self().hp=horde::health=100;k=place_(30,true);rouse(*k,me(),2);run(4.f);sprintf(t,"the one that screams brings %d out of the ground",alive_()-1);say_(alive_()>=3,t);gifts::self().hp=horde::health=1000;
  {gifts::self().hp=horde::health=100;k=place_(7);rouse(*k,me(),2);float got=armed::harmNow;for(int i=0;i<8&&k->crawl<=0;i++){horde::hurt_(*k,horde::LCalf,k->b[horde::LCalf].p,{0,0,1},1,true);}(void)got;V3 was=k->p;float d0=size(was-me());run(3.f);sprintf(t,"without a leg it still comes, %.1f m in 3 s",d0-size(k->p-me()));say_(k->crawl>0&&d0-size(k->p-me())>.8f,t);say_((int)horde::pools.size()>4,"and leaves a road of blood");int n0=horde::killed;k->mind.sees=true;V3 e{player.x,eyeHeight,player.z};horde::shot(e,unit(k->b[horde::Head].p+k->b[horde::Head].q.turn({0,.06f,0})-e),60,true);say_(horde::killed==n0+1,"and one round to its head ends it");}
  {
   horde::Response mix;mix.hit(true,true);mix.hit(false,false);
   say_(mix.heads==1&&mix.kills==1&&mix.count==2,"a pellet cannot erase a preceding headshot");
   mix.finish(.02f);say_(mix.count==0&&mix.marker==horde::Response::Headshot,"one headshot response per penetrating volley");
   // A death in the preceding encounter restarts at the empty beach.
   armed::take(0);k=place_(3);phase=Crossing;armed::charge=0;
   say_(armed::on&&holds(),"wave test has a weapon equipped");
   gifts::self().set(gifts::Breakwater,3);gifts::self().level=3;gifts::self().at=me();
   int salvo=tide.casts;gifts::finish(0,false);say_(tide.casts==salvo,"partial magazine does not pulse");
   gifts::self().expended[0]=1;gifts::finish(0,true);say_(tide.casts==salvo,"one round spent is not a magazine");
   gifts::self().expended[0]=30;gifts::finish(0,true);say_(tide.casts==salvo+1,"an empty magazine sends the wave");
   V3 stood=k->p;k->hp=400;run(.6f);say_(size(k->p-stood)>.4f,"and it moves the hunter it reaches");
   gifts::finish(0,true);say_(tide.casts==salvo+1,"the same empty magazine cannot send another");
   mix.finish(2.6f);mix.hit(true,false);say_(mix.chain==1,"chain decays without a HUD timer");
   say_(subtitleSize==1,"the story can be read by default");say_(armed::have[0]&&armed::have[2]&&armed::armed_have(armed::flame)==gifts::wild,"every gun found is kept, and the flamethrower only where fire is being tried");
   say_(armed::dispersion(4,3,false,0,0)<armed::dispersion(0,3,false,0,0)&&
     armed::dispersion(0,0,false,0,0)<armed::dispersion(0,0,false,0,1),"SMG moving accuracy and controlled rifle bursts");
  }
  // Every sound of numbers, for a while, in the thick of it.
  {raid::leave();raid::quick=true;raid::begin();raid::quick=false;armed::have[0]=true;armed::bring(true);bool sane=true;double ms=0,most_=0;int seen=0,f=0;for(int d=0;d<14;d++){auto&q=dens[(d*5+3)%dens.size()];stand({q.x+12,0,q.z},{q.x,2,q.z});for(int i=0;i<150;i++,f++){gifts::self().hp=horde::health=100;if(phase==raid::Dead)break;keys['W']=i%90<50;keys[16]=i%60<30;if(i%23==0)armed::trigger(true);if(i%23==9)armed::trigger(false);player.yaw+=.02f;double a=CACurrentMediaTime();::tick(1/60.f);a=(CACurrentMediaTime()-a)*1000;ms+=a;most_=mx((float)most_,(float)a);seen=int(mx(seen,horde::alive));for(auto&z:zed)if(z.s!=horde::Gone)for(int b=0;b<horde::bonesN;b++){V3 v=z.b[b].p;float s=v.x+v.y+v.z;if(!(s==s)||absf(v.y)>3000)sane=false;}}}memset(keys,0,sizeof keys);armed::trigger(false);sprintf(t,"%d frames among them (%d at once, %d killed), a frame %.2f ms, longest %.1f",f,seen,horde::killed,ms/f,most_);say_(sane,t);}
  raid::leave();raid::quick=true;raid::begin();raid::quick=false;armed::have[0]=true;armed::bring(true);player.x=ruby.x+9;player.z=ruby.z+2;startBelow=true;resetMotion();run(1);sprintf(t,"in the great hall the story moves on (phase %d, eye %.1f over the floor)",(int)phase,eyeHeight-ruby.y);say_(phase==raid::Heart,t);
  {int shots=0;for(int s=0;s<3;s++){
    if(route.limit>0){
     float start=seamHp[s];hitSeam(s,ruby,{0,1,0},5000);
     say_(seamHp[s]==start&&!cine,"last seam rejects an early finishing blow");
     int peak=0;
     for(int j=0;j<60*61;j++){gifts::self().hp=horde::health=100;if(director.grab>0)raid::use();::tick(1.f/60);peak=std::max(peak,hunting);}
     sprintf(t,"hall held, peak %d hunters, %.1f seconds left",peak,route.limit);
     say_(route.limit==0&&peak>=60,t);
    }
    while(seamHp[s]>0&&shots<400){gifts::self().hp=horde::health=100;V3 e{player.x,eyeHeight,player.z},at=ruby+seams[s];raid::shot(e,unit(at-e),200,true);shots++;if(shots%12==0)::tick(1/60.f);if(cine)break;}if(cine)break;}sprintf(t,"the stone breaks after %d rounds",shots);say_(cine,t);}
  float up=0;int left0=alive_();for(int i=0;i<60*24;i++){::tick(1/60.f);up=mx(up,eyeHeight-above.y);if(!simulate&&(i==60*9||i==60*5))save(i==60*5?"breaking":"wave");}sprintf(t,"the eye rose %.0f m over the hill, %d of them were left and now %d",up,left0,alive_());say_(up>150&&alive_()==0,t);sprintf(t,"and he stands in the quiet cave (phase %d)",(int)phase);say_(phase==Quiet_&&!cine&&hollows::stand(player.x,player.z,feet).under,t);
  raid::leave();say_(!combatCue()&&!armed::mastery&&armed::reloadRate==1,"leaving clears combat cues and run upgrades");say_(len(player.x-x0,player.z-z0)<.6f&&absf(player.hour-h0)<.4f&&!armed::on&&!raid::on,"leaving gives the walk back as it was");printf("raid: %d failed\n",bad);return bad;}
#ifdef VEYRA_RAKT
 if(selftest&&getenv("WEATHERS")){ // does playing with the time and the weather leave anything behind?
  base(getenv("AT")?atoi(getenv("AT")):3);quality=getenv("Q")?atoi(getenv("Q")):1;player.quality=quality;player.fixed=0;auto mb=[]{task_vm_info_data_t v;mach_msg_type_number_t c=TASK_VM_INFO_COUNT;task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&v,&c);return v.phys_footprint/1048576.;};
  auto look_=[&](const char*w,int n){std::vector<float> g,c;for(int i=0;i<n;i++){double a=CACurrentMediaTime();tick(1/60.f);display();c.push_back((CACurrentMediaTime()-a)*1000);glFinish();g.push_back(gpu::gpuMs);}std::sort(g.begin(),g.end());std::sort(c.begin(),c.end());printf("%-26s gpu %.1f (p90 %.1f)  cpu %.1f (worst %.1f)  hour %.1f cloud %.2f rain %.2f  size %.2f  %.0f MB\n",w,g[n/2],g[n*9/10],c[n/2],c[n-1],player.hour,player.cloud,player.rain,ease,mb());};
  player.hour=10;player.preset=1;look_("settling",90);look_("start",60);for(int r=0;r<3;r++){player.hour=10;player.preset=1;
   for(int k=0;k<12;k++){cycle(RowHour,1);for(int i=0;i<6;i++){tick(1/60.f);display();}}look_("after 18 hours by hand",40);for(int k=0;k<8;k++){player.preset=k%5;for(int i=0;i<16;i++){tick(1/60.f);display();}}
   player.hour=13;player.preset=3;player.rain=.97f;player.cloud=.97f;look_("in the rain",40);player.preset=4;player.rain=0;look_("in the fog",40);player.hour=.5f;player.preset=1;player.cloud=.05f;look_("at night",40);player.hour=6.2f;look_("at sunrise",40);player.hour=10;player.preset=1;player.cloud=.05f;player.mist=.01f;player.rain=player.wet=0;look_("back to the start",60);}
  return 0;}
 if(selftest&&getenv("MOMENTS")){ // what a change of hour costs while it settles, and what blood on the ground costs, turn about
  base(3);quality=player.quality=getenv("Q")?atoi(getenv("Q")):2;player.fixed=0;player.hour=10;auto med=[](std::vector<float> v){std::sort(v.begin(),v.end());return v.empty()?0.f:v[v.size()/2];};auto one=[&]{tick(1/60.f);display();glFinish();return gpu::gpuMs;};for(int i=0;i<120;i++)one();
  std::vector<float> still,after[8];for(int r=0;r<5;r++){for(int i=0;i<30;i++)still.push_back(one());cycle(RowHour,1);cycle(RowHour,1);for(int w=0;w<8;w++)for(int i=0;i<12;i++)after[w].push_back(one());}
  printf("moments: standing %.1f ms; after the hour is moved, each fifth of a second:",med(still));for(auto&v:after)printf(" %.1f",med(v));printf("\n");player.hour=10;for(int i=0;i<40;i++)one();
  player.pitch=-.35f;std::vector<float> dry,wet;RNG q{7};for(int r=0;r<12;r++){horde::pools.clear();armed::stains=horde::soaked;for(int i=0;i<9;i++){float g=one();if(i>3)dry.push_back(g);}for(int i=0;i<700;i++){float a=player.yaw+(q.next()-.5f)*1.5f,d=1.5f+14*q.next(),x=player.x+d*sin(a),z=player.z-d*cos(a);horde::splat({x,ground(x,z),z},{0,1,0},.4f,.5f+.7f*q.next());}for(int i=0;i<9;i++){float g=one();if(i>3)wet.push_back(g);}}printf("moments: clean ground %.1f ms, soaked with 700 pools %.1f ms\n",med(dry),med(wet));return 0;}
#endif
 if(selftest&&getenv("MANY")){ // three hundred made at random: every shape holds together at every pace, standing, walking, running and crawling
  using namespace horde;int bad=0;auto say=[&](bool ok,const char*w){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",w);};char t[240];base(1);clear();on=true;phase=Off;dice.v=77;bool sane=true;float torn=0,sink_=0,jump=0,tall0=9,tall1=0,ms=0;int n=0,worst=0;std::vector<unsigned> seen;
  for(int i=0;i<300;i++){for(auto&z:zed)z.s=Gone;int k=add(places[3].x,places[3].z,3);Zed&z=zed[k];
   if(z.cuts||(human?z.who>=castN:z.who>=3&&z.who!=5)||absf(z.sh.legs-1)>.046f||absf(z.sh.arms-1)>.051f||absf(z.sh.limb-1)>.121f||z.sh.belly>.041f)sane=false;
   z.away=5;z.mind.on=true;z.mind.sees=false;z.yaw=1;for(float v:{0.f,.7f,2.f,3.4f,4.7f,-1.f}){z.crawl=v<0;z.crawlFor=0;V3 was[bonesN],v0[bonesN];for(int f=0;f<70;f++){z.going=v<0?.9f:v;z.age+=1/60.f;auto T=CACurrentMediaTime();pose(z,1/60.f);ms+=(CACurrentMediaTime()-T)*1000;n++;float low=9;
     for(int b=0;b<bonesN;b++){V3 p=z.b[b].p;float q=p.x+p.y+p.z+z.b[b].q.w;if(!(q==q)||size(p-z.p)>4)sane=false;if(b){float want=size(z.J[b]-z.J[parent[b]])*z.tall;torn=mx(torn,absf(size(z.b[b].p-z.b[parent[b]].p)-want));}low=mn(low,p.y-floorOf(p.x,p.z,p.y));if(f>30){float m=size((p-was[b])-v0[b]);if(m>jump){jump=m,worst=b;if(m>.165f)printf("  jump %.0f mm bone %d style %d speed %.1f crawl %d frame %d\n",m*1000,b,int(hash1(z.tint^0x51f3u)>>12)%7,v,int(z.crawl>0),f);}}if(f>28)v0[b]=p-was[b];was[b]=p;}if(f>40)sink_=mn(sink_,low);}}
   float h=(z.J[Head].y+.2f*z.sh.head)*z.tall;tall0=mn(tall0,h);tall1=mx(tall1,h);seen.push_back(unsigned(h*200)*31u+unsigned(z.sh.arms*200)*977u+z.who*7u+unsigned(z.sh.deep*200)*131u+unsigned(z.sh.shoulders*200)*65537u);}
  std::sort(seen.begin(),seen.end());int alike=0;for(size_t i=1;i<seen.size();i++)alike+=seen[i]==seen[i-1];sprintf(t,"300 bodies from %.2f to %.2f m tall, all numbers sound",tall0,tall1);say(sane,t);sprintf(t,"%d of them share a build with another",alike);say(alike<3,t);sprintf(t,"bones stay joined to %.1f mm",torn*1000);say(torn<.012f,t);sprintf(t,"nothing sinks deeper than %.0f mm",-sink_*1000);say(sink_>-.09f,t);sprintf(t,"no joint jumps more than %.0f mm in a frame (bone %d)",jump*1000,worst);say(jump<.165f,t);sprintf(t,"each costs %.4f ms to move",ms/n);say(ms/n<.02f,t);clear();on=false;printf("many: %d failed\n",bad);return bad;}
#include "tools/pose-review.inc"
 if(selftest&&getenv("MAN")){ // the soldier: feet that do not slide, joints that do not jump
  using namespace armed::man;using armed::V3;using armed::size;auto&bind=armed::man::bind;int bad=0;auto check=[&](bool ok,const char*what){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",what);};char say[200];
  check(armed::loaded&&ready,"the soldier loads");
#include "tools/fit.inc"
  struct Way{const char*name;const char*keys;bool aim;float most;};for(Way w:{Way{"walking","W",0,.35f},{"aimed walking","W",1,.30f},{"sprinting","W^",0,1.2f},{"stepping sideways","D",0,.45f},{"walking backwards","S",0,.45f},{"walking slantwise","WA",0,.45f},{"standing","",0,.02f}}){
   base(1);step();keyEvent('G',true);keyEvent('G',false);for(int i=0;i<90;i++)tick(1/60.f);for(const char*c=w.keys;*c;c++)keys[*c=='^'?16:(int)*c]=true;armed::wantAim=w.aim;for(int i=0;i<60;i++)tick(1/60.f);
   V3 last[2]={footAt[0],footAt[1]};bool down[2]={footDown[0],footDown[1]};float slide=0,far_=0,under=0,short_=0;int n=0,touch=0;for(int i=0;i<150;i++){tick(1/60.f);for(int s=0;s<2;s++){V3 d=footAt[s]-last[s];if(footDown[s]&&down[s]){slide+=len(d.x,d.z)*60;n++;}touch+=footDown[s];last[s]=footAt[s];down[s]=footDown[s];float h=floorAt(footAt[s].x,footAt[s].z,feet);under=mx(under,h+bind[LegL+Foot_].y-.03f-footAt[s].y);}short_=mx(short_,farHand);far_=mx(far_,sink);}
   sprintf(say,"%s at %.1f m/s: a standing foot slides %.2f m/s, on the ground %.0f%% of the time, hips drop %.2f, hands miss by %.0f mm",w.name,len(vx,vz),slide/mx(1,n),touch/3.f,far_,short_*1000);check(slide/mx(1,n)<w.most&&under<.05f&&short_<.02f,say);memset(keys,0,sizeof keys);armed::wantAim=false;}
  base(1);step();keyEvent('G',true);keyEvent('G',false);RNG r{11};struct J{float v;int f,b;char s[90];};std::vector<J> js;int hush=3;V3 was[Bones],wasV[Bones];bool sane=true;int still_=0;float ms=0;
  auto t0=std::chrono::steady_clock::now();for(int i=0;i<6000;i++){float k=r.next();if(k<.01f)keyEvent('R',true),keyEvent('R',false);else if(k<.02f)keyEvent('Q',true),keyEvent('Q',false);else if(k<.03f)leap=true;if(r.next()<.02f){keys['W']=r.next()<.6f;keys['S']=!keys['W']&&r.next()<.4f;keys['A']=r.next()<.3f;keys['D']=!keys['A']&&r.next()<.3f;keys[16]=r.next()<.4f;armed::wantAim=r.next()<.3f;}static float vyaw=0,vp=0;if(r.next()<.03f){vyaw=(r.next()-.5f)*8;vp=(r.next()-.5f)*2;}if(r.next()<.05f)vyaw=vp=0;player.yaw+=vyaw/60;player.pitch=clamp(player.pitch+vp/60,-1.45f,1.45f);
   U a0=cameraArrival;tick(1/60.f);for(float v:mats)if(!(absf(v)<1e4f))sane=false;for(float v:viewMats)if(!(absf(v)<1e4f))sane=false;
   for(int b:{(int)Hip,(int)Spine2,(int)Head,ArmL+Fore1,ArmL+Hand,ArmR+Fore1,ArmR+Hand,LegL+Calf1,LegL+Foot_,LegR+Calf1,LegR+Foot_}){V3 p=bone[b].p+anchor-V3{player.x,0,player.z},v=p-was[b];if(a0!=cameraArrival)hush=3;if(!hush){J q{size(v-wasV[b]),i,b,{}};if(q.v>.05f)snprintf(q.s,90,"speed %.1f moving %.2f air %d turn %.1f act %d phase %.2f sink %.2f back %.1f",len(vx,vz),moving,(int)airborne,vyaw,(int)armed::act,phaseNow,sink,back_);js.push_back(q);}was[b]=p;wasV[b]=v;}if(hush)hush--;if(waterAt(player.x,player.z)-feet>.5f){base(1);keyEvent('G',true);keyEvent('G',false);still_++;hush=3;}}
  ms=std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-t0).count()/6000;std::sort(js.begin(),js.end(),[](const J&p,const J&q){return p.v>q.v;});sprintf(say,"6000 frames of anything keep every bone sound; a frame of thinking takes %.3f ms in all",ms);check(sane,say);
  sprintf(say,"sharpest change of pace: %.0f mm in one frame, one in a thousand %.0f, one in a hundred %.0f",js[0].v*1000,js[js.size()/1000].v*1000,js[js.size()/100].v*1000);check(js[js.size()/1000].v<.15f,say);int shown_=0,lastF=-99;for(auto&j:js){if(abs(j.f-lastF)<5)continue;if(shown_++>14)break;lastF=j.f;printf("  %.0f mm at frame %d, bone %d: %s\n",j.v*1000,j.f,j.b,j.s);}
  memset(keys,0,sizeof keys);printf("soldier: %d failed\n",bad);return bad!=0;}
 if(selftest&&getenv("ARMS")){ // the weapons, worked through the real keys
  int bad=0;auto check=[&](bool ok,const char*what){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",what);};auto key=[&](int k){keyEvent(k,true);keyEvent(k,false);};char say[160];
  bool sane=true;auto run=[&](int n){for(int i=0;i<n;i++){tick(1/60.f);armed::place();for(float v:armed::bones)if(!(absf(v)<1e4f))sane=false;if(!(player.pitch<=1.49f&&player.pitch>=-1.49f))sane=false;}};
  check(armed::loaded,"the weapons load");base(1);step();player.pitch=-.3f;run(20);check(!armed::on&&aimZoom==1,"a walk begins with empty hands");armed::trigger(true);run(30);check(armed::shots==0,"and cannot fire");armed::wantFire=false;
  key('G');run(90);check(armed::on&&armed::act==armed::Rest,"G brings the rifle up");float p0=player.pitch;int s0=armed::shots;armed::trigger(true);run(60);armed::wantFire=false;int n=armed::shots-s0;sprintf(say,"one second on the trigger fires %d rounds, wanted 13 or 14",n);check(n==13||n==14,say);sprintf(say,"the view climbs %.1f degrees and stays in hand",(player.pitch-p0)*57.3f);check(player.pitch-p0>.01f&&player.pitch-p0<.16f,say);
  run(60);sprintf(say,"and settles back to %.1f",(player.pitch-p0)*57.3f);check(player.pitch-p0<.02f,say);
  key('R');check(armed::act==armed::Reloading,"R reloads");int t=0;while(armed::act==armed::Reloading&&t<400){run(1);t++;}sprintf(say,"a quick reload takes %.2f s and leaves one in the chamber (%d)",t/60.f,armed::rounds[0]);check(armed::rounds[0]==31&&t<140,say);
  armed::trigger(true);for(t=0;t<400&&armed::rounds[0]>0;t++)run(1);check(armed::rounds[0]==0,"holding on empties it");armed::wantFire=false;for(t=0;t<400&&(armed::rounds[0]==0||armed::act!=armed::Rest);t++)run(1);sprintf(say,"an empty rifle reloads itself, ready in %.2f s",t/60.f);check(armed::rounds[0]==30&&t<170,say);
  key('2');for(t=0;t<300&&!(armed::now==1&&armed::act==armed::Rest);t++)run(1);sprintf(say,"the pistol is drawn in %.2f s the first time",t/60.f);check(armed::now==1&&t<110,say);key('1');run(60);key('2');for(t=0;t<300&&!(armed::now==1&&armed::act==armed::Rest);t++)run(1);sprintf(say,"and %.2f s after that",t/60.f);check(t<50,say);
  s0=armed::shots;armed::trigger(true);run(60);armed::wantFire=false;check(armed::shots-s0==1,"holding the pistol fires once");for(int i=0;i<6;i++){armed::trigger(true);run(4);armed::wantFire=false;run(5);}sprintf(say,"six quick clicks fire %d",armed::shots-s0-1);check(armed::shots-s0-1==6,say);s0=armed::shots;run(20);armed::trigger(true);armed::trigger(false);run(10);check(armed::shots-s0==1,"a tap shorter than a frame still fires");
  armed::wantAim=true;run(40);check(armed::aim==1&&aimZoom<.95f,"aiming narrows the view");
  {using namespace armed;auto m=(root*pose[0]).at(guns[now].sight);sprintf(say,"the sight sits %.1f mm off the middle of the eye",1000*len(m.x,m.y));check(len(m.x,m.y)<.004f,say);}armed::wantAim=false;
  RNG r{7};for(int i=0;i<4000;i++){float k=r.next();if(k<.02f)key('R');else if(k<.04f)key('Q');else if(k<.05f)key('E');else if(k<.053f)key('G');else if(k<.06f)key(' ');if(r.next()<.06f)armed::trigger(!armed::wantFire);if(r.next()<.03f)armed::wantAim=!armed::wantAim;keys['W']=r.next()<.7f;keys[16]=r.next()<.4f;if(r.next()<.1f)look((r.next()-.5f)*900,(r.next()-.5f)*300);run(1);}
  memset(keys,0,sizeof keys);armed::wantFire=armed::wantAim=false;sprintf(say,"4000 frames of anything at all keep every bone in place (%zu bits, %zu marks)",armed::bits.size(),armed::marks.size());check(sane&&armed::bits.size()<=430&&armed::marks.size()<=140,say);
  if(armed::on)key('G');run(5);check(!armed::on&&aimZoom==1,"G puts them away");
  if(!armed::on)key('G');run(90);int kinds[7]={};double worst=0;for(int i=0;i<3000;i++){float a=r.next()*TAU,e=(r.next()-.55f)*1.2f;double t0=CACurrentMediaTime();if(i%30==0)arrive(i/30%3);auto s=armed::trace(armed::eyeAt(),{(float)(cos(a)*cos(e)),(float)sin(e),(float)(sin(a)*cos(e))},420);worst=mx(worst,i%30?CACurrentMediaTime()-t0:0);kinds[s.stuff]++;bool c;if(s.stuff&&armed::inside(armed::eyeAt()+armed::V3{(float)(cos(a)*cos(e)),(float)sin(e),(float)(sin(a)*cos(e))}*(s.far*.98f),c)&&s.far>3)kinds[0]+=0;}
  sprintf(say,"3000 shots strike soil %d stone %d wood %d water %d sand %d snow %d sky %d, slowest %.2f ms",kinds[1],kinds[2],kinds[3],kinds[4],kinds[5],kinds[6],kinds[0],worst*1000);check(kinds[1]&&kinds[2]&&kinds[3]&&kinds[4]&&worst<.004,say);
  {// Smoothness: how sharply the gun and both hands change speed from one frame to the next, outside of the kick of a shot.
   using namespace armed;base(1);on=false;next_=0;first[0]=first[1]=true;bring(true);V3 a[3]={},b[3]={};int f=0;struct J{float v;int f,act,gun;float head;int what;};std::vector<J> js;V3 g1{},g2{};int since=0;
   auto go=[&](int n){for(int i=0;i<n;i++){int wasGun=now;::tick(1/60.f);armed::place();if(now!=wasGun)since=0;since++;int L=rigs[now].find("L_wrist"),R_=rigs[now].find("R_wrist");V3 c[3]={(root*pose[0]).p,(root*pose[L]).p,(root*pose[R_]).p};
     if(since>3&&sinceShot>.25f)for(int q=0;q<3;q++){V3 acc=c[q]-b[q]*2+a[q];js.push_back({size(acc),f,act,now,head_,q});}for(int q=0;q<3;q++)a[q]=b[q],b[q]=c[q];f++;}};
   (void)g1;(void)g2;go(120);go(240);key('R');go(1);reload();for(int k=0;k<2;k++){rounds[now]=12;key('R');go(180);rounds[now]=0;key('R');go(200);key('E');go(70);wantAim=true;go(40);wantAim=false;go(40);keys['W']=keys[16]=true;go(90);keys['W']=keys[16]=false;go(60);key(k?'1':'2');go(120);}
   std::sort(js.begin(),js.end(),[](const J&p,const J&q){return p.v>q.v;});const char*an[]={"rest","fire","reload","hide","draw","strike"};int shown_=0;float lastF=-99;for(auto&j:js){if(absf(j.f-lastF)<4)continue;if(shown_++>9)break;lastF=j.f;printf("  jerk %.1f mm at frame %d %s %s clip %.1f %s\n",j.v*1000,j.f,guns[j.gun].name,an[j.act],j.head,j.what==0?"gun":j.what==1?"left":"right");}
   check(js[0].v<.090f,"no hand or gun ever jumps");}
  key('G');printf("%s\n",bad?"WEAPON TEST FAILED":"All weapon checks passed");return bad?1:0;}
 if(selftest){
  int bad=0;auto check=[&](bool ok,const char*what){if(!ok)bad++;printf("%s %s\n",ok?"PASS":"FAIL",what);};
  auto at=[&](float x,float y,int phase){uiPointer(x/ux,y/uy,phase);};
  auto key=[&](int k){keyEvent(k,true);keyEvent(k,false);};
  if(getenv("WORLDS")){base(0);step();
  // A new game, another, back to the one before, and home to the very spot.
  {char home[600];snprintf(home,600,"%s/self.bin",outDir.c_str());const char*was=savePath;savePath=home;player.key=seed;U first=seed;float hx=player.x,hz=player.z;menu=showMap=0;
   auto sail=[&](int limit){int n=0;for(;islandAsked&&n<limit;n++){step();if(!worldInline)usleep(16000);}return n;};
   recall(true);menu=1;turnTo(PageStart);sel=RowNew;key(13);check(page==PageName&&offered[0],"New game asks for a name and suggests one");
   for(const char*c="Night 7";*c;c++){char q[2]={*c,0};uiText(q);}key('W');key('L');key('M');check(!strcmp(typed,"Night 7")&&!showMap&&!lampOn&&sel==RowCreate,"letters go into the name and nowhere else");uiText("012345678901234567890123456789");check(strlen(typed)==24,"a long name stops at the edge");typed[7]=0;save("naming");
   key(13);step();check(seed==first&&!menu&&islandAsked,"the word shows before the land is made");
   step();step();check(worldBusy==1,"the world is made on a thread of its own");{State w=player;key(27);key('M');at(ux*.5f,uy*.5f,PointDown);saveGame();step();check(!menu&&!showMap&&w.x==player.x,"keys, clicks and saves wait meanwhile");}save("making");
   int drawn=sail(9000);printf("  %d pictures shown while it was made\n",drawn);U one=seed;check(shape.wild&&one!=first&&player.key==one&&drawn>60,"New game raises a new world and the window stays alive");
   check(walkable(player.x,player.z)&&!hitsTrunk(player.x,player.z),"it starts on sound ground");float ox=player.x+=0,oz=player.z;save("newWorld");
   worldInline=true;menu=1;turnTo(PageStart);sel=RowNew;key(13);uiText("Second one");key(13);sail(9);U two=seed;check(shape.wild&&two!=one,"a second new game raises another");
   check(worlds.size()==3&&!strcmp(worlds[0].name,"Second one")&&!strcmp(worlds[1].name,"Night 7"),"both are listed by the names they were given");
   openMenu();turnTo(PageWorlds);sel=RowWorld+1;key(13);sail(9);check(seed==one&&len(player.x-ox,player.z-oz)<.5f&&!strcmp(worlds[0].name,"Night 7"),"choosing a world by name leads back to the same spot");
   openMenu();turnTo(PageWorlds);sel=RowRename;key(13);check(renaming&&!strcmp(typed,"Night 7"),"rename starts from the old name");for(int k=0;k<9;k++)uiErase();uiText("Kaveri");key(13);check(!strcmp(worlds[0].name,"Kaveri")&&page==PageWorlds,"and keeps the new one");
   {recall(true);check(worlds.size()==3&&!strcmp(worlds[0].name,"Kaveri")&&worlds[0].s.key==one,"the list survives a restart");}
   openMenu();turnTo(PageWorlds);sel=RowWorld+2;key(13);sail(9);check(seed==first&&!shape.wild&&len(player.x-hx,player.z-hz)<.5f,"the island at home still has its walker");
   worldInline=false;savePath=was;worlds.clear();for(const char*t:{"",".home",".last",".music",".worlds",".worlds.new"})remove((std::string(home)+t).c_str());menu=showMap=0;}
   printf("%s\n",bad?"SELF TEST FAILED":"All world checks passed");return bad!=0;}
  auto onRow=[&](int r,int phase){auto q=rowAt_[r];at(q.x+40,q.y+q.h*.5f,phase);};
  // The start screen, and every page behind it, by mouse and by key.
  base(0);menu=1;turnTo(PageStart);step();
  key('M');check(!showMap&&menu,"the map stays shut on the start screen");key('O');check(!photo,"and so does photo mode");key(27);check(menu&&page==PageStart,"Esc stays on the start screen");
  for(int root:{PageStart,PagePause})for(int pg:{root,(int)PageSettings,(int)PageControls,(int)PageWorlds,(int)PageName}){turnTo(root);turnTo(pg);step();bool all=true,fits=menuYy>=0&&menuYy+menuH<=uy+.5f;float last=-1;
   for(int r:rowsOf(pg)){onRow(r,PointMove);all&=sel==r&&rowAt_[r].y>last;last=rowAt_[r].y;}
   for(size_t k=0;k<rowsOf(pg).size();k++)key(40);all&=sel==rowsOf(pg).back();char say[90];snprintf(say,sizeof say,"root %d page %d: mouse and arrows find every row, and it fits",root,pg);check(all&&fits,say);}
  turnTo(PageStart);step();onRow(RowSettings,PointDown);check(page==PageSettings,"a click opens the settings");step();onRow(RowBack,PointDown);check(page==PageStart&&sel==RowSettings,"Back returns to the row it came from");
  sel=RowControls;key(13);check(page==PageControls,"Return opens the controls");key(27);check(page==PageStart&&menu,"Esc leads back to the start screen");
  wayChosen=QuietWalk;step();onRow(RowWalk,PointDown);check(!menu,"the first row starts the walk");key(27);step();check(menu&&page==PagePause,"after that Esc pauses");
  at(ux-20,uy*.5f,PointDown);check(!menu,"a click beside the card closes it");openMenu();turnTo(PageSettings);tab=TabSound;step();
  auto rail=[&](int r,float t,int phase){auto q=rowAt_[r];at(menuX+menuPad+slideX+slideW*t,q.y+q.h*.5f,phase);};
  rail(RowSound,.75f,PointDown);check(absf(player.volume-.75f)<.01f,"click sets the sound slider");
  rail(RowSound,2,PointDrag);check(player.volume==1,"drag keeps hold beyond the slider end");at(0,0,PointUp);
  // Time and weather by hand are there for building the game, not for playing it.
  for(int t=0;t<tabsN;t++){tab=tabAt(t);bool shown=false;for(int r:rowsOf(PageSettings))shown|=r==RowHour||r==RowWeather;check(!shown||developer(),"no building tools among the settings");}
  tab=TabGame;step();
  if(developer()){rail(RowHour,0,PointDown);check(player.hour<.3f,"time slider starts at midnight");at(0,0,PointUp);}
  key('L');check(lampOn,"L enables the lamp in the menu");key('L');check(!lampOn,"L disables it");
  int c0=player.preset;if(developer()){auto q=rowAt_[RowWeather];at(q.x+q.w-6,q.y+15,PointDown);check(player.preset==(c0+1)%5,"weather steps forward on the right");
   char v_[48];at(q.x+q.w-24-measure(valueOf(RowWeather,v_),14)-10,q.y+15,PointDown);check(player.preset==c0,"and back on the arrow before it");}
  int q0=player.quality;sel=RowDetail;key(39);check(player.quality==(q0+1)%3,"right arrow cycles detail");key(37);
  check(player.quality==q0,"left arrow restores detail");
  key(27);check(menu&&page==PagePause,"Esc leaves a page first");
  sel=RowMap;key(39);check(menu&&!showMap,"arrows do not open the map row");
  key(13);check(showMap&&!menu,"Return opens the map");step();
  at(sheetX+sheetS*.6f,sheetY+sheetS*.4f,PointMove);uiWheel(6);step();check(chartE<4000&&zoomMap,"scroll zooms the map");
  float cx=wantX;at(sheetX+300,sheetY+300,PointDown);at(sheetX+200,sheetY+300,PointDrag);at(sheetX+200,sheetY+300,PointUp);check(wantX>cx+50&&showMap,"drag moves the map");
  key('G');step();check(chartE==8196,"G returns to the whole island");
  auto s4=landingSpot(3);float X=chartU(s4.x),Y=chartV(s4.z);at(X,Y,PointDown);at(X,Y,PointUp);step();check(showMap&&pin.on&&len(pin.x-s4.x,pin.z-s4.z)<12,"a click on the map drops a pin and stays on the map");
  check(goPlate.w>0,"the pin has a button");check(pin.name&&!strcmp(pin.name,places[3].name),"a click on a place knows its name");{float gx=pin.x,gz=pin.z;at(goPlate.x+goPlate.w*.5f,goPlate.y+goPlate.h*.5f,PointDown);check(!showMap&&len(player.x-gx,player.z-gz)<.01f&&!pin.on,"the button teleports to the pin");}
  {// Anywhere at all: five hundred clicks spread over the whole map.
   RNG r{99};int bad_=0,wet_=0,far_=0;for(int k=0;k<500;k++){float x=(r.next()-.5f)*7800,z=(r.next()-.5f)*7800;if(!dropPin(x,z)){float u,t;if(hollows::at(x,z,u,t)>=0)continue; /* solid rock beside a cave: the map says so */ bad_++;printf("  teleport %d: no pin at %.1f %.1f\n",k,x,z);continue;}if(len(pin.x-x,pin.z-z)>120)far_++;wet_+=pin.water;teleport();
    float best=0;for(int q=0;q<8&&!pin.water;q++){float X_=player.x,Z_=player.z;for(int n=0;n<12;n++)if(!stepOn(player.x+.09f*cos(q*PI/4),player.z+.09f*sin(q*PI/4)))break;best=mx(best,len(player.x-X_,player.z-Z_));player.x=X_;player.z=Z_;}
    bool shut=ground(player.x,player.z)>waterAt(player.x,player.z)&&best<.8f,low=eyeHeight<ground(player.x,player.z)+.3f;if(shut||low){bad_++;printf("  teleport %d to %.1f %.1f: %s, can move %.2f m, eye %.2f over ground %.2f\n",k,player.x,player.z,shut?"shut in":"low",best,eyeHeight,ground(player.x,player.z));}}
   char say[120];snprintf(say,sizeof say,"500 teleports all over the map leave room to move (%d in water, %d moved over 120 m)",wet_,far_);check(!bad_,say);}
  base(2);for(int k='1';k<='9';k++){float x=player.x;key(k);if(player.x!=x)check(false,"number keys no longer move the walker");}
  State before=player;float eyeB=eyeHeight;key('O');check(photo,"O opens photo mode");
  keys['W']=true;for(int i=0;i<200;i++)step();keys['W']=false;check(len(player.x-before.x,player.z-before.z)<=photoReach+.01f&&len(player.x-before.x,player.z-before.z)>1,"camera moves and stays near the walker");
  player.pitch=-1.2f;keys['W']=true;for(int i=0;i<200;i++)step();keys['W']=false;check(eyeHeight>ground(player.x,player.z)+.2f,"camera stays above the ground");
  char path[600];sprintf(path,"%s/selftest.bin",outDir.c_str());savePath=path;saveGame();savePath=nullptr;
  State back;FILE*f=fopen(path,"rb");bool read=f&&fread(&back,1,sizeof back,f)==sizeof back&&fgetc(f)==EOF;if(f)fclose(f);remove(path);
  check(read&&sizeof(State)==72&&back.x==before.x&&back.z==before.z&&back.yaw==before.yaw,"a save made in photo mode keeps the walker, same file size");
  photoDial=5;key(38);key(13);check(!photoHold&&!photoWriter,"tests cannot take a photo");
  key('O');check(!photo&&player.x==before.x&&player.yaw==before.yaw&&player.grade==before.grade&&absf(eyeHeight-eyeB)<.001f&&photoLens==0,"leaving puts the walker back");
  {// Saves under the rock, and saves from before there was any.
   base(0);auto&h=hollows::site[0];player.x=h.x+10;player.z=h.z-50;startBelow=true;resetMotion();step();float was=eyeHeight;State mark=player;
   savePath=path;saveGame();savePath=nullptr;State in;f=fopen(path,"rb");bool ok=f&&fread(&in,1,sizeof in,f)==sizeof in;if(f)fclose(f);remove(path);
   check(ok&&(in.fixed&2)&&(in.fixed&1)==mark.fixed&&eyeHeight<h.base+12,"a save made in a cave says so");
   base(0);startBelow=in.fixed&2;in.fixed&=1;player=in;resetMotion();settleIn();check(absf(eyeHeight-was)<.4f&&len(player.x-mark.x,player.z-mark.z)<.01f,"and wakes in the cave, not on the hill above");
   RNG r{4711};int stuck=0,moved=0;for(int k=0;k<400;k++){int i=k&1;auto&e=hollows::extent[i];auto&t=hollows::site[i];base(0);player.x=t.x+mix(e.u0,e.u1,r.next());player.z=t.z-mix(e.t0,e.t1,r.next());float X=player.x,Z=player.z;startBelow=false;resetMotion();settleIn();moved+=len(player.x-X,player.z-Z)>.01f;
    auto s=standing(player.x,player.z);float best=0;for(int q=0;q<8;q++){float x=player.x,z=player.z;for(int n=0;n<12;n++)if(!stepOn(player.x+.09f*cos(q*PI/4),player.z+.09f*sin(q*PI/4)))break;best=mx(best,len(player.x-x,player.z-z));player.x=x;player.z=z;}
    if(s.wall||s.roof-s.floor<1.8f||best<.8f)stuck++;}
   int shut=0;for(int k=0;k<400;k++){auto&t=grove[size_t(r.next()*(woods-1))];if(!blocks(t))continue;base(0);player.x=t.x+.3f*trunkRadius(t)*(r.next()-.5f);player.z=t.z+.3f*trunkRadius(t)*(r.next()-.5f);startBelow=false;resetMotion();settleIn();
    float best=0;for(int q=0;q<8;q++){float x=player.x,z=player.z;for(int n=0;n<12;n++)if(!stepOn(player.x+.09f*cos(q*PI/4),player.z+.09f*sin(q*PI/4)))break;best=mx(best,len(player.x-x,player.z-z));player.x=x;player.z=z;}
    if(hitsTrunk(player.x,player.z)||best<.8f)shut++;}
   check(!shut,"400 old saves where a tree now stands all wake beside it");
   char say[120];snprintf(say,sizeof say,"400 old saves over the caves all wake with room to walk (%d sent to the door)",moved);check(!stuck,say);base(0);step();}
  key(27);check(menu,"Esc opens the menu");key(27);check(!menu,"Esc closes it");
  unsigned glError=glGetError();
  printf("%s, GL %d\n",bad?"SELF TEST FAILED":"All interface checks passed",glError);
  if(bad||glError)return 1;
 }
 // Lettering against the brightest and darkest glass behind it.
 if(contrast)for(auto&n:shots){
  uiBare=true;setup(n);step();iris();for(int i=1;i<settle;i++)step();uiBare=false;
  struct R{float x,y,w,h;};std::vector<R> zone;
  if(menu)zone.push_back({menuX+menuPad-7,menuYy+20,menuW-2*menuPad+14,menuH-32});
  if(stats){zone.push_back({ux-300,28,260,22});zone.push_back({ux*.5f-150,uy-68,300,28});zone.push_back({36,uy-62,90,26});}
  auto lin=[](float v){v/=255;return v<=.04045f?v/12.92f:pow((v+.055f)/1.055f,2.4f);};
  std::vector<float> l;std::vector<unsigned char> px;glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(GL_COLOR_ATTACHMENT0);
  for(auto&r:zone){int x=r.x*unitPx,y=height-(r.y+r.h)*unitPx,w=r.w*unitPx,h=r.h*unitPx;px.resize(size_t(w)*h*4);glReadPixels(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
   for(size_t i=0;i<px.size();i+=4){if(px[i+1]>170)continue;l.push_back(.2126f*lin(px[i])+.7152f*lin(px[i+1])+.0722f*lin(px[i+2]));}}
  if(l.empty())continue;std::sort(l.begin(),l.end());float hi=l[l.size()*998/1000];
  auto ratio=[&](Color c){float t=.2126f*lin(c.r*255)+.7152f*lin(c.g*255)+.0722f*lin(c.b*255);return (t+.05f)/(hi+.05f);};
  printf("contrast %-10s main %.1f:1  secondary %.1f:1\n",n.c_str(),ratio(cream),ratio(soft));
 }
 for(auto n:timed){
  {float x,z,yaw,pitch,hour=15,under=0,torch=0;char nm[64];if(sscanf(n.c_str(),"%63[^@]@%f/%f/%f/%f/%f/%f/%f",nm,&x,&z,&yaw,&pitch,&hour,&under,&torch)>=5){base(0);player.x=x;player.z=z;player.yaw=yaw;player.pitch=pitch;player.hour=hour;weather(1,.2f,0,0,.02f);startBelow=under>0;resetMotion();if(torch>0)lamp();n=nm;}else setup(n);}
  if(getenv("GUN"))armed::bring(true);if(getenv("WHOLE")){armed::man::whole=true;}
  for(int i=0;i<40;i++){step();glFinish();}
#ifdef VEYRA_RAKT
  if(gpu::others.size()){int n_=(int)gpu::others.size()+1;std::vector<std::vector<float>> f(n_);
   for(int r=0;r<14;r++)for(int v=0;v<n_;v++){gpu::variant=v;for(int i=0;i<9;i++){step();glFinish();if(i>2)f[v].push_back(gpu::gpuMs);}}gpu::variant=0;
   for(auto&x:f)std::sort(x.begin(),x.end());for(int v=0;v<n_;v++)printf("variant %-8s %-9s %.2f ms  %+.2f\n",n.c_str(),v?gpu::otherNames[v-1].c_str():"now",f[v][f[v].size()/2],f[v][f[v].size()/2]-f[0][f[0].size()/2]);continue;}
#endif
  // Shader variants side by side: short turns, so a warming machine slows all alike.
  if(cuts.size()){ // work, not time: a warm chip runs slower but needs the same cycles
   health::Reports meter;meter.open();const int C=(int)cuts.size(),R=getenv("ROUNDS")?atoi(getenv("ROUNDS")):5;std::vector<std::vector<float>> cyc(C),joule(C);
   for(int r=0;r<R;r++)for(int c0=0;c0<C;c0++){int c=r&1?C-1-c0:c0;vault::fieldCut=cuts[c];for(int i=0;i<8;i++){step();glFinish();}
    health::Reading h;meter.read(h);double a=CACurrentMediaTime();const int F=26;for(int i=0;i<F;i++){step();glFinish();}double dt=CACurrentMediaTime()-a;h=health::Reading();meter.read(h);
    cyc[c].push_back(h.gpuBusy*h.gpuMHz*dt/F);joule[c].push_back(h.gpuW*dt/F*1000);}
   auto mid=[](std::vector<float>&v){std::sort(v.begin(),v.end());return v[v.size()/2];};float z=mid(cyc[0]),e=mid(joule[0]);
   for(int c=0;c<C;c++)printf("cut %-3d %-8.8s %5.2f Mcycles %+5.1f%%   %5.1f mJ %+5.1f%%\n",cuts[c],n.c_str(),mid(cyc[c]),100*(mid(cyc[c])/z-1),mid(joule[c]),100*(mid(joule[c])/e-1));fflush(stdout);vault::fieldCut=0;continue;}
  std::vector<float> g,q,w;const char*gun_=getenv("GUN");for(int i=0;i<120;i++){if(gun_&&atoi(gun_)>1){if(armed::act!=armed::Reloading)armed::trigger(true);player.pitch=-.12f;player.yaw+=.01f;}double t_=CACurrentMediaTime();step();w.push_back((CACurrentMediaTime()-t_)*1000);glFinish();g.push_back(gpuMs);q.push_back(stageMs[6]);}
  std::sort(g.begin(),g.end());std::sort(q.begin(),q.end());std::sort(w.begin(),w.end());printf("  processor %.2f ms, p95 %.2f, worst %.2f; worst frame on the GPU %.2f\n",w[60],w[114],w[119],g[119]);printf("time %-10s frame %.2f ms p95 %.2f, shadow %.2f reflect %.2f land %.2f plants %.2f sky %.2f water %.2f post %.2f\n",n.c_str(),g[60],g[114],stageMs[0],stageMs[1],stageMs[2],stageMs[3],stageMs[4],stageMs[5],stageMs[6]);
 }
 // Every frame after a jump or a change of weather, one by one: HITCH=1.
 if(getenv("HITCH")){using C=std::chrono::steady_clock;auto one=[&]{auto a=C::now();step();auto b=C::now();glFinish();auto c=C::now();return std::array<float,3>{std::chrono::duration<float,std::milli>(b-a).count(),std::chrono::duration<float,std::milli>(c-a).count(),gpuMs};};
  auto show=[&](const char*what,int frames){printf("hitch %-22s whole/cpu/gpu:",what);float worst=0,late=0;for(int i=0;i<frames;i++){auto v=one();worst=mx(worst,v[1]);late+=v[1]>20;if(i<5||i==frames-1)printf(" %.0f/%.0f/%.0f",v[1],v[0],v[2]);}printf("  worst %.0f, %.0f of %d over 20 ms\n",worst,late,frames);fflush(stdout);};
  base(0);iris();show("standing",40);const float to[][2]={{-1969,2060},{2255,190},{-938,900},{1420,1840},{-1050,805},{300,-1289}};
  for(auto&q:to){player.x=q[0];player.z=q[1];resetMotion();char w[40];snprintf(w,40,"teleport %.0f,%.0f",q[0],q[1]);show(w,40);}
  const char*wn[]={"fronts","clear","low cloud","rain","sea mist"};for(int k:{1,2,3,4,1,3}){player.preset=k;char w[40];snprintf(w,40,"weather to %s",wn[k]);show(w,240);}
 }
 // A walk held to 60 frames a second, as in play, to see what heat does: SOAK=seconds.
 if(getenv("SOAK")){health::start();base(3);iris();keys['W']=true;double t0=CACurrentMediaTime(),next=t0,mark=t0;std::vector<float> g;int late=0,n=0;const double span=atof(getenv("SOAK"));
  while(CACurrentMediaTime()-t0<span){double a=CACurrentMediaTime();player.yaw+=.0022f;step();glFinish();double b=CACurrentMediaTime();g.push_back(gpuMs);n++;late+=(b-a)>1/60.;next=mx(next+1/60.,b);if(next-b>.0004)usleep(useconds_t((next-b)*1e6));
   if(b-mark>5){std::sort(g.begin(),g.end());printf("soak %3.0f s  %4.1f fps  GPU median %.1f p95 %.1f ms  late %d of %d  drawn %dx%d  %.1f Mcycles ease %.2f\n",b-t0,n/(b-mark),g[g.size()/2],g[g.size()*95/100],late,n,rw,rh,frameWork,ease);fflush(stdout);g.clear();late=n=0;mark=b;}}
  keys['W']=false;}
 // Footprint while jumping about, changing quality and digging new islands.
 if(stress){
  auto mb=[]{task_vm_info_data_t i;mach_msg_type_number_t n=TASK_VM_INFO_COUNT;task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&i,&n);return i.phys_footprint/1048576.;};
  auto lap=[&](const char* what,int loops,auto f){f(0);double was=mb();for(int k=1;k<=loops;k++)f(k);double now=mb();
#ifdef VEYRA_RAKT
  gpu::holdings(what);
#endif
  printf("stress %-22s %2d loops %7.1f -> %7.1f MB (%+.2f each)\n",what,loops,was,now,(now-was)/loops);};
  base(0);for(int k=0;k<30;k++)step();
  auto tour=[&](int k){for(int q=0;q<8;q++){int i=q;base(0);if(i<6)arrive(i);else toDoor(i-6);if(i>5&&(k&1)){player.x=hollows::site[i-6].x+(i==6?10:-2);player.z=hollows::site[i-6].z-(i==6?50:79);startBelow=true;resetMotion();lamp();}for(int s=0;s<5;s++)step();}};
  if(!getenv("EACH")){lap("tour of eight places",12,tour);lap("the same tour again",12,tour);}
  lap("quality and look",9,[&](int k){player.quality=quality=k%3;player.grade=k%8;for(int s=0;s<4;s++)step();});quality=1;
  lap("new island",getenv("EACH")?14:6,[&](int k){const U s[]={7321,42,420};player.key=seed=s[k%3];makeWorld();uploadWorld();arrive(k%6);for(int s=0;s<6;s++)step();if(getenv("EACH"))printf("  island %d: %.0f MB\n",k,mb());});
  printf("stress end %.0f MB, GL %d\n",mb(),glGetError());
 }
 if(bench){
  const char* names[]={"headland","forest","rainy beach","lake"};int place[]={0,3,1,2};double all=0;
  for(int a=0;a<4;a++){
   base(place[a]);if(a==2){player.preset=3;player.cloud=.9f;player.rain=.96f;}if(a==3){player.preset=1;player.cloud=.18f;}
   keys['W']=keys[16]=true;for(int i=0;i<40;i++){step();glFinish();}
#ifdef VEYRA_RAKT
   gpu::clockRead();gpu::passMs.clear();
#endif
   int mirrored=0;std::vector<float> g,cpu,pure;float sum[stages]={};const int N1=180;
   for(int i=0;i<N1;i++){double b=CACurrentMediaTime();step();cpu.push_back(1000*(CACurrentMediaTime()-b));glFinish();g.push_back(1000*(CACurrentMediaTime()-b));
#ifdef VEYRA_RAKT
    gpu::clockRead();pure.push_back(gpu::gpuMs);
#endif
    mirrored+=surf::wantMirror();for(int k=0;k<stages;k++)sum[k]+=stageMs[k];}
   keys['W']=keys[16]=false;std::sort(g.begin(),g.end());std::sort(cpu.begin(),cpu.end());all+=g[N1/2];
   printf("bench %-12s whole frame median %.2f ms p95 %.2f  CPU median %.2f p95 %.2f  | shadow %.2f reflect %.2f land %.2f plants %.2f sky %.2f water %.2f post %.2f\n",names[a],g[N1/2],g[N1*95/100],cpu[N1/2],cpu[N1*95/100],sum[0]/N1,sum[1]/N1,sum[2]/N1,sum[3]/N1,sum[4]/N1,sum[5]/N1,sum[6]/N1);
#ifdef VEYRA_RAKT
   std::sort(pure.begin(),pure.end());{double m=0;for(float v:pure)m+=v;printf("bench %-12s GPU alone median %.2f ms, mean %.2f\n",names[a],pure[N1/2],m/N1);}gpu::clockTell(N1);
#endif
  }
  printf("bench average whole frame %.2f ms, GL %d\n",all/4,glGetError());
 }
}return 0;}
