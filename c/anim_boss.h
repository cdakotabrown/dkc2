/* The two bosses of bank $BA. The other bosses are in bank $B6 (areas bank6a, bank6b), and so are the routines that all share. docs/anim.md */
#ifndef ANIM_BOSS_H
#define ANIM_BOSS_H
#include "anim.h"

/* ---- memory of a fight. The same words are used by Cranky and the others ($0650-$06A5, area shop) ---- */
#define Scratch650     W16(0x0650)
#define BossLives      W16(0x0652)
#define Boss           W16(0x0654)              /* object */
#define BossPart       W16(0x0656)              /* its second object, 0 = none (any more) */
#define TextFlags      W16(0x06A1)
#define WayFlags       W16(0x06A3)
#define TalkFlags      W16(0x06A5)
enum { NO_SHIELDS = 0x1000 };                   /* TalkFlags, in the fight against the wasp */
#define HumsWasp16     W16(0x19AA)

static inline bool is_boss(u16 object) { return is_object(object); }
static inline u16  boss(void)          { ASSUME(is_object(Boss)); return Boss; }
/* does a Kong touch the boxes loaded last? As kong_contact(), but OBJ_ATTR of the object being run stays */
static inline bool boss_touches(u16 how) { ASSUME(has_contact_test()); cpu.a = how; return call_carry(0xB6CF65); }
/* struck: it flies back, away from the Kong, by the list of ways $B6CE3B-$B6CEA6; `step`: the routine of area bank6 that does it */
static inline void boss_is_thrown_back(u16 self, u16 step)
{
    OBJ_XSPEED(self) = 0xCE3B;
    OBJ_22(self) = 0xCEA7;
    OBJ_YSPEED(self) = OBJ_XTARGET(self) = 1;
    OBJ_28(self) = OBJ_X(self) >= OBJ_X(active_kong()) ? 1 : 0xFFFF;
    OBJ_44(self) = step;
}
void boss_next_steps(void);                     /* c/anim_wasp.c */

/* ---- c/anim_ghost.c ---- */
void ghost_bird(void);
void ghost_bird_body(void);
void ghost_feather(void);
#endif
