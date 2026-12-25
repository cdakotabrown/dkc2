/* Enemies of the second half of bank $B3: $1E0, $25C with its hook $260, $208 with its spikes $058, $204, $2E4 with what it throws ($2E8).
 * docs/things.md. The numbers of a kind come from its spawn script, not from the constants. */
#include "things.h"

/* a common end: struck by a weapon or jumped on by a Kong it looks back and flies off; the moving floor throws it off as it stands. true = beaten */
static void beaten(u16 self, u16 animation, u16 state)
{
    flies_off_backwards(self);
    start_defeat(animation);
    OBJ_STATE(CurObject) = state;
}
static void falls_out(void) { run_movement(); run_animation(); fall_away(); }

#define SEES_ACROSS(o)  OBJ_4C(o)               /* for sees_kong() */
#define SEES_UP_DOWN(o) OBJ_4E(o)
static bool sees_on_ground(u16 self) { return sees_kong_on_ground(SEES_ACROSS(self), SEES_UP_DOWN(self)) != NOT_SEEN; }

/* ---- type $1E0: two swords: runs at a Kong, strikes, and then its swords stick in the ground --------------------------------------------- */
#define SWORD_BLOWS(o)  W8((o) + 0x1D)          /* blows left, of OBJ_VISIBLE's low byte */
#define SWORD_WALK(o)   OBJ_48(o)               /* its speed when it walks */
#define SWORD_AIM(o)    OBJ_50(o)               /* x of the Kong when it saw them */
#define SWORD_PAUSE(o)  W8((o) + 0x4B)          /* ... of OBJ_4A's low byte */
enum { SWORD_WALKS = 0, SWORD_SEES = 1, SWORD_TURNS = 2, SWORD_STRIKES = 3, SWORD_STUCK = 4, SWORD_RESTS = 5, SWORD_WALKS_ON = 6, SWORD_BEATEN = 7 };

/* $B3C62A */
static bool sword_beaten(u16 how)
{
    ContactHow = how;
    u16 self = this_object();
    if (!on_moving_floor()) {
        bool hit = was_struck(STRIKES);
        if (!hit) {
            load_hit_box();
            if (OBJ_STATE(self) == SWORD_STUCK) { cpu.a = 0x0D; call(0xBCFB7A); }      /* and a second box */
            hit = kong_contact(ContactHow);
        }
        if (!hit) return false;
        if (HitResult != HIT_BEATEN) {
            play_sound(0x051E);
            SWORD_PAUSE(self) = 0;
            SWORD_BLOWS(self) = 3;
            return false;
        }
        look_back_at(self);
    }
    beaten(self, 0x016E, SWORD_BEATEN);
    return true;
}
NATIVE(0xB3C62A, sword_beaten, RTS, C) { cpu.c = sword_beaten(cpu.a); }

/* state 3, $B3C57E: runs to the Kong, unless it stands there */
static void sword_attacks(u16 self)
{
    u16 away = OBJ_X(self) - OBJ_X(active_kong());
    OBJ_XTARGET(self) = away < 0x20 || away >= 0xFFE0 ? 0 : half(OBJ_XTARGET(self));
    OBJ_XSPEED(self) = 0;
    SWORD_BLOWS(self) = OBJ_VISIBLE(self) & 0xFF;
    OBJ_STATE(self) = SWORD_STRIKES;
    start_animation(0x016D);
}
static bool near_across(u16 dx, u16 limit) { return dx < limit || dx >= (u16)-limit; }

/* `counter_of`: whose word $48 is looked at; see SWORD_WALKS_ON */
static void sword_walks(u16 self, u16 counter_of)
{
    if (!SWORD_WALK(counter_of)) SWORD_WALK(counter_of) = OBJ_XTARGET(counter_of);
    if (sword_beaten(0x54A0)) return;
    run_movement();
    run_animation();
    if (!sees_on_ground(self)) return;
    SWORD_PAUSE(self) = OBJ_4A(self) & 0xFF;
    OBJ_STATE(self)++;
}

static void sword_sees(u16 self)
{
    if (sword_beaten(0)) return;
    OBJ_STATE(self)++;
    SWORD_AIM(self) = OBJ_X(active_kong());
    u16 dx = SWORD_AIM(self) - OBJ_X(self);
    Tmp32 = dx;
    if (negative(dx) != looks_left(self)) start_animation(0x016B);         /* turns first */
    else if (near_across(dx, 0x40)) sword_attacks(self);
    else start_animation(0x016C);
}

/* $B3C4CE */
static void swordsman(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case SWORD_WALKS: sword_walks(self, self); break;
    case SWORD_SEES:  sword_sees(self); break;
    case SWORD_TURNS:
        if (sword_beaten(0)) break;
        run_movement_program(MOVE_WALK);
        if (OBJ_ANIMATION(self) == 0x016C && near_across(SWORD_AIM(self) - OBJ_X(self), 0x40)) sword_attacks(self);
        else run_animation();
        break;
    case SWORD_STRIKES: case SWORD_STUCK:       /* the animation counts the blows and changes the state */
        if (sword_beaten(0)) break;
        run_movement_program(MOVE_WALK);
        run_animation();
        break;
    case SWORD_RESTS:
        if (sword_beaten(0x5428)) break;
        run_movement_program(0x2A);
        run_animation();
        break;
    case SWORD_WALKS_ON: {
        u16 speed = looks_left(self) != negative(SWORD_WALK(self)) ? negate(SWORD_WALK(self)) : SWORD_WALK(self);
        OBJ_XTARGET(self) = OBJ_XSPEED(self) = speed;
        if ((OBJ_MOVEMENT(self) & 0xFF) == 0x23) OBJ_XSPEED(self) = 0;
        OBJ_X_FRACTION(self) = 0;
        if (!SWORD_BLOWS(self)) { OBJ_STATE(self) = SWORD_WALKS; sword_walks(self, self); break; }
        if (sees_on_ground(self)) { OBJ_STATE(self) = SWORD_SEES; sword_sees(self); break; }
        OBJ_STATE(self) = SWORD_WALKS;
        sword_walks(self, active_kong());       /* a slip of the original: register Y is the Kong now, so the Kong's $48 gets their $26 if it was 0 */
        break;
    }
    case SWORD_BEATEN: falls_out(); return;
    NOT_A_STATE;
    }
    leave_if_away();
}
NATIVE(0xB3C4CE, swordsman, OBJ, 0) { swordsman(); }

