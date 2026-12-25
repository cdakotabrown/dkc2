/* What happens when an object and a Kong touch: $BEBD8E-$BEC5BB. docs/enemy.md "Contacts"
 *
 * An enemy calls kong_contact(how). Who wins depends on what the Kong is doing and on `how`, the word CONST_CONTACT of the enemy's kind:
 *
 *   what the Kong does (bits 13-15 of its OBJ_ANIM_FLAGS)     bits of `how`
 *   0  nothing that hurts                                     0-2
 *   1  falls or jumps on something                            3-4
 *   2  rolls, spins                                           5-7
 *   3                                                         8-9
 *   4                                                         10-11
 *   5  an animal strikes to the front                         12-13
 *   6  an animal jumps on something                           14-15
 *   7  always wins
 *
 * If the bits do not say that the Kong wins or is thrown back, the Kong is hurt. The callers get HIT_BEATEN, HIT_HURT_KONG, HIT_BOUNCED or HIT_THROWN. */
#include "enemy.h"

enum { NEXT = -2 };                             /* no result with this one: has another Kong or animal touched, too? */
enum { TOUCHES = 0x10 };                        /* bit of OBJ_COLLIDES that every Kong has who can touch things */
enum { BY_BODY = 5 /* its first box, in ContactHits */, BY_SECOND = 6 /* its second box: weapon */, ANY = 7 };
/* what the Kong does next: KongAction (docs/player.md) */
enum { ACTION_HURT_BY_BOSS = 0x0E, ACTION_THROWN = 0x13, ACTION_JUMPED_ON = 0x1B, ACTION_ROLLED = 0x1C, ACTION_WEAPON = 0x1D, ACTION_BOUNCED = 0x1E,
       ACTION_OTHER_HURT = 0x20, ACTION_HURT = 0x23, ACTION_HURT_IN_BONUS = 0x28 };
/* bits of the Kong's OBJ_ANIM_FLAGS: the strength of what it does */
enum { STRONG_800 = 0x0800, STRONG_1000 = 0x1000, STRONG = 0x1800 };
enum { IN_AIR_NOT = 0x0101 };                   /* OBJ_CONTACT: on the ground, now or in the frame before */
enum { SPAWN_IMPACT = 0x34 };

/* ---- small things ---------------------------------------------------------------------------------------- */

/* $BEBE06: the flash where two things meet */
void flash(void) { effect_place_far(); spawn(SPAWN_IMPACT); }
NATIVE(0xBEBE06, flash, RTS, X) { flash(); cpu.x = CurObject; }

/* $BEC5A4: the same, for the object being run and the one who touched it; without boxes there is none */
void contact_effect(void)
{
    if (!own_whole_box()) return;
    found_whole_box();
    flash();
}
NATIVE(0xBEC5A4, contact_effect, RTS, X) { contact_effect(); cpu.x = CurObject; }

/* who has struck: OBJ_SENDER of the one struck. Bit 14: the striker looks left; bit 15: it flies to the left */
static void sign_as_sender(u16 struck)
{
    u16 self = CurObject;
    OBJ_SENDER(struck) = ((OBJ_ATTR(self) & 0x4000) | (OBJ_XSPEED(self) & 0x8000)) + self - 0x0D84;
}

/* ---- weapons and things ------------------------------------------------------------------------------------- */

