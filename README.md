# F-CryBD-NX

Version v0.1 (pre-release)

An unofficial, non-commercial port of the Xbox 360 version of Far Cry 3: Blood Dragon to the Nintendo Switch, made by
static recompilation with [ReXGlue](https://github.com/rexglue/rexglue-sdk) and drawn with a deko3d renderer. It is not
an emulator. Not affiliated with or endorsed by Ubisoft or Nintendo. Far Cry is a trademark of Ubisoft.

**The game disc image is not included.** You need your own copy of the game.

## What to expect from this preview

This port was made in two or three evenings, on top of the work and experience from the Far Cry 3 and Far Cry 4 ports.
It was playable almost at once, but it has also been tested the least of the three, which is why it stays at version 0.1.
It has been run on one console, by its author. Please read the lists below before downloading.

Checked on the console, partly on earlier builds:

- Starts directly from the disc image, loads a save, and plays the opening and the helicopter ride.
- The settings menu opens, saves, and the game uses the saved values.
- Handheld 720p, and 540p with FSR. The frame limiter (30 by default) and unlimited mode.
- Button pictures follow the Switch layout.
- The menu music, its opening animation and the old-TV effect.
- Startup: about 7 to 8 seconds from the loading screen to the first frame of the game, about 2 seconds after closing the menu.

Not checked yet:

- A long session on this exact build. It was started seven times on the console and reached the game every time, but each run
  was under a minute. The longest runs were about 20 minutes, on earlier builds.
- A full playthrough.
- Installing this package on a clean SD card folder.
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

<!-- Put the pictures in media/ and list them here. -->
Screenshots will be added before the release.

## Download and install

Download from [F-CryBD-NX Releases](https://github.com/plv890/F-CryBD-NX/releases) (once published).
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
  Updating through it has not been tested yet, because there is no published release to update from.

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

## License and credits

GPL-3.0, see [LICENSE](LICENSE). Parts are under other licenses, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
Based on [F-Cry3-NX](https://github.com/plv890/F-Cry3-NX), [fc3-nx](https://github.com/barbaruiva25/fc3-nx) and the
projects listed there.
