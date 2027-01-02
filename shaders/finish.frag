// Develop the HDR frame at render resolution. Display sharpening and
// sensor grain follow in present.frag at the window's own resolution.
uniform sampler2D exposureTex,resolvedTex;
uniform vec3 prevFront,prevSide,prevUp;
uniform float shutter,compensation;uniform vec4 rake[3];
uniform vec4 archive;
uniform vec4 dream; // x: the island is showing something, y: out of breath, z: running, w: seconds
uniform vec4 strapDelta;
uniform vec4 portLens; // x: housing, y: autofocus travel, z: ultra-wide blend
uniform vec4 body;  // the camera on the chest. x: roll, y z: how far it has shifted, w: worn at all
uniform vec4 bent;    // xyz: the curve of the lens from the middle outwards, w: soft edges
uniform vec4 lensIs;  // x: flare, y: colour fringes, z: dark corners, w: how far the body leans in
uniform vec4 sensor;  // x: dirt on the glass, y: glow, z: contrast, w: colour
uniform vec4 balance; // rgb: white balance, w: exposure in stops
uniform vec4 spark_;  // the muzzle flash. xy: where, z: how bright
uniform vec4 mount; // curvature, near focus, active, movement
uniform vec4 armMove; // xy: how far the gun crossed the picture this frame, z: aiming, w: blur
uniform sampler2D dirtTex;
uniform vec2 jelly; // the sensor is read from the top down: a turn leans the picture, a shot makes it quiver
uniform vec4 glass; // x: blood on it, y: rain, z: which drops, w: seconds
uniform vec4 hurt; // x: how badly, y: a fresh blow, z: going under
in vec2 uv;
out vec4 color;
const vec3 photopic=vec3(.2126,.7152,.0722);
float luminance(vec3 v){return dot(v,photopic);}
// ACES filmic response (Hill's fit of the RRT and ODT). Highlights roll
// off and desaturate like film or a good sensor instead of clipping flat.
vec3 aces(vec3 v){
 const mat3 into=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777);
 const mat3 outof=mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602);
 v=into*v;
 vec3 a=v*(v+.0245786)-.000090537,b=v*(.983729*v+.4329510)+.238081;
 return outof*(a/b);
}
uniform sampler2D armTex;uniform float armOn; // the weapon, already lit, over everything the lens sees
vec3 world_(vec2 p){return clamp(textureLod(resolvedTex,clamp(p,.001,.999),0.).rgb,0.,64.);}
// Magnified pictures keep their edges when read with a Catmull-Rom filter.
vec3 crisp(vec2 p){
 vec2 size=vec2(textureSize(resolvedTex,0)),pos=clamp(p,.001,.999)*size,c=floor(pos-.5)+.5,f=pos-c;
 vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w12=w1+w2,o=w2/w12;
 vec2 t0=(c-1.)/size,t3=(c+2.)/size,t12=(c+o)/size;
 vec3 m=textureLod(resolvedTex,t12,0.).rgb,a=textureLod(resolvedTex,vec2(t12.x,t0.y),0.).rgb,b=textureLod(resolvedTex,vec2(t0.x,t12.y),0.).rgb,d=textureLod(resolvedTex,vec2(t3.x,t12.y),0.).rgb,e=textureLod(resolvedTex,vec2(t12.x,t3.y),0.).rgb;
 vec3 v=(m*(w12.x*w12.y)+a*(w12.x*w0.y)+b*(w0.x*w12.y)+d*(w3.x*w12.y)+e*(w12.x*w3.y))/(w12.x*w12.y+w12.x*w0.y+w0.x*w12.y+w3.x*w12.y+w12.x*w3.y);
 return clamp(v,min(m,min(min(a,b),min(d,e))),max(m,max(max(a,b),max(d,e)))); // no rings round the sun
}
vec3 over(vec3 c,vec4 a){return c*(1.-a.a)+min(a.rgb,vec3(64.));}
vec3 scene(vec2 p){
 vec3 c=world_(p);
 if(armOn>.5)c=over(c,textureLod(armTex,p,0.));
 return c;
}
// The gun as a lens this close sees it: the stock and the hands too near to be
// sharp, the sight clear when an eye is behind it, all of it smeared by its own speed.
vec4 armNear(vec2 p){
 if(armOn<.5)return vec4(0.);vec2 q=(p-.5)*vec2(aspect,1.);
 float soft=mix(smoothstep(.22,.0,p.y),smoothstep(.20,.46,length(q)),armMove.z)*.0026*min(1.5,armMove.w);if(mount.y>0.){
  soft=mount.y*mix(.0019+.0018*(1.-smoothstep(.10,.56,p.y)),.002*smoothstep(.14,.48,length(q)),armMove.z);
 }
 vec2 v=armMove.xy;if(soft<.0004&&dot(v,v)<1e-7)return textureLod(armTex,p,0.);
 if(mount.y>0.){
  vec2 d=soft*vec2(.67/aspect,.67);
  vec2 a=d+v*.34,b=vec2(-d.x,d.y)+v*.16;
  return .25*(textureLod(armTex,p+a,0.)+textureLod(armTex,p-a,0.)+textureLod(armTex,p+b,0.)+textureLod(armTex,p-b,0.));
 }
 // Same eight disk positions and shutter samples for every pixel.
 float j_=rnd(gl_FragCoord.xy+fract(time*7.3)*61.);
 vec2 disk=vec2(soft/aspect,soft);vec4 sum=vec4(0.);
 sum+=textureLod(armTex,p+vec2(0.250000000,0.000000000)*disk+v*((0.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(-0.319289146,0.292496909)*disk+v*((1.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(0.048868869,-0.556876857)*disk+v*((2.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(0.402449565,0.524913658)*disk+v*((3.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(-0.738536802,-0.130626922)*disk+v*((4.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(0.699597745,-0.445042689)*disk+v*((5.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(-0.233987290,0.870488339)*disk+v*((6.0+j_)*.125-.5),0.);
 sum+=textureLod(armTex,p+vec2(-0.446290734,-0.859258157)*disk+v*((7.0+j_)*.125-.5),0.);
 return sum*.125;
}
// The alpha lattice in grain is white noise. Keep the quintic curve
// and use hardware interpolation between the four neighbouring cells.
float soak(vec2 p){
 vec2 i=floor(p),f=p-i;
 f=f*f*f*(f*(f*6.-15.)+10.);
 return textureLod(grain,(i+f+.5)/512.,0.).a;
}
// Drops standing on the glass, far too near to be sharp. Each cell of a few loose
// grids holds one or none, and the fuller the glass the more of them are there,
// so drying takes them away one at a time and never moves the rest.
// xy: which way the drop bends the view, z: how much of one is here, w: its rim.
vec4 beads(vec2 a,float much,float seed,float slide,float t){
 vec4 r=vec4(0.);
 for(int k=0;k<3;k++){float n=k==0?2.7:k==1?6.1:13.;vec2 q=a*n+vec2(seed*7.3+float(k)*11.7,seed*3.1+float(k)*5.3);
  // no rows and no columns: every cell is pushed about by a slow field first
  q+=vec2(soak(q*.37+seed),soak(q*.37+seed+9.))*1.1;float col=floor(q.x);q.y+=slide*(k==2?0.:1.)*t*(.03+.16*rnd(vec2(col,seed+3.)))*n*.12;vec2 c=floor(q),f=q-c-.5;
  // Even the widest drop cannot reach past .10 + 1.22*.215/.87.
  // Only the upper half of the two sliding layers can stretch vertically.
  if(abs(f.x)>.403||f.y<-.403||(k==2&&f.y>.403))continue;
  // they come in bursts, thick on one side of the glass and few on the other
  float crowd=smoothstep(.30,.78,soak(a*1.7+seed*2.3+float(k)*4.)),id=rnd(c+seed*1.37),share_=much*(k==2?.62:k==1?.34:.17)*(.22+1.35*crowd),here=smoothstep(id-.02,id+.05,share_)*step(id,share_+.02);if(here<=0.)continue;
  float s1=rnd(c+53.9);vec2 o=(vec2(rnd(c+17.1),rnd(c+31.7))-.5)*.20;float R=(.050+.165*s1*s1*s1)*mix(.6,1.,here),tall=1.+.55*step(.70,rnd(c+71.3))*(k==2?.0:1.);
  vec2 d=f-o;d.y/=d.y>0.?tall:1.;
  // Reject empty glass before the angle and ripple calculations.
  if(dot(d,d)>1.98*R*R)continue;
  float an=atan(d.y,d.x);d*=1.+.08*sin(an*2.+id*40.)+.05*sin(an*3.-id*77.);float l=length(d)/R,in_=1.-smoothstep(k==2?.45:.34,1.22,l);
  if(in_>r.z)r=vec4(d/R*(1.-l*.25),in_*here,smoothstep(.45,.92,l)*in_);
 }
 return r;
}
uniform float comic; // a drawn look, for trying out
uniform vec4 faces[20];uniform int facesN; // xy: where, z: half its height, w: how far off
// The face of one killed by a shot to the head comes back as a few coarse blocks
// that move with it. Whatever
// stands in front of it is left alone.
float veiled(vec2 p,out vec3 hidden){
 hidden=vec3(0.);float much=0.,mine=1e9,pz=-1.;
 for(int i=0;i<facesN;i++){vec4 f=faces[i];vec2 d=(p-f.xy)*vec2(aspect,1.)/f.z;if(f.w>mine||abs(d.x)>1.15||abs(d.y)>1.15)continue;
  float cells=mix(2.6,3.6,smoothstep(.02,.16,f.z)),inside_=0.;vec2 c=(floor(d*cells)+.5)/cells;c=clamp(c,-.9,.9);
  inside_=step(dot(c*vec2(1.12,1.),c*vec2(1.12,1.)),1.);if(inside_<.5)continue;
  if(pz<0.)pz=.150001/max(1.000015-(2.*texture(depthTex,p).r-1.),1e-7);if(pz<f.w-.42)continue;
  float cell=f.z/cells,lod=max(0.,log2(cell/pixelY)*.96);vec2 q=f.xy+c*f.z*vec2(1./aspect,1.);
  hidden=textureLod(sceneTex,clamp(q,.002,.998),lod).rgb;much=1.;mine=f.w;}
 return much;}
void main(){
 bool field=grade==5.,chest=body.w>.5;
 bool film=grade==6.,fuji=grade==8.,wide=grade==9.;
 vec2 px=vec2(pixelX,pixelY);
 vec2 ray=uv-.5;
 vec2 plane=ray*vec2(aspect,1.);
 float r2=4.*dot(plane,plane)/(1.+aspect*aspect);
 // The anamorphic frame is 2.39 to 1. What lies outside it is never lit.
 float frame=wide?smoothstep(.0,1.5,(.5*aspect/2.39-abs(ray.y))/pixelY):1.;if(frame<=0.){color=vec4(0.,0.,0.,1.);return;}
 // Its cylinder bends upright lines towards the sides and leaves the middle.
 vec2 p=field?.5+ray*(.929+.07*r2):wide?.5+ray*vec2(.952+.19*ray.x*ray.x,.966+.10*ray.x*ray.x):uv;
 if(chest){ // Apply the radial map around the optical axis before strap travel.
  float cr=cos(body.x),sr=sin(body.x);vec2 q=mat2(cr,sr,-sr,cr)*plane;
  // Same map as bodyProjection(). Resolve the wider rays in the existing
  // post pass, including the gun, before applying the strap transform.
  float radial=bent.x+bent.y*r2+bent.z*r2*r2;
  q*=mix(radial,mix(.76,.94,smoothstep(.15,.79,r2)),portLens.z);
  q+=body.yz;
  q.x+=smoothstep(.025,.65,r2)*(ray.y*jelly.x+.0030*jelly.y*sin(uv.y*31.+glass.w*140.));
  q*=1.-lensIs.w;
  vec2 sensorUV=q/vec2(aspect,1.);
  // Stretch just the last strip during fast rolls instead of repeating
  // the final texel in a band. Unit slope where it meets the flat region.
  vec2 excess=max(abs(sensorUV)-.47,vec2(0.));
  sensorUV-=sign(sensorUV)*excess*excess/(.028+excess)*portLens.z;
  p=clamp(.5+sensorUV,.0015,.9985);
 }
 if(mount.z>.5){
  float cr=cos(body.x),sr=sin(body.x);
  vec2 q=mat2(cr,sr,-sr,cr)*plane+body.yz;
  // A little margin absorbs roll without smearing the edge of the image.
  float margin=min(.12,abs(body.x)*aspect+2.*length(body.yz));
  q*=1.-margin-lensIs.w;
  p=clamp(.5+q*(1.-.16*mount.x*(1.-r2))/vec2(aspect,1.),.0015,.9985);
 }
 if(archive.x>.001){
  float scan=floor(archive.w*24.),band=floor(uv.y*132.);
  float line=(rnd(vec2(band,scan))-.5)*.0014;
  float roll_=smoothstep(.936,1.,fract(uv.y+.29*archive.w));
  float slip=(rnd(vec2(scan,17.))-.5)*.010*roll_;
  if(!chest)p-=ray*.082*(1.-r2)*archive.x;
  p.x+=archive.x*archive.z*archive.y*(line+slip);
  p=clamp(p,.001,.999);
 }
 // Small focal length change as the motor moves. Both planes breathe together.
 p=.5+(p-.5)*(1.-.004*portLens.y);
 vec4 rain_=vec4(0.),gore_=vec4(0.);vec2 on_=ray*vec2(aspect,1.);
 if(glass.y>.01){rain_=beads(on_,glass.y,5.,1.,glass.w);p=clamp(p-rain_.xy*rain_.z*vec2(.050/aspect,.050),.0015,.9985);}
 if(glass.x>.01){gore_=beads(on_*1.08+.31,glass.x,glass.z,.35,glass.w);p=clamp(p-gore_.xy*gore_.z*vec2(.020/aspect,.020),.0015,.9985);}
 if(dream.x>.001){ // the world breathes and will not hold its shape
  vec2 q=ray*vec2(aspect,1.);float t=dream.w,w=dream.x*dream.x;
  p+=w*vec2(sin(q.y*5.+t*.9)+.6*sin(q.y*11.-t*1.3+q.x*4.),cos(q.x*4.+t*.7)+.5*sin(q.x*9.+t*1.1))*.0062;p=mix(p,.5+ray*(.965+.012*sin(t*.8)),w);p=clamp(p,.002,.998);
 }
 bool nearLens=mount.y>.001&&armOn>.5;
 vec4 meterEV=texelFetch(exposureTex,ivec2(0),0);
 vec4 gun_=vec4(0.);
 if(chest||nearLens)gun_=armNear(p);
 else if(armOn>.5)gun_=textureLod(armTex,p,0.);
 // The scene mip chain contains only the world. Use the same coverage as
 // the weapon composite so a bright beam cannot shine through solid metal.
 float worldVisible=1.-sat(gun_.a);

 // Camera motion blur. Re-project this pixel's view ray through last
 // frame's camera. Rotation alone needs no depth and moves everything.
 vec2 ndc=p*2.-1.;
 vec3 dir=front+lens*(side*ndc.x*aspect+up*ndc.y);
 float zf=dot(dir,prevFront);
 vec2 then=vec2(dot(dir,prevSide)/(aspect*lens),dot(dir,prevUp)/lens)/max(zf,.01);
 vec2 vel=(ndc-then)*.5*shutter;
 if(chest){
  vec2 travel=strapDelta.xy+strapDelta.z*vec2(-plane.y,plane.x);
  vel-=shutter*travel/vec2(aspect,1.);
 }
 // Running throws the edges of the view outward; the middle stays readable.
 vel+=ray*dot(ray,ray)*.014*dream.z;if(chest)vel*=.70+.95*r2; // what is at the rim crosses more of the glass
 float span=length(vel/px);
 // Motion replaces the sharp sample completely. Only cave metering
 // and the wide/field color offsets need both samples during a pan.
 bool moving_=span>.75&&zf>.5&&comic<.5;
 vec3 base=vec3(0.);
 if(!moving_||field||wide||meterEV.a>1.)base=chest?crisp(p):nearLens?world_(p):over(world_(p),gun_);
 vec3 c=base;
 if(moving_){
  vel*=min(1.,34.*pixelX/max(length(vel),1e-6));
  // Only the world smears. The gun moves with the head and stays sharp.
  vec3 sum=world_(p);
  // Five taps at Light, nine at Balanced, thirteen at Fine. Integrate
  // over the same shutter interval and keep the weapon layer separate.
  int pairs=quality<.5?2:quality<1.5?4:6;
  for(int i=1;i<=pairs;i++){float o=float(i)*.5/float(pairs);sum+=world_(p+vel*o)+world_(p-vel*o);}
  sum/=float(2*pairs+1);
  c=chest||nearLens?sum:over(sum,gun_);
 }
 {float soft=max(dream.x*.95,dream.y*(.35+.65*smoothstep(.05,.45,dot(ray,ray)*2.2)));
  if(soft>.01){ // two pictures that do not quite meet, and focus lost towards the edge
   float t=dream.w,R=mix(.0035,.017,dream.x)*soft;vec3 sum=c;float n=1.;
   // Same twelve spiral taps. Angle and radius are independent of the pixel.
   vec2 disk=vec2(R,R*aspect);
   sum+=scene(p+disk*vec2(0.221313334,0.000000000));
   sum+=scene(p+disk*vec2(-0.266486655,0.244125188));
   sum+=scene(p+disk*vec2(0.040274106,-0.458936700));
   sum+=scene(p+disk*vec2(0.329841760,0.430211534));
   sum+=scene(p+disk*vec2(-0.603422847,-0.106728966));
   sum+=scene(p+disk*vec2(0.570476842,-0.362903610));
   sum+=scene(p+disk*vec2(-0.190539274,0.708851392));
   sum+=scene(p+disk*vec2(-0.363053797,-0.698999359));
   sum+=scene(p+disk*vec2(0.787044789,0.287404447));
   sum+=scene(p+disk*vec2(-0.818270169,0.337797869));
   sum+=scene(p+disk*vec2(0.394242098,-0.842543347));
   sum+=scene(p+disk*vec2(0.291268447,0.928494193));
   n+=12.;
   vec2 twin=vec2(.011*sin(t*.63)+.006,.007*cos(t*.51))*dream.x+vec2(.0045*sin(t*4.1),0.)*dream.y;
   c=mix(c,sum/n,soft);c=mix(c,scene(p+twin),.38*soft);
  }}
 // The hand crosses the focus plane. Sample the existing scene pyramid
 // before compositing the foreground grip to keep the near plane sharp.
 if(portLens.y>.001){
  float f=portLens.y;
  c=mix(c,textureLod(sceneTex,p,1.7+1.1*f).rgb,.78*f);
 }
 if(chest){ // good glass, but very wide: a thread of colour and a little softness, and only at the rim
  float k=r2*r2*lensIs.y*(1.+.53*portLens.x+portLens.z*.85);vec2 e=ray*k*.0036;if(k>.04){vec3 mid=world_(p);c.r+=world_(p+e).r-mid.r;c.b+=world_(p-e).b-mid.b;c=max(c,0.);}
  float blur_=smoothstep(.72,1.12,r2)*min(1.,bent.w*.7);if(blur_>.01){vec2 s_=px*(1.+1.4*bent.w*blur_);c=mix(c,.25*(world_(p+s_*vec2(1.,.4))+world_(p-s_*vec2(1.,.4))+world_(p+s_*vec2(-.4,1.))+world_(p-s_*vec2(-.4,1.))),blur_);}
 }
 if(chest||nearLens){
  if(facesN>0){vec3 h;if(veiled(p,h)>0.)c=base=h;}
  c=over(c,gun_);base=over(base,gun_);
 }else if(facesN>0){vec3 h;if(veiled(p,h)>0.)c=base=over(h,gun_);}
 if(rain_.z>.01){ // a bead gathers the whole view upside down, bright at its foot
  vec3 in_=textureLod(sceneTex,clamp(.5-(p-.5)*.55+rain_.xy*.16,.002,.998),3.).rgb;c=mix(c,mix(c,in_,.42)*(1.+.55*sat(-rain_.y))+in_*.10,rain_.z*.75);c*=1.-.34*rain_.w*rain_.z*sat(.4+rain_.y);}
 if(field){
  vec2 delta=px*ray*r2*1.15;
  c.rb+=vec2(scene(p+delta).r,scene(p-delta).b)-base.rb;
 }
 if(wide){
  // Colour parts sideways only, and the far edges stretch a little soft.
  float off=ray.x*abs(ray.x);vec2 d=vec2(off*.0052,0.);c.r+=scene(p+d).r-base.r;c.b+=scene(p-d).b-base.b;
  float soft_=smoothstep(.30,.50,abs(ray.x));if(soft_>0.){vec2 e=vec2(px.x*2.2,0.);c=mix(c,.25*(scene(p+e)+scene(p-e))+.5*c,.75*soft_);}
 }
 // Lens glare from the mip chain: a broad veil from all light plus a
 // tighter bloom from highlights such as the sun on water and cloud rims.
 vec3 g2=textureLod(sceneTex,p,2.).rgb,g4=textureLod(sceneTex,p,4.).rgb,g6=textureLod(sceneTex,p,6.).rgb;
 vec3 bloom=max(g2-1.1,0.)*.5+max(g4-.9,0.)*.32+max(g6-.7,0.)*.22;
 vec3 veil=(g4*.4+g6*.6);
 if(!chest)c+=worldVisible*(bloom*(film||wide?.16:.1)+veil*.018);
 else{ // Light spills over a small sensor: a tight glare, a soft halo, a breath of haze.
  // Only what is too bright for it spills, so shadows and middle tones stay clean.
  float ex=exp2(meterEV.r+balance.w)*1.72,cut=mix(1.55,.80,1.-daylight());vec3 g1=textureLod(sceneTex,p,1.).rgb,g3=textureLod(sceneTex,p,3.).rgb,g5=textureLod(sceneTex,p,5.).rgb,g7=textureLod(sceneTex,p,7.).rgb;
  #define SPILL(v,t) max((v)*ex-(t),0.)
  vec3 tight=SPILL(g1,cut*1.3)*.07+SPILL(g2,cut*1.2)*.09,halo=SPILL(g3,cut)*.07+SPILL(g4,cut)*.07,haze=SPILL(g5,cut)*.04+SPILL(g6,cut)*.03;
  c+=worldVisible*min(tight+halo+haze,vec3(5.))*sensor.y/ex;
  if(lensIs.x>.01){vec3 f=vec3(0.);
   // The sun, when it is really seen: a star with uneven points, a ring, and a
   // row of discs through the middle, each the colour of its own coating.
   float ahead=dot(sun,front);
   if(ahead>.05&&sun.y>-.03){vec2 at=.5+.5*vec2(dot(sun,side)/(aspect*lens*ahead),dot(sun,up)/(lens*ahead)),A=vec2(aspect,1.),off=max(abs(at-.5)-.5,0.);float inside=1.-smoothstep(0.,.10,max(off.x,off.y));
    if(inside>0.){float seen=0.;for(int i=0;i<5;i++){vec2 o=i==0?vec2(0.):.0050*vec2(i<3?(i==1?1.:-1.):0.,i>2?(i==3?aspect:-aspect):0.);seen+=.2*smoothstep(1.15,8.,luminance(textureLod(sceneTex,clamp(at+o,.004,.996),1.).rgb)*ex);}
     seen=pow(seen,.62)*inside;if(seen>.004){vec2 d=(p-at)*A;float l=length(d),an=atan(d.y,d.x);
      float star=pow(abs(cos(an*3.+.35)),38.)*exp(-l*5.2)+.55*pow(abs(cos(an*7.+1.1)),22.)*exp(-l*9.)+.35*pow(abs(sin(an*17.+2.*sin(an*3.))),6.)*exp(-l*13.);
      f+=vec3(1.,.90,.74)*(star*.85+.30*exp(-l*7.)+.045/(l*l*60.+.08))*seen;
      f+=mix(vec3(1.,.42,.18),vec3(.25,.55,1.),smoothstep(.40,.47,l))*exp(-sq((l-.435)*34.))*.050*seen;
      vec2 c0=(at-.5)*A,q=(p-.5)*A;
      #define DISC(k,R,col,w) {float g_=length(q+c0*(k));f+=(col)*(w)*seen*(smoothstep((R),(R)*.93,g_)*(.45+.55*smoothstep((R)*.35,(R),g_)));}
      DISC(.32,.034,vec3(.95,.62,.28),0.130) DISC(.62,.075,vec3(.28,.80,.52),0.059) DISC(.95,.022,vec3(.55,.75,1.),0.169) DISC(1.28,.125,vec3(.62,.36,.90),0.039) DISC(1.70,.052,vec3(1.,.55,.26),0.078) DISC(-.45,.045,vec3(.30,.62,1.),0.065)
     }}}
   // Anything else bright enough, a torch or a flare, throws two soft ghosts across the middle.
   vec2 m=1.-p;vec3 gh=max(textureLod(sceneTex,clamp(.5+(m-.5)*.62,.002,.998),4.).rgb*ex-5.,0.)*vec3(.35,.75,1.)+max(textureLod(sceneTex,clamp(.5+(m-.5)*1.35,.002,.998),5.).rgb*ex-5.,0.)*vec3(1.,.55,.30);f+=min(gh*.012,vec3(.10));
   // A short exposure bloom around the barrel without a star or lens ghosts.
   if(spark_.z>.02){
    vec2 d=(p-spark_.xy)*vec2(aspect,1.);
    f+=vec3(1.,.61,.26)*spark_.z*.32*exp(-length(d)*15.);
   }
   c+=f*lensIs.x/ex;
  }
  // Grease, scratches and dried drops do nothing until light comes through them.
  // It stays where it is on the glass while the world moves behind it.
  if(sensor.x>.01){vec4 dirt=textureLod(dirtTex,uv+ray*0.,0.);float toSun=dot(front,sun),shine=pow(sat(toSun),5.)*smoothstep(-.02,.10,sun.y)*(1.-.80*clouds);
   vec3 lit_=max(g6*ex*.55+g7*ex*.45-.34,vec3(0.))+max(g4*ex-.95,vec3(0.))*.55+vec3(1.,.86,.66)*shine*.75;float gate=1.-exp(-luminance(lit_)*1.5);lit_*=gate;
   vec3 stain_=dirt.r*vec3(.47,.455,.42)+dirt.g*vec3(.85)+dirt.b*vec3(.55,.57,.59);c+=worldVisible*lit_*stain_*sensor.x*.42/ex;
  }
 }
 if(wide){
  // The sun draws a thin blue line across the whole frame, as long as it is
  // really seen: a trunk or a ridge in front of it cuts the line at once.
  float ahead=dot(sun,front);
  if(ahead>.05&&sun.y>-.03){
   vec2 at=.5+.5*vec2(dot(sun,side)/(aspect*lens*ahead),dot(sun,up)/(lens*ahead)),away=p-at;
   if(all(greaterThan(at,vec2(-.02)))&&all(lessThan(at,vec2(1.02)))){
    float ex=exp2(texelFetch(exposureTex,ivec2(0),0).r)*1.72,seen=0.;
    for(int i=0;i<5;i++){vec2 o=i==0?vec2(0.):.0042*vec2(i<3?(i==1?1.:-1.):0.,i>2?(i==3?aspect:-aspect):0.);seen+=.2*smoothstep(4.5,11.,luminance(textureLod(sceneTex,clamp(at+o,.001,.999),1.).rgb)*ex);}
    float line=exp(-3.1*abs(away.x))*(exp(-sq(away.y/.0028))+.16*exp(-sq(away.y/.016)));
    // Two faint ovals stand on the far side of the centre, mirrored by the glass.
    vec2 g1=(p-(1.-at)-.10*(at-.5))*vec2(aspect*1.9,1.),g3=(p-.5-.38*(at-.5))*vec2(aspect*1.9,1.);
    float ghosts=.050*smoothstep(.085,.070,length(g1))+.035*smoothstep(.046,.034,length(g3));
    c+=seen*(line*vec3(.22,.44,.86)*.58+ghosts*vec3(.20,.55,.60))/ex;
   }}
 }
 // Light scatters in the film base and comes back red round a bright edge.
 if(film&&!chest){
  // Diffusion follows only bright boundaries, using the existing mips.
  float shoulder=luminance(max(g2-c,0.))+.42*luminance(max(g4-c,0.));
  c+=worldVisible*vec3(.056,.024,.013)*min(shoulder,1.35)*smoothstep(.28,1.5,luminance(g2));
 }
 if(fuji)c+=worldVisible*vec3(1.,.36,.12)*luminance(max(g4-1.4,0.))*.045;

 float stops=meterEV.r+compensation+(chest?balance.w:0.);
 float cave=sat(meterEV.a-1.);
 if(cave>0.){
  // Range-weighted pyramid in log luminance. Ignore broad levels that
  // span the bright opening, preserving detail on its dark silhouette.
  float ev=log2(max(luminance(base),.00004));
  vec3 grid=log2(max(vec3(luminance(g2),luminance(g4),luminance(g6)),vec3(.00004)));
  vec3 diff=grid-ev;
  vec3 w=vec3(.28,.44,.28)*exp2(-.28*diff*diff);
  float localEV=ev+dot(w,diff)/(.20+dot(w,vec3(1.)));
  float key=localEV+meterEV.r;
  float lift=.80*(1.-smoothstep(-6.,-3.6,key))*smoothstep(-14.,-9.,ev);
  float hold=.64*max(key+1.75,0.);
  stops+=cave*(lift-hold);
 }
 float gain=exp2(stops+(chest?mix(.80,.27,daylight()):0.))*(film?1.046:1.)*1.72; // a chest camera meters for the ground in front of it and lets the sky go
 float falloff=chest?.16*lensIs.z:field?.395:film?.266:wide?.34:fuji?.25:.2;
 c*=gain*(1.-falloff*r2*(.64+.36*r2));
 // Roll high radiance down by a common factor to retain stone colour.
 float peak=max(c.r,max(c.g,c.b));
 if(cave>0.&&peak>1.){
  float shoulder=1.+2.25*log2(1.+(peak-1.)*.308);
  c*=mix(1.,shoulder/peak,cave);
 }
 // A softer shoulder at the top of the response keeps overcast
 // skies from clipping while leaving the centre of the exposure alone.
 if(chest){
  float head=max(c.r,max(c.g,c.b)),over_=max(head-1.25,0.);
  c*=1.-(over_/max(head,.01))*(1.-inversesqrt(1.+.34*over_));
 }
 c=aces(clamp(c,0.,64.));
 c=pow(clamp(c,0.,1.),vec3(.454545));
 float l=luminance(c);
 vec3 gray=vec3(l);
 float shadows=1.-smoothstep(.08,.49,l);
 float highlights=smoothstep(.43,.96,l);
 if(grade==1.){
  c=mix(gray,c,.75)*vec3(.938,.998,1.023)+vec3(.013,.029,.042)*shadows;
 }else if(grade==2.){
  c=vec3(.036,.026,.021)+pow(c,vec3(.958,1.,1.046))*vec3(1.016,.942,.859);
 }else if(grade==3.){
  c=vec3(.022+.953*mix(l,smoothstep(.02,.985,l),.48));
 }else if(grade==4.){
  c=mix(gray,c,1.2)*1.03-.012;
 }else if(field){
  c=mix(gray,c,.863);
  c+=vec3(-.008,.006,.013)*shadows+vec3(.012,.009,-.014)*highlights;
  c+=.037*(l-.44);
 }else if(film){
  // Print response. Preserve skin and midtone separation, ease the
  // brightest colours toward paper white and hold detail in the toe.
  c=mix(gray,c,.972-.20*highlights-.078*shadows);
  c+=vec3(.005,.014,.023)*shadows+vec3(.023,.009,-.014)*highlights;
  c+=.105*(l-.42)*(1.-shadows*.87)*(1.-.87*highlights);
  c+=.012*shadows*shadows-.026*highlights*highlights;
 }else if(fuji){
  // Reversal film as a good camera imitates it: a firm middle with a soft toe
  // and shoulder, foliage pulled to olive, skies to a quiet cyan, reds deep.
  vec3 t=c*c*(3.-2.*c);c=mix(c,t,.34);
  float mx_=max(c.r,max(c.g,c.b)),mn_=min(c.r,min(c.g,c.b)),chroma=mx_-mn_;
  float green=sat((c.g-max(c.r,c.b))/max(chroma,.02))*smoothstep(.01,.12,chroma),blue=sat((c.b-max(c.r,c.g))/max(chroma,.02))*smoothstep(.01,.12,chroma),red=sat((c.r-max(c.g,c.b))/max(chroma,.02))*smoothstep(.02,.16,chroma);
  c+=green*chroma*vec3(.30,-.10,-.06)+blue*chroma*vec3(-.05,.13,-.20)+red*chroma*vec3(-.04,-.03,-.02);
  l=luminance(c);c=mix(vec3(l),c,.90-.12*blue);
  c+=vec3(-.006,.006,.008)*shadows+vec3(.018,.009,-.012)*highlights;
  c=.018+c*.968; // black is ink on paper, never nothing
 }else if(wide){
  c=mix(gray,c,.94);
  c+=vec3(-.012,.010,.022)*shadows+vec3(.022,.007,-.020)*highlights;
  c+=.085*(l-.42)*(1.-shadows*.55);c*=frame;
 }else{
  // Keep daylight chroma in the midtones, ease it off at the shoulder.
  // Protect pale foliage and stone against a yellow cast under low sun.
  float straw=smoothstep(.08,.39,min(c.r,c.g)-c.b)*daylight();
  c=mix(gray,c,1.-.10*highlights-.19*straw);
  c+=vec3(-.014,.002,.012)*straw;
  c+=vec3(-.004,.002,.009)*shadows+vec3(.008,.004,-.008)*highlights;
 }
 if(chest){ // a good sensor and an honest developer: deep blacks, clean whites, colour as it was
  c*=balance.rgb;l=luminance(c);
  // The second S curve was crushing the infected into silhouettes and
  // whitening the sky. Keep a gentler toe and neutralise yellow-green spill.
  float leaf_=max(0.,c.g-max(c.r,c.b));
  c+=vec3(.11,-.115,.14)*leaf_;
  c=mix(vec3(l),c,1.025*sensor.w);
  c=mix(c,c*c*(3.-2.*c),.18);
  c+=vec3(.004,.008,.011)*(1.-smoothstep(.06,.39,l));
  c=clamp(.40+(c-.40)*sensor.z,0.,1.);
  // The barrel of the lens, seen only in the far corners.
  c*=1.-min(.26,.17*lensIs.z)*smoothstep(.28,1.02,r2);
 }
 if(comic>.5){l=luminance(c);c=clamp(mix(vec3(l),c,1.10),0.,1.);c=mix(c,c*c*(3.-2.*c),.18);
  if(armOn>.5){float a0=textureLod(armTex,p,0.).a;vec2 o=px*1.7;float ax=.25*(textureLod(armTex,p+vec2(o.x,0.),0.).a+textureLod(armTex,p-vec2(o.x,0.),0.).a+textureLod(armTex,p+vec2(0.,o.y),0.).a+textureLod(armTex,p-vec2(0.,o.y),0.).a);c=mix(c,vec3(.030,.026,.042),smoothstep(.12,.45,abs(ax-a0))*step(.02,max(a0,ax))*.94);}
 }
 if(gore_.z>.01){ // blood on it: thin at the edge and red, nearly black where it stands thick
  float thick=smoothstep(.30,1.,gore_.z);vec3 stain_=c*vec3(.62,.030,.022);vec3 deep=mix(vec3(.30,.010,.007),vec3(.085,.003,.003),thick);
  float lit_=luminance(textureLod(sceneTex,clamp(uv+gore_.xy*.05,.002,.998),4.).rgb)*exp2(meterEV.r);deep*=.45+1.1*sat(lit_*1.6);
  c=mix(c,mix(stain_,deep,.20+.62*thick),sat(gore_.z*1.05)*.90);c+=vec3(.55,.42,.40)*smoothstep(.34,.12,length(gore_.xy-vec2(-.32,.38)))*gore_.z*.30*sat(lit_*1.5);
 }
 if(hurt.x+hurt.y+hurt.z>.001){float e=length(ray*vec2(1.25,1.05)),edge=smoothstep(.46,1.02,e+.16*hurt.x+.10*hurt.y);float g_=luminance(c);c=mix(c,vec3(g_),.50*hurt.x);c=mix(c,c*vec3(.42,.05,.04)+vec3(.03,0.,0.),edge*sat(.85*hurt.x+.5*hurt.y));c*=1.-.93*hurt.z*hurt.z;}
 // Blood in the eyes. The whole view goes red with the blow. What lands on the
 // lens gathers at the rim on the side it came from: wet, dark where it is
 // thick, far too close to be sharp, and it slides and thins as it goes.
 if(max(rake[0].z,max(rake[1].z,rake[2].z))>.002){
 vec2 edgeDistance=abs(ray)*2.;
 // Keep overlapping damage film peripheral.
 float border=1.24*(pow(max(edgeDistance.x,edgeDistance.y*.94),1.6)-1.018);
 for(int i=0;i<3;i++){vec4 r=rake[i];if(r.z<=.002)continue;
  float seed=floor(r.w),deep=fract(r.w),age=1.-r.z,sx=r.x>.5?1.:-1.;if(deep<.01)deep=1.;vec2 a_=uv*vec2(aspect,1.)+vec2(0.,.045*age);
  // Each noise field lies in [0,1]. Even their combined maximum
  // (+.68) cannot make film visible below -.30. Skip untouched tiles.
  float pool=border+.30*(sx*ray.x-.12)+.12*deep-.30*age-.10*float(i);
  if(pool<-.981)continue;
  float keep=smoothstep(0.,.8,r.z);vec2 w=a_+.16*vec2(soak(a_*2.3+seed*3.1),soak(a_*2.3+seed*3.1+17.))-.08;
  // Remaining noise can add at most .32, then .10.
  pool+=.72*(soak(w*3.1+seed)-.50);
  if(pool<-.621)continue;
  pool+=.44*(soak(w*7.3+seed*1.7)-.50);
  if(pool<-.401)continue;
  pool+=.20*(soak(w*17.+seed*2.3)-.50);
  float film=smoothstep(-.30,.12,pool)*keep,body=smoothstep(.0,.13,pool)*keep,thick=smoothstep(.05,.45,pool);
  c=mix(c,c*vec3(.86,.36,.32),film*.27);
  vec3 gore=mix(vec3(.225,.011,.008),vec3(.050,.0025,.0025),thick)+vec3(.10,.045,.04)*smoothstep(.0,.05,pool)*(1.-smoothstep(.05,.14,pool))*.6;
  c=mix(c,gore,body*mix(.31,.72,thick));
 }
 }
 {float blow=0.;for(int i=0;i<3;i++)blow=max(blow,smoothstep(.86,1.,rake[i].z)*(.6+.4*fract(rake[i].w)));c=mix(c,vec3(dot(c,vec3(.36,.52,.12)))*vec3(1.05,.13,.10)+vec3(.05,0.,0.),blow*.21);}
 if(dream.x>.001){ // colour drains, and what is left gathers as red at the rim
  float e=length(ray*vec2(1.15,1.05)),g_=luminance(c),beat=.5+.5*sin(dream.w*2.1);vec3 cold=vec3(g_)*vec3(.60,.62,.70);
  vec3 seen=mix(cold,vec3(g_*.85+.03,g_*.12,g_*.10),smoothstep(.36,.86,e)*(.62+.16*beat))*mix(1.05,.34,smoothstep(.12,.86,e));
  c=mix(c,seen,dream.x);
 }
 if(dream.y>.01)c*=1.-.45*dream.y*smoothstep(.30,.85,length(ray*vec2(1.2,1.1)));
 if(archive.x>.001){
  float tick_=floor(archive.w*24.),lum=dot(c,vec3(.25,.67,.08));
  vec2 cell=floor(gl_FragCoord.xy*.72);
  float grain_=rnd(cell+vec2(tick_*9.,tick_*53.))-.5;
  float scan_=rnd(vec2(cell.y,tick_))-.5;
  float mono=(lum-.40)*1.14+.395;
  mono=mono*(1.-.52*r2*r2)+.012+archive.y*(grain_*.14+scan_*.045);
  c=mix(c,vec3(mono),archive.x);
 }
 // Clear glass also gets the gentle edge falloff of the mounted lens.
 if(!chest&&portLens.x>.5)c*=1.-.12*smoothstep(.28,1.02,r2);
 color=vec4(clamp(c,0.,1.),1.);
}
