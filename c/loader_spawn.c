/* Objects come and go: free blocks, sprite tiles, sprite palettes and the scripts that fill in a new object. $BB826F-$BB8C7E. docs/loader.md */
#include "loader.h"
#include "kernel.h"

enum { SLOT_BYTES = 0x1E, FLIP_X = 0x4000, FLIP_Y = 0x8000, PALETTE_BITS = 0x0E00, TILE_BITS = 0x01FF, FLIP_AND_PRIORITY = 0xF000 };
static void set_attr(u16 o, u16 value, u16 mask) { OBJ_ATTR(o) = (OBJ_ATTR(o) & ~mask) | (value & mask); }

/* ---- a free object ------------------------------------------------------------------------------------ */

/* $BB8297: the first free block; also NewObject */
bool find_free_object(void)
{
    for (u16 o = OBJECTS_FIRST; o != OBJECTS_END; o += OBJECT_SIZE)
        if (OBJ_TYPE(o) == 0) { NewObject = o; return true; }
    NewObject = 0;
    report_fault(7);
    return false;
}
NATIVE(0xBB8297, find_free_object, RTS, A | X | C) { cpu.c = !find_free_object(); cpu.x = cpu.c ? OBJECTS_END : NewObject; if (!cpu.c) cpu.a = 0; }     /* A: the number of the fault, or type 0 */

/* $BB8318: 32 tiles of VRAM for the object's own pictures, from the top */
static bool take_sprite_slot(u16 o)
{
    for (int y = 0x1A; y >= 0; y -= 2) {
        if (SPRITE_SLOT(y) != 0) continue;
        SPRITE_SLOT(y) = o;
        set_attr(o, y << 4, TILE_BITS);
        return true;
    }
    report_fault(6);
    return false;
}
NATIVE(0xBB8318, take_sprite_slot, RTS, A | X | C) { ASSUME(is_object(cpu.x)); cpu.c = !take_sprite_slot(cpu.x); if (!cpu.c) cpu.a = OBJ_ATTR(cpu.x); }

/* $BB8345: `count` slots in a row */
bool take_sprite_slots(u16 o, u16 count)
{
    ASSUME(count >= 1 && count <= 13);                  /* the callers give 2 */
    u16 lowest = count * 2 - 2, free = 0;
    int y = 0x18;                                       /* one below where the single ones begin */
    Tmp34 = count;
    W16(0x36) = lowest;
    for (;;) {
        if (SPRITE_SLOT(y) == 0) {
            if (++free == count) break;
            y -= 2;
        } else {
            free = 0;
            y -= 2;
            if (y < lowest) { Tmp32 = count; report_fault(3); return false; }
        }
    }
    set_attr(o, y << 4, TILE_BITS);
    for (int i = 0; i < count; i++) SPRITE_SLOT(y + i * 2) = o;
    Tmp32 = Tmp34 = 0;
    return true;
}
NATIVE(0xBB8345, take_sprite_slots, RTS, X | C) { ASSUME(is_object(cpu.x)); cpu.c = !take_sprite_slots(cpu.x, cpu.a); }
NATIVE(0xBB8341, take_sprite_slots_far, RTL, X | C) { ASSUME(is_object(cpu.x)); cpu.c = !take_sprite_slots(cpu.x, cpu.a); }

static void start_drawing(u16 o) { OBJ_FRAME_SHOWN(o) = OBJ_VISIBLE(o) = OBJ_GROUND(o) = 0; }

/* $BB826F, $BB8282: a free object with one or more slots */
bool find_object_with_slot(void)
{
    if (!find_free_object() || !take_sprite_slot(NewObject)) return false;
    start_drawing(NewObject);
    return true;
}
bool find_object_with_slots(u16 count)
{
    if (!find_free_object() || !take_sprite_slots(NewObject, count)) return false;
    start_drawing(NewObject);
    return true;
}
NATIVE(0xBB826F, find_object_with_slot, RTS, A | X | C)
{
    cpu.c = !find_object_with_slot();
    cpu.x = NewObject ? NewObject : OBJECTS_END;
    if (!cpu.c) cpu.a = OBJ_ATTR(NewObject);            /* else the number of the fault */
}
NATIVE(0xBB8282, find_object_with_slots, RTS, X | C) { cpu.c = !find_object_with_slots(cpu.a); cpu.x = NewObject ? NewObject : OBJECTS_END; }

