// Input-only mission replay. Uses simulation state to steer, aim and choose
// from the actual offers. No forced spawns, movement, health or ammunition.
{
 const int key=atoi(getenv("SOLO_RUN"));
 const bool mixed=getenv("MIXED_AIM"),pathFirst=getenv("PATH_FIRST");
 const bool evade=getenv("KITE"),careful=getenv("WALK");
 rules::now=rules::Set();rules::now.sky=rules::ClearDay;
 base(1);closeMenu();showMap=0;quick=false;homeGround=false;
 player.quality=1;begin(key);
 if(!director.soloNormal()||!raid::on||!horde::ready||armed::endless)return 2;
 auto& b=gifts::self();V3 origin=me();float lowest=b.hp,last=b.hp,total=0;
 int hits=0,peak=0,peakNear=0,magazines=0,picks=0,first=-1,arrived=-1;
 int old=-1,frame=0;bool reload=false;
 float escape=0,veer=0,melee=0,blocked=0;
 printf("Normal solo seed %d distance %.1f, %s\n",key,size(origin-pad),evade?"evade":careful?"quiet":mixed?"mixed":"fight");
 for(;frame<60*900&&!menu;frame++){
  float t=frame/60.f;V3 pos=me();V3 to=pad-pos;
  float distance=len(to.x,to.z),course=atan2f(to.x,-to.z);
  bool hold=phase==raid::Heart;
  if(hold&&arrived<0)arrived=frame;
  float near=999;horde::Zed* target=nullptr;int count=0;
  for(auto& z:zed)if(lives(z)&&z.mind.friendId<0&&z.mind.mood>=horde::Hunt){
   float d=size(z.p-pos);if(d<6)count++;
   if(d<near&&d<22&&(d<14||horde::canSee(z.p.x,z.p.y+1.2f,z.p.z))){near=d;target=&z;}
  }
  if(!cine&&phase!=raid::Dead){peak=std::max(peak,hunting);peakNear=std::max(peakNear,count);}
  if(b.hp<last){hits++;total+=last-b.hp;lowest=mn(lowest,b.hp);if(first<0)first=frame;}
  last=b.hp;
  if(frame%600==0||old!=int(phase)){
   printf("t %.1f phase %d dist %.0f hold %.1f hp %.0f hunters %d within6 %d kills %d shots %d\n",t,int(phase),distance,route.limit,b.hp,hunting,count,horde::killed,armed::shots);
   fflush(stdout);old=int(phase);
  }
  memset(keys,0,sizeof keys);armed::trigger(false);armed::wantAim=false;
  if(choosing()&&hand.ready()){
   int pick=0,best=-1;
   for(int j=0;j<b.offered();j++){
    int o=b.option[j];
    int score=o>=gifts::Count?15:o==gifts::Vampire?13:o==gifts::Haste?12:o==gifts::Executioner?11:
     o==gifts::IronSkin?10:o==gifts::Sanctuary?9:o==gifts::QuickHands?8:o==gifts::Frenzy?7:o==gifts::SecondWind?6:3;
    if(pathFirst&&o<gifts::Count&&gifts::cards[o].group==gifts::Path)score=16;
    if(score>best){best=score;pick=j;}
   }
   int o=b.option[pick];
   if(take(pick)){++picks;printf("t %.1f pick %s\n",t,o<gifts::Count?gifts::cards[o].name:"fusion");}
  }else if(!waking()&&!cine&&(phase==Camp||phase==Crossing||hold)&&!visionOpen()){
   melee-=1.f/60;escape-=1.f/60;
   if(hold&&route.limit>2)course+=clamp(1.57f+(17-distance)*.095f,.26f,2.9f);
   if(escape>0)course+=veer;
   if(len(vx,vz)<.75f&&armed::act!=armed::Reloading)blocked+=1.f/60;else blocked=0;
   if(blocked>.43f){leap=true;escape=1.25f;veer=(frame/73&1)?1.12f:-1.12f;blocked=0;}
   bool shoot=target&&!evade&&near<(hold?17.f:13.f)&&armed::rounds[armed::now]>0&&armed::act!=armed::Reloading;
   float look=course,pitch=-.065f;
   if(shoot){
    V3 focus=target->b[mixed&&armed::shots%3?horde::Chest:horde::Head].p+V3{0,.045f,0}-V3{player.x,eyeHeight,player.z};
    look=atan2f(focus.x,-focus.z);pitch=atan2f(focus.y,len(focus.x,focus.z));
    if(near<3||count>=3)course=look+2.45f;
   }
   float d=armed::man::round_(look-player.yaw);
   player.yaw+=clamp(d,-.145f,.145f);player.pitch+=clamp(pitch-player.pitch,-.075f,.075f);
   if(shoot&&absf(d)<.08f)armed::trigger(true);
   if((!armed::rounds[armed::now]||(!target&&armed::rounds[armed::now]<14))&&armed::act==armed::Rest)armed::reload();
   float r=course-player.yaw;
   keys['W']=cosf(r)>.38f;keys['S']=cosf(r)<-.38f;
   keys['A']=sinf(r)<-.38f;keys['D']=sinf(r)>.38f;
   keys['C']=careful&&!hold&&near>7;
   keys[16]=!keys['C']&&(lungs>.12f||near<7||hold||armed::act==armed::Reloading);
   if(melee<=0&&(director.grab>0)){
    keyEvent('E',true);keyEvent('E',false);melee=.60f;
   }
  }
  ::tick(1.f/60);
  if(armed::act==armed::Reloading&&!reload)magazines++;reload=armed::act==armed::Reloading;
 }
 printf("RESULT %s time %.1f arrived %.1f hp %.1f floor %.1f first %.1f hits %d damage %.1f peak %d near %d kills %d shots %d reloads %d choices %d remain %.1f\n",
   phase==Quiet_?"extracted":phase==raid::Dead?"dead":"timeout",frame/60.f,arrived<0?-1.f:arrived/60.f,b.hp,lowest,first<0?-1.f:first/60.f,hits,total,peak,peakNear,horde::killed,armed::shots,magazines,picks,route.limit);
 leave();return 0;
}
