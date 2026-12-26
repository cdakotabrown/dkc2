/* The wide view: which memory belongs to the picture on the screen, where the view lies, and the pixels beside, above and below the console's 256 x 224. See video_wide.h, docs/wide.md. */
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "video_wide_in.h"
#include "early.h"
#include "video_pixel.h"

int wide_extra, wide_x, wide_y, wide_fault, wide_mark_all;
WideCounts wide_counts;
static WidePicture out;

/* ---- the frames ----
 * The game computes a frame while the picture of the one before is drawn, and vblank sends the result to the picture chip. So what is drawn belongs to the memory as the last logic
 * frame left it that was over when vblank began. That memory is copied when the frame's logic is over; at most one copy waits. */
enum { RAM = 0x20000 };
static struct {
    uint8_t ram[3][RAM];
    int shown, waiting, turns;                  /* copies: the one on the screen, the next one (-1 = none), how many pictures begin without it */
    int have, view_ready, view_level, left, top; /* there is one; the view has a place in this level; where */
} S = {.waiting = -1}, kept;
const uint8_t *wide_ram = S.ram[0];

int view_l, view_r = 256, view_t, view_b = VIDEO_H_LINES, room_l, room_r = 256, room_t, room_b = VIDEO_H_LINES;
int hud_l, hud_r = 256, hud_t, hud_b = VIDEO_H_LINES;
static int has_sides, hud_ready, kept_view[14];
static uint8_t fixed_there[VIDEO_H_LINES][256], fixed_here[VIDEO_H_LINES][256], fixed_line[VIDEO_H_LINES];     /* where counters are in the console's picture and in the view, see below */
static uint8_t fixed_beside[ALL_LINES][WIDE_ROW / 2];           /* and beside, above and below the console's picture; by ROW, x from the view's left edge */
static uint8_t fixed_put[129];                  /* by 1 + number: it has a pixel somewhere in the view, seen or behind another one */
static int any_beside;

static struct { int on, left, now; int at[ALL_LINES + 1]; } cone, kept_cone;         /* the lantern's light: for each line (ROW) x from which on there is light, or, to the left, up to which */
static struct { int period[2], known[2], allowed[2], good[2], bad[2], last; } edges, kept_edges;       /* the upper and the lower edge of the console's picture: do its lines repeat there? See effects_limit() */
static void edges_restart(void) { memset(&edges, 0, sizeof edges); }
/* backdrops for a wider camera, see below */
enum { BACK_LINES = VIDEO_H_LINES + 1, BACK_ENOUGH = 12 };
static struct {
    double c[3][BACK_LINES], sy[3][BACK_LINES], sxy[3][BACK_LINES], n, sx, sxx;       /* for each layer and line: how far back it is drawn; the pairs (camera's step, scroll's step) */
    int16_t prev[3][BACK_LINES], px[3][BACK_LINES];
    uint8_t sc[3][BACK_LINES];                 /* the layer's map in that line, when it was last drawn */
    int o, camera, level, ready, first, d_o, dx, lines_done;
    unsigned serial, at[BACK_LINES];           /* a picture's view is placed (serial); each line takes what has changed once */
} back, kept_back;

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
    if (any_beside) { memset(fixed_beside, 0, sizeof fixed_beside); any_beside = 0; }
    memset(fixed_put, 0, sizeof fixed_put);
    if (S.waiting >= 0) { if (S.turns) S.turns--; else show_waiting(); }
    find_cone();
}
void wide_restart(void)
{
    things_restart(); edges_restart(); back.ready = 0;
    S.view_ready = hud_ready = 0;
    S.waiting = -1;
    if (!wide_extra) return;
    wide_logic_done();                          /* the state was taken when a frame's logic was over */
    if (S.turns) { memcpy(S.ram[S.shown], snes.wram, RAM); S.have = 1; place_view(); things_frame(); }      /* the picture that comes first is one frame older; its memory is not in the state */
}
void wide_set_view(int extra_x, int extra_y)
{
    if (extra_x == wide_x && extra_y == wide_y) return;
    wide_x = extra_x; wide_y = extra_y;
    wide_extra = extra_x ? extra_x : extra_y ? 1 : 0;           /* (early.c and main.c only ask whether it is 0) */
    things_restart(); edges_restart(); back.ready = 0;
    S.have = S.view_ready = has_sides = 0;
    S.waiting = -1;
    view_l = -extra_x; view_r = 256 + extra_x; room_l = 0; room_r = 256;
    view_t = -extra_y; view_b = VIDEO_H_LINES + extra_y; room_t = 0; room_b = VIDEO_H_LINES;
    hud_l = hud_t = 0; hud_r = 256; hud_b = VIDEO_H_LINES; hud_ready = 0;
    memset(fixed_line, 0, sizeof fixed_line);
}
void wide_set(int extra) { wide_set_view(extra, wide_y); }
/* The view a little larger or smaller, in a level, without forgetting anything ("Zoom out" that follows the room changes the size picture by picture): the console's picture keeps
 * its place against the view's middle, the counters walk to their new corners. From off or to off, and outside levels, it is wide_set_view(). */
void wide_resize(int extra_x, int extra_y)
{
    if (extra_x == wide_x && extra_y == wide_y) return;
    if (!wide_extra || !(extra_x || extra_y) || !has_sides || !S.view_ready) { wide_set_view(extra_x, extra_y); return; }
    S.left -= extra_x - wide_x; S.top -= extra_y - wide_y;
    wide_x = extra_x; wide_y = extra_y;
    wide_extra = extra_x ? extra_x : 1;
    S.left = S.left > 0 ? 0 : S.left < -2 * wide_x ? -2 * wide_x : S.left;      /* the console's picture stays inside the view */
    S.top = S.top > 0 ? 0 : S.top < -2 * wide_y ? -2 * wide_y : S.top;
    view_l = S.left; view_r = view_l + 256 + 2 * wide_x; view_t = S.top; view_b = view_t + VIDEO_H_LINES + 2 * wide_y;
}

/* A picture of the time to come: its frames may be noted, then everything is as before */
void wide_keep(void)
{
    if (!wide_extra) return;
    kept = S;
    kept_cone = cone; kept_edges = edges; kept_back = back;
    things_keep();
    memcpy(kept_view, (int[14]){view_l, view_r, room_l, room_r, has_sides, hud_l, hud_r, hud_t, hud_b, hud_ready, view_t, view_b, room_t, room_b}, sizeof kept_view);
}
void wide_put_back(void)
{
    if (!wide_extra) return;
    S = kept;
    cone = kept_cone; edges = kept_edges;
    if (!early_running) back = kept_back;
    /* (`back` stays after a picture ahead of time: with "less button delay" the picture ahead of time is the only one drawn of its frame, so what it noted about the backdrops is what there is. Where the
     * frame then comes out otherwise, the next picture's step is taken from what was seen here: the sum is the same) */
    things_put_back();
    view_l = kept_view[0]; view_r = kept_view[1]; room_l = kept_view[2]; room_r = kept_view[3]; has_sides = kept_view[4];
    hud_l = kept_view[5]; hud_r = kept_view[6]; hud_t = kept_view[7]; hud_b = kept_view[8]; hud_ready = kept_view[9];
    view_t = kept_view[10]; view_b = kept_view[11]; room_t = kept_view[12]; room_b = kept_view[13];
    wide_ram = S.ram[S.shown];
}

