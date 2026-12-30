from pathlib import Path
def edit(f,*pairs):
 p=Path(f);s=p.read_text()
 for a,b in pairs:
  assert a in s,a
  s=s.replace(a,b)
 p.write_text(s)
edit('shaders/land.frag',('float coast=y-wetLevel(p);','''float coast=y-wetLevel(p);
 float flat=smoothstep(.916,.994,norm.y);'''),('color=vec4(lit,1);','''// Wet porous ground absorbs light before a reflective film collects.
 if(pass<.5&&wetness>.012&&dist<245.&&coast>-.15){
   vec3 V=normalize(world-eye);
   float hollows=sat(.51+(.49-b.r)*1.42+(.49-c.g)*.72+(.5-grav.g)*.25);
   float reservoir=flat*sat(.58+.43*share)*(1.-snow);
   float pool=reservoir*smoothstep(.54,.71,hollows+.35*wetness-.2)*smoothstep(.31,.88,wetness);
   vec2 ripple=rainRings(p,dist);
   float film=sat(wetness*(.065+share*.29+rock*.22)+pool);
   vec3 filmN=normalize(mix(norm,vec3(0,1,0),pool*.967)+vec3(ripple.x,0,ripple.y)*.17);
   vec3 R=reflect(V,filmN);
   float grazing=pow(1.-sat(dot(-V,filmN)),4.);
   float fresnel=.053+.81*grazing;
   float opening=smoothstep(-.08,.17,R.y);
   vec3 reflected=mix(horizon(R)*.79,ambient()*1.21,sat(R.y*1.55));
   float highlight=pow(sat(dot(R,sun)),mix(36.,420.,pool));
   reflected*=mix(.23,1.,opening)*(1.-.56*f.g);
   reflected+=solar()*vis*highlight*3.4;
   float footprint=(1.-smoothstep(120.,245.,dist))*film;
   lit=mix(lit,reflected,footprint*(fresnel+.12*pool));
   lit+=ambient()*length(ripple)*(.19+.37*pool)*footprint;
 }
 color=vec4(lit,1);'''))
edit('shaders/water.frag',('vec3 N=normalize(vec3(g.x,1.,g.y));','''vec2 rings=rainRings(q,dist);
 g+=.21*rings;
 vec3 N=normalize(vec3(g.x,1.,g.y));'''),('c=mix(c,deep,.11*sat(dep));','''c=mix(c,deep,.11*sat(dep));
 c+=ambient()*.26*length(rings);'''),('sin(p.x*.8+p.y*.41+t*1.5)*.074+sin(p.y*1.62-p.x*.32+t*2.15)*.038','sin(p.x*.8+p.y*.41+t*1.5+3.8*textureLod(grain,p/230.,0.).r)*.071+sin(p.y*1.62-p.x*.32+t*2.15+3.4*textureLod(grain,p/82.,0.).g)*.038'),('float z=(level-eye.y)/r.y;if(z<.075||z>9800.)discard;','''float z=(level-eye.y)/r.y;if(z<.075||z>9800.)discard;
 if(level>1.&&distance(eye.xz+r.xz*z,lake)>895.)discard;'''))
