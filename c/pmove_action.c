/* What the buttons do. read_pad(set) of area player calls one of these for each button that is held, and one each for "neither left nor right", "neither up nor down",
 * "no B", "no Y"; which one, 16 tables at $B8BB3F say, by the set the Kong's state asks for. $B8C01F-$B8CF4A. docs/pmove.md has the list.
 * An action may take buttons out of KongHeld for those that come after it, and sets GameFlags2 bit 0 when the state's routine is to leave out its rest. */
#include "pmove.h"
#include "loader.h"
#include "sound.h"

/* player.c, not in player.h yet */
void fall_off(u16 k);                           /* $B8B95B */
static void honey_floor_animation(void) { cpu.x = CurObject; cpu.y = CurState; original(0xB88646, RTS); }
static void ask_for_level_rope(void)    { cpu.x = CurObject; cpu.y = CurState; original(0xB8B77B, RTS); }        /* the last part of look_for_rope() */

enum Side { LEFT, RIGHT };
static bool held(u16 buttons)       { return KongHeld & buttons; }
static bool pressed(u16 buttons)    { return KongPressed & buttons; }
static bool runs(void)              { return S_FLAGS(this_state()) & S_RUNS; }
static bool on_ground(u16 k)        { return K_TOUCH(k) & TOUCH_GROUND; }
static bool stands(u16 k)           { return K_TOUCH(k) & (TOUCH_OBJECT | TOUCH_GROUND); }
static u16  to_side(enum Side side, u16 speed) { return side == LEFT ? -speed : speed; }
static u16  to_front(u16 k, u16 speed) { return faces_left(k) ? -speed : speed; }
static bool on_steepest(u16 k)      { return !less(K_TILE(k) & TILE_SLOPE, SteepestSlope); }
static void face(u16 k, enum Side side) { if (side == LEFT) K_ATTR(k) |= FACES_LEFT; else K_ATTR(k) &= ~FACES_LEFT; }
static void stand_still(u16 k)      { K_VX_GOAL(k) = 0; K_VX(k) = 0; }
static void set_state(u16 k, u16 state, u16 animation) { K_STATE(k) = state; set_animation(animation); }
static void state_changed(void)     { GameFlags2 |= 1; }
static u16  frames_since(u16 when)  { return FrameCounter - when; }

/* ---- nothing ------------------------------------------------------------------------------------------------------------------------------ */
NATIVE(0xB8C01F, no_action, RTS, 0) { }
NATIVE(0xB8C020, no_action_up, RTS, 0) { }
NATIVE(0xB8C048, no_action_up_riding, RTS, 0) { }
NATIVE(0xB8C09E, no_action_up_rope, RTS, 0) { }
NATIVE(0xB8C193, no_action_down_rope, RTS, 0) { }
NATIVE(0xB8C220, no_action_left_roll, RTS, 0) { }
NATIVE(0xB8C3C1, no_action_right_roll, RTS, 0) { }
NATIVE(0xB8C6A4, no_action_b_ropes, RTS, 0) { }
NATIVE(0xB8CE0E, no_action_no_x_roll, RTS, 0) { }
NATIVE(0xB8CE19, no_action_no_y, RTS, 0) { }
NATIVE(0xB8CE73, no_action_no_b, RTS, 0) { }
NATIVE(0xB8CF14, no_action_no_b_roll, RTS, 0) { }

/* ---- free flight, left from development ------------------------------------------------------------------------------------------------------- */

/* $B8C02F: 1 pixel per frame, 8 with A, 4 with Y */
static u16 free_speed(void) { return !held(BUTTON_Y | BUTTON_A) ? 0x0100 : held(BUTTON_Y) ? 0x0400 : 0x0800; }
NATIVE(0xB8C02F, free_speed, RTS, A | X) { cpu.a = free_speed(); }
static void fly_free_up(void)   { K_VY(this_kong()) = -free_speed(); }
static void fly_free_down(void) { K_VY(this_kong()) = free_speed(); }
static void fly_free_across(enum Side side) { K_VX(this_kong()) = to_side(side, free_speed()); face(CurObject, side); }
static void fly_free_no_x(void) { K_VX(this_kong()) = 0; }
static void fly_free_no_y(void) { K_VY(this_kong()) = 0; }
NATIVE(0xB8C023, fly_free_up, RTS, 0)    { fly_free_up(); }
NATIVE(0xB8C144, fly_free_down, RTS, 0)  { fly_free_down(); }
NATIVE(0xB8C246, fly_free_left, RTS, 0)  { fly_free_across(LEFT); }
NATIVE(0xB8C3E7, fly_free_right, RTS, 0) { fly_free_across(RIGHT); }
NATIVE(0xB8CE0F, fly_free_no_x, RTS, 0)  { fly_free_no_x(); }
NATIVE(0xB8CE34, fly_free_no_y, RTS, 0)  { fly_free_no_y(); }
/* $B8CD07: Start ends it */
static void fly_free_end(void)
{
    if (!pressed(BUTTON_START)) return;
    K_STATE(this_kong()) = STATE_WALK;
    DebugFlags &= ~1;
}
NATIVE(0xB8CD07, fly_free_end, RTS, 0) { fly_free_end(); }

/* ---- up and down: only speeds ------------------------------------------------------------------------------------------------------------------- */
static void goal_up(u16 constant)   { K_VY_GOAL(this_kong()) = -kong_constant(constant); }
static void goal_down(u16 constant) { K_VY_GOAL(this_kong()) = kong_constant(constant); }
static void no_goal_y(void)         { K_VY_GOAL(this_kong()) = 0; }

