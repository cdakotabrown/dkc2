/* What the frame programs ($80D411) run beside the objects, the camera and the sprites: rules of a level's kind (water that rises, wind, fireworks) and the HDMA tables and
 * colours that take too long for the upload. A frame program itself never returns: it ends with the frame ($808CA2) and stays the original's; docs/scene.md lists their calls. */
#include "scene.h"
#include "title.h"                              /* title_random(): the title's generator, on the same memory as the kernel's */
#include "kernel.h"
#include "object.h"

/* ---- other areas' ---- */
static void sort_sprite_list(void)     { original(0xB5A8DA, RTL); }
static void draw_status(void)          { original(0xBEC695, RTL); }        /* bananas, lives, coins: in front of all, so first */
static void draw_sprites(void)         { original(0xB59F40, RTL); }
static void update_bananas(void)       { original(0xB5F0FD, RTL); }        /* map_bananas.c */
static void draw_sprites_on_top(void)  { original(0xB59C52, RTL); }
static bool spawn_from(u16 script)     { cpu.y = script; original(0xBB842C, RTL); return !cpu.c; }     /* false = no room; the new object's address is in $68 */
static void play_sound(u16 sound)      { cpu.a = sound; original(0xB58003, RTL); }
static void start_animation(u16 number) { cpu.a = number; original(0xB9D09B, RTL); }                   /* of the object in $68 */

/* CurObject's speed + $24 goes towards + $2A by rule 7: 1/8 of the difference per frame (probably) */
static void approach_speed(void)       { cpu.a = 7; original(0xB8CFD4, RTL); }

/* $80F35B: all sprites of a frame, into OamBuffer */
#define LateSpritesUsed  W16(0x0638)
#define UploadQueueUsed  W16(0x1730)
void start_sprites(void)
{
    cpu.db = 0x80;
    for (int i = 0; i < 25; i++) {
        u16 object = W16(0x16FE + 2 * i);                   /* SpriteList: set at $BB9201 when a level begins, then only sorted */
        ASSUME(is_object_block(object));
        ASSUME(W16(object + 0x1A) < 0x8000 && W16(object + 0x1A) % 4 == 0);     /* picture: a place in the table $BC8000, as in level_sprites.c */
    }
    sort_sprite_list();
    OamPos = OAM_BUFFER;
    W16(0x56) = 0x0400;
    for (int i = 0; i < 16; i++) W16(0x0400 + 2 * i) = 0;   /* size and ninth bit of x: 2 bits for each sprite */
    draw_status();
    draw_sprites();
    update_bananas();
    if (LateSpritesUsed != 0) draw_sprites_on_top();
    UploadQueueUsed = 0;
}
NATIVE(0x80F35B, start_sprites, RTS, 0) { start_sprites(); }

/* ---- the water line ---- */

/* a place of 16 bits with its fraction before it, moved by speed/256 */
static void move_line(u16 place, u16 fraction, u16 speed)
{
    u32 v = ((u32)W16(place) << 8 | W8(fraction)) + (s16)speed;
    W8(fraction) = v;
    W16(place) = v >> 8;
}

/* $80D4FA: the water goes to WaterYWanted; nearly there, it is there */
void move_water(void)
{
    if (standing_still() || (WaterSpeedWanted | WaterSpeed) == 0) return;
    if (WaterSpeed != 0x8000) {
        CurObject = WATER_MOVER;
        approach_speed();
        move_line(0x0D4E, 0x0D4D, WaterSpeed);
        u16 rest = WaterYWanted - WaterY;
        if (rest != 0 && (s16)(rest ^ WaterSpeed) >= 0) return;            /* still on the way */
    }
    WaterY = WaterYWanted;
    WaterSpeedWanted = 0;
    WaterSpeed = 0;
    W16(0x0D4C) = 0;
}
NATIVE(0x80D4FA, move_water, RTS, 0) { move_water(); }

