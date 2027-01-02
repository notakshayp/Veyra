// Instances below the split are falling drops in three nested volumes, the
// rest are splashes where they land.
out vec2 coords;
out float alpha,kind_;out vec3 lit;
void main(){
 float id=float(gl_InstanceID);
 vec3 r=vec3(rnd(vec2(id,54.1)),rnd(vec2(id,83.45)),rnd(vec2(id,16.4)));
 float x=gl_VertexID==0||gl_VertexID==2||gl_VertexID==3?-1.:1.;
 float y=gl_VertexID==0||gl_VertexID==1||gl_VertexID==4?0.:1.;
 coords=vec2(x,y);kind_=0.;lit=vec3(0.);vec3 away;
 // Reject a whole instance before ground textures or lighting. The
 // original rain thresholds still control how many drops are visible.
 alpha=0.;gl_Position=vec4(2.);
 if(r.z>rain*(gl_InstanceID%5==4?1.1:1.05))return;
 float pix=2.*lens*pixelY;
 if(gl_InstanceID%5==4){
  // Splash. Each one bursts, falls back and starts again somewhere else.
  float beat=time*(5.2+2.*r.x)+r.y*17.,n=floor(beat),t=fract(beat);
  vec2 q=vec2(rnd(vec2(id,n)),rnd(vec2(n,id+.5)))-.5;
  vec2 g=eye.xz+q*vec2(17.)+front.xz*5.5;
  float h=max(ground(g),wetLevel(g)),dist=distance(vec3(g.x,h,g.y),eye);
  if(dist>=8.||dot(vec3(g.x,h,g.y)-eye,front)<.4)return;
  float high=(.012+.028*r.z)*(4.*t*(1.-t)),wide=(.004+.016*t)*(1.+r.z);
  wide=max(wide,pix*dist);
  vec3 p=vec3(g.x,h,g.y)+normalize(vec3(side.x,0.,side.z))*x*wide+vec3(0.,y*max(high,pix*dist),0.);
  alpha=(1.-smoothstep(.01,.25,shelterAt(p)))*.26*(1.-t)*smoothr(8.,2.,dist)*smoothstep(.05,.6,rain);kind_=1.;
  lit=torchOn(p,away)*.16;
  gl_Position=project(p);
  return;
 }
 float size=gl_InstanceID%5==0?9.:gl_InstanceID%5<3?21.:46.;
 // Squalls push the whole curtain sideways and let it swing back.
 float fall=7.2+2.2*r.y,a=.61,b=1.37;
 vec3 carry=vec3(2.4*wind*time+wind*1.5*(1.-cos(a*time))/a,-fall*time,1.1*wind*time+wind*.8*sin(b*time)/b);
 vec3 velocity=vec3(2.4*wind+wind*1.5*sin(a*time),-fall,1.1*wind+wind*.8*cos(b*time));
 vec3 cell=vec3(size,size*.62,size);
 vec3 p=mod(r*cell+carry-eye,cell)-.5*cell;
 float ahead=dot(p,front),dist=length(p),half_=.0014+.0007*r.z;
 if(ahead<.4||dist<=.35||dist>=size*.5)return;
 float wide=max(half_,pix*dist*.5);
 // What a real shutter sees: the drop smeared over a fiftieth of a second.
 alpha=.85*min(1.,half_*2.6/wide)*smoothstep(.35,1.4,dist)*smoothr(size*.5,size*.33,dist);
 alpha*=1.-smoothstep(.01,.25,shelterAt(eye+p));if(roomN>.5)alpha*=smoothstep(.9,3.4,dist)*mix(.25,1.,smoothstep(.5,.95,roomAt_(eye+p))); // the harness lens is wide, so near drops would be bars
 alpha*=smoothstep(.01,.97,rain*1.86)*(.55+.45*r.x);
 vec3 lateral=normalize(cross(velocity,p));
 p+=velocity*(y-.5)*(.016+.008*r.z)+lateral*x*wide;
 lit=torchOn(eye+p,away)*.16;alpha=min(1.,alpha*(1.+.8*dot(lit,vec3(.33))));
 gl_Position=project(eye+p);
}
