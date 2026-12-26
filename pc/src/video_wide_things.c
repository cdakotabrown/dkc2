/* The wide view's sprites: what is beside the console's picture and not in its sprite table. docs/wide.md "Things".
 *   - things that are alive, but too far beside the picture for the game to draw them
 *   - bananas, from the game's own list of them
 *   - stand-ins: things of the level's list that the game will wake when the camera comes nearer. Their first picture is read from their spawn script; nothing is run
 *   - what the game has let go although one still sees it here stays as it was last seen, until it is out of the view
 * And which sprites of the table are counters, with a place on the screen instead of one in the level. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "video_wide_in.h"
#include "video_pixel.h"

enum { OBJECTS = 0x0DE2, KONGS_END = 0x0E9E, OBJECTS_END = 0x16B2, OBJECT = 0x5E, SLOTS = (OBJECTS_END - OBJECTS) / OBJECT };
enum { TYPE = 0, DEPTH = 2, X = 6, Y = 10, ATTR = 0x12, DRAWN = 0x18, FRAME = 0x1A, MODE = 0x1C, SHIFT_X = 0x50, SHIFT_Y = 0x51, PLACE = 0x56 };       /* c/object.h */
enum { OWN_TILES = 0x2C4, PICTURES = 0x3C8000, PICTURES_END = 4 * 3456, MIRRORED = 0x4000, UPSIDE_DOWN = 0x8000 };
enum { ENTRIES = 512, STATES = 0x7A12 };

typedef struct { uint16_t pic, attr; int x, y, depth; uint32_t shared; const uint16_t *rgb; int plain, where; } Thing;        /* x, y: the console's picture; shared: where the type's tiles are in ROM;
                                                                                                           rgb NULL: the colours that are in the console now; plain: never mirrored */
typedef struct { int16_t x, y; uint8_t part_x, part_y; } Way;     /* how it has moved lately, 1/256 pixel per frame */
typedef struct { uint8_t alive, blocked, ghost, seen, stood, turns; int16_t x, y; Way way; uint16_t pic, attr; uint16_t rgb[16]; } Note;
typedef struct { uint16_t type, place, pic, attr; int16_t x, y; Way way; uint8_t still, seen, stale; uint16_t frame; uint16_t rgb[16];
                 uint8_t on_screen, age; int16_t start_dx, start_dy; } SlotNote;       /* the last line: since when it has a place on the screen, and where it would have stood then (place_fixed) */
enum { CHILDREN = 16 };
static struct {
    int level;
    unsigned long frames;                       /* since the notes began */
    Note entry[ENTRIES];                        /* by its number in the level's list, from 1 */
    SlotNote slot[SLOTS], child[CHILDREN];      /* objects as they were in the frame before; things without an entry that stay in the view after their end */
} notes = {.level = -1};
void things_restart(void) { memset(&notes, 0, sizeof notes); notes.level = -1; }

/* ---- pieces of 8 x 8 ---- */
enum { PIECES = 2048, THINGS = 160 };
/* Where a thing's parts are wanted. The game puts a thing into the sprite table if its place is at most 48 pixels beside the picture and 144 lines above or 160 below it, and of such a
 * thing every sprite whose upper edge is 16 lines above the picture to its last line. Those the view takes from the table (line_sprites), all others are made here:
 *   BESIDE    not in the table because of its x: every part, but not in the console's picture
 *   BEYOND    not in the table because of its y: the same, but only in the lines above and below the console's picture (in its lines the game would not draw it either)
 *   IN_TABLE  in the table: only the sprites the game has left out, which lie above or below the console's picture */
enum { BESIDE, BEYOND, IN_TABLE };
static int beyond_rows(int y) { return y < 0 || y >= VIDEO_H_LINES; }
Piece pieces[PIECES];
int16_t line_piece[ALL_LINES][LINE_PIECES];
int line_pieces[ALL_LINES];
static int piece_count;
static void add_piece(Piece p, int where)
{
    if (piece_count == PIECES || p.x <= view_l - 8 || p.x >= view_r) return;
    int inside = p.x >= 0 && p.x <= 248, first = p.y < view_t ? view_t : p.y, last = p.y + 7 < view_b ? p.y + 7 : view_b - 1, any = 0;
    for (int y = first; y <= last; y++) {
        if (beyond_rows(y) ? 0 : inside || where != BESIDE) continue;
        if (line_pieces[ROW(y)] < LINE_PIECES) line_piece[ROW(y)][line_pieces[ROW(y)]++] = (int16_t)piece_count;
        any = 1;
    }
    if (any) pieces[piece_count++] = p;
}

/* a picture as $B59F40 draws it (c/level_sprites.c), but wherever it is */
static void add_picture(const Thing *t)
{
    uint32_t at = ROM16(PICTURES + t->pic) | (uint32_t)ROM8(PICTURES + 2 + t->pic) << 16;
    int own = t->pic >= OWN_TILES, mirrored = !t->plain && t->attr & MIRRORED, down = !t->plain && t->attr & UPSIDE_DOWN;
    int large = ROM8(at), small = ROM8(at + 1), small_tile = ROM8(at + 2), small2 = ROM8(at + 3), small2_tile = ROM8(at + 4), first_tiles = ROM8(at + 5), second_at = ROM8(at + 6);
    int all = large + small + small2, tile = 0, dx = t->x - (mirrored ? 0x8F : 0x80), dy = t->y - 0x10 + (down ? 1 : 0x10);
    at += own ? 8 : 5;
    uint32_t tiles = at + 2 * (uint32_t)all;
    unsigned base = (R(0x01) & 7u) << 13;
    Piece p = {.flip_x = !!(t->attr & MIRRORED), .flip_y = !!(t->attr & UPSIDE_DOWN), .prio = t->attr >> 12 & 3, .pal = t->attr >> 9 & 7, .live_colors = !t->rgb, .rgb = t->rgb, .live = !own && !t->shared};
    for (int i = 0; i < all; i++, at += 2) {
        int big = i < large;
        if (i == large) { tile = small_tile; if (mirrored) dx += 8; if (down) dy += 8; }
        if (i == large + small) tile = small2_tile;
        int x = (ROM8(at) ^ (mirrored ? 255 : 0)) + dx, y = (ROM8(at + 1) ^ (down ? 255 : 0)) + dy;
        if (t->where == IN_TABLE && y >= -16 && y < VIDEO_H_LINES) { if (big) { tile += 2; if (tile & 0x10) tile += 0x10; } else tile++; continue; }     /* the game has drawn it */
        for (int row = 0; row <= big; row++) for (int column = 0; column <= big; column++) {
            int n = tile + (p.flip_y ? big - row : row) * 16 + (p.flip_x ? big - column : column);
            p.x = (int16_t)(x + column * 8); p.y = (int16_t)(y + row * 8);
            if (p.live) p.tile = (base + ((unsigned)((t->attr & 0x1FF) + n) & 0x1FF) * 16) & 0x7FFF;
            else if (!own) p.tile = t->shared + (uint32_t)n * 32;
            else p.tile = tiles + (uint32_t)(n < first_tiles ? n : first_tiles + n - second_at) * 32;
            add_piece(p, t->where);
        }
        if (big) { tile += 2; if (tile & 0x10) tile += 0x10; } else tile++;
    }
}
static int is_picture(uint16_t pic) { return pic && pic % 4 == 0 && pic < PICTURES_END; }