/* $80D4B7: splash and sound when the active Kong goes into the water or comes out */
void splash_of_active_kong(void)
{
    enum { SPLASH_IN = 0x18, SPLASH_OUT = 0x1A, SOUND_SPLASH = 0x0662 };
    ASSUME(ActiveKong == KONG1 || ActiveKong == KONG2);     /* set_active_kong() */
    bool below = (s16)(OBJ_Y(ActiveKong) - WaterY) >= 0;
    bool was_below = SceneFlags & UNDER_WATER;
    if (below) SceneFlags |= UNDER_WATER; else SceneFlags &= ~UNDER_WATER;
    if (below == was_below) return;
    CurObject = ActiveKong;
    spawn_from(below ? SPLASH_IN : SPLASH_OUT);
    play_sound(SOUND_SPLASH);
}
NATIVE(0x80D4B7, splash_of_active_kong, RTS, 0) { splash_of_active_kong(); }

/* ---- mine: the glint's colours (program 12) ---- */

static u16 part_minus(u16 color, u16 mask, u16 by, int times) { s32 v = (color & mask) - times * by; return v < 0 ? 0 : v; }
static u16 fifth(u16 v) { W16(0x38) = v >> 3; return (v >> 5) + (v >> 3) + (v >> 4 & 1); }     /* 5/32, rounded */
NATIVE(0x80D77A, fifth, RTS, A) { cpu.a = fifth(cpu.a); }

/* $80D695: 64 frames: 32 brighter, 32 darker; upload_glints() moves it when it is dark. In the second half of FrameCounter's 64 it is decided whether the wall shines as well. */
#define WallDoesNotShine W16(0x8012)
void set_glint_colors(void)
{
    enum { GLINT_COLORS = 0xFD2270, WALL_COLORS = 0xFD22D0 };
    u16 dark = FrameCounter * 2 & 0x3F;
    if (dark & 0x20) dark ^= 0x3F;
    u16 red = dark, green = dark << 5, blue = dark << 10;
    Tmp32 = red; Tmp34 = green; W16(0x36) = blue;
    for (int i = 0; i < 15; i++) {
        u16 color = rom16(GLINT_COLORS + 2 * i);
        W16(0x38) = part_minus(color, 0x001F, red, 4) | part_minus(color, 0x03E0, green, 4);           /* blue goes down more slowly */
        W16(0x8014 + 2 * i) = part_minus(color, 0x7C00, blue, 1) | W16(0x38);
    }
    if (FrameCounter & 0x20) WallDoesNotShine = title_random() & 1;
    if (WallDoesNotShine) return;
    red = Tmp32 = fifth(red);
    green = Tmp34 = fifth(green) & 0x03E0;
    blue = W16(0x36) = fifth(blue) & 0x7C00;
    for (int i = 0; i < 6; i++) {
        u16 color = rom16(WALL_COLORS + 2 * i);
        W16(0x38) = part_minus(color, 0x001F, red, 1) | part_minus(color, 0x03E0, green, 1);
        W16(0x8032 + 2 * i) = part_minus(color, 0x7C00, blue, 1) | W16(0x38);
    }
}
NATIVE(0x80D695, set_glint_colors, RTS, 0) { set_glint_colors(); }

/* ---- wind (programs 14 and 29) ---- */

/* $80D7E6: the wind pushes the active Kong: OBJ_XPUSH is added to the speed that is aimed at */
#define Wind W16(0x19C0)                                    /* 0 none, + to the right, - to the left */
void push_by_wind(void)
{
    enum { TO_THE_RIGHT = 0x80D7D2, TO_THE_LEFT = 0x80D7DC };              /* 5 speeds: on the ground: stands; in the air: with it, against it or still; on the ground: with it, against it */
    cpu.db = 0x80;
    if (Wind == 0) return;
    u32 push = (s16)Wind < 0 ? TO_THE_LEFT : TO_THE_RIGHT;
    ASSUME(ActiveKong == KONG1 || ActiveKong == KONG2);     /* set_active_kong() */
    u16 kong = ActiveKong;
    u16 target = W16(kong + 0x26);
    bool ground = W16(kong + 0x1E) & 1, with_it = (s16)(target ^ Wind) >= 0;
    if (ground) push += target == 0 ? 0 : with_it ? 6 : 8;
    else        push += target != 0 && with_it ? 2 : 4;
    W16(kong + 0x2C) = rom16(push);
}
NATIVE(0x80D7E6, push_by_wind, RTS, 0) { push_by_wind(); }

