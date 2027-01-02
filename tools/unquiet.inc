// The weight of a gun, what waits in the quiet, flares, rules and kept settings.
using namespace raid;int bad=0;auto expect=[&](bool ok,const char*what){bad+=!ok;printf("%s %s\n",ok?"PASS":"FAIL",what);};
auto fresh=[&]{menu=0;showMap=0;if(raid::on)leave();rules::now=rules::Set();base(1);raid::begin(4242);black=0;armed::take(0);armed::rest(.001f);for(auto&z:horde::zed)z.s=horde::Gone;dens.clear();director.armed=false;nextStalk=nextWake=9999;memset(keys,0,sizeof keys);};
auto run=[&](float t,auto each){for(int i=0;i<int(t*60);i++){each();::tick(1/60.f);}};auto rest_=[&]{gifts::self().hp=horde::health=100;gifts::self().pending=0;};
auto front=[&](float d,float side=0){V3 p{player.x+sinf(player.yaw)*d+cosf(player.yaw)*side,0,player.z-cosf(player.yaw)*d+sinf(player.yaw)*side};p.y=ground(p.x,p.z);return p;};
auto hunter=[&](V3 p){auto*z=raid::spawn(p.x,p.z);z->mind.mood=horde::Hunt;z->mind.heard=me();z->mind.warning=1;z->hp=z->full=900;return z;};
// ---- weight
{fresh();keys['W']=true;run(2,rest_);float walk=len(vx,vz);armed::wantFire=true;float slow=99;run(1.1f,[&]{rest_();armed::rounds[0]=30;slow=mn(slow,len(vx,vz));});armed::wantFire=false;printf("  M4: walking %.2f, firing %.2f m/s\n",walk,slow);expect(slow<walk*.72f&&slow>walk*.35f,"firing a rifle slows you, and does not root you");
 run(1.5f,rest_);expect(len(vx,vz)>walk*.93f,"and lets go again afterwards");armed::now=armed::next_=1;armed::rest(.001f);run(.3f,rest_);slow=99;for(int i=0;i<60;i++){rest_();armed::rounds[1]=17;if(i%9==0)armed::trigger(true);else armed::wantFire=false;::tick(1/60.f);slow=mn(slow,len(vx,vz));}printf("  pistol firing %.2f\n",slow);expect(slow>walk*.78f,"a pistol hardly slows you");}
{float took[2];for(int g:{0,1}){fresh();armed::now=armed::next_=g;armed::rest(.001f);keys['W']=true;keys[16]=true;run(1.5f,rest_);expect(armed::run>.8f,"at a run the gun is down");int was=armed::shots;float t=0;while(armed::shots==was&&t<1){armed::pulled=true;armed::wantFire=true;::tick(1/120.f);t+=1/120.f;}took[g]=t;armed::wantFire=false;}printf("  first shot out of a run: M4 %.2f s, pistol %.2f s\n",took[0],took[1]);expect(took[0]>.09f&&took[0]<.30f&&took[1]<took[0],"a long gun takes a moment to come up");}
// ---- a leap
{int hit=0,past=0,none=0;for(int t=0;t<14;t++){fresh();auto*z=hunter(front(7.5f));z->mind.charging=true;z->yaw=atan2f(player.x-z->p.x,z->p.z-player.z);bool leapt=false,dodge=t>=7,struck=false;float hp=100;
  for(int i=0;i<300;i++){horde::lastLeap=mn(horde::lastLeap,.2f);if(!leapt)gifts::self().hp=horde::health=100;z->mind.since=0;::tick(1/60.f);if(z->mind.leap>=.36f){if(!leapt)hp=gifts::self().hp;leapt=true;if(dodge)keys['D']=keys[16]=true;}if(leapt&&z->mind.struck)struck=true;if(getenv("LOUD")&&t==0&&z->mind.leap>=.3f)printf("    leap %.2f d %.2f y %.2f lift %.2f v %.1f struck %d stun %.2f rise %.2f\n",z->mind.leap,z->away,z->p.y-ground(z->p.x,z->p.z),z->lift,len(z->v.x,z->v.z),z->mind.struck,z->stun,mx(feet,eyeHeight-1.72f)-z->p.y);if(leapt&&z->mind.leap<0)break;}
  if(getenv("LOUD")&&!dodge)printf("   %d struck %d hp %.0f end d %.2f rise %.2f stun %.2f grace %.1f slope %.2f\n",t,struck,gifts::self().hp,z->away,z->p.y-(eyeHeight-1.72f),z->stun,gifts::self().grace,slopeAt(z->p.x,z->p.z));
  if(!leapt)none++;else if(dodge)past+=!struck;else hit+=struck&&gifts::self().hp<hp;}
 printf("  stood still: caught %d of 7. stepped aside: missed %d of 7. no leap %d\n",hit,past,none);expect(none==0&&hit>=5,"a runner throws itself at you");expect(past>=5,"and misses whoever steps aside");}
