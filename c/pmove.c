/* Movement: speeds, gravity, the move that the ground holds, slopes, ropes, thrown things; protection, pause, requests. $B8CD97, $B8CE78-$B8D8D0.
 * The first half serves every object of the game, the rest the Kongs. docs/pmove.md */
#include "pmove.h"

/* ---- one step ----------------------------------------------------------------------------------------------------------------------- */

/* A place of 24 bits: fraction, pixels (16). The result is the carry that some callers hand on: the original adds the last byte as a word, with the byte behind it. */
static bool add_speed(u16 place, u16 speed)
{
    u32 low = (u32)W16(place) + speed, high = (u32)W16(place + 2) + (speed & 0x8000 ? 0xFFFF : 0) + (low >> 16);
    W16(place) = low;
    W8(place + 2) = high;
    return high > 0xFFFF;
}
static bool step_x(u16 o) { return add_speed(o + 0x05, OBJ_XSPEED(o)); }
static void step_y(u16 o) { add_speed(o + 0x09, OBJ_YSPEED(o)); }

void move_x(void) { step_x(this_object()); }
NATIVE(0xB8D7FE, move_x_only, RTS, X) { move_x(); cpu.x = CurObject; }
void move_y(void) { step_y(this_object()); }
NATIVE(0xB8D817, move_y_only, RTS, X) { move_y(); cpu.x = CurObject; }

/* $B8CF83 */
bool move_free(void) { step_y(this_object()); return step_x(CurObject); }
NATIVE(0xB8CF83, move_free, RTS, X | C) { cpu.c = move_free(); cpu.x = CurObject; }
NATIVE(0xB8CF7F, move_free_far, RTL, X | C) { cpu.c = move_free(); cpu.x = CurObject; }

/* ---- a speed comes nearer to its goal ------------------------------------------------------------------------------------------------- */

/* The 43 routines of the table $B8D059: the part of the difference that is added in a frame, made of up to three shifts (1/32 + 1/128 = 5/128).
 * Each shift drops its own rest. 26 is "all at once"; 27 is 7 and 28-42 are 11-25 once more. */
typedef struct { u8 first, second, third; } Curve;
enum { CURVES = 43 };
static const Curve curves[27] = {
    /*  0 */ { 8 }, { 7 }, { 6 }, { 5 },                                    /* 1/256, 1/128, 1/64, 1/32 */
    /*  4 */ { 5, 7 }, { 5, 6 }, { 5, 6, 7 },                               /* 5/128, 6/128, 7/128 */
    /*  7 */ { 4 }, { 4, 6 }, { 4, 5 }, { 4, 5, 6 },                        /* 4/64, 5/64 ... 7/64 */
    /* 11 */ { 3 }, { 3, 4 },                                               /* 2/16, 3/16 */
    /* 13 */ { 2 }, { 2, 4 }, { 2, 3 }, { 2, 3, 4 },                        /* 4/16 ... 7/16 */
    /* 17 */ { 1 }, { 1, 4 }, { 1, 3 }, { 1, 3, 4 }, { 1, 2 }, { 1, 2, 4 }, { 1, 2, 3 },        /* 8/16 ... 14/16 */
    /* 24 */ { 0 }, { 0 }, { 0 },                                           /* 15/16, all, all: see below */
};
enum { CURVE_15_16 = 24, CURVE_WHOLE = 25, CURVE_AT_ONCE = 26 };

/* scratch: $26 has the number * 2, or the first part when there are two; $28 the second when there are three.
 * The carry they leave: of one shift, the last bit shifted out; of two or three, 0, from their addition; 15/16: set unless the sixteenth is 0;
 * "all" and "at once" leave it as it was */
static u16 curve_step(u16 curve, u16 difference, bool *carry)
{
    if (curve > CURVE_AT_ONCE) curve = curve == 27 ? 7 : curve - 17;
    if (curve == CURVE_AT_ONCE) return 0;
    if (curve == CURVE_WHOLE) return difference;
    if (curve == CURVE_15_16) { Scratch26 = difference; *carry = difference >> 4 != 0; return difference - (difference >> 4); }
    Curve c = curves[curve];
    u16 step = difference >> c.first;
    *carry = !c.second && (difference >> (c.first - 1) & 1);
    if (c.second) { Scratch26 = step; step += difference >> c.second; }
    if (c.third) { Scratch28 = difference >> c.second; step += difference >> c.third; }
    return step;
}

/* a difference too small for a step is made up at once. Returns the carry the original leaves, which enemies' movement programs hand on (c/enemy_move.c):
 * of the addition of the step to the speed; with no step, what the step's routine left of `goal - speed` (`goal_carry` for the one that then adds the
 * goal's two parts once more) */
