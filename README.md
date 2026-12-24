<h1 align="center">sdltt</h1>

<p align="center">
  <b>An Atari TT030 or Falcon030 in an SDL 3 window on Linux or macOS.</b><br>
  68030 with its MMU, TOS 3.06 and 4.04, every TT and Videl mode, the Falcon's DSP56001, floppies, hard disk images, serial ports and a LAN card.
</p>

<p align="center">
  <img alt="Raspberry Pi 5" src="https://img.shields.io/badge/Raspberry%20Pi-5-c51a4a">
  <img alt="Linux arm64 and amd64" src="https://img.shields.io/badge/Linux-arm64%20%7C%20amd64-333">
  <img alt="macOS arm64" src="https://img.shields.io/badge/macOS-arm64-333">
  <img alt="SDL 3" src="https://img.shields.io/badge/SDL-3-1d4ed8">
  <img alt="68030" src="https://img.shields.io/badge/CPU-Musashi%2068030-555">
  <img alt="DSP56001" src="https://img.shields.io/badge/DSP-56001-555">
  <img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <b>Work in progress:</b> not everything has been tested, and games and demos may or may not
  work satisfactorily.
</p>

<p align="center">
  <img alt="The TT's GEM desktop in TT Medium (640 x 480, 16 colours) with drive C: open: the data folder's folders" src="docs/images/tt.png" width="49%">
  <img alt="The Falcon's GEM desktop at 640 x 480 in 16 colours with TOS 4.04's Set Video dialog open" src="docs/images/falcon.png" width="49%">
  <br>
  <sub>The TT with TOS 3.06 in TT Medium, drive C: (the data folder) open, and the Falcon with TOS 4.04 at 640 × 480 on VGA, its Set Video dialog open.</sub>
</p>

