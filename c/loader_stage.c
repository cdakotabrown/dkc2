/* A stage is loaded: its description, tiles and colours, the shape of the level, the Kongs. $BB91FB-$BB9A92, $BBACE2-$BBB34C. docs/loader.md */
#include "loader.h"
#include "kernel.h"
#include "sound.h"

#define LayoutData       W16(0x0098)        /* 24-bit address of the unpacked shape of the level */
#define LayoutDataBank   W8(0x009A)
#define BlockData        W16(0x17B4)        /* 24-bit address (bank $9B) of what is in the 32 x 32 blocks */
#define BlockDataBank    W8(0x009B)
#define LayoutFlags      W16(0x0B86)        /* $20 the blocks are packed, $400 the shape is packed */
#define ScrollKind       W16(0x0AB4)        /* 0-8, the low 4 bits; from the layout's record */
#define HookBefore       W16(0x00DD)        /* routines in $BB that a kind of picture asks for, before and after the shape is unpacked; 0 = none */
#define HookAfter        W16(0x00DF)
#define CameraX          W16(0x17BA)
#define CameraY          W16(0x17C0)
#define BackgroundVram   W16(0x17B6)

/* ---- others' routines ---- */
static void call_bank(u16 address) { original(0xBB0000 | address, RTS); }           /* a routine of this bank from a table in ROM or memory */
static void set_up_registers(void) { original(0x80858B, RTL); }                     /* kernel: all picture registers */
static void clear_variables(void) { original(0x8088D2, RTL); }
static void clear_vram(void) { original(0x8085B5, RTL); }
static void set_up_camera(u16 kind) { cpu.a = kind; original(0xB5BCA8, RTL); }      /* level */
static void set_up_layers(void) { original(0xB5B9ED, RTL); }
static void place_bananas(void) { original(0xB5F109, RTL); }                        /* map_bananas.c */
static void draw_column(void) { original(0xB5ADD8, RTL); }                          /* level: one column of a layer to VRAM */

/* ---- the description ---------------------------------------------------------------------------------------- */

/* $BBAF0F: from the table at $FD0000. The low byte is the stage, the high byte the entrance. */
bool read_stage(u16 stage_and_entrance, u16 to)
{
    const u32 BANK = 0xFD0000;
#define TO(field) W16((u16)(to + (field)))
    Tmp34 = stage_and_entrance;
    Tmp32 = stage_and_entrance >> 8;
    u32 at = BANK + rom16(BANK + (stage_and_entrance & 0xFF) * 2);
    u16 kind = rom16(at);
    at += 2;
    TO(ST_KIND) = kind;
    if (kind == 4 || kind == 5) return true;                /* a number without a stage */
    if (kind > 6) return false;
    if (kind == 1) W8(to + ST_BONUS) = rom8(at++);

    W16(0x36) = rom16(at);                                  /* the look: shared by several stages */
    W16(0x38) = rom16(at + 2);
    u8 layout = rom8(at + 2);
    at += 3;
    while (rom16(at) != 0) {                                /* 24-bit addresses, not used; no stage has any */
        W16(0x39) = rom16(at);
        W16(0x3B) = rom16(at + 2);
        at += 3;
    }
    at += 2;
    TO(ST_ENTRY) = rom8(at++);
    TO(0x38) = rom16(at);
    TO(0x3A) = rom8(at + 2);
    at += 3;

    /* entrances: 5 bytes each: a byte, x, y; $FF ends the list */
    TO(ST_LIST) = at;
    TO(ST_ENTRANCE) = 0;
    while (rom8(at + 5) != 0xFF && !(--Tmp32 & 0x8000)) { TO(ST_ENTRANCE)++; at += 5; }
    W8(to + 0x3B) = rom8(at);
    TO(ST_LAYOUT) = layout;

    u32 look = BANK + W16(0x36);
    TO(ST_VIDEO) = rom16(look);
    TO(ST_EFFECT) = rom16(look + 2);
    TO(ST_SONG) = rom16(look + 4);
    StagePalette = rom16(look + 6);
    TO(ST_BEFORE) = rom16(look + 8);
    TO(ST_AFTER) = rom16(look + 10);
    TO(ST_REGISTERS) = rom8(look + 12);
    TO(ST_TILES) = rom8(look + 13);
    TO(0x12) = rom16(look + 14);
    TO(0x14) = rom16(look + 16);
    TO(ST_CAMERA) = rom8(look + 18);
    TO(ST_FLAGS) = rom16(look + 19);
    TO(ST_START_X) = rom16(at + 1);
    TO(ST_START_Y) = rom16(at + 3);
    for (at += 5; rom8(at) != 0xFF; at += 5) TO(ST_ENTRANCE)++;     /* so in the end it is always the last one */
    at++;

    for (int i = 0; i < 8; i++) TO(ST_EXITS + i * 2) = 0;
    for (u16 exit = ST_EXITS; !(rom16(at) & 0x8000); exit += 2, at += 2) TO(exit) = rom16(at);
    at += 2;
    TO(0x1A) = rom16(at);
    TO(ST_NEXT) = at + 2;
    return false;
#undef TO
}
enum { STAGES = 206 };                       /* entries of the table at $FD0000; 196-205 are no stages (kind 4 or 5, two bytes): the contest asks for them */
NATIVE(0xBBAF0F, read_stage, RTL, C) { ASSUME(cpu.x == STAGE || cpu.x == OTHER_STAGE); ASSUME((cpu.a & 0xFF) < STAGES); cpu.c = read_stage(cpu.a, cpu.x); }
NATIVE(0xBBAF0C, read_this_stage, RTL, C) { ASSUME((cpu.a & 0xFF) < STAGES); cpu.c = read_stage(cpu.a, STAGE); }

