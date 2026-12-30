#pragma once
// Is a freshly drawn island fit to walk? Asked before anyone lands on it. Six
// safe places to stand, dry ground joining them, and both caves open at each
// end, tried by a walker who presses the same keys a player would. Needs only
// the land itself, so it runs while the trees and pictures are still to come.
#include <vector>
#include <algorithm>
#include <cstring>
namespace worthy{
static char why[96];
static bool no(const char*s,int i=0){snprintf(why,sizeof why,s,i);return false;}
struct Mark{float x,z;};
// Each way through the caves in the terms of the first plan, and the passage it needs.
struct Way{const char*name;int site,needs;std::vector<Mark> at;};
static const std::vector<Way>& ways(){
 static const std::vector<Way> all={
  {"Veil Falls, behind the water to the hall",0,1,{{17,-11},{11.5f,-3.5f},{8,.5f},{3,4.5f},{4,15},{0,28},{2,44},{11,50}}},
  {"Veil Falls, the high way out",0,7,{{11,50},{20,60},{31,68},{42,81},{48,95},{60,101},{71,104},{80,105.5f}}},
  {"Veil Falls, through the water to the black lake",0,4,{{11,50},{-2,47},{-11,58},{-17,67},{-28,81},{-27,97},{-17,112},{-10,122},{3,126}}},
  {"Veil Falls, the low way and the climbing crack",0,6,{{3,126},{11,129},{18,130},{24,128},{27,123},{35,112},{44,99},{48,95},{42,81}}},
  {"Raven Hollow, the rift to the fork",1,0,{{3,-10},{0,-3},{.5f,5},{3.2f,14},{-1,23},{-2,33}}},
  {"Raven Hollow, the squeeze",1,1,{{-2,33},{-14,40},{-22,50},{-19,63},{-12,71},{-3,77}}},
  {"Raven Hollow, the tall rift",1,2,{{-1,34},{9,42},{17,54},{15,67},{8,73},{-1,77}}},
  {"Raven Hollow, the crawl round the side",1,3,{{17,57},{27,70},{28,88},{19,104},{8,107},{5,103}}},
  {"Raven Hollow, the quiet room",1,4,{{-1,80},{0,92},{5,103},{9,113},{11,121}}},
  {"Raven Hollow, the way out",1,5,{{-3,80},{-15,83},{-25,88},{-34,96},{-41,107},{-46,118},{-49,127},{-50,133}}}};
 return all;
}
static bool open(const Way&w){return !hollows::paths[w.site][w.needs].n.empty();}
// Along a passage, looking a couple of metres ahead. Held up at a corner, step
// back to the middle of the way and go round it.
static bool passage(int site,std::vector<Mark> way,bool back,bool below){
 auto s=hollows::site[site];std::vector<Mark> at;auto&p=player;
 for(size_t q=0;q+1<way.size();q++){auto a=way[q],b=way[q+1];int m=1+int(len(b.x-a.x,b.z-a.z)/2);for(int j=0;j<m;j++)at.push_back({mix(a.x,b.x,j/float(m)),mix(a.z,b.z,j/float(m))});}at.push_back(way.back());
 for(auto&m:at)hollows::bend(site,m.x,m.z);
 if(back)std::reverse(at.begin(),at.end());
 startBelow=below;p.x=s.x+at[0].x;p.z=s.z-at[0].z;p.pitch=0;resetMotion();memset(keys,0,sizeof keys);keys['W']=true;
 size_t k=1;int frames=0,stuck=0,tries=0;float best=1e9f,low=1e4f;bool again=false;
 while(k<at.size()){
  size_t to=again?k-1:k;float x=s.x+at[to].x,z=s.z-at[to].z,d=len(p.x-x,p.z-z);
  if(again&&(d<.35f||stuck>200)){again=false;best=1e9f;stuck=0;continue;}
  if(!again&&stuck>70&&tries<8){tries++;again=true;best=1e9f;stuck=0;continue;}
  if(!again&&d<.85f){k++;tries=0;best=1e9f;stuck=0;continue;}
  p.yaw=atan2(x-p.x,p.z-z)+(stuck>25?((stuck/40+tries)%2?.8f:-.8f):0);if(stuck%90==60)leap=true;
  updateWalk(1.f/60);elapsed+=1.f/60;low=mn(low,hollows::stand(p.x,p.z,feet).roof-eyeHeight);
  if(d<best-.05f){best=d;stuck=0;}else stuck++;
  if(++frames>60*240||stuck>60*14)return false;
 }
 return low>.12f;
}
static bool island(){
 why[0]=0;if(!landFits)return no("the land does not join up");State keep=player;float clock_=elapsed;auto trees=trunkBlocked;auto stones=solidTop;trunkBlocked=nullptr;solidTop=[](float,float){return -1e9f;};bool below=startBelow; // no loose stones, but every ledge
 bool ok=[&]{
  float X[6],Z[6];
  for(int i=0;i<6;i++){arrive(i);X[i]=player.x;Z[i]=player.z;if(!walkable(X[i],Z[i])||ground(X[i],Z[i])<waterAt(X[i],Z[i])+.35f)return no("place %d is not fit to stand",i);
   for(int j=0;j<i;j++)if(len(X[i]-X[j],Z[i]-Z[j])<90)return no("place %d is on top of another",i);}
  // Dry ground, no steeper than a walker manages without hands, from the first place on.
  std::vector<unsigned char> seen(N*N);std::vector<int> todo;todo.reserve(1<<20);
  auto node=[](float x,float z){return fl(x/4+.5f)+1024+(fl(z/4+.5f)+1024)*N;};
  auto good=[](int k){float x=k%N*4-L,z=k/N*4-L;return H[k]>waterAt(x,z)+.3f&&slopeAt(x,z)<.855f&&!hollows::clear(x,z,1);};
  auto around=[&](int i,auto f){int k=node(X[i],Z[i]);for(int j=-3;j<=3;j++)for(int q=-3;q<=3;q++)if(f(k+j*N+q))return true;return false;};
  around(0,[&](int k){if(good(k)){seen[k]=1;todo.push_back(k);}return false;});if(todo.empty())return no("nowhere to set out from");
  for(size_t a=0;a<todo.size();a++){int k=todo[a];for(int d:{1,-1,N,-N}){int q=k+d;if(q<=N||q>=N*N-N||seen[q]||absf(H[q]-H[k])>3.16f||!good(q))continue;seen[q]=1;todo.push_back(q);}}
  if(todo.size()*.000016f<4)return no("too little open ground");
  for(int i=1;i<6;i++)if(!around(i,[&](int k){return seen[k]!=0;}))return no("place %d cannot be reached on foot",i);
  // Every passage that was opened, both ways.
  if(!hollows::found)return no("no hillside for the second cave");
  for(auto&w:ways())if(open(w))for(int back=0;back<2;back++)if(!passage(w.site,w.at,back,back?!(w.site==0&&w.needs==7):w.at[0].z>=-7))return no("a cave way is shut: %d",int(&w-&ways()[0])*2+back);
  return true;}();
 memset(keys,0,sizeof keys);player=keep;elapsed=clock_;startBelow=below;trunkBlocked=trees;solidTop=stones;resetMotion();return ok;
}
}
