/* The 27 screen effects of a stage: which HDMA channels run, and their tables in $7E8012-$7E8FFF as they are at the start. The frame programs (area scene)
 * change the values in them. $BB9A93-$BBABE1. docs/loader.md */
#include "loader.h"

/* The tables of all effects lie at the same places; the names are those of the most common use */
enum {
    T_MAIN = 0x8012, T_VALUES = 0x80D2, T_MASK = 0x80E2, T_SECOND = 0x80F2, T_BG2 = 0x8552, T_MOSAIC = 0x8812, T_BG3 = 0x8832,
    T_BG3_X = 0x884B, T_WINDOW = 0x8864, T_WAVES = 0x886C,
};
#define SpriteTileLimit  W16(0x0078)        /* how much sprite tile data an upload may take; the more HDMA and tiles a level has, the less */
#define FadeA            W16(0x0911)
#define FadeB            W16(0x0913)

/* one channel: `target` is the register's low byte << 8 | transfer mode ($40 = the table holds addresses, in bank `data_bank`) */
static void channel(int n, u16 target, u16 table, u8 bank, u8 data_bank)
{
    u16 r = 0x4300 + n * 16;
    reg16(r, target);
    reg16(r + 2, table);
    reg8(r + 4, bank);
    reg8(r + 7, data_bank);
}
/* the high byte switches the channels on (bit n = channel n) at the next vblank; the low byte: channel 0, the sprites */
static void run_channels(u8 channels) { SceneDma = channels << 8 | 1; }

/* an entry of a table: for so many lines this value. The next entry's address. The original writes words everywhere, so a byte more than the entry */
static u16 lines1(u16 at, u8 count, u8 value) { W16(at) = count; W16(at + 1) = value; return at + 2; }
static u16 lines2(u16 at, u8 count, u16 value) { W16(at) = count; W16(at + 1) = value; return at + 3; }
static u16 lines4(u16 at, u8 count, u16 value, u16 value2) { W16(at) = count; W16(at + 1) = value; W16(at + 3) = value2; return at + 5; }
static void end(u16 at) { W16(at) = 0; }

static void ordinary(void) { SpriteTileLimit = 0x2C; }                  /* $BBA8DD */
NATIVE(0xBBA8DD, ordinary, RTS, 0) { ordinary(); }

static void no_effect(void) { ordinary(); run_channels(0); }
static void no_effect_4(void) { SpriteTileLimit = 0x04; run_channels(0); }
static void no_effect_24(void) { SpriteTileLimit = 0x24; run_channels(0); }
static void no_effect_5(void) { SpriteTileLimit = StageKind == 3 ? 0x24 : 0x1C; run_channels(0); }
static void no_effect_7(void) { ordinary(); end(T_MAIN); run_channels(0); }
NATIVE(0xBB9E6A, no_effect, RTS, 0) { no_effect(); }
NATIVE(0xBB9E74, no_effect_4, RTS, 0) { no_effect_4(); }
NATIVE(0xBBA1FF, no_effect_24, RTS, 0) { no_effect_24(); }
NATIVE(0xBBA5A9, no_effect_5, RTS, 0) { no_effect_5(); }
NATIVE(0xBB9E59, no_effect_7, RTS, 0) { no_effect_7(); }

/* ---- one table of one or two values a line ------------------------------------------------------------------------ */

static void window_edge(void)                                       /* 8: $2126, the left edge of window 1 */
{
    SpriteTileLimit = 0x24;
    end(lines1(lines1(T_MAIN, 0x60, 0), 1, 0));
    channel(2, 0x2600, T_MAIN, 0x7E, 0);
    run_channels(1 << 2);
}
NATIVE(0xBB9A93, window_edge, RTS, 0) { window_edge(); }

static void split_bg1_height(void)                                  /* 3: BG1VOFS, three parts; the first value is not set here */
{
    ordinary();
    if (LevelNumber == 0x63) SpriteTileLimit = 0x1C;
    W16(T_MAIN) = 0x40;
    lines2(T_MAIN + 3, 0x60, 0x60);
    W16(T_MAIN + 6) = 1;
    end(T_MAIN + 9);
    channel(1, 0x0E02, T_MAIN, 0x7E, 0);
    run_channels(1 << 1);
}
NATIVE(0xBB9ACA, split_bg1_height, RTS, 0) { split_bg1_height(); }

