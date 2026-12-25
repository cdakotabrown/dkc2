/* What belongs to the rides and the race: the thing that holds and throws the car (type $2EC), the barrels that switch these things (type $2FC), the opponents (type $158 in state 4, and their
 * drivers, type $2F0), the race itself (type $0DC) and the sign at the start (type $310): $BECBA0-$BECE8C, $BED34D-$BED790, $BEE47F-$BEEA7E. docs/enemy.md "The race" */
#include "enemy_car.h"

#define NUMBER_OF_DRIVER(o) OBJ_4E(o)           /* the opponent's place: number in the race */
#define PLACE_SHOWN      W8(0x0D5D)             /* 0 = the counter does not show it */
enum { RACE_SIGN = 0x8000, RACE_OVER = 0x4000, OPPONENT_THERE = 2, NEXT_MAY_COME = 1 };        /* RaceFlags (probably) */
enum { SCRIPTS_BANK = 0xFD };                   /* of the opponents' lists */
/* a word of a list, `lda [$32],y`: the address does not wrap at the end of the bank */
static u16 list_word(u16 list, u16 y)     { return mem16((((u32)W8(0x0034) << 16 | list) + y) & 0xFFFFFF); }

/* ---- $2EC: catches the car and throws it; in state 2 a barrier that Kongs and car run into -------------------------------- */
#define PARTNER(o)       OBJ_42(o)              /* its other half, which it makes itself */
#define CAUGHT(o)        OBJ_44(o)              /* the car; before that: the partner's script */
#define SHOTS(o)         OBJ_46(o)              /* counted when it catches: the animation waits for it (probably) */
#define THROW_SPEED(o)   OBJ_4C(o)
#define SwitchState      W16(0x0D58)            /* which of the two groups of barriers is up: 1 or 0; bit 15 = they have moved */
enum { HOLDS_CAR = 0x1000 /* OBJ_COLLIDES of a car */, HOLDER_WORKS_FROZEN = 0x0402 };

static void hold_car(u16 self)                  /* $BECC9B */
{
    ASSUME(is_object(CAUGHT(self)));
    CAR_FLAGS(CAUGHT(self)) |= CAR_HELD;
    LEVEL_Y(CAUGHT(self)) = OBJ_Y(self) + 0x10;
}
static void holder_ends(u16 self)               /* $BECCB1 */
{
    if (is_away_near()) { PARTNER(PARTNER(self)) = 0; leave_now(); }
    else run_animation();
}
static void catch_car(u16 self)                 /* $BECBE2 */
{
    load_hit_box();
    if (!strike_first(HOLDS_CAR, 0x10)) return;
    next_step(self);
    u16 car = CAUGHT(self) = OtherObject, partner = PARTNER(self);
    SHOTS(self)++;
    SHOTS(partner)++;
    play_sound(0x076E);
    if (Ghost && OBJ_X(self) >= OBJ_X(Ghost)) OBJ_MESSAGE(Ghost) |= 0x8000;      /* the ghost is behind: it gives up */
    OBJ_X(car) += OwnLeft - FoundRight;         /* in front of it */
    if (negative(OBJ_YSPEED(car))) OBJ_YSPEED(car) = 0;
    u16 speed = OBJ_XSPEED(car);
    if (negative(speed) || speed > 0x0120) speed = 0x0120;
    PUSH(car) = speed - SLOWEST(car);
    SPEED_WANTED(car) = SPEED(car) = SLOWEST(car);
    OBJ_XSPEED(car) = 0;
    LEVEL_Y(car) = OBJ_Y(self) + 0x10;
}
static void throw_car(u16 self, u16 car)        /* $BECCDD */
{
    ASSUME(is_object(car));
    SPEED(car) = SPEED_WANTED(car) = THROW_SPEED(self);
    OBJ_XSPEED(car) = THROW_SPEED(self) << 1;
    PUSH(car) = 0;
    LEVEL_Y(car) = OBJ_Y(self) + 0x10;
}
static void holder(u16 self)
{
    ASSUME(PARTNER(self) == 0 || is_object(PARTNER(self)) || step_of(self) == 0);
    switch (step_of(self)) {
    case 0:
        if (!spawn_script(CAUGHT(self))) { leave_if_away(); return; }
        PARTNER(self) = NewObject;
        next_step(self);
        /* fall through */
    case 1: catch_car(self); break;
    case 2:                                     /* the car rolls into it */
        if (OBJ_X(CAUGHT(self)) >= OBJ_X(self) && OBJ_X(CAUGHT(self)) - OBJ_X(self) >= 0x10) { SHOTS(self)++; SHOTS(PARTNER(self))++; }
        hold_car(self);
        break;
    case 3:
        next_step(self);
        next_step(PARTNER(self));
        play_sound(0x076E);
        throw_car(self, CAUGHT(self));
        /* fall through */
    case 4: {                                   /* until the car has nearly its speed */
        u16 car = CAUGHT(self), more = OBJ_XSPEED(car) - SPEED_WANTED(car);
        if (OBJ_XSPEED(car) < SPEED_WANTED(car)) more += 0x0100;
        if (more < 0x0080) next_step(self);
        hold_car(self);
        break;
    }
    case 5: break;
    NOT_A_STEP;
    }
    holder_ends(self);
}

