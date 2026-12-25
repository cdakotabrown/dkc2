/* The Kongs, 2: events, $B88000-$B8966F. Anybody files a request with request() ($B8D8BE); the highest number of a frame wins and is carried out here
 * after all objects have run. EventArg0-3 are filled in by whoever got the request through. docs/player.md */
#include "player_ext.h"

enum { ENDING_1F = 0x1F };

static void set_state(u16 k, u16 state, u16 animation) { K_STATE(k) = state; set_animation(animation); }
static void stand_still(u16 k) { K_VX(k) = K_VX_GOAL(k) = K_VY(k) = 0; }
static void camera_centre(void) { PushX = PushY = 0; }
static void look_as(u16 k, u16 attr) { K_ATTR(k) = (K_ATTR(k) & ~FACES_LEFT) | (attr & FACES_LEFT); }
static bool partner_there(void) { return GameFlags & GF_PARTNER; }

/* the second Kong begins to follow again, on a new trail of n places */
static void follow_again(u16 places, u16 animation)
{
    K_STATE(other_kong()) = STATE_FOLLOW;
    K_LAYER(other_kong()) = LAYER_FOLLOWER;
    new_trail(places, animation, 0);
}

/* the second Kong sits on the shoulders from now on */
static void carry_partner(void)
{
    Carried = OtherKong;
    CarryDX = 0;
    CarryDY = 0;
    CarryLayer = 1;
}

/* the player's pose with the other one above: no running */
static void carrier_state(u16 state, u16 animation)
{
    select_active_kong();
    K_STATE(CurObject) = state;
    S_FLAGS(CurState) &= ~4;
    set_animation(animation);
}

/* gravity and largest speed of a fall on foot; asked for while MountType still counts, they would be the animal's */
static void normal_fall(void) { falling_gravity(); normal_fall_max(); }
static void normal_fall_without_mount(void)
{
    u16 type = MountType;
    MountType = 0;
    normal_fall();
    MountType = type;
}

/* ---- the two as a team -------------------------------------------------------------------------------------- */

/* 1, $B89197, and $B89201: under water the two swim through each other in 32 frames (STATE_SWAP_WATER_1/2) */
static void swap_speeds(void)
{
    SavedVX = (u16)(K_X(active_kong()) - K_X(other_kong())) << 3;
    SavedVY = (u16)(K_Y(active_kong()) - K_Y(other_kong())) << 3;
}
NATIVE(0xB89201, swap_speeds, RTS, 0) { swap_speeds(); }

static void event_swap_water(void)
{
    if (GameFlags2 & 2) return;
    SavedState = 0x20;                      /* here: frames */
    swap_speeds();
    select_active_kong();
    u16 k = CurObject;
    SavedXFrac = K_X_FRAC(k);
    SavedX = K_X(k);
    SavedYFrac = K_Y_FRAC(k);
    SavedY = K_Y(k);
    K_VX(k) = -SavedVX;
    K_VY(k) = -SavedVY;
    set_state(k, STATE_SWAP_WATER_1, 0x43);
    select_other_kong();
    k = CurObject;
    K_VX(k) = SavedVX;
    K_VY(k) = SavedVY;
    set_state(k, STATE_SWAP_WATER_2, 0x43);
    voice_sound(0x0505, 0x0505);
}
NATIVE(0xB89197, event_swap_water, RTS, 0) { event_swap_water(); }

/* 2, $B89220: on land; only where there is level ground for both */
static void event_swap_land(void)
{
    if (GameFlags2 & 2) return;
    u16 a = active_kong(), o = other_kong();
    W16(0x72) = K_X(a);
    W16(0x74) = K_Y(a);
    W16(0x7C) = less(K_X(o), K_X(a)) ? -0x1C : 0x1C;
    if (no_room_beside(a)) return;           /* leaves the place 28 pixels beside in $72/$74 */
    if (!less(distance(K_Y(a), W16(0x74)), 0x10)) return;
    K_DRAW(a) = 0;
    S_BLINK(active_state()) = 0;
    K_DRAW(o) = 0;
    SavedX = K_X(o) = W16(0x72);
    SavedY = K_Y(o) = W16(0x74);
    select_active_kong();
    SavedXFrac = K_X(CurObject);
    SavedYFrac = K_Y(CurObject);
    u16 protection = S_PROTECTED(CurState);
    swap_active_kong();
    S_PROTECTED(active_state()) = protection;
    a = ActiveKong;
    look_towards(a, K_X(other_kong()) - K_X(a));
    CarryDX = towards_front(a, SavedXFrac - SavedX);
    CarryDY = SavedYFrac - SavedY;
    CarryLayer = -1;
    Carried = OtherKong;
    select_other_kong();
    K_STATE(CurObject) = STATE_SWAP_LAND_2;
    stand_still(CurObject);
    set_animation(0x01);
    select_active_kong();
    K_STATE(CurObject) = STATE_SWAP_LAND_1;
    stand_still(CurObject);
    set_animation(0x49);
    pause_objects(7, 0x0100);
    other_kong_palette();
    voice_sound(0x0505, 0x0505);
}
NATIVE(0xB89220, event_swap_land, RTS, 0) { event_swap_land(); }

/* 3, $B8852B: the thrown Kong has come back to the hands */
static void event_catch_thrown(void)
{
    show_after_lift();
    if (K_STATE(active_kong()) != STATE_THROWER_WAITS && (state_flags(active_kong()) & SF_NO_TEAM)) return;
    carry_partner();
    carrier_state(STATE_TEAM_FALL, 0x23);
    select_other_kong();
    K_STATE(CurObject) = STATE_ON_SHOULDERS;
    K_HITTABLE(CurObject) &= 0xFFF7;
    set_animation(0x20);
}
NATIVE(0xB8852B, event_catch_thrown, RTS, 0) { event_catch_thrown(); }

/* 4, $B8842B: A pressed: the second one climbs up */
static void event_team_up(void)
{
    if (cannot_team_up()) return;
    voice_sound(0x0540, 0x0540);
    carry_partner();
    pause_objects(7, 0x0100);
    carrier_state(STATE_ABSENT, 0x1F);      /* nothing moves him until EVENT_ON_SHOULDERS */
    select_other_kong();
    climb_to_shoulders();
}
NATIVE(0xB8842B, event_team_up, RTS, 0) { event_team_up(); }

