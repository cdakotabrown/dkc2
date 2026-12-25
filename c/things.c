/* Second half of bank $B3: what its types share, the lines that change the water, and platforms. docs/things.md */
#include "things.h"

/* ---- struck, seen, thrown off --------------------------------------------------------------------------------------------- */
/* true: HitResult says how */
bool struck_or_touched(u16 how)
{
    if (was_struck(STRIKES)) return true;
    load_hit_box();
    return kong_contact(how);
}

void look_back_at(u16 self) { set_bits(self + 0x12, ATTR_FLIP_X, ~OBJ_ATTR(other_object(OtherObject))); }

void flies_off_backwards(u16 self)
{
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = looks_left(self) ? 0x0100 : 0xFF00;
    OBJ_YSPEED(self) = 0xFA00;
    OBJ_MOVEMENT(self) = MOVE_FALL;
}

/* $B3C6CF: scratch: $32 the limit across, $34 up or down, $36 the last distance, $38 the result */
static int sees_place(u16 across, u16 up_down, u16 y)
{
    u16 self = this_object(), kong = active_kong();
    u16 dy = y - OBJ_Y(self), limit = y >= OBJ_Y(self) ? up_down & 0xFF : up_down >> 8;
    Tmp32 = across;
    Tmp34 = limit;
    W16(0x36) = dy;
    cpu.z = absolute(dy) == limit;              /* flags of the comparison: callers get them */
    if (absolute(dy) >= limit) return NOT_SEEN;
    u16 dx = OBJ_X(kong) - OBJ_X(self);
    if (dx == 0) return W16(0x38) = SEEN_IN_FRONT;
    bool front = negative(dx) == looks_left(self);
    W16(0x38) = front;
    Tmp32 = limit = front ? across >> 8 : across & 0xFF;
    W16(0x36) = absolute(dx);
    cpu.z = absolute(dx) == limit;
    return absolute(dx) < limit ? front : NOT_SEEN;
}
/* $B3C6C0, $B3C6AF. Carry clear = seen, then A and Z */
int sees_kong(u16 across, u16 up_down)           { return sees_place(across, up_down, OBJ_Y(active_kong())); }
int sees_kong_on_ground(u16 across, u16 up_down) { return sees_place(across, up_down, K_FLOOR_Y(active_kong())); }
static void seen_results(int seen)
{
    cpu.c = seen == NOT_SEEN;
    cpu.x = CurObject;
    cpu.y = ActiveKong;
    if (!cpu.c) { cpu.a = seen; set_nz(seen); }
}
NATIVE(0xB3C6C0, sees_kong, RTS, C | X | Y | Z) { seen_results(sees_kong(cpu.a, cpu.y)); }
NATIVE(0xB3C6AB, sees_kong_far, RTL, C | X | Y | Z) { seen_results(sees_kong(cpu.a, cpu.y)); }
NATIVE(0xB3C6AF, sees_kong_on_ground, RTS, C | X | Y | Z) { seen_results(sees_kong_on_ground(cpu.a, cpu.y)); }

/* one half of $B3CCA8: has the place gone over to the other side of the line? Bits 0-14 of the line = where, bit 15 = where it was the last time */
bool side_changed(u16 line, u16 place)
{
    u16 was = W16(line), at = was & 0x7FFF;
    W16(line) = at | (at >= place) << 15;
    return negative(was ^ W16(line));
}

/* ---- sine ------------------------------------------------------------------------------------------------------------------- */
enum { SINE_TABLE = 0xB3F4D8 };                 /* 256 words */
u16 minus_sine(u16 angle)   { return rom16(SINE_TABLE + (angle & 0xFF) * 2); }
u16 minus_cosine(u16 angle) { return minus_sine(angle + 0x40); }
NATIVE(0xB3F4C0, minus_sine, RTS, A | Y | N | Z) { cpu.a = minus_sine(cpu.a); set_nz(cpu.a); }
NATIVE(0xB3F4CA, minus_cosine, RTS, A | Y | N | Z) { cpu.a = minus_cosine(cpu.a); set_nz(cpu.a); }
NATIVE(0xB3F4B8, minus_sine_far, RTL, A | Y | N | Z) { cpu.a = minus_sine(cpu.a); set_nz(cpu.a); }
NATIVE(0xB3F4BC, minus_cosine_far, RTL, A | Y | N | Z) { cpu.a = minus_cosine(cpu.a); set_nz(cpu.a); }

