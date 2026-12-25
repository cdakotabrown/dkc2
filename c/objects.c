/* The object system, $B38000-$B3BFFF: what runs around the objects in each frame, and the helpers their routines share. docs/objects.md
 * The loop itself ($B38007) stays the original's code: a Kong's routine can end the level and throw the stack away. */
#include "objects.h"

/* ---- sounds that last as long as somebody wants them ------------------------------------------------------ */
#define LoopEffect(channel)  W8(0x0619 + (channel))     /* effect that runs on each channel */
#define SoundQueue(i)        W16(0x0622 + (i))          /* 8 requests for the sound CPU, bit 15 = waiting */
#define SoundQueueEnd        W16(0x0634)

/* $B38158: starts or stops an effect on its channel, if that is a change. *settled is the original's carry: the effect is wanted, or the queue was
 * used or is full. Result 0 = put into the queue, 1 = nothing to do, else the request that blocks the queue. */
u16 set_loop_sound(u16 channel_and_effect, bool on, bool *settled)
{
    u8 effect = channel_and_effect & 0xFF, channel = channel_and_effect >> 8;
    *settled = true;
    if ((LoopEffect(channel) == effect) == on) { *settled = on; return 1; }
    if (!on) effect = 0;
    u16 at = (SoundQueueEnd + 2) & 0x0E;
    if (SoundQueue(at)) return SoundQueue(at);
    SoundQueue(at) = 0x8000 | channel << 8 | effect;
    SoundQueueEnd = at;
    LoopEffect(channel & 0x0F) = effect;
    return 0;
}
NATIVE(0xB38158, set_loop_sound, RTS, A | C) { bool settled; cpu.a = set_loop_sound(cpu.a, cpu.c, &settled); cpu.c = settled; }
NATIVE(0xB3814F, set_loop_sound_far, RTL, A | Y | C | N | Z) { native_set_loop_sound(); set_nz(cpu.a); }

/* $B380F0: after the objects have run. Each of them that hums or buzzes has counted itself; the first sound that is wanted wins. */
void update_loop_sounds(void)
{
    static const struct { u16 sound, count; } wish[4] = {{0x0450, 0x19AE}, {0x073D, 0x19AA}, {0x073F, 0x19AB}, {0x0452, 0x19AF}};
    bool settled = false;
    for (int i = 0; i < 4 && !settled; i++) set_loop_sound(wish[i].sound, W8(wish[i].count) != 0, &settled);
    if (!settled) set_loop_sound(LevelFlags & 0x8000 ? 0x0765 : 0x0668, W8(0x19AC) != 0, &settled);
    ASSUME(W16(0x0632) <= 14);                      /* place in the queue, always masked with 14 ($B5807B) */
    call(0xB5801E);                                     /* sends what is in the queue */
}
NATIVE(0xB380F0, update_loop_sounds, RTS, A) { update_loop_sounds(); }

/* ---- calls that objects have put off until all have run ---------------------------------------------------- */
#define DeferredEnd W16(0x09FC)                         /* bytes in use; entries of 5 bytes from $09FE: address (3), object (2) */

/* $B38342: the last one first */
void run_deferred_calls(void)
{
    while (DeferredEnd) {
        u16 at = DeferredEnd - 5;
        DeferredEnd = at;
        Tmp32 = W16(0x09FE + at);
        Tmp34 = W16(0x0A00 + at);
        CurObject = W16(0x0A01 + at);
        cpu.a = Tmp34; cpu.x = CurObject; cpu.y = at;
        u32 routine = W16(0x09FE + at) | (u32)W8(0x0A00 + at) << 16;
        /* the four that are ever put in: only $B3D46C writes the list, and it has four callers */
        ASSUME(routine == 0xB389D9 || routine == 0xB3D5AD || routine == 0xB3D72B || routine == 0xBEEE09);
        call(routine);
    }
}
NATIVE(0xB38342, run_deferred_calls, RTS, 0) { run_deferred_calls(); }

