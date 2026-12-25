/* The Kongs, $B88000-$B8BFFF, 1: what events and states share: choosing the Kong, pad, water, honey, ropes, hooks, edges, followers. docs/player.md */
#include "player_ext.h"

/* ---- the Kong that is worked on -------------------------------------------------------------------------- */

/* $B88092 */
static void select_kong(u16 kong, u16 state)
{
    ASSUME(is_kong(kong) && (state == KONG1_STATE || state == KONG2_STATE));
    CurState = state;
    CurObject = kong;
    ConstantsPtr = K_CONSTANTS(kong);
}
void select_active_kong(void) { select_kong(ActiveKong, ActiveKongState); }
NATIVE(0xB88092, select_active_kong, RTS, A | X | Y) { select_active_kong(); cpu.a = ConstantsPtr; cpu.x = CurObject; cpu.y = CurState; }
NATIVE(0xB8808E, select_active_kong_far, RTL, A | X | Y) { native_select_active_kong(); }

/* $B880AB */
void select_other_kong(void) { select_kong(OtherKong, OtherKongState); }
NATIVE(0xB880AB, select_other_kong, RTS, A | X | Y) { select_other_kong(); cpu.a = ConstantsPtr; cpu.x = CurObject; cpu.y = CurState; }
NATIVE(0xB880A2, select_other_kong_far, RTL, A | X | Y) { native_select_other_kong(); }

/* $B880A6 */
static void select_this_kong(u16 kong) { if (kong == ActiveKong) select_active_kong(); else select_other_kong(); }
NATIVE(0xB880A6, select_this_kong, RTS, X | Y) { select_this_kong(cpu.x); cpu.x = CurObject; cpu.y = CurState; }

/* the original reads its tables of constants with lda [$8E],y */
u16 kong_constant(u16 offset)
{
    ASSUME((ConstantsPtr == CONSTANTS_KONG1 || ConstantsPtr == CONSTANTS_KONG2) && W8(0x90) == 0xFF);
    return mem16((ConstantsPtr | (u32)W8(0x90) << 16) + offset);
}

/* the second word of each entry of the table at $B896B5 */
u16 state_flags(u16 kong) { return mem16(0xB896B7 + (u16)(K_STATE(kong) << 2)); }

/* $B8851B: result in the zero flag */
static u16 no_team_now(void) { return state_flags(active_kong()) & SF_NO_TEAM; }
NATIVE(0xB8851B, no_team_now, RTS, A | Z) { cpu.a = no_team_now(); cpu.z = cpu.a == 0; }

/* $B88C50 */
bool state_ignores_hits(void) { return state_flags(active_kong()) & SF_IGNORES_HIT; }
NATIVE(0xB88C50, state_ignores_hits, RTS, C) { cpu.c = state_ignores_hits(); }

/* $B880BC: STATE_BALLOON_LIFT hides both Kongs; whoever ends it shows them again */
void show_after_lift(void)
{
    if (K_STATE(active_kong()) != STATE_BALLOON_LIFT) return;
    K_DRAW(active_kong()) = 0;
    K_DRAW(other_kong()) = 0;
}
NATIVE(0xB880BC, show_after_lift, RTS, 0) { show_after_lift(); }

/* ---- pad --------------------------------------------------------------------------------------------------- */

/* $B8BAA8: times of the last two presses and releases of Y: the roll and the faster roll look at them */
void remember_run_button(void)
{
    u16 s = this_state();
    if (!((S_Y_BEFORE(s) ^ S_HELD(s)) & 0x4000)) return;
    S_Y_BEFORE(s) = S_HELD(s);
    if (S_HELD(s) & 0x4000) { S_Y_PRESSED2(s) = S_Y_PRESSED(s); S_Y_PRESSED(s) = FrameCounter; }
    else                    { S_Y_RELEASED2(s) = S_Y_RELEASED(s); S_Y_RELEASED(s) = FrameCounter; }
}
NATIVE(0xB8BAA8, remember_run_button, RTS, 0) { remember_run_button(); }

