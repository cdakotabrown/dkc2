/* A frame of a map ($B48368, called by the frames of the island and of a world, c/level_mapframes.c): what goes to the picture while it is
 * off, the signs, the Kongs' walk along a road, the choice of a place, and the codes. A code ends it with a jump (leave_to, c/game.h): the three
 * codes are here, too ($B4B4B3, $B4B43D, $B4B48D). What it calls is c/shop_map.c. docs/shop.md, "A frame of a map". */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"

#define BrightnessFade  W16(0x0512)         /* Brightness and FadeStep as one word; bit 15: it gets darker */
#define FadeStep        W8(0x0513)
#define NextFrame       W16(0x0020)
#define NextMode        W16(0x0024)
#define SignTiles       W16(0x0699)         /* bank $FC: the picture of the signs that is shown now, one of 16 */
#define SignWait        W16(0x0697)         /* frames to the next one */
#define BlinkWait       W16(0x069F)         /* frames until the arrows go on or off */
#define ARROWS_ON       0x0020              /* TextFlags */
#define SIGNS_TO_SEND   0x0010
#define CODE_MATCHES    0x0008              /* what was pressed so far is the beginning of a code */
#define Presses         W16(0x065E)         /* a code: 2 * the buttons pressed so far while L and R are held (AfterText on the talk screens) */
#define PRESSED(i)      W16(0x06CF + (i))   /* ... and which (the place of a level's report, which is empty by now) */
#define LeftToCompare   W16(0x065C)
#define CodeRoutine     W16(0x065A)
#define PlacesLeft      W16(0x065A)
#define ListAt          W16(0x00CB)         /* a 24-bit pointer; $CD is $B4 while a map is shown */
#define StepsLeft       W16(0x0650)         /* pixels still to walk in this frame */
#define TrailWrite      W16(0x07A3)         /* 11 places of 4 bytes, $0733-$075E, where the first Kong was: the second one is there 10 frames later */
#define TrailRead       W16(0x07A1)
#define TurnWait        W16(0x0683)         /* contest: frames until the map goes dark for the other player */
#define FightOpens      W16(0x07B0)         /* frames until the way to the last fight is shown as open */
#define KONG_X(k)       W16((k) + 0x06)
#define KONG_Y(k)       W16((k) + 0x0A)
#define KONG_LOOK(k)    W16((k) + 0x12)     /* bit 14: mirrored; bits 12-13: priority */
enum { TRAIL = 0x0733, TRAIL_END = 0x075F, NAME_SPRITES = 0x3A00, NAME_TILES = 0x3E00 };
enum { MAPS = 0xC25E /* 15 addresses */, CODES = 0xCF21 /* addresses, 0 ends them; a code: its routine, the buttons, 0 */,
       MILL_COLOURS = 0xFD1C2A /* 3 colours */, LAVA_COLOURS = 0xFD2160 /* 2, 2 and 4 colours */, RANK_COINS = 0xB4BED7 };
enum { CODE_BACK_TO_ISLAND = 0xB4B3, CODE_OPEN_ALL = 0xB43D, CODE_LIVES_AND_COINS = 0xB48D, MODE_SAVED_MAP = 0x87D9, FRAME_OF_MODE = 0x8608 };
enum { PAD_L_R = 0x0030, PAD_SELECT_L = 0x2020, PAD_ALL_BUT_SELECT_L = 0xDFDF };

static void near(u32 at, u16 to) { original_at(at, 0xB40000 | to, RTS); }
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static u16 word(u16 at) { return mem16(0xB40000 + at); }
static u16 list_word(void) { return mem16(0xB40000 | ListAt); }
static bool map_is_busy(void) { return ShowIsland != 0 || FightOpens != 0 || (MapState & 0x0005) || (TalkFlags & 0x2000); }
static void darken(u8 db) { cpu.db = db; set_brightness(0x810F); }

/* ---- the codes: Select and L held on a map, and buttons pressed one after the other ---- */

