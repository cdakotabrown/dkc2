/* Collision boxes: the rectangle of each picture, and who touches whom. $BCFA78-$BCFF70. docs/loader.md
 * The tables before it: $BC8000 addresses of the pictures (24 bits, 4 bytes each), $BCB600 address of the box of each picture, $BCFA00 boxes by number. */
#include "loader.h"

typedef struct { u16 left, top, right, bottom; } __attribute__((packed, may_alias)) Box;     /* in the level, borders included; right = 0: there is none */
#define BOX(a)           (*(Box *)&W16(a))
/* Three boxes stand together: +$00 the first (the body), +$08 the second (what it does harm with, probably), +$10 the smallest around both */
enum { KONG = 0x09A3, OTHER = 0x09BB, THIS = 0x09D3, RIDDEN = 0x09EB /* one box only: the animal's */, SECOND = 0x08, BOTH = 0x10 };
#define Hits             W16(0x09F5)        /* what touched: HIT_... */
enum { HIT_SECOND = 1, HIT_BY_SECOND = 2, HIT_BODY = 4, HIT_ANIMAL_BY_SECOND = 0x200, HIT_ANIMAL = 0x400 };
#define TestRoutine      W16(0x09F9)        /* 24-bit address: $BCFCB5 the active Kong only, $BCFCA5 the other one first */
#define CarriedObject    W16(0x0D5E)
#define Mask             W16(0x00EB)        /* what the tester is looking for: bits of OBJ_COLLIDES */
#define REGION           BOX(0x00D9)        /* rectangle that is searched */
#define FOUND            BOX(0x00E1)        /* box of the object found */

static Box rom_box(u16 record)              /* x, y, width, height, from the object's place */
{
    ASSUME(record >= 0x8000);
    u32 r = 0xBC0000 + record;
    return (Box){ rom16(r), rom16(r + 2), rom16(r + 4), rom16(r + 6) };
}

/* $BCFC59: the box of the record at the object's place, turned like its picture */
static void place_box(u16 o, u16 record, u16 to)
{
    Box r = rom_box(record), b;
    if (OBJ_ATTR(o) & ATTR_FLIP_X) { b.right = OBJ_X(o) - r.left; b.left = b.right - r.right; }
    else                           { b.left = OBJ_X(o) + r.left; b.right = b.left + r.right; }
    if (OBJ_ATTR(o) & ATTR_FLIP_Y) { b.bottom = OBJ_Y(o) - r.top; b.top = b.bottom - r.bottom; }
    else                           { b.top = OBJ_Y(o) + r.top; b.bottom = b.top + r.bottom; }
    BOX(to) = b;
}
static u16 picture_record(u16 o) { ASSUME(OBJ_FRAME(o) < 0x3600);  /* 3456 pictures, 4 a picture */ return rom16(0xBCB600 + OBJ_FRAME(o) / 2); }

/* $BCFC4D: by the picture. The record's address, or `to` if there is no picture */
static u16 picture_box(u16 o, u16 to)
{
    if (OBJ_FRAME(o) == 0) { BOX(to).right = 0; return to; }
    u16 record = picture_record(o);
    place_box(o, record, to);
    return record;
}
/* $BCFC40: one of the 15 boxes at $BCFA00 */
static void numbered_box(u16 number, u16 o, u16 to) { ASSUME(number < 15); place_box(o, 0xFA00 + number * 8, to); }

static Box around(Box a, Box b)
{
    return (Box){ a.left < b.left ? a.left : b.left, a.top < b.top ? a.top : b.top, a.right > b.right ? a.right : b.right, a.bottom > b.bottom ? a.bottom : b.bottom };
}
/* $BCFBEE */
static void join_boxes(u16 at)
{
    Box first = BOX(at), second = BOX(at + SECOND);
    BOX(at + BOTH) = second.right == 0 ? first : first.right == 0 ? second : around(first, second);
}

/* ---- setting them ------------------------------------------------------------------------------------------------ */

/* $BCFA78: no Kong has a box; to be called at the start of a frame */
void clear_kong_boxes(void)
{
    static const u16 boxes[] = { KONG, KONG + SECOND, KONG + BOTH, OTHER, OTHER + SECOND, OTHER + BOTH, RIDDEN };
    for (int i = 0; i < 7; i++) BOX(boxes[i]).right = 0;
    TestRoutine = 0xFCB5;
    W16(0x09FA) = 0xBCFC;
}
NATIVE(0xBCFA78, clear_kong_boxes, RTL, 0) { clear_kong_boxes(); }