static Thing thing[THINGS];
static int thing_count;
WideShown wide_shown[THINGS];                   /* for the tests: stand-ins and ghosts of this frame */
int wide_shown_count;
static void note_shown(int kind, int n, uint16_t type, uint16_t pic, uint16_t attr, int x, int y, const uint16_t *rgb)
{
    if (wide_shown_count < THINGS) wide_shown[wide_shown_count++] = (WideShown){kind, n, type, pic, attr, x, y, rgb};
}
static void add_thing(Thing t)
{
    if (!is_picture(t.pic) || thing_count == THINGS || t.x < view_l - 128 || t.x > view_r + 128 || t.y < view_t - 0x90 - 64 || t.y > view_b - VIDEO_H_LINES + 0xA0 + 64) return;
    t.depth += ROM8(PICTURES + 3 + t.pic);
    int i = thing_count++;                      /* large = in front, first */
    for (; i && thing[i - 1].depth < t.depth; i--) thing[i] = thing[i - 1];
    thing[i] = t;
}

/* ---- the sprite table: whose are they? ---- */
/* start_sprites() ($80F35B) fills it in this order: counters, the objects of SpriteList, bananas, late objects; a water level adds bubbles. What the objects give is worked out once more and
 * looked for; what is in front of it are the counters. */
uint8_t oam_fixed[128], oam_owner[128], oam_real[128], fixed_lands[VIDEO_H_LINES];
int16_t oam_dx[128], oam_dy[128];
typedef struct { uint8_t x, y, high; uint16_t attr; uint8_t fixed, owner; } Entry;
static int want_owner;
static Entry want[160];
static int wanted;
static void want_sprite(uint16_t x, uint16_t y, uint16_t attr, int large, int fixed)
{
    if (y >= 0xF0 || wanted == 160) return;
    want[wanted++] = (Entry){(uint8_t)x, (uint8_t)(y - 0x10), (uint8_t)(large ? (x >= 0x100 ? 3 : 2) : x >> 8 & 1), attr, (uint8_t)fixed, (uint8_t)(fixed ? want_owner : OWNER_NONE)};
}
static void want_picture(uint16_t pic, uint16_t attr, uint16_t x, uint16_t y, uint16_t flips, int fixed)
{
    uint32_t at = ROM16(PICTURES + pic) | (uint32_t)ROM8(PICTURES + 2 + pic) << 16, head = at;
    int h = flips & MIRRORED ? 255 : 0, v = flips & UPSIDE_DOWN ? 255 : 0;
    uint16_t next = attr;
    at += pic >= OWN_TILES - 1 ? 8 : 5;
    for (int n = ROM8(head); n > 0; n--, at += 2) {
        want_sprite((uint16_t)((ROM8(at) ^ h) + x), (uint16_t)((ROM8(at + 1) ^ v) + y), next, 1, fixed);
        next += 2;
        if (next & 0x10) next += 0x10;
    }
    if (h) x += 8;
    if (v) y += 8;
    for (int lot = 0; lot < 2; lot++) {
        next = (uint16_t)((next & 0xFF00) | ((ROM8(head + (lot ? 4 : 2)) + attr) & 0xFF));
        for (int n = ROM8(head + (lot ? 3 : 1)); n > 0; n--, at += 2, next++) want_sprite((uint16_t)((ROM8(at) ^ h) + x), (uint16_t)((ROM8(at + 1) ^ v) + y), next, 0, fixed);
    }
}
static int found_from(int from)                 /* where in the table the wanted ones stand */
{
    for (int k = from; k + wanted <= 128; k++) {
        int i = 0;
        for (; i < wanted; i++) {
            const uint8_t *s = wide_ram + 0x200 + (k + i) * 4;
            if (s[0] != want[i].x || s[1] != want[i].y || (s[2] | s[3] << 8) != want[i].attr || (M8(0x400 + (k + i) / 4) >> (k + i) % 4 * 2 & 3) != want[i].high) break;
        }
        if (i == wanted) return k;
    }
    return -1;
}
static int is_object(uint16_t o) { return o == OBJECTS - OBJECT || (o >= OBJECTS && o < OBJECTS_END && (o - OBJECTS) % OBJECT == 0); }
static int is_bubble(uint16_t attr)             /* the list of draw_bubbles(), c/enemy_counters.c */
{
    enum { BUBBLES = 0x19600 };
    for (int i = 0; i < 8; i++) if (attr && attr == M16(BUBBLES + 2 * i)) return 1;
    return 0;
}
/* Bananas on their way to the counter (c/map_bananas.c, draw_flying): places on the screen, drawn behind the objects' sprites. Each begins where it was taken and is at 8, 8 after 32 frames;
 * its speed tells where it began. In the view it ends where the counter stands: it is shifted by as much of the counter's shift as it has gone of its way. */
enum { FLYING_LAST = 0x1D632, FLYING_X = 0x1D634, FLYING_X_SPEED = 0x1D674, FLYING_Y = 0x1D6B4, FLYING_Y_SPEED = 0x1D6F4, FLYING_MOST = 0x40, COUNTER_AT = 8 };
static int part_of_shift(int shift, int at, int speed)
{
    int from = (0x40 - (int16_t)speed) / 8;     /* speed_to_counter(): $40 - 8 * place */
    if (from == COUNTER_AT) return shift;
    double gone = (double)(from - at) / (from - COUNTER_AT);
    return (int)lround(shift * (gone < 0 ? 0 : gone > 1 ? 1 : gone));
}
static void mark_flying_bananas(int from)
{
    unsigned last = M16(FLYING_LAST), look = M16(0x0D2C), tile = (((wFrameCounter & 0x0E) + (look & 0xFF)) & 0xFF) | ((look >> 8 | 0x30) << 8);
    uint8_t taken[FLYING_MOST / 2] = {0};
    if (last >= FLYING_MOST || last & 1) return;
    for (int k = from; k < 128; k++) {
        if (M8(0x201 + k * 4) >= 0xF0 || M16(0x202 + k * 4) != tile || oam_fixed[k]) continue;
        for (unsigned i = 0; i <= last; i += 2) {
            if (taken[i / 2] || M8(0x200 + k * 4) != M8(FLYING_X + i + 1) || M8(0x201 + k * 4) != M8(FLYING_Y + i + 1)) continue;
            taken[i / 2] = oam_fixed[k] = 1; oam_owner[k] = OWNER_BANANA;
            oam_dx[k] = (int16_t)part_of_shift(hud_l, M8(FLYING_X + i + 1), M16(FLYING_X_SPEED + i));
            oam_dy[k] = (int16_t)part_of_shift(hud_t, M8(FLYING_Y + i + 1), M16(FLYING_Y_SPEED + i));
            break;
        }
    }
}

