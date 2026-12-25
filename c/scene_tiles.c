/* Moving tiles, moving colours and the HDMA tables that the upload programs (scene_upload.c) write themselves. docs/scene.md */
#include "scene.h"
#include "title.h"                              /* title_random(): the title's generator, on the same memory as the kernel's */
#include "kernel.h"

/* ---- tiles from ROM to VRAM ----
 * The original writes the registers in three orders, by who wrote the routine. The word at $43n8 is of no use to a plain DMA. */
static void send_tiles(int channel, u16 vram, u16 source, u8 bank, u16 size)
{
    reg16(VMADD, vram);
    reg16(DMA(channel, A1T), source);
    reg16(DMA(channel, A2A), source);
    reg16(DMA(channel, DAS), size);
    reg16(DMA(channel, DMAP), TO_VRAM);
    reg8(DMA(channel, A1B), bank);
    reg8(MDMAEN, 1 << channel);
}
static void send_tiles_2(int channel, u16 vram, u16 source, u8 bank, u16 size)
{
    reg16(DMA(channel, A1T), source);
    reg16(DMA(channel, A2A), source);
    reg16(VMADD, vram);
    reg16(DMA(channel, DAS), size);
    reg16(DMA(channel, DMAP), TO_VRAM);
    reg8(DMA(channel, A1B), bank);
    reg8(MDMAEN, 1 << channel);
}
static void send_tiles_3(u16 vram, u16 source, u8 bank, u16 size)
{
    reg16(DMA(0, A1T), source);
    reg16(DMA(0, DAS), size);
    reg16(DMA(0, DMAP), TO_VRAM);
    reg16(VMADD, vram);
    reg8(DMA(0, A1B), bank);
    reg8(MDMAEN, 1);
}
/* colours from bank $7E */
static void send_colors_from_ram(u8 first, u16 source, u16 size)
{
    reg8(CGADD, first);
    reg16(DMA(0, A1T), source);
    reg16(DMA(0, A2A), source);
    reg16(DMA(0, DAS), size);
    reg16(DMA(0, DMAP), TO_CGRAM);
    reg8(DMA(0, A1B), 0x7E);
    reg8(MDMAEN, 1);
}

/* $80CCF8: honey: three parts in turn; the fourth frame has nothing to send */
void upload_honey_tiles(void)
{
    enum { DRIP = 0x80CD5E, FLOW = 0x80CD6E };              /* 8 and 32 addresses in bank $F5 */
    switch (FrameCounter & 3) {
    case 0: send_tiles_2(0, 0x2010, rom16(DRIP + (((FrameCounter >> 1) + 8) & 0x0E)), 0xF5, 0x140); break;
    case 1: send_tiles_2(0, 0x20B0, rom16(FLOW + (FrameCounter >> 1 & 0x3E)), 0xF5, 0xA0); break;
    case 2: send_tiles_2(0, 0x2100, rom16(FLOW + ((u16)(FrameCounter + 0x20) >> 1 & 0x3E)), 0xF5, 0xA0); break;
    }
}
NATIVE(0x80CCF8, upload_honey_tiles, RTS, 0) { upload_honey_tiles(); }

/* $80CDAE: lava: 15 pictures of 4 frames each; a picture is sent in 4 parts, one per frame */
#define LavaPicture W16(0x0957)                             /* * 2 */
void upload_lava_tiles(void)
{
    ASSUME(LavaPicture < 30);                               /* counted here only */
    if ((FrameCounter & 3) == 0) LavaPicture = LavaPicture + 2 == 30 ? 0 : LavaPicture + 2;
    switch (FrameCounter & 3) {
    case 0: send_tiles(0, 0x2270, rom16(0x80CE97 + LavaPicture), 0xFB, 0x2C0); break;
    case 1: send_tiles(0, 0x20D0, rom16(0x80CEB5 + LavaPicture), 0xFB, 0x1A0); break;
    case 2: send_tiles(0, 0x21A0, rom16(0x80CEB5 + LavaPicture) + 0x1860, 0xFB, 0x1A0); break;
    case 3: send_tiles(0, 0x2010, rom16(0x80CED3 + LavaPicture), 0xF5, 0x180); break;
    }
}
NATIVE(0x80CDAE, upload_lava_tiles, RTS, 0) { upload_lava_tiles(); }

