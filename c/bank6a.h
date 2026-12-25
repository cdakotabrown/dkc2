/* Bank $B6, first half ($B68000-$B6BFFF): the fight with the brute with the club (level $63), the two fights with the captain (levels $61 and $6B), the big
 * ape that he has tied up, and some of the steps that the scripts of all fights are made of. docs/bank6a.md. How an object works: docs/objects.md. */
#ifndef BANK6A_H
#define BANK6A_H
#include "objects.h"

/* ---- memory of a fight. The talk screens use the same bytes for other things (area shop) ---- */
#define FightScratch     W16(0x0650)
#define HitsLeft         W16(0x0652)            /* until he is beaten; also picks his script and his shots */
#define Boss             W16(0x0654)            /* object: the one whose script runs */
#define BossPart         W16(0x0656)            /* object: the other half of his picture, at the same place; also what hurts */
#define FightScratch2    W16(0x0658)
#define ScriptAgain      W16(0x065A)            /* where the script begins again */
#define TalkEvents       W16(0x06A1)
#define FightFlags       W16(0x06A3)            /* FIGHT_... */
#define EndEvents        W16(0x06A5)
#define HitsToRest       W16(0x070B)            /* the captain: hits until he lies down for a while */
#define ScriptWait       W16(0x0721)            /* frames */
#define ShotsLeft        W16(0x0727)            /* of this salvo */
#define ShotWait         W16(0x0729)            /* frames until the next one */
#define Dust             W16(0x072B)            /* object: goes along with him when he runs, 0 = none */
#define PullTime         W16(0x072D)            /* frames that the gun still draws in air, 0 = does not */
#define ShakeWait        W16(0x0731)
#define Shaken           W16(0x0733)            /* object that trembles with him, 0 = none */
#define SpecialShot      W16(0x0735)            /* object: the shot that turns into a barrel or a ball to throw, 0 = none */
#define ShotList         W16(0x0737)            /* bank $BA: the next shot of the salvo */
#define Wind             W16(0x0739)            /* object: the air that the gun draws in, 0 = none */
#define BarrelWithKong   W16(0x073B)            /* object of type $1A8, 0 = none */
#define HurtPause        W16(0x073D)            /* frames in which he and the Kongs do not feel each other */
#define FlickerAt        W16(0x073F)            /* pairs of palette numbers: his, his part's */
#define FlickerEnd       W16(0x0741)
#define FlickerWait      W16(0x0743)
#define FlickerEvery     W16(0x0745)            /* frames for each pair */
#define StepWait         W16(0x0747)
#define StepTurn         W16(0x0749)            /* for turn_yspeed() */
#define StepHeight       W16(0x074B)
#define StunTime         W16(0x074D)            /* frames in which the ground shakes: a Kong who stands on it falls */
#define TntBarrel        W16(0x074F)            /* object, 0 = none */
#define PiecesWait       W16(0x0751)            /* what flies off a beaten one: frames until the next piece */
#define PiecesList       W16(0x0753)            /* bank $B6, 12 bytes each */
#define ApeUpper         W16(0x075B)            /* the tied ape: his second object */
#define ApeRope          W16(0x075D)            /* his rope */
#define Ape              W16(0x075F)            /* his first object */
#define Ape0761          W16(0x0761)
#define ApeHits          W16(0x0763)
enum { FIGHT_OVER = 0x0010, FIGHT_SHOTS_SEEN = 0x0080 /* off: they blink while the captain draws in air */, FIGHT_SHOTS_GO = 0x0100 /* all shots burst */, FIGHT_ROPE_GONE = 0x4000 };

#define HoldingEnemy    W16(0x0AE8)            /* object that the camera follows (area map) */
#define CameraFlags      W16(0x0AB8)
#define CameraSpeedX2      W16(0x0AEC)
#define PaletteEffectWanted      W16(0x0919)            /* the Kongs: bit 0 frozen, bit 1 dizzy (probably); area objects2 */
#define PaletteEffect       W16(0x091B)
#define DizzyTime        W16(0x0925)
#define MapState         W16(0x08FC)            /* bits 0, 1: the ape has been seen being pulled up */
#define GameFlags2       W16(0x08C4)            /* 0004: the captain's words were heard before (kept when the fight is tried again) */
#define PartHeadline     W16(0x06EF)
#define PartsList        W16(0x06F1)
#define BoxLeft(i)       W16(0x09D3 + 8 * (i))  /* i = 0: tested against the Kongs, 2: against things */
#define BoxTop(i)        W16(0x09D5 + 8 * (i))
#define BoxRight(i)      W16(0x09D7 + 8 * (i))
#define BoxBottom(i)     W16(0x09D9 + 8 * (i))

enum { LEVEL_LAST_FIGHT = 0x6B };               /* the captain for the second time: one hit */
enum { TYPE_BALL = 0x0270, TYPE_SHOT = 0x02A0, TYPE_CAPTAIN = 0x0264, TYPE_CAPTAIN_PART = 0x0268, TYPE_TNT = 0x01B8, TYPE_KONG_BARREL = 0x01A8, TYPE_TNT_COMES = 0x017C };
enum { ASK_FREEZE = 0x0B, ASK_FREEZE_AIR = 0x24, ASK_HIT_BY_BOSS = 0x26, ASK_WON = 0x27 };     /* ask_kong_action(): c/player.h, EVENT_... */

