#pragma once
// Everyone in as few drawings as there are kinds of people: their bones go to
// the graphics chip in one small picture, a row each.
#include "gore.h"
#include "expression.h"
namespace horde{
constexpr int wideT=67,unitHerd=65,unitWas=66;static U prog,va_,vb_,ib_,rowV,herdT[2],own[peopleN][2];static float rowsNow[most*wideT*4];static V3 anchor,anchorWas;static bool shown_=false;
struct Batch{int first,n;};static Batch batch[4][peopleN][4];struct Rows{float now,previous;};
static_assert(sizeof(Rows)==8,"packed instance rows");
static std::vector<Rows> order;
static Rows rowFor[most];
static int lastRow[most]; // one-based so zero means no history
static int trianglesDrawn=0; // four lists: the view, the mirror, the near shadow and the far one
static void load(const std::string&dir){
 if(ready||!armed::loaded||!read(dir))return;
 // Some far bodies were thinned until only scraps were left of them. Those keep the next better one.
 if(human)for(int w=0;w<castN;w++){auto& l=people[w].lod;if(l[2].ns<450*3)l[2]=l[1];if(l[3].ns<260*3)l[3]=l[2].ns<1300*3?l[2]:l[3];}
 for(int k=0;k<castN;k++)if(!armed::man::packed(dir+"/z"+std::to_string(k)+"_a.pic",own[k][0],armed::unitA)||!armed::man::packed(dir+"/z"+std::to_string(k)+"_n.pic",own[k][1],armed::unitN))return;
 prog=program(horde_vert,horde_frag);glGenVertexArrays(1,&va_);glBindVertexArray(va_);glGenBuffers(1,&vb_);glBindBuffer(GL_ARRAY_BUFFER,vb_);glBufferData(GL_ARRAY_BUFFER,vtx.size()*sizeof(Vert),vtx.data(),GL_STATIC_DRAW);glGenBuffers(1,&ib_);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,idx.size()*4,idx.data(),GL_STATIC_DRAW);armed::man::layout_();
 auto faceWeights=bindFaces();U faceBuffer;
 glGenBuffers(1,&faceBuffer);glBindBuffer(GL_ARRAY_BUFFER,faceBuffer);
 glBufferData(GL_ARRAY_BUFFER,faceWeights.size()*sizeof(Expression),faceWeights.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(7);glVertexAttribPointer(7,4,GL_UNSIGNED_BYTE,1,sizeof(Expression),(void*)0);
 glGenBuffers(1,&rowV);glBindBuffer(GL_ARRAY_BUFFER,rowV);glBufferData(GL_ARRAY_BUFFER,4,nullptr,GL_STREAM_DRAW);glEnableVertexAttribArray(6);glVertexAttribPointer(6,2,GL_FLOAT,0,sizeof(Rows),(void*)0);glVertexAttribDivisor(6,1);
 glGenTextures(2,herdT);for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE0+unitHerd+i);glBindTexture(GL_TEXTURE_2D,herdT[i]);for(int v:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,v,GL_NEAREST);for(int v:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,v,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,wideT,most,0,GL_RGBA,GL_FLOAT,rowsNow);}
 glActiveTexture(GL_TEXTURE0);std::vector<Vert>().swap(vtx);std::vector<unsigned>().swap(idx);ready=true;}
static void pair_(float*o,Q q,V3 t){o[0]=.5f*(t.x*q.w+t.y*q.z-t.z*q.y);o[1]=.5f*(t.y*q.w+t.z*q.x-t.x*q.z);o[2]=.5f*(t.z*q.w+t.x*q.y-t.y*q.x);o[3]=-.5f*(t.x*q.x+t.y*q.y+t.z*q.z);} // half the shift times the turn
// Keep last frame's texture on the GPU. Compact the live slots independently
// each frame, passing both row numbers to the shader. A negative old row
// means this slot has just spawned and must never read a previous occupant.
// Far off the land is drawn with fewer points and without its loose blocks, so
// it lies lower or higher than where they really run. They are drawn on what is seen.
static float seenHeight(float x,float z,float d){float h=relief(x,z),near_=sm(430,210,d);return near_>0?h+.18f*fine(x,z)+.052f*fine(x*3,z*3)+near_*crag(x,z,h,sm(88,40,d)):h;}
static float seenGround(float x,float z){
 float ex=player.x,ez=player.z,far_=mx(absf(x-ex),absf(z-ez)),s=.25f;for(int l=0;l<rings-1&&far_>ringWide[l]*s*.9f;l++)s*=2;
 float d=len(x-ex,z-ez),u=x/s,v=z/s;int i=fl(u),j=fl(v);u-=i;v-=j;auto h=[&](int a,int b){return seenHeight((i+a)*s,(j+b)*s,d);};
 float b=h(1,0),c=h(0,1);if(u+v<1)return h(0,0)*(1-u-v)+b*u+c*v;return h(1,1)*(u+v-1)+b*(1-v)+c*(1-u);}