/* ---- type $25C: throws a hook that comes back ($260) ------------------------------------------------------------------------------------------
 * States 0 to 3: walks or stands, sees a Kong, throws, waits. States 5 to 9: the same when the floor rises from below: it waits for the picture to come
 * up to it and then throws every OBJ_4E frames, whether it sees somebody or not. */
#define HOOK(o)         OBJ_50(o)               /* the hook that is out; of the hook: who has thrown it, 0 = lost */
#define HOOK_REST(o)    OBJ_4A(o)               /* low byte: frames left; high byte: how many */
#define HOOK_FROM(o)    OBJ_4C(o)               /* states 5-9: only when the picture is above this place */
#define HOOK_EVERY(o)   OBJ_4E(o)               /* states 5-9: frames; bit 15 = does not turn */
#define HOOK_TIME(o)    OBJ_PARAMETER(o)
enum { HOOKER_LOOKS = 0, HOOKER_THROWS = 1, HOOKER_RESTS = 2, HOOKER_RESTS_2 = 3, HOOKER_BEATEN = 4,
       HOOKER_2_STARTS = 5, HOOKER_2_WAITS = 6, HOOKER_2_THROWS = 7, HOOKER_2_RESTS = 8, HOOKER_2_RESTS_2 = 9 };
enum { HOOKER_STANDS = 0x01ED, HOOKER_WALKS = 0x01EE, HOOKER_TURNS = 0x01F0, HOOKER_THROW = 0x01F1 };

/* $B3C878 */
static bool hooker_beaten(void)
{
    u16 self = this_object();
    if (!on_moving_floor()) {
        if (!struck_or_touched(0x5428) || HitResult != HIT_BEATEN) return false;
        look_back_at(self);
    }
    beaten(self, 0x01F2, HOOKER_BEATEN);
    if (HOOK(self)) HOOK(other_object(HOOK(self))) = 0;
    return true;
}
NATIVE(0xB3C878, hooker_beaten, RTS, C | X) { ASSUME(!HOOK(this_object()) || is_object(HOOK(CurObject))); cpu.c = hooker_beaten(); }

static void hooker_acts(u16 self, u16 animation) { start_animation(animation); OBJ_STATE(self)++; }

static void hooker_looks(u16 self)
{
    if (!hooker_beaten()) {
        int seen = sees_kong(SEES_ACROSS(self), SEES_UP_DOWN(self));
        if (seen == NOT_SEEN) { run_movement(); run_animation(); }
        else hooker_acts(self, seen == SEEN_BEHIND && (SEES_ACROSS(self) & 0xFF) ? HOOKER_TURNS : HOOKER_THROW);
    }
    leave_if_away();
}

static void hooker_2_waits(u16 self)
{
    if (negative(--HOOK_TIME(self))) hooker_acts(self, HOOKER_THROW);
    else if (!negative(HOOK_EVERY(self)) && HOOK_TIME(self) < 0x0C && (OBJ_X(self) >= OBJ_X(active_kong())) != looks_left(self)) hooker_acts(self, HOOKER_TURNS);
    else { run_movement(); run_animation(); }
    leave_if_away();
}

/* the same for both kinds: true = the pause is over */
static bool hooker_rests(u16 self, bool begins)
{
    if (begins) {
        HOOK_REST(self) |= (u16)(HOOK_REST(self) << 8 | HOOK_REST(self) >> 8);
        if (!HOOK_REST(self)) return true;
        hooker_acts(self, HOOKER_STANDS);
        return false;
    }
    if (!(HOOK_REST(self) & 0xFF)) return true;
    HOOK_REST(self)--;
    return false;
}

/* $B3C71D */
static void hook_thrower(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    bool second = state >= HOOKER_2_STARTS;
    switch (state) {
    case HOOKER_LOOKS: hooker_looks(self); return;
    case HOOKER_RESTS: case HOOKER_RESTS_2: case HOOKER_2_RESTS: case HOOKER_2_RESTS_2: {
        bool begins = state == HOOKER_RESTS || state == HOOKER_2_RESTS;
        if (hooker_rests(self, begins)) {
            if (second) { OBJ_STATE(self) = HOOKER_2_WAITS; hooker_2_waits(self); return; }
            OBJ_STATE(self) = HOOKER_LOOKS;
            start_animation(OBJ_MOVEMENT(self) && OBJ_XTARGET(self) ? HOOKER_WALKS : HOOKER_STANDS);
            hooker_looks(self);
            return;
        }
        if (begins) return;
        break;
    }
    case HOOKER_THROWS: case HOOKER_2_THROWS: break;        /* the animation makes the hook and goes on to the next state */
    case HOOKER_BEATEN: falls_out(); return;
    case HOOKER_2_STARTS:
        OBJ_STATE(self)++;
        HOOK_TIME(self) = HOOK_EVERY(self) & 0x7FFF;
        /* fall through */
    case HOOKER_2_WAITS:
        if (hooker_beaten()) leave_if_away();
        else if (CameraY >= HOOK_FROM(self)) {
            HOOK_TIME(self) = HOOK_EVERY(self) & 0x7FFF;
            run_movement();
            run_animation();
            leave_if_away();
        } else hooker_2_waits(self);
        return;
    NOT_A_STATE;
    }
    /* moves only while the floor is there, in the second kind only when the floor is not far below it */
    if (second ? (u16)(FloorY + 0xC0) < OBJ_Y(self) : !negative(FloorY)) run_movement();
    if (!hooker_beaten()) run_animation();
}
NATIVE(0xB3C71D, hook_thrower, OBJ, 0) { ASSUME(!HOOK(this_object()) || is_object(HOOK(CurObject))); hook_thrower(); }

