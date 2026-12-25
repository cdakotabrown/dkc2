/* The level's map on the screen, $B5A950-$B5BD04: when the camera has moved on by a tile, the new column or row of tiles is made from the map (in the
 * frame's logic: fetch_...) and sent to VRAM (in vblank: send_...). docs/level.md
 *
 * Both go through STRIP: 9 blocks = 36 tiles, of which the 32 or 33 that are seen are copied into a buffer that is laid out like the tile map
 * in VRAM, where a tile's place is its place in the level modulo 64 x 32. */
#include "game.h"
#include "level.h"

enum {
    STRIP = 0x195A, STRIP_BLOCKS = 9,
    LAYER_ROW = 0x17DA, LAYER_COLUMN = 0x185A, BACK_COLUMN = 0x189A, BACK_ROW = 0x18DA,    /* what is sent */
    SECOND_LAYER = 0xC0,                        /* distance to a second set of layer buffers; that layer was given up ($B5B9C4) */
    ACROSS = 32,                                /* bytes of a block; blocks are 32 pixels wide and high */
    FLIP_X = 0x4000, FLIP_Y = 0x8000,
    VMAIN = 0x2115, VMADDL = 0x2116, DMAP0 = 0x4300, A1T0L = 0x4302, A1B0 = 0x4304, DAS0L = 0x4305, A2A0L = 0x4308, MDMAEN = 0x420B,
    BACK_VRAM = 0x7800,
    BACK_BANK = 0xF5, BACK_MAP = 0x26A7, BACK_MAP_SIZE = 0x500, BACK_BLOCKS = 0x2087,      /* the one map that is a back layer: 40 x 16 blocks, by columns */
    PICTURE_HEIGHT = 0xE0,
};
#define SecondLayer W16(0x17C8)                 /* 0 or SECOND_LAYER; always 0 */

/* ---- making strips --------------------------------------------------------------------------------------- */

typedef enum { COLUMN, ROW } Direction;

/* Nine blocks of the map from address `cell` on, `next` bytes from one to the next; from each the column or row of tiles `line` (0-3).
 * Scratch as the original leaves it: $32 the cell behind the last one, $36 what it would add for a mirrored block. */
static void fetch_strip(Direction direction, u8 bank, u16 blocks, u16 cell, u16 next, u16 line, bool wrap)
{
    const u16 line_step = direction == COLUMN ? 2 : 8, tile_step = direction == COLUMN ? 8 : 2;
    const u16 across_flip = direction == COLUMN ? FLIP_X : FLIP_Y, along_flip = direction == COLUMN ? FLIP_Y : FLIP_X;
    ASSUME(bank == 0x7F || bank >= 0xC0);       /* $7F or the ROM. Layout 16 has bank 0 and no map: its levels never come here. In banks 0 and $7E the strip could be read while it is made */
    ASSUME(blocks <= 0xFFE0);                   /* the first block lies in the bank as a whole; the original's sums would carry over */
    for (int i = 0; i < STRIP_BLOCKS; i++) {
        u16 block = mem16(bank << 16 | cell);
        u16 at = blocks + (block << 5) + line_step * (block & across_flip ? 3 - line : line);
        at += block >> 11 & 1;                  /* the original's carry: words that are no blocks, from outside the map (levels 13, 18), give tiles from odd addresses */
        for (int t = 0; t < 4; t++) {
            u16 tile = mem16((bank << 16 | at) + tile_step * (block & along_flip ? 3 - t : t));
            W16(STRIP + 8 * i + 2 * t) = tile ^ (block & (FLIP_X | FLIP_Y));        /* the same bits in a tile */
        }
        cell += next;
        if (wrap && cell >= BACK_MAP + BACK_MAP_SIZE) cell -= BACK_MAP_SIZE;
    }
    W16(0x32) = cell;
    W16(0x36) = blocks + line_step * (3 - line);
}

/* `count` tiles, the first one at `pixel` of the level, to their places in a ring of `ring` tiles. $34: where the copying ended.
 * ($B5AA5F is this for the back layer's column; the others have it in line.) */
