/* How high the ground is at a place of the level, $B5C2DB-$B5CDBD. docs/map.md
 * The map's word at the place gives a block of 32 x 32 pixels, BlockTerrain gives a shape for its left and one for its right half, and the shape gives the
 * height for each of its 16 columns of pixels. Only the upper edge of the ground is ever told: ceilings and walls do not exist here. */
#include "game.h"
#include "object.h"
#include "kernel.h"
#include "level.h"
#include "map.h"

#define WaterSpeed     W16(0x0D4A)      /* names as in area scene */
#define WaterY         W16(0x0D4E)
#define FloorY         W16(0x0D54)
#define ColdTime       W16(0x0915)
#define BossOnWay      W16(0x0654)      /* level 13: object, 0 = none yet (probably) */
#define MoveTest       W16(0x00E5)      /* low byte: 0 while a Kong's move is tested sideways ($B8D607), 1 up and down; GROUND_DEEP = it met the rising floor */
#define FloorTop       W16(0x003A)      /* scratch: heights */
#define OwnHeight      W16(0x003C)
#define ShapeLimit     W16(0x0036)

enum {
    PARROT = 0x198,                                      /* AnimalType; the swordfish is $1A0 */
    ROW = 32,                                               /* pixels: a block is 32 x 32 */
    FULL = 0x1F,                                            /* solid up to the block's upper edge: the block above decides */
    EMPTY = 0xFFFF,
    BASE = 0x6200,                                          /* height of the map's upper edge: $6300 - y of the level */
    SHAPES = 0xB5CA58, SHAPE_COUNT = 0x50,
    STEEPNESS = 0xB5C9B5,                                   /* a word for each shape */
    TWO_THIRDS = 0xB5CDBE,                                  /* 32 bytes: (2 * i + 4) / 3 */
};

static bool less(u16 a, u16 b) { return (u16)(a - b) & 0x8000; }            /* cmp, bmi */
/* who asks: one of the objects, or the block $0D84 before them, which the map screens use as one */
static bool is_asker(u16 object) { return object == OBJECTS_FIRST - OBJECT_SIZE || is_object(object); }
static u16 height_of(u16 y)    { return (u16)(0x6300 - y); }

/* ---- the shapes, $B5CAF8-$B5CDBD ----------------------------------------------------------------------------------------------------
 * x = column 0-15 of the half block. The result is the height in the block, 0-31; a negative one means: nothing here, look one block further down. */
static u16 shape_height(u16 shape, u16 x)
{
    static const s8 two_in_three[] = { 28, 24, 20, 16, 12, 8, 4, 0, -4, -8 };              /* shapes $23 down to $1A */
    u16 below_top = (PointY - 1) & 31;                      /* of the asked place, pixels from the block's upper edge */
    u16 above_bottom = below_top ^ 31;

    if (shape >= 0x01 && shape <= 0x08) return 0x1F - 4 * (shape - 0x01);                   /* flat: 31, 27, 23 ... 3 */
    if (shape >= 0x09 && shape <= 0x10) return x / 4 + 4 * (shape - 0x09);                  /* 1 in 4, over 8 half blocks */
    if (shape >= 0x11 && shape <= 0x19) return x / 2 + 4 * (shape - 0x12);                  /* 1 in 2 */
    if (shape >= 0x1A && shape <= 0x23) return rom8(TWO_THIRDS + x) + two_in_three[0x23 - shape];    /* 2 in 3 */
    if (shape >= 0x24 && shape <= 0x2E) return x + 4 * (shape - 0x27);                      /* 1 in 1 */
    if (shape >= 0x2F && shape <= 0x35) return 2 * x + 8 * (shape - 0x32);                  /* 2 in 1 */
    if (shape >= 0x36 && shape <= 0x3A) return 4 * x + 16 * (shape - 0x39);                 /* 4 in 1 */

    switch (shape) {
    case 0x3B: { u16 h = 4 * x - 16; return less(h, 15) ? h : 15; }                         /* steep up to a flat top */
    case 0x3C: { u16 h = 4 * x - 16; return less(h, 15) ? 15 : h; }                         /* flat, then steep */
    case 0x49: { u16 h = 2 * x; return less(h, 15) ? h : 15; }
    case 0x4A: { u16 h = 2 * x; return less(h, 15) ? 15 : h; }
    case 0x3D: return FULL;
    case 0x3E: return 0x0F;
    /* a rope or a post at the edge, 4 pixels wide, beside or above something */
    case 0x3F: if (x < 4) GroundKind |= GROUND_ROPE | GROUND_ROPE_END; return 0x13;
    case 0x46: if (x < 4) { GroundKind |= GROUND_ROPE; return FULL; } return 0x13;
    case 0x41: if (x < 4) { GroundKind |= GROUND_ROPE; return FULL; } return EMPTY;
    case 0x42: if (x < 4) { GroundKind |= GROUND_ROPE; return FULL; } GroundKind |= GROUND_ROPE_ACROSS; return 0x0F;
    case 0x43: if (x < 4 && below_top < 24) { GroundKind |= GROUND_ROPE; return FULL; } return EMPTY;
    case 0x44: if (x < 4 && below_top < 16) { GroundKind |= GROUND_ROPE; return FULL; } return EMPTY;
    case 0x45: if (x < 4 && below_top < 8)  { GroundKind |= GROUND_ROPE; return FULL; } return EMPTY;
    case 0x40: GroundKind |= GROUND_ROPE_ACROSS; return 0x0F;
    case 0x47: GroundKind |= GROUND_STICKY; return FULL;
    case 0x48: GroundKind |= GROUND_STICKY; return 0x0F;
    /* solid above, open below: the only ones with a lower edge */
    case 0x4B: ShapeLimit = x;        return above_bottom >= ShapeLimit ? FULL : EMPTY;
    case 0x4C: ShapeLimit = x + 16;   return above_bottom >= ShapeLimit ? FULL : EMPTY;
    case 0x4E: ShapeLimit = 4 * x;    return above_bottom >= ShapeLimit ? FULL : EMPTY;
    case 0x4D: return below_top < 15 ? FULL : EMPTY;
    case 0x4F: return x < 8 ? FULL : EMPTY;
    }
    return EMPTY;                                           /* shape 0 has a routine for it, but is not asked */
}

