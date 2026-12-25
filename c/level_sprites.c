/* The sprites of the picture, $B59C00-$B5A94F: from the sorted list of objects to the table for the picture chip, and the tiles they need. docs/level.md
 *
 * A picture (address from the table at $BC8000):
 *   +0 how many sprites of 16 x 16   +1 how many of 8 x 8   +2 their first tile   +3 a second lot of 8 x 8   +4 its first tile   (from the object's own first tile)
 *   only pictures that bring tiles along: +5 tiles to load   +6 where the second part of them goes   +7 low 4 bits: how many that are
 *   then x, y (bytes) for each sprite, then the tiles.
 * The picture's middle is about at x = $80, y = $80 of these bytes. */
#include "game.h"
#include "kernel.h"
#include "object.h"
#include "level.h"

enum { OAM_END = 0x0400, HIDDEN_FROM = 0xF0, HFLIP = 0x4000, VFLIP = 0x8000 };
#define FirstAttr    W16(0x32)                  /* first tile and attributes of the object */
#define NextAttr     W16(0x34)                  /* of the next sprite */
#define PictureHead  0x36                       /* the 8 bytes at the start of a picture; the counts run down to -1 */
#define PictureAt    W16(0x40)
#define HighBitsAt   W16(0x56)                  /* in the table of high bits (x bit 8, size: 2 bits for each sprite) at $0400 */
#define HighMask     W8(0x3E)                   /* the 2 bits of the next sprite there */
typedef struct { u8 number, small, small_tile, small2, small2_tile, tiles, second_at, second_tiles; } Head;

/* the list always holds the same 25 objects, only their order changes: the one before the Kongs and all others */
static u16 listed_object(u16 at)
{
    ASSUME(W16(at) >= OBJECTS_FIRST - OBJECT_SIZE && W16(at) < OBJECTS_END);
    return W16(at);
}

/* The single ones are the same 25: the counters on the screen use COUNTER_SPRITE ($BEC811), $BEC702 takes an object ($097F) and the one its $4A names,
 * draw_late_sprites the ones draw_all_sprites had in its list. An address outside of them could lie in the scratch memory used here. */
static bool is_drawable(u16 object)
{
    enum { COUNTER_SPRITE = OBJECTS_FIRST - OBJECT_SIZE };
    return object == COUNTER_SPRITE || is_object(object);
}

static u32 picture_address(void) { return PictureAt | (u32)W8(0x42) << 16; }

static void find_picture(u16 picture)
{
    ASSUME(picture < 0x8000 && picture % 4 == 0);        /* a place in the table */
    PictureAt = rom16(PICTURES + picture);
    W16(0x42) = rom16(PICTURES + picture + 2);
    W16(0x44) = PictureAt + 1;                  /* a pointer to the y bytes */
    W16(0x46) = W16(0x42);
}

/* the original loads words; of a short head the last one is already the first x */
static u16 load_head(bool brings_tiles)
{
    int size = brings_tiles ? 8 : 6;
    for (int i = 0; i < size; i++) W8(PictureHead + i) = mem8(picture_address() + i);
    ASSUME(W8(0x42) >= 0xC0);                   /* all pictures are in ROM */
    ASSUME(W8(0x36) < 0x80 && W8(0x37) < 0x80 && W8(0x39) < 0x80);      /* there are 128 sprites */
    return brings_tiles ? 8 : 5;
}

/* Is there room for `count` more? No, too, when the last one is taken and none is wanted. */
static bool room_for(u8 count) { return (u8)(OamPos / 4 + count) & 0x80; }

static u16 byte_at(u16 offset, bool mirrored) { return mem8(picture_address() + offset) ^ (mirrored ? 0xFF : 0); }

static u16 draw_large_sprites(u16 at, u16 flips)
{
    u8 number = OamPos / 4;
    HighBitsAt = (HighBitsAt & 0xFF00) | (number / 4 & 0x1F);
    HighMask = 3 << number % 4 * 2;
    for (int n = W8(0x36); n > 0; n--, at += 2) {
        ASSUME(NextAttr < 0xFFE0);              /* not every attribute bit at once: the original's sum would carry over */
        u16 y = byte_at(at + 1, flips & VFLIP) + SpriteY;
        if (y < HIDDEN_FROM) {
            u16 x = byte_at(at, flips & HFLIP) + SpriteX;
            W8(OamPos) = x;
            W8(OamPos + 1) = y - 0x10;
            W16(OamPos + 2) = NextAttr;
            W8(HighBitsAt) |= x >= 0x100 ? HighMask : HighMask & 0xAA;      /* left of the picture, too; the upper bit makes it large */
            if (HighMask & 0x80) { W8(0x56)++; HighMask = 3; }
            else HighMask <<= 2;
            OamPos += 4;
        }
        NextAttr += 2;                          /* the next pair of tiles, or the row after the next one */
        if (NextAttr & 0x10) NextAttr += 0x10;
    }
    W8(0x36) = 0xFF;
    return at;
}