/* ---- calls put off until all things have moved (run_deferred_calls() in objects.c) --------------------------------------------- */
#define DeferredEnd    W16(0x09FC)
#define DEFERRED(at)   (0x09FE + (at))
/* $B3D46C: a routine of the caller's bank */
static u16 put_off_in(u16 routine, u16 bank)
{
    u16 at = DeferredEnd;
    ASSUME(at <= 0x69);                         /* it is emptied in each frame; one for each of the 22 things. From the 9th on it runs over $0A26 and what follows; no level has so many at a time */
    W16(DEFERRED(at)) = routine;
    W16(DEFERRED(at) + 2) = bank;               /* the high byte is overwritten at once */
    W16(DEFERRED(at) + 3) = CurObject;
    return DeferredEnd = at + 5;
}
void put_off(u16 routine) { put_off_in(routine, 0xB3); }
NATIVE(0xB3D46C, put_off, RTL, 0)
{
    put_off_in(cpu.a, W16(cpu.s + 3));          /* the bank of the return address */
}

/* ---- platforms ------------------------------------------------------------------------------------------------------------------ */
#define HOME_X(o)      OBJ_22(o)                /* where the movement program has it; the picture is one frame behind */
#define HOME_Y(o)      OBJ_28(o)
#define SHOWN_X(o)     OBJ_VISIBLE(o)           /* where it was in the frame before (the word is no flag here) */
#define SHOWN_Y(o)     OBJ_50(o)
#define ON_IT(o)       OBJ_4E(o)                /* bit 0: somebody stands on it; bit 1: ... and did not before */

/* $B3D485 */
void move_from_home(void)
{
    u16 self = this_object();
    SHOWN_X(self) = OBJ_X(self);
    SHOWN_Y(self) = OBJ_Y(self);
    OBJ_X(self) = HOME_X(self);
    OBJ_Y(self) = HOME_Y(self);
    run_movement();
    self = CurObject;
    u16 x = HOME_X(self), y = HOME_Y(self);
    HOME_X(self) = OBJ_X(self);
    HOME_Y(self) = OBJ_Y(self);
    OBJ_X(self) = x;
    OBJ_Y(self) = y;
}
NATIVE(0xB3D485, move_from_home, RTL, 0) { move_from_home(); }

/* $B3D4EB: the thing found, OtherObject, over the platform: is it on it? Then it goes along. PASSED = no; NEW, STILL = it was not, or was already standing on something */
enum { ON_PASSED = -1, ON_NEW = 0, ON_STILL = 1 };
#define BoxTop   W16(0x00DB)                    /* of the platform's box, find_object_in_box() */
#define BoxLeft  W16(0x00D9)
#define BoxRight W16(0x00DD)
static int stands_on(void)
{
    enum { STANDS_ON_THING = 0x1000 };
    u16 self = this_object(), other = other_object(OtherObject), speed = OBJ_YSPEED(other), above = speed;
    if (!negative(speed)) {                     /* falls: how far above the upper edge was it before this frame? 3 pixels are let through */
        u16 feet_before = OBJ_Y(other) - (speed >> 8);
        above = BoxTop - feet_before + SHOWN_Y(self) - OBJ_Y(self) + 3;
    }
    if (negative(above)) {                      /* it was below, or it rises. The same limit serves for speed and pixels: 3 pixels per frame, or $300 pixels */
        if (above < 0xFD00) return ON_PASSED;
        if (!(OBJ_CONTACT(other) & STANDS_ON_THING)) return ON_NEW;                 /* not taken along, and yet counted as standing on it */
    }
    K_FLOOR_Y(other) = BoxTop + HOME_Y(self) - OBJ_Y(self);
    u16 dx = HOME_X(self) - OBJ_X(self);
    Tmp32 = dx;
    OBJ_PARAMETER(other) = dx;                  /* the Kongs' code goes along with it */
    if (other == ActiveKong) {
        StandX1 = BoxLeft + dx;
        StandX2 = BoxRight + dx;
        OBJ_SENDER(self) = other;
    }
    u16 down = negative(OBJ_YSPEED(self)) ? 0 : OBJ_YSPEED(self);
    OBJ_YSPEED(other) = down + 0x0300;          /* pressed on it */
    if (other != ActiveKong) { OBJ_Y(other) = BoxTop; OBJ_Y_FRACTION(other) = 0; }
    OBJ_GROUND_BELOW(other) = 0;
    OBJ_CONTACT(other) |= 0x0010;
    return OBJ_CONTACT(other) & STANDS_ON_THING ? ON_STILL : ON_NEW;
}
NATIVE(0xB3D4EB, stands_on, RTS, N | Z)
{
    ASSUME(is_object(OtherObject) && is_object(ActiveKong));
    int on = stands_on();
    cpu.n = on == ON_PASSED;
    cpu.z = on == ON_NEW;
}