/* $B5C94D: height in one block of the map; `place` = bytes from the map's start. Sets GroundKind if the block has a shape.
 * Bug of the original: it means to leave out empty places (word 0), but a tyx between the lda and the beq makes it test `place`: the map's very first block is never
 * solid, and block 0 is looked up like any other. The tables have no shape for block 0, so nobody notices. */
static u16 block_height(u16 place)
{
    /* the map lies at $7F0000 or $7F1000, or in ROM from bank $E3 on ($BB94A7, $BB92F5, $B5BAEF), the terrain in ROM ($B5BB97) */
    ASSUME((MapBank == 0x7F && !(MapAddress & 0xEFFF) && MapAddress + place < 0xFFFF /* else it reads on in the first bytes of memory, its own scratch */) || MapBank >= 0xE3);
    ASSUME(W8(0x009E) >= 0xC0);
    GroundX = PointBlockX;
    u16 word = GroundWord = mem16(((u32)MapBank << 16 | MapAddress) + place);
    if (place == 0) return EMPTY;
    if (word & 0x4000) GroundX = PointBlockX ^ 31;
    if ((word & 0x3FFF) >= BlockCount) return EMPTY;
    u32 terrain = ((u32)W8(0x009E) << 16 | BlockTerrain) + (u16)((word & 0x3FFF) * 4) + (GroundX & 16 ? 2 : 0);
    u16 kind = mem16(terrain);
    if (kind & 0x8000) GroundX ^= 15;
    GroundKind = word & 0x4000 ? kind ^ 0x8000 : kind;
    u16 shape = kind & 0xFF;
    if (shape == 0) return EMPTY;
    ASSUME(shape < SHAPE_COUNT);                            /* the table of routines ends there */
    GroundShape = rom16(SHAPES + 2 * shape);
    u16 h = shape_height(shape, GroundX & 15);
    return less(h, FULL) ? h : FULL;
}

/* flat ground at the upper edge, or 12 or 16 pixels lower, that one can jump through from below */
static u16 with_platform(u16 kind) { u16 k = kind & 0x7FFF; return k == 0x4004 || k == 0x4005 || k == 0x4001 ? kind | GROUND_PLATFORM : kind; }

/* the end of all readers: the shape's number in GroundKind gives way to its steepness. GroundKindFirst keeps the number.
 * h = height in the block. Oddity of the original: only 6 bits of the number are used, so shapes $49 and $4A, for which the table has steepness 5, get the 1 of
 * shapes 9 and $0A. */
static void finish_kind(u16 h)
{
    u16 kind = GroundKind = with_platform(GroundKind);
    PointX = kind;
    GroundKind &= ~0x3F;
    u16 steep = rom16(STEEPNESS + 2 * (kind & 0x3F)) & 0x801F;
    if (!(steep & 0x8000)) GroundKind |= steep;
    else if (h != 0x0F) GroundKind |= steep & GROUND_STEEPNESS;             /* half of the shape is flat */
    GroundKindFirst = with_platform(GroundKindFirst);
}

