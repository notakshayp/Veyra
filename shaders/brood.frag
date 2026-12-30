// Bloodless skin with a wet film over it: what is under the skin shows through,
// what is on the skin runs down it, and the sky lies on both.
in vec3 world,nrm,gone,cast_,sewn,ax,ay;in vec4 info;in float row_,stuff,along_;out vec4 color;
uniform sampler2D rows;uniform vec4 paleIs; // x: 1 far away, where pores and drops no longer show
float ridge(vec3 p){float a=1.-abs(2.*lump(p)-1.);return a*a;}
float hide(vec3 p){ // pores, creases drawn across the body, and beads of wet
 float crease=pow(ridge(p*vec3(26.,70.,26.)+2.6*lump(p*17.)),3.),fine=ridge(p*vec3(95.,170.,95.)+2.*lump(p*60.)),pore=smoothstep(.55,.2,lump(p*420.)),bead=smoothstep(.74,.90,lump(p*vec3(150.,88.,150.)));return .0016*lump(p*vec3(58.,30.,58.))-.0010*crease-.00026*fine*fine-.00016*pore+.00075*bead;}
void main(){
 if(pass>1.5){color=vec4(0.);return;}
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 int y=int(row_+.5);vec4 one=texelFetch(rows,ivec2(88,y),0),two=texelFetch(rows,ivec2(89,y),0),six=texelFetch(rows,ivec2(90,y),0);
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,N=normalize(nrm);if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);vec3 face=N;bool near_=paleIs.x<.5&&dist<16.;
 float gore=info.x,thin=1.-info.y,shade_=info.w;vec3 q=sewn+vec3(six.y,two.w*3.,0.),base;float rough,coat=0.,glow=0.;vec3 lit=vec3(0.);
 bool skin=stuff<.5;
 if(skin){
  if(near_){float e=.0011,h=hide(q);vec3 dn=vec3(hide(q+vec3(e,0.,0.)),hide(q+vec3(0.,e,0.)),hide(q+vec3(0.,0.,e)))-h;vec3 az=cross(ax,ay);N=normalize(N-(ax*dn.x+ay*dn.y+az*dn.z)/e*.80*(1.-smoothstep(5.,16.,dist)));}
  float mott=lump(q*9.),mot2=lump(q*27.+7.),big=lump(q*3.3+19.);base=one.rgb*.80*mix(.72,1.10,mott);base=mix(base,vec3(.40,.43,.47)*one.g*1.9,.34*smoothstep(.45,.85,big));base=mix(base,vec3(.50,.40,.36),.26*smoothstep(.55,.9,mot2)*mott);
  base=mix(base,vec3(.47,.27,.24),sat(thin*1.15-.30)*.42); // fingers, lips and ears let blood through
  float vein=pow(ridge(q*vec3(15.,9.,15.)+2.2*lump(q*6.)),9.)+.6*pow(ridge(q*vec3(31.,17.,31.)+3.*lump(q*11.)),11.);base=mix(base,vec3(.17,.12,.20),sat(vein*2.2*two.x)*.70*(1.-gore));
  base*=mix(1.,.62,pow(ridge(q*vec3(26.,70.,26.)+2.6*lump(q*17.)),3.));float grime=smoothstep(.40,.74,lump(q*7.3+61.)+.22*mot2-.10*q.y);base=mix(base,vec3(.135,.110,.078),grime*.62);float bruise=smoothstep(.62,.88,lump(q*5.1+41.));base=mix(base,vec3(.20,.13,.17),bruise*.42);
  float runs=smoothstep(.55,.80,lump(q*vec3(58.,5.5,58.)))*smoothstep(.38,.62,lump(q*4.2+11.)),splash=smoothstep(.70,.76,lump(q*31.+5.))*smoothstep(.45,.7,lump(q*5.7+3.));
  float blood=sat((runs*1.2+splash)*two.y+smoothstep(.02,.45,gore)*1.2);base=mix(base,mix(vec3(.105,.007,.006),vec3(.030,.003,.003),smoothstep(.3,.8,mott)),blood);
  base=mix(base,vec3(.055,.004,.006)*(1.+2.*mot2),smoothstep(.40,.95,gore));
  coat=sat(.55+.75*smoothstep(.38,.68,lump(q*vec3(17.,7.,17.)+31.))+blood*.5);rough=mix(.52,.30,blood);base*=mix(1.,.72,coat);base*=mix(.42,1.,shade_);}
 else if(stuff<1.5){base=mix(vec3(.30,.215,.120),vec3(.52,.46,.35),smoothstep(.0,.65,along_));base=mix(base,vec3(.10,.012,.008),.75*(1.-smoothstep(.0,.42,along_)));rough=.30;coat=.6;thin=.4;}
 else if(stuff<2.5){float look_=dot(N,V);base=mix(vec3(.020,.014,.012),vec3(.16,.15,.12),smoothstep(.90,.985,look_));rough=.06;coat=1.;thin=.2;}
 else if(stuff<3.5){base=mix(vec3(.30,.27,.22),vec3(.22,.020,.016),step(.55,fract(two.w*7.+info.z*5.)));rough=.06;coat=1.;thin=1.;}
 else{vec3 f=normalize(cross(dFdx(world),dFdy(world)));if(dot(f,V)<0.)f=-f;N=f;base=vec3(.055,.0015,.006);rough=.08;coat=1.;thin=.6;float inner=lump(sewn*34.+V*1.7),core=pow(sat(1.-abs(2.*lump(sewn*21.+V*.9+7.)-1.)),5.);glow=1.;lit=vec3(.40,.0035,.016)*(.02+.30*inner*inner*inner+1.7*core*inner)*(.12+two.z)*(.30+.70*pow(sat(dot(N,V)),2.));}
 rough=clamp(rough,.05,1.);vec3 dx=dFdx(N),dy=dFdy(N);float spread=min(.18,.30*(dot(dx,dx)+dot(dy,dy)));rough=sqrt(sat(rough*rough+spread));float film=sqrt(.015+spread);if(rain>.02)coat=max(coat,sat(rain*1.4));
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=dist>14.?3:5;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.5?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),n1=sat(nl),F=.04+.96*pow(1.-sat(dot(V,H)),5.);
 float a=rough*rough,d=nh*nh*(a*a-1.)+1.,k=(rough+1.);k=k*k*.125;float s1=a*a/(d*d)*F/max(4.*(n1*(1.-k)+k)*(nv*(1.-k)+k),.02)*n1;
 float b=film*film+.0009,e2=nh*nh*(b-1.)+1.,s2=min(b/(e2*e2)*F*.25,24.)*n1*coat*shade_;
 float dry=1.-smoothstep(.05,.30,base.r/max(base.g+base.b,.001)-.85);vec3 through=base*mix(.25,1.,dry)*vec3(1.05,.46,.34)*(sat(.36-abs(nl-.02))*.55+thin*.9*pow(sat(dot(v,L)*.5+.5),3.)); // light that went in and came out red
 vec3 direct=(base*n1+through*(skin||thin>.3?1.:0.)+vec3(s1+s2))*dir*vis;
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(v,N);float fr=.04+.96*pow(1.-nv,5.);vec3 above=mix(horizon(R),ambient()*1.25,smoothstep(0.,.6,R.y)),mirror=mix(amb*.55,above,smoothstep(-.18,.16,R.y));
 vec3 soft=(base*amb*(1.+.35*thin)+mirror*fr*(coat*.95+.25*(1.-rough)))*shade_*inside;
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l)*.62;float n2=dot(N,l),h2=sat(dot(N,normalize(l+V)));soft+=e*(base*sat(n2)+base*vec3(1.2,.35,.2)*sat(.35-abs(n2)) *.6+(pow(h2,40.)*.10+pow(h2,420.)*1.1*coat)*step(0.,n2));if(stuff>1.5&&stuff<2.5)soft+=e*vec3(.80,1.,.72)*5.*pow(sat(dot(N,V)),6.);} // eyes give a lamp back
 if(flashAt.w>.001){vec3 l,e=flashOn(world,l);soft+=e*(base*sat(dot(N,l))+pow(sat(dot(N,normalize(l+V))),90.)*.5*coat);}
 soft+=lit*(.55+2.4*(1.-daylight()));if(skin&&two.z>.01){float under_=pow(ridge(q*vec3(15.,9.,15.)+2.2*lump(q*6.)),9.);soft+=vec3(.55,.008,.022)*two.z*under_*.09*smoothstep(1.25,1.7,sewn.y);}
 const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
