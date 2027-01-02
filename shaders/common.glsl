// A partial mip correction for surfaces reconstructed from a smaller scene.
// Cutout coverage and wet specular normals keep their conservative footprint.
uniform float surfaceBias;
uniform float drawn; // 1: the island as somebody would draw it. Flat paint, two tones of light, ink
#define pic(m,uv) texture(soils,vec3(uv,m),drawn*4.5)
uniform sampler2D geoMap,detailMap,elev,biomes,grain,mirrorTex,sceneTex,leaves,shadows,glyph;
// Rock, turf, gravel and forest floor share one texture array with their relief.
uniform sampler2DArray soils;
// The camera the reflection was drawn with, which may be a frame old.
uniform vec3 seenFront,seenSide,seenUp;uniform float seenLens;
const float stoneMap=0.,stoneN=1.,sodMap=2.,sodN=3.,shingle=4.,shingleN=5.;
vec4 picGrad(float m,vec2 uv,vec2 dx,vec2 dy){float a=dot(dx,dx),b=dot(dy,dy);return textureLod(soils,vec3(uv,m),max(0.,.5*log2(max(max(min(a,b),max(a,b)*.04)*1048576.,1.))+surfaceBias)+drawn*4.5);}
vec4 picLod(float m,vec2 uv,float l){return textureLod(soils,vec3(uv,m),l+drawn*4.5);}
uniform vec3 eye,side,up,front,sun;
uniform vec4 viewp,weather,params,other,dive;
uniform sampler2D depthTex;
// xy: sub-pixel offset of this frame. z: frame count. w: shadow cascade.
uniform vec4 jitter,sunBox[3];uniform vec3 shadowSun;
#define frameId jitter.z
// Position, strength and axis of the active lamp.
uniform vec4 torchAt;uniform vec3 torchDir;
// Share of the last shaded pixel's light that came straight from the sun.
float sunShare=0.;
#define aspect viewp.x
#define lens viewp.y
#define time viewp.z
#define pass viewp.w
#define clouds weather.x
#define rain weather.y
#define wet weather.z
#define foggy weather.w
#define wind params.x
#define level params.y
#define quality params.z
#define grade params.w
#define clockH other.x
#define pixelX other.y
#define pixelY other.z
uniform vec4 tarnAt; // middle and reach of the lake
float sat(float f){return clamp(f,0.,1.);}
float sq(float f){return f*f;}
float smoothr(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3.-2.*t);}
float rnd(vec2 p){vec3 p3=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));p3+=dot(p3,p3.yzx+33.33);return fract((p3.x+p3.y)*p3.z);}
// Light under the two hills, traced through the rock itself by rockmesh.h.
// x: average light arriving, as a share of an open sky. yzw: the way it comes
// from (east, up, north). The layer above each volume maps the ground.
uniform sampler3D rockLight;uniform vec4 hollowAt[2],hollowSize[2];uniform float underRock;uniform vec4 sunPool[2];
const vec4 openSky=vec4(.58,0.,.63,0.);
int hollowOf(vec3 p){
 for(int i=0;i<2;i++){vec3 q=vec3(p.x-hollowAt[i].x,hollowAt[i].y-p.z,p.y-hollowAt[i].z)*hollowSize[i].w;
  if(all(greaterThan(q,vec3(1.,1.,-4.)))&&all(lessThan(q,hollowSize[i].xyz-1.)))return i;}
 return -1;
}
vec4 hollowLight(vec3 p){
 int i=hollowOf(p);if(i<0)return openSky;
 vec3 q=vec3(p.x-hollowAt[i].x,hollowAt[i].y-p.z,p.y-hollowAt[i].z)*hollowSize[i].w,m=hollowSize[i].xyz,size=vec3(textureSize(rockLight,0));
 float rim=min(min(min(q.x,q.y),min(m.x-q.x,m.y-q.y)),m.z-q.z)-1.;
 vec4 l=textureLod(rockLight,vec3(q.xy,clamp(q.z,.5,m.z-.5)+hollowAt[i].w)/size,0.);
 return mix(openSky,l,smoothstep(0.,4.,rim));
}
// x: metres of turf left before the opening, negative where it is cut away.
// y: bare rock showing. z: spray and seepage.
vec4 hollowMap(vec3 p){
 int i=hollowOf(p);if(i<0)return vec4(9.,0.,0.,0.);
 vec3 size=vec3(textureSize(rockLight,0));
 return textureLod(rockLight,vec3(vec2(p.x-hollowAt[i].x,hollowAt[i].y-p.z)*hollowSize[i].w,hollowSize[i].z+.5+hollowAt[i].w)/size,0.);
}
// Sky light on a surface, against the same surface out in the open.
float skyOn(vec4 l,vec3 N){return max(0.,l.x+.667*dot(l.yzw,vec3(N.xy,-N.z)));}
// What a wet face sees in one direction. The volume only knows which side the
// light is on, so sharpen that into an opening, and let rock end the look.
float glimpse(vec3 p,vec3 R){
 vec3 r=vec3(R.xy,-R.z);float got=0.,left=1.;
 for(int i=0;i<2;i++){float s=i==0?2.4:9.;if(hollowOf(p+R*s)<0)break;vec4 l=hollowLight(p+R*s);float m=length(l.yzw);if(l.x<.0005)break;
  float a=pow(.5+.5*dot(l.yzw,r)/max(m,1e-5),7.),k=min(1.,m/(l.x*1.4));got+=left*l.x*mix(.45,2.6*a,k)*.62;left*=.55;}
 return got;
}
float shelterAt(vec3 p){int i=hollowOf(p);return i<0?0.:1.-smoothstep(.01,.30,hollowLight(p).x);}
float daylight(){return smoothstep(-.115,.165,sun.y);}
vec3 lightVec(){return sun.y>-.06?sun:-sun;}
vec3 solar(){return mix(vec3(1.,.38,.16),vec3(1.,.902,.743),smoothstep(.035,.64,sun.y))*smoothstep(-.065,.085,sun.y)*mix(1.64,.066,clouds);}
// The night key follows the moon. Fade across the horizon so that
// lightVec can change hemisphere without throwing a second shadow.
vec3 keyLight(){
 float moon=smoothstep(.065,.23,-sun.y)*(1.-.79*clouds*clouds);
 return solar()+vec3(.081,.111,.156)*moon;
}
vec3 ambient(){return mix(vec3(.043,.059,.086),mix(vec3(.245,.321,.454),vec3(.435,.51,.609),clouds),daylight());}
vec3 horizon(vec3 d){
 float day=daylight(),setting=1.-smoothstep(.0,.29,abs(sun.y));
 float r=pow(sat(dot(d,sun)*.5+.5),4.);
 vec3 h=mix(vec3(.38,.54,.765),vec3(.5,.568,.636),clouds);
 h=mix(h,mix(vec3(.614,.423,.39),vec3(1.46,.648,.283),r),setting*(1.-clouds*.75));
 float scatter=1.+.62*pow(sat(-dot(d,sun)),6.)*(1.-clouds);
 return mix(vec3(.027,.043,.073)*scatter,h,day);
}
// A narrow reflector and a much shorter flood. Distances are in metres.
// Surfaces and particles share this profile, including the reflected pass.
uniform vec4 torchCast; // shadow enabled, reach, night power, shadow far plane
#define lampLimit torchCast.y
const vec3 torchTint=vec3(.995,.972,.946);
float throwMetres(){
 float weatherLoss=max(.55*foggy,.36*rain);
 return mix(lampLimit*(1.-weatherLoss),8.,step(.5,dive.w));
}
// The lamp sees the world from its own place on the brow, a hand above the
// eyes. What it cannot see stays dark: the fourth square of the shadow map.
vec4 lampSpace(vec3 p){
 vec3 d=p-torchAt.xyz,f=torchDir,s=normalize(cross(f,abs(f.y)>.999?vec3(0.,0.,1.):vec3(0.,1.,0.))),u=cross(s,f);float z=dot(d,f);
 float farZ=torchCast.w;
 return vec4(dot(d,s)/1.32,dot(d,u)/1.32,((farZ+.1)*z-.2*farZ)/(farZ-.1),z);
}
float lampSees(vec3 p){
#ifdef PIXELS
 vec4 c=lampSpace(p);if(c.w<.12)return 1.;vec2 q=c.xy/c.w;if(max(abs(q.x),abs(q.y))>.985)return 1.;
 float at=(c.z/c.w)*.5+.5,z=c.w,lit=0.,a=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*jitter.z,vec2(.06711056,.00583715))))*6.2831853;
 // Depth falls off as 1/z, so allow the same few centimetres everywhere.
 float slack=.1004*(.010+.012*z)/(z*z),texel=1./float(textureSize(shadows,0).y);
 for(int i=0;i<5;i++){float r=sqrt((float(i)+.5)/5.)*texel*2.1,t=a+float(i)*2.3999632;vec2 u=clamp(q*.5+.5+vec2(cos(t),sin(t))*r,1.5*texel,1.-1.5*texel);
  lit+=step(at-slack,textureLod(shadows,vec2((u.x+3.)*.25,u.y),0.).r);}
 return mix(lit*.2,1.,smoothstep(lampLimit*.83,lampLimit,z));
