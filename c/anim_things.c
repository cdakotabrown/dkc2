/* What the scripts of all other animations call, $B9E40A-$B9F084. X = the object being run. docs/anim.md has the list by animation.
 * The routines are small and belong to one kind of thing each; which one, is said by the numbers of the animations beside them. */
#include "anim.h"

static bool touches_ground(u16 self) { return OBJ_CONTACT(self) & (TOUCH_GROUND | TOUCH_OBJECT); }
static bool turn_with(u16 self, u16 animation) { if (!goes_backwards(self)) return false; begin_animation(animation); return true; }
static u16  one_and_a_half(u16 v) { return half(v) + v; }

/* ---- turning: another animation when the thing wants to go to the other side than it looks: $B9E564 ---- */
NATIVE(0xB9E5BF, anim_turn_165, RTS, 0) { turn_with(script_object(), 0x0165); }
NATIVE(0xB9E692, anim_turn_161, RTS, 0) { turn_with(script_object(), 0x0161); }
NATIVE(0xB9E698, anim_turn_173, RTS, 0) { turn_with(script_object(), 0x0173); }
NATIVE(0xB9E6C0, anim_turn_1A0, RTS, 0) { turn_with(script_object(), 0x01A0); }
NATIVE(0xB9E6D2, anim_turn_1A4, RTS, 0) { turn_with(script_object(), 0x01A4); }
NATIVE(0xB9E6E7, anim_turn_178, RTS, 0) { turn_with(script_object(), 0x0178); }
NATIVE(0xB9E7DE, anim_turn_1AA, RTS, 0) { turn_with(script_object(), 0x01AA); }
NATIVE(0xB9E972, anim_turn_16A, RTS, 0) { turn_with(script_object(), 0x016A); }
NATIVE(0xB9E9CB, anim_turn_1EF, RTS, 0) { turn_with(script_object(), 0x01EF); }
/* 16F: ... and makes a noise about once a second */
NATIVE(0xB9E5AB, anim_noise_turn_170, RTS, 0)
{
    u16 self = script_object();
    if (!(FrameCounter & 63)) { cpu.a = 0x0524; call(0xB3A3FC); }
    turn_with(self, 0x0170);
}
NATIVE(0xB9EABE, anim_turn_2D1, RTS, 0)
{
    u16 self = script_object();
    if (OBJ_GROUND(self)) begin_animation(0x02D2);
    else turn_with(self, 0x02D1);
}

/* $B9E898 and its two callers: with the movement programs 0A and 0B, which go to and fro between two places, it turns before the end of the way: when the place, looked ahead by
 * `ahead`/256 of the speed (probably), is on the other side of the middle. Multiplies with the console's hardware. */
static void turn_early(u16 self, u16 animation, u8 ahead)
{
    reg16(0x4202, ahead);
    u16 program = OBJ_MOVEMENT(self) & 0xFF, target = OBJ_XTARGET(self);
    if (program < 0x0A || program >= 0x0C) { turn_with(self, animation); return; }
    u16 speed = absolute(target) << 2;
    reg16(0x4203, (u16)(speed << 8 | speed >> 8));
    Scratch5E = OBJ_46(self) + 0x4000;
    u16 product = regr8(0x4216);
    product |= regr8(0x4217) << 8;
    u16 swapped = product << 8 | product >> 8, way = swapped >> 2;
    way = negative(target) ? Scratch5E - way : Scratch5E + way + (swapped >> 1 & 1);
    if (((way ^ target) >> 1 ^ OBJ_ATTR(self)) & ATTR_FLIP_X) begin_animation(animation);
}
NATIVE(0xB9E87E, anim_turn_early_198, RTS, 0) { turn_early(script_object(), 0x0198, 7); }
NATIVE(0xB9E8E3, anim_turn_early_19C, RTS, 0) { turn_early(script_object(), 0x019C, 8); }

/* the ones whose wish is the sign of OBJ_22 */
static bool looks_wrong_way(u16 self) { return (OBJ_22(self) ^ OBJ_ATTR(self)) & ATTR_FLIP_X; }
NATIVE(0xB9E887, anim_turn_2DC, RTS, 0) { if (looks_wrong_way(script_object())) begin_animation(0x02DC); }
NATIVE(0xB9ED0A, anim_turn_2DE, RTS, 0)
{
    u16 self = script_object();
    if (looks_wrong_way(self)) begin_animation(0x02DE);
    else OBJ_ANIM_SPEED(self) = OBJ_28(self);
}
NATIVE(0xB9EE2A, anim_turn_2CF, RTS, 0) { if ((OBJ_ATTR(active_kong()) ^ OBJ_ATTR(script_object())) & ATTR_FLIP_X) begin_animation(0x02CF); }      /* looks where the Kong looks */
NATIVE(0xB9EE40, anim_turned_2CE, RTS, 0) { turn_round(script_object()); begin_animation(0x02CE); }

