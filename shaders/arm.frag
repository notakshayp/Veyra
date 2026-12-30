// Metal, polymer, cloth and leather at arm's length, under the same sun, sky,
// cave light, headlamp and muzzle flash as everything else on the island.
in vec3 held,nrm,tng,sewn;in vec2 uv;in float flip_,sky_;out vec4 color;
uniform sampler2D skinA,skinN,skinM,armSun;uniform vec4 armLens,sunX,sunY,sunZ;uniform int cloth;uniform vec4 marksOn,flashHeld,receiver[3],runeState,runeTime; // flash in the camera's space
vec3 toWorld(vec3 v){return side*v.x+up*v.y-front*v.z;}
float ownShade(vec3 p,vec3 n){
 vec4 q=vec4(p+n*.0022,1.);vec3 s=vec3(dot(sunX,q),dot(sunY,q),dot(sunZ,q))*.5+.5;if(any(lessThan(s.xy,vec2(.004)))||any(greaterThan(s.xy,vec2(.996))))return 1.;
 float a=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))),lit=0.,t=1./float(textureSize(armSun,0).x);
 for(int i=0;i<8;i++){float r=sqrt((float(i)+.5)/8.)*2.3*t,b=a+float(i)*2.3999632;lit+=step(s.z-.0016,textureLod(armSun,s.xy+vec2(cos(b),sin(b))*r,0.).r);}
 return lit/8.;}
// The surroundings a glossy face mirrors: sky above, lit ground below, softer when rough.
vec3 around(vec3 R,float rough,vec3 dir,float open){
 float e=.06+rough*.9;vec3 zenith=ambient()*1.25,sky=mix(horizon(R),zenith,smoothstep(0.,.55,R.y)),ground=(dir*max(sun.y,0.)*.55*open+ambient())*vec3(.115,.110,.075);
 return mix(ground,mix(sky,ambient()*1.05,rough*.75),smoothstep(-e,e,R.y+.04));}
vec3 lobe(vec3 N,vec3 V,vec3 L,vec3 f0,vec3 a,float rough,float metal){
 vec3 H=normalize(V+L);float nl=sat(dot(N,L)),nv=max(dot(N,V),.03),nh=sat(dot(N,H)),vh=sat(dot(V,H)),r2=rough*rough,q=r2*r2,d=nh*nh*(q-1.)+1.,D=q/(3.14159*d*d),k=(rough+1.);k=k*k*.125;
 float G=nl*nv/((nl*(1.-k)+k)*(nv*(1.-k)+k));vec3 F=f0+(1.-f0)*pow(1.-vh,5.);return (a*(1.-metal)*(1.-F)+3.14159*D*G*F/max(4.*nl*nv,.02))*nl;}