#else
 return 1.;
#endif
}
float reflectorPower(){return torchCast.z*(1.-step(.5,dive.w));}
float torchBeam(float c,float r,float boost){
 // White central spot, wider reflector and diffuse spill. Drive the
 // emitter after the first metre so it does not light up the rifle.
 float angle=max(0.,1.-c);
 float core=1.+mix(32.,12.,boost)*angle;
 float skirt=1.+mix(6.5,3.6,boost)*angle;
 float focus=mix(51.,88.,smoothstep(.10,.56,r))*(1.-smoothstep(.49,1.,r));
 float spill=26.*(1.-smoothstep(.24,.65,r));
 float drive=boost*smoothstep(.024,.07,r);
 float spot=1.+48.*angle;
 float reflector=(1.+6.5*drive)/(core*core)+drive*24./(spot*spot);
 return (focus*reflector+spill*(1.+2.4*drive)/(skirt*skirt))*smoothstep(.55,.78,c);
}
vec3 torchOn(vec3 p,out vec3 l){
 l=torchAt.xyz-p;float d2=dot(l,l),reach=throwMetres();
 if(torchAt.w<.003||d2>=reach*reach){l=vec3(0.);return vec3(0.);}
 float d=sqrt(max(d2,1e-6));l/=d;
 float beam=torchBeam(dot(-l,torchDir),d/reach,reflectorPower());
 if(beam<=.0001)return vec3(0.);
 float trans=exp(-d*(.006+.035*foggy+.017*rain+.12*dive.w));
 if(torchCast.x>.5&&pass<.5)trans*=lampSees(p);
 vec3 tint=mix(torchTint,vec3(.94,.978,1.),reflectorPower());
 return tint*(torchAt.w*beam*trans*1.05/(d2+36.));
}
// One flash of burning powder: position and strength. It reaches a few metres
// and is gone in two frames, so it never lights the hillside.
uniform vec4 flashAt;
vec3 flashOn(vec3 p,out vec3 l){l=flashAt.xyz-p;float d2=dot(l,l),w=abs(flashAt.w);l/=sqrt(max(d2,1e-6));if(w>=300.){float k=floor(w*.01)-3.;vec3 c=k<.5?vec3(.24,1.,.32):k<1.5?vec3(.26,.54,1.):k<2.5?vec3(1.,.62,.16):k<3.5?vec3(.80,.32,1.):vec3(1.,.93,.80);return c*(w-100.*(k+3.))*1.05*sq(max(0.,1.-d2/16000.))/(d2*.022+7.);}
 if(flashAt.w<0.)return w>200.?vec3(.60,.74,1.)*(w-200.)*sq(max(0.,1.-d2/150.))/(d2+.45):w>100.?vec3(1.,.58,.24)*(w-100.)*sq(max(0.,1.-d2/60.))/(d2+.30):vec3(1.,.030,.060)*w*sq(max(0.,1.-d2/900.))/(d2+9.);return vec3(1.,.74,.42)*w*sq(max(0.,1.-d2/260.))/(d2+1.22);}