// ---- the one that stands still
{fresh();auto*z=hunter(front(22));z->mind.stalk=true;z->mind.memory=99;V3 was=z->p;run(3,[&]{rest_();z->mind.since=0;});float held=len(z->p.x-was.x,z->p.z-was.z);player.yaw+=PI;run(3,[&]{rest_();z->mind.since=0;});float came=len(z->p.x-was.x,z->p.z-was.z);printf("  watched: %.2f m, unwatched: %.1f m\n",held,came);expect(held<.8f&&z->mind.stalk,"it does not move while you look");expect(came>7,"and comes when you do not");run(6,[&]{rest_();z->mind.since=0;});expect(!z->mind.stalk,"close behind you it is done waiting");}
// Flanks and tree cover are valid. Check concealment at the spawn tick,
 // before the approaching stalker has walked clear of the cover.
{fresh();director.armed=true;int n=0;
 for(int t=0;t<12&&!n;t++){
  nextStalk=0;director.beat=Calm;director.left=9;
  rest_();::tick(1/60.f);
  for(auto&z:horde::zed)if(lives(z)&&z.mind.stalk){
   n++;V3 d=z.p-me();float y=0;
   auto state=z.s;z.s=horde::Gone; // exclude itself from the occupancy test
   bool concealed=raid::hidden(z.p.x,z.p.z,false,y);
   z.s=state;
   expect(len(d.x,d.z)>35&&concealed,"the stalker starts at distance on a concealed approach");
  }
 }
 expect(n==1,"in the quiet, one of them");
}
// ---- not dead
{fresh();auto*z=hunter(front(1.9f));z->hp=1;horde::shot(armed::eyeAt(),unit(z->b[horde::Chest].p-armed::eyeAt()),40,true);run(4,[&]{rest_();for(auto&q:horde::zed)if(&q!=z)q.s=horde::Gone;});bool down=z->s==horde::Lying;z->rest=9;z->torn=0;z->cuts=0;V3 at=front(1.7f);player.x+=z->p.x-at.x;player.z+=z->p.z-at.z;nextWake=0;bool up=false;run(8,[&]{rest_();up|=z->s==horde::Chase&&z->crawl>0;});expect(down&&up,"one of the dead takes hold of you");expect(nextWake>10,"and it is a while before another does");}
// ---- flares
{auto x=[&]{keyEvent('X',true);keyEvent('X',false);};auto pull=[&]{armed::trigger(true);run(.05f,rest_);armed::trigger(false);};
 auto newest=[&]{const gifts::Lit* b=gifts::lit;for(auto&f:gifts::lit)if(f.age<b->age)b=&f;return *b;};
 fresh();armed::swap(0);run(1,rest_);int had[armed::gunsN];memcpy(had,armed::rounds,sizeof had);int was=armed::now;auto*z=raid::spawn(front(70).x,front(70).z);z->mind.mood=horde::Rest;int left=gifts::flaresLeft;
 x();run(1,rest_);expect(armed::signal_.held&&gifts::flaresLeft==left,"X brings out the flare pistol and spends nothing");
 x();run(1,rest_);expect(!armed::signal_.held&&armed::now==was&&gifts::flaresLeft==left,"X again puts it away unspent");
 x();run(1,rest_);player.pitch=1.2f;pull();expect(gifts::flaresLeft==left-1,"a pull spends one");float top=0;run(.4f,rest_);expect(armed::signal_.held&&!armed::signal_.loaded,"it is empty after the shot");bool fed=false;
 run(3.4f,[&]{rest_();fed|=armed::signal_.held&&armed::signal_.loaded&&armed::signal_.spare==1;for(auto&f:gifts::lit)if(f.age<gifts::flareLife)top=mx(top,gifts::flareNow(f).y-feet);});printf("  it climbs %.0f m\n",top);
 expect(fed,"the next is taken from the side");expect(!armed::signal_.held&&armed::now==was,"and the old gun comes back by itself");expect(top>40&&armed::flareW>.5f,"it hangs high and lights the ground");expect(z->mind.mood>=horde::Listen,"whatever is near hears it");
 expect(!memcmp(had,armed::rounds,sizeof had),"no gun lost a round to it");
 player.pitch=-.12f;x();run(1,rest_);V3 d=unit(armed::aimed());V3 from=armed::eyeAt();pull();auto f=newest();V3 to=unit(f.to-from);expect(armed::dot(d,to)>.98f,"it goes where it is pointed");run(12,rest_);f=newest();V3 p=gifts::flareNow(f);printf("  sent low, it lies %.0f m off, %.2f m above the ground\n",size(p-from),p.y-ground(p.x,p.z));expect(f.lies&&absf(p.y-mx(ground(p.x,p.z),waterAt(p.x,p.z)))<.6f,"and burns on where it falls");
 x();run(1,rest_);keyEvent('4',true);keyEvent('4',false);run(1,rest_);expect(armed::now==3&&!armed::signal_.held,"a number key goes straight to that gun");
 armed::swap(1);run(1,rest_);x();run(1,rest_);expect(armed::signal_.held&&gifts::flaresLeft==1&&armed::signal_.spare==0,"the last one is in the barrel, the side is empty");pull();run(2.5f,rest_);expect(armed::now==1&&!armed::signal_.held,"it comes back to the pistol too");expect(gifts::flaresLeft==0,"there are three");
 x();run(1,rest_);expect(!armed::signal_.held,"with none left it stays away");run(32,rest_);expect(armed::flareW==0,"and they burn out");
 for(V3 q:{V3{0,1,0},V3{.6f,-.3f,.742f},V3{-.9f,.1f,-.424f},V3{.01f,-.7f,-.714f}}){unsigned n=gifts::flareCount(255,unit(q));expect(armed::dot(gifts::flareWay(n,0),unit(q))>.9999f&&n!=255,"the way it points survives the journey");}
 expect(armed::dot(gifts::flareWay(7,1),gifts::flareUp(1))>.9999f,"an older copy's flare still goes up");}