/* 5, $B8848E: the climber has arrived */
static void event_on_shoulders(void)
{
    if (state_flags(active_kong()) & SF_NO_TEAM) return;
    show_after_lift();
    if (Mount != 0) {
        select_other_kong();
        K_STATE(CurObject) = STATE_FOLLOW;
        new_trail(4, 3, 0);
        return;
    }
    carry_partner();
    end_pause();
    carrier_state(STATE_TEAM_WALK, 0x1F);
    select_other_kong();
    set_state(CurObject, STATE_ON_SHOULDERS, 0x20);
}
NATIVE(0xB8848E, event_on_shoulders, RTS, 0) { event_on_shoulders(); }

/* 6, $B884EC: A pressed again: down */
static void event_put_down(void)
{
    if ((state_flags(active_kong()) & SF_NO_TEAM) || (GameFlags2 & 2)) return;
    Carried = 0;
    select_active_kong();
    K_STATE(CurObject) = STATE_PUT_DOWN_WAIT;
    select_other_kong();
    set_state(CurObject, STATE_PUT_DOWN, 0x40);
    K_VX(CurObject) = 0;
    K_VY(CurObject) = 0xFA00;
}
NATIVE(0xB884EC, event_put_down, RTS, 0) { event_put_down(); }

/* 29, $B88911: the thrown one flies on by itself back to the shoulders */
static void event_take_thrown(void);
/* 32, $B88A4C: the thrown Kong is lost in a pit */
static void event_thrown_lost(void)
{
    show_after_lift();
    select_active_kong();
    if (K_STATE(CurObject) == STATE_THROWER_WAITS) K_STATE(CurObject) = STATE_WALK;
    select_other_kong();
    u16 k = CurObject;
    GameFlags &= ~GF_PARTNER;
    K_STATE(k) = STATE_HURT;
    K_VX(k) = K_VX_GOAL(k) = K_HITTABLE(k) = K_VAR42(k) = 0;
    normal_fall();
    K_VY(k) = kong_constant(KC_WAKE_VY);
    K_ATTR(k) &= ~FACES_LEFT;
    K_HITTABLE(k) = 0;
    set_animation(0x29);
}
NATIVE(0xB88A4C, event_thrown_lost, RTS, 0) { event_thrown_lost(); }

static void event_take_thrown(void)
{
    show_after_lift();
    select_other_kong();
    if (K_STATE(CurObject) == STATE_THROWN_LANDED) { event_thrown_lost(); return; }
    normal_fall_max();
    climb_to_shoulders();
}
NATIVE(0xB88911, event_take_thrown, RTS, 0) { event_take_thrown(); }

/* ---- honey, hooks, ropes, updraft ----------------------------------------------------------------------------- */

/* $B88646 */
static void honey_floor_animation(void) { set_animation(Carried != 0 ? 0x2E : 0x2D); }
NATIVE(0xB88646, honey_floor_animation, RTS, 0) { honey_floor_animation(); }

/* 7, $B88623 */
static void event_honey_floor(void)
{
    select_active_kong();
    K_STATE(CurObject) = Carried != 0 ? STATE_HONEY_FLOOR_CARRY : STATE_HONEY_FLOOR;
    stand_still(CurObject);
    honey_floor_animation();
    play_sound(0x0668);
}
NATIVE(0xB88623, event_honey_floor, RTS, 0) { event_honey_floor(); }

/* 8, $B885B8 */
static void event_honey_wall(void)
{
    select_active_kong();
    drop_carried();
    K_FLOOR_DIST(CurObject) = 0;
    stand_still(CurObject);
    set_state(CurObject, STATE_HONEY_WALL, 0x2B);
}
NATIVE(0xB885B8, event_honey_wall, RTS, 0) { event_honey_wall(); }

/* 9, $B8871B: nobody has been found who asks for it */
static void event_stop(void)
{
    select_active_kong();
    K_STATE(CurObject) = STATE_STOPPED;
    if (MountType == 0) { set_animation(Carried != 0 ? 0x4D : 0x4C); return; }
    set_ride_animation(0x5E);
    W16(0x3E) = 0;                          /* sic: K_ANIM_CODE was meant (stz $3E without ,x) */
    K_STATE(CurObject) = STATE_STOPPED;
}
NATIVE(0xB8871B, event_stop, RTS, 0) { event_stop(); }

/* 10, $B8865B: EventArg0 = the hook; it must still be the one that is touched */
static void event_hook(void)
{
    u16 hook = EventArg0;
    if (hook != NewHook) return;
    ASSUME(hook == 0 || is_object(hook));
    if (K_TYPE(hook) != 0x02D8 && K_TYPE(hook) != 0x0254) return;
    select_active_kong();
    drop_carried();
    Hook = NewHook;
    NewHook = 0;
    u16 k = CurObject;
    stand_still(k);
    K_VY_GOAL(k) = 0;
    K_X(k) = K_X(Hook);
    set_state(k, STATE_HOOK, 0x2F);
}
NATIVE(0xB8865B, event_hook, RTS, 0) { event_hook(); }

/* $B886CD: the low bits of x for a Kong on this rope: 3, or $1F for the other kind of tile (bit 15) */
static void rope_place(void) { cpu.x = CurObject; Tmp32 = EventArg1 & 0x8000 ? 0x1F : 0x03; }
NATIVE(0xB886CD, rope_place, RTS, X) { rope_place(); }

/* $B886E0 */
static void rope_camera(void) { PlaceLeft = PlaceRight = 0x8000; camera_centre(); }
NATIVE(0xB886E0, rope_camera, RTS, X) { rope_camera(); }

/* 18, $B8869E: EventArg0 = height or 0, EventArg1 = the rope's tile */
static void event_rope_up(void)
{
    select_active_kong();
    if (hands_full()) return;
    rope_camera();
    u16 k = CurObject;
    K_STATE(k) = STATE_ROPE_UP;
    if (EventArg0 != 0) K_Y(k) = EventArg0;
    rope_place();
    K_X(k) = (K_X(k) & 0xFFF0) | Tmp32;
    K_VY(k) = K_VY_GOAL(k) = 0;
    set_animation(0x2F);
}
NATIVE(0xB8869E, event_rope_up, RTS, 0) { event_rope_up(); }

/* 17, $B886F3: EventArg0 = height of the rope; the Kong hangs 40 pixels below */
static void event_rope_across(void)
{
    select_active_kong();
    if (hands_full()) return;
    u16 k = CurObject;
    K_Y(k) = EventArg0 + 0x28;
    K_VY(k) = K_VY_GOAL(k) = 0;
    set_state(k, STATE_ROPE_ACROSS, 0x39);
    camera_centre();
}
NATIVE(0xB886F3, event_rope_across, RTS, 0) { event_rope_across(); }

