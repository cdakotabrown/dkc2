/* What the captain's gun shoots: type $270, the ball (it is also what beats him), and type $2A0, everything else: things with spikes, barrels, coloured clouds.
 * And the shot in the scene with the tied ape, type $28C. docs/bank6a.md */
#include "bank6a.h"

/* state bits that mean something else for type $2A0, and more of them */
enum { SHOT_STRAIGHT = 0x0001, SHOT_JUMPS = 0x0002 /* up again from the ground */, SHOT_CLOUD_FREEZE = 0x0400, SHOT_CLOUD_DIZZY = 0x0800, SHOT_CLOUD_SLOW = 0x1000, SHOT_FLIES_ON = 0x4000, SHOT_IS_CLOUD = 0x1C00,
       SHOT_CIRCLES = 0x0200 };
enum { MOVE_IN_CIRCLE = 10 };                   /* OBJ_MOVEMENT: docs/enemy.md, "Movement programs" */
#define TURN_X(o)        OBJ_42(o)              /* how the speeds go to their targets: for turn_xspeed(), turn_yspeed() */
#define TURN_Y(o)        OBJ_44(o)
#define STRAIGHT_TIME(o) OBJ_46(o)              /* frames before gravity and the like begin */

/* ---- helpers -------------------------------------------------------------------------------------------------------------------------------------- */
/* $B6AD29: it bursts into three clouds. The list: how many, then for each: script, x, y, x target, x speed, y speed.
 * The original looks at its own return address to know whether they go the other way: bit 8 is 0 when type $270 has called, 1 when type $2A0 has. Probably a
 * leftover: at some time the caller's object was on the stack, and what was tested was its side. */
void puff_away(bool mirrored)
{
    enum { CLOUDS = 0xD14B, CLOUD_SCRIPT = 2, CLOUD_X = 4, CLOUD_Y = 6, CLOUD_XTARGET = 8, CLOUD_XSPEED = 10, CLOUD_YSPEED = 12, CLOUD_SIZE = 12 };
    play_sound(0x0774);
    u16 at = CLOUDS;
    FightScratch = b6(at);
    do {
        cpu.y = b6(at + CLOUD_SCRIPT);
        call(0xBB8418);                         /* spawn_script() with sprite tiles that are there already */
        u16 cloud = NewObject, flip = mirrored ? 0xFFFF : 0;
        OBJ_XTARGET(cloud) = b6(at + CLOUD_XTARGET) ^ flip;
        OBJ_XSPEED(cloud) = b6(at + CLOUD_XSPEED) ^ flip;
        OBJ_YSPEED(cloud) = b6(at + CLOUD_YSPEED);
        OBJ_X(cloud) += b6(at + CLOUD_X);
        OBJ_Y(cloud) += b6(at + CLOUD_Y);
        at += CLOUD_SIZE;
    } while (--FightScratch);
}
NATIVE(0xB6AD29, puff_away, RTS, 0) { puff_away(W16((u16)(cpu.s + 1)) & 0x0100); }

/* $B6AD9B: the Kong's hands are empty. false = what it carries is the other Kong */
bool kong_drops_it(void)
{
    if (CarriedThing == OtherKong) return false;
    CarriedThing = 0;
    return true;
}
NATIVE(0xB6AD9B, kong_drops_it, RTS, X | C) { cpu.c = kong_drops_it(); }

/* $B6A3A1 */
void drop(u16 object)
{
    OBJ_XSPEED(object) = OBJ_XTARGET(object) = 0;
    OBJ_YTARGET(object) = 0x0900;
    OBJ_YSPEED(object) = 0x0100;
}
NATIVE(0xB6A3A1, drop_shot, RTS, X) { ASSUME(is_object(cpu.x)); drop(cpu.x); }

