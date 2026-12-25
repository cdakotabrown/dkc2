/* The second Kong walks where the first one was: a trail of 32 places with animation and direction. $B8D8D1-$B8DE74. docs/pmove.md
 * TrailWrite is the next place to be written (by the first Kong, area player), TrailRead where the second one is; both are offsets, 0-3E. */
#include "pmove.h"

static u16 next_place(u16 place) { return (place + 2) & 0x3F; }

/* ---- a straight trail ------------------------------------------------------------------------------------------------------------------ */
/* scratch, 16.16 bits each: where, and the step from place to place */
enum { TRAIL_AT_X = 0x32, TRAIL_AT_Y = 0x36, TRAIL_STEP_X = 0x40, TRAIL_STEP_Y = 0x44 };
#define TrailPlaces  W16(0x003A)
#define TrailAnim    W16(0x003C)
#define TrailFlips   W16(0x003E)
#define TrailEndDY   W16(0x004A)
static u32  long_at(u16 a)          { return W16(a) | (u32)W16(a + 2) << 16; }
static void set_long(u16 a, u32 v)  { W16(a) = v; W16(a + 2) = v >> 16; }

/* $B8D96B, $B8D979: distance / places, 1/256 pixel. A distance of more than 255 pixels counts as 255: the trail then ends too early. */
static u16 trail_step(u16 distance)
{
    u16 n = absolute(distance);
    if (!less(n, 0x0100)) n = 0xFF;
    reg16(0x4204, n << 8);
    reg8(0x4206, TrailPlaces);
    u16 step = 0;
    for (int wait = 0; wait < 4; wait++) step = regr8(0x4214) | regr8(0x4215) << 8;       /* the first three only wait for the division */
    return negative(distance) ? -step : step;
}
NATIVE(0xB8D96B, trail_step, RTS, A | X | N) { ASSUME(cpu.n == cpu.a >> 15); set_nz(cpu.a = trail_step(cpu.a)); }

/* $B8D8D7: `places` places (at least 1) from the second Kong to dy below the first, all with this animation and these attributes. The second one starts at the first of them. */
void new_trail_to(u16 places, u16 animation, u16 attr, u16 dy)
{
    ASSUME(places != 0);                                /* constants of the callers */
    u16 from = other_kong(), to = active_kong();
    TrailEndDY = dy;
    TrailPlaces = places;
    TrailAnim = animation;
    TrailFlips = attr;
    set_long(TRAIL_AT_X, (u32)K_X(from) << 16);
    set_long(TRAIL_AT_Y, (u32)K_Y(from) << 16);
    set_long(TRAIL_STEP_X, (s32)(s16)trail_step(K_X(to) - K_X(from)) << 8);
    set_long(TRAIL_STEP_Y, (s32)(s16)trail_step(K_Y(to) + dy - K_Y(from)) << 8);
    u16 place = 0;
    do {
        TRAIL_X(place) = long_at(TRAIL_AT_X) >> 16;
        TRAIL_Y(place) = long_at(TRAIL_AT_Y) >> 16;
        TRAIL_ANIM(place) = TrailAnim;
        TRAIL_ATTR(place) = TrailFlips;
        set_long(TRAIL_AT_X, long_at(TRAIL_AT_X) + long_at(TRAIL_STEP_X));
        set_long(TRAIL_AT_Y, long_at(TRAIL_AT_Y) + long_at(TRAIL_STEP_Y));
        place = next_place(place);
    } while (--TrailPlaces != 0);
    TrailWrite = place;
    TrailRead = 0;
}
NATIVE(0xB8D8D7, new_trail_to, RTS, A) { new_trail_to(cpu.a, cpu.x, cpu.y, TrailEndDY); cpu.a = TrailWrite; }

/* $B8D8D5 */
void new_trail(u16 places, u16 animation, u16 attr) { new_trail_to(places, animation, attr, 0); }
NATIVE(0xB8D8D5, new_trail, RTS, A) { new_trail(cpu.a, cpu.x, cpu.y); cpu.a = TrailWrite; }
NATIVE(0xB8D8D1, new_trail_far, RTL, A) { new_trail(cpu.a, cpu.x, cpu.y); cpu.a = TrailWrite; }