/* $BEBD92: something flying meets the first object that has one of these bits in OBJ_COLLIDES, and tells it `message` */
bool strike_first(u16 abilities, u16 message)
{
    this_object();
    Scratch5E = message;
    /* touches_object() looks up the picture of each of them; 3456 pictures, 4 a picture, as in picture_record() (loader_box.c) */
    for (u16 o = OBJECTS_FIRST + 2 * OBJECT_SIZE; o < OBJECTS_END; o += OBJECT_SIZE)
        ASSUME(o == CurObject || !OBJ_TYPE(o) || !(OBJ_COLLIDES(o) & abilities) || OBJ_FRAME(o) < 0x3600);
    cpu.a = abilities; cpu.y = message;
    if (!call_carry(0xBCFE0A)) return false;    /* touches_object() of area loader */
    contact_effect();
    u16 struck = other_object(OtherObject);
    OBJ_MESSAGE(struck) |= Scratch5E;
    sign_as_sender(struck);
    return true;
}
NATIVE(0xBEBD92, strike_first, RTS, A | X | Y | C)
{
    bool struck = strike_first(cpu.a, cpu.y);
    if (struck) { cpu.y = OtherObject; cpu.a = OBJ_SENDER(cpu.y); }
    cpu.x = CurObject;
    cpu.c = struck;
}
NATIVE(0xBEBD8E, strike_first_far, RTL, A | X | Y | C) { native_strike_first(); }

/* $BEBDC1: does the object being run touch this one? By their pictures' boxes. OwnLeft... = the box of the other one, FoundLeft... = its own */
bool touches_this_object(u16 other)
{
    u16 self = CurObject;
    CurObject = OtherObject = other;
    load_hit_box();
    own_first_box();
    CurObject = self;
    load_hit_box();
    if ((cpu.a = OwnRight) < ObjectBox(0)) return false;    /* the callers get in A what was compared last */
    if ((cpu.a = ObjectBox(2)) < OwnLeft) return false;
    FoundRight = cpu.a;
    if ((cpu.a = ObjectBox(3)) < OwnTop) return false;
    FoundBottom = cpu.a;
    if ((cpu.a = OwnBottom) < ObjectBox(1)) return false;
    FoundLeft = ObjectBox(0);
    cpu.a = FoundTop = ObjectBox(1);
    return true;
}
NATIVE(0xBEBDC1, touches_this_object, RTL, A | X | Y | C | Z)
{
    ASSUME(is_object(CurObject) && is_object(cpu.y));
    cpu.c = touches_this_object(cpu.y);
    cpu.x = CurObject;
    cpu.y = OtherObject;
    cpu.z = 0;
}

/* $BEBE18: has something struck this object since the last frame? HIT_BEATEN if by one of the kinds in `mask`, else HIT_HURT_KONG: it does not mind */
static int struck_by(u16 mask)
{
    u16 self = this_object();
    Scratch60 = mask;
    u16 message = Scratch5E = OBJ_MESSAGE(self);
    if (!message) return MISSED;
    OBJ_MESSAGE(self) = 0;
    OtherObject = (OBJ_SENDER(self) & 0x3FFF) + 0x0D84;
    if (!(message & mask)) return HIT_HURT_KONG;
    forget_place();
    return HIT_BEATEN;
}
NATIVE(0xBEBE18, struck_by, RTS, A | X | Y | C | Z)
{
    int result = struck_by(cpu.a);
    cpu.x = CurObject;
    cpu.c = result != MISSED;
    cpu.a = cpu.c ? result : 0;
    if (cpu.c) cpu.y = 0;
    cpu.z = cpu.a == 0;
}
NATIVE(0xBEBE14, struck_by_far, RTL, A | X | Y | C | Z) { native_struck_by(); }

/* ---- the Kong ------------------------------------------------------------------------------------------------- */

/* $BEBE4D: does the state of the Kong who touched have one of these flags ($B896B7, docs/player.md)? For anybody else there is no answer: $BEBE59 jumps past the `pla`, and the rtl goes astray */
bool kong_can(u16 ability)
{
    u16 kong = OtherObject;
    ASSUME(is_object(kong) && (kong == ActiveKong || kong == OtherKong));
    ASSUME(OBJ_STATE(kong) < 0x100);            /* the Kongs have no steps in the high byte, and the table is as long as the list of states */
    return rom16(0xB896B7 + OBJ_STATE(kong) * 4) & ability;
}
NATIVE(0xBEBE4D, kong_can, RTL, X | C) { cpu.c = kong_can(cpu.a); }

