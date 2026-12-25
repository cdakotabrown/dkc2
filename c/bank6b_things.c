/* The other objects of the flying sword's fight: its shot, the hooks, the barrel to throw, its front half, and what is left of it: $B6DD63-$B6EC19. docs/bank6b.md */
#include "bank6b.h"
#include "level.h"

enum { THROW_MASK = 0x0200 };
#define KongInBarrel     W16(0x0D82)            /* object that holds the Kong */
#define CameraPush1      W16(0x0AEE)
#define CameraPush2      W16(0x0AF2)

static void push_kong_off(void) { cpu.a = 0x1E; cpu.y = 0xFE00; call(0xB3A600); }
static bool enter_hook(void)    { return call_carry(0xB39982); }
static void hold(void)          { call(0xB3A003); }

/* ---- the shot (type $2CC) ---------------------------------------------------------------------------------------------------------------------------------- */
enum { SOUND_FLIES = 0x066C, SOUND_BURSTS = 0x0679 };

/* the numbers for a line from the shot to GOAL_X, GOAL_Y. It is turned over when it flies to the right */
static void aim_shot(u16 shot)
{
    u16 x = GOAL_X(shot) - OBJ_X(shot), y = GOAL_Y(shot) - OBJ_Y(shot);
    LINE_DX(shot) = absolute(x);
    LINE_DIR_X(shot) = negative(x) ? 0xFFFF : 1;
    if (!negative(x)) OBJ_ATTR(shot) ^= ATTR_FLIP_X;
    LINE_DY(shot) = absolute(y);
    LINE_DIR_Y(shot) = negative(y) ? 0xFFFF : 1;
    aim_line(shot);
}

/* $B6DD63, called by the sword's animation with X = the picture in front: makes a shot at its point */
NATIVE(0xB6DD63, sword_shot, RTL, 0)
{
    ASSUME(is_object(cpu.x));
    u16 from = cpu.x;
    if (OBJ_VISIBLE(from) & HIDDEN) return;
    FightScratch = from;
    spawn(0xAA);
    u16 shot = other_object(NewObject), kong = active_kong();
    OBJ_X(shot) = OBJ_X(from) + (looks_left(other_object(Boss)) ? 0x29 : -0x29);
    u32 y = OBJ_Y(from) + 0xFFA6;
    OBJ_Y(shot) = y;
    GOAL_X(shot) = OBJ_X(kong);
    GOAL_Y(shot) = OBJ_Y(kong) + 0xFFEF + (y >> 16);        /* 17 pixels above their feet, 16 when the sword is not at the upper edge of the level */
    LINE_SPEED(shot) = b6(sword_numbers(true));
    aim_shot(shot);
}

static void burst_shot(u16 self)
{
    loop_sound(SOUND_FLIES, false);
    play_sound(SOUND_BURSTS);
    spawn_script(0x1528);
    u16 speed = LINE_SPEED(self) >>= 1;
    if (negative(LINE_DIR_X(self))) speed = negate(speed);
    OBJ_XSPEED(other_object(NewObject)) = speed << 8 | speed >> 8;          /* half as fast in the same direction */
    remove_object();
}