#define HOOK_FAR(o)     OBJ_42(o)               /* x where it turns round */
#define HOOK_HOME(o)    OBJ_44(o)
#define HOOK_BRAKE(o)   OBJ_46(o)               /* change of speed in each frame */
#define HOOK_HAS_HIT(o) OBJ_48(o)
/* of the thrower: speed, distance and brake for its hook */
#define THROW_SPEED(o)  OBJ_22(o)
#define THROW_FAR(o)    OBJ_28(o)
#define THROW_BRAKE(o)  OBJ_VISIBLE(o)

/* $B3C98C: hits a Kong once; then it blinks and flies back */
static void hook_hits(void)
{
    u16 self = this_object();
    if (HOOK_HAS_HIT(self)) {
        OBJ_VISIBLE(self) = FrameCounter & 4 ? HIDDEN : 0;
        OBJ_MESSAGE(self) = 0;
        return;
    }
    if (!was_struck(0x18)) { load_hit_box(); if (!kong_contact(0)) return; }
    HOOK_HAS_HIT(self)++;
    OBJ_COLLIDES(self) = 0;
    if (looks_left(self) == negative(OBJ_XSPEED(self))) OBJ_XSPEED(self) = negate(OBJ_XSPEED(self));
}
NATIVE(0xB3C98C, hook_hits, RTS, 0) { hook_hits(); }