/* answers for C_IF: carry set = go to the other place */
static bool kong_is_right(u16 self) { return OBJ_X(active_kong()) >= OBJ_X(self); }
NATIVE(0xB9E6B1, anim_faces_kong, RTS, C) { u16 self = script_object(); cpu.c = kong_is_right(self) != looks_left(self); }
NATIVE(0xB9E781, anim_faces_kong_2, RTS, C) { u16 self = script_object(); cpu.c = negative(OBJ_X(active_kong()) - OBJ_X(self)) == looks_left(self); }
NATIVE(0xB9E6ED, anim_wants_to_turn, RTS, C) { u16 self = script_object(); cpu.c = looks_left(self) != negative(OBJ_XTARGET(self)); }
NATIVE(0xB9E72F, anim_goes_forward, RTS, C) { u16 self = script_object(); cpu.c = looks_left(self) == negative(OBJ_XTARGET(self)); OBJ_XTARGET(self) = 0; }
NATIVE(0xB9E73B, anim_visible_bit0, RTS, C) { cpu.c = OBJ_VISIBLE(script_object()) & 1; }
NATIVE(0xB9E5EE, anim_4E_is_0, RTS, C) { cpu.c = OBJ_4E(script_object()) == 0; }
NATIVE(0xB9EC30, anim_4E_is_not_0, RTS, C) { cpu.c = OBJ_4E(script_object()) != 0; }
NATIVE(0xB9E6C6, anim_things_stand_still, RTS, C) { script_object(); cpu.c = (FreezeFlags & 4) != 0; }
NATIVE(0xB9EA29, anim_has_frame_routine, RTS, C) { cpu.c = OBJ_ANIM_ROUTINE(script_object()) != 0; }
NATIVE(0xB9ED6F, anim_state_is_1, RTS, C) { cpu.c = OBJ_STATE(script_object()) == 1; }
NATIVE(0xB9EB08, anim_is_pressed_switch, RTS, C) { cpu.c = script_object() == SwitchPressed; }
NATIVE(0xB9EAEA, anim_hop_goes_on, RTS, C) { u16 self = script_object(); cpu.c = !negative(OBJ_YSPEED(self)) && (OBJ_MOVEMENT(self) & 0xFF) != 4; }

/* a byte that counts rounds: carry set = still one left */
static bool count_down(u16 byte) { if (!W8(byte)) return false; W8(byte)--; return true; }
NATIVE(0xB9E9EF, anim_rounds_10, RTS, C) { cpu.c = count_down(script_object() + 0x10); }
NATIVE(0xB9E9FA, anim_rounds_11, RTS, C) { cpu.c = count_down(script_object() + 0x11); }
NATIVE(0xB9E9B0, anim_rounds_4B, RTS, C) { cpu.c = count_down(script_object() + 0x4B); }
NATIVE(0xB9E9BD, anim_no_rounds_1D, RTS, C) { cpu.c = !count_down(script_object() + 0x1D); }

/* ---- the state changes with the pictures ---- */
NATIVE(0xB9E535, anim_next_state, RTS, 0) { u16 self = script_object(); OBJ_STATE(self) = (OBJ_STATE(self) & 0xFF) + 1; }       /* from its first step */
NATIVE(0xB9E53E, anim_next_step, RTS, 0) { OBJ_STEP(script_object())++; }
NATIVE(0xB9E544, anim_next_state_2, RTS, 0) { OBJ_STATE(script_object())++; }
NATIVE(0xB9EF41, anim_next_state_3, RTS, 0) { OBJ_STATE(script_object())++; }
NATIVE(0xB9EDF9, anim_state_2, RTS, 0) { OBJ_STATE(script_object()) = 2; }
NATIVE(0xB9EE99, anim_state_2b, RTS, 0) { OBJ_STATE(script_object()) = 2; }
NATIVE(0xB9EE18, anim_state_3, RTS, 0) { OBJ_STATE(script_object()) = 3; }
NATIVE(0xB9EEE2, anim_state_3b, RTS, 0) { OBJ_STATE(script_object()) = 3; }
NATIVE(0xB9E511, anim_remove, RTS, 0) { script_object(); remove_object(); }
NATIVE(0xB9EEE8, anim_remove_2, RTS, 0) { script_object(); remove_object(); }
NATIVE(0xB9EEF3, anim_remove_3, RTS, 0) { script_object(); remove_object(); }
NATIVE(0xB9EEF8, anim_start_14B, RTS, 0) { script_object(); begin_animation(0x014B); }
NATIVE(0xB9EF1A, anim_start_1B7, RTS, 0) { script_object(); begin_animation(0x01B7); }

/* waits by turns: OBJ_44 counts down, and is filled again from OBJ_46 or OBJ_48 */
static void after_wait(u16 animation) { u16 self = script_object(); if (negative(--OBJ_44(self))) begin_animation(animation); }
static void wait_again(u16 frames, u16 animation) { OBJ_44(script_object()) = frames; begin_animation(animation); }
NATIVE(0xB9EDEC, anim_wait_then_2A8, RTS, 0) { after_wait(0x02A8); }
NATIVE(0xB9EDFF, anim_wait_in_2A6, RTS, 0) { wait_again(OBJ_46(script_object()), 0x02A6); }
NATIVE(0xB9EE0B, anim_wait_then_2A9, RTS, 0) { after_wait(0x02A9); }
NATIVE(0xB9EE1E, anim_wait_in_2A7, RTS, 0) { wait_again(OBJ_48(script_object()), 0x02A7); }