/* $B699C5: NewObject to the mouth of the gun, 40 pixels before the captain */
void put_at_gun(void)
{
    u16 self = this_object();
    OBJ_Y(NewObject) = OBJ_Y(self) - 11;
    OBJ_X(NewObject) = near_gun(self, 40);
}
NATIVE(0xB699C5, put_at_gun, RTS, X | Y) { ASSUME(is_object(NewObject)); put_at_gun(); cpu.x = CurObject; cpu.y = NewObject; }

/* $B69C70 */
static void fly_away(void)
{
    u16 self = this_object();
    turn_xspeed(TURN_X(self));
    turn_yspeed(TURN_Y(self));
    move_by_speed();
    remove_if_away();
}
NATIVE(0xB69C70, fly_away, RTS, 0) { ASSUME(cpu.x == this_object()); fly_away(); }

/* $B69C87: past the ends of the ship's deck */
static bool remove_outside(void)
{
    u16 x = OBJ_X(this_object());
    if (x >= 0xE8 && x < 0x0312) return false;
    remove_object();
    return true;
}
NATIVE(0xB69C87, remove_outside, RTS, X | C) { cpu.c = remove_outside(); cpu.x = CurObject; }

/* $B69E7D: up and back, and it harms nobody any more */
static void bounce_off(u16 shot)
{
    OBJ_STATE(shot) |= SHOT_HARMLESS;
    OBJ_XSPEED(shot) = negative(OBJ_XSPEED(shot)) ? 0x0400 : 0xFC00;
    OBJ_YSPEED(shot) = 0xF610;
    OBJ_XTARGET(shot) = 0;
    OBJ_YTARGET(shot) = 0x1000;
    TURN_X(shot) = TURN_Y(shot) = 7;
    OBJ_COLLIDES(shot) &= ~1;
}
NATIVE(0xB69E7D, shot_bounces_off, RTS, X) { ASSUME(is_object(cpu.x)); bounce_off(cpu.x); }

/* $B69EB0: two shots have met: apart; the other one falls out of the picture */
static void knock_both(void)
{
    u16 self = this_object(), other = other_object(OtherObject);
    bounce_off(self);
    OBJ_STATE(other) |= SHOT_KNOCKED;
    bounce_off(other);
    OBJ_YSPEED(other) += OBJ_YSPEED(other) >> 1 | 0x8000;       /* half as much again */
    bool right = OBJ_X(self) >= OBJ_X(other);
    OBJ_XSPEED(self) = right ? 0x0400 : 0xFC00;
    OBJ_XSPEED(other) = right ? 0xFC00 : 0x0400;
}
NATIVE(0xB69EB0, knock_both, RTS, 0) { ASSUME(is_object(OtherObject)); knock_both(); }

/* $B69C9F: the Kong strikes something with the ball in its hands: the ball goes up */
static void ball_jumps(u16 self)
{
    bool left = self == CarriedThing ? !looks_left(active_kong()) : !negative(OBJ_XSPEED(self));
    OBJ_XSPEED(self) = left ? 0xFC00 : 0x0400;
    OBJ_YSPEED(self) = 0xF610;
    OBJ_XTARGET(self) = 0;
    OBJ_YTARGET(self) = 0x1000;
    OBJ_COLLIDES(self) &= ~1;
}
NATIVE(0xB69C9F, ball_jumps, RTS, A | C) { ASSUME(cpu.x == this_object()); ball_jumps(cpu.x); cpu.a = OBJ_COLLIDES(CurObject); cpu.c = 1; }     /* the caller asks; it is always so */

/* the captain can be hit: he is not between two places */
static bool captain_is_there(void) { return !(OBJ_VISIBLE(other_object(Boss)) & HIDDEN); }
static void bounce_off_captain(u16 self)
{
    play_sound(0x056B);
    contact_puff();
    bounce_off(self);
}

