/* The water of the ship's hold and of the castle: under a line all is seen through water, and the surface is a floor in perspective: its near edge moves faster than the level when
 * the camera goes up and down, its far edge slower. Everything is HDMA tables. docs/scene.md, "The water's surface" has a drawing. */
#include "scene.h"

/* The numbers in the tables are fixed point; the original lets the carry of each addition go into the next one. That is what makes up for the odd bits, and is kept. */
static u16 add(u16 a, u16 b, unsigned *carry) { u32 sum = a + b + *carry; *carry = sum >> 16; return sum; }

/* unsigned division and multiplication of the console; a is written as a word, b as a byte */
static u16 divide(u16 a, u8 b)    { reg16(WRDIV, a); reg8(WRDIVB, b); return regr8(RDDIV) | regr8(RDDIV + 1) << 8; }
static u16 remainder_of(u16 a, u8 b) { divide(a, b); return regr8(RDMPY) | regr8(RDMPY + 1) << 8; }
static u8 multiply_high(u8 a, u8 b)  { reg8(WRMPYA, a); reg8(WRMPYB, b); return regr8(RDMPY + 1); }

/* a table entry: count of lines and one word */
static void line_entry(u16 at, u16 lines, u16 value) { W8(at) = lines; W16(at + 1) = value; }

/* ---- the lines of the picture where the water begins ---- */

/* x of the water's texture (layer 3) line by line, for lines from the near edge on; the value moves with the camera at 5/4 and drifts */
static u16 water_x(u16 time, u16 *step, unsigned *carry)
{
    u16 x = ((u16)(time + CameraX) >> 2) + CameraX;
    u16 twice = ~x * 2;
    Tmp34 = x;
    W16(0x36) = x >> 2;
    *carry = twice >= x >> 2;                               /* of the subtraction */
    *step = Tmp32 = twice - (x >> 2);                       /* -9/4 x: a line further away is slower */
    return x << 8;
}
/* adds 1 pixel, or 2, to some of the lines: small waves that wander */
static void small_waves(u16 table, int at, const u8 *height, int count)
{
    for (; at >= 0; at -= 0x10)
        for (int i = 0; i < count; i++) W16(table + at + 2 * i) += height[i];
}

/* seen from below or from the side: 40 lines */
static void water_lines_from_below(void)
{
    static const u8 low[4] = {1, 1, 1, 1};
    u16 step; unsigned carry;
    u16 value = water_x(FrameCounter, &step, &carry);
    for (int line = 0; line < 40; line++) {
        if (line && line % 8 == 0) carry = 0;
        W16(HDMA_LINES + 2 * line) = value;
        value = add(value, step, &carry);
    }
    small_waves(HDMA_LINES + 1, (FrameCounter >> 1 & 0x0E) + 0x70, low, 4);
}

/* Four counts that together are `lines`, as even as can be */
static void in_four(u16 lines, u16 count[4])
{
    u16 half = lines >> 1, other = half + (lines & 1);
    count[0] = half >> 1;
    count[1] = count[0] + (half & 1);
    count[2] = other >> 1;
    count[3] = count[2] + (other & 1);
}

