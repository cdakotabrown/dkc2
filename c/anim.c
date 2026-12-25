/* Animations, $B9D000-$B9D4EE: a script in bank $F9 for each. docs/anim.md
 *
 * A script is a list of pictures, 3 bytes each: time in frames, picture. A first byte of $80 or more is a command. The time runs in 1/256 frames against
 * OBJ_ANIM_SPEED, so that the same script can go faster (running) or slower (in water). */
#include <string.h>
#include "anim.h"

enum Command {
    C_AGAIN = 0x80,             /*              from the beginning */
    C_CALL = 0x81,              /* routine      calls it once */
    C_GO_TO = 0x82,             /* place */
    C_WAIT_FOR = 0x83,          /* routine      goes on when it says so, else asks again in the next frame: gate() */
    C_EACH_FRAME = 0x84,        /* routine      called at the end of each frame from now on; 0 = none */
    /* pictures for two: time, picture, ... An animal that is ridden: */
    C_RIDER = 0x85,             /*              picture of the animal */
    C_RIDER_AT = 0x86,          /*              ... and where it is, x and y */
    C_RIDE_AT = 0x87,           /*              only where it is */
    C_RIDE_PLACE = 0x88,        /*              no picture at all */
    /* a thing that is carried: */
    C_HOLDER = 0x89, C_HOLDER_AT = 0x8A, C_HOLD_AT = 0x8B, C_HOLD_PLACE = 0x8C,
    C_PARTNER = 0x8D,           /*              the object in OBJ_42 gets a picture and a value */
    C_SOUND = 0x8E,             /* effect */
    C_IF = 0x8F,                /* routine, place   goes there if the routine says so (carry set) */
    C_CALL_AND_START = 0x90,    /* routine, number  calls it, then another animation begins */
    C_GOSUB = 0x91,             /* field, place     the way back is kept in that field of the object */
    C_RETURN = 0x92,            /* field */
    C_SOUND_IF_NEAR = 0x93,     /* effect */
    C_AGAIN_2 = 0x94
};
static const u8 LENGTH[] = {1, 3, 3, 3, 3, 6, 10, 8, 5, 6, 10, 8, 5, 8, 3, 5, 5, 4, 2, 3, 1};

static u8  script8(u16 at)  { return rom8(SCRIPT_BANK | at); }
static u16 script16(u16 at) { return rom16(SCRIPT_BANK + at); }

/* ---- which places are part of a script: for the check only ----------------------------------------------------------------------------------- */
static u8 place_known[0x10000 / 8], routine_known[0x10000 / 8];
static bool in(const u8 *set, u16 v) { return set[v >> 3] >> (v & 7) & 1; }
static void add(u8 *set, u16 v) { set[v >> 3] |= 1 << (v & 7); }
static void follow_script(u16 at)
{
    while (!in(place_known, at)) {
        add(place_known, at);
        u8 c = script8(at);
        if (c < 0x80) { at += 3; continue; }
        if (c > C_AGAIN_2) return;
        u16 word = script16(at + 1);
        if (c == C_CALL || c == C_WAIT_FOR || c == C_EACH_FRAME || c == C_IF || c == C_CALL_AND_START) add(routine_known, word);
        if (c == C_AGAIN || c == C_AGAIN_2 || c == C_RETURN || c == C_CALL_AND_START) return;
        if (c == C_GO_TO) { at = word; continue; }
        if (c == C_IF) follow_script(script16(at + 3));
        if (c == C_GOSUB) follow_script(script16(at + 2));
        if (c == C_WAIT_FOR && (word == 0xE40A || word == 0xE3D3)) for (int skipped = 1; skipped <= 3; skipped++) follow_script(at + 3 + 3 * skipped);
        if (c == C_WAIT_FOR && word == 0xEC67) follow_script(at + 6);
        at += LENGTH[c - 0x80];
    }
}
static void follow_all(void)
{
    static const u16 set_by_routines[] = {0x4C82, 0x4D19, 0x5798, 0x57AA, 0x56E6, 0x596D, 0x5EF2, 0x6266, 0x62EC, 0x6320, 0x6504, 0x654C};
    static const u16 each_frame[] = {0xE705, 0xE7D9, 0xEA1A, 0xEAAF, 0xEC4A};
    for (u16 n = 0; n < ANIMATION_COUNT; n++) if (script16(4 * n)) follow_script(script16(4 * n));
    for (unsigned i = 0; i < sizeof set_by_routines / 2; i++) follow_script(set_by_routines[i]);
    for (unsigned i = 0; i < 4; i++) follow_script(rom16(0xB9EBD7 + 2 * i));
    for (unsigned i = 0; i < sizeof each_frame / 2; i++) add(routine_known, each_frame[i]);
    add(routine_known, 0);
}
bool is_script_place(u16 place)
{
    if (!in(routine_known, 0)) follow_all();
    return in(place_known, place);
}
static bool is_script_routine(u16 routine) { return is_script_place(0) , in(routine_known, routine); }