static float stands_[most]={};
static int stageRows(){
 static int turn_=0;++turn_;
 anchorWas=anchor;auto&p=player;
 anchor={fl(p.x*.25f)*4.f,0,fl(p.z*.25f)*4.f};
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch),vf=lensNow()*1.05f,hf=vf*width/height;
 V3 fr{b*e,f,-a*e},sd{a,0,b},up_{-b*f,e,a*f},eye{p.x,eyeHeight,p.z};
 // Test the actual rolled camera planes with room for outstretched limbs.
 rolled(&sd.x,&up_.x);
 float padX=1.5f*len(1,hf),padY=1.5f*len(1,vf);
 struct Pick{float d;int k;bool seen;};static Pick pick[most];int m=0;
 for(int i=0;i<most;i++){Zed&z=zed[i];if(z.s==Gone||(z.s==Piece&&goreLevel<2)){lastRow[i]=0;continue;}V3 c=(z.s==Piece?z.b[z.keepA].p:(z.b[Hips].p+z.b[Head].p)*.5f)-eye;float d=size(c),q=dot(c,fr);bool seen=q>-1.5f&&absf(dot(c,sd))<mx(0,q)*hf+padX&&absf(dot(c,up_))<mx(0,q)*vf+padY;pick[m]={d,i,seen};
  rowFor[i]={float(m),z.fresh?-1.f:float(lastRow[i]-1)};
  lastRow[i]=m+1;z.fresh=false;
  float*o=rowsNow+size_t(m++)*wideT*4;auto&P=z;if(rowFor[i].previous<0)stands_[i]=0;if(rowFor[i].previous<0||((i+turn_)&3)==0){float want=0;if(d>16&&!inRock(z.p.x,z.p.z)){want=clamp(seenGround(z.p.x,z.p.z)-ground(z.p.x,z.p.z),-6.f,6.f)*sm(16,26,d);}stands_[i]=rowFor[i].previous<0?want:mix(stands_[i],want,.6f);}const V3 onLand{0,stands_[i],0};for(int k=0;k<bonesN;k++){Q g=z.b[k].q;V3 t=z.b[k].p+onLand-anchor-g.turn(P.J[k]*z.tall);float*w=o+k*8;w[0]=g.x;w[1]=g.y;w[2]=g.z;w[3]=g.w;pair_(w+4,g,t);}
  {float*w=o+64*4;for(int k=0;k<4;k++)w[k]=z.sh.fat[k];w[4]=goreLevel?z.soaking*(goreLevel==1?.5f:1.f):0;// Match facial motion in the current and previous skinning rows.
   float fade=sm(5.2f,2.6f,d);
   w[5]=z.jaw*fade;w[6]=z.snarl*fade;w[7]=z.scowl*fade;
   w[8]=z.squint*fade;w[9]=z.curl*fade;w[10]=z.flare*fade;w[11]=z.clench*fade;}
  {float*w=o+63*4;bool ally=z.mind.friendId>=0;w[0]=z.frost;w[1]=z.char_;w[2]=z.venom;w[3]=z.acid+(ally?2:z.s==Piece||lost(z,Head)?4:z.s>=Falling?4:0);}
  float*x=o+bonesN*8;x[20]=z.tall;unsigned t=z.tint;x[0]=(z.shirt+.5f)/8.f;x[1]=(t>>8&255)/255.f;x[2]=(t>>16&255)/255.f;x[3]=float(hash1(t^0x137bu)&65535)/65536.f;for(int k=0;k<4;k++){x[4+k*4]=goreLevel&&k<z.wounds?z.w[k].at.x:0;x[5+k*4]=goreLevel&&k<z.wounds?z.w[k].at.y:0;x[6+k*4]=goreLevel&&k<z.wounds?z.w[k].at.z:0;x[7+k*4]=goreLevel&&k<z.wounds?z.w[k].r+(goreLevel>=3?10:0):0;}
  {float*w=x+20;w[1]=z.skin.bald;w[2]=z.skin.hair;w[3]=z.skin.wear;const Shape&s=z.sh;const float v[28]={s.legs,s.trunk,s.neck,s.arms,s.shoulders,s.hips,s.head,s.deep,s.limb,s.belly,s.f[0],s.f[1],s.f[2],s.f[3],s.f[4],s.f[5],s.hipY,s.neckY,s.headY,s.shX,s.shY,s.shZ,s.thX,s.f[6],z.skin.tone[0],z.skin.tone[1],z.skin.tone[2],z.skin.rot};memcpy(x+24,v,sizeof v);w=x+52;w[0]=goreLevel?mx(z.skin.mouth,.25f+.40f*x[3])*(goreLevel==1?.40f:1.f):0;w[1]=goreLevel?z.skin.hands:0;w[2]=z.skin.weave;w[3]=z.skin.dye;
   for(int c=0;c<3;c++){w=x+56+c*4;if(goreLevel>=2&&c<z.cuts){V3 J=z.J[z.cut[c].from];w[0]=J.x;w[1]=J.y;w[2]=J.z;w[3]=float(1+z.cut[c].from+z.cut[c].to*32+parent[z.cut[c].from]*1024);}else w[0]=w[1]=w[2]=w[3]=0;}if(z.s==Piece){V3 J=z.J[z.keepA];w=x+56;w[0]=J.x;w[1]=J.y;w[2]=J.z;w[3]=-float(1+z.keepA+z.keepB*32+z.keepA*1024);}
   for(int c=0;c<4;c++){w=x+68+c*4;bool h=goreLevel&&c<z.stains;w[0]=h?z.stain[c].at.x:0;w[1]=h?z.stain[c].at.y:0;w[2]=h?z.stain[c].at.z:0;w[3]=h?z.stain[c].r:0;}}
 }
 std::sort(pick,pick+m,[](const Pick&x,const Pick&y){return x.d<y.d;});
 static std::vector<float> sort_[4][peopleN][4];for(auto&x:sort_)for(auto&y:x)for(auto&z:y)z.clear();float zoom=lensNow()>.568f?.568f/lensNow():lensNow()/.568f;trianglesDrawn=0;
 // Keep close faces sharp. Reduce the cost of distant silhouettes, reflections
 // and shadows before losing attackers, especially as the GPU warms up.
 bool busy=!photoHold&&p.quality!=extremeQuality&&m>18;
 // Restrict the extra bias to distant bodies. Preserve the normal face,
 // weapon, and near-shadow thresholds even in a dense group.
 float farLimit=busy&&(pressure.detail||pressure.shadows)?24.f:busy?30.f:44.f;
 // A wide lens makes distant silhouettes smaller, never larger. Keep the
 // near levels and the view down a sight unchanged.
 float screenScale=photoHold?1.f:clamp(lensNow()/.568f,.9f,1.45f);
 // The close-up zoom compensation above also magnifies the wide lens.
 // Cancel it only for the last LOD during a crowded Balanced mission.
 if(busy&&p.quality==1&&lensNow()>.568f&&pressure.detail)screenScale/=zoom;
 for(int i=0;i<m;i++){auto&k=pick[i];int who=zed[k.k].who;float d=k.d*zoom*(p.quality==0?1.5f:p.quality==1?1.12f:.9f);int l=d<(busy?4.f:5.5f)&&i<(busy?6:10)?0:d<(busy?11:17)&&i<(busy?18:60)?1:d*screenScale<farLimit?2:3;if(k.seen){sort_[0][who][l].push_back(k.k);trianglesDrawn+=(people[who].lod[l].ns+people[who].lod[l].nh)/3;}if(k.d<40)sort_[1][who][busy||l>2?3:2].push_back(k.k);if(k.d<27)sort_[2][who][busy?(d<7?2:3):(d<7?1:2)].push_back(k.k);if(k.d>16&&k.d<(busy?62:100))sort_[3][who][3].push_back(k.k);}
 order.clear();for(int q=0;q<4;q++)for(int w=0;w<castN;w++)for(int l=0;l<4;l++){auto&v=sort_[q][w][l];batch[q][w][l]={(int)order.size(),(int)v.size()};for(int i:v)order.push_back(rowFor[i]);}
 return m;
}
static void prepare(){
 shown_=false;
 if(!ready||!on){memset(lastRow,0,sizeof lastRow);return;}
 int count=stageRows();
 if(!count)return;
 std::swap(herdT[0],herdT[1]);
 glActiveTexture(GL_TEXTURE0+unitHerd);glBindTexture(GL_TEXTURE_2D,herdT[0]);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,wideT,count,GL_RGBA,GL_FLOAT,rowsNow);
 glActiveTexture(GL_TEXTURE0);
 if(order.empty())return;
 shown_=true;
 glBindBuffer(GL_ARRAY_BUFFER,rowV);
 glBufferData(GL_ARRAY_BUFFER,order.size()*sizeof(Rows),order.data(),GL_STREAM_DRAW);
}
static void draw(int list){
 if(!shown_)return;bool begun=false;
 for(int w=0;w<castN;w++)for(int l=0;l<4;l++){auto&b=batch[list][w][l];if(!b.n)continue;auto&L=people[w].lod[l];
  if(!begun){begun=true;use(prog);glUniform1i(glGetUniformLocation(prog,"skinA"),armed::unitA);glUniform1i(glGetUniformLocation(prog,"skinN"),armed::unitN);glUniform1i(glGetUniformLocation(prog,"herd"),unitHerd);glUniform1i(glGetUniformLocation(prog,"herdWas"),unitWas);glUniform4f(glGetUniformLocation(prog,"stood"),anchor.x,0,anchor.z,armed::man::shadeLate);glUniform4f(glGetUniformLocation(prog,"stoodWas"),anchorWas.x,0,anchorWas.z,0);
   glActiveTexture(GL_TEXTURE0+unitHerd);glBindTexture(GL_TEXTURE_2D,herdT[0]);glActiveTexture(GL_TEXTURE0+unitWas);glBindTexture(GL_TEXTURE_2D,herdT[1]);glBindVertexArray(va_);if(list==1)glEnable(GL_CLIP_DISTANCE0);}
  glBindBuffer(GL_ARRAY_BUFFER,rowV);glVertexAttribPointer(6,2,GL_FLOAT,0,sizeof(Rows),(void*)(size_t(b.first)*sizeof(Rows)));for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+armed::unitA+j);glBindTexture(GL_TEXTURE_2D,own[w][j]);}
  glUniform4f(glGetUniformLocation(prog,"herdIs"),0,l>=2||list?1:0,w,human);glUniform4f(glGetUniformLocation(prog,"herdEye"),people[w].eye.x,people[w].eye.y,people[w].lipY,people[w].J[Head].z);if(L.ns)glDrawElementsInstanced(GL_TRIANGLES,L.ns,GL_UNSIGNED_INT,(void*)(size_t(L.first)*4),b.n);if(L.nh&&!(list>=2&&l==3)){glUniform4f(glGetUniformLocation(prog,"herdIs"),1,l>=2||list?1:0,w,human);glDrawElementsInstanced(GL_TRIANGLES,L.nh,GL_UNSIGNED_INT,(void*)(size_t(L.first+L.ns)*4),b.n);}}
 if(begun){glActiveTexture(GL_TEXTURE0);if(list==1)glDisable(GL_CLIP_DISTANCE0);}}
