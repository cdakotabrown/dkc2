/* The great bird of level $09 and its eggs: $B6ECB4-$B6FEB7. docs/bank6b.md "The bird", "The egg"
 *
 * Type $224 is the bird (what follows the script, bank6b_script.c), type $228 its head, at the same place, and type $1B4 an egg. The bird drops an egg; when it has rolled to
 * a stop it can be picked up and thrown. Four hits. After the second one it also sits down now and then and lets eggs rain. */
#include "bank6b.h"

enum { HITS = 4 };
enum { GROUND_Y = 0x01EB, GONE_Y = 0x023A };
/* scripts, all in bank $B6 */
enum { SCRIPT_BEGIN = 0xF932, SCRIPT_AFTER_RAIN = 0xFDDE, SCRIPT_HIT = 0xFDEA, SCRIPT_HIT_WILD = 0xFDFA };
enum { STEP_BOUNCES_OFF = 0xF8EE, WAY_BOUNCE = 0xCE3B, WAY_BOUNCE_END = 0xCEA7 };
enum { NUMBERS = 0xFE24 };                      /* by HitsLeft */
enum { CONTACT_HURTS = 0x007B, CONTACT_BY_EGG = 0x0020 /* rules of kong_contact_by() */, FEELS_EGGS = 0x0020 };
enum { PAUSE_FRAMES = 20 };
enum { SOUND_THUMP = 0x0402, SOUND_BREAKS = 0x041A, SOUND_LANDS = 0x0502, SOUND_FALLS = 0x0565 };

/* state bits of an egg (OBJ_STATE) */
enum { EGG_LOOSE = 0x0001, EGG_ROLLS = 0x0002, EGG_SLOWS = 0x0004, EGG_FALLS = 0x0008, EGG_HELD = 0x0010, EGG_THROWN = 0x0020, EGG_HAS_PICTURE = 0x0040, EGG_OF_RAIN = 0x0080,
       EGG_LANDED = 0x0100, EGG_HATCHES = 0x0200, EGG_EMPTY = 0x0400, EGG_HAS_HIT = 0x0800 };

static bool kong_contact_by(u16 how, u16 rules) { ASSUME(has_contact_test()); cpu.a = how; cpu.y = rules; return call_carry(0xBEBE8E); }
static void push_kong_far(u16 action, u16 speed) { cpu.a = action; cpu.y = speed; call(0xB3A600); }
static void end_pause(void)         { call(0xB8D1F0); }
static void hold_in_hands_far(void) { call(0xB3A003); }
static u16 number(int offset) { ASSUME(HitsLeft < 0x8000); return b6(b6(NUMBERS + (u16)(HitsLeft << 1)) + offset); }

/* ---- the bird as a whole ----------------------------------------------------------------------------------------------------------------------------- */
/* $B6F8F3 */
void rider_goes(u16 self)
{
    if (!RIDER(self)) return;
    CurObject = other_object(RIDER(self));
    remove_object();
    CurObject = self;
    RIDER(self) = 0;
}
NATIVE(0xB6F8F3, rider_goes, RTS, X) { ASSUME(is_object(cpu.x)); u16 self = cpu.x; rider_goes(self); cpu.x = self; }

static void end_trembling(u16 self)
{
    if (OBJ_STATE(self) & BOSS_TREMBLES) { OBJ_X(self) = TrueX; OBJ_Y(self) = TrueY; }
    OBJ_STATE(self) &= ~(BOSS_TREMBLES | BOSS_LAYS | BOSS_EGG_OUT);
}

/* both halves begin another animation at once; what was put off is forgotten */
static void both_begin(u16 self, u16 own, u16 parts)
{
    LATE_ANIMATION(self) = 0;
    start_animation(own);
    u16 part = CurObject = other_object(BossPart);
    LATE_ANIMATION(part) = 0;
    start_animation(parts);
}