/* 12, $B880D2 */
static void event_updraft(void)
{
    select_active_kong();
    drop_carried();
    if ((state_flags(active_kong()) & (SF_HURT | SF_BUSY)) || MountType != 0) return;
    u16 k = CurObject;
    K_STATE(active_kong()) = STATE_UPDRAFT;
    if (!(K_VY(k) & 0x8000) && !less(K_VY(k), 0x0200)) K_VY(k) = 0x0200;
    K_VY_GOAL(k) = 0;
    camera_centre();
    normal_fall_max();
    falling_gravity();
    set_animation(0xA2);
    partner_off_shoulders();
}
NATIVE(0xB880D2, event_updraft, RTS, 0) { event_updraft(); }

/* ---- frozen, stunned, caught, thrown ----------------------------------------------------------------------------- */

static void begin_freeze(u16 k)
{
    stand_still(k);
    set_animation(0xA0);
    FreezeTime = EventArg0;
    WorldFlags &= ~8;
}

/* 11, $B8811E: only on the ground */
static void event_freeze(void)
{
    select_active_kong();
    u16 k = CurObject;
    if (!(K_TOUCH(k) & TOUCH_GROUND) || (state_flags(k) & (SF_HURT | SF_BUSY))) return;
    normal_fall();
    K_STATE(k) = STATE_FROZEN;
    begin_freeze(k);
    partner_off_shoulders();
}
NATIVE(0xB8811E, event_freeze, RTS, 0) { event_freeze(); }

/* 36, $B8815F: also in the air: falls after 32 frames, and jumps up again from the ground with half the speed each time */
static void event_freeze_air(void)
{
    select_active_kong();
    normal_fall();
    u16 k = CurObject;
    K_STATE(k) = STATE_FROZEN_AIR;
    K_VAR42(k) = 0x20;
    K_VAR44(k) = less(K_FLOOR_DIST(k) & 0x7FFF, 0x10) ? 0 : 0x0500;
    begin_freeze(k);
    PaletteEffect = (PaletteEffect & 0xFCFF) | 0x0100;
    active_kong_palette();
    partner_off_shoulders();
}
NATIVE(0xB8815F, event_freeze_air, RTS, 0) { event_freeze_air(); }

/* 31, $B885D5: EventArg0 = attributes of what did it */
static void event_stun(void)
{
    select_active_kong();
    u16 k = CurObject;
    K_VX(k) = K_VX_GOAL(k) = 0;
    look_as(k, EventArg0);
    set_state(k, STATE_STUNNED, 0x9F);
}
NATIVE(0xB885D5, event_stun, RTS, 0) { event_stun(); }

/* 37, $B885F5: the same with a jump of 4 pixels per frame */
static void event_stun_thrown(void)
{
    select_active_kong();
    normal_fall();
    u16 k = CurObject;
    look_as(k, EventArg0);
    K_VY(k) = 0xFC00;
    K_VX(k) = K_VX_GOAL(k) = 0;
    set_state(k, STATE_STUNNED, 0x48);
    partner_off_shoulders();
}
NATIVE(0xB885F5, event_stun_thrown, RTS, 0) { event_stun_thrown(); }

/* 21, $B881E9: EventArg1 = which Kong, EventArg0 = the object that has it */
static void event_caught(void)
{
    partner_off_shoulders();
    if (EventArg1 == ActiveKong) select_active_kong(); else select_other_kong();
    drop_carried();
    camera_centre();
    set_animation(0x4E);
    u16 k = CurObject;
    K_VAR42(k) = EventArg0;
    if (k == ActiveKong) { K_STATE(k) = STATE_CAUGHT; return; }
    bool was_thrown = K_STATE(k) == STATE_THROWN_STEER;
    K_STATE(k) = STATE_CAUGHT_2;
    if (!was_thrown) return;
    select_active_kong();                   /* the thrower goes after him */
    start_flying_to_other();
}
NATIVE(0xB881E9, event_caught, RTS, 0) { event_caught(); }

/* 22, $B88228 */
static void event_released(void)
{
    select_active_kong();
    normal_fall_max();
    jump_speed();
    rising_gravity();
    set_animation(0x06);
    K_STATE(CurObject) = STATE_RELEASED;
    if (!partner_there()) return;
    select_other_kong();
    K_STATE(CurObject) = STATE_FOLLOW;
    new_trail(1, 6, 0);
}
NATIVE(0xB88228, event_released, RTS, 0) { event_released(); }

/* ---- bounces ------------------------------------------------------------------------------------------------------ */

/* $B88823: end of two events */
static void bounce_animation(void)
{
    if (MountType != 0) { set_ride_animation(0x72); return; }
    if (Carried != 0) { set_animation(0x16); return; }
    set_animation(0x1C);
    select_other_kong();
    if (K_STATE(CurObject) == STATE_HELD_BY) follow_again(0x1F, 0x1C);
}

/* $B887BC */
static void team_bounce(void)
{
    K_VY(CurObject) = kong_constant(KC_JUMP);
    set_state(CurObject, STATE_TEAM_BOUNCE, 0x25);
}

/* 14, $B88755: EventArg0 = upward speed and EventArg1 = sideways, or 0 and an object that has both and gravity in $48-$4F */
static void event_pushed_up(void)
{
    show_after_lift();
    select_active_kong();
    u16 k = CurObject, s = CurState;
    if (EventArg0 == 0) {
        u16 from = EventArg1;
        ASSUME(from == 0 || is_object(from));
        K_VX(k) = towards_front(k, K_VAR48(from));
        K_VY(k) = K_VAR4A(from);
        S_GRAVITY(s) = K_VAR4C(from);
        S_FALL_MAX(s) = K_VAR4E(from);
    } else {
        K_VY(k) = EventArg0;
        K_VX(k) = EventArg1;
        normal_fall_max();
        falling_gravity();
    }
    K_TOUCH(CurObject) = 0;
    if (Carried == OtherKong) { team_bounce(); return; }
    K_STATE(CurObject) = STATE_PUSHED_UP;
    bounce_animation();
}
NATIVE(0xB88755, event_pushed_up, RTS, 0) { event_pushed_up(); }

/* 27, $B887D2 */
static void event_bounce(void)
{
    select_active_kong();
    if (K_STATE(CurObject) == STATE_BALLOON_LIFT) return;
    normal_fall_max();
    camera_centre();
    if (Carried == OtherKong) {
        protect(CurObject, 4);
        pause_objects(0x80, 3);
        rising_gravity();
        team_bounce();
        return;
    }
    jump_speed();
    protect(CurObject, 4);
    pause_objects(0x80, 2);
    drop_carried();
    rising_gravity();
    u16 k = CurObject, was = K_STATE(k);
    if (was != STATE_RIDE_THROWN)
        K_STATE(k) = was == STATE_RELEASED || was == STATE_RELEASED_BOUNCE ? STATE_RELEASED_BOUNCE : STATE_BOUNCE;
    bounce_animation();
}
NATIVE(0xB887D2, event_bounce, RTS, 0) { event_bounce(); }

