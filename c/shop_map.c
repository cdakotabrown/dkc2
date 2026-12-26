/* The maps: which places and roads there are, the Kongs' way along a road, the signs, arrows and names. docs/shop.md
 *
 * The map's frame ($B48368) is c/shop_mapframe.c, what a level has changed on the map ($B480CD with $B4B208) c/level_report.c: both can end with a jump
 * into another mode. All they call is here. */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"

/* a word of a place's description or a road; ROM, except for the three places that do not exist (address 0) */
static u16 word(u16 at) { return mem16(0xB40000 + at); }
#define PLACE_STATE(p)   W16(PLACES + (p) * 4)          /* low byte: state, high byte: kind */
#define PLACE_RECORD(p)  W16(PLACES + (p) * 4 + 2)
#define ROAD_OPEN(r)     W16(ROADS + (r) * 4)

/* ---- progress as bits -------------------------------------------------------------------------------------- */

/* $B4AED3, $B4AEC3: what a level reported ($06CF-); $B4AEAF: also the state of the talk screens ($064E-$0671) */
void clear_new_ways(void) { for (int i = 0; i <= 0x62; i++) W8(0x06CF + i) = 0; }
NATIVE(0xB4AED3, clear_new_ways, RTS, X | C) { clear_new_ways(); }
NATIVE(0xB49BDC, clear_new_ways_far, RTL, 0) { clear_new_ways(); }
static void clear_line_table(void) { for (int i = 0; i <= 0xC0; i++) W8(0x06CF + i) = 0; }
NATIVE(0xB4AEC3, clear_line_table, RTS, X) { clear_line_table(); }
void clear_talk_state(void)
{
    clear_line_table();
    for (int i = 0; i < 18; i++) W16(0x064E + i * 2) = 0;
}
NATIVE(0xB4AEAF, clear_talk_state, RTL, X) { clear_talk_state(); }

static void point_to_bits(u16 at) { W8(0x00D0) = 0x7E; TextFrom = at; }
/* $B480B2 */
static void clear_bits(u16 at, u16 words)
{
    point_to_bits(at);
    for (u16 i = 0; i < words; i++) W16(at + i * 2) = 0;
    W16(0x0650) = 0;
}
NATIVE(0xB480B2, clear_bits, RTS, 0) { ASSUME(cpu.a - 1u < 16 && cpu.y >= 0x2000 && cpu.y < 0xFF00); clear_bits(cpu.y, cpu.a); }

/* $B4B18F: the roads, from a bit for each to 4 bytes: open or not, and the address of the road (table at $B4E6D8) */
static void unpack_roads(u16 count)
{
    point_to_bits(ROAD_BITS);
    u16 bits = 0;
    for (u16 i = 0; i < count; i++) {
        if (i % 16 == 0) bits = W16(ROAD_BITS + i / 16 * 2);
        ROAD_OPEN(i) = bits & 1;
        W16(ROADS + i * 4 + 2) = rom16(0xB4E6D8 + i * 2);
        bits >>= 1;
    }
    W16(0x0650) = 0; W16(0x0652) = bits; W16(0x064E) = (count - 1) / 16 * 2; W16(0x0656) = (count - 1) % 16 + 1; W16(0x0658) = 0x7EB4;
}
NATIVE(0xB4B18F, unpack_roads, RTS, 0) { ASSUME(cpu.a == ROAD_COUNT); unpack_roads(cpu.a); }

/* $B4B4D3: the places, from two bits for each to 4 bytes (table at $B4CF4B). One that is done loses its kind: 0, or 2 if nothing is left to be found there. */
static void unpack_places(u16 count)
{
    point_to_bits(PLACE_BITS);
    u16 bits = 0;
    for (u16 i = 0; i < count; i++) {
        if (i % 8 == 0) bits = W16(PLACE_BITS + i / 8 * 2);
        u16 state = bits & 3, kind = state == 3 ? 2 : state == 2 ? 0 : rom8(0xB4CF4B + i * 3);
        PLACE_STATE(i) = kind << 8 | state;
        PLACE_RECORD(i) = rom16(0xB4CF4C + i * 3);
        bits >>= 2;
    }
    W16(0x0650) = 0; W16(0x0652) = bits; W16(0x064E) = (count - 1) / 8 * 2; W16(0x0656) = (count - 1) % 8 + 1; W16(0x0658) = 0x7EB4;
}
NATIVE(0xB4B4D3, unpack_places, RTS, 0) { ASSUME(cpu.a == PLACE_COUNT); unpack_places(cpu.a); }