/* $BEBE6D: does a Kong touch it, whatever the Kong does? Then it does not come back. The result is the carry, and $BBBD6B (area loader) has the last word on it: an object that has
 * a place in the level's list can lose it there. The argument is only left in $5E */
bool touched_at_all(u16 argument)
{
    Scratch5E = argument;
    if (!touches_player(TOUCHES)) return false;
    forget_place();
    return cpu.c;
}
NATIVE(0xBEBE6D, touched_at_all, RTL, A | X | Y | C)
{
    Scratch5E = cpu.a;
    if (!touches_player(TOUCHES)) { cpu.x = cpu.y = CurObject; return; }
    forget_place();
    cpu.x = CurObject;
    cpu.y = OtherObject;
    cpu.a = 0;
}
/* the same with the box of the picture shown now; its upper edge gets into $5E */
bool picture_is_touched(void)
{
    load_hit_box();
    return touched_at_all(cpu.a);
}

/* ---- the results ------------------------------------------------------------------------------------------------- */

/* $BEC4D6: an animal with this bit does not fight with its body: it is told that it has met something */
static bool animal_only_told(void)
{
    u16 kong = OtherObject;
    if (!(OBJ_COLLIDES(kong) & 0x0800) || !(ContactHits & 1)) return false;
    OBJ_MESSAGE(kong) = 2;
    return true;
}
NATIVE(0xBEC4D6, animal_only_told, RTS, A | C) { ASSUME(is_object(OtherObject)); u16 a = cpu.a; cpu.c = animal_only_told(); cpu.a = cpu.c ? 2 : a; }

/* $BEC508 */
static int beaten(void)
{
    contact_effect();
    forget_place();
    u16 self = this_object();
    Tmp32 = 0xD0A0;                             /* the original makes the address $80FFFC out of $80D0A0 + $2F5C */
    W8(0x34) = 0x80;
    if (rom16(0x80FFFC) != 0x83F7) OBJ_RANGE(self) = 0;     /* a trap for changed copies: another reset vector, and beaten enemies vanish at the edge of the picture */
    return HIT_BEATEN;
}
/* $BEC500, $BEC4F2: ... and the Kong does this next */
static int beaten_quietly(void) { return animal_only_told() ? NEXT : beaten(); }
static int beaten_with(u16 action)
{
    if (animal_only_told()) return NEXT;
    ask_kong_action(action);
    return beaten();
}

/* $BEC58D: jumped on from a car: the car bounces */
static int beaten_by_car(void)
{
    u16 car = other_object(KongCar);
    OBJ_YSPEED(car) = 0xFA00;
    if (OBJ_ANIM_FLAGS(car) < 0x0E) OBJ_ANIM_FLAGS(car) = 0x0E;
    return beaten();
}

/* $BEC52D: the Kong is thrown back, half as fast as both were together, and at least 3/4 pixel per frame. The other one turns to it */
static int bounced(u16 action)
{
    u16 self = this_object(), kong = OtherObject;
    if (ask_kong_action(action)) {
        KongActionValue2 = OBJ_X(kong) - OBJ_X(self);
        KongActionValue = absolute(OBJ_XSPEED(kong));
        u16 speed = absolute(OBJ_XSPEED(self)) + KongActionValue;
        if (speed < 0x0180) speed = 0x0180;
        speed >>= 1;
        if (negative(KongActionValue2)) speed = negate(speed);
        KongActionValue = speed;
        set_bits(self + 0x12, ATTR_FLIP_X, speed >> 1);
    }
    contact_effect();
    play_sound(0x0502);
    return HIT_BOUNCED;
}