/* on ropes: faster while Y is held */
static void climb_up(void)          { goal_up(runs() ? KC_ROPE_UP_FAST : KC_ROPE_UP); }
static void climb_down(void)        { goal_down(runs() ? KC_ROPE_DOWN_FAST : KC_ROPE_DOWN); }
static void climb_up_two(void)      { goal_up(runs() ? KC_ROPE2_UP_FAST : KC_ROPE2_UP); }
static void climb_down_two(void)    { goal_down(runs() ? KC_ROPE2_DOWN_FAST : KC_ROPE2_DOWN); }
NATIVE(0xB8C060, climb_up, RTS, 0)       { climb_up(); }
NATIVE(0xB8C0B2, climb_up_1c, RTS, 0)    { climb_up(); }
NATIVE(0xB8C15D, climb_down, RTS, 0)     { climb_down(); }
NATIVE(0xB8C1B2, climb_down_1c, RTS, 0)  { climb_down(); }
NATIVE(0xB8C07F, climb_up_two, RTS, 0)   { climb_up_two(); }
NATIVE(0xB8C178, climb_down_two, RTS, 0) { climb_down_two(); }
NATIVE(0xB8CE47, climb_no_y, RTS, 0)     { no_goal_y(); }

/* carried upwards */
NATIVE(0xB8C052, lift_up, RTS, 0)        { goal_up(KC_LIFT_V); }
NATIVE(0xB8C153, lift_down, RTS, 0)      { goal_down(KC_LIFT_V); }
NATIVE(0xB8CE42, lift_no_y, RTS, 0)      { no_goal_y(); }

/* the swordfish: 3 pixels per frame; in an updraft; for both $B8CE68 when neither is held */
static void enguarde_up(void)       { K_VY_GOAL(this_kong()) = -0x0300; }
static void enguarde_down(void)     { K_VY_GOAL(this_kong()) = 0x0300; }
NATIVE(0xB8C0B5, enguarde_up, RTS, 0)    { enguarde_up(); }
NATIVE(0xB8C1B5, enguarde_down, RTS, 0)  { enguarde_down(); }
NATIVE(0xB8C0BD, updraft_up, RTS, 0)     { goal_down(KC_UPDRAFT_UP); }          /* the constant is negative */
NATIVE(0xB8C1BD, updraft_down, RTS, 0)   { goal_down(KC_UPDRAFT_DOWN); }
NATIVE(0xB8CE68, swim_no_y, RTS, 0)      { no_goal_y(); }

/* swimming: Down only lets the Kong sink faster */
static void swim_down(void)         { S_FALL_MAX(this_state()) = kong_constant(KC_SWIM_DOWN_MAX); }
static void swim_no_down(void)      { S_FALL_MAX(this_state()) = kong_constant(KC_SWIM_FALL_MAX); }
NATIVE(0xB8C194, swim_down, RTS, 0)      { swim_down(); }
NATIVE(0xB8CE4C, swim_no_down, RTS, 0)   { swim_no_down(); }

/* the parrot flies with B: Up and Down change how it sinks between two flaps */
static void parrot_up(void)         { normal_fall_max(); falling_gravity(); }
static void parrot_down(void)       { fast_fall_max(); rising_gravity(); }
NATIVE(0xB8C049, parrot_up, RTS, 0)      { parrot_up(); }
NATIVE(0xB8C14C, parrot_down, RTS, 0)    { parrot_down(); }
NATIVE(0xB8CE39, parrot_no_y, RTS, 0)    { parrot_up(); }

/* the parrot that comes down to land: sinks with half a pixel per frame, 1 or 2, the wings beat to match */
static void parrot_lands(u16 speed) { falling_gravity(); S_FALL_MAX(this_state()) = speed; }
static void parrot_lands_slowly(void) { K_ANIM_SPEED(this_kong()) = 0x020C; parrot_lands(0x0080); }
static void parrot_lands_fast(void)   { K_ANIM_SPEED(this_kong()) = 0x0074; parrot_lands(0x0200); }
NATIVE(0xB8C09F, parrot_lands_slowly, RTS, 0) { parrot_lands_slowly(); }
NATIVE(0xB8C19F, parrot_lands_fast, RTS, 0)   { parrot_lands_fast(); }
NATIVE(0xB8CE57, parrot_lands, RTS, 0)        { parrot_lands(0x0100); }

/* ---- Down on the ground: ducks, or climbs down onto a rope that goes through the ground --------------------------------------------------------------- */

/* $B8C10E: an upright rope below, looked for 4 pixels to the left in one frame and to the right in the next. $5E = its x */
static bool rope_below(void)
{
    u16 k = this_kong();
    Scratch5E = K_X(k);
    if (K_TILE(k) & GROUND_ROPE) return true;
    Scratch5E += FrameCounter & 1 ? 4 : -4;
    ground_y_at(Scratch5E, K_Y(k), k);
    return TileBelow & GROUND_ROPE;
}
NATIVE(0xB8C10E, rope_below, RTS, X | C) { cpu.c = rope_below(); cpu.x = CurObject; }

/* $B8C0EE: a hop of 3 pixels per frame, in the middle of the rope; the Kong then falls past its end and takes hold */
static void hop_onto_rope(void)
{
    u16 k = this_kong();
    K_X(k) = (Scratch5E & ~0x000F) | 3;
    K_VY(k) = -0x0300;
    stand_still(k);
    set_state(k, STATE_GOT_OFF, 0x06);
}

/* $B8C0C7 */
static void duck(void)
{
    u16 k = this_kong();
    if (!stands(k)) return;
    if (rope_below()) { hop_onto_rope(); return; }
    K_VX_GOAL(k) = 0;
    set_state(k, STATE_DUCK, 0x0C);
    KongHeld &= BUTTON_B;                       /* what comes after this in read_pad(): only the jump */
}
NATIVE(0xB8C0C7, duck, RTS, 0) { duck(); }

