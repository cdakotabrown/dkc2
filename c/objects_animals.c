/* The animals one can ride, as long as nobody does or while they carry a Kong: $B38A38-$B390B3, and two things that belong to them. docs/objects.md
 * Types $190, $194, $198, $19C, $1A0; the ridden one is Animal, its type AnimalType. */
#include "objects.h"

/* fields */
#define NO_MOUNT_TIME(o) OBJ_42(o)      /* frames until it can be mounted (again) */
#define WALK_SPEED(o)    OBJ_44(o)
#define AWAY_COUNT(o)    OBJ_4A(o)      /* frames it may still be off the screen */

enum { ANIMAL_WAITS = 0, ANIMAL_RIDDEN = 1, ANIMAL_WALKS = 2, ANIMAL_RIDDEN_2 = 4, ANIMAL_RETURNS = 8, ANIMAL_FALLS = 9 };
enum { SWIMMER_WAITS = 4, SWIMMER_SWIMS = 6 };
enum { ANIMAL_2 = 0x194, ANIMAL_3 = 0x198, ANIMAL_5 = 0x1A0 /* the one that lives in water */ };
enum { ACTION_MOUNT = 0x17 };

/* $B38BB4: message 2: it vanishes, and three things fly away from where it was */
static bool vanish_if_told(void)
{
    u16 self = this_object();
    if (OBJ_MESSAGE(self) != 2) return false;
    remove_object();
    self = CurObject;
    OBJ_Y(self) -= 0x18;
    OBJ_TYPE(self)++;                       /* not free yet, so that the three do not get its place */
    spawn(0x122); spawn(0x124); spawn(0x126);
    OBJ_TYPE(CurObject) = 0;
    return true;
}
NATIVE(0xB38BB4, vanish_if_told, RTS, X | C) { cpu.c = vanish_if_told(); cpu.x = CurObject; }

/* $B38BEA: on deadly ground it is thrown up and falls out of the level */
static bool fall_off_if_on_moving_floor(u16 self)
{
    if (!(OBJ_GROUND(self) & 0x0100)) return false;
    OBJ_STATE(self) = ANIMAL_FALLS;
    OBJ_YSPEED(self) = 0xFB00;
    start_animal_animation(0x014C);
    return true;
}
NATIVE(0xB38BEA, fall_off_if_on_moving_floor, RTS, C) { ASSUME(cpu.x == this_object()); cpu.c = fall_off_if_on_moving_floor(cpu.x); }

/* $B38CC5: under the Kong */
static void stay_under_kong(void)
{
    u16 self = this_object(), kong = active_kong();
    OBJ_X(self) = looks_left(self) ? OBJ_X(kong) - ANIMAL_HOLD_X : OBJ_X(kong) + ANIMAL_HOLD_X;
    OBJ_Y(self) = OBJ_Y(kong) + ANIMAL_HOLD_Y;
    set_bits(self + 0x12, ATTR_FLIP_X | ATTR_FLIP_Y, OBJ_ATTR(kong));
}
NATIVE(0xB38CC5, stay_under_kong, RTS, 0) { stay_under_kong(); }

/* $B38CAB: the second Kong is where the animal is */
static void take_other_kong_along(void)
{
    if (!(GameFlags & 0x4000)) return;
    u16 kong = other_kong(), animal = Animal;
    if (!animal) return;
    OBJ_X(kong) = OBJ_X(animal);
    OBJ_Y(kong) = OBJ_Y(animal);
}
NATIVE(0xB38CAB, take_other_kong_along, RTS, 0) { take_other_kong_along(); }

/* $B38CF8: once more the same as fall() */
NATIVE(0xB38CF8, animal_fall, RTS, 0) { fall(this_object()); }

/* $B38D1D: a Kong who falls onto it gets on. Not with something in the hands, and not when hurt. */
bool mount_if_touched(void)
{
    u16 self = this_object();
    if (NO_MOUNT_TIME(self)) { NO_MOUNT_TIME(self)--; return false; }
    if (!below(OBJ_Y(self) - CameraY, 0x110)) return false;             /* below the screen */
    load_hit_box();
    fixed_hit_box((u16)(OBJ_TYPE(self) - 0x190) / 4 + 1);
    if (!touches_kong(4)) return false;
    if (AnimalType || CarriedThing || OtherObject != ActiveKong || (kong_state_flags() & 9)) return false;
    u16 kong = OtherObject;
    if (OBJ_TYPE(self) == ANIMAL_3) {
        if (OBJ_CONTACT(kong) & 0x1001) return false;                   /* only from the air */
    } else {
        if (OBJ_TYPE(self) != ANIMAL_5 && negative(OBJ_YSPEED(kong))) return false;
        if (below(OBJ_Y(self), OBJ_Y(kong)) || (OBJ_CONTACT(kong) & 0x0100)) return false;
    }
    ask_kong_action(ACTION_MOUNT);
    return true;
}
NATIVE(0xB38D1D, mount_if_touched, RTS, C) { cpu.c = mount_if_touched(); }