/* ---- the trail the second Kong walks in --------------------------------------------------------------------- */
#define TrailHead W16(0x099D)                           /* where the next step is written; 32 steps, as a byte offset */
#define TrailTail W16(0x099F)                           /* where the follower reads */

/* $B38280: writes down where the active Kong is, if they have moved */
void record_trail(void)
{
    if (!(GameFlags & 1)) {
        ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
        PlayerState = ActiveKongState;
        W16(0x0A2E) = W16(PlayerState);
        u16 kong = CurObject = active_kong();
        W16(0x0A30) = OBJ_XSPEED(kong);
        W16(0x0A32) = OBJ_XTARGET(kong);
        W16(0x0A34) = OBJ_GROUND_BELOW(kong);
        if (W16(0x0A2A) != OBJ_X(kong) || W16(0x0A2C) != OBJ_Y(kong) || (OBJ_CONTACT(kong) & 0x1010) || (GameFlags & 8)) {
            u16 at = TrailHead;
            ASSUME(at < 0x40);                          /* it is only ever set here and at the start of a level */
            W16(0x0A2A) = W16(0x1A532 + at) = OBJ_X(kong);
            W16(0x0A2C) = W16(0x1A572 + at) = OBJ_Y(kong);
            W16(0x1A5B2 + at) = OBJ_ATTR(kong) & ATTR_FLIP_X;
            Tmp32 = OBJ_CONTACT(kong) << 8;
            W16(0x1A5F2 + at) = W16(PlayerState);
            TrailHead = (at + 2) & 0x3F;
            if (TrailHead == TrailTail) TrailTail = (TrailTail + 2) & 0x3F;
        }
    }
    GameFlags &= ~0x0009;
}
NATIVE(0xB38280, record_trail, RTS, 0) { record_trail(); }

/* ---- the Kong ------------------------------------------------------------------------------------------------ */
/* $B38D10 */
u16 kong_state_flags(void)
{
    ASSUME(OBJ_STATE(active_kong()) < 0x100);              /* the Kongs have no steps in the high byte, and the table is as long as the list of states */
    return rom16(0xB896B7 + OBJ_STATE(ActiveKong) * 4);
}
NATIVE(0xB38D10, kong_state_flags, RTS, A | Y) { cpu.a = kong_state_flags(); }

/* $B3A3CD: C clear = there is no second Kong and the active one is dying or hurt (bit 0 of the state's flags: states $05 and $24) */
bool last_kong_is_beaten(void) { return !(GameFlags & 0x4000) && (kong_state_flags() & 1); }
NATIVE(0xB3A3CD, last_kong_is_beaten, RTS, C) { cpu.c = !last_kong_is_beaten(); }

/* $B3A3A3: C clear = the object touches the floor that moves */
bool on_moving_floor(void) { return !(FloorY & 0x8000) && (OBJ_GROUND(this_object()) & 0x0100); }
NATIVE(0xB3A3A3, on_moving_floor, RTS, C | X | Y) { cpu.c = !on_moving_floor(); if (!(FloorY & 0x8000)) cpu.x = CurObject; }

/* $B3A3B4: 15 colours are to be sent in the next vblank (upload_next_palette(), area scene). The entry of the queue: their address, then the bank and, in the
 * high byte, the number of the first colour. Only bank $BE calls it (the switch barrel and the lights of the race); it does not count a user of a palette
 * as queue_palette() of the loader does. */
#define SendQueueWrite W16(0x00F1)              /* 0-15 */
#define SEND_QUEUE(i)  W16(0x0B24 + (i))
static void send_colors(u16 address, u16 bank_and_first)
{
    ASSUME(SendQueueWrite < 16);                /* always counted & 15 */
    u16 entry = SendQueueWrite * 4;
    SEND_QUEUE(entry) = address;
    SEND_QUEUE(entry + 2) = bank_and_first;
    SendQueueWrite = (SendQueueWrite + 1) & 15;
    W16(0x005E) = bank_and_first;               /* scratch */
}
NATIVE(0xB3A3B4, send_colors, RTL, 0)
{
    ASSUME(cpu.db == 0x7E || (cpu.db & 0x7F) < 0x40);       /* the queue is written through the data bank: one that shows the low memory */
    send_colors(cpu.x, cpu.a);
}

