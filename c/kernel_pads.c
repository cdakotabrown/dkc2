/* The pads, once in each frame; the pause, which lives in the same routine; the pads of a demonstration. docs/kernel.md.
 * All of these may leave instead of returning (leave_to, c/game.h): out of the level, or to the screen after a demonstration. */
#include "game.h"
#include "kernel.h"
#include "sound.h"

#define WorldFlags      W16(0x0B02)     /* 0010 left and right are swapped, 0020 the pads are dead for a time */
#define DeadPadTime     W16(0x0927)
#define DizzyTime       W16(0x0925)
#define GameFlags       W16(0x08C2)
#define GameFlags2      W16(0x08C4)
#define MapLevel        W16(0x08A8)
#define QueueSentFrame  W16(0x0636)
#define WheelNoiseNow   W16(0x19B0)
#define PlayTime        W16(0x00D5)     /* 32 bits: frames played */
#define PlayTimeHigh    W16(0x00D7)
#define CodeStep        W16(0x19D6)     /* how far the pause's code has been pressed, in bytes of its table */
#define DemoAt          W16(0x05FD)     /* the demonstration's recording: offset of the entry in use */
#define DemoRepeat      W16(0x05FF)     /* frames this entry still lasts */
#define DemoList        W16(0x0601)     /* its address in bank $FE */
#define DemoEnd         W16(0x0603)
enum { PAUSED = 0x0040, START_PAUSE = 0x0010 /* GameFlags2 */, PADS_SWAPPED = 0x0010, PADS_DEAD = 0x0020 };
enum { PAD_START = 0x1000, PAD_SELECT = 0x2000 };
enum { JOY1 = 0x4218, JOY2 = 0x421A, HVBJOY_REG = 0x4212 };
enum { SWAPPED = 0x808B90 /* 16 words: the four direction bits with left and right exchanged */, CODE = 0x808B7C /* pairs of words; the last word is $1000 */ };

static u16 pad(u16 reg) { u8 low = regr8(reg); return low | regr8(reg + 1) << 8; }
static void take(u16 reg, u16 state)       /* state: held, pressed, released of one pad at +0, +4, +8 */
{
    u16 now = pad(reg);
    W16(state + 4) = (now ^ W16(state)) & pad(reg);        /* the register is read twice */
    W16(state + 8) = (now ^ W16(state)) & W16(state);
    W16(state) = now;
}

/* $809025: a demonstration. The real pad only ends it; what the Kongs do comes from a list of pairs (pad, frames) in bank $FE. */
static void end_demo(void) { GameFlags2 &= ~0x8000; DemoMode = 0; }
void read_demo_pads(void)
{
    enum { DEMO_BANK = 0xFE0000, ENDS_DEMO = 0xD000 /* B, Y, Start */, ATTRACT_MODE = 0x86F6 };
    cpu.db = 0x80;
    u16 held = PadHeld1, pressed = PadPressed1;
    take(JOY1, 0x0502);
    u16 real = PadHeld1;
    PadPressed1 = pressed; PadHeld1 = held;                 /* PadReleased1 stays the real pad's */
    if (real & ENDS_DEMO) { end_demo(); leave_to(OPEN_FILE_MENU); }
    if (!((u16)(DemoAt - DemoEnd) & 0x8000)) { end_demo(); cpu.a = ATTRACT_MODE; leave_to(SET_MODE_AND_WAIT); }
    W16(0x36) = DemoList; W16(0x38) = DEMO_BANK >> 16;      /* the pointer the original reads through */
    u16 at = DemoAt;
    if (DemoRepeat == 0) {
        at += 4; DemoAt = at;
        DemoRepeat = mem16((DEMO_BANK | DemoList) + (u16)(at + 2));
    }
    DemoRepeat--;
    u16 now = mem16((DEMO_BANK | DemoList) + at);
    Tmp32 = now;
    PadPressed1 = (now ^ PadHeld1) & now;
    PadHeld1 = now;
}
NATIVE(0x809025, read_demo_pads, RTL_OR_JMP, 0) { read_demo_pads(); cpu.db = 0x80; }

