/* Barrels that take the Kongs in and fire them, type $140; the metal cannon $13C; and the sign on the barrels, $120. $B3E65C-$B3F4D7. docs/things.md */
#include "things.h"

#define FrameCount      W16(0x002A)
#define Entrance        W16(0x08A6)

/* ---- fields ---- */
#define HOME_X(o)       OBJ_X_FRACTION(o)       /* the barrel's place without its way; it has no fractions */
#define HOME_Y(o)       OBJ_Y_FRACTION(o)
#define TURNS_INTO(o)   OBJ_XTARGET(o)          /* CF_ANIMAL: which animal, 0-4; CF_STAGE: stage and entrance, a byte each */
#define WAY_FULL(o)     OBJ_28(o)               /* speed on its way, 1/256 pixel per frame */
#define WAY_SLOWEST(o)  OBJ_22(o)
#define SHOT(o)         OBJ_XPUSH(o)            /* low byte: speed; high byte: how long it can be steered */
#define FLAGS(o)        OBJ_YTARGET(o)          /* CB_... */
#define CAMERA_AT(o)    OBJ_ANIMATION(o)        /* tiles of 256 pixels: where the camera looks while they are inside, 0 = where it fires to */
#define WAIT(o)         OBJ_ANIM_TIME(o)
#define TURNING(o)      OBJ_ANIM_SPEED(o)       /* angle per frame */
#define SIGN(o)         OBJ_ANIM_SCRIPT(o)      /* object */
#define ONLY_AFTER(o)   OBJ_ANIM_ROUTINE(o)     /* state 14: only there when the level was begun at that entrance */
#define REST_AND_AIM(o) OBJ_42(o)               /* low byte: angle at rest; high byte: angle to fire at */
#define TIME_IN(o)      OBJ_44(o)               /* frames, high byte $FF... = for ever */
#define KIND(o)         OBJ_46(o)               /* CF_... */
#define ANGLE(o)        OBJ_48(o)               /* $10000 = once round, 0 = up, clockwise */
#define WAY_FRACTION(o) OBJ_4A(o)               /* how far it is on its way */
#define WAY(o)          OBJ_4C(o)
#define WAY_LENGTH(o)   OBJ_4E(o)
#define PAUSE(o)        OBJ_50(o)               /* frames it stands still at each quarter; 0 = turns without a stop */
#define WAY_EASE(o)     OBJ_MOVEMENT(o)         /* so many pixels before the ends it goes slower */
#define MARK(o)         OBJ_PARAMETER(o)        /* for mark_done() */
enum { CF_ONLY_SECOND = 1, CF_ONLY_FIRST = 2, CF_WHO = 3 /* 3 = nobody */, CF_BY_ITSELF = 4, CF_HIDDEN = 8, CF_STEERED = 0x10 /* the pad moves it */,
       CF_BACKWARDS = 0x20, CF_ACROSS = 0x80, CF_UP_DOWN = 0x100, CF_X_MIRRORED = 0x200, CF_Y_MIRRORED = 0x400, CF_AT_ONCE = 0x800,
       CF_TURNED = 0x1000 /* the pad turns it */, CF_STAGE = 0x2000, CF_CURVE = 0x4000 /* another curve for the speed of the Kong in flight */, CF_ANIMAL = 0x8000 };
enum { CB_WAY_BACK = 0x8000, CB_MOVES = 0x4000, CB_FIRE = 0x2000, CB_FULL = 0x1000, CB_READY = 0x0800 };
enum { WAITS = 1, TAKEN = 2, TURNS_TO_AIM = 3, BEFORE_SHOT = 4, SHOT_DONE = 5, TURNS_BACK = 6, ONLY_CAMERA = 7, TURNS_ROUND = 8, STEERED = 9, SWINGS = 10,
       SWING_PAUSE = 11, SHAKES = 12, LEFT_EMPTY = 13, STARTS_LATER = 14 };

/* ---- numbers --------------------------------------------------------------------------------------------------------------------- */
static u16 asr1(u16 v) { return (s16)v >> 1; }
static u16 asr3(u16 v) { return (s16)v >> 3; }
static u16 swapped(u16 v) { return (u16)(v << 8 | v >> 8); }

/* $B3F437: a 32-bit number at $32 divided by the byte at $36: 24 bits at $38. By hand, a byte at a time, with the hardware's divider */
static u16 divide(u16 a, u8 by, u16 *rest)
{
    enum { WRDIV = 0x4204, WRDIVB = 0x4206, RDDIV = 0x4214, RDMPY = 0x4216 };
    reg16(WRDIV, a);
    reg8(WRDIVB, by);
    *rest = regr8(RDMPY) | regr8(RDMPY + 1) << 8;
    return regr8(RDDIV) | regr8(RDDIV + 1) << 8;
}
static void divide_long(void)
{
    u8 by = W8(0x36);
    u16 rest;
    W16(0x37) = W16(0x39) = W16(0x3B) = 0;
    W16(0x3A) = divide(Tmp34, by, &rest);
    u32 sum = W16(0x39) + divide((u16)(rest << 8) | W8(0x33), by, &rest);
    W16(0x39) = sum;
    W16(0x3B) += sum >> 16;
    sum = W16(0x38) + divide((u16)(rest << 8) | W8(0x32), by, &rest);
    W16(0x38) = sum;
    W16(0x3A) += sum >> 16;
}
NATIVE(0xB3F437, divide_long, RTS, 0) { divide_long(); }
NATIVE(0xB3F42D, divide_long_far, RTL, 0) { divide_long(); }

/* $B3F431: A * X / Y (a byte) */
static void multiply_and_divide(u16 a, u16 b, u16 by)
{
    cpu.a = a;
    cpu.x = b;
    call(0xBBB2D1);                             /* 32 bits at $32 */
    W16(0x36) = by;
    divide_long();
}
NATIVE(0xB3F431, multiply_and_divide, RTS, 0) { multiply_and_divide(cpu.a, cpu.x, cpu.y); }

