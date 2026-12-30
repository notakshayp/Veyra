// The dead. Every one's bones lie in a row of `herd`, and where they were a
// frame ago in the same row of `herdWas`, so one drawing can hold hundreds.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;layout(location=6)in float row;
uniform sampler2D herd,herdWas;uniform vec4 stood,stoodWas;
out vec3 world,nrm,tng,gone,cast_,sewn;out vec2 uv;out float flip_,row_;
void main(){
 vec3 p=vec3(0.),o=vec3(0.),n=vec3(0.),t=vec3(0.);vec4 v=vec4(at,1.);int y=int(row+.5);
 for(int i=0;i<4;i++){float w=share[i];if(w<.004)continue;int b=int(boneIn[i]*255.+.5)*3;vec4 a=texelFetch(herd,ivec2(b,y),0),c=texelFetch(herd,ivec2(b+1,y),0),d=texelFetch(herd,ivec2(b+2,y),0);
  p+=w*vec3(dot(a,v),dot(c,v),dot(d,v));n+=w*vec3(dot(a.xyz,normalIn.xyz),dot(c.xyz,normalIn.xyz),dot(d.xyz,normalIn.xyz));
  if(pass<.5){t+=w*vec3(dot(a.xyz,tangentIn.xyz),dot(c.xyz,tangentIn.xyz),dot(d.xyz,tangentIn.xyz));o+=w*vec3(dot(texelFetch(herdWas,ivec2(b,y),0),v),dot(texelFetch(herdWas,ivec2(b+1,y),0),v),dot(texelFetch(herdWas,ivec2(b+2,y),0),v));}}
 world=p+stood.xyz;gone=pass<.5?p-o+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;nrm=n;tng=t;sewn=at;uv=uvIn;flip_=tangentIn.w;row_=row;gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
