/* The Kongs: $B88000-$B8BFFF (the movement they are made of is in $B8C000-$B8FFFF, area player2). docs/player.md
 *
 * Each Kong is an object of $5E bytes (Kong 1 = $0DE2, type $E4; Kong 2 = $0E40, type $E8) and a block of $26 bytes more ($16B2, $16D8).
 * Units: positions in pixels with a 16-bit fraction, speeds in 1/256 pixel per frame, y grows downwards, times in frames. */
#ifndef PLAYER_H
#define PLAYER_H
#include "game.h"
#include "kernel.h"
#include "object.h"

/* ---- fields of the object: K_...(address of the Kong) ---- */
#define K_TYPE(k)       W16((k) + 0x00)
#define K_LAYER(k)      W16((k) + 0x02)    /* drawing order: LAYER_... */
#define K_X_FRAC(k)     W16((k) + 0x04)
#define K_X(k)          W16((k) + 0x06)
#define K_Y_FRAC(k)     W16((k) + 0x08)
#define K_Y(k)          W16((k) + 0x0A)
#define K_FLOOR_Y(k)    W16((k) + 0x0C)    /* height of the ground below */
#define K_FLOOR_DIST(k) W16((k) + 0x0E)    /* ... how far it is; $80xx = there is none */
#define K_TILE(k)       W16((k) + 0x10)    /* what the ground is made of: TILE_... */
#define K_ATTR(k)       W16((k) + 0x12)    /* as in OAM: 4000 = looks to the left, 3000 priority, 0E00 palette */
#define K_ANIM_STEP(k)  W16((k) + 0x16)
#define K_PICTURE(k)    W16((k) + 0x1A)    /* 0 = nothing is drawn */
#define K_DRAW(k)       W16((k) + 0x1C)    /* C000 = hidden, 8001 = drawn with an offset (K_SHAKE) */
#define K_TOUCH(k)      W16((k) + 0x1E)    /* what the last move ran into: TOUCH_... ; the high byte is the same of the move before */
#define K_VX(k)         W16((k) + 0x20)
#define K_VY(k)         W16((k) + 0x24)
#define K_VX_GOAL(k)    W16((k) + 0x26)    /* K_VX comes nearer to this one frame after the other */
#define K_VY_GOAL(k)    W16((k) + 0x2A)
#define K_VX_SLOPE(k)   W16((k) + 0x2C)    /* added to the goal on a slope */
#define K_STATE(k)      W16((k) + 0x2E)    /* STATE_... */
#define K_HITTABLE(k)   W16((k) + 0x30)    /* kinds of collision it takes part in: 1E normal, 9E or 80 = cannot be hurt, 0 none */
#define K_HIT(k)        W16((k) + 0x32)    /* set by others in this frame: 2 = hit something */
#define K_HIT_SIDE(k)   W16((k) + 0x34)    /* attributes of what hit it (its side is bit 4000), probably */
#define K_ANIM(k)       W16((k) + 0x36)    /* number of the animation */
#define K_ANIM_SPEED(k) W16((k) + 0x3A)    /* 0100 = normal */
#define K_ANIM_CODE(k)  W16((k) + 0x3E)    /* routine the animation runs each frame */
#define K_ANIM_FLAGS(k) W16((k) + 0x40)
#define K_VAR42(k)      W16((k) + 0x42)    /* $42-$50: what the state wants */
#define K_VAR44(k)      W16((k) + 0x44)
#define K_VAR46(k)      W16((k) + 0x46)
#define K_VAR48(k)      W16((k) + 0x48)
#define K_VAR4A(k)      W16((k) + 0x4A)
#define K_VAR4C(k)      W16((k) + 0x4C)
#define K_VAR4E(k)      W16((k) + 0x4E)
#define K_SHAKE(k)      W16((k) + 0x50)    /* drawing offset */
#define K_CONSTANTS(k)  W16((k) + 0x54)    /* its table of speeds, bank $FF: KC_... */
enum { LAYER_ACTIVE = 0xE4, LAYER_FOLLOWER = 0xD8, LAYER_MOUNT = 0xD0, LAYER_RIDER = 0xE6, FACES_LEFT = 0x4000,
       TOUCH_GROUND = 0x0001, TOUCH_WALL = 0x0002, TOUCH_CEILING = 0x0004, TOUCH_PIT = 0x0080, TOUCH_OBJECT = 0x1000 /* stands on one */,
       TOUCH_GROUND_BEFORE = 0x0100,
       TILE_SLOPE = 0x0007 /* 0 flat ... 6 steepest */, TILE_PIT = 0x0100, TILE_HONEY = 0x0200, TILE_ROPE = 0x1800,
       DRAW_HIDDEN = 0xC000, DRAW_SHAKING = 0x8001 };