// ---- rules
{float took[3];for(int h=0;h<3;h++){fresh();rules::now.hard=h;gifts::self().hp=100;gifts::self().grace=0;director.time=0;harm(20,me()+V3{1,0,0});took[h]=100-gifts::self().hp;}printf("  the same blow: %.1f, %.1f, %.1f\n",took[0],took[1],took[2]);expect(took[0]<took[1]&&took[1]<took[2],"difficulty changes what a blow costs");
 int goal[3];for(int s=0;s<3;s++){rules::now=rules::Set();rules::now.size=s;Director d;d.start(Surge,44);d.big=true;d.observe(.016f,16,1);d.tick(.016f,100,0,150,false,false,true);goal[s]=d.goal;}rules::now=rules::Set();printf("  crowds of %d, %d, %d\n",goal[0],goal[1],goal[2]);expect(goal[0]<goal[1]&&goal[1]<goal[2]&&goal[2]<horde::most-100,"horde size changes how many come");}
// ---- kept
{fresh();leave();static char p[200];snprintf(p,sizeof p,"%s/prefs-test",getenv("TMPDIR")?getenv("TMPDIR"):"/tmp");const char*was=savePath;savePath=p;foley::volume[1]=.35f;subtitleSize=2;aimSpeed=.7f;invertLook=true;rules::wanted.hard=rules::Story;expect(rebind(5,'E')&&binds[5].key=='E'&&binds[6].key=='R',"a key that is taken changes places");expect(!rebind(5,'N')&&!rebind(5,'1'),"keys with a use of their own stay put");writeChoices();
 foley::volume[1]=1;subtitleSize=1;aimSpeed=1;invertLook=false;rules::wanted=rules::Set();for(auto&b:binds)b.key=b.usual;readChoices();expect(absf(foley::volume[1]-.35f)<.01f&&subtitleSize==2&&absf(aimSpeed-.7f)<.01f&&invertLook&&rules::wanted.hard==rules::Story&&binds[5].key=='E',"volumes, subtitles, keys and mission survive a restart");
 expect(meant('E')=='R'&&meant('R')=='E'&&meant('W')=='W'&&meant('M')=='M',"the new key does the old key's work");for(const char*t:{".prefs",".choices"})remove((std::string(p)+t).c_str());savePath=was;foley::volume[1]=1;subtitleSize=1;aimSpeed=1;invertLook=false;rules::wanted=rules::Set();for(auto&b:binds)b.key=b.usual;}
printf("%s\n",bad?"UNQUIET FAILED":"UNQUIET COMPLETE");return bad!=0;
