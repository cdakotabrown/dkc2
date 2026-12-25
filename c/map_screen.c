/* The world maps' pictures, $B5CDDE-$B5E0E1. docs/map.md
 * The frames themselves ($B5D13B the island, $B5D334 the worlds, $B5D4A7 the fall at the end) wait for the picture and never return, so they stay the original's; here is what they call.
 * The maps' places, roads and names are in shop_map.c. */
#include "game.h"
#include "object.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"
#include "sound.h"
#include "shop.h"
#include "map.h"

enum { /* MapState */
    SHIP_COMES = 0x0001,                    /* the first time: it flies in and K. Rool climbs into it */
    SHIP_THERE = 0x0002,                    /* the Flying Krock is over the island */
    ROOL_FALLS = 0x0010,                    /* he was beaten: he falls out of it into the sea, before the credits */
};
#define FallScene        W16(0x08FE)        /* 0, 1 to the first and second blow on the island, 2 into the water, 3 the splash */

/* What moves on the island is no object of the game with a routine: it is written into the blocks here, frame by frame. Block 0 is the one that no object of a level can have. */
enum { BLOCKS = 0x0D84, SMOKE = 0, SMOKE_COUNT = 4, HIDDEN_ONE = 4, BATS = 5, BAT_COUNT = 3, WASPS = 8, WASP_COUNT = 3, PIRATE_FLAG = 11, TORCHES = 12,
       ROOL = 16, SHIP = 17, LADDER = 18, SHARKS = 19, SHARK_COUNT = 3, SPLASH = 22 };       /* as seen on the pictures; block 4 never gets one */
static u16 block(int n) { return BLOCKS + n * OBJECT_SIZE; }

static void put_picture(int n, u16 x, u16 y, u16 layer, u16 attr, u16 frame)
{
    u16 o = block(n);
    OBJ_TYPE(o) = 4;                        /* only: in use */
    OBJ_X(o) = x; OBJ_Y(o) = y; OBJ_LAYER(o) = layer; OBJ_ATTR(o) = attr; OBJ_FRAME(o) = frame;
}

/* ---- the Kongs on a map ------------------------------------------------------------------------------------------------------------------ */
static void animate_kong(u16 kong)
{
    ASSUME(is_object(kong) && OBJ_ANIM_ROUTINE(kong) == 0);     /* the animations of the maps have none */
    cpu.x = CurObject = kong;
    original(0xB9D100, RTL);                                    /* area anim */
}
NATIVE(0xB5CDEF, animate_kong, RTS, 0) { animate_kong(cpu.x); }

/* $B5CDDE */
static void animate_kongs(void)
{
    if (!ActiveKong) return;
    animate_kong(ActiveKong);
    if (OtherKong) animate_kong(OtherKong);
}
NATIVE(0xB5CDDE, animate_kongs, RTS, 0) { animate_kongs(); }

enum { ON_MAP_FLYING = 0x11A, ON_MAP_DIXIE = 0x144, ON_MAP_DIDDY = 0x146 };        /* scripts that make them */
#define KongAttrOnMap    W16(0x0790)        /* what the walking keeps for the next map */
static u16 make_on_map(u16 script)
{
    spawn_bare(spawn_script(script));
    ASSUME(is_object(NewObject));           /* the map has just begun: there are free blocks */
    return NewObject;
}
static u16 make_kong(u16 script) { u16 o = make_on_map(script); KongAttrOnMap = OBJ_ATTR(o); return o; }
NATIVE(0xB5D9BE, make_dixie_on_map, RTS, X) { cpu.x = make_kong(ON_MAP_DIXIE); }
NATIVE(0xB5D9CE, make_diddy_on_map, RTS, X) { cpu.x = make_kong(ON_MAP_DIDDY); }

/* $B5D96E: both, or the barrel they fly in */
static void make_kongs(void)
{
    if (WayFlags & FLYING) { ActiveKong = make_on_map(ON_MAP_FLYING); OtherKong = 0; return; }
    bool dixie = ActiveKongIndex;
    OtherKong = make_kong(dixie ? ON_MAP_DIDDY : ON_MAP_DIXIE);
    u16 active = make_kong(dixie ? ON_MAP_DIXIE : ON_MAP_DIDDY);
    OBJ_LAYER(active) += 2;
    ActiveKong = active;
    if (!(GameFlags & 0x4000)) OBJ_VISIBLE(OtherKong) = HIDDEN;         /* nobody follows */
}
NATIVE(0xB5D96E, make_kongs, RTS, 0) { make_kongs(); }

