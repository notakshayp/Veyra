// Bakes moving gas for the game: a small three dimensional fluid solver, and a
// camera that looks through what it made. Nothing here ships but the pictures.
// usage: build/fluid SCENE OUT.rgb  (8 by 8 frames of 256, red: light given off,
// green: how much it hides, blue: heat for fire, daylight reaching it for smoke)
#include <dispatch/dispatch.h>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
#include <functional>
typedef std::vector<float> F;static int X,Y,Z;static inline int I(int x,int y,int z){return x+X*(y+Y*z);}
static void par(int n,const std::function<void(int)>& f){dispatch_apply(n,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t i){f(int(i));});}
static float cl(float a,float b,float c){return a<b?b:a>c?c:a;}static float sm(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static unsigned H(unsigned x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}static float hh(int x,int y,int z,int s){return (H(x*73856093u^y*19349663u^z*83492791u^s*2654435761u)&0xffffff)/16777216.f*2-1;}
static float vn(float x,float y,float z,int s){int a=floorf(x),b=floorf(y),c=floorf(z);x-=a;y-=b;z-=c;auto e=[](float t){return t*t*t*(t*(6*t-15)+10);};float u=e(x),v=e(y),w=e(z);auto L=[](float p,float q,float t){return p+(q-p)*t;};
 return L(L(L(hh(a,b,c,s),hh(a+1,b,c,s),u),L(hh(a,b+1,c,s),hh(a+1,b+1,c,s),u),v),L(L(hh(a,b,c+1,s),hh(a+1,b,c+1,s),u),L(hh(a,b+1,c+1,s),hh(a+1,b+1,c+1,s),u),v),w);}
static float fbm(float x,float y,float z,int s,int o=4){float a=.5f,r=0;for(int i=0;i<o;i++){r+=a*vn(x,y,z,s+i*7);x*=2.03f;y*=2.03f;z*=2.03f;a*=.55f;}return r;}
static float at(const F& f,float x,float y,float z){x=cl(x,.5f,X-1.51f);y=cl(y,.5f,Y-1.51f);z=cl(z,.5f,Z-1.51f);int a=int(x),b=int(y),c=int(z);x-=a;y-=b;z-=c;const float* p=&f[I(a,b,c)];int r=X,q=X*Y;
 return (1-z)*((1-y)*((1-x)*p[0]+x*p[1])+y*((1-x)*p[r]+x*p[r+1]))+z*((1-y)*((1-x)*p[q]+x*p[q+1])+y*((1-x)*p[q+r]+x*p[q+r+1]));}
struct Sim{
 F u,v,w,T,S,p,d,a,b,c,t1,t2,cx,cy,cz,cm;float dt=1;bool floor_=false;float buoy=.05f,cool=.02f,curl=.30f,drag=0,sootFrom=.0f,sootDie=.0f,weigh=0;F div;
 void init(int x,int y,int z){X=x;Y=y;Z=z;size_t n=size_t(X)*Y*Z;for(F* f:{&u,&v,&w,&T,&S,&p,&d,&a,&b,&c,&t1,&t2,&cx,&cy,&cz,&cm,&div})f->assign(n,0.f);}
 void carry(const F& f,F& o,bool sharp){ // forward, back, and correct what was lost, never beyond its neighbours
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){int i=I(x,y,z);o[i]=at(f,x-dt*u[i],y-dt*v[i],z-dt*w[i]);}});if(!sharp)return;
  t2=o;par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){int i=I(x,y,z);float px=x-dt*u[i],py=y-dt*v[i],pz=z-dt*w[i];float back=at(t2,x+dt*u[i],y+dt*v[i],z+dt*w[i]);float r=t2[i]+.5f*(f[i]-back);
   int A=cl(int(px),0,X-2),B=cl(int(py),0,Y-2),C=cl(int(pz),0,Z-2);float lo=1e9f,hi=-1e9f;for(int k=0;k<8;k++){float q=f[I(A+(k&1),B+(k>>1&1),C+(k>>2))];lo=std::min(lo,q);hi=std::max(hi,q);}o[i]=cl(r,lo,hi);}});
 }
 void step(){
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){int i=I(x,y,z);v[i]+=dt*(buoy*T[i]-weigh*S[i]);float k=1-drag*dt;u[i]*=k;v[i]*=k;w[i]*=k;}});
  if(curl>0){par(Z-2,[&](int q){int z=q+1;for(int y=1;y<Y-1;y++)for(int x=1;x<X-1;x++){int i=I(x,y,z);cx[i]=.5f*((w[i+X]-w[i-X])-(v[i+X*Y]-v[i-X*Y]));cy[i]=.5f*((u[i+X*Y]-u[i-X*Y])-(w[i+1]-w[i-1]));cz[i]=.5f*((v[i+1]-v[i-1])-(u[i+X]-u[i-X]));cm[i]=sqrtf(cx[i]*cx[i]+cy[i]*cy[i]+cz[i]*cz[i]);}});
   par(Z-4,[&](int q){int z=q+2;for(int y=2;y<Y-2;y++)for(int x=2;x<X-2;x++){int i=I(x,y,z);float gx=cm[i+1]-cm[i-1],gy=cm[i+X]-cm[i-X],gz=cm[i+X*Y]-cm[i-X*Y],l=sqrtf(gx*gx+gy*gy+gz*gz)+1e-5f;gx/=l;gy/=l;gz/=l;float k=curl*dt*cl(T[i]*1.4f+S[i],.15f,1);u[i]+=k*(gy*cz[i]-gz*cy[i]);v[i]+=k*(gz*cx[i]-gx*cz[i]);w[i]+=k*(gx*cy[i]-gy*cx[i]);}});}
  // Pressure, by over-relaxed sweeps in two colours.
  par(Z-2,[&](int q){int z=q+1;for(int y=1;y<Y-1;y++)for(int x=1;x<X-1;x++){int i=I(x,y,z);d[i]=.5f*(u[i+1]-u[i-1]+v[i+X]-v[i-X]+w[i+X*Y]-w[i-X*Y])-div[i];}});
  for(int it=0;it<34;it++)for(int col=0;col<2;col++)par(Z-2,[&](int q){int z=q+1;for(int y=1;y<Y-1;y++)for(int x=1+((y+z+col)&1);x<X-1;x+=2){int i=I(x,y,z);float dn=floor_&&y==1?p[i]:p[i-X];float g=(p[i+1]+p[i-1]+p[i+X]+dn+p[i+X*Y]+p[i-X*Y]-d[i])/6;p[i]+=1.72f*(g-p[i]);}});
  par(Z-2,[&](int q){int z=q+1;for(int y=1;y<Y-1;y++)for(int x=1;x<X-1;x++){int i=I(x,y,z);u[i]-=.5f*(p[i+1]-p[i-1]);v[i]-=.5f*(p[i+X]-p[i-X]);w[i]-=.5f*(p[i+X*Y]-p[i-X*Y]);if(floor_&&y<2)v[i]=std::max(0.f,v[i]);}});
  carry(u,a,true);carry(v,b,true);carry(w,c,true);carry(T,t1,true);std::swap(T,t1);carry(S,t1,true);std::swap(S,t1);std::swap(u,a);std::swap(v,b);std::swap(w,c);
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){int i=I(x,y,z);float t=T[i];float lost=dt*cool*(.25f+1.9f*t*t*t)*(t>0);t=std::max(0.f,t-lost);S[i]=std::max(0.f,S[i]+sootFrom*lost*(t<.75f)-dt*sootDie*S[i]);T[i]=t;}});
 }
};
int main(int n,char** v){
 if(n<3)return 2;std::string s=v[1];Sim q;const int frames=64,side=256;std::vector<unsigned char> out(size_t(side*8)*side*8*3,0);
 int per=3,warm=0;bool fire=true;float view=0;std::function<void(int)> feed=[](int){};float emit=1,hide=1;int seed=n>3?atoi(v[3]):7;
 if(s=="lick"){ // a tongue of flame standing on burning cloth
  q.init(112,176,112);q.buoy=.21f;q.cool=.038f;q.curl=.34f;q.sootFrom=.20f;q.sootDie=.03f;q.floor_=true;q.dt=1;warm=110;per=2;view=132;emit=.115f;hide=.030f;
  feed=[&](int f){par(Z,[&](int z){for(int y=2;y<9;y++)for(int x=0;x<X;x++){float dx=x-56,dz=z-56,r=sqrtf(dx*dx+dz*dz);float g=fbm(x*.085f,y*.1f-f*.05f,z*.085f+f*.035f,seed)*1.4f+.52f;float k=(1-sm(12,25,r))*cl(g,0,1);if(k<=0)continue;int i=I(x,y,z);q.T[i]=std::max(q.T[i],k);q.u[i]+=.10f*vn(x*.1f,f*.07f,z*.1f,seed+90)*k;q.w[i]+=.10f*vn(x*.1f,f*.07f+9,z*.1f,seed+91)*k;}});};}
 else if(s=="billow"){ // pressurised fuel catching as it rolls over itself, then only soot
  q.init(144,144,144);q.buoy=.016f;q.cool=.0074f;q.curl=.60f;q.drag=.010f;q.sootFrom=1.15f;q.sootDie=.007f;per=1;view=104;emit=.10f;hide=.060f;
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){float dx=x-72,dy=y-72,dz=z-72,r=sqrtf(dx*dx+dy*dy+dz*dz);float k=1-sm(15,22,r+13*fbm(x*.075f,y*.075f,z*.075f,seed));int i=I(x,y,z);q.T[i]=k*(.92f+.16f*vn(x*.15f,y*.15f,z*.15f,seed+3));q.S[i]=.10f*k;float a=2.7f*(1-sm(20,44,r));auto cu=[&](int m,float X_,float Y_,float Z_){return fbm(X_*.055f,Y_*.055f,Z_*.055f,seed+m*31,4);};const float e=1;
    float ux=(cu(2,x,y+e,z)-cu(2,x,y-e,z))-(cu(1,x,y,z+e)-cu(1,x,y,z-e)),uy=(cu(0,x,y,z+e)-cu(0,x,y,z-e))-(cu(2,x+e,y,z)-cu(2,x-e,y,z)),uz=(cu(1,x+e,y,z)-cu(1,x-e,y,z))-(cu(0,x,y+e,z)-cu(0,x,y-e,z));q.u[i]=a*11*ux;q.v[i]=a*11*uy;q.w[i]=a*11*uz;}});
  feed=[&](int f){float k=.034f*expf(-f/20.f);par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){int i=I(x,y,z);q.div[i]=k*q.T[i];}});};}
 else if(s=="burst"){ // earth thrown up: jets first, then a hanging, falling veil
  q.init(152,152,152);q.buoy=0;q.cool=0;q.curl=.40f;q.drag=.026f;q.floor_=true;q.weigh=.006f;q.sootDie=.011f;per=2;view=112;fire=false;hide=.105f;
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){float dx=x-76,dy=y-3,dz=z-76,r=sqrtf(dx*dx+dy*dy+dz*dz)+.01f;if(r>34||dy<0)continue;float az=atan2f(dz,dx),el=dy/r;float spike=fbm(cosf(az)*2.6f+9,el*3.4f,sinf(az)*2.6f,seed,3)*1.9f+.5f;spike=cl(spike,0,1.5f);float k=(1-sm(10,24+9*spike,r));int i=I(x,y,z);q.S[i]=k*(.5f+.9f*spike);float sp=(4.4f*(.22f+spike)*(.40f+.9f*el))*k;q.u[i]=sp*dx/r*.72f;q.v[i]=sp*(dy/r*1.2f+.18f);q.w[i]=sp*dz/r*.72f;}});
  feed=[&](int f){if(f<5)par(Z,[&](int z){for(int y=2;y<9;y++)for(int x=0;x<X;x++){float dx=x-76,dz=z-76,r=sqrtf(dx*dx+dz*dz);float g=cl(fbm(x*.12f,y*.1f,z*.12f,seed+5)*2+.4f,0,1);float k=(1-sm(7,17,r))*g;int i=I(x,y,z);q.S[i]+=.35f*k;q.v[i]+=1.0f*k;}});};}
 else if(s=="smoke"){ // a soft puff that opens and thins
  q.init(128,128,128);q.buoy=.03f;q.cool=.012f;q.curl=.40f;q.drag=.016f;q.sootDie=.022f;per=2;view=104;fire=false;hide=.050f;
  par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){float dx=x-64,dy=y-56,dz=z-64,r=sqrtf(dx*dx+dy*dy+dz*dz);float k=1-sm(8,19,r+12*fbm(x*.08f,y*.08f,z*.08f,seed));int i=I(x,y,z);q.S[i]=k*1.3f;q.T[i]=k*.5f;float a=1.3f*(1-sm(14,40,r));auto cu=[&](int m,float X_,float Y_,float Z_){return fbm(X_*.06f,Y_*.06f,Z_*.06f,seed+m*31,4);};
    q.u[i]=a*9*((cu(2,x,y+1,z)-cu(2,x,y-1,z))-(cu(1,x,y,z+1)-cu(1,x,y,z-1)));q.v[i]=a*9*((cu(0,x,y,z+1)-cu(0,x,y,z-1))-(cu(2,x+1,y,z)-cu(2,x-1,y,z)));q.w[i]=a*9*((cu(1,x+1,y,z)-cu(1,x-1,y,z))-(cu(0,x,y+1,z)-cu(0,x,y-1,z)));}});}
 else return 2;
 std::vector<std::vector<float>> pic;int extra=s=="lick"?14:0;
 for(int f=0;f<warm;f++){feed(f);q.step();}
 for(int f=0;f<frames+extra;f++){
  if(f||warm)for(int k=0;k<per;k++){feed(warm+f*per+k);q.step();}
  // Light from above and to the left, taken through the smoke itself.
  F lit;if(!fire){lit.assign(q.S.size(),1.f);par(Z,[&](int z){for(int y=0;y<Y;y++)for(int x=0;x<X;x++){if(q.S[I(x,y,z)]<.003f)continue;float o=0;for(int k=1;k<22;k++)o+=at(q.S,x-k*1.5f,y+k*2.1f,z-k*1.1f);lit[I(x,y,z)]=expf(-o*hide*2.1f);}});}
  std::vector<float> im(side*side*3,0.f);float sc=view/side;
  par(side,[&](int j){for(int i=0;i<side;i++){float wx=X*.5f+(i+.5f-side*.5f)*sc,wy=(s=="lick"||s=="burst")?(side-j-.5f)*sc+1:Y*.5f+(side*.5f-j-.5f)*sc;if(wx<1||wy<1||wx>X-2||wy>Y-2)continue;
   float through=1,E=0,H_=0,L=0,al=0;for(float z=1;z<Z-2;z+=1){float t=at(q.T,wx,wy,z),so=at(q.S,wx,wy,z);if(fire){float g=t>.12f?powf((t-.12f)/.88f,2.1f):0;float ab=1-expf(-(so*hide+g*.018f));E+=through*g*emit;H_+=through*g*emit*t;through*=1-ab;}else{float ab=1-expf(-so*hide);L+=through*ab*at(lit,wx,wy,z);al+=through*ab;through*=1-ab;}if(through<.01f)break;}
   float* o=&im[(j*side+i)*3];if(fire){o[0]=1-expf(-E*2.2f);o[1]=1-through;o[2]=E>1e-5f?H_/E:0;}else{o[0]=0;o[1]=1-through;o[2]=al>1e-4f?L/al:0;}
   float edge=std::min({i,side-1-i,j,(s=="lick"||s=="burst")?99:side-1-j})/10.f;edge=cl(edge,0,1);o[0]*=edge;o[1]*=edge;}});
  pic.push_back(im);
 }
 if(extra)for(int f=0;f<extra;f++){float k=(f+1)/float(extra+1);auto& A=pic[f];auto& B=pic[frames+f];for(size_t i=0;i<A.size();i++)A[i]=A[i]*k+B[i]*(1-k);} // the end runs into the beginning
 for(int f=0;f<frames;f++)for(int j=0;j<side;j++)for(int i=0;i<side;i++)for(int k=0;k<3;k++)out[(size_t(f/8*side+j)*side*8+f%8*side+i)*3+k]=(unsigned char)(cl(pic[f][(j*side+i)*3+k],0,1)*255+.5f);
 FILE* o=fopen(v[2],"wb");fwrite(out.data(),1,out.size(),o);fclose(o);fprintf(stderr,"%s done\n",s.c_str());return 0;
}
