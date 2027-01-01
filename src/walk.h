#pragma once
#include "world.h"
#ifdef VEYRA_BLOOD
#include "blood_bridge.h"
#endif
constexpr int extremeQuality=3;
struct State {
 unsigned id=0x56590101, key=7321;
 float x=0,z=0,yaw=0,pitch=0,hour=16.4f,cloud=.22f,rain=0,wet=0,mist=.1f,volume=.50f,sensitivity=.0037f,wind=.45f;
 int preset=0,grade=0,quality=1,fixed=0;
};
static State player;
constexpr float restingEyeHeight=1.765f;
static float elapsed,eyeHeight,vx,vz,gait,pace,stride,previousX,previousZ;
// Diving: metres below the floating height, and 0 to 1 once the eye is under.
static float dive,submerged;
static bool lampOn;static float lampGlow,lampYaw,lampPitch,lampBob; // headlight
static float surfPulse=1; // loudness of the surf now, set as waves break
// Stones and dead wood. The renderer's plant code supplies the hook, so the
// terrain tests can run without it. feet: height the boots stand at.
static float (*solidTop)(float,float)=nullptr;
static float feet,lift_,pushing,perch,perchV;static bool airborne,climbing,leap;
constexpr float stepUp=.44f,mantle=2.05f;
// Steepest ground that can be scrambled up, as a rise over a run: 60 degrees.
// Anything may be walked, slid or fallen down.
constexpr float scramble=1.75f,grip=1.12f;
static float leapBoost=1;
static float skidX,skidZ,impact;static bool sliding; // impact: how hard the last landing was, in m/s
static float stepLong=.87f;static bool marching=false; // the length of one step now, and whether it follows the speed as a real one does
static int foot,walkMode,menu=1,showMap,stats,sel;
static bool keys[256];
// The same immersion curve is used by movement and the sound mixer.
static float swimBlend(float depth){return sm(.92f,1.36f,depth);}
// The ground at the level the walker is on: the hill, or a cave inside it.
static bool startBelow; // the next arrival is under the rock, not on top of it
static hollows::Stand standing(float x,float z){return hollows::stand(x,z,feet);}
static bool inRock(float x,float z){float u,t;return hollows::at(x,z,u,t)>=0;}
// Height the body moves at: the boots, or a stroke below the surface.
static float body(){float w=waterAt(player.x,player.z);return w-feet>1.2f&&eyeHeight<w+1.5f?mx(feet,eyeHeight-1.72f):feet;}
static float underfoot(float x,float z){
 if(!inRock(x,z))return ground(x,z);
 // Broken stone, evened out over a stride so the head does not jolt.
 float c=standing(x,z).floor,s=c,w=1;for(int k=0;k<6;k++){float h=standing(x+.42f*cos(k*PI/3),z+.42f*sin(k*PI/3)).floor;if(absf(h-c)<.7f){s+=h;w++;}}
 return s/w;
}
static float restingEye(float x,float z){
 // Smoothly join standing height to buoyancy, 37 cm above the water.
 // Neither the feet nor the camera track underwater relief once afloat.
 float y=underfoot(x,z)+restingEyeHeight,surface=waterAt(x,z)+.37f;
 return mx(y,surface)+sq(mx(0,.16f-absf(y-surface)))/.64f;
}
// A relocation starts a new camera history, even at the same coordinates.
static U cameraArrival;
static void resetMotion(){
 ++cameraArrival;
 auto &p=player;previousX=p.x;previousZ=p.z;
 feet=hollows::stand(p.x,p.z,startBelow?-1e9f:1e9f).floor;startBelow=false;if(solidTop)feet=mx(feet,solidTop(p.x,p.z));perch=feet-underfoot(p.x,p.z);perchV=0;eyeHeight=restingEye(p.x,p.z)+perch;lift_=pushing=0;airborne=climbing=leap=false;
 vx=vz=gait=pace=stride=dive=submerged=0;walkMode=0;skidX=skidZ=impact=0;sliding=false;
}
static bool walkable(float x,float z){return absf(x)<=3998&&absf(z)<=3998&&ground(x,z)>waterAt(x,z)-1.36f&&slopeAt(x,z)<.91f;}
// Spatial index in metre coordinates. The terrain and the tree renderer are
// independent, so the renderer registers trunks once for each new seed.
static bool (*trunkBlocked)(float,float)=nullptr;
struct Trunk {float x,z,r; int next;};
static Trunk trunks[130001];
static int trunkHead[65536],trunkCount;
static unsigned trunkCell(int i,int j){return hash1(9781u*i+U(j))&65535;}
static unsigned landingRevision;
static void clearTrunks(){++landingRevision;memset(trunkHead,0,sizeof trunkHead);trunkCount=0;}
static void registerTrunk(float x,float z,float r){
 if(trunkCount==130000)return;
 int &head=trunkHead[trunkCell(fl(x/8),fl(z/8))];
 trunks[++trunkCount]={x,z,r,head};head=trunkCount;
}
static const Trunk *nearTrunk(float x,float z,float margin=0){
 // The largest generated trunk (including the walker radius) fits
 // inside one metre. Query adjoining hash cells only near their edges.
 float r=1+margin;
 int i0=fl((x-r)/8),i1=fl((x+r)/8),j0=fl((z-r)/8),j1=fl((z+r)/8);
 for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++)
  for(int t=trunkHead[trunkCell(i,j)];t;t=trunks[t].next){
   const Trunk &a=trunks[t];
   if(sq(x-a.x)+sq(z-a.z)<sq(a.r+margin))return &a;
  }
 return nullptr;
}
static bool hitsTrunk(float x,float z){return nearTrunk(x,z)!=nullptr;}
// Walk the west massif from the lowland saddle. A nearby low-gradient
// patch alone may be a ledge or a cirque with no way down.
static bool ridgeView(Place a,float& x,float& z,bool divide){
 constexpr int w=640;const int ox=-2560+int(heart.x),oz=-1536+int(heart.z);
 static unsigned char seen[w*w];
 static int todo[w*w];
 memset(seen,0,sizeof seen);
 auto xx=[=](int k){return float((k%w)*4+ox);};
 auto zz=[=](int k){return float((k/w)*4+oz);};
 int front=0,back=0;
 // Low, dry cells along the valley, outside the alpine terrain.
 for(int i=390;i<484;i+=4){
  int k=i+408*w;
  float u=xx(k),v=zz(k),h=relief(u,v);
  if(h>=waterAt(u,v)+2&&h<110&&slopeAt(u,v)<.36f){
   todo[back++]=k;seen[k]=1;
  }
 }
 float best=1e9f;
 while(front<back){
  int k=todo[front++];
  float u=xx(k),v=zz(k),h=relief(u,v);
  const int d[]={1,-1,w,-w};
  for(int j=0;j<4;j++){
   int b=k+d[j];
   if(b<=w||b>=w*(w-1)||b%w==0||b%w==w-1||seen[b])continue;
   float X=xx(b),Z=zz(b),y=relief(X,Z);
   if(absf(y-h)>3.16f)continue;
   seen[b]=1;
   if(y<waterAt(X,Z)+1.f||slopeAt(X,Z)>.85f)continue;
   todo[back++]=b;
  }
  float score=sq(u-a.x)+sq(v-a.z);
  if(h<220||score>=best||slopeAt(u,v)>.34f)continue;
  auto view=[&](float X,float Z,float Y){
   for(float f=.002f;f<1.f;f*=1.065f){
    if(relief(mix(u,X,f),mix(v,Z,f))>mix(h+1.55f,Y,f))return false;
   }
   return true;
  };
  if(!divide){
   if(!view(400+heart.x,1100+heart.z,0))score+=280000;
   if(!view(LX,LZ,LH))score+=76000;
  }
  if(score<best){best=score;x=u;z=v;}
 }
 return best<1e9f;
}
static Place landingSpot(int i){
 static Place cached[6];
 static unsigned ver[6],island[6];
 if(cached[i].name&&ver[i]==landingRevision&&island[i]==seed)return cached[i];
 Place a=places[i];float best=1e8f;
 // The high viewpoints move to the outlook that the footpath reaches.
 if(i>3&&geology::lookout[i-4].ok){a.x=geology::lookout[i-4].x;a.z=geology::lookout[i-4].z;}
 Place p=a;
 auto consider=[&](float x,float z,bool fallback){
  float score=(sq(x-a.x)+sq(z-a.z))*.00075f;
  if(score>=best)return;
  float h=ground(x,z)-waterAt(x,z);
  if(h<.38f)return;
  if(!fallback&&i==0&&h<12)return;
  if(!fallback&&i==1&&waterAt(x,z)>0)return;
  if(!fallback&&i==2&&waterAt(x,z)==0)return;
  if(i==1||i==2)score+=sq(h-1.5f)*6;
  if(i==3)score+=340*(1-forest(x,z));
  if(score>=best)return;
  float s=slopeAt(x,z);score+=s*4;
  if(s>.46f||score>=best)return;
  if(trunkBlocked&&(trunkBlocked(x,z)||(trunkBlocked==hitsTrunk&&nearTrunk(x,z,.85f))))return;
  best=score;p.x=x;p.z=z;
 };
 // Search nearest first. Scoring favours safe dry ground, the specified
 // side of the waterline and enough space to step away from a trunk.
 if(i==4||i==5){float x,z;if(ridgeView(a,x,z,i==4))consider(x,z,false);}
 if(best==1e8f){
  for(int radius=0;radius<=150&&radius*radius*.003f<=best;radius++){
   for(int k=-radius;k<=radius;k++) {
    consider(a.x+2*k,a.z-2*radius,false);
    if(radius)consider(a.x+2*k,a.z+2*radius,false);
   }
   for(int j=-radius+1;j<radius;j++){
    consider(a.x-2*radius,a.z+2*j,false);consider(a.x+2*radius,a.z+2*j,false);
   }
  }
 }
 if(best==1e8f)for(int j=-850;j<850;j+=8)for(int k=-850;k<850;k+=8)consider(a.x+j,a.z+k,true);
 cached[i]=p;ver[i]=landingRevision;island[i]=seed;return p;
}
static void arrive(int i){
 auto &p=player;Place a=landingSpot(i);
 p.x=a.x;p.z=a.z;p.yaw=a.yaw;p.pitch=a.pitch;
 resetMotion();
}
static float support(float x,float z){
 if(inRock(x,z)){auto s=standing(x,z);if(s.rock)return mx(s.floor,waterAt(x,z)-1.32f);}
 return mx(relief(x,z),waterAt(x,z)-1.32f);
}
// Stone too high to step onto at this spot, sampled round the body. Returns
// its top and the direction away from it.
// Top of whatever stands here: a loose stone, or the bedrock itself. Rock with
// too little room under its roof counts as a wall.
// A rising jump can touch a lintel without turning a walkable opening
// into a horizontal wall. Only absorb the upward part of this jump.
static float headClearance(const hollows::Stand& s){
 float boot=body();
 if(airborne&&s.under&&s.roof-s.floor>=1.84f&&boot-s.floor<.78f)
  boot=mn(boot,s.roof-1.84f);
 return s.roof-mx(s.floor,boot);
}
static float standsAt(float x,float z){
 float t=solidTop?solidTop(x,z):-1e9f;if(!inRock(x,z))return t;
 auto s=standing(x,z);if(s.wall)return 1e3f;if(s.rock)t=mx(t,s.floor);
 return headClearance(s)<1.80f?1e3f:t;
}
static float wallTop(float x,float z,float& nx,float& nz){
 nx=nz=0;if(!solidTop&&!inRock(x,z))return -1e9f;
 float top=-1e9f,at=body();
 for(int k=0;k<8;k++){float c=.26f*cos(k*PI/4),s=.26f*sin(k*PI/4),t=standsAt(x+c,z+s);
  if(t>at+stepUp){top=mx(top,t);nx-=c;nz-=s;}}
 float t=standsAt(x,z);if(t>at+stepUp)top=mx(top,t);
 float l=len(nx,nz);if(l>.001f){nx/=l;nz/=l;}
 return top;
}
static bool stepOn(float x,float z){
 auto &p=player;
 if(absf(x)>3998||absf(z)>3998)return false;
 bool rock=false;
 if(inRock(x,z)){auto s=standing(x,z);auto h=standing(p.x,p.z);float room=headClearance(s);if(s.wall||(room<1.80f&&room<=headClearance(h)+.001f))return false;rock=s.rock||standing(p.x,p.z).rock;}
 // Check rise along the path, independent of pebbles and the seabed.
 float dh=support(x,z)-support(p.x,p.z),dist=len(x-p.x,z-p.z);
 // Only a climb can be too steep. Down is always open: gravity does the rest.
 // In the air it is enough that the boots clear what is ahead.
 if(!rock&&dh>dist*scramble+.0002f&&!(airborne&&support(x,z)<=feet+.12f))return false;
 // The smooth hill carries ledges of its own. Low ones are clambered onto; one
 // chest high or more is a wall, in the air as on the ground.
 if(!rock&&solidTop&&ground(x,z)-mx(feet,ground(p.x,p.z))>1.15f&&waterAt(x,z)<ground(x,z))return false;
 // Into a trunk, never. Out of one, always.
 if(trunkBlocked&&trunkBlocked(x,z)&&!standing(x,z).under){const Trunk*t=trunkBlocked==hitsTrunk?nearTrunk(x,z):nullptr;float was=t?sq(p.x-t->x)+sq(p.z-t->z):1e9f;if(!t||was>=sq(t->r)||sq(x-t->x)+sq(z-t->z)<=was)return false;}
 // Moving away from a stone is always allowed, even with it at one's back.
 float nx,nz;if(wallTop(x,z,nx,nz)>-1e8f&&(x-p.x)*nx+(z-p.z)*nz<=0)return false;
 p.x=x;p.z=z;return true;
}
static void traverse(float X,float Z,float dx,float dz){
 const Trunk *tree=trunkBlocked==hitsTrunk?nearTrunk(X+dx,Z+dz):nullptr;
 float a=tree?X-tree->x:(support(X+.25f,Z)-support(X-.25f,Z))*2;
 float b=tree?Z-tree->z:(support(X,Z+.25f)-support(X,Z-.25f))*2;
 // Slide along a stone, easing off it a little so corners never catch.
 float nx,nz;if(!tree&&wallTop(X+dx,Z+dz,nx,nz)>-1e8f&&len(nx,nz)>.5f){
  float go=len(dx,dz),along=-nz*dx+nx*dz,side=along<0?-1.f:1.f;
  for(float turn:{along,side*mx(absf(along),.55f*go),-side*.55f*go})for(float out:{0.f,.35f,.9f,1.6f})
   if(stepOn(X-nz*turn+nx*out*go,Z+nx*turn+nz*out*go))return;
  return;
 }
 float grade=len(a,b);
 if(grade<.0001f)return;
 a/=grade;b/=grade;
 float across=-b*dx+a*dz,up=a*dx+b*dz;
 // A switchback can still gain height. Keep the player's chosen side and
 // trim the uphill component until the projected path has a safe grade.
 // On a head-on cliff, never invent a direction or force the walker up.
 if(!tree&&grade>.98f&&grade<2.05f&&absf(across)>.05f*len(dx,dz)){
  float rise=.91f*sm(2.05f,1.43f,grade);
  float cap=absf(across)*rise/__builtin_sqrtf(grade*grade-rise*rise);
  up=clamp(up,-cap,cap);
  for(int i=0;i<3;i++,up*=.5f)
   if(stepOn(X-b*across+a*up,Z+a*across+b*up))return;
 }
 stepOn(X-b*across,Z+a*across);
}
// What the boots rest on: the highest thing under the soles they can step to.
static float footing(float x,float z){
 float g=inRock(x,z)?standing(x,z).floor:ground(x,z);if(onSlab(x,z,.12f))g=mx(g,slab_.top);if(!solidTop)return g;if(g>feet+stepUp+.02f&&inRock(x,z))g=mn(g,feet);
 for(int k=0;k<5;k++){float r=k?.17f:0,t=standsAt(x+r*cos(k*PI/2),z+r*sin(k*PI/2));if(t<=feet+stepUp+.02f)g=mx(g,t);}
 return g;
}
// The way down from here, and how steep it is.
static float downhill(float x,float z,float& gx,float& gz){
 float a=(support(x+.45f,z)-support(x-.45f,z))/.9f,b=(support(x,z+.45f)-support(x,z-.45f))/.9f,g=len(a,b);
 gx=g>1e-4f?-a/g:0;gz=g>1e-4f?-b/g:0;return g;
}
// Gravity, landing and jumping.
static void settleFeet(float dt,float swim){
 auto& p=player;float g=footing(p.x,p.z);
 if(swim>.5f&&!climbing){
  // Out of the air and into deep water: go under as far as the fall carries.
  if(airborne&&lift_<-3){impact=-lift_;float deep=waterAt(p.x,p.z)-standing(p.x,p.z).floor;dive=mx(dive,clamp(.17f*(-lift_-3),0,mx(0,mn(5.f,deep-1.1f))));}
  feet=standing(p.x,p.z).floor;airborne=leap=sliding=false;lift_=skidX=skidZ=0;return;}
 if(leap&&!airborne&&!climbing){airborne=true;lift_=3.35f*leapBoost;feet=mx(feet,g)+.01f;}
 leap=false;
 // Rock overhead ends a jump or a climb.
 if(inRock(p.x,p.z)){auto s=standing(p.x,p.z);if(s.roof<1e5f&&s.under&&feet>mx(s.floor,s.roof-1.84f)){feet=mx(s.floor,s.roof-1.84f);lift_=mn(lift_,0);climbing=false;}}
 if(climbing)return;
 // Boots follow ground that falls away gently. Off an edge they leave it.
 float gx,gz,steep=inRock(p.x,p.z)?0:downhill(p.x,p.z,gx,gz);
 if(!airborne&&feet-g<(steep>1.9f?.05f:.26f)){feet=g>feet+.30f?mn(g,feet+(3.5f+5*(g-feet)+2.2f*len(skidX,skidZ))*dt):g;lift_=0;return;}
 // Air holds a falling body back more and more, up to about 50 m/s.
 airborne=true;lift_-=9.8f*(1-mn(1,sq(lift_/50.f)))*dt;feet+=lift_*dt;
 if(feet<=g){feet=g;airborne=false;impact=mx(0,-lift_)/leapBoost;
  // On a slope part of the fall turns into a slide.
  if(steep>grip){float turn=impact*steep/(1+steep*steep);skidX+=gx*turn;skidZ+=gz*turn;sliding=true;float s=len(skidX,skidZ);if(s>13){skidX*=13/s;skidZ*=13/s;}}
  lift_=0;}
}
static void walkSlice(float dt,float speedScale){
 auto& p=player;
 if(keys['S'])walkMode=0;
#ifdef VEYRA_BLOOD
 veyra_Motion input{};
 veyra_axes(&input,keys['W'],keys['A'],keys['S'],keys['D'],walkMode);
 vport::check();
 ++vport::metrics.axes;
 float steer=input.x,forward=input.z;
#else
 float steer=keys['D']-keys['A'],forward=(keys['W']||walkMode)-keys['S'];
#endif
 float sy=sin(p.yaw),cy=cos(p.yaw);
 float ux=cy*steer+sy*forward,uz=sy*steer-cy*forward;
 float norm=mx(1,len(steer,forward));ux/=norm;uz/=norm;
 float wet=waterAt(p.x,p.z)-(solidTop?feet:underfoot(p.x,p.z)),swim=swimBlend(wet);
 // A contour crossing costs less effort than climbing the fall line.
 // Sample a boot-length ahead and behind to smooth the 4 m terrain cells.
 bool rocky=inRock(p.x,p.z)&&standing(p.x,p.z).rock;
 float grade=rocky?absf(underfoot(p.x+.5f*ux,p.z+.5f*uz)-underfoot(p.x-.5f*ux,p.z-.5f*uz)):absf(relief(p.x+.5f*ux,p.z+.5f*uz)-relief(p.x-.5f*ux,p.z-.5f*uz));
 float gx=0,gz=0,steep=rocky||swim>.5f?0:downhill(p.x,p.z,gx,gz),along=gx*ux+gz*uz; // along: 1 straight down
 float climb=rocky?.8f*sm(.25f,1.1f,grade):mx(sm(.20f,.99f,grade),.43f*sm(.40f,1.42f,slopeAt(p.x,p.z)));
 float v=keys[16]?mix(5.95f,1.54f,climb):mix(1.95f,.87f,climb);
 // Hands and feet: slow, but it goes.
 v*=mix(1.f,.48f,sm(1.f,scramble,steep*mx(0,-along)));
 v=mix(v,keys[16]?1.37f:.86f,sm(0,.93f,wet));
 v=mix(v,keys[16]?1.85f:1.15f,swim);
 v*=mix(speedScale,1.f,swim);
 // Look down and swim to dive. Look up to climb, or let go and float up.
 float sink=-.34f;
 if(forward>0&&p.pitch<-.3f)sink=-1.25f*v*sin(p.pitch);
 else if(forward>0&&dive>.3f)sink=-.05f-v*sin(p.pitch);
 if(dive>0||swim>=1){
  float floor=wet+.37f-.62f;
  dive=clamp(dive+sink*dt,0,mx(0,swim>=1?floor:mn(floor,dive-.6f*dt)));
 }
 submerged=sm(.3f,.56f,dive);v*=mix(1.f,mx(.35f,cos(p.pitch)),submerged);
 // In the air a body keeps the speed it left with. It can lean, no more.
 float accel=1-exp(-dt*(airborne?.9f:mix(11,3.8f,swim)));
 if(airborne&&norm*len(ux,uz)<.1f)accel=0;
 vx=mix(vx,v*ux,accel);vz=mix(vz,v*uz,accel);

 // Too steep to stand on, or stepping down onto it: the ground slides away
 // underfoot until it eases off. Leaning uphill brakes.
 bool loose=!airborne&&!rocky&&swim<.3f&&feet-ground(p.x,p.z)<.12f;
 // Lean into the hill while the slide is still slow and the boots bite again.
 bool bite=along<-.2f&&steep<1.55f&&len(skidX,skidZ)<1.3f;
 if(loose&&!bite&&(steep>2.4f||(steep>(sliding?grip:keys[16]?1.2f:1.55f)&&(sliding||along>.35f)))){sliding=true;
  float pull=9.8f*(steep-(along<-.2f?1.25f:.72f))/(1+steep*steep);skidX+=gx*pull*dt;skidZ+=gz*pull*dt;float s=len(skidX,skidZ);if(s>15){skidX*=15/s;skidZ*=15/s;}
 }else if(!airborne){
  // Running up the far side costs the speed the near side gave.
  if(skidX*gx+skidZ*gz<0){float pull=9.8f*steep/(1+steep*steep);skidX+=gx*pull*dt;skidZ+=gz*pull*dt;}
  float k=exp(-dt*(steep<.6f?3.4f:1.9f));skidX*=k;skidZ*=k;if(len(skidX,skidZ)<.25f)skidX=skidZ=0;sliding=skidX!=0||skidZ!=0;}
 float goX=vx+skidX,goZ=vz+skidZ;

#ifdef VEYRA_BLOOD
 float X=p.x,Z=p.z;
 veyra_Motion pos{X,Z};
 veyra_move(&pos,goX*dt,goZ*dt);
 vport::check();
 ++vport::metrics.moves;
 float dx=pos.x-X,dz=pos.z-Z;
#else
 float X=p.x,Z=p.z,dx=clamp(X+goX*dt,-3998,3998)-X,dz=clamp(Z+goZ*dt,-3998,3998)-Z;
#endif

 // Walk into a stone below head height and the hands go up and over it.
 climbing=false;
 if((solidTop||rocky)&&(swim<.5f||(rocky&&dive<.3f))&&norm*len(ux,uz)>.1f){
  if(swim>=.5f&&pushing>.1f)feet=mx(feet,body()); // hauling out over a ledge
  // The step itself decides first, then a look a little further on.
  float nx,nz,top=wallTop(X+dx,Z+dz,nx,nz);if(top<-1e8f)top=wallTop(X+ux*.16f,Z+uz*.16f,nx,nz);
  float into=-(nx*ux+nz*uz)/mx(.01f,len(ux,uz));
  if(top>-1e8f&&top-feet<mantle&&(into>.55f||len(nx,nz)<.5f))pushing+=dt;else pushing=mx(0,pushing-3*dt);
  if(pushing>.13f&&top>-1e8f&&top-feet<mantle){climbing=true;airborne=false;lift_=0;float roof=inRock(p.x,p.z)?standing(p.x,p.z).roof:1e6f;feet=mx(feet,mn(roof-1.84f,feet+mix(1.5f,2.3f,sm(.5f,1.6f,top-feet))*dt));}
 }else pushing=0;
 if(!stepOn(X+dx,Z+dz)&&!climbing){
  // A wall met in flight or in a slide takes the speed that ran into it.
  if(airborne||sliding){skidX*=.4f;skidZ*=.4f;vx*=.4f;vz*=.4f;}
  traverse(X,Z,dx,dz);}
 float dist=len(p.x-X,p.z-Z);
 settleFeet(dt,swim);
 pace=mix(pace,sm(.08f,1.6f,dist/dt),accel);
 swim=swimBlend(waterAt(p.x,p.z)-(solidTop?feet:underfoot(p.x,p.z)));
 if(swim>=1||airborne||climbing||len(skidX,skidZ)>2.5f)stride=0;
 else{
  float go=dist/dt;stepLong=marching?mix(stepLong,mix(clamp(.30f+.29f*go-.0125f*go*go,.36f,1.85f),mn(.70f,.36f+.3f*go),climb),1-exp(-dt*9)):mix(keys[16]?1.41f:.87f,.70f,climb);float incr=dist*(1-swim)/stepLong;
  gait+=PI*incr;stride+=incr;
  if(stride>=1){stride-=1;foot++;}
 }
 float afloat=(waterAt(p.x,p.z)>0?.014f:.030f)*sin(elapsed*1.61f)+.009f*pace*sin(elapsed*3.75f);
 // The head follows the boots up a step without snapping.
 // A springy neck, damped so it never overshoots, takes out the small hops.
 {float to=(feet-underfoot(p.x,p.z))*(1-swim);
  if(airborne){perchV=mx(lift_,-17);perch=to;}
  else{float w=climbing?15.f:8.5f,e=perch-to,a=(perchV+w*e)*dt,k=float(exp(-w*dt));perch=to+(e+a)*k;perchV=(perchV-w*a)*k;}}
 float want=restingEye(p.x,p.z)+perch+mix(.025f*pace*sin(2*gait),afloat*(1-submerged),swim)-dive;
 // In the air the eye is simply above the boots, whatever lies far below.
 if(airborne&&swim<.5f)want=mx(feet+restingEyeHeight,waterAt(p.x,p.z)+.37f-(lift_<-3?1.2f:0.f));
 eyeHeight=mix(eyeHeight,want,1-exp(-dt*(airborne&&swim<.5f?mix(19,45,sm(4,12,-lift_)):mix(19,7,swim))));
 // However fast the hill comes up, the eyes stay well clear of it.
 if(swim<.05f&&!inRock(p.x,p.z))eyeHeight=mx(eyeHeight,ground(p.x,p.z)+1.02f);
 if(inRock(p.x,p.z)){float overhead=standing(p.x,p.z).roof;for(int k=0;k<4;k++)overhead=mn(overhead,standing(p.x+(k<2?.22f:-.22f),p.z+(k&1?.22f:-.22f)).roof);
  if(overhead>feet+1.25f)eyeHeight=mn(eyeHeight,overhead-.22f);}
}
static void updateWalk(float dt,float speedScale=1){
 // At sprint speed each slice covers at most 10 cm, even during a hitch.
 if(!(dt>0))return;
 dt=mn(dt,.25f);
 int n=1+int(dt*(airborne&&lift_<-9?150.f:60.f));
 for(int i=0;i<n;++i)walkSlice(dt/n,speedScale);
}