/* ---- tiles, colours, registers for the 21 kinds of picture (table $BB9592) ------------------------------------ */

static void load_layer_palette(void) { load_palette_from(StagePalette, 0x20, 0); }  /* $BB94B6: 128 colours */
NATIVE(0xBB94B6, load_layer_palette, RTS, 0) { load_layer_palette(); }
static void load_stage_tiles(void) { load_tiles(1); load_tiles(STAGE_W(ST_TILES)); }
static void load_stage_registers(void) { load_registers(STAGE_W(ST_REGISTERS)); }

static void video_plain(void) { load_stage_tiles(); load_layer_palette(); load_stage_registers(); }            /* 17, 15 */
static void video_with_palette(u16 palette) { StagePalette = palette; video_plain(); }
static void video_2(void) { video_with_palette(0x2AEE); }
static void video_3(void) { video_with_palette(0x29EE); }
static void video_20(void) { video_with_palette(0x1610); }
static void video_7(void)
{
    load_stage_tiles();
    load_layer_palette();
    load_palette_from(0x15F0, 4, 0x70);
    load_stage_registers();
}
static void video_1(void)                                   /* a third layer from a packed map, without its priority bits */
{
    load_stage_tiles();
    load_layer_palette();
    load_palette_from(0x268E, 4, 0x10);
    load_stage_registers();
    unpack(0x8B07, 0xE9, 0xF800);
    reg16(0x2116, 0x6000);
    for (u16 i = 0; i != 0x800; i += 2) reg16(0x2118, W16(0x1F800 + i) & 0xE7FF);
}
static void video_fixed_palette(u16 palette)                /* 16, 4, 5, 13: the palette of the picture, not the stage's */
{
    load_stage_tiles();
    load_stage_registers();
    load_palette_from(palette, 0x20, 0);
}
static void video_16(void) { video_fixed_palette(0x3A4E); }
static void video_4(void) { video_fixed_palette(0x324E); }
static void video_5(void) { video_fixed_palette(0x304E); }
static void video_13(void) { video_fixed_palette(0x07F0); }
static void start_shimmer(void)                             /* $BB9798; the meaning of the two numbers is open */
{
    bool special = LevelNumber == 0xC3;
    W8(0x19AD) = special ? 1 : 3;
    W16(0x092D) = special ? 1 : 2;
}
static void video_6(void) { video_plain(); load_palette_from(0x2EEE, 0x20, 0); start_shimmer(); }
static void video_0(void) { video_plain(); load_palette_from(0x1710, 0x20, 0); start_shimmer(); }
static void video_12(void) { video_plain(); load_palette_from(0x2BEE, 0x20, 0); }
static void video_14(void)
{
    load_stage_tiles();
    load_layer_palette();
    load_palette_from(0x268E, 4, 0x70);
    load_stage_registers();
    W16(0x19BE) = 0x300;
    W16(0x19C2) = 0;
}
static void video_10(void)
{
    video_plain();
    u8 db = cpu.db;
    original(0xB4AC65, RTL);                                /* fills $7E3E00 (area anim) */
    cpu.db = db;
    reg16(0x2116, 0x7400);
    reg8(0x4300, 1);
    reg8(0x4301, 0x18);
    reg16(0x4302, 0x3E00);
    reg8(0x4304, 0x7E);
    reg16(0x4305, 0x600);
    reg8(0x4307, 0);
    reg8(0x420B, 1);
    if (LevelNumber == 0x22) load_palette_from(0x326E, 4, 0x10);
}
/* pictures whose background has a shape of its own: layout 1 or 4, unpacked to $7FF800 and drawn once */
static void video_with_background(u16 before, u16 after) { video_plain(); HookBefore = before; HookAfter = after; }
static void video_9(void) { video_with_background(0x99ED, 0x99F3); }
static void video_11(void) { video_with_background(0x99A5, 0x99AB); }
static void video_8(void) { video_9(); load_palette_from(0x0DD0, 4, 0); }
static void video_19(void)
{
    video_plain();
    reg16(0x2116, 0x6700);
    for (u16 i = 0; i != 0x100; i += 2) reg16(0x2118, rom16(0xE9A805 + i) | 0x2000);
    HookBefore = 0x98E2;
    HookAfter = 0x98E8;
    set_water_level();
}
static void video_18(void)
{
    BackgroundVram = 0x6000;
    video_plain();
    load_palette_from(0x2DCE, 4, 0);
    W16(0x0D4E) = 0x2700;
    set_water_level();
    HookBefore = 0x98E2;
    HookAfter = 0x98E8;
}
static void (*const video_setups[21])(void) = {
    video_0, video_1, video_2, video_3, video_4, video_5, video_6, video_7, video_8, video_9, video_10,
    video_11, video_12, video_13, video_14, video_plain, video_16, video_plain, video_18, video_19, video_20,
};
NATIVE(0xBB9788, video_0, RTS, 0) { video_0(); }
NATIVE(0xBB966F, video_1, RTS, 0) { video_1(); }
NATIVE(0xBB9650, video_2, RTS, 0) { video_2(); }
NATIVE(0xBB9631, video_3, RTS, 0) { video_3(); }
NATIVE(0xBB96F8, video_4, RTS, 0) { video_4(); }
NATIVE(0xBB971B, video_5, RTS, 0) { video_5(); }
NATIVE(0xBB9761, video_6, RTS, 0) { video_6(); }
NATIVE(0xBB960B, video_7, RTS, 0) { video_7(); }
NATIVE(0xBB9874, video_8, RTS, 0) { video_8(); }
NATIVE(0xBB99DB, video_9, RTS, 0) { video_9(); }
NATIVE(0xBB9828, video_10, RTS, 0) { video_10(); }
NATIVE(0xBB9993, video_11, RTS, 0) { video_11(); }
NATIVE(0xBB97B4, video_12, RTS, 0) { video_12(); }
NATIVE(0xBB973E, video_13, RTS, 0) { video_13(); }
NATIVE(0xBB97F9, video_14, RTS, 0) { video_14(); }
NATIVE(0xBB96BC, video_15, RTS, 0) { video_plain(); }
NATIVE(0xBB96D5, video_16, RTS, 0) { video_16(); }
NATIVE(0xBB95F2, video_plain, RTS, 0) { video_plain(); }
NATIVE(0xBB98B4, video_18, RTS, 0) { video_18(); }
NATIVE(0xBB9885, video_19, RTS, 0) { video_19(); }
NATIVE(0xBB97DA, video_20, RTS, 0) { video_20(); }

