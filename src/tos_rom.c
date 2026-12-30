#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "emu/emu.h"
#include "emu/log.h"
#include "tos_rom.h"

#define TOS_SIZE            (512 * 1024)       /* (TOS 3's: 1.x 192 KB, 2.x 256 KB) */

static const char *TAG = "tos_rom";

/* Header country codes (word at +0x1C, bits 15..1) */
static const char *const countries[] = {
    "US", "DE", "FR", "UK", "ES", "IT", "SE", "CH (FR)", "CH (DE)",
    "TR", "FI", "NO", "DK", "SA", "NL", "CZ", "HU",
};

static uint16_t rd16(const uint8_t *p)
{
    return (p[0] << 8) | p[1];
}

static uint32_t rd32(const uint8_t *p)
{
    return ((uint32_t)rd16(p) << 16) | rd16(p + 2);
}

bool tos_rom_map(const char *name, tos_rom_t *rom)
{
    char file[64];
    snprintf(file, sizeof(file), "%s.img", name);
    uint8_t *buf = malloc(TOS_SIZE);
    if (buf == NULL) {
        return false;
    }
    /* 192 KB (1.x), 256 KB (2.x) or 512 KB (3.x), the rest as erased flash */
    memset(buf, 0xFF, TOS_SIZE);
    long n = emu_rom_read(file, buf, TOS_SIZE);
    uint32_t base = n >= 0x20 ? rd32(buf + 0x08) : 0;
    if (n < 0x20 || (rd16(buf) & 0xFF00) != 0x6000 || (base != 0xE00000 && base != 0xFC0000)) {   /* (bra.s: 1.00's $601E, the rest $602E) */
        if (n >= 0) {
            EMU_LOGE(TAG, "%s: no TOS image (header %04x, base %06lx)", file, rd16(buf), (unsigned long)base);
        }
        free(buf);
        return false;
    }
    uint16_t version = rd16(buf + 0x02);
    uint16_t country = rd16(buf + 0x1C);
    unsigned int country_id = country >> 1;
    EMU_LOGI(TAG, "%s: TOS %x.%02x, %02x.%02x.%04x, %s, %s, base $%06lx", file, version >> 8, version & 0xFF,
             buf[0x19], buf[0x18], rd16(buf + 0x1A),
             country_id < sizeof(countries) / sizeof(countries[0]) ? countries[country_id] : "??",
             (country & 1) ? "PAL" : "NTSC", (unsigned long)base);
    rom->data = buf;
    rom->size = base == 0xFC0000 ? 192 * 1024 : n > 256 * 1024 ? TOS_SIZE : 256 * 1024;   /* (TOS 1.00-1.04: 192 KB at $FC0000) */
    rom->version = version;
    rom->base = base;
    rom->country = (uint8_t)country_id;
    return true;
}

void tos_rom_unmap(tos_rom_t *rom)
{
    free((void *)rom->data);
    rom->data = NULL;
}
