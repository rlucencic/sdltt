# sdltt

An Atari TT030 and Falcon030 emulator for Linux, macOS and Windows through SDL 3.
In development.

The machine is [esp32ste](https://github.com/rlucencic/esp32ste)'s core
built with its TT and Falcon code (`ST_TT`), the 68030 with its MMU and FPU is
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
- The data folder as hard disk C:, floppy images in A: and B: (720 KB and
  1.44 MB disks: both machines have high-density drives), ACSI and SCSI
  hard disk images.
- The TT's VME bus with Riebl's LAN card (an Am7990 LANCE) on a NAT in
  user mode (192.0.2.0/24, the gateway 192.0.2.2 this computer; ports
  forwarded with `SDLTT_FORWARDS=<port>:<the TT's port>`): FreeMiNT's
  RIEBLTT.XIF finds it.
- All four serial ports and MIDI as TCP ports on 127.0.0.1: Modem 1 on
  2330, Modem 2 on 2331, Serial 2 on 2332, Serial 1 on 2333, MIDI on 2334
  (`nc 127.0.0.1 2330`). Or one of them as a SLIP link to the same kind of
  network (`SDLTT_SLIP=modem1`, `modem2`, `serial1` or `serial2`; the TT
  192.0.2.15, the gateway 192.0.2.2): STinG pings over it on the TT (with
  HSMODEM's drivers); the Falcon's Modem port is `modem2`.
- A Falcon030 (the setup screen's Model row): a 68030 at 16 MHz, 1, 4 or
  14 MB, TOS 4.04 or 4.02 to its desktop, on a VGA, RGB, TV or SM124
  monitor (the Monitor row). The Videl's modes all shown: 2, 4, 16 and 256
  colours and true colour, 320 or 640 wide, interlace, line doubling,
  overscan, the ST-compatible modes; the DSP56001 (TOS's DSP calls, its
  bootstrap, its interrupts); the sound matrix (DMA play and record, the
  DSP's serial port with the DMA handshake (MP2 players), the codec, the YM
  through the ADC, up to 49 kHz 16-bit stereo); two IDE hard
  disks and a SCSI one (the same images as the TT's ACSI and SCSI ones);
  the blitter, the SCC's Modem and LAN ports (2331, 2332); no FPU, as a
  stock Falcon, or a 68881 or 68882 in its socket (the FPU row; the TT a
  68881 or its 68882).
- A real Falcon's speed: its memory's wait states and the blitter's 16
  MHz, fitted to GEMBench's results from a real Falcon; the Videl's share
  of the bus in each video mode, fitted to CoreMark's (true colour costs
  the CPU 17%, as on the real one).
- Falcon software: 47 demos, games, trackers and system checks tried;
  most run, DSP demos among them (TODO.md lists those that don't yet).

## Building

Clone sdltt, esp32ste, esp32emu and sdlemu side by side, install sdlemu's
[desktop dependencies](https://github.com/rlucencic/sdlemu#building), then:

```sh
cmake -S . -B build -G Ninja && cmake --build build
build/sdltt --help
```

TOS isn't included: put your images in the data folder's `tt/roms/` as
`tos306.img` for the TT, `tos402.img` and `tos404.img` for the Falcon.

## Licence

MIT (`LICENSE`), like the projects it builds on.