static void back_to_saved_map(void) { cpu.m = cpu.xf = 0; cpu.a = FRAME_OF_MODE; leave_to(WAIT_FOR_FRAME_DB); }

/* $B4B4B3, the only code in the list: back to the island, to its first place */
static void code_back_to_island(void)
{
    MapNumber = IslandPlace = MapPlace = 0;
    far(0xB4B4BC, 0x80897C);                                /* read_pads_far */
    near(0xB4B4C0, 0xB42D);                                 /* forget_road */
    clear_talk_state();
    NextMode = MODE_SAVED_MAP;
    back_to_saved_map();
}
NATIVE(0xB4B4B3, code_back_to_island, JMP, 0) { code_back_to_island(); }

/* $B4B43D, in no list: every place is open, every road, too. Never seen running */
static void code_open_all(void)
{
    W8(0x00D0) = 0x7E;
    for (int i = 0; i < 16; i++) W16(PLACE_BITS + i * 2) = 0x5555;
    for (int i = 0; i < 16; i++) W16(ROAD_BITS + i * 2) = 0xFFFF;
    TextFrom = ROAD_BITS; W16(0x0650) = 0; W16(0x0652) = 0;
    near(0xB4B476, 0xB42D);                                 /* forget_road */
    far(0xB4B479, 0x80897C);                                /* read_pads_far */
    clear_talk_state();
    NextMode = MODE_SAVED_MAP;
    back_to_saved_map();
}
NATIVE(0xB4B43D, code_open_all, JMP, 0) { code_open_all(); }

/* $B4B48D, in no list: 50 lives and 99 banana coins. Never seen running */
static void code_lives_and_coins(void)
{
    clear_new_ways();
    Lives = 50;
    BananaCoins = 99;
    NextMode = MODE_SAVED_MAP;
    near(0xB4B4A1, 0xB42D);                                 /* forget_road */
    far(0xB4B4A4, 0x80897C);                                /* read_pads_far */
    clear_talk_state();
    back_to_saved_map();
}
NATIVE(0xB4B48D, code_lives_and_coins, JMP, 0) { code_lives_and_coins(); }

/* The buttons are kept in the order they were pressed, one at a time, and compared with each code of the list. A code that is complete is run
 * and does not come back; a button that fits none, or the 21st, begins anew. */
static void look_for_code(void)
{
    if (TurnWait == 0 && (PadHeld & PAD_SELECT_L) == PAD_SELECT_L) {
        u16 held = PadHeld & PAD_ALL_BUT_SELECT_L, pressed = PadPressed & PAD_ALL_BUT_SELECT_L;
        if (held == 0 || (held & (held - 1)) != 0 || pressed == 0) return;      /* nothing, or two buttons at once */
        u16 n = Presses;
        PRESSED(n) = pressed;
        if (n < 0x28) {
            Presses += 2;
            LeftToCompare = Presses >> 1;
            for (ListAt = CODES; list_word() != 0; ListAt += 2) {
                u16 code = list_word(), i = 0;
                bool differs = false;
                while (word(code + 2 + i) != 0) {
                    if (word(code + 2 + i) != PRESSED(i)) { differs = true; break; }
                    i += 2;
                    if (--LeftToCompare == 0) {
                        TextFlags |= CODE_MATCHES;
                        if (word(code + 2 + i) != 0) return;                    /* so far, so good */
                        break;
                    }
                }
                if (differs) continue;                                           /* LeftToCompare is not set anew: the list has one code */
                if (i != Presses) return;
                W8(0x064B) = 1;
                CodeRoutine = word(list_word());
                /* `jsr ($065A)`; behind it stand a screen off and the mode of the saved map, for a code that comes back. No code does. */
                ASSUME(CodeRoutine == CODE_BACK_TO_ISLAND);                     /* the list in the ROM has no other */
                call_near(0xB485FB);
                leave_to(0xB40000 | CodeRoutine);
            }
        }
    }
    Presses = 0;
    clear_new_ways();
    TextFlags &= ~CODE_MATCHES;
}

/* ---- what the picture needs while it is off ---- */