static u16 palette_of(u16 attributes) { return attributes >> 8 & 0xE; }

/* $BB83B4, $BB83C5: give slots back.
 * Both leave a carry that means nothing but is handed on: remove_object() returns with it, and $B3D3F9 (a barrel that bursts) returns with that to a `bcs`.
 * $BB83B4: clear, from the last `lsr` of the slot's offset. $BB83C5: from the `cmp` of the two slots, set if the first is not below the second */
static u16 slot_of(u16 o) { return OBJ_ATTR(o) >> 4 & SLOT_BYTES; }
static bool free_sprite_slot(u16 o) { SPRITE_SLOT(slot_of(o)) = 0; return false; }
static bool free_two_sprite_slots(u16 o)
{
    u16 y = slot_of(o);
    bool carry = SPRITE_SLOT(y) >= SPRITE_SLOT(y + 2);
    if (SPRITE_SLOT(y) == SPRITE_SLOT(y + 2)) SPRITE_SLOT(y) = SPRITE_SLOT(y + 2) = 0;
    else { SPRITE_SLOT(y) = 0; report_fault(4); }
    return carry;
}
NATIVE(0xBB83B4, free_sprite_slot, RTS, A | C) { ASSUME(is_object(cpu.x)); cpu.c = free_sprite_slot(cpu.x); cpu.a = 0; }
NATIVE(0xBB83C5, free_two_sprite_slots, RTS, A | C) { ASSUME(is_object(cpu.x)); cpu.a = 0; cpu.c = free_two_sprite_slots(cpu.x); }     /* A: 0 or the number of the fault */

/* $BB82B8: the object being run ends. What it gives back depends on its type:
 *   below $6C   things that share their tiles (loaded once, 'shared' below): the slot is freed with the last one of the type
 *   $6C-$83     two slots
 *   $84-$E3     neither slot nor palette
 *   from $E4    one slot of its own */
static void end_with_slot(u16 o)
{
    cpu.a = 0;
    release_palette(OBJ_ATTR(o));
    cpu.c = free_sprite_slot(o);
    OBJ_TYPE(o) = 0;
}
/* The carry it leaves (cpu.c) is an accident of its compares, and $B3D3F9 returns with it: unchanged for no object; set for types $84-$E3; clear where one slot
 * is freed; that of free_two_sprite_slots(); that of release_palette() where another object of the type stays */
void remove_object(void)
{
    u16 o = CurObject, type = OBJ_TYPE(o);
    cpu.a = type;                                       /* for whoever reads it afterwards ($B39F54) */
    if (type == 0) return;
    if (type >= 0xE4) {
        end_with_slot(o);
    } else if (type >= 0x84) {
        OBJ_TYPE(o) = 0;
        cpu.c = 1;
    } else if (type >= 0x6C) {
        release_palette(OBJ_ATTR(o));
        cpu.a = 0;
        cpu.c = free_two_sprite_slots(o);
        OBJ_TYPE(o) = 0;
    } else {
        Tmp32 = type;
        for (u16 other = OBJECTS_FIRST + 2 * OBJECT_SIZE; other != OBJECTS_END; other += OBJECT_SIZE) {
            if (OBJ_TYPE(other) != type || other == o) continue;
            cpu.c = release_palette(OBJ_ATTR(o));
            cpu.a = palette_of(OBJ_ATTR(o));
            OBJ_TYPE(o) = 0;
            return;
        }
        end_with_slot(o);
    }
}
NATIVE(0xBB82B8, remove_object, RTL, A | X | C) { ASSUME(is_object(CurObject)); remove_object(); cpu.x = CurObject; }
NATIVE(0xBB82C3, remove_object_with_slot, RTL, A | X | C) { ASSUME(is_object(CurObject) && cpu.x == CurObject); end_with_slot(CurObject); cpu.x = CurObject; }

