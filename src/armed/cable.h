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
// The spring gate opens inward, returns over the vest eye, then locks.
static void clasp(V3 top,V3 down,float open=0,float lock=0){
 V3 right=cross(down,{0,0,-1});
 right=size(right)<.01f?V3{1,0,0}:unit(right);
 barrel(top,down,.042f,.013f,Rubber);
 barrel(top+down*.025f,down,.021f,.014f,Steel);
 barrel(top+down*.009f,down,.006f,.0135f,Gate);
 auto point=[&](float a){return top+down*(.094f-.052f*cosf(a))+right*(.029f*sinf(a)*(1+.17f*cosf(a)));};
 Tube ring;
 for(int j=0;j<=24;j++){
  float a=mix(2.27f,TAU+.93f,j/24.f);
  ring.ring(point(a),point(a+.01f)-point(a-.01f),.006f,Steel);
 }
 V3 a=point(.93f),b=point(2.27f);
 V3 latch=lerp(a,b+(a-b)*.69f-right*.042f,open);
 V3 axis=unit(latch-b);barrel(b,axis,size(latch-b),.0056f,Steel);
 // Lock collar slides across the seam. Leave a gap
 // exposed while the gate is open, then seat against the steel stop.
 barrel(a+axis*.001f,axis,.009f,.007f,Steel);
 V3 sleeve=b+axis*(.005f+.024f*lock);
 barrel(sleeve,axis,.040f,.011f,Gate);
 for(int i=0;i<4;i++)barrel(sleeve+axis*(.005f+.008f*i),axis,.003f,.012f,Gate);
 barrel(b,axis,.004f,.008f,Steel);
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
// Free legs hang under the load. Opposite knees tuck on different
// beats, with the boots trailing the acceleration of the harness.
static float slingPose[man::Bones*12];
static bool rider=false;
static void body(Q facing,V3 eye,float load,float lean,float t){
 using namespace man;
 rider=true;
 for(int b=0;b<Bones;b++)put(slingPose+12*b,facing,facing.turn(bind[b]-eye),bind[b]);
 for(int j=0;j<2;j++){
  int thigh=j?LegR:LegL,knee=thigh+Calf1;
  float beat=.13f*sinf((j?2.37f:2.14f)*t+j*PI)+.048f*cosf(4.02f*t+j);
  float angle=.08f+load*(.78f+.14f*j+beat)-lean*.7f;
  Q upper=spin({0,1,0},(j?-1:1)*(.16f+.14f*load))*spin({1,0,0},-angle);
  Q lower=upper*spin({1,0,0},.13f+load*(.55f+.18f*j-.42f*beat)+lean);
  V3 joint=bind[thigh]+upper.turn(bind[knee]-bind[thigh]);
  for(int b=thigh;b<thigh+6;b++){
   Q q=b<knee?upper:lower;V3 p=b<knee?bind[thigh]:joint;
   p=p+q.turn(bind[b]-bind[b<knee?thigh:knee]);
   put(slingPose+12*b,facing*q,facing.turn(p-eye),bind[b]);
  }
 }
}
static void drawBody(){
 if(!rider||!man::ready)return;
 glUniform4fv(glGetUniformLocation(armP,"bones[0]"),man::Bones*3,slingPose);
 glUniform4f(glGetUniformLocation(armP,"armLens"),lensNow()*width/height,lensNow(),passId==2?1:0,0);
 glBindVertexArray(man::va_);
 for(auto&p:man::pieces_)if(p.group==1||p.group==3){
  glUniform1i(glGetUniformLocation(armP,"cloth"),p.mat==4?4:3);
  if(passId!=2)for(int j=0;j<2;j++){glActiveTexture(GL_TEXTURE0+unitA+j);glBindTexture(GL_TEXTURE_2D,man::own[p.mat][j]);}
  glDrawElements(GL_TRIANGLES,p.ni,GL_UNSIGNED_INT,(void*)(size_t(p.first)*4));
 }
 glBindVertexArray(va);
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
 glUniform4f(glGetUniformLocation(armP,"armLens"),lensNow()*width/height,lensNow(),passId==2?1:0,-1);
 glUniform1i(glGetUniformLocation(armP,"cloth"),5);
 glBindVertexArray(array_);
 glDrawElements(GL_TRIANGLES,int(elements.size()),GL_UNSIGNED_INT,nullptr);
 glBindVertexArray(va);
}
}}
