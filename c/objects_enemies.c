/* Enemies on land, first part: $B3A411-$B3B2EF. docs/objects.md
 * Each has a table of states behind a jsr $B3A369 (state_table()). The numbers of a kind (constant()) are in bank $FF. */
#include "objects.h"

enum { STRIKES = 0x0118 };                      /* weapons and thrown things that an enemy feels */
enum { MOVE_FALL = 4 };                         /* movement program: falls through everything */
#define NOT_A_STATE default: ASSUME(!"a state that is not in the table")

/* looks away from the one who hit it and flies off backwards */
static void look_away_from(u16 self, u16 other) { set_bits(self + 0x12, ATTR_FLIP_X, ~OBJ_ATTR(other)); }

static void thrown_off(u16 self, u16 xspeed, u16 yspeed)
{
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = xspeed;
    OBJ_YSPEED(self) = yspeed;
    OBJ_MOVEMENT(self) = MOVE_FALL;
}

/* ---- the water splash ------------------------------------------------------------------------------------------------- */
enum { SOUND_SPLASH = 0x0560, SOUND_SPLASH_2 = 0x0561, SOUND_SPLASH_NEAR = 0x0766 };
static bool on_screen(u16 x) { return (u16)(x - CameraX + 0x20) < 0x140; }

/* $B3A6DC: at EffectX, on the lower edge of the level. EffectY says how large it is (from the size of what fell in, probably) */
void make_splash(void)
{
    if (!on_screen(EffectX)) { play_sound(SOUND_SPLASH); return; }
    if (W16(0x001C) == 3) { play_sound(SOUND_SPLASH_NEAR); return; }
    spawn(W16(0x0523) == 3 ? 0x4C : 0x0C);
    u16 splash = NewObject;                     /* 0 if there was no room: the original then writes to $0042-$0047 */
    u16 depth = 0x0220 - CameraY;
    if (negative(depth)) depth = 0;
    OBJ_42(splash) = depth >> 3;                /* frames until it is seen */
    u16 fall_time = (depth >> 3) + (depth >> 4) + (depth >> 3 & 1);
    OBJ_44(splash) = fall_time < 0x30 ? fall_time + 0xE0 : 0x110;
    OBJ_46(splash) = EffectY;
}
NATIVE(0xB3A6DC, make_splash, RTS, 0) { make_splash(); }

/* $B3A693: type $130 */
static void splash(void)
{
    u16 self = this_object();
    if (!on_screen(OBJ_X(self))) {
        u16 size = OBJ_46(self);
        if (!negative(size)) play_sound(size & 1 ? SOUND_SPLASH_2 : SOUND_SPLASH);
        remove_object();
        return;
    }
    if (OBJ_42(self)) { OBJ_42(self)--; return; }
    u16 y = W16(0x0ADB) + OBJ_44(self);
    OBJ_Y(self) = y < 0x0300 ? y : 0x0300;
    run_animation();
}
NATIVE(0xB3A693, splash, OBJ, 0) { splash(); }

/* $B3A652: beaten, on its way out of the level; in levels with water below (LevelFlags bit 3) it makes a splash */
void fall_away(void)
{
    u16 self = this_object();
    OBJ_CONSTANTS(self) = 0x0224;
    if (!is_away()) return;
    if (!(LevelFlags & 8)) { remove_object(); return; }
    load_hit_box();
    call(0xBCFEE0);                             /* the box to $D9-$DF */
    u16 height = W16(0xDF) - W16(0xDB);
    EffectY = height << 1 | (height >= 0x20);
    EffectX = OBJ_X(self);
    remove_object();
    make_splash();
}
NATIVE(0xB3A652, fall_away, OBJ, 0) { fall_away(); }

/* ---- the plain enemy: types $1E4, $1EC, $1F4, $1FC, $200, and the end of $1F0, $218, $220 ------------------------------------- */
enum { ENEMY_LIVES = 0, ENEMY_BEATEN = 1 };

/* $B3A57A: struck from below by the moving floor, and the like */
static void enemy_thrown_off(u16 self, u16 flips_of, u16 xspeed, u16 yspeed)
{
    thrown_off(self, looks_left(flips_of) ? negate(xspeed) : xspeed, yspeed);
    OBJ_STATE(self) = ENEMY_BEATEN;
    Constants = OBJ_CONSTANTS(self);
    if (constant(CONST_BEATEN_ANIM)) start_defeat(constant(CONST_BEATEN_ANIM));
    leave_if_away();
}

/* State 0. What happens to it is written in the constants of its kind: an animation and a state for each of beaten, has hurt a Kong, was
 * jumped on. Animation 0: it does not care. State 0: it stays in this one. true = there is a new state, to be run at once. */
static bool enemy_lives(u16 self)
{
    u16 how = constant(CONST_CONTACT);
    bool hit = false;
    if (how == 0x6000) {                        /* armoured: weapons only make a noise. The original also means to set bit 7 of OBJ_COLLIDES, but
                                                 * register X still holds the address of the table of states: it writes into the ROM, nothing happens */
        if (was_struck(0x0100)) play_sound(0x050E);
    } else hit = was_struck(STRIKES);
    if (!hit) { load_hit_box(); hit = kong_contact(how); }
    u16 result = HitResult;
    for (;;) {
        if (hit) {
            int anim = result == HIT_BEATEN ? CONST_BEATEN_ANIM : result == HIT_HURT_KONG ? CONST_HURT_ANIM : CONST_BOUNCE_ANIM;
            u16 animation = constant(anim);
            if (animation) {
                if (result == HIT_BEATEN) start_defeat(animation); else start_animation(animation);
                u16 state = constant(anim + 2);
                if (state) { OBJ_STATE(self) = state; return true; }
                run_movement();
                break;
            }
        }
        animate_in_water();
        if (OBJ_TYPE(self) == 0x200 && OBJ_48(self)) { OBJ_48(self)--; break; }     /* waits before it moves */
        run_movement();
        if (!on_moving_floor()) break;
        hit = true;                             /* beaten by the floor (a kind without that animation would hang here) */
        result = HIT_BEATEN;
    }
    leave_if_away();
    return false;
}

