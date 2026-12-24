# PS4 WebApp

A home screen for websites on a homebrew-enabled PS4 (GoldHEN). Pick a tile with
the controller and the site opens **full screen, with no browser bar**, like an
app. Sites live in a simple text file you can edit in the app or over FTP.

> Status: **0.1.0.** Opening sites full screen is confirmed on a console; the
> list at the end of this page is not checked yet. Please send
> `/data/ps4webapp/app.log` with any report.

## Two versions

- **0.1.0, the launcher** (this page, `src/`): opens sites in the PS4's own web
  view, `libSceWebBrowserDialog`. It works full screen on a console, but it is
  Sony's old engine: slow, some films play without sound, and Google serves its
  old page.
- **0.2.0, a browser with its own engine** (builds, not yet tried on a console, [`engine/`](engine/README.md)):
  WPE WebKit 2.54 with a JavaScript JIT, drawing on the GPU, from the open-source
  [OrbisWeb](https://github.com/iHaiDeeZ/OrbisWeb), with a tab screen that works
  like the PS4 browser's.

An earlier version of this page said that homebrew can have neither a JIT nor GPU
page rendering on the PS4. That was wrong: OrbisWeb does both.

## Controls

| Button | On a site tile | On "Add site" |
| --- | --- | --- |
| D-pad / left stick | Move | Move |
| Cross | Open full screen | Type an address |
| Square | Open in the PS4 Browser app instead | |
| Triangle | Toggle "browser bar" for this site | |
| L1 / R1 | Move the tile left / right | |
| Options (twice) | Remove the site | |
| Circle (twice) | Quit | Quit |

**Leaving a site:** the full-screen view has no close button. Hold **L3 + R3**
(press both sticks) for half a second to return to the launcher. If that doesn't
work on your console, use the PS button. (Whether the controller reaches the app
while the web view is open is one of the things to check: look for
`pad input reaches the app` in the log.) Sites set to "browser bar" open with
the PS4's own bar, which has a close button.

If the full-screen web view fails to open, the app tries the version with a bar,
then the PS4 Browser app.

## Your sites

`/data/ps4webapp/sites.txt`, one site per line:

```
# Name|address|flags
YouTube TV|https://www.youtube.com/tv
Twitch|https://www.twitch.tv
Home Assistant|http://192.168.1.20:8123|bar
```

`bar` opens that site with the browser bar. The file is created with a starter
list on first run.

## Build

GitHub Actions builds the PKG on every push to `main` (workflow
**Build PS4 package**; download the `PS4-WebApp-pkg` artifact). Install it with
GoldHEN's Package Installer.

Locally (Linux, clang/lld 18, CMake):

```sh
curl -fL https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz | tar xz -C /opt
export OO_PS4_TOOLCHAIN=/opt/OpenOrbis/PS4Toolchain
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$PWD/scripts/orbis.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
bash scripts/package.sh   # PkgTool.Core needs libssl1.1 on LD_LIBRARY_PATH
```

Title ID `WEBA00001`, content ID `IV0000-WEBA00001_00-PS4WEBAPP0000000`.
Version lives in `src/version.h` and `scripts/package.sh`.

## Not checked on a console yet

- L3 + R3 to close the web view.
- Opening a second site after closing the first. One other project saw the web
  view crash when opened twice; this app terminates and re-initialises it each
  time, but that's unconfirmed.
- The on-screen keyboard for "Add site" (UTF-16 buffers, as in Apollo Save Tool).

## License

GPL-3.0-only. The VideoOut setup follows
[steam-remote-play-ps4](https://github.com/Neyvoris/steam-remote-play-ps4);
`src/font8x8.h` is public domain.
