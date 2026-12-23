#pragma once

#include <stdbool.h>
#include <stdint.h>

/* The machine: the TT030 or the Falcon030 (the Model row) */
enum { SETTINGS_MODEL_TT, SETTINGS_MODEL_FALCON, SETTINGS_MODELS };

/* The TOS images, each tt/roms/<name>.img (settings_tos_partition()):
 * TOSEC's TOS 3.06 (UK; no US one in the set) for the TT; 4.02 and 4.04
 * (both multilingual) for the Falcon. The numbers are the settings file's
 * and the console's `R`: 1 was the German 3.06 (gone since 2026-12-17, the
 * user's call; a saved 1 reads as the default)
 */
enum { TOS_306 = 0, TOS_404 = 2, TOS_402 = 3, TOS_IMAGES = 4 };

/* The 68030's coprocessor (the FPU row; the core's st_fpu_t) */
enum { SETTINGS_FPU_NONE, SETTINGS_FPU_68881, SETTINGS_FPU_68882 };

/* The Falcon's monitors (the Monitor row; the core's st_falcon_monitor_t) */
enum { SETTINGS_MONITOR_VGA, SETTINGS_MONITOR_RGB, SETTINGS_MONITOR_TV, SETTINGS_MONITOR_MONO, SETTINGS_MONITORS };

/* The TT's monitors (the Monitor row): a multisync one, every TT mode (the
 * monochrome-detect line following the mode), or Atari's TTM 194, TT High
 * alone (the line always monochrome; System V's X server needs it)
 */
enum { SETTINGS_TT_MONITOR_MULTISYNC, SETTINGS_TT_MONITOR_MONO, SETTINGS_TT_MONITORS };

/* Machine settings kept in the settings file (section "tt"): a TT030 with
 * TOS 3.06 (UK), 4 MB of ST-RAM, 4 MB of TT-RAM and a multisync monitor;
 * a Falcon030 with TOS
 * 4.04, 4 MB and a VGA monitor
 */
typedef struct {
    uint8_t model;          /* SETTINGS_MODEL_* */
    uint8_t tos;            /* TOS_*: the TT's */
    uint8_t falcon_tos;     /* TOS_*: the Falcon's */
    uint16_t st_ram_kb;     /* the TT's: 2048, 4096, 8192 or 10240 */
    uint16_t falcon_ram_kb; /* the Falcon's: 1024, 4096 or 14336 */
    uint16_t tt_ram_mb;     /* 0, 4, 16, 64, 128, 256 */
    uint8_t monitor;        /* the Falcon's: SETTINGS_MONITOR_* */
    uint8_t tt_monitor;     /* the TT's: SETTINGS_TT_MONITOR_* */
    uint8_t tt_fpu;         /* the TT's: SETTINGS_FPU_68881 or _68882 */
    uint8_t falcon_fpu;     /* the Falcon's socket: SETTINGS_FPU_* (none: a stock one's) */
    int8_t resolution;      /* last desktop resolution, -1 none (Getrez's: 0-2, the TT's 4, 6, 7) */
    uint8_t floppy;         /* floppy timing: SETTINGS_FLOPPY_FAST, _AUTO, _REAL */
    /* The MC146818 across runs, each machine's own: its NVRAM (registers
     * 14-63, TOS 3's and 4's settings) and how far its clock is from the
     * host's
     */
    uint8_t nvram[50];
    bool nvram_valid;       /* (none kept yet: the chip's power-on contents) */
    uint8_t falcon_nvram[50];
    bool falcon_nvram_valid;
    int64_t clock_offset;   /* seconds */
} settings_t;

enum { SETTINGS_FLOPPY_FAST, SETTINGS_FLOPPY_AUTO, SETTINGS_FLOPPY_REAL };

extern settings_t settings;

void settings_load(void);
void settings_save(void);

/* The rows' values, in their order (*n of them), the model's */
const uint16_t *settings_st_ram(int model, int *n);    /* KB */
const uint16_t *settings_tt_ram(int model, int *n);    /* MB */
const uint8_t *settings_model_tos(int model, int *n);  /* TOS_* */

/* The chosen model's: its TOS, ST-RAM, NVRAM */
int settings_tos(void);
uint16_t settings_ram_kb(void);
void settings_set_ram_kb(uint16_t kb);
uint8_t *settings_nvram(bool **valid);

/* The chosen TOS's image name (tos306, tos404, ...), and its "TOS 3.06" */
const char *settings_tos_partition(void);
const char *settings_tos_name(int tos);
/* The model a TOS belongs to, -1 none (the console's R) */
int settings_tos_model(int tos);

/* The chosen model's FPU: SETTINGS_FPU_* */
int settings_fpu(void);
