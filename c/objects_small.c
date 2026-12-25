/* Small things of $B38000-$B3BFFF: effects, hooks, signs, the target at the end of a level. docs/objects.md
 * Types that only jump to another bank ($B38668-$B388CD) are not here: they are that bank's. */
#include "objects.h"

#define Tmp5E W16(0x005E)
#define Tmp60 W16(0x0060)
#define TimedFlags W16(0x0B02)              /* bits that say which one-time objects exist (probably) */

/* $B388EA: in front of the Kong or behind, by the height of their feet */
static void sort_against(u16 kong)
{
    u16 self = this_object();
    set_bits(kong + 0x12, ATTR_PRIORITY, below(OBJ_Y(self), OBJ_Y(kong)) ? 0x2000 : 0x3000);
}
NATIVE(0xB388EA, sort_against, RTS, X | Y) { ASSUME(cpu.x == this_object() && is_object(cpu.y)); sort_against(cpu.y); }

/* $B388D1: type $0D8: a line; who is above it is drawn in front */
static void priority_line(void)
{
    sort_against(active_kong());
    sort_against(other_kong());
    if (Animal) sort_against(Animal);
    leave_if_away();
}
NATIVE(0xB388D1, priority_line, OBJ, 0) { ASSUME(!Animal || is_object(Animal)); priority_line(); }

/* $B3890E: type $110: goes along with the active Kong's x speed */
static void moves_with_kong(void)
{
    u16 self = this_object();
    OBJ_XSPEED(self) = OBJ_XSPEED(active_kong());
    OBJ_YSPEED(self) = 0;
    move_by_speed();
    run_animation();
}
NATIVE(0xB3890E, moves_with_kong, OBJ, 0) { moves_with_kong(); }

/* $B38A0A: OBJ_48 is its gravity, up or down */
static void drift_by_own_pull(void)
{
    u16 self = this_object(), pull = OBJ_48(self), speed = pull + OBJ_YSPEED(self);
    if (negative(pull)) { if (below(speed, 0xFA00)) speed = 0xFA00; }
    else if (!below(speed, 0x0600)) speed = 0x0600;
    OBJ_YSPEED(self) = speed;
}
NATIVE(0xB38A0A, drift_by_own_pull, RTS, 0) { drift_by_own_pull(); }

/* $B38925: type $108: a shot; $19A6 counts how many there are */
static void counted_shot(void)
{
    load_hit_box();
    if (strike(0x20, 8)) { W16(0x19A6)--; remove_object(); return; }
    drift_by_own_pull();
    move_by_speed();
    run_animation();
    if (remove_if_away()) W16(0x19A6)--;
}
NATIVE(0xB38925, counted_shot, OBJ, 0) { counted_shot(); }

/* $B38A2C: type $1CC: exists as long as something is carried */
static void only_while_carrying(void) { if (!CarriedThing) remove_object(); }
NATIVE(0xB38A2C, only_while_carrying, OBJ, 0) { only_while_carrying(); }

/* $B3919D: types $018, $01C, $020: flies in an arc and is gone below the screen */
static void arc(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    turn_by_constant();
    fall(self);
    move_by_speed();
    run_animation();
    if (negative(OBJ_YSPEED(self))) return;
    u16 y = OBJ_Y(self) - W16(0x17C2);
    if (!negative(y) && !below(y, 0xE0)) remove_object();
}
NATIVE(0xB3919D, arc, OBJ, 0) { arc(); }

/* $B391CE: type $250: swings up and down around the height in OBJ_44 */
static void bob(void)
{
    u16 self = this_object();
    bool up = negative(OBJ_YSPEED(self)) && !below(OBJ_Y(self), OBJ_44(self));
    OBJ_YSPEED(self) += up ? (u16)-0x0C : 0x0C;
    move_by_speed();
    run_animation();
}
NATIVE(0xB391CE, bob, OBJ, 0) { bob(); }

