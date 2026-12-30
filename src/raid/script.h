#pragma once
// What is said on the radio. Each line has a name; a recording with that name
// takes precedence over bundled radio takes (see rakt/README.md, "Your own voices").
namespace raid{
struct Line{const char*id;char who;const char*text;}; // who: R Rao, F Finch, X the ruby
enum Say{Boat1,Boat2,Boat3,Boat4,Boat5,Camp1,Camp2,Camp3,NoGun,Go1,Go2,Seen,Blind,Shot1,Tall,Caller1,Hurt1,Crawl1,Blood1,Near1,Mouth1,Mouth2,Heart1,Lure1,Lure2,After1,After2,After3,After4,Dead1,Reactions,linesN=Reactions+60};
static const Line lines[linesN]={
 {"boat1",'R',"Four, this is Rao. You can hear me. You can't answer. I know how that feels, so I'll keep it short."},
 {"boat2",'R',"We sent nine people first. The island gave back ninety of those things. We sent thirty. You can do that sum yourself."},
 {"boat3",'R',"So now I'm sending one."},
 {"boat4",'F',"Two hundred metres. I'm not touching sand, Rao."},
 {"boat5",'R',"You'll touch it, Finch."},
 {"camp1",'R',"That's all of it, there on the sand. Take what you want. The marks on the steel are older than either of us. Don't ask where we found them."},
 {"camp2",'R',"They don't fire metal. They fire because you believe they will. So believe it."},
 {"camp3",'R',"The first team ran out, by the way. They started counting."},
 {"nogun",'R',"Four. The guns. You are not walking in there with your hands empty."},
 {"go1",'R',"See the red light? That's all the map you get. Everything we fly over that island comes back blank."},
 {"go2",'R',"Walk. Don't run unless you mean it. They hear running."},
 {"seen",'R',"Stop. Look at its eyes. Nobody's behind them. It can't see you, Four."},
 {"blind",'R',"They listen. So be quiet, and you were never here."},
 {"shot1",'R',"Well. Now they know."},
 {"tall",'R',"Some of them were the first team. I knew their names. Don't look for long."},
 {"caller1",'R',"That one's screaming for the others. They come to it. Don't let it finish."},
 {"hurt1",'R',"Your marks are going dark. That's not the gun, Four. That's you. Breathe."},
 {"crawl1",'R',"Legs don't stop them. I should have said."},
 {"blood1",'R',"I can see your trail from here. The whole ground's gone dark behind you."},
 {"near1",'R',"You're close. The needle on my desk is lying down flat."},
 {"mouth1",'R',"I'm going to lose you in there, so listen. It isn't a stone. It's a door somebody left open."},
 {"mouth2",'R',"Break it, and"},
 {"heart1",'X',"Four. Put the gun down. We are bringing you home."},
 {"lure1",'X',"You are so tired, Four."},
 {"lure2",'X',"We only wanted faces."},
 {"after1",'R',"Four? Finch, look at the water. Look at the water."},
 {"after2",'F',"They're gone. Rao, they're all gone."},
 {"after3",'R',"Four, if you're standing, walk to the beach. Any beach. We'll come to you."},
 {"after4",'F',"I'll touch the sand this time."},
 {"dead1",'R',"Find me a Five."},
 {"m4",'R',"Short bursts. Let the barrel settle."},
 {"pistol",'F',"Small one. They might miss that, in the surf."},
 {"ak",'F',"Oh, good. I can hear that one from the boat."},
 {"pump",'R',"Let them close. Count the pump."},
 {"smg",'R',"Watch the climb. Two fingers on the grip."},
 {"m4b",'F',"That was my rifle. Bring it back dry."},
 {"pistolb",'R',"The pistol buys you a little quiet."},
 {"akb",'R',"That stock has a name cut in it. Leave it be."},
 {"pumpb",'F',"Seven shells. I checked them twice."},
 {"smgb",'F',"Keep that one tucked in close."},
 {"wood",'F',"I lost your light under the trees."},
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
 {"clear",'F',"Four? Tap the stock if you're there."},
 {"clearb",'R',"Take a breath. Just one."},
 {"clearc",'F',"I had my eyes shut for that last bit."},
 {"fine",'R',"Three clean hits. Easy now."},
 {"fineb",'F',"Save a little of that luck for the ride back."},
 {"finec",'R',"Steady. Just like that."},
 {"still",'F',"Is your end quiet too?"},
 {"stillb",'R',"My watch stopped. Keep moving."},
 {"stillc",'F',"I can hear my own pulse through the headset."},
 {"low",'F',"Four. Get clear. Please."},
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
 {"endb",'R',"Good work, Four. I'm sorry."}};
// One voice at a time, in order, with a breath between.
static int queue_[16],queued=0,saying=-1;static float left_=0,gap=0;static bool said[linesN];static float (*lengthOf)(int)=nullptr;
static void say(int id,bool once=true){if(id<0||id>=linesN||(once&&said[id])||queued>=16)return;said[id]=true;queue_[queued++]=id;}
static int variant[60]={};
static void react(int base,int count=3){
 if(saying>=0||queued||gap>0)return;
 int&v=variant[base];int id=Reactions+base+(v++%count);
 // Prefer a voiced response for incidental chatter. Story lines keep their order.
 if(lengthOf&&lengthOf(id)==0){
  if(base<10){int alt=Reactions+(base+5)%10;if(lengthOf(alt)>0)id=alt;}
  else for(int i=1;i<count;i++){int alt=Reactions+base+(v-1+i)%count;if(lengthOf(alt)>0){id=alt;v+=i;break;}}
 }
 say(id,false);
}
static void hush(){foley::radioEpoch.fetch_add(1);queued=0;saying=-1;left_=0;gap=0;}
static float reading(int id){float s=lengthOf?lengthOf(id):0;return s>.3f?s:1.1f+.062f*strlen(lines[id].text);}
static void radio(float dt,bool busy=false){
 if(busy){
  if(saying>=0&&lines[saying].who!='X'){saying=-1;left_=0;foley::radioEpoch.fetch_add(1);}
  int keep=0;for(int i=0;i<queued;i++)if(lines[queue_[i]].who=='X')queue_[keep++]=queue_[i];queued=keep;
 }
 if(saying>=0){left_-=dt;if(left_<=0){saying=-1;gap=.55f;}return;}gap-=dt;if(queued&&gap<=0){saying=queue_[0];for(int i=1;i<queued;i++)queue_[i-1]=queue_[i];queued--;left_=reading(saying)+.35f;foley::send(foley::Spoken+saying,lines[saying].who=='X'?.95f:.80f);}}
static bool talking(){return saying>=0||queued;}
}