/* $B3C8DD */
static void thrown_hook(void)
{
    enum { STARTS = 0, FLIES = 1, LOST = 2 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object(), owner = HOOK(self);
    switch (state) {
    case STARTS: {
        bool to_left = looks_left(owner);
        OBJ_XSPEED(self) = to_left ? negate(THROW_SPEED(owner)) : THROW_SPEED(owner);
        HOOK_FAR(self) = (to_left ? negate(THROW_FAR(owner)) : THROW_FAR(owner)) + OBJ_X(self);
        HOOK_HOME(self) = OBJ_X(self);
        HOOK_BRAKE(self) = THROW_BRAKE(owner);
        OBJ_STATE(self) = FLIES;
        HOOK_HAS_HIT(self) = 0;
    }   /* fall through */
    case FLIES:
        if (owner) {
            OBJ_Y(self) = OBJ_Y(owner);
            hook_hits();
            run_movement_program(2);
            u16 x = OBJ_X(self);
            bool left = looks_left(self);
            if (left ? x < HOOK_FAR(self) : x >= HOOK_FAR(self)) OBJ_XSPEED(self) += left ? HOOK_BRAKE(self) : negate(HOOK_BRAKE(self));
            else if (left ? x >= HOOK_HOME(self) : (u16)(x - 1) < HOOK_HOME(self)) {       /* is back */
                HOOK(owner) = 0;
                remove_object();
                return;
            }
            run_animation();
            return;
        }
        OBJ_XTARGET(self) = negative(OBJ_XSPEED(self)) ? 0xF800 : 0x0800;
        OBJ_YTARGET(self) = OBJ_YSPEED(self) = 0;
        OBJ_STATE(self)++;
        /* fall through */
    case LOST:                                  /* its thrower is beaten: it flies on */
        hook_hits();
        run_movement_program(0x0F);
        run_animation();
        leave_if_away();
        return;
    NOT_A_STATE;
    }
}
NATIVE(0xB3C8DD, thrown_hook, OBJ, 0)
{
    other_object(HOOK(this_object()));
    thrown_hook();
}

/* ---- things that follow a script ($B3CB55): types $208 and $2E4, and one in bank $BE ------------------------------------------------------------
 * A script lies in the bank of the constants. Bytes below $80: field of the object, then a word for it. The others are commands: */
enum { CMD_STOP = 0xFF, CMD_GOTO = 0xFE /* address */, CMD_ANIMATION = 0xFD /* number */, CMD_WAIT = 0xFC /* frames */, CMD_WAIT_NEAR = 0xFB /* two words
       for sees_kong() */, CMD_CALL = 0xFA /* address; one deep */, CMD_RETURN = 0xF9, CMD_WAIT_OWN = 0xF8 /* until the object's own code goes on */,
       CMD_ONCE = 0xF7 /* does not come back when the picture leaves it */, CMD_WAIT_PASSED = 0xF6 /* x, y (0 = none): until a Kong crosses one of the lines */ };
#define SCRIPT(o)       OBJ_50(o)               /* the place in the script */
#define SCRIPT_BACK(o)  OBJ_4E(o)               /* CMD_RETURN goes there */
#define SCRIPT_MODE(o)  W8((o) + 0x2F)          /* the step: bits 0-2 WAIT_..., bit 3 CMD_ONCE */
#define WAIT_X(o)       OBJ_22(o)               /* frames, or a place, or what sees_kong() takes */
#define WAIT_Y(o)       OBJ_28(o)
enum { READS = 0, WAIT_TIME = 1, WAIT_NEAR = 2, WAIT_FOR_EVER = 3, WAIT_OWN = 4, WAIT_PASSED = 5, ONCE_ONLY = 8 };

/* $B3CCA8 */
static bool passed_line(void)
{
    u16 self = this_object(), kong = active_kong();
    if (WAIT_X(self)) {
        bool passed = side_changed(self + 0x22, OBJ_X(kong));
        Tmp32 = WAIT_X(self);
        if (passed) return true;
    }
    if (!WAIT_Y(self)) return false;
    bool passed = side_changed(self + 0x28, OBJ_Y(kong));
    Tmp32 = WAIT_Y(self);
    return passed;
}
NATIVE(0xB3CCA8, passed_line, RTS, C | X) { ASSUME(cpu.x == this_object()); cpu.c = passed_line(); }

/* $B3CB8C: reads up to the next command */
static void read_script(void)
{
    u16 self = this_object(), from = SCRIPT(self), at = 0;
    u32 base = (u32)(ConstantsBank & 0xFF) << 16 | from;
    Tmp32 = from;
    Tmp34 = ConstantsBank;
    for (; mem8(base + at) < 0x80; at += 3) W16(self + mem8(base + at)) = mem16(base + at + 1);
    u8 command = mem8(base + at++);
    ASSUME(command >= CMD_WAIT_PASSED);
    u16 word = mem16(base + at), word2 = mem16(base + at + 2);
    #define SET_MODE(m) (SCRIPT_MODE(self) = (SCRIPT_MODE(self) & ONCE_ONLY) | (m))
    switch (command) {
    case CMD_STOP:      SET_MODE(WAIT_FOR_EVER); return;
    case CMD_GOTO:      SCRIPT(self) = word; return;
    case CMD_CALL:      SCRIPT(self) = word; SCRIPT_BACK(self) = from + at + 2; return;
    case CMD_RETURN:    SCRIPT(self) = SCRIPT_BACK(self); return;
    case CMD_ANIMATION: start_animation(word); at += 2; break;
    case CMD_WAIT:      WAIT_X(self) = word; SET_MODE(WAIT_TIME); at += 2; break;
    case CMD_WAIT_NEAR: WAIT_X(self) = word; WAIT_Y(self) = word2; SET_MODE(WAIT_NEAR); at += 4; break;
    case CMD_WAIT_PASSED:
        WAIT_X(self) = word;
        WAIT_Y(self) = word2;
        SET_MODE(WAIT_PASSED);
        at += 4;
        passed_line();                          /* twice, so that both sides are known */
        passed_line();
        break;
    case CMD_WAIT_OWN:  SET_MODE(WAIT_OWN); break;
    case CMD_ONCE:      SCRIPT_MODE(self) |= ONCE_ONLY; break;
    }
    SCRIPT(self) += at;
}
NATIVE(0xB3CB8C, read_script, RTS, 0)
{
    ASSUME(cpu.y == this_object() && SCRIPT(CurObject) >= 0x8000);      /* scripts are in ROM */
    read_script();
}

/* $B3CB55 */
bool run_script(void)
{
    u16 self = this_object(), animation = OBJ_ANIMATION(self);
    bool goes_on = false;
    switch (SCRIPT_MODE(self) & ~ONCE_ONLY) {
    case READS:         read_script(); break;
    case WAIT_TIME:     goes_on = --WAIT_X(self) == 0; break;
    case WAIT_NEAR:     goes_on = sees_kong(WAIT_X(self), WAIT_Y(self)) != NOT_SEEN; break;
    case WAIT_PASSED:   goes_on = passed_line(); break;
    case WAIT_FOR_EVER: case WAIT_OWN: break;
    default: ASSUME(!"the table has six entries");
    }
    if (goes_on) OBJ_STATE(self) &= ONCE_ONLY << 8 | 0xFF;
    return OBJ_ANIMATION(self) == animation;
}
NATIVE(0xB3CB55, run_script, RTL, X | Z)
{
    u8 mode = SCRIPT_MODE(this_object());
    ASSUME(mode < 0x10 && (mode & 7) < 6 && (mode & 7 || SCRIPT(CurObject) >= 0x8000));
    cpu.z = run_script();
    cpu.x = CurObject;
}

/* ---- type $208: a fish with spikes; blown up it bursts into eight spikes ($058) ------------------------------------------------------------------- */
#define SPIKE_SPEED(o)      OBJ_0C(o)
#define SPIKE_ACROSS(o)     OBJ_GROUND_BELOW(o) /* 0 = four spikes straight, else the four others */
#define SpikeSpeed   W16(0x0A92)
#define SpikeAcross  W16(0x0A94)
#define SpikeEntry   W16(0x0A96)
#define SpikesLeft   W16(0x0A9A)
#define SpikeFlags   W16(0x0A9C)

/* $B3CA85: eight entries of 6 bytes at $B3CB08: dx, dy, flips and which speeds */
static void make_spikes(void)
{
    enum { ENTRIES = 0xB3CB08, FLIES_X = 1, FLIES_Y = 2 };
    u16 self = this_object();
    cpu.db = 0xB3;
    SpikeSpeed = SPIKE_SPEED(self);
    SpikeAcross = SPIKE_ACROSS(self);
    SpikeEntry = SpikeAcross ? 0x18 : 0;
    for (SpikesLeft = 4; SpikesLeft; SpikesLeft--) {
        spawn_shared(0x86);
        cpu.a = 0x018A;
        call(0xB9D09B);                         /* starts the animation of NewObject */
        u16 spike = NewObject;                  /* 0 if there was no room; then the original writes to low memory, too */
        u32 entry = ENTRIES + SpikeEntry;
        SpikeEntry += 6;
        OBJ_X(spike) += rom16(entry);
        OBJ_Y(spike) += rom16(entry + 2);
        u16 flags = rom16(entry + 4);
        OBJ_ATTR(spike) ^= flags & (ATTR_FLIP_X | ATTR_FLIP_Y);
        if (flags & FLIES_X) OBJ_XSPEED(spike) = OBJ_ATTR(spike) & ATTR_FLIP_X ? negate(SpikeSpeed) : SpikeSpeed;
        if (flags & FLIES_Y) OBJ_YSPEED(spike) = OBJ_ATTR(spike) & ATTR_FLIP_Y ? SpikeSpeed : negate(SpikeSpeed);
        SpikeFlags = flags >> 2;
    }
}
NATIVE(0xB3CA85, make_spikes, RTS, 0) { ASSUME(cpu.y == this_object()); make_spikes(); }

/* $B3CB38: type $058 */
static void spike(void)
{
    Constants = OBJ_CONSTANTS(this_object());
    load_hit_box();
    kong_contact(0);
    run_movement();
    run_animation();
    leave_if_away();
}
NATIVE(0xB3CB38, spike, OBJ, 0) { spike(); }

/* $B3C9CB: beaten under water: driven off; faster by the swordfish's thrust */
static void driven_off(u16 animation)
{
    start_defeat(animation);
    u16 self = this_object(), other = other_object(OtherObject);
    look_back_at(self);
    bool thrust = other == ActiveKong && OBJ_STATE(other) == STATE_ENGUARDE_DASH;
    u16 speed = thrust ? 0x0C00 : 0x0800, down = thrust ? 0x0800 : 0x0400;
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = looks_left(self) ? speed : negate(speed);
    OBJ_YSPEED(self) = down - 0x0C00;
    OBJ_YTARGET(self) = down;
    OBJ_MOVEMENT(self) = 0x0F;
}
NATIVE(0xB3C9CB, driven_off, RTS, 0) { ASSUME(is_object(OtherObject)); driven_off(cpu.a); }

/* $B3CA1A. State 1 is set by its script */
static void spiky_fish(void)
{
    enum { SWIMS = 0, BURSTS = 1, IS_BEATEN = 2 };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case SWIMS:
        if (struck_or_touched(0x1400) && HitResult == HIT_BEATEN) {
            OBJ_STATE(self) = IS_BEATEN;
            driven_off(0x0189);
        } else {
            if (run_script()) run_animation();
            run_movement();
            original(0xB3B887, RTS);            /* stays below the surface (area objects) */
        }
        leave_if_away();
        break;
    case BURSTS:
        make_spikes();
        EffectX = OBJ_X(self);
        EffectY = OBJ_Y(self);
        remove_object();
        spawn(0x34);
        break;
    case IS_BEATEN: falls_out(); break;
    NOT_A_STATE;
    }
}
NATIVE(0xB3CA1A, spiky_fish, OBJ, 0) { spiky_fish(); }

