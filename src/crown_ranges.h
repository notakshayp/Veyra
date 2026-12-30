#pragma once
// The shadow vertex shader tests horizontal distance against reach.y.
// Bin from the last movement refresh, never from a view-only refresh.
// Four metres covers the 3.8 m of travel until the next refresh.
namespace timber {
constexpr float crownReach[]={46,142,640};
constexpr float resortDistance=3.8f;
struct CrownRanges {
 int count[3]={};
 template<class Tree>
 void collect(const Tree* trees,int n,float x,float z,Tree* output){
  int end[3]={};
  auto band=[&](const Tree& t){
   float q=sq(t.x-x)+sq(t.z-z);
   return q>sq(crownReach[2]+4)?3:q>sq(crownReach[1]+4)?2:q>sq(crownReach[0]+4)?1:0;
  };
  for(int i=0;i<n;i++){int k=band(trees[i]);if(k<3)++end[k];}
  int cursor[]={0,end[0],end[0]+end[1]};
  for(int i=0;i<n;i++){int k=band(trees[i]);if(k<3)output[cursor[k]++]=trees[i];}
  for(int k=0;k<3;k++)count[k]=cursor[k];
 }
};
}
