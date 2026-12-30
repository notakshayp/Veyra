#pragma once
namespace squad {
static std::string typedInvite,localCode;
static const char* micIssue=nullptr;
static void (*copyText)(const std::string&)=nullptr;
static std::string (*pasteText)()=nullptr;
static bool (*setMode)(Mode)=nullptr;
static double copiedUntil=0;
static bool editing(){return menu&&page==PageSquad&&!connected()&&sel==RowPaste;}
static void typeCode(const std::string& s){
 for(unsigned char c:s)if(typedInvite.size()<50&&(isalnum(c)||c=='-'||c=='_'))typedInvite+=c;
 notice=nullptr;
}
static void pasteCode(){
 if(pasteText){typedInvite.clear();typeCode(pasteText());}
 sel=RowPaste;
}
static std::string inviteCode(bool alt=false){
 if(!link.server)return {};
 if(!online)return localCode;
 if(alt)return gateway.ipv6.valid()?link.code(gateway.ipv6):std::string();
 return gateway.mapped.valid()?link.code(gateway.mapped):inviteCode(true);
}
static void selectRow(int i,int direction=1){
 notice=nullptr;
 switch(i){
 case RowSquad:turnTo(PageSquad);break;
 case RowOnline:case RowLan:
  if(host(i==RowOnline)){
   localCode=link.code(interfaceAddress(false));sel=RowCopy;copiedUntil=0;
  }break;
 case RowPaste:
  if(!typedInvite.empty())sel=RowJoin;
  else{pasteCode();if(!typedInvite.empty())sel=RowJoin;}break;
 case RowJoin:
  if(join(typedInvite)){sel=RowVoice;typedInvite.clear();}
  break;
 case RowCopy:case RowAlternate:{
  auto code=inviteCode(i==RowAlternate);
  if(code.empty()){notice=i==RowAlternate?"No public IPv6 address here.":"No invite available yet.";break;}
  if(copyText){copyText(code);copiedUntil=seconds()+3;notice=nullptr;}
  break;}
 case RowStart:
  if(online&&inviteCode().empty()&&inviteCode(true).empty()&&count()==1){
   notice="Waiting for a public connection.";break;
  }
  beginHost();break;
 case RowListen:
  radio.listening=!radio.listening.load();
  for(auto& s:radio.speakers)s.flush=true;break;
 case RowVoice:{
  Mode mode=Mode((int(radio.mode.load())+3+direction)%3);
  if(setMode)setMode(mode);else radio.mode=mode;
  break;}
 case RowLeave:if(setMode)setMode(Mode::Muted);leave();typedInvite.clear();localCode.clear();turnTo(PageSquad);break;
 case RowBack:
  if(connected()&&!inMission){leave();turnTo(PageSquad);}
  else{typedInvite.clear();turnTo(rootPage);sel=RowSquad;}
  break;
 }
}
static const char* label(int i){
 switch(i){
 case RowSquad:return inMission?"Squad and voice":"Play co-op";
 case RowOnline:return "Host online";
 case RowLan:return "Host on Wi-Fi";
 case RowPaste:return "Paste invite";
 case RowJoin:return "Join game";
 case RowCopy:return online?"Copy internet code":"Copy Wi-Fi code";
 case RowAlternate:return "Copy IPv6 code";
 case RowStart:return "Start the mission";
 case RowVoice:return "Microphone";
 case RowListen:return "Squad audio";
 case RowLeave:return link.server?"End session":"Disconnect";
 default:return "Back";
 }
}
static const char* status(char* line,size_t cap){
 if(notice&&!(online&&gateway.mapped.valid()))return notice;
 if(!connected())return "Paste a code or host for up to 3 friends.";
 if(copiedUntil>seconds())return "Copied. Share privately with your squad.";
 if(guest()&&!link.live())return "Connecting directly to the host...";
 if(guest()&&!inMission)return "Connected. Waiting for the host to start.";
 if(link.server&&online&&!gateway.mapped.valid()){
  if(gateway.ipv6.valid())return "Internet code uses IPv6. Friends need IPv6 too.";
  if(!gateway.reason)return "Asking your router for a connection...";
  return gateway.reason;
 }
 int n=link.server?count():__builtin_popcount(roster);
 snprintf(line,cap,"%d / 4    %s",n,guest()?"Connected to host":online?"Hosting online":"On this Wi-Fi only");
 return line;
}
static const char* detail(){
 if(!connected())return "Online hosting asks your router for a temporary port.";
 if(micIssue)return micIssue;
 if(link.server&&online&&!gateway.mapped.valid()&&gateway.reason&&!gateway.ipv6.valid())
  return "No internet route. Try hosting from another home.";
 if(radio.mode==Mode::Hold)return "Hold V to talk during play. Release to mute.";
 if(radio.mode==Mode::Automatic)return "Voice activated while playing. Use headphones.";
 if(link.server&&online)return "Friends can join after you start. Reachability varies.";
 return "Your microphone is off. You can still listen.";
}
}
