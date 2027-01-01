#pragma once
// Draws the rock of the two hills and hands its light to every shader.
// Unit 49 holds one volume for both: layers of sky light from the lake bed
// up, and above each a map of where the turf is cut away.
namespace vault {
static U vao[6],vbo[6],ibo[6],lightT;static int layerAt[2],texU,texT,texY;
static void upload(int k,const hollows::Mesh& m){
 if(!vao[k]){glGenVertexArrays(1,vao+k);glGenBuffers(1,vbo+k);glGenBuffers(1,ibo+k);}
 glBindVertexArray(vao[k]);glBindBuffer(GL_ARRAY_BUFFER,vbo[k]);glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(hollows::Vert),m.v.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,0,20,0);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_BYTE,1,20,(void*)12);
 glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,1,20,(void*)16);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo[k]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,m.ix.size()*sizeof(U),m.ix.data(),GL_STATIC_DRAW);
 glBindVertexArray(0);
}
static void rebuild(){
 using namespace hollows;
 for(int i=0;i<2;i++){upload(i,near_[i]);upload(2+i,far_[i]);upload(4+i,middle[i]);
  for(Mesh* m:{&near_[i],&far_[i],&middle[i]}){std::vector<Vert>().swap(m->v);std::vector<U>().swap(m->ix);}}
 texU=texT=texY=0;for(int i=0;i<2;i++){layerAt[i]=texY;texU=texU>glow[i].nu?texU:glow[i].nu;texT=texT>glow[i].nt?texT:glow[i].nt;texY+=glow[i].ny+1;}
 std::vector<float> px(size_t(texU)*texT*texY*4,0.f);
 for(int i=0;i<2;i++){auto&o=glow[i];const Box&e=extent[i];
  for(int y=0;y<=o.ny;y++)for(int b=0;b<o.nt;b++)for(int a=0;a<o.nu;a++){float* t=px.data()+4*((size_t(layerAt[i]+y)*texT+b)*texU+a);
   if(y<o.ny){memcpy(t,o.l.data()+4*((size_t(b)*o.ny+y)*o.nu+a),16);continue;}
   float u=e.u0+(a+.5f)*o.c,z=e.t0+(b+.5f)*o.c;Plan p=planAt(i,u,z);float x=site[i].x+u,Z=site[i].z-z,land=relief(x,Z)-site[i].base,damp=0;
   if(i==0){Creek q;for(int c=0;c<2;c++)damp=mx(damp,sm(7,1.5f,creekSide(c,u,z,q)-q.w));damp=mx(damp,sm(26,8,len(u*mir[0]+2,(z+4)*.9f)));}
   t[0]=clamp(p.cut,-4,8);t[1]=sm(.85f,-.5f,land-p.top);t[2]=damp;t[3]=0;}
 }
 if(!lightT)glGenTextures(1,&lightT);glActiveTexture(GL_TEXTURE0+49);glBindTexture(GL_TEXTURE_3D,lightT);
 for(int w:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})glTexParameteri(GL_TEXTURE_3D,w,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA16F,texU,texT,texY,0,GL_RGBA,GL_FLOAT,px.data());glActiveTexture(GL_TEXTURE0);
}
static float pool_[8]; // sunlight on the cave floors: place and square metres
static float underRock=0; // 0 in the open, 1 where no daylight reaches the eye
#ifdef FIELD_TEST
static int fieldCut; // which part of a shader a timing run leaves out
#endif
static void uniforms(U id){
 float at[8],size[8];for(int i=0;i<2;i++){auto&o=hollows::glow[i];auto&e=hollows::extent[i];auto&s=hollows::site[i];
  float* a=at+4*i;a[0]=s.x+e.u0;a[1]=s.z-e.t0;a[2]=s.base+e.y0;a[3]=layerAt[i];a=size+4*i;a[0]=o.nu;a[1]=o.nt;a[2]=o.ny;a[3]=1/o.c;}
 glUniform4fv(glGetUniformLocation(id,"hollowAt"),2,at);glUniform4fv(glGetUniformLocation(id,"hollowSize"),2,size);
 glUniform1f(glGetUniformLocation(id,"underRock"),underRock);glUniform4fv(glGetUniformLocation(id,"sunPool"),2,pool_);
#ifdef FIELD_TEST
 static bool clay=getenv("CLAY");glUniform1f(glGetUniformLocation(id,"clay"),fieldCut?fieldCut:clay);
#endif
}
// Where the sun comes through a broken roof and how many square metres of it
// reach the ground. A few rays a frame, or all at once after a jump.
static float sunSum[2][5];static int sunTurn;
static void findSun(bool jump){
 using namespace hollows;float h=(player.hour-6)*PI/12,s[3]={cos(h),.7846f*(float)sin(h),.62f*(float)sin(h)};static float was[3];static U age=~0u;
 if(absf(s[0]-was[0])+absf(s[1]-was[1])>.02f||age!=built){jump=true;age=built;memcpy(was,s,sizeof s);}else jump=false;
 int i=sunTurn&1,rays=jump?400:10;sunTurn++;
 for(int both=0;both<(jump?2:1);both++,i^=1){
  if(len(player.x-site[i].x,player.z-site[i].z)>420)continue;float* q=sunSum[i];if(jump)memset(q,0,20);else for(int k=0;k<5;k++)q[k]*=.97f;
  if(s[1]>.04f)for(int r=0;r<rays;r++){static RNG g{991};auto& f=shafts[i][int(g.next()*shafts[i].size())%shafts[i].size()];float X0=(g.next()*2-1)*1.5f*mx(f.ru,f.rt);
   float y=mn(f.y1,extent[i].y1-1),u=f.u+X0,t=f.t+f.lean*(y-f.y0)+(g.next()*2-1)*1.5f*mx(f.ru,f.rt);{float L0=ground(site[i].x+u,site[i].z-t)-site[i].base+.4f;y=mn(y,L0+1);}
   q[4]++;float A=9*sq(mx(f.ru,f.rt))*s[1];bool first=true;
   for(int k=0;k<140;k++){auto d=stand(site[i].x+u,site[i].z-t,site[i].base+y);float Y=site[i].base+y;if(Y<d.floor||Y>d.roof){if(!first&&d.under){q[0]+=u*A;q[1]+=y*A;q[2]+=t*A;q[3]+=A;}break;}
    first=false;u-=s[0]*.45f;y-=s[1]*.45f;t+=s[2]*.45f;}}
  float* o=pool_+4*i;float w=mx(q[3],1e-4f);if(q[3]>1){o[0]=site[i].x+q[0]/w;o[1]=site[i].base+q[1]/w;o[2]=site[i].z-q[2]/w;}
  float want=q[4]>0?q[3]/q[4]:0;o[3]=jump?want:o[3]+(want-o[3])*.05f;}
}
static std::vector<GLsizei> drawN_;static std::vector<const void*> drawAt_;
// pass 2: into shadow cascade `box` metres wide.
static void draw(int pass,float box=0){
 auto&p=player;float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch)*(pass==1?-1:1),vf=lensNow()*(pass==1?1.14f:1.f)*1.05f,hf=vf*width/height;if(viewRoll!=0)vf=hf=len(vf,hf);
 float E[3]={p.x,pass==1?2*mirrorHeight-eyeHeight:eyeHeight,p.z},F[3]={b*e,f,-a*e},S[3]={a,0,b},T[3]={-b*f,e,a*f};if(pass==1)for(float&v:T)v=v;
 bool set=false;
 for(int i=0;i<2;i++){
  auto s=hollows::site[i];auto&x=hollows::extent[i];float dx=mx(0,absf(p.x-s.x-.5f*(x.u0+x.u1))-.5f*(x.u1-x.u0)),dz=mx(0,absf(s.z-p.z-.5f*(x.t0+x.t1))-.5f*(x.t1-x.t0)),range=len(dx,dz);
  if(range>(pass==2?box*1.7f:2900))continue;
  // Full detail within a stone's throw, half of it beyond, and an outline
  // across the lake. Each overlaps the next, so no seam ever opens.
  bool distant=range>(pass==1?60:150);
  for(int lod=distant?2:pass==1?1:0;lod<(distant?3:2);lod++){auto&m=lod==2?hollows::far_[i]:lod?hollows::middle[i]:hollows::near_[i];
  drawN_.clear();drawAt_.clear();
  for(auto&c:m.chunk){
   float C[3],h[3];for(int k=0;k<3;k++){C[k]=.5f*(c.lo[k]+c.hi[k])-E[k];h[k]=.5f*(c.hi[k]-c.lo[k]);}
   float gone=len(mx(0,absf(C[0])-h[0]),mx(0,absf(C[2])-h[2]));if(lod==0&&gone>(pass==2?20:40))continue;if(lod==1&&pass!=1&&gone<(pass==2?14:31))continue;
   if(pass==2){if(len(C[0],C[2])>box*1.8f+h[0]+26)continue;}
   else{
    auto dot=[&](const float* n){return n[0]*C[0]+n[1]*C[1]+n[2]*C[2];};auto ext=[&](const float* n){return absf(n[0])*h[0]+absf(n[1])*h[1]+absf(n[2])*h[2];};
    if(dot(F)+ext(F)<0)continue;bool out=false;
    for(int k=0;k<4&&!out;k++){float n[3];for(int j=0;j<3;j++)n[j]=k<2?F[j]*hf+(k?1:-1)*S[j]:F[j]*vf+(k==3?1:-1)*T[j];out=dot(n)+ext(n)<0;}
    if(out||(pass==1&&c.hi[1]<mirrorHeight-.3f))continue;
   }
   drawN_.push_back(c.count);drawAt_.push_back((const void*)(size_t(c.first)*sizeof(U)));
  }
  if(drawN_.empty())continue;if(!set){use(vaultProgram);set=true;}
  glBindVertexArray(vao[i+(lod==2?2:lod?4:0)]);glMultiDrawElements(GL_TRIANGLES,drawN_.data(),GL_UNSIGNED_INT,drawAt_.data(),(GLsizei)drawN_.size());}
 }
}
}
