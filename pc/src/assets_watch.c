/* Which bytes of the ROM the running game reads, and by what: for the catalogue (tools/find_assets.py) and its test (tools/check_assets.py).
 * Only in a build with PC_DEFS=-DPC_ROMWATCH; in all others this file is empty.
 *
 *   ROMWATCH=file     at the end: one line for each stretch of bytes that were read in the same way,
 *                     "<offset> <bytes> <who, as bits: 1 DMA, 2 an instruction for the interpreter, 4 the CPU, 8 readable C> <address of the instruction that read first>"
 *   COLOURWATCH=file  which colours the tiles are shown with: every 8th logic frame each tile that a layer or a sprite names, with the line of 15 colours it takes. One line for each
 *                     pair, "<CRC-32 of the tile> <bits per pixel> <CRC-32 of the 15 colours> <which 4 of the 16, for tiles of 2 bits> <how often>". tools/find_assets.py finds both in the ROM.
 *   ROMWATCH_HELD=file  the ROM. Stop with exit status 3 at the first read of a byte that the asset files have not filled (assets.c). Stretches of zeros are not in the files on purpose
 *                     and read as 0 all the same: such a read goes on if the ROM has a 0 there, too, and is counted ("ZEROS n" at the end) */
#ifdef PC_ROMWATCH
#include <stdio.h>
#include <stdlib.h>
#include "snes.h"
#include "assets.h"
#include "assets_files.h"

enum { ROM_SIZE = 0x400000 };
uint8_t rom_watch_who;
uint32_t rom_watch_pc;
static uint8_t seen[ROM_SIZE];
static uint32_t reader[ROM_SIZE];

static void write_down(void)
{
    const char *path = getenv("ROMWATCH");
    FILE *f = path ? fopen(path, "w") : NULL;
    if (!f) return;
    for (uint32_t at = 0; at < ROM_SIZE; ) {
        uint32_t from = at++;
        if (!seen[from]) continue;
        while (at < ROM_SIZE && seen[at] == seen[from] && reader[at] == reader[from]) at++;
        fprintf(f, "%06X %X %X %06X\n", (unsigned)from, (unsigned)(at - from), seen[from], (unsigned)reader[from]);
    }
    fclose(f);
}

/* ---- colours ---- */
typedef struct { uint32_t tile, colours, count; uint8_t bits, part; } Shown;
enum { SHOWN = 1 << 18 };
static Shown shown[SHOWN];
static const char *colour_path;

static void write_colours(void)
{
    FILE *f = fopen(colour_path, "w");
    if (!f) return;
    for (int i = 0; i < SHOWN; i++) if (shown[i].count) fprintf(f, "%08X %d %08X %d %u\n", (unsigned)shown[i].tile, shown[i].bits, (unsigned)shown[i].colours, shown[i].part, (unsigned)shown[i].count);
    fclose(f);
}
static void note_tile(uint32_t at, int bits, int line, int part, const uint32_t line_sum[16])
{
    uint8_t tile[64];
    int any = 0;
    for (int i = 0; i < 8 * bits; i++) any |= tile[i] = snes.vram[(at + i) & 0xFFFF];
    if (!any) return;
    uint32_t sum = crc32_of(tile, 8 * bits), colours = line_sum[line];
    for (uint32_t i = (sum ^ colours * 31u ^ (uint32_t)part) % SHOWN, tries = 0; tries < 64; i = (i + 1) % SHOWN, tries++) {
        Shown *s = &shown[i];
        if (s->count && (s->tile != sum || s->colours != colours || s->bits != bits || s->part != part)) continue;
        *s = (Shown){ sum, colours, s->count + 1, (uint8_t)bits, (uint8_t)part };
        return;
    }
}
void colour_watch(unsigned long frame)
{
    if (!colour_path) {
        colour_path = getenv("COLOURWATCH") ? getenv("COLOURWATCH") : "";
        if (*colour_path) atexit(write_colours);
    }
    if (!*colour_path || frame % 8) return;
    const uint8_t *reg = snes.ppureg;
    uint32_t sum[16];
    for (int i = 0; i < 16; i++) sum[i] = crc32_of(snes.cgram + 32 * i + 2, 30);
    static const uint8_t bits_of[8][4] = { { 2, 2, 2, 2 }, { 4, 4, 2 }, { 4, 4 }, { 8, 4 }, { 8, 2 }, { 4, 2 }, { 4 }, { 0 } };
    int mode = reg[5] & 7;
    for (int layer = 0; layer < 4; layer++) {
        int bits = bits_of[mode][layer];
        if (bits != 2 && bits != 4) continue;
        if (!((reg[0x2C] | reg[0x2D]) >> layer & 1)) continue;
        uint32_t map = (reg[7 + layer] & 0xFC) << 9, tiles = (reg[0x0B + layer / 2] >> (layer & 1) * 4 & 15) << 13;
        static const int screens[4] = { 1, 2, 2, 4 };
        for (int i = 0; i < screens[reg[7 + layer] & 3] * 1024; i++) {
            uint32_t e = snes.vram[(map + 2 * i) & 0xFFFF] | snes.vram[(map + 2 * i + 1) & 0xFFFF] << 8;
            int row = e >> 10 & 7;
            note_tile(tiles + (e & 0x3FF) * 8 * bits, bits, bits == 4 ? row : (mode ? 0 : 2 * layer) + row / 4, bits == 4 ? 0 : row & 3, sum);
        }
    }
    if (!((reg[0x2C] | reg[0x2D]) & 0x10)) return;
    uint32_t base = (reg[1] & 7) << 14, gap = ((reg[1] >> 3 & 3) + 1) << 13;
    for (int i = 0; i < 128; i++) {
        const uint8_t *o = snes.oam + 4 * i;
        if (o[1] >= 0xE0 && o[1] < 0xF1) continue;               /* below the picture */
        int large = snes.oam[0x200 + i / 4] >> (i % 4 * 2 + 1) & 1, n = o[2];
        for (int k = 0; k < (large ? 4 : 1); k++) {
            int t = ((n & 0xF0) + (k & 2) * 8) & 0xF0; t |= (n + (k & 1)) & 15;
            note_tile(base + t * 32 + (o[3] & 1 ? gap : 0), 4, 8 + (o[3] >> 1 & 7), 0, sum);
        }
    }
}

static unsigned long zeros;
static void write_zeros(void) { if (zeros) fprintf(stderr, "ZEROS %lu\n", zeros); }

void rom_watch(uint32_t at)
{
    static int begun, strict;
    static uint8_t *real;
    if (!begun) {
        begun = 1; atexit(write_down);
        const char *path = getenv("ROMWATCH_HELD");
        FILE *f = path ? fopen(path, "rb") : NULL;
        strict = path != NULL;
        if (f && (real = malloc(ROM_SIZE)) && fread(real, 1, ROM_SIZE, f) != ROM_SIZE) { free(real); real = NULL; }
        if (f) fclose(f);
        if (strict) atexit(write_zeros);
    }
    if (!seen[at]) reader[at] = rom_watch_pc;
    seen[at] |= 1 << rom_watch_who;
    if (strict && !assets_held(at)) {
        if (real && !real[at] && !snes.rom[at]) { zeros++; return; }
        static const char *const who[] = { "DMA", "the interpreter", "the CPU", "readable C" };
        printf("OUTSIDE %06X read by %s at %06X, frame %lu\n", (unsigned)at, who[rom_watch_who], (unsigned)rom_watch_pc, snes.frame);
        fflush(stdout);
        exit(3);
    }
}
#endif
