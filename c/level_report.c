/* What a level has changed on the map: $B480CD (called when a map is opened, c/level_mapopen.c) and its first part $B4B208, which opens
 * the places and roads the level reported. Both can leave for another mode. All they call is c/shop_map.c. docs/shop.md. */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"

#define Reported(o)     W16(0x06CF + (o))   /* what the level left: +0 the place's new state, +2 bits, +8 how many ways, +$0A.. four bytes a way */
#define ReportBits      W16(0x06D1)         /* 1: back to the island; 2: do not walk; 4: the other player goes on; 8: nothing happened */
#define WaysLeft        W16(0x0656)
#define PlaceTo         W16(0x0652)
#define PlaceFrom       W16(0x0650)
#define LinksLeft       W16(0x0658)
#define LastTalkFrame   W16(0x067D)
#define SongPlayed      W16(0x001C)
#define AfterText       W16(0x065E)
#define FallScene       W16(0x08FE)
enum { PLACE_OF_LEVEL = 0xC18B,             /* in $B4: a byte for each level */
       KROOL_PLACES = 0xB4C48C,             /* 5 bytes: the places of the last fight on the five maps of the lost world */
       LOST_WORLD_SIGNS = 0xCE1F,           /* in $B4, words: what is shown for each level won there */
       LEVEL_OF_KROOL = 0x6B, STOP = 0xB4B31A, TALK_FRAME = 0x8CD9, TALK_AFTER_KROOL = 0x9126 };

static void near(u32 at, u16 to) { original_at(at, 0xB40000 | to, RTS); }
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
/* `lda a:..,x` with DB = $B4: ROM, or memory below $2000; an index that leads past the bank's end reads on in $B5 */
static u8  b4(u16 base, u16 index)  { return mem8(0xB40000 + base + index); }
static u16 b4w(u16 base, u16 index) { return mem16(0xB40000 + base + index); }
static void do_not_walk(void) { WayFlags |= NO_WALK; RoadPoint = MapPlaceNext = 0; }     /* $B4B3AB */