/* ---- backgrounds with a shape of their own ---- */

/* $BB9A73 */
static void fetch_column(void) { original((ScrollKind & 0xF) == 5 ? 0xB5B0FC : 0xB5AC9C, RTL); }
/* $BB9A23: 64 columns of 8 pixels from $7FF800 */
static void draw_background(void)
{
    LayoutData = 0xF800;
    W16(0x9A) = 0x007F;
    W16(0x17C8) = 0;
    BlockDataBank = 0x80;
    W16(0x17D2) = W16(0x17D6) = W16(0x17B8) = CameraX = 0;
    W16(0x17CA) = 0xF8;
    W16(0x17C2) = W16(0x17CE) = 0;
    W16(0x17D6) = 8;
    for (int column = 0; column < 64; column++) {
        fetch_column();
        draw_column();
        W16(0x17D6) = 8;
        CameraX += 8;
    }
}
NATIVE(0xBB9A23, draw_background, RTS, 0) { draw_background(); }

static void draw_two_backgrounds(u16 y1, u16 vram1, u16 y2, u16 vram2)
{
    CameraY = y1; BackgroundVram = vram1; draw_background();
    CameraY = y2; BackgroundVram = vram2; draw_background();
}
typedef struct { u16 data, bank, vram; } Drawing;
static Drawing keep_drawing(void) { return (Drawing){ LayoutData, W16(0x9A), BackgroundVram }; }
static void restore_drawing(Drawing d) { LayoutData = d.data; W16(0x9A) = d.bank; BackgroundVram = d.vram; }