/* object, y: what the original leaves in X and Y: X as it was, Y the height in the block, or the last place looked at */
typedef struct { u16 height, y, object; bool c; } Ground;            /* c: the carry flag it leaves; only $BEFAAF hands it on */
static Ground found(u16 height, u16 base, u16 y) { return (Ground){ height + base, y, AskingObject, height + base > 0xFFFF }; }

/* The maps that lie row by row: $B5C510 (16 blocks in a row), $B5C414 (32), $B5C60B (80), $B5C70C (96) */
static Ground ground_in_rows(u16 place, u16 row_bytes)
{
    u16 h = block_height(place);
    GroundKindFirst = GroundKind;
    if (h & 0x8000) {                                       /* nothing: up to two blocks further down */
        for (int more = 2; h & 0x8000; more--) {
            if (more == 0) { GroundKind = 0; return (Ground){ NO_GROUND, place, AskingObject, 1 }; }
            place += row_bytes;
            GroundRow -= ROW;
            h = block_height(place);
        }
    } else if (h == FULL) {                                 /* solid to the edge: the ground may go on in the block above */
        PointX = GroundKind;
        u16 above = block_height(place - row_bytes);
        if (!(above & 0x8000)) {
            u16 height = (above | ROW) + GroundRow;
            finish_kind(above);
            return found(height, BASE, above);
        }
        GroundKind = PointX;
    }
    finish_kind(h);
    return found(h | GroundRow, BASE, h);
}
static u16 start_in_rows(void)                              /* the offset in pixels of the row, from the map's start */
{
    PointBlockX = PointX & 31;
    GroundKind = 0;
    GroundRow = (u16)-(PointY - 0x100) & 0xFFE0;
    PointX = (PointX & 0xFFE0) >> 4;                        /* bytes from the row's start */
    return GroundRow ^ 0xFFE0;
}
static Ground ground_16_wide(void) { u16 row = start_in_rows(); return ground_in_rows(row + PointX, 0x20); }
static Ground ground_32_wide(void) { u16 row = start_in_rows(); return ground_in_rows(2 * row + PointX, 0x40); }
/* these two add with the carry of the first sum: above the map's first row the original reads one byte further on */
static Ground ground_80_wide(void)
{
    u16 row = ShapeLimit = start_in_rows();
    u32 sum = (u16)(4 * row) + row;
    return ground_in_rows((u16)sum + PointX + (sum >> 16), 0xA0);
}
static Ground ground_96_wide(void)
{
    u16 two = ShapeLimit = 2 * start_in_rows();
    u32 sum = (u16)(2 * two) + two;
    return ground_in_rows((u16)sum + PointX + (sum >> 16), 0xC0);
}

/* $B5C82C: the maps that lie column by column, 16 blocks each. Places above and below the map count as its first and last row. */
static Ground ground_in_columns(void)
{
    PointBlockX = PointX & 31;
    GroundKind = 0;
    u16 y = PointY - 0x100;
    if (y & 0x8000) y = 0;
    if (y > 0x1FF) y = 0x1FF;
    GroundRow = (u16)-y & 0x1E0;
    PointX &= 0xFFE0;
    u16 place = ((GroundRow ^ 0x1E0) >> 4) + PointX;
    u16 h = block_height(place), height;
    bool no_shape_carry = place != 0 && ((GroundWord & 0x3FFF) >= BlockCount || (GroundKind & 0xFF) != 0);
    GroundKindFirst = GroundKind;
    if (h & 0x8000) {
        for (int more = 2; h & 0x8000; more--) {
            if (more) place += 2;
            if (more == 0 || !(place & 0x1E)) {             /* the column is at its end */
                bool c = more < 2 || no_shape_carry;
                GroundKind = 0;
                return (Ground){ NO_GROUND, place, AskingObject, c };
            }
            GroundRow -= ROW;
            h = block_height(place);
        }
        height = h | GroundRow;
    } else if (h == FULL) {
        if (!(place & 0x1E)) height = 0x1FF;
        else {
            PointX = GroundKind;
            u16 above = block_height(place - 2);
            if (above & 0x8000) { GroundKind = PointX; height = h | GroundRow; }
            else { h = above; height = (above | ROW) + GroundRow; }
        }
    } else height = h | GroundRow;
    finish_kind(h);
    if (height == 0x1FF) height = 0x800;                    /* solid up to the map's upper edge: much higher, so that nobody walks over it */
    return found(height, 0x6000, h);
}

