/* The camera of a level, $B5E0E2-$B5F0FC. docs/map.md
 * A level is covered with zones, rectangles that may touch. The camera follows a Kong, but the picture stays inside the zone the Kong is in and those
 * beside it that the picture can look into. Values with a fraction are 32 bits wide: 8 bits fraction, 24 bits pixels; FP(a) is such a value, PIXELS(a)
 * the 16 bits of its pixels. */
#include "game.h"
#include "object.h"
#include "level.h"
#include "kernel.h"
#include "map.h"

typedef struct { u32 v; } __attribute__((packed, may_alias)) u32_any;
#define FP(a)            (((u32_any *)&snes.wram[a])->v)
#define PIXELS(a)        W16((a) + 1)

/* ---- the camera's memory, $0A90-$0AFF. The original has the direct page there. ---- */
enum {
    PREV_TARGET_X = 0x0AA0, PREV_TARGET_Y = 0x0AA4,         /* FP: as in the frame before */
    FOLLOWED_X = 0x0ABE, FOLLOWED_Y = 0x0AC2,               /* FP: place of the object that is followed, kept inside the level */
    SPEED_X = 0x0ACE, SPEED_Y = 0x0AD2,                     /* FP: pixels per frame */
    CAMERA_X = 0x0AD6, CAMERA_Y = 0x0ADA,                   /* FP */
    TARGET_X = 0x0ADE, TARGET_Y = 0x0AE2,                   /* FP: where the camera wants to be */
};
#define ChecksumAt       W16(0x0A90)    /* frames since the level began; $8000 = the check is through */
#define Scratch92        W16(0x0A92)
#define Scratch94        W16(0x0A94)
#define StepLimitY       W16(0x0A96)
#define FollowedObject   W16(0x0A98)
#define ShakeNowX        W16(0x0A9A)    /* added to the speed in this frame */
#define ShakeNowY        W16(0x0A9C)
#define PrevFollowedY    W16(0x0A9E)    /* pixels */
#define RoomLeft         W16(0x0AA8)    /* what the picture may show now */
#define RoomRight        W16(0x0AAA)
#define RoomTop          W16(0x0AAC)
#define RoomBottom       W16(0x0AAE)
#define Checksum         W16(0x0AB2)
#define CameraSets       W16(0x0AB6)    /* from the level's stage: which CAMERA_SET, low byte on foot, high byte on or as an animal */
#define CameraFlags      W16(0x0AB8)    /* $8000: look to the side of bit 14 in this frame; $2000: y as in water, until the Kong stands on the ground */
#define LastZone         W16(0x0ABA)
#define CurrentZone      W16(0x0ABC)    /* the followed object is in it */
#define StepLimitX       W16(0x0AC6)    /* how fast the speed may change, 1/256 pixel per frame */
#define EaseX            W16(0x0AC8)    /* bytes: shifts for the change of speed and for the way that is left */
#define StepLimitYSet    W16(0x0ACA)
#define EaseY            W16(0x0ACC)
#define LastGroundY      W16(0x0AE6)    /* PIXELS of TARGET_Y when the ground below was last known */
#define FollowInstead    W16(0x0AE8)    /* object, 0 = the active Kong */
#define PlaceLeft        W16(0x0AEA)    /* where on the picture the Kong stands when it looks left (1/256 pixel from the left edge) */
#define PlaceRight       W16(0x0AEC)    /* ... right */
#define PushX            W16(0x0AEE)    /* half of what is added to it; signed */
#define PlaceY           W16(0x0AF0)    /* ... from the upper edge */
#define PushY            W16(0x0AF2)
#define JumpRoom         W16(0x0AF4)    /* in the air: how far above PlaceY's line the Kong may get before the picture goes up, less $38 pixels */
#define ShakeX           W16(0x0AF6)    /* halved every 4 frames */
#define ShakeY           W16(0x0AF8)
#define ShakeSigns       W16(0x0AFA)    /* bit 14 x, bit 15 y */
#define CameraMaxX       W16(0x0AFC)
#define CameraMaxY       W16(0x0AFE)
#define SlopeWay         W16(0x0D26)    /* scratch of the sloping zones */
#define SlopeNow         W16(0x0D28)
#define SlopeLength      W16(0x0D2A)
#define WaterY           W16(0x0D4E)
#define StageCamera      W16(0x054D)    /* from the stage's header (area loader): sets */
#define StageCameraWays  W16(0x054F)    /* low 4 bits: 0 normal, 1 sways like a ship, 2 does not look at the ground */
#define StageStartShift  W16(0x0550)    /* where the picture starts, from the Kong: bits 4, 5 128 pixels right, left; 6, 7 down, up */
#define AnimalKind       W16(0x006E)
#define AnimalObject     W16(0x006C)
#define PauseWho         W16(0x0A36)    /* PauseObjects: $80 the camera stands still, 1 only x, 2 only y */

enum { SCREEN_W = 0x100, SCREEN_H = 0xE0, PARROT = 0x198, CAMERA_SETS = 0xFD470D };

