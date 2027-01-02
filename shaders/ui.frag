// Every interface element is an analytic shape, so edges stay clean at any
// size. Kinds: 0 glyph, 1 box, 2 shadow, 3 glass, 4 line, 5 disc, 6 heading
// cone, 7 map engraving, 8 triangle, 9 soft-focus backdrop, 10 map sheet. Add 16 to clip to the map.
in vec2 at;in vec2 uv;
flat in vec4 b,d,tint,tint2,f;
out vec4 color;
uniform vec4 panel;   // width and height in units, pixels per unit, map metres per unit
uniform vec4 sheet;   // map rectangle in units
uniform sampler2D veilTex,chartTex,fieldPaper,fieldInk;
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
const uvec4 runes[64]=uvec4[64](uvec4(0x46141442u,0x66343462u,0x86545482u,0xffffffffu),
 uvec4(0x07148404u,0x34474707u,0xffffffffu,0xffffffffu),
 uvec4(0x03222282u,0x05242403u,0x86262605u,0xffff8286u),
 uvec4(0x48364840u,0x72125648u,0xffff7515u,0xffffffffu),
 uvec4(0x74107870u,0x28262874u,0xffff4828u,0xffffffffu),
 uvec4(0x02210282u,0x06862302u,0x27060625u,0xffffffffu),
 uvec4(0x51333304u,0x85838351u,0x35575785u,0x74540435u),
 uvec4(0x84525204u,0x04565684u,0xffff6444u,0xffffffffu),
 uvec4(0x46424205u,0x83638346u,0xffff7583u,0xffffffffu),
 uvec4(0x67218404u,0x14032761u,0x74830514u,0xffff8574u),
 uvec4(0x84636360u,0x68656584u,0x44333304u,0x04353544u),
 uvec4(0x84540434u,0x48454043u,0x17351133u,0x77557153u),
 uvec4(0x40228404u,0x48266240u,0xffff6648u,0xffffffffu),
 uvec4(0x04212181u,0x87272704u,0x65535334u,0xffff8465u),
 uvec4(0x84484804u,0x04404084u,0x45434325u,0xffff6345u),
 uvec4(0x51222206u,0x34068451u,0x84656534u,0xffff7757u),
 uvec4(0x48242440u,0x40646448u,0xffff0781u,0xffffffffu),
 uvec4(0x64414404u,0x84604764u,0xffff6884u,0xffffffffu),
 uvec4(0x47640484u,0x07242144u,0xffff5174u,0xffffffffu),
 uvec4(0x57171711u,0x51848457u,0x84141151u,0xffffffffu),
 uvec4(0x72111810u,0x76151372u,0xffff1776u,0xffffffffu),
 uvec4(0x04848880u,0x37040431u,0xffff6662u,0xffffffffu),
 uvec4(0x04505080u,0x88585804u,0x55538444u,0xffffffffu),
 uvec4(0x61212128u,0x68466861u,0xffff8668u,0xffffffffu),
 uvec4(0x70434310u,0x74474714u,0xffffffffu,0xffffffffu),
 uvec4(0x26040484u,0x64565626u,0x22525264u,0xffff0422u),
 uvec4(0x18151870u,0x23404818u,0xffff5774u,0xffffffffu),
 uvec4(0x05870381u,0x34546484u,0xffff1424u,0xffffffffu),
 uvec4(0x74527404u,0x88805674u,0x57785170u,0xffffffffu),
 uvec4(0x34308202u,0x56362606u,0x37358666u,0xffffffffu),
 uvec4(0x05830381u,0xffff0785u,0xffffffffu,0xffffffffu),
 uvec4(0x17030385u,0x26484817u,0xffff1326u,0xffffffffu),
 uvec4(0x46242404u,0x42646446u,0x84642442u,0x48464240u),
 uvec4(0x24020484u,0x44220624u,0x64422644u,0xffff4664u),
 uvec4(0x51818880u,0x25853383u,0xffff0787u,0xffffffffu),
 uvec4(0x57171711u,0x85656557u,0x63838385u,0x11515163u),
 uvec4(0x33133300u,0x55883133u,0x57555575u,0xffffffffu),
 uvec4(0x82646442u,0x42606082u,0x38651744u,0xffff0532u),
 uvec4(0x84638404u,0x22406584u,0x48262622u,0xffffffffu),
 uvec4(0x04747870u,0x16444412u,0x37545431u,0xffffffffu),
 uvec4(0x86068202u,0x36323250u,0xffff5836u,0xffffffffu),
 uvec4(0x81070701u,0x01878781u,0x48464240u,0xffffffffu),
 uvec4(0x76131370u,0x15787076u,0x78727215u,0xffffffffu),
 uvec4(0x48408404u,0x85830503u,0x58385030u,0xffffffffu),
 uvec4(0x04202050u,0x58282804u,0x34528434u,0xffff5634u),
 uvec4(0x74141430u,0x30505074u,0x78185636u,0xffffffffu),
 uvec4(0x02303084u,0x06242402u,0x84383806u,0x84535324u),
 uvec4(0x18020282u,0x58363618u,0x84804258u,0xffffffffu),
 uvec4(0x54046860u,0x36545432u,0xffff8880u,0xffffffffu),
 uvec4(0x86828242u,0x04644686u,0x26040422u,0xffffffffu),
 uvec4(0x44262604u,0x04222244u,0x84548252u,0xffff8656u),
 uvec4(0x44224440u,0x85056244u,0xffff7717u,0xffffffffu),
 uvec4(0x48353504u,0x84555548u,0x40535384u,0x04333340u),
 uvec4(0x25535310u,0x78767825u,0x10305878u,0xffff1210u),
 uvec4(0x85373704u,0x31838385u,0x45040431u,0x85535345u),
 uvec4(0x84484804u,0x04404084u,0x55535324u,0xffff2455u),
 uvec4(0x44727870u,0x04347644u,0x28462042u,0xffffffffu),
 uvec4(0x36323200u,0x84320836u,0x54343684u,0xffffffffu),
 uvec4(0x74046101u,0x74536707u,0x88805574u,0xffffffffu),
 uvec4(0x04842181u,0x04232787u,0x88802504u,0xffffffffu),
 uvec4(0x88080800u,0x00808088u,0x45434315u,0xffff7345u),
 uvec4(0x32000051u,0x08363632u,0x84575708u,0xffff5184u),
 uvec4(0x76720484u,0x36325652u,0x15040413u,0xffffffffu),
 uvec4(0x34434340u,0x48454534u,0x54433404u,0x84544554u)); // by tools/runes.py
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
 }else if(kind==11.){ // a torn scrap: f.y which of the eight. Its shadow has the same torn edge
  vec2 k=(at-b.xy)/b.zw,cell=vec2(mod(f.y,4.),floor(f.y/4.));
  vec2 inK=clamp(k,.004,.996),sh=clamp(k-vec2(.030,.028),.004,.996);
  vec4 t=texture(fieldPaper,(cell+inK)/vec2(4.,2.));
  if(any(greaterThan(abs(k-.5),vec2(.5))))t=vec4(0.);
  float under=textureLod(fieldPaper,(cell+sh)/vec2(4.,2.),2.6).a*(1.-smoothstep(.5,.56,max(abs(k.x-.53),abs(k.y-.528))))*.52*tint2.a;
  float all=t.a+under*(1.-t.a);
  vec2 e=vec2(.006,.0035);float hx=dot(texture(fieldPaper,(cell+clamp(inK+vec2(e.x,0.),.004,.996))/vec2(4.,2.)).rgb-texture(fieldPaper,(cell+clamp(inK-vec2(e.x,0.),.004,.996))/vec2(4.,2.)).rgb,vec3(.33)),hy=dot(texture(fieldPaper,(cell+clamp(inK+vec2(0.,e.y),.004,.996))/vec2(4.,2.)).rgb-texture(fieldPaper,(cell+clamp(inK-vec2(0.,e.y),.004,.996))/vec2(4.,2.)).rgb,vec3(.33));
  float bow=(k.x-.5)*.16*sin(f.y*2.1+.6)-(k.y-.5)*.13,rake=1.+bow+clamp((hx+hy)*1.5,-.12,.12);
  c=t.rgb*vec3(.80,.742,.665)*rake*tint.rgb/max(all,1e-4);a*=all;
 }else if(kind==12.){ // ink: f.y which mark, f.z how far it has soaked in
  vec2 k=clamp((at-b.xy)/b.zw,0.,1.),cell=vec2(mod(f.y,10.),floor(f.y/10.));
  vec3 t=texture(fieldInk,(cell+k)/vec2(10.,6.)).rgb;
  vec4 g=textureLod(grain,k*.075+cell*.13,0.);float wetness=1.-f.z,come=f.z>=1.?1.:smoothstep(-.12,.10,f.z*1.35-.18-g.r*.35-.55*distance(k,vec2(.5,.62)));
  float dry=.80+.32*textureLod(grain,k*.31+cell*.07,0.).b;
  c=mix(vec3(.066,.050,.043),mix(vec3(.330,.036,.026),vec3(.46,.03,.022),wetness),t.g/max(t.r+t.g,1e-3));float line=clamp(max(t.r,t.g)*dry,0.,1.),pool=t.b*(1.-line)*(.36+.22*g.g);
  vec3 thin=mix(vec3(.235,.170,.115),vec3(.36,.10,.065),smoothstep(.05,.5,texture(fieldInk,(cell+clamp(k-vec2(.02,.03),0.,1.))/vec2(10.,6.),3.).g));
  float both=line+pool;c=mix(thin,c,line/max(both,1e-3));a*=both*come;
 }else if(kind==13.){ // a suspended mark. f.y which, f.z how far it has come, f.w seconds. d: x looked at, y taken
  vec2 k=(at-b.xy)/b.zw*2.-1.;float t=f.w,id=f.y,look=d.x,gone=d.y;
  vec4 g=textureLod(grain,k*.10+vec2(id*.137,-t*.011),0.),g2=textureLod(grain,k*.31+vec2(-id*.071,t*.017),0.);
  vec2 q=k*1.90+(g.rg-vec2(.6,.4))*.10+(g2.gb-.45)*.045;q.y+=.03*sin(t*.7+id);
  // A few straight cuts that show what the power does: see tools/runes.py.
  float best=9.,along=0.;uvec4 cut_=runes[clamp(int(id+.5)-1,0,63)];
  for(int i=0;i<8;i++){
   uint two_=cut_[i>>1],one_=(i&1)==1?two_>>16:two_&65535u;if(one_==65535u)break;
   vec2 A=(vec2(float(one_&15u),float(one_>>4&15u))-4.)*.235,B=(vec2(float(one_>>8&15u),float(one_>>12&15u))-4.)*.235;
   vec2 v=B-A;float h=clamp(dot(q-A,v)/dot(v,v),0.,1.),w=.052*(1.-.50*abs(h*2.-1.)*abs(h*2.-1.))*(.75+.6*g2.r);
   float dd=length(q-A-v*h)-w;if(dd<best){best=dd;along=float(i)*.115+h*.115;}
  }
  float come=clamp(f.z*1.55-along*.75-.25*g.r,0.,1.),burn=1.-smoothstep(0.,.9,gone*1.5-.6*g.g);
  float line=1.-smoothstep(-.012,.016,best),heart_=1.-smoothstep(-.055,-.006,best),near_=exp(-max(best,0.)*(9.-3.5*look)),haze=exp(-max(best,0.)*2.7);
  if(d.z<.5){
   // Engraved strokes with a dark edge, legible over both sky and forest.
   float rim=1.-smoothstep(.008,.044,best);
   vec3 ink=mix(tint.rgb,vec3(1.),.18+.50*heart_+.15*look);
   c=mix(vec3(.025,.023,.021),ink*(.87+.13*g2.r),line);
   a*=max(rim,.60*near_)*come*burn*(.86+.14*look)*(1.-smoothstep(.70,1.,length(k)));
  }else{
  // Smoke that lifts off the strokes, and embers along their edges.
  float lift=textureLod(grain,vec2(k.x*.21+.05*sin(k.y*4.+t),k.y*.13+t*.045)+id*.03,0.).g*textureLod(grain,vec2(k.x*.47,k.y*.28+t*.071)+id*.11,0.).r;
  float ember=smoothstep(.60,.78,g2.b+.25*sin(t*3.+along*40.)*.3)*smoothstep(.05,.0,abs(best));
  float power=(.62+.38*look)*(.88+.12*sin(t*2.3+id*1.7))*come*burn;
  vec3 hot=mix(tint.rgb,vec3(1.),.72);
  c=tint.rgb*(near_*.62+haze*(.16+1.15*lift))+mix(tint.rgb*1.2,hot,heart_)*line*1.25+hot*ember*.8;c*=power;
  float dark=haze*.62*come*burn*(.5+1.2*lift);a*=clamp(max(max(c.r,max(c.g,c.b)),dark),0.,1.);c/=max(max(max(c.r,max(c.g,c.b)),dark),1e-3);a*=(1.-smoothstep(.62,1.,length(k)))*(1.-smoothstep(.80,1.,max(abs(k.x),abs(k.y))));
  }
 }else if(kind==10.){
  vec2 k=(at-b.xy)/b.zw;
  c=textureLod(chartTex,vec2(k.x,1.-k.y),0.).rgb;a*=cover(boxField(p,.5*b.zw,f.y));
 }else if(kind==8.){
  a*=cover(max(abs(p.x)*.866-p.y*.5,p.y)-.25*b.z);
 }else{
  c=textureLod(veilTex,vec2(at.x,panel.y-at.y)/panel.xy,0.).rgb*tint.rgb;
 }
 if(f.x>=16.&&kind!=11.&&kind!=12.&&kind!=13.)a*=cover(boxField(at-sheet.xy-.5*sheet.zw,.5*sheet.zw-vec2(1.),9.));
 color=vec4(c,a);
}
