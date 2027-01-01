// Cloth, webbing, leather and skin in the light of the island.
in vec3 world,nrm,tng,gone,cast_,sewn;in vec2 uv;in float flip_,shelter;out vec4 color;
uniform sampler2D skinA,skinN,skinM;uniform vec4 ownInk;uniform vec4 manIs; // x: 0 the soldier's own pictures, 1 the weapon's, 2 dark glass. y: 1 for bare skin and eyes, z: material slot + 1 for what is dyed; round the eyes the skin is left alone
vec3 sheen(vec3 R,float rough,vec3 dir,float open){
 float e=.06+rough*.9;vec3 zenith=ambient()*1.25,sky=mix(horizon(R),zenith,smoothstep(0.,.55,R.y)),ground=(dir*max(sun.y,0.)*.55*open+ambient())*vec3(.115,.110,.075);
 return mix(ground,mix(sky,ambient()*1.05,rough*.75),smoothstep(-e,e,R.y+.04));}
vec3 lobe(vec3 N,vec3 V,vec3 L,vec3 f0,vec3 a,float rough,float metal){
 vec3 H=normalize(V+L);float nl=sat(dot(N,L)),nv=max(dot(N,V),.03),nh=sat(dot(N,H)),vh=sat(dot(V,H)),r2=rough*rough,q=r2*r2,d=nh*nh*(q-1.)+1.,D=q/(3.14159*d*d),k=(rough+1.);k=k*k*.125;
 float G=nl*nv/((nl*(1.-k)+k)*(nv*(1.-k)+k));vec3 F=f0+(1.-f0)*pow(1.-vh,5.);return (a*(1.-metal)*(1.-F)+3.14159*D*G*F/max(4.*nl*nv,.02))*nl;}
void main(){
 // Backpedalling and strafing can move the pack through the lens. The
 // first-person torso belongs below the eye. Keep full geometry in mirrors.
 if(manIs.w>.5 && (world.y>eye.y-.27 || dot(world-eye,world-eye)<.10))discard;
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u); // resolve.frag follows him by this
 vec3 base,N=normalize(nrm);float rough,metal=0.,occ=1.;
 if(uv.x>9.5){
  base=projectorFinish(sewn,floor(uv.x)-10.,metal,rough);if(uv.x>21.9)base=ownFinish(sewn,step(uv.x,22.9),ownInk.rgb,metal,rough);
 }else if(manIs.x>1.5){base=vec3(.012);rough=.09;}
 else{
  vec4 n4=texture(skinN,uv),a4=texture(skinA,uv);vec3 n;n.xy=n4.xy*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));vec3 T=normalize(tng-N*dot(tng,N)),B=cross(N,T)*(flip_<0.?-1.:1.);N=normalize(T*n.x+B*n.y+N*n.z);
  base=pow(a4.rgb,vec3(2.2));if(manIs.x<.5){
   float id=manIs.z;
   float hardware=(abs(id-1.)<.5||abs(id-3.)<.5)?smoothstep(.58,.94,a4.a):0.;
   if(id>.5)base=uniformDye(base,sewn,id);else base*=1.25;
   metal=hardware*smoothstep(.018,.12,max(base.r,max(base.g,base.b)));
   rough=id>7.5?clamp(n4.z,.21,.32):id>6.5?clamp(n4.z,.44,.86):
         id>4.5?clamp(n4.z,.46,.79):mix(clamp(n4.z,.72,.98),clamp(n4.z,.28,.55),metal);
   occ=n4.w;
  }else{vec3 m=texture(skinM,uv).rgb;rough=m.r;metal=m.g;occ=sat(shelter*1.02);}
  rough=clamp(rough,.16,1.);
 }
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v;if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);
 vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(N.y+.5));base*=mix(1.,.62,w*(1.-metal));rough=mix(rough,rough*.55+.05,w);}
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight()),face=normalize(nrm);
 float vis=dot(N,L)>0.?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012)*mix(.35,1.,occ);
 vec3 f0=mix(vec3(.04),base,metal),direct=lobe(N,V,L,f0,base,rough,metal)*dir*vis;
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(v,N);float nv=max(dot(N,V),0.);vec3 F=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);
 vec3 soft=(base*(1.-metal)*amb*occ+sheen(R,rough,dir,open)*F*(1.-rough*.45)*mix(occ,1.,.25)*sat(occ+.35*nv))*inside;
 if(manIs.x<.5&&manIs.z<4.5)soft+=base*ambient()*pow(1.-nv,3.)*.5*occ*inside; // cloth keeps a pale edge
 if(manIs.y>.5&&manIs.z<7.5){float nl=dot(N,L);soft+=base*vec3(.30,.09,.045)*dir*vis*sat(.35-abs(nl-.05));} // blood under skin at the edge of the light
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l);soft+=lobe(N,V,l,f0,base,rough,metal)*e*(.4+.6*occ);}
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);soft+=lobe(N,V,l,f0,base,rough,metal)*e*(.4+.6*occ)*.5;}
 const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);
 color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
