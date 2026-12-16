#include <stdbool.h>
#include "emu/log.h"
#include "emu/nvs.h"
#include "settings.h"

#define NAMESPACE   "tt"

static const char *TAG = "settings";

settings_t settings;

/* ST-RAM as the TT came with it (2 MB) or as most were expanded (4 MB; the
 * core's ST-RAM ends at 4 MB for now: the TT's 8 and 10 MB later), TT-RAM
 * none to 64 MB (the TT took up to 256)
 */
static const uint16_t st_ram[] = { 2048, 4096 };
static const uint16_t tt_ram[] = { 0, 4, 16, 64 };

const uint16_t *settings_st_ram(int *n)
{
    *n = sizeof(st_ram) / sizeof(st_ram[0]);
    return st_ram;
}

const uint16_t *settings_tt_ram(int *n)
{
    *n = sizeof(tt_ram) / sizeof(tt_ram[0]);
    return tt_ram;
}

static bool in_list(const uint16_t *list, int n, unsigned v)
{
    for (int i = 0; i < n; i++) {
        if (list[i] == v) {
            return true;
        }
    }
    return false;
}

void settings_load(void)
{
    settings.model = SETTINGS_MODEL_TT;
    settings.tos = TOS_306;
    settings.st_ram_kb = 4096;
    settings.tt_ram_mb = 4;
    settings.resolution = -1;
    settings.floppy = SETTINGS_FLOPPY_AUTO;
    settings.nvram_valid = false;
    settings.clock_offset = 0;

    nvs_handle_t h;
    if (nvs_open(NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        return;
    }
    uint8_t u8;
    uint16_t u16;
    int8_t i8;
    int n;
    if (nvs_get_u8(h, "model", &u8) == ESP_OK && u8 < SETTINGS_MODELS) {
        settings.model = u8;
    }
    if (nvs_get_u8(h, "tos", &u8) == ESP_OK && u8 < TOS_IMAGES) {
        settings.tos = u8;
    }
    const uint16_t *list = settings_st_ram(&n);
    if (nvs_get_u16(h, "st_ram_kb", &u16) == ESP_OK && in_list(list, n, u16)) {
        settings.st_ram_kb = u16;
    }
    list = settings_tt_ram(&n);
    if (nvs_get_u16(h, "tt_ram_mb", &u16) == ESP_OK && in_list(list, n, u16)) {
        settings.tt_ram_mb = u16;
    }
    if (nvs_get_i8(h, "rez", &i8) == ESP_OK && i8 >= -1 && i8 <= 2) {
        settings.resolution = i8;
    }
    if (nvs_get_u8(h, "floppy", &u8) == ESP_OK && u8 <= SETTINGS_FLOPPY_REAL) {
        settings.floppy = u8;
    }
    size_t len = sizeof(settings.nvram);
    settings.nvram_valid = nvs_get_blob(h, "nvram", settings.nvram, &len) == ESP_OK && len == sizeof(settings.nvram);
    int64_t i64;
    if (nvs_get_i64(h, "clock_offset", &i64) == ESP_OK) {
        settings.clock_offset = i64;
    }
    nvs_close(h);
}

void settings_save(void)
{
    nvs_handle_t h;
    if (nvs_open(NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
        EMU_LOGW(TAG, "can't open the settings");
        return;
    }
    nvs_set_u8(h, "model", settings.model);
    nvs_set_u8(h, "tos", settings.tos);
    nvs_set_u16(h, "st_ram_kb", settings.st_ram_kb);
    nvs_set_u16(h, "tt_ram_mb", settings.tt_ram_mb);
    nvs_set_i8(h, "rez", settings.resolution);
    nvs_set_u8(h, "floppy", settings.floppy);
    if (settings.nvram_valid) {
        nvs_set_blob(h, "nvram", settings.nvram, sizeof(settings.nvram));
    }
    nvs_set_i64(h, "clock_offset", settings.clock_offset);
    nvs_commit(h);
    nvs_close(h);
}

static const char *const partitions[TOS_IMAGES] = { "tos306", "tos306de" };
static const char *const names[TOS_IMAGES] = { "TOS 3.06 (UK)", "TOS 3.06 (German)" };

const char *settings_tos_partition(void)
{
    return partitions[settings.tos < TOS_IMAGES ? settings.tos : TOS_306];
}

const char *settings_tos_name(int tos)
{
    return tos >= 0 && tos < TOS_IMAGES ? names[tos] : "TOS";
}
