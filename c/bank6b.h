/* Bank $B6, second half ($B6C000-$B6FFFF): the engine that runs the scripts of the bosses, the flying sword (level $21) and the great bird with its eggs
 * (level $09). docs/bank6b.md. How an object works: docs/objects.md. */
#ifndef BANK6B_H
#define BANK6B_H
#include "objects.h"

/* ---- memory of a fight. The talk screens use the same bytes for other things (area shop) ---- */
#define FightScratch     W16(0x0650)
#define HitsLeft         W16(0x0652)            /* until the boss is beaten; also picks the script and the table of numbers */
#define Boss             W16(0x0654)            /* object: the one whose script runs */
#define BossPart         W16(0x0656)            /* object: the other half of the picture, at the same place; the bird's head */
#define FightCount       W16(0x0658)            /* bird: frames until the next egg falls; sword: how often it has rested */
#define ScriptAgain      W16(0x065A)            /* scripts: where they begin again; sword: frames until the next barrel */
#define NextAnimation    W16(0x065C)            /* of the boss, when it has turned round */
#define NextPartAnimation W16(0x065E)           /* ... of its part */
#define TrueX            W16(0x0660)            /* place without the trembling */
#define TrueY            W16(0x0662)
#define TalkEvents       W16(0x06A1)            /* EGG_...: also for eggs */
#define FightFlags       W16(0x06A3)            /* FIGHT_... */
#define EndEvents        W16(0x06A5)
#define TrembleWait      W16(0x06CF)
#define EggSide          W16(0x06D1)            /* x of the egg in the claws, from the bird */
#define EggsLost         W16(0x06D3)
#define StepEvery        W16(0x0769)            /* counts 0-4: in one frame of five everything that flies in lines makes a step more */
#define FallError        W16(0x0767)            /* of the egg that falls: 1/n pixel */
enum { EGGS_BREAK = 0x8000, EGGS_STOP_PAUSE = 0x4000 };

/* the script of a boss: OBJ_46 = where it is, OBJ_44 = the routine of the present step for each frame, 0 = go on */
#define SCRIPT_AT(o)     OBJ_46(o)
#define STEP(o)          OBJ_44(o)
#define PART(o)          OBJ_42(o)
#define RIDER(o)         OBJ_GROUND_BELOW(o)    /* object that stays beside the boss, 0 = none */
#define EGG(o)           OBJ_4C(o)              /* object in its claws, 0 = none */
#define PAUSE(o)         OBJ_X_FRACTION(o)      /* bird: frames in which it and the Kongs do not feel each other */
#define LATE_ANIMATION(o) OBJ_CONTACT(o)        /* started when the present one says so (late_animations()) */

/* state bits of a boss that follows a script (OBJ_STATE) */
enum { BOSS_LAYS = 0x0001 /* eggs come down by themselves */, BOSS_TURNS = 0x0002, BOSS_EGG_OUT = 0x0004 /* an egg to throw is on the way */, BOSS_NO_TURNING = 0x0008,
       BOSS_RIGHT = 0x0010 /* works on the right side */, BOSS_TREMBLES = 0x0020, BOSS_FLIES = 0x0040, BOSS_HOVERS = 0x0100, BOSS_HARD = 0x0200 /* cannot be hurt */,
       BOSS_FALLS = 0x0400, BOSS_LIES = 0x0800, BOSS_IS_HIT = 0x1000, BOSS_AWAY = 0x2000 };

/* flying in a line to a place (Bresenham): one pixel along the longer side for each step, the shorter one when the error says so */
#define LINE_DIR_X(o)    OBJ_XSPEED(o)          /* 1 or -1 */
#define LINE_DIR_Y(o)    OBJ_22(o)
#define LINE_DX(o)       OBJ_YSPEED(o)          /* distances at the start */
#define LINE_DY(o)       OBJ_XTARGET(o)
#define LINE_ERROR(o)    OBJ_28(o)
#define LINE_SHORT(o)    OBJ_YTARGET(o)         /* the shorter distance */
#define LINE_SPEED(o)    OBJ_XPUSH(o)           /* steps in a frame */
#define GOAL_X(o)        OBJ_48(o)
#define GOAL_Y(o)        OBJ_4A(o)

