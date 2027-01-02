#pragma once
// The weapon has a layer of its own, as sharp as the window: first what the
// shots threw about, tested against the depth of the world, then arms and
// weapon with a small shadow map of their own, then the mark in the sight.
#ifdef __APPLE__
#include <ImageIO/ImageIO.h>
#endif
namespace armed{
static U gas[4],paperAtlas=0,inkAtlas=0,armP,sparkP,markP,va,vb,ib,fxVA,fxVB,emptyVA,skin[12][2],layerT,layerF,layerD,sunT,sunF;static int layerW=0,layerH=0;static int caseFirst=0,caseN=0;constexpr int unitA=60,unitN=61,unitSun=63,unitLayer=64,sunSide=1024;
struct Picture {int w=0,h=0;std::vector<unsigned char> px;};
static bool decode(const std::string&file,Picture&out,bool cut=false){
#ifdef __APPLE__
 CFURLRef u=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)file.c_str(),file.size(),false);CGImageSourceRef s=u?CGImageSourceCreateWithURL(u,nullptr):nullptr;if(u)CFRelease(u);CGImageRef im=s?CGImageSourceCreateImageAtIndex(s,0,nullptr):nullptr;if(s)CFRelease(s);if(!im)return false;
 int w=out.w=(int)CGImageGetWidth(im),h=out.h=(int)CGImageGetHeight(im);auto& px=out.px;px.resize(size_t(w)*h*4);CGColorSpaceRef c=CGImageGetColorSpace(im);CGColorSpaceRef d=c&&CGColorSpaceGetModel(c)==kCGColorSpaceModelRGB?CGColorSpaceRetain(c):CGColorSpaceCreateDeviceRGB();
 CGContextRef x=CGBitmapContextCreate(px.data(),w,h,8,size_t(w)*4,d,(CGBitmapInfo)(cut?kCGImageAlphaPremultipliedLast:kCGImageAlphaNoneSkipLast));CGColorSpaceRelease(d);if(!x){CGImageRelease(im);return false;}CGContextSetBlendMode(x,kCGBlendModeCopy);CGContextDrawImage(x,CGRectMake(0,0,w,h),im);CGContextRelease(x);CGImageRelease(im); // first row is the top, as the models count it
 return true;
#else
 (void)file;(void)out;(void)cut;return false;