static bool approach(u16 speed_at, u16 goal, u16 curve, const bool *goal_carry)
{
    ASSUME(curve < CURVES);                 /* constants of the callers and of the tables of speeds */
    Scratch26 = curve * 2;
    u16 speed = W16(speed_at), difference = goal - speed;
    bool carry = goal >= speed;
    u16 step = curve_step(curve, absolute(difference), &carry);
    bool whole = curve == CURVE_WHOLE || curve == CURVE_WHOLE + 17;        /* only an `rts`: no step is not noticed there, and 0 is added */
    if (step == 0 && !whole) { W16(speed_at) = goal; return goal_carry ? *goal_carry : carry; }
    step = negative(difference) ? -step : step;
    W16(speed_at) = speed + step;
    return ((u32)speed + step) >> 16;
}

/* $B8CFD8. The water line of a level uses it, too: area scene puts $0D26 into CurObject, and WaterSpeed and WaterSpeedWanted lie where an object has speed and goal */
enum { WATER_LINE = 0x0D26 };
bool approach_vy(u16 curve) { u16 o = CurObject == WATER_LINE ? WATER_LINE : this_object(); return approach(o + 0x24, OBJ_YTARGET(o), curve, NULL); }
NATIVE(0xB8CFD8, approach_vy, RTS, Y | C) { cpu.c = approach_vy(cpu.a); cpu.y = CurObject; }
NATIVE(0xB8CFD4, approach_vy_far, RTL, Y | C) { cpu.c = approach_vy(cpu.a); cpu.y = CurObject; }

/* $B8D014 */
bool approach_vx(u16 curve)
{
    u16 o = this_object();
    u32 goal = (u32)OBJ_XTARGET(o) + OBJ_XPUSH(o);
    bool over = goal >> 16;
    return approach(o + 0x20, goal, curve, &over);
}
NATIVE(0xB8D014, approach_vx, RTS, Y | C) { cpu.c = approach_vx(cpu.a); cpu.y = CurObject; }
NATIVE(0xB8D010, approach_vx_far, RTL, Y | C) { cpu.c = approach_vx(cpu.a); cpu.y = CurObject; }

/* ---- gravity of a Kong ------------------------------------------------------------------------------------------------------------------ */

/* $B8CF68 */
void apply_gravity(void)
{
    u16 k = this_kong(), s = this_state(), vy = K_VY(k) + S_GRAVITY(s);
    if (!negative(vy) && vy >= S_FALL_MAX(s)) vy = S_FALL_MAX(s);
    K_VY(k) = vy;
}
NATIVE(0xB8CF68, apply_gravity, RTS, 0) { apply_gravity(); }

/* the constant for the Kong on foot, or for the animal that is ridden or that the Kong has been turned into */
static u16 by_animal(u16 on_foot, u16 first_riding) { return kong_constant(MountType == 0 ? on_foot : riding(first_riding)); }

/* $B8CE78 */
void rising_gravity(void) { S_GRAVITY(this_state()) = by_animal(KC_GRAVITY_RISING, KC_GRAVITY_RISING_RIDING); }
NATIVE(0xB8CE78, rising_gravity, RTS, 0) { rising_gravity(); }

/* $B8CE99 */
void falling_gravity(void) { S_GRAVITY(this_state()) = by_animal(KC_GRAVITY, KC_GRAVITY_RIDING); }
NATIVE(0xB8CE99, falling_gravity, RTS, X) { falling_gravity(); }
NATIVE(0xB8CE95, falling_gravity_far, RTL, X) { falling_gravity(); }

/* a Kong that has been turned into the parrot sinks slower than the parrot that carries one */
static bool is_parrot(void) { return MountType == MOUNT_SQUAWKS && Mount == 0; }

/* $B8CEBA */
void normal_fall_max(void) { S_FALL_MAX(this_state()) = is_parrot() ? kong_constant(KC_PARROT_FALL_MAX) : by_animal(KC_FALL_MAX, KC_FALL_MAX_RIDING); }
NATIVE(0xB8CEBA, normal_fall_max, RTS, X) { normal_fall_max(); }
NATIVE(0xB8CEB6, normal_fall_max_far, RTL, X) { normal_fall_max(); }

/* $B8CEE7 */
void fast_fall_max(void) { S_FALL_MAX(this_state()) = is_parrot() ? kong_constant(KC_PARROT_FAST_FALL_MAX) : by_animal(KC_FAST_FALL_MAX, KC_FAST_FALL_MAX_RIDING); }
NATIVE(0xB8CEE7, fast_fall_max, RTS, 0) { fast_fall_max(); }

/* $B8CF5E */
void end_of_rise(void) { if (!negative(K_VY(this_kong()))) falling_gravity(); }
NATIVE(0xB8CF5E, end_of_rise, RTS, 0) { end_of_rise(); }

/* $B8CF4B */
void turn_to_goal_speed(void)
{
    u16 k = this_object();
    if (K_VX_GOAL(k) != 0) look_towards(k, K_VX_GOAL(k));
}
NATIVE(0xB8CF4B, turn_to_goal_speed, RTS, 0) { turn_to_goal_speed(); }