/* $B3A604: makes the active Kong do something, thrown back from the one who touched. Y = speed. C = refused. */
static bool push_back(u16 action, u16 speed)
{
    if (action != KongAction && !ask_kong_action(action)) return false;
    KongActionValue = forward(other_object(OtherObject), speed);
    return true;
}
void push_kong(u16 action, u16 speed) { push_back(action, speed); }
NATIVE(0xB3A604, push_kong, RTS, C | X) { cpu.c = !push_back(cpu.a, cpu.y); }
NATIVE(0xB3A600, push_kong_far, RTL, C | X) { native_push_kong(); }

/* ---- places, pieces, sounds ----------------------------------------------------------------------------------- */
/* $B3A338: the middle of where the two boxes overlap, boxes in $D9-$DF and $E1-$E7 (x1, y1, x2, y2) */
void effect_place(void)
{
    /* The original adds with the carry of its comparison: clear in both cases. A half is always rounded down, and the 17th bit is lost. */
    EffectX = (u16)(W16(0xD9) < W16(0xE1) ? W16(0xDD) + W16(0xE1) : W16(0xD9) + W16(0xE5)) >> 1;
    EffectY = (u16)(W16(0xDB) < W16(0xE3) ? W16(0xDF) + W16(0xE3) : W16(0xDB) + W16(0xE7)) >> 1;
}
NATIVE(0xB3A338, effect_place, RTS, 0) { effect_place(); }
NATIVE(0xB3A334, effect_place_far, RTL, 0) { effect_place(); }

/* $B39764: a barrel bursts: a cloud and four pieces; the other entries leave some out. The carry is that of the last piece (set = there was no room for it):
 * $B3D42C hands it on to its caller through remove_object() */
void break_small_pieces(void)  { spawn_shared(0x64); spawn_shared(0x66); }
void break_barrel_pieces(void) { spawn_shared(0x60); spawn_shared(0x62); break_small_pieces(); }
void break_barrel(void)        { spawn(0x4A); break_barrel_pieces(); }
NATIVE(0xB39779, break_small_pieces, RTS, C) { break_small_pieces(); }
NATIVE(0xB3976B, break_barrel_pieces, RTS, C) { break_barrel_pieces(); }
NATIVE(0xB39760, break_barrel_pieces_far, RTL, C) { break_barrel_pieces(); }
NATIVE(0xB39764, break_barrel, RTS, C) { break_barrel(); }
NATIVE(0xB3975C, break_barrel_far, RTL, C) { break_barrel(); }

/* $B3A400: X and Y stay */
void sound_if_near(u16 channel_and_effect)
{
    if (!is_away()) play_sound(channel_and_effect);
}
/* A and carry: carry set = too far away, no sound */
NATIVE(0xB3A400, sound_if_near, RTS, A | X | Y | C)
{
    u16 a = cpu.a, x = cpu.x, y = cpu.y;
    if (is_away()) cpu.a = a; else play_sound(a);
    cpu.x = x; cpu.y = y;
}
NATIVE(0xB3A3FC, sound_if_near_far, RTL, A | X | Y | C) { native_sound_if_near(); }

/* ---- movement --------------------------------------------------------------------------------------------------- */
/* $B39ECC, and once more at $B39EF8 */
void fall(u16 object)
{
    u16 speed = OBJ_YSPEED(object) + constant(CONST_GRAVITY);
    if (!(speed & 0x8000) && speed >= constant(CONST_FALL_MAX)) speed = constant(CONST_FALL_MAX);
    OBJ_YSPEED(object) = speed;
}
NATIVE(0xB39ECC, fall, RTS, X) { fall(this_object()); cpu.x = CurObject; }
NATIVE(0xB39EC8, fall_far, RTL, X) { native_fall(); }
NATIVE(0xB39EF8, fall_2, RTS, X) { native_fall(); }