/* ---- where the view lies ----
 * The camera is kept in rooms (c/map_camera.c): lists of left, right, top, bottom, kind from $7E8D28 on, the present one in $0ABC, the last one in $0ABA. The view shows this room and the
 * ones that go on beside, above and below it, and stops at their edges. */
enum { LEFT = 0x8D28, RIGHT = 0x8E28, TOP = 0x8F28, BOTTOM = 0x9028, KIND = 0x9128, SHARED_LINES = 56, SHARED_COLUMNS = 64, STEP = 3 };
static int shared(int a, int b, int from, int to) { return (b < to ? b : to) - (a > from ? a : from); }
static void find_room(void)
{
    int last = M16(0x0ABA), room = M16(0x0ABC), top = wCameraY, left = wCameraX;
    if (!last || !room || last > 0xFE || room > last) { room_l = 0x100; room_r = M16(0x0AFC) + 0x100; room_t = top; room_b = top + VIDEO_H_LINES; }      /* (no rooms: how high the level is is not known here) */
    else {
        room_l = M16(LEFT + room); room_r = M16(RIGHT + room); room_t = M16(TOP + room); room_b = M16(BOTTOM + room);
        for (int more = 1; more; ) {
            more = 0;
            for (int o = 2; o <= last; o += 2) {
                if (M16(KIND + o) & 0xA0) continue;
                int l = M16(LEFT + o), r = M16(RIGHT + o), t = M16(TOP + o), b = M16(BOTTOM + o);
                if (shared(t, b, top, top + VIDEO_H_LINES) >= SHARED_LINES) {           /* beside the picture */
                    if (l < room_l && r >= room_l) { room_l = l; more = 1; }
                    if (r > room_r && l <= room_r) { room_r = r; more = 1; }
                }
                if (wide_y && shared(l, r, left, left + 256) >= SHARED_COLUMNS) {       /* above or below it */
                    if (t < room_t && b >= room_t) { room_t = t; more = 1; }
                    if (b > room_b && t <= room_b) { room_b = b; more = 1; }
                }
            }
        }
    }
    room_l -= left; room_r -= left; room_t -= top; room_b -= top;
    if (room_l > 0) room_l = 0;
    if (room_r < 256) room_r = 256;
    if (room_t > 0) room_t = 0;
    if (room_b < VIDEO_H_LINES) room_b = VIDEO_H_LINES;
}
/* The edges the counters keep to: what is shown, the view cut at the room. Where there are no sides it is the console's picture */
static int towards(int now, int want) { return !hud_ready || abs(want - now) <= STEP ? want : now + (want > now ? STEP : -STEP); }
static void place_hud(void)
{
    int l = 0, r = 256, t = 0, b = VIDEO_H_LINES;
    if (has_sides) { l = view_l > room_l ? view_l : room_l; r = view_r < room_r ? view_r : room_r; t = view_t > room_t ? view_t : room_t; b = view_b < room_b ? view_b : room_b; }
    if (!has_sides) hud_ready = 0;
    hud_l = towards(hud_l, l); hud_r = towards(hud_r, r); hud_t = towards(hud_t, t); hud_b = towards(hud_b, b);
    if (hud_l < view_l) hud_l = view_l;         /* never outside the view (it can come to a room's edge faster than they follow) */
    if (hud_r > view_r) hud_r = view_r;
    if (hud_t < view_t) hud_t = view_t;
    if (hud_b > view_b) hud_b = view_b;
    hud_ready = has_sides;
}
/* one direction: the view is `size` long with `extra` more at each end of the console's `own`; the room goes from a to b. Where does the view begin? */
/* The console's picture stands in the middle of the view. Until 2026-12-25 the view went on at the other side where a room ended (wide_shift = 1, kept for a test): then the
 * console's picture, and with it every backdrop, moved through the window while the level stood still in it. Measured in level 3 at +71 (WIDE_MOVES): 19 pictures in which the
 * backdrops slid, 71 pixels in all, up to 6 a picture; 0 with the picture in the middle. A backdrop's place follows the camera; the view must not move it. */
int wide_shift;                                 /* 0: the picture in the middle, black beyond a room. 1: as it was (a test). 2: the view stops at a room's left and right end, and
                                                 * the backdrops are drawn as a console with a wider picture would have them (below, "backdrops for a wider camera").
                                                 * 3: as 2, and it stops at a room's upper and lower end as well, as it was (there the backdrops go with the view) */
static int place_one(int extra, int own, int a, int b, unsigned long *small, int slides)
{
    int size = own + 2 * extra, want = -extra;
    if (b - a < size) ++*small;
    if (!slides) return want;       /* the console's picture stands in the middle of the view, always; where the room ends inside the view, the rest is black */
    if (b - a < size) want = (a + b - size) / 2;                        /* in the middle of the room, with black at both ends */
    else if (want < a) want = a;
    else if (want + size > b) want = b - size;
    return want > 0 ? 0 : want < -2 * extra ? -2 * extra : want;
}
static void effects_limit(void);
static int zoom_w, zoom_h, zoom_level = -1;
/* for "Zoom out" that follows the room: how wide and high the room is that the camera is in (with the rooms that go on beside, above and below it). 0 = not known now */
int wide_zoom_room(int *w, int *h) { *w = zoom_w; *h = zoom_h; return has_sides && S.view_ready && zoom_level == M16(0xD3); }

/* ---- backdrops for a wider camera (wide_shift == 2) ----
 * Where a room ends the view stops there, so the console's picture does not stand in the middle of the view: o pixels right of it (o = S.left + wide_x, from -wide_x to wide_x).
 * A console with a picture as wide as the view would have its camera o pixels further right than the game's. The level's own layers come from the level's map and are right as they
 * are. A backdrop (a layer drawn from the picture chip's own map, HELP_NONE) follows the camera by a factor f of its own, mostly less than 1: for the wider console it would
 * stand f * o further on, while in the view it is taken along by the whole o. So it is drawn (1 - f) * o pixels back: scroll - c, with c summed up picture by picture:
 * c += (1 - f) * (what o changed by). Then walking towards a room's end, where the view stands still, the backdrop stands still, too, and when the view slides on into another room
 * the backdrop moves by f of that. The console's own 256 pixels of such a line are drawn anew here, too (they are no longer the console's picture; this file draws them as the
 * console does: "REDRAWN ... 0 differ", docs/wide.md).
 * f is not in any table: it is measured, for each layer and line, from how the scroll went with the camera so far (a line through the pairs, so that a layer that also moves by
 * itself or waves is told apart); until twelve pictures are there, from the last picture alone, and 1 (nothing changes) while the camera stands. */
