> Notes from version 0.12, kept because they explain how the island works. Keys, builds and some files have changed since; the [README](../README.md) is current.

# Veyra • Mac prototype 0.12.0

Veyra is an offline, first-person island walk for Apple silicon. The Mac target uses Objective-C++ with AppKit, C++17, OpenGL 4.1, GLSL, Core Animation and an AudioQueue. There is no sign-in, asset streaming service, music or game server. This build targets macOS 13 or later. The measured device was an M5 MacBook Air with 16 GB of unified memory.

## The view from the ridge

Open the map with **M**, click anywhere and choose **Teleport here** (or double-click). The ridge overlook and the caves are marked on it. Zoom in near the summit on the map to see the optional spur. The lookout follows the terrain on each island. Seed 7321 looks over the broken headland and islands in Mirror Tarn. Seed 42 looks out across an open glen. Try early morning, or wait for a passing front to clear. Valley mist drifts below the summit and gathers in sheltered ground.

Press **L** to switch the headlight on or off while walking, in the menu or in photo mode. Its wide spill stays near your feet. The centre fades out by 38 metres in clear air. Heavy mist, rain and submersion reduce its range. Open sky receives no lamp light. The lamp starts off when the game opens.

## Below the ridge

Veil Falls is marked on the map. A spring at the foot of the mountain feeds a stream that divides: one arm goes over the cliff, the other drops through a broken roof into a lake under the hill. Keep to the right bank to walk behind the water. From the great hall you can climb to a small opening on the hillside, or wade and swim on to a black lake, a low way and a crack that climbs back up.

Raven Hollow is marked on the map too: a slit in a basalt cliff. It forks at once into a squeeze and a tall rift. Both reach the nave, where a blade of sun gets in for about two hours around noon. Beyond it are a crawl, a quiet room and another way out to the meadow.

The hills above both caves can be walked. Take the lamp, **L**. A save made in a cave wakes in the cave.

## In the woods

Juniper Wood lies south-east of the tarn. Storms have opened gaps where seedlings, ferns and tall pink spikes move in. Elsewhere thin poles stand close together, or a few old giants keep the rest down. Fallen trees mostly lie the way the worst wind blows, and you can climb them. Near the tree line spruces are flagged by the wind. On a calm sunny day there may be a butterfly over the flowers, and rings where a fish has risen.

Ferns, wildflowers, weathered ground and drifting low cloud are procedural across the island. Small flocks circle over the tarn, headlands and ridges in daylight. The quiet walk has no story triggers, jump scares or enemies.

## First walk

Press Return, then use the mouse or arrow keys to look. Walk with WASD, hold Shift to run, hold Z to zoom, press V for continuous walking and S to stop. Esc opens the menu and releases the pointer. The green window button toggles fullscreen. Press R to save. The app also saves as you walk, on focus loss and on normal quit. The single local save is in `~/Library/Application Support/Veyra/walk.bin`.

Press M for the relief map. Press 1 through 6 to go straight to the headland, strand, tarn, wood, divide or lookout. N on the map cycles three related procedural variants. R on the map raises a random island: its seed draws the coast, the ranges, the inlets and the names, round the same tarn and caves; N then leads back to the exact spot you left. `approved` in `src/game.h` lists the seeds that passed every walking check. H steps through the performance display (off, simple, full), also in the menu. Changing island resets your position and updates the save. The geographic layout is shared. Major landmarks stay recognisable. To swim, choose 3 and keep moving forward into the lake, or choose 2 and turn right toward the sea. The switch from wading to swimming and back is automatic. To dive, look down and keep swimming forward. Look up to climb, or let go to float back up. Swimming is slower and footsteps stop. The island has a finite boundary.

For a ridge walk start at 5. Open M and follow the red route from The Divide towards the square. G on the map switches between an overview and 840 m around your position, with 20 m contours. The little orange dot indicates heading. M returns to play. The line is a suggestion from the terrain and tree positions. There is no automatic steering. Traverse diagonally across steep ground or walk around cliffs.

Press C for passing fronts, clear skies, low cloud, rain or sea mist. Allow several seconds for rain to develop and longer for the ground to dry. T moves time ahead by 90 minutes, Shift T reverses it, and P holds or resumes the 40-minute day. F cycles eight treatments including Field camera, Cinema and Camcorder. Use Shift Q for Light, Balanced or Fine. B toggles audio. H shows timing and coordinates.

Press Space to jump. Walk into a rock, log or stump below about two metres and you climb it. Camcorder, the last treatment under F, gives the picture the look of an old tape. It adds no text or frame.

Press O for photo mode. WASD moves the camera a few metres, E and Q raise and lower it, left and right choose a setting, up and down change it, Space toggles automatic focus and Return saves a PNG to Pictures/Veyra. Press O again to return to where you stood.

## What draws what