/* ---- the castle whose floor rises (program 20) ---- */

/* $80D9FB */
static void move_floor(u16 speed) { move_line(0x0D54, 0x0D4D, speed); FloorScrollLimit = FloorY; }
NATIVE(0x80D9FB, move_floor, RTS, 0) { move_floor(cpu.a); }

/* $80D941: while it waits, WaterSpeed is $8000 + frames left. A wait of $98 begins with 32 frames in which the floor goes down again. */
#define KongsHeldBack W16(0x0A36)                           /* objects do not run while one of its bits is set (see $B38007) */
void move_rising_floor(void)
{
    enum { TWO_KONGS = 0x4000, NO_CONTROL = 0x2000, LOST_A_KONG_WAIT = 0x803C, HIT_WAIT = 0x8098, GO_DOWN_UNTIL = 0x8078, NO_WAIT = 0x9000, SINKS_BY_ITSELF = 0x40 };
    if (KongsHeldBack & 0x0082) return;
    ASSUME(ActiveKong == KONG1 || ActiveKong == KONG2);     /* set_active_kong() */
    u16 state = W16(ActiveKong + 0x2E);
    ASSUME((u16)(state * 4) < 0x4000);                      /* states are numbered through; the table lies near the end of its bank */
    if (rom16(0xB896B7 + (u16)(state * 4)) & 0x0040) { move_floor(SINKS_BY_ITSELF); return; }
    u16 speed = WaterSpeed;
    bool waits = speed >= 0x8000 && speed < NO_WAIT;
    u16 wait = 0;
    if (FloorFlags & 1) { FloorFlags &= ~1; wait = waits ? speed : HIT_WAIT; }
    else {
        bool lost_one = false;
        if (!(SceneFlags & NO_CONTROL)) {
            if (SceneFlags & TWO_KONGS) FloorFlags |= TWO_KONGS;
            else if (FloorFlags & TWO_KONGS) { FloorFlags &= ~TWO_KONGS; lost_one = true; }
        }
        if (SceneFlags & NO_CONTROL || lost_one) wait = waits ? speed : LOST_A_KONG_WAIT;
        else if ((WaterSpeedWanted | WaterSpeed) == 0) return;
        else if (waits) wait = speed;
    }
    if (wait) {
        wait--;
        if (wait == 0x7FFF) { WaterSpeed = 0; return; }     /* over; WaterSpeedWanted sets it going again */
        WaterSpeed = wait;
        if (wait >= GO_DOWN_UNTIL) move_floor(0x100);
        return;
    }
    CurObject = WATER_MOVER;
    approach_speed();
    move_floor(WaterSpeed);
    u16 rest = WaterYWanted - FloorY;
    if (rest != 0 && (s16)(rest ^ WaterSpeed) >= 0) return;
    FloorY = WaterYWanted;
    FloorScrollLimit = WaterYWanted;
    WaterSpeedWanted = 0;
    WaterSpeed = 0;
    W16(0x0D4C) = 0;
}
NATIVE(0x80D941, move_rising_floor, RTS, 0) { move_rising_floor(); }

/* ---- shimmering forest (program 31) ---- */

