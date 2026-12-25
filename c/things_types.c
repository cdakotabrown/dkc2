/* The way to the types from $304 on: $B3D91D. docs/things.md, "Types" */
#include "things.h"

/* $B3D91D: the type's routine in $B38000 has loaded A = twice the number in this order:
 *  0 $304 seal          2 $0C4 air upwards    4 $0C0 wind to the side    6 $138 clock of a bonus room    8 $124 wall with a way out    A $094 way out
 *  C $070 (docs/things.md, Bugs)             E $154 barrel with stars   10 $13C metal cannon            12 $120 sign on a barrel      14 $140 barrel that shoots */
NATIVE(0xB3D91D, type_by_number, OBJ, 0)
{
    enum { ROUTINES = 0xB3D923, LAST = 0x14 };
    u16 index = cpu.a;
    ASSUME(index <= LAST && !(index & 1));
    ASSUME(index != 0x0C);                      /* that one is no type's routine: it ends with rtl and would return to whatever is on the stack (docs/things.md, Bugs) */
    cpu.db = 0xB3;
    cpu.x = index;
    original(0xB30000 | rom16(ROUTINES + index), OBJ);
}
