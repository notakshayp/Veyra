uniform vec4 stormEye;
in vec2 uv;out vec4 color;
float cloudDetail(vec2 p){
 vec2 a=vec2(.71*p.x+.71*p.y,.71*p.y-.71*p.x);
 vec4 w=textureLod(grain,a*5.73,0.),v=textureLod(grain,p*15.21,0.);
 return (.59-w.r)*.149+(.39-v.g)*.057+(.49-w.b)*.043;
}
// Round the caves the turf is cut away, and the rock does not reach every edge
// of the cut. Below the horizon there is always ground, so a ray that slips
// through a gap finds packed earth here instead of open sky.
bool earthBehind(vec3 d){
 if(d.y>-.004||pass>.5)return false;
 float near_=1e9;for(int i=0;i<2;i++){vec2 mid=vec2(hollowAt[i].x+.5*hollowSize[i].x/hollowSize[i].w,hollowAt[i].y-.5*hollowSize[i].y/hollowSize[i].w);near_=min(near_,distance(mid,eye.xz)-.75*max(hollowSize[i].x,hollowSize[i].y)/hollowSize[i].w);}
 if(near_>90.)return false;
 float t=.6;vec3 p=eye;bool hit=false;
 for(int i=0;i<22;i++){p=eye+d*t;if(p.y<h0(p.xz)-.05){hit=true;break;}t+=max(.35,(p.y-h0(p.xz))*.7);if(t>160.)break;}
 if(!hit&&underRock<.5||hollowOf(p)<0)return false;
 vec4 g=texture(grain,p.xz*.9+p.y*.6);float day=sat(hollowLight(p+vec3(0.,1.2,0.)).x);
 color=vec4(air(vec3(.052,.043,.032)*(.45+1.1*g.g)*(ambient()*(.10+.5*day)+solar()*.16*day*landShadow(p)),d,t,p.y),.5);return true;
}
// The weather that hangs over the stone: one heavy cloud, gathered by the light
// as it passes through, not a picture of a cloud. Bulges hang from its belly, its
// rim is torn, and it turns as slowly as a real one. What glows is deep inside.
uniform vec4 stormNow; // light of the present discharge, and where it lands
vec4 two(vec2 u,float y,float s,float l){return .5*(textureLod(grain,vec2(u.x+.41*u.y,y)/s,l)+textureLod(grain,vec2(u.y-.37*u.x,y+.31*s)/(s*1.13),l));}
// Above nothing there is cloud, and how deep in. q: from the middle of its base.
// lie: how deep the same place is seen from below, which needs no second look.
float massAt(vec3 q,float fine_,out float lie){
 float r=length(q.xz)/1250.,a=time*.0050+.8*exp(-2.*r);vec2 u=mat2(cos(a),-sin(a),sin(a),cos(a))*q.xz;
 vec4 w=textureLod(grain,u/6100.+.37,2.),A=textureLod(grain,vec2(u.x+.41*u.y,q.y*1.2+.35*u.y)/1720.,2.),B=fine_<-.5?vec4(.6,.4,.5,.5):textureLod(grain,vec2(u.y-.37*u.x,q.y*1.3+.3*u.x-time*1.1)/600.,1.5);
 float env=1.10-1.36*r*r-.25*r+(w.r-.6)*2.0+(.4-w.g)*1.4;                               // lobes: never round
 float swell=(A.r-.6)*1.9+(.4-A.g)*1.25,knot=(B.r-.6)*1.55+(.4-B.g)*1.25;
 float hang=215.-330.*swell-235.*knot-90.*sat(env);                                    // the belly hangs in bags
 float body=min(env+.55*swell+.45*knot,(q.y-hang)/115.);body=min(body,(640.-q.y)/150.+.5*swell);
 if(fine_>.5){vec4 C=textureLod(grain,vec2(u.x+.41*u.y,q.y*1.3+.4*u.x+time*1.6)/171.,.6);body+=((C.r-.6)*1.1+(.4-C.b)*.75)*mix(1.,.35,sat(body));}
 lie=min(env+.55*swell+.45*knot,(q.y-120.-hang)/115.);return body;
}
vec3 stormOver(vec3 sky,vec3 d){
 float base=stormEye.y-190.,tall=700.,ht=eye.y,flat_=max(length(d.xz),1e-4);if(base<=ht+30.)return sky;
 vec2 c=stormEye.xz-eye.xz,way=d.xz/flat_;float side_=c.x*way.y-c.y*way.x,facing_=dot(way,c/max(length(c),1.));
 float day=daylight(),flash=stormNow.x*stormEye.w,rise=smoothstep(.004,.16,d.y);
 // It takes the light out of the whole sky on its side, without an edge.
 sky*=1.-(.26+.36*rise*exp(-sq(side_/3400.))*smoothstep(-.9,.8,facing_))*stormEye.w*mix(.6,1.,day);
 float along=dot(c,way)/flat_;const float R=2250.;if(abs(side_)>R)return sky;float half_=sqrt(R*R-side_*side_)/flat_;
 float t0=max((base-ht)/d.y,along-half_),t1=min((base+tall-ht)/d.y,along+half_);if(t1<=t0||d.y<.004)return sky;
 int n=pass>.5?4:quality<.5?6:9;t1=min(t1,t0+1900.);float dt=(t1-t0)/float(n),j=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
 float through=1.,depth_=0.;vec3 sum=vec3(0.),L=lightVec();vec3 to=normalize(vec3(L.x,.22,L.z))*170.;vec2 hit=stormNow.yw-stormEye.xz;
 for(int i=0;i<n;i++){
  float t=t0+(float(i)+j)*dt;vec3 q=eye+d*t-vec3(stormEye.x,base,stormEye.z);float lie_,none_;float in_=massAt(q,pass>.5?0.:1.,lie_);if(in_<=0.)continue;
  float dens=smoothstep(0.,.16,in_),tau=max(0.,massAt(q+to,-1.,none_)),under_=max(0.,lie_);
  // Slate in the folds, a dull edge where it thins, and the low sun raking it.
  float open_=exp(-under_*1.5),thin=exp(-in_*2.6);
  vec3 col=ambient()*(.030+.115*open_+.17*thin)+solar()*(.010+.24*exp(-tau*2.1))*(.30+.70*open_)+vec3(.0016,.0015,.0022);
  col*=mix(1.,.40,day);
  float r=length(q.xz)/1250.,core_=exp(-r*r*6.)*exp(-in_*.55)*(1.-open_*.55);
  col+=vec3(.190,.0085,.0070)*core_*(.8+.2*sin(time*.5+q.x*.003))*mix(1.,.80,day);
  float near_=length(q.xz-hit*.6)/700.;col+=vec3(.90,.21,.18)*flash*exp(-near_*near_*1.3)*(.08+.9*exp(-tau*.8)*thin+.5*thin);
  float al=1.-exp(-dens*dt*.0125);if(depth_<=0.)depth_=t;sum+=through*al*col;through*=1.-al;if(through<.012)break;
 }
 float op=(1.-through);vec3 cl=sum/max(op,.001);cl=mix(horizon(d)*.55,cl,exp(-max(depth_,t0)*.000060));
 return mix(sky,cl,op*smoothstep(.004,.045,d.y)*stormEye.w);
}
void main(){later=uvec4(0u);
 vec2 v=uv*2.-1.;vec3 d=normalize(front+lens*(side*v.x*aspect+up*v.y));
 if(below(d)){color=vec4(murkGlow(d),1.);return;}
 if(earthBehind(d))return;
 float t=daylight(),h=max(.0,d.y);
 float ds=dot(sun,d),s=sat(ds),m=sat(-ds);
 vec3 top=mix(vec3(.003,.009,.03),mix(vec3(.023,.111,.274),vec3(.154,.199,.269),clouds),t);
 vec3 sky=mix(horizon(d),top,1.-exp(-h*4.05));
 vec3 glow=solar()*(.21*pow(s,6.)+.58*pow(s,120.)+2.5*pow(s,1350.)+8.*smoothstep(.99991,.99995,s));
 sky+=glow;
 if(t<.94&&d.y>0.){
   vec2 st=vec2(atan(d.z,d.x)+clockH*.14,asin(d.y))*395.;
   vec2 cell=floor(st);float j=rnd(cell);
   vec2 delta=fract(st)-.5;
   float stars=step(.993,j)*exp(-dot(delta,delta)*16.)*(.1+1.9*pow(rnd(cell+22.),5.));
   sky+=vec3(.81,.901,1.)*(1.-t)*(stars*smoothstep(0.,.2,d.y)+.091*pow(m,225.)+ .26*pow(m,2300.));
   vec3 a=normalize(cross(-sun,vec3(0,1,0)));
   vec2 moon=vec2(dot(d,a),dot(d,cross(a,-sun)))*46.;
   if(m>.99&&length(moon)<1.)sky=mix(sky,vec3(1.,.96,.843)*(1.3+textureLod(grain,moon*.31,0.).g*.85+moon.x*.79),smoothr(1.,.94,length(moon)));
 }
 if(d.y>0.){
  float ht=pass>.5?other.w:eye.y;
  vec2 ray=d.xz/(h+.032);
  // Clouds are humps on one flat base. The field that shades the ground sets
  // how high each column grows; the ray gathers light on its way through.
  float distant=1.-exp(-h*(6.+clouds*6.)),opacity=0.;vec3 cl=vec3(0.);
  if(h>.012){
   const float base=1470.;float tall=mix(640.,330.,clouds*clouds),edge=.690-clouds*.268;
   float t0=max(0.,(base-ht)/h),t1=(base+tall-ht)/h;t1=min(t1,t0+5200.);
   int n=pass>.5?3:5;float dt=(t1-t0)/float(n);
   float j=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
   float through=1.;vec3 L=lightVec();vec2 lean_=L.xz/max(L.y,.16);
   // Forward scattering lights the rims, back scattering the far side.
   float ph=.50+.62*pow(sat(dot(d,L)*.5+.5),6.)+2.2*pow(sat(dot(d,L)),40.);
   vec3 sunIn=solar()*1.12,skyIn=ambient()*.80,under=ambient()*.46+solar()*.045;
   for(int i=0;i<n;i++){
    float t=t0+(float(i)+j)*dt;vec3 q=vec3(eye.x,ht,eye.z)+d*t;float y=(q.y-base)/tall;
    vec2 u=cloudUV(q.xz);float f=cloudField(u),hump=(f-edge)*(7.2-3.*clouds);
    if(hump<-.55)continue;
    vec2 drift=vec2(time*7.9,time*1.85);
    // Billows bulge upward and outward; the base frays into wisps.
    // Two upright slices through the noise, one along each axis, make lumps
    // that are as varied from bottom to top as they are from side to side.
    // Filter the smallest eddies to the angular footprint at the horizon.
    // Rotate the section planes off the world grid.
    float mip_=clamp(log2(max(1.,t*lens*pixelY*1.22)),0.,4.);
    vec2 w=mat2(.8944,.4472,-.4472,.8944)*(q.xz+drift);vec4 a=.5*(textureLod(grain,vec2(w.x+.37*w.y,q.y*1.25)/1210.,mip_*.45)+textureLod(grain,vec2(w.y-.31*w.x,q.y*1.25+400.)/1370.,mip_*.45));
    vec4 b=.5*(textureLod(grain,vec2(w.x+.5*w.y,q.y*1.1-time*2.)/357.,mip_)+textureLod(grain,vec2(w.y-.6*w.x,q.y*1.1+90.-time*2.)/311.,mip_));
    float curl=(a.r-.6)*2.1+(.4-a.g)*1.1+((b.r-.6)*1.05+(.4-b.g)*.85)*mix(.8,1.2,sat(y));
    float body=hump+curl*.62-max(y,0.)*1.02;
    float dens=smoothstep(-.026*mip_,.20+.028*mip_,body)*smoothstep(-.02,.09+.10*b.g,y);
    if(dens<.004)continue;
    // How much cloud stands between this point and the sun.
    float g1=(cloudField(u+lean_*tall*.34/11020.)-edge)*(7.2-3.*clouds)-(y+.34),g2=(cloudField(u+lean_*tall*.8/11020.)-edge)*(7.2-3.*clouds)-(y+.8);
    float tau=max(0.,g1+curl*.5)*1.9+max(0.,g2)*1.3+max(0.,body)*1.15;
    float direct=.78*exp(-tau*1.5)+.22*exp(-tau*.36); // light that bounced inside still arrives
    vec3 c=sunIn*direct*ph+mix(under,skyIn*1.08,sat(y*.9+.18))*(.62+.38*exp(-max(0.,body)*1.1));
    c*=1.-.24*rain;
    float al=1.-exp(-dens*dt*mix(.0125,.019,clouds));
    cl+=through*al*c;through*=1.-al;if(through<.02)break;
   }
   opacity=1.-through;cl/=max(opacity,.001);
   cl=mix(horizon(d),cl,exp(-t0*(.000028+.00003*clouds)));
   opacity*=distant;
  }
  // Fine high-altitude streaks drift independently of the cumulus.
  vec2 streak=vec2(.46*ray.x-.18*ray.y,.385*ray.x+.76*ray.y);
  float veil=smoothstep(.56,.83,textureLod(grain,streak*.21+time*.00042,0.).r)*.23*distant;
  sky=mix(sky,ambient()+solar()*.55,veil);
  sky=mix(sky,cl,opacity);
  sky+=solar()*pow(s,36.)*.16*(1.-opacity);
 }
 // Distant showers trail from the cloud to the horizon.
 float wetSky=max(rain,.8*smoothstep(.55,.85,clouds));
 if(wetSky>.02&&d.y>0.&&d.y<.3){
  float a=atan(d.x,-d.z),lean_=d.y*.35;
  float s=textureLod(grain,vec2((a+lean_)*.55+time*.0004,.31+time*.00007),0.).r*.7+textureLod(grain,vec2((a+lean_)*3.1,.7+d.y*.05),1.).r*.3;
  sky=mix(sky,horizon(d)*.80,smoothstep(.60,.74,s)*smoothr(.26,.02,d.y)*wetSky*.62);
 }
 if(stormEye.w>.001&&d.y>.006&&stormEye.y>eye.y)sky=stormOver(sky,d);
 float murky=foggy*(.30+.62*smoothr(.38,.0,d.y));
 sky=mix(sky,horizon(d),murky);if(drawn>.5){float l=dot(sky,vec3(.2126,.7152,.0722));sky=mix(steps_(max(mix(vec3(l),sky,1.45),0.),2.3),sky,smoothstep(3.,9.,l));}
 color=vec4(sky,1.);
}