static u16 draw_small_sprites(u16 at, u16 flips, u16 count_at, u8 first_tile)
{
    W8(0x34) = first_tile + W8(0x32);
    for (int n = W8(count_at); n > 0; n--, at += 2, NextAttr++) {
        u16 y = byte_at(at + 1, flips & VFLIP) + SpriteY;
        if (y >= HIDDEN_FROM) continue;
        u16 x = byte_at(at, flips & HFLIP) + SpriteX;
        W8(OamPos) = x;
        W8(OamPos + 1) = y - 0x10;
        W16(OamPos + 2) = NextAttr;
        if (x & 0x100) {
            u16 number = OamPos % 0x200 / 4;
            W8(0x56) = number / 4;
            W8(HighBitsAt) |= 1 << number % 4 * 2;
            W16(0x54) = OamPos;                 /* scratch */
        }
        OamPos += 4;
    }
    W8(count_at) = 0xFF;
    return at;
}

/* $B5A214, $B5A22F, $B5A3B3, $B5A3CE, $B5A567, $B5A582, $B5A718, $B5A733: the original has this eight times, for each of the four mirrorings once for
 * pictures whose tiles are in VRAM for good ("short") and once for those that bring their tiles.
 * One picture at SpriteX, SpriteY. `at` comes back as the place behind the sprites, where the tiles are; false: the table is full.
 * The position is written back to OamPos only now and then, which nobody can see. */
static bool draw_picture(u16 flips, bool brings_tiles, u16 *at)
{
    *at = load_head(brings_tiles);
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= OAM_END && OamPos % 4 == 0 && W8(0x57) == 4);
    if (!room_for(W8(0x36))) return false;
    *at = draw_large_sprites(*at, flips);
    if (!room_for(W8(0x37))) return false;
    if (flips & HFLIP) SpriteX += 8;            /* a small sprite's other side is 8 pixels nearer */
    if (flips & VFLIP) SpriteY += 8;
    *at = draw_small_sprites(*at, flips, 0x37, W8(0x38));
    if (!room_for(W8(0x39))) return false;
    *at = draw_small_sprites(*at, flips, 0x39, W8(0x3A));
    return true;
}

/* ---- tiles ------------------------------------------------------------------------------------------------ */

static bool room_for_upload(void) { return UploadQueueUsed < UploadQueueLimit; }

/* $B59D3E: the tiles of a picture, behind its sprites at offset `at`, in one or two pieces */
static void queue_tiles(u16 at)
{
    ASSUME(UploadQueueUsed < 0xD0);             /* UploadQueueLimit is $54 at most */
    u16 entry = UPLOAD_QUEUE + UploadQueueUsed;
    u16 vram = (FirstAttr & 0x1FF) * 16, size = W8(0x3B) * 32, second_size = (W8(0x3D) & 15) * 32;
    u16 source = PictureAt + at, bank = W16(0x42) | 0xFF00;
    W16(entry) = size;
    W16(entry + 2) = vram;
    W16(entry + 4) = source;
    W16(entry + 6) = bank;
    if (second_size) {
        entry += 8;
        W16(entry) = second_size;
        W16(entry + 2) = vram + W8(0x3C) * 16;
        W16(entry + 4) = source + size;
        W16(entry + 6) = bank;
    }
    UploadQueueUsed = entry + 8 - UPLOAD_QUEUE;
    W16(entry + 8 + 6) = 0;
}
NATIVE(0xB59D3E, queue_tiles, RTS, 0) { queue_tiles(cpu.y); }

/* $B5A919: in vblank. The result is the word that ended the queue, 0; one caller ($80B969) writes it to BG1VOFS. */
u16 send_sprite_tiles(void)
{
    ASSUME(UploadQueueUsed <= 0x80);
    reg16(0x4300, 0x1801);
    for (u16 entry = 0; ; entry += 8) {
        ASSUME(entry < 0x100);
        u16 bank = W16(UPLOAD_QUEUE + entry + 6);
        if (!(bank & 0x8000)) return bank;
        ASSUME((bank & 0xC0) == 0xC0);          /* pictures are in ROM, banks $C0-$FF */
        reg16(0x4304, bank);
        reg16(0x4305, W16(UPLOAD_QUEUE + entry));
        reg16(0x2116, W16(UPLOAD_QUEUE + entry + 2));
        reg16(0x4302, W16(UPLOAD_QUEUE + entry + 4));
        W16(UPLOAD_QUEUE + entry + 6) = 0;
        reg8(0x420B, 1);
    }
}
NATIVE(0xB5A919, send_sprite_tiles, RTL, A) { cpu.a = send_sprite_tiles(); cpu.xf = 0; }

