/* Banks $B9 and $BA. docs/anim.md
 *   anim.c        animations: scripts of pictures, times and commands in bank $F9, for every object
 *   anim_kong.c   what the scripts of the two Kongs call
 *   anim_things.c what all other scripts call
 *   anim_wasp.c   the wasp boss (type $080 and what belongs to it)
 *   anim_ghost.c  the ghost bird that chases the Kongs up the masts (type $22C and its things)
 *   anim_small.c  small things: lava, bubbles of the last fights, fireworks
 *   anim_text.c   the picture with a text before a level, and the texts behind the credits */
#ifndef ANIM_H
#define ANIM_H
#include "things.h"

/* ---- an animation belongs to an object: OBJ_ANIMATION ... OBJ_ANIM_FLAGS (c/object.h) ---- */
enum { ANIMATIONS = 0xF90000,           /* $340 entries: address of the script, value for OBJ_ANIM_FLAGS */
       ANIMATION_COUNT = 0x340, SCRIPT_BANK = 0xF90000, ROUTINE_BANK = 0xB90000,
       KONG2_ANIMATIONS = 0xA3,         /* the second Kong's animations lie that much behind the first one's */
       NORMAL_SPEED = 0x100 };

void begin_animation(u16 number);               /* $B9D0C6: of the object being run */
void begin_new_animation(u16 number);           /* $B9D09B: of NewObject */
void begin_kong_animation(u16 number);          /* $B9D0B8: of the Kong being run; the number is the first Kong's */
void change_kong_animation(u16 number);         /* $B9D0B0: only if it is another one */
void begin_other_kong_animation(u16 number);    /* $B9D000 */
void begin_barrel_animation(u16 first);         /* $B9D03A: first + kind of barrel */
void begin_animal_animation(u16 first);         /* $B9D07B: first + kind of animal, of the object being run */
void begin_ride_animation(u16 first);           /* $B9D08C: first + kind of the ridden animal, of the Kong */
void begin_ridden_animation(u16 first);         /* $B9D04B: ... of the animal itself */
void animate(void);                             /* $B9D100: once per frame */
void animate_keeping_state(void);               /* $B9D0F3 */

/* ---- for the routines that scripts call ---- */
/* They get X = the object being run, and data bank $B9. Carry is clear (from the command's own arithmetic) when a script calls them, but not when they
 * are the routine of every frame */
static inline u16 script_object(void) { ASSUME(cpu.x == CurObject); return this_object(); }
/* wants to go to the other side than it looks */
static inline bool goes_backwards(u16 self) { return OBJ_XTARGET(self) && ((OBJ_XTARGET(self) >> 1) ^ OBJ_ATTR(self)) & ATTR_FLIP_X; }
static inline void look_where_it_goes(u16 self) { if (OBJ_XTARGET(self)) set_bits(self + 0x12, ATTR_FLIP_X, OBJ_XTARGET(self) >> 1); }
static inline void turn_round(u16 self) { OBJ_ATTR(self) ^= ATTR_FLIP_X; }
static inline void leave_script(u16 self) { OBJ_ANIM_ROUTINE(self) = 0; OBJ_ANIM_TIME(self) = 0; }
static inline void go_to_script(u16 self, u16 script) { OBJ_ANIM_SCRIPT(self) = script; }
static inline u16 other_kong_state(void) { ASSUME(OtherKongState == KONG1_STATE || OtherKongState == KONG2_STATE); return OtherKongState; }
/* the block of the Kong being run */
static inline u16 kong_block(void) { ASSUME(CurState == KONG1_STATE || CurState == KONG2_STATE); return CurState; }
static inline u16 active_block(void) { ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE); return ActiveKongState; }
bool is_script_place(u16 place);                /* a command or picture that a script gets to */

/* what a Kong does next when a movement is over: anim_kong.c */
enum Gait { STAND, WALK, RUN };
void kong_goes_on(u16 self, enum Gait gait);

u16 random_number(bool carry);                  /* $B4C175, c/shop_text.c */

/* ---- memory of this area (names: cfg/ram.d/anim.txt) ---- */
#define Scratch26        W16(0x0026)
#define Scratch52        W16(0x0052)
#define Scratch5E        W16(0x005E)
#define SwitchPressed    W16(0x0D58)            /* ActiveSwitch of area objects2 */
#define AnimalOffsetX    W16(0x0D72)            /* where the ridden animal is, added to what the script says (area player2, $B893FD) */
#define AnimalOffsetY    W16(0x0D74)
#define ColdFrames       W16(0x0915)            /* ColdTime of area scene */

/* the one who talks in a scene ($B9E486): area bank6 sets these */
#define MOUTH(o)         OBJ_48(o)              /* picture of the mouth, 9 = as the script says */
#define TALK(o)          OBJ_4A(o)              /* bits, see talk_gate() */
#endif
