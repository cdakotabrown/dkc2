/* The frames of two screens of text in bank $BA: before a bonus room ($BAB31E) and the staff roll ($BAB6F6). The frame routine $808CC9 calls
 * them through the pointer $067D ($BAB31B) each picture. Both can leave. Their set-ups and the lines' drawing: c/anim_text.c. docs/anim.md. */
#include "game.h"
#include "kernel.h"
#include "level.h"

#define BrightnessFade  W16(0x0512)
#define WayFlags        W16(0x06A3)     /* here bit 13: which way the letters wave */
#define TalkFlags       W16(0x06A5)     /* the roll: 2 the picture is due, 4 the scrolling has ended, $40 a line is ready for VRAM */
#define Count           W16(0x0650)
#define LineInVram      W16(0x0652)
#define WaveTime        W16(0x0656)
#define SpritesToWave   W16(0x065A)
#define Wait            W16(0x065E)     /* bonus: pictures until the screen ends by itself; roll: pixels until the next line */
#define Slowly          W16(0x0660)     /* counts pictures down */
#define NextLine        W16(0x0662)     /* roll: address of the next line of text */
#define Scrolled        W16(0x0664)
#define RollExit        W16(0x067F)
#define PadHeld         W16(0x050E)
#define PadPressed      W16(0x0510)
#define OtherLanguage   W16(0x0617)
#define TextFrom        W16(0x00CE)
enum { MODE_LOAD_LEVEL = 0x87E1, EXIT_RESTART = 0xB8F9, EXIT_STORY = 0xB8FD, FADE_OUT = 0x810F };

static void near(u32 at, u16 to) { original_at(at, 0xBA0000 | to, RTS); }
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void dma(u16 size, u16 vram, u16 from, u8 bank)     /* channel 0 to VRAM */
{
    reg16(0x4305, size);
    reg16(0x2116, vram);
    reg8(0x4300, 0x01); reg8(0x4301, 0x18);
    reg16(0x4302, from); reg8(0x4304, bank);
    reg8(0x4307, 0);
    reg8(0x420B, 0x01);
}
static void fade_and_show(u32 at)
{
    cpu.m = cpu.xf = 0;
    far(at, 0x808C39);                                      /* run_fade */
    reg8(0x2100, Brightness);
}

/* $BAB31E: the letters are sprites, in pairs of two rows: every WaveTime pictures one row goes 2 pixels to the left and the other to the right,
 * the next time back. Ends after Wait pictures or with a button: fades out, and dark, the level is loaded. */
static void bonus_text_frame(void)
{
    reg16(0x4302, 0x0200); reg16(0x4308, 0x0200);           /* the sprites to OAM */
    reg16(0x4305, 0x0220);
    reg16(0x4300, 0x0400);
    reg8(0x4304, 0);
    reg8(0x420B, 0x01);
    fade_and_show(0xBAB33F);
    if (--Slowly == 0) {
        Slowly = WaveTime;
        Count = SpritesToWave;
        ASSUME((u16)(Count - 1) < 34);                      /* groups of four sprites, all inside the buffer of 136; 0 would go through all memory */
        WayFlags ^= 0x2000;
        u16 step = (WayFlags & 0x2000) ? -0x0200 : 0x0200;  /* the high byte of a sprite's first word is its y: so this waves up and down */
        for (u16 x = 0x0200; ; x += 0x10) {
            W16(x) += step;       W16(x + 4)  = W16(x) + 0x0800;
            W16(x + 8) -= step;   W16(x + 12) = W16(x + 8) + 0x0800;
            if (--Count == 0) break;
        }
    }
    if (--Wait != 0) {
        if ((BrightnessFade & 0x000F) == 0) { cpu.a = MODE_LOAD_LEVEL; leave_to(SET_MODE_AND_WAIT); }
        if ((BrightnessFade & 0x000F) != 0x000F) return;
        far(0xBAB3EA, 0x80897C);                            /* read_pads; may leave */
        if (!(PadPressed & 0xF0C0)) return;
    }
    cpu.a = FADE_OUT; far(0xBAB3F9, 0x808C2E);              /* set_brightness */
}
NATIVE(0xBAB31E, bonus_text_frame, RTL_OR_JMP, 0) { bonus_text_frame(); }

