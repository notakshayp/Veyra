#pragma once
// All of them in as few drawings as there are bodies; their bones lie a row each
// in one small picture, now and a frame ago.
namespace brood{
constexpr int wideT=boneMax*2+20,unitBrood=67,unitBroodWas=68;static U prog,va_,vb_,ib_,rowV,rowsT[2];static float rowsNow[most*wideT*4],rowsWas[most*wideT*4];static V3 anchor,anchorWas;static bool shown_=false;
struct Batch{int first,n;};static Batch batch[4][bodiesN][lods];static std::vector<float> order;static int drawn=0;static float probe=0;
static void pair_(float*o,Q q,V3 t){o[0]=.5f*(t.x*q.w+t.y*q.z-t.z*q.y);o[1]=.5f*(t.y*q.w+t.z*q.x-t.x*q.z);o[2]=.5f*(t.z*q.w+t.x*q.y-t.y*q.x);o[3]=-.5f*(t.x*q.x+t.y*q.y+t.z*q.z);}
static void upload_(){glBindVertexArray(va_);glBindBuffer(GL_ARRAY_BUFFER,vb_);glBufferData(GL_ARRAY_BUFFER,vtx.size()*sizeof(Vert),vtx.data(),GL_STATIC_DRAW);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*4,idx.data(),GL_STATIC_DRAW);std::vector<Vert>().swap(vtx);std::vector<unsigned>().swap(idx);}
static void load(unsigned number){
 if(!grown)grow(number);if(ready)return;prog=program(brood_vert,brood_frag);glGenVertexArrays(1,&va_);glBindVertexArray(va_);glGenBuffers(1,&vb_);glBindBuffer(GL_ARRAY_BUFFER,vb_);glGenBuffers(1,&ib_);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib_);upload_();glBindBuffer(GL_ARRAY_BUFFER,vb_);armed::man::layout_();
 glGenBuffers(1,&rowV);glBindBuffer(GL_ARRAY_BUFFER,rowV);glBufferData(GL_ARRAY_BUFFER,4,nullptr,GL_STREAM_DRAW);glEnableVertexAttribArray(6);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)0);glVertexAttribDivisor(6,1);
 glGenTextures(2,rowsT);for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitBrood+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,wideT,most+4,0,GL_RGBA,GL_FLOAT,nullptr);}
 glActiveTexture(GL_TEXTURE0);ready=true;}