/* state bits of the bosses (OBJ_STATE) */
enum { BOSS_CARRIES_ON = 0x0001 /* feels the Kongs even while things are frozen; on touch he throws them off */, BOSS_LOST_IT = 0x0010 /* the Kong let go of the ball */,
       BOSS_OPEN = 0x0100 /* a barrel hurts him now */, BOSS_HURT = 0x0200, BOSS_AWAY = 0x2000 /* cannot be touched */, BOSS_LANDED = 0x4000 };
/* state bits of a shot */
enum { SHOT_LIES = 0x0001 /* and can be picked up */, SHOT_TO_BARREL = 0x0002 /* becomes something to pick up when it stops */, SHOT_ON_GROUND = 0x0004, SHOT_STILL_ROLLS = 0x0008, SHOT_HARMLESS = 0x0010,
       SHOT_KNOCKED = 0x0020 /* falls out of the picture */, SHOT_BOUNCED = 0x0040, SHOT_FLIES = 0x0080 /* no longer hurts anybody when off */, SHOT_THROUGH_WALLS = 0x0100, SHOT_HURTS = 0x0200 };

/* ---- calls ---- */
static inline u16  b6(u32 a)                     { return mem16(0xB60000 + a); }        /* scripts and lists of this bank */
static inline u16  ba(u32 a)                     { return mem16(0xBA0000 + a); }        /* the captain's shots, the ape's way */
static inline void start_new_animation(u16 n)    { cpu.a = n; call(0xB9D09B); }         /* of NewObject */
static inline void animate_other(u16 object, u16 n) { NewObject = object; start_new_animation(n); }
/* both halves of a boss: the one whose routine runs, and his part */
static inline void animate_both(u16 own, u16 parts) { start_animation(own); animate_other(BossPart, parts); }
static inline bool contact_keeps_side(u16 how)   { ASSUME(has_contact_test()); cpu.a = how; return call_carry(0xB6CF65); }        /* kong_contact(), but his OBJ_ATTR stays: he does not turn */
static inline bool touches_thing(u16 mask)       { cpu.a = mask; return call_carry(0xBCFE0A); }       /* the boxes 2 against OBJ_COLLIDES & mask: OtherObject */
static inline void set_palette_number(u16 object, u16 n) { cpu.x = object; cpu.a = n; call(0xBB8C44); }
static inline void call_spawn_large(u16 n)       { cpu.y = n; call(0xBB8443); }          /* spawn() for something that takes two places for sprites */
static inline void clear_fight(void)             { call(0xB4AEAF); }
static inline void make_gun_smoke(void)          { cpu.x = CurObject; original(0xB6C28F, RTS); }      /* NewObject, in front of the gun */
static inline void wind_stops(void)              { original(0xB6C0FF, RTS); }
static inline u16  near_gun(u16 object, u16 distance) { return looks_left(object) ? OBJ_X(object) - distance : OBJ_X(object) + distance; }

/* the script of a boss: OBJ_46 = where it is, OBJ_44 = the present step's routine for each frame, 0 = go on */
#define SCRIPT_AT(o)     OBJ_46(o)
#define STEP(o)          OBJ_44(o)
enum { STEP_NOTHING = 0xB7C7 };                 /* stays for ever */
enum { COMMANDS = 0xB69F, COMMAND_COUNT = 74 }; /* two routines for each command: the first, and the one for each frame */
bool is_step(u16 routine);                      /* the original would jump anywhere: only for ASSUME */
void native_step_thrown_back(void);             /* $B6AF3E, c/bank6a_steps.c */
static inline void run_script(u16 boss)          /* starts the next step, area bank6b */
{
    ASSUME(is_object(boss) && SCRIPT_AT(boss) >= 0x8000 && b6(SCRIPT_AT(boss)) < COMMAND_COUNT);
    cpu.x = boss; original(0xB6D008, RTS);
}
static inline void run_step(u16 boss)            /* this frame of the present step */
{
    ASSUME(is_object(boss) && is_step(STEP(boss)));
    cpu.x = boss; original(0xB60000 | STEP(boss), RTS);
}

/* ---- c/bank6a_club.c ---- */
void contact_puff(void);
void part_follows(void);
void put_at(u16 object, u16 place_of);
void throw_pieces(void);
void look_to_kong(void);
void throw_kong_off(void);

/* ---- c/bank6a_shots.c ---- */
void puff_away(bool mirrored);
bool kong_drops_it(void);
void drop(u16 object);
void put_at_gun(void);
void captain_is_hit(void);

/* ---- c/bank6a_captain.c ---- */
void bring_forward(u16 object);
void make_ape(void);
void smoke_puff(void);
void make_spark(void);
void color_of_new(u16 palette);
bool captain_sinks(void);

/* ---- c/bank6a_steps.c ---- */
bool turn_to_kong_now(void);
#endif
