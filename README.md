# PS4 WebApp

A web browser with its own engine for a homebrew-enabled PS4 (GoldHEN). It opens
with your tabs on the screen, like the PS4's own browser, and shows pages with a
new WebKit instead of Sony's old one.

> Status: **0.2.0 runs on a console.** Please send the files in `/data/Wisp/logs`
> with any report, and your PS4's model and firmware.

## Download

**[PS4-WebApp-0.2.0.pkg](https://github.com/Neyvoris/Ps4-WebApp/releases/tag/v0.2.0)**
(658 MB). Copy it to a USB drive and install it with GoldHEN's Package Installer.
It takes the place of 0.1.0.

## What it is

The engine is [OrbisWeb](https://github.com/iHaiDeeZ/OrbisWeb) 1.10 by iHaiDeeZ:
WPE WebKit 2.54 with a JavaScript JIT, drawing on the PS4's GPU. This project adds
the tab screen; [`engine/`](engine/README.md) has the changes and the build.

## Controls

| Button | On the tab screen | On a page |
| --- | --- | --- |
| L2 / R2 | Previous / next tab (hold to run through them) | Show the tabs |
| Cross | Open the tab | Click |
| Square | Open the tab full screen | Full screen on / off (hold: open the link in a new tab) |
| Triangle | Open the tab and type an address | Type an address |
| Circle | Back to the page (hold for a second: close the tab) | Back |

The last card, with the plus, is a new tab. The other buttons are
[OrbisWeb's](https://github.com/iHaiDeeZ/OrbisWeb#readme). Settings, sign-ins and the
last tabs are kept in `/data/Wisp/`, the same folder as OrbisWeb's.

## 0.1.0, the launcher

The first version (`src/`) is a home screen for websites that opens them full screen
in the PS4's own web view, `libSceWebBrowserDialog`. That is Sony's old engine: slow,
some films play without sound, and Google serves its old page. Its sites live in a
text file; its log is `/data/ps4webapp/app.log`.

### Controls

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

### Your sites

`/data/ps4webapp/sites.txt`, one site per line:

```
# Name|address|flags
YouTube TV|https://www.youtube.com/tv
Twitch|https://www.twitch.tv
Home Assistant|http://192.168.1.20:8123|bar
```

`bar` opens that site with the browser bar. The file is created with a starter
list on first run.

### Build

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

### Not checked on a console yet

- L3 + R3 to close the web view.
- Opening a second site after closing the first. One other project saw the web
  view crash when opened twice; this app terminates and re-initialises it each
  time, but that's unconfirmed.
- The on-screen keyboard for "Add site" (UTF-16 buffers, as in Apollo Save Tool).

## License

GPL-3.0-only; the changes to OrbisWeb in `engine/patches` are GPL-2.0-or-later, as
OrbisWeb is. [`engine/CREDITS.txt`](engine/CREDITS.txt) names the engine's parts. In
0.1.0 the VideoOut setup follows
[steam-remote-play-ps4](https://github.com/Neyvoris/steam-remote-play-ps4), and
`src/font8x8.h` is public domain.
