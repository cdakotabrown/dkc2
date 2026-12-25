/* The two logos: set-up ($8090DA) and frame ($8093B8). Neither returns (leave_to, c/game.h). What the frames show: docs/title.md, "Logos". */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define LogosSeen       W16(0x090F)     /* not 0: a button ends the logos */
#define StarGroup       W16(0x098D)     /* Nintendo's star: which quarter of the logo, -$40, -$20, 0, $20 */
#define StarX           W16(0x098F)
#define StarY           W16(0x0991)
#define StarTime        W16(0x0993)     /* frames of this star */
#define ZoomX           W16(0x007A)     /* what SetZoom ($80B15E) puts into the mode 7 matrix */
#define ZoomY           W16(0x007C)
#define QueueLimit      W16(0x0078)     /* UploadQueueLimit (c/level.h) */
#define PALETTE         0x8928          /* in bank $7E: 256 colours, sent whole in every vblank */
#define TABLE(o)        W8(0x8012 + (o))    /* in bank $7E: three HDMA tables of 16 bytes: mode, layers on the main screen, colour maths */
enum { STAR_COLOURS = 0x80B12E /* 16 bytes */, NINTENDO_COLOURS = 0x80B317 /* 48 words, used from the second */, RARE_COLOURS = 0x80B377 /* 32 times red, green, blue */ };
enum { LOGOS_FRAME = 0x93B8, WAIT_FOR_MENU_FRAME = 0x80B0EE, FADE_AND_WAIT = 0x8097C7 /* RunFade, then the sleep at $8097CA */,
       BEGIN_TITLE_MODE = 0x8085EF, OPEN_COPYRIGHT = 0x80B5FA, LOGOS_END = 0x01A0 };
enum { BUTTONS = 0xD0C0 };
enum { VMADD = 0x2116, M7A = 0x211B, M7B = 0x211C, MPYM = 0x2135 };

static void near(u32 at, u16 to) { original_at(at, 0x800000 | to, RTS); }       /* the original's own return addresses on the stack */
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void unpack_to(u32 at, u32 from, u16 to) { cpu.x = (u16)from; cpu.y = from >> 16; cpu.a = to; far(at, 0xBB8D91); }     /* to $7F:to */
static void to_vram(u32 at, u16 vram, u16 from, u16 size) { reg16(VMADD, vram); cpu.x = 0x7F; cpu.a = from; cpu.y = size; far(at, 0x80895F); }
static void clear_map(u32 at, u16 vram) { cpu.a = vram; near(at, 0xB109); }
static void hdma_table(u16 at, u8 v)        /* 127 lines, 24 lines, then to the picture's end, all with the same value */
{
    W16(0x8012 + at) = 0x007F; W16(0x8012 + at + 1) = v;
    W16(0x8012 + at + 2) = 0x0018; W16(0x8012 + at + 3) = v;
    W16(0x8012 + at + 4) = v; W16(0x8012 + at + 5) = v;
    W16(0x8012 + at + 6) = 0;
}

