#pragma once
// What stands about in this story: the ruby under the hill, a new one every time.
namespace raid{
using ware::Vert;using ware::Body;
enum Thing_{RubyT,Post0,Post1,Post2,things_};
struct Thing{bool here=false;V3 p;Q q;float glow=0;int first=0,n=0;V3 where;};static Thing thing[things_];static std::vector<Vert> tv;static std::vector<unsigned> ti;static U tva=0,tvb,tib,trow;static bool dirty=false;
// Where he lands: the weapons lie on the ground before him, each on its side.
static const V3 lying[armed::gunsN]={{-.55f,0,-2.35f},{-1.25f,0,-1.55f},{.35f,0,-2.40f},{1.30f,0,-2.15f},{-.35f,0,-1.45f},{.95f,0,-1.35f}};static const float askew[armed::gunsN]={.10f,.20f,-.08f,.14f,-.12f,.06f};
static float fissures[12];static V3 seams[3];static float rubyTall=7;
static void rubyShape(RNG&r){ // a crown of long crystals round one that is longer; never twice the same
 Body*B=new Body;auto in=[&](float a,float b){return a+(b-a)*r.next();};int sides=in(0,1)<.5f?6:in(0,1)<.5f?5:7;rubyTall=in(6.2f,8.4f);float lean=in(-.10f,.10f),turn=in(0,TAU);
 thorn(*B,0,{0,-.4f,0},{lean,1,in(-.1f,.1f)},rubyTall,rubyTall*in(.13f,.18f),ware::Ruby,0,{0,1,0},0,sides);int n=int(in(13,22));for(int i=0;i<n;i++){float a=turn+TAU*i/n*in(.8f,1.2f)+in(-.4f,.4f),t=in(.15f,1.15f),l=rubyTall*in(.22f,.62f)*(1.25f-.6f*t);V3 d{(float)cos(a)*t,1.f,(float)sin(a)*t},b{(float)cos(a)*in(.3f,1.5f),-.35f,(float)sin(a)*in(.3f,1.5f)};thorn(*B,0,b,d,l,l*in(.10f,.18f),ware::Ruby,0,{0,1,0},0,in(0,1)<.7f?sides:5);}
 for(int i=0;i<34;i++){float a=in(0,TAU),q=in(1.6f,4.2f),l=in(.25f,1.1f);thorn(*B,0,{q*(float)cos(a),-.12f,q*(float)sin(a)},{(float)cos(a)*in(-.2f,.9f),1,(float)sin(a)*in(-.2f,.9f)},l,l*in(.12f,.22f),ware::Ruby,0,{0,1,0},0,5);}
 unsigned k=(unsigned)tv.size();for(auto&v:B->v[0])tv.push_back(v);for(unsigned i:B->t[0])ti.push_back(k+i);delete B;for(int i=0;i<3;i++){float a=turn+TAU*i/3+in(-.3f,.3f);seams[i]={(float)cos(a)*rubyTall*.13f,rubyTall*(.24f+.17f*i),(float)sin(a)*rubyTall*.13f};}}
static void build(U number){tv.clear();ti.clear();RNG r{hash1(number*31u+9)};r.next();thing[RubyT].first=0;rubyShape(r);thing[RubyT].n=(int)ti.size();dirty=true;}
static float rowsT_[ware::wideT*4];
static void prepare(){
 using namespace ware;if(!ready)return;bool any_=false;for(auto&t:thing)any_|=t.here;if(!any_)return;anchorWas=anchor;anchor={fl(player.x*.25f)*4.f,0,fl(player.z*.25f)*4.f};
 if(!tva){glGenVertexArrays(1,&tva);glGenBuffers(1,&tvb);glGenBuffers(1,&tib);glGenBuffers(1,&trow);dirty=true;}
 if(dirty){dirty=false;anchorWas=anchor;glBindVertexArray(tva);glBindBuffer(GL_ARRAY_BUFFER,tvb);glBufferData(GL_ARRAY_BUFFER,tv.size()*sizeof(Vert),tv.data(),GL_STATIC_DRAW);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,tib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ti.size()*4,ti.data(),GL_STATIC_DRAW);armed::man::layout_();float at[things_];for(int i=0;i<things_;i++)at[i]=i;glBindBuffer(GL_ARRAY_BUFFER,trow);glBufferData(GL_ARRAY_BUFFER,sizeof at,at,GL_STATIC_DRAW);glEnableVertexAttribArray(6);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)0);glVertexAttribDivisor(6,1);}
 for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here)continue;for(int w=0;w<2;w++){float*o=rowsT_;memset(o,0,sizeof rowsT_);V3 a=w?anchorWas:anchor;o[0]=t.p.x-a.x;o[1]=t.p.y;o[2]=t.p.z-a.z;o[3]=t.glow;glActiveTexture(GL_TEXTURE0+unitWare+w);glBindTexture(GL_TEXTURE_2D,rowsT[w]);glTexSubImage2D(GL_TEXTURE_2D,0,0,i,wideT,1,GL_RGBA,GL_FLOAT,rowsT_);}}glActiveTexture(GL_TEXTURE0);}
static void draw(int pass){using namespace ware;if(!ready||!tva)return;bool begun=false;for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here||!t.n)continue;float d=len(t.p.x-player.x,t.p.z-player.z);if(d>(pass==2?30:260))continue;if(!begun){begun=true;bind_();glUniform4fv(glGetUniformLocation(prog,"veins[0]"),3,fissures);glBindVertexArray(tva);if(pass==1)glEnable(GL_CLIP_DISTANCE0);}glBindBuffer(GL_ARRAY_BUFFER,trow);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)(size_t(i)*4));glDrawElementsInstanced(GL_TRIANGLES,t.n,GL_UNSIGNED_INT,(void*)(size_t(t.first)*4),1);}
 if(begun){glActiveTexture(GL_TEXTURE0);if(pass==1)glDisable(GL_CLIP_DISTANCE0);}}
}