/* ---- the block of state beside the object: S_...(address) ---- */
#define S_ANIM(s)        W16((s) + 0x00)   /* animation as asked for, the same number for both Kongs */
#define S_PRESSED(s)     W16((s) + 0x02)   /* pad: new in this frame */
#define S_HELD(s)        W16((s) + 0x04)
#define S_FLAGS(s)       W16((s) + 0x06)   /* 4 = runs (Y held) */
#define S_GRAVITY(s)     W16((s) + 0x08)   /* added to K_VY each frame */
#define S_FALL_MAX(s)    W16((s) + 0x0A)
#define S_ROLL_VX(s)     W16((s) + 0x0E)   /* speed of the roll; STATE_RELEASED: distance to the object K_VAR42 */
#define S_ROLL_START(s)  W16((s) + 0x10)   /* FrameCount when Y was pressed for the roll */
#define S_BLINK(s)       W16((s) + 0x14)   /* frames it still blinks */
#define S_PROTECTED(s)   W16((s) + 0x16)   /* frames it still cannot be hurt */
#define S_Y_BEFORE(s)    W16((s) + 0x18)   /* Y button as it was at the last change */
#define S_Y_PRESSED(s)   W16((s) + 0x1A)   /* FrameCount of the last press of Y, */
#define S_Y_PRESSED2(s)  W16((s) + 0x1C)   /* ... and of the one before */
#define S_Y_RELEASED(s)  W16((s) + 0x1E)
#define S_Y_RELEASED2(s) W16((s) + 0x20)
#define S_B_PRESSED(s)   W16((s) + 0x22)
#define S_ROLL_TIME(s)   W16((s) + 0x24)   /* so many frames after S_ROLL_START a roll goes level, also over an edge */

enum { CONSTANTS_KONG1 = 0x0040, CONSTANTS_KONG2 = 0x012A };          /* bank $FF */

/* ---- the table of constants of a Kong: kong_constant(KC_...) reads the one of the Kong selected last ---- */
enum KongConstant {
    KC_GRAVITY = 0x00, KC_FALL_MAX = 0x02, KC_GRAVITY_RISING = 0x04 /* while B is held in a jump */, KC_JUMP = 0x08, KC_CURVE_NORMAL = 0x10,
    KC_CURVE_ICE = 0x12, KC_CURVE_CURRENT = 0x16, KC_CURVE_WATERLINE = 0x1A, KC_HURT_GRAVITY = 0x24, KC_HURT_VY = 0x26, KC_WAKE_VY = 0x2A,
    KC_FLEE_VX = 0x2C, KC_ROLL_HIT_TIME = 0x32, KC_THROWN_GRAVITY = 0x44, KC_THROWN_VX = 0x46, KC_THROWN_CURVE = 0x48, KC_BARREL_GRAVITY = 0x4A,
    KC_BARREL_CURVE = 0x4C, KC_LIFT_CURVE = 0x50, KC_FLOAT_CURVE = 0x6E, KC_SWIM_GRAVITY = 0x76, KC_SWIM_FALL_MAX = 0x78, KC_CURVE_SQUAWKS = 0x86,
};
u16 kong_constant(u16 offset);