/* ---- a barrel that goes to and fro ------------------------------------------------------------------------------------------------------ */
/* $B3F396: one step on its way: full speed in the middle, slower in proportion near both ends */
static void step_on_way(void)
{
    u16 self = this_object();
    bool second_half = WAY(self) > WAY_LENGTH(self) >> 1;
    W16(0x5E) = second_half ? 0x8000 : 0;
    Tmp32 = second_half ? (u16)~WAY_FRACTION(self) : WAY_FRACTION(self);
    Tmp34 = second_half ? WAY_LENGTH(self) - WAY(self) : WAY(self);        /* to the nearer end */
    if (WAY_EASE(self) < Tmp34) {
        W16(0x38) = W16(0x3A) = 0;
        W16(0x39) = WAY_FULL(self);
    } else multiply_and_divide(W16(0x33), WAY_FULL(self), WAY_EASE(self));
    if (below(W16(0x39), WAY_SLOWEST(self))) W16(0x39) = WAY_SLOWEST(self);
    if (negative(FLAGS(self))) {
        u32 left = (u32)(WAY(self) << 16 | WAY_FRACTION(self)) - (W16(0x3A) << 16 | W16(0x38));
        WAY_FRACTION(self) = left;
        if (!(left & 0x80000000)) { WAY(self) = left >> 16; return; }
        WAY_FRACTION(self) = WAY(self) = 0;
    } else {
        u32 way = (u32)(WAY(self) << 16 | WAY_FRACTION(self)) + (W16(0x3A) << 16 | W16(0x38));
        WAY_FRACTION(self) = way;
        WAY(self) = way >> 16;
        if (!below(WAY_LENGTH(self), WAY(self))) return;
        WAY_FRACTION(self) = 0xFFFF;
        WAY(self) = WAY_LENGTH(self);
    }
    FLAGS(self) ^= CB_WAY_BACK;
}
NATIVE(0xB3F396, step_on_way, RTS, 0) { step_on_way(); }

/* $B3F33E */
static void goes_its_way(void)
{
    u16 self = this_object();
    if (!(FLAGS(self) & CB_MOVES)) return;
    step_on_way();
    if (KIND(self) & CF_ACROSS) OBJ_X(self) = HOME_X(self) + (KIND(self) & CF_X_MIRRORED ? negate(WAY(self)) : WAY(self));
    if (KIND(self) & CF_UP_DOWN) OBJ_Y(self) = HOME_Y(self) + (KIND(self) & CF_Y_MIRRORED ? negate(WAY(self)) : WAY(self));
}
NATIVE(0xB3F33E, goes_its_way, RTS, 0) { goes_its_way(); }

/* ---- how it looks -------------------------------------------------------------------------------------------------------------------------- */
/* $B3F2A6: the picture for its angle, 16 of them. Barrels of the simplest kind that never turn have others with a sign on them */
static void show_angle(void)
{
    enum { PICTURES = 0xB9F085, PICTURES_THAT_TURN = 0xB9F0A5, PICTURES_FIXED = 0xB3F2FE, FLIPS_FIXED = 0xB3F31E };
    u16 self = this_object();
    if (OBJ_TYPE(self) == 0x13C) return;
    u16 entry = (u16)(ANGLE(self) + 0x0800) >> 12 << 1;
    if ((KIND(self) & (CF_STAGE | CF_ANIMAL | 7)) != CF_BY_ITSELF) OBJ_FRAME(self) = rom16(PICTURES + entry);
    else if (swapped(REST_AND_AIM(self)) != REST_AND_AIM(self)) OBJ_FRAME(self) = rom16(PICTURES_THAT_TURN + entry);
    else {
        set_bits(self + 0x12, ATTR_FLIP_X | ATTR_FLIP_Y, rom16(FLIPS_FIXED + entry));
        OBJ_FRAME(self) = rom16(PICTURES_FIXED + entry);
    }
}
NATIVE(0xB3F2A6, show_angle, RTS, 0) { show_angle(); }

/* $B3EC87 */
static void set_time(void)
{
    u16 self = this_object();
    TIME_IN(self) = SHOT(self) & 0xFF00 ? SHOT(self) | 0xFF : 0;
}
NATIVE(0xB3EC87, set_time, RTS, X) { ASSUME(cpu.x == this_object()); set_time(); }

/* ---- the camera while they are inside ----------------------------------------------------------------------------------------------------------- */
#define CameraFlags     W16(0x0AB8)
#define CameraSpeedX    W16(0x0AEA)             /* probably */
#define CameraSpeedY    W16(0x0AF0)
#define CameraPushX     W16(0x0AEE)
#define CameraPushY     W16(0x0AF2)

/* $B3F05F */
static void hold_camera(void) { CameraFlags |= 0xC000; }
NATIVE(0xB3F05F, hold_camera, RTS, 0) { hold_camera(); }

/* $B3F0F4: into the middle. $B3F111: ahead, to where it fires (the high byte of A is the angle) */
static void camera_to_middle(void)
{
    CameraPushX = asr1(0x8000 - CameraSpeedX);
    CameraPushY = asr1(0x7800 - CameraSpeedY);
}
static void camera_to_aim(u16 aim)
{
    CameraPushX = asr1((u16)(negate(minus_sine(aim >> 8)) << 6) + 0x8000 - CameraSpeedX);
    CameraPushY = asr1((u16)(minus_cosine(aim >> 8) << 6) + 0x7800 - CameraSpeedY);
}
NATIVE(0xB3F0F4, camera_to_middle, RTS, 0) { camera_to_middle(); }
NATIVE(0xB3F111, camera_to_aim, RTS, 0) { camera_to_aim(cpu.a); }