static int back_line, whole_line;               /* the line whose values a line is drawn with; the console's own pixels are drawn here, too */
static uint8_t middle_own[VIDEO_H_LINES];       /* this line of the console's picture was drawn here: wide_picture() leaves it */
static int back_kind(void)                      /* not where a backdrop is the room in perspective (hold, castle: its tiles are folded by a period, video_wide_map.c) or the lantern's light */
{
    int p = wUploadProgram;
    return p != HOLD && p != HOLD_LAMP && p != HOLD_HOT && p != CASTLE && p != CASTLE_ACID;
}
static int back_on(void) { return wide_shift >= 2 && has_sides && back_kind(); }
static void back_placed(void)                   /* place_view(), in a level: a picture's view is known */
{
    int o = S.left + wide_x, level = M16(0xD3);
    if (back.ready && back.level == level) {
        if (back.lines_done) back.d_o = back.dx = 0;            /* (placed twice before a line was drawn: both steps count) */
        back.d_o += o - back.o; back.dx += (int16_t)(wCameraX - back.camera); back.first = 0;
    } else { memset(&back, 0, sizeof back); back.first = 1; }
    back.o = o; back.camera = wCameraX; back.level = level; back.ready = 1;
    back.serial++; back.lines_done = 0;
}
unsigned long wide_torn;                        /* for a test, see back_values() */
static double back_factor(int l, int line, int dh)
{
    double den = back.n * back.sxx - back.sx * back.sx, f;
    if (back.n >= BACK_ENOUGH && den >= 16 * back.n) f = (back.n * back.sxy[l][line] - back.sx * back.sy[l][line]) / den;
    else if (back.dx) f = (double)dh / back.dx;
    else f = 1;
    return f < 0 ? 0 : f > 1 ? 1 : f;           /* (a layer in front of the level, the swamp's at 2, the honey at 5/4, goes with the view: tried up to 2.5, the honey's waves then stepped by up to 13 pixels) */
}
/* Each line has its own sum, because a backdrop can follow the camera line by line (the sea in perspective). But a line belongs to what it shows: where a layer changes its map from
 * one line on (the lava cave: at the lake's edge, which goes up and down with the camera), a line that now shows the other map takes over the sum of the nearest line that shows that
 * map already. (Until this was done the rocks of the lava cave were torn along a line: the user's picture of 2026-12-25.) */
static int back_takes_over(int l, int line, uint8_t sc)         /* 1: from a line above, which has this picture's step already */
{
    for (int d = 1; d < BACK_LINES; d++) {
        int up = line - d, down = line + d;
        if (up >= 1 && back.sc[l][up] == sc) { back.c[l][line] = back.c[l][up]; back.sy[l][line] = back.sy[l][up]; back.sxy[l][line] = back.sxy[l][up]; return 1; }
        if (down < BACK_LINES && back.sc[l][down] == sc) { back.c[l][line] = back.c[l][down]; back.sy[l][line] = back.sy[l][down]; back.sxy[l][line] = back.sxy[l][down]; return 0; }
    }
    return 0;
}
static int back_shift(int l)                    /* by how many pixels layer l is drawn back in the line being drawn */
{
    uint8_t sc = R(0x07 + l);
    return back_on() && back.ready && back_line >= 1 && back_line <= VIDEO_H_LINES && layer_help(l, (sc & 0x7Cu) << 8, sc) == HELP_NONE && wide_fault != FAULT_FOLLOW ? back.px[l][back_line] : 0;
}
static void back_values(int line)               /* wide_line(): the line's scrolls are known */
{
    if (!back_on() || !back.ready || back.at[line] == back.serial) return;
    if (!back.lines_done && !back.first && abs(back.dx) <= 16) { back.n++; back.sx += back.dx; back.sxx += (double)back.dx * back.dx; }
    for (int l = 0; l < 3; l++) {
        int h = snes.hofs[l] & 0x3FF, stepped = 0;
        uint8_t sc = R(0x07 + l);
        if (!back.first && sc != back.sc[l][line] && wide_fault != FAULT_TORN) stepped = back_takes_over(l, line, sc);
        else if (!back.first) {
            int dh = ((h - back.prev[l][line] + 512) & 1023) - 512;
            dh = dh > 24 ? 24 : dh < -24 ? -24 : dh;
            if (abs(back.dx) <= 16) { back.sy[l][line] += dh; back.sxy[l][line] += (double)back.dx * dh; }
            if (back.d_o) back.c[l][line] += (1 - back_factor(l, line, dh)) * back.d_o;
            stepped = 1;
        }
        if (!stepped && !back.first && back.d_o) back.c[l][line] += (1 - back_factor(l, line, 0)) * back.d_o;
        back.prev[l][line] = (int16_t)h; back.sc[l][line] = sc;
        /* and lines that the console draws with the same map and the same scroll are one piece: they share the upper line's sum (a band's edge can go up and down with the camera
         * without the map changing: the deck's sky and sea) */
        if (line > 1 && back.at[line - 1] == back.serial && back.sc[l][line - 1] == sc && back.prev[l][line - 1] == h && wide_fault != FAULT_TORN) {
            back.c[l][line] = back.c[l][line - 1]; back.sy[l][line] = back.sy[l][line - 1]; back.sxy[l][line] = back.sxy[l][line - 1];
        }
        back.px[l][line] = (int16_t)lround(back.c[l][line]);
        /* for a test: two lines that the console draws with the same map and the same scroll are one piece of backdrop: drawn back by amounts that differ, it is torn */
        if (line > 1 && back.at[line - 1] == back.serial && back.sc[l][line - 1] == sc && back.prev[l][line - 1] == h && abs(back.px[l][line] - back.px[l][line - 1]) > 1
            && layer_help(l, (sc & 0x7Cu) << 8, sc) == HELP_NONE) wide_torn++;
    }
    back.at[line] = back.serial; back.lines_done++;
    if (line == 100 && wide_whole == 3) printf("BACK %lu early %d serial %u o %d d_o %d dx %d c %.2f %.2f %.2f h %d %d %d\n", snes.frame, early_running, back.serial, back.o, back.d_o, back.dx,
                                               back.c[0][line], back.c[1][line], back.c[2][line], snes.hofs[0], snes.hofs[1], snes.hofs[2]);
}
int wide_whole;                                 /* for a test: every line of the console's picture is drawn here, as the lines with a backdrop that stands elsewhere are */
static int back_moves(int line) { back_line = line; return (wide_whole && has_sides && wUploadProgram != HOLD_LAMP) || back_shift(0) || back_shift(1) || back_shift(2); }
double wide_back_c(int l, int line) { return back.c[l][line]; }         /* for a test */