float cutStroke(vec2 p,vec2 a,vec2 b){
 vec2 v=b-a;
 return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
void main(){
 vec3 base,N=normalize(nrm);float rough,metal,packed_=1.;
 if(cloth==2){base=vec3(.78,.50,.20);rough=.24;metal=1.;}
 else{
  vec4 n4=texture(skinN,uv),a4=texture(skinA,uv);vec3 T=normalize(tng-N*dot(tng,N)),B=cross(N,T)*(flip_<0.?-1.:1.),n=n4.xyz*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));N=normalize(T*n.x+B*n.y+N*n.z);
  base=pow(a4.rgb,vec3(2.2));if(cloth==3){metal=a4.a*smoothstep(.012,.05,max(base.r,max(base.g,base.b)));base=max(blackCamo(base,sewn),vec3(.007));rough=clamp(n4.z,.16,1.);packed_=n4.w;}else{vec3 m=texture(skinM,uv).rgb;rough=clamp(m.r,.16,1.);metal=m.g;} // 3: the soldier's own sleeves and gloves
 }
 if(marksOn.x>0.&&cloth!=2){
  float spatter=lump(sewn*115.+2.7)*.64+lump(sewn*vec3(59.,11.,59.))*.36;
  float film=smoothstep(.82,.89,spatter+marksOn.x*.19);
  base=mix(base,vec3(.034+.043*marksOn.x,.003,.002),film);
  rough=mix(rough,.61-.43*marksOn.x,film);metal*=1.-film;
 }
 vec3 V=normalize(-held);if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);
 // Normal maps that change faster than the pixels sparkle; spend that as roughness.
 vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(toWorld(N).y+.5));base*=mix(1.,.62,w*(1.-metal));rough=mix(rough,rough*.55+.05,w);}
 vec3 p=eye+toWorld(held),W=toWorld(N),v=toWorld(V),L=lightVec(),Ls=vec3(dot(L,side),dot(L,up),-dot(L,front));
 vec4 roofed=hollowLight(p);float open=smoothstep(.30,.54,roofed.x),occ=cloth==2?1.:sat(sky_*1.02)*packed_;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());
 float vis=dot(N,Ls)>0.?ownShade(held,N)*skyShade(p)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(p+W*.03);
 vec3 f0=mix(vec3(.04),base,metal),c=lobe(N,V,Ls,f0,base,rough,metal)*dir*vis;
 float up_=.5+.5*W.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,W)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(-v,W);float nv=max(dot(N,V),0.);vec3 F=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);vec2 ab=vec2(-1.04,1.04)*(min(sq(1.-rough),exp2(-9.28*nv))*(1.-rough)+.0425-.0275*rough)+vec2(1.-rough*.0275-.572*rough,rough*.022);ab.x=1.-rough*.45;
 c+=(base*(1.-metal)*amb*occ+around(R,rough,dir,open)*F*ab.x*mix(occ,1.,.25)*sat(occ+.35*nv))*inside;
 // Cloth keeps a pale edge where its fibres catch the sky.
 if(cloth==1||cloth==3)c+=base*ambient()*pow(1.-nv,3.)*.55*occ*inside;
 if(flashAt.w<0.){vec3 l,e=flashOn(p+front*.3,l);vec3 lh=vec3(dot(l,side),dot(l,up),-dot(l,front));c+=lobe(N,V,lh,f0,base,rough,metal)*e*(.25+.75*occ)+base*e*.10*occ;}
 if(torchAt.w>.003){vec3 l,e=torchOn(p+front*.55,l);vec3 lh=normalize(vec3(.05,.16,.02)-held);c+=lobe(N,V,lh,f0,base,rough,metal)*e*.34*(.3+.7*occ);}
 if(flashHeld.w>.001){vec3 l=flashHeld.xyz-held;float d2=dot(l,l);l/=sqrt(d2);c+=lobe(N,V,l,f0,base,rough,metal)*vec3(1.,.66,.33)*flashHeld.w*.010/(d2+.006)*(.4+.6*occ);}
 // A small pair of cuts in the receiver. The cut stays fixed in mesh space.
 if(cloth==0&&marksOn.y>0.){
  vec4 v=vec4(sewn,1.);
  vec3 pos=vec3(dot(receiver[0],v),dot(receiver[1],v),dot(receiver[2],v));
  // Narrow longitudinal cut on the stock, side plates and upper rail.
  float pistol=step(.5,marksOn.w)*(1.-step(1.5,marksOn.w));
  float smg=step(3.5,marksOn.w),pump=step(2.5,marksOn.w)*(1.-smg);
  float center=mix(.067,.052,pistol)-.012*pump;
  float z0=mix(-.153,-.041,max(pistol,pump));
  float spacing=mix(.036,.026,pistol);
  float along=(pos.z-z0)/spacing;
  float cell=floor(along);
  float rail=1.-smoothstep(.005,.011,abs(pos.x));
  float sideband=(pos.y-center)/spacing;
  float topband=pos.x/spacing;
  float topFace=step(center+.017,pos.y)*rail;
  float band=mix(sideband,topband,topFace);
  vec2 p=vec2(fract(along)-.5,band);
  vec2 q=abs(p);
  // A fork, a pair of strokes around a spine, and a closed diamond.
  float d=cutStroke(q,vec2(.0,.05),vec2(.25,.28));
  float spine=cutStroke(p,vec2(0.,-.35),vec2(0.,.35));
  float diamond=cutStroke(q,vec2(0.,.34),vec2(.24,0.));
  float style=mod(cell+marksOn.w,3.);
  d=style<1.?min(d,spine):style<2.?min(diamond,spine):min(diamond,d);
  // Bind each optional blessing to its own notch in the engraving.
  float unlocked=mod(floor(runeTime.z/exp2(clamp(cell-1.,0.,5.))),2.)*step(1.,cell)*(1.-step(7.,cell));
  if(unlocked>.5)d=min(d,cutStroke(q,vec2(.17,.03),vec2(.38,.27)));
  float aa=clamp(fwidth(d)*.55,.009,.062);
  float field=step(0.,cell)*(1.-step(8.,cell))*(1.-smoothstep(.35,.46,q.y))*(1.-smoothstep(.118,.132,pos.y));
  float ink=field*(1.-smoothstep(.032-aa,.043+aa,d));
  float glow=field*exp(-13.*d);
  float supply=smoothstep(cell,cell+1.,runeState.x*8.);
  float wave=1.-smoothstep(0.,1.2,abs(cell-(1.-runeState.y)*10.+1.));
  float low=1.-smoothstep(.08,.29,runeState.x);
  float flash=runeState.z;
  vec3 gold=mix(vec3(1.,.36,.067),vec3(1.,.065,.012),low);
  float energy=(.34+marksOn.y*.74+marksOn.z*.22)*supply;
  vec3 heat=gold*(energy+wave*runeState.y*2.6)+vec3(1.5,.91,.45)*flash;
  // Frost gathers on the rear etching as Breakwater charges. The entire
  // inlay turns sea-blue for half a second when the wave is released.
  float ready=step(.999,runeState.w);
  float frost=smoothstep(.08,.98,runeState.w)*(.32+ready*(.9+.25*runeTime.y));
  float rear=1.-smoothstep(.0,1.,cell);
  heat+=vec3(.10,.83,1.65)*(frost*rear+1.9*runeTime.x);
  c=mix(c,c*.18+vec3(.032,.018,.010),ink*.93)+heat*(ink*.85+glow*.36);
  // A separate split knot on the very back of the receiver, visible from
  // the shoulder even when the rifle hides the longitudinal lettering.
  vec2 knot=abs(vec2(pos.x,pos.y-center)/(.026-.007*pistol));
  float back=(1.-smoothstep(-.011,.032,pos.z))*smoothstep(z0-.12,z0-.06,pos.z);
  float kd=min(cutStroke(knot,vec2(.07,.53),vec2(.38,0.)),cutStroke(knot,vec2(.05,.03),vec2(.49,.38)));
  float line=1.-smoothstep(.045,.115,kd);
  c+=back*vec3(.07,.82,1.62)*(line+.29*exp(-9.*kd))*(frost+2.*runeTime.x);
 }
 color=vec4(min(c,vec3(40.)),1.);
}