/* $B69CF2: the ball has flown into the gun while it draws in air */
void captain_is_hit(void)
{
    u16 self = this_object();
    play_sound(0x0768);
    if (BarrelWithKong) {
        CurObject = BarrelWithKong;
        remove_object();
        break_barrel();
        CurObject = self;
    }
    FightFlags |= FIGHT_SHOTS_GO;
    contact_puff();
    PullTime = 0;
    if (LevelNumber == LEVEL_LAST_FIGHT) {
        OBJ_STATE(other_object(Boss)) |= BOSS_AWAY;
        animate_other(Boss, 0x025A);
        animate_other(BossPart, 0x025B);
    } else if (HitsLeft == 1) {
        animate_other(Boss, 0x0283);
        animate_other(BossPart, 0x0284);
    } else {
        animate_other(Boss, 0x0270);
        animate_other(BossPart, 0x0271);
    }
    wind_stops();
    CurObject = self;
    STEP(other_object(Boss)) = STEP_NOTHING;
    kong_drops_it();
    SpecialShot = 0;
    remove_object();
}
/* the barrel is one of the objects, or none: an invented one in the stack page ($01E0) is "removed" over the original's own pushes (phx at $B69D00), which the C does not have */
NATIVE(0xB69CF2, captain_is_hit, RTS, 0) { ASSUME(BarrelWithKong == 0 || is_object(BarrelWithKong)); captain_is_hit(); }

/* $B6A1C2: the Kong has it in its hands */
static void in_hands(void)
{
    u16 self = this_object();
    OBJ_STATE(self) &= ~SHOT_STILL_ROLLS;
    load_hit_box();
    if (touches_thing(0x20)) {
        u16 other = other_object(OtherObject);
        if ((OBJ_TYPE(other) == TYPE_BALL || OBJ_TYPE(other) == TYPE_SHOT) && OBJ_STATE(other) & SHOT_FLIES) {
            CarriedThing = 0;
            knock_both();
            return;
        }
    }
    OBJ_STATE(self) &= ~SHOT_BOUNCED;
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    switch (message) {
    case 0: hold_in_hands(); OBJ_STATE(this_object()) &= ~SHOT_HARMLESS; break;
    case MSG_CARRY: OBJ_COLLIDES(self) |= 1; break;
    case MSG_CARRY_2: case MSG_THROW: case MSG_DROP: case MSG_THROW_2:
        OBJ_STATE(self) |= SHOT_ON_GROUND;
        OBJ_COLLIDES(self) &= ~1;
        TURN_Y(self) = 6;
        TURN_X(self) = 9;
        OBJ_XTARGET(self) = 0;
        OBJ_YTARGET(self) = 0x0900;
        break;
    default: CarriedThing = 0; ball_jumps(self); break;
    }
}
NATIVE(0xB6A1C2, shot_in_hands, RTS, 0) { in_hands(); }

/* drawn, but it blinks while the gun draws in air */
static void show_shot(void) { OBJ_VISIBLE(this_object()) = FightFlags & FIGHT_SHOTS_SEEN ? 0 : HIDDEN; }

/* it touches the ground: jumps up again or stays there */
static void touch_ground(u16 self)
{
    bool stays = (OBJ_CONTACT(self) & 0x0101) == 0x0101;        /* now and in the frame before */
    if (OBJ_CONTACT(self) & 1) {
        if (OBJ_STATE(self) & SHOT_STILL_ROLLS) OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
        else if (OBJ_YSPEED(self) < 0x02FF) stays = true;
        else {
            OBJ_YSPEED(self) = negate(OBJ_YSPEED(self));
            OBJ_YTARGET(self) = 0x0600;
            TURN_X(self) = 9;
            TURN_Y(self) = 9;
            OBJ_STATE(self) = (OBJ_STATE(self) | SHOT_BOUNCED | SHOT_STILL_ROLLS) & ~SHOT_FLIES;
        }
    }
    if (stays) {
        OBJ_YSPEED(self) = OBJ_YTARGET(self) = OBJ_XTARGET(self) = 0;
        OBJ_STATE(self) = (OBJ_STATE(self) & ~SHOT_STILL_ROLLS) | SHOT_ON_GROUND;
        TURN_X(self) = 10;
    } else if ((OBJ_CONTACT(self) & 0x0101) == 1) play_sound(0x056B);
}

