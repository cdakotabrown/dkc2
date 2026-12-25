/* What $B3D91D jumps to, first part: currents of air, the clock of a bonus room, exits, the barrel at a level's half, the seal. docs/things.md */
#include "things.h"

#define FrameCount     W16(0x002A)
#define LiftPush       W16(0x0AF2)              /* the camera goes along upwards (probably) */
#define MistSpeed      W16(0x19BE)              /* how fast the mist drifts up or sideways: shows the current */
#define HumsWind       W8(0x19AC)               /* counted, see update_loop_sounds() */
#define ColorEffect    W16(0x091B)              /* of the Kongs: bits 0-1 what is on, 8-9 its colours, 10-11 the ones it blinks with, 12-15 how often still */
#define ColorWanted    W16(0x0919)
#define Bananas        W16(0x08BC)

static u16 kong_flags(void) { return rom16(0xB896B7 + OBJ_STATE(active_kong()) * 4); }
#define KONGS_STATE_IS_KNOWN ASSUME(OBJ_STATE(active_kong()) < STATE_COUNT)

/* ---- type $304: a seal: when a Kong jumps on it, it blows, and its animation makes the water cold or ice ------------------------------------- */
/* $B3D939. States 0 and 1; the first may lie under water: there it moves slower and lets itself be touched from below */
static void seal(void)
{
    enum { SEAL_BLOWS = 0x01B8 };
    #define SEAL_THROWS(o) OBJ_42(o)            /* bit 14: to the left */
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 2);
    if (OBJ_STATE(self) == 0 && (u16)(OBJ_Y(self) - 0x10) >= WaterY) {
        OBJ_ANIM_SPEED(self) = 0xC0;
        if (OBJ_ANIMATION(self) != SEAL_BLOWS) {
            load_hit_box();
            if (is_touched()) {
                OBJ_YSPEED(OtherObject) = 0xFE00;
                start_animation(SEAL_BLOWS);
                return;
            }
        }
    } else {
        OBJ_ANIM_SPEED(self) = 0x0100;
        if (OBJ_ANIMATION(self) != SEAL_BLOWS) {
            load_hit_box();
            OBJ_46(self) = OBJ_ATTR(self);
            bool hit = kong_contact(0x0CDC);
            Tmp32 = cpu.a;
            if (hit) {
                OBJ_ATTR(self) = OBJ_46(self);  /* it does not turn */
                if (KongAction == EVENT_STOMP) KongActionValue = SEAL_THROWS(self) & 0x4000 ? 0xFD00 : 0x0300;
                start_animation(SEAL_BLOWS);
                return;
            }
        }
    }
    run_animation();
    leave_if_away();
}
NATIVE(0xB3D939, seal, OBJ, 0) { seal(); }

/* ---- currents of air ------------------------------------------------------------------------------------------------------------------------------- */
/* $B3DBFA: its speed goes to the one wanted by at most `step` */
void approach_xtarget(u16 step)
{
    u16 self = this_object(), way = OBJ_XTARGET(self) - OBJ_XSPEED(self);
    Tmp32 = step;
    if (negative(way)) { way = negate(way); way = negate(below(way, step) ? way : step); }
    else if (!below(way, step)) way = step;
    OBJ_XSPEED(self) += way;
}
NATIVE(0xB3DBFA, approach_xtarget, RTS, 0) { approach_xtarget(cpu.a); }

/* type $0C4: upwards. The list, bank of the constants, 6 bytes each: down to which y, where across, whether it blows */
#define RISER_AT(o)    OBJ_42(o)                /* offset in the list */
#define RISER_WHERE(o) OBJ_44(o)                /* $8000 | x: only on one side of x; bit 14 = left of it */
#define RISER_ON(o)    OBJ_46(o)
#define RISER_GOES_ON(o) OBJ_48(o)              /* frames it still blows when the Kong has left it */
#define RISER_LAST(o)  OBJ_4A(o)
#define RISER_LIST_ON(o) OBJ_4C(o)
#define CurrentObject  W16(0x19C4)

/* a word of the list at Constants */
static u16 listed(u16 at)
{
    /* all lists are in ROM and end far in front of the bank's end; the entry in front of a list stops the search. An invented address can be the stack */
    ASSUME(Constants >= 0x8000 && (at >= 0xFFFA || Constants + at < 0xFFFF));
    return constant(at);
}

/* $B3DA88: the entry the Kong is in; Z = still the same */
static u16 riser_entry(void)
{
    u16 self = this_object(), y = OBJ_Y(active_kong());
    Tmp32 = y;
    Constants = OBJ_CONSTANTS(self);
    u16 at = RISER_AT(self);
    if (below(listed(at), y)) { do at += 6; while (below(listed(at), y)); }
    else { do at -= 6; while (!below(listed(at), y)); at += 6; }
    return at;
}
NATIVE(0xB3DA88, riser_entry, RTS, A | X | Y | Z) { u16 at = riser_entry(); cpu.a = cpu.y = at; cpu.x = CurObject; cpu.z = at == RISER_AT(CurObject); }