/* $BEC4BA: carry = refused */
bool ask_hurt(u16 action)
{
    if (StageKind != 1) return ask_kong_action(action);
    bool accepted = ask_kong_action(ACTION_HURT_IN_BONUS);
    FreezeFlags = 3;
    return accepted;
}
NATIVE(0xBEC4BA, ask_hurt, RTS, C) { cpu.c = !ask_hurt(cpu.y); }

/* $BEC442, $BEC420: thrown */
static int thrown(void) { ask_kong_action(ACTION_THROWN); return HIT_THROWN; }
static int thrown_by_boss(void)
{
    if (!ask_kong_action(ACTION_HURT_BY_BOSS)) return NEXT;
    play_sound(0x0560);
    KongActionValue = 0;
    KongActionValue2 = CurObject;
    return HIT_THROWN;
}

static int next(void);
/* $BEC452: the Kong is hurt, if it can be */
static int hurt(void)
{
    u16 self = this_object(), kong = OtherObject;
    if (OBJ_COLLIDES(kong) & 0x80) return NEXT;                             /* cannot be hurt now */
    if (OBJ_TYPE(self) == 0x1AC && ContactHow == 0x5004) return NEXT;       /* the enemy in a barrel, while it only looks out (probably) */
    if (kong == OtherKong) { if (!ask_kong_action(ACTION_OTHER_HURT)) return NEXT; }
    else if (GameFlags & 0x4000) { if (!ask_kong_action(ACTION_HURT)) return NEXT; }
    else ask_hurt(ACTION_HURT);                                             /* the last one: even if it is refused */
    contact_effect();
    sign_as_sender(kong);
    OBJ_COLLIDES(kong) &= ~2;
    return HIT_HURT_KONG;
}
int hurt_kong(void) { int result = hurt(); return result == NEXT ? next() : result; }

/* ---- the rules: one for each kind of attack ------------------------------------------------------------------------ */
static bool kong_is_strong(u16 bits) { return OBJ_ANIM_FLAGS(OtherObject) & bits; }
static bool touch_by(u16 boxes)      { return ContactHits & boxes; }
/* keeps the bits of `how` that this attack is about */
static u16 only(u16 bits)            { return Scratch5E &= bits; }

/* what remains when the bits have not decided: the Kong is hurt if they are 0 */
static int else_hurt(void) { return touch_by(BY_SECOND) && Scratch5E == 0 ? hurt() : NEXT; }

/* $BEC141: true = the Kong comes down on it from above: in the air, not rising, the object's middle not above the Kong's lower edge or not more than 12 pixels of both side by side */
static bool from_above(void)
{
    u16 kong = OtherObject;
    if ((OBJ_CONTACT(kong) & IN_AIR_NOT) || negative(OBJ_YSPEED(kong))) return false;
    if ((u16)(OwnBottom + OwnTop) >> 1 >= FoundBottom) return true;
    u16 beside = OwnLeft >= FoundRight ? FoundLeft - OwnRight : OwnLeft - FoundRight;
    return beside < 0xFFF4;
}
NATIVE(0xBEC141, from_above, RTS, X | C) { ASSUME(cpu.x == OtherObject); cpu.c = !from_above(); }

/* $BEC2B1: does the Kong look at it? */
static bool kong_looks_here(void)
{
    u16 kong = OtherObject;
    return (OBJ_X(this_object()) >= OBJ_X(kong)) != looks_left(kong);
}
NATIVE(0xBEC2B1, kong_looks_here, RTS, X | Z) { ASSUME(cpu.x == OtherObject); cpu.z = !kong_looks_here(); }

/* $BEC02A, attack 0: 0 hurts, 1 beaten, 2 beaten by a strong Kong, else it bounces, 3 it bounces, 4 nothing */
static int rule_plain(void)
{
    u16 how = only(7);
    if (touch_by(BY_BODY)) {
        if (how == 4) return NEXT;
        if (Invincible || how == 1 || (how == 2 && kong_is_strong(STRONG))) return beaten_quietly();
        if (how == 3 || how == 2) return bounced(OtherObject == ActiveKong ? ACTION_BOUNCED : ACTION_WEAPON);
    }
    return else_hurt();
}

