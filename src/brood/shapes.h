#pragma once
// The hand that shapes them: bones, flesh laid on the bones, and cuts into it.
namespace brood{
struct Maker{Body&B;RNG r;float in(float a,float b){return a+(b-a)*r.next();}bool odds(float p){return r.next()<p;}
 int bone(int parent,V3 at,float soft=1){int k=B.nb++;B.parent[k]=parent;B.J[k]=at;B.soft[k]=soft;return k;}
 void flesh(int b,V3 a,V3 c,float r0,float r1,float swell=0,float k=.03f,V3 flat={1,1,1}){B.flesh.push_back({b,a,c,r0,r1,swell,k,flat,false,0});}
 void cut(int b,V3 a,V3 c,float r0,float r1,float gore,float k=.012f,V3 flat={1,1,1}){B.flesh.push_back({b,a,c,r0,r1,0,k,flat,true,gore});}};
}
#include "blank.h"
#include "people.h"
namespace brood{
static unsigned growOnly=~0u; // tests ask for a few
static void grow(unsigned number){ // all of them at once, a few to each processor
 vtx.clear();idx.clear();auto work=[&](int from,int step){for(int i=from;i<bodiesN;i+=step){if(!(growOnly>>i&1))continue;Body&B=bodies[i];person(B,number*31u+i,i);static thread_local unsigned char far_[boneMax][boneMax];memset(far_,9,sizeof far_);
   for(int a=0;a<B.nb;a++){far_[a][a]=0;}for(int s=0;s<3;s++)for(int a=0;a<B.nb;a++)for(int b=1;b<B.nb;b++){int p=B.parent[b];far_[a][b]=(unsigned char)mn(far_[a][b],far_[a][p]+1);far_[a][p]=(unsigned char)mn(far_[a][p],far_[a][b]+1);}
   nets(B,0,.0064f,far_,-9,B.splitAt);nets(B,0,.0022f,far_,B.splitAt-.004f);nets(B,1,.0110f,far_,-9,B.splitAt);nets(B,1,.0044f,far_,B.splitAt-.006f);nets(B,2,.0225f,far_);nets(B,3,.056f,far_);clothe(B,number*31u+i,i,far_);}};
 std::vector<std::thread> crew;for(int k=0;k<8;k++)crew.emplace_back(work,k,8);for(auto&c:crew)c.join();
 for(auto&B:bodies)for(int l=0;l<lods;l++){B.lod[l]={(int)idx.size(),(int)B.t[l].size()};B.tris[l]=(int)B.t[l].size()/3;unsigned base=(unsigned)vtx.size();vtx.insert(vtx.end(),B.v[l].begin(),B.v[l].end());for(unsigned k:B.t[l])idx.push_back(base+k);std::vector<Vert>().swap(B.v[l]);std::vector<unsigned>().swap(B.t[l]);}
 grown=true;}
}
#include "move.h"