/* $B5D23F: they start on a road: the one that was chosen, or the one that leads to the place where they are (a map begins) */
static void start_walking(void)
{
    ASSUME(MapPlace < PLACE_COUNT);
    u16 place = W16(PLACES + 2 + MapPlace * 4), number = MapPlaceNext ? RoadNumber : rom16(0xB40000 + place + 13);
    ASSUME(place >= 0x8000 && place < 0xFF00 && number < ROAD_COUNT);
    u16 road = W16(ROADS + 2 + number * 4);
    ASSUME(road >= 0x8000 && road < 0xFF00);
    MapPlace = MapPlaceNext ? MapPlaceNext : rom16(0xB40000 + place + 11);
    RoadPoint = road;
    RoadPointsLeft = rom8(0xB40000 | road) + 1;
    ASSUME(is_object(ActiveKong));          /* not one of the first two blocks, as in a level */
    u16 kong = ActiveKong;
    KongAttrOnMap = OBJ_ATTR(kong) = (OBJ_ATTR(kong) & ~ATTR_PRIORITY) | rom16(0xB40000 + road + 3);
    TextFlags |= NAME_WANTED;
    if (TextFlags & ROAD_BACKWARDS) RoadPoint += (RoadPointsLeft - 1) * 4;
    cpu.db = 0xB4;
    original(0xB4B025, RTL);                /* the first line of it (shop_map.c) */
}
NATIVE(0xB5D23F, start_walking, RTS, 0) { start_walking(); }

/* $B5CEEB */
NATIVE(0xB5CEEB, forget_objects, RTS, 0) { original(0xBB91F7, RTL); }

/* $B5D48E: the first 64 sprites of the buffer are kept for the letters and signs */
static void draw_map_sprites(void)
{
    u8 bank = cpu.db;
    OamPos = 0x300;
    W16(0x56) = 0x404;
    UploadQueueLimit = 0x54;
    draw_all_sprites();
    UploadQueueUsed = 0;
    cpu.db = bank;
}
NATIVE(0xB5D48E, draw_map_sprites, RTS, 0) { draw_map_sprites(); }

/* ---- the island begins, $B5D580 -------------------------------------------------------------------------------------------------------------- */
static void put_ship(void)
{
    enum { PALETTES = 0xFD616E };
    put_picture(SHIP, 0x160, 0x0C, 0x110, 0x2489, 0x3128);
    OBJ_44(block(SHIP)) = 0;                /* 1 = it has arrived */
    put_picture(LADDER, 0x9A, 0x3F, 0x10E, 0x24A9, 0);
    if (MapState & ROOL_FALLS) {
        put_picture(SHARKS,     0x0240, 0x1CC, 0x100, 0x72E0, 0x0CA8);  OBJ_XSPEED(block(SHARKS)) = -0x200;
        put_picture(SHARKS + 1, 0xFEC0, 0x1D0, 0x100, 0x32E0, 0x0CA8);  OBJ_XSPEED(block(SHARKS + 1)) = 0x200;
        put_picture(SHARKS + 2, 0xFE40, 0x1B0, 0x100, 0x32E0, 0x0CA8);  OBJ_XSPEED(block(SHARKS + 2)) = 0x280;  OBJ_YSPEED(block(SHARKS + 2)) = 0x20;
        put_picture(SPLASH, 0x8A, 0x1D0, 0x110, 0x3F00, 0);
        OBJ_TYPE(block(HIDDEN_ONE)) = 0;
        put_picture(ROOL, 0x8F, 0x20, 0x10F, 0x38E6, 0x315C);
        OBJ_YSPEED(block(ROOL)) = 0; OBJ_XSPEED(block(ROOL)) = -0x20;
        load_palette_from(rom16(PALETTES) - 2, 4, 0xC0);
        load_palette_from(rom16(PALETTES + 2) - 2, 4, 0xF0);
        CameraY = 0;
        W16(0x00D2) = 0;                    /* the camera's speed */
    } else if (MapState & SHIP_COMES) {
        put_picture(ROOL, 0x8F, 0x50, 0x10F, 0x28E6, 0x315C);
        load_palette_from(rom16(PALETTES) - 2, 4, 0xC0);
        return;
    }
    OBJ_44(block(SHIP)) = 1;
    OBJ_Y(block(SHIP)) = 0x2D;
    OBJ_FRAME(block(LADDER)) = 0x3140;
}

