// Five connected strips make up each side, from the tail to the outer wing.
uniform vec4 thermal;
out vec3 world;
out float plumage;
void main(){
 float id=float(gl_InstanceID);
 vec3 k=vec3(rnd(thermal.xz+id),rnd(thermal.zx-id),rnd(thermal.xz*.017+id));
 float radius=thermal.w+10.*(k.x-.5);
 float t=time*(7.8+2.5*k.y)/radius+id*1.03+k.z*.59;
 vec3 tangent=vec3(-sin(t),0.,cos(t)),outward=vec3(cos(t),0.,sin(t));
 vec3 centre=thermal.xyz+radius*outward+vec3(0,9.*k.z+3.1*sin(t*.72+id),0);
 float bank=.26+.14*sin(t*1.8);
 vec3 span=outward*cos(bank)+vec3(0,sin(bank),0),vertical=cross(tangent,span);
 int j=gl_VertexID%6;
 int rib=(gl_VertexID%30)/6+((j==1||j==4||j==5)?1:0);
 float halfWing=gl_VertexID<30?-1.:1.;
 bool leading=j==2||j==3||j==5;
 const float extent[6]=float[6](0.,.061,.13,.43,.68,.91);
 const float frontEdge[6]=float[6](.32,.17,.095,.16,.086,-.13);
 const float trailing[6]=float[6](-.43,-.39,-.16,-.087,-.12,-.155);
 float h=extent[rib];
 float beat=smoothstep(.43,.88,sin(time*1.07+k.z*44.));
 float theta=.13+beat*.69*sin(time*18.+id*5.-h*1.13);
 float arc=h*sin(theta)-.66*max(0.,h-.43);
 float scale=(.89+k.x*.22)*smoothstep(-.10,.09,sun.y)*(1.-smoothstep(.42,.85,rain));
 world=centre+scale*(span*h*halfWing*cos(theta)+vertical*arc+tangent*(leading?frontEdge[rib]:trailing[rib]));
 plumage=(1.-smoothstep(.46,.81,h))*(thermal.y>240.?.09:.73);
 gl_Position=project(world);
}
