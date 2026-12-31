// Develop the HDR frame at render resolution. Display sharpening and
// sensor grain follow in present.frag at the window's own resolution.
uniform sampler2D exposureTex,resolvedTex;
uniform vec3 prevFront,prevSide,prevUp;
uniform float shutter,compensation;uniform vec4 rake[3];
uniform vec4 dream; // x: the island is showing something, y: out of breath, z: running, w: seconds
uniform vec4 body;  // the camera on the chest. x: roll, y z: how far it has shifted, w: worn at all
uniform vec4 lensIs;  // x: how strongly it bends, y: colour fringes, z: dark corners, w: how far the body leans in
uniform vec4 sensor;  // x: dirt on the glass, y: how far light bleeds, z: how little range it has, w: grading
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
vec3 over(vec3 c,vec2 p){if(armOn>.5){vec4 a=textureLod(armTex,p,0.);c=c*(1.-a.a)+min(a.rgb,vec3(64.));}return c;}
vec3 scene(vec2 p){return over(world_(p),p);}
// The gun as a lens this close sees it: the stock and the hands too near to be
// sharp, the sight clear when an eye is behind it, all of it smeared by its own speed.
vec4 armNear(vec2 p){
 if(armOn<.5)return vec4(0.);vec2 q=(p-.5)*vec2(aspect,1.);
 float soft=mix(smoothstep(.40,.0,p.y),smoothstep(.13,.40,length(q)),armMove.z)*.0042;vec2 v=armMove.xy;if(soft<.0004&&dot(v,v)<1e-7)return textureLod(armTex,p,0.);
 float j_=rnd(gl_FragCoord.xy+fract(time*7.3)*61.);vec4 sum=vec4(0.);for(int i=0;i<8;i++){float a=float(i)*2.39996,r=sqrt((float(i)+.5)/8.);sum+=textureLod(armTex,p+vec2(cos(a)/aspect,sin(a))*soft*r+v*((float(i)+j_)/8.-.5),0.);}return sum*.125;
}
float soak(vec2 p){vec2 i=floor(p),f=p-i;f=f*f*f*(f*(f*6.-15.)+10.);return mix(mix(rnd(i),rnd(i+vec2(1.,0.)),f.x),mix(rnd(i+vec2(0.,1.)),rnd(i+1.),f.x),f.y);}
// Drops standing on the glass, far too near to be sharp. Each cell of a few loose
// grids holds one or none, and the fuller the glass the more of them are there,
// so drying takes them away one at a time and never moves the rest.
// xy: which way the drop bends the view, z: how much of one is here, w: its rim.
vec4 beads(vec2 a,float much,float seed,float slide,float t){
 vec4 r=vec4(0.);
 for(int k=0;k<3;k++){float n=k==0?2.7:k==1?6.1:13.;vec2 q=a*n+vec2(seed*7.3+float(k)*11.7,seed*3.1+float(k)*5.3);
  // no rows and no columns: every cell is pushed about by a slow field first
  q+=vec2(soak(q*.37+seed),soak(q*.37+seed+9.))*1.1;float col=floor(q.x);q.y+=slide*(k==2?0.:1.)*t*(.03+.16*rnd(vec2(col,seed+3.)))*n*.12;vec2 c=floor(q),f=q-c-.5;
  // they come in bursts, thick on one side of the glass and few on the other
  float crowd=smoothstep(.30,.78,soak(a*1.7+seed*2.3+float(k)*4.)),id=rnd(c+seed*1.37),share_=much*(k==2?.62:k==1?.34:.17)*(.22+1.35*crowd),here=smoothstep(id-.02,id+.05,share_)*step(id,share_+.02);if(here<=0.)continue;
  float s1=rnd(c+53.9);vec2 o=(vec2(rnd(c+17.1),rnd(c+31.7))-.5)*.20;float R=(.050+.165*s1*s1*s1)*mix(.6,1.,here),tall=1.+.55*step(.70,rnd(c+71.3))*(k==2?.0:1.);
  vec2 d=f-o;d.y/=d.y>0.?tall:1.;float an=atan(d.y,d.x);d*=1.+.08*sin(an*2.+id*40.)+.05*sin(an*3.-id*77.);float l=length(d)/R,in_=1.-smoothstep(k==2?.45:.34,1.22,l);
  if(in_>r.z)r=vec4(d/R*(1.-l*.25),in_*here,smoothstep(.45,.92,l)*in_);
 }
 return r;
}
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
 if(chest){ // a small wide lens: the middle comes forward and the edges bend away
  float cr=cos(body.x),sr=sin(body.x);vec2 q=mat2(cr,sr,-sr,cr)*plane+body.yz;float d2=4.*dot(q,q)/(1.+aspect*aspect);
  q.x+=ray.y*jelly.x+.0030*jelly.y*sin(uv.y*31.+glass.w*140.);
  float k_=lensIs.x;q*=1.-lensIs.w;p=.5+q*(1.-.385*k_+.255*k_*d2+.095*k_*d2*d2)/vec2(aspect,1.);p=clamp(p,.0015,.9985);
 }
 vec4 rain_=vec4(0.),gore_=vec4(0.);vec2 on_=ray*vec2(aspect,1.);
 if(glass.y>.01){rain_=beads(on_,glass.y,5.,1.,glass.w);p=clamp(p-rain_.xy*rain_.z*vec2(.050/aspect,.050),.0015,.9985);}
 if(glass.x>.01){gore_=beads(on_*1.08+.31,glass.x,glass.z,.35,glass.w);p=clamp(p-gore_.xy*gore_.z*vec2(.020/aspect,.020),.0015,.9985);}
 if(dream.x>.001){ // the world breathes and will not hold its shape
  vec2 q=ray*vec2(aspect,1.);float t=dream.w,w=dream.x*dream.x;
  p+=w*vec2(sin(q.y*5.+t*.9)+.6*sin(q.y*11.-t*1.3+q.x*4.),cos(q.x*4.+t*.7)+.5*sin(q.x*9.+t*1.1))*.0062;p=mix(p,.5+ray*(.965+.012*sin(t*.8)),w);p=clamp(p,.002,.998);
 }
 vec3 base=scene(p);vec4 gun_=vec4(0.);if(chest)gun_=armNear(p); // laid over at the end, once
 if(chest)base=world_(p);
 // Camera motion blur. Re-project this pixel's view ray through last
 // frame's camera. Rotation alone needs no depth and moves everything.
 vec2 ndc=p*2.-1.;
 vec3 dir=front+lens*(side*ndc.x*aspect+up*ndc.y);
 float zf=dot(dir,prevFront);
 vec2 then=vec2(dot(dir,prevSide)/(aspect*lens),dot(dir,prevUp)/lens)/max(zf,.01);
 vec2 vel=(ndc-then)*.5*shutter;
 // Running throws the edges of the view outward; the middle stays readable.
 vel+=ray*dot(ray,ray)*.035*dream.z;if(chest)vel*=.70+.95*r2; // what is at the rim crosses more of the glass
 float span=length(vel/px);
 vec3 c=base;
 if(span>.75&&zf>.5){
  vel*=min(1.,34.*pixelX/max(length(vel),1e-6));
  // Only the world smears. The gun moves with the head and stays sharp.
  vec3 sum=world_(p);
  for(int i=1;i<=6;i++){float o=float(i)/12.;sum+=world_(p+vel*o)+world_(p-vel*o);}
  c=chest?sum/13.:over(sum/13.,p);
 }
 {float soft=max(dream.x*.95,dream.y*(.35+.65*smoothstep(.05,.45,dot(ray,ray)*2.2)));
  if(soft>.01){ // two pictures that do not quite meet, and focus lost towards the edge
   float t=dream.w,R=mix(.0035,.017,dream.x)*soft;vec3 sum=c;float n=1.;
   for(int i=0;i<12;i++){float a=float(i)*2.39996,r=sqrt(float(i)+.6)/3.5;sum+=scene(p+vec2(cos(a),sin(a)*aspect)*R*r);n++;}
   vec2 twin=vec2(.011*sin(t*.63)+.006,.007*cos(t*.51))*dream.x+vec2(.0045*sin(t*4.1),0.)*dream.y;
   c=mix(c,sum/n,soft);c=mix(c,scene(p+twin),.38*soft);
  }}
 if(chest){ // cheap glass: colours part towards the rim, red and yellow outwards, blue and cyan in
  float k=r2*(.25+.75*r2)*lensIs.y;vec2 e=ray*k*.0074;if(k>.02){vec3 o2=world_(p+e),o1=world_(p+e*.45),i1=world_(p-e*.45),i2=world_(p-e);c.r+=.5*(o2.r+o1.r)-base.r;c.g+=.25*(o1.g+i1.g)-.5*base.g;c.b+=.5*(i1.b+i2.b)-base.b;c=max(c,0.);}
  float blur_=smoothstep(.50,1.05,r2);if(blur_>0.){vec2 s_=px*(1.6+2.6*blur_);c=mix(c,.25*(world_(p+s_*vec2(1.,.4))+world_(p-s_*vec2(1.,.4))+world_(p+s_*vec2(-.4,1.))+world_(p-s_*vec2(-.4,1.))),.78*blur_);}
  c=c*(1.-gun_.a)+min(gun_.rgb,vec3(64.));base=base*(1.-gun_.a)+min(gun_.rgb,vec3(64.));
 }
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
 if(!chest)c+=bloom*(film||wide?.16:.1)+veil*.018;
 else{ // Light spills over a small sensor: a tight glare, a soft halo, a breath of haze.
  // Only what is too bright for it spills, so shadows and middle tones stay clean.
  float ex=exp2(texelFetch(exposureTex,ivec2(0),0).r+.42*sensor.z)*1.72,cut=mix(.95,.55,1.-daylight());vec3 g1=textureLod(sceneTex,p,1.).rgb,g3=textureLod(sceneTex,p,3.).rgb,g5=textureLod(sceneTex,p,5.).rgb,g7=textureLod(sceneTex,p,7.).rgb;
  #define SPILL(v,t) max((v)*ex-(t),0.)
  vec3 tight=SPILL(g1,cut*1.25)*.10+SPILL(g2,cut*1.15)*.13,halo=SPILL(g3,cut)*.13+SPILL(g4,cut*.92)*.13,haze=SPILL(g5,cut*.80)*.10+SPILL(g6,cut*.70)*.09+SPILL(g7,cut*.62)*.07;
  c+=min(tight+halo+haze,vec3(6.))*sensor.y/ex;
  // Grease, scratches and dried drops do nothing until light comes through them.
  // It stays where it is on the glass while the world moves behind it.
  if(sensor.x>.01){vec4 dirt=textureLod(dirtTex,uv+ray*0.,0.);float toSun=dot(front,sun),shine=pow(sat(toSun),5.)*smoothstep(-.02,.10,sun.y)*(1.-.80*clouds);
   vec3 lit_=max(g6*ex*.55+g7*ex*.45-.34,vec3(0.))+max(g4*ex-.95,vec3(0.))*.55+vec3(1.,.86,.66)*shine*.75;float gate=1.-exp(-luminance(lit_)*1.5);lit_*=gate;
   vec3 stain_=dirt.r*vec3(.47,.455,.42)+dirt.g*vec3(.85)+dirt.b*vec3(.55,.57,.59);c+=lit_*stain_*sensor.x/ex;c*=1.-sensor.x*(.055*dirt.r+.10*dirt.g+.05*dirt.b);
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
 if(fuji)c+=vec3(1.,.36,.12)*luminance(max(g4-1.4,0.))*.045;
 vec4 meterEV=texelFetch(exposureTex,ivec2(0),0);
 float stops=meterEV.r+compensation;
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
 float gain=exp2(stops+(chest?mix(1.15,.42*sensor.z,daylight()):0.))*(film?1.046:1.)*1.72; // a chest camera meters for the ground in front of it and lets the sky go
 float falloff=chest?.42:field?.395:film?.266:wide?.34:fuji?.25:.2;
 c*=gain*(1.-falloff*r2*(.64+.36*r2));
 // Roll high radiance down by a common factor to retain stone colour.
 float peak=max(c.r,max(c.g,c.b));
 if(cave>0.&&peak>1.){
  float shoulder=1.+2.25*log2(1.+(peak-1.)*.308);
  c*=mix(1.,shoulder/peak,cave);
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
  c=mix(gray,c,.928);
  c+=vec3(.008,.025,.033)*shadows+vec3(.024,.008,-.024)*highlights;
  c+=.071*(l-.44)*(1.-shadows*.64);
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
  // Natural. A touch less chroma than ACES gives, cool shadows, warm
  // highlights, as daylight photographs record them.
  c=mix(gray,c,.92);
  c+=vec3(-.004,.002,.009)*shadows+vec3(.008,.004,-.008)*highlights;
 }
 if(chest){ // a cheap sensor: thin colour, a green cast in the dark, light that clips
  // As a cheap camera records it, ungraded: thin colour, tired greens, cold
  // shadows, and a white balance that follows the weather and never quite arrives.
  float T=min(1.5,sensor.w);l=luminance(c);vec3 w_=c;w_=mix(vec3(l),w_,mix(.52,.80,smoothstep(.05,.45,l)));
  float gx=sat((w_.g-max(w_.r,w_.b))*5.);w_=mix(w_,l*vec3(1.05,1.,.82),.42*gx);float vx_=sat((min(w_.r,w_.b)-w_.g)*3.);w_=mix(w_,vec3(l)*vec3(1.04,.97,1.03),.34*vx_);
  w_*=mix(mix(vec3(1.040,1.,.935),vec3(.962,.998,1.040),clouds),vec3(.96,1.,1.05),1.-daylight());
  w_=mix(w_,w_*w_*(3.-2.*w_),mix(.14,.58,daylight()));w_=(w_-mix(-.012,.026,daylight()))*1.09;w_+=vec3(-.006,.001,.013)*(1.-smoothstep(.02,.40,l))+vec3(.010,.005,-.009)*smoothstep(.50,.90,l);
  w_=mix(w_,vec3(1.,.996,.985),smoothstep(.76,.98,l)*.82);c=mix(c,w_,T);
  // The barrel of the lens itself, not quite centred, brown where light grazes it.
  float an=atan(ray.y,ray.x),rr=sqrt(r2)+.028*sin(an*2.+.7)+.017*sin(an*3.-1.2),R3=min(1.4,lensIs.z);
  c=mix(c,c*vec3(.66,.50,.38),smoothstep(.76,1.,rr)*.62*R3);c*=1.-min(1.,.97*R3)*smoothstep(.865,1.075,rr);c*=1.-.16*R3*r2;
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
 for(int i=0;i<3;i++){vec4 r=rake[i];if(r.z<=.002)continue;
  float seed=floor(r.w),deep=fract(r.w),age=1.-r.z,sx=r.x>.5?1.:-1.;if(deep<.01)deep=1.;vec2 a_=uv*vec2(aspect,1.)+vec2(0.,.045*age);
  float keep=smoothstep(0.,.8,r.z);vec2 w=a_+.16*vec2(soak(a_*2.3+seed*3.1),soak(a_*2.3+seed*3.1+17.))-.08;
  float big=soak(w*3.1+seed),mid=soak(w*7.3+seed*1.7),bead=soak(w*17.+seed*2.3);
  vec2 e=abs(ray)*2.;float rim=pow(max(e.x,e.y*.94),1.6),from_=.5+sx*ray.x;
  float pool=1.10*(rim-.97)+.72*(big-.50)+.44*(mid-.5)+.20*(bead-.5)+.30*(from_-.62)+.12*deep-.30*age-.10*float(i);
  float film=smoothstep(-.30,.12,pool)*keep,body=smoothstep(.0,.13,pool)*keep,thick=smoothstep(.05,.45,pool);
  c=mix(c,c*vec3(.86,.36,.32),film*.42);
  vec3 gore=mix(vec3(.225,.011,.008),vec3(.050,.0025,.0025),thick)+vec3(.10,.045,.04)*smoothstep(.0,.05,pool)*(1.-smoothstep(.05,.14,pool))*.6;
  c=mix(c,gore,body*mix(.45,.86,thick));
 }
 {float blow=0.;for(int i=0;i<3;i++)blow=max(blow,smoothstep(.86,1.,rake[i].z)*(.6+.4*fract(rake[i].w)));c=mix(c,vec3(dot(c,vec3(.36,.52,.12)))*vec3(1.05,.13,.10)+vec3(.05,0.,0.),blow*.36);}
 if(dream.x>.001){ // colour drains, and what is left gathers as red at the rim
  float e=length(ray*vec2(1.15,1.05)),g_=luminance(c),beat=.5+.5*sin(dream.w*2.1);vec3 cold=vec3(g_)*vec3(.60,.62,.70);
  vec3 seen=mix(cold,vec3(g_*.85+.03,g_*.12,g_*.10),smoothstep(.36,.86,e)*(.62+.16*beat))*mix(1.05,.34,smoothstep(.12,.86,e));
  c=mix(c,seen,dream.x);
 }
 if(dream.y>.01)c*=1.-.45*dream.y*smoothstep(.30,.85,length(ray*vec2(1.2,1.1)));
 color=vec4(clamp(c,0.,1.),1.);
}
