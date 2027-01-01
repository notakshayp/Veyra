# Ajian Motion in Veyra

This records the 0.49 feasibility study. See the [0.50 implementation](0.50-audit.md) for the shipped tracks, blending and timing.

**Use it for offline motion authoring.** Start with a hard plant and reversal for a runner that overshoots, and a broken stride after a failed lunge. Those moves make a pursuer's momentum readable. Play them on a real loss of footing or direction. A stumble on an arbitrary timer would make the horde look synchronized and give away free escapes.

[Ajian Motion 6.5](https://github.com/Ajian-Motion/ajian-motion#readme) combines procedural animation controllers with a [catalog of 200 paired JSON and BVH tracks](https://github.com/Ajian-Motion/ajian-motion/blob/main/Motions/index.csv). The [locomotion commands](https://github.com/Ajian-Motion/ajian-motion/blob/main/docs/MOTIONS.md) control speed, turn angle, time and seed. A saved clip is a take, so you cannot assume every motion has an adjustable controller. The [MIT terms](https://github.com/Ajian-Motion/ajian-motion/blob/main/Motions/LICENSE) cover the example motions. Retain the notice with reused data. Leave AC02 out of the game and tools package because its [character terms](https://github.com/Ajian-Motion/ajian-motion/blob/main/licenses/AJIAN-CHARACTER.md) are separate and noncommercial.

## What the files actually contain

I read the skeleton and checked 11 JSON tracks. Every sampled row had 207 finite numbers. Measurements below refer to source pelvis tracks, before retargeting. Times in the first column refer to a silent 18-second test reel, with six three-second cuts. Some excerpts are trimmed or retimed to fit.

| Reel | Source | Observation and intended use |
|---|---|---|
| 0–3 s | move/naturalRun | Travels 12.8 m in 4 s. Use the planted feet and hip rhythm for a jog. Generate a faster take for a full sprint. |
| 3–6 s | #37 reverse/ApprovedReverse | Pelvis reaches 7.70 m before turning back. Markers for braking, weight transfer and acceleration make this a good candidate for a missed intercept. |
| 6–9 s | #50 passby/YieldRight14 | About 0.76 m of lateral range. A careful sidestep. A combat dodge needs a compressed plant, lower center of mass and a shoulder leading away from danger. |
| 9–12 s | balance/TripVeer | Drifts about 1.43 m to one side. Use the weight shift when off balance, with room to the side checked by the game. |
| 12–15 s | #53 regain/CatchFromRush14 | Balance breaks at 1.97 s, the front foot takes weight at 2.92 s, and the actor recovers at 3.74 s. Trim to the catch. Preserve the chance for the player to punish a miss. |
| 15–18 s | #47 jump/Spring | Just 0.14 m of forward range despite the running jump label. Useful crouch and landing. Gameplay supplies the horizontal leap. |

Other tracks checked were move/paceRun, move/side, move/MirrorTrip, balance/TripWalk and jump/ShortLeft. The reel is an isolated pose experiment. It does not demonstrate collision response, pathfinding, production foot locking or attack timing.

## Retargeting notes

- The [JSON format](https://github.com/Ajian-Motion/ajian-motion/blob/main/docs/FORMAT.md) uses metres, Y up, Z forward, X toward the actor's right and 51 local XYZW rotations. [Rig IDs](https://github.com/Ajian-Motion/ajian-motion/blob/main/rig.json) index sparse parent and bind tables. Index the pose by ordered slot. Compute sample time from duration and row count. #53 has 137 rows over 4.533 s, while #37 has 265 over 4.4 s.
- The [infected rig](../src/horde/people.h) has a direct 21-joint body correspondence in slots 0–8, 24–27, 43–50 inclusive. Omit the 30 finger joints. Mirror the X coordinate, transform the quaternion basis, accumulate parent rotations, and account for the sloped arms in the source rest pose versus the game's straight T pose. Use each target's own bone lengths.
- Bake cyclic gaits to the existing 48-phase MOV2 sampling convention. Strip horizontal displacement into stride speed and keep vertical movement. Normalize rotations, preserve quaternion sign continuity, and check the loop across planted feet. Keep turns, trips and landings as one-shot actions. The sprint controller tops out at 6.2 m/s while tall infected can reach 7.4 m/s. Blend stride and cadence at high speed and verify foot slip on slopes.
- Keep [pursuit](../src/raid/mind.h), collision, takeoff and [strike timing](../veyra/attack.blood) authoritative. Match key poses to the 360 ms launch and 340 ms contact within their respective actions. Retain directional hit interrupts and asymmetric head, shoulder and reaching poses. The human clips alone look too composed for the infected.
- For the [69-bone soldier](../src/armed/soldier.h), test lower-body contacts and pelvis rotation first. Keep weapon alignment, grips, aiming, recoil and the camera independent of head travel. In first person use restrained footfall timing, with the reduced-motion setting respected.
- No Ajian interpreter, viewer, character or track data ships in 0.49.0. Before shipping any future bake, inspect sustained foot contacts, abrupt turns and interrupted attacks, then compare the same crowd on an M1. A successful pose preview gives no frame-rate guarantee.