/* HDMA channel 1-4: tables in $7E, copied from the ROM, because the frames change them */
static void hdma(int channel, u16 mode_and_register, u16 table)
{
    u16 r = 0x4300 + channel * 16;
    reg16(r, mode_and_register);
    reg16(r + 2, table);
    reg8(r + 4, 0x7E);
    reg8(r + 7, 0);
}

static void set_up_island(void)
{
    put_picture(SMOKE,     0x2C, 0x180, 0x101, 0x4280, 0x0C68);
    put_picture(SMOKE + 1, 0x2C, 0x1A0, 0x101, 0x02A0, 0x0C88);
    put_picture(SMOKE + 2, 0x0C, 0x180, 0x101, 0x8280, 0x0C68);
    put_picture(SMOKE + 3, 0x0C, 0x160, 0x101, 0xC2A0, 0x0C88);
    put_picture(HIDDEN_ONE, 0xD0, 0x1C8, 0x100, 0x62E0, OBJ_FRAME(block(HIDDEN_ONE)));      /* never gets a picture */
    for (int i = 0; i < 3; i++) {
        put_picture(BATS + i, 0xC0, 0x180, 0x100, i == 2 ? 0x32D0 : 0x32C0 + i * 2, 0x0BB8);
        put_picture(WASPS + i, 0x80, 0x40, 0x101, 0x26C4 + i * 4, OBJ_FRAME(block(WASPS + i)));
    }
    OBJ_ATTR(block(BATS + 1)) ^= ATTR_FLIP_X;
    put_picture(PIRATE_FLAG,     0x89, 0x038, 0x100, 0x20E0, 0x0C38);
    put_picture(TORCHES,     0x95, 0x09D, 0x101, 0x30D2, 0x0B98);
    put_picture(TORCHES + 1, 0x7C, 0x09C, 0x101, 0x30D2, 0x0B98);
    put_picture(TORCHES + 2, 0xC8, 0x18C, 0x101, 0x30D2, 0x0B98);
    put_picture(TORCHES + 3, 0xA8, 0x190, 0x101, 0x30D2, 0x0B98);
    put_picture(ROOL,      0x10, 0x1A0, 0x110, 0x3822, 0x0F50);         /* what this picture is as long as he is not there: open */
    if (MapState & SHIP_THERE) put_ship();
    if (!(TalkFlags & 0x0040)) make_kongs();
    for (int i = 0; i < 0x12A; i += 2) W16(0x8012 + i) = rom16(0xB5D011 + i);
    hdma(1, 0x2C01, 0x8012);                /* layers and their mixing, $212C */
    hdma(2, 0x2103, 0x801C);                /* colours, $2121 */
    hdma(3, 0x0F03, 0x804E);                /* layer 2, $210F */
    hdma(4, 0x1102, 0x8135);                /* layer 3, $2111 */
    cpu.db = 0xB5;
}
NATIVE(0xB5D580, set_up_island, RTS, 0) { set_up_island(); }

/* ---- the island lives ------------------------------------------------------------------------------------------------------------------------ */
/* $B5DA1E: 255 * sine, 256 steps make a circle */
static s16 sine(u16 angle)
{
    u8 v = rom8(0xB5D9DE + ((angle & 0x40 ? ~angle : angle) & 0x3F));
    return angle & 0x80 ? -v : v;
}
NATIVE(0xB5DA1E, map_sine, RTS, A | Y) { cpu.a = sine(cpu.a); }
static u16 up_and_down(u16 v, u16 top) { return v & top & ~(top >> 1) ? v ^ top : v; }    /* pictures 0 1 2 3 3 2 1 0 */