/* $B3A45A */
void enemy(void)
{
    int step, state;
    while ((state = state_table(&step)) != -1) {
        u16 self = this_object();
        switch (state) {
        case ENEMY_LIVES:
            if (enemy_lives(self)) continue;
            break;
        case ENEMY_BEATEN:
            if (step == 0) { run_movement(); animate_in_water(); fall_away(); }
            else if (step == 1) {
                thrown_off(self, looks_left(other_object(OtherObject)) ? 0xFF00 : 0x0100, 0xF800);
                OBJ_STATE(self) = ENEMY_BEATEN;
                leave_if_away();
            } else {
                ASSUME(step == 2);              /* three steps in the table */
                look_away_from(self, other_object(OtherObject));
                enemy_thrown_off(self, self, 0x0100, 0xF800);
            }
            break;
        case 2: case 3:
            OBJ_STATE(self) = ENEMY_LIVES;
            leave_if_away();
            break;
        NOT_A_STATE;
        }
        return;
    }
}
NATIVE(0xB3A45A, enemy, OBJ, 0) { enemy(); }

/* $B3A411: type $1F0: runs on while things are frozen, except in one animation */
NATIVE(0xB3A411, enemy_not_always_frozen, OBJ, 0)
{
    if ((FreezeFlags & 4) && OBJ_ANIMATION(this_object()) != 0x01A2) return;
    enemy();
}

/* $B3A426, $B3A435: types $218, $220: hum while they live (update_loop_sounds()), and are thrown off by the moving floor */
static void humming_enemy(u16 counter)
{
    u16 self = this_object();
    if (OBJ_STATE(self) != ENEMY_BEATEN) W16(counter)++;
    if (!negative(FloorY) && (u16)(FloorY + 0xC0) < OBJ_Y(self) && OBJ_STATE(self) == ENEMY_LIVES) enemy_thrown_off(self, other_object(OtherObject), 0x0080, 0xFC00);
    else enemy();
}
NATIVE(0xB3A426, humming_enemy_1, OBJ, 0) { humming_enemy(0x19AA); }
NATIVE(0xB3A435, humming_enemy_2, OBJ, 0) { humming_enemy(0x19AB); }

/* ---- type $1DC: a beetle that falls on its back, can be carried, and gets up faster than before -------------------------------------- */
#define PATIENCE(o) OBJ_4E(o)                   /* frames until it moves or gets up */
#define WALK_SPEED(o) OBJ_48(o)
enum { MOVE_WALK = 0x22 };
enum { SOUND_KNOCK = 0x0510 };
enum { BEETLE_STARTS = 0, BEETLE_WALKS = 1, BEETLE_TURNS_OVER = 2, BEETLE_ON_BACK = 3, BEETLE_HELD = 4, BEETLE_HELD_2 = 5, BEETLE_THROWN = 6, BEETLE_KICKS = 7, BEETLE_BEATEN = 8 };

/* $B3AA3E: twice as fast after each fall, at most 6 pixels */
static void beetle_gets_faster(u16 self)
{
    u16 speed = absolute(WALK_SPEED(self)) * 2;
    WALK_SPEED(self) = speed < 0x0600 ? speed : 0x0600;
}
NATIVE(0xB3AA3E, beetle_gets_faster, RTS, 0) { beetle_gets_faster(this_object()); }

static void beetle_state(u16 self, u16 state, u16 animation)
{
    OBJ_STATE(self) = state;
    start_animation(animation);
    leave_if_away();
}

/* $B3AA6E */
static void beetle_beaten(u16 self, u16 xspeed, u16 yspeed)
{
    OBJ_XTARGET(self) = xspeed;
    OBJ_XSPEED(self) = 0;
    OBJ_YSPEED(self) = yspeed;
    OBJ_MOVEMENT(self) = MOVE_FALL;
    OBJ_COLLIDES(self) = 0;
    OBJ_STATE(self) = BEETLE_BEATEN;
    start_defeat(0x0164);
    play_sound(SOUND_KNOCK);
    leave_if_away();
}
static u16 from_the_other(u16 xspeed) { return looks_left(other_object(OtherObject)) ? negate(xspeed) : xspeed; }

/* $B3A5BF: turned like the Kong that carries it; $B3A5F5: in their hands */
static void beetle_in_hands(u16 self)
{
    if (self != CarriedThing) return;
    set_bits(self + 0x12, ATTR_FLIP_X, OBJ_ATTR(active_kong()));
    hold_in_hands();
}
/* the same in five pieces */
static void turn_like_kong(void)
{
    u16 self = this_object();
    if (self == CarriedThing) set_bits(self + 0x12, ATTR_FLIP_X, OBJ_ATTR(active_kong()));
}
static void hold_if_carried(void) { if (this_object() == CarriedThing) hold_in_hands(); }
NATIVE(0xB3A5BF, turn_like_kong, RTS, A) { turn_like_kong(); if (CurObject == CarriedThing) cpu.a = OBJ_ATTR(CurObject); }
NATIVE(0xB3A5F5, hold_if_carried, RTS, 0) { hold_if_carried(); }
NATIVE(0xB3A5B9, beetle_in_hands, RTS, 0) { beetle_in_hands(this_object()); }
NATIVE(0xB3A5DA, beetle_in_hands_2, RTS, 0) { beetle_in_hands(this_object()); }
NATIVE(0xB3A5E1, beetle_in_hands_3, RTS, 0) { beetle_in_hands(this_object()); }

