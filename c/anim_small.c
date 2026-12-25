/* Small things of the last scenes and fights, types $050, $054, $098-$0A0, $184, $18C, $2AC: $BAB078-$BAB1B8, $BAC0D2-$BAC3A9. docs/anim.md */
#include "anim.h"
#include "anim_boss.h"

#define FloatingLight W16(0x0674)            /* object: type $184 says that it is it */
static void divide(u16 number, u16 by) { cpu.a = number; cpu.y = by; call(0xB4BD7C); }     /* the console's division; the rest is in $4216 */
static u16  rest_of_division(void) { u16 rest = regr8(0x4216); return rest | regr8(0x4217) << 8; }
static bool animates_and_moves(u16 self)
{
    turn_xspeed(OBJ_42(self));
    turn_yspeed(OBJ_44(self));
    move_by_speed();
    return true;
}
static void shake_picture(u32 routine, u16 strength) { cpu.a = strength; cpu.n = strength >> 15; cpu.z = !strength; call(routine); }

/* ---- type $098: the end of a fight: the picture shakes, more and more, and stones or the like fly up; then the Kong leaves ---- */
static void quake(void)
{
    u16 self = this_object();
    if (!--OBJ_44(self)) { call(0xBB8158); call(0xB8A691); }
    OBJ_46(self)++;
    if (!--OBJ_42(self)) {
        OBJ_46(self) += 2;
        OBJ_42(self) = 3;
        shake_picture(0xB5F0CD, OBJ_46(self));
    }
    OBJ_48(self)++;
    if (--OBJ_4A(self)) return;
    OBJ_4C(self)++;
    OBJ_48(self) += 2;
    OBJ_4A(self) = 4;
    shake_picture(0xB5F0ED, OBJ_48(self));
    OBJ_4E(self) += OBJ_4C(self);
    if (OBJ_4E(self) < 300) return;
    OBJ_4E(self) -= 300;
    bool made_it = spawn_shared(0x013E);
    divide(random_number(!made_it), 32);
    u16 made = other_object(NewObject), place = rest_of_division();
    OBJ_X(made) = 0x01F0 + place;
    OBJ_Y(made) = 0x0160;
    OBJ_YSPEED(made) = 0xFD80;
    u16 aside = place - 16;
    OBJ_XSPEED(made) = negative(aside) ? aside << 3 | 7 : aside << 3;
    play_sound(0x0768);
}
NATIVE(0xBAB08E, last_quake, OBJ, 0) { quake(); cpu.db = 0xBA; }

/* type $050: flies, until it is out of the picture */
static void flies(void) { move_by_speed(); animate(); remove_if_away(); }
NATIVE(0xBAB12C, last_flying_thing, OBJ, 0) { flies(); }

/* ---- types $09C and $0A0: bubbles around the thing of type $184 ---- */
/* $09C makes one every 8 frames, at a random place of 30 x 30 pixels */
static void makes_bubbles(void)
{
    u16 self = this_object();
    if (--OBJ_42(self)) return;
    OBJ_42(self) = 8;
    bool made_it = spawn_shared(0x0190);
    divide(random_number(!made_it), 30);
    u16 thing = other_object(FloatingLight), made = other_object(NewObject);
    OBJ_42(made) = OBJ_X(thing);
    OBJ_X(made) = OBJ_X(thing) + 15 - rest_of_division();
    divide(random_number((u16)(OBJ_42(made) + 15) >= rest_of_division()), 30);
    OBJ_44(made) = OBJ_Y(thing);
    OBJ_Y(made) = OBJ_Y(thing) + 8 - rest_of_division();
}
NATIVE(0xBAB13B, bubble_maker, OBJ, 0) { makes_bubbles(); }
/* $0A0: goes with it */
static void bubble(void)
{
    u16 self = this_object(), thing = other_object(FloatingLight);
    OBJ_X(self) += OBJ_X(thing) - OBJ_42(self);
    OBJ_Y(self) += OBJ_Y(thing) - OBJ_44(self);
    OBJ_42(self) = OBJ_X(thing);
    OBJ_44(self) = OBJ_Y(thing);
    animate();
}
NATIVE(0xBAB18D, bubble, OBJ, 0) { bubble(); }

/* ---- type $054: drips: hangs, falls, and begins again ---- */
static void drip(void)
{
    enum { HANGS = 0, LETS_GO = 1, FALLS = 2 };
    u16 self = this_object();
    if (WayFlags & 0x4000) { remove_object(); return; }
    ASSUME(OBJ_STATE(self) <= FALLS);
    cpu.db = 0xBA;
    switch (OBJ_STATE(self)) {
    case HANGS: animate(); break;
    case LETS_GO:
        spawn_shared(0x0162);
        OBJ_STATE(self)++;
        OBJ_42(other_object(NewObject)) = OBJ_42(self);
        begin_new_animation(OBJ_42(self));
        break;
    case FALLS:
        OBJ_YSPEED(self) += 0x20;
        move_by_speed();
        if (OBJ_Y(self) < 0x01C0) break;
        OBJ_STATE(self) = HANGS;
        animate();
    }
}
NATIVE(0xBAC0D2, last_drip, OBJ, 0) { drip(); }