/* moves; false = it is gone */
static bool move_shot(u16 self)
{
    if (OBJ_STATE(self) & SHOT_FLIES && STRAIGHT_TIME(self)) STRAIGHT_TIME(self)--;
    else {
        turn_xspeed(TURN_X(self));
        turn_yspeed(TURN_Y(self));
    }
    if (OBJ_STATE(self) & SHOT_THROUGH_WALLS) {
        move_by_speed();
        return !remove_outside();
    }
    move_on_map();
    return true;
}

/* it lies there and can be picked up */
static void lies_there(u16 self)
{
    OBJ_COLLIDES(self) |= 1;
    if (CarriedThing == self) { in_hands(); return; }
    OBJ_STATE(self) |= SHOT_HARMLESS;
    u16 message = OBJ_MESSAGE(self);
    OBJ_MESSAGE(self) = 0;
    if (message == MSG_CARRY) OBJ_COLLIDES(self) &= ~3;
}

/* ---- type $270: the ball ------------------------------------------------------------------------------------------------------------------------- */
/* What a thrown ball meets. NOTHING_MET: it goes on over the ground */
enum { NOTHING_MET, MET_SOMETHING, SWALLOWED };
static int thrown_ball_meets(u16 self, bool ball)
{
    load_hit_box();
    if (!touches_thing(0x20)) return NOTHING_MET;
    u16 other = other_object(OtherObject);
    switch (OBJ_TYPE(other)) {
    case TYPE_CAPTAIN_PART:                     /* his gun */
        if (!captain_is_there()) return NOTHING_MET;
        if (PullTime) { captain_is_hit(); return SWALLOWED; }
        bounce_off_captain(self);
        return MET_SOMETHING;
    case TYPE_CAPTAIN:
        if (!captain_is_there()) return NOTHING_MET;
        bounce_off_captain(self);
        return MET_SOMETHING;
    case TYPE_BALL:
        if (!ball) return NOTHING_MET;
        /* fall through */
    case TYPE_SHOT:
        if (OBJ_STATE(other) & SHOT_BOUNCED) return NOTHING_MET;
        knock_both();
        return MET_SOMETHING;
    }
    return NOTHING_MET;
}

/* $B69A5A */
static void ball(void)
{
    if (FightFlags & FIGHT_SHOTS_GO) {
        kong_drops_it();
        SpecialShot = 0;
        remove_object();
        puff_away(false);
        return;
    }
    u16 self = this_object();
    if (OBJ_STATE(self) & SHOT_KNOCKED) { fly_away(); run_animation(); show_shot(); return; }
    if (self == CarriedThing) { in_hands(); show_shot(); return; }
    if (OBJ_STATE(self) & (SHOT_HURTS | SHOT_FLIES)) { load_hit_box(); contact_keeps_side(0); }
    int met = NOTHING_MET;
    if (self == CarriedThing || !(OBJ_STATE(self) & SHOT_FLIES)) {
        if (!(OBJ_STATE(self) & SHOT_HARMLESS)) {
            met = thrown_ball_meets(self, true);
            if (met == SWALLOWED) { show_shot(); return; }
            if (met == NOTHING_MET) {
                if (self == CarriedThing) { in_hands(); show_shot(); return; }
                if (!(OBJ_STATE(self) & SHOT_STILL_ROLLS)) OBJ_XTARGET(self) = 0;
            }
        }
    }
    if (met == NOTHING_MET) touch_ground(self);
    if (!move_shot(self)) return;
    if (!OBJ_XSPEED(self)) {
        OBJ_X_FRACTION(self) = 0;
        if (!(OBJ_STATE(self) & SHOT_LIES)) {
            if (!(OBJ_STATE(self) & SHOT_TO_BARREL)) { lies_there(self); show_shot(); return; }
            OBJ_STATE(self) = (OBJ_STATE(self) | SHOT_LIES) & ~SHOT_TO_BARREL;
            start_animation(0x0268);
        }
    }
    run_animation();
    show_shot();
}
NATIVE(0xB69A5A, ball_object, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xB6; ball(); cpu.db = db; }

