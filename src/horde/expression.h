#pragma once
// Bind-space weights for the two Rocketbox head layouts. Built once, before
// mesh upload. The lip seams are at different heights and the two sets of
// teeth already exist on separate islands in the source atlas.
namespace horde {
struct Expression { unsigned char jaw, lip, brow, cheek; };
static Expression weightsFor(const Vert&v,const Person&p){
 float y=v.y-p.J[Head].y,x=absf(v.x),z=v.z-p.J[Head].z;
 if(x>.090f||y<-.113f||y>.17f||z<.012f)return {};
 // Separate crowns and recessed gum beds in the close mesh.
 // They rotate as rigid groups, independent of lip, brow and cheek.
 if(v.u>=2.f){
  bool lower=(v.u<3.f)||(v.u>=6.f&&v.u<7.f);
  return {(unsigned char)(lower?255:0),0,0,0};
 }
 float centre=p.lipY;
 float upper=centre+.002f,lower=centre-.002f;
 float front=sm(.030f,.105f,z),side=sm(.078f,.019f,x);
 float jaw=sm(upper+.016f*(1-side),lower-.018f*(1-side),y)*sm(.015f,.090f,z)*sm(-.112f,-.038f,y);
 // Never tug the globe, teeth or gums with lid or lip muscles.
 if(v.u>.58f&&v.u<.74f&&v.v>.37f&&v.v<.52f&&absf(y-p.eye.y)<.026f)return {};
 // Inner and outer lip vertices share positions but use different
 // texture islands. Both must receive the same weights at the seam.
 float lip=sm(lower,upper,y)*sm(centre+.024f,upper,y)*sm(.048f,.018f,x)*sm(.096f,.114f,z);
 float brow=sm(.039f,0.f,absf(y-p.eye.y-.021f))*sm(.060f,.018f,x)*front;
 float hollow=sm(.031f,.006f,absf(y-p.eye.y+.053f))*sm(.028f,.008f,absf(x-.047f))*front;
 auto pack=[](float k){return (unsigned char)(clamp(k)*255+.5f);};
 return {pack(jaw),pack(lip),pack(brow),pack(hollow)};
}
static std::vector<Expression> bindFaces(){
 std::vector<Expression> result(vtx.size());
 if(human)for(int i=0;i<castN;i++){
  auto& p=people[i];
  for(int l=0;l<2;l++){
   auto& part=p.lod[l];
   for(int j=0;j<part.ns;j++){
    auto index=idx[part.first+j];result[index]=weightsFor(vtx[index],p);
   }
  }
 }
 return result;
}
}
