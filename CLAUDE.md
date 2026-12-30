# sdltt: the Atari TT and Falcon on Linux and macOS through SDL 3

The user's request (2026-12-16): the TT and the Falcon in one emulator of
their own, sdltt (not sdlste: its 68000 is built cycle-exact, Musashi's CPU
type is fixed when it's compiled), the machine in esp32ste's core behind a
flag. The core is `../esp32ste/components/atari_st` built with `ST_TT`
(its `tt.c`, `tt_mfp.c`, `falcon.c` and the 68030 machines' parts of the
rest; esp32ste's CLAUDE.md, "The TT" and "The Falcon"), the 68030 with its MMU and the FPU esp32emu's
Musashi (`M68K_68030`, as sdlmac3's), the runtime sdlemu's (`../sdlemu`,
its CLAUDE.md: the workflow, the Pi, the lessons). This project is the
glue: `src/` began as a copy of sdlste's.

## Layout

| Path | What |
|---|---|
| `src/main.c` | The TT and the Falcon as an `emu_machine_t` (since 2026-12-17 the Model row, TT030 or Falcon030, deciding the System, ST-RAM, TT-RAM and Monitor rows' buttons: `choice_names()`; the Falcon: TOS 4.02 or 4.04, 1, 4 or 14 MB, no TT-RAM, a VGA, RGB, TV or SM124 monitor (`st_config_t.falcon_monitor`), the FPU row (none, a 68881 or a 68882 in its socket; the TT a 68881 or a 68882: `st_config_t.fpu`), its VGA and overscan modes 4:3 in the window, the web page's System, Screen (the Videl's size, colours and rate) and Palette (`st_falcon_palette()`, $RRGGBB; none in true colour) for it, its serial ports the SCC's Modem and LAN; the console's `R <tos> <ST-RAM KB> <TT-RAM MB or monitor>`, TOS 2 or 3 a Falcon); the TT: ST-RAM (2, 4, 8 or 10 MB) and TT-RAM (none, 4, 16, 64, 128 or 256 MB) allocated, TOS 3.06 from `tt/roms`, `st_init()` with `ST_MODEL_TT`, every resolution offered (`any_resolution`: TOS 3.06's patches), the desktop's mode remembered (`rez`: TT Medium, High and Low too since 2026-12-17, esp32ste's "The resolution remembered"), the data folder as C: and booting from it, the floppy and ACSI images in its `tt/`, the setup screen's rows (Model, System, ST-RAM, TT-RAM, Floppy), the drives A:, B:, ACSI 0, SCSI 0, SCSI 1 (the Falcon's A:, B:, IDE 0, SCSI 0, IDE 1 since 2026-12-18: SCSI 0 the same slot on both, so the TT's boot disk boots the Falcon; IDE 1 was the third slot's, which TOS 4 doesn't boot from: `slot_kind()`, the names following the model, an image moved to the new bus when the model changes, `slots_follow_model()`; sdlemu's five; new hard disks with AHDI 6.061 from `tt/roms/ahdi.img` or an AHDI.IMG, for either bus), the TT's own modes 4:3 in the window (`screen_mode()`; TT High filtered there: sdlemu's `smooth`), the Monitor row (since 2026-12-23: Multisync or TTM 194 monochrome, `settings.tt_monitor`; System V's X server needs the latter; the console's `R` takes it as a fourth number, 0 or 1), the web page's card (System, ROM, Memory, Free RAM over both RAMs, Screen by the TT mode, Palette (the mode's colours: TT Low's 256 as narrow swatches), Sound, Interrupts, Keyboard, IKBD, Disks), the console's `R <tos> <ST-RAM KB> <TT-RAM MB>`; the TT's four serial lines as TCP ports on 127.0.0.1 (`serial_poll()` before each frame): Modem 1 (the ST-MFP's USART) on 2330, Modem 2 (SCC B) on 2331, Serial 2 (SCC A) on 2332, Serial 1 (the TT-MFP's USART) on 2333 (the SCC's two first, 2026-12-17, the MFPs' after: their ports added around them), MIDI on 2334 (the TT's and the Falcon's: `st_tt_midi_tx()`), one client each, the TT's VME LAN card's cable on esp32emu's usernet (`net_start()`, `net_poll()` each frame; `follow_guest` since 2026-12-23: a TT set up for another /24, Atari System V's 10.0.2.15, moves the network there, the Network row showing it; `SDLTT_FORWARDS=<port>:<the TT's port>[,...]`; the web page's Network row), Modem 1's DCD and CTS on while connected (`st_modem1_carrier()`; `st_tt_modem1_carrier()` until 2026-12-24, when the core's MFP lines became every model's: `st_mfp_tx()`, `st_mfp_receive()`), the web page's Serial row; `SDLTT_SLIP=<modem1|modem2|serial1|serial2>` that line instead on a SLIP link into a usernet of its own (`slip_open()`, polled in `serial_poll()`; esp32emu's SLIP line, since 2026-12-17: STinG) |
| `src/settings.c` | Section `tt`: `model` (0 the TT030, 1 the Falcon030), `tos` (the TT's: 0 3.06; 1 was the German 3.06, gone since 2026-12-17), `falcon_tos` (2 4.04, 3 4.02: the System row by version, 4.02 first), `tt_fpu` (1 a 68881, 2 a 68882, the default), `falcon_fpu_chip` (0 none, 1 a 68881, 2 a 68882; until 2026-12-17 `falcon_fpu`, 1 a 68882, read when the new key isn't there), `st_ram_kb` (the TT's), `falcon_ram_kb`, `tt_ram_mb`, `monitor` (the Falcon's: 0 VGA, 1 RGB, 2 TV, 3 SM124), `tt_monitor` (the TT's, since 2026-12-23: 0 multisync, the default, 1 Atari's TTM 194, TT High alone: `st_config_t.monitor` mono and no `any_resolution`), `rez` (the desktop's last mode, Getrez's: 0-2, 4, 6, 7), `floppy`, `nvram` and `falcon_nvram` (each machine's MC146818 registers 14-63, hex) and `clock_offset` (seconds from the host's clock): the clock's battery, given back after `st_init()`, saved by `every_second()` when the machine changes them. The drives' images (sdlemu's disks: `disk_a`-`disk_e`, `empty_n`) in section `ttdisks` since 2026-12-18; `floppy` before, sdlste's own section in the same settings.ini, where `disk_d` is ACSI 1 and here SCSI 0: on Windows sdlste booted the TT's remembered name from its `st/` (another disk of that name) and crashed |
| `src/tos_rom.c` | `tt/roms/tos306.img`, `tos402.img`, `tos404.img` through `emu_rom_read()` (512 KB at $E00000; 192 and 256 KB images too); exposes TOS header `country` so `src/main.c` symbolically remaps UK TOS (`country == 3`) keyboard differences to US / Apple ISO. GEMDOS host-folder C: drive is disabled by default since 2026-12-29 |
| `TODO.md` | The TT's missing pieces, the Falcon's items |

## The ROMs

TOSEC's "Atari ST - Operating Systems - [IMG]" set (the user's Drive,
Development/Emulators/ATARI_ST_STE_TT; unpacked into
`~/Development/ste-dl/2026-12-16/tos/` on the Mac and the Linux PC, not in
git): TOS 3.06 UK (no US image in the set) as
`~/sdlemu/tt/roms/tos306.img` (the German one, `tos306de.img`, no longer
offered: the user's call, 2026-12-17); the Falcon's 4.02 and 4.04 as
`tos402.img`, `tos404.img` (both multilingual: country $7F, the NVRAM's
language).

## Build, run, check

```sh
cmake -S . -B build -G Ninja && cmake --build build
build/sdltt                 # the setup screen first; -S straight in
```

The machine's own checks run in esp32ste's host build: `make -C
../esp32ste/components/atari_st/host tt`, then `build-tt/tt_host
~/sdlemu/tt/roms/tos306.img <frames> out.ppm <ST-RAM KB>` (`ST_TTRAM=<MB>`,
4 unset; every `ST_*` option of st_host, `ST_ANYRES=1` for the resolution
patches); the Falcon with `ST_MODEL=falcon` and `tos404.img`
(`ST_FALCON_MON=vga|rgb|tv|mono`, `ST_VMODE=<hex>` the NVRAM's boot
mode). Headless here: `SDL_VIDEO_DRIVER=offscreen`, `XDG_CONFIG_HOME` a
scratch folder (the settings file is otherwise the user's), the console on
its own port (`-p`).

Checked (2026-12-17): a 32 MB AHDI disk on SCSI 0 boots, C: on it, the
data folder D:, its free space on the web page (sdltt headless, the disk
put in from the console).

Checked (2026-12-16, the Mac): TOS 3.06 boots to its desktop in ST Low
(the host build and sdltt headless: 99-100% of real time, the emulation
22-23% of a core), memory test 4096 KB ST-RAM and 4096 KB TT-RAM, the
folder drive as C:; every resolution chosen in Set Preferences and shown
(the host's scripted mouse): ST Low, ST Medium, ST High, TT Low (8 planes),
TT Medium, TT High (1280 x 960), and back from TT High to TT Medium. Not
yet: sdltt in a window by hand, sound heard, programs from C: or
floppies.

Checked (2026-12-17, the Linux PC and the Pi): cloned there (the repo is
private: GitHub over SSH), esp32emu, esp32ste and sdlemu pulled, TOS 3.06
copied into `~/sdlemu/tt/roms`, built with no warnings (GCC 13 and 15;
GCC alone warned about the SCC acknowledge's signedness, fixed); headless
with scratch settings and data (`XDG_CONFIG_HOME`, `-d`) to the desktop
at 100%, 60 frames a second, the emulation 10% of a core on the Linux PC
(x86-64) and 21% on the Pi 5 (53.5 C), the same picture as the Mac's, `q`
ending it. Again after the memories' timing and the 68882's times (the
same day): built with no warnings on both, 100%, the emulation 4% of a core
on the Linux PC and 9% on the Pi (the waits cost no host time).

Checked (2026-12-17): the TT's own video timing (esp32ste's CLAUDE.md):
sdltt headless at 100%, 60.0 frames a second, the emulation 25% of a
core; only changed lines redrawn (line keys).

Checked (2026-12-17): the memories' timing and the 68030's caches
(esp32ste's CLAUDE.md, "The TT's memory timing"): GEMBench 6.31 in the
host by script, against its sets from two real TTs: every test but Float
Math within 0.88-1.12 (0.42 of the real time on average before); sdltt
headless 100%, 60 frames a second, the emulation 17% of a core; Float
Math too once Musashi had the 68882's own times (0.71 and 1.07 of the
two machines, which differ by 40% there). Built
with `M68K_FETCH_CALLBACKS` (esp32emu's Musashi; esp32ste's mem.c won't
build without it).

Checked (2026-12-17): Modem 1 and Serial 1 (esp32ste's CLAUDE.md, "the
MFPs' USARTs"): sdltt headless with an AUTO probe on the data folder, two
clients on 2330 and 2333: "Hi" came out of Modem 1 and "S1" out of Serial
1, "m1" and "s1" sent back reached the probe through TOS's BIOS (devices 6
and 8); the web page's Serial row showed both connected.

Checked (2026-12-17): the Falcon (esp32ste's CLAUDE.md, "The Falcon"):
sdltt headless with `--choice Model=Falcon030`, TOS 4.04, 4 MB, VGA: to
the desktop at 100%, 59.8 frames a second, the emulation 13% of a core;
the setup screen's rows following the Model row both ways (a window
screenshot each), the web page's Falcon rows; the TT from the same build
to its desktop at 100% as before.

Checked (2026-12-17): the Falcon's DSP56001 (esp32ste's CLAUDE.md): sdltt
headless with an AUTO probe on the data folder: TOS 4.04's Dsp_ExecBoot,
Dsp_DoBlock and Dsp_IOStream all right; 100%, the emulation 12% of a
core. sdltt links esp32emu's `dsp56k` (`sdlemu_add_cores()`).

Checked (2026-12-17): the Falcon's sound system (esp32ste's CLAUDE.md):
sdltt headless with an AUTO probe playing DMA through the DSP to the DAC
and DMA record for 10 s: 99-100%, the emulation 18% of a core, the
recorded words exact, the web page's Sound row showing the matrix.

Checked (2026-12-17): the Falcon's IDE (esp32ste's CLAUDE.md): sdltt
headless, an AHDI 6.061 image put into IDE 0 from the console (`F 2
IDE0.IMG`), the drives listed IDE 0, IDE 1, SCSI 0; after a reset TOS
4.04 booted from it to the desktop it had saved there.

Checked (2026-12-17): the Falcon's memory timing (esp32ste's CLAUDE.md,
"The memory timing"): GEMBench 6.31 by script in the host against its
FALCON30 set from a real Falcon: every test but Float Math within
0.93-1.09, the geometric mean 1.000 (1.10 before). The FPU row (the
Falcon's: None, the default, a 68881 or a 68882 in the socket; the TT's
a 68881 or a 68882, the default: the user's call, 2026-12-17, the core's
`st_config_t.fpu`; checked headless with `--choice FPU=...`, the core's
log naming the chip, an old settings file's `falcon_fpu=1` read as a
68882; FPU-Check on the TT names a 68881 "Line-F MC68881"): esp32emu's
Musashi traps FPU instructions on a 68030 without one since its patch
0032, so a stock Falcon takes line 1111 as the real one does. sdltt
headless with the 68882 to the desktop, 99-100%, the emulation 14% of a
core; the setup screen's FPU row (a window screenshot).

Checked (2026-12-17, the Linux PC and the Pi, the Falcon's item 7):
esp32emu, esp32ste, esp32mac3, sdlemu, sdltt and sdlmac3 pulled, sdltt
and sdlmac3 built with no warnings on both; sdltt headless (scratch
settings and data, TOS 4.04 from `~/sdlemu/tt/roms`, `--choice
Model=Falcon030`, 4 MB, VGA) to the desktop at 100%, 60 frames a second,
the emulation 4% of a core on the Linux PC and 8% on the Pi (58 C), the
picture the Mac's to the pixel. sdlmac3, Musashi's other 68030, on the
Pi: System 7.5.5 to the Finder on the LC III and the LC II (its notes).

Checked (2026-12-17): high-density floppies (esp32ste's CLAUDE.md): a
1.44 MB disk made by a script (FAT12, 18 sectors, an AUTO probe and a 20
KB file) in A: from the data folder's `tt/`, the Falcon and the TT boot
from it and read and write the file right, headless, 99-100%.

Checked (2026-12-17): real Falcon programs (esp32ste's CLAUDE.md, "Real
Falcon programs"): a survey in tt_host of 47 from the user's TCE Falcon 030
Power CDs, Hatari's Falcon on the Linux PC the reference; sdltt builds
with no warnings with the fixes (gemdos.c, mem.c, esp32emu's dsp56k).

Checked (2026-12-17): the sound system's gaps (esp32ste's CLAUDE.md, the
sound system and MIDI): MIDI through port 2334 both ways on both models
(sdltt headless, an AUTO probe through TOS's BIOS device 3, a client on
the port); NoCrew's MP2 player through the DMA handshake and the YM
through the ADC in the host build.

Checked (2026-12-17): the Videl's share of the bus (esp32ste's CLAUDE.md,
"The memory timing"): CoreMark 1.0 in the host by script in six modes,
against a real Falcon's ST High and true colour results; sdltt's Falcon
headless at 100%, the emulation 10% of a core.

Checked (2026-12-17): the TT's Timer B in ST Low (esp32ste's CLAUDE.md,
"The TT's video timing"): the host's AUTO probe 200 events a frame in ST
Low, 480 in TT Medium, 960 in TT High; TOS 3.06 to its desktop,
`ST_KEYCHECK` with no missed line.

Checked (2026-12-17): the TT's SCC DMA controller (esp32ste's CLAUDE.md,
the SCC): an AUTO probe in the host received and sent by DMA through SCC
A; sdltt builds with no warnings.

Checked (2026-12-17): the TT's VME LAN card (esp32ste's CLAUDE.md, "The
VME bus and a LAN card"): sdltt headless with an AUTO probe, an ARP
request for 192.0.2.2 through the card answered by usernet's gateway;
FreeMiNT 1.18's driver finds the card in the host build. sdltt links
esp32emu's `am7990` and `usernet`.

Checked (2026-12-17, the second list, on the Mac): Graoumf Tracker,
Super Bomber Man and Obsession run (the folder drive's Fseek, Fread and
8.3 names, the Falcon's colours by line); 22 GEM applications start on
the TT; FreeMiNT 1.18 with XaAES boots from an AHDI disk on the TT (SCSI)
and the Falcon (IDE) in the host build. sdltt builds with no warnings.