/* $B6F82D: an egg has hit it. `by`: it is thrown off to the other side of that object */
void bird_is_hit(u16 by)
{
    u16 self = CurObject = other_object(Boss);
    EGG(self) = 0;
    OBJ_STATE(self) &= ~BOSS_RIGHT;
    end_pause();
    if (HitsLeft < 3) EggsLost = 0;
    HitsLeft--;
    TalkEvents |= EGGS_BREAK;
    rider_goes(self);
    OBJ_STATE(self) = (OBJ_STATE(self) | BOSS_IS_HIT | BOSS_HARD) & ~BOSS_TURNS;
    end_trembling(self);
    if (!HitsLeft) {
        LATE_ANIMATION(self) = 0x0202;
        LATE_ANIMATION(other_object(BossPart)) = 0x020A;
        return;
    }
    SCRIPT_AT(self) = HitsLeft < 3 ? SCRIPT_HIT_WILD : SCRIPT_HIT;
    both_begin(self, 0x0207, 0x0208);
    self = CurObject = other_object(Boss);
    PATH_AT(self) = WAY_BOUNCE;                 /* bounce_off() */
    PATH_WAIT(self) = WAY_BOUNCE_END;
    PATH_EVERY(self) = PATH_FIRST(self) = 1;
    OBJ_28(self) = OBJ_X(self) >= OBJ_X(other_object(by)) ? 1 : 0xFFFF;
    STEP(self) = STEP_BOUNCES_OFF;
}
NATIVE(0xB6F82D, bird_is_hit, RTS, 0) { ASSUME(is_object(cpu.y)); bird_is_hit(cpu.y); }
NATIVE(0xB6F8EE, bounces_off, RTS, 0) { bounce_off(); }

/* $B6F2CE: two eggs of the rain are lost: it flies again. The original also means to end the present step, but it does so with the egg that is being run */
static void rain_is_over(void)
{
    u16 egg = this_object();
    EggsLost = 0;
    u16 self = CurObject = other_object(Boss);
    rider_goes(self);
    NextPartAnimation = 0x0205;
    end_trembling(self);
    SCRIPT_AT(self) = SCRIPT_AFTER_RAIN;
    OBJ_STATE(self) &= ~BOSS_TURNS;
    both_begin(self, 0x0200, 0x0204);
    CurObject = egg;
    OBJ_44(egg) = 0;
}
NATIVE(0xB6F2CE, rain_is_over, RTS, X | Y) { ASSUME(cpu.x == CurObject); u16 y = cpu.y; rain_is_over(); cpu.x = CurObject; cpu.y = y; }

/* $B6F063: an egg is gone without having hit it */
static void egg_is_lost(void)
{
    if (HitsLeft >= 3) return;
    if (++EggsLost >= 2) rain_is_over();
}
NATIVE(0xB6F063, egg_is_lost, RTS, X | Y) { ASSUME(cpu.x == CurObject); u16 x = cpu.x, y = cpu.y; egg_is_lost(); cpu.x = x; cpu.y = y; }

/* ---- eggs that rain ------------------------------------------------------------------------------------------------------------------------------------- */
static u16 divide(u16 a, u8 b)    { reg16(0x4204, a); reg8(0x4206, b); return regr16(0x4214); }
static u16 modulo(u16 a, u8 b) { reg16(0x4204, a); reg8(0x4206, b); return regr16(0x4216); }
static u16 list_word(int n)       { return mem16((ListBank << 16 | ListAt) + 2 * n); }

/* from the middle to where the Kong is now, and there again and again. 16 % low byte of the Kong's x: hardly meant like that (the way across is divided the same way).
 * The word also sets EGG_COUNT to 0 */
static void aim_at_kong(u16 egg)
{
    enum { FRAMES = 0x83, MIDDLE = 0x01B0 };
    EGG_WAY(egg) = 9999;                        /* does not slow down */
    EGG_BRAKE(egg) = EGG_BRAKE_EVERY(egg) = 0;
    u16 kong = OBJ_X(active_kong()), way = kong - MIDDLE - 1;
    EGG_XSPEED(egg) = divide(negative(way) ? ~way + 1 : way, FRAMES);
    u16 part = 8;
    reg16(0x4204, 16);
    if (kong < 0x018B || kong >= 0x01D5) { reg8(0x4206, kong); part = regr16(0x4216); }
    OBJ_YTARGET(egg) = part;                    /* EGG_XPART, EGG_COUNT */
    bool left = kong <= MIDDLE;
    if (left) EGG_XSPEED(egg) = negate(EGG_XSPEED(egg));
    EGG_DIR(egg) = left ? 0xFFFF : 1;
    OBJ_0C(egg) = left ? 0x0306 : 0x0305;
    u16 faster = modulo(random_number(left), 14) + 1;
    EGG_FASTER(egg) = faster < 3 ? faster + 3 : faster;
}