/* 12 rows of 32 words upside down to VRAM, and behind them the same rows as they are */
static void draw_mirrored(u16 source, u16 bank, u16 vram)
{
    unpack(source, bank, 0xF800);
    reg16(0x2116, vram);
    for (int i = 0x2FE; i >= 0; i -= 2) reg16(0x2118, W16(0x1FB00 + (i ^ 0x3E)) ^ 0x8000);
    reg16(0x2116, vram + 0x180);
    copy_to_vram(0xFB00, 0x7F, 0x300);
}
static void hook_98E8(void)
{
    Drawing d = keep_drawing();
    draw_two_backgrounds(0x100, 0x7800, 0x100, 0x7000);
    draw_mirrored(0xFAC9, 0xC2, 0x7000);
    draw_mirrored(0xFC11, 0xC6, 0x7400);
    restore_drawing(d);
}
static void hook_99AB(void) { Drawing d = keep_drawing(); draw_two_backgrounds(0x100, 0x7000, 0, 0x7800); restore_drawing(d); }
static void hook_99F3(void) { Drawing d = keep_drawing(); draw_two_backgrounds(0x100, 0x6C00, 0, 0x6400); restore_drawing(d); }
NATIVE(0xBB98E8, hook_98E8, RTS, 0) { hook_98E8(); }
NATIVE(0xBB99AB, hook_99AB, RTS, 0) { hook_99AB(); }
NATIVE(0xBB99F3, hook_99F3, RTS, 0) { hook_99F3(); }
NATIVE(0xBB98E2, unpack_background_1, RTS, 0) { unpack_layout(1, 0xF800, 0x7F); }
NATIVE(0xBB99A5, unpack_background_1b, RTS, 0) { unpack_layout(1, 0xF800, 0x7F); }
NATIVE(0xBB99ED, unpack_background_4, RTS, 0) { unpack_layout(4, 0xF800, 0x7F); }

/* $BBABE2: stages with water that has a surface: where it is. Table $BBAC4A: pairs of stage and row, sorted; $BBAC76: a height for each entrance.
 * A negative height is of the other sort (water that moves, probably). */
void set_water_level(void)
{
    W16(0x0D4E) = CameraY + 0x20;
    u16 i = 0;
    u8 before = LevelNumber - 1;
    while (before >= rom8(0xBBAC4A + i)) i += 2;
    if (rom8(0xBBAC4A + i) != (u8)(before + 1)) {           /* no water here */
        W16(0x0D54) = 0xF000;
        W16(0x0D4A) = 0;
        return;
    }
    u16 height = rom16(0xBBAC76 + (u16)((rom8(0xBBAC4B + i) + Entrance) * 2));
    if (height & 0x8000) {
        W16(0x0D54) = -height;
        W16(0x0D4A) = W16(0x0D50) = 0xFF40;
        W16(0x0D52) = 0x012B;
        W16(0x0D56) = GameFlags;
    } else {
        W16(0x0D52) = height;
        W16(0x0D4A) = 0x8000;
    }
}
NATIVE(0xBBABE2, set_water_level, RTS, 0) { set_water_level(); }

/* ---- the shape of the level ----------------------------------------------------------------------------------- */