static void copy_strip(u16 to, u16 pixel, int count, int ring)
{
    int place = pixel / 8;
    u16 from = place % 4 * 2;
    W16(0x34) = from + 2 * count;
    for (int i = 0; i < count; i++) W16(to + 2 * ((place + i) % ring)) = W16(STRIP + from + 2 * i);
}

/* How the maps lie in memory. MapFormat & 15: 0 and 8 = levels that go sideways: column after column of 16 blocks. All others row after row:
 * 4 = 32, 5 = 16, 6 = 96, the rest = 80 blocks to a row (levels that go up, and large ones). */
typedef struct { u16 right, down; } MapSteps;   /* bytes to the next block */
static const MapSteps BY_COLUMNS = {ACROSS, 2}, ROWS_OF_16 = {2, 0x20}, ROWS_OF_32 = {2, 0x40}, ROWS_OF_80 = {2, 0xA0}, ROWS_OF_96 = {2, 0xC0};

static u16 map_cell(MapSteps steps, u16 x, u16 y)
{
    if (steps.right != 2) y &= 0x1FF;           /* 16 blocks high */
    u32 at = MapAddress + (u16)(x / 32 * steps.right) + (u16)(y / 32 * steps.down);
    ASSUME(at < 0x10000 && y / 32 * steps.down < 0x10000);      /* maps lie in one bank, from its start */
    return at;
}

/* the original goes on in the bank it leaves behind: it must be one that has the main memory in its lower half */
static void leave_map_bank(void)
{
    ASSUME((MapBankAfter & 0x7F) < 0x40);
    cpu.db = MapBankAfter;
}

static void fetch_column(MapSteps steps)
{
    if ((CameraX & 0xFFF8) == ShownColumn) return;
    u16 x = CameraX, y = CameraY - 0x100;       /* going right: the column that comes in at the right edge */
    if (CameraStepX & 0x8000) x -= 0x100;
    fetch_strip(COLUMN, MapBank, BlockTiles, map_cell(steps, x, y), steps.down, x / 8 % 4, false);
    ASSUME(SecondLayer == 0 || SecondLayer == SECOND_LAYER);
    copy_strip(LAYER_COLUMN + SecondLayer, CameraY & 0xFF, 32, 32);
    leave_map_bank();
}

static void fetch_row(MapSteps steps)
{
    if ((CameraY & 0x00F8) == ShownRow) return;
    u16 x = CameraX - 0x100, y = CameraY - 0x20;        /* going down: the row under the picture's lower edge */
    if (CameraStepY & 0x8000) y = CameraY - 0x100;
    fetch_strip(ROW, MapBank, BlockTiles, map_cell(steps, x, y), steps.right, y / 8 % 4, false);
    copy_strip(SecondLayer ? LAYER_ROW + SECOND_LAYER : LAYER_ROW, CameraX & 0x1FF, 33, 64);
    leave_map_bank();
}

static MapSteps map_format(void)
{
    switch (MapFormat & 15) {
    case 0: case 8: return BY_COLUMNS;
    case 4: return ROWS_OF_32;
    case 5: return ROWS_OF_16;
    case 6: return ROWS_OF_96;
    default: return ROWS_OF_80;
    }
}