/* $B5DE9D: the ship flies in from the right, slower and slower, then hovers. The rope ladder unrolls when it is nearly there */
static void move_ship(void)
{
    u16 ship = block(SHIP), ladder = block(LADDER), x;
    if (OBJ_44(ship)) {
        x = FrameCounter >> 5 & 3;
        x = 0x91 + (x == 3 ? 1 : x);
    } else {
        u16 way = OBJ_X(ship) - 0x90;
        if (way < 3) { way = 1; OBJ_44(ship) = 1; }
        if (way >= 0x40) way = 0x40;
        Tmp32 = way << 11; Tmp34 = way >> 5;                    /* a 32nd of it */
        bool borrow = OBJ_X_FRACTION(ship) < Tmp32;
        OBJ_X_FRACTION(ship) -= Tmp32;
        x = OBJ_X(ship) - Tmp34 - borrow;
    }
    OBJ_X(ship) = x;
    OBJ_X(ladder) = x - 6;
    if ((u16)(x - 6) < 0xB0) {
        if (!OBJ_FRAME(ladder)) { OBJ_42(ladder) = 0; OBJ_FRAME(ladder) = 0x312C; }
        else if (OBJ_FRAME(ladder) != 0x3140 && ++OBJ_42(ladder) == 5) { OBJ_42(ladder) = 0; OBJ_FRAME(ladder) += 4; }
    }
    u16 down = 0x2D - OBJ_Y(ship);
    Tmp32 = down << 11; Tmp34 = down >> 5;
    u32 low = OBJ_Y_FRACTION(ship) + Tmp32;
    OBJ_Y_FRACTION(ship) = low;
    OBJ_Y(ship) += Tmp34 + (low >> 16);
    OBJ_Y(ladder) = OBJ_Y(ship) + 0x12;
}

static void move_block(u16 o) { CurObject = o; original(0xB8CF7F, RTL); }        /* by its speeds (area pmove; its header does not go together with shop.h) */

/* three sharks come to the place where he falls, and wait there to and fro */
static void move_sharks(void)
{
    for (int n = 3, i = 0; n > 0; n--, i++) {
        u16 o = block(SHARKS + i);
        if ((u16)(OBJ_X(o) - 0x70) >= 0x38) continue;
        OBJ_YSPEED(o) = 0;
        if (OBJ_XSPEED(o)) { OBJ_XSPEED(o) += OBJ_XSPEED(o) & 0x8000 ? 0x20 : -0x20; continue; }
        u16 t = n * 2 + FrameCounter;
        if (t & 1) continue;
        t = t >> 1 & 3;
        OBJ_X(o) += (t == 3 ? 1 : t) - 1;
    }
    for (int i = 0; i < SHARK_COUNT; i++) move_block(block(SHARKS + i));
}

/* K. Rool falls out of his ship, hits the island twice and is in the water */
static void fall(void)
{
    enum { BLOW = 0x055A, INTO_WATER = 0x055B, SPLASHES = 0x065C };
    u16 o = block(ROOL), splash = block(SPLASH);
    OBJ_FRAME(o) = up_and_down(FrameCounter & 0x1C, 0x1C) + 0x3144;
    if (FallScene > 3) return;
    if (FallScene == 3) {
        if (!(FrameCounter & 3) && OBJ_FRAME(splash)) OBJ_FRAME(splash) = OBJ_FRAME(splash) + 4 == 0x34CC ? 0 : OBJ_FRAME(splash) + 4;
        OBJ_FRAME(o) = up_and_down(FrameCounter * 2 & 0x1C, 0x1C) + 0x34CC;
        return;
    }
    if (FallScene == 2 && OBJ_Y(o) >= 0x1D0) {
        queue_effect(INTO_WATER);
        queue_effect(SPLASHES);
        FallScene++;
        OBJ_YSPEED(o) = OBJ_XSPEED(o) = 0;
        OBJ_FRAME(splash) = 0x34AC;
        return;
    }
    if (FallScene < 2 && OBJ_Y(o) >= (FallScene == 0 ? 0xC0 : 0x140)) {
        play_effect(BLOW);
        OBJ_YSPEED(o) = -0x100;
        OBJ_XSPEED(o) = FallScene == 0 ? -0x100 : 0x100;
        FallScene++;
    }
    OBJ_YSPEED(o) += 0x1C;
    move_block(o);
}

