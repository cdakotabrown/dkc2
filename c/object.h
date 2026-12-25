/* The game's things: 24 blocks of $5E bytes in bank 0, $0DE2-$16B1. The first two are the Kongs. Owner: area objects. docs/objects.md
 * One is run at a time: its address is in CurObject ($64). Its type picks the routine from the table at $B38348.
 * Positions: 24 bits, 1/256 pixel. Speeds: 1/256 pixel per frame, + is right and down. */
#ifndef OBJECT_H
#define OBJECT_H
#include "game.h"

enum { OBJECT_SIZE = 0x5E, OBJECTS_FIRST = 0x0DE2, THINGS_FIRST = 0x0E9E /* after the two Kongs */, OBJECTS_END = 0x16B2 };

/* ---- fields: OBJ_...(address of the object) ---- */
#define OBJ_TYPE(o)         W16((o) + 0x00)   /* 0 = free; byte offset (n * 4) into the table at $B38348 */
#define OBJ_LAYER(o)        W16((o) + 0x02)   /* order in which the pictures are drawn; larger is nearer: $C4, $C8, $D8, $EC, $F4, $F8 (probably) */
#define OBJ_X_FRACTION(o)   W16((o) + 0x04)   /* the high byte is the fraction of X */
#define OBJ_X_FINE(o)       W16((o) + 0x05)   /* fraction and low byte of X: what a speed is added to */
#define OBJ_X(o)            W16((o) + 0x06)   /* pixels in the level */
#define OBJ_Y_FRACTION(o)   W16((o) + 0x08)
#define OBJ_Y_FINE(o)       W16((o) + 0x09)
#define OBJ_Y(o)            W16((o) + 0x0A)   /* of the feet (probably) */
#define OBJ_0C(o)           W16((o) + 0x0C)   /* own use of each type */
#define OBJ_GROUND_BELOW(o) W16((o) + 0x0E)   /* distance to the ground, 0 = stands on it; own use of types that do not touch the map */
#define OBJ_GROUND(o)       W16((o) + 0x10)   /* kind of ground: bits 0-2 slope, bit 8 a pit or water that destroys things (probably), bit 15 direction of the slope */
#define OBJ_ATTR(o)         W16((o) + 0x12)   /* as in OAM: $8000/$4000 flips, $3000 priority, $0E00 palette, $01FF first tile */
#define OBJ_FRAME_SHOWN(o)  W16((o) + 0x16)   /* picture that is in VRAM; 0 = send it again */
#define OBJ_FRAME(o)        W16((o) + 0x1A)   /* picture wanted: offset (n * 4) into the table of pictures; also picks the hit box ($BCB600) */
#define OBJ_VISIBLE(o)      W16((o) + 0x1C)   /* $C000 = not drawn, $4000 toggled = blinks, $8000 = place is on the screen, not in the level; own use of some types */
#define OBJ_CONTACT(o)      W16((o) + 0x1E)   /* what the last move ran into; low byte now, high byte the frame before: 1 = ground, 2 = wall, $10 = slope or platform (probably) */
#define OBJ_XSPEED(o)       W16((o) + 0x20)
#define OBJ_22(o)           W16((o) + 0x22)   /* own use */
#define OBJ_YSPEED(o)       W16((o) + 0x24)
#define OBJ_XTARGET(o)      W16((o) + 0x26)   /* speed that OBJ_XSPEED goes to */
#define OBJ_28(o)           W16((o) + 0x28)   /* own use */
#define OBJ_YTARGET(o)      W16((o) + 0x2A)   /* speed that OBJ_YSPEED goes to */
#define OBJ_XPUSH(o)        W16((o) + 0x2C)   /* added to the target: wind, slopes */
#define OBJ_STATE(o)        W16((o) + 0x2E)   /* low byte: state; high byte: step in it; bit 7 of the low byte: general states ($B3D249) */
#define OBJ_STEP(o)         W16((o) + 0x2F)   /* the step, when it is counted up or down with a 16-bit instruction */
#define OBJ_COLLIDES(o)     W16((o) + 0x30)   /* what may touch it: an ability is met when (mask of the other & this) is not 0. 0 = nothing */
#define OBJ_MESSAGE(o)      W16((o) + 0x32)   /* what happened to it, set by others, taken and cleared by its routine: MSG_... or a weapon's bits */
#define OBJ_SENDER(o)       W16((o) + 0x34)   /* who hit it: address - $0D84, bit 14 = from which side */
#define OBJ_ANIMATION(o)    W16((o) + 0x36)   /* number, index into $F90000 */
#define OBJ_ANIM_TIME(o)    W16((o) + 0x38)   /* until the next picture, 1/256 frame */
#define OBJ_ANIM_SPEED(o)   W16((o) + 0x3A)   /* $100 = normal */
#define OBJ_ANIM_SCRIPT(o)  W16((o) + 0x3C)   /* where it goes on, bank $F9 */
#define OBJ_ANIM_ROUTINE(o) W16((o) + 0x3E)   /* bank $B9, called in each frame; 0 = none */
#define OBJ_ANIM_FLAGS(o)   W16((o) + 0x40)   /* of the animation, for the Kongs what they do: $E000 kind of attack, $1800 ... */
#define OBJ_42(o)           W16((o) + 0x42)   /* $42-$50: own use of each type and of the movement programs */
#define OBJ_44(o)           W16((o) + 0x44)
#define OBJ_46(o)           W16((o) + 0x46)
#define OBJ_48(o)           W16((o) + 0x48)
#define OBJ_4A(o)           W16((o) + 0x4A)
#define OBJ_4C(o)           W16((o) + 0x4C)
#define OBJ_4E(o)           W16((o) + 0x4E)
#define OBJ_50(o)           W16((o) + 0x50)
#define OBJ_MOVEMENT(o)     W16((o) + 0x52)   /* low byte: movement program ($BEF051); high byte: its step */
#define OBJ_MOVEMENT_STEP(o) W8((o) + 0x53)
#define OBJ_CONSTANTS(o)    W16((o) + 0x54)   /* bank $FF: the numbers of this kind, CONST_... */
#define OBJ_PLACE(o)        W16((o) + 0x56)   /* 1 + index in the level's list ($7E7A12), so that it can come back; 0 = made in play */
#define OBJ_RANGE(o)        W16((o) + 0x58)   /* bits 0-3: how far off the screen it is given up; $1F00: does not come back while set (probably) */
#define OBJ_AWAY_TIME(o)    W16((o) + 0x5A)   /* high byte: frames until it is given up when away */
#define OBJ_PARAMETER(o)    W16((o) + 0x5C)   /* from the level's list, or own use */

