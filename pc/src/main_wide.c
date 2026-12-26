/* Tests of the wide view (video_wide.h), for tools/check_wide.py. Environment variables:
 *   WIDE=43 or 71      on, so many pixels more on each side
 *   WIDE_TALL=72       and so many lines more above and below
 *   WIDE_CHECK=1       "MEM <logic frame> <hash>": the whole machine as a saved state has it, sound CPU too, after each logic frame; "PIC <frame> <hash of the console's picture>
 *                      <pixels of it that the wide picture has otherwise> <pixels where a counter was moved, not compared>" for each picture; "BEYOND" for a pixel outside of the room; "BEHIND" for a counter of the console's picture that the view has nowhere; "ALL <frame> <hash>": the whole wide picture.
 *                      2: without MEM
 *                      "SEAM <frame> <left or right> <lines> <most lines near it>": between the console's picture and what stands beside it the colour jumps in many more lines than
 *                      between any two of the 16 columns around
 *   WIDE_TOUR=v        the camera flies to every thing of the level's list, v pixels in each frame; the Kongs wait in a corner
 *   WIDE_TRACK=1       "BORN", "GONE": what comes to life or ends in the wide part of the view, and whether a stand-in was there before or stays; "THING": how a stand-in and the thing that
 *                      took its place differ
 *   WIDE_SIDES=k       every k logic frames: two copies of the program (fork) move the camera until the console itself shows what the wide picture had at the left or right; "SIDE" lines
 *                      say for each layer how many pixels were compared and how many differ
 *   WIDE_REDRAW=1      the console's own 256 pixels are drawn a second time by the wide view's code; "REDRAW" lines say where they differ from the console's
 *   WIDE_KEEP=1        after each picture wide_keep(), frames of nonsense, wide_put_back(); 2: without putting back, a planted fault
 *   WIDE_SHOTS=1       SHOT_EVERY only counts in levels
 *   WIDE_FAULT=n       a fault planted (video_wide_in.h, FAULT_...)
 *                      With WIDE_CHECK or WIDE_TRACK, at the end: "PLAYED", how far the camera went (a play that stands still tests little)
 *   WIDE_HOLD=k        "HOLD", "HELD": the console's upper and lower k lines are drawn as the view draws lines above and below a picture that ends k lines sooner, without sprites,
 *                      and compared with the same lines drawn with their own values (video_wide.c, hold_out())
 *   WIDE_SHIFT=n       where the view lies at a room's end: 0 the console's picture in the middle, 1 as it was, 2 the view stops at the room and the backdrops follow a wider camera
 *   WIDE_WOBBLE=n      the view gets a pixel and a line smaller with each picture, n times, then larger again (wide_resize()): every check must still hold
 *   WIDE_WHOLE=1       every line of the console's picture is drawn by the view's code (as WIDE_SHIFT=2 does where a backdrop stands elsewhere): WIDE_CHECK must still find the middle equal
 *   WIDE_MOVES=1       "MOVES", "MOVE": how each layer moves in the view from picture to picture, against the camera (see moves_line())
 *   WIDE_HUD=1         "HUD": the counters (sprites that the game draws before the objects') that the console shows in a corner of its picture stand as far from the corner of what the
 *                      view shows; "HUDBAD <frame>" for a picture where one does not
 *   WIDE_STUDY=1       at the end, for each level seen: its rooms ("STUDYROOM"), how each layer's scroll goes with the camera's height ("STUDYLAYER") and which registers change from line
 *                      to line, with the fewest lines at the top and at the bottom of the picture that had the same value ("STUDYLINES")
 *   WIDE_COST=1        processor time from picture to picture, at the end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include "savestate.h"
#include "video_pixel.h"
#include "video_wide_in.h"
#include "main_wide.h"

int wide_test_no_buttons;
static int level_shots, redraw, check, tour_speed, track, sides_every, cost, keep, hud, study;
static int wobble, wobble_x, wobble_y;
static unsigned long now;

enum { WIDEST = 256 + 2 * WIDE_MOST };
static unsigned ram16(unsigned a) { return snes.wram[a] | (unsigned)snes.wram[a + 1] << 8; }
static void ram16_set(unsigned a, unsigned v) { snes.wram[a] = v & 255; snes.wram[a + 1] = v >> 8 & 255; }
static uint64_t mix(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (; n >= 8; b += 8, n -= 8) { uint64_t v; memcpy(&v, b, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; }
    while (n--) h = (h ^ *b++) * 0x100000001B3ull;
    return h;
}

/* ---- how much of the game a play has seen ---- */
static struct { unsigned long frames, way; } played[256];
static void how_far(void)
{
    static unsigned x, y;
    static int last = -1;
    if (ram16(0x24) != 0x8819) { last = -1; return; }
    int level = snes.wram[0xD3];
    if (!ram16(0x17BA) && !ram16(0x17C0)) { last = -1; return; }     /* the world's map, too */
    unsigned nx = ram16(0x17BA), ny = ram16(0x17C0), d = (unsigned)abs((int)nx - (int)x) + (unsigned)abs((int)ny - (int)y);
    if (level == last && d < 32) played[level].way += d;            /* more is a door */
    played[level].frames++;
    last = level; x = nx; y = ny;
}

/* ---- the camera on its own ---- */
enum { CAMERA_TARGET = 0x0AE8, ROOM = 0x0ABC, KONG_1 = 0x0DE2, KONG_2 = 0x0E40, FREE_RAM = 0x1C00 };
static long eye_x, eye_y;                       /* what the camera is told to look at: an object that does not exist */
static void look_there(void)
{
    static unsigned kong_x[2];
    static int have;
    ram16_set(FREE_RAM + 6, (unsigned)eye_x); ram16_set(FREE_RAM + 10, (unsigned)eye_y); ram16_set(FREE_RAM + 14, 0); ram16_set(FREE_RAM + 18, 0);
    ram16_set(CAMERA_TARGET, FREE_RAM);
    if (!have) { have = 1; kong_x[0] = ram16(KONG_1 + 6); kong_x[1] = ram16(KONG_2 + 6); }
    for (int i = 0; i < 2; i++) { unsigned o = i ? KONG_2 : KONG_1; ram16_set(o + 6, kong_x[i]); ram16_set(o + 10, 0x40); ram16_set(o + 0x20, 0); ram16_set(o + 0x24, 0); }
    ram16_set(ROOM, 0);
}
static int in_level(void)
{
    unsigned after = ram16(0x20);
    return ram16(0x24) == 0x8819 && after != 0x8CE9 && after != 0x8CF1 && after != 0x8CED;
}
static void tour_end(const char *how, int seen, int all) { printf("TOUR %s at %lu, %d of %d places\n", how, now, seen, all); fflush(stdout); exit(0); }
static void tour(void)
{
    enum { MOST = 600, NEAR = 100 };
    static int wait_, started, lost, n, seen, aim = -1, dwell, x[MOST], y[MOST];
    static char done[MOST];
    static unsigned level;
    if (!in_level() || (started && ram16(0xD3) != level)) { if (started && ++lost > 5) tour_end("left the level", seen, n); return; }
    lost = 0;
    wide_test_no_buttons = 1;                   /* from the level's first frame: START would stop everything */
    if (++wait_ < 60) return;
    if (!started) {
        started = 1;
        level = ram16(0xD3);
        uint32_t at = 0x3E0000 + (uint32_t)ROM16(0x3E0000 + level % 196 * 2);
        for (; n < MOST && ROM8(at); at += 8, n++) { x[n] = ROM16(at + 2); y[n] = ROM16(at + 4); }
        eye_x = ram16(0x17BA) + 128; eye_y = ram16(0x17C0) + 112;
    }
    int cx = (int)ram16(0x17BA) + 128, cy = (int)ram16(0x17C0) + 112;
    for (int i = 0; i < n; i++) if (!done[i] && abs(x[i] - cx) < NEAR && abs(y[i] - cy) < NEAR) { done[i] = 1; seen++; }
    if (aim >= 0 && (done[aim] || (labs(x[aim] - eye_x) < tour_speed && labs(y[aim] - eye_y) < tour_speed && ++dwell > 40))) { done[aim] = 1; aim = -1; dwell = 0; }
    if (aim < 0) {
        long best = 1 << 30;
        for (int i = 0; i < n; i++) if (!done[i]) { long d = labs(x[i] - eye_x) + labs(y[i] - eye_y); if (d < best) { best = d; aim = i; } }
        if (aim < 0) tour_end("done", seen, n);
    }
    long dx = x[aim] - eye_x, dy = y[aim] - eye_y, v = tour_speed;
    eye_x += dx > v ? v : dx < -v ? -v : dx;
    eye_y += dy > v ? v : dy < -v ? -v : dy;
    look_there();
}