/* ---- zones ---- (bank $7E, numbers are byte offsets: 2, 4 ... LastZone, sorted by their left edge. 0 is the whole level.) */
#define ZONE_LEFT(z)     W16(0x8D28 + (z))
#define ZONE_RIGHT(z)    W16(0x8E28 + (z))
#define ZONE_TOP(z)      W16(0x8F28 + (z))
#define ZONE_BOTTOM(z)   W16(0x9028 + (z))
#define ZONE_KIND(z)     W16(0x9128 + (z))      /* low byte; ZONE_... */
/* neighbours: bytes, zone / 2, 0 = none */
#define TO_RIGHT(z)      W8(0x9129 + (z))       /* the first; the next zone in the list may be a second one: second_to_right() */
enum { TO_LEFT = 0x9228, TO_UPPER = 0x9328, TO_LOWER = 0x9428 };     /* two bytes each */
enum { ZONE_BELOW = 0x03 /* number of zones that touch it from below */, ZONE_BESIDE = 0x0C /* 4: one to the right, 8: two */,
       ZONE_NOT_ENTERED = 0x20, ZONE_SLOPES = 0x40 /* its edges lead from one neighbour's to the other's */, ZONE_NOT_SEEN = 0xA0 };

static u32 fp(u16 low, u16 high) { return (u32)high << 16 | low; }

/* ---- setting up, $B5E0E2 ---------------------------------------------------------------------------------------------------------- */
/* $B5E3DB: the next zone after `z` that touches x's right edge */
static u16 link_right(u16 x, u16 z)
{
    do {
        do z += 2; while (ZONE_LEFT(z) != ZONE_RIGHT(x));
    } while (ZONE_TOP(x) >= ZONE_BOTTOM(z) || ZONE_TOP(z) >= ZONE_BOTTOM(x));
    TO_RIGHT(x) |= z / 2;
    if (W16(TO_LEFT + z)) W16(TO_LEFT + z + 1) |= x / 2; else W16(TO_LEFT + z) = x / 2;
    return z;
}
/* $B5E411: the last zone before `z` that begins where x ends. (Whether they lie above each other is not looked at.) */
static void link_one(u32 list, u16 zone) { u16 w = W16(list); if (w) w = w << 8 | w >> 8; W16(list) = w | zone / 2; }
static u16 link_down(u16 x, u16 z)
{
    do z -= 2; while (ZONE_TOP(z) != ZONE_BOTTOM(x));
    link_one(TO_LOWER + x, z);
    link_one(TO_UPPER + z, x);
    return z;
}

static u16 only(u16 v, u16 mask, u16 rest) { return (v & mask) | (rest & ~mask); }

void camera_normal(void);
static void start_camera(void);

