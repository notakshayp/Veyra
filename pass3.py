from pathlib import Path
def edit(f,*pairs):
 p=Path(f);s=p.read_text()
 for a,b in pairs:
  assert a in s,a
  s=s.replace(a,b)
 p.write_text(s)
edit('src/mac.mm',('#include "game.h"','#include "game.h"\n#include "fieldaudio.h"\n#include <algorithm>'),('sound((short*)b->mAudioData,1024);','sound((short*)b->mAudioData,1024);fieldMix((short*)b->mAudioData,1024);'),('ready=true;startAudio();','''loadField([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"field"]fileSystemRepresentation]);
 record([NSString stringWithFormat:@"Recordings active %u / 7",soundscape::fieldMask]);
 ready=true;startAudio();'''),
('if(frameNo==30){showMap=0;arrive(0);player=State();arrive(0);player.fixed=1;}','''if(frameNo==30){showMap=0;player=State();arrive(0);player.fixed=1;player.hour=6.84;player.yaw=1.25;player.pitch=-.05;player.cloud=.17;}
 if(frameNo==33){player=State();arrive(0);player.fixed=1;}'''),
('if(frameNo==50){start=now;keys[\'W\']=true;}\n if(frameNo>50)worst=mx(worst,dt);','''static float durations[1000];int moment=frameNo-50;
 static float x0,z0;
 if(moment>=0){
  int area=moment/420,step=moment%420;
  if(step==0){keys['W']=false;keys[16]=false;arrive(area==0?0:area==1?3:area==2?1:2);if(area==2){player.preset=3;player.cloud=.9;player.rain=.96;}else if(area==3){player.preset=1;player.rain=0;player.cloud=.18;}}
  if(step==20){start=now;keys['W']=true;keys[16]=true;worst=0;x0=player.x;z0=player.z;}
  if(step>20){worst=mx(worst,dt);durations[step-21]=dt;}
  if(step==419){
   std::sort(durations,durations+399);
   record([NSString stringWithFormat:@"Scene %d 399 frames at %dx%d, %.2f fps, median %.2fms p95 %.2fms p99 %.2fms worst %.2fms displacement %.2f m, GL %d",area,rw,rh,399/(now-start),durations[199]*1000,durations[379]*1000,durations[395]*1000,worst*1000,len(player.x-x0,player.z-z0),glGetError()]);
   if(area==3){ready=false;[NSApp terminate:nil];return;}
  }
 }'''),('if(frameNo<=29','if(frameNo<=32'),('"rain","mapui"','"rain","mapui","dawn"'))
p=Path('src/mac.mm');s=p.read_text();s=s[:s.index(' if(frameNo==230)')]+s[s.index('#endif\n [self.openGLContext flushBuffer]'):];p.write_text(s)
edit('mac.sh',('cp -R assets/soil','cp -R assets/field "$app/Contents/Resources/"\ncp -R assets/soil'))
edit('shaders/land.frag',('vec3 norm=normalize(N);','''vec3 norm=normalize(N);
 vec2 dh=vec2(clamp(dist*.002,2.5,5.),0);
 vec3 detailNormal=normalize(vec3(h0(p-dh)-h0(p+dh),2.*dh.x,h0(p-dh.yx)-h0(p+dh.yx)));
 norm=normalize(mix(norm,detailNormal,.74*smoothstep(84.,530.,dist)));'''),
 ('vec4 strata=texture(grain,cliff*vec2(.015,.06));','''vec2 buckle=texture(grain,cliff/715.).rg;
 cliff+=buckle*21.+texture(grain,cliff/81.).gr*3.1;
 vec4 strata=texture(grain,cliff*vec2(.009,.017));'''),
('(.079,.101,.022)','(.069,.088,.034)'),('(.41,.378,.108)','(.329,.308,.113)'),
('vec3(.51,.63,.31)','vec3(.57,.59,.47)'),('vec3(.59,.69,.63)','vec3(.58,.66,.73)'),
('float snow=smoothstep(412.,580.','float snow=smoothstep(391.,554.'),
('vec3(.83,.899,.94)*(.76+sp*.32)','vec3(.83,.899,.94)*(.69+sp*.39)'),
('vec2 warped=p+vec2(a.g,a.r)*3.1;','vec2 warped=p+vec2(a.g,a.r)*3.1+texture(grain,p*.0008).gr*21.;'),
('vec3 stoneTone=vec3(.38)+(repeatStone-.38)*1.12+wall*1.65;', '''vec3 stoneTone=vec3(.32)+(repeatStone-.39)*1.11+vec3(dot(wall,vec3(.31,.58,.11)))*1.37;
 stoneTone*=.63+.67*smoothstep(.23,.67,texture(grain,cliff/252.).g);
 stoneTone*=vec3(.85,.9,.991);'''))