/* $B6DE34 */
static void shot(void)
{
    enum { LEFT = 0x0357, RIGHT = 0x06C0, TOP = 0x0160, BOTTOM = 0x02BA };
    if (remove_if_away()) { loop_sound(SOUND_FLIES, false); play_sound(SOUND_BURSTS); return; }
    u16 self = this_object();
    if (OBJ_MESSAGE(self)) { OBJ_MESSAGE(self) = 0; burst_shot(self); return; }
    load_hit_box();
    if (contact_keeps_side(0)) { OBJ_MESSAGE(self) = 0; burst_shot(self); return; }
    load_hit_box();
    if (touches_thing(0x0010)) {
        u16 other = other_object(OtherObject);
        if (OBJ_TYPE(other) == TYPE_BARREL && OBJ_STATE(other)) {           /* a Kong holds it before them */
            if (OBJ_STATE(other) < 3) CarriedThing = 0;
            thrown_flies_off(other);
            burst_shot(self);
            return;
        }
    }
    /* a line, but one pixel up or down (left or right) in turn */
    FightScratch = LINE_SPEED(self);
    if (!StepEvery) FightScratch++;
    ASSUME(FightScratch);
    bool wide = LINE_DX(self) > LINE_DY(self), even = LINE_DX(self) == LINE_DY(self);
    u16 length = wide ? LINE_DX(self) : LINE_DY(self);
    do {
        if (!even) {
            LINE_ERROR(self) -= LINE_SHORT(self);
            bool aside = negative(LINE_ERROR(self));
            if (aside) LINE_ERROR(self) += length;
            if (wide || aside) OBJ_X(self) += LINE_DIR_X(self);
            if (!wide || aside) OBJ_Y(self) += LINE_DIR_Y(self);
        } else { OBJ_X(self) += LINE_DIR_X(self); OBJ_Y(self) += LINE_DIR_Y(self); }
    } while (--FightScratch);
    OBJ_STATE(self) ^= 1;
    u16 aside = OBJ_STATE(self) ? 1 : 0xFFFF;
    if (wide) OBJ_Y(self) += aside; else OBJ_X(self) += aside;

    if (OBJ_X(self) < LEFT || OBJ_X(self) >= RIGHT || OBJ_Y(self) < TOP || OBJ_Y(self) >= BOTTOM) { burst_shot(self); return; }
    loop_sound(SOUND_FLIES, true);
    run_animation();
}
NATIVE(0xB6DE34, shot, OBJ, 0) { shot(); }

/* ---- the hooks (type $024): a barrel cannon that does not shoot ------------------------------------------------------------------------------------------------- */
enum { HOOK_HANGS = 0, HOOK_HAS_KONG = 1, HOOK_WAS_LEFT = 2, HOOK_COMES = 3, HOOK_SPRINGS = 4, HOOK_GOES = 5, HOOK_GONE_Y = 0x02E5, LEVEL_BIRD_AGAIN = 0x0D };
#define HOOK_WAIT(o)     OBJ_42(o)
#define HOOK_Y(o)        OBJ_46(o)              /* where it hangs */
#define HOOK_CAMERA(o)   OBJ_4E(o)              /* where the picture goes while a Kong hangs there: low byte x, high byte y; 0 = stays */

static void hook_moves(u16 how) { turn_yspeed(how); move_by_speed(); }

static void hook(void)
{
    u16 self = this_object(), boss = other_object(Boss);
    if (LevelNumber == LEVEL_BIRD_AGAIN && OBJ_STATE(boss) & BOSS_AWAY) { remove_object(); return; }
    bool stays = false;                         /* the first ones do not go when they are off the screen */
    if (negative(HOOK_Y(self))) {               /* from the level's list */
        call(0xBB8BE9);                         /* where the list has it: SpriteX, SpriteY */
        HOOK_Y(self) = SpriteY;
        if (FightFlags & FIGHT_HOOK_DOWN) { OBJ_Y(self) = SpriteY; OBJ_STATE(self) = HOOK_HANGS; stays = true; }
    }
    if (!stays) OBJ_STATE(boss) |= SWORD_HAS_HOOKS;
    ASSUME(OBJ_STATE(self) <= HOOK_GOES);
    bool leaves = FightFlags & FIGHT_LAST_HOOKS;
    switch (OBJ_STATE(self)) {
    case HOOK_COMES:
        if (OBJ_Y(self) >= HOOK_Y(self)) {
            play_sound(0x0566);
            OBJ_Y(self) = HOOK_Y(self);
            OBJ_YSPEED(self) = 0xFD00;
            OBJ_STATE(self) = HOOK_SPRINGS;
            if (FightFlags & FIGHT_LAST_HOOKS) FightFlags |= FIGHT_HOOK_DOWN;
        }
        hook_moves(3);
        leaves = (FightFlags & (FIGHT_LAST_HOOKS | FIGHT_HOOK_DOWN)) == (FIGHT_LAST_HOOKS | FIGHT_HOOK_DOWN);
        break;
    case HOOK_SPRINGS:
        if (OBJ_Y(self) >= HOOK_Y(self)) {
            OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
            OBJ_Y(self) = HOOK_Y(self);
            OBJ_STATE(self) = HOOK_HANGS;
        } else hook_moves(5);
        break;
    case HOOK_HANGS:
        if (!(OBJ_STATE(boss) & SWORD_HOOKS_GO)) { enter_hook(); leaves = FightFlags & FIGHT_LAST_HOOKS; break; }
        OBJ_STATE(self) = HOOK_GOES;
        OBJ_YTARGET(self) = 0x0A00;
        /* fall through */
    case HOOK_GOES:
        if (OBJ_Y(self) >= HOOK_GONE_Y) { remove_object(); return; }
        hook_moves(3);
        break;
    case HOOK_HAS_KONG:
        if (KongInBarrel == self) { if (HOOK_CAMERA(self)) { cpu.x = self; call(0xB398A7); } break; }
        CameraPush1 = CameraPush2 = 0;
        HOOK_WAIT(self) = 30;
        OBJ_STATE(self)++;
        break;
    case HOOK_WAS_LEFT:                         /* does not catch them again at once */
        if (!--HOOK_WAIT(self)) OBJ_STATE(self) = HOOK_HANGS;
        break;
    }
    if (leaves) leave_if_away();
}
NATIVE(0xB6E0F3, sword_hook, OBJ, 0) { hook(); }