/* $B5E0E2: the zones of the level (list at $FD934D, 5 bytes each, packed in three ways for the map formats), who touches whom, and the camera at its start */
void set_up_camera(void)
{
    reg16(0x4302, 0xE0E1); reg16(0x4304, 0x00B5); reg16(0x4305, 0x0800);        /* clears $7E8D28-$7E9527 */
    reg16(0x2181, 0x8D28); reg8(0x2183, 0x7E);
    reg8(0x4301, 0x80); reg8(0x4300, 0x08); reg8(0x420B, 0x01);
    CameraMaxX = CameraMaxY = 0;
    u16 level = level_number() * 2;
    u16 end = W16(0x0036) = rom16(0xFD934F + level), at = rom16(0xFD934D + level);
    ASSUME((MapFormat & 15) <= 8);                          /* the table has 9 entries of 8 bytes */
    u32 format = 0xB5E389 + (MapFormat & 15) * 8;
    ZONE_RIGHT(0) = rom16(format); ZONE_BOTTOM(0) = rom16(format + 2);
    ZONE_LEFT(0) = ZONE_TOP(0) = 0x100;
    u16 mask = Tmp32 = rom16(format + 4), shift = Tmp34 = rom16(format + 6);
    u16 z = 0;
    if (at >= end) { CameraMaxX = ZONE_RIGHT(0); CameraMaxY = ZONE_BOTTOM(0); }
    else do {
        u32 p = 0xFD934D + at;
        z += 2;
        u16 kind = rom16(p) & 15;
        if (mask) {                                         /* two corners */
            ZONE_KIND(z) = only(kind, 0xFF3F, rom16(p + 4));
            ZONE_LEFT(z)   = (rom16(p) & mask) / 2 + 0x100;
            ZONE_RIGHT(z)  = (rom16(p + 2) / 2 & mask) / 2 + 0x108;
            int n = 5 - (shift - 0xE3D1);                   /* $B5E3D1-$B5E3D6: a row of lsr, entered where it fits */
            ZONE_TOP(z)    = ((rom16(p + 1) & 0x1FFC) >> n & 0x1FFC) * 2 + 0x100;
            ZONE_BOTTOM(z) = ((rom16(p + 3) / 2 & 0x1FFC) >> n & 0x1FFC) * 2 + 0x108;
        } else if (shift == 0) {                            /* corner and size */
            ZONE_KIND(z) = only(kind, 0xFF3F, rom16(p + 2));
            ZONE_LEFT(z)   = (rom16(p) & 0x1FF0) / 2 + 0x100;
            ZONE_TOP(z)    = (rom16(p + 1) / 2 & 0x1FF0) / 2 + 0x100;
            ZONE_RIGHT(z)  = ZONE_LEFT(z) + (rom8(p + 3) * 2 + 0x20) * 4;
            ZONE_BOTTOM(z) = ZONE_TOP(z) + (rom8(p + 4) * 2 + 0x1C) * 4;
        } else {                                            /* the same for wide, low maps */
            ZONE_KIND(z) = only(kind, 0xFF3F, rom16(p + 2));
            ZONE_LEFT(z)   = (rom16(p) & 0xFFF0) / 2 + 0x100;
            ZONE_TOP(z)    = (rom16(p + 2) & 0x3F) * 8 + 0x100;
            ZONE_RIGHT(z)  = ZONE_LEFT(z) + ((rom16(p + 3) & 0x3FF) * 2 + 0x20) * 4;
            ZONE_BOTTOM(z) = (rom16(p + 4) & 0xFC) * 2 + 0x108;
        }
        if (ZONE_RIGHT(z) >= CameraMaxX) CameraMaxX = ZONE_RIGHT(z);
        if (ZONE_BOTTOM(z) >= CameraMaxY) CameraMaxY = ZONE_BOTTOM(z);
        at += 5;
    } while (at < end);

    LastZone = z;
    u16 before = 0;                                         /* kind of the zone before x */
    for (u16 x = 2; LastZone && x <= LastZone; x += 2) {
        u16 kind = ZONE_KIND(x) & 15, other = x;
        bool last = x == LastZone && before;                /* the last one has nobody to its right (after a zone without neighbours the original looks all the same) */
        before = kind;
        if (last) ;
        else if (kind & ZONE_BESIDE) {
            other = link_right(x, other);
            if ((kind & ZONE_BESIDE) != 4) {                /* two: the second one is the next in the list */
                u32 list = TO_LEFT + other + 2;
                if (W16(list)) W16(list + 1) |= x / 2; else W16(list) = x / 2;
            }
        } else if (kind) do other += 2; while (ZONE_LEFT(other) <= (u16)(ZONE_RIGHT(x) - 1));
        if (kind & ZONE_BELOW) other = link_down(x, other);
        if ((kind & ZONE_BELOW) > 1) link_down(x, other);
    }
    ChecksumAt = Checksum = CurrentZone = FollowInstead = PushX = PushY = 0;
    CameraSets = StageCamera;
    CameraMaxX -= SCREEN_W;
    CameraMaxY -= SCREEN_H;
    camera_normal();
    start_camera();
}
NATIVE(0xB5E0E2, set_up_camera, RTL, 0) { set_up_camera(); }

/* $B5E43E: the numbers of the level's camera set, 8 bytes at $FD470E; another set on an animal */
void camera_normal(void)
{
    bool riding = AnimalObject | AnimalKind;
    u32 set = CAMERA_SETS + (u8)(riding ? CameraSets >> 8 : CameraSets) * 8;
    PlaceLeft  = rom8(set + 1) << 8;
    PlaceRight = rom8(set + 2) << 8;
    PlaceY     = rom8(set + 3) << 8;
    JumpRoom   = rom8(set + 4) << 8;
    u16 ease = rom16(set + 5);
    EaseX = ease & 0x0F0F;
    EaseY = (ease & 0xF0F0) >> 4;
    StepLimitX    = rom8(set + 7) * 8;
    StepLimitYSet = rom8(set + 8) * 8;
}
NATIVE(0xB5E43E, camera_normal, RTL, A | C) { camera_normal(); cpu.a = StepLimitYSet; cpu.c = 0; }

/* $B5E560: takes over the place of an object, kept inside the level */
static void look_at_object(u16 object)
{
    FollowedObject = object;
    FP(FOLLOWED_X) = FP(FOLLOWED_Y) = 0;
    u16 x = OBJ_X(object), y = OBJ_Y(object);
    if (ZONE_LEFT(0) >= x) x = ZONE_LEFT(0);
    else if ((u16)(ZONE_RIGHT(0) - 1) < x) x = ZONE_RIGHT(0) - 1;
    else W16(FOLLOWED_X) = OBJ_X_FINE(object);
    PIXELS(FOLLOWED_X) = x;
    if (ZONE_TOP(0) >= y) y = ZONE_TOP(0);
    else if ((u16)(ZONE_BOTTOM(0) - 1) < y) y = ZONE_BOTTOM(0) - 1;
    else W16(FOLLOWED_Y) = OBJ_Y_FINE(object);
    PIXELS(FOLLOWED_Y) = y;
}

/* $B5ED3A: the zone of the followed object, from the last one backwards; 0 = in none */
static u16 find_zone(void)
{
    u16 z = LastZone, x = PIXELS(FOLLOWED_X), y = PIXELS(FOLLOWED_Y);
    while (x < ZONE_LEFT(z)) z -= 2;
    while (x >= ZONE_RIGHT(z)) z -= 2;
    while (y < ZONE_TOP(z) || y >= ZONE_BOTTOM(z) || x >= ZONE_RIGHT(z)) z -= 2;
    return z;
}