static void dma_to_vram(u16 from, u8 bank, u16 size)
{
    reg8(0x4300, 0x01); reg8(0x4301, 0x18);
    reg16(0x4302, from); reg8(0x4304, bank);
    reg16(0x4305, size); reg8(0x4307, 0);
    reg8(0x420B, 0x01);
}
/* Colours that move: the mill's water in map 4 (every eighth frame, 3 colours turn), the lava in map 9 (2, 2 and 4 colours turn, the first two
 * groups every eighth frame, the last one every fourth). Not while the picture gets darker. */
static void turn_colours(void)
{
    if (MapNumber == 4 && !(BrightnessFade & 0x8000) && !(FrameCounter & 7)) {
        if (++W8(0x0084) >= 3) W8(0x0084) = 0;
        u16 x = W8(0x0084) * 2;
        reg8(0x2121, 0x5D);
        for (int n = 6; n != 0; n--) { reg8(0x2122, rom8(MILL_COLOURS + x)); if (++x == 6) x = 0; }
    }
    if (MapNumber == 9 && !(BrightnessFade & 0x8000)) {
        /* Bug of the original: the index is made of an 8-bit A with `tax`, and the upper half of A still holds FadeStep. While the picture gets
         * brighter (FadeStep 1) the colours are read 256 bytes behind their table. */
        u16 wrong = FadeStep << 8;
        u8 quarter = (u8)FrameCounter >> 2;
        W8(0x0032) = quarter;
        u8 x = quarter & 2;
        reg8(0x2121, 0x78);
        for (int n = 4; n != 0; n--) { reg8(0x2122, rom8(LAVA_COLOURS + (wrong | x))); x = (x + 1) & 3; }
        for (int n = 4; n != 0; n--) { reg8(0x2122, rom8(LAVA_COLOURS + 4 + (wrong | x))); x = (x + 1) & 3; }
        x = quarter & 6;
        for (int n = 8; n != 0; n--) { reg8(0x2122, rom8(LAVA_COLOURS + 8 + (wrong | x))); x = (x + 1) & 7; }
    }
}
/* every fourth frame the next of 16 pictures of the signs; on a world's map also two rows of 32 bytes of what moves there */
static void send_signs(void)
{
    reg16(0x2116, 0);
    SignTiles += 0x0400;
    if (SignTiles == 0x54E0) SignTiles = 0x14E0;
    dma_to_vram(SignTiles, 0xFC, 0x0400);
    if (MapNumber == 0) return;
    reg16(0x2116, 0x0800);
    reg16(0x4302, ((u16)(SignTiles - 0x14E0) >> 3) + 0x443E);
    reg8(0x4300, 0x01); reg8(0x4301, 0x18); reg8(0x4304, 0xFA); reg16(0x4305, 0x0040); reg8(0x4307, 0); reg8(0x420B, 0x01);
    reg16(0x2116, 0x0900);
    reg8(0x4300, 0x01); reg8(0x4301, 0x18); reg16(0x4305, 0x0040); reg8(0x4307, 0); reg8(0x420B, 0x01);
}
/* the tiles of a name that was made (c/shop_map.c, make_name) */
static void send_name(void)
{
    reg16(0x4305, W8(0x0682) << 5);                         /* 32 bytes for each sprite */
    reg16(0x2116, 0x02B0);
    reg8(0x4300, 0x01); reg8(0x4301, 0x18); reg16(0x4302, NAME_TILES); reg8(0x4304, 0x7E); reg8(0x4307, 0); reg8(0x420B, 0x01);
    W8(0x0681) = 0;
}

/* ---- signs, Kongs ---- */

