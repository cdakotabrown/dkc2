/* The rest of the range, $B3BBAF-$B3BFFF: the thief in the air ($214), the shooter ($06C), the one that comes out of the ground ($1D0, its code goes on to
 * $B3C270), and the sound makers ($0A4). docs/objects.md */
#include "objects.h"

enum { STRIKES = 0x0118 };                      /* weapons and thrown things that an enemy feels */

/* struck by a weapon, or touched by a Kong */
static bool touched(u16 how)
{
    if (was_struck(STRIKES)) return true;
    load_hit_box();
    return kong_contact(how);
}

/* beaten: looks to who did it, and flies off backwards */
static void thrown_off_backwards(u16 self, u16 animation)
{
    set_bits(self + 0x12, ATTR_FLIP_X, ~OBJ_ATTR(other_object(OtherObject)));
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = looks_left(self) ? 0x0100 : 0xFF00;
    OBJ_YSPEED(self) = 0xFA00;
    OBJ_MOVEMENT(self) = 4;
    start_defeat(animation);
}

/* ---- type $0A4: makes a sound when it is seen. No thing of the game's lists is of this type ------------------------------------------------ */
/* $B3BC01: high byte = channel. Not when that channel plays it already */
static void play_if_new(u16 channel_and_effect)
{
    if (W8(0x0619 + (channel_and_effect >> 8)) != (channel_and_effect & 0xFF)) play_sound(channel_and_effect);
}
NATIVE(0xB3BC01, play_if_new, RTS, 0) { play_if_new(cpu.a); }

#define SOUND(o)       OBJ_42(o)
#define SOUND_EVERY(o) OBJ_44(o)                /* frames */
#define SOUND_WAIT(o)  OBJ_46(o)
static void sound_maker(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    ASSUME(state < 3);
    switch (state) {
    case 0: play_sound(SOUND(self)); leave_now(); break;        /* once */
    case 1:                                     /* again and again. A slip: it wants to look at the step and takes the state, so this is never done: */
        if (!(OBJ_STATE(self) & 0xFF)) { OBJ_STEP(self)++; SOUND_WAIT(self) = 0; }
        if (negative(--SOUND_WAIT(self))) { SOUND_WAIT(self) = SOUND_EVERY(self); play_sound(SOUND(self)); }
        leave_if_away();
        break;
    case 2:                                     /* all the time, and silence when it is left */
        if (leave_if_away()) play_sound(OBJ_42(CurObject) & 0xFF00); else play_if_new(OBJ_42(CurObject));
        break;
    }
}
NATIVE(0xB3BBAF, sound_maker, OBJ, 0) { sound_maker(); }

/* ---- type $214 ------------------------------------------------------------------------------------------------------------------------------ */
enum { FLYER_WAITS = 0, FLYER_LEAVES_LATER = 1, FLYER_FLIES = 2, FLYER_SWOOPS = 3, FLYER_SWOOPS_2 = 4, FLYER_BEATEN = 5, FLYER_WATCHES = 6,
       FLYER_LEAVES = 7, FLYER_FLIES_2 = 8, FLYER_PASSES = 9, FLYER_PASSES_2 = 10 };

/* $B3BDA7: up, up and away */
static void flyer_takes_off(u16 self)
{
    OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
    OBJ_YSPEED(self) = 0xFF80;
    OBJ_XSPEED(self) = looks_left(self) ? 0x0100 : 0xFF00;
    OBJ_MOVEMENT(self) = 0x0F;
    start_animation(0x0194);
}
NATIVE(0xB3BDA7, flyer_takes_off, RTS, X) { ASSUME(cpu.x == this_object()); flyer_takes_off(cpu.x); }

/* $B3BDC7: true = something has touched it: no movement in this frame */
static bool flyer_touched(void)
{
    if (!touched(0x5428)) return false;
    if (HitResult == HIT_BEATEN) {
        u16 self = this_object();
        thrown_off_backwards(self, 0x0195);
        if (W16(0xD3) == 0x0D) OBJ_ATTR(self) ^= 0x2000;        /* in stage $0D another layer */
        OBJ_STATE(self) = FLYER_BEATEN;
        cpu.x = self;
    }
    return true;
}
NATIVE(0xB3BDC7, flyer_touched, RTS, C | X) { cpu.c = flyer_touched(); }

