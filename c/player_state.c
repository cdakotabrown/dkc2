/* The Kongs, 3: what a Kong does in each of its 128 states, $B89670-$B8B515. A state's routine reads the pad (only the active Kong's), moves the Kong,
 * and ends with one of the finish routines, which leave through jml [$05A9] to the next object. docs/player.md */
#include "player_ext.h"

static void set_state(u16 k, u16 state, u16 animation) { K_STATE(k) = state; set_animation(animation); }
static void stand_still(u16 k) { K_VX(k) = K_VX_GOAL(k) = K_VY(k) = 0; }
static void camera_centre(void) { PushX = PushY = 0; }
static bool partner_there(void) { return GameFlags & GF_PARTNER; }
static void normal_fall(void) { normal_fall_max(); falling_gravity(); }

/* ---- the end of a Kong's turn ----------------------------------------------------------------------------- */

/* $B89979 */
static void finish(void) { cpu.db = 0xB8; }
NATIVE(0xB89979, finish_kong, OBJ, 0) { finish(); }

/* $B89975: with its body for the collision */
static void finish_with_body(void)
{
    /* Bug: the original looks for a box already made in this frame with "bit $09A7" and whatever is in A. $09A7 is cleared before the objects run, so this
     * only counts when Kong 2 has become the active one in its own turn, after Kong 1 (changing places): then A decides between $09A3 and $09AB.
     * So every state must leave the original's A here. */
    ASSUME(W16(0x0D5E) == 0 || is_object(W16(0x0D5E)));         /* bank $BE stores only the object being run there; body_box() makes a box for it, too */
    body_box();
    finish();
}
NATIVE(0xB89975, finish_with_body, OBJ, 0) { finish_with_body(); }

/* $B8996E: the active Kong */
static void finish_active(void)
{
    NewHook = 0;
    K_HIT(this_kong()) = 0;
    finish_with_body();
}
NATIVE(0xB8996E, finish_active, OBJ, 0) { finish_active(); }

/* $B8997E: either of them */
static void finish_either(void) { if (CurObject == ActiveKong) finish_active(); else finish(); }
NATIVE(0xB8997E, finish_either, OBJ, 0) { finish_either(); }

/* ---- moving ------------------------------------------------------------------------------------------------- */

/* $B89987: which constant says how fast K_VX follows its goal: worse on ice, in a current, and for each animal its own. Result: offset for kong_constant(). */
static u16 curve_constant(void)
{
    u16 slippery = LevelFeatures & 0x3000;
    if (MountType != 0 && (MountType == MOUNT_SQUAWKS || !slippery)) {
        if (MountType == MOUNT_SQUAWKS && Mount == 0) return KC_CURVE_SQUAWKS;
        return (u16)(MountType + 0x30) >> 1;
    }
    u16 k = this_kong();
    if (!slippery || !(K_TOUCH(k) & 0x1001)) return KC_CURVE_NORMAL;
    u16 curve = KC_CURVE_ICE;
    if (slippery & 0x2000)                  /* in the current; standing still exactly at the water's height: another one */
        curve = K_Y(k) == WaterY && K_VX_GOAL(k) == 0 ? KC_CURVE_WATERLINE : KC_CURVE_CURRENT;
    return S_FLAGS(this_state()) & 4 ? curve + 2 : curve;
}
NATIVE(0xB89987, curve_constant, RTS, Y) { cpu.y = curve_constant(); }

static void approach_goal(void) { approach_vx(kong_constant(curve_constant())); }

/* $B89966 */
static void show(void) { blink(); animate(); cpu.x = CurObject; }
NATIVE(0xB89966, show, RTS, A | X) { show(); }
/* $B89963 */
static void check_death_and_show(void) { die_below_picture(); show(); }
NATIVE(0xB89963, check_death_and_show, RTS, A | X) { check_death_and_show(); }
/* $B89960 */
static void end_of_move(void) { edges_of_picture(); check_death_and_show(); }
NATIVE(0xB89960, end_of_move, RTS, A | X) { end_of_move(); }
/* $B89957 */
static void move_on_ground(void) { slope_speed(); move_and_collide(); note_camera_ground(); end_of_move(); }
NATIVE(0xB89957, move_on_ground, RTS, A | X) { move_on_ground(); }
/* $B8994F */
static void move_without_gravity(void) { approach_goal(); move_on_ground(); }
NATIVE(0xB8994F, move_without_gravity, RTS, A | X) { move_without_gravity(); }
/* $B8994C: the usual frame of movement */
static void move(void) { apply_gravity(); move_without_gravity(); }
NATIVE(0xB8994C, move, RTS, A | X) { move(); }

/* $B89933: the same without looking at death, picture's edge and camera */
static void move_unwatched(void) { apply_gravity(); approach_goal(); slope_speed(); move_and_collide(); show(); }
NATIVE(0xB89933, move_unwatched, RTS, A) { move_unwatched(); }

/* $B89928 */
static void drift(void) { move_free(); blink(); animate_keeping_state(); }
NATIVE(0xB89928, drift, RTS, A) { drift(); }

static void look_and_fall(void) { turn_to_goal_speed(); end_of_rise(); }

/* ---- on foot, in the air -------------------------------------------------------------------------------------- */

static void state_walk(void)                /* 00 */
{
    read_pad(0x00);
    walk_off_edge();
    move();
    check_places();
    finish_active();
}
NATIVE(0xB899ED, state_walk, OBJ, 0) { state_walk(); }

static void state_fall(void)                /* 01, 06 */
{
    read_pad(0x01);
    look_and_fall();
    move();
    look_for_rope();
    check_places();
    finish_active();
}
NATIVE(0xB899FF, state_fall, OBJ, 0) { state_fall(); }
NATIVE(0xB89A83, state_jump, OBJ, 0) { state_fall(); }

/* $B89A4A: on the steepest kind of slope a roll keeps to the ground */
static void press_roll_down(void)
{
    u16 k = this_kong();
    if ((K_TILE(k) & TILE_SLOPE) == 6 && (K_TOUCH(k) & TOUCH_GROUND)) K_VY(k) = 0x0100;
}
NATIVE(0xB89A4A, press_roll_down, RTS, 0) { press_roll_down(); }

/* 02, 03, 19: for S_ROLL_TIME frames after the press of Y the roll does not fall: it goes on level over an edge */
static void state_roll(void)
{
    read_pad(0x03);
    turn_to_goal_speed();
    u16 s = this_state();
    if ((u16)(FrameCounter - S_ROLL_START(s)) < S_ROLL_TIME(s)) {
        K_VY(this_kong()) = 0;
        move_without_gravity();
    } else {
        roll_over_edge();
        move();
    }
    press_roll_down();
    check_places();
    finish_active();
}
NATIVE(0xB89A17, state_roll, OBJ, 0) { state_roll(); }
NATIVE(0xB89A62, state_roll_again, OBJ, 0) { state_roll(); }
NATIVE(0xB89ED8, state_roll_hit, OBJ, 0) { state_roll(); }

static void state_04(void) { read_pad(0x02); move(); check_places(); finish_active(); }
NATIVE(0xB89A64, state_04, OBJ, 0) { state_04(); }

static void state_dying(void) { read_pad(0x04); K_VX_SLOPE(this_kong()) = 0; move(); finish_active(); }      /* 05 */
NATIVE(0xB89A73, state_dying, OBJ, 0) { state_dying(); }

static void state_duck(void) { read_pad(0x05); move(); finish_active(); }        /* 07 */
NATIVE(0xB89A86, state_duck, OBJ, 0) { state_duck(); }

static void state_fly_free(void) { read_pad(0x06); move_and_collide(); animate(); finish_active(); }       /* 08 */
NATIVE(0xB89A92, state_fly_free, OBJ, 0) { state_fly_free(); }

/* 0F, 20 */
static void state_0f(void) { read_pad(0x12); touch_ground_here(); end_of_move(); finish_active(); }
NATIVE(0xB89BE7, state_0f, OBJ, 0) { state_0f(); }
static void state_20(void) { touch_ground_here(); end_of_move(); finish_active(); }
NATIVE(0xB8A07C, state_20, OBJ, 0) { state_20(); }

static void state_slope_fall(void) { read_pad(0x01); end_of_rise(); move(); finish_active(); }              /* 14 */
NATIVE(0xB89E6B, state_slope_fall, OBJ, 0) { state_slope_fall(); }

static void state_stomp_bounce(void)        /* 15 */
{
    read_pad(0x0C);
    apply_gravity();
    curve_constant();                       /* the original asks and then takes 3 */
    approach_vx(3);
    move_on_ground();
    look_for_rope();
    check_places();
    finish_active();
}
NATIVE(0xB89E7A, state_stomp_bounce, OBJ, 0) { state_stomp_bounce(); }

static void state_3f(void) { read_pad(0x0A); look_and_fall(); move(); finish_active(); }
NATIVE(0xB8AA3E, state_3f, OBJ, 0) { state_3f(); }

static void state_shot_fall(void)           /* 58 */
{
    read_pad(0x0C);
    apply_gravity();
    approach_goal();
    slope_speed();
    move_free();
    note_camera_ground();
    end_of_move();
    finish_active();
}
NATIVE(0xB8AE63, state_shot_fall, OBJ, 0) { state_shot_fall(); }

static void state_hit_fall(void)            /* 59: through the ground, out of the picture */
{
    read_pad(0x20);
    apply_gravity();
    approach_goal();
    slope_speed();
    move_free();
    K_TOUCH(this_kong()) = 0;
    check_death_and_show();
    finish_active();
}
NATIVE(0xB8AE83, state_hit_fall, OBJ, 0) { state_hit_fall(); }

static void state_stunned(void) { read_pad(0x0C); move(); finish_active(); }     /* 5A */
NATIVE(0xB8AEA4, state_stunned, OBJ, 0) { state_stunned(); }

static void state_got_off(void)             /* 3A */
{
    look_and_fall();
    apply_gravity();
    approach_goal();
    slope_speed();
    move_free();
    end_of_move();
    look_for_rope();
    finish_active();
}
NATIVE(0xB8A86C, state_got_off, OBJ, 0) { state_got_off(); }

/* ---- barrels in the hands, the other Kong on the shoulders ------------------------------------------------------ */

/* $B89BB4: end of the three states with something in the hands */
static void after_carrying(void)
{
    if (Carried == 0) start_falling(CurObject);
    else if (on_honey_floor()) request_a(EVENT_HONEY_FLOOR);
    else check_water();
    finish_active();
}
NATIVE(0xB89BB4, after_carrying, OBJ, 0) { ASSUME(cpu.x == this_kong()); after_carrying(); }      /* X as animate() leaves it */

static void state_carry(void)               /* 0C */
{
    read_pad(0x09);
    walk_off_edge();
    move();
    if ((cpu.a = K_STATE(this_kong())) == STATE_CARRY) after_carrying();
    else finish_active();
}
NATIVE(0xB89B9C, state_carry, OBJ, 0) { state_carry(); }

static void state_carry_air(void) { read_pad(0x0A); look_and_fall(); move(); after_carrying(); }           /* 0D, 0E */
NATIVE(0xB89BD3, state_carry_fall, OBJ, 0) { state_carry_air(); }
NATIVE(0xB89BE4, state_carry_jump, OBJ, 0) { state_carry_air(); }

