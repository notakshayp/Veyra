// Dark crystal, lit from within and by the sky.
uniform vec4 veins[3];
in vec3 world,nrm,gone,cast_,sewn;in float glow_,shade_,kind_;out vec4 color;
void main(){
 if(pass>1.5){color=vec4(0.);return;}vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,N=normalize(cross(dFdx(world),dFdy(world)));if(dot(N,V)<0.)N=-N;vec3 face=N,base=vec3(.055,.0015,.006);
 float inner=lump(sewn*2.89+V*1.7),core=pow(sat(1.-abs(2.*lump(sewn*1.785+V*.9+7.)-1.)),5.),in_=lump(sewn*vec3(9.,3.,9.)*.16+V*2.3),rough=.08;
 vec3 lit=vec3(.34,.0024,.012)*(.05+.42*inner*inner*inner*in_+1.3*core*inner*in_)*(.12+glow_)*(.25+.75*pow(sat(dot(N,V)),2.));
 vec3 dx=dFdx(N),dy=dFdy(N);float spread=min(.18,.30*(dot(dx,dx)+dot(dy,dy)));rough=sqrt(sat(rough*rough+spread));float film=sqrt(.015+spread);
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=3;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.5?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);
 if(kind_>.5){
  float weather=lump(sewn*3.1)*.68+lump(sewn*14.3)*.32;
  float fine=lump(sewn*vec3(66.,196.,24.));
  vec3 wood=mix(vec3(.047,.023,.014),vec3(.19,.103,.053),fine*.65+weather*.35);
  vec3 fabric=mix(vec3(.22,.042,.012),vec3(.46,.165,.032),weather);
  vec3 stone=mix(vec3(.053,.064,.07),vec3(.25,.25,.24),weather*weather+.13*fine);
  vec3 paint=shade_<.25?wood:shade_<.45?vec3(.033,.041,.038):shade_<.63?fabric:shade_<.82?stone:vec3(.55,.48,.32);
  paint*=.63+.48*weather+.14*fine;
  vec3 fill=ambient()*(.35+.39*sat(N.y+.25))+.015;
  vec3 light=dir*vis*sat(nl);
  if(torchAt.w>.003){vec3 l,e=torchOn(world,l);fill+=e*.55*sat(dot(l,N));}
  if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);fill+=e*sat(dot(l,N));}
  float ember=1.-smoothstep(.018,.060,abs(weather-.64+.18*(fine-.5)));
  vec3 embers=vec3(1.,.36,.038)*glow_*ember*step(.41,shade_);
  color=vec4(air(paint*(fill+light)+embers,v,dist,world.y),sat(length(light)/max(.001,length(fill+light))));return;
 }
 // Local space matches the three hit capsules in raid::shot.
 for(int i=0;i<3;i++){
  vec3 a=veins[i].xyz;
  vec3 axis=vec3(-a.x,0.,-a.z)*.6;
  vec3 offset=sewn-a;
  vec3 diff=offset-axis*clamp(dot(offset,axis)/max(.001,dot(axis,axis)),0.,1.);
  float radius=length(diff);
  float crack=abs(diff.y+.135*sin(11.*diff.x+5.*diff.z)+.12*(lump(sewn*23.)-.5));
  float thin=1.-smoothstep(.018,.057,crack);
  float edge=1.-smoothstep(.36,.62,radius);
  lit+=veins[i].w*edge*(vec3(.40,.046,.004)+vec3(2.5,.96,.24)*(thin+.4*exp(-9.*crack)));
 }
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),n1=sat(nl),F=.04+.96*pow(1.-sat(dot(V,H)),5.),a=rough*rough,d=nh*nh*(a*a-1.)+1.,k=(rough+1.);k=k*k*.125;float s1=a*a/(d*d)*F/max(4.*(n1*(1.-k)+k)*(nv*(1.-k)+k),.02)*n1,b=film*film+.0009,e2=nh*nh*(b-1.)+1.,s2=min(b/(e2*e2)*F*.25,24.)*n1*shade_;
 vec3 direct=(base*n1+base*vec3(1.05,.46,.34)*(sat(.36-abs(nl-.02))*.55+.54*pow(sat(dot(v,L)*.5+.5),3.))+vec3(s1+s2))*dir*vis;
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(v,N);float fr=min(.42,.04+.96*pow(1.-nv,5.));vec3 mirror=mix(amb*.55,mix(horizon(R),ambient()*1.25,smoothstep(0.,.6,R.y)),smoothstep(-.18,.16,R.y)),soft=(base*amb*1.2+mirror*fr*1.18)*shade_*inside;
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l)*.36;float n2=dot(N,l),h2=sat(dot(N,normalize(l+V)));soft+=e*(base*sat(n2)+base*vec3(1.2,.35,.2)*sat(.35-abs(n2))*.6+(pow(h2,40.)*.10+pow(h2,420.)*1.1)*step(0.,n2));}
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);soft+=e*(base*sat(dot(N,l))+pow(sat(dot(N,normalize(l+V))),90.)*.5);}
 soft+=lit*(.55+2.4*(1.-daylight()));const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