sdltt runs the Atari TT030 and Falcon030 on 64-bit Linux (arm64 and amd64) and Apple Silicon
macOS. SDL 3 provides the window, sound and input. The machines are
[esp32ste](https://github.com/rlucencic/esp32ste)'s platform-independent core built with its TT
and Falcon code, the 68030 with its MMU and FPU and the DSP56001 are
[esp32emu](https://github.com/rlucencic/esp32emu)'s, and the window, the setup screen, sound, the
host's keyboard and mouse, a web page on your network and a console are
[sdlemu](https://github.com/rlucencic/sdlemu)'s, the family's desktop runtime.

It belongs to the SDL desktop family of the ESP32 emulators:
[sdlste](https://github.com/rlucencic/sdlste) (Atari ST, STE, Mega STE),
[sdlzx](https://github.com/rlucencic/sdlzx) (ZX Spectrum),
[sdlcpc](https://github.com/rlucencic/sdlcpc) (Amstrad CPC),
[sdlcbm](https://github.com/rlucencic/sdlcbm) (Commodore 64 and 128),
[sdlcoco](https://github.com/rlucencic/sdlcoco) (Tandy Color Computer 2 and 3),
[sdlgs](https://github.com/rlucencic/sdlgs) (Apple IIGS),
[sdlmsx](https://github.com/rlucencic/sdlmsx) (MSX1 and MSX2),
[sdlxl](https://github.com/rlucencic/sdlxl) (Atari 800XL and 130XE),
[sdlpc](https://github.com/rlucencic/sdlpc) (IBM PC/XT and PC/AT),
[sdlmac](https://github.com/rlucencic/sdlmac) (Macintosh Plus, SE, Classic),
[sdlmac2](https://github.com/rlucencic/sdlmac2) (Macintosh LC and II),
[sdlmac3](https://github.com/rlucencic/sdlmac3) (Macintosh LC II and LC III),
[sdlarc](https://github.com/rlucencic/sdlarc) (Acorn Archimedes),
[sdlami](https://github.com/rlucencic/sdlami) (Amiga 500, 2000, 600, 1200),
[sdlql](https://github.com/rlucencic/sdlql) (Sinclair QL),
[sdlelectron](https://github.com/rlucencic/sdlelectron) (Acorn Electron),
[sdloric](https://github.com/rlucencic/sdloric) (Oric Atmos),
[sdlcoupe](https://github.com/rlucencic/sdlcoupe) (SAM Coupé),
[sdlpcw](https://github.com/rlucencic/sdlpcw) (Amstrad PCW),
[sdlsun](https://github.com/rlucencic/sdlsun) (Sun SPARCstation 1, under way),
[sdlsgi](https://github.com/rlucencic/sdlsgi) (SGI IRIS Indigo, under way).

## Features

**The TT030**
- 68030 ([Musashi](https://github.com/kstenerud/Musashi) core) at **32 MHz** with its MMU and
  a 68882 (or a 68881), TOS 3.06, 2 to 10 MB of ST-RAM and none to 256 MB of TT-RAM
- **Every TT resolution** on one screen, like a multisync monitor: ST Low, Medium and High,
  TT Low (320 × 480, 256 colours), TT Medium (640 × 480, 16 colours) and TT High
  (1280 × 960, black and white); Set Preferences offers all six, and the last one is remembered.
  Or Atari's TTM 194 monochrome monitor (the Monitor row): TT High alone, as a real TT with
  one; Atari System V's X server needs it
- A real TT's speed: its memories' wait states and the 68030's caches, fitted to GEMBench's
  results from two real TTs
- Both MFPs, the SCC, the MC146818 clock with its NVRAM (both kept between runs), the SCSI
  controller and its DMA, the SCC's DMA
- **VME LAN card**: Riebl's card (an Am7990 LANCE) on a network of its own in user mode
  (the TT 192.0.2.15, the gateway 192.0.2.2 this computer, by DHCP too; a TT set up for
  10.0.2.15, Hatari's and QEMU's address, gets 10.0.2.2 instead), as FreeMiNT's driver,
  NetBSD's and Atari System V's find it

**The Falcon030**
- 68030 at **16 MHz**, TOS 4.04 or 4.02, 1, 4 or 14 MB; no FPU as a stock Falcon, or a
  68881 or 68882 in its socket
- **The Videl's modes**: 2, 4, 16 and 256 colours and true colour, 320 or 640 wide,
  interlace, line doubling, overscan and the ST-compatible modes, on a VGA, RGB, TV or SM124
  monitor; colours changed line by line
- **DSP56001**: TOS's DSP calls, its bootstrap and interrupts, demos that use it
- **The sound matrix**: DMA play and record, the DSP's serial port (with the handshake MP2
  players use), the codec and the YM2149 through it, up to 49 kHz 16-bit stereo
- The blitter at 16 MHz, IDE and SCSI hard disks, the SCC's Modem and LAN ports
- A real Falcon's speed: fitted to GEMBench's results from a real Falcon, and the Videl's
  share of the bus in each mode to CoreMark's (true colour costs the CPU 17%, as on the real one)

**Disks**
- **Hard disk C:** the data folder, at file level: copy programs into it, no disk image or
  driver needed; TOS boots from it and runs its AUTO folder
- **Floppy drives A: and B:** `.ST`, `.MSA` and `.STX` (Pasti) images, 720 KB and 1.44 MB
  (both machines have high-density drives)
- **Hard disk images**: the TT's ACSI and SCSI, the Falcon's IDE and SCSI (an image moves
  bus when you change the model); new ones bootable with AHDI 6.061 when its image is there
- **New blank disks** from the setup screen

**Around it**
- **A window** of its own, its size a whole number of times the machine's picture (the View
  menu: 1×, 2×, 4×, 8×), full screen with Ctrl+Alt+F; on macOS the window's menus are on the
  Mac's menu bar
- **Setup screen** in the window, first thing at start and any time with Ctrl+Alt+M: the model,
  TOS, ST-RAM, TT-RAM, the monitor (the TT's multisync or TTM 194, the Falcon's four), the FPU,
  the floppy's timing, the sound's volume, the drives and their images (insert, eject, new
  blank ones), Start / Back / Restart, Reset
- **The host's keyboard and mouse**: keys by position; a click in the window gives the mouse to
  the machine, Ctrl+Alt+G takes it back (Ctrl+Cmd on macOS)
- **Serial ports and MIDI as TCP ports** on 127.0.0.1: Modem 1 on 2330, Modem 2 on 2331,
  Serial 2 on 2332, Serial 1 on 2333 (the TT's), MIDI on 2334; or one of them as a SLIP link
  to the same network as the LAN card (`SDLTT_SLIP=modem1`): STinG pings over it
- **Web page** at `http://<this computer>:8080/`: drop images (or ZIP files) onto it, insert
  them, make blank ones, and watch the machine and its drives live
- **Sound** through SDL, the machine paced by the clock
- **Console** on the terminal and on `127.0.0.1:6400`: keys, typing, the mouse, drives, screenshots

<p align="center">
  <img src="docs/images/setup.png" width="80%" alt="The setup screen in the window: the Falcon's choices, the sound, Disks and Start">
  <br><sub>The setup screen in the window, before the Falcon starts</sub>
</p>

## Getting started

### 1. What you need

- 64-bit Linux (including Raspberry Pi 5) or Apple Silicon macOS with SDL 3.4 or newer. See
  [desktop build dependencies](https://github.com/rlucencic/sdlemu#building).
- [esp32emu](https://github.com/rlucencic/esp32emu), [sdlemu](https://github.com/rlucencic/sdlemu)
  and [esp32ste](https://github.com/rlucencic/esp32ste), cloned next to this project
- The ROMs (below)

### 2. Build

```sh
git clone https://github.com/rlucencic/esp32emu.git
git clone https://github.com/rlucencic/sdlemu.git
git clone https://github.com/rlucencic/esp32ste.git
git clone https://github.com/rlucencic/sdltt.git && cd sdltt
cmake -S . -B build -G Ninja && cmake --build build
```

### 3. ROMs

The TOS images in the data folder's `tt/roms/` (`~/sdlemu/tt/roms`): `tos306.img` for the TT,
`tos402.img` and `tos404.img` for the Falcon. Optionally `ahdi.img`, an AHDI 6.061 disk,
which new hard disk images are made from so that they boot. Not part of this repository.

### 4. First start

1. `build/sdltt`: the setup screen opens in a window.
2. Choose the TT030 or the Falcon030 and click **Start**.
3. Put images into `~/sdlemu/tt/` (floppies `.ST`, `.MSA`, `.STX`; hard disks `.IMG`, `.HD`),
   drop them on the window or the web page, and insert them on the setup screen's **Disks** page.

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Ctrl+Alt+M (the machine waits meanwhile) |
| Full screen | Ctrl+Alt+F |
| Give the mouse to the machine, take it back | A click in the window; Ctrl+Alt+G |
| Run as fast as it goes (warp) | Ctrl+Alt+W, again for real speed |
| Take a screenshot | Ctrl+Alt+S (into `~/sdlemu/screenshots`), or the console's `s` |
| Insert an image | The setup screen's **Disks** page, drop it on the window or the web page, or name it on the command line: `build/sdltt game.st` |
| Start straight into the machine | `build/sdltt -S`, with the setup screen's rows as `--choice`: `build/sdltt -S --choice Model=Falcon030 --choice Monitor=RGB` |
| Change the resolution | The desktop's **Set Preferences** on the TT, **Set Video** on the Falcon |
| Use a hard disk image | Insert it on the **Disks** page and reset: on the TT into **ACSI 0** or **SCSI 0**, on the Falcon into **IDE 0** or **SCSI 0**. With a driver on it (AHDI, for one) TOS boots from it, its partitions are C: onward and `~/sdlemu` the next letter |
| Use programs from this computer | Copy them anywhere into `~/sdlemu`: it's drive C: |
| Talk to a serial port | `nc 127.0.0.1 2330` (Modem 1) |
| Reach the TT's network from outside | `SDLTT_FORWARDS=<port>:<the TT's port>[,...]`; telnet into Atari System V: `SDLTT_FORWARDS=2337:23`, then `telnet 127.0.0.1 2337` |
| Run Atari System V or NetBSD | Their disk image in **SCSI 0**, 10 MB of ST-RAM, 16 MB of TT-RAM or more; System V's loader waits at `Boot:` for Return (its first boot builds a kernel for the machine and starts again); `root`, no password |
| Run X on them | The Monitor row's **TTM 194 monochrome** (TT High; or `--choice "Monitor=TTM 194"`): System V's xdm login comes up at boot (its session is mwm: click the background for its menu, New Window for an xterm); NetBSD's `startx` gives twm and xterms. On the multisync monitor System V's X server can't start (xdm retries it every second, and keys typed at the console meanwhile go to it). NetBSD's runs there in TT Medium's 16 colours once its config allows it. The image's `/usr/X11R6/lib/X11/XF86Config` is set up for the monochrome monitor alone, and X crashes on a colour one as it would on a real TT. Uncomment its `Depth 4` Display subsection and add `DefaultColorDepth 1` to the Screen section; then `startx -- -bpp 4` starts X on the multisync monitor and plain `startx` on the TTM 194. To have plain `startx` pick by itself, make `/etc/X11/xinit/xserverrc` executable with the two lines `grep -q "grfcc0 at grfbus0: width 1280" /var/run/dmesg.boot && exec X "$@"` and `exec X -bpp 4 "$@"` |

Images live in `~/sdlemu/tt/`, settings in `~/.config/sdlemu/settings.ini`; the inserted
images are remembered across starts. `build/sdltt --help` lists the options.

## How it works

```mermaid
flowchart LR
  subgraph emu [Emulation thread]
    EMU["Emulation<br>68030 · MFPs · SCC · TT shifter or Videl<br>DSP56001 · sound matrix · blitter<br>WD1772 · SCSI · IDE · YM2149 · IKBD"]
  end
  subgraph main [Main thread]
    WIN["Window · setup screen<br>SDL 3"]
  end
  subgraph others [Other threads]
    WEB[Web page :8080]
    CON[Console :6400]
  end
  EMU -- picture --> WIN
  EMU -- sound --> SND[SDL audio]
  WIN -- keys · mouse --> EMU
  EMU <--> SER["Serial ports · MIDI<br>127.0.0.1:2330-2334"]
  EMU <--> NET["LAN card's network<br>(user mode NAT)"]
  DATA[("~/sdlemu<br>tt · tt/roms")]
  EMU <--> DATA
  WEB <--> DATA
```

- **[esp32ste](https://github.com/rlucencic/esp32ste)'s `components/atari_st`**: the machines,
  platform independent, built with `ST_TT` (its TT and Falcon code: `tt.c`, `falcon.c`,
  `falcon_dsp.c`, `falcon_snd.c`, ...); the same core is the STE on the ESP32 boards.
- **`src/`**: the glue: memory, ROMs, settings, keyboard map, drives, serial ports, the LAN
  card's network and the web page's status.
- **[sdlemu](https://github.com/rlucencic/sdlemu)**: the window, the setup screen, sound,
  input, the web page, the console, the data folder and the settings.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the CPU (Musashi as a 68030 with its
  MMU and FPU), the DSP56001, the Z8530 SCC, the Am7990 LANCE, the SCSI disks and the network.

## Development

```sh
../sdlemu/tools/pi.sh sdltt build        # from another computer: sync to the Pi, build there
../sdlemu/tools/pi.sh sdltt run          # its window on this computer (ssh -C -Y)
../sdlemu/tools/pi.sh sdltt headless     # no window: drive it through the console
../sdlemu/tools/console.sh i 's /tmp/shot.png'
```

The machine's own checks run in esp32ste's host build (`make -C
../esp32ste/components/atari_st/host tt`). `CLAUDE.md` has the details: the layout, the
settings, the checks; esp32ste's own `CLAUDE.md` has the machines'. `TODO.md` lists what's done
and what's next.

## Limitations

- Checked mostly headless, through the console and screenshots: both machines to their
  desktops at full speed, every resolution, the disks, the serial ports, MIDI, the LAN card,
  FreeMiNT with XaAES, and a survey of Falcon demos, games and trackers and TT applications.
  Less by hand in the window, with the sound heard.
- Some Falcon programs don't run yet or differ from a real Falcon (`TODO.md`).
- Not there: the Falcon's DSP port connector and external sound input, the handshake from the
  DSP's transmit to DMA record, the Videl's bursts within a line.
- Over X forwarding (`ssh -Y`) every changed picture crosses the network: fine for the
  desktop, not for demos.

## Credits

- [Musashi](https://github.com/kstenerud/Musashi) by Karl Stenerud (MIT
  licence), via Matt Evans' [fork](https://github.com/evansm7/Musashi) for
  embedded use
- The Atari community's documentation of the hardware, and
  [Hatari](https://www.hatari-emu.org) as the reference for how it behaves
- [SDL](https://libsdl.org) 3 for the window, the sound and the input

## Licence

[MIT](LICENSE).

Atari, TT030, Falcon030 and TOS are trademarks of their respective owners. This project
contains no Atari code; you need your own TOS ROM images.
