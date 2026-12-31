// See tailnet-test.sh. This binary must run only on loopback.
#include "link.h"
#include <cassert>
#include <cstdio>
using namespace squad;
int main(){
 assert(TailInterface::current().ip.s_addr==htonl(INADDR_LOOPBACK));
 Link host,guest[4];
 assert(host.open(nullptr,false,true)&&host.tailnet&&host.requireApproval);
 Invite invite;auto code=host.code(Address{});
 assert(code.substr(0,4)=="VT5-"&&invite.decode(code)&&invite.tailnet);
 assert(invite.target.v4()==INADDR_LOOPBACK&&ntohs(invite.target.addr.sin6_port)==47831);
 sockaddr_in local{};socklen_t n=sizeof local;
 assert(!getsockname(host.fd,(sockaddr*)&local,&n));
 assert(local.sin_family==AF_INET&&local.sin_addr.s_addr==htonl(INADDR_LOOPBACK));
 unsigned bound=0;n=sizeof bound;
 assert(!getsockopt(host.fd,IPPROTO_IP,IP_BOUND_IF,&bound,&n)&&bound==if_nametoindex("lo0"));
 auto noop=[](int,Type,const Message&,int){};
 for(int j=0;j<3;j++)assert(guest[j].open(&invite));
 for(int i=0;i<200;i++){
  host.pump(noop);
  for(int j=0;j<3;j++)guest[j].pump(noop);
  if(guest[0].awaitingApproval&&guest[1].awaitingApproval&&guest[2].awaitingApproval)break;
  usleep(1000);
 }
 for(int j=0;j<3;j++){
  assert(guest[j].awaitingApproval&&!guest[j].live()&&!host.peers[j+1].used);
 }
 for(int j=0;j<3;j++){assert(host.request());host.decide(true);}
 assert(!host.request());
 for(int i=0;i<200;i++){
  for(int j=0;j<3;j++)guest[j].pump(noop);
  host.pump(noop);
  if(host.peers[1].live&&host.peers[2].live&&host.peers[3].live)break;
  usleep(1000);
 }
 unsigned occupied=1;
 for(int j=0;j<3;j++){
  assert(guest[j].live()&&guest[j].tailnet&&guest[j].slot>0);
  occupied|=1u<<guest[j].slot;
  guest[j].put(0,Input,guest[j].slot);
  host.put(j+1,Scene,j+1);
 }
 assert(occupied==15&&guest[3].open(&invite));
 unsigned inputs=0,scenes=0;
 for(int k=0;k<500;k++){
  host.pump([&](int i,Type kind,const Message& m,int bytes){
   int v=0;if(kind==Input){assert(m.read(v,bytes)&&v==i);inputs|=1u<<i;}
  });
  for(auto& g:guest)g.pump([&](int,Type kind,const Message& m,int bytes){
   int v=0;if(kind==Scene){assert(m.read(v,bytes)&&v==g.slot);scenes|=1u<<v;}
  });
  if(inputs==14&&scenes==14&&guest[3].error)break;
  usleep(1000);
 }
 assert(inputs==14&&scenes==14&&guest[3].fd<0&&guest[3].error&&!host.request());
 for(int i=1;i<4;i++)assert(host.peers[i].live&&host.peers[i].rtt>0);
 host.stop();
 for(int j=0;j<3;j++){
  for(int k=0;k<100&&guest[j].live();k++){guest[j].pump(noop);usleep(1000);}
  assert(!guest[j].live());
 }
 puts("PASS simulated Tailscale on lo0, IPv4 bind, three concurrent approvals, RTT, input, scene, full squad and shutdown");
}
