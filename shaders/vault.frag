// Bedrock. The mesh carries every break larger than a hand's breadth; this
// adds what weather, water and cooling left on the faces between them.
in vec3 world,slab;in vec2 worn;in vec2 stuff; // lime; 1/3 root, 2/3 moss, 1 fungus
out vec4 color;uniform float clay;
#undef pic
#define pic(m,uv) texture(soils,vec3(uv,m),-.8)
vec2 plane(vec3 v,int ax){return ax==0?v.zy:ax==1?v.xz:v.xy;}
void main(){later=uvec4(0u);
 if(pass>1.5){color=vec4(1);return;}
 vec3 p=world,V=p-eye;float dist=length(V);V/=dist;
 bool raven=p.x>-900.,mirror=pass>.5;
 vec3 n=slab/max(length(slab),1e-4),face=n;
 // Where a block is cut off by the turf its far side can be seen from within.
 bool inner=dot(n,V)>.02&&stuff.y<=.2;if(inner){n=-n;face=n;}
 float fp=dist*lens*2.*pixelY,fine=1.-smoothstep(9.,34.,dist);
 vec4 sky=hollowLight(p+n*.9);float day=sat(sky.x*1.9);
 if(stuff.y>.2){
  if(dot(n,V)>0.)n=-n;
  float g0=texture(grain,vec2(p.x+p.z,p.y*.35)*3.1).g,g3=texture(grain,vec2(p.x-p.z,p.y)*9.).r;vec3 c;float tr=0.;
  if(stuff.y<.5){c=mix(vec3(.050,.034,.022),vec3(.145,.105,.070),g0)*(.6+.8*g3);
   // Planks left in the damp for longer than anyone remembers.
   if(stuff.x>.5){float w1=texture(grain,vec2(dot(p.xz,vec2(.7,.71))*.21,p.y*2.3+p.x*.3)).g,rot=texture(grain,p.xz*.9+p.y*.7).r;c=mix(vec3(.016,.014,.012),vec3(.072,.066,.054),smoothstep(.22,.62,w1))*(.4+.8*g3);c=mix(c,vec3(.022,.026,.014),smoothstep(.58,.76,rot)*.8);c*=1.-.85*smoothstep(.88,.95,rot+.35*g3);}}
  else if(stuff.y<.8){c=mix(vec3(.034,.050,.012),vec3(.115,.140,.030),g0*.7+.5*g3);tr=.5;}
  else{c=mix(vec3(.40,.33,.235),vec3(.60,.53,.42),g3)*mix(1.,.55,stuff.x);tr=.35;}
  shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
  color=vec4(shade(c*(1.-.35*wet),n,p,.35+.65*worn.x,landShadow(p),.03,.35,tr),sunShare);return;
 }
 // Mostly one side of the stone faces out; the second only near a turn.
 vec3 w=pow(abs(n),vec3(6.));w=max(w-.28*max(w.x,max(w.y,w.z)),0.);w/=max(dot(w,vec3(1.)),1e-6);vec3 blend_=w;
 float side_pick;
 // Where two sides meet, the stone's own grain decides which one shows, so the
 // seam wanders like a break in the rock. A dither here would weave a pattern
 // over every rounded edge as soon as the eye moves.
 {vec3 j=textureLod(grain,(p.xz+p.y*vec2(.61,-.47))*1.7,0.).rgb-vec3(.6,.4,.5),j2=textureLod(grain,(p.zx+p.y*vec2(-.53,.71))*6.1,0.).rgb-vec3(.6,.4,.5);
  vec3 k=w+j*.75+j2*.5;k=mix(vec3(-9.),k,step(vec3(.17),w)); // only sides that really face out
  float r=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));side_pick=fract(r*7.31);
  w=k.x>=k.y&&k.x>=k.z?vec3(1.,0.,0.):k.y>=k.z?vec3(0.,1.,0.):vec3(0.,0.,1.);
  // Within reach the switch itself would show as short dashes, so blend there.
  if(dist<11.+9.*j.x)w=blend_;}
 bool close=dist<70.&&!mirror;
 float r1=textureLod(grain,p.xz/37.+p.y*vec2(.011,.017),0.).r-.6;
 // Photographed stone at two sizes, turned against each other.
 vec3 tex=vec3(0.),big=vec3(0.),bump=vec3(0.);
 vec4 g1=vec4(0.),g2=vec4(0.);vec2 lean=vec2(0.);float crack=0.,chip=0.;vec3 leanN=vec3(0.);
 for(int k=0;k<3;k++){
  if(w[k]<=0.)continue;
  vec2 q=plane(p,k),a=q*.47+float(k)*.31,b=vec2(.8*q.x+.6*q.y,.8*q.y-.6*q.x)*.137+r1*.4;
  vec3 B0=pic(stoneMap,b).rgb;big+=w[k]*B0;vec2 t=.8*(pic(stoneN,b).xy-.5);
  if(close){tex+=w[k]*pic(stoneMap,a).rgb;t+=pic(stoneN,a).xy-.5;}else tex+=w[k]*mix(vec3(.38),B0,.6);
  bump+=w[k]*(k==0?vec3(0.,t.y,t.x):k==1?vec3(t.x,0.,-t.y):vec3(t.x,t.y,0.));
  g1+=w[k]*texture(grain,q*.21+float(k)*.17);g2+=w[k]*texture(grain,q*1.31+float(k)*.43);
  if(w[k]>.45&&dist<42.&&!mirror){ // finer joints than the mesh can hold
   float id,id2;vec2 q2=raven?q*vec2(1.,.8):q*vec2(.8,1.3);
   vec4 B=blocks(q2,.62,id),B2=blocks(q2+19.,.21,id2);
   float s1=smoothr(42.,16.,dist)*smoothstep(.56,.72,g1.r),s2=smoothr(20.,6.,dist)*smoothstep(.40,.62,g1.g);
   vec2 l=B.xy*.42*s1+B2.xy*.30*s2;leanN+=w[k]*(k==0?vec3(0.,l.y,l.x):k==1?vec3(l.x,0.,l.y):vec3(l.x,l.y,0.));
   crack+=w[k]*max(s1*smoothstep(.07+fp*2.,.0,B.w),.6*s2*smoothstep(.09+fp*5.,.0,B2.w));chip+=w[k]*(s1*(fract(id*31.7)-.5)+.5*s2*(fract(id2*31.7)-.5));
  }
 }
 vec3 pores=g2.xyz-.5;
 // Beds run through the whole hill, so a band met on one wall is met again
 // on the next.
 float bed=raven?p.y+.34*p.x-.22*p.z:p.y+.10*p.x+.16*p.z;
 float b1=textureLod(grain,vec2(bed*.071,.37),1.).r,b2=textureLod(grain,vec2(bed*.33,.71),1.5).g,b3=texture(grain,vec2(bed*1.7+.2*g1.g,(p.x+p.z)*.012)).g;
 float gray=dot(tex*tex,vec3(.3,.59,.11)),grayB=dot(big*big,vec3(.3,.59,.11));
 float body=sqrt(max(gray*grayB,1e-4))/.135;
 vec3 stone;
 if(raven)stone=mix(vec3(.052,.056,.062),vec3(.088,.084,.080),smoothstep(.5,.72,b1+.3*r1))*(.55+.62*body);
 else{
  // Tuff and flow by turns. In the open it weathers to the colour of the
  // mountain behind it.
  stone=mix(vec3(.118,.122,.120),vec3(.205,.190,.165),smoothstep(.48,.70,b1));
  stone*=mix(vec3(1.),vec3(1.34,1.25,1.12),smoothstep(.45,.95,day)*(1.-.6*hollowMap(p).z));
  stone=mix(stone,vec3(.215,.150,.088),smoothstep(.52,.66,b2)*.55);                        // baked, rusty horizons
  stone*=.42+.72*body;stone=mix(stone,stone*tex*2.2,.35);
 }
 stone*=(1.+.30*chip)*(.90+.26*(b3-.4))*(.86+.4*g1.b);
 // Water finds the same seams for ages. It darkens some, stains others with
 // iron and leaves lime where it dries. Everything runs straight down.
 vec2 side_=abs(n.zx)/(abs(n.x)+abs(n.z)+1e-3);float wall=smoothstep(.80,.45,abs(n.y)),under_=smoothstep(-.25,-.8,n.y);
 float along=side_pick>side_.x?p.z+1.3:p.x; // one direction per pixel, like the stone itself
 float run=texture(grain,vec2(along*.31+.05*g1.g,p.y*.021)).r,run2=texture(grain,vec2(along*.83+.7,p.y*.034)).g;
 // Only some stretches of wall weep. Between them the stone is dry.
 float weeps=smoothstep(.50,.72,textureLod(grain,vec2(p.x+.7*p.z,p.y*.6)/47.,0.).r*.6+textureLod(grain,vec2(p.z-.6*p.x,p.y*.5)/19.+.3,0.).r*.4);
 float seepage=(raven?.02:.05)-.16*(1.-weeps);
 float wetStreak=smoothstep(.62-seepage,.78-seepage,run+.10*(run2-.4))*wall;
 float lime=weeps*smoothstep(.50,.66,run2+.35*(run-.6))*smoothstep(.55,.72,b2+.25*g1.r)*wall;
 float iron=smoothstep(.47,.62,run2*.6+run*.5-.02+.2*(b1-.6))*smoothstep(.50,.62,textureLod(grain,p.xz/23.+p.y*.02,0.).g+.08);
 vec4 map=hollowMap(p);
 float under=1.-smoothstep(.04,.30,day);
 lime=max(lime,under*under_*smoothstep(.71,.86,g1.r+.25*(g2.g-.4))*.35);
 // Damp: rain and spray outside, seepage and the breath of the water within.
 float foot=raven?0.:smoothr(1.5,.05,p.y-43.);
 float damp=max(max(wet*(1.-under)*smoothstep(-.2,.3,n.y+.4),map.z*(1.-under)*.9),max(foot,under*(raven?.42:.62)));
 damp=max(damp*(.55+.75*g1.r),wetStreak*mix(.35,1.,max(under,max(wet,map.z))));damp=sat(damp);
 if(stuff.x>.5){lime=1.;wetStreak*=.4;crack=0.;}
 stone=mix(stone,vec3(.46,.42,.35)*(.6+.6*gray/.135),lime*(raven?.32:.55)*(1.-.4*wetStreak));
 stone=mix(stone,vec3(.235,.105,.042)*(.45+.8*body),iron*(raven?.42:.36)*wall);
 stone*=1.-.62*wetStreak*(1.-.5*lime);
 // Where rock has broken away most recently it is clean; corners are worn.
 float edge=sat(worn.y*2.-1.);
 stone*=1.+.55*smoothstep(.15,.7,edge)*(.4+.9*g2.r);
 // Living things need light. Moss sits on ledges, a thin green film
 // reaches further in, and past that there is only stone.
 float lit=smoothstep(.015,.20,day),upward=n.y+bump.y*.5;
 float cushion=g1.g*.6+g2.g*.4;
 float moss=smoothstep(.10,.55,upward*.62+(cushion-.4)*1.5+.42*damp+.22*map.z-.30)*lit*smoothstep(-.35,.15,n.y)*(raven?.62:1.);
 float film=smoothstep(.45,.75,run+.3*g1.r+.25*damp-.05)*smoothstep(.006,.06,day)*(1.-smoothstep(.45,.9,day)*.7)*(raven?.35:.8);
 vec3 mossC=mix(vec3(.020,.032,.008),vec3(.092,.118,.022),smoothstep(.18,.66,cushion)*(.5+.8*g2.b));
 stone=mix(stone,vec3(.040,.060,.022)*(.5+.8*body),film*.62);
 float lichen=smoothstep(.58,.70,g1.r+.22*(g2.g-.4))*smoothstep(.45,.9,day)*(1.-damp)*(1.-moss);
 stone=mix(stone,mix(vec3(.30,.31,.25),vec3(.38,.28,.09),step(.72,fract(g1.b*5.7))),lichen*.34);
 // Loose ground: broken stone, then grit, then silt in the lowest places.
 float flat_=smoothstep(.72,.93,face.y),low=1.-worn.x;
 vec3 grit=vec3(0.);vec2 gritN=vec2(0.);float ground_=0.,silt=0.;
 if(flat_>.01){
  vec2 q=p.xz;vec3 a=pic(shingle,q*.61).rgb,b=pic(shingle,vec2(q.y,-q.x)*.23+.3).rgb;
  ground_=flat_*smoothstep(.34,.62,.30+.55*g1.r+.9*low+.5*under-.25*edge-.5*moss)*(1.-.72*smoothstep(.5,.9,day));
  silt=ground_*smoothstep(.52,.74,g1.r*.8+.5*low+.25*damp);
  grit=a*a*b*2.1;grit*=raven?vec3(.36,.37,.40):vec3(.60,.55,.47);grit=mix(grit,vec3(dot(grit,vec3(.33))),.35);
  grit=mix(grit,(raven?vec3(.045,.043,.042):vec3(.115,.090,.062))*(.75+.6*g2.r),silt*.8);
  gritN=(pic(shingleN,q*.61).xy-.5)*(1.-.75*silt);
 }
 vec3 base=mix(stone,grit,ground_);
 // Out in the weather, soil has gathered on the flats and the heath grows
 // over from the slope behind. Moss keeps to the edges and the damp.
 float open_=smoothstep(.55,.9,day),turf=flat_*open_*smoothstep(.30,.50,g1.r*.55+textureLod(grain,p.xz/19.,0.).r*.45+.22*low-.30*edge+.06);
 // At the outer rim of the rebuilt hill a low bank shows where it meets the
 // mountain. It is overgrown like the slope behind it, not bare stone.
 {int hi=raven?1:0;vec2 b0=vec2(p.x-hollowAt[hi].x,hollowAt[hi].y-p.z),b1=hollowSize[hi].xy/hollowSize[hi].w-b0;float rim_=min(b0.x,min(b1.x,b1.y));if(b0.y>45.)turf=max(turf,smoothstep(16.,8.,rim_+3.*(g1.r-.6))*smoothstep(.4,.55,day));}
 moss*=1.-.55*open_*flat_*(1.-map.z*.5)*smoothstep(.35,.62,textureLod(grain,p.zx/7.,0.).g+.10);
 base=mix(base,mossC,moss*(1.-.55*ground_)*(1.-.8*turf));
 vec2 sodB=vec2(0.);
 if(turf>.01){
  vec2 sodAt=vec2(p.x*.83+p.z*.55,p.z*.83-p.x*.55)*.13;vec3 sod=pic(sodMap,sodAt).rgb;float sl=dot(sod*sod,vec3(.3,.59,.11))/.135;
  vec3 heath=mix(vec3(.105,.094,.052),vec3(.056,.076,.030),smoothstep(.35,.75,g1.g+.45*map.z))*mix(.55,1.25,sat(sl*.8));
  base=mix(base,heath,turf);sodB=(pic(sodN,sodAt).xy-.5)*turf*1.4;
 }
 bump=mix(bump,vec3(gritN.x,0.,-gritN.y)*1.3,ground_);
 bump=mix(bump,vec3(sodB.x,0.,-sodB.y)*1.4,turf);
 float soft=max(moss*(1.-ground_),.7*turf),pit=1.;
 vec2 pile_=p.xz+p.y*vec2(.37,-.29),pq=dFdx(pile_),pr=dFdy(pile_);
 // The same pile as the open turf: cushions, stems and the dark between.
 if(soft>.02&&dist<70.&&!mirror){
  float n0=smoothr(70.,16.,dist)*min(1.,soft*1.25);vec2 q=p.xz+p.y*vec2(.37,-.29);
  float sf=strewField(q);vec2 mx=vec2(.4,-.4);
  vec4 h1=strewn(q,1.7,pq,pr,sf,true),h2=strewn(vec2(q.y,-q.x),5.3,vec2(pq.y,-pq.x),vec2(pr.y,-pr.x),sf,false),h3=strewn(q+q.yx*mx,13.,pq+pq.yx*mx,pr+pr.yx*mx,sf,false);
  float pile=h1.g*.42+h2.b*.34+h3.g*.24,low2=smoothstep(.27,.50,pile);
  // More than one moss here too: bright cushions, dark mats, drier gold.
  vec2 kind=strew2(q,2.3,9.)+vec2(.24*(g2.g-.4),.24*(g2.r-.6));float bright_=smoothstep(.02,.07,kind.x),mat_=smoothstep(.03,.08,kind.y)*(1.-bright_),gold_=smoothstep(-.03,-.09,kind.x)*(1.-mat_)*(1.-.6*map.z);
  base=mix(base,mix(mix(base,vec3(.074,.092,.022)*(.5+.8*low2),.65*bright_),vec3(.028,.044,.018)*(.6+.7*low2),.65*mat_),n0*lit);base=mix(base,vec3(.098,.080,.030)*(.5+.8*low2),.55*gold_*n0*lit);
  base*=mix(1.,.42+1.0*low2+.35*(h3.b-.5),n0*.86);base=mix(base,base*mix(vec3(1.12,.93,.72),vec3(.86,1.08,.80),smoothstep(.35,.65,h2.r)),n0*.7);
  bump+=n0*vec3(h1.r-.6+(h2.r-.6)*1.5+h3.r-.6,0.,h1.b-.5+(h2.g-.4)*1.5+h3.g-.4)*1.5;pit=mix(1.,.45+.55*low2,n0);
 }
 n=normalize(n+bump*mix(1.55,.5,soft)*(1.-.6*smoothstep(20.,90.,dist))+leanN*(1.-ground_)*(1.-soft)+pores*vec3(.24,.24,.24)*fine*(1.-silt));
 base*=1.-.38*crack*(1.-ground_)*(1.-.5*soft);
 // Standing water in the hollows of the floor.
 float dip=smoothstep(.62,.80,g1.r*.55+.55*textureLod(grain,p.xz*.083,0.).r)*smoothstep(.93,.985,face.y)*ground_;
 float pool=dip*smoothstep(.35,.7,damp)*(1.-smoothstep(25.,60.,dist));
 vec2 ring=vec2(0.);
 if(pool>.01&&under>.2){ // drops from the roof
  vec2 c=floor(p.xz*.9),d=fract(p.xz*.9)-.5-.5*(vec2(rnd(c),rnd(c+7.))-.5);float age=fract(time*.21+rnd(c+3.)*7.)*4.7,l=length(d)/.9,f=l-age*.38;
  ring=d/max(l,.02)*sin(f*62.)*exp(-abs(f)*20.)*exp(-age*2.1)*step(age,2.);}
 base*=1.-.55*damp*(1.-.4*soft);base=mix(base,base*.55,pool);
 n=normalize(mix(n,normalize(vec3(ring.x*.5,1.,ring.y*.5)),pool*.96));
 float ao=(.16+.84*max(worn.x*worn.x,inner?.35:0.))*(1.-.35*crack)*mix(1.,.75,ground_*low)*pit;
 // Out in the open an overhang also sees the bright land and low sky before it.
 ao*=1.+2.4*sat(-face.y)*smoothstep(.45,.9,day);
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 float vis=landShadow(vec3(p.x,max(p.y,h0(p.xz)+1.),p.z));
 float gloss=(.014+.075*damp*(.3+1.1*g2.g))*(1.-.85*soft)+.45*pool;
 vec3 col=shade(base,n,p+face*.03,ao,vis,gloss,0.,0.);
 // Wet stone picks up whatever opening it faces.
 if((damp*(1.-.8*soft)>.10||pool>.01)&&dist<60.&&!mirror){
  vec3 R=reflect(V,n);float gz=pow(1.-sat(dot(-V,n)),5.),f=.022+.075*gz,fp2=.03+.80*gz; // broken stone never turns into a mirror
  float see=glimpse(p+n*.4,R)*max(pool,smoothstep(.10,.18,damp*(1.-.8*soft)))*smoothstep(60.,40.,dist);
  col+=mix(ambient()*1.2,horizon(R),.4*(1.-under))*see*(f*damp*(1.-.8*soft)*(1.-pool)+fp2*pool)*ao*exp(-dist*.012);
 }
 if(clay>0.)col=vec3(.22)*(.45+.55*dot(face,normalize(vec3(.35,.8,.45))))*(.3+.7*worn.x)*exp(-dist*.012);
 color=vec4(col,sunShare);
}