/* ---- type $204: catches the Kongs, whirls them round and throws them -------------------------------------------------------------------------------- */
#define CATCHER_TIME(o)   OBJ_VISIBLE(o)        /* frames of what it does now; no flag here */
#define CATCHER_NEXT(o)   OBJ_MOVEMENT(o)       /* the animation to start when it sees a Kong; no movement program here */
#define CATCHER_SPEED(o)  OBJ_46(o)
#define CATCHER_FOR(o)    OBJ_48(o)
#define CATCHER_REST(o)   OBJ_4A(o)
#define CATCHER_THROW(o)  OBJ_4C(o)             /* bank $FF: two bytes and three words for request 14, see below */
enum { CATCHER_WAITS = 0, CATCHER_LOOKS = 1, CATCHER_STARTS = 2, CATCHER_COMES = 3, CATCHER_RESTS = 4, CATCHER_HOLDS = 5, CATCHER_THROWS = 6, CATCHER_7 = 7, CATCHER_BEATEN = 8 };
enum { ANIM_CATCHER_WHIRLS = 0x018D, ANIM_CATCHER_STANDS = 0x018B };
static void catcher_walks(void) { run_movement_program(MOVE_WALK); }
NATIVE(0xB3CE79, run_program_here, RTS, X) { ASSUME(cpu.a < 43); run_movement_program(cpu.a); cpu.x = CurObject; }

/* $B3CF7F: true = in a new state */
static bool catcher_result(u16 result)
{
    u16 self = this_object();
    switch (result) {
    case HIT_BEATEN:
        OBJ_STATE(self) = CATCHER_BEATEN;
        start_defeat(0x018F);
        look_back_at(self);
        flies_off_backwards(self);
        return true;
    case HIT_HURT_KONG: OBJ_STATE(self) = CATCHER_RESTS; return true;
    case HIT_THROWN:                            /* here: it has got them */
        OBJ_STATE(self) = CATCHER_HOLDS;
        OBJ_XTARGET(self) = 0;
        start_animation(0x018E);
        OBJ_ANIM_SPEED(self) = 0x55;
        HoldingEnemy = self;
        return true;
    default: return false;
    }
}
NATIVE(0xB3CF7F, catcher_result, RTS, C)
{
    ASSUME(cpu.z == (cpu.a == 0) && cpu.x == this_object());
    cpu.c = catcher_result(cpu.a);
}

/* $B3CFE6: not while another barrel fires the Kongs, nor in state 48, nor on their way up out of a barrel */
static bool may_catch(void)
{
    u16 kong = active_kong();
    if (KongAction == EVENT_ENTER_BARREL) return false;
    if (OBJ_STATE(kong) == STATE_48) return false;
    return OBJ_STATE(kong) != STATE_BARREL_SHOT || !negative(OBJ_YSPEED(kong) - 1);
}
NATIVE(0xB3CFE6, may_catch, RTS, C) { cpu.c = may_catch(); }

/* $B3CF41, and $B3CF60 while it whirls */
static bool catcher_touched(u16 how)
{
    ContactHow = how;
    if (was_struck(STRIKES)) return catcher_result(HitResult);
    if (!may_catch()) return false;
    load_hit_box();
    return kong_contact(ContactHow) && catcher_result(HitResult);
}
static bool catcher_catches(void)
{
    if (was_struck(STRIKES)) return catcher_result(HitResult);
    if (!may_catch()) return false;
    load_hit_box();
    return kong_contact_by(0x5C00, 0x10) && catcher_result(HitResult);
}
NATIVE(0xB3CF41, catcher_touched, RTS, C) { cpu.c = catcher_touched(cpu.a); }
NATIVE(0xB3CF60, catcher_catches, RTS, C) { cpu.c = catcher_catches(); }

