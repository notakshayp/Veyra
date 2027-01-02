<p align="center"><img src="docs/icon.png" width="128" alt=""></p>
<h1 align="center">Veyra</h1>
<p align="center">A horde shooter on an island made of mathematics, with an optional body camera.<br>For Apple silicon Macs. Alone, or with up to three friends.</p>
<p align="center"><a href="https://github.com/notakshayp/Veyra/releases/latest"><b>Download for Mac</b></a> · <a href="docs/the-pale-shore.md">Guide</a> · <a href="docs/co-op-architecture.md">How co-op connects</a></p>

![Low sun over the headland, through the body camera](docs/sun.jpg)

You wake on the grass outside a bunker. The lab is under it, and its door has sealed behind you. You were too late: the whole island is infected. Red smoke goes up a long way off. Get to it, hold on until the helicopter comes, and get out. Where you wake and where the smoke stands are different every time. Nobody gets a second life.

![The infected closing in](docs/fight.jpg)

- **The island** is worked out by the game: mountains, rivers, caves, forests, weather, waves and the sound under your boots.
- **The infected** hear shots, call each other, climb, fall and come from every side. There are more of them when there are more of you.
- **The body camera** moves because a body does. The hands lead, the chest follows, and rounds go where the barrel points. Every part of it has a slider.
- **The runes** stop the world now and then and offer you three marks. Take one. Some of them join.
- **Co-op** for up to four, with voice, names and a scoreboard.

![Three marks burning in the air](docs/runes.jpg)

This is a violent game with a lot of blood by default. **Settings, Mission settings, Gore** turns it down.

## Install

You need a Mac with an M1 or newer and macOS 15 or newer.

1. [Download the latest `.dmg`](https://github.com/notakshayp/Veyra/releases/latest), open it and drag Veyra into Applications.
2. Open Veyra. macOS stops it the first time, because the app is not notarised by Apple.
3. Open **System Settings, Privacy & Security**, scroll down to Veyra and choose **Open Anyway**. You only do this once.

## Play · 0.66.0

[Release notes](docs/releases/0.66.0.md) · [Combat, solo balance and performance](docs/0.51-audit.md)

| Key | |
| --- | --- |
| W A S D, mouse | walk, look |
| Shift, Space | sprint, jump |
| C | move quietly |
| Click, right click, R | fire, aim, reload |
| 1–5, Q, or scroll | choose a gun, swap back, or cycle |
| E | strike, or break a grab |
| Mouse and click, or 1–3, when the runes appear | take a rune |
| [ / ] | previous / next camera position |
| N | body camera or clear view |
| L, H, O | headlight, frame rate, photo mode |
| Hold Tab in co-op | kills, damage and ping |
| X | bring out the flare pistol, or put it away. Click fires it where you point |
| Esc | menu |

To try upscaling, choose **Settings → Picture → Quality → Balanced**, then turn **MetalFX upscaling** on. The setting is saved. Press **H** to cycle to the full frame-rate display. **Picture drawn at** shows the world resolution. **MetalFX input** appears when the scaler is active. Menus and the HUD stay at window resolution.

Try **Settings → Picture → Camera position** while armed. Press **[** or **]** to compare 25 positions as you walk. **25 Port glass** is the default. It gives you a wide view with soft corners, a loose carry and brief autofocus shifts. Press **]** once from there for **01 Field chest**. **02 Original** restores the old camera framing. Views **17–24** follow the full character. Hold aim to return to the weapon sights. Camera position is saved separately from colour and body camera settings.

**Veyra 125** starts at 125° with body movement at 120%, free aim at 170% and weapon weight at 200%. Changing a lens preset preserves your handling. Use **Settings → Picture → Advanced camera → Reset the camera** to restore the full setup, including Port glass. **Recording overlay** in the same menu switches between Footage, Classic and Off. The overlay is part of the game image. It does not record or save video.

For higher resolution choose **Settings → Picture → Quality → Extreme**. This holds the world and gun at the window's pixel size up to a 4K pixel budget, even in combat. Expect lower frame rates. Balanced remains the default.

The opening fades from grainy monochrome to colour. **Settings → Picture → Noise reduction** reduces fine shimmer in the clear view. Press **N** to switch between the body camera and clear view. Choose **Settings → Picture → Bodycam preset** for eight looks. Night shift favours low light and Sprint 60 favours motion clarity. Existing camera settings carry over. **Advanced camera** has the same presets and a slider for everything else: field of view, fisheye, lens flare, shutter speed, exposure, grain, colour and more. **Copy my settings** puts your numbers on the clipboard.

**Settings, Art style** switches to a drawn, anime look. It is an early preview: rough, and slower than the realistic one.

![The anime preview](docs/anime.jpg)

### With friends

Choose **Host game** and send the short code to up to three friends. They choose **Join game** and type it. The mission starts when everybody is ready. Everybody needs the same version. Players connect directly to the host; a small [room service](rooms/README.md) only matches the code. Some routers refuse direct connections, and those players cannot join each other yet.

## Build

1. Install Apple's command line tools: `xcode-select --install`
2. Get the [Blood](https://github.com/anomalyco/blood/releases/tag/v0.0.19) compiler, version 0.0.19, and put it in your PATH or in `build/blood`.
3. Build the engine, the pinned Opus and libsodium, then the game.

```sh
sh rakt/build.sh
sh rakt/squad-deps.sh
sh rakt/app.sh "build/Veyra.app"
sh rakt/dmg.sh "build/Veyra.app"
```

The last line packs the installer. The app gets an ad hoc signature.

### Releases

[GitHub Actions](.github/workflows/build.yml) builds the game and its installer for every push to `main` and every pull request. To put out a new version, raise the version in `src/world.h` and the build number in `rakt/app.sh`, add `docs/releases/<version>.md` if there is news, and push to `main`. The release and its `.dmg` appear by themselves. A version that is already out is never replaced.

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
