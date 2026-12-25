/* The wide view: which memory belongs to the picture on the screen, where the view lies, and the lines beside the console's 256 pixels. See video_wide.h, docs/wide.md. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "video_wide_in.h"
#include "early.h"
#include "video_pixel.h"

int wide_extra, wide_fault;
WideCounts wide_counts;
static WidePicture out;

/* ---- the frames ----
 * The game computes a frame while the picture of the one before is drawn, and vblank sends the result to the picture chip. So what is drawn belongs to the memory as the last logic
 * frame left it that was over when vblank began. That memory is copied when the frame's logic is over; at most one copy waits. */
enum { RAM = 0x20000 };
static struct {
    uint8_t ram[3][RAM];
    int shown, waiting, turns;                  /* copies: the one on the screen, the next one (-1 = none), how many pictures begin without it */
    int have, view_ready, view_level, left;     /* there is one; the view has a place in this level; where */
} S = {.waiting = -1}, kept;
const uint8_t *wide_ram = S.ram[0];

int view_l, view_r = 256, room_l, room_r = 256;
static int has_sides, kept_view[5];
static uint8_t fixed_there[VIDEO_H_LINES][256], fixed_line[VIDEO_H_LINES];     /* where counters are, see below */

static struct { int on, left, now; int at[VIDEO_H_LINES + 1]; } cone, kept_cone;         /* the lantern's light: for each line x from which on there is light, or, to the left, up to which */

static void place_view(void);
static void find_cone(void);
static void show_waiting(void)
{
    S.shown = S.waiting; S.waiting = -1; S.have = 1; wide_counts.shown++;
    wide_ram = S.ram[S.shown];
    place_view();
    things_frame();
}
void wide_logic_done(void)
{
    if (!wide_extra) { S.have = 0; S.waiting = -1; return; }
    if (wide_fault == FAULT_MEMORY && snes.frame % 500 == 0) snes.wram[0x1FFFF] ^= 1;
    int in_vblank = snes.line >= 225;
    if (S.waiting >= 0 && !S.turns && in_vblank) show_waiting();        /* its picture has not begun, but vblank has sent it */
    if (S.waiting < 0) S.waiting = (S.shown + 1) % 3;
    memcpy(S.ram[S.waiting], snes.wram, RAM);
    S.turns = in_vblank;
}
void wide_frame_begins(void)
{
    if (wide_fault == FAULT_LATE && early_running) return;
    if (!wide_extra) return;
    memset(fixed_line, 0, sizeof fixed_line);
    if (S.waiting >= 0) { if (S.turns) S.turns--; else show_waiting(); }
    find_cone();
}
void wide_restart(void)
{
    things_restart();
    S.view_ready = 0;
    S.waiting = -1;
    if (!wide_extra) return;
    wide_logic_done();                          /* the state was taken when a frame's logic was over */
    if (S.turns) { memcpy(S.ram[S.shown], snes.wram, RAM); S.have = 1; place_view(); things_frame(); }      /* the picture that comes first is one frame older; its memory is not in the state */
}
void wide_set(int extra)
{
    if (extra == wide_extra) return;
    wide_extra = extra;
    things_restart();
    S.have = S.view_ready = has_sides = 0;
    S.waiting = -1;
    view_l = -extra; view_r = 256 + extra; room_l = 0; room_r = 256;
    memset(fixed_line, 0, sizeof fixed_line);
}

/* A picture of the time to come: its frames may be noted, then everything is as before */
void wide_keep(void)
{
    if (!wide_extra) return;
    kept = S;
    kept_cone = cone;
    things_keep();
    memcpy(kept_view, (int[5]){view_l, view_r, room_l, room_r, has_sides}, sizeof kept_view);
}
void wide_put_back(void)
{
    if (!wide_extra) return;
    S = kept;
    cone = kept_cone;
    things_put_back();
    view_l = kept_view[0]; view_r = kept_view[1]; room_l = kept_view[2]; room_r = kept_view[3]; has_sides = kept_view[4];
    wide_ram = S.ram[S.shown];
}

