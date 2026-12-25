/* What the scripts of the Kongs' animations call, $B9D5F3-$B9E401. X = the Kong being run, CurState its block. docs/anim.md has the list by animation.
 * A Kong's code (area player) starts an animation, and the animation says when the movement is over and which state comes then. */
#include "anim.h"

/* Those that are called in each frame ($84) end with the A of the original: after the animation the Kong's routine goes on with set_kong_box(), and that looks at A
 * ($BCFAF5, a bug of the original, docs/loader.md). They have an A in their NATIVE line. A begin_..._animation() sets it, too. */
static void animation_speed(u16 self, u16 speed) { OBJ_ANIM_SPEED(self) = cpu.a = speed; }

static bool is_partner(u16 self) { return self == OtherKong; }
static bool has_partner_on_shoulders(void) { return Carried == OtherKong; }
static bool runs(void) { return S_FLAGS(kong_block()) & 4; }
static bool touches_ground(u16 self) { return OBJ_CONTACT(self) & (TOUCH_GROUND | TOUCH_OBJECT); }
static u16  speed_across(u16 self) { return absolute(OBJ_XSPEED(self)); }
static u16  at_least(u16 v, u16 least) { return v < least ? least : v; }
static u16  at_least_signed(u16 v, u16 least) { return below(v, least) ? least : v; }
static u16  times_1_5(u16 v) { return (v >> 1) + v; }
static void stop_across(u16 self) { OBJ_XSPEED(self) = 0; OBJ_XTARGET(self) = 0; }

/* ---- answers for C_IF: carry set = go to the other place ---- */
NATIVE(0xB9D5F3, kanim_not_last_fight, RTS, C) { script_object(); cpu.c = LevelKind != 3; }
#define BonusRoom  W16(0x052D)
NATIVE(0xB9D600, kanim_no_bonus_won, RTS, C) { script_object(); cpu.c = !(LevelKind == 2 || (LevelKind == 1 && BonusRoom)); }
NATIVE(0xB9D618, kanim_world_flag_40, RTS, C) { script_object(); cpu.c = !(WorldFlags & 0x40); }
NATIVE(0xB9D625, kanim_on_foot, RTS, C) { script_object(); cpu.c = Mount == 0; }
NATIVE(0xB9D62F, kanim_is_diddy, RTS, C) { script_object(); cpu.c = ActiveKongIndex == 0; }
NATIVE(0xB9D639, kanim_active_wants_to_stand, RTS, C) { script_object(); cpu.c = !OBJ_XTARGET(active_kong()); }

/* Y is held, for 21 frames or more */
static bool holds_y_long(void)
{
    u16 block = kong_block();
    return S_HELD(block) & 0x4000 && !below(FrameCounter - S_Y_PRESSED(block), 0x15);
}
NATIVE(0xB9D658, kanim_holds_y_long, RTS, C) { script_object(); cpu.c = holds_y_long(); }

NATIVE(0xB9D674, kanim_touches_ground, RTS, C) { cpu.c = touches_ground(script_object()); }
NATIVE(0xB9D6A5, kanim_in_the_air, RTS, C) { cpu.c = !touches_ground(script_object()); }
#define StandsOn  W16(0x19C4)           /* the thing of area objects2 that lifts the Kongs ($B3D9DC) */
NATIVE(0xB9D67F, kanim_lift_is_still, RTS, C) { script_object(); cpu.c = !OBJ_46(other_object(StandsOn)); }
NATIVE(0xB9D6B0, kanim_falls, RTS, C) { cpu.c = !negative(OBJ_YSPEED(script_object())); }
NATIVE(0xB9D6BA, kanim_goes_on, RTS, C) { u16 self = script_object(); cpu.c = OBJ_XTARGET(self) || (speed_across(self) & 0xFFC0); }
NATIVE(0xB9D6D1, kanim_block_0C_even, RTS, C) { script_object(); cpu.c = !(W16(kong_block() + 0x0C) & 1); }
NATIVE(0xB9D6DF, kanim_faster_than_200, RTS, C) { cpu.c = !below(speed_across(script_object()), 0x0201); }
NATIVE(0xB9D6F2, kanim_faster_than_C0, RTS, C) { cpu.c = !below(speed_across(script_object()), 0x00C0); }

/* ---- a movement is over: on the ground --------------------------------------------------------------------------------------------------------- */
/* $B9E128: compares where a Kong wants to go with how it goes. The original's results are twice as large: offsets into its tables */
enum { STANDS = 0, SLIDES_OUT = 1 /* no button */, STARTS = 2 /* from standing */, SLOWS_DOWN = 3, SPEEDS_UP = 4, AT_SPEED = 5 };
static int movement_kind(u16 self)
{
    u16 target = OBJ_XTARGET(self), speed = OBJ_XSPEED(self);
    if (!target) return speed ? SLIDES_OUT : STANDS;
    if (!speed) return STARTS;
    Tmp32 = absolute(speed);
    if (absolute(target) == Tmp32) return AT_SPEED;
    return absolute(target) > Tmp32 ? SPEEDS_UP : SLOWS_DOWN;
}
NATIVE(0xB9E128, movement_kind, RTS, A | X | Z | N) { ASSUME(cpu.x == CurObject); set_nz(cpu.a = 2 * movement_kind(this_object())); }