/* $B6F326 */
static void eggs_rain(void)
{
    enum { LISTS = 0xAD2E };                    /* bank $BA: how many, then their addresses */
    if (W16(0x0AF6) < 0x0100) { cpu.a = 0x0200; cpu.n = 0; call(0xB5F0CD); }      /* the picture shakes as long as it rains */
    if (W16(0x0AF8) < 0x0100) { cpu.a = 0x0200; cpu.n = 0; call(0xB5F0ED); }
    if (--FightCount) return;
    u16 back = this_object();
    FightCount = number(0x16);
    TalkEvents &= ~EGGS_BREAK;
    spawn(0xA2);
    play_sound(SOUND_FALLS);
    /* one of 24 ways down. A random number of exactly 24 would take the word behind the table */
    u16 random = FightScratch = random_number(cpu.c), count = ba(LISTS);
    ASSUME(count == 24);                        /* ROM */
    reg16(0x4204, random);
    if (count < random) { reg8(0x4206, count); random = regr16(0x4216); }
    W16(0x00CF) = 0xBA00;                       /* the pointer's bank */
    ListAt = ba((u32)LISTS + 2 + 2 * random);
    u16 egg = other_object(NewObject);
    OBJ_COLLIDES(egg) |= FEELS_EGGS;
    OBJ_X(egg) = 0x01B0;
    OBJ_Y(egg) = 0x0168;
    u16 self = other_object(Boss);
    if (!(OBJ_STATE(self) & BOSS_EGG_OUT) && random_number(false) < 0x8000) {       /* one that stays and can be thrown */
        OBJ_STATE(self) |= BOSS_EGG_OUT;
        OBJ_STATE(egg) |= EGG_LANDED | EGG_FALLS | EGG_ROLLS | EGG_LOOSE;
    } else OBJ_STATE(egg) |= EGG_LANDED | EGG_OF_RAIN | EGG_FALLS | EGG_ROLLS | EGG_LOOSE;
    /* x, speed across, frames for the sixteenths, two losses, time, falls faster every, first speed */
    u16 way = list_word(0) - OBJ_X(egg), speed = list_word(1);
    bool left = negative(way);
    EGG_WAY(egg) = left ? negate(way) : way;
    EGG_DIR(egg) = left ? 0xFFFF : 1;
    EGG_XSPEED(egg) = left ? negate(speed) : speed;
    u16 brake = divide(EGG_WAY(egg), (speed + 1) << 4);
    EGG_BRAKE(egg) = EGG_BRAKE_EVERY(egg) = brake ? brake : 1;
    EGG_ERROR(egg) = 16;
    EGG_XPART(egg) = list_word(2);
    EGG_LOSS(egg) = list_word(3);
    EGG_FIRST_LOSS(egg) = list_word(4);
    EGG_TIME(egg) = list_word(5);
    u16 every = EGG_FASTER(egg) = list_word(6);
    EGG_COUNT(egg) = every - 2;
    FallError = every - 3;
    EGG_YSPEED(egg) = list_word(7);
    ListAt += 14;
    CurObject = egg;
    OBJ_0C(egg) = left ? 0x0302 : 0x02FE;
    if (OBJ_STATE(egg) & EGG_OF_RAIN) aim_at_kong(egg);
    CurObject = back;
}
NATIVE(0xB6F326, eggs_rain, RTS, X) { ASSUME(cpu.x == CurObject); eggs_rain(); cpu.x = CurObject; }

/* ---- the bird, frame by frame ------------------------------------------------------------------------------------------------------------------------------ */
static void bird_appears(u16 self)
{
    clear_fight();
    PAUSE(self) = 0;
    OBJ_MESSAGE(self) = 0;
    TalkEvents = FightFlags = EndEvents = 0;
    ScriptAgain = SCRIPT_BEGIN;                 /* the script's first address was put into SCRIPT_AT by the spawn script */
    HitsLeft = HITS;
    W16(0x06D5) = 1;
    W16(0x06D7) = W16(0x06D9) = W16(0x06DB) = W16(0x06DD) = W16(0x06DF) = 0;
    spawn(0x9C);
    Boss = self;
    BossPart = PART(self) = NewObject;
    STEP(self) = 0;
    RIDER(self) = 0;
    EggsLost = 0;
    cpu.x = self;
    go_on_with_script();
}