static void state_team_walk(void) { read_pad(0x0F); walk_off_edge(); move(); keep_carried(); check_water(); finish_active(); }    /* 17 */
NATIVE(0xB89EB9, state_team_walk, OBJ, 0) { state_team_walk(); }

static void state_on_shoulders(void) { animate(); keep_carried(); finish(); }    /* 18 */
NATIVE(0xB89ECE, state_on_shoulders, OBJ, 0) { state_on_shoulders(); }

static void state_team_air(void) { read_pad(0x10); look_and_fall(); move(); keep_carried(); check_water(); finish_active(); }     /* 1A, 1B */
NATIVE(0xB89EDB, state_team_fall, OBJ, 0) { state_team_air(); }
NATIVE(0xB89EF3, state_team_jump, OBJ, 0) { state_team_air(); }

static void land(void) { after_landing(); finish_active(); }

static void state_team_bounce(void) { if (K_TOUCH(this_kong()) & 0x0303) land(); else state_team_air(); }    /* 1C */
NATIVE(0xB89EF6, state_team_bounce, OBJ, 0) { state_team_bounce(); }

static void state_team_throw(void) { read_pad(0x11); touch_ground_here(); end_of_move(); keep_carried(); finish_active(); }       /* 23 */
NATIVE(0xB8A174, state_team_throw, OBJ, 0) { state_team_throw(); }

/* 2C: the thrower stands until the other one is back or lost */
static void state_thrower_waits(void) { GameFlags |= 1; read_pad(0x0C); end_of_move(); touch_ground_here(); finish_active(); }
NATIVE(0xB8A4DC, state_thrower_waits, OBJ, 0) { state_thrower_waits(); }

/* $B8A049: 16 pixels away from the left and right edge */
static void thrown_stays_in_picture(void)
{
    u16 k = this_kong(), over = K_X(k) - CameraX - 0x10;
    if (!(over & 0x8000)) {
        over -= 0xE0;
        if (over & 0x8000) return;
    }
    K_X(k) -= over;
    K_VX(k) = K_VX_GOAL(k) = 0;
}
NATIVE(0xB8A049, thrown_stays_in_picture, RTS, 0) { thrown_stays_in_picture(); }

/* $B8A06B: more than 32 pixels below the picture */
static bool thrown_below_picture(void) { return !less(K_Y(this_kong()) - CameraY, 0x0100); }
NATIVE(0xB8A06B, thrown_below_picture, RTS, C) { cpu.c = thrown_below_picture(); }

/* $B8A101: runs back on a new trail, from the edge of the picture at the farthest */
static void thrown_comes_back(void)
{
    u16 k = this_kong();
    K_STATE(k) = STATE_CATCH_UP;
    u16 left = CameraX - 0x10, right = CameraX + 0x0110;
    if (!less(left, K_X(k))) K_X(k) = left;
    if (less(right, K_X(k))) K_X(k) = right;
    new_trail(0x1F, 0x1C, 0);
    come_up_shoulders();
}
NATIVE(0xB8A101, thrown_comes_back, RTS, 0) { thrown_comes_back(); }

static void normal_gravity(void) { S_GRAVITY(this_state()) = kong_constant(KC_GRAVITY); S_FALL_MAX(this_state()) = kong_constant(KC_FALL_MAX); }

static void state_thrown(void)              /* 1F */
{
    normal_gravity();
    apply_gravity();
    approach_vx(7);
    move_and_collide();
    animate();
    attack_box(0x0A);
    other_body_box();
    u16 k = this_kong();
    if (K_TOUCH(k) & 0x0101) {
        K_VX(k) = 0;
        K_STATE(k) = STATE_THROWN_LANDED;
        K_VAR42(k) = 0x40;
        set_animation(0x28);
    } else {
        thrown_stays_in_picture();
        if (thrown_below_picture()) thrown_comes_back();
    }
    finish();
}
NATIVE(0xB89FEA, state_thrown, OBJ, 0) { state_thrown(); }

/* $B8A0D5 */
static bool active_one_is_here(void)
{
    u16 o = other_kong(), a = active_kong();
    return less(distance(K_X(a), K_X(o)), 0x10) && less(distance(K_Y(a), K_Y(o)), 0x20);
}
NATIVE(0xB8A0D5, active_one_is_here, RTS, C) { cpu.c = active_one_is_here(); }

static void state_thrown_landed(void)       /* 21 */
{
    apply_gravity();
    approach_vx(7);
    move_and_collide();
    animate();
    u16 k = this_kong();
    if (!(K_TOUCH(k) & TOUCH_PIT) && (K_TILE(k) & TILE_PIT) && (K_TOUCH(k) & 0x1001) == TOUCH_GROUND) request(EVENT_THROWN_LOST);
    else {
        other_body_box();
        if (active_one_is_here() || K_STATE(active_kong()) == STATE_CAUGHT) thrown_comes_back();
    }
    finish();
}
NATIVE(0xB8A085, state_thrown_landed, OBJ, 0) { state_thrown_landed(); }

/* $B8A4B1 */
static bool near_the_active_one(void)
{
    u16 k = this_kong(), a = active_kong();
    return less(distance(K_X(a), K_X(k)), 0x20) && less(distance(K_Y(a), K_Y(k)), 0x20);
}
NATIVE(0xB8A4B1, near_the_active_one, RTS, C) { cpu.c = near_the_active_one(); }

/* 2B: left and right steer the thrown Kong. On the way down it is caught again near the thrower; on the ground the thrower goes to it. */
static void state_thrown_steer(void)
{
    S_GRAVITY(this_state()) = kong_constant(KC_THROWN_GRAVITY);
    S_FALL_MAX(this_state()) = kong_constant(KC_FALL_MAX);
    apply_gravity();
    u16 k = this_kong();
    KongHeld = S_HELD(active_state());
    if (KongHeld & 0x0300) {
        u16 v = kong_constant(KC_THROWN_VX);
        K_VX_GOAL(k) = KongHeld & 0x0200 ? -v : v;
    } else K_VX_GOAL(k) = 0;
    approach_vx(kong_constant(KC_THROWN_CURVE));
    thrown_stays_in_picture();
    if (W16(0x08A8) == 0x02 || W16(0x08A8) == 0x11 || LevelNumber == 0xB9) {       /* levels with a ceiling at height $108 */
        if ((K_VY(k) & 0x8000) && !less(0x0108, K_Y(k))) { K_Y(k) = 0x0108; K_VY(k) = 0; }
    }
    move_and_collide();
    animate();
    attack_box(0x0A);
    other_body_box();
    k = this_kong();
    if (K_VY(k) & 0x8000) { finish(); return; }
    if (near_the_active_one()) { request(EVENT_CATCH_THROWN); finish(); return; }
    if ((K_TOUCH(k) & 0x0101) == 0x0101) {
        K_VX(k) = K_VX_GOAL(k) = 0;
        K_HITTABLE(k) &= 0xFFF7;
        set_state(k, STATE_2D, 0x01);
        new_trail(0x1F, 0x1C, 0);
        select_active_kong();
        K_STATE(this_kong()) = STATE_2E;
        K_HITTABLE(this_kong()) = 0;
        set_animation(0x1C);
        select_other_kong();
    } else if (thrown_below_picture()) {
        if (K_STATE(active_kong()) == STATE_THROWER_WAITS) K_STATE(active_kong()) = STATE_FALL;
        thrown_comes_back();
    }
    finish();
}
NATIVE(0xB8A3B3, state_thrown_steer, OBJ, 0) { state_thrown_steer(); }

static void state_2d(void) { finish(); }
NATIVE(0xB8A4F1, state_2d, OBJ, 0) { state_2d(); }

/* the trail of the second Kong, in bank $7F: 32 places as x, y; it is written at TrailWrite and followed at TrailRead */
#define TRAIL_X(i) W16(0x1A532 + (i))
#define TRAIL_Y(i) W16(0x1A572 + (i))

/* 2E: the thrower goes backwards along the trail to the place where the other one stands */
static void state_2e(void)
{
    animate();
    GameFlags |= 1;
    u16 k = this_kong(), o = other_kong(), at = (TrailWrite - 2) & 0x3F;
    if (at != TrailRead) {
        TrailWrite = at;
        K_X(k) = TRAIL_X(at);
        cpu.a = K_Y(k) = TRAIL_Y(at);
        finish_active();
        return;
    }
    K_STATE(k) = STATE_WALK;
    K_VX(k) = K_VX_GOAL(k) = 0;
    K_HITTABLE(k) = 0x1E;
    K_LAYER(o) = LAYER_FOLLOWER;
    K_X(k) = K_X(o);
    K_Y(k) = K_Y(o);
    K_STATE(o) = STATE_FOLLOW;
    new_trail(0x1F, 3, 0);
    land();
}
NATIVE(0xB8A4F4, state_2e, OBJ, 0) { state_2e(); }

/* 40: the second Kong climbs; at the trail's end it is up */
static bool trail_at_end(void) { return ((TrailRead + 2) & 0x3F) == TrailWrite; }

static void state_climb_shoulders(void)
{
    FollowFlags |= 2;
    step_on_trail();
    animate();
    if (trail_at_end()) request(EVENT_ON_SHOULDERS);
    finish();
}
NATIVE(0xB8AA50, state_climb_shoulders, OBJ, 0) { state_climb_shoulders(); }

/* 76: hops down behind the active one, who can move again then */
static void state_put_down(void)
{
    u16 k = this_kong(), v = K_VY(k) + 0x60;
    if (!(v & 0x8000) && v >= 0x0600) v = 0x0600;
    K_VY(k) = v;
    move_free();
    k = this_kong();
    if ((K_VY(k) & 0x8000) || less(K_Y(k), K_Y(active_kong()))) { blink(); animate_keeping_state(); finish(); return; }
    K_STATE(k) = STATE_FOLLOW;
    K_LAYER(k) = LAYER_FOLLOWER;
    new_trail(0x1F, 3, 0);
    K_LAYER(active_kong()) = LAYER_ACTIVE;
    select_active_kong();
    start_falling(CurObject);
    select_other_kong();
    finish();
}
NATIVE(0xB8B2A1, state_put_down, OBJ, 0) { state_put_down(); }

static void state_put_down_wait(void) { touch_ground_here(); finish_with_body(); }                         /* 7E */
NATIVE(0xB8B4A4, state_put_down_wait, OBJ, 0) { state_put_down_wait(); }

/* ---- the second Kong follows --------------------------------------------------------------------------------------- */

static void state_absent(void) { finish_with_body(); }          /* 13 */
NATIVE(0xB89E64, state_absent, OBJ, 0) { state_absent(); }

static void state_follow(void)              /* 22 */
{
    step_on_trail();
    trail_animation();
    trail_sidestep();
    animate();
    finish();
}
NATIVE(0xB8A164, state_follow, OBJ, 0) { state_follow(); }

static void state_catch_up(void)            /* 29 */
{
    FollowFlags |= 2;
    step_on_trail();
    animate();
    if (trail_at_end()) K_STATE(this_kong()) = STATE_FOLLOW;
    finish();
}
NATIVE(0xB8A32D, state_catch_up, OBJ, 0) { state_catch_up(); }