/* $B3BE28: out of sight: a stand-in (type $F0) keeps its place for so many frames */
static void replace_if_away(u16 frames)
{
    if (!is_away()) return;
    remove_object();
    u16 self = this_object();
    OBJ_TYPE(self) = 0xF0;
    OBJ_STATE(self) = 1;
    OBJ_42(self) = frames;
    OBJ_RANGE(self) = 2;
    OBJ_FRAME(self) = OBJ_FRAME_SHOWN(self) = OBJ_X(self) = OBJ_Y(self) = 0;
}
NATIVE(0xB3BE28, replace_if_away, RTS, 0) { replace_if_away(cpu.a); }

static void fly(void) { run_movement(); run_animation(); }
static void flyer_starts_swoop(u16 self)
{
    OBJ_STATE(self)++;
    OBJ_YSPEED(self) = OBJ_0C(self);
    OBJ_YTARGET(self) = OBJ_GROUND_BELOW(self);
    OBJ_XSPEED(self) = OBJ_22(self);
    OBJ_XTARGET(self) = OBJ_28(self);
}
/* $B3C6C0: is the active Kong within the boxes in front and behind? */
static bool sees_kong(u16 sides, u16 heights) { cpu.a = sides; cpu.y = heights; original(0xB3C6C0, RTS); return !cpu.c; }

/* $B3BC6B */
static void flyer(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    ASSUME(state <= FLYER_PASSES_2);
    if (state == FLYER_BEATEN) { run_movement(); run_animation(); fall_away(); return; }
    if (state == FLYER_SWOOPS || state == FLYER_PASSES) flyer_starts_swoop(self);
    bool free = !flyer_touched();
    switch (state) {
    case FLYER_WAITS:
        if (free) { if (negative(--OBJ_4E(self))) { flyer_takes_off(self); OBJ_STATE(self) = FLYER_FLIES; } else fly(); }
        leave_if_away();
        break;
    case FLYER_WATCHES:
        if (free) { if (sees_kong(OBJ_GROUND(self), OBJ_CONTACT(self))) OBJ_STATE(self) = FLYER_WAITS; fly(); }
        leave_if_away();
        break;
    case FLYER_FLIES: case FLYER_FLIES_2:
        if (free) fly();
        break;
    case FLYER_SWOOPS: case FLYER_SWOOPS_2:
        if (free) fly();
        if (OBJ_YTARGET(CurObject) == OBJ_YSPEED(CurObject)) replace_if_away(0xB4);
        break;
    case FLYER_LEAVES_LATER:
        if (!free) break;
        if (negative(--OBJ_50(self))) { OBJ_STATE(self) = FLYER_LEAVES; W8(self + 0x53) = 0; break; }
        run_movement_program(2);
        run_movement_program(6);
        run_animation();
        break;
    case FLYER_LEAVES:
        if (!free) break;
        if (negative(--OBJ_4E(self))) { OBJ_STATE(self)++; flyer_takes_off(self); leave_if_away(); } else fly();
        break;
    case FLYER_PASSES: case FLYER_PASSES_2: {
        if (free) fly();
        u16 o = CurObject;
        if (OBJ_YTARGET(o) != OBJ_YSPEED(o)) break;
        /* gone past the screen: removed. When it looks to the right the test is the wrong way round (a bug, probably): then it goes as soon as it is NOT past
         * the left edge */
        if (looks_left(o) ? (u16)(CameraX + 0x120) < OBJ_X(o) : (u16)(CameraX - 0x20) < OBJ_X(o)) remove_object();
        break;
    }
    }
}
NATIVE(0xB3BC6B, flyer, OBJ, 0) { flyer(); }

