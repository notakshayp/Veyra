#pragma once
// A handful of things that are only slightly wrong. No creature, no story and
// nothing that proves anything. All of it hangs from one switch, and none of
// the rest of the game depends on any of it.
namespace unease {
static bool on=true;static float danger=0;
struct Spot{float x,z;bool ok;};static Spot hush{0,0,false};
static float trail[24][2];static int marks;
// A stand of trees off the way to Juniper Wood where nothing sings, and a path
// that sets out toward it, thins, and is gone before it arrives.
static void choose(){
 hush.ok=false;marks=0;if(!on)return;float best=0;
 for(float z=560+heart.z;z<1160+heart.z;z+=20)for(float x=-1360+heart.x;x<-700+heart.x;x+=20){float d=len(x-heart.x+1050,z-heart.z-805);if(d<120||d>330||relief(x,z)<waterAt(x,z)+8)continue;float k=0;for(int q=0;q<8;q++)k+=forest(x+38*cos(q*PI/4),z+38*sin(q*PI/4));k-=slopeAt(x,z)*2+.004f*absf(d-210);if(k>best){best=k;hush={x,z,true};}}
 if(!hush.ok)return;
 // It starts in the open, a couple of minutes off, along the easiest ground.
 float fx=0,fz=0,least=1e9f;for(float a=0;a<TAU;a+=.05f){float cost=0;bool ok=true;for(int k=2;k<=26&&ok;k++){float r=k*5.f,x=hush.x+r*cos(a),z=hush.z+r*sin(a);ok=ground(x,z)>waterAt(x,z)+.6f;for(auto&h:hollows::site)ok=ok&&len(x-h.x,z-h.z)>90;float s=slopeAt(x,z);cost+=s*s*3+(k>18?.5f*forest(x,z):0);}
  float x=hush.x+130*cos(a),z=hush.z+130*sin(a);cost+=.004f*mn(400,trailDistance(x,z));if(ok&&cost<least){least=cost;fx=x;fz=z;}}
 if(least>1e8f)return;for(int k=0;k<24;k++){float q=k/23.f*.80f,w=5*sin(q*7)*sm(0,.2f,q);float dx=hush.x-fx,dz=hush.z-fz,l=len(dx,dz);trail[k][0]=fx+dx*q-dz/l*w;trail[k][1]=fz+dz*q+dx/l*w;}marks=24;
}
// Distance to that path, growing as the path gives out.
inline float faded(float x,float z){
 if(!marks)return 99;float best=99;for(int k=0;k+1<marks;k++){float ax=trail[k][0],az=trail[k][1],dx=trail[k+1][0]-ax,dz=trail[k+1][1]-az,s=clamp(((x-ax)*dx+(z-az)*dz)/(dx*dx+dz*dz));best=mn(best,len(x-ax-s*dx,z-az-s*dz)+.1f+4.2f*sm(.22f,1,(k+s)/(marks-1)));}
 return best;
}
// 1 everywhere, sinking toward 0 among those trees. Birds, leaves, midges and
// the wind in the boughs all go by it.
inline float ease(float x,float z){return (1-danger)*(hush.ok?mix(.06f,1.f,sm(24,72,len(x-hush.x,z-hush.z))):1);}
}