/* 2A: ends when the first Kong moves ($0D6E: TrailWrite when it began) */
static void state_follow_sidestep(void)
{
    normal_gravity();
    apply_gravity();
    approach_trail_x();
    if (Tmp34 >> 3 == 0) trail_look_back();                     /* less than 8 pixels away (or the old $34, when it is there) */
    trail_turn();
    move_and_collide();
    animate();
    u16 k = this_kong();
    if (W16(0x0D6E) != TrailWrite) {
        K_STATE(k) = STATE_FOLLOW;
        new_trail(0x1F, 3, 0);
    } else if (SavedXFrac == K_X(k)) change_animation(0x01);
    finish();
}
NATIVE(0xB8A352, state_follow_sidestep, OBJ, 0) { state_follow_sidestep(); }

/* A field of the object that K_VAR42 names. Bug: request 13 (into a barrel) brings a Kong into state 2F and request 21 into state 67 without writing K_VAR42, so
 * what an earlier state left there, a count for example, is taken for an address. Read as the original does, with the data bank as it is: $B8, but $B5 when
 * at_honey_wall() has looked at the map just before. */
static u32 named_field(u16 object, int field)
{
    ASSUME(object + 0x4C <= 0x100 || object >= 0x200);      /* not the stack page, where the return addresses are that the C does not have; counts end at $A0 */
    return ((u32)cpu.db << 16) + field + object;
}
static void go_where(u16 object) { u16 k = this_kong(); K_X(k) = mem16(named_field(object, 6)); K_Y(k) = mem16(named_field(object, 0x0A)); finish(); }

static void state_held_by(void) { go_where(K_VAR42(this_kong())); }                /* 2F */
NATIVE(0xB8A55B, state_held_by, OBJ, 0) { state_held_by(); }
static void state_stick_to_active(void) { go_where(ActiveKong); }                /* 31 */
NATIVE(0xB8A62D, state_stick_to_active, OBJ, 0) { state_stick_to_active(); }

static void state_32(void)
{
    step_on_trail();
    trail_animation();
    animate();
    if (trail_at_end() && K_STATE(active_kong()) == STATE_BALLOON_LIFT) {
        K_PICTURE(this_kong()) = 0;
        K_ANIM_STEP(this_kong()) = 0;
        K_STATE(this_kong()) = STATE_STICK_TO_ACTIVE;
    }
    finish();
}
NATIVE(0xB8A63F, state_32, OBJ, 0) { state_32(); }

/* $B8A5F0 */
static u16 faster(u16 v) { v += 0x60; return less(v, 0x0A00) ? v : 0x0A00; }
NATIVE(0xB8A5F0, faster, RTS, A | X) { cpu.a = faster(cpu.a); }

/* $B8A5FE: position $36 (fraction) $38 (pixel) comes nearer to $32/$34 by $3A-$3D and does not go past its pixel */
static void step_to_place(void)
{
    u16 to = Tmp34;
    u32 at = W16(0x38) * 0x10000u + W16(0x36), step = W16(0x3C) * 0x10000u + W16(0x3A);
    bool up = W16(0x38) < to;
    at = up ? at + step : at - step;
    W16(0x36) = at;
    W16(0x38) = at >> 16;
    if (up ? W16(0x38) >= to : W16(0x38) < to) W16(0x38) = to;
}
NATIVE(0xB8A5FE, step_to_place, RTS, X | Y) { step_to_place(); }

static void step_to_other(u16 at, u16 to, u16 speed)            /* at, to: a fraction and the pixel behind it */
{
    Tmp32 = W16(to);
    Tmp34 = W16(to + 2);
    W16(0x36) = W16(at);
    W16(0x38) = W16(at + 2);
    W16(0x3A) = 0;
    W16(0x3C) = 0;
    W16(0x3B) = speed;
    step_to_place();
    W16(at) = W16(0x36);
    W16(at + 2) = W16(0x38);
}

/* $B8A592 */
static void fly_to_other(void)
{
    u16 k = this_kong(), o = other_kong();
    K_VX(k) = faster(K_VX(k));
    K_VY(k) = faster(K_VY(k));
    step_to_other(k + 0x04, o + 0x04, K_VX(k));
    step_to_other(k + 0x08, o + 0x08, K_VY(k));
}
NATIVE(0xB8A592, fly_to_other, RTS, 0) { fly_to_other(); }

static void state_fly_to_other(void) { GameFlags |= 1; fly_to_other(); animate(); finish_active(); }       /* 30 */
NATIVE(0xB8A56C, state_fly_to_other, OBJ, 0) { state_fly_to_other(); }

/* ---- a Kong is hit and the other takes over ----------------------------------------------------------------------------- */

static void state_hurt(void) { GameFlags |= 1; read_pad(0x0C); move_unwatched(); finish_active(); }         /* 24 */
NATIVE(0xB8A19E, state_hurt, OBJ, 0) { state_hurt(); }

/* $B8A203: counts in K_VAR42 the frames in which the Kong has moved less than 4 pixels */
static void count_when_stuck(void)
{
    u16 k = cpu.x = this_kong();
    if (less(distance(K_VAR44(k), K_X(k)), 4)) { K_VAR42(k)++; return; }
    K_VAR42(k) = 0;
    K_VAR44(k) = K_X(k);
}
NATIVE(0xB8A203, count_when_stuck, RTS, X) { count_when_stuck(); }

static void state_hurt_run(void)            /* 25: jumps at walls; gives up after 8 frames at the same place */
{
    GameFlags |= 1;
    if (out_of_picture()) { go_absent(this_kong()); finish(); return; }
    u16 k = this_kong();
    K_HITTABLE(k) = 0;
    if ((K_TOUCH(k) & 0x0203) == 0x0003) K_VY(k) = 0xF800;
    K_VX(k) = K_VX_GOAL(k) = kong_constant(KC_FLEE_VX);
    move_unwatched();
    count_when_stuck();
    k = this_kong();
    if (!less(K_VAR42(k), 8)) { stand_still(k); set_state(k, STATE_RUN_AWAY, 0x2A); }
    finish();
}
NATIVE(0xB8A1B0, state_hurt_run, OBJ, 0) { state_hurt_run(); }

static void state_run_away(void)            /* 28 */
{
    if (out_of_picture()) { go_absent(this_kong()); return; }
    move_free();
    show();
}
NATIVE(0xB8A312, state_run_away, OBJ, 0) { state_run_away(); }

static void state_takeover_wait(void)       /* 26 */
{
    u16 k = this_kong();
    if (--K_VAR42(k) & 0x8000) {
        protect_and_blink();
        K_HITTABLE(k) = 0;
        set_state(k, STATE_TAKEOVER, 0x3D);
    }
    finish();
}
NATIVE(0xB8A21F, state_takeover_wait, OBJ, 0) { state_takeover_wait(); }

/* two players as a team: the game waits until the new one presses Start */
static void wait_for_start(u16 k)
{
    K_STATE(k) = STATE_WAIT_START;
    K_VAR4A(k) = 0;
    pause_objects(7, 0);
}

/* 27: flies to SavedXFrac/SavedYFrac (here pixels) and is the active one from then on, with a jump of 10 pixels per frame */
static void state_takeover(void)
{
    fly_to_saved_place();
    move_x();
    move_y();
    u16 k = this_kong();
    bool there = false;
    if (S_ANIM(active_state()) != 0x29) {                      /* the hurt one's animation is over */
        Tmp32 = distance(K_VY(k), 0);
        there = ((distance(K_VX(k), 0) | Tmp32) & 0xFFE0) == 0;
    }
    if (!there) {
        animate();
        K_HITTABLE(this_kong()) = 0;
        finish();
        return;
    }
    K_HITTABLE(k) = 0x42;
    K_X(k) = SavedXFrac;
    K_X_FRAC(k) = 0x8000;
    K_Y(k) = SavedYFrac;
    K_Y_FRAC(k) = 0x8000;
    set_animation(0x06);
    GameFlags &= ~GF_PARTNER;
    K_STATE(k) = STATE_JUMP;
    Scratch5E = K_LAYER(k);
    K_LAYER(k) = K_LAYER(active_kong());
    K_LAYER(active_kong()) = Scratch5E;
    swap_active_kong();
    other_kong_palette();
    no_attack_boxes();
    protect_and_blink();
    end_pause();
    K_VX(active_kong()) = SavedVX;
    K_VY(active_kong()) = 0xF600;
    if (water_zone() == WATER_UNDER) K_VY(this_kong()) = 0xFE00;
    if (TwoPlayerMode == 1) wait_for_start(CurObject);
    finish();
}
NATIVE(0xB8A23E, state_takeover, OBJ, 0) { state_takeover(); }

/* 6F, 7D, 7F: the game stands still and the Kong blinks (16 frames shown, 16 hidden) until the other player presses Start.
 * FrameCounter is held: everything that counts by it stands, too. */
static void blink_while_waiting(void)
{
    GameFlags |= GF_WAIT_START;
    FrameCounter--;
    u16 k = this_kong();
    Tmp32 = K_VAR4A(k);
    K_VAR4A(k) = (Tmp32 + 1) & 0x0FFF;
    if (!((K_VAR4A(k) ^ Tmp32) & 0x10)) return;
    if (!(Tmp32 & 0x10)) { K_DRAW(k) = DRAW_HIDDEN; return; }
    play_effect(0x075E);
    K_DRAW(this_kong()) = 0;
}
NATIVE(0xB8B219, blink_while_waiting, OBJ, 0) { blink_while_waiting(); }

static void state_wait_start(void)          /* 6F */
{
    if (!read_pad(0x23)) { blink_while_waiting(); return; }
    play_effect(0x0700);
    K_DRAW(this_kong()) = 0;
}
NATIVE(0xB8B211, state_wait_start, OBJ, 0) { state_wait_start(); }

static void state_caught_wait_start(void)   /* 7D */
{
    read_pad(0x23);
    u16 k = this_kong();
    if (K_STATE(k) == STATE_CAUGHT_WAIT_START) { blink_while_waiting(); return; }
    cpu.a = K_STATE(k) = STATE_CAUGHT;
    K_DRAW(k) = 0;
    finish_active();
}
NATIVE(0xB8B488, state_caught_wait_start, OBJ, 0) { state_caught_wait_start(); }

static void state_wait_start_caught(void)   /* 7F */
{
    read_pad(0x23);
    if (K_STATE(this_kong()) == STATE_WAIT_START_CAUGHT) { blink_while_waiting(); return; }
    start_falling(CurObject);
    cpu.a = K_STATE(this_kong()) = STATE_RELEASED;
    K_DRAW(this_kong()) = 0;
    finish_active();
}
NATIVE(0xB8B4AE, state_wait_start_caught, OBJ, 0) { state_wait_start_caught(); }

/* 3E: 32 frames from the barrel to the active Kong. K_VX and K_VY are here the way in 1/32 of the whole, not speeds; the arc comes on top. */
static u16 over_32(u16 v) { return (u16)((s16)v >> 5); }
NATIVE(0xB8A96F, divide_by_32, RTS, A | X) { cpu.a = over_32(cpu.a); }

/* $B8A984: overwritten by its only caller */
NATIVE(0xB8A984, set_state_2, RTS, 0) { ASSUME(is_kong(cpu.x)); K_STATE(cpu.x) = STATE_ROLL; }