static void write_(const Beast&z,V3 from,float*o){auto&B=bodies[z.body];for(int k=0;k<B.nb;k++){Q g=z.b[k].q;float*w=o+k*8;w[0]=g.x;w[1]=g.y;w[2]=g.z;w[3]=g.w;pair_(w+4,g,z.b[k].p-from-g.turn(B.J[k]*z.tall));}}
static void prepare(){
 shown_=false;if(!ready||!alive)return;shown_=true;anchorWas=anchor;static bool first=true;auto&p=player;anchor={fl(p.x*.25f)*4.f,0,fl(p.z*.25f)*4.f};if(first)anchorWas=anchor,first=false;memcpy(rowsWas,rowsNow,sizeof rowsNow);
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch),vf=lensNow()*1.05f,hf=vf*width/height;V3 fr{b*e,f,-a*e},sd{a,0,b},up_{-b*f,e,a*f},eye{p.x,eyeHeight,p.z};struct Pick{float d;int k;bool seen;};static Pick pick[most];int m=0;
 for(int i=0;i<most;i++){Beast&z=beast[i];if(!z.here)continue;auto&B=bodies[z.body];if(z.piece&&z.b[z.keepA].p.x!=z.b[z.keepA].p.x){z.here=false;continue;}float R=B.high*z.tall*.8f+.4f;V3 c=z.p+V3{0,B.high*z.tall*.5f,0}-eye;float d=size(c),q=dot(c,fr);z.away=d;bool seen=q>-R&&absf(dot(c,sd))<mx(0,q)*hf+R&&absf(dot(c,up_))<mx(0,q)*vf+R;pick[m++]={d,i,seen};
  float*o=rowsNow+size_t(i)*wideT*4;write_(z,anchor,o);float*x=o+boneMax*8;x[0]=B.skin.x;x[1]=B.skin.y;x[2]=B.skin.z;x[3]=z.tall;x[4]=B.vein;x[5]=B.blood;x[6]=z.glow;x[7]=float(i%23)/23;x[8]=B.kind;x[9]=B.grain;x[10]=z.gape;x[11]=1;for(int k=0;k<5;k++){float*w=x+12+k*4;if(k<z.cuts){auto&c=z.cut[k];V3 J=B.J[c.from];w[0]=J.x;w[1]=J.y;w[2]=J.z;w[3]=float(1+c.from+c.to*128+B.parent[c.from]*16384);}else w[0]=w[1]=w[2]=w[3]=0;}if(z.piece){V3 J=B.J[z.keepA];float*w=x+12;w[0]=J.x;w[1]=J.y;w[2]=J.z;w[3]=-float(1+z.keepA+z.keepB*128+z.keepA*16384);}
  for(int k=0;k<4;k++){float*w=x+32+k*4;bool on_=k<z.holes;w[0]=on_?z.hole[k].at.x:0;w[1]=on_?z.hole[k].at.y:0;w[2]=on_?z.hole[k].at.z:0;w[3]=on_?z.hole[k].r:0;}for(int k=0;k<6;k++){float*w=x+48+k*4;bool on_=k<z.stains;w[0]=on_?z.stain[k].at.x:0;w[1]=on_?z.stain[k].at.y:0;w[2]=on_?z.stain[k].at.z:0;w[3]=on_?z.stain[k].r:0;}if(z.fresh){float*w=rowsWas+size_t(i)*wideT*4;memcpy(w,o,wideT*16);write_(z,anchorWas,w);z.fresh=false;}}
 std::sort(pick,pick+m,[](const Pick&x,const Pick&y){return x.d<y.d;});
 for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitBrood+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,wideT,most,GL_RGBA,GL_FLOAT,i?rowsWas:rowsNow);}glActiveTexture(GL_TEXTURE0);
 static std::vector<float> sort_[4][bodiesN][lods];for(auto&x:sort_)for(auto&y:x)for(auto&z:y)z.clear();float zoom=.568f/lensNow();drawn=0;
 for(int i=0;i<m;i++){auto&k=pick[i];int w=beast[k.k].body;float s=bodies[w].high>1?1:.45f+.4f*bodies[w].high,d=k.d*zoom*(p.quality==0?1.5f:p.quality==1?1.12f:.9f)/s;int l=d<2.6f&&i<2?0:d<9.f&&i<10?1:d<26?2:3;if(k.seen){sort_[0][w][l].push_back(k.k);drawn+=bodies[w].tris[l];}if(k.d<30)sort_[1][w][3].push_back(k.k);if(k.d<27)sort_[2][w][d<9?2:3].push_back(k.k);if(k.d>16&&k.d<100)sort_[3][w][3].push_back(k.k);}
 order.clear();for(int q=0;q<4;q++)for(int w=0;w<bodiesN;w++)for(int l=0;l<lods;l++){auto&v=sort_[q][w][l];batch[q][w][l]={(int)order.size(),(int)v.size()};order.insert(order.end(),v.begin(),v.end());}
 glBindBuffer(GL_ARRAY_BUFFER,rowV);glBufferData(GL_ARRAY_BUFFER,mx(4,order.size()*4),order.data(),GL_STREAM_DRAW);}
static void bind_(){use(prog);glUniform1i(glGetUniformLocation(prog,"rows"),unitBrood);glUniform1i(glGetUniformLocation(prog,"rowsWas"),unitBroodWas);glUniform4f(glGetUniformLocation(prog,"stood"),anchor.x,0,anchor.z,armed::man::shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),anchorWas.x,0,anchorWas.z,0);for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitBrood+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);}}
static void draw(int list){
 if(!shown_)return;bool begun=false;for(int w=0;w<bodiesN;w++)for(int l=0;l<lods;l++){auto&b=batch[list][w][l];auto&L=bodies[w].lod[l];if(!b.n||!L.n)continue;
  if(!begun){begun=true;use(prog);glUniform1i(glGetUniformLocation(prog,"rows"),unitBrood);glUniform1i(glGetUniformLocation(prog,"rowsWas"),unitBroodWas);glUniform4f(glGetUniformLocation(prog,"stood"),anchor.x,0,anchor.z,armed::man::shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),anchorWas.x,0,anchorWas.z,0);glUniform4f(glGetUniformLocation(prog,"paleIs"),0,0,0,0);
   for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitBrood+i);glBindTexture(GL_TEXTURE_2D,rowsT[i]);}glBindVertexArray(va_);if(list==1)glEnable(GL_CLIP_DISTANCE0);}
  glUniform4f(glGetUniformLocation(prog,"paleIs"),l>=2||list?1:0,probe,0,0);glBindBuffer(GL_ARRAY_BUFFER,rowV);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)(size_t(b.first)*4));glDrawElementsInstanced(GL_TRIANGLES,L.n,GL_UNSIGNED_INT,(void*)(size_t(L.first)*4),b.n);}
 if(begun){glActiveTexture(GL_TEXTURE0);if(list==1)glDisable(GL_CLIP_DISTANCE0);}}
static U program_(){return ready?prog:~0u;}
static void (*mind)(Beast&,float)=nullptr;static void tick(float dt){if(!alive)return;bodiesFall(dt);landed();lastHit+=dt;for(auto&z:beast)if(z.here&&!z.dead&&!z.piece){if(z.stun>0)z.stun-=dt;if(mind)mind(z,dt);pose(z,dt);}}
}
