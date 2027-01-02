// Everything a shot throws about: smoke, sparks, tracers, chips, holes and the
// flash. where: place, size. way: direction or drift, kind. tint: colour, share.
layout(location=0)in vec4 where_;layout(location=1)in vec4 way;layout(location=2)in vec4 tint;layout(location=3)in vec4 more; // more: turn, length, spare, glow
out float dryFilm;out vec3 core,lies;out vec2 local;out vec4 paint;out vec3 seen;out vec4 kind_;
vec3 facing(vec2 a){float c=cos(a.y);return vec3(sin(a.x)*c,sin(a.y),cos(a.x)*c);}
void main(){
 int v=gl_VertexID%6;vec2 c=vec2(v==1||v==3||v==4?1.:-1.,v==2||v==4||v==5?1.:-1.);local=c;dryFilm=more.z;core=where_.xyz;lies=way.xyz;vec3 p=where_.xyz;float s=where_.w,k=way.w;
 if(k>8.5&&k<10.5){ // one piece of a joined strip: both ends carry their own direction, width and age
  bool far_=c.y>0.;vec3 a=where_.xyz,b=way.xyz;p=far_?b:a;
  vec3 t=facing(far_?tint.zw:tint.xy),to=normalize(eye-p),w=cross(t,to);float l=length(w);
  s=far_?more.x:where_.w;float px=distance(p,eye)*lens*pixelY;
  float bits=more.z,seed=mod(bits,32.),la=mod(floor(bits/32.),32.)/31.,lb=mod(floor(bits/1024.),32.)/31.,ds=floor(bits/32768.)*.01;
  // Gas keeps its girth when seen from behind. A bolt narrows instead of
  // spreading over the screen, but never below a pixel.
  if(k<9.5)w=l>1e-4?w/l:side;else{w/=max(l,.16);s=max(s,px*.9);}
  p+=w*c.x*s;local=vec2(c.x,far_?1.:0.);
  paint=vec4(far_?fract(more.y)/.996:floor(more.y)/255.,seed,more.w+(far_?ds:0.),far_?lb:la);
  seen=p;core=b-a;lies=t;dryFilm=time;kind_=vec4(k,s,px,l);gl_Position=project(p);return;
 }
 if(k>14.5){
  // Fit the quad to the projected travel during a short exposure. End-on
  // drops stay round, including those coming straight toward the lens.
  vec3 v_=way.xyz;
  vec3 ray_=normalize(p-eye);
  vec3 lateral=v_-ray_*dot(ray_,v_);
  float speed_=length(lateral);
  vec3 axis=speed_>.0001?lateral/speed_:up;
  vec3 across=normalize(cross(axis,ray_));
  float px_=max(distance(p,eye)*lens*pixelY,.00001);
  float radius_=max(s,.86*px_);
  float travel=min(min(more.y,speed_*.0056),s*6.);
  float elong=.0;
  if(k<15.5){
   elong=travel*.5/radius_;
   p+=across*c.x*radius_+axis*(c.y*(radius_+.5*travel)-.5*travel);
  }else{
   // A short fan of fine atomised droplets. No rising smoke animation.
   p+=s*(across*c.x*(.52+.24*more.z)+axis*c.y*1.08);
  }
  vec3 light_=ambient()*1.02+keyLight()*(.35+.37*sat(lightVec().y))*mix(1.,.14,shelterAt(p));
  if(torchAt.w>.003){vec3 l;light_+=torchOn(p,l)*.52;}
  if(abs(flashAt.w)>.001){vec3 l;light_+=min(flashOn(p,l)*.36,vec3(1.7));}
  // The spray absorbs most of the incident light. The small beads
  // retain a specular edge, the fine mist has no emissive lobe.
  light_/=1.+(k>15.5?1.40:.62)*max(light_.r,max(light_.g,light_.b));
  paint=vec4(tint.rgb*light_,tint.a*min(1.,s/radius_));
  seen=p;kind_=vec4(k,more.x,elong,radius_);gl_Position=project(p);return;
 }
 if(k>13.5){
  vec3 delta=way.xyz;
  p+=delta*(.5+.5*c.y);
  vec3 right_=cross(delta,eye-p);
  float px_=distance(p,eye)*lens*pixelY;
  p+=(length(right_)>.0001?normalize(right_):side)*c.x*max(s,1.58*px_);
  paint=tint;seen=p;kind_=vec4(k,s,px_,0.);gl_Position=project(p);return;
 }
 if(k>12.5){
  // Conservative bounds only. The fragment intersects the world-space capsule.
  lies=normalize(way.xyz);
  vec3 mid=p-lies*(.5*more.y),viewDir=normalize(mid-eye);
  float px=distance(mid,eye)*lens*pixelY;
  float bound=.54*more.y*length(cross(viewDir,lies))+3.*max(px,s);
  p=mid+(side*c.x+up*c.y)*bound;
  paint=tint;seen=p;kind_=vec4(k,s,more.y,px);gl_Position=project(p);return;
 }
 if(k>11.5){ // thrown earth, standing where it was struck. more.x mirrors it
  vec3 d=normalize(way.xyz),to=normalize(eye-p),w=cross(d,to);w=length(w)>.05?normalize(w):side;p+=d*(c.y*.5+.5)*s*2.*.94-d*s*.10+w*c.x*s;local=vec2(more.x>3.14?-c.x:c.x,c.y);
  vec3 l=ambient()*1.1+solar()*(.35+.55*sat(sun.y))*mix(1.,.15,shelterAt(p));if(torchAt.w>.003){vec3 q;l+=torchOn(p,q)*.7;}if(abs(flashAt.w)>.001){vec3 q;l+=flashOn(p,q)*.5;}
  paint=vec4(tint.rgb*l,tint.a);seen=p;core=where_.xyz;dryFilm=more.z;kind_=vec4(k,0.,0.,s);gl_Position=project(p);return;
 }
 if(k>10.5){ // a lick of flame rooted at its foot
  vec3 d=normalize(way.xyz),to=normalize(eye-p),w=cross(d,to);w=length(w)>.05?normalize(w):side;
  float tall=s*mix(.55,1.,length(cross(d,to)));p+=d*(c.y*.5+.42)*tall+w*c.x*tint.w;
  local=vec2(c.x,c.y*.5+.5);paint=tint;seen=p;core=where_.xyz;dryFilm=more.z;kind_=vec4(k,tint.w,s,0.);gl_Position=project(p);return;
 }
 if(k>6.5&&k<7.5){
  p+=side*c.x*s+vec3(0.,(c.y*.5+.5)*more.y,0.);
 }else if((k>.5&&k<1.5)||(k>5.5&&k<6.5)){ // a streak seen from the side, never thinner than a pixel
  vec3 d=normalize(way.xyz),to=normalize(eye-p),w=cross(d,to);w/=max(length(w),more.y>1.?.002:.05);float far=length(p-eye),px=far*lens*pixelY;s=max(s,px*1.1);p+=d*(c.y*.5-.5)*more.y+w*c.x*s;
 }else if((k>2.5&&k<3.5)||(k>4.5&&k<5.5)){vec3 n=normalize(way.xyz),a=normalize(cross(abs(n.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.),n)),b=cross(n,a);float q=more.x;if(k>4.5&&k<5.5)s=s*1.35+.05;p+=n*.012+(a*cos(q)+b*sin(q))*c.x*s+(b*cos(q)-a*sin(q))*c.y*s;}
 else if(k>3.5&&k<4.5){
  // Project the barrel direction, including recoil, into the flash plane.
  vec3 ray=p-eye;
  vec3 slope=lies-ray*(dot(lies,front)/max(.05,dot(ray,front)));
  vec2 d=vec2(dot(slope,side),dot(slope,up));
  float stretch=min(1.,length(d)*2.5);
  d=length(d)>.005?normalize(d):vec2(0.,1.);
  vec3 axis=side*d.x+up*d.y,crossAxis=up*d.x-side*d.y;
  // Spend more of the quad in front of the bore. When looking down
  // the sight, keep the expanding gas visible above and around the post.
  float axial=.84+.38*stretch;
  p+=axis*(c.y+.32)*s*axial+crossAxis*c.x*s;
  local.y+=.32;
 }
 else if(k<.5&&more.y<0.){
  // Stretch along projected velocity, then let the plume roll and rise.
  vec2 flow=vec2(dot(way.xyz,side),dot(way.xyz,up));
  vec2 dir=normalize(flow+vec2(.0001,.02));
  vec2 perp=vec2(dir.y,-dir.x);
  float narrow=mix(more.y< -1.5?.69:.84,1.,dryFilm);
  vec2 offset=s*(perp*c.x*narrow+dir*c.y*(1.28-.22*dryFilm));
  p+=side*offset.x+up*offset.y;
  float ca=cos(more.x),sa=sin(more.x);
  local=mat2(ca,sa,-sa,ca)*c;
 }
 else{float q=more.x;p+=(side*cos(q)+up*sin(q))*c.x*s+(up*cos(q)-side*sin(q))*c.y*s;}
 vec3 lit=ambient()*1.15+solar()*(.25+.45*sat(sun.y))*mix(1.,.15,shelterAt(p));if(torchAt.w>.003){vec3 l;lit+=torchOn(p,l)*.7;}if(abs(flashAt.w)>.001){vec3 l,q=flashOn(p,l)*.5;lit+=k<.5?min(q,lit*.45+vec3(.05)):q;} // smoke at the muzzle glows, it does not white out the view
 if(k<2.5&&tint.r>tint.g*4.&&tint.r<.3){
  float backlit=pow(max(0.,dot(normalize(p-eye),sun)),6.);
  lit+=solar()*backlit*.48*(1.-shelterAt(p));
 }
 // Tiny particles scatter only a fraction of the close flashlight beam.
 if(k<.5&&more.y<0.)lit=min(lit,ambient()*1.24+solar()*.60+vec3(.15))+solar()*.27*pow(sat(dot(normalize(p-eye),sun)),5.)*(1.-shelterAt(p));
 paint=vec4(tint.rgb*mix(lit,vec3(1.),more.w),tint.a);seen=p;kind_=vec4(k<.5&&more.y<0.?-1.:k,more.x*7.3+where_.w*3.,more.w,s);gl_Position=project(p);
}