/* $B9E0F3: the speed without its lowest bits: 0 = slower than 1/8 pixel per frame */
static u16 rough_speed(u16 self) { return speed_across(self) & 0xFFE0; }
NATIVE(0xB9E0F3, rough_speed, RTS, A | X | Z) { cpu.a = rough_speed(this_object()); cpu.z = !cpu.a; cpu.x = CurObject; }

/* the state for a Kong on an animal that is on the ground */
static u16 ride_state(void) { return MountType == MOUNT_SQUAWKS ? STATE_SQUAWKS : MountType == MOUNT_ENGUARDE ? STATE_ENGUARDE : STATE_RIDE_WALK; }
/* ... and for one with something in the hands, or with the other Kong on the shoulders */
static void set_carrier(u16 self, u16 state, u16 animation, u16 team_state, u16 team_animation)
{
    bool team = has_partner_on_shoulders();
    OBJ_STATE(self) = team ? team_state : state;
    begin_kong_animation(team ? team_animation : animation);
}

/* $B9D705 (stand), $B9D76D (walk), $B9D7E6 (run) */
void kong_goes_on(u16 self, enum Gait gait)
{
    static const u8 on_foot[] = {0x01, 0x03, 0x04}, carries[] = {0x10, 0x11, 0x11}, team[] = {0x1D, 0x1F, 0x1F}, rides[] = {0x5E, 0x68, 0x68};
    bool walks_in = negative(GameFlags);                                    /* the walk into the level: goes on with it */
    if (is_partner(self)) {
        if (gait != STAND) OBJ_STATE(self) = gait == WALK && walks_in ? STATE_WALK_IN_2 : STATE_FOLLOW;
    } else if (Carried) {
        set_carrier(self, STATE_CARRY, carries[gait], STATE_TEAM_WALK, team[gait]);
        return;
    } else if (MountType) {
        OBJ_STATE(self) = ride_state();
        begin_ride_animation(rides[gait]);
        return;
    } else {
        OBJ_STATE(self) = walks_in ? STATE_WALK_IN : STATE_WALK;
    }
    begin_kong_animation(on_foot[gait]);
}
NATIVE(0xB9D705, kanim_stand, RTS, A) { kong_goes_on(this_object(), STAND); }

static void walk_or_run(u16 self) { kong_goes_on(self, runs() ? RUN : WALK); }

/* $B9DFE5: what fits the speed and the buttons */
static void go_on_as_it_moves(u16 self)
{
    if (is_partner(self) || movement_kind(self) == STANDS) kong_goes_on(self, STAND);
    else walk_or_run(self);
}
NATIVE(0xB9DFE5, kanim_go_on_as_it_moves, RTS, A) { go_on_as_it_moves(this_object()); }
static void normal_fall_again(void) { call(0xB8CEB6); }                     /* the largest falling speed */
static void landed(u16 self) { normal_fall_again(); go_on_as_it_moves(self); }
NATIVE(0xB9DFE1, kanim_landed, RTS, A) { landed(this_object()); }

/* $B9DFD3: or falls, if there is no ground any more */
static void go_on_or_fall(u16 self)
{
    if (OBJ_CONTACT(self) & TOUCH_GROUND) go_on_as_it_moves(self);
    else { cpu.x = self; call(0xB8B9B4); }
}
NATIVE(0xB9DFD3, kanim_go_on_or_fall, RTS, A) { go_on_or_fall(this_object()); }
NATIVE(0xB9DFCF, go_on_or_fall_far, RTL, A | X) { go_on_or_fall(this_object()); cpu.x = CurObject; }

/* ---- turning ---- */
NATIVE(0xB9E019, kanim_turn_round, RTS, A | X | C) { u16 self = script_object(); turn_round(self); cpu.a = OBJ_ATTR(self); }
NATIVE(0xB9E013, kanim_turn_round_active, RTS, 0) { u16 self = script_object(); if (!is_partner(self)) turn_round(self); }

/* $B9E021: another way than it looks: the animation for turning. The snake has none, it is simply mirrored */
static bool turn_if_needed(u16 self)
{
    if (!goes_backwards(self)) { cpu.a = 0; return false; }
    if (Carried) begin_kong_animation(has_partner_on_shoulders() ? 0x1E : 0x12);
    else if (!MountType) begin_kong_animation(0x02);
    else if (MountType == MOUNT_RATTLY) { turn_round(self); cpu.a = OBJ_ATTR(self); }
    else begin_ride_animation(0x63);
    return true;
}
NATIVE(0xB9E021, kanim_turn_if_needed, RTS, C | A | X) { cpu.c = turn_if_needed(this_object()); cpu.x = CurObject; }
NATIVE(0xB9E06C, kanim_turn_if_needed_2, RTS, A) { turn_if_needed(this_object()); }
/* $B9E06F: ... quickly */
static void turn_quickly(u16 self) { if (turn_if_needed(self)) animation_speed(CurObject, 0x0180); }
NATIVE(0xB9E06F, kanim_turn_quickly, RTS, 0) { turn_quickly(this_object()); }

/* ---- standing, walking and running go over into each other ---- */
/* $B9E0A8: from standing */
static void leave_standing(u16 self) { int kind = movement_kind(self); cpu.a = 2 * kind; if (kind >= STARTS) walk_or_run(self); }     /* the original looks first whether it is the partner and GameFlags has $C000, but overwrites what it has read: always true */
NATIVE(0xB9E0A8, kanim_leave_standing, RTS, A) { leave_standing(this_object()); }