/* $BECCF9: a barrier. OBJ_42 = when SwitchState is this it moves, OBJ_44 = how far it is up, OBJ_46 = how far it goes */
#define MOVES_WHEN(o)    OBJ_42(o)
#define OUT(o)           OBJ_44(o)
#define OUT_MAX(o)       OBJ_46(o)
static void barrier_up(u16 self)   { OBJ_Y(self) -= 4; OUT(self) += 4; }
static void barrier_down(u16 self) { OBJ_Y(self) += 4; OUT(self) -= 4; }
static void barrier(u16 self)
{
    int step = step_of(self);
    ASSUME(step < 6);
    if (step == 4) { if (OUT(self) == OUT_MAX(self)) next_step(self); else barrier_up(self); }       /* up again behind them */
    if (step >= 4) { leave_if_away(); return; }
    if (step == 0 && MOVES_WHEN(self) == SwitchState) {
        next_step(self);
        step = 1;
        if (MOVES_WHEN(self) != 1) { next_step(self); step = 2; }
    }
    if (step == 1) {
        barrier_up(self);
        if (OUT(self) == OUT_MAX(self)) { next_step(self); next_step(self); SwitchState |= 0x8000; }
    } else if (step == 2) {
        barrier_down(self);
        if (OUT(self) == 0) { next_step(self); SwitchState |= 0x8000; }
    }
    load_hit_box();
    if (strike_first(HOLDS_CAR, 0x10)) {        /* the car: it stops, the Kong is thrown out */
        play_sound(0x041A);
        u16 car = OtherObject;
        PUSH(car) = 0xFE00 - SPEED_WANTED(car);
        SPEED_WANTED(car) = OBJ_XSPEED(car) = 0;
        PUSH_TIME(car) = 0x0820;
        CAR_FLAGS(car) |= CAR_PUSHED;
        DRIVER(car) = 0;
        BOARD_X(car) = OBJ_X(car);
        if (ask_kong_action(0x21)) OBJ_STATE(self) = HOLDER_WORKS_FROZEN;
    } else if (touches_player(0x10)) {
        if (hurt_kong() != MISSED) OBJ_STATE(self) = HOLDER_WORKS_FROZEN;
    } else run_animation();
    leave_if_away();
}
/* $BECBA0 */
static void holder_or_barrier(void)
{
    u16 self = this_object();
    if ((FreezeFlags & FREEZE_THINGS) && OBJ_STATE(self) != HOLDER_WORKS_FROZEN) return;
    switch (begin_type()) {
    case 0: holder(self); break;
    case 1: if (PARTNER(self)) run_animation(); else remove_object(); break;        /* the other half: goes with the first */
    case 2: barrier(self); break;
    NOT_A_STATE;
    }
}
NATIVE(0xBECBA0, holder_or_barrier, OBJ, 0) { ASSUME(knows_terrain() && has_contact_test() && (!Ghost || is_object(Ghost))); holder_or_barrier(); }

/* ---- $2FC: the barrel that switches the barriers ------------------------------------------------------------------------------ */
/* OBJ_42/44, OBJ_4A/4C, OBJ_46/48: colours that go round (address, how), before, while and after it blinks; OBJ_4E: 1 or 0, what it switches to */
static void palette_ring(u16 colors, u16 how) { cpu.x = colors; cpu.a = how; call(0xB3A3B4); }
static void switch_blinks(u16 self)             /* $BECE4C */
{
    u16 time = --OBJ_42(self);
    if (time & 3) return;
    bool moved = negative(SwitchState);
    if (moved) OBJ_TYPE(self) = 0;              /* gone */
    if (moved || (time & 4)) palette_ring(OBJ_46(self), OBJ_48(self));
    else palette_ring(OBJ_4A(self), OBJ_4C(self));
}
static void switch_barrel(void)
{
    u16 self = this_object();
    switch (begin_type()) {
    case 0:
        SwitchState = OBJ_4E(self) ^ 0x8001;
        OBJ_STATE(self)++;
        palette_ring(OBJ_42(self), OBJ_44(self));
        run_animation();
        break;
    case 1: {
        load_hit_box();
        if (!touched_at_all(0)) { run_animation(); leave_if_away(); break; }
        OBJ_STATE(self)++;
        OBJ_42(self) = 1;
        SwitchState = OBJ_4E(self);
        u16 type = OBJ_TYPE(self);
        remove_object();                        /* its picture goes; the object stays to blink */
        OBJ_FRAME(self) = W16(self + 0x18) = OBJ_FRAME_SHOWN(self) = 0;
        OBJ_TYPE(self) = type;
        spawn_shared(0x68);
        spawn_shared(0x6A);
        play_sound(OBJ_4E(self) ? 0x0461 : 0x0462);
        switch_blinks(self);
        break;
    }
    case 2: switch_blinks(self); break;
    NOT_A_STATE;
    }
}
NATIVE(0xBECDE2, switch_barrel, OBJ, 0) { ASSUME(has_contact_test()); switch_barrel(); }

