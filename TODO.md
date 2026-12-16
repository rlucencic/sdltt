# sdltt: to do

The plan began in sdlste's TODO.md (the user's request, 2026-12-16:
the TT and the Falcon; since that day this repository, sdltt).

## The TT (started 2026-12-16)

Done (esp32ste's core with `ST_TT`, its CLAUDE.md "The TT"): the 68030 at
32 MHz with its MMU and FPU, TT-RAM at $01000000 and the 32-bit map, TOS
3.06 (512 KB) with its patches (no ROM CRC check, no spin-up wait, every
resolution in Set Preferences), the TT shifter's six modes and 256-colour
palette with a multisync monitor (the mono-detect line follows the mode),
the TT-MFP (mfp.c compiled again), the MC146818 (the host's time, NVRAM in
memory), the SCU, the configuration switches, register-level SCC, SCC DMA,
SCSI DMA and NCR 5380 (a bus without targets).

Next:

- SCSI disks: the NCR 5380 in front of esp32emu's `components/scsi` targets
  (the user, 2026-12-16: "already implemented for some other emulator"),
  images in `tt/`, the SCSI DMA and the TT-MFP's interrupts for it.
- The MC146818 as esp32pc's `rtc.c` has it (the user: "RTC may also be
  implemented"): settable time, update-in-progress, the periodic interrupt,
  the NVRAM kept in the settings file across runs.
- The SCC on esp32emu's `z8530` (its interrupts at level 5), serial ports.
- The TT's video timing (the frame loop is the STE's 50/60 Hz now), Timer B
  and the video counter in the TT's modes, line keys for the presenter.
- ST-RAM up to 10 MB (the core's ST-RAM ends at 4 MB), TT-RAM to 256 MB.
- TT High's picture in a 960 x 600 window: scaled down by nearest pixel
  (lines dropped); a smooth scale for it, or a bigger window.
- The 68882's FSAVE frame (Musashi's is the 68881's IDLE frame: TOS's
  _FPU cookie says 68881), the caches' timing (CACR), VME.
- The status card's Palette row for the TT palette.

## The Falcon

TOS 4.02 / 4.04 (`tt/roms/tos402.img`, `tos404.img`): the Videl (its modes,
16-bit true colour), the DSP56001 (esp32emu's `dsp56k`, the SGI Indigo's),
the sound matrix and CODEC, IDE, SCSI, the RTC, the blitter, 14 MB ST-RAM;
a Model row choice beside the TT.