/* $BBB2D5: a * b, 32 bits, to $32; with the 8-bit multiplier in four steps */
void multiply16(u16 a, u16 b)
{
    W16(0x5E) = b; W16(0x60) = a;
    for (int i = 0; i < 4; i++) {
        reg8(0x4202, i & 1 ? b >> 8 : b);
        reg8(0x4203, i & 2 ? a >> 8 : a);
    }
    u32 product = (u32)a * b;
    Tmp32 = product; Tmp34 = product >> 16;
    W8(0x36) = 0;
}
NATIVE(0xBBB2D5, multiply16, RTS, Y) { multiply16(cpu.a, cpu.x); }
NATIVE(0xBBB2D1, multiply16_far, RTL, Y) { multiply16(cpu.a, cpu.x); }

/* $BBB104. All levels that share a look lie in one large map of blocks of 32 x 32 pixels. Header at $B50000 + LayoutHeader: its width and height in pixels; then
 * a record of 10 bytes for each layout: left, right, top, bottom in pixels and the kind of scrolling. The rectangle is copied out; for the kinds 0-3 and 8 the
 * map is stored column by column, for 4-7 row by row. */
void unpack_layout(u16 layout, u16 target, u16 target_bank)
{
    u32 header = 0xB50000 + LayoutHeader, record = 0xB50000 + (u16)(LayoutHeader + 4 + layout * 10);
    W16(0xD9) = target; W16(0xDB) = target_bank << 8;
    W16(0x46) = rom16(header) >> 5;
    W16(0x48) = rom16(header + 2) >> 5;
    u16 left = rom16(record) >> 5, top = rom16(record + 4) >> 5;
    u16 width = (u16)(rom16(record + 2) - rom16(record)) >> 5, height = (u16)(rom16(record + 6) - rom16(record + 4)) >> 5;
    W16(0x52) = left; W16(0x54) = top; W16(0x4E) = width; W16(0x50) = height;
    ScrollKind = rom16(record + 8);
    ASSUME(ScrollKind < 9);                                 /* nine routines in the table at $BBB265 */
    W16(0x4A) = rom16(0xBBB241 + ScrollKind * 4);           /* the size of the copy in memory, in blocks */
    W16(0x4C) = rom16(0xBBB243 + ScrollKind * 4);

    bool by_rows = ScrollKind >= 4 && ScrollKind <= 7;
    if (by_rows) multiply16(top, W16(0x46)); else multiply16(left, W16(0x48));
    u32 offset = ((u32)Tmp34 << 16 | Tmp32) + (by_rows ? left : top);
    offset *= 2;
    Tmp32 = offset; Tmp34 = offset >> 16;
    u16 line = (by_rows ? width : height) * 2, lines = by_rows ? height : width;
    u16 source_step = W16(by_rows ? 0x46 : 0x48) * 2, target_step = W16(by_rows ? 0x4A : 0x4C) * 2;
    ASSUME(line != 0 && lines != 0);
    W16(0x42) = line; W16(0x3E) = source_step; W16(0x40) = target_step;

    u32 source = ((u32)LayoutDataBank << 16 | LayoutData) + offset;
    ASSUME(LayoutDataBank == 0x7F || LayoutDataBank >= 0xC0);
    ASSUME(source + lines * source_step < (LayoutDataBank < 0xC0 ? 0x800000 : 0x1000000));
    u16 to = target;
    for (int n = lines; n > 0; n--) {
        for (u16 i = 0; i != line; i += 2) W16((target_bank & 1) << 16 | (u16)(to + i)) = mem16(source + i);
        source += source_step;
        to += target_step;
    }
    W16(0x44) = 0;
    W16(0x38) = source; W16(0x3A) = source >> 16; W16(0x3C) = to;
}
NATIVE(0xBBB104, unpack_layout, RTS, 0) { ASSUME(cpu.y == 0x7F); ASSUME(LayoutHeader >= 0x8000); unpack_layout(cpu.a, cpu.x, cpu.y); }
static void unpack_stage_layout(void) { unpack_layout(STAGE_W(ST_LAYOUT), 0, 0x7F); }
NATIVE(0xBBB0FB, unpack_stage_layout, RTS, 0) { ASSUME(LayoutHeader >= 0x8000); unpack_stage_layout(); }