/* an offset for every 16 lines, 0 at first; an object without a picture moves them (script `watcher` of the table at $FF047E) */
static void strips(u8 reg)
{
    u16 at = T_MAIN;
    for (int i = 0; i < 34; i++) at = lines2(at, 16, 0);
    channel(1, reg << 8 | 2, T_MAIN, 0x7E, 0);
    run_channels(1 << 1);
}
static void strips_bg1(void)                                        /* 20 */
{
    ordinary();
    strips(0x0D);
    spawn_unseen(spawn_script(StageKind != 1 ? 0xD0 : LevelNumber == 0x87 ? 0x136 : 0x7A));
}
static void strips_bg2(void) { SpriteTileLimit = 0x24; strips(0x0F); spawn_unseen(spawn_script(0xDC)); }    /* 1 */
static void strips_bg3(void)                                        /* 24: 15 strips, their values stay as they are */
{
    ordinary();
    for (int i = 0; i < 15; i++) W16(T_MAIN + i * 3) = 16;
    channel(1, 0x1102, T_MAIN, 0x7E, 0);
    run_channels(1 << 1);
    spawn_unseen(spawn_script(LevelNumber == 0xBB ? 0x120 : 0xDA));
}
NATIVE(0xBB9B18, strips_bg1, RTS, 0) { strips_bg1(); }
NATIVE(0xBBA20B, strips_bg2, RTS, 0) { strips_bg2(); }
NATIVE(0xBB9E0F, strips_bg3, RTS, 0) { strips_bg3(); }

static void table_bg3(void) { ordinary(); channel(1, 0x1142, 0xA07E, 0xBB, 0x7E); run_channels(1 << 1); }   /* 13: BG3HOFS, table in ROM */
NATIVE(0xBBA00D, table_bg3, RTS, 0) { table_bg3(); }

/* ---- waves: the table names one of 16 words that go round --------------------------------------------------------- */

static void waves_bg1_height(void)                                  /* 15, 16: BG1VOFS, a value for two lines */
{
    ordinary();
    SpriteTileLimit = 0x24;
    for (int i = 0; i < 112; i++) lines2(T_SECOND + i * 3, 2, T_VALUES + (i + 1) * 2 % 32);
    channel(1, 0x0E42, T_SECOND, 0x7E, 0x7E);
    run_channels(1 << 1);
}
NATIVE(0xBBA031, waves_bg1_height, RTS, 0) { waves_bg1_height(); }

static void waves_bg1_both(void)                                    /* 22: BG1HOFS a value for four lines, BG1VOFS */
{
    ordinary();
    for (int i = 0; i < 64; i++) {
        lines2(T_MAIN + i * 3, 4, T_VALUES + i * 2 % 32);
        lines2(0x85D2 + i * 3, 4, 0x8812 + i * 2 % 32);
    }
    for (int i = 0; i < 8; i++) {
        lines2(T_SECOND + i * 3, 0x9F, 0x8552);                     /* $9F: 31 lines, a new word for each */
        lines2(T_SECOND + 0x18 + i * 3, 0x9F, 0x8592);
    }
    channel(1, 0x0E42, T_SECOND, 0x7E, 0x7E);
    channel(2, 0x0D42, T_MAIN, 0x7E, 0x7E);
    run_channels(1 << 1 | 1 << 2);
}
NATIVE(0xBBA24F, waves_bg1_both, RTS, 0) { waves_bg1_both(); }

static void window_and_rom_tables(void)                             /* 21: both offsets of BG1 from tables in ROM, window 1 from $FF to 0: closed */
{
    ordinary();
    u16 at = lines2(0x8332, 1, 0xFF00);
    at = lines2(at, 1, 0xFF00);
    end(lines2(at, 1, 0x00FF));
    channel(1, 0x0E42, 0xA35F, 0xBB, 0);
    channel(2, 0x0D42, 0xA408, 0xBB, 0x7E);
    channel(3, 0x2601, 0x8332, 0x7E, 0);
    run_channels(1 << 1 | 1 << 2 | 1 << 3);
}
NATIVE(0xBBA2E2, window_and_rom_tables, RTS, 0) { window_and_rom_tables(); }