/* 30, $B88929: off an enemy's head; EventArg0 = speed sideways */
static void event_stomp(void)
{
    if (K_STATE(active_kong()) == STATE_TEAM_THROW) partner_off_shoulders();
    show_after_lift();
    select_active_kong();
    normal_fall_max();
    falling_gravity();
    camera_centre();
    u16 k = CurObject;
    K_VY(k) = MountType == MOUNT_SQUAWKS ? 0xFD00 : 0xF900;
    K_VX(k) = EventArg0;
    K_VX_GOAL(k) = 0;
    pause_objects(0x80, 2);
    protect(CurObject, 8);
    K_STATE(CurObject) = STATE_STOMP_BOUNCE;
    if (MountType != 0) set_ride_animation(0x72);
    else set_animation(Carried == OtherKong ? 0x23 : 0x1B);
}
NATIVE(0xB88929, event_stomp, RTS, 0) { event_stomp(); }

/* 28, $B8857E: a roll that hits an enemy goes on faster (by 1 up to 8 pixels per frame), if Y is held.
 * Bug: the constant 32 is the time without gravity and belongs into S_ROLL_TIME (state + $24); the original writes it into K_VY (object + $24), where
 * start_roll_animation() overwrites it at once with 1. */
static void event_roll_hit(void)
{
    pause_objects(0x80, 2);
    select_active_kong();
    u16 s = CurState;
    if (!(S_HELD(s) & 0x4000)) return;
    u16 v = S_ROLL_VX(s) + 0x0100;
    S_ROLL_VX(s) = less(v, 0x0800) ? v : 0x0800;
    K_VY(CurObject) = kong_constant(KC_ROLL_HIT_TIME);
    start_roll_animation();
    K_STATE(CurObject) = STATE_ROLL_HIT;
}
NATIVE(0xB8857E, event_roll_hit, RTS, 0) { event_roll_hit(); }

/* ---- barrels ------------------------------------------------------------------------------------------------------- */

/* 19, $B89319 */
static void event_enter_barrel(void)
{
    show_after_lift();
    select_active_kong();
    K_STATE(CurObject) = STATE_48;
    K_HITTABLE(CurObject) |= 0x80;
    if (partner_there()) {
        select_other_kong();
        K_STATE(CurObject) = STATE_HELD_BY;
        K_HITTABLE(CurObject) |= 0x80;
    }
    set_animation(0x47);                    /* the last selected one's: with two Kongs only the second gets it */
}
NATIVE(0xB89319, event_enter_barrel, RTS, 0) { event_enter_barrel(); }

/* 20, $B8934A: EventArg0/1 = frames without gravity and without steering, EventArg2/3 = speed */
static void event_barrel_fires(void)
{
    select_active_kong();
    u16 k = CurObject;
    K_VAR42(k) = EventArg0;
    K_VAR44(k) = EventArg1;
    K_VX(k) = EventArg2;
    K_VY(k) = EventArg3;
    K_TOUCH(k) = K_VAR48(k) = K_VAR4E(k) = 0;
    K_HITTABLE(k) &= 0xFF7F;
    if (partner_there()) K_HITTABLE(other_kong()) &= 0xFF7F;
    fire_barrel();
}
NATIVE(0xB8934A, event_barrel_fires, RTS, 0) { event_barrel_fires(); }

/* 13, 15, 16, 43, $B8938A: the event is a routine of the one who asks: EventArg2 = address, EventArg3 = bank */
static void event_call(void)
{
    ASSUME(is_kong(ActiveKong));            /* the routine called works with it; the game has only the two */
    CurObject = EventObject;
    Tmp32 = EventArg2;
    Tmp34 = EventArg3;
    cpu.x = EventObject;
    cpu.a = EventArg3;
    original(EventArg2 | (u32)(EventArg3 & 0xFF) << 16, RTL);
}
NATIVE(0xB8938A, event_call_far, RTL, 0) { event_call(); }
NATIVE(0xB89385, event_call, RTS, 0) { event_call(); }

/* ---- animals ------------------------------------------------------------------------------------------------------- */

/* the animal's object, where there is one */
static u16 the_mount(void) { ASSUME(Mount == 0 || is_object(Mount)); return Mount; }

/* $B895E5: Kong and animal change palettes (bits 0E00): the camera, the pad and the collision stay with the object that is moved, so the
 * animal's object is the one that sits on top; the pictures are exchanged by the animations */
static void swap_mount_palette(void)
{
    u16 k = active_kong(), m = the_mount();
    Tmp32 = K_ATTR(m);
    K_ATTR(m) = (K_ATTR(m) & 0xF1FF) | (K_ATTR(k) & 0x0E00);
    K_ATTR(k) = (K_ATTR(k) & 0xF1FF) | (Tmp32 & 0x0E00);
}
NATIVE(0xB895E5, swap_mount_palette, RTS, 0) { swap_mount_palette(); }

static void swap16(u16 a, u16 b) { Tmp32 = W16(b); W16(b) = W16(a); W16(a) = Tmp32; }

/* $B89609: ... and places */
static void swap_mount_place(void)
{
    u16 k = active_kong(), m = the_mount();
    swap16(k + 0x06, m + 0x06);             /* K_X */
    swap16(k + 0x1E, m + 0x1E);             /* K_TOUCH */
    K_TOUCH(k) &= 0xCFCF;
    K_FLOOR_Y(m) = K_FLOOR_Y(k);
    K_FLOOR_DIST(m) = K_FLOOR_DIST(k);
    swap16(k + 0x04, m + 0x04);
    swap16(k + 0x0A, m + 0x0A);
    swap16(k + 0x08, m + 0x08);
    K_VY(m) = K_TOUCH(m) & TOUCH_OBJECT ? 0x0400 : 0;
}
NATIVE(0xB89609, swap_mount_place, RTS, 0) { swap_mount_place(); }

/* $B8957C: empty in the original */
static void nothing_957c(void) { }
NATIVE(0xB8957C, nothing_957c, RTS, 0) { nothing_957c(); }

