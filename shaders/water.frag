in vec2 uv;out vec4 color;
uniform sampler2D rawTex;uniform usampler2D noteTex;uniform vec4 wake[9],rockAt,fallHit[2],fallLip[2];uniform float spate;
// Directional bands with independent periods and deep-water phase speeds.
// Each height field and its slopes travel together, anchored in the world,
// and are filtered to the pixel footprint. xy slope, z height, w curvature.
vec4 band(vec2 q,float span,float heading,float speed,float fp){
 vec2 p=turn(q,-heading);
 vec4 w=textureLod(waves,(p-vec2(time*speed,0.))/span,max(0.,log2(180.*fp/span)));
 return vec4(turn(w.rg,heading),w.b*(span/37.699),w.a);
}
float gale(){return .44+.94*wind;}
vec4 swell(vec2 q,float fp,bool fresh){
 if(fresh)return .012*band(q,38.7,.41,2.98,fp)+.009*band(q,16.2,1.11,2.08,fp);
 return .046*band(q,171.,-1.28,6.52,fp)+.033*band(q,89.3,-.57,4.53,fp)+.027*band(q,49.7,1.11,3.55,fp);
}
float fresnel(float c,float k){ // unpolarized, k = (n2/n1)^2 - 1
 float g2=k+c*c;if(g2<=0.)return 1.;float g=sqrt(g2);
 return .5*sq((g-c)/(g+c))*(1.+sq((c*(g+c)-1.)/(c*(g-c)+1.)));
}
// One breaker, seen in a frame that travels with its crest. X: metres ahead
// of the crest. t: seconds since the crest began to break, negative before.
// A crest steepens, spills white water down its face and carries on as a
// rough bore.
struct Surf{float eta,m,X,c,t,top,hb,reach,since,roll;};
Surf surf(vec2 q,vec4 S){
 Surf r=Surf(0.,0.,99.,1.,-9.,0.,0.,-9.,9.,0.);
 float h=S.y;if(h>8.||h<-2.6)return r;
 float s=surfClock(time+S.x);r.m=floor(s+.5);float x=s-r.m;
 float A=surfAmp(q,r.m);
 r.c=sqrt(9.8*clamp(h+.35*A,.12,6.));r.X=-x*surfPeriod*r.c;
 // No crest is a ruler. It wanders, and rises and dips along its length.
 float near_=smoothr(7.,1.5,h),sway=textureLod(grain,q/19.+vec2(r.m*.31,r.m*.17),1.).r-.6,dip=textureLod(grain,q/8.7+vec2(r.m*.53,r.m*.29),1.).r-.6;
 r.X+=near_*(2.6*sway+.8*dip);A*=1.+.55*dip*near_;
 float hc=max(h+bank*clamp(r.X,-9.,9.),0.),shal=smoothr(4.,.8,hc);
 float Hs=A*clamp(pow(max(hc,.3)/5.,-.25),.8,1.5)*smoothr(8.,4.,hc),Hb=.78*hc+.05;
 r.top=Hs*Hb/pow(Hs*Hs*Hs*Hs+Hb*Hb*Hb*Hb,.25);
 // Sections break in turn, so the crash runs along the beach.
 float along=textureLod(grain,q/43.+vec2(r.m*.137,r.m*.291),1.).r-.6;
 r.hb=breakDepth(A);r.t=brokenFor(r.hb,hc)+3.2*along+1.1*sway;
 float steep=smoothstep(-2.2,.1,r.t)*shal;
 float ahead=mix(.15*surfPeriod*r.c,mix(1.5,.62,steep)*r.top+.12,shal),behind=mix(.17*surfPeriod*r.c,3.1*r.top+.5,shal);
 float u=r.X/(r.X>0.?ahead:behind);
 r.eta=r.top*(exp(-1.7*(sqrt(u*u+.06)-.245))-.13)*smoothstep(.5,.3,abs(x));
 // White water spills from the crest and tumbles down the face. It sits on
 // the wave as a rough roller that thickens as it goes.
 r.roll=mix(.12,1.9,smoothstep(-.05,1.25,r.t))*smoothstep(-.12,.12,r.t);
 float cap=smoothstep(-.12,.7,r.t)*smoothstep(r.roll+.35,r.roll-.5,r.X/max(r.top,.15))*exp(-sq(min(r.X,0.)/(1.6*r.top+.2)));
 if(cap>.02){
  // Measured from the crest, so the lumps roll in with it. Moving them by the
  // clock would shear them a little more with every minute of play, because
  // the speed differs from one depth to the next.
  vec2 k=q+S.zw*.7*r.X;
  r.eta+=cap*r.top*(.13+.95*(textureLod(grain,k/4.3,4.).r-.6)+.42*(textureLod(grain,k/1.7+.3,3.5).r-.6));
 }
 if(h<.9){
  // The spent wave climbs the sand as a thin sheet and drains back.
  float m=floor(s),t=(s-m)*surfPeriod,a=runup(m==r.m?A:surfAmp(q,m),t)*lobes(q,m),b=runup(surfAmp(q,m-1.),t+surfPeriod)*lobes(q,m-1.);
  r.reach=max(a,b);r.since=a>b?t:t+surfPeriod;
  float over=r.reach+h,sheet=-h+(over>0.?.15*(1.-exp(-2.6*over)):.3*over);
  float k=.11,j=clamp(.5+.5*(sheet-r.eta)/k,0.,1.);
  r.eta=mix(r.eta,mix(r.eta,sheet,j)+k*j*(1.-j),smoothr(.9,.35,h));
 }
 return r;
}
// Foam afloat: x web, y broad patches, z middling ones, w flecks. The place
// bends the web and sets its size, so no two stretches of water match.
vec4 raft(vec2 q,float lod,float fp){
 vec4 far=textureLod(grain,q/37.,4.),mid=textureLod(grain,turn(q,.8)/13.3,5.);
 vec2 k=q+2.6*(far.rg-vec2(.6,.4))+.9*(mid.rb-vec2(.6,.5));
 float big=smoothstep(.36,.58,mid.g*.6+far.b*.4);
 float a=textureLod(foamMap,k/7.9+vec2(time*.003,0.),max(0.,lod-.6)).r,b=textureLod(foamMap,turn(k,2.3)/3.7,lod+.5).r,c=textureLod(foamMap,turn(k,1.2)/1.7-vec2(0.,time*.009),lod+1.6).r;
 return vec4(mix(.30*a+.42*b,.62*a+.10*b,big)+.28*c,textureLod(foamMap,turn(k,.5)/29.,max(0.,lod-2.4)).b,textureLod(foamMap,turn(k,2.1)/9.7,max(0.,lod-.9)).b,textureLod(grain,k/2.9,max(0.,log2(fp*176.))).r);
}
// The heaped surface of water that has just broken: rounded tops with sharp,
// dark creases between them, at four sizes.
float billow(vec2 q,float lod){
 float s=0.,k=.46,f=.42;vec2 p=q;
 for(int i=0;i<4;i++){float n=textureLod(grain,p*f,max(1.,lod+log2(f))).r;s+=k*(1.-abs(clamp((n-.6)*3.4,-1.,1.)));p=turn(p,1.1)+3.7;f*=2.35;k*=.58;}
 return s;
}
float overWater(float y,vec2 q,Surf w){return y-w.eta;}
// How far the ray is above the surface at p. The long swell changes little
// across one march, so it arrives as a number.
float above(vec3 p,float roll,float fade,out float bed,out float X){
 float y=p.y-level;vec4 S=shoreAt(p.xz);bed=y+S.y;X=99.;
 if(S.y>8.)return y-roll;
 float swell_=roll*smoothstep(-.1,3.2,S.y);
 // Well above anything that can stand in this depth: no need to look closer.
 float lid=1.3*min(2.2*(.30+.98*wind),.78*max(S.y+1.2,0.)+.05)+.08;if(y-swell_>lid)return y-swell_-lid*.8;
 Surf w=surf(p.xz,S);w.eta*=fade;X=w.X/max(w.top,.2);
 float f=overWater(y-swell_,p.xz,w);
 // A trough never drains the shallows dry.
 return min(f,y+.72*S.y+1.5*smoothr(.45,.08,S.y));
}
float roll(vec2 q){return (.046*band(q,171.,-1.28,6.52,.1).z+.033*band(q,89.3,-.57,4.53,.1).z)*gale();}
vec2 rings(vec2 q){
 vec2 slope=vec2(0.);
 for(int i=0;i<9;i++){
  vec4 w=wake[i];float age=time-w.z;
  if(age<0.||age>2.42||w.w<.001)continue;
  vec2 a=q-w.xy;float r=length(a),phase=r-(.14+age*1.36);
  float atten=exp(-abs(phase)*6.3)*smoothstep(.0,.128,age)*smoothr(2.42,.17,age);
  slope+=a/max(.06,r)*sin(phase*32.)*(.039*w.w*atten);
 }
 return slope;
}
vec3 overhead(vec3 R){
 vec3 top=mix(vec3(.003,.009,.03),mix(vec3(.023,.111,.274),vec3(.154,.199,.269),clouds),daylight());
 vec3 s=mix(horizon(R),top,1.-exp(-max(R.y,0.)*4.05));
 // Under a closed deck the whole vault is bright cloud.
 return mix(s,(ambient()*.98+solar()*.35)*.92,clouds*clouds*.85*(1.-exp(-max(R.y,0.)*7.)));
}
// Looking up through the surface. Inside Snell's window the whole sky is
// squeezed into a bright disk; outside it the surface mirrors the deep.
void beneath(vec3 r,vec3 d,bool fresh){
 if(r.y<=.0005)discard;
 float z=(level-eye.y)/r.y;if(z<=0.||z>700.)discard;
 vec2 q=eye.xz+r.xz*z;float dist=z*length(r),fp=2.*lens*pixelY*z/max(.02,d.y);
 for(int i=0;i<2;i++){z=max(.02,(level+swell(q,fp,fresh).z*gale()-eye.y)/r.y);q=eye.xz+r.xz*z;}
 if(level-h0(q)<-.1)discard;
 dist=z*length(r);
 vec2 g=swell(q,fp,fresh).xy*gale()+(band(q,17.1,.74,2.17,fp).xy*.075+band(q,7.39,.236,1.37,fp).xy*.075+band(q,2.97,1.32,.85,fp).xy*.06)*(fresh?.45+.5*wind:.75+.5*wind);
 if(dist<6.)g+=rings(q)+.21*rainRings(q,dist);
 vec3 N=normalize(vec3(-g.x,1.,-g.y));
 float c=sat(dot(d,N)),F=fresnel(c,-.4374);
 vec3 up_=refract(d,-N,1.333),K=murkK(),above=vec3(0.);
 if(F<.999){
  vec2 tc=.5+vec2(dot(up_,side)/aspect,dot(up_,up))/(2.5*max(.05,dot(up_,front)));
  vec2 e=min(tc,1.-tc);
  above=overhead(up_)+ambient()*.25*clouds;
  above=mix(above,textureLod(mirrorTex,clamp(tc,.001,.999),.6).rgb,smoothstep(0.,.12,min(e.x,e.y))*step(.1,dot(up_,front)));
  above+=solar()*(18.*pow(sat(dot(up_,sun)),900.)+.8*pow(sat(dot(up_,sun)),24.))*skyShade(vec3(q.x,level,q.y));
 }
 vec3 R=reflect(d,-N);float deep=max(.05,level-h0(q)),path=deep/max(.06,-R.y);
 vec3 bed=picLod(shingle,(q+R.xz*path)*.37,max(0.,log2(path*4.))).rgb;bed*=bed*.5*(ambient()+solar()*(.3+.7*caustic(q+R.xz*path,1.)));
 vec3 T=exp(-K*(path+deep*.8));
 vec3 mirrored=bed*T+murkGlow(R)*(1.-exp(-(K+.03)*path));
 vec3 Tv=exp(-(K+.028)*dist);
 color=vec4(mix(above,mirrored,F)*Tv+murkGlow(d)*(1.-Tv),1.);
 gl_FragDepth=clamp(.5*(1.000015-.150001/max(.075,z))+.5,0.,1.);
}
void main(){
 vec2 v=uv*2.-1.;vec3 r=front+lens*(side*v.x*aspect+up*v.y),d=normalize(r);
 bool fresh=level>1.;
 if(dive.w>.5&&below(d)){if(abs(dive.x-level)>3.)discard;beneath(r,d,fresh);return;}
 float e=eye.y-level,z;vec2 q;bool traced=false;
 float roof=fresh?.05:.42+1.25*wind;
 if(e<=0.&&dive.w<.5||r.y>=-.000005&&(e>roof||fresh))discard;
 float near=e>roof?(roof-e)/r.y:.075;
 if(!fresh&&near<150.){
  // March the ray through the band of water between trough and crest, so
  // breakers stand up, hide what is behind them and curl.
  // A ray that climbs leaves the band of waves for good.
  float far=r.y<-.00001?min((-.42-.85*wind-e)/r.y,420.):min(90.,max(0.,roof-e)/max(r.y,.00001)),a=near,b=near;
  far=max(far,near+.01);
  vec2 A=eye.xz+r.xz*near,B=eye.xz+r.xz*far;
  vec3 h=vec3(shoreAt(A).y,shoreAt(mix(A,B,.4)).y,shoreAt(B).y);
  if(min(h.x,min(h.y,h.z))<8.){
   if(max(h.x,max(h.y,h.z))<-2.6)discard;
   // A swimmer looks along the water from inside that band, which takes
   // more and evenly spread steps.
   bool within=far>near*8.;float n=within?18.:11.,fa=1.,f,bed,m,Xa=99.,Xb,ra=roll(A),rb=roll(B),k=1./(far-near),show=smoothr(150.,105.,near);
   #define at(t) above(eye+r*(t),mix(ra,rb,((t)-near)*k),show,bed,Xb)
   float dither=fract(52.9829189*fract(dot(gl_FragCoord.xy+5.588238*frameId,vec2(.06711056,.00583715))));
   for(float i=.02+.96*dither;i<=n+.5;i++){
    float t=min(1.,i/(n-.5));b=within?near+(far-near)*pow(t,1.8):near*pow(far/near,t);
    f=at(b);
    // Near a crest take two finer steps, or its thin top breaks into dots.
    if((Xa>-1.6&&Xa<2.||Xb>-1.6&&Xb<2.||Xa*Xb<0.&&min(abs(Xa),abs(Xb))<8.)&&b-a>.14){
     float a0=a,b0=b,keep=f,Xk=Xb,parts=min(within?4.:5.,ceil((b0-a0)/.14));
     for(float s=1.;s<parts;s++){b=mix(a0,b0,s/parts);f=at(b);if(f<0.)break;a=b;}
     if(f<0.){traced=true;break;}
     b=b0;f=keep;Xb=Xk;
    }
    if(f<0.){traced=true;break;}
    if(bed<-.3)discard; // the ray has already met the beach
    fa=f;a=b;Xa=Xb;
   }
   if(!traced)discard;
   for(int i=0;i<6;i++){m=.5*(a+b);if(at(m)<0.)b=m;else a=m;}
   z=b;q=eye.xz+r.xz*z;
  }
 }
 if(!traced){
  if(r.y>=-.000005)discard;
  z=-e/r.y;if(z<.075||z>9800.)discard;
  q=eye.xz+r.xz*z;
  if(fresh&&wetLevel(q)<1.)discard;
  float still=level-h0(q);if(still<(fresh?-.17:-1.3))discard;
  float s=gale()*(1.-smoothstep(68.,187.,z))*smoothstep(.024,.15,-d.y)*smoothstep(-.1,fresh?.25:3.2,still);
  if(s>.001){
   float z0=z,limit=min(.79,.46*e);
   for(int i=0;i<2;i++){z=mix(z,z0+clamp(swell(q,z*.004,fresh).z*s,-limit,limit)/r.y,.84);q=eye.xz+r.xz*z;}
  }
 }
 vec3 p=eye+r*z;
 float dist=distance(p,eye),fp=2.*lens*pixelY*z/max(.015,-d.y),dep=p.y-ground(q);
 if(dep<-.012)discard;
 vec4 S=fresh?vec4(0.,level-h0(q),0.,0.):shoreSmooth(q);
 Surf w=Surf(0.,0.,99.,1.,-9.,0.,0.,-9.,9.,0.);vec2 sg=vec2(0.);vec3 Ns=vec3(0.,1.,0.);
 bool surfy=!fresh&&S.y<8.&&S.y>-2.6&&dist<500.;float y=p.y-level,lip=0.;
 if(surfy){
  // The normal of the whole folded surface, lip and hollow included.
  w=surf(q,S);float h=max(.05,.6*fp),base=roll(q)*smoothstep(-.1,3.2,S.y),yy=y-base;
  float f0=overWater(yy,q,w);
  // The chart is smooth: far off, its slope at this point serves the neighbours.
  vec4 Sx,Sz;if(dist<60.){Sx=shoreSmooth(q+vec2(h,0.));Sz=shoreSmooth(q+vec2(0.,h));}else{Sx=shoreAt(q+vec2(h,0.))-shoreAt(q)+S;Sz=shoreAt(q+vec2(0.,h))-shoreAt(q)+S;}
  float fx=overWater(yy,q+vec2(h,0.),surf(q+vec2(h,0.),Sx))-f0;
  float fz=overWater(yy,q+vec2(0.,h),surf(q+vec2(0.,h),Sz))-f0;
  float fy=overWater(yy+h,q,w)-f0;
  Ns=normalize(vec3(fx,abs(fy)<.02*h&&abs(fx)+abs(fz)<.02*h?h:fy,fz));
  sg=-Ns.xz/max(Ns.y,.45);sg*=min(1.,1.9/max(length(sg),.001));
 }
 // Wind arrives in cat's-paws. Darker ruffled patches cross calmer water.
 vec2 drift=vec2(.86,.51)*time*(.61+wind*1.5);
 float g0=textureLod(grain,turn(q-drift,.63)/597.,max(0.,log2(fp))).r;
 float g1=textureLod(grain,turn(q-drift*1.15,-.31)/153.,max(0.,log2(3.4*fp))).g;
 float gust=smoothstep(.36,.76,.69*g0+.34*g1);
 float shoal=smoothstep(.0,fresh?.7:2.2,S.y);
 // The lee of the shallow margin is sheltered. Long wind streaks move
 // through deeper water while the reflection stays readable by the bank.
 if(fresh)gust=smoothstep(.27,.82,gust)*(.52+.48*shoal);
 float force=(fresh?.074+.66*wind*wind:.46+.86*wind)*mix(.42,1.,shoal);
 float ruffle=force*(.24+1.09*gust)*(1.+1.3*sat(length(sg)));
 vec4 W=swell(q,fp,fresh)*gale()*smoothstep(-.1,fresh?.25:3.2,S.y);
 vec4 chop=band(q,17.1,.74,2.17,fp)*.064+band(q,7.39,.236,1.37,fp)*.057;
 if(fp<.46)chop+=band(q,2.97,1.32,.85,fp)*.047;
 if(fp<.1)chop+=band(q,.831,-.51,.44,fp)*.043;
 vec2 ring=rainRings(q,dist);
 vec2 g=(W.xy*(fresh?.53+.45*gust:.99)+chop.xy*ruffle+.21*ring)*smoothstep(-.02,.14,dep)+sg;
 // Boulders throw small arcs of ripples and wear a collar of foam.
 float rock=0.;
 if(dist<90.){
  vec2 rc=(q-rockAt.xy)*rockAt.z;
  if(all(greaterThan(rc,vec2(.01)))&&all(lessThan(rc,vec2(.99)))){
   rock=textureLod(rockMap,rc,0.).r;
   if(rock>.01&&rock<.995){
    float s=1./512.;vec2 out_=vec2(textureLod(rockMap,rc-vec2(s,0),0.).r-textureLod(rockMap,rc+vec2(s,0),0.).r,textureLod(rockMap,rc-vec2(0,s),0.).r-textureLod(rockMap,rc+vec2(0,s),0.).r);
    float far=(1.-rock)*1.6;
    g+=normalize(out_+1e-5)*(sin(far*17.-time*4.1)*.09*exp(-far*2.6)*(fresh?.25+.5*wind:1.)-.16*exp(-far*13.)*step(.02,1.-rock));
   }
  }
 }
 if(dist<13.)g+=rings(q)*smoothstep(.01,.2,dep)*smoothr(13.,9.,dist);
 // Below the falls the lake heaves outward, in rings that never close.
 float pound=0.,plunge=99.;
 if(fresh&&dist<420.){vec2 fd=q-fallHit[0].xz;
  if(dot(fd,fd)<900.){vec2 ax=normalize(fallHit[0].xz-fallLip[0].xz+1e-4);ax=vec2(-ax.y,ax.x);float along=dot(fd,ax);fd-=ax*clamp(along,-fallHit[0].w*.75,fallHit[0].w*.75);
   float n0=textureLod(grain,q/9.+vec2(0.,time*.017),0.).r-.6,n1=textureLod(grain,q/2.7-time*.06,0.).g-.4;plunge=length(fd)+2.4*n0+.7*n1;
   pound=smoothstep(2.4,.5,plunge);float ph=plunge*2.9-time*5.6;
   g+=normalize(fd+1e-3)*(sin(ph)*.6+.45*sin(ph*1.71+n1*7.)+.3*sin(ph*2.9+n0*13.))*.30*exp(-max(plunge,0.)*.15)*smoothstep(.4,2.2,plunge)*(.35+1.5*(n1+.4))*spate*smoothr(.3,.05,fp);}}
 vec3 N=normalize(Ns/max(abs(Ns.y),.25)-vec3(g.x-sg.x,0.,g.y-sg.y));
 if(dot(N,d)>-.02)N=normalize(N-d*(dot(N,d)+.03));
 float rough=.00026+.0013*ruffle+.006*sq(ruffle)*smoothstep(.01,.49,fp)+.0038*rain;
 // Where single waves are smaller than a pixel, the eye still sees their
 // tilted faces: the sea shows higher, bluer sky and less of a mirror.
 float unseen=fresh?0.:smoothstep(.04,1.3,fp),tilt=unseen*(.10+.13*wind);
 float cosV=sqrt(sq(sat(dot(-d,N)))+sq(tilt*.9)),F=fresnel(min(cosV,1.),.777);
 vec3 R=reflect(d,N);R.y=max(R.y,.002);R=normalize(vec3(R.x,sqrt(R.y*R.y+sq(tilt*2.1)),R.z));
 vec3 env=overhead(R);
 if(abs(other.w-level)<.1&&rockAt.w>.001){
  // Project the reflected direction into the overscanned mirror camera.
  vec3 ref=normalize(mix(d,R*vec3(1,-1,1),smoothstep(0.,.95,dep)*.79/(1.+.004*dist)));
  float denom=max(.08,dot(seenFront,ref));
  vec2 tc=.5+vec2(dot(ref,seenSide)/aspect,dot(ref,seenUp))/(2.28*seenLens*denom);
  float blur=log2(1.+2.3*rain+ruffle*(.55+5.*smoothstep(.035,.62,fp))+smoothstep(.13,2.4,fp)*(fresh?.74:1.9));
  // Ripples throw neighbouring pixels far apart in the mirror. Filter by
  // that spread, or the picture breaks into grains.
  vec2 spread=fwidth(tc)*vec2(textureSize(mirrorTex,0));
  blur=max(blur,min(4.5,log2(max(1.,max(spread.x,spread.y)))));
  // Ripples smear a reflection towards the viewer far more than sideways.
  float smear=(.010+.05*ruffle)*smoothstep(.02,.45,-d.y)+.004;
  // At low wind the near bank stays legible in the lake. Keep the
  // gradient floor above for steep waves and the smaller mirror buffer.
  if(fresh){
   float calm_=(1.-smoothstep(.27,.81,wind))*(1.-smoothstep(.04,.52,rain));
   smear*=mix(1.,.38,calm_)*(.66+.34*gust);
   blur+=mix(.55,.20,calm_)+.87*smoothstep(.10,.55,-d.y);
  }else blur+=.35;
  vec3 mirror=.40*textureLod(mirrorTex,clamp(tc,.001,.999),blur).rgb
             +.30*textureLod(mirrorTex,clamp(tc+vec2(0.,smear),.001,.999),blur+.3).rgb
             +.30*textureLod(mirrorTex,clamp(tc-vec2(0.,smear*1.3),.001,.999),blur+.3).rgb;
  vec2 border=min(tc,1.-tc);
  // A steep face looks over the horizon into open sky.
  env=mix(env,mix(ambient()*1.05+solar()*.30,env,.45),unseen*clouds*.9);
  env=mix(env,mirror,smoothstep(.0,.06,min(border.x,border.y))*rockAt.w*smoothr(1.25,.45,length(sg))*(1.-.80*unseen));
 }
 vec3 keyDir=lightVec();
 float sunShade=skyShade(p);
 if(keyDir.y>-.05&&keyDir.y<.58)sunShade*=landShadow(vec3(q.x,level+.22,q.y));
 vec3 lamp=keyLight()*sunShade,tl=vec3(0.),torch=torchAt.w>.003&&dist<lampLimit+.2?torchOn(p,tl):vec3(0.);
 // Breaking waves lift sand. The shallows turn olive before they turn blue.
 float silt=surfy?smoothr(3.2,.3,S.y)*.7:0.;
 vec3 absorb=fresh?mix(vec3(.31,.109,.095),vec3(.50,.167,.134),smoothstep(.18,2.2,dep)):mix(vec3(.44,.13,.098),vec3(.46,.26,.36),silt);
 vec3 deep=fresh?mix(vec3(.012,.066,.058),vec3(.005,.035,.046),smoothstep(.45,5.,dep)):mix(vec3(.0042,.030,.043),vec3(.030,.052,.043),silt);
 vec3 body=deep*(ambient()*1.08+lamp*(.28+.41*sat(dot(N,keyDir))));
 // One history drives everything white. Where a crest broke, the water is
 // first a boiling mass, then milky with sinking bubbles under a torn
 // sheet of foam, then clear again below the last lace.
 float cover=0.,churn=0.,milk=0.;vec2 fq=q,fq2=q,tq=q;float twin=0.;
 if(surfy){
  float s=surfClock(time+S.x),m0=floor(s),tc=(s-m0)*surfPeriod,shal=smoothr(3.4,.6,S.y);
  float A0=surfAmp(q,m0),hb0=breakDepth(A0),along0=textureLod(grain,q/43.+vec2(m0*.137,m0*.291),1.).r-.6;
  float torn=1.1*(textureLod(grain,q/6.3+vec2(m0*.41,0.),1.).r-.6)+.7*(textureLod(grain,q/2.1-vec2(0.,m0*.37),1.).r-.6);
  float broke=smoothstep(.05,.75,brokenFor(hb0,S.y)+3.2*along0+torn);
  float hb1=breakDepth(surfAmp(q,m0-1.)),broke1=smoothstep(.1,.75,brokenFor(hb1,S.y));
  // The approaching crest: spray-white where the lip lands, then a bore.
  // Its lower edge is ragged: tongues of foam run ahead down the face.
  // A wave face stands up. Wrap everything white over the folded surface, by
  // the distance along it, or one speck of foam runs down the whole face.
  float wrap_=(smoothstep(-.35,.35,w.X/max(w.top,.2))*2.-1.)*max(w.top-w.eta,0.)*exp(-sq(w.X/(3.*w.top+1.)));
  vec2 ride=S.zw*wrap_*1.7,crest=q-S.zw*clamp(w.X,-9.,9.);float xr=w.X/max(w.top,.18);
  tq=q+ride+S.zw*.7*clamp(w.X,-9.,9.);
  float tongue=.95*(textureLod(grain,crest/4.7+w.m*.37,1.).r-.6)+.75*(textureLod(grain,crest/1.31+w.m*.61,1.).r-.6)+.5*(textureLod(grain,tq/.9,1.).r-.6);
  float front_=smoothstep(w.roll+.10+tongue,w.roll-.32+tongue,xr)*step(0.,w.X)*smoothstep(.02,.80,w.t+.55*tongue);
  // The crown and the back of the crest belong to the same tumbling mass.
  float torn2=textureLod(grain,tq/2.3+w.m*.23,1.).r;
  float tip=step(w.X,0.)*smoothstep(.12,1.35,w.t+.5*tongue)*exp(-sq(w.X/(1.7*w.top+.4)))*smoothstep(.36,.66,torn2+.22*sat(w.t-.4));front_=max(front_,tip);
  // Before it breaks the face is glass, drawn with fine threads of old foam
  // that the lift stretches towards the lip, and only the lip itself frays.
  float rise_=smoothstep(-1.6,-.1,w.t)*(1.-smoothstep(.2,1.1,w.t))*smoothstep(-.35,.10,xr)*smoothstep(1.9,.5,xr);
  float thread=textureLod(grain,crest/1.9+tq*.12+w.m*.7,1.).r*.62+textureLod(grain,crest/5.1-w.m*.3,1.).g*.38;
  float lace=rise_*smoothstep(.55,.72,thread)*.44+smoothstep(.16,-.06,abs(xr))*smoothstep(-.5,.15,w.t)*smoothstep(.50,.66,torn2)*.75*(1.-smoothstep(.5,1.4,w.t));
  churn=max(front_,step(w.X,0.)*broke*exp(-tc*.95));
  float sheet=broke*(.90*exp(-tc*.42)+.34*exp(-tc*.10)),old=broke1*.46*exp(-tc*.16);
  cover=max(max(max(front_,tip),max(sheet,old)),lace)*smoothr(5.,1.7,S.y);
  // Old foam is drawn up the face of the next wave in streaks.
  float climb=smoothstep(2.6,.4,w.X/max(w.top,.2))*step(0.,w.X)*(1.-front_);
  cover=max(cover,climb*old*1.25);
  milk=max(front_*.9,max(broke*exp(-tc*.33)*.95,broke1*.34*exp(-tc*.2)))*smoothr(4.2,1.,S.y);
  // Foam rides the water: thrown shoreward by the bore, dragged back by the
  // undertow. The drift depends on time alone across a patch, so the web
  // moves as one and never stretches into bars.
  float carry=.40*w.c*(1.-exp(-tc/.7))-.92*(1.-exp(-max(tc-1.3,0.)/2.2))*shal;
  fq=q+ride-S.zw*carry+.12*(chop.xy+W.xy);
  if(S.y<.9){
   float over=w.reach+S.y,rise=smoothstep(2.4,1.1,w.since);
   twin=smoothstep(.75,.2,S.y);
   // Phase of the sheet, read at the waterline itself and so the same across
   // its whole width,
   // so the foam slides as one piece and is never combed into bars.
   float s0=surfClock(time+shoreAt(q+S.zw*clamp((S.y-.12)/bank,-12.,12.)).x),t0=fract(s0)*surfPeriod;
   fq2=q-S.zw*runup((.30+.98*wind)*.8,t0)/bank*.45;
   float rim=exp(-max(over,0.)*15.),trail=exp(-max(over,0.)*2.1);
   float fizz=rim*(.42+.55*rise)+trail*(.20+.62*rise)*exp(-max(w.since-1.2,0.)*.42);
   cover=mix(cover,max(cover*exp(-max(w.since-1.6,0.)*.35),fizz),twin);
   milk=max(milk*(1.-.6*twin),twin*rise*.55*trail);
  }
 }
 if(rock>.01)cover=max(cover,(fresh?.12:.62)*smoothstep(.62,1.,rock)*(fresh?.6+.4*wind:.40+.8*smoothstep(1.6,.2,abs(w.X)/max(w.top,.3))));
 if(plunge<16.){
  float patch_=textureLod(foamMap,q/9.+vec2(time*.006,0.),1.).b;
  churn=max(churn,pound);cover=max(cover,max(pound*1.15,(smoothstep(11.,.8,plunge)*.75+.12*smoothstep(16.,9.,plunge))*smoothstep(.28,.62,patch_+.35*smoothstep(6.,1.,plunge)))*mix(.9,1.2,spate-.8));
  milk=max(milk,smoothstep(8.5,.6,plunge)*.9);
  fq=q+.16*vec2(sin(time*1.1+q.y*1.9),cos(time*.9+q.x*2.1));}
 // Whitecaps, only in a real wind.
 if(!fresh&&wind>.47&&dist<830.)cover=max(cover,smoothstep(.62,1.2,W.a*4.7+W.z*.81+g1*.57)*smoothstep(.47,.95,wind)*.5*smoothr(830.,151.,dist));
 float foam=0.,thick=0.;vec3 foamN=N;
 if(cover>.012){
  // Seen at a slant a pixel is long and narrow. Filter for its mean size.
  float slim=fp*sqrt(clamp(-dot(d,Ns),.06,1.)),lod=max(0.,log2(slim*512./5.2));
  vec4 fm=twin<1.?raft(fq,lod,slim):vec4(0.);if(twin>0.)fm=mix(fm,raft(fq2,lod,slim),twin);
  float web=fm.x,broad=fm.y,mid=fm.z,fleck=fm.w;vec2 aq=mix(fq,fq2,step(.5,twin));
  // Dense foam is a sheet with few holes. Only thin foam shows its web.
  float dens=sat(cover*(.10+.95*broad+.95*mid+.85*(fleck-.6)));dens=mix(dens,max(dens,.60+.55*fleck+.16*(broad-.5)),smoothstep(.55,.98,churn));
  float th=1.-dens*1.02,soft=mix(.13,.5,sat(lod*.24));
  foam=smoothstep(th-soft*.5,th+soft,web+.06)*smoothstep(0.,.10,dens);
  foam=mix(foam,dens*.8,sat((lod-3.2)*.5));
  thick=foam*(.28+.72*sat((web-th)*1.9+churn*.55));
  float fine=smoothr(.030,.006,fp);
  vec2 s=vec2(.012,0.),a1=aq/5.2,a2=turn(aq,1.2)/2.35;float here=textureLod(foamMap,a1,lod).r;
  vec2 slope=vec2(textureLod(foamMap,a1+s.xy,lod).r-here,textureLod(foamMap,a1+s.yx,lod).r-here);
  // Tumbling water is a heap of billows, large and small, that shade each
  // other. Flat old foam keeps only its bubbles.
  float L0=max(0.,log2(slim*512.)),l0=0.;vec2 heap=vec2(0.);
  if(churn>.02){l0=billow(tq,L0);float e=max(.035,slim*1.5);heap=vec2(billow(tq+vec2(e,0.),L0),billow(tq+vec2(0.,e),L0))-l0;heap*=.05/e;}
  foamN=normalize(N+vec3(-slope.x*1.8-heap.x*4.2*churn,0.,-slope.y*1.8-heap.y*4.2*churn));
  float bubbles=textureLod(foamMap,aq/1.1,max(0.,log2(fp*465.))).g;
  foam*=1.-.42*fine*smoothstep(.42,.95,bubbles)*(1.-.75*churn);
  thick*=mix(1.,smoothstep(.18,.78,l0),.80*churn); // hollows between the lumps
 }
 // The lit bed itself, bent by the surface. Light is lost along the way
 // down and back, red first.
 float bedDepth=max(0.,dep);
 if(bedDepth<9.){
  vec3 tn=normalize(mix(vec3(0,1,0),N,.55)),through=refract(d,tn,.75019);
  vec2 push=(g*vec2(-1.)*.5*min(bedDepth,1.3)+chop.xy*.25*min(bedDepth,1.));
  vec3 hit=vec3(q.x+push.x,level-bedDepth,q.y+push.y);
  vec3 to=hit-eye;float pz=max(.05,dot(to,front));
  vec2 at=.5+.5*vec2(dot(to,side)/(aspect*lens*pz),dot(to,up)/(lens*pz));
  vec3 h2=vec3(q.x,level-bedDepth,q.y)-eye;float hz=max(.05,dot(h2,front));
  vec2 off=at-(.5+.5*vec2(dot(h2,side)/(aspect*lens*hz),dot(h2,up)/(lens*hz)));
  vec2 su=clamp(uv+jitter.xy*.5+off*smoothstep(0.,.25,bedDepth),vec2(.002),vec2(.998));
  ivec2 tapAt=ivec2(su/vec2(pixelX,pixelY));vec4 tap=sunk(texelFetch(rawTex,tapAt,0),texelFetch(noteTex,tapAt,0),hit);vec3 bed=tap.rgb;
  // The picture holds what lies straight on past the surface. Looking along
  // the water that is far out, where the bed is deep or was never drawn, and
  // sky or black would shine up through the sea. Trust it only where the ray
  // soon meets a shallow bed, and light the real one here otherwise.
  float run=bedDepth/max(-d.y,.004);vec2 on=normalize(d.xz+1e-5);
  float beyond=max(level-h0(q+on*min(run*.5,90.)),level-h0(q+on*min(run,180.)));
  float trust=smoothr(9.5,6.,max(beyond,bedDepth))*smoothr(70.,24.,run);
  // Open sky is stored with a share of exactly one, the skipped deep as nothing.
  if(tap.a>=.9999||max(bed.r,max(bed.g,bed.b))<=0.)trust=0.;
  if(trust<1.){
   vec3 sand=picLod(shingle,q*.37,max(0.,log2(fp*380.))).rgb;sand*=sand*vec3(.50,.50,.52);
   bed=mix(sand*(ambient()*.9+lamp*.55),bed,trust);
  }
  float path=bedDepth*(1.+1./max(.32,-through.y));
  vec3 Tr=exp(-absorb*path);
  float net=caustic(q+through.xz*bedDepth,max(0.,log2(fp*42.)+bedDepth*.35))*smoothstep(.03,.4,bedDepth)*smoothr(8.,1.,bedDepth);
  bed*=1.+(net*1.25-.35*smoothstep(.03,.4,bedDepth))*smoothr(.75,.2,length(sg))*sat(dot(lamp,vec3(.4)))*smoothr(.6,.05,fp);
  if(fresh){
   float clear=smoothr(2.1,.3,bedDepth);
   bed*=mix(vec3(1.),vec3(1.07,1.13,1.04),clear);
   bed+=vec3(.006,.013,.010)*clear*ambient();
  }
  body=mix(body,bed*(1.-.22*smoothstep(0.,.05,bedDepth)),Tr);
 }
 // Bubbles below the surface scatter daylight back before the water can
 // colour it, so fresh wash is pale jade and fades to clear sea.
 if(milk>.004){
  float cloudy=sat(milk*(.55+.9*textureLod(foamMap,fq/11.,2.).b));
  vec3 pale=mix(vec3(.11,.185,.165),vec3(.29,.345,.32),cloudy)*(ambient()*.92+lamp*(.30+.42*sat(dot(N,lightVec()))));
  body=mix(body,pale,cloudy*.86);
 }
 // Sunlight glows through the thin upper part of a rising wave.
 float eta=surfy?w.eta+W.z:W.z,back=pow(sat(dot(d,lightVec())*.5+.5),2.);
 float glow=sat(eta*1.3+.10)*(surfy?.40+1.0*sat(length(sg)):.7)*(1.-thick),thin=surfy?smoothstep(.25,1.,eta/max(w.top,.15))*smoothstep(.2,1.1,length(sg)):0.;
 body+=(vec3(.008,.040,.031)*lamp*(.15+.85*back)+vec3(.003,.014,.012)*ambient())*glow*(fresh?.2:1.);
 // The standing wall of a wave is a green window with the sun behind it.
 body+=mix(vec3(.040,.125,.098),vec3(.075,.118,.072),silt)*(lamp*(.30+1.25*back)+ambient()*.62)*thin*(1.-thick);
 if(roomN>.5)body=mix(body,vec3(dot(body,vec3(.25,.5,.25)))*vec3(.84,1.03,1.04),.66*clouds); // a grey sky takes the tropics out of it
 // Seen from above, the water's own colour and depth come before the mirror.
 F*=mix(1.,.62,smoothstep(.22,.62,-d.y));
 vec3 c=mix(body,env,F);
 // Sun path. The smooth lobe carries the light between glints, and single
 // facets that happen to face the sun flash inside each pixel's patch.
 vec3 H=normalize(keyDir-d);
 float nh=sat(dot(N,H)),nl=sat(dot(N,keyDir)),wide=rough+.0035*smoothstep(.02,.6,fp)*(.4+ruffle);
 float D=wide/(3.1416*sq(nh*nh*(wide-1.)+1.));
 float Fh=.02+.98*pow(1.-sat(dot(H,-d)),5.),up2=smoothstep(-.02,.04,keyDir.y);
 float spec=min(D*Fh*nl/(4.*max(cosV,.08)),14.);
 if(spec>.004&&dist<2500.&&sun.y>.0){
  float cell=max(.035,exp2(ceil(log2(fp*.55))));
  vec2 k=floor(q/cell+chop.xy*2.);
  float tick=time*2.6+rnd(k)*17.,k0=floor(tick),pulse=1.-abs(2.*fract(tick)-1.);
  float luck=rnd(k+k0*3.17),odds=sat(spec*.16+.012);
  spec=spec*.55+step(1.-odds,luck)*pulse*min(5.+spec*2.5,22.)*smoothstep(.004,.12,spec);
 }
 // Keep the reflected moon continuous as ripples move through it.
 if(sun.y<-.06)spec=spec/(1.+.38*spec);
 c+=lamp*spec*up2*(1.-foam);
 // Foam scatters like fresh snow in shade and light, never brighter.
 if(foam>.001){
  float fl=sat(dot(foamN,lightVec())*.8+.2),shadeIn=mix(.5,1.,thick*thick);
  vec3 fc=(ambient()*(.40+.20*foamN.y)+lamp*mix(.43,.55,churn)*fl)*shadeIn;
  fc=mix(fc,fc*vec3(.80,.95,.97),1.-thick);
  // Hollows in tumbling water show the green inside it.
  fc=mix(fc,fc*vec3(.60,.79,.77),churn*(1.-smoothstep(.25,.75,thick)));
  fc+=vec3(.01,.05,.045)*lamp*back*(1.-thick);
  c=mix(c,fc,foam*(.55+.45*thick));
 }
 if(torch.r>0.){
  float g2=max(rough,.0012)+.002,th=sat(dot(N,normalize(tl-d))),tD=g2/(3.1416*sq(th*th*(g2-1.)+1.));
  c+=torch*(min(tD*.021/(4.*max(cosV,.12)),6.)*(1.-foam)+foam*.34*(.4+.6*thick)*sat(dot(foamN,tl)*.7+.3)+vec3(.004,.016,.014)*(1.-foam));
 }
 // Small wind-trapped leaves collect in sheltered shallows. Analytic
 // tapered silhouettes take no particles, depth writes or texture reads.
 if(fresh&&dep>.012&&dep<.83&&dist<14.&&fp<.038){
  vec2 flake=(q+.016*sin(q.yx*2.+time*.76)+chop.xy*.04)*1.42;
  vec2 cell=floor(flake);
  float id=rnd(cell);
  if(id<.30){
   vec2 v=turn(fract(flake)-.29-.42*vec2(fract(id*113.),fract(id*61.)),id*103.+.14*sin(time+id*53.));
   v.y+=v.x*v.x*1.7;
   float width=.029*(1.-sq(v.x/.074));
   float aa=max(.002,fp*.85);
   float leaf=(1.-smoothstep(-aa,aa,abs(v.y)-width))*smoothr(.83,.42,dep)*smoothr(14.,7.,dist);
   vec3 pigment=mix(vec3(.072,.026,.009),vec3(.248,.151,.041),fract(id*76.));
   c=mix(c,pigment*(ambient()+lamp*.76)*(.82+.38*smoothstep(-aa,aa,v.y)),leaf);
  }
 }
 c+=ambient()*.24*length(ring);
 // Thin water at the edge lets the wet ground show through.
 float edge=smoothstep(-.012,fresh?.035:.05,dep+.02*foam);
 vec3 lit=air(c,d,dist,p.y);
 // The far sea gives itself up to the sky, so no line is ruled across it.
 lit=mix(lit,horizon(d),.82*smoothstep(3200.,9400.,dist));
 // Its mirror goes with it: by the last of the drawn sea only sky is left.
 c=valleyAir(mix(mix(lit,c,F*.81*(1.-foam)),horizon(d),smoothstep(3600.,9300.,dist)),d,dist);
 if(edge<1.){ivec2 here=ivec2(gl_FragCoord.xy);c=mix(sunk(texelFetch(rawTex,here,0),texelFetch(noteTex,here,0),p).rgb,c,edge);}
 // A drop of water on the lens line: the meniscus as the eye goes under.
 gl_FragDepth=clamp(.5*(1.000015-.150001/max(.075,z))+.5,0.,1.);
 if(drawn>.5){float l=dot(c,vec3(.2126,.7152,.0722));c=steps_(max(mix(vec3(l),c,1.4),0.),2.6);}
 color=vec4(max(c,0.),1.);
}