/* $B9E0E0: from walking */
static bool has_stopped(u16 self) { int kind = movement_kind(self); return kind == STANDS || (kind == SLIDES_OUT && !rough_speed(self)); }
NATIVE(0xB9E0E0, kanim_stop_walking, RTS, 0) { u16 self = script_object(); if (has_stopped(self)) kong_goes_on(self, STAND); }

/* $B9E07A: from running */
static void leave_running(u16 self)
{
    Scratch5E = S_FLAGS(kong_block()) & 4;
    if (has_stopped(self)) kong_goes_on(self, STAND);
    else if (OBJ_XTARGET(self) && !Scratch5E) kong_goes_on(self, WALK);
}
NATIVE(0xB9E07A, kanim_leave_running, RTS, 0) { leave_running(script_object()); }

/* $B9E101: in each frame of walking */
static void walk_to_run(u16 self)
{
    if (turn_if_needed(self)) return;
    int kind = movement_kind(self);
    cpu.a = kind < STARTS ? 2 * kind : 0;
    if (kind >= STARTS && runs()) kong_goes_on(self, RUN);
}
NATIVE(0xB9E101, kanim_walk_to_run, RTS, A) { walk_to_run(script_object()); }

/* ---- how fast the pictures go: with the feet ---- */
/* $B9DA30: running */
static void run_speed(u16 self)
{
    turn_quickly(self);
    self = CurObject;
    Scratch5E = speed_across(self) >> 2;
    animation_speed(self, at_least(times_1_5(Scratch5E), NORMAL_SPEED));
}
NATIVE(0xB9DA30, kanim_run_speed, RTS, A) { run_speed(this_object()); }

static void step_speed(u16 self, u16 least) { animation_speed(self, at_least(speed_across(self), least)); }
NATIVE(0xB9DB9B, kanim_ride_speed, RTS, A) { u16 self = script_object(); step_speed(self, 0x0140); turn_if_needed(self); }
NATIVE(0xB9DC7D, kanim_ride_speed_2, RTS, A) { u16 self = script_object(); step_speed(self, 0x0140); turn_if_needed(self); }
NATIVE(0xB9DCB5, kanim_carrying_speed, RTS, A) { u16 self = script_object(); step_speed(self, 0x00E0); walk_to_run(self); }
NATIVE(0xB9DCCA, kanim_carrying_run_speed, RTS, A) { turn_quickly(this_object()); step_speed(CurObject, 0x0140); }
NATIVE(0xB9DCE2, kanim_normal_speed, RTS, 0) { OBJ_ANIM_SPEED(script_object()) = NORMAL_SPEED; }
/* $B9DCFE: with the partner on the shoulders */
static void team_speed(u16 self)
{
    Tmp32 = speed_across(self);
    animation_speed(self, at_least_signed(times_1_5(Tmp32), 0x0140));
    turn_if_needed(self);
}
NATIVE(0xB9DCFE, kanim_team_speed, RTS, A) { team_speed(script_object()); }

/* $B9DB88: comes down to normal, after a quick start */
static void slow_down(u16 self) { animation_speed(self, at_least_signed(OBJ_ANIM_SPEED(self) - 0x10, NORMAL_SPEED)); }
NATIVE(0xB9DB88, kanim_slow_down, RTS, X) { slow_down(this_object()); cpu.x = CurObject; }
/* $B9DB6C: swimming */
static void swim(u16 self)
{
    if (is_partner(self)) return;
    slow_down(self);
    cpu.a = 0;
    if (goes_backwards(self)) begin_kong_animation(0x44);
}
NATIVE(0xB9DB6C, kanim_swim, RTS, A) { swim(script_object()); }
NATIVE(0xB9DB64, kanim_swim_again, RTS, 0) { script_object(); begin_kong_animation(0x43); }

/* ---- near the ground a fall goes on faster ---- */
static void hurry_near_ground(u16 self, bool below_too)
{
    cpu.a = OBJ_0C(self);
    if (negative(OBJ_0C(self))) return;
    u16 height = cpu.a = OBJ_0C(self) - OBJ_Y(self);
    if (negative(height)) { if (below_too) animation_speed(self, 0x0300); }
    else if (below(height, 0x10)) animation_speed(self, 0x0200);
}
NATIVE(0xB9DBB0, kanim_hurry_near_ground, RTS, A) { hurry_near_ground(script_object(), false); }
NATIVE(0xB9DECC, kanim_hurry_to_ground, RTS, A) { hurry_near_ground(script_object(), true); }
NATIVE(0xB9DEC1, kanim_hurry_when_falling, RTS, A) { u16 self = script_object(); cpu.a = OBJ_YSPEED(self); if (!negative(cpu.a)) animation_speed(self, 0x0200); }

/* ---- landing and jumping ----------------------------------------------------------------------------------------------------------------------- */
/* $B9DD3A: out of the roll: to the ground, or falling, but only when Y is let go */
static void end_air_roll(u16 self)
{
    if (touches_ground(self)) { landed(self); return; }
    if ((cpu.a = S_HELD(kong_block()) & 0x4000)) return;
    OBJ_STATE(self) = STATE_FALL;
    normal_fall_again();
    begin_kong_animation(0x07);
}
NATIVE(0xB9DD3A, kanim_end_air_roll, RTS, A) { end_air_roll(script_object()); }