/* ---- type $2A0: everything else he shoots -------------------------------------------------------------------------------------------------------- */
/* a cloud has touched the Kong. true = it is used up */
static bool cloud_touches_kong(u16 self)
{
    if (LevelNumber != LEVEL_LAST_FIGHT) {
        if (OBJ_STATE(self) & SHOT_CLOUD_FREEZE) {
            if (!ask_kong_action(ASK_FREEZE_AIR)) return false;
            KongActionValue = 0x13;
            if (CarriedThing && kong_drops_it()) {
                drop(this_object());            /* a slip: this is the cloud, which is removed at once, not the thing in the hands */
                TURN_Y(this_object()) = 11;
            }
            return true;
        }
        if (OBJ_STATE(self) & SHOT_CLOUD_DIZZY) {
            if (!PaletteEffectWanted) { PaletteEffectWanted = 2; DizzyTime = 0x0100; }
            return true;
        }
    }
    if (!PaletteEffectWanted) PaletteEffectWanted = 1;
    return true;
}

static void special_shot_is_gone(u16 self) { if (SpecialShot == self) SpecialShot = 0; }

/* it hurts; if this is the one that can be used, a Kong that jumps on it gets something to throw */
static void shot_and_kong(u16 self)
{
    load_hit_box();
    if (!contact_keeps_side(SpecialShot == self ? 0x0C18 : 0)) return;
    /* the original also asks for HIT_BEATEN, but looks at the flags of X there: that is never true */
    if (HitResult != HIT_BOUNCED) return;
    push_kong(0x1E, 0xFF00);
    break_barrel();
    start_animation(0x0280);
    set_palette_number(self, 9);
    drop(self);
    TURN_X(self) = 0;
    TURN_Y(self) = 11;
    OBJ_STATE(self) &= 0xE17C;
    if (OBJ_X(self) >= 0x028A) OBJ_X(self) = 0x0289;
}

/* it flies on and on. JUMPS: it comes back up from the ground, with the speeds it brought along */
static void shot_flies(u16 self, bool jumps)
{
    if (jumps && OBJ_Y(self) >= 0x01C1) {
        play_sound(0x056B);
        OBJ_YSPEED(self) = OBJ_46(self);
        OBJ_YTARGET(self) = OBJ_48(self);
    }
    turn_xspeed(TURN_X(self));
    turn_yspeed(TURN_Y(self));
    move_by_speed();
    if (remove_outside()) special_shot_is_gone(self);
}

/* it circles round a point that flies: OBJ_22, OBJ_28 is the point, OBJ_46 its angle, OBJ_4C what is added in each frame */
static void loop_sound(u16 sound, bool on) { cpu.a = sound; cpu.c = on; call(0xB3814F); }
static void shot_circles(u16 self)
{
    OBJ_X(self) = OBJ_22(self);
    OBJ_Y(self) = OBJ_28(self);
    turn_xspeed(OBJ_4A(self) & 0xFF);
    turn_yspeed(OBJ_4A(self) >> 8);
    move_by_speed();
    bool gone = OBJ_X(self) >= 0x02C0;
    if (gone) remove_object(); else gone = remove_outside();
    loop_sound(SpecialShot == self ? 0x0652 : 0x076A, !gone);
    if (gone) { special_shot_is_gone(self); return; }
    OBJ_22(self) = OBJ_42(self) = OBJ_X(self);
    OBJ_28(self) = OBJ_44(self) = OBJ_Y(self);
    u16 angle = OBJ_46(self);
    ASSUME((OBJ_MOVEMENT(self) & 0xFF) == MOVE_IN_CIRCLE);
    call(0xBEF039);                             /* run_movement(): round OBJ_42, OBJ_44 */
    OBJ_46(self) = angle + OBJ_4C(self);
}