static void draw_signs(void)
{
    u16 map = word(MAPS + MapNumber * 2);
    LeftToCompare = word(map + 8);
    PlacesLeft = word(map + 10);
    ListAt = map + 14;
    cpu.db = 0x7E;
    W16(0x0678) = SpriteAt;
    if (map_is_busy()) return;
    do {
        u32 place = PLACES + (u16)(list_word() * 4);
        if (W8(place) != 0) { cpu.a = W8(place + 1); cpu.x = W16(place + 2); cpu.y = place - PLACES; near(0xB4869A, 0xB64F); }      /* draw_place */
        ListAt += 2;
    } while (--PlacesLeft != 0);
    if (!(TextFlags & ARROWS_ON) || MapPlace == 0x44 || MapPlace == 0x4F || MapPlace == 0x4E) return;      /* not where a road leads to the map's other half */
    u32 place = PLACES + (u16)(MapPlace * 4);
    if (W8(place) != 0) { cpu.x = W16(place + 2); near(0xB486D2, 0xB6F9); }                                 /* draw_arrows */
}
static u16 next_of_trail(u16 at) { at += 4; return at >= TRAIL_END ? TRAIL : at; }
static void mirror(u16 kong, bool on) { if (on) KONG_LOOK(kong) |= 0x4000; else KONG_LOOK(kong) &= ~0x4000; }
/* the first Kong a little below the place on the road, the second one where the first was 10 frames ago; both look the way they walk */
static void put_kongs(void)
{
    u16 first = ActiveKong, second = OtherKong, trail = TrailWrite;
    KONG_X(first) = W16(trail) = KongMapX + 9;
    KONG_Y(first) = W16(trail + 2) = KongMapY + 9;
    TrailWrite = next_of_trail(trail);
    if (second != 0) {
        trail = TrailRead;
        KONG_X(second) = W16(trail);
        KONG_Y(second) = W16(trail + 2);
        TrailRead = next_of_trail(trail);
    }
    bool left = WalkXStep & 0x8000;
    if (second != 0) mirror(second, left);
    mirror(first, left);
}

/* ---- standing on a place ---- */

/* $B4BE63: L and R after the game was won: the list of ranks */
static void ask_for_ranks(void)
{
    near(0xB4BE63, 0xBEB4);                                 /* show_ranks */
    TalkFlags = (TalkFlags & ~RANK_COUNTS) | RANKS_SHOWN;
    TalksLeft = 1;
    u16 texts = HeroCoins >= rom16(RANK_COINS) ? 0x844C : 0x844A;
    RankTexts = OtherLanguage ? 0xFCEE : texts;
}
/* $B48A46: a button on a place. The island: into the world. The lost world's five ways out: back to the map one came from, to Klubba's place there.
 * Somebody to talk to: there. Otherwise the level. The picture gets dark first. */
static void choose_place(void)
{
    W8(0x064B) = 1;
    if (MapNumber == 0) { WayFlags |= LEAVE_FOR_LEVEL; darken(0x7E); return; }
    if (MapNumber >= 10) {
        u16 back = MapPlace == 0x5E ? 0x72 : MapPlace == 0x62 ? 0x73 : MapPlace == 0x66 ? 0x74 : MapPlace == 0x6A ? 0x75 : MapPlace == 0x6E ? 0x76 : 0;
        if (back != 0) {
            MapPlace = back;
            MapNumber = ReturnMap;
            WayFlags |= LEAVE_FOR_MAP;
            darken(0x7E);
            return;
        }
    }
    u32 place = PLACES + (u16)(MapPlace * 4);
    u8 kind = W8(place + 1);
    if (kind < PLACE_CRANKY || kind >= PLACE_LEVEL) {
        LevelNumber = word(W16(place + 2) + PL_LEVEL);
        WayFlags = (WayFlags | LEAVE_FOR_LEVEL) & ~FLYING;
        darken(0xB4);
        return;
    }
    Talker = kind - PLACE_CRANKY;
    darken(0x7E);
    WayFlags |= LEAVE_FOR_TALK;
    cpu.db = 0xB4;
}
/* The pad's direction: is there a way, and is its road open? Then the Kongs set off, from the road's last point if it is stored the other way round.
 * Returns whether they walk. */
