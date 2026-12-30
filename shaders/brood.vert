// The pale things. A row of `rows` holds the bones of one of them, the same row
// of `rowsWas` where they were a frame ago. What drips from them hangs straight
// down from the point it clings to, whichever way the body turns.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;layout(location=6)in float row;
uniform sampler2D rows,rowsWas;uniform vec4 stood,stoodWas,paleIs;
out vec3 world,nrm,gone,cast_,sewn,ax,ay;out vec4 info;out float row_,stuff,along_,raw_,bare_;
#define CARRY(name,from) void name(int y,out vec4 r,out vec4 d){ r=vec4(0.);d=vec4(0.);vec4 lead=vec4(0.); for(int i=0;i<4;i++){float w=share[i];if(w<.004)continue;int b=int(boneIn[i]*255.+.5)*2;vec4 q=texelFetch(from,ivec2(b,y),0),e=texelFetch(from,ivec2(b+1,y),0);if(i==0)lead=q;if(dot(q,lead)<0.)w=-w;r+=w*q;d+=w*e;} float l=1./length(r);r*=l;d*=l;}
CARRY(carryNow,rows)
CARRY(carryWas,rowsWas)
vec3 turned(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 moved(vec4 r,vec4 d,vec3 v){return turned(r,v)+2.*(r.w*d.xyz-d.w*r.xyz+cross(r.xyz,d.xyz));}
void main(){
 int y=int(row+.5);float tall=texelFetch(rows,ivec2(128,y),0).w;vec3 at_=at;raw_=0.;bool off_=false;float stuffOf=uvIn.x;
 if(uvIn.x<.5&&pass<1.5)for(int k=0;k<4;k++){vec4 h=texelFetch(rows,ivec2(136+k,y),0);if(h.w<=0.)break;float q=length(at-h.xyz)/h.w;at_-=normalIn.xyz*h.w*.62*(1.-smoothstep(.10,.95,q));} // a crater
 if(pass<1.5&&uvIn.x<.5){vec4 j=texelFetch(rows,ivec2(146,y),0);if(abs(j.w)>.0004){float q=dot(at-j.xyz,at-j.xyz);at_+=normalIn.xyz*j.w*(exp(-q*70.)-.45*exp(-q*16.));}} // flesh gives, and swings back
 {vec4 m=texelFetch(rows,ivec2(149,y),0);if(m.w>0.){ // no two are the same: more or less flesh, a wider head, a longer jaw
  float h=at.y-m.w,k=smoothstep(-.13,-.07,h);if(stuffOf<.5||stuffOf>5.5)at_+=normalIn.xyz*m.x*(1.-k)*smoothstep(.06,.30,at.y);at_.x*=1.+m.y*k;at_.y+=m.z*min(0.,h+.012)*k;}}
 if(paleIs.x>.5&&stuffOf>5.5)at_+=normalIn.xyz*.017; // far off the body is drawn a little thick, and its clothes go round it
 vec4 only=vec4(0.);vec3 stump=vec3(0.);int by=0,b0=int(boneIn.x*255.+.5);
 for(int k=0;k<5;k++){vec4 c=texelFetch(rows,ivec2(131+k,y),0);if(c.w==0.)break;int code=int(abs(c.w)+.5)-1,a=code%128,e=(code/128)%128,p=code/16384;bool in_=b0>=a&&b0<e;if(c.w<0.?!in_:in_){off_=true;stump=c.xyz;by=p;break;}}
 vec3 v=at_*tall;vec4 r,d;carryNow(y,r,d);if(off_){r=texelFetch(rows,ivec2(by*2,y),0);d=texelFetch(rows,ivec2(by*2+1,y),0);v=stump*tall;raw_=1.;}vec3 p=moved(r,d,v),o=p;nrm=turned(r,normalIn.xyz);ax=turned(r,vec3(1.,0.,0.));ay=turned(r,vec3(0.,1.,0.));
 if(pass<.5){vec4 r2,d2;carryWas(y,r2,d2);if(off_){r2=texelFetch(rowsWas,ivec2(by*2,y),0);d2=texelFetch(rowsWas,ivec2(by*2+1,y),0);}o=moved(r2,d2,v);}
 stuff=uvIn.x;along_=uvIn.y;info=vec4(tangentIn.xyz,normalIn.w);
 if(stuff>2.5&&stuff<3.5&&!off_){ // a string of slime: it stretches, gathers in a drop, lets go and starts again
  float s=uvIn.y,luck=tangentIn.z*97.+row*3.1,turn_=fract(time*(.10+.09*fract(luck*1.7))+luck),grow_=smoothstep(0.,.72,turn_)*(1.-smoothstep(.93,1.,turn_)),l=tangentIn.y*.6*tall*(.30+.70*grow_);
  vec3 off=vec3(sin(time*1.1+luck),0.,cos(time*.9+luck*1.3))*.05*l*s*s-vec3(0.,l*s,0.);float thick=tangentIn.x*.012*tall*(mix(1.25,.30,smoothstep(0.,.30,s))+(.9+1.2*grow_)*exp(-pow((s-.93)/.055,2.)))*(s>.995?.05:1.);
  off+=normalIn.xyz*thick;p+=off;o+=off;nrm=normalize(normalIn.xyz+vec3(0.,-smoothstep(.9,1.,s),0.));}
 if(stuff>5.1&&stuff<5.5&&!off_){float s=uvIn.y,luck=tangentIn.z*61.+row*1.7,w=s*s*tangentIn.y;vec3 lag=texelFetch(rows,ivec2(147,y),0).xyz,lag2=texelFetch(rowsWas,ivec2(147,y),0).xyz,wave=vec3(sin(time*1.7+luck),0.,cos(time*1.3+luck))*.020+vec3(params.x,0.,params.y*0.+params.x*.6)*.05;p+=(lag*.6+wave)*w*tall;o+=(lag2*.6+wave)*w*tall;ax=normalize(cross(nrm,vec3(0.,1.,.01)));}
 if(stuff>4.5&&stuff<5.1&&!off_){ // wet hair: out from the scalp, then straight down, swaying a little late
  float s=uvIn.y,luck=tangentIn.z*61.+row*1.7,l=tangentIn.y*1.2*tall;vec3 out_=turned(r,normalize(boneIn.yzw*2.-1.)),way=normalize(turned(r,normalIn.xyz));float lean=1.-exp(-s*l*16.);
  vec3 off=out_*(min(.030,l*.55)*tall*lean)+vec3(0.,-l*s*mix(.30,1.,smoothstep(0.,.45,s*l/.12)),0.)+vec3(sin(time*1.7+luck+at.x*9.),0.,cos(time*1.3+luck))*.030*l*s*s;off+=way*tangentIn.x*.012*tall*(1.-.75*s);p+=off;o+=off;nrm=normalize(out_*.8+vec3(0.,.25,0.));ax=way;}
 bare_=stuff<.5||(stuff>4.5&&stuff<5.5)?tangentIn.w:0.;
 if(stuff>5.5&&stuff<6.5&&!off_){ // rags: the lower, the later, with a wave running down them
  float s=uvIn.y,w=s*s*(3.-2.*s);vec3 a=texelFetch(rows,ivec2(147,y),0).xyz,b=texelFetch(rows,ivec2(148,y),0).xyz,lag=mix(a,b,s)*tall;float go=length(lag),ph=time*(2.1+3.*min(go*3.,1.))-s*6.5+at.x*9.+row*1.9;
  vec3 wave=vec3(sin(ph),.35*sin(ph*1.3+1.),cos(ph*.9+.6))*(.014+.10*go)*s+vec3(params.x*.9,0.,params.x*.55)*.045*w*(.7+.3*sin(time*1.7+at.x*5.+s*4.));vec3 off=(lag*w+wave)*tall;off.y+=dot(off.xz,off.xz)*.55;p+=off;
  vec3 a2=texelFetch(rowsWas,ivec2(147,y),0).xyz,b2=texelFetch(rowsWas,ivec2(148,y),0).xyz;vec3 off2=(mix(a2,b2,s)*tall*w+wave)*tall;off2.y+=dot(off2.xz,off2.xz)*.55;o+=off2;nrm=normalize(nrm+vec3(cos(ph),0.,-sin(ph*.9+.6))*(.10+.6*go)*s);}
 world=p+stood.xyz;gone=pass<.5?p-o+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;sewn=at;row_=row;gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