edit('shaders/sky.frag',('float n=vapor(p),cover=smoothstep(.604-clouds*.309,.716-clouds*.289,n)','float n=vapor(p),cover=smoothstep(.642-clouds*.291,.748-clouds*.24,n)'),('cl*=.76+.24*light;', '''float thickness=smoothstep(.47,.78,n-clouds*.024);
  cl*=.92+.32*light-.37*thickness;
  cl+=solar()*(.34+pow(s,5.))*.55*(1.-smoothstep(.31,.95,cover));'''),
('vec3(.058,.211,.435)','vec3(.046,.189,.365)'))
edit('shaders/common.glsl',('return mix(1.,.245,smoothstep(.39,.648,n+clouds*.32-.109));','return mix(1.,.19,smoothstep(.43,.65,n+clouds*.32-.099));'),
 ('vec3(.27,.363,.501)','vec3(.247,.323,.448)'),('vec3(1.,.923,.78)','vec3(1.,.916,.797)'),('vec3(.475,.626,.795)','vec3(.443,.598,.804)'))
edit('shaders/water.frag',('vec3 p=eye+r*z;','''if(z<95.){
   float strength=(level>1.?.26:1.)*(.37+.36*wind)*smoothr(95.,31.,z);
   for(int i=0;i<3;i++){
    float offset=strength*swell(eye.xz+r.xz*z,time*(.55+wind*.89));
    z=mix(z,(level+offset-eye.y)/r.y,.69);
   }
  }
 vec3 p=eye+r*z;'''),('float h=swell(q,t),dep=level-ground(q);','float h=swell(q,t),dep=p.y-ground(q);'),
 ('float chop=h*wt*(1.-smoothstep(100.,600.,dist));','float chop=h*wt*(1.-smoothstep(100.,600.,dist))*.43;'),
 ('vec3 c=mix(deep,env,sat(.135+fres*(level>1.?.91:.64)));','''vec3 c=mix(deep,env,sat(.135+fres*(level>1.?.93:.62)));
 vec3 submerged=texture(shingle,(q+.07*g)*.375).rgb;
 vec3 floorColor=mix(vec3(.069,.092,.094),submerged*submerged*vec3(.4,.52,.55),.66);
 c=mix(c,floorColor*(ambient()+solar()*.44),smoothr(.67,.0,dep)*.86);'''),
 ('foam*=smoothstep(.11,.59','foam*=smoothstep(.202,.659'),('float edge=1.-smoothstep(.0,.36','float edge=1.-smoothstep(.0,.24'))
edit('shaders/flora.frag',('vec3(.41,.378,.106)','vec3(.37,.333,.13)'),('vec3(.062,.099,.018)','vec3(.077,.109,.029)'),('vec3(.016,.037,.021)','vec3(.016,.037,.025)'),('vec3(.137,.178,.066)','vec3(.124,.164,.094)'))
edit('src/plants.h',('for(int i=0;i<139;i++)','for(int i=0;i<116;i++)'),('i/138','i/115'),('j<2;j++','j<2;j++'),('if(d<1260+p.quality*340)flora[d<72+30*p.quality?1:2].add(v);','if(d<1260+p.quality*340)flora[d<49+22*p.quality?1:2].add(v);'))