/* $80DBF2: layer 1's waves in both directions, for the frame after this one: there are two sets of values. A step of the HDMA tables is 4 lines. */
void set_heat_wave(void)
{
    bool odd = FrameCounter & 1;
    u16 y = ((u16)(CameraY + FrameCounter) >> 2) + CameraY;
    u16 rise = (FrameCounter >> 1) - y;
    W8(0x8012) = W8(0x85D2) = (rise & 3) + 1;               /* the first step is shorter: the wave wanders by single lines */
    u16 x = CameraX + FrameCounter, at = rise >> 1 & 0x1E;
    for (int i = 0; i < 16; i++, at = (at + 2) & 0x1E)      /* once round in 16 steps, 4 pixels to each side */
        W16((odd ? 0x8812 : 0x80D2) + at) = asr(sine(i * 0x20), 6) + x;
    at = (u16)~((FrameCounter >> 3) + (FrameCounter >> 2) + y) << 1 & 0x3E;
    for (int i = 0; i < 32; i++, at = (at + 2) & 0x3E)      /* 2 pixels up and down */
        W16((odd ? 0x8592 : 0x8552) + at) = asr(sine(i * 0x10), 7) + y;
    Tmp32 = y;
    W16(0x54) = FrameCounter >> 2;
    cpu.db = 0x80;
}
NATIVE(0x80DBF2, set_heat_wave, RTS, 0) { set_heat_wave(); }
/* the two counters of the rings */
NATIVE(0x80DD28, next_in_ring_of_16, RTS, A | X | Y) { cpu.x = (cpu.x + 2) & 0x1E; }
NATIVE(0x80DD32, next_in_ring_of_32, RTS, A | X | Y) { cpu.x = (cpu.x + 2) & 0x3E; }

/* ---- the sky from day to evening (program 24) ---- */

/* $80DD67: while the camera goes to the right, the 128 colours of the layers change, one for every 2 pixels, each a little with every 256 pixels. Kept as three words for each
 * colour ($7E8928), each part in its place and with a fraction below: red * $100, green * $20, blue * $400. Never backwards. At most to the end of 256 pixels per call. */
#define SunsetX       W16(0x0911)                           /* done up to this x */
#define SunsetChanged W16(0x0913)
void update_sunset(void)
{
    enum { PARTS = 0x8928, STEPS = 0xFD364E };
    u16 to = CameraX & 0xFFFE;
    if ((s16)(to - SunsetX) <= 0) return;
    if ((CameraX ^ SunsetX) & 0xFF00) { SunsetChanged++; to = (SunsetX & 0xFF00) + 0x100; }
    ASSUME(!(SunsetX & 1));                                 /* only even values are ever stored */
    u16 end = to & 0xFE, first = SunsetX & 0xFE;
    if (end == 0) end = 0x100;
    for (u16 c = first; c != end; c += 2) {
        u16 parts = PARTS + 3 * c;
        for (int i = 0; i < 6; i += 2) W16(parts + i) -= rom16(STEPS + 3 * c + i);
        W16(0x34) = (W16(parts) >> 8 & 0x1F) | (W16(parts + 2) & 0x03E0);
        W16(PALETTE_BUFFER + c) = (W16(parts + 4) & 0x7C00) | W16(0x34);
    }
    Tmp32 = to;
    W16(0x36) = end;
    W16(0x38) = first;
    SunsetX = to;
    cpu.db = 0x80;
}
NATIVE(0x80DD67, update_sunset, RTS, 0) { update_sunset(); }
NATIVE(0x80DD63, update_sunset_far, RTL, 0) { update_sunset(); }

/* ---- columns of hot air over the lava (program 18) ---- */

/* $80DE01: which four columns are near the picture, and where they are in layer 3's map. The list in ROM has the x of all, sorted, bit 0 = a tall one, 0 before the first and a
 * negative word after the last. The map is 256 pixels wide, so a column that is half outside would be seen at the other side, too: the window keeps it away. */
