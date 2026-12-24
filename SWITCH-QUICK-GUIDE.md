# Switch quick guide - F-CryBD-NX

## Launching the game

1. Open **hbmenu in application mode** (hold **R** while launching any installed game), or use your HOME forwarder.
2. Launch **Blood Dragon**.
3. When the loading screen is visible, **hold Y** to open the settings menu, or do nothing to start the game. Y pressed
   before the loading screen appears may not be noticed.

## Startup menu

The menu is in English, French, German, Italian, Russian or Spanish, following the console language. Its text has strong
language, in the style of the game. Values are stored in `fcbd_menu.toml`.

The menu plays the game's main menu theme, read from your disc image. To change this, add these keys to `fcbd.toml`, above
`[input_p1]`: `fcbd_menu_musica = 60` is the volume (0 turns it off), `fcbd_menu_crt = false` turns the old-TV effect off.

### Graphics

- **FSR 1.0** and **RCAS sharpness**: upscaling and sharpening when the picture is drawn below screen size.
- **Anisotropy**: sharper ground textures at a distance.
- **Handheld mode** and **Docked**: separate resolutions. The docked ones, including 900p and 1080p, have not been checked.
- **Dynamic resolution**: lowers the resolution in heavy scenes. Not checked in heavy combat.
- **Frame limit**: 30 FPS or unlimited.

### Controls

- **Gyroscope**: off, while ZL is held, or always, with sensitivity and axis inversion.
- **Layout**: Xbox or Nintendo. With the Xbox layout, **Switch B confirms** and **Switch A cancels** in the game, and the
  button pictures match.
- **Dead zone**, **HD Rumble** and **Rumble strength**.

### Service

- **Game language**.
- **Update**: checks the `plv890/F-CryBD-NX` releases, verifies SHA-256 and keeps the old version as `fcbd.nro.prev`.
- **Back up saves**: copies them to `/switch/fcbd-nx/save-backups/`.
- **Clear shader cache**: deletes only the cache your console built. The files that come with the port stay.
- **Restore previous version**.

### Diagnostics

- **FPS counter**, **Telemetry** (written to the SD card), **Log** and **Crash reports**. Telemetry and the detailed log are off
  by default. Leave them off when you are not looking for a problem.

## Files

- Saves and profile: `/switch/fcbd-nx/fcbd/`
- Crash report: `/switch/fcbd-nx/logs/rex/rex_crash.log`
- Do not delete `fcbddk_shaders.dslib` and `shadercache_dksh.bin`.
