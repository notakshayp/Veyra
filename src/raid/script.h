#pragma once
// What is said on the radio. Each line has a name; a recording with that name
// takes the place of the stand-in voice (see rakt/README.md, "Your own voices").
namespace raid{
struct Line{const char*id;char who;const char*text;}; // who: R Rao, F Finch, X the ruby
enum Say{Boat1,Boat2,Boat3,Boat4,Boat5,Camp1,Camp2,Camp3,NoGun,Go1,Go2,Seen,Blind,Shot1,Tall,Caller1,Hurt1,Crawl1,Blood1,Near1,Mouth1,Mouth2,Heart1,Lure1,Lure2,After1,After2,After3,After4,Dead1,linesN};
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
 {"tall",'R',"That's a face, yes. It isn't a person. They wear the ones they took. Keep telling yourself that."},
 {"caller1",'R',"The one with its mouth hanging open. That one screams, and the others come. Don't let it finish."},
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
 {"dead1",'R',"Find me a Five."}};
// One voice at a time, in order, with a breath between.
static int queue_[16],queued=0,saying=-1;static float left_=0,gap=0;static bool said[linesN];static float (*lengthOf)(int)=nullptr;
static void say(int id,bool once=true){if(id<0||id>=linesN||(once&&said[id])||queued>=16)return;said[id]=true;queue_[queued++]=id;}
static void hush(){queued=0;saying=-1;left_=0;gap=0;}
static float reading(int id){float s=lengthOf?lengthOf(id):0;return s>.3f?s:1.1f+.062f*strlen(lines[id].text);}
static void radio(float dt){if(saying>=0){left_-=dt;if(left_<=0){saying=-1;gap=.55f;}return;}gap-=dt;if(queued&&gap<=0){saying=queue_[0];for(int i=1;i<queued;i++)queue_[i-1]=queue_[i];queued--;left_=reading(saying)+.35f;foley::send(foley::Spoken+saying,lines[saying].who=='X'?.95f:.80f);}}
static bool talking(){return saying>=0||queued;}
}
