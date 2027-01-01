// The mark in a holographic sight stands far away: it stays on the target
// however the glass moves, and is only seen through the window.
uniform float contactView;
in vec2 uv;out vec4 color;uniform vec4 glassAt[4],armLens;uniform vec4 markIs; // corner, right, up of the window; the way the bore points. markIs: brightness, kind
void main(){
 vec2 q=uv*2.-1.;vec3 d=vec3(q.x*armLens.x,q.y*armLens.y,-1.),n=normalize(cross(glassAt[1].xyz,glassAt[2].xyz));float t=dot(glassAt[0].xyz,n)/dot(d,n);if(t<=0.)discard;
 vec3 h=d*t-glassAt[0].xyz;vec2 w=vec2(dot(h,glassAt[1].xyz)/dot(glassAt[1].xyz,glassAt[1].xyz),dot(h,glassAt[2].xyz)/dot(glassAt[2].xyz,glassAt[2].xyz));if(max(abs(w.x),abs(w.y))>1.)discard;
 if(contactView>.002){
  float raw=textureLod(depthTex,uv,0.).r;
  if(.150001/max(1.000015-(2.*raw-1.),1e-7)+.035<t)discard;
 }
 vec3 f=normalize(glassAt[3].xyz),r=normalize(cross(f,vec3(0.,1.,0.))),u=cross(r,f);vec3 e=normalize(d);vec2 a=vec2(dot(e,r),dot(e,u))/max(dot(e,f),.01);
 float px=2.*armLens.y*pixelY*.75,R=length(a),ring=smoothstep(px*1.1,px*.2,abs(R-.0098)-.00035),dot_=smoothstep(px*1.2,0.,R-.00075),tick=0.;
 for(int i=0;i<4;i++){vec2 k=i<2?a:a.yx;float s=(i&1)==0?1.:-1.;tick=max(tick,smoothstep(px*1.1,px*.2,abs(k.x)-.00035)*step(.0098,k.y*s)*step(k.y*s,.0128));}
 float edge=smoothstep(1.,.86,max(abs(w.x),abs(w.y))),m=max(max(ring*.33,dot_),tick*.65)*edge;vec3 c=vec3(1.,.030,.012)*m*markIs.x;m*=smoothstep(0.,.68,markIs.x);float tintA=.035*edge;float a_=max(tintA,min(1.,m)*.85);color=vec4(c+vec3(.02,.05,.05)*tintA,a_);
}
