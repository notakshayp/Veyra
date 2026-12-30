# The Pale Shore

*Working title. Single player first; written so two to four people can play it later.*

## The pitch

Something fell into an island and opened. What came out is white, wet and hungry, and it is drawn to people. Every team sent in was met by more of them than the last. So this time command sends as few as it can: you.

You land on a beach. You have one landmark: a thread of red lightning standing over the middle of the island. Walk to it. Under it is a cave, and in the cave is a ruby the size of a house. Break it.

## The rules of this world

1. **They answer to people.** The number of creatures grows with the number of soldiers. One player: a scattered island. Four players: a crowded one.
2. **They answer to noise.** Left alone, they feed, sleep and stand. A shot, a sprint or a scream wakes those near enough to hear it. Quiet is a weapon.
3. **The guns never empty.** Every weapon is cut with runes. There are no bullets in it. What leaves the barrel is belief, and the runes hold it in shape. They glow when you fire and dim when you are afraid: hurt soldiers have dimmer runes.
4. **The ruby feeds them all.** Some carry splinters of it. The more ruby in a creature, the more dangerous it is.

## The creatures

People, nearly. They have seen us and tried to become us: no eyes, no mouth, fingers missing, a neck wrung like a cloth, a leg or a head on backwards. The bodies are sculpted by hand in `src/brood/blank.h` and `shapes.h`; only small things are drawn by lot. Nothing on them bleeds until it is shot.

They are blind. They know what they hear, and where it came from.

| | Moves | What it does |
| --- | --- | --- |
| **Skitter** | crawls on fingers, a face on its back | keeps together, five to nine at a time |
| **Springer** | bent over backwards, on hands and feet | leaps from up to eight metres |
| **Hound** | a person running on their hands | roams in twos to fours, fastest of them |
| **Walker** | taller than you | stands and sways; without legs it drags itself on |
| **Caller** | does not move | red stone in its back; hears something and calls more out of the ground |

What a round does: it leaves a crater, takes off the arm or leg it keeps hitting, bursts a head. The blood lands on whoever stands near, and the ground stays dark where one died.

## The mission

1. **The boat.** Dark water, engine noise, the briefing on the radio. The lightning is the only light ahead.
2. **Base camp.** A different beach every time, always walkable from the cave, never under a cliff. A tent, a lamp, crates of rune weapons. Take two.
3. **The crossing.** No map. Only the lightning. The radio gets worse the closer you come.
4. **The mouth.** The lightning does not touch the cave. Close up you see why: it leaves the ruby, passes through the rock and stands in the sky.
5. **The heart.** The big chamber, red light through wet stone, the ruby in the middle, a new shape every time. Three seams glow in it. Break one and every Caller left on the island screams.
6. **The break.** The camera lifts out of you, up through the rock, back over the island. The lightning stutters and tears. A ring goes out across grass, trees and sea. Where it passes they stop, turn to ash and fall. Then wind, waves, and nothing else.

## The script

COMMAND is **Commander Rao**, tired and exact. The pilot is **Finch**. The soldier is **Four**, the fourth sent, and never speaks: in multiplayer, Four is whoever you are.

**The boat**

> **RAO:** Four, this is Rao. You can hear me. You can't answer. I know how that feels, so I'll keep it short.
>
> **RAO:** We sent nine people first. The island gave back ninety of those things. We sent thirty. You can do that sum yourself.
>
> **RAO:** So now I'm sending one.
>
> **FINCH:** Two hundred metres. I'm not touching sand, Rao.
>
> **RAO:** You'll touch it, Finch.

**Base camp**

> **RAO:** Open the crates. The marks on the steel are older than either of us. Don't ask where we found them.
>
> **RAO:** You won't find a magazine that matters. Those guns don't fire metal. They fire because you believe they will. So believe it.
>
> **RAO:** The first team ran out, by the way. They started counting.

**Leaving camp**

> **RAO:** See the red light? That's all the map you get. Everything we fly over that island comes back blank.
>
> **RAO:** Walk. Don't run unless you mean it. They hear running.

**First creature seen, unaware**

> **RAO:** Stop. Whatever you're looking at hasn't looked at you. Leave it that way.

**First shot fired**

> **RAO:** Well. Now they know.

**First Walker**

> **RAO:** Tall one? Then don't stare. The second team said it stood there for an hour. Then it was closer.

**First Caller**

> **RAO:** If it has red in its back, kill it. If it opens its mouth, you were too slow.

**Badly hurt**

> **RAO:** Your marks are going dark. That's not the gun, Four. That's you. Breathe.

**The cave mouth**

> **RAO:** You're under it. The needle on my desk is lying down flat. I'm going to lose you in there, so listen.
>
> **RAO:** It isn't a stone. It's a door somebody left open. Break it, and—
>
> *(static)*

**The heart, first seam broken**

> *(Rao's voice, wrong, out of the ruby)* Four. Put the gun down. We're bringing you home.

**After the break**

> **RAO:** Four? ...Finch, look at the water. Look at the *water*.
>
> **FINCH:** They're gone. Rao, they're all gone.
>
> **RAO:** Four, if you're standing: walk to the beach. Any beach. We'll come to you.

**If you die**

> **RAO:** *(after a long quiet)* ...Find me a Five.

## The weapons at camp

Take two. The rest stay. All of them carry runes; each has its own mark and its own cost in noise.

| Weapon | For | Noise |
| --- | --- | --- |
| **M4 rifle** (in the game) | everything | loud |
| **Pistol** (in the game) | light, quick to draw | medium |
| **Pump shotgun** | Hounds and Springers up close | very loud |
| **Suppressed SMG** | clearing Skitters quietly | quiet |
| **AK** | Walkers; kicks hardest | very loud |
| **Marksman rifle** | a Caller at 200 metres | one very loud shot |
| **Crossbow** | silent, slow | almost none |

## Playing together

The newest RAKT already has what this needs. One player's Mac is the host and decides what happens. The others see their own steps at once and are corrected when the host disagrees. Messages are encrypted, and shots are judged by what the shooter saw.

How it maps onto this game:

- **The island is never sent.** It grows from one number, so the host sends the number and every Mac builds the same island, the same creatures and the same ruby.
- **Creatures:** the host sends place, heading, pace and mood. Legs are worked out from those, so each Mac animates them itself.
- **More people, more creatures:** the host knows the count.

Still missing in RAKT: finding each other over the internet. On the same Wi-Fi it can work directly. Across homes it needs a relay server or an existing service. The copy of RAKT inside Veyra is also older than its networking and has to be updated first.

## Order of work

1. The kick, the hands and the body. Done.
2. The creatures, their minds and what shots do to them. Done.
3. Camp, wall of weapons, lightning, ruby, ending, radio. Done, with stand-in voices and noises.
4. More weapons on the wall: it has empty pegs for three.
5. Two to four players.
