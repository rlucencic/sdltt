#include <stdbool.h>
#include "emu/log.h"
#include "emu/nvs.h"
#include "settings.h"

#define NAMESPACE   "tt"

static const char *TAG = "settings";

settings_t settings;

/* ST-RAM as the TT came with it (2 MB), as most were expanded (4 MB) or up
 * to its 10 MB; TT-RAM none to the 256 MB the TT took. The Falcon: 1, 4 or
 * 14 MB, its three boards, and no TT-RAM
 */
static const uint16_t tt_st_ram[] = { 2048, 4096, 8192, 10240 };
static const uint16_t falcon_st_ram[] = { 1024, 4096, 14336 };
static const uint16_t tt_tt_ram[] = { 0, 4, 16, 64, 128, 256 };
static const uint16_t falcon_tt_ram[] = { 0 };
static const uint8_t tt_tos[] = { TOS_306 };
static const uint8_t falcon_tos[] = { TOS_402, TOS_404 };     /* (by version: the rows' order) */

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

const uint16_t *settings_st_ram(int model, int *n)
{
    if (model == SETTINGS_MODEL_FALCON) {
        *n = COUNT(falcon_st_ram);
        return falcon_st_ram;
    }
    *n = COUNT(tt_st_ram);
    return tt_st_ram;
}

const uint16_t *settings_tt_ram(int model, int *n)
{
    if (model == SETTINGS_MODEL_FALCON) {
        *n = COUNT(falcon_tt_ram);
        return falcon_tt_ram;
    }
    *n = COUNT(tt_tt_ram);
    return tt_tt_ram;
}

const uint8_t *settings_model_tos(int model, int *n)
{
    if (model == SETTINGS_MODEL_FALCON) {
        *n = COUNT(falcon_tos);
        return falcon_tos;
    }
    *n = COUNT(tt_tos);
    return tt_tos;
}

static bool falcon(void)
{
    return settings.model == SETTINGS_MODEL_FALCON;
}

int settings_tos(void)
{
    return falcon() ? settings.falcon_tos : settings.tos;
}

uint16_t settings_ram_kb(void)
{
    return falcon() ? settings.falcon_ram_kb : settings.st_ram_kb;
}

void settings_set_ram_kb(uint16_t kb)
{
    if (falcon()) {
        settings.falcon_ram_kb = kb;
    } else {
        settings.st_ram_kb = kb;
    }
}

