layout(location=0)in vec3 pos;
layout(location=1)in vec3 localN;
layout(location=2)in vec2 tex;
layout(location=3)in vec4 trait; // occlusion, flexibility, phase, material
layout(location=4)in vec4 inst;  // root, height
layout(location=5)in vec4 data;  // turn, tint, width, form
layout(location=6)in vec4 site;  // sunlight at root and crown, stand density, seed
uniform int lod,bake;
uniform float bakeTurn;
uniform vec2 bands,reach;
out vec3 world,N;
out vec2 uv,keep;
out vec4 attr; // occlusion, height, tint, material
flat out vec2 stand_;
out vec3 stand; // sunlight past the mountains, crowding, tree height
flat out vec4 card; // reliefs: turn, form, elevation, width
flat out vec3 cardR,cardU;
void main(){
 float s=inst.w;keep=vec2(0.,2.);card=vec4(0.);cardR=cardU=vec3(0.);
 vec2 away=inst.xz-eye.xz;float dist=length(away);
 vec2 lean=(vec2(fract(site.w*17.3),fract(site.w*41.7))-.5)*.10;
 // One in a dozen has been pushed over and gone on growing. The dead lean more.
 lean*=1.+4.5*step(.917,fract(site.w*97.31))+(data.w>6.5&&data.w<7.5?2.2:0.);if(data.w>7.5&&data.w<8.5)lean+=vec2(.16,.10);
 float wave=inst.x*.21+inst.z*.13;
 vec2 sway=vec2(.011+.012*sin(time*1.1+wave),.009*cos(time*.87+wave*1.3))*wind*(1.+1.1*front_(inst.xz,time));
 // Coherent gusts pass across the grove before the flexible tips respond.
 float travelling=sin(wave*.78-time*1.31);
 sway+=vec2(.009,.003)*wind*travelling;
 stand=vec3(site.x,site.z,s);stand_=inst.xz;
 if(lod==2){
  if(dist<reach.x||dist>reach.y){gl_Position=vec4(2.,2.,2.,1.);return;}
  // A plate through the middle of the tree that faces the viewer, tipped
  // back when seen from above. The fragment shader finds the solid crown
  // behind it. In a shadow pass the sun is the viewer.
  bool casting=pass>1.5;vec3 to=casting?shadowSun*1e4:eye-(inst.xyz+vec3(0.,.5*s,0.));
  vec2 D=normalize(to.xz+1e-5);float el=clamp(atan(to.y,length(to.xz)),-.75,casting?1.1:.75),ce=cos(el),se=sin(el);
  float turn=atan(D.y,D.x)-data.x,wide=.40*data.z,tall=.53*ce+.40*abs(se);
  vec3 R=vec3(D.y,0.,-D.x),U=vec3(-D.x*se,ce,-D.y*se),F=vec3(D.x*ce,se,D.y*ce);
  vec2 q=vec2(pos.x*wide,(pos.y*2.-1.)*tall);
  // Push the plate to the front of the crown, so nothing in it is clipped.
  vec3 p=vec3(0.,.5,0.)+R*q.x+U*q.y;
  float up=clamp(p.y,0.,1.);p.xz+=(lean+sway)*up*up;
  world=p*s+inst.xyz;N=F;uv=q;
  card=vec4(turn,data.w,el,data.z);cardR=R;cardU=U;
  attr=vec4(1.,pos.y,data.y,4.);
  if(pass<1.5){float s2=smoothstep(bands.x-8.,bands.x,dist);if(pass>.5)s2=smoothstep(22.,30.,dist);keep=vec2(1.-s2,2.);}
  gl_Position=project(world);
  return;
 }
 vec3 p=pos,n=localN;uv=tex;
 if(trait.w<3.5){
  // One tile is a metre along the stem. Vary the starting scar by tree.
  uv.y*=s/(trait.w<1.5?1.04:.62);
  if(bake==0)uv+=vec2(site.w,fract(site.w*11.83));
 }
 if(bake>0){
  vec2 D=vec2(cos(bakeTurn),sin(bakeTurn));
  world=p;N=n;attr=vec4(trait.x,p.y,.5,trait.w);stand=vec3(1.,0.,9.);
  gl_Position=vec4(dot(p.xz,vec2(D.y,-D.x))/.39,(p.y+.02)/1.04*2.-1.,-dot(p.xz,D)*1.5,1.);
  return;
 }
 // Boughs nod, sprays shiver, and the stem bends slowly as a whole.
 float ph=trait.z*6.2832+data.x*3.;
 float gust=.55+.45*sin(time*.6+wave)+.25*sin(time*1.7+wave*2.3);
 p+=vec3(sin(time*1.73+ph),.8*sin(time*2.31+ph*1.3),cos(time*1.37+ph*.7))*trait.y*(.0006+.0034*wind*gust);
 p.xz*=data.z;
 float ca=cos(data.x),sa=sin(data.x);mat2 rot=mat2(ca,sa,-sa,ca);
 p.xz=rot*p.xz;n.xz=rot*n.xz;
 float up2=max(p.y,0.);p.xz+=(lean+sway)*up2*up2;
 if(pass<1.5){
  float s1=smoothstep(bands.x-8.,bands.x,dist),s2=smoothstep(bands.y-24.,bands.y,dist);
  keep=lod==0?vec2(0.,1.-s1):vec2(0.,1.-smoothstep(22.,30.,dist));
 }
 world=p*s+inst.xyz;N=n;
 attr=vec4(trait.x,pos.y,data.y,trait.w);stand.x=mix(site.x,site.y,sat(pos.y));
 gl_Position=project(world);
}