/* ---- speeds ---- */
NATIVE(0xB9E62E, anim_hop_380, RTS, 0) { OBJ_YSPEED(script_object()) = 0xFC80; }
NATIVE(0xB9E950, anim_hop_380_step, RTS, 0) { u16 self = script_object(); OBJ_YSPEED(self) = 0xFC80; OBJ_44(self + 0x0F)++; }
NATIVE(0xB9ED95, anim_hop_300, RTS, 0) { u16 self = script_object(); if (touches_ground(self)) OBJ_YSPEED(self) = 0xFD00; }
NATIVE(0xB9E679, anim_quarter_speed, RTS, 0) { u16 self = script_object(); OBJ_XSPEED(self) = half(half(OBJ_XSPEED(self))); }
NATIVE(0xB9E686, anim_speed_1_5, RTS, 0) { u16 self = script_object(); OBJ_XSPEED(self) = one_and_a_half(OBJ_XSPEED(self)); }
NATIVE(0xB9E7E4, anim_leap_forward, RTS, 0) { u16 self = script_object(); OBJ_ANIM_ROUTINE(self) = 0; OBJ_XSPEED(self) = one_and_a_half(OBJ_XTARGET(self)); }
NATIVE(0xB9E720, anim_sink_sideways, RTS, 0) { u16 self = script_object(); OBJ_XTARGET(self) = looks_left(self) ? 0x0080 : 0xFF80; OBJ_YTARGET(self) = 0; }
NATIVE(0xB9E7D9, anim_stand_still, RTS, 0) { u16 self = script_object(); OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0; }
NATIVE(0xB9EF22, anim_stop_x, RTS, 0) { OBJ_XSPEED(script_object()) = 0; }
NATIVE(0xB9EF9A, anim_one_lower, RTS, 0) { OBJ_Y(script_object())++; }
NATIVE(0xB9E7F2, anim_turn_beside, RTS, 0) { u16 self = script_object(); turn_round(self); OBJ_X(self) += looks_left(self) ? 0xFFFA : 0x0008; }     /* its middle is not that of the picture */

/* 1A6: a flying thing: the strokes of the wings move it */
NATIVE(0xB9E8EC, anim_no_falling, RTS, 0) { u16 self = script_object(); if (!negative(OBJ_YSPEED(self))) OBJ_YSPEED(self) = 0; }
NATIVE(0xB9E8F1, anim_stop_y, RTS, 0) { OBJ_YSPEED(script_object()) = 0; }
NATIVE(0xB9E8F4, anim_y_speed_3, RTS, 0) { OBJ_YSPEED(script_object()) *= 3; }
NATIVE(0xB9E8FD, anim_y_speed_4, RTS, 0) { OBJ_YSPEED(script_object()) <<= 2; }
NATIVE(0xB9E902, anim_wants_down, RTS, C) { cpu.c = !negative(OBJ_YTARGET(script_object())); }
NATIVE(0xB9E909, anim_wants_up, RTS, C)
{
    u16 self = script_object();
    cpu.c = negative(OBJ_YTARGET(self));
    if (cpu.c) OBJ_ANIM_SPEED(self) = OBJ_4E(self);
}
NATIVE(0xB9E913, anim_dive_or_drip, RTS, 0)
{
    u16 self = script_object();
    if (!negative(OBJ_YTARGET(self))) { OBJ_YSPEED(self) = OBJ_YTARGET(self) << 2; OBJ_Y_FRACTION(self) = 0; }
    else if (negative(OBJ_YSPEED(self))) OBJ_YSPEED(self) = 0xFFFF;
    else if (!(FrameCounter & 7)) spawn_shared(0x52);
}

/* 17D */
NATIVE(0xB9E937, anim_back_off, RTS, 0)
{
    u16 self = script_object();
    OBJ_XSPEED(self) = looks_left(self) ? 0x0280 : 0xFD80;
    OBJ_XTARGET(self) = half(negate(OBJ_XSPEED(self)));
    W16(self + 0x53)++;                         /* the step of the movement program */
}

/* 191: a hopper: the hop lasts as long as it needs to fall down again at OBJ_22 (gravity), and the pictures get just that time. Divides with the console's hardware. */
static void start_hop(u16 self)
{
    play_sound(0x0502);
    reg16(0x4204, negate(OBJ_YTARGET(self)) << 1);
    reg8(0x4206, OBJ_22(self));
    OBJ_XTARGET(self) = OBJ_50(self);
    reg16(0x4204, 0x3C00);
    u16 frames = regr8(0x4214);
    frames |= regr8(0x4215) << 8;
    reg16(0x4206, frames);
    OBJ_YSPEED(self) = OBJ_YTARGET(self);
    u16 speed = regr8(0x4214);
    OBJ_ANIM_SPEED(self) = speed | regr8(0x4215) << 8;
    OBJ_STEP(self)++;
}
NATIVE(0xB9E825, anim_start_hop, RTS, 0) { start_hop(script_object()); }
NATIVE(0xB9E860, anim_hop_ends, RTS, C)         /* carry: turn before the next one */
{
    u16 self = script_object();
    play_sound(0x0502);
    OBJ_ANIM_SPEED(self) = NORMAL_SPEED;
    cpu.c = OBJ_50(self) && ((OBJ_50(self) >> 1) ^ OBJ_ATTR(self)) & ATTR_FLIP_X;
}

/* 16C: a stroke forward, faster with each one while OBJ_PARAMETER counts */
static void stroke(u16 self)
{
    u16 speed = OBJ_48(self);
    speed = negative(--OBJ_PARAMETER(self)) ? speed << 1 : one_and_a_half(speed);
    OBJ_XTARGET(self) = OBJ_XSPEED(self) = forward(self, absolute(speed));
    u16 picture = OBJ_FRAME(self) - 0x0F54;
    if (picture < 0x20) {                       /* in the middle of the pictures for walking: so many further in the script, 3 bytes for each */
        Tmp32 = picture >> 1;
        u32 bytes = Tmp32 + (Tmp32 >> 1) + (Tmp32 & 1);
        OBJ_ANIM_SCRIPT(self) += bytes;
    }
}
NATIVE(0xB9E978, anim_stroke, RTS, 0) { stroke(script_object()); }