/* ---- where the view lies ----
 * The camera is kept in rooms (c/map_camera.c): lists of left, right, top, bottom, kind from $7E8D28 on, the present one in $0ABC, the last one in $0ABA. The view shows this room and the
 * ones that go on beside it, and stops at their edges. */
enum { LEFT = 0x8D28, RIGHT = 0x8E28, TOP = 0x8F28, BOTTOM = 0x9028, KIND = 0x9128, SHARED_LINES = 56, STEP = 3 };
static int lines_shared(int room, int top)
{
    int a = M16(TOP + room), b = M16(BOTTOM + room);
    return (b < top + VIDEO_H_LINES ? b : top + VIDEO_H_LINES) - (a > top ? a : top);
}
static void find_room(void)
{
    int last = M16(0x0ABA), room = M16(0x0ABC), top = wCameraY;
    if (!last || !room || last > 0xFE || room > last) { room_l = 0x100; room_r = M16(0x0AFC) + 0x100; }
    else {
        room_l = M16(LEFT + room); room_r = M16(RIGHT + room);
        for (int more = 1; more; ) {
            more = 0;
            for (int o = 2; o <= last; o += 2) {
                if ((M16(KIND + o) & 0xA0) || lines_shared(o, top) < SHARED_LINES) continue;
                int l = M16(LEFT + o), r = M16(RIGHT + o);
                if (l < room_l && r >= room_l) { room_l = l; more = 1; }
                if (r > room_r && l <= room_r) { room_r = r; more = 1; }
            }
        }
    }
    room_l -= wCameraX; room_r -= wCameraX;
    if (room_l > 0) room_l = 0;
    if (room_r < 256) room_r = 256;
}
static void place_view(void)
{
    enum { LEVEL_FRAME = 0x8819, WAITS_ON_CARD = 0x8CC9, NO_MAP = 4 };        /* the card "Find the token" before a bonus room: the level's variables are there already */
    int width = 256 + 2 * wide_extra, want = -wide_extra;
    has_sides = S.have && M16(0x24) == LEVEL_FRAME && M16(0x20) != WAITS_ON_CARD && !(wStageFlags & NO_MAP) && wCameraX;
    if (!has_sides) { S.left = want; S.view_ready = 0; room_l = 0; room_r = 256; }
    else {
        find_room();
        if (room_r - room_l < width) { want = (room_l + room_r - width) / 2; wide_counts.narrow++; }
        else if (want < room_l) want = room_l;
        else if (want + width > room_r) want = room_r - width;
        if (want > 0) want = 0;
        if (want < -2 * wide_extra) want = -2 * wide_extra;
        int way = want - S.left;
        if (S.view_ready && S.view_level == M16(0xD3) && abs(way) > 2 * STEP) { S.left += way > 0 ? STEP : -STEP; wide_counts.slides++; }   /* another room: not at once */
        else S.left = want;
        S.view_ready = 1; S.view_level = M16(0xD3);
        if (room_l < 0 || room_r > 256) wide_counts.wide++;
        if (S.left != -wide_extra) wide_counts.shifted++;
        wide_counts.frames++;
    }
    view_l = S.left; view_r = view_l + width;
}

/* ---- a line ----
 * As draw_pixels() in video_beam.c, for the pixels from view_l to -1 and from 256 to view_r - 1. The registers are the ones of the whole line: the game's HDMA writes after its last pixel. */
enum { WIDEST = 256 + 2 * WIDE_MOST };
static struct { uint16_t main[WIDEST], sub[WIDEST]; uint8_t flags[WIDEST], sub_prio[WIDEST]; uint16_t sprite[WIDEST]; uint8_t sprite_prio[WIDEST], sprite_pal[WIDEST], sprite_there[WIDEST]; } W;
static struct { int from, to; } side[2];        /* x in the console's picture */

