// Included inside raid.h, before the mission begins: where the bunker stands, and
// where the light goes up.
// ---- Where -------------------------------------------------------------------------
static bool openGround(float x,float z,float flat,float wide,float high=300){
 if(absf(x)>3500||absf(z)>3500||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024])||inRock(x,z))return false;float g=ground(x,z);if(g<2.4f||g>high||waterAt(x,z)>g-.8f||slopeAt(x,z)>flat||nearTrunk(x,z,wide))return false;
 for(int k=0;k<12;k++){float a=k*TAU/12;for(float d:{wide*.55f,wide}){float X=x+d*cosf(a),Z=z+d*sinf(a),h=ground(X,Z);if(absf(h-g)>.10f+flat*d||waterAt(X,Z)>h-.3f||inRock(X,Z))return false;}}return true;}
static V3 standIn(int slot){static const V3 at[]={{.25f,0,-4.3f},{-1.25f,0,-4.9f},{1.7f,0,-5.0f},{.1f,0,-6.2f}};return at[slot&3];} // on the grass beside the slab
// Low, open country: no slope to speak of here, and no mountain standing over it.
static bool lowland(float x,float z,float high,float over){float g=ground(x,z);if(g>high)return false;for(int k=0;k<8;k++){float a=k*TAU/8;for(float d:{45.f,110.f})if(ground(x+d*cosf(a),z+d*sinf(a))>g+over*d/110)return false;}return true;}
static void choosePlaces(RNG& r){ // anywhere at all, and a good way from there
 auto in=[&](float a,float b){return a+(b-a)*r.next();};bool found=false;float face_=0;
 for(int k=0;k<160&&!found;k++){
  V3 a{};bool ok=false;// A spot on the map first, then the nearest sort of place to it that will do: otherwise the widest valley gets nearly everybody.
  float X=in(-3200,3200),Z=in(-3200,3200);for(int t=0;t<700&&!ok;t++){float w=mn(520,90+.9f*t);bool easy=t>260;a={X+in(-w,w),0,Z+in(-w,w)};ok=openGround(a.x,a.z,easy?.12f:.07f,6.5f,easy?130:95)&&lowland(a.x,a.z,easy?130:95,easy?70.f:34.f);}if(!ok)continue;face_=in(0,TAU);
  for(int t=0;t<500&&!found;t++){float q=in(0,TAU),d=in(950,1500);V3 b{a.x+d*cosf(q),0,a.z+d*sinf(q)};if(!openGround(b.x,b.z,t<250?.11f:.18f,13,150)||!lowland(b.x,b.z,150,t<250?44.f:80.f))continue;
   float steep=0,wet=0;int n=0;for(float f=.04f;f<1;f+=.035f){float x=mix(a.x,b.x,f),z=mix(a.z,b.z,f);steep+=slopeAt(x,z)>.75f;wet+=waterAt(x,z)>ground(x,z)+.9f;++n;}if(steep>n*.18f||wet>n*.22f)continue;
   camp={a.x,ground(a.x,a.z),a.z};pad={b.x,ground(b.x,b.z),b.z};campYaw=face_;found=true;}}
 if(!found){camp={landingPlace.x,ground(landingPlace.x,landingPlace.z),landingPlace.z};pad={standsAt[1].x,ground(standsAt[1].x,standsAt[1].z),standsAt[1].z};campYaw=landingPlace.yaw;}
}