/* $B5DCBB */
static void move_ship_and_rool(void)
{
    u16 rool = block(ROOL), t = FrameCounter;
    if ((MapState & 3) == 3 && OBJ_44(block(SHIP))) {           /* he climbs up the ladder */
        OBJ_FRAME(rool) = up_and_down(t & 0x1C, 0x1C) + 0x3154;
        if (!(t & 1) && --OBJ_Y(rool) == 0) MapState &= ~SHIP_COMES;
    }
    if (MapState & ROOL_FALLS) {
        ASSUME(OBJ_44(block(SHIP)));                            /* else the original never gets out of here; set_up_island() sets it with this state */
        if (t == 0xF0 || t == 0x100 || t == 0x125 || t == 0x130 || t == 0x160) queue_effect(0x0716);
        if (t == 0x1A0) set_brightness(0x810F);
        move_sharks();
        fall();
    }
    move_ship();
}
NATIVE(0xB5DCBB, move_ship_and_rool, RTS, 0) { move_ship_and_rool(); }

/* they circle the castle: behind it for one half of the way */
static void move_bats(void)
{
    Tmp34 = 10;
    for (int i = 0; i < BAT_COUNT; i++, Tmp34 += 2) {
        u16 o = block(BATS + i), t = FrameCounter;
        if (i == 1) t = (t >> 2) - t + 0x20;
        if (i == 2) t += t >> 3;
        W16(0x54) = t;
        u16 frame = OBJ_FRAME(o) = (t & 0x7C) + 0x0BB8;
        OBJ_ATTR(o) = (OBJ_ATTR(o) & ~ATTR_PRIORITY) | (frame >= 0x0BD8 && frame < 0x0C18 ? 0x2000 : 0x3000);
        /* bug of the original: from picture $0C18 on they were to be turned round ($B5DAB9-$B5DAD0), but the result is not stored */
        Tmp32 = (sine(t * 2) >> 2) + 0x68;
        OBJ_X(o) = (Tmp34 & 6) * 4 + Tmp32;
        Tmp32 = sine(((t >> 2) + FrameCounter + 0x20) * 2) >> 3;
        OBJ_Y(o) = 0x80 - i * 0x20 + Tmp32;
    }
}

/* they hover over Krazy Kremland */
static void move_wasps(void)
{
    W16(0x36) = 16;
    for (int i = 0; i < WASP_COUNT; i++, W16(0x36) += 2) {
        u16 o = block(WASPS + i), t = W16(0x36) * 9 + FrameCounter;
        Tmp32 = t;
        Tmp34 = (sine(t * 2) >> 4) + 0x80;
        OBJ_X(o) = i * 0x20 + Tmp34;
        OBJ_ATTR(o) = (OBJ_ATTR(o) & ~ATTR_FLIP_X) | ((t + 0x3C) & 0x40 ? ATTR_FLIP_X : 0);
        u16 turn = t & 0x3C;                                    /* the pictures of a turn */
        OBJ_FRAME(o) = turn > 8 ? (t * 2 & 0x1C) + 0x0CE8 : (turn == 8 ? 0 : turn) + 0x3120;
        OBJ_Y(o) = (sine(t - 0x40) >> 5) + 0x140;
    }
}

/* the galleon fires */
static void move_smoke(void)
{
    for (int i = 0; i < SMOKE_COUNT; i++) {
        u16 o = block(SMOKE + i);
        if (!(FrameCounter & 7)) {
            u16 frame = OBJ_FRAME(o) + 4;
            if (frame == 0x0CA8) { OBJ_Y(o) = i == 0 ? 0x190 : 0x184; frame = 0x0C68; }
            if (i >= 2) OBJ_FRAME_SHOWN(o) = frame;             /* the tiles are there: the first two sent them */
            OBJ_FRAME(o) = frame;
        }
        u16 way = OBJ_Y(o) - 0x130;                             /* up, a 64th of the way that is left */
        Tmp32 = (u16)(way << 8 | way >> 8) << 2;
        Tmp34 = way >> 6 & 1;
        bool borrow = OBJ_Y_FRACTION(o) < Tmp32;
        OBJ_Y_FRACTION(o) -= Tmp32;
        OBJ_Y(o) -= Tmp34 + borrow;
    }
}