/* ---- type $06C: throws or shoots what a list tells it ---------------------------------------------------------------------------------------- */
#define SHOTS(o)     OBJ_22(o)                  /* list in bank $FF, 4 bytes each: script, a byte for the shot, a byte for the shooter; word 0 behind it = again */
#define NEXT_SHOT(o) OBJ_28(o)                  /* offset in it */

/* $B3BE92 */
static bool shooter_beaten(void)
{
    if (!touched(0x5428) || HitResult != HIT_BEATEN) return false;
    thrown_off_backwards(this_object(), 0x017F);
    OBJ_STATE(CurObject) = 1;
    return true;
}
NATIVE(0xB3BE92, shooter_beaten, RTS, C) { cpu.c = shooter_beaten(); }

static u16 shot_word(u16 self, u16 at) { Tmp32 = SHOTS(self); Tmp34 = 0xFF; return rom16(0xFF0000 + SHOTS(self) + at); }

/* $B3BEE6: false = not now */
static bool shoot(void)
{
    if ((OBJ_ANIM_FLAGS(active_kong()) & 0xE000) == 0xE000) return false;
    u16 self = this_object(), at = NEXT_SHOT(self);
    ASSUME(SHOTS(self) >= 0x4000 && at < 0x100);        /* lists are behind the spawn scripts of their owners */
    ASSUME(at % 4 == 0 && shot_word(self, at) >= 0x047E + 0x224);       /* a script: they stand behind their table at $FF047E */
    if (!spawn_script(shot_word(self, at))) return false;
    u16 shot = NewObject;
    u16 numbers = shot_word(self, at + 2);
    OBJ_50(shot) = numbers & 0xFF;
    OBJ_50(self) = numbers >> 8;                /* probably: the wait until the next */
    NEXT_SHOT(self) = shot_word(self, at + 4) ? at + 4 : 0;
    OBJ_4E(shot) = OBJ_Y(self) + 0x10;
    OBJ_AWAY_TIME(shot) = OBJ_4E(self);
    play_sound(0x054B);
    spawn(constant(8));                         /* smoke, probably */
    return true;
}
NATIVE(0xB3BEE6, shoot, RTS, C) { cpu.c = !shoot(); }

/* $B3BE52. The step is counted on by its animation when it is time to shoot (probably) */
static void shooter(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    ASSUME(state < 2);
    if (state == 1) { run_movement(); run_animation(); fall_away(); return; }
    ASSUME(step < 3);
    if (step == 0) { OBJ_0C(self) = OBJ_Y(self); OBJ_STEP(self)++; NEXT_SHOT(self) = 0; }
    if (step == 2 && shoot()) OBJ_STEP(self)--;
    if (!shooter_beaten()) { run_movement(); run_animation(); }
    leave_if_away();
}
NATIVE(0xB3BE52, shooter, OBJ, 0) { shooter(); }

/* ---- type $1D0: is thrown out of the water or the ground, and lies there or rolls on ------------------------------------------------------------ */
#define KIND(o)      OBJ_50(o)                  /* index into the tables: 10 bytes each at $FF6A98 (state 0), 11 at $FF6B20 (state 1, 2) */
#define GOAL_Y(o)    OBJ_4E(o)
enum { SOUND_THUD = 0x064C };

/* $B3C24C: some break when they are struck or land (state 2) */
static bool thrown_breaks(void)
{
    cpu.x = this_object();
    if ((OBJ_STATE(cpu.x) & 0xFF) != 2) return false;
    play_sound(0x051A);
    spawn(0x74);
    break_small_pieces();
    remove_object();
    return true;
}
NATIVE(0xB3C24C, thrown_breaks, RTS, C | X) { cpu.c = thrown_breaks(); }