/* $BCFA9A: a second box by number for the Kong being run */
void set_kong_second_box(u16 number)
{
    u16 o = CurObject, to = KONG + SECOND;
    if (o != ActiveKong) {
        TestRoutine = 0xFCA5;
        W16(0x09FA) = 0xBCFC;
        W16(0x0D38) = 2;
        to = OTHER + SECOND;
    }
    numbered_box(number, o, to);
    BOX(to + SECOND) = BOX(to);
}
NATIVE(0xBCFA9A, set_kong_second_box, RTL, A)
{
    ASSUME(is_object(CurObject));
    set_kong_second_box(cpu.a);
    cpu.a = BOX(CurObject == ActiveKong ? KONG + SECOND : OTHER + SECOND).top;      /* what was copied last */
}

/* $BCFAEA: the active Kong's box by its picture, and that of the thing it carries or the animal it rides.
 * The original tests the box that is there against whatever is in A (`bit` without a load before it; probably meant: is there one) */
void set_kong_box(u16 a)
{
    if (CurObject != ActiveKong) return;
    picture_box(CurObject, BOX(KONG).right & a ? KONG + SECOND : KONG);
    join_boxes(KONG);
    if (CarriedObject != 0) {
        picture_box(CarriedObject, KONG + SECOND);
        join_boxes(KONG);
    } else if (AnimalType != 0 && Animal != 0) picture_box(Animal, RIDDEN);
}
NATIVE(0xBCFAEA, set_kong_box, RTL, 0)
{
    ASSUME(is_object(CurObject) && (CarriedObject == 0 || is_object(CarriedObject)) && (Animal == 0 || is_object(Animal)));
    set_kong_box(cpu.a);
}

/* $BCFB2C: the other Kong's box, by its picture; a Kong that is thrown, probably */
void set_other_kong_box(void)
{
    u16 to = OTHER;
    if (BOX(OTHER).right != 0) { W16(0x0D38) = 2; to = OTHER + SECOND; }
    picture_box(OtherKong, to);
    join_boxes(OTHER);
    TestRoutine = 0xFCA5;
    W16(0x09FA) = 0xBCFC;
}
NATIVE(0xBCFB2C, set_other_kong_box, RTL, 0) { ASSUME(is_object(OtherKong)); set_other_kong_box(); }

/* $BCFB58, $BCFB69: the one box of the object being run, by its picture or by number */
u16 set_box(void)
{
    u16 record = picture_box(CurObject, THIS);
    BOX(THIS + BOTH) = BOX(THIS);
    BOX(THIS + SECOND).right = 0;
    return record;
}
void set_numbered_box(u16 number)
{
    numbered_box(number, CurObject, THIS);
    BOX(THIS + BOTH) = BOX(THIS);
    BOX(THIS + SECOND).right = 0;
}
/* $BCFB7A: a second one; $BCFB8B: another first one, and what there was becomes the second */
void set_second_box(u16 number) { numbered_box(number, CurObject, THIS + SECOND); join_boxes(THIS); }
void add_box(u16 number)
{
    numbered_box(number, CurObject, THIS);
    BOX(THIS + SECOND) = BOX(THIS + BOTH);
    BOX(THIS + BOTH) = around(BOX(THIS + BOTH), BOX(THIS));
}
NATIVE(0xBCFB58, set_box, RTL, A | X | Y) { ASSUME(is_object(CurObject)); cpu.y = set_box(); cpu.x = CurObject; cpu.a = BOX(THIS).top; }
NATIVE(0xBCFB69, set_numbered_box, RTL, 0) { ASSUME(is_object(CurObject)); set_numbered_box(cpu.a); }
NATIVE(0xBCFB7A, set_second_box, RTL, 0) { ASSUME(is_object(CurObject)); set_second_box(cpu.a); }
NATIVE(0xBCFB8B, add_box, RTL, 0) { ASSUME(is_object(CurObject)); add_box(cpu.a); }

/* ---- the object being run against the Kongs ------------------------------------------------------------------------ */

static bool touch(Box a, Box b) { return a.right >= b.left && b.right >= a.left && a.bottom >= b.top && b.bottom >= a.top; }

