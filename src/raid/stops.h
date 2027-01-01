#pragma once
namespace raid {
static bool nearPad=false; // and the light beside the start, for the same reason
static bool homeGround=false; // start where the walks used to, and awake: for tests that need ground they know
struct Stop{V3 pos;bool present=false,won=false;int reward=-1;float stood[4]{};};
struct CrossingState{
 Stop posts[3];int stand=-1,targets=0,heads=0;
 float belief=.66f,held=0,limit=0;
 float rankTime=0,rewardTime=0,guideTime=0,readyTime=0,nextGuide=1e6f,remind=0;
 int reward=-1;bool waveReady=false,wasInside=false;
};
static CrossingState route;
static const char*const stopNames[]={"Signal camp","The Petrel","Stone circle"};
// Props share the crystal's mesh and passes. Append collision circles to
// the trunk grid and remove only this suffix when the walk is restored.
static int firstPost=-1,lastPost=-1;
static unsigned revision=0;
static bool lab=false;
static void clearPosts(){
 if(firstPost>=0&&trunkCount==lastPost&&revision==landingRevision){
  while(trunkCount>firstPost){
   auto&t=trunks[trunkCount--];trunkHead[trunkCell(fl(t.x/8),fl(t.z/8))]=t.next;
  }
 }
 firstPost=lastPost=-1;lab=false;slab_.on=false;hollows::placed.clear();
}
static void landmark(int k,V3 center){
 Thing&t=thing[Post0+k];t={true,center,Q(),0,int(ti.size()),0,{}};
 auto lift=[&](float x,float z,float offset){return V3{x,ground(center.x+x,center.z+z)-center.y+offset,z};};
 auto block=[&](V3 p,float radius){registerTrunk(center.x+p.x,center.z+p.z,radius);};
 const int oak=19,iron=43,orange=69,granite=94,white=120;
 auto face=[&](V3 a,V3 b,V3 c,V3 d,int shade){
  V3 n=unit(armed::cross(b-a,c-a));unsigned first=unsigned(tv.size());
  for(V3 p:{a,b,c,d}){
   Vert v{};v.x=p.x;v.y=p.y;v.z=p.z;v.n[0]=n.x*127;v.n[1]=n.y*127;v.n[2]=n.z*127;v.n[3]=shade;tv.push_back(v);
  }
  for(unsigned i:{0,1,2,0,2,3})ti.push_back(first+i);
 };
 auto beam=[&](V3 a,V3 b,float width_,float height_,int shade){
  V3 d=unit(b-a),x=unit(armed::cross(d,absf(d.y)>.96f?V3{0,0,1}:V3{0,1,0}))*(width_*.5f);
  V3 y=unit(armed::cross(d,x))*(height_*.5f);
  V3 p[]={a-x-y,a+x-y,a+x+y,a-x+y,b-x-y,b+x-y,b+x+y,b-x+y};
  for(int i=0;i<4;i++){int j=(i+1)%4;face(p[i],p[j],p[j+4],p[i+4],shade);}
  face(p[3],p[2],p[1],p[0],shade);face(p[4],p[5],p[6],p[7],shade);
 };
 if(k==0){
  V3 foot=lift(1,-1,-.4f),top=foot+V3{.42f,5.7f,.34f};
  beam(foot,top,.12f,.11f,iron);block(foot,.42f);
  for(int j=0;j<3;j++){
   V3 a=top+V3{0,-.21f*j,0},b=a+V3{1.5f-.25f*j,-.28f,.14f};
   face(a,b,b+V3{-.1f,-.21f,.05f},a+V3{0,-.21f,0},j==1?white:orange);
  }
  for(int j=0;j<6;j++){
   V3 p=lift(-2.9f+(j%3)*1.16f,-1.1f-1.6f*(j/3),.22f);block(p,.72f);
   V3 x{.43f,0,.03f*j};beam(p-x,p+x,.74f,.56f,oak);
   for(int sign:{-1,1}){
    V3 q=p+x*(sign*.77f);beam(q-x*.06f,q+x*.06f,.78f,.6f,iron);
   }
   if(j==2){
    p.y+=.41f;beam(p-x*.6f,p+x*.6f,.3f,.29f,iron);
    beam(p,p+V3{.13f,1.1f,.15f},.016f,.016f,iron);
    for(int i=0;i<4;i++){V3 a=p+V3{-.15f+.04f*i,0,.16f};beam(a,a+V3{0,.08f,0},.019f,.026f,white);}
   }
  }
  for(int j=0;j<6;j++)beam(lift(-2+j*.6f,2,.05f),lift(-.8f+j*.5f,1.45f+.08f*j,.07f),.21f,.072f,j%3?oak:orange);
 }else if(k==1){
  // Petrel's split keel, tapered planking, missing port boards and broken ribs.
  auto hull=[](int side,int i,int j){
   float u=(i-7)/7.f,h=j*.2f;
   return V3{side*(.35f+.96f*h)*(1-.82f*u*u),-.25f+h*1.45f+.53f*u*u+side*.18f*h,u*4.7f};
  };
  float y=-10;for(int i=0;i<=14;i++)y=mx(y,lift(0,hull(1,i,0).z,0).y-hull(1,i,0).y);
  V3 base{0,y-.34f,0};
  for(int side:{-1,1})for(int i=0;i<14;i++){
   for(int j=0;j<5;j++){
    if(side>0&&i>7&&i<12&&j>1)continue;
    beam(base+hull(side,i,j),base+hull(side,i+1,j),.12f,.294f,j==4?orange:j==3?white:oak);
   }
   if(i%2==0)beam(base+hull(side,i,0),base+hull(side,i,6),.16f,.17f,iron);
   block(hull(side,i,2),.78f);
   if(side<0&&i%4==1)beam(base+hull(-1,i,3),base+hull(1,i,3),.3f,.11f,oak);
  }
  beam(lift(1.8f,-.3f,.1f),lift(2.7f,2.8f,.05f),.19f,.085f,white);
 }else{
  for(int j=0;j<12;j++){
   float angle=TAU*j/12;V3 a=lift(5.3f*sinf(angle),5.3f*cosf(angle),-.65f);block(a,.98f);
   V3 lean={.24f*(j%3-1),2.09f+.47f*(j%5),.17f*(j%4-2)};
   auto edge=[&](int b,int ring){
    float phi=TAU*b/7,q=ring/4.f,r=(.58f+.11f*cos(b*7+j))*(1-.29f*q);
    return a+lean*q+V3{r*cosf(phi),.13f*sinf(b*8+j)*q,r*sinf(phi)};
   };
   for(int i=0;i<7;i++){
    for(int r=0;r<4;r++)face(edge(i,r),edge(i,r+1),edge(i+1,r+1),edge(i+1,r),granite);
    face(edge(i,4),a+lean,edge(i+1,4),edge(i+1,4),granite);
   }
  }
 }
 t.n=int(ti.size())-t.first;dirty=true;
}
// Veyra's own layout, chosen on the ground and written down. A restart, a guest
// or another session must never move it. Heights come from the land itself; if
// the land ever changes under them, this says so and the search below is used.
struct Authored{float x,y,z,yaw;};
static const Authored landingPlace={coveX,72.58f,coveZ,-.06f};
static const Authored standsAt[3]={{-170.9f,19.81f,489.0f,0},{-810.4f,57.61f,33.9f,0},{-1127.2f,44.44f,-104.1f,0}};
constexpr U layoutKey=5150u;              // rocks and the stone; never enemies or rewards
static void buildLab();
static bool pinned(){
 if(!homeGround||seed!=paleKey)return false;
 for(auto a:{landingPlace,standsAt[0],standsAt[1],standsAt[2]})if(absf(ground(a.x,a.z)-a.y)>.75f||slopeAt(a.x,a.z)>.3f)return false;
 return true;
}
static void outposts(RNG rng){
 route=CrossingState();armed::mastery=0;armed::reloadRate=1;
 V3 line=pad-camp;float trip=mx(1,len(line.x,line.z));V3 side={-line.z/trip,0,line.x/trip};
 for(int i=0;i<3;i++){
  auto&post=route.posts[i];float best=1.e8f;
  if(pinned()){post.pos={standsAt[i].x,ground(standsAt[i].x,standsAt[i].z),standsAt[i].z};post.present=true;continue;}
  for(int j=0;j<1300;j++){
   float f=(i+1)*.24f+(rng.next()-.5f)*.11f;
   V3 q=camp+line*f+side*((rng.next()-.5f)*(j<220?58.f:j<760?270.f:720.f));
   float x=q.x,z=q.z;if(absf(x)>3990||absf(z)>3990)continue;
   if(reached_&&!reached_[int((x+L0)/8)+int((z+L0)/8)*1024])continue;
   q.y=ground(x,z);if(q.y-waterAt(x,z)<.6f||inRock(x,z)||nearTrunk(x,z,2.4f))continue;
   float slope=slopeAt(x,z);if(slope>(j<760?.40f:.64f))continue;
   float penalty=slope*100+absf(armed::dot(q-camp,side))*.22f+absf(f-(i+1)*.24f)*200;
   if(penalty<best){post.pos=q;post.present=true;best=penalty;}
  }
 }
 firstPost=trunkCount;revision=landingRevision;
 if(!homeGround)buildLab();loadShip();
 for(int i=0;i<3;i++)if(route.posts[i].present)landmark(i,route.posts[i].pos);
 lastPost=trunkCount;
}
static float power(){return 1;}
static void updateReload(){auto& b=gifts::self();armed::reloadRate=1+b.val(gifts::QuickHands)+(b.harvest>0?b.val(gifts::Harvest):0);}
static void progress(float dt){
 auto&r=route;
 updateReload();r.guideTime=mx(0,r.guideTime-dt);
 if(phase==Crossing){
  float distance=len(player.x-pad.x,player.z-pad.z);
  if(director.hall!=r.wasInside){r.wasInside=director.hall;r.guideTime=5;}
  r.remind+=dt;
  if(r.remind>46&&r.stand<0&&director.beat!=Surge){r.guideTime=3.5f;r.remind=0;}
  if(!director.hall&&distance<=r.nextGuide){
   r.nextGuide=distance>125?distance-100:distance>45?45:-1;
   r.guideTime=4.5f;r.remind=0;
  }
 }
}
static bool signalPostAt(V3 origin){
 if(phase!=Crossing||!director.armed||director.hall||route.stand>=0)return false;
 for(int i=0;i<3;i++){
  auto&p=route.posts[i];
  if(!p.present||p.won||size(p.pos-origin)>=22)continue;
  for(float& f:p.stood)f=0;
  route.stand=i;route.held=0;route.targets=horde::killed;director.big=true;
  director.start(Build,15);
  announce(stopNames[i]);react(40+3*i);
  foley::send(foley::RubyHit,.92f,.78f);noise(p.pos,110,2.2f);
  return true;
 }
 return false;
}
static bool signalPost(){return signalPostAt(me());}
static void crossing(float dt){
 auto&r=route;auto&D=director;progress(dt);
 if(horde::heads>r.heads)r.belief=mn(1,r.belief+.07f*(horde::heads-r.heads));
 r.heads=horde::heads;
 if((D.beat==Surge||r.stand>=0)&&hunting>4&&len(vx,vz)<2.5f)r.belief=mn(1,r.belief+.014f*dt);
 armed::belief=r.belief;
 if(phase!=Crossing||!D.armed||D.hall){r.stand=-1;return;}
 if(r.stand<0)return;
 auto&p=r.posts[r.stand];float range=size(p.pos-horde::targetAt(p.pos));
 if(range>48){r.stand=-1;return;}
 if(D.beat==Surge&&range<28)r.held+=dt;
 for(int i=0;i<4;i++){auto& b=gifts::party[i];if(b.active&&b.hp>0&&size((i==gifts::local?me():b.at)-p.pos)<34)p.stood[i]+=dt;}
 if(r.held>=18&&(horde::killed>=r.targets+6||r.held>=32)){
  p.won=true;p.reward=0;r.stand=-1;
  gifts::earn(gifts::unitPost); // ten kills' worth, once, for all of them
  for(int i=0;i<4;i++){auto& b=gifts::party[i];if(!b.active)continue;if(b.hp>0)b.hp=mn(100,b.hp+35);}
  horde::health=mn(100,horde::health+35);r.belief=mn(1,r.belief+.2f);
  foley::send(foley::RubyHit,.51f,1.7f);
  if(D.age>=30)D.left=0;
 }
}
}