/* 16 tables of 39 addresses in bank $B8, one table for each button and for four "not held". The actions themselves are in $B8C01F-$B8CF4A. */
enum { TABLE_UP = 0xBB3F, TABLE_DOWN = 0xBB8D, TABLE_LEFT = 0xBBDB, TABLE_RIGHT = 0xBC29, TABLE_A = 0xBC77, TABLE_B = 0xBCC5, TABLE_X = 0xBD13, TABLE_Y = 0xBD61,
       TABLE_L = 0xBDAF, TABLE_R = 0xBDFD, TABLE_START = 0xBE4B, TABLE_SELECT = 0xBE99, TABLE_NO_LEFT_RIGHT = 0xBEE7, TABLE_NO_UP_DOWN = 0xBF35,
       TABLE_NO_B = 0xBF83, TABLE_NO_Y = 0xBFD1, INPUT_SETS = 39 };

/* $B8BACF, $B8BAD6 ... $B8BB38: sixteen times the same with another table */
static void button_action(u16 table)
{
    ASSUME(InputSet < INPUT_SETS);          /* all callers of read_pad() give a constant */
    ASSUME(W8(0x90) == 0xFF);               /* the bank of the tables of constants: $B3802C is the only write, with $FF; the actions read from there */
    cpu.a = cpu.x = InputSet << 1;
    original(0xB80000 | rom16(0xB80000 | (u16)(table + cpu.x)), RTS);
}
NATIVE(0xB8BACF, action_up, RTS, 0)            { button_action(TABLE_UP); }
NATIVE(0xB8BAD6, action_down, RTS, 0)          { button_action(TABLE_DOWN); }
NATIVE(0xB8BADD, action_left, RTS, 0)          { button_action(TABLE_LEFT); }
NATIVE(0xB8BAE4, action_right, RTS, 0)         { button_action(TABLE_RIGHT); }
NATIVE(0xB8BAEB, action_a, RTS, 0)             { button_action(TABLE_A); }
NATIVE(0xB8BAF2, action_b, RTS, 0)             { button_action(TABLE_B); }
NATIVE(0xB8BAF9, action_x, RTS, 0)             { button_action(TABLE_X); }
NATIVE(0xB8BB00, action_y, RTS, 0)             { button_action(TABLE_Y); }
NATIVE(0xB8BB07, action_l, RTS, 0)             { button_action(TABLE_L); }
NATIVE(0xB8BB0E, action_r, RTS, 0)             { button_action(TABLE_R); }
NATIVE(0xB8BB15, action_start, RTS, 0)         { button_action(TABLE_START); }
NATIVE(0xB8BB1C, action_select, RTS, 0)        { button_action(TABLE_SELECT); }
NATIVE(0xB8BB23, action_no_left_right, RTS, 0) { button_action(TABLE_NO_LEFT_RIGHT); }
NATIVE(0xB8BB2A, action_no_up_down, RTS, 0)    { button_action(TABLE_NO_UP_DOWN); }
NATIVE(0xB8BB31, action_no_b, RTS, 0)          { button_action(TABLE_NO_B); }
NATIVE(0xB8BB38, action_no_y, RTS, 0)          { button_action(TABLE_NO_Y); }

/* $B8B9C7: runs the actions of all buttons that are HELD (an action that wants a new press looks at KongPressed itself). Only for the active Kong, and
 * not while the picture fades. The order matters: an action may take buttons out of KongHeld and so stop the later ones.
 * True (carry): an action has set GameFlags2 bit 0: the state is another one now, the caller leaves the rest of its frame out. */
