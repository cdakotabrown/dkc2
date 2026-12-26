/* The upload programs, $80B6C1: the first thing in a level's frame, while the picture is off. UploadProgram ($94) picks one. Each sends what has changed (sprites, the
 * layer's new column and row, one palette, moving tiles) and sets the scroll registers, that is: how fast each layer goes by. docs/scene.md has the list.
 * HDMA tables are changed here, too: the ones that would be seen half done otherwise. */
#include "scene.h"

/* ---- the level's: a routine of its own each, see docs/level.md ---- */
static void send_sprite_pictures(void)
{
    enum { UPLOAD_QUEUE = 0x1732 };                          /* UploadQueue: size, VRAM, source, bank | $FF00 */
    /* The queue's sources are ROM or the buffers from $7E2000 on, and never run over the end of the bank: not the stack's page, the only memory where C and original differ */
    for (u16 q = UPLOAD_QUEUE; q < UPLOAD_QUEUE + 12 * 8 && W16(q + 6) & 0x8000; q += 8) {
        u8 bank = W8(q + 6); u32 end = W16(q + 4) + (W16(q) ? W16(q) : 0x10000);
        ASSUME(bank >= 0xC0 || (end <= 0x10000 && W16(q + 4) >= (bank == 0x7E ? 0x2000 : bank == 0x7F ? 0 : 0x8000)));
    }
    original(0xB5A919, RTL);
}
static void send_new_column(void)       { original(0xB5ADD8, RTL); }
static void send_new_row(void)          { original(0xB5B00B, RTL); }
static void send_new_back_column(void)  { original(0xB5AA88, RTL); }
static void send_new_back_row(void)     { original(0xB5AC25, RTL); }
static void read_pads(void)             { original(0x808988, RTS); }
/* the loader's: groups * 8 colours of bank $FD */
static void send_colors(u16 source, u16 groups, u16 first) { cpu.a = source; cpu.x = groups; cpu.y = first; original(0xBB8089, RTL); }

/* starts channel 0 (the sprites' places, set up at the end of the last frame) and switches the level's HDMA channels on */
/* The channels of DmaAndHdma are started as the frame before left them: channel 0 for the sprites ($808CAC). The game sets the word together with them. A comparison at
 * a moment of another screen (the cast, the second ending) with an invented word starts channels that are used up: a count of 0 sends 65536 bytes, the stack page
 * among them, where the original has its return addresses and the C has none (seen: $B7A8 of upload_honey in OAM $01D6). Such a state is no test. */
static bool channels_spare_stack(u8 channels)
{
    for (int ch = 0; ch < 8; ch++) {
        if (!(channels >> ch & 1)) continue;
        u8 bank = regr8(DMA(ch, A1B)), fixed = regr8(DMA(ch, DMAP)) & 0x08;
        if ((bank & 0x40) && bank != 0x7E) continue;                    /* ROM, or the upper half of memory */
        u32 from = regr8(DMA(ch, A1T)) | regr8(DMA(ch, A1T) + 1) << 8, n = regr8(DMA(ch, DAS)) | regr8(DMA(ch, DAS) + 1) << 8;
        if (n == 0) n = 0x10000;
        if (fixed) n = 1;
        if (from < 0x0200 ? from + n > 0x0100 : from + n > 0x10100) return false;      /* the address wraps in its bank */
    }
    return true;
}
static void start_dma(void) { ASSUME(channels_spare_stack(DmaAndHdma & 0xFF)); reg16(MDMAEN, DmaAndHdma); }
static void picture_on(void) { reg8(INIDISP, Brightness); }

/* $80F324: colours for sprites: one entry of the queue in a frame */
#define PaletteQueueRead  W16(0x00EF)
#define PaletteQueueWrite W16(0x00F1)
void upload_next_palette(void)
{
    if (PaletteQueueRead == PaletteQueueWrite) return;
    u16 entry = 0x0B24 + (u16)(PaletteQueueRead * 4);
    ASSUME(PaletteQueueRead < 16);                          /* always counted & 15 */
    PaletteQueueRead = (PaletteQueueRead + 1) & 15;
    reg16(DMA(0, DMAP), TO_CGRAM);
    reg16(DMA(0, DAS), 30);                                 /* 15 colours: the first is transparent */
    reg16(DMA(0, A1T), W16(entry));
    reg8(DMA(0, A1B), W8(entry + 2));
    reg8(CGADD, W8(entry + 3));
    reg8(MDMAEN, 1);
}
/* carry: set when nothing was waiting (left over from the comparison; the callers in bank $B4 go on with it) */
static void upload_next_palette_and_carry(void) { bool none = PaletteQueueRead == PaletteQueueWrite; upload_next_palette(); cpu.c = none; }
NATIVE(0x80F324, upload_next_palette, RTS, C) { upload_next_palette_and_carry(); }
NATIVE(0x80F320, upload_next_palette_far, RTL, C) { upload_next_palette_and_carry(); }