/* ---- type $2AC: bounces on the ground at y = $1C5; when OBJ_46 frames are over the next bounce is the last ---- */
static void bounces(void)
{
    enum { GROUND = 0x01C5 };
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 2);
    cpu.db = 0xBA;
    animates_and_moves(self);
    if (OBJ_STATE(self)) { animate(); remove_if_away(); return; }
    if (OBJ_Y(self) >= GROUND) {
        OBJ_Y(self) = GROUND;
        if (OBJ_46(self)) {
            divide(random_number(true), 0xFF);
            Scratch650 = rest_of_division();
            OBJ_YSPEED(self) = 0xFE80 - Scratch650;
        } else {
            OBJ_STATE(self)++;
            OBJ_YSPEED(self) = 0xFB00;
            OBJ_YTARGET(self) = 0x0700;
            OBJ_44(self) = 3;
        }
        play_sound(0x055B);
        play_sound(0x065C);
        if (!OBJ_46(self)) { animate(); return; }
        OBJ_42(self)++;
    }
    if (OBJ_46(self)) OBJ_46(self)--;
    animate();
}
NATIVE(0xBAC133, last_bouncer, OBJ, 0) { bounces(); }
NATIVE(0xBAC1C2, last_bouncer_moves, RTS, X) { animates_and_moves(this_object()); cpu.x = CurObject; }

/* ---- type $18C: goes through a list of animations, and carries the Kongs up or down ---- */
/* The lists are at $BAC259: words; $63: the list goes on at the address behind it. OBJ_42 = 0: the next one, its script says when ($BAC256) */
static void lists_animations(void)
{
    enum { GOES_ON = 0x63 };
    u16 self = this_object();
    if (!OBJ_42(self)) {
        OBJ_42(self)++;
        ASSUME(OBJ_44(self) >= 0xC259 && OBJ_44(self) < 0xC303);
        u16 number = rom16(0xBA0000 | OBJ_44(self));
        if (number == GOES_ON) {
            OBJ_44(self) = rom16(0xBA0000 | (u16)(OBJ_44(self) + 2));
            number = rom16(0xBA0000 | OBJ_44(self));
        }
        OBJ_44(self) += 2;
        begin_animation(number);
    }
    if (TalkFlags & 0x0800 && BossLives == 3) {
        u16 by = TalkFlags & 0x0008 ? 3 : -3;
        OBJ_Y(active_kong()) += by;
        OBJ_Y(other_kong()) = OBJ_Y(ActiveKong);
        OBJ_Y(self) += by;
    }
    animate();
}
NATIVE(0xBAC1D9, last_lift, OBJ, 0) { lists_animations(); }
NATIVE(0xBAC256, last_lift_next, RTL, 0) { ASSUME(cpu.x == CurObject); OBJ_42(this_object()) = 0; }

/* ---- type $184: floats to and fro and up and down. In the stage $1B it can be touched: then a layer shows for ten seconds ---- */
static void floats(void)
{
    enum { SEEN_NOT = 0, SEEN = 1, OVER = 2, STAGE_WITH_LAYER = 0x1B };
    u16 self = this_object();
    FloatingLight = self;
    if (!--OBJ_46(self)) { OBJ_46(self) = OBJ_4A(self); OBJ_XTARGET(self) = negate(OBJ_XTARGET(self)); }
    if (!--OBJ_48(self)) { OBJ_48(self) = OBJ_4C(self); OBJ_YTARGET(self) = negate(OBJ_YTARGET(self)); }
    u16 how = OBJ_44(self);
    turn_xspeed(how);
    turn_yspeed(how);
    move_by_speed();
    animate();
    if (LevelNumber != STAGE_WITH_LAYER) return;
    ASSUME(OBJ_STATE(self) <= OVER);
    switch (OBJ_STATE(self)) {
    case SEEN_NOT:
        load_hit_box();
        if (!touches_kong(8)) { leave_if_away(); break; }
        reg8(0x212C, 0x17);
        OBJ_STATE(self)++;
        OBJ_4E(self) = 600;
        play_sound(0x062E);
        break;
    case SEEN:
        if (!negative(--OBJ_4E(self))) break;
        reg8(0x212C, 0x13);
        OBJ_STATE(self)++;
    }
}
NATIVE(0xBAC303, float_light, OBJ, 0) { ASSUME(cpu.db == 0xBA); floats(); }

/* ---- $BAB078: the eight types, A = number * 2 ---- */
NATIVE(0xBAB078, last_things, OBJ, 0)
{
    static void (*const run[])(void) = {drip, bounces, quake, floats, lists_animations, makes_bubbles, bubble, flies};
    ASSUME(cpu.a < 16 && !(cpu.a & 1));
    cpu.db = 0xBA;
    run[cpu.a >> 1]();
}
