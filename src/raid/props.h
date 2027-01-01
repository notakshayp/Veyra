#pragma once
// What stands about in this story: the lab, three places to make a stand, and the
// helicopter. All of it is one mesh, drawn piece by piece.
namespace raid{
using ware::Vert;
enum Thing_{LabT,Post0,Post1,Post2,HullT,RotorT,TailT,LadderT,things_};
struct Thing{bool here=false;V3 p;Q q;float glow=0;int first=0,n=0;V3 where;float grow=1;V3 was;Q turned;bool seen=false;};static Thing thing[things_];static std::vector<Vert> tv;static std::vector<unsigned> ti;static U tva=0,tvb,tib,trow;static bool dirty=false;
// Where he lands: the weapons lie on the ground before him, each on its side.
static const V3 lying[armed::gunsN]={{-.55f,0,-2.35f},{-1.25f,0,-1.55f},{.35f,0,-2.40f},{1.30f,0,-2.15f},{-.35f,0,-1.45f},{.95f,0,-1.35f}};static const float askew[armed::gunsN]={.10f,.20f,-.08f,.14f,-.12f,.06f};
static std::string shipFolder="assets/horde";static U shipSkin[2]={};static bool loadShip();
static void build(){tv.clear();ti.clear();for(auto& t:thing)t=Thing();dirty=true;}
static float rowsT_[ware::wideT*4];
static void prepare(){
 using namespace ware;if(!ready)return;bool any_=false;for(auto&t:thing)any_|=t.here;if(!any_)return;anchorWas=anchor;anchor={fl(player.x*.25f)*4.f,0,fl(player.z*.25f)*4.f};
 if(!tva){glGenVertexArrays(1,&tva);glGenBuffers(1,&tvb);glGenBuffers(1,&tib);glGenBuffers(1,&trow);dirty=true;}
 if(dirty){dirty=false;anchorWas=anchor;glBindVertexArray(tva);glBindBuffer(GL_ARRAY_BUFFER,tvb);glBufferData(GL_ARRAY_BUFFER,tv.size()*sizeof(Vert),tv.data(),GL_STATIC_DRAW);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,tib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ti.size()*4,ti.data(),GL_STATIC_DRAW);armed::man::layout_();float at[things_];for(int i=0;i<things_;i++)at[i]=i;glBindBuffer(GL_ARRAY_BUFFER,trow);glBufferData(GL_ARRAY_BUFFER,sizeof at,at,GL_STATIC_DRAW);glEnableVertexAttribArray(6);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)0);glVertexAttribDivisor(6,1);}
 for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here)continue;for(int w=0;w<2;w++){float*o=rowsT_;memset(o,0,sizeof rowsT_);V3 a=w?anchorWas:anchor,p_=w&&t.seen?t.was:t.p;Q q_=w&&t.seen?t.turned:t.q;o[0]=p_.x-a.x;o[1]=p_.y;o[2]=p_.z-a.z;o[3]=t.glow;o[4]=q_.x;o[5]=q_.y;o[6]=q_.z;o[7]=q_.w;o[8]=t.grow;glActiveTexture(GL_TEXTURE0+unitWare+w);glBindTexture(GL_TEXTURE_2D,rowsT[w]);glTexSubImage2D(GL_TEXTURE_2D,0,0,i,wideT,1,GL_RGBA,GL_FLOAT,rowsT_);}t.was=t.p;t.turned=t.q;t.seen=true;}glActiveTexture(GL_TEXTURE0);}
constexpr int dishN=864; // what the blades blur into: the last corners of each rotor
static void draw(int pass){using namespace ware;if(!ready||!tva)return;bool begun=false;for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here||!t.n)continue;float d=len(t.p.x-player.x,t.p.z-player.z);if(d>(pass==2?34:i>=HullT?2600:300))continue;if(!begun){begun=true;bind_();glUniform1i(glGetUniformLocation(prog,"skinA"),armed::unitA);glUniform1i(glGetUniformLocation(prog,"skinN"),armed::unitN);glBindVertexArray(tva);if(pass==1)glEnable(GL_CLIP_DISTANCE0);}if(i==HullT)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+armed::unitA+j);glBindTexture(GL_TEXTURE_2D,shipSkin[j]);}
  glBindBuffer(GL_ARRAY_BUFFER,trow);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)(size_t(i)*4));glDrawElementsInstanced(GL_TRIANGLES,i==RotorT||i==TailT?t.n-dishN:t.n,GL_UNSIGNED_INT,(void*)(size_t(t.first)*4),1);}
 if(begun){glActiveTexture(GL_TEXTURE0);if(pass==1)glDisable(GL_CLIP_DISTANCE0);}}
static void dishes(){using namespace ware;if(!ready||!tva||!thing[RotorT].here||thing[RotorT].n<=dishN)return;
 bind_();glBindVertexArray(tva);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);glDepthMask(GL_FALSE);
 for(int i:{int(RotorT),int(TailT)}){auto&t=thing[i];glBindBuffer(GL_ARRAY_BUFFER,trow);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)(size_t(i)*4));glDrawElementsInstanced(GL_TRIANGLES,dishN,GL_UNSIGNED_INT,(void*)(size_t(t.first+t.n-dishN)*4),1);}
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);glActiveTexture(GL_TEXTURE0);}
}
