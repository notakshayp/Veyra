// Things people made and left here, and the one that comes to fetch them.
in vec3 world,nrm,gone,cast_,sewn;in float glow_,shade_,kind_;in vec2 stuff_;out vec4 color;
#undef pic
#define pic(m,uv) texture(soils,vec3(uv,m),-.8)
// An old poured wall, in the same photographed grain, light and moss as the
// rock of the island. stuff_: how open to the sky it is, and 1 for the door.
void bunker(){
 vec3 n=normalize(nrm),V=normalize(world-eye);if(dot(n,V)>0.)n=-n;vec3 at_=world-sewn,p=sewn+vec3(fract(at_.x*.0137)*31.,0.,fract(at_.z*.0171)*31.),w=pow(abs(n),vec3(5.));w/=dot(w,vec3(1.));float dist=length(world-eye),fine=1.-smoothstep(12.,46.,dist),open_=stuff_.x,y=sewn.y;
 vec2 qx=p.zy,qy=p.xz,qz=p.xy;
 #define TRI(m,k) (pic(m,qx*k+.13).rgb*w.x+pic(m,qy*k+.37).rgb*w.y+pic(m,qz*k+.71).rgb*w.z)
 #define TRG(k,o) (texture(grain,qx*k+o)*w.x+texture(grain,qy*k+o*1.7)*w.y+texture(grain,qz*k+o*2.3)*w.z)
 vec3 tex=TRI(stoneMap,.62),big=TRI(stoneMap,.19);if(w.y>.2){vec2 q2=mat2(.799,.602,-.602,.799)*qy,q3=mat2(.342,-.940,.940,.342)*qy;float a_=smoothstep(.34,.52,texture(grain,qy*.083+.21).r*.7+.3*texture(grain,qy*.31).g),b_=smoothstep(.36,.50,texture(grain,qy*.061+.63).g*.7+.3*texture(grain,qy*.27+.4).r);tex=mix(tex,mix(mix(tex,pic(stoneMap,q2*.47+.2).rgb,a_),pic(stoneMap,q3*.81+.55).rgb,b_*.7),w.y);big=mix(big,mix(big,pic(stoneMap,q2*.117+.4).rgb,b_),w.y);}float body=sqrt(max(dot(tex*tex,vec3(.3,.59,.11))*dot(big*big,vec3(.3,.59,.11)),1e-4))/.135;
 vec2 bx=pic(stoneN,qx*.62+.13).xy-.5,by=pic(stoneN,qy*.62+.37).xy-.5,bz=pic(stoneN,qz*.62+.71).xy-.5;vec3 bump=vec3(0.,bx.y,bx.x)*w.x+vec3(by.x,0.,by.y)*w.y+vec3(bz.x,bz.y,0.)*w.z;
 vec4 g1=TRG(.21,.17),g2=TRG(1.31,.43),g3=TRG(4.7,.29);float wall=smoothstep(.80,.45,abs(n.y)),along=w.x>w.z?p.z+1.3:p.x;
 float run=texture(grain,vec2(along*.47+.05*g1.g,y*.035+.3)).r,run2=texture(grain,vec2(along*1.3+.7,y*.060)).g,woods=textureLod(biomes,st(world.xz),0.).g,damp=max(wet,.30*smoothstep(.20,-.1,y)+.25*woods);
 vec3 c;float gloss=.012,velvet=0.;
 if(stuff_.y<.5){
  c=mix(vec3(.148,.142,.126),vec3(.205,.196,.172),smoothstep(.42,.70,g1.r))*(.50+.56*body)*(.88+.24*g2.g);c=mix(c,c*tex*2.1,.22);
  // The planks it was poured between, as no more than a change of grain.
  float plank=(y+.02*(g1.g-.5))/.19,board=texture(grain,vec2(floor(plank)*.37+.1,along*.05)).g,lip=abs(fract(plank)-.5);c*=mix(1.,.90+.22*board,wall);
  float seam=smoothstep(.455,.495,lip)*wall*smoothstep(.34,.62,g2.r+.25*board)*fine;c*=1.-.34*seam;bump.y+=seam*.30*sign(fract(plank)-.5);
  // Small holes left by air, and hair cracks only where the grain is already open.
  float pit=smoothstep(.70,.80,g3.b*.6+g2.b*.42)*fine;c*=1.-.50*pit;
  float vein=abs(g1.b+.30*g2.r-.66),crack=(1.-smoothstep(.0,.010+.008*g3.g,vein))*smoothstep(.55,.72,g1.g+.2*g2.g)*fine;c*=1.-.62*crack;
  // Rain has run off the top for longer than anyone remembers: soot, then lime.
  float high=smoothstep(.2,2.5,y),black_=smoothstep(.50,.74,run*.75+run2*.30+.16*high)*wall,lime=smoothstep(.62,.80,run2*.8+.35*(1.-run))*wall*smoothstep(.3,1.6,y);
  c=mix(c,c*vec3(.34,.35,.33),black_*.80);c=mix(c,vec3(.30,.285,.245)*(.6+.5*body),lime*.28*(1.-black_));
  n=normalize(n+bump*1.35*fine+(g3.xyz-vec3(.6,.4,.5))*.16*fine);
 }else{ // plate: the last of a grey-green coat, and the brown that is taking it
  float face_=TRG(.55,.61).r*.62+g2.r*.25+.22*run2+.10*smoothstep(1.3,.0,y),gone_=smoothstep(.50,.64,face_),flake=smoothstep(.49,.53,face_)*(1.-smoothstep(.53,.60,face_));
  vec3 coat=vec3(.088,.100,.084)*(.72+.45*g1.g+.25*g2.b),brown=mix(vec3(.052,.027,.016),vec3(.170,.074,.031),smoothstep(.30,.72,g2.g*.6+g3.r*.45));brown=mix(brown,vec3(.215,.118,.050),smoothstep(.66,.84,g3.g*.5+g1.b*.55)*.6);
  c=mix(coat,brown,gone_);c*=1.-.35*flake;c*=1.-.45*smoothstep(.60,.82,run*.8+.25*run2)*.7;gloss=mix(.050,.010,gone_);
  float hand=smoothstep(.70,.80,texture(grain,p.xy*vec2(1.1,.8)+.4).r*.72+.34*g2.b)*smoothstep(1.62,1.25,y)*smoothstep(.55,.95,y);c=mix(c,vec3(.030,.0042,.0032),hand*.75);
  n=normalize(n+bump*.35*fine+(g3.xyz-vec3(.6,.4,.5))*mix(.06,.34,gone_)*fine);
 }
 // Moss as on every stone here: cushions on what faces up, a film where it stays damp, and up from the soil.
 vec4 m=texture(grain,world.xz*.83+world.y*vec2(.31,.23)),m2=texture(grain,vec2(world.z,-world.x)*2.9+world.y*.4),m3=texture(grain,world.xz*9.1+world.y*vec2(3.1,-2.3));float cushion=m.g*.62+m2.g*.38,pile_=smoothstep(.24,.56,cushion*.55+m3.g*.30+m3.b*.18);
 vec3 mossC=mix(vec3(.026,.036,.009),vec3(.098,.112,.026),smoothstep(.18,.62,cushion)*(.55+.75*(m2.b*.6+m.b*.4)))*(.42+.95*pile_);
 float steel=stuff_.y<.5?1.:.35,mossy=smoothstep(.50,.82,n.y*.66+g1.r*.80+.40*(cushion-.4)+.20*woods-.56+.20*(g2.r-.5))*steel;
 mossy=max(mossy,smoothstep(.66,.86,g1.g*.55+run*.45+.30*smoothstep(.30,.0,y)-.06)*wall*steel);
 float film=smoothstep(.44,.72,run*.7+.35*g1.r+.25*damp-.04)*wall*steel*(1.-mossy);c=mix(c,vec3(.050,.066,.026)*(.5+.6*body),film*.42);
 float soil=smoothstep(.16,-.04,y-.10*g1.g)*.75+.34*smoothstep(.52,.74,g2.g*.6+g1.b*.5)*(1.-wall);c=mix(c,vec3(.058,.045,.030)*(.6+.7*g2.r),soil*(1.-mossy));
 c=mix(c,mossC,mossy);velvet=mossy;n=normalize(n+vec3(m3.r-.6,0.,m3.b-.5)*1.7*mossy*fine);
 float lichen=smoothstep(.58,.74,g1.r+.24*(g2.g-.4))*wall*(1.-mossy)*(stuff_.y<.5?1.:0.);c=mix(c,vec3(.245,.245,.195)*(.7+.5*g3.g),lichen*.30);
 c*=1.-.34*damp*(1.-velvet);float most_=max(c.r,max(c.g,c.b));c*=min(1.,.27/max(most_,1e-3));
 shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=5;
 color.rgb=shade(c,n,world,open_*mix(1.,.55+.45*pile_,velvet),landShadow(world)*smoothstep(.20,.42,open_),gloss,.38*velvet,.16*velvet);color.a=sunShare;
}
uniform sampler2D skinA,skinN;
// Rotor blades as a camera sees them: each one smeared along the arc it swept
// while the shutter was open. Drawn see-through, after everything solid.
void blades(){
 bool tail=kind_>5.5;vec2 p=tail?sewn.zy:sewn.xz;float r=max(.001,length(p)),n=tail?3.:5.,sweep=tail?1.05:.32,step_=6.2831853/n,w=(tail?.13:.30)/r;
 float d=mod(atan(p.y,p.x),step_),cover=0.;for(float k=0.;k<2.;k++){float e=d-k*step_;cover+=max(0.,min(e+w,sweep)-max(e-w,0.))/sweep;}
 cover=min(cover*1.60,.94)*smoothstep(tail?.24:.85,tail?.36:1.05,r);
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 N=normalize(nrm);if(dot(N,v)>0.)N=-N;vec3 L=lightVec(),dir=solar()+vec3(.05,.08,.14)*(1.-daylight());
 vec3 base=mix(vec3(.050,.053,.055),vec3(.26,.19,.07),tail?0.:smoothstep(8.25,8.3,r));
 vec3 lit=base*(ambient()*mix(.55,1.1,.5+.5*N.y)+dir*(.25+.75*sat(dot(N,L)))*landShadow(world)*.8)+ambient()*.060+dir*pow(sat(dot(N,normalize(L-v))),24.)*.10;
 color=vec4(air(lit,v,dist,world.y),cover);
}
// The helicopter: paint, oil and bare metal as its maker laid them down, in the
// light of the island.
void hind(){
 vec2 uv=stuff_;vec4 a=texture(skinA,uv),b=texture(skinN,uv);vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,N=normalize(nrm),dp=dFdx(world),dq=dFdy(world);vec2 du=dFdx(uv),dv=dFdy(uv);
 if(dot(N,V)<0.)N=-N;vec3 T=dp*dv.y-dq*du.y,B=dp*dv.x-dq*du.x;float s=du.x*dv.y-dv.x*du.y;T*=sign(s);B*=sign(s); // B runs up the picture
 vec2 xy=b.xy*2.-1.;if(dot(T,T)>1e-16&&dot(B,B)>1e-16){T=normalize(T-N*dot(T,N));B=normalize(B-N*dot(B,N));N=normalize(N*sqrt(max(1.-dot(xy,xy),.03))+T*xy.x+B*xy.y);}
 vec3 base=pow(a.rgb,vec3(2.2));float grey_=dot(base,vec3(.2126,.7152,.0722)),loud=max(base.r,max(base.g,base.b))-min(base.r,min(base.g,base.b));
 // Years of salt and sun: the bright colours have gone and what is left is dull.
 base=mix(base,grey_*vec3(1.02,1.02,.93),mix(.25,.68,smoothstep(.015,.14,loud)));base=mix(base,vec3(.065,.067,.052),.095)*vec3(.94,.94,.82);float soot=smoothstep(.45,.85,lump(sewn*vec3(1.1,2.3,.55))*.7+lump(sewn*7.)*.3);base*=mix(1.,.66,soot);
 // Keep the glazing glossy while sun-bleached paint scatters the same sky.
 float pane=(1.-smoothstep(-3.,-1.8,sewn.z))*smoothstep(.54,.93,sewn.y)*(1.-smoothstep(.035,.15,grey_));
 float metal=a.a*.8,rough=mix(clamp(b.z+.055+.12*soot,.25,1.),.21,pane),occ=b.w;if(dot(N,V)<0.)N=normalize(N-V*dot(N,V)*1.02);
 vec3 L=lightVec(),H=normalize(L+V),dir=solar()+vec3(.05,.08,.14)*(1.-daylight());shadowSpread=1.;shadowTaps=3;shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 float skyAccess=skyShade(world);
 float nl=sat(dot(N,L)),nv=max(dot(N,V),.03),nh=sat(dot(N,H)),q=rough*rough,d=nh*nh*(q*q-1.)+1.,k=(rough+1.)*(rough+1.)*.125,vis=dot(N,L)>0.?landShadow(world)*skyAccess:0.;if(vis>.01&&dist<90.)vis*=shadow(cast_+normalize(nrm)*.03);
 vec3 f0=mix(vec3(.04),base,metal),F=f0+(1.-f0)*pow(1.-sat(dot(V,H)),5.);vec3 direct=(base*(1.-metal)*nl+q*q/(d*d)*F/max(4.*(nl*(1.-k)+k)*(nv*(1.-k)+k),.03)*nl)*dir*vis;
 float up_=.5+.5*N.y;vec3 under_=(dir*max(L.y,0.)*.45+ambient())*vec3(.235,.225,.175),amb=islandBounce(N,L,dir,skyAccess),R=reflect(v,N);float e=.06+.8*rough;vec3 mirror_=mix(under_,mix(horizon(R),ambient()*1.15,smoothstep(0.,.55,R.y)),smoothstep(-e,e,R.y)),Fr=f0+(max(vec3(1.-rough),f0)-f0)*pow(1.-nv,5.);
 vec3 soft=(base*(1.-metal)*amb+mirror_*Fr*(1.-.55*rough))*occ,own=vec3(0.);
 soft+=mirror_*pane*(.013+.047*smoothstep(-.055,.082,R.y))*vec3(.64,.87,1.);
 soft+=base*ambient()*.20*up_*occ;
 if(torchAt.w>.003){vec3 l,t=torchOn(world,l);soft+=t*(base*sat(dot(N,l))+pow(sat(dot(N,normalize(l+V))),mix(90.,9.,rough))*.3*(1.-rough));}
 if(abs(flashAt.w)>.001&&(flashAt.w>0.||flashAt.w<-100.)&&flashAt.w>-700.){vec3 l,t=flashOn(world,l);soft+=t*(base*sat(dot(N,l))+pow(sat(dot(N,normalize(l+V))),40.)*.12);} // never by its own red lamp
 if(flashAt.w<=-700.){float k=-flashAt.w-700.;soft+=base*vec3(1.,.95,.74)*sat(k*.05)*(.15+.11*rotorWash.w)*(.12+.88*sat(.5-.5*N.y))*occ;if(kind_<4.5){vec3 w=sewn-vec3(0.,.02,-4.9);own+=vec3(40.,37.,31.)*exp(-dot(w,w)*55.)*sat(k*.05);}} // its landing light, thrown back up by the ground
 // Its lights: red under the belly and on the fin, beating; green and red at the wing tips.
 if(kind_<4.5){vec3 w=sewn;float beat=step(.55,fract(time*.95));own+=vec3(9.,.35,.20)*beat*(exp(-dot(w-vec3(0.,-.33,.3),w-vec3(0.,-.33,.3))*420.)+exp(-dot(w-vec3(0.,3.36,11.3),w-vec3(0.,3.36,11.3))*260.));own+=(w.x>0.?vec3(.3,6.,1.4):vec3(6.,.3,.2))*exp(-dot(vec3(abs(w.x)-3.40,w.y-.55,w.z-1.0),vec3(abs(w.x)-3.40,w.y-.55,w.z-1.0))*1500.);}
 const vec3 Y=vec3(.2126,.7152,.0722);color=vec4(air(min(direct+soft+own,vec3(40.)),v,dist,world.y),sat(dot(direct,Y)/max(dot(direct+soft,Y),1e-4)));
}
void main(){
 if(kind_>4.5&&kind_<6.5&&shade_<.5){later=uvec4(0u);blades();return;}
 if(pass>1.5){color=vec4(0.);return;}vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 if(kind_<.5){bunker();return;}if(kind_>3.5&&kind_<6.5){hind();return;}
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,face=normalize(cross(dFdx(world),dFdy(world)));if(dot(face,V)<0.)face=-face;
 bool ship=kind_>3.5;vec3 N=ship?normalize(nrm):face;if(dot(N,V)<0.)N=ship?normalize(N-V*dot(N,V)*1.02):-N;
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=3;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.5?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);
 float weather=lump(sewn*3.1)*.68+lump(sewn*14.3)*.32,fine=lump(sewn*vec3(66.,196.,24.));
 vec3 wood=mix(vec3(.047,.023,.014),vec3(.19,.103,.053),fine*.65+weather*.35),fabric=mix(vec3(.22,.042,.012),vec3(.46,.165,.032),weather),stone=mix(vec3(.053,.064,.07),vec3(.25,.25,.24),weather*weather+.13*fine);
 vec3 paint=shade_<.25?wood:shade_<.45?vec3(.033,.041,.038):shade_<.63?fabric:shade_<.82?stone:vec3(.55,.48,.32);vec3 own=vec3(0.);float gloss=0.;
 const float room=1.;
 if(ship){
  paint=shade_<.25?wood:shade_<.45?vec3(.030,.034,.036):shade_<.63?vec3(.50,.085,.018):shade_<.82?vec3(.20,.205,.205):vec3(.56,.55,.50);
  float grime=smoothstep(.48,.80,weather+.14*(fine-.5));paint*=mix(1.,.62,grime*.55);gloss=.5;
 }else paint*=.63+.48*weather+.14*fine;
 if(shade_<0.){
  paint=vec3(.006,.008,.010);gloss=.9;
  if(shade_<-.30)own=vec3(3.2,.10,.06)*(.25+.75*step(.5,fract(time*.9)))*2.2;
 }
 vec3 fill=ambient()*(.35+.39*sat(N.y+.25))*mix(1.,1.,open)*room+.015*room;
 vec3 light=dir*vis*sat(nl),R=reflect(v,N);float nv=sat(dot(N,V)),fres=.04+.96*pow(1.-nv,5.);
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l);fill+=e*.55*sat(dot(l,N))+e*gloss*.5*pow(sat(dot(N,normalize(l+V))),60.);}
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);fill+=e*sat(dot(l,N));}
 vec3 shine=gloss>0.?(mix(vec3(.05,.055,.04),mix(horizon(R),ambient()*1.2,smoothstep(0.,.5,R.y)),smoothstep(-.1,.1,R.y))*fres*gloss*room+dir*vis*pow(sat(dot(N,normalize(L+V))),90.)*gloss*1.1):vec3(0.);
 float ember=1.-smoothstep(.018,.060,abs(weather-.64+.18*(fine-.5)));if(!ship)own+=vec3(1.,.36,.038)*glow_*ember*step(.41,shade_);
 color=vec4(air(paint*(fill+light)+shine+own,v,dist,world.y),sat(length(light)/max(.001,length(fill+light))));
}