/* 14C-14F: flies off: to the front, first at twice the speed */
static void fly_off(u16 speed) { u16 self = script_object(); OBJ_LAYER(self) = 0xD0; OBJ_XTARGET(self) = forward(self, speed); OBJ_XSPEED(self) = OBJ_XTARGET(self) << 1; }
NATIVE(0xB9ED78, anim_fly_off, RTS, 0) { fly_off(OBJ_44(script_object())); }
NATIVE(0xB9EDB9, anim_fly_off_2, RTS, 0) { fly_off(OBJ_44(script_object())); }
NATIVE(0xB9EDA2, anim_fly_off_slowly, RTS, 0) { fly_off(OBJ_44(script_object()) >> 2); }
NATIVE(0xB9EDCE, anim_to_front, RTS, 0) { OBJ_LAYER(script_object()) = 0xF0; }
NATIVE(0xB9ED8D, anim_animal_147, RTS, 0) { script_object(); begin_animal_animation(0x0147); }

/* ---- the pictures go faster and slower ---- */
NATIVE(0xB9E80C, anim_slow_down, RTS, 0) { u16 self = script_object(); if (OBJ_ANIM_SPEED(self) != NORMAL_SPEED) OBJ_ANIM_SPEED(self)--; }
/* 18B: spins faster and faster, then slower, and then the script goes on */
NATIVE(0xB9EA07, anim_spin_up, RTS, 0)
{
    u16 self = script_object();
    if (OBJ_ANIM_SPEED(self) >= 0x0280) OBJ_ANIM_ROUTINE(self) = 0xEA1A;
    else OBJ_ANIM_SPEED(self) += 4;
}
NATIVE(0xB9EA1A, anim_spin_down, RTS, 0)
{
    u16 self = script_object();
    if (OBJ_ANIM_SPEED(self) < 0x0140) OBJ_ANIM_ROUTINE(self) = 0;
    else OBJ_ANIM_SPEED(self) -= 4;
}
/* 18E */
NATIVE(0xB9EA9E, anim_run_up, RTS, 0) { u16 self = script_object(); if (++OBJ_ANIM_SPEED(self) >= 0xC0) { OBJ_STATE(self)++; OBJ_ANIM_ROUTINE(self) = 0xEAAF; } }
NATIVE(0xB9EAAF, anim_run_down, RTS, 0) { u16 self = script_object(); if (--OBJ_ANIM_SPEED(self) < 0x55) OBJ_STATE(self) = 4; }

/* 1C6: rolls to and fro. The script has the pictures forwards and, from $6600 on, backwards: with the direction it changes to the same picture in the other half */
static void roll_with_speed(u16 self)
{
    enum { FORWARDS = 0x65F4, BACKWARDS = 0x6600, BACKWARDS_END = 0x6609, FIRST_PICTURE = 0x2CAC };
    u16 speed = absolute(OBJ_XSPEED(self) + OBJ_XTARGET(self)) >> 1;
    OBJ_ANIM_SPEED(self) = speed < 0x18 ? 0x18 : speed;
    if ((OBJ_ANIM_SCRIPT(self) >= BACKWARDS) == negative(OBJ_XTARGET(self))) return;
    u16 picture = OBJ_FRAME(self) - FIRST_PICTURE;
    Scratch5E = picture >> 1;
    u16 bytes = Scratch5E + (Scratch5E >> 1);   /* 3 for each picture */
    OBJ_ANIM_SCRIPT(self) = negative(OBJ_XTARGET(self)) ? BACKWARDS_END - bytes : FORWARDS + bytes;
}
NATIVE(0xB9ED20, anim_roll_with_speed, RTS, 0) { roll_with_speed(script_object()); }

/* ---- the script jumps when something has happened ---- */
static void jump(u16 self, u16 script) { OBJ_ANIM_ROUTINE(self) = 0; go_to_script(self, script); }
static void jump_now(u16 self, u16 script) { leave_script(self); go_to_script(self, script); }
NATIVE(0xB9E6D8, anim_jump_at_160, RTS, 0) { u16 self = script_object(); if (OBJ_X(self) >= 0x0160) jump(self, 0x56E6); }
NATIVE(0xB9E816, anim_jump_at_step_0, RTS, 0) { u16 self = script_object(); if (!(OBJ_MOVEMENT(self) & 0xFF00)) jump(self, 0x596D); }
NATIVE(0xB9E9E1, anim_jump_when_hook_is_back, RTS, 0) { u16 self = script_object(); if (!OBJ_50(self)) jump_now(self, 0x5EF2); }
NATIVE(0xB9EAFC, anim_jump_with_44, RTS, 0) { u16 self = script_object(); if (OBJ_44(self)) jump(self, 0x6320); }
NATIVE(0xB9EAD0, anim_jump_when_odd, RTS, 0) { u16 self = script_object(); if (OBJ_4E(self) & 1) jump(self, 0x6266); }
NATIVE(0xB9EADD, anim_jump_when_even, RTS, 0) { u16 self = script_object(); if (!(OBJ_4E(self) & 1)) jump(self, 0x62EC); }
/* 179: a fish that stands still and swims */
static void wait_for_swimming(u16 self, u16 script) { go_to_script(self, script); OBJ_ANIM_ROUTINE(self) = 0xE705; OBJ_ANIM_TIME(self) = 0; }
NATIVE(0xB9E6FB, anim_wait_for_swimming, RTS, 0) { wait_for_swimming(script_object(), cpu.a); }
NATIVE(0xB9E6F4, anim_fish_stops, RTS, 0) { u16 self = script_object(); if (!OBJ_XTARGET(self)) wait_for_swimming(self, 0x5798); }
NATIVE(0xB9E705, anim_fish_swims_again, RTS, 0) { u16 self = script_object(); if (OBJ_XTARGET(self)) jump_now(self, 0x57AA); }
/* 2C7-2CA: OBJ_4E bits 0 and 1 set = it closes: from the picture where it is */
NATIVE(0xB9EBA4, anim_close, RTS, 0)
{
    u16 self = script_object();
    if ((OBJ_4E(self) & 3) != 3) return;
    play_sound(0x066E);
    OBJ_XPUSH(self) = OBJ_ANIM_SCRIPT(self);
    if (OBJ_FRAME(self) < 0x22D0) return;
    u16 picture = OBJ_FRAME(self) - 0x22D0;
    jump_now(self, rom16(0xB9EBD7 + (picture < 0x0C ? picture >> 1 : 6)));
}