/* ---- the barrel to throw (type $144) --------------------------------------------------------------------------------------------------------------------------- */
enum { BARREL_LIES = 0, BARREL_TAKEN = 1, BARREL_HELD = 2, BARREL_THROWN = 3, BARREL_REMOVE = 4, BARREL_REMOVE_2 = 5, BARREL_FLIES_OFF = 6 };
enum { LAVA_Y = 0x02C7, WALL_X = 0x06C9, LAYER_FRONT = 0xC8, SOUND_LAVA = 0x077E, SPLASH = 0x0152 };

/* $B6E55F: up and away from the Kong, or back from where it was flying */
void thrown_flies_off(u16 barrel)
{
    bool right = OBJ_STATE(barrel) >= BARREL_THROWN ? negative(OBJ_XSPEED(barrel)) : looks_left(active_kong());
    OBJ_XSPEED(barrel) = right ? 0x0400 : 0xFC00;
    OBJ_YSPEED(barrel) = 0xF610;
    OBJ_XTARGET(barrel) = 0;
    OBJ_YTARGET(barrel) = 0x1000;
    OBJ_STATE(barrel) = BARREL_FLIES_OFF;
}
NATIVE(0xB6E55F, thrown_flies_off, RTS, A | X) { ASSUME(is_object(cpu.x)); u16 x = cpu.x; thrown_flies_off(x); cpu.x = x; cpu.a = BARREL_FLIES_OFF; }
NATIVE(0xB6E55D, this_flies_off, RTS, A | X)   { thrown_flies_off(this_object()); cpu.x = CurObject; cpu.a = BARREL_FLIES_OFF; }

/* $B6E504 */
static bool barrel_was_taken(u16 self)
{
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    if (message != MSG_CARRY) return false;
    OBJ_STATE(self) = BARREL_TAKEN;
    OBJ_COLLIDES(self) &= ~3;
    return true;
}
NATIVE(0xB6E504, barrel_was_taken, RTS, C) { cpu.c = barrel_was_taken(this_object()); }

