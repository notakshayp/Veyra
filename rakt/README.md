# Veyra on RAKT

The whole game drawn by RAKT on Metal: island, water, caves, menus, map and photo mode. The app does not link OpenGL.

- `shaders/` is the only source of the look. `metalize.py` translates all 57 programs to `build/veyra.metal`. Edit the GLSL, never the output.
- `gl.h` records the renderer's draw calls as a list of words. `src/render.h` and its neighbours are almost unchanged.
- `veyra/stage.blood` runs the list: RAKT opens the device, queue and window surface, encodes, submits, presents and times each frame.
- `kit/` is the unmodified RAKT consumer kit; `kit/REVISION` names the commit.
- Movement and crowd spacing rules run in Blood. World generation, animation, collision and sound are still C++.

## Build and check

    sh rakt/build.sh                 # Blood checks, tests and library (Blood 0.0.19 in PATH or build/blood)
    sh rakt/app.sh "build/Veyra RAKT.app"
    sh rakt/shot.sh                  # test cameras: build/shot-gl and build/shot-rakt
    sh rakt/compare.sh OUT beach,lake falls,forest

`build/shot-rakt OUT --size 2560x1536 --bench` times four routes; `PASSES=1` adds GPU time per pass.

    sh rakt/dmg.sh                   # build/Veyra-VERSION.dmg to hand to friends

## Three things worth knowing

- The window is fed by a `CAMetalDisplayLink`, one frame ahead. Asking the layer for drawables on an ordinary display link kept three finished pictures waiting: 60 a second, but 66 to 82 ms from input to screen instead of 50 to 67.

- Repeating textures take whole turns off their coordinates in the shader. Far from the island's centre the sampler otherwise loses the bits it blends with, and gravel turns blocky.
- Picture textures turn off Metal's lossless compression. It made reads of fine noise slow: 15.0 against 11.5 ms a frame on the headland.
