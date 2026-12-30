// Draw islands by number and ask the game's own inspector about each.
#include "src/cover.h"
#include "src/solid.h"
#include "src/worthy.h"
#include <chrono>
int main(int argc,char**argv){
 int bad=0;using C=std::chrono::steady_clock;auto s=[](C::time_point a){return std::chrono::duration<double>(C::now()-a).count();};
 for(int i=1;i<argc;i++){seed=U(strtoul(argv[i],nullptr,10));auto a=C::now();hasty=true;makeWorld();if(landFits)hollows::await();double g=s(a);a=C::now();bool ok=worthy::island();bad+=!ok;
  printf("%s %u made in %.1f s, looked over in %.2f s, lake %.0f,%.0f %.0fx%.0f caves %+.0f%+.0f raven %.0f,%.0f ways %d  %s\n",ok?"FIT":"UNFIT",seed,g,s(a),LX,LZ,LRX,LRZ,hollows::mir[0],hollows::mir[1],hollows::site[1].x,hollows::site[1].z,[]{int n=0;for(auto&w:worthy::ways())n+=worthy::open(w);return n;}(),worthy::why);fflush(stdout);}
 return bad;
}
