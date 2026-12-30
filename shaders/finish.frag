// Develop the HDR frame at render resolution. Display sharpening and
// sensor grain follow in present.frag at the window's own resolution.
uniform sampler2D exposureTex,resolvedTex;
uniform vec3 prevFront,prevSide,prevUp;
uniform float shutter,compensation;uniform vec4 hurt; // x: how badly, y: a fresh blow, z: going under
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
vec3 scene(vec2 p){vec3 c=clamp(textureLod(resolvedTex,p,0.).rgb,0.,64.);if(armOn>.5){vec4 a=textureLod(armTex,p,0.);c=c*(1.-a.a)+min(a.rgb,vec3(64.));}return c;}
void main(){
 bool field=grade==5.;
 bool film=grade==6.,fuji=grade==8.,wide=grade==9.;
 vec2 px=vec2(pixelX,pixelY);
 vec2 ray=uv-.5;
 vec2 plane=ray*vec2(aspect,1.);
 float r2=4.*dot(plane,plane)/(1.+aspect*aspect);
 // The anamorphic frame is 2.39 to 1. What lies outside it is never lit.
 float frame=wide?smoothstep(.0,1.5,(.5*aspect/2.39-abs(ray.y))/pixelY):1.;if(frame<=0.){color=vec4(0.,0.,0.,1.);return;}
 // Its cylinder bends upright lines towards the sides and leaves the middle.
 vec2 p=field?.5+ray*(.929+.07*r2):wide?.5+ray*vec2(.952+.19*ray.x*ray.x,.966+.10*ray.x*ray.x):uv;
 vec3 base=scene(p);
 // Camera motion blur. Re-project this pixel's view ray through last
 // frame's camera. Rotation alone needs no depth and moves everything.
 vec2 ndc=p*2.-1.;
 vec3 dir=front+lens*(side*ndc.x*aspect+up*ndc.y);
 float zf=dot(dir,prevFront);
 vec2 then=vec2(dot(dir,prevSide)/(aspect*lens),dot(dir,prevUp)/lens)/max(zf,.01);
 vec2 vel=(ndc-then)*.5*shutter;
 float span=length(vel/px);
 vec3 c=base;
 if(span>.75&&zf>.5){
  vel*=min(1.,34.*pixelX/max(length(vel),1e-6));
  vec3 sum=base;
  for(int i=1;i<=6;i++){float o=float(i)/12.;sum+=scene(p+vel*o)+scene(p-vel*o);}
  c=sum/13.;
 }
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
 c+=bloom*(film||wide?.16:.1)+veil*.018;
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
 float gain=exp2(stops)*(film?1.046:1.)*1.72;
 float falloff=field?.395:film?.266:wide?.34:fuji?.25:.2;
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
 if(hurt.x+hurt.y+hurt.z>.001){float e=length(ray*vec2(1.25,1.05)),edge=smoothstep(.34,.86,e+.22*hurt.x+.10*hurt.y);float g_=luminance(c);c=mix(c,vec3(g_),.55*hurt.x);c=mix(c,c*vec3(.62,.10,.08)+vec3(.05,0.,0.)*edge,edge*sat(.85*hurt.x+.5*hurt.y));c*=1.-.93*hurt.z*hurt.z;}
 color=vec4(clamp(c,0.,1.),1.);
}
