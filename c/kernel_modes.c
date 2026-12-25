/* The kernel's modes ($8086F6-$808836): what $24 (ModeRoutine) points to while a demonstration is set up, a level is loaded and a level is played.
 * None of them returns: each ends the frame, or goes on in another mode (leave_to, c/game.h). docs/kernel.md. */
#include "game.h"
#include "kernel.h"
#include "loader.h"

#define LevelAsked      W16(0x08C8)     /* gets the same number as LevelNumber here */
#define MapNumber       W16(0x06B1)
#define StageUpload     W8(0x0527)      /* the stage's two programs, as the loader took them from its header */
#define StageFrame      W8(0x0529)
#define DemoAt          W16(0x05FD)     /* the demonstration's recording: offset of the entry in use */
#define DemoRepeat      W16(0x05FF)     /* frames this entry still lasts */
#define DemoList        W16(0x0601)     /* its address in bank $FE */
#define DemoEnd         W16(0x0603)
#define DemoNumber      W16(0x0605)     /* counts the demonstrations shown; its two low bits pick the next one */
enum { PAUSED = 0x0040, IN_DEMO = 0x8000 /* GameFlags2 */ };
enum { DEMO_BANK = 0xFE0000, DEMO_LISTS = 0xFE958E /* three addresses */, DEMO_RECORD = 0xFE9388 };
enum { UPLOAD_PROGRAMS = 0x80B6C1 /* 34 addresses */, FRAME_PROGRAMS = 0x80D411 /* 32 addresses */ };
enum { MODE_LOAD_LEVEL = 0x87E1, MODE_LEVEL = 0x8819, MODE_CAST = 0x87C5 };

static void set_up_credits(void) { original(0x80F3FB, RTL); }      /* title_credits.c */

/* $808712: the next of the three demonstrations: random numbers as at the start, no pads, and the level, the entrance and the first step of its
 * recording. After the third one the game starts again from the logos. */
static void next_demo(void)
{
    Random0 = 0xAA55; Random1 = 0x3765;
    DemoAt = 0; DemoRepeat = 0;
    GameFlags &= ~PAUSED;
    PadHeld1 = 0; PadPressed1 = 0; PadReleased1 = 0;
    if (DemoMode == 2) {                        /* recording, left over from the development: level 12, entrance 1; the two writes go to ROM */
        LevelNumber = 0x0C; LevelAsked = 0x0C; Entrance = 1;
        DemoAt += 4;
    }
    u16 which = DemoNumber & 3;
    if (which == 3) leave_to(RESTART);
    DemoList = rom16(DEMO_LISTS + which * 2);
    DemoNumber++;
    W16(0x36) = DemoList; W16(0x38) = DEMO_BANK >> 16;        /* the pointer the original reads through */
    if (DemoMode != 1) return;
    u32 list = DEMO_BANK | DemoList; u16 at = DemoAt;
    DemoEnd = mem16(list + at);
    LevelNumber = LevelAsked = mem16(list + (u16)(at + 2));
    Entrance = mem16(list + (u16)(at + 4));
    DemoAt = at + 6;
    DemoRepeat = mem16(list + (u16)(at + 8));
}
NATIVE(0x808712, next_demo, RTS_OR_JMP, 0) { next_demo(); }

/* $8086F6, the mode after the title has waited long enough */
static void start_demo(void)
{
    screen_off(); cpu.db = 0x80;
    GameFlags2 |= IN_DEMO;
    DemoMode = 1;
    call_near(0x808708); next_demo(); returned_near();
    cpu.a = MODE_LOAD_LEVEL; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x8086F6, start_demo, JMP, 0) { start_demo(); }

/* $8087C9: the same without DemoMode = 1. Nothing refers to it: probably how a demonstration was recorded (DemoMode 2) */
static void start_recording(void)
{
    screen_off(); cpu.db = 0x80;
    call_near(0x8087CF); next_demo(); returned_near();
    cpu.a = MODE_LOAD_LEVEL; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x8087C9, start_recording, JMP, 0) { start_recording(); }

/* $8085EF: where the copyright screen goes when it has faded out: the title becomes the mode, run by the frame routine of the title and
 * the demonstrations ($808608) */
