# Contributing to Veyra

Thank you for looking. Small, finished changes are the easiest to say yes to.

## Before a large change

Open an issue first and say what you would like to do. It saves you work if someone is already on it or if it pulls against the points below.

## What Veyra is trying to be

- As close to a photograph as we can get, judged while moving, not only in stills.
- Steady at 60 frames a second on a fanless MacBook Air. A beautiful thing that costs too much is not finished.
- Mostly made by the game itself. Models come in only where maths cannot do it, such as people and weapons.
- Restrained: sounds you do not tire of, no clutter on screen.
- The quiet walk stays quiet. Nothing from the fighting may show in it.

## Making a change

1. Build it as the [README](README.md) says.
2. Build the camera and look at your change:

   ```sh
   sh rakt/shot.sh
   build/shot-rakt build/look --size 1280x800 --shots coast,forest,beach
   ```

3. Run the checks:

   ```sh
   build/shot-rakt build/look --selftest --size 960x540
   ARMS=1 build/shot-rakt build/look --selftest --size 960x540   # weapons
   MAN=1 build/shot-rakt build/look --selftest --size 480x300    # the soldier
   FALLS=1 build/shot-rakt build/look --selftest --size 480x300  # the horde
   WAVES=1 build/shot-rakt build/look --selftest --size 480x300  # whole fights, played by a script
   sh validate.sh                                                # everything else, a few minutes
   ```

4. Open a pull request. Say what changed and why, add before and after pictures if it can be seen, and give the frame time if it draws anything.

## Style

- Look at the code around you and write like it. Comments say why, in plain words.
- Shaders must compile for both OpenGL and Metal: `sh shadercheck.sh` checks the first (it needs `glslc`), the build the second.
- Never test against someone's real saves.

## Models, sounds and other people's work

Only bring in work that may be used in a free and in a sold game: CC0, CC-BY or similar. Nothing marked NonCommercial or NoAI, nothing taken from other games. Add it to [CREDITS.md](CREDITS.md) in the same change, with the author, the link and the licence.

By contributing you agree that your code is released under the [MIT licence](LICENSE).