/* ---- what comes and goes in the wide part ---- */
enum { FIRST = 0x0E9E, STEP = 0x5E, SLOTS = 22, PICTURES = 0x3C8000 };
static int extent(unsigned pic, unsigned attr, int *l, int *r)          /* of a picture, from the object's x */
{
    uint32_t p = ROM16(PICTURES + pic) | (uint32_t)ROM8(PICTURES + 2 + pic) << 16, at = p + (pic >= 0x2C4 ? 8 : 5);
    int large = ROM8(p), n = large + ROM8(p + 1) + ROM8(p + 3);
    *l = 999; *r = -999;
    for (int i = 0; i < n; i++, at += 2) {
        int x = ROM8(at) - 0x80, w = i < large ? 16 : 8;
        if (attr & 0x4000) x = -x - w;
        if (x < *l) *l = x;
        if (x + w > *r) *r = x + w;
    }
    return n;
}
static struct { unsigned type, place; int shown, x, y, l, r, wait; uint16_t rgb[16]; } slot[SLOTS];
static WideShown before[160];
static uint16_t before_rgb[160][16];
static int before_n, before_l, before_r, before_cx, before_cy;
static int amount(int l, int r, int from, int to) { int a = l > from ? l : from, b = r < to ? r : to; return b > a ? b - a : 0; }
static void track_frame(void)                   /* once for each logic frame shown, with the memory it left */
{
    if (!wide_in_level()) { memset(slot, 0, sizeof slot); before_n = 0; return; }
    int level = M8(0xD3), cx = wCameraX, cy = wCameraY;
    int vl = view_l > room_l ? view_l : room_l, vr = view_r < room_r ? view_r : room_r;
    for (int i = 0; i < SLOTS; i++) {
        unsigned o = FIRST + (unsigned)i * STEP, type = M16(o), place = M16(o + 0x56) & 0x1FFF, pic = M16(o + 0x1A), mode = M16(o + 0x1C), attr = M16(o + 0x12);
        if (slot[i].type && (slot[i].type != type || slot[i].place != place)) {
            int l = slot[i].l - cx, r = slot[i].r - cx, in = amount(l, r, vl, 0) + amount(l, r, 256, vr), y = slot[i].y - cy, stays = 0;
            for (int k = 0; k < wide_shown_count; k++) if (slot[i].place ? wide_shown[k].entry == (int)slot[i].place : wide_shown[k].type == slot[i].type && abs(wide_shown[k].x + 1 + cx - slot[i].x) < 12) stays = 1;
            if (slot[i].shown && in && y > -16 && y < 272) printf("GONE %d %03X %u in %d console %d stays %d at %d %d\n", level, slot[i].type, slot[i].place, in, amount(l, r, 0, 256), stays, slot[i].x - cx, y);
            memset(&slot[i], 0, sizeof slot[i]);
        }
        slot[i].type = type; slot[i].place = place;
        if (!type || wide_is_stale((int)i + 2) || !pic || pic % 4 || pic >= 0x3600 || (mode & 0xC000) == 0xC000 || ((mode & 0x8000) && !(mode & 15))) continue;
        int l, r;
        if (!extent(pic, attr, &l, &r)) continue;
        slot[i].x = M16(o + 6); slot[i].y = M16(o + 10); slot[i].l = slot[i].x + l; slot[i].r = slot[i].x + r;
        if (slot[i].wait && !--slot[i].wait) {
            int colors = 0;
            for (int c = 1; c < 16; c++) colors += slot[i].rgb[c] != (color16(128u + (attr >> 9 & 7) * 16u + (unsigned)c) & 0x7FFF);
            if (colors) {
                printf("COLORS %d %03X %u %d others", level, type, place, colors);
                printf("\n");
            }
        }
        if (slot[i].shown) continue;
        slot[i].shown = 1;
        int in = amount(slot[i].l - cx, slot[i].r - cx, before_l > vl ? before_l : vl, 0) + amount(slot[i].l - cx, slot[i].r - cx, 256, before_r < vr ? before_r : vr), y = slot[i].y - cy, stood = -1;
        if (y <= -16 || y >= 272) continue;
        for (int same = 0; same < 2; same++) for (int k = 0; k < before_n; k++) if ((!same || before[k].pic == pic) && (place ? before[k].entry == (int)place : before[k].kind == SHOWN_STANDIN && before[k].type == type && abs(before[k].x + 1 + before_cx - slot[i].x) < 12)) stood = k;
        if (in) printf("BORN %d %03X %u in %d console %d stood %d pic %04X at %d %d\n", level, type, place, in, amount(slot[i].l - cx, slot[i].r - cx, 0, 256), stood >= 0, pic, slot[i].x - cx, y);
        if (stood < 0) continue;
        const WideShown *s = &before[stood];
        printf("THING %d %03X %u pic %04X %04X flip %X %X x %d y %d%s\n", level, type, place, s->pic, pic, s->attr >> 12, attr >> 12, slot[i].x - cx - 1 - s->x, y - 0x80 - s->y, s->kind == SHOWN_GHOST ? " left behind" : "");
        slot[i].wait = 8;                       /* its colours may take a few frames */
        memcpy(slot[i].rgb, s->rgb, sizeof slot[i].rgb);
    }
    for (int k = 0; k < before_n; k++) {        /* a stand-in that ends without a thing in its place */
        int l, r, there = 0, x = before[k].x + 1 + before_cx - cx, y = before[k].y + 0x80 + before_cy - cy;
        if (!before[k].entry || before[k].kind != SHOWN_STANDIN || !extent(before[k].pic, before[k].attr, &l, &r) || y < 0 || y > 240 || !(amount(x + l, x + r, vl, 0) + amount(x + l, x + r, 256, vr))) continue;
        for (int i = 0; i < SLOTS; i++) there |= slot[i].type && slot[i].place == (unsigned)before[k].entry;
        for (int i = 0; i < wide_shown_count; i++) there |= wide_shown[i].entry == before[k].entry;
        if (!there) printf("VANISHED %d %03X %d at %d %d\n", level, before[k].type, before[k].entry, x, y);
    }
    before_cx = cx; before_cy = cy;
    before_n = wide_shown_count < 160 ? wide_shown_count : 160;
    for (int k = 0; k < before_n; k++) { before[k] = wide_shown[k]; memcpy(before_rgb[k], wide_shown[k].rgb, sizeof before_rgb[k]); before[k].rgb = before_rgb[k]; }
    before_l = view_l; before_r = view_r;
}

