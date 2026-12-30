// Decode the shipped clips without opening a window or touching player data.
raid::loadStudio(@"assets/horde");raid::loadCast(@"assets/horde",nil);
auto verify=[](const foley::Take&t){
 int peak=0;for(short s:t)peak=std::max(peak,abs(int(s)));
 if(peak<250||peak>=32767||t.size()<2000)fail("bad audio take");
};
int voices=0,fx=0;
for(int i=0;i<raid::linesN;i++){
 for(int j=0;j<i;j++)if(!strcmp(raid::lines[i].id,raid::lines[j].id))fail("duplicate cue");
 if(foley::spokenReady[i]){verify(foley::spoken[i]);++voices;}
}
for(auto&group:foley::cast)for(auto&t:group)verify(t);
for(auto&t:foley::studio)if(!t.empty()){verify(t);++fx;}
printf("%d voiced lines, %d effect mappings, 8 x 8 creature takes\n",voices,fx);
if(voices!=59||fx!=40)fail("incomplete sound bank");
auto file=fopen((outDir+"/radio.pcm").c_str(),"wb");if(!file)fail("cannot write audition");
for(int id:{raid::Boat3,raid::Boat4,raid::Boat5,raid::Shot1,raid::Mouth1,raid::Mouth2,raid::Heart1,raid::Lure2,raid::After2,raid::After4}){
 const auto&t=foley::spoken[id];verify(t);
 printf("%s %.2f s\n",raid::lines[id].id,t.size()/48000.);
 if(fwrite(t.data(),2,t.size(),file)!=t.size())fail("short recording");
 std::vector<short> pause(id==raid::Mouth2?4800:19000);
 fwrite(pause.data(),2,pause.size(),file);
}
if(fclose(file))fail("cannot close recording");
puts("PASS radio");return 0;
