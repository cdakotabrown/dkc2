/* Barrels and other things a Kong picks up, carries and throws, and the barrels that shoot a Kong: $B3919D-$B3A036. docs/objects.md
 * A thing is told what to do by messages (OBJ_MESSAGE, MSG_...); the Kong's side is in area player. */
#include "objects.h"

enum { LIES = 0, HELD = 1, HELD_2 = 2, FLIES = 3 };
enum { SOUND_BURST = 0x051A, SOUND_BREAK = 0x061A };
#define NoFreeKongs   (W16(0x060B) & 1)     /* probably a cheat or a mode: barrels with a Kong in them vanish */
#define SecondKongHere (GameFlags & 0x4000)

/* how a flying or held thing hits others: strike(abilities, message) with the box of its picture. $B39E8D: $10, $B39E9C: 8, $B39EAB: $108, $B39BA5 */
bool strike_with_box(u16 abilities, u16 message) { load_hit_box(); return strike(abilities, message); }
NATIVE(0xB39E8D, hold_against, RTS, Y | C) { cpu.c = strike_with_box(0x1020, 0x10); }
NATIVE(0xB39E9C, hit_with_barrel, RTS, Y | C) { cpu.c = strike_with_box(0x1020, 8); }
NATIVE(0xB39EAB, hit_with_tnt, RTS, Y | C) { cpu.c = strike_with_box(0x1020, 0x108); }
NATIVE(0xB39BA5, hit_with_ball, RTS, C | X) { cpu.c = strike_with_box(0x0420, 8); }

static void burst(void)
{
    play_sound(SOUND_BURST);
    break_barrel();
    remove_object();
}

/* $B39F42: message $200 */
static void destroyed(void) { CarriedThing = 0; burst(); }

/* $B39F10 */
bool was_picked_up(void)
{
    u16 self = this_object(), message = OBJ_MESSAGE(self);
    if (!message) return false;
    OBJ_MESSAGE(self) = 0;
    if (message == MSG_BREAK) { destroyed(); return true; }
    if (message != MSG_CARRY) return false;
    OBJ_STATE(self) = HELD;
    OBJ_COLLIDES(self) &= ~3;               /* cannot be picked up twice */
    OBJ_XSPEED(self) = 0;
    OBJ_48(self) = 0xFFFF;
    start_barrel_animation(0x2EA);
    return true;
}
NATIVE(0xB39F10, was_picked_up, RTS, C) { cpu.c = was_picked_up(); }

/* $B39F8F, $B39FD4: it leaves the hands with the Kong's speed, and goes on with the speed of its kind */
static void let_go(u16 self, bool may_be_lost)
{
    enum { LOST = 7 };
    if (may_be_lost && OBJ_TYPE(self) == 0x1A8 && (kong_state_flags() & 1)) {       /* the Kong was hurt: the barrel falls out of the level */
        W8(self + 0x2E) = LOST;
        OBJ_XTARGET(self) = 0;
        OBJ_YSPEED(self) = 0xFD00;
        OBJ_XSPEED(self) = 0x0100;
        OBJ_ATTR(self) |= ATTR_PRIORITY;
    } else W8(self + 0x2E) = FLIES;
    OBJ_LAYER(self) = 0xC8;
    u16 speed = constant(CONST_SPEED);
    if (negative(OBJ_XSPEED(self))) speed = negate(speed);
    OBJ_XTARGET(self) = speed;
    set_bits(self + 0x12, ATTR_FLIP_X, speed >> 1);
    start_barrel_animation(0x2FA);
}

/* $B39F56 */
bool follow_orders(void)
{
    u16 self = this_object(), message = OBJ_MESSAGE(self);
    if (!message) {
        if (CarriedThing) { cpu.a = CarriedThing; return false; }
        let_go(self, true);
        return true;
    }
    OBJ_MESSAGE(self) = 0;
    switch (message) {
    case MSG_CARRY:                         /* put down */
        OBJ_STATE(self) = LIES;
        OBJ_COLLIDES(self) |= 3;
        OBJ_LAYER(self) = 0xC8;
        start_barrel_animation(0x2F2);
        return true;
    case MSG_CARRY_2: OBJ_STATE(self) = cpu.a = HELD_2; return true;
    case MSG_THROW: case MSG_THROW_2: let_go(self, false); return true;
    case MSG_DROP: let_go(self, true); return true;
    case MSG_BREAK: destroyed(); return true;
    }
    cpu.a = message;
    return false;
}
NATIVE(0xB39F56, follow_orders, RTS, C | A) { cpu.c = follow_orders(); }