static void place_view(void)
{
    enum { LEVEL_FRAME = 0x8819, WAITS_ON_CARD = 0x8CC9, NO_MAP = 4 };        /* the card "Find the token" before a bonus room: the level's variables are there already */
    has_sides = S.have && M16(0x24) == LEVEL_FRAME && M16(0x20) != WAITS_ON_CARD && !(wStageFlags & NO_MAP) && wCameraX;
    if (!has_sides) { back.ready = 0; S.left = -wide_x; S.top = -wide_y; S.view_ready = 0; room_l = room_t = 0; room_r = 256; room_b = VIDEO_H_LINES; }
    else {
        if (!S.view_ready || S.view_level != M16(0xD3)) edges_restart();
        find_room();
        zoom_w = room_r - room_l; zoom_h = room_b - room_t; zoom_level = M16(0xD3);
        if (!wide_y) {                          /* (find_room() looks above and below only for a view that is higher) */
            int l = room_l, r = room_r, t = room_t, b = room_b;
            wide_y = 1; find_room(); wide_y = 0;
            zoom_h = room_b - room_t; room_l = l; room_r = r; room_t = t; room_b = b;
        }
        effects_limit();
        int want = place_one(wide_x, 256, room_l, room_r, &wide_counts.narrow, wide_shift == 1 || (wide_shift >= 2 && back_kind())), want_top = place_one(wide_y, VIDEO_H_LINES, room_t, room_b, &wide_counts.low, wide_shift == 1 || wide_shift == 3);
        int way = want - S.left, down = want_top - S.top, slides = S.view_ready && S.view_level == M16(0xD3);
        if (slides && abs(way) > 2 * STEP) { S.left += way > 0 ? STEP : -STEP; wide_counts.slides++; }   /* another room: not at once */
        else S.left = want;
        if (slides && abs(down) > 2 * STEP) { S.top += down > 0 ? STEP : -STEP; wide_counts.slides++; }
        else S.top = want_top;
        S.view_ready = 1; S.view_level = M16(0xD3);
        back_placed();
        if (room_l < 0 || room_r > 256) wide_counts.wide++;
        if (wide_y && (room_t < 0 || room_b > VIDEO_H_LINES)) wide_counts.tall++;
        if (S.left != -wide_x) wide_counts.shifted++;
        wide_counts.frames++;
    }
    view_l = S.left; view_r = view_l + 256 + 2 * wide_x;
    view_t = S.top; view_b = view_t + VIDEO_H_LINES + 2 * wide_y;
    place_hud();
}

/* ---- what a level's effects allow above and below ----
 * Lines above the first and below the last have no values of their own: what the game changes from line to line (HDMA) ends with the console's picture, and its backdrops are maps of 256
 * lines of which the console shows 224. So the view grows up and down only in the kinds of levels whose backdrops repeat downward (the levels that go up and down are among them), and
 * there only at an edge of the picture where the values of the lines repeat: then the lines beyond are drawn with the values of the line one or more periods away (the honey's waves
 * repeat after 32 lines, the mine's mist after 128; where nothing changes the period is 1). docs/wide.md, "Above and below". */
enum { GROWS_NOT, GROWS, GROWS_IN_AIR };
static int grows(void)
{
    switch (wUploadProgram) {
    case HIVE: case MASTS_RAIN: case MINE: case MINE_MIST: case BRAMBLES: case BRAMBLES_WIND: case ICE_CAVE: return GROWS;
    case JUNGLE: return GROWS;                 /* since 2026-12-25 night: the survey of the kinds that did not grow (docs/wide.md): its held-out lines 0 of 19464192 pixels differ, and the pictures look whole */
    case MASTS_WATER: case ICE_WATER: return GROWS_IN_AIR;          /* water: not under it (ripples), and not into its surface */
    default: return GROWS_NOT;                  /* (MASTS_CLOUDS: the console never shows 32 of the 256 rows of the two cloud layers, which do not move up or down) */
    }
}
typedef struct { uint8_t reg[0x34], fixed[3], drawn; uint16_t hofs[4], vofs[4], back; } LineValues;
static LineValues values[VIDEO_H_LINES + 1];
enum { UPPER, LOWER, LONGEST_PERIOD = 128, SHORTEST_PROOF = 64, LEAST_PROOF = 48, GOOD_PICTURES = 12, BAD_PICTURES = 2 };
static int same_values(const LineValues *a, const LineValues *b, int water)
{
    static const uint8_t regs[] = {0x00, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31};
    for (unsigned i = 0; i < sizeof regs; i++) if (a->reg[regs[i]] != b->reg[regs[i]]) return 0;
    if (a->back != b->back || memcmp(a->fixed, b->fixed, 3) || !a->drawn || !b->drawn) return 0;
    for (int l = 0; l < 3; l++) {
        if (!((a->reg[0x2C] | a->reg[0x2D]) >> l & 1) || (water && l == 2)) continue;      /* (the water's texture is not drawn beyond the picture) */
        if (a->hofs[l] != b->hofs[l] || a->vofs[l] != b->vofs[l]) return 0;
    }
    return 1;
}
/* lo, hi: the picture's first and last line, 1 and 224 (a test takes fewer: hold_out()) */
static int period_at(int edge, int water, int lo, int hi)       /* 0 = the lines at this edge do not repeat */
{
    for (int p = 1; p <= LONGEST_PERIOD && p < hi - lo + 1; p++) {
        int proof = p < SHORTEST_PROOF ? SHORTEST_PROOF : p, same = 1;
        if (proof > hi - lo + 1 - p) proof = hi - lo + 1 - p;              /* (the mist of the mine repeats after 128 lines: 96 are there to prove it) */
        if (proof < LEAST_PROOF) break;                                    /* (only in the test with fewer lines: 23 lines once "proved" a period of 121 there) */
        for (int i = 0; i < proof && same; i++) same = edge == UPPER ? same_values(&values[lo + i], &values[lo + i + p], water) : same_values(&values[hi - i], &values[hi - i - p], water);
        if (same) return p;
    }
    return 0;
}
/* The game's tables for the lines can end a line early: then the last line keeps the values of the one before it. Seen in the hive: the honey moves layer 1 up and down by a line every
 * 2 lines, 32 lines a wave, and when a step falls on line 224 it is not taken (frame 1487 of level 2's tour: 220: $175, 222: $176, and 224 has $176, where 192 has $177).
 * Then the lines below go on from line 223. */
static int last_apart(int water)
{
    return wide_fault != FAULT_PERIOD && !period_at(LOWER, water, 1, VIDEO_H_LINES) && period_at(LOWER, water, 1, VIDEO_H_LINES - 1);
}
static void find_periods(void)                  /* when the console's last line is drawn */
{
    int water = grows() == GROWS_IN_AIR;
    for (int e = 0; e < 2; e++) {
        edges.period[e] = wide_fault == FAULT_PERIOD ? 1 : period_at(e, water, 1, VIDEO_H_LINES);
        if (e == LOWER) {                       /* the last line can stand apart: see last_apart() */
            edges.last = VIDEO_H_LINES;
            if (last_apart(water)) { edges.last = VIDEO_H_LINES - 1; edges.period[e] = period_at(e, water, 1, VIDEO_H_LINES - 1); }
        }
        if (edges.period[e]) { edges.bad[e] = 0; if (!edges.known[e] || ++edges.good[e] >= GOOD_PICTURES) edges.allowed[e] = 1; }
        else { edges.good[e] = 0; if (!edges.known[e] || ++edges.bad[e] >= BAD_PICTURES) edges.allowed[e] = 0; }
        edges.known[e] = 1;
    }
}
enum { NO_WATER = 0x7FFF };
static int water_first(void)                    /* the first line of the picture's that has the water or its surface in it (it can lie above or below the picture) */
{
    enum { WATER_Y = 0x0D4E, EYE = 0x78 };      /* c/scene_water.c, set_water_lines(): the surface is a floor in perspective between two edges */
    int water = (int16_t)M16(WATER_Y);
    if (grows() != GROWS_IN_AIR || water < 0 || wide_fault == FAULT_WATER) return NO_WATER;
    int line = water - wCameraY, from_eye = line - EYE, near_edge = (from_eye >> 2) + from_eye + EYE, far_edge = (from_eye >> 2) + EYE;
    int first = line < near_edge ? line : near_edge;
    return far_edge < first ? far_edge : first;
}
static void effects_limit(void)
{
    int kind = grows(), t = room_t, b = room_b;
    if (!wide_y) return;
    if (kind == GROWS_NOT && wide_fault != FAULT_GROWS) { room_t = 0; room_b = VIDEO_H_LINES; }
    else {
        if (edges.known[UPPER] && !edges.allowed[UPPER] && wide_fault != FAULT_PERIOD) room_t = 0;
        if (edges.known[LOWER] && !edges.allowed[LOWER] && wide_fault != FAULT_PERIOD) room_b = VIDEO_H_LINES;
        int first = water_first();
        if (first != NO_WATER) {
            if (first <= 0) { room_t = 0; room_b = VIDEO_H_LINES; }                 /* the picture's first line is in the water or in its surface */
            else if (first - 1 < room_b) room_b = first - 1 < VIDEO_H_LINES ? VIDEO_H_LINES : first - 1;
        }
    }
    if (room_t != t || room_b != b) wide_counts.held++;
}
/* the line lo to hi whose values line y + 1 (above lo or below hi) is drawn with: the one a whole number of periods away, as near as there is one */
static int source_line(int y, int lo, int hi, int period_above, int period_below)
{
    if (y + 1 < lo) { int p = period_above ? period_above : 1; return lo + (wide_fault == FAULT_SOURCE) + (((y + 1 - lo) % p) + p) % p; }
    int p = period_below ? period_below : 1;
    return hi - p + 1 + (y - hi) % p - (wide_fault == FAULT_SOURCE);
}
static int beyond_source(int y) { return source_line(y, 1, edges.last ? edges.last : VIDEO_H_LINES, edges.period[UPPER], edges.period[LOWER]); }
/* What "Zoom out" goes by. From the game's memory as it is now and not from what the view has noted: wide_set_view() forgets that, and the answer decides the view's size. Water kinds
 * (GROWS_IN_AIR) count as not growing: under water the view would stand with black above and below. */