/* beaten: falls and bounces once */
static void bird_falls(u16 self)
{
    enum { FASTER_EVERY = 2 };
#define FALL_SPEED(o)    OBJ_0C(o)
#define FALL_COUNT(o)    OBJ_GROUND_BELOW(o)
#define FALL_ERROR(o)    OBJ_GROUND(o)
    if (!(OBJ_STATE(self) & BOSS_LIES)) {
        OBJ_Y(self) += FALL_SPEED(self);
        if (OBJ_Y(self) >= GROUND_Y) {
            OBJ_Y(self) = GROUND_Y;
            FALL_COUNT(self) = 0;
            FALL_ERROR(self) = 0xFFFF;
            if (FALL_SPEED(self) >= 4) FALL_SPEED(self) = 0xFFFC;
            else OBJ_STATE(self) |= BOSS_LIES;
            play_sound(SOUND_THUMP);
        }
        if (!(OBJ_STATE(self) & BOSS_LIES)) {
            if (++FALL_COUNT(self) == FASTER_EVERY) { FALL_COUNT(self) = 0; FALL_SPEED(self)++; }
            FALL_ERROR(self) -= FALL_COUNT(self);
            if (negative(FALL_ERROR(self))) { FALL_ERROR(self) += FASTER_EVERY; OBJ_Y(self)++; }
        }
    }
    put_at(other_object(BossPart), self);
}

/* $B6F571: type $224 */
static void bird(void)
{
    call(0xBAC949);                             /* counts StepEvery */
    run_animation();
    u16 self = this_object();
    if (!PART(self)) bird_appears(self);
    if (!HitsLeft) { if (OBJ_STATE(self) & BOSS_FALLS) bird_falls(self); return; }

    if (!(OBJ_STATE(self) & BOSS_HARD)) {       /* an egg in a Kong's hands counts as the Kong's weapon (rules CONTACT_BY_EGG) */
        load_hit_box();
        u16 attributes = OBJ_ATTR(self);
        bool hit = kong_contact_by(0, CONTACT_BY_EGG);
        u16 result = HitResult;
        OBJ_ATTR(self) = attributes;
        /* never: with 0 as `how` no Kong bounces, and HIT_BEATEN the original asks for only after the flags are lost. So only an egg hurts it */
        if (hit && result == HIT_BOUNCED) {
            OBJ_STATE(other_object(Boss)) |= BOSS_HARD;
            PAUSE(other_object(Boss)) = PAUSE_FRAMES;
            push_kong_far(0x1E, 0xFE00);
            bird_is_hit(OtherKong);
        } else if (hit && HitsLeft < 3) TalkEvents |= EGGS_BREAK;
    } else if (PAUSE(self)) PAUSE(self)--;
    else {
        load_hit_box();
        if (contact_keeps_side(CONTACT_HURTS)) {
            push_kong_far(0x1E, 0xFE00);
            OBJ_STATE(other_object(Boss)) |= BOSS_HARD;
            PAUSE(other_object(Boss)) = PAUSE_FRAMES;
        }
    }
    ASSUME(CurObject == Boss && self == Boss);  /* there is one bird */
    if (OBJ_STATE(self) & BOSS_LAYS) eggs_rain();
    if (STEP(self)) {
        ASSUME((is_script_step(STEP(self)) || STEP(self) == STEP_BOUNCES_OFF) && SCRIPT_AT(self) >= 0x8000);
        cpu.a = STEP(self); cpu.x = self;
        original(0xB60000 | STEP(self), RTS);
    }
    if (!STEP(CurObject)) { cpu.x = CurObject; go_on_with_script(); }
}
NATIVE(0xB6F571, bird, OBJ, 0) { bird(); }

/* $B6F7C3: type $228, the head. Whoever touches it breaks all eggs that lie there, and is pushed off while the bird is hard */
static void bird_head(void)
{
    u16 self = this_object();
    if (HitsLeft) {
        u16 boss = other_object(Boss);
        if (!(OBJ_STATE(boss) & BOSS_HARD)) {
            load_hit_box();
            u16 attributes = OBJ_ATTR(self);
            bool hit = kong_contact_by(0, CONTACT_BY_EGG);
            OBJ_ATTR(self) = attributes;
            if (hit) TalkEvents |= EGGS_BREAK;
        } else if (!PAUSE(boss)) {
            load_hit_box();
            if (contact_keeps_side(CONTACT_HURTS)) { push_kong_far(0x1E, 0xFE00); PAUSE(other_object(Boss)) = PAUSE_FRAMES; }
        }
    }
    run_animation();
}
NATIVE(0xB6F7C3, bird_head, OBJ, 0) { bird_head(); }