// Rooms put up on the island: a box with its own turn. Sky light fades inside
// and comes back towards the openings. x of roomN is how many there are.
uniform vec4 roomMid[3],roomHalf[3];uniform float roomN;
float roomAt_(vec3 p){
 float s=1.;for(int i=0;i<3;i++){if(float(i)>=roomN)break;vec3 d=p-roomMid[i].xyz;float c=cos(roomMid[i].w),t=sin(roomMid[i].w);d=vec3(c*d.x-t*d.z,d.y,t*d.x+c*d.z);
  vec3 q=roomHalf[i].xyz-abs(d);float in_=min(min(q.x,q.z),q.y);s=min(s,mix(1.,roomHalf[i].w,smoothstep(-.12,.65,in_)));}
 return s;
}
// Weak backscatter against nearby wet surfaces only. Nothing projected on
// open sky, distant ridges or the virtual camera inside a reflection.
vec3 torchHaze(vec3 d,float dist){
 if(torchAt.w<.003||pass>.5||dist>=lampLimit)return vec3(0.);
 float r=dist/min(38.,throwMetres()),humidity=max(foggy-.04,0.)+.36*rain;
 float lit=humidity*(1.-exp(-dist*.31))*torchBeam(dot(d,torchDir),r,0.);
 return torchTint*(.00017*torchAt.w*lit);
}
// Mean density on a slanted ray through an exponential atmosphere.
// The ratio has a finite limit for a level gaze or a mirror camera.
float airMass(float a,float b){
 float dy=abs(a-b);
 return exp(-min(a,b))*(dy<.006?1.-.5*dy:(1.-exp(-dy))/dy);
}
bool below(vec3 d);vec3 murk(vec3 c,vec3 d,float dist,float y);
// Fog that lies in banks. Three points along the view each ask how thick it
// is there: sea mist sits below a wavy ceiling, steam clings to wet ground
// after rain, and dusk and dawn fill the hollows. Banks drift with the wind.
float banks(vec3 d,float dist){
 float steam=sat(wet-1.6*rain)*smoothstep(-.05,.3,sun.y),cool=.55*(1.-smoothstep(.04,.26,abs(sun.y)))*(1.-.7*clouds);
 float amount=foggy*(1.-.6*rain)+steam+cool;if(amount<.03||dist<25.||pass>.5&&rain>.3)return 0.;
 int slices=rain>.3?2:4;
 // Slices at fixed distances: what hides a near hill hides the one behind.
 float sum=0.,from=0.;vec3 o=vec3(eye.x,pass>.5?other.w:eye.y,eye.z);
 for(int i=0;i<slices;i++){
  float to=slices==2?(i==0?420.:4200.):i==0?120.:i==1?420.:i==2?1300.:4200.,run=min(dist,to)-from;if(run<=0.)break;
  vec3 p=o+d*(from+.55*run);
  vec2 w=p.xz+vec2(time*2.1,time*.7)*(1.+wind);
  float n=textureLod(grain,w/1730.,0.).r*.62+textureLod(grain,vec2(.8*w.x-.6*w.y,.6*w.x+.8*w.y)/497.+p.y*.0011,0.).r*.38-.6;
  float over=p.y-textureLod(elev,(p.xz*.25+1024.5)/2049.,0.).r;
  float sea=smoothstep(70.,-30.,p.y-55.-190.*n)*sat(.55+4.2*n)*foggy*2.1;
  float low=smoothstep(34.,2.,over-46.*n)*sat(.30+4.5*n);
  sum+=(sea*(1.-.6*rain)+low*(steam*1.5+cool*.55*smoothstep(170.,40.,p.y)))*run;
  from=to;
 }
 return sum*.00085;
}
// A low sun behind a ridge does not light the air in the ridge's own shade.
float hazeSun(vec3 d,float dist){
 if(dist<250.||sun.y>.42||sun.y<-.04||dot(d,sun)<.3)return 1.;
 float open=0.;
 for(int i=0;i<2;i++){
  vec3 p=vec3(eye.x,pass>.5?other.w:eye.y,eye.z)+d*dist*(i==0?.35:.75);float m=1.,s=60.;
  for(int j=0;j<5;j++){vec3 a=p+sun*s;m=min(m,sat(.6+7.*(a.y-textureLod(elev,(a.xz*.25+1024.5)/2049.,0.).r)/s));s*=2.05;}
  open+=.5*m;
 }
 return mix(.22,1.,open);
}
vec3 air(vec3 c,vec3 d,float dist,float y){
 if(below(d))return murk(c,d,dist,y);
 float ht=pass>.5?other.w:eye.y;
 float lo=max(ht,0.),hi=max(y,0.);
 float dusk=1.-smoothstep(.04,.26,abs(sun.y));
 float groundFog=airMass(lo*.0057,hi*.0057);
 float layer=(.000034+.000070*dusk+.00040*foggy+.00028*rain)*groundFog;
 // Mist rises in pockets along the low ground. Sample at an interior
 // point of the view segment rather than attaching a sheet to the camera.
 if(dist>90.){
   vec2 path=eye.xz+d.xz*dist*.66+vec2(time*1.8,time*.32);
   float densitySample=textureLod(grain,path/2135.,1.).r;
   layer*=1.+smoothstep(90.,650.,dist)*clamp((densitySample-.58)*2.28,-.41,.84);
 }
 // Clean air thins with height, so a summit sees far. What it scatters is
 // blue, what it lets through turns warm: the two are worked out apart.
 float thin=airMass(lo*.00085,hi*.00085);
 // Low-altitude aerial perspective. Preserve close contrast and
 // separate successive ridges in diffuse light without extra texture reads.
 // Keep the near field clear. Separate distant rock faces with a cool,
 // humidity-dependent falloff even on a cloudless afternoon.
 float clean=dist*thin*(.000060+.000038*daylight()*smoothstep(145.,980.,dist));
 clean+=.049*smoothstep(235.,1850.,dist)*daylight()*(1.-smoothstep(180.,770.,lo));
 clean+=.000145*min(dist,1450.)*smoothstep(34.,340.,dist)*groundFog*daylight();
 // Thin moonlit air separates near trees from the valley wall.
 clean+=(1.-daylight())*smoothstep(18.,270.,dist)*(.082+.044*groundFog)*thin;
 float depth=dist*(.00010*clouds*clouds*thin+.00019*rain+layer)+banks(d,dist);
 // Showers hang in curtains. Some hills stand clear while others vanish.
 if(rain>.02&&dist>500.){
  for(int i=0;i<2;i++){
   float r=i==0?950.:2300.;vec2 q=eye.xz+d.xz*r+vec2(time*9.,time*4.);
   depth+=rain*smoothstep(r*.7,r*1.35,dist)*(i==0?.35:.75)*smoothstep(.56,.72,textureLod(grain,q/2900.,1.).r);
  }
 }
 float l=sat(dot(d,sun)),sunlit=hazeSun(d,dist);
 vec3 tint=mix(vec3(.68,.72,.78),vec3(.94,.965,1.),sat(clouds*.76+foggy*.56));
 // Under a rain deck the haze is lit by the grey cloud above it, never
 // brighter. At eye level it still meets the horizon seamlessly.
 tint*=1.-.27*clouds*smoothstep(.45,.95,clouds)*smoothstep(.0,.16,d.y);
 vec3 mist=horizon(d)*tint+solar()*((.22+.32*dusk)*pow(l,11.)+.075*pow(l,3.))*sunlit;
 if(underRock>.01){float in_=1.-.97*underRock*shelterAt(eye+dist*d);depth*=in_;clean*=in_;}
 // Rayleigh: red passes, blue is spread about. Kept a little darker than the
 // sky behind, so ridges stand one behind another instead of drowning.
 vec3 pass_=exp(-clean*vec3(.70,1.,1.55));
 vec3 blue=mix(horizon(d),solar()*.34+ambient()*.60,.55);
 blue=mix(vec3(dot(blue,vec3(.3,.59,.11))),blue,.62)*mix(.62,.90,smoothstep(2500.,9000.,dist));
 c=c*pass_+blue*(1.-pass_);
 return mix(mist,c,exp(-depth))+torchHaze(d,dist);
}
vec2 st(vec2 p){return (p*.25+1024.5)/2049.;}
float h0(vec2 p){return textureLod(elev,st(p),0.).r;}
float det(vec2 p){return textureLod(grain,(p*4.+.5)/512.,0.).b-.5;}
// Bedding planes and the ledges they form on bare rock. world.h holds the
// same two functions for the walker, so keep them identical.
float bedding(vec3 p){return p.y+.17*p.x-.11*p.z+31.*sin(p.x*.0021+1.9*sin(p.z*.0013+.7))+19.*sin(p.z*.0037+1.3*sin(p.x*.0019));}
// Fine noise over a wide floor. Its tile is only a hand or an arm wide, so laid
// plainly it prints a lattice. Each patch of ground takes its own piece of the
// noise instead, chosen by a slow field. at: metres, k: tiles to a metre.
vec4 strewn(vec2 at,float k,vec2 dx,vec2 dy,float field,bool melt){
 float l=field*11.,i=floor(l),f=l-i;vec2 o=fract(sin(vec2(127.1,311.7)*i+vec2(.31,.73))*43758.5453);
 vec4 a=textureGrad(grain,at*k+o,dx*k,dy*k);if(!melt)return a;
 vec2 o2=fract(sin(vec2(127.1,311.7)*(i+1.)+vec2(.31,.73))*43758.5453);
 return mix(a,textureGrad(grain,at*k+o2,dx*k,dy*k),smoothstep(.55,.95,f));
}
// Two slow, unrelated fields for telling patches apart, centred on nothing.
vec2 strew2(vec2 at,float wide,float wider){vec4 a=textureLod(grain,at/(wide*6.),4.5),b=textureLod(grain,at.yx/(wider*6.)+.37,4.);return vec2((a.r-.597)+.8*(b.g-.398),(a.g-.398)+.8*(b.r-.597));}
float strewField(vec2 at){return textureLod(grain,at/5.3,4.).r+.55*textureLod(grain,at.yx/1.9+.31,4.).g+.0035*(at.x+at.y);}
// Joint-bounded blocks of rock. xy: lean, z: height in metres, w: distance
// to the crack beside it, in blocks. world.h repeats this exactly.
vec4 blocks(vec2 p,float size,out float id){
 vec2 q=vec2(.82*p.x+.57*p.y,.82*p.y-.57*p.x)/size+1.1*vec2(det(p*.083),det(vec2(p.y*.071+19.,p.x*.071)))-.5;
 ivec2 i=ivec2(floor(q));vec2 f=q-vec2(i),to=vec2(0.);float a=9.,b=9.;id=0.;
 for(int k=0;k<4;k++){
  ivec2 o=ivec2(k&1,k>>1);float r=texelFetch(grain,(i+o)&511,0).a;
  vec2 d=vec2(o)+.6*(vec2(r,fract(r*36.29))-.5)-f;float m=max(abs(d.x),abs(d.y)*1.3)+.18*(abs(d.x)+abs(d.y));
  if(m<a){b=a;a=m;id=r;to=d;}else if(m<b)b=m;
 }
 vec2 l=vec2(fract(id*23.27),fract(id*21.66))-.5;
 return vec4(l,size*(.30*(fract(id*53.58)-.5)-.42*dot(l,to)-.13*smoothstep(.10,0.,b-a)),b-a);
}
float brokenness(vec2 p,float all){return smoothstep(.06,.40,all)*(.35+.65*smoothstep(-.16,.14,det(p*.031+vec2(5.,0.))));}
float cragNear=1.;
float crag(vec2 p,float h){
 float all=textureLod(geoMap,st(p),0.).r;if(all<=0.)return 0.;
 float id,broken=cragNear>0.?cragNear*brokenness(p,all)*blocks(p,1.9,id).z:0.,k=max(0.,(all-.45)/.55);if(k<=0.)return broken;
 float a=det(p*.11),b=det(vec2(p.y*.23+71.,p.x*.23)),c=det(vec2(p.x*.61,p.y*.61+37.));
 float f=fract(bedding(vec3(p.x,h,p.y))/7.3+.85*a+.22*b);
 return broken+k*(3.6*(smoothstep(.5,1.,f)-f+.22)+3.*(abs(a)-.2)+2.2*(abs(b)-.2)+.9*c);
}
float ground(vec2 p){float h=h0(p);return h+.18*det(p)+.052*det(p*3.)+crag(p,h);}
float wetLevel(vec2 p){vec2 q=(p-tarnAt.xy)/tarnAt.zw;return dot(q,q)<1.?43.:0.;}
// Orthographic light space of one cascade, in [-1,1].
vec3 shpos(vec3 p,int c){
 vec3 l=shadowSun,a=normalize(vec3(l.z,0,-l.x)),b=cross(l,a);vec4 s=sunBox[c];
 float range=c==0?110.:c==1?230.:900.;
 return vec3((dot(a,p)-s.x)/s.w,(dot(b,p)-s.y)/s.w,(s.z-dot(l,p))/range);
}
vec4 project(vec3 p){
 if(pass>1.5)return jitter.w>2.5?lampSpace(p):vec4(shpos(p,int(jitter.w)),1.);
 vec3 d=p-eye;
 float z=dot(d,front);
 return vec4(dot(d,side)/(aspect*lens)+jitter.x*z,dot(d,up)/lens+jitter.y*z,1.000015*z-.150001,z);
}
// Shadow of the mountains, from src/sunlight.h: the height below which a
// point is in shade. Edges soften over a few metres.
uniform sampler2D sunMap;
float landShadow(vec3 p){
 if(hollowOf(p)>=0)p.y=max(p.y,h0(p.xz)+1.); // under the hill only its own rock shades it
 float over=textureLod(sunMap,st(p.xz),0.).r;
 return smoothstep(-1.2,3.4+.004*distance(p,eye),p.y+.6-over);
}
// Project the same wind-driven layer into the sky and onto the ground.
// Both views depend on world position, even in the reflected camera.
vec2 cloudUV(vec2 xz){return (xz+vec2(time*7.9,time*1.85))/11020.;}
float cloudField(vec2 q){
 return textureLod(grain,q,0.).r*.72
       +textureLod(grain,vec2(q.x+2.83*q.y,q.y-2.83*q.x)+vec2(0.,time*.00031),0.).r*.28;
}
float skyShade(vec3 p){
 vec2 q=cloudUV(p.xz+sun.xz*max(26.,1470.-p.y)/max(.22,sun.y));
 float n=cloudField(q);
 float cover=smoothstep(.72-.29*clouds,.815-.31*clouds,n);
 return mix(1.,.245,cover);
}
// Three nested maps cover 24 m, 92 m and 430 m. The sun is a disk, so the
// edge softens with the distance between the caster and the ground: crisp
// at a stem, broad under a crown.
float shadowNoise=0.;
int shadowTaps=5; // turned every frame; the resolve gathers the rest

