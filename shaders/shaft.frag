// Light standing in the air under the hills: daylight falling through a
// broken roof, the glow of a cave mouth, a headlamp in the damp. March from
// the eye to the first surface and ask at each step what reaches the dust.
uniform sampler2D behind,mistRanks;uniform float mistWeight;uniform vec4 fallHit[2];
in vec2 uv;out vec4 color;
// One look into the finest map that holds the point. The march averages many.
float beamAt(vec3 p){
 for(int c=0;c<3;c++){vec3 q=shpos(p,c);if(max(abs(q.x),abs(q.y))<.98&&abs(q.z)<1.){q=q*.5+.5;return step(q.z-(c==0?.035/110.:c==1?.13/230.:.75/900.)*.5,textureLod(shadows,vec2((q.x+float(c))*.25,q.y),0.).r);}}
 return 1.;
}
void main(){
 vec2 px=vec2(pixelX,pixelY),at=(floor(uv/px)+.5)*px;
 float z=.150001/max(1.000015-(2.*textureLod(behind,at,0.).r-1.),1e-7);
 vec2 n=at*2.-1.;vec3 r=front+lens*(side*n.x*aspect+up*n.y);float k=length(r);vec3 d=r/k;float end=min(z*k,95.),start=0.;
 // Only the stretch inside one of the two hills.
 int h=-1;float a0=0.,a1=0.;
 for(int i=0;i<2;i++){vec3 lo=vec3(hollowAt[i].x,hollowAt[i].z,hollowAt[i].y-hollowSize[i].y/hollowSize[i].w),hi=vec3(hollowAt[i].x+hollowSize[i].x/hollowSize[i].w,hollowAt[i].z+hollowSize[i].z/hollowSize[i].w,hollowAt[i].y);
  vec3 t0=(lo-eye)/d,t1=(hi-eye)/d,m=min(t0,t1),M=max(t0,t1);float s=max(max(m.x,m.y),max(m.z,0.)),e=min(min(M.x,M.y),min(M.z,end));if(e>s){h=i;a0=s;a1=e;}}
 if(h<0){color=vec4(0.,0.,0.,1.);return;}
 // Match the centre sampled in the full-resolution depth buffer.
 float rank=texelFetch(mistRanks,ivec2(gl_FragCoord.xy)&31,0).r;
 ivec2 b4=ivec2(gl_FragCoord.xy)&3;int m4=b4.x^b4.y;float dither=fract((float((m4&1)<<3|(b4.y&1)<<2|(m4&2)|(b4.y>>1))+.5)/16.+.61803399*mod(frameId,64.));
 const int N=14;
 vec3 L=lightVec(),sunny=solar()+vec3(.05,.08,.14)*(1.-daylight());float c=dot(d,L),g=.62,mie=.0796*(1.-g*g)/pow(1.+g*g-2.*g*c,1.5)+.030;
 float through=1.;vec3 sum=vec3(0.);float over=1.;{vec3 m=vec3(hollowAt[h].x+.5*hollowSize[h].x/hollowSize[h].w,0.,hollowAt[h].y-.5*hollowSize[h].y/hollowSize[h].w);m.y=h0(m.xz)+1.;over=landShadow(m)*skyShade(m);} // one hill, one sky

 // Across the sun's direction. A pattern laid out here runs along the beam.
 vec3 A=normalize(vec3(L.z,0.,-L.x)),B=cross(L,A);
 for(int i=0;i<N;i++){
  // Steps grow with distance, so what is close stays sharp.
  float q0=float(i)/float(N),q1=float(i+1)/float(N),t0=a0+(a1-a0)*q0*q0,t1=a0+(a1-a0)*q1*q1,t=mix(t0,t1,dither),dt=t1-t0;vec3 p=eye+d*t;
  vec4 l=hollowLight(p);float inside=1.-smoothstep(.22,.46,l.x);if(inside<.01)continue;
  vec4 air_=textureLod(grain,(p.xz+vec2(time*.05,time*.03))/11.+p.y*.043,0.);float drift=air_.r,fine=air_.g;
  float dust=inside*(h==0?1.:.62)*(.0026+.0125*max(0.,drift-.46)*(.4+1.5*fine));
  if(h==0){float w=length(p.xz-fallHit[1].xz);dust+=inside*.020*exp(-w*.21)*smoothstep(16.,0.,p.y-43.)*(.4+1.2*drift);} // spray hangs round the inner fall
  float vis=smoothstep(.002,.014,l.x)*over;if(vis>.01)vis*=beamAt(p+(A*cos(float(i)*2.39996+dither*46.)+B*sin(float(i)*2.39996+dither*46.))*sqrt(fract(dither*7.3+float(i)*.618))*mix(.5,1.5,sat((hollowAt[h].z+hollowSize[h].z/hollowSize[h].w*.62-p.y)/16.)));
  if(vis>.01){
   // The rim of the opening is rough and the air is full of water, so a beam
   // has no outline. It is a bundle of rays, some strong and some barely there.
   vec2 q=vec2(dot(A,p),dot(B,p))+time*vec2(.021,.013);
   float ray_=textureLod(grain,q/9.7,0.).r*.60+textureLod(grain,q/2.6+.3,0.).r*.47;
   vis*=.10+1.75*smoothstep(.50,.78,ray_);
   vis*=mix(.38,1.,smoothstep(2.,20.,p.y-hollowAt[h].z-(h==0?6.:8.))); // spent as it falls
  }
  vec3 tl,e=torchOn(p,tl);
  vec3 lit=sunny*vis*mie*5.2+ambient()*l.x*1.1+e*(h==0?.040:.020)*(1.+2.*pow(sat(-dot(d,tl)),4.));
  float a=1.-exp(-dust*dt*mistWeight);sum+=through*a*lit;through*=1.-a;
 }
 color=vec4(sum,through);
}