/* $B9DE43: the end of a roll. It goes on running if Y has been held since the roll began and a direction is held */
static bool rolls_into_run(u16 self)
{
    if (OBJ_STATE(self) == STATE_ROLL_HIT) return true;
    u16 block = CurState;
    if (OBJ_STATE(self) != STATE_ROLL) return false;
    kong_block();
    return S_HELD(block) & 0x4000 && S_ROLL_START(block) == S_Y_PRESSED(block) && OBJ_XTARGET(self);
}
static void end_roll(u16 self, u16 keep_flags)
{
    if (rolls_into_run(self)) { go_on_as_it_moves(self); return; }
    stop_across(self);
    OBJ_STATE(self) = STATE_04;
    OBJ_ANIM_FLAGS(self) &= keep_flags;
}
NATIVE(0xB9DE43, kanim_end_roll, RTS, 0) { end_roll(script_object(), 0xB7FF); }      /* rolling into things does not beat them any more */
NATIVE(0xB9DE7C, kanim_end_roll_2, RTS, 0) { end_roll(script_object(), 0xFFFF); }
NATIVE(0xB9DEAE, kanim_roll_speed, RTS, 0) { u16 self = script_object(); OBJ_XTARGET(self) = forward(self, S_ROLL_VX(kong_block())); }

/* $B9DFB6: the speed of a jump, for the Kong or for its animal */
static void jump_speed(u16 self) { OBJ_YSPEED(self) = constant(MountType ? (u16)(MountType - 0x0C) >> 1 : KC_JUMP); }
/* the constants of a Kong or animal: bank $FF, chosen by $B88092 */
static void has_constants(void) { ASSUME((ConstantsBank & 0xFF) == 0xFF && (!MountType || (MountType >= MOUNT_SQUITTER && MountType <= MOUNT_ENGUARDE && MountType % 4 == 0))); }
NATIVE(0xB9DFB6, kanim_jump_speed, RTS, X) { has_constants(); jump_speed(this_object()); cpu.x = CurObject; }
NATIVE(0xB9DFB2, jump_speed_far, RTL, X) { has_constants(); jump_speed(this_object()); cpu.x = CurObject; }

/* $B9DF51: the Kong leaves the ground, after the pictures of the start */
static void jump(u16 self)
{
    if (Carried) {
        if (!has_partner_on_shoulders() && ActiveKongIndex) CarryLayer = 1;     /* Dixie carries on her head, in front */
        OBJ_YSPEED(self) = constant(KC_JUMP);
        set_carrier(self, STATE_CARRY_JUMP, 0x16, STATE_TEAM_JUMP, 0x22);
        return;
    }
    jump_speed(self);
    OBJ_STATE(self) = MountType ? STATE_RIDE_JUMP : STATE_JUMP;
    if (MountType) begin_ride_animation(0x72); else begin_kong_animation(0x06);
}
NATIVE(0xB9DF51, kanim_jump, RTS, 0) { has_constants(); jump(script_object()); }

/* $B9DEEF: back on the ground: the pictures of the landing, quicker for one who runs */
static void ride_ends_too(void);
static void land(u16 self)
{
    if (Carried) { set_carrier(self, STATE_CARRY, 0x18, STATE_TEAM_WALK, 0x24); return; }
    if (MountType) {
        if (OBJ_STATE(self) == STATE_RIDE_THROWN) { begin_ride_animation(0x68); ride_ends_too(); return; }
        OBJ_STATE(self) = STATE_RIDE_WALK;
        begin_ride_animation(0x7C);
        return;
    }
    OBJ_STATE(self) = STATE_WALK;
    begin_kong_animation(0x08);
    if (runs()) OBJ_ANIM_SPEED(CurObject) = 0x0200;
}
NATIVE(0xB9DEEF, kanim_land, RTS, 0) { land(script_object()); }

/* $B9D853 */
static void fall_if_active(u16 self) { if (!is_partner(self)) { cpu.x = self; call(0xB8B9B8); } }
NATIVE(0xB9D853, kanim_fall_if_active, RTS, 0) { fall_if_active(script_object()); }

/* ---- small steps ------------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB9D891, kanim_stop, RTS, A) { stop_across(script_object()); }
NATIVE(0xB9DBC5, kanim_stop_at_once, RTS, A) { OBJ_XSPEED(script_object()) = 0; }
NATIVE(0xB9DEBE, kanim_stop_at_once_2, RTS, 0) { OBJ_XSPEED(script_object()) = 0; }
NATIVE(0xB9D888, kanim_set_42, RTS, 0) { OBJ_42(script_object()) = 1; }
NATIVE(0xB9D88E, kanim_clear_42, RTS, 0) { OBJ_42(script_object()) = 0; }
NATIVE(0xB9DA5B, kanim_nothing, RTS, 0) { script_object(); }
NATIVE(0xB9DA80, kanim_nothing_2, RTS, 0) { script_object(); }
NATIVE(0xB9DC92, kanim_nothing_3, RTS, 0) { script_object(); }
NATIVE(0xB9DC93, kanim_nothing_4, RTS, 0) { script_object(); }
NATIVE(0xB9DEE7, kanim_start_0D, RTS, 0) { script_object(); begin_kong_animation(0x0D); }
NATIVE(0xB9DAAF, kanim_start_2C, RTS, 0) { script_object(); begin_kong_animation(0x2C); }
NATIVE(0xB9DCE8, kanim_partner_starts_27, RTS, 0) { script_object(); begin_other_kong_animation(0x27); }
NATIVE(0xB9DBF9, kanim_ride_stands, RTS, 0) { script_object(); begin_ride_animation(0x5E); }
NATIVE(0xB9E2F5, kanim_ride_stands_2, RTS, 0) { script_object(); begin_ride_animation(0x5E); }
NATIVE(0xB9DC01, kanim_look_where_it_goes, RTS, 0) { look_where_it_goes(script_object()); }

/* ---- what is carried --------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB9DC94, kanim_drop, RTS, 0) { script_object(); Carried = 0; }
NATIVE(0xB9DCF0, kanim_carry_in_front, RTS, 0) { script_object(); CarryLayer = 1; }
NATIVE(0xB9DD1A, kanim_carry_in_front_2, RTS, 0) { script_object(); CarryLayer = 1; }
NATIVE(0xB9DCF7, kanim_carry_behind, RTS, 0) { script_object(); CarryLayer = 0xFFFF; }
/* takes something out of nowhere */
static void take_new(u16 script) { if (!Carried && spawn(script)) Carried = NewObject; }
NATIVE(0xB9D86B, kanim_take_new_4, RTS, 0) { script_object(); take_new(0x04); }
NATIVE(0xB9DC98, kanim_take_new_6, RTS, 0) { script_object(); take_new(0x06); }