/* ---- where the counters stand in the view ----
 * The console puts them near the edges of its picture. In the view each keeps its distance to the edge it is nearest to: what stands in the left quarter of the console's picture to the
 * left edge of what is shown, in the right quarter to the right edge, the same with top and bottom; between the quarters the shift goes evenly from one to the other, so the middle stays
 * the middle and something that flies across does not jump. Sprites that touch are one piece and move together, by the piece's middle. An object that gets a place on the screen (a coin
 * on its way to its counter) begins where it is and takes 24 frames to come to its shifted place. */
static int shift_of(int at, int size, int low, int high)    /* low, high: by how much the two edges lie outside the console's picture */
{
    int a = size / 4, b = size - a;
    return at <= a ? low : at >= b ? high : low + (high - low) * (at - a) / (b - a);
}
typedef struct { int l, r, t, b; } Box;
static Box sprite_box(int i)
{
    int high = M8(0x400 + i / 4) >> i % 4 * 2 & 3, x = M8(0x200 + i * 4) - (high & 1 ? 256 : 0), y = M8(0x201 + i * 4), size = high & 2 ? 16 : 8;
    if (y >= 0xE0) y -= 256;
    return (Box){x, x + size, y, y + size};
}
static void place_fixed(void)
{
    enum { GAP = 8, FADE = 24 };
    static int piece[128];
    static Box box[128];
    int moved = hud_l || hud_r != 256 || hud_t || hud_b != VIDEO_H_LINES, old = wide_fault == FAULT_HUD;
    for (int i = 0; i < 128; i++) {             /* pieces: an object's sprites; of the others those that touch */
        if (!oam_fixed[i] || oam_owner[i] == OWNER_BANANA) continue;
        oam_dx[i] = oam_dy[i] = 0;
        if (M8(0x201 + i * 4) >= 0xF0 && M8(0x201 + i * 4) < 0xF1) { piece[i] = -1; continue; }         /* not seen */
        piece[i] = i; box[i] = sprite_box(i);
    }
    for (int again = 1; again; ) {
        again = 0;
        for (int i = 0; i < 128; i++) if (oam_fixed[i] && oam_owner[i] != OWNER_BANANA && piece[i] >= 0) for (int k = 0; k < i; k++) {
            if (!oam_fixed[k] || oam_owner[k] == OWNER_BANANA || piece[k] < 0 || piece[k] == piece[i] || oam_owner[k] != oam_owner[i]) continue;
            if (oam_owner[i] == OWNER_NONE && (box[i].l > box[k].r + GAP || box[k].l > box[i].r + GAP || box[i].t > box[k].b + GAP || box[k].t > box[i].b + GAP)) continue;
            int from = piece[i] > piece[k] ? piece[i] : piece[k], to = piece[i] < piece[k] ? piece[i] : piece[k];
            for (int j = 0; j < 128; j++) if (oam_fixed[j] && piece[j] == from) piece[j] = to;
            again = 1;
        }
    }
    for (int i = 0; i < 128; i++) {
        if (!oam_fixed[i] || oam_owner[i] == OWNER_BANANA || piece[i] != i) continue;
        Box all = box[i];
        for (int j = i + 1; j < 128; j++) if (oam_fixed[j] && oam_owner[j] != OWNER_BANANA && piece[j] == i) {
            if (box[j].l < all.l) all.l = box[j].l;
            if (box[j].r > all.r) all.r = box[j].r;
            if (box[j].t < all.t) all.t = box[j].t;
            if (box[j].b > all.b) all.b = box[j].b;
        }
        int dx = shift_of((all.l + all.r) / 2, 256, hud_l, hud_r - 256), dy = shift_of((all.t + all.b) / 2, VIDEO_H_LINES, hud_t, hud_b - VIDEO_H_LINES);
        if (oam_owner[i] != OWNER_NONE) {
            SlotNote *q = &notes.slot[oam_owner[i] - 1];
            if (!q->on_screen) { q->on_screen = 1; q->age = notes.frames ? 0 : FADE; q->start_dx = (int16_t)dx; q->start_dy = (int16_t)dy; }
            dx -= q->start_dx * (FADE - q->age) / FADE; dy -= q->start_dy * (FADE - q->age) / FADE;
            q->on_screen = 2;                   /* seen in this frame */
        }
        if (old) { dx = view_l + wide_x; dy = 0; }
        for (int j = i; j < 128; j++) if (oam_fixed[j] && oam_owner[j] != OWNER_BANANA && piece[j] == i) { oam_dx[j] = (int16_t)dx; oam_dy[j] = (int16_t)dy; }
    }
    for (int i = 0; i < SLOTS; i++) {
        SlotNote *q = &notes.slot[i];
        if (q->on_screen == 2) { q->on_screen = 1; if (q->age < FADE) q->age++; } else q->on_screen = 0;
    }
    if (!moved) { memset(oam_dx, 0, sizeof oam_dx); memset(oam_dy, 0, sizeof oam_dy); }
    if (old) for (int i = 0; i < 128; i++) if (oam_fixed[i]) { oam_dx[i] = (int16_t)(view_l + wide_x); oam_dy[i] = 0; }
    memset(fixed_lands, 0, sizeof fixed_lands);
    for (int i = 0; i < 128; i++) if (oam_fixed[i] && (oam_dx[i] || oam_dy[i] || wide_mark_all) && M8(0x201 + i * 4) != 0xF0) {
        Box b = sprite_box(i);
        for (int y = b.t + oam_dy[i]; y < b.b + oam_dy[i]; y++) if (y >= 0 && y < VIDEO_H_LINES) fixed_lands[y] = 1;
    }
}