bool read_pad(u16 set)
{
    InputSet = set;
    GameFlags2 &= ~1;
    cpu.a = FadeStep;
    if (FadeStep != 0 || this_kong() != ActiveKong) return false;
    KongPressed = PadPressed;
    KongHeld = PadHeld;
    S_HELD(this_state()) = KongHeld;
    S_PRESSED(this_state()) = KongPressed;
    remember_run_button();
    if (KongHeld & 0x0200) button_action(TABLE_LEFT);
    else if (KongHeld & 0x0100) button_action(TABLE_RIGHT);
    else button_action(TABLE_NO_LEFT_RIGHT);
    if (KongHeld & 0x0800) button_action(TABLE_UP);
    else if (KongHeld & 0x0400) button_action(TABLE_DOWN);
    else button_action(TABLE_NO_UP_DOWN);
    button_action(KongHeld & 0x8000 ? TABLE_B : TABLE_NO_B);
    button_action(KongHeld & 0x4000 ? TABLE_Y : TABLE_NO_Y);
    if (KongHeld & 0x0080) button_action(TABLE_A);
    if (KongHeld & 0x0040) button_action(TABLE_X);
    if (KongHeld & 0x0020) button_action(TABLE_L);
    if (KongHeld & 0x0010) button_action(TABLE_R);
    if (KongHeld & 0x2000) button_action(TABLE_SELECT);
    if (KongHeld & 0x1000) button_action(TABLE_START);
    cpu.a = GameFlags2 & 1;
    return cpu.a != 0;
}
NATIVE(0xB8B9C7, read_pad, RTS, A | C) { cpu.c = read_pad(cpu.a); }

/* ---- sounds of the Kong that is played --------------------------------------------------------------------- */

/* $B89171, $B89186 */
void voice_song(u16 if_kong1, u16 if_kong2) { play_song_effect(ActiveKongIndex ? if_kong2 : if_kong1); }
NATIVE(0xB89171, voice_song, RTS, 0) { voice_song(cpu.x, cpu.y); }
void voice_sound(u16 if_kong1, u16 if_kong2) { play_sound(ActiveKongIndex ? if_kong2 : if_kong1); }
NATIVE(0xB89186, voice_sound, RTS, 0) { voice_sound(cpu.x, cpu.y); }
NATIVE(0xB89182, voice_sound_far, RTL, 0) { voice_sound(cpu.x, cpu.y); }

/* ---- hands ------------------------------------------------------------------------------------------------- */

/* The second Kong leaves the shoulders and gets a trail of 31 places to walk back on. */
static void partner_down(void)
{
    Carried = 0;
    K_STATE(other_kong()) = STATE_FOLLOW;
    K_LAYER(other_kong()) = LAYER_FOLLOWER;
    new_trail(0x1F, 0x1C, 0);
    K_LAYER(active_kong()) = LAYER_ACTIVE;
}

/* $B881BB */
void partner_off_shoulders(void) { if (Carried == OtherKong) partner_down(); }
NATIVE(0xB881BB, partner_off_shoulders, RTS, 0) { partner_off_shoulders(); }

/* $B88EBC: whatever is carried is let go; a barrel goes to the front with 1 pixel per frame and down with 4. The carry is always clear. */
void drop_carried(void)
{
    u16 thing = Carried;
    if (thing == 0) return;
    if (thing == OtherKong) { partner_down(); return; }
    ASSUME(is_object(thing));
    K_HIT(thing) = 5;
    K_VX(thing) = K_VX_GOAL(thing) = towards_front(thing, 0x0100);
    K_VY(thing) = 0x0400;
    throw_carried(thing);
    Carried = 0;
}
NATIVE(0xB88EBC, drop_carried, RTS, C) { drop_carried(); cpu.c = 0; }
NATIVE(0xB88EB8, drop_carried_far, RTL, 0) { drop_carried(); }

/* $B881B4: (its first half does what the second would do as well) */
void empty_hands(void) { partner_off_shoulders(); drop_carried(); }
NATIVE(0xB881B4, empty_hands, RTL, 0) { empty_hands(); }

/* $B8B7F4: the place of the carried thing: CarryDX is towards the front */
void keep_carried(void)
{
    cpu.a = 0;
    if (Carried == 0) return;
    u16 thing = other_kong(), k = active_kong();      /* sic: only right for the second Kong; a barrel is moved by its own routine */
    K_X(thing) = K_X(k) + towards_front(k, CarryDX);
    K_Y(thing) = K_Y(k) + CarryDY;
    K_LAYER(thing) = K_LAYER(k) + CarryLayer;
    cpu.a = K_ATTR(thing) = (K_ATTR(thing) & ~FACES_LEFT) | (K_ATTR(k) & FACES_LEFT);
    cpu.x = k;
}
NATIVE(0xB8B7F4, keep_carried, RTS, A | X) { keep_carried(); }
NATIVE(0xB8B7F0, keep_carried_far, RTL, 0) { keep_carried(); }

