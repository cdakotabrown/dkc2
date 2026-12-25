/* Bank $BE: contacts with the Kongs, movement programs of objects, the counters on the screen, coins, the cars that the Kongs ride in and what belongs
 * to their stages. docs/enemy.md. How an object works at all: docs/objects.md, c/objects.h. */
#ifndef ENEMY_H
#define ENEMY_H
#include "objects.h"

#define NOT_A_STATE default: ASSUME(!"a state that is not in the table")

/* ---- memory of this area (names: cfg/ram.d/enemy.txt) ---- */
#define Scratch5E        W16(0x005E)            /* $5E, $60: scratch of the contact and movement routines */
#define Scratch60        W16(0x0060)
#define ContactHits      W16(0x09F5)            /* which boxes touch: bits 0-2, and again in bits 8-10 for an animal */
#define ContactHow       W16(0x09F7)            /* the argument of kong_contact() */
#define KongCar          W16(0x0D5E)            /* the car that the Kongs ride in, 0 = none */
#define LevelRight       W16(0x0AFC)            /* right end of the level - $100, in pixels */
#define ObjectBox(i)     W16(0x09D3 + 2 * (i))  /* of the object being run: left, top, right, bottom */
#define RacePlace        W16(0x0D5C)            /* high byte: place in the race, 0 = none; negative: it has not begun or is over (probably) */
#define Bananas          W16(0x08BC)            /* decimal */
#define Lives            W16(0x08BE)
#define LivesShown       W16(0x08C0)
#define BananasShown     W16(0x096B)            /* decimal */
#define BananasToAdd     W16(0x096D)            /* decimal: what BananasShown goes to */
#define BananasTime      W16(0x096F)            /* frames the counter is still shown; negative = always (bonus rooms, probably) */
#define LivesComing      W8(0x0971)             /* in Lives already, but still on their way over the screen */
#define LivesToTake      W8(0x0972)             /* taken off Lives already, but not yet off the counter */
#define LivesTime        W16(0x0973)            /* frames the counter is still shown */
#define LivesFrame       W16(0x0975)            /* its picture: the Kong's face */
#define LivesPicture     W16(0x0977)            /* the one that is in VRAM */
#define LivesHeight      W16(0x0979)            /* how far it has come into the picture, 1/16 pixel */
#define LettersShown     W16(0x097B)            /* object that shows the letters found, 0 = none */
#define CoinShown        W16(0x097D)            /* object (coin) whose number is shown, 0 = none */
#define TimerShown       W16(0x097F)            /* object: the tens of the timer, 0 = none */
#define BananaTile      W16(0x0D2C)            /* attributes of the counters' sprites: palette and first tile of the banana */
#define CounterColors    W16(0x0921)            /* attributes of the bubbles' first tile */
#define KremCoins        W16(0x08CC)
#define GameFlags2       W16(0x08C4)            /* bit 1: a bonus room is won */
#define Secret           W16(0x08B8)            /* the hidden task of two levels, see secret_watcher() */
#define LettersFound     W16(0x0902)            /* bits 0-3 */
#define ColdTime         W16(0x0915)
#define StageFrameProgram W16(0x0529)           /* frame program of the stage played ($0515 + $14, docs/loader.md); with $19 the bubbles stand still while ColdTime is not 0 */
enum { COUNTER_OBJECT = 0x0D84 };               /* a block in front of the 24 objects, for pictures without an object */
/* two rectangles that are compared: left, top, right, bottom. The first is the object's, the second that of the one who touches it */
#define OwnLeft          W16(0x00D9)
#define OwnTop           W16(0x00DB)
#define OwnRight         W16(0x00DD)
#define OwnBottom        W16(0x00DF)
#define FoundLeft        W16(0x00E1)
#define FoundTop         W16(0x00E3)
#define FoundRight       W16(0x00E5)
#define FoundBottom      W16(0x00E7)