/* $B5E4AA: a block that is used like an object ($0D84) is put beside the Kong, and the zone there is looked for */
static void start_camera(void)
{
    enum { MARK = 0x0D84 };
    ASSUME(ActiveKong == KONG1 || ActiveKong == KONG2);
    u16 shift = StageStartShift;
    OBJ_X_FRACTION(MARK) = 0;
    OBJ_X(MARK) = OBJ_X(ActiveKong) + (shift & 0x10 ? 128 : shift & 0x20 ? -128 : 0);
    OBJ_Y_FRACTION(MARK) = 0;
    OBJ_Y(MARK) = OBJ_Y(ActiveKong) + (shift & 0x40 ? 128 : shift & 0x80 ? -128 : 0);
    look_at_object(MARK);
    CurrentZone = find_zone();
}

/* ---- where the camera wants to be --------------------------------------------------------------------------------------------------- */
/* place on the picture + 2 * push, as 32 bits in the scratch words; then subject - that, not below 0 */
static void target_minus(int target, u32 from, u16 place, u16 push)
{
    u32 offset = (push & 0x8000 ? 0xFFFF0000 : 0) + (u16)(push * 2) + place;
    Scratch92 = (u16)offset; Scratch94 = offset >> 16;
    u32 v = from - offset;
    FP(target) = v & 0x80000000 ? 0 : v;
}

/* $B5E5BA */
static void aim_x(void)
{
    u16 side = CameraFlags & 0x8000 ? CameraFlags : OBJ_ATTR(FollowedObject);
    CameraFlags &= 0x7FFF;
    target_minus(TARGET_X, FP(FOLLOWED_X), side & ATTR_FLIP_X ? PlaceLeft : PlaceRight, PushX);
}
/* $B5E5FA: the same, swaying by 15 pixels in 256 frames */
static void aim_x_swaying(void)
{
    u32 was = FP(FOLLOWED_X);
    FP(FOLLOWED_X) = was - rom16(0xB5E620 + (FrameCounter >> 2 & 0x3E));
    aim_x();
    FP(FOLLOWED_X) = was;
}

/* $B5E7B9: the object itself; in water, and for the swordfish */
static void aim_y_at_object(void)
{
    FP(TARGET_Y) = FP(FOLLOWED_Y);
    target_minus(TARGET_Y, FP(TARGET_Y), PlaceY, PushY);
}
/* $B5E660: the ground below the object, so that the picture does not jump along. `carry`: a carry flag that gets into the comparison with the water line. */
static void aim_y(u16 carry)
{
    u16 object = FollowedObject;
    if (!(WaterY & 0x8000) && (u16)(WaterY + 0x10 + carry) < OBJ_Y(object)) { aim_y_at_object(); return; }
    if (AnimalKind == PARROT) { aim_y_at_object(); return; }
    u16 above_ground = OBJ_GROUND_BELOW(object);
    if (above_ground == 0) CameraFlags &= ~0x2000;
    else if (CameraFlags & 0x2000) { aim_y_at_object(); return; }

    if (!(above_ground & 0x8000)) {
        u32 way = -((u32)above_ground << 8);
        FP(TARGET_Y) = FP(FOLLOWED_Y) - way;
        target_minus(TARGET_Y, FP(TARGET_Y), PlaceY, PushY);
        LastGroundY = PIXELS(TARGET_Y);
        return;
    }
    /* no ground in sight: the picture stays while the Kong is between $38 + JumpRoom and $C8 pixels from its upper edge as it was at the last ground */
    u32 high = FP(FOLLOWED_Y) - 0x3800;
    Scratch92 = (u16)high; Scratch94 = 0xFFFF;              /* left by a sum nobody uses */
    if (FP(FOLLOWED_Y) < 0x3800) { FP(TARGET_Y) = 0; return; }
    Scratch94 = high >> 16;
    u32 v = high - JumpRoom;
    Scratch92 = (u16)v;
    if (high < JumpRoom) { FP(TARGET_Y) = 0; return; }
    Scratch94 = v >> 16;
    if ((u16)(v >> 8) >= LastGroundY) {
        u32 low = FP(FOLLOWED_Y) - 0xC800;
        Scratch92 = (u16)low;
        if (FP(FOLLOWED_Y) < 0xC800) { FP(TARGET_Y) = 0; return; }
        Scratch94 = low >> 16;
        if ((u16)(low >> 8) < LastGroundY) return;
        v = low;
    }
    FP(TARGET_Y) = v;
}
/* $B5E749: swaying, at 3/2 of the speed of x */
static void aim_y_swaying(void)
{
    u32 was = FP(FOLLOWED_Y);
    u16 time = (u16)(FrameCounter / 2 + FrameCounter) + 0x1F;
    u16 sway = rom16(0xB5E779 + (time >> 2 & 0x3E));
    FP(FOLLOWED_Y) = was - sway;
    aim_y(was >= sway);
    FP(FOLLOWED_Y) = was;
}