* `src/hollows.h` holds the plan of both caves and the way their rock breaks: along beds and joints for one, in basalt columns for the other. `src/rockmesh.h` turns that into triangles, footing and traced daylight. `src/nooks.h` decides what grows and lies on it.
* `src/vault.h` and `shaders/vault.frag` draw the rock. `src/falls.h` runs the stream, both falls and the pools, following each strand of water until it meets rock. `shaders/shaft.frag` lights the air.
* `src/echoes.h` is the sound of the caves. `src/life.h` holds dust, midges, falling leaves, drips, bats, butterflies, seed down and fish rings. `src/unease.h` keeps a few quiet oddities behind a single switch, `unease::on`.
* `src/flight.h` surveys the flight paths and `shaders/bird.vert` animates the wings.
* `src/basin.h` shapes Mirror Tarn. `src/outlook.h` chooses the overlook and traces its spur.
* `src/geology.h` erodes the mountains at launch. `shaders/land.frag` covers them.
* `src/plants.h` decides what has happened to each stand of trees: `standAt()` says how far it is a gap, a thicket or old growth, and `grow()` plants giants first and seedlings last.
* `src/boughs.h` grows twelve tree shapes and paints their needles and bark. `src/timber.h` draws them close, simplified, and as pictures baked at launch.
* `src/cover.h` and `src/coverdraw.h` plant grass, ferns, litter, logs, fallen trees, surface roots and boulders.
* Leaves, bark, grass and stones leave notes instead of colours, `leave()` in `shaders/common.glsl`, and `shaders/compose.frag` lights whatever ended up on top, once. The same notes tell `shaders/resolve.frag` how the wind has moved each blade.
* `src/sea.h` runs breaking waves, swash, foam and the view under water. `shaders/spray.vert` throws the spray.
* `shaders/sky.frag` marches through the clouds. `banks()` in `shaders/common.glsl` lays fog, sea mist and steam after rain.
* `src/light.h` holds the sun shadow cascades, contact shading and the temporal resolve that smooths edges and raises the picture to window size. On a hot machine the internal size drops a little and returns after a minute.
* `src/place.h` puts surf, wind and echoes where they belong around the head.
* `src/sunlight.h` carries the shadow of every ridge across the island. Distant trees are reliefs, baked at launch from sixteen sides with depth, in `src/timber.h` and `shaders/tree.frag`.
* `src/solid.h` turns nearby stones, logs and stumps into small height maps of their drawn shape. `src/walk.h` steps, climbs, stands and falls on them.
* The headlight is `torchOn()` and `torchHaze()` in `shaders/common.glsl`. The camcorder is `tape()` in `shaders/present.frag`.
* `src/ui.h`, `src/studio.h` and `src/photo.h` are the menu, map and photo mode.

## Build

Run `sh mac.sh` from this directory with the Apple developer command line tools and Python 3. This writes `build/Veyra.app` and makes a local ad hoc signature. The bundle is neither Developer ID signed nor notarized. The rendered glyph cache and all runtime resources are included. No network downloads are required.

## Verification



* `sh validate.sh` runs every check side by side in about two minutes. `hollowtest.cpp` walks ten cave passages both ways on each of the three islands.
* `./shot.sh build/caves --selftest` checks the interface, saves made in caves and 400 old saves. `--stress` watches memory. `--view name:x,z,yaw,pitch,hour,weather,cloud,rain,under,lamp` renders any spot, and reports invalid pixels.
* `--cuts 0,1,2` with `--time` compares shader variants in short turns, so a warming machine slows all alike. `LIFE=5` shows one kind of small life whatever the weather, and `LIFE=-5` paints it red.
* `fieldbook10.py` builds `build/Veyra-0.10-Fieldbook.html` from matched captures. `fieldbook09.py` and `fieldbook.py` still build the earlier ones.

* `./shot.sh build/ridge --shots overlook,inversion,spurMap,darkRidge,lampRidge,lampWood,lampRain` renders the ridge and headlight studies. The capture tool runs without the player save.
* `./shot.sh build/shots --shots forest,beach --bench` renders any scene and measures frame time without opening a window.
* `sh mac.sh build/Fieldtest.app "-DFIELD_TEST -DFIELD_LONG"` builds the development benchmark. Launch that app in a desktop session. It captures 18 frames as PPMs, runs four 399-frame samples, then walks for 5,400 more frames with changing weather and exits. Omit -DFIELD_LONG for just the short samples. Results append to build/runtime.log. Add -DFIELD_FINE to test Fine instead of Balanced. The field test ignores the player's save. It resets the exposure meter for hard cuts in the gallery. Normal play adapts over time.
* `excerpts.cpp` renders four stereo 48 kHz PCM examples. Run from the source directory after creating build. For the current mixes, build soundwalk.cpp with clang++ -I. -std=c++17 -O3, create build/v2/audio and run the binary with the argument after.
* The verification directory contains measurements from this laptop. The fieldbook records the iteration order and benchmark scope. Frame rates are measured in the application's update loop, independent of route simulation results. They do not measure panel scanout, battery drain or thermal stability.
* Build with `sh mac.sh build/reel/Fieldtest.app "-DFIELD_TEST -DFIELD_REEL"` to capture a 30-second scripted walk to raw RGB at half drawable width and height and signed 16-bit stereo at 48 kHz. The capture uses 30 simulation steps per second and synchronous reads. It is separate from frame timing.
* The 0.2 fieldbook compares the preceding photorealism pass with release captures and provides matched audio. See verification for the instrumented timings, the route simulation and the plant checks.

## Credits and limitations

Retain the recording and material credits in assets/field/credits.txt, assets/field/boots-credits.txt and assets/Surfaces.txt with any distribution. Terrain, tree geometry and the renderer are original. The island is finite. Small loose stones underground have no collision, and streams do not push the walker. Distant trees change detail. Surface ripples, foam, caustics, wet films and clouds are approximations. The water reflects one local plane at a time. No Windows build is included.

## Sound and music

Every small sound (steps on moss, sand, stone, snow, mud, forest floor and cave rock, landings, splashes, creaking trees, falling pebbles, the headlight, the map) has twenty takes, made while the island loads and dealt from a shuffled bag. `src/foley.h` holds them. The music in `src/music.h` comes and goes by itself; its volume has its own row in the menu. A dark layer waits silently beside the calm one and is raised with `music::dread(0..1)`.