/* $B5C80D: layouts 5 and 19: a Kong falls through ground of the kind GROUND_DEEP, all others stand on it */
static Ground ground_in_columns_deep(void)
{
    if (CurObject > KONG2) return ground_in_columns();
    Ground g = ground_in_columns();
    PointX = g.height;
    if (GroundKind & GROUND_DEEP) { GroundKind = 0; g.height = NO_GROUND; }
    return g;
}

/* $B5C2DB: layout 20: a floor of 80 pixels that rises, before a map 16 blocks wide. FloorY + $C0 is its upper edge.
 * GROUND_DEEP is set in all three words when a Kong is in it; MoveTest hands that on from the test sideways to the one downwards. */
static Ground ground_with_floor(u16 object, u16 y)
{
    u16 floor = FloorTop = 0x6240 - FloorY, own = OwnHeight = height_of(PointY);
    if (WaterSpeed != 0 && !(WaterSpeed & 0x8000) && OBJ_TYPE(CurObject) < 0xE9 && AnimalType != PARROT) {
        object = CurObject;                                 /* the floor moves and a Kong asks: only the floor counts */
        if (OBJ_YSPEED(object) & 0x8000) OBJ_YSPEED(object) = 0;
        GroundKind = GroundKindFirst = 0;
    } else {
        Ground g = ground_16_wide();
        u16 map = GroundX = g.height;
        object = AskingObject; y = g.y;
        if (!(map & 0x8000)) {
            if (own < map && GroundKindFirst == 1) {        /* inside something solid */
                if (!(MoveTest & ~GROUND_DEEP)) return (Ground){ map, y, object, 1 };
                if (own < floor || own - floor < 4) {
                    GroundKind |= GROUND_DEEP;
                    GroundKindFirst |= GROUND_DEEP;
                    MoveTest |= GROUND_DEEP;
                    return (Ground){ floor, y, object, 0 };
                }
            }
            GroundKind |= MoveTest & GROUND_DEEP;
            GroundKindFirst |= MoveTest & GROUND_DEEP;
            if (map >= floor && map >= own) return (Ground){ map, y, object, 1 };
            if (map >= floor) return (Ground){ less(own - floor, 80) ? floor : map, y, object, (u16)(own - floor) >= 80 };
        }
    }
    GroundKind |= MoveTest & GROUND_DEEP;
    GroundKindFirst |= MoveTest & GROUND_DEEP;
    return (Ground){ less(own - floor, 80) ? floor : NO_GROUND, y, object, (u16)(own - floor) >= 80 };
}

/* $B5C384: layout 13, the last fight: a flat floor, and to its left the edge from which one falls */
static Ground ground_last_fight(u16 object, u16 y)
{
    ASSUME(is_asker(object));
    GroundKind = GroundKindFirst = 0;
    return (Ground){ less(OBJ_X(object), 0x2A0) ? 0x613F : 0x6300, y, object, OBJ_X(object) >= 0x2A0 };
}

/* $B5C397: layout 16, the cabins: flat */
static Ground ground_cabin(u16 object, u16 y)
{
    GroundKind = GroundKindFirst = 0;
    return (Ground){ 0x6140, y, object, cpu.c /* as it was: x >= $100 */ };
}

/* $B5C39F: layout 14, the ice caves: while the water is frozen, its surface is ground, too */
static Ground ground_with_ice(u16 object, u16 y)
{
    if (ColdTime == 0) return ground_80_wide();
    Ground g = { 0, y, object };
    u16 ice = height_of(WaterY);
    if (!less(WaterY, PointY)) {
        FloorTop = ice;
        g = ground_80_wide();
        if (!(g.height & 0x8000) && !less(g.height, FloorTop)) { g.c = g.height >= FloorTop; return g; }
    }
    g.height = height_of(WaterY);
    g.c = 0;
    GroundKind = GroundKindFirst = 0;
    return g;
}

/* $B5C3F4: level 13 ($BB9352): above y = $0B50 there is no ground until the object at $0654 has got down there */
static Ground ground_boss_way(u16 object, u16 y)
{
    ASSUME(is_asker(object) && (BossOnWay == 0 || is_asker(BossOnWay)));
    if (less(OBJ_Y(object), 0x0B50) && (BossOnWay == 0 || !less(OBJ_Y(BossOnWay), 0x0B50))) {
        GroundKind = GroundKindFirst = 0;
        return (Ground){ NO_GROUND, y, object, OBJ_Y(BossOnWay ? BossOnWay : object) >= 0x0B50 };
    }
    return ground_32_wide();
}

