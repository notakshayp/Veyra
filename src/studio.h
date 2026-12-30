#pragma once
// Photo mode camera. The walker stays where they stood: their state is set
// aside, the camera borrows the player's position, and leaving puts
// everything back. Saves made meanwhile record the walker, not the camera.
static const State* hordeKept();static State walker;static float walkerEye;
static const float focals[]={18,21,24,28,35,50,70,85,105,135},stopsF[]={1.4f,2,2.8f,4,5.6f,8,11,16};
static int focalAt=1,stopAt=5,evAt,photoDial;
static bool photoAuto=true;static float focusGoal=12,photoIdle,photoRepeat,photoBlink,flyX,flyY,flyZ;
// Set by the platform. Left empty in every test build, so tests cannot save.
static void (*photoWriter)(const unsigned char* rgba,int w,int h)=nullptr;
constexpr float photoReach=6;
static void applyDials(){photoLens=12/focals[focalAt];photoStop=stopsF[stopAt];photoEV=evAt/3.f;}
static void enterPhoto(){
 if(photo||showMap)return;
 walker=player;walkerEye=eyeHeight;savedWalk=&walker;photo=true;menu=0;walkMode=0;ttl=0;
 vx=vz=pace=0;flyX=flyY=flyZ=0;player.fixed=1;focalAt=1;stopAt=5;evAt=0;photoDial=0;photoAuto=true;photoIdle=0;applyDials();
}
static void leavePhoto(){
 if(!photo)return;
 // The weather kept moving while the camera was out.
 walker.cloud=player.cloud;walker.rain=player.rain;walker.wet=player.wet;walker.mist=player.mist;walker.wind=player.wind;
 startBelow=standing(walker.x,walker.z).under;player=walker;resetMotion();eyeHeight=walkerEye;savedWalk=&player;photo=false;if(hordeKept())savedWalk=hordeKept();photoHold=0;photoLens=photoEV=0;
}
// Distance along the view to ground, water or a trunk.
static float subjectDistance(){
 auto&p=player;float e=cos(p.pitch),dx=sin(p.yaw)*e,dy=sin(p.pitch),dz=-cos(p.yaw)*e,t=.3f;
 for(int i=0;i<900&&t<3000;i++){
  float x=p.x+dx*t,z=p.z+dz*t,y=eyeHeight+dy*t,base=mx(ground(x,z),waterAt(x,z));
  if(inRock(x,z)){auto s=hollows::stand(x,z,y);if(s.roof<y)return t;base=mx(s.floor,waterAt(x,z));}
  if(y<=base)return t;
  if(t<60)if(auto w=nearTrunk(x,z))if(y<base+(w->r-.2f)*44)return t;
  t+=clamp((y-base)*.4f,.03f+.004f*t,t<60?.24f:.03f*t);
 }
 return 3000;
}
static void turnDial(int d){
 photoIdle=0;
 if(photoDial==0)focalAt=(int)clamp(focalAt+d,0,9);
 if(photoDial==1){if(photoAuto){photoAuto=false;focusGoal=photoFocus;}focusGoal=clamp(focusGoal*(d>0?1.15f:1/1.15f),.4f,3000);}
 if(photoDial==2)stopAt=(int)clamp(stopAt+d,0,7);
 if(photoDial==3)evAt=(int)clamp(evAt+d,-9,9);
 if(photoDial==4){player.hour+=d/6.f;if(player.hour>=24)player.hour-=24;if(player.hour<0)player.hour+=24;}
 if(photoDial==5)player.grade=(player.grade+looks+d)%looks;
 applyDials();
}
static void photoKey(int k){
 if(photoHold)return;
 if(k=='O'||k==27){leavePhoto();return;}
 bool hidden=photoIdle>4;
 if(k==37||k==39){photoIdle=0;if(!hidden)photoDial=(photoDial+(k==37?5:1))%6;}
 if(k==38||k==40){photoRepeat=0;turnDial(k==38?1:-1);}
 if(k==32){photoIdle=0;photoDial=1;photoAuto=!photoAuto;focusGoal=photoFocus;}
 if(k==13){if(photoWriter){photoHold=photoSettle;photoIdle=9;}else announce("Photos are not saved in this build");}
}
static void photoTick(float dt){
 photoIdle+=dt;photoBlink=mx(0,photoBlink-dt/.16f);
 if(photoHold)return;
 auto&p=player;
 if(keys[38]||keys[40]){photoRepeat+=dt;if(photoRepeat>.38f){photoRepeat-=.07f;turnDial(keys[38]?1:-1);}}
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);
 float go=keys['W']-keys['S'],across=keys['D']-keys['A'],lift=keys['E']-keys['Q'];
 float X=b*e*go+a*across,Y=f*go+lift,Z=-a*e*go+b*across,l=mx(1,__builtin_sqrtf(X*X+Y*Y+Z*Z)),v=keys[16]?3.4f:1.35f,k=1-exp(-dt*9);
 flyX=mix(flyX,X/l*v,k);flyY=mix(flyY,Y/l*v,k);flyZ=mix(flyZ,Z/l*v,k);
 float oldX=p.x,oldZ=p.z;
 float x=p.x+flyX*dt,z=p.z+flyZ*dt,y=eyeHeight+flyY*dt,ox=x-walker.x,oz=z-walker.z,r=len(ox,oz);
 if(r>photoReach){x=walker.x+ox*photoReach/r;z=walker.z+oz*photoReach/r;}
 x=clamp(x,-3998,3998);z=clamp(z,-3998,3998);
 if(!nearTrunk(x,z,.22f)){p.x=x;p.z=z;}
 auto here=standing(p.x,p.z);float base=mx(here.floor,waterAt(p.x,p.z));
 // Sample the slope around the lens so the near plane never cuts a bank.
 for(int i=0;i<4;i++){auto s=standing(p.x+(i<2?.3f:-.3f),p.z+(i&1?.3f:-.3f));base=mx(base,s.floor);here.roof=mn(here.roof,s.roof);}
 float limit=mn(walkerEye+photoReach,here.roof-.18f);
 if(base+.26f>limit){p.x=oldX;p.z=oldZ;return;}
 eyeHeight=clamp(y,base+.26f,limit);
 if(photoAuto)focusGoal=subjectDistance();
 photoFocus*=pow(clamp(focusGoal,.4f,3000)/photoFocus,1-exp(-dt*7));
}
// Called with the converged, interface-free picture in the frame buffer.
static void developStill(){
 auto buf=(unsigned char*)malloc(size_t(width)*height*4);
 if(!buf||!photoWriter){free(buf);return;}
 glBindFramebuffer(GL_FRAMEBUFFER,screenF);glReadBuffer(screenF?GL_COLOR_ATTACHMENT0:GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);
 glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,buf);
 photoWriter(buf,width,height);free(buf);
 photoBlink=1;photoIdle=0;
}