static void mark_fixed_sprites(void)
{
    enum { SPRITE_LIST = 0x16FE, LATE = 0x0638 };
    memset(oam_fixed, 0, sizeof oam_fixed);
    memset(oam_owner, 0, sizeof oam_owner);
    memset(oam_real, 0, sizeof oam_real);
    wanted = 0;
    for (int i = 0; i < 25; i++) {
        uint16_t o = M16(SPRITE_LIST + 2 * i), pic, mode;
        if (!is_object(o) || !M16(o + TYPE) || !is_picture(pic = M16(o + DRAWN))) continue;
        mode = M16(o + MODE);
        if ((mode & 0xC000) == 0xC000) continue;
        uint16_t attr = M16(o + ATTR), x, y;
        int fixed = mode & 0x8000 && !(mode & 15);
        if (fixed) { x = M16(o + X); y = (uint16_t)(M16(o + Y) - 0x80); }
        else {
            int shift_x = mode & 0x8000 ? (int8_t)M8(o + SHIFT_X) : 0, shift_y = mode & 0x8000 ? (int8_t)M8(o + SHIFT_Y) : 0;
            y = (uint16_t)(M16(o + Y) + shift_y - 0x80);
            int below = y >= wCameraY;
            y = (uint16_t)(y - wCameraY);
            if ((uint16_t)(y + 0x90 + below) >= 0x130) continue;
            uint32_t sum = M16(o + X) + (uint32_t)(uint16_t)shift_x;
            x = (uint16_t)(sum - (uint32_t)wCameraX - (sum <= 0xFFFF));
            if ((uint16_t)(x + 0x30) >= 0x160) continue;
        }
        want_owner = o >= OBJECTS ? 1 + (o - OBJECTS) / OBJECT : OWNER_NONE;
        want_picture(pic, attr, (uint16_t)(x - (attr & MIRRORED ? 0x8F : 0x80)), (uint16_t)(y + (attr & UPSIDE_DOWN ? 1 : 0x10)), attr, fixed);
    }
    int k = 0;
    if (wanted) k = found_from(0);
    else {                                      /* no object in the picture (the Kongs are away): up to the first that is not in front of everything, banana, bubble or not used */
        unsigned look = M16(0x0D2C);
        for (; k < 128 && M8(0x201 + k * 4) < 0xF0; k++) {
            uint16_t attr = M16(0x202 + k * 4);
            if ((attr & 0x3000) != 0x3000 || (attr & 0xFFE0u) == ((look & 0xFF00) | 0xE0) || is_bubble(attr)) break;
        }
    }
    if (k < 0) {
        wide_counts.oam_unknown++;
        return;
    }
    wide_counts.oam_known++;
    memset(oam_fixed, 1, (size_t)k);
    for (int i = 0; i < wanted; i++) { oam_fixed[k + i] = want[i].fixed; oam_owner[k + i] = want[i].owner; oam_real[k + i] = 1; }
    int end = k + wanted, late = M16(LATE);
    mark_flying_bananas(end);
    if (late > 16) return;
    for (int i = late; i >= 2; i -= 2) {
        uint16_t o = M16(LATE + i), pic;
        if ((M16(o + ATTR) & 0x3000) != 0x3000) continue;       /* behind the scenery, so part of it: fireworks ($250), the sun ($12C) */
        if (!is_object(o) || (M16(o + MODE) & 0x1000) || !is_picture(pic = M16(o + DRAWN))) continue;      /* those with a place in the level are not asked for */
        wanted = 0;
        want_owner = o >= OBJECTS ? 1 + (o - OBJECTS) / OBJECT : OWNER_NONE;
        want_picture(pic, M16(o + ATTR), (uint16_t)(M16(o + X) - 0x80), (uint16_t)(M16(o + Y) - 0x70), 0, 1);
        if (wanted && (k = found_from(end)) >= 0) { memset(oam_fixed + k, 1, (size_t)wanted); memset(oam_owner + k, want_owner, (size_t)wanted); }
    }
}

/* ---- alive, but not drawn ---- */
static void colors_now(uint16_t *rgb, uint16_t attr) { for (int i = 0; i < 16; i++) rgb[i] = color16(128u + (attr >> 9 & 7) * 16u + (unsigned)i); }
/* A new object still has the picture of the one that was in its place before, until its own routine gives it one */
static void find_stale(void)
{
    for (int i = 0; i < SLOTS; i++) {
        SlotNote *q = &notes.slot[i];
        int o = OBJECTS + i * OBJECT;
        uint16_t frame = M16(o + FRAME);
        if (frame != q->frame || !M16(o + TYPE)) q->stale = 0;
        else if (q->type != M16(o + TYPE) || q->place != M16(o + PLACE)) q->stale = 4;
        else if (q->stale) q->stale--;
        q->frame = frame;
    }
}
int wide_is_stale(int slot) { return notes.slot[slot].stale; }
static int is_shown(int o)                      /* has a picture and a place in the level */
{
    if (o >= OBJECTS && notes.slot[(o - OBJECTS) / OBJECT].stale) return 0;
    uint16_t mode = M16(o + MODE);
    if (!M16(o + TYPE) || !is_picture(M16(o + FRAME))) return 0;
    if ((mode & 0xC000) == 0xC000) return (mode & 0x3000) == 0x3000;
    return !(mode & 0x8000) || mode & 15;
}
static void add_alive(void)
{
    for (int o = OBJECTS; o < OBJECTS_END; o += OBJECT) {
        if (!is_shown(o)) continue;
        uint16_t mode = M16(o + MODE);
        int late = (mode & 0xC000) == 0xC000, x = M16(o + X) - wCameraX - !late, y = M16(o + Y) - wCameraY - 0x80;
        if (late) y += 0;
        else if (mode & 0x8000) { x += (int8_t)M8(o + SHIFT_X); y += (int8_t)M8(o + SHIFT_Y); }
        int in_x = x >= -0x30 && x < 0x130, in_y = y >= -0x90 && y < 0xA0, tall = view_t < 0 || view_b > VIDEO_H_LINES;
        if (in_x && in_y && (!tall || late)) continue;                  /* in the table, every part of it that is in the console's lines */
        if (!in_y && !tall) continue;                                   /* the game would not draw it in the picture either */
        wide_counts.alive++;
        add_thing((Thing){.pic = M16(o + FRAME), .attr = M16(o + ATTR), .x = x, .y = y, .depth = (int16_t)M16(o + DEPTH), .plain = late, .where = !in_y ? BEYOND : in_x ? IN_TABLE : BESIDE});
    }
}

