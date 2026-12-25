#ifndef MAP_H
#define MAP_H
#include "game.h"
#include "object.h"
/* $B5C2DB-$B5FFFF, docs/map.md: how high the ground is (map_terrain.c), the frames of the world maps and of the island (map_screen.c),
 * the camera of a level (map_camera.c), bananas (map_bananas.c). */

/* ---- ground ----
 * Heights count upwards: height = $6300 - y of the level. So "higher" is larger, and no ground at all is NO_GROUND, which is negative. */
#define PointX           W16(0x0032)   /* the place that is asked for: pixels in the map (level x - $100) */
#define PointY           W16(0x0034)   /* ... y in the level */
#define AskingObject     W16(0x0062)   /* X of the caller, given back at the end */
#define GroundX          W16(0x00A2)   /* x in the block, 0-31, mirrored if the block or the shape is */
#define GroundRow        W16(0x00A4)   /* height of the block's lower edge, - $6200 */
#define PointBlockX      W16(0x00A6)   /* x in the block, 0-31 */
#define GroundWord       W16(0x00A8)   /* the word of the map */
#define GroundShape      W16(0x00AA)   /* address of the shape's routine */
#define GroundKind       W16(0x00AC)   /* TileHere in area player: what was found, GROUND_... */
#define GroundKindFirst  W16(0x00AE)   /* TileBelow: the same for the block at the place itself, before looking further down */
enum { NO_GROUND = 0xFFC0 };
enum {
    GROUND_STEEPNESS = 0x001F,         /* 0 flat - 6 */
    GROUND_MIRRORED  = 0x8000,         /* goes down to the right */
    GROUND_DEEP      = 0x0100,         /* rising floor or its like: hurts, or lets fall through (OBJ_GROUND bit 8) */
    GROUND_STICKY    = 0x0200,         /* honey */
    GROUND_ROPE_END  = 0x0400,
    GROUND_ROPE_ACROSS = 0x0800,       /* a rope one hangs on, probably */
    GROUND_ROPE      = 0x1000,         /* upright: rope, mast */
    GROUND_PLATFORM  = 0x2000,         /* GROUND_OPEN_BELOW and flat */
    GROUND_OPEN_BELOW = 0x4000,        /* one can jump through it from below */
};
u16 ground_height(u16 object);         /* where the object is: the routine for the level's map format, TerrainRoutine */
u16 ground_below(u16 x, u16 y, u16 object);     /* x, y in the level */

/* ---- camera ---- */
void set_up_camera(void);              /* a level begins */
void update_camera(void);              /* each frame of a level */
void camera_normal(void);              /* the camera set for the Kong on foot, or on an animal */
void shake_sideways(u16 strength, bool negative);       /* 1/256 pixel per frame, halved every 4 frames */
void shake_up_down(u16 strength, bool negative);

/* ---- bananas ---- */
void place_bananas(void);              /* a level begins */
void update_bananas(void);             /* each frame: drawn, taken, on their way to the counter */
void banana_from_object(u16 shift);    /* CurObject gives one: it only flies to the counter */
#endif
