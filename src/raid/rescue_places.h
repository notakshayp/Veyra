// Included inside raid.h, before the mission begins: where the bunker stands, and
// where the light goes up.
// ---- Where -------------------------------------------------------------------------
static bool openGround(float x,float z,float flat,float wide,float high=300){
 if(absf(x)>3500||absf(z)>3500||(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024])||inRock(x,z))return false;float g=ground(x,z);if(g<2.4f||g>high||waterAt(x,z)>g-.8f||slopeAt(x,z)>flat||nearTrunk(x,z,wide))return false;
 for(int k=0;k<12;k++){float a=k*TAU/12;for(float d:{wide*.55f,wide}){float X=x+d*cosf(a),Z=z+d*sinf(a),h=ground(X,Z);if(absf(h-g)>.10f+flat*d||waterAt(X,Z)>h-.3f||inRock(X,Z))return false;}}return true;}
static void choosePlaces(RNG& r){ // anywhere at all, and a good way from there
 auto in=[&](float a,float b){return a+(b-a)*r.next();};bool found=false;
 for(int k=0;k<60&&!found;k++){
  V3 a{};bool ok=false;for(int t=0;t<4000&&!ok;t++){a={in(-3300,3300),0,in(-3300,3300)};ok=openGround(a.x,a.z,t<2500?.14f:.22f,7.5f,240);}if(!ok)continue;
  for(int t=0;t<900&&!found;t++){float q=in(0,TAU),d=in(950,1500);V3 b{a.x+d*cosf(q),0,a.z+d*sinf(q)};if(!openGround(b.x,b.z,t<600?.11f:.18f,9,280))continue;
   float steep=0,wet=0;int n=0;for(float f=.04f;f<1;f+=.035f){float x=mix(a.x,b.x,f),z=mix(a.z,b.z,f);steep+=slopeAt(x,z)>.75f;wet+=waterAt(x,z)>ground(x,z)+.9f;++n;}if(steep>n*.18f||wet>n*.22f)continue;
   camp={a.x,ground(a.x,a.z),a.z};pad={b.x,ground(b.x,b.z),b.z};found=true;}}
 if(!found){camp={landingPlace.x,ground(landingPlace.x,landingPlace.z),landingPlace.z};pad={standsAt[1].x,ground(standsAt[1].x,standsAt[1].z),standsAt[1].z};}
 campYaw=atan2(pad.x-camp.x,camp.z-pad.z)+in(-.5f,.5f);}