/* $B3C1DD: true = something has touched it */
static bool thrown_contact(void)
{
    u16 self = this_object();
    cpu.x = self;
    if (!OBJ_COLLIDES(self)) return false;
    bool by_weapon = was_struck(0x18);
    if (!by_weapon) {
        load_hit_box();
        if (!strike(0x0400, 8)) {
            cpu.x = CurObject;
            if (!kong_contact(OBJ_4A(CurObject))) return false;
            if (HitResult != HIT_BEATEN) return true;
        }
    } else if (HitResult != HIT_BEATEN) return true;
    u16 other = cpu.y, push;
    if (other) { Tmp32 = OBJ_ATTR(other); push = OBJ_XSPEED(other); }
    else { W16(0x5E) = OBJ_SENDER(self); push = negative(OBJ_SENDER(self)) ? 0xFF00 : 0x0100; }
    W16(0x60) = push;
    if (thrown_breaks()) return true;
    self = CurObject;
    OBJ_XSPEED(self) = half(OBJ_XSPEED(self) + push);
    OBJ_YSPEED(self) = 0;
    OBJ_STATE(self) = 3;
    OBJ_MOVEMENT(self) = 4;
    start_defeat(0x02FD);
    cpu.x = CurObject;
    return true;
}
NATIVE(0xB3C1DD, thrown_contact, RTS, C | X) { cpu.c = thrown_contact(); }

/* $B3C051: next bounce: upwards with that speed until it is back at GOAL_Y. 0 = no more */
static bool next_bounce(u16 self, u16 speed)
{
    if (!speed) { OBJ_STATE(self) = 0x0400; return false; }
    OBJ_YSPEED(self) = negative(speed) ? speed : negate(speed);
    OBJ_STATE(self) = negative(speed) ? 0x0300 : 0x0200;
    GOAL_Y(self) = OBJ_Y(self) + OBJ_42(self);
    OBJ_42(self) = 0x80;
    return true;
}
NATIVE(0xB3C051, next_bounce, RTS, Z | X | C)
{
    ASSUME(cpu.x == this_object() && cpu.z == (cpu.a == 0) && cpu.n == cpu.a >> 15);
    if (cpu.a) cpu.c = (u32)OBJ_Y(cpu.x) + OBJ_42(cpu.x) > 0xFFFF;
    cpu.z = !next_bounce(cpu.x, cpu.a); }

static void thud(void)
{
    spawn_shared(0x6E);
    spawn_shared(0x70);
    play_sound(SOUND_THUD);
}

/* $B3C16C: falls and rolls; true = has just landed for the first time, or is broken */
static bool roll(void)
{
    u16 self = this_object();
    turn_xspeed(OBJ_42(self));
    if (OBJ_44(self)) OBJ_44(self)--;           /* floats until this is 0 */
    else {
        u16 speed = OBJ_46(self) + OBJ_YSPEED(self);
        if (!negative(speed) && speed >= constant(CONST_FALL_MAX)) speed = constant(CONST_FALL_MAX);
        OBJ_YSPEED(self) = speed;
    }
    if (!OBJ_48(self)) { run_movement_program(1); return false; }
    move_on_map();
    if (!(OBJ_CONTACT(CurObject) & 1)) return false;
    if (thrown_breaks()) return true;
    OBJ_CONTACT(self) = 0;
    OBJ_YSPEED(self) = OBJ_48(self);            /* bounces once */
    OBJ_48(self) = 0;
    OBJ_LAYER(self) = 0xEC;
    thud();
    return true;
}
NATIVE(0xB3C16C, roll, RTS, C) { cpu.c = roll(); }

static void thrown_goes(u16 self)
{
    if (OBJ_AWAY_TIME(self) && (u16)(OBJ_Y(self) - 0xE0) < CameraY) return;
    fall_away();
}