/* ---- the script goes on ---------------------------------------------------------------------------------------------------------------------- */
/* a routine named by a script or by OBJ_ANIM_ROUTINE; they are in anim_kong.c and anim_things.c, each with its address. Its answer, if it has one, is the carry.
 * The carry is clear when a command calls; at the end of a frame it is left over from something, and none of those routines looks at it. */
static bool call_routine(u16 self, u16 routine)
{
    active_kong(); other_kong();                /* most of them look at the Kongs; a wrong address there would be a place on the stack or a register */
    if (routine < 0xE3D3) { kong_block(); ASSUME(!MountType || (MountType >= MOUNT_SQUITTER && MountType <= MOUNT_ENGUARDE && !(MountType & 3))); }     /* those of anim_kong.c: they start animations by the type of the animal */
    Scratch26 = routine;
    cpu.x = self;
    cpu.c = 0;
    cpu.db = ROUTINE_BANK >> 16;
    original(ROUTINE_BANK | routine, RTS);
    cpu.db = SCRIPT_BANK >> 16;
    return cpu.c;
}

/* the picture at `at` for this long; false = its time is over already, on to the next one */
static bool show(u16 self, u16 at, u8 time)
{
    OBJ_ANIM_TIME(self) += time << 8;
    if (negative(OBJ_ANIM_TIME(self))) return false;
    OBJ_FRAME(self) = script16(at);
    return true;
}
static void second_picture(u16 object, u16 picture) { OBJ_FRAME(object) = picture; OBJ_ANIM_SPEED(object) = 0; }

/* Animals and carried things only follow the Kong who is played. A Kong has the animal in Mount, but the object that runs the script can be anybody. */
static bool rides(u16 self)   { return Mount && ActiveKong == self; }
static bool carries(u16 self) { return Carried && ActiveKong == self; }
static void animal_at(u16 at) { ANIMAL_HOLD_X = script16(at) + AnimalOffsetX; ANIMAL_HOLD_Y = script16(at + 2) + AnimalOffsetY; }
static void carried_at(u16 at) { CarryDX = script16(at); CarryDY = script16(at + 2); }

/* the pictures for two, $85-$8D. false = its time is over already: then the second one gets nothing of it either, but for C_HOLDER_AT */
static bool show_two(u16 self, u16 at, u8 command)
{
    u16 more = at + 4;                          /* behind command, time and picture */
    bool shown = show(self, at + 2, script8(at + 1));
    if (!shown && command != C_HOLDER_AT) return false;
    OBJ_FRAME(self) = script16(at + 2);
    switch (command) {
    case C_RIDER:     if (rides(self)) second_picture(other_object(Mount), script16(more)); break;
    case C_RIDER_AT:  if (rides(self)) { second_picture(other_object(Mount), script16(more)); animal_at(more + 2); } break;
    case C_RIDE_AT:   if (rides(self)) animal_at(more); break;
    case C_HOLDER:    if (carries(self)) second_picture(other_object(Carried), script16(more)); break;
    case C_HOLDER_AT: if (carries(self)) { second_picture(other_object(Carried), script16(more)); carried_at(more + 2); } break;
    case C_HOLD_AT:   if (carries(self)) carried_at(more); break;
    case C_PARTNER: {
        u16 partner = other_object(OBJ_42(self));
        if (partner) { OBJ_FRAME(partner) = script16(more); OBJ_44(partner) = script16(more + 2); }
        break;
    }
    }
    return shown;
}