/* $B8C13E */
static void stay_ducked(void) { if (rope_below()) hop_onto_rope(); }
NATIVE(0xB8C13E, stay_ducked, RTS, 0) { stay_ducked(); }

/* $B8CE1C: "neither up nor down" also comes when both are held or up; hence the second look */
static void end_duck(void) { if (!held(BUTTON_DOWN)) { this_kong(); set_state(CurObject, STATE_WALK, 0x0E); } }
NATIVE(0xB8CE1C, end_duck, RTS, 0) { end_duck(); }

/* ---- left and right ---------------------------------------------------------------------------------------------------------------------------- */

/* $B8C1F0 */
static u16 walk_speed(void)
{
    this_kong();
    if (MountType == 0) return kong_constant(runs() ? KC_RUN_VX : KC_WALK_VX);
    return kong_constant(riding(runs() ? KC_RUN_VX_RIDING : KC_WALK_VX_RIDING));
}
NATIVE(0xB8C1F0, walk_speed, RTS, A | X) { cpu.a = walk_speed(); }

/* $B8C1D6: the snake cannot walk, only jump: on the ground its goal is 1/256 pixel, just enough to turn it round */
static u16 speed_of_snake(u16 speed)
{
    if (MountType != MOUNT_RATTLY) return speed;
    Tmp32 = speed;
    return stands(this_kong()) ? 1 : speed;
}
NATIVE(0xB8C1D6, speed_of_snake, RTS, A | X) { cpu.a = speed_of_snake(cpu.a); cpu.x = CurObject; }

static void walk(enum Side side) { K_VX_GOAL(this_kong()) = to_side(side, speed_of_snake(walk_speed())); }
NATIVE(0xB8C1C7, walk_left, RTS, 0)  { walk(LEFT); }
NATIVE(0xB8C3B6, walk_right, RTS, 0) { walk(RIGHT); }
static void no_goal_x(void)         { K_VX_GOAL(this_kong()) = 0; }
NATIVE(0xB8CE09, stop_walking, RTS, 0) { no_goal_x(); }
NATIVE(0xB8CE14, lift_no_x, RTS, 0)  { no_goal_x(); }

/* the fast roll can be turned round, but not on the steepest slope */
static void turn_roll(enum Side side)
{
    u16 k = this_kong();
    if (on_steepest(k) && on_ground(k)) return;
    face(k, side);
    if (negative(K_VX_GOAL(k)) != (side == LEFT)) K_VX_GOAL(k) = -K_VX_GOAL(k);
}
NATIVE(0xB8C221, turn_roll_left, RTS, 0)  { turn_roll(LEFT); }
NATIVE(0xB8C3C2, turn_roll_right, RTS, 0) { turn_roll(RIGHT); }

/* shot out of a barrel: on top of what the shot's goal is (the state sets that anew in each frame) */
static void steer_shot(enum Side side) { K_VX_GOAL(this_kong()) += to_side(side, walk_speed()); }
NATIVE(0xB8C259, steer_shot_left, RTS, 0)  { steer_shot(LEFT); }
NATIVE(0xB8C3F6, steer_shot_right, RTS, 0) { steer_shot(RIGHT); }

static void goal_across(enum Side side, u16 constant) { K_VX_GOAL(this_kong()) = to_side(side, kong_constant(constant)); }
static void lift_across(enum Side side) { goal_across(side, KC_LIFT_V); OBJ_28(CurObject) = to_side(side, kong_constant(KC_LIFT_28)); }
NATIVE(0xB8C268, lift_left, RTS, 0)   { lift_across(LEFT); }
NATIVE(0xB8C401, lift_right, RTS, 0)  { lift_across(RIGHT); }
static void swim_across(enum Side side) { goal_across(side, runs() ? KC_SWIM_VX_FAST : KC_SWIM_VX); }
NATIVE(0xB8C349, swim_left, RTS, 0)   { swim_across(LEFT); }
NATIVE(0xB8C4D1, swim_right, RTS, 0)  { swim_across(RIGHT); }
NATIVE(0xB8C386, updraft_left, RTS, 0)  { goal_across(LEFT, KC_UPDRAFT_VX); }
NATIVE(0xB8C50A, updraft_right, RTS, 0) { goal_across(RIGHT, KC_UPDRAFT_VX); }
static void enguarde_across(enum Side side) { K_VX_GOAL(this_kong()) = to_side(side, 0x0200); }
NATIVE(0xB8C37E, enguarde_left, RTS, 0)  { enguarde_across(LEFT); }
NATIVE(0xB8C502, enguarde_right, RTS, 0) { enguarde_across(RIGHT); }
NATIVE(0xB8C394, face_left, RTS, 0)   { face(this_kong(), LEFT); }
NATIVE(0xB8C514, face_right, RTS, 0)  { face(this_kong(), RIGHT); }

/* on honey the feet come off slowly: only the animation tries */
static void struggle_in_honey(u16 button)
{
    this_kong();
    if (!pressed(button)) return;
    honey_floor_animation();
    K_ANIM_SPEED(CurObject) = 0x0080;
}
NATIVE(0xB8C368, honey_left, RTS, 0)  { struggle_in_honey(BUTTON_LEFT); }
NATIVE(0xB8C4EC, honey_right, RTS, 0) { struggle_in_honey(BUTTON_RIGHT); }

