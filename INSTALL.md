# Installation

1. Unzip `F-CryBD-NX-v0.1.zip` and copy its `switch` folder to the root of the SD card.
2. Put your own intact disc image (any `.iso` file name) beside `fcbd.nro`. It is about 7.3 GB in one file, so the card
   must be exFAT: FAT32 cannot hold it. Keep one image in the folder.
3. Start hbmenu in application mode with full memory (commonly by holding **R** while launching a game from HOME) and
   choose Blood Dragon. Album/applet mode does not have enough memory.

```text
sdmc:/switch/fcbd-nx/
  fcbd.nro
  fcbd.toml
  fcbddk_shaders.dslib
  shadercache_dksh.bin
  <your disc image>.iso
```

The four port files belong together. Do not mix them with files from another version.

## Settings

When the loading screen is visible, hold **Y** to open the settings menu. Pressing Y earlier may not be noticed. The menu
follows the console language (English, French, German, Italian, Russian or Spanish) and stores its values in `fcbd_menu.toml`,
which takes priority over `fcbd.toml`. Delete `fcbd_menu.toml` to return to the defaults.

The menu can also check GitHub for a new version and install it. An update
replaces `fcbd.nro` and, if they changed, `fcbddk_shaders.dslib` and `shadercache_dksh.bin`: all of them or none. The files it
replaces are kept as `.prev`, and "Restore previous version" brings them back. It does not touch `fcbd.toml` or your saves.

## If something goes wrong

- Keep `log_network = "127.0.0.1:28773"` in `fcbd.toml`. It sends nothing off the console. The related Far Cry 3 port needs
  a value there to start its network code.
- Back up `sdmc:/switch/fcbd-nx/fcbd/` before replacing files: it holds your saves.
- The game's executable must match this one: title `584113BF`, media `1F79727E`, version 0.0.0.2.

## Port files (SHA-256)

```text
e85139a450b75bfdca26e21bb6d1b55bfd32955e81b9c49c681ed77f35820d6d  switch/fcbd-nx/fcbd.nro
16722c5ebedca5cffac6b92f6a78f9d45a412d78bad7028175f794eef7504939  switch/fcbd-nx/fcbd.toml
4e18d8a41fee80195c4c8c5db2733d5a89551da23e51a804eb635e35cb272f97  switch/fcbd-nx/fcbddk_shaders.dslib
2c2b956031763bd7f874ce4929c75d8393e401e4dcedae20cff56680b2c313c8  switch/fcbd-nx/shadercache_dksh.bin
```