/* ---- the sides against the console's own picture of the same place ---- */
/* (the lines above and below the console's picture come after its 224: AT) */
#define AT(y) ((y) < 0 ? VIDEO_H_LINES - 1 - (y) : (y) < VIDEO_H_LINES ? (y) : (y) + 2 * TALL_MOST)
typedef struct { uint16_t color[4][ALL_LINES][WIDEST]; uint16_t h[4][ALL_LINES], v[4][ALL_LINES], screens[ALL_LINES]; uint8_t sc[4][ALL_LINES]; int shown_l[ALL_LINES], shown_r[ALL_LINES]; int camera_x, camera_y, l, t, b, room_l, room_r, room_t, room_b, program; } Layers;
static Layers here, there;
static uint16_t here_own[4][VIDEO_H_LINES][WIDEST];      /* and what the console itself has there */
static Layers *probe;
static int probe_inside;
static void probe_line(int line)
{
    if (!probe) return;
    int y = AT(line - 1);
    if (!probe_inside && y < VIDEO_H_LINES) for (int l = 0; l < 4; l++) wide_layer_alone(l, line, 1, here_own[l][y]);
    for (int l = 0; l < 4; l++) { wide_layer_alone(l, line, probe_inside, probe->color[l][y]); probe->h[l][y] = snes.hofs[l]; probe->v[l][y] = snes.vofs[l]; probe->sc[l][y] = R(0x07 + l); }
    wide_corners(line - 1, &probe->shown_l[y], &probe->shown_r[y]);
    probe->screens[y] = (uint16_t)((R(0x2C) | R(0x2D)) & (R(0x00) & 0x80 ? 0 : 15));
    probe->camera_x = wCameraX; probe->camera_y = wCameraY; probe->l = view_l; probe->t = view_t; probe->b = view_b; probe->room_l = room_l; probe->room_r = room_r; probe->room_t = room_t; probe->room_b = room_b; probe->program = wUploadProgram;
}
/* ---- how the layers move in the view, picture by picture ("WIDE_MOVES") ----
 * At three lines, for each layer that is on: where its picture stands. From the registers (h, v), and from the pixels themselves: by how many pixels the layer's row has moved
 * since the picture before, in the console's part and in the part beside it, each found by laying the two rows over one another (only where exactly one shift fits).
 * Counted, for each layer and kind of help:
 *   SLIDE     the view lies elsewhere than in the picture before (it slides to or from a room's edge): everything shown moves in the window by that much, the backdrops, too
 *   OWN       the console's own part of the layer has moved by more than the camera, and by more than 2 pixels: the game does that
 *   APART     the part beside the console's has moved otherwise than the console's part
 *   STEP      the layer's scroll register has changed by more than 8 pixels more than the camera (counted in the width of its map)
 *   VSLIDE    as SLIDE, upward or downward
 * and the layer's factor: the way of its scroll for each pixel of the camera's way. "MOVE" lines tell the first frames of each. */
enum { MV_LINES = 3, MV_REACH = 12, MV_SLIDE = 0, MV_OWN, MV_APART, MV_STEP, MV_VSLIDE, MV_STOOD, MV_WINDOW, MV_KINDS };
static const int mv_line[MV_LINES] = {40, 112, 184};
typedef struct { uint16_t in[3][MV_LINES][WIDEST], out[3][MV_LINES][WIDEST]; int h[3][MV_LINES], v[3][MV_LINES], on[3][MV_LINES], help[3], sc[3], l, r, t, camera_x, camera_y, level, ok; unsigned long frame; } Moves;
static Moves mv[2];
static int moves, mv_now;
static struct { unsigned long n[MV_KINDS], frames, known_in, known_out, way, camera, slide_way, window_told; long most[MV_KINDS]; } mv_count[3][8];
static int mv_told[MV_KINDS];
/* by how much has the row moved? x in the console's picture from `from` to `to` in both; 99 = cannot be told (empty, the same everywhere, or two shifts fit) */
static int moved_by(const uint16_t *now, int now_l, const uint16_t *was, int was_l, int from, int to)
{
    int best = 99, fits = 0, some = 0;
    if (to - from < 3 * MV_REACH) return 99;
    for (int x = from + MV_REACH; x < to - MV_REACH; x++) some += now[x - now_l] != now[from + MV_REACH - now_l];
    if (some < 8) return 99;
    for (int d = -MV_REACH; d <= MV_REACH; d++) {
        int same = 1;
        for (int x = from + MV_REACH; x < to - MV_REACH && same; x++) same = now[x - now_l] == was[x - d - was_l];
        if (same) { fits++; best = d; }
    }
    return fits == 1 ? best : 99;
}
static void moves_tell(int kind, int l, int line, const char *what, int a, int b, const Moves *m, const Moves *w)
{
    static const char *name[MV_KINDS] = {"SLIDE", "OWN", "APART", "STEP", "VSLIDE", "STOOD", "WINDOW"};
    if (mv_told[kind]++ < 6) printf("MOVE %s %lu level %d bg%d help %d line %d: %s %d, %d; camera %d -> %d, view from %d -> %d, scroll %d -> %d\n", name[kind], snes.frame, m->level, l + 1, m->help[l], line, what, a, b,
                                    w->camera_x, m->camera_x, w->l, m->l, w->h[l][0] & 0x3FF, m->h[l][0] & 0x3FF);
}
static void moves_line(int line)
{
    Moves *m = &mv[mv_now], *w = &mv[!mv_now];
    if (line == 1) { m->ok = wide_in_level() && !(R(0x00) & 0x80) && (R(0x00) & 15) == 15; m->l = view_l; m->r = view_r; m->t = view_t; m->camera_x = wCameraX; m->camera_y = wCameraY; m->level = snes.wram[0xD3]; m->frame = snes.frame; }
    int i = -1;
    for (int k = 0; k < MV_LINES; k++) if (mv_line[k] == line) i = k;
    if (i < 0 || !m->ok) return;
    for (int l = 0; l < 3; l++) {
        uint8_t sc = R(0x07 + l);
        m->on[l][i] = ((R(0x2C) | R(0x2D)) >> l & 1) && (R(0x05) & 7) < 2;
        m->help[l] = layer_help(l, (sc & 0x7Cu) << 8, sc); m->sc[l] = sc; m->h[l][i] = snes.hofs[l]; m->v[l][i] = snes.vofs[l];
        if (!m->on[l][i]) continue;
        wide_layer_alone(l, line, 1, m->in[l][i]); wide_layer_alone(l, line, 0, m->out[l][i]);
    }
    if (i < MV_LINES - 1) return;
    if (w->ok && w->level == m->level && m->frame - w->frame <= 2) for (int l = 0; l < 3; l++) {
        int dcam = m->camera_x - w->camera_x, dview = m->l - w->l, counted[MV_KINDS] = {0};
        for (int k = 0; k < MV_LINES; k++) {
            if (!m->on[l][k] || !w->on[l][k] || m->sc[l] != w->sc[l] || m->help[l] != w->help[l]) continue;
            int wide = m->sc[l] & 1 ? 512 : 256, dh = ((m->h[l][k] - w->h[l][k]) % wide + wide + wide / 2) % wide - wide / 2, help = m->help[l];
            int in = moved_by(m->in[l][k], m->l, w->in[l][k], w->l, 0, 256);
            int left = moved_by(m->out[l][k], m->l, w->out[l][k], w->l, m->l > w->l ? m->l : w->l, 0), right = moved_by(m->out[l][k], m->l, w->out[l][k], w->l, 256, m->r < w->r ? m->r : w->r);
            if (k == 0) { mv_count[l][help].frames++; mv_count[l][help].way += (unsigned long)abs(dh); mv_count[l][help].camera += (unsigned long)abs(dcam); }
            mv_count[l][help].known_in += in != 99; mv_count[l][help].known_out += left != 99; mv_count[l][help].known_out += right != 99;
#define MV(kind, size, what, a, b) do { if (!counted[kind]++) { mv_count[l][help].n[kind]++; if (abs(size) > mv_count[l][help].most[kind]) mv_count[l][help].most[kind] = abs(size); moves_tell(kind, l, mv_line[k], what, a, b, m, w); } } while (0)
            if (dview && help != HELP_LEVEL) { MV(MV_SLIDE, dview, "the view has moved by, the layer's scroll by", dview, dh); if (k == 0) mv_count[l][help].slide_way += (unsigned long)abs(dview); }
            if (m->t != w->t && help != HELP_LEVEL) MV(MV_VSLIDE, m->t - w->t, "the view has moved down by, the camera by", m->t - w->t, m->camera_y - w->camera_y);
            if (in != 99 && abs(in) > 2 * abs(dcam) + 2) MV(MV_OWN, in, "the console's part has moved by, the camera by", in, dcam);
            if (in != 99 && left != 99 && left != in) MV(MV_APART, left - in, "the part at the left has moved by, the console's by", left, in);
            if (in != 99 && right != 99 && right != in) MV(MV_APART, right - in, "the part at the right has moved by, the console's by", right, in);
            if (abs(dh) > abs(dcam) + 8) MV(MV_STEP, dh, "the scroll has changed by, the camera by", dh, dcam);
            /* in the window: a pixel of the part beside the console's stands at x - view_l. A console with the view's width has its camera at camera + view_l + wide_x */
            for (int side = 0; side < 2 && help == HELP_NONE; side++) {
                int beside = side ? right : left, wider = dcam + dview;
                if (beside == 99) continue;
                mv_count[l][help].window_told++;
                if (!wider && beside - dview) MV(MV_STOOD, beside - dview, "the wider camera stood, the backdrop moved in the window by; the view by", beside - dview, dview);
                if (abs(beside - dview) > abs(wider) + 1) MV(MV_WINDOW, beside - dview, "the backdrop moved in the window by, the wider camera by", beside - dview, wider);
            }
        }
    }
    mv_now = !mv_now;
}
static void moves_end(void)
{
    printf("TORN %lu lines of a backdrop drawn apart from the line above\n", wide_torn);
    static const char *help_name[8] = {"none", "level", "back", "steam", "room", "5", "6", "7"};
    for (int l = 0; l < 3; l++) for (int h = 0; h < 8; h++) {
        if (!mv_count[l][h].frames) continue;
        printf("MOVES bg%d help %s: %lu pictures, scroll %lu for the camera's %lu (factor %.2f); rows told: console's part %lu, beside %lu; SLIDE %lu pictures (%lu pixels in all, most %ld), OWN %lu (most %ld), APART %lu (most %ld), STEP %lu (most %ld), VSLIDE %lu; in the window, %lu rows told: STOOD %lu (most %ld), WINDOW %lu (most %ld)\n",
               l + 1, help_name[h], mv_count[l][h].frames, mv_count[l][h].way, mv_count[l][h].camera, mv_count[l][h].camera ? (double)mv_count[l][h].way / (double)mv_count[l][h].camera : 0.0, mv_count[l][h].known_in, mv_count[l][h].known_out,
               mv_count[l][h].n[MV_SLIDE], mv_count[l][h].slide_way, mv_count[l][h].most[MV_SLIDE], mv_count[l][h].n[MV_OWN], mv_count[l][h].most[MV_OWN], mv_count[l][h].n[MV_APART], mv_count[l][h].most[MV_APART], mv_count[l][h].n[MV_STEP], mv_count[l][h].most[MV_STEP], mv_count[l][h].n[MV_VSLIDE], mv_count[l][h].window_told, mv_count[l][h].n[MV_STOOD], mv_count[l][h].most[MV_STOOD], mv_count[l][h].n[MV_WINDOW], mv_count[l][h].most[MV_WINDOW]);
    }
}
static uint32_t second[VIDEO_H_LINES][256];
static uint8_t second_there[VIDEO_H_LINES];
static unsigned long redrawn, redrawn_other, redrawn_late;
static uint8_t late[VIDEO_H_LINES][256];
/* Rows of the backdrops' maps: which ones the console's picture has shown in this play, and which ones were drawn above and below it. A row drawn there that the console never shows in a
 * tour of the whole level is one the game does not mean to be seen (a backdrop that does not repeat downward). The layers of the level's map are left out: their rows come from the level. */