/* thrown on an animal, and the swordfish's dash: a button against the way ends it */
static bool goes_against(enum Side side) { return side == LEFT ? !negative(K_VX(this_kong())) : negative(K_VX(this_kong())); }
static void brake_thrown_left(void)  { if (goes_against(LEFT)) K_STATE(CurObject) = STATE_RIDE_WALK; }
static void brake_thrown_right(void) { if (negative(K_VX(this_kong()) - 1)) K_STATE(CurObject) = STATE_RIDE_WALK; }      /* here standing still counts */
static void brake_dash(enum Side side) { if (goes_against(side)) K_STATE(CurObject) = STATE_ENGUARDE; }
NATIVE(0xB8C39E, brake_thrown_left, RTS, 0)  { brake_thrown_left(); }
NATIVE(0xB8C51E, brake_thrown_right, RTS, 0) { brake_thrown_right(); }
NATIVE(0xB8C3AA, brake_dash_left, RTS, 0)    { brake_dash(LEFT); }
NATIVE(0xB8C52B, brake_dash_right, RTS, 0)   { brake_dash(RIGHT); }

/* ---- ropes: left and right ------------------------------------------------------------------------------------------------------------------------ */

/* $B8C281, $B8C412: a Kong on an upright rope hangs beside it and looks at it. Away from it: to another upright rope 32 pixels on (hangs between the two then), or
 * onto a level one that begins there; else it only gets a goal speed, with which the state makes it jump off or turn (area player). */
static void leave_rope(enum Side side)
{
    u16 k = this_kong();
    if (faces_left(k) == (side == RIGHT)) {     /* looks away from that side: the rope is behind it */
        Scratch5E = ground_y_at(K_X(k) + to_side(side, 0x20), K_Y(k) - 0x08, k);
        if ((TileBelow & GROUND_ROPE) && less(Scratch5E + 0x27, K_Y(k))) {
            if (S_ANIM(this_state()) != 0x32) set_state(k, STATE_ROPE_TURN, 0x34);
            return;
        }
        u16 step = side == LEFT ? -4 : 1;
        Scratch5E = ground_y_at(K_X(k) + step, K_Y(k) - 0x28, k);
        if (TileBelow & GROUND_ROPE_ACROSS) {
            K_X(k) += step;
            K_VX(k) = K_VX_GOAL(k) = to_side(side, 0x0100);
            ask_for_level_rope();
            return;
        }
    }
    K_VX_GOAL(k) = to_side(side, 0x0300);
}
NATIVE(0xB8C281, leave_rope_left, RTS, 0)  { leave_rope(LEFT); }
NATIVE(0xB8C412, leave_rope_right, RTS, 0) { leave_rope(RIGHT); }

/* $B8C305, $B8C491: between two ropes, 32 pixels apart: over to one of them. Its place is that of the rope it looks at. */
static void swing_to_rope(enum Side side)
{
    u16 k = this_kong();
    if (faces_left(k) != (side == LEFT)) {
        K_ATTR(k) ^= FACES_LEFT;
        K_X(k) += to_side(side, 0x20);
    }
    set_state(k, STATE_ROPE_TURN, 0x35);
}
void rope_turn_left(void)  { swing_to_rope(LEFT); }
void rope_turn_right(void) { swing_to_rope(RIGHT); }
NATIVE(0xB8C305, rope_turn_left, RTS, A)      { rope_turn_left(); }
NATIVE(0xB8C301, action_rope_turn_left, RTS, 0) { rope_turn_left(); }
NATIVE(0xB8C491, rope_turn_right, RTS, A)     { rope_turn_right(); }

static void hang_across(enum Side side) { goal_across(side, runs() ? KC_ROPE_ACROSS_FAST : KC_ROPE_ACROSS); }
NATIVE(0xB8C32A, hang_left, RTS, 0)  { hang_across(LEFT); }
NATIVE(0xB8C4B6, hang_right, RTS, 0) { hang_across(RIGHT); }

/* ---- B ---------------------------------------------------------------------------------------------------------------------------------------- */

/* $B8C5FA: in the air: a press is remembered, for the jump after landing */
static void remember_jump(void) { if (pressed(BUTTON_B)) S_B_PRESSED(this_state()) = FrameCounter; }
NATIVE(0xB8C5FA, remember_jump, RTS, 0) { remember_jump(); }

/* $B8C59B: only the animation begins; its script gives the speed ($B9DFB2 for the animals) */
static void begin_jump(void)
{
    u16 k = this_kong();
    rising_gravity();
    S_JUMP_START(this_state()) = FrameCounter;
    if (Carried == OtherKong && Carried != 0) { /* the two of them */
        set_animation(0x21);
        select_other_kong();
        set_animation(0x20);
        select_active_kong();
    } else if (Carried != 0) set_animation(0x15);
    else if (MountType == 0) set_animation(0x05);
    else if (K_STATE(k) != STATE_RIDE_THROWN) set_ride_animation(0x6D);
    else if (on_ground(k)) { jump_speed(); set_ride_animation(0x72); }
}
NATIVE(0xB8C59B, begin_jump, RTS, 0) { begin_jump(); }

/* $B8C55F: B, or B pressed up to 15 frames ago and still held. Not on the steepest slope */
static void jump(void)
{
    u16 k = this_kong(), s = this_state();
    if (pressed(BUTTON_B)) S_B_PRESSED(s) = FrameCounter;
    else if (!less(frames_since(S_B_PRESSED(s)), 0x10)) return;
    if (K_ANIM_FLAGS(k) & AFLAG_NO_JUMP) return;
    if (!(K_TOUCH(k) & (TOUCH_OBJECT | 0x10)) && on_steepest(k)) return;
    begin_jump();
}
NATIVE(0xB8C55F, jump, RTS, 0) { jump(); }

/* $B8CE6D: B is not held: full gravity, so a jump gets lower */
static void end_high_jump(void) { falling_gravity(); }
NATIVE(0xB8CE6D, end_high_jump, RTS, 0) { end_high_jump(); }

