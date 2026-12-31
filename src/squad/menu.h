#pragma once
namespace squad {
static std::string typedInvite,localCode,nameDraft;
static bool editingName=false,replaceName=false;
static void (*saveName)(const char*)=nullptr;
static void finishName(bool save){
 if(save){
  scores.mine=Callsign::from(nameDraft);
  if(saveName)saveName(scores.mine.text);
 }
 nameDraft.clear();editingName=replaceName=false;
}
static void typeName(const std::string& text){
 if(replaceName){
  auto clean=Callsign::clean(text);
  if(clean.empty())return;
  nameDraft=clean;replaceName=false;
 }else nameDraft=Callsign::clean(nameDraft+text);
}
static const char* nameValue(){
 if(editingName)return nameDraft.c_str();
 return scores.mine.text[0]?scores.mine.text:"Set name";
}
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
 if(!link.server&&!link.waiting)return {};
 if(!online)return localCode;
 if(alt)return gateway.ipv6.valid()?link.code(gateway.ipv6):std::string();
 return gateway.mapped.valid()?link.code(gateway.mapped):inviteCode(true);
}
static bool canMute(int i){
 if(i==link.slot||!link.live())return false;
 return link.server?link.peers[i].live:i==0||scores.latest.present(i)||players[i].present||radio.heard[i];
}
static const char* friendState(int i){
 if(link.slot==i)return "You";
 if(!canMute(i))return "Offline";
 return radio.speakers[i].muted?"Muted":"On";
}
static bool requestKey(int k){
 if(!link.request()||(k!='Y'&&k!='N'))return false;
 link.decide(k=='Y');return true;
}
static void selectRow(int i,int direction=1){
 notice=nullptr;
 if(editingName){
  finishName(i!=RowBack);
  if(i==RowCallsign||i==RowBack)return;
 }
 switch(i){
 case RowCallsign:
  if(!connected()){editingName=true;nameDraft=scores.mine.text;replaceName=!nameDraft.empty();sel=RowCallsign;}
  break;
 case RowSquad:muting=false;turnTo(PageSquad);break;
 case RowTailnet:case RowOnline:case RowLan:
  if(host(i==RowOnline,i==RowTailnet)){
   localCode=link.code(link.tailnet?Address{}:interfaceAddress(false));sel=RowCopy;copiedUntil=0;
  }break;
 case RowReceive:
  if(receiveHost()){sel=RowCopy;copiedUntil=0;}break;
 case RowDial:{
  Invite friendCode;std::string s=pasteText?pasteText():"";
  if(!friendCode.decode(s)||!friendCode.reverse)notice="Copy a friend code starting with VG6- first.";
  else if(!link.dial(friendCode))notice="Already connected or busy. Try again shortly.";
  else{notice=nullptr;copiedUntil=0;}
  break;}
 case RowPaste:
  if(!typedInvite.empty())sel=RowJoin;
  else{pasteCode();if(!typedInvite.empty())sel=RowJoin;}break;
 case RowJoin:
  if(join(typedInvite)){sel=RowVoice;typedInvite.clear();}
  break;
 case RowCopy:case RowAlternate:{
  auto code=inviteCode(i==RowAlternate);
  if(code.empty()){if(!online)notice="No local address here.";break;}
  if(copyText){copyText(code);copiedUntil=seconds()+3;notice=nullptr;}
  break;}
 case RowStart:
  if(online&&inviteCode().empty()&&inviteCode(true).empty()&&count()==1){
   break;
  }
  beginHost();break;
 case RowFriends:muting=true;turnTo(PageSquad);break;
 case RowMute0:case RowMute1:case RowMute2:case RowMute3:{
  int index=i-RowMute0;
  if(canMute(index))radio.mute(index,!radio.speakers[index].muted);
  break;}
 case RowListen:
  radio.listening=!radio.listening.load();
  for(auto& s:radio.speakers)s.flush=true;break;
 case RowVoice:{
  Mode mode=Mode((int(radio.mode.load())+3+direction)%3);
  if(setMode)setMode(mode);else radio.mode=mode;
  break;}
 case RowLeave:if(setMode)setMode(Mode::Muted);leave();typedInvite.clear();localCode.clear();turnTo(PageSquad);break;
 case RowBack:
  if(muting){muting=false;turnTo(PageSquad);sel=RowFriends;break;}
  if(connected()&&!inMission){leave();turnTo(PageSquad);}
  else{typedInvite.clear();turnTo(rootPage);sel=RowSquad;}
  break;
 }
}
static const char* label(int i){
 switch(i){
 case RowSquad:return inMission?"Squad and voice":"Play co-op";
 case RowCallsign:return "Your name";
 case RowTailnet:return "Host via Tailscale";
 case RowFriends:return "Mute players";
 case RowMute0:case RowMute1:case RowMute2:case RowMute3:{
  int slot=i-RowMute0;auto board=standings(seconds());
  static char names[4][36];
  snprintf(names[slot],sizeof names[slot],"%02d   %s",slot+1,board.label(slot));
  return names[slot];
 }
 case RowOnline:return "Host online";
 case RowLan:return "Host on Wi-Fi";
 case RowPaste:return "Paste invite";
 case RowJoin:return "Join game";
 case RowReceive:return "Create friend code";
 case RowDial:return "Paste friend code";
 case RowCopy:return link.tailnet?"Copy Tailscale code":link.waiting?"Copy friend code":online?"Copy internet code":"Copy Wi-Fi code";
 case RowAlternate:return "Copy IPv6 code";
 case RowStart:return "Start the mission";
 case RowVoice:return "Microphone";
 case RowListen:return "Squad audio";
 case RowLeave:return link.server?"End session":"Disconnect";
 default:return "Back";
 }
}
static const char* status(char* line,size_t cap){
 if(notice)return notice;
 if(editingName)return "Type your name. Return saves it, Esc cancels.";
 if(!connected())return "Paste a code or host for up to 3 friends.";
 if(muting)return "Choose whose radio you hear.";
 if(copiedUntil>seconds())return "Copied. Share privately with your squad.";
 if(link.server)for(auto& c:link.calls)if(c.until>seconds())return "Connecting to your friend...";
 if(link.dialFailed)return "Friend unreachable. Check both networks.";
 if(link.waiting&&!inviteCode().empty())return "Send your friend code to the host.";
 if(link.awaitingApproval)return "Waiting for the host to approve...";
 if(guest()&&!link.waiting&&!link.live())return "Connecting directly to the host...";
 if(guest()&&!link.waiting&&!inMission)return "Waiting for the host. Hold Tab for the squad.";
 if(online&&!gateway.mapped.valid()&&count()==1){
  if(gateway.ipv6.valid())return "Internet code uses IPv6. Friends need IPv6 too.";
  if(!gateway.reason)return "Asking your router for a connection...";
  return gateway.reason;
 }
 int n=__builtin_popcount(standings(seconds()).mask);
 snprintf(line,cap,"%d / 4    %s",n,link.tailnet?(guest()?"Connected via Tailscale":"Hosting via Tailscale"):guest()?"Connected to host":online?"Hosting online":"On this Wi-Fi only");
 return line;
}
static const char* detail(){
 if(editingName)return "Up to 16 characters. Leave blank for a default name.";
 if(muting)return "Muting a player only changes your audio.";
 if(!connected()&&sel==RowCallsign)return "Your squad will see this name in game.";
 if(!connected()&&sel==RowTailnet)return "Connect everyone to Tailscale first. No router setup.";
 if(!connected())return "Hosting online or creating a friend code asks for a temporary port.";
 if(micIssue)return micIssue;
 if(link.waiting)return inviteCode().empty()?"The friend code needs a reachable network too.":"Stay here while the host uses Paste friend code.";
 if(link.server&&online&&count()==1&&!gateway.mapped.valid()&&gateway.reason&&!gateway.ipv6.valid())
  return "Ask a friend to choose Create friend code, then paste it.";
 if(radio.mode==Mode::Hold)return "Hold V to talk during play. Release to mute.";
 if(radio.mode==Mode::Automatic)return "Voice activated while playing. Use headphones.";
 if(link.live()&&(inMission||count()>1))return "Hold Tab to see your squad and match stats.";
 if(link.server&&link.tailnet)return "Share your code with friends who can reach this Mac on Tailscale.";
 if(link.server&&online)return "Friends can join after you start. Reachability varies.";
 return "Your microphone is off. You can still listen.";
}
}