/* $8090DA */
static void open_logos(void)
{
    near(0x8090DA, 0x90CD);                                 /* one player */
    QueueLimit = 0x002C;
    near(0x8090E2, 0x84F8);                                 /* registers reset */
    near(0x8090E5, 0x8591);                                 /* VRAM cleared */
    FrameCounter = 0;
    W16(0x2E) = 0xAA55; W16(0x30) = 0x3765;                 /* the random numbers' start */
    cpu.a = 0x0011; far(0x8090F7, 0xB58006);                /* load song $11 */
    reg8(0x4200, 0x01);
    reg8(0x2100, 0x8F);
    reg8(0x2101, 0);
    reg8(0x2133, 0);
    cpu.m = cpu.xf = 0;
    reg16(0x2105, 0x0003);                                  /* mode 3 */
    reg16(0x212C, 0x0102);                                  /* layer 2 on the main screen, layer 1 on the sub screen */
    reg16(0x2130, 0x0202);
    reg16(0x210B, 0x0364);
    reg16(0x2107, 0x787C);
    reg16(0x2109, 0x0070);
    reg16(VMADD, 0);
    for (u16 i = 0x4000; i != 0; i--) reg16(0x2118, 0);
    unpack_to(0x809148, 0xFA4C3E, 0);
    reg16(VMADD, 0);
    for (u16 i = 0; i != 0x3400; i++) reg8(0x2119, mem8(0x7F0000 + i));        /* Rare's logo: mode 7 tiles, the high bytes only */
    cpu.m = 0;
    Tmp32 = 0x038B; cpu.a = 0x47BC; cpu.x = 0x00F5; near(0x809175, 0xAFBA);     /* its tile map */
    ZoomY = ZoomX = 0x0100;
    reg8(0x211F, 0x05); reg8(0x211F, 0x01);                 /* mode 7 centre: 261, 215 */
    reg8(0x2120, 0xD7); reg8(0x2120, 0);
    reg8(0x211A, 0x80);
    cpu.m = 0;
    clear_map(0x80919D, 0x7400);
    clear_map(0x8091A3, 0x7000);
    clear_map(0x8091A9, 0x7800);
    clear_map(0x8091AF, 0x7C00);
    unpack_to(0x8091BB, 0xF52FC7, 0);
    W16(0x10100) = 0; W16(0x1013E) = 0;                     /* $7F0100, $7F013E */
    to_vram(0x8091D9, 0x74A0, 0, 0x0340);
    unpack_to(0x8091E6, 0xF80D10, 0); to_vram(0x8091F9, 0x76BA, 0, 0x00C8);
    unpack_to(0x809206, 0xF50004, 0); to_vram(0x809219, 0x78E0, 0, 0x0380);
    unpack_to(0x809226, 0xF56AC9, 0); to_vram(0x809239, 0x7CE0, 0, 0x0380);
    unpack_to(0x809246, 0xF55D4A, 0); to_vram(0x809259, 0x4000, 0, 0x2400);
    unpack_to(0x809266, 0xF8063E, 0); to_vram(0x809279, 0x6000, 0, 0x1000);
    unpack_to(0x809286, 0xD9F7C9, 0); to_vram(0x809299, 0x7000, 0, 0x0800);
    unpack_to(0x8092A6, 0xF5325B, 0);                       /* kept in $7F for the frames $110-$112: */
    unpack_to(0x8092B3, 0xEB2B84, 0);
    unpack_to(0x8092C0, 0xF5325B, 0x0500);
    BrightnessFade = 0x000F;
    for (s16 i = 0x1FE; i >= 0; i -= 2) W16(PALETTE + i) = 0;
    for (s16 i = 0x1C; i >= 0; i -= 2) W16(0x32 + i) = 0;
    hdma_table(0x00, 3);
    hdma_table(0x10, 2);
    hdma_table(0x20, 1);
    reg16(0x4320, 0x0500); reg16(0x4322, 0x8012); reg8(0x4324, 0x7E); reg8(0x4327, 0);     /* channel 2: BGMODE */
    reg16(0x4330, 0x3100); reg16(0x4332, 0x8022); reg8(0x4334, 0x7E); reg8(0x4337, 0);     /* channel 3: CGADSUB */
    reg16(0x4340, 0x2D00); reg16(0x4342, 0x8032); reg8(0x4344, 0x7E); reg8(0x4347, 0);     /* channel 4: TS */
    regr8(0x4211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 0x01);
    cpu.m = cpu.xf = 0;
    StarTime++;
    cpu.a = LOGOS_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x8090DA, open_logos, JMP, 0) { open_logos(); }

/* the hardware's multiplier: M7A (16 bits, signed) times the byte written to M7B; the product's middle byte, at most 31 */
static u8 scaled(u8 colour)
{
    reg8(M7B, colour & 0x1F);
    u8 v = regr8(MPYM);
    return v >= 0x1F ? 0x1F : v;
}
/* a brightness that goes up and comes back: above $300 it is mirrored */
static u16 there_and_back(u16 v) { return v >= 0x0300 ? (v ^ 0x07FF) - 0x0200 : v; }
static void set_factor(u16 v) { reg8(M7A, v); reg8(M7A, v >> 8); }