/* $B8C642: the parrot that carries a Kong; the same for a Kong that is one, in level $62 */
static u16 flap_speed(void) { return kong_constant(Mount != 0 || MapLevel == 0x62 ? KC_PARROT_FLAP_RIDDEN : KC_PARROT_FLAP); }
NATIVE(0xB8C642, flap_speed, RTS, A | X) { cpu.a = flap_speed(); }

/* $B8C60A: one flap for each press; 1 pixel per frame more with Up */
static void flap(void)
{
    u16 k = this_kong();
    if (!pressed(BUTTON_B)) return;
    Tmp32 = held(BUTTON_UP) ? 0x0100 : 0;
    K_VY(k) = flap_speed() - Tmp32;
    if (K_ANIM_FLAGS(k) & AFLAG_KEEP_FLAP) return;
    K_ANIM_SPEED(k) = Tmp32 + 0x0340;
    queue_effect(0x0530);
}
NATIVE(0xB8C60A, flap, RTS, 0) { flap(); }

/* a jump that begins at once, with the state's rest left out */
static void leap(u16 k, u16 vy, u16 state) { K_VY(k) = vy; set_state(k, state, 0x06); normal_fall_max(); }
static void leap_up(u16 k, u16 state) { leap(k, kong_constant(KC_JUMP), state); rising_gravity();  camera_as_usual(); state_changed(); }
static void let_go(u16 k, u16 state)  { leap(k, -0x0300, state);               falling_gravity(); camera_as_usual(); state_changed(); }

/* $B8C65A: on an upright rope B jumps off only together with Left or Right. Held alone it climbs. */
static void jump_off_rope(void)
{
    if (!held(BUTTON_LEFT | BUTTON_RIGHT)) { if (!held(BUTTON_UP | BUTTON_DOWN)) climb_up(); return; }
    if (!pressed(BUTTON_B)) return;
    normal_fall_max();
    camera_as_usual();
    begin_jump();
    RopeWait = 2;
    u16 k = this_kong();
    K_VX(k) = K_VX_GOAL(k);
    face(k, held(BUTTON_RIGHT) ? RIGHT : LEFT);
}
NATIVE(0xB8C65A, leap_off_rope, RTS, 0) { jump_off_rope(); }

/* $B8C6A5: from a level rope: up, or with Down down */
static void jump_off_level_rope(void)
{
    if (!pressed(BUTTON_B)) return;
    u16 k = this_kong();
    K_VX(k) = 0;
    if (!held(BUTTON_DOWN)) { leap_up(k, STATE_ROPE_JUMP); return; }
    K_VAR42(k) = 0x10;
    let_go(k, STATE_ROPE_DROP_WAIT);
}
NATIVE(0xB8C6A5, jump_off_level_rope, RTS, 0) { jump_off_level_rope(); }

/* $B8C705: out of state 3C (hangs in something that $0D82 names) */
static void jump_out(void)
{
    if (!pressed(BUTTON_B)) return;
    KongInBarrel = 0;
    u16 k = this_kong();
    K_Y(k) += 0x20;
    K_VX(k) = 0;
    if (held(BUTTON_DOWN)) let_go(k, STATE_ROPE_DROP); else leap_up(k, STATE_JUMP);
}
NATIVE(0xB8C705, jump_out, RTS, 0) { jump_out(); }

/* $B8C7C0: result: an offset for kong_constant() */
static u16 stroke_kind(void) { return !held(BUTTON_UP | BUTTON_DOWN) ? KC_STROKE : held(BUTTON_UP) ? KC_STROKE_UP : KC_STROKE_DOWN; }
NATIVE(0xB8C7C0, stroke_kind, RTS, X | Y) { cpu.y = stroke_kind(); }

/* $B8C76F: a stroke, or a jump out of the water at its surface */
static void swim_up(void)
{
    if (!pressed(BUTTON_B)) return;
    u16 k = this_kong();
    if (water_zone() != WATER_UNDER) { leap_up(k, STATE_JUMP); return; }
    queue_effect(0x056B);
    K_VY(k) = kong_constant(stroke_kind());
    if (Mount == 0) K_ANIM_SPEED(k) = 0x0300;
}
NATIVE(0xB8C76F, swim_up, RTS, 0) { swim_up(); }

/* $B8C82C: the button away from the wall it looks at */
static u16 away_held(void) { return KongHeld & (faces_left(this_kong()) ? BUTTON_RIGHT : BUTTON_LEFT); }
NATIVE(0xB8C82C, away_held, RTS, A | Z) { cpu.a = away_held(); set_nz(cpu.a); }
/* $B8C81B */
static u16 away_speed(void) { u16 v = kong_constant(KC_RUN_VX); return faces_left(this_kong()) ? v : -v; }
NATIVE(0xB8C81B, away_speed, RTS, A | X) { cpu.a = away_speed(); cpu.x = CurObject; }

/* $B8C7D9: off a wall of honey */
static void jump_off_honey(void)
{
    if (!pressed(BUTTON_B) || !away_held()) return;
    u16 k = this_kong();
    K_VX(k) = K_VX_GOAL(k) = away_speed();
    K_ATTR(k) ^= FACES_LEFT;
    leap_up(k, STATE_HONEY_JUMP);
}
NATIVE(0xB8C7D9, jump_off_honey, RTS, 0) { jump_off_honey(); }

/* ---- A ----------------------------------------------------------------------------------------------------------------------------------------- */

/* $B8C87C */
bool cannot_team_up(void) { return !(GameFlags & GF_PARTNER) || (GameFlags2 & 2); }
NATIVE(0xB8C87C, cannot_team_up, RTS, C) { cpu.c = cannot_team_up(); }