static bool choose_way(void)
{
    u16 record = W16(PLACES + (u16)(MapPlace * 4) + 2);
    ASSUME(record >= 0x8000 && record < 0xFFE0);            /* as draw_arrows: a place's record is in the ROM of this bank */
    cpu.db = 0xB4;
    LeftToCompare = 4;
    W16(0x065A) = PadHeld >> 8 | PadHeld << 8;              /* its low byte: right, left, down, up from bit 0 */
    u8 ways = word(record + PL_WAYS);
    W8(0x0650) = word(record + PL_BACKWARDS);
    u16 link = record;
    cpu.m = 1;
    for (;;) {
        bool way = ways & 1, asked = W8(0x065A) & 1;
        ways >>= 1; W8(0x065A) >>= 1;
        if (way && asked) break;
        if (way) link += 4;
        W8(0x0650) >>= 1;
        if (--W8(0x065C) == 0) return false;                /* M stays 8 bits wide; follow_kongs widens it */
    }
    cpu.m = 0;
    bool backwards = W16(0x0650) & 1;
    W16(0x0650) >>= 1;
    if (backwards) TextFlags |= ROAD_BACKWARDS; else TextFlags &= ~ROAD_BACKWARDS;
    u16 number = word(link + PL_NEIGHBOURS + 2);
    u16 road = (u16)(number * 4 + ROADS + (number >> 14 & 1));     /* `asl, asl, adc` without `clc` */
    cpu.db = 0x7E;
    if (W16(road) == 0) return false;                       /* closed */
    ASSUME(W16(road + 2) >= 0x8000 && W16(road + 2) < 0xFFF0);     /* as start_line: a road is in the ROM of this bank */
    cpu.db = 0xB4;
    MapPlace = word(link + PL_NEIGHBOURS);
    RoadPoint = W16(road + 2);
    RoadPointsLeft = (word(RoadPoint) & 0xFF) + 1;
    u16 priority = word(RoadPoint + 3);
    KONG_LOOK(ActiveKong) = (KONG_LOOK(ActiveKong) & 0xCFFF) | priority;
    W16(0x0790) = KONG_LOOK(ActiveKong);
    if (OtherKong != 0) KONG_LOOK(OtherKong) = (KONG_LOOK(OtherKong) & 0xCFFF) | priority;
    TextFlags |= NAME_WANTED;
    if (TextFlags & ROAD_BACKWARDS) RoadPoint += (u16)(RoadPointsLeft - 1) * 4;
    near(0xB48885, 0xB029);                                 /* start_line */
    return true;
}
/* WalkSpeed pixels along the line, as a line is drawn: each pixel a step along the longer side, and one along the shorter when the error runs out.
 * look_for_end_of_line ends the frame's walk at a point of the road. */
static void walk(void)
{
    cpu.db = 0xB4;
    if (TextFlags & NEXT_POINT) near(0xB48885, 0xB029);     /* start_line */
    StepsLeft = WalkSpeed;
    enum { DIAGONAL, WIDE, TALL } line = WalkWidth == WalkHeight ? DIAGONAL : WalkWidth > WalkHeight ? WIDE : TALL;
    do {
        bool both = true;
        if (line != DIAGONAL) {
            u16 error = WalkError - WalkErrorStep;
            both = error & 0x8000;
            WalkError = both ? error + (line == WIDE ? WalkWidth : WalkHeight) : error;
        }
        if (line != TALL || both) KongMapX += WalkXStep;
        if (line != WIDE || both) KongMapY += WalkYStep;
        near(line == WIDE ? 0xB488CE : line == TALL ? 0xB48901 : 0xB4891F, 0xAEE3);    /* look_for_end_of_line */
    } while (--StepsLeft != 0);
}
/* nothing is asked while the picture is not fully bright, or the map shows something by itself */
static void stand_or_walk(void)
{
    if (WayFlags & (LEAVE_FOR_LEVEL | LEAVE_FOR_TALK)) return;
    if (RoadPoint == 0) {
        if (ShowIsland != 0 && FightOpens != 0) return;
        if ((BrightnessFade & 0x000F) != 0x000F) return;
        if (TurnWait != 0) return;
        if ((Met & GAME_WON) && PadHeld == PAD_L_R) { ask_for_ranks(); return; }
        if (FightOpens != 0 || (MapState & 0x0005) || W16(0x064A) != 0) return;
        if (PadPressed & BUTTONS_OK) { choose_place(); return; }
        if (!choose_way()) return;
    }
    ASSUME(RoadPoint >= 0x8000 && RoadPoint < 0xFFF0);      /* as look_for_end_of_line */
    walk();
}

