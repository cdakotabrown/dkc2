/* $B8C000-$B8DE74: how things move, and what the buttons do to a Kong. docs/pmove.md
 *   pmove.c         speeds, gravity, the move with the ground, slopes, ropes, a thing that is thrown, protection, requests: many of them serve every object
 *   pmove_action.c  the actions of the buttons, called through the 16 tables at $B8BB3F by read_pad()
 *   pmove_trail.c   the second Kong's way behind the first
 * Speeds: 1/256 pixel per frame. y grows downwards. Times in frames. */
#ifndef PMOVE_H
#define PMOVE_H
#include "player.h"
#include "map.h"

/* ---- more of a Kong's constants (player.h has the others): offsets for kong_constant(). By kind of animal: KC_..._RIDING + (type - $190) / 2 ---- */
enum MoveConstant {
    KC_FAST_FALL_MAX = 0x06, KC_WALK_VX = 0x0C, KC_RUN_VX = 0x0E, KC_ROLL_VX_STANDING = 0x1E, KC_ROLL_VX = 0x20, KC_ROLL_VX_FAST = 0x22,
    KC_SPIN_FALL_MAX = 0x2E, KC_SPIN_VY = 0x30, KC_LIFT_V = 0x4E, KC_LIFT_28 = 0x52,
    KC_ROPE_UP = 0x54, KC_ROPE_DOWN = 0x56, KC_ROPE_UP_FAST = 0x58, KC_ROPE_DOWN_FAST = 0x5A,
    KC_ROPE2_UP = 0x5C, KC_ROPE2_DOWN = 0x5E, KC_ROPE2_UP_FAST = 0x60, KC_ROPE2_DOWN_FAST = 0x62,       /* between two ropes */
    KC_ROPE_ACROSS = 0x64, KC_ROPE_ACROSS_FAST = 0x66, KC_UPDRAFT_UP = 0x68, KC_UPDRAFT_DOWN = 0x6A, KC_UPDRAFT_VX = 0x6C,
    KC_STROKE = 0x70, KC_STROKE_UP = 0x72, KC_STROKE_DOWN = 0x74, KC_SWIM_DOWN_MAX = 0x7A, KC_SWIM_VX = 0x7C, KC_SWIM_VX_FAST = 0x7E,
    KC_PARROT_FALL_MAX = 0x80, KC_PARROT_FAST_FALL_MAX = 0x82, KC_PARROT_FLAP = 0x84,                   /* the Kong has been turned into the parrot */
    KC_SHOT_PAUSE = 0x88, KC_SHOTS_MOST = 0x8A, KC_SHOT_VX = 0x8C, KC_SHOT_UP = 0x8E, KC_SHOT_DOWN = 0x90, KC_WEB_VX = 0x92, KC_WEB_UP = 0x94, KC_WEB_DOWN = 0x96,
    KC_GRAVITY_RIDING = 0x9A, KC_FALL_MAX_RIDING = 0xA4, KC_GRAVITY_RISING_RIDING = 0xAE, KC_FAST_FALL_MAX_RIDING = 0xB8,
    KC_PARROT_FLAP_RIDDEN = 0xC6, KC_WALK_VX_RIDING = 0xCC, KC_RUN_VX_RIDING = 0xD6,
};
static inline u16 riding(u16 first) { return first + (u16)(MountType - MOUNT_SQUITTER) / 2; }

/* ---- fields and bits that player.h and object.h do not name ---- */
#define S_JUMP_START(s)   W16((s) + 0x12)       /* FrameCounter when the last jump began */
#define OBJ_CARRY_X(o)    W16((o) + 0x5C)       /* pixels that the platform under it has moved in this frame; the platform adds them */
enum { S_RUNS = 0x0004 /* S_FLAGS */, TOUCH_CEILING_BEFORE = 0x0400,
       AFLAG_NO_JUMP = 0x0001, AFLAG_NO_ROLL = 0x0002, AFLAG_LETS_GO = 0x0004 /* the thing is already leaving the hands */, AFLAG_KEEP_FLAP = 0x0008 };
enum { BUTTON_B = 0x8000, BUTTON_Y = 0x4000, BUTTON_SELECT = 0x2000, BUTTON_START = 0x1000, BUTTON_UP = 0x0800, BUTTON_DOWN = 0x0400, BUTTON_LEFT = 0x0200,
       BUTTON_RIGHT = 0x0100, BUTTON_A = 0x0080, BUTTON_X = 0x0040, BUTTON_L = 0x0020, BUTTON_R = 0x0010 };

