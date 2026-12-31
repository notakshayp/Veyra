#pragma once
#include "link.h"

namespace squad {
// Names never change the slot used for authentication, damage or voice.
struct Callsign {
 static constexpr size_t limit=16;
 char text[limit+1]{};
 static bool allowed(unsigned char c){
  return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
         c==' '||c=='-'||c=='_'||c=='.'||c=='\'';
 }
 static std::string clean(const std::string& input){
  std::string s;
  for(unsigned char c:input){
   if(s.size()==limit)break;
   if(allowed(c)&&(c!=' '||(!s.empty()&&s.back()!=' ')))s+=c;
  }
  return s;
 }
 static Callsign from(const std::string& input){
  Callsign name{};auto s=clean(input);
  if(!s.empty()&&s.back()==' ')s.pop_back();
  memcpy(name.text,s.data(),s.size());return name;
 }
 bool valid()const{
  if(text[limit])return false;
  auto canonical=from(text);
  return !memcmp(text,canonical.text,sizeof text);
 }
};
struct Standing {
 Callsign name{};
 uint16_t ping=0; // Zero means no recent measurement. Slot zero is the host.
 uint32_t kills=0,damage=0;
 uint16_t heads=0,runes=0,rounds=0,hits=0;
};
struct Scoreboard {
 uint32_t run=0,mask=0;
 Standing rows[4]{};
 bool present(int slot)const{return slot>=0&&slot<4&&(mask&(1u<<slot));}
 const char* label(int slot)const{
  static const char* defaults[]={"Host","Player 2","Player 3","Player 4"};
  return rows[slot].name.text[0]?rows[slot].name.text:defaults[slot];
 }
 bool valid(int me,uint32_t current)const{
  if(run!=current||mask>15||!present(0)||!present(me)||rows[0].ping)return false;
  for(auto& row:rows)if(!row.name.valid()||row.ping>1000)return false;
  return true;
 }
};
static_assert(sizeof(Scoreboard)<=payload);
struct Scores {
 Callsign mine{},names[4]{};
 Scoreboard latest{};
 uint64_t seq=0,nameSeq[4]{};
 double next=0;
 bool held=false;
 void clear(){
  auto saved=mine;*this=Scores{};mine=saved;
 }
 void resetRun(uint32_t run){
  latest.run=run;
  for(auto& row:latest.rows){row.kills=row.damage=0;row.heads=row.runes=row.rounds=row.hits=0;}
  next=0;
 }
 void resetSlot(int slot){
  names[slot]={};nameSeq[slot]=0;next=0;
  latest.mask&=~(1u<<slot);latest.rows[slot]={};
 }
 void identify(int slot,const Message& msg,int n){
  Callsign name{};
  if(slot<1||slot>3||msg.seq<=nameSeq[slot]||!msg.read(name,n)||!name.valid())return;
  nameSeq[slot]=msg.seq;
  if(memcmp(names[slot].text,name.text,sizeof name.text)){names[slot]=name;next=0;}
 }
 bool receive(int me,uint32_t run,const Message& msg,int n){
  Scoreboard board{};
  if(msg.seq<=seq||!msg.read(board,n)||!board.valid(me,run))return false;
  seq=msg.seq;latest=board;return true;
 }
};
}
