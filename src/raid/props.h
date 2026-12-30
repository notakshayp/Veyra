#pragma once
// What stands about in this story: the shelter with its wall of weapons, and the
// ruby under the hill, a new one every time. Built from the same parts as the
// creatures and drawn beside them.
namespace raid{
using brood::Vert;using brood::Body;
enum Stuff_{Wood=7,Steel=8,Canvas=9,Rune=10,Lamp=11};enum Thing_{RubyT,CampT,things_};
struct Thing{bool here=false;V3 p;Q q;float glow=0;int first=0,n=0;V3 where;};static Thing thing[things_];static std::vector<Vert> tv;static std::vector<unsigned> ti;static U tva=0,tvb,tib,trow;static bool dirty=false;
static void flat_(V3 a,V3 b,V3 c,V3 d,V3 n,int stuff,float u0=0){unsigned k=(unsigned)tv.size();for(V3 p:{a,b,c,d}){Vert o{};o.x=p.x;o.y=p.y;o.z=p.z;o.n[0]=(signed char)(127*n.x);o.n[1]=(signed char)(127*n.y);o.n[2]=(signed char)(127*n.z);o.n[3]=118;o.t[1]=127;o.share[0]=255;o.u=stuff;o.v=u0;tv.push_back(o);}for(unsigned i:{0u,1u,2u,0u,2u,3u})ti.push_back(k+i);}
static void block(V3 c,V3 h,Q q,int stuff,float u0=0){V3 x=q.turn({1,0,0}),y=q.turn({0,1,0}),z=q.turn({0,0,1});auto P=[&](int a,int b,int d){return c+x*(h.x*a)+y*(h.y*b)+z*(h.z*d);};
 flat_(P(-1,-1,1),P(1,-1,1),P(1,1,1),P(-1,1,1),z,stuff,u0);flat_(P(1,-1,-1),P(-1,-1,-1),P(-1,1,-1),P(1,1,-1),z*-1,stuff,u0);flat_(P(1,-1,1),P(1,-1,-1),P(1,1,-1),P(1,1,1),x,stuff,u0);flat_(P(-1,-1,-1),P(-1,-1,1),P(-1,1,1),P(-1,1,-1),x*-1,stuff,u0);flat_(P(-1,1,1),P(1,1,1),P(1,1,-1),P(-1,1,-1),y,stuff,u0);flat_(P(-1,-1,-1),P(1,-1,-1),P(1,-1,1),P(-1,-1,1),y*-1,stuff,u0);}
static void rod(V3 a,V3 b,float r,int stuff,int n=8){V3 d=unit(b-a),x=unit(armed::cross(absf(d.y)<.9f?V3{0,1,0}:V3{1,0,0},d)),y=armed::cross(d,x);unsigned k=(unsigned)tv.size();for(int j=0;j<2;j++)for(int i=0;i<=n;i++){float t=TAU*i/n;V3 q=x*(float)cos(t)+y*(float)sin(t),p=(j?b:a)+q*r;Vert o{};o.x=p.x;o.y=p.y;o.z=p.z;o.n[0]=(signed char)(127*q.x);o.n[1]=(signed char)(127*q.y);o.n[2]=(signed char)(127*q.z);o.n[3]=120;o.t[1]=127;o.share[0]=255;o.u=stuff;tv.push_back(o);}for(int i=0;i<n;i++){unsigned p=k+i,q=k+n+1+i;for(unsigned j:{p,p+1,q,p+1,q+1,q})ti.push_back(j);}}
// Where he lands: the weapons lie on the ground before him, each on its side.
static const V3 lying[armed::gunsN]={{-.10f,0,-1.55f},{.62f,0,-1.05f},{.95f,0,-1.75f},{-1.05f,0,-1.45f},{-.55f,0,-.95f}};static const float askew[armed::gunsN]={.12f,.9f,-.35f,.42f,-.55f};
static V3 seams[3];static float rubyTall=7;
static void rubyShape(RNG&r){ // a crown of long crystals round one that is longer; never twice the same
 Body*B=new Body;auto in=[&](float a,float b){return a+(b-a)*r.next();};int sides=in(0,1)<.5f?6:in(0,1)<.5f?5:7;rubyTall=in(6.2f,8.4f);float lean=in(-.10f,.10f),turn=in(0,TAU);
 thorn(*B,0,{0,-.4f,0},{lean,1,in(-.1f,.1f)},rubyTall,rubyTall*in(.13f,.18f),brood::Ruby,0,{0,1,0},0,sides);int n=int(in(13,22));for(int i=0;i<n;i++){float a=turn+TAU*i/n*in(.8f,1.2f)+in(-.4f,.4f),t=in(.15f,1.15f),l=rubyTall*in(.22f,.62f)*(1.25f-.6f*t);V3 d{(float)cos(a)*t,1.f,(float)sin(a)*t},b{(float)cos(a)*in(.3f,1.5f),-.35f,(float)sin(a)*in(.3f,1.5f)};thorn(*B,0,b,d,l,l*in(.10f,.18f),brood::Ruby,0,{0,1,0},0,in(0,1)<.7f?sides:5);}
 for(int i=0;i<34;i++){float a=in(0,TAU),q=in(1.6f,4.2f),l=in(.25f,1.1f);thorn(*B,0,{q*(float)cos(a),-.12f,q*(float)sin(a)},{(float)cos(a)*in(-.2f,.9f),1,(float)sin(a)*in(-.2f,.9f)},l,l*in(.12f,.22f),brood::Ruby,0,{0,1,0},0,5);}
 unsigned k=(unsigned)tv.size();for(auto&v:B->v[0])tv.push_back(v);for(unsigned i:B->t[0])ti.push_back(k+i);delete B;for(int i=0;i<3;i++){float a=turn+TAU*i/3+in(-.3f,.3f);seams[i]={(float)cos(a)*rubyTall*.13f,rubyTall*(.24f+.17f*i),(float)sin(a)*rubyTall*.13f};}}
static void build(U number){tv.clear();ti.clear();RNG r{hash1(number*31u+9)};r.next();thing[RubyT].first=0;rubyShape(r);thing[RubyT].n=(int)ti.size();dirty=true;}
static float rowsT_[brood::wideT*4];
static void prepare(){ // rows below everyone else's
 using namespace brood;if(!brood::ready)return;bool any_=false;for(auto&t:thing)any_|=t.here;if(!any_)return;if(!shown_){anchorWas=anchor;anchor={fl(player.x*.25f)*4.f,0,fl(player.z*.25f)*4.f};}
 if(!tva){glGenVertexArrays(1,&tva);glGenBuffers(1,&tvb);glGenBuffers(1,&tib);glGenBuffers(1,&trow);dirty=true;}
 if(dirty){dirty=false;glBindVertexArray(tva);glBindBuffer(GL_ARRAY_BUFFER,tvb);glBufferData(GL_ARRAY_BUFFER,tv.size()*sizeof(Vert),tv.data(),GL_STATIC_DRAW);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,tib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ti.size()*4,ti.data(),GL_STATIC_DRAW);armed::man::layout_();float at[things_];for(int i=0;i<things_;i++)at[i]=most+i;glBindBuffer(GL_ARRAY_BUFFER,trow);glBufferData(GL_ARRAY_BUFFER,sizeof at,at,GL_STATIC_DRAW);glEnableVertexAttribArray(6);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)0);glVertexAttribDivisor(6,1);}
 for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here)continue;for(int w=0;w<2;w++){float*o=rowsT_;memset(o,0,sizeof rowsT_);V3 a=w?anchorWas:anchor;o[0]=t.q.x;o[1]=t.q.y;o[2]=t.q.z;o[3]=t.q.w;pair_(o+4,t.q,t.p-a);float*x=o+boneMax*8;x[0]=x[1]=x[2]=.5f;x[3]=1;x[6]=t.glow;x[7]=.3f+.4f*i;x[8]=20+i;x[11]=1;glActiveTexture(GL_TEXTURE0+unitBrood+w);glBindTexture(GL_TEXTURE_2D,rowsT[w]);glTexSubImage2D(GL_TEXTURE_2D,0,0,most+i,wideT,1,GL_RGBA,GL_FLOAT,rowsT_);}}glActiveTexture(GL_TEXTURE0);}
static void draw(int pass){using namespace brood;if(!brood::ready||!tva)return;bool begun=false;for(int i=0;i<things_;i++){auto&t=thing[i];if(!t.here||!t.n)continue;float d=len(t.p.x-player.x,t.p.z-player.z);if(d>(pass==2?30:260))continue;if(!begun){begun=true;bind_();glBindVertexArray(tva);if(pass==1)glEnable(GL_CLIP_DISTANCE0);}glUniform4f(glGetUniformLocation(prog,"paleIs"),0,0,0,0);glBindBuffer(GL_ARRAY_BUFFER,trow);glVertexAttribPointer(6,1,GL_FLOAT,0,4,(void*)(size_t(i)*4));glDrawElementsInstanced(GL_TRIANGLES,t.n,GL_UNSIGNED_INT,(void*)(size_t(t.first)*4),1);}
 if(begun){glActiveTexture(GL_TEXTURE0);if(pass==1)glDisable(GL_CLIP_DISTANCE0);}}
}
