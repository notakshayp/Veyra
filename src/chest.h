#pragma once
// The camera is strapped to a chest. Nothing here is a shake laid over the
// picture: every movement starts with something the body does (a breath, a
// boot coming down, weight thrown into a turn, a stock against the shoulder)
// and is carried to the lens by springs that overshoot and settle. All of it
// moves the world, the gun and its sights together, after they are drawn, so
// it can never spoil an aim. The springs run in fixed small steps, the same at
// 30 frames a second and at 120.
namespace cam {
constexpr int unitDirt=78;
static U dirtT=0;
// Track focus changes without drawing from the combat or weather RNG.
struct Focus {
 U arrival=~0u,serial=0;
 float lock=0,time=1,duration=.4f,power=0,value=0;
 bool reload=false,fast=false,near=false,turn=false;
 void update(float dt,float speed,float spin,bool enabled){
  if(!enabled||arrival!=cameraArrival){*this={};arrival=cameraArrival;if(!enabled)return;}
  bool loading=armed::act==armed::Reloading;
  bool close=armed::crowding>.45f||armed::sideGuard>.4f;
  bool moving=speed>(fast?3.6f:5.0f);
  bool turning=absf(spin)>(turn?1.2f:2.55f);
  float pull=loading&&!reload?1.f:close&&!near?.70f:!moving&&fast?.78f:turning&&!turn?.50f:0.f;
  reload=loading;fast=moving;near=close;turn=turning;
  lock-=dt;
  if(armed::wantAim||armed::aim>.03f){value=0;time=1;return;}
  if(pull>0&&lock<=0){
   U bits=hash1(arrival*2654435761u+ ++serial*977u+U(elapsed*60));
   lock=2.8f+float(bits&255)*.012f;
   power=pull*(.78f+.22f*float((bits>>8)&255)/255);
   duration=.29f+.00062f*float((bits>>16)&255);time=0;
  }
  time+=dt;
  float u=time/duration;
  // A fast search and a much smaller correction on the way back.
  value=power*(sm(0,.24f,u)*(1-sm(.27f,.71f,u))+.14f*sm(.67f,.81f,u)*(1-sm(.81f,1,u)));
 }
};
struct Body{Focus focus;armed::Spring roll,x,y,lean,shot,shotX;float breath=0,fwd=0,side=0,yaw=0,spin=0,rate=0,due=-1,power=0,gust=1,wasSince=9;int foot=0;bool air=false;float fall=0;};
static Body b_;
static float wander(float t,float seed){ // slow, smooth and never the same twice
 float i=fl(t),f=t-i;f=f*f*(3-2*f);auto h=[&](float k){return float(hash1(U(int(k))*2654435761u+U(seed*977))&0xffff)/32767.5f-1;};return mix(h(i),h(i+1),f);}
static float loose(){return (views::active()?views::rig().motion:1.f)*dial[Sway]*(armed::raid_soft()?.23f:.59f);}
static void carry(float dt){
 auto&p=player;auto&b=b_;dt=mn(dt,.1f);if(dt<=0)return;
 float a=cosf(p.yaw),s=sinf(p.yaw),fwd=vx*s-vz*a,side=vx*a+vz*s,speed=len(vx,vz),go=clamp(speed/7.f),aimed=armed::aim*armed::aim,calm=1-.70f*aimed;
 float turned=armed::man::round_(p.yaw-b.yaw);b.yaw=p.yaw;if(absf(turned)>.7f)turned=0;b.rate=clamp(turned/dt,-9.f,9.f);b.spin+=(b.rate-b.spin)*(1-expf(-dt*14));
 float push=(fwd-b.fwd)/dt,shove=(side-b.side)/dt;b.fwd=fwd;b.side=side;push=clamp(push,-26.f,26.f);shove=clamp(shove,-26.f,26.f);
 // A boot comes down: a short knock, harder at a run, never twice the same, and
 // to the side the foot is on.
 if(foot!=b.foot){int which=foot&1?1:-1;b.foot=foot;b.gust=.72f+.56f*(.5f+.5f*wander(foot*.77f+3,5));if(speed>.5f&&!airborne){float k=mix(.30f,1.f,sm(1.5f,7.f,speed))*b.gust*calm;b.y.v-=.34f*k;b.roll.v+=.44f*k*which;b.x.v+=.11f*k*which;b.lean.v+=.10f*k;}}
 if(airborne){b.air=true;b.fall=mn(b.fall,lift_);}else if(b.air){b.air=false;float k=clamp(-b.fall*.09f,0.f,1.1f);b.y.v-=1.5f*k;b.roll.v+=.9f*k*wander(elapsed*3,9);b.lean.v+=.5f*k;b.fall=0;}
 // The shot reaches the chest a moment after it has reached the hands.
 if(armed::sinceShot<b.wasSince-.001f){b.due=.018f;b.power=armed::now==3?1.9f:armed::now==2?1.15f:armed::now==1?armed::signal_.held?1.5f:.62f:armed::now==4?.55f:.85f;}b.wasSince=armed::sinceShot;
 if(b.due>=0&&(b.due-=dt)<0){// The strap takes the kick after the hands. Attenuate it when braced.
  float k=b.power*(1-.35f*aimed);
  if(worn()&&!armed::raid_soft())k*=1.f+.54f*(1-aimed);
  if(views::port()&&!armed::raid_soft()){
   float torque=k*(1-aimed)*(.74f+.26f*wander(elapsed*23,37));
   b.shotX.v+=.21f*torque;b.roll.v-=.28f*torque;b.shot.v+=.17f*torque;
  }
  b.shot.v+=.62f*k*(.8f+.4f*wander(elapsed*37,2));b.shotX.v+=.34f*k*wander(elapsed*53,3);b.roll.v+=.42f*k*wander(elapsed*41,4);b.lean.v-=.16f*k;}
 // Breath, faster and deeper after effort, and the small corrections nobody
 // knows they are making.
 float work=armed::exertion;b.breath+=dt*(.24f+.34f*work)*(1+.14f*wander(elapsed*.21f,11));float lung=sinf(TAU*b.breath),lift=(lung+.28f*sinf(2*TAU*b.breath+.7f))*(.0021f+.0040f*work);
 float t=elapsed,rx=.0030f*wander(t*.63f,1)+.0011f*wander(t*2.3f,2),wx=.0017f*wander(t*.51f,3)+.0007f*wander(t*2.7f,4),wy=.0014f*wander(t*.57f,5)+.0006f*wander(t*2.9f,6);
 float swing=sinf(gait)*b.gust*(airborne?0.f:1.f);
 float roll=(.030f*go*swing-.0135f*b.spin*(.35f+.65f*sm(.3f,3.f,absf(b.spin)))+.0048f*side+.0024f*shove*.25f+rx)*calm;
 float x=(.0085f*go*swing-.0016f*b.spin+.0007f*shove+wx)*calm,y=(-.0060f*go*(1-absf(cosf(gait)))+lift+wy-.0009f*push*.4f)*calm;
 if(armed::chestRig()&&!armed::raid_soft()){
  // A torso settles after a change of bearing. Keep it independent
  // from the hand springs, and reduce the response when braced.
  float free=(1-aimed)*(views::port()?1.f:.68f);
  roll+=free*(.016f*swing*go-.0065f*b.spin+.0012f*shove);
  x+=free*(.006f*go*swing-.0018f*b.spin);
  y+=free*(.0045f*go*cosf(2*gait-.45f)-.00034f*push);
 }
 b.roll.go(roll,15.5f,.70f,dt);b.x.go(x,14,.66f,dt);b.y.go(y,17,.65f,dt);b.lean.go(clamp(.0032f*fwd+.0011f*push,-.05f,.055f)*calm,8.5f,.42f,dt);b.shot.go(0,34,.30f,dt);b.shotX.go(0,30,.30f,dt);
 float k=loose();cam::roll=clamp(b.roll.x*k*.79f,-.092f,.092f);cam::x=clamp((b.x.x+b.shotX.x*.35f)*k,-.05f,.05f);cam::y=clamp((b.y.x+b.shot.x*.35f)*k,-.06f,.06f);cam::zoom=clamp(b.lean.x*k,-.06f,.08f);
 cam::shock=mn(1,absf(b.shot.x)*42);cam::haste+=(mn(1,absf(b.spin)*.30f+go*.45f+cam::shock*.5f)-cam::haste)*(1-expf(-dt*10));
}
// What years of hands, weather and cloth have left on the glass over the lens.
// Painted once, fixed to the lens, and hardly there until light strikes it.
// red: grease, prints and clouding. green: scratches and dust. blue: dried drops.
static void soil(){
 const int W=768,H=480;std::vector<float> g(W*H),s(W*H),w(W*H);RNG r{hash1(90417u)};auto any=[&](float a,float b){return a+(b-a)*r.next();};
 auto n2=[&](float x,float y,U k){float i=fl(x),j=fl(y),u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);auto h=[&](float a,float b){return float(hash1(U(int(a)+4096)*73856093u^U(int(b)+4096)*19349663u^k)&0xffff)/65535.f;};return mix(mix(h(i,j),h(i+1,j),u),mix(h(i,j+1),h(i+1,j+1),u),v);};
 auto fb=[&](float x,float y,U k){return .52f*n2(x,y,k)+.27f*n2(x*2.1f+3,y*2.1f,k+7)+.14f*n2(x*4.3f,y*4.3f+5,k+13)+.07f*n2(x*9.1f,y*9.1f,k+29);};
 struct Print{float x,y,a,sx,sy;};const Print prints[]={{.13f,.27f,.5f,.075f,.105f},{.20f,.18f,.7f,.070f,.10f},{.86f,.76f,-.6f,.08f,.115f},{.90f,.20f,.25f,.065f,.095f},{.42f,.93f,1.2f,.07f,.095f}};
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){float u=(i+.5f)/W,v=(j+.5f)/H,X=u*1.6f,rim=len((u-.5f)*2.f,(v-.5f)*2.f),out=mix(.22f,1.f,sm(.25f,1.05f,rim));
  float ca=.88f,sa=.47f,wx=X*ca+v*sa,wy=-X*sa+v*ca,wipe=sm(.50f,.80f,fb(wx*1.7f,wy*11,3))*sm(.40f,.66f,fb(X*2.1f+4,v*2.1f,17)),haze=sm(.42f,.85f,fb(X*2.7f,v*2.7f+9,31))*.45f,edge=sm(.80f,1.35f,rim+.35f*(fb(X*3,v*3,43)-.5f))*.8f,q=0;
  for(auto&k:prints){float dx=(u-k.x)*1.6f,dy=v-k.y,c=cosf(k.a),d=sinf(k.a),x=(dx*c+dy*d)/k.sx,y=(-dx*d+dy*c)/k.sy,l=len(x,y);if(l>1.15f)continue;float ridge=.5f+.5f*sinf(26*len(x*1.15f+.10f*sinf(y*3),y*.72f-.42f)+2.6f*n2(x*2.2f+9,y*2.2f+9,71));q=mx(q,(1-sm(.62f,1.10f,l))*(.30f+.70f*ridge)*(.35f+.65f*sm(.30f,.62f,fb(x*1.9f+20,y*1.9f+20,83))));}
  g[j*W+i]=clamp((wipe*.62f+haze*.42f+edge+q*.80f)*out);}
 auto dot_=[&](std::vector<float>&to,float x,float y,float R,float a){int R_=int(R)+2;for(int j=int(y)-R_;j<=int(y)+R_;j++)for(int i=int(x)-R_;i<=int(x)+R_;i++)if(i>=0&&j>=0&&i<W&&j<H){float k=1-sm(R*.55f,R+.8f,len(i-x,j-y));float&t=to[j*W+i];t=mx(t,k*a);}};
 for(int k=0;k<64;k++){float x=any(0,W),y=any(0,H),a=any(0,TAU),bend=any(-.006f,.006f),L=any(18,130),deep=any(.16f,.62f);if(len(x/W-.5f,y/H-.5f)<.20f)deep*=.35f;for(float l=0;l<L;l+=.7f){a+=bend;x+=cosf(a)*.7f;y+=sinf(a)*.7f;dot_(s,x,y,.45f,deep*sinf(PI*l/L)*(.55f+.45f*n2(l*.2f,k,91)));}}
 for(int k=0;k<340;k++){float q=any(0,1);dot_(s,any(0,W),any(0,H),.6f+2.2f*q*q*q,any(.18f,.75f));}
 for(int k=0;k<34;k++){float x=any(0,W),y=any(0,H),R=any(4,19),a=any(.25f,.8f);if(len(x/W-.5f,y/H-.5f)<.22f)a*=.3f;int R_=int(R*1.3f)+2;for(int j=int(y)-R_;j<=int(y)+R_;j++)for(int i=int(x)-R_;i<=int(x)+R_;i++)if(i>=0&&j>=0&&i<W&&j<H){float l=len(i-x,(j-y)*1.08f)/R+.16f*(n2(i*.13f,j*.13f,k*7+3)-.5f);w[j*W+i]=mx(w[j*W+i],a*(sm(.70f,.93f,l)*(1-sm(.97f,1.12f,l))+.20f*(1-sm(.8f,1.f,l))));}}
 std::vector<unsigned char> px(W*H*4);for(int i=0;i<W*H;i++){px[i*4]=(unsigned char)(255*clamp(g[i]));px[i*4+1]=(unsigned char)(255*clamp(s[i]));px[i*4+2]=(unsigned char)(255*clamp(w[i]));px[i*4+3]=255;}
 glGenTextures(1,&dirtT);glActiveTexture(GL_TEXTURE0+unitDirt);glBindTexture(GL_TEXTURE_2D,dirtT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());glActiveTexture(GL_TEXTURE0);
}
static void lens(U post,bool cut){ // everything the last pass has to know about the glass
 bool on=worn();if(on&&!dirtT)soil();static armed::V3 was;armed::V3 at=armed::root.at({0,0,-.35f});armed::V3 d=at-was;was=at;if(armed::size(d)>.25f)d={};float z=armed::armZoom(),dep=.55f;
 auto u4=[&](const char*n,float a,float b,float c,float e){glUniform4f(glGetUniformLocation(post,n),a,b,c,e);};
 const bool rig=views::active()&&!on;
 b_.focus.update(mn(opticalDT,.1f),len(vx,vz),b_.spin,views::port()&&!cut&&
    !armed::raid_soft()&&horde::dreamNow[3]>0&&armed::on&&dial[Sway]>.01f);
 u4("portLens",views::port()?1.f:0.f,b_.focus.value*mn(1,loose()),on?wideOpen():0.f,0);
 u4("mount",rig?views::curve():0,rig?views::rig().soft:0,rig?1.f:0,rig?views::rig().motion:0);
 // The world reprojection knows the eye rotation, but the sensor also
 // travels relative to the eye. Integrate its own travel into that shutter.
 static float lastX,lastY,lastRoll;
 static bool active=false;
 static U arrival=~0u;
 float k=on&&active&&!cut&&arrival==cameraArrival&&!armed::raid_soft()?
   (1-.72f*armed::aim)*mn(1,loose()):0.f;
 u4("strapDelta",clamp(x-lastX,-.014f,.014f)*k,clamp(y-lastY,-.014f,.014f)*k,
    clamp(roll-lastRoll,-.032f,.032f)*k,0);
 active=on;arrival=cameraArrival;lastX=x;lastY=y;lastRoll=roll;
 u4("body",roll,x,y,on);u4("glass",blood,wet,seed,fmodf(elapsed,600));glUniform2f(glGetUniformLocation(post,"jelly"),clamp(b_.spin*.005f,-.022f,.022f)*mn(1,loose()),shock*mn(1,loose()));
 {float a_,b_1,c_;bend(a_,b_1,c_);u4("bent",a_,b_1,c_,dial[Soft]);}u4("lensIs",dial[Flare],dial[Fringe],dial[Rim],zoom);u4("sensor",dial[Grease],dial[Glow],dial[Contrast],dial[Tone]);
 {float w=clamp((dial[White]-6500)/3000,-1.f,1.f);glUniform4f(glGetUniformLocation(post,"balance"),1+.135f*w,1+.012f*w,1-.150f*w,dial[Expose]);}
 {armed::V3 m=(armed::root*armed::pose[0]).at(armed::boreTip());float far_=-m.z;bool lit=on&&armed::on&&armed::flashNow>.03f&&far_>.05f;u4("spark_",lit?.5f+.5f*m.x*height/(far_*z*width):.5f,lit?.5f+.5f*m.y/(far_*z):.5f,lit?armed::flashNow:0,0);}
 u4("armMove",clamp(d.x/(z*dep)*.5f*height/width,-.020f,.020f)*open(opticalDT),clamp(d.y/(z*dep)*.5f,-.020f,.020f)*open(opticalDT),armed::aim,dial[Soft]);
 glUniform1i(glGetUniformLocation(post,"dirtTex"),unitDirt);if(dirtT){glActiveTexture(GL_TEXTURE0+unitDirt);glBindTexture(GL_TEXTURE_2D,dirtT);glActiveTexture(GL_TEXTURE0);}
}
}