/* $B39EBE, and once more at $B39EEE */
void turn_by_constant(void) { turn_xspeed(constant(CONST_TURN)); }
NATIVE(0xB39EBE, turn_by_constant, RTS, 0) { turn_by_constant(); }
NATIVE(0xB39EBA, turn_by_constant_far, RTL, 0) { turn_by_constant(); }
NATIVE(0xB39EEE, turn_by_constant_2, RTS, 0) { turn_by_constant(); }

/* $17B2: the routine in bank $B5 that knows what is solid in this level. It comes from the table $B5BC00, one for each of the 21 layouts, and is changed
 * for two stages at $BB9345 and $BB9352. With another value the original jumps into the middle of something. */
bool knows_terrain(void)
{
    if (W16(0x17B2) == 0xC397) return true;             /* layout 16, rooms without a map: always the same ground, nothing is read */
    /* The map is read through [$98]: $7F0000 ($BB94A7) or $7F1000 ($BB92F5), or a map in ROM (banks $E3-$E5, table $B5BAEF); $7FF800 ($BB9A26) is set back in the
     * same routine. Anything else can reach over the end of bank $7F into $80:01xx, the stack, and there the original reads its own return addresses */
    u8 bank = W8(0x9A);
    if (!(bank == 0x7F && (W16(0x98) == 0 || W16(0x98) == 0x1000)) && !(bank >= 0xE3 && bank <= 0xE5)) return false;
    u16 routine = W16(0x17B2);
    for (int layout = 0; layout < 21; layout++) if (routine == rom16(0xB5BC00 + 2 * layout)) return true;
    return routine == 0xC60B || routine == 0xC3F4;
}

/* OBJ_ANIM_ROUTINE is set by command $84 of an animation's script ($B9D1B5) and by five animation routines (lda #address, sta $3E,x), and cleared when an
 * animation starts. So it is 0, a word behind a byte $84 in bank $F9, or one of those five. With any other value the original jumps into the middle of
 * something in bank $B9, and what happens hangs on left-over registers. The list is made from the scripts once and never changes; the five stand here by
 * address, because the program has the original's code only translated (docs/assets.md). */
bool is_animation_routine(u16 routine)
{
    static u8 known[0x2000];
    if (!known[0]) {
        for (u32 at = 0xF90000; at < 0xF9CFFE; at++)                    /* the scripts end at $F9CFFF, the code of bank $B9 begins there */
            if (rom8(at) == 0x84) { u16 v = rom16(at + 1); known[v >> 3] |= 1 << (v & 7); }
        static const u16 five[] = { 0xE705, 0xE7D9, 0xEA1A, 0xEAAF, 0xEC4A };       /* set at $B9E6FD, $B9E7D1, $B9EA0E, $B9EAA9, $B9EC44 */
        for (int i = 0; i < 5; i++) known[five[i] >> 3] |= 1 << (five[i] & 7);
        known[0] |= 1;                                  /* 0 = none */
    }
    return known[routine >> 3] >> (routine & 7) & 1;
}

/* $B3B8CB: below the surface everything moves at half speed: the animation, too */
void animate_in_water(void)
{
    u16 self = this_object();
    if ((WaterY & 0x8000) || (u16)(WaterY + 0x10) >= OBJ_Y(self)) { run_animation(); return; }
    u16 slow = OBJ_ANIM_SPEED(self) >>= 1;
    run_animation();
    cpu.c = slow > OBJ_ANIM_SPEED(self);                                /* some callers hand this carry on */
    if (OBJ_ANIM_SPEED(self) == slow) OBJ_ANIM_SPEED(self) <<= 1;       /* unless a new animation has set its own */
}
NATIVE(0xB3B8CB, animate_in_water, RTS, X | C) { animate_in_water(); cpu.x = CurObject; }

/* $B3A364 */
NATIVE(0xB3A364, was_struck_near, RTS, A | X | Y | C) { u16 mask = cpu.a; ASSUME(is_object(CurObject)); cpu.c = was_struck(mask); }

/* $B3A3EB: true = far away, removed, and it does not come back */
bool forget_if_away(void)
{
    if (!is_away()) return false;
    forget_place();
    remove_object();
    return true;
}
NATIVE(0xB3A3EB, forget_if_away, RTS, C) { ASSUME(is_object(CurObject)); cpu.c = forget_if_away(); }

