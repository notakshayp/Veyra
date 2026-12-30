in float dryFilm;in vec3 core,lies;in vec2 local;in vec4 paint;in vec3 seen;in vec4 kind_;out vec4 color;uniform vec2 sparkSize;
float ahead(vec2 q){return .150001/max(1.000015-(2.*textureLod(depthTex,q,0.).r-1.),1e-7);}
void main(){
 float r=length(local),a=0.,k=kind_.x,z=dot(seen-eye,front),behind=ahead(gl_FragCoord.xy/sparkSize)-z;vec3 c=paint.rgb;float add=kind_.z;
 if(k<.5){ // smoke and dust: a soft ball broken up by noise
  float n=textureLod(grain,local*.045+vec2(kind_.y*.13,kind_.y*.31),0.).r*.6+textureLod(grain,local*.11+vec2(kind_.y*.37,-kind_.y*.11),0.).b*.4;a=smoothstep(1.,.15,r+(n-.5)*1.1)*smoothstep(0.,.5,behind/max(kind_.w,.05)+.1);
 }else if(k<1.5){float w=1.-abs(local.x);a=w*w*smoothstep(-1.,-.2,local.y)*(1.-.35*smoothstep(.8,1.,local.y));if(behind<-.02)a=0.;}
 else if(k<2.5){float n=textureLod(grain,local*.02+vec2(kind_.y),0.).r;a=smoothstep(.95,.75,max(abs(local.x)*(.7+.9*n),abs(local.y)));if(behind<-.02)a=0.;}
 else if(k<3.5){float n=textureLod(grain,local*.05+vec2(kind_.y*.7),0.).r;float hole=smoothstep(.30,.20,r),ring=smoothstep(1.,.25,r+(n-.5)*.9);a=max(hole,ring*.55);c*=mix(.9,.12,hole);if(abs(behind)>.10+.02*z)a=0.;}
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
  vec3 R=reflect(normalize(seen-eye),normalize(n+vec3(rag.x-.5,0.,pore-.5)*.16));
  c+=solar()*pow(sat(dot(R,sun)),92.)*.068*wet_*fresh*(1.-shelterAt(core));
 }
 else{ // the flash: a hot heart, and tongues that differ every shot
  float t=atan(local.y,local.x),s=0.;for(int i=0;i<5;i++){float f=fract(sin(kind_.y*12.9+float(i)*78.2)*437.5),b=f*6.283,l=.45+.55*fract(f*91.7);float d=abs(mod(t-b+3.14159,6.28318)-3.14159);s=max(s,smoothstep(.36,0.,d)*smoothstep(l,l*.1,r));}
  vec2 seed=vec2(kind_.y*.33,kind_.y*.57);
  float grainA=textureLod(grain,local*.024+seed,0.).g;
  float grainB=textureLod(grain,local*.056+seed,0.).b;
  float gas=max(.0,r+.22*(grainA-.5)+.11*(grainB-.5));
  float heart=exp(-gas*gas*32.)*1.16;
  float halo=exp(-r*r*6.7)*.09*(1.-smoothstep(.55,1.,r));
  float jets=pow(s,1.6)*(.12+.66*grainA)*(.6+.4*grainB);
  c*=heart*vec3(1.,.98,.90)+jets*vec3(1.,.53,.19)+halo*vec3(1.,.40,.11);
  color=vec4(c*paint.a,0.);return;}
 a*=paint.a;if(a<.003)discard;color=vec4(c*a,a*(1.-add));
}
