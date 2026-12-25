/* Enemies in the water: types $1F8, $20C, $210, $21C, $234. $B3B2F0-$B3BBAE. docs/objects.md */
#include "objects.h"

#define STEP(o)      W16((o) + 0x2F)            /* second byte of OBJ_STATE; the original counts it as a word, and so it is done here */
#define OBJ_0E(o)    OBJ_GROUND_BELOW(o)       /* fish have no use for the ground */
#define ColdTime     W16(0x0915)                /* frames until the water is liquid again (area scene) */
#define AIM_X(o)     OBJ_4E(o)                  /* the place it goes for */
#define AIM_Y(o)     OBJ_50(o)
#define COUNT(o)     OBJ_4E(o)                  /* frames; the same word */
enum { MOVE_STRAIGHT = 0x0F, MOVE_SLOWS_DOWN = 8, MOVE_1D = 0x1D };     /* movement programs; what $1D does is open */
enum { STRIKES = 0x0118 };                      /* weapons and thrown things that an enemy feels */
enum { ANIM_TURNS = 0x0177 };

/* struck by a weapon, or touched by a Kong who can do that. */
static bool touched(u16 how)
{
    if (was_struck(STRIKES)) return true;
    load_hit_box();
    return kong_contact(how);
}
static bool beaten_by(u16 how) { return touched(how) && HitResult == HIT_BEATEN; }

/* $B3B887: keeps a fish below the surface. OBJ_44 is the y it wants to be at */
#define WANTED_Y(o) OBJ_44(o)
static void stay_under_water(void)
{
    u16 self = this_object(), highest = WaterY + 0x18;
    Tmp32 = highest;
    if (highest >= WANTED_Y(self)) {            /* the water has gone down: all of it moves with the surface */
        u16 moved = highest - WANTED_Y(self);
        WANTED_Y(self) = highest;
        if (highest >= OBJ_Y(self)) OBJ_Y(self) += moved;
    } else {                                    /* has come up: back to where the level's list has it */
        call(0xBB8BE9);
        u16 y = Tmp32 >= W16(0x74) ? Tmp32 : W16(0x74);
        if (y < WANTED_Y(self)) WANTED_Y(self) = y;
    }
    u16 surface = WaterY + 0x14;
    if (surface >= OBJ_Y(self)) OBJ_Y(self) = surface;
}
NATIVE(0xB3B887, stay_under_water, RTS, 0) { ASSUME(OBJ_PLACE(this_object()) < 0x1000); stay_under_water(); }

static void swim(void) { stay_under_water(); run_animation(); }

/* $B3BA6E: aims at the active Kong, but not out of the water */
static void aim_at_kong(u16 self)
{
    u16 highest = WaterY + 0x18, y = OBJ_Y(active_kong());
    AIM_X(self) = OBJ_X(active_kong());
    AIM_Y(self) = highest >= y ? highest : y;
}
NATIVE(0xB3BA6E, aim_at_kong, RTS, X) { ASSUME(cpu.x == this_object()); aim_at_kong(cpu.x); }

/* $B3B753: speed towards AIM_X, AIM_Y: OBJ_48 / 16 * speed on the longer way, the shorter one in proportion. Works with bytes: right as long as the place is not
 * further away than 255 pixels. speed 0: exactly the way there, in 16 frames */