/* $B4B0CF: both back into bits. The bits come in at the top of a word; 108 roads fill the last word only by three quarters, and it is turned to its place through the
 * carry flag: four bits that belong to no road are left over from the word before. */
static u16 rotate_in(u16 w, bool *carry) { u16 r = w >> 1 | *carry << 15; *carry = w & 1; return r; }
static void pack_progress(void)
{
    u16 w = 0, at = ROAD_BITS;
    bool c = false;
    for (int i = 0; i < ROAD_COUNT; i++) {
        c = ROAD_OPEN(i) & 1;
        w = rotate_in(w, &c);
        if (i % 16 == 15) { W16(at) = w; at += 2; }
    }
    for (int i = 0; i < 16 - ROAD_COUNT % 16; i++) w = rotate_in(w, &c);
    W16(at) = w;

    w = 0; at = PLACE_BITS;
    for (int i = 0; i < PLACE_COUNT; i++) {
        w = w >> 2 | (PLACE_STATE(i) & 3) << 14;
        if (i % 8 == 7) { W16(at) = w; at += 2; }
    }
    point_to_bits(PLACE_BITS);
    W16(0x0650) = 8; W16(0x0652) = w; W16(0x0656) = 0;
}
NATIVE(0xB4B0CF, pack_progress, RTS, 0) { pack_progress(); }

/* $B4B3B8: a place that is hidden can be seen from now on */
void open_place(u16 place)
{
    SpriteAt = PLACES + place * 4;
    if (W8(SpriteAt) == 0) W8(SpriteAt) = 1;
}
NATIVE(0xB4B3B8, open_place, RTS, X | Y | C) { ASSUME(W8(0x00CA) == 0x7E && cpu.a < 0x800); open_place(cpu.a); cpu.c = 0; }

/* $B4B3AB: the Kongs stay where they are */
static void do_not_walk(void) { WayFlags |= NO_WALK; RoadPoint = MapPlaceNext = 0; }
NATIVE(0xB4B3AB, do_not_walk, RTS, Y | C) { do_not_walk(); }

/* $B4B42D */
static void forget_road(void)
{
    RoadPoint = RoadNumber = 0;
    WayFlags &= FLYING | NO_WALK | LEAVE_FOR_MAP;
}
NATIVE(0xB4B42D, forget_road, RTS, 0) { forget_road(); }

/* $B4B3CD */
static void clear_map(void)
{
    clear_bits(PLACE_BITS, 16);
    clear_bits(ROAD_BITS, 16);
    W16(0x0652) = 0;
    clear_new_ways();
    MapNumber = MapPlace = 0;
    forget_road();
}
NATIVE(0xB4B3CD, clear_map, RTS, 0) { clear_map(); }

/* $B48000: a new game. The first level of each world is open; the world itself is not. */
static void new_game(void)
{
    W8(0x00CA) = 0x7E;
    KremCoins = BananaCoins = HeroCoins = 0;
    CoinsToBeat = rom16(0xB4BEE7);
    LostWorldWon = 0;
    W8(0x08FC) = W8(0x08FA) = W8(0x08FB) = 0;
    MapNumber = MapPlace = IslandPlace = 0;
    W16(0x064A) = W16(0x064B) = 0;
    W16(0x067F) = W16(0x07B0) = 0;
    for (int i = 0; i < 39; i++) W8(0x08D2 + i) = 0;    /* ... to $08F8: what was paid and learned in each world */
    W16(0x0683) = 0;
    ShowIslandWait = 0x0070;
    NextMapY = RoadPoint = 0;
    TextFlags = WayFlags = TalkFlags = 0;
    clear_new_ways();
    clear_bits(PLACE_BITS, 16);
    clear_bits(ROAD_BITS, 8);
    clear_map();
    unpack_roads(ROAD_COUNT);
    unpack_places(PLACE_COUNT);
    for (int i = 0; i < 8; i++) open_place(rom16(0xB4C460 + i * 2));
    pack_progress();
}
NATIVE(0xB48000, new_game, RTL, 0) { new_game(); }