/* $B3A007 */
void hold_in_hands(void)
{
    u16 self = this_object(), kong = active_kong();
    OBJ_X(self) = looks_left(kong) ? OBJ_X(kong) - CARRY_X : OBJ_X(kong) + CARRY_X;
    OBJ_Y(self) = OBJ_Y(kong) + CARRY_Y;
    OBJ_LAYER(self) = OBJ_LAYER(kong) + CARRY_LAYER;
}
NATIVE(0xB3A007, hold_in_hands, RTS, 0) { hold_in_hands(); }
NATIVE(0xB3A003, hold_in_hands_far, RTL, 0) { hold_in_hands(); }

static void fall_and_turn(void) { fall(this_object()); turn_by_constant(); }

static void lie_there(void)
{
    fall_and_turn();
    move_on_map();
    run_animation();
    leave_if_away();
}

/* held: true = it hit something with this message */
static bool held_against(u16 message)
{
    hold_in_hands();
    run_animation();
    if (!strike_with_box(0x1020, message)) return false;
    CarriedThing = 0;
    return true;
}

/* ---- type $1A4 ------------------------------------------------------------------------------------------------- */
/* $B39DCC: turns round at the first wall and bursts at the second one */
void barrel(void)
{
    int step;
    switch (state_table(&step)) {
    case LIES:
        if (OBJ_GROUND(CurObject) & 0x0100) burst();
        else if (!was_picked_up()) lie_there();
        break;
    case HELD:   if (!follow_orders() && held_against(0x10)) burst(); break;
    case HELD_2: if (!follow_orders() && held_against(8)) burst(); break;
    case FLIES: {
        fall_and_turn();
        move_on_map();
        u16 self = CurObject, walls = OBJ_CONTACT(self) & 0x0202;
        if (walls == 0x0202) { burst(); break; }
        if (walls) OBJ_XSPEED(self) = OBJ_XTARGET(self) = forward(self, constant(CONST_SPEED));
        if (strike_with_box(0x1020, 8) && (LevelNumber == 0x0D || OBJ_TYPE(OtherObject) == 0x1E8)) { burst(); break; }
        run_animation();
        if (step) remove_if_away(); else leave_if_away();
        break;
    }
    case -1: break;
    default: ASSUME(!"state 0-3");
    }
}
NATIVE(0xB39DCC, barrel, OBJ, 0) { barrel(); }

/* ---- type $1A8: the barrel with the second Kong in it ------------------------------------------------------------- */
static void set_kong_free(void)
{
    play_sound(SOUND_BURST);
    break_barrel();
    free_other_kong();
    remove_object();
}

/* $B39376 */
static void kong_barrel(void)
{
    enum { HANGS = 4, BURSTS = 5, HANGS_IF_NEEDED = 6, LOST = 7 };
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 8);
    switch (OBJ_STATE(self)) {
    case LIES:
        if (NoFreeKongs) remove_object();
        else if (LevelNumber == 0x62 && (OBJ_GROUND(self) & 0x0100)) burst();
        else if (!was_picked_up()) lie_there();
        break;
    case HELD:   if (!follow_orders() && held_against(0x10)) set_kong_free(); break;
    case HELD_2: if (!follow_orders() && held_against(8)) set_kong_free(); break;
    case FLIES:
        fall_and_turn();
        move_on_map();
        if ((OBJ_CONTACT(self) & 0x0101) == 0x0101 || strike_with_box(0x20, 8)) { set_kong_free(); break; }
        run_animation();
        if (is_away()) set_kong_free();
        break;
    case HANGS_IF_NEEDED:
        if (SecondKongHere) { remove_object(); break; }
        OBJ_STATE(self) = HANGS;
        /* fall through */
    case HANGS:                             /* bursts when a Kong touches it */
        if (NoFreeKongs) { remove_object(); break; }
        if (!SecondKongHere) {
            load_hit_box();
            if (touches_kong(0x10)) { set_kong_free(); break; }
        }
        run_animation();
        leave_if_away();
        break;
    case BURSTS: set_kong_free(); break;
    case LOST:
        fall_and_turn();
        move_by_speed();
        run_animation();
        remove_if_away();
        break;
    }
}
NATIVE(0xB39376, kong_barrel, OBJ, 0) { kong_barrel(); }