static void aim(u16 self, u16 speed)
{
    u16 dx = AIM_X(self) - OBJ_X(self), dy = AIM_Y(self) - OBJ_Y(self), wide = absolute(dx), high = absolute(dy);
    W16(0x5E) = speed;
    Tmp32 = dx; Tmp34 = wide; W16(0x36) = dy; W16(0x38) = high;
    if (!speed) {
        OBJ_XTARGET(self) = OBJ_XSPEED(self) = dx * 16;
        OBJ_YTARGET(self) = OBJ_YSPEED(self) = dy * 16;
        return;
    }
    u16 fast = multiply8(absolute(OBJ_48(self)) >> 4, speed);
    W16(0x5E) = fast;
    u8 a = wide, b = high;
    reg8(0x4202, fast >> 4);
    reg8(0x4203, a < b ? a : b);
    u16 product = regr8(0x4216);
    product |= regr8(0x4217) << 8;
    reg8(0x4204, product);
    reg8(0x4205, product >> 8);
    reg8(0x4206, a < b ? b : a);
    u16 slow = regr8(0x4214);
    slow = (slow | regr8(0x4215) << 8) * 16;
    u16 x = wide >= high ? fast : slow, y = wide >= high ? slow : fast;
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = negative(dx) ? negate(x) : x;
    OBJ_YTARGET(self) = OBJ_YSPEED(self) = negative(dy) ? negate(y) : y;
}
NATIVE(0xB3B753, aim, RTS, X) { ASSUME(cpu.x == this_object()); aim(cpu.x, cpu.a); }

/* $B3B822: goes on the way it goes, but when it is 3/4 of its range away from the middle (OBJ_42), back. OBJ_46: range to the right, to the left */
static void turn_home(void)
{
    u16 self = this_object();
    u16 way = OBJ_XTARGET(self) ? OBJ_XTARGET(self) : OBJ_ATTR(self) << 1;
    Tmp32 = way;
    bool back = false;
    if (OBJ_MOVEMENT(self) != 8) {
        u16 from = OBJ_X(self) - OBJ_42(self);
        if (!negative(from ^ way)) {            /* it moves away from there */
            u16 range = negative(from) ? OBJ_46(self) >> 8 : OBJ_46(self) & 0xFF;
            Tmp34 = from;
            W16(0x36) = range;
            u16 far = range * 3 >> 2;
            back = negative(from) ? (u32)far + from + (range * 3 >> 1 & 1) <= 0xFFFF : far < from;
        }
    }
    u16 speed = OBJ_48(self);
    if (negative(speed ^ way) != back) speed = negate(speed);
    OBJ_XTARGET(self) = speed;
    OBJ_XSPEED(self) = 0;
}
NATIVE(0xB3B822, turn_home, RTS, 0) { turn_home(); }

/* back to swimming to and fro */
static void swim_home(u16 self)
{
    OBJ_STATE(self) = 1;
    OBJ_YTARGET(self) = OBJ_4C(self);
    OBJ_YSPEED(self) = 0;
    turn_home();
    stay_under_water();
    start_animation(ANIM_TURNS);
}

/* $B3B579: is a Kong who swims near enough? Then the next state. And one frame of swimming */
static void look_for_kong(void)
{
    if (!last_kong_is_beaten() && (u16)(OBJ_Y(active_kong()) - 4) >= WaterY) {
        u16 how_near = constant(8);
        if (near_kong_across(how_near & 0xFF) && near_kong_up(how_near >> 8)) OBJ_STATE(this_object())++;
    }
    run_movement();
    swim();
}
NATIVE(0xB3B579, look_for_kong, RTS, 0) { look_for_kong(); }

/* states of a fish that is beaten: $B3B73A and others */
static void sinks(void) { run_movement(); run_animation(); fall_away(); }
/* $B3C9CB: like start_defeat(), and turned away from who did it */
static void start_defeat_turned(u16 animation) { cpu.a = animation; original(0xB3C9CB, RTS); }