static uint8_t rows_shown[3][512], rows_beyond[3][512];
static int rows_program, rows_high[3];
static void rows_note(int line)
{
    if (!wide_in_level()) return;
    int there = !(R(0x00) & 0x80) ? R(0x2C) | R(0x2D) : 0;
    rows_program = wUploadProgram;
    for (int l = 0; l < 3; l++) {
        uint8_t sc = R(0x07 + l);
        if (!(there >> l & 1) || layer_help(l, (sc & 0x7Cu) << 8, sc) != HELP_NONE) continue;
        int row = (line + snes.vofs[l]) & (sc & 2 ? 511 : 255);
        rows_high[l] = sc & 2 ? 512 : 256;
        if (line >= 1 && line <= VIDEO_H_LINES) rows_shown[l][row] = 1; else rows_beyond[l][row] = 1;
    }
}
static void rows_end(void)
{
    for (int l = 0; l < 3; l++) {
        int beyond = 0, never = 0, shown = 0;
        for (int r = 0; r < 512; r++) { beyond += rows_beyond[l][r]; never += rows_beyond[l][r] && !rows_shown[l][r]; shown += rows_shown[l][r]; }
        if (beyond) printf("ROWS program %d bg%d: %d rows of the backdrop's map were drawn above and below the console's picture, %d of them the console's picture never showed (it showed %d of %d)\n", rows_program, l + 1, beyond, never, shown, rows_high[l]);
    }
}
static void redraw_line(int line)
{
    int y = line - 1;
    rows_note(line);
    if (y < 0 || y >= VIDEO_H_LINES) return;
    if ((second_there[y] = (uint8_t)wide_redraw(line, second[y]))) for (int x = 0; x < 256; x++) late[y][x] = (uint8_t)wide_console_late(line, x);
}
static void redraw_compare(void)
{
    const VideoPicture *p = video_picture();
    for (int y = 0; y < VIDEO_H_LINES; y++) if (second_there[y]) {
        int n = 0, first = 0, last = 0, by_late = 0;
        for (int x = 0; x < 256; x++) if (p->px[y][x] != second[y][x]) {
            if (x == 255 && wUploadProgram == HOLD_LAMP) continue;        /* drawn with the next line's registers already (video_beam.c, draw_pixels) */
            if (late[y][x]) { by_late++; continue; }       /* the console has not sent this column to its map yet: here the wide view's code is ahead of it */
            if (!n++) first = x;
            last = x;
        }
        redrawn_late += by_late != 0;
        redrawn++;
        if (n) { redrawn_other++; printf("REDRAW %lu line %d pixels %d from %d to %d camera %d %d\n", snes.frame, y, n, first, last, wCameraX, wCameraY); }
        second_there[y] = 0;
    }
}
static int side_state, side_way;                /* 0 nothing, 1 the picture is being taken, 2 this is a copy and the camera moves, 3 it takes its picture */
static int side_level;
static int one_step(uint16_t a, uint16_t b)     /* the evening of level 4 goes on while the camera moves: every part of the colour at most one step away */
{
    return !((a ^ b) & 0x8000) && abs((a & 31) - (b & 31)) <= 1 && abs((a >> 5 & 31) - (b >> 5 & 31)) <= 1 && abs((a >> 10 & 31) - (b >> 10 & 31)) <= 1;
}
/* Water, lava, rain and flags move: the copy's camera stands still and is compared picture after picture until the layer fits, at most 64 times. The best one counts; what is wrong with the
 * view's place or tiles does not become right by waiting */