/* ---- the zones round the object ------------------------------------------------------------------------------------------------------ */
/* $B5ED1E: the zone behind the right neighbour in the list, if it has z as its left neighbour. 0 = no */
static u16 second_to_right(u16 z)
{
    if (TO_RIGHT(z) == 0) return 0;
    u16 next = (TO_RIGHT(z) + 1) * 2;
    u8 me = (u8)z >> 1;
    return W8(TO_LEFT + next) == me || W8(TO_LEFT + next + 1) == me ? next : 0;
}
static bool zone_has_x(u16 z) { return !(ZONE_KIND(z) & ZONE_NOT_ENTERED) && PIXELS(FOLLOWED_X) >= ZONE_LEFT(z) && ZONE_RIGHT(z) >= PIXELS(FOLLOWED_X); }     /* $B5ECDE */
static bool zone_has_y(u16 z) { return !(ZONE_KIND(z) & ZONE_NOT_ENTERED) && PIXELS(FOLLOWED_Y) >= ZONE_TOP(z) && ZONE_BOTTOM(z) >= PIXELS(FOLLOWED_Y); }      /* $B5ED04 */
static u16 pick(u16 list, u16 z, bool (*fits)(u16))        /* the first of two neighbours that fits; 0 = none */
{
    for (int i = 0; i < 2; i++) { u16 other = W8(list + z + i) * 2; if (other && fits(other)) return other; }
    return 0;
}

/* $B5EC63: the object has left its zone: into which neighbour? 0 = none. If it is above or below without a neighbour there, its y is put back to the edge */
static u16 next_zone(u16 z)
{
    u16 x = PIXELS(FOLLOWED_X), y = PIXELS(FOLLOWED_Y), other;
    if (y < ZONE_TOP(z) && y < ZONE_BOTTOM(z)) {
        if ((other = pick(TO_UPPER, z, zone_has_x))) return other;
        PIXELS(FOLLOWED_Y) = ZONE_TOP(z);
    } else if (y >= ZONE_TOP(z) && y >= ZONE_BOTTOM(z)) {
        if ((other = pick(TO_LOWER, z, zone_has_x))) return other;
        PIXELS(FOLLOWED_Y) = ZONE_BOTTOM(z);
    }
    if (x < ZONE_LEFT(z) && x < ZONE_RIGHT(z)) return pick(TO_LEFT, z, zone_has_y);
    if (x >= ZONE_LEFT(z) && x >= ZONE_RIGHT(z)) {
        other = TO_RIGHT(z) * 2;
        if (other && zone_has_y(other)) return other;
        other = second_to_right(z);
        if (other && zone_has_y(other)) return other;
    }
    return 0;
}

/* how much of the picture at the target would lie beside a zone's edge: enough to look into it? */
static bool sees_height(u16 z)          /* 56 lines */
{
    u16 top = PIXELS(TARGET_Y), bottom = top + SCREEN_H, zb = ZONE_BOTTOM(z);
    return bottom >= zb ? zb >= top && (u16)(zb - top) >= 0x38 : bottom >= ZONE_TOP(z) && (u16)(bottom - ZONE_TOP(z)) >= 0x38;
}
static bool sees_width(u16 z)           /* 64 columns */
{
    u16 left = PIXELS(TARGET_X), right = left + SCREEN_W, zr = ZONE_RIGHT(z);
    return right >= zr ? zr >= left && (u16)(zr - left) >= 0x40 : right >= ZONE_LEFT(z) && (u16)(right - ZONE_LEFT(z)) >= 0x40;
}
static bool seen(u16 z) { return !(ZONE_KIND(z) & ZONE_NOT_SEEN); }
static bool looks_left(u16 z)  { return seen(z) && ZONE_RIGHT(z) >= PIXELS(TARGET_X) && sees_height(z); }                       /* $B5E922 */
static bool looks_right(u16 z) { return seen(z) && (u16)(PIXELS(TARGET_X) + SCREEN_W) >= ZONE_LEFT(z) && sees_height(z); }     /* $B5E95B */
static bool looks_up(u16 z)    { return seen(z) && ZONE_BOTTOM(z) >= PIXELS(TARGET_Y) && sees_width(z); }                       /* $B5E98C */
static bool looks_down(u16 z)  { return seen(z) && (u16)(PIXELS(TARGET_Y) + SCREEN_H) >= ZONE_TOP(z) && sees_width(z); }       /* $B5E9BE */
static u16 pick_right(u16 z)
{
    u16 other = TO_RIGHT(z) * 2;
    if (other && looks_right(other)) return other;
    other = second_to_right(z);
    return other && looks_right(other) ? other : 0;
}

/* $B5E9F8 and its parts at $B5EB56, $B5EB78: the target inside from..to; if the room is smaller than the picture, its middle */
static void keep_inside(int target, u16 from, u16 to, u16 size)
{
    u16 last = to - size, now = PIXELS(target);
    if (to < size) now = 0;
    else if (last < from) now = (u16)(last + from) >> 1;
    else if (last < now) now = last;
    else if (from >= now) now = from;
    PIXELS(target) = now;
}

