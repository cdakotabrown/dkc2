/* The wide view's scenery: which tile stands at a place of the level, and the layers whose own map does not simply go on beside the picture. docs/wide.md "Backgrounds".
 * The game sends a column of the level to VRAM when it comes into the picture. Beside the picture VRAM has old columns; the right ones are in the unpacked map in work RAM. */
#include "video_wide_in.h"

enum { MAP_X = 0x100, MAP_Y = 0x100, BACK_WIDTH = 0x500, BACK_BLOCKS = 0x3526A7, BACK_TILES = 0x352087, STEAM_LIST = 0x33D691 };

/* a word of the map or of its blocks: in $7F, or in ROM */
static int far_word(uint8_t bank, uint16_t a)
{
    if (bank == 0x7F) return M8(0x10000 + a) | M8(0x10000 + (uint16_t)(a + 1)) << 8;
    return bank >= 0xC0 ? ROM16((bank & 0x3F) << 16 | a) : -1;
}
/* A block is 4 x 4 tiles; the map's word: its number, 4000 mirrored, 8000 upside down */
static int in_block(int block, int x, int y) { return (block & 0x8000 ? 3 - (y >> 3 & 3) : y >> 3 & 3) * 8 + (block & 0x4000 ? 3 - (x >> 3 & 3) : x >> 3 & 3) * 2; }

int map_tile(int x, int y)                      /* the kinds of maps: c/level_map.c */
{
    int kind = M16(0x0AB4) & 15, cell;
    uint8_t bank = M8(0x9A);
    x -= MAP_X; y -= MAP_Y;
    if (kind == 0 || kind == 8) {               /* columns of 16 blocks */
        y &= 0x1FF;
        if (x < 0 || x >= 0x8000) return -1;
        cell = x / 32 * 32 + y / 32 * 2;
    } else {
        int row = kind == 4 ? 32 : kind == 5 ? 16 : kind == 6 ? 96 : 80;
        if (x < 0 || y < 0 || x >= row * 32 || y >= 0x4000) return -1;
        cell = (x / 32 + y / 32 * row) * 2;
    }
    if (cell > 0xFFFE) return -1;
    int block = far_word(bank, (uint16_t)(M16(0x98) + cell));
    if (block < 0) return -1;
    int tile = far_word(bank, (uint16_t)(M16(0x17B4) + ((block & 0x7FF) << 5) + in_block(block, x, y)));
    return tile < 0 ? -1 : tile ^ (block & 0xC000);
}
int back_tile(int x, int y)                     /* 40 x 16 blocks in ROM, columns too; it repeats */
{
    x = (x % BACK_WIDTH + BACK_WIDTH) % BACK_WIDTH;
    y = (y - MAP_Y) & 0x1FF;
    int block = ROM16(BACK_BLOCKS + x / 32 * 32 + y / 32 * 2);
    return ROM16(BACK_TILES + ((block & 0x7FF) << 5) + in_block(block, x, y)) ^ (block & 0xC000);
}

/* ---- layers that need help ---- */
static int is_hold(void)   { int p = wUploadProgram; return p == HOLD || p == HOLD_LAMP || p == HOLD_HOT; }
static int is_castle(void) { int p = wUploadProgram; return p == CASTLE || p == CASTLE_ACID; }

int layer_help(int layer, unsigned map_base, uint8_t sc)
{
    if ((sc & 3) == 1 && map_base == (M16(0x17B6) & 0x7C00u)) return HELP_LEVEL;
    if ((wStageFlags & 1) && map_base == 0x7800) return HELP_BACK;
    if (layer == 2 && wUploadProgram == STEAM) return HELP_STEAM;
    if (layer == 1 && (sc == 0x71 || sc == 0x79) && (is_hold() || is_castle())) return HELP_ROOM;
    return HELP_NONE;
}

/* Columns of hot air: the layer's map is 256 pixels wide and holds at most four of them; elsewhere it only repeats them. So they come from where the game has them (c/scene_effects.c,
 * place_steam_columns, and c/scene_tiles.c, send_steam_column): the level's list says where one stands (words: x, bit 0 = a tall one), a table has four pictures of each height,
 * 3 x 10 or 3 x 18 tiles, column after column. The next picture is sent every fourth frame, and vblank counts before it sends. */
int steam_tile(int x, int row)
{
    enum { PICTURES = 0x0D3ED, LOW_ROW = 14, LOW = 10, TALL_ROW = 6, TALL = 18 };
    int place = (x + wCameraX) >> 3;
    for (int at = M16(0x0959); ; at += 2) {
        int word = ROM16(STEAM_LIST + at), column = place - (((word & 0xFFFE) - 8) >> 3), tall = word & 1;
        if (word & 0x8000) return -1;
        if (column < 0 || column > 2) continue;
        row = (row & 31) - (tall ? TALL_ROW : LOW_ROW);
        if (row < 0 || row >= (tall ? TALL : LOW)) return -1;
        uint32_t picture = PICTURES + ((wFrameCounter + 1) & 0x0C) + (tall ? 0x10 : 0);
        return ROM16((ROM16(picture) | (uint32_t)ROM8(picture + 2) << 16) + (uint32_t)(column * (tall ? TALL : LOW) + row) * 2);
    }
}

/* The room in perspective behind hold and castle (c/scene_water.c, set_water_surface): the maps end after about 410 to 440 pixels, but the room repeats, and the game itself jumps
 * by a whole room when the camera has gone that far. The back wall is one map ($79), ceiling and floor the other ($71): 178 pixels at the near edge, and for each line towards the
 * wall 0.863 less (the table of scrolls runs from n * 115/256 to 177 - n * 106/256); then the beams between two rooms. */
int room_period(uint8_t sc, int row)
{
    if (sc == 0x79) return is_castle() ? 320 : 96;              /* castle: a window every 128 pixels, or 192 with a gargoyle between */
    if (row >= 192) return 184;
    int n = row < 96 ? row : 191 - row;
    return 178 - n * 221 / 256;
}