static void send_layer(void)
{
    send_sprite_pictures();
    send_new_column();
    send_new_row();
    upload_next_palette();
}

/* $80B731 */
void upload_common(void) { start_dma(); send_layer(); }
NATIVE(0x80B731, upload_common, RTS, 0) { upload_common(); }

static void upload_with_ripples(void)
{
    start_dma();
    set_ripples(FrameCounter & 1 ? SURFACE_ODD : SURFACE_EVEN);
    send_layer();
}

/* ---- the forest and the honey, whose layer 2 is the level and layer 3 the background ---- */
static void scroll_forest(void)
{
    scroll_low(BG3HOFS, CameraX >> 1);
    scroll(BG2HOFS, CameraX);
    scroll_low(BG2VOFS, CameraYLessOne);
    scroll_low(BG3VOFS, 0);
    picture_on();
}

/* $80B746, program 1 */
static void upload_forest(void) { upload_common(); scroll_forest(); }
NATIVE(0x80B746, upload_forest, RTS, 0) { upload_forest(); }

/* $80BE9C, program 14: with beams of light */
static void upload_forest_with_light(void) { upload_common(); upload_light_beams(); scroll_forest(); }
NATIVE(0x80BE9C, upload_forest_with_light, RTS, 0) { upload_forest_with_light(); }

/* $80BED2, program 15: with mist */
static void upload_forest_with_mist(void) { upload_common(); upload_mist_tiles_and_wave(); scroll_forest(); }
NATIVE(0x80BED2, upload_forest_with_mist, RTS, 0) { upload_forest_with_mist(); }

/* $80C8FF, program 33: the whole picture shimmers. set_heat_wave() has written the tables for the frame after this one */
static void upload_shimmering_forest(void)
{
    upload_common();
    reg16(DMA(1, A1T), HDMA_LINES);
    reg16(DMA(2, A1T), HDMA_A);
    if (!(FrameCounter & 1)) {
        reg16(DMA(1, A1T), 0x810A);
        reg16(DMA(2, A1T), 0x85D2);
    }
    scroll_forest();
}
NATIVE(0x80C8FF, upload_shimmering_forest, RTS, 0) { upload_shimmering_forest(); }

