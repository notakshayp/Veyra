#pragma once
// How high the shadow of the surrounding mountains reaches over every point
// of the island. The height is carried from cell to cell away from the sun,
// falling as fast as the sun's rays do, so every ridge casts its own exact
// shadow at the full 4 m of the height map. A tree, a wave or a walker is lit
// when it stands above that surface. Texture unit 39.
namespace sunlight{
static float over[2][N*N];static U map[2];static int front,row=-1;static float ray[3]={9,9,9},next_[3];static U island=~0u;
static void direction(float* l){
 float h=(player.hour-6)*PI/12;l[0]=cos(h);l[1]=.7846f*(float)sin(h);l[2]=.62f*(float)sin(h);if(l[1]<=-.06f)for(int i=0;i<3;i++)l[i]=-l[i];
 float m=1/__builtin_sqrtf(l[0]*l[0]+l[1]*l[1]+l[2]*l[2]);for(int i=0;i<3;i++)l[i]*=m;
}
// One line of cells, taking its shadow from the line nearer the sun.
static void line(float* S,int n,const float* l){
 bool alongZ=absf(l[2])>=absf(l[0]);float big=alongZ?l[2]:l[0],lateral=(alongZ?l[0]:l[2])/absf(big);
 int step=big>0?1:-1,j=big>0?N-1-n:n; // start at the edge the sun is on
 float fall=4*mx(.004f,l[1])/absf(big);int shift=fl(lateral);float f=lateral-shift;
 const int across=alongZ?1:N,down=alongZ?N:1;
 float* to=S+j*down;
 if(n==0){for(int i=0;i<N;i++)to[i*across]=-1e4f;return;}
 const float* s=S+(j+step)*down;const float* h=H+(j+step)*down;
 for(int i=0;i<N;i++){
  int a=i+shift,b=a+1;a=a<0?0:a>=N?N-1:a;b=b<0?0:b>=N?N-1:b;
  float A=mx(s[a*across],h[a*across]),B=mx(s[b*across],h[b*across]);
  to[i*across]=A+(B-A)*f-fall;
 }
}
static void upload(int k,int from,int rows){
 glActiveTexture(GL_TEXTURE0+39);
 if(!map[k]){glGenTextures(1,&map[k]);glBindTexture(GL_TEXTURE_2D,map[k]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,N,N,0,GL_RED,GL_FLOAT,0);}
 glBindTexture(GL_TEXTURE_2D,map[k]);glTexSubImage2D(GL_TEXTURE_2D,0,0,from,N,rows,GL_RED,GL_FLOAT,over[k]+from*N);
}
static void show(){glActiveTexture(GL_TEXTURE0+39);glBindTexture(GL_TEXTURE_2D,map[front]);glActiveTexture(GL_TEXTURE0);}
// A little every frame; at once after a jump in time or a new island.
static bool update(){
 float l[3];direction(l);bool fresh=island!=landingRevision;
 float off=absf(l[0]-ray[0])+absf(l[1]-ray[1])+absf(l[2]-ray[2]);
 if(fresh||off>.03f){
  island=landingRevision;memcpy(ray,l,sizeof l);row=-1;int k=front;
  for(int n=0;n<N;n++)line(over[k],n,l);upload(k,0,N);show();return true;
 }
 if(row<0){if(off<.0012f)return false;memcpy(next_,l,sizeof l);row=0;}
 int k=front^1;
 if(row<N){int end=row+96<N?row+96:N;for(;row<end;row++)line(over[k],row,next_);show();return false;}
 int from=row-N,rows=from+192<N?192:N-from;upload(k,from,rows);row+=rows;
 if(row>=2*N){front=k;memcpy(ray,next_,sizeof ray);row=-1;show();return true;}
 show();return false;
}
// Light at a point on the CPU: 0 in shadow, 1 in the sun.
inline float at(float x,float y,float z){
 float u=clamp(x*.25f+1024,0,2047.9f),v=clamp(z*.25f+1024,0,2047.9f);int i=int(u),j=int(v);u-=i;v-=j;auto a=over[front]+i+j*N;
 float s=mix(mix(a[0],a[1],u),mix(a[N],a[N+1],u),v);return sm(-1.5f,3.5f,y-s);}
}
