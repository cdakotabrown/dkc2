/* A level's things: the list in ROM, sorted into squares of 256 pixels when the level is loaded, brought in when the camera comes near and
 * thrown out when it has gone. $BBB34D-$BBBDC3. docs/loader.md */
#include "loader.h"

/* An entry of the list (bank $FE, the level's address from the table at $FE0000), 8 bytes: word 0, x, y, script. Entries are numbered from 1.
 * Word 0: low 4 bits = kind (0 = end of the list, together with the next four), bits 4-7 margins, bits 8-12 group. */
#define ListKinds        W16(0x00F3)        /* addresses in bank $FE of the first entry's four words */
#define ListX            W16(0x00F5)
#define ListY            W16(0x00F7)
#define ListScripts      W16(0x00F9)
#define EntryNumber      W16(0x00FB)
#define CameraX          W16(0x17BA)
#define CameraY          W16(0x17C0)
#define GridColumns      W16(0x0B88)        /* squares of 256 pixels */
#define GridRows         W16(0x0B8A)
#define SQUARE(c)        W16(0x0BA6 + (c) * 2)  /* 192 squares: where in $7E5A12 the square's list of entries begins; 0 = none */
#define GroupLists       W16(0x0B9A)        /* address in $7E of 32 words: address of each group's list of entries, 0 = none */
#define GROUP_OBJECT(g)  W16(0x0A42 + (g) * 2)  /* the object that watches over group g+1 while it is there */
enum { LISTS = 0x5A12, STATES = 0x7A12, GROUPS = 0x7E12, SAVED_STATES = 0x4C00, LEVEL_BUFFER = 0x10000 };
#define THING_STATE(n)   W16(STATES + (u16)(((n) - 1) * 2))    /* object address | $8000 gone for good | $4000, $2000 marks that survive */
enum { STATE_OBJECT = 0x1FFF, STATE_KEPT = 0xE000 };
#define TestObjects      (W16(0x05BB) & 0x40)       /* left from development: things are only shown, as types $90, $F4, $F8 */

/* objects from the list have word 0 in OBJ_RANGE and their number in OBJ_PLACE; low byte of OBJ_AWAY_TIME: frames it may be away before it goes */
#define KIND(w)          ((w) & 0x000F)
#define MARGINS(w)       ((w) & 0x00F0)
#define GROUP(w)         ((w) >> 8 & 0x1F)

static u32 entry_word(u16 list, u16 entry) { return 0xFE0000 + list + entry; }

/* ---- what is near the camera --------------------------------------------------------------------------- */

/* $BBBB14: is ($72, $74) in the rectangle around the picture? Margins (8 words at $BBB93C for each of 7 sizes): left, width, top, height for coming
 * in, and the same, wider, for going out. */
enum { GOING_OUT = 8 };
bool in_view(u32 margins)
{
    u32 m = 0xBBB93C + margins;
    u16 left = CameraX - rom16(m), top = CameraY - rom16(m + 4);
    u16 x = W16(0x72), y = W16(0x74);
    return x > left && x <= (u16)(left + rom16(m + 2)) && y > top && y <= (u16)(top + rom16(m + 6));
}
NATIVE(0xBBBB14, in_view, RTS, Y | C) { ASSUME(cpu.x < 0x70); cpu.c = in_view(cpu.x); }

static bool entry_in_view(u16 entry)
{
    W16(0x72) = rom16(entry_word(ListX, entry));
    W16(0x74) = rom16(entry_word(ListY, entry));
    return in_view(MARGINS(rom16(entry_word(ListKinds, entry))));
}
static bool object_in_view(u16 o, u16 margins) { W16(0x72) = OBJ_X(o); W16(0x74) = OBJ_Y(o); return in_view(margins); }
static bool home_in_view(u16 o)
{
    u16 entry = (OBJ_PLACE(o) - 1) * 8;
    W16(0x72) = rom16(entry_word(ListX, entry));
    W16(0x74) = rom16(entry_word(ListY, entry));
    return in_view(MARGINS(OBJ_RANGE(o)));
}