/* $B394A0: type $11C: stays on the type $1A8 in field $42 until that is picked up */
static void kong_barrel_sign(void)
{
    u16 self = this_object(), barrel = other_object(OBJ_42(self));
    if (OBJ_TYPE(barrel) != 0x1A8 || negative(OBJ_48(barrel))) { remove_object(); return; }
    OBJ_X(self) = OBJ_X(barrel);
    OBJ_Y(self) = OBJ_Y(barrel);
    run_animation();
    leave_if_away();
}
NATIVE(0xB394A0, kong_barrel_sign, OBJ, 0) { kong_barrel_sign(); }

/* ---- type $1B8: a barrel with TNT on it: bursts into two pieces ---------------------------------------------------------------------------- */
/* $B394CA */
void tnt_barrel(void)
{
    enum { SPECIAL = 0x3EAC };              /* field $4A: other pieces, and it never leaves */
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 6);
    bool bursts = false;
    switch (OBJ_STATE(self)) {
    case LIES:
        if (was_picked_up()) break;
        fall_and_turn();
        move_on_map();
        run_animation();
        if (OBJ_4A(self) != SPECIAL) leave_if_away();
        break;
    case HELD: case HELD_2:
        if (!follow_orders()) bursts = held_against(0x108);
        break;
    case FLIES:
        fall_and_turn();
        move_on_map();
        bursts = (OBJ_CONTACT(self) & 3) || strike_with_box(0x1020, 0x108);
        if (bursts) break;
        run_animation();
        leave_if_away();
        break;
    default: bursts = true;
    }
    if (!bursts) return;
    play_sound(0x0414);
    play_sound(0x0615);
    bool special = OBJ_4A(self) == SPECIAL;
    spawn_hidden(special ? 0xD8 : 0xD4);
    spawn_hidden(special ? 0xD6 : 0xD2);
    remove_object();
}
NATIVE(0xB394CA, tnt_barrel, OBJ, 0) { tnt_barrel(); }

/* ---- type $1BC: a small crate: bursts at the first thing it touches ---------------------------------------------------------------- */
/* $B39580 */
static void crate(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 4);
    switch (OBJ_STATE(self)) {
    case LIES: if (!was_picked_up()) lie_there(); break;
    case HELD: case HELD_2: if (!follow_orders() && held_against(8)) burst(); break;
    case FLIES:
        fall_and_turn();
        move_on_map();
        if ((OBJ_CONTACT(self) & 3) || strike_with_box(0x1020, 8)) { burst(); break; }
        run_animation();
        leave_if_away();
        break;
    }
}
NATIVE(0xB39580, crate, OBJ, 0) { crate(); }

/* ---- type $1B0: a cannon ball: stays whole ------------------------------------------------------------------------------------------- */
static void roll_and_lie(void)
{
    if (was_picked_up()) return;
    fall_and_turn();
    slide_on_slope();
    move_on_map();
    run_movement_program(0x1D);
    run_animation();
    leave_if_away();
}

static void fly_and_roll(void)
{
    OBJ_XTARGET(this_object()) = 0;
    fall_and_turn();
    move_on_map();
    run_movement_program(0x1D);
}

static bool came_to_rest(u16 self) { return !(OBJ_XSPEED(self) & 0xFFF0) && (OBJ_CONTACT(self) & 0x0101) == 0x0101; }

