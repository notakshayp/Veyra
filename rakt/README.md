# Veyra on RAKT

The whole game drawn by RAKT on Metal: island, water, caves, menus, map and photo mode. The app does not link OpenGL.

- `shaders/` is the only source of the look. `metalize.py` translates the shader programs to `build/veyra.metal`. Edit the GLSL, never the output.
- `gl.h` records the renderer's draw calls as a list of words. `src/render.h` and its neighbours are almost unchanged.
- `veyra/stage.blood` runs the list: RAKT opens the device, queue and window surface, encodes, submits, presents and times each frame.
- `kit/` is the RAKT consumer kit with the typed Objective-C bridge for Blood 0.0.19. `kit/REVISION` names the commit.
- Movement and crowd spacing rules run in Blood. World generation, animation, collision and sound are still C++.

## Mission frame cost

Veyra 0.54.0 uses [RAKT e2a3915](https://github.com/notakshayp/rakt/tree/e2a39150d9efed6652e3d1b22a1b83a2998a7321).
The bridge also wraps probe and finish dispatch. The game selects quiet radio
traffic in `veyra/relay.blood`. The stride curve and intercept time live in `veyra/pursuit.blood`. Reach and leap timing live in `veyra/attack.blood`. See the [combat audit](../docs/0.48-audit.md) and the [character and lighting notes](../docs/0.49-audit.md). The [movement notes](../docs/0.50-audit.md) cover offline baking and the two skeletons.

The mission passes 12 completed frame samples at a time through
`rakt.quality.observe`. CPU time ends before submission. The GPU timing comes
from the retired command buffer. Six consecutive over-budget GPU samples
request smaller shadow tiles. CPU overload moves the far crowd cutoff
from 30 to 24 in the existing zoom-adjusted scale. Near faces and simulation
are unchanged by these decisions. Unknown timings interrupt recovery.
The existing thermal resolution controller and encounter director remain
separate. HUNT exercises this policy with synthetic frame traces.

Each occupied crowd slot now has a compact texture row. The previous pose
texture is reused on the GPU. Instanced draws carry two row numbers so
compaction never changes identity. A negative previous index gives new
spawns zero motion. HUNT checks sparse, full and empty frames and reports
staging byte counts. These counts do not measure presentation rate.

## MetalFX Spatial

Veyra's Blood stage accepts a spatial upscale command (21) with a scaler and distinct source and output textures. It closes outstanding blits and calls MetalFX on the existing command buffer between the developed image and the full-size overlay. The MetalFX descriptor uses perceptual RGBA8 because the source has already been tone mapped. Apple's [MetalFX overview](https://developer.apple.com/videos/play/wwdc2022/10103/) explains the input requirements.

The world resolution adapts independently of the temporal history. The normal input widths are 1080, 1440 and 1680 pixels on Light, Balanced and Fine. On base M1, Balanced can step down to 1216 pixels during sustained pressure and returns to 1440 only after the world scale recovers. The input never goes below the world size. Photo mode and Extreme bypass MetalFX. Smaller windows, unsupported devices and scaler creation failures use the original presentation path. The menu shows when a requested scaler is idle.

The game keeps the existing temporal resolve for camera reprojection, moving infected, disocclusion and jitter. MetalFX Spatial runs after the weapon composite and before the final noise filter, camera signal effects and HUD. Reallocating the world no longer discards an unchanged shadow atlas. Moving shadow casters continue to update on their existing schedule.

## Texture residency

The island shares a single mipmapped array of terrain textures. Allocate the chain before the first layer upload. GPU staging pages retire only when their frame slot returns. Keep two ordinary pages per slot warm if available and drop unused surplus pages after eight returns. Weapon material textures store slope X, slope Y, roughness and metalness in RGBA. Soldier, hand and infected materials retain their original channel layouts. See the [rendering audit](../docs/releases/0.54.0.md).

## Build and check

    sh rakt/build.sh                 # Blood checks, tests and library (Blood 0.0.19 in PATH or build/blood)
    sh rakt/squad-deps.sh             # compile pinned static libraries for macOS 15
    sh rakt/app.sh "build/Veyra.app"
    sh rakt/shot.sh                  # test cameras: build/shot-gl and build/shot-rakt
    sh rakt/compare.sh OUT beach,lake falls,forest

`build/shot-rakt OUT --size 2560x1536 --bench` times four routes; `PASSES=1` adds GPU time per pass.

    sh rakt/dmg.sh                   # build/Veyra-VERSION.dmg to hand to friends

## Three things worth knowing

- The window is fed by a `CAMetalDisplayLink`, one frame ahead. Asking the layer for drawables on an ordinary display link kept three finished pictures waiting: 60 a second, but 66 to 82 ms from input to screen instead of 50 to 67.

- Repeating textures take whole turns off their coordinates in the shader. Far from the island's centre the sampler otherwise loses the bits it blends with, and gravel turns blocky.
- Picture textures turn off Metal's lossless compression. It made reads of fine noise slow: 15.0 against 11.5 ms a frame on the headland.

## Fire, paper and the field cards

`tools/bake-gas.sh` runs a small fluid solver (`tools/fluid.cpp`) and writes the four `assets/armed/gas-*.png` flipbooks: a lick, a billow, a burst and smoke. Every flame, muzzle flash and smoke puff is drawn from them. `tools/paper.mm` cuts the torn scraps and ink marks for the cards from `assets/source/field-cards.png`. Neither runs during a normal build.

`tools/deck-test.cpp` drafts whole runs without a renderer. `PACE=1` walks scripted players across the island and reports when their cards arrive. `sh tools/look.sh OUT scenes` renders named moments from the game camera, for example `jet,burn,storm,meteor,horde,hand`. `SOUNDS=1` writes the real mix of each weapon and cue to `OUT/sound` and fails on clipping, a repeating flame or anything left sounding after the mission.

## Your own voices

At startup the game writes a cue list to `Sounds/READ ME.txt` in its application data folder. Supply a dry take such as `Sounds/voices/lab2.wav` or `Sounds/creatures/hunt-1.wav` and restart. The menu and voices work offline. Avoid baking radio noise into replacements. The receiver adds it during loading. Each take is limited to 40 seconds.

## Still cameras

Run `python3 tools/decode-preview.py` with the Python package `texture2ddecoder` installed to prepare the OpenGL copy of the ASTC atlases. The Metal build reads the original textures. The camera uses the same skinned meshes as gameplay.

```sh
AT=1 HOUR=16.2 PITCH=-.055 OFFLINE_GL=1 build/shot-gl build/look --shots manDown3,manDownAim3,manAim3 --size 1152x648 --quality 0 --settle 2
```

For a first-person Kiln check, run `build/shot-rakt build/look --kiln`. This picks up the flamethrower at camp and writes `Kiln-Ready.jpg`, `Kiln-Aim.jpg` and `Kiln-Fire.jpg` from the game framebuffer. On a Mac without GPU access, prepare the decoded atlases above, then run `OFFLINE_GL=1 build/shot-gl build/look --kiln --size 1280x720 --quality 0`. The offline camera advances gameplay at 60 Hz, drawing only the last two frames of each pose after warmup. Do not use it for timing.

The MAN test checks the sight ray against the skinned meshes. For the shotgun it also measures the wrist angle and tracks both support hands across 52 frames of pump travel. Set `POSE_DIR` to an existing output folder with `SIMULATE=1 MAN=1` to export the skinned poses as OBJ files instead of running the assertions.

The last digit selects the M4A1, pistol, AK-74, pump shotgun or SMG in order from 0 to 4. `manDown` stays in first person. `manAim` moves the photo camera around the posed player. For a CPU-only preview, compile the GL camera with `-DFIELD_TEST_SOFTWARE` to reduce the distant tree atlas. Exclude software frames from performance measurements.

## Co-op checks

Run `sh tools/link-test.sh` for invite, router response, four-player capacity and Opus transport tests. Run `sh tools/squad-play.sh` for a headless host and guest playing the mission in separate processes. Set the environment variable REVERSE_INVITE=1 to test the alternate direction. Both use synthetic audio. Live microphone and internet connectivity require a separate playtest.


`blood test -k squad` tests RAKT snapshot delivery under loss with three simulated recipients. `sh tools/squad-radio.sh` runs a short supplied voice recording through Opus and the receive filter, writing `build/SquadRadio.wav`. The same script then starts one host and three simulated guests on separate loopback UDP sockets. It verifies player and creature state while one client sends gated Opus frames via the host to two listeners. The returned sample is `build/SquadLoopback.wav`. The test uses FFmpeg and libopus, never opens a microphone and never binds a LAN or public address. Only the offline test simulates loss. This is a one-process transport test, separate from playable co-op.

For the larger crowd check, build the simulator with sh tools/squad-build.sh and run the following command.

    SIMULATE=1 HUNT=1 FULL_SQUAD=1 build/squad-check build/look --selftest --size 480x300

The test runs 288 active infected, checks the target for each squad size, and reports spacing, stalled actors and CPU time. It does not measure GPU frame rate.

## Checking The Pale Shore

After building the cameras, run these commands from the source root. Simulation checks exercise mission logic without opening a renderer or reading a player's saves. Use the Metal camera on a GPU-enabled desktop for timings.

```sh
RADIO=1 build/shot-rakt build/look --selftest
for t in HUNT RAID MANY FALLS MAN ARMS POWERS SOUNDS; do
  env SIMULATE=1 "$t"=1 build/shot-rakt build/look --selftest --size 480x300 || exit 1
done
CROWD=1 build/shot-rakt build/look --selftest --size 1240x744
COMBAT_REEL=1 build/shot-rakt build/look --size 960x540
sh rakt/app.sh build/Fight.app -DFIELD_TEST -DFIGHT_TEST -DFIELD_EASE
```

The fight test plays a continuous scripted surge in a real window. It resets health and suppresses sound after mixing. Start the test bundle from Finder and allow 30 seconds of warmup plus ten one-minute samples. Its log lives alongside the test app. Do not distribute the test bundle. The film camera writes bottom-up RGBA at 30 fps and interleaved signed 16-bit stereo at 48 kHz under `build/look`. The radio check writes mono at 48 kHz. Neither timing in the film nor the number of projected attackers proves sustained display throughput.