/* $B8C83D: the second Kong climbs on the shoulders, or down */
static void team_up(void)
{
    u16 k = this_kong();
    if (!pressed(BUTTON_A)) return;
    if (Carried != 0) {
        if (Carried == OtherKong && K_STATE(k) == STATE_TEAM_WALK) request(EVENT_PUT_DOWN);
        return;
    }
    u16 state = K_STATE(other_kong());
    if (state != STATE_FOLLOW_SIDESTEP && state != STATE_FOLLOW) return;
    if (!cannot_team_up()) request(EVENT_TEAM_UP);
}
NATIVE(0xB8C83D, team_up, RTS, 0) { team_up(); }

/* $B8C99A: webs on the way or still there (type $118); $36 = the oldest one that has not been told to go */
#define OldestWeb   W16(0x0036)
#define WEB_AGE(o)  OBJ_42(o)
#define WEB_GOES(o) OBJ_44(o)
enum { TYPE_WEB = 0x0118 };
static u16 count_webs(void)
{
    Tmp32 = Tmp34 = OldestWeb = 0;
    for (u16 o = OBJECTS_FIRST; o != OBJECTS_END; o += OBJECT_SIZE) {
        if (OBJ_TYPE(o) != TYPE_WEB) continue;
        Tmp32++;
        if (WEB_GOES(o) || less(WEB_AGE(o), Tmp34)) continue;
        Tmp34 = WEB_AGE(o);
        OldestWeb = o;
    }
    return Tmp32;
}
NATIVE(0xB8C99A, count_webs, RTS, A) { cpu.a = count_webs(); }

/* a shot's speeds, with Up or Down held also up or down (field $48 of its movement) */
static void aim(u16 across, u16 up, u16 down)
{
    u16 k = this_kong(), shot = other_object(NewObject);
    OBJ_XSPEED(shot) = to_front(k, kong_constant(across));
    if (held(BUTTON_UP)) OBJ_48(shot) = kong_constant(up);
    else if (held(BUTTON_DOWN)) OBJ_48(shot) = kong_constant(down);
}
/* $B8C96A */
static void aim_web(void) { aim(KC_WEB_VX, KC_WEB_UP, KC_WEB_DOWN); }
NATIVE(0xB8C96A, aim_web, RTS, 0) { aim_web(); }

/* $B8C90D: the spider's web that one can stand on. Pressed while a web flies: it stops there. A new one at most every 13 frames; from two on the oldest goes. */
static void web(void)
{
    stand_still(this_kong());
    if (WorldFlags & WORLD_WEB_FLIES) { WorldFlags &= ~WORLD_WEB_FLIES; return; }
    if (WorldFlags & WORLD_WEB_STOPS) return;
    Tmp32 = frames_since(LastWeb);
    if (Tmp32 <= 0x0C) return;
    LastWeb = FrameCounter;
    if (!less(count_webs(), 2)) WEB_GOES(OldestWeb) = 1;        /* if all have been told already, OldestWeb is 0, and this writes to $44, which is scratch */
    if (!spawn(spawn_script(0x98))) return;
    WorldFlags |= WORLD_WEB_FLIES;
    set_new_object_animation(0x02D6);
    queue_effect(0x0547);
    aim_web();
}
NATIVE(0xB8C90D, web, RTS, 0) { ASSUME(cpu.x == CurObject); web(); }        /* both who jump here have just loaded it */

/* $B8CCBE, $B8CCC7: L and R do the same */
static void web_if(u16 button) { if (pressed(button) && MountType == MOUNT_SQUITTER) web(); }
NATIVE(0xB8CCBE, web_l, RTS, 0) { web_if(BUTTON_L); }
NATIVE(0xB8CCC7, web_r, RTS, 0) { web_if(BUTTON_R); }

/* $B8C890: A on an animal: a charge that begins with standing still. The snake's begins as long as A is held; it jumps when the button is let go (area player) */
static void ride_charge(void)
{
    u16 k = this_kong();
    if (MountType == MOUNT_RATTLY) {
        if (!on_ground(k) || K_STATE(k) == STATE_RATTLY_CHARGE) return;
        stand_still(k);
        K_STATE(k) = STATE_RATTLY_CHARGE;
        set_ride_animation(0x86);
        return;
    }
    if (!pressed(BUTTON_A)) return;
    switch (MountType) {
    case MOUNT_RAMBI:
        stand_still(k);                         /* in the air, too, and nothing else then */
        if (!on_ground(k)) return;
        K_STATE(k) = STATE_RIDE_ACT;
        set_ride_animation(0x86);
        break;
    case MOUNT_ENGUARDE:
        stand_still(k);
        K_VY_GOAL(k) = K_VY(k) = 0;
        K_STATE(k) = STATE_ENGUARDE_ACT;
        set_ride_animation(0x86);
        break;
    case MOUNT_SQUITTER:
        web();
        break;
    }
}
NATIVE(0xB8C890, ride_charge, RTS, 0) { ride_charge(); }

/* ---- X, Select, Start ------------------------------------------------------------------------------------------------------------------------------ */

/* $B8C537: gets off; from the parrot only when it has something to stand on (bit 0 of the animal's $4A, probably) */
static void get_off(void)
{
    if (!pressed(BUTTON_X) || MountType == 0 || Mount == 0) return;
    if (MountType == MOUNT_SQUAWKS && !(OBJ_4A(other_object(Mount)) & 1)) return;
    request(EVENT_DISMOUNT);
}
NATIVE(0xB8C537, get_off, RTS, 0) { get_off(); }

/* $B8C559 */
NATIVE(0xB8C559, ask_to_swap, RTS, 0) { request(EVENT_SWAP_LAND); }