/* $B9D115: from `at` to the next picture that lasts, or until a routine makes it wait. */
static bool gate(u16 self, u16 routine, u16 *at);
static bool run_script_at(u16 self, u16 at)
{
    for (;;) {
        ASSUME(is_script_place(at));
        u8 c = script8(at);
        cpu.db = SCRIPT_BANK >> 16;
        if (c < 0x80) {
            bool shown = show(self, at + 1, c);
            at += 3;
            if (!shown) continue;
            OBJ_ANIM_SCRIPT(self) = at;
            return true;
        }
        ASSUME(c <= C_AGAIN_2);
        u16 word = script16(at + 1), next = at + LENGTH[c - 0x80];
        switch (c) {
        case C_AGAIN: case C_AGAIN_2:
            next = OBJ_ANIM_SCRIPT(self) = script16(OBJ_ANIMATION(self) * 4);
            break;
        case C_GO_TO: next = word; break;
        case C_CALL:
            OBJ_ANIM_SCRIPT(self) = next;
            cpu.a = cpu.y = next;
            call_routine(self, word);
            Scratch52 = next;
            if ((cpu.a = OBJ_ANIM_SCRIPT(CurObject)) != next) return false;       /* it has started another animation: enough for this frame, the routine of each frame is left out, too */
            break;
        case C_WAIT_FOR:
            OBJ_ANIM_SCRIPT(self) = at;
            Scratch26 = word;
            if (!gate(self, word, &next)) { OBJ_ANIM_TIME(self) = 0; return true; }
            break;
        case C_EACH_FRAME: OBJ_ANIM_ROUTINE(self) = word; break;
        case C_SOUND: play_sound(word); break;
        case C_SOUND_IF_NEAR: if (!is_away()) play_sound(word); break;
        case C_IF:
            OBJ_ANIM_SCRIPT(self) = at + 3;
            cpu.a = cpu.y = at + 3;
            if (call_routine(self, word)) next = script16(at + 3);
            break;
        case C_CALL_AND_START:
            OBJ_ANIM_SCRIPT(self) = at + 3;
            cpu.a = cpu.y = at + 3;
            call_routine(self, word);
            begin_animation(script16(at + 3));
            return false;                       /* that one has run its routine of each frame already */
        case C_GOSUB: W16(self + script8(at + 1)) = next; next = script16(at + 2); break;
        case C_RETURN: next = W16(self + script8(at + 1)); break;
        case C_RIDE_PLACE: if (rides(self)) animal_at(at + 1); break;
        case C_HOLD_PLACE: if (carries(self)) carried_at(at + 1); break;
        default:
            if (show_two(self, at, c)) { OBJ_ANIM_SCRIPT(self) = next; return true; }
        }
        at = next;
    }
}

/* the end of each frame, $B9D13E */
/* X behind the routine of each frame is the one from before it (`phx` ... `plx`, $B9D148); everywhere else the machine ends with `ldx $64` */
static u16 x_left;
static void each_frame(u16 self)
{
    u16 routine = OBJ_ANIM_ROUTINE(self);
    cpu.a = routine;
    u16 x = x_left = CurObject;
    if (!routine) return;
    ASSUME(is_script_routine(routine));
    call_routine(self, routine);
    x_left = x;                                 /* the routine may have started an animation itself */
}

/* $B9D100. A routine that a script calls may make another object the one being run: the wasp's $BA9450 ends with $64 = the word at $0654,
 * and the credits use that animation ($231) without a fight. X is then that address, and so it is here: the object being run at the end. */
void animate(void)
{
    u16 self = this_object();
    u8 db = cpu.db;
    bool ran = true;
    OBJ_ANIM_TIME(self) -= OBJ_ANIM_SPEED(self);
    if (OBJ_ANIM_TIME(self) && !negative(OBJ_ANIM_TIME(self))) each_frame(self);
    else if (run_script_at(self, OBJ_ANIM_SCRIPT(self))) each_frame(self);
    else ran = false;
    cpu.db = db;
    x_left = ran ? x_left : CurObject;
}
/* A: see anim_kong.c */
NATIVE(0xB9D100, animate, RTL, A | X) { animate(); cpu.x = x_left; }

/* $B9D0F3: the script may start other animations, but not another state: the partner's own code decides that */
void animate_keeping_state(void)
{
    u16 self = this_object(), state = OBJ_STATE(self);
    animate();
    OBJ_STATE(self) = cpu.a = state;
}
NATIVE(0xB9D0F3, animate_keeping_state, RTL, A | X) { animate_keeping_state(); cpu.x = x_left; }