/* $B3DAC1 */
static void riser_takes(u16 self, u16 at)
{
    RISER_AT(self) = at;
    RISER_WHERE(self) = listed(at + 2);
    RISER_ON(self) = RISER_LIST_ON(self) = listed(at + 4);
    if (RISER_ON(self)) RISER_LAST(self) = RISER_ON(self);
}
NATIVE(0xB3DAC1, riser_takes, RTS, X) { ASSUME(cpu.x == this_object() && cpu.y == cpu.a); riser_takes(cpu.x, cpu.a); }

/* $B3DA6C */
static void riser_shows(void)
{
    u16 self = this_object();
    OBJ_XTARGET(self) = RISER_ON(self) ? 0x0500 : 0xFF80;
    approach_xtarget(0x30);
    MistSpeed = OBJ_XSPEED(self);
}
NATIVE(0xB3DA6C, riser_shows, RTS, 0) { riser_shows(); }

/* the Kong is lifted */
static void riser_lifts(void)
{
    enum { UPWARDS = 0x1000 };
    HumsWind++;
    if (kong_flags() & SF_BUSY) LiftPush = UPWARDS; else ask_kong_action(EVENT_UPDRAFT);
}

/* $B3D9CD */
static void rising_air(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 2);
    if (OBJ_STATE(self) == 0) {
        CurrentObject = self;
        RISER_AT(self) = 0;
        OBJ_STATE(self)++;
        OBJ_XSPEED(self) = 0;
        riser_takes(self, riser_entry());
        return;
    }
    RISER_LAST(self) &= ~1;
    u16 at = riser_entry(), kong = active_kong();
    if (at != RISER_AT(self)) riser_takes(self, at);
    if (negative(RISER_WHERE(self))) {
        u16 dx = (RISER_WHERE(self) & 0x0FFF) - OBJ_X(kong);
        Tmp32 = dx;
        if (negative(RISER_WHERE(self) << 1 ^ dx)) RISER_ON(self) = RISER_LAST(self) = RISER_LIST_ON(self);
        else RISER_ON(self) = 0;
    }
    if (RISER_ON(self)) { RISER_GOES_ON(self) = 8; riser_lifts(); }
    else {
        if (OBJ_CONTACT(kong) & (TOUCH_OBJECT | TOUCH_GROUND)) LiftPush = 0;
        if (negative(--RISER_GOES_ON(self))) { RISER_GOES_ON(self)++; RISER_LAST(self) = 0; }
        else riser_lifts();
    }
    riser_shows();
}
NATIVE(0xB3D9CD, rising_air, OBJ, 0) { KONGS_STATE_IS_KNOWN; rising_air(); }

/* type $0C0: to the side. The list, 4 bytes each: from which x, address of a program: how (WIND_...), frames; 2 behind them = from the start again */
#define WIND_AT(o)       OBJ_42(o)
#define WIND_PROGRAM(o)  OBJ_44(o)
#define WIND_NEXT(o)     OBJ_46(o)
#define WIND_WAIT(o)     OBJ_48(o)
#define WIND_NOW(o)      OBJ_4A(o)
#define Wind             W16(0x19C0)            /* 0 none, + to the right, - to the left (c/scene_effects.c) */
enum { WIND_BLOWS = 0x0001, WIND_LEFT = 0x4000 };

/* $B3DB15 */
static u16 wind_entry(void)
{
    u16 self = this_object(), x = OBJ_X(active_kong());
    Tmp32 = x;
    Constants = OBJ_CONSTANTS(self);
    u16 at = WIND_AT(self);
    if (below(listed(at), x)) { do at += 4; while (below(listed(at), x)); at -= 4; }
    else do at -= 4; while (!below(listed(at), x));
    return at;
}
NATIVE(0xB3DB15, wind_entry, RTS, A | X | Y | Z) { u16 at = wind_entry(); cpu.a = cpu.y = at; cpu.x = CurObject; cpu.z = at == WIND_AT(CurObject); }

/* $B3DB48 */
static void wind_takes(u16 self, u16 at)
{
    WIND_AT(self) = at;
    WIND_PROGRAM(self) = Constants = listed(at + 2);
    WIND_NEXT(self) = WIND_WAIT(self) = 0;
}
NATIVE(0xB3DB48, wind_takes, RTS, 0) { ASSUME(cpu.x == this_object() && cpu.y == cpu.a); wind_takes(cpu.x, cpu.a); }

/* $B3DB57 */
static void wind_program(void)
{
    u16 self = this_object();
    if (!negative(--WIND_WAIT(self))) return;
    Constants = WIND_PROGRAM(self);
    u16 at = WIND_NEXT(self);
    WIND_NOW(self) = listed(at);
    WIND_WAIT(self) = listed(at + 2);
    WIND_NEXT(self) = listed(at + 4) == 2 ? 0 : at + 4;
}
NATIVE(0xB3DB57, wind_program, RTS, 0) { wind_program(); }