/* $B8B793: rides or carries: no rope can be taken */
bool hands_full(void) { cpu.a = MountType != 0 ? MountType : Carried; return cpu.a != 0; }
NATIVE(0xB8B793, hands_full, RTS, A | X | C) { cpu.c = hands_full(); }

/* ---- in the air --------------------------------------------------------------------------------------------- */

static void set_state(u16 k, u16 state, u16 animation) { K_STATE(k) = state; set_animation(animation); }
static void set_ride_state(u16 k, u16 state, u16 animation) { K_STATE(k) = state; set_ride_animation(animation); }

/* $B8B960: falls, with what is in the hands or under it. The original takes the Kong in X. */
void start_falling(u16 k)
{
    if (Carried != 0) {
        if (Carried == OtherKong) set_state(k, STATE_TEAM_FALL, 0x23);
        else set_state(k, STATE_CARRY_FALL, 0x17);
    } else if (MountType == 0) set_state(k, STATE_FALL, 0x07);
    else set_ride_state(k, MountType == MOUNT_SQUAWKS ? STATE_SQUAWKS : STATE_RIDE_FALL, 0x77);
}
NATIVE(0xB8B960, start_falling, RTS, A) { ASSUME(is_kong(cpu.x)); start_falling(cpu.x); }
NATIVE(0xB8B9B8, start_falling_far, RTL, 0) { ASSUME(is_kong(cpu.x)); start_falling(cpu.x); }

/* $B8B95B */
void fall_off(u16 k) { K_VY(k) = 0x0100; start_falling(k); }
NATIVE(0xB8B95B, fall_off, RTS, A) { ASSUME(is_kong(cpu.x)); fall_off(cpu.x); }
NATIVE(0xB8B9B4, fall_off_far, RTL, A) { ASSUME(is_kong(cpu.x)); fall_off(cpu.x); }

/* $B8B8DA: on foot: when the ground is 4 or more pixels below, falling begins; on the steepest slope of the level sliding does. */
void walk_off_edge(void)
{
    u16 k = this_kong();
    if (K_ANIM_FLAGS(k) & 1) return;
    if ((K_FLOOR_Y(k) & 0x8000) || !less(K_FLOOR_Y(k) - K_Y(k), 4)) { fall_off(k); return; }
    if ((K_TOUCH(k) & 0x0011) != TOUCH_GROUND) return;
    if ((K_TILE(k) & TILE_SLOPE) != SteepestSlope) return;
    look_towards(k, ~K_TILE(k));            /* bit 15 of the tile: which way the slope goes; down */
    K_VY(k) = 0x0800;
    if (Carried != 0) {
        if (Carried == OtherKong) set_state(k, STATE_TEAM_FALL, 0x23);
        else set_state(k, STATE_CARRY_FALL, 0x17);
    } else if (MountType != 0) set_ride_state(k, STATE_RIDE_FALL, 0x77);
    else set_state(k, STATE_SLOPE_FALL, 0x1A);
}
NATIVE(0xB8B8DA, walk_off_edge, RTS, 0) { walk_off_edge(); }

/* $B8B8AB: a roll that leaves the ground, or is on the steepest kind of slope, gets its time without gravity */
void roll_over_edge(void)
{
    u16 k = this_kong();
    if ((K_TILE(k) & TILE_SLOPE) != 6) {
        if (!(K_FLOOR_Y(k) & 0x8000) && less(K_FLOOR_Y(k) - K_Y(k), 4)) return;
        if ((K_TOUCH(k) & (TOUCH_GROUND_BEFORE | TOUCH_GROUND)) != TOUCH_GROUND_BEFORE) return;
    }
    S_ROLL_TIME(this_state()) = kong_constant(KC_ROLL_HIT_TIME);
}
NATIVE(0xB8B8AB, roll_over_edge, RTS, 0) { roll_over_edge(); }