int wide_zoom_kind(void)
{
    const uint8_t *before = wide_ram;
    wide_ram = snes.wram;
    int in = M16(0x24) == 0x8819 && M16(0x20) != 0x8CC9 && !(wStageFlags & 4) && wCameraX, kind = in ? grows() == GROWS ? 2 : 1 : 0;
    wide_ram = before;
    return kind;
}
void wide_corners(int y, int *l, int *r) { (void)y; *l = room_l; *r = room_r; }
int wide_can_grow(int *up, int *down) { *up = -room_t; *down = room_b - VIDEO_H_LINES; return has_sides; }

/* ---- a line ----
 * As draw_pixels() in video_beam.c, for the pixels from view_l to -1 and from 256 to view_r - 1. The registers are the ones of the whole line: the game's HDMA writes after its last pixel. */
enum { WIDEST = 256 + 2 * WIDE_MOST };
static struct { uint16_t main[WIDEST], sub[WIDEST]; uint8_t flags[WIDEST], sub_prio[WIDEST]; uint16_t sprite[WIDEST]; uint8_t sprite_prio[WIDEST], sprite_pal[WIDEST], sprite_there[WIDEST]; } W;
static struct { int from, to; } side[2];        /* x in the console's picture */

/* ---- windows ----
 * A window that reaches the picture's edge goes on beside it. But the lantern's light (set_lantern(), c/scene_effects.c) is a cone with slanting edges, of which the console only knows where
 * they are inside its picture: they are made longer here. The console leaves column 255 dark, and column 0 if the light goes to the left: seen as lines here, so these are drawn anew. */