/* $B3DBA9 */
static void wind_blows(void)
{
    u16 self = this_object();
    if (WIND_NOW(self) & WIND_BLOWS) {
        bool left = WIND_NOW(self) & WIND_LEFT;
        OBJ_XTARGET(self) = left ? 0x0900 : 0xF700;         /* how fast the picture of the mist is pushed along: the other way */
        Wind = left ? 0xFFFF : 1;
        HumsWind++;
    } else {
        OBJ_XTARGET(self) = 0;
        if (!OBJ_XSPEED(self)) Wind = 0;
    }
}
NATIVE(0xB3DBA9, wind_blows, RTS, 0) { wind_blows(); }

/* $B3DAD6 */
static void side_wind(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 2);
    if (OBJ_STATE(self) == 0) {
        WIND_AT(self) = 0;
        OBJ_STATE(self)++;
        OBJ_XSPEED(self) = 0;
        wind_takes(self, wind_entry());
        wind_program();
        return;
    }
    u16 at = wind_entry();
    if (at != WIND_AT(self)) wind_takes(self, at);
    wind_program();
    wind_blows();
    approach_xtarget(0x80);
    MistSpeed = OBJ_XSPEED(self);
}
NATIVE(0xB3DAD6, side_wind, OBJ, 0) { side_wind(); }

/* $B3E3B3: draws the active Kong to the object being run (sideways), and presses them down. Called by area bank6b, too */
static void draw_kong(u16 strength)
{
    enum { CANNOT_BE_HURT = 0x80 };
    u16 self = CurObject, kong = active_kong();
    Tmp32 = strength;
    if (!OBJ_COLLIDES(kong) || (OBJ_COLLIDES(kong) & CANNOT_BE_HURT)) return;
    if (strength) OBJ_YSPEED(kong) += 0x34;
    if (below(OBJ_X(self), OBJ_X(kong))) strength = Tmp32 = negate(strength);
    OBJ_XPUSH(kong) = strength;
}
NATIVE(0xB3E3B3, draw_kong, RTS, 0) { ASSUME(is_object(CurObject)); draw_kong(cpu.a); }
NATIVE(0xB3E3AF, draw_kong_far, RTL, 0) { ASSUME(is_object(CurObject)); draw_kong(cpu.a); }

/* ---- the Kongs change colour ------------------------------------------------------------------------------------------------------------------------------ */
/* $B3E489: every 4th frame the other of its two colours, 15 times */
static void color_blinks(void)
{
    if (!(ColorEffect & 0xF000) || (FrameCount & 3)) return;
    ColorEffect -= 0x1000;                      /* the original asks for a borrow here and would clear it all; it cannot come */
    ColorEffect ^= ColorEffect >> 2 & 0x0300;
    refresh_kong_colors();
}
NATIVE(0xB3E489, color_blinks, RTS, 0) { color_blinks(); }

/* $B3E4C1 */
static void start_blinking(void)
{
    ColorEffect = (ColorEffect & 0x03FF) | (ColorEffect << 2 & 0x0C00) | 0xF000;
}
NATIVE(0xB3E4C1, start_blinking, RTS, 0) { start_blinking(); }

/* $B3E3E7: takes over what others have asked for in ColorWanted: bit 0 and bit 1, two ways in which a Kong is stunned */
static void change_kong_colors(void)
{
    color_blinks();
    u16 changed = ColorWanted ^ ColorEffect;
    if (!(changed & 3)) return;
    bool first = changed & 1;
    u16 bit = first ? 1 : 2, world = first ? 0x10 : 0x20;
    ColorEffect ^= bit;
    if (!(ColorEffect & bit)) { WorldFlags &= ~world; start_blinking(); return; }
    WorldFlags |= world;
    if (!first) W16(0x0927) = 0;
    ColorEffect = (ColorEffect & 0xFCFF) | (first ? 0x0300 : 0x0200);
    refresh_kong_colors();
    if (ask_kong_action(EVENT_STUN_THROWN)) KongActionValue = OBJ_ATTR(active_kong()) & ATTR_FLIP_X;
}
NATIVE(0xB3E3E7, change_kong_colors, RTS, 0) { change_kong_colors(); }
NATIVE(0xB3E3E3, change_kong_colors_far, RTL, 0) { change_kong_colors(); }

/* ---- type $138: the clock of a bonus room, and what has to be done there ------------------------------------------------------------------------------------- */
#define TASK(o)        OBJ_42(o)                /* bits 0-1: TASK_... */
#define LOST_TIME(o)   OBJ_42(o)                /* state LOST_WAITS: frames */
#define TASK_COUNT(o)  OBJ_44(o)
#define SECONDS(o)     OBJ_46(o)
#define PART_SECOND(o) OBJ_48(o)                /* high byte: frames left of this second; low byte: frames of a second */
#define SECOND_DIGIT(o) OBJ_4A(o)               /* object */
#define CLOCK_WAIT(o)  OBJ_4C(o)
#define ClockShown     W16(0x097F)              /* the clock, 0 = not in this frame: it blinks */
#define BonusFlags     W16(0x0923)              /* bit 0: the task is done, the coin comes */
#define BananasLeft    W16(0x096B)              /* shown by the counter of bananas; here those still to be found */
#define KeptBananas    W16(0x19D8)              /* bit 15 = to be put back */
#define CounterTime    W16(0x096F)              /* frames the counter of bananas is shown */
#define BananasToAdd   W16(0x096D)
enum { TASK_FIND = 0, TASK_BEAT = 1, TASK_COLLECT = 2 };

