# PS4 WebApp

A home screen for websites on a homebrew-enabled PS4 (GoldHEN). Pick a tile with
the controller and the site opens **full screen, with no browser bar**, like an
app. Sites live in a simple text file you can edit in the app or over FTP.

> Status: **0.1.0, untested on a console.** It compiles and the PKG validates in
> CI, but nothing below has been confirmed on real hardware yet. Please send
> `/data/ps4webapp/app.log` with any report.

## Why a launcher and not a new browser

The PS4 browser is slow mainly because of the console, not because Sony forgot
the GPU:

- **JavaScript.** Modern sites are heavy JavaScript. Fast JS needs a JIT
  compiler, and homebrew can't allocate executable memory for one
  ([OrbisFox](https://github.com/Wkrotik/OrbisFox), a full Firefox engine port,
  reports the JIT gate returns `EPERM` on tested firmware). A homebrew browser
  would run JS in an interpreter, which is slower than Sony's browser.
- **GPU page rendering.** OrbisFox also renders pages on the CPU; nobody has a
  GPU (GNM) backend for a browser engine on PS4. Writing one is a very large
  project.
- **CPU.** The PS4's Jaguar cores are slow at the layout and style work that
  sites do on every scroll.

So a homegrown engine would be *slower*, not faster. This app uses the PS4's own
WebKit (the system web view, `libSceWebBrowserDialog`) and focuses on what a
launcher can fix:

- No browser UI and no tabs: just the page, full screen.
- The launcher frees its display memory while a site is open.
- One button per site, no typing addresses with the controller.
- Lighter versions of sites work much better: `youtube.com/tv` (the TV layout),
  `old.reddit.com`, `en.m.wikipedia.org`, mobile sites in general.

### The fast option (future)

For heavy web apps, the only way to get smooth results is to render the page on
a PC (real Chrome, real GPU) and stream it to the PS4 as video, which the PS4
decodes in hardware. That's the same pipeline as Steam Remote Play. You can try
it today with no new code: open a browser in Steam Big Picture on your PC and
play it through the Steam Remote Play PS4 client. A dedicated "stream a browser"
mode could be added to this app later.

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

## Untested on a console

- The full-screen web view (mode 2 of `SceWebBrowserDialogParam`) and whether it
  really hides the bar. The 328-byte parameter layout comes from other homebrew
  (PS4Mount, RommPS, HearBridge) that open the same dialog.
- L3 + R3 to close the web view.
- Opening a second site after closing the first. One other project saw the web
  view crash when opened twice; this app terminates and re-initialises it each
  time, but that's unconfirmed.
- The on-screen keyboard for "Add site" (UTF-16 buffers, as in Apollo Save Tool).
- Whether sites actually feel faster than in the Browser app. Expect "less
  clutter", not "a faster engine".

## License

GPL-3.0-only. The VideoOut setup follows
[steam-remote-play-ps4](https://github.com/Neyvoris/steam-remote-play-ps4);
`src/font8x8.h` is public domain.
