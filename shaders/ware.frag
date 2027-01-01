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
 const float room=1.;
 if(ship||lab){
  paint=shade_<.25?wood:shade_<.45?vec3(.030,.034,.036):shade_<.63?vec3(.50,.085,.018):shade_<.82?vec3(.20,.205,.205):vec3(.56,.55,.50);
  float grime=smoothstep(.48,.80,weather+.14*(fine-.5));paint*=mix(1.,.62,grime*(lab?1.:.55));gloss=ship?.5:.12;
  if(lab&&shade_>0.){ // poured between planks a lifetime ago, and left alone since
   float plank=sewn.y/.24,seam=1.-smoothstep(.0,.055,abs(fract(plank)-.5)-.445),board=rnd(vec2(floor(plank),floor(dot(sewn.xz,vec2(.31,.27)))));bool wall_=abs(N.y)<.5;
   paint=mix(vec3(.185,.178,.158),vec3(.115,.112,.102),smoothstep(.30,.72,weather));if(wall_)paint*=(.86+.24*board)*(1.-.35*(1.-seam));
   float run=lump(vec3(sewn.x*7.,sewn.y*.55,sewn.z*7.)),thin=lump(vec3(sewn.x*23.,sewn.y*1.3,sewn.z*23.)),top_=smoothstep(.4,2.75,sewn.y);
   paint*=1.-.62*smoothstep(.46,.70,run*.68+thin*.32)*(wall_?mix(.45,1.,top_):.5);                                   // black where rain runs
   float crack=abs(lump(sewn*vec3(1.7,1.1,1.7)+3.)+.35*lump(sewn*vec3(6.,4.,6.))-.68);paint*=1.-.75*(1.-smoothstep(.0,.014,crack));
   float damp_=.55*smoothstep(1.3,.0,sewn.y)+.62*smoothstep(1.9,2.75,sewn.y)+(wall_?0.:.55)+.30*(1.-smoothstep(.0,.05,crack)),spot=lump(sewn*2.3+11.)*.55+lump(sewn*7.9)*.30+fine*.15,moss=smoothstep(.62,.80,spot*.78+damp_*.52);
   vec3 green=mix(vec3(.026,.043,.008),vec3(.105,.120,.020),lump(sewn*31.)*.6+.4*fine);paint=mix(paint,green*(.75+.5*lump(sewn*90.)),moss);
   float lichen=smoothstep(.735,.765,lump(sewn*5.3+40.)*.7+.3*lump(sewn*19.))*(1.-moss);paint=mix(paint,vec3(.34,.33,.22),.55*lichen);gloss=.05*(1.-moss);}
 }else paint*=.63+.48*weather+.14*fine;
 if(shade_<0.){
  paint=vec3(.006,.008,.010);gloss=.9;
  if(shade_<-.86){ // leaves and grass, each a little its own colour
   float own_=rnd(floor(sewn.xz*17.)+floor(sewn.y*13.)),dry=smoothstep(.72,.95,rnd(floor(sewn.zx*9.)+7.));paint=mix(mix(vec3(.022,.046,.008),vec3(.075,.108,.018),own_),vec3(.16,.125,.045),dry*.7);gloss=.06;}
  else if(shade_<-.70){ // plate steel, rusted through its last coat of paint
   float r1=lump(sewn*vec3(3.,2.2,3.))*.6+lump(sewn*vec3(13.,9.,13.))*.4,streak=lump(vec3(sewn.x*26.,sewn.y*1.1,2.)),rusty=smoothstep(.34,.60,r1*.7+streak*.32+.12*smoothstep(1.2,.0,sewn.y));
   paint=mix(vec3(.060,.072,.062),mix(vec3(.040,.017,.009),vec3(.150,.058,.022),lump(sewn*41.)*.7+.3*fine),rusty);gloss=mix(.22,.04,rusty);
   float hand=smoothstep(.755,.79,lump(sewn*vec3(6.,4.,6.)+4.)*.75+.25*lump(sewn*vec3(31.,9.,31.)))*smoothstep(1.75,1.1,sewn.y)*smoothstep(.5,.9,sewn.y);paint=mix(paint,vec3(.046,.0032,.0026),hand*.9);}
  else if(shade_<-.55){float line=.6+.4*sin(sewn.y*520.),text=step(.55,rnd(floor(sewn.yz*vec2(46.,60.))))*step(.4,fract(sewn.y*23.));own=vec3(.10,.62,.52)*(.10+.55*text)*line;} // a screen nobody has switched off
  else if(shade_<-.30)own=vec3(3.2,.10,.06)*(.25+.75*step(.5,fract(time*.9)))*(ship?2.2:1.);
 }
 vec3 fill=ambient()*(.35+.39*sat(N.y+.25))*mix(1.,1.,open)*room+.015*room;
 vec3 light=dir*vis*sat(nl),R=reflect(v,N);float nv=sat(dot(N,V)),fres=.04+.96*pow(1.-nv,5.);
 if(torchAt.w>.003){vec3 l,e=torchOn(world,l);fill+=e*.55*sat(dot(l,N))+e*gloss*.5*pow(sat(dot(N,normalize(l+V))),60.);}
 if(abs(flashAt.w)>.001){vec3 l,e=flashOn(world,l);fill+=e*sat(dot(l,N));}
 vec3 shine=gloss>0.?(mix(vec3(.05,.055,.04),mix(horizon(R),ambient()*1.2,smoothstep(0.,.5,R.y)),smoothstep(-.1,.1,R.y))*fres*gloss*room+dir*vis*pow(sat(dot(N,normalize(L+V))),90.)*gloss*1.1):vec3(0.);
 float ember=1.-smoothstep(.018,.060,abs(weather-.64+.18*(fine-.5)));if(!ship&&!lab)own+=vec3(1.,.36,.038)*glow_*ember*step(.41,shade_);
 color=vec4(air(paint*(fill+light)+shine+own,v,dist,world.y),sat(length(light)/max(.001,length(fill+light))));
}
