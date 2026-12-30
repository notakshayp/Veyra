// kind 0 to 2: three curtains, one behind the other. 3: drops and torn
// clumps, drawn out along their fall. 4: the cloud they beat up.
uniform int kind,which;uniform sampler2D strandMap;uniform vec4 fallHit[2],fallLip[2];uniform float spate;
out vec3 world;out vec4 flow;out vec2 local;out float alive;flat out float seed_;
// White water: millions of small mirrors. Bright toward the sun from both
// sides, blue where only the sky finds it, black in the dark.
vec3 froth(vec3 p,vec3 v,float dense){
 vec4 l=hollowLight(p);vec3 L=lightVec(),dir=solar()+vec3(.05,.08,.14)*(1.-daylight());
 float open_=smoothstep(.0005,.01,l.x),lit=open_*landShadow(vec3(p.x,max(p.y,h0(p.xz)+1.),p.z))*skyShade(p);
 if(lit>.01)lit*=shadow(p);
 float to=dot(v,L);float phase=.30+.34*pow(sat(to),5.)*2.2*(1.-.6*dense)+.20*sat(-to);
 vec3 c=ambient()*(l.x*1.72)*.82+dir*lit*phase*1.25;
 vec3 tl,e=torchOn(p,tl);c+=e*(.30+.25*(1.-dense));
 return c*mix(vec3(.80,.93,.98),vec3(.97,.99,1.),dense);
}
// Drops and mist are lit once each. They are too soft to show the difference.
out vec3 glow;
vec4 strand(float k,float s){
 int r=which*40;float K=clamp(k,0.,38.999),S=clamp(s,0.,70.999);ivec2 i=ivec2(S,K);vec2 f=vec2(S,K)-vec2(i);
 vec4 a=texelFetch(strandMap,ivec2(i.x,i.y+r),0),b=texelFetch(strandMap,ivec2(i.x+1,i.y+r),0),c=texelFetch(strandMap,ivec2(i.x,i.y+1+r),0),d=texelFetch(strandMap,ivec2(i.x+1,i.y+1+r),0);
 vec4 p=mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
 // Strands parted by a ledge do not stretch a sheet between them.
 p.w=min(min(a.w,b.w),min(c.w,d.w))<0.?-1.:p.w;return p;
}
void main(){
 alive=1.;int v=gl_VertexID%6;vec2 c=vec2(v==1||v==3||v==4?1.:0.,v==2||v==4||v==5?1.:0.);
 seed_=0.;local=c*2.-1.;
 vec2 out_=normalize(fallHit[which].xz-fallLip[which].xz+1e-4),side2=vec2(-out_.y,out_.x);
 if(kind<3){
  int q=gl_VertexID/6;float k=float(q%39)+c.x,s=float(q/39)+c.y;vec4 p=strand(k,s);
  float t=s*.042,L=float(kind)-1.;
  // The outer sheets are thrown a little further and wander more.
  p.xz+=out_*(L*.16*t*1.5)+side2*(.05*L*t+.10*t*sin(3.1*t-time*2.3+k*.41+L*2.));
  // Where a strand ends the sheet thins out. It is never cut along its mesh.
  alive=p.w<0.?0.:smoothstep(.85,.45,p.w);
  world=p.xyz;flow=vec4(k/39.*2.-1.,t,max(p.w,0.),L);
  seed_=float(kind)*7.3+float(which)*3.1;
 }else if(kind==3){
  float id=float(gl_InstanceID);vec4 r=vec4(rnd(vec2(id,3.1)),rnd(vec2(id,17.7)),rnd(vec2(id,41.3)),rnd(vec2(id,77.9)));
  float life=fallLip[which].w*(.82+.25*r.w),age=fract(time/life+r.y)*life,run=floor(time/life+r.y);
  float k=39.*clamp(.5+.62*(rnd(vec2(id,run))-.5)+.42*(rnd(vec2(run,id+9.))-.5),0.,1.);
  // One strand each: between two that a ledge has parted there is nothing.
  float s=age/.042,K0=floor(k);vec4 p=strand(K0,s),p2=strand(K0,s+.8);seed_=r.z;
  float loose=.10+.55*age*age*.35+.8*max(p.w-.5,0.);vec3 j=vec3(rnd(vec2(run,id))-.5,rnd(vec2(id+5.,run))-.5,rnd(vec2(id+3.,run+2.))-.5);
  p.xz+=side2*(k-K0-.5)*2.*fallHit[which].w/39.;
  p.xyz+=j*loose*vec3(1.1,.7,1.1)+vec3(wind*.35*age*age,0.,.12*wind*age*age);
  vec3 vel=(p2.xyz-p.xyz)/(.8*.042);float sp=length(vel);vec3 to=normalize(p.xyz-eye),ax=sp>.1?vel/sp:vec3(0,-1,0);
  // Two kinds: single threads drawn out by their fall, and handfuls of small
  // drops that travel together and spread.
  bool hand=r.z<.55;if(hand){ax=normalize(vec3(ax.x*.22,-.35-abs(ax.y),ax.z*.22));sp=min(sp,7.);} // whatever knocks it aside, a veil hangs down
  vec3 wide=normalize(cross(ax,to));float near_=distance(p.xyz,eye),w=hand?.10+.20*r.x+.20*age:.0022+.0035*r.x,l=hand?w*(2.2+1.4*r.w)+.03*sp:clamp(.030*sp,.03,.46);
  // A thread is never drawn finer than a pixel. It grows fainter instead.
  float px_=near_*lens*2.*pixelY*.75;alive=1.;if(!hand&&w<px_){alive=w/px_;w=px_;}
  world=p.xyz+wide*w*local.x+ax*l*local.y;flow=vec4(hand?1.:0.,age/life,p.w,w);
  if(p.w<0.||p2.w<0.)world=vec3(1e6);
 }else{
  float id=float(gl_InstanceID);vec4 r=vec4(rnd(vec2(id,5.3)),rnd(vec2(id,19.1)),rnd(vec2(id,43.7)),rnd(vec2(id,71.3)));
  float life=3.6+4.2*r.x,age=fract(time/life+r.y),turn_=r.z*6.283;
  vec3 at=fallHit[which].xyz;float W=fallHit[which].w;
  float reach=(.5+age*(1.6+2.4*r.w))*(which==0?1.35:.7);
  world=at+vec3(side2*W*(r.x*2.-1.)*.9,0.).xzy+vec3(cos(turn_),0.,sin(turn_))*reach*1.4+vec3(0.,(.4+age*(2.2+3.6*r.w))*(which==0?1.1:.7),0.);
  world+=vec3(.86,0.,.51)*wind*age*age*life*.9-vec3(out_.x,0.,out_.y)*.6*age;
  float size=(.55+3.4*age+1.4*r.w)*(which==0?1.15:.75);seed_=r.w*13.;
  world+=size*(side*local.x+up*local.y);flow=vec4(age,r.x,size,0.);
 }
 glow=vec3(0.);if(kind>2&&world.x<1e5){shadowTaps=3;vec3 to=world-eye;glow=froth(world,normalize(to+1e-4),kind==4?.1:flow.x>.5?.55:.85);}
 gl_Position=project(world);
}