/* one who talks in a scene: in each frame while the mouth has nothing to say. `mouth`: its picture 0; `script`: where the script stands while the mouth moves by OBJ_48 */
static void show_mouth(u16 self, u16 script, u16 mouth) { jump_now(self, script); OBJ_FRAME(self) = cpu.a = (u16)((MOUTH(self) & 0xFF) * 4 + mouth); }
static void listen(u16 self, u16 bits, u16 script, u16 mouth) { if (TALK(self) & bits || MOUTH(self) != 9) show_mouth(self, script, mouth); else cpu.a = 9; }
/* two of them, each with four routines: which TALK bits end the listening, too */
enum { SCRIPT_1 = 0x4D19, MOUTH_1 = 0x1454, SCRIPT_2 = 0x4C82, MOUTH_2 = 0x14EC, NOT_SPOKEN_TO = 0x8005 };
NATIVE(0xB9E410, anim_listen, RTS, A) { listen(script_object(), 0x01C0, SCRIPT_1, MOUTH_1); }
NATIVE(0xB9E415, anim_listen_or_play, RTS, A) { listen(script_object(), 0x02C0, SCRIPT_1, MOUTH_1); }
NATIVE(0xB9E41C, anim_listen_only, RTS, A) { listen(script_object(), 0, SCRIPT_1, MOUTH_1); }
NATIVE(0xB9E439, anim_talk_when_0E, RTS, A) { u16 self = script_object(); if ((cpu.a = OBJ_GROUND_BELOW(self))) show_mouth(self, SCRIPT_1, MOUTH_1); }
NATIVE(0xB9E3D9, anim_listen_2, RTS, A) { listen(script_object(), 0x01C0, SCRIPT_2, MOUTH_2); }
NATIVE(0xB9E3DE, anim_listen_or_play_2, RTS, A) { listen(script_object(), 0x02C0, SCRIPT_2, MOUTH_2); }
NATIVE(0xB9E3E5, anim_listen_only_2, RTS, A) { listen(script_object(), 0, SCRIPT_2, MOUTH_2); }
NATIVE(0xB9E402, anim_talk_when_46_2, RTS, A) { u16 self = script_object(); if ((cpu.a = OBJ_46(self)) != NOT_SPOKEN_TO) show_mouth(self, SCRIPT_2, MOUTH_2); }
NATIVE(0xB9E575, anim_nothing, RTS, 0) { script_object(); }
NATIVE(0xB9E44F, anim_turns_to_other, RTS, C)
{
    u16 self = script_object();
    cpu.c = TALK(self) & 0x0008 || !(TALK(self) & 0x0200);
    if (cpu.c) leave_script(self);
}
static void second_listens(u16 self) { if (MOUTH(self) != 9) show_mouth(self, 0x6504, 0x2B08); }
NATIVE(0xB9EC4A, anim_second_listens, RTS, 0) { second_listens(script_object()); }
NATIVE(0xB9EC36, anim_second_walks, RTS, 0)
{
    u16 self = script_object();
    if (!(TALK(self) & 0x0080)) { second_listens(self); return; }
    go_to_script(self, 0x654C);
    OBJ_ANIM_TIME(self) = 0;
    OBJ_ANIM_ROUTINE(self) = 0xEC4A;
}

/* ---- other things ---- */
/* 1BC: the blow of a boss's weapon or an explosion (probably): beats what it touches */
NATIVE(0xB9E51E, anim_strike, RTS, 0) { script_object(); if (!(FreezeFlags & 4)) { load_hit_box(); strike(0x0100, 0x0100); } }
NATIVE(0xB9E516, anim_hum, RTS, 0) { script_object(); W8(0x19AF)++; }                     /* one of the sounds that go on as long as somebody counts here (docs/objects.md) */
NATIVE(0xB9E594, anim_steps, RTS, 0) { u16 self = script_object(); play_sound(OBJ_46(self) & 1 ? 0x0561 : 0x0560); OBJ_46(self) = 0xFFFF; }
NATIVE(0xB9E5C5, anim_splash, RTS, 0)
{
    u16 self = script_object();
    ASSUME(!cpu.c);                             /* called by C_CALL only; so it is 9 and not 8 */
    OBJ_YSPEED(self) = 0xFB00;
    EffectX = OBJ_X(self);
    EffectY = OBJ_Y(self) - 9;
    spawn(0x34);
}
NATIVE(0xB9E5DF, anim_noise_on_ground, RTS, 0) { if (OBJ_CONTACT(script_object()) & TOUCH_GROUND) { cpu.a = 0x060F; call(0xB3A3FC); } }

