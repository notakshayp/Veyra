#pragma once
// A soldier who has died. From the stance he was in he goes down by his own
// joints to where the ground is, less a forearm or a shin, and stays there.
namespace armed{namespace man{
// What something that falls comes down on, however far below it is.
static float under(float x,float z,float y){if(inRock(x,z))return hollows::stand(x,z,y).floor;float g=ground(x,z);if(solidTop){float t=solidTop(x,z);if(t>g&&t<y+.5f)g=t;}return g;}
static int parentOf(int b){
 if(b==Hip)return -1;if(b<=Head)return b-1;
 if(b>=ArmL&&b<LegL){int k=(b-ArmL)%(ArmR-ArmL),a=b-k;return k==0?int(Spine2):k<=Hand?b-1:(k-Finger)%3?b-1:a+Hand;}
 if(b>=LegL&&b<Pouch){int k=(b-LegL)%(LegR-LegL);return k==0?int(Hip):b-1;}
 return (b-Pouch)%2?b-1:int(Hip);}
struct Corpse{
 bool here=false;Actor body,part;float t=0;V3 at,way;float yaw=0,ground_=0;int cut=-1,cutEnd=0;Q from[Bones],to[Bones];V3 hip0;
 V3 partAt,partV;Q partQ;V3 partW;bool partRests=false;float side=1;V3 stump()const{return body.bone[parentOf(cut)].at(bind[cut]-bind[parentOf(cut)])+body.anchor;}
 void fall(const Actor* live,V3 where,float yaw_,V3 pushed,U seed){
  *this=Corpse();here=true;RNG r{seed|1u};r.next();at=where;yaw=yaw_;way=unit(V3{pushed.x+.001f,0,pushed.z});side=r.next()<.5f?-1.f:1.f;ground_=where.y;
  body.anchor=body.anchorWas={float(fl(at.x)),0,float(fl(at.z))};part.anchor=part.anchorWas=body.anchor;
  const Q up=yawQ(yaw);bool known=live&&live->placed;V3 shift=known?live->anchor-body.anchor:V3{};
  for(int b=0;b<Bones;b++)from[b]=known?live->bone[b].q:up;hip0=known?live->bone[Hip].p+shift:at-body.anchor+V3{0,.98f,0};
  // Thrown on his back along the blow, or folded forward over it.
  Q lay=arc({0,1,0},way)*up; // his head goes the way he was pushed
  V3 out=lay.turn({0,0,1});V3 ax=way;if(out.y<0&&r.next()<.6f)lay=spin(ax,PI)*lay; // mostly face up
  auto J=[&](int b,Q q){to[b]=to[parentOf(b)]*q;};
  to[Hip]=lay;auto any_=[&](float a,float b){return a+(b-a)*r.next();};
  for(int b=Waist;b<=Head;b++)J(b,spin({any_(-.3f,.3f),any_(-1,1),any_(-.6f,.6f)},b>=Neck1?any_(.15f,.40f):any_(.02f,.13f)));
  for(int s=0;s<2;s++){int a=s?ArmR:ArmL;float m=s?-1.f:1.f;
   J(a+Clav,Q());J(a+Up1,spin({0,0,1},m*any_(-1.15f,-.15f))*spin({0,1,0},m*any_(-.4f,.5f)));J(a+Up2,Q());J(a+Fore1,spin({0,1,0},-m*any_(.25f,1.35f)));J(a+Fore2,Q());J(a+Hand,spin({1,0,any_(-.5f,.5f)},any_(-.4f,.5f)));
   for(int k=0;k<15;k++)J(a+Finger+k,spin({0,0,1},-m*(k<3?.10f:.34f)));
   int l=s?LegR:LegL;float bent=any_(.05f,1.15f);J(l+Thigh1,spin({0,0,1},m*any_(.04f,.32f))*spin({1,0,0},-bent*.72f));J(l+Thigh2,Q());J(l+Calf1,spin({1,0,0},bent));J(l+Calf2,Q());J(l+Foot_,spin({1,0,0},any_(.25f,.6f)));J(l+Toe_,Q());}
  for(int b=Pouch;b<Bones;b++)J(b,Q());
  int pick=int(r.next()*3.999f);cut=pick==0?ArmL+Fore1:pick==1?ArmR+Fore1:pick==2?LegL+Calf1:LegR+Calf1;cutEnd=pick<2?cut+int(Finger)+15-int(Fore1):cut+int(Toe_)+1-int(Calf1);
  partV=way*any_(1.2f,2.6f)+V3{any_(-1.5f,1.5f),any_(2.4f,3.8f),any_(-1.5f,1.5f)};partW=V3{any_(-1,1),any_(-1,1),any_(-1,1)}*any_(5,10);
  tick(0);body.fresh_=part.fresh_=true;tick(0);partAt=body.bone[cut].p;partQ=Q();}
 void tick(float dt){
  if(!here)return;t+=dt;float turn=clamp(t/.78f),k=turn*turn*(2.2f-1.2f*turn),limp=ease_(0,.55f,t);
  Pose*b=body.bone;V3 flat=at-body.anchor+way*.34f;float drop=1-clamp(t/.70f)*clamp(t/.70f);
  for(int i=0;i<Bones;i++){int p=parentOf(i);float own=p<0||i<=Spine2?k:mx(k,limp*.8f);Q q=slerp(from[i],to[i],own);b[i]={p<0?V3{flat.x+(hip0.x-flat.x)*drop,0,flat.z+(hip0.z-flat.z)*drop}:b[p].at(bind[i]-bind[p]),q};}
  // Let down until something touches, and nothing goes through the ground.
  float low=9,standing=hip0.y;for(int i:{int(Hip),int(Spine2),int(Head),ArmL+Fore1,ArmR+Fore1,ArmL+Hand,ArmR+Hand,LegL+Calf1,LegR+Calf1,LegL+Foot_,LegR+Foot_}){float thick=i<=Spine2?.125f:i==Head?.10f:.045f;V3 w=b[i].p+body.anchor;low=mn(low,w.y-thick-under(w.x,w.z,ground_));}
  float lift=mx(-low,(standing)*drop-b[Hip].p.y);if(t<.02f)lift=standing-b[Hip].p.y;for(int i=0;i<Bones;i++)b[i].p.y+=lift;
  auto lay=[&](Actor& a,const Pose*pose,bool whole_){V3 j=whole_?b[parentOf(cut)].at(bind[cut]-bind[parentOf(cut)]):V3{};
   for(int i=0;i<Bones;i++){bool off=i>=cut&&i<cutEnd;bool show=whole_?!off:off;float s=(i>=ArmL+Hand&&i<ArmR)||(i>=ArmR+Hand&&i<LegL)?handSize:1;if(show)put(a.mats+i*12,pose[i].q,pose[i].p,bind[i],s);else put(a.mats+i*12,Q(),whole_?j:pose[cut].p,bind[i],.0005f);}
   a.placed=true;if(a.fresh_){memcpy(a.matsWas,a.mats,sizeof a.mats);a.anchorWas=a.anchor;a.fresh_=false;}};
  lay(body,b,true);
  if(t<.06f){partAt=b[cut].p;partQ=Q();}
  else if(!partRests){partV.y-=9.8f*dt;partAt=partAt+partV*dt;float w=size(partW);if(w>.01f)partQ=spin(partW,w*dt)*partQ;V3 g=partAt+part.anchor;float f=under(g.x,g.z,g.y)+.07f-part.anchor.y;if(partAt.y<f){partAt.y=f;if(partV.y<-1.f){partV={partV.x*.45f,-partV.y*.25f,partV.z*.45f};partW=partW*.4f;}else{partRests=true;}}}
  Pose loose_[Bones];for(int i=cut;i<cutEnd;i++)loose_[i]={partAt+partQ.turn(b[i].p-b[cut].p),partQ*b[i].q};
  if(partRests){float l=9;for(int i=cut;i<cutEnd;i++){V3 w=loose_[i].p+part.anchor;l=mn(l,w.y-.035f-under(w.x,w.z,w.y));}V3 tip=loose_[cut+(cut<LegL?Hand-Fore1:Foot_-Calf1)].p-partAt;float rise=tip.y/mx(.05f,size(tip));if(absf(rise)>.10f)partQ=spin(unit(cross(tip,{0,1,0})),clamp(-rise,-1,1)*mn(1,dt*7))*partQ;partAt.y-=l*mn(1,dt*12);}
  lay(part,loose_,false);}
};
static Corpse corpses[4];
// The same joints, holding on to a ladder for dear life.
struct Rider{
 bool here=false;Actor body;V3 at;
 void hang(V3 grip_,Q ladder,float yaw,int who,float t,bool far_side){
  Actor& a=body;V3 an{float(fl(grip_.x*.25f)*4),0,float(fl(grip_.z*.25f)*4)};if(!a.placed){a.placed=true;a.fresh_=true;}a.anchor=an;at=grip_;(void)yaw;
  Q to[Bones];auto J=[&](int b,Q q){to[b]=to[parentOf(b)]*q;};float w=who*1.7f,kick=sinf(t*2.3f+w),slow_=sinf(t*1.1f+w);
  to[Hip]=ladder*(far_side?Q():spin({0,1,0},PI))*spin({1,0,0},-.10f+.04f*slow_)*spin({0,0,1},.07f*sinf(t*1.6f+w));
  for(int b=Waist;b<=Head;b++)J(b,spin({1,.15f*slow_,0},b>=Neck1?(who%2?.10f:-.14f):-.03f));
  for(int s=0;s<2;s++){int A=s?ArmR:ArmL;float m=s?-1.f:1.f,high=s==who%2?.0f:.26f;
   J(A+Clav,spin({0,0,1},m*.22f));J(A+Up1,spin({1,0,0},-.52f)*spin({0,0,1},m*(2.12f-high)));J(A+Up2,Q());J(A+Fore1,spin({1,0,0},-.50f-high*1.3f));J(A+Fore2,Q());J(A+Hand,spin({1,0,0},-.15f));
   for(int k=0;k<15;k++)J(A+Finger+k,spin({0,0,1},-m*(k<3?.25f:.95f)));
   int l=s?LegR:LegL;bool step_=s!=who%2;float up_=step_?.95f:.16f+.13f*kick,bend=step_?1.30f:.42f+.16f*kick;
   J(l+Thigh1,spin({0,0,1},m*.06f)*spin({1,0,0},-up_));J(l+Thigh2,Q());J(l+Calf1,spin({1,0,0},bend));J(l+Calf2,Q());J(l+Foot_,spin({1,0,0},step_?-.10f:.45f));J(l+Toe_,Q());}
  for(int b=Pouch;b<Bones;b++)J(b,Q());
  Pose*b=a.bone;for(int i=0;i<Bones;i++){int p=parentOf(i);b[i]={p<0?V3{}:b[p].at(bind[i]-bind[p]),to[i]};}
  V3 palm=(b[ArmL+Finger+6].p+b[ArmR+Finger+6].p)*.5f,shift=grip_-an-palm;for(int i=0;i<Bones;i++){b[i].p=b[i].p+shift;put(a.mats+i*12,b[i].q,b[i].p,bind[i],(i>=ArmL+Hand&&i<ArmR)||(i>=ArmR+Hand&&i<LegL)?handSize:1);}
  if(a.fresh_){memcpy(a.matsWas,a.mats,sizeof a.mats);a.anchorWas=a.anchor;a.fresh_=false;}}
};
static Rider riders[4];
}}