#define SteamList       W16(0x0959)                         /* the level's first: offset */
#define SteamColumn(i)  W16(0x095B + 2 * (i))               /* see send_steam_column() */
#define SteamShown(i)   W16(0x0963 + 2 * (i))               /* offset in the list, 0 = free */
enum { STEAM_LIST = 0xB3D691, WIPE_OUT = 0x4000 };
static u16 steam_x(u16 at) { return rom16(STEAM_LIST + at); }
void place_steam_columns(void)
{
    for (int i = 0; i < 4; i++) ASSUME(SteamShown(i) < 0x100);             /* the lists end there; written here only */
    ASSUME(SteamList < 0x100);
    for (int i = 0; i < 4; i++)
        if (SteamColumn(i) & WIPE_OUT) SteamColumn(i) = SteamShown(i) = 0;     /* the last upload has done it */
    for (int i = 0; i < 4; i++)
        if (SteamShown(i) != 0 && (u16)(steam_x(SteamShown(i)) - CameraX + 12) >= 0x118) SteamColumn(i) |= WIPE_OUT;

    /* one new column per frame */
    u16 left = CameraX - 10;
    for (u16 at = SteamList; (s16)steam_x(at) >= 0; at += 2) {
        u16 x = steam_x(at) & 0xFFFE;
        if (x < left) continue;
        if (x - left >= 0x114) break;
        bool shown = false;
        for (int i = 0; i < 4; i++) shown |= SteamShown(i) == at;
        if (shown) continue;
        int slot = 3;
        while (slot >= 0 && SteamShown(slot) != 0) slot--;
        /* with four shown already the original writes before the lists: over the fourth column and SteamList */
        x = steam_x(at);
        W16(0x0963 + 2 * slot) = at;
        W16(0x095B + 2 * slot) = ((x - 8) >> 3 & 0x1F) + 0x01C0 + (x & 1 ? 0x7F00 : 0);   /* row 14, or $80C0: row 6 and the flag for a tall one */
        break;
    }
    Tmp32 = left;

    /* a new one in the place of one to be wiped out: nothing to wipe */
    for (int i = 3; i >= 0; i--) {
        if (!(SteamColumn(i) & WIPE_OUT)) continue;
        Tmp32 = 2 * i;
        for (int k = 3; k >= 0; k--)
            if (k != i && SteamColumn(k) == (SteamColumn(i) ^ WIPE_OUT)) { SteamColumn(i) = SteamShown(i) = 0; break; }
    }

    W16(0x84) = 0xFF00;                                     /* window: all; low byte left edge, high byte right edge */
    for (int i = 3; i >= 0; i--) {
        u16 at = SteamShown(i);
        if (at == 0) continue;
        s16 x = steam_x(at) - CameraX - 12;
        if (x >= 0 && x < 0xE8) continue;
        /* half outside; if another stands exactly 256 pixels further it is right to be seen on both sides */
        u16 other = Tmp32 = steam_x(at) + (x < 0 ? 0x100 : -0x100);
        if (x < 0) {
            do at += 2; while ((s16)steam_x(at) >= 0 && steam_x(at) != other);
            if ((s16)steam_x(at) < 0) W8(0x85) = 0xE8;
        } else {
            do at -= 2; while (steam_x(at) != 0 && steam_x(at) != other);
            if (steam_x(at) == 0) W8(0x84) = 0x18;
        }
    }
}
NATIVE(0x80DE01, place_steam_columns, RTS, 0) { place_steam_columns(); }

/* ---- the light in the dark hold (program 17) ---- */

/* $80DF94: the lantern's cone. A window has one straight side (the edge of the picture) and one slanting edge, a table of x for each line: tables of the original for the upper
 * and the lower line of the cone, entered at the place that fits. Written: an HDMA table with pointers, at $80F2 or $81F2 by turns. */
