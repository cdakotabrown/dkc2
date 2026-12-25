/* The frames of the maps in bank $B5: the island ($B5D13B), a world ($B5D334), K. Rool's fall ($B5D4A7), and the three ways out of them
 * ($B5D2CA, $B5D44A, $B5D47A). None returns (leave_to, c/game.h). What they call is c/map_screen.c and the map's own code in $B4. docs/map.md. */
#include "game.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define WayFlags        W16(0x06A3)     /* bit 0: leave (a level or a map was chosen); bit 5: the Kongs walk by themselves; bit 6: the other player's turn; bit 15: a talk is due */
#define TalkFlags       W16(0x06A5)     /* bit 4: the other player goes on; bit 13: the saved map is wanted; bit 14 */
#define IslandPlace     W16(0x06A9)
#define MapPlace        W16(0x06AB)
#define RoadPoint       W16(0x06AF)
#define MapNumber       W16(0x06B1)     /* 0 the island, 1-9 worlds, 10-14 the lost world */
#define MapState        W16(0x08FC)     /* bit 2: the lost world's picture changes (after K. Rool's fall) */
#define FallScene       W16(0x08FE)
#define NextFrame       W16(0x0020)     /* where the next picture's NMI goes */
#define NextMode        W16(0x0024)
#define FallCameraSpeed W16(0x00D2)
#define ROWS(o)         W16(0x8051 + (o))   /* in bank $7E: the HDMA tables of the island's layers, five bytes a row: BG vertical scroll */
enum { WORLD_TILES = 0xB5D31C /* 8 words: the lost world's moving tiles in $FA */, CHANGED_TILES = 0xB5D32C /* 4 words */, FIRST_PLACES = 0xB4C44C /* by map: where the Kongs stand */ };
enum { LEAVE_FOR_MAP = 0xB5D2CA, LEAVE_FOR_OTHER_PLAYER = 0xB5D44A, LEAVE_FOR_LEVEL = 0xB5D47A, LOAD_LEVEL = 0x8087E1,
       ISLAND_END = 0xB5D238, WORLD_END = 0xB5D443 /* both: the sprites' transfer, then the sleep */, FALL_END = 0xB5D56D /* `bne` on the brightness: the sleep, or the talk */ };
enum { TALK_FRAME = 0x8CD9, MODE_SAVED_MAP = 0x87D9, FRAME_OF_MODE = 0x8608, ROOL = 0x1364 };

static void near(u32 at, u16 to) { original_at(at, 0xB50000 | to, RTS); }       /* the original's own return addresses on the stack */
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void dma_tiles(u16 from, u16 size)        /* channel 1, from bank $FA, to where VMADD points */
{
    reg16(0x4312, from); reg16(0x4318, from);
    reg16(0x4315, size);
    reg16(0x4310, 0x1801);
    reg8(0x4314, 0xFA);
    reg8(0x420B, 0x02);
}
/* the island's picture is in rows that scroll one pixel apart: 6 rows of two entries, 8 of four */
static void island_rows(void)
{
    ROWS(0) = ROWS(5) = CameraY;
    u16 x = 0;
    for (int n = 6; n != 0; n--, x += 0x0A) { ROWS(0x0A + x) = CameraY; ROWS(0x0F + x) = CameraY - 1; }
    for (int n = 8; n != 0; n--, x += 0x14) { ROWS(0x0A + x) = ROWS(0x0F + x) = CameraY; ROWS(0x14 + x) = ROWS(0x19 + x) = CameraY - 1; }
}

/* What the comparison cannot see by itself (it runs the frames at moments of other screens, too, with invented values):
 * the assumptions of send_sprite_tiles (c/level_sprites.c): the queue ends within its room and its pictures are in ROM;
 * and DMA channel 0 is as prepare_oam_dma ($808CAC) leaves it at the end of every frame: the sprites' buffer, $220 bytes to OAM.
 * Set up for something else, the transfer at the frame's start can run over the stack's page. */
#define SPRITES_READY() ASSUME((regr8(0x4300) | regr8(0x4301) << 8) == 0x0400 && (regr8(0x4302) | regr8(0x4303) << 8) == 0x0200 && regr8(0x4304) == 0 && (regr8(0x4305) | regr8(0x4306) << 8) == 0x0220)
#define SPRITE_TILES() do { ASSUME(W16(0x1730) <= 0x80); \
    for (u16 entry = 0; W16(0x1732 + entry + 6) & 0x8000; entry += 8) { ASSUME(entry < 0x100 - 8); ASSUME((W16(0x1732 + entry + 6) & 0xC0) == 0xC0); } } while (0)