/* ---- water ------------------------------------------------------------------------------------------------- */

/* $B8B6A7: for CurObject; $B38E9E asks for things that are no Kongs, too */
u16 water_zone(void)
{
    cpu.x = CurObject;
    cpu.a = WATER_NONE;
    if (WaterY & 0x8000) return WATER_NONE;
    u16 above = WaterY - K_Y(this_object());
    if (less(above, -20)) return cpu.a = WATER_UNDER;
    return cpu.a = less(above, -8) ? WATER_NONE : WATER_ABOVE;
}
NATIVE(0xB8B6A7, water_zone, RTS, A | X | Z | N) { cpu.a = water_zone(); set_nz(cpu.a); }
NATIVE(0xB8B6A3, water_zone_far, RTL, A | X | Z | N) { cpu.a = water_zone(); set_nz(cpu.a); }

/* $B8B6C7 */
void set_swim_gravity(void)
{
    S_GRAVITY(this_state()) = kong_constant(KC_SWIM_GRAVITY);
    S_FALL_MAX(this_state()) = kong_constant(KC_SWIM_FALL_MAX);
}
NATIVE(0xB8B6C7, set_swim_gravity, RTS, 0) { set_swim_gravity(); }

/* $B8B6E0 */
void start_swimming(void)
{
    set_swim_gravity();
    u16 k = this_kong();
    if (MountType != MOUNT_ENGUARDE) { set_state(k, STATE_SWIM, 0x43); return; }
    K_VY(k) = half(half(K_VY(k)));
    K_VY_GOAL(k) = 0;
    set_ride_state(k, STATE_ENGUARDE, 0x5E);
}
NATIVE(0xB8B6E0, start_swimming, RTS, A) { start_swimming(); }
NATIVE(0xB8B6DC, start_swimming_far, RTL, 0) { start_swimming(); }

static void die_by_place(void) { create_object(0x36); request_a(EVENT_HIT); }

/* $B8B615: in levels with feature $20 the liquid hurts (while $0915 is 0). True: hurt. */
bool hurt_by_water(void)
{
    if ((cpu.a = LevelFeatures & 0x0020) == 0) return false;
    if ((cpu.a = K_HITTABLE(this_kong()) & 0x80) != 0) return false;
    if ((cpu.a = W16(0x0915)) != 0) return false;
    die_by_place();
    play_sound(0x066D);
    return true;
}
NATIVE(0xB8B615, hurt_by_water, RTS, A | C) { cpu.c = hurt_by_water(); }

/* $B8B5DA */
void check_water(void)
{
    if (water_zone() != WATER_UNDER || hurt_by_water()) return;
    cpu.a = MountType;
    if (MountType != 0 && MountType != MOUNT_ENGUARDE) return;
    partner_off_shoulders();
    drop_carried();
    start_swimming();
}
NATIVE(0xB8B5DA, check_water, RTS, A) { check_water(); }

/* ---- hooks, honey ------------------------------------------------------------------------------------------ */

/* $B8B644: a hook that is touched and is not the one just left. A hook that is touched no more may be taken again. */
static bool new_hook(void)
{
    if (NewHook == 0) { Hook = 0; return false; }
    if (NewHook == Hook) { NewHook = 0; return false; }
    return true;
}
NATIVE(0xB8B644, new_hook, RTS, C) { cpu.c = new_hook(); }

/* $B8B65A */
bool on_honey_floor(void)
{
    u16 k = this_kong();
    return (K_TOUCH(k) & 0x0101) == 0x0101 && (K_TILE(k) & TILE_HONEY);
}
NATIVE(0xB8B65A, on_honey_floor, RTS, C) { cpu.c = on_honey_floor(); }

/* $B8B671: runs into a wall, and the ground one pixel further (which is higher) is of honey */
static bool at_honey_wall(void)
{
    u16 k = this_kong();
    if (!(K_TOUCH(k) & TOUCH_WALL)) return false;
    u16 top = ground_to_y(ground_ahead(K_X(k) + towards_front(k, 1), k));
    return ((u16)(top - K_Y(k)) & 0x8000) && (TileHere & TILE_HONEY);
}
NATIVE(0xB8B671, at_honey_wall, RTS, C) { cpu.c = at_honey_wall(); }

