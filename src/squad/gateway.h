#pragma once
#include "link.h"
#include <dns_sd.h>
#include <poll.h>
namespace squad {
// Ask the user's own gateway only for online hosting or a reverse invitation.
// The DNS-SD reference owns the mapping and refreshes its lease.
struct Gateway {
 DNSServiceRef ref=nullptr;
 Address mapped{},ipv6{};
 const char* reason=nullptr;
 double started=0;
 uint16_t port=0;
 ~Gateway(){stop();}
 void stop(){
  if(ref)DNSServiceRefDeallocate(ref);ref=nullptr;reason=nullptr;
  mapped=ipv6=Address();port=0;
 }
 static void result(DNSServiceRef,DNSServiceFlags,uint32_t,DNSServiceErrorType error,
    uint32_t ip,DNSServiceProtocol proto,uint16_t in,uint16_t out,uint32_t ttl,void* context){
  auto& g=*static_cast<Gateway*>(context);g.mapped=Address();
  if(error==kDNSServiceErr_DoubleNAT){g.reason="Your home network is behind another router.";return;}
  if(error||!out||in!=g.port||!(proto&kDNSServiceProtocol_UDP)){
   g.reason="Your router did not accept an automatic connection.";return;
  }
  if(!ip){g.reason="No public address from this router.";return;}
  Address a;a.ip4(ip);a.addr.sin6_port=out;
  if(!a.valid()||a.local()){g.reason="Your router returned a private address.";return;}
  g.mapped=a;g.reason=nullptr;
 }
 void start(uint16_t p){
  stop();started=seconds();port=p;ipv6=interfaceAddress(true);ipv6.addr.sin6_port=p;
  auto direct=interfaceAddress(false);direct.addr.sin6_port=p;
  if(direct.valid()&&!direct.local()){mapped=direct;return;}
  if(DNSServiceNATPortMappingCreate(&ref,0,0,kDNSServiceProtocol_UDP,p,p,180,result,this)){
   ref=nullptr;reason="Automatic connections are unavailable.";
  }
 }
 void pollGateway(){
  if(!ref)return;
  pollfd d{DNSServiceRefSockFD(ref),POLLIN,0};
  if(d.fd>=0&&poll(&d,1,0)>0&&(d.revents&POLLIN)){
   if(DNSServiceProcessResult(ref)){DNSServiceRefDeallocate(ref);ref=nullptr;mapped=Address();reason="Lost the router connection.";}
  }
  if(!mapped.valid()&&!reason&&seconds()-started>8)reason="Your router has not responded.";
 }
};
}