/* and what the map's frame $B48368 (c/shop_mapframe.c) assumes, for the same reasons: one of the 15 maps, and a name with at least one letter (without one that
 * frame sends 65536 bytes to VRAM, the stack's page among them, and what lies below the stack pointer is not the same in C) */
#define MAP_READY() ASSUME(MapNumber < 15 && W8(0x0682) != 0)

/* $B5D1AC: the rest of the island's frame; a world's frame goes on here while the Kongs walk by themselves */
static void island_frame_rest(void)
{
    if (BrightnessFade == 0 && (TalkFlags & 0x0010)) leave_to(LEAVE_FOR_OTHER_PLAYER);
    if ((WayFlags & 0x8000) && BrightnessFade == 0) NextFrame = TALK_FRAME;
    if ((TalkFlags & 0x2000) && BrightnessFade == 0) {
        TalkFlags &= ~0x2000;
        NextMode = MODE_SAVED_MAP;
        cpu.a = FRAME_OF_MODE; leave_to(WAIT_FOR_FRAME_DB);
    }
    far(0xB5D1F5, 0x80897C);                                /* read_pads_far; may leave */
    FrameCounter++;
    if ((MapPlace >= 0x72 && MapPlace <= 0x76) || (WayFlags & 0x0020)) far(0xB5D229, 0xB38007);       /* the objects */
    else {
        near(0xB5D221, 0xCDDE);                             /* animate_kongs */
        near(0xB5D224, 0xDA3D);                             /* move_island */
    }
    far(0xB5D22D, 0xB5A8DA);                                /* sort_sprites */
    near(0xB5D231, 0xD48E);                                 /* draw_map_sprites */
    far(0xB5D234, 0x808C39);                                /* run_fade */
    leave_to(ISLAND_END);
}

/* $B5D13B */
static void island_frame(void)
{
    cpu.db = 0xB5; cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    reg16(0x420B, 0x1E01);                                  /* the sprites; HDMA channels 1-4 */
    far(0xB5D14A, 0xB5A919);                                /* send_sprite_tiles */
    island_rows();
    near(0xB5D194, 0xDF4F);                                 /* colour_island */
    far(0xB5D197, 0xB48368);                                /* the map's frame */
    if ((WayFlags & 0x0001) && BrightnessFade == 0) leave_to(LEAVE_FOR_MAP);
    island_frame_rest();
}
NATIVE(0xB5D13B, island_frame, JMP, 0) { SPRITES_READY(); SPRITE_TILES(); MAP_READY(); island_frame(); }

/* $B5D2CA: from the island into a world's map, or (walking by themselves) along the road */
static void leave_for_map(void)
{
    push8(cpu.db);
    WayFlags &= ~0x0001;
    if (WayFlags & 0x0020) {
        far(0xB5D2DB, 0xB49C2A);                            /* put_kongs_on_place */
        near(0xB5D2DF, 0xD23F);                             /* start_walking */
    } else {
        IslandPlace = MapPlace;
        MapNumber = MapPlace + 1;
        cpu.db = 0xB4;
        MapPlace = mem16(FIRST_PLACES + (u16)(MapNumber * 2));     /* `ldy $C44C,x`: an index that is too large reads on in bank $B5, its low memory */
        far(0xB5D303, 0xB49C2A);
        MapNumber = IslandPlace + 1;
    }
    far(0xB5D310, 0xB489ED);                                /* enter_map */
    cpu.a = MapNumber;
    cpu.db = pull8();
    leave_to(OPEN_MAP);
}
NATIVE(0xB5D2CA, leave_for_map, JMP, 0) { leave_for_map(); }

/* $B5D44A: the contest's other player goes on */
static void leave_for_other_player(void)
{
    far(0xB5D44A, 0xB49BDC);                                /* clear_new_ways */
    far(0xB5D44E, 0xBBC85B);                                /* swap_players */
    TalkFlags = (TalkFlags & ~0x0010) | 0x4000;
    WayFlags |= 0x0040;
    RoadPoint = 0;
    NextMode = MODE_SAVED_MAP;
    cpu.m = cpu.xf = 0; cpu.a = FRAME_OF_MODE; leave_to(WAIT_FOR_FRAME_DB);
}
NATIVE(0xB5D44A, leave_for_other_player, JMP, 0) { leave_for_other_player(); }