/* $80B7A6, program 3: honey. A wave of 16 values runs down through layer 1 */
static void upload_honey(void)
{
    upload_common();
    upload_honey_tiles();
    W8(HDMA_LINES) = ((CameraY & 1) ^ 1) + 1;               /* the first step of the table is 1 or 2 lines: the wave sticks to the level */
    u16 place = ~CameraY & 0x1E;
    u16 value = (u16)((u16)~FrameCounter >> 2) + CameraY;
    for (int i = 0; i < 16; i++) {                          /* 0 1 2 3 4 5 6 7 8 7 6 5 4 3 2 1 */
        W16(HDMA_WAVE + place) = value + (i <= 8 ? i : 16 - i);
        place = (place + 2) & 0x1E;
    }
    scroll(BG1HOFS, (CameraX >> 2) + CameraX);
    scroll(BG2HOFS, CameraX);
    scroll_low(BG3VOFS, CameraY >> 1);
    scroll_low(BG3HOFS, CameraX >> 1);
    scroll_low(BG2VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80B7A6, upload_honey, RTS, 0) { upload_honey(); }

/* ---- ship: hold, deck, cabin, masts ---- */

/* $80B779, program 2: the hold with water */
static void upload_hold(void) { upload_with_ripples(); picture_on(); }
NATIVE(0x80B779, upload_hold, RTS, 0) { upload_hold(); }

/* $80BFDE, program 18: the dark hold. The light is a window whose edges come from the tables set_lantern() writes. */
#define Lantern W16(0x0989)                                 /* the object that carries it, 0 = none */
static void upload_dark_hold(void)
{
    enum { EDGE_LEFT = 0x2640, EDGE_RIGHT = 0x2740, TURNS_ROUND = 0x1C1C };
    start_dma();
    reg16(WH0, 0xFE01);                                     /* 1 to $FE: open */
    if (Lantern == 0) {
        reg16(WH0, 0x0001);                                 /* left behind right: closed, all is dark */
    } else {
        u16 lamp = Lantern, edge = EDGE_LEFT;
        ASSUME(is_object_block(lamp));
        u16 picture = W16(lamp + 0x1A); bool flipped = W16(lamp + 0x12) & 0x4000;
        reg8(TS, 0x13);
        if (picture == TURNS_ROUND) reg8(TS, 0);            /* seen from the front: no cone */
        else if (picture > TURNS_ROUND ? !flipped : flipped) edge = EDGE_RIGHT;
        reg16(DMA(2, DMAP), edge);
        reg16(DMA(2, A1T), HDMA_LINES + (FrameCounter & 1 ? 0 : 0x100));
    }
    set_ripples(FrameCounter & 1 ? SURFACE_ODD : SURFACE_EVEN);
    send_layer();
    picture_on();
}
NATIVE(0x80BFDE, upload_dark_hold, RTS, 0) { upload_dark_hold(); }

/* $80B977, program 6: deck. Layer 3 has a map of its own that moves by itself (far_layer_position) */
static void scroll_deck(void)
{
    scroll(BG1HOFS, CameraX);
    scroll(BG3HOFS, BackX);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG3VOFS, CameraYLessOne);
    picture_on();
}
static void send_both_layers(void)
{
    send_sprite_pictures();
    send_new_back_column();
    send_new_back_row();
    send_new_column();
    send_new_row();
    upload_next_palette();
}
static void upload_deck(void)
{
    start_dma();
    send_both_layers();
    scroll_deck();
}
NATIVE(0x80B977, upload_deck, RTS, 0) { upload_deck(); }

/* $80C5DE, program 26: the same; when update_sunset() has changed the colours of the layers they are sent */
#define SunsetChanged W16(0x0913)
static void upload_deck_at_sunset(void)
{
    start_dma();
    send_both_layers();
    if (SunsetChanged) {
        reg16(DMA(0, A1T), PALETTE_BUFFER);
        reg16(DMA(0, A2A), PALETTE_BUFFER);
        reg16(DMA(0, DAS), 0x100);
        reg16(DMA(0, DMAP), TO_CGRAM);
        reg8(DMA(0, A1B), 0x7E);
        reg8(CGADD, 0);
        reg8(MDMAEN, 1);
        SunsetChanged = 0;
    }
    scroll_deck();
}
NATIVE(0x80C5DE, upload_deck_at_sunset, RTS, 0) { upload_deck_at_sunset(); }

