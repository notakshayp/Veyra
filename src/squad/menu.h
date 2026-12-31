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
static bool (*openPlayit)(bool tunnels)=nullptr;
static bool helpLinkFailed=false;
static bool hasGuide(int row){return row==RowForward||row==RowTarget;}
static void showGuide(){
 if(editingName)finishName(true);
 helpLinkFailed=false;
 turnTo(PageTunnelGuide);sel=RowBack;
}
static double copiedUntil=0;
static const char* copyNotice=nullptr;
static void copyInvite(const std::string& code,bool reply=false){
 if(!copyText||code.empty())return;
 copyText(code);copiedUntil=seconds()+3;notice=nullptr;
 copyNotice=reply?"Copied. Send this reply to your host.":"Copied. Share privately with your squad.";
}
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
 if(forwardHost())return link.code(forwardTarget.endpoint);
 if(!online)return localCode;
 if(alt)return gateway.ipv6.valid()?link.code(gateway.ipv6):std::string();
 if(gateway.mapped.valid())return link.code(gateway.mapped);
 if(link.observed().valid())return link.code(link.observed());
 return inviteCode(true);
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
static void closeRoom(){room.stop();readyMine=false;readyMask=0;countLeft=-1;gathered=Gathering{};gatherSeq=0;leaveMission=false;}
static bool staging(){return staged;}
static bool advancedMenu(){return advanced;}
static bool removable(int i){return link.server&&link.peers[i].live;}
static bool entering(){return editingName||(menu&&page==PageJoin&&!connected()&&sel==RowCode);}
static double codeCopied=0;
static void copyCode(){if(room.code.empty()||!copyText)return;copyText(shownCode(room.code));codeCopied=seconds()+2.5;}
static void openJoin(){
 leave();turnTo(PageJoin);sel=RowCode;typedCode.clear();notice=nullptr;
 if(pasteText){auto c=codeIn(pasteText());if(!c.empty()){typedCode=c;sel=RowGo;}} // a friend's code, already copied
}
static void typeRoom(const std::string& s){typedCode=cleanCode(typedCode+s);notice=nullptr;}
// The page friends see. True when the row was one of these.
static bool simpleRow(int i,int){
 if(editingName&&i!=RowCallsign){finishName(i!=RowBack);if(i==RowBack)return true;}
 switch(i){
 case RowHost:notice=nullptr;if(!hostRoom()){turnTo(PageJoin);}return true;
 case RowEnter:openJoin();return true;
 case RowCode:sel=RowCode;return true;
 case RowGo:if(typedCode.size()<size_t(codeLength)){notice="A code has six letters and numbers.";sel=RowCode;return true;}
  if(!joinRoom(typedCode)&&!notice)notice="Could not open a connection.";return true;
 case RowReady:readyUp();return true;
 case RowInvite:copyCode();return true;
 case RowRemove1:case RowRemove2:case RowRemove3:removeFriend(i-RowRemove1+1);sel=RowReady;return true;
 case RowLobby:if(link.server)toLobby();return true;
 case RowMission:if(link.live()&&!link.server)return true;return false;
 case RowLeaveRoom:stopReturn();if(setMode)setMode(Mode::Muted);leave();turnTo(PageStart);return true;
 case RowFriends:if(!connected())return true;muting=true;turnTo(PageSquad);return true;
 case RowCallsign:if(page==PageSquad)return false;
  if(editingName)finishName(true);else{editingName=true;nameDraft=scores.mine.text;replaceName=!nameDraft.empty();sel=RowCallsign;}return true;
 case RowVoice:if(page==PageSquad)return false;
  {Mode mode=Mode((int(connected()?radio.mode.load():Mode(talkWanted))+1)%(connected()?3:2));talkWanted=mode==Mode::Hold;writePrefs();if(connected()){if(setMode)setMode(mode);else radio.mode=mode;}}return true;
 case RowListen:if(page==PageSquad)return false;radio.listening=!radio.listening.load();for(auto& s:radio.speakers)s.flush=true;return true;
 case RowBack:
  if(page==PageSquad&&muting){muting=false;turnTo(rootPage==PageStart&&inLobby()&&!advanced?PageLobby:rootPage);return true;}
  if(page==PageJoin){stopReturn();leave();typedCode.clear();notice=nullptr;turnTo(PageStart);return true;}
  return false;
 }
 return false;
}
static const char* joinLine(){
 if(notice)return notice;
 if(!returnCode.empty())return "Connection lost. Finding your squad...";
 if(!connected())return "Type the code your friend sent you.";
 if(room.state==Room::Meeting)return "Found them. Connecting...";
 return "Looking for your friend's game...";
}
static const char* lobbyLine(char* a,size_t cap){
 float c=countdown();if(c>0){snprintf(a,cap,"Starting in %d",int(ceilf(c)));return a;}
 if(link.server&&room.problem)return room.problem;
 int here=__builtin_popcount(presentMask()),set=0;for(int i=0;i<4;i++)set+=(presentMask()>>i&1)&&isReady(i);
 if(link.server&&here==1)return room.state==Room::Open?"Send the code to up to three friends.":"Opening your room...";
 snprintf(a,cap,"%d of %d ready",set,here);return a;
}
static bool requestKey(int k){
 if(!link.request()||(k!='Y'&&k!='N'))return false;
 link.decide(k=='Y');return true;
}
static void selectRow(int i,int direction=1){
 if(page==PageTunnelGuide){
  if(i==RowBack){
   turnTo(PageSquad);
   if(!connected())sel=RowForward;
   else if(forwardHost())sel=RowTarget;
  }else if(i==RowPlayitDownload||i==RowPlayitTunnels){
   helpLinkFailed=!openPlayit||!openPlayit(i==RowPlayitTunnels);
  }
  return;
 }
 notice=nullptr;if(i==RowForward||i==RowTailnet||i==RowOnline||i==RowLan||i==RowReceive||i==RowJoin)advanced=true;
 if(editingName){
  finishName(i!=RowBack);
  if(i==RowCallsign||i==RowBack)return;
 }
 switch(i){
 case RowCallsign:
  if(!connected()){editingName=true;nameDraft=scores.mine.text;replaceName=!nameDraft.empty();sel=RowCallsign;}
  break;
 case RowSquad:muting=false;turnTo(PageSquad);break;
 case RowForward:
  if(host(false,false,true)){localCode.clear();sel=RowTarget;copiedUntil=0;}
  break;
 case RowTarget:
  if(forwardHost()&&!forwardTarget.dns){
   copiedUntil=0;forwardTarget.paste(pasteText?pasteText():"");
   if(!forwardTarget.error)sel=RowCopy;
  }
  break;
 case RowTailnet:case RowOnline:case RowLan:
  if(host(i==RowOnline,i==RowTailnet)){
   localCode=link.code(link.tailnet?Address{}:interfaceAddress(false));sel=RowCopy;copiedUntil=0;
  }break;
 case RowReceive:
  if(receiveHost()){sel=RowCopy;copiedUntil=0;}break;
 case RowDial:{
  Invite friendCode;std::string s=pasteText?pasteText():"";
  if(!friendCode.decode(s)||!friendCode.reverse)notice="Copy a friend code starting with VG8- first.";
  else if(!link.dial(friendCode))notice="Already connected or busy. Try again shortly.";
  else{notice=nullptr;copiedUntil=0;}
  break;}
 case RowPaste:
  if(!typedInvite.empty())sel=RowJoin;
  else{pasteCode();if(!typedInvite.empty())sel=RowJoin;}break;
 case RowJoin:
  if(join(typedInvite)){sel=canReply()?RowReply:RowVoice;copiedUntil=0;typedInvite.clear();}
  break;
 case RowReply:
  if(canReply()&&!link.replyCode().empty()){copyInvite(link.replyCode(),true);break;}
  if(canReply()&&!link.lookup.enabled)link.checkAddress();
  break;
 case RowLookup:
  if(!online)break;
  if(link.lookup.enabled&&link.observed().valid())link.endLookup();
  else if(!link.lookup.enabled)link.checkAddress();
  copiedUntil=0;break;
 case RowCopy:case RowAlternate:{
  auto code=inviteCode(i==RowAlternate);
  if(code.empty()){
   if(forwardHost())sel=RowTarget;
   else if(!online)notice="No local address here.";
   else if(i==RowCopy&&gateway.reason)sel=RowLookup;
   break;
  }
  copyInvite(code);
  break;}
 case RowStart:
  if(forwardHost()&&inviteCode().empty()&&count()==1){sel=RowTarget;break;}
  if(online&&inviteCode().empty()&&count()==1){
   sel=RowLookup;break;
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
 case RowForward:return "Host via UDP tunnel";
 case RowPlayitDownload:return "Get Playit for Mac";
 case RowPlayitTunnels:return "Open Playit tunnels";
 case RowTarget:return "Paste tunnel address";
 case RowLookup:return link.observed().valid()?"Stop address check":link.lookup.failure?"Retry address check":"Check public IPv4";
 case RowReply:return link.replyCode().empty()?"Get reply code":"Copy reply code";
 case RowLan:return "Host on Wi-Fi";
 case RowPaste:return "Paste invite";
 case RowJoin:return "Join game";
 case RowReceive:return "Create friend code";
 case RowDial:return "Paste friend code";
 case RowCopy:return forwardHost()?"Copy internet code":link.tailnet?"Copy Tailscale code":link.waiting?"Copy friend code":online?"Copy internet code":"Copy Wi-Fi code";
 case RowAlternate:return "Copy IPv6 code";
 case RowStart:return "Start the mission";
 case RowVoice:return "Microphone";
 case RowListen:return "Hear your squad";
 case RowLeave:return link.server?"End session":"Disconnect";
 default:return "Back";
 }
}
static const char* status(char* line,size_t cap){
 if(notice)return notice;
 if(editingName)return "Type your name. Return saves it, Esc cancels.";
 if(muting)return "Choose who you hear.";
 if(!connected())return "Paste a code or host for up to 3 friends.";
 if(copyNotice&&copiedUntil>seconds()&&(link.server||link.waiting||link.replying))return copyNotice;
 if(forwardHost()){
  if(forwardTarget.dns)return "Looking up the tunnel address...";
  if(forwardTarget.error)return forwardTarget.error;
  if(!forwardTarget.endpoint.valid()){
   snprintf(line,cap,"Forward UDP to 127.0.0.1:%u on this Mac.",unsigned(forwardPort));return line;
  }
  if(count()==1)return "Tunnel address set. Waiting for a join.";
 }
 if(link.server)for(auto& c:link.calls)if(c.until>seconds())return "Connecting to your friend...";
 if(link.dialFailed)return "Friend unreachable. Check both networks.";
 if(link.waiting&&!inviteCode().empty())return "Send your friend code to the host.";
 if(link.awaitingApproval)return "Waiting for the host to approve...";
 if(canReply()&&link.replying){
  if(link.lookup.failure)return link.lookup.failure;
  return link.replyCode().empty()?"Checking your public UDP address...":"Send the reply code. Stay on this screen.";
 }
 if(guest()&&!link.waiting&&!link.live())return "Connecting directly to the host...";
 if(guest()&&!link.waiting&&!inMission)return "Waiting for the host. Hold Tab for the squad.";
 if(online&&sel==RowLookup&&link.lookup.failure)return link.lookup.failure;
 if(online&&sel==RowCopy&&gateway.mapped.valid()&&!link.waiting&&count()==1){
  snprintf(line,cap,"UDP %u open locally. Public port %u assigned.",unsigned(ntohs(link.port)),unsigned(ntohs(gateway.mapped.addr.sin6_port)));
  return line;
 }
 if(online&&link.lookup.enabled&&!link.observed().valid())return "Checking your public UDP address...";
 if(online&&!gateway.mapped.valid()&&count()==1){
  if(link.observed().valid())return "Public address found. Waiting for a join.";
  if(link.lookup.failure)return link.lookup.failure;
  if(gateway.ipv6.valid())return "Internet code uses IPv6. Friends need IPv6 too.";
  if(!gateway.reason)return "Asking your router for a connection...";
  return gateway.reason;
 }
 int n=__builtin_popcount(standings(seconds()).mask);
 snprintf(line,cap,"%d / 4    %s",n,forwardHost()?"UDP tunnel":link.tailnet?(guest()?"Connected via Tailscale":"Hosting via Tailscale"):guest()?"Connected to host":online?"Hosting online":"On this Wi-Fi only");
 return line;
}
static const char* detail(){
 if(editingName)return "Up to 16 characters. Leave blank for a default name.";
 if(muting)return "Muting a player only changes your audio.";
 if(!connected()&&sel==RowCallsign)return "Your squad will see this name in game.";
 if(!connected()&&sel==RowForward)return "Only the host needs Playit. Press ? for setup.";
 if(micIssue)return micIssue;
 if(forwardHost()){
  if(!forwardTarget.endpoint.valid())return "Paste the public address and port. Press ? for setup.";
  return "Keep the helper open. Approve each guest with Y.";
 }
 if(!connected()&&sel==RowTailnet)return "Connect everyone to Tailscale first. No router setup.";
 if(!connected())return "Host online asks your router for a temporary port.";
 if(sel==RowLookup||sel==RowReply){
  if(link.replying&&link.observed().valid())return "Host picks Paste friend code. Keep connecting.";
  if(!link.lookup.enabled)return "Optional Cloudflare STUN check. No game data sent.";
  return "Cloudflare checks the address. Game traffic stays direct.";
 }
 if(link.waiting&&!inviteCode().empty())return "Stay here while the host uses Paste friend code.";
 if(online&&link.observed().valid()&&!gateway.mapped.valid())return "If joining stalls, ask for a reply code.";
 if(online&&gateway.reason&&inviteCode().empty())return "Local port open. Try Check public IPv4.";
 if(radio.mode==Mode::Hold)return "Hold V to talk during play. Release to mute.";
 if(radio.mode==Mode::Automatic)return "Voice activated while playing. Use headphones.";
 if(link.live()&&(inMission||count()>1))return "Hold Tab to see your squad and match stats.";
 if(link.server&&link.tailnet)return "Share your code with friends who can reach this Mac on Tailscale.";
 if(link.server&&online)return "Friends can join after you start. Reachability varies.";
 return "Your microphone is off. You can still listen.";
}
}
