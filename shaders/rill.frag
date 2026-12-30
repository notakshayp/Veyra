// The stream above the cliff and the still water under it. run: metres down,
// metres across, speed, steepness. way.x: 0 main stream, 1 branch, 2 the lake
// under the hill, 3 the small pool. way.yz: which way it goes.
in vec3 world;in vec4 run;in vec3 way;out vec4 color;
uniform sampler2D behind,rawTex;uniform usampler2D noteTex;
vec3 lying(vec2 u,vec3 at){ivec2 i=clamp(ivec2(u/vec2(pixelX,pixelY)),ivec2(0),textureSize(rawTex,0)-1);return sunk(texelFetch(rawTex,i,0),texelFetch(noteTex,i,0),at).rgb;}
uniform vec4 fallHit[2],mirrorOn;uniform float spate;
float metres(vec2 p){return .150001/max(1.000015-(2.*textureLod(behind,p,0.).r-1.),1e-7);}
// Broken water has no ruling direction, unlike the swell of the open lake.
vec2 ripple(vec2 q,float k){return vec2(textureLod(grain,q*.13,k).r,textureLod(grain,q.yx*.13+.37,k).r)*3.4-2.04;}
void main(){
 if(pass>.5)discard;
 vec3 v=world-eye;float dist=length(v);v/=dist;float z=dot(world-eye,front),fp=dist*lens*2.*pixelY;
 bool pool=way.x>1.5;vec2 scr=gl_FragCoord.xy*vec2(pixelX,pixelY),dir=normalize(way.yz),q=vec2(dot(world.xz,vec2(-dir.y,dir.x)),dot(world.xz,dir));
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=5;
 if(!pool)q=vec2(run.y,run.x);
 float gap=max(0.,metres(scr)-z),deep=gap*abs(v.y)*1.15; // metres of water straight down
 float speed=run.z*mix(1.,spate,.6),steep=pool?0.:run.w;
 // Two copies of the pattern slide with the current and hand over in turn.
 float T=1.6,f0=fract(time/T),f1=fract(f0+.5),w=abs(f0*2.-1.);vec2 go=vec2(0.,speed*T);
 float lod=max(0.,log2(fp*256./1.4));
 #define layers(fun) mix(fun(q-go*(f0-.5),0.),fun(q-go*(f1-.5)+.37,1.),w)
 #define slope1(p,s) (ripple((p)/vec2(.42,1.15)+s*1.41,lod)*.8+ripple((p)/vec2(.17,.34)+s*2.27,lod+1.)*.5)
 vec2 g=layers(slope1)*(pool?.030+.06*smoothstep(0.,.3,speed):.075+.33*smoothstep(.02,.35,steep));
 if(pool)g+=.030*ripple(world.xz/3.7+time*vec2(.011,.017),lod-1.)+.018*ripple(world.zx/1.3-time*vec2(.03,.02),lod);
 vec2 wide=pool?vec2(-dir.y,dir.x)*g.x+dir*g.y:vec2(-dir.y,dir.x)*g.x+dir*g.y;
 // Rings spread from where the inner fall lands, broken and uneven.
 float churn=0.,near=1e3;
 if(pool){vec2 d=world.xz-fallHit[1].xz;float r=length(d*vec2(1.,1.1)),wob=textureLod(grain,world.xz/7.+time*.02,0.).r-.6;near=r+wob*1.7;
  churn=smoothstep(3.1,.7,near);float ph=near*5.2-time*7.5;wide+=normalize(d+1e-3)*(sin(ph)*.5+.3*sin(ph*1.73+wob*9.))*.17*exp(-near*.23)*smoothstep(.6,1.8,near)*(.45+1.2*textureLod(grain,world.xz/3.3-time*.05,0.).g);
  // And from every drop that lets go of the roof.
  for(int i=0;i<3;i++){float s=.33+.17*float(i);vec2 k=world.xz*s+float(i)*3.7,c=floor(k),o=fract(k)-.5-.55*(vec2(rnd(c),rnd(c+7.))-.5);float per=5.+9.*rnd(c+2.),age=fract(time/per+rnd(c+3.))*per,l=length(o)/s,x=l-age*.42;
   wide+=o/max(length(o),.01)*sin(x*42.)*exp(-abs(x)*13.)*exp(-age*1.3)*.20*step(.35,rnd(c+11.));}}
 vec3 N=normalize(vec3(-wide.x,1.,-wide.y));if(steep>0.)N=normalize(N+vec3(dir.x,0.,dir.y)*steep*.9);
 if(dot(N,v)>-.02)N=normalize(N-v*(dot(N,v)+.03));
 vec4 light_=hollowLight(world+vec3(0.,.8,0.));float sky=light_.x*1.72,under=1.-smoothstep(.30,.54,light_.x);
 vec3 L=lightVec(),sunny=solar()+vec3(.05,.08,.14)*(1.-daylight());
 float vis=smoothstep(.0005,.01,light_.x)*landShadow(vec3(world.x,max(world.y,h0(world.xz)+1.),world.z))*skyShade(world);if(vis>.01)vis*=shadow(world);
 vec3 ambientHere=(ambient()+sunny*sat(L.y)*.16*under)*mix(1.,sky,under);
 // Bed seen through the moving surface.
 vec2 bend=vec2(dot(vec3(wide.x,0.,wide.y),side),dot(vec3(wide.x,0.,wide.y),up))*.045*min(gap,1.5)/max(z*lens*.55,.35);
 vec2 at=scr+bend;float gz=metres(at)-z;if(gz<0.){at=scr;gz=gap;}
 vec3 bed=lying(at,world);
 vec3 absorb=pool?vec3(.52,.21,.19):vec3(.46,.20,.19);vec3 Tr=exp(-absorb*gz*1.25);
 vec3 body=mix(vec3(.010,.030,.030)*(ambientHere*1.2+sunny*vis*.35),bed*(1.+.25*vis*(caustic(world.xz*1.3,1.)-.6)*smoothstep(.05,.3,deep)),Tr);
 // What it mirrors: the camera below the lake if there is one, otherwise
 // the sky as far as the rock lets it through.
 vec3 R=reflect(v,N);R.y=abs(R.y)+.004;R=normalize(R);
 vec3 env=mix(horizon(R),ambient()*1.15,sat(R.y*1.4));
 vec4 a1=hollowLight(world+R*3.),a2=hollowLight(world+R*9.);float see=max(0.,a1.x+dot(a1.yzw,vec3(R.xy,-R.z)))*.5+max(0.,a2.x+dot(a2.yzw,vec3(R.xy,-R.z)))*.5;
 env*=mix(1.,see*.8,under);
 if(pool&&mirrorOn.y>.001&&abs(world.y-mirrorOn.x)<.1){
  vec3 ref=normalize(mix(v,R*vec3(1,-1,1),.6));vec2 tc=.5+vec2(dot(ref,seenSide)/aspect,dot(ref,seenUp))/(2.28*seenLens*max(.08,dot(seenFront,ref))),e=min(tc,1.-tc);
  env=mix(env,textureLod(mirrorTex,clamp(tc,.001,.999),.4+1.5*churn+min(2.,dist*.02)).rgb,smoothstep(0.,.06,min(e.x,e.y))*mirrorOn.y);
 }
 float c=sat(dot(-v,N)),F=.02+.98*pow(1.-c,5.);
 vec3 col=mix(body,env,F);
 vec3 H=normalize(L-v);float nh=sat(dot(N,H)),ro=pool?.004:.010,D=ro/(3.1416*sq(nh*nh*(ro-1.)+1.));
 col+=sunny*vis*min(D*.02/(4.*max(c,.1)),7.);
 // White water where it drops, squeezes past stones, or thins out over them.
 float foam=0.;
 #define web(p,s) (textureLod(foamMap,(p)/vec2(1.7,3.1)+s*.31,max(0.,lod-.6)).r*.62+textureLod(foamMap,(p).yx/1.13+s*.17,max(0.,lod)).r*.38)
 float t1=layers(web);
 float want=pool?churn*1.15+smoothstep(6.5,2.,near)*.42*smoothstep(.45,.7,textureLod(foamMap,world.xz/5.+time*.01,1.).b):smoothstep(.10,.55,steep)*.86+smoothstep(.9,2.6,speed)*.25+smoothstep(.22,.03,deep)*smoothstep(.5,1.4,speed)*.5;
 want*=mix(.85,1.15,sat(spate-.8));
 foam=smoothstep(1.02-want,1.38-want*.9,t1+.25*(textureLod(grain,q*.7-go.yx*0.,1.).r-.6))*smoothstep(0.,.25,want);
 vec3 tl,e=torchOn(world,tl);
 vec3 white=ambientHere*.80+sunny*vis*(.30+.45*sat(dot(N,L)))+e*.34*sat(dot(N,tl)*.7+.3);
 col=mix(col,white*mix(vec3(.80,.93,.96),vec3(.97),foam),foam*.88);
 if(e.r>0.){float g2=.004,th=sat(dot(N,normalize(tl-v))),d2=g2/(3.1416*sq(th*th*(g2-1.)+1.));col+=e*min(d2*.02/(4.*max(c,.12)),1.2)*(1.-foam);}
 // Thin at the edge: the wet stones show through.
 float edge=smoothstep(0.,pool?.05:.07,deep);
 col=mix(lying(scr,world),air(col,v,dist,world.y),edge);
 color=vec4(max(col,0.),1.);
}