static u8 text(u16 at, u16 more) { return mem8(((u32)cpu.db << 16) + at + more); }     /* `lda a:$0001,x`: past the bank's end it reads on in the next */

/* $BAB6F6: the roll. A line of text is 16 pixels; every second picture the screen scrolls one pixel. Characters that are no line:
 * 0 an empty line, $60 nothing, $61 the scrolling ends, $62 the picture is shown, $63 fade out and go on with $BAB8FD. */
static void staff_roll_frame(void)
{
    if (TalkFlags & 0x0002) {
        TalkFlags &= ~0x0002;
        dma(0x0660, 0x5800, 0x0000, 0xFC);
        dma(0x0240, LineInVram, 0x7D13, 0xF5);
        W16(0x0666) = 0xFF08;
    }
    if (TalkFlags & 0x0040) {
        TalkFlags &= ~0x0040;
        dma(0x0080, LineInVram, 0x3E00, 0x7E);              /* the line made in the picture before */
    }
    fade_and_show(0xBAB7A6);
    if (BrightnessFade == 0) {                              /* dark: `jmp ($067F)` */
        ASSUME(RollExit == EXIT_RESTART || RollExit == EXIT_STORY);     /* the two values this routine sets before it fades out */
        if (RollExit == EXIT_RESTART) leave_to(RESTART);
        original(0xBAB8FD, RTL);
        return;
    }
    bool scroll = false;
    if (--Slowly == 0) {
        Slowly = 2;
        scroll = true;
        if (--Wait == 0) {
            Wait = 0x10;
            if (!(TalkFlags & 0x0004)) LineInVram = (u16)(LineInVram + 0x40) >= 0x7800 ? 0x7000 : LineInVram + 0x40;
            u16 x = NextLine;
            u8 c = text(x, 0);
            bool ready = true;
            if (c == 0) {
                Wait = 0x10;
                cpu.x = x; near(0xBAB809, 0xB60F);          /* an empty line */
                NextLine++;
            } else if (c == 0x61) { TalkFlags |= 0x0004; NextLine++; ready = false; }
            else if (c == 0x62) { TalkFlags |= 0x0002; NextLine++; ready = false; }
            else if (c == 0x63) {
                Wait = 0x63;
                cpu.a = FADE_OUT; far(0xBAB84A, 0x808C2E);
                RollExit = EXIT_STORY;
                ready = false;
            } else if (c == 0x60) { NextLine++; ready = false; }
            else if ((text(x, 1) & 0x08) && !OtherLanguage) {     /* a line that has a French one behind it: that one is passed over */
                cpu.x = x; near(0xBAB883, 0xB580);          /* the line is made */
                x = TextFrom;
                NextLine = x;
                NextLine += text(x, 0) + 3;
            } else {
                if (text(x, 1) & 0x08) x = NextLine += c + 3;      /* French: the English one is passed over */
                cpu.x = x; near(0xBAB89E, 0xB580);
                NextLine = TextFrom;
            }
            if (ready) TalkFlags |= 0x0040;
        }
    }
    if (scroll && !(TalkFlags & 0x0004)) {
        Scrolled++;
        reg8(0x210E, Scrolled & 0xFF); reg8(0x210E, Scrolled >> 8);
    }
    if (!(TalkFlags & 0x0004)) return;
    if (BrightnessFade != 0x000F) return;                   /* the end: a button fades out, and then the game starts again */
    far(0xBAB8DE, 0x80897C);
    if (!(PadHeld & 0xD0C0)) return;
    RollExit = EXIT_RESTART;
    cpu.a = FADE_OUT; far(0xBAB8F4, 0x808C2E);
}
NATIVE(0xBAB6F6, staff_roll_frame, RTL_OR_JMP, 0) { staff_roll_frame(); }
