# Veyra · The Pale Shore

## Playing 0.42.2

You are Four. Follow the drifting red light to the cave. Find the stone inside and break it. Every shot makes the next stretch of island more dangerous. The thing you need to manage is space to reload.

Start a walk, press **Esc** and choose **The Pale Shore**. Hear the boat briefing or press **Space** to land. You carry every gun from the start, with the M4 in your hands. You see the mission through a camera worn on the chest: a wide, bent lens, a time stamp, static when the link is bad, and rain or blood on the glass. **N**, or **Settings, View**, switches to a clear view and back. There is no crosshair: raise the gun and aim with its own sights. In the clear view a mark appears when a round lands; the body camera shows none. Weapon names and ammunition counts stay off screen. Radio captions are optional and start off.

The camera moves because the body under it does: breath, each boot coming down, weight in a turn, a stop that runs on a little, the shove of a shot a moment after the hands feel it. The gun is held apart from it. The mouse moves the hands first and the chest follows, so rounds go where the barrel points, not to the middle of the picture. Close to rock or a trunk the gun comes back into the body. The picture is a clean one, sharp to the rim of a very wide lens, with flares from the sun and the muzzle and, rarely, a slice of signal lost.

**Settings, Advanced camera** opens every number of it. **Look** switches between 4K stream, Clean, Cinema and Raw body camera. **Lens and light** holds field of view, fisheye, flare, glow, colour fringes, dark corners, soft edges and dirt. **Picture and signal** holds resolution, sharpness, exposure, shutter speed, grain, contrast, colour, white balance, glitches and static. Changes show at once behind the menu. **Copy my settings** puts all the numbers on the clipboard. **N** goes back to a clear view. The code is in `src/chest.h`, `shaders/finish.frag` and `shaders/present.frag`; the numbers are in `src/world.h`.

### The crossing

Walk with **WASD**, run with **Shift**, jump with **Space**, swim when you reach deep water, and use **L** for the lamp. Follow the moving red light and listen for the voice of the stone as the weather and light change. You can cross straight to the cave or fight at the three landmarks along the way.

Hold **C** while walking to take quiet steps. Sprinting overrides it. The lamp and the passage of time cannot summon a pack on their own. The infected hunt by sound. Walking, sprinting, landing, reloading, gunfire and callers give away a position. Move after firing. A pack closing on the last sound may run past you. Five running styles vary the stride and arm swing. In a rush, an infected can catch a toe, steady itself or fall onto its hands and scramble back up. Listen for the breath of a nearby runner. Callers can wake reinforcements. Heavies resist the shockwave. A missing leg can turn an attacker into a crawler. The director cycles through quiet, warning, surge and relief, using terrain, health and recent fighting to adjust pressure. When the frame time climbs, the game lowers the budget for new arrivals. Infected search the last sound for 22–32 seconds, with another six seconds for brutes. Ordinary footsteps and sprints attract patrols. Hold **C** without sprinting to avoid calling new patrols.

### Crowd size

The host counts players in the mission. Each new player brings larger groups in response to noise, more reinforcements from callers and a higher peak during attacks. If someone disconnects, the host slows arrivals without removing the enemies you are fighting.

| Players | Peak outdoor target on Balanced | Ruby defence target |
| --- | ---: | ---: |
| 1 | 144 | 104 |
| 2 | 192 | 140 |
| 3 | 240 | 176 |
| 4 | 288 | 212 |

Terrain, sound, your squad's health and frame times affect how many actually arrive. Quiet players can sneak between groups. Each infected has one of four builds. Regulars have 100 HP, tall runners have 140 and extra reach, stout infected have 165 and brutes have 245. Heavier bodies resist knockback. A clean headshot still ends the fight.

### What the island shows you

When the squad has done enough, everything stops. The world swims and three marks burn in the air. Look to one with the mouse and click, or press **1**, **2** or **3**. Everyone sees their own three at the same moment, and nothing moves again until all of you have taken one. In a squad, a mark is taken for anyone who has not chosen after 45 seconds.

Kills, held landmarks and quiet ground gained towards the cave all count for the whole squad. Nothing on screen counts them. The first vision comes after about ten kills' worth, and each one after it costs the same, up to twelve in a run.

The colour tells you how rare a mark is: white, green, blue, violet, and red for two powers joined into one. Taking a mark again makes it stronger and rarer. Rare colours turn up more often the deeper you are into a run.

### Six weapons, one inexhaustible supply

Click to fire. Hold right click for the sights. Let the weapon settle and stand still for a precise first shot. **R** reloads early. An empty weapon reloads automatically. You carry every gun from the start, with the M4 in your hands: **1–5** select them (**6** is the flamethrower, once **Fire and lightning (trial)** is on), and **Q** swaps back. **E** also strikes or throws off a grab.

| Weapon | How to use it | Wakes nearby groups | Can turn heads out to |
| --- | --- | ---: | ---: |
| M4A1 | Short controlled bursts through the optic | 72 m | 160 m |
| Pistol | Pick off a caller before the pack answers | 23 m | 70 m |
| AK-74 | Space the shots to let the heavier kick settle | 80 m | 175 m |
| Pump shotgun | Wait for several attackers to close the gap | 94 m | 190 m |
| SMG | Keep firing on the move while circling a pack | 45 m | 120 m |