/* ---- the level's list ---- */
typedef struct { uint16_t what, x, y, script; } Listed;
static int listed(int n, Listed *e)             /* 0 = the list is over */
{
    uint16_t list = ROM16(0x3E0000 + (M16(0xD3) % 196) * 2);
    if (!list) return 0;
    uint32_t a = 0x3E0000 + list + (uint32_t)(n - 1) * 8;
    *e = (Listed){ROM16(a), ROM16(a + 2), ROM16(a + 4), ROM16(0x3BE800 + ROM16(a + 6))};
    return (e->what & 0xFF) != 0;
}
static uint16_t state_of(int n) { return M16(STATES + (n - 1) * 2); }
static int may_be_woken(int n, const Listed *e)         /* by the game, if the camera were near: bring_in() and may_come() in c/loader_place.c */
{
    uint16_t state = state_of(n);
    int kind = e->what & 15, group = e->what >> 8 & 31;
    if (!(kind == 1 || kind == 2 || kind == 7 || kind == 9 || kind == 14 || ((kind == 10 || kind == 13) && (M8(0x0923) & 1)))) return 0;
    if (group && !(state & 0x8000)) return M16(0x0A42 + (group - 1) * 2) == 0 && !(state & 0x1FFF);
    return !(state & 0x3FFF);
}
static int is_near(const Listed *e)             /* in the rectangle in which the game wakes it: in_view(), c/loader_place.c */
{
    uint32_t m = 0x3BB93C + (e->what & 0xF0);
    uint16_t left = (uint16_t)(wCameraX - ROM16(m)), top = (uint16_t)(wCameraY - ROM16(m + 4));
    return e->x > left && e->x <= (uint16_t)(left + ROM16(m + 2)) && e->y > top && e->y <= (uint16_t)(top + ROM16(m + 6));
}

/* What a spawn script in bank $FF makes (c/loader_spawn.c, run_spawn_script), as far as one sees it */
typedef struct { uint16_t field[0x30]; uint16_t palette; uint32_t shared; } Made;
#define FIELD(m, a) ((m)->field[(a) >> 1])
static uint16_t first_picture(uint16_t animation)       /* of an animation script in bank $F9 */
{
    static const uint8_t length[] = {1, 3, 3, 3, 3, 6, 10, 8, 5, 6, 10, 8, 5, 8, 3, 5, 5, 4, 2, 3, 1};     /* of commands 80-94 */
    uint32_t at = ROM16(0x390000 + 4 * animation);
    for (int guard = 0; guard < 32; guard++) {
        uint8_t c = ROM8(0x390000 + at);
        if (c < 0x80) {
            uint16_t pic = ROM16(0x390000 + at + 1);
            if (pic || c > 1) return pic;       /* (nothing for one frame: something is made first) */
            at = (at + 3) & 0xFFFF;
            continue;
        }
        if (c >= 0x85 && c <= 0x8D && c != 0x88 && c != 0x8C) return ROM16(0x390000 + at + 2);
        if (c > 0x94) return 0;
        at = c == 0x82 ? ROM16(0x390000 + at + 1) : (at + length[c - 0x80]) & 0xFFFF;
    }
    return 0;
}
static int read_script(uint16_t script, Made *m, const Made *maker, int depth)      /* 0 = not understood */
{
    static const uint8_t many[13] = {0x46, 0x42, 0x4C, 0x4E, 0x52, 0x28, 0x22, 0x2C, 0x20, 0x24, 0x26, 0x3A, 0x36};
    for (int guard = 0; guard < 64; guard++) {
        uint32_t at = 0x3F0000 + script;
        uint16_t w = ROM16(at), v = ROM16(at + 2);
        if (!(w & 0x8000)) { if (w < 0x5E) FIELD(m, w) = v; script += 4; continue; }
        switch (w >> 8) {
        case 0x80: return 1;
        case 0x81: { uint16_t pic = first_picture(v); if (pic) FIELD(m, FRAME) = pic; script += 4; break; }
        case 0x83: if (depth < 8 && !read_script(v, m, maker, depth + 1)) return 0; script += 4; break;
        case 0x84: case 0x8C: m->palette = v; script += 4; break;
        case 0x8D: m->palette = ROM16(0x3D5FEE + v * 2); script += 4; break;
        case 0x85: case 0x8B:
            FIELD(m, ATTR) = (FIELD(m, ATTR) & 0x0FFF) | (v & 0xF000);
            if (w >> 8 == 0x8B && wStageFlags & 2 && (FIELD(m, ATTR) & 0x3000) != 0x3000) FIELD(m, ATTR) += 0x1000;
            script += 4; break;
        case 0x86: {                            /* beside the one that makes it */
            uint16_t right = ROM16(at + 4);
            FIELD(m, X) = FIELD(maker, X) + (FIELD(maker, ATTR) & MIRRORED ? -v : v);
            FIELD(m, Y) = FIELD(maker, Y) + (FIELD(maker, ATTR) & UPSIDE_DOWN ? -right : right);
            FIELD(m, DEPTH) = FIELD(maker, DEPTH) + 1;
            FIELD(m, ATTR) = (FIELD(m, ATTR) & 0x0FFF) | (FIELD(maker, ATTR) & 0xF000);
            script += 6; break;
        }
        case 0x87: script += 6; break;
        case 0x88: script += 2; break;
        case 0x89: case 0x8E:
            FIELD(m, TYPE) = v;
            m->palette = w >> 8 == 0x8E ? ROM16(0x3D5FEE + ROM16(at + 4) * 2) : ROM16(at + 4);
            m->shared = ROM16(at + 6) | (uint32_t)(ROM16(at + 8) & 0x3F) << 16;
            script += 10; break;
        case 0x8A: for (int i = 0; i < 13; i++) FIELD(m, many[i]) = ROM16(at + 2 + (uint32_t)i * 2); script += 28; break;
        default: return 0;
        }
    }
    return 0;
}
static int read_entry(const Listed *e, Made *m)
{
    static const Made nobody;
    memset(m, 0, sizeof *m);
    uint16_t script = e->script;
    FIELD(m, X) = e->x; FIELD(m, Y) = e->y;
    if ((e->what & 15) == 0xD) {                /* begins with the shared tiles, without the command */
        uint32_t at = 0x3F0000 + script;
        FIELD(m, TYPE) = ROM16(at + 2); m->palette = ROM16(at + 4); m->shared = ROM16(at + 6) | (uint32_t)(ROM16(at + 8) & 0x3F) << 16;
        script += 10;
    }
    return read_script(script, m, &nobody, 0);
}

/* ---- what a thing's own routine does in its first frame, for the types where one sees it ---- */
enum { ANGLE = 0x46, RADIUS = 0x48, TURN = 0x26, STATE = 0x2E, MOVEMENT = 0x52 };
enum { CANNON = 0x140, KONG_BARREL = 0x1A8, TARGET = 0x160, CAR = 0x158, HOOK = 0x254, ROPE_HOOK = 0x2D8, HEAD_BARREL = 0x180 };
/* a cannon's fields, c/things_cannon.c */
enum { KIND = 0x46, REST_AND_AIM = 0x42, TURNS_INTO = 0x26, ONLY_AFTER = 0x3E, STARTS_LATER = 14 };
enum { FOR_ONE = 3, BY_ITSELF = 4, HIDDEN = 8, STEERED = 0x10, TURNED = 0x1000, TO_STAGE = 0x2000, ANIMAL = 0x8000 };

