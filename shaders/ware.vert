// Props: where each stands and which way round lies in a row of `rows`.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=3)in vec2 uvIn;layout(location=6)in float row;
uniform sampler2D rows,rowsWas;uniform vec4 stood,stoodWas;
out vec3 world,nrm,gone,cast_,sewn;out float glow_,shade_,kind_;out vec2 stuff_;
vec3 turned(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
void main(){
 int y=int(row+.5);vec4 a=texelFetch(rows,ivec2(0,y),0),b=texelFetch(rowsWas,ivec2(0,y),0),q=texelFetch(rows,ivec2(1,y),0),q2=texelFetch(rowsWas,ivec2(1,y),0);
 vec3 v=at;v.y*=texelFetch(rows,ivec2(2,y),0).x;vec3 p=turned(q,v)+a.xyz;world=p+stood.xyz;
 gone=pass<.5?p-(turned(q2,v)+b.xyz)+(stood.xyz-stoodWas.xyz):vec3(0.);if(row>4.5)gone=clamp(gone,-.9,.9);cast_=world-gone*stood.w;sewn=at;nrm=turned(q,normalIn.xyz);glow_=a.w;shade_=normalIn.w;kind_=row;stuff_=uvIn;
 gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
