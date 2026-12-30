/*
 * Atari TT and Falcon emulator with SDL 3.
 *
 * The window, sound, keyboard, setup screen, web page, console, settings
 * and the data folder are the shared runtime in ../sdlemu; the machine is
 * esp32ste's core built with ST_TT (its tt.c, tt_mfp.c, falcon.c and the
 * 68030 machines' parts of the rest). This file plugs them into the
 * runtime, as sdlste's
 * src/main.c does the STE (and began as a copy of it): memory, TOS,
 * settings, keyboard map, disks and status.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <strings.h>
#include "emu/host.h"
#include "emu/thread.h"
#include <unistd.h>
#include <errno.h>
#include "emu/net.h"
#include "emu/log.h"
#include "emu/console.h"
#include "emu/emu.h"
#include "settings.h"
#include "st.h"
#include "tos_rom.h"
#include "usernet.h"

static const char *TAG = "main";

static st_config_t s_cfg;
static uint16_t s_tos_version;      /* of the running TOS, e.g. 0x0206 */

/* What the machine's settings say the board-only menuconfig options are
 * on the boards (esp32ste's Kconfig defaults): a colour monitor (the TT's
 * Monitor row may give it the monochrome one), every resolution offered
 * (but on that one), the data folder as hard disk C: (the whole of it, as
 * the boards' whole SD card), booting from it, disk images in st/ (the ST's
 * own folder; its TOS in tt/roms)
 */
#define ST_HD_FOLDER        ""
#define ST_FLOPPY_FOLDER    "tt"

static int64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/* Free space where a path is (the boards: the SD card's) */
static bool space_at(const char *path, uint64_t *total, uint64_t *free_bytes)
{
    return path != NULL && emu_disk_space(path, total, free_bytes);
}

/* ---- Memory: the TT's ST-RAM (up to 10 MB), TT-RAM (up to 256 MB), the
 * Falcon's ST-RAM (up to 14 MB), the ROM copy ---- */

static bool falcon(void)
{
    return settings.model == SETTINGS_MODEL_FALCON;
}

static void slots_follow_model(void);
/* The model the hard disk slots' images were put in under: the saved one
 * from the settings' load on (the disks are restored then), so a model
 * changed at the setup screen moves them (slots_follow_model()). It began
 * as the TT whatever the settings said: restored under the Falcon (IDE 0),
 * switched to the TT, an image stayed in the IDE port, the slot looked
 * empty, and the same image went into a second slot (2026-12-17). */
static int s_disk_model = SETTINGS_MODEL_TT;

/* ST-RAM to use: the model's setting */
static uint32_t ram_wanted(void)
{
    return settings_ram_kb() * 1024u;
}

/* TT-RAM (at $01000000), allocated anew when its size changes; none on
 * the Falcon */
static bool tt_ram_alloc(void)
{
    uint32_t size = falcon() ? 0 : (uint32_t)settings.tt_ram_mb * 1024u * 1024u;
    if (s_cfg.tt_ram != NULL && s_cfg.tt_ram_size == size) {
        return true;
    }
    free(s_cfg.tt_ram);
    s_cfg.tt_ram = size ? malloc(size) : NULL;
    s_cfg.tt_ram_size = s_cfg.tt_ram != NULL ? size : 0;
    return size == 0 || s_cfg.tt_ram != NULL;
}

static void reserve_memory(void)
{
    settings_load();
    s_disk_model = settings.model;          /* (the disks are restored under it) */
    slots_follow_model();                   /* (the slots' names: the model's) */

    /* No copies of the CPU core's opcode tables (the boards' copies are in
     * faster memory than flash; and ST_OPCODE_TABLES_SIZE counts 4-byte
     * pointers, the Pi's are 8): Musashi's own
     */
    s_cfg.opcode_tables = NULL;
    uint32_t ram_size = ram_wanted();
    s_cfg.ram = malloc(ram_size);
    s_cfg.ram_size = ram_size;
    s_cfg.rom = malloc(512 * 1024);
    tt_ram_alloc();

    s_cfg.monitor = ST_MONITOR_COLOR;       /* (start() sets the TT's from its Monitor row) */
    s_cfg.any_resolution = true;
    s_cfg.hd_boot = true;
}

/* The data folder is drive C: (all of it, or a folder in it), or the drive
 * after a hard disk image's partitions when one boots
 */
static void storage(bool sd)
{
    s_cfg.hd_path = NULL;
    emu_set_drive_info(sd ? "Disk images in tt/ in the data folder"
                          : "No data folder: no disk images");
}

/* For the ST's Dfree() on drive C: */
bool st_host_disk_free(const char *path, uint64_t *total, uint64_t *free_bytes)
{
    return space_at(s_cfg.hd_path, total, free_bytes);
}

/* ---- Free space, for the web page ----
 *
 * Count an image at insert while emulation is paused, and between frames
 * once its write count has settled. The data folder is queried separately.
 */
/* The drives: A:, B:, then the TT's ACSI 0, SCSI 0, SCSI 1 or the
 * Falcon's IDE 0, SCSI 0, IDE 1 (sdlemu's drive pages take five; the core
 * has ACSI 1 and SCSI 2-6 too). SCSI 0 is the same slot on both: the TT's
 * boot disk there boots the Falcon too. Until 2026-12-18 the Falcon's were
 * IDE 0, IDE 1, SCSI 0, and the TT's SCSI 0 disk became the Falcon's IDE 1,
 * which TOS 4 doesn't boot from (the user's: no C:)
 */
enum { FLOPPIES = 2, ACSI_DRIVE = 2, SCSI_DRIVE = 3, SCSI_DRIVES = 2, DRIVES = SCSI_DRIVE + SCSI_DRIVES,
       SPACE_SD = DRIVES };

typedef enum { K_FLOPPY, K_ACSI, K_SCSI, K_IDE } slot_kind_t;

/* A drive slot's bus and unit, for a model */
static slot_kind_t slot_kind_of(int model, int d, int *unit)
{
    if (d < FLOPPIES) {
        *unit = d;
        return K_FLOPPY;
    }
    if (model == SETTINGS_MODEL_FALCON) {
        *unit = d == SCSI_DRIVE + 1 ? 1 : 0;          /* IDE 0, SCSI 0, IDE 1 */
        return d == SCSI_DRIVE ? K_SCSI : K_IDE;
    }
    *unit = d == ACSI_DRIVE ? 0 : d - SCSI_DRIVE;
    return d == ACSI_DRIVE ? K_ACSI : K_SCSI;
}

static slot_kind_t slot_kind(int d, int *unit)
{
    return slot_kind_of(settings.model, d, unit);
}

static const char *drive_names[DRIVES] = { "A:", "B:", "ACSI 0", "SCSI 0", "SCSI 1" };

typedef struct {
    uint64_t free, size;
    uint32_t writes;                /* the drive's write count when counted */
    bool waiting;                   /* written since: once the writes stop */
} space_t;

static space_t s_space[DRIVES + 1];     /* A:, B:, ACSI 0, SCSI 0, SCSI 1, the data folder */
static emu_mutex_t s_space_lock = EMU_MUTEX_INIT;

static void space_set(int d, uint64_t free_bytes, uint64_t size)
{
    emu_mutex_lock(&s_space_lock);
    s_space[d].free = free_bytes;
    s_space[d].size = size;
    emu_mutex_unlock(&s_space_lock);
}

/* The figures for the web page: the size, 0 if not known */
static uint64_t space_get(int d, uint64_t *free_bytes)
{
    emu_mutex_lock(&s_space_lock);
    *free_bytes = s_space[d].free;
    uint64_t size = s_space[d].size;
    emu_mutex_unlock(&s_space_lock);
    return size;
}

static void image_space_count(int d)
{
    s_space[d].waiting = false;
    uint64_t f = 0, size = 0;
    int u;
    slot_kind_t k = slot_kind(d, &u);
    bool known = k == K_FLOPPY ? st_floppy_space(u, &f, &size) : k == K_SCSI ? st_scsi_space(u, &f, &size) :
                 k == K_IDE ? st_ide_space(u, &f, &size) : st_acsi_space(0, &f, &size);
    space_set(d, known ? f : 0, known ? size : 0);
}

static void disk_write_counts(uint32_t writes[DRIVES])
{
    st_floppy_status_t fs;
    st_acsi_status_t as;
    st_scsi_status_t ss;
    st_ide_status_t is;
    st_floppy_status(&fs);
    st_acsi_status(&as);
    st_scsi_status(&ss);
    st_ide_status(&is);
    for (int d = 0; d < DRIVES; d++) {
        int u;
        slot_kind_t k = slot_kind(d, &u);
        writes[d] = k == K_FLOPPY ? fs.writes[u] : k == K_SCSI ? ss.writes[u] : k == K_IDE ? is.writes[u] : as.writes[0];
    }
}

/* On the emulation thread, between frames */
static void disk_space_check(void)
{
    static int64_t last;
    int64_t now = now_us();
    if (now - last < 1000000) {
        return;
    }
    last = now;
    uint32_t writes[DRIVES];
    disk_write_counts(writes);
    for (int d = 0; d < DRIVES; d++) {
        if (writes[d] != s_space[d].writes) {
            s_space[d].writes = writes[d];
            s_space[d].waiting = true;      /* (the next second, if it stays so) */
        } else if (s_space[d].waiting) {
            if (d < FLOPPIES) {
                st_floppy_flush(d);     /* (an .MSA packed again) */
            }
            image_space_count(d);
        }
    }
}

/* GEM (re)started in a resolution: remembered for the next boot. Called
 * from the emulation task; the NVS write happens in every_second().
 */
static volatile int8_t s_desktop_rez = -2;

static void resolution_changed(int rez)
{
    s_desktop_rez = rez;
}