/* $B5DA3D */
static void move_island(void)
{
    if (MapState & SHIP_THERE) move_ship_and_rool();
    u16 fire = (FrameCounter & 0x1C) + 0x0B98;
    OBJ_FRAME(block(TORCHES)) = fire;
    OBJ_FRAME(block(TORCHES + 1)) = OBJ_FRAME_SHOWN(block(TORCHES + 1)) = fire;
    OBJ_FRAME(block(TORCHES + 2)) = fire;
    OBJ_FRAME(block(TORCHES + 3)) = OBJ_FRAME_SHOWN(block(TORCHES + 3)) = fire;
    move_bats();
    if (FrameCounter & 1) {
        u16 frame = OBJ_FRAME(block(PIRATE_FLAG)) - 4;
        OBJ_FRAME(block(PIRATE_FLAG)) = (u16)(frame - 0x0C38) & 0x8000 ? 0x0C64 : frame;
    }
    move_wasps();
    move_smoke();
    /* the water's colours get darker and lighter in two rhythms */
    Tmp32 = up_and_down((u16)((FrameCounter >> 1) + FrameCounter) >> 3 & 7, 7) + up_and_down(FrameCounter >> 3 & 7, 7);
    if (Tmp32 == 6) Tmp32 = 5;
    for (int i = 0; i < 7; i++) W16(0x8029 + i * 4) = rom16(0xFD0B72 + i * 2) - Tmp32;
    cpu.db = 0xB5;
}
NATIVE(0xB5DA3D, move_island, RTS, 0) { move_island(); }

/* ---- the island's colours and layers, $B5DF4F ------------------------------------------------------------------------------------------------- */
/* $B5E085: 0 for a while, up to 31, down to 1, and then (bug of the original) 64 to 70 for the last 5 of the 64 steps, which is more than a colour holds: it runs over into the next one */
static u16 glow(u16 t)
{
    t = (t & 0x3F) - 16;
    if (t & 0x8000) return 0;
    W16(0x36) = t;
    t += t >> 1;
    return t & 0x20 ? t ^ 0x3F : t;
}
NATIVE(0xB5E085, glow, RTS, A) { cpu.a = glow(cpu.a); }

/* $B5E054: the next colour: red, green and blue glow one after the other */
static void send_glowing_colour(u16 t)
{
    Tmp32 = t;
    Tmp34 = glow(t);
    Tmp34 |= glow(t + 0x15) << 5;
    u16 blue = glow(t + 0x2B);
    u16 colour = blue << 10 | blue >> 6 | Tmp34;
    reg8(0x2122, colour); reg8(0x2122, colour >> 8);
}
NATIVE(0xB5E054, send_glowing_colour, RTS, 0) { send_glowing_colour(cpu.a); }

static void colour_island(void)
{
    u16 t = FrameCounter;
    W16(0x8136) = t >> 2;                                       /* layer 3 drifts */
    W16(0x8139) = 0;
    load_palette_from(CameraY < 0x80 ? 0x0CB0 : 0x0C50, 4, 0xA0);
    bool lamp = t & 0x80 ? (t & 0x4A) != 0 : (t & 0x52) == 0;   /* the sign over Krazy Kremland flickers */
    reg8(0x2121, 0x4C);
    u16 green = lamp ? 0x0380 : 0;
    reg8(0x2122, green); reg8(0x2122, green >> 8);
    send_glowing_colour(t);
    send_glowing_colour(t + 0x15);
    send_glowing_colour(t + 0x2B);
    reg8(0x2121, 0x31);
    for (int i = 0; i < 16; i++) reg8(0x2122, rom8(0xFD0B72 + i));
    reg8(0x210E, CameraY); reg8(0x210E, 0);
    reg8(0x2112, CameraY); reg8(0x2112, 0);
    /* where the water begins on the screen: the lines above it in the tables */
    W16(0x8016) = 0x1413;
    u16 above = (CameraY ^ 0xFF) + 0x19;
    Tmp32 = above;
    if (above >= 0x7F) {
        if (above >= 0xC0) W16(0x8016) = 0x0413;
        W16(0x8139) = W16(0x8136);
        above = 0x7F;                                           /* one entry has at most 127 lines */
    }
    W8(0x8012) = above;
    W8(0x801C) = above == 0x7F ? 0 : above;
    Tmp32 -= 0x18;
    u16 waves = (t >> 2 & 7) + Tmp32;
    W8(0x804E) = waves < 0x7F ? waves : 0x7F;
}
NATIVE(0xB5DF4F, colour_island, RTS, 0) { colour_island(); }