/* $B4AE58: more large coins than the next one in the list has: the one after that is next */
void beat_next_rank(void)
{
    if (HeroCoins == 0 || (u16)(HeroCoins - 1) < CoinsToBeat) return;
    u16 first = rom16(0xB4BED7), second = rom16(0xB4BEDF);
    CoinsToBeat = CoinsToBeat == first ? 99 : CoinsToBeat == second ? first : second;
}
NATIVE(0xB4AE58, beat_next_rank, RTS, 0) { beat_next_rank(); }

/* $B4BB03: for each of the 7 worlds of the island: levels with bonus rooms << 8 | something still to be found there */
static void count_rooms_of_worlds(void)
{
    for (int world = 0; world < 7; world++) {
        u16 list = rom16(0xB4CE29 + world * 2), level;
        W16(0x0674) = 0;
        for (; (level = rom8(0xB40000 + list)) != 0; list++) W16(0x0674) |= bonus_rooms(level);
        W16(WORLD_ROOMS + world * 2) = W16(0x0674);
    }
    W16(0x0650) = 0;
}
NATIVE(0xB4BB03, count_rooms_of_worlds, RTS, 0) { count_rooms_of_worlds(); }

/* $B4BB40: are the large coins of all levels of the world found on whose place of the island the Kongs stand? */
static bool all_coins_of_world(void)
{
    u16 list = rom16(0xB4CE29 + MapPlace * 2), level;
    for (; (level = rom8(0xB40000 + list)) != 0; list++) if (!stage_bit(COIN_FOUND, level)) return false;
    return true;
}
NATIVE(0xB4BB40, all_coins_of_world, RTS, A | Z) { ASSUME(MapPlace < 7); cpu.a = all_coins_of_world(); cpu.z = cpu.a == 0; }

/* ---- the picture's place ------------------------------------------------------------------------------------- */

/* $B4AFC3: the camera of the next frame: the Kongs in the middle, inside the map */
static u16 clamp(u16 v, u16 low, u16 high) { return v < low ? low : v >= high ? high : v; }
static void follow_kongs(void)
{
    if (ShowIsland) {                                   /* a new game: waits, then one line down in each frame until the Kongs are in the middle */
        if (ShowIslandWait != 0) { ShowIslandWait--; return; }
        NextMapY++;
        if ((u16)(NextMapY + 0x70) != KongMapY) return;
        ShowIsland = 0;
    }
    NextMapX = clamp(KongMapX, MapLeft, MapRight) - 0x80;
    NextMapY = clamp(KongMapY, MapTop, MapBottom) - 0x70;
}
NATIVE(0xB4AFC3, follow_kongs, RTS, 0) { follow_kongs(); cpu.m = 0; }

/* $B4AFAD: from the scene in which the ship is left (area loader, a step of scene 1, probably) */
static void show_island_first(void)
{
    NextMapY = 0;
    ShowIsland = 1;
    W8(0x064B) = 0;
    ShowIslandWait = 0x0172;
}
NATIVE(0xB4AFAD, show_island_first, RTL, 0) { show_island_first(); }

/* $B489ED: the camera's limits of this map, and how fast one walks */
static void enter_map(void)
{
    W16(0x0699) = 0x14E0;                               /* where the moving tiles of the signs come from, bank $FC */
    TextFlags &= NAME_KEPT;
    if (MapNumber == 0) MapPlace = IslandPlace;
    u16 map = rom16(0xB4C25E + MapNumber * 2);
    MapLeft = word(map); MapRight = word(map + 2); MapTop = word(map + 4); MapBottom = word(map + 6);
    follow_kongs();
    WalkSpeed = WayFlags & FLYING ? 5 : 3;
}
NATIVE(0xB489ED, enter_map, RTL, 0) { ASSUME(MapNumber < 15); enter_map(); }

/* $B49C2A: the Kongs stand on their place */
static void put_kongs_on_place(void)
{
    u16 record = PLACE_RECORD(MapPlace);
    KongMapX = word(record + PL_X);
    KongMapY = word(record + PL_Y);
}
NATIVE(0xB49C2A, put_kongs_on_place, RTL, 0) { ASSUME(MapPlace < PLACE_COUNT && PLACE_RECORD(MapPlace) >= 0x8000); put_kongs_on_place(); }