/* $BB82D2: ... without giving anything back */
void clear_object(void) { OBJ_TYPE(CurObject) = 0; }                   /* the carry stays as it came */
NATIVE(0xBB82D2, clear_object, RTL, A | X | C) { ASSUME(is_object(CurObject)); clear_object(); cpu.x = CurObject; }

/* ---- sprite palettes ---------------------------------------------------------------------------------- */

/* $BB8B66: the Kongs' colours are 15 colours = 30 bytes a set, one after the other: as they are; the second Kong in line; ... */
static u16 colors_for_kong(u16 source)
{
    enum { DIDDY = 0x6484, DIXIE = 0x6574, SET = 30 };
    u16 contest = TwoPlayerMode == 2 && TwoPlayerTurn == 1 ? 2 * SET : 0;   /* the second player of a contest: the next pair of sets */
    W16(0x60) = contest;
    if (source != DIDDY && source != DIXIE) return source;
    bool leads = (source == DIXIE) == (ActiveKongIndex != 0);
    if (leads && (W16(0x091A) & 0x8000)) return source + 7 * SET;
    switch (W16(0x091C) & 3) {
    case 0: return source + (leads ? 0 : SET) + contest;
    case 1: return source + 4 * SET;
    case 2: return source + 5 * SET;
    default: return source + 6 * SET;
    }
}
NATIVE(0xBB8B66, colors_for_kong, RTS, A | X | Y) { cpu.a = colors_for_kong(W16(0x05A7)); }

/* $BB8AF6: the colours will be sent in the next vblank; the slot now belongs to them */
static void queue_palette(u16 slot, u16 source)
{
    ASSUME(PaletteQueueEnd < 16);
    u16 q = PaletteQueueEnd * 4, colors = colors_for_kong(source);
    bool dark = StageFlags & 0x10;
    PALETTE_QUEUE(q) = dark ? colors - 0x62DC + 0x9650 : colors;            /* make_inverted_palettes() has filled $7F9650 */
    PALETTE_QUEUE(q + 2) = (u16)(slot * 8 + 0x81) << 8 | (dark ? 0x7F : 0xFD);
    PaletteQueueEnd = (PaletteQueueEnd + 1) & 0xF;
    PALETTE_USERS(slot)++;
    PALETTE_SOURCE(slot) = source;
}
NATIVE(0xBB8AF6, queue_palette, RTS, A | X | Y | C)
{
    u16 slot = W16(0x5E);
    ASSUME(slot < 16);                                  /* set by use_palette and set_own_palette */
    queue_palette(slot, W16(0x05A7)); cpu.x = slot; cpu.a = slot << 8; cpu.c = 0;
}

/* $BB8A6F: a sprite palette with these colours: one that has them already, or else a free one */
PaletteUse use_palette(u16 source)
{
    W16(0x05A7) = source;
    int free = -1;
    for (u16 slot = 0; slot < 16; slot += 2) {
        if (free < 0 && PALETTE_SOURCE(slot) == 0) { free = slot; W16(0x5E) = slot; continue; }
        if (PALETTE_SOURCE(slot) == source && !(PALETTE_USERS(slot) & 0x8000)) {
            PALETTE_USERS(slot)++;
            return (PaletteUse){ slot, false };
        }
    }
    if (free >= 0) { queue_palette(free, source); return (PaletteUse){ free, false }; }
    report_fault(2);
    W16(0x05F7) = source;
    PALETTE_USERS(0)++;                                 /* the first one gets another user: wrong colours, but no crash */
    return (PaletteUse){ 0, true };
}
PaletteUse use_palette_number(u16 palette) { return use_palette(rom16(0xFD5FEE + (u16)(palette * 2))); }
static void palette_result(PaletteUse p) { cpu.x = p.slot; cpu.a = p.slot << 8; cpu.c = p.failed; }
NATIVE(0xBB8A6F, use_palette, RTS, A | X | Y | C) { palette_result(use_palette(cpu.a)); }
NATIVE(0xBB8A65, use_palette_far, RTL, A | X | Y | C) { palette_result(use_palette(cpu.a)); }
NATIVE(0xBB8A69, use_palette_number, RTS, A | X | Y | C) { palette_result(use_palette_number(cpu.a)); }
NATIVE(0xBB8A61, use_palette_number_far, RTL, A | X | Y | C) { palette_result(use_palette_number(cpu.a)); }