static int in_the_middle;                      /* for a test: the console's own pixels are being drawn */
static int beyond_now;                         /* a line above or below the console's picture is being drawn */
static int only_counters;                      /* and it lies outside the room: black, but a counter on its way stands there */
enum { INSIDE = 256, OUTSIDE = 257, MASK = 258 };              /* what a window hides: for x 0 to 255, and for the cone beside the picture */
INLINE int edge(int x)
{
    if (in_the_middle || (!beyond_now && ((x > 0 && x < 255) || (whole_line && x >= 0 && x <= 255)))) return x;
    if (cone.on) return (cone.left ? x <= cone.now : x >= cone.now) ? INSIDE : OUTSIDE;
    return x <= 0 ? 1 : x >= 255 ? 254 : x;
}
static int room_is_larger(void) { return room_l < 0 || room_r > 256 || room_t < 0 || room_b > VIDEO_H_LINES; }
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
    for (int line = 1; line <= VIDEO_H_LINES; line++) cone.at[ROW(line)] = cone.left ? 255 - d[line] : d[line];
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
        int id = in_the_middle ? 0 : wide_is_fixed(i), dx = id ? oam_dx[i] : 0;         /* a counter: where it stands in the view */
        int inside = y >= 0 && y < VIDEO_H_LINES && !in_the_middle && !whole_line;      /* a line of the console's picture: only what lies beside it is wanted */
        int own_line = y >= 0 && y < VIDEO_H_LINES;
        if (!id && !(high & 1) && snes.oam[i * 4] <= 192 && inside) continue;
        if (only_counters && !id) continue;
        Obj o = obj_at(i);
        if (!inside && !in_the_middle && !(whole_line && own_line) && !id && (o.y >= 0xE0 && (o.y < 0xF0 || !oam_real[i]))) continue;      /* above or below: only what the game has put there to be seen */
        int row = id ? y - oam_dy[i] - (o.y >= 0xE0 ? o.y - 256 : o.y) : inside || in_the_middle || (whole_line && own_line) ? (uint8_t)(y - o.y) : y - (o.y >= 0xF0 ? o.y - 256 : o.y), x0 = ((o.x & 511) >= 400 ? (o.x & 511) - 512 : o.x & 511) + dx;
        if (row < 0 || row >= o.h || (x0 >= 0 && x0 + o.w <= 256 && inside)) continue;
        uint8_t attr = snes.oam[i * 4 + 3];
        if (attr & 0x80) row = o.h - 1 - row;
        for (int k = 0; k < o.w; k += 8) {
            if (x0 + k + 8 <= view_l || x0 + k >= view_r || (x0 + k >= 0 && x0 + k < 248 && inside)) continue;
            int column = attr & 0x40 ? (o.w - 1 - k) >> 3 : k >> 3;
            unsigned tile = (((unsigned)(snes.oam[i * 4 + 2] >> 4) + (unsigned)(row >> 3)) << 4 & 0xF0) | ((snes.oam[i * 4 + 2] + (unsigned)column) & 15);
            unsigned a = ((R(0x01) & 7u) << 13) + (tile << 4) + ((attr & 1) ? ((R(0x01) >> 3 & 3u) + 1) << 12 : 0) + (unsigned)(row & 7);
            uint16_t plane[2] = {vram16(a), vram16(a + 8)};
            uint64_t px = pixels(plane, 2, attr >> 6 & 1);
            for (int x = x0 + k; px; px >>= 8, x++)
                if ((px & 255) && is_beside(x)) {
                    if (id) fixed_put[id] = 1;
                    if (id && !W.sprite_there[x - view_l]) { fixed_beside[ROW(y)][x - view_l] = (uint8_t)id; any_beside = 1; }
                    sprite_pixel(x, color16(128u + (attr >> 1 & 7) * 16u + (px & 15)), attr >> 4 & 3, attr >> 1 & 7); any = 1;
                }
        }
    }
    /* (stand-ins and what the game has let go: never inside the console's picture, also where its lines are drawn here: they end at its edge as they do when it is the console's) */
    for (int n = 0; n < line_pieces[ROW(y)] && !in_the_middle && !only_counters; n++) {       /* (in the test: these are not in the console's picture) */
        const Piece *p = &pieces[line_piece[ROW(y)][n]];
        int row = p->flip_y ? 7 - (y - p->y) : y - p->y;
        uint16_t plane[2];
        if (p->live) { plane[0] = vram16(p->tile + (unsigned)row); plane[1] = vram16(p->tile + 8 + (unsigned)row); }
        else { plane[0] = ROM16(p->tile + (unsigned)row * 2); plane[1] = ROM16(p->tile + 16 + (unsigned)row * 2); }
        uint64_t px = pixels(plane, 2, p->flip_x);
        for (int x = p->x; px; px >>= 8, x++)
            if ((px & 255) && is_beside(x) && !(whole_line && x >= 0 && x < 256 && y >= 0 && y < VIDEO_H_LINES)) { sprite_pixel(x, p->live_colors ? color16(128u + p->pal * 16u + (px & 15)) : p->rgb[px & 15], p->prio, p->pal); any = 1; }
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

/* Which line of the level a layer shows in a line of the picture: the picture's line, and what the layer's own scroll adds to it (ripples under water: a pixel up or down) */
static int level_line(int l, int line) { return wCameraY + line - 1 + (int8_t)(snes.vofs[l] + 1 - wCameraY); }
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
    if (help == HELP_NONE && !as_in_vram && l < 3) h -= back_shift(l);          /* a backdrop for the wider camera */
    int flags = R(0x31) >> l & 1 ? MATHS : 0, base = mode == 0 ? l * 32 : 0, level_y = level_line(l, line);
    if (wide_fault == FAULT_BACK && beyond_now && help != HELP_LEVEL) { y += 8; row = y >> 3 & 63; }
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
                    if (a < 0 && next > 0) next = 0;                    /* (a whole line: the console's own pixels begin; they come from themselves) */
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
    cone.now = cone.at[ROW(line)];
    if (cone.on && line >= 1 && line <= VIDEO_H_LINES) {                              /* for a test: is it what the console uses in this line? */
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
static int can_draw(void) { return has_sides && !(R(0x00) & 0x80) && (R(0x05) & 7) < 2 && room_is_larger(); }

/* ---- above and below ----
 * When the console's last line is drawn, the lines above the first and below the last are drawn with the values that one of its lines had (beyond_source). */
static uint8_t colors_at_top[sizeof snes.cgram];
static void keep_values(int line)
{
    LineValues *v = &values[line];
    memcpy(v->reg, snes.ppureg, sizeof v->reg);
    memcpy(v->hofs, snes.hofs, sizeof v->hofs); memcpy(v->vofs, snes.vofs, sizeof v->vofs);
    v->fixed[0] = snes.fixed_r; v->fixed[1] = snes.fixed_g; v->fixed[2] = snes.fixed_b;
    v->back = color16(0);
    v->drawn = (uint8_t)(has_sides && !(R(0x00) & 0x80) && (R(0x05) & 7) < 2);
    if (line == 1) memcpy(colors_at_top, snes.cgram, sizeof colors_at_top);
}
static void use_values(const LineValues *v)
{
    memcpy(snes.ppureg, v->reg, sizeof v->reg);
    memcpy(snes.hofs, v->hofs, sizeof v->hofs); memcpy(snes.vofs, v->vofs, sizeof v->vofs);
    snes.fixed_r = v->fixed[0]; snes.fixed_g = v->fixed[1]; snes.fixed_b = v->fixed[2];
}
static uint8_t colors_now[sizeof snes.cgram];
static LineValues values_now;
static void keep_now(void)
{
    LineValues *now = &values_now;
    memcpy(now->reg, snes.ppureg, sizeof now->reg); memcpy(now->hofs, snes.hofs, sizeof now->hofs); memcpy(now->vofs, snes.vofs, sizeof now->vofs);
    now->fixed[0] = snes.fixed_r; now->fixed[1] = snes.fixed_g; now->fixed[2] = snes.fixed_b;
    memcpy(colors_now, snes.cgram, sizeof colors_now);
}
static void back_to_now(void) { use_values(&values_now); memcpy(snes.cgram, colors_now, sizeof snes.cgram); }

/* One line beyond an edge: line y + 1, which lies above line lo or below line hi of a picture whose lines repeat at its edges with these periods (0: they do not; then the edge's
 * own line is taken) and whose first line with water in it is `water` (NO_WATER: none). outside: the line lies outside the room. from, to: the pixels wanted, x in the console's
 * picture; row[0] is pixel `from`. Everything that chooses the line's values and draws it is here, for the view's own lines (draw_beyond(): lo 1, hi 224 or 223) and for the test
 * that takes lines of the console's picture away (hold_out(): then without sprites, since the console's own lines have them by other rules).
 * Returns ROW_NONE: nothing drawn (the source line was not a drawn one); ROW_OUTSIDE: outside the room or in the water: black, and counters on their way; ROW_DRAWN. */
enum { ROW_NONE, ROW_OUTSIDE, ROW_DRAWN };
static int row_beyond(int y, int lo, int hi, const int *period, int water, int outside, int from, int to, int no_sprites, uint32_t *row)
{
    int source = source_line(y, lo, hi, period[UPPER], period[LOWER]);
    if (wide_fault == FAULT_ABOVE && y + 1 < lo) source++;
    const LineValues *v = &values[source];
    if (!v->drawn) return ROW_NONE;
    back_line = source;
    if (water != NO_WATER && (water <= lo - 1 || y >= water - 1)) outside = 1;          /* (the view's own lines: effects_limit() has ended the room there already) */
    use_values(v);
    only_counters = outside && wide_fault != FAULT_ROOMS;
    if (only_counters) { R(0x2C) &= 0x10; R(0x2D) = 0; R(0x31) = 0; }
    if (grows() == GROWS_IN_AIR) { R(0x2C) &= (uint8_t)~4; R(0x2D) &= (uint8_t)~4; }    /* the water's texture and where it is seen are tables of the picture's lines */
    if (no_sprites) { R(0x2C) &= (uint8_t)~0x10; R(0x2D) &= (uint8_t)~0x10; }
    memcpy(snes.cgram, y + 1 < lo ? colors_at_top : colors_now, sizeof snes.cgram);
    snes.cgram[0] = (uint8_t)v->back; snes.cgram[1] = (uint8_t)(v->back >> 8);
    if (only_counters) snes.cgram[0] = snes.cgram[1] = 0;
    beyond_now = 1;
    side[0].from = from; side[0].to = to; side[1].from = side[1].to = to;
    draw_line(y + 1 + (wide_fault == FAULT_ROW), row + view_l - from);
    if (wide_line_hook && !only_counters && !no_sprites) wide_line_hook(y + 1);
    int was = only_counters ? ROW_OUTSIDE : ROW_DRAWN;
    beyond_now = only_counters = 0;
    return was;
}

/* What is left here and is NOT run by hold_out(): which lines are visited (the view's), the black of the others, the room's edges (outside), and that the periods and the last line
 * come from find_periods(), which waits some pictures before it believes a change. */
static void draw_beyond(void)
{
    int n = 256 + 2 * wide_x;
    for (int y = view_t; y < view_b; y++) if (y < 0 || y >= VIDEO_H_LINES) { uint32_t *row = out.px[y - view_t]; for (int x = 0; x < n; x++) row[x] = 0xFF000000u; }
    if (!wide_y || !has_sides) return;
    find_periods();
    if (room_t >= 0 && room_b <= VIDEO_H_LINES && hud_t >= 0 && hud_b <= VIDEO_H_LINES) return;         /* (the counters may still be on their way back) */
    keep_now();
    for (int y = view_t; y < view_b; y++)
        if (y < 0 || y >= VIDEO_H_LINES) row_beyond(y, 1, edges.last ? edges.last : VIDEO_H_LINES, edges.period, water_first(), y < room_t || y >= room_b, view_l, view_r, 0, out.px[y - view_t]);
    back_to_now();
}

/* for a test (wide_hold = k): is it true that the lines beyond an edge look like the lines a period before it? The console's picture has the answer for its own lines: its upper k and
 * lower k lines are taken away, and each of them is drawn by row_beyond(), the function that draws the view's lines above and below, as a line beyond the picture that is left
 * (lo = 1 + k, hi = 224 - k, the periods at those edges), without sprites; and once more with its own values. All 256 pixels must be equal. Lines that row_beyond() does not draw
 * (the water) or that the view would not draw (an edge whose lines do not repeat) are counted as not drawn, and so is the console's last line where it stands apart. */
int wide_hold;
static void hold_out(void)
{
    int k = wide_hold, lo = 1 + k, hi = VIDEO_H_LINES - k, kind = grows(), water = kind == GROWS_IN_AIR;
    if (!wide_y || !has_sides || !can_draw() || (kind == GROWS_NOT && wide_fault != FAULT_GROWS) || k < 1 || hi - lo < 2 * SHORTEST_PROOF) return;
    int period[2], apart = last_apart(water);
    for (int e = 0; e < 2; e++) period[e] = wide_fault == FAULT_PERIOD ? 1 : period_at(e, water, lo, hi);
    static uint32_t own[WIDE_ROW], guessed[WIDE_ROW];
    keep_now();
    for (int y = 0; y < VIDEO_H_LINES; y++) {
        if (y + 1 >= lo && y + 1 <= hi) continue;
        int e = y + 1 < lo ? UPPER : LOWER;
        if (!values[y + 1].drawn) continue;
        if (y + 1 == VIDEO_H_LINES && apart) { wide_counts.hold_apart++; continue; }       /* (the console's last line is not what the lines before it say: last_apart()) */
        if (!period[e] && wide_fault != FAULT_PERIOD) { wide_counts.hold_not++; continue; }
        int was = row_beyond(y, lo, hi, period, water_first(), 0, 0, 256, 1, guessed);
        if (was == ROW_NONE) continue;
        if (was == ROW_OUTSIDE) { wide_counts.hold_not++; continue; }
        const LineValues *v = &values[y + 1];           /* the line as it is: the console's pixels as this file draws them (wide_redraw()), without sprites */
        use_values(v);
        R(0x2C) &= (uint8_t)~0x10; R(0x2D) &= (uint8_t)~0x10;
        if (water) { R(0x2C) &= (uint8_t)~4; R(0x2D) &= (uint8_t)~4; }
        memcpy(snes.cgram, e == UPPER ? colors_at_top : colors_now, sizeof snes.cgram);
        snes.cgram[0] = (uint8_t)v->back; snes.cgram[1] = (uint8_t)(v->back >> 8);
        side[0].from = 0; side[0].to = 256; side[1].from = side[1].to = 256;
        in_the_middle = 1;
        draw_line(y + 1, own + view_l);
        in_the_middle = 0;
        int differ = 0;
        for (int x = 0; x < 256; x++) differ += own[x] != guessed[x];
        wide_counts.hold_lines++; wide_counts.hold_pixels += 256; wide_counts.hold_differ += (unsigned)differ; wide_counts.hold_bad += differ != 0;
        if (differ && wide_counts.hold_bad <= 3) printf("HELD %lu line %d: %d pixels differ (periods %d %d)\n", snes.frame, y + 1, differ, period[UPPER], period[LOWER]);
    }
    back_to_now();
}

void wide_line(int line)
{
    int n = 256 + 2 * wide_x, first = first_kept(), last = last_kept();
    uint32_t *row = out.px[line - 1 - view_t];
    back_values(line); back_line = line;
    if (wide_line_hook) wide_line_hook(line);
    keep_values(line);
    for (int x = 0; x < first - view_l; x++) row[x] = 0xFF000000u;
    for (int x = last - view_l; x < n; x++) row[x] = 0xFF000000u;
    middle_own[line - 1] = 0;
    if (can_draw() && back_moves(line)) {       /* a backdrop stands elsewhere than in the console's picture: the whole line is drawn here */
        side[0].from = view_l; side[0].to = view_r; side[1].from = side[1].to = view_r;
        whole_line = 1; draw_line(line, row); whole_line = 0;
        middle_own[line - 1] = 1;
    } else if (can_draw() && (room_l < 0 || room_r > 256)) {
        side[0].from = view_l; side[0].to = first; side[1].from = last; side[1].to = view_r;
        draw_line(line, row);
    }
    if (line == VIDEO_H_LINES) { draw_beyond(); if (wide_hold) hold_out(); }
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
        int help = layer_help(l, map, sc), h = snes.hofs[l], y = (line + snes.vofs[l]) & 0xFFFF, level_y = level_line(l, line), entry;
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
    for (int x = 0; x < 256 + 2 * wide_x; x++) color[x] = 0x8000;
    if (mode > 1 || !LAYER[mode][l].bpp) return;
    R(0x2C) = (uint8_t)(1 << l); R(0x2D) = R(0x2E) = R(0x2F) = 0;
    if (inside) { side[0].from = 0; side[0].to = 256; side[1].from = side[1].to = 256; as_in_vram = 1; }
    else if (line < 1 || line > VIDEO_H_LINES) { side[0].from = view_l; side[0].to = view_r; side[1].from = side[1].to = view_r; }
    else { side[0].from = view_l; side[0].to = 0; side[1].from = 256; side[1].to = view_r; }
    memset(W.flags, 0, sizeof W.flags);
    draw_layer(l, mode, 0, line);
    as_in_vram = 0;
    R(0x2C) = keep[0]; R(0x2D) = keep[1]; R(0x2E) = keep[2]; R(0x2F) = keep[3];
    for (int x = side[0].from; x < side[1].to; x++) if ((x < side[0].to || x >= side[1].from) && W.flags[x - view_l] & PRIO) color[x - view_l] = W.main[x - view_l];
}
int wide_in_level(void) { return has_sides; }

/* ---- the counters ----
 * They have a place on the screen, and in the view they stand as far from its edges as the console puts them from the edges of its picture (video_wide_things.c, place_fixed). video_beam.c
 * draws each line they are on or come to a second time: without them where the console has them, and with them where they belong, as the console would draw them there. Beside the
 * console's picture line_sprites() draws them. */
static uint32_t with_fixed[VIDEO_H_LINES][256];
int wide_is_fixed(int sprite) { return wide_extra && has_sides && oam_fixed[sprite] && (oam_dx[sprite] || oam_dy[sprite] || wide_mark_all) && wide_fault != FAULT_FIXED ? sprite + 1 : 0; }
int wide_fixed_lands(int line) { return has_sides && fixed_lands[line - 1] && wide_fault != FAULT_FIXED; }
void wide_fixed_pixels(int line, uint8_t *color, uint8_t *prio, uint8_t *which)
{
    int y = line - 1;
    for (int i = 0; i < 128; i++) {
        if (!wide_is_fixed(i)) continue;
        Obj o = obj_at(i);
        int row = y - oam_dy[i] - (o.y >= 0xE0 ? o.y - 256 : o.y), x0 = ((o.x & 511) >= 400 ? (o.x & 511) - 512 : o.x & 511) + oam_dx[i];
        if (row < 0 || row >= o.h || x0 + o.w <= 0 || x0 >= 256) continue;
        uint8_t attr = snes.oam[i * 4 + 3];
        if (attr & 0x80) row = o.h - 1 - row;
        for (int k = 0; k < o.w; k += 8) {
            int column = attr & 0x40 ? (o.w - 1 - k) >> 3 : k >> 3;
            unsigned tile = (((unsigned)(snes.oam[i * 4 + 2] >> 4) + (unsigned)(row >> 3)) << 4 & 0xF0) | ((snes.oam[i * 4 + 2] + (unsigned)column) & 15);
            unsigned a = ((R(0x01) & 7u) << 13) + (tile << 4) + ((attr & 1) ? ((R(0x01) >> 3 & 3u) + 1) << 12 : 0) + (unsigned)(row & 7);
            uint16_t plane[2] = {vram16(a), vram16(a + 8)};
            uint64_t px = pixels(plane, 2, attr >> 6 & 1);
            for (int x = x0 + k; px; px >>= 8, x++)
                if ((px & 255) && x >= 0 && x < 256 && (fixed_put[i + 1] = 1) && !which[x]) { which[x] = (uint8_t)(i + 1); color[x] = (uint8_t)((attr >> 1 & 7) << 4 | (px & 15)); prio[x] = attr >> 4 & 3; }
        }
    }
}
void wide_under_fixed(int line, const uint8_t *there, const uint8_t *here, const uint32_t *with)
{
    fixed_line[line - 1] = 1;
    memcpy(fixed_there[line - 1], there, 256);
    memcpy(fixed_here[line - 1], here, 256);
    memcpy(with_fixed[line - 1], with, sizeof with_fixed[0]);
}

static const uint8_t *any_in(const uint8_t *p, size_t n) { for (; n; p++, n--) if (*p) return p; return NULL; }
int wide_lines_left_behind(void)                 /* for a test: counters that the console's picture shows and the view does not have anywhere */
{
    uint8_t there[129] = {0};
    int n = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) if (fixed_line[y]) for (int x = 0; x < 256; x++) there[fixed_there[y][x]] = 1;
    for (int i = 1; i <= 128; i++) if (there[i] && !fixed_put[i]) {
        Obj o = obj_at(i - 1);                  /* (one that slides in from above the picture is above the view for as long) */
        int y = (o.y >= 0xE0 ? o.y - 256 : o.y) + oam_dy[i - 1], x = ((o.x & 511) >= 400 ? (o.x & 511) - 512 : o.x & 511) + oam_dx[i - 1];
        n += y + o.h > view_t && y < view_b && x + o.w > view_l && x < view_r;
    }
    return n;
}
int wide_middle_differs(int *moved)             /* for a test: pixels of the console's picture that are not in the wide one; moved: those a counter was at or is at now, not compared */
{
    const VideoPicture *p = video_picture();
    int left = -view_l, top = -view_t, first = first_kept(), last = last_kept(), differ = 0;
    const WidePicture *w = wide_picture();
    *moved = 0;
    if (p->w == 512) { for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < 512; x++) differ += w->px[top + y][2 * left + x] != p->px[y][x]; return differ; }
    for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = first; x < last; x++) {
        if (fixed_line[y] && (fixed_there[y][x] || fixed_here[y][x])) ++*moved;
        else if (w->px[top + y][left + x] != p->px[y][x]) {
            static int told;
            if (wide_whole > 1 && told++ < 40) printf("WHOLEDIFF %lu line %d x %d: here %08X console %08X, camera %d %d\n", snes.frame, y + 1, x, (unsigned)w->px[top + y][left + x], (unsigned)p->px[y][x], wCameraX, wCameraY);
            differ++;
        }
    }
    return differ;
}