/* $B5EBE4: way * now / length with the console's 8-bit multiplier and divider: the numbers are halved until they fit, and the result is doubled again */
static u16 part_of_way(void)
{
    int halved = 0;
    u16 way = SlopeWay, now = SlopeNow, length = SlopeLength;
    if (way == 0) return 0;
    for (; way >= 0x100; halved++) way >>= 1;
    reg8(0x4202, way);
    if (now == 0) return 0;
    for (; now >= 0x100; halved++) now >>= 1;
    reg8(0x4203, now);
    u16 product = regr8(0x4216); product |= regr8(0x4217) << 8;
    for (; !(product & 0x8000) && halved > 0; halved--) product <<= 1;
    reg16(0x4204, product);
    if (length == 0) return 0;
    for (; length >= 0x100; halved--) length >>= 1;
    reg8(0x4206, length);
    u16 result = regr8(0x4214); result |= regr8(0x4215) << 8;
    for (; halved > 0; halved--) result <<= 1;
    for (; halved < 0; halved++) result >>= 1;
    return result;
}
/* $B5EB9A, $B5EBBB: the part of `way` for how far the target is between the edges `from` and `to` */
static u16 slope(u16 way, u16 from, u16 to, u16 size, u16 target)
{
    SlopeWay = way;
    SlopeLength = to - from - size;
    if (target < from) return 0;
    if ((u16)(target - from) >= SlopeLength) return way;
    SlopeNow = target - from;
    return part_of_way();
}
/* $B5EA3C: a zone that leads from one neighbour to another one that is higher or lower (or further left or right): the room moves with the target.
 * Not seen in play: no zone with ZONE_SLOPES has been entered yet. */
static void room_in_sloping_zone(void)
{
    u16 z = CurrentZone;
    if (W16(TO_LEFT + z)) {
        u16 a = W8(TO_LEFT + z) * 2, b = TO_RIGHT(z) * 2, tx = PIXELS(TARGET_X);
        bool down = ZONE_BOTTOM(a) != ZONE_BOTTOM(z);
        u16 way = down ? ZONE_TOP(b) - ZONE_TOP(a) : ZONE_TOP(a) - ZONE_TOP(b);
        u16 part = slope(way, ZONE_RIGHT(a), ZONE_LEFT(b), SCREEN_W, tx);
        RoomTop = down ? ZONE_TOP(a) + part : ZONE_TOP(a) - part;
        way = down ? ZONE_BOTTOM(b) - ZONE_BOTTOM(a) : ZONE_BOTTOM(a) - ZONE_BOTTOM(b);
        part = slope(way, ZONE_RIGHT(a), ZONE_LEFT(b), SCREEN_W, tx);
        RoomBottom = down ? ZONE_BOTTOM(a) + part : ZONE_BOTTOM(a) - part;
        keep_inside(TARGET_Y, RoomTop, RoomBottom, SCREEN_H);
    } else {
        u16 a = W8(TO_UPPER + z) * 2, b = W8(TO_LOWER + z) * 2, ty = PIXELS(TARGET_Y);
        bool right = ZONE_RIGHT(a) != ZONE_RIGHT(z);
        u16 way = right ? ZONE_LEFT(b) - ZONE_LEFT(a) : ZONE_LEFT(a) - ZONE_LEFT(b);
        u16 part = slope(way, ZONE_BOTTOM(a), ZONE_TOP(b), SCREEN_H, ty);
        RoomLeft = right ? ZONE_LEFT(a) + part : ZONE_LEFT(a) - part;
        way = right ? ZONE_RIGHT(b) - ZONE_RIGHT(a) : ZONE_RIGHT(a) - ZONE_RIGHT(b);
        part = slope(way, ZONE_BOTTOM(a), ZONE_TOP(b), SCREEN_H, ty);
        RoomRight = right ? ZONE_RIGHT(a) + part : ZONE_RIGHT(a) - part;
        keep_inside(TARGET_X, RoomLeft, RoomRight, SCREEN_W);
    }
}