/* ---- walking on it --------------------------------------------------------------------------------------------------------------------- */
/* FollowFlags: 1 = go on in any case, 2 = the same and two places (both from outside, for one frame), 4 = turn round, 8 = has caught up and stops */
enum { FOLLOW_ON = 1, FOLLOW_TWICE = 2, FOLLOW_TURN = 4, FOLLOW_STOP = 8 };

/* true: there is a next place */
static bool go_on(void)
{
    u16 next = next_place(TrailRead);
    if (next == TrailWrite) return false;
    TrailRead = next;
    return true;
}

/* $B8DA65: the first Kong is behind the second one's back */
void trail_look_back(void)
{
    u16 second = other_kong(), way = K_X(active_kong()) - K_X(second);
    if ((way >> 1 ^ K_ATTR(second)) & FACES_LEFT) FollowFlags |= FOLLOW_TURN;
}
NATIVE(0xB8DA65, trail_look_back, RTS, 0) { trail_look_back(); }

/* $B8D99E: takes the place, then goes on to the next one: always in the air and on the steepest slope; on the ground only while the trail's end is 28 pixels or
 * more away. When it is nearer and the first Kong stands, the second one stops, too. */
void step_on_trail(void)
{
    ASSUME(!(TrailRead & 1) && !(TrailWrite & 1));      /* offsets of words */
    u16 k = this_kong(), place = TrailRead & 0x3F;
    K_X(k) = TRAIL_X(place);
    K_Y(k) = TRAIL_Y(place);
    TrailAnimation = TRAIL_ANIM(place);
    TrailAttr = TRAIL_ATTR(place);
    u16 rest = Scratch5E = TRAIL_X((TrailWrite - 2) & 0x3F) - K_X(k);
    if (rest != 0) trail_look_back();

    u16 asked = FollowFlags & (FOLLOW_TWICE | FOLLOW_ON);
    if (asked) {
        FollowFlags &= ~asked;
        if (!(asked & FOLLOW_TWICE) || go_on()) go_on();
        return;
    }
    u16 ground = ground_y(k);
    if (ground == NO_GROUND_Y) { go_on(); return; }
    K_FLOOR_DIST(k) = ground - K_Y(k);
    if (K_FLOOR_DIST(k) != 0 || (TileHere & TILE_SLOPE) == 6 || !less(absolute(rest), 0x1C)) { go_on(); return; }
    if (K_VX_GOAL(active_kong()) == 0 && K_VX(active_kong()) == 0) FollowFlags |= FOLLOW_STOP;
}
NATIVE(0xB8D99E, step_on_trail, RTS, 0) { step_on_trail(); }

/* ---- what it looks like ------------------------------------------------------------------------------------------------------------------ */

/* $B8DA94: turning round and stopping have animations of their own */
bool trail_turn(void)
{
    if (FollowFlags & FOLLOW_TURN) { FollowFlags &= ~FOLLOW_TURN; change_animation(0x41); return true; }
    if (FollowFlags & FOLLOW_STOP) { FollowFlags &= ~FOLLOW_STOP; change_animation(0x01); return true; }
    return false;
}
NATIVE(0xB8DA94, trail_turn, RTS, C) { cpu.c = trail_turn(); }

/* $B8DB27 */
static void look_as_on_trail(u16 k) { K_ATTR(k) = (K_ATTR(k) & ~FACES_LEFT) | (TrailAttr & FACES_LEFT); }

enum FollowKind { F_WALK, F_RUN, F_JUMP, F_FALL, F_LAND, F_ROPE, F_SWIM, F_7, F_8, F_9, F_10, F_11 };

