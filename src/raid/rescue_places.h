// Included inside raid.h, before the mission begins: where the bunker stands, and
// where the light goes up.
// ---- Where -------------------------------------------------------------------------
static bool openGround(float x,float z,float flat,float wide,float high=300){
 if(absf(x)>3500||absf(z)>3500||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024])||inRock(x,z))return false;float g=ground(x,z);if(g<2.4f||g>high||waterAt(x,z)>g-.8f||slopeAt(x,z)>flat||nearTrunk(x,z,wide))return false;
 for(int k=0;k<12;k++){float a=k*TAU/12;for(float d:{wide*.55f,wide}){float X=x+d*cosf(a),Z=z+d*sinf(a),h=ground(X,Z);if(absf(h-g)>.10f+flat*d||waterAt(X,Z)>h-.3f||inRock(X,Z))return false;}}return true;}
static V3 standIn(int slot){static const V3 at[]={{.25f,0,-4.3f},{-1.25f,0,-4.9f},{1.7f,0,-5.0f},{.1f,0,-6.2f}};return at[slot&3];} // on the grass before the door
// Level in front, and behind it a bank that climbs over a roof within a few
// steps: somewhere a door could have been dug in. Gives the way it would look.
static bool hillside(float x,float z,float loose_,float& way){
 if(absf(x)>3400||absf(z)>3400||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024])||inRock(x,z))return false;float g=ground(x,z);if(g<4||g>260||waterAt(x,z)>g-1)return false;
 float dx=ground(x+4,z)-ground(x-4,z),dz=ground(x,z+4)-ground(x,z-4),l=len(dx,dz);if(l/8<.20f)return false;dx/=-l;dz/=-l;way=atan2(dx,-dz); // downhill
 auto h=[&](float side,float out){return ground(x+dx*out-dz*side,z+dz*out+dx*side)-g;};
 for(float s:{-2.f,0.f,2.f}){float back=h(s,-5.6f),mid=h(s,-3.f);if(back<2.25f||back>5.2f||mid<.9f||h(s,-9)<back)return false;if(absf(h(s,1.5f))>.38f*loose_||absf(h(s,4.5f))>.95f*loose_||absf(h(s,7))>1.9f*loose_)return false;}
 if(absf(h(2.4f,0)-h(-2.4f,0))>.55f*loose_)return false;
 for(int i=0;i<4;i++){V3 a=standIn(i);float X=x-dx*a.z-dz*a.x,Z=z-dz*a.z+dx*a.x;if(slopeAt(X,Z)>.45f||nearTrunk(X,Z,.8f))return false;} // and everybody has somewhere to get up
 for(float s:{-3.f,-1.5f,0.f,1.5f,3.f})for(float o:{-5.f,-2.5f,0.f,2.5f,5.f,7.5f}){float X=x+dx*o-dz*s,Z=z+dz*o+dx*s;if(nearTrunk(X,Z,.7f)||inRock(X,Z)||waterAt(X,Z)>ground(X,Z)-.3f)return false;}
 return true;}
static void choosePlaces(RNG& r){ // anywhere at all, and a good way from there
 auto in=[&](float a,float b){return a+(b-a)*r.next();};bool found=false;float face_=0;
 for(int k=0;k<60&&!found;k++){
  V3 a{};bool ok=false;for(int t=0;t<9000&&!ok;t++){a={in(-3300,3300),0,in(-3300,3300)};ok=hillside(a.x,a.z,t<3000?1.f:1.5f,face_);}if(!ok)continue;
  for(int t=0;t<900&&!found;t++){float q=in(0,TAU),d=in(950,1500);V3 b{a.x+d*cosf(q),0,a.z+d*sinf(q)};if(!openGround(b.x,b.z,t<600?.11f:.18f,13,280))continue;
   float steep=0,wet=0;int n=0;for(float f=.04f;f<1;f+=.035f){float x=mix(a.x,b.x,f),z=mix(a.z,b.z,f);steep+=slopeAt(x,z)>.75f;wet+=waterAt(x,z)>ground(x,z)+.9f;++n;}if(steep>n*.18f||wet>n*.22f)continue;
   camp={a.x,ground(a.x,a.z),a.z};pad={b.x,ground(b.x,b.z),b.z};campYaw=face_;found=true;}}
 if(!found){camp={landingPlace.x,ground(landingPlace.x,landingPlace.z),landingPlace.z};pad={standsAt[1].x,ground(standsAt[1].x,standsAt[1].z),standsAt[1].z};campYaw=landingPlace.yaw;}
}