#define Lantern W16(0x0989)
static u16 window_step(u16 at, u8 lines, u16 values) { W8(at) = lines; W16(at + 1) = values; return at + 3; }
void set_lantern(void)
{
    enum { UPPER = 0xE175, LOWER = 0xE1F4, UPPER_STEEP = 0xE273, LOWER_STEEP = 0xE372,              /* bank $80 */
           LAMP_PLACE = 0x80DF34,                           /* x, y from the object for each picture */
           FIRST_PICTURE = 0x1BCC, STEEP_FROM = 0x1C14, TURNS_ROUND = 0x1C1C, EACH = 0x80 /* a value for each line */ };
    u16 at = HDMA_LINES + ((FrameCounter & 1) << 8);
    u16 fish = Lantern;
    if (fish == 0) { W16(window_step(at, 1, UPPER)) = 0; return; }
    ASSUME(is_object_block(fish));
    W16(0x56) = 0;
    W16(0x3E) = UPPER;
    W16(0x40) = LOWER;
    u16 picture = W16(fish + 0x1A); bool flipped = W16(fish + 0x12) & 0x4000;
    if (picture == TURNS_ROUND) { W16(window_step(at, 1, LOWER)) = 0; return; }
    bool steep = (u16)(picture - STEEP_FROM) < 0x10;        /* it is turning: the cone is short, its edges fall 1 line per pixel instead of 1/2 */
    if (steep) { W16(0x3E) = UPPER_STEEP; W16(0x40) = LOWER_STEEP; W16(0x56) = 1; }
    ASSUME((u16)(picture - FIRST_PICTURE) < 0x60);          /* the pictures of the fish */
    u16 dx = rom16(LAMP_PLACE + (u16)(picture - FIRST_PICTURE)), dy = rom16(LAMP_PLACE + 2 + (u16)(picture - FIRST_PICTURE));
    s16 x = (flipped ? -dx : dx) + W16(fish + 0x06) - CameraX;
    if (x < 0) x = 0;
    if (x >= 0xFE) x = 0xFF;
    if (picture > TURNS_ROUND ? !flipped : flipped) {       /* the light goes to the left */
        u16 swap = W16(0x3E); W16(0x3E) = W16(0x40); W16(0x40) = swap;
        x ^= 0xFF;
    }
    s16 y = W16(fish + 0x0A) - CameraY + dy;
    if (y < 0) y = 0;
    if (y >= 0xFC) y = 0xFC;
    y += (FrameCounter & 1) * 2;                            /* it flickers */
    Tmp32 = x;
    Tmp34 = y;
    u16 first = W16(0x3E), second = W16(0x40);
    s16 begin = (steep ? x - 0xFF : asr(x - 0xFF, 1)) + y;  /* line where the first edge comes into the picture */
    W16(0x36) = begin;
    u16 above = 0, inside = 0;                              /* lines above the light; or how far in the table it begins */
    if (begin <= 0) inside = begin;
    else {
        above = begin;
        u16 lines = above;
        if (above >= 0x80) { W16(0x3C) = above; at = window_step(at, 0x7F, first); lines -= 0x7F; }
        at = window_step(at, lines, first);
    }
    W16(0x38) = above;
    W16(0x3A) = inside;
    u16 lines = y - above;
    if (lines != 0) {                                       /* down to the lamp; two steps, since one has at most 127 lines */
        u16 half = lines >> 1;
        W16(0x54) = half;
        if (half != 0) at = window_step(at, half | EACH, first - inside);
        at = window_step(at, (half + (lines & 1)) | EACH, first - inside + half);
    }
    if (!steep) Tmp32 = x = (u16)x >> 1;
    lines = y - begin;                                      /* as many below it */
    if (lines >= 0xFE) lines = 0xFE;
    u16 half = lines >> 1;
    W16(0x54) = half;
    at = window_step(at, half | EACH, x + second);
    at = window_step(at, (half + (lines & 1)) | EACH, x + second + half);
    at = window_step(at, 1, first);
    W16(at) = 0;
}
NATIVE(0x80DF94, set_lantern, RTS, 0) { set_lantern(); }

/* ---- fireworks over the fair (program 9) ---- */