/* $80CF21: the sea or the poisonous water behind the masts: 8 pictures, a new one every 8 frames */
void upload_water_tiles(void)
{
    if (FrameCounter & 7) return;
    send_tiles(1, 0x2010, rom16(0x80CF11 + (FrameCounter >> 2 & 0x0E)), 0xFA, 0x3C0);
}
NATIVE(0x80CF21, upload_water_tiles, RTS, 0) { upload_water_tiles(); }

/* $80CF58: rain: the drops that hit something in even frames, the falling ones in odd frames, 8 pictures each */
void upload_rain(void)
{
    enum { NO_SPLASHES = 0x1000 };                          /* in SceneStageFlags */
    if (LevelNumber != 9) upload_water_tiles();
    if (!(SceneStageFlags & NO_SPLASHES) && !(FrameCounter & 1)) {
        send_tiles(1, 0x4F00, rom16(0x80CEF1 + (FrameCounter & 0x0E)), 0xF3, 0x200);
        return;
    }
    if (SceneStageKind == 3 || !(FrameCounter & 1)) return;
    send_tiles(1, 0x6000, rom16(0x80CF01 + (FrameCounter & 0x0E)), 0xF6, 0x400);
}
NATIVE(0x80CF58, upload_rain, RTS, 0) { upload_rain(); }

/* $80C321: library: the pages and the ghost, both every other frame: 64 and 16 pictures */
void upload_ghost_tiles(void)
{
    if (FrameCounter & 1) return;
    send_tiles_2(1, 0x7010, rom16(0x80C38C + (FrameCounter >> 1 & 0x7E)), 0xF4, 0x300);
    send_tiles_2(1, 0x7190, rom16(0x80C446 + (FrameCounter >> 1 & 0x1E)), 0xF4, 0x380);
}
NATIVE(0x80C321, upload_ghost_tiles, RTS, 0) { upload_ghost_tiles(); }
NATIVE(0x80C31D, upload_ghost_tiles_far, RTL, 0) { upload_ghost_tiles(); }      /* $80C31D: for the credits ($80F48F) */

/* ---- colours ---- */

/* 0 1 2 3 3 2 1 0 */
static u16 up_and_down(u16 phase) { phase &= 7; return phase & 4 ? phase ^ 7 : phase; }

/* $80B9FF: lava: a grey light added to the picture flickers: two waves of 64 and 113 frames */
void upload_lava_light(void)
{
    u16 light = up_and_down((u16)((FrameCounter >> 3) + FrameCounter) >> 4) + up_and_down(FrameCounter >> 3);
    Tmp32 = light;
    reg8(COLDATA, 0xC0 | light);                            /* blue and green */
    reg8(COLDATA, 0x20 | light);                            /* red */
}
NATIVE(0x80B9FF, upload_lava_light, RTS, 0) { upload_lava_light(); }

/* $80BA44: lava: colours 5-7 run through a ring of 8, one step every 4 frames */
void upload_lava_glow(void)
{
    enum { GLOW = 0x80BA91 };                               /* 16 colours: the ring twice */
    reg8(CGADD, 5);
    if ((FrameCounter & 3) == 0) {
        u16 at = FrameCounter >> 1 & 0x0E;
        for (int i = 0; i < 3; i++, at += 6) {
            reg8(CGDATA, rom8(GLOW + at));
            reg8(CGDATA, rom8(GLOW + 1 + at));
        }
    }
}
NATIVE(0x80BA44, upload_lava_glow, RTS, 0) { upload_lava_glow(); }