/* ---- windows ----
 * A window that reaches the picture's edge goes on beside it. But the lantern's light (set_lantern(), c/scene_effects.c) is a cone with slanting edges, of which the console only knows where
 * they are inside its picture: they are made longer here. The console leaves column 255 dark, and column 0 if the light goes to the left: seen as lines here, so these are drawn anew. */
static int in_the_middle;                      /* for a test: the console's own pixels are being drawn */
enum { INSIDE = 256, OUTSIDE = 257, MASK = 258 };              /* what a window hides: for x 0 to 255, and for the cone beside the picture */
INLINE int edge(int x)
{
    if (in_the_middle || (x > 0 && x < 255)) return x;
    if (cone.on) return (cone.left ? x <= cone.now : x >= cone.now) ? INSIDE : OUTSIDE;
    return x <= 0 ? 1 : 254;
}
static int first_kept(void) { return has_sides && wUploadProgram == HOLD_LAMP && (room_l < 0 || room_r > 256) && cone.on && cone.left; }
static int last_kept(void) { return has_sides && wUploadProgram == HOLD_LAMP && (room_l < 0 || room_r > 256) ? 255 : 256; }

static void find_cone(void)
{
    enum { CHANNEL = 2, INDIRECT = 0x40, WH0 = 0x26, WH1 = 0x27, BANK_80 = 0x80, NONE = 255, NEVER = 10000, SPAN = 8, LANTERN = 0x0989 };
    const uint8_t *r = snes.dmareg[CHANNEL];
    cone.on = 0;
    if (!has_sides || wUploadProgram != HOLD_LAMP || !M16(LANTERN) || !(snes.hdmaen & 1 << CHANNEL) || r[0] != INDIRECT || (r[1] != WH0 && r[1] != WH1) || r[7] != BANK_80) return;
    cone.left = r[1] == WH1;
    unsigned table = r[2] | (unsigned)r[3] << 8;
    int d[VIDEO_H_LINES + 1], a = 0, b = 0, value = 0;           /* as if the light went to the right */
    for (int line = 1, lines = 0, each = 0, from = 0, fresh = 0, over = 0; line <= VIDEO_H_LINES; line++) {
        if (!lines && !over) {
            uint8_t n = snes.wram[table];
            if (!n) over = 1;
            else { lines = n & 127 ? n & 127 : 128; each = n >> 7 && n != 128; from = snes.wram[table + 1] | snes.wram[table + 2] << 8; table = (table + 3) & 0xFFFF; fresh = 1; }
        }
        if (!over) { if (fresh || each) value = ROM8((uint32_t)BANK_80 << 16 | (uint32_t)from++); fresh = 0; lines--; }
        d[line] = cone.left ? 255 - value : value;
        if (d[line] < NONE) { if (!a) a = line; b = line; }
    }
    if (!a) return;
    int open = 1;
    for (int line = 1; line <= VIDEO_H_LINES; line++) open &= !d[line];
    if (open && wide_fault != FAULT_CONE) return;                                            /* the fish seen from the front, for one picture: no cone, the window is open everywhere, so beside the picture, too */
    cone.on = 1;
    int up = a + SPAN <= b && d[a] >= 248 && d[a] > d[a + SPAN] ? d[a] - d[a + SPAN] : 0, down = a + SPAN <= b && d[b] >= 248 && d[b] > d[b - SPAN] ? d[b] - d[b - SPAN] : 0;
    up = !up ? NEVER : up > SPAN * 3 / 2 ? 2 : 1;                 /* the edges go 2 pixels a line, or 1 while the fish turns round */
    down = !down ? NEVER : down > SPAN * 3 / 2 ? 2 : 1;
    for (int line = a - 1; line > 0; line--) d[line] = d[line + 1] + up;
    for (int line = b + 1; line <= VIDEO_H_LINES; line++) d[line] = d[line - 1] + down;
    for (int line = 1; line <= VIDEO_H_LINES; line++) cone.at[line] = cone.left ? 255 - d[line] : d[line];
}
static const uint8_t *window_mask(int k)
{
    static uint8_t own[6][MASK];
    const uint8_t *m = beam_window(k);
    if (!cone.on) return m;
    uint8_t sel = R(0x23 + (k >> 1)) >> ((k & 1) * 4) & 15;
    memcpy(own[k], m, 256);
    own[k][INSIDE] = (sel & 0x0A) == 2 ? !(sel & 1) : m[254];     /* only the first window is the cone */
    own[k][OUTSIDE] = (sel & 0x0A) == 2 ? sel & 1 : m[254];
    return own[k];
}