static void state_tag_arc(void)
{
    u16 k = this_kong();
    if (--K_VAR42(k) & 0x8000) {
        K_X(k) = K_VAR48(k);
        K_Y(k) = K_VAR4A(k);
        K_HITTABLE(k) = 0;
        new_trail(0x1F, 3, 0);
        end_pause();
        K_VY(k) = 0;
        set_state(k, STATE_FOLLOW, 0x06);
        finish_active();
        return;
    }
    K_VX(k) += K_VX_GOAL(k);
    K_X(k) = over_32(K_VX(k)) + SavedXFrac;
    K_VY(k) += K_VY_GOAL(k);
    K_Y(k) = over_32(K_VY(k)) + SavedYFrac;
    u16 v = K_VAR46(k) + 0x60;
    if (!(v & 0x8000) && v >= 0x0600) v = 0x0600;
    K_VAR46(k) = v;
    K_VAR44(k) += v;
    u32 y = (W16(k + 0x09) | (u32)W8(k + 0x0B) << 16) + (u32)(s16)K_VAR44(k);      /* 1/256 pixel */
    W16(k + 0x09) = y;
    W8(k + 0x0B) = y >> 16;
    animate();
    finish_active();
}
NATIVE(0xB8A8DA, state_tag_arc, OBJ, 0) { state_tag_arc(); }

/* ---- changing places ----------------------------------------------------------------------------------------------------- */

static void state_swap_land_1(void) { read_pad(0x0C); show(); keep_carried(); finish_active(); }            /* 49 */
NATIVE(0xB8AC06, state_swap_land_1, OBJ, 0) { state_swap_land_1(); }
static void state_swap_land_2(void) { read_pad(0x0C); blink(); keep_carried(); finish(); }                 /* 4A */
NATIVE(0xB8AC19, state_swap_land_2, OBJ, 0) { state_swap_land_2(); }

/* 4B, to SavedXFrac/SavedYFrac (pixels) */
static void state_swap_jump_1(void)
{
    read_pad(0x0C);
    blink();
    move_free();
    u16 k = this_kong();
    bool there = K_VX(k) & 0x8000 ? !less(SavedXFrac, K_X(k)) : less(SavedXFrac, K_X(k));
    if (!there) { animate(); finish_active(); return; }
    K_X(k) = SavedXFrac;
    K_Y(k) = SavedYFrac;
    K_STATE(k)++;
    K_TOUCH(k) = TOUCH_GROUND;
    set_animation(0x4A);
    finish_active();
}
NATIVE(0xB8AC28, state_swap_jump_1, OBJ, 0) { state_swap_jump_1(); }

static void state_swap_done_1(void)         /* 4C: waits for the other one */
{
    read_pad(0x0C);
    if (K_STATE(other_kong()) != STATE_SWAP_DONE_2) { animate(); finish_active(); return; }
    u16 k = this_kong();
    K_LAYER(k) = LAYER_ACTIVE;
    K_STATE(k) = STATE_WALK;
    K_VX(k) = K_VX_GOAL(k) = K_FLOOR_Y(k) = 0;
    K_X_FRAC(k) = K_Y_FRAC(k) = 0x8000;
    K_VY(k) = 0x0600;
    set_animation(0x01);
    K_LAYER(other_kong()) = LAYER_FOLLOWER;
    K_STATE(other_kong()) = STATE_FOLLOW;
    new_trail(0x1F, 3, 0);
    end_pause();
    cpu.a = TrailWrite;
    finish_active();
}
NATIVE(0xB8AC69, state_swap_done_1, OBJ, 0) { state_swap_done_1(); }

static void state_swap_jump_2(void)         /* 4D, to SavedX/SavedY */
{
    read_pad(0x0C);
    u16 k = this_kong(), v = K_VY(k) + 0x50;
    if (!(v & 0x8000) && v >= 0x0800) v = 0x0800;
    K_VY(k) = v;
    move_free();
    k = this_kong();
    if (!less(SavedY, K_Y(k))) { show(); finish(); return; }
    K_Y(k) = SavedY;
    K_X(k) = SavedX;
    K_STATE(k)++;
    set_animation(0x4A);
    finish();
}
NATIVE(0xB8ACC1, state_swap_jump_2, OBJ, 0) { state_swap_jump_2(); }

static void state_swap_done_2(void) { read_pad(0x0C); animate(); finish_active(); }        /* 4E */
NATIVE(0xB8AD02, state_swap_done_2, OBJ, 0) { state_swap_done_2(); }

/* the block of state of the active one: protection goes over to the next one, blinking ends for both */
static void swap_keeping_protection(void)
{
    S_BLINK(active_state()) = 0;
    u16 left = S_PROTECTED(active_state());
    swap_active_kong();
    S_PROTECTED(active_state()) = left;
    S_BLINK(active_state()) = 0;
}

/* $B8B310: under water. Runs in the turn of Kong 2, whichever part it plays; SavedState counts the frames.
 * Bug: of the four saved words only the fraction of x and the pixel of y are put back. */
static void swap_in_water(void)
{
    if ((cpu.a = K_TYPE(this_kong())) != 0xE8 || --SavedState != 0) return;
    swap_keeping_protection();
    select_active_kong();
    u16 k = this_kong();
    K_STATE(k) = STATE_SWIM;
    K_DRAW(k) = 0;
    K_X_FRAC(k) = SavedXFrac;
    K_Y(k) = SavedY;
    K_LAYER(k) = LAYER_ACTIVE;
    set_swim_gravity();
    select_other_kong();
    k = this_kong();
    K_STATE(k) = STATE_FOLLOW;
    K_DRAW(k) = 0;
    K_LAYER(k) = LAYER_FOLLOWER;
    new_trail(0x1F, 0x43, 0);
    other_kong_palette();
}
NATIVE(0xB8B310, swap_in_water, RTS, A) { swap_in_water(); }

static void state_swap_water_1(void) { move_free(); swap_in_water(); finish_active(); }     /* 77 */
NATIVE(0xB8B2FE, state_swap_water_1, OBJ, 0) { state_swap_water_1(); }
static void state_swap_water_2(void) { move_free(); swap_in_water(); finish(); }            /* 78 */
NATIVE(0xB8B307, state_swap_water_2, OBJ, 0) { state_swap_water_2(); }

/* ---- water ------------------------------------------------------------------------------------------------------------------ */

/* $B898C2 */
static void swim(void)
{
    if (water_zone() == WATER_ABOVE) {      /* out of the water */
        u16 k = this_kong();
        if (K_TOUCH(k) & 0x0101) {
            normal_fall_max();
            falling_gravity();
            camera_normal();
            if (MountType != MOUNT_ENGUARDE) { after_landing(); return; }
            cpu.a = K_STATE(this_kong()) = STATE_ENGUARDE_BEACHED;
            K_VX_GOAL(this_kong()) = 0;
            return;
        }
        if (K_VY(k) & 0x8000) K_VY(k) = 0;
        u16 current = WaterCurrent - 1;
        if (!(current & 0x8000)) K_VY(k) = current;
    } else if (hurt_by_water()) return;
    u16 vy = K_VY(this_kong());
    move_and_collide();
    (void)vy;                               /* the original keeps it and does not use it */
    if (K_TOUCH(this_kong()) & TOUCH_GROUND) K_VY(this_kong()) = 0;
    edges_of_picture();
    show();
}
NATIVE(0xB898C2, swim, RTS, A) { swim(); }

/* $B898B5 */
static void swim_with_gravity(void) { apply_gravity(); approach_vx(3); K_VX_SLOPE(this_kong()) = 0; swim(); }
NATIVE(0xB898B5, swim_with_gravity, RTS, A) { swim_with_gravity(); }

static void state_swim(void) { if (!read_pad(0x17)) swim_with_gravity(); finish_active(); }                /* 3D */
NATIVE(0xB8A8CC, state_swim, OBJ, 0) { state_swim(); }

/* the swordfish in front of something it can act on; S_ANIM $8F: it does already */
static bool enguarde_acts(void)
{
    if (S_ANIM(this_state()) == 0x8F) return false;
    search_box(7);
    if (!search_object(0x20)) return false;
    K_VX(this_kong()) = 0;
    stab_swimming();
    cpu.a = K_VX_GOAL(CurObject) != 0 ? K_ATTR(CurObject) : 0;      /* see player_ext.h */
    return true;
}

static void state_enguarde(void)            /* 50, 54 */
{
    if (enguarde_acts()) { finish_active(); return; }
    if (K_STATE(this_kong()) == STATE_ENGUARDE_ACT) {
        if (read_pad(0x0C)) { finish_active(); return; }
        K_VY_GOAL(this_kong()) = 0;
    } else if (read_pad(0x1E)) { finish_active(); return; }
    if (water_zone() == WATER_ABOVE) K_VY_GOAL(this_kong()) = WaterCurrent != 0 ? WaterCurrent : 0x0400;
    approach_vx(3);
    approach_vy(3);
    swim();
    finish_active();
}
NATIVE(0xB8AD2A, state_enguarde, OBJ, 0) { state_enguarde(); }

static void state_enguarde_2(void)          /* 51 */
{
    if (!read_pad(0x1E)) { approach_vx(3); approach_vy(3); swim(); attack_box(6); }
    finish_active();
}
NATIVE(0xB8AD92, state_enguarde_2, OBJ, 0) { state_enguarde_2(); }
NATIVE(0xB8ADE8, enguarde_sword, RTS, A) { attack_box(6); }

static void state_enguarde_dash(void)       /* 52: speed K_VAR42 until a wall */
{
    if (read_pad(0x26)) { finish_active(); return; }
    u16 k = this_kong();
    K_VX(k) = K_VX_GOAL(k) = K_VAR42(k);
    approach_vx(3);
    approach_vy(3);
    swim();
    attack_box(6);
    k = this_kong();
    if ((cpu.a = K_TOUCH(k) & 0x0202) == 0x0202) cpu.a = K_STATE(k) = STATE_ENGUARDE;
    finish_active();
}
NATIVE(0xB8ADAF, state_enguarde_dash, OBJ, 0) { state_enguarde_dash(); }

static void state_enguarde_beached(void)    /* 6C */
{
    if (!enguarde_acts() && !read_pad(0x22)) { move(); check_water(); }
    finish_active();
}
NATIVE(0xB8B199, state_enguarde_beached, OBJ, 0) { state_enguarde_beached(); }

/* ---- the other animals --------------------------------------------------------------------------------------------------------- */

/* $B89AE0: the rhinoceros runs things over, except while its animation $8E runs */
static void rambi_horn(void)
{
    if ((cpu.a = MountType) != MOUNT_RAMBI || (cpu.a = S_ANIM(this_state())) == 0x8E) return;
    attack_box(8);
    cpu.a = K_HITTABLE(this_kong()) |= 0x0800;
}
NATIVE(0xB89AE0, rambi_horn, RTS, A) { rambi_horn(); }

static void state_ride_walk(void)           /* 09 */
{
    if (MountType == MOUNT_RATTLY) {
        read_pad(0x07);
        attack_box(0x0C);
        move();
        check_water();
    } else if (K_HIT(this_kong()) == 2) strike_riding_a();
    else {
        read_pad(0x07);
        walk_off_edge();
        move();
        rambi_horn();
    }
    finish_active();
}
NATIVE(0xB89AA2, state_ride_walk, OBJ, 0) { state_ride_walk(); }

