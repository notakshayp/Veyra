#pragma once
// The projector has a dedicated mesh. Only the skeletal motion is shared.
// Tracks zero, one and four drive the casing, cartridge and trigger.
static bool projector(const std::string& dir){
 if(rigs[0].nb<6)return false;
 FILE* f=fopen((dir+"/projector.bin").c_str(),"rb");if(!f)return false;
 unsigned counts[2]{};char tag[4]{};
 bool ok=fread(tag,4,1,f)==1&&!memcmp(tag,"FJP1",4)&&fread(counts,4,2,f)==2;
 unsigned n=counts[0],m=counts[1];
 if(!ok||n<3||n>110000||m<3||m>450000||m%3){fclose(f);return false;}
 Part p{"flame.body",0,int(n),int(m),int(index_.size()),int(verts.size())};
 std::vector<Vert> vertices(n);std::vector<unsigned> indices(m);
 ok=fread(vertices.data(),sizeof(Vert),n,f)==n&&fread(indices.data(),4,m,f)==m;
 fclose(f);if(!ok)return false;
 unsigned bonesUsed=0;
 for(auto& v:vertices){
  if((v.bone[0]!=0&&v.bone[0]!=1&&v.bone[0]!=4)||v.share[0]!=255||
     v.share[1]||v.share[2]||v.share[3]||!(v.u>=10&&v.u<22&&size({v.x,v.y,v.z})<1))return false;
  bonesUsed|=1u<<v.bone[0];
 }
 if(bonesUsed!=((1u<<0)|(1u<<1)|(1u<<4)))return false;
 for(auto& i:indices){if(i>=n)return false;i+=p.base;}
 verts.insert(verts.end(),vertices.begin(),vertices.end());
 index_.insert(index_.end(),indices.begin(),indices.end());
 parts.push_back(p);rigs[flame]=rigs[0];
 return true;
}