/* $B3F01D */
static void aim_camera(void)
{
    u16 self = this_object(), at = CAMERA_AT(self);
    if (at) {
        CameraPushY = Tmp32 = CameraSpeedY >> 1;
        CameraPushY = (at & 0xFF00) + 0x3C00 - Tmp32;
        Tmp32 = CameraSpeedX >> 1;
        CameraPushX = (u16)(at << 8) + 0x4000 - Tmp32;
    } else if (KIND(self) & CF_AT_ONCE) camera_to_aim(REST_AND_AIM(self));
    else camera_to_middle();
}
NATIVE(0xB3F01D, aim_camera, RTS, 0) { ASSUME(cpu.x == this_object()); aim_camera(); }

/* ---- in --------------------------------------------------------------------------------------------------------------------------------------------- */
/* $B3F14C */
static void hold_kong(void)
{
    u16 self = this_object(), kong = active_kong();
    OBJ_X(kong) = OBJ_X(self);
    OBJ_Y(kong) = OBJ_Y(self);
}
NATIVE(0xB3F14C, hold_kong, RTS, C) { hold_kong(); }

static void no_picture(u16 object) { OBJ_FRAME(object) = OBJ_FRAME_SHOWN(object) = OBJ_ANIM_SPEED(object) = 0; }

/* $B3F0B8: the Kong disappears in it, with animal and partner */
static void hide_kongs(void)
{
    u16 kong = active_kong();
    OBJ_FRAME(kong) = rom16(0xB9F085);          /* the barrel's picture, not drawn */
    OBJ_FRAME_SHOWN(kong) = 0;
    OBJ_VISIBLE(kong) = HIDDEN;
    OBJ_COLLIDES(kong) = 0x10;
    if (Animal) no_picture(Animal);
    if (OtherKong == CarriedThing) no_picture(other_kong());
}
NATIVE(0xB3F0B8, hide_kongs, RTL, 0) { ASSUME(Animal == 0 || is_object(Animal)); hide_kongs(); }

/* Carried out by the Kongs' code at request 10: the active Kong is in */
#define KongCollides    W16(0x0A3C)             /* their OBJ_COLLIDES from before */
static void puff(void)
{
    EffectX = KongActionValue;
    EffectY = KongActionValue2;
    spawn(0x34);
}
/* $B3EF84 */
static void takes_kong(void)
{
    be_active_kong();
    call(0xB88EB8);                             /* throws away what they carry */
    S_BLINK(ActiveKongState) = 0;
    puff();
    u16 self = CurObject = EventObject, kong = active_kong();
    hold_kong();
    OBJ_STATE(kong) = STATE_BALLOON_LIFT;       /* the state is also that of a Kong in a barrel */
    KongCollides = OBJ_COLLIDES(kong);
    /* the original has forgotten to load a 0 here: all these get the word OBJ_COLLIDES, too */
    OBJ_MESSAGE(kong) = OBJ_XSPEED(kong) = OBJ_XTARGET(kong) = OBJ_YSPEED(kong) = OBJ_CONTACT(kong) = OBJ_COLLIDES(kong);
    OBJ_ANIM_FLAGS(kong) = 0;
    hide_kongs();
    if (OBJ_VISIBLE(self) == HIDDEN) OBJ_VISIBLE(self) = 0;        /* a hidden barrel shows itself */
    OBJ_STATE(self) = TAKEN;
    FLAGS(self) = (FLAGS(self) & ~CB_FIRE) | CB_FULL;
    aim_camera();
    WAIT(self) = 1;
    if (!(GameFlags & 0x4000)) return;
    kong = other_kong();
    if (OBJ_STATE(kong) == STATE_HELD_BY) OBJ_STATE(kong) = STATE_STICK_TO_ACTIVE;
    else if (!AnimalType || Animal) OBJ_STATE(kong) = STATE_32;
}
NATIVE(0xB3EF84, takes_kong, RTL, 0)
{
    ASSUME(is_object(EventObject) && EventObject >= THINGS_FIRST);
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
    ASSUME(Animal == 0 || is_object(Animal));
    takes_kong();
}

/* $B3F069, request 0F: the other Kong, thrown, has flown into it; the active one follows */
static void takes_other_kong(void)
{
    puff();
    call(0xB880A2);                             /* the other Kong is the object being run */
    u16 kong = other_kong(), self = other_object(EventObject);
    OBJ_STATE(kong) = STATE_HELD_BY;
    OBJ_42(kong) = self;
    OBJ_X(kong) = OBJ_X(self);
    OBJ_Y(kong) = OBJ_Y(self);
    OBJ_COLLIDES(kong) = OBJ_MESSAGE(kong) = OBJ_XSPEED(kong) = OBJ_XTARGET(kong) = OBJ_YSPEED(kong) = OBJ_CONTACT(kong) = 0;
    OBJ_FRAME(kong) = OBJ_FRAME_SHOWN(kong) = OBJ_ANIM_FLAGS(kong) = 0;
    CurObject = EventObject;
    aim_camera();
    be_active_kong();
    call(0xB8A57C);                             /* flies to the other */
}
NATIVE(0xB3F069, takes_other_kong, RTL, 0) { ASSUME(is_object(EventObject) && EventObject >= THINGS_FIRST); takes_other_kong(); }