/* ---- 9, 10: a surface: both layers' offsets, the tile maps and the colour arithmetic change at one line --------------- */
static void surface_tables(u8 math_above, u8 math_below)
{
    W16(0x8012) = W16(0x8022) = W16(0x8032) = 0x40;                 /* three tables: $40 lines, 1 line, 1 line */
    W16(0x8017) = W16(0x801C) = W16(0x8027) = W16(0x802C) = W16(0x8035) = W16(0x8038) = 1;
    W16(0x8033) = W16(0x8036) = 0x6779;                             /* BG1SC, BG2SC, and the other way round below */
    W16(0x8039) = 0x7967;
    /* The two marks for the end, at $8021 and $8031, are written as words like all the rest and wipe out the first count of the next table */
    static const u8 zero[] = { 0x13, 0x15, 0x18, 0x1A, 0x1D, 0x1F, 0x21, 0x23, 0x25, 0x28, 0x2A, 0x2D, 0x2F, 0x31, 0x3B };
    for (unsigned i = 0; i < sizeof zero; i++) W16(0x8000 + zero[i]) = 0;
    end(lines1(lines1(lines1(0x803C, 1, math_above), 1, math_above), 1, math_below));
}
static void surface_channels(void)
{
    channel(1, 0x0D03, 0x8012, 0x7E, 0);
    channel(2, 0x0F03, 0x8022, 0x7E, 0);
    channel(3, 0x0701, 0x8032, 0x7E, 0);
    channel(4, 0x3100, 0x803C, 0x7E, 0);
}
static void surface_9(void)
{
    W16(0x0959) = LevelNumber == 0x08 ? 0x02 : 0x44;
    SpriteTileLimit = 0x1C;
    surface_tables(0x43, 0x42);
    end(lines1(lines1(0x8043, 0x40, 0), 1, 4));                     /* subscreen */
    surface_channels();
    channel(5, 0x2D00, 0x8043, 0x7E, 0);
    channel(6, 0x1142, 0x9CBC, 0xBB, 0x7E);
    run_channels(0x7E);
}
static void surface_10(void) { ordinary(); surface_tables(0x87, 0x86); surface_channels(); run_channels(0x1E); }
NATIVE(0xBB9B79, surface_9, RTS, 0) { surface_9(); }
NATIVE(0xBB9D1D, surface_10, RTS, 0) { surface_10(); }

/* ---- 4, 12, 23: colours of the fixed colour from a table in ROM, BG2 in strips ------------------------------------------ */
static void color_strips(void)                                      /* $BBA662 */
{
    u16 at = lines2(T_MAIN, 0x18, 0);
    at = lines2(at, 0x18, 0);
    at = lines2(at, 0x38, 0);
    lines2(at, 0xFF, 1);
    channel(1, 0x0F02, T_MAIN, 0x7E, 0);
    channel(2, 0x3200, 0xA6D3, 0xBB, 0);
    run_channels(1 << 1 | 1 << 2);
}
NATIVE(0xBBA662, color_strips, RTS, 0) { color_strips(); }

/* $BBA605: 128 colours at $FD334E, each as three words with one component in each (red in the high byte), to $7E8928 for fading, and put together to $7E8C28; then
 * the fade runs to its end at once */
static void prepare_fade(void)
{
    enum { PARTS = 0x8928, COLORS = 0x8C28 };
    FadeA = 0x100;
    for (int i = 0x2FE; i >= 0; i -= 2) W16(PARTS + i) = rom16(0xFD334E + i);
    for (int i = 0; i < 128; i++) {
        u16 part = PARTS + i * 6;
        Tmp34 = (W16(part) >> 8 & 0x001F) | (W16(part + 2) & 0x03E0);
        W16(COLORS + i * 2) = Tmp34 | (W16(part + 4) & 0x7C00);
    }
    cpu.db = 0xBB;
    do {
        FadeB = 0;
        original(0x80DD63, RTL);                                    /* a step of the fade (area scene) */
    } while (FadeB != 0);
    FadeB = 1;
}
NATIVE(0xBBA605, prepare_fade, RTS, 0) { prepare_fade(); }
/* $BBA5E1: stage $71 as if the camera were at $1C31 */
static void prepare_stage_fade(void)
{
    if (LevelNumber != 0x71) { prepare_fade(); return; }
    u16 camera = W16(0x17BA), fade = FadeA;
    FadeA = 0;
    W16(0x17BA) = 0x1C31;
    prepare_fade();
    FadeA = fade;
    W16(0x17BA) = camera;
}
NATIVE(0xBBA5E1, prepare_stage_fade, RTS, 0) { prepare_stage_fade(); }

