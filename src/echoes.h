#pragma once
// Included inside namespace place. What the two caves sound like. The game
// thread measures the space round the walker and how much rock stands between
// them and each fall. The audio thread turns those numbers into falling
// water, single drops, a draught in a narrow place and, very rarely,
// something a long way down.
enum Cave { Roar0=Fields, Roar1=Roar0+5, Drip=Roar1+5, Draught, Deep, CaveFields };
// Roar: loudness, side, front, how much rock is in the way, distance.
struct Hollow {
 Spatial fall[2],drop[4],air;unsigned x;
 float lo[2],lo2[2],mid[2],mid2[2],hi[2],g[10],drip,draught,deep;
 struct Plink{float t,f,rise,gain,k;int wait;} plink[4];
 float b1,b2,sway,swayTo,groan,groanT,groanLen,ph,ph2,rest;
 float u(){x^=x<<13;x^=x>>17;x^=x<<5;return (x>>8)*(1.f/16777216.f);}
 void render(float* wetL,float* wetR,float* feed,int n){ // adds to both ears and to the room
  if(!x){x=0x6d2b79f5u;rest=70;}float ease=mn(1,n/9000.f),to[10],step[10];
  for(int i=0;i<10;i++){to[i]=get(Roar0+i);step[i]=(to[i]-g[i])*ease/n;}
  for(int f=0;f<2;f++)fall[f].aim(to[5*f+1],to[5*f+2],1,n);
  drip=get(Drip);draught=mix(draught,get(Draught),ease);deep=get(Deep);
  // Drops let go when they are ready, never on a beat.
  for(auto&p:plink)if(p.t<=0&&p.wait--<=0){p.wait=int((8+90*u()*u())/mx(.05f,drip));if(drip>.02f&&u()<.8f){
    float far=1.5f+13*u()*u(),a=u()*TAU;p.t=1;p.f=620+2300*u()*u()+500*u();p.rise=.9f+1.6f*u();p.k=exp(-1.f/(48000*(.012f+.034f*u())));p.gain=drip*.30f/(1+far*.33f)*(.4f+.6f*u());drop[&p-plink].set=false;drop[&p-plink].aim(sin(a)*far,cos(a)*far,1,n);}}
  sway+=(swayTo-sway)*mn(1,n/60000.f);if(u()<n/90000.f)swayTo=u();
  if(rest>0)rest-=n/48000.f;else if(deep>.3f&&groanLen<=0){groanLen=4+5*u();groanT=0;ph=0;rest=95+190*u();}
  float centre=.030f+.034f*sway,q=.9930f;
  for(int i=0;i<n;i++){
   float L=0,R=0,send_=0;
   for(int f=0;f<2;f++){float* c=g+5*f;for(int k=0;k<5;k++)c[k]+=step[5*f+k];if(c[0]<.0004f)continue;
    float w=2*u()-1,rock=clamp(c[3]),d=c[4];
    lo[f]+=.017f*(w-lo[f]);lo2[f]+=.017f*(lo[f]-lo2[f]);          // the weight of it, felt through stone
    mid[f]+=.115f*(w-mid[f]);mid2[f]+=.022f*(mid[f]-mid2[f]);hi[f]+=.52f*(w-hi[f]);
    float top=(1-rock)*(1-rock)/(1+d*.030f),body=(1-.82f*rock)/(1+d*.007f);
    float s=c[0]*(lo2[f]*7.5f*(1-.38f*rock)+(mid[f]-mid2[f])*.95f*body+(w-hi[f])*.20f*top);
    fall[f].add(s,L,R);send_+=.30f*s*(1-rock);}
   for(int k=0;k<4;k++){auto&p=plink[k];if(p.t<.0008f)p.t=0;if(p.t>0){p.t*=p.k;p.f*=1+p.rise*.00005f;ph2=0;static float turn[4];turn[k]+=p.f/48000;if(turn[k]>1)turn[k]-=1;
     float s=p.gain*p.t*(1-p.t*p.t*p.t*.4f)*(float)sin(TAU*turn[k]);drop[k].add(s,L,R);send_+=1.5f*s;}else drop[k].add(0,L,R);}
   if(draught>.001f){float w=2*u()-1;b1+=centre*b2;float h=w*.06f-b1-(1-q)*22*b2;b2+=centre*h;float s=draught*b2*.8f;L+=s*(.75f+.25f*sway);R+=s*(1-.25f*sway);send_+=.4f*s;}
   if(groanLen>0){groanT+=1.f/48000;float e=groanT/groanLen;if(e>=1)groanLen=0;else{ph+=(31+9*sin(groanT*.7f)+4*sway)/48000;if(ph>1)ph-=1;float a=e*(1-e)*4;float s=deep*.050f*a*a*(float)(sin(TAU*ph)+.35f*sin(2*TAU*ph+.6f));L+=s;R+=s*.92f;}}
   wetL[i]+=L;wetR[i]+=R;feed[i]+=send_;
  }
 }
};
static Hollow hollow;
// Rock between two points, in metres.
static float rockBetween(float x0,float y0,float z0,float x1,float y1,float z1){
 float dx=x1-x0,dy=y1-y0,dz=z1-z0,l=__builtin_sqrtf(dx*dx+dy*dy+dz*dz),in=0;int n=int(l/1.3f)+1;if(n>90)n=90;
 for(int k=1;k<n;k++){float q=k/float(n),y=y0+dy*q;auto s=hollows::stand(x0+dx*q,z0+dz*q,y);if(s.wall||y<s.floor-.3f||y>s.roof)in+=l/n;}
 return in;
}
struct Room_{float size,narrow;int step;float ray[12],sum;};static Room_ room_{8,0,0,{},0};
static void listen(){
 auto&p=player;using namespace hollows;static float muffle[2]={0,0};static int turn;
 float light=hollows::daylight(p.x,eyeHeight,p.z),cave=1-sm(.02f,.42f,light),u,t;int i=hollows::at(p.x,p.z,u,t);bool under=i>=0&&standing(p.x,p.z).under;
 const Landing* h=landing;
 for(int f=0;f<2;f++){float dx=h[f].x-p.x,dy=h[f].y+2-eyeHeight,dz=h[f].z-p.z,d=__builtin_sqrtf(dx*dx+dy*dy+dz*dz);
  if(d<260&&(turn%2==f)){float r=rockBetween(p.x,eyeHeight,p.z,h[f].x,h[f].y+3,h[f].z),direct=1-float(exp(-r*.30f));
   // Some of it always finds its way round through whatever is open.
   muffle[f]+=(direct*(1-.35f*mn(1,light*2))-muffle[f])*.35f;}
  float loud=.48f*h[f].power*(.55f+.45f*h[f].flow)*sm(260,120,d)/(1+d*.085f+d*d*.0011f);
  put(Roar0+5*f,d<260?loud*(1-.42f*muffle[f]):0);put(Roar0+5*f+1,dx*cos(p.yaw)+dz*sin(p.yaw));put(Roar0+5*f+2,dx*sin(p.yaw)-dz*cos(p.yaw));put(Roar0+5*f+3,muffle[f]);put(Roar0+5*f+4,mn(d,400));}
 turn++;
 if(!under&&cave<.05f){put(Drip,i==0?.10f*sm(.7f,.3f,light):0);put(Draught,0);put(Deep,0);room_.size=8;return;}
 // How far the walls are, one direction a frame.
 int k=room_.step=(room_.step+1)%12;float a=k*TAU/12,rise=k%3==0?.75f:k%3==1?0:-.05f,d=.4f;
 for(;d<34;d+=.45f){float y=eyeHeight+rise*d;auto s=stand(p.x+d*cos(a),p.z+d*sin(a),y);if(s.wall||y<s.floor||y>s.roof)break;}
 room_.ray[k]=d;float m=0,least=40;for(float r:room_.ray)m+=r/12;for(int q=0;q<6;q++)least=mn(least,room_.ray[q]+room_.ray[q+6]);room_.size=mix(room_.size,m,.06f);room_.narrow=mix(room_.narrow,sm(5,2.2f,least),.06f);
 float s=room_.size,open=sm(2,11,s),dead=i==1?sm(12,8,len(u-11,t-122)):0; // one room gives nothing back
 put(Wet,mix(get(Wet),(.20f+.40f*open)*(1-.86f*dead),cave));put(Decay,mix(get(Decay),mix(.75f+.23f*s,.24f,dead),cave));
 put(Dull,mix(get(Dull),mix(.46f,.21f,open)*(1-.5f*dead),cave));put(Pre,mix(get(Pre),clamp(s/343*1.3f,.005f,.09f),cave));
 for(int e=0;e<echoes;e++)put(Echo0+4*e+1,get(Echo0+4*e+1)*(1-cave));
 put(Drip,cave*(i==0?1.f:.42f)*(1-dead));put(Draught,cave*room_.narrow*(.12f+.5f*p.wind)*sm(.0002f,.02f,light)*.55f);put(Deep,sm(.03f,.002f,light)*(1-.6f*dead));
}