/* $BB8AE4: other colours in the object's own palette, for all who use it */
static void set_own_palette(u16 o, u16 source)
{
    u16 slot = palette_of(OBJ_ATTR(o));
    W16(0x05A7) = source;
    W16(0x5E) = slot;
    queue_palette(slot, source);
    PALETTE_USERS(slot)--;
}
NATIVE(0xBB8AE4, set_own_palette, RTL, 0) { ASSUME(is_object(cpu.x)); set_own_palette(cpu.x, cpu.a); }

/* $BB8C06: one user less */
bool release_palette(u16 attributes)
{
    u16 slot = palette_of(attributes);
    PALETTE_USERS(slot)--;
    if ((s16)PALETTE_USERS(slot) > 0) return true;
    PALETTE_SOURCE(slot) = 0;
    return false;
}
NATIVE(0xBB8C06, release_palette, RTS, A | X | Y | C) { u16 attributes = cpu.a; cpu.a = cpu.x = palette_of(attributes); cpu.c = release_palette(attributes); }
NATIVE(0xBB8C02, release_palette_far, RTL, A | X | Y | C) { native_release_palette(); }

/* $BB8C50: the object changes to other colours */
void change_palette(u16 o, u16 source)
{
    u16 old = palette_of(OBJ_ATTR(o));
    W16(0x05A7) = source;
    if (PALETTE_SOURCE(old) == 0x6682) PALETTE_USERS(old)--;    /* the one a level starts with stays, even without a user */
    else release_palette(OBJ_ATTR(o));
    set_attr(o, use_palette(source).slot << 8, PALETTE_BITS);
}
void change_palette_number(u16 o, u16 palette) { change_palette(o, rom16(0xFD5FEE + (u16)(palette * 2))); }
NATIVE(0xBB8C50, change_palette, RTS, A | X | Y) { ASSUME(is_object(cpu.x)); change_palette(cpu.x, cpu.a); cpu.y = cpu.x; cpu.a = OBJ_ATTR(cpu.x); }
NATIVE(0xBB8C40, change_palette_far, RTL, A | X | Y) { ASSUME(is_object(cpu.x)); change_palette(cpu.x, cpu.a); cpu.y = cpu.x; cpu.a = OBJ_ATTR(cpu.x); }
NATIVE(0xBB8C48, change_palette_number, RTS, A | X | Y) { ASSUME(is_object(cpu.x)); change_palette_number(cpu.x, cpu.a); cpu.y = cpu.x; cpu.a = OBJ_ATTR(cpu.x); }
NATIVE(0xBB8C44, change_palette_number_far, RTL, A | X | Y) { ASSUME(is_object(cpu.x)); change_palette_number(cpu.x, cpu.a); cpu.y = cpu.x; cpu.a = OBJ_ATTR(cpu.x); }

/* $BB8C19, $BB8C2C: the Kongs' palettes again, after what colors_for_kong() looks at has changed */
static void refresh_palette(u16 o) { change_palette(o, PALETTE_SOURCE(palette_of(OBJ_ATTR(o)))); }
void refresh_active_kong_palette(void) { refresh_palette(ActiveKong); }
void refresh_kong_palettes(void) { refresh_palette(OtherKong); refresh_palette(ActiveKong); }
NATIVE(0xBB8C19, refresh_kong_palettes, RTL, A | X | Y) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); refresh_kong_palettes(); cpu.x = cpu.y = ActiveKong; cpu.a = OBJ_ATTR(ActiveKong); }
NATIVE(0xBB8C2C, refresh_active_kong_palette, RTL, A | X | Y) { ASSUME(is_object(ActiveKong) && is_object(OtherKong)); refresh_active_kong_palette(); cpu.x = cpu.y = ActiveKong; cpu.a = OBJ_ATTR(ActiveKong); }

