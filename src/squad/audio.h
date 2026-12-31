#pragma once
#include "link.h"
#include "radio.h"
#include <opus.h>
#include <atomic>
namespace squad {
// AudioQueue and the game thread own opposite ends. Neither waits for the other.
constexpr int voiceBytes=240;
struct Frame {uint32_t number;Byte speaker,opus[voiceBytes];};
struct Block {Frame frame;int size;};
struct FIFO {
 Block data[12];
 std::atomic<unsigned> read{0},write{0};
 unsigned count()const{return write.load()-read.load();}
 bool push(const Block& b){
  unsigned w=write.load();if(w-read.load()>=12)return false;
  data[w%12]=b;write.store(w+1);return true;
 }
 bool pop(Block& b){
  unsigned r=read.load();if(r==write.load())return false;
  b=data[r%12];read.store(r+1);return true;
 }
 void discard(){read.store(write.load());}
};
struct Speaker {
 FIFO inbox;
 OpusDecoder* decoder=nullptr;
 float pcm[samples]{};
 Receiver fx{0};
 uint32_t last=0;
 int cursor=samples,delayed=0;
 bool playing=false,missing=false;
 std::atomic<bool> flush{false},muted{false};
 ~Speaker(){if(decoder)opus_decoder_destroy(decoder);}
 void next(){
  cursor=0;Block b;
  if(inbox.count()>7){while(inbox.count()>3)inbox.pop(b);}
  if(!playing&&inbox.count()&&(inbox.count()>=2||++delayed>=2))playing=true;
  bool actual=playing&&inbox.pop(b);
  bool conceal=!actual&&playing&&!missing;
  if(actual){
   if(last+1!=b.frame.number)opus_decoder_ctl(decoder,OPUS_RESET_STATE);
   last=b.frame.number;delayed=0;
  }
  int n=actual||conceal?opus_decode_float(decoder,actual?b.frame.opus:nullptr,actual?b.size:0,pcm,samples,0):0;
  missing=!actual;if(!actual&&!conceal)playing=false;
  fx.filter(pcm,n==samples,false,.61f);
 }
 void mix(int16_t* out,int frames,float loud_=1){
  if(!decoder)return;
  if(flush.exchange(false)){
   last=0;
   inbox.discard();cursor=samples;playing=false;missing=false;delayed=0;
   fx.filter(pcm,false,true);opus_decoder_ctl(decoder,OPUS_RESET_STATE);return;
  }
  if(muted)return;
  for(int i=0;i<frames;i++){
   if(cursor>=samples)next();
   int v=int(pcm[cursor++]*18400*loud_);
   for(int c=0;c<2;c++,out++)*out=int16_t(std::clamp(*out+v,-32767,32767));
  }
 }
};
struct Radio {
 Speaker speakers[4];
 FIFO outbox;
 OpusEncoder* encoder=nullptr;
 Gate gate;
 std::atomic<bool> listening{true},active{false},pressed{false},focused{false};
 std::atomic<Mode> mode{Mode::Muted};
 std::atomic<int> meter{0};
 uint32_t number=0,heard[4]{};
 bool ready=false;
 bool init(){
  if(ready)return true;
  int e;encoder=opus_encoder_create(48000,1,OPUS_APPLICATION_VOIP,&e);
  if(!encoder)return false;
  opus_encoder_ctl(encoder,OPUS_SET_BITRATE(24000));
  opus_encoder_ctl(encoder,OPUS_SET_COMPLEXITY(5));
  opus_encoder_ctl(encoder,OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
  for(int i=0;i<4;i++){
   auto& s=speakers[i];s.fx=Receiver(i+1);
   s.decoder=opus_decoder_create(48000,1,&e);if(!s.decoder)return false;
  }
  ready=true;return true;
 }
 ~Radio(){if(encoder)opus_encoder_destroy(encoder);}
 void capture(const float* pcm){
  if(!active||!focused||!encoder||!gate.transmit(mode.load(),pressed.load(),pcm)){meter=0;return;}
  Block b{};b.frame.number=++number;
  b.size=opus_encode_float(encoder,pcm,samples,b.frame.opus,voiceBytes);
  if(b.size>0&&outbox.count()<5){outbox.push(b);meter=1;}
 }
 // Hold a short gap for one Opus block, on the game thread only.
 struct Gap{Block block{};double until=0;};
 Gap gaps[4]{};
 void mute(int i,bool value){
  speakers[i].muted=value;speakers[i].flush=true;
 }
 void reset(int i){heard[i]=0;gaps[i]={};mute(i,false);}
 void deliver(Link& link,int i,const Block& b){
  heard[i]=b.frame.number;
  if(ready&&listening&&!speakers[i].muted)speakers[i].inbox.push(b);
  if(link.server)route(link,b.frame,b.size);
 }
 void drain(Link& link,int i){
  auto& g=gaps[i];
  if(g.until){deliver(link,i,g.block);g={};}
 }
 void flushGaps(Link& link){
  double now=seconds();
  for(int i=0;i<4;i++)if(gaps[i].until&&now>=gaps[i].until)drain(link,i);
 }
 void end(){
  mode=Mode::Muted;pressed=false;active=false;outbox.discard();meter=0;
  for(int i=0;i<4;i++)reset(i);
 }
 void route(Link& link,const Frame& f,int bytes){
  for(int j=0;j<4;j++)if(link.peers[j].live&&j!=f.speaker)
    link.sendTo(j,Voice,&f,offsetof(Frame,opus)+bytes);
 }
 void send(Link& link){
  if(!link.live()||!active||!focused||mode==Mode::Muted){outbox.discard();return;}
  Block b;while(outbox.pop(b)){b.frame.speaker=link.slot;route(link,b.frame,b.size);}
 }
 void receive(Link& link,int peer,const Message& m,int n){
  if(n<=int(offsetof(Frame,opus))||n>int(offsetof(Frame,opus))+voiceBytes)return;
  Block b{};memcpy(&b.frame,m.data,n);b.size=n-int(offsetof(Frame,opus));
  if(link.server)b.frame.speaker=peer;
  int i=b.frame.speaker;
  if(i>=4||i==link.slot||b.frame.number<=heard[i]||
     opus_packet_get_nb_samples(b.frame.opus,b.size,48000)!=samples)return;
  auto& g=gaps[i];
  if(g.until){
   if(b.frame.number==g.block.frame.number)return;
   if(b.frame.number<g.block.frame.number){deliver(link,i,b);drain(link,i);return;}
   drain(link,i);
  }
  if(heard[i]&&b.frame.number-heard[i]==2){g={b,seconds()+.020};return;}
  deliver(link,i,b);
 }
 std::atomic<float> loud{1};
 void mix(int16_t* out,int n){
  if(active&&ready&&listening)for(auto& s:speakers)s.mix(out,n,loud.load());
 }
};
}
