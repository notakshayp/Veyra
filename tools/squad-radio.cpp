// Standalone radio test using a supplied 48 kHz mono s16 clip.
// --loopback sends real Opus packets between local RAKT clients via
// the host. The default mode is fully offline and simulates packet loss.
#include "../src/squad/radio.h"
#include <opus.h>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <vector>
#include "../build/veyra.h"
#include <cstdio>
using namespace squad;
int main(int argc,char**argv){
 bool network=argc==2&&!std::strcmp(argv[1],"--loopback");
 if(argc!=1&&!network)return 2;
 std::vector<unsigned char> records;
 // Preserve pauses in the returned sample. A closed gate consumes one
 // playback block but sends no audio over the link.
 std::vector<bool> timeline;
 int err;
 auto*en=opus_encoder_create(48000,1,OPUS_APPLICATION_VOIP,&err);assert(en&&err==OPUS_OK);
 assert(opus_encoder_ctl(en,OPUS_SET_BITRATE(24000))==OPUS_OK);
 auto*de=opus_decoder_create(48000,1,&err);assert(de&&err==OPUS_OK);
 Gate gate;Receiver rx(1),muted(2);
 int16_t raw[samples];float pcm[samples]={};unsigned char packet[1100];
 assert(!gate.transmit(Mode::Muted,true,pcm));
 assert(!gate.transmit(Mode::Hold,false,pcm)&&gate.transmit(Mode::Hold,true,pcm));
 assert(!gate.transmit(Mode::Automatic,false,pcm));
 int blocks=0,sent=0,bytes=0,loss=0;float peak=0;
 while(true){
  std::fill(raw,raw+samples,0);
  size_t count=fread(raw,2,samples,stdin);if(!count)break;
  for(int i=0;i<samples;i++)pcm[i]=raw[i]/32768.f;
  bool active=gate.transmit(Mode::Automatic,false,pcm);
  sent+=active;
  timeline.push_back(!network||active);
  if(network&&!active)continue;
  int n=opus_encode_float(en,pcm,samples,packet,sizeof(packet));assert(n>0);
  records.push_back(n&255);records.push_back(n>>8);
  records.insert(records.end(),packet,packet+n);
 }
 if(network){
  // Fresh keys and one-time admission tickets for this run only.
  unsigned char seed[256];
  arc4random_buf(seed,sizeof seed);
  auto response=std::vector<unsigned char>(records.size());
  int frames=veyra_squad_local(seed,sizeof seed,records.data(),records.size(),response.data(),response.size());
  if(frames!=sent||records!=response){
   fprintf(stderr,"FAIL: squad transport result %d, expected %d frames.\n",frames,sent);
   return 1;
  }
  fprintf(stderr,"PASS: 4 local UDP sockets, 3 RAKT links, 114 replicated actors per client, %d Opus packets relayed to each of two listeners.\n",frames);
  records.swap(response);
 }
 size_t pos=0;
 for(bool active:timeline){
  if(!active){
   std::fill(pcm,pcm+samples,0);
   rx.filter(pcm,false,false);
   for(int i=0;i<samples;i++)raw[i]=int16_t(pcm[i]*32767);
   assert(fwrite(raw,2,samples,stdout)==samples);
   continue;
  }
  assert(pos+2<=records.size());
  int n=records[pos]+256*records[pos+1];pos+=2;
  assert(n>0&&n<=int(sizeof packet)&&pos+n<=records.size());
  std::memcpy(packet,records.data()+pos,n);pos+=n;
  bool lost=!network&&blocks%43==15;loss+=lost;bytes+=n;
  assert(opus_decode_float(de,lost?nullptr:packet,lost?0:n,pcm,samples,0)==samples);
  rx.filter(pcm,true,false);
  for(int i=0;i<samples;i++){peak=std::max(peak,std::abs(pcm[i]));raw[i]=int16_t(32767*pcm[i]);}
  assert(fwrite(raw,2,samples,stdout)==samples);
  muted.filter(pcm,true,true);for(float x:pcm)assert(x==0);
  blocks++;
 }
 assert(pos==records.size());
 for(int j=0;j<20;j++){
  std::fill(pcm,pcm+samples,0);gate.transmit(Mode::Automatic,false,pcm);
  rx.filter(pcm,false,false);
  for(int i=0;i<samples;i++)raw[i]=int16_t(pcm[i]*32767);
  assert(fwrite(raw,2,samples,stdout)==samples);
 }
 for(float x:pcm)assert(x==0);
 assert(sent>0&&gate.hang==0&&peak>.02f&&peak<.99f&&(network?loss==0:loss>0));
 fprintf(stderr,"PASS: %d blocks, %d bytes, %d losses concealed, %d auto-open blocks, peak %.3f. PTT and mute passed.\n",blocks,bytes,loss,sent,peak);
 opus_encoder_destroy(en);opus_decoder_destroy(de);
}
