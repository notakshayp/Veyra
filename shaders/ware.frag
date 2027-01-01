// Things people made and left here, and the one that comes to fetch them.
in vec3 world,nrm,gone,cast_,sewn;in float glow_,shade_,kind_;out vec4 color;
void main(){
 if(pass>1.5){color=vec4(0.);return;}vec3 g=clamp(gone*.5+.5,0.,1.)*65535.;later=uvec4(uvec3(g+.5),2u);
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 V=-v,face=normalize(cross(dFdx(world),dFdy(world)));if(dot(face,V)<0.)face=-face;
 bool ship=kind_>3.5,lab=kind_<.5;vec3 N=ship?normalize(nrm):face;if(dot(N,V)<0.)N=ship?normalize(N-V*dot(N,V)*1.02):-N;
 vec3 L=lightVec();vec4 roofed=hollowLight(world);float open=smoothstep(.30,.54,roofed.x);shadowSpread=mix(3.,1.,open);shadowNoise=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));shadowTaps=3;
 vec3 dir=solar()+vec3(.05,.08,.14)*(1.-daylight());float nl=dot(N,L),vis=nl>-.5?landShadow(world)*skyShade(world)*smoothstep(.0015,.012,roofed.x):0.;if(vis>.01)vis*=shadow(cast_+face*.022+L*.012);
 float weather=lump(sewn*3.1)*.68+lump(sewn*14.3)*.32,fine=lump(sewn*vec3(66.,196.,24.));
 vec3 wood=mix(vec3(.047,.023,.014),vec3(.19,.103,.053),fine*.65+weather*.35),fabric=mix(vec3(.22,.042,.012),vec3(.46,.165,.032),weather),stone=mix(vec3(.053,.064,.07),vec3(.25,.25,.24),weather*weather+.13*fine);
 vec3 paint=shade_<.25?wood:shade_<.45?vec3(.033,.041,.038):shade_<.63?fabric:shade_<.82?stone:vec3(.55,.48,.32);vec3 own=vec3(0.);float gloss=0.;
 float room=roomN>.5?roomAt_(world):1.;
 if(ship||lab){
  paint=shade_<.25?wood:shade_<.45?vec3(.030,.034,.036):shade_<.63?vec3(.50,.085,.018):shade_<.82?vec3(.20,.205,.205):vec3(.56,.55,.50);
  float grime=smoothstep(.48,.80,weather+.14*(fine-.5));paint*=mix(1.,.62,grime*(lab?1.:.55));gloss=ship?.5:.12;
  if(lab){ // damp has run down the panels, and hands have been on them
   if(N.y>.9&&sewn.y<.05&&sewn.y>-.3){ // old vinyl tiles, worn where people walked
    vec2 cell=sewn.xz/.46,at_=abs(fract(cell)-.5);float wide_=max(fwidth(cell.x),fwidth(cell.y)),joint=smoothstep(.490-wide_,.497,max(at_.x,at_.y))*(1.-smoothstep(.25,.7,wide_)),tone=rnd(floor(cell));
    paint=mix(vec3(.25,.265,.26),vec3(.19,.215,.215),step(.5,fract((floor(cell.x)+floor(cell.y))*.5)))*(.88+.2*tone);paint*=1.-.55*joint;paint*=mix(1.,.60,smoothstep(.46,.74,weather*.7+.3*lump(sewn*vec3(2.1,1.,2.1))));gloss=.30;}
   float run=lump(vec3(sewn.x*9.,sewn.y*.9,sewn.z*9.)),low=smoothstep(1.1,.0,sewn.y);paint=mix(paint,paint*vec3(.52,.45,.34),.75*smoothstep(.52,.74,run*.7+low*.32));
   float smear=smoothstep(.765,.80,lump(sewn*vec3(5.,3.2,5.)+4.)*.75+.25*lump(sewn*vec3(31.,9.,31.)))*smoothstep(2.1,.9,sewn.y);paint=mix(paint,vec3(.060,.0042,.0034),smear*.92);gloss=mix(gloss,.55,smear);}
 }else paint*=.63+.48*weather+.14*fine;
 if(shade_<0.){
  paint=vec3(.006,.008,.010);gloss=.9;
  if(shade_<-.70){float buzz=step(.16,fract(time*.31))+.35*step(.5,fract(time*13.))*step(fract(time*.31),.16);own=vec3(.86,.97,1.)*2.6*buzz;}                       // the one tube that still burns
  else if(shade_<-.55){float line=.6+.4*sin(sewn.y*520.),text=step(.55,rnd(floor(sewn.yz*vec2(46.,60.))))*step(.4,fract(sewn.y*23.));own=vec3(.10,.62,.52)*(.10+.55*text)*line;} // a screen nobody has switched off
  else if(shade_<-.30)own=vec3(3.2,.10,.06)*(.25+.75*step(.5,fract(time*.9)))*(ship?2.2:1.);
 }
 vec3 fill=ambient()*(.35+.39*sat(N.y+.25))*mix(1.,1.,open)*room+.015*room;
 if(lab&&room<.9){vec3 l=vec3(-.9,2.5,-1.3)-vec3(0.);fill+=vec3(.50,.58,.62)*(.10+.16*step(.16,fract(time*.31)))*smoothstep(4.6,.6,length(sewn-vec3(0.,1.,0.))*.72);}
 vec3 light=dir*vis*sat(nl),R=reflect(v,N);float nv=sat(dot(N,V)),fres=.04+.96*pow(1.-nv,5.);
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l);fill+=e*.55*sat(dot(l,N))+e*gloss*.5*pow(sat(dot(N,normalize(l+V))),60.);}
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);fill+=e*sat(dot(l,N));}
 vec3 shine=gloss>0.?(mix(vec3(.05,.055,.04),mix(horizon(R),ambient()*1.2,smoothstep(0.,.5,R.y)),smoothstep(-.1,.1,R.y))*fres*gloss*room+dir*vis*pow(sat(dot(N,normalize(L+V))),90.)*gloss*1.1):vec3(0.);
 float ember=1.-smoothstep(.018,.060,abs(weather-.64+.18*(fine-.5)));if(!ship&&!lab)own+=vec3(1.,.36,.038)*glow_*ember*step(.41,shade_);
 color=vec4(air(paint*(fill+light)+shine+own,v,dist,world.y),sat(length(light)/max(.001,length(fill+light))));
}