void (*wide_line_hook)(int line);               /* for tests */

static void sprite_pixel(int x, uint16_t color, int prio, int pal)
{
    int i = x - view_l;
    if (W.sprite_there[i]) return;
    W.sprite_there[i] = 1; W.sprite[i] = color; W.sprite_prio[i] = (uint8_t)prio; W.sprite_pal[i] = (uint8_t)pal;
}
INLINE int is_beside(int x) { return (x >= side[0].from && x < side[0].to) || (x >= side[1].from && x < side[1].to); }

static int line_sprites(int y)                  /* in front first; 0 = none */
{
    int any = 0;
    for (int i = 0; i < 128; i++) {             /* the table: x has nine bits, the game draws up to about 100 pixels beside its picture; from 400 on it is the left side */
        uint8_t high = snes.oam[0x200 + (i >> 2)] >> ((i & 3) * 2);
        if (!(high & 1) && snes.oam[i * 4] <= 192 && !in_the_middle) continue;
        Obj o = obj_at(i);
        int row = (uint8_t)(y - o.y), x0 = (o.x & 511) >= 400 ? (o.x & 511) - 512 : o.x & 511;
        if (row >= o.h || (x0 >= 0 && x0 + o.w <= 256 && !in_the_middle) || (view_l != -wide_extra && oam_fixed[i] && !in_the_middle)) continue;
        uint8_t attr = snes.oam[i * 4 + 3];
        if (attr & 0x80) row = o.h - 1 - row;
        for (int k = 0; k < o.w; k += 8) {
            if (x0 + k + 8 <= view_l || x0 + k >= view_r || (x0 + k >= 0 && x0 + k < 248 && !in_the_middle)) continue;
            int column = attr & 0x40 ? (o.w - 1 - k) >> 3 : k >> 3;
            unsigned tile = (((unsigned)(snes.oam[i * 4 + 2] >> 4) + (unsigned)(row >> 3)) << 4 & 0xF0) | ((snes.oam[i * 4 + 2] + (unsigned)column) & 15);
            unsigned a = ((R(0x01) & 7u) << 13) + (tile << 4) + ((attr & 1) ? ((R(0x01) >> 3 & 3u) + 1) << 12 : 0) + (unsigned)(row & 7);
            uint16_t plane[2] = {vram16(a), vram16(a + 8)};
            uint64_t px = pixels(plane, 2, attr >> 6 & 1);
            for (int x = x0 + k; px; px >>= 8, x++)
                if ((px & 255) && is_beside(x)) { sprite_pixel(x, color16(128u + (attr >> 1 & 7) * 16u + (px & 15)), attr >> 4 & 3, attr >> 1 & 7); any = 1; }
        }
    }
    for (int n = 0; n < line_pieces[y] && !in_the_middle; n++) {       /* (in the test: these are not in the console's picture) */
        const Piece *p = &pieces[line_piece[y][n]];
        int row = p->flip_y ? 7 - (y - p->y) : y - p->y;
        uint16_t plane[2];
        if (p->live) { plane[0] = vram16(p->tile + (unsigned)row); plane[1] = vram16(p->tile + 8 + (unsigned)row); }
        else { plane[0] = ROM16(p->tile + (unsigned)row * 2); plane[1] = ROM16(p->tile + 16 + (unsigned)row * 2); }
        uint64_t px = pixels(plane, 2, p->flip_x);
        for (int x = p->x; px; px >>= 8, x++)
            if ((px & 255) && is_beside(x)) { sprite_pixel(x, p->live_colors ? color16(128u + p->pal * 16u + (px & 15)) : p->rgb[px & 15], p->prio, p->pal); any = 1; }
    }
    return any;
}