/* $B8B5C3: after each move on foot or in the air: hook, honey, water */
void check_places(void)
{
    if (new_hook()) {
        if (request_a(EVENT_HOOK)) cpu.a = EventArg0 = NewHook;
        return;
    }
    if (LevelFeatures & 0x0800) {
        if (at_honey_wall()) { request_a(EVENT_HONEY_WALL); return; }
        if (on_honey_floor()) { request_a(EVENT_HONEY_FLOOR); return; }
    }
    check_water();
}
NATIVE(0xB8B5C3, check_places, RTS, A) { check_places(); }

/* ---- ropes ------------------------------------------------------------------------------------------------- */

/* $B8B7A0: going down from 39 pixels above the Kong: the last place in a row that is rope. Its height + 1 in $5E, its tile in $52. */
static void find_rope_end(void)
{
    u16 k = this_kong();
    W16(0x52) = 0;
    Scratch60 = 0x28;
    Scratch5E = K_Y(k) - 0x28;
    do {
        Scratch5E++;
        ground_at_y(Scratch5E, k);
        if (!(TileBelow & 0x1000)) return;
        W16(0x52) = TileBelow;
    } while (--Scratch60 != 0);
}
NATIVE(0xB8B7A0, find_rope_end, RTS, 0) { find_rope_end(); }

/* $B8B714 */
void look_for_rope(void)
{
    if ((cpu.a = LevelFeatures & 0x00C0) == 0 || hands_full()) return;
    if ((cpu.a = RopeWait) != 0) { RopeWait--; return; }
    u16 k = this_kong();
    u16 tile = W16(0x76) = K_TILE(k);
    enum Rope rope = find_rope();
    cpu.x = k;
    if (rope == ROPE_UPRIGHT) {
        if (!request_a(EVENT_ROPE_UP)) return;
        EventArg0 = 0;
        cpu.a = EventArg1 = TileBelow;
    } else if (rope == ROPE_LEVEL) {
        cpu.a = K_STATE(k);
        if (K_STATE(k) == STATE_ROPE_JUMP) return;
        if (request_a(EVENT_ROPE_ACROSS)) cpu.a = EventArg0 = Scratch5E;
    } else if (rope == ROPE_NONE || !(K_VY(k) & 0x8000)) {
        cpu.a = K_TILE(k) = tile;           /* none: the look has overwritten it */
    } else {                                /* on the way up, the hands are over the rope's end: it is taken when the end is less than 20 pixels above the feet */
        find_rope_end();
        u16 d = cpu.a = K_Y(k) - Scratch5E;
        cpu.x = k;
        if ((d & 0x8000) || !less(d, 0x14)) return;
        if (!request_a(EVENT_ROPE_UP)) return;
        EventArg0 = Scratch5E;
        cpu.a = EventArg1 = W16(0x52);
    }
}
NATIVE(0xB8B714, look_for_rope, RTS, A | X) { look_for_rope(); }

/* ---- places that kill, the camera's ground ------------------------------------------------------------------ */

/* $B8B53A: below the picture (32 pixels), or on something deadly */
void die_below_picture(void)
{
    u16 k = this_kong();
    if (less(K_Y(k) - CameraY, 0x0120)) {
        if (!(K_TOUCH(k) & TOUCH_PIT)) {
            if (!(K_TILE(k) & TILE_PIT) || (K_TOUCH(k) & 0x1001) != TOUCH_GROUND) return;
            if (!(W16(0x0D54) & 0x8000) && (WaterCurrent & 0x8000) && WaterCurrent < 0x9000) return;
        }
        if (!(K_HITTABLE(k) & 0x80)) die_by_place();
        return;
    }
    if (k == OtherKong) {                   /* the second Kong is just gone */
        K_STATE(k) = STATE_ABSENT;
        K_PICTURE(k) = 0;
        K_ANIM_STEP(k) = 0;
        K_ANIM_SPEED(k) = 0;
        return;
    }
    if (K_STATE(k) == STATE_BARREL_SHOT && (K_VAR48(k) & 1)) return;       /* this shot leads out of the level */
    if (LevelKind == 1) { request(EVENT_BONUS_WON); PauseObjects = 3; }     /* a fall ends a bonus level, no life is lost */
    else request(EVENT_BONUS_LOST);
}
NATIVE(0xB8B53A, die_below_picture, RTS, 0) { die_below_picture(); }