static void state_ride_act(void)            /* 53 */
{
    read_pad(0x0C);
    if (K_HIT(this_kong()) == 2) strike_riding_a();
    else { walk_off_edge(); move(); rambi_horn(); }
    finish_active();
}
NATIVE(0xB8ADF0, state_ride_act, OBJ, 0) { state_ride_act(); }

static void state_ride_fall(void)           /* 0A */
{
    read_pad(0x08);
    look_and_fall();
    move();
    check_water();
    if ((cpu.a = MountType) == MOUNT_RAMBI) attack_box(8);
    finish_active();
}
NATIVE(0xB89B02, state_ride_fall, OBJ, 0) { state_ride_fall(); }

/* $B89B30: level $B2 has a ceiling at height $110 */
static void ceiling_level_b2(void)
{
    u16 k = this_kong();
    if (LevelNumber != 0xB2 || less(0x0110, K_Y(k))) return;
    K_Y(k) = 0x0110;
    if (K_VY(k) & 0x8000) K_VY(k) = 0;
}
NATIVE(0xB89B30, ceiling_level_b2, RTS, 0) { ceiling_level_b2(); }

/* $B89B49: an animal cannot jump out of the top of the level (a height for each animal) or, in two levels, of the picture */
static void ceiling_for_animals(void)
{
    u16 k = this_kong();
    if (LevelNumber == 0x2A || LevelNumber == 0x6E) {
        if ((K_VY(k) & 0x8000) && ((u16)(K_Y(k) - CameraY) & 0x8000)) K_VY(k) = 0;
        return;
    }
    if (!(K_VY(k) & 0x8000)) return;
    Tmp32 = mem16(0xB89B81 + ((u16)(MountType - MOUNT_SQUITTER) >> 1));
    if (LevelNumber == 0x9B) Tmp32 = 0xF8;
    if (less(K_Y(k), Tmp32)) K_VY(k) = 0;
}
NATIVE(0xB89B49, ceiling_for_animals, RTS, 0) { ceiling_for_animals(); }

static void state_ride_jump(void) { ceiling_for_animals(); ceiling_level_b2(); state_ride_fall(); }        /* 0B */
NATIVE(0xB89B27, state_ride_jump, OBJ, 0) { state_ride_jump(); }

static void state_ride_act_air(void) { ceiling_level_b2(); read_pad(0x07); walk_off_edge(); move(); finish_active(); }           /* 57 */
NATIVE(0xB8AE51, state_ride_act_air, OBJ, 0) { state_ride_act_air(); }

static void state_ride_thrown(void)         /* 4F */
{
    read_pad(0x25);
    K_VX(this_kong()) = K_VX_GOAL(this_kong()) = K_VAR42(this_kong());
    move();
    attack_box(8);
    finish_active();
}
NATIVE(0xB8AD0F, state_ride_thrown, OBJ, 0) { state_ride_thrown(); }

static void state_ride_jump_60(void)        /* 60: K_VAR42 frames in the air without moving, then on with the jump */
{
    u16 k = this_kong();
    if (--K_VAR42(k) == 0) { K_STATE(k) = STATE_RIDE_JUMP; state_ride_jump(); return; }
    read_pad(0x08);
    show();
    finish_active();
}
NATIVE(0xB8B008, state_ride_jump_60, OBJ, 0) { state_ride_jump_60(); }

static void state_rattly_charge(void) { read_pad(0x07); move(); check_water(); finish_active(); }          /* 61 */
NATIVE(0xB8B022, state_rattly_charge, OBJ, 0) { state_rattly_charge(); }

static void state_launch_62(void)           /* 62 */
{
    read_pad(0x08);
    rising_gravity();
    S_FLAGS(this_state()) |= 4;
    look_and_fall();
    move();
    finish_active();
}
NATIVE(0xB8B031, state_launch_62, OBJ, 0) { state_launch_62(); }

/* ---- the parrot ---------------------------------------------------------------------------------------------------------------------- */

/* $B89CCD: deadly ground: true (carry), and the hit is on file */
static bool hit_by_deadly_ground(void)
{
    if ((cpu.a = TileBelow & TILE_PIT) == 0 || (cpu.a = K_HITTABLE(this_kong()) & 0x80) != 0) return false;
    create_object(0x36);
    u16 x = cpu.x;                          /* the original keeps what this leaves in X, not the Kong */
    request_a(EVENT_HIT);
    cpu.x = x;
    return true;
}
NATIVE(0xB89CCD, hit_by_deadly_ground, RTS, A | X | C) { ASSUME(cpu.x == CurObject); cpu.c = hit_by_deadly_ground(); }

/* $B89CED: the wings slow down again, to 1.25 times normal at the least */
static void slow_wings(void)
{
    u16 k = this_kong();
    if (K_ANIM_FLAGS(k) & 8) return;
    u16 v = K_ANIM_SPEED(k) - 0x0C;
    K_ANIM_SPEED(k) = less(v, 0x0140) ? 0x0140 : v;
}
NATIVE(0xB89CED, slow_wings, RTS, 0) { slow_wings(); }

/* $B89D07: ... or faster. The original adds with the carry set: $19 a frame, not $18 */
static void fast_wings(void)
{
    u16 k = this_kong(), v = K_ANIM_SPEED(k) + 0x19;
    K_ANIM_SPEED(k) = less(v, 0x0500) ? v : 0x0500;
}
NATIVE(0xB89D07, fast_wings, RTS, 0) { fast_wings(); }

/* $B89C61 */
static void squawks_ceiling(void) { if (less(K_Y(this_kong()), 0x0120)) K_VY(this_kong()) = 0x10; }
NATIVE(0xB89C61, squawks_ceiling, RTS, 0) { squawks_ceiling(); }

/* $B89C70: keeps off the ground and the ceiling: near the ground (40 pixels with a rider, 8 as the parrot itself) it is pushed up by one pixel per
 * frame, off a ceiling it comes back with a little more than its speed */
static void squawks_keeps_off(void)
{
    squawks_ceiling();
    u16 k = this_kong();
    if (!(K_VY(k) & 0x8000)) {
        if ((cpu.a = TileHere & TILE_ROPE) != 0) return;
        Tmp32 = Mount != 0 ? 0x28 : 0x08;
        cpu.a = K_FLOOR_DIST(k);
        if ((K_FLOOR_DIST(k) & 0x8000) || !less(K_FLOOR_DIST(k), Tmp32) || hit_by_deadly_ground()) return;
        cpu.a = K_VY(this_kong()) = 0xFF00;
        return;
    }
    cpu.a = K_FLOOR_DIST(k);
    if (!(K_FLOOR_DIST(k) & 0x8000) || hit_by_deadly_ground() || (cpu.a = TileHere & 0x4000) == 0) return;
    k = this_kong();
    u16 v = -K_VY(k) + 0x20;
    cpu.a = K_VY(k) = less(v, 0x0800) ? v : 0x0800;
}
NATIVE(0xB89C70, squawks_keeps_off, RTS, A) { squawks_keeps_off(); }

/* $B89C4C */
static void move_squawks(void)
{
    apply_gravity();
    approach_goal();
    slope_speed();
    move_and_collide();
    note_camera_ground();
}
NATIVE(0xB89C4C, move_squawks, RTS, 0) { move_squawks(); }

/* $B89C3C */
static void fly_squawks(void)
{
    slow_wings();
    squawks_ceiling();
    move_squawks();
    squawks_keeps_off();
    end_of_move();
}
NATIVE(0xB89C3C, fly_squawks, RTS, A) { fly_squawks(); }

static void state_squawks_land(void)        /* 44: brakes for 60 frames, stands for 30, then puts the Kong down */
{
    u16 k = this_kong();
    if (--K_VAR42(k) & 0x8000) { request_a(EVENT_DISMOUNT); finish_active(); return; }
    if (less(K_VAR42(k), 0x1E)) K_VY(k) = 0;
    read_pad(0x1A);
    fast_wings();
    move();
    TileHere = 0;
    squawks_keeps_off();
    finish_active();
}
NATIVE(0xB8AAE5, state_squawks_land, OBJ, 0) { state_squawks_land(); }

static void state_squawks(void)             /* 10 */
{
    u16 m = Mount, k = this_kong();
    ASSUME(m == 0 || is_object(m));
    if (m != 0 && (K_VAR4A(m) & 1)) {       /* this one only takes the Kong down, to the height K_VAR4C */
        if (less(K_VAR4C(m), K_Y(k))) {
            K_STATE(k) = STATE_SQUAWKS_LAND;
            K_VAR42(k) = 0x5A;
            play_sound(0x052F);
            state_squawks_land();
            return;
        }
        read_pad(0x1A);
        fly_squawks();
    } else {
        read_pad(0x0B);
        fly_squawks();
        check_water();
    }
    finish_active();
}
NATIVE(0xB89BF6, state_squawks, OBJ, 0) { state_squawks(); }

/* ---- barrels, bounces -------------------------------------------------------------------------------------------------------------------- */

/* $B89D54: not higher than 16 pixels under the top of the picture */
static void lift_top(void)
{
    u16 k = this_kong();
    if (less(K_Y(k) - W16(0x17C2), 0x10) && (K_VY(k) & 0x8000)) K_VY(k) = 0;
}
NATIVE(0xB89D54, lift_top, RTS, 0) { lift_top(); }

static void state_balloon_lift(void)        /* 11 */
{
    FollowFlags |= 1;
    GameFlags |= 1;
    lift_kongs();
    u16 k = this_kong();
    K_TOUCH(k) = 0;
    K_FLOOR_DIST(k) = 1;
    K_VX_SLOPE(k) = 0;
    read_pad(0x0E);
    u16 curve = kong_constant(KC_LIFT_CURVE);
    approach_vx(curve);
    approach_vy(curve);
    lift_top();
    count_down_a();
    finish_active();
}
NATIVE(0xB89D1A, state_balloon_lift, OBJ, 0) { state_balloon_lift(); }

/* $B89E44 */
static u16 barrel_curve(void) { return K_VAR4E(this_kong()) & 1 ? 0x0D : kong_constant(KC_BARREL_CURVE); }
NATIVE(0xB89E44, barrel_curve, RTS, A) { cpu.a = barrel_curve(); }

/* $B89E57 */
static void move_shot(void) { slope_speed(); move_and_collide(); note_camera_ground(); end_of_move(); }
NATIVE(0xB89E57, move_shot, RTS, X) { move_shot(); }

/* $B89E38 */
static void keep_partner_on_shoulders(void) { if (Carried == OtherKong) keep_carried(); }
NATIVE(0xB89E38, keep_partner_on_shoulders, RTS, X) { keep_partner_on_shoulders(); }

static void end_of_shot(void)
{
    camera_centre();
    cpu.a = CameraFlags &= 0x3FFF;
    finish_active();
}

/* 12: out of a barrel. K_VAR42 = frames without gravity, K_VAR44 = frames without steering, K_VAR46 = speed sideways to come to, K_VAR48 bit 0 = to the
 * level's exit K_VAR4A/4C, K_VAR4E bit 0 = another curve.
 * Quirk: the constants are always Kong 1's, also when Kong 2 flies. */
