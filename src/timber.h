#pragma once
#include <string>
#include "crown_ranges.h"
#include "tree_fade.h"
// The forest on the GPU. Close trees draw every spray, trees past about
// 30 m are reliefs: the close model photographed at launch from sixteen
// sides with its colour, slopes and depth. The shader rebuilds the solid
// crown from those, so it turns, shades itself and overlaps its neighbours.
// The simplified boughs only cast shadows and fill the mirror.
// Units: 5 foliage, 24 bark, 25 crown colour, 26 crown slope and shade.
namespace timber{
#ifdef FIELD_TEST_SOFTWARE
constexpr int views=16,viewW=96,viewH=160,crownW=viewW*views,crownH=viewH*forms,over=1;
#else
constexpr int views=16,viewW=192,viewH=320,crownW=viewW*views,crownH=viewH*forms,over=2;
#endif
struct Site{float x,y,z,s,turn,tint,width,form,low,high,crowd,seed;};
static Site site[130000];static int planted;
static U barkT,crownT[2],va[2][forms],vb[2][forms],eb[2][forms],farVA,farVB,shadowB,quadE;
struct Batch{U ib;int first[2*forms],n[2*forms];};
static Batch seen,cast[2],activeModels[2];
static std::vector<Site> candidates;
static std::vector<int> retained[2];
static bool invalidModels[2];
#ifdef FIELD_TEST
static bool originalTrees;
#endif
inline float detailEnd(int q){return q==0?24.f:22.f+6.f*q;}
inline float modelEnd(int q){return q==0?92.f:78.f+27.f*q;}
static void skin(U id,U unit,int w,int h,unsigned char*a,int levels,int cw,int ch){
 static unsigned char next[atlasW*atlasH>crownW*crownH?atlasW*atlasH:crownW*crownH];
 static_assert(views*forms<=512,"one slot for each picture");float want[512];int cols=w/cw,rows=h/ch;
 for(int j=0;j<rows;j++)for(int i=0;i<cols;i++)want[j*cols+i]=covered(a,w,i*cw,j*ch,cw,ch,1);
 glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);
 for(int l=0;l<levels;l++){
  glTexImage2D(GL_TEXTURE_2D,l,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,a);
  if(l==levels-1)break;
  shrink(a,w,h,next);w/=2;h/=2;cw/=2;ch/=2;memcpy(a,next,w*h*4);
  for(int j=0;j<rows;j++)for(int i=0;i<cols;i++)keepCoverage(a,w,i*cw,j*ch,cw,ch,want[j*cols+i]);
 }
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels-1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexParameterf(GL_TEXTURE_2D,0x84FE,4.f);glActiveTexture(GL_TEXTURE0);
}
static void aim(U buffer,int first){
 glBindBuffer(GL_ARRAY_BUFFER,buffer);
 for(int i=0;i<3;i++){glEnableVertexAttribArray(4+i);glVertexAttribPointer(4+i,4,GL_FLOAT,0,48,(void*)(long long)(48*first+16*i));glVertexAttribDivisor(4+i,1);}
}
static bool distant,shading,flat_;static U viewB;static int viewN,viewNear; // the reliefs have a program of their own
static int knob(const char*n){return glGetUniformLocation(distant?shading?dark_:flat_?plain_:far_:tree,n);}
// Averages that ignore the empty texels round a crown, so its slopes and
// depth stay true right up to the edge. Weighted by the colour's coverage.
static void hang(U id,U unit,int w,int h,unsigned char*a,const unsigned char*cover,int levels){
 static unsigned char c0[crownW*crownH],next[crownW*crownH];for(int i=0;i<w*h;i++)c0[i]=cover[4*i];
 glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);
 for(int l=0;l<levels;l++){
  glTexImage2D(GL_TEXTURE_2D,l,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,a);if(l==levels-1)break;
  for(int j=0;j<h/2;j++)for(int i=0;i<w/2;i++){
   int q[]={2*j*w+2*i,2*j*w+2*i+1,(2*j+1)*w+2*i,(2*j+1)*w+2*i+1},sum=0,v[4]={};for(int k:q){int o=c0[k]+1;sum+=o;for(int c=0;c<4;c++)v[c]+=o*a[4*k+c];}
   auto d=next+4*(j*(w/2)+i);for(int c=0;c<4;c++)d[c]=(v[c]+sum/2)/sum;c0[j*(w/2)+i]=(sum-4)/4;}
  w/=2;h/=2;memcpy(a,next,w*h*4);
 }
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels-1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glActiveTexture(GL_TEXTURE0);
}
// Photograph each close model from every side: colour, slope and shade, depth.
static void bakeCrowns(){
 constexpr int W=crownW*over,H1=viewH*over;
 auto shot=(unsigned char(*)[W*H1*4])geology::takePages(size_t(3)*W*H1*4);auto crown=(unsigned char(*)[crownW*crownH*4])geology::takePages(size_t(2)*crownW*crownH*4);
 U F,D,C;glGenFramebuffers(1,&F);glGenRenderbuffers(1,&D);glGenTextures(1,&C);
 glActiveTexture(GL_TEXTURE0+27);glBindTexture(GL_TEXTURE_2D,C);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H1,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
 glBindRenderbuffer(GL_RENDERBUFFER,D);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H1);
 glBindFramebuffer(GL_FRAMEBUFFER,F);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,C,0);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,D);
 if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("Could not bake the forest.");
 glUseProgram(tree);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDisable(GL_BLEND);
 Site one={0,0,0,1,0,.5f,1,0,1,1,0,.5f};U ib;glGenBuffers(1,&ib);glBindBuffer(GL_ARRAY_BUFFER,ib);glBufferData(GL_ARRAY_BUFFER,sizeof one,&one,GL_STATIC_DRAW);
 glUniform1i(knob("lod"),0);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_COLOR_ATTACHMENT0);
 for(int f=0;f<forms;f++){
  // Windowless CPU screenshots can bake from the existing mid-distance
  // meshes. Camera, close trees, characters and weapon shading stay the same.
#ifdef FIELD_TEST_SOFTWARE
  printf("Forest atlas %d/%d\n",f+1,forms);
  constexpr int level=1;
  int n=midMesh[f].indices;
#else
  constexpr int level=0;
  int n=nearMesh[f].indices;
#endif
  glBindVertexArray(va[level][f]);aim(ib,0);
  for(int mode=0;mode<3;mode++){
   glViewport(0,0,W,H1);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUniform1i(knob("bake"),1+mode);
   for(int v=0;v<views;v++){glViewport(v*viewW*over,0,viewW*over,H1);glUniform1f(knob("bakeTurn"),v*TAU/views);glDrawElementsInstanced(GL_TRIANGLES,n,GL_UNSIGNED_INT,0,1);}
   glReadPixels(0,0,W,H1,GL_RGBA,GL_UNSIGNED_BYTE,shot[mode]);
  }
  for(int v=0;v<views;v++){
   auto px=[&](int m,int i,int j){return crown[m]+4*((f*viewH+j)*crownW+v*viewW+i);};
   for(int j=0;j<viewH;j++)for(int i=0;i<viewW;i++){
    int s[3][3]={},n=0;
    for(int b=0;b<over;b++)for(int a=0;a<over;a++){int k=4*((j*over+b)*W+(v*viewW+i)*over+a);if(shot[0][k+3]<128)continue;n++;for(int m=0;m<3;m++)for(int c=0;c<3;c++)s[m][c]+=shot[m][k+c];}
    auto A=px(0,i,j),B=px(1,i,j);A[0]=255*n/(over*over);for(int c=0;c<3;c++)A[1+c]=n?s[0][c]/n:0;
    B[0]=n?s[2][0]/n:0;for(int c=0;c<3;c++)B[1+c]=n?s[1][c]/n:0;
   }
   // Grow colour, slope and depth outward into the empty texels.
   static unsigned char full_[viewW*viewH];int todo=0;for(int j=0;j<viewH;j++)for(int i=0;i<viewW;i++)todo+=!(full_[j*viewW+i]=px(0,i,j)[0]>0);
   for(int ring=0;ring<26&&todo;ring++){static unsigned char then[viewW*viewH];memcpy(then,full_,sizeof then);
    for(int j=0;j<viewH;j++)for(int i=0;i<viewW;i++)if(!then[j*viewW+i]){int n=0,sA[3]={},sB[4]={};
     const int dx[]={1,-1,0,0,1,1,-1,-1},dy[]={0,0,1,-1,1,-1,1,-1};
     for(int e=0;e<8;e++){int x=i+dx[e],y=j+dy[e];if(x<0||y<0||x>=viewW||y>=viewH||!then[y*viewW+x])continue;n++;auto A=px(0,x,y),B=px(1,x,y);for(int c=0;c<3;c++)sA[c]+=A[1+c];for(int c=0;c<4;c++)sB[c]+=B[c];}
     if(!n)continue;full_[j*viewW+i]=1;todo--;auto A=px(0,i,j),B=px(1,i,j);for(int c=0;c<3;c++)A[1+c]=sA[c]/n;for(int c=0;c<4;c++)B[c]=sB[c]/n;}}
   for(int j=0;j<viewH;j++)for(int i=0;i<viewW;i++)if(!full_[j*viewW+i]){auto B=px(1,i,j);B[0]=B[1]=128;B[2]=170;B[3]=128;}
  }
 }
 glUniform1i(knob("bake"),0);
 glGenTextures(2,crownT);hang(crownT[1],26,crownW,crownH,crown[1],crown[0],atlasMips);skin(crownT[0],25,crownW,crownH,crown[0],atlasMips,viewW,viewH);
 glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE0+27);glBindTexture(GL_TEXTURE_2D,0);
 geology::dropPages(shot,size_t(3)*W*H1*4);geology::dropPages(crown,size_t(2)*crownW*crownH*4);
 glDeleteFramebuffers(1,&F);glDeleteRenderbuffers(1,&D);glDeleteTextures(1,&C);glDeleteBuffers(1,&ib);
}
static U kit[2][3];
static void choose(bool later){tree=kit[later][0];far_=kit[later][1];plain_=kit[later][2];}
void prepare(U leafT){
 growModels();
 // Writing depth stops the GPU from skipping hidden pixels early, so the
 // close models are compiled without it.
 // Each comes twice: lit at once for the mirror and the shadows, and as notes
 // for the lighting pass in the main view.
 for(int k=0;k<2;k++){std::string head=k?"#define DEFER\n":"";
  auto make=[&](const char* also){U p=program(tree_vert,(head+also+tree_frag).c_str());glUniform1i(glGetUniformLocation(p,"barkMap"),24);glUniform1i(glGetUniformLocation(p,"crownA"),25);glUniform1i(glGetUniformLocation(p,"crownB"),26);return p;};
  kit[k][0]=make("");kit[k][1]=make("#define RELIEF\n");kit[k][2]=make("#define RELIEF\n#define PLAIN\n");}
 // A shadow only needs the outline of the picture, at the middle of the tree.
 std::string outline=std::string("#define OUTLINE\n")+tree_frag;
 dark_=program(tree_vert,outline.c_str());glUniform1i(glGetUniformLocation(dark_,"crownA"),25);
 choose(false);
 skin(leafT,5,atlasW,atlasH,sprig,atlasMips,cellPx,cellPx);
 for(int L=0;L<2;L++)for(int f=0;f<forms;f++){
  auto&m=L?midMesh[f]:nearMesh[f];
  glGenVertexArrays(1,&va[L][f]);glBindVertexArray(va[L][f]);glGenBuffers(1,&vb[L][f]);glGenBuffers(1,&eb[L][f]);
  glBindBuffer(GL_ARRAY_BUFFER,vb[L][f]);glBufferData(GL_ARRAY_BUFFER,m.count*sizeof(TreeVertex),m.v,GL_STATIC_DRAW);
  const int size[]={3,3,2,4},from[]={0,12,24,32};
  for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,size[i],GL_FLOAT,0,48,(void*)(long long)from[i]);}
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,eb[L][f]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,m.indices*4,m.index,GL_STATIC_DRAW);
 }
 glGenTextures(1,&barkT);glActiveTexture(GL_TEXTURE0+24);glBindTexture(GL_TEXTURE_2D_ARRAY,barkT);
 glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,barkPx,barkPx,4,0,GL_RGBA,GL_UNSIGNED_BYTE,bark);glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,8.f);
 bakeCrowns();
 glActiveTexture(GL_TEXTURE0);
 const float corner[]={-1,0,1,0,-1,1,1,1};
 geology::dropPages(bark,size_t(4)*barkPx*barkPx*4);bark=nullptr;geology::dropPages(sprig,size_t(atlasW)*atlasH*4);sprig=nullptr;
 glGenVertexArrays(1,&farVA);glBindVertexArray(farVA);glGenBuffers(1,&farVB);glBindBuffer(GL_ARRAY_BUFFER,farVB);glBufferData(GL_ARRAY_BUFFER,sizeof corner,corner,GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,0,8,0);
 const unsigned short two[]={0,1,2,2,1,3};glGenBuffers(1,&quadE);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,quadE);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof two,two,GL_STATIC_DRAW);
 glGenBuffers(1,&shadowB);glGenBuffers(1,&viewB);