/* ---- the end of an enemy ------------------------------------------------------------------------------------------ */
/* $B3A627: it does not come back, falls in front of everything, and touches nothing any more */
void start_defeat(u16 animation)
{
    start_animation(animation);
    W16(0x19BA)++;
    forget_place();
    u16 self = this_object();
    OBJ_PLACE(self) = 0;
    OBJ_RANGE(self) = 0x0F;
    if (!(LevelFlags & 0x0400)) OBJ_ATTR(self) |= ATTR_PRIORITY;
    OBJ_LAYER(self) = 0xF4;
    OBJ_COLLIDES(self) = 0;
}
NATIVE(0xB3A627, start_defeat, RTS, X | Y) { start_defeat(cpu.a); cpu.x = CurObject; }
NATIVE(0xB3A623, start_defeat_far, RTL, X | Y) { native_start_defeat(); }

/* ---- the general form of a type's routine --------------------------------------------------------------------------- */
/* $B3D249: general states (bit 7 of the state): the object follows a movement program until something ends it; then it is given back what was
 * kept in the other object it came with, and goes on in its own state. true = the frame is done. Where the game uses this is open. */
static bool general_state(u16 self)
{
    u16 end = OBJ_ANIM_FLAGS(self) & 0x7F;
    ASSUME(end < 3);                                    /* the table has three entries */
    bool ended = false;
    if (end == 2 && OBJ_MESSAGE(self)) ended = true;                        /* 2: it was told something, or as 1 */
    else if (end) { load_hit_box(); ended = touches_player(0x10); }         /* 1: it touches a Kong */
    if (!ended) {
        u16 v = W16(self + 0x51), program = v & 0xFF00;                     /* high byte: OBJ_MOVEMENT's low byte */
        if (v & 0x8000) return true;
        if ((program >= 0x1300 && program < 0x1601) || (program >= 0x2600 && program < 0x2701)) {
            run_movement();
            u16 flags = OBJ_ANIM_FLAGS(CurObject);                          /* $B3D2EC */
            run_animation();
            OBJ_ANIM_FLAGS(CurObject) = flags;
            bool away = is_away();
            u16 time = OBJ_AWAY_TIME(CurObject);
            if (!away) { W8(CurObject + 0x5B) = time & 0xFF; return true; }
            if (time >= 0x0100) { W8(CurObject + 0x5B) = (time - 0x0100) >> 8; return true; }
        }
    }
    OBJ_STATE(self) &= 0xFF7F;
    u16 kept = OBJ_PLACE(self);
    ASSUME(is_object(kept));                            /* in a general state OBJ_PLACE is the other object, not a place in the level */
    OBJ_X_FRACTION(self) = OBJ_0C(kept);
    OBJ_XSPEED(self) = OBJ_GROUND_BELOW(kept);
    OBJ_Y_FRACTION(self) = OBJ_ANIM_FLAGS(kept);
    OBJ_YSPEED(self) = OBJ_PARAMETER(kept);
    OBJ_MOVEMENT(self) = ((u16)(OBJ_VISIBLE(kept) << 8 | OBJ_VISIBLE(kept) >> 8) | OBJ_MOVEMENT(self)) & 0xFF7F;
    OBJ_PLACE(self) = 0;
    OBJ_AWAY_TIME(self) = 0;
    OBJ_CONTACT(kept) = 0;
    return false;
}

/* $B3A369: jsr with the table of states behind it; a type's state routine starts with Y = object, A = step * 2, DB = $B3.
 * -1: it was a general state, and the frame is done. */
int state_table(int *step)
{
    u16 self = this_object();
    cpu.db = 0xB3;
    do {
        Constants = OBJ_CONSTANTS(self);
        if (!(OBJ_STATE(self) & 0x80)) { *step = OBJ_STATE(self) >> 8; return OBJ_STATE(self) & 0x7F; }
    } while (!general_state(self));
    return -1;
}