/* $B39AC3 */
static void cannon_ball(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 4);
    switch (OBJ_STATE(self)) {
    case LIES: roll_and_lie(); return;
    case HELD: case HELD_2:
        if (follow_orders()) return;
        hold_in_hands();
        run_animation();
        if (!strike_with_box(0x0420, 8)) return;
        CarriedThing = 0;
        carried_thing_is_gone(self);
        break;
    case FLIES:
        fly_and_roll();
        if (came_to_rest(self)) {
            play_sound(0x064C);
            OBJ_STATE(self) = LIES;
            OBJ_COLLIDES(self) |= 1;
            start_barrel_animation(0x2E0);
            leave_if_away();
            return;
        }
        if (strike_with_box(0x0420, 8)) break;
        run_animation();
        leave_if_away();
        return;
    }
    if (OBJ_TYPE(OtherObject) == 0x13C) { leave_now(); return; }            /* the cannon has it (probably) */
    play_sound(SOUND_BREAK);                                                /* bounces off */
    OBJ_XSPEED(self) = half(half(OBJ_XSPEED(self)));
    OBJ_XTARGET(self) = 0;
    OBJ_STATE(self) = LIES;
    OBJ_YSPEED(self) = 0xFA00;
    OBJ_COLLIDES(self) |= 1;
    start_barrel_animation(0x2E0);
}
NATIVE(0xB39AC3, cannon_ball, OBJ, 0) { cannon_ball(); }

/* ---- type $1C0: a treasure chest: something is in it --------------------------------------------------------------------------------------- */
#define CONTENT(o) OBJ_42(o)

/* $B39DB0: animals ($1-$4) that this level does not allow are left out: 0. The original's mask is a word where a byte is meant: for 1 it also tests bit 9, and so on. */
u16 allowed_content(u16 content)
{
    if (content == 0 || content >= 5) return content;
    return W16(0x0902) & rom16(0xB39DC7 + content) ? 0 : content;
}
NATIVE(0xB39DB0, allowed_content, RTL, A | X) { ASSUME(cpu.z == (cpu.a == 0)); cpu.a = allowed_content(cpu.a); }

/* $B39D42 */
static void open_crate(u16 self)
{
    play_sound(SOUND_BREAK);
    carried_thing_is_gone(self);
    remove_object();
    OBJ_TYPE(self) = 1;                     /* keeps its place for the pieces. Left like that if there is no room: see docs, bugs */
    CONTENT(self) = allowed_content(CONTENT(self));
    if (!spawn_script(rom16(0xFF18CE + CONTENT(self) * 2))) return;
    u16 content = NewObject;
    CONTENT(content) = CONTENT(self);
    OBJ_44(content) = OBJ_44(self);
    OBJ_46(content) = OBJ_46(self);
    OBJ_RANGE(content) = 0x22;
    u16 to_y = (u16)(OBJ_Y(active_kong()) + OBJ_Y(content)) >> 1, middle = CameraY + 0x70;
    OBJ_4E(content) = middle >= to_y ? middle : to_y;
    break_barrel();
    OBJ_TYPE(self) = 0;
}

/* $B39C9A */
static void treasure_chest(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 4);
    switch (OBJ_STATE(self)) {
    case LIES: roll_and_lie(); break;
    case HELD: case HELD_2: if (!follow_orders() && held_against(8)) open_crate(self); break;
    case FLIES:
        fly_and_roll();
        if (came_to_rest(self)) {
            OBJ_STATE(self) = LIES;
            OBJ_COLLIDES(self) |= 1;
        } else {
            if (strike_with_box(0x1020, 8)) { open_crate(self); break; }
            run_animation();
        }
        leave_if_away();
        break;
    }
}
NATIVE(0xB39C9A, treasure_chest, OBJ, 0) { treasure_chest(); }

/* ---- types $0CC, $2DC: what comes out, on its way to the ground --------------------------------------------------------------- */
/* $B39C39: becomes the thing itself */
static void become_content(void)
{
    u16 self = NewObject = this_object();
    give_back_palette(OBJ_ATTR(self));
    u16 content = CONTENT(self);
    ASSUME(content < 0x1C);                 /* the list has 28 scripts */
    run_spawn_script(self, rom16(0xFF1A8E + content * 2));
    self = NewObject;
    if (content == 0x13 && --OBJ_44(self) == 0) CONTENT(self) = OBJ_46(self);       /* the last one of several */
    OBJ_XPUSH(self) = 0;
    OBJ_PLACE(self) = 0;
}
NATIVE(0xB39C39, become_content, RTS, X) { become_content(); cpu.x = NewObject; }