/* $B3EEB9: does somebody come in? true = yes, the request is filed */
static bool looks_for_kongs(void)
{
    enum { KONG_1 = 0xE4, KONG_2 = 0xE8, BODY_OR_JUMP = 0x0406 };
    u16 self = this_object();
    if (!(FLAGS(self) & CB_READY)) return false;
    u32 routine = 0xB3EF84;                     /* takes_kong() */
    bool one_is_in = OBJ_STATE(other_kong()) == STATE_HELD_BY;
    if (one_is_in && OBJ_42(OtherKong) != self) return false;
    load_hit_box();
    if (!touches_player(8) || !(W16(0x09F5) & BODY_OR_JUMP)) return false;
    if (!one_is_in) {
        u16 who = KIND(self) & CF_WHO, other = OtherObject;
        if (who == 3) return false;
        if (who && OBJ_TYPE(other) == (who & CF_ONLY_SECOND ? KONG_1 : KONG_2)) return false;
        if (other == OtherKong) routine = 0xB3F069;         /* takes_other_kong() */
    }
    if (!ask_kong_action(routine == 0xB3EF84 ? EVENT_CALL_10 : EVENT_CALL_0F)) return false;
    EventArg2 = routine & 0xFFFF;
    EventArg3 = routine >> 16;
    call(0xBCFEC8);                             /* where the two boxes met: there comes the cloud */
    call(0xBCFEE0);
    call(0xB3A334);
    KongActionValue = EffectX;
    KongActionValue2 = EffectY;
    return true;
}
NATIVE(0xB3EEB9, looks_for_kongs, RTS, C) { cpu.c = looks_for_kongs(); }

/* ---- while they are inside ------------------------------------------------------------------------------------------------------------------------------ */
static bool kong_is_inside(void) { return OBJ_STATE(active_kong()) == STATE_BALLOON_LIFT; }

/* $B3ECE7: true = fire. With pauses the shot waits until the barrel is less than $1000 from a diagonal, and is set to it */
static bool fire_is_pressed(void)
{
    u16 self = this_object();
    if (!(FLAGS(self) & CB_FIRE)) {
        if (!(S_PRESSED(ActiveKongState) & 0x8000)) return false;
        FLAGS(self) |= CB_FIRE;
    }
    if (!PAUSE(self)) return true;
    u16 diagonal = W16(0x5E) = ((ANGLE(self) + 0x4000) & 0xC000) - 0x2000;
    if (!below(absolute(diagonal - ANGLE(self)), 0x1000)) return false;
    ANGLE(self) = diagonal;
    return true;
}
NATIVE(0xB3ECE7, fire_is_pressed, RTS, C | X)
{
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
    cpu.c = fire_is_pressed();
    cpu.x = CurObject;
}

/* $B3ED2C: the next way begins at the end that belongs to it (probably) */
static void set_way_back(void)
{
    u16 self = this_object();
    set_bits(self + 0x2A, CB_MOVES, swapped(KIND(self)));
}
NATIVE(0xB3ED2C, set_way_back, RTS, X) { set_way_back(); cpu.x = CurObject; }

/* $B3ED3B: true = the time is over; 3 less in each frame */
static bool time_is_over(void)
{
    u16 self = this_object(), left = TIME_IN(self) - 3;
    if (negative(left)) return false;           /* 0 = no limit */
    bool over = below(left, 0xF0);
    TIME_IN(self) = over ? 0 : left;
    return over;
}
NATIVE(0xB3ED3B, time_is_over, RTS, C) { cpu.c = time_is_over(); }

/* has it come into the next eighth, and is that one a diagonal? Then it stands still for a while */
static void pause_at_diagonal(u16 self, u16 before)
{
    u16 change = (ANGLE(self) ^ before) & 0xE000;
    if (change && (change & 0x6000) == 0x2000) WAIT(self) = PAUSE(self);
}

/* $B3EE6B: turns to an angle by the shorter number (not round the top); true = there */
static bool turn_to(u16 angle)
{
    u16 self = this_object(), before = ANGLE(self);
    W16(0x5E) = angle & 0xFF00;
    W16(0x60) = before;
    if (below(before, W16(0x5E))) {
        W16(0x5E)--;
        ANGLE(self) += TURNING(self);
        if (!below(ANGLE(self), W16(0x5E))) { ANGLE(self) = W16(0x5E); return true; }
    } else {
        W16(0x5E)++;
        ANGLE(self) -= TURNING(self);
        if (below(ANGLE(self), W16(0x5E))) { ANGLE(self) = W16(0x5E) - 1; return true; }
    }
    pause_at_diagonal(self, before);
    return false;
}
static bool turn_to_rest(void) { return turn_to(swapped(REST_AND_AIM(this_object()))); }
static bool turn_to_aim(void)  { return turn_to(REST_AND_AIM(this_object())); }
NATIVE(0xB3EE60, turn_to_rest, RTS, C) { cpu.c = turn_to_rest(); }
NATIVE(0xB3EE67, turn_to_aim, RTS, C) { cpu.c = turn_to_aim(); }

/* $B3ED6E */
static void turn_round(void)
{
    u16 self = this_object();
    if (!(KIND(self) & CF_TURNED)) {
        W16(0x60) = ANGLE(self);
        ANGLE(self) += TURNING(self);
        pause_at_diagonal(self, W16(0x60));
        return;
    }
    u16 kong = active_kong(), angle = ANGLE(self) + OBJ_28(kong);          /* the Kongs' code makes the speed from the pad */
    if (S_HELD(ActiveKongState) & 0x0300) { ANGLE(self) = angle; return; }
    /* let go: rolls on to the next eighth. The original reads the register $2000 where the number $2000 is meant: there is nothing, one gets the
     * last byte of the instruction twice, $2020 */
    Tmp32 = angle;
    if ((angle ^ ANGLE(self)) & mem16((u32)cpu.db << 16 | 0x2000)) {
        OBJ_28(kong) = 0;
        angle = (angle + 0x1000) & 0xE000;
    }
    ANGLE(self) = angle;
}
NATIVE(0xB3ED6E, turn_round, RTS, 0)
{
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
    turn_round();
}

