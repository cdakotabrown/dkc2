/* The second ending, $80A4A1-$80A5C2: the island blows up, light comes out of it, it sinks, and a ship sails away. docs/title.md
 * Six kinds of things, all from the list of objects, but run by the screen itself and not by the object system. */
#include "title.h"
#include "object.h"
#include "sound.h"

enum { LIGHT = 0x0D84, ISLAND = 0x0DE2, ISLAND_TOP = 0x0E40, HAIR = 0x0E9E, SHIP = 0x0EFC };
enum { PICTURE_LIGHT = 0x3524, PICTURE_LIGHT_END = 0x3538, PICTURE_HAIR = 0x3538, PICTURE_SHIP = 0x3558 };

/* the 25 blocks of objects: this screen uses the one before the Kongs, too */
static bool is_block(u16 o) { return o >= LIGHT && o < OBJECTS_END && (o - LIGHT) % OBJECT_SIZE == 0; }

/* $80A4A1: a free block for another explosion. The search would only end when it is back at the first block, not at the last one: with all 25 in use it
 * would run through the rest of the memory. Never more than 9 are: five things and four explosions. */
static u16 find_free_block(void)
{
    u16 o = LIGHT;
    while (OBJ_TYPE(o)) { o += OBJECT_SIZE; ASSUME(o < OBJECTS_END); }
    return o;
}
NATIVE(0x80A4A1, find_free_block, RTS, X | Z) { cpu.x = find_free_block(); cpu.z = 1; }

/* $80A4B7: the ship. From frame $120 on 1 pixel to the right in 16 frames, later in 32; from $3E0 on it also gets smaller and goes up, and in the end
 * everything but the Kongs is taken away.
 * Bug of the original: PlayEffect does not keep X. In the one frame with a sound the step to the right goes to the word at (number of the last message to the
 * sound CPU) + 6 instead, somewhere in $06-$105, and the ship stays 1 pixel behind. */
static void move_ship(u16 ship)
{
    if (FrameCounter == 0x340) { play_effect(0x0675); play_effect(0x0776); ship = ApuHandshake; }

    s16 sailing = FrameCounter - 0x120;
    if (sailing >= 0 && !(sailing & (sailing < 0x2E0 ? 15 : 31))) OBJ_X(ship)++;

    s16 leaving = FrameCounter - 0x3E0;
    if (leaving < 0) return;
    if (leaving / 4 >= 0x48) {
        OBJ_TYPE(LIGHT) = OBJ_TYPE(ISLAND) = OBJ_TYPE(ISLAND_TOP) = OBJ_TYPE(SHIP) = 0;
        OBJ_FRAME(ship) = 0;
    } else {
        OBJ_FRAME(ship) = PICTURE_SHIP + (leaving / 4 & ~3);     /* 18 pictures, 16 frames each */
    }
    if (!(FrameCounter & 63)) OBJ_Y(ship)--;
}
NATIVE(0x80A4B7, move_ship, RTS, 0) { ASSUME(is_block(cpu.x)); move_ship(cpu.x); }

/* $80A518: Dixie's hair in the wind, 8 pictures */
static void move_hair(u16 hair) { OBJ_FRAME(hair) = PICTURE_HAIR + (FrameCounter & 0x1C); }
NATIVE(0x80A518, move_hair, RTS, 0) { ASSUME(is_block(cpu.x)); move_hair(cpu.x); }

/* $80A545: the light, and the island below it, which is the block behind it. Both sink by 1 pixel in 16 frames. The deeper they are, the more often the light goes out. */
static void move_light(u16 light)
{
    u16 before = Tmp32 = OBJ_FRAME(light);
    if (FrameCounter < 0xC0) return;
    if (FrameCounter == 0xC0) OBJ_TYPE(ISLAND_TOP) = 0;

    if (!(FrameCounter & 3)) {                          /* five pictures; the first time from the start */
        u16 next = OBJ_FRAME(light) ? OBJ_FRAME(light) + 4 : PICTURE_LIGHT;
        OBJ_FRAME(light) = next == PICTURE_LIGHT_END ? PICTURE_LIGHT : next;
    }
    if (!(FrameCounter & 15)) { OBJ_Y(light)++; OBJ_Y(light + OBJECT_SIZE)++; }

    if ((u16)(OBJ_Y(light) + (title_random() & 15)) >= 0x58) {
        OBJ_FRAME(light) = 0;
        if (before) { play_effect(0x0700); play_effect(0x0400); }                   /* both voices are silent */
    } else if (OBJ_Y(light) >= 0x32 && before == 0) {
        play_effect(0x0773); play_effect(0x0474);
    }
}
NATIVE(0x80A545, move_light, RTS, 0) { ASSUME(is_block(cpu.x) && cpu.x + OBJECT_SIZE < OBJECTS_END); move_light(cpu.x); }     /* always LIGHT */

/* ---- never called (docs/title.md, "Never used") ------------------------------------------------------------------- */

/* $80A524: a block's picture goes on by one every fourth frame and is off behind $1714, the explosions' last one. The island's top ($3520) is left alone.
 * Probably how the explosions ran before they became objects of type 1 with an animation. */
static void unused_animate(u16 block)
{
    enum { ISLAND_TOP_PICTURE = 0x3520, EXPLOSION_END = 0x1718 };
    u16 picture = OBJ_FRAME(block);
    if (picture == 0 || picture == ISLAND_TOP_PICTURE || (FrameCounter & 3)) return;
    picture += 4;
    OBJ_FRAME(block) = picture == EXPLOSION_END ? 0 : picture;
}
NATIVE(0x80A524, unused_animate, RTS, 0) { ASSUME(is_block(cpu.x)); unused_animate(cpu.x); }

/* $80A5C3: a block moves down by its speed, which counts 1/1024 pixel here (64 times the 1/65536 of the place). Nothing in this screen has a speed. */
static void unused_fall(u16 block)
{
    s32 step = (s32)(s16)OBJ_YSPEED(block) * 64;
    u32 y = (OBJ_Y_FRACTION(block) | (u32)OBJ_Y(block) << 16) + (u32)step;
    OBJ_Y_FRACTION(block) = y;
    OBJ_Y(block) = y >> 16;
    Tmp32 = OBJ_YSPEED(block); W16(0x54) = (u32)step >> 16;                         /* scratch */
}
NATIVE(0x80A5C3, unused_fall, RTS, 0) { ASSUME(is_block(cpu.x)); unused_fall(cpu.x); }