/* $B48368 */
static void map_frame(void)
{
    push8(cpu.db); push8(cpu.db); cpu.db = 0xB4;
    turn_colours();
    cpu.m = 0;
    if (TextFlags & SIGNS_TO_SEND) send_signs();
    if (W8(0x0681) != 0) send_name();
    reg8(0x210D, CameraX); reg8(0x210D, CameraX >> 8);
    CameraX = NextMapX;
    reg8(0x210E, CameraY); reg8(0x210E, CameraY >> 8);
    CameraY = NextMapY;
    TextFlags &= ~SIGNS_TO_SEND;
    reg8(0x2100, Brightness);
    bool fade;
    if (WayFlags & LEAVE_FOR_MAP) fade = true;              /* walking by themselves to another map: nothing else */
    else {
        clear_sprites();
        if (--BlinkWait == 0) { BlinkWait = 10; TextFlags ^= ARROWS_ON; }
        look_for_code();
        SpriteAt = LAST_SPRITE; W16(0x0678) = LAST_SPRITE;
        SpritesLeft = 0x7F;
        SizeWord = 0x041E; SizeBits = 0x8000;
        draw_signs();
        put_kongs();
        stand_or_walk();
        near(0xB48927, 0xAFC3);                             /* follow_kongs */
        cpu.m = 0;
        if (RoadPoint == 0 && (WayFlags & LEAVE_FOR_MAP)) fade = true;
        else {
            if (RoadPoint == 0 && !map_is_busy())           /* the name's sprites, in front of all others */
                for (u16 i = 0; i < W8(0x0682) * 4; i++) W8(0x0200 + i) = W8(NAME_SPRITES + i);
            fade = WayFlags & LEAVE_FOR_TALK;
            if (fade && BrightnessFade == 0) {              /* dark: the talk screen is set up in the next frame */
                NextFrame = FRAME_OPEN;
                WayFlags &= ~LEAVE_FOR_TALK;
            }
        }
    }
    if (fade) run_fade();
    if (TextFlags & (NAME_HALF_MADE | NAME_WANTED)) {
        near(0xB48996, 0xB8C6);                             /* make_name_of_place */
        TextFlags &= ~NAME_WANTED;
    }
    cpu.db = pull8();
    if (--SignWait == 0) { TextFlags |= SIGNS_TO_SEND; SignWait = 4; }
    if (!(MapState & 0x0005) && TurnWait != 0 && --TurnWait == 0) {
        if (MapNumber == 0) IslandPlace = MapPlace;
        set_brightness(0x810F);
    }
    if (FightOpens != 0 && --FightOpens == 0) MapState |= 0x000C;
    cpu.db = pull8();
}
NATIVE(0xB48368, map_frame, RTL_OR_JMP, 0)
{
    ASSUME(MapNumber < 15 && W8(0x00CD) == 0xB4);           /* $CD: report_to_map sets it when a map begins */
    ASSUME(ActiveKong >= KONG1 && ActiveKong < OBJECTS_END && (OtherKong == 0 || (OtherKong >= KONG1 && OtherKong < OBJECTS_END)));    /* objects */
    ASSUME(Presses <= 0x28 && !(Presses & 1));              /* 0 when a map begins, then by twos to 40, where it begins anew */
    ASSUME(W8(0x0682) != 0);                                /* a name has a letter (report_to_map makes the first one). Without one the original sends 65536 bytes to VRAM,
                                                             * its own stack among them, and its `mvn` copies as many over the sprites and all that follows */
    map_frame();
}