/* $B8B516: $0935 = height of the last ground stood on, or the Kong's when it is lower: the camera does not follow a jump */
void note_camera_ground(void)
{
    u16 k = this_kong();
    if ((K_TOUCH(k) & TOUCH_GROUND) || less(K_Y(k), W16(0x0935))) W16(0x0935) = K_Y(k);
}
NATIVE(0xB8B516, note_camera_ground, RTS, 0) { note_camera_ground(); }

/* $B8B530 */
void hold_animation(void) { cpu.a = K_ANIM_FLAGS(this_kong()) |= 0xE000; }
NATIVE(0xB8B530, hold_animation, RTS, A) { hold_animation(); }

/* $B88C65: the small picture of the animal (kind $134, docs/objects.md) goes away with the animal */
void remove_animal_extra(void)
{
    for (u16 o = OBJECTS_FIRST; o != OBJECTS_END; o += OBJECT_SIZE) {
        if (K_TYPE(o) != 0x0134) continue;
        u16 before = CurObject;
        CurObject = o;
        remove_object();
        CurObject = before;
        return;
    }
}
NATIVE(0xB88C65, remove_animal_extra, RTS, 0) { remove_animal_extra(); }

/* $B8A186: looks at the ground without moving */
void touch_ground_here(void)
{
    u16 k = this_kong(), vx = K_VX(k), vy = K_VY(k);
    K_VX(k) = K_VY(k) = 0;
    move_and_collide();
    k = this_kong();
    K_VY(k) = vy;
    cpu.a = K_VX(k) = vx;
}
NATIVE(0xB8A186, touch_ground_here, RTS, A) { touch_ground_here(); }

/* ---- the second Kong ---------------------------------------------------------------------------------------- */

/* $B8B7C9: speed to SavedXFrac (a place, in pixels) in 16 frames */
void approach_trail_x(void)
{
    u16 k = this_kong(), d = SavedXFrac - K_X(k);
    Tmp32 = d;
    if (d != 0) Tmp34 = distance(SavedXFrac, K_X(k));
    K_VX(k) = d << 4;
}
NATIVE(0xB8B7C9, approach_trail_x, RTS, 0) { approach_trail_x(); }

/* $B8B863: speed for a distance: 1/16 of it, at least 3 pixels; under 4 pixels all of it at once, from 128 on 64 pixels */
static u16 homing_speed(u16 d)
{
    if (d == 0) return 0;
    u16 n = distance(d, 0), v;
    if (!less(n, 0x80)) v = 0x4000;
    else if (less(n, 4)) v = (u16)(n << 8 | n >> 8);
    else v = less(n << 4, 0x0300) ? 0x0300 : n << 4;
    return d & 0x8000 ? -v : v;
}
NATIVE(0xB8B863, homing_speed, RTS, A | X)
{
    ASSUME(cpu.z == (cpu.a == 0) && cpu.n == cpu.a >> 15);      /* both callers come straight from the subtraction */
    cpu.a = homing_speed(cpu.a);
}

/* $B8B843 */
void fly_to_saved_place(void)
{
    u16 k = this_kong();
    K_VX(k) = homing_speed(SavedXFrac - K_X(k));
    K_VY(k) = homing_speed(SavedYFrac - K_Y(k));
}
NATIVE(0xB8B843, fly_to_saved_place, RTS, 0) { fly_to_saved_place(); }

/* $B8B833 */
void go_absent(u16 k)
{
    K_STATE(k) = STATE_ABSENT;
    K_PICTURE(k) = 0;
    K_ANIM_STEP(k) = 0;
    K_HITTABLE(k) = 0;
}
NATIVE(0xB8B831, go_absent_current, RTS, 0) { go_absent(this_kong()); }
NATIVE(0xB8B833, go_absent, RTS, 0) { ASSUME(is_kong(cpu.x)); go_absent(cpu.x); }
NATIVE(0xB8B83F, go_absent_far, RTL, 0) { ASSUME(is_kong(cpu.x)); go_absent(cpu.x); }