/* $B8D225 */
void stay_in_picture(void)
{
    u16 k = this_object(), left = CameraX + 0x10, place = K_X(k) - left;
    cpu.a = place - 0xE0;                               /* read later by mistake: the test at the end of a Kong's turn, area player */
    if (negative(place)) cpu.a = K_X(k) = left;
    else if (!less(place, 0xE0)) cpu.a = K_X(k) = left + 0xE0;
}
NATIVE(0xB8D225, stay_in_picture, RTS, A) { stay_in_picture(); cpu.db = 0xB8; }

/* ---- the ground ------------------------------------------------------------------------------------------------------------------------- */

/* $B8D484: map_terrain.c counts heights upwards, $6300 - y */
static u16 y_of_height(u16 height) { return negative(height) ? NO_GROUND_Y : 0x6300 - height; }
u16 ground_y_at(u16 x, u16 y, u16 object) { return y_of_height(ground_below(x, y, object)); }
u16 ground_y(u16 object) { return ground_y_at(OBJ_X(object), OBJ_Y(object), object); }
/* The same for those who go on with the object that the original leaves in X. It is the one that asked, but for one case: while the floor of a level rises and CurObject is a Kong
 * that is not on the parrot, only the floor counts ($B5C2F3), and CurObject is left. That one asks the next time. */
enum { GROUND_WITH_FLOOR = 0xC2DB, TYPES_OF_KONGS_END = 0xE9 };
static u16 ground_height_at(u16 x, u16 y, u16 *asker)
{
    bool only_floor = W16(0x17B2) == GROUND_WITH_FLOOR && WaterSpeed != 0 && !negative(WaterSpeed) && OBJ_TYPE(this_object()) < TYPES_OF_KONGS_END && MountType != MOUNT_SQUAWKS;
    u16 height = ground_below(x, y, *asker);
    if (only_floor) *asker = CurObject;
    return height;
}
static void give_ground(u16 y) { cpu.a = y; cpu.c = y == NO_GROUND_Y; }
NATIVE(0xB8D484, y_of_height, RTS, A | X | C) { give_ground(y_of_height(cpu.a)); }
static void ground_y_and_asker(u16 x, u16 o) { ASSUME(is_object(o)); u16 h = ground_height_at(x, OBJ_Y(o), &o); give_ground(y_of_height(h)); cpu.x = o; }
NATIVE(0xB8D480, ground_y, RTS, A | X | C) { ground_y_and_asker(OBJ_X(cpu.x), cpu.x); }
NATIVE(0xB8D47C, ground_y_far, RTL, A | X | C) { ground_y_and_asker(OBJ_X(cpu.x), cpu.x); }
NATIVE(0xB8D497, ground_y_beside, RTS, A | X | C) { ground_y_and_asker(cpu.a, cpu.x); }

/* $B8D830: moves sideways. What stands on a platform is first put back to the height of the platform and moves along with it; a Kong cannot walk past the
 * ends of a platform in levels with flag $0100 */
static void move_x_with_platform(u16 o)
{
    if (!(OBJ_CONTACT(o) & TOUCH_OBJECT) || negative(OBJ_YSPEED(o))) { step_x(o); return; }
    OldY = OBJ_Y(o);
    OBJ_Y(o) = K_FLOOR_Y(o);
    OBJ_Y_FRACTION(o) = 0xFFFF;
    OBJ_X(o) += OBJ_CARRY_X(o);
    OBJ_CARRY_X(o) = 0;
    step_x(o);
    if ((o != OtherKong && o != ActiveKong) || !(LevelFeatures & 0x0100)) return;
    if (less(PlatformRight - 1, OBJ_X(o)))  { OBJ_X(o) = PlatformRight - 1; OBJ_X_FRACTION(o) = 0xFFFF; }
    else if (!less(PlatformLeft, OBJ_X(o))) { OBJ_X(o) = PlatformLeft + 1;  OBJ_X_FRACTION(o) = 0; }
    else return;
    OBJ_XTARGET(o) = OBJ_XSPEED(o) = 0;
}
NATIVE(0xB8D830, move_x_with_platform, RTS, X) { move_x_with_platform(this_object()); cpu.x = CurObject; }

/* $B8D5C2: a wall: back to where the move began. Bug: the old fraction is loaded, but `stz` clears it; so the place is up to one pixel further left.
 * On a platform the old height comes back, too, if that is higher than the ground here. */
static void step_back(u16 o)
{
    OBJ_X(o) = MoveFrom;
    OBJ_X_FRACTION(o) = 0;
    cpu.a = 0;
    if (!(OBJ_CONTACT(o) & TOUCH_OBJECT)) return;
    GroundHere = ground_y(o);
    cpu.a = GroundHere - OBJ_Y(o);
    if (negative(cpu.a)) cpu.a = OBJ_Y(o) = OldY;
}
NATIVE(0xB8D5C2, step_back, RTS, A | X) { ASSUME(is_object(cpu.x)); step_back(cpu.x); }