/* $B9D896, $B9D8AA */
static void let_go(u16 object) { carried_thing_is_gone(object); Carried = 0; }
static void put_away(void)
{
    u16 object = other_object(Carried);
    if (object) OBJ_MESSAGE(object) = MSG_CARRY;
    let_go(object);                                                         /* even with nothing in the hands: harmless */
}
NATIVE(0xB9D896, kanim_put_away, RTS, 0) { script_object(); put_away(); }
static void picked_up(u16 self) { if (Carried) { OBJ_MESSAGE(other_object(Carried)) = MSG_CARRY_2; OBJ_STATE(self) = STATE_0F; } }
NATIVE(0xB9D8AA, kanim_picked_up, RTS, 0) { picked_up(script_object()); }

/* The Kong's constants for throwing: speed across and up. "High" = up is held */
enum { THROW = 0x34, THROW_HIGH = 0x38, TEAM_THROW = 0x3C, TEAM_THROW_HIGH = 0x40 };
static bool holds_up(void) { return S_HELD(kong_block()) & 0x0800; }
static void throw_with(u16 self, u16 object, u16 constants)
{
    OBJ_XSPEED(object) = forward(self, constant(constants));
    OBJ_YSPEED(object) = constant(constants + 2);
    OBJ_CONTACT(object) = 0;
    let_go(object);
}

/* $B9D8BC: throws the other Kong. Thrown high, it can be steered and hits what it meets */
static void throw_partner(u16 self)
{
    u16 partner = other_object(Carried);
    if (!partner) return;
    bool high = holds_up();
    OBJ_STATE(self) = high ? STATE_THROWER_WAITS : STATE_20;
    OBJ_STATE(partner) = high ? STATE_THROWN_STEER : STATE_THROWN;
    OBJ_COLLIDES(partner) |= high ? 0x18 : 0x10;
    OBJ_XTARGET(partner) = 0;
    throw_with(self, partner, high ? TEAM_THROW_HIGH : TEAM_THROW);
}
NATIVE(0xB9D8BC, kanim_throw_partner, RTS, 0) { has_constants(); throw_partner(script_object()); }

/* $B9D965 */
static void throw_thing(u16 self)
{
    OBJ_STATE(self) = STATE_3F;
    u16 thing = other_object(Carried);
    if (!thing) return;
    bool high = holds_up();
    OBJ_MESSAGE(thing) = high ? MSG_THROW_2 : MSG_THROW;
    OBJ_XTARGET(thing) = forward(self, constant(high ? THROW_HIGH : THROW));
    throw_with(self, thing, high ? THROW_HIGH : THROW);
}
NATIVE(0xB9D965, kanim_throw_thing, RTS, 0) { has_constants(); throw_thing(script_object()); }

/* ---- winning, being hurt, dying ---------------------------------------------------------------------------------------------------------------- */
static void set_walk(u16 self, u16 speed) { OBJ_XTARGET(self) = OBJ_4E(self) = speed; }
NATIVE(0xB9D9E6, kanim_cheer_stands, RTS, 0) { u16 self = script_object(); set_walk(self, 0); OBJ_XSPEED(self) = 0; }
NATIVE(0xB9D9ED, kanim_cheer_walks, RTS, 0) { u16 self = script_object(); set_walk(self, forward(self, 0x0400)); }
/* the song's second part; not where the bonus room's own jingle plays */
static void end_song(void) { if (LevelKind != 2 && !(LevelKind == 1 && !BonusRoom)) { cpu.a = 1; call(0xB58018); } }
NATIVE(0xB9D9FF, kanim_end_song, RTS, 0) { script_object(); end_song(); }
NATIVE(0xB9D9FD, kanim_end_song_2, RTS, 0) { script_object(); end_song(); }

/* $B9D85D */
NATIVE(0xB9D85D, kanim_won_last_fight, RTS, 0) { script_object(); if (LevelKind == 3) call(0xB8A695); }       /* go_dark() of area player */