/* frames $121-$17B: a star on Nintendo's logo, 9 frames each: place it, and its 16 colours by a brightness that goes up and down */
static void star(void)
{
    if ((s16)--StarTime < 0) {
        StarGroup = (title_random() & 0x60) - 0x40;
        StarTime = 8;
    }
    if (StarTime & 0xFFE0) return;
    if (!(StarTime & 7)) {
        StarX = (title_random() & 0x3F) + StarGroup;
        StarY = (((u16)(StarX - StarGroup) ^ 0xFF) >> 1) - 0x50;
    }
    u8 light = (u8)(StarTime << 5);
    if (light & 0x80) light = -light;
    W8(0x32) = light;
    light = (light >> 2) + light;
    reg8(M7A, light); reg8(M7A, 0);
    for (u16 i = 0; i != 16; i++) {
        reg8(M7B, rom8(STAR_COLOURS + i));
        u16 v = regr8(MPYM) & 0x1F;
        Tmp32 = v; Tmp34 = v << 5; W16(0x36) = v << 9;
        u16 blue = W16(0x36) * 3;                           /* one and a half times as blue, at most 31 */
        if (blue >= 0x7C00) blue = 0x7C00;
        W16(PALETTE + i * 2) = (blue & 0x7C00) + Tmp34 + Tmp32;
    }
}

/* frames $118-$17F: Nintendo's logo, colours 33-79: a grey from the table's first byte, blue from the word after it */
static void nintendo_colours(u16 time)
{
    u16 v = time << 5;
    if (v >= 0x0CFF) v = 0x0CFF;
    if (v >= 0x0500) v -= 0x0400;
    if (v >= 0x0500) v -= 0x0400;
    set_factor(there_and_back(v));
    for (u16 i = 2; i != 0x60; i += 2) {
        u8 grey = scaled(rom8(NINTENDO_COLOURS + i));
        Tmp32 = grey | grey << 5;
        reg16(M7B, rom16(NINTENDO_COLOURS + 1 + i) & 0x1F);                     /* 16 bits wide: M7C gets a 0 */
        u16 blue = regr8(MPYM); blue |= regr8(MPYM + 1) << 8;
        if (blue >= 0x1F) blue = 0x1F;
        W16(PALETTE + 0x40 + i) = (blue & 0x1F) << 10 | Tmp32;
    }
}

/* Rare's logo, 32 colours: frames $78-$A0 into colours 0-31, frames $118-$14F into colours 80-111 */
static void rare_colours(u16 time, u16 first)
{
    u16 v = time << 5;
    if (v >= 0x04FF) v = 0x04FF;
    set_factor(there_and_back(v));
    for (u16 i = 0; i != 32; i++) {
        u32 colour = RARE_COLOURS + i * 3;
        Tmp32 = scaled(rom8(colour));
        Tmp32 |= scaled(rom8(colour + 1)) << 5;
        W16(PALETTE + first + i * 2) = scaled(rom8(colour + 2)) << 10 | Tmp32;
    }
}