/* attacks 1 and, from above, 2: 0 hurts, 08 beaten, 10 beaten by a strong Kong, else it bounces, 18 it bounces */
static int jumped_on(int (*win)(void))
{
    if (Invincible) return win();
    u16 how = only(0x18);
    if (touch_by(BY_BODY)) {
        if (how == 0x08 || (how == 0x10 && kong_is_strong(STRONG_1000))) return win();
        if (how) return bounced(ACTION_BOUNCED);
    }
    return else_hurt();
}
static int beaten_by_jump(void) { return KongCar ? beaten_by_car() : beaten_with(ACTION_JUMPED_ON); }
static int beaten_by_roll(void) { return beaten_with(ACTION_ROLLED); }

/* $BEC169, attack 1: only if the Kong is not too deep in it and does not rise too fast */
static int rule_jump(void)
{
    if (!negative(FoundBottom - OwnTop - 0x20) || negative(OBJ_YSPEED(OtherObject) + 0x0140)) return rule_plain();
    return jumped_on(beaten_by_jump);
}

/* $BEC085, attack 2: 0 hurts, 20 beaten, 40 beaten by a strong Kong, else it bounces, 60 it bounces, 80 only from the front, A0 only from behind, C0 nothing */
static int rule_roll(void)
{
    if (from_above()) return jumped_on(beaten_by_roll);
    if (Invincible) return beaten_by_roll();
    u16 how = only(0xE0);
    if (touch_by(BY_BODY)) switch (how) {
    case 0xC0: return NEXT;
    case 0x80: case 0xA0: {
        bool same_way = !((OBJ_ATTR(OtherObject) ^ OBJ_ATTR(this_object())) & ATTR_FLIP_X);
        return same_way == (how == 0xA0) ? beaten_by_roll() : hurt();
    }
    case 0x20: return beaten_by_roll();
    case 0x40: if (kong_is_strong(STRONG_800)) return beaten_by_roll();
        /* fall through */
    case 0x60: return bounced(ACTION_BOUNCED);
    }
    return else_hurt();
}

/* $BEC1D6, attack 3: 100 beaten, 200 beaten by a strong Kong, else it bounces, 300 it bounces */
static int rule_3(void)
{
    u16 how = only(0x0300);
    if (touch_by(BY_BODY)) {
        if (how == 0x0100 || (how == 0x0200 && kong_is_strong(STRONG))) return beaten_quietly();
        if (how) return bounced(ACTION_BOUNCED);
    }
    return else_hurt();
}

/* $BEC267, attack 4: 400 beaten, 800 beaten by a strong Kong, else it bounces, C00 it bounces.
 * $BEC21D, the same in the third set of rules: with 800 a strong Kong bounces, another one is hurt */
static int rule_4_with(bool third_set)
{
    u16 how = only(0x0C00);
    if (touch_by(BY_BODY)) {
        if (how == 0x0400) return beaten_with(ACTION_WEAPON);
        if (how == 0x0C00) return bounced(ACTION_WEAPON);
        if (how == 0x0800) {
            if (third_set) return kong_is_strong(STRONG) ? bounced(ACTION_WEAPON) : hurt();
            return kong_is_strong(STRONG) ? beaten_with(ACTION_WEAPON) : bounced(ACTION_WEAPON);
        }
    }
    return else_hurt();
}
static int rule_4(void)     { return rule_4_with(false); }
static int rule_4_set3(void) { return rule_4_with(true); }

/* attack 6, below */
static int rule_animal_jump(void);