/* $BBBA2E: kind E also wants the start code at $00840D to be the original's: a trap for changed copies of the cartridge. */
static bool start_code_is_genuine(void)
{
    u16 sum = rom16(0x00840D);
    for (int i = 0; i < 10; i++) sum = (sum ^ rom16(0x00840E)) + 1;
    return (sum ^ 0x9684) == 0xFFFF;
}

/* table $BBB9AC: may the entry come in? */
static bool may_come(u16 kind, u16 entry)
{
    u16 allowed = W8(0x0923);                           /* bits 0-2: which of the kinds A-D this stage has now */
    switch (kind) {
    case 0x1: case 0x2: case 0x7: case 0x9: case 0xF: return entry_in_view(entry);
    case 0xA: case 0xD: return (allowed & 1) && entry_in_view(entry);
    case 0xB: return (allowed & 2) && entry_in_view(entry);
    case 0xC: return (allowed & 4) && entry_in_view(entry);
    case 0xE: return entry_in_view(entry) && start_code_is_genuine();
    default: return false;
    }
}
/* table $BBB9CC: may the object stay? */
static bool may_stay(u16 kind, u16 o)
{
    switch (kind) {
    case 0x0: case 0x3: case 0x4: case 0x5: case 0x6: case 0x8: return false;
    case 0x2: return object_in_view(o, 0x50);
    case 0xF: return object_in_view(o, MARGINS(OBJ_RANGE(o)) + GOING_OUT);
    default: return object_in_view(o, MARGINS(OBJ_RANGE(o)) + GOING_OUT) || home_in_view(o);
    }
}
/* table $BBB9EC: the object goes, but its place is still in view: it must not come back at once */
static bool place_is_watched(u16 kind, u16 o) { return (kind == 0x2 || kind == 0xF) && home_in_view(o); }

/* ---- sorting, when the level is loaded ------------------------------------------------------------------- */
#define NextNode         W16(LEVEL_BUFFER)              /* free space for list nodes of 4 bytes: next, entry. The last node of a list is empty. */
#define SortedEntry      W16(0x0B98)

/* $BBB0B9: how many squares the level has, from its kind of scrolling (table $BBB241: width and height in units of 32 pixels) */
static void measure_level(void)
{
    u16 record = LayoutHeader + 4;
    W16(0x38) = W16(0x98); W16(0x3A) = W8(0x9A);
    Tmp32 = STAGE_W(ST_LAYOUT) * 2; Tmp34 = record;
    u16 scrolling = rom16(0xB50008 + (u16)(record + STAGE_W(ST_LAYOUT) * 10));
    ASSUME(scrolling < 9);                                          /* the table has nine; an invented one would read work memory at $BC0000 */
    GridColumns = rom16(0xBBB241 + (u16)(scrolling * 4)) >> 3;
    GridRows = rom16(0xBBB243 + (u16)(scrolling * 4)) >> 3;
}
NATIVE(0xBBB0B9, measure_level, RTS, 0) { ASSUME(LayoutHeader >= 0x8000); measure_level(); }

/* $BBB4A0 */
static void add_to_square(u16 column, u16 row)
{
    reg16(0x4202, (row & 0xFF) << 8 | (GridColumns & 0xFF) | (row >> 8));
    u16 square = (u8)(GridColumns | row >> 8) * (u8)row + column, node = SQUARE(square);
    if (node == 0) {
        node = NextNode;
        SQUARE(square) = node;
        W16(LEVEL_BUFFER + node + 2) = SortedEntry;
        W16(LEVEL_BUFFER + node) = node + 4;            /* the empty node */
        NextNode = node + 8;
    } else {
        while (W16(LEVEL_BUFFER + node) != 0) node = W16(LEVEL_BUFFER + node);
        W16(LEVEL_BUFFER + node) = NextNode;            /* the empty node takes the entry, a new empty one comes behind it */
        NextNode = W16(LEVEL_BUFFER + node) + 4;
        W16(LEVEL_BUFFER + node + 2) = SortedEntry;
    }
}

