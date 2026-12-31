#pragma once
// The weather over the stone. The cloud itself is in sky.frag; here is what comes
// out of it. Every strike is worked out from the host's clock, so all four
// players see the same channel at the same moment. No gameplay dice are used.
struct Discharge{float age=99,light=0,power=0;unsigned seed=0;int slot=-1;bool leader=false;};
constexpr float stormSlot=6.4f;
static Discharge discharge(float t){
 Discharge d;int k=int(floorf(t/stormSlot));
 for(int j=k;j>=k-1;j--){
  if(j<0)break;unsigned s=hash1(unsigned(j)*7919u+311u);if(gifts::hashed(s)<.20f)continue; // some turns stay dark
  float at=stormSlot*(j+.05f+.72f*gifts::hashed(s+1)),age=t-at;if(age<-.16f||age>1.7f)continue;
  d.age=age;d.seed=s;d.slot=j;d.power=.55f+.45f*gifts::hashed(s+2);
  if(age<0){d.leader=true;d.light=.10f+.06f*(age+.16f)/.16f;return d;}
  // One hard return stroke, now and then a dimmer one down the same channel.
  float again=.15f+.13f*gifts::hashed(s+3),second=gifts::hashed(s+4)<.55f?.46f:0.f;
  d.light=expf(-age*(lowFlash?7.f:17.f))*(lowFlash?.42f:1.f);if(age>again)d.light=mx(d.light,second*expf(-(age-again)*13)*(lowFlash?.3f:1.f));
  d.light=mx(d.light,.13f*expf(-age*2.6f));d.light*=d.power;return d;
 }
 return d;
}
static float stormLight=0;static int thunderSlot=-1;
static void stormTick(float dt,float power){
 auto d=discharge(gifts::stormTime);stormLight=d.leader?0:d.light*power;(void)dt;
 if(power>.05f&&d.slot>=0&&!d.leader&&d.slot!=thunderSlot){
  thunderSlot=d.slot;float x=landing.x-player.x,z=landing.z-player.z,r=len(x,z),c=cosf(player.yaw),s=sinf(player.yaw);bool below=underground();
  // Light first. The sound walks.
  if(d.age<.4f)foley::send(r<420&&!below?foley::Clap:foley::Boom,(below?.16f:.62f)*d.power/(1+r*.0011f),r<420?1.f:.86f,5*(c*x+s*z)/mx(1,r),5*(s*x-c*z)/mx(1,r),foley::Ambience,2,mn(9,r/343),clamp(1.1f-r*.0006f,.10f,1));
 }
}
static void stormFx(std::vector<float>& fx,V3 cloud,V3 door,float power){
 using namespace gifts;Canvas c{fx,armed::eyeAt(),armed::toWorld({0,0,-1}),1100};
 auto d=discharge(stormTime);V3 foot=landing;
 if(d.light>.012f&&power>.02f){
  static Node n[132];unsigned s=d.seed;
  V3 top=cloud+V3{spread_(s+21)*90,-20,spread_(s+22)*90};
  // Rough at every scale, and still pinned where it leaves the cloud and lands.
  int k=jagged(n,player.quality==0?66:130,top,foot,64,7.5f,4.6f,s,d.light);
  int shown=k;if(d.leader)shown=2+int((k-2)*clamp((d.age+.16f)/.15f));
  if(d.leader)for(int i=0;i<k;i++)n[i].w*=.5f;
  strip(c,n,shown,10,0);
  if(!d.leader||shown>k/2)for(int j=0;j<(player.quality==0?6:11);j++){ // branches leave from points on the trunk, outward and down
   int i=4+int(hashed(s+j*37)*(k*.80f));if(i>=shown)continue;V3 from=n[i].p,out=unit(n[i].t*.9f+V3{spread_(s+j*5),-.25f*hashed(s+j*7),spread_(s+j*9)}*1.05f);float l=(60+190*hashed(s+j*17))*(1-.5f*i/k);
   fork(c,from,from+out*l,0,n[i].w*.58f,l*.10f,s+j*101,d.light*.48f,3);}
 }
 (void)door; // no lamp at the door: the storm itself comes down the open roof
}