/* $B38AC2, $B38B72 */
static void turn_at_wall(void)
{
    u16 self = this_object();
    if (!(OBJ_CONTACT(self) & 2)) return;
    OBJ_ATTR(self) ^= ATTR_FLIP_X;
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = forward(self, WALK_SPEED(self));
}
NATIVE(0xB38AC2, turn_at_wall, RTS, 0) { turn_at_wall(); }
NATIVE(0xB38B72, turn_at_wall_2, RTS, 0) { turn_at_wall(); }

/* state 8: gone if this is a bonus room and one is ridden, else it waits */
static void return_or_vanish(u16 waiting)
{
    if (StageKind == 1 && AnimalType) remove_object();
    else OBJ_STATE(this_object()) = waiting;
}

static void waits_on_ground(void)
{
    mount_if_touched();
    fall(this_object());
    move_on_map();
    run_animation();
    leave_if_away();
}

static void walks_on_ground(void)
{
    if (mount_if_touched()) return;
    fall(this_object());
    turn_xspeed(7);
    move_on_map();
    turn_at_wall();
    run_animation();
    leave_if_away();
}

/* $B38A38: types $190 and $19C */
static void animal_walker(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 10);           /* the table's length; the states are only set here and when a Kong gets on or off */
    switch (OBJ_STATE(self)) {
    case ANIMAL_WAITS:
        if (!vanish_if_told() && !fall_off_if_on_moving_floor(self)) waits_on_ground();
        break;
    case ANIMAL_RIDDEN: case ANIMAL_RIDDEN_2: case 5: case 6:
        stay_under_kong();
        run_animation();
        break;
    case ANIMAL_WALKS:
        if (!vanish_if_told() && !fall_off_if_on_moving_floor(self)) walks_on_ground();
        break;
    case ANIMAL_RETURNS:
        return_or_vanish(ANIMAL_WAITS);
        break;
    case ANIMAL_FALLS:
        fall(self);
        move_by_speed();
        turn_xspeed(7);
        leave_if_away();
        break;
    }                                       /* 3 and 7: nothing */
}
NATIVE(0xB38A38, animal_walker, OBJ, 0) { animal_walker(); }

/* $B38B08: type $194: does not mind the moving floor */
static void animal_climber(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 10);
    switch (OBJ_STATE(self)) {
    case ANIMAL_WAITS:    if (!vanish_if_told()) waits_on_ground(); break;
    case ANIMAL_RIDDEN: case ANIMAL_RIDDEN_2: case 5: case 6: stay_under_kong(); break;
    case ANIMAL_WALKS:    if (!vanish_if_told()) walks_on_ground(); break;
    case ANIMAL_RETURNS:  return_or_vanish(ANIMAL_WAITS); break;
    }
}
NATIVE(0xB38B08, animal_climber, OBJ, 0) { animal_climber(); }

/* $B38C06: type $198: flies; it waits where it is, and leaves upwards */
static void animal_flier(void)
{
    enum { FLIES_AWAY = 10 };
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 11);
    switch (OBJ_STATE(self)) {
    case ANIMAL_WAITS:
        if (vanish_if_told() || fall_off_if_on_moving_floor(self)) break;
        mount_if_touched();
        move_on_map();
        run_animation();
        if (LevelNumber != 0x24) leave_if_away();
        break;
    case ANIMAL_RIDDEN:
        stay_under_kong();
        take_other_kong_along();
        run_animation();
        break;
    case ANIMAL_WALKS:   if (!vanish_if_told()) OBJ_STATE(this_object()) = ANIMAL_WAITS; break;
    case ANIMAL_RETURNS: return_or_vanish(ANIMAL_WAITS); break;
    case ANIMAL_FALLS:
        fall(self);
        move_by_speed();
        turn_xspeed(7);
        leave_if_away();
        break;
    case FLIES_AWAY:
        OBJ_YSPEED(self) = 0xFE70;
        OBJ_XSPEED(self) = 0;
        move_by_speed();
        run_animation();
        leave_if_away();
        break;
    }
}
NATIVE(0xB38C06, animal_flier, OBJ, 0) { animal_flier(); }

/* ---- type $1A0, in water ---- */
/* $B38E81: true = it has been off the screen for 300 frames */
static bool away_too_long(void)
{
    bool away = is_away();
    u16 self = this_object();
    if (away) return negative(--AWAY_COUNT(self));
    AWAY_COUNT(self) = 300;
    return false;
}
NATIVE(0xB38E81, away_too_long, RTS, C) { cpu.c = away_too_long(); }