/* ---- walking ------------------------------------------------------------------------------------------------- */
/* A road: a byte with the number of its lines, 2 bytes for the Kongs' priority there..., from +5 on its points (x, y), one more than lines.
 * RoadPoint - 0 is the point where the line begins that is walked now; backwards it is the one where it ends. */

/* $B4B029: a new line: its width and height, and what is needed to go along it one pixel after the other */
static void start_line(void)
{
    TextFlags &= ~NEXT_POINT;
    bool back = TextFlags & ROAD_BACKWARDS;
    u16 near_ = RoadPoint + 5, far_ = RoadPoint + 9, from = back ? far_ : near_, to = back ? near_ : far_;
    s16 dx = word(to) - word(from), dy = word(to + 2) - word(from + 2);
    WalkWidth = dx < 0 ? -dx : dx;
    WalkXStep = dx < 0 ? -1 : 1;
    WalkHeight = dy < 0 ? -dy : dy;
    WalkYStep = dy < 0 ? -1 : 1;
    if (WalkWidth == WalkHeight)     { WalkError = 1;               WalkErrorStep = 0; }
    else if (WalkWidth > WalkHeight) { WalkError = WalkWidth >> 1;  WalkErrorStep = WalkHeight; }
    else                             { WalkError = WalkHeight >> 1; WalkErrorStep = WalkWidth; }
}
static bool on_road(void) { return RoadPoint >= 0x8000 && RoadPoint < 0xFFF0; }
NATIVE(0xB4B029, start_line, RTS, 0) { ASSUME(on_road() && cpu.db == 0xB4); start_line(); }
NATIVE(0xB4B025, start_line_far, RTL, 0) { ASSUME(on_road() && cpu.db == 0xB4); start_line(); }

/* $B4AEE3, after each pixel: is this the end of the line, or of the road? The two halves of one world (maps 4 and 9) are joined by two roads: their ends
 * lead to a place of the other map. $0650 is what is left to walk in this frame. */
static void go_to_other_half(u16 place, u16 map)
{
    MapPlace = place;
    MapNumber = map;
    WayFlags |= LEAVE_FOR_MAP;
    set_brightness(0x810F);
}
static void look_for_end_of_line(void)
{
    u16 end = RoadPoint + (TextFlags & ROAD_BACKWARDS ? 5 : 9);
    if (KongMapX != word(end) || KongMapY != word(end + 2)) return;
    if (--RoadPointsLeft != 0) {
        RoadPoint += TextFlags & ROAD_BACKWARDS ? -4 : 4;
        TextFlags |= NEXT_POINT;
    } else {
        RoadPoint = MapPlaceNext = 0;
        TextFlags &= ~ROAD_BACKWARDS;
        switch (MapPlace) {
        case 0x4E: go_to_other_half(0x44, 4); break;
        case 0x4F: go_to_other_half(0x52, 4); break;
        case 0x44: go_to_other_half(0x4E, 9); break;
        case 0x52: go_to_other_half(0x4F, 9); break;
        default:   WayFlags &= ~LEAVE_FOR_MAP;
        }
    }
    W16(0x0650) = 1;
}
NATIVE(0xB4AEE3, look_for_end_of_line, RTS, 0) { ASSUME(on_road() && cpu.db == 0xB4); look_for_end_of_line(); }

/* ---- signs and arrows ------------------------------------------------------------------------------------------- */

/* $B4B62D: the word of OAM's high bits that holds the sprite at SpriteAt (also to $0654); returns 2 * its place among the 8 there */
static u16 high_bits_at(u16 *shift)
{
    u16 sprite = (u16)(SpriteAt - OAM_BUFFER) >> 2, at = sprite >> 2 & 0xFE;
    W16(0x0654) = W16(0x0400 + at);
    *shift = (sprite & 7) * 2;
    return at;
}
NATIVE(0xB4B62D, high_bits_at, RTS, A | X | Y) { cpu.y = high_bits_at(&cpu.a); }
/* the ninth bit of x: the sprite sticks out of the picture on the left */
static void set_left_of_picture(void)
{
    u16 shift, at = high_bits_at(&shift);
    W16(0x0400 + at) = rom16(0xB4B571 + shift) | W16(0x0654);
}
/* the next lower sprite's size bit; behind the lowest one of a word comes the highest of the word before */
static void next_size_bit(void)
{
    bool c = false;
    SizeBits = rotate_in(SizeBits, &c);
    SizeBits = rotate_in(SizeBits, &c);
    if (SizeBits != 0) return;
    SizeBits = rotate_in(SizeBits, &c);
    SizeWord -= 2;
}
/* into the picture's 256 x 224 pixels, or up to 15 pixels out of it to the left or top */
static bool in_picture(u16 v, u16 size) { return v < size || v >= 0xFFF1; }

