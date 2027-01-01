#pragma once
// What is said on the radio. Each line has a name; a recording with that name
// takes precedence over bundled radio takes (see rakt/README.md, "Your own voices").
namespace raid{
struct Line{const char*id;char who;const char*text;}; // who: R Rao, D Dispatch, F Finch, X Stone, L unknown transmission
enum Say{Lab1,Lab2,Lab3,Lab4,Lab5,Lab6,Lab7,Way1,NoGun,Go1,Go2,Seen,Blind,Shot1,Tall,Caller1,Hurt1,Crawl1,Blood1,Hold1,Hold2,Hold3,Hold4,Hold5,Hold6,Out1,Out2,Out3,Out4,Dead1,Reactions,
 Ask1=Reactions+60,Ans1,Ask2,Ask3,Ans3,Ask3b,Ask4,Ask5,Ask6,Ans6,Ask6b,Ans6b,Ask7,Ans7,Ask7b,Ans7b,Ask8,Ans8,Ask9,Ask9b,Lost,linesN=Lost+12};
static_assert(linesN<=128,"speech bank capacity");
static const Line lines[linesN]={
 {"lab1",'Y',"Rao? I just woke up, outside the lab. The bunker's sealed itself behind me."},
 {"lab2",'R',"Four? Thank God. We lost all of you at once. Who else got out?"},
 {"lab3",'Y',"Nobody. We were too late. It's out. The whole island is infected."},
 {"lab4",'D',"That's bad, mate. That's really bad."},
 {"lab5",'Y',"We need an extraction. Now."},
 {"lab6",'R',"I'm sending a helicopter. It can't land near you, so look for red smoke. That's your pickup point."},
 {"lab7",'R',"Get to that smoke, Four. Don't stop for anyone."},
 {"way1",'Y',"I see the smoke. That's a long way."},
 {"nogun",'D',"Four. The guns. You are not walking in there with your hands empty."},
 {"go1",'D',"See the red light? That's all the map you get. Everything we fly over that island comes back blank."},
 {"go2",'D',"Walk. Don't run unless you mean it. They hear running."},
 {"seen",'D',"Stop. Look at its eyes. Nobody's behind them. It can't see you, Four."},
 {"blind",'D',"They can't see you. Don't make a sound."},
 {"shot1",'D',"Ah, hell. They heard that."},
 {"tall",'D',"Some of them were the first team. I knew their names. Don't look for long."},
 {"caller1",'D',"That one's screaming for the others. They come to it. Don't let it finish."},
 {"hurt1",'D',"Four! Hey, hey. Breathe. I'm here."},
 {"crawl1",'D',"Legs don't stop them. I should have said."},
 {"blood1",'D',"I can see your trail from here. The whole ground's gone dark behind you."},
 {"hold1",'Y',"I'm at the smoke. Where are you?"},
 {"hold2",'F',"On my way. Just under three minutes. Stay there and stay alive."},
 {"hold3",'R',"They can hear you from all over. Keep your back covered."},
 {"hold4",'F',"One minute out. I can see your smoke."},
 {"hold5",'F',"I'm right over you! Stay on the smoke!"},
 {"hold6",'Y',"Get back to the smoke! Go, go!"},
 {"out1",'Y',"We're here! Get us out, now!"},
 {"out2",'F',"Got you. All aboard. We're leaving."},
 {"out3",'R',"Nobody else ever came back from there. Nobody."},
 {"out4",'Y',"Just take us home."},
 {"dead1",'R',"Find me a Five."},
 {"m4",'R',"Short bursts. Let the barrel settle."},
 {"pistol",'F',"The little one? Okay, I owe you ten."},
 {"ak",'F',"I felt that in my teeth!"},
 {"pump",'R',"Let them close. Count the pump."},
 {"smg",'R',"Watch the climb. Two fingers on the grip."},
 {"m4b",'F',"Oi, that's mine! Bring her back, yeah?"},
 {"pistolb",'R',"The pistol buys you a little quiet."},
 {"akb",'R',"That stock has a name cut in it. Leave it be."},
 {"pumpb",'F',"Seven shells. I checked them twice."},
 {"smgb",'F',"Keep that one tucked in close."},
 {"wood",'F',"Wait, wait, wait. I've lost you in the trees."},
 {"woodb",'R',"Listen between the branches."},
 {"woodc",'F',"Try not to step on the dry stuff."},
 {"ridge",'R',"Stay off the skyline."},
 {"ridgeb",'F',"I can see you from here. Just a speck."},
 {"ridgec",'R',"There's a cut in the ridge. Use it."},
 {"surf",'F',"Tide's turning. Mind the pull."},
 {"surfb",'R',"They come up through the wash."},
 {"surfc",'F',"Watch the water behind you."},
 {"wait",'R',"Hear that? The little ones stopped singing."},
 {"waitb",'F',"I just turned my engine off. Listen."},
 {"waitc",'R',"Get your back against something."},
 {"clear",'F',"Four? Just tap the stock. Please."},
 {"clearb",'R',"Take a breath. Just one."},
 {"clearc",'F',"Oh, God. I had my eyes shut for most of that."},
 {"fine",'R',"Three clean hits. Easy now."},
 {"fineb",'F',"Oh! You absolute lunatic!"},
 {"finec",'R',"Steady. Just like that."},
 {"still",'F',"Is your end quiet too?"},
 {"stillb",'R',"My watch stopped. Keep moving."},
 {"stillc",'F',"I can hear my own pulse through the headset."},
 {"low",'F',"Move, Four! Move!"},
 {"lowb",'R',"Back up. Give yourself room."},
 {"lowc",'R',"Breathe out slowly. Now again."},
 {"alarm",'R',"Find the loud one first."},
 {"alarmb",'F',"Something just answered it."},
 {"alarmc",'R',"That cry carries across the valley."},
 {"rain",'F',"That's rain on my end. You getting it?"},
 {"rainb",'R',"Those tracks won't last."},
 {"rainc",'F',"Can't see the shore anymore."},
 {"campout",'R',"I know those canvas bags."},
 {"campoutb",'F',"One of the mugs is mine."},
 {"campoutc",'R',"They set a place for every one of us."},
 {"hull",'F',"That's the bow of the Petrel."},
 {"hullb",'R',"Her captain radioed me from the ridge."},
 {"hullc",'F',"How'd a boat get all the way up there?"},
 {"ring",'R',"They piled those stones by hand."},
 {"ringb",'F',"We counted twelve from the air."},
 {"ringc",'R',"The circle was open when we left."},
 {"dark",'F',"Sun's gone behind the hill."},
 {"darkb",'R',"The lamp draws them. Use it in bursts."},
 {"darkc",'R',"Check the ground before you step."},
 {"deep",'X',"Say your name."},
 {"deepb",'X',"We kept your place."},
 {"deepc",'X',"I know the way back."},
 {"hold",'X',"You can put it down now."},
 {"holdb",'X',"There's room in here."},
 {"holdc",'X',"You were always the last one."},
 {"end",'F',"I'm bringing the boat in."},
 {"endb",'R',"Good work, Four. I'm sorry."},
 // Y is Four. The one who asks.
 {"ask1",'Y',"Rao? I'm ashore. What is this place?"},
 {"ans1",'R',"It isn't on the chart. It wasn't there in spring."},
 {"ask2",'Y',"There's a red light over the falls. Across the water."},
 {"ask3",'Y',"It's too quiet. Where are the birds?"},
 {"ans3",'R',"They left first. Then the radios went. Then us."},
 {"ask3b",'Y',"Us?"},
 {"ask4",'Y',"There's someone standing out there. He isn't moving."},
 {"ask5",'Y',"Rao. That was a person."},
 {"ask6",'Y',"I saw something. Marks, hanging in the air. Everything stopped."},
 {"ans6",'R',"Then it's noticed you."},
 {"ask6b",'Y',"What has?"},
 {"ans6b",'R',"The first team wrote about it. Take what it offers. Don't thank it."},
 {"ask7",'Y',"What did you find here?"},
 {"ans7",'R',"A stone. We thought it was a stone."},
 {"ask7b",'Y',"And?"},
 {"ans7b",'R',"We cut a piece off it."},
 {"ask8",'Y',"Is anyone coming back for me?"},
 {"ans8",'R',"Finch will be at the shore. I made her promise."},
 {"ask9",'Y',"There's a cave beside the water. The light goes in through the roof."},
 {"ask9b",'Y',"And if I don't come out?"},
 {"lost01",'L',"Is anybody still on this channel?"},
 {"lost02",'L',"I can hear my own voice coming back."},
 {"lost03",'L',"There's water in the hallway."},
 {"lost04",'L',"We lost the last light an hour ago."},
 {"lost05",'L',"He knew my name."},
 {"lost06",'L',"I counted six beds. Seven people."},
 {"lost07",'L',"Something's been knocking from inside the walls."},
 {"lost08",'L',"We buried him yesterday."},
 {"lost09",'L',"That's my sister breathing."},
 {"lost10",'L',"Please. Just say something."},
 {"lost11",'L',"I can't feel the rain anymore."},
 {"lost12",'L',"I'm still here."}};
// ---- The story, told by asking ----------------------------------------------------
// One short exchange at a time, each waiting for its moment and for quiet. A
// fight cuts it off, and it picks up at the line that was lost.
struct Exchange{int line[5];};
static const Exchange tale[]={{{Way1,Go2,-1}},{{Ask4,Seen,-1}},{{Ask5,Tall,-1}},
 {{Ask3,Ans3,Ask3b,-1}},{{Ask6,Ans6,Ask6b,Ans6b,-1}},{{Ask7,Ans7,Ask7b,Ans7b,-1}},{{Ask8,Ans8,-1}},{{Ask1,Ans1,-1}}};
constexpr int tales=sizeof tale/sizeof tale[0];
static bool voiced(int k); // nobody but the soldier is ever only read: an exchange waits until its answers are recorded
struct Telling{unsigned due=0,told=0;int now=-1,at=0;float calm=0,rest=0;bool spoken=false;};
static Telling telling;
// One voice at a time, in order, with a breath between.
static int queue_[16],queued=0,saying=-1;static float left_=0,gap=0;static bool said[linesN];static float (*lengthOf)(int)=nullptr;
static void say(int id,bool once=true){if(id<0||id>=linesN||(once&&said[id])||queued>=16)return;said[id]=true;queue_[queued++]=id;}
// A reaction belongs to the event that caused it. Never hold a remark
// behind a conversation, or cycle to a second reading of the same topic.
static float radioRest=0;
static bool remark(int id){
 if(saying>=0||queued||gap>0||radioRest>0||id<0||id>=linesN||said[id])return false;
 if(lengthOf&&lengthOf(id)<=0)return false;
 say(id);radioRest=24;return true;
}
// Independent of all mission randomness. Remember eight broadcasts across
// retries in this process. Never restart the pool in a long crossing.
static RNG airDice{72391};
static unsigned recentAir[8]={},airHead=0;
static float quietAir=0;
static void resetAir(unsigned key){
 airDice.v=hash1(key+airDice.v);quietAir=0;
}
static void intercept(float dt,bool clear,bool raining,bool wounded,bool aftermath){
#ifdef VEYRA_BLOOD
 if(!clear||saying>=0||queued||radioRest>0||gap>0||telling.now>=0||!lengthOf){quietAir=0;return;}
 quietAir+=dt;
 if(quietAir<3.8f)return;
 quietAir=0;
 unsigned available=0,recent=0;
 for(unsigned bit:recentAir)recent|=bit;
 for(int i=0;i<12;i++)if(!said[Lost+i]&&lengthOf(Lost+i)>0)available|=1u<<i;
 // Rain and its absence, a casualty, or a voice looking for an answer.
 constexpr unsigned rainSet=(1u<<2)|(1u<<10),hurtSet=(1u<<8)|(1u<<9)|(1u<<11);
 unsigned preferred=raining?rainSet:wounded?hurtSet:aftermath?0xF0u:0x80Bu;
 if(!raining)available&=~(1u<<10);
 airDice.next();
 unsigned pick=vport::checked(veyra_relay(available,recent,preferred,airDice.v));
 if(pick>=12||!remark(Lost+pick))return;
 recentAir[airHead++%8]=1u<<pick;
 radioRest=38+airDice.next()*40;
#endif
}
static bool react(int base,int count=3){
 if(base<0||count<1||Reactions+base+count>linesN)return false;
 for(int k=0;k<count;k++)if(said[Reactions+base+k])return false;
 int start=int(airDice.next()*count);
 for(int k=0;k<count;k++)if(remark(Reactions+base+(start+k)%count))return true;
 return false;
}
static void hush(){telling.spoken=false;foley::radioEpoch.fetch_add(1);queued=0;saying=-1;left_=0;gap=0;}
static float reading(int id){float s=lengthOf?lengthOf(id):0;return s>.3f?s:1.1f+.062f*strlen(lines[id].text);}
static bool essential(int k){return (k>=Lab1&&k<=Lab7)||(k>=Hold1&&k<=Dead1);}
static void radio(float dt,bool busy=false){
 radioRest=mx(0,radioRest-dt);
 if(busy){
  if(saying>=0&&!essential(saying)&&lines[saying].who!='X'){saying=-1;left_=0;foley::radioEpoch.fetch_add(1);}
  int keep=0;for(int i=0;i<queued;i++)if(essential(queue_[i])||lines[queue_[i]].who=='X')queue_[keep++]=queue_[i];queued=keep;
 }
 if(saying>=0){left_-=dt;if(left_<=0){saying=-1;gap=.17f;}return;}gap-=dt;if(queued&&gap<=0){saying=queue_[0];for(int i=1;i<queued;i++)queue_[i-1]=queue_[i];queued--;if(subtitleSize<0&&lengthOf&&lengthOf(saying)<=0){saying=-1;return;}left_=reading(saying)+.05f;if(lines[saying].who!='Y'&&lengthOf&&lengthOf(saying)<=0)foley::send(foley::KeyDown,.45f);foley::send(foley::Spoken+saying,lines[saying].who=='X'?.95f:essential(saying)?1.13f:.96f,1,0,0,foley::Speech,4);}}
static bool talking(){return saying>=0||queued;}
static bool voiced(int k){if(!lengthOf)return true;for(int i=0;i<5&&tale[k].line[i]>=0;i++){int id=tale[k].line[i];if(lines[id].who!='Y'&&lengthOf(id)<=0)return false;}return true;}
static void tell(int k){telling.due|=1u<<k;} // its moment has come
static void storyTick(float dt,bool loud){
 auto& t=telling;t.calm=loud?0:t.calm+dt;t.rest=mx(0,t.rest-dt);
 if(loud){t.spoken=false;return;}                      // the line that was cut off is said again
 if(talking())return;
 if(t.now>=0&&t.spoken){t.spoken=false;++t.at;t.calm=0;if(t.at>=5||tale[t.now].line[t.at]<0){t.told|=1u<<t.now;t.now=-1;t.rest=18;}}
 if(t.now<0){if(t.rest>0||t.calm<2)return;for(int k=0;k<tales;k++)if((t.due&~t.told)>>k&1&&voiced(k)){t.now=k;t.at=0;break;}if(t.now<0)return;}
 int id=tale[t.now].line[t.at];
 if(t.calm>(t.at?.55f:.9f)){say(id,false);t.spoken=true;}
}
}