enum { PICTURES_TO_WAIT = 64 };
/* A pixel that does not fit in the best picture either is "restless" if the console's own picture changed at that place while the camera stood, with the same scroll values: light shafts, honey */
static uint8_t restless[4][VIDEO_H_LINES][256], misfit[4][VIDEO_H_LINES][256];
static void note_restless(void)
{
    static Layers before;
    static int have;
    if (have) for (int l = 0; l < 4; l++) for (int y = 0; y < VIDEO_H_LINES; y++)
        if (before.h[l][y] == there.h[l][y] && before.v[l][y] == there.v[l][y]) for (int x = 0; x < 256; x++) restless[l][y][x] |= before.color[l][y][x - there.l] != there.color[l][y][x - there.l];
    before = there; have = 1;
}
static int compare_sides(int last)              /* 1 = all layers fitted */
{
    static struct { unsigned long n, differ, step, moved, own_n, own_differ; int x, y, picture; } best[4];
    static unsigned long most[4];
    static int picture;
    int all = 1;
    static uint8_t bad[VIDEO_H_LINES][256];
    picture++;
    note_restless();
    if (picture == 1 && side_way >= 2) printf("SIDEWENT %d %s %lu: camera %d %d, view %d to %d, room %d to %d; the copy's camera %d %d\n", side_level, side_way == 2 ? "up" : "down", now, here.camera_x, here.camera_y, here.t, here.b, here.room_t, here.room_b, there.camera_x, there.camera_y);
    static const char *const way[] = {"left", "right", "up", "down"};
    for (int l = 0; l < 4; l++) {
        unsigned long n = 0, differ = 0, step = 0, moved = 0, own_n = 0, own_differ = 0; int first_x = 0, first_y = 0;
        memset(bad, 0, sizeof bad);
        /* above and below: each line there has, somewhere in the copy's picture, the line of the map that it shows; the map repeats after as many lines as it is high */
        if (side_way >= 2) for (int y = side_way == 2 ? here.t : VIDEO_H_LINES; y < (side_way == 2 ? 0 : here.b); y++) {
            int at = AT(y), high = here.sc[l][at] & 2 ? 512 : 256, y2 = -1;
            if (y < here.room_t || y >= here.room_b || !(here.screens[at] >> l & 1)) continue;
            int went = there.camera_y - here.camera_y, k0 = y - went < 0 ? 0 : y - went, k1 = y < VIDEO_H_LINES ? y : VIDEO_H_LINES - 1;       /* a layer moves as far as the camera, or less */
            if (went < 0) { k0 = y < 0 ? 0 : y; k1 = y - went < VIDEO_H_LINES ? y - went : VIDEO_H_LINES - 1; }
            for (int k = k0; k <= k1 && y2 < 0; k++) if (!((k + there.v[l][k] - y - here.v[l][at]) & (high - 1)) && (there.screens[k] >> l & 1) && there.sc[l][k] == here.sc[l][at]) y2 = k;
            if (y2 < 0) { moved++; continue; }
            int by = (int16_t)(there.h[l][y2] - here.h[l][at]);
            for (int x2 = 0; x2 < 256; x2++) {
                int x = x2 + by;
                if (x < here.l || x >= here.l + 256 + 2 * wide_x || x < here.room_l || x >= here.room_r || x < here.shown_l[at] || x >= here.shown_r[at]) continue;      /* (only what is shown) */
                n++;
                uint16_t a = here.color[l][at][x - here.l], b = there.color[l][y2][x2 - there.l];
                if (a != b && one_step(a, b)) step++;
                else if (a != b) {
                    bad[y2][x2] = 1;
                    if (!differ++) { first_x = x; first_y = y; }
                    if (sides_every & 1 && last && differ < 40) printf("  bg%d x %d y %d: %04X there x %d y %d %04X; scroll %d %d there %d %d; camera %d %d there %d %d\n", l + 1, x, y, a, x2, y2, b,
                                                          here.h[l][at], here.v[l][at], there.h[l][y2], there.v[l][y2], here.camera_x, here.camera_y, there.camera_x, there.camera_y);
                }
            }
        }
        else for (int y = 0; y < VIDEO_H_LINES; y++) {
            int up = ((there.v[l][y] - here.v[l][y] + 128) & 255) - 128, y2 = y - up;     /* the same line of the map: maps repeat after 256 lines, and the camera has moved less */
            if (!(here.screens[y] >> l & 1)) continue;
            if (y2 < 0 || y2 >= VIDEO_H_LINES || !(there.screens[y2] >> l & 1) || here.sc[l][y] != there.sc[l][y2] || there.v[l][y2] != there.v[l][y]) { moved++; continue; }
            int by = (int16_t)(there.h[l][y2] - here.h[l][y]);
            int hidden = l == 2 && here.program == 19 ? 24 : 0;      /* hot air: the console's map repeats, too, and a window hides up to 24 pixels where that would be seen */
            for (int x2 = hidden; x2 < 256 - hidden; x2++) {
                int x = x2 + by;
                if (x >= 0 && x < 256 && x >= here.l && x < here.l + 256 + 2 * wide_x) {      /* both are the console's own: what differs here changes by itself */
                    uint16_t a = here_own[l][y][x - here.l], b = there.color[l][y2][x2 - there.l];
                    own_n++; own_differ += a != b && !one_step(a, b);
                    continue;
                }
                if (x < here.l || x >= here.l + 256 + 2 * wide_x || x < here.room_l || x >= here.room_r ) continue;
                n++;
                uint16_t a = here.color[l][y][x - here.l], b = there.color[l][y2][x2 - there.l];
                if (a != b && one_step(a, b)) step++;
                else if (a != b) {
                    bad[y2][x2] = 1;
                    if (!differ++) { first_x = x; first_y = y; }
                    if (sides_every & 1 && last && differ < 40) printf("  bg%d x %d y %d: %04X there x %d y %d %04X; scroll %d %d there %d %d; camera %d %d there %d %d\n", l + 1, x, y, here.color[l][y][x - here.l], x2, y2, there.color[l][y2][x2 - there.l],
                                                          here.h[l][y], here.v[l][y], there.h[l][y2], there.v[l][y2], here.camera_x, here.camera_y, there.camera_x, there.camera_y);
                }
            }
        }
        if (n > most[l]) most[l] = n;           /* (the layers move while one waits, and fewer pixels may be there to compare) */
        if (picture == 1 || (n * 4 >= most[l] && n && (differ + step) * best[l].n < (best[l].differ + best[l].step) * n)) { best[l].n = n; best[l].differ = differ; best[l].step = step; best[l].moved = moved; best[l].own_n = own_n; best[l].own_differ = own_differ; best[l].x = first_x; best[l].y = first_y; best[l].picture = picture; memcpy(misfit[l], bad, sizeof bad); }
        all &= !best[l].differ && !best[l].step;
    }
    if (last || all) for (int l = 0; l < 4; l++) if (best[l].n || best[l].moved) {
        unsigned long by_itself = 0;
        for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < 256; x++) by_itself += misfit[l][y][x] & restless[l][y][x];
        printf("SIDE %d %s %lu bg%d map %02X compared %lu differ %lu step %lu lines without a partner %lu first %d,%d picture %d own %lu differ %lu restless %lu\n", side_level, way[side_way], now, l + 1, here.sc[l][100],
               best[l].n, best[l].differ, best[l].step, best[l].moved, best[l].x, best[l].y, best[l].picture, best[l].own_n, best[l].own_differ, by_itself);
    }
    fflush(stdout);
    return all;
}
static void sides_logic(void)
{
    static int moving, still, taken;
    static long aim_x, aim_y;
    if (side_state == 0) {
        if (!in_level() || now % (unsigned)sides_every || !wide_in_level() || (room_l == 0 && room_r == 256 && room_t == 0 && room_b == VIDEO_H_LINES) || wFrameCounter == 0) return;
        probe = &here; probe_inside = 0; side_state = 1; taken = 0;
        return;
    }
    if (side_state != 2) return;
    /* a copy: the camera goes 3 pixels a frame, then stands for a moment */
    if (!moving) {      /* as far as the strip reaches: at a room's edge one is twice as wide */
        moving = 1; aim_x = eye_x = here.camera_x + 128; aim_y = eye_y = here.camera_y + 112; wide_test_no_buttons = 1;
        if (side_way == 0) aim_x += here.l < 0 ? here.l - 8 : 0;
        if (side_way == 1) aim_x += here.l + 2 * wide_x > 0 ? here.l + 2 * wide_x + 8 : 0;
        if (side_way == 2) aim_y += here.t - 8;
        if (side_way == 3) aim_y += here.b - VIDEO_H_LINES + 8;
    }
    long d = aim_x - eye_x, e = side_way >= 2 ? aim_y - 112 - (long)ram16(0x17C0) : 0;       /* up and down the camera does not stand where it is told to look: the eye goes on until it does */
    static long stuck_at; static int stuck;
    if (e && ram16(0x17C0) == stuck_at) { if (++stuck > 40) e = 0; } else { stuck = 0; stuck_at = ram16(0x17C0); }       /* (or cannot go on: a room's edge) */
    eye_x += d > 3 ? 3 : d < -3 ? -3 : d;
    eye_y += e > 3 ? 3 : e < -3 ? -3 : e;
    d |= e;
    look_there();
    if (!d && ++still == 12) { probe = &there; probe_inside = 1; side_state = 3; }
    if (moving == 250 && side_way >= 2 && side_state == 2) { probe = &there; probe_inside = 1; side_state = 3; }       /* the camera does not come to rest (a Kong is carried along): the picture of where it is */
    if (++moving > 300) { if (side_state != 3) printf("SIDE %d copy ended badly\n", side_level); fflush(stdout); _exit(0); }
    (void)taken;
}
static void sides_vblank(void)
{
    static int pictures;
    video_picture();                            /* the last line is drawn now */
    if (side_state == 3 && ++pictures >= 3) { if (compare_sides(pictures == 2 + PICTURES_TO_WAIT) || pictures == 2 + PICTURES_TO_WAIT) _exit(0); return; }
    if (side_state != 1 || ++pictures < 3) return;
    pictures = 0; probe = NULL; side_level = snes.wram[0xD3];
    fflush(stdout);
    for (side_way = 0; side_way < 4; side_way++) {
        if (side_way == 0 && here.l >= 0) continue;
        if (side_way == 1 && here.l + 2 * wide_x <= 0) continue;
        if (side_way == 2 && (here.t >= 0 || here.room_t >= 0)) continue;
        if (side_way == 3 && (here.b <= VIDEO_H_LINES || here.room_b <= VIDEO_H_LINES)) continue;
        pid_t child = fork();
        if (child < 0) { perror("fork"); exit(1); }
        if (!child) { side_state = 2; check = track = 0; return; }
        int status;
        waitpid(child, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status)) printf("SIDE %d copy ended badly\n", side_level);
    }
    side_state = 0;
}

