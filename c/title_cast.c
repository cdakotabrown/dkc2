/* The credits' objects, $80FA11-$80FA7B: the two types of those who walk past. docs/title.md, "Credits". Set-up and names: title_credits.c */
#include "anim.h"

#define HumsWasp         W16(0x19AA)    /* things that hum count themselves here in each frame (area objects) */

/* The animation of the object being run. The result is what the original's routine ($B9D100) leaves in X: the object, but not behind every command of a
 * script. Seen with invented values: $1654 when animation $231 had gone on to $230. The walker then looks at the wrong place for its animation's number
 * and does not hum in that frame. anim.h's animate() does not give X. */
static u16 animate_and_x(void) { original(0xB9D100, RTL); return cpu.x; }

/* $80FA11 (type through $B38906): one who walks past, a pixel in each frame. With the picture $14C4 its animation does not run. Wasps hum. */
static void cast_walker(void)
{
    enum { PICTURE_STILL = 0x14C4 };
    u16 self = this_object();
    OBJ_X(self)++;
    if (OBJ_FRAME(self) != PICTURE_STILL) {
        u16 animation = mem16((u16)(animate_and_x() + 0x36));
        if (animation == 0x0196 || animation == 0x0230 || animation == 0x019A) HumsWasp++;
    }
    remove_if_away();
}
NATIVE(0x80FA11, cast_walker, OBJ, 0) { cast_walker(); }

/* $80FA40 (type through $B3890A): one whose animation comes from a list in bank $BA: OBJ_44 points into it, and each of these objects takes the next entry.
 * $63 = go on at the address behind it (never seen running). */
static void cast_walker_from_list(void)
{
    enum { LIST_BANK = 0xBA0000, GO_TO = 0x0063 };
    u16 self = this_object();
    OBJ_X(self)++;
    if (OBJ_42(self) == 0) {
        OBJ_42(self)++;
        u16 at = OBJ_44(self);
        u16 animation = mem16(LIST_BANK | at);
        if (animation == GO_TO) {
            at = mem16((LIST_BANK | at) + 2);
            OBJ_44(self) = at;
            animation = mem16(LIST_BANK | at);
        }
        OBJ_44(self) = at + 2;
        begin_animation(animation);
    }
    animate();
    remove_if_away();
}
NATIVE(0x80FA40, cast_walker_from_list, OBJ, 0) { cast_walker_from_list(); }