/* TileHere and TileBelow while a move is tested. TileBelow still has the shape's number in its low byte, TileHere the steepness */
enum { SHAPE_WHOLE = 0x3D, SHAPE_HALF = 0x3E };         /* solid blocks */
static u16 steepness(void) { return TileHere & TILE_SLOPE; }
static bool open_from_below(void) { return TileBelow & GROUND_OPEN_BELOW; }

/* Solid blocks have only one side: bit 15 says which. Who comes from the other goes through them. */
static bool behind_wall(u16 o)
{
    if ((OBJ_XSPEED(o) ^ TileBelow) & 0x8000) return false;
    u8 shape = TileBelow;
    return shape == SHAPE_WHOLE || shape == SHAPE_HALF;
}
static void stop_across(u16 o) { OBJ_XTARGET(o) = OBJ_XSPEED(o) = 0; }

/* The step sideways, on the ground or in the air. True: the object is inside something that it may pass: ground that is open from below, the back of a wall. */
static bool move_sideways(u16 o)
{
    move_x_with_platform(o);
    GroundHere = ground_y(o);
    u16 depth = GroundHere - OBJ_Y(o);                  /* negative: the feet are in the ground */
    if (!negative(depth)) return false;
    if (less(depth, StepUp)) {                          /* deeper than 4 pixels */
        if (!(TileBelow & GROUND_ROPE_END) && (TileHere & (GROUND_ROPE_ACROSS | GROUND_ROPE | GROUND_PLATFORM))) return true;
    } else if (less(steepness(), SteepestSlope)) {      /* a step or a slope: up onto it */
        if (!(TileBelow & (GROUND_ROPE_ACROSS | GROUND_ROPE))) OBJ_Y(o) = GroundHere;
        return false;
    }
    /* a wall, or too steep. Standing exactly on a block's edge counts for the block above it, so the test is made once more one pixel higher */
    if (behind_wall(o)) return true;
    ground_y_at(OBJ_X(o), OBJ_Y(o) - 1, o);
    if (behind_wall(o)) return true;
    stop_across(o);
    step_back(o);
    OBJ_CONTACT(o) |= !open_from_below() && (TileBelow & GROUND_DEEP) ? TOUCH_WALL | TOUCH_PIT : TOUCH_WALL;
    return false;
}

/* The same in the frame after the head has met something from below: whatever is not open from below stops it */
static bool move_sideways_inside(u16 o)
{
    move_x_with_platform(o);
    GroundHere = ground_y(o);
    u16 depth = GroundHere - OBJ_Y(o);
    if (!negative(depth)) return false;
    if (!less(depth, -3)) { OBJ_Y(o) = GroundHere; return false; }
    if (open_from_below()) return true;
    step_back(o);
    stop_across(o);
    OBJ_CONTACT(o) |= TOUCH_WALL;
    return true;
}

enum { FLOOR_FAR = 0x8050 };                            /* K_FLOOR_DIST when there is no ground */
#define SPEED_ON_SLOPE    0xB8D7EE                      /* 8 words, by steepness: K_VY on the ground, 3-8 pixels, so that one stays on it downhill */

/* Falls, or walks: lands when the ground is reached, or when it is less than 4 pixels away on a slope (1 on flat ground).
 * The three moves up and down return the carry that the original leaves and enemies' movement programs hand on (c/enemy_move.c): here 0 when it
 * has landed (a shift), else from `cmp #$0100` of the two bits "on the ground" */
static bool move_down(u16 o)
{
    step_y(o);
    u16 ground = ground_y(o), distance = ground - OBJ_Y(o);
    bool reached = false;
    if (ground == NO_GROUND_Y) K_FLOOR_DIST(o) = FLOOR_FAR;
    else {
        reached = negative(distance);
        if (!reached) {
            Scratch5E = distance;
            Scratch60 = steepness() ? 4 : 1;
            reached = less(distance, Scratch60);
            if (!reached) K_FLOOR_DIST(o) = distance;
        }
        if (reached && !(TileBelow & GROUND_ROPE_END) && (TileBelow & (GROUND_ROPE_ACROSS | GROUND_ROPE))) {
            K_FLOOR_DIST(o) = FLOOR_FAR;                /* ropes carry nobody, their ends do */
            reached = false;
        }
    }
    if (reached) {
        OBJ_Y(o) = ground;
        OBJ_YSPEED(o) = rom16(SPEED_ON_SLOPE + 2 * steepness());
        OBJ_Y_FRACTION(o) = 0;
        K_FLOOR_DIST(o) = 0;
        OBJ_CONTACT(o) |= TOUCH_GROUND;
    }
    K_FLOOR_Y(o) = ground;
    if (reached) return false;
    if ((OBJ_CONTACT(o) & (TOUCH_GROUND_BEFORE | TOUCH_GROUND)) == TOUCH_GROUND_BEFORE) OBJ_YSPEED(o) = 1;      /* over an edge: begins to fall */
    return (OBJ_CONTACT(o) & (TOUCH_GROUND_BEFORE | TOUCH_GROUND)) >= TOUCH_GROUND_BEFORE;
}

