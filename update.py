from pathlib import Path
def edit(f,*pairs):
 p=Path(f);s=p.read_text()
 for a,b in pairs:
  assert a in s,a
  s=s.replace(a,b)
 p.write_text(s)
edit('src/game.h',('bool isBlocked(float x,float z){','bool isBlocked(float x,float z){'),('float t=dt;\n  while(t>0){float f=mn(t,.0125f);if(f>.000001f)updateWalk(f);t-=f;}','updateWalk(dt);'),('places[i].x','landingSpot(i).x'),('places[i].z','landingSpot(i).z'),('if(k==13)chooseLocation(placeIndex);','''if(k=='N'){
   player.key=seed=seed==7321?42:seed==42?420:7321;
   makeWorld();uploadWorld();arrive(0);placeIndex=0;saveGame();return;
  }
  if(k==13)chooseLocation(placeIndex);'''),('label(x+677,y+534,"Orange marks your position.",15,sage);','''sprintf(hdr,"Seed %u     /     N   Next island",seed);label(x+677,y+534,hdr,15,sage);'''),('for(int i=-1;i<6;i++){','for(int order=0;order<7;order++){int i=order==6?-1:order;'),('int height','int height') if 'int height' in Path('src/game.h').read_text() else ('box(a-6,b-6,12,12','box(a-13,b-13,26,26,{.97f,.42f,.06f,.53f});box(a-5,b-5,10,10'))
edit('src/render.h',('tex[8]','tex[14]'),('glGenTextures(8','glGenTextures(14'),('i<8;i++)glUniform','i<14;i++)glUniform'),('"shadows","glyph"','"shadows","glyph","stoneMap","stoneN","sodMap","sodN","shingle","shingleN"'),('slot==2?GL_REPEAT','(slot==2||slot>=8)?GL_REPEAT'),(' grow();lastX=1e5;',''' grow();lastX=1e5;clearTrunks();
 for(int i=0;i<woods;i++){auto &a=grove[i];registerTrunk(a.x,a.z,.2f+.022f*a.s*a.w);}
 trunkBlocked=hitsTrunk;'''),('void uploadWorld(){','''void surfaceMaps(const char*dir){
 static unsigned char pixels[1024*1024*3];
 const char*names[]={"mossy_rock","aerial_grass_rock","rock_ground_02"};
 for(int i=0;i<6;i++){
  char file[2048];sprintf(file,"%s/%s_%s.rgb",dir,names[i/2],i%2?"nor_gl":"diff");
  auto f=fopen(file,"rb");if(!f||fread(pixels,1,sizeof pixels,f)!=sizeof pixels)fail("Surface map missing. Please keep Veyra.app intact.");
  fclose(f);texture(i+8,1024,1024,GL_RGB8,GL_RGB,GL_UNSIGNED_BYTE,pixels,true);
 }
}
void uploadWorld(){'''))
edit('src/mac.mm',('boot(fullPath);ready=true;startAudio();','''boot(fullPath);
 surfaceMaps([[[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"soil"]fileSystemRepresentation]);
 ready=true;startAudio();'''))
edit('mac.sh',('codesign --force','cp -R assets/soil "$app/Contents/Resources/"\ncodesign --force'))
edit('shaders/common.glsl',('uniform vec3 eye','uniform sampler2D stoneMap,stoneN,sodMap,sodN,shingle,shingleN;\nuniform vec3 eye'),('.000246+foggy*.00115+rain*.00049','.000131+foggy*.00077+rain*.0004'),('(.78+.18*clouds)','(.68+.25*clouds)'),('(.000','(.000'),('vec3(.32,.43,.57)','vec3(.27,.363,.501)'),('(.43+.68*exp','(.36+.64*exp'),('vec3(.53,.711,.86)','vec3(.475,.626,.795)'),('return mix(1.,.32,smoothstep(.37,.64,n+clouds*.36-.09));','return mix(1.,.245,smoothstep(.39,.648,n+clouds*.32-.109));'))
edit('shaders/land.frag',('base*=1.-.49*wetness;', '''// Blend real surface detail at several scales. Use world-space projections
 // to keep the texture from stretching over the walls of the fjord.
 vec2 warped=p+vec2(a.g,a.r)*3.1;
 vec2 turfUV=p*.116;
 vec3 turf=texture(sodMap,turfUV).rgb;
 vec3 broad=texture(sodMap,warped*.0043).rgb;
 vec3 grav=texture(shingle,p*.375).rgb;
 vec3 repeatStone=texture(stoneMap,cliff*.025).rgb;
 vec3 wall=texture(stoneMap,cliff*.00168+vec2(str,sp)*.035).rgb;
 float share=max(beach,path);
 vec3 sod=vec3(.51,.63,.31)+turf*vec3(1.16,1.23,2.1);
 sod*=vec3(.59,.69,.63)+broad*vec3(.9,.81,1.89);
 vec3 grime=mix(sod,vec3(.06)+grav*grav*4.7,share);
 vec3 stoneTone=vec3(.38)+(repeatStone-.38)*1.12+wall*1.65;
 stoneTone*=.65+sat(str+.51*(chip.r-.5));
 base*=mix(grime,stoneTone,rock);
 vec2 groundBump=mix(texture(sodN,turfUV).rg,texture(shingleN,p*.375).rg,share)-.5;
 vec2 rubble=texture(stoneN,cliff*.025).rg-.5;
 norm=normalize(norm+vec3(groundBump.x,0.,-groundBump.y)*1.44*(1.-rock)+vec3(rubble.x,rubble.y,-rubble.x)*rock*1.8);
 base*=1.-.49*wetness;'''),('vec3(.083','vec3(.083') if 'vec3(.083' in Path('shaders/land.frag').read_text() else ('+.058','+.048'))