#ifdef FIELD_TEST
 glGenBuffers(1,&seen.ib);
#endif
 for(auto&b:activeModels)glGenBuffers(1,&b.ib);for(auto&c:cast)glGenBuffers(1,&c.ib);
}
// Replace the two near conifer layers in place after the low-frequency
// crown atlas has been baked. Birch and snags retain their authored bark.
void loadBark(const char*dir){
 std::vector<unsigned char> data(barkPx*barkPx*4);
 glActiveTexture(GL_TEXTURE0+24);glBindTexture(GL_TEXTURE_2D_ARRAY,barkT);
 for(int m=0;m<2;m++){
  std::string path=std::string(dir)+(m?"/pine_bark.rgba":"/bark_brown_02.rgba");
  FILE*f=fopen(path.c_str(),"rb");
  if(!f||fread(data.data(),1,data.size(),f)!=data.size())fail("Missing bark material. Please keep Veyra.app intact.");
  fclose(f);
  glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,m,barkPx,barkPx,1,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
 }
 glGenerateMipmap(GL_TEXTURE_2D_ARRAY);glActiveTexture(GL_TEXTURE0);
}
// Sunlight reaching the foot and the top of every tree.
static int litNext=1<<30;
static void light(int from,int to){for(int i=from;i<to&&i<planted;i++){auto&t=site[i];t.low=sunlight::at(t.x,t.y+.12f*t.s,t.z);t.high=sunlight::at(t.x,t.y+t.s,t.z);}}
static CrownRanges castersInRange;
static Site sortedSites[130000]; // reused by the view after the shadow upload
static void gatherCasters(){
 castersInRange.collect(site,planted,player.x,player.z,sortedSites);
 glBindBuffer(GL_ARRAY_BUFFER,shadowB);
 glBufferData(GL_ARRAY_BUFFER,castersInRange.count[2]*sizeof(Site),sortedSites,GL_DYNAMIC_DRAW);
}
// Species follow the ground. Birch takes the wood's edge and the tarn,
// pine the open and stony places, spruce the deep forest.
static void plant(){
 ridgeline::build();planted=woods;
 for(int i=0;i<woods;i++){
  auto&g=grove[i];float k=forest(g.x,g.z),a=cellHash(int(g.x*8),int(g.z*8),911),b=cellHash(int(g.x*8),int(g.z*8),912);
  float edge=sm(.62f,.16f,k),tarn=sm(1.95f,1.12f,basin(g.x,g.z)),patch=.5f+.5f*n(g.x,g.z,46,331);
  float pb=(.02f+.34f*edge+.34f*tarn)*sm(150,60,g.y)*sm(.22f,.62f,patch)*1.5f,pp=(.06f+.26f*edge+.14f*sm(60,160,g.y))*sm(.60f,.30f,patch);
  int f,fate=int(g.ao);float turn=g.a;
  bool birch_=a<.03f+pb,pine_=!birch_&&a<.03f+pb+pp;
  if(fate>=100)f=fate-100; // chosen by hand, see plants.h
  else if(fate==Dead)f=b<.55f?7:17;
  else if(fate==Snapped)f=9;
  else if(fate==Windswept){f=8;turn=1.02f+.5f*(b-.5f);} // every flag streams the same way
  else if(fate==Sapling)f=birch_||k<.45f&&b<.5f?11:3;
  else if(fate==Giant)f=pine_?(b<.4f?15:4):b<.30f?10:b<.55f?2:b<.78f?12:0;
  else if(fate==Pole)f=birch_?(b<.2f?6:5):1;
  else if(birch_)f=b<.26f?6:b<.58f?16:5;
  else if(pine_&&g.s>5.2f)f=b<.42f?4:b<.80f?14:15;
  else f=g.s<6.1f?3:b<.24f?0:b<.44f?1:b<.60f?2:b<.82f?12:13;
  // A sun-exposed stand ages together. Keep the same identity on
  // meshes, reflections and impostors, without per-fragment noise.
  float age=clamp(.55f*g.b+.34f*patch+.26f*edge-.21f*tarn+.09f*sm(95,260,g.y));
  site[i]={g.x,g.y,g.z,g.s,turn,age,g.w,float(f),1,1,k,b};
 }
 litNext=1<<30;sunlight::island=~0u;
}
static void sunrise(){
 bool whole=sunlight::island!=landingRevision;float was=sunlight::ray[0];
 bool news=sunlight::update();
 if(news&&(whole||absf(was-sunlight::ray[0])>.03f)){light(0,planted);litNext=1<<30;lastYaw=1e5;return;}
 if(news)litNext=0;
 if(litNext<planted){light(litNext,litNext+6000);litNext+=6000;if(litNext>=planted){lastYaw=1e5;litNext=1<<30;}}
}
// Sort visible trees by model and distance. Shadow lists stay independent
// of the view, so crowns behind the eye still cast into the picture.
// Use the projection sent to tree.vert, including the wider mirror pass.
// A rolled camera can expose a corner as far out as the diagonal.
static float horizontalExtent(){
 float v=lensNow()*1.14f,h=v*float(width)/height;
 return viewRoll!=0?len(h,v):h;
}
static void gather(){
 static int pick[3][2*forms][6000];static Site packed[30000];
 auto&p=player;int count[3][2*forms]={};
 static int where[130000];static unsigned char bin[130000];int far_n=0,fill_[257]={};
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch),hf=horizontalExtent(),plane=len(1,hf),d1=detailEnd(p.quality),d2=modelEnd(p.quality);
 auto put=[&](int list,int kind,int i){int&n=count[list][kind];if(n<6000)pick[list][kind][n++]=i;};
 for(int i=0;i<planted;i++){
  auto&t=site[i];float x=t.x-p.x,z=t.z-p.z,q=x*x+z*z,d=__builtin_sqrtf(q);int k=int(t.form);
  if(d<26)put(1,d<9?k:forms+k,i);if(d<42)put(2,forms+k,i);
  float F=b*x-a*z,S=absf(a*x+b*z),slack=5+t.s*1.1f+.14f*d+.3f*absf(t.y-eyeHeight),depth=mx(F*e+f*(t.y+.5f*t.s-eyeHeight),F*e-f*(t.y+.5f*t.s+eyeHeight-2*mirrorHeight));
  if(depth+slack<0||S>mx(0,depth)*hf+slack*plane)continue;
  if(t.s<.0042f*d)continue; // a seedling half a kilometre off is less than a pixel of green
  if(d>128&&ridgeline::blocked(t.x,t.z,t.y+1.32f*t.s,d,mx(eyeHeight,2*mirrorHeight-eyeHeight)))continue;
  if(d>12){int b=int(d*.0625f);b=b>255?255:b;where[far_n]=i;bin[far_n++]=b;++fill_[b+1];}
  if(d<d1+5)put(0,k,i);if(d<52)put(0,forms+k,i);
 }
 // Distant trees in view, nearest first.
 Site* inView=sortedSites;for(int b=0;b<256;b++)fill_[b+1]+=fill_[b];viewNear=fill_[4];/* within 64 m */for(int i=0;i<far_n;i++)inView[fill_[bin[i]]++]=site[where[i]];
 viewN=far_n;glBindBuffer(GL_ARRAY_BUFFER,viewB);glBufferData(GL_ARRAY_BUFFER,far_n*sizeof(Site),inView,GL_DYNAMIC_DRAW);
 Batch*out[]={&seen,&cast[0],&cast[1]};
 for(int l=0;l<3;l++){int n=0;for(int k=0;k<2*forms;k++){out[l]->first[k]=n;int c=0;for(;c<count[l][k]&&n<30000;c++)packed[n++]=site[pick[l][k][c]];out[l]->n[k]=c;}
  if(!l){candidates.assign(packed,packed+n);invalidModels[0]=invalidModels[1]=true;
#ifndef FIELD_TEST
   continue;
#endif
  }
  glBindBuffer(GL_ARRAY_BUFFER,out[l]->ib);glBufferData(GL_ARRAY_BUFFER,n*sizeof(Site),packed,GL_DYNAMIC_DRAW);}
}
// Recheck distance even between gathers. A tree crossing a transition
// changes a draw list only when its last possible fragment disappears.
// Reuse uploads when membership is unchanged. Shadows have separate LODs.
static const Batch& visibleModels(int L){
#ifdef FIELD_TEST
 if(originalTrees)return seen;
#endif
 static std::vector<int> current;
 static std::vector<Site> packed;
 Batch& out=activeModels[L];float end=L?30.f:detailEnd(player.quality);
 current.clear();
 for(int k=L*forms;k<(L+1)*forms;k++){
  out.first[k]=int(current.size());
  for(int i=seen.first[k];i<seen.first[k]+seen.n[k];i++)
   if(modelVisible(candidates[i],player.x,player.z,end))current.push_back(i);
  out.n[k]=int(current.size())-out.first[k];
 }
 if(invalidModels[L]||current!=retained[L]){
  invalidModels[L]=false;current.swap(retained[L]);
  packed.clear();for(int i:retained[L])packed.push_back(candidates[i]);
  if(!packed.empty()){
   glBindBuffer(GL_ARRAY_BUFFER,out.ib);
   glBufferData(GL_ARRAY_BUFFER,packed.size()*sizeof(Site),packed.data(),GL_DYNAMIC_DRAW);
  }
 }
 return out;
}
static void models(const Batch&b,int L){
 glUniform1i(knob("lod"),L);
 for(int f=0;f<forms;f++){int n=b.n[L*forms+f];if(!n)continue;auto&m=L?midMesh[f]:nearMesh[f];glBindVertexArray(va[L][f]);aim(b.ib,b.first[L*forms+f]);glDrawElementsInstanced(GL_TRIANGLES,m.indices,GL_UNSIGNED_INT,0,n);}
}
static void crowns(float lo,float hi,int cascade=-1){
 distant=true;use(shading?dark_:flat_?plain_:far_);glUniform2f(knob("bands"),detailEnd(player.quality),modelEnd(player.quality));
 glUniform1i(knob("lod"),2);glUniform2f(knob("reach"),lo,hi);glBindVertexArray(farVA);if(cascade>=0){
  int n=castersInRange.count[cascade];
  if(n){aim(shadowB,0);glDrawElementsInstanced(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,0,n);}
 }
 else{int from=flat_?viewNear:0,n=flat_?viewN-viewNear:viewNear;if(n){aim(viewB,from);glDrawElementsInstanced(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,0,n);}}
 distant=false;
}
static void ready(){choose(passId==0);use(tree);glUniform2f(knob("bands"),detailEnd(player.quality),modelEnd(player.quality));}
// Pass 0 is the view, pass 1 its reflection.
static void draw(int pass){
#ifdef FIELD_TEST
 static const char* skip=getenv("SKIP");bool noNear=skip&&strchr(skip,'n'),noFar=skip&&strchr(skip,'c');
 if(noNear)for(int&k:seen.n)k=0;if(noFar){ready();if(!pass)models(visibleModels(0),0);return;}
#endif
 ready();if(!pass)models(visibleModels(0),0);else{glUniform2f(knob("bands"),1,46);models(visibleModels(1),1);}
 float lo=pass?20:detailEnd(player.quality)-9;crowns(lo,1e5);
 // The rest can use the plate's own depth, which lets hidden ones be skipped.
 flat_=true;crowns(lo,1e5);flat_=false;
}
// Shadow casters for one sun cascade: real branches close by, then crowns.
static void casters(int c){
 shading=true;ready();
 if(c==0){models(cast[0],0);models(cast[0],1);crowns(26,crownReach[c],c);}
 else if(c==1){models(cast[1],1);crowns(42,crownReach[c],c);}
 else crowns(0,crownReach[c],c);
 shading=false;
}
// Trunks and boughs near enough for a headlamp to throw their shadows.
static void lampCasters(){shading=true;ready();models(cast[0],0);shading=false;}
}