/* $B9DA19: the active one is hurt and will run out of the picture */
static void start_running_off(u16 self)
{
    stop_across(self);
    OBJ_YSPEED(self) = 0;
    OBJ_44(self) = OBJ_X(self);
    OBJ_STATE(self) = STATE_HURT_RUN;
    begin_kong_animation(0x3D);
}
NATIVE(0xB9DA19, kanim_start_running_off, RTS, 0) { start_running_off(script_object()); }
NATIVE(0xB9DA50, kanim_leap_off, RTS, 0) { u16 self = script_object(); OBJ_YSPEED(self) = 0xF900; OBJ_XTARGET(self) = 0x0400; }
NATIVE(0xB9DA5C, kanim_lose_life_music, RTS, 0) { script_object(); call(0xB883D5); }

/* $B9DA61 */
#define ExitTo  W16(0x059D)             /* ExitTaken: $FFFF = to the map */
static void go_dark_to_map(void) { set_brightness(0x810F); GameFlags |= GF_LEAVING; ExitTo = 0xFFFF; }
NATIVE(0xB9DA61, kanim_go_dark_to_map, RTS, 0) { script_object(); go_dark_to_map(); }
NATIVE(0xB9DA75, kanim_freeze_all, RTS, 0) { script_object(); freeze(3, 0x0100); }
NATIVE(0xB9DA94, kanim_hit_puff, RTS, 0) { script_object(); play_sound(0x050A); spawn(0x16); }
NATIVE(0xB9DD2B, kanim_land_puff, RTS, 0) { script_object(); play_sound(0x0520); spawn(0x14); }
NATIVE(0xB9DD21, kanim_hurt_leap, RTS, 0) { has_constants(); u16 self = script_object(); OBJ_YSPEED(self) = constant(0x28); OBJ_XTARGET(self) = 0; }

/* ---- ropes: upright (30-32), level (33-3A) ----------------------------------------------------------------------------------------------------- */
/* $B9DAB7: climbing: up half as fast again for the same speed */
static void climb_speed(u16 self)
{
    if (is_partner(self)) return;
    u16 v = OBJ_YSPEED(self);
    Tmp32 = negative(v) ? negate(v) >> 1 : v >> 2;
    animation_speed(self, at_least_signed(times_1_5(Tmp32), 0x70));
}
NATIVE(0xB9DAB7, kanim_climb_speed, RTS, A | X) { climb_speed(script_object()); }
/* the Kong hangs beside the rope and looks at it: one who wants to go where it looks goes round to the other side */
static bool goes_round_rope(u16 self) { return OBJ_XTARGET(self) && looks_left(self) == negative(OBJ_XTARGET(self)); }
static void begin_if_other(u16 animation) { if (S_ANIM(kong_block()) != animation) begin_kong_animation(animation); }

NATIVE(0xB9DB11, kanim_hang, RTS, 0) { script_object(); begin_kong_animation(0x2F); }
/* $B9DAE0: from hanging still */
static void leave_hanging(u16 self)
{
    if (is_partner(self)) return;
    if (goes_round_rope(self)) begin_kong_animation(0x32);
    else if (OBJ_YTARGET(self)) begin_kong_animation(negative(OBJ_YTARGET(self)) ? 0x30 : 0x31);
    else cpu.a = 0;
}
NATIVE(0xB9DAE0, kanim_leave_hanging, RTS, A) { leave_hanging(script_object()); }
/* $B9DB19: at the end of each round of climbing */
static void climb_on(u16 self)
{
    if (is_partner(self)) return;
    if (!OBJ_YTARGET(self)) begin_kong_animation(0x2F);
    else begin_if_other(negative(OBJ_YTARGET(self)) ? 0x30 : 0x31);
}
NATIVE(0xB9DB19, kanim_climb_on, RTS, 0) { climb_on(script_object()); }
static void climb(u16 self) { if (!is_partner(self)) { climb_speed(self); if (goes_round_rope(self)) begin_kong_animation(0x32); else cpu.a = OBJ_XTARGET(self) ? OBJ_ATTR(self) << 1 ^ 0xFFFF ^ OBJ_XTARGET(self) : 0; } }
NATIVE(0xB9DB45, kanim_climb, RTS, A) { climb(script_object()); }

/* the level rope */
NATIVE(0xB9DD61, kanim_rope_turn_speed, RTS, A) { u16 self = script_object(); if (!is_partner(self)) animation_speed(self, runs() ? 0x0200 : 0x0100); }
NATIVE(0xB9DD7C, kanim_rope_to_state_37, RTS, 0) { u16 self = script_object(); if (!is_partner(self)) { OBJ_STATE(self) = STATE_ROPE_2; begin_kong_animation(0x36); } }
NATIVE(0xB9DD8E, kanim_rope_to_state_35, RTS, 0) { u16 self = script_object(); if (!is_partner(self)) { OBJ_STATE(self) = STATE_ROPE_UP; begin_kong_animation(0x2F); } }
static void leave_hanging_2(u16 self) { if (!is_partner(self) && (cpu.a = OBJ_YTARGET(self))) begin_kong_animation(negative(OBJ_YTARGET(self)) ? 0x37 : 0x38); }
NATIVE(0xB9DD9C, kanim_leave_hanging_2, RTS, A) { leave_hanging_2(script_object()); }
static void climb_on_2(u16 self)
{
    if (is_partner(self)) return;
    if (!OBJ_YTARGET(self)) begin_kong_animation(0x36);
    else begin_if_other(negative(OBJ_YTARGET(self)) ? 0x37 : 0x38);
}
NATIVE(0xB9DE17, kanim_climb_on_2, RTS, 0) { climb_on_2(script_object()); }
NATIVE(0xB9DDB7, kanim_leave_hanging_across, RTS, A) { u16 self = script_object(); if (!is_partner(self) && (cpu.a = OBJ_XTARGET(self))) begin_kong_animation(0x3A); }
NATIVE(0xB9DDC9, kanim_hang_across, RTS, 0) { u16 self = script_object(); if (!is_partner(self) && !OBJ_XTARGET(self) && below(speed_across(self), 0x80)) begin_kong_animation(0x39); }
static void go_across(u16 self)
{
    if (is_partner(self)) return;
    look_where_it_goes(self);
    animation_speed(self, at_least_signed(speed_across(self) >> 1, 0x70));
}
NATIVE(0xB9DDE8, kanim_go_across, RTS, A) { go_across(script_object()); }