/* $B5E7C5: which zones the picture may show, and the target inside them */
static void limit_target(void)
{
    u16 x = PIXELS(TARGET_X), y = PIXELS(TARGET_Y);
    if (ZONE_LEFT(0) >= x)    FP(TARGET_X) = (FP(TARGET_X) & 0xFF000000 /* always 0 in play */) | ZONE_LEFT(0) << 8;
    else if (CameraMaxX < x)  FP(TARGET_X) = (FP(TARGET_X) & 0xFF000000) | CameraMaxX << 8;
    if (ZONE_TOP(0) >= y)     FP(TARGET_Y) = (FP(TARGET_Y) & 0xFF000000) | ZONE_TOP(0) << 8;
    else if (CameraMaxY < y)  FP(TARGET_Y) = (FP(TARGET_Y) & 0xFF000000) | CameraMaxY << 8;

    u16 z = CurrentZone;
    if (z) {
        u16 fx = PIXELS(FOLLOWED_X), fy = PIXELS(FOLLOWED_Y);
        Scratch92 = (fx >= ZONE_LEFT(z)) << 3 | (fx >= ZONE_RIGHT(z)) << 2 | (fy >= ZONE_TOP(z)) << 1 | (fy >= ZONE_BOTTOM(z));
        if (Scratch92 != 10) { u16 other = next_zone(z); if (other) z = other; }
    } else if (LastZone) z = find_zone();
    CurrentZone = z;

    /* each side: the zone itself, or the neighbour there, or the neighbour's neighbour */
    u16 e, f;
    e = z; Scratch92 = z;
    if (z && (e = pick(TO_LEFT, z, looks_left))) {
        if (PIXELS(TARGET_X) < ZONE_LEFT(e)) { Scratch92 = e; if ((f = pick(TO_LEFT, e, looks_left))) e = f; }
    } else e = z;
    RoomLeft = ZONE_LEFT(e);
    e = z; Scratch92 = z;
    if (z && (e = pick_right(z))) {
        if ((u16)(ZONE_RIGHT(e) - SCREEN_W) < PIXELS(TARGET_X)) { Scratch92 = e; if ((f = pick_right(e))) e = f; }
    } else e = z;
    RoomRight = ZONE_RIGHT(e);
    e = z; Scratch92 = z;
    if (z && (e = pick(TO_UPPER, z, looks_up))) {
        if (PIXELS(TARGET_Y) < ZONE_TOP(e)) { Scratch92 = e; if ((f = pick(TO_UPPER, e, looks_up))) e = f; }
    } else e = z;
    RoomTop = ZONE_TOP(e);
    e = z; Scratch92 = z;
    if (z && (e = pick(TO_LOWER, z, looks_down))) {
        if ((u16)(ZONE_BOTTOM(e) - SCREEN_H) < PIXELS(TARGET_Y)) { Scratch92 = e; if ((f = pick(TO_LOWER, e, looks_down))) e = f; }
    } else e = z;
    RoomBottom = ZONE_BOTTOM(e);

    if (++ChecksumAt & 0x8000) ChecksumAt--;
    if (ZONE_KIND(z) & ZONE_SLOPES) { room_in_sloping_zone(); return; }
    keep_inside(TARGET_X, RoomLeft, RoomRight, SCREEN_W);
    keep_inside(TARGET_Y, RoomTop, RoomBottom, SCREEN_H);
}

/* ---- moving ------------------------------------------------------------------------------------------------------------------------- */
/* $B5EE79: shaking: in every fourth frame half as strong as before and the other way; in the three frames between nothing */
static u16 shake_now(int strength_at, bool backwards)
{
    u16 strength = W16(strength_at);
    W16(strength_at) = strength >> 1;
    return strength < 0x40 ? 0 : backwards ? -strength : strength;
}
static void shake(void)
{
    ShakeNowX = ShakeNowY = 0;
    if (FrameCounter & 3) return;
    ShakeNowX = shake_now(0x0AF6, ShakeSigns & 0x4000);
    ShakeNowY = shake_now(0x0AF8, ShakeSigns & 0x8000);
    ShakeSigns ^= 0xC000;
}

/* $B5EEBF, $B5EFB4: the camera's speed. It takes over the target's own speed, and a part of the way that is still left: 1 / 2^ease_way, at least $8 / 256 pixel. The change in
 * one frame is 1 / 2^ease_change of the difference, but not more than `limit`; when it would turn round, the speed is halved instead. */
static int shifts(u8 ease) { return ease > 0x80 ? 0 : ease < 31 ? ease : 31; }      /* 31: nothing but the sign is left */
static void change_speed(int speed, int previous, int target, int camera, u8 ease_change, u8 ease_way, u16 limit)
{
    u32 left = FP(previous) - FP(camera);                   /* the way still to go */
    u32 moved = FP(target) - FP(previous);
    FP(0x0AA8) = moved;                                     /* the scratch words are RoomLeft ... RoomBottom, which are not needed any more */
    s32 change = (s32)(moved + left);
    change >>= shifts(ease_change);
    Scratch92 = (u16)change;
    if (change >> 16 & 0x80) {                              /* negative (the original looks at bit 7 of the upper word, X is 8 bits wide) */
        Scratch94 = 0xFFFF;
        if ((u16)-limit >= Scratch92) Scratch92 = -limit;
    } else {
        Scratch94 = 0;
        if (limit < Scratch92) Scratch92 = limit;
    }
    int n = shifts(ease_way);
    if (n) {
        u16 low = (u16)left;
        if (left & 0x80000000) {
            if (low < 0xFFE0) {
                left = (u32)((s32)left >> n);
                low = (u16)left;
                if (low >= 0xFFF8) low = 0xFFF8;
            }
        } else if (low >= 0x20) {
            left >>= n;
            low = (u16)left;
            if (low < 8) low = 8;
        }
        left = (left & 0xFFFF0000) | low;
    }
    u32 wanted = FP(0x0AAC) = moved + left;
    if (wanted != 0) {
        u32 now = FP(speed) += fp(Scratch92, Scratch94);
        if ((now ^ wanted) & 0x80000000) { FP(speed) = (s32)now >> 1; return; }
        if (wanted & 0x80000000 ? wanted < now : wanted >= now) return;
    }
    FP(speed) = wanted;
}

/* the way of one frame: at most 8 pixels */
static u32 step_of(int speed, u16 shaking)
{
    s32 step = (s32)(FP(speed) + (u32)(s32)(s16)shaking);
    return step > 0x800 ? 0x800 : step < -0x800 ? (u32)-0x800 : (u32)step;
}
static void keep_pixels(int at, u16 first, u16 last) { u16 v = PIXELS(at); if (first >= v) PIXELS(at) = first; else if (last < v) PIXELS(at) = last; }