/* ---- memory of this area (names: cfg/ram.d/pmove.txt) ---- */
#define Scratch26         W16(0x0026)
#define Scratch28         W16(0x0028)
#define Scratch5E         W16(0x005E)
#define Scratch60         W16(0x0060)
#define GroundHere        W16(0x0074)           /* height of the ground at the object's place, y in the level */
#define MoveFrom          W16(0x00B0)           /* where the move began: x, then y while the step up or down is tested */
#define OldXFraction      W16(0x00B2)
#define MoveTest          W16(0x00E5)           /* 0 while the move sideways is tested, 1 and more up and down: ground_with_floor() of area map looks at it */
#define OldY              W16(0x00FD)           /* before the object was put on its platform */
#define PlatformLeft      W16(0x0A26)           /* StandX1, StandX2 of area objects2: how far one can walk on the platform (level flag $0100) */
#define PlatformRight     W16(0x0A28)
#define StepUp            W16(0x0BA4)           /* always -4: ground that is up to 4 pixels higher is walked onto */
#define LastShot          W16(0x19A2)           /* FrameCounter of the spider's last shot */
#define LastWeb           W16(0x19A4)           /* ... web */
#define WebShots          W16(0x19A6)           /* shots on their way (area objects) */
#define ThrowX            W16(0x19C6)           /* scratch of throw_carried() */
#define ThrowY            W16(0x19C8)
#define KongInBarrel      W16(0x0D82)           /* the barrel that has a Kong (area objects) */
#define LevelRight        W16(0x0AFC)           /* right end of the level - $100 */
#define DebugFlags        W16(0x05BB)           /* bit 0 free flight, bit 6 things are only shown (area loader): left from development */
#define WaterSpeed        W16(0x0D4A)           /* of the water, or of the floor that rises (area scene) */
#define FloorY            W16(0x0D54)           /* the floor that rises; $C0 pixels lower is its upper edge. Negative: none (area scene) */
#define SidestepTrail     W16(0x0D6E)           /* TrailWrite when the second Kong stepped aside */
#define TrailAnimation    W16(0x092F)           /* the first Kong's animation at this place of the trail */
#define TrailAttr         W16(0x0931)           /* ... attributes */
enum { WORLD_AGAIN = 0x0001 /* Y pressed again while the animal still strikes or shoots */, WORLD_WEB_FLIES = 0x0040, WORLD_WEB_STOPS = 0x0080 };
/* the trail: 4 x 32 words, by TrailRead and TrailWrite (offsets 0-3E) */
#define TRAIL_X(i)        W16(0x1A532 + (i))
#define TRAIL_Y(i)        W16(0x1A572 + (i))
#define TRAIL_ATTR(i)     W16(0x1A5B2 + (i))
#define TRAIL_ANIM(i)     W16(0x1A5F2 + (i))

/* ---- the 65816's comparisons ---- */
static inline bool negative(u16 v)        { return v & 0x8000; }
static inline bool less(u16 a, u16 b)     { return negative(a - b); }           /* cmp, bmi: the sign of the difference, right only while that fits */
static inline u16  absolute(u16 v)        { return negative(v) ? -v : v; }
static inline bool faces_left(u16 k)      { return K_ATTR(k) & FACES_LEFT; }
static inline void look_towards(u16 k, u16 v) { K_ATTR(k) = (K_ATTR(k) & ~FACES_LEFT) | (v >> 1 & FACES_LEFT); }       /* negative = left */
static inline bool is_kong(u16 o)         { return o == KONG1 || o == KONG2; }
/* CurObject and CurState while a Kong is worked on: select_...() of area player sets both */
static inline u16  this_kong(void)
{
    ASSUME(is_kong(CurObject) && (CurState == KONG1_STATE || CurState == KONG2_STATE));
    /* $6E is only ever cleared or taken from an animal's type */
    ASSUME(MountType == 0 || (MountType >= MOUNT_SQUITTER && MountType <= MOUNT_ENGUARDE && MountType % 4 == 0));
    return CurObject;
}
static inline u16  this_state(void)       { this_kong(); return CurState; }

