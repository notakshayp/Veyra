// Dead skin, torn cloth, matted hair and blood, in the light of the island.
in vec3 world,nrm,tng,gone,cast_,sewn;in vec2 uv;in float flip_,row_,shade_;out vec4 color;
uniform sampler2D skinA,skinN,herd;uniform vec4 herdIs; // x: 1 for hair, which has holes; y: 1 far away, where wounds and slopes no longer show; z: which of the seven
void main(){
 vec4 a4=texture(skinA,uv);if(herdIs.x>.5&&a4.a<.42)discard;if(pass>1.5){color=vec4(0.);return;}
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 int y=int(row_+.5);vec4 about=texelFetch(herd,ivec2(42,y),0); // how this one was dyed: shade of the clothes, paleness, grime, how long dead
 vec4 n4=texture(skinN,uv);vec3 flat_=cross(dFdx(world),dFdy(world));if(dot(flat_,world-eye)>0.)flat_=-flat_;vec3 face=nrm+flat_*(.02/max(length(flat_),1e-7));face/=max(length(face),1e-3); // a corner where many faces meet may have no direction of its own
 vec3 N=face,base=pow(a4.rgb,vec3(2.2));float rough=n4.z,gloss_=0.;
 if(herdIs.y<.5){vec3 n;n.xy=n4.xy*2.-1.;n.z=sqrt(max(1.-dot(n.xy,n.xy),.02));vec3 T=tng-N*dot(tng,N);float t2=dot(T,T);if(t2>1e-5){T/=sqrt(t2);vec3 B=cross(N,T)*(flip_<0.?-1.:1.);N=normalize(T*n.x+B*n.y+N*n.z);}}
 // Clothes come in other colours; skin only pales. The atlas keeps them apart.
 bool cloth=herdIs.z<2.5?uv.x>.5&&uv.y<.5:sewn.y<1.45&&abs(sewn.x)<.62&&sewn.y>.12;float l=dot(base,vec3(.2126,.7152,.0722));
 if(cloth){float bloody=clamp((base.r-1.6*max(base.g,base.b))*14.,0.,1.);float h=fract(about.x*7.31+floor(uv.x*4.)*.37); // shirt and trousers are dyed apart
  vec3 dye=h<.16?vec3(.62,.80,1.32):h<.30?vec3(1.):h<.46?vec3(1.32,.98,.68):h<.58?vec3(1.22,1.05,.72):h<.68?vec3(1.45,.62,.55):h<.80?vec3(.80,.98,.92):vec3(.95,1.,1.10);base=mix(mix(base,min(l,.42)*dye,.35+.5*step(.3,fract(about.x*3.7)))*mix(.40,1.10,fract(about.x*13.7)),base*.8,bloody);rough=mix(rough,.92,.6*(1.-bloody));}
 else base=mix(base,l*vec3(.95,1.02,.94),.06+.22*about.y)*mix(.78,1.02,about.y);
 base*=mix(.45,1.,shade_);float dirt=smoothstep(.42,.75,lump(sewn*vec3(6.,4.,6.)+about.w*40.))*(.35+.55*smoothstep(1.1,.1,sewn.y));base=mix(base,vec3(.050,.038,.026)*(.6+l*2.),dirt*about.z);
 // Where rounds went in.
 if(herdIs.y<.5)for(int i=0;i<4;i++){vec4 w=texelFetch(herd,ivec2(43+i,y),0);if(w.w<=0.)break;vec3 d=sewn-w.xyz;float r=length(d)/w.w+.45*(lump(sewn*46.+float(i)*7.)-.5),run=length(vec3(d.x,max(0.,d.y),d.z))/w.w+max(0.,-d.y)/w.w*.28+.7*(lump(sewn*vec3(60.,9.,60.))-.5);
   float in_=1.-smoothstep(.28,.42,r),wet_=1.-smoothstep(.75,1.25,min(r,run));base=mix(base,vec3(.046,.0035,.003),wet_*.88);base=mix(base,vec3(.010,.001,.001),in_);rough=mix(rough,.40,wet_*.8);}
 base=min(base,vec3(.46));rough=clamp(rough,.36,1.);vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v;if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);vec3 dx=dFdx(N),dy=dFdy(N);rough=sqrt(sat(rough*rough+min(.18,.35*(dot(dx,dx)+dot(dy,dy)))));
 if(rain>.02||wet>.05){float w=sat(max(rain*1.4,wet*.6))*(.35+.65*sat(N.y+.5));base*=mix(1.,.62,w);rough=mix(rough,rough*.55+.05,w);}
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=dist>14.?3:5;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.2?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);vis*=clamp(shade_*1.02,0.,1.);
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),r2=rough*rough,q=r2*r2,d=nh*nh*(q-1.)+1.,k=(rough+1.);k=k*k*.125;float n1=sat(nl),G=n1*nv/((n1*(1.-k)+k)*(nv*(1.-k)+k)),F=.04+.96*pow(1.-sat(dot(V,H)),5.);
 vec3 direct=(base*n1+vec3(q/(3.14159*d*d)*3.14159*G*F/max(4.*n1*nv,.02))*n1)*dir*vis;if(!cloth)direct+=base*vec3(.24,.07,.04)*dir*vis*sat(.32-abs(nl-.04));
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open),low=mix(.45,1.,smoothstep(.0,.9,sewn.y))*clamp(shade_*1.02,0.,1.); // legs stand among grass and other legs
 vec3 R=reflect(v,N),soft=(base*amb*low+mix(ambient()*.35,mix(horizon(R),ambient()*1.2,.5),smoothstep(-.3,.3,R.y))*(.04+.35*pow(1.-nv,5.)*(1.-rough))*(1.-rough*.6)*low)*inside;
 if(torchAt.w>.003){vec3 l2,e=torchOn(world,l2);soft+=e*(base*sat(dot(N,l2))+pow(sat(dot(N,normalize(l2+V))),mix(60.,8.,rough))*.10*(1.-rough));}
 if(abs(flashAt.w)>.001){vec3 l2,e=flashOn(world,l2);soft+=e*(base*sat(dot(N,l2))+pow(sat(dot(N,normalize(l2+V))),24.)*.08*(1.-rough));}
 const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
