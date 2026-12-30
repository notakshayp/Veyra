// Independent 30 Hz capture of the actual colour buffer and stereo mixer.
// Synchronous readback is kept out of performance measurements.
static void reelStep(){
 static int frame=0;
 static FILE *picture,*track;
 static int w,h;
 if(frame==0){
  w=width;h=height;
  picture=fopen([[dataFolder stringByAppendingPathComponent:@"walk.rgb"]fileSystemRepresentation],"wb");
  track=fopen([[dataFolder stringByAppendingPathComponent:@"walk.pcm"]fileSystemRepresentation],"wb");
  if(!picture||!track)fail("Could not create the walk recording.");
  record([NSString stringWithFormat:@"Reel %d x %d RGB @30",w/2,h/2]);
 }
 if(w!=width||h!=height)fail("Window changed size while recording.");
 const int n=frame%300,shot=frame/300;
 if(!n){
  player=State();menu=0;showMap=0;ttl=0;player.fixed=1;player.preset=1;
  player.cloud=.11;player.wind=.32;player.mist=.023;
  arrive(shot==0?0:shot==1?2:1);
  player.hour=shot==0?16.33:shot==1?10.7:15.28;
  if(shot==2){player.preset=0;player.cloud=.33;player.wind=.5;}
  float zero[4]={};glActiveTexture(GL_TEXTURE0+optics::unit);
  glBindTexture(GL_TEXTURE_2D,optics::history[optics::current]);
  glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_FLOAT,zero);
  memset(prevCam,0,sizeof prevCam);
 }
 float t=n/300.f;
 keys['W']=n>11&&n<261;keys[16]=shot!=0&&n<221;
 if(shot==0){player.pitch=-.302-.20*sin(t*5.6);player.yaw=.46+.42*t;}
 if(shot==1){player.pitch=-.115-.43*sm(.26,.58,t)+.56*sm(.66,.94,t);player.yaw=-.264;}
 if(shot==2){player.pitch=-.13-.43*sm(.11,.42,t)+.534*sm(.56,.93,t);player.yaw=1.51-.65*sm(.57,.96,t);}
 tick(1.f/30);display();
 short bus[3200];sound(bus,1600);fieldMix(bus,1600);bootsMix(bus,1600);
 fwrite(bus,sizeof bus,1,track);
 static unsigned char* raw=(unsigned char*)malloc(w*h*3);
 static unsigned char* half=(unsigned char*)malloc(w*h*3/4);
 glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);
 glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,raw);
 for(int j=0;j<h/2;++j)for(int i=0;i<w/2;++i)for(int k=0;k<3;++k){
  auto a=raw+((h-2-2*j)*w+2*i)*3+k;
  half[(j*(w/2)+i)*3+k]=(a[0]+a[3]+a[w*3]+a[w*3+3]+2)/4;
 }
 fwrite(half,3,(w/2)*(h/2),picture);
 if(n%30==0)record([NSString stringWithFormat:@"frame %d  x%.2f z%.2f depth %.3f eye %.3f GL %d",frame,player.x,player.z,waterAt(player.x,player.z)-ground(player.x,player.z),eyeHeight-waterAt(player.x,player.z),glGetError()]);
 if(++frame==900){
  fclose(track);fclose(picture);
  record(@"Walk complete");ready=false;[NSApp terminate:nil];
 }
}
