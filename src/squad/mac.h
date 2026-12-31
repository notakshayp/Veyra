#pragma once
#import <AVFoundation/AVFoundation.h>
#include "line.h"
namespace squad {
static AudioQueueRef microphone=nullptr;
static unsigned request=0;
static int collected=0;
static float mono[samples];
static void stopMic(){
 ++request;radio.mode=Mode::Muted;radio.pressed=false;micIssue=nullptr;
 if(microphone){AudioQueueStop(microphone,true);AudioQueueDispose(microphone,true);microphone=nullptr;}
 collected=0;radio.outbox.discard();radio.gate=Gate();radio.meter=0;
 if(radio.encoder)opus_encoder_ctl(radio.encoder,OPUS_RESET_STATE);
}
static void captureAudio(void*,AudioQueueRef q,AudioQueueBufferRef b,const AudioTimeStamp*,UInt32,const AudioStreamPacketDescription*){
 const auto* pcm=static_cast<const int16_t*>(b->mAudioData);
 if(!radio.focused||radio.mode==Mode::Muted||(radio.mode==Mode::Hold&&!radio.pressed)){
  collected=0;radio.meter=0;
 }else{
  for(UInt32 i=0;i<b->mAudioDataByteSize/2;i++){
   mono[collected++]=float(pcm[i])/32768.f;
   if(collected==samples){radio.capture(mono);collected=0;}
  }
 }
 AudioQueueEnqueueBuffer(q,b,0,nullptr);
}
static bool microphoneMode(Mode mode){
 stopMic();if(mode==Mode::Muted)return true;
 if(!radio.ready||!connected()){micIssue="Voice is unavailable on this device.";return false;}
 auto permission=[AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
 if(permission==AVAuthorizationStatusNotDetermined){
  unsigned id=request;micIssue="Waiting for microphone permission...";
  [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL ok){
   dispatch_async(dispatch_get_main_queue(),^{
    if(id==request&&connected()){
     if(ok)microphoneMode(mode);
     else micIssue="Allow Veyra in Privacy & Security > Microphone.";
    }
   });
  }];
  return false;
 }
 if(permission!=AVAuthorizationStatusAuthorized){
  micIssue="Allow Veyra in Privacy & Security > Microphone.";return false;
 }
 AudioStreamBasicDescription fmt={48000,kAudioFormatLinearPCM,kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked,2,1,2,1,16,0};
 auto unavailable=[](){stopMic();micIssue="Microphone unavailable. Check your input device.";return false;};
 if(AudioQueueNewInput(&fmt,captureAudio,nullptr,nullptr,nullptr,0,&microphone))return unavailable();
 for(int j=0;j<3;j++){
  AudioQueueBufferRef b=nullptr;
  if(AudioQueueAllocateBuffer(microphone,samples*2,&b)||AudioQueueEnqueueBuffer(microphone,b,0,nullptr))return unavailable();
 }
 radio.mode=mode;
 if(AudioQueueStart(microphone,nullptr))return unavailable();
 return true;
}
static void hosting(bool on){
 static id<NSObject> assertion=nil;
 NSProcessInfo* process=[NSProcessInfo processInfo];
 if(on&&!assertion){
  assertion=[process beginActivityWithOptions:NSActivityUserInitiated | NSActivityIdleSystemSleepDisabled
                                      reason:@"Hosting a Veyra co-op session"];
 }else if(!on&&assertion){
  [process endActivity:assertion];assertion=nil;
 }
}
static void setupMac(){
 hostActivity=hosting;
 NSUserDefaults* defaults=[NSUserDefaults standardUserDefaults];
 NSString* saved=[defaults stringForKey:@"VeyraSquadName"];
 if(saved.length)scores.mine=Callsign::from(saved.UTF8String);
 saveName=[](const char* name){
  [[NSUserDefaults standardUserDefaults] setObject:[NSString stringWithUTF8String:name] forKey:@"VeyraSquadName"];
 };
 setMode=microphoneMode;setupLine();
 openPlayit=[](bool tunnels)->bool{
  NSString* url=tunnels?@"https://playit.gg/account/tunnels":@"https://playit.gg/download/macos";
  return [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:url]];
 };
 copyText=[](const std::string& s){
  NSPasteboard* board=NSPasteboard.generalPasteboard;
  [board clearContents];[board setString:@(s.c_str()) forType:NSPasteboardTypeString];
 };
 pasteText=[](){
  NSString* text=[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString];
  return text.length&&text.length<=(forwardHost()?272:127)?std::string(text.UTF8String):std::string();
 };
}
static bool editName(NSEvent* e){
 if(e.modifierFlags&NSEventModifierFlagCommand){
  if(e.keyCode==9){if(pasteText)typeName(pasteText());return true;}
  if(e.keyCode==0){replaceName=true;return true;}
  return false;
 }
 if(e.keyCode==36||e.keyCode==76||e.keyCode==48||e.keyCode==53){
  finishName(e.keyCode!=53);if(e.keyCode==48&&page==PageSquad)sel=RowOnline;
 }else if(e.keyCode==51){
  if(replaceName)nameDraft.clear();else if(!nameDraft.empty())nameDraft.pop_back();
  replaceName=false;
 }else if(e.keyCode==124){replaceName=false;}
 else if(e.characters.length)typeName(e.characters.UTF8String);
 return true;
}
static bool keyDown(NSEvent* e){
 if(menu&&(page==PageJoin||page==PageLobby)&&entering()){
  bool cmd=e.modifierFlags&NSEventModifierFlagCommand;
  if(editingName)return editName(e);
  if(cmd&&e.keyCode==9){typedCode.clear();if(pasteText){auto s=pasteText();auto c=codeIn(s);typedCode=c.empty()?cleanCode(s):c;}if(typedCode.size()==size_t(codeLength))sel=RowGo;return true;}
  if(cmd)return false;
  if(e.keyCode==51){if(!typedCode.empty())typedCode.pop_back();return true;}
  if(e.keyCode==36||e.keyCode==76){simpleRow(RowGo,1);return true;}
  if(e.characters.length==1){auto c=[e.characters characterAtIndex:0];if(c>32&&c<127){typeRoom(std::string(1,char(c)));if(typedCode.size()==size_t(codeLength))sel=RowGo;return true;}}
  return false;
 }
 if(!menu||page!=PageSquad)return false;
 if(forwardHost()&&!muting&&e.keyCode==9&&(e.modifierFlags&NSEventModifierFlagCommand)){
  selectRow(RowTarget);return true;
 }
 if(connected())return false;
 if(editingName)return editName(e);
 if(e.modifierFlags&NSEventModifierFlagCommand){
  if(e.keyCode==9){pasteCode();sel=RowJoin;return true;}
  return false;
 }
 if(!editing())return false;
 if(e.keyCode==51){if(!typedInvite.empty())typedInvite.pop_back();return true;}
 NSString* text=e.characters;
 if(text.length==1){
  auto c=[text characterAtIndex:0];
  if(c>32&&c<127){typeCode(text.UTF8String);return true;}
 }
 return false;
}
}