/* $B3EE30: not out of the picture */
static void keep_in_picture(void)
{
    enum { WIDTH = 0xE0, HEIGHT = 0xE0, EDGE = 0x10 };
    u16 self = this_object(), over = CameraY + HEIGHT - OBJ_Y(self);
    if (negative(over)) OBJ_Y(self) += over;
    u16 x = OBJ_X(self) - EDGE - CameraX;
    if (negative(x)) OBJ_X(self) -= x;
    else if (!negative(x - WIDTH)) OBJ_X(self) -= x - WIDTH;
}
NATIVE(0xB3EE30, keep_in_picture, RTS, 0) { keep_in_picture(); }

/* $B3EE05: the Kong moves on the map with its speeds, but keeps them */
static void move_kong_inside(void)
{
    enum { HIGHEST = 0x0120 };
    u16 kong = this_object();
    u16 xspeed = OBJ_XSPEED(kong), xtarget = OBJ_XTARGET(kong), yspeed = OBJ_YSPEED(kong), ytarget = OBJ_YTARGET(kong);
    move_on_map();
    if (!below(HIGHEST, OBJ_Y(kong))) OBJ_Y(kong) = HIGHEST;
    keep_in_picture();
    OBJ_YTARGET(kong) = ytarget;
    OBJ_YSPEED(kong) = yspeed;
    OBJ_XTARGET(kong) = xtarget;
    OBJ_XSPEED(kong) = xspeed;
}
NATIVE(0xB3EE05, move_kong_inside, RTS, 0) { ASSUME(cpu.x == this_object()); move_kong_inside(); }

/* $B3EDD4: the barrel goes where the Kong inside goes */
static void steer(void)
{
    u16 self = this_object(), kong = active_kong();
    if (!(KIND(self) & CF_STEERED)) return;
    u16 constants = OBJ_CONSTANTS(self);
    PlayerState = ActiveKongState;
    CurObject = kong;
    move_kong_inside();
    CurObject = self;
    OBJ_CONSTANTS(self) = constants;
    OBJ_X(self) = OBJ_X(kong);
    OBJ_Y(self) = OBJ_Y(kong);
}
NATIVE(0xB3EDD4, steer, RTS, 0) { steer(); }

/* ---- out ------------------------------------------------------------------------------------------------------------------------------------------------------ */
/* $B3F1C9: speed ($5E, high byte) * sine / 4 */
static u16 part_of_speed(u16 sine)
{
    enum { WRMPYA = 0x4202, RDMPY = 0x4216 };
    bool minus = negative(sine);
    reg16(WRMPYA, (minus ? negate(sine) : sine) | W16(0x5E));
    u16 product = (u16)(regr8(RDMPY) | regr8(RDMPY + 1) << 8) >> 2;
    return minus ? negate(product) : product;
}
NATIVE(0xB3F1C9, part_of_speed, RTS, A | Y) { ASSUME(cpu.n == cpu.a >> 15); cpu.a = part_of_speed(cpu.a); }

/* $B3F15C: sets the angle to the nearest eighth (sixteenth with CF_BY_ITSELF) and gives the Kong its speed */
static void fire_speed(void)
{
    u16 self = this_object(), kong = active_kong(), before = W16(0x26) = ANGLE(self);
    W16(0x5E) = SHOT(self) << 8;
    u16 steps = KIND(self) & CF_BY_ITSELF ? 0xF000 : 0xE000;
    ANGLE(self) = (((u16)~steps >> 1) + ANGLE(self)) & steps;
    u16 angle = W16(0x60) = swapped(ANGLE(self));
    OBJ_XSPEED(kong) = OBJ_XTARGET(kong) = part_of_speed(minus_sine(angle));
    /* looks to where it flies; straight up or down ($7FFF): to the right */
    u16 side = before == 0 || before == 0x7FFF ? before : (u16)~before;
    set_bits(kong + 0x12, ATTR_FLIP_X, side >> 1);
    OBJ_YSPEED(kong) = OBJ_YTARGET(kong) = negate(part_of_speed(minus_cosine(W16(0x60))));
}
NATIVE(0xB3F15C, fire_speed, RTS, 0) { fire_speed(); }

/* $B3EC94: a cloud */
static void fire_cloud(void)
{
    if (!spawn(0x48)) return;
    u16 cloud = NewObject;
    if (OBJ_TYPE(this_object()) == 0x13C) {
        OBJ_YSPEED(cloud) = 0xFFC0;
        OBJ_Y(cloud) -= 0x1C;
        OBJ_X(cloud) -= 2;
    } else {
        OBJ_XSPEED(cloud) = asr3(OBJ_XSPEED(active_kong()));
        OBJ_YSPEED(cloud) = asr3(OBJ_YSPEED(ActiveKong));
    }
}
NATIVE(0xB3EC94, fire_cloud, RTS, 0) { fire_cloud(); }

/* $B3F207: the Kongs' states and pictures for the flight */
static void set_kong_picture(u16 number) { cpu.a = number; call(0xB9D0B8); }
static void send_kongs_off(void)
{
    u16 kong = CurObject = active_kong();
    PlayerState = ActiveKongState;
    OBJ_XTARGET(kong) = OBJ_46(kong) = OBJ_XSPEED(kong);
    Constants = OBJ_CONSTANTS(kong);
    call(0xB8CEB6);                             /* the numbers for falling */
    call(0xB8CE95);
    OBJ_STATE(kong) = STATE_BARREL_SHOT;
    if (CarriedThing == other_kong()) {         /* one on the other's shoulders */
        set_kong_picture(0x25);
        call(0xB880A2);
        OBJ_STATE(CurObject) = STATE_ON_SHOULDERS;
        set_kong_picture(0x20);
        call(0xB8B7F0);
    } else {
        if ((GameFlags & 0x4000) && !(AnimalType && !Animal)) {
            call(0xB880A2);
            OBJ_STATE(CurObject) = STATE_FOLLOW;
            cpu.a = 1;                          /* the way that it follows begins here */
            cpu.x = 0x1C;
            cpu.y = 0;
            call(0xB8D8D1);
            set_kong_picture(0x1C);
        }
        be_active_kong();
        if (AnimalType) {
            cpu.a = 0x90;
            call(0xB9D08C);
            if (Animal) {
                CurObject = Animal;
                cpu.a = 0x4F;
                call(0xB9D04B);
            }
        } else set_kong_picture(0x19);
    }
    call(0xBCFA78);                             /* no box that hits */
}
#define KONGS_ARE_KNOWN \
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE); \
    ASSUME(OtherKongState == KONG1_STATE || OtherKongState == KONG2_STATE); \
    ASSUME(Animal == 0 || is_object(Animal))