/* $B3DE0A, $B3DE26 */
static void blink_clock(void) { ClockShown ^= CurObject; }
static void show_clock(void)  { ClockShown = CurObject; }
NATIVE(0xB3DE0A, blink_clock, RTS, X) { blink_clock(); }
NATIVE(0xB3DE26, show_clock, RTS, 0) { show_clock(); }

/* $B3DDA8 */
static void clock_digits(void)
{
    enum { DIGITS = 0xB3DE2C /* two bytes for each second */, FIRST_PICTURE = 0x2D40 };
    u16 self = this_object(), left = SECONDS(self);
    if (negative(left)) { show_clock(); left = 0; }
    else if (left == 0) blink_clock();
    else if (left < 6)    { if (!(FrameCount & 3)) blink_clock(); }
    else if (left < 0x0B) { if (!(FrameCount & 7)) blink_clock(); }
    u16 digits = rom16(DIGITS + left * 2);
    Tmp32 = digits;
    OBJ_FRAME(self) = (digits & 0xFF) * 4 + FIRST_PICTURE;
    OBJ_FRAME(SECOND_DIGIT(self)) = (digits >> 8) * 4 + FIRST_PICTURE;
}
NATIVE(0xB3DDA8, clock_digits, RTS, X)
{
    ASSUME(is_object(SECOND_DIGIT(this_object())) && (s16)SECONDS(CurObject) < 100);
    clock_digits();
    cpu.x = CurObject;
}

/* $B3DD6D: one frame less; ticks in the last 11 seconds */
static void clock_runs(void)
{
    enum { SOUND_TICK = 0x061C, SOUND_TOCK = 0x043E };
    u16 self = this_object();
    PART_SECOND(self) -= 0x0100;
    if (!negative(PART_SECOND(self))) return;
    PART_SECOND(self) = (PART_SECOND(self) & 0xFF) * 0x0101;
    u16 left = SECONDS(self);
    if (negative(left) || negative(--SECONDS(self))) return;
    play_sound(SOUND_TICK);
    if (left < 0x0B) play_sound(SOUND_TOCK);
}
NATIVE(0xB3DD6D, clock_runs, RTS, 0) { clock_runs(); }

/* $B3DEF4: the coin is taken: it sets the flag that also stops the changing of places */
static bool room_is_won(void) { return GameFlags2 & 2; }
NATIVE(0xB3DEF4, room_is_won, RTS, C | X) { cpu.c = room_is_won(); }

/* $B3DF00 */
static void look_at_task(void)
{
    if (BonusFlags & 1) return;
    u16 task = TASK(this_object()) & 3;
    if (task != TASK_FIND) {
        if (task == TASK_BEAT ? BeatenCount : BananasLeft) return;
        play_sound(0x0621);
        play_sound(0x0522);
        play_sound(0x0735);
    }
    BonusFlags |= 1;
}
NATIVE(0xB3DF00, look_at_task, RTS, 0) { ASSUME(cpu.x == this_object()); look_at_task(); }

/* $B3DF3C: a hidden object is shown again (other bits of the word: leave it) */
static void show_object(void)
{
    u16 self = CurObject;
    if (OBJ_VISIBLE(self) == HIDDEN) OBJ_VISIBLE(self) = 0;
}
NATIVE(0xB3DF3C, show_object, RTL, X) { ASSUME(is_object(CurObject)); show_object(); cpu.x = CurObject; }