/* $80ECE5. Tables: HDMA_LAYERS which layers are on, line by line; HDMA_COLORS where the colours change; HDMA_BG3_Y and HDMA_BG3_X the water's texture (pointers to HDMA_LINES). */
static void set_water_lines(void)
{
    enum { EYE = 0x78, EACH = 0x80 };                       /* the line on which one looks along the surface; a value for each line */
    s16 line = WaterY - CameraY;                            /* the water line in the picture */
    s16 from_eye = line - EYE;
    s16 near_edge = asr(from_eye, 2) + from_eye + EYE;
    s16 far_edge = asr(from_eye, 2) + EYE;
    Tmp32 = line; Tmp34 = near_edge; W16(0x36) = far_edge;

    if (far_edge == EYE) {                                  /* the line is 0 to 3 below: the surface is a stroke */
        line_entry(HDMA_LAYERS, near_edge, 0x0413);
        line_entry(HDMA_LAYERS + 3, 4, 0x0004);
        W8(HDMA_LAYERS + 6) = 0;
        W8(HDMA_BG3_Y) = near_edge;                         /* here only the low bytes: the high ones are 0 from the other cases */
        W8(HDMA_BG3_Y + 1) = 0x60;
        W8(HDMA_BG3_Y + 3) = 4;
        W8(HDMA_BG3_Y + 4) = 0x5C - near_edge;
        W8(HDMA_BG3_Y + 6) = 1;
        W8(HDMA_BG3_Y + 7) = 0x80;
        W8(HDMA_BG3_Y + 9) = 0;
        line_entry(HDMA_BG3_X, near_edge | EACH, HDMA_LINES);
        line_entry(HDMA_BG3_X + 3, 4, HDMA_LINES + 1);
        W8(HDMA_BG3_X + 6) = 0x81;
        W8(HDMA_BG3_X + 7) = 0x80;
        W8(HDMA_BG3_X + 9) = 0;
        W16(HDMA_LINES + 1) = (u16)(((u16)(FrameCounter + CameraX) >> 2) + CameraX) << 8;      /* written again below */
        water_lines_from_below();
        return;
    }

    if (far_edge < EYE) {                                   /* one looks at the surface from below */
        if (line < 0) Tmp32 = Tmp34 = W16(0x36) = line = near_edge = far_edge = 0;
        if ((s8)near_edge <= 0) {                           /* the near edge is over the picture */
            W8(HDMA_COLORS) = 0;
            W8(HDMA_LAYERS) = line;
            W16(HDMA_LAYERS + 1) = 0x0404;
            W16(HDMA_LAYERS + 3) = 0;
            line_entry(HDMA_BG3_Y, line + 4, 0x20 - near_edge);
            line_entry(HDMA_BG3_Y + 3, 1, 0x0080);
            W16(HDMA_BG3_Y + 6) = 0;
            line_entry(HDMA_BG3_X, line + 0x84, HDMA_LINES + 9 - 2 * near_edge);
            line_entry(HDMA_BG3_X + 3, 0x81, 0x0080);
            W16(HDMA_BG3_X + 6) = 0;
        } else {
            W8(HDMA_COLORS) = near_edge | EACH;
            W8(HDMA_LAYERS) = near_edge;
            W8(HDMA_LAYERS + 1) = 0x13;
            W8(HDMA_LAYERS + 2) = line - near_edge;
            W16(HDMA_LAYERS + 3) = 0x0404;
            W16(HDMA_LAYERS + 5) = 0;
            line_entry(HDMA_BG3_Y, near_edge, 0x0060);
            line_entry(HDMA_BG3_Y + 3, 4, 0x5C - near_edge);
            line_entry(HDMA_BG3_Y + 6, line - near_edge, 0x20 - near_edge);
            line_entry(HDMA_BG3_Y + 9, 1, 0x0080);
            W16(HDMA_BG3_Y + 12) = 0;
            line_entry(HDMA_BG3_X, near_edge | EACH, HDMA_LINES);
            line_entry(HDMA_BG3_X + 3, 0x84, HDMA_LINES + 1);
            line_entry(HDMA_BG3_X + 6, (line - near_edge) | EACH, HDMA_LINES + 0x11);
            line_entry(HDMA_BG3_X + 9, 0x81, 0x0080);
            W16(HDMA_BG3_X + 12) = 0;
        }
        water_lines_from_below();
        return;
    }

    /* from above */
    if (far_edge >= 0xE0) Tmp32 = Tmp34 = W16(0x36) = line = near_edge = far_edge = 0x180;      /* outside the picture */
    W8(HDMA_COLORS) = 0xF8;
    u16 half = (u16)(line - 0x76) >> 1;
    if (half >= 0x80) half = 0x7F;
    W8(HDMA_LAYERS + 0) = 0x76; W8(HDMA_LAYERS + 1) = 0x17;
    W8(HDMA_LAYERS + 2) = half; W8(HDMA_LAYERS + 3) = 0x17;
    W8(HDMA_LAYERS + 4) = half; W8(HDMA_LAYERS + 5) = 0x15;
    W8(HDMA_LAYERS + 6) = 1;    W8(HDMA_LAYERS + 7) = 0x04;
    W8(HDMA_LAYERS + 8) = 0;

    /* the surface in four parts, each shows a stretch of the texture that is one quarter nearer */
    u16 count[4];
    in_four(near_edge - far_edge, count);
    line_entry(HDMA_BG3_Y, 0x70, 0x0060);
    line_entry(HDMA_BG3_Y + 3, far_edge - 0x70, 0);
    line_entry(HDMA_BG3_Y + 6, count[0], ~far_edge);
    line_entry(HDMA_BG3_Y + 9, count[1], -((u16)(3 * far_edge + near_edge) >> 2));
    line_entry(HDMA_BG3_Y + 12, count[2], 0x20 - ((u16)(near_edge + far_edge) >> 1));
    line_entry(HDMA_BG3_Y + 15, count[3], 0x48 - ((u16)(3 * near_edge + far_edge) >> 2));
    line_entry(HDMA_BG3_Y + 18, 1, 0x5C - near_edge);
    W16(HDMA_BG3_Y + 21) = 0;
    line_entry(HDMA_BG3_X, far_edge - 0xF0, 0x0080);
    line_entry(HDMA_BG3_X + 3, 0xF0, HDMA_LINES);
    W16(0x38) = near_edge - far_edge;
    static const u16 stretch[4] = {HDMA_LINES, HDMA_LINES + 0x40, HDMA_LINES + 0x80, HDMA_LINES + 0xA0};
    for (int i = 0; i < 4; i++) line_entry(HDMA_BG3_X + 6 + 3 * i, count[i] + EACH, stretch[i]);
    line_entry(HDMA_BG3_X + 18, 0x81, HDMA_LINES + 0xC0);
    W16(HDMA_BG3_X + 21) = 0;

    u16 step; unsigned carry;
    u16 value = water_x(water_is_ice() ? 0 : FrameCounter, &step, &carry);
    for (int line_no = 0; line_no < 104; line_no++) {       /* from the near edge to the far one */
        if (line_no && line_no % 8 == 0) carry = 1;
        W16(HDMA_LINES + 0xDB - 2 * line_no) = value;
        value = add(value, step, &carry);
    }
    if (water_is_ice()) return;
    static const u8 far_wave[6] = {1, 1, 2, 2, 1, 1}, near_wave[4] = {1, 1, 1, 1};
    u16 wave = FrameCounter >> 1 & 0x0E;
    small_waves(0x817E, wave + 0x40, far_wave, 6);
    small_waves(0x80FE, wave + 0x70, near_wave, 4);
}
NATIVE(0x80ECE5, set_water_lines, RTS, 0) { ASSUME(cpu.db == 0x7E); set_water_lines(); }

