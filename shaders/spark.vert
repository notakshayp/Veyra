// Everything a shot throws about: smoke, sparks, tracers, chips, holes and the
// flash. where: place, size. way: direction or drift, kind. tint: colour, share.
layout(location=0)in vec4 where_;layout(location=1)in vec4 way;layout(location=2)in vec4 tint;layout(location=3)in vec4 more; // more: turn, length, spare, glow
out float dryFilm;out vec3 core,lies;out vec2 local;out vec4 paint;out vec3 seen;out vec4 kind_;
void main(){
 int v=gl_VertexID%6;vec2 c=vec2(v==1||v==3||v==4?1.:-1.,v==2||v==4||v==5?1.:-1.);local=c;dryFilm=more.z;core=where_.xyz;lies=way.xyz;vec3 p=where_.xyz;float s=where_.w,k=way.w;
 if(k>6.5){
  p+=side*c.x*s+vec3(0.,(c.y*.5+.5)*more.y,0.);
 }else if((k>.5&&k<1.5)||(k>5.5&&k<6.5)){ // a streak seen from the side, never thinner than a pixel
  vec3 d=normalize(way.xyz),to=normalize(eye-p),w=cross(d,to);w/=max(length(w),more.y>1.?.002:.05);float far=length(p-eye),px=far*lens*pixelY;s=max(s,px*1.1);p+=d*(c.y*.5-.5)*more.y+w*c.x*s;
 }else if((k>2.5&&k<3.5)||(k>4.5&&k<5.5)){vec3 n=normalize(way.xyz),a=normalize(cross(abs(n.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.),n)),b=cross(n,a);float q=more.x;if(k>4.5&&k<5.5)s=s*1.35+.05;p+=n*.012+(a*cos(q)+b*sin(q))*c.x*s+(b*cos(q)-a*sin(q))*c.y*s;}
 else if(k>3.5&&k<4.5){
  // Project the barrel direction, including recoil, into the flash plane.
  vec2 d=vec2(dot(lies,side),dot(lies,up));
  d=length(d)>.005?normalize(d):vec2(0.,1.);
  vec3 axis=side*d.x+up*d.y,crossAxis=up*d.x-side*d.y;
  p+=axis*c.y*s+crossAxis*c.x*s;
 }
 else{float q=more.x;p+=(side*cos(q)+up*sin(q))*c.x*s+(up*cos(q)-side*sin(q))*c.y*s;}
 vec3 lit=ambient()*1.15+solar()*(.25+.45*sat(sun.y))*mix(1.,.15,shelterAt(p));if(torchAt.w>.003){vec3 l;lit+=torchOn(p,l)*.7;}if(abs(flashAt.w)>.001){vec3 l;lit+=flashOn(p,l)*.5;}
 if(k<2.5&&tint.r>tint.g*4.&&tint.r<.3){
  float backlit=pow(max(0.,dot(normalize(p-eye),sun)),6.);
  lit+=solar()*backlit*.48*(1.-shelterAt(p));
 }
 paint=vec4(tint.rgb*mix(lit,vec3(1.),more.w),tint.a);seen=p;kind_=vec4(k,more.x*7.3+where_.w*3.,more.w,s);gl_Position=project(p);
}