/* $B391F5: types $23C, $248, $24C; $B392DE: $00C; $B39368: $188; $B3936F: $104; $B3A037: $308 */
NATIVE(0xB391F5, moves_and_animates, OBJ, 0) { move_by_speed(); run_animation(); }
NATIVE(0xB392DE, animates, OBJ, 0) { run_animation(); }
NATIVE(0xB39368, animates_2, OBJ, 0) { run_animation(); }
NATIVE(0xB3936F, animates_3, OBJ, 0) { run_animation(); }
NATIVE(0xB3A037, animates_4, OBJ, 0) { run_animation(); }

/* $B39200: types $0B4, $0B8: strews things along its way: OBJ_46 of them, one every OBJ_4A frames, from the script OBJ_STATE */
static void strewer(void)
{
    move_by_speed();
    cpu.db = 0xB3;
    u16 self = this_object();
    --OBJ_48(self);                         /* at the end of this time the original calls an empty routine ($B392A9) */
    if (!negative(--OBJ_42(self))) return;
    if (negative(--OBJ_46(self))) { free_object(); return; }
    OBJ_42(self) = OBJ_4A(self);
    if (!spawn_script(OBJ_STATE(self))) return;
    cpu.db = 0xB3;
    u16 turn = OBJ_44(self) = (OBJ_44(self) + 1) & 7, piece = NewObject;    /* eight places around it, one after the other */
    u16 dx = rom16(0xB39289 + turn * 4), dy = rom16(0xB3928B + turn * 4);
    OBJ_X(piece) += dx;
    set_bits(piece + 0x12, ATTR_FLIP_X, dx >> 1);
    OBJ_Y(piece) += dy;
    set_bits(piece + 0x12, ATTR_FLIP_Y, dy);
    if (OBJ_46(self) & 1) OBJ_YSPEED(piece) = half(OBJ_YSPEED(piece));
    OBJ_XSPEED(piece) = half(OBJ_XSPEED(self));
}
NATIVE(0xB39200, strewer, OBJ, 0) { strewer(); }

/* $B392AA: type $12C: shows the word $0911 as a place on the screen */
static void gauge(void)
{
    u16 self = this_object(), value = W16(0x0911);
    OBJ_Y(self) = (value >> 7) + (value >> 9) + 0x10;
    Tmp32 = FrameCounter & 1;
    OBJ_X(self) = (value >> 9) + 0x70 + Tmp32;
}
NATIVE(0xB392AA, gauge, OBJ, 0) { gauge(); }

/* $B392E5: type $010: a shot that falls out of the level after it has hit something */
static void bouncing_shot(void)
{
    enum { FLIES = 0, HAS_HIT = 1 };
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 2);            /* from 2 on the original goes on without an object's state */
    if (OBJ_STATE(self) == FLIES) {
        if (LevelNumber == 0x60) OBJ_COLLIDES(self) |= 0x0200;
        load_hit_box();
        if (strike(0x20, 8)) {
            if (LevelNumber == 0x60) play_sound(0x067D);
            OBJ_STATE(self)++;
            OBJ_YSPEED(self) = 0xFC00;
            if (!below(W16(0xDB), W16(0xE3))) OBJ_XSPEED(self) = negate(OBJ_XSPEED(self));
            OBJ_XTARGET(self) = 0;
        }
        turn_by_constant();
    } else turn_xspeed(5);
    fall(self);
    move_by_speed();
    run_animation();
    leave_if_away();
}
NATIVE(0xB392E5, bouncing_shot, OBJ, 0) { bouncing_shot(); }

/* ---- types $254, $2D8: a hook to hang on. In the picture $254 is a red rope with a head that stands up by itself, $2D8 a thin white one ------------------------------------------------------------------------------- */
#define HookInUse  W16(0x0BA0)              /* the hook a Kong hangs on */
#define HookNear   W16(0x0BA2)              /* the hook a Kong could take now */