/* $B3D4AE: true = somebody stands on it; *still: 1 = one of them has just come, 0 = nobody has. When nobody stands on it, the word is only what the search
 * has compared last */
bool carry_kongs(u16 *fresh)
{
    OBJ_SENDER(this_object()) = 0;
    load_hit_box();
    bool any = false, new = false;
    cpu.a = 2;                                  /* things that can stand on something: OBJ_COLLIDES bit 1 */
    for (bool found = call_carry(0xBCFF1D); found; found = call_carry(0xBCFF38)) {
        if (new) { stands_on(); continue; }
        int on = stands_on();
        if (on == ON_NEW) new = any = true;
        else if (on == ON_STILL) any = true;    /* after the first one, also one that has passed counts; it makes no difference */
    }
    *fresh = any ? new : cpu.a;
    return any;
}
NATIVE(0xB3D4AE, carry_kongs, RTL, A | C) { u16 fresh; cpu.c = carry_kongs(&fresh); cpu.a = fresh; }

static void carry_kongs_and_note(void)
{
    u16 fresh;
    bool on = carry_kongs(&fresh);
    ON_IT(CurObject) = fresh << 1 | on;
}

static void platform_starts(u16 self)
{
    HOME_X(self) = OBJ_X(self);
    HOME_Y(self) = OBJ_Y(self);
    OBJ_COLLIDES(self) = 0;
}

/* ---- type $128: the balloon that hot air lifts ------------------------------------------------------------------------------------- */
enum { STEAM_COLUMNS = 0xB3D691 };              /* words: x of all columns in order; bit 0 = this one reaches higher. 0 in front of, negative behind each list */
#define SteamList    W16(0x0959)                /* the level's list (scene_upload.c) */
#define COLUMN(o)    OBJ_0C(o)                  /* offset of the column left of it, or over which it is */
static u16 column(u16 at) { return rom16(STEAM_COLUMNS + at); }

/* $B3D5E0: Constants: +6 speed in the hot air; from +8 on the numbers while the active Kong steers it */
static void balloon_steers(void)
{
    enum { MOVE_FLOAT = 0x17 };
    u16 self = this_object();
    bool steered = false;
    if (ON_IT(self) & 1) {
        Constants += 8;
        if (OBJ_SENDER(self) == ActiveKong) {
            ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
            u16 held = S_HELD(ActiveKongState) & 0x0300;
            if (held) {
                OBJ_XTARGET(self) = held & 0x0100 ? constant(8) : negate(constant(8));
                OBJ_MOVEMENT(self) = MOVE_FALL;
                steered = true;
            }
        }
    }
    if (!steered && (OBJ_MOVEMENT(self) & 0xFF) != MOVE_FLOAT) {
        OBJ_MOVEMENT(self) = MOVE_FLOAT;
        OBJ_46(self) = 0x0203;
        OBJ_XTARGET(self) = 0x20;
    }
    u16 at = COLUMN(self), x = OBJ_X(self);
    if (x < column(at)) { do at -= 2; while (x < column(at)); }
    else while (x >= column(at + 2)) at += 2;
    COLUMN(self) = at;
    if ((u16)(x - column(at)) >= 0x0E) {        /* not over this one: nearly over the next? */
        at += 2;
        if ((u16)(x - column(at)) < 0xFFF2) return;
    }
    u16 top = column(at) & 1 ? 0x0238 : 0x0278;
    if (top < OBJ_Y(self)) OBJ_YSPEED(self) = constant(6);
}
NATIVE(0xB3D5E0, balloon_steers, RTS, 0)
{
    ASSUME(!(COLUMN(this_object()) & 1) && COLUMN(CurObject) < 0x4C);         /* it only moves inside the lists */
    balloon_steers();
}

/* $B3D5AD, put off */
static void balloon_moves(void)
{
    Constants = OBJ_CONSTANTS(this_object());
    balloon_steers();
    move_from_home();
    carry_kongs_and_note();
    u16 self = CurObject;
    if (OBJ_SENDER(self) == ActiveKong || OBJ_SENDER(self) == OtherKong) {      /* only the middle holds */
        StandX1 = HOME_X(self) - 8;
        StandX2 = StandX1 + 0x10;
    }
}
NATIVE(0xB3D5AD, balloon_moves, RTL, 0) { ASSUME(!(COLUMN(this_object()) & 1) && COLUMN(CurObject) < 0x4C); balloon_moves(); }