/* hovering, and other ways that are lists of steps in bank $B6 */
#define HOVER_TIME(o)    OBJ_0C(o)
#define PATH_AT(o)       OBJ_XSPEED(o)
#define PATH_WAIT(o)     OBJ_22(o)
#define PATH_EVERY(o)    OBJ_YSPEED(o)
#define PATH_FIRST(o)    OBJ_XTARGET(o)
#define PATH_END(o)      OBJ_28(o)

/* the egg, when it has left the claws: docs/bank6b.md "The egg" */
#define EGG_WAY(o)       OBJ_GROUND(o)          /* pixels across until it slows down */
#define EGG_DIR(o)       OBJ_XSPEED(o)          /* 1 or -1 */
#define EGG_XSPEED(o)    OBJ_22(o)              /* whole pixels in a frame */
#define EGG_BRAKE(o)     W8((o) + 0x24)         /* frames until it gets slower by 1/16 pixel */
#define EGG_BRAKE_EVERY(o) W8((o) + 0x26)
#define EGG_ERROR(o)     OBJ_28(o)
#define EGG_XPART(o)     W8((o) + 0x2A)         /* ... and sixteenths */
#define EGG_COUNT(o)     W8((o) + 0x2B)         /* 0 to EGG_FASTER: then it falls one pixel faster; count / EGG_FASTER is the broken part of its speed */
#define EGG_FASTER(o)    OBJ_CONSTANTS(o)
#define EGG_YSPEED(o)    OBJ_MOVEMENT(o)        /* whole pixels in a frame */
#define EGG_LOSS(o)      W8((o) + 0x0E)         /* what each bounce takes off its speed */
#define EGG_FIRST_LOSS(o) W8((o) + 0x0F)        /* ... the first one, more */
#define EGG_TIME(o)      OBJ_4E(o)              /* lying: frames until it hatches */

/* ---- the flying sword of level $21 ---- */
#define Glow             W16(0x0759)            /* object below it at the lava, goes along; 0 = none */
#define WayAt            W16(0x06D5)            /* ways that are lists of steps (x, y): the next one, bank $B6 */
#define WayFirst         W16(0x06D7)
#define WayEnd           W16(0x06D9)
#define WayWait          W16(0x06DB)            /* frames until the next step */
#define WayEvery         W16(0x06DD)
#define WayTime          W16(0x06DF)            /* frames that this part of the fight still takes */
#define SwayWaitX        W16(0x06E1)            /* frames until SwayX changes its sign */
#define SwayWaitY        W16(0x06E3)
#define SwayX            W16(0x06E5)            /* added to the wanted speed */
#define SwayY            W16(0x06E7)
#define Anger            W16(0x06E9)            /* frames, after a hit: cannot be hurt, and has the numbers of one hit less */
#define FlickerAt        W16(0x06EB)            /* list of palettes, bank $B6: the next one */
#define FlickerWait      W16(0x06ED)
#define PiecesLeft       W16(0x06EF)            /* pieces of the beaten sword that still have to be made, one in a frame */
#define PieceAt          W16(0x06F1)            /* bank $BA */
#define FlickerEnd       W16(0x0711)
#define FlickerFirst     W16(0x0713)
#define FlickerEvery     W16(0x0715)
#define TouchFlags       W16(0x065E)            /* of this frame: 1 = something thrown has hit it, 2 = it has touched a Kong */
enum { TOUCH_STRUCK = 1, TOUCH_KONG = 2 };
/* state bits of the sword (OBJ_STATE) */
enum { SWORD_HARD = 0x0001 /* cannot be hurt */, SWORD_FOLLOWS = 0x0002, SWORD_CHASES = 0x0004 /* up and down, too, and strikes */, SWORD_TURNS = 0x0008, SWORD_SHOOTS = 0x0010,
       SWORD_BARREL_SIDE = 0x0040 /* the Kongs are to go to the left side (probably) */, SWORD_BARREL_DUE = 0x0080, SWORD_WANTS_HOOKS = 0x0100, SWORD_HAS_HOOKS = 0x0200 /* set by each hook in each frame */,
       SWORD_HOOKS_GO = 0x0400, SWORD_LAST_HOOKS = 0x0800, SWORD_READY = 0x1000, SWORD_GONE = 0x2000, SWORD_KONG_GONE = 0x4000 };