edit('src/render.h',('static U land,','static U precipitation,land,'),('land=program(land_vert','precipitation=program(rain_vert,rain_frag);land=program(land_vert'),('keys[\'Z\']?.244f:.568f','keys[\'Z\']?.244f:p.grade==5?.684f:.568f'),
 ('void objects(int pass){','''static U visibleCount[4],casters[4];
static float lastYaw=10000,lastPitch=10000;
static Instance selected[82000];
// Bucket visible instances on CPU on pose changes. Keep shadow casters
// behind the camera and take the union of real and reflected frusta.
void cullPlants(bool refresh){
 auto &p=player;
 if(!refresh&&absf(p.yaw-lastYaw)<.11f&&absf(p.pitch-lastPitch)<.11f)return;
 lastYaw=p.yaw;lastPitch=p.pitch;
 float a=cos(p.yaw),b=sin(p.yaw),e=cos(p.pitch),f=sin(p.pitch);
 float hf=.685f*width/height;
 for(int i=0;i<4;i++){
  auto&v=flora[i];int useN=0;
  for(int j=0;j<v.size;j++){
   auto &o=v.set[j];float x=o.x-p.x,z=o.z-p.z;
   float F=b*x-a*z,S=absf(a*x+b*z);
   float slack=7.6f+o.s*2.9f+.31f*(absf(x)+absf(z)+absf(o.y-eyeHeight));
   float depth=F*e+f*(o.y-eyeHeight);
   // Keep all potential close casters in the solar shadow pass.
   if((i==1||i==3)&&x*x+z*z<95*95){selected[useN++]=o;continue;}
   if(i!=0&&F+slack>=0)depth=mx(depth,F*e-f*(o.y+eyeHeight-2*mirrorHeight));
   if(depth+slack<0||S>mx(0,depth)*hf+slack)continue;
   selected[useN++]=o;
  }
  visibleCount[i]=useN;
  glBindBuffer(GL_ARRAY_BUFFER,v.ibo);glBufferData(GL_ARRAY_BUFFER,useN*sizeof(Instance),selected,GL_DYNAMIC_DRAW);
 }
}
void objects(int pass){'''),('if(pass!=2){glDisable(GL_DEPTH_TEST);quad(sky);glEnable(GL_DEPTH_TEST);}',''),
 ('glDrawArraysInstanced(GL_TRIANGLES,0,v.count,v.size);','''glDrawArraysInstanced(GL_TRIANGLES,0,v.count,visibleCount[i]);'''),
 ('}\nvoid drawUI();',''' if(pass!=2){glDepthFunc(GL_LEQUAL);quad(sky);glDepthFunc(GL_LESS);}
}
void drawUI();'''),
 ('if(len(p.x-lastX,p.z-lastZ)>3.8f){','''mirrorHeight=waterY=basin(p.x,p.z)<2.96f?LH:0;
 bool moved=len(p.x-lastX,p.z-lastZ)>3.8f;
 if(moved){'''),('  for(auto&v:flora){glBindBuffer(GL_ARRAY_BUFFER,v.ibo);glBufferData(GL_ARRAY_BUFFER,v.size*32,v.set,GL_DYNAMIC_DRAW);}\n }',' }\n cullPlants(moved);'),
 (' mirrorHeight=waterY=basin(p.x,p.z)<2.96f?LH:0;\n glBindFramebuffer',' glBindFramebuffer'),
 ('glDisable(GL_DEPTH_TEST);glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,height);quad(post);','''if(p.rain>.013f){
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);use(precipitation);glBindVertexArray(quadVA);
  glDrawArraysInstanced(GL_TRIANGLES,0,6,p.quality==0?4900:13900);
  glDepthMask(GL_TRUE);glDisable(GL_BLEND);
 }
 glDisable(GL_DEPTH_TEST);glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,height);quad(post);'''))
edit('src/game.h',('a.grade<5','a.grade<7'),('p.grade=(p.grade+5+d)%5','p.grade=(p.grade+7+d)%7'),('"Silver","Vivid"','"Silver","Vivid","Field camera","Cinema"'))
p=Path('src/game.h');s=p.read_text();s=s[:s.index('#if __has_include')]+'''#include "sound.h"
'''+s[s.index('static bool quitGame'):];s=s[:s.index('bool isBlocked')]+s[s.index('void boot'):];p.write_text(s)
edit('src/mac.mm',('#include "fieldaudio.h"','#include "fieldaudio.h"\n#include "boots.h"'),('fieldMix((short*)b->mAudioData,1024);','fieldMix((short*)b->mAudioData,1024);bootsMix((short*)b->mAudioData,1024);'),('record([NSString stringWithFormat:@"Recordings active %u / 7"','''loadBoots([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"field"]fileSystemRepresentation]);
 record([NSString stringWithFormat:@"Recordings active %u / 15"'''),
 ('if(frameNo==33){player=State();arrive(0);player.fixed=1;}','''if(frameNo==33){player=State();arrive(0);player.fixed=1;player.grade=5;}
 if(frameNo==36)player.grade=6;
 if(frameNo==39){player=State();arrive(3);player.pitch=-.38f;player.preset=1;player.cloud=.07;}
 if(frameNo==42){player.preset=3;player.cloud=.928;player.rain=1;player.wet=1;player.mist=.28;}
 if(frameNo==45){arrive(1);player.pitch=-.45;}
 if(frameNo==48){arrive(2);player.pitch=-.34;}
 if(frameNo==51){player=State();arrive(0);player.fixed=1;}'''),('moment=frameNo-50','moment=frameNo-70'),('frameNo<=32','frameNo<=50'),('"mapui","dawn"','"mapui","dawn","lens","cinema","dry","wet","wetBeach","wetLake"'))
edit('mac.sh',('cp -R assets/field','cp assets/Surfaces.txt "$app/Contents/Resources/"\ncp -R assets/field'))
