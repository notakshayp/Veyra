#pragma once
// Optional public IPv4 lookup (RFC 8489). Only a 20-byte Binding request
// goes to the service. No invite, identity, game packet or audio is sent.
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sodium.h>
#include <array>
#include <atomic>
#include <memory>
#include <thread>
#include <cstdint>
#include <cstring>

namespace squad {
struct PublicEndpoint {
 uint32_t ip=0; // Network byte order, just like sockaddr_in.
 uint16_t port=0;
 bool valid()const{return ip&&port;}
 bool operator==(PublicEndpoint b)const{return ip==b.ip&&port==b.port;}
};
struct Binding {
 using Bytes=std::array<unsigned char,20>;
 Bytes request{0,1,0,0,0x21,0x12,0xa4,0x42};
 void begin(){randombytes_buf(request.data()+8,12);}
 static unsigned short read16(const unsigned char* p){return (unsigned(p[0])<<8)|p[1];}
 PublicEndpoint parse(const unsigned char* p,size_t n)const{
  if(n<20||read16(p)!=0x0101||read16(p+2)!=n-20||
     memcmp(p+4,request.data()+4,16))return {};
  PublicEndpoint result{};
  for(size_t i=20;i<n;){
   if(n-i<4)return {};
   unsigned type=read16(p+i),size=read16(p+i+2);
   unsigned padded=(size+3u)&~3u;i+=4;
   if(n-i<padded)return {};
   if(type==0x0020){
    if(size!=8||p[i+1]!=1||result.valid())return {};
    unsigned char addr[4]{};
    for(int j=0;j<4;j++)addr[j]=p[i+4+j]^request[4+j];
    memcpy(&result.ip,addr,sizeof addr);
    result.port=htons(read16(p+i+2)^0x2112);
    if(!result.valid())return {};
   }
   i+=padded;
  }
  return result;
 }
};

struct PublicLookup {
 // DNS work never owns the game socket. A cancelled lookup may finish
 // resolving, but its result can't affect a later room or a reused fd.
 struct Resolution {std::atomic<uint32_t> ip{0};};
 std::shared_ptr<Resolution> resolving;
 PublicEndpoint service{},observed{};
 Binding binding{};
 int attempts=0;
 double next=0,expires=0,deadline=0;
 const char* failure=nullptr;
 bool enabled=false;
 void clear(){*this=PublicLookup{};}
 void fail(const char* why){
  clear();failure=why;
 }
 void start(double now){
  clear();enabled=true;deadline=now+6;
  resolving=std::make_shared<Resolution>();
  std::thread([out=resolving]{
   addrinfo hints{},*list=nullptr;
   hints.ai_family=AF_INET;hints.ai_socktype=SOCK_DGRAM;
   uint32_t ip=0;
   if(getaddrinfo("stun.cloudflare.com",nullptr,&hints,&list)==0){
    if(list&&list->ai_addrlen>=sizeof(sockaddr_in))
     ip=reinterpret_cast<sockaddr_in*>(list->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(list);
   }
   out->ip.store(ip?ip:INADDR_NONE);
  }).detach();
 }
 template<class Send>void tick(double now,Send send){
  if(!enabled)return;
  if(resolving){
   uint32_t ip=resolving->ip.load();
   if(ip==INADDR_NONE||now>=deadline){fail("Public address service unavailable.");return;}
   if(!ip)return;
   service={ip,htons(3478)};resolving.reset();
  }
  if(expires&&now>=expires){fail("Address expired. Check it again.");return;}
  if(now<next)return;
  if(attempts>=4){fail("No reply from the public address service.");return;}
  if(!attempts)binding.begin();
  if(!send(service,binding.request)){fail("Could not send the address check.");return;}
  next=now+.5*(1<<attempts++);
 }
 bool receive(PublicEndpoint from,const unsigned char* data,size_t n,double now){
  if(!enabled||!attempts||!(from==service))return false;
  auto ep=binding.parse(data,n);
  if(!ep.valid())return false;
  observed=ep;attempts=0;next=now+20;expires=now+30;
  return true;
 }
};
}