#endif
}
static void uploadPicture(const Picture&img,U&t){
 glGenTextures(1,&t);glActiveTexture(GL_TEXTURE0+unitA);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,img.w,img.h,0,GL_RGBA,GL_UNSIGNED_BYTE,img.px.data());glGenerateMipmap(GL_TEXTURE_2D);glTexParameterf(GL_TEXTURE_2D,0x84FE,4.f);glActiveTexture(GL_TEXTURE0);
}
static bool picture(const std::string&file,U&t,bool linear,bool cut=false){
 (void)linear;
 Picture img;if(!decode(file,img,cut))return false;
 uploadPicture(img,t);return true;
}
// Both weapon shaders reconstruct the normal Z from XY. Store roughness
// and metalness in BA before building the mip chain. No resampling or
// additional compression. Soldier and infected atlases have their own layout.
static bool packWeapon(Picture&normal,const Picture&material){
 if(normal.w!=material.w||normal.h!=material.h||normal.px.size()!=material.px.size())return false;
 for(size_t i=0;i<normal.px.size();i+=4){
  normal.px[i+2]=material.px[i];normal.px[i+3]=material.px[i+1];
 }
 return true;
}
static bool weaponMaps(const std::string&stem,U(&pair)[2]){
 if(!picture(stem+"_a.jpg",pair[0],false))return false;
 Picture normal,material;
 if(!decode(stem+"_n.jpg",normal)||!decode(stem+"_m.jpg",material)||!packWeapon(normal,material))return false;
 uploadPicture(normal,pair[1]);return true;
}
namespace man{
static U prog,va_,vb_,ib_,own[8][2];static bool shadeLate=false;
static bool packed(const std::string&file,U&t,int unit){
#ifdef VEYRA_RAKT
 FILE*f=fopen(file.c_str(),"rb");if(!f)return false;unsigned h[4];std::vector<unsigned char> d;bool ok=fread(h,16,1,f)==1&&!memcmp(h,"PIC1",4)&&h[1]<=4096&&h[2]<=4096&&h[3]<=12;if(ok){fseek(f,0,SEEK_END);long n=ftell(f)-16;fseek(f,16,SEEK_SET);d.resize(n>0?n:0);ok=fread(d.data(),1,d.size(),f)==d.size();}fclose(f);if(!ok)return false;
 glGenTextures(1,&t);glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameterf(GL_TEXTURE_2D,0x84FE,4.f);
 ok=gpu::packed(GL_TEXTURE_2D,h[1],h[2],h[3],d.data(),d.size());glActiveTexture(GL_TEXTURE0);return ok;
#elif defined(FIELD_TEST)
 // macOS OpenGL does not expose the ASTC format used by Metal.
 std::string path="build/gl-preview/"+file.substr(file.find_last_of('/')+1)+".bgra";
 FILE*f=fopen(path.c_str(),"rb");if(!f)return false;
 U dim[2];bool ok=fread(dim,4,2,f)==2&&dim[0]&&dim[1]&&dim[0]<=4096&&dim[1]<=4096;
 std::vector<unsigned char> raw(ok?size_t(dim[0])*dim[1]*4:0);
 ok=ok&&fread(raw.data(),1,raw.size(),f)==raw.size();fclose(f);if(!ok)return false;
 glGenTextures(1,&t);glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,dim[0],dim[1],0,GL_BGRA,GL_UNSIGNED_BYTE,raw.data());
 glGenerateMipmap(GL_TEXTURE_2D);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glActiveTexture(GL_TEXTURE0);return true;
#else
 (void)file;(void)t;(void)unit;return false;
#endif
}
static void layout_(){for(int i=0;i<6;i++)glEnableVertexAttribArray(i);glVertexAttribPointer(0,3,GL_FLOAT,0,36,(void*)0);glVertexAttribPointer(1,4,GL_BYTE,1,36,(void*)12);glVertexAttribPointer(2,4,GL_BYTE,1,36,(void*)16);glVertexAttribPointer(3,2,GL_FLOAT,0,36,(void*)20);glVertexAttribPointer(4,4,GL_UNSIGNED_BYTE,1,36,(void*)28);glVertexAttribPointer(5,4,GL_UNSIGNED_BYTE,1,36,(void*)32);}
static void load(const std::string&dir){
 if(ready||!read(dir))return;for(int k=0;k<8;k++)if(!packed(dir+"/m"+std::to_string(k)+"_a.pic",own[k][0],unitA)||!packed(dir+"/m"+std::to_string(k)+"_n.pic",own[k][1],unitN))return;
 prog=program(man_vert,man_frag);glGenVertexArrays(1,&va_);glBindVertexArray(va_);glGenBuffers(1,&vb_);glBindBuffer(GL_ARRAY_BUFFER,vb_);glBufferData(GL_ARRAY_BUFFER,vtx.size()*sizeof(Vert),vtx.data(),GL_STATIC_DRAW);glGenBuffers(1,&ib_);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*4,idx.data(),GL_STATIC_DRAW);layout_();
 std::vector<Vert>().swap(vtx);std::vector<unsigned>().swap(idx);ready=true;}
