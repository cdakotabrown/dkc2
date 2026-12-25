/* Tests of the wide view (video_wide.h), for tools/check_wide.py. Environment variables:
 *   WIDE=43 or 71      on, so many pixels more on each side
 *   WIDE_CHECK=1       "MEM <logic frame> <hash>": the whole machine as a saved state has it, sound CPU too, after each logic frame; "PIC <frame> <hash of the console's picture>
 *                      <pixels of it that the wide picture has otherwise> <pixels where a counter was moved, not compared>" for each picture; "BEYOND" for a pixel outside of the room; "BEHIND" for a counter that stayed where it was; "ALL <frame> <hash>": the whole wide picture.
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
static int level_shots, redraw, check, tour_speed, track, sides_every, cost, keep;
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
typedef struct { uint16_t color[4][VIDEO_H_LINES][WIDEST]; uint16_t h[4][VIDEO_H_LINES], v[4][VIDEO_H_LINES], screens[VIDEO_H_LINES]; uint8_t sc[4][VIDEO_H_LINES]; int camera_x, camera_y, l, room_l, room_r, program; } Layers;
static Layers here, there;
static uint16_t here_own[4][VIDEO_H_LINES][WIDEST];      /* and what the console itself has there */
static Layers *probe;
static int probe_inside;
static void probe_line(int line)
{
    if (!probe) return;
    int y = line - 1;
    if (!probe_inside) for (int l = 0; l < 4; l++) wide_layer_alone(l, line, 1, here_own[l][y]);
    for (int l = 0; l < 4; l++) { wide_layer_alone(l, line, probe_inside, probe->color[l][y]); probe->h[l][y] = snes.hofs[l]; probe->v[l][y] = snes.vofs[l]; probe->sc[l][y] = R(0x07 + l); }
    probe->screens[y] = (uint16_t)((R(0x2C) | R(0x2D)) & (R(0x00) & 0x80 ? 0 : 15));
    probe->camera_x = wCameraX; probe->camera_y = wCameraY; probe->l = view_l; probe->room_l = room_l; probe->room_r = room_r; probe->program = wUploadProgram;
}
static uint32_t second[VIDEO_H_LINES][256];
static uint8_t second_there[VIDEO_H_LINES];
static unsigned long redrawn, redrawn_other, redrawn_late;
static uint8_t late[VIDEO_H_LINES][256];
static void redraw_line(int line)
{
    int y = line - 1;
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
    static const char *const way[] = {"left", "right"};
    for (int l = 0; l < 4; l++) {
        unsigned long n = 0, differ = 0, step = 0, moved = 0, own_n = 0, own_differ = 0; int first_x = 0, first_y = 0;
        memset(bad, 0, sizeof bad);
        for (int y = 0; y < VIDEO_H_LINES; y++) {
            int up = ((there.v[l][y] - here.v[l][y] + 128) & 255) - 128, y2 = y - up;     /* the same line of the map: maps repeat after 256 lines, and the camera has moved less */
            if (!(here.screens[y] >> l & 1)) continue;
            if (y2 < 0 || y2 >= VIDEO_H_LINES || !(there.screens[y2] >> l & 1) || here.sc[l][y] != there.sc[l][y2] || there.v[l][y2] != there.v[l][y]) { moved++; continue; }
            int by = (int16_t)(there.h[l][y2] - here.h[l][y]);
            int hidden = l == 2 && here.program == 19 ? 24 : 0;      /* hot air: the console's map repeats, too, and a window hides up to 24 pixels where that would be seen */
            for (int x2 = hidden; x2 < 256 - hidden; x2++) {
                int x = x2 + by;
                if (x >= 0 && x < 256 && x >= here.l && x < here.l + 256 + 2 * wide_extra) {      /* both are the console's own: what differs here changes by itself */
                    uint16_t a = here_own[l][y][x - here.l], b = there.color[l][y2][x2 - there.l];
                    own_n++; own_differ += a != b && !one_step(a, b);
                    continue;
                }
                if (x < here.l || x >= here.l + 256 + 2 * wide_extra || x < here.room_l || x >= here.room_r) continue;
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
    static long aim_x;
    if (side_state == 0) {
        if (!in_level() || now % (unsigned)sides_every || !wide_in_level() || (room_l == 0 && room_r == 256) || wFrameCounter == 0) return;
        probe = &here; probe_inside = 0; side_state = 1; taken = 0;
        return;
    }
    if (side_state != 2) return;
    /* a copy: the camera goes 3 pixels a frame, then stands for a moment */
    if (!moving) { moving = 1; aim_x = here.camera_x + 128 + (side_way ? (here.l + 2 * wide_extra > 0 ? here.l + 2 * wide_extra + 8 : 0) : (here.l < 0 ? here.l - 8 : 0));       /* as far as the strip reaches: at a room's edge one is twice as wide */ eye_x = here.camera_x + 128; eye_y = here.camera_y + 112; wide_test_no_buttons = 1; }
    long d = aim_x - eye_x;
    eye_x += d > 3 ? 3 : d < -3 ? -3 : d;
    look_there();
    if (!d && ++still == 12) { probe = &there; probe_inside = 1; side_state = 3; }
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
    for (side_way = 0; side_way < 2; side_way++) {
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
        uint32_t a = w->px[y][x - 1], b = w->px[y][x];
        if (wide_counter_at(y, x) || wide_counter_at(y, x - 1)) continue;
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
    if (behind) printf("BEHIND %lu %d lines with a counter that was not taken along\n", snes.frame, behind);
    const WidePicture *w = wide_picture();
    int in = wide_in_level(), wrong = 0;
    if (w->w != 256 + 2 * wide_extra) return;
    for (int y = 0; y < VIDEO_H_LINES; y++) for (int x = 0; x < w->w; x++) {
        int at = x + view_l;
        if ((at >= 0 && at < 256) || wide_counter_at(y, x)) continue;           /* (while the view slides a counter, which keeps its place in the window, may stand on the border) */
        if ((!in || at < room_l || at >= room_r) && w->px[y][x] != 0xFF000000u) wrong++;
    }
    uint64_t all = 0, sides = 0;
    for (int y = 0; y < VIDEO_H_LINES; y++) all = mix(all, w->px[y], (size_t)w->w * 4);
    for (int y = 0; y < VIDEO_H_LINES; y++) { sides = mix(sides, w->px[y], (size_t)w->left * 4); sides = mix(sides, w->px[y] + w->left + 256, (size_t)(w->w - w->left - 256) * 4); }
    printf("ALL %lu %016llX\nSIDES %lu %016llX\n", snes.frame, (unsigned long long)all, snes.frame, (unsigned long long)sides);
    if (wrong) printf("BEYOND %lu %d\n", snes.frame, wrong);
    if (in) look_for_seams(w);
}
void wide_test_vblank(void)
{
    if (cost) cost_note();
    if (check) check_picture();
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
    if (cost && took_n > 200) {
        double sum = 0;
        unsigned *c = took + 100, n = took_n - 100;
        for (unsigned i = 0; i < n; i++) sum += c[i];
        qsort(c, n, sizeof *c, by_size);
        printf("COST %u pictures in levels: mean %.0f, median %u, 99 %% below %u, most %u microseconds\n", n, sum / n, c[n / 2], c[n - 1 - n / 100], c[n - 1]);
    }
    if (check || track) for (int i = 0; i < 256; i++) if (played[i].frames) printf("PLAYED level %d for %lu frames, the camera went %lu pixels\n", i, played[i].frames, played[i].way);
    if (redraw) printf("REDRAWN %lu lines, %lu differ; %lu more where the console's map is late\n", redrawn, redrawn_other, redrawn_late);
    if (wide_extra && side_state < 2) {
        const WideCounts *c = &wide_counts;
        printf("COUNTS level %d frames %lu wide %lu shifted %lu narrow %lu slides %lu sprites known %lu unknown %lu alive %lu standins %lu ghosts %lu bananas %lu cone %lu other %lu\n", snes.wram[0xD3], c->frames, c->wide, c->shifted,
               c->narrow, c->slides, c->oam_known, c->oam_unknown, c->alive, c->standins, c->ghosts, c->bananas, c->cone_lines, c->cone_other);
    }
}
int wide_test_no_shot(void) { return level_shots && (!in_level() || !wide_in_level() || !(snes.ppureg[0] & 15) || ram16(0x24) != 0x8819); }
static int number(const char *name) { const char *p = getenv(name); return p ? atoi(p) : 0; }
void wide_test_init(void)
{
    int extra = number("WIDE");
    wide_set(extra);
    if (extra < 0 || extra > WIDE_MOST) { fprintf(stderr, "WIDE: 0 to %d\n", WIDE_MOST); exit(1); }
    wide_fault = number("WIDE_FAULT");
    video_all_sprites = number("ALL_SPRITES");
    check = number("WIDE_CHECK"); tour_speed = number("WIDE_TOUR"); track = number("WIDE_TRACK"); sides_every = number("WIDE_SIDES"); cost = number("WIDE_COST"); keep = number("WIDE_KEEP");
    if (check || track || sides_every || cost) video_on = 1;
    if (sides_every) wide_line_hook = probe_line;
    level_shots = number("WIDE_SHOTS");
    if ((redraw = number("WIDE_REDRAW"))) { wide_line_hook = redraw_line; video_on = 1; }
    atexit(at_the_end);
}