/* ---- asking ---------------------------------------------------------------------------------------------------------------------- */
enum { G16 = 0xC510, G32 = 0xC414, G80 = 0xC60B, G96 = 0xC70C, GCOLUMNS = 0xC82C, GDEEP = 0xC80D, GFLOOR = 0xC2DB, GLAST = 0xC384, GCABIN = 0xC397, GICE = 0xC39F,
       GBOSS = 0xC3F4 };

static Ground ground(u16 routine, u16 object, u16 y)
{
    switch (routine) {
    case G16:      return ground_16_wide();
    case G32:      return ground_32_wide();
    case G80:      return ground_80_wide();
    case G96:      return ground_96_wide();
    case GCOLUMNS: return ground_in_columns();
    case GDEEP:    return ground_in_columns_deep();
    case GFLOOR:   return ground_with_floor(object, y);
    case GLAST:    return ground_last_fight(object, y);
    case GCABIN:   return ground_cabin(object, y);
    case GICE:     return ground_with_ice(object, y);
    case GBOSS:    return ground_boss_way(object, y);
    }
    ASSUME(!"TerrainRoutine is one of the table $B5BC00 or $C3F4 ($BB9352)");
    return (Ground){ NO_GROUND, y, object, 0 };
}

/* $B5C3E1, $B5C3E3, $B5C3E7, $B5C3D5: height of the ground at a place, from that place downwards (three blocks at most), or a little above it if the place is in
 * solid ground. $6300 - y; NO_GROUND = none. x, y in the level. GroundKind tells what it is. */
u16 ground_below(u16 x, u16 y, u16 object)
{
    PointY = y;
    PointX = x - 0x100;
    AskingObject = object;
    cpu.db = 0xB5;
    return ground(TerrainRoutine, object, 0).height;
}
u16 ground_height(u16 object) { return ground_below(OBJ_X(object), OBJ_Y(object), object); }

static void ask(u16 x, u16 y)
{
    PointY = y;
    PointX = x - 0x100;
    AskingObject = cpu.x;
    cpu.db = 0xB5;
    cpu.c = x >= 0x100;
    Ground g = ground(TerrainRoutine, cpu.x, cpu.y);
    cpu.c = g.c;
    cpu.a = g.height; cpu.x = g.object; cpu.y = g.y;
}
NATIVE(0xB5C3D5, ground_at_x, RTL, A | X | Y | C) { ASSUME(is_asker(cpu.x)); ask(cpu.a, OBJ_Y(cpu.x)); }
NATIVE(0xB5C3E1, ground_here, RTL, A | X | Y | C) { ASSUME(is_asker(cpu.x)); ask(OBJ_X(cpu.x), OBJ_Y(cpu.x)); }
NATIVE(0xB5C3E3, ground_at_y, RTL, A | X | Y | C) { ASSUME(is_asker(cpu.x)); ask(OBJ_X(cpu.x), cpu.a); }
NATIVE(0xB5C3E7, ground_at, RTL, A | X | Y | C) { ask(cpu.a, PointY); }
/* the same from the inside: entered through TerrainRoutine */
static void inside(u16 routine) { Ground g = ground(routine, cpu.x, cpu.y); cpu.c = g.c; cpu.a = g.height; cpu.x = g.object; cpu.y = g.y; }
NATIVE(0xB5C510, ground_16_wide, RTL, A | X | Y | C) { inside(G16); }
NATIVE(0xB5C414, ground_32_wide, RTL, A | X | Y | C) { inside(G32); }
NATIVE(0xB5C60B, ground_80_wide, RTL, A | X | Y | C) { inside(G80); }
NATIVE(0xB5C70C, ground_96_wide, RTL, A | X | Y | C) { inside(G96); }
NATIVE(0xB5C82C, ground_in_columns, RTL, A | X | Y | C) { inside(GCOLUMNS); }
NATIVE(0xB5C80D, ground_in_columns_deep, RTL, A | X | Y | C) { inside(GDEEP); }
NATIVE(0xB5C2DB, ground_with_floor, RTL, A | X | Y | C) { inside(GFLOOR); }
NATIVE(0xB5C384, ground_last_fight, RTL, A | X | Y | C) { inside(GLAST); }
NATIVE(0xB5C397, ground_cabin, RTL, A | X | Y | C) { inside(GCABIN); }
NATIVE(0xB5C39F, ground_with_ice, RTL, A | X | Y | C) { inside(GICE); }
NATIVE(0xB5C3F4, ground_boss_way, RTL, A | X | Y | C) { inside(GBOSS); }
