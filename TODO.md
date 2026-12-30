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
palette with a multisync monitor (the mono-detect line follows the mode;
since 2026-12-23 also Atari's TTM 194, TT High alone, the Monitor row),
the TT-MFP (mfp.c compiled again), the MC146818 (2026-12-17: settable,
update in progress, its interrupts, the NVRAM and the clock kept across
runs in the settings; the machine's wall clock), the SCC (2026-12-17:
esp32emu's Z8530 at level 5, Modem 2 and Serial 2 as TCP ports 2331 and
2332), Modem 1 and Serial 1 (2026-12-17: both MFPs' USARTs, TCP ports 2330
and 2333), the memories' timing and the 68030's caches (2026-12-17: fitted
to GEMBench's two real TTs, cached and uncached, every test but Float Math
within 12%; the folder drive loads TT-RAM programs into TT-RAM), the
68882's instruction times (2026-12-17: the manual's, in esp32emu's Musashi;
Float Math 0.71 and 1.07 of the two machines, which differ by 40% there),
ST-RAM up to 10 MB and TT-RAM up to 256 MB (2026-12-17), the 68882's FSAVE frames and the web page's Palette row (2026-12-17; TOS 3.06's _FPU cookie says "68881 or 68882" on any), the TT's video timing (2026-12-17: 31.5 kHz lines, ~60 Hz frames,
TT High 71 Hz; Timer B, the VBL and the video counter on them; line keys,
only changed lines redrawn), the SCU, the configuration switches, SCC DMA
(registers).


## The Falcon (started 2026-12-17)

The user's request (2026-12-17): "continue with falcon, you have DSP
implementation in esp32sgi" (esp32emu's `dsp56k`, the Indigo's DSP56001
core, written with the Falcon in mind). One commit an item, as the TT's.