static void colors(void) { ordinary(); color_strips(); }            /* 4, 12 */
static void colors_with_fade(void) { spawn(spawn_script(2)); prepare_stage_fade(); colors(); }  /* 23 */
NATIVE(0xBBA5C9, colors, RTS, 0) { colors(); }
NATIVE(0xBBA5DA, colors_4, RTS, 0) { colors(); }
NATIVE(0xBBA5D0, colors_with_fade, RTS, 0) { colors_with_fade(); }

/* ---- 6, 14, 17-19, 25, 26: water: waves in the layers, the picture under the surface in other colours --------------------- */
enum { SURFACE_SCRIPT = 0x0FD2 };                                   /* the object that moves the surface */

static void water_waves(void)                                       /* BG1HOFS: from $7E00B6, four sums of the camera and a wave */
{
    u16 at = lines2(lines2(T_WAVES, 0x40, 0xB6), 0x40, 0xB6);
    for (int i = 0; i < 56; i++) at = lines2(at, 4, 0xB6 + i % 4 * 4);
    end(at);
}
static void water_layers(void)                                      /* which layers are on, from the top: 7, then 5, below 4 */
{
    end(lines1(lines1(lines1(lines1(T_MASK, 0x7F, 7), 0x08, 7), 0x30, 5), 1, 4));
}
static void water_colors(void)
{
    end(lines4(lines4(lines4(T_VALUES, 0x78, 0, 0x20C4), 1, 0, 0x20C4), 1, 0, 0x14A0));
}

static void water_tables(void)                                      /* 6 and 14 have the same tables */
{
    ordinary();
    water_layers();
    water_waves();
    u16 at = lines2(lines2(T_MAIN, 0x40, T_VALUES), 0x40, T_VALUES);
    for (int i = 0; i < 56; i++) at = lines2(at, 8, T_VALUES + i % 4 * 4);
    end(at);
    channel(6, 0x2C00, T_MASK, 0x7E, 0x7E);
    channel(2, 0x0D43, T_WAVES, 0x7E, 0x7E);
    channel(3, 0x0F43, T_MAIN, 0x7E, 0x7E);
    channel(4, 0x1142, T_BG3_X, 0x7E, 0x7E);
    channel(7, 0x1202, T_BG3, 0x7E, 0);
}
static void water_14(void) { water_tables(); spawn_bare(SURFACE_SCRIPT); set_water_level(); run_channels(0xDC); }
static void water_6(void)
{
    water_tables();
    W16(0x0D4E) = 0x1680;                                           /* set_water_level() sets it, too */
    set_water_level();
    spawn_bare(SURFACE_SCRIPT);
    run_channels(0xDC);
}
NATIVE(0xBB9E80, water_14, RTS, 0) { water_14(); }
NATIVE(0xBBA416, water_6, RTS, 0) { water_6(); }

