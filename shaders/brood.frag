// Bloodless skin with a wet film over it: what is under the skin shows through,
// what is on the skin runs down it, and the sky lies on both.
in vec3 world,nrm,gone,cast_,sewn,ax,ay;in vec4 info;in float row_,stuff,along_,raw_,bare_;out vec4 color;
uniform sampler2D rows;uniform vec4 paleIs; // x: 1 far away, where pores and drops no longer show
vec3 tress(float w){float k=fract(w*7.31);return k<.40?vec3(.012,.010,.009):k<.66?vec3(.034,.021,.013):k<.80?vec3(.075,.046,.026):k<.90?vec3(.085,.030,.012):vec3(.19,.185,.175);}
float calm=0.; // 1: skin made by hand, smooth and human
float ridge(vec3 p){float a=1.-abs(2.*lump(p)-1.);return a*a;}
float hide(vec3 p){ // the unevenness of skin, pores, and beads of wet
 return .0016*lump(p*vec3(58.,30.,58.))-.00030*lump(p*vec3(190.,300.,190.))-.00016*smoothstep(.55,.2,lump(p*420.))+.00075*smoothstep(.74,.90,lump(p*vec3(150.,88.,150.)));}
void main(){
 if(pass>1.5){color=vec4(0.);return;}if(paleIs.y>2.5){later=uvec4(32768u,32768u,32768u,2u);color=vec4(.3,.3,.3,0.);return;}
 vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 int y=int(row_+.5);vec4 one=texelFetch(rows,ivec2(128,y),0),two=texelFetch(rows,ivec2(129,y),0),six=texelFetch(rows,ivec2(130,y),0);
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,N=normalize(nrm);if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);vec3 face=N;bool near_=paleIs.x<.5&&dist<4.5&&paleIs.y<.5,plain=paleIs.x>.5||dist>12.;
 float gore=info.x,thin=1.-info.y,shade_=info.w;if(raw_>.02&&stuff>.5&&stuff<1.5)discard;if(raw_>.35){vec3 f=normalize(cross(dFdx(world),dFdy(world)));N=dot(f,V)<0.?-f:f;face=N;}
 vec3 q=sewn+vec3(six.y,two.w*3.,0.),base;float rough,coat=0.,glow=0.;vec3 lit=vec3(0.);
 bool skin=stuff<.5;calm=six.w;
 if(skin){
  if(near_){float e=.0011,h=hide(q);vec3 dn=vec3(hide(q+vec3(e,0.,0.)),hide(q+vec3(0.,e,0.)),hide(q+vec3(0.,0.,e)))-h;vec3 az=cross(ax,ay);N=normalize(N-(ax*dn.x+ay*dn.y+az*dn.z)/e*(texelFetch(rows,ivec2(130,y),0).w>.5?.42:.80)*(1.-smoothstep(2.4,4.5,dist)));}
  bool made=six.w>.5;float mott=lump(q*9.),mot2=plain?.5:lump(q*27.+7.),big=lump(q*3.3+19.);base=one.rgb*(made?.84:.80)*mix(made?.86:.72,1.10,mott);base=mix(base,vec3(.40,.43,.47)*one.g*1.9,.34*smoothstep(.45,.85,big));base=mix(base,vec3(.50,.40,.36),.26*smoothstep(.55,.9,mot2)*mott);
  base=mix(base,vec3(.47,.27,.24),sat(thin*1.15-.30)*.42); // fingers, lips and ears let blood through
  float vein=plain?0.:pow(ridge(q*vec3(15.,9.,15.)+2.2*lump(q*6.)),9.)+.6*pow(ridge(q*vec3(31.,17.,31.)+3.*lump(q*11.)),11.);base=mix(base,vec3(.17,.12,.20),sat(vein*2.2*two.x)*(made?.34*smoothstep(.40,.72,lump(q*3.1+77.)):.70)*(1.-gore));
  if(!made)base*=mix(1.,.62,pow(ridge(q*vec3(26.,70.,26.)+2.6*lump(q*17.)),3.));float grime=smoothstep(.40,.74,(plain?big:lump(q*7.3+61.))+.22*mot2-.10*q.y);base=mix(base,vec3(.135,.110,.078),grime*(made?.30:.62));if(made)base=mix(base,vec3(.31,.27,.265),.42*(1.-smoothstep(.20,.80,shade_)));float bruise=plain?0.:smoothstep(.62,.88,lump(q*5.1+41.));base=mix(base,vec3(.20,.13,.17),bruise*(made?.16:.42));
  float runs=two.y<.01||plain?0.:smoothstep(.55,.80,lump(q*vec3(58.,5.5,58.)))*smoothstep(.38,.62,lump(q*4.2+11.)),splash=two.y<.01||plain?0.:smoothstep(.70,.76,lump(q*31.+5.))*smoothstep(.45,.7,lump(q*5.7+3.));
  float blood=sat((runs*1.2+splash)*two.y+smoothstep(.02,.45,gore)*1.2);base=mix(base,mix(vec3(.105,.007,.006),vec3(.030,.003,.003),smoothstep(.3,.8,mott)),blood);
  base=mix(base,vec3(.055,.004,.006)*(1.+2.*mot2),smoothstep(.40,.95,gore));
  if(bare_>.03){float fuzz=lump(q*vec3(900.,240.,900.))*.6+lump(q*vec3(300.,90.,300.))*.4;base=mix(base,tress(two.w),smoothstep(.16,.62,bare_*(plain?.8:.45+.9*fuzz)));} // cropped hair and brows
  if(bare_<-.03)base=mix(base,base*vec3(.62,.36,.36),sat(-bare_*1.05)); // lips, and the sore rims of the eyes
  // Ink: hands, feet and the pits of the eyes are black, and it climbs up under the skin.
  float ink=info.z,thread=ink<.02?0.:pow(ridge(q*vec3(24.,11.,24.)+2.6*lump(q*9.)),5.),black=sat(smoothstep(.50,.92,ink+.22*(mott-.5))+smoothstep(.06,.55,ink)*thread*1.25);base=mix(base,vec3(.0105,.0085,.0100),black*.96);
  // Rounds that went in, and blood that came from someone else.
  float hurt_=0.,deep_=0.,wear=0.;if(dist<40.&&paleIs.y<1.5){for(int i=0;i<4;i++){vec4 h=texelFetch(rows,ivec2(136+i,y),0);if(h.w<=0.)break;vec3 e=sewn-h.xyz;float r=length(e)/h.w+.50*(lump(sewn*62.+float(i)*7.)-.5);deep_=max(deep_,1.-smoothstep(.25,.62,r));hurt_=max(hurt_,1.-smoothstep(.75,1.25,r));}
   for(int i=0;i<6;i++){vec4 h=texelFetch(rows,ivec2(140+i,y),0);if(h.w<=0.)break;vec3 e=sewn-h.xyz;float r=length(e)/h.w,run=length(vec3(e.x,max(0.,e.y),e.z))/h.w+max(0.,-e.y)/h.w*.22,spot=lump(sewn*vec3(88.,70.,88.)+float(i)*13.),fine_=lump(sewn*230.+float(i)*5.),drip=lump(sewn*vec3(74.,7.,74.)+float(i)*3.);
    float a=smoothstep(.30,.42,spot-.42*r+.24)+.8*smoothstep(.60,.70,fine_-.16*r+.06)*step(r,1.7)+smoothstep(.52,.62,drip-.30*run+.16)*step(run,1.6)*step(e.y,.02);wear=max(wear,sat(a)*(1.-smoothstep(1.2,1.9,min(r,run))));}}
  float meat=max(deep_,smoothstep(.02,.5,raw_));base=mix(base,mix(vec3(.082,.0052,.0045),vec3(.036,.0026,.0026),smoothstep(.3,.75,mott)),sat(max(wear*.94,hurt_*.92)));base=mix(base,mix(vec3(.090,.0065,.0065),vec3(.20,.075,.055),smoothstep(.58,.80,lump(sewn*vec3(120.,55.,120.))))*(.35+.65*(1.-deep_)),meat);blood=max(blood,max(wear,max(hurt_,meat)));
  coat=sat((six.x>2.5&&six.x<3.5?.26:.50)+.75*smoothstep(.38,.68,plain?mott:lump(q*vec3(17.,7.,17.)+31.))+blood*.5);rough=mix(.52,.24,blood);base*=mix(1.,.72,coat);base*=mix(.42,1.,shade_);}
 else if(stuff<1.5){base=mix(vec3(.30,.215,.120),vec3(.52,.46,.35),smoothstep(.0,.65,along_));base=mix(base,vec3(.10,.012,.008),.75*(1.-smoothstep(.0,.42,along_)));rough=.30;coat=.6;thin=.4;}
 else if(stuff<2.5&&along_>.7){ // a dead eye: a clouded lens over an iris that has lost its colour
  float c=info.x,ring_=smoothstep(.905,.925,c),pupil=smoothstep(.982,.988,c),red=pow(ridge(sewn*420.+2.*lump(sewn*160.)),6.)*smoothstep(.93,.55,c);base=mix(vec3(.46,.43,.37),vec3(.26,.035,.025),red*.75);float ray_=lump(vec3(atan(info.y,info.z)*7.,c*30.,two.w*9.));vec3 iris=mix(vec3(.20,.23,.24),vec3(.34,.36,.35),ray_)*mix(.45,1.,smoothstep(.915,.945,c));base=mix(base,iris,ring_);base=mix(base,vec3(.16,.17,.175),pupil*.85);base*=mix(.35,1.,shade_);rough=.10;coat=1.;thin=.2;}
 else if(stuff<2.5){float look_=dot(N,V);if(along_>.5){float red=pow(ridge(sewn*vec3(420.)+2.*lump(sewn*160.)),7.)*smoothstep(.95,.6,look_);base=mix(vec3(.50,.47,.42),vec3(.30,.03,.025),red*.8);base=mix(base,vec3(.006),smoothstep(.972,.978,look_));}else base=mix(vec3(.010,.008,.008),vec3(.30,.29,.25),smoothstep(.985,.993,look_));rough=.06;coat=1.;thin=.2;}
 else if(stuff<3.5){base=vec3(.34,.33,.30);rough=.06;coat=1.;thin=1.;}
 else if(stuff>5.5&&stuff<6.5){ // old cloth, wet at the hem, worn through
  float s=info.y,id=floor(info.z*127./20.+.5),luck=fract(two.w*(5.17+3.9*id)+.31*id),hole=lump(sewn*vec3(13.,9.,13.)+two.w*9.)+.26*lump(sewn*vec3(47.,33.,47.)+two.w*5.)+.10*lump(sewn*vec3(160.,120.,160.));if(hole>(plain?1.24:1.15)-.15*s)discard;float edge=smoothstep(.10,0.,1.15-.15*s-hole),old=lump(sewn*vec3(5.,3.,5.)+two.w*7.),mot=lump(sewn*vec3(19.,13.,19.));
  vec3 dye;if(id>.5&&id<1.5)dye=luck<.35?vec3(.040,.047,.066):luck<.6?vec3(.070,.058,.043):luck<.8?vec3(.034,.034,.036):vec3(.066,.068,.050);
  else dye=luck<.24?vec3(.285,.268,.232):luck<.42?vec3(.120,.150,.185):luck<.56?vec3(.150,.052,.044):luck<.70?vec3(.105,.120,.080):luck<.84?vec3(.180,.140,.095):vec3(.070,.075,.090);
  if(id<.5&&fract(two.w*13.7)<.36&&!plain){vec3 c=abs(fract(sewn*vec3(17.,17.,17.))-.5);float line=smoothstep(.30,.34,c.y)+smoothstep(.30,.34,abs(nrm.z)>.5?c.x:c.z);dye*=mix(1.,.55,line*.5);} // a checked shirt
  float thread=near_?.5+.5*sin(sewn.x*3100.+sewn.z*3100.)*sin(sewn.y*3100.):.5;base=dye*mix(.72,1.12,old)*mix(.86,1.08,thread);base=mix(base,vec3(.052,.040,.028),smoothstep(.42,.86,.55*mot+.55*old+.30*s)*.72);base=mix(base,base*.42,smoothstep(.62,1.,s+.25*(mot-.5)));base*=mix(1.,.45,edge);
  if(near_&&id<.5&&sewn.z>0.){float x=abs(sewn.x);base*=1.-.35*smoothstep(.0016,.0004,abs(x-.016));float b_=length(vec2(sewn.x,(fract(sewn.y/.085)-.5)*.085));base=mix(base,vec3(.20,.19,.17),smoothstep(.0062,.0052,b_));} // where it buttons
  if(near_){float e=.004;float a0=lump(sewn*vec3(70.,46.,70.)),a1=lump((sewn+ax*0.+vec3(e,0.,0.))*vec3(70.,46.,70.)),a2=lump((sewn+vec3(0.,e,0.))*vec3(70.,46.,70.)),a3=lump((sewn+vec3(0.,0.,e))*vec3(70.,46.,70.));vec3 az=cross(ax,ay);N=normalize(N-(ax*(a1-a0)+ay*(a2-a0)+az*(a3-a0))*.55);}
  base*=mix(.40,1.,shade_);rough=mix(.95,.60,smoothstep(.7,1.,s));coat=.16*smoothstep(.75,1.,s);thin=.22;
  for(int i=0;i<6;i++){vec4 h=texelFetch(rows,ivec2(140+i,y),0);if(h.w<=0.)break;vec3 e=sewn-h.xyz;float r=length(e)/h.w,a=smoothstep(.30,.42,lump(sewn*vec3(60.,40.,60.)+float(i)*13.)-.34*r+.26);base=mix(base,vec3(.050,.0035,.003),a*.9);rough=mix(rough,.35,a);coat=max(coat,a*.6);}}
 else if(stuff>6.5&&stuff<10.5){ // planks, iron, cloth and burnt marks
  coat=0.;thin=0.;if(stuff<7.5){vec3 w=sewn*vec3(2.2,26.,26.)+along_;float g_=lump(w*vec3(1.,1.2,1.2)),k=lump(w*vec3(2.4,5.,5.)+3.);base=mix(vec3(.125,.082,.050),vec3(.235,.170,.110),g_)*mix(.72,1.08,k);base=mix(base,vec3(.040,.032,.025),smoothstep(.62,.9,lump(sewn*5.+along_))*.5);rough=.78;N=normalize(N+.10*(vec3(k,g_,lump(w*3.+8.))-.5));}
  else if(stuff<8.5){float r_=lump(sewn*60.);base=mix(vec3(.055,.055,.058),vec3(.13,.055,.025),smoothstep(.62,.85,r_));rough=mix(.36,.8,smoothstep(.62,.85,r_));}
  else if(stuff<9.5){float t_=sin(sewn.x*900.)*sin(sewn.z*900.+sewn.y*900.);base=vec3(.115,.112,.080)*mix(.75,1.15,lump(sewn*3.1))*(1.+.06*t_);base=mix(base,vec3(.045,.040,.030),smoothstep(.55,.85,lump(sewn*vec3(1.6,4.,1.6)+9.))*.55);rough=.92;thin=.55;}
  else{base=vec3(.012,.004,.004);rough=.7;lit=vec3(.55,.018,.035)*(.25+two.z);}}
 else if(stuff>10.5){base=vec3(.30,.22,.12);rough=.3;coat=0.;thin=0.;lit=vec3(1.,.56,.20)*2.6;}
 else if(stuff>4.5){float x=bare_,thr=lump(vec3(x*9.+info.z*70.,along_*1.6+info.z*13.,two.w*7.));if(!plain&&(abs(x)>1.03-.62*along_*along_-.55*(1.-thr)*along_||thr<.30*along_+.10))discard;base=tress(two.w)*mix(.55,1.5,thr);N=normalize(N+ax*(thr-.5)*.9);rough=.46;coat=.08;thin=0.;}
 else{vec3 f=normalize(cross(dFdx(world),dFdy(world)));if(dot(f,V)<0.)f=-f;N=f;base=vec3(.055,.0015,.006);rough=.08;coat=1.;thin=.6;float big_=six.x>19.5?.085:1.;float inner=lump(sewn*34.*big_+V*1.7),core=pow(sat(1.-abs(2.*lump(sewn*21.*big_+V*.9+7.)-1.)),5.);glow=1.;float in_=lump(sewn*vec3(9.,3.,9.)*mix(1.,.16,step(19.5,six.x))+V*2.3);lit=vec3(.34,.0024,.012)*(.05+.42*inner*inner*inner*in_+1.3*core*inner*in_)*(.12+two.z)*(.25+.75*pow(sat(dot(N,V)),2.));}
 rough=clamp(rough,.05,1.);vec3 dx=dFdx(N),dy=dFdy(N);float spread=min(.18,.30*(dot(dx,dx)+dot(dy,dy)));rough=sqrt(sat(rough*rough+spread));float film=sqrt(.015+spread);if(rain>.02)coat=max(coat,sat(rain*1.4));
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=dist>14.?3:5;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.5?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.03),nh=sat(dot(N,H)),n1=sat(nl),F=.04+.96*pow(1.-sat(dot(V,H)),5.);
 float a=rough*rough,d=nh*nh*(a*a-1.)+1.,k=(rough+1.);k=k*k*.125;float s1=a*a/(d*d)*F/max(4.*(n1*(1.-k)+k)*(nv*(1.-k)+k),.02)*n1;
 float b=film*film+.0009,e2=nh*nh*(b-1.)+1.,s2=min(b/(e2*e2)*F*.25,24.)*n1*coat*shade_;
 float dry=1.-smoothstep(.05,.30,base.r/max(base.g+base.b,.001)-.85);vec3 through=base*mix(.25,1.,dry)*vec3(1.05,.46,.34)*(sat(.36-abs(nl-.02))*.55+thin*.9*pow(sat(dot(v,L)*.5+.5),3.)); // light that went in and came out red
 vec3 direct=(base*n1+through*(skin||thin>.3?1.:0.)+vec3(s1+s2)*(stuff>4.5?.22:1.))*dir*vis;
 float up_=.5+.5*N.y;vec3 amb=mix((dir*max(L.y,0.)*.5*open+ambient())*vec3(.135,.125,.085),ambient()*1.05,up_);float inside=mix(skyOn(roofed,N)*1.1+.02*roofed.x,1.,open);
 vec3 R=reflect(v,N);float fr=stuff>4.5&&stuff<6.5?mix(.022,.09,coat):min(.42,.04+.96*pow(1.-nv,5.));vec3 above=mix(horizon(R),ambient()*1.25,smoothstep(0.,.6,R.y)),mirror=mix(amb*.55,above,smoothstep(-.18,.16,R.y));
 vec3 soft=(base*amb*(1.+.35*thin)+mirror*fr*(coat*.95+.25*(1.-rough)))*shade_*inside;
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l)*.36;float n2=dot(N,l),h2=sat(dot(N,normalize(l+V)));soft+=e*(base*sat(n2)+base*vec3(1.2,.35,.2)*sat(.35-abs(n2)) *.6+(pow(h2,40.)*.10+pow(h2,420.)*1.1*coat)*step(0.,n2));if(stuff>1.5&&stuff<2.5&&along_<.5)soft+=e*vec3(.80,1.,.72)*5.*pow(sat(dot(N,V)),6.);} // eyes give a lamp back
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);soft+=e*(base*sat(dot(N,l))+pow(sat(dot(N,normalize(l+V))),90.)*.5*coat);}
 soft+=lit*(.55+2.4*(1.-daylight()));if(skin&&two.z>.01){float under_=pow(ridge(q*vec3(15.,9.,15.)+2.2*lump(q*6.)),9.);soft+=vec3(.55,.008,.022)*two.z*under_*.09*smoothstep(1.25,1.7,sewn.y);}
 const vec3 Y=vec3(.2126,.7152,.0722);sunShare=dot(direct,Y)/max(dot(direct+soft,Y),1e-5);color=vec4(air(min(soft+direct,vec3(40.)),v,dist,world.y),sunShare);
}
