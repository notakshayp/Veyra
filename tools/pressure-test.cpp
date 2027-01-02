// clang++ -std=c++17 tools/pressure-test.cpp -o build/pressure-test
#include "../src/pressure.h"
#include <cassert>
#include <cstdio>
int main(){
 DisplayBudget budget;
 double t=10;
 budget.observe(t,0,true);
 auto window=[&](int missed,float gpu){
  for(int i=0;i<30;i++){
   t+=(i<missed?2.:1.)/60;
   budget.observe(t,gpu,true);
   budget.observe(t,gpu,true); // polling between two display callbacks
  }
 };
 window(0,32);window(1,30);window(8,5);
 assert(budget.level==0);
 window(3,21);assert(budget.level==1);
 window(3,21);assert(budget.level==2);
 window(20,32);assert(budget.level==2);
 for(int j=0;j<23;j++)window(0,11);
 assert(budget.level==2);
 window(0,11);assert(budget.level==1);
 budget.observe(t+=1,25,true);assert(budget.frames==0&&budget.level==1);
 budget.observe(t,0,false);assert(budget.level==0&&budget.previous==0);
 puts("Presentation feedback and recovery passed");
}