/* ---- called by the animations: $B6F71A-$B6F7C2 ------------------------------------------------------------------------------------------------------------- */
/* $B6F753: the animation is at its end: now what has been put off, and when it was turning the picture is turned over */
static void late_animations(void)
{
    u16 self = this_object(), part = other_object(PART(self));
    ASSUME(part);                               /* only animations of bosses with two halves call this */
    bool wanted = LATE_ANIMATION(self) | LATE_ANIMATION(part);
    if (LATE_ANIMATION(self)) { NextAnimation = LATE_ANIMATION(self); LATE_ANIMATION(self) = 0; }
    if (LATE_ANIMATION(part)) { NextPartAnimation = LATE_ANIMATION(part); LATE_ANIMATION(part) = 0; }
    if (OBJ_STATE(self) & BOSS_TURNS) {
        OBJ_STATE(self) &= ~BOSS_TURNS;
        OBJ_ATTR(self) ^= ATTR_FLIP_X;
        OBJ_ATTR(part) ^= ATTR_FLIP_X;
    } else if (!wanted) return;
    ASSUME(NextAnimation < 0x340 && NextPartAnimation < 0x340);     /* there are $340 animations; the numbers come from the scripts */
    if (NextAnimation) { start_animation(NextAnimation); NextAnimation = 0; }
    if (NextPartAnimation) { animate_as(other_object(PART(this_object())), NextPartAnimation); NextPartAnimation = 0; }      /* read again: the first animation may have called something */
}
NATIVE(0xB6F753, late_animations, RTL, 0) { late_animations(); }

/* $B6F904: beaten: begins to fall */
static void begin_to_fall(void)
{
    u16 back = this_object(), self = other_object(Boss);
    OBJ_STATE(self) |= BOSS_FALLS;
    FALL_SPEED(self) = 1;
    FALL_COUNT(self) = 0;
    FALL_ERROR(self) = 0xFFFF;
    animate_as(self, 0x020B);
    CurObject = back;
    start_animation(0x020C);
}
NATIVE(0xB6F904, begin_to_fall, RTL, 0) { ASSUME(cpu.x == CurObject); begin_to_fall(); }

/* the egg's: $B6F71A which way it rolls; $B6F725 it does not look at that again; $B6F72F rolls faster and faster; $B6F746 the shell is empty */
NATIVE(0xB6F71A, egg_picture, RTL, 0)     { if (OBJ_0C(this_object())) start_animation(OBJ_0C(CurObject)); }
NATIVE(0xB6F725, egg_has_picture, RTL, 0) { OBJ_STATE(this_object()) |= EGG_HAS_PICTURE; }
NATIVE(0xB6F72F, egg_spins, RTL, 0)
{
    u16 self = this_object();
    if (!(OBJ_STATE(self) & EGG_ROLLS) && (u16)(OBJ_ANIM_SPEED(self) + 0x20) < 0x0200) OBJ_ANIM_SPEED(self) += 0x20;
}
NATIVE(0xB6F746, egg_is_empty, RTL, 0) { u16 self = this_object(); OBJ_STATE(self) = (OBJ_STATE(self) | EGG_EMPTY) & ~EGG_HATCHES; }

/* ---- the egg ------------------------------------------------------------------------------------------------------------------------------------------------ */
enum { SHELL_EMPTY = 0, SHELL_ON_GROUND = 2, SHELL_ON_BIRD = 4, SHELL_ON_EGG = 6, SHELL_STILL = 8, SHELL_ROLLING = 10, MIRRORED = 0x0100 };

