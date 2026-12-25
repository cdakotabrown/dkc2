/* Things to collect: bananas, balloons, the barrels of the ghost's stage and of the cars. $B3C345-$B3C4B9, $B3D7F8-$B3D915. docs/things.md */
#include "things.h"

#define Bananas        W16(0x08BC)              /* decimal */
#define FrameCount     W16(0x002A)

/* as the processor does it: the bunch has the amount $0A, one digit too large, and that gives 10 all the same */
static u16 decimal_plus(u16 a, u16 b)
{
    u16 result = 0;
    int carry = 0;
    for (int shift = 0; shift < 16; shift += 4) {
        int d = (a >> shift & 15) + (b >> shift & 15) + carry;
        if (d > 9) d += 6;
        carry = d > 15;
        result |= (d & 15) << shift;
    }
    return result;
}
static u16 decimal_less_one(u16 v)
{
    for (int shift = 0; shift < 16; shift += 4) {
        if (v >> shift & 15) return v - (1 << shift);
        v |= 9 << shift;
    }
    return v;                                   /* 0 - 1 = 9999 */
}

static void toggle_shown(u16 self) { OBJ_VISIBLE(self) = (OBJ_VISIBLE(self) & HIDDEN) ^ HIDDEN; }

/* ---- type $170: a bunch of bananas -------------------------------------------------------------------------------------------- */
#define AMOUNT(o)      OBJ_4E(o)                /* decimal, but $0A for ten */
#define LIFETIME(o)    OBJ_50(o)

/* $B3C345: 0 hangs in the level, 2 and 3 have been thrown out of something: fall, then lie for a time */
static void bananas(void)
{
    enum { WAITS = 0, COUNTS = 1, FALLS = 2, LIES = 3 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case COUNTS:                                /* every 4th frame one flies to the counter */
        if (!(FrameCount & 3)) {
            cpu.x = 0xF8F8;                     /* a place 8 pixels to the left and above (probably) */
            call(0xB5F94C);
            toggle_shown(self);
            AMOUNT(self) = decimal_less_one(AMOUNT(self));
            if (!AMOUNT(self)) { remove_object(); return; }
        }
        run_animation();
        return;
    case FALLS:
        run_movement();
        if (!(OBJ_MOVEMENT(CurObject) & 0xFF00)) OBJ_STATE(CurObject)++;        /* the program has counted its steps back: it lies */
        run_animation();
        return;
    case LIES:
        if (negative(--LIFETIME(self))) { remove_object(); return; }
        if (LIFETIME(self) < 0x78 && !(LIFETIME(self) & (LIFETIME(self) < 0x3C ? 3 : 7))) toggle_shown(self);     /* blinks, then faster */
        break;
    case WAITS: break;
    NOT_A_STATE;
    }
    run_animation();
    load_hit_box();
    if (is_touched_with(0x1529)) {
        OBJ_STATE(self) = COUNTS;
        Bananas = decimal_plus(Bananas, AMOUNT(self));
        call(0xBEC689);                         /* the counter is shown for a while */
    } else if (state == WAITS) leave_if_away();
}
NATIVE(0xB3C345, bananas, OBJ, 0) { bananas(); }

/* ---- type $178: a balloon: OBJ_42 lives --------------------------------------------------------------------------------------------- */
/* $B3C403: state 1 = only once in the level */
static void life_balloon(void)
{
    enum { FLOATS = 0, FLOATS_ONCE = 1, TO_COUNTER = 2, THROWN_OUT = 3 };
    enum { MOVE_FLOAT = 0x0C, STANDS_STILL = 0x8000 /* the word is a time otherwise (probably) */, ONCE = 0x10, SOUND_BALLOON = 0x072C };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case FLOATS_ONCE:
        if (Collected & ONCE) { remove_object(); return; }
        /* fall through */
    case FLOATS:
        if (state == FLOATS && (FreezeFlags & 4)) return;
        load_hit_box();
        if (is_touched()) {
            if (state == FLOATS_ONCE) Collected |= ONCE;
            play_sound(SOUND_BALLOON);
            cpu.x = CurObject;
            cpu.a = OBJ_42(CurObject);
            call(0xBEC64C);                     /* lives */
            OBJ_STATE(self) = TO_COUNTER;
            cpu.a = 0x28D4;                     /* where on the screen */
            call(0xBEC5BC);
            run_animation();
            return;
        }
        run_animation();
        if (OBJ_X_FRACTION(self) == STANDS_STILL) { leave_if_away(); return; }
        run_movement();
        if ((OBJ_MOVEMENT(CurObject) & 0xFF) != MOVE_FLOAT && forget_if_away()) BalloonCount--;
        return;
    case TO_COUNTER:
        call(0xBEC5FA);                         /* one step on its way */
        if (!cpu.n) { run_animation(); return; }
        cpu.a = OBJ_42(CurObject);
        call(0xBEC63E);
        remove_object();
        BalloonCount--;
        return;
    case THROWN_OUT:
        run_movement();
        if (!negative(OBJ_YSPEED(self))) {
            OBJ_MOVEMENT(self) = 0x0F00 | MOVE_FLOAT;
            OBJ_STATE(self) = FLOATS;
        }
        run_animation();
        return;
    NOT_A_STATE;
    }
}
NATIVE(0xB3C403, life_balloon, OBJ, 0) { life_balloon(); }