static void every_second(void)
{
    int8_t rez = s_desktop_rez;
    bool save = false;
    if (rez >= 0 && rez != settings.resolution) {
        settings.resolution = rez;
        save = true;
    }
    /* The MC146818's NVRAM and clock kept when the machine changes them
     * (the TT's and the Falcon's NVRAM each its own)
     */
    uint8_t nvram[ST_TT_NVRAM_SIZE];
    st_tt_nvram_get(nvram);
    int64_t offset = st_tt_clock_offset();
    bool *valid;
    uint8_t *kept = settings_nvram(&valid);
    if (!*valid || memcmp(nvram, kept, sizeof(nvram)) != 0 || offset != settings.clock_offset) {
        memcpy(kept, nvram, sizeof(nvram));
        *valid = true;
        settings.clock_offset = offset;
        save = true;
    }
    if (save) {
        settings_save();
    }
    uint64_t total, free_bytes;
    if (s_cfg.hd_path != NULL && space_at(s_cfg.hd_path, &total, &free_bytes)) {
        space_set(SPACE_SD, free_bytes, total);
    }
}

/* ---- The CPU's speed: the TT's 68030 at 32 MHz, the Falcon's at 16 (the
 * core's, 4 and 2 x an STE's) ---- */
#define ST_MHZ(speed)   (8.021247f * (speed) / ST_CPU_SPEED_8MHZ)     /* (a PAL STE's 32.084988 MHz / 4) */

/* ---- The TT's four serial lines and MIDI as TCP ports on 127.0.0.1 ----
 *
 * Modem 1 (the ST-MFP's USART) on 2330, Modem 2 (SCC B) on 2331, Serial 2
 * (SCC A) on 2332, Serial 1 (the TT-MFP's USART) on 2333, MIDI (the ACIA,
 * the TT's and the Falcon's) on 2334: one client each
 * (nc, telnet, a terminal program); what the TT sends goes to it, what it
 * sends is queued for the TT's receiver. Modem 1's DCD and CTS are on while
 * a client is connected. Polled on the emulation task before each frame
 * (the core's tx callbacks come on that task too).
 *
 * SDLTT_SLIP=<modem1|modem2|serial1|serial2> puts that line on a SLIP link
 * into a network of its own (esp32emu's usernet, as the LAN card's:
 * 192.0.2.0/24, the TT at .15, the gateway .2 this computer, DNS .3)
 * instead of its TCP port: STinG and the other stacks of a serial port
 * reach the network, the Falcon too (Modem 1 is a TT's only: the
 * Falcon's port is Modem 2). STinG on TOS needs HSMODEM's drivers.
 */
enum { SERIAL_LINES = 5 };
enum { LINE_SCC, LINE_MFP, LINE_MIDI };
static const struct { int kind, channel, port; const char *name; } s_lines[SERIAL_LINES] = {
    { LINE_MFP, 0, 2330, "Modem 1 (MFP)" }, { LINE_SCC, 1, 2331, "Modem 2 (SCC B)" },
    { LINE_SCC, 0, 2332, "Serial 2 (SCC A)" }, { LINE_MFP, 1, 2333, "Serial 1 (TT-MFP)" },
    { LINE_MIDI, 0, 2334, "MIDI" },
};
static emu_socket_t s_listen[SERIAL_LINES] = { -1, -1, -1, -1, -1 }, s_client[SERIAL_LINES] = { -1, -1, -1, -1, -1 };
static usernet_t *s_slip;                       /* SDLTT_SLIP's link, on line s_slip_line */
static int s_slip_line = -1;

static void slip_log(void *ctx, const char *text)
{
    (void)ctx;
    EMU_LOGW(TAG, "SLIP: %s", text);
}

static void slip_open(void)
{
    static const char *const names[SERIAL_LINES] = { "modem1", "modem2", "serial2", "serial1", NULL };
    const char *spec = getenv("SDLTT_SLIP");
    if (!spec) {
        return;
    }
    for (int i = 0; names[i]; i++) {
        if (strcmp(spec, names[i]) == 0) {
            usernet_config_t nc = { .loopback_only = true, .follow_guest = true, .log = slip_log };
            s_slip = usernet_new(&nc);
            if (s_slip) {
                s_slip_line = i;
                EMU_LOGI(TAG, "%s: a SLIP link, the TT 192.0.2.15, the gateway 192.0.2.2", s_lines[i].name);
            } else {
                EMU_LOGW(TAG, "SDLTT_SLIP: usernet couldn't start");
            }
            return;
        }
    }
    EMU_LOGW(TAG, "SDLTT_SLIP: %s: not modem1, modem2, serial1 or serial2", spec);
}
static uint8_t s_pending[SERIAL_LINES][256];    /* received, not yet taken by the TT */
static int s_pending_n[SERIAL_LINES];

static void serial_open(void)
{
    static bool done;
    if (done) {
        return;
    }
    done = true;
    slip_open();
    for (int i = 0; i < SERIAL_LINES; i++) {
        if (i == s_slip_line) {
            continue;
        }
        emu_socket_t fd = emu_net_listen(false, s_lines[i].port, 1);
        if (fd == EMU_NO_SOCKET) {
            EMU_LOGW(TAG, "%s: no port %d (%s)", s_lines[i].name, s_lines[i].port, emu_net_error());
            continue;
        }
        emu_net_nonblocking(fd);
        s_listen[i] = fd;
        EMU_LOGI(TAG, "%s on 127.0.0.1:%d", s_lines[i].name, s_lines[i].port);
    }
}

static void line_out(int kind, int channel, uint8_t byte)
{
    for (int i = 0; i < SERIAL_LINES; i++) {
        if (i == s_slip_line && s_lines[i].kind == kind && s_lines[i].channel == channel) {
            usernet_slip_from_guest(s_slip, byte);
            continue;
        }
        if (s_lines[i].kind == kind && s_lines[i].channel == channel && s_client[i] >= 0) {
            (void)emu_net_send(s_client[i], &byte, 1);  /* (a full socket drops it: a line has no flow control here) */
        }
    }
}

static void serial_out(int channel, uint8_t byte)
{
    line_out(LINE_SCC, channel, byte);
}

static void mfp_out(int line, uint8_t byte)
{
    line_out(LINE_MFP, line, byte);
}

static void midi_out(uint8_t byte)
{
    line_out(LINE_MIDI, 0, byte);
}

static bool line_in(int i, uint8_t byte)
{
    switch (s_lines[i].kind) {
    case LINE_MFP: return st_mfp_receive(s_lines[i].channel, byte);
    case LINE_MIDI: return st_tt_midi_receive(byte);
    default: return st_scc_receive(s_lines[i].channel, byte);
    }
}