/* $B9D0C6: shows its first picture at once */
void begin_animation(u16 number)
{
    ASSUME(number < ANIMATION_COUNT && script16(4 * number));
    u16 self = this_object();
    u8 db = cpu.db;
    OBJ_ANIMATION(self) = number;
    OBJ_ANIM_SPEED(self) = NORMAL_SPEED;
    OBJ_ANIM_TIME(self) = 0;
    OBJ_ANIM_ROUTINE(self) = 0;
    OBJ_ANIM_SCRIPT(self) = script16(4 * number);
    OBJ_ANIM_FLAGS(self) = Scratch26 = script16(4 * number + 2);
    if (run_script_at(self, OBJ_ANIM_SCRIPT(self))) each_frame(self);
    else x_left = CurObject;
    cpu.db = db;
}
NATIVE(0xB9D0C6, begin_animation, RTL, A | X) { begin_animation(cpu.a); cpu.x = x_left; }

/* $B9D09B: the object being run changes for that long; the new one stays NewObject */
void begin_new_animation(u16 number)
{
    u16 self = CurObject, made = NewObject;
    CurObject = made;
    begin_animation(number);
    NewObject = made;
    CurObject = self;
}
NATIVE(0xB9D09B, begin_new_animation, RTL, 0) { ASSUME(is_object(NewObject)); begin_new_animation(cpu.a); }

/* $B9D03A: 1/4 of the difference between the types. The types are 4 apart */
void begin_barrel_animation(u16 first)
{
    Scratch26 = first;
    begin_animation(first + (u16)(OBJ_TYPE(this_object()) - 0x01A4) / 4);
}
NATIVE(0xB9D03A, begin_barrel_animation, RTL, A | X) { begin_barrel_animation(cpu.a); cpu.x = CurObject; }

/* ---- the Kongs ------------------------------------------------------------------------------------------------------------------------------ */
/* $B9D0B8 */
void begin_kong_animation(u16 number)
{
    u16 block = CurState;
    ASSUME(block == KONG1_STATE || block == KONG2_STATE);
    S_ANIM(block) = number;
    begin_animation(block == KONG1_STATE ? number : number + KONG2_ANIMATIONS);
}
NATIVE(0xB9D0B8, begin_kong_animation, RTL, A | X) { begin_kong_animation(cpu.a); cpu.x = CurObject; }

/* $B9D0B0 */
void change_kong_animation(u16 number)
{
    if (S_ANIM(kong_block()) != number) begin_kong_animation(number);
}
NATIVE(0xB9D0B0, change_kong_animation, RTL, 0) { change_kong_animation(cpu.a); }

/* $B9D000 */
void begin_other_kong_animation(u16 number)
{
    u16 self = CurObject, block = CurState;
    CurState = other_kong_state();
    CurObject = other_kong();
    begin_kong_animation(number);
    CurObject = self;
    CurState = block;
}
NATIVE(0xB9D000, begin_other_kong_animation, RTL, 0) { begin_other_kong_animation(cpu.a); }

static u16 for_animal(u16 first, u16 type) { return first + (u16)(type - MOUNT_SQUITTER) / 4; }

/* $B9D07B */
void begin_animal_animation(u16 first) { Tmp32 = first; begin_animation(for_animal(first, OBJ_TYPE(this_object()))); }
NATIVE(0xB9D07B, begin_animal_animation, RTL, A | X) { begin_animal_animation(cpu.a); cpu.x = CurObject; }

/* $B9D08C */
void begin_ride_animation(u16 first) { Scratch26 = first; begin_kong_animation(for_animal(first, MountType)); }
NATIVE(0xB9D08C, begin_ride_animation, RTL, A | X) { begin_ride_animation(cpu.a); cpu.x = CurObject; }

/* $B9D04B: the animal under the Kong. It borrows the active Kong's block of state for the call, and its number goes through the Kongs' routine: on the second
 * Kong all animals have animations $A3 further on, too. The word S_ANIM is put back. */
