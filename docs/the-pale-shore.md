# Veyra · The Pale Shore

## Playing 0.45.0

You are Four. You wake outside a sealed bunker, somewhere on the island, and call for help. Red smoke goes up over the pickup point, roughly a kilometre to a kilometre and a half away. Get there and hold out until the helicopter arrives.

You carry every gun from the start, with the M4 in your hands. You see the mission through a camera worn on the chest: a wide, bent lens, a time stamp, static when the link is bad, and rain or blood on the glass. **N**, or **Settings, View**, switches to a clear view and back. There is no crosshair: raise the gun and aim with its own sights. In the clear view a mark appears when a round lands; the body camera shows none. Weapon names and ammunition counts stay off screen. Radio captions are optional and start off.

The camera moves because the body under it does: breath, each boot coming down, weight in a turn, a stop that runs on a little, the shove of a shot a moment after the hands feel it. The gun is held apart from it. The mouse moves the hands first and the chest follows, so rounds go where the barrel points, not to the middle of the picture. Close to rock or a trunk the gun comes back into the body. The picture is a clean one, sharp to the rim of a very wide lens, with flares from the sun and the muzzle and, rarely, a slice of signal lost.

**Settings, Advanced camera** opens every number of it. **Look** switches between 4K stream, Clean, Cinema and Raw body camera. **Lens and light** holds field of view, fisheye, flare, glow, colour fringes, dark corners, soft edges and dirt. **Picture and signal** holds resolution, sharpness, exposure, shutter speed, grain, contrast, colour, white balance, glitches and static. Changes show at once behind the menu. **Copy my settings** puts all the numbers on the clipboard. **N** goes back to a clear view. The code is in `src/chest.h`, `shaders/finish.frag` and `shaders/present.frag`; the numbers are in `src/world.h`.

### The crossing

Walk with **WASD**, run with **Shift**, jump with **Space**, swim when you reach deep water, and use **L** for the lamp. The red smoke can be seen from anywhere in the open. A small compass tape at the top of the screen has a red line on it where the smoke stands. You can go straight to it or fight at the three landmarks along the way.

**X** brings out the flare pistol. Click sends a flare where you point, in your own colour; **X** again puts it away. You have three. A flare lights the ground, shows your friends where you are, and is heard by everything near it.

Hold **C** while walking to take quiet steps. Sprinting overrides it. The lamp and the passage of time cannot summon a pack on their own. The infected hunt by sound. Walking, sprinting, landing, reloading, gunfire and callers give away a position. Move after firing. A pack closing on the last sound may run past you. Five running styles vary the stride and arm swing. In a rush, an infected can catch a toe, steady itself or fall onto its hands and scramble back up. Listen for the breath of a nearby runner. Callers can wake reinforcements. Heavies resist the shockwave. A missing leg can turn an attacker into a crawler. The director cycles through quiet, warning, surge and relief, using terrain, health and recent fighting to adjust pressure. When the frame time climbs, the game lowers the budget for new arrivals. Infected search the last sound for 22–32 seconds, with another six seconds for brutes. Ordinary footsteps and sprints attract patrols. Hold **C** without sprinting to avoid calling new patrols.

### Crowd size

The host counts players in the mission. Each new player brings larger groups in response to noise, more reinforcements from callers and a higher peak during attacks. If someone disconnects, the host slows arrivals without removing the enemies you are fighting.

| Players | Peak outdoor target on Balanced | Target at the pickup point |
| --- | ---: | ---: |
| 1 | 144 | 104 |
| 2 | 192 | 140 |
| 3 | 240 | 176 |
| 4 | 288 | 212 |

Terrain, sound, your squad's health and frame times affect how many actually arrive. Quiet players can sneak between groups. Each infected has one of four builds. Regulars have 100 HP, tall runners have 140 and extra reach, stout infected have 165 and brutes have 245. Heavier bodies resist knockback. A clean headshot still ends the fight.

### What the island shows you

When the squad has done enough, everything stops. The world swims and three marks burn in the air. Look to one with the mouse and click, or press **1**, **2** or **3**. Everyone sees their own three at the same moment, and nothing moves again until all of you have taken one. In a squad, a mark is taken for anyone who has not chosen after 45 seconds.

Kills, held landmarks and quiet ground gained towards the smoke all count for the whole squad. Nothing on screen counts them. The first vision comes after about ten kills' worth, and each one after it costs the same, up to twelve in a run.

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

### The way out

Reach the red smoke and the wait begins: a little under three minutes. They can hear you from all over, and they come from every side. The helicopter is in sight for the last half minute. When it is overhead and everyone still alive is within about thirty metres of the smoke, you are out; if somebody strays, it waits about half a minute and then leaves with whoever is there. The ending is seen from the air, and your results come up over it.

### Dying

There is no getting up again. The body falls where it stood, and the camera breaks loose and lies recording whatever it faces. In a squad you then watch the others; click to change who. The mission is lost when nobody is left. Every new mission starts somewhere else.

### Audio and access

**Esc → Mission settings** adjusts guns, creatures, speech, ambience, gore and subtitles. Both modes play without a background score. Optional reactions play once per situation and stay at least 24 seconds apart. A reaction that would interrupt another voice is dropped. 43 cues are performed. The new lines of this version are not recorded yet: they are shown as captions, and skipped with captions off. A personal recording can take precedence on the next launch.

### Private co-op

Use the same version on every Mac. Choose **Play co-op → Host online → Copy internet code** and send the code privately. Each friend chooses **Play co-op**, presses **Command + V** and selects **Join game**. Choose **Start the mission** to play. On a shared home network, use **Host on Wi-Fi** and the Wi-Fi code instead.

The code contains a network address and a private invitation. In direct mode anyone with it can join while a slot is open. End the session to invalidate it. Online hosting asks the router for a temporary UDP mapping. Direct IPv6 also works on compatible networks. If the host cannot get a code, a friend can choose **Play co-op → Create friend code → Copy friend code** and send it privately. The host copies it and selects **Paste friend code** in the online lobby. The same Mac still runs the game. One side needs an address reachable by the other. If the direct join stalls, see [Check public IPv4 and reply codes](co-op-architecture.md#when-automatic-mapping-fails).

For Playit, open **Play co-op** and click **?** beside **Host via UDP tunnel**. The host follows the [four setup steps](co-op-architecture.md#host-through-one-udp-tunnel). Friends only need the same Veyra build and a game code.

One host and up to three guests share health, enemies, objectives and upgrades. Everyone starts equipped. The host controls restarts and the game keeps running in menus.

Under **Microphone**, choose **Hold V** or **Automatic** and grant access when prompted. The microphone starts off. Transmission pauses in menus and when the game loses focus. Squad audio has a radio effect and does not alert the infected.
