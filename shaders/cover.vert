// Every ground plant, stone and log. Drawn with three fragment shaders:
// blade.frag for grass, cover.frag for leafy cards, stone.frag for solids.
layout(location=0)in vec3 pos;
layout(location=1)in vec3 localN;
layout(location=2)in vec2 tex;
layout(location=3)in vec4 inst;
layout(location=4)in vec4 data;
out vec3 world,N;
out vec4 attr; // variation, occlusion (solids and litter: sun past the hills), height, distance
out vec4 tint; // colour, sun past the hills. Solids: height above ground, size, variation
out vec2 uv;out float sway;
flat out int kind;
uniform int mesh;
// The walker's recent footfalls: x, z, time, weight.
uniform vec4 tread[8];
mat2 turn(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
vec2 rot(vec2 p,float a){float c=cos(a),s=sin(a);return vec2(c*p.x-s*p.y,s*p.x+c*p.y);}
vec4 hash4(float n){vec4 p=fract(vec4(n)*vec4(.1031,.1030,.0973,.1099));p+=dot(p,p.wzxy+33.33);return fract((p.xxyz+p.yzzw)*p.zywx);}
// Stems part around a boot, lie flat under it and stand up again within
// about three seconds, springing a little as they do.
vec3 parting(vec2 q){
 vec2 push=vec2(0.);float pressed=0.;
 if(distance(q,eye.xz)>14.)return vec3(0.);
 for(int i=0;i<8;i++){
  vec4 w=tread[i];float age=time-w.z;if(w.w<.01||age>3.4)continue;
  vec2 d=q-w.xy;float r=length(d);if(r>.62)continue;
  float hold=age<.45?1.:exp(-(age-.45)*1.35)*(1.-.12*sin((age-.45)*7.));
  float k=w.w*hold*(1.-smoothstep(.10,.60,r));
  push+=d/max(r,.04)*k;pressed=max(pressed,k);
 }
 return vec3(push,pressed);
}
float hillShade(vec3 p){return landShadow(p);}
// Plants follow the slope of the turf. Those on bedrock stand on their own ledge.
float fall_(vec2 q){float at=h0(inst.xz);return abs(inst.y-at)>.32?0.:h0(q)-at;}
// The colour land.frag gives open turf here, from the same island data, so
// grass grows out of the ground tone and returns to it with distance.
vec3 swardColour(vec2 p,float y,out float lush){
 vec4 f=textureLod(biomes,st(p),0.);
 vec4 a=textureLod(grain,rot(p,.61)/131.,1.),b=textureLod(grain,rot(p,2.03)/23.7+.37,2.);
 float v=a.r*.38+b.r*.28+.597*.24+.398*.1;
 vec3 macro=picLod(sodMap,rot(p,.93)*.0057+.3,3.).rgb;float macroY=dot(macro,vec3(.3,.59,.11));
 vec3 T=picLod(sodMap,vec2(.5),10.).rgb;T*=T;
 lush=sat(.54+(v-.5)*1.74+(f.a-.5)*.91+(macroY-.36)*1.23);
 vec3 c=T*mix(vec3(.91,.72,.45),vec3(.55,.78,.52),lush)*(.72+.75*macroY);
 c=mix(c,T*vec3(.62,.46,.30),smoothstep(.55,.74,a.g)*.55);
 return mix(c,vec3(.052,.040,.024)*(.6+T.g*3.),f.g*smoothr(319.,132.,y)*.69);
}
void hide(){sway=0.;gl_Position=vec4(2.,2.,2.,1.);world=N=vec3(0.,1.,0.);attr=tint=vec4(0.);uv=vec2(0.);kind=0;}
void main(){
 vec2 dif=inst.xz-eye.xz;float dist=length(dif),reach=data.w;
 if(dist>=reach||pass>1.5&&dist>(jitter.w<.5?44.:150.)){hide();return;}
 float leave=1.-smoothstep(.72,1.,dist/reach);
 float id=fract(data.z);kind=int(floor(data.z));
 float px=2.*lens*pixelY*max(dist,.3);  // metres covered by one pixel
 vec3 p,n;float ao=1.;sway=0.;
 if(mesh<=1){
  // One blade of a clump. pos.x is its index, pos.y the way up it.
  float i=pos.x,t=pos.y,sideways=pos.z;
  vec4 r=hash4(id*913.7+i*17.31+data.x*41.),q=hash4(id*311.3+i*5.77+data.x*13.);
  // Past 9 m half the blades of a clump retire, one after another.
  float half_=quality>1.5?8.:6.5,own=mesh==0&&i>13.5?1.-smoothstep(half_+2.*r.w,half_+3.+2.*r.w,dist):1.;
  own*=1.-smoothstep(.52+.20*r.w,.80+.20*r.w,dist/reach);
  if(own<=.01){hide();return;}
  bool tussock=kind==2,wood=kind==3,reed=kind==4;
  float spreadR=tussock?.10:wood?.27:reed?.17:kind==1?.24:.30;
  float g=i*2.39996+data.x+r.x*1.7;
  vec2 dir=vec2(cos(g),sin(g)),root=dir*sqrt(r.y)*spreadR,spot=inst.xz+root;
  // Outer blades lean out, the rest cross at random.
  vec2 lean=normalize(dir*(tussock?1.1:.35)+vec2(q.x-.5,q.y-.5)*1.6);
  bool stalk=i<3.&&(tussock||reed||kind==1)&&q.z<(tussock?.62:reed?.30:.20)*(.4+data.y);
  float H=inst.w*(.42+.80*r.z+(stalk?.42:0.))*mix(.35,1.,own);
  float arch=stalk?.10+.12*q.w:(tussock?.62:wood?.72:reed?.30:.46)*(.35+1.1*q.w);
  bool broken=!stalk&&q.z>.90;
  // Older blades bow out from the tuft and fold over their tips.
  if(reed){
   float stand=smoothstep(.23,.78,id);
   H*=.78+.36*stand;
   arch*=1.26-.58*stand;
  }
  float ageBend=data.y*data.y;
  if(!stalk){arch*=.90+.52*ageBend;broken=q.z>.96-.19*ageBend;}
  float tb=.42+.3*r.w;
  vec2 bend=breeze(spot,wood?.45:reed?.8:1.);
  // Flexible outer blades flutter independently at their tips. The root
  // stays planted and the cost vanishes with the near blade meshes.
  float flutter=(1.-smoothstep(3.,12.,dist))*wind*(.025+.065*q.z);
  bend+=vec2(-lean.y,lean.x)*flutter*sin(time*(5.8+2.*r.y)+6.28*q.x);
  // What a blade gains sideways comes off its height.
  float u=broken?min(t,tb):t,flex=u*u;
  vec2 off=lean*arch*H*flex+bend*H*flex*(.8+.4*q.x);sway=(wood?.45:reed?.8:1.)*H*flex*(.8+.4*q.x);
  float up=H*u-dot(off,off)/max(H,.02)*.55;
  vec2 along=lean*arch*2.*u+bend*2.*u;float rise=1.-.6*arch*u;
  if(broken&&t>tb){float over=(t-tb)*H;off+=lean*over*.82;up-=over*(.25+.5*r.x);along=lean;rise=-.4;}
  vec3 step_=parting(spot);float crush=sat(step_.z*1.2);
  off+=step_.xy*H*(.25+.75*t)*.85*t;up*=1.-.80*crush;
  // Real blades are 2 to 6 mm wide. The temporal resolve can follow most of
  // a pixel; below that, widen and give the contrast back to the ground.
  float w0=(stalk?.0016:wood?.0052:reed?.0044:tussock?.0024:.0031)*(.75+.6*r.w);
  float head=stalk?smoothstep(.62,.72,t)*(1.-smoothstep(.93,1.,t)):0.;
  float width=w0*(stalk?1.+1.5*head:1.-.72*t*t)*2.,wide=max(width,px*(stalk?.55+.35*head:.92-.38*t));
  float solid=sat(width/wide*2.4);
  vec2 across=vec2(-lean.y,lean.x),toEye=-dif/max(dist,.01),face=vec2(-toEye.y,toEye.x);
  if(dot(across,face)<0.)across=-across;
  across=normalize(mix(across,face,.25+.6*smoothstep(2.,14.,dist)));
  wide*=mix(.4,1.,own);
  p=vec3(spot.x+off.x+across.x*sideways*wide*.5,fall_(spot)+inst.y-.012+max(up,.004*t),spot.y+off.y+across.y*sideways*wide*.5);
  n=normalize(cross(vec3(across.x,0.,across.y),normalize(vec3(along.x,rise,along.y))));if(n.y<0.)n=-n;
  n=normalize(n+vec3(across.x,0.,across.y)*sideways*.45);
  n=normalize(mix(n,vec3(0.,1.,0.),.30+.45*smoothstep(8.,40.,dist)));
  float lush;vec3 turf=swardColour(spot,inst.y,lush);
  float age=sat(data.y+.42*(.52-lush)+.34*(q.x-.5)+.10*t);
  if(reed)age=sat(.26*age+.32*id+.15*t);
  vec3 green=wood?vec3(.066,.104,.031):reed?vec3(.043,.084,.038):tussock?vec3(.108,.128,.046):vec3(.074,.112,.032);
  green=mix(green,green.yyz*vec3(.92,1.04,.9),.35*r.y);
  vec3 dry=reed?vec3(.30,.215,.095):wood?vec3(.20,.165,.070):mix(vec3(.36,.285,.135),vec3(.27,.185,.085),q.y);
  float ripe=smoothstep(.30,.96,age+(stalk?.35:0.)+.12*(q.w-.5));
  // Drier clumps roll towards straw. Let deep wet growth cool off.
  vec3 c=mix(green*vec3(.92,.99,1.13),dry,ripe)*1.09;
  c*=mix(vec3(.83,.92,1.03),vec3(1.18,1.02,.81),smoothstep(.16,.87,age));
  // Older tips bleach together in patches while the wet roots stay green.
  float bleach=smoothstep(.48,.95,t+(.5-lush)*.45)*(.14+.46*ripe)*(1.-.65*wet);
  c*=mix(vec3(.77,.86,.83),vec3(1.),smoothstep(.04,.48,t));
  c=mix(c,vec3(.38,.29,.13)*(.80+.28*r.y),bleach);
  if(reed){
   float young=1.-smoothstep(.43,.88,id);
   c*=mix(vec3(.60,.77,.80),vec3(.97,.98,.94),smoothstep(.45,.94,t));
   c=mix(c,vec3(.033,.078,.044)*(.65+.75*t),.58*young);
  }
  if(stalk)c=mix(c,vec3(.40,.30,.155)*(.8+.4*r.x),head);
  c=mix(c,turf*1.22,max(mix(.30,.92,smoothstep(14.,reach,dist)),(1.-solid)*.55));
  // No two neighbours are equally light: that is what makes them blades and not a wash.
  c*=mix(1.,.52+.96*r.z,mix(1.,.55,smoothstep(12.,40.,dist)));
  tint=vec4(c,1.);
  ao=mix(.38+.62*smoothstep(0.,.62,t),1.,.30*smoothstep(14.,50.,dist))*(1.-.35*crush);
  attr=vec4(ripe,ao,t,dist);uv=vec2(sideways,t);
 }else if(mesh==2){
  // Tufts painted on crossed cards carry the meadow into the distance.
  float grow=smoothstep(10.,19.,dist)*leave,s=inst.w*(1.+1.55*smoothstep(35.,310.,dist));
  vec2 spot=inst.xz+turn(data.x)*pos.xz*s*(1.9+.5*id),bend=breeze(inst.xz,.8)*pos.y*pos.y*s*.7;sway=.56*pos.y*pos.y*s;
  p=vec3(spot.x+bend.x,fall_(spot)+inst.y-.03+pos.y*s*1.12*grow,spot.y+bend.y);
  vec2 f=turn(data.x)*localN.xz;n=normalize(vec3(f.x*.3,1.,f.y*.3));
  float lush;vec3 turf=swardColour(inst.xz,inst.y,lush);
  tint=vec4(turf,1.);attr=vec4(sat(data.y+.42*(.52-lush)),1.,pos.y,dist);uv=tex;
 }else if(mesh<=5){
  // Ferns, shrublets and shrubs. The normal's length carries occlusion.
  float occ=length(localN);n=localN/max(occ,.001);
  mat2 R=turn(data.x);p=pos;p.xz=R*p.xz*(.86+.3*fract(id*7.3))*(kind==7?1.4:1.);n.xz=R*n.xz;
  float s=inst.w*mix(.25,1.,leave),h=mesh==3?tex.y:pos.y;
  p*=s;vec2 spot=inst.xz+p.xz;
  sway=(mesh==3?.20:kind==8?.05:.09)*h*h*s;p.xz+=breeze(inst.xz+pos.xz,1.)*sway;
  p.y+=.02*s*sin(time*2.3+pos.x*9.+id*40.)*wind*h;
  vec3 step_=parting(spot);
  p.xz+=step_.xy*(mesh==5?.10:.30)*s*h;p.y*=1.-(mesh==5?.25:.72)*sat(step_.z*1.1);
  p+=vec3(inst.x,fall_(spot)+inst.y-.02,inst.z);
  uv=vec2(fract(tex.x),tex.y);if(mod(floor(tex.x),2.)>.5)uv.x=1.-uv.x;
  float v=fract(data.y);
  tint=vec4(mix(vec3(.80,.86,.80),vec3(1.16,1.06,.96),v)*(.82+.36*fract(id*13.1)),1.);
  if(mesh==3){
   float age_=smoothstep(.29,.86,v+.24*h+.28*(fract(id*23.3+floor(tex.x)*.61)-.5));
   tint.rgb*=mix(vec3(.76,.94,1.05),vec3(1.52,.79,.54),age_);
   p.y-=s*h*h*(.11*age_+.075*fract(id*19.7));
  }
  // Half the heather is past flowering, half never flowered this year.
  if(kind==7)tint.rgb*=mix(vec3(.70,1.02,.62),vec3(1.02,.98,.92),smoothstep(.35,.75,fract(id*5.7)));
  attr=vec4(v,occ,h,dist);
 }else if(mesh==6){
  // Flower stalks turn to the eye and tip toward a viewer looking down.
  float s=inst.w*(.75+.5*localN.y)*mix(.2,1.,leave)*pos.y;
  vec2 spot=inst.xz+turn(data.x)*pos.xz*(kind==10?1.1:.85);
  vec3 to=eye-vec3(spot.x,inst.y,spot.y);vec2 f=normalize(to.xz+1e-4);
  sway=.55*tex.y*tex.y*s;vec2 bend=breeze(spot,1.)*sway;vec3 step_=parting(spot);
  float beat=time*(1.9+1.7*fract(id*17.3))+id*61.,nod=(.022+.075*wind)*(.55+.9*front_(spot,time-.35))*(kind==14||kind==12?1.35:1.)*s*tex.y*tex.y;
  bend+=nod*vec2(sin(beat)+.35*sin(beat*2.3+id*9.),.8*cos(beat*.83+id*23.));
  float tip=(kind==15?.85:.45)*sat(to.y/max(length(to),.1))*tex.y*tex.y;
  p=vec3(spot.x,fall_(spot)+inst.y-.01,spot.y);
  p.xz+=vec2(-f.y,f.x)*(tex.x-.5)*.5*max(s,px*2.2)*(localN.x>0.?1.:-1.)-f*tip*s*.6+bend+step_.xy*tex.y*s*.7;
  p.y+=tex.y*s*(1.-.3*tip)*(1.-.75*sat(step_.z));
  n=normalize(vec3(f.x*.4,1.,f.y*.4));
  // Distant white petals used to stay at full contrast even when a
  // single fragment covered most of the plant. Return energy to the turf.
  float footprint=smoothstep(.12,.63,px/max(s,.03));
  float fade_=max(footprint,.84*smoothstep(3.,24.,dist));
  vec3 age_=mix(vec3(.81,.75,.57),vec3(.98,.97,.91),fract(id*43.));
  uv=tex;tint=vec4(age_*(.53+.24*localN.z)*(1.-.93*fade_),1.);
  attr=vec4(localN.z,.55+.45*tex.y,tex.y,dist);
 }else if(mesh==7){
  // Litter lies in the same 25 cm lattice as the finest terrain mesh, so it
  // drapes over the ground instead of floating or sinking.
  vec2 q=(floor(inst.xz*4.)+pos.xz)*.25;
  uv=rot(q-inst.xz,-data.x)/(2.*inst.w)+.5;
  p=vec3(q.x,ground(q)+.006+.0008*dist+.004*id,q.y);
  vec2 e=vec2(.5,0);n=normalize(vec3(h0(q-e)-h0(q+e),1.,h0(q-e.yx)-h0(q+e.yx)));
  tint=vec4(vec3(.82+.36*fract(id*13.1)),kind==17?leave*smoothstep(5.5,11.,dist):leave);attr=vec4(fract(data.y),1.,1.,dist);
 }else{
  // Dead wood and stone.
  bool kelp=kind==34;float v=fract(data.y),s=inst.w*(kelp?1.:mix(.3,1.,leave));p=pos;n=localN;uv=tex;
  if(kelp){float flat_=smoothstep(.45,1.,dist/reach);p.y=mix(p.y*(.75+.7*v),.004,flat_*.9);p.xz*=1.+.12*sin(v*40.);}
  if(mesh>=11){
   if(fract(v*23.7)>.5){p.x=-p.x;n.x=-n.x;}
   float tilt=(v-.5)*.5;p.xy=rot(p.xy,tilt);n.xy=rot(n.xy,tilt);
   p.y*=.62+.5*data.z;p.x*=1.+.25*(fract(v*7.7)-.5);kind=0;
  }
  mat2 R=turn(data.x);p.xz=R*p.xz;n.xz=R*n.xz;n=normalize(n);
  vec2 spot=inst.xz+p.xz*s;
  // A whole tree is stiff: it lies along a line, not over every bump.
  float slope=(fract(data.z)-.5)*1.6;bool whole=mesh==9&&kind==32;
  float base=mesh>=11?inst.y:kelp?ground(spot):whole?inst.y+pos.x*s*slope:fall_(spot)+inst.y+(kind==33?0.:mesh==9?s*(kind==30?.022:.014):0.);
  if(whole)n=normalize(n+vec3(-slope*n.y*cos(data.x),slope*pos.x*0.,-slope*n.y*sin(data.x)));
  p=vec3(spot.x,base+p.y*s,spot.y);
  tint=vec4(abs(inst.y-h0(inst.xz))>.32?p.y-inst.y-.03:p.y-ground(spot),s,v,1.);attr=vec4(v,1.,pos.y,dist);
 }
 world=p;N=n;
 if(pass<.5){float sunlit=hillShade(vec3(inst.x,inst.y+.8,inst.z));if(mesh<7)tint.a=sunlit;else attr.y=sunlit;}
 gl_Position=project(world);
 gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level:1.;
}