/* $80C1A9: castle: the acid: 6 pictures, 4 frames each, and 8 colours that get darker and lighter (0 1 2 1 steps). The original counts up to 5 in $091D. */
#define AcidPicture W16(0x091D)
void upload_acid_tiles_and_colors(void)
{
    enum { ACID_TILES = 0x80C25F, ACID_COLORS = 0xFD2EBE };
    if (standing_still()) return;
    if ((FrameCounter & 3) == 0) {
        AcidPicture = (u16)(AcidPicture + 1) < 6 ? AcidPicture + 1 : 0;
        reg16(VMADD, 0x2010);
        copy_to_vram(rom16(ACID_TILES + 2 * AcidPicture), 0xF5, 0x380);
        SpriteTileLimit = SpriteTileNormal;
    } else if ((FrameCounter & 3) == 3) SpriteTileLimit = 0x14;            /* the next frame has less time for sprites */
    u16 dark = FrameCounter >> 2 & 3;
    if (dark == 3) dark = 1;
    Tmp32 = dark;
    Tmp34 = dark << 5;
    W16(0x36) = dark << 10;
    reg8(CGADD, 0x68);
    for (int i = 0; i < 8; i++) {
        u16 color = rom16(ACID_COLORS + 2 * i);
        W16(0x38) = darker_part(color, 0x001F, dark) | darker_part(color, 0x03E0, dark << 5);
        color = darker_part(color, 0x7C00, dark << 10) | W16(0x38);
        reg8(CGDATA, (u8)color);
        reg8(CGDATA, color >> 8);
    }
}
NATIVE(0x80C1A9, upload_acid_tiles_and_colors, RTS, 0) { upload_acid_tiles_and_colors(); }

/* two small routines the pulsing colours use: a part that has gone below 0 is 0 */
NATIVE(0x80C17A, color_part_at_least_0, RTS, A | X) { if (cpu.n) cpu.a = 0; }
NATIVE(0x80C57E, color_part_at_least_0_b, RTS, A | X) { if (cpu.n) cpu.a = 0; }

/* $80BD08: mine: a layer with one glint; every 32 frames it goes to another place. set_glint_colors() (scene_effects.c) lets it flare up and die down in that time. */
#define GlintX W16(0x17BC)
#define GlintY W16(0x17C4)
void upload_glints(void)
{
    enum { PLACES = 0x80BCC8 };                             /* 32 pairs of bytes: x, y */
    if (((FrameCounter + 0x10) & 0x1F) == 0) {
        u32 place = PLACES + 2 * (title_random() & 0x1F);
        /* the original subtracts words where it means bytes; only the low byte is seen. The borrow of the first goes into the second. */
        u16 x = rom16(place) + 1;
        u16 borrow = x > 0xDC || x == 0;
        GlintX = 0xDC - x;
        GlintY = 0xF0 - rom16(place + 1) - borrow;
    }
    scroll_low(BG3HOFS, (CameraX >> 2) + GlintX);
    scroll_low(BG3VOFS, (CameraYLessOne >> 2) + GlintY);
    send_colors_from_ram(0x01, 0x8014, 30);
    send_colors_from_ram(0x21, 0x8032, 12);
}
NATIVE(0x80BD08, upload_glints, RTS, 0) { upload_glints(); }

/* ---- HDMA tables ---- */

/* $80B89C: water: small waves in all that is under the line. Tables: HDMA_RIPPLE scrolls layer 1 (pointers to $B6-$C5), HDMA_A layer 2 or 3 (pointers to HDMA_WAVE):
 * one long step down to the line, then steps of 4 or 8 lines with 4 places in turn, 1 pixel to and fro. The long step begins 0-15 or 0-31 lines earlier from
 * frame to frame, so that the waves wander.
 * surface: which of the two tables for the water's surface (scene_water.c) is shown, or none. */
static u8 lines_down_to(s16 y, u16 period)                  /* half of them: the table has two steps, each of at most 127 lines */
{
    if (y < 0) y &= period - 1;                             /* the line is above the picture: begin somewhere in the wave */
    u16 half = (u16)y >> 1;
    if (half == 0) half = period / 2;
    return half < 0x7E ? half : 0x7E;
}
void set_ripples(enum Surface surface)
{
    if (surface != NO_SURFACE) {
        reg16(DMA(5, A1T), surface == SURFACE_ODD ? HDMA_SURFACE_0 : HDMA_SURFACE_1);
        reg16(DMA(6, A1T), surface == SURFACE_ODD ? HDMA_TILES_0 : HDMA_TILES_1);
    }
    u16 time = water_is_ice() ? 0 : FrameCounter;
    u8 half = lines_down_to((((time >> 1) - WaterY) & 0x0F) + WaterY - CameraY, 16);
    /* The second step should be one line longer when the number is odd. But between the shift and the addition the original compares with $7E, so
     * the line is added when the water is far down, and never else. */
    W8(HDMA_RIPPLE) = half;
    W8(HDMA_RIPPLE + 3) = half + (half == 0x7E);
    half = lines_down_to(((time - WaterY) & 0x1F) + WaterY - CameraY, 32);
    W8(HDMA_A) = half;
    W8(HDMA_A + 3) = half + (half == 0x7E);
    W16(0xB6) = W16(0xC2) = CameraX;                        /* four pairs x, y */
    W16(0xBA) = W16(0xBE) = CameraX + 1;
    W16(0xB8) = W16(0xBC) = CameraY;
    W16(0xC0) = W16(0xC4) = CameraY - 1;
}
NATIVE(0x80B89C, set_ripples, RTS, 0) { set_ripples(FrameCounter & 1 ? SURFACE_ODD : SURFACE_EVEN); }

