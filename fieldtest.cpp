// Offline field mix verification. Compile from this folder with
// clang++ -std=c++17 -O3 fieldtest.cpp -o build/field/test
#include "src/fieldaudio.h"
#include <chrono>
#include <cmath>
struct Meter{
 long long frames=0;
 double sum[2]={},mean[2]={},peak=0;
 void push(short *p,int n){
  frames+=n;
  for(int j=0;j<n*2;j++){
   float x=p[j]/32768.f;sum[j%2]+=x*x;mean[j%2]+=x;
   if(absf(x)>peak)peak=absf(x);
  }
 }
 static double db(double v){return 20*log10(mx(1.e-8f,v));}
 double rms(){return db(sqrt((sum[0]+sum[1])/(2*frames)));}
 double balance(){return db(sqrt(sum[1]/(sum[0]+1.e-12)));}
};
struct Scenario{
 const char* label;
 float surf,shore,tarn,rain,pan,volume;
 int seconds;
};
int main(int argc,char**argv){
 using namespace soundscape;
 const char* folder=argc>1?argv[1]:"assets/field";
 loadField("/veyratest/does-not-exist/");if(fieldMask)return 2;
 loadField(folder);printf("Field mask %u, %d bytes\n",fieldMask,fieldaudio::used*2);
 if((fieldMask&7)!=7)return 3;
 bool ok=true;
 static const Scenario cases[]={
 {"Beach",1,1,0,0,0,.48f,87},
 {"Offshore",1,0,0,0,0,.48f,54},
 {"Lake",0,0,1,0,0,.48f,46},
 {"Rain",0,0,0,1,0,.48f,33},
 {"Turn left",1,1,0,0,-.9f,.48f,15},
 {"Turn right",1,1,0,0,.9f,.48f,15},
 {"Storm",1,1,0,1,.41f,1,60},
 {"Muted",1,1,0,1,0,0,4},
 {"Inland",0,0,0,0,0,.48f,15}
 };
 int sec=0;
 auto start=std::chrono::steady_clock::now();
 for(const auto& t:cases){
  Meter wet,field;
  publish(Surf,t.surf);publish(Shore,t.shore);publish(Tarn,t.tarn);
  publish(Rain,t.rain);publish(Air,t.rain>.01f?.95f:.51f);publish(Bearing,t.pan);publish(Gain,t.volume);
  int total=t.seconds*48000;
  char path[256];snprintf(path,sizeof path,"build/field/%s.raw",t.label);FILE* f=fopen(path,"wb");
  short buf[1024],dry[1024];
  for(int i=0;i<total;){
   int n=(int)mn(479,total-i);
   if(t.volume==1&&!(i/479%34))__atomic_add_fetch(&latestStep,1,__ATOMIC_RELEASE);
   sound(buf,n);memcpy(dry,buf,n*4);
   fieldMix(buf,n);
   if(i>=48000){
    wet.push(buf,n);
    for(int a=0;a<2*n;a++)dry[a]=buf[a]-dry[a];
    field.push(dry,n);
    if(f&&i<48000*12)fwrite(buf,n*4,1,f);
   }
   i+=n;
  }
  if(f)fclose(f);
  printf("%10s   field %5.1f dBFS   mixed %5.1f   peak %5.1f   R-L %+5.1f dB\n",t.label,field.rms(),wet.rms(),Meter::db(wet.peak),wet.balance());
  ok&=wet.peak<.99&&(!t.volume?wet.peak<.00005:wet.rms()>-80);
  if(absf(t.pan)>.8f)ok&=wet.balance()*t.pan>2;
  sec+=t.seconds;
 }
 auto time=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 printf("%d seconds generated in %.2f s. %s\n",sec,time,ok?"PASS":"FAIL");
 return !ok;
}