/* $B3CE80: puts the Kongs where its picture has them: tables for 8 pictures from $24C4 on: dx, dy, side, its layer */
static void hold_kongs(void)
{
    enum { DX = 0xB3CF01, DY = 0xB3CF11, SIDE = 0xB3CF21, LAYER = 0xB3CF31, FIRST_PICTURE = 0x24C4 };
    u16 self = this_object();
    cpu.db = 0xB3;
    u16 entry = (u16)(OBJ_FRAME(self) - FIRST_PICTURE) / 4 * 2;
    ASSUME(entry < 0x10);
    u16 dx = Tmp32 = forward(self, rom16(DX + entry)), dy = Tmp34 = rom16(DY + entry), side = W16(0x36) = rom16(SIDE + entry);
    OBJ_LAYER(self) = rom16(LAYER + entry);
    for (int i = 0; i < (GameFlags & 0x4000 ? 2 : 1); i++) {
        u16 kong = i ? other_kong() : active_kong();
        OBJ_X(kong) = OBJ_X(self) + dx;
        OBJ_Y(kong) = OBJ_Y(self) + dy;
        OBJ_YSPEED(kong) = 0;
        set_bits(kong + 0x12, ATTR_FLIP_X, side);
    }
}
NATIVE(0xB3CE80, hold_kongs, RTS, 0) { hold_kongs(); }

/* waits or looks: goes on with what it does */
static void catcher_idles(u16 self)
{
    if (CATCHER_NEXT(self) == ANIM_CATCHER_WHIRLS ? catcher_catches() : catcher_touched(0x5428)) return;
    run_animation();
    catcher_walks();
    leave_if_away();
}

/* state 6: request 14, as if a barrel fired them. The list: frames without gravity, frames without steering (bytes), speed across, how much that may vary, speed up */
static void catcher_throws(u16 self)
{
    if (ask_kong_action(EVENT_BARREL_FIRES)) {
        Constants = CATCHER_THROW(self);
        KongActionValue = constant(0) & 0xFF;
        KongActionValue2 = constant(0) >> 8;
        original(0x808E4F, RTL);                /* next_random() */
        u16 random = cpu.a;
        Tmp32 = random >> 1;
        u16 more = constant(4);
        if (random & 1) more = half(more);
        Tmp32 >>= 1;
        EventArg2 = constant(2) + (random & 2 ? negate(more) : more);
        EventArg3 = constant(6);
        OBJ_STATE(self)++;
        HoldingEnemy = 0;
    }
    run_animation();
    Constants = OBJ_CONSTANTS(self);
    catcher_walks();
    leave_if_away();
}

/* $B3CCDC */
static void catcher(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case CATCHER_WAITS:
        if (CATCHER_TIME(self) && --CATCHER_TIME(self)) { catcher_idles(self); return; }
        OBJ_STATE(self)++;
        catcher_idles(self);
        return;
    case CATCHER_LOOKS:
        if (sees_kong(OBJ_42(self), OBJ_44(self)) == NOT_SEEN) { catcher_idles(self); return; }
        OBJ_STATE(self)++;
        /* fall through */
    case CATCHER_STARTS:
        if (!CATCHER_NEXT(self)) { catcher_idles(self); return; }
        start_animation(CATCHER_NEXT(self));
        OBJ_22(self) = 0;
        OBJ_XTARGET(self) = CATCHER_SPEED(self);
        CATCHER_TIME(self) = CATCHER_FOR(self);
        OBJ_STATE(self)++;
        leave_if_away();
        return;
    case CATCHER_COMES:
        if (OBJ_ANIMATION(self) == ANIM_CATCHER_WHIRLS) {
            if (!CATCHER_TIME(self)) { OBJ_STATE(self)++; run_animation(); return; }
            CATCHER_TIME(self)--;
            if (catcher_catches()) return;
            turn_to_kong(self, 0);
        } else if (catcher_touched(0x5428)) return;
        run_animation();
        catcher_walks();
        leave_if_away();
        return;
    case CATCHER_RESTS:                         /* dizzy: can be jumped on */
        if (!catcher_touched(0x542C)) {
            CATCHER_TIME(self) = CATCHER_REST(self);
            OBJ_STATE(self) = CATCHER_WAITS;
            CATCHER_NEXT(self) = 0;
            OBJ_XTARGET(self) = OBJ_XSPEED(self) = 0;
            if (OBJ_ANIMATION(self) != ANIM_CATCHER_STANDS) start_animation(ANIM_CATCHER_STANDS);
        }
        catcher_walks();
        return;
    case CATCHER_HOLDS:                         /* until its animation goes on to the next state */
        if (was_struck(STRIKES)) {
            catcher_result(HitResult);
            HoldingEnemy = 0;
            ask_kong_action(EVENT_BOUNCE);
        } else if (is_away()) {
            ask_kong_action(EVENT_BONUS_LOST);
            remove_object();
        } else {
            catcher_walks();
            run_animation();
            hold_kongs();
        }
        return;
    case CATCHER_THROWS: catcher_throws(self); return;
    case CATCHER_7:
        if (!catcher_touched(0x542C)) run_animation();
        catcher_walks();
        leave_if_away();
        return;
    case CATCHER_BEATEN: falls_out(); return;
    NOT_A_STATE;
    }
}
NATIVE(0xB3CCDC, catcher, OBJ, 0) { catcher(); }

/* ---- type $2E4: a ghost in a cloak that takes things out of it and throws them -------------------------------------------------------------------------- */
#define GHOST_LIST(o)   OBJ_GROUND(o)           /* what it throws, bank of the constants: THROW_... */
#define GHOST_HOLDS(o)  OBJ_CONTACT(o)          /* the thing in its hand, 0 = none */
/* fields of the list; HOLD_... in the thing's own fields: general_state() in c/objects.c */
enum { THROW_SCRIPT = 0, THROW_XSPEED = 2, THROW_YSPEED = 4, THROW_HAND = 6 /* two bytes: dx, dy */, THROW_MOVEMENT = 8 /* byte */, THROW_ENDS = 9 /* byte: what ends the
       general state */, THROW_CONTACT = 10 };
