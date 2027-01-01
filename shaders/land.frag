in vec3 world,N;
uniform sampler2D floraMap,moorMap,crownMap;
out vec4 color;
vec2 rot(vec2 p,float a){float c=cos(a),s=sin(a);return vec2(c*p.x-s*p.y,s*p.x+c*p.y);}
vec2 jump(float i){return fract(sin(vec2(127.1,311.7)*i+vec2(.31,.73))*43758.5453);}
// Photo textures never repeat on a visible lattice. Two lookups with
// per-patch offsets blend along a slow noise, and the seam follows the
// texture's own light and dark features instead of a straight line.
void untile(float C,float M,vec2 uv,vec2 dx,vec2 dy,float k,out vec3 col,out vec2 nrm){
 float l=k*6.,i=floor(l),f=fract(l);
 vec2 oa=jump(i),ob=jump(i+1.);
 // Quarter-turn alternate patches around the same pivot. Counter-rotate
 // normal slopes, keeping derivatives correct and the same four reads.
 vec2 turnUV=vec2(-uv.y,uv.x),turnX=vec2(-dx.y,dx.x),turnY=vec2(-dy.y,dy.x);
 bool odd=mod(i,2.)>.5;
 vec2 ua=(odd?turnUV:uv)+oa,ub=(odd?uv:turnUV)+ob;
 vec2 ax=odd?turnX:dx,ay=odd?turnY:dy,bx=odd?dx:turnX,by=odd?dy:turnY;
 vec3 a=picGrad(C,ua,ax,ay).rgb,b=picGrad(C,ub,bx,by).rgb;
 float w=smoothstep(.2,.8,f-.45*dot(a-b,vec3(.333)));
 col=mix(a,b,w);
 vec2 na=picGrad(M,ua,ax,ay).xy-.5,nb=picGrad(M,ub,bx,by).xy-.5;
 nrm=mix(odd?vec2(na.y,-na.x):na,odd?nb:vec2(nb.y,-nb.x),w);
}
// Rock, scree and heath look alike at many scales. Double the size of the
// photo each time its texels fall below the pixel and cross-fade, so a face
// two kilometres off is as crisp as one at arm's length, and one copy of the
// tile always covers a large part of the view.
void endless(float C,float M,vec2 uv,vec2 dx,vec2 dy,float o,out vec3 col,out vec2 nrm){
 float i=floor(o),t=quality>1.5?smoothstep(.12,.88,fract(o)):smoothstep(.36,.64,fract(o)),s=exp2(-i); // the two sizes share a narrower band when time is short
 vec2 a=rot(uv,i*1.31)*s+jump(i+3.),ax=rot(dx,i*1.31)*s,ay=rot(dy,i*1.31)*s;
 col=picGrad(C,a,ax,ay).rgb;nrm=rot(picGrad(M,a,ax,ay).xy-.5,-i*1.31);
 if(t>.01){
  i+=1.;s*=.5;
  vec2 b=rot(uv,i*1.31)*s+jump(i+3.),bx=rot(dx,i*1.31)*s,by=rot(dy,i*1.31)*s;
  col=mix(col,picGrad(C,b,bx,by).rgb,t);
  nrm=mix(nrm,rot(picGrad(M,b,bx,by).xy-.5,-i*1.31),t);
 }
}
// Height of a broken wall, laid out across and up: tall ribs with rounded
// backs and sharp clefts, crossed by smaller steps. In metres, about.
float scarp(vec2 P,float fp,float broken_){
 float a=textureLod(grain,P/vec2(127.,283.),max(3.,log2(fp*4.)+1.)).r,b=textureLod(grain,turn(P,.35)/vec2(71.,49.)+.31,max(2.6,log2(fp*9.)+.8)).g,c=quality>1.5?textureLod(grain,turn(P,-.2)/vec2(23.,31.)+.7,max(2.2,log2(fp*20.)+.6)).r:.6;
 return 9.5*(1.-abs(clamp((a-.6)*3.2,-1.,1.)))+4.6*(b-.4)+broken_*2.6*(1.-abs(clamp((c-.6)*3.,-1.,1.)));
}
vec2 pj(vec3 v,int ax){return ax==0?v.zy:ax==1?v.xz:v.xy;}
// Triplanar, so cliff faces of any orientation keep their texel aspect.
void stone(vec3 q,vec3 dx,vec3 dy,vec3 tw,float s,float o,out vec3 col,out vec3 bump){
 col=vec3(0);bump=vec3(0);float used=0.;
 for(int ax=0;ax<3;ax++){
  float w=tw[ax];if(w<.09)continue;
  vec3 c;vec2 t;endless(stoneMap,stoneN,pj(q,ax)*s+float(ax)*.37,pj(dx,ax)*s,pj(dy,ax)*s,o,c,t);
  col+=w*c;bump+=w*(ax==0?vec3(0,t.y,t.x):ax==1?vec3(t.x,0,-t.y):vec3(t.x,t.y,0));
  used+=w;
 }
 col/=max(used,.001);bump/=max(used,.001);
}
// Lone bushes and boulders, as they look from a hill: a lit side, a dark side
// and a short shadow away from the sun. One to a square, most squares empty.
// x: how much of one covers this point, y: its light, z: shadow on the turf.
vec3 dotted(vec2 p,float size,float share_,float big,vec2 away,float fp){
 vec2 q=p/size,c=floor(q);float id=rnd(c+17.3);if(id>share_)return vec3(0.);
 float r=big*(.45+.75*fract(id*91.7))/size,j=.5-r-.12;vec2 m=.5+(vec2(fract(id*47.1),fract(id*133.7))-.5)*2.*max(j,.0),d=q-c-m;
 d*=1.+.35*vec2(sin(atan(d.y,d.x)*3.+id*40.),0.).x;float soft=max(fp/size*.8,.02),l=length(d);
 float on=smoothstep(r+soft,r-soft,l),light_=clamp(.62-1.1*dot(d,away)/max(r,.01),.18,1.5),shade_=smoothstep(r+soft,r*.6-soft,length(d-away*r*.95))*(1.-on);
 return vec3(on,light_,shade_);
}
void main(){later=uvec4(0u);
 // Only ground over a cave has holes in it. A shader that may throw pixels
 // away keeps the GPU from skipping what is hidden, so the rest never can.
#ifdef SOLID
 if(pass>1.5){color=vec4(1);return;}
#else
 if(pass>1.5){if(hollowMap(world).x<0.)discard;color=vec4(1);return;}
#endif
 bool mirror=pass>.5;
 vec4 openings=hollowMap(world);
#ifndef SOLID
 if(openings.x<0.)discard;
#endif
 // The bed below 12 m of water is always painted over by the water itself.
 if(!mirror&&dive.w<.5&&wetLevel(world.xz)-world.y>12.){color=vec4(0.);return;}
 float vis=landShadow(world);
 vec2 p=world.xz;float y=world.y,dist=distance(eye,world);
 vec3 dpx=dFdx(world),dpy=dFdy(world);
 // Pixel footprint in metres: average for isotropic lookups, and the short
 // side for detail, since anisotropic filtering takes care of the long one.
 float lx=length(dpx),ly=length(dpy),fw=.5*(lx+ly);
 float fp=max(min(lx,ly),max(lx,ly)*.17);
 // The temporal resolve removes the aliasing that this extra detail adds.
 dpx*=.65;dpy*=.65;
 vec4 f=texture(biomes,st(p)),geo=texture(geoMap,st(p));
 float allRock=geo.r;geo.r=sat((geo.r-.45)/.55);
 vec3 norm=normalize(N);
 // Continuous normal and snow shelter share one prefiltered ridge map.
 // Close up, the mesh itself carries the ledges.
 vec4 ridge=texture(detailMap,st(p));
 vec3 broadN=normalize(vec3(ridge.x*2.-1.,ridge.y,ridge.z*2.-1.));
 norm=normalize(mix(norm,broadN,smoothstep(13.,73.,dist)*(1.-smoothstep(.02,.3,geo.r)*smoothr(430.,210.,dist))));
 float hollow=ridge.a-.5;
 // Rotated, incommensurate scales so the octaves share no grid lines. As
 // the finer ones stop resolving they settle on their mean.
 vec2 q0=p+vec2(f.a-.5,f.r-.8)*vec2(21.,13.);
 vec4 broad=texture(grain,rot(q0,.765)/1537.+.21);
 vec4 outcrop=texture(grain,rot(q0,-.487)/571.+broad.rg*.16);
 vec4 a=texture(grain,rot(q0,.61)/131.+outcrop.rg*.31);
 a=mix(a,outcrop,smoothstep(400.,1500.,dist)*.6);
 // Stop sampling a band once its contribution is exactly zero. Take
 // gradients before the branch so the cutoff cannot change the mip.
 const vec4 mean=vec4(.597,.398,.5,.5);
 vec2 qb=rot(p,2.03)/23.7+.37,qc=rot(p,-1.17)/3.3+.71,qd=rot(p,2.71)/.63+.19;
 vec2 bx=dFdx(qb),by=dFdy(qb),cx=dFdx(qc),cy=dFdy(qc),dx=dFdx(qd),dy=dFdy(qd);
 vec4 b=mean,c=mean,d=mean;
 if(dist<700.)b=mix(textureGrad(grain,qb,bx,by),mean,smoothstep(260.,700.,dist));
 if(dist<200.)c=mix(textureGrad(grain,qc,cx,cy),mean,smoothstep(45.,200.,dist));
 if(dist<48.)d=mix(textureGrad(grain,qd,dx,dy),mean,smoothstep(10.,48.,dist));
 // One noise whose grain follows the pixel size, for crisp material edges.
 float no=max(0.,log2(fp*22.)),ni=floor(no),nt=fract(no);
 float edge=mix(textureLod(grain,rot(p,ni*1.7+.4)*exp2(-ni)/9.1,1.2).r,textureLod(grain,rot(p,ni*1.7+2.1)*exp2(-ni-1.)/9.1,1.2).r,smoothstep(.1,.9,nt))-.597;
 float v=a.r*.38+b.r*.28+c.r*.24+d.g*.1;
 float sp=c.b*.36+b.g*.34+d.b*.3;
 float coast=y-wetLevel(p);
 float flatness=smoothstep(.916,.994,norm.y);
 // What covers the ground. Bare faces are too steep to hold soil, scree
 // lies where the erosion pass left it, and the plants thin with height.
 float climb=smoothstep(150.,640.,y+(outcrop.r-.6)*210.+(a.r-.6)*120.);
 float bare=norm.y+edge*.62+(c.g-.4)*.34+(d.g-.4)*.24+(b.r-.6)*.2+(b.g-.4)*.16-(geo.a-.5)*.10-climb*.30+geo.b*.05;
 float rock=1.-smoothstep(.655,.735,bare);
 rock=max(rock,smoothstep(.30,.62,geo.r+edge*.7)*smoothstep(.92,.80,norm.y));
 // Close to, the blocks that make the ground also decide what lies on it:
 // proud ones are bare, sunken ones and the cracks between hold soil.
 float jointed=0.,crack=0.,tone1=0.;vec2 leanN=vec2(0.);
 if(dist<95.&&!mirror&&allRock>.02){
  float id,id2;vec4 B=blocks(p,1.9,id),B2=blocks(p*1.0+37.,.47,id2);
  float show=smoothr(95.,45.,dist),fineShow=smoothr(.10,.03,fp);
  jointed=brokenness(p,allRock)*show;
  crack=jointed*(.25+.75*smoothstep(.36,.62,c.r*.5+b.g*.7))*smoothr(70.,16.,dist)*max(smoothstep(.10+fp*.6,.015,B.w),.55*fineShow*smoothstep(.16+fp*2.,.03,B2.w)*smoothstep(.45,.75,fract(id*99.22)));
  leanN=jointed*(B.xy*.62+B2.xy*.34*fineShow*smoothstep(.35,.7,fract(id*99.22)));
  tone1=jointed*(fract(id*36.29)-.5+.5*fineShow*(fract(id2*53.58)-.5));
  rock=max(rock,smoothstep(.0,.16,B.z*1.6+edge*.35+(allRock-.25)*.5)*smoothstep(.05,.3,jointed));
 }
 // Nothing loose stays on a face this steep, and flat pictures would smear.
 rock=max(rock,smoothstep(.69,.56,norm.y+edge*.16));
 float scree=smoothstep(.36,.56,geo.g*(1.-.55*smoothstep(280.,140.,y))+edge*.75+(a.g-.4)*.35)*smoothstep(135.,205.,y);
 scree=max(scree,climb*smoothstep(.50,.66,climb*.72+edge*.8+(.5-geo.a)*.2)*.9)*(1.-rock);
 float beach=1.-smoothstep(2.4,6.6,coast+2.5*(a.r-.5)+sp);
 // The lake's level is kept inside a wide oval. Ground that only happens to lie
 // at that height near the oval's rim is hillside, not beach.
 {vec2 le=(p-tarnAt.xy)/tarnAt.zw;float ld=dot(le,le);if(ld<1.)beach*=mix(1.,smoothstep(.98,.72,ld),smoothstep(.9,2.2,coast));}
 float path=(1.-smoothstep(.17,.29,f.b+(.51-c.b)*.081+(b.g-.5)*.12))*mix(1.,.72,smoothstep(150.,300.,y));
 rock*=1.-path;
 // Where the bedrock comes up, turf thins to grit and then to stone.
 float cavern=shelterAt(world);
 // Loose stone travels down channels and collects where a wall flattens.
 float channel=smoothstep(.34,.73,geo.b*.65+hollow*.64+.47*geo.g+.16*(a.g-.42));
 float apron=smoothstep(.57,.83,norm.y)*(1.-smoothstep(.90,.99,norm.y));
 scree=max(scree,apron*smoothstep(66.,220.,y)*(.24+.68*channel)*(1.-rock));
 scree=max(scree,smoothstep(.25,.75,openings.y+edge*.8)*.85);
 vec2 swash=coast<3.&&coast>-.5&&dist<420.&&!mirror?swashWet(p):vec2(0.);
 float wetness=max(max(wet,swash.x),(1.-smoothstep(.12,.95,coast+.25*sp))*(wetLevel(p)>1.?1.:.62));
 wetness=max(wetness,max(cavern*.6,openings.z*.55));
 float share=max(max(beach,path),scree);
 // Snow lies in gullies, hollows and on benches, longest in shade. Its
 // edge is a line, not a gradient.
 // Wind and slides comb it into streaks that run down the face, broken by
 // ribs of rock, never into round patches.
 float ribs=0.;if(y>300.){
 vec2 fall_=abs(norm.zx)/(abs(norm.x)+abs(norm.z)+1e-4);float sll=max(0.,log2(fp*12.)-.8),slm=max(0.,log2(fp*4.)-.8);
 float comb=dot(vec2(textureLod(grain,vec2(p.x/41.,y/260.),sll).r,textureLod(grain,vec2(p.y/41.+.37,y/260.),sll).r),fall_)-.6;
 float comb2=dot(vec2(textureLod(grain,vec2(p.x/133.+.2,y/610.),slm).r,textureLod(grain,vec2(p.y/133.+.7,y/610.),slm).r),fall_)-.6;
 ribs=(comb*1.5+comb2*1.9)*smoothstep(.93,.72,norm.y);}
 float hold=(norm.y-.70)*1.9+hollow*1.15+ribs+(.5-geo.a)*1.1+geo.b*.32-norm.z*.24;
 float cold=(y-470.+(outcrop.r-.6)*520.+(broad.g-.4)*420.+(a.r-.6)*260.)*.0052;
 float drift=min(cold,1.1)+hold+(edge*1.15+(c.r-.6)*.34+(d.r-.6)*.16)*smoothstep(.50,.78,norm.y)-.16-crack*.25;
 // Old snow melts back from every stone and hollow it lies on. The rim is
 // eaten into at the size of boulders, ledges and gullies alike.
 drift+=(b.r-.597)*.75+(b.b-.5)*.40+(a.g-.4)*.55+(c.g-.398)*.30;
 float soft=clamp(fwidth(drift)*.8,.05,.24); // the rim thins out over stones and tufts, it is not cut with a knife
 // Snow slides off anything steeper than about 53 degrees.
 float lie=norm.y-.60+max(0.,hollow)*.22+ribs*.16+smoothstep(560.,1000.,y)*.10+edge*.16*smoothstep(.5,.75,norm.y);
 // A slope alone would cut the snow along the facets of the mesh. What lies
 // under it decides as much: it clings in the cracks and slips off the knobs.
 lie+=(b.r-.597)*.55+(c.r-.597)*.42+(d.r-.597)*.16+(a.r-.597)*.30-.02;float hang=clamp(fwidth(lie)*.9,.030,.09);
 // Cold hollows retain snow while exposed ribs shed it. Long
 // breaks in the snow read from the neighbouring mountain.
 float scour=smoothstep(.52,.80,geo.a+(outcrop.g-.40)*.52+(broad.r-.60)*.34);
 float exposed=scour*smoothstep(390.,660.,y)*(1.-smoothstep(.79,.99,norm.y));
 drift-=exposed*1.15;
 drift+=(channel-.3)*soft*.72+soft*.42*(1.-sat(dot(norm,sun))-.45);
 float snow=smoothstep(-soft,soft,drift)*smoothstep(-hang,hang,lie)*smoothstep(330.,430.,y+(a.r-.6)*160.)*(1.-.22*path);
 bool close=dist<140.&&!mirror;
 // Only untile() needs the two patch selectors.
 vec2 uq=rot(p,1.31)/73.,vq=rot(p,-.43)/41.;
 vec2 ux=dFdx(uq),uy=dFdy(uq),vx=dFdx(vq),vy=dFdy(vq);
 vec3 turf=vec3(.42,.4,.21),grav=vec3(.33,.31,.28);vec2 turfN=vec2(0),gravN=vec2(0);
 float soil=(1.-rock)*(1.-share)*(1.-snow),far=smoothstep(26.,110.,dist);
 // True scale underfoot, where the boots and blades give the size away.
 if(soil>.01){
  if(far<1.&&close)untile(sodMap,sodN,p*.13,dpx.xz*.13,dpy.xz*.13,textureGrad(grain,uq,ux,uy).r,turf,turfN);
  if(far>0.||mirror){vec3 e;vec2 en;endless(sodMap,sodN,p*.13,dpx.xz*.13,dpy.xz*.13,clamp(log2(fp*105.),0.,9.),e,en);
   float w=mirror?1.:far;turf=mix(turf,e,w);turfN=mix(turfN,en,w);}
 }
 if(share*(1.-rock)*(1.-snow)>.01){
  if(far<1.&&close)untile(shingle,shingleN,p*.37,dpx.xz*.37,dpy.xz*.37,textureGrad(grain,vq,vx,vy).g,grav,gravN);
  if(far>0.||mirror){vec3 e;vec2 en;endless(shingle,shingleN,p*.37,dpx.xz*.37,dpy.xz*.37,clamp(log2(fp*300.),0.,9.),e,en);
   float w=mirror?1.:far;grav=mix(grav,e,w);gravN=mix(gravN,en,w);}
 }
 // Linear albedo. The photo supplies light and dark, the place supplies the
 // colour: sedge and moss where water gathers, straw on dry convex ground,
 // heather and bilberry in between. All of them sit close to olive.
 float tl=dot(turf*turf,vec3(.3,.59,.11))/.135;
 float moist=geo.b*1.25+(.5-geo.a)*.95+hollow*.9+(f.a-.5)*.62+(outcrop.r-.6)*.9-climb*.35;
 float lush=smoothstep(.02,.52,moist+edge*.5+(b.r-.6)*.35);
 float heath=smoothstep(.42,.60,a.g+edge*.55+(outcrop.g-.4)*.45+.10*climb);
 vec3 meadow=mix(vec3(.112,.100,.058),vec3(.062,.082,.034),lush);
 meadow=mix(meadow,mix(vec3(.074,.061,.038),vec3(.047,.060,.027),lush),heath*.72);
 meadow*=mix(1.,tl,.80);meadow=mix(meadow,meadow*(turf*turf)/max(dot(turf*turf,vec3(.3,.59,.11)),.02)*1.0,.14);
 meadow=mix(meadow,vec3(.052,.040,.024)*(.35+.65*tl),f.g*smoothr(319.,132.,y)*.69);
 // Match the receding canopy to the seeded forest field even past
 // the last individual tree. Cluster crowns rather than dotting the plain.
 float stand=f.g*smoothr(387.,145.,y)*smoothstep(.805,.943,norm.y)*smoothstep(4.,9.,coast);
 float crown=smoothstep(.13,.6,stand+(outcrop.g-.45)*.21);
 // Small islands of dark canopy keep their group shadows on a
 // distant slope. The lee of each stand is darker than the windward lip.
 float distant=smoothstep(260.,1150.,dist);
 if(distant>0.&&y<440.){
  vec2 toward=lightVec().xz;
  float upwind=textureLod(biomes,st(p+toward*10.),1.).g;
  float shade=upwind*smoothr(388.,142.,y)*smoothstep(2.,8.,coast);
  vec3 pine=mix(vec3(.028,.049,.025),vec3(.014,.030,.024),f.g);
  pine*=.85+.30*tl+.46*(a.r-.6);
  meadow=mix(meadow,pine,crown*distant*.86);
  meadow*=1.-.32*shade*distant;
  // Bright sedges trace wet drainage between stands.
  float flush=smoothstep(.18,.5,geo.b+hollow*.3)*smoothstep(.76,.97,norm.y);
  meadow=mix(meadow,vec3(.083,.108,.048)*(.72+.30*tl),flush*(1.-crown)*.65);
 }
 // Under the trees: brown needles, and moss that has spread wherever the damp
 // and the shade let it, in cushions a hand high.
 float woodland=smoothstep(.34,.66,f.g)*smoothr(300.,170.,y)*smoothstep(3.,7.,coast);
 if(woodland>.01&&dist<420.){
  vec4 w1=texture(grain,rot(p,.9)/16.),w2=texture(grain,rot(p,2.2)/4.7+.3);
  float cushion=c.g*.55+d.g*.45,mossy=smoothstep(.50,.66,w1.r*.52+w2.r*.34+.30*(cushion-.4)+.16*(geo.b+hollow)+.04)*woodland*smoothstep(.55,.80,norm.y);
  vec3 needles=mix(vec3(.034,.024,.015),vec3(.105,.068,.036),smoothstep(.25,.75,d.r*.5+c.r*.5))*(.45+.7*tl);
  meadow=mix(meadow,needles,woodland*.80);
  meadow=mix(meadow,mix(vec3(.030,.044,.010),vec3(.112,.134,.030),smoothstep(.20,.62,cushion))*(.62+.5*d.b),mossy*.92);
  turfN=mix(turfN,vec2(c.b-d.r,c.r-d.b)*1.6,mossy*smoothr(40.,8.,dist));
 }
 // Keep the measured woodland floor at its 2.11 metre scale and hide
 // tile edges with a continuous phase from the same soil field.
 float soilGloss=.006;
 float leafBed=woodland*soil*smoothr(29.,9.,dist)*smoothstep(.18,.67,.42+.46*hollow+.32*c.g-.17*lush);
 if(leafBed>.01&&!mirror){
  vec2 uf=p/2.11+vec2(.23,.19)*(b.rg-.5);
  vec3 albedo=picGrad(6.,uf,dpx.xz/2.11,dpy.xz/2.11).rgb;
  vec3 nr=picGrad(7.,uf,dpx.xz/2.11,dpy.xz/2.11).rgb;
  meadow=mix(meadow,albedo*albedo*vec3(.81,.80,.74),leafBed*.89);
  turfN=mix(turfN,nr.xy-.5,leafBed);
  soilGloss+=leafBed*.043*(1.-nr.z);
 }
 // Within a stone's throw the turf has a pile: stems, cushions and the dark
 // between them, down to a couple of centimetres. Without it soil and moss
 // are one smooth skin, which is what plastic looks like.
 float velvet=0.,pit=1.;
 bool rich=quality>1.5;float reach_=rich?70.:58.;
 if(!mirror&&dist<reach_&&soil>.02){
  float n0=smoothr(reach_,16.,dist)*soil,n1=n0*smoothr(.030,.008,fp);
  vec2 gx=dpx.xz,gy=dpy.xz;float sf=strewField(p);
  vec4 h1=strewn(rot(p,.4),1.7,rot(gx,.4),rot(gy,.4),sf,true),h2=strewn(rot(p,1.9),5.3,rot(gx,1.9),rot(gy,1.9),sf,false),h3=rich||dist<7.?strewn(rot(p,2.7),13.,rot(gx,2.7),rot(gy,2.7),sf,false):h2.gbra;
  // Cushions swell and thin out over a stride or two; no lawn is even.
  float swell_=(c.g-.4)*.16+(b.b-.5)*.12;
  // Never one moss. Five kinds share the ground, each with a colour, a height
  // and a grain of its own, meeting along ragged edges and holding patches from
  // a hand to a few strides wide: feather moss, bright cushions, dark star
  // moss, dry golden moss and pale reindeer lichen where little else will grow.
  float kindA=strew2(p,2.9,11.).x+.30*(d.r-.6)+.22*(c.b-.5),kindB=strew2(p.yx+31.,4.3,17.).y+.26*(d.g-.4)+.20*(c.r-.6),kindC=strew2(p+77.,1.7,7.).x+.24*(d.b-.5);
  float cushy=smoothstep(-.03,.15,kindA)*smoothstep(-.25,.15,lush-.25),star=smoothstep(-.02,.15,kindB)*(1.-cushy),gold=smoothstep(.02,-.16,kindA)*(1.-star)*(1.-.75*lush),pale=smoothstep(.02,.17,kindC)*smoothstep(.75,.25,lush)*(1.-cushy)*(1.-star);
  float n2=n0*(1.-.65*woodland)*smoothr(60.,26.,dist);
  // Each kind weighs the three grains differently: cushions are round and
  // large, star moss is all points, lichen is a sponge of pale branches.
  float pile=h1.g*(.42+.26*cushy-.20*star-.14*pale)+h2.b*(.34-.14*cushy+.04*star+.20*pale)+h3.g*(.24-.12*cushy+.16*star-.06*pale),low=smoothstep(.25,.50,pile+swell_);
  {vec3 own=meadow;float g0=.55+.75*low;
   own=mix(own,vec3(.070,.086,.030)*g0,.55*cushy);own=mix(own,vec3(.040,.055,.024)*(g0+.25*h3.r),.55*star);
   own=mix(own,vec3(.098,.082,.040)*g0,.42*gold);own=mix(own,vec3(.096,.097,.066)*(.50+.70*low),.36*pale);meadow=mix(meadow,own,n2);}
  // Where grass stands, what is under it lies in its shade.
  meadow*=1.-.42*textureLod(floraMap,(p+4096.)/8192.,0.).a*n0*(1.-woodland);
  meadow*=mix(1.,.52+.86*low+.30*(h3.b-.5),n0*.86);
  meadow=mix(meadow,meadow*mix(vec3(1.10,.93,.74),vec3(.86,1.08,.80),smoothstep(.35,.65,h2.r)),n0*.7);
  turfN+=n0*vec2(h1.r-.6,h1.b-.5)*.9+n1*(vec2(h2.r-.6,h2.g-.4)*1.5+vec2(h3.r-.6,h3.g-.4)*1.0);
  pit=mix(1.,.45+.55*low,n0);velvet=n0*low;
 }
 // Past the planted grass the ground itself carries the meadow: tussocks with
 // dark gaps between them, seen from the side as lit tips and from above as
 // shaded roots, flecked with whatever is in flower there.
 if(!mirror&&dist>26.&&soil>.02&&y<690.){
  vec4 fl=texture(floraMap,(p+4096.)/8192.);float stand2=fl.a*soil,far2=smoothstep(26.,150.,dist);
  if(stand2>.02){
   vec3 V=(eye-world)/dist;float side_=1.-sat(V.y),k=no;float ki=floor(k),kt=smoothstep(.1,.9,fract(k));
   vec4 t0=textureLod(grain,rot(p,ki*1.3+.9)*exp2(-ki)/1.35,.7),t1=textureLod(grain,rot(p,ki*1.3+2.2)*exp2(-ki-1.)/1.35,.7);
   vec4 tu=mix(t0,t1,kt);float clump=tu.g*.6+tu.b*.4-.45,big2=c.r*.5+b.g*.5-.47;
   float gust_=front_(p,time)*wind;
   vec3 L=lightVec();float through=pow(sat(-dot(V,L)*.5+.5),4.);
   // Living blades are greener than the soil and moss that show between.
   vec3 blade=mix(vec3(.070,.098,.030),vec3(.150,.128,.056),smoothstep(.30,.75,a.g+.5*(outcrop.g-.4)+.18*climb));
   meadow=mix(meadow,blade*(.45+.75*tl),.42*stand2*far2*(1.-heath*.5));
   meadow*=mix(1.,clamp(1.+1.7*clump+.8*big2,.45,1.75)*mix(.82,1.14,side_),stand2*far2*.75);
   meadow+=meadow*stand2*far2*(.55*through*sat(L.y*3.)+.34*gust_*side_);
   turfN+=stand2*far2*vec2(tu.r-.6,tu.b-.5)*.8;
   // Single heads are smaller than a pixel here, so they come as flecks that
   // keep the drift's share of colour at every distance.
   vec3 grown=fl.rgb*fl.rgb*1.5;float full=min(1.,grown.r+grown.g+grown.b);
   if(full>.01){
    float speck=smoothstep(.60,.72,tu.r*.5+tu.b*.5+.06*(tu.g-.4)),share2=mix(speck*1.25,.15,smoothstep(300.,1100.,dist));
    vec3 heads=(vec3(.58,.42,.030)*grown.r+vec3(.55,.55,.48)*grown.g+vec3(.44,.17,.38)*grown.b)/(grown.r+grown.g+grown.b);
    meadow=mix(meadow,heads,min(.8,full*share2)*soil*smoothstep(40.,130.,dist));
   }
  }
 }
 // From high up a land is read by its cover, its hollows and its woods. Two
 // maps hold those for the whole island, made from the trees and streams that
 // really stand there: colour, and the relief and shade of the crowns.
 float upland=mirror?0.:smoothstep(170.,480.,dist)*(1.-snow)*smoothstep(2.,7.,coast)*smoothr(560.,430.,y);vec4 crowns=vec4(.5,.5,1.,0.);
 if(upland>0.){
  float ml=max(0.,log2(max(fp,.25)*.32));vec4 cover_=textureLod(moorMap,st(p),ml);crowns=textureLod(crownMap,st(p),ml);
  vec3 L=lightVec();vec2 to=L.xz/max(.25,L.y);
  float up1=textureLod(crownMap,st(p+to*7.),ml+.4).a,up2=textureLod(crownMap,st(p+to*15.),ml+1.).a;
  float shade_=smoothstep(.05,.34,max(up1,up2*1.5)-crowns.a*.7);vis*=1.-.72*shade_*upland;
  float wood=smoothstep(.04,.20,crowns.a);
  vec3 cov=cover_.rgb/3.*clamp(1.+(1.15+.9*wood)*edge+.7*(outcrop.g-.4),.40,1.75)*mix(1.22,1.05,wood);
  // Woods are never one green: birch and bare crowns stand among the dark.
  cov=mix(cov,cov*mix(vec3(.72,.86,.78),vec3(1.75,1.42,.80),smoothstep(-.10,.22,edge+.6*(outcrop.r-.6))),wood*.65);
  // Heath, sedge, bog and bracken lie in patches with ragged, definite edges.
  float mos1=a.r*.5+outcrop.g*.5+.28*edge,mos2=broad.g*.4+outcrop.b*.35+a.b*.25+.22*edge;
  float open_=(1.-wood)*upland;
  cov=mix(cov,vec3(.150,.118,.050)*(.62+.9*tl*.5),.62*smoothstep(.555,.60,mos1)*(1.-wood));
  cov=mix(cov,vec3(.066,.036,.030)*(.8+.6*c.g),.66*smoothstep(.505,.545,mos2)*smoothstep(-.35,.3,.4-hollow)*(1.-wood));
  cov=mix(cov,vec3(.052,.100,.030),.60*smoothstep(.44,.40,mos1)*(1.-wood));
  float grown_=smoothstep(3.,14.,coast)*smoothstep(.80,.93,broadN.y)*smoothr(420.,300.,y),seen=open_*smoothr(4.2,1.3,fp);
  vec2 aw=-normalize(L.xz+1e-4);
  if(seen>.01){
   vec3 b1=quality>1.5?dotted(p+7.*vec2(a.g,a.b),13.,.34+.5*smoothstep(.45,.60,mos2),2.6,aw,fp)*grown_:vec3(0.),b2=dotted(rot(p,.7),29.,.62,4.6,aw,fp)*grown_;
   vec3 s1=dotted(rot(p,1.9),17.,.16+.5*smoothstep(.45,.62,geo.g+.4*edge),1.7,aw,fp),s2=dotted(rot(p,2.6),47.,.42,3.4,aw,fp);
   cov*=1.-.55*max(max(b1.z,b2.z),max(s1.z,s2.z))*seen;
   cov=mix(cov,vec3(.030,.056,.020)*b1.y,b1.x*seen*.92);cov=mix(cov,vec3(.024,.048,.022)*b2.y,b2.x*seen*.92);
   cov=mix(cov,vec3(.205,.198,.182)*s1.y,s1.x*seen*.9);cov=mix(cov,vec3(.175,.170,.160)*s2.y,s2.x*seen*.9);
  }
  meadow=mix(meadow,cov,upland*mix(.88,.95,wood));share*=1.-.8*wood*upland;turfN*=1.-.6*upland;
 }
 vec3 G=grav*grav;float gl=dot(G,vec3(.3,.59,.11));
 vec3 sand=G*vec3(.54,.54,.57),trail=G*vec3(.86,.76,.62);
 vec3 talus=mix(vec3(gl),G,.35)*vec3(.98,.95,.90)*(.86+.5*(outcrop.r-.6));
 float beachy=beach/max(max(beach,path),1e-3);
 vec3 loose=mix(mix(trail,sand,beachy),talus,sat(scree-max(beach,path)));
 vec3 base=mix(meadow,loose,share);
 vec3 rockBump=vec3(0);
 float bedded=0.;
 if(rock>.004){
  vec3 tw=pow(abs(norm),vec3(5.));tw/=tw.x+tw.y+tw.z;
  // A slow displacement by unique island data keeps two copies of the
  // photo from ever lining up on a face.
  vec3 warp=vec3(f.a-.5,broad.r-.6,outcrop.r-.6)*vec3(17.,23.,19.)*smoothstep(60.,500.,dist);
  vec3 C;
  stone(world+warp,dpx,dpy,tw,.21,clamp(log2(fp*170.),0.,9.),C,rockBump);
  // Lichen spots are a hand wide. Enlarged by the endless zoom they would turn
  // a cliff into a boulder, so the photo fades to a fine grain with distance
  // and features of a fixed size take over: joints, chutes and ledges.
  float zoom=clamp(log2(fp*170.),0.,9.),close2=1.-smoothstep(2.6,6.2,zoom);
  C=mix(picLod(stoneMap,vec2(.5),10.).rgb,C,mix(.16,1.,close2));rockBump*=mix(.22,1.,close2);
  float farRock=1.-close2;
  if(farRock>.02){
   vec2 face=abs(norm.zx)/(abs(norm.x)+abs(norm.z)+1e-4);
   vec2 h1=vec2(p.x+.21*y,p.y-.17*y)+vec2(a.g-.46,a.b-.5)*13.;
   // Break up persistent stripes with skewed, shorter fracture planes.
   float jl=max(0.,log2(fp*512./33.)-.9),kl=max(0.,log2(fp*512./118.)-.9);
   vec2 j1=vec2(textureLod(grain,vec2(h1.x/33.,y/137.),jl).g,textureLod(grain,vec2(h1.y/33.+.4,y/137.),jl).g);
   vec2 k1=vec2(textureLod(grain,vec2(h1.x/118.+.2,y/371.),kl).g,textureLod(grain,vec2(h1.y/118.+.7,y/371.),kl).g);
   float wall=smoothstep(.86,.62,norm.y),jn=dot(j1,face),kn=dot(k1,face);
   float shadeJ=clamp(1.-(jn-.398)*.48-(kn-.398)*.81,.62,1.29)*(1.-.21*smoothstep(.50,.66,jn))*(1.-.23*smoothstep(.52,.66,kn));
   // Broken rock is made of facets that each face their own way. They are laid
   // out on the face itself, across and up, so none is drawn out down a wall.
   // A facet shows by how it catches the light. Only here and there does the
   // joint beside it gape: outline them all and the cliff is stained glass.
   // The broad lie of the face decides, never fine noise, which would swap the
   // two layouts from one pixel to the next and pepper the wall with dots.
   vec2 wide_=abs(broadN.zx)/(abs(broadN.x)+abs(broadN.z)+1e-4);
   bool lying=broadN.y>.82,east=wide_.x+(outcrop.r-.6)*.3>wide_.y;
   vec2 P=lying?p:east?vec2(p.x,y*.70):vec2(p.y+700.,y*.70);
   vec3 across=lying||east?vec3(1.,0.,0.):vec3(0.,0.,1.),rise=lying?vec3(0.,0.,1.):vec3(0.,.8,0.);
   // Bend the layout smoothly. Detail finer than a facet would shred it.
   vec4 w0=textureLod(grain,P/83.,4.6),w1=textureLod(grain,P/29.+.4,5.2);
   vec2 bent=(w0.rb-vec2(.6,.5))*44.+(w1.rb-vec2(.6,.5))*8.;
   float idB;vec4 fb=blocks(P*vec2(1.,.8)+vec2(311.,97.)+bent*1.3,23.,idB);
   float sa=smoothr(3.6,1.2,fp),sb=smoothr(10.,3.5,fp),gape=smoothstep(.52,.70,w0.b+.6*(w1.g-.4));
   shadeJ*=(1.+sb*.12*(fract(idB*36.29)-.5))*(1.-.42*sb*gape*smoothstep(.01+.05*gape,.0,fb.w+edge*.03));
   // Between the joints the wall is ribs, hollows and small ledges, which
   // shade into one another instead of switching from light to dark.
   float el=max(.45,fp*1.2);vec2 Pc=P+bent*.22;
   // Slabs stay whole for tens of metres; beside them the wall is shattered.
   float shat=smoothstep(.40,.64,w0.g*.7+w1.b*.4);
   float r0=scarp(Pc,fp,shat),rx=scarp(Pc+vec2(el,0.),fp,shat)-r0,ry=scarp(Pc+vec2(0.,el),fp,shat)-r0;
   vec2 fall2=vec2(rx,ry)/el;fall2/=1.+.75*length(fall2);
   shadeJ*=clamp(.70+.045*r0,.62,1.2);
   rockBump-=farRock*(across*(fall2.x*.95-sb*fb.x*.55)+rise*(fall2.y*.95-sb*fb.y*.55));
   // And grain at the limit of sight, as in any photograph of a cliff.
   shadeJ*=1.+edge*.62;
   C*=sqrt(mix(1.,shadeJ,farRock*mix(.55,1.,wall)));
   // The joints also catch the light: slopes of the same two patterns.
   float e1=max(.5,fp),e2=max(1.6,fp);
   vec2 sj=vec2(textureLod(grain,vec2((h1.x+e1)/33.,y/137.),jl).g,textureLod(grain,vec2((h1.y+e1)/33.+.4,y/137.),jl).g)-j1;
   vec2 sk=vec2(textureLod(grain,vec2((h1.x+e2)/118.+.2,y/371.),kl).g,textureLod(grain,vec2((h1.y+e2)/118.+.7,y/371.),kl).g)-k1;
   vec2 tilt=face*(sj/e1*.68+sk/e2*1.74);
   rockBump+=farRock*wall*vec3(clamp(tilt.x,-.7,.7),0.,clamp(tilt.y,-.7,.7));
  }
  vec3 S=C*C;float gray=dot(S,vec3(.3,.59,.11));
  // From afar only the strong contrasts of a face survive the air, so a
  // photograph shows hard darks and lights rather than an even grey.
  {vec3 m0=picLod(stoneMap,vec2(.5),10.).rgb;float g0=dot(m0*m0,vec3(.3,.59,.11));S*=mix(1.,clamp(pow(gray/max(g0,.01),.85),.42,1.75),farRock);gray=dot(S,vec3(.3,.59,.11));}
  // Lichen thins with altitude and gathers where water does not run.
  S=mix(vec3(gray)*vec3(1.02,1.,.965),S,.16+.42*smoothr(420.,140.,y));
  // Beds of the same dip that shaped the cliffs. Dense basalt weathers dark
  // and proud, ashy layers pale and recessed.
  // Only broad noise may bend the beds. Fine noise would curl them into
  // closed loops like a fingerprint.
  float s=bedding(world)+(textureLod(grain,rot(q0,-.487)/571.+.13,4.5).r-.6)*70.+(textureLod(grain,rot(p,.61)/131.,5.5).r-.6)*16.;
  vec2 along=vec2(.0016,.0011);
  vec2 gs=vec2(dot(dpx.xz,along),(dpx.y+.17*dpx.x-.11*dpx.z)/137.)*1.6,gt=vec2(dot(dpy.xz,along),(dpy.y+.17*dpy.x-.11*dpy.z)/137.)*1.6;
  vec2 su=vec2(dot(p,along),s/137.);
  // Nothing thinner than about two metres. Finer lines read as wood grain.
  gs.y=max(abs(gs.y),2.4/137.);float e=max(1.1,fp*.9)/137.;
  vec4 s1=textureGrad(grain,su,gs,gt),s2=textureGrad(grain,su+vec2(0,e),gs,gt);
  float thick=textureGrad(grain,su*vec2(.31,.187)+.4,gs*.187,gt*.187).r;
  // Layering shows on some faces and is shattered or hidden on others.
  bedded=.18+.82*smoothstep(.44,.66,textureLod(grain,rot(q0,1.9)/233.,3.).r+(b.g-.4)*.35-.02);
  float bed=(s1.r-.597)*1.5+(thick-.597)*1.9;
  S*=clamp(1.+bed*bedded,.58,1.47);
  // Thin shadow under each proud layer, and light on its upper lip.
  float lip=(s2.r-s1.r)/(e*137.)*min(2.4,.45+fp*3.);
  vec3 dip=normalize(vec3(.17,1.,-.11));dip=dip-norm*dot(dip,norm);
  rockBump=rockBump*(1.25-.51*farRock)-dip*clamp(lip*2.6,-.55,.55)*bedded;
  // Seepage stains run down from the gullies. The two fixed projections
  // avoid turning world coordinates by a normal that varies per pixel.
  float sl=max(0.,log2(fp*12.));vec2 sw=abs(norm.zx)/(abs(norm.x)+abs(norm.z)+1e-4);
  float stain=textureLod(grain,vec2(p.x/43.+outcrop.g*.4,y/390.),sl).r*sw.x+textureLod(grain,vec2(p.y/43.+outcrop.g*.4+.37,y/390.),sl).r*sw.y;
  float seep=smoothstep(.62,.76,stain+geo.b*.16-.05)*smoothstep(.72,.45,norm.y);
  // Warm exposed ribs and cool, damp cuts remain legible through haze.
  // Use the existing erosion and bedding masks, with no extra height reads.
  float relief=smoothstep(60.,410.,dist)*(1.-smoothstep(.50,.94,norm.y));
  float cut_=smoothstep(.18,.69,hollow+.32*seep+.38*geo.b-.26*ribs);
  float sunward=sat(.5+.55*dot(norm,sun));
  S*=mix(vec3(1.),mix(vec3(1.13,1.065,.98)*(.93+.24*sunward),vec3(.59,.66,.74),cut_),relief);
  // Mineral runoff follows fissures instead of repeating with the albedo.
  // Break long vertical bands into ledges and fans of crumbled stone.
  float ledge=relief*smoothstep(.33,.72,norm.y+bed*.18);
  float mineralBand=smoothstep(.34,.71,thick+.27*broad.b+.14*b.g-.18);
  S=mix(S,vec3(.159,.154,.144)*(.62+.75*mineralBand),.25*relief);
  S*=mix(vec3(1.),vec3(.78,.87,.95),channel*relief*.69);
  S*=1.+.21*ledge-.16*relief*(1.-mineralBand);
  float iron=smoothstep(.39,.75,stain+.15*thick+.20*crack-.11)*relief;
  S*=mix(vec3(1.),vec3(1.12,.91,.78),iron*(1.-seep));
  S*=1.-.42*seep;wetness=max(wetness,seep*.30*rock);
  S*=(1.+.42*tone1)*(1.-.62*crack);
  rockBump+=vec3(leanN.x,0.,leanN.y)*1.5;
  vec3 tone=mix(vec3(.90,.89,.88),vec3(1.06,.98,.87),smoothstep(.45,.75,thick+(broad.g-.4)*.5));
  base=mix(base,S*tone*.78*(.82+.5*mix(v,.5,.6*farRock)),rock);
 }
 // The high-water line follows the wet hollows rather than a level stripe.
 float shoreBand=1.-smoothstep(.06,.46,abs(coast+.14*(c.r-.6)+.11*(d.r-.6)));
 base*=mix(vec3(1.),vec3(.63,.70,.62),shoreBand*(1.-snow));
 wetness=max(wetness,.91*shoreBand*(1.-snow));
 base*=clamp(.94+(c.g-.5)*.4+(d.b-.5)*.26+(b.b-.5)*.12,.55,1.45);
 vec2 groundBump=mix(turfN,gravN,share);
 vec3 bumpy=vec3(groundBump.x,0.,-groundBump.y)*(1.35+.45*far)*(1.-rock)+rockBump*rock*1.35;
 norm=normalize(norm+bumpy*(1.-.86*snow));
 if(snow>.01&&dist<260.){
  // Wind works the surface into low ribs, and the melting rim is a rounded
  // lip a few centimetres thick.
  float nearS=smoothr(260.,60.,dist)*smoothstep(.62,.88,norm.y);vec2 wd=vec2(.86,.51),q=vec2(dot(p,wd)/6.3,dot(p,vec2(-wd.y,wd.x))/1.7);
  float l=max(0.,log2(fp*180.)),r0=textureLod(grain,q,l).r;
  vec2 rib=vec2(textureLod(grain,q+vec2(.006,0.),l).r-r0,textureLod(grain,q+vec2(0.,.012),l).r-r0);
  norm=normalize(norm+nearS*snow*vec3(wd.x*rib.x-wd.y*rib.y,0.,wd.y*rib.x+wd.x*rib.y)*-2.6);
  vec2 g=vec2(dFdx(drift),dFdy(drift));vec3 up2=dpx*g.x/max(dot(dpx,dpx),1e-9)+dpy*g.y/max(dot(dpy,dpy),1e-9);
  float rim=smoothstep(.16,.0,drift)*smoothr(70.,20.,dist);
  norm=normalize(norm-normalize(up2+1e-6)*vec3(1,0,1)*rim*.75*snow);
 }
 // Fine mineral relief underfoot. Rotate the grain away from the large strata.
 if(dist<26.&&fp<.052&&snow<.99){
  vec2 fleck=picGrad(shingleN,rot(p,1.19)*1.63,rot(dpx.xz,1.19)*1.63,rot(dpy.xz,1.19)*1.63).xy-.5;
  fleck=rot(fleck,-1.19);
  float micro=(1.-smoothstep(.008,.052,fp))*(1.-smoothstep(8.,26.,dist))*(1.-snow);
  norm=normalize(norm+vec3(fleck.x,0.,-fleck.y)*micro*(.32+.44*share+.32*rock));
 }
 if(upland>0.)norm=normalize(norm+upland*(1.-rock)*vec3(crowns.r-.5,0.,crowns.g-.5)*2.3);
 base*=1.-.49*wetness;
 // Thin snow near the rim lets the ground through, and last summer's dust
 // has settled on what is left.
 float deep_=smoothstep(.02,.55,drift);snow*=mix(.80+.20*smoothstep(.35,.75,c.r*.6+b.g*.6),1.,deep_);
 base=mix(base,mix(vec3(.66,.66,.64),vec3(.86,.90,.935),mix(.35+.65*smoothstep(.40,.70,a.b*.6+b.r*.4),1.,.35*deep_))*(.95+edge*.22+.10*(outcrop.g-.4)+.10*(d.b-.5)),snow);
 if(dist<380.){
  float k=(1.-smoothstep(105.,380.,dist))*(.62-.22*rock)*(1.-.6*snow);
  norm=normalize(norm+k*vec3(b.g-c.g,(c.r-.51)*rock,b.b-c.b)*.33+k*vec3(c.b-d.b,0,c.g-d.g)*.33);
 }
 float ao=(1.-.45*crack*(1.-snow))*(f.r*(1.12-.23*rock)+.048)*clamp(1.-hollow*.62+(geo.a-.5)*.30,.55,1.15);
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 ao*=mix(1.,pit,(1.-share)*(1.-rock))*mix(1.,crowns.b*crowns.b,upland);
 if(drawn>.5){ // big simple shapes: cliffs in a few planes, meadows in a few greens
  vec3 broad_=normalize(mix(normalize(N),broadN,.35));norm=normalize(mix(broad_,norm,.30*rock));vec3 q=floor(norm*3.5+.5);norm=normalize(mix(norm,normalize(q+1e-4),.62*rock*(1.-snow)));ao=mix(1.,smoothstep(.25,.8,ao),.30);
  float l_=dot(base,vec3(.2126,.7152,.0722));vec3 rock_=mix(vec3(.205,.195,.200),vec3(.300,.270,.245),smoothstep(.40,.62,textureLod(grain,world.xz*.0031+world.y*.0043,1.).r)),turf_=mix(vec3(.082,.150,.036),vec3(.150,.215,.052),smoothstep(.38,.64,textureLod(grain,p*.0165,2.).g))*mix(.78,1.18,smoothstep(.45,.55,textureLod(grain,p*.061,2.).b));
  base=mix(mix(mix(base,turf_,.72*(1.-share)),rock_,.75*rock),vec3(.86,.90,.96),smoothstep(.42,.58,snow));
 }
 vec3 lit=illuminate(base,norm,world,ao,vis,mix(soilGloss,.024,rock)+.30*wetness*(1.-snow)*mix(.35,1.,max(rock,share)));
 // Moss and turf are velvet: their tips catch light when seen from the side.
 if(velvet>.01&&drawn<.5){float side_=pow(1.-sat(dot(normalize(eye-world),norm)),3.);lit+=base*(ambient()*1.1+solar()*vis*skyShade(world)*.55)*side_*velvet*(1.-share)*(1.-rock)*(1.-snow)*.85;}
 // Wet porous ground absorbs light before a reflective film collects.
 if(pass<.5&&wetness>.012&&dist<245.&&coast>-.15&&!below(normalize(world-eye))){
   vec3 V=normalize(world-eye);
   float hollows=sat(.51+(.49-b.r)*1.42+(.49-c.g)*.72+(.5-grav.g)*.25);
   float reservoir=flatness*sat(.58+.43*share)*(1.-snow);
   float pool=reservoir*smoothstep(.59,.84,hollows+.32*wetness-.23)*smoothstep(.31,.88,wetness);
   vec2 ripple=rainRings(p,dist);
   pool=max(pool,.86*swash.y*(1.-rock));
   float film=sat(wetness*(.020+share*.27+rock*.20)*mix(1.,pit,.7)+pool);
   vec3 filmN=normalize(mix(norm,vec3(0,1,0),pool*.967)+vec3(ripple.x,0,ripple.y)*.17);
   vec3 R=reflect(V,filmN);
   float grazing=pow(1.-sat(dot(-V,filmN)),4.);
   float fresnel=.030+.70*grazing;
   float opening=smoothstep(-.08,.17,R.y);
   vec3 reflected=mix(horizon(R)*.79,ambient()*1.21,sat(R.y*1.55));
   float highlight=pow(sat(dot(R,sun)),mix(36.,420.,pool));
   if(swash.y>.01&&abs(wetLevel(p)-level)<.1){
    // Sand still wet from the last wave mirrors what the sea beside it does.
    vec3 ref=R*vec3(1,-1,1);vec2 tc=.5+vec2(dot(ref,seenSide)/aspect,dot(ref,seenUp))/(2.28*seenLens*max(.08,dot(seenFront,ref))),e=min(tc,1.-tc);
    reflected=mix(reflected,textureLod(mirrorTex,clamp(tc,.001,.999),2.2).rgb,swash.y*smoothstep(0.,.08,min(e.x,e.y)));
   }
   reflected*=1.-.98*cavern;
   highlight*=1.-cavern;
   reflected*=mix(.23,1.,opening)*(1.-.56*f.g);
   reflected+=solar()*vis*highlight*3.4;
   float footprint=(1.-smoothstep(120.,245.,dist))*film;
   lit=mix(lit,reflected,footprint*(fresnel+.044*pool));
   lit+=ambient()*length(ripple)*(.045+.112*pool)*footprint;
 }
 color=vec4(lit,sunShare);
}
