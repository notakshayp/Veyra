// Do bodies share the same space? Real skeletons, real ground, a full charge.
// A torso, a head, two arms and two legs each, tested limb against limb.
using namespace raid;int bad=0;
auto apart=[](V3 a,V3 b,V3 c,V3 d){ // shortest distance between two bones
 V3 u=b-a,v=d-c,w=a-c;float A=dot(u,u)+1e-6f,B=dot(u,v),C=dot(v,v)+1e-6f,D=dot(u,w),E=dot(v,w),q=A*C-B*B,s=q>1e-6f?clamp((B*E-C*D)/q):0,t=clamp((B*s+E)/C);s=clamp((B*t-D)/A);return size(w+u*s-v*t);};
auto deep=[&](const Zed& a,const Zed& b,bool limbs){float most_=0;
 auto torso=[](const Zed& z,V3&p,V3&q,float&r){p=z.b[horde::Hips].p;q=z.b[horde::Neck].p;r=.125f*z.tall*z.sh.shoulders+.5f*mx(0,z.sh.fat[0]);};
 V3 p,q,u,v;float r,s;torso(a,p,q,r);torso(b,u,v,s);most_=r+s-apart(p,q,u,v);if(!limbs)return most_;
 for(int k=0;k<2;k++){const Zed&x=k?b:a,&y=k?a:b;V3 e,f;float g;torso(y,e,f,g);for(int l:{(int)horde::LUp,(int)horde::RUp})for(int i=l;i<=l+1;i++)most_=mx(most_,.04f+g-apart(x.b[i].p,x.b[i+1].p,e,f));}
 return most_;};
for(int scene=0;scene<3;scene++){
 base(1);quick=true;raid::begin(7021);quick=false;raid::hush();phase=Crossing;horde::clear();for(auto&d:dens)d.n=0;armed::take(0);director=Director();director.soldiers=4;director.start(Calm,900);
 V3 c=atCamp({4,0,3});player.x=c.x;player.z=c.z;resetMotion();horde::dice.v=armed::dice.v=hash1(991+scene);
 int made=0;for(int i=0;i<20000&&made<(scene==1?240:140);i++){float a=i*2.39996f,r=20+22*sqrtf(i/900.f);if(scene==2){a=campYaw+PI*.5f+.30f*sinf(i*1.7f);r=16+i*.03f;}if(r>(scene==2?120:75))break;V3 p{c.x+r*cosf(a),0,c.z+r*sinf(a)};if(!free_(p.x,p.z)||inRock(p.x,p.z))continue;bool clear_=true;for(auto&z:zed)if(lives(z)&&len(z.p.x-p.x,z.p.z-p.z)<1.4f)clear_=false;if(!clear_)continue;if(spawn(p.x,p.z))made++;}
 double torsos=0,arms=0,bodies=0,step_=0,slide=0;float worst=0;int samples=0;std::vector<float> cost;std::vector<V3> was(horde::most);float arrive=0;double close_=0;
 for(int f=0;f<60*16;f++){gifts::self().hp=horde::health=100;director.grab=0;hunting=0;
  if(scene==1){float t=f/60.f;player.x=c.x+6*sinf(t*.7f);player.z=c.z+4*sinf(t*.43f);feet=ground(player.x,player.z);}
  for(int i=0;i<horde::most;i++){was[i]=zed[i].p;if(lives(zed[i])){auto&z=zed[i];z.mind.mood=horde::Hunt;z.mind.since=mn(z.mind.since,1);z.mind.heard=me();think(z,1/60.f);}}
  auto t0=CACurrentMediaTime();horde::tick(1/60.f);cost.push_back((CACurrentMediaTime()-t0)*1000);
  for(int i=0;i<horde::most;i++)if(lives(zed[i])&&f>60)slide=mx(slide,size(V3{zed[i].p.x-was[i].x,0,zed[i].p.z-was[i].z}));
  if(f%6||f<90)continue;samples++;int near_n=0;
  for(int i=0;i<horde::most;i++){auto&a=zed[i];if(!lives(a)||a.crawl>0)continue;bodies++;near_n+=a.away<4;bool t=false,l=false;for(int j=0;j<horde::most;j++){auto&b=zed[j];if(i==j||!lives(b)||b.crawl>0||size(a.p-b.p)>2.4f)continue;float d=deep(a,b,false);worst=mx(worst,d);t|=d>.03f;l|=deep(a,b,true)>.03f;}torsos+=t;arms+=l;}
  close_+=near_n;}
 std::sort(cost.begin(),cost.end());
 printf("%-22s %3d bodies: torso inside torso %4.1f%%, any limb inside a body %4.1f%%, deepest %.0f mm, %.1f within 4 m, fastest step %.0f mm, CPU %.2f/%.2f ms\n",scene==0?"ring onto one player":scene==1?"moving target":"one column",made,100*torsos/bodies,100*arms/bodies,worst*1000,close_/samples,slide*1000,cost[cost.size()/2],cost[cost.size()*95/100]);
 if(made<60||100*torsos/bodies>3||100*arms/bodies>15)bad++;
}
printf("press: %d failed\n",bad);return bad!=0;