enum { ATTR_FLIP_Y = 0x8000, ATTR_FLIP_X = 0x4000 /* looks left */, ATTR_PRIORITY = 0x3000, ATTR_PALETTE = 0x0E00 };
enum { HIDDEN = 0xC000 };

/* what a carried thing is told */
enum { MSG_CARRY = 1, MSG_CARRY_2 = 2, MSG_THROW = 4, MSG_DROP = 5, MSG_THROW_2 = 6, MSG_BREAK = 0x200 };

/* the object being run: the loop ($B38007) goes through the 24 blocks and puts each address there */
static inline bool is_object(u16 a) { return a >= OBJECTS_FIRST && a < OBJECTS_END && (a - OBJECTS_FIRST) % OBJECT_SIZE == 0; }
static inline u16 this_object(void) { ASSUME(is_object(CurObject)); return CurObject; }
/* an object that another one remembers: its field was set from an address like this, or is still 0 */
static inline u16 other_object(u16 a) { ASSUME(a == 0 || is_object(a)); return a; }
/* the Kongs change places, but they are always the first two ($80883B) */
static inline u16 active_kong(void) { ASSUME(ActiveKong == OBJECTS_FIRST || ActiveKong == OBJECTS_FIRST + OBJECT_SIZE); return ActiveKong; }
static inline u16 other_kong(void)  { ASSUME(OtherKong == OBJECTS_FIRST || OtherKong == OBJECTS_FIRST + OBJECT_SIZE); return OtherKong; }

/* ---- the numbers of a kind: rom16(0xFF0000 | OBJ_CONSTANTS + CONST_...) = constant(CONST_...) ---- */
#define Constants        W16(0x008E)          /* 24-bit pointer of the object being run, set by its routine */
#define ConstantsBank    W16(0x0090)
enum { CONST_GRAVITY = 0, CONST_FALL_MAX = 2, CONST_TURN = 4 /* how fast speeds go to their target: index into $B8D059 */, CONST_SPEED = 6,
       CONST_CONTACT = 8 /* what beats it and how it hurts: see kong_contact() */, CONST_BEATEN_ANIM = 10, CONST_BEATEN_STATE = 12, CONST_HURT_ANIM = 14, CONST_HURT_STATE = 16,
       CONST_BOUNCE_ANIM = 18, CONST_BOUNCE_STATE = 20 };
static inline u16 constant(int which) { return mem16(((u32)(ConstantsBank & 0xFF) << 16 | Constants) + which); }

#define PlayerState      W16(0x0066)          /* of the Kong whose routine runs */
#define NewObject        W16(0x0068)          /* the one just made */
#define OtherObject      W16(0x006A)          /* who touched, found by the last contact test */
#define Animal           W16(0x006C)          /* the animal that is ridden: object, 0 = none */
#define AnimalType       W16(0x006E)          /* ... its type, $190-$1A0 */
#endif