NATIVE(0xB3F207, send_kongs_off, RTS, 0) { KONGS_ARE_KNOWN; send_kongs_off(); }

/* $B3F1F3 */
static void let_kongs_go(void)
{
    u16 self = CurObject, constants = OBJ_CONSTANTS(self);
    send_kongs_off();
    OBJ_CONSTANTS(self) = constants;            /* $B8D8D1 and others use it (probably) */
    CurObject = self;
}
NATIVE(0xB3F1F3, let_kongs_go, RTS, X) { KONGS_ARE_KNOWN; ASSUME(is_object(CurObject)); let_kongs_go(); cpu.x = CurObject; }
NATIVE(0xB3F1EF, let_kongs_go_far, RTL, X) { KONGS_ARE_KNOWN; ASSUME(is_object(CurObject)); let_kongs_go(); cpu.x = CurObject; }

/* $B3EAB6: what may touch them in flight: nothing on the way to another stage */
static void set_kong_collides(u16 self, u16 kong)
{
    OBJ_COLLIDES(kong) = KIND(self) & CF_STAGE ? 0x90 : KongCollides & ~0x80;
}
NATIVE(0xB3EAB6, set_kong_collides, RTS, Y) { ASSUME(is_object(cpu.x) && cpu.y == active_kong()); set_kong_collides(cpu.x, cpu.y); }    /* Y: left alone; the caller at $B3EA4E goes on with it */

/* the Kongs become an animal: which one is in TURNS_INTO */
static void becomes_animal(u16 self)
{
    enum { PALETTES = 0xB3ED52 };
    CarriedThing = 0;
    ASSUME(TURNS_INTO(self) < 5);
    AnimalType = 0x190 + TURNS_INTO(self) * 4;
    Animal = 0;                                 /* no one rides it */
    cpu.db = 0xB3;
    set_palette_number(active_kong(), rom16(PALETTES + TURNS_INTO(self) * 2));
    if (GameFlags & 0x4000) call(0xB39118);     /* the icon of the animal for the second Kong */
    call(0xB5E43E);
}

/* $B3E9E4 */
static void fires(void)
{
    u16 self = this_object(), kong = active_kong();
    OBJ_STATE(self)++;
    WAIT(self) = 0x14;
    FLAGS(self) &= ~CB_FULL;
    if (KIND(self) & CF_ANIMAL) becomes_animal(self);
    OBJ_48(kong) = 0;                           /* $42-$4E: what the state BARREL_SHOT wants */
    if (KIND(self) & CF_STAGE) {
        OBJ_48(kong) = 1;
        OBJ_4C(kong) = TURNS_INTO(self) & 0xFF;
        OBJ_4A(kong) = TURNS_INTO(self) >> 8;
        freeze(3, 0x0280);
    }
    OBJ_42(kong) = OBJ_XSPEED(self);            /* frames without gravity, without steering */
    OBJ_44(kong) = OBJ_YSPEED(self);
    OBJ_4E(kong) = KIND(self) >> 14 & 1;
    set_kong_collides(self, kong);
    play_sound(0x051A);
    OBJ_VISIBLE(kong) = 0;
    fire_speed();
    fire_cloud();
    show_angle();
    let_kongs_go();
    mark_done(MARK(self));
    if (KIND(self) & CF_ANIMAL) call(0xB39760);                 /* it breaks */
    else if (OBJ_ATTR(self) & ATTR_PRIORITY) return;
    remove_object();
}

/* ---- the states --------------------------------------------------------------------------------------------------------------------------------------------------- */
/* its sign: an object of type $120 */
static void make_sign(u16 self)
{
    enum { SIGN_COMMON = 0x44, SIGN_STAGE = 0x46, SIGN_FIRST = 0x128, SIGN_SECOND = 0x12A, SIGNS_ANIMAL = 0xFF11BE };
    enum { PICTURES = 0x3168, PICTURES_ANIMAL = 0x1A98 };
    u16 kind = KIND(self), script;
    SIGN(self) = 0;
    if ((kind & CF_HIDDEN) || !(kind & (CF_ANIMAL | CF_STAGE | CF_TURNED | CF_STEERED | CF_WHO))) return;
    if (kind & CF_STAGE) script = SIGN_STAGE;
    else if (kind & CF_ANIMAL) { ASSUME(TURNS_INTO(self) < 5); script = rom16(SIGNS_ANIMAL + TURNS_INTO(self) * 2); }
    else if (kind & CF_WHO) script = kind & CF_ONLY_SECOND ? SIGN_SECOND : SIGN_FIRST;
    else script = SIGN_COMMON;
    if (!spawn(script)) return;
    u16 sign = SIGN(self) = NewObject;
    OBJ_42(sign) = self;
    OBJ_46(sign) = kind;
    if (kind & CF_STEERED) { OBJ_LAYER(self) += 2; OBJ_LAYER(sign) += 2; }
    u16 picture = Tmp32 = 0;
    if (kind & CF_ANIMAL) picture = PICTURES_ANIMAL + TURNS_INTO(self) * 4;
    else {
        Tmp32 = kind & CF_STEERED ? 0 : kind & CF_TURNED ? 1 : kind & CF_STAGE ? 2 : (kind & CF_WHO) + 2;
        picture = PICTURES + Tmp32 * 4;
    }
    OBJ_FRAME(sign) = OBJ_48(sign) = picture;
    OBJ_4A(sign) = 0;
}

