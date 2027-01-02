#pragma once
// Decides when the small things in life.vert are about. Mostly they are not:
// each has its own weather and hour, and now and then everything holds still.
namespace life {
U prog;static U va;
static void start(){prog=program(life_vert,life_frag);glGenVertexArrays(1,&va);}
// Slow, uneven spells. Below zero nothing stirs.
static float spell(float period,float phase){return sin(elapsed/period+phase)+.6f*sin(elapsed/(period*.37f)+phase*2.3f);}
static float batsOut;
static void draw(){
 auto&p=player;if(surf::view[3]>.5f)return;if(!prog)start();float s=.7846f*(float)sin((p.hour-6)*PI/12),light=hollows::daylight(p.x,eyeHeight,p.z),dry=sm(.12f,.02f,p.rain);
 glEnable(GL_BLEND);glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);use(prog);glBindVertexArray(va);U k=glGetUniformLocation(prog,"kind"),at=glGetUniformLocation(prog,"lifeAt");
#ifdef FIELD_TEST
 // LIFE=5 shows one kind whatever the weather, LIFE=-5 paints it red.
 static int only=getenv("LIFE")?atoi(getenv("LIFE")):0;glUniform1f(glGetUniformLocation(prog,"mark"),only<0?2:only?1:0);
#endif
 auto some=[&](int kind,int n){
#ifdef FIELD_TEST
  if(only&&kind!=(only<0?-only:only))return;
  if(only&&n<9)n=kind==6?70:kind==7?19:n;
  if(only){static int told;if(told++<3)printf("life %d: %d of them, wind %.2f cloud %.2f sun %.2f daylight %.2f basin %.2f eye %.0f\n",kind,n,p.wind,p.cloud,s,light,basin(p.x,p.z),eyeHeight);}
#endif
  if(n>0){glUniform1i(k,kind);glDrawArraysInstanced(GL_TRIANGLES,0,kind==4||kind==5||kind==8?12:6,n);}};
 float still=sm(-1.0f,-.5f,spell(97,1.3f)); // one spell in five or so is dead calm
 bool woods=forest(p.x,p.z)>.35f&&light>.8f&&relief(p.x,p.z)<240;
 some(0,int((light<.6f?520:260)*sm(.02f,.12f,s)*dry*(.4f+.6f*still)*(p.quality?1:.5f)));
 if(light>.9f&&eyeHeight<150&&p.wind<.62f)some(1,int(630*sm(.03f,.12f,s)*sm(.72f,.5f,s)*dry*still*unease::ease(p.x,p.z)));
 if(woods)some(2,int(22*sm(-.05f,.1f,s)*still*(.3f+p.wind)*sm(.2f,1.1f,spell(41,.4f))*unease::ease(p.x,p.z)));
 if(woods)some(3,int(170*sm(.18f,.6f,p.wet)*sm(.30f,.08f,p.rain)));
 if(light>.9f&&p.wind<.5f&&eyeHeight<175)some(5,int(9.99f*sm(.28f,.42f,s)*dry*sm(.75f,.45f,p.cloud)*unease::ease(p.x,p.z)));
 if(light>.9f&&p.wind>.08f)some(6,int(70*sm(.10f,.35f,forest(p.x+20,p.z)+forest(p.x-20,p.z+9))*sm(.05f,.2f,s)*dry*sm(-.2f,.9f,spell(63,.9f))));
 if(light>.9f&&p.wind<.6f&&basin(p.x,p.z)<3.1f)some(7,int((7+12*sm(.35f,.10f,s))*sm(-.08f,.02f,s)*dry*still));
 // Three loose formations on stable water cells. At most 96 triangles,
 // in one instanced draw, with no simulation or additional assets.
 float birds=sm(-.08f,.14f,s)*dry*sm(.89f,.60f,p.wind)*sm(110,65,eyeHeight);
 if(light>.85f&&birds>.01f){
  glUniform4f(at,0,0,0,birds);some(8,24);
 }
 // Dusk, and not every dusk: a few leave the mouths of the caves.
 float dusk=sm(.13f,.02f,s)*sm(-.16f,-.06f,s)*(p.hour>12?1:.35f)*dry;batsOut+=((dusk>.2f&&spell(53,2.1f)>.1f?1.f:0.f)-batsOut)*mn(1,opticalDT*.4f);
#ifdef FIELD_TEST
 static bool force=getenv("BATS");if(force)batsOut=1;
#endif

 if(batsOut*dusk>.02f)for(int i=0;i<2;i++){auto&h=hollows::site[i];if(len(p.x-h.x,p.z-h.z)>230)continue;glUniform4f(at,h.x+hollows::mir[i]*(i?.5f:9),h.base+(i?6:5.5f),h.z-(i?6:2),batsOut*dusk);some(4,i?13:9);}
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
}