/* Rises. Carry: set when there is no ground, else "ground >= y" without sign, from the last subtraction of the two */
static bool move_up(u16 o)
{
    MoveFrom = OBJ_Y(o);
    MoveTest++;
    step_y(o);
    u16 ground = ground_y(o), distance = ground - OBJ_Y(o);
    if (ground != NO_GROUND_Y && negative(distance)) {
        if (TileHere & GROUND_OPEN_BELOW) OBJ_CONTACT(o) |= TOUCH_CEILING;
        else {                                          /* solid: stays where it was */
            OBJ_Y(o) = MoveFrom;
            OBJ_YSPEED(o) = OBJ_YTARGET(o) = 0;
            ground = ground_y(o);
            distance = ground - OBJ_Y(o);
        }
    }
    K_FLOOR_Y(o) = ground;
    K_FLOOR_DIST(o) = ground == NO_GROUND_Y ? FLOOR_FAR : distance;
    return ground == NO_GROUND_Y || ground >= OBJ_Y(o);
}

/* Up or down inside something that may be passed. Carry: "ground >= y" without sign; stopped from rising: set if y + $1F runs over */
static bool move_inside(u16 o)
{
    enum { BLOCK = 0x20 };
    MoveFrom = OBJ_Y(o);
    MoveTest++;
    step_y(o);
    K_FLOOR_Y(o) = ground_y(o);
    K_FLOOR_DIST(o) = K_FLOOR_Y(o) - OBJ_Y(o);
    bool carry = K_FLOOR_Y(o) >= OBJ_Y(o);
    if (!negative(K_FLOOR_DIST(o))) return carry;
    if (!open_from_below()) {
        K_FLOOR_DIST(o) = 0;
        if (negative(OBJ_YSPEED(o))) {                  /* meets something solid above: stays */
            carry = OBJ_Y(o) > 0xFFFF - (BLOCK - 1);
            K_FLOOR_Y(o) = (OBJ_Y(o) + BLOCK - 1) & -BLOCK;
            OBJ_Y(o) = MoveFrom;
            OBJ_YSPEED(o) = OBJ_YTARGET(o) = 0;
        } else {                                        /* onto the upper edge of the block it is in */
            OBJ_YSPEED(o) = 0x0200;
            OBJ_Y_FRACTION(o) = 0;
            K_FLOOR_Y(o) = OBJ_Y(o) = OBJ_Y(o) & -BLOCK;
            OBJ_CONTACT(o) |= TOUCH_GROUND;
        }
    }
    OBJ_CONTACT(o) |= TOUCH_CEILING;
    return carry;
}

/* $B8D5E6: first sideways, then up or down. K_TOUCH: the low byte moves to the high one (the frame before); bits 4-7, which objects have set in the meantime
 * (platforms: 10), come in as bits 0-3 */
bool move_and_collide(void)
{
    u16 o = this_object();
    u8 before = OBJ_CONTACT(o);
    Scratch5E = before << 8;
    OBJ_CONTACT(o) = before << 8 | before >> 4;
    MoveFrom = OBJ_X(o);
    OldXFraction = OBJ_X_FRACTION(o);          /* never put back: see step_back() */
    MoveTest = 0;
    bool inside = OBJ_CONTACT(o) & TOUCH_CEILING_BEFORE ? move_sideways_inside(o) : move_sideways(o);
    bool carry;
    if (inside) carry = move_inside(o);
    else {
        MoveTest++;
        carry = negative(OBJ_YSPEED(o)) ? move_up(o) : move_down(o);
    }
    enum { FROM_THE_PLACE = GROUND_STICKY | GROUND_ROPE_END | GROUND_ROPE_ACROSS | GROUND_ROPE };      /* these are taken from the block at the feet */
    OBJ_GROUND(o) = (TileHere & ~FROM_THE_PLACE) | (TileBelow & FROM_THE_PLACE);
    return carry;
}
NATIVE(0xB8D5E6, move_and_collide, RTS, X | C) { cpu.c = move_and_collide(); cpu.x = CurObject; }
NATIVE(0xB8D5E0, move_and_collide_far, RTL, X | C) { u8 db = cpu.db; cpu.c = move_and_collide(); cpu.x = CurObject; cpu.db = db; }

/* ---- slopes ------------------------------------------------------------------------------------------------------------------------------ */

/* Three tables of 8 records by steepness: push (added to the goal speed), slowest and fastest speed, all as for a slope that goes down to the right */
enum { SLOPES_STEEP = 0xB8D2D2 /* levels whose steepest slope is 6 */, SLOPES = 0xB8D302, SLOPES_ICE = 0xB8D332 };

/* $B8D2C1: Bug: "is there a slowest speed" is asked with `bit $32`, which looks at the bits that speed and limit have in common: a speed that shares none with
 * the slowest one is not limited at all */
