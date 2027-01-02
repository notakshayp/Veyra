#pragma once
// HRD2 bind pose, X left, Z forward. Offsets in millimetres except for
// proportional widths. Move the dental arches, hair and ears with the face.
// Only at import. All four LODs sample the same continuous displacement.
namespace horde {
struct Profile {
 float jaw,chin,drop,cheek,hollow,bridge,brow,socket,temple,twist;
};
static Profile profile(int who){
 static constexpr Profile shape[]={
  {-.15f,  5, 7, 4, 9, 4, 5, 4,-.045f, 3}, // long, narrow mandible
  { .15f,  3,-1, 2, 4,-5, 7, 5, .045f,-2}, // heavy brow, broad chin
  {-.07f, -5, 4, 6,10, 1, 3, 5, .015f,-4}, // recessed chin, high zygoma
  { .05f,  7, 6,-2, 6, 6, 4, 3,-.060f, 2},
  {-.10f, -3,-3, 5, 5,-6, 2, 4, .060f, 4},
  { .11f,  5, 4, 2, 8,-2, 6, 5,-.040f,-3},
  {-.13f,  0, 6, 3, 7, 7, 3, 3, .035f,-2}
 };
 Profile a=shape[who%7];
 int group=who/7;
 a.twist*=group==1?-1.f:group==2?.52f:1.f;
 a.bridge+=group==1?1.5f:group==2?-1.5f:0.f;
 a.chin+=group==1?-1.5f:group==2?1.5f:0.f;
 return a;
}
static V3 sculpt(V3 r,Profile a,V3 eye){
 float x=r.x,ax=absf(x),y=r.y,z=r.z;
 float face=sm(-.02f,.08f,z)*sm(-.075f,-.018f,y)*(1-sm(.14f,.205f,y))*(1-sm(.088f,.122f,ax));
 if(face<=0)return r;
 auto mound=[](float d,float radius){return sm(radius,0,absf(d));};
 float side=clamp(x/.052f,-1,1),ear=sm(.024f,.066f,ax);
 float lower=1-sm(.002f,.067f,y);
 float chin=mound(y+.006f,.042f)*sm(.062f,.104f,z);
 float arch=mound(y-eye.y+.020f,.032f)*mound(ax-.046f,.041f);
 float hollow=mound(y-eye.y+.057f,.037f)*mound(ax-.049f,.032f);
 float brow=mound(y-eye.y-.024f,.029f)*mound(ax-.026f,.044f);
 float socket=mound(y-eye.y,.027f)*mound(ax-eye.x,.035f);
 float nose=mound(ax,.024f)*mound(y-eye.y+.035f,.047f)*sm(.092f,.118f,z);
 float temple=mound(y-eye.y-.03f,.068f)*ear;
 // The exposed side of the face carries the stronger arch. Hollow the
 // temples behind it, vary the brow plane and pull in the alar crease.
 float bias=a.twist*.25f*side;
 // Keep a continuous soft-tissue envelope along the malar arch.
 // Hard creases belong under the lid and beside the nose, not across
 // the entire width of the cheek.
 hollow*=.73f;
 arch*=.77f;
 float plane=mound(ax-.061f,.027f)*mound(y-eye.y-.014f,.047f);
 float wing=mound(ax-.015f,.015f)*mound(y-eye.y+.046f,.019f)*sm(.08f,.109f,z);
 float fold=mound(ax-.022f+.34f*(y-eye.y+.054f),.013f)*mound(y-eye.y+.059f,.027f)*sm(.072f,.108f,z);
 float ramus=mound(y-.012f,.046f)*mound(ax-.055f,.031f)*mound(z-.043f,.056f);
 float skew=a.twist*lower;
 V3 delta={x*(a.jaw*.85f*lower+a.temple*temple)+.001f*(side*(.49f*a.cheek*arch-.47f*a.hollow*hollow)+skew+1.2f*nose*a.twist*.5f),
  .001f*(-a.drop*chin-.32f*a.brow*brow+.53f*skew*side),
  .001f*(a.chin*chin+a.bridge*nose+a.brow*brow-a.socket*socket+
         .60f*a.cheek*arch-a.hollow*hollow*(.64f+.044f*a.twist*side))};
 delta.x+=.001f*side*((a.jaw*29.f-1.f)*ramus-(.53f*a.hollow+1.3f*bias)*plane+
                        (.8f-.25f*a.bridge)*wing+1.8f*bias*arch);
 delta.y+=.001f*(2.8f*bias*arch-(1.8f*bias+.28f*a.brow)*brow-.42f*a.bridge*nose);
 delta.z+=.001f*((1.65f+1.25f*bias)*wing-(1.7f+.7f*bias)*fold+2.2f*bias*brow-
                 (1.9f+.18f*a.hollow)*plane+1.7f*bias*hollow);
 // Flatter, longer cheek planes take grazing light without producing
 // a spike where the infraorbital rim meets the hollow. Uneven muscle
 // loss under the jaw affects both the skin and the attached teeth.
 float masseter=mound(ax-.046f,.031f)*mound(y-.011f,.045f)*mound(z-.070f,.054f);
 float lid=mound(ax-eye.x,.023f)*mound(y-eye.y+.014f,.011f);
 float lip=mound(ax-.026f,.016f)*mound(y-.023f,.017f)*sm(.088f,.114f,z);
 delta.x+=.001f*side*(1.4f*plane-(1.65f+.78f*bias)*masseter);
 delta.y+=.001f*(bias*lip*2.5f-1.2f*masseter);
 delta.z+=.001f*(1.9f*lid-(1.35f+.76f*bias)*lip+1.4f*hollow);
 float alar=mound(ax-.012f,.009f)*mound(y-eye.y+.043f,.014f)*sm(.086f,.113f,z);
 float bag=mound(ax-eye.x,.025f)*mound(y-eye.y+.013f,.010f);
 float chinPad=mound(ax,.027f)*mound(y+.009f,.022f)*sm(.086f,.110f,z);
 delta.x+=side*.0013f*alar;
 delta.z+=.001f*(alar*(1.5f+.44f*bias)+bag*(1.1f-.6f*bias)+2.1f*chinPad);
 delta.y+=.001f*(.87f*bias*bag-.8f*alar);
 // A lowered inner brow points into the bridge. Tear troughs and the
 // hollow under each cheekbone follow that model's own socket spacing.
 float inner=mound(ax-.015f,.024f)*mound(y-eye.y-.019f,.022f);
 float gaunt=clamp((a.hollow-3.f)/7.f);
 float zygoma=mound(ax-.051f,.027f)*mound(y-eye.y+.019f,.020f);
 float loss=mound(ax-.052f,.030f)*mound(y-eye.y+.048f,.032f);
 float snarl=mound(ax-.027f,.020f)*mound(y-.027f,.024f)*sm(.061f,.099f,z);
 float tendon=mound(ax-.059f,.016f)*mound(y-.001f,.040f)*mound(z-.034f,.049f);
 delta.x+=.001f*side*(2.1f*zygoma-(2.2f+2.1f*gaunt)*loss+1.7f*tendon);
 delta.y+=.001f*((2.7f+2.2f*bias)*snarl-(3.6f+1.1f*bias)*inner+1.2f*zygoma);
 delta.z+=.001f*(2.8f*inner+2.1f*zygoma-(2.6f+2.4f*gaunt-bias)*loss-
                 (1.6f+.54f*bias)*snarl-1.45f*socket);
 return r+delta*face;
}
static void sculptCast(){
 for(int i=0;i<castN;i++){
  auto &p=people[i];auto a=profile(i);
  for(auto& l:p.lod)for(int k=l.base;k<l.base+l.nv;k++){
   auto& v=vtx[k];V3 r=V3{v.x,v.y,v.z}-p.J[Head];
   if(absf(r.x)>.124f||r.y<-.077f||r.y>.207f||r.z<-.022f)continue;
   auto deformed=[&](V3 q){return sculpt(q,a,p.eye);};
   V3 at=deformed(r)+p.J[Head];v.x=at.x;v.y=at.y;v.z=at.z;
   // Transport the imported smooth normals by the cofactor of the
   // deformation gradient. UV splits keep their original tangent sign.
   auto axis=[&](V3 d){return (deformed(r+d)-deformed(r-d))*500.f;};
   V3 X=axis({.001f,0,0}),Y=axis({0,.001f,0}),Z=axis({0,0,.001f});
   auto pack=[](signed char* out,V3 u){
    float d=size(u);if(d<.00001f)return;
    u=u*(127.f/d);out[0]=lroundf(u.x);out[1]=lroundf(u.y);out[2]=lroundf(u.z);
   };
   pack(v.n,cross(Y,Z)*v.n[0]+cross(Z,X)*v.n[1]+cross(X,Y)*v.n[2]);
   pack(v.t,X*v.t[0]+Y*v.t[1]+Z*v.t[2]);
  }
 }
}
}