/* ---- calls into other areas ---- */
static inline bool own_whole_box(void)           { return !call_carry(0xBCFED8); }     /* the object's box to OwnLeft...; false = it has none */
static inline bool own_first_box(void)           { return !call_carry(0xBCFEE0); }
static inline bool found_whole_box(void)         { return !call_carry(0xBCFEC0); }     /* the box of the one who touches to FoundLeft... */
static inline void sound_near(u16 channel_and_effect) { cpu.a = channel_and_effect; call(0xB3A3FC); }     /* sound_if_near() of area objects */
/* the ground routines of area map: asker in X, height in A ($7F.. or negative = none), what it is in $AC. The shapes of blocks are numbers below $50; with others the original jumps into the middle of something */
static inline void ask_ground(u32 routine) { ASSUME(W8(0x009E) >= 0xC0); call(routine); ASSUME((W16(0x00AC) & 0xFF) < 0x50); }
static inline void effect_place_far(void)        { call(0xB3A334); }                   /* EffectX, EffectY = the middle of where the two overlap */

/* the general code reads the hardware's results in one piece */
static inline u16 regr16(u16 r)                  { u8 low = regr8(r); return low | regr8(r + 1) << 8; }
static inline u16 swapped(u16 v)                 { return (u16)(v << 8 | v >> 8); }
static inline u16 low_byte(u16 v)                { return v & 0xFF; }
static inline u16 high_byte(u16 v)               { return v >> 8; }

/* the object's routine and its numbers, as every type of this bank begins: $BEB82A. Gives the state; the original jumps through the table behind the call */
static inline int begin_type(void)
{
    cpu.db = 0xBE;
    Constants = OBJ_CONSTANTS(this_object());
    return OBJ_STATE(CurObject) & 0x7F;
}

/* the states whose routines are run through a second table: steps */
#define NOT_A_STEP default: ASSUME(!"a step that is not in the table")
static inline u16 step_of(u16 self)              { return OBJ_STATE(self) >> 8; }
static inline void next_step(u16 self)           { OBJ_STEP(self)++; }

/* the driver has bit 15 while they stand beside the car */
#define Ghost            W16(0x0D5A)             /* object of type $0BC, 0 = none */
#define FREEZE_THINGS    4                       /* bit of FreezeFlags */
#define RACE_WAITS       (W8(0x0D5C) & 0x80)     /* before the start, and after the end (probably) */
#define OpponentsAhead   (RacePlace & 0x7F)      /* number of the next opponent */
#define RaceFlags        W16(0x0923)             /* $8000 a number is shown, $4000 the race is over, 2 an opponent is there, 1 the next one may come (probably) */

/* ---- c/enemy_contact.c ---- */
enum { MISSED = -1 };                           /* else HIT_BEATEN ... HIT_THROWN (objects.h) */
int  contact(u16 how, u16 rules);
bool touches_this_object(u16 other);
bool strike_first(u16 abilities, u16 message);
void contact_effect(void);
void flash(void);
bool kong_can(u16 ability);
/* the object loop sets the bank to $FF before each object ($B38029). An invented one below $C0 makes the table lie in the ports of the hardware */
#define CONSTANTS_IN_ROM ((ConstantsBank & 0xFF) >= 0xC0)
int  hurt_kong(void);
bool ask_hurt(u16 action);
bool touched_at_all(u16 argument);
bool picture_is_touched(void);

/* ---- c/enemy_counters.c ---- */
void fly_to_counter(u16 goal);
bool fly_on(void);
u16  decimal_add(u16 a, u16 b);
void lives_arrive(u8 number);
void add_flying_lives(u16 number);

/* ---- c/enemy_car.c ---- */
void place_spark(u16 spark);
bool new_spark(void);
void make_sparks(void);
bool roll_car(void);
void car_gravity(u16 constant_number);
void car_speed(u16 slowness);
void car_physics(void);
void tilt_car(void);
void seat_riders(void);
bool lift_off(u16 self);
bool last_kong_is_lost(void);

/* ---- c/enemy_race.c ---- */
void opponent_drives(u16 step);
void leave_prize(u16 number);

/* ---- c/enemy_move.c ---- */
void move_by_program(u16 program_and_step);
void fall_by_constants(u16 self);
#endif
