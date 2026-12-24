# F-CryBD-NX

Version 0.1 (early preview)

An unofficial, non-commercial port of the Xbox 360 version of Far Cry 3: Blood Dragon to the Nintendo Switch, made by
static recompilation with [ReXGlue](https://github.com/rexglue/rexglue-sdk) and drawn with a deko3d renderer. It is not
an emulator. Not affiliated with or endorsed by Ubisoft or Nintendo. Far Cry is a trademark of Ubisoft.

**The game disc image is not included.** You need your own copy of the game.

## What to expect from this preview

This port was made in two or three evenings, on top of the work and experience from the Far Cry 3 and Far Cry 4 ports.
It was playable almost at once, but it has also been tested the least of the three, which is why it stays at version 0.1.
It has been run on one console, by its author. Please read the lists below before downloading.

Checked on the console, partly on earlier builds:

- This package, unzipped into a clean folder with only a disc image added: it starts and a new game begins.
- Starts directly from the disc image, loads a save, and plays the opening and the helicopter ride.
- The settings menu opens, saves, and the game uses the saved values.
- Handheld 720p, and 540p with FSR. The frame limiter (30 by default) and unlimited mode.
- Button pictures follow the Switch layout.
- The menu music, its opening animation and the old-TV effect.
- Startup: about 7 to 8 seconds from the loading screen to the first frame of the game, about 2 seconds after closing the menu.

Not checked yet:

- A long session on this exact build. So far it is about five minutes: a new game, the helicopter ride and the first ground
  section. The longest runs were about 20 minutes, on earlier builds.
- A full playthrough.
- Docked mode, including 900p and 1080p.
- Gyro aiming and rumble.
- Dynamic resolution in heavy combat.
- Stock or lower clocks, and any other console.

Known problems:

- Short freezes when the world is loaded from the SD card.
- Distant smoke may flicker.
- A few draws use shaders that are not in the library and are skipped.

## Performance

The numbers below come from one overclocked console: CPU 2399 MHz, GPU 1229 MHz, RAM 3000 MHz, handheld, 720p.

| | |
|---|---|
| Default 30 FPS limit, helicopter ride | holds about 30 |
| No limit, heaviest part of the helicopter ride | about 34, one run |

Lower clocks have not been measured with this build, and stock clocks will be slower. On the related Far Cry 3 port,
long runs at about 1228 MHz on the GPU crashed or hung on this same console while 1075 MHz passed, so the highest GPU
clock is not always the best one. Overclocking is at your own risk: it raises heat and battery drain.

## Screenshots

Captured on a Nintendo Switch (1280×720), release 0.1. The overlay is Status Monitor.

![Title screen](media/01-title-screen.jpg)

| | |
|---|---|
| ![Helicopter ride](media/02-helicopter-ride.jpg) | ![View of the island](media/03-island-view.jpg) |
| ![Firefight](media/04-firefight.jpg) | ![Base assault](media/05-base-assault.jpg) |

![Explosion](media/06-explosion.jpg)

## Download and install

Download from [F-CryBD-NX Releases](https://github.com/plv890/F-CryBD-NX/releases).
Keep the documented `switch/fcbd-nx/` SD paths unchanged.

1. Unzip the release package and copy its `switch` folder to the SD card root.
2. Place your own intact Xbox 360 `.iso` (any file name) beside `fcbd.nro`.
3. Launch hbmenu in **application mode** (commonly by holding **R** while launching a game), then select Blood Dragon.
   Do not use Album/applet mode.

```text
sdmc:/switch/fcbd-nx/
  fcbd.nro
  fcbd.toml
  fcbddk_shaders.dslib
  shadercache_dksh.bin
  Far Cry 3 - Blood Dragon.iso
```

### Startup menu and GitHub updates

- The loading screen checks `plv890/F-CryBD-NX` releases in the background. If a newer release exists, it shows a notice.
- Hold **Y** while the loading screen is visible to open the settings menu: graphics, controls, service and diagnostics.
- The updater checks SHA-256, keeps the previous version as `fcbd.nro.prev`, and does not touch `fcbd.toml` or your saves.
  Installing an update this way has not been tested yet: 0.1 is the first release.

Full installation details: [INSTALL.md](INSTALL.md). Controls and everyday tips: [SWITCH-QUICK-GUIDE.md](SWITCH-QUICK-GUIDE.md).
Change history: [CHANGELOG.md](CHANGELOG.md).

## Supported game

| | |
|---|---|
| Title ID | `584113BF` |
| Media ID | `1F79727E` |
| `default.xex` version | 0.0.0.2 |
| `default.xex` SHA-256 | `0f2916c0aaa5b5fc376cd82558f457dbb9c41e583bea16e843d9fa115922e35d` |

The game is read from the package inside the "Far Cry 3 - Blood Dragon (USA)" disc image. English, French, German,
Italian, Russian and Spanish are in it. Other editions are refused at startup. No title update is needed.

## Source code

| Folder | What it is |
|---|---|
| `app/` | the port: hooks, configuration, renderer glue |
| `sdk/` | modified ReXGlue SDK with the Switch layer, the deko3d renderer and the settings menu |
| `sdk/thirdparty/uam/` | modified shader compiler, see its `PATCHES.md` |
| `shaders/` | shader translation tools |
| `patches/`, `mesa/` | changes to third-party code |
| `tools/` | build and analysis tools |

This is the source the 0.1 release was built from, without what is made from the game. Not included:

- the game, the C++ generated from its executable (`app/generated/`) and its translated shaders: everyone makes them
  from their own copy (`tools/extract_iso.py`, `tools/codegen.ps1`, `shaders/`);
- unchanged third-party sources: `tools/fetch_thirdparty.py` fetches those of the SDK; put
  [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross) in `sdk/thirdparty/SPIRV-Cross`;
- the PGO profile of the release, and two Far Cry 3 files that this build compiles to nothing.

There is no step-by-step build guide yet, and a build from a clean checkout has not been verified. Comments mention
working notes (`docs/`, `work/`, `logs/`) that are not part of this repository. Internal names keep the `fc3` prefix of
the code base this port grew from.

## License and credits

GPL-3.0, see [LICENSE](LICENSE). Parts are under other licenses, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
Based on [F-Cry3-NX](https://github.com/plv890/F-Cry3-NX), [fc3-nx](https://github.com/barbaruiva25/fc3-nx) and the
projects listed there.