/* $BCFD61: boxes = KONG or OTHER */
static bool touches_kong(u16 kong, u16 boxes)
{
    Hits = 0;
    if (!(Mask & OBJ_COLLIDES(kong)) || !touch(BOX(boxes + BOTH), BOX(THIS + BOTH))) return false;
    if (BOX(boxes + SECOND).right != 0 && touch(BOX(boxes + SECOND), BOX(THIS))) Hits |= HIT_SECOND;
    if (BOX(THIS + SECOND).right != 0 && touch(BOX(boxes), BOX(THIS + SECOND))) Hits |= HIT_BY_SECOND;
    if (touch(BOX(boxes), BOX(THIS))) Hits |= HIT_BODY;
    return Hits != 0;
}
/* A and Z, too: the callers hand them on. When the boxes do not meet, A is what was compared last */
static u16 last_side(Box kong, Box object)
{
    if (kong.right < object.left) return kong.right;
    if (object.right < kong.left) return object.right;
    if (object.bottom < kong.top) return object.bottom;
    return kong.bottom < object.top ? kong.bottom : Hits;
}
NATIVE(0xBCFD61, touches_kong, RTS, A | X | Y | C | Z)
{
    ASSUME(is_object(cpu.x) && (cpu.y == 0 || cpu.y == OTHER - KONG));
    bool same_kind = Mask & OBJ_COLLIDES(cpu.x);
    cpu.c = touches_kong(cpu.x, KONG + cpu.y);
    cpu.a = same_kind ? last_side(BOX(KONG + cpu.y + BOTH), BOX(THIS + BOTH)) : 0;
    cpu.z = !same_kind || (cpu.c && Hits == 1);
}

/* $BCFCC5: ... the active Kong, if it is not the one just tested, and then the animal. The hits; OtherObject = who */
static u16 touches_active_or_animal(void)
{
    if (Mask == 0) return 0;
    cpu.x = ActiveKong;
    if (OtherObject != ActiveKong) {
        OtherObject = ActiveKong;
        cpu.y = 0;
        if (touches_kong(ActiveKong, KONG)) return Hits;
    }
    Hits = 0;
    if ((Mask & OBJ_COLLIDES(ActiveKong)) && BOX(RIDDEN).right != 0 && touch(BOX(RIDDEN), BOX(THIS + BOTH))) {
        if (BOX(THIS + SECOND).right == 0) Hits |= HIT_ANIMAL;
        else {
            if (touch(BOX(THIS + SECOND), BOX(RIDDEN))) Hits |= HIT_ANIMAL_BY_SECOND;
            /* the original takes top and bottom of the Kong's first box here, not the animal's */
            Box mixed = { BOX(RIDDEN).left, BOX(KONG).top, BOX(RIDDEN).right, BOX(KONG).bottom };
            if (touch(mixed, BOX(THIS))) Hits |= HIT_ANIMAL;
        }
    }
    Mask = 0;
    return Hits;
}
/* Z is that of the last comparison, with 1; without a mask that of the mask */
static void hits_result(u16 mask, u16 hits) { cpu.a = hits; cpu.c = hits != 0; cpu.z = hits == 1 || mask == 0; }
NATIVE(0xBCFCC5, touches_active_or_animal, RTL, A | X | Y | C | Z) { ASSUME(is_object(ActiveKong)); u16 mask = Mask; hits_result(mask, touches_active_or_animal()); }

/* $BCFCB5, $BCFCA5: does the object being run touch a Kong that has one of these bits in OBJ_COLLIDES? */
u16 touches_kongs(u16 mask)
{
    Mask = mask;
    OtherObject = cpu.x = ActiveKong;
    cpu.y = 0;                                          /* X, Y: these are called through a pointer; nobody can say who looks at them */
    if (touches_kong(ActiveKong, KONG)) return Hits;
    return touches_active_or_animal();
}
u16 touches_both_kongs(u16 mask)
{
    Mask = mask;
    OtherObject = cpu.x = OtherKong;
    cpu.y = OTHER - KONG;
    if (touches_kong(OtherKong, OTHER)) return Hits;
    return touches_active_or_animal();
}
NATIVE(0xBCFCB5, touches_kongs, RTL, A | X | Y | C | Z) { ASSUME(is_object(ActiveKong)); u16 mask = cpu.a; hits_result(mask, touches_kongs(mask)); }
NATIVE(0xBCFCA5, touches_both_kongs, RTL, A | X | Y | C | Z) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); u16 mask = cpu.a; hits_result(mask, touches_both_kongs(mask)); }

/* ---- the object being run against all others ------------------------------------------------------------------------ */

/* $BCFE0A: an object (not a Kong) that has one of these bits and whose picture's box touches the object's boxes. From the last one down;
 * OtherObject = it, FOUND = its box. The records are read even for objects without a picture */