/* $B8958F: the animal that is left behind gets the Kong's place, except when there is ground at most 3 pixels below its own (then: false) */
static bool mount_takes_place(void)
{
    u16 m = the_mount(), k = active_kong();
    if (MountType != MOUNT_SQUITTER && MountType != MOUNT_SQUAWKS) {
        CurObject = m;
        u16 ground = ground_at_y(K_Y(m), m);
        if (ground & 0x8000) return false;
        u16 below = (u16)~ground + 0x6301 - K_Y(m);
        if (!(below & 0x8000)) return !less(below, 4);
    }
    K_Y(m) = K_Y(k);
    K_X(m) = K_X(k);
    K_Y_FRAC(m) = K_Y_FRAC(k);
    K_X_FRAC(m) = K_X_FRAC(k);
    K_TOUCH(k) &= 0xEFEF;
    K_TOUCH(m) = K_TOUCH(k);
    return true;
}
NATIVE(0xB8958F, mount_takes_place, RTS, C) { cpu.c = mount_takes_place(); }

/* $B88C33 */
static void silence_animal(void)
{
    play_sound(0x0441);
    play_sound(0x0542);
    play_sound(0x0643);
    play_sound(0x0744);
}
NATIVE(0xB88C33, silence_animal, RTS, 0) { silence_animal(); }

/* $B8939C */
static void end_palette_effect(void) { PaletteEffect &= 0xFF7F; active_kong_palette(); }
NATIVE(0xB8939C, end_palette_effect, RTS, 0) { end_palette_effect(); }

/* $B8949A: flying with the parrot */
static void start_squawks(void)
{
    u16 k = CurObject;
    K_STATE(k) = STATE_SQUAWKS;
    K_VY(k) = 0x0100;
    falling_gravity();
    if (K_VAR4A(the_mount()) & 1) S_FALL_MAX(CurState) = 0x0100;      /* one that only sinks */
    else normal_fall_max();
}
NATIVE(0xB8949A, start_squawks, RTS, 0) { start_squawks(); }

/* $B893DF: the active Kong is on Mount. The two words at $0D72/$0D74 come from a table for each Kong, one entry for each animal
 * (probably where the rider sits). */
static void mount_up(void)
{
    K_LAYER(the_mount()) = LAYER_RIDER;
    select_active_kong();
    u16 kind = (MountType - MOUNT_SQUITTER) & 0x1C;
    u32 seat = (ActiveKongIndex ? 0xB89472 : 0xB89486) + kind;
    W16(0x0D72) = mem16(seat);
    W16(0x0D74) = mem16(seat + 2);
    u16 k = CurObject;
    bool squawks = kind == MOUNT_SQUAWKS - MOUNT_SQUITTER;
    if (squawks) start_squawks();
    else if (kind == MOUNT_ENGUARDE - MOUNT_SQUITTER) { K_VY(k) = 0; K_STATE(k) = STATE_ENGUARDE; }
    else K_STATE(k) = STATE_RIDE_WALK;
    set_ride_animation(0x81);
    swap_mount_palette();
    swap_mount_place();
    if (squawks) new_trail(4, 0x60, 0);
    camera_normal();
}
NATIVE(0xB893DF, mount_up, RTS, 0) { mount_up(); }
NATIVE(0xB893DB, mount_up_far, RTL, 0) { mount_up(); }

/* 23, $B893AA: EventObject = the animal */
static void event_mount(void)
{
    if (state_flags(active_kong()) & SF_NO_TEAM) return;
    end_palette_effect();
    voice_sound(0x0540, 0x0540);
    camera_centre();
    u16 animal = EventObject;
    ASSUME(is_object(animal));              /* only request() writes it: the object that is being run */
    Mount = animal;
    CurObject = animal;
    MountType = K_TYPE(animal);
    K_STATE(animal) = 1;
    set_rider_animation(0x4F);
    mount_up();
}
NATIVE(0xB893AA, event_mount, RTS, 0) { event_mount(); }

/* 24, $B894C2: jumps off */
static void event_dismount(void)
{
    if (Mount == 0) return;
    voice_sound(0x0502, 0x0502);
    select_active_kong();
    u16 k = CurObject;
    W16(0x08B6) = K_STATE(k);
    K_LAYER(k) = LAYER_ACTIVE;
    Tmp32 = MountType == MOUNT_ENGUARDE ? 0xFE00 : MountType == MOUNT_SQUAWKS ? 0xFA00 : 0xF800;
    K_VY(k) = Tmp32;
    set_state(k, STATE_JUMP, 0x06);
    normal_fall_without_mount();
    u16 m = the_mount();
    CurObject = m;
    K_DRAW(m) = 0;
    K_LAYER(m) = LAYER_MOUNT;
    K_STATE(m) = W16(0x08B6) == STATE_SQUAWKS_LAND ? 10 : MountType == MOUNT_ENGUARDE ? 4 : 0;      /* states of the animals, not of the Kongs */
    K_VAR42(m) = 0x3C;
    K_VX(m) = K_VX_GOAL(m) = 0;
    set_mount_animation(0x0147);
    swap_mount_palette();
    if (!mount_takes_place()) swap_mount_place();
    if (MountType == MOUNT_SQUAWKS) new_trail(4, 6, 0);
    MountType = 0;
    Mount = 0;
    camera_normal();
}
NATIVE(0xB894C2, event_dismount, RTS, 0) { event_dismount(); }

/* 25, $B88B15: the sign behind which no animal may go: the animal turns into a thing. EventArg0 = which (bit 15: none), EventArg1 = value for it, bit 15 to the left */
static void event_no_animals(void)
{
    if (Mount == 0) {
        if (MountType == 0) return;
        silence_animal();                   /* the Kong was turned into the animal: back */
        select_active_kong();
        u16 k = CurObject;
        if (MountType == MOUNT_ENGUARDE) {
            K_LAYER(k) = LAYER_ACTIVE;
            MountType = 0;
            start_swimming();
        } else {
            remove_animal_extra();
            K_LAYER(k) = LAYER_ACTIVE;
            set_state(k, STATE_JUMP, 0x06);
            MountType = 0;
            Mount = 0;
            normal_fall();
        }
        set_palette(ActiveKongIndex ? 4 : 1, ActiveKong);
        select_active_kong();
        if (partner_there()) {
            GameFlags ^= GF_PARTNER;
            free_partner();                 /* sets it again */
        }
    } else {
        silence_animal();
        select_active_kong();
        u16 k = CurObject;
        K_LAYER(k) = LAYER_ACTIVE;
        if (MountType == MOUNT_ENGUARDE) {
            MountType = 0;
            start_swimming();
            select_active_kong();
        } else {
            set_state(k, STATE_JUMP, 0x06);
            normal_fall_without_mount();
        }
        swap_mount_palette();
        CurObject = the_mount();
        if (!mount_takes_place()) swap_mount_place();
        remove_object();
        MountType = 0;
        Mount = 0;
    }
    pause_objects(0x1C, 0x14);
    camera_normal();
    select_active_kong();
    if (!(EventArg0 & 0x8000)) {
        EventArg0 = allowed_animal(EventArg0);
        create_object_from(mem16(0xFF18CE + (u16)(EventArg0 << 1)));
        u16 thing = NewObject;
        K_VAR42(thing) = EventArg0;
        K_VAR4E(thing) = EventArg1 & 0x7FFF;
        K_VX(thing) = K_VX_GOAL(thing) = EventArg1 & 0x8000 ? 0xFC80 : 0x0380;
    }
    create_object(0x0124);
    create_object(0x0126);
}
NATIVE(0xB88B15, event_no_animals, RTS, 0) { event_no_animals(); }