/* $B4B208 */
static void open_new_ways(void)
{
    push8(cpu.db); cpu.db = 0xB4;
    if (ReportBits & 0x0008) { do_not_walk(); cpu.db = pull8(); return; }
    u16 state = Reported(0);
    bool opens = true;
    if (state != 0 && state != 1) {
        SpriteAt = PLACES + MapPlace * 4;
        bool beaten = false;
        if (W16(SpriteAt) == 0x0E01 || W16(SpriteAt) == 0x1001) {           /* a level or a boss that can be seen */
            if ((u8)state != 0) {
                W8(SpriteAt) = (u8)state;
                if ((u8)state >= 2) {
                    if (LevelNumber == LEVEL_OF_KROOL) beaten = true;
                    else {
                        if (LevelNumber >= 0xC4 && LevelNumber < 0xC9) W16(0x08F9)++;       /* LostWorldWon: `inc` of a word, the carry would go into KlubbaPaid */
                        if (ReportBits & 0x0001) {
                            SpriteAt = PLACES + IslandPlace * 4;
                            W8(SpriteAt) = (u8)state;
                        }
                    }
                }
            }
        } else if (LevelNumber == LEVEL_OF_KROOL) beaten = true;
        if (beaten) {                                                       /* K. Rool: the same on all five maps of the lost world, then the talk */
            PlaceFrom = 5;
            for (u16 i = 0; ; i++) {
                SpriteAt = PLACES + rom8(KROOL_PLACES + i) * 4;
                if (W16(SpriteAt) == 0x1001) W16(SpriteAt) = Reported(0);
                if (--PlaceFrom == 0) break;
            }
            near(0xB4B283, 0xB0CF);                                         /* pack_progress */
            LastTalkFrame = TALK_AFTER_KROOL;
            cpu.m = cpu.xf = 0; cpu.a = TALK_FRAME; leave_to(WAIT_FOR_FRAME_DB);
        }
    }
    if (state != 0 && state != 1) {
        u16 way = 0x06D7;
        if (W16(way) == 0) { RoadNumber = 0; MapPlaceNext = 0; }
        else {
            opens = false;
            WaysLeft = W16(way);
            if (WaysLeft != 1) do_not_walk();
            for (;;) {                                                      /* each way: two levels, and the road between their places is opened */
                PlaceTo = b4(PLACE_OF_LEVEL, W16(way + 4));
                open_place(PlaceTo);
                PlaceFrom = b4(PLACE_OF_LEVEL, W16(way + 2));
                open_place(PlaceFrom);
                push16(way);
                SpriteAt += 2;
                u16 link = W16(SpriteAt);                                   /* the place's record in $B4: +5 a bit for each direction, +$0B.. four bytes for each one there is */
                LinksLeft = 4;
                u16 directions = b4w(5, link);
                for (;;) {
                    bool there = directions & 1;
                    directions >>= 1;
                    if (there) {
                        if (b4w(0x0B, link) == PlaceTo) break;
                        link += 4;
                    }
                    if (--LinksLeft == 0) leave_to(STOP);                   /* no road leads there: the original stops (`stp`), docs/TRAPS.md */
                }
                if (directions & 0x0080) TextFlags |= 0x0004; else TextFlags &= ~0x0004;
                MapPlaceNext = PlaceTo;
                RoadNumber = b4w(0x0D, link);
                SpriteAt = ROADS + RoadNumber * 4;
                W16(SpriteAt) = 1;
                way = pull16() + 4;
                if (--WaysLeft == 0) break;
            }
        }
    }
    if (opens) TextFlags &= ~0x0004;
    if (ReportBits & 0x0001) MapNumber = 0;
    if ((ReportBits & 0x0002) || (MapState & 0x0001)) do_not_walk();
    if (ReportBits & 0x0004) { TalkFlags |= 0x0010; W16(0x0683) = 0x00C8; }
    cpu.db = pull8();
}
NATIVE(0xB4B208, open_new_ways, RTS_OR_JMP, 0) { ASSUME(W8(0x00CA) == 0x7E); open_new_ways(); }

static void palette(u32 at, u16 number, u16 colour) { cpu.a = number; cpu.y = colour; cpu.x = 4; far(at, 0xBB807F); }
static u16 player_palette(void) { return TwoPlayerTurn ? 0x80 : 0xAA; }

