// Spray torn from breaking crests. Each instance is one clot of droplets.
// It is born on the crest nearest its own spot on the map, so all of them
// gather along the waves that are breaking now, then flies and falls.
out vec2 uv;out vec4 tint;
float r1(float n){return fract(sin(n*12.9898+4.1)*43758.5453);}
void main(){
 float id=float(gl_InstanceID);gl_Position=vec4(2.,2.,2.,1.);uv=vec2(0.);tint=vec4(0.);
 float mist=step(.90,r1(id+.7)),life=mist>.5?1.05:.62+.5*r1(id+3.1),ph=r1(id+9.7),k=floor(time/life+ph),born=(k-ph)*life,age=time-born;
 float key=id+k*.6180339;
 const float area=86.;
 vec2 home=eye.xz+front.xz*18.,q=home+(fract(vec2(r1(id+.31),r1(id+.77))-home/area)-.5)*area;
 vec4 S=shoreAt(q);if(S.y>9.||S.y<-2.)return;
 float m=0.,c=1.,A=0.,x;
 for(int i=0;i<3;i++){ // slide along the wave's path until it is on the crest
  float s=surfClock(born+S.x);if(i==0)m=floor(s+.5);x=s-m;A=surfAmp(q,m);
  c=sqrt(9.8*clamp(S.y+.35*A,.12,6.));q+=S.zw*x*surfPeriod*c;S=shoreAt(q);
 }
 if(S.y<.05||S.y>4.)return;
 float along=textureLod(grain,q/43.+vec2(m*.137,m*.291),1.).r-.6,t=brokenFor(breakDepth(A),S.y)+3.2*along+.35;
 float zest=smoothstep(.02,.25,t)*smoothstep(1.9,.5,t)*smoothstep(.22,.75,A);
 if(r1(key+1.9)>zest)return;
 float top=min(1.1*A,.78*S.y+.05),power=sqrt(9.8*top);vec2 dir=S.zw,side_=vec2(-dir.y,dir.x);
 float a=r1(key+2.3),b=r1(key+5.9),e=r1(key+8.2);
 vec3 v=vec3(dir*(c*.72+power*(.05+.62*a)),0.).xzy;v.y=power*(.30+.95*b*b);v.xz+=side_*(e-.5)*1.5;
 vec2 breeze=vec2(.86,.51)*wind*2.6;
 vec3 p=vec3(q.x,level+top*(.62+.3*a),q.y);p.xz+=dir*top*(.1+.7*b);
 float drag=mist>.5?2.2:.75,g=mist>.5?1.5:9.8,fade=(1.-exp(-drag*age))/drag;
 p+=v*fade;p.y-=.5*g*age*age*(mist>.5?.35:1.);p.xz+=breeze*age*age*(mist>.5?.4:.12);
 if(p.y<level-.1)return;
 float size=mist>.5?mix(.10,.75,age/life)*(.6+.8*e):(.012+.034*e*e)*(1.+age*.5);
 vec3 d=p-eye;float z=dot(d,front);if(z<.3||z>95.)return;
 size=max(size,z*lens*pixelY*1.1);float real=(.012+.034*e*e)/size;
 int n=gl_VertexID%6;uv=vec2(n==1||n==2||n==4?1.:-1.,n==2||n==4||n==5?1.:-1.);
 // Fast drops draw out along their flight.
 vec3 now=v*exp(-drag*age)-vec3(0.,g*age,0.);vec2 w=vec2(dot(now,side),dot(now,up));float sp=length(w);
 vec2 ax=mist>.5||sp<.1?vec2(1.,0.):w/sp,ay=vec2(-ax.y,ax.x);float stretch=mist>.5?1.:1.+min(sp*.010/size,3.5);
 vec2 o=(ax*uv.x*stretch+ay*uv.y)*size;
 gl_Position=project(p+side*o.x+up*o.y);
 float out_=smoothstep(0.,.08,age/life)*(1.-smoothstep(.55,1.,age/life))*smoothstep(95.,55.,z)*smoothstep(.3,1.4,z);
 float back=pow(sat(dot(normalize(d),lightVec())),4.);
 vec3 light=ambient()*.95+solar()*skyShade(p)*(.40+1.3*back);
 vec3 away;light+=torchOn(p,away)*.5;
 tint=vec4(light*.82,(mist>.5?.030:.85*sat(real*1.6))*out_);
}
