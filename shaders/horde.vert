// The dead. Every one's bones lie in a row of `herd`, and where they were a
// frame ago in a separate compact row of `herdWas`, so one drawing can hold hundreds.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;layout(location=6)in vec2 row;layout(location=7)in vec4 muscle;
uniform sampler2D herd,herdWas;uniform vec4 stood,stoodWas,herdIs,herdEye;
out vec3 world,nrm,tng,gone,cast_,sewn,fit;out vec2 uv;out float flip_,row_,shade_,raw_;
// Bones are blended as turns with their shifts, not as matrices, so an elbow
// or a twisted wrist keeps its thickness instead of pinching like a tube.
#define CARRY(name,from) void name(int y,out vec4 r,out vec4 d){ r=vec4(0.);d=vec4(0.);vec4 lead=vec4(0.); for(int i=0;i<4;i++){float w=share[i];if(w<.004)continue;int b=int(boneIn[i]*255.+.5)*2;vec4 q=texelFetch(from,ivec2(b,y),0),e=texelFetch(from,ivec2(b+1,y),0);if(i==0)lead=q;if(dot(q,lead)<0.)w=-w;r+=w*q;d+=w*e;} float l=1./length(r);r*=l;d*=l;}
CARRY(carryNow,herd)
CARRY(carryWas,herdWas)
vec3 turned(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 moved(vec4 r,vec4 d,vec3 v){return turned(r,v)+2.*(r.w*d.xyz-d.w*r.xyz+cross(r.xyz,d.xyz));}
float bell(float x){return exp(-x*x);}
// One body, many people: the same bending as warp() in horde/vary.h.
vec3 warp(int y_,vec3 p){
 vec4 a=texelFetch(herd,ivec2(48,y_),0),b=texelFetch(herd,ivec2(49,y_),0),c=texelFetch(herd,ivec2(50,y_),0),d=texelFetch(herd,ivec2(51,y_),0),e=texelFetch(herd,ivec2(52,y_),0),g=texelFetch(herd,ivec2(53,y_),0);
 float ax=abs(p.x),sg=p.x<0.?-1.:1.,arm=smoothstep(e.w,e.w+.10,ax),leg=smoothstep(e.x-.18,e.x-.02,p.y);leg=(1.-leg)*(1.-arm);float k=smoothstep(e.y,e.z,p.y)*(1.-arm);
 float y=mix(p.y,g.x+(p.y-g.x)*c.x,arm),z=mix(p.z,g.y+(p.z-g.y)*c.x,arm);ax=mix(ax,g.z+(ax-g.z)*c.x,leg);
 {float hy=p.y-e.z,j=bell((hy-.025)/.045)*k,m=bell((hy-.085)/.040)*k,w=bell((hy-.145)/.045)*k,front=smoothstep(.02,.09,p.z);ax*=1.+c.z*j+c.w*m+d.x*w;z+=front*(d.y*j+d.z*m+d.w*w);y-=g.w*j;}
 float q=mix(e.x,e.y,.30),bump=bell((p.y-q)/.13)*(1.-arm);z+=c.y*bump*smoothstep(-.02,.10,p.z);ax*=1.+c.y*1.5*bump;
 float t=smoothstep(e.x,mix(e.x,e.y,.7),p.y),side=mix(mix(b.y,b.x,t),b.z,k),x=min(ax,e.w)*side+max(0.,ax-e.w)*mix(side,a.w,arm);
 return vec3(sg*x,min(y,e.x)*a.x+(clamp(y,e.x,e.y)-e.x)*a.y+(clamp(y,e.y,e.z)-e.y)*a.z+max(0.,y-e.z)*b.z,z*mix(mix(b.w,c.x,leg),b.z,k)*(1.-arm)+z*arm);}
// Hinge at the ear, retract a single side of the lip and lower the brow.
// Use the same displacement for velocity history so the mouth stays sharp.
vec3 expressionMove(vec3 p,vec3 drive,float headY,vec4 strain,vec3 zones){
 float angle=.88*drive.x*muscle.x,halfSq=.5*angle*angle;
 vec2 h=vec2(p.y-headY-.056,p.z-herdEye.w-.019);
 vec2 delta=vec2(-angle*h.y,angle*h.x)-halfSq*h;
 float curl=muscle.y*drive.y,press=muscle.z*drive.z,hollow=muscle.w*drive.z;
 float side_=sign(p.x);
 float lift=side_*strain.y;
 float squeeze=strain.x*min(1.,1.+lift*.29);
 float lid_=zones.x*squeeze,wing=zones.y*strain.z;
 float bite=zones.z*strain.w;
 delta+=vec2(curl*(.007+.004*lift)-.005*press,.002*press-.004*hollow-.002*curl);
 delta.x+=.003*wing+.002*bite+.0018*lift*muscle.z-.0058*lid_;
 delta.y+=.0021*abs(lid_)+.0016*wing;
 // Carry lower incisors with the chin. Lateral movement follows
 // the jaw hinge in both history samples, including across UV seams.
 float drift=.012*angle*strain.y;
 delta.x+=.003*lift*curl;
 return vec3(drift+side_*(.003*curl-.0035*hollow-.001*press+.0026*wing+.003*bite),delta);
}
void main(){
 int y=int(row.x+.5);vec4 about=texelFetch(herd,ivec2(47,y),0);fit=warp(y,at);
 {vec4 w=texelFetch(herd,ivec2(64,y),0);if(dot(abs(w),vec4(1.))>1e-4){vec4 e=texelFetch(herd,ivec2(52,y),0);float ax=abs(at.x),arm=smoothstep(e.w-.02,e.w+.09,ax)*step(e.x+.1,at.y),up_=(at.y-e.x)/max(e.y-e.x,.1);
  float trunk=smoothstep(-.16,.10,up_)*(1.-smoothstep(.86,1.04,up_))*(1.-arm),low=(1.-smoothstep(-.02,.10,up_))*(1.-arm),head_=smoothstep(e.y+.01,e.z+.01,at.y)*(1.-arm),front_=smoothstep(-.05,.09,at.z);
  float belly=bell((up_-.24)/.27)*trunk,seat=bell((up_+.08)/.17)*(1.-front_);
  vec3 n=normalIn.xyz;float grow=w.x*(belly*(.42+.58*front_)+.55*seat*(1.-arm))+w.y*trunk*(.55+.45*bell((up_-.72)/.25))+w.z*(low*smoothstep(-1.02,-.25,up_)*1.35+arm*(1.-smoothstep(e.w+.30,e.w+.52,ax)))+w.w*head_*bell((at.y-e.z-.028)/.052);
  fit+=n*grow;fit.z+=w.x*.62*belly*front_;fit.y-=max(0.,w.x)*.34*bell((up_-.14)/.16)*front_*trunk;}}raw_=0.;vec3 whole_=fit;
 // Where rounds have torn a hole the flesh is really gone: the skin sinks in.
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(43+i,y),0);if(w.w<10.)break;w.w-=10.;vec3 o=whole_-w.xyz;o.z*=.42;float l=dot(o,o)/(w.w*w.w);if(l<1.)fit-=normalIn.xyz*(min(.62*w.w,.078)*(1.-l)*(1.-l*.35));}
 vec3 v=fit*about.x;fit=whole_;
 vec3 oldV=v,normal_=normalIn.xyz;
 if(herdIs.y<.5&&herdIs.w>.5&&dot(muscle,vec4(1.))>.0){
  float headY=texelFetch(herd,ivec2(52,y),0).z;
  vec3 act=texelFetch(herd,ivec2(65,y),0).yzw;
  vec2 rel=vec2(abs(at.x),at.y-headY-herdEye.y);
  float eyelid=(1.-smoothstep(.006,.021,abs(rel.x-herdEye.x)))*(1.-smoothstep(.005,.016,abs(rel.y)));
  float lidTravel=mix(-.47,1.,smoothstep(-.002,.002,rel.y));
  float wing=1.-smoothstep(.006,.021,length(vec2(rel.x-.014,rel.y+.043)));
  float jawSide=1.-smoothstep(.006,.029,length(vec2(rel.x-.053,rel.y+.071)));
  vec3 zones=vec3(eyelid*lidTravel,wing,jawSide)*smoothstep(.047,.091,at.z-herdEye.w)*step(.001,dot(muscle.yzw,vec3(1.)));
  v+=expressionMove(at,act,headY,texelFetch(herd,ivec2(66,y),0),zones)*about.x;
  normal_.yz+=vec2(-normal_.z,normal_.y)*.88*act.x*muscle.x;
  if(pass<.5&&row.y>=0.)oldV+=expressionMove(at,texelFetch(herdWas,ivec2(65,int(row.y+.5)),0).yzw,headY,texelFetch(herdWas,ivec2(66,int(row.y+.5)),0),zones)*about.x;
 }
 bool off_=false;vec3 stump=vec3(0.);int by=0,b0=int(boneIn.x*255.+.5);for(int k=0;k<3;k++){vec4 c=texelFetch(herd,ivec2(56+k,y),0);if(c.w==0.)break;int code=int(abs(c.w)+.5)-1,a=code%32,e=(code/32)%32,p=code/1024;bool in_=b0>=a&&b0<e;if(c.w<0.?!in_:in_){off_=true;stump=c.xyz;by=p;break;}}vec4 r,d;carryNow(y,r,d);if(off_){r=texelFetch(herd,ivec2(by*2,y),0);d=texelFetch(herd,ivec2(by*2+1,y),0);v=stump*about.x;raw_=1.;}vec3 p=moved(r,d,v),o=p;nrm=turned(r,normal_);tng=turned(r,tangentIn.xyz);
 if(pass<.5&&row.y>=0.){int oldRow=int(row.y+.5);vec4 r2,d2;carryWas(oldRow,r2,d2);if(off_){r2=texelFetch(herdWas,ivec2(by*2,oldRow),0);d2=texelFetch(herdWas,ivec2(by*2+1,oldRow),0);}o=moved(r2,d2,off_?v:oldV);}
 world=p+stood.xyz;gone=pass<.5&&row.y>=0.?p-o+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;sewn=at;uv=uvIn;flip_=tangentIn.w;row_=row.x;shade_=normalIn.w;gl_Position=herdIs.x>.5&&(about.y>.5||off_)?vec4(2.,2.,2.,1.):project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