static void state_barrel_shot(void)
{
    ConstantsPtr = K_CONSTANTS(KONG1);
    CameraFlags |= 0xC000;
    if (MountType == MOUNT_RAMBI) attack_box(8);
    u16 k = this_kong();
    S_FLAGS(this_state()) |= 4;
    K_VX_GOAL(k) = K_VAR46(k);
    if (--K_VAR44(k) & 0x8000) { K_VAR44(k)++; read_pad(0x0D); }
    k = this_kong();
    if (!(--K_VAR42(k) & 0x8000)) {
        approach_vx(barrel_curve());
        move_shot();
        keep_partner_on_shoulders();
    } else {
        K_VAR42(k)++;
        if (K_VAR48(k) != 0) {
            W16(0x059D) = K_VAR4A(k);
            W16(0x059F) = K_VAR4C(k);
            start_leaving();
            finish_active();
            return;
        }
        K_VAR46(k) = 0;
        S_GRAVITY(this_state()) = kong_constant(KC_BARREL_GRAVITY);
        apply_gravity();
        k = this_kong();
        u16 curve = 2;
        if (K_VAR44(k) == 0) {
            if (MountType == MOUNT_SQUAWKS) {
                start_falling(k);
                K_STATE(this_kong()) = STATE_SQUAWKS;
                end_of_shot();
                return;
            }
            if (MountType == MOUNT_ENGUARDE) { start_swimming(); end_of_shot(); return; }
            if (K_VX_GOAL(k) != 0) curve = barrel_curve();
        }
        approach_vx(curve);
        move_shot();
        keep_partner_on_shoulders();
        look_for_rope();
    }
    /* quirk: with the partner on the shoulders keep_carried has left the active Kong in X, and it is that one's ground that counts, whoever flies */
    u16 lands = Carried != 0 && Carried == OtherKong ? ActiveKong : this_kong();
    if ((cpu.a = K_TOUCH(lands) & 0x0303) != 0) { after_landing(); end_of_shot(); return; }
    finish_active();
}
NATIVE(0xB89D69, state_barrel_shot, OBJ, 0) { state_barrel_shot(); }

static void state_bounce(void)              /* 16 */
{
    if (MountType != 0) { state_ride_fall(); return; }
    if (K_TOUCH(this_kong()) & 0x0303) { land(); return; }
    attack_box(9);
    state_fall();
}
NATIVE(0xB89E98, state_bounce, OBJ, 0) { state_bounce(); }

static void state_pushed_up(void)           /* 56 */
{
    if (K_TOUCH(this_kong()) & 0x0303) { land(); return; }
    attack_box(9);
    read_pad(0x01);
    look_and_fall();
    S_FLAGS(active_state()) |= 4;
    move();
    look_for_rope();
    check_places();
    finish_active();
}
NATIVE(0xB8AE18, state_pushed_up, OBJ, 0) { state_pushed_up(); }

static void show_and_finish_active(void) { show(); finish_active(); }

static void state_48(void) { read_pad(0x1D); show_and_finish_active(); }
NATIVE(0xB8ABF6, state_48, OBJ, 0) { state_48(); }

static void state_stopped(void) { animate(); finish_active(); }  /* 55 */
NATIVE(0xB8AE11, state_stopped, OBJ, 0) { state_stopped(); }

static void state_caught(void) { read_pad(0x20); show_and_finish_active(); }     /* 5B, 5C */
NATIVE(0xB8AEB0, state_caught, OBJ, 0) { state_caught(); }

/* $B8B107: K_VAR42 = the object that carries the released Kong's x with it while its K_FLOOR_DIST is not negative; ends between x = $3340 and $336F */
static void keep_beside_carrier(void)
{
    u16 k = this_kong(), o = K_VAR42(k);
    if (o == 0) return;
    u16 x = mem16(named_field(o, 6));
    if (!(mem16(named_field(o, 0x0E)) & 0x8000) && (x < 0x3340 || x >= 0x3370)) {
        K_X(k) = mem16(named_field(o, 0x4A));
        cpu.a = S_ROLL_VX(active_state()) = K_X(k) - mem16(named_field(o, 6));
        return;
    }
    bus_write(named_field(o, 0x42), 0);     /* K_VAR42 of that one */
    bus_write(named_field(o, 0x43), 0);
    cpu.a = K_VAR42(k) = 0;
}
NATIVE(0xB8B107, keep_beside_carrier, RTS, A) { keep_beside_carrier(); }

static void state_released(void)            /* 67 */
{
    read_pad(0x01);
    end_of_rise();
    move();
    check_places();
    keep_beside_carrier();
    finish_active();
}
NATIVE(0xB8B0EC, state_released, OBJ, 0) { state_released(); }

static void state_released_bounce(void) { keep_beside_carrier(); state_bounce(); }         /* 68 */
NATIVE(0xB8B101, state_released_bounce, OBJ, 0) { state_released_bounce(); }

static void state_updraft(void)             /* 69: lifted by $7C a frame; the largest speed upwards is in the object at $19C4 */
{
    read_pad(0x21);
    turn_to_goal_speed();
    CameraFlags |= 0x2000;
    u16 k = this_kong();
    K_VY(k) -= 0x7C;
    apply_gravity();
    approach_vx(kong_constant(KC_FLOAT_CURVE));
    move_on_ground();
    k = this_kong();
    ASSUME(W16(0x19C4) == 0 || is_object(W16(0x19C4)));
    Tmp32 = K_VAR4A(W16(0x19C4)) + K_VY_GOAL(k);
    if ((K_VY(k) & 0x8000) && less(K_VY(k), Tmp32)) K_VY(k) = Tmp32;
    cpu.a = K_VY(k);
    finish_active();
}
NATIVE(0xB8B137, state_updraft, OBJ, 0) { state_updraft(); }

static void state_lose_6a(void) { read_pad(0x0C); apply_gravity(); drift(); finish(); }
NATIVE(0xB8B178, state_lose_6a, OBJ, 0) { state_lose_6a(); }
static void state_lose_6b(void) { read_pad(0x0C); apply_gravity(); drift(); die_below_picture(); finish(); }
NATIVE(0xB8B187, state_lose_6b, OBJ, 0) { state_lose_6b(); }

static void state_71(void) { animate(); finish(); }
NATIVE(0xB8B25B, state_71, OBJ, 0) { state_71(); }

static void state_thrown_off(void)          /* 72 */
{
    read_pad(0x20);
    apply_gravity();
    approach_vx(7);
    move_free();
    animate();
    finish();
}
NATIVE(0xB8B262, state_thrown_off, OBJ, 0) { state_thrown_off(); }

/* ---- frozen ---------------------------------------------------------------------------------------------------------------------------------- */

/* $B8AF63: how far it shakes, more towards the end */
static u16 freeze_shake(void)
{
    u16 t = FreezeTime;
    return less(t, 8) ? 4 : less(t, 0x10) ? 3 : less(t, 0x18) ? 2 : 1;
}
NATIVE(0xB8AF63, freeze_shake, RTS, A | X) { cpu.a = freeze_shake(); }

/* $B8AF85: a press of A, B, X or Y takes one more frame off, every fourth frame at most. True (carry): it has just happened. */
static bool struggle(void)
{
    if (S_PRESSED(active_state()) & 0xC0C0) WorldFlags |= 8;
    if ((FrameCounter & 3) || !(WorldFlags & 8)) return false;
    WorldFlags &= ~8;
    FreezeTime--;
    return true;
}
NATIVE(0xB8AF85, struggle, RTS, C) { cpu.c = struggle(); }

static void state_frozen_air(void)          /* 5D: Bug or not: here only the struggling counts, without the pad it never ends */
{
    read_pad(0x1F);
    u16 k = this_kong();
    if (!(K_VAR42(k) & 0x8000)) K_VAR42(k)--;
    else {
        apply_gravity();
        move_and_collide();
        k = this_kong();
        if (K_TOUCH(k) & TOUCH_GROUND) {
            K_VY(k) = -K_VAR44(k);
            K_VAR44(k) >>= 1;
        }
    }
    blink();
    k = this_kong();
    u16 shake = K_SHAKE(k);
    if (shake != 0) {                       /* n, then -n (as a byte), then 0 */
        u16 high = (u16)(shake << 8 | shake >> 8);
        K_SHAKE(k) = high & 0x8000 ? 0 : (u16)-high >> 8;
    }
    if (struggle()) {
        K_SHAKE(this_kong()) = freeze_shake();
        K_DRAW(this_kong()) = DRAW_SHAKING;
    }
    cpu.a = FreezeTime;
    if (!(FreezeTime & 0x8000)) { finish_active(); return; }
    K_DRAW(this_kong()) = 0;
    K_SHAKE(this_kong()) = 0;
    PaletteEffect &= 0xFCFF;
    active_kong_palette();
    land();
}
NATIVE(0xB8AEE9, state_frozen_air, OBJ, 0) { state_frozen_air(); }

static void state_frozen(void)              /* 63 */
{
    read_pad(0x1F);
    blink();
    struggle();
    if (!(FrameCounter & 3)) {
        K_DRAW(this_kong()) = DRAW_SHAKING;
        K_SHAKE(this_kong()) ^= 0x0400;
        FreezeTime--;
    }
    cpu.a = FreezeTime;
    if (!(FreezeTime & 0x8000)) { finish_active(); return; }
    K_SHAKE(this_kong()) = 0;
    land();
}
NATIVE(0xB8B051, state_frozen, OBJ, 0) { state_frozen(); }

/* ---- ropes, hooks, honey ------------------------------------------------------------------------------------------------------------------------ */

/* $B8A719 */
static void rope_camera(void)
{
    CameraFlags |= 0x8000;
    u16 v = K_VX_GOAL(this_kong());
    if (v != 0) CameraFlags = (CameraFlags & ~0x4000) | (v >> 1 & 0x4000);
}
NATIVE(0xB8A719, rope_camera_side, RTS, 0) { rope_camera(); }

/* $B8A7C3: off the upper end */
static void jump_off_rope(u16 k)
{
    K_VY(k) = 0xF900;
    K_VX(k) = 0;
    set_state(k, STATE_ROPE_DROP, 0x06);
    normal_fall();
    camera_normal_a();
}
NATIVE(0xB8A7C3, jump_off_rope, RTS, A) { ASSUME(is_kong(cpu.x)); jump_off_rope(cpu.x); }

/* $B8A7E1: off the lower end */
static void drop_off_rope(void)
{
    K_VX(this_kong()) = 0;
    normal_fall();
    camera_normal();
    after_landing();
}
NATIVE(0xB8A7E1, drop_off_rope, RTS, A) { drop_off_rope(); }

/* $B8A7F4 */
static void step_back_16(u16 k) { K_X(k) += faces_left(k) ? 0x10 : -0x10; }
NATIVE(0xB8A7F4, step_back_16, RTS, X) { ASSUME(is_kong(cpu.x)); step_back_16(cpu.x); }

/* up or down by the pad; the old height is kept in SavedYFrac/SavedY */
static void climb(void)
{
    rope_camera();
    K_FLOOR_DIST(this_kong()) = 0;
    approach_vy(0x0B);
    SavedYFrac = K_Y_FRAC(this_kong());
    SavedY = K_Y(this_kong());
    move_y();
}
static void climb_back(u16 k) { K_Y_FRAC(k) = SavedYFrac; K_Y(k) = SavedY; }