/* ---- cost ---- */
static unsigned *took, took_n;
static int by_size(const void *a, const void *b) { unsigned x = *(const unsigned *)a, y = *(const unsigned *)b; return (x > y) - (x < y); }
static void cost_note(void)
{
    static struct timespec last;
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    if ((last.tv_sec | last.tv_nsec) && in_level()) {
        if (!(took_n & 4095) && !(took = realloc(took, (took_n + 4096) * sizeof *took))) exit(1);
        took[took_n++] = (unsigned)((t.tv_sec - last.tv_sec) * 1000000 + (t.tv_nsec - last.tv_nsec) / 1000);
    }
    last = t;
}

/* ---- is the join seen? ---- */
enum { JUMP = 48, AROUND = 8, SEEN = 40 };
static int jumps(const WidePicture *w, int x)    /* lines in which the colour jumps between column x - 1 and x */
{
    int n = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) {
        uint32_t a = w->px[w->top + y][x - 1], b = w->px[w->top + y][x];
        if (wide_counter_at(y, x) || wide_counter_at(y, x - 1)) continue;
        n += abs((int)(a >> 16 & 255) - (int)(b >> 16 & 255)) + abs((int)(a >> 8 & 255) - (int)(b >> 8 & 255)) + abs((int)(a & 255) - (int)(b & 255)) > JUMP;
    }
    return n;
}
static int jumps_down(const WidePicture *w, int y)   /* columns in which the colour jumps between row y - 1 and y of the wide picture */
{
    int n = 0;
    for (int x = 0; x < w->w; x++) {
        uint32_t a = w->px[y - 1][x], b = w->px[y][x];
        if (wide_counter_at(y - w->top, x) || wide_counter_at(y - 1 - w->top, x)) continue;
        n += abs((int)(a >> 16 & 255) - (int)(b >> 16 & 255)) + abs((int)(a >> 8 & 255) - (int)(b >> 8 & 255)) + abs((int)(a & 255) - (int)(b & 255)) > JUMP;
    }
    return n;
}
static void look_for_seams(const WidePicture *w)
{
    for (int side = 0; side < 2; side++) {
        int x = w->left + side * 256, most = 0;
        if (side ? room_r < 256 + AROUND + 1 || view_r < 256 + AROUND + 1 : room_l > -AROUND - 1 || view_l > -AROUND - 1) continue;      /* a border */
        for (int d = 1; d <= AROUND; d++) { int a = jumps(w, x - d), b = jumps(w, x + d); if (a > most) most = a; if (b > most) most = b; }
        int here = jumps(w, x);
        if (here > most + SEEN) printf("SEAM %lu %s %d %d\n", snes.frame, side ? "right" : "left", here, most);
    }
    for (int side = 0; side < 2; side++) {      /* and the joins above and below */
        int y = w->top + side * VIDEO_H_LINES, most = 0;
        if (side ? room_b < VIDEO_H_LINES + AROUND + 1 || view_b < VIDEO_H_LINES + AROUND + 1 : room_t > -AROUND - 1 || view_t > -AROUND - 1) continue;
        for (int d = 1; d <= AROUND; d++) { int a = jumps_down(w, y - d), b = jumps_down(w, y + d); if (a > most) most = a; if (b > most) most = b; }
        int here = jumps_down(w, y);
        if (here > most + SEEN) printf("SEAM %lu %s %d %d\n", snes.frame, side ? "below" : "above", here, most);
    }
}

/* ---- what a level does line by line, and with the camera's height ---- */
enum { ST_REGS = 31, ST_LEVELS = 256 };
static const char *const st_name[ST_REGS] = {"2100", "2105", "2107", "2108", "2109", "210A", "210B", "210C", "bg1x", "bg2x", "bg3x", "bg4x", "bg1y", "bg2y", "bg3y", "bg4y", "2123", "2124", "2125", "2126", "2127", "2128", "2129",
                                              "212C", "212D", "212E", "212F", "2130", "2131", "fixed", "colour0"};