/* $B69EEA */
static void shot(void)
{
    if (FightFlags & FIGHT_SHOTS_GO) {
        kong_drops_it();
        SpecialShot = 0;
        remove_object();
        puff_away(true);
        return;
    }
    u16 self = this_object();
    if (OBJ_STATE(self) & SHOT_KNOCKED) { fly_away(); run_animation(); show_shot(); return; }
    if (self == CarriedThing) { in_hands(); show_shot(); return; }
    if (OBJ_STATE(self) & SHOT_IS_CLOUD) {
        load_hit_box();
        if (touches_player(0x10) && cloud_touches_kong(self)) { remove_object(); return; }
    } else if (OBJ_STATE(self) & SHOT_FLIES) shot_and_kong(self);
    self = this_object();
    u16 state = OBJ_STATE(self);
    if (self != CarriedThing) {
        if (state & SHOT_STRAIGHT)                          { shot_flies(self, false); run_animation(); show_shot(); return; }
        if (state & SHOT_JUMPS)                             { shot_flies(self, true);  run_animation(); show_shot(); return; }
        if (state & SHOT_CIRCLES)                           { shot_circles(self);      run_animation(); show_shot(); return; }
        if (state & SHOT_CLOUD_FREEZE)                      { shot_flies(self, false); run_animation(); show_shot(); return; }
        if (state & SHOT_CLOUD_DIZZY)                       { shot_flies(self, true);  run_animation(); show_shot(); return; }
        if (state & SHOT_CLOUD_SLOW)                        { shot_circles(self);      run_animation(); show_shot(); return; }
        if (state & SHOT_FLIES_ON)                       { shot_flies(self, false); run_animation(); return; }
    }
    /* now it is a thing that a Kong can throw */
    int met = NOTHING_MET;
    if ((self == CarriedThing || !(state & SHOT_FLIES)) && !(state & SHOT_HARMLESS)) {
        met = thrown_ball_meets(self, false);
        if (met == SWALLOWED) { show_shot(); return; }
        if (met == NOTHING_MET) {
            if (self == CarriedThing) { in_hands(); show_shot(); return; }
            if (!(OBJ_STATE(self) & SHOT_STILL_ROLLS)) OBJ_XTARGET(self) = 0;
        }
    }
    if (met == NOTHING_MET) touch_ground(self);
    if (!move_shot(self)) return;
    if (!OBJ_XSPEED(self)) {
        OBJ_X_FRACTION(self) = 0;
        if (OBJ_STATE(self) & SHOT_BOUNCED) { lies_there(self); show_shot(); return; }
    }
    run_animation();
    show_shot();
}
NATIVE(0xB69EEA, shot_object, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xB6; shot(); cpu.db = db; }

/* ---- type $28C: the shot that hits the tied ape in the scene before the fight --------------------------------------------------------------------- */
static void shot_at_ape(void)
{
    u16 self = this_object();
    turn_xspeed(TURN_X(self));
    turn_yspeed(TURN_Y(self));
    move_by_speed();
    if (!OBJ_46(self)) {
        load_hit_box();
        if (touches_thing(0x0200)) {
            enum { APE_IS_KNOCKED = 0xA609 };
            ApeHits++;
            OBJ_STATE(other_object(Ape)) = 1;
            OBJ_42(other_object(Ape)) = APE_IS_KNOCKED;
            animate_other(Ape, 0x0252);
            animate_other(ApeUpper, 0x0253);
            OBJ_46(self)++;
            OBJ_XSPEED(self) = 0x0300;
            OBJ_XTARGET(self) = 0;
            OBJ_YSPEED(self) = 0xF200;
            OBJ_YTARGET(self) = 0x0A00;
        }
    }
    run_animation();
    remove_if_away();
}
NATIVE(0xB699EB, shot_at_ape, OBJ, 0) { ASSUME(is_object(Ape) || OBJ_46(this_object())); shot_at_ape(); }

