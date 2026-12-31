#pragma once
namespace gifts {
// Drawn once in card space, again in perspective during an activation.
template<class Line>static void sigil(int id,Line line){
 auto path=[&](std::initializer_list<int> points){
  int last=-1;for(int p:points){if(last>=0)line(last/10-4,last%10-4,p/10-4,p%10-4);last=p;}
 };
 if(id==Breakwater){path({6,33,55,82});path({8,35,57,84});return;}
 if(id==Inferno){path({48,15,31,32,40,63,62,75,48,35,44,56});return;}
 if(id==Frenzy){path({4,84,62});path({84,66});path({12,34,16});path({32,54,36});return;}
 switch(id/6){
  case 0:path({48,40,22});path({40,62});break;
  case 1:path({40,24,53,38,74,43});break;
  case 2:path({11,17,48,77,71});break;
  case 3:path({41,13,26,48,66,73,41});break;
  case 4:path({6,42,86});path({28,44,68});break;
  case 5:path({34,13,32,56,75,54});break;
  case 6:path({48,12,76,40,16,72,48});break;
  case 7:path({2,34,42,54,82});path({16,48,76});break;
 }
 switch(id%6){
  case 0:path({24,46,64});break;
  case 1:path({14,74});path({43,45});break;
  case 2:path({2,24,6});path({82,64,86});break;
  case 3:path({40,48});path({26,62});break;
  case 4:path({20,42,60});path({28,46,68});break;
  case 5:path({14,32,54,36,14});path({34,52,74,56,34});break;
 }
}
static int icon=-1;static float spinLeft=0,shownAt=0;
static void flash(int id){icon=id;spinLeft=.44f;}
}