/* $B3DC21 */
static void bonus_clock(void)
{
    enum { MAKES_DIGIT = 0, RUNS = 1, PREPARES = 6, WAITS = 7, OVER = 8, WON_ENDS = 9, LOST_WAITS = 10 };
    u16 self = this_object();
    switch (OBJ_STATE(self)) {
    case MAKES_DIGIT: {
        if (!spawn(0xCC)) return;
        u16 digit = NewObject;
        SECOND_DIGIT(self) = digit;
        OBJ_VISIBLE(digit) = HIDDEN;            /* both are drawn by the counters' code ($BEC702) */
        OBJ_X(digit) = OBJ_X(self) + 0x0100;
        OBJ_Y(digit) = OBJ_Y(self);
        OBJ_STATE(self)++;
        ClockShown = self;
        OBJ_VISIBLE(self) = HIDDEN;
        clock_digits();
        return;
    }
    case RUNS:
        if ((TASK(self) & 3) == TASK_COLLECT) CounterTime = 0x77;
        clock_runs();
        clock_digits();
        if (!room_is_won()) {
            look_at_task();
            if (!negative(SECONDS(self))) return;
        }
        freeze(0x1F, 4);
        OBJ_STATE(self) = OVER;
        return;
    case 2: case 3: case 4: case 5: case 11: return;
    case PREPARES:
        GameFlags2 &= ~2;
        CLOCK_WAIT(self) = 0x30;
        OBJ_STATE(self)++;
        if ((TASK(self) & 3) != TASK_COLLECT) return;
        KeptBananas = Bananas | 0x8000;         /* comes back when the room is left ($BBC007) */
        Bananas = BananasLeft = BananasToAdd = TASK_COUNT(self);
        return;
    case WAITS:
        if (!negative(--CLOCK_WAIT(self))) return;
        BeatenCount = TASK_COUNT(self);
        OBJ_STATE(self) = MAKES_DIGIT;
        return;
    case OVER:
        clock_digits();
        if (room_is_won()) {
            OBJ_STATE(self)++;
            if (ask_kong_action(EVENT_WON)) KongActionValue = TASK(self);
        } else {
            freeze(0x1F, 0x0400);
            OBJ_STATE(self) = LOST_WAITS;
            LOST_TIME(self) = 0x0A;
        }
        return;
    case LOST_WAITS:
        if (--LOST_TIME(self)) { clock_digits(); return; }
        OBJ_STATE(self)++;
        ask_kong_action(EVENT_BONUS_WON);       /* 28 is also what ends a lost bonus room (docs/player.md) */
        break;
    case WON_ENDS: clock_digits(); break;
    NOT_A_STATE;
    }
    show_clock();
    blink_clock();                              /* together: not shown any more */
    remove_object();
}
NATIVE(0xB3DC21, bonus_clock, OBJ, 0)
{
    u16 self = this_object(), state = OBJ_STATE(self);
    ASSUME((state != 1 && state < 8) || (is_object(SECOND_DIGIT(self)) && (s16)SECONDS(self) < 100));
    ASSUME(state != 0 || (s16)SECONDS(self) < 100);
    bonus_clock();
}

/* ---- types $094 and $124: ways out of a level or into a bonus room --------------------------------------------------------------------------------------------- */
#define EXIT_STAGE(o)    OBJ_42(o)              /* for ExitTaken, $FFFF = the map */
#define EXIT_ENTRANCE(o) OBJ_44(o)
#define EXIT_LEFT(o)     OBJ_46(o)              /* 0 = one leaves to the left, 1 to the right */
#define EXIT_FLOOR(o)    OBJ_48(o)              /* y of the feet in it, from its own */
#define EXIT_WALK(o)     OBJ_4A(o)              /* pixels they walk behind it */
#define ExitTaken        W16(0x059D)
#define ExitEntrance     W16(0x059F)
#define WalkOutTo        W16(0x05A1)
#define WaterDeeper(kong) (!negative(WaterY) && below(WaterY - OBJ_Y(kong), 0xFFEC))    /* the Kong is more than 20 pixels below the surface */

/* $B3E14B-$B3E1A9: conditions; carry set = yes */
static bool not_leaving(void)      { return OBJ_STATE(active_kong()) != STATE_WALK_OUT; }
static bool exit_in_picture(void)  { u16 y = OBJ_Y(this_object()) - W16(0x17C2); return !negative(y) && below(y, 0xE0); }
static bool at_exit_height(u16 limit) { Tmp32 = limit; return below(absolute(OBJ_Y(this_object()) + EXIT_FLOOR(CurObject) - OBJ_Y(active_kong())), limit); }
static bool at_exit(void)          { return below(absolute(OBJ_X(this_object()) - OBJ_X(active_kong())), 0x16); }
static bool kong_on_ground(void)   { return (OBJ_CONTACT(active_kong()) & 0x0101) == 0x0101; }
NATIVE(0xB3E14B, not_leaving, RTS, C) { cpu.c = not_leaving(); }
NATIVE(0xB3E15A, exit_in_picture, RTS, C | X) { cpu.c = exit_in_picture(); cpu.x = CurObject; }
NATIVE(0xB3E16D, at_exit_height_in_water, RTS, C | X) { ASSUME(cpu.x == this_object()); cpu.c = at_exit_height(0x1B); }
NATIVE(0xB3E172, at_exit_height, RTS, C | X) { ASSUME(cpu.x == this_object()); cpu.c = at_exit_height(5); }
NATIVE(0xB3E191, at_exit, RTS, C | X) { ASSUME(cpu.x == this_object()); cpu.c = at_exit(); }
NATIVE(0xB3E1A9, kong_on_ground, RTS, C | X) { ASSUME(cpu.y == active_kong()); cpu.c = kong_on_ground(); }

/* $B3E08C */
static bool kong_is_at_exit(void)
{
    return not_leaving() && exit_in_picture() && at_exit_height(WaterDeeper(active_kong()) ? 0x1B : 5) && at_exit();
}
NATIVE(0xB3E08C, kong_is_at_exit, RTS, C) { cpu.c = kong_is_at_exit(); }