/* $BBB3F7: into all squares from which it can be seen. place_near_camera() looks at the square one to the left of and above the camera's. */
static void sort_entry(u16 x, u16 y, u16 margins)
{
    u32 m = 0xBBB93C + margins;
    u16 at = x - 0x200 - rom16(m);
    W16(0x0B8E) = 0;
    if (at & 0x8000) at = 0;
    W16(0x36) = at;
    u16 left = at >> 8;
    if (left >= GridColumns) return;
    W16(0x0B8E) = left;
    u16 right = (u16)(at + rom16(m + 2)) >> 8;
    if (right >= GridColumns) right = GridColumns - 1;
    W16(0x0B90) = right;

    W16(0x0B94) = 0;
    at = y - 0x100 - 0xE0 - rom16(m + 4);
    if (at & 0x8000) at = 0;
    W16(0x36) = at;
    u16 top = at >> 8;
    if (top >= GridRows) return;
    W16(0x0B94) = top;
    u16 bottom = (u16)(at + rom16(0xBBB942)) >> 8;      /* the original forgets the index: always the height of the first size, $140 */
    if (bottom >= GridRows) bottom = GridRows - 1;
    W16(0x0B96) = bottom;

    for (u16 row = top; ; row++) {
        for (u16 column = left; ; column++) { add_to_square(column, row); if (column == right) break; }
        if (row == bottom) break;
    }
    W16(0x0B8C) = right; W16(0x0B92) = bottom;
}

/* $BBB4FE: 8 entries of a group at most (not checked) */
static void sort_into_group(u16 group)
{
    u16 at = GROUPS + (group - 1) * 16;
    while (W16(at) != 0) at += 2;
    W16(at) = SortedEntry;
}

/* $BBB581: the nodes become plain lists, one behind the other, each with a 0 at its end; the first word is the length of all */
static void pack_squares(void)
{
    for (int i = 0; i < 0x2000; i += 2) W16(LISTS + i) = 0;
    u16 at = 2;
    for (int square = 0xBF; square >= 0; square--) {
        u16 node = SQUARE(square);
        if (node == 0) continue;
        SQUARE(square) = at;
        do {
            W16(LISTS + at) = W16(LEVEL_BUFFER + node + 2);
            at += 2;
            node = W16(LEVEL_BUFFER + node);
        } while (node != 0);
    }
    W16(LISTS) = at;
}
/* $BBB518: the same for the groups, with a table of 32 addresses in front */
static void pack_groups(void)
{
    u16 table = LISTS + W16(LISTS), at = table + 0x40;
    GroupLists = table;
    for (int group = 0; group < 32; group++, table += 2) {
        u16 from = GROUPS + group * 16;
        if (W16(from) == 0) { W16(table) = 0; continue; }
        W16(table) = at;
        for (int i = 0; i < 8 && W16(from) != 0; i++, from += 2, at += 2) W16(at) = W16(from);
        W16(at) = 0;
        at += 2;
    }
    Tmp32 = table; Tmp34 = at;
    W16(LISTS) = at - LISTS;
}