static void state_rope_up(void)             /* 35 */
{
    GameFlags |= 8;
    read_pad(0x13);
    climb();
    if (!on_upright_rope()) {                     /* the hands are past an end */
        u16 k = this_kong();
        if (K_VY(k) & 0x8000) {
            if (K_TILE(k) & 0x0400) { jump_off_rope(k); finish_active(); return; }
            climb_back(k);
        } else {
            if (K_VY_GOAL(k) != 0) { drop_off_rope(); finish_active(); return; }
            climb_back(k);
        }
    }
    show_and_finish_active();
}
NATIVE(0xB8A6BD, state_rope_up, OBJ, 0) { state_rope_up(); }

static void state_rope_turn(void) { GameFlags |= 8; rope_camera(); show_and_finish_active(); }             /* 36 */
NATIVE(0xB8A733, state_rope_turn, OBJ, 0) { state_rope_turn(); }

static void state_rope_2(void)              /* 37: between two ropes side by side (32 pixels), one hand on each */
{
    read_pad(0x14);
    climb();
    u16 hold = ropes_here_and_ahead();                  /* bit 0: here, bit 1: the one in front */
    if (hold < 3) {
        u16 k = this_kong();
        if (hold & 3) {
            if (faces_left(k)) hold ^= 3;
            if (hold == 1) rope_turn_right(); else rope_turn_left();
            finish_active();
            return;
        }
        if (K_VY(k) & 0x8000) {
            if (K_TILE(k) & 0x0400) { step_back_16(k); jump_off_rope(k); finish_active(); return; }
            climb_back(k);
        } else {
            if (K_VY_GOAL(k) != 0) { step_back_16(k); drop_off_rope(); finish_active(); return; }
            climb_back(k);
        }
    }
    show_and_finish_active();
}
NATIVE(0xB8A746, state_rope_2, OBJ, 0) { state_rope_2(); }

static void state_rope_across(void)         /* 38 */
{
    if (read_pad(0x15)) { finish_active(); return; }
    K_FLOOR_DIST(this_kong()) = 0;
    approach_vx(0x0B);
    SavedXFrac = K_X_FRAC(this_kong());
    SavedX = K_X(this_kong());
    move_x();
    if (!on_level_rope()) {
        if (TileBelow & 0x6000) {           /* there is something else: let go */
            normal_fall();
            start_falling(CurObject);
            K_VY(this_kong()) = K_VX(this_kong()) = 0;
            finish_active();
            return;
        }
        K_X_FRAC(this_kong()) = SavedXFrac;
        K_X(this_kong()) = SavedX;
    }
    edges_of_picture();
    show_and_finish_active();
}
NATIVE(0xB8A807, state_rope_across, OBJ, 0) { state_rope_across(); }

static void fall_without_pad(void) { look_and_fall(); move(); finish_active(); }

static void state_rope_drop(void) { fall_without_pad(); }        /* 39 */
NATIVE(0xB8A860, state_rope_drop, OBJ, 0) { state_rope_drop(); }

static void state_rope_drop_wait(void)      /* 6D: K_VAR42 frames without the pad */
{
    u16 k = this_kong();
    if (--K_VAR42(k) & 0x8000) K_STATE(k) = STATE_FALL;
    fall_without_pad();
}
NATIVE(0xB8B1CE, state_rope_drop_wait, OBJ, 0) { state_rope_drop_wait(); }

static void state_rope_jump(void)           /* 6E: no level rope is taken until the fall is faster than half a pixel per frame */
{
    if (!((u16)(K_VY(this_kong()) - 0x80) & 0x8000)) K_STATE(this_kong()) = STATE_JUMP;
    read_pad(0x01);
    look_and_fall();
    move();
    if (!hit_by_deadly_ground()) { look_for_rope(); check_places(); }
    finish_active();
}
NATIVE(0xB8B1E5, state_rope_jump, OBJ, 0) { state_rope_jump(); }

/* $B8B4CF: the hook's four numbers, relative to it, into $32-$39: x from, x to, height from, height to */
static void hook_size(void)
{
    ASSUME(is_object(Hook));
    Scratch5E = K_CONSTANTS(Hook);
    Scratch60 = ConstantsBank;
    u32 at = Scratch5E | (u32)(Scratch60 & 0xFF) << 16;
    for (int i = 0; i < 8; i += 2) W16(0x32 + i) = mem16(at + i);
}
NATIVE(0xB8B4CF, hook_size, RTS, X) { hook_size(); cpu.x = Hook; }

/* $B8B4F7: true (carry): too high or too low; *y is the nearest height that is right */
static bool past_hook(u16 hook, u16 *y)
{
    u16 at = K_Y(active_kong()), top = K_Y(hook) + W16(0x36), bottom = K_Y(hook) + W16(0x38);
    *y = top + 1;
    if (!less(top, at)) return true;
    *y = bottom;
    return less(bottom, at);
}
NATIVE(0xB8B4F7, past_hook, RTS, A | X | C) { u16 y; ASSUME(is_object(cpu.x)); cpu.c = past_hook(cpu.x, &y); cpu.a = y; cpu.x = ActiveKong; }

static void state_hook(void)                /* 45 */
{
    if (Hook != 0) {
        GameFlags |= 8;
        read_pad(0x13);
        rope_camera();
        K_FLOOR_DIST(this_kong()) = 0;
        approach_vy(0x0B);
        move_y();
        hook_size();
        u16 hook = Hook, y, k = this_kong();
        if (K_TYPE(hook) == 0x02D8) {       /* a kind that moves: down to K_VAR4A. $34 is not used by past_hook(), $36 probably was meant */
            W16(0x38) = K_VAR4A(hook) - K_Y(hook);
            Tmp34 = W16(0x38) + 0x14;
            if (past_hook(hook, &y)) K_Y(active_kong()) = y;
            show_and_finish_active();
            return;
        }
        if (!past_hook(hook, &y)) { show_and_finish_active(); return; }
        Scratch5E = y;
        if (((u16)(K_VY(k) - 1) & 0x8000) || ((u16)(K_VY_GOAL(k) - 1) & 0x8000)) {
            K_Y(k) = y;
            show_and_finish_active();
            return;
        }                                   /* else: down over the lower end */
    }
    drop_off_rope();
    finish_active();
}
NATIVE(0xB8AB11, state_hook, OBJ, 0) { state_hook(); }

/* $B8AA8C */
static void honey_camera(void)
{
    PlaceY = 0x9000;
    PlaceLeft = PlaceRight = 0x8000;
    CameraFlags |= 0x2000;
}
NATIVE(0xB8AA8C, honey_camera, RTS, 0) { honey_camera(); }

static void state_honey_wall(void) { if (!read_pad(0x18)) { honey_camera(); show(); } finish_active(); }   /* 41 */
NATIVE(0xB8AA77, state_honey_wall, OBJ, 0) { state_honey_wall(); }

static void state_honey_jump(void)          /* 42 */
{
    S_FLAGS(this_state()) |= 4;
    honey_camera();
    read_pad(0x01);
    look_and_fall();
    move();
    look_for_rope();
    check_places();
    if ((cpu.a = K_TOUCH(this_kong()) & TOUCH_GROUND) != 0) camera_normal_a();
    finish_active();
}
NATIVE(0xB8AAA2, state_honey_jump, OBJ, 0) { state_honey_jump(); }

static void state_honey_floor(void) { read_pad(0x19); show_and_finish_active(); }          /* 43, 79 */
NATIVE(0xB8AAD5, state_honey_floor, OBJ, 0) { state_honey_floor(); }
NATIVE(0xB8B378, state_79, OBJ, 0) { state_honey_floor(); }

static void state_honey_floor_carry(void) { read_pad(0x24); show_and_finish_active(); }    /* 7A */
NATIVE(0xB8B388, state_honey_floor_carry, OBJ, 0) { state_honey_floor_carry(); }

/* ---- walking by itself, the end of a level --------------------------------------------------------------------------------------------------------- */

/* $B89F30: with speed K_VAR46 to x = K_VAR44 */
static void walk_to_place(void)
{
    u16 k = this_kong();
    K_VY(k) = 0;
    K_VX_GOAL(k) = (u16)(K_VAR44(k) - K_X(k)) & 0x8000 ? -K_VAR46(k) : K_VAR46(k);
    cpu.x = k;
}
NATIVE(0xB89F30, walk_to_place, RTS, X) { walk_to_place(); }

/* $B89F4F */
static bool place_reached(void)
{
    u16 k = cpu.x = this_kong();
    if (!(((u16)(K_VAR44(k) - K_X(k)) ^ K_VX_GOAL(k)) & 0x8000)) return false;
    K_VX_GOAL(k) = K_VX(k) = 0;
    return true;
}
NATIVE(0xB89F4F, place_reached, RTS, X | C) { cpu.c = place_reached(); }

static void state_walk_in(void)             /* 1D, 1E */
{
    u16 k = this_kong();
    ASSUME(K_VAR42(k) < 6);                 /* set to 1 or 3 by those who start it, then only by the steps themselves */
    switch (K_VAR42(k)) {
    case 1:                                 /* walk; step 2 goes on until it is there */
        walk_to_place();
        K_VAR42(this_kong())++;
        change_animation(3);
        break;
    case 2:
        if (place_reached()) K_VAR42(this_kong()) = 0;
        break;
    case 3:                                 /* jump with speed K_VAR48 ... */
        walk_to_place();
        look_towards(k, K_VX_GOAL(k));
        K_VY(k) = K_VAR48(k);
        K_TOUCH(k) = 0;
        K_FLOOR_DIST(k) = 0x80F0;
        K_FLOOR_Y(k) = 0x7F00;
        K_VAR42(k)++;
        set_animation(0x06);
        break;
    case 4: {                               /* ... until below K_VAR4A */
        place_reached();
        k = this_kong();
        if (!(K_VY(k) & 0x8000) && !((u16)(K_Y(k) - K_VAR4A(k)) & 0x8000)) {
            cpu.a = K_VAR42(k) = 5;
            finish_either();
            return;
        }
        u16 v = K_VY(k) + 0x70;
        K_VY(k) = !(v & 0x8000) && v >= 0x0800 ? 0x0800 : v;
        break;
    }
    case 5:                                 /* gone */
        K_PICTURE(k) = 0;
        K_ANIM_STEP(k) = 0;
        K_HITTABLE(k) = 0;
        cpu.a = 5 << 1;                     /* the place in the original's table of steps */
        finish_either();
        return;
    }
    approach_vx(0x0B);
    move_free();
    animate();
    finish_either();
}
NATIVE(0xB89F09, state_walk_in, OBJ, 0) { state_walk_in(); }
NATIVE(0xB89FD4, state_walk_in_2, OBJ, 0) { state_walk_in(); }

static void state_walk_out(void)            /* 33 */
{
    drift();
    u16 k = this_kong();
    bool there = faces_left(k) ? less(K_X(k), W16(0x05A1)) : !less(K_X(k), W16(0x05A1));
    if (there) start_leaving(); else hold_animation();
    finish_active();
}
NATIVE(0xB8A66E, state_walk_out, OBJ, 0) { state_walk_out(); }

static void state_leaving(void) { hold_animation(); finish_active(); }           /* 34 */
NATIVE(0xB8A6B7, state_leaving, OBJ, 0) { state_leaving(); }

