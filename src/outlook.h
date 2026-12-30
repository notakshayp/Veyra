#pragma once
// A short optional spur beyond the marked summit. Never regrade the
// ascent. Prefer a view over Mirror Tarn and use an open glen when the
// lake is behind another mountain.
namespace outlook{
struct Point{float x,z;};
static Point path[160];
static int count;
static Place spot;
static float view(float x,float z,float height,float yaw){
 float dx=sin(yaw),dz=-cos(yaw),angle=-2.f;
 for(float d=2;d<1800;d=d*1.13f+1){
  float a=x+d*dx,b=z+d*dz;
  angle=mx(angle,(mx(relief(a,b),waterAt(a,b))-height)/d);
 }
 return sm(.02f,-.42f,angle);
}
static float lakeVisible(float x,float z,float y){
 int seen=0,samples=0;
 for(int j=-2;j<=2;j++)for(int i=-3;i<=3;i++){
  float u=LX+i*132,v=LZ+j*155;
  if(relief(u,v)>LH-1)continue;
  ++samples;float d=len(u-x,v-z);bool clear=true;
  for(float t=1;t<d-1;t+=t<50?1.f:4.f){
   float a=mix(x,u,t/d),b=mix(z,v,t/d);
   if((t<60?ground(a,b):relief(a,b))>mix(y,LH,t/d)){clear=false;break;}
  }
  if(clear)++seen;
 }
 return seen/mx(1,samples);
}
static void survey(float x,float z){
 count=0;spot={"Ridge overlook",x,z,0,-.35f};
#ifndef _WIN32
 constexpr int width=165,mid=width*width/2;
 auto point=[&](int i){return Point{x+2*(i%width-width/2),z+2*(i/width-width/2)};};
 using Item=std::pair<float,int>;
 std::priority_queue<Item,std::vector<Item>,std::greater<Item>> queue;
 std::vector<int> parent(width*width,-1);
 std::vector<float> cost(width*width,1e9f),far_(width*width,0); // far_: metres walked
 float summit=ground(x,z),best=-1e8f;int winner=mid;
 // If the tarn is already in view, keep the lookout close to the crest.
 float radius=lakeVisible(x,z,summit+1.69f)>.70f?42.f:170.f;
 cost[mid]=0;queue.push({0,mid});
 while(!queue.empty()){
  auto item=queue.top();queue.pop();int k=item.second;float spent=item.first,d=far_[k];
  if(spent>cost[k]||d>radius)continue;
  int i=k%width,j=k/width;
  if(!i||i==width-1||!j||j==width-1)continue;
  Point p=point(k);
  if((i%3==0&&j%3==0||k==mid)&&slopeAt(p.x,p.z)<.61f){
   float y=ground(p.x,p.z)+1.69f;
   float lake=lakeVisible(p.x,p.z,y);
   float yaw=atan2(LX-p.x,p.z-LZ),open=-1;
   if(lake<.35f)for(int a=0;a<12;a++){
    float angle=a*TAU/12;
    float score=view(p.x,p.z,y,angle)+.55f*(view(p.x,p.z,y,angle+.4f)+view(p.x,p.z,y,angle-.4f));
    if(score>open){open=score;yaw=angle;}
   }
   float vista=view(p.x,p.z,y,yaw)+.6f*(view(p.x,p.z,y,yaw-.47f)+view(p.x,p.z,y,yaw+.47f));
   float score=lake*7+vista+.002f*(y-summit)-.0028f*d-.33f*slopeAt(p.x,p.z);
   if(score>best){
    best=score;winner=k;
    spot={"Ridge overlook",p.x,p.z,yaw,lake>.35f?-.47f:-.31f};
   }
  }
  for(int b:{k-1,k+1,k-width,k+width,k+width-1,k+width+1,k-width-1,k-width+1}){
   Point q=point(b);float s=len(p.x-q.x,p.z-q.z);
   // Nothing but care keeps a walker on a crest, so the way avoids its edges.
   float edge=0;for(int e=0;e<8;e++){float a=e*TAU/8;edge=mx(edge,(relief(q.x,q.z)-relief(q.x+1.6f*cos(a),q.z+1.6f*sin(a)))/1.6f);}float go=s*(1+3*mx(0,mn(edge,3)-.8f));
   if(cost[b]<=spent+go||relief(q.x,q.z)<mx(460,summit-95))continue;
   float y=relief(p.x,p.z);bool ok=true;
   for(int t=1;t<=8;t++){
    float h=relief(mix(p.x,q.x,t/8.f),mix(p.z,q.z,t/8.f));
    if(absf(h-y)>.95f*s*.125f){ok=false;break;}y=h;
   }
   if(ok){parent[b]=k;far_[b]=d+s;cost[b]=spent+go;queue.push({cost[b],b});}
  }
 }
 for(int k=winner;k!=-1&&count<160;k=parent[k])path[count++]=point(k);
#else
 count=1;path[0]={x,z};
#endif
}
}