/* $BBB34D. The buffer in $7F, where the level's shape is unpacked later, is used for the nodes. */
void sort_placements(void)
{
    measure_level();
    for (int i = 0; i < 0x9600; i += 2) W16(LEVEL_BUFFER + i) = 0;
    for (int i = 0; i < 192; i++) SQUARE(i) = 0;
    for (int i = 0; i < 0x200; i += 2) W16(GROUPS + i) = 0;
    NextNode = 4;
    SortedEntry = 1;
    u16 entry = rom16(0xFE0000 + (u16)(LevelNumber * 2));
    if (entry == 0) { report_fault(1); return; }
    for (;; entry += 8, SortedEntry++) {
        u32 e = 0xFE0000 + entry;
        u16 what = rom16(e);
        if ((what & 0xFF) == 0) break;
        Tmp32 = MARGINS(what);
        W16(0x0B8C) = rom16(e + 2) - 0x100;
        W16(0x0B92) = rom16(e + 4) - 0x100;
        sort_entry(rom16(e + 2), rom16(e + 4), MARGINS(what));
        if (GROUP(what) != 0) sort_into_group(GROUP(what));
    }
    pack_squares();
    pack_groups();
}
NATIVE(0xBBB34D, sort_placements, RTS, 0) { ASSUME(LevelNumber < 196 && LayoutHeader >= 0x8000); sort_placements(); }

/* ---- bringing in ----------------------------------------------------------------------------------------- */
enum Room { NO_SLOT, ONE_SLOT, TWO_SLOTS };

static void remember_object(u16 o)
{
    OBJ_PLACE(o) = EntryNumber;
    Tmp32 = (EntryNumber - 1) * 2;
    THING_STATE(EntryNumber) = (THING_STATE(EntryNumber) & STATE_KEPT) | (o & STATE_OBJECT);
}
static void place_object(u16 o, u16 entry)
{
    OBJ_X(o) = rom16(entry_word(ListX, entry));
    OBJ_Y(o) = rom16(entry_word(ListY, entry));
    OBJ_LAYER(o) = 0xEC;
    OBJ_X_FRACTION(o) = OBJ_Y_FRACTION(o) = 0x8000;             /* the middle of the pixel */
    OBJ_XPUSH(o) = OBJ_MESSAGE(o) = OBJ_COLLIDES(o) = OBJ_CONTACT(o) = 0;
    OBJ_AWAY_TIME(o) = 0;
    OBJ_RANGE(o) = rom16(entry_word(ListKinds, entry));
}
static u16 entry_script(u16 entry) { return rom16(0xFBE800 + rom16(entry_word(ListScripts, entry))); }

/* $BBB847, $BBB8CC, $BBB8BD */
static bool make_thing(u16 entry, enum Room room)
{
    if (!(room == NO_SLOT ? find_free_object() : room == ONE_SLOT ? find_object_with_slot() : find_object_with_slots(2))) return false;
    u16 o = NewObject;
    place_object(o, entry);
    if (room == NO_SLOT) OBJ_FRAME(o) = OBJ_FRAME_SHOWN(o) = OBJ_VISIBLE(o) = 0;
    run_spawn_script(o, entry_script(entry));
    remember_object(o);
    if (TestObjects) OBJ_TYPE(o) = room == NO_SLOT ? 0x90 : 0xF4;
    return true;
}
/* $BBB70C: kind D has shared tiles, and its script begins with them, without the command. 15 entries are of this kind. */
static bool make_thing_with_shared_tiles(u16 entry)
{
    if (!find_free_object()) return false;
    u16 script = entry_script(entry);
    bool made = share_tiles(script, true);
    W16(0x3A) = 0xFEFE;
    if (!made) return false;
    u16 o = NewObject;
    place_object(o, entry);
    OBJ_FRAME_SHOWN(o) = OBJ_VISIBLE(o) = OBJ_GROUND(o) = 0;
    run_spawn_script(o, script + 10);
    remember_object(o);
    return true;
}
NATIVE(0xBBB847, make_bare_thing, RTS, C) { ASSUME(cpu.db == 0xFE); cpu.c = !make_thing(cpu.y, NO_SLOT); }
NATIVE(0xBBB8CC, make_thing, RTS, C) { ASSUME(cpu.db == 0xFE); cpu.c = !make_thing(cpu.y, ONE_SLOT); }
NATIVE(0xBBB8BD, make_large_thing, RTS, C) { ASSUME(cpu.db == 0xFE); cpu.c = !make_thing(cpu.y, TWO_SLOTS); }

