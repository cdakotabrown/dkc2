/* A map is opened ($B5CDFD, A = its number): the level's memory cleared, the screen loaded, the Kongs put on their place, and the frames begin.
 * None of this returns (leave_to, c/game.h). The frames: c/level_mapframes.c; what is called: c/map_screen.c and the map's own code in $B4. docs/map.md. */
#include "game.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"

#define WayFlags        W16(0x06A3)     /* bit 5: the Kongs walk by themselves; bit 6: the other player's turn; bit 15: a talk is due */
#define TalkFlags       W16(0x06A5)     /* bit 6: the island is shown for K. Rool's fall */
#define MapPlaceNext    W16(0x06AD)
#define MapNumber       W16(0x06B1)
#define FrameProgram8   W8(0x0096)
#define UploadProgram8  W8(0x0094)
#define KongOnMap       W16(0x0790)     /* what the Kong's object gets at +$12: open what it is */
enum { MAPS = 15, MAP_SCREENS = 0xB5CE1C,   /* by map: a routine of 15 bytes: `jsr` its own loader, `jmp` the start, the loader: `jsr $E0A1` and six bytes */
       START_MAP_FRAMES = 0xB5CFF6,         /* A: the frame of the next pictures; waits for the end of a vblank, NMI on, sleeps */
       ISLAND_FRAMES = 0x8CE9, WORLD_FRAMES = 0x8CF1, FALL_FRAMES = 0x8CED, TALK_FRAME = 0x8CD9 };

static void near(u32 at, u16 to) { original_at(at, 0xB50000 | to, RTS); }
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }

/* $B5E0A1: the six bytes after the call: tiles, registers, palette (word), upload program, frame program. It takes its own return address
 * from the stack to find them and so returns to the caller of its caller. */
static void load_map_screen(void)
{
    cpu.x = pull16() + 1;
    cpu.db = 0xB5;
    far(0xB5E0A5, 0x8085B5);                                /* VRAM cleared */
    cpu.a = rom8(0xB50000 | cpu.x);
    push16(cpu.x); far(0xB5E0B0, 0xBB80B0); cpu.x = pull16() + 1;       /* the tiles */
    cpu.a = rom8(0xB50000 | cpu.x);
    push16(cpu.x); far(0xB5E0BD, 0xBB80AC); cpu.x = pull16() + 1;       /* the registers */
    cpu.a = rom16(0xB50000 | cpu.x);
    push16(cpu.x); cpu.y = 0; cpu.x = 0x40; far(0xB5E0CD, 0xBB8089); cpu.x = pull16() + 2;      /* 64 colours from 0 */
    UploadProgram8 = rom8(0xB50000 | cpu.x);
    FrameProgram8 = rom8(0xB50000 | (u16)(cpu.x + 1));
}

/* the end of both starts: the picture's registers, the first brightness, the frame */
static void first_frame(u32 at, u16 frames)
{
    regr8(0x4211);                                          /* an IRQ that is due is forgotten */
    reg8(0x2103, 0x80);                                     /* sprites: the priority turns with the address */
    reg8(0x420D, 0x01);                                     /* fast ROM */
    cpu.m = 0; cpu.a = 0x0100; far(at, 0x808C2E);           /* set_brightness: from dark */
    far(at + 4, 0x808CA8);                                  /* prepare_oam_dma */
    WayFlags &= ~0x0060;
    cpu.a = (WayFlags & 0x8000) ? TALK_FRAME : frames;
    leave_to(START_MAP_FRAMES);
}

static void start_clean(void) { cpu.c = cpu.e; cpu.e = 0; cpu.i = 1; cpu.m = cpu.xf = 0; cpu.d = 0; cpu.s = 0x01FF; }      /* `clc`, `xce`, `sei`, `rep #$30` */

/* $B5CEF0 */
static void start_world_map(void)
{
    start_clean();
    near(0xB5CEFD, 0xCEEB);                                 /* forget_objects */
    near(0xB5CF00, 0xD96E);                                 /* the Kongs are made */
    far(0xB5CF03, 0xB480CD);                                /* the map hears what happened in the level */
    if (!(WayFlags & 0x0020)) {
        far(0xB5CF10, 0xB49C2A);                            /* put_kongs_on_place */
        if (!(WayFlags & 0x0040)) near(0xB5CF1D, 0xD23F);   /* start_walking */
    }
    W16(ActiveKong + 0x12) = KongOnMap;
    first_frame(0xB5CF3D, WORLD_FRAMES);
}

/* $B5CF63 */
static void start_island(void)
{
    start_clean();
    near(0xB5CF70, 0xCEEB);
    far(0xB5CF73, 0xB480CD);
    far(0xB5CF77, 0xB49C2A);
    near(0xB5CF7B, 0xD580);                                 /* set_up_island */
    if (TalkFlags & 0x0040) {                               /* K. Rool's fall. The original forgot `sep #$20` here: each register gets a second byte */
        regr8(0x4211); regr8(0x4212);
        reg16(0x2103, 0x0080);                              /* and so a zero goes to the sprites' memory */
        reg16(0x420D, 0x0001);
        W16(0x0512) = 0x000F;                               /* bright at once, no fade */
        far(0xB5CFEA, 0x808CA8);
        FrameCounter = 0;
        cpu.a = FALL_FRAMES; leave_to(START_MAP_FRAMES);
    }
    if (MapPlaceNext != 0 && !(WayFlags & 0x0040)) near(0xB5CF96, 0xD23F);
    first_frame(0xB5CFAD, ISLAND_FRAMES);
}

/* $B5CDFD */
static void open_map(u16 map)
{
    MapNumber = map;
    far(0xB5CE01, 0xBB91D9);                                /* screen off */
    far(0xB5CE05, 0x8088D2);
    far(0xB5CE09, 0x80858B);                                /* the registers reset */
    far(0xB5CE0D, 0x808E6A);                                /* the level's memory cleared */
    cpu.db = 0xB5;
    u16 screen = rom16(MAP_SCREENS + MapNumber * 2);        /* maps 10-14, the lost world, have one screen */
    push16(screen + 2);                                     /* as the original's two calls leave the stack */
    push16(screen + 8);
    load_map_screen();
    cpu.s += 2;                                             /* its `rts`: back into the screen's routine, at the `jmp` */
    if (MapNumber == 0) start_island();                     /* the screen's `jmp`: $CF63 for the island, $CEF0 for all others */
    start_world_map();
}
NATIVE(0xB5CDFD, open_map, JMP, 0)
{
    ASSUME(cpu.a < MAPS);                                   /* behind the table of 15 is code */
    open_map(cpu.a);
}