/* the background's part of the waves, for water without a surface in perspective */
static void set_back_wave(u16 x)
{
    W16(HDMA_WAVE + 0) = W16(HDMA_WAVE + 12) = x;           /* four pairs x, y */
    W16(HDMA_WAVE + 4) = W16(HDMA_WAVE + 8) = x + 1;
    W16(HDMA_WAVE + 2) = W16(HDMA_WAVE + 6) = CameraY >> 1;
    W16(HDMA_WAVE + 10) = W16(HDMA_WAVE + 14) = (CameraY >> 1) - 1;
    set_ripples(NO_SURFACE);
}
/* $80B83D: masts: it drifts */
void set_drifting_wave(void) { set_back_wave((u16)((FrameCounter >> 1) + CameraX) >> 1); }
NATIVE(0x80B83D, set_drifting_wave, RTS, 0) { set_drifting_wave(); }
/* $80B86E: ice cave */
void set_cave_wave(void) { set_back_wave(CameraX >> 2); }
NATIVE(0x80B86E, set_cave_wave, RTS, 0) { set_cave_wave(); }

/* $80BAB1: lava cave: above a line the picture shows the cave (layer 1 from map $67, layer 2 from $79), below it the lava lake lies in front (maps the other way round).
 * Tables: HDMA_A layer 1's x and y, HDMA_B layer 2's, $8032 the maps, $803C colour arithmetic. */
void set_lava_tables(void)
{
    W16(0x8013) = W16(0x8018) = W16(0x802D) = CameraX;
    W16(0x8015) = W16(0x801A) = W16(0x802F) = CameraYLessOne;
    u16 near_x = CameraX << 1 | CameraXFraction >> 15;      /* the lake: twice as fast */
    W16(0x801D) = near_x;
    W16(0x8023) = W16(0x8028) = near_x >> 2;                /* the back wall: half as fast */
    W16(0x8025) = W16(0x802A) = (CameraYLessOne >> 1) - 0x198;
    u16 higher = 0;                                         /* how high the lake lies in this level */
    switch (LevelNumber) {
    case 0x75: higher = 0xC0; break;
    case 0x16: case 0x21: higher = 0x80; break;
    case 0x07: higher = 0x100; break;
    }
    u16 near_y = ((u16)(CameraYLessOne - higher) >> 2) + CameraYLessOne - 0x60;
    W16(0x801F) = near_y;
    u16 lines = ((near_y - 0x70) & 0x1FF) ^ 0x1FF;          /* down to the lake */
    if (lines >= 0xFF) lines = 0xFF;
    W8(0x8012) = W8(0x8022) = W8(0x8032) = W8(0x803C) = lines >> 1;                    /* a step has at most 127 lines: two of them */
    W8(0x8017) = W8(0x8027) = W8(0x8035) = W8(0x803E) = (lines >> 1) + (lines & 1);
    reg8(INIDISP, Brightness);
}
NATIVE(0x80BAB1, set_lava_tables, RTS, 0) { set_lava_tables(); }

/* $80CA1B: castle: the floor that rises: layer 3 is the floor's front; the tables put it, the acid below and the wall behind in their places */
void set_floor_tables(void)
{
    u16 lines = FloorY - CameraY;
    if (lines >= 0x38) lines = 0x38;
    scroll_low(BG3VOFS, lines ^ 0xFF);
    W8(0x80E5) = W8(0x8834) = W8(0x884E) = lines + 0x44;
    W16(0x884C) = W16(0x884F) = CameraX + (u16)~(CameraX >> 3);                         /* 7/8 as fast as the level */
    u32 x = (u32)CameraX << 16 | CameraXFraction;
    W16(0x8852) = ((x >> 3) + x) >> 16;                     /* 9/8 */
    Tmp32 = CameraX >> 3;
}
NATIVE(0x80CA1B, set_floor_tables, RTS, 0) { set_floor_tables(); }

