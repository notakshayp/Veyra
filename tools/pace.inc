// Whole crossings, played by a script that walks the pinned route, aims like a
// person and takes a card when it can. It measures; it does not tune.
using namespace raid;namespace g=gifts;
struct Way_{const char* name;int gun;bool stands,sneaks,runs;float aim;};
const Way_ ways[]={{"fast",0,false,false,true,7.5f},{"ordinary",2,true,false,false,6.0f},{"defensive",3,true,false,false,5.0f},{"kiln",5,true,false,false,6.0f},{"quiet",1,false,true,false,6.0f}};
const char* pickFor=getenv("BUILD");
printf("route      players  minutes  kills  down  credits  picks  first  gaps(mean/min/max)  fusion  prob\n");
int bad=0;
for(int squad_:{1,2,4})for(auto& way:ways){if(getenv("SQUAD")&&atoi(getenv("SQUAD"))!=squad_)continue;if(getenv("ONLY")&&strcmp(getenv("ONLY"),way.name))continue;
 base(1);quick=true;raid::begin(hash1(7021+squad_));quick=false;raid::hush();for(int w=0;w<armed::gunsN;w++)armed::have[w]=false;armed::take(way.gun);phase=Crossing;armed::rest(.01f);armed::brace=1;
 director.soldiers=squad_;for(int i=1;i<squad_;i++){g::party[i].active=true;g::party[i].at=me();}
 V3 stops_[5];int n=0;for(auto& p:route.posts)stops_[n++]=p.pos;stops_[n++]=beacon;int at=0;float t=0,first=0,last=0,sum=0,lo=1e9f,hi=0;int gaps=0,downs=0,held=0;float calm=0,stuck=0;V3 was=me();
 std::vector<float> when;float rng_=0;(void)rng_;V3 back=me();
 for(int f=0;f<60*60*22&&at<n;f++){
  t+=1/60.f;auto& b=g::self();memset(keys,0,sizeof keys);
  // Friends shoot too. They are stood in for by steady, separate credit.
  for(int i=1;i<squad_;i++){auto& a=g::party[i];a.at=me()+V3{float(i)*2-3,0,2};static int slow_[4]={};if(a.pending){if(++slow_[i]>60*(4+i)){a.choose(a.serial,0);slow_[i]=0;}}else slow_[i]=0; /* somebody who reads for a few seconds and takes one */ a.hp=mx(a.hp,60);if(f%(way.sneaks?600:38+i*9)==0){Zed* z=nullptr;for(auto& q:zed)if(g::hostile(q)&&q.away<34&&(!z||q.away>z->away))z=&q;if(z){g::owner=i;g::root=g::begin_();g::wound(*z,armed::guns[i%3?0:2].harm*1.7f,0,a.at);g::owner=0;g::resolve();}}}
  // The steady player of the older fights: one target at a time, giving ground when pressed.
  float best=1e9f;int close_=0;for(auto& z:zed)if(g::hostile(z)&&z.mind.mood==horde::Hunt){close_+=z.away<7;if(z.away<best)best=z.away;}
  bool foe=best<(way.gun==5?13.f:way.gun==3?20.f:way.runs?17.f:28.f)&&(!way.sneaks||best<6);bool pressed=foe&&(best<3.4f||close_>5);if(foe){steady(f,way.aim,pressed);if(pressed&&(f/90)%3){ /* give ground sideways, towards where we are going */ V3 g_=stops_[at]-me();float a_=armed::man::round_(atan2(g_.x,-g_.z)-player.yaw);keys['D']=sinf(a_)>0;keys['A']=!keys['D'];}if(way.gun==5||way.gun==3)armed::wantAim=false;if(close_>2&&best<2.4f&&f%50==0)armed::strike();}else armed::wantFire=armed::wantAim=false;
  V3 to=stops_[at]-me();float d=len(to.x,to.z);bool stand=way.stands&&at<3;
  if(stand&&d<14){if(route.posts[at].won){at++;held=0;continue;}if(route.stand<0){if(++held>60*70){at++;held=0;continue;}if(calm>1.5f||held%240==0)signalPost();}}
  else if(!stand&&d<9){at++;continue;}
  else{ // follow the walked chart towards it, turning aside from steep ground
   float want=atan2(to.x,-to.z),pick=want,score=1e9f;for(int k=-4;k<=4;k++){float a=want+k*.30f,c=0;for(float s:{2.f,5.f,9.f}){float X=player.x+s*sinf(a),Z=player.z-s*cosf(a);c+=slopeAt(X,Z)*1.4f+(waterAt(X,Z)>ground(X,Z)+.8f?3:0)+(nearTrunk(X,Z,.5f)?1.5f:0);}c+=absf(k)*.28f;if(c<score){score=c;pick=a;}}
   if(stuck>0){pick+=1.5f*(at%2?1:-1);stuck-=1/60.f;}float rel=armed::man::round_(pick-player.yaw);bool fight=pressed;if(!foe){player.yaw+=rel*.12f;player.pitch*=.9f;rel*=.88f;}
   if(!fight){keys['W']=cosf(rel)>.35f;keys['S']=cosf(rel)<-.35f;keys['D']=sinf(rel)>.35f;keys['A']=sinf(rel)<-.35f;keys[16]=way.runs||(!foe&&!way.sneaks&&(f/60)%9<5);keys['C']=way.sneaks;}
   if(f%180==0){if(size(me()-was)<1.2f&&!fight){stuck=1.6f;leap=true;}was=me();}}
  calm=foe?0:calm+1/60.f;if(director.grab>0)raid::use();
  if(b.pending&&hand.ready()){{int c=0;for(int i=0;i<b.offered();i++){int o=b.option[i];if(o>=g::Count){c=i;break;}if(b.has(o))c=i;}if(pickFor)for(int i=0;i<b.offered();i++)for(const char* p=pickFor;*p;p++)if(b.option[i]<g::Count&&strstr(pickFor,g::cards[b.option[i]].name)){c=i;break;}int l=b.level;handKey('1'+c);if(b.level>l){if(!first)first=t;else{float gap=t-last;sum+=gap;gaps++;lo=mn(lo,gap);hi=mx(hi,gap);}last=t;}}}
  if(getenv("TRACE")&&f%1800==0)printf("  t %.0f at %.0f %.0f leg %d d %.0f foe %.0f hunting %d alive %d beat %d stuck %.1f\n",t,player.x,player.z,at,d,best,hunting,horde::alive,director.beat,stuck);
  float hp=b.hp;::tick(1/60.f);if(hp>0&&g::self().hp<=0)downs++;if(g::self().hp<=0||phase==raid::Dead){g::self().hp=100;g::self().down=0;g::self().grace=4;for(auto& z:zed)if(lives(z)&&z.away<9){z.v=unit(z.p-me())*6;z.stun=2.5f;}horde::health=100;if(phase==raid::Dead){phase=Crossing;black=0;menu=0;}}
 }
 auto& b=g::self();const char* fu=b.fusion==g::none?"-":g::pairs[b.fusion].name;
 printf("%-10s %d        %5.1f    %4d   %3d   %5.0f    %2d     %4.0f   %4.0f/%3.0f/%3.0f         %-14s %s   ",way.name,squad_,t/60,b.total,downs,b.progress/4.f,b.level,first,gaps?sum/gaps:0,gaps?lo:0,hi,fu,at<n?"NOT ARRIVED":"arrived");
 for(int k=0;k<g::Count;k++)if(b.has(k))printf("%s %s, ",g::cards[k].name,g::numerals[b.rank(k)]);if(squad_>1){printf(" | friends");for(int i=1;i<squad_;i++)printf(" %d",g::party[i].progress/4);}printf("\n");fflush(stdout);bad+=at<n;raid::leave();}
return bad!=0;
