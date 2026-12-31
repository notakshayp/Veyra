#pragma once
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>
#include <sys/socket.h>

namespace squad {
// One slot per destination. Only sealed datagrams cross the thread boundary.
// A skipped render may retry the same sequence briefly, never invent input.
class SendClock {
 using Clock=std::chrono::steady_clock;
 struct Slot {
  sockaddr_storage dst{};
  socklen_t len=0;
  int bytes=0;
  unsigned char packet[1280]{};
  Clock::time_point until{};
 };
 std::array<Slot,4> slots{};
 std::thread worker;
 std::mutex guard;
 std::condition_variable wake;
 bool closing=false;
 void run(int fd){
  using namespace std::chrono;
  constexpr auto step=nanoseconds(1000000000/30);
  auto deadline=Clock::now()+step;
  std::unique_lock<std::mutex> lock(guard);
  while(!closing){
   if(wake.wait_until(lock,deadline,[&]{return closing;}))break;
   auto now=Clock::now();
   // Socket is nonblocking. Hold the lock so clear() is an actual barrier.
   for(auto& s:slots)if(s.bytes && now<s.until)
    sendto(fd,s.packet,s.bytes,0,reinterpret_cast<const sockaddr*>(&s.dst),s.len);
   deadline+=step;
   if(deadline<=now)deadline=now+step;
  }
 }
public:
 ~SendClock(){stop();}
 void stop(){
  if(worker.joinable()){
   {std::lock_guard<std::mutex> lock(guard);closing=true;}
   wake.notify_one();worker.join();
  }
  slots={};closing=false;
 }
 void clear(int index){
  std::lock_guard<std::mutex> lock(guard);
  if(index<0)slots={};
  else slots[index]={};
 }
 void stage(int fd,int index,const sockaddr* dst,socklen_t len,const void* data,int bytes){
  if(!worker.joinable())worker=std::thread(&SendClock::run,this,fd);
  std::lock_guard<std::mutex> lock(guard);
  auto& s=slots[index];
  if(len>sizeof s.dst||bytes<=0||size_t(bytes)>sizeof s.packet)return;
  memcpy(&s.dst,dst,len);s.len=len;
  memcpy(s.packet,data,bytes);s.bytes=bytes;
  s.until=Clock::now()+std::chrono::milliseconds(100);
 }
};
}