/* $B8A14E */
void come_up_shoulders(void)
{
    u16 k = this_kong();
    K_HITTABLE(k) &= 0xFFE7;
    K_LAYER(k) = LAYER_FOLLOWER;
    set_animation(0x40);
}
NATIVE(0xB8A14E, come_up_shoulders, RTS, 0) { come_up_shoulders(); }

/* $B8A131: up to the shoulders, 28 pixels above the feet, in 31 frames */
void climb_to_shoulders(void)
{
    K_STATE(this_kong()) = STATE_CLIMB_SHOULDERS;
    new_trail_to(0x1F, 0x1C, 0, -0x1C);
    come_up_shoulders();
}
NATIVE(0xB8A131, climb_to_shoulders, RTS, 0) { climb_to_shoulders(); }

/* $B8A57C */
void start_flying_to_other(void)
{
    u16 k = this_kong();
    K_VX(k) = K_VY(k) = 0x0100;
    set_state(k, STATE_FLY_TO_OTHER, 0x40);
}
NATIVE(0xB8A57C, start_flying_to_other, RTL, 0) { start_flying_to_other(); }

/* $B8A6A9: brightness 15, darker every third frame; $B8805E ends the level when it is dark */
void go_dark(void)
{
    set_brightness(0x830F);
    GameFlags |= cpu.a = GF_LEAVING;
}
NATIVE(0xB8A6A9, go_dark, RTS, A) { go_dark(); }

/* $B8A699 */
void start_leaving(void)
{
    K_STATE(other_kong()) = STATE_ABSENT;
    K_STATE(active_kong()) = STATE_LEAVING;
    go_dark();
}
NATIVE(0xB8A699, start_leaving, RTS, A) { start_leaving(); }
NATIVE(0xB8A691, start_leaving_far, RTL, 0) { start_leaving(); }

/* $B8AA00: sets up STATE_TAG_ARC: 32 frames from where the second Kong is to the active one, on a jump's curve */
static void start_tag_arc(void)
{
    u16 k = other_kong(), to = active_kong();
    SavedXFrac = K_X(k);
    SavedYFrac = K_Y(k);
    K_VX(k) = K_VY(k) = 0;
    K_VAR42(k) = 0x20;
    K_VX_GOAL(k) = K_X(to) - K_X(k);
    K_VY_GOAL(k) = K_Y(to) - K_Y(k);
    K_VAR46(k) = K_VAR44(k) = 0xFA00;
    K_VAR48(k) = K_X(to);
    K_VAR4A(k) = K_Y(to);
}
NATIVE(0xB8AA00, start_tag_arc, RTS, 0) { start_tag_arc(); }

/* $B8A98E: the second Kong is freed (from the thing in CurObject, a barrel) */
void free_partner(void)
{
    if ((GameFlags & GF_PARTNER) || (state_flags(active_kong()) & SF_HURT)) return;
    ASSUME(is_mount_type(MountType));
    if (MountType != 0 && Mount == 0) {     /* the Kong is an animal: the other one cannot be shown */
        GameFlags |= GF_PARTNER;
        mount_partner();
        return;
    }
    ASSUME(is_object(CurObject));
    u16 barrel = CurObject, k = other_kong();
    K_X(k) = K_X(barrel);
    K_Y(k) = K_Y(barrel);
    K_HITTABLE(k) = 0;
    K_STATE(k) = STATE_TAG_ARC;
    K_TOUCH(k) = 0;
    GameFlags |= GF_PARTNER;
    select_other_kong();
    set_animation(0x06);
    start_tag_arc();
    CurObject = barrel;
    pause_objects(0x0F, 0x00F0);
}
NATIVE(0xB8A98E, free_partner, RTS, 0) { free_partner(); }
NATIVE(0xB8A98A, free_partner_far, RTL, 0) { free_partner(); }