/* What a Kong does. A name with ? in the comment has not been seen in play. */
enum KongState {
    STATE_WALK            = 0x00,   /* on the ground, also standing */
    STATE_FALL            = 0x01,
    STATE_ROLL            = 0x02,
    STATE_ROLL_AGAIN      = 0x03,   /* Y pressed twice: faster */
    STATE_04              = 0x04,
    STATE_DYING           = 0x05,
    STATE_JUMP            = 0x06,
    STATE_DUCK            = 0x07,
    STATE_FLY_FREE        = 0x08,   /* left over from development: moves anywhere with the pad, Start ends it */
    STATE_RIDE_WALK       = 0x09,   /* on an animal */
    STATE_RIDE_FALL       = 0x0A,
    STATE_RIDE_JUMP       = 0x0B,
    STATE_CARRY           = 0x0C,   /* holds a barrel or the like */
    STATE_CARRY_FALL      = 0x0D,
    STATE_CARRY_JUMP      = 0x0E,
    STATE_0F              = 0x0F,
    STATE_SQUAWKS         = 0x10,   /* flies with the parrot */
    STATE_BALLOON_LIFT    = 0x11,   /* carried upwards out of the picture (probably the end of a bonus or level) */
    STATE_BARREL_SHOT     = 0x12,   /* flies out of a barrel */
    STATE_ABSENT          = 0x13,   /* not in the game: no second Kong */
    STATE_SLOPE_FALL      = 0x14,   /* slides off the steepest slope */
    STATE_STOMP_BOUNCE    = 0x15,
    STATE_BOUNCE          = 0x16,
    STATE_TEAM_WALK       = 0x17,   /* with the other Kong on the shoulders */
    STATE_ON_SHOULDERS    = 0x18,   /* the other one */
    STATE_ROLL_HIT        = 0x19,   /* rolls on after hitting an enemy */
    STATE_TEAM_FALL       = 0x1A,
    STATE_TEAM_JUMP       = 0x1B,
    STATE_TEAM_BOUNCE     = 0x1C,
    STATE_WALK_IN         = 0x1D,   /* walks to a place and jumps by itself, six steps in K_VAR42 */
    STATE_WALK_IN_2       = 0x1E,
    STATE_THROWN          = 0x1F,   /* the other Kong flies after a team throw */
    STATE_20              = 0x20,
    STATE_THROWN_LANDED   = 0x21,   /* waits where it landed until the active one comes */
    STATE_FOLLOW          = 0x22,   /* the second Kong walks where the first one was */
    STATE_TEAM_THROW      = 0x23,
    STATE_HURT            = 0x24,   /* the active one falls after a hit, the other takes over */
    STATE_HURT_RUN        = 0x25,   /* ... and runs out of the picture */
    STATE_TAKEOVER_WAIT   = 0x26,   /* the other one waits $24 frames, */
    STATE_TAKEOVER        = 0x27,   /* ... then flies to where the hurt one was */
    STATE_RUN_AWAY        = 0x28,   /* leaves the picture; then ABSENT */
    STATE_CATCH_UP        = 0x29,   /* second Kong: runs through its trail at double speed, then FOLLOW */
    STATE_FOLLOW_SIDESTEP = 0x2A,   /* second Kong: steps beside the standing first one */
    STATE_THROWN_STEER    = 0x2B,   /* the thrown Kong is steered by the pad */
    STATE_THROWER_WAITS   = 0x2C,
    STATE_2D = 0x2D, STATE_2E = 0x2E,
    STATE_HELD_BY         = 0x2F,   /* sits where the object K_VAR42 is */
    STATE_FLY_TO_OTHER    = 0x30,
    STATE_STICK_TO_ACTIVE = 0x31, STATE_32 = 0x32,
    STATE_WALK_OUT        = 0x33,   /* end of the level: walks by itself to $05A1, then the picture goes dark */
    STATE_LEAVING         = 0x34,
    STATE_ROPE_UP         = 0x35,   /* holds an upright rope */
    STATE_ROPE_TURN       = 0x36,
    STATE_ROPE_2          = 0x37,
    STATE_ROPE_ACROSS     = 0x38,   /* hangs on a level rope */
    STATE_ROPE_DROP       = 0x39,
    STATE_GOT_OFF         = 0x3A,
    STATE_SHAKE_AND_LEAVE = 0x3B,
    STATE_3C              = 0x3C,
    STATE_SWIM            = 0x3D,
    STATE_TAG_ARC         = 0x3E,   /* second Kong jumps out of a barrel to the first */
    STATE_3F              = 0x3F,
    STATE_CLIMB_SHOULDERS = 0x40,
    STATE_HONEY_WALL      = 0x41,   /* sticks to a wall of honey */
    STATE_HONEY_JUMP      = 0x42,
    STATE_HONEY_FLOOR     = 0x43,
    STATE_SQUAWKS_LAND    = 0x44,
    STATE_HOOK            = 0x45,
    STATE_TO_TARGET       = 0x46,   /* goal: flies to the middle of the target */
    STATE_CHEER           = 0x47,
    STATE_48              = 0x48,
    STATE_SWAP_LAND_1     = 0x49, STATE_SWAP_LAND_2 = 0x4A,     /* the two change places */
    STATE_SWAP_JUMP_1     = 0x4B, STATE_SWAP_DONE_1 = 0x4C, STATE_SWAP_JUMP_2 = 0x4D, STATE_SWAP_DONE_2 = 0x4E,
    STATE_RIDE_THROWN     = 0x4F,
    STATE_ENGUARDE        = 0x50,   /* under water on the swordfish */
    STATE_ENGUARDE_2      = 0x51, STATE_ENGUARDE_DASH = 0x52, STATE_RIDE_ACT = 0x53, STATE_ENGUARDE_ACT = 0x54,
    STATE_STOPPED         = 0x55, STATE_PUSHED_UP = 0x56, STATE_RIDE_ACT_AIR = 0x57, STATE_SHOT_FALL = 0x58,
    STATE_HIT_FALL        = 0x59,   /* thrown off, dying or dismounting */
    STATE_STUNNED         = 0x5A, STATE_CAUGHT = 0x5B, STATE_CAUGHT_2 = 0x5C,
    STATE_FROZEN_AIR      = 0x5D, STATE_CHEER_COME = 0x5E, STATE_CHEER_RUN = 0x5F, STATE_RIDE_JUMP_60 = 0x60,
    STATE_RATTLY_CHARGE   = 0x61, STATE_LAUNCH_62 = 0x62, STATE_FROZEN = 0x63,
    STATE_WON_FALL        = 0x64, STATE_WON_WALK = 0x65, STATE_WON_DONE = 0x66,
    STATE_RELEASED        = 0x67, STATE_RELEASED_BOUNCE = 0x68, STATE_UPDRAFT = 0x69,
    STATE_LOSE_6A = 0x6A, STATE_LOSE_6B = 0x6B, STATE_ENGUARDE_BEACHED = 0x6C, STATE_ROPE_DROP_WAIT = 0x6D, STATE_ROPE_JUMP = 0x6E,
    STATE_WAIT_START      = 0x6F,   /* two players as a team: blinks until the new one presses Start */
    STATE_70 = 0x70, STATE_71 = 0x71, STATE_THROWN_OFF = 0x72, STATE_73 = 0x73, STATE_74 = 0x74, STATE_75 = 0x75,
    STATE_PUT_DOWN        = 0x76,   /* second Kong jumps off the shoulders */
    STATE_SWAP_WATER_1    = 0x77, STATE_SWAP_WATER_2 = 0x78, STATE_79 = 0x79, STATE_HONEY_FLOOR_CARRY = 0x7A, STATE_FINALE_FALL = 0x7B,
    STATE_7C = 0x7C, STATE_CAUGHT_WAIT_START = 0x7D, STATE_PUT_DOWN_WAIT = 0x7E, STATE_WAIT_START_CAUGHT = 0x7F,
    STATE_COUNT           = 0x80
};
/* second word of the table at $B896B5 (address, flags) */
enum { SF_HURT = 0x0001 /* cannot be hurt or tagged now */, SF_WON = 0x0002, SF_BUSY = 0x0004, SF_FOLLOWS = 0x0010 /* second Kong is ready to change places */,
       SF_NO_TEAM = 0x0020, SF_IGNORES_HIT = 0x0100 };