static u16 speed_within(u16 v, u16 slowest, u16 fastest)
{
    if (!(v & slowest)) return v;
    if (less(v, slowest)) v = slowest;
    return less(v, fastest) ? v : fastest;
}
/* the carry it leaves: untouched without a slowest speed, otherwise that of the last comparison (`cmp $34`, without sign) */
static bool speed_within_carry(u16 v, u16 slowest, u16 fastest, bool carry)
{
    if (!(v & slowest)) return carry;
    if (less(v, slowest)) v = slowest;
    return v >= fastest;
}
NATIVE(0xB8D2C1, speed_within, RTS, A | X | C) { cpu.c = speed_within_carry(cpu.a, Tmp32, Tmp34, cpu.c); cpu.a = speed_within(cpu.a, Tmp32, Tmp34); }

static void slope_speed_from(u32 table)
{
    u16 o = this_object();
    Tmp34 = table;
    /* The carry is a result, although no flag was meant: a thrown beetle ($B3A9A6, through the movement program $22) subtracts with it.
     * Not on the ground: from `cmp #1`; down to the right: from speed_within, after an addition that cannot overflow; down to the left: `clc`. */
    if ((OBJ_CONTACT(o) & (TOUCH_GROUND | 0x10)) != TOUCH_GROUND) { OBJ_XPUSH(o) = 0; cpu.c = (OBJ_CONTACT(o) & (TOUCH_GROUND | 0x10)) != 0; return; }
    u32 slope = table + 6 * (OBJ_GROUND(o) & TILE_SLOPE);
    u16 push = rom16(slope), slowest = Tmp32 = rom16(slope + 2), fastest = Tmp34 = rom16(slope + 4);
    if (OBJ_GROUND(o) & 0x8000) {
        OBJ_XPUSH(o) = push;
        cpu.c = speed_within_carry(OBJ_XSPEED(o), slowest, fastest, false);
        OBJ_XSPEED(o) = speed_within(OBJ_XSPEED(o), slowest, fastest);
    } else {
        OBJ_XPUSH(o) = -push;
        OBJ_XSPEED(o) = -speed_within(-OBJ_XSPEED(o), slowest, fastest);
        cpu.c = 0;
    }
}

/* $B8D25A */
void slope_speed_no_ice(void) { slope_speed_from(SteepestSlope == 6 ? SLOPES_STEEP : SLOPES); }
NATIVE(0xB8D25A, slope_speed_no_ice, RTS, X | C) { slope_speed_no_ice(); cpu.x = CurObject; }
NATIVE(0xB8D246, slope_speed_no_ice_far, RTL, X | C) { slope_speed_no_ice(); cpu.x = CurObject; }

/* $B8D24A */
void slope_speed(void) { if ((LevelFeatures & 0x3000) == 0x3000) slope_speed_from(SLOPES_ICE); else slope_speed_no_ice(); }
NATIVE(0xB8D24A, slope_speed, RTS, C) { slope_speed(); }

/* ---- ropes ------------------------------------------------------------------------------------------------------------------------------- */
enum { HANDS = 0x28, FEET = 0x08, ROPE_TOP = 0x27 };                /* pixels above the Kong's place */

/* a part of an upright rope at the place asked last, and its end is above the Kong's place by more than the hands need */
static bool upright_rope_reaches(u16 k, u16 rope) { return less(rope + ROPE_TOP, K_Y(k)); }
static bool upright_rope_at_feet(u16 k)
{
    Scratch5E = ground_y_at(K_X(k), K_Y(k) - FEET, k);
    return (TileBelow & GROUND_ROPE) && upright_rope_reaches(k, Scratch5E);
}

/* $B8D3E2: Scratch5E = height of the rope's end. K_TILE becomes what is at the hands (the caller puts it back if it takes no rope) */
enum Rope find_rope(void)
{
    u16 k = this_kong();
    Scratch5E = ground_y_at(K_X(k), K_Y(k) - HANDS, k);
    K_TILE(k) = TileBelow;
    if (!(TileBelow & (GROUND_ROPE | GROUND_ROPE_ACROSS))) return upright_rope_at_feet(k) ? ROPE_UPRIGHT : ROPE_NONE;
    if (!(TileBelow & GROUND_ROPE)) return less(absolute(K_Y(k) - HANDS - Scratch5E), 5) ? ROPE_LEVEL : ROPE_NONE;
    if (!upright_rope_reaches(k, Scratch5E)) return ROPE_NONE;
    return upright_rope_at_feet(k) ? ROPE_UPRIGHT : ROPE_HANDS_OFF;
}
/* as the original gives it: carry = there is one; A = 0, Z = 1 for an upright one, and also for "none" */
NATIVE(0xB8D3E2, find_rope, RTS, A | X | C | Z)
{
    enum Rope rope = find_rope();
    cpu.c = rope == ROPE_UPRIGHT || rope == ROPE_LEVEL;
    cpu.a = rope == ROPE_LEVEL || rope == ROPE_HANDS_OFF;
    cpu.x = CurObject;
    set_nz(cpu.a);
}