static U program_(){return ready?prog:~0u;}
// One shot to the head, and the face is gone from the picture: a few blocks jump
// over it, a little too large at first, and stay on it for as long as it lies there.
constexpr int facesMost=20;float faces[facesMost*4];int facesN=0;
void findFaces(){
 facesN=0;if(!on||!foley::mission.load()||!shown_)return;auto&p=player;float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch),t=lensNow(),asp=width/float(height);V3 fr{b*e,f,-a*e},sd{a,0,b},up_{-b*f,e,a*f};rolled(&sd.x,&up_.x);V3 eye{p.x,eyeHeight,p.z};
 struct Seen{float d,x,y,r;};static Seen seen[most];int n=0;
 for(int i=0;i<most;i++){auto&z=zed[i];if(z.s==Gone||z.veil<0||(z.s==Piece&&lost(z,Head)))continue;V3 at_=lost(z,Head)?z.b[Neck].at({0,.09f*z.tall,.01f}):z.b[Head].at({0,.045f*z.tall,.040f*z.tall});at_.y+=stands_[i];V3 c=at_-eye;float d=dot(c,fr);if(d<.25f||d>60)continue;
  float age=elapsed-z.veil,jump=age<.06f?1.5f*age/.06f:1+.5f*expf(-(age-.06f)*13),r=.235f*z.tall*jump/(d*t),x=dot(c,sd)/(d*t*asp),y=dot(c,up_)/(d*t);if(absf(x)>1.2f||absf(y)>1.3f||r*height<4)continue;seen[n++]={d,x,y,r};}
 int k=n<facesMost?n:facesMost;std::partial_sort(seen,seen+k,seen+n,[](const Seen&x,const Seen&y){return x.d<y.d;});
 for(int i=0;i<k;i++){float*w=faces+i*4;w[0]=seen[i].x*.5f+.5f;w[1]=seen[i].y*.5f+.5f;w[2]=seen[i].r*.5f;w[3]=seen[i].d;}facesN=k;}
}