static int beaten_by_animal(void)
{
    if (AnimalType == 0x01A0) play_sound(0x0204);       /* the swordfish */
    return beaten_quietly();
}
/* $BEC2C0, attack 5: an animal strikes to the front. 1000 beaten, 2000 bounces off a strong one, hurts another, 3000 beaten if the animal looks at it. All but the swordfish can also come from above */
static int rule_animal_strike(void)
{
    if (AnimalType != 0x01A0 && from_above()) return rule_animal_jump();
    u16 how = only(0x3000), kong = OtherObject;
    bool strong = kong_is_strong(STRONG_800), safe = OBJ_COLLIDES(kong) & 0x80;
    if (touch_by(1)) {
        if (how == 0x1000) return beaten_by_animal();
        if (how == 0x3000 && (strong || (!safe && kong_looks_here()))) return beaten_by_animal();
    }
    if (touch_by(4)) {
        if (how == 0x2000) return strong ? bounced(ACTION_BOUNCED) : hurt();
        if (how == 0x3000 && !strong) return !safe && kong_looks_here() ? beaten_by_animal() : bounced(ACTION_BOUNCED);
    }
    return touch_by(BY_SECOND) ? hurt() : NEXT;
}

/* $BEC359, attack 6: an animal comes down on it. 4000 beaten, 8000 beaten by a strong one, else it bounces, C000 bounces off a strong one, hurts another */
static int rule_animal_jump(void)
{
    u16 self = this_object(), kong = OtherObject, how = Scratch5E & 0xC000;
    if (touch_by(1)) {
        if (how == 0x4000 || (how == 0x8000 && kong_is_strong(STRONG_1000))) return beaten_with(ACTION_JUMPED_ON);
        if (how != 0x8000) return touch_by(BY_SECOND) ? hurt() : NEXT;
    }
    if (!touch_by(4)) return touch_by(BY_SECOND) ? hurt() : NEXT;
    u16 fall = OBJ_YSPEED(kong) + 0x0140;
    if (negative(fall)) {                       /* rises: only if it does not run away from it */
        u16 way = OBJ_X(self) - OBJ_X(kong);
        W16(0x0076) = way;
        if (!negative(way ^ OBJ_XSPEED(kong))) return rule_plain();
        if (negative(OBJ_ATTR(kong) << 1 ^ OBJ_XSPEED(kong))) return NEXT;
        u16 ahead = negative(OBJ_XSPEED(kong)) ? 0xFFF4 : 0x000C;
        return negative((way + ahead) ^ way) ? rule_plain() : NEXT;
    }
    if (negative(high_byte(fall) - FoundBottom + OwnTop + 0x20) && !(kong_is_strong(STRONG_800) && kong_looks_here())) return rule_plain();     /* too deep in it */
    switch (how) {
    case 0x4000: return beaten_with(ACTION_JUMPED_ON);
    case 0x8000: return kong_is_strong(STRONG_1000) ? beaten_with(ACTION_JUMPED_ON) : bounced(ACTION_BOUNCED);
    case 0xC000: return kong_is_strong(STRONG_800) ? bounced(ACTION_BOUNCED) : hurt();
    default:     return touch_by(BY_SECOND) ? hurt() : NEXT;
    }
}

/* $BEC410, attack 7, and every attack of an invincible Kong */
static int rule_always(void) { return touch_by(BY_BODY) ? beaten_quietly() : NEXT; }

/* second set, attack 1 and 2: the Kong is thrown off as long as its feet are not lower than the object's lower edge */
static int rule_throws(void)            { return FoundBottom < OwnBottom ? thrown() : hurt(); }        /* $BEC01E */
static int rule_throws_from_above(void) { return from_above() ? rule_throws() : hurt(); }              /* $BEC014 */