/* $B38E9A: above the surface it falls back, below it neither sinks nor rises */
static void stay_in_water(void)
{
    u16 self = this_object();
    OBJ_YSPEED(self) = 0;
    if (depth_in_water() == 1) OBJ_YSPEED(self) = 0x0400;
}
NATIVE(0xB38E9A, stay_in_water, RTS, 0) { stay_in_water(); }

/* $B38DA6 */
static void animal_swimmer(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 10);
    switch (OBJ_STATE(self)) {
    case ANIMAL_WAITS: case 9:
        if (!vanish_if_told()) waits_on_ground();
        break;
    case ANIMAL_RIDDEN:
        stay_under_kong();
        run_animation();
        break;
    case SWIMMER_WAITS:
        mount_if_touched();
        stay_in_water();
        move_on_map();
        run_animation();
        if (LevelNumber == 0x8F && W16(0x0915)) remove_object();
        else leave_if_away();
        break;
    case SWIMMER_SWIMS:
        if (vanish_if_told() || mount_if_touched()) break;
        if (away_too_long()) { remove_object(); break; }
        if (OBJ_CONTACT(self) & 2) {
            OBJ_ATTR(self) ^= ATTR_FLIP_X;
            OBJ_XSPEED(self) = OBJ_XTARGET(self) = forward(self, 0x0200);
        }
        stay_in_water();
        move_on_map();
        run_animation();
        break;
    case ANIMAL_RETURNS: return_or_vanish(SWIMMER_WAITS); break;
    }
}
NATIVE(0xB38DA6, animal_swimmer, OBJ, 0) { animal_swimmer(); }

/* ---- type $2E0: swims beside the active Kong ------------------------------------------------------------------ */
#define Companion W16(0x0989)               /* object, 0 = it is not wanted any more */
#define Tmp5E W16(0x005E)
#define Tmp60 W16(0x0060)

/* the way, times 16, is the speed wanted, at most 8 pixels per frame */
static u16 speed_for(u16 way)
{
    u16 speed = way << 4;
    if (negative(way)) return below(speed, 0xF800) ? 0xF800 : speed;
    return below(speed, 0x0800) ? speed : 0x0800;
}
NATIVE(0xB38F62, companion_x, RTS, 0) { u16 self = this_object(); OBJ_XTARGET(self) = speed_for(Tmp5E - OBJ_X(self)); }
NATIVE(0xB38F91, companion_y, RTS, 0) { u16 self = this_object(); OBJ_YTARGET(self) = speed_for(Tmp60 - OBJ_Y(self)); }

/* $B38F40: 64 pixels behind the Kong and 16 above its feet */
static void companion_steer(void)
{
    u16 self = this_object(), kong = active_kong();
    Tmp5E = OBJ_X(kong) + forward(kong, (u16)-0x40);
    Tmp60 = OBJ_Y(kong) - 0x10;
    OBJ_XTARGET(self) = speed_for(Tmp5E - OBJ_X(self));
    OBJ_YTARGET(self) = speed_for(Tmp60 - OBJ_Y(self));
}
NATIVE(0xB38F40, companion_steer, RTS, 0) { companion_steer(); }

/* $B38F16: 3/4 of the greater speed, at least $160 */
static void companion_animation_speed(u16 self)
{
    u16 x = Tmp32 = absolute(OBJ_XSPEED(self)), y = absolute(OBJ_YSPEED(self));
    u16 speed = below(y, x) ? x : y;
    Tmp5E = speed >> 1;
    speed = (speed >> 2) + (speed >> 1);
    OBJ_ANIM_SPEED(self) = below(speed, 0x0160) ? 0x0160 : speed;
}
NATIVE(0xB38F16, companion_animation_speed, RTS, 0) { ASSUME(cpu.x == this_object()); companion_animation_speed(cpu.x); }

/* $B38EAD */
static void companion(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 4);
    switch (OBJ_STATE(self)) {
    case 3:                                 /* made anew: only one is wanted */
        if (Companion) { remove_object(); break; }
        OBJ_STATE(self) = 0;
        /* fall through */
    case 0:
        Companion = self;
        companion_steer();
        turn_xspeed(7);
        turn_yspeed(7);
        move_by_speed();
        if (!below(CameraX + 0x14, OBJ_X(self))) OBJ_X(self) = CameraX + 0x14;      /* never out of the picture on the left */
        companion_animation_speed(self);
        run_animation();
        break;
    case 2:
        OBJ_X(self) = CameraX + 0x80;
        OBJ_STATE(self) = 0;
        break;
    }
}
NATIVE(0xB38EAD, companion, OBJ, 0) { companion(); }

/* ---- type $134: the small picture of the animal ----------------------------------------------------------------
 * It flies from the Kong to its place at the edge of the screen, and stays as long as there is a second Kong and the same animal is ridden. */