/* $B5EF97: up and down the camera is quick or slow, by where the Kong is on the picture */
static void change_speed_y(void)
{
    u8 change = (u8)EaseY, way = EaseY >> 8;
    u16 limit = StepLimitYSet;
    u16 y = PIXELS(FOLLOWED_Y), top = PIXELS(CAMERA_Y);
    u8 fell = (u8)(y - PrevFollowedY);                      /* pixels since the last frame */
    int quick = 0;
    if (PIXELS(TARGET_Y) < PIXELS(PREV_TARGET_Y) && PIXELS(TARGET_Y) < top) {               /* the target goes up, and is above the picture's edge */
        u16 v = y - 0x20; if (v & 0x8000) v = 0;
        if (v < top && fell < 0xFD) quick = fell < 0xFA ? 2 : 1;
    } else {
        u16 v = y - 0xC0; if (v & 0x8000) v = 0;
        if (v >= top) {
            if ((u16)(v - top) >= 0x18) quick = 2;
            else if (fell >= 3 && fell < 0x80) quick = fell < 8 ? 1 : 2;
        }
    }
    if (quick == 1) { change = way = 3; limit = 0x00C0; }
    if (quick == 2) { change = way = 2; limit = 0x0240; }
    StepLimitY = limit;
    change_speed(SPEED_Y, PREV_TARGET_Y, TARGET_Y, CAMERA_Y, change, way, limit);
}

/* A checksum over the program's first routine, $8083C1-$8085DF, one word in each frame, a byte further on each time. If it is wrong, the level ends 256 pixels before its right edge, 9 seconds
 * after it began: probably against changes of the region check there. */
static void check_program(void)
{
    if (ChecksumAt & 0x8000) return;
    u16 at = ChecksumAt;
    ASSUME(at <= 0x021F);                                   /* it counts from 0 and is stopped here */
    Checksum += mem16(((u32)(Scratch92 = 0x0080) << 16 | at) + 0x83C0);
    if (at < 0x021F) return;
    ChecksumAt = 0x8000 | at >> 1;
    if ((u16)(Checksum + 0x2315) != 0x9BEA) W16(0x0AFD)--;
}

/* $B5ED70 */
static void move_camera(void)
{
    check_program();
    Scratch92 = 0;
    if (PauseWho & 0x80) return;
    shake();
    if (!(PauseWho & 2)) {
        change_speed_y();
        FP(CAMERA_Y) += step_of(SPEED_Y, ShakeNowY);
        keep_pixels(CAMERA_Y, 0x100, CameraMaxY);
        CameraStepY = PIXELS(CAMERA_Y) - CameraY;
        CameraY = PIXELS(CAMERA_Y);
        CameraYLessOne = CameraY - 1;
    }
    if (!(PauseWho & 1)) {
        change_speed(SPEED_X, PREV_TARGET_X, TARGET_X, CAMERA_X, (u8)EaseX, EaseX >> 8, StepLimitX);
        FP(CAMERA_X) += step_of(SPEED_X, ShakeNowX);
        if (FP(CAMERA_X) & 0x80000000) FP(CAMERA_X) = 0;
        keep_pixels(CAMERA_X, 0x100, CameraMaxX);
        CameraStepX = PIXELS(CAMERA_X) - CameraX;
        CameraX = PIXELS(CAMERA_X);
        W16(0x17B9) = W16(CAMERA_X);                        /* the fraction, before CameraX */
    }
}

/* $B5E50D: once in each frame of a level */
void update_camera(void)
{
    PrevFollowedY = PIXELS(FOLLOWED_Y);
    FP(PREV_TARGET_X) = FP(TARGET_X);
    FP(PREV_TARGET_Y) = FP(TARGET_Y);
    u16 object = FollowInstead ? FollowInstead : ActiveKong;
    ASSUME(is_object(object));
    look_at_object(object);
    u16 way = StageCameraWays & 15;
    ASSUME(way < 3);                                        /* two tables of three routines */
    if (way == 1) { aim_x_swaying(); aim_y_swaying(); }
    else { aim_x(); if (way == 0) aim_y(0); else aim_y_at_object(); }
    limit_target();
    move_camera();
}
NATIVE(0xB5E50D, update_camera, RTL, 0) { update_camera(); }

/* $B5F0CD, $B5F0ED: the picture shakes, first to the left or up if strength is negative */
void shake_sideways(u16 strength, bool negative) { ShakeX = negative ? -strength : strength; ShakeSigns &= ~0x4000; }
void shake_up_down(u16 strength, bool negative)  { ShakeY = negative ? -strength : strength; ShakeSigns |= 0x8000; }
NATIVE(0xB5F0CD, shake_sideways, RTL, X | Y) { shake_sideways(cpu.a, cpu.n); }      /* the caller has just loaded A */
NATIVE(0xB5F0ED, shake_up_down, RTL, X | Y) { shake_up_down(cpu.a, cpu.n); }
