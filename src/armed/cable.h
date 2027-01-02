#pragma once
// A swept tube in the same eye space and depth buffer as the support hand.
// The frame is transported along the bend so the braid cannot flip at a joint.
namespace armed { namespace cable {
enum Finish { Braid, Steel, Gate, Rubber };
static std::vector<Vert> vertices;
static std::vector<unsigned> elements;
struct Tube {
 static constexpr int sides=12;
 V3 previous{},radial{1,0,0};
 int rings=0;
 float length=0;
 void ring(V3 centre,V3 axis,float radius,Finish surface){
  if(rings)length+=size(centre-previous);
  previous=centre;
  axis=unit(axis);
  if(absf(dot(radial,axis))>.995f)radial=absf(axis.y)<.8f?V3{0,1,0}:V3{0,0,1};
  V3 across=unit(cross(axis,radial));radial=cross(across,axis);
  unsigned start=unsigned(vertices.size());
  for(int i=0;i<=sides;i++){
   float u=float(i)/sides;
   V3 normal=radial*cosf(TAU*u)+across*sinf(TAU*u),p=centre+normal*radius;
   Vert v{};v.x=p.x;v.y=p.y;v.z=p.z;v.u=u;v.v=length;
   auto pack=[](signed char* out,V3 d){out[0]=d.x*127;out[1]=d.y*127;out[2]=d.z*127;};
   pack(v.n,normal);pack(v.t,axis);v.n[3]=127;v.t[3]=surface*40;
   vertices.push_back(v);
   if(i&&rings){
    unsigned b=start+i,a=b-sides-1;
    elements.insert(elements.end(),{a-1,a,b,b,b-1,a-1});
   }
  }
  rings++;
 }
};
static void barrel(V3 p,V3 axis,float length,float r,Finish surface){
 Tube tube;
 for(float t:{0.f,.09f,.91f,1.f})tube.ring(p+axis*(length*t),axis,r*(t==0||t==1?.77f:1.f),surface);
}
// Swage, locking D and a contrasting knurled screw sleeve.
static void clasp(V3 top,V3 down,bool connected){
 V3 right=unit(cross(down,{0,0,-1}));
 if(size(cross(down,{0,0,-1}))<.01f)right={1,0,0};
 barrel(top,down,.050f,.014f,Rubber);
 barrel(top+down*.033f,down,.023f,.0155f,Steel);
 barrel(top+down*.013f,down,.008f,.0145f,Gate);
 Tube ring;
 auto point=[&](float a){return top+down*(.102f-.052f*cosf(a))+right*(.028f*sinf(a)*(1+.17f*cosf(a)));};
 for(int j=0;j<=24;j++){
  float a=TAU*j/24;
  ring.ring(point(a),point(a+.01f)-point(a-.01f),.006f,Steel);
 }
 V3 a=point(1.21f),b=point(2.01f);
 barrel(a,unit(b-a),size(b-a),.0095f,Gate);
 if(connected)barrel(top+down*.149f,down,.48f,.011f,Rubber);
}
static void line(const V3* points,int count,float radius){
 Tube rope;
 for(int i=0;i<count;i++){
  V3 a=points[i?i-1:i],b=points[i+1<count?i+1:i];
  rope.ring(points[i],b-a,radius,Braid);
 }
}
static V3 palm(){
 using namespace man;
 V3 middle=man::bind[ArmL+Finger+6],wrist=man::bind[ArmL+Hand];
 V3 normal=unit(cross(middle-wrist,man::bind[ArmL+Finger+3]-man::bind[ArmL+Finger+12]));
 V3 centre=lerp(wrist,middle,.94f)+normal*.028f;
 auto row=[&](int k){const float* a=viewMats+(ArmL+Hand)*12+k;return a[0]*centre.x+a[1]*centre.y+a[2]*centre.z+a[3];};
 return {row(0),row(4),row(8)};
}
static U array_=0,vertexBuffer=0,indexBuffer=0;
static void upload(){
 if(elements.empty())return;
 if(!array_){
  glGenVertexArrays(1,&array_);glBindVertexArray(array_);
  glGenBuffers(1,&vertexBuffer);glGenBuffers(1,&indexBuffer);
  glBindBuffer(GL_ARRAY_BUFFER,vertexBuffer);man::layout_();
 }
 glBindVertexArray(array_);
 glBindBuffer(GL_ARRAY_BUFFER,vertexBuffer);
 glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vert),vertices.data(),GL_STREAM_DRAW);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexBuffer);
 glBufferData(GL_ELEMENT_ARRAY_BUFFER,elements.size()*sizeof(unsigned),elements.data(),GL_STREAM_DRAW);
}
static void render(){
 if(elements.empty())return;
 glUniform4f(glGetUniformLocation(armP,"armLens"),armZoom()*width/height,armZoom(),passId==2?1:0,-1);
 glUniform1i(glGetUniformLocation(armP,"cloth"),5);
 glBindVertexArray(array_);
 glDrawElements(GL_TRIANGLES,int(elements.size()),GL_UNSIGNED_INT,nullptr);
 glBindVertexArray(va);
}
}}