/* $B6E591: what the Kong who holds it wants */
static bool barrel_has_message(u16 self)
{
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    switch (message) {
    case MSG_CARRY:                             /* put down */
        OBJ_STATE(self) = BARREL_LIES;
        OBJ_COLLIDES(self) |= 3;
        OBJ_LAYER(self) = LAYER_FRONT;
        return true;
    case MSG_CARRY_2:
        OBJ_STATE(self) = BARREL_HELD;
        return true;
    case MSG_THROW: case MSG_THROW_2: {
        OBJ_STATE(self) = BARREL_THROWN;
        OBJ_LAYER(self) = LAYER_FRONT;
        u16 speed = constant(CONST_SPEED);
        if (negative(OBJ_XSPEED(self))) speed = negate(speed);
        OBJ_XTARGET(self) = speed;
        set_bits(self + 0x12, ATTR_FLIP_X, speed >> 1);
        start_animation(0x02FD);
        return true; }
    case MSG_DROP: case MSG_BREAK:
        CarriedThing = 0;
        thrown_flies_off(self);
        return true;
    }
    return false;
}
NATIVE(0xB6E591, barrel_has_message, RTS, A | C)
{
    u16 self = this_object(), message = OBJ_MESSAGE(self);
    cpu.c = barrel_has_message(self);
    if (message != MSG_THROW && message != MSG_THROW_2)      /* there it is what start_animation() leaves */
        cpu.a = !cpu.c || message == MSG_CARRY_2 ? message : message == MSG_CARRY ? LAYER_FRONT : BARREL_FLIES_OFF;
}

static void barrel_rolls(u16 self)
{
    OBJ_XTARGET(self) = 0;
    fall(self);
    turn_by_constant();
    move_on_map();
    if (OBJ_Y(self) >= LAVA_Y) { remove_object(); spawn(SPLASH); barrel_is_gone(); return; }
    if (remove_if_away()) { barrel_is_gone(); return; }
    u16 contact = OBJ_CONTACT(self);
    if (contact & 1 && (contact & 2 || OBJ_X(self) >= WALL_X)) { thrown_flies_off(self); return; }
    if (contact & 1 && OBJ_XSPEED(self) < 0x20) {           /* rolled to a stop (only when it rolled to the right) */
        OBJ_XTARGET(self) = OBJ_XSPEED(self) = 0;
        OBJ_STATE(self) = BARREL_LIES;
        OBJ_COLLIDES(self) = 0x0211;
        start_animation(0x02E3);
    } else {
        if (contact & 0x0202) {                 /* ran into something: turns back; two frames running: enough */
            if ((contact & 0x0202) == 0x0202) { thrown_flies_off(self); return; }
            OBJ_XSPEED(self) = OBJ_XTARGET(self) = looks_left(self) ? negate(constant(CONST_SPEED)) : constant(CONST_SPEED);
        }
        if (was_struck(THROW_MASK)) { thrown_flies_off(self); return; }
    }
    run_animation();
}

/* $B6E49E */
static void barrel_to_throw(void)
{
    cpu.db = 0xB6;
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) <= BARREL_FLIES_OFF);
    switch (OBJ_STATE(self)) {
    case BARREL_LIES:
        if (barrel_was_taken(self)) return;
        fall(self);
        turn_by_constant();
        move_on_map();
        run_animation();
        break;
    case BARREL_TAKEN: case BARREL_HELD:
        if (!CarriedThing && !OBJ_MESSAGE(self)) OBJ_MESSAGE(self) = MSG_DROP;
        if (barrel_has_message(self)) return;
        hold();
        run_animation();
        break;
    case BARREL_THROWN: barrel_rolls(self); break;
    case BARREL_REMOVE: case BARREL_REMOVE_2: remove_object(); break;
    case BARREL_FLIES_OFF:
        if (remove_if_away()) { barrel_is_gone(); return; }
        turn_xspeed(2);
        turn_yspeed(4);
        move_by_speed();
        run_animation();
        if (OBJ_Y(self) >= LAVA_Y) { remove_object(); spawn(SPLASH); play_sound(SOUND_LAVA); }
        break;
    }
}
NATIVE(0xB6E49E, barrel_to_throw, OBJ, 0) { u8 db = cpu.db; barrel_to_throw(); cpu.db = db; }

