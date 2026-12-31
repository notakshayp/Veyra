#pragma once
// The one web service the game speaks to: it matches a room code to a host.
// What is sent is a name derived from the code and a sealed note. See rooms/.
#import <Foundation/Foundation.h>
#include "rooms-address.h"
@interface VeyraLine:NSObject<NSURLSessionWebSocketDelegate>{@public unsigned visit;bool over;}
@property(strong)NSURLSession* web;@property(strong)NSURLSessionWebSocketTask* socket;
@end
@implementation VeyraLine
- (void)end:(int)status{ @synchronized(self){if(over)return;over=true;}
 squad::RoomNews n;n.kind=squad::RoomNews::Dropped;n.status=status;n.visit=visit;squad::roomInbox.put(n);[self.web invalidateAndCancel];}
- (void)listen{
 __weak VeyraLine* me=self;
 [self.socket receiveMessageWithCompletionHandler:^(NSURLSessionWebSocketMessage* m,NSError* e){
  VeyraLine* s=me;if(!s)return;if(e){[s end:0];return;}
  if(m.type==NSURLSessionWebSocketMessageTypeData&&m.data.length<=512){squad::RoomNews n;n.kind=squad::RoomNews::Told;n.status=200;n.visit=s->visit;n.body.assign((const char*)m.data.bytes,m.data.length);squad::roomInbox.put(n);}
  [s listen];}];
}
- (void)beat{ // answered by the service without waking the room
 __weak VeyraLine* me=self;
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,25*NSEC_PER_SEC),dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
  VeyraLine* s=me;if(!s||s->over)return;
  [s.socket sendMessage:[[NSURLSessionWebSocketMessage alloc]initWithString:@"ping"] completionHandler:^(NSError* e){if(e)[me end:0];}];[s beat];});
}
- (void)URLSession:(NSURLSession*)s webSocketTask:(NSURLSessionWebSocketTask*)t didOpenWithProtocol:(NSString*)p{
 squad::RoomNews n;n.kind=squad::RoomNews::Opened;n.visit=visit;squad::roomInbox.put(n);[self listen];[self beat];}
- (void)URLSession:(NSURLSession*)s webSocketTask:(NSURLSessionWebSocketTask*)t didCloseWithCode:(NSURLSessionWebSocketCloseCode)c reason:(NSData*)r{[self end:0];}
- (void)URLSession:(NSURLSession*)s task:(NSURLSessionTask*)t didCompleteWithError:(NSError*)e{
 NSInteger code=[t.response isKindOfClass:NSHTTPURLResponse.class]?((NSHTTPURLResponse*)t.response).statusCode:0;[self end:code==101?0:int(code)];}
@end
namespace squad{
static VeyraLine* openLine=nil;
static NSString* roomsBase(){
 if(const char* e=getenv("VEYRA_ROOMS"))return @(e);
 NSString* own=[NSUserDefaults.standardUserDefaults stringForKey:@"VeyraRooms"]; // somebody who runs their own
 return [own hasPrefix:@"https://"]?own:@(roomsAddress);
}
static NSURLSessionConfiguration* plainWeb(){
 auto c=NSURLSessionConfiguration.ephemeralSessionConfiguration;c.timeoutIntervalForRequest=10;c.HTTPShouldSetCookies=NO;c.HTTPAdditionalHeaders=@{@"User-Agent":@"Veyra"};return c;}
static NSURL* roomURL(const char* what,const std::string& name){
 NSString* base=roomsBase();if(!base.length)return nil;
 return [NSURL URLWithString:[NSString stringWithFormat:@"%@/v1/%s/%s?age=%c",base,what,name.c_str(),inviteAge]];}
static void setupLine(){
 roomLine.hush=[]{if(!openLine)return;VeyraLine* l=openLine;openLine=nil;@synchronized(l){l->over=true;}[l.socket cancelWithCloseCode:NSURLSessionWebSocketCloseCodeNormalClosure reason:nil];[l.web finishTasksAndInvalidate];};
 roomLine.host=[](const std::string& name,const std::string& owner,unsigned visit){
  roomLine.hush();NSURL* u=roomURL("host",name);if(!u){RoomNews n;n.kind=RoomNews::Dropped;n.visit=visit;roomInbox.put(n);return;}
  NSURLComponents* c=[NSURLComponents componentsWithURL:u resolvingAgainstBaseURL:NO];c.scheme=[c.scheme isEqual:@"http"]?@"ws":@"wss";
  NSMutableURLRequest* r=[NSMutableURLRequest requestWithURL:c.URL];[r setValue:@(owner.c_str()) forHTTPHeaderField:@"X-Owner"];
  VeyraLine* l=[VeyraLine new];l->visit=visit;l.web=[NSURLSession sessionWithConfiguration:plainWeb() delegate:l delegateQueue:nil];l.socket=[l.web webSocketTaskWithRequest:r];l.socket.maximumMessageSize=1024;openLine=l;[l.socket resume];
 };
 roomLine.tell=[](const std::string& note){
  VeyraLine* l=openLine;if(!l)return;
  [l.socket sendMessage:[[NSURLSessionWebSocketMessage alloc]initWithData:[NSData dataWithBytes:note.data() length:note.size()]] completionHandler:^(NSError* e){if(e)[l end:0];}];
 };
 roomLine.ask=[](const std::string& name,const std::string& note,unsigned visit){
  auto answer=[visit](int status,NSData* d){RoomNews n;n.kind=RoomNews::Told;n.status=status;n.visit=visit;if(d.length&&d.length<=512)n.body.assign((const char*)d.bytes,d.length);roomInbox.put(n);};
  NSURL* u=roomURL("join",name);if(!u){answer(0,nil);return;}
  NSMutableURLRequest* r=[NSMutableURLRequest requestWithURL:u];r.HTTPMethod=@"POST";r.HTTPBody=[NSData dataWithBytes:note.data() length:note.size()];
  NSURLSession* w=[NSURLSession sessionWithConfiguration:plainWeb()];
  [[w dataTaskWithRequest:r completionHandler:^(NSData* d,NSURLResponse* a,NSError* e){answer(e?0:int(((NSHTTPURLResponse*)a).statusCode),d);}]resume];[w finishTasksAndInvalidate];
 };
}
}