/* ---- hits ----------------------------------------------------------------------------------------------------------- */

/* $B88DF7: Bug or not: a speed that the caller has just set is lost here */
static void hurt_jump(void)
{
    S_GRAVITY(CurState) = kong_constant(KC_HURT_GRAVITY);
    K_VY(CurObject) = kong_constant(KC_HURT_VY);
    cpu.x = CurObject;
}
NATIVE(0xB88DF7, hurt_jump, RTS, X) { hurt_jump(); }

/* $B890BC: on deadly ground: what it is made of sinks by 8 pixels ($0D54, probably) and the Kong with it */
static void sink_deadly_ground(void)
{
    u16 k = active_kong();
    if (!(K_TILE(k) & TILE_PIT)) return;
    W16(0x0D56) |= 1;
    W16(0x0D54) += 8;
    K_Y(k) += 8;
    K_VY(k) = 0;
}
NATIVE(0xB890BC, sink_deadly_ground, RTS, 0) { sink_deadly_ground(); }

static u16 animal_table(u16 address) { return mem16((u32)cpu.db << 16 | (u16)(address + ((u16)(MountType - MOUNT_SQUITTER) >> 1 & 0xFE))); }

/* $B88F14: each animal's cry; the table is in the same bank */
static void animal_cry(void)
{
    Tmp32 = 0x8F2F;
    play_sound(animal_table(0x8F2F));
}
NATIVE(0xB88F14, animal_cry, RTL, 0) { animal_cry(); }

/* $B89126: the animal runs away without the Kong */
static void animal_runs_off(void)
{
    set_mount_animation(0x014C);
    swap_mount_palette();
    if (!mount_takes_place()) swap_mount_place();
    MountType = 0;
    Mount = 0;
    pause_objects(0x80, 0x0E);
    camera_normal();
}

/* $B890E1 */
static void lose_animal(void)
{
    cpu.db = 0xB8;
    u16 m = the_mount();
    CurObject = m;
    K_ATTR(m) = (K_ATTR(m) & 0xCFFF) | 0x2000;
    if (K_TILE(active_kong()) & TILE_PIT) { W16(0x0D56) |= 1; K_STATE(m) = 9; }
    else K_STATE(m) = 2;
    K_LAYER(m) = LAYER_MOUNT;
    K_VAR42(m) = 0x3C;
    K_VAR44(m) = animal_table(0x914E);
    animal_runs_off();
}
NATIVE(0xB890E1, lose_animal, RTS, C) { lose_animal(); cpu.c = 1; }

/* the Kong falls off the parrot, looking to the left */
static void fall_off_squawks(void)
{
    select_active_kong();
    u16 k = CurObject;
    normal_fall_without_mount();
    K_HITTABLE(k) = 0x80;
    K_STATE(k) = STATE_HIT_FALL;
    K_TOUCH(k) = 0;
    set_animation(0xA0);
    K_VX(k) = K_VX_GOAL(k) = 0;
    K_ATTR(k) |= FACES_LEFT;
    K_VY(k) = 0xFB00;
    hurt_jump();
}

/* two players as a team: the game waits until the other player presses Start */
static void wait_for_start(u16 k, u16 state)
{
    K_STATE(k) = state;
    K_VAR4A(k) = 0;
    pause_objects(7, 0);
}

/* $B88F39: a hit while riding costs the animal instead of a Kong, except the parrot: it costs the rider. True (carry): that was it. */
static bool hit_while_riding(void)
{
    if (Mount == 0) return false;
    animal_cry();
    if (MountType == MOUNT_ENGUARDE) {
        select_active_kong();
        protect_and_blink();
        K_LAYER(CurObject) = LAYER_ACTIVE;
        K_VY(CurObject) = 0xFE00;
        MountType = 0;
        start_swimming();
        u16 m = the_mount();
        CurObject = m;
        K_LAYER(m) = LAYER_MOUNT;
        K_STATE(m) = 6;
        K_VAR42(m) = 0x3C;
        K_VX(m) = K_VX_GOAL(m) = 0x0400;
        K_ATTR(m) &= ~FACES_LEFT;
        K_VY(m) = K_VY_GOAL(m) = 0;
        animal_runs_off();
        return true;
    }
    if (MountType != MOUNT_SQUAWKS) {
        select_active_kong();
        protect_and_blink();
        K_LAYER(CurObject) = LAYER_ACTIVE;
        K_VY(CurObject) = 0xF800;
        set_state(CurObject, STATE_JUMP, 0x06);
        normal_fall_without_mount();
        lose_animal();
        return true;
    }
    sink_deadly_ground();
    bool had_partner = partner_there();
    GameFlags &= ~GF_PARTNER;
    fall_off_squawks();
    if (!had_partner) {
        u16 m = the_mount();
        CurObject = m;
        K_LAYER(m) = LAYER_MOUNT;
        K_STATE(m) = 0;
        set_mount_animation(0x0147);
        swap_mount_palette();
        swap_mount_place();
        Mount = 0;
        MountType = 0;
        pause_objects(3, 0x0100);
        return true;
    }
    swap_mount_palette();
    swap_mount_place();
    swap_active_kong();                     /* the other one flies on */
    other_kong_palette();
    K_VX(active_kong()) = K_VX_GOAL(active_kong()) = 0;
    mount_up();
    select_active_kong();
    set_rider_animation(0x4F);
    protect_and_blink();
    if (TwoPlayerMode == 1) wait_for_start(ActiveKong, STATE_WAIT_START);
    return true;
}
NATIVE(0xB88F39, hit_while_riding, RTS, C) { cpu.c = hit_while_riding(); }

/* $B88C89: a hit in a bonus level ends it */
static void end_bonus_level(void)
{
    pause_objects(0x80, 0x0100);
    play_song_effect(2);
    go_dark();
}