float shadowSpread=1.; // light that comes a long way down a shaft lands softly
float cascade(vec3 p,int c,float soft){
 vec3 q=shpos(p,c)*.5+.5;if(q.z>1.)return 1.;
 float texel=1./float(textureSize(shadows,0).y),R=sunBox[c].w,range=c==0?110.:c==1?230.:900.;
 float bias=(c==0?.035:c==1?.13:.75)/range*.5;
 vec2 lo=vec2(1.5*texel),hi=vec2(1.-1.5*texel);
 float a=shadowNoise*6.2831853,width=max(texel*1.1,soft);
 if(c==0){
  float sum=0.,hit=0.;
  for(int i=0;i<4;i++){
   float r=sqrt((float(i)+.5)/4.),t=a+float(i)*2.3999632;
   vec2 u=clamp(q.xy+vec2(cos(t),sin(t))*r*.0055*24./R,lo,hi);
   float d=textureLod(shadows,vec2((u.x+float(c))*.25,u.y),0.).r;
   if(d<q.z-bias){sum+=d;hit++;}
  }
  if(hit<.5)return 1.;
  width=clamp((q.z-sum/hit)*2.*range*.0092*shadowSpread/(2.*R),texel*.95,.010*shadowSpread);
 }
 float lit=0.;
 for(int i=0;i<shadowTaps;i++){
  float r=sqrt((float(i)+.5)/float(shadowTaps)),t=a+float(i)*2.3999632;
  vec2 u=clamp(q.xy+vec2(cos(t),sin(t))*r*width,lo,hi);
  lit+=step(q.z-bias,textureLod(shadows,vec2((u.x+float(c))*.25,u.y),0.).r);
 }
 return lit/float(shadowTaps);
}
float shadow(vec3 p){
 if(pass>.5)return 1.;
 for(int c=0;c<3;c++){
  vec3 q=abs(shpos(p,c));
  float edge=max(q.x,q.y)+(c==2?.05:.34)*shadowNoise;
  if(edge<1.&&q.z<1.){
   float s=cascade(p,c,(c==1?.0011:.0009)*(c<2?shadowSpread:1.));
   return c==2?mix(s,1.,smoothstep(.72,.98,max(q.x,q.y))):s;
  }
 }
 return 1.;
}
// Brightness in steps, with an edge just soft enough not to crawl.
vec3 steps_(vec3 c,float n){float l=max(dot(c,vec3(.2126,.7152,.0722)),1e-4),x=log2(l)*n,q=(floor(x)+smoothstep(.36,.64,fract(x))-.5)/n;return c*(exp2(q)/l);}
vec3 flatPaint(vec3 a){float l=dot(a,vec3(.2126,.7152,.0722));return steps_(max(mix(vec3(l),a,1.38),0.),1.15);}
// Grass, rock, cloth and skin see the same sky hemisphere and ground bounce.
vec3 islandBounce(vec3 N,vec3 L,vec3 dir,float open){
 float toSun=dot(N.xz,L.xz)/max(length(L.xz),.05);
 vec3 amb=ambient()*(.5+.5*N.y)*(1.+.2*toSun*(1.-clouds));
 // Cool sky above, warm earth and grass below. Fade out the green
 // bounce on the scree and on the open water.
 float green=smoothstep(1.,10.,eye.y)*(1.-smoothstep(168.,424.,eye.y))*daylight()*open;
 vec3 groundTint=mix(vec3(.146,.125,.105),vec3(.116,.156,.077),green);
 amb+=(dir*sat(L.y)*open*.8+ambient())*groundTint*(.5-.5*N.y)*(1.+1.3*sat(-N.y));
 return amb;
}
// Wrap softens the terminator on thin, scattering foliage. Transmission
// lets sunlight through needles and blades when the eye faces the sun.
vec3 shade(vec3 a,vec3 N,vec3 p,float occ,float vis,float gloss,float wrap,float trans){
 vec3 v=p-eye;float dist=length(v);v/=dist;
 vec3 L=lightVec();
 float nl=dot(N,L);
 float key=sat((nl+wrap)/(1.+wrap));
 vec4 roofed=hollowLight(p+N*.7);
 // Where hardly any sky is seen, no sun can reach.
 vis*=smoothstep(.0015,.012,roofed.x);
 // A face cut off by the turf looks into the ground and finds no light there.
 // There is air between it and the eye, so ask for the light in that air.
 if(roofed.x<.30&&dist>1.6){vec4 air=hollowLight(p-v*1.5);if(air.x>roofed.x)roofed=air;}
 float open_=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open_);
 float open=vis*skyShade(p);
 // Sky light from above, brighter towards the sun, plus sunlight and sky
 // light returned by the ground. Undersides glow instead of going grey.
 vec3 dir=keyLight();
 vec3 amb=islandBounce(N,L,dir,open);
 // Under a roof the sky arrives through its openings, and sunlight that
 // has already struck something comes with it.
 if(open_<.999)amb=mix((ambient()*1.10+dir*sat(L.y)*.27*(1.-.8*clouds))*(skyOn(roofed,N)+.35*min(roofed.x,.03)),amb,open_);
 // A patch of sun on a cave floor lights the cave.
 if(open_<.99&&roofed.x>.001){vec4 s=sunPool[p.x>-900.?1:0];if(s.w>.1){vec3 b=s.xyz+vec3(0.,.6,0.)-p;float d2=dot(b,b);
  amb+=dir*(1.-.9*clouds)*s.w*.16/(d2+9.)*(.35+.65*sat(dot(N,b)/sqrt(d2+.1)))*smoothstep(.001,.014,roofed.x)*(1.-open_);}}
 amb*=occ;if(roomN>.5)amb*=roomAt_(p);
 float lit=open>.004?open*shadow(p+N*min(.05,.012+.0006*dist)):0.;
 if(drawn>.5){ // one tone in the light and one out of it, and the colour itself in a few flat patches
  a=flatPaint(a);amb=ambient()*(dot(amb,vec3(1.))/max(dot(ambient(),vec3(1.)),1e-4));float leafy=smoothstep(.12,.4,wrap),t=smoothstep(-.03,.05,mix(nl,.35*nl+.30,leafy)+.04)*mix(1.,smoothstep(.30,.52,lit),smoothstep(.004,.02,open)*step(.004,open)+step(open,.004)*(1.-clouds));
  vec3 fill=mix(amb,vec3(dot(amb,vec3(.333)))*vec3(.94,1.,1.10),.25)*mix(vec3(.60,.66,.90),vec3(1.16,1.12,1.04),t),c=a*(fill+dir*t*.92);
  if(torchAt.w>.003&&dist<lampLimit+.2){vec3 l,e=torchOn(p,l);c+=a*e*smoothstep(.02,.10,dot(N,l)+wrap*.5);}
  if(abs(flashAt.w)>.001){vec3 l,e=flashOn(p,l);c+=a*e*smoothstep(.02,.10,dot(N,l)+wrap*.5);}
  sunShare=t*.6;return air(c,v,dist,p.y);
 }
 float spec=pow(sat(dot(N,normalize(L-v))),32.)*gloss;
 float through=trans*(.85*pow(sat(dot(v,L)),5.)+.18*sat(-nl))*occ;
 // Thin foliage scatters more green and gold than blue when backlit.
 vec3 direct=(a*(key+through*vec3(1.26,1.43,.79))+spec)*dir*lit,sky=a*amb;
 const vec3 Y=vec3(.2126,.7152,.0722);
 if(torchAt.w>.003&&dist<lampLimit+.2){
  vec3 l,e=torchOn(p,l);float tl=dot(N,l);
  // Leaves and blades glow through; wet or polished things flash back.
  sky+=e*(a*(sat((tl+wrap)/(1.+wrap))+.30*trans*sat(-tl)+.05)*mix(1.,occ,.6)+pow(sat(dot(N,normalize(l-v))),40.)*gloss*2.2);
 }
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(p,l);sky+=e*(a*(sat((dot(N,l)+wrap)/(1.+wrap))+.05)+pow(sat(dot(N,normalize(l-v))),40.)*gloss*2.);}
 sunShare=dot(direct,Y)/max(dot(direct+sky,Y),1e-5);
 return air(sky+direct,v,dist,p.y);
}
// How far the wind carries the tip of something `stiff` metres tall at q.
// Gusts cross the land in long fronts. A meadow shows each one coming.
float front_(vec2 q,float t){float a=dot(q,vec2(.86,.51));return smoothstep(.05,1.,sin(a*.071-t*(.42+.75*wind)+1.7*sin(q.x*.019-q.y*.031+t*.05)))*(.6+.4*sin(a*.023-t*.17));}
// What a rotor presses down: x and z of it, how wide, how hard.
uniform vec4 rotorWash;
vec2 breezeAt(vec2 q,float stiff,float t){
 float phase=q.x*.37+q.y*.14,wave=phase-t*(.86+1.26*wind);
 float gust=.63+.23*sin(wave+1.36*sin(.19*q.y+t*.24))+.14*sin(.84*q.x-.32*q.y-t*3.21)+1.15*front_(q,t);
 float lean=(.40+wind*.50)*gust*wind*stiff;
 // Inside a gust everything also shivers.
 float shiver=(.05+.10*front_(q,t))*wind*stiff;
 vec2 push=vec2(0.);if(rotorWash.w>.002){vec2 o=q-rotorWash.xy;float l=length(o)+.05,k=rotorWash.w*(1.-smoothstep(rotorWash.z*.35,rotorWash.z,l))*smoothstep(0.,3.,l);push=o/l*stiff*k*(.95+.30*sin(l*1.15-t*15.+q.x*.21)+.16*sin(q.x*1.9-q.y*2.3+t*21.));}
 return push+vec2(lean+.45*shiver*sin(t*5.3+q.x*1.7+q.y*2.3),.31*lean+shiver*sin(t*2.71+wave));
}
vec2 breeze(vec2 q,float stiff){return breezeAt(q,stiff,time);}
#ifdef PIXELS
// Leaves, bark and stones overlap many times in one pixel. Instead of being
// lit each time, they note what they are, and compose.frag lights whatever is
// left on top, once. Zero means the colour is already light.
layout(location=1)out uvec4 later;
vec2 foldN(vec3 n){n/=abs(n.x)+abs(n.y)+abs(n.z);vec2 q=n.y>=0.?n.xz:(1.-abs(n.zx))*vec2(n.x>=0.?1.:-1.,n.z>=0.?1.:-1.);return q*.5+.5;}
vec3 unfoldN(vec2 q){q=q*2.-1.;vec3 n=vec3(q.x,1.-abs(q.x)-abs(q.y),q.y);float t=max(-n.y,0.);n.x+=n.x>=0.?-t:t;n.z+=n.z>=0.?-t:t;return normalize(n);}
// The raw picture under water. Stones, logs and plants are stored there as bare
// colour, waiting for their light. Read as they are they would shine by
// themselves, so light them here, simply: sky, sun and lamp.
vec4 sunk(vec4 raw,uvec4 k,vec3 at){
 if((k.w&1u)==0u)return raw;
 vec3 n=unfoldN(vec2(k.x&255u,k.x>>8)/255.),L=lightVec();float sky_=hollowLight(at).x,vis=float(k.y&63u)/63.*smoothstep(.0015,.012,sky_);
 if(vis>.004)vis*=shadow(at+n*.04); // a roof or a wall shades what lies in the water too

 vec3 sun_=(keyLight())*sat(dot(n,L))*vis*skyShade(at),tl,e=torchOn(at,tl);
 return vec4(raw.rgb*((ambient()*(.5+.5*n.y)*min(1.,sky_*1.5+.02)+sun_)*raw.a+e*sat(dot(n,tl))),.5);
}
uint bits(float v,float top,float n){return uint(sat(v/top)*n+.5);}
vec4 leave(vec3 a,vec3 N,float occ,float vis,float gloss,float wrap,float trans,float film,float sway){
 vec2 o=foldN(N);later=uvec4(bits(o.x,1.,255.)|bits(o.y,1.,255.)<<8,bits(vis,1.,63.)|bits(gloss,.5,31.)<<6|bits(wrap,.62,31.)<<11,bits(trans,1.,63.)|bits(film,.5,255.)<<6,1u|bits(sway,1.6,32767.)<<1);
 return vec4(a,occ);
}
#endif
// The soldier's camouflage: four dark tones in torn patches, laid through the
// body itself, so it runs on across seams, straps and pouches.
float lump(vec3 p){vec3 i=floor(p),f=p-i;f=f*f*(3.-2.*f);vec4 a;float r[2];
 for(int k=0;k<2;k++){vec3 j=i+vec3(0.,0.,float(k));a=vec4(rnd(j.xy+37.17*j.z),rnd(j.xy+vec2(1.,0.)+37.17*j.z),rnd(j.xy+vec2(0.,1.)+37.17*j.z),rnd(j.xy+vec2(1.,1.)+37.17*j.z));r[k]=mix(mix(a.x,a.y,f.x),mix(a.z,a.w,f.x),f.y);}
 return mix(r[0],r[1],f.z);}
