in vec3 world,N;
in vec2 uv,keep;
in vec4 attr;
in vec3 stand;flat in vec2 stand_;
flat in vec4 card;flat in vec3 cardR,cardU;
uniform int lod,bake;
uniform float bakeTurn;
uniform sampler2DArray barkMap;
uniform sampler2D crownA,crownB;
out vec4 color;
// Foliage colours are linear albedo. Conifer needles reflect only four to
// eight percent of daylight, which is why a real forest reads so dark.
vec3 foliage(int m,float g){
 vec3 c=m==4?mix(vec3(.020,.034,.015),vec3(.072,.102,.036),g):
        m==5?mix(vec3(.022,.034,.021),vec3(.080,.106,.054),g):
        m==6?mix(vec3(.036,.060,.013),vec3(.150,.198,.042),g):
             mix(vec3(.035,.031,.026),vec3(.185,.172,.145),g);
 if(m==6)c=mix(vec3(.050,.030,.024),c,smoothstep(.20,.30,g));
 else if(m==4)c+=vec3(.030,.040,.006)*smoothstep(.72,.98,g);
 else if(m==7)c=mix(c,vec3(.205,.235,.150),smoothstep(.80,.88,g));
 return c;
}
// Each tree has its own cast. Some birches have turned for autumn.
vec3 tinge(vec3 c,float t,float height_){
 float leafy=sat((c.g-max(c.r,c.b))*26.);
 float fresh=smoothstep(.56,.99,height_)*(1.-.55*t);
 float old=smoothstep(.65,.96,t)*(1.-smoothstep(.22,.76,height_));
 vec3 cast=mix(vec3(.75,.90,1.07),vec3(1.36,1.13,.80),t);
 c*=mix(vec3(1.),cast+fresh*vec3(.22,.31,.045),leafy);
 c=mix(c,vec3(.112,.066,.030)*(.54+6.*c.g),old*leafy*.79);
 // Keep fresh birch growth distinct without neon crowns under grey sky.
 float green_=max(0.,c.g-max(c.r,c.b));
 c+=vec3(.07,-.11,.20)*green_;
 return c;
}
#ifdef OUTLINE
void main(){
 float i=mod(floor(card.x/6.2831853*16.+.5)+64.,16.);vec2 one_=vec2(1./16.,1./18.);
 vec2 q=clamp(vec2(uv.x/card.w/.78+.5,(uv.y/cos(card.z)+.52)/1.04),vec2(-.01),vec2(1.01));
 if(any(lessThan(q,vec2(0.)))||any(greaterThan(q,vec2(1.))))discard;
 if(texture(crownA,vec2(i,card.y)*one_+one_*clamp(q,.006,.994)).r<.5)discard;
 color=vec4(1.);
}
#else
void main(){
 vec2 ux=dFdx(uv),uy=dFdy(uv);vec3 wx=dFdx(world),wy=dFdy(world);
 float h=fract(rnd(gl_FragCoord.xy)+frameId*.61803399);
 if(pass<1.5&&(h<keep.x||h>=keep.y))discard;
 float self=1.;
 vec3 n,col,at=world;float occ=attr.x,y=attr.y,gloss=.02,wrap=0.,trans=0.;int m=int(attr.w+.5);
#ifdef RELIEF
 {
  // uv is a point on the plate, in tree heights. Find which point of the
  // photographed solid projects there: start on the plate and correct by the
  // depth found, three times.
  float step_=6.2831853/16.,a=card.x/step_,near_=floor(a+.5+(h*1.7-.85)*.22);
  float off=(a-near_)*step_,co=cos(off),so=sin(off),ce=cos(card.z),se=sin(card.z);
  float i=mod(near_+64.,16.);vec2 cell=vec2(i/16.,card.y/18.),one_=vec2(1./16.,1./18.);
  vec2 lodx=ux/vec2(.78*card.w,1.04)*one_*.82,lody=uy/vec2(.78*card.w,1.04)*one_*.82;
  // Nothing of the crown anywhere near: leave before the costly part.
  if(textureLod(crownA,cell+one_*clamp(vec2(uv.x/card.w/.78+.5,(uv.y/ce+.52)/1.04),.02,.98),3.5).r<.012)discard;
  float x=uv.x/card.w,yy=uv.y/ce,d=0.,px_=x,py_=.5+yy;vec2 q=vec2(0.);
  int tries=pass>.5||distance(world,eye)>140.?2:3;shadowTaps=4;
  for(int k=0;k<tries;k++){
   // d: how far the surface stands out towards the photographer.
   float toEye=d*co+px_*so;
   px_=(x+d*so)/co;py_=.5+(uv.y+toEye*card.w*se)/ce;
   q=cell+one_*clamp(vec2(px_/.78+.5,(py_+.02)/1.04),.006,.994);
   if(k<tries-1)d=(textureGrad(crownB,q,lodx,lody).r-.5)*.78;
  }
  if(abs(px_)>.385||py_<-.015||py_>1.015)discard;
  vec4 A=textureGrad(crownA,q,lodx,lody);
  // Preserve thin needles and the main stem when a distant crown is
  // smaller than the filtered cutout. Fade the bias before the mesh handoff.
  float distant_=smoothstep(96.,245.,distance(world,eye));
  float stem_=1.-smoothstep(.009,.061,abs(px_));
  if(A.r<.5-distant_*(.088+.14*stem_))discard;
  vec4 B=textureGrad(crownB,q,lodx,lody);d=(B.r-.5)*.78;y=clamp(py_,0.,1.);
  // The found point, in the world: along the plate, and out of it.
  float out_=(d*co+px_*so)*card.w,side_=(px_*co-d*so)*card.w;
  vec3 flat_=normalize(cross(cardR,vec3(0.,1.,0.)));if(dot(flat_,N)<0.)flat_=-flat_;
  float S=stand.z;at=world+(cardR*(side_-uv.x)+flat_*out_+vec3(0.,1.,0.)*(py_-.5)-cardU*uv.y)*S;
  
#ifndef PLAIN
  vec4 clip=project(at);gl_FragDepth=clamp(.5*clip.z/clip.w+.5,0.,1.);
#endif

  if(pass>1.5){color=vec4(1.);return;}
  col=A.gba*A.gba;vec2 t=B.gb*2.-1.;
  float tz=sqrt(max(.03,1.-dot(t,t)));
  // Slopes were taken from the photographer's side. Turn them to ours.
  n=normalize(cardR*(t.x*co-tz*so)+vec3(0.,t.y,0.)+flat_*(tz*co+t.x*so));
  occ=B.a;wrap=.30;trans=card.y>4.5&&card.y<6.5||card.y>10.5?.55:.36;
  // Sunlight that has to come through the crown arrives weaker. The crown is
  // taken as a cone, or an egg for pine and birch.
  vec3 L=lightVec();vec2 ls=normalize(L.xz+1e-5);vec2 hp=(at.xz-stand_)/S;
  float rr=card.y<3.5||card.y>7.5&&card.y<8.5||card.y>9.5&&card.y<10.5?(card.y>2.5&&card.y<3.5?.25:.17)*pow(max(0.,1.-y),.8)+.015:card.y<6.5||card.y>10.5?.19*sqrt(max(.02,1.-sq((y-.66)/.40)))+.01:.02;rr*=card.w;
  float bh=dot(hp,ls),run=max(0.,sqrt(max(0.,rr*rr-dot(hp,hp)+bh*bh))-bh);
  float through_=exp(-run/max(length(L.xz),.25)*mix(9.,4.5,step(4.5,card.y)));
  self=mix(.16,1.,through_);if(y<.12)self=mix(1.,self,y/.12);
 }
#else
 if(m>=4){
  vec4 leaf=texture(leaves,uv,pass>.5||bake>0?0.:-.36);
  vec3 face=cross(wx,wy);
  // A spray seen exactly edge on would shimmer as a dotted line.
  float facing=abs(dot(face,normalize(bake>0?vec3(cos(bakeTurn),0.,sin(bakeTurn)):world-eye)))/max(length(face),1e-12);
  if(pass>1.5){if(leaf.r<.5)discard;color=vec4(1.);return;}
  if(leaf.r<mix(1.05,.5,smoothstep(.03,.17,facing)))discard;
  col=foliage(m,leaf.g);
  // Separate pale shoots from the woody bases of individual sprays.
  float shoot=smoothstep(.42,.83,leaf.g);
  if(m==4||m==5){
   col*=mix(vec3(.84,.94,.88),vec3(1.19,1.16,1.05),shoot);
   // Bright cutout edges are partial needles, never sheets of pale green.
   col*=.71+.29*smoothstep(.45,.98,leaf.r);
  }
  float d=ux.x*uy.y-ux.y*uy.x;
  vec3 T=(wx*uy.y-wy*ux.y)*sign(d),B=(wy*ux.x-wx*uy.x)*sign(d);vec2 k=leaf.ba*2.-1.;
  n=normalize(normalize(N)+(k.x*T/max(length(T),1e-9)+k.y*B/max(length(B),1e-9))*(m==6?.65:.49)+vec3(0.,.22,0.));
  occ*=.72+.28*leaf.g;
  wrap=m==6?.45:.32;trans=m==6?.80:.39+.17*shoot;gloss=m==6?.05:.025;
 }else{
  if(pass>1.5){color=vec4(1.);return;}
  vec4 b=texture(barkMap,vec3(uv,float(m)),bake>0?0.:surfaceBias);
  n=normalize(N);
  vec3 S=normalize(vec3(-n.z,.001,n.x)),U=vec3(0.,1.,0.);
  n=normalize(n+(S*(b.g*2.-1.)+U*(b.b*2.-1.))*1.1);
  // Scans store roughness where the two procedural materials store
  // height. Recover a crevice mask from the scan's luminance instead.
  bool scan=m<2&&bake==0;
  float h1=scan?sat(1.32*b.r-.07):b.a;
  float roughWood=scan?b.a:.78;
  if(scan)b.r=sat(b.r*b.r*2.15);
  if(m==0)col=mix(vec3(.030,.023,.019),vec3(.175,.138,.112),b.r*1.15);
  else if(m==1){
   float high=smoothstep(.26,.60,y+.10*(b.r-.4));
   col=mix(vec3(.020,.015,.012),mix(vec3(.170,.128,.100),vec3(.40,.185,.085),high),b.r*1.35);
  }else if(m==2){
   col=mix(vec3(.030,.026,.024),vec3(.66,.62,.56),smoothstep(.10,.80,b.r));
   // Old birch blackens and splits at the foot.
   float foot=smoothstep(.13,.015,y+.05*(h1-.5));
   col=mix(col,vec3(.045,.038,.033)*(.5+b.r),foot*.85);
  }else col=mix(vec3(.050,.045,.040),vec3(.30,.28,.255),b.r);
  // Moss and algae keep to the shaded side, the foot and the furrows.
  float shadeSide=smoothstep(-.35,.85,-normalize(N).z),damp=smoothstep(.30,.02,y);
  float moss=sat(shadeSide*.55+damp*.75-.45+.55*(.55-h1))*(m==1?.45:m==3?.6:1.);
  col=mix(col,vec3(.052,.070,.018)*(.55+.9*b.r),moss*.85);
  occ*=.55+.45*smoothstep(.05,.55,h1);
  if(scan)col*=mix(vec3(.84,.82,.81),vec3(1.05,1.02,.97),attr.z);
  // Break up the repeating bark strip with the tree's age and the
  // side of the trunk. Damp furrows stay dark under pale raised lichen.
  float dampWood=damp*shadeSide*(1.-attr.z*.65);
  float lichen=smoothstep(.63,.86,.49*h1+.33*b.r+.43*dampWood+.17*attr.z);
  col=mix(col*(1.-.31*dampWood),vec3(.15,.16,.094)*(.66+.61*h1),lichen*.68);
  gloss=mix((m==2?.03:.009+.062*(1.-roughWood))+.043*dampWood,.009,lichen);
 }
#endif
 if(bake>0){
  if(bake==1){color=vec4(sqrt(col),1.);return;}
  vec3 D=vec3(cos(bakeTurn),0.,sin(bakeTurn));
  if(bake==3){color=vec4(clamp(dot(world,D)/.78+.5,0.,1.),0.,0.,1.);return;}
  color=vec4(dot(n,vec3(D.z,0.,-D.x))*.5+.5,n.y*.5+.5,occ,1.);return;
 }
 if(pass>.5&&world.y<level)discard;
 col=tinge(col,attr.z,y);
 // Far crowns keep the shade between their boughs, which a few pixels average away.
 {float away=distance(world,eye);col*=mix(1.,.60,smoothstep(140.,900.,away));
  // Needles right before the eye part instead of covering the view.
  if(m>=4&&away<1.5&&fract(rnd(gl_FragCoord.xy)+frameId*.61803399)>smoothstep(.45,1.5,away))discard;}
 // Neighbours close the canopy: light reaches a crowded tree from above.
 float shut=stand.y*(1.-smoothstep(.05,.80,y));
 occ*=1.-.38*shut;
 float open=stand.x*mix(.70,1.,sat(occ*1.3))*(lod==0?1.:1.-.25*shut)*self;
 // Light also filters between the needles from every side of the crown.
 if(m>=4||lod==2){
  occ*=lod==2?1.38:1.55;
  // Avoid crushed blacks where the baked branch occlusion and the
  // shadow map both account for an exposed crown.
  occ+=.10*(1.-shut)*smoothstep(.08,.58,y)*(1.-sat(occ));
 }
 float film=0.;
 if(wet>.01){col*=1.-.32*wet;gloss+=.10*wet*smoothstep(.0,.8,n.y);film=wet*.035*smoothstep(.1,.9,n.y)*occ;}
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
#ifdef DEFER
 color=leave(col,n,occ,open,gloss,wrap,trans,film,0.);
#else
 color.rgb=shade(col,n,at,occ,open,gloss,wrap,trans)+ambient()*film*(below(normalize(world-eye))?0.:1.);color.a=sunShare;
#endif
}
#endif
