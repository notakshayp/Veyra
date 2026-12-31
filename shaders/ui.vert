// One instance per mark. Rectangles arrive in interface units, top left origin.
layout(location=0)in vec4 box;layout(location=1)in vec4 data;layout(location=2)in vec4 ink;
layout(location=3)in vec4 ink2;layout(location=4)in vec4 form;
uniform vec4 panel;
out vec2 at;out vec2 uv;
flat out vec4 b,d,tint,tint2,f;
void main(){
 vec2 c=vec2(gl_VertexID==1||gl_VertexID==4||gl_VertexID==5,gl_VertexID==2||gl_VertexID==3||gl_VertexID==5);
 float kind=mod(form.x,16.);
 // Room for soft edges, shadows and round line caps.
 float pad=kind==2.?form.z*2.2+abs(form.w):kind==0.||kind==9.?0.:kind==4.?form.y+2.:kind==11.?12.:2.;
 vec2 p=mix(box.xy-pad,box.xy+box.zw+pad,c);
 at=p;uv=kind==0.?mix(data.xy,data.zw,c):mix(data.xy,data.zw,(p-box.xy)/max(box.zw,vec2(1e-3)));
 // Handwriting on a tilted scrap turns about its own middle; lettering on the
 // map leans about its baseline instead.
 float turn=kind==0.&&form.y>5.?form.y-10.:kind==11.||kind==12.?form.w:0.;
 if(turn!=0.){vec2 m=box.xy+.5*box.zw,v=p-m;float co=cos(turn),si=sin(turn);p=m+vec2(co*v.x-si*v.y,si*v.x+co*v.y);}
 else if(kind==0.&&form.y<5.)p.x+=(form.w-p.y)*form.y;
 b=box;d=data;tint=ink;tint2=ink2;f=form;
 gl_Position=vec4(2.*p.x/panel.x-1.,1.-2.*p.y/panel.y,0.,1.);
}