/* $B3A5E8: a speed to the side it goes to now */
NATIVE(0xB3A5E8, keep_direction, RTS, 0) { u16 self = this_object(); OBJ_XTARGET(self) = negative(OBJ_XTARGET(self)) ? negate(cpu.a) : cpu.a; }

static void beetle_put_down(u16 self)
{
    CarriedThing = 0;
    PATIENCE(self) = 0x0F;
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
}

static void beetle_walks(u16 self)
{
    bool hit = was_struck(STRIKES);
    if (!hit) { load_hit_box(); hit = kong_contact(0x5438); }
    u16 result = HitResult;
    if (hit && result == HIT_BEATEN) { beetle_beaten(self, from_the_other(0x0100), 0xF800); return; }
    if (hit && result != HIT_HURT_KONG) {
        play_sound(SOUND_KNOCK);
        OBJ_XTARGET(self) = 0;
        OBJ_XSPEED(self) = from_the_other(0x0100);
        OBJ_YSPEED(self) = 0xFA00;
        /* The original means to bounce the Kong back here (action $1E, speed $FF00), but loads the speed over the action: no such action, nothing
         * happens. The same slip is in two other states. */
        beetle_state(self, BEETLE_TURNS_OVER, 0x0164);
        return;
    }
    run_movement();
    run_animation();
    leave_if_away();
}

static void beetle_on_back(u16 self)
{
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    if (message & 1) {
        OBJ_STATE(self) = BEETLE_HELD;
        OBJ_COLLIDES(self) &= ~3;
        PATIENCE(self) = constant(10);
    }
    bool hit = was_struck(STRIKES);
    if (!hit) { load_hit_box(); hit = kong_contact(0x542C); }
    if (hit) { beetle_beaten(self, from_the_other(0x0100), 0xF800); return; }
    if (negative(--PATIENCE(self))) {
        OBJ_COLLIDES(self) = (OBJ_COLLIDES(self) & ~1) | 2;
        PATIENCE(self) = 0x0F;
        beetle_gets_faster(self);
        beetle_state(self, BEETLE_KICKS, 0x0167);
        return;
    }
    run_animation();
    run_movement_program(MOVE_WALK);
    leave_if_away();
}

static void beetle_held(u16 self)
{
    if (--PATIENCE(self) == 0) start_animation(0x0167);
    else if (OBJ_ANIMATION(self) == 0x0167 && negative(OBJ_YSPEED(self)) && OBJ_YSPEED(self) < 0xFC00) {      /* kicks itself free */
        CarriedThing = 0;
        PATIENCE(self) = 0x0F;
        OBJ_STATE(self) = BEETLE_KICKS;
        leave_if_away();
        return;
    }
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    if (message == MSG_CARRY || message == MSG_DROP) { beetle_put_down(self); beetle_state(self, BEETLE_ON_BACK, 0x0166); return; }
    beetle_in_hands(self);
    if (message == MSG_CARRY_2) { beetle_state(self, BEETLE_HELD_2, 0x0166); return; }
    load_hit_box();
    if (OBJ_TYPE(active_kong()) == 0xE8) W16(0x09E9) = W16(0x09D9) -= 8;       /* Dixie holds it higher: the box ends above her */
    if (strike(0x1020, 0x10)) {
        CarriedThing = 0;
        /* a bug: the speed upwards is not set, what counts is what strike() leaves in Y: the address of the thing that was hit, about +$0F00 */
        beetle_beaten(self, from_the_other(0xFB00), cpu.y);
        return;
    }
    run_animation();
    leave_if_away();
}

static void beetle_held_2(u16 self)
{
    run_animation();
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    if (message == MSG_DROP) {
        beetle_put_down(self);
        OBJ_STATE(self) = BEETLE_ON_BACK;
        leave_if_away();
        return;
    }
    if (message & 6) {
        OBJ_STATE(self) = BEETLE_THROWN;
        beetle_in_hands(self);
        OBJ_XTARGET(self) = negative(OBJ_XTARGET(self)) ? 0xFE00 : 0x0200;
        leave_if_away();
        return;
    }
    if (was_struck(STRIKES) || strike_with_box(0x1020, 0x10)) { beetle_beaten(self, from_the_other(0x0040), 0xFB00); return; }
    beetle_in_hands(self);
    leave_if_away();
}

static void beetle_thrown(u16 self)
{
    if (was_struck(STRIKES) || strike_with_box(0x1020, 8)) { beetle_beaten(self, half(half(OBJ_XSPEED(self))), 0xFB00); return; }
    run_movement_program(MOVE_WALK);
    if (OBJ_CONTACT(self) & 3) {
        EffectX = OBJ_X(self);
        EffectY = OBJ_Y(self) - 8 - !cpu.c;             /* the carry is what the movement program leaves */
        spawn(0x34);
        OBJ_XSPEED(self) = OBJ_XTARGET(self) = PATIENCE(self) = 0;
        beetle_gets_faster(self);
        play_sound(SOUND_KNOCK);
        beetle_state(self, BEETLE_KICKS, 0x0167);
        return;
    }
    run_animation();
    forget_if_away();
}

