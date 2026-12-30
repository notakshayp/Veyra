in vec2 local;in vec4 paint;in vec3 seen;in vec4 kind_;out vec4 color;uniform vec2 sparkSize;
float ahead(vec2 q){return .150001/max(1.000015-(2.*textureLod(depthTex,q,0.).r-1.),1e-7);}
void main(){
 float r=length(local),a=0.,k=kind_.x,z=dot(seen-eye,front),behind=ahead(gl_FragCoord.xy/sparkSize)-z;vec3 c=paint.rgb;float add=kind_.z;
 if(k<.5){ // smoke and dust: a soft ball broken up by noise
  float n=textureLod(grain,local*.045+vec2(kind_.y*.13,kind_.y*.31),0.).r*.6+textureLod(grain,local*.11+vec2(kind_.y*.37,-kind_.y*.11),0.).b*.4;a=smoothstep(1.,.15,r+(n-.5)*1.1)*smoothstep(0.,.5,behind/max(kind_.w,.05)+.1);
 }else if(k<1.5){float w=1.-abs(local.x);a=w*w*smoothstep(-1.,-.2,local.y)*(1.-.35*smoothstep(.8,1.,local.y));if(behind<-.02)a=0.;}
 else if(k<2.5){float n=textureLod(grain,local*.02+vec2(kind_.y),0.).r;a=smoothstep(.95,.75,max(abs(local.x)*(.7+.9*n),abs(local.y)));if(behind<-.02)a=0.;}
 else if(k<3.5){float n=textureLod(grain,local*.05+vec2(kind_.y*.7),0.).r;float hole=smoothstep(.30,.20,r),ring=smoothstep(1.,.25,r+(n-.5)*.9);a=max(hole,ring*.55);c*=mix(.9,.12,hole);if(abs(behind)>.10+.02*z)a=0.;}
 else if(k>4.5){ // blood on the ground: a pool with fingers, and drops thrown clear of it
  vec2 u=local;float t=atan(u.y,u.x),n=textureLod(grain,vec2(cos(t),sin(t))*.045+vec2(kind_.y*.7,kind_.y*.3),0.).r,m=textureLod(grain,local*.05+vec2(kind_.y),0.).b,edge=.30+.55*n;a=smoothstep(edge+.05,edge-.03,r)+smoothstep(.70,.76,textureLod(grain,local*.11+vec2(kind_.y*.4),0.).r)*smoothstep(1.,.55,r);a=min(a,1.);c*=mix(1.25,.70,m)*mix(1.5,1.,smoothstep(edge,edge-.14,r));float glint=0.;if(abs(behind)>.10+.02*z)a=0.;c+=glint;
 }
 else{ // the flash: a hot heart, and tongues that differ every shot
  float t=atan(local.y,local.x),s=0.;for(int i=0;i<5;i++){float f=fract(sin(kind_.y*12.9+float(i)*78.2)*437.5),b=f*6.283,l=.45+.55*fract(f*91.7);float d=abs(mod(t-b+3.14159,6.28318)-3.14159);s=max(s,smoothstep(.36,0.,d)*smoothstep(l,l*.1,r));}
  float heart=exp(-r*r*26.)*1.4,halo=exp(-r*r*5.5)*.16*smoothstep(1.,.7,r);c*=heart*vec3(1.,.93,.80)+s*s*vec3(1.,.62,.28)+halo*vec3(1.,.50,.18);color=vec4(c*paint.a,0.);return;}
 a*=paint.a;if(a<.003)discard;color=vec4(c*a,a*(1.-add));
}
