#pragma once
#include "link.h"
#include <dns_sd.h>
#include <poll.h>
namespace squad {
inline const char* mappingError(DNSServiceErrorType code){
 switch(code){
 case kDNSServiceErr_DoubleNAT:return "Another router sits before the internet.";
 case kDNSServiceErr_NATPortMappingDisabled:return "Automatic mapping is off on your router.";
 case kDNSServiceErr_NATPortMappingUnsupported:return "Your router lacks automatic mapping.";
 case kDNSServiceErr_ServiceNotRunning:return "Mac cannot reach Bonjour for port mapping.";
 case kDNSServiceErr_PolicyDenied:case kDNSServiceErr_NotPermitted:
 case kDNSServiceErr_NoAuth:return "Check Local Network access for Veyra.";
 case kDNSServiceErr_Refused:return "Port request refused.";
 case kDNSServiceErr_NATTraversal:return "Router could not map the game port.";
 default:return "Automatic port mapping unavailable.";
 }
}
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
  mapped=ipv6=Address();port=0;started=0;
 }
 static void result(DNSServiceRef,DNSServiceFlags,uint32_t,DNSServiceErrorType error,
    uint32_t ip,DNSServiceProtocol proto,uint16_t in,uint16_t out,uint32_t ttl,void* context){
  auto& g=*static_cast<Gateway*>(context);g.mapped=Address();
  if(error){g.reason=mappingError(error);return;}
  if(!out||in!=g.port||!(proto&kDNSServiceProtocol_UDP)){
   g.reason="Your router did not accept an automatic connection.";return;
  }
  if(!ip){g.reason="No public address from this router.";return;}
  Address a;a.ip4(ip);a.addr.sin6_port=out;
  if((a.v4()>>22)==0x191){g.reason="Router reports shared IPv4 (CGNAT).";return;}
  if(!a.valid()||a.local()){g.reason="Router has no public IPv4 address.";return;}
  g.mapped=a;g.reason=nullptr;
 }
 void start(uint16_t p){
  stop();started=seconds();port=p;ipv6=interfaceAddress(true);ipv6.addr.sin6_port=p;
  // Ask on the default route even when a secondary interface has a public
  // address. Accept the actual external port chosen by the router.
  auto err=DNSServiceNATPortMappingCreate(&ref,0,0,kDNSServiceProtocol_UDP,p,0,180,result,this);
  if(err){
   ref=nullptr;reason=mappingError(err);
   auto direct=interfaceAddress(false);direct.addr.sin6_port=p;
   if(direct.valid()&&!direct.local()){mapped=direct;reason=nullptr;}
  }
 }
 void pollGateway(){
  if(!ref)return;
  pollfd d{DNSServiceRefSockFD(ref),POLLIN,0};
  if(d.fd<0||(poll(&d,1,0)>0&&(d.revents&(POLLIN|POLLERR|POLLHUP|POLLNVAL)))){
   auto err=(d.revents&POLLIN)?DNSServiceProcessResult(ref):kDNSServiceErr_ServiceNotRunning;
   if(err){DNSServiceRefDeallocate(ref);ref=nullptr;mapped=Address();reason=mappingError(err);}
  }
  if(!mapped.valid()&&!reason&&seconds()-started>8)reason="Your router has not responded.";
 }
};
}