/* $8093B8 */
static void logos_frame(void)
{
    cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x4312, PALETTE); reg16(0x4318, PALETTE);
    reg16(0x4315, 0x0200);
    reg16(0x4310, 0x2200);
    reg8(0x4314, 0x7E);
    reg8(0x2121, 0);
    reg8(0x420B, 0x02);                                     /* the palette */
    reg16(0x420B, 0x1C00);                                  /* HDMA channels 2-4 */
    if (FrameCounter >= 0xE0) far(0x8093EF, 0x80B15E);      /* set_zoom */
    if (FrameCounter == 0xE0) {                             /* Rare's logo, mode 7 */
        TABLE(1) = TABLE(3) = TABLE(5) = 7;
        reg8(0x2107, 0x74);
        reg8(0x212C, 0x01);
    }
    if (FrameCounter == 0x0110) to_vram(0x80942C, 0x4000, 0x0500, 0x1440);
    if (FrameCounter == 0x0111) {
        to_vram(0x809446, 0x4A20, 0x1940, 0x1440);
        for (u16 i = 0x1E; i != 0; i -= 2) W16(PALETTE + i) = 0;
    }
    if (FrameCounter == 0x0112) {                           /* Nintendo's logo, mode 1 with the star in mode 5's place */
        to_vram(0x80946E, 0x3000, 0x0000, 0x0500);
        TABLE(1) = TABLE(3) = 1; TABLE(5) = 5;
        TABLE(0x11) = TABLE(0x13) = 0x21;
        TABLE(0x21) = TABLE(0x23) = 4;
        TABLE(0x15) = 0;
    }
    reg8(0x2111, StarX); reg8(0x2111, 0);
    reg8(0x2112, StarY); reg8(0x2112, 0);
    reg8(0x2100, Brightness);
    u16 t = FrameCounter - 0xE0;
    if (t < 0x2F) {                                         /* Rare's logo comes nearer: faster, then slower */
        if (t & 0x20) t ^= 0x3F;
        t >>= 1;
        Tmp32 = t;
        ZoomX = ZoomY = (t >> 1) + t + (t & 1) + ZoomY;     /* the bit shifted out is added as the carry */
    }
    cpu.m = cpu.xf = 0;
    near(0x8094DC, 0xB061);                                 /* read_menu_pads */
    FrameCounter++;
    if (FrameCounter == 1) far(0x8094E8, 0xB58009);         /* the song starts */
    if (FrameCounter == 0xF0) for (s16 i = 0x3E; i >= 0; i -= 2) W16(PALETTE + 0xA0 + i) = W16(PALETTE + i);
    if ((u16)(FrameCounter - 0x0121) < 0x5B) star();
    cpu.m = cpu.xf = 0;
    if ((u16)(FrameCounter - 0x0118) < 0x68) nintendo_colours(FrameCounter - 0x0118);
    cpu.db = 0x80;
    t = FrameCounter - 0x0110;
    if (t < 0x40 && t >= 8) rare_colours(t, 0xA0);
    else if ((u16)(FrameCounter - 0x78) < 0x29) rare_colours(FrameCounter - 0x78, 0);
    if (FrameCounter < 0x72) {                              /* a light runs through colours 32-143 and 144-255: white, a blue, then the colour that stays */
        u16 x = (FrameCounter & 0xFF) * 2;
        if (x < 0xE0) W16(PALETTE + 0x40 + x) = W16(PALETTE + 0x120 + x) = 0x7FFF;
        x -= 2;
        if (x < 0xE0) W16(PALETTE + 0x40 + x) = W16(PALETTE + 0x120 + x) = 0x7E10;
        x -= 2;
        if (x < 0xE0) { W16(PALETTE + 0x40 + x) = 0x03E0; W16(PALETTE + 0x120 + x) = 0x01C0; }
    }
    t = FrameCounter - 0x98;
    if (t < 0x40) {                                         /* and wipes them out again, four colours a frame: white, grey, black */
        s16 x = (t & 0x7F) << 3;
        W16(PALETTE + 0x40 + x) = 0x7FFF;
        if ((x -= 2) >= 0) {
            W16(PALETTE + 0x40 + x) = 0x4210;
            for (int n = 0; n < 4 && (x -= 2) >= 0; n++) W16(PALETTE + 0x40 + x) = 0x0000;
        }
    }
    if ((LogosSeen && BrightnessFade == 0x000F && (PadPressed1 & BUTTONS)) || FrameCounter == LOGOS_END) FadeStep = 0x82;
    cpu.m = cpu.xf = 0;
    if (BrightnessFade) leave_to(FADE_AND_WAIT);
    if (FrameCounter < LOGOS_END) leave_to(BEGIN_TITLE_MODE);      /* a button ended them: no copyright line */
    leave_to(OPEN_COPYRIGHT);
}
NATIVE(0x8093B8, logos_frame, JMP, 0) { logos_frame(); }
