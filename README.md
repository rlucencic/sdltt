# sdltt

An Atari TT030 emulator for Linux and macOS through SDL 3, with the
Falcon030 to follow. In development.

The machine is [esp32ste](https://github.com/rlucencic/esp32ste)'s core
built with its TT code (`ST_TT`), the 68030 with its MMU and FPU is
[esp32emu](https://github.com/rlucencic/esp32emu)'s Musashi, and the
window, sound, setup screen, web page and console are
[sdlemu](https://github.com/rlucencic/sdlemu)'s.

## What works

- A TT030: a 68030 at 32 MHz with the 68882, 2 to 10 MB of ST-RAM and up
  to 256 MB of TT-RAM, TOS 3.06 to its desktop.
- A real TT's speed: its memories' wait states and the 68030's caches,
  fitted to GEMBench's results from two real TTs.
- Every TT resolution, switchable from the desktop's Set Preferences as on
  a multisync monitor: ST Low, ST Medium, ST High, TT Low (320 × 480, 256
  colours), TT Medium (640 × 480, 16 colours) and TT High (1280 × 960,
  black and white).
- The data folder as hard disk C:, floppy images in A: and B:, ACSI and
  SCSI hard disk images.
- All four serial ports as TCP ports on 127.0.0.1: Modem 1 on 2330, Modem 2
  on 2331, Serial 2 on 2332, Serial 1 on 2333 (`nc 127.0.0.1 2330`).

Not yet: the Falcon (`TODO.md`).

## Building

Clone sdltt, esp32ste, esp32emu and sdlemu side by side, install sdlemu's
[desktop dependencies](https://github.com/rlucencic/sdlemu#building), then:

```sh
cmake -S . -B build -G Ninja && cmake --build build
build/sdltt --help
```

TOS 3.06 isn't included: put your image in the data folder's `tt/roms/`
as `tos306.img` (or `tos306de.img`).

## Licence

MIT (`LICENSE`), like the projects it builds on.
