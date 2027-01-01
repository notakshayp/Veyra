// Boulders, pebbles, logs, stumps and sticks.
in vec3 world,N;in vec4 attr,tint;in vec2 uv;flat in int kind;
out vec4 color;
uniform int mesh;
#undef pic
#define pic(m,uv) texture(soils,vec3(uv,m),max(-.42,surfaceBias))
// Films mirror the sky, and at night there is little of it to mirror.
float daylightOr(float night){return mix(night,1.,daylight());}
void main(){
 if(pass>1.5){color=vec4(1.);return;}
 float v=attr.x,sun_=attr.y,y=attr.z,dist=attr.w,above=tint.x,size=tint.y;
 vec3 n=normalize(N),col;float ao=1.,gloss=.03,film=0.;
 vec4 a=texture(grain,vec2(world.x+world.z*.68,world.y+world.z*.54)*.29+v);
 vec4 c=texture(grain,vec2(world.x-world.y*.7,world.y*.7+world.z)*2.6);
 float shoreDamp=1.-smoothstep(.14,.95,world.y-wetLevel(world.xz)+a.r*.32),damp=max(wet,shoreDamp);
 // Cushions of moss, a few centimetres across, on whatever faces up.
 vec4 m=texture(grain,world.xz*.83+world.y*vec2(.31,.23));vec4 m2=texture(grain,vec2(world.z,-world.x)*2.9+world.y*.4);
 float cushion=m.g*.62+m2.g*.38,tuft=m2.b*.6+m.b*.4;
 vec3 mossC=mix(vec3(.026,.036,.009),vec3(.098,.112,.026),smoothstep(.18,.62,cushion)*(.55+.75*tuft));
 // Deep between the cushions, bright and dry on their tips.
 vec4 m3=texture(grain,world.xz*9.1+world.y*vec2(3.1,-2.3));float pile_=smoothstep(.24,.56,cushion*.55+m3.g*.30+m3.b*.18);mossC*=.42+.95*pile_;float velvet=0.;
 vec3 mossN=vec3(dFdx(cushion)*2.+m.b-m2.b,0.,dFdy(cushion)*2.+m.r-m2.r-.1);
 vec3 w=pow(abs(n),vec3(4.));w/=dot(w,vec3(1.));
 float alive=smoothstep(.01,.16,hollowLight(world).x); // nothing green grows in the dark
 if(kind<30){
  float fine=1.-smoothstep(18.,70.,dist);
  // Texture follows the stone's size: small pebbles stay smooth and plain.
  vec3 d=world*mix(1.35,.36,smoothstep(.12,.6,size))+v*7.;
  vec3 tex=pic(stoneMap,d.zy).rgb*w.x+pic(stoneMap,d.xz).rgb*w.y+pic(stoneMap,d.xy).rgb*w.z;
  vec2 bx=pic(stoneN,d.zy).xy-.5,by=pic(stoneN,d.xz).xy-.5,bz=pic(stoneN,d.xy).xy-.5;
  vec3 bump=vec3(0,bx.y,bx.x)*w.x+vec3(by.x,0,-by.y)*w.y+vec3(bz.x,bz.y,0)*w.z;
  float gray=dot(tex,vec3(.26,.66,.08));
  // Basalt, weathered andesite, a little rusty scoria and rare pale stones.
  vec3 kindred=v<.52?vec3(.92,.95,1.):v<.80?vec3(1.08,1.,.90):v<.93?vec3(1.18,.92,.76):vec3(1.24,1.21,1.15);
  col=mix(vec3(gray),tex,.55);col*=col*(.62+.5*fract(v*17.3))*kindred;
  // Bedding seams pick out the ledges.
  float bed=texture(grain,vec2(dot(world.xz,vec2(.11,.07)),(world.y+.12*world.x)*.83+v)).g;
  col*=mix(1.,.66+.85*bed,.55*w.x+.55*w.z);
  col*=.80+.42*c.b*fine+.2*(1.-fine);
  // Crusts of lichen on old, open faces.
  float dry=smoothstep(2.5,9.,world.y-wetLevel(world.xz)),crust=smoothstep(.60,.72,a.r+.22*(c.g-.4))*smoothstep(.1,.3,size)*dry*alive;
  col=mix(col,mix(vec3(.215,.225,.178),vec3(.265,.215,.080),step(.75,fract(v*5.7+a.g))),crust*.30*(.5+.5*c.r));
  float bloom=smoothstep(.49,.62,m2.r+.24*c.b-.09)*smoothstep(.52,.73,m.g)*crust*fine;
  col=mix(col,vec3(.35,.226,.056)*(.69+.6*c.g),bloom*.63);
  float woods=textureLod(biomes,st(world.xz),0.).g;
  float mossy=smoothstep(.52,.80,n.y*.62+a.r*.95+.35*(cushion-.4)-.56+.27*woods)*smoothstep(.10,.42,size)*dry*(.35+.65*max(woods,v));
  // Soil and moss creep up from the ground it sits in.
  float foot=smoothstep(.22*size+.05,-.01,above-.10*size*a.g-.05*c.r)*dry;
  mossy=max(mossy,foot*.75*(.4+.6*woods+.3*v));
  col=mix(col,vec3(.060,.046,.030)*(.7+.6*c.r),foot*.55*(1.-shoreDamp));
  mossy*=alive;col=mix(col,mossC,mossy);if(alive<.99)col=mix(vec3(dot(col,vec3(.3,.59,.11)))*mix(vec3(.93,.96,1.),vec3(1.1,1.,.86),fract(v*3.7)),col,alive*.7+.3);
  n=normalize(n+(bump*1.9*(1.-.5*mossy)+vec3(a.b-c.b,c.r-a.r,a.g-c.g)*.16)*fine*smoothstep(.015,.1,size)+(mossN+vec3(m3.r-.6,0.,m3.b-.5)*2.2*fine)*mossy*.80);velvet=mossy;
  ao=mix(.42,1.,smoothstep(-.02,.10+.24*size,above))*(.80+.20*smoothstep(-.4,.5,y));
  // A dark tide mark collects algae below the splash line. Wet patches
  // follow cracks on the same stone instead of tinting the entire bank.
  float line=world.y-wetLevel(world.xz)+.14*(m.r-.6)+.042*(m2.g-.4);
  float algae=(1.-smoothstep(.012,.174,line))*smoothstep(.34,.76,cushion+.15*tuft)*alive;
  col=mix(col,vec3(.040,.057,.024)*(.56+.63*m3.g),.68*algae);
  col*=1.-.24*(1.-smoothstep(.02,.069,abs(line-.094)))*fine;
  damp=max(wet,shoreDamp*(.59+.41*smoothstep(.17,.66,bed)));
  // No dry stone returns more than about a quarter of the light.
  float shine=max(col.r,max(col.g,col.b));col*=min(1.,mix(.27,.24,1.-daylight())/max(shine,1e-3));
  // Pale mineral inclusions break through on dry fractured edges.
  float fleck=smoothstep(.60,.78,.62*c.r+.38*a.b);
  float mineral=(1.-.76*woods)*fine*fleck*(1.-mossy)*(1.-shoreDamp);
  col=mix(col,vec3(.24,.215,.178),.37*mineral);
  gloss=.018*(1.-mossy)+.041*mineral;
  if(damp>.005&&dist<76.){
   vec3 V=normalize(eye-world);float exposure=1.-.76*woods;
   float sheet=damp*(.35+.65*smoothstep(.16,.73,a.g+c.g*.38))*(1.-.7*mossy),f=pow(1.-sat(dot(V,n)),5.);
   film=sheet*(.012+.24*f)*daylightOr(.45)*(.07+.93*smoothstep(-.18,.43,reflect(-V,n).y))*exposure*(1.-smoothstep(34.,76.,dist));
   gloss=.022+exposure*.085*sheet;col*=1.-.46*sheet;
  }
 }else if(kind==34){
  // Kelp: wet leather, olive where light comes through, black where it lies thick.
  float vein=smoothstep(.12,.0,abs(uv.x-.5)),fl=texture(grain,vec2(uv.x*.9,uv.y*2.3)+v*7.).b,mott=texture(grain,world.xz*3.1+v).g;
  col=mix(vec3(.018,.014,.007),vec3(.082,.056,.021),smoothstep(.25,.72,fl*.6+mott*.5));col=mix(col,vec3(.105,.098,.034),.40*smoothstep(.55,.95,uv.y)*fract(v*9.1));col*=1.-.35*vein;
  float dry=1.-smoothstep(.1,.8,max(wet,shoreDamp+.35*fract(v*5.3)));col=mix(col,col*.55+vec3(.030,.026,.018),dry*.5);
  n=normalize(n+vec3(fl-.5,0.,mott-.4)*.55*(1.-smoothstep(3.,10.,dist)));
  ao=mix(.30,1.,smoothstep(-.005,.05,above));gloss=mix(.20,.045,dry);film=(1.-dry)*(.012+.16*pow(1.-sat(dot(normalize(eye-world),n)),5.))*daylightOr(.4);velvet=0.;
 }else{
  bool drift=kind==30,plate=kind==32&&uv.y>3.,heart=uv.y>1.5&&!plate;
  // Bark in long plates; driftwood is bare, silvered and finely checked.
  vec2 q=vec2(uv.x*(mesh==10?9.:5.),uv.y*(mesh==10?3.:mesh==9?11.:3.))+v*13.;
  vec4 b1=texture(grain,vec2(q.x*.13,q.y*.031)),b2=texture(grain,vec2(q.x*.55,q.y*.083)+.3);
  vec4 b3=texture(grain,vec2(q.x*1.9,q.y*.31)+.7);
  float crack=smoothstep(.30,.62,b1.g*.52+b2.r*.36+b3.b*.18);float bare=drift?0.:smoothstep(.60,.70,b1.r*.7+a.g*.35);
  if(heart){float r=length(vec2(uv.x-.5,uv.y-2.));col=mix(vec3(.17,.115,.062),vec3(.31,.225,.125),texture(grain,vec2(uv.x*2.,uv.y*3.)+v).g+.1)*(drift?.9:.72);}
  else if(drift)col=mix(vec3(.115,.105,.092),vec3(.34,.32,.285),crack*.6+.5*b2.b);
  else col=mix(vec3(.030,.023,.017),vec3(.135,.108,.080),crack*.8+.35*b2.b);
  if(!heart&&bare>0.)col=mix(col,mix(vec3(.105,.078,.050),vec3(.215,.175,.125),b3.g*1.2),bare*.85);
  if(!heart)n=normalize(n+(vec3(b1.g-b2.g,b2.b-.5,b2.r-b1.r)*1.15+vec3(b3.r-.6,b3.b-.5,b3.g-.4)*.8)*(drift?.5:1.-.6*bare)*(1.-smoothstep(12.,45.,dist)));
  if(!drift){
   float moss=smoothstep(.50,.72,n.y*.52+a.r*.9+.45*(cushion-.4)-.42+.16*v)*(mesh==8?.2:1.);
   moss=max(moss,smoothstep(.12,.0,above-.06*c.r)*.6*float(mesh!=8));
   col=mix(col,mossC,moss);
   n=normalize(n+(mossN+vec3(m3.r-.6,0.,m3.b-.5)*1.6)*moss*.7);velvet=moss;
  }
  // The upturned root plate is soil, not a second cut through the
  // heartwood. Keep the packed scan in world units on both wood LODs.
  if(plate){
   vec2 soilUV=vec2(uv.x,uv.y-4.)*size/2.11;
   vec3 dirt=pic(6.,soilUV).rgb,slopes=pic(7.,soilUV).rgb;
   col=mix(dirt*dirt*vec3(.73,.62,.48),mossC,.47*velvet);
   vec3 along=normalize(vec3(n.z,.001,-n.x));
   n=normalize(n+(along*(slopes.x-.5)+vec3(0.,slopes.y-.5,0.))*.92);
  }
  ao=mix(.36,1.,smoothstep(-.02,mesh==8?.03:.20,above));gloss=.012+.05*damp;col*=1.-.4*damp;
  film=damp*.03*smoothstep(0.,.6,n.y);
 }
 if(mesh>=11&&world.y>430.){
  float cap=smoothstep(-.03,.03,(world.y-590.)*.0016+(n.y-.62)*.9+(a.r-.6)*1.3+(c.r-.6)*.4);
  col=mix(col,vec3(.84,.88,.92),cap);n=normalize(mix(n,vec3(0,1,0),cap*.55));film*=1.-cap;
 }
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
#ifdef DEFER
 color=leave(col,n,ao*mix(1.,.55+.45*pile_,velvet),sun_,gloss*(1.-.8*velvet),.38*velvet,.16*velvet,film*(1.-.7*velvet),0.);
#else
 color.rgb=shade(col,n,world,ao,sun_,gloss,.38*velvet,.16*velvet)+ambient()*film*(below(normalize(world-eye))?0.:1.);color.a=sunShare;
#endif
}