/* $B4B64F: the sign of a place, by its kind */
static void draw_place(u16 kind, u16 record)
{
    W16(0x064E) = kind;
    u16 y = word(record + PL_Y) - NextMapY;
    if (!in_picture(y, 0xE0)) return;
    W16(0x0652) = y;
    u16 x = word(record + PL_X) - NextMapX;
    if (!in_picture(x, 0x100)) return;
    if (x & 0x8000) set_left_of_picture();
    u16 priority = word(record + PL_PRIORITY - 1) & 0x3000;
    W16(0x0650) = priority;
    put_sprite((y & 0xFF) << 8 | (x & 0xFF), (rom16(0xB4C491 + kind) & 0xCFFF) | priority);
    SpritesLeft--;
    W16(SizeWord) |= SizeBits;                          /* 16 x 16 */
    next_size_bit();
}
NATIVE(0xB4B64F, draw_place, RTS, Y)
{
    ASSUME(cpu.a <= PLACE_BOSS && !(cpu.a & 1) && cpu.x >= 0x8000 && cpu.x < 0xFFF0);
    ASSUME(SpriteAt >= OAM_BUFFER && SpriteAt < 0x0400 && W8(0x00CA) == 0x7E);       /* from $03FC down, at most 24 signs */
    ASSUME(SizeWord >= 0x0400 && SizeWord < 0x0420);
    draw_place(cpu.a, cpu.x);
}

/* $B4B591: a list of small sprites with one look, drawn like the signs where they are in the picture (up to 7 pixels out of it to the left or top): a byte with
 * their number, the look (a word), and from +9 on x and y in the map for each. Nothing calls it and no such list was found: never seen running; compared only
 * with invented states. */
static u16 draw_sprite_list(u16 list)
{
    W16(0x0656) = word(list) & 0xFF;
    u16 look = word(list + 1);
    W16(0x064E) = look;
    do {
        u16 y = word(list + 11) - NextMapY;
        if (y < 0xE0 || y >= 0xFFF9) {
            W16(0x0652) = y;
            u16 x = word(list + 9) - NextMapX;
            if (x < 0x100 || x >= 0xFFF9) {
                W16(0x0650) = x;
                if (x & 0x8000) set_left_of_picture();
                put_sprite((y & 0xFF) << 8 | (x & 0xFF), look);
                SpritesLeft--;
                next_size_bit();
            }
        }
        list += 4;
    } while (--W16(0x0656) != 0);
    return list;
}
NATIVE(0xB4B591, draw_sprite_list, RTS, X | Y | C | Z | N | V)          /* all but A and X come back as they were (php, phy) */
{
    /* a list in the bank, with at least one sprite (0 would be 65536, read round the bank), and room for all of them in the buffer of sprites */
    ASSUME((cpu.x < 0x1B00 || (cpu.x >= 0x8000 && cpu.x < 0xF000)) && !cpu.xf && mem8(0xB40000 + cpu.x) != 0);    /* the bank's ROM, or the RAM seen in it */
    ASSUME(W8(0x00CA) == 0x7E && SpriteAt <= 0x03FC && SpriteAt >= OAM_BUFFER + 4 * (mem8(0xB40000 + cpu.x) - 1));
    /* not a list in memory that reaches the stack page: the original would read what it has pushed itself there (php, phy, phb, and $B4B62D's `pha`), and the
     * C pushes nothing. Seen with invented lists at $0028 and $0035 of more than 107 sprites: their y came from $01F0 (W0652 differed). No such list exists. */
    ASSUME(cpu.x >= 0x0200 || cpu.x + 12 + 4 * (mem8(0xB40000 + cpu.x) - 1) < 0x0100);
    cpu.x = draw_sprite_list(cpu.x);
}

/* $B4B6F9: small arrows round the place where the Kongs stand, one for each road that is open. They have sprites of their own from $02EC on, a word per picture
 * of the table at $B4C4A3: x, y, look. */
