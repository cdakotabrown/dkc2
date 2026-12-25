/* The way into bank $BE for all its objects: $BEB800-$BEB828. docs/enemy.md "Which types" */
#include "enemy.h"

/* $BEB800: the kernel comes here with A = 2 * the number of the kind in this order (the type's word in the table of types, not OBJ_TYPE):
 *  0 $2EC holder, barrier   2 $2FC switch barrel   4 $2F4 spark        6 $158 car             8 $2F0 driver       A $0BC ghost
 *  C $300 timer             E $15C coin           10 $174 letter      12 $0DC race           14 $310 lights, sign 16 $07C hummer that attacks once
 * 18 $30C racer            1A $0D0 swarm          1C $0D4 mark        1E $088 row maker      20 $084 watcher     22 $31C hummer */
NATIVE(0xBEB800, run_enemy_type, OBJ, 0)
{
    enum { ROUTINES = 0xBEB806, LAST = 0x22, CAR = 6 };
    u16 index = cpu.a;
    ASSUME(index <= LAST && !(index & 1));
    /* as in run_animation(): the original jumps to whatever stands there. The car keeps its flags in this field and has no animation of its own */
    ASSUME(index == CAR || is_animation_routine(OBJ_ANIM_ROUTINE(this_object())));
    cpu.db = 0xBE;
    cpu.x = index;
    original(0xBE0000 | rom16(ROUTINES + index), OBJ);
}
