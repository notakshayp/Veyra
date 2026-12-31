// One local UDP forwarder with a distinct return path per guest. No
// external address is contacted and no router mapping is created.
#include "../src/squad/forward.h"
#include <cassert>
#include <cstdio>
using namespace squad;

struct Socket {
 int fd=socket(AF_INET,SOCK_DGRAM,0);
 sockaddr_in a{};
 Socket(){
  a.sin_len=sizeof a;a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
  assert(fd>=0&&fcntl(fd,F_SETFL,O_NONBLOCK)>=0&&bind(fd,(sockaddr*)&a,sizeof a)==0);
  socklen_t len=sizeof a;assert(!getsockname(fd,(sockaddr*)&a,&len));
 }
 ~Socket(){close(fd);}
 void send(const sockaddr_in& to,const void* p,int n){
  assert(sendto(fd,p,n,0,(const sockaddr*)&to,sizeof to)==n);
 }
};
struct FakeForward {
 Socket ext,local[4];
 sockaddr_in client[4]{},server;
 int n=0;
 FakeForward(){server=ext.a;server.sin_port=htons(forwardPort);}
 void pump(){
  Byte data[1500];
  for(int k=0;k<64;k++){
   sockaddr_in from{};socklen_t len=sizeof from;
   auto size=recvfrom(ext.fd,data,sizeof data,0,(sockaddr*)&from,&len);if(size<0)break;
   int i=0;while(i<n&&client[i].sin_port!=from.sin_port)i++;
   if(i==n){assert(n<4);client[n++]=from;}
   local[i].send(server,data,int(size));
  }
  for(int i=0;i<n;i++)for(int k=0;k<64;k++){
   sockaddr_in from{};socklen_t len=sizeof from;
   auto size=recvfrom(local[i].fd,data,sizeof data,0,(sockaddr*)&from,&len);if(size<0)break;
   assert(from.sin_port==server.sin_port);
   ext.send(client[i],data,int(size));
  }
 }
};
int main(){
 Address source;
 source.ip4(htonl(0x7f334455));assert(source.loopback4());
 source.ip4(htonl(INADDR_LOOPBACK));assert(source.loopback4());
 source.ip4(htonl(0xc0a80101));assert(!source.loopback4());
 source.ip4(htonl(0x80000001));assert(!source.loopback4());
 source.addr.sin6_addr=in6addr_loopback;assert(!source.loopback4());
 ForwardTarget target;
 for(auto invalid:{"","host","127.0.0.1:55","192.168.1.1:432","0.0.0.0:444","100.64.1.1:7001",
    "192.0.2.1:0","bad.name:99999","test.example:4000/path","https://a.b:443","udp://a.b:77/a","udp://127.0.0.1:47832","127.51.68.85:47832",
    "tcp://a.b:55","udp://user@host.example:90","https://playit.gg/claim/example","udp://a.b","a..b:1","-bad.test:23"}){
  target.paste(invalid);assert(!target.endpoint.valid()&&!target.dns&&target.error);
 }
 std::string name;uint16_t port;
 assert(ForwardTarget::split(" test.example:51387\n",name,port)&&name=="test.example"&&ntohs(port)==51387);
 assert(ForwardTarget::split(" UDP://test.example:21314\n",name,port)&&name=="test.example"&&ntohs(port)==21314);
 target.paste(" udp://203.0.113.21:30941\n");
 assert(!target.error&&target.endpoint.valid());
 Link host,guest[4],other;
 assert(host.open(nullptr,false,false,true)&&host.server&&host.requireApproval);
 assert(!other.open(nullptr,false,false,true));
 assert(!host.checkAddress()&&!host.lookup.enabled&&host.code(Address{}).empty());
 sockaddr_in a{};socklen_t len=sizeof a;
 assert(!getsockname(host.fd,(sockaddr*)&a,&len));
 assert(a.sin_family==AF_INET&&a.sin_addr.s_addr==htonl(INADDR_LOOPBACK)&&ntohs(a.sin_port)==47832);
 Invite invite;auto code=host.code(target.endpoint);
 assert(invite.decode(code)&&invite.target==target.endpoint&&!invite.tailnet&&!invite.reverse);
 assert(invite.target.addr.sin6_port==htons(30941));
 puts("PASS loopback-only port, invalid targets, no router request and independent external port");
 // Substitute the loopback proxy for the provider in a test-only invitation.
 FakeForward f;invite.target.ip4(f.ext.a.sin_addr.s_addr);invite.target.addr.sin6_port=f.ext.a.sin_port;
 auto shared=invite.encode();
 for(int i=0;i<3;i++)assert(invite.decode(shared)&&guest[i].open(&invite));
 bool scene[4]{},voice[4]{},input[4]{};
 auto tick=[&]{
  for(int i=0;i<4;i++)guest[i].pump([&](int,Type t,const Message& m,int n){
   int v;if(t==Scene)scene[i]=m.read(v,n)&&v==guest[i].slot+100;
   if(t==Voice)voice[i]=m.read(v,n)&&v==guest[i].slot+200;
  });
  f.pump();host.pump([&](int i,Type t,const Message& m,int n){
   int v;if(t==Input)input[i]=m.read(v,n)&&v==i;
  });f.pump();usleep(1000);
 };
 for(int i=0;i<50;i++)tick();
 for(int i=0;i<3;i++)assert(!guest[i].live()&&guest[i].awaitingApproval&&!host.peers[i+1].used);
 for(int i=0;i<3;i++){assert(host.request());host.decide(true);tick();}
 for(int i=0;i<100&&!host.peers[3].live;i++)tick();
 assert(f.n==3&&!host.request());
 for(int i=0;i<3;i++){
  assert(guest[i].live());int j=guest[i].slot;
  assert(host.peers[j].live);host.put(j,Scene,j+100);host.put(j,Voice,j+200);guest[i].put(0,Input,j);
 }
 for(int i=0;i<90;i++)tick();
 for(int i=0;i<3;i++)assert(scene[i]&&voice[i]&&input[i+1]);
 assert(guest[3].open(&invite));
 for(int i=0;i<100&&guest[3].fd>=0;i++)tick();
 assert(guest[3].fd<0&&guest[3].error&&strstr(guest[3].error,"full"));
 puts("PASS one UDP tunnel, three concurrent approvals, isolated scene/voice/input, full room");
 host.stop();for(int i=0;i<20;i++)tick();
 for(int i=0;i<3;i++)assert(!guest[i].live());
 assert(other.open(nullptr,false,false,true)&&other.code(target.endpoint)!=code);
 puts("PASS leave disconnects all guests, rehost reuses the port and changes the invitation");
}