static int first_frame(Made *m)                 /* 0 = there is nothing to be seen */
{
    uint16_t type = FIELD(m, TYPE), program = FIELD(m, MOVEMENT);
    int second_kong = M16(0x08C2) & 0x4000;
    if (program == 0x0A || program == 0x0B) {   /* on a circle: put_on_circle(), c/enemy_move.c */
        double a = (uint16_t)(FIELD(m, ANGLE) + FIELD(m, TURN)) / 256 * (6.283185307179586 / 256);
        int r = FIELD(m, RADIUS) >> 8;
        FIELD(m, X) += (uint16_t)lround(sin(a) * r);
        FIELD(m, Y) -= (uint16_t)lround(cos(a) * r);
    }
    if (type == HOOK && (uint8_t)FIELD(m, STATE) == 1) FIELD(m, FRAME) = first_picture(0x2A7);         /* hook(), c/objects_small.c; in state 0 it comes up later by itself */
    if (type == KONG_BARREL) return !((FIELD(m, STATE) & 0xFF) == 6 && second_kong);
    if (type == CAR) {                          /* car_begins(), c/enemy_car.c */
        enum { LEVEL_CAR = 0x14A0 + 9 * 4, ONLY_FOR = 0x42 };
        if (FIELD(m, STATE) >> 8 == 1 && M16(0x08A6) != FIELD(m, ONLY_FOR)) return 0;
        FIELD(m, FRAME) = LEVEL_CAR;
    }
    if (type == CANNON) {
        enum { PICTURES = 0x39F085, PICTURES_THAT_TURN = 0x39F0A5, PICTURES_FIXED = 0x33F2FE, FLIPS_FIXED = 0x33F31E };
        uint16_t kind = FIELD(m, KIND), rest = FIELD(m, REST_AND_AIM), at = (uint16_t)((uint16_t)(rest << 8) + 0x0800) >> 12 << 1;
        if (kind & HIDDEN) return 0;
        if ((FIELD(m, STATE) & 0xFF) == STARTS_LATER) return 0;         /* only there in the level's beginning, where the Kongs stand beside it: the game's own then */
        if ((kind & (TO_STAGE | ANIMAL | 7)) != BY_ITSELF) FIELD(m, FRAME) = ROM16(PICTURES + at);
        else if ((uint8_t)rest != rest >> 8) FIELD(m, FRAME) = ROM16(PICTURES_THAT_TURN + at);
        else { FIELD(m, FRAME) = ROM16(PICTURES_FIXED + at); FIELD(m, ATTR) = (FIELD(m, ATTR) & 0x3FFF) | (ROM16(FLIPS_FIXED + at) & 0xC000); }
        if (kind & STEERED) FIELD(m, DEPTH) += 2;
    }
    return 1;
}

/* what it makes at once: the n-th; 0 = no more */
static int part_of(const Made *m, int n, Made *part)
{
    enum { SCRIPTS = 0x3F047E, OPPONENTS = 0x3ED024, ROPE_HOOK_PART = 0x84, MADE_BY_ANIMATION = 0x4E, PART_Y = 0x4A, KONG_SIGN = 0x164E, SIGN_PICTURES = 0x3168, ANIMAL_PICTURES = 0x1A98, ANIMAL_SIGNS = 0x3F11BE };
    static const uint8_t target_parts[3] = {0x80, 0x82, 0x7E};
    uint16_t type = FIELD(m, TYPE), script = 0, pic = 0, kind = FIELD(m, KIND);
    if (type == KONG_BARREL && n == 0) script = KONG_SIGN;
    else if (type == ROPE_HOOK && n == 0 && (uint8_t)FIELD(m, STATE) == 4) script = ROM16(SCRIPTS + ROPE_HOOK_PART);
    else if (type == HEAD_BARREL && n == 0) script = FIELD(m, MADE_BY_ANIMATION);
    else if (type == CAR && n == 0 && FIELD(m, STATE) >> 8 == 2) script = ROM16(SCRIPTS + ROM8(OPPONENTS));
    else if (type == TARGET && n < 3) script = ROM16(SCRIPTS + target_parts[n]);
    else if (type == CANNON && n == 0 && kind & (ANIMAL | TO_STAGE | TURNED | STEERED | FOR_ONE)) {
        int animal = FIELD(m, TURNS_INTO);
        if (kind & ANIMAL && animal > 4) return 0;
        script = ROM16(SCRIPTS + (kind & TO_STAGE ? 0x46 : kind & ANIMAL ? ROM16(ANIMAL_SIGNS + animal * 2) : kind & FOR_ONE ? (kind & 1 ? 0x12A : 0x128) : 0x44));
        pic = kind & ANIMAL ? ANIMAL_PICTURES + animal * 4 : SIGN_PICTURES + (kind & STEERED ? 0 : kind & TURNED ? 1 : kind & TO_STAGE ? 2 : (kind & FOR_ONE) + 2) * 4;
    }
    if (!script) return 0;
    memset(part, 0, sizeof *part);
    FIELD(part, X) = FIELD(m, X); FIELD(part, Y) = FIELD(m, Y); FIELD(part, DEPTH) = FIELD(m, DEPTH) + 1; FIELD(part, ATTR) = FIELD(m, ATTR) & 0x3000;
    if (!read_script(script, part, m, 0)) return 0;
    if (type == HEAD_BARREL) FIELD(part, FRAME) = 0x0854;      /* anim_make_from_4E(), c/anim_things.c */
    if (type == ROPE_HOOK) FIELD(part, Y) = FIELD(m, PART_Y);
    if (type == CANNON) { FIELD(part, FRAME) = pic; if (kind & STEERED) FIELD(part, DEPTH) += 2; }
    return 1;
}
static void colors_of(uint16_t source, uint16_t *rgb)
{
    enum { DARK = 0x10 };                       /* make_inverted_palettes() has filled $7F9650 */
    rgb[0] = 0;
    for (int i = 0; i < 15; i++) rgb[i + 1] = (wStageFlags & DARK ? M16(0x10000 + (uint16_t)(source - 0x62DC + 0x9650) + i * 2) : ROM16(0x3D0000 + (uint16_t)(source + i * 2))) & 0x7FFF;
}

static int in_wide_view(int x) { return x > view_l - 64 && x < view_r + 64; }
static int beside_console(int x) { return x <= -16 || x >= 272; }