/* $B3E78F, state 0 */
static void cannon_starts(u16 self)
{
    HOME_X(self) = OBJ_X(self);
    HOME_Y(self) = OBJ_Y(self);
    if (KIND(self) & CF_ACROSS)  HOME_X(self) -= Tmp32 = KIND(self) & CF_X_MIRRORED ? negate(WAY(self)) : WAY(self);
    if (KIND(self) & CF_UP_DOWN) HOME_Y(self) -= Tmp32 = KIND(self) & CF_Y_MIRRORED ? negate(WAY(self)) : WAY(self);
    ANGLE(self) = REST_AND_AIM(self) << 8;
    WAY_FRACTION(self) = 0;
    if (!(KIND(self) & (CF_TURNED | CF_STEERED))) SHOT(self) &= 0xFF;        /* only these have a time */
    set_time();
    OBJ_STATE(self)++;
    FLAGS(self) = swapped((KIND(self) & CF_BACKWARDS) << 1);                 /* CB_MOVES */
    if (OBJ_TYPE(self) != 0x13C) FLAGS(self) |= CB_READY;
    if (KIND(self) & CF_HIDDEN) OBJ_VISIBLE(self) = HIDDEN;
    show_angle();
    make_sign(self);
}

static void goes_to(u16 self, u16 state) { OBJ_STATE(self) = state; }

/* $B3EBAA: the Kong inside has gone in another way */
static void lost_kong(u16 self)
{
    if (KIND(self) & (CF_TURNED | CF_STEERED)) goes_to(self, LEFT_EMPTY);
    else { TIME_IN(self) |= 0xFF; goes_to(self, SHOT_DONE); }
    WAIT(self) = 0x20;
    FLAGS(self) &= ~CB_FULL;
}

/* $B3EB6F */
static void now_shoot(u16 self)
{
    show_angle();
    hold_kong();
    goes_to(self, BEFORE_SHOT);
    WAIT(self) = 1;
}

static bool waited(u16 self) { return negative(--WAIT(self)); }

/* $B3E768 */
static void cannon(void)
{
    u16 self = this_object();
    if (OBJ_STATE(self) == STARTS_LATER) {
        if (ONLY_AFTER(self) != Entrance) { remove_object(); return; }
        OBJ_STATE(self) = 0;
    }
    switch (OBJ_STATE(self)) {
    case 0: cannon_starts(self); return;
    case WAITS:
        if (OBJ_MESSAGE(self)) {
            bool opened = OBJ_MESSAGE(self) == 8;
            OBJ_MESSAGE(self) = 0;
            if (opened) {
                FLAGS(self) |= CB_READY;
                play_sound(0x054A);
                OBJ_LAYER(self) = 0xEC;
            }
        }
        goes_its_way();
        if (!looks_for_kongs() && OBJ_STATE(other_kong()) != STATE_HELD_BY) leave_if_away();
        return;
    case TAKEN:
        hold_camera();
        goes_its_way();
        show_angle();
        if (!kong_is_inside()) { lost_kong(self); return; }
        hold_kong();
        if (!waited(self)) return;
        if (KIND(self) & CF_ANIMAL) {
            TURNING(self) = 0x40;               /* frames here */
            goes_to(self, SHAKES);
            camera_to_aim(0);
        } else if (KIND(self) & (CF_AT_ONCE | CF_BY_ITSELF)) OBJ_STATE(self)++;
        else if (swapped(REST_AND_AIM(self)) == REST_AND_AIM(self)) { set_way_back(); goes_to(self, TURNS_ROUND); }
        else goes_to(self, SWINGS);
        return;
    case TURNS_TO_AIM:
        hold_camera();
        if (!(fire_is_pressed() && PAUSE(self))) {
            if (!kong_is_inside()) { lost_kong(self); return; }
            goes_its_way();
            if (!turn_to_aim()) { show_angle(); hold_kong(); return; }
        }
        show_angle();
        hold_kong();
        set_way_back();
        if (KIND(self) & CF_BY_ITSELF) { WAIT(self) = 0x12; OBJ_STATE(self)++; }
        else goes_to(self, STEERED);
        return;
    case BEFORE_SHOT:
        hold_camera();
        goes_its_way();
        if (!kong_is_inside()) { lost_kong(self); return; }
        hold_kong();
        if (waited(self)) fires();
        return;
    case SHOT_DONE:
        goes_its_way();
        if (!waited(self)) { leave_if_away(); return; }
        if (KIND(self) & CF_STEERED) { leave_now(); return; }       /* comes back at its old place */
        OBJ_STATE(self)++;
        set_time();
        WAIT(self) = 3;
        return;
    case TURNS_BACK: {
        goes_its_way();
        u16 turning = TURNING(self);
        TURNING(self) = 0x0C00;
        bool back = turn_to_rest();
        TURNING(self) = turning;
        show_angle();
        if (!back) return;
        goes_to(self, WAITS);
        set_bits(self + 0x2A, CB_MOVES, swapped(KIND(self)) << 1);
        return;
    }
    case ONLY_CAMERA: hold_camera(); return;
    case TURNS_ROUND:
        hold_camera();
        if (fire_is_pressed() || time_is_over()) {
            ANGLE(self) = (ANGLE(self) + 0x1000) & 0xE000;
            now_shoot(self);
            return;
        }
        if (!kong_is_inside()) { lost_kong(self); return; }
        goes_its_way();
        if (waited(self)) { WAIT(self)++; turn_round(); }
        show_angle();
        hold_kong();
        return;
    case STEERED:
        hold_camera();
        if (fire_is_pressed() || time_is_over()) { now_shoot(self); return; }
        if (!kong_is_inside()) { lost_kong(self); return; }
        goes_its_way();
        show_angle();
        steer();
        hold_kong();
        return;
    case SWINGS: {                              /* between its two angles */
        hold_camera();
        if (fire_is_pressed()) { now_shoot(self); return; }
        goes_its_way();
        bool there = false;
        if (waited(self)) { WAIT(self)++; there = turn_to_aim(); }
        show_angle();
        hold_kong();
        if (!there) return;
        set_way_back();
        REST_AND_AIM(self) = swapped(REST_AND_AIM(self));
        OBJ_STATE(self)++;
        WAIT(self) = PAUSE(self) ? PAUSE(self) : 4;
        return;
    }
    case SWING_PAUSE:
        hold_camera();
        if (fire_is_pressed()) { now_shoot(self); return; }
        goes_its_way();
        show_angle();
        hold_kong();
        if (waited(self)) goes_to(self, SWINGS);
        return;
    case SHAKES:                                /* the Kongs are being changed */
        hold_camera();
        if ((FrameCount & 1) || !negative(--TURNING(self))) { shake(TURNING(self)); hold_kong(); return; }
        SHOT(self) = 0;
        play_sound(0x0555);
        fires();
        return;
    case LEFT_EMPTY: if (waited(self)) goes_to(self, WAITS); return;
    NOT_A_STATE;
    }
}
#define CANNON_IS_KNOWN \
    ASSUME(OBJ_STATE(this_object()) <= STARTS_LATER && CurObject >= THINGS_FIRST); \
    KONGS_ARE_KNOWN