static void beetle_kicks(u16 self)
{
    if (!negative(PATIENCE(self) - 1)) PATIENCE(self)--;
    else {
        bool hit = was_struck(STRIKES);
        if (!hit) { load_hit_box(); hit = kong_contact(0x542B); }
        if (hit && HitResult == HIT_BEATEN) { beetle_beaten(self, from_the_other(0x0040), 0xFB00); return; }
        if (hit) PATIENCE(self) = 0x3C;
    }
    run_movement_program(MOVE_WALK);
    run_animation();
    if (OBJ_ANIMATION(self) == 0x0163) {
        OBJ_XTARGET(self) = forward(self, WALK_SPEED(self));
        OBJ_STATE(self) = BEETLE_WALKS;
    }
    leave_if_away();
}

/* $B3A739 */
static void beetle(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    ASSUME(KongAction < 0x100);                 /* numbers of actions; see beetle_walks() */
    u16 self = this_object();
    switch (state) {
    case BEETLE_STARTS:
        WALK_SPEED(self) = OBJ_XTARGET(self);
        OBJ_STATE(self)++;
        /* fall through */
    case BEETLE_WALKS: beetle_walks(self); break;
    case BEETLE_TURNS_OVER:
        run_movement_program(MOVE_WALK);
        run_animation();
        if (OBJ_ANIMATION(self) != 0x0164) {    /* lies: can be picked up */
            OBJ_STATE(self)++;
            OBJ_COLLIDES(self) |= 1;
            PATIENCE(self) = constant(8);
        }
        leave_if_away();
        break;
    case BEETLE_ON_BACK: beetle_on_back(self); break;
    case BEETLE_HELD:    beetle_held(self); break;
    case BEETLE_HELD_2:  beetle_held_2(self); break;
    case BEETLE_THROWN:  beetle_thrown(self); break;
    case BEETLE_KICKS:   beetle_kicks(self); break;
    case BEETLE_BEATEN:
        run_movement();
        run_animation();
        fall_away();
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xB3A739, beetle, OBJ, 0) { beetle(); }

/* ---- types $1AC and $1E8: an enemy with a barrel round it -----------------------------------------------------------------------------
 * $1AC is the barrel: it can be picked up like any other as long as it sleeps. When a Kong comes near, it makes the $1E8, which walks and carries the
 * barrel with it. PARTNER is the other one of the two. KIND says what it does to the Kongs. */
#define PARTNER(o) OBJ_42(o)
#define PLACE_Y(o) W8((o) + 0x44)               /* of the barrel from the enemy, signed */
#define PLACE_X(o) W8((o) + 0x45)
#define KIND(o)    OBJ_4E(o)
enum { KIND_EXPLODES = 0, KIND_PUSHES = 1, KIND_TAKES_BANANAS = 2, KIND_TAKES_LIFE = 3 };

/* $B3AC08 and once more $B3B815 */
static u16 sign_extend(u16 v) { return (u16)(s8)v; }
NATIVE(0xB3AC08, sign_extend, RTS, A | X | Y) { cpu.a = sign_extend(cpu.a); }
NATIVE(0xB3B815, sign_extend_2, RTS, A | X | Y) { cpu.a = sign_extend(cpu.a); }

/* $B3ABE2 */
void put_beside(u16 object, u16 owner)
{
    OBJ_Y(object) = OBJ_Y(owner) + sign_extend(PLACE_Y(object));
    OBJ_X(object) = OBJ_X(owner) + sign_extend(PLACE_X(object));
    set_bits(object + 0x12, ATTR_FLIP_X, OBJ_ATTR(owner));
}
NATIVE(0xB3ABE2, put_beside, RTS, X | Y | C)
{
    ASSUME(is_object(cpu.x) && is_object(cpu.y));
    cpu.c = (u32)sign_extend(PLACE_X(cpu.x)) + OBJ_X(cpu.y) > 0xFFFF;
    put_beside(cpu.x, cpu.y); }

static void remove_other(u16 self, u16 other)
{
    CurObject = other;
    remove_object();
    CurObject = self;
}

static void explode_sounds(void)
{
    play_sound(0x0414);
    play_sound(0x0615);
    spawn_hidden(0xE4);
    spawn_hidden(0xE6);
}

/* state 0, step 2: it sleeps */
static void barrel_enemy_sleeps(u16 self)
{
    bool breaks = was_struck(STRIKES) && HitResult == HIT_BEATEN;
    if (!breaks) {
        OBJ_MESSAGE(self) = W16(0x5E);          /* was_struck() takes the message out and leaves it there */
        if (was_picked_up()) return;
        u16 kong_does = OBJ_ANIM_FLAGS(active_kong()) & 0xE000;
        if (kong_does != 0xE000) {
            if (kong_does == 0xA000) { load_hit_box(); breaks = kong_contact(0x5004); }
            if (!breaks) { run_movement(); breaks = on_moving_floor(); }    /* the program looks for a Kong, and sets itself to 0 */
        }
        if (!breaks && (kong_does == 0xE000 || OBJ_MOVEMENT(self))) {
            fall(self);
            turn_by_constant();
            move_on_map();
            run_animation();
            leave_if_away();
            return;
        }
    }
    if (breaks) {
        if (KIND(self) == KIND_EXPLODES) explode_sounds();
        else { play_sound(0x051A); break_barrel(); }
        remove_object();
        return;
    }
    if (!spawn(OBJ_46(self))) return;           /* wakes */
    u16 enemy = NewObject;
    PARTNER(self) = enemy;
    PARTNER(enemy) = self;
    OBJ_44(self) = 0;
    OBJ_STATE(self) = 4;
    OBJ_COLLIDES(self) = 0;                     /* the original works out what would stay of it, and does not store it */
    OBJ_CONSTANTS(enemy) = OBJ_CONSTANTS(self);
    set_bits(enemy + 0x12, ATTR_FLIP_X, OBJ_ATTR(self));
    OBJ_48(enemy) = 0;
    KIND(enemy) = KIND(self);
    cpu.a = 0x01F4;
    call(0xB9D09B);                             /* starts the animation of NewObject */
}

/* $B3AA92 */
static void barrel_enemy(void)
{
    enum { WAITS = 0, HELD = 1, HELD_2 = 2, FLIES = 3, IS_WORN = 4 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case WAITS:
        ASSUME(step < 3);
        if (step == 2) { barrel_enemy_sleeps(self); break; }
        if (step == 0) { OBJ_X_FRACTION(self) = OBJ_22(self); OBJ_MOVEMENT(self) = 0x0C; }
        OBJ_XSPEED(self) = OBJ_XTARGET(self) = OBJ_XPUSH(self) = 0;
        OBJ_COLLIDES(self) |= 0x21;
        PARTNER(self) = 0;
        OBJ_STATE(self) = WAITS | 2 << 8;
        start_animation(0x02E2);
        break;
    case HELD_2: case FLIES:                    /* from now on it is a barrel like any other */
        OBJ_STATE(self) |= 0x8000;
        OBJ_TYPE(self) = KIND(self) == KIND_EXPLODES ? 0x1B8 : 0x1A4;
        /* fall through */
    case HELD:
        if (KIND(self) == KIND_EXPLODES) tnt_barrel(); else barrel();
        break;
    case IS_WORN: put_beside(self, other_object(PARTNER(self))); break;
    NOT_A_STATE;
    }
}
NATIVE(0xB3AA92, barrel_enemy, OBJ, 0) { ASSUME(is_object(PARTNER(this_object())) || (OBJ_STATE(CurObject) & 0xFF) != 4); barrel_enemy(); }

/* $B3AFD7: is the object nearer to the active Kong than dx and dy pixels? A slip of the original: above the Kong dx counts for the height too */
static bool within(u16 a, u16 b, u16 limit) { return a >= b ? (u16)(a - b) < limit : (u16)(b - a) <= limit; }
bool near_kong(u16 dx, u16 dy)
{
    u16 self = this_object(), kong = active_kong();
    W16(0x5E) = dx;
    W16(0x60) = dy;
    return within(OBJ_X(self), OBJ_X(kong), dx) && within(OBJ_Y(self), OBJ_Y(kong), OBJ_Y(self) >= OBJ_Y(kong) ? dy : dx);
}
NATIVE(0xB3AFD7, near_kong, RTS, C) { cpu.c = !near_kong(cpu.x, cpu.y); }
bool near_kong_across(u16 dx) { W16(0x5E) = dx; return within(OBJ_X(this_object()), OBJ_X(active_kong()), dx); }
bool near_kong_up(u16 dy)     { W16(0x5E) = dy; return within(OBJ_Y(this_object()), OBJ_Y(active_kong()), dy); }
NATIVE(0xB3B007, near_kong_x, RTS, X | C) { cpu.c = !near_kong_across(cpu.a); cpu.x = CurObject; }
NATIVE(0xB3B021, near_kong_y, RTS, X | C) { cpu.c = !near_kong_up(cpu.a); cpu.x = CurObject; }

/* $B3AF78: C set = it has ground to walk on */
static bool walker_is_safe(void)
{
    return !on_moving_floor() && !((OBJ_CONTACT(this_object()) & 1) && (OBJ_GROUND(CurObject) & 0x0100));
}
NATIVE(0xB3AF78, walker_is_safe, RTS, C | Y) { cpu.c = walker_is_safe(); }

/* $B3AF8F */
static void walker_thrown_off(void)
{
    u16 self = this_object();
    look_away_from(self, other_object(OtherObject));
    thrown_off(self, looks_left(self) ? 0x0100 : 0xFF00, 0xFA00);
    OBJ_STATE(self) = 4;
}
NATIVE(0xB3AF8F, walker_thrown_off, RTS, 0) { ASSUME(is_object(OtherObject)); walker_thrown_off(); }

/* $B3AF28: jumps back; after three times it rests longer */
static void walker_jumps_back(void)
{
    u16 self = this_object(), speed = OBJ_XSPEED(self);
    if (looks_left(self)) { if (speed == 0 || speed > 0xFE00) speed = 0xFE00; }
    else if (speed <= 0x0200) speed = 0x0200;
    OBJ_STATE(self) = 2;
    OBJ_XSPEED(self) = negate(speed);
    OBJ_XTARGET(self) = 0;
    bool third = (++OBJ_46(self) & 0xFF) >= 3;
    if (third) OBJ_46(self) = 0;
    OBJ_4C(self) = third ? 0x5A : 0x1E;
    OBJ_50(self) = 1;
    OBJ_YSPEED(self) = 0xFC00;
}
NATIVE(0xB3AF28, walker_jumps_back, RTS, C) { walker_jumps_back(); cpu.c = 0; }

/* $B3AFC2: only one thing knocked out of the Kongs exists at a time (the last one made goes); false = no room */
static bool knock_out(u16 self, u16 script)
{
    remove_other(self, NewObject);
    return spawn(script);
}
NATIVE(0xB3AFC2, knock_out, RTS, A | Y | C) { ASSUME(is_object(NewObject) && is_object(cpu.x)); cpu.c = !knock_out(cpu.x, cpu.y); cpu.y = NewObject; }

/* $B3AE72: bit 6 of what the active Kong's state is */
static u16 kong_flies(void) { return kong_state_flags() & 0x40; }
NATIVE(0xB3AE72, kong_flies, RTS, A | X | Y | Z) { cpu.a = kong_flies(); cpu.x = CurObject; cpu.y = ActiveKong; cpu.z = cpu.a == 0; }

/* $B3AE03: $FFFF = nothing, 0 = it has hit the Kong, 1 = it was driven out of its barrel */
static u16 walker_contact(void)
{
    u16 self = this_object();
    bool beaten = was_struck(STRIKES) != 0;
    if (!beaten) {
        if (OBJ_48(self)) { OBJ_48(self)--; return 0xFFFF; }
        load_hit_box();
        if (Invincible) return touched_by_invincible() ? 0 : 0xFFFF;
        u16 how = kong_flies() || (OBJ_COLLIDES(active_kong()) & 0x80) ? 0x5429 : KIND(self) == KIND_EXPLODES && OBJ_STATE(self) ? 0x4408 : 0x746B;
        cpu.x = self;                           /* X and Y are what the original leaves there; its callers go on with them */
        cpu.y = how == 0x5429 ? ActiveKong : KIND(self) ? KIND(self) : OBJ_STATE(self);
        if (!kong_contact(how)) return 0xFFFF;
        if (HitResult) { OBJ_48(self) = 0x0F; return 0; }
    }
    OBJ_STATE(self) = 3;
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = OBJ_XPUSH(self) = 0;
    OBJ_COLLIDES(self) &= 2;
    return 1;
}
NATIVE(0xB3AE03, walker_contact, RTS, A | X | Y | N | Z) { cpu.a = walker_contact(); set_nz(cpu.a); }

/* the counters are decimal numbers */
static u16 decimal_minus(u16 a, u16 b)
{
    u16 result = 0;
    int borrow = 0;
    for (int shift = 0; shift < 16; shift += 4) {
        int d = (a >> shift & 15) - (b >> shift & 15) - borrow;
        borrow = d < 0;
        result |= ((borrow ? d + 10 : d) & 15) << shift;
    }
    return result;
}
#define Bananas      W16(0x08BC)                /* decimal */
#define BananasToAdd W16(0x096D)                /* decimal: found, and still on their way to the counter (probably) */
#define Lives        W16(0x08BE)
#define LivesShown   W16(0x08C0)                /* probably */

/* $B3AE85: it has hit the Kong. true = it is gone or flies off, nothing more to do */
static bool walker_hits(void)
{
    if (Invincible) { walker_thrown_off(); return true; }
    u16 self = this_object(), kind = KIND(self);
    if (OBJ_STATE(self) == 0) { walker_jumps_back(); return false; }
    if (kind == KIND_EXPLODES) {
        remove_other(self, PARTNER(self));
        explode_sounds();
        remove_object();
        return true;
    }
    if (kind == KIND_TAKES_BANANAS && BananasToAdd && knock_out(self, 0x42)) {
        u16 lost = BananasToAdd < 0x10 ? BananasToAdd : 0x10;
        OBJ_4E(NewObject) = lost;
        BananasToAdd = decimal_minus(BananasToAdd, lost);
        Bananas = decimal_minus(Bananas, lost);
    }
    if (kind >= KIND_TAKES_LIFE && Lives && Lives == LivesShown && W16(0x19BC) < 3) {
        knock_out(self, 0x40);
        call(0xBEC678);                         /* one life less */
        OBJ_46(self) = 3;
    }
    walker_jumps_back();
    return false;
}
NATIVE(0xB3AE85, walker_hits, RTS, C) { ASSUME(is_object(OtherObject) && is_object(PARTNER(this_object())) && is_object(NewObject)); cpu.c = walker_hits(); }

/* $B3ADD9: both go when the Kongs are far away */
static void walker_leaves_if_far(void)
{
    if (near_kong(0x0200, 0x0100)) return;
    u16 self = this_object();
    CurObject = PARTNER(self);
    bool gone = is_away_near() && leave_now();
    CurObject = self;
    if (gone) remove_object();
}
NATIVE(0xB3ADD9, walker_leaves_if_far, RTS, 0) { ASSUME(is_object(PARTNER(this_object()))); walker_leaves_if_far(); }

/* $B3AD71 */
static void walker_moves(u16 self)
{
    fall(self);
    u16 target = OBJ_XTARGET(self), speed = OBJ_XSPEED(self);
    move_on_map();
    if (OBJ_XTARGET(self) != target) {          /* a wall has turned it: it does not turn, it bounces */
        OBJ_XTARGET(self) = target;
        OBJ_XSPEED(self) = speed;
        if (negative(speed ^ target)) OBJ_XSPEED(self) = half(speed);
        else { sound_if_near(0x051A); walker_jumps_back(); }
    }
    run_animation();
}

static void walker_chases(u16 self)
{
    if (OBJ_4A(self)) OBJ_ANIM_SPEED(self) = OBJ_4A(self);
    else if (OBJ_ANIM_SPEED(self) >= 0x0101) OBJ_ANIM_SPEED(self) -= 6;
    OBJ_4A(self) = 0;
    u16 way = OBJ_X(active_kong()) - OBJ_X(self);
    if (way >= 0x10 && way < 0xFFF0 && negative(way ^ OBJ_XTARGET(self))) OBJ_XTARGET(self) = negate(OBJ_XTARGET(self));
    bool turning = negative(OBJ_XTARGET(self) ^ OBJ_XSPEED(self));
    turn_xspeed(turning ? constant(8) >> 8 : constant(8) & 0xFF);
}

/* $B3AC15: type $1E8 */
static void walker(void)
{
    enum { STANDS_UP = 0, CHASES = 1, RESTS = 2, PULLS_IN = 3, THROWN_OFF = 4 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object(), partner = PARTNER(self);
    if (state != THROWN_OFF && !walker_is_safe()) { walker_thrown_off(); return; }
    switch (state) {
    case STANDS_UP: {
        u16 contact = walker_contact();
        if (contact == 1) OBJ_ANIM_SPEED(self) += OBJ_ANIM_SPEED(self) >> 1;
        else {
            if (contact == 0) walker_hits();
            fall(self);
            move_on_map();
            run_animation();
            if (OBJ_ANIMATION(self) == 0x01F5) {
                OBJ_46(self) = 0;
                OBJ_STATE(self)++;
                if ((OBJ_X(self) >= OBJ_X(active_kong())) != looks_left(self)) { OBJ_XTARGET(self) = 0; start_animation(0x01F6); }
            }
        }
        break;
    }
    case CHASES: {
        u16 anger = OBJ_46(self) + 0x0400;      /* high byte: a clock; each time round, one of the hits in the low byte is forgotten */
        if (anger < 0x0400 && (anger &= 0xFF)) anger--;
        OBJ_46(self) = anger;
        u16 contact = walker_contact();
        if (contact == 0 && walker_hits()) return;
        if (contact == 0xFFFF) walker_chases(self);
        walker_moves(self);
        break;
    }
    case RESTS: {
        u16 contact = walker_contact();
        if (contact == 0 && walker_hits()) return;
        if (contact == 0xFFFF) {
            if (!negative(--OBJ_4C(self)) || kong_flies()) turn_xspeed(8);
            else {
                OBJ_STATE(self) = CHASES;
                OBJ_XTARGET(self) = forward(self, constant(CONST_SPEED));
                OBJ_ANIM_SPEED(self) = 0x0200;
            }
        }
        walker_moves(self);
        break;
    }
    case PULLS_IN:                              /* only the barrel is left, and can be picked up */
        fall(self);
        move_on_map();
        run_animation();
        put_beside(partner, self);
        if (!OBJ_FRAME(self)) {
            OBJ_STATE(partner) = 0;
            OBJ_COLLIDES(partner) = OBJ_COLLIDES(self) & 2;
            remove_object();
        }
        return;
    case THROWN_OFF:
        run_movement();
        run_animation();
        put_beside(partner, self);
        if (is_away()) { remove_other(self, partner); remove_object(); }
        return;
    NOT_A_STATE;
    }
    put_beside(partner, self);
    walker_leaves_if_far();
}
NATIVE(0xB3AC15, walker, OBJ, 0) { ASSUME(is_object(PARTNER(this_object())) && is_object(NewObject)); walker(); }

/* ---- types $014, $1D4: moved by its program only ------------------------------------------------------------------------------------------- */
/* $B3B03B */
static void moved_by_program(void)
{
    Constants = OBJ_CONSTANTS(this_object());
    run_movement();
    run_animation();
}
NATIVE(0xB3B03B, moved_by_program, OBJ, 0) { moved_by_program(); }

/* ---- type $1D8: gets angry when it is jumped on, and runs --------------------------------------------------------------------------------------- */
#define ANGER(o)      OBJ_VISIBLE(o)            /* frames; the field is not used for drawing here */
#define NORMAL_SPEED(o) OBJ_4A(o)
#define RUN_TIME(o)   OBJ_4C(o)
#define RUN_ANIM(o)   OBJ_4E(o)
#define TURN_WAIT(o)  OBJ_22(o)
#define TURN_NEAR(o)  OBJ_28(o)                 /* does not turn when the Kong is as near as this */
enum { RUNNER_STARTS = 0, RUNNER_WALKS = 1, RUNNER_IS_HIT = 2, RUNNER_RUNS = 3, RUNNER_HAS_HIT = 4, RUNNER_BEATEN = 5 };

/* $B3B2DF: the hardware's multiplier */
u16 multiply8(u8 a, u8 b)
{
    reg8(0x4202, a);
    reg8(0x4203, b);
    u8 low = regr8(0x4216);
    return low | regr8(0x4217) << 8;
}
NATIVE(0xB3B2DF, multiply8, RTS, A | X) { cpu.a = multiply8(cpu.a, cpu.y); }

/* $B3B2BC: a 32nd nearer to the smaller number `to`. *there = it has got there */
static u16 decay(u16 value, u16 to, bool *there)
{
    Tmp32 = to;
    if (value < to) { *there = true; return to; }
    u16 more = Tmp34 = value - to;
    if (more < 0x20) { *there = true; return to; }
    value = more - (more >> 5) + to;
    *there = value == to;
    return value;
}
NATIVE(0xB3B2BC, decay, RTS, A | X | Y | C) { bool there; cpu.a = decay(cpu.a, cpu.y, &there); cpu.c = there; }

/* $B3B179: blinks between two palettes as long as it is angry */
static void runner_blinks(u16 self)
{
    if (!ANGER(self)) return;
    u16 left = --ANGER(self);
    if (!(left & 3)) { cpu.y = left & 4 ? 0x10 : 0x0E; set_palette(self, constant(cpu.y)); }
}
NATIVE(0xB3B179, runner_blinks, RTS, X | Y) { ASSUME(cpu.x == this_object()); runner_blinks(cpu.x); cpu.x = CurObject; }

/* $B3B28E: turns to the Kong, but not more often than every 20 frames */
void turn_to_kong(u16 self, u16 turning_animation)
{
    if (OBJ_ANIMATION(self) != turning_animation) {
        if (TURN_WAIT(self)) { TURN_WAIT(self)--; return; }
        u16 way = OBJ_X(active_kong()) - OBJ_X(self);
        if (way < TURN_NEAR(self)) return;
        u32 far = (u32)way + TURN_NEAR(self) + 1;
        if (far > 0xFFFF || !negative((u16)far ^ OBJ_XTARGET(self))) return;
        OBJ_XTARGET(self) = negate(OBJ_XTARGET(self));
    }
    TURN_WAIT(self) = 0x14;
}
NATIVE(0xB3B28E, turn_to_kong, RTS, 0) { ASSUME(cpu.x == this_object()); turn_to_kong(cpu.x, cpu.a); }

static void runner_beaten(u16 self, u16 other)
{
    if (other) look_away_from(self, other);
    thrown_off(self, looks_left(self) ? 0x0100 : 0xFF00, 0xF800);
    start_defeat(0x0174);
    OBJ_STATE(self) = RUNNER_BEATEN;
}

static void runner_jumped_on(u16 self)
{
    bool bounced = KongAction == 0x1E;          /* the Kong is to be thrown back: faster than usual */
    if (bounced) KongActionValue = negative(KongActionValue) ? 0xFE00 : 0x0200;
    u16 speed = constant(CONST_SPEED);
    if (negative(speed)) set_bits(self + 0x12, ATTR_FLIP_X, OBJ_XTARGET(self) >> 1);
    else set_bits(self + 0x12, ATTR_FLIP_X, (bounced ? OBJ_X(self) >= OBJ_X(other_object(OtherObject)) : negative(KongActionValue)) ? ATTR_FLIP_X : 0);
    OBJ_STATE(self) = RUNNER_IS_HIT;
    ANGER(self) = 0x3C;
    set_palette(self, constant(0x10));
    TURN_NEAR(self) = constant(CONST_SPEED);
    start_animation(0x0175);
}

/* $B3B194: C set = something has happened. `left_over` = register Y: when the moving floor beats it, the original looks at who has hit it, but there is
 * nobody, and Y is what was used last */
static bool runner_contact(u16 left_over)
{
    if (on_moving_floor()) { runner_beaten(this_object(), left_over); return true; }
    u16 self = this_object();
    if (!was_struck(STRIKES)) {
        load_hit_box();
        if (ANGER(self) && OBJ_STATE(self) == RUNNER_IS_HIT) return false;
        if (!kong_contact(ANGER(self) ? 0x4400 : 0x577B)) return false;
    }
    if (HitResult == HIT_BEATEN) runner_beaten(self, cpu.y);
    else if (HitResult == HIT_HURT_KONG) {
        if (ANGER(self) > 0x1E) ANGER(self) = 0x1E;
        OBJ_STATE(self) = RUNNER_HAS_HIT;
        start_animation(0x0176);
    } else runner_jumped_on(self);
    return true;
}
NATIVE(0xB3B194, runner_contact, RTS, C) { ASSUME(cpu.y < 0x1F00 || cpu.y >= 0xFF00); cpu.c = runner_contact(cpu.y); }

/* $B3B04D */
static void runner(void)
{
    u16 self = this_object();
    if ((FreezeFlags & 4) && OBJ_STATE(self) != RUNNER_HAS_HIT) return;
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 y = self;                               /* register Y, see runner_contact() */
    switch (state) {
    case RUNNER_STARTS:
        OBJ_48(self) = NORMAL_SPEED(self) = absolute(OBJ_XTARGET(self));
        ANGER(self) = 0;
        OBJ_STATE(self)++;
        break;
    case RUNNER_WALKS: break;
    case RUNNER_IS_HIT:
        if (OBJ_ANIMATION(self) != 0x0172) break;
        OBJ_48(self) = OBJ_XTARGET(self) = forward(self, multiply8(NORMAL_SPEED(self) >> 4, constant(8)));
        RUN_TIME(self) = constant(10);
        RUN_ANIM(self) = constant(12);
        OBJ_STATE(self) = RUNNER_RUNS;
        y = 0x0C;
        break;
    case RUNNER_RUNS: {
        bool normal = false;
        if (OBJ_ANIMATION(self) == 0x0172) OBJ_ANIM_SPEED(self) = RUN_ANIM(self);
        if (!negative(RUN_TIME(self))) RUN_TIME(self)--;
        else if (OBJ_XTARGET(self) == 0) y = NORMAL_SPEED(self);
        else {
            u16 speed = OBJ_XTARGET(self);
            speed = negative(speed) ? negate(decay(negate(speed), NORMAL_SPEED(self), &normal)) : decay(speed, NORMAL_SPEED(self), &normal);
            OBJ_XTARGET(self) = OBJ_48(self) = speed;
            if (normal) {
                OBJ_ANIM_SPEED(self) = 0x0100;
                ANGER(self) = 1;                /* gets its own colours back */
                runner_blinks(self);
                OBJ_STATE(self) = RUNNER_WALKS;
                break;
            }
            bool slow;
            y = 0x0100;
            RUN_ANIM(self) = decay(RUN_ANIM(self), 0x0100, &slow);
            if (RUN_ANIM(self) < 0x0180) { cpu.y = y; runner_blinks(self); y = cpu.y; }
        }
        if (!runner_contact(y)) {
            if (OBJ_MOVEMENT(self) == MOVE_WALK) turn_to_kong(self, 0x0173);
            run_movement();
            run_animation();
        }
        leave_if_away();
        return;
    }
    case RUNNER_HAS_HIT:
        cpu.y = self;
        runner_blinks(self);
        y = cpu.y;
        if (OBJ_ANIMATION(self) == 0x0172) {
            OBJ_48(self) = OBJ_XTARGET(self) = forward(self, NORMAL_SPEED(self));
            OBJ_STATE(self) = RUNNER_WALKS;
        }
        break;
    case RUNNER_BEATEN:
        run_movement();
        run_animation();
        fall_away();
        return;
    NOT_A_STATE;
    }
    if (!runner_contact(y)) { run_movement(); run_animation(); }
    leave_if_away();
}
NATIVE(0xB3B04D, runner, OBJ, 0) { runner(); }