/* $B396CE: is the active Kong inside its reach? The four numbers of the kind are heights below the hook; only the first two are used, all go to $32-$38 */
static void offer_hook(void)
{
    u16 self = this_object(), kong = active_kong();
    u32 reach = (u32)(ConstantsBank & 0xFF) << 16 | OBJ_CONSTANTS(self);
    for (int i = 0; i < 8; i += 2) W16(0x32 + i) = mem16(reach + i);
    Tmp60 = ConstantsBank;
    u16 width = Tmp5E = below(absolute(OBJ_XSPEED(kong)), 0x40) ? 0x0C : 4;
    if (!below(absolute(OBJ_X(kong) - OBJ_X(self)), width)) return;
    if (!below(OBJ_Y(self) + Tmp32, OBJ_Y(kong)) || below(OBJ_Y(self) + Tmp34, OBJ_Y(kong))) return;
    HookNear = self;
}
NATIVE(0xB396CE, offer_hook, RTS, 0) { offer_hook(); }

/* $B39615 */
static void hook(void)
{
    enum { HANG_START = 0, FREE_START = 1, HANGS = 2, FREE = 3, MAKES_PART = 4, SWAYS = 5, HAS_KONG = 6 };
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 7);
    switch (OBJ_STATE(self)) {
    case HANG_START: OBJ_STATE(self) = HANGS; start_animation(0x02A6); break;
    case FREE_START: OBJ_STATE(self) = FREE;  start_animation(0x02A7); break;
    case HANGS:
        if (HookInUse == self) HookInUse = 0;
        run_animation();
        leave_if_away();
        break;
    case FREE:
        offer_hook();
        run_animation();
        leave_if_away();
        break;
    case MAKES_PART:
        OBJ_STATE(self)++;
        if (spawn_shared(0x84)) {
            u16 part = NewObject;
            OBJ_Y(part) = OBJ_4A(self);
            OBJ_42(part) = self;
            OBJ_4C(self) = part;
        }
        leave_if_away();
        break;
    case SWAYS:
        if (OBJ_44(self)) OBJ_44(self)--;
        else if (HookInUse == self) { OBJ_STATE(self)++; start_animation(0x02C5); break; }
        else { offer_hook(); run_animation(); }
        leave_if_away();
        break;
    case HAS_KONG:
        if (HookInUse == self) break;
        OBJ_STATE(self)--;
        OBJ_44(self) = 0x0C;
        start_animation(0x02C4);
        break;
    }
}
NATIVE(0xB39615, hook, OBJ, 0) { hook(); }

/* $B395F8: type $05C: the hook's other part; there as long as the hook is */
static void hook_part(void)
{
    u16 self = this_object(), owner = other_object(OBJ_42(self));
    if (OBJ_TYPE(owner) != 0x2D8 || OBJ_4C(owner) != self) remove_object();
}
NATIVE(0xB395F8, hook_part, OBJ, 0) { hook_part(); }

/* ---- type $258: no animals beyond this sign ------------------------------------------------------------------------------ */
enum { ACTION_DISMOUNT = 0x19 };
/* $B3A03E: an animal that comes near is turned away: a ridden one by the Kong's action, others are told to vanish */
static void animal_sign(void)
{
    if (MapLevel == 0x6E) LevelFlags |= 0x40;
    u16 self = this_object(), animal = active_kong(), type = AnimalType;
    if (!type)
        for (animal = THINGS_FIRST; animal != OBJECTS_END; animal += OBJECT_SIZE)
            if ((type = OBJ_TYPE(animal)) >= 0x190 && type < 0x1A1) break;
    if (animal != OBJECTS_END) {
        ASSUME(type >= 0x190 && type < 0x1A1);
        Tmp32 = type;
        if (!below(OBJ_Y(self) + 8, OBJ_Y(animal)) && below(absolute(OBJ_X(self) - OBJ_X(animal)), 0x10)) {
            if (!AnimalType) OBJ_MESSAGE(animal) = 2;
            else if (ask_kong_action(ACTION_DISMOUNT)) {
                KongActionValue = OBJ_42(self);
                KongActionValue2 = (OBJ_Y(self) - 0x20) | (OBJ_ATTR(self) & ATTR_FLIP_X) << 1;
            }
        }
    }
    leave_if_away();
}
NATIVE(0xB3A03E, animal_sign, OBJ, 0) { animal_sign(); }