typedef struct { int main, sub; const uint8_t *hide_main, *hide_sub; } Screens;
static Screens screens(int k, int need_sub)
{
    static const uint8_t none[MASK];
    Screens w = {R(0x2C) >> k & 1, (R(0x2D) >> k & 1) && need_sub, none, none};
    if (w.main && (R(0x2E) >> k & 1)) w.hide_main = window_mask(k);
    if (w.sub && (R(0x2F) >> k & 1)) w.hide_sub = window_mask(k);
    return w;
}
INLINE void put(const Screens *w, int x, uint16_t color, int prio, int flags)
{
    int i = x - view_l, k = edge(x);
    if (w->main && (W.flags[i] & PRIO) < prio && !w->hide_main[k]) { W.main[i] = color; W.flags[i] = (uint8_t)(prio | flags); }
    if (w->sub && W.sub_prio[i] < prio && !w->hide_sub[k]) { W.sub[i] = color; W.sub_prio[i] = (uint8_t)prio; }
}
static int near_to(int x, int d) { return x + ((d - x + 256) & 511) - 256; }      /* d, of which VRAM's map only has nine bits: the one that lies next to pixel x */

static int as_in_vram;                         /* for a test: draw what the picture chip's map says, whatever the layer is */
static void draw_layer(int l, int mode, int need_sub, int line)
{
    LayerMode m = LAYER[mode][l];
    Screens w = screens(l, need_sub);
    if (!w.main && !w.sub) return;
    if (mode == 1 && l == 2 && (R(0x05) & 8)) m.hi = 11;
    uint8_t sc = R(0x07 + l);
    unsigned map = (sc & 0x7Cu) << 8, chr = (R(0x0B + (l >> 1)) >> (l & 1 ? 4 : 0) & 7u) << 12;
    int help = as_in_vram ? HELP_NONE : layer_help(l, map, sc), h = snes.hofs[l], y = (line + snes.vofs[l]) & 0xFFFF, row = y >> 3 & 63;
    int flags = R(0x31) >> l & 1 ? MATHS : 0, base = mode == 0 ? l * 32 : 0, down = (y - wCameraY) & 255, level_y = wCameraY + (down >= 240 ? down - 256 : down);
    int period = help == HELP_ROOM ? room_period(sc, y & 255) : 0;
    for (int s = 0; s < 2; s++) {
        int from = side[s].from, to = side[s].to;
        for (int x0 = from - ((from + h) & 7), next; x0 < to; x0 = next) {
            int entry, map_x = x0 + h, a = x0 < from ? from : x0;
            next = x0 + 8;
            if (help == HELP_LEVEL) entry = map_tile(wCameraX + near_to(x0, x0 + h - wCameraX) + (wide_fault == FAULT_SIDES ? 8 : 0), level_y);
            else if (help == HELP_BACK) entry = back_tile(M16(0xB6) + near_to(x0, x0 + h - M16(0xB8)), level_y);
            else if (help == HELP_STEAM) entry = steam_tile(near_to(x0, x0 + h - wCameraX), row);
            else {
                if (period) {                   /* from pixels that the console shows itself; the tiles do not lie on the same places any more */
                    int from_x = a;
                    while (from_x < 0) from_x += period;
                    while (from_x > 255) from_x -= period;
                    map_x = from_x + h;
                    x0 = a - (map_x & 7);
                    next = x0 + 8;
                    if (a >= 256 && from_x + (next - a) > 256) next = a + 256 - from_x;           /* the picture ends inside a tile: go back by a period */
                }
                unsigned column = (unsigned)map_x >> 3 & 63, at = map + ((unsigned)(row & 31) << 5) + (column & 31);
                if (sc & 1) at += (column & 32) << 5;
                if (sc & 2) at += (unsigned)(row & 32) << (sc & 1 ? 6 : 5);
                entry = vram16(at);
            }
            if (entry < 0) continue;
            unsigned fine = entry & 0x8000 ? 7 - (y & 7) : y & 7, tile = entry & 0x3FF;
            uint16_t plane[4];
            for (int p = 0; p < m.bpp / 2; p++) plane[p] = vram16(chr + tile * 4 * m.bpp + fine + ((unsigned)p << 3));
            uint64_t px = pixels(plane, m.bpp / 2, entry >> 14 & 1);
            if (!px) continue;
            int pal = entry >> 10 & 7, prio = entry & 0x2000 ? m.hi : m.lo;
            for (int x = a; x < next && x < to; x++) {
                int c = (int)(px >> ((x - x0) * 8) & 255);
                if (c) put(&w, x, tile_color(m.bpp, base, pal, c, R(0x30) & 1), prio, flags);
            }
        }
    }
}