static bool partner_is_ready(void) { return state_flags(other_kong()) & SF_FOLLOWS; }
/* $B8CD6F, $B8CDE8: Select: the two change places */
static void swap_on_land(void) { this_kong(); if (pressed(BUTTON_SELECT) && partner_is_ready() && (GameFlags & GF_PARTNER)) request(EVENT_SWAP_LAND); }
static void swap_in_water(void) { if ((GameFlags & GF_PARTNER) && partner_is_ready()) request(EVENT_SWAP_WATER); }
NATIVE(0xB8CD6F, swap_on_land, RTS, 0) { swap_on_land(); }
NATIVE(0xB8CDE8, change_places_in_water, RTS, 0) { swap_in_water(); }

/* $B8CCDD: pause (GameFlags2 bit 4), not while the picture is dark, time is up, or the Kong dies */
static void ask_for_pause(void)
{
    if (!pressed(BUTTON_START)) return;
    if (W16(0x0512) == 0 || (GameFlags & GF_TIME_UP) || K_STATE(active_kong()) == STATE_DYING) return;
    GameFlags2 |= 0x10;
}
NATIVE(0xB8CCDD, ask_for_pause, RTS, 0) { ask_for_pause(); }

/* $B8CD2A: two players as a team: the new one is ready (after 32 frames) */
static void player_is_ready(void)
{
    u16 k = this_kong();
    if (less(K_VAR4A(k), 0x20)) return;
    state_changed();
    GameFlags &= ~GF_WAIT_START;
    end_pause();
    if (water_zone() == WATER_UNDER) { K_VY(k) = K_VY_GOAL(k) = 0; start_swimming(); }
    else if (MountType == 0) K_STATE(k) = STATE_FALL;
    else if (MountType == MOUNT_SQUAWKS) K_STATE(k) = STATE_SQUAWKS;
    else fall_off(k);
}
NATIVE(0xB8CD21, ready_start, RTS, 0) { if (pressed(BUTTON_START)) player_is_ready(); }
NATIVE(0xB8CC87, ready_y, RTS, 0) { if (pressed(BUTTON_Y)) player_is_ready(); }

/* ---- Y: runs, rolls, picks up, throws --------------------------------------------------------------------------------------------------------------- */

/* $B8CC14: runs = Y and Left or Right are held */
static void run_with_y(void)
{
    u16 s = this_state();
    if (S_HELD(s) & (BUTTON_LEFT | BUTTON_RIGHT)) S_FLAGS(s) |= S_RUNS; else S_FLAGS(s) &= ~S_RUNS;
}
NATIVE(0xB8CC14, run_with_y, RTS, 0) { run_with_y(); }
NATIVE(0xB8CB64, run_only, RTS, 0) { run_with_y(); }
NATIVE(0xB8CC70, run_carrying, RTS, 0) { run_with_y(); }
/* $B8CB80: on ropes Y alone is enough */
static void run_on_rope(void) { S_FLAGS(this_state()) |= S_RUNS; }
NATIVE(0xB8CB80, run_on_rope, RTS, 0) { run_on_rope(); }
/* $B8CF15 */
static void walk_without_y(void) { S_FLAGS(this_state()) &= ~S_RUNS; }
NATIVE(0xB8CF15, walk_without_y, RTS, 0) { walk_without_y(); }

/* $B8CB8C: takes the thing before the Kong: a hit box of its own (number 0), things with bit 0 of OBJ_COLLIDES that stand on something */
static bool pick_up(void)
{
    u16 k = this_kong();
    if (!on_ground(k)) return false;
    u16 partner = K_STATE(other_kong());
    if (partner == STATE_THROWN || partner == STATE_CLIMB_SHOULDERS) return false;
    set_numbered_box(0);
    u16 last = 0, record = 0;
    if (!touches_object(1, &last, &record)) return false;
    u16 thing = other_object(OtherObject);
    if (!stands(thing)) return false;
    Carried = thing;
    OBJ_COLLIDES(thing) &= ~1;
    OBJ_MESSAGE(thing) = MSG_CARRY;
    OBJ_CONTACT(thing) = 0;
    CarryDX = faces_left(k) ? K_X(k) - OBJ_X(thing) : OBJ_X(thing) - K_X(k);
    CarryDY = OBJ_Y(thing) - K_Y(k);
    CarryLayer = -1;
    set_state(k, STATE_CARRY, 0x0F);
    KongHeld &= BUTTON_START | BUTTON_LEFT | BUTTON_RIGHT;
    return true;
}
NATIVE(0xB8CB8C, pick_up, RTS, C) { cpu.c = pick_up(); }

/* $B8CC32: how fast. The fast one: Y was held for 32 frames or more, let go, and pressed again within 20 */
static void begin_roll(void)
{
    u16 k = this_kong(), s = this_state(), speed = KC_ROLL_VX_STANDING;
    K_STATE(k) = STATE_ROLL;
    if (held(BUTTON_LEFT | BUTTON_RIGHT)) {
        speed = KC_ROLL_VX;
        u16 since = frames_since(S_Y_RELEASED(s));
        if (!negative(since) && less(since, 0x14) && (u16)(S_Y_RELEASED(s) - S_Y_PRESSED2(s)) >= 0x20) {
            K_STATE(k) = STATE_ROLL_AGAIN;
            speed = KC_ROLL_VX_FAST;
        }
    }
    S_ROLL_VX(s) = kong_constant(speed);
}
NATIVE(0xB8CC32, begin_roll, RTS, 0) { begin_roll(); }

/* $B8CA07 */
void start_roll_animation(void) { K_VY(this_kong()) = 1; set_animation(0x09); }
NATIVE(0xB8CA07, start_roll_animation, RTS, 0) { start_roll_animation(); }

