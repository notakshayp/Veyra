in float dryFilm;in vec3 core,lies;in vec2 local;in vec4 paint;in vec3 seen;in vec4 kind_;out vec4 color;uniform vec2 sparkSize;
// Four sheets of 64 moments each, solved as moving gas by tools/fluid.cpp.
// red: light given off, green: how much it hides, blue: heat, or daylight that
// still reaches it when the gas is smoke or earth.
uniform sampler2D gasLick,gasBillow,gasBurst,gasSmoke;
// k runs from 0,0 at the top left of one frame.
#define MOMENT(name,book) vec4 name(vec2 k,float f){k=clamp(k,.006,.994);float a=floor(f),b=min(a+1.,63.);vec2 dx=dFdx(k)/8.,dy=dFdy(k)/8.;vec4 A=textureGrad(book,(vec2(mod(a,8.),floor(a/8.))+k)/8.,dx,dy),B=textureGrad(book,(vec2(mod(b,8.),floor(b/8.))+k)/8.,dx,dy);return mix(A,B,fract(f));}
MOMENT(lickAt,gasLick)
MOMENT(billowAt,gasBillow)
MOMENT(burstAt,gasBurst)
MOMENT(smokeAt,gasSmoke)
// Radiance of hot soot: deep red where it is thin and cooling, orange, then
// yellow. Nothing is painted white; only sheer brightness takes it there.
vec3 hot(float h){
 vec3 c=mix(vec3(1.,.105,.010),vec3(1.,.27,.035),smoothstep(.18,.46,h));c=mix(c,vec3(1.,.47,.115),smoothstep(.42,.74,h));return mix(c,vec3(1.,.66,.27),smoothstep(.72,1.,h));
}
// Flame is thick: a near fold hides the one behind it, so a crowd of layers
// settles at the brightness of its own surface instead of adding up to white.
vec4 aflame(vec4 g,float gain,float veil){
 float e=-log(max(1.-g.r,.004))*.455,lit=1.-exp(-e*3.4),h=g.b;
 vec3 c=hot(h)*(.16+1.75*h*h*h+.35*e)*gain*lit;float a=1.-(1.-lit*.86)*(1.-clamp(g.g*veil,0.,1.));
 return vec4(c,a);
}
float ahead(vec2 q){return .150001/max(1.000015-(2.*textureLod(depthTex,q,0.).r-1.),1e-7);}
// Soot red, orange, straw. Only the hottest scrap of it goes near white, and it
// stays thin enough that the shape survives a bright noon.
vec3 burning(float t){
 vec3 c=mix(vec3(.060,.007,.001),vec3(.42,.046,.004),smoothstep(.02,.34,t));
 c=mix(c,vec3(.82,.205,.017),smoothstep(.28,.64,t));
 c=mix(c,vec3(1.22,.50,.085),smoothstep(.60,.90,t));
 return mix(c,vec3(1.75,1.20,.52),smoothstep(.93,1.04,t));
}
void gas(){
 float u=local.x,age=paint.x,seed=paint.y,s=paint.z,w=kind_.y;
 float gap=ahead(gl_FragCoord.xy/sparkSize)-dot(seen-eye,front);if(gap<-.03)discard;
 float near_=smoothstep(.0,.55,distance(seen,eye)-.25);
 // The pattern belongs to the gas: s was stamped on it at the nozzle.
 vec2 q=vec2(u*(.10+.32*w)+seed*.137,s*.17+seed*.311);
 vec4 big=textureLod(grain,q*.36+vec2(0.,-dryFilm*.021),0.);
 float bend=(big.r-.6)*(.7+2.1*age);
 vec4 mid=textureLod(grain,q*vec2(1.5,.62)+vec2(big.b*.11,-dryFilm*.09),0.),fine=textureLod(grain,q*vec2(4.6,1.45)+mid.rg*.09+vec2(0.,-dryFilm*.23),0.);
 float x=abs(u+bend),shape=1.-smoothstep(.10,.98,x);
 float curl=(mid.g-.4)*1.55+(fine.r-.6)*1.15;
 float open_=mix(-.10,.40,smoothstep(.05,.95,age)),dens=smoothstep(open_,open_+.40,shape*(1.12-.30*age)+curl*(.22+.62*age)-.02);
 dens*=1.-smoothstep(.86,1.,abs(u));
 float torn=smoothstep(.62,1.,age);dens*=1.-torn*smoothstep(.30,.62,fine.g+.25*mid.r);
 float streaks=smoothstep(.36,.66,fine.b);
 float t=(1.03-.72*pow(age,.72))*(.44+.62*shape)+curl*.34-.13*streaks*(1.-age);
 float jet=smoothstep(.10,.0,age);t=mix(t,.80+.24*shape,jet);
 float a=dens*mix(.80,.50,age)*smoothstep(.24,.62,kind_.w)*smoothstep(0.,.22,gap+.03)*(1.-smoothstep(.88,1.,age))*paint.w*near_;
 if(a<.004)discard;
 vec3 c=burning(clamp(t,0.,1.04));
 float soot=smoothstep(.55,.95,age)*(1.-smoothstep(.12,.42,t));
 color=vec4(c*a,a*mix(.50,.86,soot));
}
void lick(){
 float gap=ahead(gl_FragCoord.xy/sparkSize)-dot(seen-eye,front)+.15;if(gap<0.)discard; // cloth burns on its near face too
 float seed=paint.x,heat=paint.y;vec2 k=vec2(local.x*.30*(fract(seed)>.5?-1.:1.)+.5,1.-local.y);
 vec4 g=lickAt(k,mod(dryFilm*(26.+6.*fract(seed*3.7))+seed*37.,64.));
 vec4 c=aflame(g,1.45*heat*heat,.30)*paint.z*smoothstep(0.,.17,gap)*smoothstep(.0,.16,local.y+.10*sin(local.x*7.+seed*9.))*smoothstep(.12,.7,distance(seen,eye));if(max(c.r,c.a)<.004)discard;
 color=c;
}
void billow(float r,float behind){ // tint: how far through its life, seed, how hot it still is
 if(behind<-.06)discard;float age=paint.x,sd=paint.y,keep=paint.z;
 vec2 k=vec2(fract(sd*.37)>.5?-local.x:local.x,-local.y)*.5+.5;
 vec4 g=billowAt(k,1.+age*56.);float soft=smoothstep(0.,.45,behind/max(.05,kind_.w)+.08);
 // One look a little towards the light and a little deeper into the gas gives a
 // fold a lit side and a hollow one. The skin of the fire is cooler than its
 // heart, and soot closes over it as it ages: that is what makes it round.
 float bulge=sqrt(max(0.,1.-r*r));vec4 g2=billowAt(k+vec2(k.x-.5,k.y-.5)*-.10*bulge+vec2(.018,.050),1.+max(0.,age-.03)*56.);
 float relief_=clamp(.5+2.6*(g.g-g2.g)+1.3*(g.b-g2.b),0.,1.),skin=mix(1.,.62+.38*bulge,.35+.65*age);
 g.b*=mix(.70,1.12,relief_)*skin;g.r*=mix(.62,1.06,relief_)*mix(1.,.55,age*age);
 vec4 c=aflame(g,1.12*keep*mix(1.10,.52,smoothstep(.05,.75,age)),mix(.80,1.35,age));
 c.rgb*=mix(.46,1.18,relief_);c.rgb+=g.g*vec3(.030,.026,.023)*(1.-g.r)*mix(.4,1.4,relief_); // soot catches a little of the sky
 color=c*paint.a*soft;if(max(color.r,color.a)<.004)discard;
}
void earth(){
 float gap=ahead(gl_FragCoord.xy/sparkSize)-dot(seen-eye,front);if(gap<-.35)discard;
 vec4 g=burstAt(vec2(local.x,-local.y)*.5+.5,1.+pow(dryFilm,.62)*61.);
 float a=clamp(g.g*1.25,0.,1.)*paint.a*smoothstep(-.35,.25,gap);if(a<.004)discard;
 color=vec4(paint.rgb*mix(.34,1.5,g.b)*a,a);
}
void bolt(){
 float gap=ahead(gl_FragCoord.xy/sparkSize)-dot(seen-eye,front);if(gap<-.04)discard;
 int c_=int(paint.y+.5);if(c_==10){float g=max(0.,1.-local.x*local.x);color=vec4(vec3(.25,.36,1.)*g*g*g*g*paint.w*.17*smoothstep(-.04,.25,gap),0.);return;} // air lit by a channel
 float x=abs(local.x),light=paint.w,px=kind_.z,wide=max(kind_.y,1e-4),fine=clamp(px*1.1/wide,0.,1.);
 float beads=.62+.75*textureLod(grain,vec2(paint.z*.9+dot(core,vec3(.31,.17,.23)),local.y*.21+float(c_)*.13),0.).r;
 vec3 hue=vec3(.25,.45,1.);float thread=.10,power=3.2,veil=.55;bool matter=false;
 if(c_==0){hue=vec3(1.,.16,.13);thread=.085;power=4.6;veil=.60;}       // the storm
 else if(c_==1){hue=vec3(.24,.38,1.);thread=.20;power=9.0;veil=1.5;}  // thunder
 else if(c_==2){hue=vec3(.62,.74,1.);thread=.16;power=5.2;veil=.42;}   // railgun
 else if(c_==3){hue=vec3(.55,.36,1.);thread=.16;power=1.5;veil=.50;}   // the twin
 else if(c_==4){hue=vec3(1.,.56,.16);thread=.20;power=3.0;veil=.45;}   // a rebound
 else if(c_==5){hue=vec3(.50,.60,1.);thread=.095;power=5.4;veil=.62;}  // judgement
 else if(c_==11){hue=vec3(.26,.40,1.);thread=.26;power=1.5;veil=.8;} // what crawls over the skin
 else if(c_==8){hue=vec3(1.,.26,.03);thread=.34;power=1.3;veil=.60;}   // cracks with fire under them
 else{matter=true;hue=c_==6?vec3(.16,.008,.007):c_==7?vec3(.34,.38,.42):vec3(.046,.038,.030);}
 if(matter){float a=(1.-smoothstep(.25,.95,x))*light*(c_==9?1.:c_==6?.7:.35);if(a<.006)discard;color=vec4(hue*a,a);return;}
 float t=max(thread,fine),line=exp(-x*x/(t*t)),sheath=1./(1.+pow(x/.16,2.))*(1.-smoothstep(.55,1.,x));
 vec3 c=mix(hue,vec3(1.),.72)*line*power*beads+hue*sheath*veil*.42*(.7+.3*beads);c*=light*smoothstep(-.04,.02,gap);
 if(max(c.r,max(c.g,c.b))<.004)discard;color=vec4(c,0.);
}
void main(){
 if(kind_.x>14.5){
  float gap_=ahead(gl_FragCoord.xy/sparkSize)-dot(seen-eye,front);
  float radius_=kind_.w;
  if(gap_< -radius_)discard;
  if(kind_.x>15.5){
   float r2=dot(local,local);
   if(r2>=1.||dryFilm>.89)discard;
   vec2 phase=vec2(kind_.y*.23,kind_.y*.61);
   vec3 rag=textureLod(grain,phase+local*vec2(.031,.044),0.).rgb;
   float fine_=textureLod(grain,phase+local*.109+rag.rg*.009,0.).a;
   float broken=smoothstep(.39,.79,rag.b*.56+rag.g*.29+fine_*.33);
   float body=(1.-smoothstep(.02,1.,r2+.18*(rag.r-.5)));
   float wisps=smoothstep(.40,.75,rag.r*.34+fine_*.48+broken*.27);
   float a=paint.a*body*(.07+.69*wisps)*(1.-smoothstep(.015,.62,dryFilm));
   a*=smoothstep(-.35,.54,gap_/radius_);
   color=vec4(paint.rgb*mix(.48,.94,rag.b)*a,a);return;
  }
  float elong=kind_.z;
  float y=local.y*(1.+elong);
  vec2 q=vec2(local.x,y-clamp(y,-elong,elong));
  float taper=mix(.51,1.,smoothstep(-1.,.53,local.y));
  q.x/=mix(1.,taper,sat(elong));
  float r2=dot(q,q);
  if(r2>1.)discard;
  float depth_=sqrt(max(0.,1.-r2));
  float a=paint.a*(1.-smoothstep(.40,1.,r2))*smoothstep(-1.,.04,gap_/radius_);
  a*=mix(1.,.45+.55*smoothstep(-1.,.52,local.y),sat(elong));
  vec3 fluid=paint.rgb*mix(1.48,.47,depth_);
  float sheen=pow(sat(.82*depth_-.32*q.x+.46*q.y),19.);
  fluid+=vec3(.27,.25,.24)*sheen*min(1.,paint.r*6.);
  color=vec4(fluid*a,a);return;
 }
 if(kind_.x>13.5){
  if(dot(seen-eye,front)>ahead(gl_FragCoord.xy/sparkSize)+.02)discard;
  float a=(1.-smoothstep(.34,1.,abs(local.x)))*min(1.,kind_.y/max(kind_.z,.0001));
  color=vec4(paint.rgb*(.6+sat(local.x+.5))*a,a);return;
 }
 if(kind_.x>12.5){
  vec3 ray=normalize(seen-eye),origin=eye-core;
  vec3 transverse=lies-ray*dot(ray,lies);
  float u=clamp(dot(origin,transverse)/max(dot(transverse,transverse),1e-8),-kind_.z,0.);
  vec3 delta=origin-u*lies;float range_=-dot(delta,ray);
  if(range_<0.||range_*dot(ray,front)>ahead(gl_FragCoord.xy/sparkSize))discard;
  vec3 normal_=delta+range_*ray;
  float width_=max(kind_.y,kind_.w*1.28);
  float r2=dot(normal_,normal_)/(width_*width_);
  float energy=exp(-1.66*r2)*(.98+.62*u/kind_.z)*min(1.,kind_.y*2./width_);
  color=vec4(paint.rgb*paint.a*energy,0.);return;
 }
 if(kind_.x>11.5){earth();return;}
 if(kind_.x>10.5){lick();return;}
 if(kind_.x>9.5){bolt();return;}
 if(kind_.x>8.5){gas();return;}
 float r=length(local),a=0.,k=kind_.x,z=dot(seen-eye,front),behind=ahead(gl_FragCoord.xy/sparkSize)-z;vec3 c=paint.rgb;float add=kind_.z;
 if(k<.5){ // smoke, dust and mist: the same solved puff, tinted by what it is
  if(k<0.&&(r>=1.||behind<-.10*kind_.w))discard;
  vec4 g=smokeAt(vec2(local.x,-local.y)*.5+.5,1.+pow(clamp(dryFilm,0.,1.),.7)*60.);
  a=clamp(g.g*1.45,0.,1.)*smoothstep(0.,.5,behind/max(kind_.w,.05)+.1);c*=mix(.42,1.42,g.b);
  if(k<0.)a*=(1.-smoothstep(.68,1.,r))*mix(.58,1.18,g.b);
 }else if(k<1.5){float w=1.-abs(local.x);a=w*w*smoothstep(-1.,-.2,local.y)*(1.-.35*smoothstep(.8,1.,local.y));if(behind<-.02)a=0.;}
 else if(k<2.5){ // a crumb of earth, stone or worse: broken outline, a lit side and a dark one
  float an=atan(local.y,local.x),s_=kind_.y*13.7,edge_=.62+.15*sin(an*2.+s_)+.11*sin(an*3.-s_*1.7)+.08*sin(an*5.+s_*2.3);
  a=1.-smoothstep(edge_*.72,edge_,r);if(behind<-.02||a<.01)discard;
  vec2 q=local/edge_;float up_=.5+.5*dot(q,vec2(sin(s_),cos(s_))),face_=step(0.,dot(q,vec2(cos(s_*3.),sin(s_*3.)))-.12);c*=mix(.30,1.15,up_)*mix(.72,1.,face_);}
 else if(k<3.5){float n=textureLod(grain,local*.05+vec2(kind_.y*.7),0.).r;float hole=smoothstep(.30,.20,r),ring=smoothstep(1.,.25,r+(n-.5)*.9);a=max(hole,ring*.55);c*=mix(.9,.12,hole);if(abs(behind)>.10+.02*z)a=0.;}
 else if(k>7.5){billow(r,behind);return;}
 else if(k>6.5){
  if(behind<-.45)discard;
  float y=.5+.5*local.y,t=dryFilm*.62;
  float spread=.23+.71*sqrt(y);
  float bend=.14*sin(8.*y+t*.44)*sqrt(y);
  float x=(local.x-bend)/spread;
  float mist=exp(-x*x*4.);
  float folds=0.;
  for(int i=0;i<3;i++){
   float offset=float(i)*2.094;
   float wave=sin(y*12.-t+offset)+.27*sin(y*21.+offset+t*.6);
   float d=abs(x-wave*(.13+.39*y));
   folds+=exp(-d*(15.-8.*y))*(.76+.24*sin(t+offset+21.*y));
  }
  c=mix(paint.rgb,vec3(2.6,.84,.32),exp(-y*22.)*.76);
  float fade=1.-smoothstep(.17,1.,y);
  a=(.48*folds+.23*mist+.85*exp(-y*40.)*mist)*fade*(1.-smoothstep(.74,1.,abs(local.x)));
 }
 else if(k>5.5){float w=1.-abs(local.x);a=w*w*(3.-2.*w)*smoothstep(-1.,-.97,local.y)*smoothstep(1.,.2,local.y);if(behind<-.5)a=0.;}
 else if(k>4.5){ // blood soaked into the ground, laid over whatever is really there: stones, sand, grass
  vec3 n=normalize(lies),at=eye+(seen-eye)*((behind+z)/max(z,.01))-core;float s_=kind_.w,off=dot(at,n);// Measure in the slope plane, including nearly vertical faces.
  vec3 tangent_=normalize(cross(abs(n.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.),n));
  vec2 u=vec2(dot(at,tangent_),dot(at,cross(n,tangent_)))/s_;r=length(u);if(abs(off)>.10+.10*s_||r>1.)discard;
  // A shallow, broken stain. Preserve the terrain grain through it.
  vec2 axis=vec2(cos(kind_.y),sin(kind_.y));
  vec2 q=vec2(dot(axis,u),dot(vec2(-axis.y,axis.x),u));
  q.y*=1.18+.68*fract(kind_.y*.73);
  vec2 seed_=vec2(kind_.y*.38,kind_.y*.72);
  vec3 rag=textureLod(grain,q*.022+seed_,0.).rgb;
  float pore=textureLod(grain,u*s_*1.23+seed_,0.).r;
  q+=(rag.rg-.5)*.22;
  float radius=length(q),edge=.56+.29*(rag.b-.5)+.17*(pore-.5);
  float soak=1.-smoothstep(edge-.12,edge+.07,radius);
  float wet_=1.-smoothstep(.14,.49,radius+.12*(pore-.5));
  // Detached satellites at the leading edge. Their locations follow
  // the same seed as the pool and survive the drying animation.
  vec2 cells=q*5.7+seed_;
  vec2 hash_=textureLod(grain,(floor(cells)+.5)/512.,0.).ra;
  float bead=length(fract(cells)-.25-.50*hash_);
  float drops=(1.-smoothstep(.063,.168,bead))*smoothstep(.50,.85,hash_.y)*(1.-smoothstep(.67,.92,r));
  float fresh=1.-dryFilm;
  a=max(soak*(.58+.24*wet_+.15*pore),.58*drops)*(.57+.43*fresh)*(1.-smoothstep(.009,.028+.024*s_,abs(off)));
  c*=mix(.71,1.21,pore)*mix(1.,.76,wet_);
  // A porous brown rim stays after the thin, wet centre loses its sheen.
  float skin_=wet_*fresh*fresh*smoothstep(.26,.69,pore+.17*rag.r);
  vec3 view_=normalize(eye-seen);
  float graze_=1.-sat(dot(view_,n));
  c*=mix(vec3(.69,.51,.38),vec3(.94,.78,.71),fresh);
  vec3 bent_=normalize(n+.084*tangent_*(rag.g-.5)+.10*cross(n,tangent_)*(rag.r-.5));
  vec3 reflected=reflect(-view_,bent_);
  float glint=pow(sat(dot(reflected,lightVec())),68.);
  c+=skin_*(ambient()*(.016+.14*graze_*graze_*graze_)+keyLight()*.21*glint*(1.-shelterAt(core)));

 }
 else{ // Incandescent gas follows the bore, with short lateral port flares.
  if(behind<-.035)discard;
  float seed=fract(kind_.y*.317),ax=local.y;
  vec2 t=local*vec2(.039,.028)+vec2(seed,seed*.71);
  vec3 eddy=textureLod(grain,t,0.).rgb-.5;
  float x=local.x+eddy.x*.14+ax*(seed-.5)*.21;
  float y=ax+.10*eddy.y;
  float spread=.113+.075*seed+.085*eddy.z;
  float flecks=smoothstep(-.33,.25,eddy.x+eddy.y+eddy.z);
  float jet=exp(-x*x/(spread*spread)-8.3*(y-.33)*(y-.33));
  float rim=y-.12-.34*abs(x)+eddy.y*.09;
  float vents=exp(-rim*rim*230.-x*x*6.8)*(1.-smoothstep(.60,.96,abs(x)));
  float heart=exp(-39.*x*x-34.*(y-.15)*(y-.15));
  float edge=(1.-smoothstep(.89,1.25,ax))*smoothstep(-.53,-.14,ax);
  float fire=(jet+.42*vents)*(.038+.58*flecks*flecks);
  c*=heart*vec3(.82,.73,.52)+fire*vec3(.98,.29,.042);
  color=vec4(c*edge*paint.a,0.);return;}
 a*=paint.a;if(a<.003)discard;color=vec4(c*a,a*(1.-add));
}