/* Something the game lets go of while one sees it here: if it was on its way out of the view, it goes on like that, with its last picture; else it stands */
static void note_way(Way *w, int dx, int dy)
{
    if (abs(dx) > 16 || abs(dy) > 16) { memset(w, 0, sizeof *w); return; }
    w->x += (dx * 256 - w->x) / 8; w->y += (dy * 256 - w->y) / 8;
}
static void go_on(Way *w, int16_t *x, int16_t *y)
{
    enum { SLOWEST = 64 };
    int right = *x - (int16_t)wCameraX > 128;
    if (right ? w->x < SLOWEST : w->x > -SLOWEST) return;
    int fx = w->part_x + w->x, fy = w->part_y + w->y;
    *x += (int16_t)(fx >> 8); *y += (int16_t)(fy >> 8);
    w->part_x = (uint8_t)fx; w->part_y = (uint8_t)fy;
}

static uint16_t standin_rgb[THINGS][16];
static int standins;
static int show_made(int n, const Made *m)      /* 1 = there is something to be seen */
{
    int x = (int16_t)(FIELD(m, X) - wCameraX) - 1, y = (int16_t)(FIELD(m, Y) - wCameraY) - 0x80;
    if (standins == THINGS || !FIELD(m, FRAME) || !m->palette) return 0;
    uint16_t *rgb = standin_rgb[standins++];
    colors_of(m->palette, rgb);
    wide_counts.standins++;
    note_shown(SHOWN_STANDIN, n, FIELD(m, TYPE), FIELD(m, FRAME), FIELD(m, ATTR), x, y, rgb);
    add_thing((Thing){.pic = FIELD(m, FRAME), .attr = FIELD(m, ATTR), .x = x, .y = y, .depth = (int16_t)FIELD(m, DEPTH), .shared = m->shared, .rgb = rgb});
    return 1;
}
static int lives_near(const Made *m)
{
    for (int o = KONGS_END; o < OBJECTS_END; o += OBJECT) if (M16(o + TYPE) == FIELD(m, TYPE) && is_shown(o) && abs((int16_t)(M16(o + X) - FIELD(m, X))) < 16) return 1;
    return 0;
}
static int add_standin(int n, const Listed *e, int only_parts)      /* only_parts: the thing itself is there, what it makes comes a frame later */
{
    Made m, part;
    if (!read_entry(e, &m) || !first_frame(&m)) return 0;
    if (!only_parts) show_made(n, &m);
    for (int i = 0; part_of(&m, i, &part); i++) if (!only_parts || !lives_near(&part)) show_made(0, &part);
    return 1;
}
static void add_listed(void)
{
    enum { TURNS = 8, WAKING = 4 };                        /* a thing that has just come to life, or what it makes, has no picture for a frame or two: the stand-in stays so long */
    Listed e;
    Made m;
    standins = 0;
    for (int n = 1; n < ENTRIES && listed(n, &e); n++) {
        Note *q = &notes.entry[n];
        int o = state_of(n) & 0x1FFF, x = e.x - wCameraX;
        if (o >= KONGS_END && o < OBJECTS_END && M16(o + TYPE) && (M16(o + PLACE) & 0x1FFF) == n) {       /* it lives: how does it look? */
            if (q->alive) note_way(&q->way, (int16_t)(M16(o + X) - q->x), (int16_t)(M16(o + Y) - q->y)); else memset(&q->way, 0, sizeof q->way);
            q->alive = q->blocked = 1; q->ghost = 0;
            q->x = (int16_t)M16(o + X); q->y = (int16_t)M16(o + Y); q->pic = M16(o + FRAME); q->attr = M16(o + ATTR);
            if ((q->seen = (uint8_t)is_shown(o))) colors_now(q->rgb, q->attr);
            if (q->stood && q->stood++ <= WAKING) add_standin(n, &e, q->seen); else q->stood = 0;
            continue;
        }
        if (q->alive) {                                                 /* it has gone */
            q->alive = 0;
            int home = abs(q->x - (int16_t)e.x) <= 8 && abs(q->y - (int16_t)e.y) <= 8 && (!q->seen || (read_entry(&e, &m) && first_frame(&m) && FIELD(&m, FRAME)));
            q->blocked = !home;
            q->ghost = !home && q->seen && beside_console(q->x - (int16_t)wCameraX);
        }
        q->stood = 0;
        if (q->ghost && (!in_wide_view(q->x - wCameraX) || !beside_console(q->x - wCameraX))) q->ghost = 0;
        if (q->ghost && read_entry(&e, &m) && (q->pic >= OWN_TILES || m.shared)) {
            go_on(&q->way, &q->x, &q->y);
            wide_counts.ghosts++;
            note_shown(SHOWN_GHOST, n, FIELD(&m, TYPE), q->pic, q->attr, q->x - wCameraX - 1, q->y - wCameraY - 0x80, q->rgb);
            add_thing((Thing){.pic = q->pic, .attr = q->attr, .x = q->x - wCameraX - 1, .y = q->y - wCameraY - 0x80, .depth = (int16_t)FIELD(&m, DEPTH), .shared = m.shared, .rgb = q->rgb});
        }
        int y = e.y - wCameraY;
        if (x < view_l - 80 || x > view_r + 80 || y < view_t - 128 || y > view_b + 128) { q->blocked = 0; continue; }      /* out of sight: it may be there again when one comes back */
        if (!may_be_woken(n, &e)) { q->blocked = 1; continue; }        /* beaten or taken */
        if (!is_near(&e)) q->turns = 0;
        else if (++q->turns > TURNS) { q->turns = TURNS; q->blocked = 1; }      /* the game could have woken it and did not. It needs a frame: it looks before the camera moves */
        if (!q->blocked && add_standin(n, &e, 0)) q->stood = 1;
    }
}

/* Things that other things have made (a sign on a barrel): if one stood still and is gone while it is beside the picture, it stays in the view */
static void add_children(void)
{
    for (int i = 0; i < SLOTS; i++) {
        SlotNote *q = &notes.slot[i];
        int o = OBJECTS + i * OBJECT;
        uint16_t type = M16(o + TYPE), place = M16(o + PLACE);
        int x = q->x - wCameraX;                /* standing, or as far out as the game lets go of things */
        if (q->type && !q->place && q->type != type && q->seen && q->pic >= OWN_TILES && i > 1 && beside_console(x) && (q->still >= 8 || x < -28 || x > 256 + 24))
            for (int k = 0; k < CHILDREN; k++) if (!notes.child[k].type) { notes.child[k] = *q; break; }
        int same = q->type == type && q->x == (int16_t)M16(o + X) && q->y == (int16_t)M16(o + Y);
        if (q->type == type && q->place == place) note_way(&q->way, (int16_t)(M16(o + X) - q->x), (int16_t)(M16(o + Y) - q->y)); else memset(&q->way, 0, sizeof q->way);
        q->still = (uint8_t)(!same ? 0 : q->still < 255 ? q->still + 1 : 255);
        q->type = type; q->place = place; q->x = (int16_t)M16(o + X); q->y = (int16_t)M16(o + Y);
        if (!type) continue;
        if (is_shown(o)) { q->seen = 1; q->pic = M16(o + FRAME); q->attr = M16(o + ATTR); if (!place) colors_now(q->rgb, q->attr); } else q->seen = 0;
        for (int k = 0; k < CHILDREN; k++) if (notes.child[k].type == type && abs(notes.child[k].x - q->x) < 16 && abs(notes.child[k].y - q->y) < 16) notes.child[k].type = 0;
    }
    for (int k = 0; k < CHILDREN; k++) {
        SlotNote *q = &notes.child[k];
        if (!q->type) continue;
        if (!in_wide_view(q->x - wCameraX) || !beside_console(q->x - wCameraX)) { q->type = 0; continue; }
        go_on(&q->way, &q->x, &q->y);
        wide_counts.ghosts++;
        note_shown(SHOWN_GHOST, 0, q->type, q->pic, q->attr, q->x - wCameraX - 1, q->y - wCameraY - 0x80, q->rgb);
        add_thing((Thing){.pic = q->pic, .attr = q->attr, .x = q->x - wCameraX - 1, .y = q->y - wCameraY - 0x80, .rgb = q->rgb});
    }
}