/* $B8C9C8: Y on foot: picks up, else rolls, also when Y was pressed up to 11 frames ago */
static void pick_up_or_roll(void)
{
    run_with_y();
    if (pick_up()) return;
    u16 k = this_kong(), s = this_state();
    if (negative(K_Y(k) - K_FLOOR_Y(k)) || (K_ANIM_FLAGS(k) & AFLAG_NO_ROLL)) return;
    if (!pressed(BUTTON_Y) && !less(frames_since(S_Y_PRESSED(s)), 0x0C)) return;
    begin_roll();
    S_ROLL_START(s) = S_Y_PRESSED(s);
    start_roll_animation();
}
NATIVE(0xB8C9C8, pick_up_or_roll, RTS, 0) { pick_up_or_roll(); }

/* $B8CA68: while rolling */
static void roll_again(void)
{
    if (pick_up()) return;
    if (pressed(BUTTON_Y) && K_STATE(this_kong()) != STATE_ROLL_HIT) K_STATE(CurObject) = STATE_ROLL_AGAIN;
    run_with_y();
}
NATIVE(0xB8CA68, roll_again, RTS, 0) { roll_again(); }

/* $B8CA16: Y in the air: Kong 2 spins and falls with 1 pixel per frame, while Y is held. Only in a jump, on the way down, 24 pixels or more above the ground, and Y pressed
 * within the last 16 frames (while it spins, $AE = its animation 0B, there is nothing to do) */
static void spin(void)
{
    run_with_y();
    u16 k = this_kong(), s = this_state();
    if (K_ANIM(k) == 0x00AE || negative(K_VY(k)) || K_STATE(k) != STATE_JUMP) return;
    u16 above = K_FLOOR_Y(k) - K_Y(k);
    if (!negative(above) && less(above, 0x18)) return;
    if (s != KONG2_STATE || frames_since(S_Y_PRESSED(s)) >= 0x10) return;
    S_FALL_MAX(s) = kong_constant(KC_SPIN_FALL_MAX);
    K_VY(k) = kong_constant(KC_SPIN_VY);
    set_animation(0x0B);
}
NATIVE(0xB8CA16, spin, RTS, 0) { spin(); }

static void strike_again(void) { WorldFlags |= WORLD_AGAIN; }

/* $B8CB05 */
void strike_riding(void)
{
    u16 k = this_kong();
    if (S_ANIM(this_state()) == 0x8E) { strike_again(); return; }
    K_STATE(k) = STATE_RIDE_ACT_AIR;
    set_ride_animation(0x8B);
    turn_to_goal_speed();
}
/* what the two strikes leave in A is read later by mistake (the test at the end of a Kong's turn, area player): 1, or the last value of the turning */
static void after_strike(bool again) { cpu.a = again ? 1 : K_VX_GOAL(CurObject) ? K_ATTR(CurObject) : 0; }
NATIVE(0xB8CB05, strike_riding, RTS, A) { bool again = S_ANIM(this_state()) == 0x8E; strike_riding(); after_strike(again); }

/* the spider's shot: at least 17 frames after the last, at most 3 on the way */
static void shoot(void)
{
    Tmp32 = frames_since(LastShot);
    if (kong_constant(KC_SHOT_PAUSE) >= Tmp32) return;
    LastShot = FrameCounter;
    if (less(kong_constant(KC_SHOTS_MOST) - 1, WebShots)) return;
    if (!spawn(0x1B06)) return;
    WebShots++;
    queue_effect(0x0546);
    aim(KC_SHOT_VX, KC_SHOT_UP, KC_SHOT_DOWN);
}

/* $B8CA87: Y on an animal; the snake and the swordfish have nothing here */
static void ride_y(void)
{
    run_with_y();
    if (!pressed(BUTTON_Y)) return;
    if (MountType == MOUNT_RAMBI) strike_riding();
    else if (MountType == MOUNT_SQUITTER) shoot();
}
NATIVE(0xB8CA87, ride_y, RTS, 0) { ride_y(); }

/* $B8CB35: the parrot shoots (its animation makes the egg) */
static void parrot_shoots(void)
{
    run_with_y();
    if (!pressed(BUTTON_Y)) return;
    this_kong();
    u16 animation = S_ANIM(CurState);
    if (animation == 0x88 || animation == 0x8D) strike_again(); else set_ride_animation(0x86);
}
NATIVE(0xB8CB35, parrot_shoots, RTS, 0) { parrot_shoots(); }

/* $B8CC93 */
void stab_swimming(void)
{
    if (S_ANIM(this_state()) == 0x8F) { strike_again(); return; }
    set_ride_animation(0x8B);
    K_VY(this_kong()) = 0;
    turn_to_goal_speed();
}
NATIVE(0xB8CC93, stab_swimming, RTS, A) { bool again = S_ANIM(this_state()) == 0x8F; stab_swimming(); after_strike(again); }

/* $B8CC74: B or Y; the press is used up, for B and Y both come here */
static void enguarde_y(void)
{
    u16 buttons = KongPressed & (BUTTON_B | BUTTON_Y);
    if (!buttons) return;
    KongPressed ^= buttons;
    stab_swimming();
}
NATIVE(0xB8CC74, enguarde_y, RTS, 0) { enguarde_y(); }

/* $B8CB68 */
static void team_throw(void) { if (pressed(BUTTON_Y)) set_state(this_kong(), STATE_TEAM_THROW, 0x26); }
NATIVE(0xB8CB68, team_throw, RTS, 0) { team_throw(); }

/* $B8CF23: Y was let go: the thing in the hands is thrown, or with Down put down */
static void let_go_of_thing(void)
{
    u16 k = this_kong();
    if (K_ANIM_FLAGS(k) & AFLAG_LETS_GO) return;
    set_animation(held(BUTTON_DOWN) && on_ground(k) ? 0x13 : 0x14);
}
NATIVE(0xB8CF23, let_go_of_thing, RTS, 0) { let_go_of_thing(); }