/* $B8D362, $B8D36D */
bool on_upright_rope(void) { return find_rope() == ROPE_UPRIGHT; }
bool on_level_rope(void) { return find_rope() == ROPE_LEVEL; }
NATIVE(0xB8D362, on_upright_rope, RTS, X | C) { cpu.c = on_upright_rope(); cpu.x = CurObject; }
NATIVE(0xB8D36D, on_level_rope, RTS, X | C) { cpu.c = on_level_rope(); cpu.x = CurObject; }

/* $B8D378 */
u16 ropes_here_and_ahead(void)
{
    u16 k = this_kong(), rope;
    Scratch60 = 0;
    rope = ground_y_at(K_X(k), K_Y(k) - FEET, k);
    if (upright_rope_reaches(k, rope) && (TileBelow & GROUND_ROPE)) Scratch60 |= 1;
    rope = ground_y_at(K_X(k) + (faces_left(k) ? 0x20 : -0x20), K_Y(k) - FEET, k);
    if (upright_rope_reaches(k, rope) && (TileBelow & GROUND_ROPE)) Scratch60 |= 2;
    K_TILE(k) = (TileHere & ~0x1E00) | (TileBelow & 0x1E00);
    return Scratch60;
}
NATIVE(0xB8D378, ropes_here_and_ahead, RTS, A | X) { cpu.a = ropes_here_and_ahead(); cpu.x = CurObject; }

/* ---- hits, pause, requests ------------------------------------------------------------------------------------------------------------------ */
enum { HITTABLE = 0x1E, PROTECTED = 0x9E };

/* $B8D199 */
void count_down_protection(void)
{
    u16 k = this_kong(), s = this_state();
    if (S_PROTECTED(s) == 0) return;
    S_PROTECTED(s)--;
    K_HITTABLE(k) = S_PROTECTED(s) != 0 ? PROTECTED : HITTABLE;
}
NATIVE(0xB8D199, count_down_protection, RTS, A | X | Y) { bool counts = S_PROTECTED(this_state()); count_down_protection(); cpu.x = CurObject; cpu.y = CurState; cpu.a = counts ? K_HITTABLE(CurObject) : 0; }

/* $B8D1B5: two frames shown, two not */
void blink(void)
{
    count_down_protection();
    u16 k = this_kong(), s = this_state();
    if (S_BLINK(s) == 0) return;
    S_BLINK(s)--;
    if (S_BLINK(s) != 0 && !(FrameCounter & 2)) K_DRAW(k) |= DRAW_HIDDEN;
    else K_DRAW(k) &= ~DRAW_HIDDEN;
}
NATIVE(0xB8D1B5, blink, RTS, 0) { blink(); }

/* $B8D1E8 */
void pause_objects(u16 who, u16 time) { PauseObjects = who; PauseTime = time; }
NATIVE(0xB8D1E8, pause_objects, RTS, X | C) { pause_objects(cpu.a, cpu.y); }
NATIVE(0xB8D1E4, pause_objects_far, RTL, X | C) { pause_objects(cpu.a, cpu.y); }

/* $B8D1F4 */
void end_pause(void) { PauseObjects = 0; PauseTime = 0; }
NATIVE(0xB8D1F4, end_pause, RTS, A | X) { end_pause(); }
NATIVE(0xB8D1F0, end_pause_far, RTL, X) { end_pause(); }

/* $B8D1FF */
void protect(u16 object, u16 frames)
{
    u16 s = this_state();
    if (less(frames, S_PROTECTED(s))) return;
    S_PROTECTED(s) = frames;
    K_HITTABLE(object) = PROTECTED;
}
NATIVE(0xB8D1FF, protect, RTS, 0) { ASSUME(is_kong(cpu.x)); protect(cpu.x, cpu.a); }
NATIVE(0xB8D1FB, protect_far, RTL, 0) { ASSUME(is_kong(cpu.x)); protect(cpu.x, cpu.a); }

/* $B8D20F */
void protect_and_blink(void)
{
    K_HITTABLE(this_kong()) = PROTECTED;
    S_BLINK(this_state()) = 96;
    S_PROTECTED(this_state()) = 112;
}
NATIVE(0xB8D20F, protect_and_blink, RTS, 0) { protect_and_blink(); }

/* $B8D8BE */
bool request(u16 event)
{
    if (event == EventNumber || less(event, EventNumber)) return false;
    EventNumber = event;
    EventObject = CurObject;
    return true;
}
/* X and Y: left alone; callers go on with them ($B9EB4D) */
NATIVE(0xB8D8BA, request_far, RTL, A | X | Y | C | Z) { bool same = cpu.a == EventNumber; cpu.c = !request(cpu.a); cpu.z = same; if (!cpu.c) { cpu.a = CurObject; cpu.z = CurObject == 0; } }
NATIVE(0xB8D8BE, request, RTS, A | X | Y | C | Z) { native_request_far(); }

