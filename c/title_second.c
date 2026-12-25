/* The second ending (the island sinks): set-up ($809F85) and frame ($80A2CF). Neither returns (leave_to, c/game.h).
 * What moves in it is c/title_ending.c. docs/title.md, "Second ending". */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define PictureY        W16(0x17C0)     /* layer 2 up and down: the island shakes (the level's CameraY) */
#define PictureX        W16(0x17BA)
#define QueueLimit      W16(0x0078)     /* UploadQueueLimit (c/level.h) */
#define QueueUsed       W16(0x1730)
#define WAVES(o)        W16(0x8012 + (o))   /* in bank $7E: the HDMA table of the water's lines (channel 1, to BG1HOFS indirectly) */
enum { BLOCKS = 0x0D84, BLOCK_SIZE = 0x5E, BLOCKS_END = 0x16B2 };      /* the objects' blocks, used as this screen's own things */
enum { LIGHT = 0x0D84, ROCK = 0x0DE2, ROCK2 = 0x0E40, HAIR = 0x0E9E, SHIP = 0x0EFC };
enum { SECOND_ENDING_FRAME = 0xA2CF, WAIT_FOR_MENU_FRAME = 0x80B0EE, FRAME_END = 0x80A49C /* ($20) = A, then the sleep at $80A49E */ };

