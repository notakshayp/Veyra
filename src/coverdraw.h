#pragma once
// Uploads and draws what cover.h grows. Texture unit 48 holds the painted
// plant atlas. Included by render.h after its shared drawing functions.
namespace cover{
static U vao[All],vbo[All],ebo[All],ibo[All],atlasT;
static float seenX=1e5f,seenZ=1e5f,seenYaw=1e5f,seenPitch=1e5f;static int seenLevel=-1;
static U build(const char* frag,bool later=false){U p=program(cover_vert,(std::string(later?"#define DEFER\n":"")+frag).c_str());glUniform1i(glGetUniformLocation(p,"coverTex"),48);return p;}
static void init(){
 makeMeshes();paintAtlas();
 programs[0]=build(blade_frag);programs[1]=build(cover_frag);programs[2]=build(stone_frag);
 // The same three for the main view, where the light comes later.
 programs[3]=build(blade_frag,true);programs[4]=build(cover_frag,true);programs[5]=build(stone_frag,true);
 glGenVertexArrays(All,vao);glGenBuffers(All,vbo);glGenBuffers(All,ebo);glGenBuffers(All,ibo);
 for(int m=0;m<All;m++){
  glBindVertexArray(vao[m]);glBindBuffer(GL_ARRAY_BUFFER,vbo[m]);glBufferData(GL_ARRAY_BUFFER,models[m].nv*sizeof(Vertex),models[m].v,GL_STATIC_DRAW);
  for(int i=0;i<3;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,i==2?2:3,GL_FLOAT,0,32,(void*)(long long)(12*i));}
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo[m]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,models[m].ni*2,models[m].ix,GL_STATIC_DRAW);
  glBindBuffer(GL_ARRAY_BUFFER,ibo[m]);
  for(int i=3;i<5;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,0,32,(void*)(long long)(16*(i-3)));glVertexAttribDivisor(i,1);}
 }
 glBindVertexArray(0);
 glGenTextures(1,&atlasT);glActiveTexture(GL_TEXTURE0+48);glBindTexture(GL_TEXTURE_2D,atlasT);
 unsigned char* pic=paint;int w=AW,h=AH;constexpr int top=7;
 for(int l=0;l<=top;l++){
  glTexImage2D(GL_TEXTURE_2D,l,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pic);
  if(l==top)break;
  auto next=shrinkAtlas(pic,w,h,l+1);if(pic!=paint)free(pic);pic=next;w/=2;h/=2;
 }
 if(pic!=paint)free(pic);free(paint);paint=nullptr;
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,top);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexParameterf(GL_TEXTURE_2D,0x84FE,4.f);
 glActiveTexture(GL_TEXTURE0);
}
// A new island or a new quality level replants everything.
static void replant(){newSeason();seenX=1e5f;}
// Boots, hands and the body itself press plants aside.
static float activeTread[8][4];
static int treadCount;
static void footsteps(){
 static float prints[8][4]={};static int n,last=-1;
 auto& p=player;bool dry=waterAt(p.x,p.z)-ground(p.x,p.z)<.3f;
 if(foot!=last&&dry&&!menu&&!showMap){
  float s=(foot&1)?-.11f:.11f;
  prints[n][0]=p.x+cos(p.yaw)*s+sin(p.yaw)*.12f;prints[n][1]=p.z+sin(p.yaw)*s-cos(p.yaw)*.12f;prints[n][2]=elapsed;prints[n][3]=1;
  n=(n+1)%7;last=foot;
 }
 prints[7][0]=p.x;prints[7][1]=p.z;prints[7][2]=elapsed;prints[7][3]=dry?.75f:0; // where the walker stands
 // Footprint recovery depends on time alone. Evaluate it once per footfall.
 memset(activeTread,0,sizeof activeTread);treadCount=0;
 for(auto &w:prints){
  float age=elapsed-w[2];
  if(w[3]<.01f||age>3.4f)continue;
  float hold=age<.45f?1.f:expf(-(age-.45f)*1.35f)*(1-.12f*sinf((age-.45f)*7));
  float* q=activeTread[treadCount++];q[0]=w[0];q[1]=w[1];q[3]=w[3]*hold;
 }
 for(U id:programs){glUseProgram(id);glUniform4fv(glGetUniformLocation(id,"tread[0]"),8,activeTread[0]);}
}
// Lawn buckets include several metres behind the eye to absorb movement
// between gathers. Only the main pass draws blades. Compact those four
// streams every frame, keeping the gather order and the original LOD.
static bool blades(int m){return m==Blade||m==BladeLow||m==BladeMid||m==BladeFar;}
static int visible[All];
static void uploadBlades(){
 auto& p=player;
 float a=cosf(p.yaw),b=sinf(p.yaw),vf=lensNow()*1.02f;
 // Project the rolled frustum's four corners onto the ground. If any
 // ray points behind us, keep the entire gather as before.
 float wide=vf*width/height,cr=absf(cosf(viewRoll)),sr=absf(sinf(viewRoll));
 float depth=cosf(p.pitch)-absf(sinf(p.pitch))*(vf*cr+wide*sr);
 bool wedge=depth>.03f&&rotorWash[3]<=.002f&&p.wind>=0&&p.wind<=1.f;
 float hf=(wide*cr+vf*sr)/mx(.03f,depth),edge=len(1,hf);
 float pixel=1.1f*vf/mx(1,rh);
 static std::vector<Instance> inView;
 for(int m:{Blade,BladeLow,BladeMid,BladeFar}){
  inView.clear();
  for(int i=0;i<held[m];i++){
   const auto& v=bucket[m][i];
   float x=v.x-p.x,z=v.z-p.z,d2=x*x+z*z;
#ifdef COUNTING
   if(strchr(trial::skip,'G')){inView.push_back(v);continue;}
#endif
   if(d2>sq(v.ao+.002f))continue;
   // parting() can reach .62 m from a step and roots scatter by .30 m.
   int touches=0;
   if(d2<sq(14.32f))for(int j=0;j<treadCount;j++){
    auto& q=activeTread[j];
    if(sq(q[0]-v.x)+sq(q[1]-v.z)<sq(.94f))touches++;
   }
   if(wedge){
    // A stalk is at most 1.87 s tall. Allow wind, arch and broken tips,
    // plus .85 times its height for each step that could push the root.
    float r=.39f+v.s*(8.4f+1.65f*touches)+pixel*v.ao;
    float ahead=b*x-a*z;
    if(ahead < -r||absf(a*x+b*z)>ahead*hf+edge*r)continue;
   }
   inView.push_back(v);
   // The sign of the reach in the upload flags untouched clumps only.
   if(!touches)inView.back().ao=-v.ao;
  }
  visible[m]=int(inView.size());
  if(visible[m]){glBindBuffer(GL_ARRAY_BUFFER,ibo[m]);glBufferData(GL_ARRAY_BUFFER,visible[m]*sizeof(Instance),inView.data(),GL_DYNAMIC_DRAW);}
 }
}
static void update(){
 auto& p=player;
 if(seenLevel!=p.quality){seenLevel=p.quality;replant();}
 float gone=len(p.x-seenX,p.z-seenZ);bool moved=gone>3.8f;if(gone>40)sowHere();
 if(moved||absf(p.yaw-seenYaw)>.11f||absf(p.pitch-seenPitch)>.11f){
  seenX=p.x;seenZ=p.z;seenYaw=p.yaw;seenPitch=p.pitch;
  gather(float(width)/height);
  surf::rocks();
  for(int m=0;m<All;m++)if(held[m]&&!blades(m)){glBindBuffer(GL_ARRAY_BUFFER,ibo[m]);glBufferData(GL_ARRAY_BUFFER,held[m]*sizeof(Instance),bucket[m],GL_DYNAMIC_DRAW);}
 }
 sowAhead();footsteps();uploadBlades();
}
#ifdef COUNTING
static size_t drawnTris[2][All];
#endif
static void batch(int program,int from,int to){
 bool ready=false;
 for(int m=from;m<=to;m++)if(held[m]){
  int count=blades(m)?visible[m]:held[m];if(!count)continue;
  if(comicWanted>0&&(m<=BladeLow||m==BladeMid||m==BladeFar||m==Litter))continue; // nobody draws every blade
#ifdef COUNTING
  const char* skip=trial::skip;if(skip&&(((m==Fern||m==FernFar)&&strchr(skip,'f'))||((m<=BladeLow||m==BladeMid||m==BladeFar)&&strchr(skip,'b'))||(m==Tuft&&strchr(skip,'t'))||(m==Litter&&strchr(skip,'l'))||((m==Dome||m==DomeFar||m==Shrub||m==Sprig)&&strchr(skip,'d'))||(m>=Stick&&m<Meshes&&strchr(skip,'s'))))continue;
#endif
  U id=programs[program+(passId==0?3:0)];if(!ready){use(id);ready=true;}
  glUniform1i(glGetUniformLocation(id,"mesh"),actsAs(m));glBindVertexArray(vao[m]);
#ifdef COUNTING
  drawnTris[passId==0?0:1][m]+=models[m].ni/3*count;
#endif
  glDrawElementsInstanced(GL_TRIANGLES,models[m].ni,GL_UNSIGNED_SHORT,0,count);
 }
}
// Solids and grass first: they hide much of the ground and the leaf cards.
static void draw(int pass){
 if(pass==1){batch(2,Log,Meshes-1);batch(2,Deadfall,Deadfall);batch(2,LogFar,DeadfallFar);batch(1,Shrub,Shrub);return;}
 batch(2,Stick,Meshes-1);batch(2,Deadfall,DeadfallFar);batch(0,Blade,BladeLow);batch(0,BladeMid,BladeFar);batch(1,Tuft,Litter);batch(1,DomeFar,FernFar);
}
static void cast(int cascade){
 if(cascade>1)return;
 batch(2,cascade?Log:Stick,Meshes-1);batch(2,Deadfall,Deadfall);batch(2,LogFar,DeadfallFar);if(!cascade)batch(2,Wrack,Wrack);batch(1,cascade?Shrub:Fern,Shrub);if(!cascade)batch(1,DomeFar,FernFar); // a fern keeps its shadow when its model is simplified
}
}