/* 1F4-1F7: type $1E8: runs, brakes, turns */
static bool brakes(u16 self) { if ((OBJ_STATE(self) & 0xFF) < 3) return false; begin_animation(0x01F7); return true; }
NATIVE(0xB9E601, anim_brakes, RTS, C) { cpu.c = brakes(script_object()); }
NATIVE(0xB9E5F4, anim_brakes_or_turns, RTS, 0) { u16 self = script_object(); if (!brakes(self)) turn_with(self, 0x01F6); }
NATIVE(0xB9E614, anim_run_off, RTS, 0)
{
    u16 self = script_object();
    ASSUME((ConstantsBank & 0xFF) == 0xFF);
    OBJ_XTARGET(self) = forward(self, constant(CONST_SPEED));
    OBJ_4A(self) = 0x0200;
    OBJ_50(self) = 1;
}
/* $B9E634: the dust of the feet, while it is not at its speed yet. OBJ_50 = 1: the first one makes a sound */
static void running_dust(u16 self)
{
    if (OBJ_ANIM_SPEED(self) <= NORMAL_SPEED || !(OBJ_CONTACT(self) & (TOUCH_GROUND | TOUCH_GROUND_BEFORE))) return;
    if (!negative(OBJ_XTARGET(self) ^ OBJ_XSPEED(self)) && absolute(OBJ_XSPEED(self)) >= 0x0200) return;
    if (is_away()) return;
    spawn_shared(looks_left(self) ? 0x50 : 0x4E);
    if (--OBJ_50(self) == 0) play_sound(0x0711);
}
NATIVE(0xB9E634, anim_running_dust, RTS, 0) { running_dust(script_object()); }

/* 17C: jumps up at a Kong: not faster than 3 pixels a frame; into OBJ_4E a number of its kind.
 * Bugs of the original: it sets bit 1 of OBJ_VISIBLE and then tests the whole word shifted, which is never 0, so that what it wanted to ask (is the Kong in the water, can it be hurt) is
 * never asked; and the test for "too fast to the left" lets -3 to 0 through but then stores the speed itself and not the limit. */
NATIVE(0xB9E73F, anim_jump_at_kong, RTS, C)
{
    u16 self = script_object(), target = OBJ_XTARGET(self);
    ASSUME((ConstantsBank & 0xFF) == 0xFF);
    OBJ_VISIBLE(self) |= 2;
    OBJ_4E(self) = constant(0x10);
    if (!negative(target) && target > 0x0300) OBJ_XTARGET(self) = 0x0300;
    cpu.c = 0;
}

/* 1F1: throws its hook: type $25C and $260 */
NATIVE(0xB9E9D1, anim_throw_hook, RTS, 0) { u16 self = script_object(); spawn(0x0A); OBJ_50(self) = NewObject; OBJ_50(other_object(NewObject)) = self; }
NATIVE(0xB9EA2F, anim_clear_52, RTS, 0) { OBJ_MOVEMENT(script_object()) = 0; }
NATIVE(0xB9EA32, anim_then_18C, RTS, 0) { OBJ_MOVEMENT(script_object()) = 0x018C; }
NATIVE(0xB9EA38, anim_then_18D, RTS, 0) { OBJ_MOVEMENT(script_object()) = 0x018D; }
NATIVE(0xB9EA3E, anim_make_thrown_thing, RTS, 0) { u16 self = script_object(); if (spawn(0x94)) OBJ_4E(self) = NewObject; }
NATIVE(0xB9EA4E, anim_throw_it, RTS, 0) { u16 self = script_object(); OBJ_42(other_object(OBJ_4E(self))) = 1; OBJ_4E(self) = 0; }
NATIVE(0xB9EB0F, anim_make_from_4E, RTS, C)     /* carry: no room */
{
    u16 self = script_object();
    ASSUME(OBJ_4E(self) == 0xCED4);             /* the only thing with this animation ($2C6) is made with this word */
    cpu.c = !spawn_script(OBJ_4E(self));
    if (cpu.c) return;
    OBJ_FRAME(NewObject) = 0x0854;
    OBJ_48(self) = NewObject;
    cpu.c = 0;
}
NATIVE(0xB9E96E, anim_count_balloon, RTS, 0) { script_object(); BalloonCount++; }
NATIVE(0xB9EB24, anim_asks_stun, RTS, 0) { script_object(); ask_kong_action(EVENT_STOP); }
NATIVE(0xB9EF25, anim_asks_hit_by_boss, RTS, 0) { script_object(); ask_kong_action(EVENT_HIT_BY_BOSS); }

/* 2CA: a list of times in bank $FF at OBJ_4A; one of $8000 or more: the list goes on at the address behind it */
NATIVE(0xB9EB6C, anim_next_time, RTS, 0)
{
    u16 self = script_object();
    u32 bank = (u32)(ConstantsBank & 0xFF) << 16;
    ASSUME(bank == 0xFF0000);
    for (int jumps = 0;; jumps++) {
        ASSUME(jumps < 100);
        u16 at = OBJ_4A(self), time = mem16(bank + at);
        OBJ_4A(self) = at + 2;
        Constants = at;
        if (!negative(time)) { OBJ_42(self) = time; break; }
        OBJ_4A(self) = mem16(bank + at + 2);
    }
    Constants = OBJ_CONSTANTS(self);
}
/* 1B1: tells the thing that waits for it (OBJ_42) that the pictures are over */
static void tell_owner(u16 self)
{
    u16 owner = other_object(OBJ_42(self));
    OBJ_ANIM_ROUTINE(self) = 0;
    OBJ_42(self) = 0;
    if (OBJ_44(self)) OBJ_48(owner) = 0; else OBJ_46(owner) = 0;
}
NATIVE(0xB9ECF5, anim_tell_owner, RTS, 0) { tell_owner(script_object()); }
NATIVE(0xB9ECED, anim_tell_owner_when_0E, RTS, 0) { u16 self = script_object(); if (W16(other_object(OBJ_42(self)) + 0x0E)) tell_owner(self); }

