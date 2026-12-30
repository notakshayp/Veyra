#pragma once
// Follow the same approach corridors as hollowtest.cpp. Seeking the brightest
// neighbour can trap a walker under a skylight without ever crossing a mouth.
struct CaveEntry {
 struct Point{float x,t;};
 std::vector<Point> path;
 size_t next=1;
 explicit CaveEntry(int i){
  path=i?std::vector<Point>{{3,-10},{0,-3},{.5f,5},{3.2f,14},{-1,23},{-2,33}}
        :std::vector<Point>{{17,-11},{11.5f,-3.5f},{8,.5f},{3,4.5f},{4,15},{0,28}};
  auto s=hollows::site[i];
  for(auto& a:path){a.x+=s.x;a.t=s.z-a.t;}
  player.x=path[0].x;player.z=path[0].t;
  player.yaw=atan2f(path[1].x-player.x,player.z-path[1].t);player.pitch=-.08f;
  startBelow=false;resetMotion();
 }
 bool steer(){
  while(next<path.size()){
   float dx=path[next].x-player.x,dz=player.z-path[next].t;
   if(len(dx,dz)<.85f){++next;continue;}
   float turn=atan2f(dx,dz)-player.yaw;
   player.yaw+=clamp(atan2f(sinf(turn),cosf(turn)),-.044f,.044f);
   keys['W']=true;return true;
  }
  keys['W']=false;
  return false;
 }
};