/* $B3E1B8: is the pad pressed to the way out? Not asked for behind a wall that was broken (type $124), nor in state 4F */
static bool pushes_out(void)
{
    u16 self = this_object();
    if (OBJ_TYPE(self) == 0x124 || OBJ_STATE(active_kong()) == STATE_RIDE_THROWN) return true;
    return S_HELD(ActiveKongState) & (EXIT_LEFT(self) ? 0x0100 : 0x0200);
}
#define ACTIVE_STATE_IS_KNOWN ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE)
NATIVE(0xB3E1B8, pushes_out, RTS, C) { ASSUME(cpu.x == this_object()); ACTIVE_STATE_IS_KNOWN; cpu.c = pushes_out(); }

/* $B3E0C9 */
static bool goes_out(void)
{
    u16 self = this_object(), kong = active_kong();
    if (kong_flags() & SF_BUSY) return false;
    if (!kong_is_at_exit()) return false;
    if (WaterDeeper(kong)) return true;
    if ((OBJ_STATE(kong) == STATE_CAUGHT || OBJ_STATE(kong) == STATE_CAUGHT_2) && KongCarrier) {     /* in a car: when it drives there */
        ASSUME(is_object(KongCarrier));
        u16 speed = OBJ_XSPEED(KongCarrier);
        return speed && negative(speed) != (EXIT_LEFT(self) & 1);
    }
    /* caught, but no car: the original asks "object 0", which is low memory, whether it is on the ground */
    bool on_ground = OBJ_STATE(kong) == STATE_CAUGHT || OBJ_STATE(kong) == STATE_CAUGHT_2 ? (W16(0x1E) & 0x0101) == 0x0101 : kong_on_ground();
    return on_ground && pushes_out();
}
NATIVE(0xB3E0C9, goes_out, RTS, C) { KONGS_STATE_IS_KNOWN; ACTIVE_STATE_IS_KNOWN; cpu.c = goes_out(); }

/* $B3E2A7: one step behind the front of the level */
static void lower(u16 object) { set_bits(object + 0x12, ATTR_PRIORITY, 0x2000); }
NATIVE(0xB3E2A7, lower, RTS, 0) { ASSUME(is_object(cpu.x)); lower(cpu.x); }
/* $B3E28B: in stages where things have one step more, so that they go through the opening */
void lower_kongs(void)
{
    if (!(LevelFlags & 2)) return;
    lower(active_kong());
    lower(other_kong());
    if (Animal) lower(Animal);
}
NATIVE(0xB3E28B, lower_kongs, RTS, 0) { ASSUME(Animal == 0 || is_object(Animal)); lower_kongs(); }
NATIVE(0xB3E287, lower_kongs_far, RTL, 0) { ASSUME(Animal == 0 || is_object(Animal)); lower_kongs(); }

/* $B3E2D0: walks, unless one of two animations runs (A3 is animation 0 of the second Kong's list and cannot be there, probably a slip) */
static void walk_out_animation(void)
{
    u16 running = S_ANIM(ActiveKongState);
    if (running == 0xA3 || running == 0x9E) return;
    if (!AnimalType) { cpu.a = 0x3C; call(0xB9D0B0); } else { cpu.a = 0x9A; call(0xB9D08C); }
}
NATIVE(0xB3E2D0, walk_out_animation, RTS, 0) { ACTIVE_STATE_IS_KNOWN; walk_out_animation(); }

/* $B3E2C4 */
static void walks_out(void) { walk_out_animation(); OBJ_STATE(active_kong()) = STATE_WALK_OUT; }
NATIVE(0xB3E2C4, walks_out, RTS, X) { ACTIVE_STATE_IS_KNOWN; walks_out(); cpu.x = ActiveKong; }

/* the state that both ways out share: straight to the way out at that speed, `walk` pixels behind it */
static void leave_through(u16 exit, u16 speed, u16 walk, u16 fall)
{
    u16 kong = active_kong(), state = ActiveKongState;
    S_PROTECTED(state) = S_BLINK(state) = 0;
    S_FLAGS(state) &= ~4;
    OBJ_COLLIDES(kong) = 0;
    if (!EXIT_LEFT(exit)) { speed = negate(speed); walk = negate(walk); }
    OBJ_XSPEED(kong) = OBJ_XTARGET(kong) = speed;
    set_bits(kong + 0x12, ATTR_FLIP_X, speed >> 1);
    OBJ_YSPEED(kong) = fall;
    WalkOutTo = walk + OBJ_X(exit);
}
static void take_exit(u16 exit)
{
    ExitTaken = EXIT_STAGE(exit);
    ExitEntrance = EXIT_ENTRANCE(exit);
    freeze(3, 0x0280);
}
#define EXIT_IS_KNOWN ASSUME(is_object(EventObject)); ACTIVE_STATE_IS_KNOWN; ASSUME(Animal == 0 || is_object(Animal))