/* $B8DB58: 80 comparisons in a row in the original; $83 is asked for twice */
static enum FollowKind follow_kind(u16 animation)
{
    switch (animation) {
    case 0x04: case 0xA1:                                                       return F_RUN;
    case 0x05: case 0x06: case 0x15: case 0x16: case 0x21: case 0x22:           return F_JUMP;
    case 0x07: case 0x0B: case 0x17: case 0x1A: case 0x1B: case 0x23:           return F_FALL;
    case 0x19: case 0x1C: case 0x25: case 0x27:                                 return F_LAND;
    case 0x2F: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
    case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: case 0x3A:           return F_ROPE;
    case 0x43: case 0x62: case 0x6C: case 0x85: case 0x8F: case 0x128:          return F_SWIM;
    case 0x60: case 0x65: case 0x83: case 0x88: case 0x8D:                      return F_7;
    case 0x42:                                                                  return F_8;
    case 0xA2:                                                                  return F_9;
    case 0x2B:                                                                  return F_10;
    case 0x45:                                                                  return F_11;
    }
    return F_WALK;
}
NATIVE(0xB8DB58, follow_kind, RTS, A) { cpu.a = follow_kind(cpu.a); }

static void follow_walking(u16 animation) { if (!trail_turn()) change_animation(animation); }
static void follow_facing(u16 k, u16 animation) { look_as_on_trail(k); change_animation(animation); }

/* $B8DA84 */
void trail_animation(void)
{
    u16 k = this_kong();
    switch (follow_kind(TrailAnimation)) {
    case F_WALK: follow_walking(0x3B); break;
    case F_RUN:  follow_walking(0x3D); break;
    case F_JUMP: if (K_FLOOR_DIST(k) == 0) follow_walking(0x3B); else follow_facing(k, 0x3E); break;
    case F_FALL: change_animation(0x3F); break;
    case F_LAND: change_animation(0x40); break;
    case F_SWIM: follow_facing(k, 0x43); break;
    case F_7:    follow_facing(k, 0x51); break;
    case F_11:   change_animation(0x01); break;
    case F_ROPE: case F_8: case F_9: case F_10: follow_facing(k, TrailAnimation); break;      /* the same as the first Kong */
    }
}
NATIVE(0xB8DA84, trail_animation, RTS, 0) { trail_animation(); }

/* ---- stepping aside ---------------------------------------------------------------------------------------------------------------------- */

/* the ground at x is less than 28 pixels higher or lower than the Kong: it could stand there. SavedXFrac's candidate is left in $60 */
static bool can_stand_at(u16 k, u16 x)
{
    Scratch60 = x;
    u16 ground = ground_y_at(x, K_Y(k), k);
    return ground != NO_GROUND_Y && less(absolute(ground - K_Y(k)), 0x1C);
}

/* $B8DDB1: both stand at the same height, but the second one is not 28 pixels (+- 1) beside the first: it walks there (STATE_FOLLOW_SIDESTEP), behind the first
 * one's back, or before it if the ground is not good there */
void trail_sidestep(void)
{
    u16 k = this_kong();
    if (!negative(K_FLOOR_DIST(k) - 1)) return;
    u16 first = active_kong();
    if (!less(absolute(K_Y(first) - K_Y(k)), 8)) return;
    Scratch5E = K_X(first) - K_X(k);
    Scratch60 = absolute(Scratch5E);
    if (less(absolute(Scratch60 - 0x1C), 2)) return;
    if (K_VX_GOAL(first) != 0 || K_VX(first) != 0 || K_FLOOR_DIST(first) != 0) return;
    Scratch5E = faces_left(first) ? 0x1C : -0x1C;
    if (!can_stand_at(k, K_X(first) + Scratch5E) && !can_stand_at(k, K_X(first) - Scratch5E)) return;
    SavedXFrac = Scratch60;
    K_VX_GOAL(k) = K_VX(k) = K_VY(k) = 0;
    K_STATE(k) = STATE_FOLLOW_SIDESTEP;
    SidestepTrail = TrailWrite;
    change_animation(0x3B);
}
NATIVE(0xB8DDB1, trail_sidestep, RTS, 0) { trail_sidestep(); }