/* The level's frame programs ($80D411) call the one that fits their maps: column, then row */
static void update_layer_as(MapSteps steps)
{
    SecondLayer = 0;
    fetch_column(steps);
    fetch_row(steps);
}
NATIVE(0xB5AC9C, fetch_column_sideways, RTL, 0) { fetch_column(BY_COLUMNS); }
NATIVE(0xB5AEA7, fetch_row_sideways, RTL, 0)    { fetch_row(BY_COLUMNS); }
NATIVE(0xB5B9B0, update_layer_sideways, RTL, 0) { update_layer_as(BY_COLUMNS); }
NATIVE(0xB5B0FC, fetch_column_16, RTL, 0)       { fetch_column(ROWS_OF_16); }
NATIVE(0xB5B20D, fetch_row_16, RTL, 0)          { fetch_row(ROWS_OF_16); }
NATIVE(0xB5B317, update_layer_16, RTL, 0)       { update_layer_as(ROWS_OF_16); }
NATIVE(0xB5B322, fetch_column_80, RTL, 0)       { fetch_column(ROWS_OF_80); }
NATIVE(0xB5B43A, fetch_row_80, RTL, 0)          { fetch_row(ROWS_OF_80); }
NATIVE(0xB5B54A, update_layer_80, RTL, 0)       { update_layer_as(ROWS_OF_80); }
NATIVE(0xB5B555, fetch_column_96, RTL, 0)       { fetch_column(ROWS_OF_96); }
NATIVE(0xB5B66D, fetch_row_96, RTL, 0)          { fetch_row(ROWS_OF_96); }
NATIVE(0xB5B77D, update_layer_96, RTL, 0)       { update_layer_as(ROWS_OF_96); }
NATIVE(0xB5B788, fetch_column_32, RTL, 0)       { fetch_column(ROWS_OF_32); }
NATIVE(0xB5B89A, fetch_row_32, RTL, 0)          { fetch_row(ROWS_OF_32); }
NATIVE(0xB5B9A5, update_layer_32, RTL, 0)       { update_layer_as(ROWS_OF_32); }

/* ---- the back layer: its x is its own, y is the camera's --------------------------------------------------- */

static bool back_layer_moved(void) { return (BackX & 0xFFF8) != ShownBackColumn; }
static bool back_layer_went_right(void) { return (BackX & 0xFFF8) >= ShownBackColumn; }

/* $B5A950 */
void fetch_back_column(void)
{
    if (!back_layer_moved()) return;
    u16 x = BackMapX;
    if (back_layer_went_right()) {
        x += 0x100;
        if (x >= BACK_MAP_SIZE) x -= BACK_MAP_SIZE;
    }
    ASSUME(BackMapX < BACK_MAP_SIZE);           /* kept so by $80E52B */
    u16 y = (CameraY - 0x100) & 0x1FF;
    fetch_strip(COLUMN, BACK_BANK, BACK_BLOCKS, BACK_MAP + (x & 0x0FE0) + y / 32 * 2, 2, x / 8 % 4, false);
    copy_strip(BACK_COLUMN, CameraY & 0xFF, 32, 32);
    cpu.db = 0;
}
NATIVE(0xB5A950, fetch_back_column, RTL, 0) { fetch_back_column(); }

/* $B5AAE6 */
void fetch_back_row(void)
{
    if ((CameraY & 0x00F8) == ShownRow) return;
    u16 y = CameraStepY & 0x8000 ? CameraY - 0x100 : CameraY - 0x20;
    ASSUME(BackMapX < BACK_MAP_SIZE);
    fetch_strip(ROW, BACK_BANK, BACK_BLOCKS, BACK_MAP + (BackMapX & 0x0FE0) + (y & 0x1FF) / 32 * 2, ACROSS, y / 8 % 4, true);
    copy_strip(BACK_ROW, BackX & 0x1FF, 33, 64);
    cpu.db = 0;
}
NATIVE(0xB5AAE6, fetch_back_row, RTL, 0) { fetch_back_row(); }

/* $B5B9BB */
static void update_back_layer(void)
{
    fetch_back_column();
    fetch_back_row();
}
NATIVE(0xB5B9BB, update_back_layer, RTL, 0) { update_back_layer(); }

/* ---- sending: in vblank ----------------------------------------------------------------------------------- */

/* 32 tiles to VRAM */
static void send_strip(u16 vram, u16 from)
{
    reg16(VMADDL, vram);
    reg16(A1T0L, from);
    reg16(A2A0L, from);
    reg16(DAS0L, 0x40);
    reg16(DMAP0, 0x1801);
    reg8(A1B0, 0);
    reg8(MDMAEN, 1);
}

/* the column at pixel x: two tile maps of 32 x 32 lie side by side */
static void send_column(u16 vram, u16 from, u16 x)
{
    reg8(VMAIN, 0x81);                          /* downwards */
    u16 column = x / 8 % 64;
    send_strip(vram + column % 32 + (column >= 32 ? 0x400 : 0), from);
    reg8(VMAIN, 0x80);
}