/* ---- type $20C: swims to and fro, backs off, and shoots at the Kong -------------------------------------------------------------- */
static void pike_attacks(u16 self)
{
    int step = OBJ_STATE(self) >> 8;
    ASSUME(step < 6);
    switch (step) {
    case 0:                                     /* turns */
        stay_under_water();
        if (OBJ_ANIMATION(self) != ANIM_TURNS) { run_animation(); break; }
        STEP(self)++;
        OBJ_XTARGET(self) = OBJ_X(active_kong()) < OBJ_X(self) ? 0x0500 : 0xFB00;
        OBJ_0C(self) = constant(10);
        start_animation(0x0179);
        break;
    case 1:                                     /* backs off */
        if (negative(--OBJ_0C(self))) {
            STEP(self)++;
            OBJ_0C(self) = constant(12);
            OBJ_XTARGET(self) = 0;
            aim_at_kong(self);
        }
        run_movement_program(MOVE_SLOWS_DOWN);
        swim();
        break;
    case 2:                                     /* waits */
        if (negative(--OBJ_0C(self))) { STEP(self)++; aim(self, constant(14)); run_movement_program(MOVE_STRAIGHT); }
        else run_movement_program(MOVE_SLOWS_DOWN);
        swim();
        break;
    case 3: {                                   /* shoots; until the longer of the two ways is done */
        run_movement_program(MOVE_STRAIGHT);
        swim();
        u16 up = OBJ_YTARGET(self), side = OBJ_XTARGET(self);
        Tmp32 = absolute(up);
        bool upright = absolute(side) < Tmp32;
        u16 speed = upright ? up : side, at = upright ? OBJ_Y(self) - AIM_Y(self) : OBJ_X(self) - AIM_X(self);
        if (!negative((u16)((s8)(speed >> 7) + at) ^ speed)) { STEP(self)++; COUNT(self) = 2; }
        break;
    }
    case 4:                                     /* two frames more */
        run_movement_program(MOVE_STRAIGHT);
        swim();
        if (negative(--COUNT(self))) {
            OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
            OBJ_XSPEED(self) = half(half(OBJ_XSPEED(self)));
            OBJ_YSPEED(self) = half(half(OBJ_YSPEED(self)));
            COUNT(self) = constant(16);
            STEP(self)++;
        }
        break;
    case 5:
        if (negative(--COUNT(self))) { swim_home(self); break; }
        run_movement_program(MOVE_SLOWS_DOWN);
        swim();
        break;
    }
}

/* $B3B524 */
static void pike(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case 0:
        OBJ_48(self) = OBJ_XTARGET(self);
        OBJ_STATE(self)++;
        /* fall through */
    case 1: case 2:
        if (beaten_by(0x1400)) { OBJ_STATE(self) = 3; start_defeat_turned(0x017A); }
        else if (state == 2) pike_attacks(self);
        else look_for_kong();
        leave_if_away();
        break;
    case 3: sinks(); break;
    default: ASSUME(!"a state that is not in the table");
    }
}
NATIVE(0xB3B524, pike, OBJ, 0) { pike(); }

/* ---- type $210: follows the Kongs along the level, and cannot be beaten ----------------------------------------------------------------------- */
#define Entrance W16(0x08A6)                    /* probably: the entrance or checkpoint the level was started from */
#define ROOMS(o) OBJ_PARAMETER(o)               /* here: two entrances, one in each byte, where it stays */

static u16 clamp_speed(u16 v) { return negative(v) ? (v < 0xF400 ? 0xF400 : v) : (v < 0x0C00 ? v : 0x0C00); }

/* how far it is from `to`, less than `range` counts as how far `to` has moved since the last frame */
static u16 follow(u16 at, u16 to, u16 range, u16 before)
{
    u16 way = to - at;
    Tmp32 = (range & 0xFF) + (range >> 8);
    Tmp34 = way;
    bool near = to >= at ? negative(way - Tmp32) : !negative(way + Tmp32);
    if (near) Tmp34 = to - before;
    return Tmp34;
}

/* $B3B557: not when a Kong cannot be hurt, or when the water is cold */
static void follow_or_bite(void)
{
    u16 kong_collides = OBJ_COLLIDES(active_kong());
    if (!ColdTime && kong_collides && !(kong_collides & 0x80) && !Invincible) { load_hit_box(); kong_contact(0); look_for_kong(); }
    else { run_movement(); swim(); }
}
NATIVE(0xB3B557, follow_or_bite, RTS, 0) { ASSUME(cpu.x == this_object() && Constants == OBJ_CONSTANTS(CurObject) && (ConstantsBank & 0xFF) == 0xFF); follow_or_bite(); }