u16 state_flags(u16 kong);

/* Which of the 16 tables of button actions entry a state uses (39 of them) is a plain number: read_pad(set). */
bool read_pad(u16 set);                 /* true: a button action has changed the state, leave it alone for this frame */

/* ---- requests ("events"): one per frame, the highest number wins; request() of area player2 files them, $B8805E carries them out ---- */
enum KongEvent {
    EVENT_SWAP_WATER = 0x01, EVENT_SWAP_LAND, EVENT_CATCH_THROWN, EVENT_TEAM_UP, EVENT_ON_SHOULDERS, EVENT_PUT_DOWN, EVENT_HONEY_FLOOR, EVENT_HONEY_WALL,
    EVENT_STOP, EVENT_HOOK, EVENT_FREEZE, EVENT_UPDRAFT, EVENT_CALL_0D, EVENT_PUSHED_UP, EVENT_CALL_0F, EVENT_CALL_10, EVENT_ROPE_ACROSS, EVENT_ROPE_UP,
    EVENT_ENTER_BARREL, EVENT_BARREL_FIRES, EVENT_CAUGHT, EVENT_RELEASED, EVENT_MOUNT, EVENT_DISMOUNT, EVENT_NO_ANIMALS, EVENT_NOTHING, EVENT_BOUNCE,
    EVENT_ROLL_HIT, EVENT_TAKE_THROWN, EVENT_STOMP, EVENT_STUN, EVENT_THROWN_LOST, EVENT_LOSE_21, EVENT_DIE, EVENT_HIT, EVENT_FREEZE_AIR,
    EVENT_STUN_THROWN, EVENT_HIT_BY_BOSS, EVENT_WON, EVENT_BONUS_WON, EVENT_BONUS_LOST, EVENT_GOAL, EVENT_CALL_2B, EVENT_LEAVE, EVENT_LEAVE_2, EVENT_COUNT
};