bool touches_object(u16 mask, u16 *last, u16 *record)
{
    Mask = mask;
    REGION = BOX(THIS + BOTH);
    for (OtherObject = OBJECTS_END - OBJECT_SIZE; OtherObject != OBJECTS_FIRST + OBJECT_SIZE; OtherObject -= OBJECT_SIZE) {
        u16 o = OtherObject;
        if (o == CurObject) continue;
        *last = o;
        if (OBJ_TYPE(o) == 0 || !(OBJ_COLLIDES(o) & Mask)) continue;
        *record = picture_record(o);
        Box r = rom_box(*record);
        if (OBJ_ATTR(o) & ATTR_FLIP_Y) {
            u16 bottom = OBJ_Y(o) - r.top, top = bottom - r.bottom;
            if (bottom < REGION.top) continue;
            FOUND.bottom = bottom;
            if (top > REGION.bottom) continue;
            FOUND.top = top;
        } else {
            u16 top = OBJ_Y(o) + r.top, bottom = top + r.bottom;
            if (top > REGION.bottom) continue;
            FOUND.top = top;
            if (bottom < REGION.top) continue;
            FOUND.bottom = bottom;
        }
        if (OBJ_ATTR(o) & ATTR_FLIP_X) {
            u16 right = OBJ_X(o) - r.left, left = right - r.right;
            if (right < REGION.left) continue;
            FOUND.right = right;
            if (left > REGION.right) continue;
            FOUND.left = left;
        } else {
            u16 left = OBJ_X(o) + r.left, right = left + r.right;
            if (left > REGION.right) continue;
            FOUND.left = left;
            if (right < REGION.left) continue;
            FOUND.right = right;
        }
        return true;
    }
    return false;
}
NATIVE(0xBCFE0A, touches_object, RTL, A | X | Y | C)
{
    u16 last = cpu.x, record = cpu.y;
    cpu.c = touches_object(cpu.a, &last, &record);
    cpu.x = last;
    cpu.y = record;
    cpu.a = !cpu.c ? OtherObject : OBJ_ATTR(OtherObject) & ATTR_FLIP_X ? FOUND.left : FOUND.right;
}

/* $BCFF38: the next object below OtherObject with one of the bits of Mask whose place (a point) is in REGION. The block before the first object is
 * looked at as well; $BCFF1D: from the last one, in the boxes of the object being run */
bool find_object_in_region(u16 *last)
{
    while (OtherObject >= 0x0D85) {
        u16 o = OtherObject -= OBJECT_SIZE;
        if (o == CurObject) continue;
        *last = o;
        if (OBJ_TYPE(o) == 0 || !(OBJ_COLLIDES(o) & Mask)) continue;
        if (OBJ_Y(o) < REGION.top || OBJ_Y(o) >= REGION.bottom || OBJ_X(o) < REGION.left || (u16)(OBJ_X(o) - 1) >= REGION.right) continue;
        return true;
    }
    return false;
}
bool find_object_in_box(u16 mask, u16 *last)
{
    Mask = mask;
    OtherObject = OBJECTS_END;
    REGION = BOX(THIS + BOTH);
    return find_object_in_region(last);
}
/* A is a result, too: $B3D4AE hands it on to its callers */
static u16 last_compared(bool found) { return found ? OBJ_X(OtherObject) - 1 : OtherObject; }
NATIVE(0xBCFF1D, find_object_in_box, RTL, A | X | C) { u16 x = cpu.x; cpu.c = find_object_in_box(cpu.a, &x); cpu.x = x; cpu.a = last_compared(cpu.c); }
NATIVE(0xBCFF38, find_object_in_region, RTL, A | X | C) { ASSUME(OtherObject <= OBJECTS_END); u16 x = cpu.x; cpu.c = find_object_in_region(&x); cpu.x = x; cpu.a = last_compared(cpu.c); }

/* ---- boxes for others: false = there is none ------------------------------------------------------------------------- */
static bool copy_box(u16 from, u16 to)
{
    if (BOX(from).right == 0) return false;
    BOX(to) = BOX(from);
    return true;
}
/* $BCFEC0, $BCFEC8: of the one who touched, to FOUND */
static bool found_box(u16 which)
{
    if (OtherObject == ActiveKong) return copy_box(KONG + which, 0xE1);
    if (OtherObject == OtherKong) return copy_box(OTHER + which, 0xE1);
    return OtherObject == Animal && copy_box(RIDDEN, 0xE1);
}
bool found_whole_box(void) { return found_box(BOTH); }
bool found_first_box(void) { return found_box(0); }
/* $BCFED8, $BCFEE0: of the object being run, to REGION */
bool own_whole_box(void) { return copy_box(THIS + BOTH, 0xD9); }
bool own_first_box(void) { return copy_box(THIS, 0xD9); }
NATIVE(0xBCFEC0, found_whole_box, RTL, C) { cpu.c = !found_whole_box(); }
NATIVE(0xBCFEC8, found_first_box, RTL, C) { cpu.c = !found_first_box(); }
NATIVE(0xBCFED8, own_whole_box, RTL, Y | C) { cpu.c = !own_whole_box(); cpu.y = THIS + BOTH; }
NATIVE(0xBCFEE0, own_first_box, RTL, C) { cpu.c = !own_first_box(); }
