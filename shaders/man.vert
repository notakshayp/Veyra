// The soldier and the weapon in his hands, out in the world. Up to four bones
// carry each point, and the same bones a frame ago say how far it has moved.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;
uniform vec4 body[207],bodyWas[207];uniform vec4 stood,stoodWas; // where the bones are counted from, now and a frame ago; w of the first is 1 when the shadows were drawn a frame ago
out vec3 world,nrm,tng,gone,cast_,sewn;out vec2 uv;out float flip_,shelter;
void main(){
 vec3 p=vec3(0.),o=vec3(0.),n=vec3(0.),t=vec3(0.);vec4 v=vec4(at,1.);
 for(int i=0;i<4;i++){float w=share[i];if(w<.002)continue;int b=int(boneIn[i]*255.+.5)*3;vec4 a=body[b],c=body[b+1],d=body[b+2];
  p+=w*vec3(dot(a,v),dot(c,v),dot(d,v));o+=w*vec3(dot(bodyWas[b],v),dot(bodyWas[b+1],v),dot(bodyWas[b+2],v));
  n+=w*vec3(dot(a.xyz,normalIn.xyz),dot(c.xyz,normalIn.xyz),dot(d.xyz,normalIn.xyz));t+=w*vec3(dot(a.xyz,tangentIn.xyz),dot(c.xyz,tangentIn.xyz),dot(d.xyz,tangentIn.xyz));}
 world=p+stood.xyz;gone=p-o+(stood.xyz-stoodWas.xyz);nrm=n;tng=t;uv=uvIn;flip_=tangentIn.w;shelter=normalIn.w;
 sewn=at;cast_=world-gone*stood.w; // where the shadow map last saw this point
 gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