edit('shaders/flora.frag',('n=normalize(cross(dFdx(world),dFdy(world)));','n=normalize(cross(dFdx(world),dFdy(world)));'),('if(dot(eye-world,n)<0.)n=-n;', '''if(dot(eye-world,n)<0.)n=-n;
    n=normalize(mix(n,normalize(N),.48));'''),('n=normalize(n+vec3(a.b-c.b,c.r-a.r,a.g-c.g)*.32);','''vec3 weights=pow(abs(n),vec3(4.));weights/=dot(weights,vec3(1.));
    vec3 d=world*.34;
    vec3 texel=texture(stoneMap,d.zy).rgb*weights.x+texture(stoneMap,d.xz).rgb*weights.y+texture(stoneMap,d.xy).rgb*weights.z;
    vec2 bx=texture(stoneN,d.zy).xy-.5,by=texture(stoneN,d.xz).xy-.5,bz=texture(stoneN,d.xy).xy-.5;
    vec3 bump=vec3(0,-bx.y,bx.x)*weights.x+vec3(by.x,0,-by.y)*weights.y+vec3(bz.x,-bz.y,0)*weights.z;
    n=normalize(n+vec3(a.b-c.b,c.r-a.r,a.g-c.g)*.25+bump*1.86);
    float gray=dot(texel,vec3(.26,.66,.08));
    vec3 pigment=mix(vec3(gray),texel,smoothstep(3.,9.,world.y-wetLevel(world.xz))*.83);
    col*=mix(vec3(.06),pigment*pigment*4.82+.064,.93);
    ao*=smoothstep(-.38,.52,y)*.55+.45;'''))
edit('src/plants.h',('for(int i=0;i<8;i++)for(int j=0;j<4;j++){','for(int i=0;i<12;i++)for(int j=0;j<7;j++){'),('i*TAU/8+.34f*(j%2),b=j*PI/4','(i%12)*TAU/12+.19f*(j%2),b=j*PI/7'),('x,y*.78f,z,x,y,z,0,0','x,.69f*y,z,x,y,z,0,0'),('l=.17f+.45f','l=.16f+.48f'),('mix(23,1.4f','mix(30,2.25f'),('float size=.036f+pow(r.next(),4.)*(.29f+1.35f*k);','float size=.024f+pow(r.next(),4.)*(.24f+1.06f*k);'))
edit('shaders/flora.vert',('p*=.84+.43*rnd(floor((pos.xz+pos.y)*9.)+a);','''float grainy=rnd(floor((pos.xz+pos.y)*6.)+a);
   p*=.88+.24*grainy;
   p.y+=p.x*.13*sin(a*13.)+.07*p.z;
   p.x+=.2*pos.y*sin(a);'''))
edit('shaders/sky.frag',('.564-clouds*.34,.688-clouds*.31','.604-clouds*.309,.716-clouds*.289'),('sky=mix(sky,cl,cover);','''cl*=.76+.24*light;
  sky=mix(sky,cl,cover);
  sky+=solar()*pow(s,46.)*.14*(1.-cover);
 '''),('.997,j','.993,j'),('float stars=','float stars='))
edit('shaders/water.frag',('vec2(.059,.14)','vec2(.098,.233)'),('float fres=.055+.945*pow(1.-sat(dot(-d,N)),4.);','float fres=.05+.91*pow(1.-sat(dot(-d,N)),4.);'),('vec3(.013,.081,.097)','vec3(.011,.061,.079)'),('vec3 c=mix(deep,env,sat(.16+fres));','''vec3 c=mix(deep,env,sat(.135+fres*(level>1.?.91:.64)));
 c*=.9+.18*smoothstep(.12,.83,texture(grain,q/123.+t*.001).r);'''),('g*=wt*mix(.97,.13,smoothstep(10.,620.,dist));','''g+=.09*(texture(grain,q/25.+vec2(.027,-.021)*t).gb-.5);
 g*=wt*mix(.99,.155,smoothstep(18.,790.,dist));'''),('float swash=.51','float swash=.54'),('float foam=(1.-smoothstep(.0,1.75*k,dep))*(edge*.66+.45)','float foam=(1.-smoothstep(.0,1.85*k,dep))*(edge*.71+.39)'),('gl_FragDepth=','c=mix(c,deep,.11*sat(dep));\n gl_FragDepth='))
edit('shaders/finish.frag',('c=max(vec3(0),c+(c-blur)*.145);','''float aa=smoothstep(.025,.215,length(blur-c));
 c=max(vec3(0),mix(c,blur,.43*aa));'''),('p.y-=time','p.y+=time'),('vec2(145.+n,6.)','vec2(190.+n,12.)'))