/* ---- scripts that fill in an object -------------------------------------------------------------------- */

/* $B9D09B: starts an animation for NewObject. Area anim. */
static void start_animation(u16 animation) { u8 db = cpu.db; cpu.db = 0xFF; cpu.a = animation; original(0xB9D09B, RTL); cpu.db = db; }

/* commands 89 and 8E: tiles that all objects of a type share. The first one brings them to VRAM. */
bool share_tiles(u16 script, bool palette_by_number)
{
    u32 at = 0xFF0000 + script;
    u16 type = rom16(at + 2), palette = rom16(at + 4), source = rom16(at + 6), bank_and_size = rom16(at + 8), o = NewObject;
    Tmp32 = type; Tmp34 = palette; W16(0x36) = source; W16(0x38) = bank_and_size; W16(0x3A) = 0xFFFF;   /* $3A: the data bank, twice */
    PaletteUse p = palette_by_number ? use_palette_number(palette) : use_palette(palette);
    if (p.failed) { cpu.x = 0; return false; }
    set_attr(o, p.slot << 8, PALETTE_BITS);

    for (u16 other = OBJECTS_FIRST + 2 * OBJECT_SIZE; other != OBJECTS_END; other += OBJECT_SIZE) {
        if (OBJ_TYPE(other) != type) continue;
        OBJ_ATTR(o) = OBJ_ATTR(other) & 0xFFE0;         /* tiles, and with them palette and flips */
        OBJ_TYPE(o) = type;
        if (palette_by_number) start_drawing(o);
        return true;
    }
    u16 q = TileQueueEnd;
    if ((s16)(q - 0x18) >= 0 || !take_sprite_slot(o)) { /* three uploads a frame are the limit */
        if (!release_palette(OBJ_ATTR(o))) PaletteQueueEnd = (PaletteQueueEnd - 1) & 0xF;  /* it was new: it need not be sent */
        cpu.x = palette_of(OBJ_ATTR(o));                /* on failure X is the palette */
        return false;
    }
    ASSUME(q <= 0x10);
    TILE_QUEUE(q + 4) = source;
    TILE_QUEUE(q + 6) = (bank_and_size & 0xFF) | 0x8000;
    TILE_QUEUE(q) = (bank_and_size & 0xFF00) >> 3;      /* bytes; the high byte counts tiles */
    TILE_QUEUE(q + 2) = (OBJ_ATTR(o) & TILE_BITS) << 4;
    TileQueueEnd = q + 8;
    OBJ_TYPE(o) = type;
    return true;
}

static u16 mirrored(u16 distance, bool mirror) { return mirror ? -distance : distance; }

/* $BB8474. A script is a list in bank $FF: a word below $8000 is a field's offset, the next word goes into it; $80xx-$8Exx are commands. false: tiles or palette
 * were not to be had, and the object is not to be used. *end = the registers then. */