// Material ids from tools/forge.py. Wear follows each part through a reload.
#ifdef PIXELS
vec3 railFinish(vec2 st,out float metal,out float rough){
 float m=floor(st.x)-30.;
 float flutes=fract(st.x)*6.2831853*32.;
 float cuts=st.y*1700.;
 float detail=1.-smoothstep(.8,3.1,fwidth(cuts)+fwidth(flutes));
 float knurl=sin(flutes)*sin(cuts)*detail;
 metal=.82;rough=.39+.07*knurl;
 if(m<.5)return vec3(.046,.053,.059)*(1.+.42*knurl);
 if(m<1.5){rough=.29;return vec3(.139,.152,.16);}
 if(m<2.5){metal=.01;rough=.84;return vec3(.020,.022,.023)*(1.+.16*knurl);}
 if(m<3.5){rough=.12;metal=.46;return vec3(.12,.20,.23);}
 return vec3(.48,.261,.072);
}
#endif
vec3 projectorFinish(vec3 p,float m,out float metal,out float rough){
 vec3 albedo=m<.5?vec3(.027,.032,.035):m<1.5?vec3(.24,.109,.033):
  m<2.5?vec3(.139,.147,.134):m<3.5?vec3(.010,.012,.012):
  m<4.5?vec3(.060,.065,.029):m<5.5?vec3(.41,.102,.012):
  m<6.5?vec3(.74,.64,.4):m<7.5?vec3(.316,.036,.012):
  m<8.5?vec3(.042,.030,.04):m<9.5?vec3(.039,.018,.012):m<10.5?vec3(.012,.025,.033):vec3(.003);
 metal=m<.5?.76:m<1.5?.84:m<2.5?.89:m<3.5?.04:m<4.5?.32:m<5.5?.26:m<6.5?.13:m<7.5?.36:m<8.5?.74:m<9.5?.07:m<10.5?.53:.05;
 rough=m<.5?.45:m<1.5?.39:m<2.5?.34:m<3.5?.79:m<4.5?.54:m<5.5?.53:m<6.5?.50:m<7.5?.48:m<8.5?.58:m<9.5?.66:m<10.5?.19:.79;
 float patina=.63*lump(p*62.)+.37*lump(p*119.+3.);
 float speck=lump(p*485.);
 albedo*=.37+.63*smoothstep(.23,.62,patina);
 if(metal>.23){
  float chip=smoothstep(.71,.765,patina+speck*.085);
  albedo=mix(albedo,vec3(.215,.176,.134),chip*.71);
  metal=mix(metal,.89,chip);
 }
 rough=clamp(rough+.27*(speck-.5)+.11*(patina-.5),.09,.96);
 return albedo;
}
// The signal pistol's enamel and its flares' caps, in the colour of their owner.
vec3 ownFinish(vec3 p,float coat,vec3 ink,out float metal,out float rough){
 float worn=.63*lump(p*62.)+.37*lump(p*119.+3.),grain=lump(p*485.),bare=coat*smoothstep(.73,.77,worn+.085*grain);
 metal=.8*bare;rough=mix(mix(.58,.40,coat)+.16*(grain-.5),.45,bare);
 return mix(ink*(.60+.40*smoothstep(.2,.6,worn)),vec3(.20,.19,.17),bare);}