static void draw_line(int line, uint32_t *row)  /* the pixels of side[]; row: the one of view_l */
{
    int y = line - 1, mode = R(0x05) & 7;
    for (int s = 0; s < 2; s++) if (side[s].from < side[s].to) {
        size_t at = (size_t)(side[s].from - view_l), many = (size_t)(side[s].to - side[s].from);
        memset(W.flags + at, 0, many); memset(W.sub_prio + at, 0, many); memset(W.sprite_there + at, 0, many);
    }
    int need_sub = R(0x30) & 2;
    cone.now = cone.at[line];
    if (cone.on) {                              /* for a test: is it what the console uses in this line? */
        int x = cone.left ? 255 - R(0x27) : R(0x26), mine = cone.left ? 255 - cone.now : cone.now;
        wide_counts.cone_lines++;
        wide_counts.cone_other += x == 255 ? mine < 253 : x != mine;     /* 255 = no light in the console's picture; made longer it may still be on the last two pixels */
    }
    if (line_sprites(y)) {
        Screens w = screens(4, need_sub);
        if (w.main || w.sub) for (int s = 0; s < 2; s++) for (int x = side[s].from; x < side[s].to; x++) {
            int i = x - view_l;
            if (W.sprite_there[i]) put(&w, x, W.sprite[i], OBJ_PRIO[mode][W.sprite_prio[i]], W.sprite_pal[i] >= 4 && (R(0x31) & 0x10) ? MATHS : 0);
        }
    }
    for (int l = 0; l < 4 && LAYER[mode][l].bpp; l++) draw_layer(l, mode, need_sub, line);
    uint16_t back = color16(0), fixed = (uint16_t)(snes.fixed_r | snes.fixed_g << 5 | snes.fixed_b << 10);
    uint8_t select = R(0x30), op = R(0x31), back_flags = op & 0x20 ? MATHS : 0;
    int with_maths = select >> 6 || ((op & 0x3F) && (select & 0x30) != 0x30);
    const uint8_t *lv = pixel_level[R(0x00) & 15], *in = window_mask(5);
    for (int s = 0; s < 2; s++) for (int x = side[s].from; x < side[s].to; x++) {
        int i = x - view_l;
        if ((x < room_l || x >= room_r) && wide_fault != FAULT_ROOMS) continue;
        if (!(W.flags[i] & PRIO)) { W.main[i] = back; W.flags[i] = back_flags; }
        if (!W.sub_prio[i]) W.sub[i] = back;
        row[i] = rgb32(with_maths ? maths(W.main[i], W.sub[i], W.flags[i], W.sub_prio[i], in[edge(x)], select, op, fixed) : W.main[i], lv);
    }
}
static int can_draw(void) { return has_sides && !(R(0x00) & 0x80) && (R(0x05) & 7) < 2 && (room_l < 0 || room_r > 256); }