/* ---- an opponent's car ------------------------------------------------------------------------------------------------------------- */
/* $BED425: the Kongs have passed it, or it has fallen: it does not count any more */
static void lose_place(u16 self)
{
    if (RaceFlags & RACE_OVER) return;
    if (OpponentsAhead <= NUMBER_OF_DRIVER(DRIVER(self))) return;
    NUMBER_OF_DRIVER(DRIVER(self)) = OpponentsAhead;
    RacePlace--;
    RaceFlags |= RACE_SIGN | OPPONENT_THERE | NEXT_MAY_COME;
}
NATIVE(0xBED425, lose_place, RTS, X | Y) { ASSUME(is_object(DRIVER(this_object()))); lose_place(CurObject); }

/* $BED3CB: once it was behind the Kongs it goes a pixel per frame slower than they do */
static void race_tactics(u16 self)
{
    if (!KongCar || negative(HEIGHT(KongCar))) return;
    u16 driver = DRIVER(self);
    if (!NUMBER_OF_DRIVER(driver)) return;
    if (OpponentsAhead >= NUMBER_OF_DRIVER(driver)) {
        u16 falls = 0;
        if (negative(HEIGHT(self))) {           /* no ground under it for 30 frames: out */
            falls = OBJ_4C(driver) + 1;
            if (falls >= 30) { lose_place(self); falls = 30; }
        }
        OBJ_4C(driver) = falls;
        if (OBJ_X(self) >= OBJ_X(KongCar)) return;
        lose_place(self);
    }
    u16 speed = OBJ_XSPEED(KongCar) - 0x0100;
    SLOWEST(self) = FASTEST(self) = SPEED(self) = speed;
    PUSH(self) = 0;
}

