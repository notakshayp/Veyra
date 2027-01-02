#pragma once
#include <unordered_map>
namespace horde {
// Refine long, rigid edges across the cranium and cheeks at the closest LOD.
// The sagitta depends on position alone, so duplicated UV seams agree.
// Split both incident triangles, including those along the hairline.
static void roundSkulls(){
 std::vector<unsigned> out;out.reserve(idx.size());
 std::vector<Vert> verts;verts.reserve(vtx.size());
 for(int who=0;who<castN;who++){
  auto& p=people[who];
  for(auto& l:p.lod){
   int first=l.first,base=l.base,skin=l.ns;
   l.first=int(out.size());l.base=int(verts.size());
   verts.insert(verts.end(),vtx.begin()+base,vtx.begin()+base+l.nv);
   std::unordered_map<unsigned long long,unsigned> edges;
   auto midpoint=[&](unsigned i,unsigned j)->unsigned{
    if(i>j)std::swap(i,j);
    const Vert &a=vtx[i],&b=vtx[j];
    if(a.u>=2||b.u>=2)return 0; // Finished crowns and tapered hair strips.
    if(a.bone[0]!=Head||b.bone[0]!=Head||a.share[0]!=255||b.share[0]!=255)return 0;
    V3 u{a.x,a.y,a.z},v{b.x,b.y,b.z},c=(u+v)*.5f;
    float h=c.y-p.J[Head].y-p.eye.y;
    float len2=dot(u-v,u-v);
    // Split long cheek, nose and mandibular edges before sculpting.
    // Avoid teeth and eyeballs. The edge test is shared by UV twins.
    V3 local=c-p.J[Head];
    bool face=local.z>.042f&&absf(local.x)<.090f&&h>-.132f&&h<.042f;
    float spacing=face?.0135f:.025f;
    if((!face&&h<.004f)||len2<spacing*spacing||len2>.0064f)return 0;
    auto key=(static_cast<unsigned long long>(i)<<32)|j;
    auto &found=edges[key];if(found)return found;
    V3 r=c-p.J[Head]-V3{0,p.eye.y,.016f};
    V3 radial=r*(1.f/mx(.04f,size(r)));
    float dr=dot(u-v,radial);
    // No radial inflation over the dental arch. Let the continuous
    // sculpt determine the new cheek, socket and nasolabial planes.
    c=c+radial*(mn(.0035f,(len2-dr*dr)*1.28f)*sm(.004f,.040f,h));
    Vert m=a;m.x=c.x;m.y=c.y;m.z=c.z;m.u=.5f*(a.u+b.u);m.v=.5f*(a.v+b.v);
    for(int k=0;k<3;k++){m.n[k]=(a.n[k]+b.n[k])/2;m.t[k]=(a.t[k]+b.t[k])/2;}
    m.n[3]=(a.n[3]+b.n[3])/2;
    found=unsigned(verts.size());verts.push_back(m);return found;
   };
   auto tri=[&](unsigned a,unsigned b,unsigned c){out.insert(out.end(),{a,b,c});};
   for(int i=0;i<skin+l.nh;i+=3){
    if(i==skin)l.ns=int(out.size())-l.first;
    unsigned a[3],m[3]={};
    int count=0;
    for(int k=0;k<3;k++){
     unsigned j=idx[first+i+k];a[k]=j-base+l.base;
     if(&l==p.lod)m[k]=midpoint(j,idx[first+i+(k+1)%3]);
     count+=m[k]!=0;
    }
    if(count==0)tri(a[0],a[1],a[2]);
    else if(count==3){
     for(int k=0;k<3;k++)tri(a[k],m[k],m[(k+2)%3]);
     tri(m[0],m[1],m[2]);
    }else{
     int k=0;while(bool(m[k])!=(count==1))k++;
     int b=(k+1)%3,c=(k+2)%3;
     if(count==1){tri(a[k],m[k],a[c]);tri(m[k],a[b],a[c]);}
     else{tri(m[c],m[b],a[c]);tri(a[k],a[b],m[b]);tri(a[k],m[b],m[c]);}
    }
   }
   if(!l.nh)l.ns=int(out.size())-l.first;
   l.nh=int(out.size())-l.first-l.ns;l.nv=int(verts.size())-l.base;
  }
 }
 idx.swap(out);vtx.swap(verts);
}
}
