#pragma once
// A steady player: turns to whoever is closest, fires, reloads when it is quiet, backs off when it is not.
static void steady(int i,float quick,bool moves=false){
 using namespace armed;float best=1e9f;int who=-1,close_=0;float ax=0,az=0;for(int q=0;q<horde::most;q++){auto&z=horde::zed[q];if(z.s<horde::Chase||z.s>horde::Swipe)continue;if(z.away<5){close_++;ax-=(z.p.x-player.x)/mx(.5f,z.away);az-=(z.p.z-player.z)/mx(.5f,z.away);}if(z.age>.3f&&z.away<48){float d=z.away+2.5f*absf(man::round_(atan2(z.p.x-player.x,player.z-z.p.z)-player.yaw));if(d<best)best=d,who=q;}}
 if(moves){memset(keys,0,sizeof keys);if(close_>1){float c=cos(player.yaw),s=sin(player.yaw),f=s*ax-c*az,r=c*ax+s*az;keys['W']=f>.4f;keys['S']=f<-.4f;keys['D']=r>.4f;keys['A']=r<-.4f;keys[16]=close_>4;}}
 if(who<0){wantFire=wantAim=false;if(rounds[now]<guns[now].mag&&best>1e8f)reload();return;}auto&z=horde::zed[who];V3 t=(who%3?z.b[horde::Chest].p+V3{0,.14f,0}:z.b[horde::Head].p+V3{0,.05f,0})-eyeAt();float y=atan2(t.x,-t.z),e=atan2(t.y,len(t.x,t.z)),dy=man::round_(y-player.yaw),k=1-exp(-quick/60.f);player.yaw+=dy*k;player.pitch=clamp(player.pitch+(e-player.pitch)*k,-1.4f,1.4f);wantAim=z.away>7;
 float s=1,d;Strike w=trace(eyeAt(),unit(t),z.away+1);d=w.far;(void)s;if(absf(dy)<.06f&&d>z.away-1.2f&&(i%23)<14)trigger(true);else wantFire=false;}