/* ---- type $2F8: barrels that change a time or a speed ---------------------------------------------------------------------------------- */
/* $B3D907, $B3D901 */
static void break_shared_pieces(void) { spawn_shared(0x68); spawn_shared(0x6A); }
NATIVE(0xB3D907, break_shared_pieces, RTS, 0) { break_shared_pieces(); }

#define GIVES(o)        OBJ_42(o)
enum { SOUND_MORE = 0x0461, SOUND_LESS = 0x0462 };
/* of the ghost: */
#define GHOST_LEAD(o)   OBJ_ANIMATION(o)        /* what the barrels still to come hold; the word is no animation there */
#define GHOST_CAR(o)    OBJ_LAYER(o)            /* the object the Kongs ride in (probably) */
#define GHOST_CLOCK(o)  OBJ_VISIBLE(o)          /* object with the time: +$42 to add, +$44 to take away */

/* $B3D801, state 0: + or - on the clock in the ghost's stage. Bit 15 of the state: it is behind the car, nobody can hit it any more */
/* before the ghost is there GhostObject is 0: then all this reads and writes low memory, as in the original */
static void clock_barrel(u16 self)
{
    ASSUME(GhostObject == 0 || is_object(GhostObject));
    load_hit_box();
    if (!strike(0x1000, 0x10)) {
        self = CurObject;
        if (!negative(GIVES(self) | OBJ_STATE(self))) {
            u16 car = GHOST_CAR(GhostObject);
            /* without a ghost this "car" is any number, and the original reads there in bank $B3 */
            if ((u16)(mem16(0xB30000 + car + 6) - 0x20) >= OBJ_X(self)) {
                OBJ_STATE(self) |= 0x8000;
                GHOST_LEAD(GhostObject) += GIVES(self);
            }
        }
        run_animation();
        leave_if_away();
        return;
    }
    self = CurObject;
    u16 clock = GHOST_CLOCK(GhostObject);
    ASSUME(clock < 0x1F00);
    if (clock) {
        if (negative(GIVES(self))) {
            OBJ_44(clock) += GIVES(self);
            GHOST_LEAD(GhostObject) -= GIVES(self);
            play_sound(SOUND_LESS);
        } else {
            OBJ_42(clock) += GIVES(self);
            play_sound(SOUND_MORE);
        }
    }
    remove_object();
    break_shared_pieces();
}

/* $B3D7F8 */
static void numbers_barrel(void)
{
    enum { CLOCK = 0, FASTER = 1, SETS_SPEED = 2 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object(), car = KongCarrier;
    if (state == CLOCK) { clock_barrel(self); return; }
    ASSUME(state <= SETS_SPEED);
    load_hit_box();
    if (!is_touched()) { run_animation(); leave_if_away(); return; }
    ASSUME(is_object(car));                     /* stands only in levels with a car */
    if (state == FASTER) {
        OBJ_YTARGET(car) += GIVES(self);
        OBJ_XTARGET(car) += GIVES(self);
        play_sound(SOUND_LESS);
    } else {
        if (OBJ_4E(self)) W16(0x0AEC) = negate(W16(0x0AEC));            /* the camera runs ahead on the other side */
        OBJ_22(car) = OBJ_YTARGET(car) = GIVES(self);
        OBJ_28(car) = OBJ_44(self);
        if (OBJ_44(self)) OBJ_YTARGET(car) = OBJ_44(self);
        OBJ_VISIBLE(car) = OBJ_Y(self);
        OBJ_XTARGET(car) = OBJ_XSPEED(car) = OBJ_XPUSH(car) = 0;
    }
    remove_object();
    break_shared_pieces();
}
NATIVE(0xB3D7F8, numbers_barrel, OBJ, 0) { numbers_barrel(); }
