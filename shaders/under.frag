// Drawn over the scene while the eye is in the water: shafts of sunlight,
// drifting specks and the bright bent line where the surface meets the lens.
in vec2 uv;out vec4 color;
void main(){
 vec2 v=uv*2.-1.;vec3 r=front+lens*(side*v.x*aspect+up*v.y),d=normalize(r);
 float line=eye.y+.12*d.y-dive.x-.12*dot(dive.yz,d.xz)-.0012*sin(d.x*61.+d.z*53.+time*3.);
 float rim=exp(-sq(line/.0021));
 vec3 add=ambient()*rim*.22;float hide=rim*.55;
 if(line<0.){
  vec3 K=murkK()+.028,L=refract(-lightVec(),vec3(0,1,0),.75);
  float far=r.y>0.?min(16.,(level-eye.y)/max(d.y,.001)):16.,t=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715)))),sum=0.;
  for(int i=0;i<12;i++){
   float s=(float(i)+t+.15)*1.25;if(s>far)break;
   vec3 p=eye+d*s;float D=level-p.y;if(p.y<h0(p.xz))break;
   vec2 q=p.xz-L.xz/min(-.3,L.y)*(-D);
   float ray=pow(sat(caustic(q*.45,1.6)*.86),2.2);
   sum+=ray*exp(-(.09*D+.13*s));
  }
  float phase=.12+1.5*pow(sat(-dot(d,L)*.5+.5),5.);
  add+=(level>1.?vec3(.05,.17,.14):vec3(.045,.16,.19))*solar()*sum*phase*.46*skyShade(eye)*exp(-.12*max(level-eye.y,0.));
  // Specks of silt and plankton, each held in its own cell of water.
  for(int i=0;i<7;i++){
   float s=.45*pow(1.52,float(i)),cell=.16*s+.05;
   vec3 p=(eye+r*s+vec3(time*.02,sin(time*.31)*.02,time*.013))/cell,k=floor(p);
   vec3 j=vec3(rnd(k.xy+k.z*7.1),rnd(k.yz+k.x*3.7),rnd(k.zx+k.y*5.3));
   if(j.x>.34)continue;
   vec3 o=(fract(p)-.25-.5*j.yzx)*cell;o-=d*dot(o,d);
   float dot_=smoothstep(.0017+.0008*s,.0003,length(o))*step(s,far)*(.15+.85*j.z*j.z);
   add+=(ambient()*.35+solar()*.22)*dot_*exp(-K*s*1.4)*exp(-K*max(level-eye.y,0.)*.6);
  }
 }
 color=vec4(add,hide);
}