static void stalker_follows(u16 self)
{
    u16 kong = active_kong();
    int numbers = !last_kong_is_beaten() && OBJ_Y(kong) >= WaterY ? 0x16 : 0x12;     /* the Kong swims */
    OBJ_46(self) = constant(numbers);
    u16 speed = constant(numbers + 2);
    if (negative(OBJ_48(self))) speed = negate(speed);
    OBJ_48(self) = OBJ_XTARGET(self) = speed;
    OBJ_XTARGET(self) = clamp_speed(follow(OBJ_X(self), OBJ_X(kong), OBJ_46(self), OBJ_42(self)) * 16 + speed);
    OBJ_42(self) = OBJ_X(kong);

    u16 y = WaterY + (ColdTime ? 0x10 : 0);
    y = y >= OBJ_Y(kong) ? y + 0x1D : OBJ_Y(kong) + 0x1C;
    if (y < constant(0x1A)) { y = constant(0x1A); ROOMS(self)++; }          /* above or below where it may be: goes when it is out of sight */
    else if (y >= constant(0x1C)) { y = constant(0x1C); ROOMS(self)++; }
    W16(0x36) = y;
    OBJ_YTARGET(self) = follow(OBJ_Y(self), y, OBJ_4A(self), WANTED_Y(self)) * 16 + OBJ_4C(self);
    WANTED_Y(self) = y;

    follow_or_bite();
    if (ROOMS(CurObject)) leave_if_away();      /* the movement program may have put another object there */
}

static void stalker_attacks(u16 self)
{
    int step = OBJ_STATE(self) >> 8;
    ASSUME(step < 4);
    switch (step) {
    case 0:                                     /* turns */
        stay_under_water();
        if (OBJ_ANIMATION(self) != ANIM_TURNS) { run_animation(); break; }
        STEP(self)++;
        OBJ_VISIBLE(self) = 0;                  /* here: bit 0 = has touched the Kong */
        start_animation(0x017B);
        break;
    case 1:
        run_movement_program(MOVE_SLOWS_DOWN);
        run_movement_program(MOVE_1D);
        swim();
        break;
    case 2: {                                   /* swims at the Kong until it touches */
        u16 kong = active_kong(), touches = OBJ_VISIBLE(self);
        AIM_X(self) = OBJ_X(kong);
        AIM_Y(self) = OBJ_Y(kong);
        if ((touches & 3) == 3) OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
        else {
            aim(self, touches & 1 ? 8 : OBJ_Y(kong) >= WaterY ? constant(14) : 0x0C);
            if (negative(OBJ_ATTR(self) << 1 ^ OBJ_XTARGET(self))) OBJ_XTARGET(self) = OBJ_XSPEED(self) = 0;       /* it looks the other way */
        }
        run_movement_program(MOVE_STRAIGHT);
        run_movement_program(MOVE_1D);
        swim();
        break;
    }
    case 3:
        if (!(FreezeFlags & 4)) {
            if (negative(--COUNT(self))) { swim_home(self); break; }
            run_movement_program(MOVE_SLOWS_DOWN);
            run_movement_program(MOVE_1D);
            stay_under_water();
        }
        run_animation();
        break;
    }
    u16 water = WaterY;
    WaterY = water + 0x10;
    stay_under_water();
    WaterY = water;
    if (!ColdTime) { load_hit_box(); if (kong_contact(0)) OBJ_VISIBLE(self)++; }
}

