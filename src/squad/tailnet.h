#pragma once
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <cstring>

namespace squad {
// The shared IPv4 range alone also covers ISP networks. Look for the
// paired overlay IPv6 prefix on the very same active macOS tunnel.
inline bool tailIPv4(uint32_t host){
 return (host&0xffc00000u)==0x64400000u && host!=0x64646464u;
}
struct TailInterface {
 in_addr ip{};
 unsigned index=0;
 bool valid()const{return index && tailIPv4(ntohl(ip.s_addr));}
 static bool tunnel(const ifaddrs* p){
  return p->ifa_addr && p->ifa_name && (p->ifa_flags&IFF_UP) &&
    (p->ifa_flags&IFF_POINTOPOINT) && !(p->ifa_flags&IFF_LOOPBACK) &&
    strncmp(p->ifa_name,"utun",4)==0;
 }
 static in_addr find(const ifaddrs* list,const char** name){
  constexpr unsigned char prefix[]={0xfd,0x7a,0x11,0x5c,0xa1,0xe0};
  *name=nullptr;
  for(auto p=list;p;p=p->ifa_next){
   if(!tunnel(p)||p->ifa_addr->sa_family!=AF_INET)continue;
   auto address=reinterpret_cast<const sockaddr_in*>(p->ifa_addr)->sin_addr;
   if(!tailIPv4(ntohl(address.s_addr)))continue;
   for(auto q=list;q;q=q->ifa_next){
    if(!tunnel(q)||q->ifa_addr->sa_family!=AF_INET6||strcmp(p->ifa_name,q->ifa_name))continue;
    auto& v6=reinterpret_cast<const sockaddr_in6*>(q->ifa_addr)->sin6_addr;
    if(!memcmp(v6.s6_addr,prefix,sizeof prefix)){*name=p->ifa_name;return address;}
   }
  }
  return {};
 }
 static TailInterface current(){
  ifaddrs* list=nullptr;
  if(getifaddrs(&list))return {};
  const char* name=nullptr;
  TailInterface t;t.ip=find(list,&name);
  if(name)t.index=if_nametoindex(name);
  freeifaddrs(list);return t;
 }
};
}
