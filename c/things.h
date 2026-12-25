/* The second half of bank $B3, $B3C271-$B3FFFF: collected things, enemies, platforms, exits, bonus rooms, barrels that shoot. docs/things.md
 * How an object works at all: docs/objects.md, c/objects.h. */
#ifndef THINGS_H
#define THINGS_H
#include "player.h"
#include "objects.h"

#define NOT_A_STATE default: ASSUME(!"a state that is not in the table")
enum { STRIKES = 0x0118 };                      /* weapons and thrown things that an enemy feels */
enum { MOVE_NOT = 0, MOVE_FALL = 4 /* falls through everything */, MOVE_WALK = 0x22 };     /* movement programs, table $BEF051 */

/* ---- memory of this area (names: cfg/ram.d/things.txt) ---- */
#define ContactHow       W16(0x0DC6)            /* argument of kong_contact(), kept over the tests before it */
#define BalloonCount     W16(0x19BC)            /* balloons that exist */
#define Collected        W16(0x0902)            /* bits: single things of the level that have been taken (bit 4: the balloon of type $178, state 1) */
#define StandX1          W16(0x0A26)            /* the platform's left and right edge, where it goes to: for the active Kong who stands on it */
#define StandX2          W16(0x0A28)
#define KongCarrier      W16(0x0D5E)            /* the car or the like that the Kongs ride in, 0 = none (area enemy sets it) */
#define GhostObject      W16(0x0D5A)            /* the ghost that chases them, stage $10 (also in c/scene_upload.c) */
#define BeatenCount      W16(0x19BA)            /* enemies beaten; in a bonus room those still to be beaten, counted down */
#define HoldingEnemy     W16(0x0AE8)            /* the enemy that holds the Kongs (type $204), 0 = none */

/* ---- calls into other areas, still the original's code ---- */
/* touched by a Kong, whatever the Kong does: OtherObject. A only goes to the scratch word $5E; the original leaves in it what the call before gave back */
static inline bool is_touched(void)                       { ASSUME(has_contact_test()); return call_carry(0xBEBE6D); }
static inline bool is_touched_with(u16 a)                 { cpu.a = a; return is_touched(); }
/* kong_contact() with another set of rules: rules = $10 (table $BEBF23) */
static inline bool kong_contact_by(u16 how, u16 rules)    { ASSUME(has_contact_test()); cpu.a = how; cpu.y = rules; return call_carry(0xBEBE8E); }
static inline void freeze(u16 flags, u16 frames)          { cpu.a = flags; cpu.y = frames; call(0xB8D1E4); }                /* FreezeFlags, FreezeTime */
static inline void refresh_kong_colors(void)              { call(0xBB8C19); }
static inline void set_palette_number(u16 object, u16 n)  { cpu.x = object; cpu.a = n; call(0xBB8C44); }

/* ---- c/things.c ---- */
bool struck_or_touched(u16 how);                /* by a weapon, a thrown thing, a Kong; then HitResult */
void look_back_at(u16 self);                    /* away from the one who has hit it, OtherObject, so that it flies off backwards */
void flies_off_backwards(u16 self);             /* the speeds for it, by where it looks */
enum { NOT_SEEN = -1, SEEN_BEHIND = 0, SEEN_IN_FRONT = 1 };
int  sees_kong(u16 across, u16 up_down);        /* pixels, two bytes each: behind | in front << 8, below | above << 8 */
int  sees_kong_on_ground(u16 across, u16 up_down);  /* ... where the Kong would land */
bool side_changed(u16 line, u16 place);         /* line: address of the word; its bit 15 = on which side it was */
void put_off(u16 routine);
void move_from_home(void);
bool carry_kongs(u16 *still);
u16  minus_sine(u16 angle);                     /* angle: low byte, $100 = once round; -255 * sin */
u16  minus_cosine(u16 angle);
bool run_script(void);                          /* c/things_enemies.c: true = the animation is still the same */
void animate_and_keep_flags(void);

/* ---- c/things_exits.c ---- */
void lower_kongs(void);
void approach_xtarget(u16 step);
void shake(u16 frames_left);
void mark_done(u16 entry);                      /* of the level's list; 0 = none */
#endif