void begin_ridden_animation(u16 first)
{
    Tmp32 = first;
    u16 block = CurState = active_block(), animation = S_ANIM(block), self = CurObject;
    if (Mount) {
        CurObject = Mount;
        begin_kong_animation(for_animal(first, OBJ_TYPE(other_object(Mount))));
        CurObject = self;
    }
    S_ANIM(block) = animation;
}
NATIVE(0xB9D04B, begin_ridden_animation, RTL, X) { begin_ridden_animation(cpu.a); cpu.x = CurObject; }

/* ---- C_WAIT_FOR: may the script go on? ------------------------------------------------------------------------------------------------------- */
/* These parts of the script machine ($B9D4EF-$B9EDxx) are not called but jumped to, and jump back to "on" ($B9D115) or "not yet" ($B9D12B). */

static bool ground_is_near(u16 self, u16 pixels)        /* or it is on something, or already below the ground */
{
    if (OBJ_CONTACT(self) & TOUCH_OBJECT) return true;
    if (negative(OBJ_0C(self))) return false;           /* no ground at all */
    u16 height = OBJ_0C(self) - OBJ_Y(self);
    return negative(height) || below(height, pixels);
}

/* $B9E794: waits while a Kong who is in the water is in front of it, 16 pixels away or more. If the Kong is behind, it goes on, but from then on it does not move */
static bool seal_gate(u16 self)
{
    if (ColdFrames) return true;                        /* the water is cold still */
    u16 kong = active_kong(), dx = OBJ_X(kong) - OBJ_X(self) - 1;       /* one too few: the carry is clear here */
    if (looks_left(self) != negative(dx)) { OBJ_ANIM_ROUTINE(self) = 0xE7D9; return true; }
    if (negative(dx) ? dx >= 0xFFF0 : dx < 0x10) return true;
    if (OBJ_VISIBLE(self) & 1) return true;
    return OBJ_Y(kong) < WaterY;
}

/* $B9E486: one who talks. `mouth`: picture 0 of the mouth. TALK bits: what shall be shown next; behind the command are up to three jumps in the script */
enum { TALK_ODD = 0x0008, TALK_BLINKS = 0x0010, TALK_ENDS = 0x0040, TALK_THIRD = 0x0080, TALK_SECOND = 0x0100, TALK_IF_PLAYED = 0x0200 };
static bool talk_gate(u16 self, u16 mouth, u16 *at)
{
    enum { JUMP = 3 };                                  /* length of one of the jumps */
    u16 talk = TALK(self);
    bool carry = false;
    OBJ_ANIM_ROUTINE(self) = 0;
    Tmp32 = mouth;
    if (talk & TALK_ENDS) {
        if (OBJ_44(self) == 0x8005 && OBJ_46(self) == 0x8005 && !OBJ_GROUND_BELOW(self) && !negative(OBJ_YSPEED(self))) { *at += 3 * JUMP; return true; }
    } else if (talk & TALK_ODD) {
        *at += SwitchPressed & 1 ? JUMP : 2 * JUMP;
        return true;
    } else if (talk & TALK_SECOND) { *at += JUMP; return true;
    } else if (talk & TALK_THIRD) { *at += 2 * JUMP; return true;
    } else {
        if (talk & TALK_IF_PLAYED) {
            if (self == ActiveKong) return true;
            carry = self >= ActiveKong;                 /* goes into the random number */
        }
        if (talk & TALK_BLINKS && !(FrameCounter & 15) && (random_number(carry) & 15) < 5) return true;
    }
    OBJ_FRAME(self) = (u16)((MOUTH(self) & 0xFF) * 4 + mouth);
    return false;
}

/* $B9EC67: the same for another one, whose words are in the object OBJ_42 */
static bool second_talk_gate(u16 self, u16 *at)
{
    u16 owner = other_object(OBJ_42(self));
    OBJ_ANIM_ROUTINE(self) = 0;
    if (MOUTH(self) == 9 && !W16(owner + 0x0E)) {
        if (TALK(self) & TALK_SECOND) { OBJ_ANIM_ROUTINE(owner) &= ~TALK_SECOND; OBJ_ANIM_TIME(self) = 0; return true; }
        if (TALK(self) & TALK_THIRD) {
            if (OBJ_X(self) >= OBJ_X_FRACTION(self)) OBJ_ANIM_ROUTINE(owner) &= ~TALK_THIRD;       /* compared with the wrong word, probably */
            else if ((u16)(OBJ_X(active_kong()) - OBJ_X(self) + 0x40) >= 0xFF00) {                  /* the Kong is 65 to 320 pixels to the left */
                OBJ_ANIM_ROUTINE(owner) &= ~TALK_THIRD;
                OBJ_ANIM_TIME(self) = 0;
                *at += 3;
                return true;
            }
        }
    }
    OBJ_FRAME(self) = (MOUTH(self) & 0xFF) * 4 + 0x2B08;
    return false;
}

