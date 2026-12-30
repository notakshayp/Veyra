// The ruby: where it stands and how it glows lies in a row of `rows`.
layout(location=0)in vec3 at;layout(location=1)in vec4 normalIn;layout(location=6)in float row;
uniform sampler2D rows,rowsWas;uniform vec4 stood,stoodWas;
out vec3 world,nrm,gone,cast_,sewn;out float glow_,shade_,kind_;
void main(){
 int y=int(row+.5);vec4 a=texelFetch(rows,ivec2(0,y),0),b=texelFetch(rowsWas,ivec2(0,y),0);vec3 p=at+a.xyz;world=p+stood.xyz;gone=pass<.5?p-(at+b.xyz)+(stood.xyz-stoodWas.xyz):vec3(0.);cast_=world-gone*stood.w;sewn=at;nrm=normalIn.xyz;glow_=a.w;shade_=normalIn.w;kind_=row;
 gl_Position=project(world);gl_ClipDistance[0]=pass>.5&&pass<1.5?world.y-level+.02:1.;
}