vec3 blackCamo(vec3 base,vec3 at){
 vec3 p=at+3.;p+=.030*(vec3(lump(p*26.),lump(p*26.+9.),lump(p*26.+21.))-.5);p*=vec3(.82,1.3,.82);
 float a=lump(p*8.5),b=lump(p*12.+17.),c=lump(p*19.+41.),w=.018;
 vec3 t=vec3(.0235,.0238,.0255);t=mix(t,vec3(.052,.052,.054),smoothstep(-w,w,a-.55));t=mix(t,vec3(.0095,.0097,.0105),smoothstep(-w,w,b-.57));t=mix(t,vec3(.047,.043,.038),smoothstep(-w,w,c-.70));
 return 1.85*t*mix(1.,clamp(dot(base,vec3(.2126,.7152,.0722))/.040,.25,2.4),.75);} // the cloth's own folds and wear stay
// Material numbers here are the soldier texture slots plus one.
vec3 uniformDye(vec3 base,vec3 at,float id){
 if(id>7.5)return base;
 float l=dot(base,vec3(.2126,.7152,.0722));
 if(id>6.5){
  float skin=smoothstep(1.10,1.31,base.r/max(base.g,.001));
  return mix(vec3(.024,.026,.024)*clamp(l*21.,.35,1.65),base,skin);
 }
 if(id>4.5)return max(vec3(.006),vec3(1.,.88,.74)*l*.68);
 if(abs(id-1.)<.5||abs(id-3.)<.5)
  return mix(vec3(.031,.035,.026)*clamp(l*19.,.21,2.9),base,.21);
 return max(blackCamo(base,at)*vec3(.89,.96,.78),vec3(.006));
}
vec3 illuminate(vec3 a,vec3 N,vec3 p,float occ,float vis,float gloss){return shade(a,N,p,occ,vis,gloss,0.,0.);}
// Sparse expanding capillary waves in local world coordinates. At grazing
// angles the subpixel oscillations fade, so ripples never alias at distance.
vec2 rainRings(vec2 p,float dist){
 if(rain<.02||dist>31.||quality<.5)return vec2(0.);
 vec2 ripple=vec2(0);
 for(int i=0;i<3;i++){
   vec2 q=p*(2.42+float(i)*.51)+vec2(.371,.147)*float(i);
   vec2 k=floor(q);
   float offset=rnd(k+float(i)*87.72);
   float t=fract(time*(1.48+float(i)*.28)+offset);
   vec2 delta=fract(q)-vec2(.5)+vec2(offset-.5,rnd(k+.927)-.5)*.41;
   float rad=length(delta);
   float d=rad-(.13+.14*rnd(k+37.))*t;
   float ring=sin(149.*d)*exp(-abs(d)*39.)*smoothstep(.01,.12,t)*smoothr(.96,.32,t);
   ripple+=delta/(rad+.002)*ring*step(offset,.51*rain);
 }
 return ripple*smoothr(29.,5.,dist);
}
// ---- Surf. src/sea.h evaluates the same wave for the swimmer. ----
uniform sampler2D shoreMap,rockMap,foamMap,waves;
#define surfPeriod 6.4
vec2 turn(vec2 p,float a){float c=cos(a),s=sin(a);return vec2(c*p.x-s*p.y,s*p.x+c*p.y);}
// Seconds to the shore, still depth, and the direction of travel.
vec4 shoreAt(vec2 p){return textureLod(shoreMap,st(p),0.);}
// The same through a cubic filter, so crests bend smoothly between samples.
vec4 shoreSmooth(vec2 p){
 vec2 q=st(p)*2049.-.5,i=floor(q),f=q-i,g=1.-f;
 vec2 w0=g*g*g/6.,w1=(4.-6.*f*f+3.*f*f*f)/6.,w3=f*f*f/6.,w2=1.-w0-w1-w3,a=w0+w1,b=w2+w3;
 vec2 A=(i-.5+w1/a)/2049.,B=(i+1.5+w3/b)/2049.;
 return a.y*(a.x*textureLod(shoreMap,A,0.)+b.x*textureLod(shoreMap,vec2(B.x,A.y),0.))
       +b.y*(a.x*textureLod(shoreMap,vec2(A.x,B.y),0.)+b.x*textureLod(shoreMap,B,0.));
}
const float bank=.135; // typical slope of the strand
// Seconds since a crest that breaks at depth hb broke, once it stands in h.
float brokenFor(float hb,float h){return (sqrt(max(hb,0.))-sqrt(max(h,0.)))*2./(bank*3.13);}
float breakDepth(float A){return max(.12,(1.42*A/.86-.05)/.78);}
float surfClock(float t){return (t+1.1*sin(.137*t)+.7*sin(.071*t+1.3))/surfPeriod;}
// Height of crest m here. Sets build and fade, and no crest is level.
float surfAmp(vec2 q,float m){
 float r=textureLod(grain,q/61.+vec2(fract(m*.381)*7.13,fract(m*.217)*3.7),0.).r;
 return (.30+.98*wind)*(.80+.34*sin(m*.83))*(.5+sat((r-.36)*2.1));
}
// The edge of the swash advances in lobes, never as one line.
float lobes(vec2 q,float m){return 1.+1.15*(textureLod(grain,q/27.+vec2(m*.37,m*.61),0.).r-.6)+.5*(textureLod(grain,q/8.3-vec2(m*.23,m*.41),0.).r-.6);}
float runup(float A,float age){return .95*A*(age<1.7?1.-sq(1.-age/1.7):1.-1.35*sq((age-1.7)/3.4));}
// Damp sand left by the last waves (x) and the film still shining on it (y).
vec2 swashWet(vec2 q){
 vec4 S=shoreAt(q);float z=-S.y;
 if(z>2.6||z<-.3||wetLevel(q)>1.)return vec2(0.);
 float s=surfClock(time+S.x),m=floor(s),t=(s-m)*surfPeriod;vec2 r=vec2(0.);
 for(int k=0;k<3;k++){
  float A=surfAmp(q,m-float(k))*lobes(q,m-float(k)),age=t+float(k)*surfPeriod;
  float reach=.95*A*(age<1.7?1.-sq(1.-age/1.7):1.),in_=smoothstep(-.03,.035,reach-z);
  r=max(r,in_*vec2(exp(-max(age-2.,0.)/13.),exp(-max(age-2.2,0.)/3.4)));
 }
 return r;
}
// Is this pixel of the lens under the waterline?
bool below(vec3 d){return pass<.5&&dive.w>.5&&eye.y+.12*d.y<dive.x+.12*dot(dive.yz,d.xz);}
// Light gathered into a moving net by the ripples overhead.
float caustic(vec2 q,float soft){
 float a=textureLod(waves,(turn(q,.4)-vec2(time*.61,0.))/6.1,soft).b,b=textureLod(waves,(turn(q,-1.1)-vec2(time*.47,0.))/4.3,soft).b;
 return exp(-sq((a-b)*2.7))+.55*exp(-sq((a+b-.5)*3.1));
}
vec3 murkK(){return level>1.?vec3(.20,.080,.096):vec3(.21,.072,.058);}
vec3 murkGlow(vec3 d){
 vec3 L=refract(-lightVec(),vec3(0,1,0),.75);float D=max(level-eye.y,0.),u=.5+.5*d.y;
 vec3 tint=level>1.?vec3(.026,.074,.058):vec3(.018,.066,.084);
 return tint*(ambient()*1.1+solar()*sat(lightVec().y+.15))*exp(-murkK()*D*.75)*(.3+1.5*u*u+.8*pow(sat(-dot(d,L)),5.));
}
vec3 murk(vec3 c,vec3 d,float dist,float y){
 vec3 K=murkK();float D=max(level-y,0.);
 if(D>0.){
  vec3 L=lightVec();vec2 q=eye.xz+d.xz*dist+L.xz*(.75*D/max(.5,L.y));
  float sunny=(1.-.8*clouds)*daylight()*exp(-D*.09);
  c*=exp(-K*D*.85)*(1.+sunny*(1.35*caustic(q,D*.25)-.55));
 }
 vec3 T=exp(-(K+.028)*dist);
 vec3 beam=torchTint*vec3(.5,1.,.95)*torchAt.w*torchBeam(dot(d,torchDir),dist/8.,0.)*.00045*atan(dist/.8)*(1.+.6*T);
 return c*T+murkGlow(d)*(1.-T)+beam;
}

