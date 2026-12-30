// Every interface element is an analytic shape, so edges stay clean at any
// size. Kinds: 0 glyph, 1 box, 2 shadow, 3 glass, 4 line, 5 disc, 6 heading
// cone, 7 map engraving, 8 triangle, 9 soft-focus backdrop, 10 map sheet. Add 16 to clip to the map.
in vec2 at;in vec2 uv;
flat in vec4 b,d,tint,tint2,f;
out vec4 color;
uniform vec4 panel;   // width and height in units, pixels per unit, map metres per unit
uniform vec4 sheet;   // map rectangle in units
uniform sampler2D veilTex,chartTex;
float boxField(vec2 p,vec2 half_,float r){vec2 q=abs(p)-half_+r;return length(max(q,0.))+min(max(q.x,q.y),0.)-r;}
float cover(float dist){return clamp(.5-dist*panel.z,0.,1.);}
vec2 spin(vec2 p,float a){float c=cos(a),s=sin(a);return vec2(c*p.x-s*p.y,s*p.x+c*p.y);}
// Cubic B-spline of the height samples. Contours drawn from a plain
// bilinear surface show a corner on every 4 m cell.
float spline(vec2 p){
 vec2 g=p*2049.-.5,i=floor(g),t=g-i,t2=t*t,t3=t2*t;
 vec2 w0=(1.-t)*(1.-t)*(1.-t)/6.,w1=(4.-6.*t2+3.*t3)/6.,w3=t3/6.,w2=1.-w0-w1-w3;
 vec2 s0=w0+w1,s1=w2+w3,p0=(i-.5+w1/s0)/2049.,p1=(i+1.5+w3/s1)/2049.;
 return s0.y*(s0.x*textureLod(elev,p0,0.).r+s1.x*textureLod(elev,vec2(p1.x,p0.y),0.).r)
       +s1.y*(s0.x*textureLod(elev,vec2(p0.x,p1.y),0.).r+s1.x*textureLod(elev,p1,0.).r);
}
// Ink line where a field crosses zero, given its change per pixel.
float stroke(float v,float slope,float px){return clamp(px*.5+.5-abs(v)/max(slope,1e-5),0.,1.);}
vec3 chart(vec2 p){
 float mpu=panel.w,mpp=mpu/panel.z;
 // A slightly unsteady hand.
 vec2 wobble=(textureLod(grain,p*8196./(mpu*61.),0.).rg-vec2(.597,.398))*mpu*1.5/8196.;
 vec2 q=p+wobble;
 float e=max(4.,mpp*1.2)/8196.;
 float y=spline(q),yx=spline(q+vec2(e,0.)),yy=spline(q+vec2(0.,e));
 vec2 g=vec2(yx-y,yy-y)/(e*8196.);
 float slope=length(g),perPx=max(slope*mpp,1e-4);
 vec2 world=(q-.5)*8196.;
 float h=y-wetLevel(world);
 vec4 life=textureLod(biomes,q,max(0.,log2(mpp/4.)));
 vec4 fibre=textureLod(grain,at/173.,0.);
 float wash=textureLod(grain,at/311.+.37,0.).r-.597;
 vec3 paper=vec3(.957,.940,.884)*(1.+.045*(fibre.b-.5)+.10*wash);
 vec3 sepia=vec3(.30,.235,.18);
 vec3 c;
 if(h<0.){
  float deep=smoothstep(0.,-78.,h);
  c=mix(vec3(.735,.835,.812),vec3(.395,.560,.596),deep)*(1.+.13*wash+.03*(fibre.b-.5));
  // Water lining: engraved lines that echo the shore and fade offshore.
  float lines=0.;
  for(int k=0;k<4;k++){float z=k==0?-3.5:k==1?-10.:k==2?-20.:-34.;lines=max(lines,stroke(h-z,perPx,.8)*(.42-.09*float(k))*smoothstep(12.,2.,perPx));}
  c=mix(c,vec3(.17,.34,.38),lines);
 }else{
  vec3 low=vec3(.765,.790,.585),mid=vec3(.880,.842,.665),high=vec3(.958,.950,.915);
  c=mix(mix(low,mid,smoothstep(45.,250.,y)),high,smoothstep(230.,620.,y));
  c=mix(c,vec3(.510,.615,.410),.86*life.g*smoothstep(360.,200.,y));
  c*=paper/vec3(.957,.940,.884);
  // Two lamps, compressed so steep walls keep their drawing.
  vec2 n=g/sqrt(1.+slope*slope*1.4);
  float lamp=dot(n,normalize(vec2(.8,.62)))*.8+dot(n,normalize(vec2(-.25,.97)))*.25;
  c=mix(c,c*vec3(.50,.47,.53),clamp(-lamp*1.02,0.,.82));
  c=mix(c,vec3(1.,.992,.952),clamp(lamp*.62,0.,.55));
  c=mix(c,vec3(.86,.80,.62),.5*smoothstep(7.,0.,h));
  float gap=mpu>5.5?100.:mpu>2.2?50.:20.;
  float coarse=y/(gap*5.),each=y/gap;
  float thin=stroke((fract(each+.5)-.5)*gap,perPx,.62)*smoothstep(3.,8.,gap/perPx);
  float bold=stroke((fract(coarse+.5)-.5)*gap*5.,perPx,1.05)*smoothstep(1.5,5.,gap/perPx);
  c=mix(c,sepia,max(thin*.26,bold*.46)*(.72+.5*fibre.r));
  // Little inked conifers where the real forest grows. Each stays inside
  // its own cell of a world-anchored, jittered grid.
  float cell=exp2(floor(log2(mpu*6.6)+.5));
  vec2 id=floor(world/cell),cellAt=world/cell-id;
  float r1=rnd(id+3.7),r2=rnd(id+91.3);
  vec2 root=vec2(.5+(r1-.5)*.34,.80+(r2-.5)*.14);
  float wood=textureLod(biomes,((id+.5)*cell)/8196.+.5,max(0.,log2(cell/8.))).g;
  if(wood>.10+.55*rnd(id+17.1)&&y<330.){
   vec2 t=cellAt-root;float rise=-t.y/.60,wide=.245*(1.-rise)*(rise>0.&&rise<1.?1.:0.);
   float px=mpp/cell;
   float crown=clamp((wide-abs(t.x))/px+.5,0.,1.)*step(0.,rise);
   float tiers=.5+.5*cos(rise*19.);
   float dusk=clamp((.26-length((t-vec2(.13,.03))*vec2(1.,3.2)))/px*.5+.5,0.,1.);
   c=mix(c,c*vec3(.74,.76,.72),dusk*.6);
   c=mix(c,mix(vec3(.245,.360,.235),vec3(.385,.500,.320),clamp(.5-t.x*4.+.2*tiers,0.,1.)),crown*.90);
  }
 }
 c=mix(c,vec3(.16,.24,.25),stroke(h,perPx,1.35)*.85);
 // Aged edge and a fine double frame.
 vec2 k=(at-sheet.xy)/sheet.zw;
 float rim=min(min(k.x,1.-k.x),min(k.y,1.-k.y))*sheet.z;
 c*=mix(vec3(.93,.90,.84),vec3(1.),smoothstep(0.,64.+50.*wash,rim));
 float frame=max(cover(abs(rim-9.)-.55),cover(abs(rim-12.)-.25)*.7);
 return mix(c,sepia,frame*.55);
}
void main(){
 float kind=mod(f.x,16.);
 vec2 p=at-b.xy-.5*b.zw;
 vec3 c=tint.rgb;float a=tint.a;
 // Skip what an opaque sheet or panel will cover: shadows under their own
 // panel, and the hole given in d for glass and backdrop.
 if(kind==2.&&boxField(p,.5*b.zw,f.y)<-3.)discard;
 if((kind==3.||kind==9.)&&d.z>1.&&boxField(at-.5*(d.xy+d.zw),.5*(d.zw-d.xy),18.)<-3.)discard;
 if(kind==0.){
  // Distance to the outline in atlas texels, against the texels per pixel.
  vec2 o=.25*fwidth(uv);
  float px=max(length(fwidth(uv*vec2(textureSize(glyph,0))))*.7071,1e-3);
  float v=texture(glyph,uv+o).r+texture(glyph,uv-o).r+texture(glyph,uv+vec2(o.x,-o.y)).r+texture(glyph,uv+vec2(-o.x,o.y)).r;
  float dist=(v*.25-.5)*18.;
  float core=clamp((dist+.12*px)/px+.5,0.,1.);
  if(f.z>0.){
   float halo=smoothstep(-f.z,-f.z*.25,dist)*tint2.a;
   c=mix(tint2.rgb,c,core);a*=max(core,halo);
  }else a*=core;
  if(a<.003)discard;
 }else if(kind==1.){
  float s=boxField(p,.5*b.zw,f.y);
  a*=cover(s);
  float edge=f.z>0.?cover(abs(s+.5*f.z)-.5*f.z)*tint2.a:0.;
  float all=a*(1.-edge)+edge;
  c=(c*a*(1.-edge)+tint2.rgb*edge)/max(all,1e-4);a=all;
 }else if(kind==2.){
  float s=boxField(p-vec2(0.,f.w),.5*b.zw,f.y+f.z*.4);
  float g=clamp(.5-s/(2.2*f.z),0.,1.);
  a*=g*g*(3.-2.*g);
 }else if(kind==3.){
  // Smoked glass. The scene behind stays recognisable but its brightness is
  // compressed, so pale text keeps at least 4.5:1 even above snow.
  vec2 h=.5*b.zw;
  float s=boxField(p,h,f.y);
  vec2 grad=.5*vec2(boxField(p+vec2(1.,0.),h,f.y)-boxField(p-vec2(1.,0.),h,f.y),boxField(p+vec2(0.,1.),h,f.y)-boxField(p-vec2(0.,1.),h,f.y));
  float bevel=smoothstep(-15.,0.,s);
  vec2 look=vec2(at.x,panel.y-at.y)-vec2(grad.x,-grad.y)*bevel*bevel*15.;
  vec3 back=textureLod(veilTex,clamp(look/panel.xy,.002,.998),0.).rgb;
  float l=dot(back,vec3(.2126,.7152,.0722));
  back=mix(vec3(l),back,1.22)*.335/(l+.27);
  c=max(tint.rgb+back,0.)+.010*(textureLod(grain,at*panel.z/512.,0.).a-.5);
  // Thin light edge, brightest where the sky would catch it.
  float rim=cover(abs(s+.55)-.5),sky=.5-.5*grad.y;
  c+=rim*mix(vec3(.05,.055,.05),vec3(.27,.275,.25),sky*sky);
  a*=cover(s);
 }else if(kind==4.){
  vec2 u=at-d.xy,v=d.zw-d.xy;
  float t=clamp(dot(u,v)/max(dot(v,v),1e-6),0.,1.);
  a*=cover(length(u-v*t)-f.y);
 }else if(kind==5.){
  float r=length(p);
  c=mix(tint2.rgb,c,f.z>0.?cover(r-f.y+f.z):1.);a*=cover(r-f.y);
 }else if(kind==6.){
  // Where the walker looks, fading with distance.
  vec2 v=spin(p,-f.z);float r=length(v);
  a*=smoothstep(.52,.36,abs(atan(v.x,-v.y)))*pow(clamp(1.-r/f.y,0.,1.),1.15);
 }else if(kind==7.){
  c=chart(uv);a=1.;
 }else if(kind==10.){
  vec2 k=(at-b.xy)/b.zw;
  c=textureLod(chartTex,vec2(k.x,1.-k.y),0.).rgb;a*=cover(boxField(p,.5*b.zw,f.y));
 }else if(kind==8.){
  a*=cover(max(abs(p.x)*.866-p.y*.5,p.y)-.25*b.z);
 }else{
  c=textureLod(veilTex,vec2(at.x,panel.y-at.y)/panel.xy,0.).rgb*tint.rgb;
 }
 if(f.x>=16.)a*=cover(boxField(at-sheet.xy-.5*sheet.zw,.5*sheet.zw-vec2(1.),9.));
 color=vec4(c,a);
}