enum { GHOST_FLIES = 0, GHOST_OPENS = 1, GHOST_TAKES = 2, GHOST_HOLDS_IT = 3, GHOST_LETS_GO = 4, GHOST_WAITS = 5, GHOST_BEATEN = 6 };

/* $B3D2EC */
void animate_and_keep_flags(void)
{
    u16 flags = OBJ_ANIM_FLAGS(this_object());  /* used for other things here */
    run_animation();
    OBJ_ANIM_FLAGS(CurObject) = flags;
}
NATIVE(0xB3D2EC, animate_and_keep_flags, RTL, C | X) { animate_and_keep_flags(); cpu.x = CurObject; }

/* $B3D184: true = beaten */
static bool ghost_beaten(void)
{
    if (!struck_or_touched(0x5428) || HitResult != HIT_BEATEN) return false;
    u16 self = this_object();
    OBJ_STATE(self) = GHOST_BEATEN;
    start_defeat(0x02D3);
    look_back_at(self);
    flies_off_backwards(self);
    return true;
}
NATIVE(0xB3D184, ghost_beaten, RTS, C | Y) { cpu.c = ghost_beaten(); }      /* Y: see GHOST_WAITS */

/* $B3D0F1: the new thing goes into the general state; what the thing had itself is kept in fields of the ghost until the end */
static void take_in_hand(void)
{
    u16 self = this_object(), thing = NewObject, attr = OBJ_ATTR(self);
    GHOST_HOLDS(self) = thing;
    OBJ_PLACE(thing) = self;
    OBJ_AWAY_TIME(thing) = 0x3C3C;
    OBJ_MESSAGE(thing) = 0;
    OBJ_LAYER(thing) = OBJ_LAYER(self) - 1;
    Tmp32 = attr;
    set_bits(thing + 0x12, ATTR_PRIORITY | ATTR_FLIP_Y, attr);
    if (!(attr & ATTR_FLIP_X)) {
        OBJ_ATTR(thing) ^= ATTR_FLIP_X;
        OBJ_XSPEED(thing) = negate(OBJ_XSPEED(thing));
        OBJ_XTARGET(thing) = negate(OBJ_XTARGET(thing));
    }
    OBJ_0C(self) = OBJ_X_FRACTION(thing);
    OBJ_GROUND_BELOW(self) = OBJ_XSPEED(thing);
    OBJ_ANIM_FLAGS(self) = OBJ_Y_FRACTION(thing);
    OBJ_PARAMETER(self) = OBJ_YSPEED(thing);
    OBJ_VISIBLE(self) = OBJ_MOVEMENT_STEP(thing);
    OBJ_MOVEMENT(thing) = OBJ_MOVEMENT(thing) << 8 | (constant(THROW_MOVEMENT) & 0xFF) | 0x80;
    OBJ_STATE(thing) |= 0x80;
    OBJ_ANIM_FLAGS(thing) = constant(THROW_ENDS) & 0xFF;
    OBJ_CONTACT(thing) = constant(THROW_CONTACT);
    OBJ_XSPEED(thing) = attr & ATTR_FLIP_X ? negate(constant(THROW_XSPEED)) : constant(THROW_XSPEED);
    OBJ_YSPEED(thing) = constant(THROW_YSPEED);
}
NATIVE(0xB3D0F1, take_in_hand, RTS, 0) { ASSUME(is_object(NewObject) && NewObject != this_object()); take_in_hand(); }

/* $B3D1D9: at the hand: a table of its place for 13 pictures from $2584 on */
static void hold_out(void)
{
    enum { HANDS = 0xB3D221, FIRST_PICTURE = 0x2584 };
    u16 self = this_object();
    cpu.db = 0xB3;
    Constants = GHOST_LIST(self);
    u16 own = Tmp34 = constant(THROW_HAND), entry = OBJ_FRAME(self) - FIRST_PICTURE;
    if (entry >= 0x31) return;
    u16 dx = Tmp32 = (own & 0xFF) - rom16(HANDS + entry), dy = (own >> 8) - rom16(HANDS + 2 + entry);
    u16 thing = GHOST_HOLDS(self);
    OBJ_Y(thing) = OBJ_Y(self) + dy;
    OBJ_X(thing) = OBJ_X(self) + forward(self, dx);
}
NATIVE(0xB3D1D9, hold_out, RTS, 0) { other_object(GHOST_HOLDS(this_object())); hold_out(); }        /* 0 when the thing has gone from its hand: writes to $0006, $000A */

/* bit 7 of its movement: it waits in the hand; without it general_state() lets it fly */
static void lets_it_fly(u16 thing) { OBJ_MOVEMENT(thing) &= 0xFF7F; }

static void ghost_flies(void)
{
    if (!ghost_beaten() && run_script()) run_animation();
    run_movement();
    if (OBJ_STATE(CurObject) & ONCE_ONLY << 8) forget_if_away(); else leave_if_away();
}