Those are the base hearing ranges. Fire, the flamethrower and the lightning powers are still being tried out: **Settings, Fire and lightning (trial)** turns them on from the next landing, and in a squad the host's setting counts for everyone. The **flamethrower** reaches twelve metres. Watch the needle on its side: hold the trigger too long and it shuts itself off until it has cooled.

**Read the steel.** The small bronze rune on the receiver shapes belief into fresh ammunition. Its glow warms toward red as the magazine runs low. A pulse runs along the engraving as each reload finishes. There is no reserve to deplete and no ammunition pickup. Getting hurt dims the gold and weakens shots. Headshot kills, holding ground during a rush and winning a stand restore belief. Even at its lowest, belief still produces rounds.

**Read the impact.** A white X confirms a hit, a longer red X confirms a kill and a split gold X confirms a headshot kill. Misses and hits on bodies already down leave the sight clear. Watch for a flinch, a head snapping back or a leg folding. Listen for a distinct close impact under the gun report. Rapid kills earn a bolt accent every third kill, with the chain dropping after 2.45 seconds. There is no visible chain counter. Blood can stay on the gun while ground traces fade. When you are hurt, use breathing, pain and the direction of the blow to decide when to back off. After 3.2 seconds without a hit, health recovers.

### Three optional stands

Press **F** within 22 metres of a site to signal the stand. Walking past it in silence leaves it dormant. Stay within 28 metres during the surge for 18 seconds and kill six enemies, or survive 32 seconds. Going beyond 48 metres abandons the attempt. Winning restores up to 35 health, strengthens belief and brings the next vision closer.

### The ruby

Enter the cave and find the crystal. Aim at its hot fractures. Each break calls more hunters. After two breaks, the remaining fracture dims. Hold the underground chamber within 36 metres of the stone for a minute. Stepping away pauses the hold. When the chime sounds and the fracture returns, break it to send a wave across the island. Dawn returns. If you die, retry from the beach. Leaving restores your quiet walk. The mission always takes place on the same island, with the same landing and landmarks. Who is waiting there, the weather and the cards you are offered change each time.

### Audio and access

**Esc → Mission settings** adjusts guns, creatures, speech, ambience, gore and subtitles. Both modes play without a background score. Optional reactions play once per situation and stay at least 24 seconds apart. A reaction that would interrupt another voice is dropped. Interference increases near the cave. The Stone speaks through it. The cast performs 59 of 90 cues. The remaining 31 are available with captions enabled and skipped with captions off. A personal recording can take precedence on the next launch.

### Private co-op

Use the same version on every Mac. Choose **Play co-op → Host online → Copy internet code** and send the code privately. Each friend chooses **Play co-op**, presses **Command + V** and selects **Join game**. Choose **Start the mission** to play. On a shared home network, use **Host on Wi-Fi** and the Wi-Fi code instead.

The code contains a network address and a private invitation. In direct mode anyone with it can join while a slot is open. End the session to invalidate it. Online hosting asks the router for a temporary UDP mapping. Direct IPv6 also works on compatible networks. If the host cannot get a code, a friend can choose **Play co-op → Create friend code → Copy friend code** and send it privately. The host copies it and selects **Paste friend code** in the online lobby. The same Mac still runs the game. One side needs an address reachable by the other. If the direct join stalls, see [Check public IPv4 and reply codes](co-op-architecture.md#when-automatic-mapping-fails).

For Playit, open **Play co-op** and click **?** beside **Host via UDP tunnel**. The host follows the [four setup steps](co-op-architecture.md#host-through-one-udp-tunnel). Friends only need the same Veyra build and a game code.

One host and up to three guests share health, enemies, objectives and upgrades. Everyone starts equipped. The host controls restarts and the game keeps running in menus.

Under **Microphone**, choose **Hold V** or **Automatic** and grant access when prompted. The microphone starts off. Transmission pauses in menus and when the game loses focus. Squad audio has a radio effect and does not alert the infected.

The following story notes preserve the earlier concepts and draft dialogue. Some of the story and art still differ from the playable build. The audio archive contains the current script.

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

Two rounds to the chest or one to the head end one of them. **Gore** has four settings, under Settings, Mission settings. At **Extreme**, the default, every round leaves a real hole and a close shotgun can take a body in half. An arm or leg that keeps being hit comes off. The blood lands on whoever stands near, and gun stains remain. Ground marks are smaller and fade.

## The mission

1. **The boat.** Dark water, engine noise, the briefing on the radio. The red line is the only light ahead.
2. **Base camp.** A small beach, walkable from the cave. Every rune weapon is already with you.
3. **The crossing.** No map. Only the red light. The radio gets worse the closer you come.
4. **The mouth.** The light does not touch the cave. Close up you see why: it leaves the ruby, passes through the rock and stands in the sky.
5. **The heart.** The big chamber, red light through wet stone, the ruby in the middle. Three seams glow in it. Break one and everything left on the island hears it.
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

See [Private co-op](#private-co-op) for the current gameplay and voice controls.

## Order of work

1. The kick, the hands and the body. Done.
2. The creatures, their minds and what shots do to them. Done.
3. Landing, six weapons, light, ruby and ending are playable. The radio has partial voice coverage.
4. The 52 field cards are playable and replace the older rune choices. A marksman rifle and a crossbow remain ideas.
5. Two to four players.