// A shallow inversion over the glens. Cut the viewing ray at the two
// faces of the layer and at the first solid surface. At each sample, a
// ridge pushes the mist out and the sun map distinguishes light from shade.
vec3 valleyAir(vec3 colour,vec3 dir,float distanceToHit){
 if(eye.y<145.||dir.y>=-.018||distanceToHit<115.||dive.w>.5)return colour;
 float blueHour=1.-smoothstep(.04,.24,abs(sun.y)); // mist fills the valleys at dawn and dusk, not all afternoon
 float humid=max(foggy,max(.70*wet,.62*clouds));
 float strength=(.26*blueHour+.62*smoothstep(.16,.62,humid))*smoothstep(145.,400.,eye.y);if(strength<.01)return colour;
 float upper=218.+118.*humid+48.*blueHour;
 float start=max(42.,(eye.y-upper)/(-dir.y));
 float stop=min(min(5900.,distanceToHit),(eye.y-56.)/(-dir.y));
 if(start>=stop)return colour;
 vec2 drift=vec2(1.12,.32)*time*(.6+wind);
 int steps=quality<.5?2:4;
 float stepLen=(stop-start)/float(steps);
 float mass=0.,lit=0.;
 for(int i=0;i<4;i++){
  if(i>=steps)break;
  float t=start+(float(i)+.5)*stepLen;
  vec3 q=eye+dir*t;
  vec2 w=q.xz+drift;
  vec4 low=textureLod(grain,w/2720.,0.);
  vec2 curl=vec2(.81*w.x+.58*w.y,.81*w.y-.58*w.x);
  vec4 billow=textureLod(grain,curl/708.+.22*low.rg+q.y*.00068,0.);
  float cover=.7*(low.r-.60)+.30*(billow.r-.6);
  float y=(q.y-56.)/(upper-56.);
  float gap=q.y-h0(q.xz);
  float sheet=smoothstep(-.065,.15,cover+.08*humid);
  float density=sheet*smoothstep(0.,.24,y)*(1.-smoothstep(.46,.96,y-cover*1.1));
  density*=smoothstep(0.,38.,gap)*(1.-smoothstep(4200.,5900.,t));
  mass+=density;
  lit+=density*landShadow(q)*(.35+.65*y);
 }
 float sunlit=lit/max(mass,.001);
 vec3 vapour=ambient()*.90+solar()*sunlit*(.28+.32*pow(sat(dot(dir,sun)),6.));
 float a=(1.-exp(-mass*stepLen*.0064))*strength;
 // The layer thins to nothing at the level of the eye, never at a line.
 return mix(colour,vapour,min(.75,a)*smoothstep(115.,350.,distanceToHit)*smoothstep(.018,.115,-dir.y));
}