/* $BBB1E3: the blocks (32 bytes each, probably) go behind the shape in $7F */
static void unpack_blocks(void)
{
    u16 source = BlockData, bank = BlockDataBank, to = W16(0x3C);
    W16(0x38) = source; W16(0x3A) = bank;
    BlockDataBank = 0x80;
    BlockData = to;
    if (LayoutFlags & 0x20) unpack(source, bank, to);
    else {
        ASSUME(to <= 0x9600 && to % 2 == 0);
        for (u16 i = 0; to != 0x9600; i += 2, to += 2) W16(0x10000 + to) = mem16(((u32)bank << 16 | source) + i);
    }
}
NATIVE(0xBBB1E3, unpack_blocks, RTS, 0) { ASSUME(BlockDataBank >= 0xC0); unpack_blocks(); }

/* ---- small steps of loading ----------------------------------------------------------------------------------- */

/* $BB91FB: 25 addresses, the first one of a block before the first object */
static void reset_object_list(void) { for (int i = 0; i < 25; i++) OBJECT_LIST(i) = 0x0D84 + i * OBJECT_SIZE; }
NATIVE(0xBB91FB, reset_object_list, RTS, 0) { reset_object_list(); }
NATIVE(0xBB91F7, reset_object_list_far, RTL, 0) { reset_object_list(); }

/* $BB938B: the barrel half way: a level that is entered from the start goes on where it was broken */
static void go_to_checkpoint(void)
{
    u16 checkpoint = W16(0x08AC);
    if (LevelNumber == 0x9A ? checkpoint != 0x9B : checkpoint != LevelNumber) return;       /* $9A is only the way in to $9B */
    if (Entrance != 0) return;
    LevelNumber = checkpoint;
    Entrance = W16(0x08AA);
    AnimalType = W16(0x08AE);
    Animal = 0;
    W16(0x0902) = W16(0x08B2);
}
NATIVE(0xBB938B, go_to_checkpoint, RTS, 0) { go_to_checkpoint(); }

/* $BB93C0: $19CA = $3F - the smallest of the numbers in $7E8F28 (not more than $200) */
static void find_smallest(void)
{
    u16 smallest = 0x200;
    ASSUME(W16(0x0ABA) % 2 == 0);
    for (u16 i = W16(0x0ABA); ; ) {
        if (W16(0x8F28 + i) < smallest) smallest = W16(0x8F28 + i);
        i -= 2;
        if (i == 0) break;
    }
    W16(0x19CA) = 0x3F - smallest;
}
NATIVE(0xBB93C0, find_smallest, RTS, 0) { find_smallest(); }

/* $BB93E7 */
static void start_stage_music(void)
{
    if (LevelNumber == 0xB9 && (W16(0x08FC) & 3)) { play_song(0x16); return; }
    if (StageKind == 1 && BonusNumber == 0) return;         /* a bonus room without a number keeps the music */
    u8 special = rom8(0xBB94C4 + LevelNumber);              /* a song by the number of the stage, 0 = none */
    if (special) { play_song_part(special, StageKind == 1 ? 3 : 0); return; }
    u8 song = STAGE_W(ST_SONG);
    switch (StageKind) {
    case 1: if (BonusNumber & 0xFF) change_song_part(3); return;    /* the level's song goes on, its part for bonus rooms */
    case 3: play_song_part(LevelNumber == 0x61 || LevelNumber == 0x6B ? 0x1F : 0x15, 0); return;
    case 2: return;
    default:
        if ((W16(0x08C6) & 0x8000) && song == SongNumber) return;  /* it is still playing */
        play_song_part(song, 0);
    }
}
NATIVE(0xBB93E7, start_stage_music, RTS, 0) { ASSUME(LevelNumber < 196); start_stage_music(); cpu.xf = 0; }

/* $BB948D, $BB9493 */
static void run_hook(u16 routine) { if (routine) { cpu.db = 0xBB; W16(0x26) = routine; call_bank(routine); } }

/* ---- the Kongs come in ------------------------------------------------------------------------------------------ */

/* scripts of area player */
static void set_kong_animation(u16 animation) { cpu.a = animation; original(0xB9D0B8, RTL); }