/* ---- bananas ---- */
static void add_bananas(void)                   /* c/map_bananas.c: groups of columns, with a word of 16 rows for each */
{
    enum { LIST = 0x1A632, GROUPS = 192 };
    if (M16(0x0D30) != 1) return;
    uint16_t time = wFrameCounter, look = M16(0x0D2C);
    Piece p = {.live = 1, .live_colors = 1, .prio = look >> 12 & 3, .pal = look >> 9 & 7};
    for (uint32_t at = LIST; at < LIST + GROUPS * 16; at += 16) {
        int gx = M16(at), gy = M16(at + 2), columns = M16(at + 4) / 2, x = gx - wCameraX, y = gy - wCameraY;
        if (gx == 0xFFFF) return;
        if (!(M16(at + 8) & 1) || x + columns * 8 < view_l - 16 || x > view_r || y < view_t - 160 || y > view_b + 16) continue;
        int game_rows = y < -0x8F || y >= 0xE0 ? 0 : ROM16(y < 0 ? 0x35FAA2 + ((y + 0x8F) >> 3) * 2 : 0x35FAC4 + (y < 0x60 ? 0 : (y - 0x60) >> 3) * 2);       /* the rows the game draws: draw_group() */
        uint16_t turn = (uint16_t)((time >> 1) * 4 + (time >> 15) + gx + gy);
        for (int c = 0; c < columns; c++) {
            int px = x + c * 8;
            int drawn = px > -15 && px < 0x100;                         /* the game has drawn this column */
            if (drawn && view_t >= 0 && view_b <= VIDEO_H_LINES) continue;
            uint16_t rows = M16(0x10000 + M16(at + 10) + c * 2);
            if (drawn) rows &= (uint16_t)~game_rows;
            for (int r = 0; r < 16; r++) {
                if (!(rows & 0x8000 >> r)) continue;
                unsigned tile = (((unsigned)((r * 2 + c * 2 % 16) & 0x0E) + ((turn >> 2 & 0x0Eu) | (look & 0xFFu))) & 0xEE) | (look & 0x100u);
                wide_counts.bananas++;
                for (int i = 0; i < 4; i++) {
                    p.x = (int16_t)(px + (i & 1) * 8); p.y = (int16_t)(y + r * 8 + (i >> 1) * 8);
                    p.tile = (((R(0x01) & 7u) << 13) + ((tile + (unsigned)(i & 1) + (unsigned)(i >> 1) * 16) << 4)) & 0x7FFF;
                    add_piece(p, drawn ? IN_TABLE : BESIDE);
                }
            }
        }
    }
}

void things_frame(void)
{
    if (notes.level != M16(0xD3)) { things_restart(); notes.level = M16(0xD3); }
    piece_count = thing_count = wide_shown_count = 0;
    memset(line_pieces, 0, sizeof line_pieces);
    if (!wide_in_level()) { memset(oam_fixed, 0, sizeof oam_fixed); memset(oam_dx, 0, sizeof oam_dx); memset(oam_dy, 0, sizeof oam_dy); memset(fixed_lands, 0, sizeof fixed_lands); return; }
    mark_fixed_sprites();
    place_fixed();
    notes.frames++;
    find_stale();
    add_alive();
    if (wide_fault != FAULT_THINGS) add_listed();
    add_children();
    for (int i = 0; i < thing_count; i++) add_picture(&thing[i]);
    add_bananas();
}

/* What a picture is drawn from, and the notes it was made with (video_wide.h, wide_keep) */
static struct {
    __typeof__(notes) notes;
    Piece pieces[PIECES];
    int16_t line_piece[ALL_LINES][LINE_PIECES];
    int line_pieces[ALL_LINES], piece_count;
    uint8_t oam_fixed[128], oam_owner[128], oam_real[128], fixed_lands[VIDEO_H_LINES];
    int16_t oam_dx[128], oam_dy[128];
    uint16_t standin_rgb[THINGS][16];
} kept;
void things_keep(void)
{
    kept.notes = notes; kept.piece_count = piece_count;
    memcpy(kept.pieces, pieces, (size_t)piece_count * sizeof *pieces);
    memcpy(kept.line_piece, line_piece, sizeof line_piece); memcpy(kept.line_pieces, line_pieces, sizeof line_pieces);
    memcpy(kept.oam_fixed, oam_fixed, sizeof oam_fixed); memcpy(kept.standin_rgb, standin_rgb, sizeof standin_rgb);
    memcpy(kept.oam_owner, oam_owner, sizeof oam_owner); memcpy(kept.oam_real, oam_real, sizeof oam_real); memcpy(kept.oam_dx, oam_dx, sizeof oam_dx); memcpy(kept.oam_dy, oam_dy, sizeof oam_dy); memcpy(kept.fixed_lands, fixed_lands, sizeof fixed_lands);
}
void things_put_back(void)
{
    notes = kept.notes; piece_count = kept.piece_count;
    memcpy(pieces, kept.pieces, (size_t)piece_count * sizeof *pieces);
    memcpy(line_piece, kept.line_piece, sizeof line_piece); memcpy(line_pieces, kept.line_pieces, sizeof line_pieces);
    memcpy(oam_fixed, kept.oam_fixed, sizeof oam_fixed); memcpy(standin_rgb, kept.standin_rgb, sizeof standin_rgb);
    memcpy(oam_owner, kept.oam_owner, sizeof oam_owner); memcpy(oam_real, kept.oam_real, sizeof oam_real); memcpy(oam_dx, kept.oam_dx, sizeof oam_dx); memcpy(oam_dy, kept.oam_dy, sizeof oam_dy); memcpy(fixed_lands, kept.fixed_lands, sizeof fixed_lands);
}