/* $B6E97C, type $17C: it comes down, bounces twice, and becomes type $144 by a script */
static void barrel_comes(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    u8 state = OBJ_STATE(self);
    ASSUME(state < 3);
    if (state == 2) { run_spawn_script(self, OBJ_4E(self)); return; }
    run_movement();
    if (OBJ_CONTACT(self) & 1) {
        if (!state) OBJ_YSPEED(self) = 0xFE00;
        OBJ_STATE(self)++;
        play_sound(0x064C);
    }
    run_animation();
}
NATIVE(0xB6E97C, barrel_comes, OBJ, 0) { barrel_comes(); }

/* ---- the front of the sword (type $2C8, BossPart) ------------------------------------------------------------------------------------------------------------------------- */
static void front_half(void)
{
    enum { CONTACT_HURTS = 0x0C7B, TOUCH_FRAMES = 20 };
    cpu.db = 0xB6;
    run_animation();
    u16 self = this_object();
    if (OBJ_STATE(active_kong()) == 5 || !HitsLeft) return;
    if (OBJ_STATE(self) & SWORD_HARD) {         /* nobody sets this bit in the half (probably) */
        if (TOUCH_PAUSE(self)) return;
        load_hit_box();
        if (contact_keeps_side(CONTACT_HURTS)) { push_kong_off(); TOUCH_PAUSE(self) = TOUCH_FRAMES; }
    } else if (OBJ_MESSAGE(self)) sword_is_hit();
    else {
        load_hit_box();
        cpu.a = 0x000B; call(0xBCFB8B);         /* one more box from the list */
        contact_keeps_side(0);
    }
}
NATIVE(0xB6E7A5, front_half, OBJ, 0) { u8 db = cpu.db; front_half(); cpu.db = db; }

NATIVE(0xB6E79E, animated_a, OBJ, 0) { run_animation(); }      /* type $2D0: the glow on the lava below it */
NATIVE(0xB6E9DD, animated_b, OBJ, 0) { run_animation(); }      /* type $2C4: PART, seen while it shoots */

/* ---- what is left of it --------------------------------------------------------------------------------------------------------------------------------------- */
/* $B6EA83: list in bank $BA: frames, target speeds, how fast they are reached (two numbers for turn_xspeed(), turn_yspeed()). $63 frames = the end */
#define PART_TIME(o)     OBJ_44(o)
#define PART_LIST(o)     OBJ_42(o)
void flying_part_steps(u16 object, u16 at)
{
    PART_TIME(object) = ba(at);
    OBJ_XTARGET(object) = ba(at + 2);
    OBJ_YTARGET(object) = ba(at + 4);
    OBJ_46(object) = ba(at + 6);
    OBJ_48(object) = ba(at + 8);
    PART_LIST(object) = at + 10;
}
NATIVE(0xB6EA83, flying_part_steps, RTS, X)     { ASSUME(is_object(cpu.x) && cpu.db == 0xBA); flying_part_steps(cpu.x, cpu.y); }
NATIVE(0xB6EA7F, flying_part_steps_far, RTL, X) { ASSUME(is_object(cpu.x) && cpu.db == 0xBA); flying_part_steps(cpu.x, cpu.y); }

/* $B6E9E4, type $2B0: the beaten sword flies off, falls into the lava, and the level is won */
static void beaten_sword(void)
{
    enum { LAST = 0x63, LAVA = 0x02F0 };
    if (!(FightFlags & FIGHT_WON)) return;
    cpu.db = 0xB6;
    u16 self = this_object();
    OBJ_VISIBLE(self) = 0;
    run_animation();
    if (!--PART_TIME(self)) {
        if (ba(PART_LIST(self)) == LAST) { call(0xBB8158); remove_object(); return; }
        flying_part_steps(self, PART_LIST(self));
    }
    turn_xspeed(OBJ_46(self));
    turn_yspeed(OBJ_48(self));
    move_by_speed();
    put_at(other_object(BossPart), self);
    if (OBJ_Y(self) < LAVA) return;
    remove_object();                            /* its address goes on being used: the last wait */
    CurObject = other_object(BossPart);
    remove_object();
    CurObject = self;
    spawn(0x0152);
    spawn(0x0154);
    spawn(0x0156);
    play_sound(0x076A);
    OBJ_Y(self) = 0;
    PART_TIME(self) = 15;
}
NATIVE(0xB6E9E4, beaten_sword, OBJ, 0) { u8 db = cpu.db; beaten_sword(); cpu.db = db; }
NATIVE(0xB6EAA4, beaten_part, OBJ, 0) { if (FightFlags & FIGHT_WON) { OBJ_VISIBLE(this_object()) = 0; run_animation(); } }