// pass 0 is the world, 1 its mirror, 2 a shadow. In the player's own view only
// the trunk and legs are drawn here: the arms and the weapon have their layer.
static void drawActor(const Actor& actor,int now,int pass,bool all,const Winch* lift_=nullptr){
 if(lift_&&lift_->inside)return;
 V3 anchor_=actor.anchor,was_=actor.anchorWas;
 // Leave room for the lens in the first-person proxy. Move both samples
 // for the velocity buffer, leaving the shadow, reflection and real feet alone.
 if(!all){
  static V3 lastRoom{};
  float room=.30f+.09f*sm(.05f,1.02f,-player.pitch);
  V3 back={-sinf(player.yaw)*room,0,cosf(player.yaw)*room};
  anchor_=anchor_+back;was_=was_+(light::fresh?back:lastRoom);lastRoom=back;
 }
 if(lift_){anchor_=anchor_+lift_->offset;was_=was_+lift_->previous;}
 use(prog);glUniform1i(glGetUniformLocation(prog,"skinA"),unitA);glUniform1i(glGetUniformLocation(prog,"skinN"),unitN);glUniform4f(glGetUniformLocation(prog,"stood"),anchor_.x,anchor_.y,anchor_.z,shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),was_.x,was_.y,was_.z,0);
 if(pass==1)glEnable(GL_CLIP_DISTANCE0);
 glUniform4fv(glGetUniformLocation(prog,"body[0]"),Bones*3,actor.mats);glUniform4fv(glGetUniformLocation(prog,"bodyWas[0]"),Bones*3,actor.matsWas);glBindVertexArray(va_);
 for(auto&p:pieces_){if(p.group>2?all||p.group!=3:p.group!=1&&!all)continue;glUniform4f(glGetUniformLocation(prog,"manIs"),p.mat==8?2:0,p.mat>=6&&p.mat<8,p.mat+1,all?0:1);if(pass!=2&&p.mat<8)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,own[p.mat][j]);}glDrawElements(GL_TRIANGLES,p.ni,GL_UNSIGNED_INT,(void*)(size_t(p.first)*4));}
 if(all&&now>=0){glUniform4fv(glGetUniformLocation(prog,"body[0]"),24,actor.gunMats);glUniform4fv(glGetUniformLocation(prog,"bodyWas[0]"),24,actor.gunWas);glBindVertexArray(va);glUniform4f(glGetUniformLocation(prog,"manIs"),1,0,0,0);
  const V3 ink=signalPaint[actor.ink&3];glUniform4f(glGetUniformLocation(prog,"ownInk"),ink.x,ink.y,ink.z,0);
  for(auto&p:parts){if(!strcmp(p.name,"rifle.arms")||!(actor.sig.held&&now==1?signalPart(p.name,actor.sig):!strncmp(p.name,guns[now].parts,strlen(guns[now].parts))))continue;if(pass!=2)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,skin[p.mat][j]);}glDrawElements(GL_TRIANGLES,p.ni,GL_UNSIGNED_INT,(void*)(size_t(p.first)*4));}}
 glActiveTexture(GL_TEXTURE0);if(pass==1)glDisable(GL_CLIP_DISTANCE0);
}
static void draw(int pass){
 if(pass==2)shadeLate=false;
 if(!ready||!loaded)return;
#ifdef VEYRA_SQUAD
 for(auto& c:squadmates)if(c.visible&&c.actor.placed)drawActor(c.actor,c.weapon,pass,true,&winch[&c-squadmates]);
#endif
 for(auto& c:corpses)if(c.here&&size(c.at-V3{player.x,c.at.y,player.z})<120){drawActor(c.body,-1,pass,true);drawActor(c.part,-1,pass,true);}
 if(on&&placed&&(photo||wanted())&&(!raid::riding||pass>0))drawActor(local,now,pass,pass>0||whole||views::external||photo||(raid::droneOn&&!raid::riding),&winch[4]);
}
// His shadow is drawn anew every frame while he moves and it lies in view; the
// rest of the time every second frame will do, as for everything else.
static bool halfShade=false;
static bool casts(){if(halfShade||!on||!ready||!placed||photo||!wanted()||len(vel.x,vel.z)<.5f)return false;const float*l=light::sunDir;float m=len(l[0],l[2]);if(l[1]<.04f||player.cloud>.9f)return false;return whole||views::external||raid::droneOn||player.pitch<-.62f||(-(l[0]*sin(player.yaw)-l[2]*cos(player.yaw))/mx(m,.01f))>.25f;}
// A weapon that nobody holds, hung up in the world.
static void hang(int w,Pose P,int pass){if(!ready||!loaded)return;use(prog);glUniform1i(glGetUniformLocation(prog,"skinA"),unitA);glUniform1i(glGetUniformLocation(prog,"skinN"),unitN);V3 a{fl(P.p.x*4)*.25f,0,fl(P.p.z*4)*.25f};glUniform4f(glGetUniformLocation(prog,"stood"),a.x,a.y,a.z,0);glUniform4f(glGetUniformLocation(prog,"stoodWas"),a.x,a.y,a.z,0);if(pass==1)glEnable(GL_CLIP_DISTANCE0);
 static float m[8*12];Pose rest_[52];rigs[w].sample(guns[w].idle.a,rest_);P.p=P.p-a;for(int g=0;g<8;g++){Pose q=P*rest_[0].back()*rest_[g];put(m+g*12,q.q,q.p,{0,0,0});}glUniform4fv(glGetUniformLocation(prog,"body[0]"),24,m);glUniform4fv(glGetUniformLocation(prog,"bodyWas[0]"),24,m);glBindVertexArray(va);glUniform4f(glGetUniformLocation(prog,"manIs"),1,0,0,0);
 for(auto&p:parts){if(!strcmp(p.name,"rifle.arms")||strncmp(p.name,guns[w].parts,strlen(guns[w].parts)))continue;if(pass!=2)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,skin[p.mat][j]);}glDrawElements(GL_TRIANGLES,p.ni,GL_UNSIGNED_INT,(void*)(size_t(p.first)*4));}glActiveTexture(GL_TEXTURE0);if(pass==1)glDisable(GL_CLIP_DISTANCE0);}
