// Dead skin, torn cloth, matted hair and blood, in the light of the island.
in vec3 world,nrm,tng,gone,cast_,sewn,fit;in vec2 uv;in float flip_,row_,shade_,raw_;out vec4 color;
uniform sampler2D skinA,skinN,herd;uniform vec4 herdEye,herdIs; // w: 1 for whole, real people. Otherwise x: 1 for hair, which has holes; y: 1 far away, where wounds and slopes no longer show; z: which of the seven
// The grain atlas stores independent random samples in alpha. Interpolate
// two adjacent, offset slices in bind space. The GPU supplies XY bilinear
// filtering, so an eight-corner cubic field costs two texture reads.
float tissue(vec3 p){
 vec3 cell=floor(p),f=p-cell;
 f=f*f*(3.-2.*f);
 vec2 stride_=vec2(37.,139.);
 vec2 q=cell.xy+stride_*cell.z+f.xy+.5;
 return mix(textureLod(grain,q/512.,0.).a,textureLod(grain,(q+stride_)/512.,0.).a,f.z);
}
void main(){
 // Hands, loose fragments and collapsing bodies can sweep behind the muzzle.
 if(pass<.5 && dot(world-eye,world-eye)<.0081)discard;
 // Only hair casts an alpha-tested silhouette.
 if(pass>1.5&&herdIs.x<.5){color=vec4(0.);return;}
 // UV tiles outside the source atlas hold shape coordinates for
 // the new close-only meshes. They have no painted alpha or normal.
 bool strandMesh=herdIs.x>.5&&uv.x>=4.;
 bool sling=herdIs.x<.5&&uv.x>=8.;
 bool dental=herdIs.x<.5&&uv.x>=2.&&!sling;
 vec4 a4=texture(skinA,uv,herdIs.x<.5&&herdIs.y<.5?surfaceBias:0.);vec3 crisp_=a4.rgb;if(drawn>.5&&herdIs.x<.5)a4=vec4(texture(skinA,uv,3.2).rgb,a4.a);if(strandMesh)a4=vec4(vec3(.21*uv.y),1.);
 if(sling)a4=vec4(.21,.18,.16,1.);
 if(dental)a4=vec4(.18,.057,.043,0.);
 if(herdIs.x>.5&&a4.a<.42)discard;if(pass>1.5){color=vec4(0.);return;}
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 int y=int(row_+.5);vec4 about=texelFetch(herd,ivec2(42,y),0); // how this one was dyed: shade of the clothes, paleness, grime, how long dead
 vec4 n4=texture(skinN,uv);if(dental||strandMesh||sling)n4=vec4(.5,.5,.54,1.);vec3 flat_=cross(dFdx(world),dFdy(world));if(dot(flat_,world-eye)>0.)flat_=-flat_;vec3 face=nrm+flat_*(.02/max(length(flat_),1e-7));face/=max(length(face),1e-3); // a corner where many faces meet may have no direction of its own
 vec3 N=face,base=pow(a4.rgb,vec3(2.2));float enamel=0.,throat=0.,tearFilm=0.,rough=n4.z,gloss_=0.,stain=0.,hole_=0.;
 if(herdIs.y<.5&&drawn<.5){vec3 n;n.xy=(n4.xy*2.-1.)*(herdIs.w>.5?1.13:1.);n.xy*=min(1.,.93/max(length(n.xy),1e-3));n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));vec3 T=tng-N*dot(tng,N);float t2=dot(T,T);if(t2>1e-5){T/=sqrt(t2);vec3 B=cross(N,T)*(flip_<0.?-1.:1.);N=normalize(T*n.x+B*n.y+N*n.z);}}
 vec4 person=texelFetch(herd,ivec2(47,y),0);float over=sewn.y-texelFetch(herd,ivec2(52,y),0).z;
 // Clothes come in other colours; skin only pales. The atlas keeps them apart.
 bool human_=herdIs.w>.5,cloth=herdIs.x<.5&&(human_?a4.a>.5:herdIs.z<2.5?uv.x>.5&&uv.y<.5:sewn.y<1.45&&abs(sewn.x)<.62&&sewn.y>.12);float l=dot(base,vec3(.2126,.7152,.0722));
 if(sling){
  // Fibre and double edge seam. Suppress subpixel weave before it crawls.
  float u=abs(uv.x-8.5),v=uv.y;
  float thread=1.-smoothstep(.0009,.0038,fwidth(v));
  float seam=(1.-smoothstep(.009,.041,abs(u-.36)))*thread;
  float stitch=smoothstep(.15,.48,abs(fract(v*122.)-.5));
  float weft=sin(v*1160.+u*12.)*thread;
  float weather=tissue(sewn*vec3(24.,13.,17.)+about.z*13.);
  base=mix(vec3(.017,.014,.012),vec3(.095,.071,.047),weather*weather);
  base*=.75+.17*weft+.33*smoothstep(.36,.47,u);
  base+=vec3(.113,.084,.049)*seam*stitch;
  rough=.81;
 }else if(cloth&&human_){ // their own clothes, months out of doors: colour gone, some of them another colour
  vec4 wear=texelFetch(herd,ivec2(55,y),0);float w=wear.z,h=about.x*7.99,part=smoothstep(-.02,.02,sewn.y-texelFetch(herd,ivec2(52,y),0).x-.03);
  // Two people with the same face should not have dressed from the same drawer:
  // top and trousers are dyed apart, and a third of them keep what they had on.
  vec3 top_=h<1.?vec3(.42,.62,1.10):h<2.?vec3(.66,.78,.46):h<3.?vec3(1.12,.76,.46):h<4.?vec3(.62,.50,.44):h<5.?vec3(1.36,1.28,1.12):h<6.?vec3(.98,.34,.27):h<7.?vec3(.42,.74,.70):vec3(.34,.37,.44);
  float h2=about.y*5.;vec3 low_=h2<1.?vec3(.44,.56,.86):h2<2.?vec3(.86,.74,.54):h2<3.?vec3(.40,.40,.42):h2<4.?vec3(.58,.60,.44):vec3(.62,.48,.38);
  float lc=l*mix(.55,1.,fract(w*7.3))*mix(1.,.62,smoothstep(.10,.45,l))+.010;base=mix(base,lc*mix(low_,top_,part),mix(step(.42,fract(w*3.7)),step(.34,w),part)*.86);rough=max(rough,.78);
  // Torn where they have been through wire and thorn: skin and blood show, the edge is dark.
  if(herdIs.y<.5){float bend_=tissue(sewn*vec3(6.,5.,6.)+about.w*31.)*2.6,tr=tissue(vec3(sewn.x*9.+bend_,sewn.y*27.+bend_*1.7,sewn.z*9.)+about.w*53.)*.58+tissue(sewn*vec3(47.,83.,47.)+about.z*17.)*.24+tissue(sewn*vec3(4.,3.,4.)+about.w*11.)*.26,cut_=.835-.05*about.z,open_=smoothstep(cut_,cut_+.012,tr),edge=smoothstep(cut_-.030,cut_,tr)*(1.-open_);
   base=mix(base,base*.35,edge);if(open_>.5){vec4 tone=texelFetch(herd,ivec2(54,y),0);base=mix(vec3(.105,.074,.060),vec3(.052,.006,.005),smoothstep(.34,.56,tissue(sewn*vec3(61.,44.,61.))));rough=.46;cloth=false;}}
 }
 else if(cloth){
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
 else if(herdIs.x<.5){
  if(!human_&&herdIs.z<2.5&&over>.085){float capped=(1.-smoothstep(.030,.075,l))*smoothstep(.085,.115,over+.018*tissue(sewn*40.));float shorn=tissue(sewn*vec3(410.,390.,410.)),thin_=person.y>.5?smoothstep(.42,.60,tissue(sewn*vec3(9.,7.,9.)+about.w*31.)+.25):0.;vec3 scalp=vec3(.265,.185,.150)*mix(.62,1.05,shorn),dark=mix(vec3(.030,.024,.020),vec3(.13,.115,.10),step(.72,person.z))*mix(.6,1.5,shorn);base=mix(base,mix(dark,scalp,person.y>.5?mix(.55,.92,thin_):.12),capped);l=dot(base,vec3(.2126,.7152,.0722));}
  vec4 tone=texelFetch(herd,ivec2(54,y),0),mess=texelFetch(herd,ivec2(55,y),0);float red=clamp((base.r-1.7*max(base.g,base.b))*12.,0.,1.);if(human_){float l0=dot(base,vec3(.3,.59,.11));base*=mix(.90,1.04,fract(about.w*5.3));base=mix(base,dot(base,vec3(.3,.59,.11))*vec3(1.,.99,.94),.14); // their own skin, whatever colour that is
   float livid=tissue(sewn*vec3(9.,7.,9.)+about.w*23.)*.6+tissue(sewn*vec3(27.,19.,27.)+about.x*13.)*.4;base*=mix(vec3(1.),vec3(.84,.78,.82),smoothstep(.50,.76,livid)*.7);}else base=mix(base,mix(l*vec3(1.1,.98,.92),base,.46)*tone.rgb,mess.w*(1.-red*.78));if(human_)tone.a=0.;
  if(herdIs.y<.5){float n=tissue(sewn*8.+about.w*61.)*.65+tissue(sewn*23.+about.x*37.)*.35,gone_=smoothstep(.74-.26*tone.a,.84-.26*tone.a,n)*step(.01,tone.a);base=mix(base,mix(vec3(.030,.020,.014),vec3(.075,.018,.012),smoothstep(.45,.7,tissue(sewn*51.))),gone_*.57);rough=mix(rough,.42,gone_); // where it has begun to rot
  float hy=sewn.y-texelFetch(herd,ivec2(52,y),0).z,dripping=tissue(vec3(sewn.x*70.,sewn.y*9.,3.+about.w*20.)),mouth=smoothstep(.10,.02,hy)*smoothstep(-.16,-.02,hy)*smoothstep(.0,.05,sewn.z)*smoothstep(.10,.04,abs(sewn.x))*smoothstep(.62,.40,dripping),hands=smoothstep(.52,.74,abs(sewn.x)+.16*(n-.5));float bl=sat(max(human_?0.:mouth*mess.x,hands*mess.y*smoothstep(.34,.52,n)));base=mix(base,vec3(.060,.0045,.0035),bl*.76);rough=mix(rough,.40,bl);}}
 else{float h=human_?.1:texelFetch(herd,ivec2(47,y),0).z;vec3 tint=human_?vec3(1.):h<.30?vec3(.85,.80,.78):h<.56?vec3(1.9,1.25,.82):h<.72?vec3(2.7,1.65,.92):h<.82?vec3(4.6,3.5,2.0):h<.90?vec3(3.2,1.35,.62):vec3(4.0,3.9,3.8);float strand=tissue(vec3(sewn.x*240.,sewn.y*26.,sewn.z*240.));vec3 hue_=fract(about.w*9.7)<.45?vec3(1.):fract(about.w*9.7)<.62?vec3(1.25,.86,.60):fract(about.w*9.7)<.78?vec3(.52,.48,.46):fract(about.w*9.7)<.90?vec3(1.50,1.16,.78):vec3(1.35,1.33,1.30);if(human_&&hue_.r!=1.)base=mix(base,l*hue_+.004,.72);base=human_?base*mix(.35,.95,strand):min(vec3(.34),(l*tint+vec3(.006,.005,.0045)*tint)*mix(.45,1.7,strand));rough=mix(.42,.80,strand);}
 // The two casts place the root of the head 64 mm apart in Z.
 // Keep portrait masks in the same frame as the sculpt and the rig.
 float faceZ=sewn.z-herdEye.w;
 float headMask=human_&&!cloth&&herdIs.x<.5?smoothstep(-.05,.012,over)*(1.-smoothstep(.072,.103,abs(sewn.x)))*smoothstep(.021,.082,faceZ):0.;
 if(human_&&herdIs.x<.5){
  float hy=sewn.y-texelFetch(herd,ivec2(52,y),0).z;vec4 mess=texelFetch(herd,ivec2(55,y),0);
  if(faceZ>.035&&hy>-.05){vec2 e_=vec2(abs(sewn.x)-herdEye.x,hy-herdEye.y);base*=1.-.13*exp(-dot(e_*vec2(38.,50.),e_*vec2(38.,50.)));base*=1.-.08*exp(-sq((abs(sewn.x)-.047)/.016)-sq((hy-.045)/.030));} // sunk eyes and cheeks
  // From the mouth down the chin and the chest, soaking wider as it goes.
  float down=hy-herdEye.z,wide_=.019+.26*max(0.,-down),run=tissue(vec3(sewn.x*64.,sewn.y*7.,2.+about.w*20.))*.55+tissue(sewn*vec3(29.,17.,29.)+about.w*7.)*.45;
  float soak_=smoothstep(.025,.082,faceZ)*(1.-smoothstep(.0,.017,down))*smoothstep(-.48,-.02,down)*(1.-smoothstep(wide_*.35,wide_,abs(sewn.x+.023*(about.w-.5))+.064*(run-.5)))*smoothstep(.36,.56,run+.10*mess.x);
  base=mix(base,mix(vec3(.078,.0060,.0045),vec3(.032,.0035,.003),run),soak_*sat(mess.x*1.15-.10)*.86);if(soak_>.5)rough=.5;
 }
 base*=mix(mix(.45,.84,headMask),1.,shade_);if(herdIs.y<.5){float dirt=smoothstep(.42,.75,tissue(sewn*vec3(6.,4.,6.)+about.w*40.))*(.35+.55*smoothstep(1.1,.1,sewn.y));base=mix(base,vec3(.050,.038,.026)*(.6+l*2.),dirt*(human_&&cloth?.35+.65*about.z:about.z));}
 if(herdIs.y<.5&&dot(world-eye,world-eye)<25.){
  float nearSkin=1.-smoothstep(1.5,5.,length(world-eye));
  vec2 poresUV=vec2(sewn.x+sewn.z*.61,sewn.y-sewn.z*.47);
  vec4 relief_=texture(grain,poresUV*vec2(2.3,3.1));
  float grain_=relief_.b;
  float fold=relief_.g;
  float pores=(grain_-.5)*nearSkin;
  float finish=herdIs.x>.5?.66:cloth?mix(.77,.95,fold):clamp(.48+.24*pores+.15*fold,.39,.83);
  rough=mix(rough,finish,nearSkin*.78);
  base*=1.+pores*.19-(1.-fold)*.12*(1.-shade_);
  N=normalize(N+(tng*pores+cross(N,tng)*(fold-.5)*nearSkin)*(cloth?.16:.10));
 }
 // Where rounds went in.
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(43+i,y),0);if(w.w<=0.)break;vec3 d=fit-w.xyz;
  if(w.w>10.){d.z*=.42; // the round is stopped a little under the skin. A hole: skin, a pale edge, wet muscle in strands, ribs across it, and the dark inside
   // Bound the entire drip before sampling the three noise fields.
   // The vertical falloff is weaker below the wound than above it.
   float R_=w.w-10.;
   if(dot(d.xz,d.xz)>3.35*R_*R_||d.y>1.83*R_||d.y< -6.1*R_)continue;
   float big_=smoothstep(.062,.105,R_),n1_=tissue(sewn*vec3(52.,44.,52.)+float(i)*9.),n2_=tissue(sewn*vec3(171.,63.,171.));
   float q_=length(d)/R_+.34*(n1_-.5)+.12*(n2_-.5),low_=length(vec3(d.x,max(0.,d.y),d.z))/R_+max(0.,-d.y)/R_*.30+.55*(tissue(sewn*vec3(58.,8.,58.)+float(i))-.5);
   float open_=1.-smoothstep(.60,.70,q_),edge_=smoothstep(.56,.66,q_)*(1.-smoothstep(.70,.82,q_)),deep_=1.-smoothstep(.16,.44,q_),wet_=1.-smoothstep(.95,1.55,min(q_,low_));
   base=mix(base,vec3(.048,.0036,.003),wet_*.90);
   vec3 meat=mix(vec3(.115,.0065,.0055),vec3(.330,.036,.028),smoothstep(.32,.70,n2_));meat=mix(meat,vec3(.400,.235,.120),.50*smoothstep(.62,.78,n1_));
   float rib=smoothstep(.20,.10,abs(fract(sewn.y*17.+abs(sewn.x)*2.6+.2*n1_)-.5))*big_*smoothstep(-.05,.02,sewn.y-texelFetch(herd,ivec2(52,y),0).x-.10);
   vec3 in_c=mix(meat,vec3(.0060,.0006,.0005),deep_*(.80+.18*big_));in_c=mix(in_c,vec3(.480,.370,.260)*(.55+.6*n2_),rib*.86*(1.-.45*deep_));
   base=mix(base,in_c,open_);base=mix(base,vec3(.300,.070,.050)*(.4+n2_),edge_*.85);hole_=max(hole_,max(open_,edge_));
   N=normalize(N+(d/max(length(d),.001))*(edge_*.55-open_*.30)+(tng*(n2_-.5)+cross(N,tng)*(n1_-.5))*open_*.6);
   stain=max(stain,max(wet_*.8,open_));rough=mix(rough,.26+.3*n2_,max(open_,wet_*.6));continue;}
  if(dot(d.xz,d.xz)>2.57*w.w*w.w||d.y>1.61*w.w||d.y< -5.72*w.w)continue;
  float r=length(d)/w.w+.45*(tissue(sewn*46.+float(i)*7.)-.5),run=length(vec3(d.x,max(0.,d.y),d.z))/w.w+max(0.,-d.y)/w.w*.28+.7*(tissue(sewn*vec3(60.,9.,60.))-.5);
   float in_=1.-smoothstep(.28,.42,r),wet_=1.-smoothstep(.75,1.25,min(r,run));base=mix(base,vec3(.046,.0035,.003),wet_*.88);float fibers=tissue(fit*vec3(193.,94.,153.));
   float torn=1.-smoothstep(.36,.50,r+.32*(fibers-.5)),lip=torn*(1.-in_);
   base=mix(base,vec3(.125,.010,.007)*(.32+fibers),torn);
   base=mix(base,vec3(.007,.0006,.0004),in_*.96);
   N=normalize(N+(d/max(length(d),.001))*(lip*.48-in_*.37));stain=max(stain,wet_);rough=mix(rough,.57+.22*fibers,wet_);}
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(59+i,y),0);if(w.w<=0.)break;vec3 d=fit-w.xyz;float r=length(d)/w.w,run=length(vec3(d.x,max(0.,d.y),d.z))/w.w+max(0.,-d.y)/w.w*.22;
   if(min(r,run)>=1.9)continue;
   float spot=tissue(fit*vec3(88.,70.,88.)+float(i)*13.),drip=tissue(fit*vec3(74.,7.,74.)+float(i)*3.);
   float a=sat(smoothstep(.30,.42,spot-.42*r+.24)+smoothstep(.52,.62,drip-.30*run+.16)*step(run,1.6)*step(d.y,.02))*(1.-smoothstep(1.2,1.9,min(r,run)));base=mix(base,vec3(.062,.0042,.0036),a*.93);stain=max(stain,a);rough=mix(rough,.73,a);} // what came from others
 // Every round that went in has run down the cloth and spread: first round the
 // holes, then the whole front of it, black where it is thick and red at the edge.
 float soak=texelFetch(herd,ivec2(65,y),0).x;
 if(soak>.01&&herdIs.x<.5){float body_=9.,run=0.;
  for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(43+i,y),0);if(w.w<=0.)break;vec3 d=fit-w.xyz;float side_=length(d.xz*vec2(1.,.66));
   body_=min(body_,length(vec3(side_,max(0.,d.y)*1.5,max(0.,-d.y)*.72)));
   run=max(run,smoothstep(.030+.13*soak,.01,side_)*step(d.y,.03)*smoothstep(-.14-1.05*soak,-.02-.50*soak,d.y));} // what runs down from each
  float big=tissue(fit*vec3(8.,6.,8.)+about.w*9.),mid_=tissue(fit*vec3(27.,15.,27.)+about.z*5.),fine_=tissue(fit*vec3(96.,31.,96.)),streak=tissue(vec3(fit.x*58.,fit.y*3.4,fit.z*58.)+about.w*13.);
  // Capillary spread in cloth is broader than the surface run on skin.
  float reach=.030+mix(.23,.30,float(cloth))*soak;
  float edge=body_+.105*(big-.5)+.063*(mid_-.5)+.023*(fine_-.5);
  float a=1.-smoothstep(reach*.67,reach*1.09,edge),drip=run*smoothstep(.60,.73,streak*.72+mid_*.34),fleck=smoothstep(.70-.10*soak,.735-.10*soak,tissue(fit*vec3(61.,52.,61.)+about.w*3.))*smoothstep(reach*2.6,reach,body_);
  float all_=max(a,max(drip,fleck)),thick=sat(smoothstep(reach,0.,edge)*1.25+.45*(mid_-.5)+.30*drip);
  // Keep the cavity, weave, and local value of the substrate. Fresh
  // liquid sits on top only along the centre of a run and the torn edge.
  float substrate=sat(dot(base,vec3(.9,1.8,.3)));
  vec3 red=mix(vec3(.132,.009,.005),vec3(.048,.0028,.0023),thick);
  vec3 wicked=base*vec3(.43,.069,.048)+red*(.25+.28*substrate);
  float film=sat(.28*thick+.61*drip+.32*fine_);
  float coverage=all_*(1.-.94*hole_);
  base=mix(base,mix(wicked,red*(.65+.64*fine_),film),coverage);
  stain=max(stain,coverage*mix(.42,.97,film));
  rough=mix(rough,mix(.67,.21,film),coverage);}
 if(raw_>.01){float m=smoothstep(.02,.4,raw_);base=mix(base,mix(vec3(.085,.006,.006),vec3(.20,.075,.055),smoothstep(.60,.8,tissue(fit*vec3(120.,55.,120.)))),m);float bone=smoothstep(.48,.75,raw_+.33*(tissue(fit*68.)-.5));
  base=mix(base,vec3(.33,.205,.125),bone);rough=mix(rough,mix(.58,.74,bone),m);}
 // What the body is going through, read from the last column of its row.
 vec4 st=texelFetch(herd,ivec2(63,y),0);bool gone2=st.w>3.5,ally=st.w>1.5&&!gone2;float eaten=sat(st.w-(gone2?4.:ally?2.:0.));vec3 own=vec3(0.);
 if(max(max(st.x,st.y),max(st.z,eaten))>.01){
  float a1=tissue(sewn*vec3(11.,9.,11.)+about.w*17.),b1=tissue(sewn*vec3(47.,41.,47.)),c1=herdIs.y<.5?tissue(sewn*vec3(150.,133.,150.)):.5;
  // Heat leaves cloth black in patches, with the weave still showing.
  float ch=smoothstep(.95-1.15*st.y,1.12-.75*st.y,a1*.62+b1*.38+.22);base=mix(base,vec3(.012,.0105,.0095)+base*.10*c1,ch*.93);rough=mix(rough,.95,ch);
  // Poison runs down from where it caught, wet and nearly black.
  float run=tissue(vec3(sewn.x*58.,sewn.y*6.5,sewn.z*58.)+about.w*9.),ve=smoothstep(.80-.42*st.z,.92-.38*st.z,run*.7+a1*.42)*st.z;base=mix(base,vec3(.030,.043,.008),ve*.9);rough=mix(rough,.24,ve);
  // Acid takes the finish off in small pits.
  float pit=smoothstep(.60,.70,b1*.55+c1*.52)*eaten;base=mix(mix(base,vec3(dot(base,vec3(.33)))*1.15+vec3(.022,.021,.012),.5*eaten),base*.22,pit);rough=mix(rough,.97,.7*eaten);
  // Frost starts in folds and seams and closes over the rest.
  float seam=1.-shade_*.55,front_=a1*.50+b1*.30+c1*.12+seam*.22,fr=smoothstep(1.00-.80*st.x,1.12-.52*st.x,front_);float vein=1.-smoothstep(.0,.055,abs(b1-.5)),glint=smoothstep(.70,.86,c1);
  base=mix(base*mix(1.,.72,st.x),mix(vec3(.115,.155,.19),vec3(.33,.40,.45),.50*c1+.50*vein),fr*(.42+.34*st.x)); // the coat still shows through
  rough=mix(rough,mix(.52,.17,glint),fr);N=normalize(N+(tng*(b1-.5)+cross(N,tng)*(c1-.5))*fr*.34);own+=vec3(.010,.016,.022)*vein*fr;
 }
 // Per-person exposure, not per draw slot. Bleached shoulders, a damp
 // hem, and asymmetrical bruising follow the rest pose through animation.
 if(human_&&!ally&&herdIs.x<.5&&drawn<.5){
  float stage_=fract(about.w*5.31+about.y*.43);
  if(cloth){
   float hem=1.-smoothstep(.12,.55,sewn.y+.1*(about.z-.5));
   float shoulder=smoothstep(1.06,1.47,sewn.y);
   vec3 wash=stage_<.32?vec3(.68,.85,1.02):stage_<.65?vec3(1.14,.85,.64):vec3(.83,.95,.74);
   base*=mix(vec3(1.),wash,.71*(1.-stain));
   base*=1.-.38*hem+.15*shoulder*about.z;
  }else if(herdIs.y<.5){
   float offset_=sewn.y-texelFetch(herd,ivec2(52,y),0).z;
   float side_=stage_>.5?1.:-1.;
   vec2 cheek=vec2((sewn.x-.041*side_)*16.,(offset_-.046)*13.);
   float bruise=(1.-smoothstep(.14,1.17,dot(cheek,cheek)))*smoothstep(.031,.093,faceZ);
   // Sunken, asymmetric lids and branching capillaries. Follow the
   // actual eye registration of each mesh and fade out before subpixel.
   vec2 orbit=vec2(abs(sewn.x)-herdEye.x,offset_-herdEye.y+.007);
   float mask_=smoothstep(.045,.090,faceZ)*(1.-smoothstep(4.,11.,length(world-eye)));
   float socket_=1.-smoothstep(.007,.046,length(orbit*vec2(1.,1.27)));
   float broken=1.-smoothstep(.005,.032,abs(orbit.x+.40*orbit.y));
   float vein_=smoothstep(.54,.76,n4.r+.17*broken)*bruise;
   vec3 pallor=mix(vec3(.83,.93,.82),vec3(.99,.85,.79),stage_);
   base=mix(base,vec3(dot(base,vec3(.3,.59,.11))),.33*(1.-stain));
   base*=1.-mask_*(.31*socket_+.22*vein_)*(1.-stain);
   base*=mix(vec3(1.),pallor*mix(vec3(1.),vec3(.71,.51,.64),bruise),1.-stain);
  }
 }
 if(ally&&herdIs.x<.5){float m=smoothstep(.055,.030,abs(length(vec2(sewn.x-.165,sewn.y-(texelFetch(herd,ivec2(52,y),0).y-.045)))-.045)+.018*tissue(sewn*70.));base=mix(base,vec3(.44,.43,.39),m*.9);rough=mix(rough,.9,m);} // a pale mark on the shoulder of the raised
 // ---- The same world as the ground they stand on. Nothing here is brighter or
 // cleaner than stone and grass; folds hold shadow; cloth drinks light; only
 // blood, spit and broken skin are wet, and those catch the lamp.
 float bloodRoughness=rough;
 float cav=1.,sheen_=1.,gored=stain;
 {float l_=dot(base,vec3(.2126,.7152,.0722)),far_=length(world-eye),near_=herdIs.y<.5?1.-smoothstep(3.,13.,far_):0.,redder=sat((base.r-2.4*max(base.g,base.b)-.004)*60.);gored=max(gored,redder*step(l_,.10));
  vec2 nx=n4.xy*2.-1.;cav=mix(1.,smoothstep(.70,.985,sqrt(max(0.,1.-dot(nx,nx)))),herdIs.y<.5?.62:0.)*mix(mix(.55,.82,headMask),1.,shade_);
  float mud=smoothstep(1.02,.02,sewn.y+.34*(tissue(sewn*vec3(9.,6.,9.)+about.w*13.)-.5)),damp=smoothstep(.40,.72,tissue(sewn*vec3(4.3,3.1,4.3)+about.x*29.));
  if(herdIs.x>.5){base=mix(vec3(l_),base,.72)*.86;rough=max(rough,.58);sheen_=.55;}
  else if(cloth){
   base=mix(mix(vec3(l_)*vec3(1.05,1.,.93),base,.62)*1.50+vec3(.006,.0056,.005),base,gored);
   vec2 th=sewn.xy*1250.;float fade=near_*(1.-smoothstep(.30,1.1,max(fwidth(th.x),fwidth(th.y)))),weave=sin(th.x+1.6*sin(th.y*.5))*sin(th.y);
   base*=1.+.34*fade*weave;base*=.80+.42*tissue(sewn*vec3(31.,17.,31.))*(.5+.5*near_);                // threads, and washed out unevenly
   base=mix(base,vec3(.060,.047,.032)*(.55+.9*tissue(sewn*63.)),.74*mud*(1.-gored));base*=1.-.38*damp*(1.-mud); // earth from the knees down, sweat and rain above
   // Weathered fibre catches sky at raised folds. Saturated patches
   // turn darker and smoother, while the worn nap stays matte.
   float nap=fract(about.y*5.37+herdIs.z*.39);
   float raised=smoothstep(.60,.98,shade_)*(1.-damp)*(1.-mud)*near_;
   base+=vec3(.018,.016,.012)*raised*nap*(1.-gored);
   rough=mix(mix(.72,.96,nap)-.19*damp*(1.-mud),mix(.49,bloodRoughness,stain),gored);
   sheen_=mix(.11+.14*(1.-nap)+.17*damp,.46+.54*stain,gored);
   if(human_&&far_<5.&&drawn<.5){
    // Compressed cloth at the elbow, pulled diagonally from shoulder
    // to chest. Use the stitched material's tangent for the micro-weave.
    float scale_=1.-smoothstep(1.8,5.,far_);
    float arm_=smoothstep(.15,.28,abs(sewn.x))*smoothstep(1.18,1.43,sewn.y);
    float elbow=1.-smoothstep(.02,.17,abs(abs(sewn.x)-.46));
    float crease=sewn.y+.36*abs(sewn.x)+.034*sin(sewn.x*19.+about.y*6.)+.21*sewn.z;
    float fold_=mix(crease,abs(sewn.x)+.30*sewn.z+.19*sewn.y,arm_);
    float weave_=tissue(sewn*vec3(120.,94.,142.)+about.w*15.);
    float wave=fold_*147.+about.x*27.+2.*weave_;
    float turn=sin(wave)*(.076+.11*arm_*elbow);
    float under=1.-smoothstep(.03,.68,cos(wave)+.61);
    vec3 thread=cross(N,tng);
    N=normalize(N+scale_*(1.-hole_)*(thread*turn+tng*.19*(weave_-.5)));
    base*=1.+scale_*(1.-stain)*(.23*(weave_-.5)-.145*under);
    rough=clamp(rough+scale_*(weave_-.5)*.17,.15,1.);
   }
  }else{
   float vein=1.-smoothstep(.0,.075,abs(tissue(sewn*vec3(23.,14.,23.)+about.w*7.)+.35*tissue(sewn*61.)-.68)),blot=tissue(sewn*vec3(13.,11.,13.)+about.w*19.);
   float ill=human_?.30:1.;vec3 dead=mix(vec3(l_)*vec3(1.02,.99,.93),base,mix(1.,.55,ill));dead=mix(dead,dead*vec3(.74,.70,.82),.55*ill*smoothstep(.45,.75,blot));dead=mix(dead,dead*vec3(.62,.62,.74),.42*ill*vein*near_);
   base=mix(dead*(human_?1.:1.12),base,gored);base=mix(base,vec3(.055,.044,.031),.55*mud*smoothstep(.55,.05,sewn.y));
   float oil=smoothstep(.50,.74,tissue(sewn*vec3(37.,29.,37.)+about.z*11.));rough=mix(mix(.78,human_?.53:.50,max(oil,human_?.45:0.)*near_),.20,gored);sheen_=mix(human_?.77:.62,1.25,gored);
  }
  base*=mix(mix(.62,1.,cav),1.,hole_);
 }
 if(human_&&herdIs.x<.5){if(cloth){float y1=dot(base,vec3(.3,.59,.11));base=mix(mix(vec3(y1)*vec3(1.04,1.,.92),base,.60)*mix(.86,.63,smoothstep(.06,.30,y1)),base,max(hole_,.85*stain));}base*=1.;}
 if(human_){if(!cloth&&herdIs.x<.5)base*=mix(.89,1.,max(headMask,hole_));float top1=max(base.r,max(base.g,base.b)),most1=mix(cloth?.20:.30,.46,hole_);base*=min(1.,most1/max(top1,1e-4));}else base=min(base,vec3(.215));rough=clamp(rough,.15,1.);vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v;if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 // At arm's length the skull, lips and dental arches have different
 // finishes. All coordinates are in the undeformed head, in metres.
 if(human_&&herdIs.y<.5&&herdIs.x<.5&&!ally&&drawn<.5&&dist<5.&&abs(sewn.x)<.093&&over>-.12){
  vec3 h_=vec3(sewn.x,over,sewn.z-herdEye.w);
  float front_=smoothstep(.060,.102,h_.z)*(1.-smoothstep(2.2,5.,dist));
  float mouthY=herdEye.z;
  float ax_=abs(h_.x),dy_=h_.y-mouthY;
  vec2 xy_=vec2(h_.x,h_.y)+h_.z*vec2(.31,.24);
  vec4 breakup=texture(grain,xy_*1.6+about.yz);
  vec4 cracks=texture(grain,xy_*.47+about.w);
  float damage=sat(1.-stain-hole_);
  // The old low-frequency masks made both sides of the head look
  // airbrushed. Follow the skull in bind space, never the camera.
  float poresMask=front_*damage*(1.-smoothstep(.065,.088,ax_));
  float cap_=tissue(h_*vec3(171.,136.,167.)+about.w*77.);
  float grainSkin=tissue(h_*vec3(325.,392.,351.)+about.y*19.);
  float tired=1.-smoothstep(.009,.046,abs(h_.y-herdEye.y+.010));
  float lash=1.-smoothstep(.003,.024,abs(ax_-herdEye.x));
  vec3 illness=mix(vec3(.89,.91,.84),vec3(1.07,.96,.89),cap_);
  base*=mix(vec3(1.),illness*(.85+.30*grainSkin),poresMask);
  base*=1.-vec3(.10,.25,.23)*poresMask*tired*lash;
  rough=mix(rough,.37+.34*grainSkin,.61*poresMask);
  N=normalize(N+poresMask*(tng*(cap_-.5)+cross(N,tng)*(grainSkin-.5))*.23);
  float asym=fract(about.w*19.7)>.5?1.:-1.;
  vec2 socket=vec2(ax_-herdEye.x,h_.y-herdEye.y);
  float orbit=length(socket*vec2(1.,1.40));
  float cheek=1.-smoothstep(.009,.035,length(vec2(ax_-.044,h_.y-herdEye.y+.050)));
  float ridge=1.-smoothstep(.003,.018,length(vec2(ax_-.043,(h_.y-herdEye.y+.024)*1.46)));
  float recess=1.-smoothstep(.010,.029,orbit);
  float cheekSide=smoothstep(-.026,.019,asym*h_.x);
  float mottled=smoothstep(.27,.76,.63*cracks.g+.37*breakup.b);
  float pallid=(.17+.39*cheekSide+.17*about.w)*mottled;
  float web=1.-smoothstep(.012,.056,abs(cracks.r+.15*breakup.g-.65));
  vec3 ivory=vec3(1.12,1.08,.89)*dot(base,vec3(.30,.59,.11));
  base=mix(base,ivory,pallid*front_*damage);
  base*=1.+front_*damage*(.35*ridge-.36*cheek-.24*recess-.32*web*(cheek+recess)+.30*(breakup.b-.46));
  // Furrows fan out from the nostrils. Vary pallor, capillary colour
  // and surface oil together, using the two existing detail samples.
  float gaunt=fract(about.z*5.77+.23*herdIs.z);
  float foldX=ax_-.021+.34*(socket.y+.054)+.003*(breakup.g-.5);
  float foldMask=(1.-smoothstep(.008,.031,abs(socket.y+.059)))*damage*front_;
  float crease=1.-smoothstep(.0006,.0046,abs(foldX));
  float browBand=(1.-smoothstep(.013,.049,abs(socket.y-.043)))*(1.-smoothstep(.030,.069,ax_));
  float line=socket.y+(.045+.098*gaunt)*ax_+.004*(cracks.g-.5)+.006*(about.z-.5);
  // Preserve the shadow under the brow and at the jaw hinge when a
  // close flash lights the whole face. Leave the cornea and teeth clear.
  float trough=(1.-smoothstep(.54,1.19,orbit*35.))*smoothstep(.15,.47,orbit*35.);
  float lowerCheek=length(vec2((ax_-.052)*38.,(socket.y+.048)*39.));
  float gauntShadow=.45*trough+(.23+.19*gaunt)*(1.-smoothstep(.15,1.16,lowerCheek));
  base*=1.-gauntShadow*front_*damage;
  float stress=smoothstep(.28,.68,breakup.r+.18*gaunt)*(.42+.58*gaunt);
  float furrow=stress*browBand*(1.-smoothstep(.0005,.0026,min(abs(line-.044),abs(line-.051-.004*gaunt))))*front_*damage;
  float wear_=front_*damage*(1.-recess)*smoothstep(.30,.68,cracks.r+.21*breakup.g);
  base*=mix(vec3(1.),mix(vec3(.79,.86,.95),vec3(1.09,1.02,.83),gaunt),wear_);
  base*=1.-(.31+.18*gaunt)*foldMask*crease-(.13+.14*gaunt)*furrow;
  rough=mix(rough,mix(.36,.77,breakup.b),wear_*.72);
  // Dry clots and fresher streaks down the chin respect the gore setting.
  float mess=texelFetch(herd,ivec2(55,y),0).x;
  vec2 drain=vec2(h_.x+.0035*(cracks.r-.5),h_.y*.16);
  float wick=texture(grain,drain*vec2(2.2,1.7)+about.zy).g;
  float rim=length(vec2(h_.x*.55,dy_));
  float smear=(1.-smoothstep(.012,.041,rim+.043*(breakup.g-.5)));
  float trail=smoothstep(.51,.75,wick+.19*breakup.b)*smoothstep(-.06,.005,dy_)*(1.-smoothstep(-.003,.007,dy_))*(1.-smoothstep(.015,.038,ax_));
  float gore=sat((smear*.57+trail+cheek*cheekSide*smoothstep(.51,.78,cracks.r+.21*breakup.g))*mess*1.65)*damage*front_;
  base=mix(base,mix(vec3(.023,.004,.003),vec3(.093,.005,.004),breakup.g),gore);
  // Some faces have lost tissue along the zygoma. The ridge, the
  // recessed edge and the dried halo share the same deformation space.
  float weathered=smoothstep(.25,.74,fract(about.w*17.33+.19*herdIs.z));
  vec2 wound=vec2((asym*h_.x-.047)/.017,(dy_-.025)/.024);
  float cut=dot(wound,wound)+2.2*(breakup.g-.46)+1.36*(cracks.g-.5)+.40*web;
  float sideRot=front_*damage*weathered*sat(mess*2.);
  float ulcer=(1.-smoothstep(.55,1.12,cut))*sideRot;
  float exposed=(1.-smoothstep(.15,.54,cut+.46*web))*sideRot;
  float bone=exposed*smoothstep(.31,.66,breakup.r+.32*ridge);
  base*=1.-.49*ulcer;
  vec3 cavity=mix(vec3(.021,.009,.008),vec3(.12,.013,.008),breakup.b);
  base=mix(base,cavity,ulcer*step(.01,mess));
  base=mix(base,vec3(.22,.144,.093)*(.41+.69*breakup.g),bone*step(.01,mess)*.71);
  N=normalize(N+ulcer*(tng*(breakup.r-.54)+cross(N,tng)*(cracks.g-.5))*.51);
  rough=mix(rough,mix(.38,.77,bone),ulcer);
  // Cold, mottled patches break up large areas of forehead and jaw.
  // Preserve the painted eyebrows and the contours of the eyelids.
  float edge_=1.-smoothstep(.08,.155,h_.y);
  // Offset areas of thin, broken skin per head. The surface stays
  // stable in bind space and details disappear before the distant LOD.
  float scarAt=fract(.751*herdIs.z+about.w*.41);
  vec2 sc=vec2((h_.x+(.022+.035*scarAt)*asym)*31.,(socket.y-.027-.040*gaunt)*39.);
  float graze=front_*damage*mess*(.48+.43*scarAt)*(1.-smoothstep(.20,1.15,dot(sc,sc)+.61*(cracks.g-.5)));
  float brokenSkin=smoothstep(.38,.72,.54*cap_+.46*grainSkin+.33*cracks.b-.15);
  base*=1.-graze*vec3(.36,.55,.60);
  base=mix(base,vec3(.072,.012,.007)*(.48+.90*breakup.b),graze*brokenSkin);
  rough=mix(rough,.37+.30*breakup.g,graze);
  float ash=front_*damage*(1.-recess)*smoothstep(.38,.70,cracks.b+.21*breakup.g);
  vec3 chalk=vec3(.87,.96,.86)*dot(base,vec3(.30,.59,.11));
  base=mix(base,chalk,ash*.36);
  float capillary=front_*damage*(1.-smoothstep(.009,.055,abs(cracks.g+.12*breakup.b-.54)));
  base*=1.-vec3(.083,.19,.14)*capillary*(edge_+.45*cheek);
  // Measured fold positions on the two heads. A thin, warm rim and
  // a coarser dehydrated surface break up broad, waxy cheek planes.
  float jawLine=dy_+.002-.11*ax_+.0015*(breakup.g-.5);
  float lips=(1.-smoothstep(.004,.010,abs(jawLine)))*(1.-smoothstep(.018,.033,ax_));
  float lipMask=lips*front_*damage;
  // Creases just below the lids and fine, diverging lines at the
  // outside corners. Modulate their depth with the live squint.
  float squint_=texelFetch(herd,ivec2(66,y),0).y;
  float socketArc=socket.y+.011-.0017*(cap_-.5)-socket.x*socket.x*11.;
  float outer=smoothstep(.008,.019,socket.x)*(1.-smoothstep(.021,.039,socket.x));
  float track_=socket.y+.0016*(grainSkin-.5);
  float cornerLine=min(abs(track_-.24*socket.x),abs(track_+.32*socket.x));
  float ridgeLine=(1.-smoothstep(.00045,.0024,abs(socketArc)))*lash;
  float crow=outer*(1.-smoothstep(.0002,.00155,cornerLine));
  float wrinkles=front_*damage*(ridgeLine*.27+crow*(.12+.26*squint_));
  base*=1.-wrinkles;
  rough=min(.96,rough+wrinkles*.23);
  base*=mix(vec3(1.),vec3(.88,.52,.54),lipMask);
  float furrowN=(foldX/.0046)*crease*foldMask;
  float pores_=front_*damage*(1.-recess)*(1.-lips);
  N=normalize(N+tng*(.24*furrowN*sign(h_.x)+.11*(breakup.r-.5)*pores_)+cross(N,tng)*(.14*(breakup.b-.5)*pores_));
  // The dark clot adheres to the corner. A broken, thin meniscus
  // follows the lower lip and chin rather than covering the mouth.
  // Chapped edges, torn skin at one corner, and dried runs that
  // separate below the lower lip. Film is gated by gore preference.
  float injury=mess*front_*damage;
  float slashX=asym*h_.x-.033-.22*dy_+.006*(cap_-.5);
  float slashY=abs(dy_-.009);
  float tornLip=injury*(1.-smoothstep(.0006,.005,abs(slashX)))*(1.-smoothstep(.007,.025,slashY));
  float dripX=h_.x+.014*asym-.19*dy_+.003*(grainSkin-.5);
  float dribble=injury*smoothstep(-.075,-.028,dy_)*(1.-smoothstep(-.010,0.,dy_))*
                (1.-smoothstep(.001,.006,abs(dripX)));
  float dried=sat(1.56*tornLip+dribble);
  base=mix(base,vec3(.061,.005,.003)*(.35+grainSkin),dried);
  rough=mix(rough,.56-.24*cap_,dried);
  float corner=length(vec2(asym*h_.x-.021,dy_+.002));
  float lineX=asym*h_.x-.021+.13*dy_+.004*(wick-.5);
  float trickle=(1.-smoothstep(.0009,.0036,abs(lineX)))*smoothstep(-.071,-.012,dy_)*(1.-smoothstep(-.003,.004,dy_));
  float clot=(1.-smoothstep(.004,.019,corner+.012*(cracks.r-.5)));
  float filmBlood=sat((clot+trickle)*mess*1.7)*damage*front_;
  base=mix(base,mix(vec3(.029,.003,.002),vec3(.152,.011,.006),wick),filmBlood);
  tearFilm=filmBlood;
  // Vary the sunken side and the tear track, respecting the gore setting.
  float drainX=asym*h_.x-herdEye.x+.005*(cracks.b-.5)+.095*socket.y;
  float track=(1.-smoothstep(.001,.0045,abs(drainX)))*smoothstep(-.071,-.025,socket.y)*
              (1.-smoothstep(-.012,-.003,socket.y))*front_*damage*mess;
  base=mix(base,vec3(.061,.007,.006),track*.85);
  float lip=1.-smoothstep(.006,.014,length(vec2(ax_*.39,dy_)));
  tearFilm=max(tearFilm,max(lip,.50*recess)*front_*damage);
  rough=mix(rough,.26,max(tearFilm,track));
  rough=mix(rough,mix(.54,.28,wick),gore*(1.-filmBlood));
  sheen_+=.24*tearFilm;
  // Oral tissue stays in shadow. The earlier shader drew a repeated
  // bar pattern over the entire mouth, including the back of the gums.
  if(!dental&&uv.x>.498&&uv.x<.61&&uv.y>.30&&uv.y<.50&&ax_<.043&&abs(dy_)<.032){
   throat=damage;
   base=mix(base,vec3(.036,.003,.003),throat);
   rough=mix(rough,.39,throat);
  }
 }
 if(dental){
  // Root-to-edge gradient and rounded enamel use the actual crown UV.
  // The recessed support and the tongue are never painted as teeth.
  float root=1.-smoothstep(.03,.56,fract(uv.x));
  float edge=smoothstep(.29,.49,abs(uv.y-.5));
  float sideDark=smoothstep(.011,.032,abs(sewn.x));
  throat=1.;enamel=uv.x<4.?1.:0.;
  float aged=sat(.12+.52*root+.25*edge+.20*sideDark+.14*about.z);
  vec3 crown=mix(vec3(.246,.200,.129),vec3(.067,.041,.023),aged);
  float occlusion=mix(.43,.90,shade_)*(1.-.65*sideDark);
  base=mix(vec3(.036,.004,.0035),crown*occlusion,enamel);
  N=face;rough=mix(.32,.43,enamel);sheen_=.56;
 }
 if(strandMesh){
  float tip=sat((uv.x-4.)/.88);
  float blond=(herdIs.z<.5||abs(herdIs.z-5.)<.4||abs(herdIs.z-18.)<.4)?1.:0.;
  vec3 tint=mix(vec3(.042,.028,.018),vec3(.126,.087,.051),blond);
  base=tint*uv.y*uv.y*(.65+.42*tip);
  rough=.62;sheen_=.42;N=face;
 }
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(N.y+.5));w*=1.-stain;base*=mix(1.,cloth?.5:.78,w);rough=mix(rough,rough*(cloth?.82:.51)+.05,w);}
 // Normal variation within a pixel widens the lobe instead of producing
 // pinprick highlights on animated skin. Keep enamel and wet lip highlights.
 vec3 dxN=dFdx(N),dyN=dFdy(N);
 rough=sqrt(sat(rough*rough+min(.17,.28*(dot(dxN,dxN)+dot(dyN,dyN)))*(1.-.65*max(enamel,tearFilm))));
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=dist>14.?3:5;
 float skyAccess=skyShade(world);
 vec3 dir=keyLight();float nl=dot(N,L),vis=nl>-.2?landShadow(world)*skyAccess*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);vis*=clamp(shade_*1.02,0.,1.);
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),r2=rough*rough,q=r2*r2,d=nh*nh*(q-1.)+1.,k=(rough+1.);k=k*k*.125;float n1=sat(nl),G=n1*nv/((n1*(1.-k)+k)*(nv*(1.-k)+k)),F=(.035+.96*pow(1.-sat(dot(V,H)),5.))*sheen_*cav;
 vec3 direct=(base*n1+vec3(q/(3.14159*d*d)*3.14159*G*F/max(4.*n1*nv,.02))*n1)*dir*vis;if(!cloth&&herdIs.x<.5){float wrap=sat((nl+.38)/1.38);direct+=base*(vec3(.52,.17,.09)*(wrap*wrap-n1*.62)+vec3(.10,.018,.010)*pow(sat(dot(-V,L)),4.)*sat(1.-abs(nv)*1.4))*dir*vis;}
 vec3 amb=islandBounce(N,L,dir,open*skyAccess);float form_=1.;vec3 bleed_=vec3(0.),rim_=vec3(0.);
 if(human_){ // The sky is not the same on every side. It is brightest over where the sun stands and
  // dark towards the ground and the far side, and that is what gives a face its planes, a sleeve its
  // roundness and a coat its folds under a grey sky. Skin lets a little red through where it turns away.
  float side_=dot(N,normalize(vec3(L.x,.80,L.z)))*.5+.5,turn_=side_*side_*(3.-2.*side_);form_=mix(.88,1.13,turn_)*mix(.72,1.,smoothstep(.35,.95,cav));
  if(!cloth&&herdIs.x<.5)bleed_=base*ambient()*vec3(.34,.085,.055)*smoothstep(.0,.45,side_)*smoothstep(.95,.40,side_);
  rim_=ambient()*(cloth?base*.45+.003:vec3(.019))*pow(1.-nv,3.2)*smoothstep(-.35,.55,N.y)*(.35+.65*turn_);
 }
 float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open),low=mix(.46,1.,smoothstep(.0,.95,sewn.y))*clamp(shade_*1.02,0.,1.)*mix(.55,1.,cav); // legs stand among grass and other legs
 // Baked vertex occlusion already affects diffuse reflectance. Reserve
 // additional darkening for actual cavities, not the whole jaw and neck.
 low=mix(low,.58+.42*low,headMask*(1.-throat));
 vec3 R=reflect(v,N),soft=(base*amb*low*form_+(bleed_+rim_)*low+mix(ambient()*.35,mix(horizon(R),ambient()*1.2,.5),smoothstep(-.3,.3,R.y))*(.035+.30*pow(1.-nv,5.)*(1.-rough))*(1.-rough*.6)*sheen_*low+(cloth?base*ambient()*pow(1.-nv,3.)*.32*low:vec3(0.)))*inside;
 // Diffuse bounce reaches the mouth but the sky cannot reflect
 // like a mirror all the way across the cavity.
 if(throat>.0){
  soft=mix(soft,soft*(.25+.58*enamel)+ambient()*inside*base*(.18+.23*enamel),throat);
  direct*=1.-.58*throat*(1.-enamel);
 }
 if(herdIs.x>.5&&herdIs.y<.5&&dist<5.&&drawn<.5){
  // A broad, broken longitudinal lobe on matted fibres. The small
  // locks carry their tangent down the strand instead of across it.
  vec3 axis_=strandMesh?tng:cross(N,tng);
  float aligned=dot(axis_,H)+.13;
  float band=exp(-aligned*aligned*31.);
  direct+=dir*vis*band*vec3(.022,.019,.016)*sat(nl+.22);
  soft+=amb*base*inside*(.11+.33*band)*(1.-nv);
 }
 if(torchAt.w>.003){vec3 l2,e=torchOn(world,l2);if(human_)e/=1.+mix(.50,.055,reflectorPower())*max(e.r,max(e.g,e.b));
  float wrap_=.15*headMask*(1.-throat);
  float spot_=sat((dot(N,l2)+wrap_)/(1.+wrap_));
  float wetSpot=max(tearFilm*.68,gored)*(1.-throat);
  float glint=pow(sat(dot(N,normalize(l2+V))),mix(103.,7.,rough));
  soft+=e*(base*spot_+glint*mix(.043,.15,wetSpot)*(1.-rough)*sheen_*cav);
 }
 if(abs(flashAt.w)>.001){vec3 l2,e=flashOn(world,l2);float scatter=cloth?.025:.16;
  float bounce=sat((dot(N,l2)+scatter)/(1.+scatter));
  // A firing pulse catches wet lips, enamel and exposed fluid. Cloth
  // scatters it through the fibres instead of flashing like varnish.
  float film_=max(tearFilm,max(enamel*.65,gored));
  float glint_=mix(cloth?.023:.052,.18,film_);
  float glossy_=pow(sat(dot(N,normalize(l2+V))),mix(68.,9.,rough));
  soft+=e*(base*bounce+glossy_*glint_*(1.-rough)*sheen_)*mix(.46,1.,cav);}
 const vec3 Y=vec3(.2126,.7152,.0722);
 // Two small dull irises, well back under the brow. They answer the light there
 // is: an ember at noon, the first thing you find in the dark. Nothing glows
 // through hair, behind a head, or on anyone who is not hunting.
 if(herdIs.x<.5&&!ally&&!gone2&&(human_?faceZ>.065:sewn.z>.03)&&dist<130.){
  int m=int(herdIs.z+.5);vec3 eye_=human_?herdEye.xyz:m==0?vec3(.0335,.0815,0.):m==1?vec3(.0330,.0865,0.):m==5?vec3(.0320,.0800,0.):vec3(.0325,.0795,0.);
  vec2 q=vec2(abs(sewn.x)-eye_.x,sewn.y-texelFetch(herd,ivec2(52,y),0).z-eye_.y);
  float reach_=clamp(dist*.00042,.0044,.0125),r=length(q*vec2(1.,1.22)),iris=1.-smoothstep(reach_*.62,reach_,r),pupil=mix(smoothstep(.0010,.0021,r),1.,smoothstep(4.,9.,dist));
  float socket=(1.-smoothstep(reach_,reach_*2.3,r))*.045,lid=smoothstep(reach_*.95,reach_*.25,q.y),face_=smoothstep(.05,.45,dot(face,V));
  float amb_=dot(ambient(),vec3(.2126,.7152,.0722)),mood=(human_?.16:1.)*(.15+.17*amb_)*(1.-.85*st.x)*mix(1.,.35,st.y);
  // A partially clouded cornea catches skylight at conversational range.
  // No independent glow or new distance marker.
  float cloudy=human_?smoothstep(.22,.75,fract(about.w*7.2+step(0.,sewn.x)*.43)):0.;
  // Only show the corneal reflection between the actual moving lids.
  float aperture=1.;
  if(human_&&dist<5.&&r<.019){
   vec2 strain=texelFetch(herd,ivec2(66,y),0).yz;
   float close_=strain.x*min(1.,1.+sign(sewn.x)*strain.y*.29);
   aperture=1.-smoothstep(.0045,.0075,abs(q.y+.0016*close_)+.0058*close_+.30*abs(q.x));
  }
  float veil_=aperture*cloudy*face_*(1.-smoothstep(2.,7.,dist))*(1.-smoothstep(.004,.010,length(q*vec2(1.,1.7))));
  soft=mix(soft,ambient()*vec3(.18,.175,.142)*inside*low,veil_*.46);
  if(human_&&dist<4.&&r<.016&&uv.x>.598&&uv.x<.668&&uv.y>.43&&uv.y<.50){
   // A broken iris ring and one catchlight in the upper cornea. The
   // reflected sky disappears below ground and when the face turns away.
   float iris_=1.-smoothstep(.0045,.0066,r);
   float milky=1.-smoothstep(.0019,.0032,r);
   // Corneal highlights move with the key and fall under the lid.
   vec2 spot=q-vec2(sign(sewn.x)*(.0013+.0012*dot(side,L)),.0016+.001*L.y);
   float catch_=1.-smoothstep(.00045,.00145,length(spot));
   float mask=aperture*face_*(1.-smoothstep(1.7,4.,dist))*inside;
   if(torchAt.w>.003||abs(flashAt.w)>.001){
    vec3 toLamp;
    vec3 incident=vec3(0.);
    if(torchAt.w>.003)incident+=torchOn(world,toLamp);
    if(abs(flashAt.w)>.001)incident+=flashOn(world,toLamp);
    soft+=min(incident,vec3(3.))*mask*(.12*catch_+.016*cloudy*iris_*(1.-milky));
   }
   soft*=1.-.65*iris_*milky*mask;
   soft+=ambient()*mask*(mix(vec3(.038,.028,.017),vec3(.103,.11,.091),cloudy)*iris_*(1.-milky)+vec3(.55,.61,.64)*catch_);
  }
  if(!human_)own+=vec3(1.,.047,.026)*(iris*pupil*lid+socket)*aperture*face_*mood*(1.-cloudy)*(human_?.18:1.)*(1.-smoothstep(38.,120.,dist))*(1.-smoothstep(.0,.6,rain)*.2);
 }
 if(drawn>.5&&!ally){ // brows, eyes, nostrils and mouth are what is darker than the skin round it
  float hi=dot(crisp_,vec3(.33)),lo=dot(texture(skinA,uv,3.2).rgb,vec3(.33)),mark=smoothstep(.90,.70,hi/max(lo,.02))*(1.-smoothstep(9.,26.,dist))*(herdIs.x>.5?.35:cloth?.55:1.);
  float t=smoothstep(-.02,.045,nl+.05)*mix(1.,smoothstep(.22,.48,vis),1.-.85*clouds);vec3 b=flatPaint(herdIs.x>.5?base*vec3(1.25,1.08,.80)+vec3(.010,.007,.004):base*(cloth?1.7:1.55)+(cloth?.012:0.));
  vec3 fill=ambient()*mix(vec3(.84,.85,1.10),vec3(1.22,1.17,1.08),t)*inside*mix(.80,1.,smoothstep(.0,.5,sewn.y));soft=b*fill;direct=b*dir*t*.92*step(.001,vis);
  soft+=b*ambient()*.75*smoothstep(.34,.26,nv)*smoothstep(-.1,.4,N.y)*inside;
  if(throat>.0)soft+=ambient()*inside*base*(.15+.29*enamel)*throat;
 if(torchAt.w>.003){vec3 l2,e=torchOn(world,l2);soft+=e/(1.+mix(.4,.055,reflectorPower())*max(e.r,max(e.g,e.b)))*b*smoothstep(.02,.10,dot(N,l2));}
  if(abs(flashAt.w)>.001){vec3 l2,e=flashOn(world,l2);soft+=e*b*smoothstep(.02,.10,dot(N,l2));}
  soft*=1.-.88*mark;direct*=1.-.88*mark;
 }
 sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct+own,vec3(40.)),v,dist,world.y),sunShare);
}
