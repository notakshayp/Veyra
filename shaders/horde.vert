// The dead. Every one's bones lie in a row of `herd`, and where they were a
// frame ago in the same row of `herdWas`, so one drawing can hold hundreds.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;layout(location=6)in float row;
uniform sampler2D herd,herdWas;uniform vec4 stood,stoodWas;
out vec3 world,nrm,tng,gone,cast_,sewn;out vec2 uv;out float flip_,row_,shade_;
// Bones are blended as turns with their shifts, not as matrices, so an elbow
// or a twisted wrist keeps its thickness instead of pinching like a tube.
#define CARRY(name,from) void name(int y,out vec4 r,out vec4 d){ r=vec4(0.);d=vec4(0.);vec4 lead=vec4(0.); for(int i=0;i<4;i++){float w=share[i];if(w<.004)continue;int b=int(boneIn[i]*255.+.5)*2;vec4 q=texelFetch(from,ivec2(b,y),0),e=texelFetch(from,ivec2(b+1,y),0);if(i==0)lead=q;if(dot(q,lead)<0.)w=-w;r+=w*q;d+=w*e;} float l=1./length(r);r*=l;d*=l;}
CARRY(carryNow,herd)
CARRY(carryWas,herdWas)
vec3 turned(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 moved(vec4 r,vec4 d,vec3 v){return turned(r,v)+2.*(r.w*d.xyz-d.w*r.xyz+cross(r.xyz,d.xyz));}
void main(){
 int y=int(row+.5);vec3 v=at*texelFetch(herd,ivec2(47,y),0).x;vec4 r,d;carryNow(y,r,d);vec3 p=moved(r,d,v),o=p;nrm=turned(r,normalIn.xyz);tng=turned(r,tangentIn.xyz);
 if(pass<.5){vec4 r2,d2;carryWas(y,r2,d2);o=moved(r2,d2,v);}
 world=p+stood.xyz;gone=pass<.5?p-o+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;sewn=at;uv=uvIn;flip_=tangentIn.w;row_=row;shade_=normalIn.w;gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
