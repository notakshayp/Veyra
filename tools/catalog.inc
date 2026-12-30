// Offline listening room. Reuse the actual DSP and score, with no player data.
raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);
auto openClip=[](const char*id){
 FILE*f=fopen((outDir+"/"+id+".pcm").c_str(),"wb");if(!f)fail("cannot create clip");return f;
};
for(int id=0;id<raid::linesN;id++)if(foley::spokenReady[id]){
 FILE*f=openClip(raid::lines[id].id);const auto&v=foley::spoken[id];
 if(fwrite(v.data(),2,v.size(),f)!=v.size()||fclose(f))fail("cannot write voice");
}
soundscape::engine.c[soundscape::Gain]=1;music::level=1;seed=7321;
const char*scene[]={"Walk","Shore","Woods","Heights","Cave","Heart","Dawn"};
for(int i=0;i<7;i++){
 FILE*f=openClip(scene[i]);foley::mission=i>0;music::landscape=i?i-1:0;
 auto &p=music::player_;if(!i){p.start();p.playing=true;p.sceneLeft=85;}
 float peak=0;
 for(int j=0;j<36*60;j++){
  float t=j/60.f;
  float fear=i==1?.06f+.28f*sm(4,27,t):i==2?.18f+.72f*sm(3,18,t):i==3?.75f-.62f*sm(8,29,t):i==4?.54f+.25f*sm(3,15,t):i==5?1:0;
  music::dread(fear);music::gapBefore=i==2&&t>=16&&t<18;
  short data[1600]={};music::mix_(data,800);
  for(int k=0;k<1600;k++){float stamp=t+k/96000.f;data[k]=short(data[k]*sm(0,.4f,stamp)*(1-sm(33,36,stamp)));peak=mx(peak,absf(data[k]/32768.f));}
  if(fwrite(data,2,1600,f)!=1600)fail("cannot write score");
 }
 if(fclose(f)||peak<.003f||peak>.999f)fail("invalid score");
 printf("%s peak %.3f\n",scene[i],peak);
}
return 0;