/* the fourth set, $BEBF63, for all attacks: a swarm (type $0D0). It throws who comes down on it, and pushes the others aside */
static int rule_swarm(void)
{
    u16 self = this_object(), kong = OtherObject;
    if (!(OBJ_CONTACT(kong) & IN_AIR_NOT) && (u16)(OwnBottom + OwnTop) >> 1 >= FoundBottom) {
        if (!negative(OBJ_YSPEED(kong) - 0x0180)) return thrown_by_boss();
    } else if (OBJ_CONTACT(self) & IN_AIR_NOT) {
        if ((OBJ_CONTACT(kong) & 2) && (OBJ_X(kong) >= OBJ_X(self)) != negative(OBJ_XTARGET(self))) return hurt();     /* pressed against a wall */
    } else {
        u16 apart = OBJ_X(self) >= OBJ_X(kong) ? OBJ_X(self) - OBJ_X(kong) : OBJ_X(kong) - OBJ_X(self);
        if (apart < 0x18) {                     /* it is on top of the Kong and presses it down */
            u16 deep = OwnBottom - FoundTop;
            OBJ_YSPEED(kong) = swapped(deep);
            if (negative(OBJ_GROUND_BELOW(kong)) || deep < OBJ_GROUND_BELOW(kong)) return NEXT;
            EffectX = OBJ_X(kong);
            EffectY = OBJ_0C(kong);
            spawn(SPAWN_IMPACT);
            W16(0x09E7) = 0;                    /* no box, so no second flash */
            return hurt();
        }
    }
    if (OBJ_STATE(kong) == 0x56) return NEXT;
    u16 push = (OBJ_X(kong) >= OBJ_X(self) ? OwnRight - FoundLeft : OwnLeft - FoundRight) << 8;
    OBJ_XPUSH(kong) = push;
    if (negative(push)) { if (push < 0xFC00) push = 0xFC00; }
    else if (push >= 0x0400) push = 0x0400;
    OBJ_XSPEED(kong) = push;
    OBJ_XTARGET(kong) = 0;
    return NEXT;
}

/* $BEBF23 */
static int (*const rules[4][8])(void) = {
    { rule_plain, rule_jump, rule_roll, rule_3, rule_4, rule_animal_strike, rule_animal_jump, rule_always },
    { rule_plain, rule_throws, rule_throws_from_above, rule_3, rule_4, rule_animal_strike, rule_animal_jump, rule_always },
    { rule_plain, rule_jump, rule_roll, rule_3, rule_4_set3, rule_animal_strike, rule_animal_jump, rule_always },
    { rule_swarm, rule_swarm, rule_swarm, rule_swarm, rule_swarm, rule_swarm, rule_swarm, rule_swarm },
};
static int apply_rule(u16 index)
{
    ASSUME(index < 0x40);                       /* rules is one of 0, $10, $20, $30 */
    int result = rules[index >> 4][index >> 1 & 7]();
    return result == NEXT ? next() : result;
}

/* $BEBEAD: OtherObject has touched it */
static int judge(void)
{
    ASSUME(is_object(OtherObject));
    Scratch5E = ContactHow;
    if (kong_can(0x20)) return next();          /* a state in which nothing touches the Kong */
    found_whole_box();
    own_whole_box();
    if (KongCar) ContactHits |= (ContactHits & 1) << 2;     /* in the car the second box counts as the body (probably) */
    ContactHits |= swapped(ContactHits);
    u16 kong = OtherObject;
    u16 index = high_byte(OBJ_ANIM_FLAGS(kong)) >> 5 << 1;  /* the kind of attack */
    index += Scratch60;
    if (!Invincible) return apply_rule(index);
    if (index < 0x30) {                         /* the same rules for all three sets */
        index &= 0x0E;
        if (index >= 6) return apply_rule(0x0E);
    }
    ContactHits |= BY_BODY;                     /* an invincible Kong: any touch, and as strong as possible */
    u16 flags = OBJ_ANIM_FLAGS(kong);
    OBJ_ANIM_FLAGS(kong) = flags | STRONG;
    int result = apply_rule(index);
    if (result != MISSED) cpu.a = result;
    Scratch5E = cpu.a;
    /* The original gives the flags back to the object in register Y. If nothing came of it, that is the enemy itself, and the Kong stays strong until its animation says otherwise. */
    OBJ_ANIM_FLAGS(result == MISSED ? CurObject : OtherObject) = flags;
    cpu.a = Scratch5E;
    cpu.z = cpu.a == 0;
    return result;
}
/* $BEBEA3 */
static int next(void)
{
    if (call_carry(0xBCFCC5)) return judge();
    cpu.z = 0;
    return MISSED;
}

