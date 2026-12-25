/* The fields of a car (type $158), for c/enemy_car.c and c/enemy_race.c. docs/enemy.md "The car" */
#ifndef ENEMY_CAR_H
#define ENEMY_CAR_H
#include "enemy.h"

/* the car's own fields; the names of c/object.h that do not fit it are not used in these files */
#define GROUND_Y(o)      OBJ_0C(o)              /* y of the ground under it */
#define HEIGHT(o)        OBJ_GROUND_BELOW(o)    /* above it; $8090 = there is none */
#define SLOWEST(o)       OBJ_22(o)              /* its speed is kept between these two */
#define FASTEST(o)       OBJ_28(o)
#define SPEED(o)         OBJ_YTARGET(o)            /* the speed it wants to have ... */
#define SPEED_WANTED(o)  OBJ_XTARGET(o)         /* ... with slopes and pushes in it */
#define PUSH(o)          OBJ_XPUSH(o)           /* added for a time */
#define PUSH_TIME(o)     OBJ_4E(o)              /* high byte: frames; low byte: then it gets weaker by this in each frame */
#define TILT(o)          OBJ_ANIMATION(o)       /* 0-18: picture shown, 9 = level; bit 15 = none yet */
#define TILT_WANTED(o)   OBJ_ANIM_FLAGS(o)
#define TILT_TIME(o)     OBJ_ANIM_SPEED(o)
#define BOARD_X(o)       OBJ_ANIM_TIME(o)       /* where the car was when the first Kong got in or out */
#define BOARD_Y(o)       OBJ_ANIM_SCRIPT(o)
#define CAR_FLAGS(o)     OBJ_ANIM_ROUTINE(o)    /* CAR_... */
#define DRIVER(o)        OBJ_42(o)              /* the active Kong, or the opponent's driver. 0 = nobody; bit 15: jumped out */
#define PASSENGER(o)     OBJ_44(o)
#define SPARK_1(o)       OBJ_46(o)              /* the sparks it has */
#define SPARK_2(o)       OBJ_48(o)
#define NEXT_X(o)        OBJ_4A(o)              /* where it will be in the next frame; OBJ_X, OBJ_Y are the place shown now */
#define NEXT_Y(o)        OBJ_4C(o)
#define EXTRA(o)         OBJ_50(o)              /* added to the speed in this frame */
#define GROUND_AHEAD(o)  OBJ_MOVEMENT(o)
#define SCRIPT(o)        OBJ_PARAMETER(o)       /* address of the next entry in the list of the track */
#define LEVEL_Y(o)       OBJ_VISIBLE(o)         /* its y while it still had ground: falling from there makes it faster, climbing slower */

enum { CAR_PUSHED = 0x8000, CAR_WITH_TWO = 0x4000, CAR_HELD = 0x2000, CAR_LEAVES = 0x1000, CAR_IS_LATE = 0x0800, CAR_JUMP = 0x0400, CAR_THROWN = 0x0200, CAR_CANNOT_JUMP = 0x0C00, CAR_LIGHT = 0x0020 };
enum { LEVEL_TILT = 9, NOT_IN_AIR = 0x01, TOUCHED_NOW_OR_BEFORE = 0x0101, NO_GROUND = 0x8090 };
enum { ACTION_IN_CAR = 0x15, ACTION_OUT_OF_CAR = 0x16, ACTION_CAR_LOST = 0x29 };
enum { CAR_WAITS_FOR_START = 0, CAR_CAN_BE_LEFT = 1, CAR_OF_RACE = 2, CAR_FOR_TWO = 3, CAR_OF_OPPONENT = 4, CAR_STANDS_STILL = 5 };
#endif
