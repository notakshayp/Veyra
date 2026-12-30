// The pale things. A row of `rows` holds the bones of one of them, the same row
// of `rowsWas` where they were a frame ago. What drips from them hangs straight
// down from the point it clings to, whichever way the body turns.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;layout(location=6)in float row;
uniform sampler2D rows,rowsWas;uniform vec4 stood,stoodWas;
out vec3 world,nrm,gone,cast_,sewn,ax,ay;out vec4 info;out float row_,stuff,along_;
#define CARRY(name,from) void name(int y,out vec4 r,out vec4 d){ r=vec4(0.);d=vec4(0.);vec4 lead=vec4(0.); for(int i=0;i<4;i++){float w=share[i];if(w<.004)continue;int b=int(boneIn[i]*255.+.5)*2;vec4 q=texelFetch(from,ivec2(b,y),0),e=texelFetch(from,ivec2(b+1,y),0);if(i==0)lead=q;if(dot(q,lead)<0.)w=-w;r+=w*q;d+=w*e;} float l=1./length(r);r*=l;d*=l;}
CARRY(carryNow,rows)
CARRY(carryWas,rowsWas)
vec3 turned(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 moved(vec4 r,vec4 d,vec3 v){return turned(r,v)+2.*(r.w*d.xyz-d.w*r.xyz+cross(r.xyz,d.xyz));}
void main(){
 int y=int(row+.5);float tall=texelFetch(rows,ivec2(88,y),0).w;vec3 v=at*tall;vec4 r,d;carryNow(y,r,d);vec3 p=moved(r,d,v),o=p;nrm=turned(r,normalIn.xyz);ax=turned(r,vec3(1.,0.,0.));ay=turned(r,vec3(0.,1.,0.));
 if(pass<.5){vec4 r2,d2;carryWas(y,r2,d2);o=moved(r2,d2,v);}
 stuff=uvIn.x;along_=uvIn.y;info=vec4(tangentIn.xyz,normalIn.w);
 if(stuff>2.5&&stuff<3.5){ // a string of slime: it stretches, gathers in a drop, lets go and starts again
  float s=uvIn.y,luck=tangentIn.z*97.+row*3.1,turn_=fract(time*(.10+.09*fract(luck*1.7))+luck),grow_=smoothstep(0.,.72,turn_)*(1.-smoothstep(.93,1.,turn_)),l=tangentIn.y*.6*tall*(.30+.70*grow_);
  vec3 off=vec3(sin(time*1.1+luck),0.,cos(time*.9+luck*1.3))*.05*l*s*s-vec3(0.,l*s,0.);float thick=tangentIn.x*.012*tall*(mix(1.25,.30,smoothstep(0.,.30,s))+(.9+1.2*grow_)*exp(-pow((s-.93)/.055,2.)))*(s>.995?.05:1.);
  off+=normalIn.xyz*thick;p+=off;o+=off;nrm=normalize(normalIn.xyz+vec3(0.,-smoothstep(.9,1.,s),0.));}
 world=p+stood.xyz;gone=pass<.5?p-o+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;sewn=at;row_=row;gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