/* $B39BCB */
static void content_moves(void)
{
    u16 self = this_object(), content = CONTENT(self);
    if (content == 0x1B) {
        move_by_speed();
        if (below(OBJ_Y(self), OBJ_Y(active_kong()))) return;
    } else {
        bool stops_in_air = content >= 8 && content < 0x0C && !negative(OBJ_YSPEED(self) - 0x0101) && OBJ_Y(self) >= OBJ_4E(self);
        if (!stops_in_air) { move_on_map(); return; }
    }
    OBJ_CONTACT(self) = 0x0101;
    OBJ_YSPEED(self) = 0;
}
NATIVE(0xB39BCB, content_moves, RTS, 0) { content_moves(); }

/* $B39BB4 */
static void falling_content(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 5);
    switch (OBJ_STATE(self)) {
    case 0:
        OBJ_STATE(self)++;
        /* fall through */
    case 1:
        fall(self);
        content_moves();
        if ((OBJ_CONTACT(self) & 0x0101) == 0x0101) OBJ_STATE(self)++;
        else if (CONTENT(self) != 0x10) remove_if_away();
        break;
    case 2: become_content(); break;
    case 3:
        run_movement();
        if (!negative(OBJ_YSPEED(self))) OBJ_STATE(self)++;
        break;
    case 4:
        run_animation();
        run_movement();
        load_hit_box();
        if (!call_carry(0xBEBE6D)) break;                   /* a Kong or an animal has it */
        become_content();
        CurObject = NewObject - OBJECT_SIZE;                /* so that the loop runs it at once */
        break;
    }
}
NATIVE(0xB39BB4, falling_content, OBJ, 0) { falling_content(); }

/* ---- type $14C: a barrel that shoots the Kongs ------------------------------------------------------------------------------------- */
#define KongInBarrel   W16(0x0D82)          /* the barrel that has a Kong, 0 = none */
#define CameraPush1    W16(0x0AEE)          /* area player: how far the picture runs ahead (probably) */
#define CameraPush2    W16(0x0AF2)
#define CameraSpeedX   W16(0x0AEA)
#define CameraSpeedY   W16(0x0AF0)
#define CAMERA_AHEAD(o) OBJ_4E(o)           /* where the picture goes while a Kong is inside: low byte x, high byte y; 0 = stays */
enum { ACTION_ENTER_BARREL = 0x0D };

static void camera_ahead(u16 barrel)
{
    u16 ahead = CAMERA_AHEAD(barrel);
    CameraPush2 = (ahead & 0xFF00) + 0x3C00 - (CameraSpeedY >> 1);
    Tmp32 = CameraSpeedX >> 1;
    CameraPush1 = (u16)(ahead << 8) + 0x4000 - Tmp32;
}
NATIVE(0xB398AB, camera_ahead, RTS, 0) { ASSUME(is_object(cpu.x)); camera_ahead(cpu.x); }
NATIVE(0xB398A7, camera_ahead_far, RTL, 0) { native_camera_ahead(); }

/* $B39A5F: result A and the zero flag */
NATIVE(0xB39A5F, thrower_waits, RTS, A | Z) { cpu.a = kong_state_flags() & 0x80; cpu.z = cpu.a == 0; }

