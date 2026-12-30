# The Pale Shore

## Playing 0.32.0

Start a walk and select **The Pale Shore** from the pause menu. Listen in the dark or press Space to land. Aim at a weapon on the sand and press E. You can move through the draw. E also strikes or breaks a grab. Q returns to the previous weapon. Switch on the lamp with L. The dead can hear you running, firing and using the lamp.

The pistol wakes a group within 23 m. The M4 reaches 72 m, and can turn heads as far as 160 m away. A caller can bring in the next group. Listen behind you and keep space to turn. Standing your ground and landing headshots restore belief. Hits drain it and weaken your shots.

| Optional stop | 1 | 2 |
| --- | --- | --- |
| Signal camp | Pierce | Quiet |
| The Petrel | Shove | Quick reload |
| Stone circle | Incendiary | Vitality |

Stay within 28 m during the attack. Hold for 18 seconds with six kills or survive 32 seconds. Get within 16 m to choose. An earned choice waits for your return. Each successful stand also restores up to 35 health.

Follow the still red beam to the cave. Break two seams, then stay within 36 m of the ruby underground for one minute. Leaving pauses the clock. The final seam opens when the minute ends.

**Esc → Mission settings** adjusts gunfire, creatures, speech, ambience, gore and subtitles during this session. Both modes play without a background score. The glowing metal on the gun shows belief. The radio loses signal near the cave. The Stone speaks through that silence. Of 90 cues, 59 have generated performances. Missing takes still show the speaker and words. Personal recordings take precedence from the next launch.

**Scope of the design notes below** — These are the original story and design intentions. The current build is single player. Some narrative and art ideas below remain proposals.

## The pitch

Something fell into an island and opened. What came out wears the people it met, and it is drawn to people. Every team sent in was met by more of them than the last. So this time command sends as few as it can: you.

You land on a beach. You have one landmark: a still line of red light standing over the middle of the island. Walk to it. Under it is a cave, and in the cave is a ruby the size of a house. Break it.

## The rules of this world

1. **They answer to people.** The number of creatures grows with the number of soldiers. One player: a scattered island. Four players: a crowded one.
2. **They answer to noise.** Left alone, they feed, sleep and stand. A shot, a sprint or a scream wakes those near enough to hear it. Quiet is a weapon.
3. **The guns never empty.** Every weapon is cut with runes. There are no bullets in it. What leaves the barrel is belief, and the runes hold it in shape. They glow when you fire and dim when you are afraid: hurt soldiers have dimmer runes.
4. **The ruby feeds them all.** Some carry splinters of it. The more ruby in a creature, the more dangerous it is.

## The people

They were people. Three civilian bodies use recorded human movement (`src/horde`), and each one that appears is made somebody else by its own numbers (`src/horde/vary.h`, `vary()` in `crowd.h`): height, legs, arms, neck, shoulders, belly, the cut of jaw, cheeks and brow, skin, rot, hair or none, colour and pattern of the clothes, blood on the mouth and hands, a missing arm, a limp, a lean, how fast it goes. The four costume models stay out of the spawn pool. Shirts and trousers get independent dyes. Stride, arm swing and forward reach change with speed and distance. In a test of three hundred, no more than two share a build.

They are blind. They know what they hear, and where it came from (`src/raid/mind.h`). There are about 330 groups, over the whole island.

- Most of them shamble. A few run. They climb, wade and find their way round each other.
- A few scream when they are woken, and others come, some out of the ground.
- Without a leg they lie down and drag themselves on.

Two rounds to the chest or one to the head end one of them. An arm or leg that keeps being hit comes off. The blood lands on whoever stands near, and gun stains remain. Ground marks are smaller and fade.

## The mission

1. **The boat.** Dark water, engine noise, the briefing on the radio. The red line is the only light ahead.
2. **Base camp.** A different beach every time, always walkable from the cave, never under a cliff. Five rune weapons lie on the sand. Take what you want.
3. **The crossing.** No map. Only the red light. The radio gets worse the closer you come.
4. **The mouth.** The light does not touch the cave. Close up you see why: it leaves the ruby, passes through the rock and stands in the sky.
5. **The heart.** The big chamber, red light through wet stone, the ruby in the middle, a new shape every time. Three seams glow in it. Break one and everything left on the island hears it.
6. **The break.** The camera lifts out of you, up through the rock, back over the island. The light goes out. A ring goes out across grass, trees and sea. Where it passes they stop, turn to ash and fall. Then wind, waves, and nothing else.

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

**First face**

> **RAO:** Some of them were the first team. I knew their names. Don't look for long.

**First scream**

> **RAO:** That one's screaming for the others. They come to it. Don't let it finish.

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

## The weapons on the beach

All of them carry runes; each has its own mark and its own cost in noise.

| Weapon | For | Noise |
| --- | --- | --- |
| **M4 rifle** (in the game) | everything | loud |
| **Pistol** (in the game) | light, quick to draw | medium |
| **Pump shotgun** (in the game) | runners up close | very loud |
| **SMG** (in the game) | groups, close by | medium |
| **AK** (in the game) | kicks hardest | very loud |
| **Marksman rifle** | a screamer at 200 metres | one very loud shot |
| **Crossbow** | silent, slow | almost none |

## Playing together

The newest RAKT already has what this needs. One player's Mac is the host and decides what happens. The others see their own steps at once and are corrected when the host disagrees. Messages are encrypted, and shots are judged by what the shooter saw.

How it maps onto this game:

- **The island is never sent.** It grows from one number, so the host sends the number and every Mac builds the same island, the same creatures and the same ruby.
- **Creatures:** the host sends place, heading, pace and mood. Legs are worked out from those, so each Mac animates them itself.
- **More people, more creatures:** the host knows the count.

Still missing in RAKT: finding each other over the internet. On the same Wi-Fi it can work directly. Across homes it needs a relay server or an existing service. Veyra now carries RAKT 0.0.1-prealpha.3, which includes the networking parts; the game does not use them yet.

## Order of work

1. The kick, the hands and the body. Done.
2. The creatures, their minds and what shots do to them. Done.
3. Landing, five weapons, light, ruby and ending are playable. The radio has partial voice coverage.
4. The six rune choices are playable. A marksman rifle and a crossbow remain ideas.
5. Two to four players.