typedef struct { u16 script, x, a; } Ending;            /* the registers at the end; Y = where the script stopped */
static bool run_script(u16 o, u16 script, Ending *end)
{
    ASSUME(CurObject < 0x2000 - OBJECT_SIZE && is_object(NewObject));       /* CurObject may be none: when a stage is loaded no object runs */
    for (;;) {
        u32 at = 0xFF0000 + script;
        u16 word = rom16(at), value = rom16(at + 2), child = NewObject, parent = CurObject;
        *end = (Ending){ script, 0, 0 };
        if (!(word & 0x8000)) {
            ASSUME(word < OBJECT_SIZE);
            W16(word + o) = value;
            script += 4;
            continue;
        }
        ASSUME(word < 0x8F00);                          /* 15 commands */
        switch (word >> 8) {
        case 0x80: return true;
        case 0x81: start_animation(value); script += 4; break;
        case 0x82: ASSUME(!"command 82"); break;        /* leaves X wrong for the fields behind it; no script has it (docs/loader.md) */
        case 0x83: {                                    /* the same as in another script; that it failed is not noticed */
            Ending unused;
            run_script(child, value, &unused);
            script += 4;
            break;
        }
        case 0x84: case 0x8C: set_attr(child, use_palette(value).slot << 8, PALETTE_BITS); script += 4; break;
        case 0x8D: set_attr(child, use_palette_number(value).slot << 8, PALETTE_BITS); script += 4; break;
        case 0x85: set_attr(child, value, FLIP_AND_PRIORITY); script += 4; break;
        case 0x86:                                      /* beside the object that makes it, on the side it looks to */
            OBJ_X(child) = OBJ_X(parent) + mirrored(value, OBJ_ATTR(parent) & FLIP_X);
            OBJ_Y(child) = OBJ_Y(parent) + mirrored(rom16(at + 4), OBJ_ATTR(parent) & FLIP_Y);
            OBJ_LAYER(child) = OBJ_LAYER(parent) + 1;
            if (OBJ_VISIBLE(parent) == 0xC000) OBJ_VISIBLE(child) = 0xC000;
            OBJ_X_FRACTION(child) = OBJ_X_FRACTION(parent);
            OBJ_Y_FRACTION(child) = OBJ_Y_FRACTION(parent);
            set_attr(child, OBJ_ATTR(parent), FLIP_AND_PRIORITY);
            script += 6;
            break;
        case 0x87: ASSUME(value < OBJECT_SIZE); W16(value + child) = mirrored(rom16(at + 4), OBJ_ATTR(parent) & FLIP_X); script += 6; break;  /* a speed */
        case 0x88:                                      /* where two things touched: set by $BB8696 */
            OBJ_X(child) = W16(0x0A3E);
            OBJ_Y(child) = W16(0x0A40);
            OBJ_LAYER(child) = 0xF8;
            script += 2;
            break;
        case 0x89: case 0x8E:
            if (!share_tiles(script, word >> 8 == 0x8E)) { end->x = cpu.x; return false; }
            script += 10;
            break;
        case 0x8A: {                                    /* 13 fields in a fixed order */
            static const u8 field[13] = { 0x46, 0x42, 0x4C, 0x4E, 0x52, 0x28, 0x22, 0x2C, 0x20, 0x24, 0x26, 0x3A, 0x36 };
            OBJ_PARAMETER(child) = 0;
            for (int i = 0; i < 13; i++) W16(child + field[i]) = rom16(at + 2 + i * 2);
            script += 28;
            break;
        }
        case 0x8B:                                      /* as 85, but in stages with flag 2 one priority higher */
            set_attr(child, value, FLIP_AND_PRIORITY);
            if ((StageFlags & 2) && (OBJ_ATTR(child) & 0x3000) != 0x3000) set_attr(child, OBJ_ATTR(child) + 0x1000, 0x3000);
            script += 4;
            break;
        }
        o = child;                                      /* after a command the original has X = NewObject */
    }
}
bool run_spawn_script(u16 object, u16 script) { Ending end; return run_script(object, script, &end); }
static void put_ending(bool done, Ending end) { cpu.c = !done; cpu.a = end.a; cpu.x = end.x; cpu.y = end.script; }
static void script_result(u16 object, u16 script) { Ending end; bool done = run_script(object, script, &end); put_ending(done, end); }
NATIVE(0xBB8474, run_spawn_script, RTL, A | X | Y | C) { ASSUME(is_object(cpu.x)); script_result(cpu.x, cpu.y); }

u16 spawn_script(u16 index) { ASSUME(index < 0x224 && index % 2 == 0); /* 274 scripts */ return rom16(0xFF047E + index); }

/* $BB8468: the new object starts from nothing but its script */
static bool fill_in_to(u16 script, Ending *end)
{
    u16 o = NewObject;
    OBJ_CONTACT(o) = OBJ_COLLIDES(o) = OBJ_XPUSH(o) = OBJ_PLACE(o) = OBJ_MESSAGE(o) = 0;
    return run_script(o, script, end);
}
bool fill_in(u16 script) { Ending end; return fill_in_to(script, &end); }
static void not_from_a_place(u16 o) { OBJ_PLACE(o) = 0; OBJ_RANGE(o) = 0x0F; }