/* 1BD, 1BE: the fireworks over the fair ($80D952, area scene): the rocket has burst, its colours are free */
#define FireworksNow      W16(0x092E)            /* low byte: how many there are */
#define FireworkColors   W16(0x0929)
NATIVE(0xB9EDD4, anim_picture_changes, RTS, 0) { script_object(); W16(0x0500) |= 1; }
NATIVE(0xB9EDDB, anim_firework_ends, RTS, 0) { script_object(); if (!(--FireworksNow & 0xFF)) FireworkColors = 0; remove_object(); }

/* 1B8: the seal's cold water (docs/scene.md): as long as it says, if it is not colder already */
NATIVE(0xB9EF00, anim_cool_water, RTS, 0) { u16 self = script_object(); if (OBJ_44(self) >= ColdFrames) ColdFrames = OBJ_44(self); play_sound(0x066E); }
NATIVE(0xB9EF12, anim_make_DE, RTS, 0) { script_object(); spawn_shared(0xDE); }
NATIVE(0xB9EE9F, anim_make_48, RTS, 0) { script_object(); spawn(0x48); }
NATIVE(0xB9EEEB, anim_make_1C, RTS, 0) { script_object(); spawn(0x1C); }
/* 2B1: a chest or barrel has opened: what was in it. Not while an animal is ridden */
NATIVE(0xB9EEA7, anim_make_content, RTS, 0)
{
    script_object();
    remove_object();
    if (AnimalType || OBJ_STATE(CurObject) == 4) return;
    ASSUME(OBJ_42(CurObject) >= 0x02AC && OBJ_42(CurObject) < 0x02AC + 5);
    spawn_script(rom16(0xFF0D64 + (u16)((OBJ_42(CurObject) - 0x02AC) * 2)));
}
/* 2D6 */
NATIVE(0xB9EECB, anim_world_flag_80, RTS, 0) { u16 self = script_object(); WorldFlags |= 0x80; OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0; OBJ_STATE(self) = 1; }
NATIVE(0xB9EEDB, anim_no_world_flag_80, RTS, 0) { script_object(); WorldFlags &= ~0x80; }

/* 2E1: calls: the partner, or whoever is alone, answers (probably) */
NATIVE(0xB9EE4B, anim_kong_voice, RTS, 0) { script_object(); if (!(GameFlags & 0x4000)) { cpu.x = cpu.y = 0x051B; call(0xB89182); } }
/* a second object that goes with it, type $11C, unless it is there already. One whose block comes later runs in the same frame, so it gets one frame less */
NATIVE(0xB9EE5F, anim_make_companion, RTS, 0)
{
    u16 self = script_object();
    if (OBJ_VISIBLE(self) == HIDDEN) return;
    /* OBJ_48 is not always an object: the word can be left over from something else. Then the original looks at some byte of the memory or of the cartridge, and so does this */
    if (mem16((u32)cpu.db << 16 | OBJ_48(self)) == 0x011C) return;
    if (!spawn_script(0x164E)) return;
    u16 made = NewObject;
    OBJ_42(made) = self;
    OBJ_48(self) = made;
    if (!below(self, made)) OBJ_ANIM_TIME(made) -= 0x0100;
}