/* ---- memory of this area (names: cfg/ram.d/player.txt) ---- */
#define CurState          W16(0x0066)      /* block of state of the Kong selected last */
#define NewObject         W16(0x0068)      /* result of create_object() */
#define OtherObject       W16(0x006A)
#define Mount             W16(0x006C)      /* object of the animal that is ridden, or 0 */
#define MountType         W16(0x006E)      /* its type: MOUNT_..., or 0; set without Mount when the Kong IS the animal */
enum { MOUNT_SQUITTER = 0x190, MOUNT_RATTLY = 0x194, MOUNT_SQUAWKS = 0x198, MOUNT_RAMBI = 0x19C, MOUNT_ENGUARDE = 0x1A0 };
#define SteepestSlope     W16(0x0088)
#define ConstantsPtr      W16(0x008E)      /* bank in $90 */
#define ConstantsBank     W16(0x0090)
#define InputSet          W16(0x0092)
#define TileHere          W16(0x00AC)      /* results of the look at the ground */
#define TileBelow         W16(0x00AE)
#define LevelKind         W16(0x0515)      /* 1 = bonus level, 3 = the last fight (probably) */
#define LevelFeatures     W16(0x052B)      /* 0020 the liquid hurts, 00C0 ropes, 0800 honey, 3000 ice/current */
#define PauseObjects      W16(0x0A36)      /* while not 0 the objects stand still; bits: who does not */
#define PauseTime         W16(0x0A38)
#define GameFlags         W16(0x08C2)      /* 0002 leaving, 0040 pause, 0100 waits for Start, 2000 time is up, 4000 the second Kong is there, 8000 ? */
#define GameFlags2        W16(0x08C4)      /* 0001 a button action has changed the state, 0002 no changing of places */
enum { GF_LEAVING = 0x0002, GF_WAIT_START = 0x0100, GF_TIME_UP = 0x2000, GF_PARTNER = 0x4000 };
#define KongHeld          W16(0x0981)      /* copy of the pad for the button actions; they may take buttons out of it */
#define KongPressed       W16(0x0983)
#define TrailWrite        W16(0x099D)      /* the second Kong's way: 32 places, offsets 0-3E */
#define TrailRead         W16(0x099F)
#define RopeWait          W16(0x09A1)      /* frames in which no rope is taken */
#define EventNumber       W16(0x0A82)
#define EventObject       W16(0x0A84)
#define EventArg0         W16(0x0A86)
#define EventArg1         W16(0x0A88)
#define EventArg2         W16(0x0A8A)
#define EventArg3         W16(0x0A8C)
#define CameraFlags       W16(0x0AB8)
#define CameraX           W16(0x17BA)
#define CameraY           W16(0x17C0)
#define WorldFlags        W16(0x0B02)
#define Hook              W16(0x0BA0)      /* hook that is held */
#define NewHook           W16(0x0BA2)
#define FollowFlags       W16(0x0933)
#define WaterY            W16(0x0D4E)      /* height of the water, negative: none */
#define WaterCurrent      W16(0x0D4A)
#define SavedVX           W16(0x0D60)
#define SavedVY           W16(0x0D62)
#define SavedState        W16(0x0D64)
#define SavedXFrac        W16(0x0D66)      /* or a place to go to: x */
#define SavedX            W16(0x0D68)
#define SavedYFrac        W16(0x0D6A)      /* ... y */
#define SavedY            W16(0x0D6C)
#define Carried           W16(0x0D7A)      /* object in the hands; the second Kong when it sits on the shoulders */
#define CarryDX           W16(0x0D7C)
#define CarryDY           W16(0x0D7E)
#define CarryLayer        W16(0x0D80)

/* ---- published routines ---- */
void select_active_kong(void);              /* $B88092: CurObject, CurState, ConstantsPtr */
void select_other_kong(void);               /* $B880AB */
void start_falling(u16 k);                  /* $B8B960: the state for "in the air" that fits what is carried or ridden */
void keep_carried(void);                    /* $B8B7F4: the carried object goes to the hands */
void drop_carried(void);                    /* $B88EBC */
enum WaterZone { WATER_NONE = 0 /* no water, or 9 to 20 pixels below its surface */, WATER_ABOVE = 1 /* above it or up to 8 pixels in it */, WATER_UNDER = 2 };
u16  water_zone(void);                      /* $B8B6A7 */
void start_swimming(void);                  /* $B8B6E0 */
void start_leaving(void);                   /* $B8A699: the picture goes dark, the level ends */
#endif
