#pragma once

#include <stdbool.h>
#include <stdint.h>

/* The machine: the TT030 now, the Falcon030 later (sdltt's TODO.md) */
enum { SETTINGS_MODEL_TT, SETTINGS_MODELS };

/* The TOS images, each tt/roms/<name>.img (settings_tos_partition()):
 * TOSEC's TOS 3.06, UK and German (no US one in the set)
 */
enum { TOS_306, TOS_306_DE, TOS_IMAGES };

/* Machine settings kept in the settings file (section "tt"): a TT030 with
 * TOS 3.06 (UK), 4 MB of ST-RAM and 4 MB of TT-RAM
 */
typedef struct {
    uint8_t model;          /* SETTINGS_MODEL_* */
    uint8_t tos;            /* TOS_* */
    uint16_t st_ram_kb;     /* 2048, 4096, 8192 or 10240 */
    uint16_t tt_ram_mb;     /* 0, 4, 16, 64, 128, 256 */
    int8_t resolution;      /* last desktop resolution, -1 none (the ST's 0-2; the TT's later) */
    uint8_t floppy;         /* floppy timing: SETTINGS_FLOPPY_FAST, _AUTO, _REAL */
    /* The MC146818 across runs: its NVRAM (registers 14-63, TOS 3's
     * settings) and how far its clock is from the host's
     */
    uint8_t nvram[50];
    bool nvram_valid;       /* (none kept yet: the chip's power-on contents) */
    int64_t clock_offset;   /* seconds */
} settings_t;

enum { SETTINGS_FLOPPY_FAST, SETTINGS_FLOPPY_AUTO, SETTINGS_FLOPPY_REAL };

extern settings_t settings;

void settings_load(void);
void settings_save(void);

/* The rows' values, in their order (*n of them) */
const uint16_t *settings_st_ram(int *n);    /* KB */
const uint16_t *settings_tt_ram(int *n);    /* MB */

/* The chosen TOS's image name (tos306, tos306de), and its "TOS 3.06 (UK)" */
const char *settings_tos_partition(void);
const char *settings_tos_name(int tos);