/* table $BBBA0C */
static void make_by_kind(u16 kind, u16 entry)
{
    switch (kind) {
    case 0x1: case 0x2: case 0xA: case 0xB: case 0xC: case 0xF: make_thing(entry, ONE_SLOT); break;
    case 0x7: make_thing(entry, TWO_SLOTS); break;
    case 0x9: case 0xE: make_thing(entry, NO_SLOT); break;
    case 0xD: make_thing_with_shared_tiles(entry); break;
    }
}

/* All things of a group come together, with an object that watches over them (script $22 of the table) */
static void make_group(u16 group, u16 entry)
{
    W16(0x0B9E) = entry;
    if (!find_free_object()) return;
    u16 watcher = NewObject;
    fill_in(spawn_script(0x22));
    if (TestObjects) OBJ_TYPE(watcher) = 0xF8;
    OBJ_RANGE(watcher) = rom16(entry_word(ListKinds, entry));
    OBJ_42(watcher) = group;
    GROUP_OBJECT(group - 1) = watcher;
    for (u16 at = W16(GroupLists + (group - 1) * 2), number; (number = W16(at)) != 0; at += 2) {
        EntryNumber = number;
        W16(0x0B9C) = THING_STATE(number);
        if (THING_STATE(number) & 0x3FFF) continue;     /* it is there already */
        u16 member = (number - 1) * 8;
        make_by_kind(KIND(rom16(entry_word(ListKinds, member))), member);
    }
}

/* $BBB62F */
static void bring_in(u16 number)
{
    EntryNumber = number;
    u16 entry = (number - 1) * 8, what = rom16(entry_word(ListKinds, entry)), state = THING_STATE(number), group = GROUP(what);
    if (group != 0) Tmp32 = what & 0x1F00;
    W16(0x0B9C) = state;
    if (group == 0 || (state & 0x8000)) {               /* alone; also one that has left its group */
        if (!(state & 0x3FFF) && may_come(KIND(what), entry)) make_by_kind(KIND(what), entry);
    } else if (GROUP_OBJECT(group - 1) == 0 && may_come(KIND(what), entry)) make_group(group, entry);
}

/* $BBB5C4: once a frame */
void place_near_camera(void)
{
    u16 list = rom16(0xFE0000 + (u16)(LevelNumber * 2));
    if (list == 0) return;
    ListKinds = list; ListX = list + 2; ListY = list + 4; ListScripts = list + 6;
    u16 column = CameraX >> 8, row = CameraY >> 8;
    if (column != 0) column--;
    if (row != 0 && row <= 0x80) row--;                 /* the test is of the sign of row * 256 - 256 */
    Tmp32 = column;
    reg16(0x4202, row << 8 | GridColumns);
    u16 square = (u8)GridColumns * (u8)(row | GridColumns >> 8) + column, at;
    ASSUME(square < 192);
    at = SQUARE(square);
    if (at == 0) return;
    for (u16 number; (number = W16(LISTS + at)) != 0; at += 2) bring_in(number);
}
NATIVE(0xBBB5C4, place_near_camera, RTL, 0) { ASSUME(LevelNumber < 196); place_near_camera(); }

/* ---- letting go -------------------------------------------------------------------------------------------- */
static void forget_object(u16 number) { THING_STATE(number) &= STATE_KEPT; }    /* the place may be filled again */

/* $BBBB44: the object being run goes, if it is not part of a group. true = gone */
bool leave_place(void)
{
    u16 o = CurObject;
    if (OBJ_PLACE(o) != 0) {
        if (GROUP(OBJ_RANGE(o)) != 0) return false;
        forget_object(OBJ_PLACE(o));
    }
    remove_object();
    return true;
}
NATIVE(0xBBBB44, leave_place, RTL, C) { ASSUME(is_object(CurObject)); cpu.c = leave_place(); }