/* $B3D57B */
static void balloon(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case 0:
        platform_starts(self);
        COLUMN(self) = SteamList - 2;
        OBJ_STATE(self)++;
        /* fall through */
    case 1:
        if (is_away_near()) { leave_if_away(); break; }
        put_off(0xD5AD);                        /* balloon_moves() */
        run_animation();
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xB3D57B, balloon, OBJ, 0) { balloon(); }

/* ---- type $2D4: the head of a crocodile, to stand on; and the barrel $180 that makes such heads come up for a time ---------------------- */
#define ActiveSwitch   W16(0x0D58)              /* the barrel that was touched last, while its time runs */
#define TIME_UP(o)     OBJ_42(o)                /* frames it still stays up; its animation looks at it (probably) */
#define TIME_LESS(o)   OBJ_4A(o)                /* so many fewer than the barrel has */
#define TIME_LEFT(o)   OBJ_44(o)                /* of the barrel */

/* $B3D741: true = up */
static bool head_time(void)
{
    u16 self = this_object();
    if (ActiveSwitch) cpu.c = OBJ_TYPE(ActiveSwitch) == 0x180 ? TIME_LEFT(ActiveSwitch) >= TIME_LESS(self) : OBJ_TYPE(ActiveSwitch) > 0x180;     /* left over */
    if (ActiveSwitch && OBJ_TYPE(ActiveSwitch) == 0x180) {
        u16 time = TIME_LEFT(ActiveSwitch) - TIME_LESS(self);
        TIME_UP(self) = negative(time) ? 0 : time;
    }
    if (!TIME_UP(self)) return false;
    TIME_UP(self)--;
    return true;
}
NATIVE(0xB3D741, head_time, RTS, C | X | Z)
{
    ASSUME(cpu.y == this_object() && (ActiveSwitch == 0 || is_object(ActiveSwitch)));
    head_time();
    cpu.x = CurObject;
    cpu.z = TIME_UP(CurObject) == 0;
}

/* $B3D72B, put off */
static void head_carries(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    OBJ_MOVEMENT(self) = MOVE_NOT;
    move_from_home();
    carry_kongs_and_note();
}
NATIVE(0xB3D72B, head_carries, RTL, 0) { head_carries(); }

/* $B3D6DD: steps: 0 always there, 1 only while a barrel's time runs */
static void head(void)
{
    int step, state;
    while ((state = state_table(&step)) != -1) {
        u16 self = this_object();
        switch (state) {
        case 0:
            platform_starts(self);
            ON_IT(self) = 0;
            OBJ_STATE(self)++;
            ASSUME(step < 2);
            if (step) {
                head_time();
                if (TIME_UP(self)) start_animation(0x02C9);      /* is up already */
                continue;
            }
            /* fall through */
        case 1:
            ASSUME(step < 2);
            if (step) head_time();
            if (is_away_near()) { leave_if_away(); return; }
            run_animation();
            put_off(0xD72B);                    /* head_carries() */
            return;
        NOT_A_STATE;
        }
    }
}
NATIVE(0xB3D6DD, head, OBJ, 0) { ASSUME(ActiveSwitch == 0 || is_object(ActiveSwitch)); head(); }

/* $B3D763: type $180 */
static void head_switch(void)
{
    enum { PRESSED = 0, READY = 1, OUT_OF_SIGHT = 2, STANDS = 3, GOES = 4 };
    #define TIME(o)       OBJ_42(o)             /* what it gives */
    #define NOT_AGAIN(o)  OBJ_46(o)             /* frames until it can be touched again */
    #define FRIEND(o)     OBJ_48(o)             /* the thing that its animation has made (type 180, state 3, animation $171), 0 = none */
    u16 self = this_object();
    switch (OBJ_STATE(self)) {
    case PRESSED:
        run_animation();
        if (--NOT_AGAIN(self)) break;
        OBJ_STATE(self)++;
        /* fall through */
    case READY:
        run_animation();
        load_hit_box();
        if (!is_touched()) break;
        TIME_LEFT(self) = TIME(self);
        NOT_AGAIN(self) = 0x1E;
        ActiveSwitch = self;
        OBJ_STATE(self)--;
        play_sound(0x0616);
        break;
    case OUT_OF_SIGHT: break;
    case GOES: remove_object(); return;
    case STANDS: return;
    NOT_A_STATE;
    }
    if (TIME_LEFT(self) && --TIME_LEFT(self) == 0) ActiveSwitch = 0;
    if (!is_away()) {
        if (OBJ_STATE(self) == OUT_OF_SIGHT) { OBJ_STATE(self)--; start_animation(OBJ_ANIMATION(self)); run_animation(); }
        return;
    }
    if (FRIEND(self)) { u16 other = FRIEND(self); ASSUME(is_object(other)); FRIEND(self) = 0; OBJ_STATE(other) = GOES; }
    if (self == ActiveSwitch) OBJ_STATE(self) = OUT_OF_SIGHT;       /* stays until its time is over */
    else leave_if_away();
}
NATIVE(0xB3D763, head_switch, OBJ, 0) { head_switch(); }