static void near(u32 at, u16 to) { original_at(at, 0x800000 | to, RTS); }       /* the original's own return addresses on the stack */
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void effect(u32 at, u16 e) { cpu.a = e; far(at, 0xB58021); }
static void unpack_at(u32 at, u32 from) { cpu.x = (u16)from; cpu.y = from >> 16; cpu.a = 0; far(at, 0xBB8D91); }       /* to $7F0000 */
static void to_vram(u32 at, u16 vram, u16 size) { reg16(0x2116, vram); cpu.x = 0x7F; cpu.a = 0; cpu.y = size; far(at, 0x80895F); }
static void palette(u32 at, u16 from, u16 colours, u16 first) { cpu.y = first; cpu.x = colours; cpu.a = from; far(at, 0xBB8089); }
static void hdma(u16 channel, u16 mode_and_register, u16 table, u8 bank)
{
    reg16(0x4300 + channel * 16, mode_and_register); reg16(0x4302 + channel * 16, table); reg8(0x4304 + channel * 16, bank); reg8(0x4307 + channel * 16, 0);
}
/* $809F85 */
static void open_second_ending(void)
{
    far(0x809F85, 0xBB91D9); cpu.db = 0x80;                 /* screen_off */
    near(0x809F8B, 0x8591);                                 /* VRAM cleared */
    far(0x809F8E, 0x80858B);                                /* registers reset */
    far(0x809F92, 0x808E6A);                                /* the level's memory cleared */
    far(0x809F96, 0xBB91F7);                                /* the list of objects reset */
    FrameCounter = 0;
    for (u16 i = 0x32; i != 0xD1; i++) W16(i) = 0xCCCC;     /* $32-$D1 */
    cpu.a = 0x0024; far(0x809FAD, 0xB5800C);                /* song $24 */
    W16(0x2E) = 0xAA55; W16(0x30) = 0xFFFF;                 /* the random numbers' start */
    for (s16 i = 0x1E; i >= 0; i -= 2) W16(0x32 + i) = 0;
    reg16(0x2105, 0x0009);                                  /* mode 1, layer 3 in front */
    reg16(0x212C, 0x1013);
    reg16(0x212E, 0x0010);
    reg16(0x2126, 0x4030);
    reg16(0x2128, 0xFF80);
    reg16(0x212A, 0x0100);
    reg16(0x2124, 0x0F00);
    reg16(0x2130, 0x2202);
    reg16(0x210B, 0x0626);
    reg16(0x2107, 0x7C78);
    reg16(0x210D, 0); reg16(0x210D, 0);                     /* 16 bits wide each: the next register gets a 0, too */
    reg16(0x210F, 0); reg16(0x210F, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0xFF);
    reg8(0x2110, 0xFF); reg8(0x2110, 0xFF);
    hdma(1, 0x0F02, 0x8012, 0x7E);                          /* BG2HOFS, one byte twice: the waves */
    hdma(2, 0x2601, 0x9F6C, 0x80);                          /* the window's edges */
    hdma(3, 0x2103, 0x9E95, 0x80);                          /* colours: CGADD and CGDATA, five tables */
    hdma(4, 0x2103, 0x9EC0, 0x80);
    hdma(5, 0x2103, 0x9EEB, 0x80);
    hdma(6, 0x2103, 0x9F16, 0x80);
    hdma(7, 0x2103, 0x9F41, 0x80);
    cpu.m = cpu.xf = 0;
    WAVES(0) = 0x0060; WAVES(1) = 0x0000;                   /* 96 lines still; then lines of 4, of which only two of each ten bytes are set here; then of 2 */
    u16 x = 0;
    for (; x != 0x46; x += 0x0A) { WAVES(3 + x) = 0x0004; WAVES(4 + x) = 0x0001; WAVES(6 + x) = 0x0004; WAVES(7 + x) = 0x0000; }
    for (; x != 0xBA; x += 0x0C) {
        WAVES(3 + x) = 0x0002; WAVES(4 + x) = 0x0002; WAVES(6 + x) = 0x0002; WAVES(7 + x) = 0x0001;
        WAVES(9 + x) = 0x0002; WAVES(10 + x) = 0x0000; WAVES(12 + x) = 0x0002; WAVES(13 + x) = 0x0001;
    }
    WAVES(3 + x) = 0x0000;
    unpack_at(0x80A13C, 0xF99400); to_vram(0x80A14F, 0x2000, 0x8000);
    unpack_at(0x80A15C, 0xF661C1); to_vram(0x80A16F, 0x6000, 0x4000);
    unpack_at(0x80A17C, 0xF9C775); to_vram(0x80A18F, 0x7C20, 0x0700); to_vram(0x80A1A2, 0x7C00, 0x0700);
    unpack_at(0x80A1AF, 0xF67D1B); to_vram(0x80A1C2, 0x7800, 0x0800);
    PictureX = 0;
    PictureY = 0;
    /* five things in the first five blocks: $00 state, $02, $06 x, $0A y, $12, $1A picture */
    W16(LIGHT + 0x1A) = 0x0000; W16(LIGHT) = 0x0004; W16(LIGHT + 6) = 0x0036; W16(LIGHT + 2) = 0x0100; W16(LIGHT + 0x0A) = 0x0030; W16(LIGHT + 0x12) = 0x0000;
    W16(ROCK + 0x1A) = 0x351C; W16(ROCK) = 0x0004; W16(ROCK + 6) = 0x0038; W16(ROCK + 2) = 0x0101; W16(ROCK + 0x0A) = 0x0068; W16(ROCK + 0x12) = 0x2280;
    W16(ROCK2 + 0x1A) = 0x3520; W16(ROCK2) = 0x0004; W16(ROCK2 + 6) = 0x0038; W16(ROCK2 + 2) = 0x0102; W16(ROCK2 + 0x0A) = 0x0068; W16(ROCK2 + 0x12) = 0x24A0;
    W16(HAIR + 0x1A) = 0x3538; W16(HAIR) = 0x0004; W16(HAIR + 6) = 0x00B8; W16(HAIR + 2) = 0x0101; W16(HAIR + 0x0A) = 0x0060; W16(HAIR + 0x12) = 0x26C0;
    W16(SHIP + 0x1A) = 0x3558; W16(SHIP) = 0x0004; W16(SHIP + 6) = 0x0040; W16(SHIP + 2) = 0x00FF; W16(SHIP + 0x0A) = 0x0066; W16(SHIP + 0x12) = 0x2860;
    palette(0x80A28C, 0x420E, 0x20, 0x00);
    palette(0x80A299, 0x416E, 0x20, 0x80);
    palette(0x80A2A9, rom16(0xFD6044) - 2, 0x04, 0xD0);
    regr8(0x4211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 0x01);
    cpu.m = cpu.xf = 0;
    FrameCounter = 0;
    cpu.a = 0x0300; near(0x80A2C3, 0x8C32);                 /* set_brightness: fade in */
    near(0x80A2C6, 0x8CAC);                                 /* prepare_oam_dma */
    cpu.a = SECOND_ENDING_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x809F85, open_second_ending, JMP, 0) { open_second_ending(); }