/* ---- how each salvo is shot: table $B6C242, by HitsLeft, called when ShotWait is over (command $2A of the script) ----------------------------------- */
/* The shots of a salvo are in a list in bank $BA; the sideways values are for a captain who looks right. */
enum { SALVO_XSPEED = 0, SALVO_YSPEED = 2, SALVO_XTARGET = 4, SALVO_YTARGET = 6, SALVO_8 = 8, SALVO_A = 10, SALVO_C = 12, SALVO_E = 14, SALVO_10 = 16 };

static u16 side(u16 value) { return forward(this_object(), value); }

static u16 new_shot(u16 state)
{
    put_at_gun();
    OBJ_STATE(NewObject) |= state;
    return NewObject;
}
static void shoot_ball(void)        { play_sound(0x051A); spawn_script(0x1F8A); }
static void shoot(u16 number)       { play_sound(0x051A); spawn(number); }
static void speeds_from_list(u16 shot)
{
    OBJ_XSPEED(shot)  = side(ba(ShotList + SALVO_XSPEED));
    OBJ_XTARGET(shot) = side(ba(ShotList + SALVO_XTARGET));
    OBJ_YSPEED(shot)  = ba(ShotList + SALVO_YSPEED);
    OBJ_YTARGET(shot) = ba(ShotList + SALVO_YTARGET);
}
static void turns_from_list(u16 shot)
{
    TURN_X(shot) = ba(ShotList + SALVO_8);
    TURN_Y(shot) = ba(ShotList + SALVO_A);
}

/* $B69687: the last shot of a salvo is one that can be used, if there is none yet */
static bool shoot_special(void)
{
    if (SpecialShot) return false;
    spawn(0x0184);
    play_sound(0x051A);
    SpecialShot = NewObject;
    start_new_animation(negative(OBJ_XSPEED(NewObject)) ? 0x027D : 0x0281);         /* the speed is not set yet: always the second */
    return true;
}
NATIVE(0xB69687, shoot_special, RTS, C) { cpu.c = !shoot_special(); }
static void shoot_spikes(void)
{
    if (ShotsLeft == 1 && shoot_special()) return;
    shoot(0x0186);
    start_new_animation(0x0282);
}

/* balls that fly level: 9, 8 and 7 hits left */
static void ball_flies(u16 ball)
{
    OBJ_XSPEED(ball) = side(0x0300);
    OBJ_XTARGET(ball) = 0;
    TURN_X(ball) = 5;
    TURN_Y(ball) = 3;
    OBJ_YSPEED(ball) = 0;
    OBJ_YTARGET(ball) = 0x0200;
}
NATIVE(0xB6949C, salvo_9, RTS, 0)
{
    shoot_ball();
    u16 ball = new_shot(SHOT_FLIES | SHOT_HARMLESS);
    ball_flies(ball);
    STRAIGHT_TIME(ball) = 1;
}

/* $B69557 */
static void roll_on(u16 ball) { OBJ_STATE(ball) |= SHOT_FLIES | SHOT_HARMLESS | SHOT_TO_BARREL; }
NATIVE(0xB69557, roll_on, RTS, X | Y) { ASSUME(is_object(cpu.y)); roll_on(cpu.y); }

NATIVE(0xB694F3, salvo_8, RTS, 0)
{
    shoot_ball();
    u16 ball = new_shot(SHOT_HURTS);
    SpecialShot = ball;
    roll_on(ball);
    ball_flies(ball);
    STRAIGHT_TIME(ball) = 26;
    start_new_animation(0x0289);
}
/* two balls, one far, one near. By chance (is the frame's number odd?) the first is the special one, else the second */
NATIVE(0xB69572, salvo_7, RTS, 0)
{
    shoot_ball();
    u16 ball = new_shot(SHOT_HURTS);
    if (ShotsLeft == 1) {
        STRAIGHT_TIME(ball) = 8;
        if (!SpecialShot) SpecialShot = ball;
    } else {
        STRAIGHT_TIME(ball) = 46;
        ShotWait = 45;
        if (FrameCounter & 1) SpecialShot = ball;
    }
    roll_on(ball);
    ball_flies(ball);
    start_new_animation(0x0289);
}