/* $80BC3D, program 10: cabin */
static void upload_cabin(void)
{
    start_dma();
    send_sprite_pictures();
    upload_next_palette();
    scroll(BG1HOFS, CameraX);
    scroll(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80BC3D, upload_cabin, RTS, 0) { upload_cabin(); }

/* $80BB77, program 8: masts in the rain */
static void upload_masts_in_rain(void)
{
    upload_common();
    upload_rain();
    scroll_low(BG2HOFS, (u16)((FrameCounter >> 1) + CameraX) >> 1);
    scroll_low(BG2VOFS, CameraYLessOne >> 1);
    scroll_low(BG3HOFS, ((u16)(FrameCounter + CameraX) >> 2) + CameraX);
    scroll(BG1HOFS, CameraX);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG3VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80BB77, upload_masts_in_rain, RTS, 0) { upload_masts_in_rain(); }

/* $80BDAA, program 13: masts above the clouds. Layer 3 drifts slowly up and down: its speed changes by 1/500 pixel per frame and frame. The counters count
 * fractions in 1/500: speed = CloudSpeed + CloudSpeedPart/500, place = CloudY + CloudYPart/500. */
#define CloudTurn      W16(0x06D5)                          /* 1 or -1 */
#define CloudSpeedPart W16(0x06D7)
#define CloudYPart     W16(0x06D9)
#define CloudStep      W16(0x06DB)                          /* for the next frame, whole pixels */
#define CloudY         W16(0x06DD)
#define CloudSpeed     W16(0x06DF)
static void upload_masts_in_clouds(void)
{
    upload_common();
    if (LevelNumber != 9) upload_water_tiles();
    if (standing_still()) {
        /* A bug of the original: it comes here with 16-bit registers, so FadeStep goes into $2101 (size and tiles of the sprites). As long as no fade runs it is 0, which is what
         * the game has there anyway. */
        reg16(INIDISP, W16(0x0512));
        return;
    }
    CloudY += CloudStep;
    scroll_low(BG3VOFS, CloudY);
    CloudSpeedPart += 2;
    if (CloudSpeedPart >= 500) { CloudSpeedPart -= 500; CloudSpeed += CloudTurn; }
    CloudStep = CloudSpeed;
    CloudYPart += CloudSpeedPart;
    if (CloudYPart >= 500) { CloudYPart -= 500; CloudStep += CloudTurn; }
    if ((s16)CloudTurn < 0) { if (CloudSpeed == 0xFFFF) CloudTurn = 1; }
    else if (CloudSpeed == 1) CloudTurn = 0xFFFF;
    scroll_low(BG2HOFS, FrameCounter + CameraX);
    scroll_low(BG2VOFS, 0x6F);
    scroll_low(BG3HOFS, FrameCounter * 4 + CameraX);
    scroll(BG1HOFS, CameraX);
    scroll_low(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80BDAA, upload_masts_in_clouds, RTS, 0) { upload_masts_in_clouds(); }

/* $80C466, program 23: masts in poisonous water; the rest of the scrolling is in the ripple table */
static void upload_masts_in_water(void)
{
    start_dma();
    set_drifting_wave();
    send_layer();
    upload_water_tiles();
    scroll_low(BG2VOFS, CameraYLessOne >> 1);
    scroll_low(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80C466, upload_masts_in_water, RTS, 0) { upload_masts_in_water(); }

/* ---- lava ---- */

/* $80B9C6, program 7 */
static void upload_lava_cave(void)
{
    upload_common();
    upload_lava_tiles();
    upload_lava_glow();
    upload_lava_light();
    set_lava_tables();
    scroll_low(BG3HOFS, CameraX >> 2);
    scroll_low(BG3VOFS, (u16)(CameraYLessOne - (LevelNumber == 0x21 ? 0x30 : 0)) >> 2);
}
NATIVE(0x80B9C6, upload_lava_cave, RTS, 0) { upload_lava_cave(); }

/* $80C05A, program 19: with columns of hot air */
static void upload_lava_with_steam(void)
{
    upload_common();
    upload_lava_tiles();
    scroll_low(BG3VOFS, CameraYLessOne);
    upload_steam_columns();
    set_lava_tables();
}
NATIVE(0x80C05A, upload_lava_with_steam, RTS, 0) { upload_lava_with_steam(); }

/* ---- fair, brambles, swamp, jungle, mine: layers at different speeds ---- */

/* $80BBD5, program 9: the fair at night with fireworks */
#define FireworkColor W16(0x0929)                           /* first colour of the palette the rocket uses, 0 = none */
#define PictureFlags  W8(0x0500)                            /* bit 0: a firework has gone off, flash */
static void upload_fair(void)
{
    upload_common();
    if (FireworkColor != 0 && (FrameCounter & 7) == 0)      /* the sparks change colour: 4 palettes of 32 colours */
        send_colors(0x61C2 + ((FrameCounter & 0x18) << 2), 4, FireworkColor);
    reg8(COLDATA, 0xE0);
    if (PictureFlags & 1) { PictureFlags &= ~1; reg8(COLDATA, 0xE2); }
    scroll_low(BG2HOFS, CameraX >> 3);
    scroll(BG1HOFS, CameraX);
    scroll(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80BBD5, upload_fair, RTS, 0) { upload_fair(); }

/* $80BC85, program 12: mine with glittering crystals */
static void upload_mine(void)
{
    upload_common();
    scroll_low(BG2HOFS, CameraX >> 2);
    scroll(BG1HOFS, CameraX);
    scroll(BG1VOFS, CameraYLessOne);
    upload_glints();
    scroll_low(BG2VOFS, CameraYLessOne >> 2);
    picture_on();
}
NATIVE(0x80BC85, upload_mine, RTS, 0) { upload_mine(); }

/* $80C8AA, program 32: mine with drifting mist */
static void upload_mine_with_mist(void)
{
    upload_common();
    upload_wind_wave();
    scroll_low(BG2HOFS, CameraX >> 2);
    scroll(BG1HOFS, CameraX);
    scroll(BG1VOFS, CameraYLessOne);
    scroll_low(BG2VOFS, CameraYLessOne >> 2);
    picture_on();
}
NATIVE(0x80C8AA, upload_mine_with_mist, RTS, 0) { upload_mine_with_mist(); }

/* $80BF08, program 16: swamp */
#define LevelBottom W16(0x19CA)                             /* $40 - the smallest y at the bottom of the camera's way (probably) */
static void upload_swamp(void)
{
    upload_common();
    u16 above = CameraY + LevelBottom;
    W16(HDMA_A + 1) = above < 0x80 ? above : 0x80;          /* the water's near part goes no further up than this */
    s16 below = CameraY + 0x5E - FloorScrollLimit;
    W16(HDMA_A + 7) = below < 0 ? 0 : below;
    scroll_low(BG3HOFS, CameraX >> 1);
    scroll(BG1HOFS, CameraX << 1 | CameraXFraction >> 15);  /* in front of all: twice as fast */
    scroll(BG2HOFS, CameraX);
    scroll_low(BG2VOFS, CameraYLessOne);
    scroll_low(BG3VOFS, (u16)(CameraYLessOne - 0x120) >> 2);
    picture_on();
}
NATIVE(0x80BF08, upload_swamp, RTS, 0) { upload_swamp(); }

/* $80BF82, program 17: brambles before clouds */
static void upload_brambles(void)
{
    upload_common();
    scroll_low(BG3HOFS, (u16)(CameraX + FrameCounter) >> 2);
    scroll(BG1HOFS, CameraX);
    scroll_low(BG2HOFS, CameraX >> 1);
    scroll_low(BG3VOFS, CameraYLessOne >> 2);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG2VOFS, CameraYLessOne >> 1);
    picture_on();
}
NATIVE(0x80BF82, upload_brambles, RTS, 0) { upload_brambles(); }

/* $80C847, program 31: brambles; layer 2 waves */
static void upload_waving_brambles(void)
{
    upload_common();
    upload_mist_tiles_and_wave();
    scroll_low(BG3HOFS, (u16)(CameraX + FrameCounter) >> 2);
    scroll(BG1HOFS, CameraX);
    scroll_low(BG2HOFS, CameraX >> 1);
    scroll_low(BG3VOFS, CameraYLessOne >> 2);
    scroll_low(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80C847, upload_waving_brambles, RTS, 0) { upload_waving_brambles(); }

/* $80C750, program 28: jungle */
static void upload_jungle(void)
{
    upload_common();
    scroll(BG1HOFS, CameraX);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG2HOFS, CameraX >> 1);
    scroll_low(BG3HOFS, CameraX >> 2);
    scroll(BG2VOFS, (CameraY >> 1) - 0x40);
    scroll_low(BG3VOFS, (u16)(CameraY - 0x80) >> 2);
    picture_on();
}
NATIVE(0x80C750, upload_jungle, RTS, 0) { upload_jungle(); }

/* ---- ice, castle, library ---- */

/* $80C7C6, program 29: ice cave without water. A mirror image waves on layer 3 */
static void upload_ice_cave(void)
{
    upload_common();
    set_ice_wave();
    scroll(BG1HOFS, CameraX);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG2HOFS, CameraX >> 1);
    scroll_low(BG2VOFS, CameraYLessOne >> 1);
    scroll_low(BG3VOFS, (CameraYLessOne >> 1) + 4);
    picture_on();
}
NATIVE(0x80C7C6, upload_ice_cave, RTS, 0) { upload_ice_cave(); }

/* $80C180, program 21: castle whose floor rises */
static void upload_castle(void)
{
    upload_with_ripples();
    set_floor_tables();
    upload_acid_tiles_and_colors();
    picture_on();
}
NATIVE(0x80C180, upload_castle, RTS, 0) { upload_castle(); }

/* $80C821, program 30: castle with acid */
static void upload_castle_with_acid(void)
{
    upload_with_ripples();
    upload_acid_tiles_and_colors();
    picture_on();
}
NATIVE(0x80C821, upload_castle_with_acid, RTS, 0) { upload_castle_with_acid(); }

/* $80C26B, program 22: library. The large ghost is not a sprite but layer 2; a window hides the part of the layer that would come in on the other side */
#define GhostObject W16(0x0D5A)
static void upload_library(void)
{
    upload_common();
    upload_ghost_tiles();
    u16 ghost = GhostObject, x = 0x100, hide_above, hide_below;
    ASSUME(ghost == 0 || is_object_block(ghost));
    if (ghost != 0) {
        reg16(TM, W16(ghost + 0x12));                       /* here the field for attributes says on which screens the layer is */
        x = CameraX - W16(ghost + 0x06) + 0x80;
    }
    scroll(BG2HOFS, x);
    u16 y = CameraYLessOne - W16(ghost + 0x0A) + 0x40;      /* without a ghost this reads the word at $0A: harmless, the layer is outside the picture */
    scroll_low(BG2VOFS, y);
    enum { HIDE = 0xFF60, SHOW = 0x0060 };                  /* 96 lines with the window's left edge at $FF or 0 */
    if      ((s16)(y - 0x00A0) >= 0) hide_above = HIDE, hide_below = HIDE;
    else if ((s16)(y - 0x0020) >= 0) hide_above = SHOW, hide_below = HIDE;
    else if ((s16)(y - 0xFFA0) >= 0) hide_above = SHOW, hide_below = SHOW;
    else                             hide_above = HIDE, hide_below = SHOW;
    W16(HDMA_A) = hide_above;
    W16(HDMA_A + 2) = hide_below;
    scroll(BG3HOFS, CameraX >> 1);
    scroll(BG1HOFS, CameraX);
    scroll_low(BG3VOFS, (u16)(CameraYLessOne - 0x100) >> 3);
    scroll_low(BG1VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80C26B, upload_library, RTS, 0) { upload_library(); }

/* ---- water that the seal makes cold: the colour behind everything and 32 colours of the water ---- */

/* the way there is quick (4 levels per frame, 1 near the end), then the level jumps from $40 to $B4 and goes down together with ColdTime */
static void step_cold_level(void)
{
    if (standing_still()) return;
    if (ColdTime != 0) ColdTime--;
    if (ColdTime < ColdLevel) ColdLevel--;
    else if (ColdTime > ColdLevel) {
        u16 level = ColdLevel + (ColdTime - ColdLevel >= 4 ? 4 : 1);
        ColdLevel = level == 0x40 ? 0xB4 : level;
    }
}
static u16 cold_step(u16 most)                              /* 0 = as always, most = cold */
{
    u16 level = ColdLevel;
    if (level >= 0x3F) level = ((s16)(level - 0xB4) < 0 ? 0 : level - 0xB4) + 0x3F;
    level >>= 2;
    return level < most ? level : most;
}
#define BackColor W16(0x0913)
static void show_back_color(void)
{
    reg8(CGADD, 0);
    reg8(CGDATA, (u8)BackColor);
    reg8(CGDATA, BackColor >> 8);
    picture_on();
}
static u16 at_least_0(u16 v) { return (s16)v < 0 ? 0 : v; }

/* $80C4A5, program 24: the hold full of hot water: red when hot */
static void upload_hot_hold(void)
{
    upload_with_ripples();
    step_cold_level();
    u16 cold = cold_step(0x18), hot = 0x18 - cold;
    Tmp32 = cold;
    Tmp34 = hot;
    W16(0x36) = hot | at_least_0(5 - hot) << 10;            /* red as hot as the water, some blue and green when it is cold */
    BackColor = at_least_0(2 - hot) << 5 | W16(0x36);
    send_colors(cold >= 0x14 ? 0x0910 : cold >= 0x10 ? 0x08F0 : 0x07F0, 4, 0);
    show_back_color();
}
NATIVE(0x80C4A5, upload_hot_hold, RTS, 0) { upload_hot_hold(); }

/* $80C65B, program 27: the ice cave whose water freezes: white */
static void upload_freezing_cave(void)
{
    start_dma();
    set_cave_wave();
    send_layer();
    scroll_low(BG2HOFS, CameraX >> 1);
    scroll_low(BG2VOFS, CameraYLessOne >> 1);
    step_cold_level();
    u16 cold = cold_step(0x1C);
    Tmp32 = Tmp34 = cold;
    W16(0x36) = cold | cold << 10;
    BackColor = cold << 5 | W16(0x36);
    send_colors(cold >= 0x14 ? 0x394E : cold >= 0x0C ? 0x396E : 0x0910, 4, 0);
    show_back_color();
}
NATIVE(0x80C65B, upload_freezing_cave, RTS, 0) { upload_freezing_cave(); }

/* ---- rooms of the last enemies ---- */

/* $80C074, program 20: the hall with the living sword. While bit 9 of FightFlags is set its colours pulse */
#define FightFlags W16(0x06A5)
#define PulsePhase W16(0x0084)
static void upload_sword_hall(void)
{
    enum { HALL_COLORS = 0xFD2CF0, FIRE_TILES = 0x80CAE5 };
    upload_common();
    if (FightFlags & 0x0200) {
        reg8(CGADD, 1);
        u16 speed = FrameCounter >> 2 & 0x1F;               /* the pulse itself gets faster and slower */
        if (speed & 0x10) speed ^= 0x1F;
        PulsePhase += speed;
        u16 dark = PulsePhase >> 1 & 0x3F;
        if (dark & 0x20) dark ^= 0x3F;
        Tmp32 = dark;
        Tmp34 = dark << 5;
        W16(0x36) = dark << 10;
        for (int i = 0; i < 15; i++) {
            u16 color = rom16(HALL_COLORS + 2 * i);
            W16(0x38) = darker_part(color, 0x001F, dark) | darker_part(color, 0x03E0, dark << 5);
            color = darker_part(color, 0x7C00, dark << 10) | W16(0x38);
            reg8(CGDATA, (u8)color);
            reg8(CGDATA, color >> 8);
        }
    }
    reg16(VMADD, 0x7010);
    if ((FrameCounter & 7) == 0) {                          /* the fire: 8 pictures, from the last to the first */
        u16 tiles = rom16(FIRE_TILES + ((FrameCounter >> 2 & 0x0E) ^ 0x0E));
        reg16(DMA(1, A1T), tiles);
        reg16(DMA(1, A2A), tiles);
        reg16(DMA(1, DAS), 0x09A0);
        reg16(DMA(1, DMAP), TO_VRAM);
        reg8(DMA(1, A1B), 0xF3);
        reg8(MDMAEN, 2);
    }
    SpriteTileLimit = (FrameCounter & 7) == 7 ? 4 : SpriteTileNormal;      /* the next frame brings fire: hardly any time for sprites */
    scroll(BG1HOFS, CameraX);
    scroll(BG2HOFS, CameraX + 0x80);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG2VOFS, CameraYLessOne);
    picture_on();
}
NATIVE(0x80C074, upload_sword_hall, RTS, 0) { upload_sword_hall(); }

/* $80C584, program 25: the last fight */
static void upload_last_room(void)
{
    upload_common();
    scroll(BG1HOFS, CameraX);
    scroll(BG2HOFS, CameraX + 0x80);
    scroll_low(BG1VOFS, CameraYLessOne);
    scroll_low(BG2VOFS, CameraYLessOne);
    picture_on();
    scroll(BG3HOFS, FrameCounter + CameraX);                /* mist (probably) */
}
NATIVE(0x80C584, upload_last_room, RTS, 0) { upload_last_room(); }

/* ---- never used by a level: 0, 4, 5, 11 ---- */

/* $80B705, program 0 */
static void upload_unused_0(void)
{
    start_dma();
    send_sprite_pictures();
    upload_next_palette();
    picture_on();
    read_pads();
}
NATIVE(0x80B705, upload_unused_0, RTS, 0) { upload_unused_0(); }

/* $80B720, program 5 */
static void upload_unused_5(void) { start_dma(); picture_on(); }
NATIVE(0x80B720, upload_unused_5, RTS, 0) { upload_unused_5(); }

/* $80B95F and $80BC6D, programs 4 and 11: what A holds after the sprites' pictures goes into the vertical scroll of layers 1 and 2 (unfinished) */
static void upload_unused_4(void)
{
    start_dma();
    send_sprite_pictures();
    reg16(BG1VOFS, cpu.a);
    picture_on();
}
NATIVE(0x80B95F, upload_unused_4, RTS, 0) { upload_unused_4(); }
NATIVE(0x80BC6D, upload_unused_11, RTS, 0) { upload_unused_4(); }