/* $B88E15: hit as an animal (the Kong was turned into one) */
static void hit_as_animal(void)
{
    play_sound(mem16(0xB88E0B + (u16)((u16)(MountType - MOUNT_SQUITTER) >> 1)));
    bool had_partner = partner_there();
    GameFlags &= ~GF_PARTNER;
    select_active_kong();
    u16 k = CurObject;
    if (had_partner) {                      /* he blinks, one Kong less */
        sink_deadly_ground();
        set_ride_animation(0x95);
        pause_objects(0x1F, 0x14);
        protect_and_blink();
        return;
    }
    K_TOUCH(k) = 0;
    set_ride_animation(0x95);
    K_ANIM_SPEED(k) = 0;
    pause_objects(6, 0x0100);
    hurt_jump();
    S_FALL_MAX(CurState) = kong_constant(KC_FALL_MAX);
    K_VX(k) = K_VX_GOAL(k) = towards_front(k, -0x0100);
    K_HITTABLE(k) = 0;
    K_STATE(k) = STATE_GOT_OFF;
    K_ATTR(k) |= 0x3000;
}

/* 35, $B88CA3 */
static void event_hit(void)
{
    show_after_lift();
    if (state_ignores_hits()) return;
    select_active_kong();
    if (!(W16(0x0D54) & 0x8000)) touch_ground_here();
    u16 k = active_kong();
    if ((K_TILE(k) & TILE_PIT) && !(W16(0x0D54) & 0x8000)) K_Y(k) = W16(0x0D54) + 0xC0;
    if (LevelKind == 1) { end_bonus_level(); return; }
    camera_centre();
    W16(0x0919) &= ~3;
    if ((PaletteEffect & 0x0300) == 0x0100) {
        PaletteEffect ^= 0x0100;
        other_kong_palette();
    }
    K_DRAW(k) = 0;
    K_SHAKE(k) = 0;
    camera_normal();
    if (hit_while_riding()) return;
    if (MountType != 0) { hit_as_animal(); return; }
    if (Carried == OtherKong) {
        select_other_kong();
        set_animation(0x29);
        select_active_kong();
    }
    W16(0x0D82) = 0;
    drop_carried();
    k = CurObject;
    look_as(k, ~K_HIT_SIDE(k));             /* towards what hit it */
    if (!partner_there()) {
        select_active_kong();
        k = CurObject;
        hurt_jump();
        K_VX(k) = K_VX_GOAL(k) = towards_front(k, -0x0100);
        K_HITTABLE(k) = 0x80;
        K_STATE(k) = STATE_DYING;
        normal_fall_max();
        set_animation(0x0A);
        return;
    }
    if (K_TILE(k) & TILE_PIT) W16(0x0D56) |= 1;
    SavedVX = K_VX(k);
    SavedVY = K_VY(k);
    SavedState = K_STATE(k);
    SavedXFrac = K_X_FRAC(k);
    SavedX = K_X(k);
    SavedYFrac = K_Y_FRAC(k);
    SavedY = K_Y(k);
    K_STATE(k) = STATE_HURT;
    K_VX(k) = K_VX_GOAL(k) = K_HITTABLE(k) = K_VAR42(k) = 0;
    normal_fall();
    K_VY(k) = kong_constant(KC_WAKE_VY);
    K_ATTR(k) &= ~FACES_LEFT;
    pause_objects(7, 0x0100);
    set_animation(0x29);
    select_other_kong();
    K_STATE(CurObject) = STATE_TAKEOVER_WAIT;
    K_VAR42(CurObject) = 0x24;
    K_HITTABLE(CurObject) = 0x80;
    select_active_kong();
    SavedXFrac = K_X(CurObject);            /* where STATE_TAKEOVER flies to */
    SavedYFrac = K_Y(CurObject);
}
NATIVE(0xB88CA3, event_hit, RTS, 0) { event_hit(); }

/* 34, $B88C9D: both are lost */
static void event_die(void) { GameFlags &= ~GF_PARTNER; event_hit(); }
NATIVE(0xB88C9D, event_die, RTS, 0) { event_die(); }

/* $B88A27: X = Kong, A = VY, Y = VX */
static void throw_off(u16 k, u16 vy, u16 vx)
{
    CurObject = k;
    K_VY(k) = vy;
    K_VX(k) = vx;
    K_VX_GOAL(k) = half(half(vx));
    K_STATE(k) = STATE_THROWN_OFF;
    create_object(0x36);
    set_animation(0xA0);
}
NATIVE(0xB88A27, throw_off, RTS, 0) 
{
    ASSUME(cpu.x == KONG1 || cpu.x == KONG2);   /* all three calls pass ActiveKong or OtherKong */
    throw_off(cpu.x, cpu.a, cpu.y);
}

/* 38, $B8899C: EventArg0/1 = speed. EventArg1 has no effect, see hurt_jump(). */
static void event_hit_by_boss(void)
{
    if (GameFlags & 0x8000) {
        select_active_kong();
        throw_off(ActiveKong, 0xF800, 0xFA00);
        if (!partner_there()) return;
        select_other_kong();
        throw_off(OtherKong, 0xFA00, 0xFB00);
        return;
    }
    W16(0x0919) &= ~3;
    select_active_kong();
    u16 k = CurObject;
    K_HITTABLE(k) = 0x80;
    set_state(k, STATE_HIT_FALL, 0xA0);
    K_VX(k) = K_VX_GOAL(k) = EventArg0;
    look_towards(k, ~EventArg0);
    K_VY(k) = EventArg1;
    hurt_jump();
    SavedXFrac = K_X(k);
    SavedYFrac = K_Y(k);
    if (!partner_there()) return;
    select_other_kong();
    K_STATE(CurObject) = STATE_TAKEOVER_WAIT;
    K_VAR42(CurObject) = 0;
    K_HITTABLE(CurObject) = 0;
    pause_objects(7, 0x0100);
}
NATIVE(0xB8899C, event_hit_by_boss, RTS, 0) { event_hit_by_boss(); }

/* 33, $B88A92: one Kong is lost for good, the other plays on (asked for by the barrier of the car race, $BECDA1) */
static void event_lose_21(void)
{
    select_active_kong();
    K_HITTABLE(CurObject) = 0x80;
    set_animation(0x1B);
    bool had_partner = partner_there();
    GameFlags &= ~GF_PARTNER;
    u16 k = CurObject;
    if (!had_partner) {
        K_STATE(k) = STATE_LOSE_6B;
        K_VX(k) = 0;
        K_VY(k) = 0xFB00;
        return;
    }
    K_STATE(k) = STATE_LOSE_6A;
    swap_active_kong();
    select_active_kong();
    k = CurObject;
    if (K_STATE(k) != STATE_CAUGHT_2) {
        if (TwoPlayerMode != 1) {
            start_falling(k);
            K_STATE(CurObject) = STATE_RELEASED;
            no_attack_boxes();
            return;
        }
        K_STATE(k) = STATE_WAIT_START_CAUGHT;
        pause_objects(7, 0);
    } else if (TwoPlayerMode == 1) {
        K_STATE(k) = STATE_CAUGHT_WAIT_START;
        pause_objects(7, 0);
    } else {
        K_STATE(k) = STATE_CAUGHT;
        pause_objects(7, 0x0A);
    }
    select_other_kong();
    K_VX(CurObject) = 0;
    K_VY(CurObject) = 0xFB00;
}
NATIVE(0xB88A92, event_lose_21, RTS, 0) { event_lose_21(); }