/* ---- the target at the end of a level: types $160 (plate), $164, $168, $16C ----------------------------------------------- */
#define PARENT(o)  OBJ_42(o)
enum { TARGET = 0x160, ACTION_ON_TARGET = 0x2A };

/* $B3A227: C clear = the target is still there. Also results: X = the object */
static bool target_is_there(void) { return OBJ_TYPE(other_object(PARENT(this_object()))) == TARGET; }
NATIVE(0xB3A227, target_is_there, RTS, X | C) { cpu.c = !target_is_there(); cpu.x = CurObject; }

/* $B3A31A: how high it throws the prize: C set = not from high enough */
static u16 target_throw(bool *weak)
{
    *weak = below(OBJ_Y(this_object()) - W16(0x0935), 0x68);                /* $0935: from where the Kong fell (probably) */
    return *weak ? 0xF900 : 0xF700;
}
NATIVE(0xB3A31A, target_throw, RTS, A | C) { bool weak; cpu.a = target_throw(&weak); cpu.c = weak; }

/* makes a part: both know each other */
static u16 target_part(u16 script)
{
    spawn(script);
    ASSUME(is_object(NewObject));           /* the level's end has room for its parts; without it the original writes to $0042 */
    PARENT(NewObject) = CurObject;
    return NewObject;
}

/* $B3A238 */
static void target(void)
{
    enum { STARTS = 0, WAITS = 1, IS_HIT = 2 };
    u16 self = this_object(), kong = active_kong();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 3);
    switch (OBJ_STATE(self)) {
    case STARTS:
        OBJ_4A(self) = ground_height(self);
        OBJ_STATE(self)++;
        OBJ_48(self) = 0;
        OBJ_42(self) = target_part(0x80);
        { u16 prize = target_part(0x82); OBJ_CONSTANTS(prize) = OBJ_CONSTANTS(self); OBJ_46(self) = prize; }
        OBJ_44(self) = target_part(0x7E);
        break;
    case WAITS:
        if (!(OBJ_CONTACT(kong) & 0x0101) && !negative(OBJ_YSPEED(kong)) && (Animal || !AnimalType)) {
            load_hit_box();
            if (touches_kong(8)) {
                bool weak;
                u16 barrel = OBJ_42(self);
                OBJ_STATE(self)++;
                OBJ_STATE(barrel) = 2;
                TimedFlags &= ~4;
                OBJ_YSPEED(barrel) = target_throw(&weak);
                if (!weak) { TimedFlags |= 4; OBJ_STATE(OBJ_46(self)) = 2; }
                start_animation(0x02B4);
                if (ask_kong_action(ACTION_ON_TARGET)) {
                    KongActionValue = OBJ_X(self) + 0x12;
                    KongActionValue2 = OBJ_4A(self);
                    W16(0x0A8A) = OBJ_48(self);
                }
                break;
            }
        }
        leave_if_away();
        break;
    case IS_HIT: run_animation(); break;
    }
}
NATIVE(0xB3A238, target, OBJ, 0) { target(); }

/* $B3A187: the list of prizes: pairs of bytes (frames, prize) at the constants; true = the next one is shown */
static bool next_prize(void)
{
    u16 self = this_object();
    if (--OBJ_46(self)) return false;
    u16 at = OBJ_44(self) * 2;
    OBJ_46(self) = constant(at) & 0xFF;
    OBJ_48(self) = constant(at + 1) & 0xFF;
    OBJ_44(self)++;
    if (!(constant(at + 2) & 0xFF)) OBJ_44(self) = 0;
    return true;
}
NATIVE(0xB3A187, next_prize, RTS, C) { cpu.c = next_prize(); }