/* $B6F266: pieces of the shell fly off the object. List by kind, bank $BA: how many, then script, x, y, target speed, speed, y speed of each */
static void shell_flies(u16 self, u16 kind)
{
    u16 at = ba(0xAF10 + (u32)(kind & 0xFF));
    FightScratch = ba(at);
    ASSUME(FightScratch && FightScratch < 24);  /* ROM: 3 to 7 */
    do {
        spawn_bare(ba(at + 2));
        u16 piece = other_object(NewObject);
        /* mirrored: ~v, a 256th of a pixel off */
        OBJ_XTARGET(piece) = kind & MIRRORED ? ~ba(at + 8) : ba(at + 8);
        OBJ_XSPEED(piece)  = kind & MIRRORED ? ~ba(at + 10) : ba(at + 10);
        OBJ_YSPEED(piece)  = ba(at + 12);
        OBJ_X(piece) += ba(at + 4);
        OBJ_Y(piece) += ba(at + 6);
        at += 12;
    } while (--FightScratch);
    cpu.x = self;
}
NATIVE(0xB6F266, shell_flies, RTS, A | X) { u16 a = cpu.a, x = cpu.x; shell_flies(x, a); cpu.a = a; cpu.x = x; }

/* $B6FEA2: a burst where the two boxes of the last contact overlap */
void burst(void)
{
    call(0xBCFED8);                             /* own_whole_box(), found_whole_box(), effect_place() */
    call(0xBCFEC0);
    call(0xB3A334);
    spawn_script(0x103A);
}
NATIVE(0xB6FEA2, burst, RTS, X)     { burst(); cpu.x = CurObject; }
NATIVE(0xB6FE9E, burst_far, RTL, X) { burst(); cpu.x = CurObject; }

/* the bird may let another one go. Eggs of the rain do not count */
static void next_egg(void) { OBJ_STATE(other_object(Boss)) &= ~BOSS_EGG_OUT; }
static void next_egg_after(u16 egg) { if (!(OBJ_STATE(egg) & EGG_OF_RAIN)) next_egg(); }

/* does it touch the bird, its head or another egg? OtherObject */
static bool egg_touches(void) { load_hit_box(); return touches_thing(FEELS_EGGS); }
static bool is_bird(u16 other) { return OBJ_TYPE(other) == TYPE_BIRD || OBJ_TYPE(other) == TYPE_BIRD_HEAD; }

/* two eggs break each other */
static void both_break(u16 self)
{
    CurObject = other_object(OtherObject);
    remove_object();
    CurObject = self;
    shell_flies(self, SHELL_ON_EGG);
    play_sound(SOUND_BREAKS);
    remove_object();
    burst();
    next_egg_after(self);
}

/* the picture is at a whole pixel; the rest of the speed is EGG_COUNT / EGG_FASTER, FallError counts it */
static void fall_a_part(u16 self)
{
    u16 error = FallError - (FightScratch = EGG_COUNT(self));
    bool step = negative(error);
    FallError = step ? error + EGG_FASTER(self) : error;
    if (step) OBJ_Y(self)++;
}

/* below the picture: gone; otherwise its animation */
static void egg_goes(u16 self) { remove_object(); next_egg_after(self); }
static void egg_stays(u16 self) { if (OBJ_Y(self) >= GONE_Y) egg_goes(self); else run_animation(); }

/* $B6F07C and before: thrown by a Kong */
static void egg_flies(u16 self)
{
    if (egg_touches()) {
        if (!is_bird(other_object(OtherObject))) { both_break(self); return; }
        shell_flies(self, negative(EGG_XSPEED(self)) ? SHELL_ON_BIRD : SHELL_ON_BIRD | MIRRORED);
        bird_is_hit(self);
        CurObject = self;
        remove_object();
        burst();
        next_egg_after(self);
        return;
    }
    OBJ_X(self) += EGG_XSPEED(self);
    OBJ_Y(self) += EGG_YSPEED(self);
    if (OBJ_Y(self) >= GROUND_Y) {
        shell_flies(self, negative(EGG_XSPEED(self)) ? SHELL_ON_GROUND | MIRRORED : SHELL_ON_GROUND);
        play_sound(SOUND_BREAKS);
        remove_object();
        if (!(OBJ_STATE(self) & EGG_OF_RAIN)) { next_egg(); egg_is_lost(); }
        return;
    }
    if (++EGG_COUNT(self) == EGG_FASTER(self)) { EGG_COUNT(self) = 0; EGG_YSPEED(self)++; }
    fall_a_part(self);
    egg_stays(self);
}

