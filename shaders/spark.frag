in float dryFilm;in vec3 core,lies;in vec2 local;in vec4 paint;in vec3 seen;in vec4 kind_;out vec4 color;uniform vec2 sparkSize;
float ahead(vec2 q){return .150001/max(1.000015-(2.*textureLod(depthTex,q,0.).r-1.),1e-7);}
void main(){
 float r=length(local),a=0.,k=kind_.x,z=dot(seen-eye,front),behind=ahead(gl_FragCoord.xy/sparkSize)-z;vec3 c=paint.rgb;float add=kind_.z;
 if(k<.5){ // smoke and dust: a soft ball broken up by noise
  float n=textureLod(grain,local*.045+vec2(kind_.y*.13,kind_.y*.31),0.).r*.6+textureLod(grain,local*.11+vec2(kind_.y*.37,-kind_.y*.11),0.).b*.4;a=smoothstep(1.,.15,r+(n-.5)*1.1)*smoothstep(0.,.5,behind/max(kind_.w,.05)+.1);
 }else if(k<1.5){float w=1.-abs(local.x);a=w*w*smoothstep(-1.,-.2,local.y)*(1.-.35*smoothstep(.8,1.,local.y));if(behind<-.02)a=0.;}
 else if(k<2.5){float n=textureLod(grain,local*.02+vec2(kind_.y),0.).r;a=smoothstep(.95,.75,max(abs(local.x)*(.7+.9*n),abs(local.y)));if(behind<-.02)a=0.;}
 else if(k<3.5){float n=textureLod(grain,local*.05+vec2(kind_.y*.7),0.).r;float hole=smoothstep(.30,.20,r),ring=smoothstep(1.,.25,r+(n-.5)*.9);a=max(hole,ring*.55);c*=mix(.9,.12,hole);if(abs(behind)>.10+.02*z)a=0.;}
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
  vec3 n=normalize(lies),at=eye+(seen-eye)*((behind+z)/max(z,.01))-core;float s_=kind_.w,off=dot(at,n);vec2 u=vec2(at.x,at.z)/s_;u-=.35*dot(u,n.xz)*n.xz;r=length(u);if(abs(off)>.10+.10*s_||r>1.)discard;
  // A shallow, broken stain. Preserve the terrain grain through it.
  vec2 axis=vec2(cos(kind_.y),sin(kind_.y));
  vec2 q=vec2(dot(axis,u),dot(vec2(-axis.y,axis.x),u));
  q.y*=1.18+.68*fract(kind_.y*.73);
  vec2 seed_=vec2(kind_.y*.38,kind_.y*.72);
  vec3 rag=textureLod(grain,q*.022+seed_,0.).rgb;
  float pore=textureLod(grain,at.xz*1.23+seed_,0.).r;
  q+=(rag.rg-.5)*.22;
  float radius=length(q),edge=.56+.29*(rag.b-.5)+.17*(pore-.5);
  float soak=1.-smoothstep(edge-.12,edge+.07,radius);
  float wet_=1.-smoothstep(.14,.49,radius+.12*(pore-.5));
  float drops=smoothstep(.78,.91,pore+.13*rag.g)*(1.-smoothstep(.62,.89,r));
  float fresh=1.-dryFilm;
  a=max(soak*(.58+.24*wet_+.15*pore),.58*drops)*(.57+.43*fresh)*(1.-smoothstep(.021,.058,abs(off)));
  c*=mix(.71,1.21,pore)*mix(1.,.76,wet_);
  // The stain darkens the underlying material without a second specular lobe.
  c*=.82;
 }
 else{ // Incandescent gas follows the bore, with short lateral port flares.
  if(behind<-.035)discard;
  float seed=fract(kind_.y*.317),ax=local.y,across=abs(local.x);
  float along=smoothstep(-.18,.08,ax)*(1.-smoothstep(.48+.26*seed,1.,ax));
  float narrow=abs(local.x+(.5-seed)*.16*ax)/max(.06,.18-.10*ax);
  float jet=along*exp(-narrow*narrow*1.35);
  float vents=exp(-pow(abs(ax-.21*across)/.055,2.))*(1.-smoothstep(.09,.40+.17*seed,across));
  float heart=exp(-r*r*47.);
  float halo=exp(-r*r*6.5)*.09*(1.-smoothstep(.6,1.,r));
  c*=heart*vec3(1.,.94,.82)+jet*vec3(.75,.34,.073)+vents*vec3(.4,.14,.029)+halo*vec3(1.,.32,.06);
  color=vec4(c*paint.a,0.);return;}
 a*=paint.a;if(a<.003)discard;color=vec4(c*a,a*(1.-add));
}