/* 6 hits left, and the unused twin of 3: straight lines at several heights */
static void line_from_list(u16 shot)
{
    speeds_from_list(shot);
    turns_from_list(shot);
    ShotWait = ba(ShotList + SALVO_C);
    OBJ_Y(shot) += ba(ShotList + SALVO_E);
    ShotList += 16;
    cpu.db = 0xB6;
}
NATIVE(0xB695ED, salvo_6, RTS, 0)
{
    shoot_spikes();
    put_at_gun();
    u16 shot = NewObject;
    if (LevelNumber == LEVEL_LAST_FIGHT) bring_forward(shot);
    OBJ_STATE(shot) |= SHOT_FLIES | SHOT_HARMLESS | SHOT_STRAIGHT;
    line_from_list(shot);
}
NATIVE(0xB697FC, salvo_3, RTS, 0) { shoot(0x0182); line_from_list(new_shot(SHOT_CLOUD_FREEZE | SHOT_FLIES | SHOT_HARMLESS)); }
NATIVE(0xB699A8, salvo_unused, RTS, 0) { shoot(0x017E); line_from_list(new_shot(SHOT_CLOUD_FREEZE | SHOT_FLIES | SHOT_HARMLESS)); }

/* 5 hits left: they jump over the ground */
NATIVE(0xB696B5, salvo_5, RTS, 0)
{
    shoot_spikes();
    u16 shot = new_shot(SHOT_FLIES | SHOT_HARMLESS | SHOT_JUMPS);
    speeds_from_list(shot);
    turns_from_list(shot);
    ShotWait = ba(ShotList + SALVO_10);
    OBJ_46(shot) = ba(ShotList + SALVO_C);      /* the speeds with which it leaves the ground */
    OBJ_48(shot) = ba(ShotList + SALVO_E);
    ShotList += 18;
    cpu.db = 0xB6;
}

/* 4 and 1 hits left: they circle */
static void circle_from_list(u16 shot)
{
    OBJ_4C(shot) = side(ba(ShotList + SALVO_A));
    speeds_from_list(shot);
    OBJ_4A(shot) = ba(ShotList + SALVO_8);
    OBJ_48(shot) = ba(ShotList + SALVO_C);
    OBJ_46(shot) = 0x8000;
    OBJ_Y(shot) += ba(ShotList + SALVO_10);
    OBJ_28(shot) = OBJ_Y(shot);
    OBJ_22(shot) = OBJ_X(shot);
    ShotWait = ba(ShotList + SALVO_E);
    OBJ_MOVEMENT(shot) = MOVE_IN_CIRCLE;
    ShotList += 18;
    cpu.db = 0xB6;
}
NATIVE(0xB69747, salvo_4, RTS, 0) { shoot_spikes(); circle_from_list(new_shot(SHOT_HURTS | SHOT_FLIES | SHOT_HARMLESS)); }
NATIVE(0xB69877, salvo_1, RTS, 0) { shoot(0x017E); circle_from_list(new_shot(SHOT_CLOUD_SLOW | SHOT_FLIES | SHOT_HARMLESS)); }

/* 2 hits left */
NATIVE(0xB69917, salvo_2, RTS, 0)
{
    shoot(0x0186);
    u16 shot = new_shot(SHOT_FLIES_ON | SHOT_FLIES | SHOT_HARMLESS);
    speeds_from_list(shot);
    turns_from_list(shot);
    ShotWait = ba(ShotList + SALVO_C);
    OBJ_Y(shot) += ba(ShotList + SALVO_E);
    OBJ_46(shot) = OBJ_48(shot) = ba(ShotList + SALVO_10);
    OBJ_4A(shot) = 0;
    ShotList += 18;
    start_new_animation(0x0282);
    cpu.db = 0xB6;
}