/* $B9EB39: something that throws a Kong up; its request can come second to a more important one */
static bool throws_kong_up(u16 self)
{
    if (OBJ_STATE(active_kong()) != STATE_STOPPED) return true;
    cpu.db = ROUTINE_BANK >> 16;
    bool filed = ask_kong_action(EVENT_PUSHED_UP);
    cpu.db = SCRIPT_BANK >> 16;
    if (!filed) return false;
    play_sound(0x056F);
    KongActionValue = OBJ_46(self);
    KongActionValue2 = OBJ_48(self);
    return true;
}

static bool gate(u16 self, u16 routine, u16 *at)
{
    u16 touch = OBJ_CONTACT(self);
    switch (routine) {
    case 0xD12B: return false;                                                  /* the last picture stays */
    case 0xD4EF: return LevelKind != 3;
    case 0xD521: return OBJ_STATE(self) != STATE_THROWER_WAITS;
    case 0xD541: return touch & (TOUCH_GROUND | TOUCH_GROUND_BEFORE) || !below(OBJ_Y(self) - CameraY, 0xF0);
    case 0xD55A: return !negative(OBJ_YSPEED(self));                            /* the highest point */
    case 0xD56E: return ground_is_near(self, 0x48);
    case 0xD589: return ground_is_near(self, 0x10);
    case 0xD5A4: return touch & TOUCH_GROUND;
    case 0xD5B1: return touch & TOUCH_GROUND && (OBJ_GROUND(self) & TILE_SLOPE) != SteepestSlope;
    case 0xD5D3: return OBJ_XTARGET(active_kong()) && !below(absolute(OBJ_XSPEED(ActiveKong)), 0x180);
    case 0xE3D3: return talk_gate(self, 0x14EC, at);
    case 0xE40A: return talk_gate(self, 0x1454, at);
    case 0xE43E: return OBJ_46(self) != 0x8005 || !(TALK(self) & TALK_ENDS);
    case 0xE463: case 0xE469: {                                                 /* one of the two at a time: by SwitchPressed bit 0 */
        bool second = routine == 0xE469;
        if (TALK(self) & (second ? TALK_SECOND : TALK_THIRD)) return false;
        return !(TALK(self) & TALK_ODD) || (SwitchPressed & 1) != second;
    }
    case 0xE551: return !negative(OBJ_YSPEED(self)) || OBJ_YSPEED(self) >= 0xFE00;      /* rises no faster than 2 pixels a frame */
    case 0xE55D: return !OBJ_GROUND_BELOW(self);
    case 0xE69E: return negative(OBJ_YSPEED(self)) || OBJ_YSPEED(self) < 0x40;
    case 0xE6AA: return negative(OBJ_YTARGET(self));
    case 0xE713: return OBJ_STATE(self) == 0x0402;
    case 0xE794: return seal_gate(self);
    case 0xE958:                                                                /* OBJ_50 rounds; then on in step 1, and to step 2 */
        if (!negative(--OBJ_50(self)) || (OBJ_STEP(self) & 0xFF) != 1) return false;
        OBJ_STEP(self)++;
        return true;
    case 0xD4FE: case 0xEB2C: return (OBJ_4E(self) & 3) == 3;
    case 0xEB39: return throws_kong_up(self);
    case 0xEB88: return OBJ_42(self) && !--OBJ_42(self);
    case 0xEB96: return OBJ_42(self);
    case 0xEB9D: return !OBJ_42(self);
    case 0xEC23:                                                                /* OBJ_46 odd = go */
        if (!(OBJ_46(self) & 1)) return false;
        OBJ_46(self)++;
        return true;
    case 0xEC67: return second_talk_gate(self, at);
    }
    ASSUME(!"a gate that no script uses");
    return false;
}
