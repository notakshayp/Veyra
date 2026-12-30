in vec3 world,glow;in vec4 flow;in vec2 local;in float alive;flat in float seed_;
uniform int kind,which;uniform sampler2D behind;uniform float spate;uniform vec4 fallHit[2];
out vec4 color;
float metres(vec2 p){return .150001/max(1.000015-(2.*textureLod(behind,p,0.).r-1.),1e-7);}
// White water: millions of small mirrors. Bright toward the sun from both
// sides, blue where only the sky finds it, black in the dark.
vec3 froth(vec3 p,vec3 v,float dense){
 vec4 l=hollowLight(p);vec3 L=lightVec(),dir=solar()+vec3(.05,.08,.14)*(1.-daylight());
 float open_=smoothstep(.0005,.01,l.x),lit=open_*landShadow(vec3(p.x,max(p.y,h0(p.xz)+1.),p.z))*skyShade(p);
 if(lit>.01)lit*=shadow(p);
 float to=dot(v,L);float phase=.30+.34*pow(sat(to),5.)*2.2*(1.-.6*dense)+.20*sat(-to);
 vec3 c=ambient()*(l.x*1.72)*.82+dir*lit*phase*1.25;
 vec3 tl,e=torchOn(p,tl);c+=e*(.30+.25*(1.-dense));
 return c*mix(vec3(.80,.93,.98),vec3(.97,.99,1.),dense);
}
void main(){
 vec3 v=world-eye;float dist=length(v);v/=dist;float z=dot(world-eye,front),a=0.,dense=.6;
 shadowTaps=4;shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 if(kind<3){
  float u=flow.x,t=flow.y,torn=flow.z,L=flow.w,fall=t-time*1.,x=u*(which==0?3.1:1.25);
  // No thread falls dead straight. They swing, cross and part.
  float sw=texture(grain,vec2(fall*.37+seed_*.13,x*.11+.4)).r-.6,sw2=texture(grain,vec2(fall*1.3+seed_*.21,x*.37)).g-.4;x+=(sw*1.5+sw2*.42)*smoothstep(.05,1.1,t+.35*torn);
  // The pattern belongs to the falling water. Because each part keeps
  // gaining speed, it is drawn out longer and longer on the way down.
  float w1=textureLod(grain,vec2(x*.071+seed_,fall*.13),0.).r-.6,w2=texture(grain,vec2(x*.23+seed_*.7+w1*.3,fall*.31)).r;
  float strandy=texture(grain,vec2(x*.93+seed_+.25*w1,fall*.22+.1*w2)).g,fine=texture(grain,vec2(x*2.7+.3*w1,fall*.52)).b;
  // Clumps lead with a dense head and trail a veil.
  float lane=floor(x*1.9+3.*w1),r=rnd(vec2(lane,seed_)),beat=fract(fall*(.95+.5*r)+r*7.+1.3*w2);
  float comet=beat*beat*smoothstep(1.,.90,beat);
  float supply=(.36+.64*smoothstep(1.02,.35,abs(u)))*(.80+.9*(texture(grain,vec2(x*.13+seed_*.3,time*.021)).r-.6)+.45*w1)*spate;
  float b=smoothstep(.10,.95,torn+.14*t);
  float body=supply*(1.10-.34*b)+.55*(strandy-.40)+.45*(w2-.6)+(comet-.30)*.85*b;
  float hole=mix(.10,.62,b)+.10*L;
  a=smoothstep(hole-.06,hole+.40+.18*b,body+.22*(fine-.5));
  a*=smoothstep(1.,.72,abs(u)+.35*(strandy-.4)+.10*w1*4.)*smoothstep(1.35,.55,torn-.45)*alive*alive;
  a*=mix(.60,.80,smoothstep(.05,.5,t))*(kind==1?1.:.72);
  dense=sat(body*.8+.25*comet*b);
  // Over the lip it is still a sheet of clear water bending over the edge.
  float glass=smoothstep(.34,.06,t);a=mix(a,(.05+.30*smoothstep(.50,.80,strandy+.35*w2-.1))*smoothstep(1.,.80,abs(u))*smoothstep(-.01,.05,t),glass);dense=mix(dense,.10+.5*smoothstep(.62,.8,strandy+.3*w2),glass);
  a*=smoothstep(0.,.35,metres(gl_FragCoord.xy*vec2(pixelX,pixelY))-z);
 }else if(kind==3){
  float r=dot(local,local);if(r>1.)discard;
  if(flow.x>.5){
   // Every drop has its own place, size and length inside the handful.
   float fp=dist*lens*2.*pixelY,got=0.;
   for(int i=0;i<2;i++){vec2 q=local*(i==0?vec2(7.,3.4):vec2(12.,6.))+seed_*vec2(61.,37.)+float(i)*3.7,c=floor(q),f=q-c;vec2 k=vec2(rnd(c),rnd(c+17.3));float s=rnd(c+31.7);
    vec2 d=(f-.25-.5*k)/vec2(.045+.05*s,.10+.20*s);got+=step(.38,s)*smoothstep(1.,.15,length(d));}
   // Further off the drops run together into a torn veil: a dense head going
   // first and a tail of threads drawn out behind it.
   float y=.5+.5*local.y,wide_=flow.w*.42,s1=textureLod(grain,vec2(local.x*wide_+seed_*9.1,y*wide_*.55+seed_*3.),0.).r,s2=textureLod(grain,vec2(local.x*wide_*2.9+seed_*5.3+.06*s1,y*wide_*.8+seed_),0.).g;
   float veil=smoothstep(.40,.78,s1*.62+s2*.55+.22*y-.20*abs(local.x)-.05)*sq(1.-local.x*local.x)*y*smoothstep(1.,.72,y);
   a=mix((1.-r)*(1.-r)*got*.85,.34*veil,smoothstep(.0025,.011,fp));
  }else a=(1.-local.x*local.x)*(1.-local.y*local.y)*.55*alive;
  a*=smoothstep(.5,2.5,z);
  a*=smoothstep(0.,.10,flow.y)*spate;dense=flow.x>.5?.55:.85;
  a*=mix(1.,.45,smoothstep(25.,120.,dist));
 }else{
  float r=dot(local,local);if(r>1.)discard;
  // Torn by its own draught: only the thick parts of the noise survive, and
  // the outline of the card never does.
  vec2 q=local*flow.z+vec2(seed_*5.,-time*.35);
  float n1=textureLod(grain,q*.043,0.).r,n2=textureLod(grain,q.yx*.107+vec2(time*.017,0.),0.).r,n3=textureLod(grain,q*.31+seed_*.3,0.).g;
  a=sq(1.-r)*(1.-r)*smoothstep(.50,.86,n1*.62+n2*.38+.35*(n3-.4)+.10*(1.-r))*sin(3.1416*pow(flow.x,.45))*.17*spate*(which==0?1.:.7);
  a*=smoothstep(0.,1.4,metres(gl_FragCoord.xy*vec2(pixelX,pixelY))-z)*smoothstep(.6,3.2,z);dense=.1;
 }
 if(a<.003)discard;
 vec3 c=glow;if(kind<3)c=froth(world,v,dense);if(kind<3)c*=(.62+.5*dense)*(1.-.45*smoothstep(.34,.06,flow.y));
 color=vec4(air(c,v,dist,world.y)*a,a);
}