static void serial_poll(void)
{
    serial_open();
    if (s_slip) {                               /* (its bytes as the line's receiver takes them) */
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        usernet_poll(s_slip, (uint32_t)((uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u));
        int b;
        while ((b = usernet_slip_peek(s_slip)) >= 0 && line_in(s_slip_line, (uint8_t)b)) {
            usernet_slip_pop(s_slip);
        }
    }
    for (int i = 0; i < SERIAL_LINES; i++) {
        if (s_listen[i] >= 0 && s_client[i] < 0) {
            emu_socket_t c = emu_net_accept(s_listen[i]);
            if (c != EMU_NO_SOCKET) {
                emu_net_nonblocking(c);
                s_client[i] = c;
                s_pending_n[i] = 0;
                EMU_LOGI(TAG, "%s: connected", s_lines[i].name);
            }
        }
        if (s_client[i] < 0) {
            continue;
        }
        if (s_pending_n[i] < (int)sizeof(s_pending[i])) {
            int n = emu_net_recv(s_client[i], s_pending[i] + s_pending_n[i], sizeof(s_pending[i]) - s_pending_n[i]);
            if (n == 0 || n == -1) {
                emu_net_close(s_client[i]);
                s_client[i] = -1;
                EMU_LOGI(TAG, "%s: closed", s_lines[i].name);
                continue;
            }
            if (n > 0) {
                s_pending_n[i] += (int)n;
            }
        }
        int k = 0;
        while (k < s_pending_n[i] && line_in(i, s_pending[i][k])) {
            k++;
        }
        memmove(s_pending[i], s_pending[i] + k, s_pending_n[i] - k);
        s_pending_n[i] -= k;
    }
    st_modem1_carrier(s_client[0] >= 0 || s_slip_line == 0);     /* (each frame: a reset puts the MFP's lines back) */
}

/* ---- The TT's VME LAN card (Riebl's, esp32ste's tt_vme.c) on esp32emu's
 * usernet: a NAT in user mode, 192.0.2.0/24, the gateway 192.0.2.2 this
 * computer (its 127.0.0.1) and the way out, DNS at 192.0.2.3; a TT set up
 * for another /24 moves it there (follow_guest: atariunix.com's System V
 * image is Hatari's 10.0.2.15, gateway 10.0.2.2); this computer's ports
 * forwarded to the TT's as SDLTT_FORWARDS lists them: <port>:<the TT's
 * port>[,...] (127.0.0.1 only; none by default) ---- */

static usernet_t *s_net;
static usernet_config_t s_net_cfg;

static void net_send(const uint8_t *frame, int len)
{
    if (s_net) {
        usernet_from_guest(s_net, frame, len);
    }
}

static void net_log(void *ctx, const char *text)
{
    (void)ctx;
    EMU_LOGW(TAG, "%s", text);
}

static void net_start(void)
{
    if (s_net) {
        return;
    }
    usernet_config_t nc = { .loopback_only = true, .follow_guest = true, .log = net_log };
    const char *spec = getenv("SDLTT_FORWARDS");
    for (const char *p = spec; p && *p && nc.nfwd < USERNET_FORWARDS;) {
        unsigned h, g;
        if (sscanf(p, "%u:%u", &h, &g) == 2 && h && h < 65536 && g && g < 65536) {
            nc.fwd[nc.nfwd].host_port = (uint16_t)h;
            nc.fwd[nc.nfwd++].guest_port = (uint16_t)g;
        } else {
            EMU_LOGW(TAG, "SDLTT_FORWARDS: %s: not <port>:<the TT's port>[,...]", p);
            break;
        }
        p = strchr(p, ',');
        p = p ? p + 1 : NULL;
    }
    s_net_cfg = nc;
    s_net = usernet_new(&nc);
    if (!s_net) {
        EMU_LOGW(TAG, "no network: usernet couldn't start");
    }
}

/* Each frame: the sockets, then the frames the card has buffers for */
static void net_poll(void)
{
    if (!s_net || falcon()) {
        return;
    }
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    usernet_poll(s_net, (uint32_t)((uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u));
    const uint8_t *f;
    int n;
    while ((n = usernet_peek(s_net, &f)) > 0 && st_lan_receive(f, n) != ST_LAN_BUSY) {
        usernet_pop(s_net);
    }
}

/* The emulation task sets the floppy's timing before each frame: the
 * setting may change on another task (setup screen, console) at any time
 */
static void run_frame(void)
{
    serial_poll();
    net_poll();
    static const st_floppy_timing_t floppy[] = { ST_FLOPPY_FAST, ST_FLOPPY_AUTO, ST_FLOPPY_REAL };
    disk_space_check();
    st_set_floppy_timing(floppy[settings.floppy <= SETTINGS_FLOPPY_REAL ? settings.floppy : SETTINGS_FLOPPY_AUTO]);
    st_run_frame();
}

/* The setup screen's models, the core's */
static const st_model_t models[SETTINGS_MODELS] = { ST_MODEL_TT, ST_MODEL_FALCON };
static const char *const model_names[] = { "TT030", "Falcon030", "" };
static const st_falcon_monitor_t monitors[SETTINGS_MONITORS] = {
    ST_FALCON_VGA, ST_FALCON_RGB, ST_FALCON_TV, ST_FALCON_MONO,
};

static bool s_tos_uk;           /* true when loaded TOS ROM uses UK keyboard layout */

/* (Re)start the ST with the current settings (model, TOS, RAM); the
 * emulation is paused or not started yet
 */
static bool start(void)
{
    tos_rom_t tos;
    if (!tos_rom_map(settings_tos_partition(), &tos)) {
        static char message[1400];
        snprintf(message, sizeof(message), "No %s: copy %s.img into %s.", settings_tos_name(settings_tos()),
                 settings_tos_partition(), emu_rom_dir());
        emu_set_message(message);
        return false;
    }
    s_tos_uk = tos.country == 3;
    uint32_t ram_size = ram_wanted();
    if (s_cfg.ram == NULL || s_cfg.ram_size != ram_size) {
        free(s_cfg.ram);
        s_cfg.ram = malloc(ram_size);
        if (s_cfg.ram == NULL) {
            EMU_LOGE(TAG, "no %u KB for the ST-RAM", (unsigned)(ram_size / 1024));
            tos_rom_unmap(&tos);
            emu_set_message("Not enough memory: see the log.");
            return false;
        }
        s_cfg.ram_size = ram_size;
    }
    if (!tt_ram_alloc()) {
        EMU_LOGE(TAG, "no %u MB for the TT-RAM", (unsigned)settings.tt_ram_mb);
        tos_rom_unmap(&tos);
        emu_set_message("Not enough memory for the TT-RAM: see the log.");
        return false;
    }
    slots_follow_model();                   /* (the hard disk slots' buses: the model's) */
    s_cfg.tos = tos.data;
    s_cfg.tos_size = tos.size;
    s_cfg.start_resolution = settings.resolution;
    s_cfg.resolution_changed = resolution_changed;
    s_cfg.start_hz = ST_START_AS_TOS;
    s_cfg.model = models[settings.model < SETTINGS_MODELS ? settings.model : SETTINGS_MODEL_TT];
    s_cfg.falcon_monitor = monitors[settings.monitor < SETTINGS_MONITORS ? settings.monitor : SETTINGS_MONITOR_VGA];
    /* The TT's monochrome monitor: TT High alone, so TOS's own choice of
     * modes in Set Preferences (any_resolution's patch offers all six)
     */
    bool tt_mono = !falcon() && settings.tt_monitor == SETTINGS_TT_MONITOR_MONO;
    s_cfg.monitor = tt_mono ? ST_MONITOR_MONO : ST_MONITOR_COLOR;
    s_cfg.any_resolution = !tt_mono;
    static const st_fpu_t fpus[] = { ST_FPU_NONE, ST_FPU_68881, ST_FPU_68882 };
    s_cfg.fpu = fpus[settings_fpu() <= SETTINGS_FPU_68882 ? settings_fpu() : SETTINGS_FPU_68882];
    s_cfg.max_cpu_speed = 0;

    bool ok =s_cfg.ram != NULL && s_cfg.rom != NULL && st_init(&s_cfg);
    if (ok) {
        s_tos_version = tos.version;
        /* The clock and its NVRAM as the last run left them (its battery) */
        bool *valid;
        uint8_t *kept = settings_nvram(&valid);
        if (*valid) {
            st_tt_nvram_set(kept);
        }
        st_tt_set_clock_offset(settings.clock_offset);
        st_scc_tx(serial_out);
        st_mfp_tx(mfp_out);
        st_tt_midi_tx(midi_out);
        if (!falcon()) {
            net_start();
            st_lan_tx(net_send);
        }
    }
    tos_rom_unmap(&tos);    /* st_init copied it */
    s_cfg.tos = NULL;
    if (!ok) {
        EMU_LOGE(TAG, "%s setup failed (%u KB ST-RAM, %u MB TT-RAM)", model_names[settings.model],
                 (unsigned)settings_ram_kb(), falcon() ? 0 : (unsigned)settings.tt_ram_mb);
    }
    return ok;
}

static bool halted(void)
{
    st_status_t s;
    st_get_status(&s);
    return s.halted;
}

static void screen_mode(emu_screen_t *mode)
{
    st_screen_mode_t m;
    st_get_screen_mode(&m);
    mode->width = m.width;
    mode->height = m.height;
    mode->hz = m.hz;
    if (m.height == 480 || m.height == 960 || m.height == 240) {
        /* The TT's own modes (TT Low and Medium 480 lines, TT High 960),
         * the Falcon's VGA and overscan ones (480, 240): a 4:3 picture at
         * the window's 600 lines (the ST's modes the machine's 16:10, as
         * sdlste shows them; the Falcon's 200 and 400 lines too)
         */
        mode->view_h = 600;
        mode->view_w = 800;
        mode->smooth = m.height == 960;     /* (TT High shrunk into the window: grey, not rows lost) */
    } else if (m.height == 276) {
        /* A frame with its borders open (416 x 276 low resolution pixels,
         * 832 medium): square pixels as the normal picture's, at the
         * window's 600 lines (esp32ste: the panel's height)
         */
        mode->view_h = 600;
        mode->view_w = 600 * 416 / 276;
    }
}

/* ---- Keyboard and mouse ---- */

/* HID keyboard usages 0x00-0x67 (US positions). 0 = no ST key. */
static const uint8_t usage_to_st[0x68] = {
    [0x04] = 0x1E, [0x05] = 0x30, [0x06] = 0x2E, [0x07] = 0x20,     /* a b c d */
    [0x08] = 0x12, [0x09] = 0x21, [0x0A] = 0x22, [0x0B] = 0x23,     /* e f g h */
    [0x0C] = 0x17, [0x0D] = 0x24, [0x0E] = 0x25, [0x0F] = 0x26,     /* i j k l */
    [0x10] = 0x32, [0x11] = 0x31, [0x12] = 0x18, [0x13] = 0x19,     /* m n o p */
    [0x14] = 0x10, [0x15] = 0x13, [0x16] = 0x1F, [0x17] = 0x14,     /* q r s t */
    [0x18] = 0x16, [0x19] = 0x2F, [0x1A] = 0x11, [0x1B] = 0x2D,     /* u v w x */
    [0x1C] = 0x15, [0x1D] = 0x2C,                                   /* y z */
    [0x1E] = 0x02, [0x1F] = 0x03, [0x20] = 0x04, [0x21] = 0x05,     /* 1 2 3 4 */
    [0x22] = 0x06, [0x23] = 0x07, [0x24] = 0x08, [0x25] = 0x09,     /* 5 6 7 8 */
    [0x26] = 0x0A, [0x27] = 0x0B,                                   /* 9 0 */
    [0x28] = 0x1C,      /* Return */
    [0x29] = 0x01,      /* Esc */
    [0x2A] = 0x0E,      /* Backspace */
    [0x2B] = 0x0F,      /* Tab */
    [0x2C] = 0x39,      /* Space */
    [0x2D] = 0x0C,      /* - */
    [0x2E] = 0x0D,      /* = */
    [0x2F] = 0x1A,      /* [ */
    [0x30] = 0x1B,      /* ] */
    [0x31] = 0x2B,      /* \ */
    [0x32] = 0x2B,      /* non-US # */
    [0x33] = 0x27,      /* ; */
    [0x34] = 0x28,      /* ' */
    [0x35] = 0x29,      /* ` */
    [0x36] = 0x33,      /* , */
    [0x37] = 0x34,      /* . */
    [0x38] = 0x35,      /* / */
    [0x39] = 0x3A,      /* Caps Lock */
    [0x3A] = 0x3B, [0x3B] = 0x3C, [0x3C] = 0x3D, [0x3D] = 0x3E,     /* F1-F4 */
    [0x3E] = 0x3F, [0x3F] = 0x40, [0x40] = 0x41, [0x41] = 0x42,     /* F5-F8 */
    [0x42] = 0x43, [0x43] = 0x44,                                   /* F9 F10 */
    [0x44] = 0x61,      /* F11 -> Undo */
    [0x45] = 0x62,      /* F12 -> Help */
    [0x49] = 0x52,      /* Insert */
    [0x4A] = 0x47,      /* Home -> Clr/Home */
    [0x4B] = 0x62,      /* Page Up -> Help */
    [0x4C] = 0x53,      /* Delete */
    [0x4E] = 0x61,      /* Page Down -> Undo */
    [0x4F] = 0x4D,      /* Right */
    [0x50] = 0x4B,      /* Left */
    [0x51] = 0x50,      /* Down */
    [0x52] = 0x48,      /* Up */
    [0x53] = 0x63,      /* Num Lock -> keypad ( */
    [0x54] = 0x65,      /* keypad / */
    [0x55] = 0x66,      /* keypad * */
    [0x56] = 0x4A,      /* keypad - */
    [0x57] = 0x4E,      /* keypad + */
    [0x58] = 0x72,      /* keypad Enter */
    [0x59] = 0x6D, [0x5A] = 0x6E, [0x5B] = 0x6F,                    /* keypad 1 2 3 */
    [0x5C] = 0x6A, [0x5D] = 0x6B, [0x5E] = 0x6C,                    /* keypad 4 5 6 */
    [0x5F] = 0x67, [0x60] = 0x68, [0x61] = 0x69,                    /* keypad 7 8 9 */
    [0x62] = 0x70,      /* keypad 0 */
    [0x63] = 0x71,      /* keypad . */
#ifdef __APPLE__
    [0x64] = 0x29,      /* Apple ISO ` ~ (left of Z) */
#else
    [0x64] = 0x60,      /* non-US \ (ISO key left of Z) */
#endif
    [0x67] = 0x64,      /* keypad = -> keypad ) */
};

/* Modifier usages $E0-$E7: LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI */
static const uint8_t modifier_to_st[8] = { 0x1D, 0x2A, 0x38, 0, 0x1D, 0x36, 0x38, 0 };

static uint8_t s_modifiers;     /* modifier usages held, bit n = $E0 + n */
static uint8_t s_held_sc[0x68]; /* ST scancode sent on press, so release matches */
static uint8_t s_suppress_shift;/* count of held keys suppressing ST Shift (e.g. Shift+3 -> # on UK TOS) */

static void sync_st_shifts(void)
{
    static bool l_sent, r_sent;
    bool l_want = !s_suppress_shift && (s_modifiers & (1u << 1)) != 0;
    bool r_want = !s_suppress_shift && (s_modifiers & (1u << 5)) != 0;
    if (l_want != l_sent) {
        st_ikbd_key(0x2A, l_want);
        l_sent = l_want;
    }
    if (r_want != r_sent) {
        st_ikbd_key(0x36, r_want);
        r_sent = r_want;
    }
}

static void hid_key(uint8_t usage, bool pressed)
{
    if (usage >= 0xE0 && usage <= 0xE7) {
        /* ST Control and Alternate have one key each: down while either side is */
        int bit = usage - 0xE0;
        uint8_t code = modifier_to_st[bit];
        uint8_t mask = 0;
        for (int i = 0; i < 8; i++) {
            mask |= modifier_to_st[i] == code ? 1u << i : 0;
        }
        bool was = (s_modifiers & mask) != 0;
        s_modifiers = pressed ? s_modifiers | (1u << bit) : s_modifiers & ~(1u << bit);
        bool now = (s_modifiers & mask) != 0;
        if (code == 0x2A || code == 0x36) {
            sync_st_shifts();
        } else if (code && was != now) {
            st_ikbd_key(code, now);
        }
        return;
    }
    if (usage >= sizeof(usage_to_st)) {
        return;
    }
    if (!pressed) {
        uint8_t sc = s_held_sc[usage];
        if (sc) {
            s_held_sc[usage] = 0;
            st_ikbd_key(sc & 0x7F, false);
            if (sc & 0x80) {
                if (s_suppress_shift) s_suppress_shift--;
                sync_st_shifts();
            }
        }
        return;
    }
    uint8_t sc = usage_to_st[usage];
    bool plain_override = false;
    if (s_tos_uk) {
        bool shift = (s_modifiers & ((1u << 1) | (1u << 5))) != 0;
        bool ctrl_alt = (s_modifiers & ((1u << 0) | (1u << 2) | (1u << 4) | (1u << 6))) != 0;
        if (!ctrl_alt) {
            if (usage == 0x31) {
                sc = 0x60;                                      /* \ | on UK TOS */
            } else if (usage == 0x1F && shift) {
                sc = 0x28;                                      /* Shift+2 -> @ */
            } else if (usage == 0x20 && shift) {
                sc = 0x2B;                                      /* Shift+3 -> # (unshifted) */
                plain_override = true;
            } else if (usage == 0x34 && shift) {
                sc = 0x03;                                      /* Shift+' -> " */
            } else if ((usage == 0x35
#ifdef __APPLE__
                        || usage == 0x64
#endif
                        ) && shift) {
                sc = 0x2B;                                      /* Shift+` -> ~ */
            }
        }
    }
    if (sc) {
        if (plain_override) {
            s_suppress_shift++;
            sync_st_shifts();
        }
        s_held_sc[usage] = sc | (plain_override ? 0x80 : 0);
        st_ikbd_key(sc, true);
    }
}

/* A Bluetooth mouse, and the touch screen as a touchpad (the runtime's:
 * its moves come in the ST's pixels, and GEM moves the pointer a pixel a
 * count in every resolution)
 */
static void hid_mouse(int dx, int dy, uint8_t buttons)
{
    st_ikbd_mouse(dx, dy, buttons & 0x01, buttons & 0x02);
}

/* Gamepads (the runtime's): pad 0 (2, 3) the joystick in port 1, pad 1 the
 * one in port 0, the mouse's (any button fire)
 */
static uint8_t s_gamepads[EMU_PADS];

static void gamepad(int pad, const emu_pad_t *p)
{
    s_gamepads[pad] = (uint8_t)((p->buttons & EMU_PAD_UP ? 0x01 : 0) | (p->buttons & EMU_PAD_DOWN ? 0x02 : 0) |
                                (p->buttons & EMU_PAD_LEFT ? 0x04 : 0) | (p->buttons & EMU_PAD_RIGHT ? 0x08 : 0) |
                                (p->buttons & (EMU_PAD_FIRE | EMU_PAD_FIRE2) ? 0x80 : 0));
    if (pad == 1) {
        st_ikbd_joystick(0, s_gamepads[1]);
        return;
    }
    uint8_t b = 0;
    for (int i = 0; i < EMU_PADS; i++) {
        b |= i != 1 ? s_gamepads[i] : 0;
    }
    st_ikbd_joystick(1, b);
}

/* ---- Setup screen choices ---- */

/* The Model row decides the System, ST-RAM, TT-RAM and Monitor rows'
 * buttons (choice_names()): each model keeps its own TOS and ST-RAM
 */
enum { CHOICE_MODEL, CHOICE_TOS, CHOICE_ST_RAM, CHOICE_TT_RAM, CHOICE_MONITOR, CHOICE_FPU };

static const char *const tt_tos_names[] = { "TOS 3.06", "" };
static const char *const falcon_tos_names[] = { "TOS 4.02", "TOS 4.04", "" };   /* (settings.c's order) */
static const char *const tt_st_ram_names[] = { "2 MB", "4 MB", "8 MB", "10 MB", "" };
static const char *const falcon_st_ram_names[] = { "1 MB", "4 MB", "14 MB", "" };
static const char *const tt_tt_ram_names[] = { "None", "4 MB", "16 MB", "64 MB", "128 MB", "256 MB", "" };
static const char *const falcon_tt_ram_names[] = { "None", "" };
static const char *const tt_monitor_names[] = { "Multisync\nevery TT mode", "TTM 194\nmonochrome", "" };
static const char *const falcon_monitor_names[] = { "VGA", "RGB", "TV", "SM124\nmonochrome", "" };
static const char *const tt_fpu_names[] = { "68881", "68882", "" };                  /* (SETTINGS_FPU_* - 1) */
static const char *const falcon_fpu_names[] = { "None", "68881", "68882", "" };      /* (SETTINGS_FPU_*) */

static int model_get(void)
{
    return settings.model;
}

static void model_set(int i)
{
    if (i >= 0 && i < SETTINGS_MODELS) {
        settings.model = i;
        settings_save();
    }
}

static int tos_get(void)
{
    int n;
    const uint8_t *t = settings_model_tos(settings.model, &n);
    for (int i = 0; i < n; i++) {
        if (t[i] == settings_tos()) {
            return i;
        }
    }
    return 0;
}

static void tos_set(int i)
{
    int n;
    const uint8_t *t = settings_model_tos(settings.model, &n);
    if (i >= 0 && i < n) {
        if (falcon()) {
            settings.falcon_tos = t[i];
        } else {
            settings.tos = t[i];
        }
        settings_save();
    }
}

static int list_index(const uint16_t *list, int n, unsigned v)
{
    for (int i = 0; i < n; i++) {
        if (list[i] == v) {
            return i;
        }
    }
    return 0;
}

static int st_ram_get(void)
{
    int n;
    const uint16_t *r = settings_st_ram(settings.model, &n);
    return list_index(r, n, settings_ram_kb());
}

static void st_ram_set(int i)
{
    int n;
    const uint16_t *r = settings_st_ram(settings.model, &n);
    if (i >= 0 && i < n) {
        settings_set_ram_kb(r[i]);
        settings_save();
    }
}

static int tt_ram_get(void)
{
    int n;
    const uint16_t *r = settings_tt_ram(settings.model, &n);
    return falcon() ? 0 : list_index(r, n, settings.tt_ram_mb);
}

static void tt_ram_set(int i)
{
    int n;
    const uint16_t *r = settings_tt_ram(settings.model, &n);
    if (!falcon() && i >= 0 && i < n) {
        settings.tt_ram_mb = r[i];
        settings_save();
    }
}

/* The monitor: the Falcon's four; the TT a multisync one or Atari's TTM
 * 194, TT High alone (the user's request, 2026-12-23: System V's X server
 * runs only on the monochrome monitor)
 */
static int monitor_get(void)
{
    return falcon() ? settings.monitor : settings.tt_monitor;
}

static void monitor_set(int i)
{
    if (falcon() && i >= 0 && i < SETTINGS_MONITORS) {
        settings.monitor = i;
        settings_save();
    } else if (!falcon() && i >= 0 && i < SETTINGS_TT_MONITORS) {
        settings.tt_monitor = i;
        settings_save();
    }
}

/* The FPU: the TT a 68881 or a 68882 (the user's call, 2026-12-17: the
 * TT came with either), the Falcon's socket empty, a 68881 or a 68882 */
static int fpu_get(void)
{
    return falcon() ? settings.falcon_fpu : settings.tt_fpu - SETTINGS_FPU_68881;
}

static void fpu_set(int i)
{
    if (falcon() && i >= SETTINGS_FPU_NONE && i <= SETTINGS_FPU_68882) {
        settings.falcon_fpu = (uint8_t)i;
        settings_save();
    } else if (!falcon() && i >= 0 && i <= 1) {
        settings.tt_fpu = (uint8_t)(SETTINGS_FPU_68881 + i);
        settings_save();
    }
}

static const char *const *choice_names(int i)
{
    bool f = falcon();
    switch (i) {
    case CHOICE_TOS:
        return f ? falcon_tos_names : tt_tos_names;
    case CHOICE_ST_RAM:
        return f ? falcon_st_ram_names : tt_st_ram_names;
    case CHOICE_TT_RAM:
        return f ? falcon_tt_ram_names : tt_tt_ram_names;
    case CHOICE_MONITOR:
        return f ? falcon_monitor_names : tt_monitor_names;
    case CHOICE_FPU:
        return f ? falcon_fpu_names : tt_fpu_names;
    default:
        return NULL;
    }
}

/* The floppy's timing (st_set_floppy_timing()): right away, no restart.
 * Auto: a program's own loader at a real drive's speed, TOS's loads fast
 */
static const char *const floppy_names[] = { "Fast", "Auto", "Real", "" };

static int floppy_get(void)
{
    return settings.floppy;
}

static void floppy_set(int i)
{
    if (i >= SETTINGS_FLOPPY_FAST && i <= SETTINGS_FLOPPY_REAL) {
        settings.floppy = i;    /* run_frame() takes it from here */
        settings_save();
    }
}

static const emu_choice_t choices[] = {
    [CHOICE_MODEL] = { "Model", model_names, model_get, model_set, false },
    [CHOICE_TOS] = { "System", tt_tos_names, tos_get, tos_set, false },
    [CHOICE_ST_RAM] = { "ST-RAM", tt_st_ram_names, st_ram_get, st_ram_set, false },
    [CHOICE_TT_RAM] = { "TT-RAM", tt_tt_ram_names, tt_ram_get, tt_ram_set, false },
    [CHOICE_MONITOR] = { "Monitor", tt_monitor_names, monitor_get, monitor_set, false },
    [CHOICE_FPU] = { "FPU", tt_fpu_names, fpu_get, fpu_set, false },
    { "Floppy", floppy_names, floppy_get, floppy_set, true },   /* live */
};

/* ---- Disks: floppies in A: and B:, hard disk images on ACSI 0, SCSI 0 and 1 ---- */

static const char *const extensions[] = { ".st", ".msa", ".stx", ".img", ".hd", NULL };
#define FLOPPY_BYTES 737280u
#define MIB (1024u * 1024u)
#define AHDI_TEMPLATE "AHDI.IMG"

static const disks_size_t sizes[] = {
    { FLOPPY_BYTES, "720 KiB floppy" },
    { 32 * MIB, "32 MiB hard disk" },
    { 128 * MIB, "128 MiB hard disk" },
    { 256 * MIB, "256 MiB hard disk" },
};

static bool hard_disk_name(const char *name)
{
    size_t n = strlen(name);
    return (n > 4 && !strcasecmp(name + n - 4, ".img")) || (n > 3 && !strcasecmp(name + n - 3, ".hd"));
}

static bool disk_accepts(int drive, const char *name)
{
    return (drive >= FLOPPIES) == hard_disk_name(name);
}

/* Where new hard disks get Atari's AHDI driver from (AHDI 6 drives the
 * TT's SCSI and ACSI alike): ahdi.img in tt/roms
 * (where the boards flash roms/ahdi.img from: esp32ste's roms/README.md
 * prepares it), else a bootable AHDI.IMG among the disk images (the boards'
 * fallback on the SD card). Its path in `path`; false if there's neither.
 */
static bool ahdi_template(char *path, size_t len)
{
    snprintf(path, len, "%s/ahdi.img", emu_rom_dir());
    if (st_ahdi_template(path)) {
        return true;
    }
    disks_path(path, len, AHDI_TEMPLATE);
    return st_ahdi_template(path);
}

static const char *disk_create_unavailable(uint32_t bytes)
{
    if (bytes == FLOPPY_BYTES) {
        return NULL;
    }
    char source[1400];
    return ahdi_template(source, sizeof(source)) ? NULL :
           "To create hard disks, copy a prepared ahdi.img into tt/roms or upload a bootable AHDI.IMG, "
           "then reload this page.";
}

static bool disk_takes_blank(int drive)
{
    return drive < FLOPPIES || disk_create_unavailable(32 * MIB) == NULL;
}

static uint32_t disk_default_size(int drive)
{
    return drive < FLOPPIES ? FLOPPY_BYTES : 32 * MIB;
}

static const char *disk_extension(uint32_t bytes)
{
    return bytes == FLOPPY_BYTES ? ".ST" : ".IMG";
}

static bool slot_insert(int model, int drive, const char *path)
{
    int u;
    slot_kind_t k = slot_kind_of(model, drive, &u);
    return k == K_FLOPPY ? st_floppy_insert(u, path) : k == K_SCSI ? st_scsi_insert(u, path) :
           k == K_IDE ? st_ide_insert(u, path) : st_acsi_insert(0, path);
}

static void slot_eject(int model, int drive)
{
    int u;
    slot_kind_t k = slot_kind_of(model, drive, &u);
    if (k == K_SCSI) {
        st_scsi_eject(u);
    } else if (k == K_IDE) {
        st_ide_eject(u);
    } else if (k == K_ACSI) {
        st_acsi_eject(0);
    } else {
        st_floppy_eject(u);
    }
}

static const char *slot_path(int model, int drive)
{
    int u;
    slot_kind_t k = slot_kind_of(model, drive, &u);
    return k == K_SCSI ? st_scsi_path(u) : k == K_IDE ? st_ide_path(u) : k == K_ACSI ? st_acsi_path(0) :
           st_floppy_path(u);
}

/* The hard disk slots' names for the model, and (a model changed since the
 * images went in) each slot's image moved from its old bus to its new one
 */
static void slots_follow_model(void)
{
    bool f = falcon();
    drive_names[2] = f ? "IDE 0" : "ACSI 0";
    drive_names[3] = "SCSI 0";
    drive_names[4] = f ? "IDE 1" : "SCSI 1";
    if (settings.model == s_disk_model) {
        return;
    }
    for (int d = FLOPPIES; d < DRIVES; d++) {
        const char *old = slot_path(s_disk_model, d);
        if (old != NULL) {
            char path[1400];
            snprintf(path, sizeof(path), "%s", old);
            slot_eject(s_disk_model, d);
            slot_insert(settings.model, d, path);
        }
    }
    s_disk_model = settings.model;
}

static bool disk_insert(int drive, const char *path)
{
    bool ok = slot_insert(settings.model, drive, path);
    uint32_t writes[DRIVES];
    disk_write_counts(writes);
    s_space[drive].writes = writes[drive];
    image_space_count(drive);
    return ok;
}

static void disk_eject(int drive)
{
    slot_eject(settings.model, drive);
    s_space[drive].waiting = false;
    space_set(drive, 0, 0);
}

static const char *disk_path(int drive)
{
    return slot_path(settings.model, drive);
}

static bool disk_write_protected(int drive)
{
    int u;
    slot_kind_t k = slot_kind(drive, &u);
    return k == K_SCSI ? st_scsi_write_protected(u) : k == K_IDE ? st_ide_write_protected(u) :
           k == K_ACSI ? st_acsi_write_protected(0) : st_floppy_write_protected(u);
}

static bool disk_create(const char *path, uint32_t bytes)
{
    if (bytes == FLOPPY_BYTES) {
        return st_floppy_create(path);
    }
    char source[1400];
    return ahdi_template(source, sizeof(source)) && st_ahdi_create(path, source, bytes);
}

/* An .MSA image's unpacked copy goes with it */
static void floppy_removed(const char *path)
{
    char copy[1400];
    st_floppy_unpacked_path(path, copy, sizeof(copy));
    remove(copy);
}

static const disks_config_t disks = {
    .folder = ST_FLOPPY_FOLDER,
    .extensions = extensions,
    .description = "Disk images (.ST, .MSA, .STX; .IMG, .HD hard disks)",
    .title = "Disks",
    .button = "Disks",
    .nvs_namespace = "ttdisks",         /* ("floppy" is sdlste's, in the same settings.ini: its */
                                        /*  disk_d is ACSI 1, the TT's SCSI 0; until 2026-12-18) */
    .drives = DRIVES,
    .drive_names = drive_names,
    .new_prefix = "EMPTY",
    .new_extension = ".ST",
    .sizes = sizes,
    .size_count = sizeof(sizes) / sizeof(sizes[0]),
    .max_upload = 256 * 1024 * 1024,
    .insert = disk_insert,
    .eject = disk_eject,
    .path = disk_path,
    .write_protected = disk_write_protected,
    .create = disk_create,
    .removed = floppy_removed,
    .accepts = disk_accepts,
    .takes_blank = disk_takes_blank,
    .default_size = disk_default_size,
    .extension_for = disk_extension,
    .create_unavailable = disk_create_unavailable,
};

/* ---- Status ----
 *
 * The machine card on the web page: the chips' state now, from the core's
 * status getters (plain values, read on the web server's task). The whole
 * /api/status reply has 4 KB (esp32emu's STATUS_SIZE): the rows are short.
 */

static uint32_t peek32(uint32_t address)
{
    return ((uint32_t)st_peek16(address) << 16) | st_peek16(address + 2);
}

/* An MFP timer: its rate, or what it counts */
static void timer_text(char *buf, size_t len, const st_mfp_status_t *m, int t)
{
    static const uint16_t prescale[8] = { 1, 4, 10, 16, 50, 64, 100, 200 };
    unsigned mode = m->timer_mode[t], data = m->timer_data[t] ? m->timer_data[t] : 256;
    char name = "ABCD"[t];
    if (mode == 0) {
        snprintf(buf, len, "Timer %c (stopped)", name);
    } else if (mode == 8 && t == 1) {
        snprintf(buf, len, data == 1 ? "Timer B each line" : "Timer B every %u lines", data);
    } else if (mode == 8) {
        snprintf(buf, len, "Timer %c every %u sound frames", name, data);
    } else {
        snprintf(buf, len, "Timer %c %lu Hz", name, (2457600ul / prescale[mode & 7] + data / 2) / data);
    }
}

static void status_rows(emu_json_t *j)
{
    static char text[1024];             /* (the web server's task: not on its stack) */
    size_t n;
    st_status_t s;
    st_get_status(&s);

    uint16_t ram_kb = s_cfg.ram_size / 1024;
    char ram[48];
    float mhz = ST_MHZ(st_cpu_speed());
    if (falcon()) {
        static const char *const monitor[SETTINGS_MONITORS] = { "VGA", "RGB", "TV", "SM124 monochrome" };
        snprintf(ram, sizeof(ram), "%u MB ST-RAM", ram_kb / 1024);
        snprintf(text, sizeof(text), "Atari Falcon030: a 68030 at %.0f MHz%s, %s, the Videl on a%s %s monitor, "
                 "the DSP56001, the sound matrix, YM2149, the blitter, the SCC, the MC146818, IDE, SCSI", mhz,
                 settings.falcon_fpu == SETTINGS_FPU_68882 ? " with a 68882" :
                 settings.falcon_fpu == SETTINGS_FPU_68881 ? " with a 68881" : "", ram,
                 settings.monitor == SETTINGS_MONITOR_RGB ? "n" : "", monitor[settings.monitor % SETTINGS_MONITORS]);
    } else {
        snprintf(ram, sizeof(ram), "%u MB ST-RAM, %u MB TT-RAM", ram_kb / 1024, (unsigned)(s_cfg.tt_ram_size >> 20));
        snprintf(text, sizeof(text), "Atari TT030: a 68030 at %.0f MHz with a %s, %s, %s, YM2149, DMA sound, "
                 "a second MFP, the SCC, the MC146818, SCSI", mhz,
                 settings.tt_fpu == SETTINGS_FPU_68881 ? "68881" : "68882", ram,
                 settings.tt_monitor == SETTINGS_TT_MONITOR_MONO ? "the TTM 194 monochrome monitor (TT High)"
                                                                 : "a multisync monitor");
    }
    emu_json_row(j, "System", text);

    /* TOS's header: os_date $MMDDYYYY at $18, os_conf (country << 1 | PAL) at $1C */
    static const char *const countries[] = {
        "US", "German", "French", "UK", "Spanish", "Italian", "Swedish", "Swiss French", "Swiss German",
        "Turkish", "Finnish", "Norwegian", "Danish", "Saudi", "Dutch", "Czech", "Hungarian",
    };
    unsigned country = st_peek16(s.rom_base + 0x1C) >> 1;
    bool known = country < sizeof(countries) / sizeof(countries[0]);
    n = snprintf(text, sizeof(text), "TOS %x.%02x (%s%s%x), %lu KB at $%06lX", s_tos_version >> 8,
                 s_tos_version & 0xFF, known ? countries[country] : country == 127 ? "multilingual" : "",
                 known || country == 127 ? ", " : "", st_peek16(s.rom_base + 0x1A),
                 (unsigned long)(s.rom_size / 1024), (unsigned long)s.rom_base);
    if (!falcon() && n < sizeof(text)) {        /* (the Falcon's rate is its NVRAM's boot mode's) */
        snprintf(text + n, sizeof(text) - n, ", starts at %s",
                 st_peek16(s.rom_base + 0x1C) & 1 ? "50 Hz (PAL)" : "60 Hz (US)");
    }
    emu_json_row(j, "ROM", text);

    /* The MMU's banks (%00 128 KB, %01 512 KB, %10 2 MB), TOS's program area */
    static const char *const banks[4] = { "128 KB", "512 KB", "2 MB", "?" };
    static const uint32_t bank_kb[4] = { 128, 512, 2048, 0 };
    unsigned bank0 = (s.mmu_config >> 2) & 3, bank1 = s.mmu_config & 3;
    if (ram_kb > 4096 || falcon()) {
        n = snprintf(text, sizeof(text), "%u MB of ST-RAM", ram_kb / 1024);   /* (past the ST's banks) */
    } else if (ram_kb <= bank_kb[bank0]) {
        n = snprintf(text, sizeof(text), "MMU $%02X: one %s bank", s.mmu_config, banks[bank0]);
    } else if (bank0 == bank1) {
        n = snprintf(text, sizeof(text), "MMU $%02X: two %s banks", s.mmu_config, banks[bank0]);
    } else {
        n = snprintf(text, sizeof(text), "MMU $%02X: %s and %s banks", s.mmu_config, banks[bank0], banks[bank1]);
    }
    uint32_t membot = peek32(0x432), memtop = peek32(0x436);
    if (memtop != 0 && n < sizeof(text)) {
        snprintf(text + n, sizeof(text) - n, "; programs $%06lX-$%06lX", (unsigned long)membot, (unsigned long)memtop);
    }
    emu_json_row(j, "Memory", text);
    uint32_t ram_free, ram_largest;
    if (st_ram_free(&ram_free, &ram_largest)) {
        n = snprintf(text, sizeof(text), "%lu KB of %s", (unsigned long)(ram_free / 1024), ram);
        if (ram_largest < ram_free) {
            snprintf(text + n, sizeof(text) - n, " <span class=\"dim\">(largest block %lu KB)</span>",
                     (unsigned long)(ram_largest / 1024));
        }
        uint64_t total = (uint64_t)s_cfg.ram_size + s_cfg.tt_ram_size;     /* (GEMDOS's pools: both) */
        emu_json_row_bar(j, "Free RAM", text, ram_free < total ? 100 - (int)(ram_free * 100 / total) : 0);
    }

    /* The TT shifter's mode, by the picture's size; the Falcon's as the
     * Videl shows it
     */
    st_screen_mode_t sm;
    st_get_screen_mode(&sm);
    char falcon_mode[96];
    snprintf(falcon_mode, sizeof(falcon_mode), "%d × %d, %s, %d Hz", sm.width, sm.height,
             sm.planes == 16 ? "true colour (65536 colours)" : sm.planes == 8 ? "256 colours" :
             sm.planes == 4 ? "16 colours" : sm.planes == 2 ? "4 colours" : "2 colours", sm.hz);
    const char *mode = falcon() ? falcon_mode : sm.width == 320 && sm.height == 200 ? "ST Low: 320 × 200, 16 colours" :
                       sm.width == 640 && sm.height == 200 ? "ST Medium: 640 × 200, 4 colours" :
                       sm.width == 640 && sm.height == 400 ? "ST High: 640 × 400, black and white" :
                       sm.width == 640 && sm.height == 480 ? "TT Medium: 640 × 480, 16 colours" :
                       sm.width == 320 && sm.height == 480 ? "TT Low: 320 × 480, 256 colours" :
                       sm.width == 1280 ? "TT High: 1280 × 960, black and white" : "?";
    emu_json_row(j, "Screen", mode);

    /* The colours the mode shows as swatches (TT Low's 256 narrower) */
    static char pal[256 * 40 + 64];
    static uint16_t colours[256];
    if (falcon()) {
        /* The Falcon's: $RRGGBB (6 bits a gun), or none in true colour */
        static uint32_t rgb[256];
        int count = st_falcon_palette(rgb);
        size_t pn = count == 0 ? snprintf(pal, sizeof(pal), "none: true colour, each pixel its own (5-6-5)") :
                                 snprintf(pal, sizeof(pal), "%d of 262144 colours: ", count);
        for (int i = 0; i < count && pn < sizeof(pal); i++) {
            pn += snprintf(pal + pn, sizeof(pal) - pn, count == 256 ? "<b style=\"background:#%06x\">&nbsp;</b>" :
                          "<b style=\"background:#%06x\">&nbsp;&nbsp;&nbsp;</b> ", (unsigned)rgb[i]);
        }
        emu_json_row(j, "Palette", pal);
        goto sound;
    }
    int count = st_tt_palette(colours);
    size_t pn = count == 2 ? snprintf(pal, sizeof(pal), "%s: ", colours[0] ? "Black on white" : "White on black") :
               count == 256 ? snprintf(pal, sizeof(pal), "256 of 4096 colours: ") :
                              snprintf(pal, sizeof(pal), "%d of 4096 colours: ", count);
    for (int i = 0; i < count && pn < sizeof(pal); i++) {
        pn += snprintf(pal + pn, sizeof(pal) - pn, count == 256 ? "<b style=\"background:#%03x\">&nbsp;</b>" :
                      "<b style=\"background:#%03x\">&nbsp;&nbsp;&nbsp;</b> ", colours[i]);
    }
    emu_json_row(j, "Palette", pal);

sound:;
    /* The YM2149's channels sounding (2 MHz / 16 / period), the DMA sound,
     * the LMC1992's volume
     */
    st_sound_status_t a;
    st_get_sound_status(&a);
    n = snprintf(text, sizeof(text), "YM2149");
    int sounding = 0;
    for (int c = 0; c < 3 && n < sizeof(text); c++) {
        bool tone = !(a.ym[7] & (1 << c)), noise = !(a.ym[7] & (8 << c));
        unsigned volume = a.ym[8 + c] & 0x1F;
        if ((!tone && !noise) || volume == 0) {
            continue;
        }
        unsigned period = a.ym[c * 2] | ((a.ym[c * 2 + 1] & 15) << 8);
        char what[32], level[16];
        if (tone) {
            snprintf(what, sizeof(what), "%u Hz%s", 125000 / (period ? period : 1), noise ? " + noise" : "");
        } else {
            snprintf(what, sizeof(what), "noise");
        }
        snprintf(level, sizeof(level), volume & 0x10 ? "envelope" : "volume %u", volume);
        n += snprintf(text + n, sizeof(text) - n, "%s %c %s, %s", sounding++ ? ";" : ":", 'A' + c, what, level);
    }
    if (!sounding && n < sizeof(text)) {
        n += snprintf(text + n, sizeof(text) - n, " silent");
    }
    if (falcon() && n < sizeof(text)) {
        /* The Falcon's sound matrix: what plays, at what rate, into the DAC */
        static const char *const sources[4] = { "DMA", "the DSP", "the external input", "the ADC" };
        st_falcon_sound_t fsnd;
        st_falcon_sound_status(&fsnd);
        if (fsnd.play && n < sizeof(text)) {
            n += snprintf(text + n, sizeof(text) - n, "; DMA %.1f kHz %s%s, %d track%s%s", fsnd.rate / 1000.0,
                          fsnd.bits16 ? "16-bit" : fsnd.mono ? "8-bit mono" : "8-bit", fsnd.bits16 || !fsnd.mono ? " stereo" : "",
                          fsnd.tracks, fsnd.tracks > 1 ? "s" : "", fsnd.play_loop ? ", looping" : "");
        } else if (n < sizeof(text)) {
            n += snprintf(text + n, sizeof(text) - n, "; DMA off");
        }
        if (fsnd.record && n < sizeof(text)) {
            n += snprintf(text + n, sizeof(text) - n, ", recording");
        }
        if (fsnd.dsp_connected && n < sizeof(text)) {
            n += snprintf(text + n, sizeof(text) - n, "; the DSP's SSI at %.1f kHz", fsnd.dsp_rate / 1000.0);
        }
        if (n < sizeof(text)) {
            n += snprintf(text + n, sizeof(text) - n, "; the DAC hears %s%s%s", sources[fsnd.dac_source & 3],
                          (fsnd.codec_in & 1) && fsnd.adc_in ? " and the YM" : "", fsnd.codec_in & 2 ? "" : " (muted)");
        }
        emu_json_row(j, "Sound", text);
        goto sound_done;
    }
    if ((a.dma_control & 1) && n < sizeof(text)) {
        static const char *const rates[4] = { "6.3", "12.5", "25", "50" };
        n += snprintf(text + n, sizeof(text) - n, "; DMA %s kHz %s%s", rates[a.dma_mode & 3],
                      (a.dma_mode & 0x80) ? "mono" : "stereo", (a.dma_control & 2) ? ", looping" : "");
    } else if (n < sizeof(text)) {
        n += snprintf(text + n, sizeof(text) - n, "; DMA off");
    }
    if ((a.master_db || a.left_db || a.right_db) && n < sizeof(text)) {
        n += snprintf(text + n, sizeof(text) - n, "; volume %d dB (L %d, R %d)", a.master_db, a.left_db,
                      a.right_db);
    }
    if (a.mix != 1 && n < sizeof(text)) {
        snprintf(text + n, sizeof(text) - n, a.mix == 2 ? "; YM off" : "; YM at -12 dB");
    }
    emu_json_row(j, "Sound", text);
sound_done:;

    /* What the 68000 takes (HBL 2, VBL 4, the MFP 6) and the MFP's
     * enabled channels; the RS-232 ones as one
     */
    static const char *const channels[16] = {
        "printer", NULL, NULL, "blitter", NULL, NULL, "keyboard/MIDI", "disk",
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, "mono/DMA sound",
    };
    static const int8_t channel_timer[16] = { -1, -1, -1, -1, 3, 2, -1, -1, 1, -1, -1, -1, -1, 0, -1, -1 };
    st_mfp_status_t m;
    st_get_mfp_status(&m);
    unsigned ipl = (s.sr >> 8) & 7;
    n = snprintf(text, sizeof(text), "Mask %u (%s); MFP:", ipl,
                 ipl < 2 ? "HBL, VBL, MFP on" : ipl < 4 ? "VBL, MFP on" : ipl < 6 ? "MFP on" : "all off");
    int listed = 0;
    for (int ch = 0; ch < 16 && n < sizeof(text); ch++) {
        if (!(m.enabled & (1u << ch))) {
            continue;
        }
        char timer[48];
        const char *name = channels[ch];
        if (channel_timer[ch] >= 0) {
            timer_text(timer, sizeof(timer), &m, channel_timer[ch]);
            name = timer;
        }
        if (name) {
            n += snprintf(text + n, sizeof(text) - n, "%s %s", listed++ ? "," : "", name);
        }
    }
    if ((m.enabled & 0x5E06) && n < sizeof(text)) {
        n += snprintf(text + n, sizeof(text) - n, "%s RS-232", listed++ ? "," : "");
    }
    if (!listed && n < sizeof(text)) {
        snprintf(text + n, sizeof(text) - n, " none");
    }
    emu_json_row(j, "Interrupts", text);

    emu_json_row(j, "Keyboard", "By position, in TOS's layout; Alt Alternate, F11/Page Down Undo, F12/Page Up Help, "
                 "Home Clr/Home, Num Lock (, keypad = )");

    /* The keyboard processor: the mouse and joysticks as TOS asked, its clock */
    static const char *const mouse_modes[4] = { "relative", "absolute", "as cursor keys", "off" };
    static const char *const joystick_modes[3] = { "as events", "when asked", "off" };
    st_ikbd_status_t k;
    st_get_ikbd_status(&k);
    time_t when = (time_t)k.clock;
    struct tm tm;
    localtime_r(&when, &tm);
    snprintf(text, sizeof(text), "Mouse %s%s; joysticks %s%s; clock %04d-%02d-%02d %02d:%02d:%02d",
             mouse_modes[k.mouse_mode & 3],
             (k.buttons & 3) == 3 ? ", both buttons down" : (k.buttons & 2) ? ", left button down" :
             (k.buttons & 1) ? ", right button down" : "",
             joystick_modes[k.joystick_mode < 3 ? k.joystick_mode : 2], k.paused ? "; output paused" : "",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    emu_json_row(j, "IKBD", text);

    n = snprintf(text, sizeof(text), falcon() ? "A:, B: WD1772 (.ST, .MSA, .STX); IDE 0, SCSI 0, IDE 1 (.IMG, .HD)" :
                 "A:, B: WD1772 (.ST, .MSA, .STX); ACSI 0, SCSI 0, 1 (.IMG, .HD: an NCR 5380)");
    if (s_cfg.hd_path != NULL) {
        snprintf(text + n, sizeof(text) - n,
                 "; %c: the data folder (GEMDOS, through the emulator's cartridge EMUDRIVE.TOS)", st_hd_drive());
    }
    emu_json_row(j, "Disks", text);

    n = 0;
    text[0] = 0;
    for (int i = 0; i < SERIAL_LINES && n < sizeof(text); i++) {
        /* (the Falcon's ports are the SCC's: B its Modem, A its LAN; its
         * MFP's USART has no connector, its second MFP none) */
        const char *name = !falcon() || s_lines[i].kind == LINE_MIDI ? s_lines[i].name :
                           s_lines[i].kind == LINE_MFP ? NULL : s_lines[i].channel ? "Modem (SCC B)" : "LAN (SCC A)";
        if (name == NULL) {
            continue;
        }
        n += snprintf(text + n, sizeof(text) - n, "%s%s: 127.0.0.1:%d%s", n ? "; " : "", name,
                      s_lines[i].port, s_listen[i] < 0 ? " (not open)" : s_client[i] >= 0 ? " (connected)" : "");
    }
    emu_json_row(j, "Serial", text);

    if (!falcon()) {
        st_lan_status_t ls;
        st_lan_status(&ls);
        int k = snprintf(text, sizeof(text), "Riebl VME LAN card %02x:%02x:%02x:%02x:%02x:%02x%s", ls.mac[0], ls.mac[1],
                         ls.mac[2], ls.mac[3], ls.mac[4], ls.mac[5], ls.running ? " (running)" : " (stopped)");
        if (s_net) {
            usernet_stats_t ns;
            usernet_stats(s_net, &ns);
            unsigned a = ns.net >> 24, b = (ns.net >> 16) & 255, c = (ns.net >> 8) & 255;
            k += snprintf(text + k, sizeof(text) - (size_t)k, "; NAT %u.%u.%u.0/24, gateway %u.%u.%u.2 (this computer); "
                          "the TT ", a, b, c, a, b, c);
            if (ns.guest_seen) {
                k += snprintf(text + k, sizeof(text) - (size_t)k, "%u.%u.%u.%u", (unsigned)(ns.guest_ip >> 24),
                              (unsigned)((ns.guest_ip >> 16) & 255), (unsigned)((ns.guest_ip >> 8) & 255),
                              (unsigned)(ns.guest_ip & 255));
            } else {
                k += snprintf(text + k, sizeof(text) - (size_t)k, "not seen yet");
            }
            k += snprintf(text + k, sizeof(text) - (size_t)k, "; frames %u in, %u out", (unsigned)ns.frames_in,
                          (unsigned)ns.frames_out);
            for (int i = 0; i < s_net_cfg.nfwd && k < (int)sizeof(text) - 40; i++) {
                k += snprintf(text + k, sizeof(text) - (size_t)k, "%s127.0.0.1:%u &rarr; %u", i ? ", " : "; ",
                              (unsigned)s_net_cfg.fwd[i].host_port, (unsigned)s_net_cfg.fwd[i].guest_port);
            }
        } else {
            snprintf(text + k, sizeof(text) - (size_t)k, "; no network (usernet couldn't start: the log says why)");
        }
        emu_json_row(j, "Network", text);
    }
}

static void status(emu_json_t *j, int section)
{
    char text[160];
    if (section == EMU_STATUS_ROWS) {
        status_rows(j);
        return;
    }
    st_floppy_status_t fs;
    st_floppy_status(&fs);
    for (int d = 0; d < FLOPPIES; d++) {
        const char *name = disks_name(d);
        snprintf(text, sizeof(text), "track %d", fs.track[d]);
        uint64_t free_bytes, size = space_get(d, &free_bytes);
        emu_json_drive_space(j, drive_names[d], name, st_floppy_write_protected(d), fs.light == d,
                             fs.reads[d], fs.writes[d], name ? text : NULL, free_bytes, size);
    }
    st_acsi_status_t as;
    st_scsi_status_t ss;
    st_ide_status_t is;
    st_acsi_status(&as);
    st_scsi_status(&ss);
    st_ide_status(&is);
    for (int d = ACSI_DRIVE; d < DRIVES; d++) {
        const char *name = disks_name(d);
        if (name == NULL) {
            continue;
        }
        int id;
        slot_kind_t k = slot_kind(d, &id);
        uint64_t bytes = k == K_SCSI ? st_scsi_size(id) : k == K_IDE ? st_ide_size(id) : st_acsi_size(0);
        snprintf(text, sizeof(text), "%llu %s hard disk", (unsigned long long)(bytes >> (bytes >= 1 << 20 ? 20 : 10)),
                 bytes >= 1 << 20 ? "MB" : "KB");
        uint64_t free_bytes, size = space_get(d, &free_bytes);
        if (k == K_SCSI) {
            emu_json_drive_space(j, drive_names[d], name, st_scsi_write_protected(id), ss.light == id,
                                 ss.reads[id], ss.writes[id], text, free_bytes, size);
        } else if (k == K_IDE) {
            emu_json_drive_space(j, drive_names[d], name, st_ide_write_protected(id), is.light == id,
                                 is.reads[id], is.writes[id], text, free_bytes, size);
        } else {
            emu_json_drive_space(j, drive_names[d], name, st_acsi_write_protected(0), as.light == 0,
                                 as.reads[0], as.writes[0], text, free_bytes, size);
        }
    }
    if (s_cfg.hd_path != NULL) {
        char last[100], letter[3] = { st_hd_drive(), ':', 0 };
        const char *verb = st_hd_last_file(last, sizeof(last));
        if (verb) {
            snprintf(text, sizeof(text), "last %s: %s", verb, last);
        }
        uint64_t free_bytes, size = space_get(SPACE_SD, &free_bytes);
        emu_json_drive_space(j, letter, "data folder", false, false, 0, 0, verb ? text : "no files used yet",
                             free_bytes, size);
    }
}

/* ---- Console ---- */

static void console_info(char *buf, size_t len)
{
    st_status_t s;
    st_get_status(&s);
    uint32_t v_bas_ad = ((uint32_t)st_peek16(0x44E) << 16) | st_peek16(0x450);
    snprintf(buf, len, "frames %lu PC $%06lx SR $%04x hz_200 %lu v_bas_ad $%06lx bus errors %lu cpu %.1f MHz",
             (unsigned long)s.frames, (unsigned long)s.pc, s.sr, (unsigned long)s.hz_200,
             (unsigned long)v_bas_ad, (unsigned long)s.bus_errors, ST_MHZ(st_cpu_speed()));
}

/*   k <hex scancode>   tap a key
 *   m <dx> <dy> <btn>  move the mouse, btn bit 0 left, bit 1 right
 *   j <hex>            joystick in port 1, held until the next j: bit 0 up, 1 down,
 *                      2 left, 3 right, 7 fire
 *   R <tos> <ST-RAM KB> <TT-RAM MB | monitor> [TT monitor]  restart: TOS 0
 *                      3.06 a TT with that TT-RAM (and monitor: 0 multisync,
 *                      1 TTM 194), 2 4.04 or 3 4.02 a Falcon with monitor
 *                      0 VGA, 1 RGB, 2 TV, 3 SM124
 *   T <text>           type it (\n Return), after what's still being typed
 */
static bool console_command(const char *line)
{
    switch (line[0]) {
    case 'T': {
        char text[256];
        const char *s = line + 1;
        while (*s == ' ') {
            s++;
        }
        size_t n = 0;
        for (; *s && n < sizeof(text) - 1; s++) {
            if (s[0] == '\\' && s[1] == 'n') {
                text[n++] = '\n';
                s++;
            } else {
                text[n++] = *s;
            }
        }
        text[n] = 0;
        st_type(text);
        return true;
    }
    case 'k': {
        unsigned code = strtoul(line + 1, NULL, 16);
        st_ikbd_key(code, true);
        usleep((60) * 1000);
        st_ikbd_key(code, false);
        return true;
    }
    case 'm': {
        int dx = 0, dy = 0, buttons = 0;
        sscanf(line + 1, "%d %d %d", &dx, &dy, &buttons);
        st_ikbd_mouse(dx, dy, buttons & 1, buttons & 2);
        return true;
    }
    case 'j':
        st_ikbd_joystick(1, strtoul(line + 1, NULL, 16));
        return true;
    case 'R': {
        /* R <tos> <ST-RAM KB> <TT-RAM MB | monitor> [TT monitor]: restart
         * as that, the TOS saying the model (0 3.06: a TT with that TT-RAM,
         * and the monitor if given, 0 multisync, 1 the TTM 194; 2 4.04, 3
         * 4.02: a Falcon with that monitor, 0 VGA, 1 RGB, 2 TV, 3 SM124);
         * sizes the rows have
         */
        int tos = 0, st_kb = 0, last = -1, tt_monitor = -1, n, k;
        int got = sscanf(line + 1, "%d %d %d %d", &tos, &st_kb, &last, &tt_monitor);
        if (got < 3 || settings_tos_model(tos) < 0) {
            return true;
        }
        int model = settings_tos_model(tos);
        const uint16_t *st_list = settings_st_ram(model, &n);
        for (k = 0; k < n && st_list[k] != st_kb; k++) {
        }
        bool ok = k < n;
        if (model == SETTINGS_MODEL_TT) {
            const uint16_t *tt_list = settings_tt_ram(model, &n);
            for (k = 0; k < n && tt_list[k] != last; k++) {
            }
            ok &= k < n && (got < 4 || (tt_monitor >= 0 && tt_monitor < SETTINGS_TT_MONITORS));
        } else {
            ok &= last >= 0 && last < SETTINGS_MONITORS;
        }
        if (ok) {
            settings.model = model;
            if (model == SETTINGS_MODEL_FALCON) {
                settings.falcon_tos = tos;
                settings.monitor = last;
            } else {
                settings.tos = tos;
                settings.tt_ram_mb = last;
                if (got == 4) {
                    settings.tt_monitor = (uint8_t)tt_monitor;
                }
            }
            settings_set_ram_kb(st_kb);
            settings_save();
            emu_restart();
        }
        return true;
    }
    default:
        return false;
    }
}

/* ---- The machine ---- */

static const emu_machine_t machine = {
    .name = "Atari TT and Falcon",
    .short_name = "TT",
    .view_width = 960,
    .scale = EMU_SCALE_NEAREST,
    .reserve_memory = reserve_memory,
    .storage = storage,
    .start = start,
    .reset = st_reset,
    .run_frame = run_frame,
    .halted = halted,
    .screen_mode = screen_mode,
    .screen_signature = st_screen_signature,
    .render_line = st_render_line_rgb565,
    .line_key = st_line_key,
    .audio_hz = ST_AUDIO_HZ,
    .audio_enable = st_audio_enable,
    .audio_render = st_audio_render,
    .audio_pending = st_audio_pending,
    .hid_key = hid_key,
    .hid_mouse = hid_mouse,
    .touchpad = hid_mouse,
    .gamepad = gamepad,
    .choices = choices,
    .choice_count = sizeof(choices) / sizeof(choices[0]),
    .choice_names = choice_names,
    .disks = &disks,
    .status = status,
    .console_info = console_info,
    .console_command = console_command,
    .typing = st_typing,
    .every_second = every_second,
};

int main(int argc, char **argv)
{
    return emu_main(&machine, argc, argv);
}