/* ---- type $0AC: a line in the level; a Kong who crosses it changes the height of the water --------------------------------------------- */
#define WaterYNow      W16(0x0D52)              /* where the water is or goes to, and how fast (WaterYWanted, WaterSpeedWanted in scene.h) */
#define WaterSpeedTo   W16(0x0D50)
#define ColdTime       W16(0x0915)              /* the seal's cold water: frames left (scene.h) */
#define ColdLevel      W16(0x0917)
#define SIDES(o)       OBJ_42(o)                /* length of the line: left, right (or above, below), a byte each; then its first end */
#define SIDE_2(o)      OBJ_44(o)                /* its other end */
#define LAST_X(o)      OBJ_46(o)                /* the Kong's place in the frame before */
#define LAST_Y(o)      OBJ_48(o)
#define ONLY_FROM(o)   OBJ_4C(o)                /* only when the water is there; 0 = always */
#define WATER_TO(o)    OBJ_4E(o)
#define WATER_SPEED(o) OBJ_YSPEED(o)

/* The original adds up 54 words of its own start code ($80848B), one at each byte, and leaves the water alone when the sum is not right: against changed copies */
static bool start_code_is_right(void)
{
    u32 sum = 0x8080;                           /* the carry of each addition goes into the next */
    for (int i = 0; i < 0x36; i++) sum = (sum & 0xFFFF) + (sum >> 16) + rom16(0x80848B + i);
    return (sum & 0xFFFF) == 0x20CB;
}

/* between two places: is the line between them? $32 is scratch; bit 15 = the side now */
static bool crossed(u16 now, u16 before, u16 line)
{
    Tmp32 = Tmp32 >> 1 | (now >= line) << 15;
    return (now >= line) != (before >= line);
}

/* $B3C271: steps: 0 makes the ends, 1 waits */
static void water_line(void)
{
    enum { LEVEL = 0 /* and any other: upright */ };
    u16 self = this_object(), kong = active_kong();
    bool level = (OBJ_STATE(self) & 0xFF) == LEVEL;
    if (OBJ_STATE(self) < 0x0100) {
        u16 middle = level ? OBJ_X(self) : OBJ_Y(self), sides = SIDES(self);
        SIDE_2(self) = middle + (sides & 0xFF);
        SIDES(self) = middle - (sides >> 8);
        OBJ_STEP(self)++;
    } else {
        u16 along = level ? OBJ_X(kong) : OBJ_Y(kong);
        bool over = level ? crossed(OBJ_Y(kong), LAST_Y(self), OBJ_Y(self)) : crossed(OBJ_X(kong), LAST_X(self), OBJ_X(self));
        if (over && along >= SIDES(self) && (u16)(along - 1) < SIDE_2(self)) {
            if (!(ONLY_FROM(self) && ONLY_FROM(self) != WaterYNow)) {
                bool right = start_code_is_right();
                cpu.db = 0x80;
                if (right) {
                    WaterYNow = WATER_TO(self);
                    WaterSpeedTo = WATER_SPEED(self);
                    if (!OBJ_MOVEMENT(self) && ColdTime >= 0x1E) { ColdTime = 0; ColdLevel = 0x3C; }        /* the cold ends, too */
                }
            }
            free_object();
            return;
        }
    }
    LAST_X(self) = OBJ_X(kong);
    LAST_Y(self) = OBJ_Y(kong);
    leave_if_away();
}
NATIVE(0xB3C271, water_line, OBJ, 0) { water_line(); }

/* $B3C342: type $0B0: only a picture that belongs to a place */
NATIVE(0xB3C342, only_stands, OBJ, 0) { leave_if_away(); }

/* $B3C4BA: type $028: exists for one frame: lends its colours and priority to the sprites of the counters (probably: $BECB21 adds the word to theirs) */
#define CounterColors W16(0x0921)
static void lends_colors(void)
{
    CounterColors = (OBJ_ATTR(this_object()) & ~ATTR_PRIORITY) | 0x1000;
    free_object();
}
NATIVE(0xB3C4BA, lends_colors, OBJ, 0) { lends_colors(); }

/* $B38000 once more, for this half of the bank */
NATIVE(0xB3D916, leaves, OBJ, 0) { leave_if_away(); }