/* ---- the end of a level --------------------------------------------------------------------------------------------- */

/* $B8830E */
void won_on_ground(void)
{
    hide_all_three();
    select_active_kong();
    K_STATE(CurObject) = STATE_WON_WALK;
    if (MountType != 0) { set_ride_animation(0x9A); return; }
    set_animation(water_zone() == WATER_UNDER ? 0xA3 : 0xA1);
}
NATIVE(0xB8830E, won_on_ground, RTS, 0) { won_on_ground(); }

/* 39, $B88269: a fight is won. EventArg0 bit 14 = where to look */
static void event_won(void)
{
    GameFlags2 &= ~0x0010;
    show_after_lift();
    empty_hands();
    if (LevelKind == 3) {
        EventArg0 = 0xFFFF;
        event_no_animals();
        select_active_kong();
        K_STATE(CurObject) = STATE_FINALE_FALL;
        K_HITTABLE(CurObject) = 0x1E;
        if (!partner_there()) return;
        select_other_kong();
        follow_again(0x1F, 0x1C);
        return;
    }
    select_active_kong();
    u16 k = CurObject;
    look_as(k, EventArg0);
    if ((K_TOUCH(k) & TOUCH_GROUND) || MountType != 0) { won_on_ground(); return; }
    if (state_flags(k) & SF_WON) { K_STATE(k) = STATE_70; play_song_effect(1); return; }
    normal_fall_max();
    falling_gravity();
    after_landing();
    set_animation(0x3F);
    K_STATE(CurObject) = STATE_WON_FALL;
    K_VX_GOAL(CurObject) = 0;
}
NATIVE(0xB88269, event_won, RTS, 0) { event_won(); }

/* 40, $B88340 */
static void event_bonus_won(void)
{
    K_DRAW(active_kong()) = 0;
    K_DRAW(other_kong()) = 0;
    select_active_kong();
    K_LAYER(CurObject) = 0xF4;
    if (K_STATE(CurObject) == STATE_BALLOON_LIFT) set_animation(0x47);
    pause_objects(0x1F, 0x0100);
    play_song_effect(2);
    start_leaving();
}
NATIVE(0xB88340, event_bonus_won, RTS, 0) { event_bonus_won(); }

/* $B883D5 */
static void lose_life_music(void)
{
    if (GameFlags & GF_TIME_UP) return;
    lose_a_life();
    if (W16(0x1C) != ENDING_1F) play_song_effect(1);
}
NATIVE(0xB883D5, lose_life_music, RTL, 0) { lose_life_music(); }

/* 41, $B88379: fell out of the picture: shakes for $A0 frames unseen, then the level is left. $1C = the level's kind of scenery (probably) */
static void event_bonus_lost(void)
{
    show_after_lift();
    select_active_kong();
    if (W16(0x1C) == 0x0D) play_sound(0x077E);
    if (W16(0x1C) == 0x03) {                /* a splash of something at height $2C0 */
        create_object(0x18);
        K_Y(NewObject) = 0x02C0;
        play_sound(0x0766);
    }
    if (Mount != 0) {
        K_PICTURE(the_mount()) = 0;
        K_ANIM_STEP(the_mount()) = 0;
        Mount = 0;
        MountType = 0;
    }
    u16 k = CurObject;
    K_PICTURE(k) = 0;
    K_ANIM_STEP(k) = 0;
    K_STATE(k) = STATE_SHAKE_AND_LEAVE;
    K_VAR42(k) = 0xA0;
    K_HITTABLE(k) = 0;
    PauseObjects = 3;
    lose_life_music();
}
NATIVE(0xB88379, event_bonus_lost, RTS, 0) { event_bonus_lost(); }

/* 42, $B88864: the goal: EventArg0/1 = the place to jump to, 32 frames away */
static void event_goal(void)
{
    show_after_lift();
    end_palette_effect();
    partner_off_shoulders();
    drop_carried();
    hide_all_three();
    mark_level_won();
    if (W16(0x051B) != ENDING_1F) {
        if (WorldFlags & 4) voice_song(2, 3);
        else play_song_effect(4);
    }
    PlaceY = 0xA000;
    PlaceLeft = PlaceRight = 0x8000;
    CameraFlags |= 0xC000;
    select_active_kong();
    u16 k = CurObject;
    K_HITTABLE(k) |= 0x9E;
    S_FLAGS(CurState) &= ~4;
    normal_fall();
    K_VAR42(k) = EventArg0;
    K_VAR44(k) = EventArg1;
    K_ATTR(k) &= ~FACES_LEFT;
    K_STATE(k) = STATE_TO_TARGET;
    K_VY(k) = 0xFA00;
    u32 way = (u32)(u16)(K_VAR42(k) - K_X(k)) << 16 >> 5;      /* pixels / 32, with 16 bits of fraction */
    Tmp32 = way;
    Tmp34 = way >> 16;
    K_VX(k) = way >> 8;
    set_animation(0x06);
}
NATIVE(0xB88864, event_goal, RTS, 0) { event_goal(); }

/* 26, $B8874D: nothing left but four nop */
static void event_nothing(void) { show_after_lift(); }
NATIVE(0xB8874D, event_nothing, RTS, 0) { event_nothing(); }

/* ---- carrying it out -------------------------------------------------------------------------------------------------
 * Not in C, because one of the events leaves the level and waits for frames in there:
 * $B8805E  called by the loop over the objects ($B38007) once per frame. When a level is being left (GameFlags & GF_LEAVING) and the picture is dark, it
 *          files EVENT_LEAVE_2. Then $B8807D.
 * $B8807D  sets DB to $B8; if EventNumber is not 0, clears it and jumps through the table at $B88004 (45 addresses, number 1 first) to the routines above.
 *          Numbers 13, 15, 16 and 43 all are event_call().
 * $B8841C  45, EVENT_LEAVE_2: only a call of $BBBE01, which ends the level.
 * $B88421  44, EVENT_LEAVE: $059D = $FFFF, then jml $BBBE01. Bug: that returns with rtl, but the event was reached with jsr. Nobody files it. */
