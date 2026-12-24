# The browser with its own engine

PS4 WebApp 0.2.0 is [OrbisWeb](https://github.com/iHaiDeeZ/OrbisWeb) 1.10 by iHaiDeeZ
(GPL-2.0-or-later) with a different way around its tabs. The engine is WPE WebKit
2.54.2 with JavaScriptCore's JIT, drawing on the GPU through Mesa (Zink on RADV),
with GStreamer and FFmpeg for sound and video. Nothing of Sony's browser is used.

> Status: in progress. **Not run on a console yet.**

## Controls

The app starts with the open tabs as cards, as the PS4's own browser shows its windows.

| Button | On the cards | On a page |
| --- | --- | --- |
| L2 / R2 | Previous / next tab (hold to run through them) | Show the cards |
| Cross | Open the tab | Click |
| Square | Open the tab full screen | Full screen on / off (hold: open the link in a new tab) |
| Triangle | Open the tab and type an address | Type an address |
| Circle | Back to the page (hold for a second: close the tab) | Back |

The last card, with the plus, is a new tab. The other buttons are OrbisWeb's
([its README](https://github.com/iHaiDeeZ/OrbisWeb#readme)). Settings, sign-ins and
the last tabs are in `/data/Wisp/`, the same folder as OrbisWeb's.

## What is here

| Path | What |
| --- | --- |
| `UPSTREAM` | the OrbisWeb commit everything starts from |
| `patches/` | our changes to it: the tab screen, and building the UI alone |
| `ci/` | the build: `tools.sh`, `libraries.sh`, `webkit.sh`, `app.sh`; `sources.txt` has every download |
| `ci/local.sh` | all of it on one's own machine (Ubuntu 24.04, WSL 2 too; about 60 GB free) |
| `CREDITS.txt` | goes into the package |

## Build

The workflow **Build browser with its own engine** does it on GitHub: the libraries,
then WebKit (hours the first time, kept in the cache afterwards), then the package.

On one's own machine, Ubuntu 24.04 or WSL 2 with it: `ci/local.sh [folder for the result]`.
On an i7-12700KF with 8 threads for WSL the first build took about 40 minutes, 25 of them
WebKit; after a change to the UI alone it takes one or two.

Only the UI process (`eboot.bin`) is built from source. The web and network
processes and the data are taken unchanged out of OrbisWeb's v1.10 package, whose
SHA-256 is in `ci/sources.txt`. WebKit is compiled with the same version, patches and
options as that release, because the processes must agree on the messages they send
each other.

The tab screen can be drawn and checked on a PC: `tests/overview/run.sh` in the
patched OrbisWeb tree.

## License

The patches are GPL-2.0-or-later, as OrbisWeb. `CREDITS.txt` names the rest.