static void begin_title_mode(void)
{
    W16(0x090F) = 0xFFFF;                       /* LogosSeen: from now on a button ends the logos */
    screen_off();
    W16(0x24) = 0xB3D7;                         /* ModeRoutine: open_title (c/title_screen.c) */
    reg16(0x2102, 0);
    cpu.a = 0x8608; leave_to(WAIT_FOR_FRAME);
}
NATIVE(0x8085EF, begin_title_mode, JMP, 0) { begin_title_mode(); }

/* $8087B9: the cast of the ending is set up; its frames are mode $87C5 */
static void open_cast(void)
{
    set_up_credits(); cpu.db = 0x80;
    cpu.a = MODE_CAST; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x8087B9, open_cast, JMP, 0) { open_cast(); }

/* $8087D9: the mode a new or loaded game begins with: the map it was saved on */
NATIVE(0x8087D9, open_saved_map, JMP, 0) { cpu.a = MapNumber; leave_to(OPEN_MAP); }

/* $8087E1: loads the level in LevelNumber and makes its two programs the ones in use */
static void load_level(void)
{
    cpu.db = 0x80;
    screen_off();
    load_stage(); cpu.db = 0x80;
    set_brightness(0x0200);
    prepare_oam_dma();
    W8(0x96) = StageFrame;                      /* bytes: the high bytes of LevelProgram and UploadProgram stay 0 */
    W8(0x94) = StageUpload;
    cpu.a = MODE_LEVEL; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x8087E1, load_level, JMP, 0) { ASSUME(LevelNumber < 196); /* as load_stage: the table of stages has 196 */ load_level(); }

/* $808819, the mode of a level: what goes to VRAM while the picture is off (docs/scene.md, upload programs), then the frame's logic, which ends
 * the frame. If the uploads have taken longer than the vertical blank, fault 5 is reported (a hook that is empty in the game as sold). */
static void level_frame(void)
{
    cpu.a = cpu.x = UploadProgram * 2;
    original_at(0x80881D, 0x800000 | rom16(UPLOAD_PROGRAMS + UploadProgram * 2), RTS);
    if (!(regr8(0x4212) & 0x80)) report_fault_number(5);
    leave_to(0x800000 | rom16(FRAME_PROGRAMS + LevelProgram * 2));
}
NATIVE(0x808819, level_frame, JMP, 0)
{
    ASSUME(UploadProgram < 34 && LevelProgram < 32);       /* the tables' sizes; both numbers come from the stage's header (load_level) */
    /* as in c/scene_upload.c: what the upload sends comes from ROM or from the buffers at $7E2000 and up, never from the stack's page or from
     * hardware registers (an invented entry with bank $00 and size 0 sends all of bank $00 to VRAM) */
    for (u16 q = 0x1732; q < 0x1732 + 12 * 8 && W16(q + 6) & 0x8000; q += 8) {
        u8 bank = W8(q + 6); u32 end = W16(q + 4) + (W16(q) ? W16(q) : 0x10000);
        ASSUME(bank >= 0xC0 || (end <= 0x10000 && W16(q + 4) >= (bank == 0x7E ? 0x2000 : bank == 0x7F ? 0 : 0x8000)));
    }
    level_frame();
}

/* $808F04: a saved game goes on (from the file menu, c/title_files.c, with the file in the save buffer at $7E56CA): who plays and whose turn it
 * is come from the buffer's bytes 4 and 5, then the buffer is read into the game: in a contest for both players. Then the map that was saved. */
static void continue_game(void)
{
    screen_off(); cpu.db = 0x80;
    TwoPlayerTurn = W16(0x56CE) & 1;
    TwoPlayerMode = W16(0x56CF) & 3;
    original_at(0x808F26, 0x808FDC, RTS);                   /* start_random (kernel_start.c); the contest calls it at $808F35, the stack's bytes do not matter to it */
    original_at(0x808F29, 0xBBC736, RTL);                   /* read_save_buffer */
    if (TwoPlayerMode == 2) {
        original_at(0x808F3C, 0xBBC85B, RTL);               /* swap_players */
        original_at(0x808F40, 0xBBC736, RTL);
        original_at(0x808F44, 0xBBC85B, RTL);
    }
    cpu.m = cpu.xf = 0; cpu.a = MapNumber; leave_to(OPEN_MAP);
}
NATIVE(0x808F04, continue_game, JMP, 0) { continue_game(); }