static U program_(){return ready?prog:~0u;}
static void after(){
 shadeLate=true;local.remember();for(auto& c:corpses)if(c.here){c.body.remember();c.part.remember();}
#ifdef VEYRA_SQUAD
 for(auto& c:squadmates)if(c.visible)c.actor.remember();
#endif
} // this frame becomes the last one
}
static void shell(){ // a spent case, turned on a lathe, sixteen times over
 const float prof[][2]={{-.0225f,0},{-.0225f,.0046f},{-.0213f,.0048f},{-.0208f,.0041f},{-.0198f,.0041f},{-.0192f,.0048f},{.0120f,.0045f},{.0165f,.0032f},{.0225f,.0031f},{.0225f,.0025f},{.0060f,.0025f}};const int S=14,R=11;caseFirst=(int)index_.size();
 // Duplicate rings at the rim and shoulder so the end cap normal never
 // bleeds down the cylindrical wall. Keep a smooth tangent around each ring.
 for(int c=0;c<16;c++)for(int k=0;k+1<R;k++){
  unsigned base=unsigned(verts.size());
  float dz=prof[k+1][0]-prof[k][0],dr=prof[k+1][1]-prof[k][1];
  for(int end=0;end<2;end++)for(int i=0;i<S;i++){
   float a=TAU*i/S,x=cosf(a),y=sinf(a);
   V3 m=unit({x*dz,y*dz,-dr});const auto& ring=prof[k+end];
   Vert v{};v.x=ring[1]*x;v.y=ring[1]*y;v.z=ring[0];
   v.n[0]=(signed char)(127*m.x);v.n[1]=(signed char)(127*m.y);v.n[2]=(signed char)(127*m.z);v.n[3]=127;
   v.t[0]=(signed char)(-127*y);v.t[1]=(signed char)(127*x);v.t[3]=127;
   v.bone[0]=c;v.share[0]=255;verts.push_back(v);
  }
  for(unsigned i=0;i<S;i++){
   unsigned a=base+i,b=base+(i+1)%S;
   for(unsigned q:{a,b,a+S,b,b+S,a+S})index_.push_back(q);
  }
 }
 caseN=(int)index_.size()-caseFirst;}
static void load(const std::string&dir){
 if(loaded||!loadKit(dir))return;shell();man::load(dir);picture(dir+"/field-paper.png",paperAtlas,false,true);picture(dir+"/field-ink.png",inkAtlas,false);{const char*b[]={"/gas-lick.png","/gas-billow.png","/gas-burst.png","/gas-smoke.png"};for(int i=0;i<4;i++)if(!picture(dir+b[i],gas[i],true))return;} // solved once by tools/fluid.cpp
 for(int k=0;k<11;k++){if((k==6&&man::ready)||k==7||(k>7&&!there(k-6)))continue;if(!weaponMaps(dir+"/s"+std::to_string(k),skin[k]))return;}
 armP=program(arm_vert,arm_frag);sparkP=program(spark_vert,spark_frag);markP=program(quad_vert,reticle_frag);
 glGenVertexArrays(1,&va);glBindVertexArray(va);glGenBuffers(1,&vb);glBindBuffer(GL_ARRAY_BUFFER,vb);glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vert),verts.data(),GL_STATIC_DRAW);glGenBuffers(1,&ib);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,index_.size()*4,index_.data(),GL_STATIC_DRAW);
 for(int i=0;i<6;i++)glEnableVertexAttribArray(i);glVertexAttribPointer(0,3,GL_FLOAT,0,36,(void*)0);glVertexAttribPointer(1,4,GL_BYTE,1,36,(void*)12);glVertexAttribPointer(2,4,GL_BYTE,1,36,(void*)16);glVertexAttribPointer(3,2,GL_FLOAT,0,36,(void*)20);glVertexAttribPointer(4,4,GL_UNSIGNED_BYTE,1,36,(void*)28);glVertexAttribPointer(5,4,GL_UNSIGNED_BYTE,1,36,(void*)32);
 glGenVertexArrays(1,&fxVA);glBindVertexArray(fxVA);glGenBuffers(1,&fxVB);glBindBuffer(GL_ARRAY_BUFFER,fxVB);for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,0,64,(void*)(size_t)(i*16));glVertexAttribDivisor(i,1);}
 glGenTextures(1,&sunT);glGenFramebuffers(1,&sunF);glActiveTexture(GL_TEXTURE0+unitSun);glBindTexture(GL_TEXTURE_2D,sunT);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,sunSide,sunSide,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,0);glBindFramebuffer(GL_FRAMEBUFFER,sunF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,sunT,0);glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
 