void wide_line(int line)
{
    int n = 256 + 2 * wide_extra, first = first_kept(), last = last_kept();
    uint32_t *row = out.px[line - 1];
    if (wide_line_hook) wide_line_hook(line);
    for (int x = 0; x < first - view_l; x++) row[x] = 0xFF000000u;
    for (int x = last - view_l; x < n; x++) row[x] = 0xFF000000u;
    if (!can_draw()) return;
    side[0].from = view_l; side[0].to = first; side[1].from = last; side[1].to = view_r;
    draw_line(line, row);
}

/* for a test: the console's own 256 pixels as this file would draw them, from the level's map. 0 = not in a level */
int wide_redraw(int line, uint32_t *row)
{
    if (!can_draw()) return 0;
    side[0].from = 0; side[0].to = 256; side[1].from = side[1].to = 256;
    in_the_middle = 1;
    draw_line(line, row + view_l);
    in_the_middle = 0;
    return 1;
}

/* for a test: has the console's own map at this pixel not (yet) got what the level's map says? The number of the layer, 0 = it has */
int wide_console_late(int line, int x)
{
    int mode = R(0x05) & 7;
    for (int l = 0; l < 4 && mode < 2 && LAYER[mode][l].bpp; l++) {
        uint8_t sc = R(0x07 + l);
        unsigned map = (sc & 0x7Cu) << 8;
        int help = layer_help(l, map, sc), h = snes.hofs[l], y = (line + snes.vofs[l]) & 0xFFFF, down = (y - wCameraY) & 255, level_y = wCameraY + (down >= 240 ? down - 256 : down), entry;
        if (help == HELP_LEVEL) entry = map_tile(wCameraX + near_to(x, x + h - wCameraX), level_y);
        else if (help == HELP_BACK) entry = back_tile(M16(0xB6) + near_to(x, x + h - M16(0xB8)), level_y);
        else if (help == HELP_STEAM) entry = steam_tile(near_to(x, x + h - wCameraX), y >> 3 & 63);
        else continue;
        unsigned column = (unsigned)(x + h) >> 3 & 63, at = map + ((unsigned)(y >> 3 & 31) << 5) + (column & 31);
        if (sc & 1) at += (column & 32) << 5;
        if (sc & 2) at += (unsigned)(y >> 3 & 32) << (sc & 1 ? 6 : 5);
        if (entry >= 0 && vram16(at) != entry) return l + 1;
    }
    return 0;
}

/* for a test: one layer by itself, without windows; 0x8000 = nothing there. inside: the console's pixels, from its own map; else the ones beside them */
void wide_layer_alone(int l, int line, int inside, uint16_t *color)
{
    int mode = R(0x05) & 7;
    uint8_t keep[4] = {R(0x2C), R(0x2D), R(0x2E), R(0x2F)};
    for (int x = 0; x < 256 + 2 * wide_extra; x++) color[x] = 0x8000;
    if (mode > 1 || !LAYER[mode][l].bpp) return;
    R(0x2C) = (uint8_t)(1 << l); R(0x2D) = R(0x2E) = R(0x2F) = 0;
    if (inside) { side[0].from = 0; side[0].to = 256; side[1].from = side[1].to = 256; as_in_vram = 1; }
    else { side[0].from = view_l; side[0].to = 0; side[1].from = 256; side[1].to = view_r; }
    memset(W.flags, 0, sizeof W.flags);
    draw_layer(l, mode, 0, line);
    as_in_vram = 0;
    R(0x2C) = keep[0]; R(0x2D) = keep[1]; R(0x2E) = keep[2]; R(0x2F) = keep[3];
    for (int x = side[0].from; x < side[1].to; x++) if ((x < side[0].to || x >= side[1].from) && W.flags[x - view_l] & PRIO) color[x - view_l] = W.main[x - view_l];
}
int wide_in_level(void) { return has_sides; }