/* $808B19: while the game is paused, four pairs of buttons held one after the other (table CODE) leave the level. Nothing else may be held between
 * them; letting go is allowed. */
static void watch_pause_code(void)
{
    u16 step = CodeStep, held = PadHeld;
    if (held == 0 || held == mem16(CODE + step)) return;
    if (held != mem16(CODE + step + 2)) {
        if (held & ~(mem16(CODE + step) | mem16(CODE + step + 2))) CodeStep = 0;
        return;
    }
    step += 4; CodeStep = step;
    if (mem16(CODE + step + 2) != PAD_START) return;        /* the table's end */
    original(0xBB91D9, RTL);                                /* screen off (loader) */
    play_effect(0x0505);
    for (u32 i = 0; i < 0x10000; i++) short_delay(step);    /* about a second and a half */
    GameFlags &= ~PAUSED;
    leave_to(LEAVE_LEVEL);
}
NATIVE(0x808B19, watch_pause_code, RTS_OR_JMP, 0) { watch_pause_code(); }

/* $808988 */
static void pause_sounds(void) { play_effect(0x075E); play_effect(0x065E); play_effect(0x055E); play_effect(0x045E); }
u16 read_pads(void)                                          /* 0, or not 0: the game is paused */
{
    cpu.db = 0x80;
    while (regr8(HVBJOY_REG) & 1) { }                       /* the console is still reading them */
    cpu.m = 0;
    bool skip = false;
    if (DemoMode) { call_far(0x808982); read_demo_pads(); returned_far(); }
    else {
        if (WorldFlags & PADS_DEAD) {
            if (DeadPadTime & 0x8000) { DeadPadTime += 0x100; WorldFlags |= 2; PadPressed &= ~PAD_START; skip = true; }
            else DeadPadTime -= DizzyTime;
        }
        if (!skip) { take(JOY1, 0x0502); take(JOY2, 0x0504); drop_missing_pads(); }
    }
    if (!skip) {
        u16 whose = TwoPlayerMode == 0 ? 0 : TwoPlayerMode == 1 ? ActiveKongNumber & 2 : TwoPlayerTurn * 2;
        PadHeld = mem16(0x800502 + whose); PadPressed = mem16(0x800506 + whose);
    }
    if (WorldFlags & PADS_SWAPPED) {
        PadHeld = ((rom16(SWAPPED + (PadHeld >> 8 & 0x0F) * 2) ^ PadHeld) & 0x0F00) ^ PadHeld;
        PadPressed = ((rom16(SWAPPED + (PadPressed >> 8 & 0x0F) * 2) ^ PadPressed) & 0x0F00) ^ PadPressed;
    }
    if (!(GameFlags & PAUSED)) {
        bool wanted = GameFlags2 & START_PAUSE;
        GameFlags2 &= ~START_PAUSE;
        if (!wanted) return 0;
        GameFlags |= PAUSED;
        pause_sounds();
        QueueSentFrame = FrameCounter;
    }
    if (PadPressed & PAD_START) {                           /* the pause ends; this frame still counts as paused */
        pause_sounds();
        ReservedVoices = 0; WheelNoiseNow = 0;
        GameFlags &= ~PAUSED;
        return PAUSED;
    }
    if (PlayTime-- == 0) PlayTimeHigh--;                    /* the clock stands: EndOfFrame will count it up again */
    if (PadPressed & PAD_SELECT) {
        cpu.a = MapLevel; original(0xBB825C, RTL);          /* level_is_cleared (loader) */
        if (cpu.c) { GameFlags &= ~PAUSED; leave_to(LEAVE_LEVEL); }
    }
    call_near(0x808AE6); watch_pause_code(); returned_near();
    return 1;
}
NATIVE(0x808988, read_pads, RTS_OR_JMP, A | Z) { cpu.a = read_pads(); cpu.z = !cpu.a; cpu.m = 0; }

/* $80897C: for callers in other banks */
NATIVE(0x80897C, read_pads_far, RTL_OR_JMP, 0) { u8 db = cpu.db; push8(db); call_near(0x80897D); read_pads(); returned_near(); cpu.s++; cpu.db = db; }
