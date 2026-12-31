#pragma once
#include "link.h"
#include <cctype>
#include <strings.h>

namespace squad {
// The forwarding agent runs on the host Mac. Only its public endpoint
// goes in an invite. Allow a UDP prefix, never a dashboard or claim URL.
struct ForwardTarget {
 struct Resolution {
  std::atomic<uint32_t> ip{0};
 };
 std::shared_ptr<Resolution> dns;
 Address endpoint;
 uint16_t port=0;
 double until=0;
 const char* error=nullptr;
 void reset(){*this=ForwardTarget{};}
 static bool split(const std::string& raw,std::string& host,uint16_t& port){
  auto first=raw.find_first_not_of(" \r\n\t");
  if(first==std::string::npos||raw.size()>272)return false;
  auto s=raw.substr(first,raw.find_last_not_of(" \r\n\t")-first+1);
  if(strncasecmp(s.c_str(),"udp://",6)==0)s.erase(0,6);
  size_t colon=s.find(':');
  if(!colon||colon==std::string::npos||colon>253||s.size()-colon<2||s.size()-colon>6)return false;
  unsigned number=0;
  for(size_t i=colon+1;i<s.size();i++){
   if(s[i]<'0'||s[i]>'9')return false;
   number=number*10+s[i]-'0';
  }
  if(!number||number>65535)return false;
  size_t label=0;
  for(size_t i=0;i<colon;i++){
   unsigned char c=s[i];
   if(c=='.'){
    if(!label||s[i-1]=='-')return false;
    label=0;continue;
   }
   if(c>127||(!isalnum(c)&&c!='-')||(c=='-'&&!label)||++label>63)return false;
  }
  if(!label||s[colon-1]=='-'||s.find('.')>=colon)return false;
  host=s.substr(0,colon);port=htons(number);return true;
 }
 void resolved(uint32_t ip){
  dns.reset();
  auto a=Address::endpoint({ip,port});
  if(!a.valid()||a.local()){
   error="Use the tunnel's public IPv4 and port.";return;
  }
  endpoint=a;error=nullptr;
 }
 void paste(const std::string& text){
  reset();std::string host;
  if(!split(text,host,port)){
   error=text.find("://")!=std::string::npos?"Use Copy address in Playit. Include the port.":"Paste a public hostname or IPv4 with port.";
   return;
  }
  in_addr v4{};
  if(inet_pton(AF_INET,host.c_str(),&v4)==1){resolved(v4.s_addr);return;}
  dns=std::make_shared<Resolution>();until=seconds()+8;
  std::thread([host,out=dns]{
   addrinfo hints{},*list=nullptr;
   hints.ai_family=AF_INET;hints.ai_socktype=SOCK_DGRAM;
   uint32_t result=INADDR_NONE;
   if(getaddrinfo(host.c_str(),nullptr,&hints,&list)==0){
    if(list&&list->ai_addrlen>=sizeof(sockaddr_in))
     result=((sockaddr_in*)list->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(list);
   }
   out->ip.store(result?result:INADDR_NONE);
  }).detach();
 }
 void poll(){
  if(!dns)return;
  auto ip=dns->ip.load();
  if(ip==INADDR_NONE){dns.reset();error="No public IPv4 found. Check the tunnel name.";}
  else if(ip)resolved(ip);
  else if(seconds()>=until){dns.reset();error="Lookup timed out. Paste the public IPv4 and port.";}
 }
};
}
