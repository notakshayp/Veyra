#pragma once
#include "walk.h"
#include "outlook.h"
// A route suggestion confined to the relief map. No controller assistance
// or collision changes. Derive it from this island and its registered trees.
namespace ascent{
 static int trail[4096],count;
 static U revision=~0u,island;
 static float x(int k){return float(k%N*4-L);}
 static float z(int k){return float(k/N*4-L);}
 static void surveyRidge(){
  if(revision==landingRevision&&island==seed)return;
  Place a=landingSpot(4);count=0;
  int root=fl(a.x/4+.5f)+1024+N*(fl(a.z/4+.5f)+1024);
  // Cheapest walk over eight neighbours. Effort grows sharply with grade, so
  // the line follows ridges and the graded footpath instead of the axes.
  struct Open{float cost;int k;};
  constexpr int room=N*N;
  auto parent=(int*)geology::takePages(room*sizeof(int));
  auto effort=(float*)geology::takePages(room*sizeof(float));
  auto heap=(Open*)geology::takePages(room*sizeof(Open));
  memset(parent,0,room*sizeof(int));
  int open=0,highest=root;
  auto push=[&](float c,int k){
   if(open>=room)return;
   int i=open++;for(int up;i&&heap[up=(i-1)/2].cost>c;i=up)heap[i]=heap[up];
   heap[i]={c,k};};
  auto pop=[&]{Open top=heap[0],last=heap[--open];int i=0;
   for(int c;(c=2*i+1)<open;i=c){if(c+1<open&&heap[c+1].cost<heap[c].cost)c++;if(heap[c].cost>=last.cost)break;heap[i]=heap[c];}
   heap[i]=last;return top;};
  parent[root]=root;effort[root]=0;push(0,root);
  const int dirs[]={-1,1,-N,N,N+1,N-1,1-N,-N-1};
  while(open){
   Open a=pop();int k=a.k;
   if(a.cost>effort[k])continue;
   // Finish on sound footing, away from the broken ledges.
   if(H[k]>H[highest]&&!geology::geo[4*k])highest=k;
   for(int d=0;d<8;d++){
    int b=k+dirs[d];
    if(b<=N||b>=N*N-N||b%N<2||b%N>N-3||H[b]<220)continue;
    float step=d<4?4.f:5.65685f,rise=absf(H[b]-H[k]),grade=rise/step;
    if(grade>.72f)continue;
    // Keep off knife edges, where a boot's width to the side is a wall.
    float edge=mx(mx(absf(H[b+1]-H[b]),absf(H[b-1]-H[b])),mx(absf(H[b+N]-H[b]),absf(H[b-N]-H[b])))*.25f;
    if(edge>1.75f)continue;
    // The ground dips or bulges between samples on a diagonal.
    if(d>3&&absf(relief((x(k)+x(b))*.5f,(z(k)+z(b))*.5f)-.5f*(H[k]+H[b]))>.34f*step*(.78f-grade))continue;
    float g=grade/.42f,c=a.cost+step*(1+g*g*g*g+5*mx(0,edge-.65f)*mx(0,edge-.65f));
    if(parent[b]&&c>=effort[b])continue;
    if(H[b]<432){
     bool clear=true;
     for(int i=1;i<=5;i++)
      if(nearTrunk(mix(x(k),x(b),i*.2f),mix(z(k),z(b),i*.2f),.46f)){clear=false;break;}
     if(!clear)continue;
    }
    parent[b]=k;effort[b]=c;push(c,b);
   }
  }
  for(int k=highest;k!=root&&count<4095;k=parent[k])trail[count++]=k;
  if(count==4095)count=0;
  else trail[count++]=root;
  geology::dropPages(parent,room*sizeof(int));geology::dropPages(effort,room*sizeof(float));geology::dropPages(heap,room*sizeof(Open));
  if(count>0)outlook::survey(x(highest),z(highest));
  else outlook::count=0;
  revision=landingRevision;island=seed;
 }
}