/* What the player's code calls through $0A8A when the Kong's action starts. CurObject is the barrel */
enum { KONG_ENTERS_BARREL = 0x3C, KONG_IN_BARREL = 0x71, KONG_LEAVES_BARREL = 0x22, ANIMATION_IN_BARREL = 0x42 };
static void put_in_barrel(u16 kong)
{
    OBJ_X(kong) = OBJ_X(W16(0x0D82));
    OBJ_Y(kong) = OBJ_Y(W16(0x0D82)) + 0x17;
    cpu.a = ANIMATION_IN_BARREL; call(0xB9D0B8);
}
/* $B398D7: the thrown Kong is caught */
NATIVE(0xB398D7, other_kong_enters, RTL, 0)
{
    EffectX = KongActionValue;
    EffectY = KongActionValue2;
    spawn(0x34);
    u16 barrel = W16(0x0D82) = this_object();
    OBJ_ATTR(barrel) &= ~ATTR_FLIP_X;
    call(0xB3DF3C);                             /* seen again */
    call(0xB880A2);                             /* CurObject = the other Kong */
    u16 kong = CurObject;
    OBJ_STATE(kong) = KONG_IN_BARREL;
    OBJ_LAYER(kong) = 0xD8;
    OBJ_42(kong) = W16(0x0A84);
    put_in_barrel(kong);
    be_active_kong();
    call(0xB8A57C);                             /* what the thrower does now */
}
/* $B3992E: the active Kong goes in */
NATIVE(0xB3992E, active_kong_enters, RTL, 0)
{
    u16 barrel = W16(0x0D82) = this_object();
    OBJ_STATE(barrel) = 1;
    call(0xB3DF3C);
    OBJ_ATTR(barrel) &= ~ATTR_FLIP_X;
    be_active_kong();
    u16 kong = CurObject;
    OBJ_STATE(kong) = KONG_ENTERS_BARREL;
    put_in_barrel(kong);
    u16 other = OtherKong;
    if (OBJ_STATE(other) == KONG_IN_BARREL) {   /* the other was in it: out again */
        OBJ_STATE(other) = KONG_LEAVES_BARREL;
        cpu.a = 0x1F; cpu.x = 0x42; cpu.y = 0; call(0xB8D8D1);
    }
}

/* $B39986: true = a Kong has been caught. $0A8A: what the player's code calls when the action starts */
bool enter_barrel_cannon(void)
{
    enum { ACTIVE_ENTERS = 0x992E, OTHER_ENTERS = 0x98D7, INSIDE = 0x71 };
    if (CarriedThing | AnimalType) return false;
    u16 callback = ACTIVE_ENTERS;
    load_hit_box();
    if (OBJ_STATE(other_kong()) == INSIDE) {
        if (!touches_kong(8) || !(W16(0x09F5) & 0x0406)) return false;
    } else {
        if (!touches_player(8) || !(W16(0x09F5) & 0x0406)) return false;
        if (OtherObject == OtherKong) callback = OTHER_ENTERS;              /* the thrown Kong */
        else if (kong_state_flags() & 0x80) return false;                   /* the thrower waits for it */
    }
    if (!ask_kong_action(ACTION_ENTER_BARREL)) return false;
    W16(0x0A8A) = callback;
    W16(0x0A8C) = 0xB3;
    call(0xBCFEC8);                                                         /* the two boxes to $D9 and $E1 */
    call(0xBCFEE0);
    effect_place();
    KongActionValue = EffectX;
    KongActionValue2 = EffectY;
    return true;
}
/* the barrel is one of the objects: with an invented one in the stack page ($010D) its boxes are read from the original's own pushes, which the C does not have */
NATIVE(0xB39986, enter_barrel_cannon, RTS, C) { ASSUME(is_object(CurObject)); cpu.c = enter_barrel_cannon(); }
NATIVE(0xB39982, enter_barrel_cannon_far, RTL, C) { ASSUME(is_object(CurObject)); cpu.c = enter_barrel_cannon(); }

/* $B39857 */
static void barrel_cannon(void)
{
    enum { EMPTY = 0, LOADED = 1, SHOT = 2 };
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 3);
    switch (OBJ_STATE(self)) {
    case EMPTY:
        enter_barrel_cannon();
        leave_if_away();
        break;
    case LOADED:
        if (KongInBarrel == self) {
            if (CAMERA_AHEAD(self)) { W16(0x0AB8) |= 0xC000; camera_ahead(self); }
        } else {
            CameraPush1 = CameraPush2 = 0;
            OBJ_42(self) = 0x1E;
            OBJ_STATE(self)++;
        }
        break;
    case SHOT:                              /* does not catch the same Kong again */
        if (--OBJ_42(self) == 0) OBJ_STATE(self) = EMPTY;
        leave_if_away();
        break;
    }
}
NATIVE(0xB39857, barrel_cannon, OBJ, 0) { barrel_cannon(); }