static void state_shake_and_leave(void)     /* 3B */
{
    u16 k = this_kong();
    if (--K_VAR42(k) != 0) cpu.a = K_X(k) ^= 1;
    else { start_leaving(); cpu.a = W16(0x059D) = 0xFFFF; }
    finish_active();
}
NATIVE(0xB8A88C, state_shake_and_leave, OBJ, 0) { state_shake_and_leave(); }

static void state_3c(void)
{
    K_ATTR(this_kong()) &= ~FACES_LEFT;
    CameraFlags |= 0xE000;
    if (!read_pad(0x16)) show();
    finish_active();
}
NATIVE(0xB8A8A8, state_3c, OBJ, 0) { state_3c(); }

static void state_to_target(void)           /* 46 */
{
    apply_gravity();
    curve_constant();                       /* result not used */
    move_free();
    u16 k = this_kong();
    bool right = less(K_VAR42(k), K_X(k)), down = less(K_VAR44(k), K_Y(k));
    if (right) K_X(k) = K_VAR42(k);
    if (down) K_Y(k) = K_VAR44(k);
    if (!(right && down)) { show(); hold_animation(); finish_active(); return; }
    K_VX(k) = 0;
    set_state(k, STATE_CHEER, WorldFlags & 4 ? 0x45 : 0x46);
    if (partner_there()) {
        u16 o = other_kong();
        K_STATE(o) = STATE_CHEER_COME;
        K_HITTABLE(o) = 0;
        K_ATTR(o) &= ~FACES_LEFT;
    }
    hold_animation();
    finish_active();
}
NATIVE(0xB8AB78, state_to_target, OBJ, 0) { state_to_target(); }

static void state_cheer(void) { GameFlags |= 8; show_and_finish_active(); }      /* 47 */
NATIVE(0xB8ABE6, state_cheer, OBJ, 0) { state_cheer(); }

static void state_cheer_come(void)          /* 5E: the second Kong runs on when the first one stands on the target */
{
    u16 k = this_kong();
    K_VX(k) = K_VX_GOAL(k) = kong_constant(KC_FLEE_VX);
    move_unwatched();
    k = this_kong();
    if (K_TOUCH(k) & TOUCH_GROUND) {
        K_STATE(k)++;
        K_VY(k) = 0;
        set_other_animation(0x3D);
    }
    finish();
}
NATIVE(0xB8AFBC, state_cheer_come, OBJ, 0) { state_cheer_come(); }

static void state_cheer_run(void)           /* 5F */
{
    if (out_of_picture()) go_absent(this_kong());
    else {
        u16 k = this_kong();
        K_HITTABLE(k) = 0;
        K_VX(k) = K_VX_GOAL(k) = kong_constant(KC_FLEE_VX);
        move_free();
        show();
    }
    finish();
}
NATIVE(0xB8AFE2, state_cheer_run, OBJ, 0) { state_cheer_run(); }

static void state_won_fall(void)            /* 64: to the ground, or below the picture */
{
    u16 k = this_kong();
    if ((K_TOUCH(k) & TOUCH_GROUND) || !less(K_Y(k) - CameraY, 0x0120)) won_on_ground();
    move_unwatched();
    edges_of_picture();
    finish_active();
}
NATIVE(0xB8B08F, state_won_fall, OBJ, 0) { state_won_fall(); }

static bool in_picture_sideways(u16 k) { u16 d = K_X(k) - CameraX; return !(d & 0x8000) && less(d, 0x0100); }

static void walk_out_of_picture(u16 k, u16 next_state)
{
    K_VX_GOAL(k) = K_VX(k) = K_VAR4E(k);
    K_STATE(k) = next_state;
    K_VY(k) = 0;
    go_dark();
    finish_active();
}

static void state_won_walk(void)            /* 65: out of the picture with speed K_VAR4E, or to a wall */
{
    u16 k = this_kong();
    K_VX_GOAL(k) = K_VAR4E(k);
    if (in_picture_sideways(k)) {
        move_unwatched();
        k = this_kong();
        if ((cpu.a = K_TOUCH(k) & TOUCH_WALL) == 0) { finish_active(); return; }
    }
    walk_out_of_picture(k, K_STATE(k) + 1);
}
NATIVE(0xB8B0B1, state_won_walk, OBJ, 0) { state_won_walk(); }

static void state_won_done(void) { drift(); finish_active(); }   /* 66 */
NATIVE(0xB8B0E6, state_won_done, OBJ, 0) { state_won_done(); }

static void state_70(void)                  /* 70 */
{
    u16 k = this_kong();
    K_VX_GOAL(k) = K_VAR4E(k);
    if (in_picture_sideways(k)) show_and_finish_active();
    else walk_out_of_picture(k, STATE_WON_DONE);
}
NATIVE(0xB8AEC0, state_70, OBJ, 0) { state_70(); }

/* ---- the last fight ------------------------------------------------------------------------------------------------------------------------------------ */

static void state_73(void) { go_on_with_scene(); finish_either(); }
NATIVE(0xB8B27B, state_73, OBJ, 0) { state_73(); }
static void state_74(void) { animate_keeping_state(); go_on_with_scene(); finish_either(); }
NATIVE(0xB8B282, state_74, OBJ, 0) { state_74(); }
static void state_75(void) { approach_vx(0x0B); move_free(); animate_keeping_state(); go_on_with_scene(); finish_either(); }
NATIVE(0xB8B28D, state_75, OBJ, 0) { state_75(); }

static void state_7c(void)
{
    K_VX_SLOPE(this_kong()) = 0;
    apply_gravity();
    approach_vx(0x0B);
    move_and_collide();
    edges_of_picture();
    blink();
    animate_keeping_state();
    go_on_with_scene();
    finish_either();
}
NATIVE(0xB8B467, state_7c, OBJ, 0) { state_7c(); }

static void put_prize(u16 kind)
{
    u16 o = NewObject;
    K_VAR42(o) = kind;
    K_VX(o) = K_VY(o) = 0;
    K_X(o) = K_X(active_kong());
    cpu.a = K_Y(o) = CameraY;
}

/* $B8B3F0: the cheer with its jingle, and if the level had not been won before, something falls from the top of the picture.
 * True (carry): nothing was made. */
static bool give_prize(void)
{
    if (LevelNumber == 0x6B) {
        if (level_was_won_2() || !create_object_from(mem16(0xFF18F0))) return true;
        K_ATTR(NewObject) |= 0x3000;
        put_prize(0x11);
        return false;
    }
    if (LevelNumber != 0x61 && LevelNumber != 0xB9) voice_song(2, 3);
    if (level_was_won() || !create_object_from(mem16(0xFF1904))) return true;
    put_prize(0x1B);
    return false;
}
NATIVE(0xB8B3F0, give_prize, RTS, A | C) { cpu.c = give_prize(); }
NATIVE(0xB8B3EC, give_prize_far, RTL, C) { cpu.c = give_prize(); }

static void state_finale_fall(void)         /* 7B */
{
    read_pad(0x20);
    apply_gravity();
    approach_goal();
    slope_speed();
    move_and_collide();
    note_camera_ground();
    edges_of_picture();
    die_below_picture();
    blink();
    animate_keeping_state();
    if ((cpu.a = K_TOUCH(this_kong()) & TOUCH_GROUND) != 0 && CurObject != OtherKong) {
        select_active_kong();
        set_state(CurObject, STATE_CHEER, 0x45);
        give_prize();
    }
    finish_either();
}
NATIVE(0xB8B398, state_finale_fall, OBJ, 0) { state_finale_fall(); }

/* ---- the table at $B896B5 ---------------------------------------------------------------------------------------------------------------------------------- */

static void (*const state_routine[STATE_COUNT])(void) = {
    /* 00 */ state_walk, state_fall, state_roll, state_roll, state_04, state_dying, state_fall, state_duck,
    /* 08 */ state_fly_free, state_ride_walk, state_ride_fall, state_ride_jump, state_carry, state_carry_air, state_carry_air, state_0f,
    /* 10 */ state_squawks, state_balloon_lift, state_barrel_shot, state_absent, state_slope_fall, state_stomp_bounce, state_bounce, state_team_walk,
    /* 18 */ state_on_shoulders, state_roll, state_team_air, state_team_air, state_team_bounce, state_walk_in, state_walk_in, state_thrown,
    /* 20 */ state_20, state_thrown_landed, state_follow, state_team_throw, state_hurt, state_hurt_run, state_takeover_wait, state_takeover,
    /* 28 */ state_run_away, state_catch_up, state_follow_sidestep, state_thrown_steer, state_thrower_waits, state_2d, state_2e, state_held_by,
    /* 30 */ state_fly_to_other, state_stick_to_active, state_32, state_walk_out, state_leaving, state_rope_up, state_rope_turn, state_rope_2,
    /* 38 */ state_rope_across, state_rope_drop, state_got_off, state_shake_and_leave, state_3c, state_swim, state_tag_arc, state_3f,
    /* 40 */ state_climb_shoulders, state_honey_wall, state_honey_jump, state_honey_floor, state_squawks_land, state_hook, state_to_target, state_cheer,
    /* 48 */ state_48, state_swap_land_1, state_swap_land_2, state_swap_jump_1, state_swap_done_1, state_swap_jump_2, state_swap_done_2, state_ride_thrown,
    /* 50 */ state_enguarde, state_enguarde_2, state_enguarde_dash, state_ride_act, state_enguarde, state_stopped, state_pushed_up, state_ride_act_air,
    /* 58 */ state_shot_fall, state_hit_fall, state_stunned, state_caught, state_caught, state_frozen_air, state_cheer_come, state_cheer_run,
    /* 60 */ state_ride_jump_60, state_rattly_charge, state_launch_62, state_frozen, state_won_fall, state_won_walk, state_won_done, state_released,
    /* 68 */ state_released_bounce, state_updraft, state_lose_6a, state_lose_6b, state_enguarde_beached, state_rope_drop_wait, state_rope_jump, state_wait_start,
    /* 70 */ state_70, state_71, state_thrown_off, state_73, state_74, state_75, state_put_down, state_swap_water_1,
    /* 78 */ state_swap_water_2, state_honey_floor, state_honey_floor_carry, state_finale_fall, state_7c, state_caught_wait_start, state_put_down_wait, state_wait_start_caught,
};

/* $B89688: a Kong's turn, once per frame */
static void run_kong(u16 state_block, u16 other_block)
{
    CurState = state_block;
    W16(0x0591) = other_block;
    u16 k = this_kong();
    if (k == ActiveKong && (WorldFlags & 2)) {                  /* one frame without moving */
        WorldFlags &= ~2;
        read_pad(0x20);
        finish_active();
        return;
    }
    K_HITTABLE(k) &= 0xF7FF;
    ConstantsPtr = K_CONSTANTS(k);
    cpu.db = 0xB8;
    ASSUME(K_STATE(k) < STATE_COUNT);       /* only the numbers of KongState are ever written */
    cpu.a = K_STATE(k) << 2;                /* state $13 does nothing and leaves it there for finish_with_body() */
    state_routine[K_STATE(k)]();
}
NATIVE(0xB8967D, run_kong1, OBJ, 0) { run_kong(KONG1_STATE, KONG2_STATE); }     /* objects of kind $E4 */
NATIVE(0xB89670, run_kong2, OBJ, 0) { run_kong(KONG2_STATE, KONG1_STATE); }     /* $E8 */
