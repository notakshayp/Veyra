"""Exercise the unmodified game state reader and writer with rendering stubbed out."""
from pathlib import Path
import subprocess, tempfile
game=Path('src/game.h').read_text()
test=game[game.index('static const char* savePath;'):game.index('void announce(')]
code='''#include "src/walk.h"
#include <cassert>
void initRenderer(){}
void uploadWorld(){}
namespace music{static void keep(const char*,bool){}}
static int worldBusy=0;
''' +test+'''
static void keepWorlds(const State&){}static void recall(bool){}
int main(int argc,char**argv){
 assert(argc==2);
 savePath=argv[1]; makeWorld();arrive(2);
 player.volume=.61f;player.grade=5;player.fixed=1;player.preset=3;player.hour=18.3f;
 keys['W']=1;
 for(int i=0;i<75;i++)updateWalk(1.f/60);
 State checkpoint=player;saveGame();
 player=State();arrive(0);
 assert(player.x!=checkpoint.x);
 boot(argv[1]);
 assert(!memcmp(&player,&checkpoint,sizeof(State)));
 assert(absf(eyeHeight-ground(player.x,player.z)-1.69f)<.001f);
 printf("PASS. Restore after walking, location, orientation, height, time, camera treatment, weather and volume.\\n");
 auto file=fopen(argv[1],"wb");assert(file);fputc(0,file);fclose(file);
 player=State();boot(argv[1]);
 assert(player.x==landingSpot(0).x&&player.z==landingSpot(0).z);
 printf("PASS. Short save falls back to a new walk.\\n");
}'''
with tempfile.TemporaryDirectory() as work:
 t=Path(work)
 (t/'resume.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-O3','-ffp-contract=off','-I.',str(t/'resume.cpp'),'-o',str(t/'resume')],check=True)
 subprocess.run([str(t/'resume'),str(t/'validation.bin')],check=True)