/* ---- type $150: makes invincible for OBJ_42 frames ---------------------------------------------------------------------------------- */
/* $B39A6F */
static void invincibility_barrel(void)
{
    load_hit_box();
    if (!touches_player(0x10)) { run_animation(); leave_if_away(); return; }
    u16 self = W16(0x19A8) = this_object();
    be_active_kong();
    protect_kong(self, OBJ_42(self));
    if (!Invincible) { spawn_hidden(0); Invincible = NewObject; }
    CurObject = self;
    remove_object();
    OBJ_TYPE(self)++;                       /* keeps its place for the pieces */
    break_barrel();
    OBJ_TYPE(self) = 0;
}
NATIVE(0xB39A6F, invincibility_barrel, OBJ, 0) { invincibility_barrel(); }

/* $B39AC0: type $1C8 */
NATIVE(0xB39AC0, only_stands_there, OBJ, 0) { leave_if_away(); }

/* ---- type $148: a crate with the shape of an animal on it, broken from outside ----------------------------------------------------------------------------------- */
enum { STANDS = 0, BROKEN = 1, FALLS_APART = 2, STANDS_3 = 3, BROKEN_BY_FLOOR = 4 };

static void remember_broken(u16 number)     /* $B39845 */
{
    if (number) W16(0x9128 + (u16)(number * 2)) |= 0x80;                   /* what reads it is open */
}
NATIVE(0xB39845, remember_broken, RTS, X) { ASSUME(cpu.z == (cpu.a == 0) && cpu.a < 0x100); remember_broken(cpu.a); cpu.x = CurObject; }

/* $B3979B */
static void break_if_hit(void)
{
    u16 self = this_object(), state;
    if (OBJ_GROUND(self) & 0x0100) state = BROKEN_BY_FLOOR;
    else {
        if (!was_struck(0x0118)) { load_hit_box(); if (!kong_contact(0x15CC)) return; }
        state = BROKEN;
    }
    OBJ_STATE(self) = state;
    OBJ_COLLIDES(self) = 0;
    OBJ_MESSAGE(self) = 0;
    OBJ_42(self) = OBJ_ANIMATION(self);
    start_animation(0x02B1);
    play_sound(0x0439);
    play_sound(0x053B);
    play_sound(0x063C);
    play_sound(0x073A);
    remember_broken(OBJ_PARAMETER(self));
}
NATIVE(0xB3979B, break_if_hit, RTS, C) { break_if_hit(); cpu.c = 0; }

/* $B39788 */
static void animal_crate(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 5);
    switch (OBJ_STATE(self)) {
    case STANDS:
        break_if_hit();
        move_on_map();
        leave_if_away();
        break;
    case BROKEN: case BROKEN_BY_FLOOR: run_animation(); break;
    case FALLS_APART: run_animation(); remove_if_away(); break;
    case STANDS_3:
        load_hit_box();
        if (!touches_player(8)) { move_on_map(); leave_if_away(); break; }
        self = CurObject;
        OBJ_COLLIDES(self) = 0;
        OBJ_MESSAGE(self) = 0;
        OBJ_STATE(self) = BROKEN;
        OBJ_42(self) = OBJ_ANIMATION(self);
        start_animation(0x02B1);
        break;
    }
}
NATIVE(0xB39788, animal_crate, OBJ, 0) { animal_crate(); }

/* $B39739: types $060, $064, $240, $244: the pieces */
static void falling_piece(void)
{
    u16 self = this_object(), speed = OBJ_YSPEED(self) + 0x40;
    if (!negative(speed) && !below(speed, 0x0800)) speed = 0x0800;
    OBJ_YSPEED(self) = speed;
    move_by_speed();
    run_animation();
    remove_if_away();
}
NATIVE(0xB39739, falling_piece, OBJ, 0) { falling_piece(); }