/* ---- the counters ----
 * They have a place on the screen. When the view is not in the middle they would slide with the console's picture: so they are taken out of it (video_beam.c draws those lines without them)
 * and put where they would be if it were. */
static uint32_t without_fixed[VIDEO_H_LINES][256];
int wide_is_fixed(int sprite) { return wide_extra && has_sides && view_l != -wide_extra && oam_fixed[sprite] && wide_fault != FAULT_FIXED; }
void wide_under_fixed(int line, const uint8_t *there, const uint32_t *without)
{
    fixed_line[line - 1] = 1;
    memcpy(fixed_there[line - 1], there, 256);
    memcpy(without_fixed[line - 1], without, sizeof without_fixed[0]);
}

int wide_lines_left_behind(void)                 /* for a test: lines with a counter of which no pixel was taken along */
{
    int n = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) if (fixed_line[y] && !memchr(fixed_there[y], 1, 256)) n++;
    return n;
}
int wide_middle_differs(int *moved)             /* for a test: pixels of the console's picture that are not in the wide one; moved: those a counter was at or is at now, not compared */
{
    const VideoPicture *p = video_picture();
    int left = -view_l, first = first_kept(), last = last_kept(), differ = 0;
    const WidePicture *w = wide_picture();
    *moved = 0;
    if (p->w == 512) { for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < 512; x++) differ += w->px[y][2 * left + x] != p->px[y][x]; return differ; }
    for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = first; x < last; x++) {
        int from = x + left - wide_extra;       /* the counter's pixel that would stand here now */
        if (fixed_line[y] && (fixed_there[y][x] || (from >= 0 && from < 256 && fixed_there[y][from]))) ++*moved;
        else differ += w->px[y][left + x] != p->px[y][x];
    }
    return differ;
}

/* for a test: is this pixel of the window one of a counter that was taken along? */
int wide_counter_at(int y, int x) { x -= wide_extra; return x >= 0 && x < 256 && fixed_line[y] && fixed_there[y][x]; }

const WidePicture *wide_picture(void)
{
    const VideoPicture *p = video_picture();
    int n = 256 + 2 * wide_extra, left = -view_l, first = first_kept(), last = last_kept();
    out.w = n; out.left = left;
    if (p->w == 512) {                          /* title screens only: no sides there */
        out.w = 2 * n;
        for (int y = 0; y < VIDEO_H_LINES; y++) {
            for (int x = 0; x < 2 * n; x++) out.px[y][x] = 0xFF000000u;
            memcpy(out.px[y] + 2 * left, p->px[y], 512 * sizeof(uint32_t));
        }
        return &out;
    }
    for (int y = 0; y < VIDEO_H_LINES; y++) {
        uint32_t *row = out.px[y];
        memcpy(row + left + first, p->px[y] + first, (size_t)(last - first) * sizeof(uint32_t));
        if (wide_fault == FAULT_MIDDLE && y == 100) row[left + 100] ^= 0x10;
        if (!fixed_line[y]) continue;
        for (int x = first; x < last; x++) if (fixed_there[y][x]) row[left + x] = without_fixed[y][x];
        for (int x = 0; x < 256; x++) if (fixed_there[y][x]) row[wide_extra + x] = p->px[y][x];
    }
    return &out;
}

int wide_write_ppm(const char *path)
{
    const WidePicture *p = wide_picture();
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    static uint8_t bytes[VIDEO_H_LINES * WIDE_ROW * 3];
    uint8_t *o = bytes;
    for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < p->w; x++) {
        uint32_t c = p->px[y][x];
        *o++ = c >> 16 & 255; *o++ = c >> 8 & 255; *o++ = c & 255;
    }
    fprintf(f, "P6 %d %d 255\n", p->w, VIDEO_H_LINES);
    int ok = fwrite(bytes, 1, (size_t)(o - bytes), f) == (size_t)(o - bytes);
    return fclose(f) == 0 && ok;
}