/* thrown off the track, and the prize for it */
static void opponent_out(u16 self)              /* $BED511 */
{
    u16 driver = DRIVER(self);
    OBJ_42(driver) = 0;
    OBJ_STATE(driver)++;
    lose_place(self);
    OBJ_CONSTANTS(self) = OBJ_CONSTANTS(driver);
    DRIVER(self) = 0;
    OBJ_STATE(self) = 0x0200 | CAR_OF_OPPONENT;
    OBJ_MOVEMENT(self) = 4;
    TILT_TIME(self) = 4;
    bool fast = OBJ_XSPEED(self) >= 0x0500;
    u16 speed = fast ? 0x0500 : OBJ_XSPEED(self);
    OBJ_XSPEED(self) = SPEED_WANTED(self) = speed;
    PUSH(self) = 0;
    u16 up = ~speed - 0x0300 - !fast;
    OBJ_YSPEED(self) = up < 0xFB00 ? up : 0xFB00;
    if (OpponentsAhead) leave_prize(rom8(0xFDD3AC + OpponentsAhead));
    forget_place();
}
/* $BED569: both change their speeds; a third of a second later they have forgotten it (probably) */
static void bump(u16 self, u16 car)
{
    flash();
    u16 more = OBJ_XSPEED(car) - OBJ_XSPEED(self);
    if (more < 0x0200) more = 0x0200;
    u16 less = Tmp32 = (more >> 2) - more;
    if (step_of(self) == 0 && (OBJ_CONTACT(self) & NOT_IN_AIR)) {
        OBJ_CONTACT(self) ^= NOT_IN_AIR;
        OBJ_YSPEED(self) = less << 1;
        CAR_FLAGS(self) |= CAR_THROWN;
        next_step(self);
    }
    PUSH(self) -= less;
    PUSH_TIME(self) = 0x1E08;
    CAR_FLAGS(self) |= CAR_PUSHED;
    u16 speed = Tmp34 = OBJ_XSPEED(self);
    OBJ_XSPEED(self) = OBJ_XSPEED(car);
    PUSH(car) += less;
    u16 sum = Tmp32 = PUSH(car) + SPEED(car);
    if (negative(sum - SLOWEST(car))) { PUSH(car) = sum - SLOWEST(car); SPEED(car) = SLOWEST(car); }
    PUSH_TIME(car) = 0x1E08;
    CAR_FLAGS(car) |= CAR_PUSHED;
    OBJ_XSPEED(car) = speed;
    play_sound(0x0702);
    leave_prize(0x19);
}
/* $BED44C: the Kongs' car runs into it. true = nothing more to do for this frame */
static bool rammed(u16 self)
{
    if (!KongCar || !touches_this_object(KongCar)) return false;
    u16 car = OtherObject;
    if (!negative(OBJ_YSPEED(car)) && !(OBJ_CONTACT(car) & 1)) {        /* it comes from above */
        if ((u16)(OBJ_Y(car) - 0x10) >= OBJ_Y(self)) return false;
        OBJ_YSPEED(car) = 0xF900;
        if (TILT_WANTED(car) < 0x0E) TILT_WANTED(car) = 0x0E;
        OBJ_XSPEED(self) = 0x0200;
        opponent_out(self);
        return true;
    }
    if (RaceFlags & RACE_OVER) {
        SLOWEST(self) = FASTEST(self) = SPEED(self) = OBJ_XSPEED(self) = OBJ_XSPEED(car) + 0x0100;
        return false;
    }
    if (OBJ_X(car) < OBJ_X(self)) {
        u16 speed = OBJ_XSPEED(self);
        if (negative(speed) || speed < 0x0100) speed = 0x0100;
        if (speed > 0x0800) speed = 0x0800;
        Scratch5E = (u16)(0x1800 - speed) >> 2;
        u16 faster = OBJ_XSPEED(car) - OBJ_XSPEED(self);
        if (negative(faster)) return false;
        if ((u16)(faster << 1) < Scratch5E) { bump(self, car); return true; }
        flash();
        OBJ_XSPEED(self) = (u16)(OBJ_XSPEED(car) + OBJ_XSPEED(self)) >> 1;
        LEVEL_Y(car) = OBJ_Y(car);
        OBJ_XSPEED(car) = SPEED_WANTED(car) = SPEED(car) = OBJ_XSPEED(car) - 0x0100;
        PUSH(car) = 0xFE80;
        PUSH_TIME(car) = 0x0810;
        CAR_FLAGS(car) |= CAR_PUSHED;
    }
    opponent_out(self);
    return true;
}
NATIVE(0xBED44C, rammed, RTS, C) { ASSUME((!KongCar || is_object(KongCar)) && is_object(DRIVER(this_object()))); cpu.c = rammed(CurObject); }

/* $BED6A9: its list: x, flags, values. Which flag has which value: see the code */
static void read_opponent_script(u16 self)
{
    if (RACE_WAITS && !(FrameCounter & 0x7F)) CAR_FLAGS(self) |= 0x0100;
    if (NEXT_X(self) < OBJ_X(self)) return;
    u16 at = Tmp32 = SCRIPT(self);
    Tmp34 = LevelNumber == 0x0F ? SCRIPTS_BANK : ConstantsBank;
    if (list_word(at, 0) >= NEXT_X(self)) return;
    u16 flags = list_word(at, 2), value = list_word(at, 4);
    if (flags & 0x0800) {                       /* faster or slower at once; 0 = back */
        EXTRA(self) = value ? value + EXTRA(self) : 0;
        SCRIPT(self) += 6;
    } else if (flags & 0x0080) {                /* its driver has something to do */
        CAR_FLAGS(self) ^= flags;
        OBJ_GROUND(DRIVER(self)) = value;
        OBJ_X_FRACTION(DRIVER(self)) = list_word(at, 0) + 0x0200;
        SCRIPT(self) += 6;
    } else if (flags & 0x0040) {                /* a new speed, reached with a push */
        SPEED(self) = value;
        LEVEL_Y(self) = OBJ_Y(self);
        PUSH(self) = OBJ_XSPEED(self) - SPEED(self);
        PUSH_TIME(self) = list_word(at, 6);
        CAR_FLAGS(self) |= CAR_PUSHED;
        SCRIPT(self) += 8;
    } else if (flags & 0x0020) SCRIPT(self) = value;        /* goes on elsewhere */
    else { CAR_FLAGS(self) ^= flags; SCRIPT(self) += 4; }
}
NATIVE(0xBED6A9, read_opponent_script, RTS, 0) { ASSUME(is_object(DRIVER(this_object()))); read_opponent_script(CurObject); }