/* $B3B2F0 */
static void stalker(void)
{
    if (GameFlags & 0x0100) return;
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case 0:                                     /* the original runs into the first state of type $20C here */
        OBJ_48(self) = OBJ_XTARGET(self);
        OBJ_STATE(self)++;
        if (beaten_by(0x1400)) { OBJ_STATE(self) = 3; start_defeat_turned(0x017A); }
        else look_for_kong();
        leave_if_away();
        break;
    case 1: stalker_follows(self); break;
    case 2: stalker_attacks(self); break;
    case 3: sinks(); break;
    case 4: {
        u16 rooms = ROOMS(self);
        if (!negative(rooms) && (rooms & 0xFF) != Entrance && rooms >> 8 != Entrance) { remove_object(); break; }
        ROOMS(self) = 0;
        OBJ_STATE(self) = 0;
        break;
    }
    default: ASSUME(!"a state that is not in the table");
    }
}
NATIVE(0xB3B2F0, stalker, OBJ, 0) { stalker(); }

/* ---- type $1F8: moved by its program, hums ------------------------------------------------------------------------------------------------------- */
/* $B3B8F0 */
static void humming_fish(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case 0:
        if (OBJ_Y(self) < WaterY && !OBJ_PARAMETER(self)) { remove_object(); break; }      /* no water where it should be */
        OBJ_STATE(self)++;
        /* fall through */
    case 1:
        W16(0x19AC)++;
        if (beaten_by(0x1400)) { OBJ_STATE(self)++; start_defeat_turned(0x01AB); }
        else { run_movement(); swim(); }
        leave_if_away();
        break;
    case 2: sinks(); break;
    default: ASSUME(!"a state that is not in the table");
    }
}
NATIVE(0xB3B8F0, humming_fish, OBJ, 0) { humming_fish(); }

/* ---- type $234: a starfish: spins and darts at the Kong again and again (state 1), or only swims about (state 0) ------------------------------------------ */
/* $B3B98B: comes to the surface and bounces off it */
static void bounce_off_surface(void)
{
    u16 self = this_object();
    if (OBJ_PARAMETER(self) || WaterY < OBJ_Y(self)) return;
    OBJ_Y(self) = WaterY;
    if (negative(OBJ_YTARGET(self))) OBJ_YTARGET(self) = OBJ_YSPEED(self) = negate(OBJ_YTARGET(self));
}
NATIVE(0xB3B98B, bounce_off_surface, RTS, 0) { bounce_off_surface(); }

#define DART_TIME(o) OBJ_CONTACT(o)             /* frames; this kind never asks the map */
/* $B3C6C0: is the active Kong within the boxes in front and behind? */
static bool sees_kong(u16 sides, u16 heights) { cpu.a = sides; cpu.y = heights; original(0xB3C6C0, RTS); return !cpu.c; }

