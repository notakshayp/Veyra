// Fixed input replay in the mission. No extra actors, invulnerability, or shooting.
{
 const bool stealth=getenv("SILENT_ROUTE")!=nullptr;
 const int routeId=atoi(getenv("RUN_ROUTE"));
 const int seconds=getenv("RUN_SECONDS")?atoi(getenv("RUN_SECONDS")):60;
 rules::wanted.hard=rules::now.hard=rules::Nightmare;
 rules::wanted.size=rules::now.size=rules::Huge;
 player.quality=2;closeMenu();showMap=0;photo=false;
 quick=true;begin(4613+routeId);quick=false;hush();
 armed::dice.v=4387+routeId;horde::dice.v=7473+routeId;
 const V3 origin=me();int first=-1,count=0;float worst=100,last=100,nearest=999;
 float course=atan2f(pad.x-origin.x,origin.z-pad.z)+.16f*routeId;
 for(int frame=1;frame<=seconds*60&&raid::phase!=raid::Dead&&!menu;frame++){
  keys['W']=true;keys[16]=!stealth;keys['C']=stealth;player.yaw=course;
  ::tick(1.f/60);
  float hp=gifts::self().hp;
  if(hp<last){if(first<0)first=frame;count++;}
  worst=mn(worst,hp);last=hp;
  for(auto&z:zed)if(lives(z)&&z.mind.mood==horde::Hunt)nearest=mn(nearest,z.away);
  if(frame%300==0||raid::phase==raid::Dead)printf("t %.2f travelled %.1f velocity %.2f reserve %.2f hunting %d nearest %.2f hp %.1f\n",frame/60.f,size(me()-origin),len(vx,vz),lungs,hunting,nearest,hp);
 }
 printf("path %d first_damage %.2f hits %d floor %.1f displacement %.1f nearest %.2f\n",routeId,first/60.f,count,worst,size(me()-origin),nearest);
 keys['W']=keys[16]=keys['C']=false;leave();return 0;
}