/* $BED74E: a car that begins in the middle of the track: the next change of its speed from there on */
static void find_in_script(u16 self)
{
    u16 at = Tmp32 = SCRIPT(self);
    Tmp34 = SCRIPTS_BANK;
    u16 y = 0;
    while (list_word(at, y) < OBJ_X(self)) {
        u16 flags = list_word(at, y + 2);
        ASSUME(y < 0x4000);                     /* the list has an end behind the track */
        y += flags & 0x08E0 ? flags & 0x0040 ? 8 : 6 : 4;
    }
    SPEED(self) = list_word(at, y + 4);
    LEVEL_Y(self) = OBJ_Y(self);
    OBJ_XSPEED(self) = OBJ_Y(self);             /* a bug: meant is SPEED (probably). It starts with its y as speed, which car_speed() soon corrects */
    PUSH(self) = 0;
    SCRIPT(self) += y + 8;
}

/* the speed asked for by read_opponent_script() stays until it says otherwise */
static void keep_extra(u16 self, void (*step)(void)) { u16 extra = EXTRA(self); step(); EXTRA(self) = extra; }
static void slowly(void) { car_speed(5); }

/* $BED604: gives up behind the picture, if the Kongs have passed it (or with CAR_LEAVES) */
static void opponent_ends(u16 self)
{
    if (!(CAR_FLAGS(self) & CAR_LEAVES) && (!RacePlace || OpponentsAhead >= NUMBER_OF_DRIVER(DRIVER(self)))) return;
    if (!is_away_near()) return;
    OBJ_42(DRIVER(self)) = 0;
    leave_now();
    RaceFlags &= ~OPPONENT_THERE;
}
/* $BED34D */
void opponent_drives(u16 step)
{
    u16 self = this_object();
    if (step == 2) {                            /* thrown off: falls and turns over */
        run_movement();
        if (!negative(OBJ_YSPEED(self)) && negative(--TILT_TIME(self))) {
            TILT_TIME(self) = 2;
            ASSUME(TILT(self) < 0x4000);        /* 0-18 */
            if (TILT(self)) { OBJ_FRAME(self) = TILT(self) * 4 + 0x14A0; TILT(self)--; }
        }
        remove_if_away();
        return;
    }
    ASSUME(step < 2 && is_object(DRIVER(self)));
    read_opponent_script(self);
    if (!rammed(self)) {
        if (step == 0) {
            keep_extra(self, car_physics);
            roll_car();
        } else {                                /* in the air */
            if (!negative(OBJ_YSPEED(self))) keep_extra(self, slowly);
            car_gravity(negative(OBJ_YSPEED(self)) && (CAR_FLAGS(self) & (CAR_THROWN | CAR_LIGHT)) ? 2 : 4);
            if (roll_car()) {
                OBJ_STEP(self)--;
                CAR_FLAGS(self) &= ~CAR_THROWN;
                sound_near(0x0664);
            }
        }
        race_tactics(self);
        tilt_car();
        seat_riders();
        if (step == 0 && (CAR_FLAGS(self) & CAR_JUMP) && lift_off(self)) {
            if (TILT_WANTED(self) < 0x0E) TILT_WANTED(self) = 0x0E;
            CAR_FLAGS(self) &= ~CAR_JUMP;
            sound_near(0x066A);
        }
        make_sparks();
    }
    opponent_ends(self);
}

/* ---- $2F0: an opponent's driver: holds things and throws them ------------------------------------------------------------------------ */
#define HELD(o)          OBJ_CONTACT(o)         /* object in its hand, 0 = none */
#define NEXT_THROW(o)    OBJ_GROUND(o)          /* address of what it throws next: script, speeds, place of the hand ...; 0 = nothing */
static u16 throw_word(u16 offset) { ASSUME(Constants < 0xFF00); return mem16((u32)(ConstantsBank & 0xFF) << 16 | (u16)(Constants + offset)); }

/* $BEE680: the flags of the animation are kept (they are used for something else) */
static void animate_only(void)
{
    u16 self = this_object(), flags = OBJ_ANIM_FLAGS(self);
    run_animation();
    OBJ_ANIM_FLAGS(self) = flags;
}
NATIVE(0xBEE680, animate_only, RTL, X) { animate_only(); cpu.x = CurObject; }