/* $B3A0C8: type $16C: shows the prizes one after the other; when the target is hit well, the one shown is thrown out */
static void target_prize(void)
{
    enum { STARTS = 0, CHANGES = 1, CHOSEN = 2, DELAY = 3, FALLS = 4, LANDED = 5 };
    if (!target_is_there()) { remove_object(); return; }
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    ASSUME(OBJ_STATE(self) < 6);
    switch (OBJ_STATE(self)) {
    case STARTS:
        OBJ_STATE(self)++;
        OBJ_44(self) = 0;
        OBJ_46(self) = 1;
        OBJ_48(self) = 0;
        break;
    case CHANGES:
        if (!next_prize()) break;
        OBJ_FRAME(self) = rom16(0xB9F0C5 + OBJ_48(self) * 2);
        OBJ_FRAME_SHOWN(self) = 0;
        set_palette(self, rom16(0xFD618E + OBJ_48(self) * 2));
        break;
    case CHOSEN: OBJ_STATE(self)++; OBJ_4A(self) = 0x0F; break;
    case DELAY:
        if (!negative(--OBJ_4A(self))) break;
        OBJ_STATE(self)++;
        OBJ_XSPEED(self) = 0;
        OBJ_CONSTANTS(self) = 0x0214;
        break;
    case FALLS:
        fall(self);
        move_on_map();
        if ((OBJ_CONTACT(self) & 0x0101) == 0x0101) OBJ_STATE(self)++;
        else remove_if_away();
        break;
    case LANDED:                            /* becomes the thing itself */
        NewObject = self;
        give_back_palette(OBJ_ATTR(self));
        run_spawn_script(self, rom16(0xFF1A8E + OBJ_48(self) * 2));
        self = NewObject;
        OBJ_XPUSH(self) = 0;
        OBJ_PLACE(self) = 0;
        break;
    }
}
NATIVE(0xB3A0C8, target_prize, OBJ, 0) { target_prize(); }

/* $B3A1B2: type $168 */
NATIVE(0xB3A1B2, target_still_part, OBJ, 0) { if (!target_is_there()) remove_object(); }

/* $B3A1C1: type $164: the barrel on the target: jumps up, falls back and bursts when it is 96 pixels above its place (probably: past the upper edge) */
static void target_barrel(void)
{
    enum { STARTS = 0, WAITS = 1, IS_HIT = 2, JUMPS = 3 };
    if (!target_is_there()) { remove_object(); return; }
    u16 self = this_object();
    ASSUME(OBJ_STATE(self) < 4);
    switch (OBJ_STATE(self)) {
    case STARTS: OBJ_44(self) = OBJ_Y(self); OBJ_STATE(self)++; break;
    case IS_HIT: OBJ_STATE(self)++; break;
    case JUMPS: {
        u16 speed = OBJ_YSPEED(self) + 0x50;
        if (!negative(speed) && speed >= 0x0800) speed = 0x0800;
        OBJ_YSPEED(self) = speed;
        move_by_speed();
        if (below(OBJ_44(self), OBJ_Y(self))) OBJ_Y(self) = OBJ_44(self);
        if (!below(OBJ_44(self) - OBJ_Y(self), 0x60)) { break_barrel(); remove_object(); }
        break;
    }
    }
}
NATIVE(0xB3A1C1, target_barrel, OBJ, 0) { target_barrel(); }

/* ---- type $118 (spawn number $98): rises or falls, waits for 420 frames and then follows a movement program, and can be hit there ------------------ */
#define HOME_X(o)    OBJ_22(o)                  /* place for the movement program; X and Y are where it is seen */
#define HOME_Y(o)    OBJ_28(o)
#define SINCE(o)     OBJ_46(o)                  /* frame counter at the start */
#define WAKES(o)     OBJ_44(o)                  /* 0 waits, 1 now, 2 done */
#define HIT_NOTE(o)  OBJ_4E(o)                  /* result * 2 + 1 = touched */
#define UNTOUCHED(o) OBJ_42(o)                  /* frames since the last touch */
#define FrameCount   W16(0x002A)

/* $B389D9: put into the list of late calls, for after all things have moved */
static void riser_moves(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    OBJ_MOVEMENT(self) = 0;
    call(0xB3D485);                             /* movement at HOME, and swaps it with X, Y */
    call(0xB3D4AE);                             /* A, carry: who touches it */
    bool hit = cpu.c;
    self = CurObject;
    HIT_NOTE(self) = cpu.a << 1 | hit;
    if (hit) UNTOUCHED(self) = 0;
    if (!negative(UNTOUCHED(self) + 1)) UNTOUCHED(self)++;      /* stays at $7FFF */
}
NATIVE(0xB389D9, riser_moves, RTL, 0) { riser_moves(); }

