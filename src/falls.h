#pragma once
// Running water. A spring under the mountain feeds a stream; part of it drops
// through the broken roof into the lake below, the rest goes over the cliff.
// Every strand of a fall is thrown from the lip and followed until it meets
// rock or water, so ledges really do split it. Texture units: 50 depth behind
// the water, 51 the paths of the strands.
namespace falls {
constexpr int strands=40,ticks=72;constexpr float tick=.042f;
struct Fall{float x,y,z,wide,hitX,hitZ,hitY,time,power;};
static Fall fall[2];static U depthCopy,copyF,pathT,rillVA,rillVB,rillIB,fallVA;U rillProgram;static U shaftProgram,hazeT,hazeF,hazeP,noiseT;static int hazeW,hazeH;static int rillN,copyW,copyH;
struct Drop{float x,y,z,s;}; // s: how broken up; below zero once it has landed
static std::vector<float> rillV;static std::vector<U> rillI;
static float spate=1; // rain swells the stream over minutes
static void survey(){
 using namespace hollows;std::vector<Drop> path(size_t(strands)*ticks*2);
 const float B=site[0].base;
 for(int f=0;f<2;f++){
  auto&c=creek[f];
  // The bed ends where the rock does. Cut the stream to that length.
  {Pick p;auto dry=[&](const Creek&q){pickNear(0,q.u,q.t,q.y-.75f,.5f,p);return rockAt(0,q.u,q.t,q.y-.75f,p)<0;};
   while(c.size()>20&&dry(c.back()))c.pop_back();Creek a=c.back(),b=c[c.size()-2];float l=len(a.u-b.u,a.t-b.t);
   for(int k=0;k<14;k++){Creek q=c.back();q.u+=(a.u-b.u)/l*.1f;q.t+=(a.t-b.t)/l*.1f;if(dry(q))break;q.y-=.004f*k;c.push_back(q);}}
  const Creek& end=c.back();const Creek& before=c[c.size()-24<c.size()?c.size()-24:0];float du=end.u-before.u,dt=end.t-before.t,l=len(du,dt);du/=l;dt/=l;
  float w=(f?1.35f:4.3f),lowest=1e9f;RNG r{hash1(seed+f*77u)};r.next();Fall& F=fall[f];F=Fall();float sx=0,sz=0,sw=0,st=0;
  // The edge itself: walk out along the bed until the rock ends.
  for(int k=0;k<strands;k++){
   float a=(k+.5f)/strands*2-1,u=end.u-dt*a*w-du*5,t=end.t+du*a*w-dt*5,y=end.y;Pick p;
   {float best=1e9f;for(auto&q:c){float d=sq(q.u-u)+sq(q.t-t);if(d<best){best=d;y=q.y;}}}
   float U0=u,T0=t;for(int s=0;s<120;s++){pickNear(0,U0,T0,y-.75f,.5f,p);if(rockAt(0,U0,T0,y-.75f,p)<0&&s>6)break;U0+=du*.1f;T0+=dt*.1f;}
   float edge=1-sq(a),speed=(f?1.0f:1.55f)+.75f*edge+.35f*n(k*.9f,7,2.3f,781),vy=-.25f,vx=du*speed+dt*.10f*a,vz=dt*speed-du*.10f*a;
   float X=U0-du*.25f,Z=T0-dt*.25f,Y=y-.10f-.10f*(1-edge),broke=.12f*r.next();bool done=false;
   for(int s=0;s<ticks;s++){
    path[(f*strands+k)*ticks+s]={site[0].x+X,B+Y,site[0].z-Z,done?-1.f:broke};
    if(done)continue;
    for(int q=0;q<3&&!done;q++){float h=tick/3,x2=X+vx*h,z2=Z+vz*h,y2=Y+vy*h;
     pickNear(0,x2,z2,y2,.4f,p);bool rock=s>3&&rockAt(0,x2,z2,y2,p)>0;
     if(rock){ // struck a ledge: thrown outward, shattered, and falling again
      float out=.8f+1.5f*r.next(),side=(r.next()-.5f)*1.7f;vx=du*out-dt*side;vz=dt*out+du*side;vy=mx(-1.1f,vy*.10f)+.8f*r.next();X+=du*.12f;Z+=dt*.12f;broke=mn(1.f,broke+.8f);}
     else{X=x2;Z=z2;Y=y2;vy-=9.8f*h;vy*=1-.06f*h;}
     if(Y<=0){Y=0;done=true;float weight=edge+.2f;sx+=X*weight;sz+=Z*weight;sw+=weight;st=mx(st,(s+1)*tick);}
    }
    broke=mn(1.f,broke+tick*(.24f+.2f*(1-edge)));lowest=mn(lowest,Y);
   }
  }
  // How far each strand has been parted from its neighbours. Where a ledge has
  // split the sheet, the sheet ends and only spray goes on.
  for(int s=0;s<ticks;s++){float gap[strands],soft[strands];
   for(int k=0;k<strands;k++){auto at=[&](int q)->Drop&{q=q<0?0:q>=strands?strands-1:q;return path[(f*strands+q)*ticks+s];};Drop&a=at(k);float d=0;for(int q:{k-1,k+1}){Drop&b=at(q);d=mx(d,__builtin_sqrtf(sq(a.x-b.x)+sq(a.y-b.y)+sq(a.z-b.z)));}gap[k]=d;}
   for(int k=0;k<strands;k++)soft[k]=mx(gap[k],.5f*mx(gap[k?k-1:0],gap[k+1<strands?k+1:k]));
   for(int k=0;k<strands;k++){Drop&a=path[(f*strands+k)*ticks+s];if(a.s>=0)a.s+=4*sm(3.2f*w/strands,9.f*w/strands,soft[k]);}}
  F.x=site[0].x+end.u;F.z=site[0].z-end.t;F.y=B+end.y;F.wide=w;F.hitX=site[0].x+sx/mx(sw,.01f);F.hitZ=site[0].z-sz/mx(sw,.01f);F.hitY=B;F.time=st;F.power=f?.42f:1;landing[f].x=F.hitX;landing[f].z=F.hitZ;
 }
 if(!pathT)glGenTextures(1,&pathT);glActiveTexture(GL_TEXTURE0+51);glBindTexture(GL_TEXTURE_2D,pathT);
 for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,ticks,strands*2,0,GL_RGBA,GL_FLOAT,path.data());glActiveTexture(GL_TEXTURE0);
}
// Surface of the stream and of the water under the hill. Per vertex: place,
// metres down and across, speed, how steep the bed is, kind.
static void lay(){
 using namespace hollows;rillV.clear();rillI.clear();const float B=site[0].base;
 auto put=[&](float u,float t,float y,float s,float a,float speed,float steep,float kind,float du,float dt){for(float v:{site[0].x+u,B+y,site[0].z-t,s,a,speed,steep,kind,du,-dt})rillV.push_back(v);};
 constexpr int across=9;
 for(int f=0;f<2;f++){auto&c=creek[f];U first=(U)(rillV.size()/10);float s=f*40.f;int m=(int)c.size();
  for(int k=0;k<m;k++){auto&a=c[k?k-1:0];auto&b=c[k+1<m?k+1:m-1];float du=b.u-a.u,dt=b.t-a.t,l=mx(.01f,len(du,dt)),steep=(a.y-b.y)/l;du/=l;dt/=l;if(k)s+=len(c[k].u-c[k-1].u,c[k].t-c[k-1].t);
   for(int j=0;j<across;j++){float v=j/(across-1.f)*2-1,o=v*(c[k].w+1.3f*sm(0,26,float(m-1-k))-.25f*sm(9,0,float(m-1-k)));// No sill is straight: each part of the stream meets the step in its own time.
    float slip=(2.6f*n(o*1.7f,s*.35f,2.1f,783)+1.1f*n(o*3,s,1.9f,784)+.5f*o)*sm(0,8,float(m-1-k))*sm(0,6,float(k)),kk=clamp(k+slip,0,m-1.01f);int k0=int(kk);float lv=mix(c[k0].y,c[k0+1].y,kk-k0);steep=mx(0,(c[k0>1?k0-1:0].y-c[k0+2<m?k0+2:m-1].y)/2.4f);
    // Near the lip no part of the surface reaches past the rock that carries it.
    float U0=c[k].u-dt*o,T0=c[k].t+du*o;if(m-1-k<34){Pick p;for(int q=0;q<48;q++){pickNear(0,U0,T0,lv-.6f,.5f,p);if(rockAt(0,U0,T0,lv-.6f,p)>0||rockAt(0,U0,T0,lv,p)>0)break;U0-=du*.1f;T0-=dt*.1f;}}
    put(U0,T0,lv-.02f*v*v,s,o,.55f+3.2f*sm(0,.7f,steep)+.5f*sm(3,1,c[k].w),steep,f,du,dt);}
   if(k)for(int j=0;j+1<across;j++){U q=first+(k-1)*across+j;for(U x:{q,q+1,q+across,q+1,q+across+1,q+across})rillI.push_back(x);}}
 }
 // Under the hill the lake's own level carries on, wherever the floor is lower.
 auto&e=extent[0];const int K=4;
 auto sheet=[&](float y,float u0,float u1,float t0,float t1,float kind){
  for(int b=int((t0-e.t0)/cell);b+K<colT[0]&&e.t0+b*cell<t1;b+=K)for(int a=mx(0,int((u0-e.u0)/cell));a+K<colU[0]&&e.u0+a*cell<u1;a+=K){
   bool wet=false;for(int j=0;j<=K&&!wet;j+=2)for(int i=0;i<=K;i+=2){auto&q=column[0][a+i+size_t(b+j)*colU[0]];if(q.floor>-999&&q.floor<y+.03f&&q.roof>y){wet=true;break;}
     if(planAt(0,e.u0+(a+i)*cell,e.t0+(b+j)*cell).cut<0&&q.top<y+.03f){wet=true;break;}}
   if(!wet)continue;U first=(U)(rillV.size()/10);
   for(int k=0;k<4;k++){float u=e.u0+(a+(k&1)*K)*cell,t=e.t0+(b+(k>>1)*K)*cell;Node at;float d=pathSide(river,u,t,at),sp=.32f*sm(at.w+3,at.w,d);
    float du=0,dt=-1;for(size_t q=0;q+1<river.size();q++){float x=river[q+1].u-river[q].u,z=river[q+1].t-river[q].t;if((t-river[q].t)*(t-river[q+1].t)<=0){float l=len(x,z);du=x/l;dt=z/l;}}
    put(u,t,y,-t,u,sp,0,kind,du,dt);}
   for(U x:{0u,1u,2u,1u,3u,2u})rillI.push_back(first+x);}
 };
 sheet(-.02f,-56,36,3,146,2);sheet(2.42f,22,33,126,139,3);
 rillN=(int)rillI.size();if(!rillVA){glGenVertexArrays(1,&rillVA);glGenBuffers(1,&rillVB);glGenBuffers(1,&rillIB);glGenVertexArrays(1,&fallVA);}
 glBindVertexArray(rillVA);glBindBuffer(GL_ARRAY_BUFFER,rillVB);glBufferData(GL_ARRAY_BUFFER,rillV.size()*4,rillV.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,0,40,0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,0,40,(void*)12);glEnableVertexAttribArray(2);glVertexAttribPointer(2,3,GL_FLOAT,0,40,(void*)28);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,rillIB);glBufferData(GL_ELEMENT_ARRAY_BUFFER,rillI.size()*4,rillI.data(),GL_STATIC_DRAW);glBindVertexArray(0);
 std::vector<float>().swap(rillV);std::vector<U>().swap(rillI);
}
static void rebuild(){survey();lay();}
static bool nearby(float range){auto&f=fall[0];return len(player.x-f.x,player.z-f.z+60)<range;}
static void uniforms(U id){
 float a[8],b[8];for(int f=0;f<2;f++){auto&q=fall[f];float*k=a+4*f;k[0]=q.hitX;k[1]=q.hitY;k[2]=q.hitZ;k[3]=q.wide;k=b+4*f;k[0]=q.x;k[1]=q.y;k[2]=q.z;k[3]=q.time;}
 glUniform4fv(glGetUniformLocation(id,"fallHit"),2,a);glUniform4fv(glGetUniformLocation(id,"fallLip"),2,b);glUniform1f(glGetUniformLocation(id,"spate"),spate);
}
// Water and mist need to know how far away the ground behind them is.
static void copyDepth(){
 if(!copyF)glGenFramebuffers(1,&copyF);if(!depthCopy)glGenTextures(1,&depthCopy);
 if(copyW!=rw||copyH!=rh){copyW=rw;copyH=rh;light::target(depthCopy,50,rw,rh,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER,copyF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depthCopy,0);glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);}
 glBindFramebuffer(GL_READ_FRAMEBUFFER,light::rawF);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,copyF);glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_DEPTH_BUFFER_BIT,GL_NEAREST);
 glActiveTexture(GL_TEXTURE0+50);glBindTexture(GL_TEXTURE_2D,depthCopy);glActiveTexture(GL_TEXTURE0);
}
static bool active;
static float mistWeight;
// Distance to the baked volume, including height above the roof. The
// tracer sees at most 95 m. Start drawing while its contribution is zero.
static float mistDistance(){
 float nearest=1e6f;
 for(int i=0;i<2;i++){
  auto&s=hollows::site[i];auto&e=hollows::extent[i];
  float u=player.x-s.x,t=s.z-player.z,y=eyeHeight-s.base;
  float d=sq(u-clamp(u,e.u0,e.u1))+sq(t-clamp(t,e.t0,e.t1))+sq(y-clamp(y,e.y0,e.y1));
  nearest=mn(nearest,d);
 }
 return __builtin_sqrtf(nearest);
}
// Progressive blue noise on a torus. Choose the least crowded texel at
// each rank. Shuffle ties with a fixed seed, independent of the island.
static void mistNoise(){
 constexpr int S=32;
 unsigned char tile[S*S];
 float crowd[S*S]={};RNG rng{1729};
 for(float& x:crowd)x=rng.next()*.001f;
 for(int rank=0;rank<S*S;rank++){
  int k=0;for(int j=1;j<S*S;j++)if(crowd[j]<crowd[k])k=j;
  tile[k]=rank/4;crowd[k]=1e6f;
  for(int y=-5;y<=5;y++)for(int x=-5;x<=5;x++)
   crowd[((k/S+y+S)%S)*S+(k%S+x+S)%S]+=expf(-.32f*(x*x+y*y));
 }
 glGenTextures(1,&noiseT);glActiveTexture(GL_TEXTURE0+55);glBindTexture(GL_TEXTURE_2D,noiseT);
 for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_R8,S,S,0,GL_RED,GL_UNSIGNED_BYTE,tile);
 glActiveTexture(GL_TEXTURE0);
}
// Composite before light::temporal so its motion reprojection also seeds
// the mist on a cut. No stale second history when the eye changes caves.
static void haze(){
 if(mistWeight<=0)return;
 int w=mn(720,(rw+1)/2),h=(rh*w+rw/2)/rw;
 if(!hazeF){glGenFramebuffers(1,&hazeF);glGenTextures(1,&hazeT);}
 if(hazeW!=w||hazeH!=h){
  hazeW=w;hazeH=h;light::target(hazeT,52,w,h,GL_RGBA16F,GL_RGBA,GL_FLOAT,GL_NEAREST);
  light::attach(hazeF,hazeT,0);
 }
 glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glBindFramebuffer(GL_FRAMEBUFFER,hazeF);glViewport(0,0,w,h);
 glUseProgram(shaftProgram);glUniform1f(glGetUniformLocation(shaftProgram,"mistWeight"),mistWeight);quad(shaftProgram);
 glActiveTexture(GL_TEXTURE0+52);glBindTexture(GL_TEXTURE_2D,hazeT);glActiveTexture(GL_TEXTURE0);
 glBindFramebuffer(GL_FRAMEBUFFER,worldF);glViewport(0,0,rw,rh);glEnable(GL_BLEND);
 glBlendFuncSeparate(GL_ONE,GL_SRC_ALPHA,GL_ZERO,GL_ONE);quad(hazeP);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
}
static void begin(){
 float want=.82f+.30f*player.wet+.45f*player.rain;spate+=(want-spate)*(1-float(exp(-opticalDT*.05f)));if(absf(want-spate)>.6f)spate=want;for(auto&l:hollows::landing)l.flow=spate;
 active=nearby(620)&&surf::view[3]<.5f;
 mistWeight=sm(102.f,22.f,mistDistance())*(1-clamp(submerged));
 if(active||mistWeight>0)copyDepth();
}
// Streams and pools, solid surfaces that write depth.
static void water(){
 if(!active)return;use(rillProgram);glUniform4f(glGetUniformLocation(rillProgram,"mirrorOn"),mirrorHeight,surf::mirrorFresh,0,0);
 glBindVertexArray(rillVA);glDrawElements(GL_TRIANGLES,rillN,GL_UNSIGNED_INT,0);
}
// Falling water, then what it throws up. Nothing here writes depth.
static void spray(){
 if(!active)return;glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glBindVertexArray(fallVA);use(fallProgram);
 float d=nearby(170)?1:.35f;U kind=glGetUniformLocation(fallProgram,"kind"),which=glGetUniformLocation(fallProgram,"which");int q=player.quality;
 for(int f=1;f>=0;f--){glUniform1i(which,f);
  for(int layer=0;layer<3;layer++){glUniform1i(kind,layer);glDrawArrays(GL_TRIANGLES,0,(strands-1)*(ticks-1)*6);}
  if(fall[f].time<=0)continue; // it ends on a ledge, so nothing is thrown up from the lake
  glUniform1i(kind,3);glDrawArraysInstanced(GL_TRIANGLES,0,6,int((f?500:q==0?900:q==1?2000:3200)*d));
  glUniform1i(kind,4);glDrawArraysInstanced(GL_TRIANGLES,0,6,f?22:54);}
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
void start(){rillProgram=program(rill_vert,rill_frag);shaftProgram=program(quad_vert,shaft_frag);glUniform1i(glGetUniformLocation(shaftProgram,"behind"),50);
 glUniform1i(glGetUniformLocation(shaftProgram,"mistRanks"),55);mistNoise();
 hazeP=program(quad_vert,mist_frag);
 glUniform1i(glGetUniformLocation(hazeP,"haze"),52);glUniform1i(glGetUniformLocation(hazeP,"behind"),50);
 for(U id:{rillProgram,fallProgram}){glUseProgram(id);glUniform1i(glGetUniformLocation(id,"behind"),50);glUniform1i(glGetUniformLocation(id,"strandMap"),51);glUniform1i(glGetUniformLocation(id,"rawTex"),18);}}
}