/* across: whole pixels, sixteenths, and slower every EGG_BRAKE_EVERY frames once it has gone its way */
static void egg_rolls(u16 self)
{
    u16 speed = EGG_XSPEED(self);
    OBJ_X(self) += speed;
    EGG_WAY(self) -= absolute(speed);
    EGG_ERROR(self) -= FightScratch = EGG_XPART(self);
    if (negative(EGG_ERROR(self))) { EGG_ERROR(self) += 16; OBJ_X(self) += EGG_DIR(self); EGG_WAY(self)--; }

    if (!(OBJ_STATE(self) & EGG_SLOWS)) {
        if (!negative(EGG_WAY(self))) return;
        OBJ_STATE(self) |= EGG_SLOWS;
        OBJ_XPUSH(self) = 0xFF80;               /* nobody reads it (probably) */
        EGG_LOSS(self) += number(0x1A);
        OBJ_XTARGET(self) = 10;                 /* EGG_BRAKE_EVERY */
        EGG_BRAKE(self) = 10;
        return;
    }
    if (--EGG_BRAKE(self)) return;
    EGG_BRAKE(self) = EGG_BRAKE_EVERY(self);
    u8 part = EGG_XPART(self) - 1;
    if (!part) {                                /* 16 sixteenths of the next whole pixel */
        if (EGG_XSPEED(self)) EGG_XSPEED(self) -= EGG_DIR(self);
        if (!EGG_XSPEED(self)) { OBJ_STATE(self) &= ~EGG_ROLLS; return; }
        part = 16;
    }
    EGG_XPART(self) = part;
}

static void egg_falls(u16 self)
{
    OBJ_Y(self) += EGG_YSPEED(self);
    if (!(OBJ_STATE(self) & EGG_OF_RAIN) && OBJ_Y(self) >= GROUND_Y) {
        play_sound(SOUND_LANDS);
        OBJ_STATE(self) |= EGG_LANDED;
        OBJ_Y(self) = GROUND_Y;
        EGG_COUNT(self) = EGG_FASTER(self) - 2;
        FallError = EGG_FASTER(self) - 3;
        EGG_YSPEED(self) = ~EGG_YSPEED(self) + EGG_LOSS(self) + EGG_FIRST_LOSS(self);
        FightScratch = EGG_FIRST_LOSS(self);
        EGG_FIRST_LOSS(self) = 0;
        s16 speed = EGG_YSPEED(self);
        if (speed > 0 || (speed < 0 && speed >= -3)) {      /* too slow to go up again. Exactly 0 goes on */
            EGG_COUNT(self) = 0;
            EGG_YSPEED(self) = 0;
            FallError = 0xFFFF;
            EGG_XSPEED(self) = 0;
            OBJ_STATE(self) &= ~(EGG_FALLS | EGG_ROLLS);
            return;
        }
    }
    if (++EGG_COUNT(self) == EGG_FASTER(self)) {
        EGG_COUNT(self) = 0;
        if (!++EGG_YSPEED(self)) set_priority(self, 0x3000);        /* from the highest point on it is in front */
    }
    fall_a_part(self);
}

/* on its way it hurts, or can be jumped on: then it falls straight down */
static void egg_moves(u16 self)
{
    if (!(OBJ_STATE(self) & EGG_HAS_HIT)) {
        load_hit_box();
        u16 attributes = OBJ_ATTR(self);
        bool hit = kong_contact_by(0x0018, CONTACT_BY_EGG);
        u16 result = HitResult;
        OBJ_ATTR(self) = attributes;
        if (hit && result == HIT_BOUNCED) {     /* as in bird() */
            push_kong_far(0x1E, 0xFF00);
            u16 boss = other_object(Boss);
            if (OBJ_STATE(boss) & BOSS_HOVERS) HOVER_TIME(boss) = 1;
            EGG_YSPEED(self) = 4;
            EGG_XSPEED(self) = 0;
            OBJ_STATE(self) = (OBJ_STATE(self) & ~EGG_ROLLS) | EGG_HAS_HIT;
            OBJ_GROUND_BELOW(self) = 100;       /* EGG_LOSS: stops at the ground */
        }
    }
    if ((OBJ_STATE(self) & (EGG_ROLLS | EGG_LANDED)) == (EGG_ROLLS | EGG_LANDED)) egg_rolls(self);
    if (OBJ_STATE(self) & EGG_FALLS) egg_falls(self);
}