#define Move32   (*(u32_any *)&snes.wram[0x32])     /* 16.16: where it is */
#define Target32 (*(u32_any *)&snes.wram[0x36])     /* where it goes */
#define Step32   (*(u32_any *)&snes.wram[0x3A])
#define Size32   (*(u32_any *)&snes.wram[0x3E])
typedef struct { u32 v; } __attribute__((packed, may_alias)) u32_any;
#define ICON_X(o)      OBJ_42(o)
#define ICON_Y(o)      OBJ_44(o)
#define ICON_ANIMAL(o) OBJ_46(o)

/* $B390D7: a 16th, rounded towards 0; the size of it stays in $3E */
static void sixteenth(void)
{
    bool back = Step32.v >> 31;
    Size32.v = (back ? -Step32.v : Step32.v) >> 4;
    Step32.v = back ? -Size32.v : Size32.v;
}
/* its two halves */
NATIVE(0xB390E5, sixteenth_up, RTS, X) { Step32.v >>= 4; Size32.v = Step32.v; }
NATIVE(0xB390FE, negate_step, RTS, X) { Step32.v = -Step32.v; }
NATIVE(0xB390D7, sixteenth, RTS, X) { sixteenth(); }

/* $B390B4: a 16th of the way to go. 0 = near enough (less than a 16th of a pixel per frame) */
static u16 glide(void)
{
    Step32.v = Target32.v - Move32.v;
    sixteenth();
    Move32.v += Step32.v;
    return W16(0x3F) & 0xFFF0;
}
NATIVE(0xB390B4, glide, RTS, A | X) { cpu.a = glide(); }

/* $B38FC0 */
static void animal_icon(void)
{
    enum { STARTS = 0, FLIES = 1, STAYS = 2, BLINKS = 3, DELAY = 4, THERE = 5 };
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 6);
    switch (OBJ_STATE(self)) {
    case STARTS:
        OBJ_STATE(self) = DELAY;
        ICON_ANIMAL(self) = AnimalType;
        OBJ_48(self) = 4;
        break;
    case FLIES:
        W16(0x32) = OBJ_X_FRACTION(self); W16(0x34) = OBJ_X(self); W16(0x36) = 0x8000; W16(0x38) = ICON_X(self);
        Tmp5E = glide();
        OBJ_X_FRACTION(self) = W16(0x32); OBJ_X(self) = W16(0x34);
        W16(0x32) = OBJ_Y_FRACTION(self); W16(0x34) = OBJ_Y(self); W16(0x36) = 0x8000; W16(0x38) = ICON_Y(self);
        Tmp60 = glide();
        OBJ_Y_FRACTION(self) = W16(0x32); OBJ_Y(self) = W16(0x34);
        if (Tmp5E | Tmp60) break;
        OBJ_X(self) = ICON_X(self);
        OBJ_Y(self) = ICON_Y(self);
        OBJ_STATE(self)++;
        break;
    case STAYS:
        if (GameFlags & 0x4000) { if (ICON_ANIMAL(self) != AnimalType) remove_object(); break; }
        OBJ_STATE(self)++;
        OBJ_42(self) = 0x40;
        break;
    case BLINKS: {                          /* faster and faster */
        u16 left = --OBJ_42(self);
        if (negative(left)) { remove_object(); break; }
        u16 pause = below(left, 0x0A) ? 0 : below(left, 0x20) ? 1 : 3;
        if (!(FrameCounter & pause)) OBJ_VISIBLE(self) ^= 0x4000;
        break;
    }
    case DELAY:
        if (negative(--OBJ_48(self))) OBJ_STATE(self) = FLIES;
        break;
    case THERE:
        OBJ_X(self) = ICON_X(self);
        OBJ_Y(self) = ICON_Y(self);
        ICON_ANIMAL(self) = AnimalType;
        OBJ_STATE(self) = STAYS;
        break;
    }
}
NATIVE(0xB38FC0, animal_icon, OBJ, 0) { animal_icon(); }

/* $B39118: makes it, at the place of the object being run */
void show_animal_icon(void)
{
    if (!AnimalType) return;
    if (!spawn_script(rom16(0xFF0D00 + ((u16)(AnimalType - 0x190) >> 1)))) return;
    u16 self = this_object(), icon = NewObject;
    if (MapLevel == 0x62) ICON_Y(icon) = 0xB6;
    OBJ_X(icon) = OBJ_X(self) - CameraX;
    OBJ_Y(icon) = OBJ_Y(self) - CameraY;
    OBJ_X_FRACTION(icon) = OBJ_Y_FRACTION(icon) = 0x8000;
    OBJ_FRAME(icon) = AnimalType + 0x1908;
}
NATIVE(0xB39118, show_animal_icon, RTL, 0) { ASSUME(AnimalType < 0x1A4); show_animal_icon(); }