/* $BBBB6D, $BBBB7F: is the object being run far from the picture? The second also looks at its place */
bool is_far(void) { return !may_stay(0xF, CurObject); }
bool is_far_with_place(void) { return !may_stay(0x1, CurObject); }
/* A: the side of the view that was compared last ($B9E660 has a `bit` with it, but uses only V, which does not come from A) */
static u16 last_side_of_view(u16 margins)
{
    u32 m = 0xBBB93C + margins;
    u16 left = CameraX - rom16(m), right = left + rom16(m + 2), top = CameraY - rom16(m + 4), bottom = top + rom16(m + 6);
    u16 x = W16(0x72), y = W16(0x74);
    return left >= x ? left : right < x ? right : top >= y ? top : bottom;
}
NATIVE(0xBBBB6D, is_far, RTS, A | C)
{
    ASSUME(is_object(CurObject) && MARGINS(OBJ_RANGE(CurObject)) < 0x70);
    cpu.c = is_far();
    cpu.a = last_side_of_view(MARGINS(OBJ_RANGE(CurObject)) + GOING_OUT);
}
NATIVE(0xBBBB69, is_far_far, RTL, A | C) { native_is_far(); }
NATIVE(0xBBBB7F, is_far_with_place, RTS, C) { ASSUME(is_object(CurObject) && MARGINS(OBJ_RANGE(CurObject)) < 0x70); cpu.c = is_far_with_place(); }
NATIVE(0xBBBB7B, is_far_with_place_far, RTL, C) { native_is_far_with_place(); }

/* $BBBB8D: for objects that are not from the list: gone when far. true = gone */
bool remove_if_far(void)
{
    if (!is_far()) return false;
    remove_object();
    return true;
}
NATIVE(0xBBBB8D, remove_if_far, RTL, C) { ASSUME(is_object(CurObject) && MARGINS(OBJ_RANGE(CurObject)) < 0x70); cpu.c = remove_if_far(); }

/* ... after some frames of patience. true = the time is over */
static bool patience_is_over(u16 o)
{
    u16 left = OBJ_AWAY_TIME(o);
    if (left < 0x100) return true;
    OBJ_AWAY_TIME(o) = left - 0x100;
    return false;
}
static void renew_patience(u16 o) { if (OBJ_AWAY_TIME(o) != 0) W8(o + 0x5B) = W8(o + 0x5A); }

/* $BBBB99: nearly every object calls this in each frame. true = it is gone */
bool leave_if_far(void)
{
    u16 o = CurObject, number = OBJ_PLACE(o), kind = KIND(OBJ_RANGE(o));
    if (number == 0) {
        if (may_stay(kind, o)) { renew_patience(o); return false; }
        if (!patience_is_over(o)) return false;
        remove_object();
        return true;
    }
    if (GROUP(OBJ_RANGE(o)) != 0 && ((number & 0x8000) || !(THING_STATE(number) & 0x8000))) return false;   /* the group's watcher decides */
    if (!TestObjects || OBJ_TYPE(o) == 0x90 || OBJ_TYPE(o) == 0xF4) {
        if (may_stay(kind, o)) { renew_patience(o); return false; }
        if (!patience_is_over(o)) return false;
        if (place_is_watched(kind, o)) {                /* a stand-in without a picture keeps the place until it is out of view */
            remove_object();
            OBJ_TYPE(o) = 0xF0;
            OBJ_FRAME(o) = OBJ_FRAME_SHOWN(o) = OBJ_X(o) = OBJ_Y(o) = OBJ_STATE(o) = 0;
            return true;
        }
    }
    forget_object(number);
    remove_object();
    return true;
}
NATIVE(0xBBBB99, leave_if_far, RTL, C) { ASSUME(is_object(CurObject) && MARGINS(OBJ_RANGE(CurObject)) < 0x70); cpu.c = leave_if_far(); }