/* $80CADD, $80CAF5, $80B79C: steps of the original through a table of 8 or 16 words */
NATIVE(0x80CADD, next_in_ring_of_8, RTS, A | X)   { cpu.a = cpu.x = (cpu.x + 2) & 0x0E; }
NATIVE(0x80CAF5, next_in_ring_of_8_b, RTS, A | X) { cpu.a = cpu.x = (cpu.x + 2) & 0x0E; }
NATIVE(0x80B79C, next_line_of_hive, RTS, A | X | Y) { cpu.x = (cpu.x + 2) & 0x1E; }

/* eight values in a ring, a wave of 2 pixels: 0 1 2 2 1 0 -1 -1; `at` is the place (* 2) of the first */
static void write_small_wave(u16 table, u16 at, u16 middle)
{
    static const s8 wave[8] = {0, 1, 2, 2, 1, 0, -1, -1};
    for (int i = 0; i < 8; i++, at = (at + 2) & 0x0E) W16(table + at) = middle + wave[i];
}
/* $80CA7E: ice cave: the wave of layer 3 stays where it is in the level */
void set_ice_wave(void)
{
    Tmp32 = (CameraX >> 1) + 4;
    write_small_wave(HDMA_A, CameraX >> 2 & 0x0E, Tmp32);
}
NATIVE(0x80CA7E, set_ice_wave, RTS, 0) { set_ice_wave(); }

/* ---- hot air (program 19) ----
 * Four columns of steam at a time, see place_steam_columns() in scene_effects.c. SteamColumn: address in layer 3's map; bit 15: a tall one, bit 14: to be wiped out, 0 = none. */
#define SteamColumn(i) W16(0x095B + 2 * (i))
#define SteamWindow    W16(0x0084)                          /* left and right edge of the part of the picture where steam may be seen */
static void send_steam_column(u16 column)
{
    enum { FRAMES = 0x80D3ED };                             /* 9 long addresses in steps of 4: 4 pictures short, 4 tall, 1 empty */
    u16 frame = FrameCounter & 0x0C, size = 2 * 10;
    if (column & 0x8000) { size = 2 * 18; frame |= 0x10; }
    if (column & 0x4000) frame = 0x20;
    u16 at = (column & 0x03FF) | 0x7400;
    reg16(VMADD, at);
    reg16(DMA(0, A1T), rom16(FRAMES + frame));
    reg16(DMA(0, DAS), size);
    reg16(DMA(0, DMAP), TO_VRAM);
    reg8(DMA(0, A1B), rom8(FRAMES + frame + 2));
    reg8(MDMAEN, 1);
    for (int i = 0; i < 2; i++) {                           /* three tiles wide; the source goes on */
        Tmp32 = at;
        at = (at & ~0x1F) | ((at + 1) & 0x1F);              /* round the edge of the map in the same line */
        reg16(VMADD, at);
        reg16(DMA(0, DAS), size);
        reg8(MDMAEN, 1);
    }
    W16(0x38) = size;
}
NATIVE(0x80CBB1, send_steam_column, RTS, X) { u16 x = cpu.x; send_steam_column(cpu.a); cpu.x = x; cpu.y = 1; }

/* $80CAFD */
void upload_steam_columns(void)
{
    s16 lines = 0x22A - CameraY;                            /* down to the lake: no steam in it */
    if (lines <= 0) lines = 1;
    if (lines >= 0x7F) lines = 0x7F;
    W8(0x8043) = lines;
    write_small_wave(0x8048, FrameCounter >> 2 & 0x0E, CameraX);
    reg16(WH0, SteamWindow);
    reg8(VMAIN, 0x81);                                      /* downwards */
    for (int i = 0; i < 4; i++) {
        u16 column = SteamColumn(i);
        if (column & 0x4000 || (column != 0 && (FrameCounter & 3) == 0)) send_steam_column(column);
    }
    reg8(VMAIN, 0x80);
}
NATIVE(0x80CAFD, upload_steam_columns, RTS, 0) { upload_steam_columns(); }

/* ---- wind and mist ---- */
#define MistSpeed  W16(0x19BE)                              /* 1/256 pixel per frame */
#define MistX      W16(0x17C6)                              /* 1/256 pixel */
#define MistPixels W16(0x17C7)
#define MistY      W16(0x17C4)