/* $BEE61C: puts the thing into the hand, by the picture shown */
static void hold_thing(u16 self)
{
    cpu.db = 0xBE;
    Constants = NEXT_THROW(self);
    Tmp34 = throw_word(6);
    u16 i = OBJ_FRAME(self) - 0x2B68;
    if (i >= 0x7D) return;
    u16 thing = other_object(HELD(self));
    Tmp32 = low_byte(Tmp34) - rom16(0xBEE664 + i);
    OBJ_Y(thing) = high_byte(Tmp34) - rom16(0xBEE666 + i) + OBJ_Y(self);
    OBJ_X(thing) = OBJ_X(self) + forward(self, Tmp32);
}
/* $BEE5B8: the driver keeps what the new thing would do by itself, and gives it what it does in the hand */
static void take_thing(u16 self, u16 thing)
{
    HELD(self) = thing;
    OBJ_PLACE(thing) = self;
    OBJ_AWAY_TIME(thing) = 0x3C3C;
    OBJ_MESSAGE(thing) = 0;
    OBJ_LAYER(thing) = OBJ_LAYER(self) - 1;
    OBJ_0C(self) = OBJ_X_FRACTION(thing);
    OBJ_GROUND_BELOW(self) = OBJ_XSPEED(thing);
    OBJ_ANIM_FLAGS(self) = OBJ_Y_FRACTION(thing);
    OBJ_PARAMETER(self) = OBJ_YSPEED(thing);
    OBJ_VISIBLE(self) = OBJ_MOVEMENT_STEP(thing);
    OBJ_MOVEMENT(thing) = low_byte(OBJ_MOVEMENT(thing)) << 8 | low_byte(throw_word(8)) | 0x80;
    OBJ_STATE(thing) |= 0x80;                   /* the general state "is held" ($B3D249) */
    OBJ_ANIM_FLAGS(thing) = low_byte(throw_word(9));
    HELD(thing) = throw_word(10);
    OBJ_XSPEED(thing) = throw_word(2);
    OBJ_YSPEED(thing) = throw_word(4);
}
static void let_go(u16 thing) { OBJ_MOVEMENT(thing) &= 0xFF7F; }
/* $BEE4C6: its car is lost */
static void driver_falls(u16 self)
{
    OBJ_MOVEMENT(self) = 4;
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = 0x0100;
    OBJ_YSPEED(self) = 0xF900;
    OBJ_Y(self) -= 0x18;
    cpu.a = 0x01B0; call(0xB3A623);             /* start_defeat() of area objects, by jsl */
    OBJ_STATE(self) = 2;
}
static void driver(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    u16 state = low_byte(OBJ_STATE(self)), car = OBJ_42(self);
    ASSUME(state < 3 && other_object(HELD(self)) == HELD(self) && (!car || is_object(car)));
    if (state == 2) {
        run_movement();
        run_animation();
        if (remove_if_away()) RaceFlags &= ~OPPONENT_THERE;
        return;
    }
    switch (step_of(self)) {
    case 0:
        if (state == 1) { driver_falls(self); break; }
        if (!car) { remove_object(); break; }
        run_animation();
        if (!step_of(self)) break;              /* the animation has not begun to reach for something */
        if (!spawn(0xE8)) break;
        OBJ_XSPEED(NewObject) = OBJ_XTARGET(NewObject) = OBJ_XSPEED(car);
        /* fall through */
    case 1:
        if (!OBJ_42(self)) { W8(self + 0x2E) = 0; break; }
        Constants = NEXT_THROW(self);
        if (!spawn_script(throw_word(0))) break;
        take_thing(self, NewObject);
        Constants = OBJ_CONSTANTS(self);
        next_step(self);
        hold_thing(self);
        animate_only();
        break;
    case 2:
        if (car) { animate_only(); hold_thing(self); break; }
        if (HELD(self)) { let_go(HELD(self)); HELD(HELD(self)) = 0; }
        driver_falls(self);
        break;
    case 3:                                     /* thrown */
        NEXT_THROW(self) = 0;
        next_step(self);
        if (HELD(self)) { let_go(HELD(self)); if (!negative(W16(HELD(self) + 0x3F))) HELD(HELD(self)) = 0; }
        /* fall through */
    case 4:
        if (HELD(self)) { animate_only(); break; }
        W8(self + 0x2F) = 0;
        run_animation();
        break;
    NOT_A_STEP;
    }
}
NATIVE(0xBEE47F, driver, OBJ, 0) { ASSUME(knows_terrain() && CONSTANTS_IN_ROM); driver(); }

/* $BEE691: something jumps out of a car that was hit: a content as in a barrel */
void leave_prize(u16 number)
{
    if (number == 0x11 && call_carry(0xBB8135)) number = 0x1A;       /* this_coin_is_found(): something else */
    cpu.a = number; cpu.z = 0; call(0xB39DB0);  /* allowed_content(); it looks at the zero flag first */
    number = cpu.a;
    ASSUME(number < 0x40);
    if (!spawn_script(rom16(0xFF18CE + 2 * number))) return;
    u16 self = this_object(), prize = NewObject;
    OBJ_42(prize) = number;
    OBJ_MOVEMENT(prize) = 0x1C;                 /* flies along with the Kong */
    OBJ_STATE(prize) = 3;
    OBJ_X(prize) = OBJ_X(self);
    OBJ_Y(prize) = OBJ_Y(self);
    OBJ_YSPEED(prize) = 0xFA00;
    OBJ_48(prize) = 0x26;
    OBJ_4C(prize) = 0x50;
    OBJ_4E(prize) = 0x2000;
}
NATIVE(0xBEE691, leave_prize, RTS, 0) { ASSUME(cpu.a < 0x40); leave_prize(cpu.a); }