/* the row at pixel y, in both tile maps */
static void send_row(u16 vram, u16 from, u16 y)
{
    vram += y / 8 % 32 * 32;
    W16(0x32) = vram;
    send_strip(vram, from);
    send_strip(vram + 0x400, from + 0x40);
}

/* $B5ADD8 */
void send_layer_column(void)
{
    if ((CameraX & 0xFFF8) == ShownColumn) return;
    ShownColumn = CameraX & 0xFFF8;
    send_column(LayerVram, LAYER_COLUMN, CameraStepX & 0x8000 ? CameraX : CameraX + 0x100);
}
NATIVE(0xB5ADD8, send_layer_column, RTL, 0) { send_layer_column(); }

/* $B5B00B */
void send_layer_row(void)
{
    if ((CameraY & 0x00F8) == ShownRow) return;
    ShownRow = CameraY & 0x00F8;
    send_row(LayerVram, LAYER_ROW, CameraStepY & 0x8000 ? CameraY : CameraY + PICTURE_HEIGHT);
}
NATIVE(0xB5B00B, send_layer_row, RTL, 0) { send_layer_row(); }

/* $B5AA88 */
void send_back_column(void)
{
    if (!back_layer_moved()) return;
    u16 x = back_layer_went_right() ? BackX + 0x100 : BackX;
    ShownBackColumn = BackX & 0xFFF8;
    send_column(BACK_VRAM, BACK_COLUMN, x);
}
NATIVE(0xB5AA88, send_back_column, RTL, 0) { send_back_column(); }

/* $B5AC25: comes before send_layer_row, which notes the row for both */
void send_back_row(void)
{
    if ((CameraY & 0x00F8) == ShownRow) return;
    send_row(BACK_VRAM, BACK_ROW, CameraStepY & 0x8000 ? CameraY : CameraY + PICTURE_HEIGHT);
}
NATIVE(0xB5AC25, send_back_row, RTL, 0) { send_back_row(); }

/* ---- a second layer with a map of its own -----------------------------------------------------------------
 * Given up: nothing calls these three, and SecondLayer is always 0. The second map would lie $4B00 bytes behind the first one, its strips
 * SECOND_LAYER bytes behind the first layer's (where the back layer's are now), and its tiles in the back layer's tile map. */
enum { SECOND_MAP = 0x4B00 };

/* $B5B9C4: what a frame program would call in place of update_layer_sideways() */
static void update_two_layers(void)
{
    SecondLayer = SECOND_LAYER;
    MapAddress += SECOND_MAP;
    fetch_column(BY_COLUMNS);
    fetch_row(BY_COLUMNS);
    MapAddress -= SECOND_MAP;
    SecondLayer = 0;
    fetch_column(BY_COLUMNS);
    fetch_row(BY_COLUMNS);
}
NATIVE(0xB5B9C4, update_two_layers, RTL, 0) { update_two_layers(); }

/* $B5AE41: in vblank, before send_layer_column(), which notes the column for both */
static void send_second_column(void)
{
    if ((CameraX & 0xFFF8) == ShownColumn) return;
    send_column(BACK_VRAM, LAYER_COLUMN + SECOND_LAYER, CameraStepX & 0x8000 ? CameraX : CameraX + 0x100);
}
NATIVE(0xB5AE41, send_second_column, RTL, 0) { send_second_column(); }

/* $B5B085: the same for a row. It compares all of CameraY with ShownRow, which is only the low byte: below y = $100 it would send in every frame. */
static void send_second_row(void)
{
    if ((CameraY & 0xFFF8) == ShownRow) return;
    send_row(BACK_VRAM, LAYER_ROW + SECOND_LAYER, CameraStepY & 0x8000 ? CameraY : CameraY + PICTURE_HEIGHT);
}
NATIVE(0xB5B085, send_second_row, RTL, 0) { send_second_row(); }

/* ---- the start of a level --------------------------------------------------------------------------------- */