static void darter(void)
{
    enum { SWIMS = 0, DARTS = 1, BEATEN = 2 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    if (state == BEATEN) { sinks(); return; }
    ASSUME(state < 3 && (state == SWIMS || step < 4));
    if (step == 0) {
        OBJ_XSPEED(self) = OBJ_YSPEED(self) = 0;
        if (state == DARTS) WANTED_Y(self) = OBJ_Y(self);
        STEP(self)++;
        if (state == DARTS) step = 1;
    }
    if (beaten_by(0x1400)) { OBJ_STATE(self) = BEATEN; start_defeat_turned(0x0182); leave_if_away(); return; }
    u16 who = cpu.y;
    if (state == SWIMS) { run_movement(); bounce_off_surface(); run_animation(); leave_if_away(); return; }
    /* A slip of the original: it goes on with the register that says who has touched it. If something has, the numbers come from there (0 = memory $000C) */
    if (step == 1 && sees_kong(OBJ_0C(who), OBJ_0E(who))) {
        STEP(self)++;
        aim_at_kong(self);
        start_animation(0x0181);
        OBJ_ANIM_SPEED(self) = 0x0200;
    }
    run_movement();
    if (step == 2) {
        if (DART_TIME(self) == 0x0F) aim_at_kong(self);
        if (negative(--DART_TIME(self))) {
            STEP(self)++;
            OBJ_MOVEMENT(self) = MOVE_STRAIGHT;
            OBJ_48(self) = OBJ_22(self);
            aim(self, OBJ_28(self));
        }
    }
    swim();
    leave_if_away();
}
NATIVE(0xB3B94F, darter, OBJ, 0) { darter(); }

/* ---- type $21C, on land: jumps to and fro, a number of times one way of jumping, then the other. The step is counted on by the movement program when it jumps ------------------------------------------------------------------------------- */
#define JUMP_XSPEED(o) OBJ_50(o)            /* OBJ_YTARGET: upwards; OBJ_22: gravity */

/* $B3BB58: it has landed: the next jump goes back, unless a wall has turned it already */
static void hopper_turns(u16 self)
{
    u16 speed = JUMP_XSPEED(self);
    bool as_it_goes = speed == OBJ_XTARGET(self);
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = 0;
    if (as_it_goes && ((OBJ_GROUND(self) & 7) < 6 || negative(OBJ_GROUND(self) ^ speed))) return;
    JUMP_XSPEED(self) = negate(speed);
}
NATIVE(0xB3BB58, hopper_turns, RTS, X | Y) { ASSUME(cpu.x == this_object()); hopper_turns(cpu.x); }

static void hopper_first_jumps(u16 self)
{
    JUMP_XSPEED(self) = OBJ_42(self);
    OBJ_YTARGET(self) = OBJ_44(self);
    OBJ_22(self) = OBJ_46(self);
    COUNT(self) = OBJ_VISIBLE(self) & 0xFF;     /* OBJ_1C: how many jumps of each kind */
    OBJ_STATE(self) = 0x0101;
}
static void hopper_second_jumps(u16 self)
{
    JUMP_XSPEED(self) = OBJ_48(self);
    OBJ_YTARGET(self) = OBJ_4A(self);
    OBJ_22(self) = OBJ_4C(self);
    COUNT(self) = OBJ_VISIBLE(self) >> 8 ? OBJ_VISIBLE(self) >> 8 : 0xFFFF;         /* 0 = for ever */
    OBJ_STATE(self) = 0x0401;
}

/* $B3BAA1 */
static void hopper(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    if (state == 2 || state == 3) { run_movement(); animate_in_water(); fall_away(); return; }
    ASSUME(state < 4 && step < (state ? 6 : 2));
    bool landed = !OBJ_GROUND_BELOW(self);
    if (state == 0) { if (step == 1 && landed) { STEP(self)--; hopper_turns(self); } }
    else switch (step) {
        case 0: hopper_first_jumps(self); break;
        case 2: if (landed) { STEP(self)--; hopper_turns(self); if (--COUNT(self) == 0) hopper_second_jumps(self); } break;
        case 3: hopper_second_jumps(self); break;
        case 5: if (landed) { STEP(self)--; hopper_turns(self); if (!negative(COUNT(self)) && --COUNT(self) == 0) hopper_first_jumps(self); } break;
    }
    bool beaten = was_struck(STRIKES) && HitResult == HIT_BEATEN;
    if (!beaten) { load_hit_box(); beaten = kong_contact(0x5428) && HitResult == HIT_BEATEN; }
    if (beaten) {
        OBJ_XTARGET(self) = OBJ_XSPEED(self) = looks_left(other_object(OtherObject)) ? 0x0100 : 0xFF00;
        OBJ_YSPEED(self) = 0xFC00;
        OBJ_MOVEMENT(self) = 4;
        start_defeat(0x0192);
        OBJ_STATE(self) = 3;
    } else { animate_in_water(); run_movement(); }
    leave_if_away();
}
NATIVE(0xB3BAA1, hopper, OBJ, 0) { hopper(); }