/* ---- a thing leaves the hands ---------------------------------------------------------------------------------------------------------------- */

#define ThrownThing  W16(0x00E9)
#define WalkX        W16(0x00D9)
#define WalkBlocked  W16(0x00DB)        /* places where the ground was higher than the thing */
#define WalkStep     W16(0x00DD)

/* $B8D5AF: ground at x, seen from y. False = none; then *ground is what the original has in A: the height with its bits turned round */
static bool throw_ground(u16 *asker, u16 x, u16 y, u16 *ground)
{
    u16 height = ground_height_at(x, y, asker);
    *ground = negative(height) ? ~height : 0x6300 - height;
    return !negative(height);
}
NATIVE(0xB8D5AF, throw_ground, RTS, A | X | C) { u16 g, asker = cpu.x; ASSUME(is_object(asker)); cpu.c = throw_ground(&asker, cpu.a, cpu.y, &g); cpu.a = g; cpu.x = asker; }

/* one step from WalkX to `end`; the last one ends there */
static void walk_step(u16 end)
{
    WalkX += WalkStep;
    if ((WalkX >= end) == !negative(WalkStep)) { WalkX = end; WalkStep = 0; }
}

/* $B8D4AE: The thing is where the hands were, which may be inside a wall. From the Kong the way to the thing is looked at every 8 pixels: if the ground was nowhere
 * higher than the thing (or the Kong's feet), it stays where it is. Else the way goes back from there in steps of 2 until the ground is only a little (up to 8
 * pixels) higher, and there it is put. If the ground at the thing is more than 24 pixels above the Kong's feet, it is put to the Kong's feet. */
u16 throw_carried(u16 thing)
{
    ASSUME(is_object(thing));
    u16 k = active_kong(), asker = thing, ground;
    ThrownThing = thing;
    ThrowX = 0x0100 >= OBJ_X(thing) ? 0x0100 : (u16)(0x0100 + LevelRight) < OBJ_X(thing) ? 0x0100 + LevelRight : OBJ_X(thing);
    ThrowY = !negative(FloorY) && (u16)(FloorY + 0xC0) < OBJ_Y(thing) ? FloorY + 0xC0 : OBJ_Y(thing);     /* not below the floor that rises */
    if (ThrowY >= K_Y(k)) ThrowY = K_Y(k);

    if (throw_ground(&asker, ThrowX, ThrowY, &ground) && negative(ground - K_Y(k)) && (u16)(ground - K_Y(k)) < 0xFFE8) {
        OBJ_Y(thing) = K_Y(k);
        OBJ_X(thing) = K_X(k);
        return thing;
    }
    WalkX = K_X(k);
    WalkStep = WalkX >= ThrowX ? -8 : 8;
    WalkBlocked = 0;
    for (;;) {
        if (WalkStep == 0) { if (WalkBlocked == 0) return asker; break; }
        walk_step(ThrowX);
        if (!throw_ground(&asker, WalkX, ThrowY, &ground) || !negative(ground - ThrowY)) continue;
        WalkBlocked++;
        if ((u16)(ground - ThrowY) < 0xFFF8) break;
    }

    u16 y = ThrowY;
    ThrowX = K_X(k);
    WalkStep = ThrowX >= WalkX ? 2 : -2;
    while (WalkStep != 0) {
        walk_step(ThrowX);
        if (!throw_ground(&asker, WalkX, ThrowY, &ground)) { y = ThrowY + ground; break; }      /* Bug: no ground at all: what is left in A counts, 63 pixels */
        if ((u16)(ground - ThrowY) >= 0xFFF8) { y = ground + 1; break; }
    }
    OBJ_Y(thing) = y;
    OBJ_X(thing) = WalkX;
    return thing;
}
NATIVE(0xB8D4AE, throw_carried, RTL, X) { cpu.x = throw_carried(cpu.x); }

/* ---- the way beside ---------------------------------------------------------------------------------------------------------------------------- */

/* $B8CD97: walks along the ground from $72/$74, $7C pixels to the right (negative: left). True (carry): no ground, or a step of 8 pixels or more.
 * $74 ends as the height of the last good place. */
#define BesideX     W16(0x0072)
#define BesideY     W16(0x0074)
#define BesideCount W16(0x007C)
#define BesideStep  W16(0x007E)
bool no_room_beside(u16 object)
{
    BesideStep = negative(BesideCount) ? -1 : 1;
    BesideCount = absolute(BesideCount);
    for (;;) {
        u16 height = ground_height_at(BesideX, BesideY, &object);
        if (negative(height)) return true;
        Tmp34 = 0x6300 - height;
        if (!less(absolute(Tmp34 - BesideY), 8)) return true;
        BesideY = Tmp34;
        if (--BesideCount == 0) return false;
        BesideX += BesideStep;
    }
}
NATIVE(0xB8CD97, no_room_beside, RTS, C) { ASSUME(is_object(cpu.x)); cpu.c = no_room_beside(cpu.x); }