#define THROWN(o)        OBJ_44(o)              /* the barrel that can be thrown at it, 0 = none */
#define SWORD_WAIT(o)    OBJ_46(o)
#define GRIP(o)          OBJ_4C(o)              /* list in bank $BA: how far the picture is from the place, 0 = nothing to take off */
#define REST(o)          OBJ_4E(o)              /* frames until the next shot */
#define SWORD_STEP(o)    OBJ_MOVEMENT(o)        /* routine of the present step, 0 = it follows the Kong */
#define TOUCH_PAUSE(o)   OBJ_CONSTANTS(o)       /* frames in which it and the Kongs do not feel each other */
enum { FIGHT_LAST_HOOKS = 0x0004, FIGHT_HOOK_DOWN = 0x0008, FIGHT_WON = 0x0010 };      /* FightFlags of this fight */
enum { SWORD_NUMBERS = 0xEC1A };                /* by HitsLeft: shot speed, WayTime, time of a strike, speed, two rests, way (docs/bank6b.md "The sword") */

#define ListAt           W16(0x00CE)            /* 24-bit pointer to such a list */
#define ListBank         W8(0x00D0)

enum { TYPE_SWORD = 0x02A4, TYPE_SHOT = 0x02CC, TYPE_BARREL = 0x0144, TYPE_BARREL_COMES = 0x017C, TYPE_BIRD = 0x0224, TYPE_BIRD_HEAD = 0x0228, TYPE_EGG = 0x01B4 };
enum { ASK_SWALLOWED = 0x1F };                  /* ask_kong_action() */

/* ---- calls ---- */
static inline u16  b6(u32 a)                     { return mem16(0xB60000 + a); }        /* scripts and lists of this bank */
static inline u16  ba(u32 a)                     { return mem16(0xBA0000 + a); }
static inline void start_new_animation(u16 n)    { cpu.a = n; call(0xB9D09B); }         /* of NewObject */
static inline void animate_other(u16 object, u16 n) { NewObject = object; start_new_animation(n); }
static inline void animate_both(u16 own, u16 parts) { start_animation(own); animate_other(other_object(BossPart), parts); }
static inline u16  regr16(u16 r)                 { u8 low = regr8(r); return low | regr8(r + 1) << 8; }
static inline bool spawn_bare(u16 script)        { cpu.y = script; return !call_carry(0xBB8418); }     /* spawn_script() for sprite tiles that are there already */
static inline void spawn_large(u16 n)            { cpu.y = n; call(0xBB8443); }          /* spawn() for something that takes two places for sprites */
static inline bool touches_thing(u16 mask)       { cpu.a = mask; return call_carry(0xBCFE0A); }       /* OBJ_COLLIDES & mask: OtherObject */
static inline void clear_fight(void)             { call(0xB4AEAF); }
static inline void put_at(u16 object, u16 place_of) { OBJ_X(object) = OBJ_X(place_of); OBJ_Y(object) = OBJ_Y(place_of); }
static inline void set_priority(u16 object, u16 bits) { OBJ_ATTR(object) = (OBJ_ATTR(object) & ~ATTR_PRIORITY) | bits; }
/* the shop's random numbers: the carry goes in, and it is whatever the caller left there */
static inline u16  random_number(bool carry)     { cpu.c = carry; call(0xB4C175); return cpu.a; }
/* animates another object than the one being run */
static inline void animate_as(u16 object, u16 n) { u16 self = CurObject; CurObject = object; start_animation(n); CurObject = self; }
static inline bool loop_sound(u16 sound, bool on) { cpu.c = on; cpu.a = sound; return call_carry(0xB3814F); }

/* ---- c/bank6b_script.c ---- */
void go_on_with_script(void);
bool is_script_step(u16 routine);
void list_from(u16 at);
bool contact_keeps_side(u16 how);
void aim_line(u16 self);
void egg_side(u16 pixels);
void bounce_off(void);

/* ---- c/bank6b_bird.c ---- */
void rider_goes(u16 self);
void bird_is_hit(u16 by);
void burst(void);

/* ---- c/bank6b_sword.c ---- */
void sword(void);
void sword_is_hit(void);
void barrel_is_gone(void);
u16  sword_numbers(bool with_anger);

/* ---- c/bank6b_things.c ---- */
void thrown_flies_off(u16 barrel);
void flying_part_steps(u16 object, u16 at);
#endif