static uint16_t st_line[VIDEO_H_LINES + 1][ST_REGS];
static struct {
    unsigned long frames, varies[ST_REGS];
    int top[ST_REGS], bottom[ST_REGS], steps[ST_REGS];      /* fewest equal lines at the top, at the bottom; most changes in a picture */
    int program, format, flags, rooms_told;
    int cam_lo, cam_hi, camx_lo, camx_hi;
    struct { int v_lo, v_hi, v224_lo, v224_hi, sc, on, d_lo, d_hi; } layer[4];       /* scroll in line 1 at the camera's lowest and highest y; d: scroll - camera, its range */
} st[ST_LEVELS];
static int number(const char *name);
static void study_line(int line)
{
    if (line < 1 || line > VIDEO_H_LINES) return;
    uint16_t *v = st_line[line];
    static const uint8_t reg[8] = {0x00, 0x05, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C};
    for (int i = 0; i < 8; i++) v[i] = R(reg[i]);
    for (int l = 0; l < 4; l++) { v[8 + l] = snes.hofs[l]; v[12 + l] = snes.vofs[l]; }
    for (int i = 0; i < 7; i++) v[16 + i] = R(0x23 + i);
    for (int i = 0; i < 6; i++) v[23 + i] = R(0x2C + i);
    v[29] = (uint16_t)(snes.fixed_r | snes.fixed_g << 5 | snes.fixed_b << 10); v[30] = color16(0);
    static int dump = -1;                       /* WIDE_DUMP=n: the values of every line of each n-th picture in a level */
    if (dump < 0) dump = number("WIDE_DUMP");
    if (dump && line == VIDEO_H_LINES && wide_in_level() && snes.frame % (unsigned)dump == 0) {
        printf("DUMP %lu program %d camera %d %d water %d\n", snes.frame, wUploadProgram, wCameraX, wCameraY, (int16_t)M16(0x0D4E));
        for (int i = 8; i < ST_REGS; i++) {
            int changes = 0;
            for (int y = 2; y <= VIDEO_H_LINES; y++) changes += st_line[y][i] != st_line[y - 1][i];
            if (!changes) continue;
            printf("DUMP %s:", st_name[i]);
            for (int y = 1; y <= VIDEO_H_LINES; y++) if (y == 1 || st_line[y][i] != st_line[y - 1][i]) printf(" %d:%X", y, st_line[y][i]);
            printf("\n");
        }
    }
}
static void study_picture(void)
{
    if (!wide_in_level() || (R(0x00) & 0x80) || !(R(0x00) & 15)) return;
    int n = M8(0xD3), cy = wCameraY, cx = wCameraX;
    __typeof__(st[0]) *q = &st[n];
    if (!q->frames++) { q->cam_lo = q->cam_hi = cy; q->camx_lo = q->camx_hi = cx; for (int i = 0; i < ST_REGS; i++) q->top[i] = q->bottom[i] = VIDEO_H_LINES; }
    q->program = wUploadProgram; q->format = M16(0x0AB4); q->flags = wStageFlags;
    if (!q->rooms_told && M16(0x0ABA) && M16(0x0ABA) <= 0xFE) {
        q->rooms_told = 1;
        for (int o = 2; o <= M16(0x0ABA); o += 2) printf("STUDYROOM %d %d: x %d to %d, y %d to %d, kind %02X\n", n, o / 2, M16(0x8D28 + o), M16(0x8E28 + o), M16(0x8F28 + o), M16(0x9028 + o), M16(0x9128 + o) & 0xFF);
    }
    for (int i = 0; i < ST_REGS; i++) {
        int top = 1, bottom = 1, steps = 0;
        while (top < VIDEO_H_LINES && st_line[1 + top][i] == st_line[1][i]) top++;
        while (bottom < VIDEO_H_LINES && st_line[VIDEO_H_LINES - bottom][i] == st_line[VIDEO_H_LINES][i]) bottom++;
        for (int y = 2; y <= VIDEO_H_LINES; y++) steps += st_line[y][i] != st_line[y - 1][i];
        if (!steps) continue;
        q->varies[i]++;
        if (top < q->top[i]) q->top[i] = top;
        if (bottom < q->bottom[i]) q->bottom[i] = bottom;
        if (steps > q->steps[i]) q->steps[i] = steps;
    }
    int mode = R(0x05) & 7, first = q->frames == 1;
    for (int l = 0; l < 4 && mode < 2 && LAYER[mode][l].bpp; l++) {
        int v = st_line[1][12 + l], v224 = st_line[VIDEO_H_LINES][12 + l], d = (int16_t)(v - cy);
        if (!((R(0x2C) | R(0x2D)) >> l & 1)) continue;
        if (!q->layer[l].on) { q->layer[l].on = 1; q->layer[l].d_lo = q->layer[l].d_hi = d; q->layer[l].v_lo = q->layer[l].v_hi = v; q->layer[l].v224_lo = q->layer[l].v224_hi = v224; }
        q->layer[l].sc = R(0x07 + l);
        if (cy <= q->cam_lo || first) { q->layer[l].v_lo = v; q->layer[l].v224_lo = v224; }
        if (cy >= q->cam_hi || first) { q->layer[l].v_hi = v; q->layer[l].v224_hi = v224; }
        if (d < q->layer[l].d_lo) q->layer[l].d_lo = d;
        if (d > q->layer[l].d_hi) q->layer[l].d_hi = d;
    }
    if (cy < q->cam_lo) q->cam_lo = cy;
    if (cy > q->cam_hi) q->cam_hi = cy;
    if (cx < q->camx_lo) q->camx_lo = cx;
    if (cx > q->camx_hi) q->camx_hi = cx;
}
static void study_end(void)
{
    for (int n = 0; n < ST_LEVELS; n++) {
        const __typeof__(st[0]) *q = &st[n];
        if (!q->frames) continue;
        printf("STUDY %d: program %d, map format %X, stage flags %X, %lu pictures, camera x %d to %d, y %d to %d\n", n, q->program, q->format, q->flags, q->frames, q->camx_lo, q->camx_hi, q->cam_lo, q->cam_hi);
        for (int l = 0; l < 4; l++) if (q->layer[l].on)
            printf("STUDYLAYER %d bg%d: map %02X, scroll in line 1 at the camera's lowest y %d, at its highest %d; in line 224: %d, %d; scroll - camera from %d to %d\n", n, l + 1, q->layer[l].sc, q->layer[l].v_lo, q->layer[l].v_hi,
                   q->layer[l].v224_lo, q->layer[l].v224_hi, q->layer[l].d_lo, q->layer[l].d_hi);
        for (int i = 0; i < ST_REGS; i++) if (q->varies[i])
            printf("STUDYLINES %d %s: in %lu pictures; fewest equal lines at the top %d, at the bottom %d; most changes %d\n", n, st_name[i], q->varies[i], q->top[i], q->bottom[i], q->steps[i]);
    }
}

/* ---- do the counters stand in the corners of the view? ----
 * Judged: pixels of counters in the corners of the console's picture (48 x 40 pixels each), where the rule is plain: the same distance to the corner of what is shown. */
static struct { unsigned long pictures, with, judged, wrong, sliding, far, colors; } huds;
static void check_hud(void)
{
    if (!wide_in_level()) return;
    int l = view_l > room_l ? view_l : room_l, r = view_r < room_r ? view_r : room_r, t = view_t > room_t ? view_t : room_t, b = view_b < room_b ? view_b : room_b;
    huds.pictures++;
    if (l == 0 && r == 256 && t == 0 && b == VIDEO_H_LINES) return;         /* nothing but the console's picture is shown */
    if (hud_l != l || hud_r != r || hud_t != t || hud_b != b) { huds.sliding++; return; }
    const VideoPicture *p = video_picture();
    const WidePicture *w = wide_picture();
    unsigned long judged = 0, wrong = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < 256; x++) {
        int id = wide_fixed_at(y, x);
        if (!id || oam_owner[id - 1] != OWNER_NONE || (x >= 48 && x < 208) || (y >= 40 && y < 184)) continue;
        int to_x = x < 48 ? l + x : r - 256 + x, to_y = y < 40 ? t + y : b - VIDEO_H_LINES + y;
        judged++;
        wrong += wide_fixed_put_at(to_y, to_x - view_l) != id;
        huds.colors += w->px[to_y - view_t][to_x - view_l] != p->px[y][x];
    }
    huds.with += judged != 0; huds.judged += judged; huds.wrong += wrong;
    huds.far += judged && (l <= -16 || r >= 272);
    if (wrong) printf("HUDBAD %lu: %lu of %lu pixels of counters are not where they belong; shown %d to %d, the console's picture 0 to 256\n", snes.frame, wrong, judged, l, r);
}