static void move_back_layer(void) { original(0x80E522, RTL); }          /* the back layer follows the camera (area scene) */
static void set_up_camera_zones(void) { original(0xB5E0E2, RTL); }      /* area map */
static void place_camera(void) { original(0xB5E50D, RTL); }             /* area map */

/* $B5BA99 */
static void fetch_new_columns(void)
{
    if (LevelFlags & 1) {
        move_back_layer();
        fetch_back_column();
    }
    fetch_column(map_format());
}
NATIVE(0xB5BA99, fetch_new_columns, RTS, 0) { fetch_new_columns(); }

/* $B5BADE */
static void send_new_columns(void)
{
    if (LevelFlags & 1) send_back_column();
    send_layer_column();
}
NATIVE(0xB5BADE, send_new_columns, RTS, 0) { send_new_columns(); }

/* $B5B9F1: puts the camera to its place and fills the screen: as if it came from 256 pixels further left, 4 pixels at a time, with a dark screen */
static void draw_first_screen(void)
{
    set_up_camera_zones();
    W16(0x10) = 0xFFFF;
    W16(0x12) = 0xFFFF;
    place_camera();
    for (int i = 0; i < 8; i += 2) W16(0x0AD6 + i) = W16(0x0ADE + i);       /* camera before = camera now: x, y with fractions */
    CameraY = W16(0x0AE3);
    CameraYLessOne = CameraY - 1;
    if (!(LevelFlags & 4)) {
        CameraX = W16(0x0ADF) - 0x100;
        for (int i = 0; i < 8; i += 2) W16(0x0ACE + i) = 0;
        ShownRow = CameraY & 0x00F8;
        ShownColumn = (CameraX + 8) & 0x00F8;     /* not a place the camera is at: the first column is sent in any case */
        CameraStepY = 0;
        CameraStepX = 4;
        for (int i = 0; i < 0x40; i++) {
            fetch_new_columns();
            send_new_columns();
            CameraStepX = 4;
            CameraX += 4;
        }
        CameraStepY = 0;
        CameraStepX = 0;
        fetch_new_columns();
    }
    ShownRow = CameraY & 0x00F8;
    for (int i = 0; i < 8; i += 2) W16(0x0ACE + i) = 0;
}
NATIVE(0xB5B9F1, draw_first_screen, RTS, 0) { draw_first_screen(); }
NATIVE(0xB5B9ED, draw_first_screen_far, RTL, 0) { draw_first_screen(); }

/* $B5BCA8: a layout = a map with its blocks, what is solid in them, and tiles. Several levels share one. */
void set_layout(u16 number)
{
    enum { MAPS = 0xB5BAEF, BLOCKS = 0xB5BB2E, VRAM_ADDRESSES = 0xB5BB6D, TERRAIN = 0xB5BB97, BLOCK_COUNTS = 0xB5BBD6, TERRAIN_ROUTINES = 0xB5BC00,
           TILE_SETS = 0xB5BC2A, MAP_FLAGS = 0xB5BC54, MAP_PARTS = 0xB5BC7E, LAYOUTS = 21 };
    ASSUME(number < LAYOUTS);
    W16(0x32) = number;
    MapAddress = rom16(MAPS + 3 * number);
    MapBank = rom8(MAPS + 3 * number + 2);
    W8(0x9B) = rom8(BLOCKS + 3 * number + 2);   /* until the blocks are unpacked: their bank. Then $80, see MapBankAfter */
    BlockTerrain = rom16(TERRAIN + 3 * number);
    W16(0x9E) = 0x8000 | rom8(TERRAIN + 3 * number + 2);
    BlockTiles = rom16(BLOCKS + 3 * number);
    LayerVram = rom16(VRAM_ADDRESSES + 2 * number);
    BlockCount = rom16(BLOCK_COUNTS + 2 * number);
    TerrainRoutine = rom16(TERRAIN_ROUTINES + 2 * number);
    if (!TileSet) TileSet = rom16(TILE_SETS + 2 * number);
    MapParts = rom16(MAP_PARTS + 2 * number);
    MapFlags = rom16(MAP_FLAGS + 2 * number);
}
NATIVE(0xB5BCA8, set_layout, RTL, 0) { set_layout(cpu.a); }