/* $B5D47A */
static void leave_for_level(void)
{
    MapLevel = LevelNumber;
    WayFlags &= ~0x0001;
    cpu.m = cpu.xf = 0;
    leave_to(LOAD_LEVEL);
}
NATIVE(0xB5D47A, leave_for_level, JMP, 0) { leave_for_level(); }

/* $B5D334 */
static void world_frame(void)
{
    cpu.db = 0xB5; cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    u16 dma = 0x0001;
    if (MapNumber >= 0x0A) {                                /* the lost world: tiles that move, every eighth frame */
        reg16(0x2116, 0x6390);
        if (!(FrameCounter & 7)) dma_tiles(rom16(WORLD_TILES + ((FrameCounter >> 2) & 0x0E)), 0x0380);
        if ((MapState & 0x0004) && !(FrameCounter & 7)) {   /* and its picture changes in four steps */
            W16(0x8016) = 0x0013;
            u16 step = FallScene;
            if (step == 8) MapState &= ~0x0004;
            else {
                FallScene += 2;
                reg16(0x2116, 0x6010);
                dma_tiles(rom16(CHANGED_TILES + step), 0x0700);
            }
        }
        dma = 0x0401;                                       /* with HDMA channel 2 */
    }
    cpu.m = 0;
    reg16(0x420B, dma);
    far(0xB5D3DF, 0xB5A919);                                /* send_sprite_tiles */
    far(0xB5D3E3, 0xB48368);                                /* the map's frame */
    if (WayFlags & 0x0020) {                                /* walking by themselves: as on the island from here on */
        if (BrightnessFade == 0) leave_to(LEAVE_FOR_MAP);
        island_frame_rest();
    }
    if ((WayFlags & 0x0001) && BrightnessFade == 0) leave_to(LEAVE_FOR_LEVEL);
    if (BrightnessFade == 0 && (TalkFlags & 0x0010)) leave_to(LEAVE_FOR_OTHER_PLAYER);
    if ((WayFlags & 0x8000) && BrightnessFade == 0) NextFrame = TALK_FRAME;
    reg8(0x2100, Brightness);
    cpu.m = 0;
    far(0xB5D42E, 0x80897C);                                /* read_pads_far; may leave */
    FrameCounter++;
    far(0xB5D434, 0xB38007);                                /* the objects */
    far(0xB5D438, 0xB5A8DA);                                /* sort_sprites */
    near(0xB5D43C, 0xD48E);                                 /* draw_map_sprites */
    far(0xB5D43F, 0x808C39);                                /* run_fade */
    leave_to(WORLD_END);
}
NATIVE(0xB5D334, world_frame, JMP, 0) { SPRITES_READY(); SPRITE_TILES(); MAP_READY(); world_frame(); }

static u16 eighth(u16 v) { return (u16)((s16)v >> 3); }

/* $B5D4A7: K. Rool falls onto the island; the camera follows him, eased twice */
static void fall_frame(void)
{
    cpu.s = 0x01FF; cpu.db = 0xB5; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    reg16(0x420B, 0x1E01);
    far(0xB5D4B6, 0xB5A919);                                /* send_sprite_tiles */
    island_rows();
    near(0xB5D500, 0xDF4F);                                 /* colour_island */
    reg8(0x2100, Brightness);
    cpu.m = 0;
    FrameCounter++;
    far(0xB5D50F, 0xBAC7C0);                                /* the sprite buffer cleared */
    near(0xB5D513, 0xDA3D);                                 /* move_island */
    u16 goal = W16(ROOL + 0x0A) - 0x40;                     /* his height, kept within the picture */
    if ((s16)goal < 0) goal = 0;
    if (goal >= 0x0106) goal = 0x0106;
    FallCameraSpeed += eighth(eighth(goal - CameraY) - FallCameraSpeed);
    CameraY += FallCameraSpeed;
    far(0xB5D557, 0xB5A8DA);                                /* sort_sprites */
    far(0xB5D55B, 0xB380EC);                                /* the objects' looping sounds */
    near(0xB5D55F, 0xD48E);                                 /* draw_map_sprites */
    far(0xB5D562, 0x808C39);                                /* run_fade */
    far(0xB5D566, 0x808CA8);                                /* prepare_oam_dma */
    cpu.m = cpu.xf = 0;
    cpu.z = BrightnessFade == 0;                            /* dark: the talk after it (frame $8CD9, talk $8DFA); otherwise the sleep */
    leave_to(FALL_END);
}
NATIVE(0xB5D4A7, fall_frame, JMP, 0) { SPRITES_READY(); SPRITE_TILES(); fall_frame(); }