/* $B480CD */
static void report_to_map(void)
{
    push8(cpu.db); cpu.db = 0xB4;
    W8(0x00CA) = 0x7E; W8(0x00CD) = 0xB4;
    cpu.m = cpu.xf = 0;
    cpu.a = ROAD_COUNT; near(0xB480DF, 0xB18F);                 /* unpack_roads */
    cpu.a = PLACE_COUNT; near(0xB480E5, 0xB4D3);                /* unpack_places */
    call_near(0xB480E8); open_new_ways(); returned_near();      /* may leave */
    far(0xB480EB, 0xBB819F);                                    /* the percentage */
    if (LostWorldWon == 5 && !(MapState & 0x000C)) {            /* all five levels of the lost world: the way to the last fight, on each of its maps */
        W16(0x07B0) = 0x001E;
        for (int i = 0; i < 5; i++) open_place(0x61 + i * 4);
        for (int i = 0; i < 5; i++) { cpu.a = 0x2B64 + i * 12; near(0xB48129 + i * 6, 0x8360); }       /* open_road_at */
        do_not_walk();
    }
    clear_new_ways();
    near(0xB4814A, 0xB0CF);                                     /* pack_progress */
    if (HeroCoins != 0 && (u16)(HeroCoins - 1) >= CoinsToBeat) {
        beat_next_rank();
        if (Met & 0x0040) {                                     /* after the ending: the list of heroes is shown again */
            near(0xB48163, 0xBE96);
            cpu.db = pull8();
            return;
        }
    }
    if (MapNumber == 0) near(0xB4816E, 0xBB03);                 /* count_rooms_of_worlds */
    if (MapNumber >= 10) {                                      /* the lost world: HDMA channel 2 switches the layers at line $40 */
        FallScene = 0;
        W16(0x8012) = 0x0040; W16(0x8013) = 0x0112; W16(0x8015) = 0x0001; W16(0x8018) = 0;
        W16(0x8016) = (MapState & 0x0008) ? 0x0013 : 0x0012;
        reg16(0x4320, 0x2C01); reg16(0x4322, 0x8012); reg8(0x4324, 0x7E); reg8(0x4327, 0);
    }
    if (W8(0x064B) != 0) { ShowIsland = 0; W8(0x064B) = 0; }
    if (TalkFlags & 0x4000) { TalkFlags &= ~0x4000; SongPlayed = 0; }
    if (WayFlags & 0x1000) {
        if (SongPlayed != 0x08) { cpu.a = 0x08; far(0xB48217, 0xB5800C); }
    } else if (SongPlayed != 0x13) {
        u16 song = MapNumber >= 10 ? 0x1C : 0x01;
        if (SongPlayed != song) { cpu.a = song; far(0xB4820A, 0xB5800C); }
    }
    push8(cpu.db);
    AfterText = 0;
    reg16(0x2116, 0x0200);                                      /* 64 bytes from $FC14A0 to VRAM $0200 */
    reg8(0x4300, 0x01); reg8(0x4301, 0x18); reg16(0x4302, 0x14A0); reg8(0x4304, 0xFC); reg16(0x4305, 0x0040); reg8(0x4307, 0);
    reg8(0x420B, 0x01);
    cpu.m = 0;
    NameSizes = 0;
    W16(0x0697) = 1;
    palette(0xB48276, (WayFlags & 0x1000) ? 0x34 : player_palette(), 0xF0);
    palette(0xB48283, 0xAB, 0xD0);
    palette(0xB4829A, player_palette(), 0xE0);
    if (MapNumber != 0) {
        palette(0xB482AC, 0xAD, 0x80); palette(0xB482B9, 0xAE, 0x90); palette(0xB482C6, 0xA5, 0xA0); palette(0xB482D3, 0xA6, 0xB0);
    }
    W16(0x069F) = 0x000A;
    cpu.a = ROAD_COUNT; near(0xB482E0, 0xB18F);
    cpu.a = PLACE_COUNT; near(0xB482E6, 0xB4D3);
    far(0xB482E9, 0xB489ED);                                    /* enter_map */
    if (MapNumber >= 10 && LostWorldWon != 0) {                 /* a sign for each level won in the lost world */
        W16(0x0666) = LostWorldWon >= 6 ? 5 : LostWorldWon;
        for (u16 x = 0; ; ) {
            cpu.y = b4w(LOST_WORLD_SIGNS, x);
            push16(x); far(0xB4830F, 0xBB8412); x = pull16();   /* an object without a routine of its own */
            u16 sign = NewObject;
            W16(sign + 0x06) = W16(sign + 0x0A) = 0x0080;
            W16(sign + 0x1A) += x * 2;
            x += 2;
            if (--W16(0x0666) == 0) break;
        }
    }
    cpu.db = pull8();
    far(0xB48330, 0xB4AEAF);                                    /* clear_talk_state */
    W16(0x07A1) = 0x0733; W16(0x07A3) = 0x075B;
    TextFlags = (TextFlags & 0x022C) | 0x0080;
    WayFlags &= 0x1060;
    near(0xB4835B, 0xB8C6);                                     /* make_name_of_place */
    cpu.db = pull8();
}
NATIVE(0xB480CD, report_to_map, RTL_OR_JMP, 0) { ASSUME(MapNumber < 15); report_to_map(); }