/* for a test: which sprite with a place on the screen does the console's picture show at this pixel of it; and which one was drawn at this pixel of the view? 0, or 1 + its number */
int wide_fixed_at(int y, int x) { return fixed_line[y] ? fixed_there[y][x] : 0; }
int wide_fixed_put_at(int y, int x)
{
    int at = x + view_l;
    if (y < -BEYOND_MOST || y >= VIDEO_H_LINES + BEYOND_MOST || x < 0 || x >= WIDEST) return 0;
    return at >= 0 && at < 256 && y >= 0 && y < VIDEO_H_LINES ? (fixed_line[y] ? fixed_here[y][at] : 0) : fixed_beside[ROW(y)][x];
}
int wide_counter_at(int y, int x) { return wide_fixed_put_at(y, x) != 0; }

const WidePicture *wide_picture(void)
{
    const VideoPicture *p = video_picture();
    int n = 256 + 2 * wide_x, left = -view_l, top = -view_t, first = first_kept(), last = last_kept();
    out.w = n; out.left = left; out.h = VIDEO_H_LINES + 2 * wide_y; out.top = top;
    if (p->w == 512) {                          /* title screens only: no sides there */
        out.w = 2 * n;
        for (int y = 0; y < out.h; y++) for (int x = 0; x < 2 * n; x++) out.px[y][x] = 0xFF000000u;
        for (int y = 0; y < VIDEO_H_LINES; y++) memcpy(out.px[top + y] + 2 * left, p->px[y], 512 * sizeof(uint32_t));
        return &out;
    }
    for (int y = 0; y < VIDEO_H_LINES; y++) {
        uint32_t *row = out.px[top + y];
        if (middle_own[y]) continue;
        memcpy(row + left + first, (fixed_line[y] ? with_fixed[y] : p->px[y]) + first, (size_t)(last - first) * sizeof(uint32_t));
        if (wide_fault == FAULT_MIDDLE && y == 100) row[left + 100] ^= 0x10;
    }
    return &out;
}

int wide_write_ppm(const char *path)
{
    const WidePicture *p = wide_picture();
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    static uint8_t bytes[WIDE_LINES * WIDE_ROW * 3];
    uint8_t *o = bytes;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        uint32_t c = p->px[y][x];
        *o++ = c >> 16 & 255; *o++ = c >> 8 & 255; *o++ = c & 255;
    }
    fprintf(f, "P6 %d %d 255\n", p->w, p->h);
    int ok = fwrite(bytes, 1, (size_t)(o - bytes), f) == (size_t)(o - bytes);
    return fclose(f) == 0 && ok;
}