/* $B59C00: the tiles of the current object's picture without drawing it. False: no room in this frame. */
static bool load_current_picture(void)
{
    u16 object = CurObject;
    if (!room_for_upload()) return false;
    OBJ_DRAWN(object) = OBJ_LOADED(object) = OBJ_FRAME(object);
    FirstAttr = OBJ_ATTR(object);
    ASSUME(OBJ_FRAME(object) < 0x8000 && OBJ_FRAME(object) % 4 == 0);
    PictureAt = rom16(PICTURES + OBJ_FRAME(object));
    W16(0x42) = rom16(PICTURES + OBJ_FRAME(object) + 2);
    load_head(true);
    ASSUME(W8(0x36) + W8(0x37) + W8(0x39) < 0x80);
    queue_tiles(8 + 2 * (W8(0x36) + W8(0x37) + W8(0x39)));
    return true;
}
NATIVE(0xB59C00, load_current_picture, RTL, C) { cpu.c = !load_current_picture(); }

/* ---- single objects ---------------------------------------------------------------------------------------- */

/* $B59CCB: one object's picture at SpriteX, SpriteY, never mirrored. Without room for new tiles the one that is loaded is shown once more. */
static void draw_object(u16 object)
{
    ASSUME(is_drawable(object));
    u16 picture = OBJ_FRAME(object), at;
    FirstAttr = NextAttr = OBJ_ATTR(object);
    W8(0x56) = OamPos >> 4 & 0x0F;
    if (!picture) return;
    if (picture < FIRST_LOADED_LATER) {
        OBJ_DRAWN(object) = picture;
        find_picture(picture);
        draw_picture(0, false, &at);
    } else if (picture == OBJ_DRAWN(object)) {
        find_picture(picture);
        draw_picture(0, true, &at);
    } else if (!room_for_upload()) {
        if (!OBJ_LOADED(object)) return;
        find_picture(OBJ_LOADED(object));
        draw_picture(0, true, &at);
    } else {
        OBJ_DRAWN(object) = OBJ_LOADED(object) = picture;
        find_picture(picture);
        draw_picture(0, true, &at);             /* bug of the original: when the table is full, `at` is not the end, and wrong tiles are loaded */
        queue_tiles(at);
    }
}
NATIVE(0xB59CCB, draw_object, RTS, 0) { draw_object(cpu.y); }

/* $B59CAE: at a place in 1/16 pixels */
void draw_sprite_at(u16 object, u16 x16, u16 y16)
{
    SpriteY = y16 / 16 - 0x170;
    SpriteX = x16 / 16 - 0x180;
    draw_object(object);
}
NATIVE(0xB59CAE, draw_sprite_at, RTL, 0) { draw_sprite_at(cpu.y, cpu.x, cpu.a); }

/* $B59C52: the ones that draw_all_sprites has put off, last one first; they are behind all others */
void draw_late_sprites(void)
{
    ASSUME(LateSpritesUsed >= 2 && LateSpritesUsed <= 0x10 && LateSpritesUsed % 2 == 0);        /* the caller has looked: not empty */
    for (u16 i = LateSpritesUsed; i; i -= 2) {
        u16 object = W16(0x0638 + i);
        ASSUME(is_drawable(object));            /* draw_all_sprites has put them there, from its list */
        u16 x = OBJ_X(object) - 0x80, y = OBJ_Y(object) - 0x70;
        if (OBJ_DRAW_MODE(object) & 0x1000) {   /* its place is in the level */
            y = OBJ_Y(object) - CameraY - 0x70;
            SpriteY = y;
            if ((u16)(y + 0x80) >= 0x130) continue;
            x = OBJ_X(object) - CameraX - 0x80;
            SpriteX = x;
            if ((u16)(x + 0xB0) >= 0x160) continue;
        }
        SpriteX = x;
        SpriteY = y;
        draw_object(object);
    }
}
NATIVE(0xB59C52, draw_late_sprites, RTL, 0) { draw_late_sprites(); }

/* ---- the frame's picture ------------------------------------------------------------------------------------ */

/* Where an object is on the screen; false: outside, or not drawn from here. The two borrows are the original's: nearly everything stands one pixel
 * further left than x - camera, and only an object that is shifted to the left ($50 negative) does not. */