static void riser(void)
{
    u16 self = this_object(), state = OBJ_STATE(self);
    ASSUME(state < 4);
    switch (state) {
    case 0: case 3:
        if (state == 0) { drift_by_own_pull(); move_by_speed(); }
        if (remove_if_away()) TimedFlags &= ~0x00C0; else run_animation();
        break;
    case 1:
        HOME_X(self) = OBJ_X(self);
        HOME_Y(self) = OBJ_Y(self);
        OBJ_COLLIDES(self) = 0;
        HIT_NOTE(self) = 0;
        OBJ_LAYER(self) = 0xC4;
        SINCE(self) = FrameCount;
        OBJ_STATE(self)++;
        break;
    case 2:
        if (!WAKES(self) && !negative(FrameCount - SINCE(self) - 0x01A4)) WAKES(self)++;
        if (WAKES(self) == 1) { TimedFlags &= ~0x0080; WAKES(self)++; start_animation(0x02D7); }
        run_animation();
        cpu.a = 0x89D9;                         /* riser_moves() */
        original(0xB3D46C, RTL);
        break;
    }
}
NATIVE(0xB38959, riser, OBJ, 0) { riser(); }

/* ---- invisible helpers, and things that are only an animation ------------------------------------------------------------------------------------------
 * $05BB is left from development (docs/loader.md): with it things are only shown, as types $090, $0F4 and $0F8. In the game it is 0 */
#define TestObjects  (W16(0x05BB) & 0x0060)

/* $B381CE: only `rts`; a routine that made something blink is behind it, cut off */
NATIVE(0xB381CE, no_blinking, RTS, A | X | Y) { }
NATIVE(0xB381CA, no_blinking_far, RTL, A | X | Y) { }

/* $B3819B: types $000, $004, $090. $B381B1: type $0F4 */
static void only_shown(void) { if (TestObjects) leave_if_away(); else leave_now(); }
NATIVE(0xB3819B, only_shown, OBJ, 0) { only_shown(); }
NATIVE(0xB381B1, only_shown_2, OBJ, 0) { only_shown(); }

/* $B38201: type $08C: watches a group of things that come and go together (watch_group() of area loader). $B381F2: type $0F8, the same while testing */
/* its number is one of the 32 groups, and the lists stand behind the table of their addresses ($BBB518 puts it above $7E5A12). With an invented
 * address the original takes anything for a list, the stack, too. */
static bool has_group(void)
{
    u16 lists = W16(0x0B9A), group = OBJ_42(CurObject) - 1;
    return is_object(CurObject) && group < 32 && lists >= 0x5A12 && lists < 0x7A12 && W16(lists + group * 2) > lists;
}
NATIVE(0xB38201, group_watcher, OBJ, 0) { ASSUME(has_group()); call(0xBBBCA3); }
NATIVE(0xB381F2, group_watcher_test, OBJ, 0) { ASSUME(has_group()); if (TestObjects) call(0xBBBCA3); else call(0xBBBC8D); }

/* $B381EB: types $008, $238; $B38208: $0FC, $10C: an animation that ends itself */
NATIVE(0xB381EB, animates_5, OBJ, 0) { run_animation(); }
NATIVE(0xB38208, animates_6, OBJ, 0) { run_animation(); }

/* $B38268: type $100: the same, for OBJ_42 frames; 0 = until the animation ends it */
static void animates_for_a_time(void)
{
    this_object();
    run_animation();
    u16 self = this_object();
    if (OBJ_42(self) && --OBJ_42(self) == 0) remove_object();
}
NATIVE(0xB38268, animates_for_a_time, OBJ, 0) { animates_for_a_time(); }

