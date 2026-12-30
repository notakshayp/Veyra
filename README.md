# Veyra

An island made of mathematics, drawn as close to a photograph as we can get it, for Apple silicon Macs. Walk it in peace, or take out a rifle.

![The view from the ridge](docs/overlook.jpg)

Mountains, rivers, caves, forests, weather, waves and the sound under your boots are all worked out by the game. New game draws a whole new island every time. A soldier with a rifle and a pistol is there if you want him. So is the horde: waves of the dead that run, climb, swim and close in, up to 280 at once.

![The soldier](docs/soldier.jpg)

## Play

You need a Mac with an M1 or newer and macOS 15 or newer. There is no ready-made download here yet: build it as below.

| Key | |
| --- | --- |
| W A S D, mouse | walk, look |
| Shift, Space | run, jump |
| M | map: click anywhere to go there |
| O | photo mode |
| L, H, Esc | headlight, frame rate, menu |
| G | weapons out or away |
| Esc, then The Pale Shore | the story: land, arm yourself, follow the red light, break the stone |
| E, at the wall of weapons | take the one you look at |
| Click, right click, R | fire, aim, reload |
| 1, 2 or scroll, E | rifle or pistol, strike |

## Build

1. Install Apple's command line tools: `xcode-select --install`
2. Get the [Blood](https://github.com/anomalyco/blood) compiler, version 0.0.19, and put it in your PATH or in `build/blood`.
3. Build the engine library once, then the game:

```sh
sh rakt/build.sh
sh rakt/app.sh "build/Veyra RAKT.app"
```

It takes about a minute. The app is signed only for your own Mac.

## How it is put together

| Where | What |
| --- | --- |
| `src/` | the game, C++17: land, plants, water, caves, walking, sound, menus |
| `src/armed/` | the weapons and the soldier |
| `src/horde/` | the zombies: bodies, crowd, falls, waves |
| `shaders/` | everything the graphics chip does, in GLSL |
| `rakt/` | the engine side: runs those shaders on Metal through [RAKT](https://github.com/notakshayp/rakt) |
| `veyra/` | the parts written in Blood |
| `tools/armed/` | turn downloaded models and recorded movement into game files |
| `shot.mm` | a camera without a window: pictures, tests and timing |

[docs/walk-notes.md](docs/walk-notes.md) goes deeper into how the island works.

## Help out

Yes, please. Start with [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence

The code is [MIT](LICENSE). Models, movement and sounds belong to the people named in [CREDITS.md](CREDITS.md), under their own licences. Keep those credits with every copy.