static bool place_object(u16 object)
{
    u16 mode = OBJ_DRAW_MODE(object);
    s16 shift_x = 0, shift_y = 0;
    if (mode & 0x8000) {
        if (mode & 0x4000) {
            if (mode & 0x2000 && LateSpritesUsed < 0x10) {
                W16(0x063A + LateSpritesUsed) = object;
                LateSpritesUsed += 2;
            }
            OBJ_DRAWN(object) = OBJ_LOADED(object);
            return false;
        }
        if (!(mode & 0x000F)) {
            SpriteX = OBJ_X(object);
            SpriteY = OBJ_Y(object) - 0x80;
            return true;
        }
        shift_x = (s8)W8(object + 0x50);
        shift_y = (s8)W8(object + 0x51);
    }
    u16 y = OBJ_Y(object) + shift_y - 0x80;
    bool below = y >= CameraY;
    SpriteY = y - CameraY;
    if ((u16)(SpriteY + 0x90 + below) >= 0x130) return false;
    u32 x = OBJ_X(object) + (u16)shift_x;
    bool carry = x > 0xFFFF;
    SpriteX = x - CameraX - !carry;
    return (u16)(SpriteX + 0x30) < 0x160;
}

/* $B5A03C: with the flips of the object's attributes. False: the table is full. */
static bool draw_listed_object(u16 object, u16 picture)
{
    u16 attr = OBJ_ATTR(object), at;
    FirstAttr = NextAttr = attr;
    SpriteX -= attr & HFLIP ? 0x8F : 0x80;
    SpriteY += attr & VFLIP ? 0x01 : 0x10;
    bool brings_tiles = picture >= FIRST_LOADED_LATER - 1;      /* the original has one more here than elsewhere */
    if (!draw_picture(attr, brings_tiles, &at)) return false;
    if (!brings_tiles || !room_for_upload() || OBJ_FRAME(object) == OBJ_LOADED(object)) return true;
    OBJ_LOADED(object) = OBJ_FRAME(object);
    queue_tiles(at);
    W16(0x54) = W8(0x3D) & 15 ? W8(0x3C) * 16 : W8(0x3B) * 32;  /* scratch */
    return true;
}

/* $B59F40: all objects of SPRITE_LIST */
void draw_all_sprites(void)
{
    W8(0x56) = OamPos >> 4 & 0x0F;
    LateSpritesUsed = 0;
    for (W16(0x62) = 0; W16(0x62) < 0x32; W16(0x62) += 2) {
        if (OamPos == OAM_END) {                /* all 128 are in use: the rest of the picture gets darker, to show the makers */
            reg8(0x2100, 7);
            break;
        }
        u16 object = listed_object(SPRITE_LIST + W16(0x62));
        if (!OBJ_TYPE(object)) continue;
        u16 picture = OBJ_FRAME(object);
        if (!room_for_upload() && picture >= FIRST_LOADED_LATER) picture = OBJ_LOADED(object);
        OBJ_DRAWN(object) = picture;
        if (!picture) continue;
        find_picture(picture);
        OBJ_SHOWN_DEPTH(object) = OBJ_DEPTH(object) + W8(0x43);
        if (place_object(object) && !draw_listed_object(object, picture)) break;
    }
    cpu.db = 0x80;
}
NATIVE(0xB59F40, draw_all_sprites, RTL, 0) { draw_all_sprites(); }

/* $B5A8DA: once forwards and once backwards through the list, neighbours in the wrong order change places. Not a full sort: a change of depth
 * takes some frames to be seen everywhere. After an exchange the original goes on with the wrong one of the two depths. */
void sort_sprites(void)
{
    u16 last = OBJ_SHOWN_DEPTH(listed_object(SPRITE_LIST));
    for (u16 p = SPRITE_LIST + 2; p <= SPRITE_LIST_LAST; p += 2) {
        u16 object = listed_object(p), depth = OBJ_SHOWN_DEPTH(object);
        if (depth > last) { W16(p) = W16(p - 2); W16(p - 2) = object; }
        last = depth;
    }
    for (u16 p = SPRITE_LIST_LAST - 2; p >= SPRITE_LIST; p -= 2) {
        u16 object = listed_object(p), depth = OBJ_SHOWN_DEPTH(object);
        if (depth < last) { W16(p) = W16(p + 2); W16(p + 2) = object; }
        last = depth;
    }
    W16(0x54) = last;
}
NATIVE(0xB5A8DA, sort_sprites, RTL, 0) { sort_sprites(); }