enum Spawn { UNSEEN, BARE, ONE_SLOT, TWO_SLOTS };
static bool spawn_as(enum Spawn how, u16 script, Ending *end)
{
    if (!(how == ONE_SLOT ? find_object_with_slot() : how == TWO_SLOTS ? find_object_with_slots(2) : find_free_object())) {
        /* A: the number of the fault; $BB8286 puts the number of slots back over it */
        *end = (Ending){ script, NewObject ? NewObject : OBJECTS_END, how == TWO_SLOTS && !NewObject ? 2 : cpu.a };
        return false;
    }
    u16 o = NewObject;
    not_from_a_place(o);
    if (how == UNSEEN) { OBJ_VISIBLE(o) = 0xC000; OBJ_FRAME(o) = OBJ_FRAME_SHOWN(o) = OBJ_ANIM_FLAGS(o) = 0; }
    if (how == BARE) OBJ_VISIBLE(o) = 0;
    return fill_in_to(script, end);
}
bool spawn_unseen(u16 script) { Ending end; return spawn_as(UNSEEN, script, &end); }   /* $BB83F5: has no picture */
bool spawn_bare(u16 script) { Ending end; return spawn_as(BARE, script, &end); }       /* $BB8418: no slot; the script shares tiles */
bool spawn(u16 script) { Ending end; return spawn_as(ONE_SLOT, script, &end); }        /* $BB8432 */
bool spawn_large(u16 script) { Ending end; return spawn_as(TWO_SLOTS, script, &end); } /* $BB844C */

static void spawn_result(enum Spawn how, u16 script)
{
    Ending end;
    bool done = spawn_as(how, script, &end);
    put_ending(done, end);
}
NATIVE(0xBB83EF, spawn_unseen_by_index, RTL, A | X | Y | C) { spawn_result(UNSEEN, spawn_script(cpu.y)); }
NATIVE(0xBB83F5, spawn_unseen, RTL, A | X | Y | C) { spawn_result(UNSEEN, cpu.y); }
NATIVE(0xBB8412, spawn_bare_by_index, RTL, A | X | Y | C) { spawn_result(BARE, spawn_script(cpu.y)); }
NATIVE(0xBB8418, spawn_bare, RTL, A | X | Y | C) { spawn_result(BARE, cpu.y); }
NATIVE(0xBB842C, spawn_by_index, RTL, A | X | Y | C) { spawn_result(ONE_SLOT, spawn_script(cpu.y)); }
NATIVE(0xBB8432, spawn, RTL, A | X | Y | C) { spawn_result(ONE_SLOT, cpu.y); }
NATIVE(0xBB8443, spawn_large_by_index, RTL, A | X | Y | C) { spawn_result(TWO_SLOTS, spawn_script(cpu.y)); }

/* $BB8462: a script for an object that was found by other means; $BB845D: ... that is running, without clearing anything */
NATIVE(0xBB8462, fill_in_by_index, RTL, A | X | Y | C) { Ending end; bool done = fill_in_to(spawn_script(cpu.y), &end); put_ending(done, end); }
NATIVE(0xBB845D, run_more_script, RTL, A | X | Y | C) { ASSUME(is_object(cpu.x)); script_result(cpu.x, cpu.y); }

/* $BB8BE9: where the level's list has the object being run, to $72 and $74 */
static void get_home_position(void)
{
    u16 entry = (OBJ_PLACE(CurObject) - 1) * 8;
    W16(0x72) = rom16(0xFE0000 + W16(0xF5) + entry);
    W16(0x74) = rom16(0xFE0000 + W16(0xF7) + entry);
}
NATIVE(0xBB8BE9, get_home_position, RTL, X) { ASSUME(is_object(CurObject)); get_home_position(); cpu.x = CurObject; }