/* $80A2CF */
static void second_ending_frame(void)
{
    cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    reg16(0x420B, 0xFE01);                                  /* the sprites; HDMA channels 1-7 */
    WAVES(0) = ((FrameCounter >> 2) & 7) + 0x62;            /* the water's first line goes up and down */
    palette(0x80A2F4, 0x418E, 0x04, 0x90);
    far(0x80A2F8, 0xB5A919);                                /* send_sprite_tiles */
    reg8(0x2110, PictureY); reg8(0x2110, 0);
    reg8(0x2100, Brightness);
    cpu.m = 0;
    W16(0x20) = 0xF3E6;                                     /* until this frame is through, an NMI only returns */
    near(0x80A318, 0x8C3D);                                 /* run_fade */
    call_near(0x80A31B); read_pads(); returned_near();      /* may leave (c/kernel_pads.c) */
    if (++FrameCounter == 0) FrameCounter = W16(0x1000);
    cpu.x = LIGHT; near(0x80A32A, 0xA545);                  /* move_light */
    cpu.x = HAIR;  near(0x80A330, 0xA518);                  /* move_hair */
    cpu.x = SHIP;  near(0x80A336, 0xA4B7);                  /* move_ship */
    if (FrameCounter >= 0x0500 && !(BrightnessFade & 0x8000) && PadPressed) BrightnessFade = 0x820F;
    cpu.m = cpu.xf = 0;
    if (BrightnessFade == 0x8201) leave_to(RESTART);        /* the game starts again */
    if (FrameCounter == 0x40 || FrameCounter == 0x80) { effect(0x80A36A, 0x056F); effect(0x80A371, 0x0670); }
    /* three quakes: frames $40-$4F, $80-$9F, $B0-$10F */
    u16 quake = FrameCounter - 0x40;
    if (quake >= 0x10) { quake = FrameCounter - 0x80; if (quake >= 0x20) { quake = FrameCounter - 0xB0; if (quake >= 0x60) quake = 0; } }
    PictureY = (quake & 3) - 1;
    if (FrameCounter == 0xB0 || FrameCounter == 0xF0) { effect(0x80A3AF, 0x0515); effect(0x80A3B6, 0x0619); }
    if (FrameCounter == 0xB2) { effect(0x80A3C4, 0x0771); effect(0x80A3CB, 0x0472); }
    if (!(FrameCounter & 0x0F) && (u16)(FrameCounter - 0xB0) < 0x68) {         /* every 16 frames a puff near the first rock */
        near(0x80A3DF, 0xA4A1);                             /* find_free_block: X, Z */
        if (cpu.z) {
            u16 puff = cpu.x;
            W16(puff + 2) = 0x0103;
            W16(puff + 0x1A) = 0x16DC;
            W16(puff + 0x0A) = (title_random() & 0x1F) + W16(ROCK + 0x0A) - 0x30;
            W16(puff + 6) = (title_random() & 0x1F) + W16(ROCK + 6) - 0x10;
            W16(puff) = 0x0001;
            W16(puff + 0x12) = ((FrameCounter << 1) & 0xE0) + 0x2AE0;
        }
    }
    if (!(FrameCounter & 3))                                /* the puffs' pictures: the next one every fourth frame, gone after the last */
        for (u16 block = BLOCKS; block != BLOCKS_END; block += BLOCK_SIZE) {
            if (W16(block) != 1) continue;
            u16 picture = W16(block + 0x1A) + 4;
            if (picture >= 0x1718) { picture = 0; W16(block) = 0; }
            W16(block + 0x1A) = picture;
        }
    cpu.m = cpu.xf = 0;
    far(0x80A44D, 0xB5A8DA);                                /* sort_sprites */
    W16(0x70) = 0x0200;
    for (u16 i = 0; i < 0x20; i += 2) W16(0x0400 + i) = 0;
    QueueLimit = 0x0044;
    far(0x80A48B, 0xB59F40);                                /* draw_all_sprites */
    QueueUsed = 0;
    far(0x80A492, 0x8088B4);
    near(0x80A496, 0x8CAC);                                 /* prepare_oam_dma */
    cpu.a = SECOND_ENDING_FRAME; leave_to(FRAME_END);
}
NATIVE(0x80A2CF, second_ending_frame, JMP, 0) { second_ending_frame(); }
