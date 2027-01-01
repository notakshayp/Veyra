// Half-resolution ambient occlusion (ground-truth horizon integral) and a
// short march towards the sun for contact shadows. Each frame rotates the
// samples; the temporal resolve averages them away.
uniform vec4 geo;
in vec2 uv;out vec4 color;
float viewZ(vec2 p){return .150001/max(1.000015-(2.*textureLod(depthTex,p,0.).r-1.),1e-7);}
vec3 viewPos(vec2 p){float z=viewZ(p);vec2 n=p*2.-1.-geo.xy;return vec3(n*vec2(aspect,1.)*lens*z,z);}
void main(){
 vec2 px=vec2(pixelX,pixelY);
 vec2 at=(floor(uv/px)+.5)*px;
 vec3 P=viewPos(at);
 if(P.z>420.){color=vec4(1.,1.,P.z,0.);return;}
 vec3 l=P-viewPos(at-vec2(px.x,0)),r=viewPos(at+vec2(px.x,0))-P,b=P-viewPos(at-vec2(0,px.y)),t=viewPos(at+vec2(0,px.y))-P;
 vec3 N=normalize(cross(abs(l.z)<abs(r.z)?l:r,abs(b.z)<abs(t.z)?b:t));
 vec3 V=-normalize(P);if(dot(N,V)<0.)N=-N;
 float n1=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*mod(frameId,64.),vec2(.06711056,.00583715))));
 float n2=fract(rnd(gl_FragCoord.xy)+frameId*.61803399);
 // Two scales in one sweep: blades and pebbles close in, boulders and
 // crowns further out.
 float reach=mix(.5,2.6,smoothstep(1.,14.,P.z))+P.z*.012;
 float rad=clamp(reach/(P.z*lens*2.),6.*px.y,.24);
 float vis=0.;
 for(int s=0;s<2;s++){
  float phi=(float(s)+n1)*1.5707963;
  vec2 o=vec2(cos(phi),sin(phi));
  vec3 D=vec3(o,0.),T=normalize(D-V*dot(D,V)),S=cross(D,V);S=normalize(S);
  vec3 pn=N-S*dot(N,S);float pl=max(length(pn),1e-4);
  float g=sign(dot(pn,T))*acos(clamp(dot(pn,V)/pl,-1.,1.));
  vec2 h=vec2(-1.);
  for(int k=0;k<4;k++){
   float f=(float(k)+n2)/4.;f=f*f+.012;
   vec2 q=o*rad*f*vec2(1./aspect,1.);
   for(int e=0;e<2;e++){
    vec3 d=viewPos(at+(e==0?-q:q))-P;float len2=dot(d,d);
    float c=dot(d,V)/sqrt(max(len2,1e-8));
    // Thin leaves should not shade like solid walls behind them.
    c=mix(c,-1.,smoothstep(.35,1.,sqrt(len2)/reach));
    h[e]=c>h[e]?c:mix(h[e],c,.12);
   }
  }
  vec2 a=vec2(-acos(h.x),acos(h.y));
  a=g+clamp(a-g,vec2(-1.5707963),vec2(1.5707963));
  vec2 arc=-cos(2.*a-g)+cos(g)+2.*a*sin(g);
  vis+=pl*.25*(arc.x+arc.y);
 }
 vis=clamp(vis*.5,0.,1.);
 float fade=1.-smoothstep(130.,420.,P.z);
 // Contact shadow. Small shapes meet the ground instead of floating.
 float lit=1.;
 vec3 L=lightVec(),lv=vec3(dot(L,side),dot(L,up),dot(L,front));
 if(P.z<90.&&L.y>.02){
  float reachS=.14+.022*P.z;vec3 q=P+N*(.004+.0018*P.z);
  for(int k=0;k<6;k++){
   vec3 s=q+lv*reachS*pow((float(k)+.3+n2)/6.,1.4);if(s.z<.08)break;
   vec2 u=(s.xy/(s.z*lens*vec2(aspect,1.))+geo.xy)*.5+.5;
   if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.))))break;
   float dz=s.z-viewZ(u);
   if(dz>.0025*P.z+.003&&dz<.10+.03*P.z){lit=smoothstep(.55,1.,float(k)/6.)*.6;break;}
  }
  lit=mix(lit,1.,smoothstep(45.,90.,P.z));
 }
 // Integrate sunlight through the canopy using the first shadow cascade.
 // One stratified pair at half resolution, filtered together with contact AO.
 float shafts=0.;
 if(geo.z>.01&&quality>.5&&sun.y>.07&&clouds<.83&&P.z>1.&&dive.w<.5&&drawn<.5){
  vec3 ray=normalize(front*P.z+side*P.x+up*P.y);
  float span=min(22.,length(P));
  vec3 begin=shpos(eye,0),travel=shpos(eye+ray*span,0)-begin;
  float litAir=0.;
  for(int k=0;k<2;k++){
   vec3 q=begin+travel*((float(k)+n2)*.5);
   float keep=1.-smoothstep(.83,.985,max(abs(q.x),abs(q.y)));
   vec2 at_=vec2((clamp(q.x,-.99,.99)+1.)*.125,sat(.5+.5*q.y));
   float depth=textureLod(shadows,at_,0.).r;
   litAir+=keep*step(.5+.5*q.z,depth);
  }
  float forward_=sat(dot(ray,sun));
  shafts=litAir*span*(.00026+.0014*sq(sq(forward_)))*geo.z*
   smoothstep(.07,.28,sun.y)*(1.-smoothstep(.17,.83,clouds))*smoothr(420.,185.,P.z);
 }
 color=vec4(mix(1.,vis,fade),lit,P.z,shafts);
}
