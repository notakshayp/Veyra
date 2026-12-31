# Veyra

An island made of mathematics, drawn as close to a photograph as we can get it, for Apple silicon Macs. Walk it in peace, or take out a rifle.

![The view from the ridge](docs/overlook.jpg)

Mountains, rivers, caves, forests, weather, waves and the sound under your boots are all worked out by the game. New game draws a whole new island every time. In [The Pale Shore](docs/the-pale-shore.md), six weapons lie on the beach at dusk. A commander on a failing radio points you towards the only light on the island. A shot carries through the trees. Everything that hears it starts looking for you.

![The soldier](docs/soldier.jpg)

## Play · 0.40.0

Choose **Play co-op** for a private game of The Pale Shore with up to three friends. The host runs the game. See the [connection diagram](docs/co-op-architecture.md) and the [co-op guide](docs/the-pale-shore.md#private-co-op) for invite codes, voice controls and connection limits.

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
| E | take the weapon you are looking at, strike, or break a grab |
| Click, right click, R | fire, aim, reload |
| 1–6, Q, or scroll | choose a gun, swap back, or cycle |
| mouse and click, or 1–3, during a vision | take a mark |
| Play co-op → Your name | set the name your squad sees |
| Hold Tab in co-op | show the squad, kills, damage and ping to the host |
| Esc → Mission settings | adjust the five audio levels, gore and subtitle size |

## Build

1. Install Apple's command line tools: `xcode-select --install`
2. Get the [Blood](https://github.com/anomalyco/blood) compiler, version 0.0.19, and put it in your PATH or in `build/blood`.
3. Build the engine, the pinned Opus and libsodium dependencies, then the game.

```sh
sh rakt/build.sh
sh rakt/squad-deps.sh
sh rakt/app.sh "build/Veyra.app"
```

The app uses an ad hoc signature for local testing.

## How it is put together

| Where | What |
| --- | --- |
| `src/` | the game, C++17: land, plants, water, caves, walking, sound, menus |
| `src/armed/` | the weapons and the soldier |
| `src/horde/` | the zombies: bodies, crowd, falls, waves |
| `src/raid/` | The Pale Shore: the mission, the field cards and what they do |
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