/* ---- */
static void check_picture(void)
{
    int moved = 0, differ = wide_extra ? wide_middle_differs(&moved) : 0;
    const VideoPicture *p = video_picture();
    uint64_t h = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) h = mix(h, p->px[y], (size_t)p->w * 4);
    printf("PIC %lu %016llX %d %d\n", snes.frame, (unsigned long long)h, differ, moved);
    if (!wide_extra) return;
    int behind = wide_lines_left_behind();
    if (behind) printf("BEHIND %lu %d sprites of counters that the console shows are nowhere in the view\n", snes.frame, behind);
    const WidePicture *w = wide_picture();
    int in = wide_in_level(), wrong = 0;
    if (w->w != 256 + 2 * wide_x) return;
    for (int y = view_t; y < view_b; y++) for (int x = 0; x < w->w; x++) {
        int at = x + view_l;
        if ((at >= 0 && at < 256 && y >= 0 && y < VIDEO_H_LINES) || wide_counter_at(y, x)) continue;           /* (while the view slides a counter, which keeps its place in the window, may stand on the border) */
        if ((!in || at < room_l || at >= room_r || y < room_t || y >= room_b) && w->px[y - view_t][x] != 0xFF000000u) wrong++;
    }
    uint64_t all = 0, sides = 0;
    for (int y = 0; y < w->h; y++) all = mix(all, w->px[y], (size_t)w->w * 4);
    for (int y = 0; y < w->h; y++) {
        if (y < w->top || y >= w->top + VIDEO_H_LINES) { sides = mix(sides, w->px[y], (size_t)w->w * 4); continue; }
        sides = mix(sides, w->px[y], (size_t)w->left * 4); sides = mix(sides, w->px[y] + w->left + 256, (size_t)(w->w - w->left - 256) * 4);
    }
    printf("ALL %lu %016llX\nSIDES %lu %016llX\n", snes.frame, (unsigned long long)all, snes.frame, (unsigned long long)sides);
    if (wrong) printf("BEYOND %lu %d\n", snes.frame, wrong);
    if (in) look_for_seams(w);
}
void wide_test_vblank(void)
{
    if (cost) cost_note();
    if (check) check_picture();
    if (hud && wide_extra) check_hud();
    if (study && wide_extra) { video_picture(); study_picture(); }
    if (keep && wide_extra) {                   /* a picture of the time to come, as "less button delay" makes one, with other memory: nothing of it may stay */
        static uint8_t ram[sizeof snes.wram];
        memcpy(ram, snes.wram, sizeof ram);
        wide_keep();
        for (int i = 0; i < 3; i++) { for (int k = 0; k < 0x1700; k++) snes.wram[k] ^= (uint8_t)(k * 7 + i); wide_logic_done(); wide_frame_begins(); wide_frame_begins(); }
        if (keep != 2) wide_put_back();
        memcpy(snes.wram, ram, sizeof ram);
    }
    if (redraw) redraw_compare();
    if (track && wide_extra) { static unsigned long seen; if (wide_counts.shown != seen) { seen = wide_counts.shown; track_frame(); } }
    if (sides_every) sides_vblank();
    if (wobble && wide_extra && wide_in_level()) {                 /* the view's size changes with every picture, as "Zoom out" that follows the room changes it */
        int k = (int)(snes.frame % (unsigned)(2 * wobble)), less = k < wobble ? k : 2 * wobble - k, x = wobble_x - less, y = wobble_y - less;
        wide_resize(x < 1 ? 1 : x, wobble_y ? y < 1 ? 1 : y : 0);
    }
}
void wide_test_logic(unsigned long logic_frame)
{
    now = logic_frame;
    how_far();
    if (check == 1) {
        uint8_t *b;
        size_t n = state_save(&b, 0);
        printf("MEM %lu %016llX\n", now, (unsigned long long)mix(0, b, n));
        free(b);
    }
    if (tour_speed && side_state < 2) tour();
    if (sides_every) sides_logic();
}
static void at_the_end(void)
{
    if (redraw) rows_end();
    if (cost && took_n > 200) {
        double sum = 0;
        unsigned *c = took + 100, n = took_n - 100;
        for (unsigned i = 0; i < n; i++) sum += c[i];
        qsort(c, n, sizeof *c, by_size);
        printf("COST %u pictures in levels: mean %.0f, median %u, 99 %% below %u, most %u microseconds\n", n, sum / n, c[n / 2], c[n - 1 - n / 100], c[n - 1]);
    }
    if (check || track) for (int i = 0; i < 256; i++) if (played[i].frames) printf("PLAYED level %d for %lu frames, the camera went %lu pixels\n", i, played[i].frames, played[i].way);
    if (study) study_end();
    if (moves) moves_end();
    if (hud) printf("HUD pictures in levels %lu, with counters in a corner %lu (of them %lu with 16 pixels or more beside the console's picture), pixels judged %lu, wrong %lu; not judged: %lu pictures while the edges slide; %lu pixels have another colour there than in the console's picture\n", huds.pictures, huds.with, huds.far, huds.judged, huds.wrong, huds.sliding, huds.colors);
    if (redraw) printf("REDRAWN %lu lines, %lu differ; %lu more where the console's map is late\n", redrawn, redrawn_other, redrawn_late);
    if (wide_extra && side_state < 2) {
        const WideCounts *c = &wide_counts;
        printf("COUNTS level %d frames %lu wide %lu shifted %lu narrow %lu slides %lu sprites known %lu unknown %lu alive %lu standins %lu ghosts %lu bananas %lu cone %lu other %lu\n", snes.wram[0xD3], c->frames, c->wide, c->shifted,
               c->narrow, c->slides, c->oam_known, c->oam_unknown, c->alive, c->standins, c->ghosts, c->bananas, c->cone_lines, c->cone_other);
        if (wide_hold) printf("HOLD %d: %lu lines of the console's picture drawn as lines beyond an edge, %lu pixels, %lu differ in %lu lines; %lu lines not drawn (the edge's lines do not repeat, or the water), %lu times the console's last line left out (it stands apart); %lu pictures higher than the console's\n",
                              wide_hold, c->hold_lines, c->hold_pixels, c->hold_differ, c->hold_bad, c->hold_not, c->hold_apart, c->tall);
    }
}
int wide_test_no_shot(void) { return level_shots && (!in_level() || !wide_in_level() || !(snes.ppureg[0] & 15) || ram16(0x24) != 0x8819); }
static int number(const char *name) { const char *p = getenv(name); return p ? atoi(p) : 0; }
void wide_test_init(void)
{
    int extra = number("WIDE"), tall = number("WIDE_TALL");
    if (extra < 0 || extra > WIDE_MOST || tall < 0 || tall > TALL_MOST) { fprintf(stderr, "WIDE: 0 to %d, WIDE_TALL: 0 to %d\n", WIDE_MOST, TALL_MOST); exit(1); }
    wide_set_view(extra, tall);
    wide_fault = number("WIDE_FAULT");
    video_all_sprites = number("ALL_SPRITES");
    check = number("WIDE_CHECK"); tour_speed = number("WIDE_TOUR"); track = number("WIDE_TRACK"); sides_every = number("WIDE_SIDES"); cost = number("WIDE_COST"); keep = number("WIDE_KEEP");
    wide_mark_all = hud = number("WIDE_HUD");
    wide_hold = number("WIDE_HOLD");
    wide_shift = number("WIDE_SHIFT");
    wide_whole = number("WIDE_WHOLE");
    wobble = number("WIDE_WOBBLE"); wobble_x = extra; wobble_y = tall;
    if (check || track || sides_every || cost || hud || wide_hold) video_on = 1;
    if (sides_every) wide_line_hook = probe_line;
    if ((moves = number("WIDE_MOVES"))) { wide_line_hook = moves_line; video_on = 1; }
    if ((study = number("WIDE_STUDY"))) { wide_line_hook = study_line; video_on = 1; }
    level_shots = number("WIDE_SHOTS");
    if ((redraw = number("WIDE_REDRAW"))) { wide_line_hook = redraw_line; video_on = 1; }
    atexit(at_the_end);
}