uint8_t *settings_nvram(bool **valid)
{
    if (falcon()) {
        *valid = &settings.falcon_nvram_valid;
        return settings.falcon_nvram;
    }
    *valid = &settings.nvram_valid;
    return settings.nvram;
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

static bool in_tos(int model, unsigned tos)
{
    int n;
    const uint8_t *t = settings_model_tos(model, &n);
    for (int i = 0; i < n; i++) {
        if (t[i] == tos) {
            return true;
        }
    }
    return false;
}

void settings_load(void)
{
    settings.model = SETTINGS_MODEL_TT;
    settings.tos = TOS_306;
    settings.falcon_tos = TOS_404;
    settings.st_ram_kb = 4096;
    settings.falcon_ram_kb = 4096;
    settings.tt_ram_mb = 4;
    settings.monitor = SETTINGS_MONITOR_VGA;
    settings.tt_monitor = SETTINGS_TT_MONITOR_MULTISYNC;
    settings.tt_fpu = SETTINGS_FPU_68882;
    settings.falcon_fpu = SETTINGS_FPU_NONE;
    settings.resolution = -1;
    settings.floppy = SETTINGS_FLOPPY_AUTO;
    settings.nvram_valid = false;
    settings.falcon_nvram_valid = false;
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
    if (nvs_get_u8(h, "tos", &u8) == ESP_OK && in_tos(SETTINGS_MODEL_TT, u8)) {
        settings.tos = u8;
    }
    if (nvs_get_u8(h, "falcon_tos", &u8) == ESP_OK && in_tos(SETTINGS_MODEL_FALCON, u8)) {
        settings.falcon_tos = u8;
    }
    const uint16_t *list = settings_st_ram(SETTINGS_MODEL_TT, &n);
    if (nvs_get_u16(h, "st_ram_kb", &u16) == ESP_OK && in_list(list, n, u16)) {
        settings.st_ram_kb = u16;
    }
    list = settings_st_ram(SETTINGS_MODEL_FALCON, &n);
    if (nvs_get_u16(h, "falcon_ram_kb", &u16) == ESP_OK && in_list(list, n, u16)) {
        settings.falcon_ram_kb = u16;
    }
    list = settings_tt_ram(SETTINGS_MODEL_TT, &n);
    if (nvs_get_u16(h, "tt_ram_mb", &u16) == ESP_OK && in_list(list, n, u16)) {
        settings.tt_ram_mb = u16;
    }
    if (nvs_get_u8(h, "monitor", &u8) == ESP_OK && u8 < SETTINGS_MONITORS) {
        settings.monitor = u8;
    }
    if (nvs_get_u8(h, "tt_monitor", &u8) == ESP_OK && u8 < SETTINGS_TT_MONITORS) {
        settings.tt_monitor = u8;
    }
    if (nvs_get_u8(h, "tt_fpu", &u8) == ESP_OK && (u8 == SETTINGS_FPU_68881 || u8 == SETTINGS_FPU_68882)) {
        settings.tt_fpu = u8;
    }
    /* (the Falcon's chip; before 2026-12-17 "falcon_fpu", 1 its 68882) */
    if (nvs_get_u8(h, "falcon_fpu_chip", &u8) == ESP_OK && u8 <= SETTINGS_FPU_68882) {
        settings.falcon_fpu = u8;
    } else if (nvs_get_u8(h, "falcon_fpu", &u8) == ESP_OK && u8 <= 1) {
        settings.falcon_fpu = u8 ? SETTINGS_FPU_68882 : SETTINGS_FPU_NONE;
    }
    /* (Getrez's: the ST's 0-2, the TT's 4 TT Medium, 6 TT High, 7 TT Low) */
    if (nvs_get_i8(h, "rez", &i8) == ESP_OK && ((i8 >= -1 && i8 <= 2) || i8 == 4 || i8 == 6 || i8 == 7)) {
        settings.resolution = i8;
    }
    if (nvs_get_u8(h, "floppy", &u8) == ESP_OK && u8 <= SETTINGS_FLOPPY_REAL) {
        settings.floppy = u8;
    }
    size_t len = sizeof(settings.nvram);
    settings.nvram_valid = nvs_get_blob(h, "nvram", settings.nvram, &len) == ESP_OK && len == sizeof(settings.nvram);
    len = sizeof(settings.falcon_nvram);
    settings.falcon_nvram_valid = nvs_get_blob(h, "falcon_nvram", settings.falcon_nvram, &len) == ESP_OK &&
                                  len == sizeof(settings.falcon_nvram);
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
    nvs_set_u8(h, "falcon_tos", settings.falcon_tos);
    nvs_set_u16(h, "st_ram_kb", settings.st_ram_kb);
    nvs_set_u16(h, "falcon_ram_kb", settings.falcon_ram_kb);
    nvs_set_u16(h, "tt_ram_mb", settings.tt_ram_mb);
    nvs_set_u8(h, "monitor", settings.monitor);
    nvs_set_u8(h, "tt_monitor", settings.tt_monitor);
    nvs_set_u8(h, "tt_fpu", settings.tt_fpu);
    nvs_set_u8(h, "falcon_fpu_chip", settings.falcon_fpu);
    nvs_set_i8(h, "rez", settings.resolution);
    nvs_set_u8(h, "floppy", settings.floppy);
    if (settings.nvram_valid) {
        nvs_set_blob(h, "nvram", settings.nvram, sizeof(settings.nvram));
    }
    if (settings.falcon_nvram_valid) {
        nvs_set_blob(h, "falcon_nvram", settings.falcon_nvram, sizeof(settings.falcon_nvram));
    }
    nvs_set_i64(h, "clock_offset", settings.clock_offset);
    nvs_commit(h);
    nvs_close(h);
}

static const char *const partitions[TOS_IMAGES] = { [TOS_306] = "tos306", [TOS_404] = "tos404", [TOS_402] = "tos402" };
static const char *const names[TOS_IMAGES] = { [TOS_306] = "TOS 3.06", [TOS_404] = "TOS 4.04", [TOS_402] = "TOS 4.02" };

const char *settings_tos_partition(void)
{
    int tos = settings_tos();
    return partitions[tos >= 0 && tos < TOS_IMAGES && partitions[tos] ? tos : TOS_306];
}

const char *settings_tos_name(int tos)
{
    return tos >= 0 && tos < TOS_IMAGES && names[tos] ? names[tos] : "TOS";
}

int settings_tos_model(int tos)
{
    for (int model = 0; model < SETTINGS_MODELS; model++) {
        if (in_tos(model, (unsigned)tos)) {
            return model;
        }
    }
    return -1;
}

int settings_fpu(void)
{
    return falcon() ? settings.falcon_fpu : settings.tt_fpu;
}