#ifdef VEYRA_RAKT
 for(auto&k:skin)for(U t:k)if(t)gpu::upload(gpu::texs[t]); // now, not in the middle of the first drawing
#endif
 glGenTextures(1,&layerT);glGenFramebuffers(1,&layerF);glGenRenderbuffers(1,&layerD);glActiveTexture(GL_TEXTURE0);loaded=true;}
static void size_(int w,int h){if(w==layerW&&h==layerH)return;layerW=w;layerH=h;glActiveTexture(GL_TEXTURE0+unitLayer);glBindTexture(GL_TEXTURE_2D,layerT);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_LINEAR);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,0);glBindFramebuffer(GL_FRAMEBUFFER,layerF);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,layerT,0);glBindRenderbuffer(GL_RENDERBUFFER,layerD);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,layerD);glActiveTexture(GL_TEXTURE0);
#ifdef VEYRA_RAKT
 gpu::fbs[layerF].smooth=4;
#endif
 if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not prepare the weapon layer.");}
static V3 flarePlace;static float flareW=0;static int flareHue=0; // the brightest flare up there
static V3 glowPlace;static float glowW=0; // a standing light: the ruby's, or the lantern's
struct SkyEye {float x,y,z,w;};static SkyEye storm{},stormNow{};static V3 firePlace;static float fireW=0;static bool fireCold=false; // a burning body or patch of ground
static void uniforms(U id){
#ifdef COUNTING
 if(strstr(trial::off,"storm"))storm.w=0;
#endif
 glUniform4f(glGetUniformLocation(id,"stormEye"),storm.x,storm.y,storm.z,storm.w);bool shot_=on&&flashNow>.02f&&glowW<700; /* under the landing light a muzzle flash adds nothing */bool fire_=!shot_&&fireW>.06f,bolt_=!shot_&&!fire_&&stormNow.x>.02f&&len(stormNow.y-player.x,stormNow.w-player.z)<90&&glowW<=0,sky_=!shot_&&!fire_&&!bolt_&&flareW>.02f;V3 f=shot_?flashPlace:fire_?firePlace:bolt_?V3{stormNow.y,stormNow.z+9,stormNow.w}:sky_?flarePlace:glowPlace;glUniform4f(glGetUniformLocation(id,"stormNow"),stormNow.x,stormNow.y,stormNow.z,stormNow.w);glUniform4f(glGetUniformLocation(id,"flashAt"),f.x,f.y,f.z,shot_?flashNow*(now==3?8.4f:side()?4.6f:now==flame?5.f+12.f*sm(17.6f,19.4f,player.hour):6.5f):fire_?-((fireCold?200:100)+fireW*1.6f):bolt_?-stormNow.x*26:sky_?-(300+100*flareHue+mn(99.f,flareW*92)):-glowW);}