/* $BEBE8E */
int contact(u16 how, u16 rules_offset)
{
    ContactHow = how;
    Scratch60 = rules_offset;
    if (touches_player(TOUCHES)) return judge();
    cpu.z = 0;
    return MISSED;
}
static void contact_result(int result)
{
    cpu.c = result != MISSED;
    if (cpu.c) { cpu.a = result; cpu.z = result == 0; }     /* else what the last test has left */
    cpu.x = CurObject;
    cpu.y = cpu.c ? OtherObject : CurObject;
}
NATIVE(0xBEBE8E, contact, RTL, A | X | Y | C | Z)       { this_object(); contact_result(contact(cpu.a, cpu.y)); }
NATIVE(0xBEBE8B, contact_plain, RTL, A | X | Y | C | Z) { this_object(); contact_result(contact(cpu.a, 0)); }
/* $BEC452, called by the things that change the time of the race ($BECDAD) */
NATIVE(0xBEC452, hurt_kong, RTL, A | X | Y | C | Z)     { ASSUME(has_contact_test() && is_object(CurObject) && is_object(OtherObject)); contact_result(hurt_kong()); }
/* the rules themselves, as the table enters them */
#define CONTACT_IS_ON ASSUME(has_contact_test() && is_object(CurObject) && is_object(OtherObject) && (!KongCar || is_object(KongCar)))
static void rule_result(int result) { contact_result(result == NEXT ? next() : result); }
NATIVE(0xBEC02A, rule_plain, RTL, A | X | Y | C | Z)             { CONTACT_IS_ON; rule_result(rule_plain()); }
NATIVE(0xBEC169, rule_jump, RTL, A | X | Y | C | Z)              { CONTACT_IS_ON; rule_result(rule_jump()); }
NATIVE(0xBEC085, rule_roll, RTL, A | X | Y | C | Z)              { CONTACT_IS_ON; rule_result(rule_roll()); }
NATIVE(0xBEC1D6, rule_3, RTL, A | X | Y | C | Z)                 { CONTACT_IS_ON; rule_result(rule_3()); }
NATIVE(0xBEC267, rule_4, RTL, A | X | Y | C | Z)                 { CONTACT_IS_ON; rule_result(rule_4()); }
NATIVE(0xBEC21D, rule_4_set3, RTL, A | X | Y | C | Z)            { CONTACT_IS_ON; rule_result(rule_4_set3()); }
NATIVE(0xBEC2C0, rule_animal_strike, RTL, A | X | Y | C | Z)     { CONTACT_IS_ON; rule_result(rule_animal_strike()); }
NATIVE(0xBEC359, rule_animal_jump, RTL, A | X | Y | C | Z)       { CONTACT_IS_ON; rule_result(rule_animal_jump()); }
NATIVE(0xBEC410, rule_always, RTL, A | X | Y | C | Z)            { CONTACT_IS_ON; rule_result(rule_always()); }
NATIVE(0xBEC01E, rule_throws, RTL, A | X | Y | C | Z)            { CONTACT_IS_ON; rule_result(rule_throws()); }
NATIVE(0xBEC014, rule_throws_from_above, RTL, A | X | Y | C | Z) { CONTACT_IS_ON; rule_result(rule_throws_from_above()); }
NATIVE(0xBEBF63, rule_swarm, RTL, A | X | Y | C | Z)             { CONTACT_IS_ON; rule_result(rule_swarm()); }