Done (esp32ste's core, `ST_MODEL_FALCON`, its CLAUDE.md "The Falcon"):

1. The machine (2026-12-17): TOS 4.04 and 4.02 to the desktop, the 68030
   at 16 MHz on 24 address lines, 1, 4 or 14 MB, $FF8006/$FF8007, the
   Videl (every depth and width, interlace, line doubling, overscan, the
   ST modes, the Falcon palette; its timing from its registers), the
   monitor (VGA, RGB, TV, SM124), the NVRAM's boot mode, the blitter, the
   SCC and the RTC from the TT's code; the Model and Monitor rows, the
   Falcon's own TOS, ST-RAM and NVRAM settings, its web page card.
2. The DSP56001 (2026-12-17, esp32emu's `dsp56k`): the host interface at
   $FFA200, its interrupt at level 6 through IVR, reset by the YM's port A
   bit 4, 32K words (X: the upper 16K, Y: the lower, P: all), run beside
   the 68030 at 32 MHz; TOS's Dsp_ExecBoot, Dsp_DoBlock and Dsp_IOStream
   checked.
3. The sound system (2026-12-17): the matrix, DMA play and record (8 and
   16 bits, up to 4 stereo tracks, both clocks' dividers and the STE's
   rates), the DSP's SSI slot by slot, the codec's adder, gains and
   attenuation with the YM through the ADC; SNDINT and Timer A; the
   output at 50066 Hz; the web page's Sound row.
4. IDE (2026-12-17): two drives at $F00000 on images (gayle.c's drive),
   booting AHDI 6.061 from IDE 0; the drive slots IDE 0, SCSI 0, IDE 1 on
   the Falcon (ACSI 0, SCSI 0, SCSI 1 on the TT; an image moves bus with
   a change of model; IDE 1 and SCSI 0 swapped 2026-12-18: the TT's SCSI 0
   disk had become the Falcon's IDE 1, which TOS 4 doesn't boot from).
5. SCSI (2026-12-17): the TT's 5380 and disks behind the Falcon's DMA
   chip ($FF8604 with the mode's HDC bit, its DMA through the DMA chip),
   booting AHDI from SCSI 0, writing through DMA.
6. The memory timing (2026-12-17): fitted to GEMBench's FALCON30 set
   (ST-RAM, the ROM, the blitter at 16 MHz): every test but Float Math
   within 0.93-1.09 of the real Falcon, 1.000 on average; the FPU row
   (none, as a stock Falcon, or a 68882 in the socket: esp32emu's Musashi
   traps FPU instructions on a 68030 without one since then).
7. The Linux PC and the Pi (2026-12-17): built with no warnings, the
   Falcon to its desktop at 100%, 4% of a core on the Linux PC and 8% on
   the Pi, the same picture as the Mac's.

## Next

The user's request (2026-12-17): "continue 1 to 8", with their software
(the TCE Falcon Power CDs, TOSEC's ST sets). One commit an item.

1. High-density floppies (2026-12-17, done): 1.44 MB disks on the TT and
   the Falcon, each read at its own density through $FF860E as on the
   real drives; the TT's switches say an HD drive (esp32ste's CLAUDE.md).
2. Real Falcon programs (2026-12-17, done): 47 from the TCE Power CDs
   against Hatari 2.6.1's Falcon (esp32ste's CLAUDE.md, "Real Falcon
   programs"); three faults fixed (short program files from the folder
   drive, the DSP port's bus time, the DSP's SSI starting at a frame
   sync); 3 left: Eko System (a 68030/DSP deadlock at its first scene
   change), Super Bomber Man (calls into TOS's data), Graoumf Tracker
   ("Error 026"); Gloop's last 3D object not drawn. TT programs and
   TOSEC's Falcon floppies since (the second list, item 2).
3. The sound system's gaps (2026-12-17, done): the handshake from DMA play
   to the DSP (NoCrew's MP2 player plays), the ADC as a source (the YM to
   DMA record, the DSP and the DAC through the matrix; the microphone
   silence), MIDI on TCP 2334 (the TT and the Falcon), nothing on the
   DSP's port connector or the external input; the handshake from the
   DSP's transmit to DMA record added 2026-12-19 (`falcon_snd.c`,
   `falcon_dsp.c`).
4. Speed details (2026-12-17, done): the Videl's share of the bus in each
   video mode (fitted to CoreMark on a real Falcon: 6.49 in ST High, 5.38
   in true colour; here 6.50 and 5.38 on VGA). Left: Float Math with the
   68882 (1.42 of the FALCON30 set's; the socket's documented 16 MHz is
   ours, so not fitted).
5. The TT's Timer B in ST Low and Medium (2026-12-17, done): one event a
   picture line, at a doubled line's second scan line (200 a frame; 400
   before): Alive 6's TT article ("a HBL interrupt is only executed after
   each line has been drawn twice") and Hatari's TT agree; no real TT
   measured. TT High's 71 Hz still assumed (no source found).
6. The TT's SCC DMA (2026-12-17, done): the controller at $FF8C01-$FF8C15
   (the manual's: pointer, count, residue, control), paced by SCC A's
   W/REQ, both ways, bus errors, GPIP 2's interrupt; checked with an AUTO
   probe. No program that uses it has been run (Atari's LAN drivers).
7. A VME card (2026-12-17, done): Riebl's VME LAN card (an Am7990 LANCE,
   esp32emu's, from esp32sun) at FreeMiNT's addresses, on usernet in
   sdltt; FreeMiNT 1.18's RIEBLTT.XIF finds it (FreeMiNT runs on the TT
   since Musashi's line 1111 fix for coprocessors 2-7). MiNT-Net's tools
   over it work since the second list (item 3). STinG (2026-12-17,
   done): version 1.06 has only serial links, so over SLIP into usernet
   (esp32emu's SLIP line, `SDLTT_SLIP=<line>`): with HSMODEM's drivers
   its PING to the gateway gets every reply (esp32ste's CLAUDE.md).
8. The macOS mouse fix (sdlemu 743fc1b) tried on another machine.

Later: the YM's level against DMA's on a real Falcon.

## Next: real software (2026-12-17)

The user's request: "continue with the failing Falcon programs, TT
software and FreeMiNT", tested on the Mac (the host build, sdltt), not
the boards or the Pi.

1. The failing Falcon programs (2026-12-17, done): the folder drive's
   Fseek past a file's end, its Fread counts, 8.3 names as TOS parses
   them, the Falcon's colours line by line: Graoumf Tracker, Super
   Bomber Man and Obsession run; then Eko System and Gloop's last object
   (esp32emu's DSP core: a two-word JSR at a DO loop's LA-1 stacks the
   loop's start).
2. TT software (2026-12-17, done): 22 GEM applications and checkers from
   the TCE CD on the TT (TOS 3.06, TT Medium): all start; no fault of
   ours found. No TT-only set in TOSEC; then (the same day) TOSEC's
   Falcon PD floppies (25 programs from drive A, all as in Hatari) and
   its few TT titles (TT Wars, Devpac TT, TT-Artist, SMC; InShape's
   IS_SHADE found a missing FPU addressing mode: esp32emu's Musashi patch
   0036); and 44 more of the Power CD's party demos, all as in Hatari but
   Sexy Eyes (esp32emu's DSP core: OMR's data map one instruction late,
   fixed) and 6 Sievert (a hang at one boot timing, as a real Falcon
   would 1 start in 50; esp32ste's CLAUDE.md).
3. FreeMiNT with XaAES (2026-12-17, done): FreeMiNT 1.18 on an AHDI disk
   boots to XaAES on the TT (SCSI 0) and the Falcon (IDE 0); the TT's
   SCSI DMA kept a transfer's tail in its residue for it (AHDI's merge
   broke FreeMiNT's code). Then (the same day) the FreeMiNT 1.19 bootable
   snapshot on the TT: TeraDesk under XaAES (with 16 MB of TT-RAM; with 4
   MB it doesn't start, in Hatari either), and MiNT-Net over the LAN card:
   ifconfig, route, and ping answered by usernet's gateway. Its SCC
   driver needed the BRG's zero count (esp32emu's z8530), and a process
   that had used the FPU broke the kernel (Musashi's FMOVEM read a
   displacement word for each control register: patch 0035).
4. Unix on the TT (2026-12-23, the user's request: atariunix.com's hard
   disk images; done in esp32ste's tt_host, sdltt rebuilt on it): Atari
   System V Release 4.0 (1.1-06, the vanilla + networking image) and
   NetBSD 6.1.4 boot from SCSI 0 to their logins, root shells run (10 MB
   ST-RAM, 16-64 MB TT-RAM). System V needed the 5380's arbitration and
   phase mismatch interrupt, the SCU's even bytes and its VBL/HBL mask,
   and the GEMDOS clock hook kept out of its kernel; NetBSD needed three
   fixes in esp32emu's 68030 MMU and bit fields (esp32ste's CLAUDE.md,
   "Unix on the TT"). The loader waits at `Boot:` for Return; System V's
   first boot rebuilds its kernel without the LAN driver and reboots.
   Networking (2026-12-23, the user's request, done): the card answers
   at System V's jumper setting too ($C0FFF0/$C10000) with Riebl's
   battery-backed address, usernet follows a TT set up for 10.0.2.15
   (Hatari's) to 10.0.2.0/24, and esp32emu's Musashi stacks the 68030's
   long frame for a read's fault, through which UniSoft's kernel answers
   inetd's and in.telnetd's NULL reads: System V pings the gateway,
   resolves names, fetches from the host, and takes telnet through
   SDLTT_FORWARDS=2337:23 (root's login over it); NetBSD by DHCP on
   192.0.2.x. X (2026-12-23, done): System V's X server needs the TT's
   monochrome monitor (its kernel refuses the monochrome screen on a
   colour one, and xdm restarted the server every second, taking the
   console's keys), so the Monitor row has the TTM 194 beside the
   multisync monitor: xdm's login, mwm, an xterm from its menu. NetBSD's
   X11 (XFree86 3.3.6a) on it too: twm, xclock, xterms; TT High drawn
   white on black there until its colours followed the TT's manual (no
   palette in TT High). NetBSD's X on the multisync monitor (2026-12-24,
   done): no fault of ours. The image's XF86Config is made for the
   monochrome monitor (`Depth 1`, "1280x960" first), so on a colour one
   the kernel gives TT Medium and the server, with no 4-plane visuals,
   dies of a NULL read, as a real TT would; with `Depth 4` and
   `Modes "640x480"` there, twm, xclock and xterms run in TT Medium's
   colours (esp32ste's CLAUDE.md). The user's copy in ~/sdlemu/tt is set
   up for both monitors (the same day, a backup beside it): the config's
   own `Depth 4` subsection uncommented, `DefaultColorDepth 1`, and an
   `/etc/X11/xinit/xserverrc` that starts X with `-bpp 4` unless the
   console is TT High's 1280 wide (the kernel's grfcc0 line in
   `/var/run/dmesg.boot`); plain `startx` checked on both. The site's
   "ultimate + SP1" System V image (gcc 3.3.6, X11 applications, its
   TT-RAM patch) boots to its login too. Its kernel is made for a
   NetUSBee, so with the network on its first boot rebuilds it once with
   the card's `la` driver. Its network was tested on 2026-12-23 and
   works: SP1's `dhcpc` takes 192.0.2.15 by DHCP, and ping to the
   gateway, `nslookup`, fetches from this computer and from outside, and
   telnet in through SDLTT_FORWARDS all work. Its xdm login comes up on
   the TTM 194 as well. Its MINIX
   1.5 image (a RAR5 archive: unrar 7.3.3 built from RARLAB's source into
   ~/.local/bin, Homebrew has none) is MINIX-ST, for sdlste: from the
   desktop, C:\MINIX.PRG, then `hd3` at its root prompt (hd4 is /usr),
   root's shell on the ST with TOS 1.04 and the STE with 1.62 and 2.06.
   Not on the TT: it loads its kernel at $600 over TOS 3.06's MMU tables
   ($700) with the MMU still on, and its first I/O write is translated
   through garbage (a real TT would do the same). Run from AUTO it breaks
   on the ST too: there MINIX.PRG's stack lies in the area it loads, and
   its jump into the kernel writes the return address over MM's code.
   The images are in ~/sdlemu/tt (System V, both; NetBSD) and
   ~/sdlemu/st (MINIX), as downloaded.

## Setup page (the user's request, 2026-12-17)

1. (2026-12-17, done) The FPU row: the TT a choice of a 68881 or a 68882 (a 68882 only
   now, "built in"), the Falcon None, a 68881 or a 68882 (None or a 68882
   now). The core has both chips (Musashi's `m68k_set_fpu()` 1 or 2: FSAVE
   frames and instruction times differ); `st_config_t.falcon_fpu` becomes
   an FPU type for both models, and the saved `falcon_fpu` (0/1) reads as
   None or a 68882.
2. (2026-12-17, done) No German TOS: the TT's System row TOS 3.06 (UK) alone; its image
   (`tos306de`) dropped from the choices and the ROM list.
3. (2026-12-17, done) TOS choices sorted by version, lowest first: the Falcon's 4.02 before
   4.04 (the setup page's rows and the ROM list alike; the saved choice
   kept by the version it names, not its place).

## Roadmap (2026-12-30)

- [x] Implement Falcon Videl mid-line bursts. (Done 2026-12-30: active-display Videl burst load window `de_start..de_end` leaving HBlank uncontended, 16-word/32-byte FIFO burst counter stepping, mid-frame `$FF8205/$07/$09` counter writes, and per-row video address/hscroll snapshots in `esp32ste/falcon.c` + `st.c`.)
- [x] Implement Falcon DSP port connector and external sound input. (Done 2026-12-30: 3rd external clock `clk[2]` at 24.576 MHz / `$FF8934` divider, external sound input/output matrix routing with loopback & callbacks, and 3-bit DSP port GPIO `$FF8940/$FF8942` input/output hooks in `esp32ste/falcon_snd.c`.)
- [x] Fix remaining Falcon demo incompatibilities. (Done 2026-12-30: audited all 47 TCE Power CD programs + 25 TOSEC Falcon disks + 44 party demos in `esp32ste/CLAUDE.md` — all match Hatari 2.6.1, including Eko System, Gloop, Graoumf Tracker, Super Bomber Man, Obsession, Sexy Eyes, and 6 Sievert — and added Videl mid-line bursts, per-line `$FF8205/$07/$09` address & hscroll snapshots, and DSP port GPIO / external sound matrix routing.)
