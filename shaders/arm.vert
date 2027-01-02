// The weapon and the arms that hold it. Points are carried by up to four bones
// and come out in the camera's own space: x right, y up, z towards the eye.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=2)in vec4 tangentIn;layout(location=3)in vec2 uvIn;layout(location=4)in vec4 boneIn;layout(location=5)in vec4 share;
uniform vec4 bones[207];uniform vec4 armLens; // x: tangent of half the width, y: of half the height, z: 1 when drawing for the sun, w: first bone of this piece
uniform vec4 sunX,sunY,sunZ; // the sun's own view of the weapon, a box about one arm long
out vec3 held,nrm,tng,sewn;out vec2 uv;out float flip_,sky_;
void main(){
 vec3 p=vec3(0.),n=vec3(0.),t=vec3(0.);
 if(armLens.w<0.){p=at;n=normalIn.xyz;t=tangentIn.xyz;}
 else for(int i=0;i<4;i++){float w=share[i];if(w<.002)continue;int b=(int(boneIn[i]*255.+.5)+int(armLens.w+.5))*3;vec4 a=bones[b],c=bones[b+1],d=bones[b+2];
  p+=w*vec3(dot(a,vec4(at,1.)),dot(c,vec4(at,1.)),dot(d,vec4(at,1.)));n+=w*vec3(dot(a.xyz,normalIn.xyz),dot(c.xyz,normalIn.xyz),dot(d.xyz,normalIn.xyz));t+=w*vec3(dot(a.xyz,tangentIn.xyz),dot(c.xyz,tangentIn.xyz),dot(d.xyz,tangentIn.xyz));}
 sewn=at;held=p;nrm=n;tng=t;uv=uvIn;flip_=tangentIn.w;sky_=normalIn.w;
 if(armLens.z>.5){vec4 q=vec4(p,1.);gl_Position=vec4(dot(sunX,q),dot(sunY,q),dot(sunZ,q),1.);}
 else if(armLens.w<0.)gl_Position=vec4(p.x/armLens.x,p.y/armLens.y,min(-p.z*1.0067-.0301,-p.z*.99999),-p.z);
 else gl_Position=vec4(p.x/armLens.x,p.y/armLens.y,-p.z*1.0067-.0301,-p.z); // near 1.5 cm, far 4.5 m
}