/* $B6EAB8, eight types: a piece that flies off and bounces on the ground until it lies */
#define PIECE_TOUCHED(o) OBJ_46(o)              /* its animation gets slower */
#define PIECE_LIES(o)    OBJ_48(o)
enum { SOUND_CLINK = 0x0567, LEVEL_61 = 0x61 };
/* true: it was fast enough to bounce */
static bool piece_bounces(u16 self, u16 slowest)
{
    PIECE_TOUCHED(self) = 1;
    u16 back = negate(OBJ_YSPEED(self));
    if (!negative(OBJ_YSPEED(self)) && OBJ_YSPEED(self) && back < slowest) { OBJ_YSPEED(self) = back; play_sound(SOUND_CLINK); return true; }
    PIECE_LIES(self)++;
    play_sound(SOUND_CLINK);
    return false;
}
/* $B6EC0A */
static void piece_turns_back(void)
{
    u16 self = this_object();
    OBJ_XSPEED(self) = negate(OBJ_XSPEED(self));
    OBJ_XTARGET(self) = 0;
    OBJ_42(self) = 3;
}
NATIVE(0xB6EC0A, piece_turns_back, RTS, X) { ASSUME(cpu.x == CurObject); piece_turns_back(); }

static void slow_animation(u16 self, u16 by)
{
    if (!PIECE_TOUCHED(self) || !OBJ_ANIM_SPEED(self)) return;
    u16 speed = OBJ_ANIM_SPEED(self) - by;
    if (!negative(speed)) OBJ_ANIM_SPEED(self) = speed;
}

static void piece(void)
{
    u16 self = this_object();
    if (!(FightFlags & FIGHT_WON) || PIECE_LIES(self)) return;
    OBJ_VISIBLE(self) = 0;
    if (LevelNumber == LEVEL_61) {              /* the other sword, over a floor from $0100 to $029F */
        bool lies = false;
        if (OBJ_Y(self) > 0x01C1) {
            OBJ_Y(self) = 0x01C1;
            lies = !piece_bounces(self, 0xFEC0);
        }
        if (!lies) {
            if (OBJ_X(self) < 0x0100) piece_turns_back();
            if (OBJ_X(self) >= 0x029F) piece_turns_back();
            slow_animation(self, 1);
        }
    } else {
        if (OBJ_Y(self) >= 0x0287 && OBJ_Y(self) < 0x0296 && OBJ_X(self) >= 0x060F) {       /* the ground at the right */
            if (!piece_bounces(self, 0xFF00)) return;
            OBJ_Y(self) = 0x0287;
        }
        if (OBJ_X(self) >= 0x06CC && OBJ_Y(self) >= 0x0250 && OBJ_Y(self) < 0x0296) {       /* the wall */
            OBJ_X(self) = 0x06CC;
            PIECE_TOUCHED(self) = 1;
            u16 back = negate(OBJ_XSPEED(self));
            if (back >= 0xFFC0) { PIECE_LIES(self)++; play_sound(SOUND_CLINK); return; }
            OBJ_XSPEED(self) = back;
            OBJ_XTARGET(self) = 0;
            OBJ_42(self) = 1;
        }
        slow_animation(self, 2);
    }
    if (OBJ_Y(self) >= 0x0297) OBJ_YTARGET(self) = 0x0500;
    turn_xspeed(OBJ_42(self));
    turn_yspeed(OBJ_44(self));
    move_by_speed();
    run_animation();
    if (negative(OBJ_YSPEED(self))) return;
    u16 y = OBJ_Y(self) - CameraYLessOne;
    if (!negative(y) && y >= 0x00E0) remove_object();
}
NATIVE(0xB6EAB8, piece, OBJ, 0) { piece(); }