/* ---- pmove.c: movement of CurObject ---- */
void move_x(void);                          /* $B8D7FE: one step by the speed, through everything */
void move_y(void);                          /* $B8D817 */
bool move_free(void);                       /* $B8CF83: both; gives the carry of the last addition, which is left for the caller */
bool approach_vx(u16 curve);                /* $B8D014 (returns the original's carry, as the next two): K_VX comes nearer to K_VX_GOAL + K_VX_SLOPE; curve 0-42: by which part of the difference */
bool approach_vy(u16 curve);                /* $B8CFD8: K_VY to K_VY_GOAL */
bool move_and_collide(void);                /* $B8D5E6: one step, held by the ground: K_TOUCH, K_FLOOR_Y, K_FLOOR_DIST, K_TILE. Leaves DB = $B5 */
void slope_speed(void);                     /* $B8D24A: K_VX_SLOPE from the slope stood on; ice counts */
void slope_speed_no_ice(void);              /* $B8D25A */
enum { NO_GROUND_Y = 0x7F00 };              /* what these give when there is none */
u16  ground_y(u16 object);                  /* $B8D480: y of the ground at its place */
u16  ground_y_at(u16 x, u16 y, u16 object); /* any place */
/* ... of a Kong */
void apply_gravity(void);                   /* $B8CF68: K_VY += S_GRAVITY, at most S_FALL_MAX */
void rising_gravity(void);                  /* $B8CE78: S_GRAVITY while B is held in a jump */
void falling_gravity(void);                 /* $B8CE99: S_GRAVITY else */
void normal_fall_max(void);                 /* $B8CEBA: S_FALL_MAX */
void fast_fall_max(void);                   /* $B8CEE7: ... Down held on the parrot */
void end_of_rise(void);                     /* $B8CF5E: falling_gravity() as soon as it falls */
void turn_to_goal_speed(void);              /* $B8CF4B: looks where K_VX_GOAL points */
void stay_in_picture(void);                 /* $B8D225: 16 pixels from its edges. The original leaves DB = $B8; here only the NATIVE line sets it */
/* ropes */
enum Rope { ROPE_NONE, ROPE_HANDS_OFF /* at the feet, but the hands are over its end */, ROPE_UPRIGHT, ROPE_LEVEL };
enum Rope find_rope(void);                  /* $B8D3E2 */
bool on_upright_rope(void);                 /* $B8D362 */
bool on_level_rope(void);                   /* $B8D36D */
u16  ropes_here_and_ahead(void);            /* $B8D378: 1 = an upright one at the hands, 2 = one 32 pixels to the front */
/* who may be hurt; standing still; requests */
void count_down_protection(void);           /* $B8D199 */
void blink(void);                           /* $B8D1B5: the same, and the blinking */
void protect(u16 object, u16 frames);       /* $B8D1FF: object = CurState's Kong; never shorter than it is already */
void protect_and_blink(void);               /* $B8D20F: 112 frames, 96 of them blinking */
void pause_objects(u16 who, u16 time);      /* $B8D1E8 */
void end_pause(void);                       /* $B8D1F4 */
bool request(u16 event);                    /* $B8D8BE: true: it is on file, the arguments may be written. Else one with the same or a higher number was there first */
u16  throw_carried(u16 thing);              /* $B8D4AE: finds a place for the thing between the hands and where it is. Gives what is left in X */
bool no_room_beside(u16 object);            /* $B8CD97: along the ground from $72, $74, $7C pixels to the right or (negative) left */

/* ---- pmove_action.c ---- */
void start_roll_animation(void);            /* $B8CA07 */
void strike_riding(void);                   /* $B8CB05: Rambi's charge, on Y */
void stab_swimming(void);                   /* $B8CC93: Enguarde's */
bool cannot_team_up(void);                  /* $B8C87C */
void rope_turn_left(void);                  /* $B8C305: between two ropes, over to the one on the left */
void rope_turn_right(void);                 /* $B8C491 */

/* ---- pmove_trail.c ---- */
void new_trail(u16 places, u16 animation, u16 attr);                    /* $B8D8D5: from the second Kong straight to the first */
void new_trail_to(u16 places, u16 animation, u16 attr, u16 dy);         /* $B8D8D7: ... that ends dy pixels lower */
void step_on_trail(void);                   /* $B8D99E */
void trail_look_back(void);                 /* $B8DA65 */
void trail_animation(void);                 /* $B8DA84 */
bool trail_turn(void);                      /* $B8DA94 */
void trail_sidestep(void);                  /* $B8DDB1 */

/* ---- what other areas have not published, by the original's address ---- */
static inline void call_original(u32 addr, u16 a) { cpu.a = a; cpu.x = CurObject; cpu.y = CurState; original(addr, RTL); }
static inline void set_animation(u16 n)          { call_original(0xB9D0B8, n); }   /* the number is Kong 1's */
static inline void change_animation(u16 n)       { call_original(0xB9D0B0, n); }   /* only if it is another one */
static inline void set_ride_animation(u16 n)     { call_original(0xB9D08C, n); }   /* n + the kind of animal */
static inline void set_new_object_animation(u16 n) { call_original(0xB9D09B, n); }
static inline void jump_speed(void)              { call_original(0xB9DFB2, 0); }   /* K_VY */
static inline void camera_as_usual(void)         { call_original(0xB5E43E, 0); }   /* camera_normal() of area map */
#endif