/* ---- the two change places on land (49, EC): each one in an arc to the other's place, 16 frames ------------------------------------------------- */
/* $B9E1B4: 1/16 of the way, at least 4 */
static u16 speed_for(u16 way)
{
    bool back = negative(way);
    u16 speed = at_least_signed((back ? negate(way) : way) << 4, 4);
    return back ? negate(speed) : speed;
}
NATIVE(0xB9E1B4, speed_for, RTS, A | X) { ASSUME(cpu.n == cpu.a >> 15); cpu.a = speed_for(cpu.a); }      /* the caller has just subtracted */
static void fly_to_saved_place(u16 self)
{
    OBJ_XSPEED(self) = speed_for(SavedXFrac - OBJ_X(self));
    OBJ_YSPEED(self) = speed_for(SavedYFrac - OBJ_Y(self));
    OBJ_STATE(self) = STATE_SWAP_JUMP_1;
}
NATIVE(0xB9E198, kanim_fly_to_saved_place, RTS, 0) { fly_to_saved_place(script_object()); }
NATIVE(0xB9E1CF, kanim_step_and_fly, RTS, 0) { u16 self = script_object(); OBJ_X(self) += forward(self, 0x10); fly_to_saved_place(self); }

static void partner_jumps(u16 x_speed, u16 y_speed, u16 animation)
{
    u16 partner = OtherKong;
    OBJ_YSPEED(partner) = y_speed;
    OBJ_XSPEED(partner) = forward(partner, x_speed);
    OBJ_STATE(partner) = STATE_SWAP_JUMP_2;
    begin_other_kong_animation(animation);
}
/* $B9E162: from the first one's shoulders */
static void partner_jumps_off(void)
{
    Carried = 0;
    u16 partner = other_kong(), kong = active_kong();
    OBJ_Y(partner) = OBJ_Y(kong) - 0x38;
    OBJ_X(partner) = OBJ_X(kong);
    partner_jumps(0xFFF0, 0xFD40, 0x4B);
}
NATIVE(0xB9E162, kanim_partner_jumps_off, RTS, 0) { script_object(); partner_jumps_off(); }
static void partner_jumps_up(void) { Carried = 0; OBJ_Y(other_kong()) -= 0x1D; partner_jumps(0xFF40, 0xFB00, 0x19); }
NATIVE(0xB9E1E2, kanim_partner_jumps_up, RTS, 0) { script_object(); partner_jumps_up(); }

/* ---- on an animal ------------------------------------------------------------------------------------------------------------------------------ */
/* $B9DAA3: the rider's fall ends, and the animal's own pictures begin */
static void ride_ends_too(void) { if (Mount) begin_ridden_animation(0x54); }
NATIVE(0xB9DAA3, kanim_ride_ends_too, RTS, 0) { ride_ends_too(); }

/* $B9DBC8: the snake jumps: higher when it ran */
static void rattly_jumps(u16 self)
{
    OBJ_YSPEED(self) = runs() ? 0xFB00 : 0xFB80;
    S_GRAVITY(CurState) = constant(0x9C);
}
NATIVE(0xB9DBC8, kanim_rattly_jumps, RTS, 0) { has_constants(); script_object(); rattly_jumps(CurObject); }
NATIVE(0xB9DBF4, kanim_ride_hop, RTS, 0) { OBJ_YSPEED(script_object()) = 0xFEC0; begin_ride_animation(0x5E); }

/* the spider's web and shots: WorldFlags bit 0 = a shot is wanted while one is on its way (probably) */
enum { SHOT_WANTED = 1 };
NATIVE(0xB9DC10, kanim_shot_begins, RTS, 0) { script_object(); WorldFlags &= ~SHOT_WANTED; }
static void shoot_again(u16 self)
{
    look_where_it_goes(self);
    bool again = WorldFlags & SHOT_WANTED;
    WorldFlags &= ~SHOT_WANTED;
    cpu.a = SHOT_WANTED;
    if (again) begin_ride_animation(0x8B);
}
NATIVE(0xB9DC17, kanim_shoot_again, RTS, A) { shoot_again(script_object()); }
NATIVE(0xB9E30A, kanim_shoot_again_2, RTS, A)
{
    u16 self = script_object();
    if (!(cpu.a = WorldFlags & SHOT_WANTED)) return;
    WorldFlags &= ~SHOT_WANTED;
    look_where_it_goes(self);
    begin_ride_animation(0x8B);
}
static void shoot(u16 self, u16 script)
{
    if (!spawn_shared(script)) return;
    OBJ_XSPEED(NewObject) += OBJ_XSPEED(self);
    play_sound(0x052F);
}
NATIVE(0xB9DC36, kanim_shoot_2A, RTS, 0) { shoot(script_object(), 0x2A); }
NATIVE(0xB9DC40, kanim_shoot_28, RTS, 0) { shoot(script_object(), 0x28); }
NATIVE(0xB9DC4A, kanim_shoot_2C, RTS, 0) { shoot(script_object(), 0x2C); }