/* $80E472: two to six rockets, one every 16 frames, then three to five seconds of quiet */
#define FireworkPause W16(0x19BE)
#define FireworksLeft W16(0x19C0)
#define FireworkStop  W16(0x0923)                           /* bit 15: none now (probably while the wheel's bonus runs) */
#define FireworkColor W16(0x0929)
#define FireworkPlace W16(0x092B)                           /* 0-15 */
#define FireworksMost W8(0x092D)                            /* at the same time */
#define FireworksNow  W16(0x092E)
void start_fireworks(void)
{
    enum { ROCKET = 0x5E, PLACES = 0x80E512 };
    if (FireworkPause != 0) { FireworkPause--; return; }
    if (FireworkStop & 0x8000 || (FrameCounter & 0x0F) != 0 || (u8)FireworksNow >= FireworksMost) return;
    if ((s16)--FireworksLeft < 0) {
        FireworkPause = (next_random() & 0x7F) + 180;
        FireworksLeft = (next_random() & 3) + 2;
    }
    if (!spawn_from(ROCKET)) return;
    FireworksNow++;
    ASSUME(FireworkPlace < 16);
    u16 rocket = W16(0x68);
    W16(rocket + 0x42) = FireworkPlace;
    W16(rocket + 0x06) = rom8(PLACES + FireworkPlace);      /* on the screen, not in the level */
    FireworkPlace = (FireworkPlace + 1) & 0x0F;
    W16(rocket + 0x44) = (next_random() & 0x3F) + 0x50;     /* explodes at this height */
    W16(rocket + 0x0A) = W16(rocket + 0x44) + 0x20;
    W16(rocket + 0x24) = 0xFF00;                            /* 1 pixel per frame upwards */
    FireworkColor = ((OBJ_ATTR(rocket) & 0x0E00) >> 5) + 0x80;     /* its palette of 16 colours */
    start_animation(next_random() & 1 ? 0x01BE : 0x01BD);
    cpu.db = 0x80;
}
NATIVE(0x80E472, start_fireworks, RTS, 0) { start_fireworks(); }

/* ---- deck (programs 6, 10 and 24) ---- */

/* $80E52B: the back layer goes 5/4 as fast as the camera, but at most 8 pixels per frame: its map is read column by column. It is 5 screens wide, then it begins again. */
#define BackXWanted W16(0x17BC)
void far_layer_position(void)
{
    u16 wanted = (CameraX >> 2) + CameraX;
    u16 step = wanted - BackXWanted, x;
    if (wanted >= BackXWanted) x = BackX + (step < 8 ? step : 8);
    else {
        x = BackX + (step >= 0xFFF8 ? step : 0xFFF8);
        if (x >= 0xFF00) x = 0;                             /* not to the left of the beginning */
    }
    BackX = BackMapX = x;
    BackXWanted = wanted;
    reg16(WRDIV, x >> 8);
    reg8(WRDIVB, 5);
    W8(0xB7) = regr8(RDMPY);                                /* the remainder: BackMapX = x modulo $500 */
}
NATIVE(0x80E52B, far_layer_position, RTS, 0) { far_layer_position(); }

/* $80E522: when a level begins: at once */
static void far_layer_start(void) { far_layer_position(); BackX = BackXWanted; }
NATIVE(0x80E522, far_layer_start, RTL, 0) { far_layer_start(); }

/* $80E580: sky and sea on layer 2. Three bands of clouds at different speeds ($8013, $8016, $8019), then the sea: 136 lines, each a little faster than the one above it.
 * Its words lie one byte askew: a register gets the whole pixels of a line and then the fraction of the next one as its high byte, which does no harm: the map is 256 pixels wide.
 * Then two groups of small waves are put on it, in steps of 8 lines that wander upwards. */
void set_sea_lines(void)
{
    W16(0x8013) = FrameCounter >> 1;
    W16(0x8016) = FrameCounter >> 2;
    W16(0x8019) = FrameCounter >> 4;
    u16 x = CameraX + FrameCounter;
    W16(0x36) = x;
    u16 slope = (x >> 2) + (x >> 1) + x;                    /* 7/4 x */
    unsigned carry = slope >= 0x2000;
    u16 step = ~(slope - 0x2000);
    Tmp32 = step;
    u16 value = x << 8;                                     /* 1/256 pixel */
    for (int line = 0; line < 136; line++) {                /* from the bottom up; the additions pass their carry on, and every eighth begins with 1 */
        W16(0x812D - 2 * line) = value;
        u32 sum = value + step + carry;
        value = sum;
        carry = line % 8 == 7 ? 1 : sum >> 16;
    }
    u16 wave = FrameCounter >> 1 & 0x0E;
    static const u8 low[6] = {1, 1, 2, 2, 1, 1};
    for (int at = wave + 0x90; at >= 0; at -= 0x10)
        for (int i = 0; i < 6; i++) W16(0x807E + at + 2 * i) += low[i];
    for (int at = wave + 0x50; at >= 0; at -= 0x10)
        for (int i = 0; i < 4; i++) W16(0x801E + at + 2 * i) += 1;
    cpu.db = 0x80;
}
NATIVE(0x80E580, set_sea_lines, RTS, 0) { set_sea_lines(); }