/* ---- the hold behind the water: layer 2 as walls, ceiling and floor ----
 * Layer 2's two maps ($71 and $79) hold the back wall; between them lie planes that are seen in perspective: every line gets its own x and y. */

/* $80EBB2: `lines` entries of x and y; the line of the map shown goes from `from` on in steps of `step`/256. x comes from the table that $80E64E has made ($8012, one byte for each line
 * of the plane). The original keeps the place in S, the stack pointer: it cannot be interrupted here. It is not, because this runs first of all in a frame.
 * Three oddities: the carries; with less than 8 lines the first one always shows line 0; and with none it would not stop for 65536 lines. */
static u16 write_plane(u16 at, u16 from, u16 step, u16 lines, u16 s)
{
    ASSUME(lines != 0 && lines <= 0xE0 && at < 0x300);                 /* the callers stop at the end of the picture */
    u16 place = from << 8 | from >> 8, first = W16(0x3A);
    unsigned carry = lines >= 8;
    for (u16 i = 0; i < lines; i++, at += 4) {
        if (i && i % 8 == 0) carry = lines - i >= 8;        /* it writes blocks of 8, then the rest */
        u16 row = lines < 8 && i == 0 ? 0 : place >> 8;
        W16(0x8554 + at) = row;
        W16(0x8552 + at) = W8(0x8012 + (add(row, first + i, &carry) & 0xFF));
        place = add(place, step, &carry);
    }
    W16(0x36) = s;
    W16(0x38) = 0;
    W16(0x3A) = first + lines;
    return at;
}
NATIVE(0x80EBB2, write_plane, RTS, X) { ASSUME(cpu.db == 0x7E); cpu.x = write_plane(cpu.x, cpu.y, Tmp32, W16(0x38), cpu.s); }

/* one entry of five bytes: lines, x, y */
static u16 plane_entry(u16 at, u16 lines, u16 x, u16 y) { W8(0x8552 + at) = lines; W16(0x8553 + at) = x; W16(0x8555 + at) = y; return at + 5; }
static u16 map_entry(u16 at, u8 lines, u8 map)          { W8(0x8812 + at) = lines; W8(0x8813 + at) = map; return at + 2; }