NATIVE(0xB3E768, cannon, OBJ, 0) { CANNON_IS_KNOWN; cannon(); }

/* $B3E65C: type $13C: a metal cannon. It needs a cannon ball first (type $1B0: message 8, probably); then it blinks */
static void blinking_cannon(void)
{
    u16 self = this_object();
    if ((FLAGS(self) & CB_READY) && !(FrameCount & 0x0F)) set_palette_number(self, FrameCount & 0x10 ? 0x15 : 0x0A);
    cannon();
}
NATIVE(0xB3E65C, blinking_cannon, OBJ, 0) { CANNON_IS_KNOWN; blinking_cannon(); }

/* ---- type $120: the sign ---------------------------------------------------------------------------------------------------------------------------------------------- */
#define SIGN_OF(o)      OBJ_42(o)               /* the barrel */
#define SIGN_BLINKS(o)  OBJ_44(o)               /* bit 0: shows the number, not the sign */
#define SIGN_PICTURE(o) OBJ_48(o)
#define SIGN_NUMBER(o)  OBJ_4A(o)               /* picture of the time left */
#define SIGN_WAIT(o)    OBJ_4C(o)
#define SIGN_TIMES(o)   OBJ_4E(o)               /* frames for the two, a byte each */

/* $B3E6EF: true = the barrel has gone. While the Kong is inside, the sign is where the Kong is: the barrel comes there only later in the frame */
static bool sign_goes_along(void)
{
    u16 self = this_object(), barrel = other_object(SIGN_OF(self));
    if (OBJ_TYPE(barrel) != 0x140 || SIGN(barrel) != self) return true;
    FLAGS(self) = FLAGS(barrel);
    u16 with = (FLAGS(self) & CB_FULL) && kong_is_inside() ? ActiveKong : barrel;
    OBJ_X(self) = OBJ_X(with);
    OBJ_Y(self) = OBJ_Y(with);
    return false;
}
NATIVE(0xB3E6EF, sign_goes_along, RTS, C) { cpu.c = sign_goes_along(); }

/* $B3E74B */
static void sign_number(void)
{
    u16 self = this_object(), n = TIME_IN(other_object(SIGN_OF(self))) >> 8 & 7;
    SIGN_NUMBER(self) = n ? 0x10D0 + (n - 1) * 4 : 0;
}
NATIVE(0xB3E74B, sign_number, RTS, 0) { sign_number(); }

/* $B3E6C4 */
static void sign_blinks(void)
{
    u16 self = this_object();
    if (FLAGS(self) & CB_FULL) return;
    if (SIGN_WAIT(self)) { SIGN_WAIT(self)--; return; }
    SIGN_BLINKS(self) ^= 1;
    u16 frames = SIGN_BLINKS(self) & 1 ? SIGN_TIMES(self) >> 8 : SIGN_TIMES(self) & 0xFF;
    if (frames) SIGN_WAIT(self) = frames;
}
NATIVE(0xB3E6C4, sign_blinks, RTS, 0) { sign_blinks(); }

/* $B3E72C */
static void sign_shows(void)
{
    u16 self = this_object();
    bool number = TIME_IN(other_object(SIGN_OF(self))) && ((SIGN_BLINKS(self) & 1) || (FLAGS(self) & CB_FULL));
    OBJ_FRAME(self) = number ? SIGN_NUMBER(self) : SIGN_PICTURE(self);
}
NATIVE(0xB3E72C, sign_shows, RTS, 0) { sign_shows(); }

/* $B3E682 */
static void cannon_sign(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 2);
    cpu.db = 0xB3;
    if (sign_goes_along()) { remove_object(); return; }
    sign_number();
    if (OBJ_STATE(self) == 0) {
        OBJ_STATE(self)++;
        SIGN_BLINKS(self) = 0;
        SIGN_WAIT(self) = SIGN_TIMES(self) & 0xFF;
    } else sign_blinks();
    sign_shows();
}
NATIVE(0xB3E682, cannon_sign, OBJ, 0) { cannon_sign(); }