/* $B3820F: type $0E0 (spawn number 0): lives while a Kong is invincible, hums, and lets the Kong change colour: two frames normal, two bright, and so on */
#define HumsInvincible W16(0x19AE)              /* counted, see update_loop_sounds() */
#define PaletteEffect  W16(0x091B)
static void invincibility(void)
{
    enum { BRIGHT = 0x0080 };
    Invincible = CurObject;
    HumsInvincible++;
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
    if (below(W16(ActiveKongState + 0x16), 0x10)) {         /* frames it still cannot be hurt */
        PaletteEffect &= ~BRIGHT;
        call(0xBB8C2C);                                     /* the Kong's palette again */
        free_object();
        Invincible = 0;
        return;
    }
    if (FrameCount & 1) return;
    if (FrameCount & 2) PaletteEffect |= BRIGHT; else PaletteEffect &= ~BRIGHT;
    call(0xBB8C2C);
}
NATIVE(0xB3820F, invincibility, OBJ, 0) { invincibility(); }

/* $B3A331: type $0C8: nothing at all; nothing makes it */
NATIVE(0xB3A331, does_nothing, OBJ, 0) { }

/* $B380EC: the humming sounds once more, for $B5D55B (area sound) */
NATIVE(0xB380EC, update_loop_sounds_far, RTL, 0) { update_loop_sounds(); }

/* ---- two types that nothing makes (docs/objects.md, "Never used") ---------------------------------------------------------------------------------------- */

/* $B39164: type $114. It follows the active Kong at the distance OBJ_44, OBJ_46 and looks where the Kong looks, but it does that to the object in Y,
 * and Y is not loaded: it is what the routine of the object before has left. Left as it is; no level, spawn number or script has this type. */
static void follows_kong(u16 thing)
{
    u16 kong = ActiveKong;
    OBJ_ATTR(thing) = (OBJ_ATTR(thing) & ~ATTR_FLIP_X) | (OBJ_ATTR(kong) & ATTR_FLIP_X);
    OBJ_X(thing) = OBJ_X(kong) + forward(kong, OBJ_44(thing));
    OBJ_Y(thing) = OBJ_Y(kong) + OBJ_46(thing);
    run_animation();                            /* of the object whose turn it is */
}
NATIVE(0xB39164, follows_kong, OBJ, 0)
{
    ASSUME(cpu.db == 0x7E || (cpu.db & 0x7F) < 0x40);       /* Y is used with the data bank: one that shows the low memory */
    ASSUME(cpu.y < 0x2000 - 0x48 && ActiveKong < 0x2000);   /* only followed as far as Y points into the low memory */
    follows_kong(cpu.y);
}

/* $B3BC12: type $0A8. It stays at the height of the active Kong and waits until the Kong stands (step 1), then for OBJ_50 frames (step 2), then moves by
 * its program along the ground line y = 0 and is what the camera follows. State 1 does nothing.
 * Bug of the original: at the end of step 2, while OBJ_46 is right of it, it calls $B3F266 again and again: that is the middle of an instruction of
 * another routine. Nothing makes this type (a script for it exists, docs/objects.md). */
#define CameraLeader W16(0x0AE8)                /* object that the camera follows (HoldingEnemy of the other areas) */
static void leads_camera(void)
{
    int step, state = state_table(&step);
    if (state == -1) return;
    u16 self = this_object(), kong = ActiveKong;
    ASSUME(state <= 1 && step <= 3);            /* the tables have 2 and 4 entries */
    if (state == 1) return;
    switch (step) {
    case 0: OBJ_STEP(self)++; break;
    case 1: if (!OBJ_GROUND_BELOW(kong)) OBJ_STEP(self)++; break;
    case 2:
        if (!negative(--OBJ_50(self))) break;
        OBJ_Y(self) = 0;
        run_movement();
        ASSUME(OBJ_46(self) >= OBJ_X(self));    /* otherwise the call into the middle of an instruction: not followed */
        OBJ_STEP(self)++;
        /* fall through */
    case 3:
        OBJ_Y(self) = 0;
        CameraLeader = self;
        run_movement();
        break;
    }
    OBJ_Y(self) = OBJ_Y(kong);
    OBJ_GROUND_BELOW(self) = OBJ_GROUND_BELOW(kong);
}
NATIVE(0xB3BC12, leads_camera, OBJ, 0) { leads_camera(); }