/* (256 * the rest of 96 lines) / lines: how much of the plane goes by with each line, less 1 (the 1 comes from the counting of W16($3A)) */
static u16 plane_step(s16 rest, u16 lines)
{
    if (rest >= 0) return divide(rest << 8, lines);
    return -divide(-rest << 8, lines);
}

/* $80E64E */
void set_water_surface(void)
{
    enum { WALL = 0x79, PLANES = 0x71, ROOM_WIDTH = 0xB2, ROOM_HEIGHT = 0xD0, PLANE = 0x60 /* lines of a plane in the map */, EACH = 0x80 };
    u16 stack = cpu.s - 3;                                  /* where the original's stack is in $80EBB2 */

    /* 1. The slant of the planes: for each of 96 lines, from the near edge on, how far its x is from the middle; then the same upwards */
    u16 x = remainder_of(CameraX >> 1, ROOM_WIDTH);
    u8 quarter = (u16)((x << 6) + (x << 8 | W8(0x33))) >> 8;               /* 5/4 x; $33 is whatever was there: less than one line's difference */
    Tmp34 = x;
    unsigned carry = quarter >= 0x74;
    u16 step = Tmp32 = ~(quarter - 0x74), value = x << 8;
    for (int line = 0; line < 96; line++) {
        if (line && line % 12 == 0) carry = 1;
        W16(0x80D0 - line) = value;                         /* the high byte counts, the low one is written over by the next */
        value = add(value, step, &carry);
    }
    for (int i = 0; i < 96; i++) W8(0x8071 - i) = W8(0x8072 + i);

    /* 2. The back wall: 1/4 as fast as the level, in a room that repeats */
    W16(0x36) = ((u32)CameraX << 16 | CameraXFraction) >> 2;
    reg16(WRDIV, CameraX >> 2);
    reg8(WRDIVB, ROOM_WIDTH);
    u16 fine = regr8(RDMPY) << 8 | W8(0x37);
    Tmp34 = fine;
    Tmp32 = fine >> 4;
    u16 wall_x = ((u16)((fine >> 4) + (fine >> 6) + fine) >> 8) + 4;       /* * 69/64: from 178 to 192 pixels */
    W16(0x3E) = W16(0x40) = wall_x;
    s16 top = remainder_of((u16)(CameraY + 0x80) >> 1, ROOM_HEIGHT) - 0x75;    /* line of the ceiling's near edge, less one plane (probably) */
    W16(0x74) = top;
    W16(regr8(RDDIV) & 1 ? 0x40 : 0x3E) += 0x30;            /* every other room is shifted */

    /* 3. The table, from top to bottom. done = lines so far */
    u16 at = FrameCounter & 1 ? HDMA_SURFACE_1 - HDMA_SURFACE_0 : 0;
    u16 map = FrameCounter & 1 ? HDMA_TILES_1 - HDMA_TILES_0 : 0;
    u16 done = 0;
    if (top < 0) {
        u16 lines = -top;
        if (lines > 0x20) {                                 /* the room above is seen */
            done = lines - 0x20;
            map = map_entry(map, done, WALL);
            u8 row = 0x3E - multiply_high(lines, 0x8B);
            at = plane_entry(at, done, W16(0x40), row);
            lines = 0x20;
        }
        done += lines;
        u16 edge = W8(0x8012);
        Tmp32 = edge;
        at = plane_entry(at, lines, (edge >> 5) + edge, top + 0xDF);       /* the beam between the rooms */
    }
    W16(0x3A) = done;
    s8 lowest = top >= 0 ? 0x32 + multiply_high(top, 0x76) : 0x31 - multiply_high(-top, 0x76);
    s16 ceiling = lowest;                                   /* where the ceiling meets the back wall */
    u16 above = (u8)(top - 0xE0) & 0x80 ? top - 0xE0 : 0;
    if (ceiling <= 0 || ceiling > 0x80) {                   /* no ceiling to be seen */
        at = plane_entry(at, ceiling + PLANE, W16(0x3E), ~(done + ceiling));
        W8(0x8812 + map) = done + above; W8(0x8813 + map) = PLANES;
        W8(0x8814 + map) = ceiling + PLANE; W8(0x8815 + map) = WALL;
        done += (u8)(ceiling + PLANE);
    } else {
        u16 lines = ceiling - (top < 0 ? 0 : top);
        W8(0x8552 + at) = lines | EACH;
        done += lines & 0x7F;
        step = Tmp32 = plane_step(0x5F - ceiling, ceiling);
        u16 from = top;
        if (top >= 0) {                                     /* the original adds a word: the high byte is $4218, the first pad's buttons. It is below the point. */
            reg8(WRMPYA, top);
            reg8(WRMPYB, step);
            from = top + (regr8(RDMPY + 1) | regr8(RDMPY + 2) << 8) + 1;
        }
        at = write_plane(at + 1, from, step, lines, stack);
        s16 wall_left = 0x4F - ceiling;
        if (wall_left < 0) {                                /* the back wall goes down to the floor's end: no floor */
            u16 count = 0xB0 - ceiling;
            at = plane_entry(at, count, W16(0x3E), ~done);
            W8(0x8812 + map) = done; W8(0x8813 + map) = PLANES;
            W8(0x8814 + map) = count; W8(0x8815 + map) = WALL;
            done += count | W8(0x854E + at) << 8;           /* the original forgets that the next byte is x: too much by a multiple of 256, which only the high byte of a y shows */
            W16(0x7A) = 0x50 - ceiling;
            goto beam_below;
        }
        at = plane_entry(at, PLANE, W16(0x3E), ~done);
        W8(0x8812 + map) = done + above; W8(0x8813 + map) = PLANES;
        W8(0x8814 + map) = PLANE; W8(0x8815 + map) = WALL;
        done += PLANE;
    }
    {
        u16 floor_lines = 0x50 - ceiling, lines = floor_lines;
        W16(0x7A) = floor_lines;
        W16(0x38) = lines;
        W16(0x8552 + at) = floor_lines | EACH;
        at++;
        step = Tmp32 = plane_step(PLANE - floor_lines, floor_lines);
        W16(0x3A) = done;
        bool any = true;
        if (done + lines >= 0xE0) {                         /* not further than the picture */
            any = (s16)(0xE0 - done) >= 0;
            lines = 0xE0 - done;
        }
        if (any) {
            u16 begin = done;
            done += lines;
            at = write_plane(at, PLANE - begin, step, lines, stack);
        }
    }
beam_below:;
    s16 floor_lines = W16(0x7A);
    done += 0x20;
    u16 edge = W8(0x8012);
    Tmp32 = edge;
    plane_entry(at, 0x20, (edge >> 5) + edge, top + 0x0F);
    u16 next_wall = ((floor_lines < 0 ? floor_lines : 0) ^ 0x00FF) + 1 + 0x50;
    plane_entry(at + 5, next_wall, W16(0x40), floor_lines - done + 0x0F);
    u8 floor_or_none = (s8)floor_lines >= 0 ? floor_lines : 0, too_many = (s8)floor_lines < 0 ? floor_lines : 0;
    W8(0x8816 + map) = floor_or_none + 0x20; W8(0x8817 + map) = PLANES;
    W8(0x8818 + map) = 0x50 - too_many;      W8(0x8819 + map) = WALL;
    W8(0x881A + map) = 1;                    W8(0x881B + map) = PLANES;
    W8(0x881C + map) = 0;
    done = (u8)(done + W8(0x8818 + map));
    W16(0xB4) = done;
    W16(0x3C) = map;
    if (done >= 0xE0 || (u16)(top - 0x40) >= 0x1C) return;

    /* the ceiling of the room below */
    at += 10;
    u16 lines = 0x5F + floor_lines;
    W16(0x7A) = lines;
    W16(0x38) = lines;
    W16(0x8552 + at) = lines | EACH;
    at++;
    u16 rest = PLANE - lines;
    step = Tmp32 = divide(rest << 8 | rest >> 8, lines);
    W16(0x3A) = done;
    u16 begin = done;
    if (done + lines >= 0xE0) lines = 0xE0 - done;
    W16(0xB4) = done + lines;
    write_plane(at, PLANE - begin, step, lines, stack);
}
NATIVE(0x80E64E, set_water_surface, RTS, 0) { set_water_surface(); cpu.db = 0x80; }

/* $80E63D: only the lines, for water without a room behind it; $80E646: both */
NATIVE(0x80E63D, set_water_lines_only, RTS, 0) { set_water_lines(); cpu.db = 0x80; }
void set_water(void) { set_water_lines(); set_water_surface(); }
NATIVE(0x80E646, set_water, RTS, 0) { set_water(); cpu.db = 0x80; }