/* ---- $0DC: the race ------------------------------------------------------------------------------------------------------------------------ */
#define RACE_TIME(o)     OBJ_42(o)              /* frames */
#define SIGN_NUMBER(o)   OBJ_4C(o)              /* the place that was shown last */
#define SIGN(o)          OBJ_4E(o)              /* the sign, and the sign's OBJ_4E is this object */

/* $BEE7ED: shows the place on a sign; false = no room now */
static bool show_place(u16 self)
{
    if (W8(0x092E)) return false;
    if (other_object(SIGN(self))) W8(SIGN(self) + 0x2F) = 0;       /* there is one: from the beginning */
    else {
        if (!spawn(0xF2)) return false;
        SIGN(NewObject) = self;
        SIGN(self) = NewObject;
    }
    SIGN_NUMBER(self) = OpponentsAhead;
    return true;
}
/* $BEE827: the next opponent, at the next of its places that lies behind the picture's right edge and whose time has come */
static bool next_opponent(u16 self)
{
    if (OpponentsAhead < 2) return false;
    OBJ_X(self) = (OpponentsAhead - 2) * 8 + 0xD365;        /* a table: list of places, list for the track, slowest and fastest speed */
    Tmp34 = SCRIPTS_BANK;
    u16 places = Tmp32 = list_word(OBJ_X(self), 0);
    u16 at = 0;
    for (;; at += 6) {
        if (at || RACE_TIME(self)) {            /* at the start: the first, wherever it is */
            u16 x = list_word(places, at);
            if (negative(x)) return false;      /* the end */
            if (x < CameraX || x - CameraX < 0x0100) continue;
            if (x - CameraX >= 0x0120) return false;
        }
        if (RACE_TIME(self) < list_word(places, at + 4)) break;
    }
    if (!spawn_script(OBJ_ANIMATION(self))) { Tmp32 = places; Tmp34 = SCRIPTS_BANK; return false; }
    u16 car = NewObject;
    Tmp34 = SCRIPTS_BANK;
    OBJ_X(car) = list_word(places, at);
    OBJ_Y(car) = list_word(places, at + 2);
    u16 numbers = OBJ_X(self);
    FASTEST(car) = list_word(numbers, 6);
    SLOWEST(car) = list_word(numbers, 4);
    SCRIPT(car) = list_word(numbers, 2);
    find_in_script(car);
    return true;
}
/* $BEE7A3: after 5 seconds the Kongs' car gets faster by itself, up to 2 pixels per frame. If it rolls back it is out of the race */
static void help_kongs(u16 self)
{
    u16 car = other_object(KongCar);
    if (!negative(SLOWEST(car)) && SLOWEST(car) >= 0x0200) return;
    if (negative(SPEED_WANTED(car))) {
        SLOWEST(car) = 0xFC00;
        FASTEST(car) = 0xFF00;
        CAR_FLAGS(car) |= CAR_PUSHED;
        PUSH_TIME(car) = 0;
        return;
    }
    if (RACE_TIME(self) < 300) return;
    u16 speed = SLOWEST(car) + 4;
    SLOWEST(car) = !negative(speed) && speed >= 0x0200 ? 0x0200 : speed;
}
static void race(void)
{
    u16 self = this_object();
    switch (OBJ_STATE(self)) {                  /* until state 1 has made the sign, SIGN is what the object before it in this block has left */
    case 0:                                     /* OBJ_44 = how many */
        RacePlace = OBJ_44(self) | 0x80;
        if (next_opponent(self)) OBJ_STATE(self)++;
        break;
    case 1:
        if (!KongCar || !spawn(0xF4)) break;
        SIGN(NewObject) = self;
        SIGN(self) = NewObject;
        OBJ_STATE(self)++;
        RaceFlags |= RACE_SIGN;
        break;
    case 2:                                     /* the sign counts down */
        if (SIGN(self)) break;
        OBJ_STATE(self)++;
        RacePlace &= ~0x80;
        show_place(self);
        break;
    case 3:
        if (CameraX >= 0x5C80) {                /* the finish */
            RaceFlags |= RACE_SIGN;
            if (show_place(self)) { OBJ_STATE(self)++; RaceFlags |= RACE_OVER; break; }
        }
        RACE_TIME(self)++;
        help_kongs(self);
        if (OpponentsAhead != SIGN_NUMBER(self) && show_place(self)) play_sound(0x0763);
        if ((RaceFlags & (OPPONENT_THERE | NEXT_MAY_COME)) == NEXT_MAY_COME && next_opponent(self)) RaceFlags &= ~NEXT_MAY_COME;
        break;
    case 4: break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEE6EB, race, OBJ, 0) { race(); }

/* ---- $310: the lights at the start, and the place shown on a sign ----------------------------------------------------------------------------- */
#define SIGN_TIME(o)     OBJ_42(o)
#define PALETTES         0xFD5FEE               /* addresses of the palettes by their number */
static void lights(u16 self)
{
    int step = step_of(self);
    switch (step) {
    case 5: FreezeFlags |= 3;                   /* 5-9: the same, but everybody waits for it */
        /* fall through */
    case 0:
        OBJ_44(self) = rom16(PALETTES + (u16)(OBJ_44(self) << 1));
        next_step(self);
        /* fall through */
    case 1: case 6: {                           /* comes down */
        u16 y = OBJ_Y(self) + 4;
        if (!negative(y) && y >= 0x40) { y = 0x40; next_step(self); }
        OBJ_Y(self) = y;
        break;
    }
    case 2: if (!KongCar) break;
        /* fall through */
    case 7:                                     /* one light after the other: the next palette. OBJ_46 = how many */
        SIGN_TIME(self) -= 0x0100;
        if (!negative(SIGN_TIME(self))) break;
        W8(self + 0x43) = low_byte(SIGN_TIME(self));
        if (negative(--OBJ_46(self))) { next_step(self); break; }
        OBJ_44(self) += 0x1E;
        set_palette(self, OBJ_44(self));
        if (OBJ_46(self)) { play_sound(0x066B); break; }
        if (SIGN(self)) SIGN(SIGN(self)) = 0;   /* go */
        FreezeFlags &= ~3;
        next_step(self);
        play_sound(0x066C);
        break;
    case 3: case 8: {
        bool over = SIGN_TIME(self) < 0x0100;
        SIGN_TIME(self) -= 0x0100;
        if (!over) break;
        next_step(self);
        if (OBJ_STATE(self) != 0x0400) { cpu.a = 5; call(0xB58018); }       /* change_song_part() */
        break;
    }
    case 4: case 9:                             /* goes up */
        OBJ_Y(self) -= 6;
        if (negative(OBJ_Y(self)) && OBJ_Y(self) < 0xFFF8) remove_object();
        break;
    NOT_A_STEP;
    }
}
static void show_sign(u16 self) { OBJ_VISIBLE(self) = 0x8000; PLACE_SHOWN = W8(0x0D5C); }
static void hide_sign(u16 self) { OBJ_VISIBLE(self) = HIDDEN; PLACE_SHOWN = 0; }
static bool sign_blinks_out(u16 self) { return (SIGN_TIME(self) & 0x1F) >= 0x14; }
static void set_own_palette(u16 self, u16 address) { cpu.x = self; cpu.a = address; call(0xBB8AE4); }
static void sign(u16 self)
{
    switch (step_of(self)) {
    case 0:
        SIGN_TIME(self) = OBJ_44(self);
        next_step(self);
        /* fall through */
    case 1:
        hide_sign(self);
        if (negative(--SIGN_TIME(self))) {
            remove_object();
            RaceFlags &= ~RACE_SIGN;
            SIGN(SIGN(self)) = 0;
        } else if (!sign_blinks_out(self)) show_sign(self);
        break;
    case 2: show_sign(self); break;
    case 3:                                     /* the palette of the counters gets other colours while it is there */
        cpu.a = 0x6574;
        call(0xBB8A65);                         /* use_palette_far() */
        W16(0x0B74 + cpu.x)--;
        set_bits(self + 0x12, ATTR_PALETTE, cpu.a);
        set_own_palette(self, rom16(PALETTES + (u16)(OBJ_46(self) << 1)));
        OBJ_VISIBLE(self) = 0x8000;
        next_step(self);
        SIGN_TIME(self) = OBJ_44(self);
        break;
    case 4:                                     /* until its time is over or the Kong is behind OBJ_4E */
        hide_sign(self);
        if ((OBJ_Y(self) < 0x01FF && OBJ_X(active_kong()) >= SIGN(self)) || negative(--SIGN_TIME(self))) {
            W16(0x0B74 + (W8(self + 0x13) & 0x0E))++;
            set_own_palette(self, 0x6574);
            remove_object();
        } else if (!sign_blinks_out(self)) show_sign(self);
        break;
    NOT_A_STEP;
    }
}
static void lights_or_sign(void)
{
    u16 self = this_object(), state = low_byte(OBJ_STATE(self));
    ASSUME(state < 2);
    ASSUME((state && step_of(self) >= 3) || SIGN(self) == 0 || is_object(SIGN(self)));      /* from step 3 on it is a place */
    if (state) sign(self); else lights(self);
}
NATIVE(0xBEE8BD, lights_or_sign, OBJ, 0) { lights_or_sign(); }