/* ---- bosses and scenes: only the way into the other banks -------------------------------------------------------------------------------------- */
/* one of the scenes of area loader, for the active Kong who is not dying */
NATIVE(0xB9EF5A, anim_start_scene, RTS, 0) { script_object(); if (OBJ_STATE(active_kong()) != STATE_DYING) { cpu.x = ActiveKong; cpu.a = LevelNumber == 0x6B ? 0x0B : 4; call(0xBBC16B); } }
NATIVE(0xB9EF44, anim_way_flag_4000, RTS, 0) { script_object(); W16(0x06A3) |= 0x4000; }
NATIVE(0xB9F06F, anim_fight_is_won, RTS, 0) { script_object(); call(0xBB8158); ask_kong_action(EVENT_WON); }
NATIVE(0xB9EF2D, anim_to_B68CC2, RTS, 0) { script_object(); call(0xB68CC2); }
NATIVE(0xB9EF32, anim_to_B68CE1, RTS, 0) { script_object(); call(0xB68CE1); }
NATIVE(0xB9EF37, anim_to_B68CB7, RTS, 0) { script_object(); call(0xB68CB7); }
NATIVE(0xB9EF3C, anim_to_B69D96, RTS, 0) { script_object(); call(0xB69D96); }
NATIVE(0xB9EF50, anim_to_B69043, RTS, 0) { script_object(); call(0xB69043); }
NATIVE(0xB9EF55, anim_to_B6A838, RTS, 0) { script_object(); call(0xB6A838); }
NATIVE(0xB9EF77, anim_to_B6A3F4, RTS, 0) { script_object(); call(0xB6A3F4); }
NATIVE(0xB9EF7C, anim_to_B6A40F, RTS, 0) { script_object(); call(0xB6A40F); }
NATIVE(0xB9EF81, anim_to_B6A41C, RTS, 0) { script_object(); call(0xB6A41C); }
NATIVE(0xB9EF86, anim_to_B6A421, RTS, 0) { script_object(); call(0xB6A421); }
NATIVE(0xB9EF8B, anim_to_B6A7E8, RTS, 0) { script_object(); call(0xB6A7E8); }
NATIVE(0xB9EF90, anim_to_B6AD8B, RTS, 0) { script_object(); call(0xB6AD8B); }
NATIVE(0xB9EF95, anim_to_B6AD93, RTS, 0) { script_object(); call(0xB6AD93); }
NATIVE(0xB9EF9D, anim_to_B6ACD8, RTS, 0) { script_object(); call(0xB6ACD8); }
NATIVE(0xB9EFA2, anim_to_B6A3CE, RTS, 0) { script_object(); call(0xB6A3CE); }
NATIVE(0xB9EFA7, anim_to_B6A8E0, RTS, 0) { script_object(); call(0xB6A8E0); }
NATIVE(0xB9EFAC, anim_to_B6ABCB, RTS, 0) { script_object(); call(0xB6ABCB); }
NATIVE(0xB9EFB1, anim_to_B69493, RTS, 0) { script_object(); call(0xB69493); }
NATIVE(0xB9EFB6, anim_to_B69499, RTS, 0) { script_object(); call(0xB69499); }
NATIVE(0xB9EFBB, anim_to_B6A892, RTS, 0) { script_object(); call(0xB6A892); }
NATIVE(0xB9EFC0, anim_to_B6AD0D, RTS, 0) { script_object(); call(0xB6AD0D); }
NATIVE(0xB9EFC5, anim_to_B6AA9B, RTS, 0) { script_object(); call(0xB6AA9B); }
NATIVE(0xB9EFCA, anim_to_B6AAA4, RTS, 0) { script_object(); call(0xB6AAA4); }
NATIVE(0xB9EFCF, anim_to_B6AA8B, RTS, 0) { script_object(); call(0xB6AA8B); }
NATIVE(0xB9EFD4, anim_to_B6AA93, RTS, 0) { script_object(); call(0xB6AA93); }
NATIVE(0xB9EFD9, anim_to_B6AABE, RTS, 0) { script_object(); call(0xB6AABE); }
NATIVE(0xB9EFDE, anim_to_B6AAAA, RTS, 0) { script_object(); call(0xB6AAAA); }
NATIVE(0xB9EFE3, anim_to_B6AC99, RTS, 0) { script_object(); call(0xB6AC99); }
NATIVE(0xB9EFE8, anim_to_BA9751, RTS, 0) { script_object(); call(0xBA9751); }
NATIVE(0xB9EFED, anim_to_BA943A, RTS, 0) { script_object(); call(0xBA943A); }
NATIVE(0xB9EFF2, anim_to_BA9450, RTS, 0) { script_object(); call(0xBA9450); }
NATIVE(0xB9EFF7, anim_to_B6DD63, RTS, 0) { script_object(); call(0xB6DD63); }
NATIVE(0xB9EFFC, anim_to_B6DBF6, RTS, 0) { script_object(); call(0xB6DBF6); }
/* these two: OBJ_4C is a list in the ROM; anything below is scratch memory, which is not the same twice */
static void has_grip(void) { u16 list = OBJ_4C(script_object()); ASSUME(!list || list >= 0x8000); }
NATIVE(0xB9F001, anim_to_B6DBBA, RTS, 0) { has_grip(); call(0xB6DBBA); }
NATIVE(0xB9F006, anim_to_B6DBD2, RTS, 0) { script_object(); call(0xB6DBD2); }
NATIVE(0xB9F00B, anim_to_B6DB36, RTS, 0) { has_grip(); call(0xB6DB36); }
NATIVE(0xB9F010, anim_to_B6DBE0, RTS, 0) { script_object(); call(0xB6DBE0); }
NATIVE(0xB9F015, anim_to_B6DC2B, RTS, 0) { script_object(); call(0xB6DC2B); }
NATIVE(0xB9F01A, anim_to_B6DC3F, RTS, 0) { script_object(); call(0xB6DC3F); }
NATIVE(0xB9F01F, anim_to_B6CA9E, RTS, 0) { script_object(); call(0xB6CA9E); }
NATIVE(0xB9F024, anim_to_B6CF91, RTS, 0) { script_object(); call(0xB6CF91); }
NATIVE(0xB9F029, anim_to_B6CF96, RTS, 0) { script_object(); call(0xB6CF96); }
NATIVE(0xB9F02E, anim_to_B6CF9B, RTS, 0) { script_object(); call(0xB6CF9B); }
NATIVE(0xB9F033, anim_to_B6CFA0, RTS, 0) { script_object(); call(0xB6CFA0); }
NATIVE(0xB9F038, anim_to_B6CFA5, RTS, 0) { script_object(); call(0xB6CFA5); }
NATIVE(0xB9F03D, anim_to_B6CFAA, RTS, 0) { script_object(); call(0xB6CFAA); }
NATIVE(0xB9F042, anim_to_B6CFCA, RTS, 0) { script_object(); call(0xB6CFCA); }
NATIVE(0xB9F047, anim_to_B6CFD1, RTS, 0) { script_object(); call(0xB6CFD1); }
NATIVE(0xB9F04C, anim_to_B6CFD8, RTS, 0) { script_object(); call(0xB6CFD8); }
NATIVE(0xB9F051, anim_to_B6F753, RTS, 0) { script_object(); call(0xB6F753); }
NATIVE(0xB9F056, anim_to_B6F71A, RTS, 0) { script_object(); call(0xB6F71A); }
NATIVE(0xB9F05B, anim_to_B6F725, RTS, 0) { script_object(); call(0xB6F725); }
NATIVE(0xB9F060, anim_to_B6F72F, RTS, 0) { script_object(); call(0xB6F72F); }
NATIVE(0xB9F065, anim_to_B6F746, RTS, 0) { script_object(); call(0xB6F746); }
NATIVE(0xB9F06A, anim_to_B6F904, RTS, 0) { script_object(); call(0xB6F904); }
NATIVE(0xB9F080, anim_to_BAC256, RTS, 0) { script_object(); call(0xBAC256); }
