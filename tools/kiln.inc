// Three still images read from the game's render target. No window, screen
// APIs, input capture, audio input, or save file. Use --kiln for the CLI.
if(kilnStills){
 if(!armed::loaded||!armed::man::ready||!armed::there(armed::flame)||!horde::ready)fail("missing Kiln assets");
 base(1);raid::begin(7021);raid::hush();
 auto pos=raid::atCamp({raid::lying[armed::flame].x,0,raid::lying[armed::flame].z+1.1f});
 player.x=pos.x;player.z=pos.z;resetMotion();
 auto v=raid::pegPose(armed::flame).p-armed::eyeAt();
 player.yaw=atan2(v.x,-v.z);player.pitch=atan2(v.y,len(v.x,v.z));
 if(raid::prompt()!=armed::flame||!raid::use())fail("Kiln unavailable at camp");
 for(int i=0;i<60;i++)::tick(1.f/60);
 auto q=raid::atCamp({4.5f,0,3});
 player.x=q.x;player.z=q.z;resetMotion();
 player.hour=15.3f;
 player.yaw=atan2(raid::ruby.x-player.x,player.z-raid::ruby.z);
 player.pitch=-.077f;
 for(int i=0;i<48;i++)::tick(1.f/60);
 if(armed::now!=armed::flame||armed::act!=armed::Rest)fail("Kiln draw");
 auto frame=[&](const char* name){
  // Check the sight picture using the same skinned mesh that goes
  // into arm.vert. A clear centre ray alone can miss an oversized housing.
  armed::place();
  float lens=armed::armZoom(),aspect=float(width)/height;
  float nearest=1e5f;int visible=0,dial=0;
  for(auto& part:armed::parts)if(!strcmp(part.name,"flame.body")){
   for(int i=part.base;i<part.base+part.nv;i++){
    const auto& v=armed::verts[i];auto m=armed::bones+12*v.bone[0];
    auto row=[&](int j){return m[j]*v.x+m[j+1]*v.y+m[j+2]*v.z+m[j+3];};
    float z=-row(8);if(z<.015f)continue;
    float x=row(0)/(z*lens),y=row(4)/(z*lens);
    if(absf(x)>aspect||absf(y)>1)continue;
    visible++;if(int(v.u)==16&&v.y>.088f&&v.z<.02f&&v.x>.035f)dial++;
    nearest=mn(nearest,len(x,y));
   }
  }
  if(!visible||nearest<.017f)fail("Kiln outside camera or obscuring reticle");
  if(armed::aim<.01f&&!dial)fail("Kiln gauge outside camera");
  printf("%s: %d mesh vertices in view, %d dial, %.1f px centre clearance at 1080p\n",name,visible,dial,nearest*540);
  if(!simOnly){glFinish();save(name);}
  printf("%s  aim %.2f  grip error %.2f mm  tangent %.4f  rounds %d  world %.1f %.1f yaw %.3f pitch %.3f\n",name,armed::aim,armed::man::farHand*1000,armed::armZoom(),armed::rounds[armed::now],player.x,player.z,player.yaw,player.pitch);
  fflush(stdout);
 };
 // Advance gameplay at 60 Hz. The software renderer can skip drawing
 // intermediate frames between stills, retaining two for post processing.
 auto advance=[&](int count,int keep){
  int skip=getenv("OFFLINE_GL")?count-keep:0;
  for(int i=0;i<skip;i++)::tick(1.f/60);
  for(int i=skip;i<count;i++){
   step();
   if(getenv("OFFLINE_GL"))printf("Rendered pose step %d of %d\n",i+1,count);
  }
 };
 if(!simOnly&&!getenv("OFFLINE_GL")){step();iris();}
 advance(18,2);
 frame("Kiln-Ready");
 armed::wantAim=true;
 advance(24,2);
 frame("Kiln-Aim");
 armed::wantAim=false;
 advance(18,0);
 armed::trigger(true);
 advance(21,2);
 if(armed::rounds[armed::now]>=armed::guns[armed::now].mag)fail("Kiln did not fire");
 frame("Kiln-Fire");armed::trigger(false);
 puts("Kiln test complete");return 0;
}