static bool curtain=false,layered_=false; // curtain: nobody's hands belong in this picture
static bool shown(){return on&&loaded&&!photo&&!photoHold&&!man::whole&&!views::external&&(!raid::droneOn||raid::riding)&&!curtain;}static bool layered(){return shown()||(layered_&&loaded);}
} // armed
#include "cable.h"
namespace raid {static void buildCables();}
namespace armed {
static void pieces(){
 cable::drawBody();cable::render();
 if(!shown())return;
 auto one=[&](int mat,int first,int n,int bone){glUniform4f(glGetUniformLocation(armP,"armLens"),armZoom()*width/height,armZoom(),passId==2?1:0,bone);glUniform1i(glGetUniformLocation(armP,"cloth"),mat==6?1:mat==7?2:0);
  if(passId!=2&&mat!=7)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,skin[mat][j]);}glDrawElements(GL_TRIANGLES,n,GL_UNSIGNED_INT,(void*)(size_t(first)*4));};
 if(man::ready&&man::placed){glUniform4fv(glGetUniformLocation(armP,"bones[0]"),man::Bones*3,man::viewMats);glUniform4f(glGetUniformLocation(armP,"armLens"),armZoom()*width/height,armZoom(),passId==2?1:0,0);glUniform1i(glGetUniformLocation(armP,"cloth"),3);glBindVertexArray(man::va_);
  for(auto&p:man::pieces_)if(p.group==2||p.group==4){glUniform1i(glGetUniformLocation(armP,"cloth"),p.mat==5?4:3);if(passId!=2)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,man::own[p.mat][j]);}glDrawElements(GL_TRIANGLES,p.ni,GL_UNSIGNED_INT,(void*)(size_t(p.first)*4));}
  glUniform4fv(glGetUniformLocation(armP,"bones[0]"),56*3,bones);glBindVertexArray(va);}
 if(!gunHidden_||!man::ready)for(auto&p:parts){bool arms=!strcmp(p.name,"rifle.arms"),own_=signal_.held&&now==1?signalPart(p.name,signal_):!strncmp(p.name,guns[now].parts,strlen(guns[now].parts));if(arms&&man::ready)continue;if(!arms&&!own_)continue;one(p.mat,p.first,p.ni,arms?rigs[now].find("L_arm")-6:0);}
}
static unsigned layersDrawn=0; // so that a test can tell the hands really reach the picture
static void draw(){ // after the world is resolved, before it is developed

#ifdef COUNTING
 if(strstr(trial::off,"gunall"))return;
#endif
 if(!layered())return;if(shown()&&man::ready&&!man::placed)man::step(.016f);{int w_=player.quality==extremeQuality&&!photoHold?rw:mn(width,photoHold?2560:player.quality==2?(ease<.72f?1728:2048):player.quality==1?(ease<.72f?1680:1920):1600);size_(w_,w_==rw?rh:int(w_*float(height)/width));}place();
 if(!emptyVA)glGenVertexArrays(1,&emptyVA);
 cable::rider=false;cable::vertices.clear();cable::elements.clear();
 if(sparks){raid::buildCables();cable::upload();}
 ++layersDrawn;
 // The sun's look at the weapon.
 auto&p=player;float h=(p.hour-6)*PI/12;V3 L{(float)cos(h),.7846f*(float)sin(h),.62f*(float)sin(h)};if(L.y<=-.06f)L=L*-1;L=unit(L);float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);V3 fr{b*e,f,-a*e},sd{a,0,b},u{-b*f,e,a*f};V3 l=unit({dot(L,sd),dot(L,u),-dot(L,fr)}),x=unit(cross(absf(l.y)<.9f?V3{0,1,0}:V3{1,0,0},l)),y=cross(l,x),c{.05f,-.16f,-.34f};const float R=.60f;
 float rows[3][4]={{x.x/R,x.y/R,x.z/R,-dot(x,c)/R},{y.x/R,y.y/R,y.z/R,-dot(y,c)/R},{-l.x/R,-l.y/R,-l.z/R,dot(l,c)/R}};int keepPass=(int)passId;
 auto common=[&]{use(armP);
  glUniform4f(glGetUniformLocation(armP,"contactView"),1.f/layerW,1.f/layerH,mx(crowding,retention),0);
  glUniform1f(glGetUniformLocation(armP,"canopyNear"),leaves);glUniform4f(glGetUniformLocation(armP,"marksOn"),stained,belief,runePower,now);
  // Project ink from the receiver bind frame, never from the screen.
  glUniform4fv(glGetUniformLocation(armP,"receiver[0]"),3,rigs[now].inv.data());
  glUniform4f(glGetUniformLocation(armP,"ownInk"),signalPaint[signalInk&3].x,signalPaint[signalInk&3].y,signalPaint[signalInk&3].z,0);
  glUniform4f(glGetUniformLocation(armP,"runeState"),clamp(float(rounds[now])/guns[now].mag),refill,runeFlash,waveBlocked?0.f:float(charge)/fullCharge);
  glUniform4f(glGetUniformLocation(armP,"runeTime"),waveGlow,sinf(elapsed*5),float(mastery),sinceShot);
  glUniform4fv(glGetUniformLocation(armP,"bones[0]"),56*3,bones);const char*nm[]={"sunX","sunY","sunZ"};for(int i=0;i<3;i++)glUniform4fv(glGetUniformLocation(armP,nm[i]),1,rows[i]);
  glUniform1i(glGetUniformLocation(armP,"skinA"),unitA);glUniform1i(glGetUniformLocation(armP,"skinN"),unitN);glUniform1i(glGetUniformLocation(armP,"armSun"),unitSun);V3 m=(root*pose[0]).at(boreTip());glUniform4f(glGetUniformLocation(armP,"kiln"),needle,boil,venting,elapsed);glUniform4f(glGetUniformLocation(armP,"flashHeld"),m.x,m.y,m.z,flashNow*(side()?9:now==3?18:13));};
 glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);
 