/* $B3E1E2: called for request 2B */
static void leave_level(void)
{
    call(0xB8808E);                             /* the active Kong is the object being run */
    call(0xB881B4);                             /* puts down what they hold */
    lower_kongs();
    u16 kong = active_kong(), exit = EventObject;
    if (AnimalType != 0x1A0) OBJ_Y(kong) = OBJ_Y(exit) + EXIT_FLOOR(exit);         /* the swordfish swims through */
    walks_out();
    Tmp32 = EXIT_LEFT(exit) ? 0x0180 : 0xFE80;
    Tmp32 = 0x0180;
    leave_through(exit, 0x0180, EXIT_WALK(exit), Animal ? 0x40 : 0);
    take_exit(exit);
}
NATIVE(0xB3E1E2, leave_level, RTL, 0) { EXIT_IS_KNOWN; leave_level(); }

/* $B3E2F4: the same when the last fight is won, and out of a car */
static void leave_fight(void)
{
    enum { LONG_WAY = 4 };
    call(0xB8808E);
    u16 kong = CurObject, exit = EventObject;
    if (kong_flags() & SF_WON) OBJ_STATE(kong) = STATE_70;
    else {
        OBJ_Y(kong) = OBJ_Y(exit) + EXIT_FLOOR(exit);
        OBJ_STATE(kong) = STATE_WALK_OUT;
        u16 walk = WorldFlags & LONG_WAY ? 0x40 : 0x28;
        Tmp32 = EXIT_LEFT(exit) ? 0x0300 : 0xFD00;
        Tmp34 = EXIT_LEFT(exit) ? walk : negate(walk);
        leave_through(exit, 0x0300, walk, 0);
    }
    take_exit(exit);
}
NATIVE(0xB3E2F4, leave_fight, RTL, 0) { EXIT_IS_KNOWN; KONGS_STATE_IS_KNOWN; leave_fight(); }

/* The original adds up the start code ($8083F7-$8085DE) and breaks the way out when it was changed */
static bool boot_code_is_right(void)
{
    u16 sum = 0;
    bool carry = false;
    for (int at = 0x01E6; at >= 0; at -= 2) {
        sum ^= rom16(0x8083F7 + at);
        bool out = sum & 1;
        sum = sum >> 1 | carry << 15;
        carry = out;
    }
    return (u16)(sum << 8 | sum >> 8) == 0x3354;
}

/* $B3DF48 */
static void way_out(void)
{
    enum { STARTS = 0, OPEN = 1, FIGHT_STARTS = 2, FIGHT = 3, TAKEN = 4, WALL_STARTS = 5, WALL = 6 };
    enum { ONLY_ANIMALS = 2 };                  /* kind of stage */
    u16 self = this_object(), kong = active_kong();
    u32 leave = 0;
    switch (OBJ_STATE(self)) {
    case STARTS: case FIGHT_STARTS:
        OBJ_STATE(self)++;
        OBJ_FRAME(self) = OBJ_FRAME_SHOWN(self) = 0;
        if (!boot_code_is_right()) EXIT_STAGE(self) = 0xFFFF;
        cpu.db = 0xB3;
        break;
    case OPEN:
        if ((LevelKind != ONLY_ANIMALS || AnimalType) && goes_out()) leave = 0xB3E1E2;      /* leave_level() */
        break;
    case FIGHT: {
        u16 state = OBJ_STATE(kong);            /* cheering, step 0; or in a car */
        if (state == STATE_CAUGHT || state == STATE_CAUGHT_2 || (state == STATE_CHEER && !OBJ_42(kong))) leave = 0xB3E2F4;     /* leave_fight() */
        break;
    }
    case TAKEN: break;
    case WALL_STARTS: OBJ_STATE(self)++; break;
    case WALL: {                                /* a wall: rhinoceros or swordfish run through it; others may break it with a message */
        bool breaks = OBJ_MESSAGE(self) != 0;
        if (!breaks) {
            load_hit_box();
            if (touches_kong(8) && (AnimalType == 0x19C || AnimalType == 0x1A0)) {
                u16 other = OtherObject, right = EXIT_LEFT(self) & 1, dx = OBJ_X(other) - OBJ_X(self), speed = OBJ_XSPEED(other);
                if (right) dx = negate(dx);
                Tmp32 = dx;
                breaks = !negative(dx) && negative(speed) != right && !below(absolute(speed), 0x04FF) && kong_is_at_exit();
            }
        }
        if (!breaks) break;
        OBJ_COLLIDES(self) = 0;
        OBJ_MESSAGE(self) = 0;
        cpu.x = self;
        call(0xBB82C3);                         /* gives back tiles and colours */
        OBJ_TYPE(self) = 0x94;
        OBJ_FRAME(self) = OBJ_FRAME_SHOWN(self) = 0;
        OBJ_STATE(self) = OPEN;
        play_sound(0x0615);
        play_sound(0x0719);
        return;
    }
    NOT_A_STATE;
    }
    if (leave && ask_kong_action(EVENT_CALL_2B)) {
        EventArg2 = leave & 0xFFFF;
        EventArg3 = leave >> 16;
        OBJ_STATE(self) = TAKEN;
    }
    leave_if_away();
}
NATIVE(0xB3DF48, way_out, OBJ, 0) { KONGS_STATE_IS_KNOWN; ACTIVE_STATE_IS_KNOWN; way_out(); }

