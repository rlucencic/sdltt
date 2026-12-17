# sdltt: to do

The plan began in sdlste's TODO.md (the user's request, 2026-12-16:
the TT and the Falcon; since that day this repository, sdltt).

## The TT (started 2026-12-16)

Done (esp32ste's core with `ST_TT`, its CLAUDE.md "The TT"): SCSI disks
(2026-12-17: the NCR 5380 and the SCSI DMA in front of esp32emu's
`components/scsi`, SCSI 0 and 1 in the drive list beside ACSI 0), TT High
filtered when shrunk into the window (sdlemu's `emu_screen_t.smooth`), the 68030 at
32 MHz with its MMU and FPU, TT-RAM at $01000000 and the 32-bit map, TOS
3.06 (512 KB) with its patches (no ROM CRC check, no spin-up wait, every
resolution in Set Preferences), the TT shifter's six modes and 256-colour
palette with a multisync monitor (the mono-detect line follows the mode),
the TT-MFP (mfp.c compiled again), the MC146818 (2026-12-17: settable,
update in progress, its interrupts, the NVRAM and the clock kept across
runs in the settings; the machine's wall clock), the SCC (2026-12-17:
esp32emu's Z8530 at level 5, Modem 2 and Serial 2 as TCP ports 2331 and
2332), Modem 1 and Serial 1 (2026-12-17: both MFPs' USARTs, TCP ports 2330
and 2333), the memories' timing and the 68030's caches (2026-12-17: fitted
to GEMBench's two real TTs, cached and uncached, every test but Float Math
within 12%; the folder drive loads TT-RAM programs into TT-RAM), ST-RAM up to 10 MB and TT-RAM up to 256 MB (2026-12-17), the 68882's FSAVE frames and the web page's Palette row (2026-12-17; TOS 3.06's _FPU cookie says "68881 or 68882" on any), the TT's video timing (2026-12-17: 31.5 kHz lines, ~60 Hz frames,
TT High 71 Hz; Timer B, the VBL and the video counter on them; line keys,
only changed lines redrawn), the SCU, the configuration switches, SCC DMA
(registers).

Next:

- Timer B in ST Low counts each of a line's two scan lines (400 a frame):
  a real TT's count there unchecked, as is TT High's 71 Hz.
- The SCC's DMA (registers only).
- The 68882's instruction times (GEMBench's Float Math 0.38 and 0.75 of the
  two real TTs: Musashi's FPU times are a 68040's, FADD 9 clocks, FMUL
  11; a 68881/68882's are several times those).
- A VME card (its spaces bus errors now).

## The Falcon

TOS 4.02 / 4.04 (`tt/roms/tos402.img`, `tos404.img`): the Videl (its modes,
16-bit true colour), the DSP56001 (esp32emu's `dsp56k`, the SGI Indigo's),
the sound matrix and CODEC, IDE, SCSI, the RTC, the blitter, 14 MB ST-RAM;
a Model row choice beside the TT.
