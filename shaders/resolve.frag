// Temporal resolve and upscale. Every frame is drawn with a different
// sub-pixel offset. Following each surface back to where it was last frame
// and adding the new samples builds a picture finer than any single frame,
// with smooth edges and no shimmer.
uniform sampler2D pastTex;uniform vec3 pEye,pFront,pSide,pUp;uniform vec4 geo;uniform usampler2D noteTex;uniform float before;
in vec2 uv;out vec4 color;
vec3 squash(vec3 c){c=max(c,0.);return c/(1.+max(c.r,max(c.g,c.b)));}
vec3 expand(vec3 c){return c/max(1.-max(c.r,max(c.g,c.b)),.004);}
vec3 toY(vec3 c){return vec3(dot(c,vec3(.25,.5,.25)),dot(c,vec3(.5,0.,-.5)),dot(c,vec3(-.25,.5,-.25)));}
vec3 fromY(vec3 c){float t=c.x-c.z;return vec3(t+c.y,c.x+c.z,t-c.y);}
vec4 past(vec2 p){
 vec2 size=vec2(textureSize(pastTex,0)),pos=p*size,c=floor(pos-.5)+.5,f=pos-c;
 vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f);
 vec2 w12=w1+w2,t12=(c+w2/w12)/size,t0=(c-1.)/size,t3=(c+2.)/size;
 vec4 r=textureLod(pastTex,vec2(t12.x,t0.y),0.)*(w12.x*w0.y)+textureLod(pastTex,vec2(t0.x,t12.y),0.)*(w0.x*w12.y)
       +textureLod(pastTex,t12,0.)*(w12.x*w12.y)+textureLod(pastTex,vec2(t3.x,t12.y),0.)*(w3.x*w12.y)
       +textureLod(pastTex,vec2(t12.x,t3.y),0.)*(w12.x*w3.y);
 return r/(w12.x*w0.y+w0.x*w12.y+w12.x*w12.y+w3.x*w12.y+w12.x*w3.y);
}
void main(){
 vec2 res=vec2(textureSize(sceneTex,0)),src=(uv+geo.xy*.5)*res,base=floor(src);
 vec3 m1=vec3(0.),m2=vec3(0.),sum=vec3(0.),lo=vec3(9.),hi=vec3(-9.);float ws=0.,near=0.,best=0.,fleet=0.;
 ivec2 top=ivec2(res)-1,front_=clamp(ivec2(base),ivec2(0),top);near=1.;
 for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
  if((i*j)!=0)continue; // the four sides and the middle say enough
  ivec2 q=clamp(ivec2(base)+ivec2(i,j),ivec2(0),top);
  vec4 raw=texelFetch(sceneTex,q,0);vec3 c=toY(squash(raw.rgb));
  vec2 d=base+vec2(i,j)+.5-src;float w=exp(-3.8*dot(d,d));
  sum+=c*w;ws+=w;m1+=c;m2+=c*c;lo=min(lo,c);hi=max(hi,c);best=max(best,w);fleet=max(fleet,(1.-raw.a)*min(1.,w*1.6));
  {float d0=texelFetch(depthTex,q,0).r;if(d0<near){near=d0;front_=q;}}
 }
 vec3 cur=sum/ws;m1/=5.;vec3 dev=sqrt(max(m2/5.-m1*m1,0.));
 float z=.150001/max(1.000015-(2.*near-1.),1e-7);
 vec2 v=uv*2.-1.;vec3 ray=front+lens*(side*v.x*aspect+up*v.y);
 vec3 rel=near>=.9999999?ray:eye-pEye+ray*z;
 // Grass has moved with the wind since the last frame. Look where it was.
 uvec4 motionNote=texelFetch(noteTex,front_,0);
 float known=0.;{uint k=motionNote.w;known=float(k&1u);if((k&1u)==1u&&k>1u){vec2 q=eye.xz+ray.xz*z;float s=float(k>>1)/32767.*1.6;rel.xz-=breezeAt(q,s,time)-breezeAt(q,s,before);}}
 // The soldier says himself how far each part of him has come.
 if(motionNote.w==2u)rel-=vec3(motionNote.xyz)/65535.*2.-1.;
 float pz=dot(rel,pFront);
 vec2 was=vec2(dot(rel,pSide)/(aspect*geo.z),dot(rel,pUp)/geo.z)/max(pz,1e-4)*.5+.5;
 bool lost=geo.w>.5||pz<=0.||any(lessThan(was,vec2(0.)))||any(greaterThan(was,vec2(1.)));
 if(lost){color=vec4(expand(max(fromY(cur),0.)),best);return;}
 vec4 h=past(was);float n=clamp(h.a,0.,34.),move=length((was-uv)*vec2(textureSize(pastTex,0)));
 // Reading between old pixels sharpens them a little each time. Left alone that
 // builds up into dark specks, so stay within what is really stored there.
 if(known>.5&&move<4.2){ivec2 t=textureSize(pastTex,0),b0=ivec2(floor(was*vec2(t)-.5));vec3 c0=vec3(1e9),c1=vec3(0.);
  for(int i=0;i<4;i++){vec3 e=texelFetch(pastTex,clamp(b0+ivec2(i&1,i>>1),ivec2(0),t-1),0).rgb;c0=min(c0,e);c1=max(c1,e);}
  h.rgb=clamp(h.rgb,c0,c1);}
 vec3 old=toY(squash(h.rgb));
 // Pull stale history back to the range of colours really present here.
 float still=1.-sat(move*2.5),g=mix(1.5,1.3,sat(move*.25))+1.1*still;
 vec3 a=max(lo,m1-g*dev),b=min(hi,m1+g*dev);
 vec3 mid=.5*(a+b),ext=.5*(b-a)+1e-4,off=old-mid,u=abs(off/ext);
 float k=max(u.x,max(u.y,u.z));
 vec3 kept=k>1.?mid+off/k:old;
 // A blade can be thinner than a pixel, and half the frames miss it. Where the
 // surface is known and has been followed, its absence from one frame proves
 // little, so most of what was gathered stays.
 float slow=1.-sat((move-.8)*.30),trust=known*mix(.50*slow,.86,still)*(1.-sat(fleet*3.))*smoothstep(9.,3.,k);
 kept=mix(kept,old,trust);
 n*=1.-.55*sat((k-1.)*.6)*(1.-trust);
 n=min(n,mix(20.,mix(6.,18.,known*slow),sat(move*.12))+14.*still); // the faster it goes by, the less old samples are worth
 // The actor motion buffer follows the closest surface, including at a
 // silhouette. Limit stale samples when the reprojected colour disagrees.
 if(motionNote.w==2u){
  float reactive=smoothstep(.9,3.5,k)*smoothstep(.6,4.,move);
  n=min(n,mix(20.,1.6,reactive));
 }
 float w=max(best,.05);
 // Wings and drops are gone from here by the next frame. Waiting for more of
 // them would average them away, so what they cover is taken as it is.
 fleet=sat(fleet);n*=1.-.92*fleet;
 vec3 c=mix(kept,cur,w/(n+w));
 color=vec4(expand(clamp(fromY(c),0.,.996)),n+w);
}