static void draw_arrows(u16 record)
{
    u16 kept = SpriteAt;
    SpriteAt = 0x02EC;
    u16 y = word(record + PL_Y) - NextMapY;
    if (in_picture(y, 0xE0)) {
        W16(0x0656) = y;
        u16 x = word(record + PL_X) - NextMapX;
        if (in_picture(x, 0x100)) {
            W16(0x0650) = x;
            if (x & 0x8000) set_left_of_picture();
            u16 ways = word(record + PL_WAYS), neighbour = record + PL_NEIGHBOURS;
            for (int left = 4; left != 0; left--, ways >>= 1) {
                if (!(ways & 1)) continue;
                ASSUME(word(neighbour + 2) < ROAD_COUNT);
                if (ROAD_OPEN(word(neighbour + 2)) != 0) {
                    u32 arrow = 0xB4C4A3 + (left - 1) * 4;
                    u8 ax = rom8(arrow) + x, ay = rom8(arrow + 1) + y;
                    W8(0x0654) = ax;
                    put_sprite(ay << 8 | ax, rom16(arrow + 2));
                    next_size_bit();
                    SpritesLeft--;
                }
                neighbour += 4;
            }
            W16(0x0652) = 0;
            W16(0x064E) = ways;
        }
    }
    SpriteAt = kept;
}
NATIVE(0xB4B6F9, draw_arrows, RTS, Y)
{
    ASSUME(cpu.x >= 0x8000 && cpu.x < 0xFFE0 && W8(0x00CA) == 0x7E);
    draw_arrows(cpu.x);
}

/* ---- the name ----------------------------------------------------------------------------------------------------- */
/* A name is a word (its length in the low byte) and its letters, upper case. Each letter is 8 x 16 pixels: two tiles from $FC0660 on (table of letters at $B4C4B3),
 * copied to $7E3E00, and two sprites in $7E3A00 that the map copies to the front of the sprite buffer in every frame. Behind the name come up to three signs, as if they
 * were letters: "!" all bonus rooms found, a small one and "@" for the large coin. Five letters are made in a frame; 999 when the map begins. */
enum { NAME_TILES = 0x3E00, NAME_SPRITES = 0x3A00, SIGN_ROOMS = 0x21, SIGN_COIN = 0x22, SIGN_COIN_2 = 0x40, ROOMS_FOUND = 0x0080, COIN_1 = 0x0100, COIN_2 = 0x0400 };