#ifdef COUNTING
 if(!strstr(trial::off,"gunsun"))
#endif
 {glBindFramebuffer(GL_FRAMEBUFFER,sunF);glViewport(0,0,sunSide,sunSide);glClear(GL_DEPTH_BUFFER_BIT);passId=2;common();glBindVertexArray(va);pieces();passId=0;}
 glBindFramebuffer(GL_FRAMEBUFFER,layerF);glViewport(0,0,layerW,layerH);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 // What the shots left in the world.
 static std::vector<float> fx;fx.clear();auto put=[&](const Bit&q){float life=q.age/mx(.001f,q.life),fadeA=q.kind==0||q.kind==12?mn(1,q.age*26)*(1-life*life):q.kind==8?1:q.kind==3?1:q.kind==4?(1-life)*(1-life):mn(1,(1-life)*3);if(q.kind==0&&q.length<0){
   float z=dot(q.p-eyeAt(),toWorld({0,0,-1}));
   // Do not rasterize a screen-sized translucent sheet as we pass through.
   if(z<=.12f||life>.93f)return;
   fadeA=sm(0,.034f,q.age)*sm(.93f,.25f,life)*sm(.12f,.38f,z);
  }
  if(q.fluid){
   float d=dot(q.p-eyeAt(),toWorld({0,0,-1}));
   if(d<.078f)return;
   fadeA*=sm(.078f,.24f,d);
  }
  V3 w=q.kind==3||q.kind==4||q.kind==12?q.n:q.v;if(q.kind==8){for(float v:{q.p.x,q.p.y,q.p.z,q.size,0.f,0.f,0.f,8.f,mn(1,q.r+life*(1-q.r)),q.turn*3.1f,q.g,q.a,q.turn,0.f,0.f,1.f})fx.push_back(v);return;}for(float v:{q.p.x,q.p.y,q.p.z,q.size,w.x,w.y,w.z,(float)q.material(),q.r,q.g,q.b,q.a*fadeA,q.turn,q.length,q.kind==0||q.kind==12?life:0.f,q.glow})fx.push_back(v);};
 if(stains)stains(fx);for(auto&q:marks)if(len(q.p.x-p.x,q.p.z-p.z)<60)put(q);{ // clouds from the far side to the near, then everything small and hot
  static std::vector<std::pair<float,const Bit*>> far_;far_.clear();V3 e=eyeAt();for(auto&q:bits)if(q.kind==0||q.kind==8||q.kind==12)far_.push_back({-dot(q.p-e,q.p-e),&q});std::sort(far_.begin(),far_.end());for(auto&q:far_)put(*q.second);}
 for(int pass=0;pass<2;pass++)for(auto&q:bits)if(q.kind!=0&&q.kind!=8&&q.kind!=12&&(q.glow>.5f)==(pass==1))put(q);if(sparks)sparks(fx);
 glActiveTexture(GL_TEXTURE0+16);glBindTexture(GL_TEXTURE_2D,light::depthT);glActiveTexture(GL_TEXTURE0);
 if(!fx.empty()){glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);use(sparkP);glUniform2f(glGetUniformLocation(sparkP,"sparkSize"),layerW,layerH);{const char*g[]={"gasLick","gasBillow","gasBurst","gasSmoke"};for(int i=0;i<4;i++){glActiveTexture(GL_TEXTURE0+72+i);glBindTexture(GL_TEXTURE_2D,gas[i]);glUniform1i(glGetUniformLocation(sparkP,g[i]),72+i);}glActiveTexture(GL_TEXTURE0);}glBindVertexArray(fxVA);glBindBuffer(GL_ARRAY_BUFFER,fxVB);glBufferData(GL_ARRAY_BUFFER,fx.size()*4,fx.data(),GL_STREAM_DRAW);glDrawArraysInstanced(GL_TRIANGLES,0,6,(int)fx.size()/16);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);}
 // Spent cases still in the air near the hands, then arms and weapon.
 {static float cb[56*12];memset(cb,0,sizeof cb);bool some=false;float k=armZoom()/lensNow();for(int i=0;i<16;i++){auto&s=cases[i];if(s.life<=0||s.lying)continue;V3 d=s.p-eyeAt();V3 v{dot(d,sd)*k,dot(d,u)*k,-dot(d,fr)};if(v.z>-.05f||v.z<-3.2f)continue;float hide=v.y<-1.1f?0:1,sc=(s.pistol?.36f:.47f)*hide;V3 ax[3]={s.q.turn({1,0,0}),s.q.turn({0,1,0}),s.q.turn({0,0,1})};for(int j=0;j<3;j++){V3 t=ax[j]*sc;if(j==2&&s.pistol)t=t*.62f;cb[i*12+j]=dot(t,sd);cb[i*12+4+j]=dot(t,u);cb[i*12+8+j]=-dot(t,fr);}cb[i*12+3]=v.x;cb[i*12+7]=v.y;cb[i*12+11]=v.z;some=true;}
  common();glBindVertexArray(va);if(some){glUniform4fv(glGetUniformLocation(armP,"bones[0]"),56*3,cb);glUniform4f(glGetUniformLocation(armP,"armLens"),armZoom()*width/height,armZoom(),0,0);glUniform1i(glGetUniformLocation(armP,"cloth"),2);glDrawElements(GL_TRIANGLES,caseN,GL_UNSIGNED_INT,(void*)(size_t(caseFirst)*4));glUniform4fv(glGetUniformLocation(armP,"bones[0]"),56*3,bones);}
  if(shown()||cable::rider||!cable::elements.empty())pieces();}
 if(now==0&&shown()&&!gunHidden_){ // the lit ring in the window of the sight
  Pose g=root*pose[0];V3 m=g.at({.0008f,.1525f,.200f}),r=g.q.turn({-.0148f,0,0}),up_=g.q.turn({0,.0118f,0}),w=unit(lerp(g.q.turn({0,0,1}),V3{tanf(cam::freeX)*armZoom()/lensNow(),tanf(cam::freeY)*armZoom()/lensNow(),-1},sm(.5f,.94f,aim)));float v[16]={m.x,m.y,m.z,0,r.x,r.y,r.z,0,up_.x,up_.y,up_.z,0,w.x,w.y,w.z,0};
  float day=mx(0,(float)sin(h));glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);use(markP);glUniform1f(glGetUniformLocation(markP,"contactView"),mx(crowding,retention));glUniform4fv(glGetUniformLocation(markP,"glassAt[0]"),4,v);glUniform4f(glGetUniformLocation(markP,"armLens"),armZoom()*width/height,armZoom(),0,0);glUniform4f(glGetUniformLocation(markP,"markIs"),mix(.8f,2.4f,day)*sm(.68f,.97f,aim),0,0,0);glBindVertexArray(quadVA);glDrawArrays(GL_TRIANGLES,0,3);glDisable(GL_BLEND);}
 passId=keepPass;glDisable(GL_DEPTH_TEST);glActiveTexture(GL_TEXTURE0+unitLayer);glBindTexture(GL_TEXTURE_2D,layerT);glActiveTexture(GL_TEXTURE0);}
}
static void armedUniforms(U id){armed::uniforms(id);}