/* ---- type $154: the barrel with a star: from here on one begins again --------------------------------------------------------------------------------------------- */
#define HALF_ENTRANCE(o) OBJ_42(o)
#define HALF_TIME(o)     OBJ_44(o)
#define HALF_STATE1(o)   OBJ_46(o)              /* what the Kongs did before they were put into it */
#define HALF_STATE2(o)   OBJ_48(o)
#define Entrance         W16(0x08A6)
#define ReachedHalf      W16(0x08AA)            /* the entrance to begin at; the words behind it: stage, animal, level, taken things */

/* $B3ED5C: marks an entry of the level's list as done, 0 = none */
void mark_done(u16 entry) { if (entry) W16(0x9128 + (u16)(entry * 2)) |= 0x80; }
NATIVE(0xB3ED5C, mark_done, RTS, X) { ASSUME(cpu.z == (cpu.a == 0)); mark_done(cpu.a); cpu.x = CurObject; }

/* $B3E634: shakes, stronger and stronger in the last 48 frames */
void shake(u16 frames_left)
{
    if (FrameCount & 1) return;
    u16 by = below(frames_left, 6) ? 8 : below(frames_left, 0x12) ? 4 : below(frames_left, 0x30) ? 1 : 0;
    OBJ_X(this_object()) ^= by;
}
NATIVE(0xB3E634, shake, RTS, 0) { ASSUME(cpu.x == this_object()); shake(cpu.a); }

static void hide(u16 object) { OBJ_FRAME(object) = OBJ_FRAME_SHOWN(object) = OBJ_ANIM_TIME(object) = 0; }

/* $B3E615 */
static void hide_animal(void)
{
    if (!Animal) return;
    hide(Animal);
    OBJ_ANIM_SPEED(Animal) = 0;
    OBJ_STATE(Animal) = 7;
}
NATIVE(0xB3E615, hide_animal, RTS, X) { ASSUME(Animal == 0 || is_object(Animal)); hide_animal(); }

/* $B3E5BC: the Kongs begin inside it */
static void put_kongs_in(void)
{
    u16 self = this_object(), kong = active_kong();
    OBJ_X(kong) = OBJ_X(self);
    OBJ_Y(kong) = OBJ_Y(self) + 8;
    OBJ_XSPEED(kong) = OBJ_YSPEED(kong) = 0;
    hide(kong);
    HALF_STATE1(self) = OBJ_STATE(kong);
    OBJ_STATE(kong) = STATE_ABSENT;
    hide_animal();
    if (!(GameFlags & 0x4000)) return;
    kong = other_kong();
    HALF_STATE2(self) = OBJ_STATE(kong);
    OBJ_STATE(kong) = STATE_ABSENT;
    hide(kong);
}
NATIVE(0xB3E5BC, put_kongs_in, RTS, 0) { ASSUME(Animal == 0 || is_object(Animal)); put_kongs_in(); }

/* $B3E5AD, $B3E58C */
static void animal_goes_on(void) { if (Animal) OBJ_STATE(Animal) = 1; }
static void let_kongs_out(void)
{
    u16 self = this_object();
    OBJ_STATE(active_kong()) = HALF_STATE1(self);
    animal_goes_on();
    if (GameFlags & 0x4000) OBJ_STATE(other_kong()) = HALF_STATE2(self);
}
NATIVE(0xB3E5AD, animal_goes_on, RTS, X) { ASSUME(Animal == 0 || is_object(Animal)); animal_goes_on(); }
NATIVE(0xB3E58C, let_kongs_out, RTS, 0) { ASSUME(Animal == 0 || is_object(Animal)); let_kongs_out(); }

/* $B3E4D9 */
static void half_barrel(void)
{
    enum { STARTS = 0, WAITS = 1, HAS_KONGS = 2 };
    u16 self = this_object();
    switch (OBJ_STATE(self)) {
    case STARTS:
        if (HALF_ENTRANCE(self) != Entrance) OBJ_STATE(self)++;
        else {
            OBJ_STATE(self) = HAS_KONGS;
            HALF_TIME(self) = 0x3C;
            put_kongs_in();
        }
        leave_if_away();
        return;
    case WAITS:
        load_hit_box();
        if (!is_touched_with(0)) { run_animation(); leave_if_away(); return; }
        Entrance = HALF_ENTRANCE(self);
        ReachedHalf = 1;
        W16(0x08B2) = Collected;
        W16(0x08AC) = LevelNumber;
        W16(0x08B0) = MapLevel;
        W16(0x08AE) = Animal ? 0 : AnimalType;  /* only when a Kong has been turned into it */
        break;
    case HAS_KONGS:
        mark_done(OBJ_PARAMETER(self));
        if (!negative(--HALF_TIME(self))) { shake(HALF_TIME(self)); return; }
        Entrance = HALF_ENTRANCE(self);
        let_kongs_out();
        break;
    NOT_A_STATE;
    }
    remove_object();
    break_barrel();
    play_sound(0x051A);
}
NATIVE(0xB3E4D9, half_barrel, OBJ, 0) { ASSUME(Animal == 0 || is_object(Animal)); half_barrel(); }
