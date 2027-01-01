// A blade of grass. No discard here, so the depth test can reject hidden
// ground and blades early.
in vec3 world,N;in vec4 attr,tint;in vec2 uv;in float sway;flat in int kind;
out vec4 color;
void main(){
 if(pass>1.5){color=vec4(1.);return;}
 float ripe=attr.x,ao=attr.y,t=attr.z,dist=attr.w,edge=abs(uv.x),close=1.-smoothstep(5.,18.,dist);
 vec3 col=tint.rgb*mix(1.,.50+.84*t,.60+.40*close);
 col*=1.+.30*front_(world.xz,time)*smoothstep(.05,.4,wind)*t*(1.-wet*.6); // leaning blades turn their pale side up
 // A folded midrib, faint veins and a drier rim, visible at arm's length.
 col*=1.+close*(.14*(1.-smoothstep(.02,.2,edge))-.09*edge+.05*sin(uv.x*23.));
 col=mix(col,col*vec3(1.24,1.04,.72),close*smoothstep(.72,1.,t)*(.3+.5*ripe));
 vec3 n=normalize(N);
 // Backscatter increases along the thin tip. The dry ribs scatter
 // broadly and the waxy sides reflect more as they get wet.
 float thin_=smoothstep(.04,.91,t);
 float film=0.,gloss=mix(.019,.050,thin_)*(1.-.70*ripe);
 float transmit=(.31+.38*thin_)*(1.-.51*ripe)*(kind==4?.63:1.);
 ao*=.85+.15*smoothstep(.0,.38,t);
 if(wet>.008&&dist<22.){
  float near=1.-smoothstep(4.,22.,dist),up=smoothstep(-.26,.57,reflect(normalize(world-eye),n).y);
  vec2 bead=vec2((uv.x-.1)*2.,(fract(t*7.+attr.x*31.)-.5)*3.);
  film=near*wet*(.02+.05*edge*edge+.26*(1.-smoothstep(.1,.7,dot(bead,bead)))*step(.72,fract(attr.x*97.+floor(t*7.)*.37)))*(.3+.7*up)*t;
  gloss+=.045*wet;
 }
 col*=1.-.3*wet;
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
#ifdef DEFER
 color=leave(col,n,ao,tint.a,gloss,.36,transmit,film,sway);
#else
 color.rgb=shade(col,n,world,ao,tint.a,gloss,.36,transmit)+ambient()*film*(below(normalize(world-eye))?0.:1.);color.a=sunShare;
#endif
}