/* $BBBC59: type $F0, the stand-in. With +$2E set it waits +$42 frames first */
static void run_stand_in(void)
{
    u16 o = CurObject;
    if (OBJ_STATE(o) != 0) {
        if (--OBJ_42(o) != 0) return;
        OBJ_STATE(o) = 0;
    }
    if (place_is_watched(KIND(OBJ_RANGE(o)), o)) return;
    forget_object(OBJ_PLACE(o));
    clear_object();
}
NATIVE(0xBBBC59, run_stand_in, OBJ, 0) { ASSUME(is_object(CurObject) && MARGINS(OBJ_RANGE(CurObject)) < 0x70); run_stand_in(); }

/* $BBBCA3: a group's watcher. The group goes when all its members are far and no place of one of them is watched. */
static u16 group_list(void) { return W16(0x0B9C) = W16((u16)(GroupLists + (OBJ_42(CurObject) - 1) * 2)); }
static void dissolve_group(void)
{
    u16 watcher = CurObject;
    for (u16 at = W16(0x0B9C), number; (number = W16(at)) != 0; at += 2) {
        if (THING_STATE(number) & 0x8000) continue;
        CurObject = THING_STATE(number) & STATE_OBJECT;
        if (CurObject == 0) continue;
        ASSUME(is_object(CurObject));           /* an invented list may lie anywhere */
        forget_object(number);
        remove_object();
    }
    CurObject = watcher;
    GROUP_OBJECT(OBJ_42(watcher) - 1) = 0;
    clear_object();
}
static bool group_is_needed(void)
{
    for (int pass = 0; pass < 2; pass++)
        for (u16 at = W16(0x0B9C), number; (number = W16(at)) != 0; at += 2) {
            if (THING_STATE(number) & 0x8000) continue;
            u16 o = THING_STATE(number) & STATE_OBJECT, kind = KIND(OBJ_RANGE(o));     /* o may be 0: then this looks at low memory, like the original */
            if (pass == 0 ? may_stay(kind, o) : place_is_watched(kind, o)) return true;
        }
    return false;
}
static void watch_group(void)
{
    group_list();
    if ((!TestObjects || OBJ_TYPE(CurObject) == 0xF8) && group_is_needed()) return;
    dissolve_group();
}
static bool is_watcher(void) { return is_object(CurObject) && OBJ_42(CurObject) >= 1 && OBJ_42(CurObject) <= 32; }
NATIVE(0xBBBCA3, watch_group, RTL, 0) { ASSUME(is_watcher()); watch_group(); }
NATIVE(0xBBBC8D, end_group, RTL, 0) { ASSUME(is_watcher()); group_list(); dissolve_group(); }

/* $BBBD6B: the object being run is beaten: its place stays empty, and it leaves its group */
#define ThingsLeft       W16(0x19BA)
static bool beaten(bool contact)               /* `contact` is what the contact test said: only the way with a place loses it (asl), $BEBE7F hands on what is left */
{
    u16 o = CurObject;
    ThingsLeft--;
    if (GROUP(OBJ_RANGE(o)) == 0) return contact;
    OBJ_RANGE(o) &= ~0x1F00;
    if (OBJ_PLACE(o) == 0) return contact;
    THING_STATE(OBJ_PLACE(o)) |= 0x8000;
    return (u16)(OBJ_PLACE(o) - 1) >> 15;
}
NATIVE(0xBBBD6B, beaten, RTL, Y | C) { ASSUME(is_object(CurObject)); cpu.c = beaten(cpu.c); }

/* $BBBD8E, $BBBDA1: the lasting marks of a level while the Kongs are in a bonus room */
static void keep_marks(void) { for (int i = 0; i < 0x400; i += 2) W16(SAVED_STATES + i) = W16(STATES + i) & STATE_KEPT; }
void bring_back_marks(void) { for (int i = 0; i < 0x400; i += 2) W16(STATES + i) = W16(SAVED_STATES + i); }
NATIVE(0xBBBD8E, keep_marks, RTS, 0) { keep_marks(); }
NATIVE(0xBBBDA1, bring_back_marks, RTS, 0) { bring_back_marks(); }