/* $BBAEB0 */
static void go_to_start(void) { OBJ_X(CurObject) = STAGE_W(ST_START_X); OBJ_Y(CurObject) = STAGE_W(ST_START_Y); }
NATIVE(0xBBAEB0, go_to_start, RTS, 0) { ASSUME(is_object(CurObject)); go_to_start(); }

/* $BBAEBD: Diddy's palette is number 1, Dixie's 4; on an animal that is still to be made, its own (table $BBAF02) */
static void choose_kong_palette(void)
{
    u16 o = CurObject, palette = OBJ_TYPE(o) == 0xE4 ? 1 : 4;
    if (o == ActiveKong && AnimalType != 0) {
        Tmp32 = AnimalType;
        ASSUME(AnimalType >= 0x190 && AnimalType <= 0x1A0);    /* the table has five entries */
        if (Animal == 0) palette = rom16(0xBBAF02 + (u16)(AnimalType - 0x190) / 2);
    }
    OBJ_ATTR(o) = (OBJ_ATTR(o) & ~0x0E00) | (use_palette_number(palette).slot << 8 & 0x0E00);
}
NATIVE(0xBBAEBD, choose_kong_palette, RTS, 0) { ASSUME(is_object(CurObject)); choose_kong_palette(); }

/* $BBAE92: stages that begin at the right side */
static void face_left_if_asked(void)
{
    if (!(W16(0x0550) & 2)) return;
    OBJ_ATTR(ActiveKong) |= 0x4000;
    OBJ_ATTR(OtherKong) |= 0x4000;
}
NATIVE(0xBBAE92, face_left_if_asked, RTS, 0) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); face_left_if_asked(); }

/* $BBADFD: where the second Kong stands */
static void place_other_kong(void)
{
    u16 other = OtherKong;
    cpu.x = other;
    if (GameFlags & 0x4000) {                               /* the two are together */
        OBJ_X(other) -= 0x20;
        OBJ_STATE(other) = 0x22;
        cpu.a = 0x1F; cpu.x = 3; cpu.y = 0;
        original(0xB8D8D1, RTL);
    } else original(0xB8B83F, RTL);
}
/* $BBADDC */
static void set_up_kongs(void)
{
    face_left_if_asked();
    OBJ_COLLIDES(OtherKong) = 0;
    OBJ_LAYER(OtherKong) = 0xD8;
    OBJ_COLLIDES(ActiveKong) = 0x1E;
    OBJ_LAYER(ActiveKong) = 0xE4;
    if (AnimalType == 0) { place_other_kong(); return; }
    if (Animal != 0) {                                 /* the animal is made again */
        u16 script = rom16(0xFF0D64 + ((AnimalType - 0x190) >> 1 & 0xE));
        if (!spawn(script)) { report_fault(0x10); return; }
        Animal = CurObject = NewObject;
        OBJ_STATE(NewObject) = 1;
        cpu.x = NewObject;
        cpu.a = 0x4F; original(0xB9D04B, RTL);
        original(0xB893DB, RTL);
        place_other_kong();
        return;
    }
    original(0xB8808E, RTL);                                /* the Kong has become the animal */
    cpu.a = AnimalType;
    original(AnimalType == 0x1A0 ? 0xB8B6DC : 0xB8B9B8, RTL);
    cpu.x = OtherKong;
    original(0xB8B83F, RTL);
    if (GameFlags & 0x4000) {
        original(0xB39118, RTL);
        OBJ_STATE(NewObject) = 5;
    }
}
NATIVE(0xBBADDC, set_up_kongs, RTS, 0) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); set_up_kongs(); }

/* $BBAD98: five stages (three of a boss, probably, and two at the end) begin with a scene */
static void start_stage_scene(void)
{
    switch (LevelNumber) {
    case 0x09: start_scene(5); break;
    case 0x0D: start_scene(6); break;
    case 0x21: start_scene(7); break;
    case 0x63: start_scene(8); break;
    case 0x6B: start_scene(0xA); break;
    }
}
NATIVE(0xBBAD98, start_stage_scene, RTS, 0) { start_stage_scene(); }

