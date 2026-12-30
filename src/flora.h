#pragma once
// What grows on the far meadows, painted once per island at 8 m a texel from
// the same functions that plant the near ones. A drift seen from a summit is
// the drift you find when you get there. Texture unit 54.
// r: yellow, g: white, b: pink and violet, a: how well the turf stands.
namespace flora{
constexpr int W=1024;static U map;
static void paint(){
 auto px=(unsigned char*)geology::takePages(size_t(W)*W*4);
 geology::rows(0,W,[&](int j){for(int i=0;i<W;i++){
  float x=(i+.5f)*8-4096,z=(j+.5f)*8-4096;auto t=px+4*(i+size_t(j)*W);t[0]=t[1]=t[2]=t[3]=0;
  float lift=relief(x,z),level=waterAt(x,z),h=lift-level;if(h<.5f||lift>690)continue;
  float slope=len(relief(x+4,z)-relief(x-4,z),relief(x,z+4)-relief(x,z-4))/8;bool fresh=level>0;
  float woods=forest(x,z)*sm(319,240,lift),alpine=.52f*sm(690,430,lift);
  float sward=sm(fresh?-.18f:2.1f,fresh?.61f:5.1f,h)*sm(.83f,.26f,slope)*mx(sm(315,165,lift),alpine),open=(1-woods)*sward;
  t[3]=255*clamp(sward*(1-.72f*woods));if(open<.15f||lift>345)continue;
  cover::Bloom k[5]={};float c[3]={};
  for(int q=0;q<2;q++){cover::drifts(x+(q?2.3f:-1.9f),z+(q?-1.7f:2.1f),lift,h,fresh,k);c[0]+=k[0].amount;c[1]+=k[1].amount+3*k[4].amount;c[2]+=k[2].amount*.7f+k[3].amount;}
  for(int q=0;q<3;q++)t[q]=255*clamp(.42f*c[q]*open);}});
 if(!map)glGenTextures(1,&map);glActiveTexture(GL_TEXTURE0+54);glBindTexture(GL_TEXTURE_2D,map);
 for(int w:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,w,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,W,0,GL_RGBA,GL_UNSIGNED_BYTE,px);glGenerateMipmap(GL_TEXTURE_2D);glActiveTexture(GL_TEXTURE0);
 geology::dropPages(px,size_t(W)*W*4);
}
}