/* it is in the hands of a Kong */
static void egg_is_held(u16 self)
{
    u16 boss = other_object(Boss);
    if (OBJ_STATE(boss) & BOSS_HOVERS) HOVER_TIME(boss) = 1;        /* it does not wait any longer */
    if (egg_touches()) {
        u16 other = other_object(OtherObject);
        if (is_bird(other)) {
            CarriedThing = 0;
            OBJ_STATE(self) &= ~EGG_HELD;
            next_egg();
            shell_flies(self, SHELL_EMPTY);
            bird_is_hit(self);
            CurObject = self;
            remove_object();
            burst();
            return;
        }
        egg_is_lost();
        if (OBJ_STATE(other) & (EGG_ROLLS | EGG_FALLS)) {
            CarriedThing = 0;
            OBJ_STATE(self) &= ~EGG_HELD;
            both_break(self);
            return;
        }
    }
    hold_in_hands_far();
    u16 message = OBJ_MESSAGE(self);
    if (!message) return;
    OBJ_MESSAGE(self) = 0;
    switch (message) {
    case MSG_CARRY:                             /* put down (probably) */
        OBJ_STATE(self) &= ~EGG_HELD;
        OBJ_CONTACT(self) = 0x1001;
        break;
    case MSG_THROW: case MSG_THROW_2: case MSG_DROP: {
        OBJ_STATE(self) = (OBJ_STATE(self) & ~EGG_HELD) | EGG_THROWN;
        bool left = looks_left(active_kong());
        EGG_DIR(self) = left ? 0xFFFF : 1;
        EGG_XSPEED(self) = left ? -7 : 7;
        start_animation(left ? 0x0304 : 0x0303);
        EGG_COUNT(self) = 1;
        EGG_FASTER(self) = 10;
        FallError = 5;
        EGG_YSPEED(self) = 0;
        OBJ_X(self) += EGG_XSPEED(self);
        break; }
    }
}

/* $B6F102: it lies there, or a Kong has it */
static void egg_waits(void)
{
    u16 self = this_object();
    if (OBJ_STATE(self) & EGG_HELD) { egg_is_held(self); return; }
    OBJ_COLLIDES(self) |= 1;                    /* can be picked up */
    u16 message = OBJ_MESSAGE(self);
    if (!message) return;
    OBJ_MESSAGE(self) = 0;
    if (message != MSG_CARRY) return;
    OBJ_STATE(self) |= EGG_HELD;
    OBJ_COLLIDES(self) &= ~3;
}
NATIVE(0xB6F102, egg_waits, RTS, X) { egg_waits(); cpu.x = CurObject; }

/* $B6ECF3: type $1B4 */
static void egg(void)
{
    u16 self = this_object();
    if (TalkEvents & EGGS_BREAK) {              /* all of them break */
        remove_object();
        s16 speed = EGG_XSPEED(self);
        shell_flies(self, speed < -1 ? SHELL_ROLLING | MIRRORED : speed > 0 ? SHELL_ROLLING : SHELL_STILL);
        next_egg_after(self);
        return;
    }
    u16 state = OBJ_STATE(self);
    if (!(state & EGG_LOOSE)) { egg_stays(self); return; }          /* in the claws */
    if (state & EGG_THROWN) { egg_flies(self); return; }
    if (state & EGG_HATCHES) { OBJ_COLLIDES(self) &= ~1; egg_stays(self); return; }
    if (state & EGG_EMPTY) {                    /* the animation has shown it: gone with a burst */
        egg_is_lost();
        shell_flies(self, SHELL_EMPTY);
        spawn_script(0x103A);
        OBJ_X(NewObject) = OBJ_X(self) - 2;
        OBJ_Y(NewObject) = OBJ_Y(self) - 15;
        egg_goes(self);
        return;
    }
    if (state & (EGG_FALLS | EGG_ROLLS)) { egg_moves(self); egg_stays(self); return; }
    if (TalkEvents & EGGS_STOP_PAUSE) {
        TalkEvents &= ~EGGS_STOP_PAUSE;
        end_pause();
        OBJ_STATE(self) &= ~EGG_HAS_HIT;
    }
    if (!(OBJ_STATE(self) & EGG_HAS_PICTURE)) OBJ_0C(self) = negative(EGG_DIR(self)) ? 0x02E8 : 0x02E9;
    egg_waits();
    if (!(OBJ_STATE(self) & EGG_HELD) && !--EGG_TIME(self)) {
        start_animation(0x02A3);
        OBJ_STATE(self) |= EGG_HATCHES;
    }
    egg_stays(self);
}
NATIVE(0xB6ECF3, egg, OBJ, 0) { egg(); }