/* state 0: up and down again, up to three times, by the table */
static void thrown_bounces(u16 self, int step)
{
    ASSUME(step < 5);
    if (step == 0) {
        ASSUME(KIND(self) < 0x20);
        u32 at = 0xFF6A98 + KIND(self) * 10;
        OBJ_46(self) = rom16(at + 8);
        OBJ_44(self) = rom16(at + 6);
        OBJ_42(self) = rom16(at + 4);
        OBJ_YTARGET(self) = OBJ_YSPEED(self) = rom16(at + 2);
        OBJ_XTARGET(self) = forward(self, rom16(at));
        OBJ_XSPEED(self) = OBJ_X_FRACTION(self) = OBJ_Y_FRACTION(self) = OBJ_XPUSH(self) = OBJ_CONTACT(self) = 0;
        OBJ_STEP(self)++;
    }
    if (step == 4) {                            /* the last: until it touches the ground */
        if (!thrown_contact()) {
            u16 target = OBJ_XTARGET(self);
            run_movement_program(0x20);
            OBJ_XTARGET(self) = target;
            if (OBJ_CONTACT(self) & 1) {
                OBJ_CONTACT(self) = 0;
                if (next_bounce(self, OBJ_44(self))) { OBJ_LAYER(self) = 0xEC; thud(); }
            }
            run_animation();
        }
        thrown_goes(CurObject);
        return;
    }
    u16 bounce = step < 2 ? 0 : OBJ_46(self);
    bool falls = !negative(OBJ_YSPEED(self));
    if (step == 2 && falls) OBJ_ATTR(self) |= 0x3000;
    if (falls && OBJ_XTARGET(self) && (step == 2 || (step == 3 && bounce))) OBJ_COLLIDES(self) = 0;
    Tmp32 = bounce;
    if (!thrown_contact()) {
        run_movement_program(4);
        if (GOAL_Y(self) < OBJ_Y(self)) {
            OBJ_Y(self) = GOAL_Y(self);
            if (next_bounce(self, Tmp32)) { OBJ_46(self) = 0; spawn_shared(0x72); play_sound(SOUND_THUD); run_animation(); }
        }
    }
    thrown_goes(CurObject);
}

/* states 1 and 2: thrown sideways */
static void thrown_flies(u16 self, int step)
{
    if ((OBJ_ANIM_FLAGS(active_kong()) & 0xE000) == 0xE000) { thrown_breaks(); return; }
    ASSUME(step < 3);
    if (step == 0) {
        ASSUME(KIND(self) < 0x20);
        u32 at = 0xFF6B20 + KIND(self) * 11;
        OBJ_48(self) = rom16(at + 9);
        OBJ_46(self) = rom8(at + 8);
        OBJ_44(self) = rom8(at + 7);
        OBJ_YSPEED(self) = rom16(at + 5);
        OBJ_42(self) = rom8(at + 4) & 0x1F;
        OBJ_XTARGET(self) = forward(self, rom16(at + 2));
        OBJ_XSPEED(self) = forward(self, rom16(at));
        OBJ_X_FRACTION(self) = OBJ_Y_FRACTION(self) = OBJ_XPUSH(self) = OBJ_CONTACT(self) = 0;
        OBJ_STEP(self)++;
    }
    if (step == 2 && !negative(OBJ_YSPEED(self))) {     /* comes down behind everything, without touching any more */
        OBJ_ATTR(self) |= 0x3000;
        OBJ_COLLIDES(self) = 0;
        OBJ_STATE(self) = 3;
        OBJ_MOVEMENT(self) = 4;
        run_movement();
        run_animation();
        fall_away();
        return;
    }
    if (!thrown_contact() && roll()) OBJ_STEP(CurObject)++;
    run_animation();
    self = CurObject;
    if (OBJ_AWAY_TIME(self)) {                  /* stays as long as it has not passed the screen */
        if (negative(OBJ_XSPEED(self)) ? OBJ_X(self) >= CameraX : (u16)(OBJ_X(self) - 0x0100) < CameraX) return;
    }
    remove_if_away();
}

/* $B3BF57 */
static void thrown_thing(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    ASSUME(state < 4);
    switch (state) {
    case 0: thrown_bounces(self, step); break;
    case 1: case 2: thrown_flies(self, step); break;
    case 3: run_movement(); run_animation(); fall_away(); break;
    }
}
NATIVE(0xB3BF57, thrown_thing, OBJ, 0) { thrown_thing(); }
