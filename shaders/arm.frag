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
 vec3 base,N=normalize(nrm);float rough,metal,packed_=1.,blood=0.;
 if(cloth==2){base=vec3(.78,.50,.20);rough=.24;metal=1.;}
 else{
  vec4 n4=texture(skinN,uv),a4=texture(skinA,uv);vec3 T=normalize(tng-N*dot(tng,N)),B=cross(N,T)*(flip_<0.?-1.:1.),n=n4.xyz*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));N=normalize(T*n.x+B*n.y+N*n.z);
  base=pow(a4.rgb,vec3(2.2));if(cloth>=3){
   metal=0.;base=uniformDye(base,sewn,cloth==4?6.:2.);
   rough=cloth==4?clamp(n4.z,.46,.79):clamp(n4.z,.72,.98);
   packed_=n4.w;
  }else{
   vec3 m=texture(skinM,uv).rgb;
   metal=cloth==1?0.:m.g;
   rough=clamp(m.r,mix(.51,.24,metal),.97);
  }
 }
 // One stamped return mark across the left cheek of the receiver. Use
 // millimetres in the weapon's bind frame so it stays put during recoil.
 vec3 engraving=vec3(0.);
 if(cloth==0&&marksOn.y>0.){
  vec4 local_=vec4(sewn,1.);
  vec3 pos=1000.*vec3(dot(receiver[0],local_),dot(receiver[1],local_),dot(receiver[2],local_));
  float pistol=step(.5,marksOn.w)*(1.-step(1.5,marksOn.w));
  float ak=step(1.5,marksOn.w)*(1.-step(2.5,marksOn.w));
  float pump=step(2.5,marksOn.w)*(1.-step(3.5,marksOn.w));
  // Axial profile in mm, measured at the crown of each mesh. Keep the
  // handguard, slide and magazine tube out of the barrel finish.
  float smg=step(3.5,marksOn.w);
  float inset=544.3-312.1*pistol+72.6*ak+126.*pump-213.9*smg-pos.z;
  float axisY=84.4-30.9*pistol-18.*ak-4.4*pump-19.9*smg;
  float radius=length(vec2(pos.x,pos.y-axisY));
  float rim=10.-2.6*pistol+1.9*pump-2.7*smg;
  float bore=3.1+1.5*pistol+1.1*ak+6.*pump+1.4*smg;
  float barrel=(1.-smoothstep(rim,rim+.85,radius))*(1.-smoothstep(71.,86.,inset+69.*pistol+41.*smg));
  float lathe=max(.34,.65*fwidth(inset));
  float crown=1.-smoothstep(.5,1.4,inset);
  float polish=1.-smoothstep(.68,.68+lathe,min(abs(inset-1.5),abs(inset-9.)));
  float steel=barrel*(1.-.82*crown*(1.-smoothstep(bore,bore+.75,radius)));
  vec3 blue=mix(vec3(.061,.073,.091),vec3(.138,.149,.161),smoothstep(3.,33.,inset));
  base=mix(base,blue+.21*base+.093*polish,steel);
  metal=mix(metal,.88,steel);
  rough=mix(rough,.38-.12*polish+.07*crown,steel);
  float aperture=barrel*crown*(1.-smoothstep(bore-.7,bore+.35,radius));
  base=mix(base,vec3(.0025),aperture);metal*=1.-aperture;rough=mix(rough,.92,aperture);
  float center=68.-13.*pistol-7.*ak-14.*pump;
  vec2 p=vec2(pos.z-(41.+30.*pistol),pos.y-center);
  p*=1.+.40*pistol;
  // Two interlocked open spearheads with a single unbroken shaft.
  float d=min(cutStroke(vec2(p.x,abs(p.y)),vec2(-10.,0.),vec2(-3.,6.)),
              cutStroke(vec2(p.x,abs(p.y)),vec2(10.,0.),vec2(3.,6.)));
  d=min(d,cutStroke(p,vec2(-10.,0.),vec2(10.,0.)));
  float cheek=smoothstep(4.,8.,pos.x)*(1.-smoothstep(28.,32.,pos.x));
  float aa=clamp(.55*fwidth(d),.16,1.1);
  float line=cheek*(1.-smoothstep(.46-aa,.63+aa,d));
  float bevel=cheek*(1.-smoothstep(.9-aa,1.17+aa,d));
  base=mix(base,vec3(.012,.008,.005),bevel);
  base=mix(base,vec3(.42,.218,.076),line);
  metal=mix(metal,.91,line);rough=mix(rough,.38,line);
  float sweep=1.-smoothstep(0.,6.,abs(p.x-15.+30.*runeState.y));
  float scant=1.-smoothstep(.06,.28,runeState.x);
  float heat=.12*marksOn.y+.055*marksOn.z+1.7*sweep*runeState.y+.51*runeState.z;
  engraving=mix(vec3(1.,.42,.11),vec3(1.,.09,.02),scant)*line*(heat+.20*scant);
  // One small permanent cut per milestone for this crossing.
  for(int i=0;i<3;i++){
   vec2 mark=p-vec2(-4.+4.*float(i),-5.);
   float cut=cutStroke(mark,vec2(-.64,-1.4),vec2(.64,1.4));
   float fill=step(float(i)+.5,runeTime.z)*cheek*(1.-smoothstep(.46-aa,.65+aa,cut));
   base=mix(base,vec3(.45,.26,.082),fill);metal=mix(metal,.85,fill);
   engraving+=vec3(1.,.53,.17)*fill*(.16+.85*runeState.z);
  }
  // A nick on the rear left edge catches warm light at full charge.
  vec2 notch=vec2(pos.z+22.,pos.y-center-7.);
  float ready=step(.999,runeState.w)*(.72+.13*runeTime.y);
  float nick=cheek*(1.-smoothstep(.55,1.35,cutStroke(notch,vec2(-1.2,-2.5),vec2(1.2,2.5))));
  engraving+=vec3(1.,.58,.23)*nick*(ready+1.65*runeTime.x);
 }
 if(marksOn.x>0.&&cloth!=2){
  float spatter=lump(sewn*115.+2.7)*.64+lump(sewn*vec3(59.,11.,59.))*.36;
  float film=smoothstep(.82,.89,spatter+marksOn.x*.19);
  base=mix(base,vec3(.034+.043*marksOn.x,.003,.002),film);
  blood=film;rough=mix(rough,.83-.20*marksOn.x,film);metal*=1.-film;engraving*=1.-film;
 }
 vec3 V=normalize(-held);if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);
 // Normal maps that change faster than the pixels sparkle; spend that as roughness.
 vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(toWorld(N).y+.5));w*=1.-blood;base*=mix(1.,.62,w*(1.-metal));rough=mix(rough,rough*.55+.05,w);}
 vec3 p=eye+toWorld(held),W=toWorld(N),v=toWorld(V),L=lightVec(),Ls=vec3(dot(L,side),dot(L,up),-dot(L,front));
 vec4 roofed=hollowLight(p);float open=smoothstep(.30,.54,roofed.x),occ=cloth==2?1.:sat(sky_*1.02)*packed_;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());
 float vis=dot(N,Ls)>0.?ownShade(held,N)*skyShade(p)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(p+W*.03);
 vec3 f0=mix(vec3(.04-.018*blood),base,metal),c=lobe(N,V,Ls,f0,base,rough,metal)*dir*vis;
 float up_=.5+.5*W.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,W)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(-v,W);float nv=max(dot(N,V),0.);vec3 F=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);vec2 ab=vec2(-1.04,1.04)*(min(sq(1.-rough),exp2(-9.28*nv))*(1.-rough)+.0425-.0275*rough)+vec2(1.-rough*.0275-.572*rough,rough*.022);ab.x=1.-rough*.45;
 c+=(base*(1.-metal)*amb*occ+around(R,rough,dir,open)*F*ab.x*mix(occ,1.,.25)*sat(occ+.35*nv))*inside;
 // Cloth keeps a pale edge where its fibres catch the sky.
 if(cloth==1||cloth==3)c+=base*ambient()*pow(1.-nv,3.)*.55*occ*inside;
 if(flashAt.w<0.){vec3 l,e=flashOn(p+front*.3,l);vec3 lh=vec3(dot(l,side),dot(l,up),-dot(l,front));c+=lobe(N,V,lh,f0,base,rough,metal)*e*(.25+.75*occ)+base*e*.10*occ;}
 if(torchAt.w>.003){vec3 l,e=torchOn(p+front*.55,l);vec3 lh=normalize(vec3(.05,.16,.02)-held);c+=lobe(N,V,lh,f0,base,rough,metal)*e*.34*(.3+.7*occ);}
 if(flashHeld.w>.001){vec3 l=flashHeld.xyz-held;float d2=dot(l,l);l/=sqrt(d2);c+=lobe(N,V,l,f0,base,rough,metal)*vec3(1.,.66,.33)*flashHeld.w*.010/(d2+.006)*(.4+.6*occ);}
 c+=engraving;
 color=vec4(min(c,vec3(40.)),1.);
}
