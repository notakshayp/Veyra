// Small living things and what the wind carries, each placed by arithmetic
// from its number and the clock. kind 0: pollen and dust that shows only
// against the light. 1: midges over still water and glades. 2: leaves let go.
// 3: drops falling from boughs after rain. 4: bats leaving at dusk.
// 5: a butterfly or two over the flowers. 6: seed down on the wind.
// 7: rings where a fish has risen. 8: gulls over open water.
uniform float mark;uniform int kind;uniform vec4 lifeAt; // bats: the mouth they leave. x,y,z, strength
out vec2 local;out vec3 world;out vec4 look;
vec3 wrap(vec3 seed,vec3 drift,float box){return (fract(seed+drift/box-eye/box)-.5)*box+eye;}
void hide(){gl_Position=vec4(2.,2.,2.,1.);local=vec2(0.);world=vec3(0.);look=vec4(0.);}
void main(){
 int v=gl_VertexID%6;vec2 c=vec2(v==1||v==3||v==4?1.:-1.,v==2||v==4||v==5?1.:-1.);
 if(kind==4||kind==5||kind==8)c.x=(gl_VertexID<6?1.:-1.)*(.5+.5*c.x); // two wings, hinged at the body
 local=c;float lift=0.;
 float id=float(gl_InstanceID);vec3 r=vec3(rnd(vec2(id,3.7)),rnd(vec2(id,19.3)),rnd(vec2(id,47.1)));float s=rnd(vec2(id,83.));
 vec2 way=vec2(.86,.51)*(.12+.9*wind);vec3 ax=side,ay=up;float size=.01;look=vec4(1.);
 if(kind==0){
  vec3 d=vec3(way.x*time*.55,time*.02,way.y*time*.55)+.35*vec3(sin(time*.31+s*40.),sin(time*.23+r.x*50.),cos(time*.27+r.y*40.));
  world=wrap(r,d,14.);float l=distance(world,eye);size=.0011+.0016*s*s;size=max(size,l*lens*pixelY*.9);look=vec4(smoothstep(7.,4.,l)*smoothstep(.35,1.2,l),0.,s,sat(sq((.0011+.0016*s*s)/size)*1.6));
 }else if(kind==1){
  // A column of midges keeps its place while every one of them wanders.
  float swarm=floor(id/70.);vec2 cell=floor(eye.xz/34.)+vec2(mod(swarm,3.)-1.,floor(swarm/3.)-1.);float luck=rnd(cell+floor(clockH*2.));
  vec2 at=(cell+.2+.6*vec2(rnd(cell+3.),rnd(cell+9.)))*34.;float g=ground(at),h=g-wetLevel(at);
  if(mark<.5&&luck>.30||h<.15||g>150.||hollowOf(vec3(at.x,g,at.y))>=0){hide();return;}
  float t=time*(1.6+1.7*s);vec3 o=vec3(sin(t*1.3+r.x*60.)+.5*sin(t*3.1+s*50.),.8*sin(t*.9+r.y*60.)+.4*sin(t*2.7+r.z*40.),cos(t*1.1+r.z*60.)+.5*cos(t*2.9+r.x*50.));
  world=vec3(at.x,g+1.9+.35*sin(time*.21+luck*20.),at.y)+o*vec3(.42,.62,.42)*(.4+r);float l=distance(world,eye);if(l>38.){hide();return;}
  size=max(.0026,l*lens*pixelY*1.05);look=vec4(smoothstep(38.,22.,l),1.,s,sat(.34+sq(.0026/size)*2.4));
 }else if(kind==2){
  float per=9.+8.*s,run=floor(time/per+r.y),age=fract(time/per+r.y)*per;vec2 k=vec2(rnd(vec2(run,id)),rnd(vec2(id,run+5.)));
  vec2 at=floor(eye.xz/26.+k+.5)*26.-k*26.+13.;at=(fract(k-eye.xz/26.)-.5)*26.+eye.xz;
  if(textureLod(biomes,st(at),0.).g<.42){hide();return;}
  float fall=9.-age*(.85+.4*r.x),g=ground(at);if(fall<0.02){hide();return;}
  float turn_=time*(1.7+2.*r.x)+id;world=vec3(at.x,g+fall,at.y)+vec3(way.x*age*.9+.5*sin(age*1.9+id),0.,way.y*age*.9+.5*cos(age*1.6+id));
  ax=normalize(vec3(cos(turn_),.6*sin(turn_*.7),sin(turn_)));ay=normalize(cross(ax,vec3(.3*sin(turn_),1.,.4*cos(turn_*1.3))));size=.013+.012*s;
  look=vec4(smoothstep(24.,16.,distance(world,eye))*smoothstep(0.,1.,age),2.,s,1.);
 }else if(kind==3){
  float per=1.7+2.6*s,run=floor(time/per+r.y),age=fract(time/per+r.y)*per;vec2 k=vec2(rnd(vec2(run,id)),rnd(vec2(id,run+5.)));
  vec2 at=(fract(k-eye.xz/15.)-.5)*15.+eye.xz;if(textureLod(biomes,st(at),0.).g<.42){hide();return;}
  float h=2.5+5.*r.x-4.9*age*age;if(h<0.){hide();return;}
  world=vec3(at.x,ground(at)+h,at.y);float speed=9.8*age;ay=vec3(0.,1.,0.);ax=normalize(cross(ay,world-eye));world+=ay*c.y*max(.006,speed*.011);size=.0028;c.y=0.;look=vec4(smoothstep(8.,5.,distance(world,eye)),3.,s,1.);
 }else if(kind==5){
  vec2 cell=floor(eye.xz/14.)+vec2(mod(id,3.)-1.,floor(id/3.)-1.);float luck=rnd(cell+floor(clockH*3.)*1.7);vec2 at=(cell+.2+.6*vec2(rnd(cell+4.),rnd(cell+11.)))*14.;
  if(mark<.5&&luck>.5||textureLod(biomes,st(at),0.).g>.40||hollowOf(vec3(at.x,ground(at),at.y))>=0){hide();return;}
  // It hangs about one patch, dips to a flower, thinks better of it.
  float t=time*.55+luck*90.;vec2 o=vec2(sin(t)+.6*sin(t*2.3+1.)+.22*sin(t*6.1),cos(t*.8+2.)+.6*sin(t*1.9)+.22*cos(t*5.3))*1.9,o2=vec2(cos(t)+1.38*cos(t*2.3+1.)+1.3*cos(t*6.1),-.8*sin(t*.8+2.)+1.14*cos(t*1.9)-1.2*sin(t*5.3));
  at+=o;float g=ground(at),h=g-wetLevel(at);if(h<.4||g>175.){hide();return;}
  float rest_=smoothstep(.75,.95,sin(t*.37+luck*9.));world=vec3(at.x,g+mix(1.22+.30*sin(t*1.7)+.12*sin(time*9.+luck*40.),.80,rest_),at.y);
  float l=distance(world,eye);if(l>24.){hide();return;}
  vec3 f=normalize(vec3(o2.x,.25*cos(t*1.7),o2.y));ax=normalize(cross(f,vec3(0.,1.,0.)));ay=f;float beat=mix(sin(time*(24.+6.*luck)),.75+.25*sin(time*1.3),rest_);
  size=.030+.010*r.x;lift=.45+.85*beat;look=vec4(smoothstep(24.,17.,l),5.,fract(luck*41.),1.);
 }else if(kind==6){
  vec3 d=vec3(way.x*time*.8,-time*.035,way.y*time*.8)+.6*vec3(sin(time*.23+s*40.),.7*sin(time*.31+r.x*50.),cos(time*.19+r.y*40.));
  world=wrap(r,d,20.);float l=distance(world,eye);size=.007+.006*s;size=max(size,l*lens*pixelY*1.2);float g=world.y-ground(world.xz);
  look=vec4(smoothstep(10.,6.,l)*smoothstep(.4,1.4,l)*smoothstep(0.,.3,g),6.,s,sat(sq((.007+.006*s)/size)));
 }else if(kind==7){
  float per=7.+11.*s,run=floor(time/per+r.y),age=fract(time/per+r.y)*per;vec2 k=vec2(rnd(vec2(run,id)),rnd(vec2(id,run+5.))),at=(fract(k-eye.xz/70.)-.5)*70.+eye.xz;float L=wetLevel(at);
  if(age>4.2||L<1.||L-ground(at)<1.1){hide();return;}
  size=.25+.52*age;world=vec3(at.x,L+.035,at.y);ax=vec3(1.,0.,0.);ay=vec3(0.,0.,1.);float l=distance(world,eye);look=vec4(smoothstep(4.2,1.2,age)*smoothstep(36.,24.,l),7.,size,age);
 }else if(kind==8){
  // Each bird banks through a broad arc. Flapping comes in short groups
  // between glides. World-space wrapping only takes place beyond the fade.
  float flock=floor(id/3.),rank=mod(id,3.);
  vec2 seedAt=vec2(rnd(vec2(flock,8.)),rnd(vec2(flock,31.)));
  vec2 centre=(fract(seedAt-eye.xz/292.)-.5)*292.+eye.xz;
  float water=wetLevel(centre);
  if(water-ground(centre)<.48){hide();return;}
  float a=time*(.21+seedAt.x*.08)+6.28*seedAt.y+rank*.18;
  vec2 radial=vec2(cos(a),sin(a));
  vec2 point=centre+radial*(28.+6.*r.x+rank*3.);
  float gullY=water+9.+seedAt.y*13.+2.5*sin(a*1.7+rank)+rank;
  world=vec3(point.x,gullY,point.y);
  float range_=distance(world,eye);
  float visible=(1.-smoothstep(81.,102.,range_))*smoothstep(2.,7.,gullY-ground(point));
  float flap=smoothstep(.28,.72,sin(time*1.12+8.*r.z));
  lift=.16+.53*flap*sin(time*(17.+r.y*3.)+id*5.);
  ax=normalize(vec3(radial.x,.24+.12*sin(a+id),radial.y));
  ay=vec3(-radial.y,0.,radial.x);
  size=.60+.13*s;look=vec4(visible*lifeAt.w,8.,s,1.);
 }else{
  // They come out in a loose string, climb, and scatter over the slope.
  float t=time*.115+id*.071+s*.05,age=fract(t)*22.,run=floor(t);float a=rnd(vec2(run,id))*6.283;
  vec3 out_=vec3(lifeAt.w>0.?cos(a)*.55:0.,0.,1.);float d=age*5.6;
  vec3 p=lifeAt.xyz+vec3(out_.x*d*.6,1.5+.22*d+.0045*d*d,out_.z*d);
  p+=vec3(2.2*sin(age*2.1+id)+.7*sin(age*5.3+id*2.),1.1*sin(age*3.4+id*1.7),1.6*cos(age*1.9+id*.7))*smoothstep(0.,3.,age);
  vec3 q=p+vec3(cos(age*2.1+id),.3*cos(age*3.4+id),1.4);vec3 f=normalize(q-p);
  float beat=sin(time*(38.+9.*s)+id*4.);ax=normalize(cross(f,vec3(0.,1.,0.)));ay=f;
  size=.13;world=p;lift=.12+.62*beat;look=vec4(smoothstep(0.,1.5,age)*smoothstep(22.,17.,age)*lifeAt.w,4.,s,1.);
 }
 if(look.x<.004){hide();return;}
 world+=size*(ax*c.x*cos(lift)+vec3(0.,1.,0.)*abs(c.x)*sin(lift)+ay*c.y);gl_Position=project(world);
}