static void water_with_window(void)                                 /* 17: a round window (or a cone of light) as well */
{
    enum { EDGES = 0x80F9 };
    ordinary();
    water_colors();
    water_waves();
    end(lines2(lines2(T_SECOND, 0xF0, EDGES), 0xF0, EDGES + 0x70));     /* 2 x 112 lines, a byte for each */
    for (u16 i = 0; i != 0xE2; i++) {                               /* down from $FF by 2 to 0, up again, plus $30, not over $FF */
        u16 edge = i * 2;
        if (!(edge & 0x100)) edge ^= 0xFF;
        edge = (edge & 0xFF) + 0x30;
        W16(EDGES + i) = edge < 0xFF ? edge : 0xFF;
    }
    u16 color = rom16(0xFD2BEE);
    u16 at = lines4(lines4(T_BG3, 0x6F, 0, color), 0x6F, 0, color); /* colour 0 */
    lines2(at, 1, 0);
    end(at + 3);
    channel(1, 0x0D43, T_WAVES, 0x7E, 0);
    channel(2, 0x2640, T_SECOND, 0x7E, 0x80);
    channel(3, 0x2103, T_BG3, 0x7E, 0x7E);
    channel(5, 0x0F03, T_BG2, 0x7E, 0);
    channel(6, 0x0800, T_MOSAIC, 0x7E, 0);
    set_water_level();
    spawn_bare(SURFACE_SCRIPT);
    run_channels(0x6E);
}
NATIVE(0xBBA726, water_with_window, RTS, 0) { water_with_window(); }

static void deep_water(void)                                        /* $BBA9F7: all seven channels */
{
    water_colors();
    water_layers();
    u16 at = lines2(lines2(lines2(T_SECOND, 0x2C, 0), 0x1E, 0), 0x26, 0);
    lines2(at, 0xFF, 1);
    end(lines2(lines2(T_WINDOW, 0xF8, 0x8000), 1, 0x0911));         /* colours: the last line's from FadeA, FadeB */
    FadeA = 0;
    FadeB = 0x1440;
    water_waves();
    channel(1, 0x0D43, T_WAVES, 0x7E, 0x7E);
    channel(2, 0x2143, T_WINDOW, 0x7E, 0x80);
    channel(3, 0x2C00, T_MASK, 0x7E, 0);
    channel(4, 0x1142, T_BG3_X, 0x7E, 0x7E);
    channel(5, 0x0F03, T_BG2, 0x7E, 0);
    channel(6, 0x0800, T_MOSAIC, 0x7E, 0);
    channel(7, 0x1202, T_BG3, 0x7E, 0);
}
NATIVE(0xBBA9F7, deep_water, RTS, 0) { deep_water(); }
static void water_19(void)
{
    ordinary();
    deep_water();
    set_water_level();
    spawn_bare(SURFACE_SCRIPT);
    run_channels(0xFE);
}
static void water_18(void) { water_19(); W16(T_WINDOW + 1) = 0x81E0; set_water_level(); }
static void water_25(void) { water_19(); FadeA = 0; FadeB = 0x03E0; }
static void water_26(void)                                          /* no surface object: the split lines are fixed */
{
    ordinary();
    deep_water();
    W16(0x0D4E) = 0x7FFF;
    run_channels(0x7E);
    end(lines2(lines2(lines2(T_MASK, 0x7C, 0x0211), 0x50, 0x0215), 1, 0x0314));                     /* main and subscreen */
    end(lines1(lines1(lines1(lines1(T_BG3, 0x6C, 0x20), 0x50, 0x20), 0x10, 0x60), 1, 0x20));        /* colour arithmetic */
    W16(T_BG3_X) = 0x7C; W16(T_BG3_X + 3) = 0x50; W16(T_BG3_X + 6) = 1; end(T_BG3_X + 9);
    channel(2, 0x3100, T_BG3, 0x7E, 0);
    channel(3, 0x2C01, T_MASK, 0x7E, 0);
    channel(4, 0x1102, T_BG3_X, 0x7E, 0);
}
NATIVE(0xBBA9E0, water_19, RTS, 0) { water_19(); }
NATIVE(0xBBA9D2, water_18, RTS, 0) { water_18(); }
NATIVE(0xBBA8E3, water_25, RTS, 0) { water_25(); }
NATIVE(0xBBA8F3, water_26, RTS, 0) { water_26(); }

/* table $BB95BC */
void run_screen_effect(u16 effect)
{
    static void (*const effects[27])(void) = {
        no_effect, strips_bg2, no_effect_24, split_bg1_height, colors, no_effect_5, water_6, no_effect_7, window_edge, surface_9, surface_10,
        no_effect_4, colors, table_bg3, water_14, waves_bg1_height, waves_bg1_height, water_with_window, water_18, water_19, strips_bg1,
        window_and_rom_tables, waves_bg1_both, colors_with_fade, strips_bg3, water_25, water_26,
    };
    effects[effect]();
}