/* $B4B8E0 */
static void make_name(u16 text, u16 level)
{
    W16(0x066E) = level;
    u16 from, left, to, tile, place, tiles;             /* in the original at $CB, $0650, $CE, $0654, $0652, Y */
    if (TextFlags & NAME_HALF_MADE) {
        from = NameFrom; left = NameLeft; to = NameTo; tile = NameTile; place = NamePlace; tiles = NameTiles;
    } else {
        TextFlags |= NAME_HALF_MADE;
        u16 head = word(rom16(0xB4C25E + MapNumber * 2) + 12);
        if (OtherLanguage) {                            /* the French name stands behind the English one */
            W16(0x066C) = word(text) & 0xFF;
            text += W16(0x066C) + 2;
        }
        u8 length = word(text), width = length, signs = length;
        W8(0x0650) = length;
        u16 rooms = MapNumber == 0 ? W16(WORLD_ROOMS + MapPlace * 2) : bonus_rooms(level);
        if (rooms != 0 && (rooms & 0xFF) == 0) { width++; signs++; TalkFlags |= ROOMS_FOUND; }
        if (MapNumber == 0 ? all_coins_of_world() : stage_bit(COIN_FOUND, level)) { width += 3; signs += 2; TalkFlags |= COIN_1 | COIN_2; }
        W8(0x0682) = signs * 2;
        width *= 8;
        place = (head & 0xFF) << 8 | (u8)(0xFF - width) >> 1;       /* the middle of the line; its height is in the map's description */
        from = text + 2; left = W16(0x0650); to = NAME_SPRITES; tile = 0x2B; tiles = NAME_TILES;
    }
    u16 at_once = TextFlags & NAME_AT_ONCE ? 999 : 5;
    TextFlags &= ~NAME_AT_ONCE;
    W8(0x00D0) = 0x7E;

    for (u16 letter = word(from) & 0xFF;;) {
        ASSUME(letter < 0x60);                          /* upper case only */
        if (letter < 0x21) {                            /* a space takes no sprite */
            W8(0x0682) -= 2;
        } else {
            u32 rom = 0xFC0000 | (u16)(rom8(0xB4C4B3 + letter - 0x21) * 64 + 0x0660);
            for (int i = 0; i < 64; i++) W8(tiles + i) = rom8(rom + i);
            tiles += 64;
            W16(to) = place;               W16(to + 2) = 0x3C00 | tile++;
            W16(to + 4) = place + 0x0800;  W16(to + 6) = 0x3C00 | tile++;
            to += 8;
        }
        place += 8;
        from++;
        if (--left == 0) {
            if (TalkFlags & ROOMS_FOUND)  { TalkFlags &= ~ROOMS_FOUND; letter = SIGN_ROOMS; }
            else if (TalkFlags & COIN_1)  { TalkFlags &= ~COIN_1; place += 8; letter = SIGN_COIN; }
            else if (TalkFlags & COIN_2)  { TalkFlags &= ~COIN_2; letter = SIGN_COIN_2; }
            else break;
            left = 1;
            continue;
        }
        if (--at_once == 0) break;
        letter = word(from) & 0xFF;
    }
    W16(0x00CB) = from; W16(0x0650) = left; TextFrom = to; W16(0x0654) = tile; W16(0x0652) = place; W16(0x0656) = at_once;
    if (left != 0) {
        NameFrom = from; NameLeft = left; NameTo = to; NameTile = tile; NamePlace = place; NameTiles = tiles;
    } else {
        NameSizes++;                                    /* the tiles go to VRAM in the next vblank */
        TextFlags &= ~NAME_HALF_MADE;
    }
}
NATIVE(0xB4B8E0, make_name, RTS, 0)
{
    ASSUME(MapNumber < 15 && MapPlace < PLACE_COUNT && (MapNumber != 0 || MapPlace < 7) && cpu.x >= 0x8000 && W8(0x00CD) == 0xB4);
    if (TextFlags & NAME_HALF_MADE) ASSUME(NameLeft != 0 && NameLeft < 40 && NameTiles >= NAME_TILES && NameTiles < 0x5000 && NameTo >= NAME_SPRITES && NameTo < NAME_TILES);
    make_name(cpu.x, cpu.a);
}
/* $B4B8C6: of the place where the Kongs stand */
static void make_name_of_place(void)
{
    u16 record = PLACE_RECORD(MapPlace);
    make_name(word(record + PL_NAME), word(record + PL_LEVEL));
}
NATIVE(0xB4B8C6, make_name_of_place, RTS, 0)
{
    ASSUME(MapNumber < 15 && MapPlace < PLACE_COUNT && (MapNumber != 0 || MapPlace < 7) && PLACE_RECORD(MapPlace) >= 0x8000 && W8(0x00CD) == 0xB4);
    if (TextFlags & NAME_HALF_MADE) ASSUME(NameLeft != 0 && NameLeft < 40 && NameTiles >= NAME_TILES && NameTiles < 0x5000 && NameTo >= NAME_SPRITES && NameTo < NAME_TILES);
    /* as make_name() asks of X: a place's record comes from the map's lists in the ROM and names a text in the ROM of bank $B4. With an invented record the "text"
     * can lie below $8000, in work memory that the routine itself writes while it reads, and in the hardware registers */
    ASSUME(word(PLACE_RECORD(MapPlace) + PL_NAME) >= 0x8000);
    make_name_of_place();
    cpu.db = 0xB4;
}

/* $B48360: a road, by its address in ROADS, is open. Called for the five roads $59, $5C, $5F, $62, $65 when all five levels of the lost world are won
 * and the map does not show that yet ($B48126, in the part of $B480CD that is not C). Leaves the address in SpriteAt. */
static void open_road_at(u16 road)
{
    SpriteAt = road;
    W16(road) = 1;
}
NATIVE(0xB48360, open_road_at, RTS, A | C) { ASSUME(W8(0xCA) == 0x7E && cpu.a >= 0x2000); open_road_at(cpu.a); cpu.a = 1; }    /* C is kept */   /* $CA: $B480D4 sets it; the callers have addresses in ROADS */
