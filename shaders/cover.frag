// Leafy cards: distant tufts, ferns, heather, shrubs, flowers and litter,
// all painted at launch into one atlas.
in vec3 world,N;in vec4 attr,tint;in vec2 uv;in float sway;flat in int kind;
out vec4 color;
uniform sampler2D coverTex;uniform int mesh;
const vec4 cells[21]=vec4[21](vec4(0,0,512,256),vec4(512,0,512,256),vec4(0,256,512,256),vec4(512,256,512,256),
 vec4(1024,0,256,512),vec4(1280,0,256,512),vec4(1536,0,256,256),vec4(1792,0,256,256),vec4(1536,256,256,256),vec4(1792,256,256,256),
 vec4(0,512,128,256),vec4(128,512,128,256),vec4(256,512,128,256),vec4(384,512,128,256),vec4(512,512,128,256),vec4(640,512,128,256),
 vec4(0,768,256,256),vec4(256,768,256,256),vec4(512,768,256,256),vec4(1024,512,512,512),vec4(1536,512,512,512));
void main(){
 vec4 c=cells[clamp(kind,0,20)];
 // Clamp inside the selected cell by the footprint, not just a fraction
 // of one base texel. Preserve gradients when filtering against the margin.
 vec2 gx=dFdx(uv),gy=dFdy(uv);
 vec2 pad=clamp(.65*(abs(gx)+abs(gy)),vec2(.006),vec2(.18));
 vec2 atlasSize=vec2(2048.,1024.),unitUV=c.zw/atlasSize;
 float filterWidth=pass>.5?1.:mesh==6?.883:.70;
 vec4 leaf=textureGrad(coverTex,(c.xy+clamp(uv,pad,1.-pad)*c.zw)/atlasSize,gx*unitUV*filterWidth,gy*unitUV*filterWidth);
 if(mesh==7&&any(greaterThan(abs(uv-.5),vec2(.495))))discard;
 float grain_=fract(rnd(gl_FragCoord.xy)+frameId*.61803399);
 if(pass>1.5){if(leaf.a<.5)discard;color=vec4(1.);return;}
 // Limit stochastic coverage noise as a blade recedes to a pixel.
 float coverageWidth=mix(.17,.068,smoothstep(9.,42.,attr.w));
 if(leaf.a<.5+(2.*grain_-1.)*coverageWidth)discard;
 if(mesh==7&&tint.a<grain_)discard;
 float dist=attr.w,ao=attr.y,y=attr.z,trans=.42,wrap=.40,gloss=.02,sun_=tint.a,film=0.;
 vec3 n=normalize(N),col;
 if(mesh==2){
  // Tufts carry ripeness and lightness instead of colour, so they match
  // the living blades in front and the turf they stand on.
  float ripe=smoothstep(.28,.98,attr.x*.72+leaf.r*.55);
  vec3 green=kind==3?vec3(.078,.112,.040):vec3(.078,.112,.035);
  col=mix(green,vec3(.335,.250,.122),ripe);col=mix(col,vec3(.40,.30,.155),leaf.b*.8);
  col=mix(col,tint.rgb*1.24,smoothstep(30.,215.,dist)*.80+.05);
  col*=.16+1.66*leaf.g;
  ao=mix(.50+.50*y,1.,.40*smoothstep(20.,120.,dist));
 }else{
  col=leaf.rgb*leaf.rgb*tint.rgb;
  if(mesh==7){
   ao=1.;sun_=attr.y;trans=0.;wrap=.12;
   if(kind==17){gloss=.10+.2*wet;film=.03;}else if(kind==18){gloss=.01;wrap=.35;}
   // Relief from the painting's own light and dark.
   float l=dot(leaf.rgb,vec3(.4));n=normalize(n+vec3(dFdx(l),0.,dFdy(l))*1.1*(1.-smoothstep(4.,12.,dist)));
  }else if(mesh==6){
   // A flower head is round, with a lit side and a far one, and its petals
   // stand off from each other.
   trans=.50;ao=mix(ao,1.,.3)*mix(.66,1.,smoothstep(.05,.60,y));float near_=1.-smoothstep(5.,16.,dist);
   n=normalize(n*.75+side*(uv.x-.5)*(dFdx(uv.x)<0.?-1.5:1.5)-front*.25);
   float l=dot(leaf.rgb,vec3(.4));n=normalize(n+(side*dFdx(l)+vec3(0.,dFdy(l),0.))*2.2*near_);
  }
  else if(mesh==3){trans=.60;ao=.30+.70*ao*(.45+.55*y);}
  else{ao=.36+.64*ao;trans=.28;}
 }
 if(mesh>=3&&mesh<=5){
  // Fold the cutout along its stem in surface space, never the screen.
  float rib=(uv.x-.5)*(1.-smoothstep(3.,15.,dist));
  n=normalize(n+vec3(n.z,0.,-n.x)*rib*.70);
  float leafAge=sat(leaf.g*1.8-leaf.r*.7);
  trans*=.62+.42*leafAge;
  gloss+=leafAge*(.012+.058*wet);
  col*=mix(vec3(.91,.94,1.),vec3(1.06,1.03,.88),leafAge);
 }
 col*=1.-.32*wet;
 if(wet>.01)film+=wet*.018*smoothstep(-.1,.6,reflect(normalize(world-eye),n).y)*(1.-smoothstep(15.,60.,dist));
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
#ifdef DEFER
 color=leave(col,n,ao,sun_,gloss,wrap,trans,film,sway);
#else
 color.rgb=shade(col,n,world,ao,sun_,gloss,wrap,trans)+ambient()*film*(below(normalize(world-eye))?0.:1.);color.a=sunShare;
#endif
}
