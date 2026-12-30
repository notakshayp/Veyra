// Dead skin, torn cloth, matted hair and blood, in the light of the island.
in vec3 world,nrm,tng,gone,cast_,sewn,fit;in vec2 uv;in float flip_,row_,shade_,raw_;out vec4 color;
uniform sampler2D skinA,skinN,herd;uniform vec4 herdIs; // x: 1 for hair, which has holes; y: 1 far away, where wounds and slopes no longer show; z: which of the seven
void main(){
 // Hands, loose fragments and collapsing bodies can sweep behind the muzzle.
 if(pass<.5 && dot(world-eye,world-eye)<.038)discard;
 vec4 a4=texture(skinA,uv);if(herdIs.x>.5&&a4.a<.42)discard;if(pass>1.5){color=vec4(0.);return;}
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 int y=int(row_+.5);vec4 about=texelFetch(herd,ivec2(42,y),0); // how this one was dyed: shade of the clothes, paleness, grime, how long dead
 vec4 n4=texture(skinN,uv);vec3 flat_=cross(dFdx(world),dFdy(world));if(dot(flat_,world-eye)>0.)flat_=-flat_;vec3 face=nrm+flat_*(.02/max(length(flat_),1e-7));face/=max(length(face),1e-3); // a corner where many faces meet may have no direction of its own
 vec3 N=face,base=pow(a4.rgb,vec3(2.2));float rough=n4.z,gloss_=0.,stain=0.;
 if(herdIs.y<.5){vec3 n;n.xy=n4.xy*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));vec3 T=tng-N*dot(tng,N);float t2=dot(T,T);if(t2>1e-5){T/=sqrt(t2);vec3 B=cross(N,T)*(flip_<0.?-1.:1.);N=normalize(T*n.x+B*n.y+N*n.z);}}
 // Clothes come in other colours; skin only pales. The atlas keeps them apart.
 bool cloth=herdIs.x<.5&&(herdIs.z<2.5?uv.x>.5&&uv.y<.5:sewn.y<1.45&&abs(sewn.x)<.62&&sewn.y>.12);float l=dot(base,vec3(.2126,.7152,.0722));
 if(cloth){
  // The two clothing islands have independent dyes. Keep folds and old stains.
  bool shirt=uv.x<.75;
  vec4 wear=texelFetch(herd,ivec2(55,y),0);
  float h=shirt?about.x:about.y,w=wear.z;
  vec3 dye=shirt?(h<.125?vec3(.29,.61,1.):h<.25?vec3(.57,.72,.31):h<.375?vec3(1.28,.51,.18):h<.50?vec3(.39,.28,.23):h<.625?vec3(1.36,1.28,1.14):h<.75?vec3(.90,.21,.17):h<.875?vec3(.18,.64,.59):vec3(.22,.26,.32)):
    (h<.27?vec3(.23,.36,.58):h<.5?vec3(.38,.38,.23):h<.72?vec3(.74,.61,.42):h<.89?vec3(.19,.19,.22):vec3(.33,.51,.62));
  float dark=.77+.40*fract(about.z*4.3+h);
  float red=smoothstep(.025,.12,base.r-1.55*max(base.g,base.b));
  // Cut patterns in bind space. Large panels survive every LOD. Fade
  // fine checks with pixel footprint to prevent shimmer while running.
  if(shirt){
   vec2 p=sewn.xy*(6.+floor(about.z*4.))+about.xy;
   float details=1.-smoothstep(.14,.58,max(fwidth(p.x),fwidth(p.y)));
   float yoke=smoothstep(1.365,1.39,sewn.y-.27*abs(sewn.x));
   float sleeve=smoothstep(.19,.21,abs(sewn.x)+.33*max(0.,sewn.y-1.26));
   float stripe=1.-smoothstep(.036,.043,abs(sewn.y-1.295));
   if(w<.16)dye=mix(dye,dye*.24,sleeve);
   else if(w<.32)dye=mix(dye,vec3(1.10,1.04,.87),stripe*.79);
   else if(w<.50)dye=mix(dye,vec3(.15,.19,.235),yoke*.79);
   else if(w<.68){
    vec2 grid=smoothstep(vec2(.21),vec2(.25),abs(fract(p)-.5));
    dye*=1.-.40*(grid.x+grid.y)*details;
   }else if(w<.84){
    float band=smoothstep(.20,.27,abs(fract(p.y)-.5));
    dye=mix(dye,vec3(.16,.14,.12),.59*band*details);
   }
  }
  base=mix(mix(base,clamp(l,.012,.47)*dye*dark,.925),base*.76,red);
  rough=mix(rough,.91,.69*(1.-red));
 }
 else if(herdIs.x<.5){vec4 tone=texelFetch(herd,ivec2(54,y),0),mess=texelFetch(herd,ivec2(55,y),0);float red=clamp((base.r-1.7*max(base.g,base.b))*12.,0.,1.);base=mix(base,mix(l*vec3(1.1,.98,.92),base,.46)*tone.rgb,mess.w*(1.-red*.78));
  if(herdIs.y<.5){float n=lump(sewn*8.+about.w*61.)*.65+lump(sewn*23.+about.x*37.)*.35,gone_=smoothstep(.74-.26*tone.a,.84-.26*tone.a,n)*step(.01,tone.a);base=mix(base,mix(vec3(.030,.020,.014),vec3(.075,.018,.012),smoothstep(.45,.7,lump(sewn*51.))),gone_*.57);rough=mix(rough,.42,gone_); // where it has begun to rot
  float hy=sewn.y-texelFetch(herd,ivec2(52,y),0).z,dripping=lump(vec3(sewn.x*70.,sewn.y*9.,3.+about.w*20.)),mouth=smoothstep(.10,.02,hy)*smoothstep(-.16,-.02,hy)*smoothstep(.0,.05,sewn.z)*smoothstep(.10,.04,abs(sewn.x))*smoothstep(.62,.40,dripping),hands=smoothstep(.52,.74,abs(sewn.x)+.16*(n-.5));float bl=sat(max(mouth*mess.x,hands*mess.y*smoothstep(.34,.52,n)));base=mix(base,vec3(.060,.0045,.0035),bl*.76);rough=mix(rough,.40,bl);}}
 else{float h=texelFetch(herd,ivec2(47,y),0).z;vec3 tint=h<.42?vec3(.55):h<.62?vec3(1.5,1.05,.72):h<.74?vec3(1.5,1.12,.62):h<.86?vec3(4.6,3.6,2.1):vec3(4.2,4.1,4.);base=min(vec3(.30),l*tint+vec3(.003));}
 base*=mix(.45,1.,shade_);if(herdIs.y<.5){float dirt=smoothstep(.42,.75,lump(sewn*vec3(6.,4.,6.)+about.w*40.))*(.35+.55*smoothstep(1.1,.1,sewn.y));base=mix(base,vec3(.050,.038,.026)*(.6+l*2.),dirt*about.z);}
 if(herdIs.y<.5&&dot(world-eye,world-eye)<25.){
  float nearSkin=1.-smoothstep(1.5,5.,length(world-eye));
  float grain_=lump(sewn*vec3(225.,295.,222.));
  float fold=lump(sewn*vec3(67.,181.,61.)+grain_*.6);
  float pores=(grain_-.5)*nearSkin;
  float finish=herdIs.x>.5?.66:cloth?mix(.77,.95,fold):clamp(.48+.24*pores+.15*fold,.39,.83);
  rough=mix(rough,finish,nearSkin*.78);
  base*=1.+pores*.19-(1.-fold)*.12*(1.-shade_);
  N=normalize(N+(tng*pores+cross(N,tng)*(fold-.5)*nearSkin)*(cloth?.16:.10));
 }
 // Where rounds went in.
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(43+i,y),0);if(w.w<=0.)break;vec3 d=fit-w.xyz;float r=length(d)/w.w+.45*(lump(sewn*46.+float(i)*7.)-.5),run=length(vec3(d.x,max(0.,d.y),d.z))/w.w+max(0.,-d.y)/w.w*.28+.7*(lump(sewn*vec3(60.,9.,60.))-.5);
   float in_=1.-smoothstep(.28,.42,r),wet_=1.-smoothstep(.75,1.25,min(r,run));base=mix(base,vec3(.046,.0035,.003),wet_*.88);float fibers=lump(fit*vec3(193.,94.,153.));
   float torn=1.-smoothstep(.36,.50,r+.32*(fibers-.5)),lip=torn*(1.-in_);
   base=mix(base,vec3(.125,.010,.007)*(.32+fibers),torn);
   base=mix(base,vec3(.007,.0006,.0004),in_*.96);
   N=normalize(N+(d/max(length(d),.001))*(lip*.48-in_*.37));stain=max(stain,wet_);rough=mix(rough,.57+.22*fibers,wet_);}
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(59+i,y),0);if(w.w<=0.)break;vec3 d=fit-w.xyz;float r=length(d)/w.w,run=length(vec3(d.x,max(0.,d.y),d.z))/w.w+max(0.,-d.y)/w.w*.22,spot=lump(fit*vec3(88.,70.,88.)+float(i)*13.),drip=lump(fit*vec3(74.,7.,74.)+float(i)*3.);
   float a=sat(smoothstep(.30,.42,spot-.42*r+.24)+smoothstep(.52,.62,drip-.30*run+.16)*step(run,1.6)*step(d.y,.02))*(1.-smoothstep(1.2,1.9,min(r,run)));base=mix(base,vec3(.062,.0042,.0036),a*.93);stain=max(stain,a);rough=mix(rough,.73,a);} // what came from others
 if(raw_>.01){float m=smoothstep(.02,.4,raw_);base=mix(base,mix(vec3(.085,.006,.006),vec3(.20,.075,.055),smoothstep(.60,.8,lump(fit*vec3(120.,55.,120.)))),m);float bone=smoothstep(.48,.75,raw_+.33*(lump(fit*68.)-.5));
  base=mix(base,vec3(.33,.205,.125),bone);rough=mix(rough,mix(.58,.74,bone),m);}
 base=min(base,vec3(.46));rough=clamp(rough,.19,1.);vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v;if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(N.y+.5));w*=1.-stain;base*=mix(1.,cloth?.5:.78,w);rough=mix(rough,rough*(cloth?.82:.51)+.05,w);}
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=dist>14.?3:5;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.2?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);vis*=clamp(shade_*1.02,0.,1.);
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),r2=rough*rough,q=r2*r2,d=nh*nh*(q-1.)+1.,k=(rough+1.);k=k*k*.125;float n1=sat(nl),G=n1*nv/((n1*(1.-k)+k)*(nv*(1.-k)+k)),F=.04+.96*pow(1.-sat(dot(V,H)),5.);
 vec3 direct=(base*n1+vec3(q/(3.14159*d*d)*3.14159*G*F/max(4.*n1*nv,.02))*n1)*dir*vis;if(!cloth&&herdIs.x<.5)direct+=base*vec3(.24,.07,.04)*dir*vis*sat(.32-abs(nl-.04));
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open),low=mix(.45,1.,smoothstep(.0,.9,sewn.y))*clamp(shade_*1.02,0.,1.); // legs stand among grass and other legs
 vec3 R=reflect(v,N),soft=(base*amb*low+mix(ambient()*.35,mix(horizon(R),ambient()*1.2,.5),smoothstep(-.3,.3,R.y))*(.04+.35*pow(1.-nv,5.)*(1.-rough))*(1.-rough*.6)*low)*inside;
 if(torchAt.w>.003){vec3 l2,e=torchOn(world,l2);soft+=e*(base*sat(dot(N,l2))+pow(sat(dot(N,normalize(l2+V))),mix(60.,8.,rough))*.10*(1.-rough));}
 if(abs(flashAt.w)>.001){vec3 l2,e=flashOn(world,l2);soft+=e*(base*sat(dot(N,l2))+pow(sat(dot(N,normalize(l2+V))),24.)*.08*(1.-rough));}
 const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
