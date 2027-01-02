in vec2 local;in vec3 world;in vec4 look;out vec4 color;uniform float mark;
void main(){
 if(mark>1.5){color=vec4(.55,0.,0.,1.);return;} // the test bench looks for these
 vec3 v=world-eye;float dist=length(v);v/=dist;vec3 L=lightVec(),sunny=keyLight();
 shadowTaps=2;shadowNoise=rnd(gl_FragCoord.xy+frameId);vec4 l=hollowLight(world);float under=1.-smoothstep(.30,.54,l.x);
 float lit=smoothstep(.006,.03,l.x)*landShadow(world)*skyShade(world);if(lit>.01)lit*=shadow(world);
 float to=pow(sat(dot(v,L)),6.),r=dot(local,local),a=0.;vec3 c,tl,e=torchOn(world,tl);vec3 amb=ambient()*mix(1.,l.x*1.72,under);
 if(look.y<.5){if(r>1.)discard;a=look.x*look.w*(1.-r);c=sunny*lit*(.10+2.6*to)*(1.+1.5*under)+e*.35+amb*.02;color=vec4(c*a,a*.12);return;}
 if(look.y<1.5){if(r>1.)discard;a=look.x*look.w*(1.-r);c=vec3(.030,.026,.022)*(amb+sunny*lit*(.5+7.*to));color=vec4(c*a,a*.55);return;}
 if(look.y<2.5){float w=abs(local.x)-(1.-local.y*local.y)*.55;if(w>0.)discard;c=mix(vec3(.20,.125,.045),vec3(.115,.105,.035),look.z)*(amb*.9+sunny*lit*(.45+.6*to)+e*.5);a=look.x;color=vec4(air(c,v,dist,world.y)*a,a);return;}
 if(look.y<3.5){a=look.x*(1.-local.x*local.x)*.55;c=amb*.9+sunny*lit*(.15+2.*to)+e*.8;color=vec4(c*a,a*.5);return;}
 if(look.y>4.5&&look.y<5.5){ // four wings, dusted with colour, dark along the rim
  float x=abs(local.x),y=local.y;float fore=length(vec2((x-.50)/.52,(y-.28-.30*x)/.40)),hind=length(vec2((x-.38)/.40,(y+.38)/.36)),w=min(fore,hind);if(w>1.&&max(x*9.,abs(y)*1.5)>1.)discard;
  vec3 dye=look.z<.34?vec3(.62,.60,.50):look.z<.72?vec3(.52,.20,.035):vec3(.055,.105,.27);dye*=mix(1.,.16,smoothstep(.66,.95,w));if(look.z>=.34&&look.z<.72)dye*=mix(1.,.2,smoothstep(.55,.9,sin(x*21.)*sin(y*19.+2.)));if(w>1.)dye=vec3(.03);
  c=dye*(amb*1.1+sunny*lit*(.55+.8*to)+e*.5);color=vec4(air(c,v,dist,world.y)*look.x,look.x);return;}
 if(look.y>5.5&&look.y<6.5){if(r>1.)discard;a=look.x*look.w*(1.-r)*(.35+.65*(1.-r));c=amb*.8+sunny*lit*(.35+1.6*to)+e*.4;a*=.62;color=vec4(air(c,v,dist,world.y)*a,a);return;}
 if(look.y>7.5){
  float span=abs(local.x),chord=.22-.16*span;
  float wing=abs(local.y+.24*span*span-.08*sin(span*3.))-chord;
  float breast=length(vec2(local.x*6.8,local.y*1.9))-1.;
  if(min(wing,breast)>0.)discard;
  c=mix(vec3(.54,.52,.49),vec3(.062,.066,.071),smoothstep(.68,.88,span))*(amb+sunny*lit*.23);
  color=vec4(air(c,v,dist,world.y)*look.x,look.x);return;
 }
 if(look.y>6.5){float q=sqrt(r);if(q>1.)discard;
  // Two or three low swells, each tilting the sky toward the eye and away.
  float wave=sin((q-.93)*look.z*17.)*exp(-(1.-q)*look.z*3.2)*smoothstep(1.,.90,q);vec2 tilt=local/max(q,.05)*wave*.55*look.x;vec3 n=normalize(vec3(tilt.x,1.,tilt.y)),R=reflect(v,n),R0=reflect(v,vec3(0.,1.,0.));
  float f1=.02+.98*pow(1.-sat(-dot(v,n)),5.),f0=.02+.98*pow(1.-sat(-v.y),5.);vec3 d=horizon(R)*f1-horizon(R0)*f0;float dark=sat(-dot(d,vec3(.33))*2.5);
  color=vec4(max(d,0.)*look.x,dark*look.x);return;}
 // A bat is a flicker: two scalloped wings and hardly any body.
 float x=abs(local.x),edge=.42*(1.-x)+.10*cos(x*17.);if(local.y>edge*.8+.10||local.y<-edge*.75-.06+.35*x*x)discard;
 c=vec3(.016,.014,.013)*(amb*2.+sunny*lit)+e*vec3(.05,.045,.04);color=vec4(air(c,v,dist,world.y)*look.x,look.x);
}