/* $B3D008. The script starts state 1; it waits (WAIT_OWN) until the thing has gone */
static void ghost(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case GHOST_FLIES: ghost_flies(); return;
    case GHOST_OPENS: case GHOST_TAKES:
        if (state == GHOST_OPENS) {
            if (!spawn(8)) goto no_room;        /* a cloud of dust */
            OBJ_STATE(self)++;
        }
        if (ghost_beaten()) return;
        Constants = GHOST_LIST(self);
        if (spawn_script(constant(THROW_SCRIPT))) {
            take_in_hand();
            OBJ_STATE(self)++;
            hold_out();
        }
    no_room:
        Constants = OBJ_CONSTANTS(self);
        animate_and_keep_flags();
        return;
    case GHOST_HOLDS_IT:                        /* until its animation goes on to the next state */
        if (!ghost_beaten()) { animate_and_keep_flags(); hold_out(); return; }
        if (GHOST_HOLDS(self)) { lets_it_fly(GHOST_HOLDS(self)); OBJ_CONTACT(GHOST_HOLDS(self)) = 0; }
        return;
    case GHOST_LETS_GO: {
        u16 thing = GHOST_HOLDS(self);
        GHOST_LIST(self) = 0;
        OBJ_STATE(self)++;
        if (thing) {
            lets_it_fly(thing);
            if (!(OBJ_ANIM_FLAGS(thing) & 0x0080)) OBJ_CONTACT(thing) = 0;
        }
    }   /* fall through */
    case GHOST_WAITS:
        if (ghost_beaten()) return;
        /* A slip of the original: it goes on with register Y as the ghost, but when the contact had a result that did not beat it (it has hurt a Kong),
         * Y is 0 or something else: then it looks and writes there */
        self = cpu.y;
        if (GHOST_HOLDS(self)) { run_movement(); animate_and_keep_flags(); return; }       /* general_state() clears the word */
        W8(self + 0x2E) = GHOST_FLIES;
        if ((SCRIPT_MODE(self) & 7) == WAIT_OWN) SCRIPT_MODE(self) &= ONCE_ONLY;
        ghost_flies();
        return;
    case GHOST_BEATEN:
        run_movement();
        run_animation();
        if (!GHOST_HOLDS(self)) fall_away();    /* its fields are still needed */
        return;
    NOT_A_STATE;
    }
}
NATIVE(0xB3D008, ghost, OBJ, 0) { ASSUME(GHOST_HOLDS(this_object()) == 0 || is_object(GHOST_HOLDS(CurObject))); ghost(); }

/* ---- type $2E8: barrels that the ghost throws ----------------------------------------------------------------------------------------------------------------- */
static void falls_on_map(u16 self)
{
    fall(self);
    turn_by_constant();
    move_on_map();
}

/* $B3D44A: the step counts frames in which it touches nothing */
static bool flying_touched(u16 how)
{
    u16 self = this_object();
    ContactHow = how;
    if (was_struck(STRIKES)) return true;
    if (OBJ_STATE(self) & 0xFF00) { OBJ_STEP(self)--; return false; }
    load_hit_box();
    return kong_contact(ContactHow);
}
NATIVE(0xB3D44A, flying_touched, RTS, C | X) { cpu.c = flying_touched(cpu.a); }

static bool on_ground(u16 self) { return OBJ_CONTACT(self) & 0x0101; }
static void bursts(void) { play_sound(0x051A); break_barrel(); remove_object(); }

/* $B3D3F9: true = burst, or whatever remove_object() leaves in the carry flag: the original forgot to set it */
static bool barrel_flies(void)
{
    enum { WALL = 0x0202 };
    u16 self = this_object();
    fall(self);
    turn_by_constant();
    u16 target = OBJ_XTARGET(self);
    move_on_map();
    u16 wall = OBJ_CONTACT(self) & WALL;
    if (wall != WALL) {
        if (wall) OBJ_XTARGET(self) = OBJ_XSPEED(self) = target;        /* the first frame at a wall does not turn it */
        if (!flying_touched(0x4008)) return false;
    }
    bursts();
    return cpu.c;
}
NATIVE(0xB3D3F9, barrel_flies, RTS, C | X) { cpu.c = barrel_flies(); cpu.x = CurObject; }

/* $B3D435: lies on the ground from now on as a common thing of that type */
static void becomes(u16 self, u16 type, u16 state)
{
    OBJ_TYPE(self) = type;
    OBJ_STATE(self) = state;
    OBJ_XTARGET(self) = 0;
    OBJ_XSPEED(self) = half(OBJ_XSPEED(self));
    OBJ_COLLIDES(self) = 1;
}

/* $B3D2F9 */
static void ghost_barrel(void)
{
    enum { ROLLS = 0, EXPLODES = 1, BREAKS = 2, CHEST = 3, CANNON_BALL = 4 };
    enum { PAUSE = 0x1000 /* 16 frames that touch nothing */ };
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object();
    switch (state) {
    case EXPLODES:
        falls_on_map(self);
        if (!(OBJ_CONTACT(self) & 3) && !flying_touched(0)) { run_animation(); leave_if_away(); return; }
        play_sound(0x0414);
        play_sound(0x0615);
        spawn_hidden(0xD4);
        spawn_hidden(0xD2);
        remove_object();
        /* no end here in the original: what is gone goes on as a barrel for the rest of this frame */
        /* fall through */
    case BREAKS:
        if (barrel_flies()) { leave_if_away(); return; }
        if (on_ground(self)) { bursts(); return; }
        run_animation();
        leave_if_away();
        return;
    case ROLLS:
        if (!barrel_flies()) run_animation();
        leave_if_away();
        return;
    case CHEST: case CANNON_BALL:
        falls_on_map(self);
        if (flying_touched(state == CHEST ? 0xFF7B : 0)) {
            OBJ_XSPEED(self) = negate(state == CHEST ? OBJ_XSPEED(self) : half(OBJ_XSPEED(self)));
            OBJ_XTARGET(self) = OBJ_YSPEED(self) = 0;
            OBJ_STATE(self) = PAUSE | state;
        } else if (on_ground(self)) becomes(self, state == CHEST ? 0x1C0 : 0x1B0, state == CHEST ? 0 : 3);
        else { run_animation(); leave_if_away(); }
        return;
    NOT_A_STATE;
    }
}
NATIVE(0xB3D2F9, ghost_barrel, OBJ, 0) { ghost_barrel(); }
