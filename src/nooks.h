#pragma once
// What lives and lies on the rock. Every patch of the finished surface is
// asked how steep it is, how much daylight finds it and how wet it is, and
// that decides: heath and flowers in the open, ferns where light is short,
// moss and roots at the edge of the dark, dripstone and pale fungi beyond it.
namespace hollows {
struct Nook{float x,y,z,s,a,b,w,r;int mesh;};
static std::vector<Nook> nooks[2],placed; // placed: set down one by one, round something built
// Same order as the lists in cover.h.
enum{NBlade=0,NFern=3,NDome=4,NSprig=6,NStick=8,NLog=9,NRock=11,NFernA=4,NFernB=5,NBilberry=6,NHeather=7};
struct Extra{std::vector<Vert> v;std::vector<U> ix;};
static void strand(Extra& e,float x,float y,float z,float dx,float dy,float dz,float length,float r0,float r1,int rings,int sides,float wander,unsigned char lime,unsigned char stuff,RNG& r){
 U base=(U)e.v.size();float px=x,py=y,pz=z,wx=0,wz=0;
 for(int k=0;k<=rings;k++){float q=k/float(rings),R=mix(r0,r1,q)*(1+.28f*(r.next()-.5f));if(k==rings&&r1<.004f)R=.001f;
  for(int s=0;s<sides;s++){float a=s*TAU/sides,c=cos(a),d=sin(a);Vert v;v.x=px+c*R;v.y=py;v.z=pz+d*R;v.n[0]=(signed char)(c*120);v.n[1]=(signed char)(-dy*30*(r0-r1)/mx(.01f,length)*10);v.n[2]=(signed char)(d*120);v.n[3]=0;v.a[0]=(unsigned char)(150+100*q);v.a[1]=140;v.a[2]=lime;v.a[3]=stuff;e.v.push_back(v);}
  wx+=(r.next()-.5f)*wander;wz+=(r.next()-.5f)*wander;float st=length/rings;px+=(dx+wx)*st;py+=dy*st;pz+=(dz+wz)*st;}
 for(int k=0;k<rings;k++)for(int s=0;s<sides;s++){U a=base+k*sides+s,b=base+k*sides+(s+1)%sides,c=a+sides,d=b+sides;for(U i:{a,b,c,b,d,c})e.ix.push_back(i);}
}
static void toadstool(Extra& e,float x,float y,float z,float s,RNG& r){
 float lx=(r.next()-.5f)*.5f,lz=(r.next()-.5f)*.5f,h=s*(1.1f+.9f*r.next());strand(e,x,y-.01f,z,lx,1,lz,h,s*.13f,s*.10f,3,5,.1f,0,255,r);
 U base=(U)e.v.size();float cx=x+lx*h,cy=y+h,cz=z+lz*h;const float prof[4][2]={{0,.34f},{.62f,.25f},{1,0},{.7f,-.05f}};
 for(int k=0;k<4;k++)for(int q=0;q<8;q++){float a=q*TAU/8,R=s*.55f*prof[k][0]*(1+.12f*(r.next()-.5f));Vert v;v.x=cx+R*cos(a);v.y=cy+s*prof[k][1];v.z=cz+R*sin(a);float up=k==0?1:k==1?.8f:k==2?.3f:-.9f,o=__builtin_sqrtf(mx(0,1-up*up));v.n[0]=(signed char)(120*o*cos(a));v.n[1]=(signed char)(120*up);v.n[2]=(signed char)(120*o*sin(a));v.n[3]=0;v.a[0]=k==3?90:230;v.a[1]=160;v.a[2]=(unsigned char)(k*60);v.a[3]=255;e.v.push_back(v);}
 for(int k=0;k<3;k++)for(int q=0;q<8;q++){U a=base+k*8+q,b=base+k*8+(q+1)%8;for(U i:{a,b,a+8,b,b+8,a+8})e.ix.push_back(i);}
}
// A small clinker boat, drawn up beside water that no boat could have reached.
static void boat(Extra& e,float x,float y,float z,float yaw,float roll){
 const float L_=3.3f;float c=cos(yaw),s=sin(yaw),cr=cos(roll),sr=sin(roll);
 auto put=[&](float a,float b,float h,float na,float nb,float nh){float b2=b*cr-h*sr,h2=b*sr+h*cr,m2=nb*cr-nh*sr,k2=nb*sr+nh*cr;Vert v;v.x=x+c*a-s*b2;v.z=z+s*a+c*b2;v.y=y+h2+.06f*a;v.n[0]=(signed char)(120*(c*na-s*m2));v.n[1]=(signed char)(120*k2);v.n[2]=(signed char)(120*(s*na+c*m2));v.n[3]=0;v.a[0]=205;v.a[1]=130;v.a[2]=255;v.a[3]=85;e.v.push_back(v);return (U)e.v.size()-1;};
 auto hull=[&](float q,float r,float& b,float& h){float f=mx(0,1-sq(q)*sq(q)*.55f-sq(q)*.45f);b=.60f*pow(f,.62f)*pow(r,.62f);h=.50f*r*r+.20f*sq(q)*sq(q)+.05f*r;};
 for(int side=-1;side<=1;side+=2)for(int j=0;j<5;j++)for(int k=0;k<16;k++){
  float gone=rnd3(side*3+j,(k+j)/2,7,17)*.7f+.3f*rnd3(side*3+j,k,8,17);if((j==4&&gone>.30f)||(j==3&&gone>.50f)||(j==2&&gone>.70f)||(j<2&&gone>.86f))continue;
  U q[4];for(int m=0;m<4;m++){float a=(k+(m&1))/8.f-1,r=(j+(m>>1)*1.06f)/5,b,h;hull(a,r,b,h);b+=.012f*(1-(m>>1));q[m]=put(a*L_*.5f,side*b,h,0,side*.8f,-.6f);}
  for(U v:{q[0],q[1],q[2],q[1],q[3],q[2]})e.ix.push_back(v);}
 for(int k=0;k<7;k++)for(int j=0;j<10;j++){if(rnd3(k,j/3,3,19)>.86f)continue;float a=(k-3)/3.6f;U q[4];for(int m=0;m<4;m++){float r=(j+(m>>1)-5)/5.f,b,h;hull(a,absf(r),b,h);q[m]=put(a*L_*.5f+((m&1)?.035f:-.035f),(r<0?-b:b)*.94f,h+.03f,0,0,1);}for(U v:{q[0],q[1],q[2],q[1],q[3],q[2]})e.ix.push_back(v);}
 for(int k=0;k<12;k++){U q[4];for(int m=0;m<4;m++){float a=(k+(m&1))/6.f-1;q[m]=put(a*L_*.51f,(m>>1)?.03f:-.03f,-.03f+.22f*sq(a)*sq(a),0,0,1);}for(U v:{q[0],q[1],q[2],q[1],q[3],q[2]})e.ix.push_back(v);}
}
// Everything placed on purpose. See unease.h.
static void leaveThings(int i,Extra& e){
 if(!unease::on)return;auto floorAt=[&](float u,float t){return stand(site[i].x+u,site[i].z-t,-1e9f).floor;};
 auto stone=[&](float u,float t,float y,float s,float turn,float id,float squat){nooks[i].push_back({site[i].x+u,y,site[i].z-t,s,turn,id*.998f+NRock,.55f+.4f*squat,70,NRock});};
 if(i==0){float u=-4.6f,t=131.2f;bend(0,u,t);boat(e,site[0].x+u,floorAt(u,t)-.13f,site[0].z-t,2.15f,.50f);
  float a=-15.5f,b=169;bend(0,a,b);float y=stand(site[0].x+a,site[0].z-b,1e9f).floor;for(int k=0;k<5;k++){float s=.25f-.042f*k;stone(a+.02f*(k&1),b,y+s*.10f,s,k*1.9f,.13f+.15f*k,.05f);y+=s*.86f;}
 }else{
  // The way to the quiet room has been cleared, and the stones set along one side.
  auto&n=paths[1][4].n;float along=0;int k2=0;for(size_t k=1;k+2<n.size();k++){float du=n[k+1].u-n[k].u,dt=n[k+1].t-n[k].t,l=len(du,dt);for(;along<l;along+=.40f+.05f*(k2%3),k2++){float q=along/l,w=mix(n[k].w,n[k+1].w,q)-.42f,u=n[k].u+du*q-dt/l*w,t=n[k].t+dt*q+du/l*w,y=floorAt(u,t);if(absf(y-site[1].base-mix(n[k].y,n[k+1].y,q))>.8f)continue;float s=.155f+.03f*rnd3(k2,1,2,23);stone(u,t,y-s*.1f,s,k2*2.4f,rnd3(k2,3,4,23),.2f);if(k2%2)stone(u+du/l*.2f,t+dt/l*.2f,y+s*.72f,s*.86f,k2*1.7f,rnd3(k2,5,6,23),.1f);}along-=l;}
  // Seven stones, evenly spaced, in the room where nothing is heard.
  for(int k=0;k<7;k++){float a=k*TAU/7+.35f,u=deep.u+1.45f*cos(a),t=deep.t+1.45f*sin(a);stone(u,t,floorAt(u,t)-.02f,.23f,-a,.31f,.35f);}
 }
}
static void furnish(int i){
 auto& m=near_[i];auto& out=nooks[i];out.clear();const Box& b0=extent[i];float B=site[i].base;
 constexpr int G=16;int gu=int((b0.u1-b0.u0)/G)+1,gt=int((b0.t1-b0.t0)/G)+1;std::vector<Extra> extra(size_t(gu)*gt);
 struct Job{std::vector<Nook> n;std::vector<Extra> e;};std::vector<Job> job(m.chunk.size());
 each((int)m.chunk.size(),[&](int q){Job& J=job[q];J.e.resize(extra.size());RNG r{hash1(seed+q*7919u+i*31u)};r.next();auto&c=m.chunk[q];
  for(int k=c.first;k<c.first+c.count;k+=3){
   const Vert&A=m.v[m.ix[k]],&C=m.v[m.ix[k+1]],&D=m.v[m.ix[k+2]];float e1[3]={C.x-A.x,C.y-A.y,C.z-A.z},e2[3]={D.x-A.x,D.y-A.y,D.z-A.z};
   float nx=e1[1]*e2[2]-e1[2]*e2[1],ny=e1[2]*e2[0]-e1[0]*e2[2],nz=e1[0]*e2[1]-e1[1]*e2[0],l=__builtin_sqrtf(nx*nx+ny*ny+nz*nz);if(l<1e-6f)continue;
   float area=.5f*l,up=ny/l;{float d=A.n[0]*nx+A.n[1]*ny+A.n[2]*nz;if(d<0)up=-up;}
   if(r.next()>area*9)continue;float per=1/9.f; // about nine questions to the square metre
   float f=r.next(),g=r.next();if(f+g>1){f=1-f;g=1-g;}float x=A.x+f*e1[0]+g*e2[0],y=A.y+f*e1[1]+g*e2[1],z=A.z+f*e1[2]+g*e2[2],u=x-site[i].x,t=site[i].z-z,Y=y-B;
   Plan P=planAt(i,u,t);if(P.cut>.35f&&y<relief(x,z)-.25f&&Y>P.top-2.5f&&Y>P.land-2.f)continue;
   float light=daylight(x,y+.35f*up+.3f,z),patch=n(x,z,5.3f,801)+.5f*n(x,z,1.9f,802),damp=i?.25f:.45f;
   bool drowned=false;
   if(i==0){Creek w;for(int s=0;s<2;s++){float d=creekSide(s,u,t,w)-w.w;damp=mx(damp,sm(5,.6f,d));drowned|=d<1.2f&&Y>8&&Y<w.y+.06f;}damp=mx(damp,sm(24,8,len(u*mir[0]+2,t+4)));if(Y<.12f&&P.line<30)continue;}
   if(drowned&&r.next()>.12f)continue;float dice=r.next(),big=r.next(),turn=r.next()*TAU,tone=r.next(),id=r.next()*.999f,snug=A.a[0]/255.f;
   auto grow=[&](int mesh,float size,float bb,float w,float range,float sink=.02f){J.n.push_back({x,y-sink,z,size,turn,bb,w,range,mesh});};
   auto chance=[&](float perMetre){dice-=perMetre*per;return dice<0;};
   if(drowned){if(up>.5f)grow(NRock,.05f+.17f*big*big,tone*.998f+NRock,.6f+.38f*id,45,.03f);continue;}
   if(up>.72f){
    bool wayIn=P.lane<.75f&&light<.7f;
    if(light>.62f){ // open sky: the hill's own heath, thinner where stone shows
     float soil=clamp(.55f+.6f*patch+.5f*(damp-.45f));
     if(chance(4.6f*soil))grow(NBlade,.20f+.22f*big+.10f*damp,clamp(.55f-.5f*damp+.5f*(tone-.5f)),(damp>.8f&&tone>.4f?4:tone<.35f?2:tone<.6f?1:0)+id,30+16*big);
     else if(chance(.42f*sm(.5f,.95f,damp)))grow(NFern,.42f+.45f*big,tone*.998f+NFern,(tone<.5f?NFernA:NFernB)+id,52);
     else if(chance(.40f*sm(.0f,.5f,patch)))grow(NDome,.18f+.16f*big,tone*.998f+NDome,(tone<.5f?NBilberry:NHeather)+id,44);
     else if(chance(.55f*sm(.1f,.6f,n(x,z,17,803))))grow(NSprig,.16f+.12f*big,fract(tone*7.31f)*.998f+NSprig,(10+int(tone*4.99f))+id,40);
     else if(chance(.35f))grow(NRock,.05f+.20f*big*big*big,tone*.998f+NRock,.6f+.38f*id,24+60*big,.03f);
    }else if(light>.045f){ // half light: ferns lean out of every ledge
     float shade=sm(.045f,.20f,light);
     if(!wayIn&&chance(.62f*shade*clamp(.35f+.9f*patch+.5f*damp)))grow(NFern,.24f+.42f*big,tone*.998f+NFern,(tone<.45f?NFernA:NFernB)+id,46);
     else if(chance(1.5f*sm(.10f,.35f,light)*clamp(.3f+.9f*patch)))grow(NBlade,.12f+.16f*big,.12f+.3f*tone,3+id,26);
     else if(chance(wayIn?.35f:1.1f))grow(NRock,.028f+.10f*big*big,tone*.998f+NRock,.6f+.38f*id,16+40*big,.012f);
     else if(chance(wayIn?.02f:.10f))grow(NRock,.13f+.26f*big*big,tone*.998f+NRock,.6f+.38f*id,75,.05f);
     else if(chance(.06f*sm(.12f,.3f,light)*(Y<6)))grow(NStick,.45f+.8f*big,tone*.998f+NStick,31+id,40,0);
     else if(!wayIn&&snug<.62f&&chance(.05f*(i?.6f:1)))for(int s=0;s<3+int(6*big);s++){float a=r.next()*TAU,d=.16f*__builtin_sqrtf(r.next());toadstool(J.e[int((u-b0.u0)/G)+gu*int((t-b0.t0)/G)],x+d*cos(a),y,z+d*sin(a),.022f+.035f*r.next(),r);}
    }else{ // past the light only stone, and a little that feeds on what falls in
     Node way;if(unease::on&&i==1&&pathSide(paths[1][4].n,u,t,way)<way.w+.4f&&t>91&&t<116)continue; // swept
    if(chance(wayIn?.55f:1.7f))grow(NRock,.022f+.085f*big*big,tone*.998f+NRock,.6f+.38f*id,13+34*big,.01f);
     else if(chance(wayIn?.02f:.13f))grow(NRock,.12f+.24f*big*big,tone*.998f+NRock,.6f+.38f*id,60,.05f);
     else if(!wayIn&&snug<.55f&&chance(.018f))for(int s=0;s<2+int(5*big);s++){float a=r.next()*TAU,d=.12f*__builtin_sqrtf(r.next());toadstool(J.e[int((u-b0.u0)/G)+gu*int((t-b0.t0)/G)],x+d*cos(a),y,z+d*sin(a),.018f+.022f*r.next(),r);}
     // Dripstone stands under dripstone in the lime-rich corner of the falls.
     else if(i==0&&!wayIn&&chance(.9f*sm(9,5,len(u-lime.u,t-lime.t))*sm(.0f,.5f,patch)))strand(J.e[int((u-b0.u0)/G)+gu*int((t-b0.t0)/G)],x,y-.05f,z,0,1,0,.12f+.6f*big*big,.05f+.10f*big,.012f,5,7,.03f,235,0,r);
    }
   }else if(up>.12f&&light>.05f){ // cracks in a steep face
    float hold=sm(.05f,.25f,light)*(.3f+.7f*damp);
    if(chance(.26f*hold*sm(-.1f,.5f,patch)))grow(NFern,.16f+.30f*big,tone*.998f+NFern,(tone<.3f?NFernA:NFernB)+id,40,.05f);
    else if(light>.5f&&chance(.7f*sm(0,.6f,patch)))grow(NBlade,.14f+.16f*big,.35f+.4f*tone,(tone<.5f?2:1)+id,26,.04f);
   }else if(up<-.55f){
    Extra& E=J.e[int((u-b0.u0)/G)+gu*int((t-b0.t0)/G)];float roof=P.land-Y;Column col=column[i][int((u-b0.u0)/cell+.5f)+size_t(int((t-b0.t0)/cell+.5f))*colU[i]];float drop=col.floor>-999?Y-col.floor:30;
    if(P.lane<1.3f&&drop<3.4f)continue;
    // Roots find the seams where the roof is thin; moss hangs where it is wet and light.
    if(roof<7&&light>.02f&&chance(.30f*sm(7,1.5f,roof)*sm(-.2f,.5f,patch)))for(int s=0;s<2+int(5*big);s++){float a=r.next()*TAU,d=.22f*r.next();strand(E,x+d*cos(a),y+.06f,z+d*sin(a),.10f*(r.next()-.5f),-1,.10f*(r.next()-.5f),mn(drop*.5f,.35f+1.9f*r.next()*r.next()),.007f+.013f*r.next(),.0015f,8,4,.22f,0,85,r);}
    else if(light>.10f&&chance(2.6f*sm(.10f,.35f,light)*damp*sm(-.1f,.5f,patch)))for(int s=0;s<6;s++){float a=r.next()*TAU,d=.15f*r.next();strand(E,x+d*cos(a),y+.02f,z+d*sin(a),0,-1,0,.06f+.30f*r.next()*r.next(),.0055f,.0012f,4,3,.12f,0,170,r);}
    else if(i==0&&light<.06f){float rich=mx(sm(10,5,len(u-lime.u,t-lime.t)),mx(.20f*sm(17,8,len(u-black.u,t-black.t)),.05f));
     if(chance(3.4f*rich*sm(-.1f,.45f,patch)))strand(E,x,y+.08f,z,0,-1,0,mn(drop*.42f,.10f+1.25f*big*big*big+.2f*big),.028f+.085f*big*big,.004f,7,7,.02f,235,0,r);
    }
   }
  }});
 for(auto&J:job){for(auto&k:J.n)out.push_back(k);for(size_t s=0;s<extra.size();s++){auto&E=extra[s];auto&F=J.e[s];U base=(U)E.v.size();for(auto&v:F.v)E.v.push_back(v);for(U x:F.ix)E.ix.push_back(base+x);}}
 leaveThings(i,extra[0]);
 for(auto&E:extra){if(E.ix.empty())continue;Chunk ch{(int)m.ix.size(),(int)E.ix.size(),{1e9f,1e9f,1e9f},{-1e9f,-1e9f,-1e9f}};U base=(U)m.v.size();for(auto&v:E.v){const float p[3]={v.x,v.y,v.z};for(int j=0;j<3;j++){ch.lo[j]=mn(ch.lo[j],p[j]);ch.hi[j]=mx(ch.hi[j],p[j]);}m.v.push_back(v);}for(U x:E.ix)m.ix.push_back(base+x);m.chunk.push_back(ch);}
}
}