NATIVE(0xB9DC68, kanim_dust_when_fast, RTS, 0) { if (!below(speed_across(script_object()), 0x0600)) spawn_shared(0x54); }
NATIVE(0xB9E237, kanim_dust, RTS, 0) { script_object(); spawn_shared(0x54); }

/* A of the active Kong's pad; held while an animal gathers strength */
static bool holds_a(void) { cpu.a = S_HELD(active_block()) & 0x0080; return cpu.a; }
/* $B9E23F */
NATIVE(0xB9E23F, kanim_gather_strength, RTS, A) { u16 self = script_object(); if (OBJ_XTARGET(self) || !holds_a()) kong_goes_on(self, STAND); }

static void charge(u16 self, u16 speed) { OBJ_XSPEED(self) = OBJ_XTARGET(self) = forward(self, speed); }
enum { ATTACKS = 0xA000 };              /* of OBJ_ANIM_FLAGS: what the animation does to others */
/* $B9E252: the rhinoceros and the swordfish: let go, and off they go */
static void charge_when_let_go(u16 self)
{
    if (OBJ_XTARGET(self)) { begin_ride_animation(0x5E); return; }
    if (holds_a()) return;
    bool fish = MountType == MOUNT_ENGUARDE;
    charge(self, 0x0700);
    OBJ_42(self) = OBJ_XSPEED(self);
    OBJ_STATE(self) = fish ? STATE_ENGUARDE_DASH : STATE_RIDE_THROWN;
    begin_ride_animation(0x68);
    if (fish) cpu.a = OBJ_ANIM_FLAGS(CurObject) |= ATTACKS;
}
NATIVE(0xB9E252, kanim_charge_when_let_go, RTS, A) { charge_when_let_go(script_object()); }

/* $B9E385: the snake: the pictures go faster and faster, and when they are at their fastest it leaps as soon as A is let go */
static void rattly_gathers(u16 self)
{
    enum { FASTEST = 0x0480 };
    u16 speed = OBJ_ANIM_SPEED(self) + 0x0C;
    bool ready = !below(speed, FASTEST);
    OBJ_ANIM_SPEED(self) = ready ? FASTEST : speed;
    Tmp32 = ready;
    if (holds_a()) return;
    if (!ready) { kong_goes_on(self, STAND); return; }
    OBJ_YSPEED(self) = constant(0x98);
    OBJ_STATE(self) = STATE_LAUNCH_62;
    W16(kong_block() + 0x12) = FrameCounter;
    begin_ride_animation(0x72);
    play_sound(0x0549);
}
NATIVE(0xB9E385, kanim_rattly_gathers, RTS, A) { has_constants(); rattly_gathers(script_object()); }

/* the swordfish, $B9E20F-$B9E384 */
/* $B9E2D0: strokes as fast as it swims */
static void stroke_speed(u16 self)
{
    Tmp34 = absolute(OBJ_YSPEED(self));
    u16 speed = below(speed_across(self), Tmp34) ? Tmp34 : speed_across(self);
    animation_speed(self, at_least_signed(speed, 0xC0));
}
NATIVE(0xB9E2D0, kanim_stroke_speed, RTS, 0) { stroke_speed(this_object()); }
NATIVE(0xB9E2B6, kanim_fish_swims, RTS, A) { u16 self = script_object(); stroke_speed(self); cpu.a = 0; if (goes_backwards(self)) begin_ride_animation(0x63); }
NATIVE(0xB9E20F, kanim_protect_0C, RTS, 0) { kong_block(); protect_kong(script_object(), 0x0C); }
NATIVE(0xB9E357, kanim_protect_11, RTS, 0) { kong_block(); protect_kong(script_object(), 0x11); }
NATIVE(0xB9E219, kanim_strike_box, RTS, A) { script_object(); cpu.a = 8; call(0xBCFA9A); }
NATIVE(0xB9E221, kanim_fall_on, RTS, 0)
{
    u16 self = script_object();
    if ((OBJ_CONTACT(self) & (TOUCH_GROUND | TOUCH_OBJECT)) != TOUCH_GROUND) return;
    OBJ_YSPEED(self) = 0xFC00;
    OBJ_STATE(self) = STATE_RIDE_FALL;
}
NATIVE(0xB9E2FD, kanim_fish_strikes, RTS, 0) { u16 self = script_object(); OBJ_STATE(self) = STATE_ENGUARDE_2; OBJ_ANIM_FLAGS(self) |= ATTACKS; }
NATIVE(0xB9E331, kanim_diddy_mount_picture, RTS, 0) { script_object(); if (!ActiveKongIndex) begin_ridden_animation(0x59); }
NATIVE(0xB9E35F, kanim_dash, RTS, 0) { u16 self = script_object(); play_sound(0x0565); charge(self, OBJ_STATE(self) == STATE_ENGUARDE_BEACHED ? 0x0180 : 0x0400); }
