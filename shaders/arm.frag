// Metal, polymer, cloth and leather at arm's length, under the same sun, sky,
// cave light, headlamp and muzzle flash as everything else on the island.
uniform vec4 contactView;
uniform float canopyNear; // trees close by take most of the open sky
in vec3 held,nrm,tng,sewn;in vec2 uv;in float flip_,sky_;out vec4 color;
uniform sampler2D skinA,skinN,armSun;uniform vec4 armLens,sunX,sunY,sunZ;uniform int cloth;uniform vec4 ownInk;uniform vec4 kiln,marksOn,flashHeld,receiver[3],runeState,runeTime; // flash in the camera's space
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
void main(){
 // Solid casters need depth alone. No cutouts on this rig.
 if(armLens.z>.5){color=vec4(0.);return;}
 // Arms have their own projection and MSAA target. Both depths are
 // forward distances in metres. Leave a small bias for TAA jitter.
 float contactShade=1.;
 if((contactView.z>.002||cloth==5)&&held.z<-.12){
  float raw=textureLod(depthTex,gl_FragCoord.xy*contactView.xy,0.).r;
  float gap=.150001/max(1.000015-(2.*raw-1.),1e-7)+held.z;
  // Transparent black reveals the nearer scene. Farther weapon
  // samples are hidden too, so we can retain early depth rejection.
  if(gap<-.035){color=vec4(0.);return;}
  contactShade=1.-.23*(1.-smoothstep(-.035,.12,gap));
 }
 vec3 base,N=normalize(nrm);float rough,metal,packed_=1.,blood=0.;
 if(cloth==5){
  // Counterwound fibres follow the tube UVs. Fade their normals before
  // the weave gets smaller than a pixel on the line above the player.
  float material_=floor(flip_*3.175+.5);
  vec3 T=normalize(tng);
  if(material_<.5){
   vec2 twist=uv.x*7.+vec2(1.,-1.)*uv.y*134.;
   float detail_=1.-smoothstep(.18,.64,max(fwidth(twist.x),fwidth(twist.y)));
   vec2 weave=sin(6.2831853*twist);
   float lay=(weave.x+.30*weave.y)*detail_;
   base=vec3(.055,.048,.037)*(.92+.34*lay);
   N=normalize(N+.26*detail_*(T*weave.x+cross(T,N)*(.8*weave.x+.25*weave.y)));
   rough=.67+.09*lay;metal=.08;
  }else if(material_<2.5){
   float ridges=sin(uv.y*2300.)*(1.-smoothstep(.0006,.002,fwidth(uv.y)));
   base=material_<1.5?vec3(.29,.32,.34):vec3(.62,.194,.022);
   metal=.86;rough=.30+.08*ridges;
   N=normalize(N+T*ridges*.16);
  }else{base=vec3(.022,.026,.030);rough=.69;metal=.08;}
  if(uv.x>6.){
   // Scuffed cabin paint. Coordinates stay on the sill as the head turns.
   float wear=lump(vec3(uv*49.,1.)),grain=lump(vec3(uv*220.,2.));
   base*=.50+.40*wear+.16*grain;
   base+=vec3(.14)*smoothstep(.76,.93,wear)*smoothstep(.5,.8,grain);
   rough=.58+.27*grain;
  }
 }else if(uv.x>9.5){
  base=projectorFinish(sewn,floor(uv.x)-10.,metal,rough);
  if(uv.x>21.9)base=ownFinish(sewn,step(uv.x,22.9),ownInk.rgb,metal,rough);
  // The needle is drawn where the pressure really is.
  vec3 q=(sewn-vec3(.064,.109,-.014))*1000.;vec3 d=vec3(dot(q,vec3(.9899,0.,.1415)),dot(q,vec3(-.0576,.9133,.4032)),dot(q,vec3(.1292,.4073,-.9041)));float r=length(d.xy);
  if(d.z>3.55&&r<18.6){float m=floor(uv.x)-10.;
   if(r<11.4||m>5.5&&m<7.5&&r<11.9){base=vec3(.62,.545,.36)*(.80+.30*lump(sewn*210.));metal=.05;rough=.42;} // the painted needle of the casting goes
   base*=1.-.50*smoothstep(12.,18.5,r)*lump(sewn*95.);
   float a=3.14159*(1.23-1.46*clamp(kiln.x,-.03,1.06));vec2 n=vec2(cos(a),sin(a));float along=dot(d.xy,n),off=abs(dot(d.xy,vec2(-n.y,n.x)));
   vec2 s_=d.xy+vec2(-1.0,1.3);float sa=dot(s_,n),so=abs(dot(s_,vec2(-n.y,n.x)));float aa=max(fwidth(d.x)+fwidth(d.y),.02);
   base*=1.-.55*(1.-smoothstep(.7,1.5+aa,so))*step(-4.,sa)*step(sa,15.5);
   float w=mix(1.25,.35,clamp(along/15.5,0.,1.)),hand=(1.-smoothstep(w-aa*.5,w+aa*.5,off))*step(-4.5,along)*step(along,15.8);hand=max(hand,1.-smoothstep(2.3-aa*.5,2.3+aa*.5,r));
   base=mix(base,mix(vec3(.30,.020,.010),vec3(.02),step(r,2.3)),hand);rough=mix(rough,.40,hand);
   base=mix(base,base*vec3(1.25,.55,.45),.55*smoothstep(.78,1.,kiln.y)*(.6+.4*sin(kiln.w*19.)));}
 }else if(cloth==2){
  float radius_=length(sewn.xy);
  float inside_=step(.005,sewn.z)*(1.-smoothstep(.00250,.00288,radius_));
  float neck=smoothstep(.012,.021,sewn.z);
  float primer=(1.-smoothstep(.0016,.0024,radius_))*(1.-step(-.0224,sewn.z));
  base=mix(vec3(.76,.49,.19),vec3(.53,.46,.36),primer)*(1.-.27*neck-.68*inside_);
  rough=.24+.16*neck+.25*inside_;metal=1.-.76*inside_;
 }
 else{
  vec4 n4=texture(skinN,uv),a4=texture(skinA,uv);vec3 T=normalize(tng-N*dot(tng,N)),B=cross(N,T)*(flip_<0.?-1.:1.),n=n4.xyz*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));N=normalize(T*n.x+B*n.y+N*n.z);
  base=pow(a4.rgb,vec3(2.2));if(cloth>=3){
   metal=0.;base=uniformDye(base,sewn,cloth==4?6.:2.);
   rough=cloth==4?clamp(n4.z,.46,.79):clamp(n4.z,.72,.98);
   packed_=n4.w;
  }else{
   vec2 m=n4.ba;
   metal=cloth==1?0.:m.g;
   rough=clamp(m.r,mix(.51,.24,metal),.97);
  }
 }
 if(cloth==0&&marksOn.y>0.&&uv.x<9.5){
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
 }
 if(marksOn.x>0.&&cloth!=2&&cloth!=5){
  // It arrives as drops: many fine ones, fewer large, most of them on whatever
  // was nearest to the body. The large ones run. It is wet, so it stands a
  // little proud, shines, and is dark where it is thick and red where it is not.
  float much=marksOn.x,ahead_=.55+.60*sat((-held.z-.16)*2.1),tall=0.;vec2 lean=vec2(0.);
  for(int k=0;k<3;k++){float n=k==0?62.:k==1?150.:360.;vec3 q=sewn*n+float(k)*13.7;if(k==0)q.y*=.52;vec3 c=floor(q),f=q-c-.5;vec2 h=c.xy+c.z*vec2(37.,91.);
   float id=rnd(h),keep=much*ahead_*(k==0?.20:k==1?.36:.62);if(id>keep)continue;vec3 o=(vec3(rnd(h+5.1),rnd(h+11.3),rnd(h+23.9))-.5)*.42;vec3 d=f-o;float big_=rnd(h+41.7);float R=(.09+.30*big_*big_)*smoothstep(0.,.25,(keep-id)/max(keep,.01)+.15);
   d+=.10*(lump(sewn*n*2.6)-.5);float t_=1.-smoothstep(.55,1.,length(d)/max(R,.01));if(t_>tall){tall=t_;lean=d.xy/max(R,.01);}}
  float smear_=smoothstep(.70,.80,lump(sewn*vec3(31.,17.,31.)+4.)*.62+lump(sewn*vec3(143.,61.,143.))*.38+.20*(much*ahead_-.80));
  tall=max(tall,smear_*.55*step(.25,much));
  if(tall>0.){vec3 wetRed=mix(vec3(.120,.0042,.0030),vec3(.026,.0010,.0009),smoothstep(.15,.80,tall));base=mix(base,wetRed,smoothstep(.0,.30,tall)*.97);
   blood=smoothstep(.0,.35,tall);rough=mix(rough,.17+.10*lump(sewn*210.),blood);metal*=1.-blood;N=normalize(N+(tng*lean.x+cross(N,tng)*lean.y)*.42*blood*(1.-smoothstep(.7,1.,tall)));}
 }
 // Hands and weather have been at all of it: dust in the grain, oil where it is
 // held, bright steel only where paint has gone. Nothing is one even finish.
 if(blood<.5&&cloth!=5){
  float g1=lump(sewn*vec3(38.,44.,38.)),g2_=lump(sewn*vec3(151.,163.,151.)),g3=lump(sewn*vec3(610.,590.,610.)),l_=dot(base,vec3(.2126,.7152,.0722));
  float dust=smoothstep(.42,.78,g1*.6+g2_*.4)*(.35+.65*sat(toWorld(N).y*.7+.4));
  base=mix(mix(vec3(l_),base,cloth==2||uv.x>21.9?1.:.74),vec3(.115,.098,.074),dust*(cloth==2?.05:cloth>=3?.16:.13));metal*=1.-.35*dust;
  if(cloth<2){rough=clamp(rough+.20*(g2_-.45)+.12*(g3-.5)+.16*dust+.05,.28,.97);base*=.82+.36*g3*(1.-metal*.6);}
  else if(cloth>=3){vec2 th=sewn.xy*1500.;float fade=1.-smoothstep(.35,1.2,max(fwidth(th.x),fwidth(th.y)));base*=1.+.26*fade*sin(th.x)*sin(th.y);rough=clamp(rough+.10,.62,1.);}
 }
 vec3 V=normalize(-held);if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);
 // Normal maps that change faster than the pixels sparkle; spend that as roughness.
 vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(toWorld(N).y+.5));w*=1.-blood;base*=mix(1.,.62,w*(1.-metal));rough=mix(rough,rough*.55+.05,w);}
 vec3 p=eye+toWorld(held),W=toWorld(N),v=toWorld(V),L=lightVec(),Ls=vec3(dot(L,side),dot(L,up),-dot(L,front));
 vec4 roofed=hollowLight(p);float open=smoothstep(.30,.54,roofed.x),occ=cloth==2?1.:sat(sky_*1.02)*packed_;
 vec3 dir=keyLight();
 float skyAccess=skyShade(p);
 float vis=dot(N,Ls)>0.?ownShade(held,N)*skyAccess*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(p+W*.03);
 vec3 f0=mix(vec3(.04+.012*blood),base,metal),c=lobe(N,V,Ls,f0,base,rough,metal)*dir*vis;
 vec3 amb=islandBounce(W,L,dir,open*skyAccess);float inside=mix(skyOn(roofed,W)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(-v,W);float nv=max(dot(N,V),0.);vec3 F=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);vec2 ab=vec2(-1.04,1.04)*(min(sq(1.-rough),exp2(-9.28*nv))*(1.-rough)+.0425-.0275*rough)+vec2(1.-rough*.0275-.572*rough,rough*.022);ab.x=1.-rough*.45;
 inside*=1.-.58*canopyNear;
 c+=(base*(1.-metal)*amb*occ+around(R,rough,dir,open)*F*ab.x*mix(occ,1.,.25)*sat(occ+.35*nv))*inside;
 if(cloth==2){
  // Dark receiver and a narrow strip of bright sky roll across the
  // cylindrical wall as the case tumbles. The recessed primer is dull.
  float rim_=1.-sat(nv),skyLine=1.-smoothstep(.06,.38,abs(R.y-.32));
  float receiver_=smoothstep(.58,.95,dot(R,normalize(-side+front*.3)));
  c*=mix(.48,1.08,smoothstep(-.75,.9,W.y))*(1.-.62*receiver_);
  c+=ambient()*inside*base*metal*(.95*skyLine+.43*rim_*rim_);
  c*=1.-.58*(1.-smoothstep(.0004,.0013,length(sewn.xy)));
 }
 // Cloth keeps a pale edge where its fibres catch the sky.
 if(cloth==1||cloth==3)c+=base*ambient()*pow(1.-nv,3.)*.55*occ*inside;
 if(flashAt.w<0.){vec3 l,e=flashOn(p+front*.3,l);vec3 lh=vec3(dot(l,side),dot(l,up),-dot(l,front));c+=lobe(N,V,lh,f0,base,rough,metal)*e*(.25+.75*occ)+base*e*.10*occ;}
 if(torchAt.w>.003){vec3 l,e=torchOn(p+front*.55,l);vec3 lh=normalize(vec3(.05,.16,.02)-held);c+=lobe(N,V,lh,f0,base,rough,metal)*e*.07*(.3+.7*occ);}
 if(flashHeld.w>.001){vec3 l=flashHeld.xyz-held;float d2=dot(l,l);l/=sqrt(d2);c+=lobe(N,V,l,f0,base,rough,metal)*vec3(1.,.66,.33)*flashHeld.w*.010/(d2+.006)*(.4+.6*occ);}
 if(drawn>.5){
  float t=smoothstep(.0,.05,dot(N,Ls)+.04)*mix(1.,smoothstep(.2,.5,vis),1.-.85*clouds);vec3 b=flatPaint(mix(base,vec3(dot(base,vec3(.333))),.35)*mix(1.25,.85,metal)+.006);
  c=b*(ambient()*mix(vec3(.62,.66,.92),vec3(1.16,1.12,1.06),t)*inside*mix(.6,1.,smoothstep(.25,.5,occ))+dir*t*.85*step(.001,vis));
  c+=(b*.8+.05)*ambient()*smoothstep(.80,.86,dot(W,normalize(vec3(.25,.85,.1)-front*.35)))*metal*inside; // one clean glint along the top of the steel
  if(flashAt.w<0.){vec3 l,e=flashOn(p+front*.3,l);c+=b*e*smoothstep(.0,.1,dot(W,l));}
  if(torchAt.w>.003){vec3 l,e=torchOn(p+front*.55,l);c+=b*e*.10*t;}
  if(flashHeld.w>.001){vec3 l=flashHeld.xyz-held;float d2=dot(l,l);l/=sqrt(d2);c+=b*vec3(1.,.62,.28)*flashHeld.w*.016/(d2+.006)*smoothstep(.05,.15,dot(N,l));}
  c*=1.-.9*smoothstep(.24,.14,nv);
 }
 if(uv.x>9.5&&kiln.y>.3)c+=vec3(1.,.17,.025)*pow(kiln.y,4.)*1.7*smoothstep(.52,.67,sewn.z)*(.55+.45*lump(sewn*130.));
 color=vec4(min(c*contactShade,vec3(40.)),1.);
}