/* ---- forest with beams of light (program 13) ---- */

/* $80F2C7: one colour, darker by what lies in $32 (red), $34 (green), $36 (blue) */
static void set_beam_color(u16 color_at, u16 buffer)
{
    enum { COLORS = 0x80F300 };
    u16 color = rom16(COLORS + color_at);
    W16(0x38) = darker_part(color, 0x001F, Tmp32) | darker_part(color, 0x03E0, Tmp34);
    W16(PALETTE_BUFFER + buffer) = darker_part(color, 0x7C00, W16(0x36)) | W16(0x38);
}
NATIVE(0x80F2C7, set_beam_color, RTS, X | Y)
{
    ASSUME(cpu.y < 0x20 && cpu.x < 0x20 && Tmp32 < 0x20);   /* set_beam_colors(): 16 colours */
    set_beam_color(cpu.y, cpu.x);
    cpu.x += 2;
    cpu.y += 2;
}

/* $80F264: 5 colours of one beam: the nearer its middle is to the middle of the picture, the brighter */
static void set_beam_colors(u16 colors, u16 buffer, u16 beam)
{
    enum { MIDDLES = 0x80F244 };                           /* 4 beams for each of 4 screens (the fourth is not used) */
    u16 place = rom16(MIDDLES + (CameraX >> 8 & 3) * 8 + beam);
    u16 away = (CameraX & 0xFF) + place;
    if (away & 0x8000) away = ~away;
    s16 dark = (away >> 1) - 0x10;
    if (dark < 0) dark = 0;
    if (dark >= 0x19) dark = 0x19;
    dark += 2;
    Tmp32 = dark;
    Tmp34 = dark << 5;
    W16(0x36) = dark << 10;
    for (int i = 0; i < 10; i += 2) set_beam_color(colors + i, buffer + i);
}
NATIVE(0x80F264, set_beam_colors, RTS, 0)
{
    ASSUME(cpu.y < 0x20 && cpu.a < 8);                      /* the three calls in set_light_beams() */
    set_beam_colors(cpu.y, cpu.x, cpu.a);
}

/* $80F157: also the slant of the beams: x of layer 1 for each of 200 lines, for the frame after this one (two tables by turns). The values are fixed-point numbers with their bytes
 * swapped, as the register wants them: low byte whole pixels, high byte the fraction (and too large a high byte does no harm: 256 pixels wide). A carry out of
 * the fraction at the top is added at the bottom again. */
void set_light_beams(void)
{
    set_beam_colors(2, 10, 0);
    set_beam_colors(12, 0, 2);
    set_beam_colors(22, 20, 4);
    u16 x = CameraX & 0xFF;
    W16(0x54) = x;
    u16 half = x << 7, first = half + (x << 4);
    first = (u16)(first << 8 | first >> 8) + 0x1C0;
    W16(0x56) = first;
    Tmp32 = x;
    s16 slant = ((((x >> 4) + x + (x >> 2)) >> 1) - 0x60) & 0xFFFE;
    u16 value = first << 8 | first >> 8, table = FrameCounter & 1 ? 0x81A2 : 0x8012;
    u16 step = slant < 0 ? -slant : slant;
    Tmp34 = step;
    for (int line = 0; line < 200; line++) {
        W16(table + 2 * line) = value;
        if (slant < 0) value = value - step - (value > step ? 0 : 1);
        else { u32 sum = value + step; value = sum + (sum >> 16); }
    }
}
NATIVE(0x80F157, set_light_beams, RTS, 0) { set_light_beams(); }