static void make_kong(u16 state, u16 script_index, u32 numbers)
{
    W16(0x66) = state;
    spawn(spawn_script(script_index));
    CurObject = NewObject;
    go_to_start();
    set_kong_animation(4);
    choose_kong_palette();
    W16(state + 8) = rom16(numbers);                        /* two words from beside the script */
    W16(state + 10) = rom16(numbers + 2);
}
/* $BBAD34 */
static void bring_in_kongs(void)
{
    use_palette(0x6682);                                    /* never given back, see change_palette() */
    make_kong(KONG1_STATE, 0x0E, 0xFF0040);
    make_kong(KONG2_STATE, 0x10, 0xFF012A);
    set_up_kongs();
    start_stage_scene();
}
NATIVE(0xBBAD34, bring_in_kongs, RTS, 0) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); bring_in_kongs(); }
NATIVE(0xBBAD06, bring_in_kongs_scene_1, RTS, 0) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); bring_in_kongs(); if (!(W16(0x08FC) & 3)) start_scene(1); }
NATIVE(0xBBAD19, bring_in_kongs_scene_2, RTS, 0) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); bring_in_kongs(); start_scene(GameFlags2 & 4 ? 9 : 2); }

/* $BBACE2, $BBACEE, $BBACFA: run before the shape is unpacked */
static void set_scroll_limits(u16 n) { W16(0x88) = n; W16(0x0BA4) = 0xFFFC; }
NATIVE(0xBBACE2, set_scroll_limits_6, RTS, 0) { set_scroll_limits(6); }
NATIVE(0xBBACEE, set_scroll_limits_5, RTS, 0) { set_scroll_limits(5); }
NATIVE(0xBBACFA, set_scroll_limits_5b, RTS, 0) { set_scroll_limits(5); }

/* ---- $BB9210: all of it ------------------------------------------------------------------------------------------- */
void load_stage(void)
{
    count_completion();
    original(0x808E6A, RTL);                                /* clears a level's memory */
    GameFlags &= ~0x0144;
    GameFlags2 &= ~0x0012;
    set_active_kong(ActiveKongIndex);
    W16(0x2F) ^= FrameCounter;                              /* the middle of the random number */
    go_to_checkpoint();
    W16(0x0D4E) = W16(0x0D54) = 0x8000;
    W16(0x0973) = W16(0x096F) = 0x78;
    W16(0x08C0) = Lives;
    for (int i = 0; i < 0x400; i += 2) W16(0x7A12 + i) = 0;
    if (GameFlags & 0x80) { GameFlags &= ~0x80; bring_back_marks(); }   /* back from a bonus room */
    GameFlags &= ~0xA002;
    W16(0x17C8) = 0;
    set_up_registers();
    clear_variables();
    reset_object_list();
    clear_vram();
    read_stage(Entrance << 8 | LevelNumber, STAGE);
    if ((W16(0x060B) & 1) && StageKind == 0) GameFlags |= 0x4000;       /* an option: always both Kongs */
    set_up_camera(STAGE_W(ST_CAMERA));
    make_inverted_palettes();
    video_setups[STAGE_W(ST_VIDEO)]();
    if (StageKind == 1 && (BonusNumber & 0xFF) == 2) load_tiles(0x16);
    call_bank(STAGE_W(ST_BEFORE));
    sort_placements();
    if (!(StageFlags & 4)) {
        if (LayoutFlags & 0x400) {
            unpack(LayoutData, LayoutDataBank, 0x1000);
            LayoutData = 0x1000;
            LayoutDataBank = 0x7F;
        }
        run_hook(HookBefore);
        unpack_stage_layout();
        unpack_blocks();
        LayoutData = 0;
        LayoutDataBank = 0x7F;
        run_hook(HookAfter);
    } else ScrollKind = 0;
    call_bank(STAGE_W(ST_AFTER));
    set_up_layers();
    find_smallest();
    place_bananas();
    if (StageKind == 1 && (BonusNumber & 0xFF) == 2) W16(0x1D734) = 0x9998;     /* changes one block of the level */
    if (LevelNumber == 0x2D) W16(0x17B2) = 0xC60B;
    if (LevelNumber == 0x0D) W16(0x17B2) = 0xC3F4;
    run_screen_effect(STAGE_W(ST_EFFECT));
    W16(0x0B00) = 0x2C;                                     /* sprite tile data that an upload may take (area scene) */
    TileQueueEnd = 0;
    start_stage_music();
}
NATIVE(0xBB9210, load_stage, RTL, 0) { ASSUME(LevelNumber < 196); load_stage(); cpu.xf = 0; }