/* 15 steps of 16 lines, moved by a wave: 1/16 of a turn from step to step... `x` is added to all */
static void write_mist_wave(u16 x)
{
    u16 angle2 = ((MistY & 0xFFF0) * 2 + FrameCounter) * 2;
    for (int i = 0; i < 15; i++) {
        W16(HDMA_A + 1 + 3 * i) = ((u16)sine(angle2) >> 2) + x;    /* shifted as if it were positive: 1/4 of the sine, off by $4000 when negative, which the registers do not see */
        angle2 = (angle2 & 0x1FE) + 0x40;
    }
    cpu.db = 0x80;
}
/* the first step ends where the mist's own 16 lines end */
static void set_first_mist_step(void) { W8(HDMA_A) = (~MistY & 0x0F) + 1; }

/* $80CC36: forest and brambles: mist on layers 1 and 2, sinking half a pixel per frame while it goes up and down */
void upload_mist_tiles_and_wave(void)
{
    if (standing_still()) return;
    if ((FrameCounter & 3) == 0) send_tiles_3(0x7010, rom16(0x80CCE8 + (FrameCounter >> 1 & 0x0E)), 0xF5, 0x220);
    MistX += MistSpeed;
    MistY = (u16)(((u16)sine(FrameCounter * 4) >> 3) - FrameCounter) / 2 + CameraY;
    write_mist_wave(MistPixels + CameraX);
    scroll_low(BG1VOFS, MistY);
    scroll_low(BG2VOFS, MistY);
    set_first_mist_step();
}
NATIVE(0x80CC36, upload_mist_tiles_and_wave, RTS, 0) { upload_mist_tiles_and_wave(); }

/* $80C973: mine: mist on layer 3; it is carried upwards or downwards by MistSpeed */
void upload_wind_wave(void)
{
    if (standing_still()) return;
    MistX += MistSpeed;
    MistY = ((u16)sine(FrameCounter * 4) >> 4) + MistPixels + CameraY;
    write_mist_wave(CameraX);
    scroll_low(BG3VOFS, MistY);
    set_first_mist_step();
    if (FrameCounter & 1) send_tiles_3(0x5008, rom16(0x80C963 + (FrameCounter & 0x0E)), 0xF3, 0x120);
}
NATIVE(0x80C973, upload_wind_wave, RTS, 0) { upload_wind_wave(); }

/* $80CFDC: forest: beams of light. Layer 1 is the light, seen through a window that gets wider downwards (table $8332: left and right edge in three steps); it trembles by a
 * table in bank $BB that is entered 0-7 steps later. */
void upload_light_beams(void)
{
    enum { TREMBLE = 0xA35F, SIDEWAYS_EVEN = 0xA40F, SIDEWAYS_ODD = 0xA408, HEIGHTS = 0x80D0B8 };
    u16 screen = CameraX >> 8;
    ASSUME(screen != 0);                                    /* the level begins at x = $100 */
    u16 phase = ((FrameCounter >> 2) + CameraY) & 7;
    Tmp32 = phase;
    reg16(DMA(1, A1T), TREMBLE + 3 * phase);
    u16 top = CameraY - rom8(HEIGHTS + screen - 1);         /* the light has another height on each screen of the level */
    W16(0x17C4) = top;
    W16(0x17C6) = top - 1;
    s16 below = 0x1C8 - top;
    u8 lines = below < 0 ? 0 : below, half = lines >> 1, rest = half + (lines & 1);
    W8(0x8332) = half;
    W8(0x8335) = rest;
    u16 slant = rest >> 1;
    Tmp34 = slant;
    u16 middle = (~CameraX & 0xFF) + 0x80;
    s16 left = middle + slant - 0x160;
    if (left < 0) left = 0;
    W8(0x8333) = W8(0x8336) = left;
    reg16(DMA(2, A1T), FrameCounter & 1 ? SIDEWAYS_ODD : SIDEWAYS_EVEN);
    u16 right = middle - slant + 0x30;
    if (right >= 0xFF) right = 0xFF;
    W8(0x8334) = W8(0x8337) = right;
    send_colors_from_ram(0x71, PALETTE_BUFFER, 30);
}
NATIVE(0x80CFDC, upload_light_beams, RTS, 0) { upload_light_beams(); }
