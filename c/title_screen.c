/* The title screen and the copyright screen before it: each a set-up that ends in the wait for the first picture, and a frame that the NMI jumps
 * to ($20) and that ends in the wait for the next one. None of the four returns (leave_to, c/game.h). docs/title.md. */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "level.h"
#include "sound.h"
#include "object.h"

#define TitleLeft       W16(0x099B)     /* not 0: a button was pressed, on to the saved games; 0: a demonstration */
#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as the one word they are compared and set as */
#define SortedCount     W16(0x0056)     /* probably: where the list of sorted sprites ends ($0400) */
enum { SPARKLES = OBJECTS_FIRST, FIRST_FOUR_END = 0x0F5A, SPARKLES_END = OBJECTS_END };
enum { WAIT_FOR_MENU_FRAME = 0x80B0EE /* A: the frame's routine */, FADE_AND_WAIT = 0x80B547 /* RunFade, then the wait */,
       COPYRIGHT_END = 0x80B6B5 /* brightness 0: on to the title; otherwise the wait */ };
enum { TITLE_FRAME = 0xB461, COPYRIGHT_FRAME = 0xB681, MODE_DEMO = 0x86F6 };
enum { TIMEUP = 0x4211, OAMADD = 0x2102, OAMADDH = 0x2103, MEMSEL = 0x420D, MDMAEN = 0x420B, INIDISP = 0x2100 };

static void reset_object_list(void) { original(0xBB91F7, RTL); }   /* loader */
static void clear_vram_near(void)   { original(0x808591, RTS); }   /* kernel_start.c, as are the next two */
static void reset_registers(void)   { original(0x80858B, RTL); }
static void clear_level_state(void) { original(0x8088D2, RTL); }

/* what both set-ups end with: the IRQ flag read, sprites 0 first, fast ROM */
static void registers_for_menu(void) { regr8(TIMEUP); reg8(OAMADDH, 0x80); reg8(MEMSEL, 1); }

/* $80B3D7: the mode of the title. Song 2, the picture, and the first four of 24 sparkles, which are objects that only the title's frame moves */
static void open_title(void)
{
    screen_off(); cpu.db = 0x80;
    TitleLeft = 0; Codes = 0;
    clear_vram_near();
    reset_registers();
    clear_level_state();
    reset_object_list();
    play_song(2);
    FrameCounter = 0;
    set_up_title_picture();
    Random0 = 0x55AA; Random1 = 0xFF00;
    u16 n = 0;
    for (u16 o = SPARKLES; o != FIRST_FOUR_END; o += OBJECT_SIZE, n++) {
        OBJ_TYPE(o) = 1;
        OBJ_X(o) = 0x180; OBJ_Y(o) = 0xFF88;            /* outside the picture */
        OBJ_ATTR(o) = 0x2000;
        OBJ_FRAME(o) = 0x100 + n * 8;                   /* pictures $100-$11C: the sparkle's 8 steps, two frames apart at the start */
    }
    registers_for_menu();
    set_brightness(0x0400);
    prepare_oam_dma();
    reg16(MDMAEN, 0x0001);                              /* the sprites are sent at once; as a word, so HDMA is off */
    prepare_oam_dma();
    cpu.m = cpu.xf = 0; cpu.a = TITLE_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x80B3D7, open_title, JMP, 0) { open_title(); }

/* $80B461: a frame of the title. Every fourth frame each sparkle goes one step on; after its eighth it starts again at a random place.
 * B, Y, Start or A at full brightness, or 2400 frames, begin the fade out; when that is over: the saved games, or a demonstration. */
static void title_frame(void)
{
    cpu.s = 0x01FF;
    reg16(OAMADD, 0);
    reg8(MDMAEN, 1);
    reg8(INIDISP, Brightness);
    read_menu_pads();
    FrameCounter++;
    if ((FrameCounter & 3) == 0)
        for (u16 o = SPARKLES; o != SPARKLES_END; o += OBJECT_SIZE) {
            u16 step = OBJ_FRAME(o) + 4;
            if (step == 0x120) {
                u16 r = title_random() & 0x3F; Tmp32 = r;
                OBJ_X(o) = (r >> 2) + r + 0x50;
                r = title_random() & 0x1F; Tmp32 = r;
                OBJ_Y(o) = (r >> 1) + r + 0x90;
                step = 0x100;
            }
            OBJ_FRAME(o) = step;
        }
    sort_sprites();
    OamPos = 0x0200;
    SortedCount = 0x0400;
    for (u16 a = 0x0400; a < 0x0420; a += 2) W16(a) = 0;
    UploadQueueLimit = 0x1C;
    draw_all_sprites();
    UploadQueueUsed = 0;
    hide_unused_sprites(); cpu.db = 0x80;
    prepare_oam_dma();
    if (BrightnessFade == 0x000F) {
        bool pressed = PadHeld1 & 0xD080;
        if (pressed) TitleLeft++;
        if (pressed || FrameCounter == 0x0960) { set_brightness(0x840F); play_effect(0x0634); }
    }
    cpu.m = cpu.xf = 0;
    if (BrightnessFade != 0x8401) leave_to(FADE_AND_WAIT);
    if (TitleLeft) { FileMenuFlags = 0; leave_to(OPEN_FILE_MENU); }
    cpu.a = MODE_DEMO; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x80B461, title_frame, JMP, 0) { title_frame(); }

/* $80B5FA: the screen with the names of the makers. The original calls clear_vram ($808591, which ends with rts) with a jsl: it comes back
 * because the caller is in the same bank, and one byte ($80) stays on the stack. Kept. */
static void open_copyright(void)
{
    screen_off();
    push8(0x80); clear_vram_near();
    reset_registers();
    reset_object_list();
    reg16(0x2105, 0x0001);                              /* mode 1 (and $2106 = 0) */
    reg16(0x212C, 0x0001);                              /* layer 1 only */
    reg16(0x210B, 0x0000);
    reg16(0x2107, 0x787C);                              /* its map at $7C00 (and layer 2's at $7800) */
    reg16(0x2116, 0);
    copy_to_vram(0x0FA6, 0xF8, 0x2000);                 /* the letters */
    clear_tile_map(0x7C00);
    reg16(0x2116, 0x7D00);
    copy_to_vram(0x0D66, 0xF8, 0x0240);                 /* the text */
    load_palette_from(0x27CE, 4, 0x00);
    load_palette_from(0x27CE, 4, 0x70);
    BrightnessFade = 0x0200;
    cpu.m = cpu.xf = 0;
    registers_for_menu();
    FrameCounter = 0;
    cpu.a = COPYRIGHT_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x80B5FA, open_copyright, JMP, 0) { open_copyright(); }

/* $80B681: its frame: fades in, begins to fade out after 112 frames; at brightness 0 the title follows ($8085EF) */
static void copyright_frame(void)
{
    cpu.s = 0x01FF;
    reg16(OAMADD, 0);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0);                /* one line up */
    reg8(INIDISP, Brightness);
    FrameCounter++;
    read_menu_pads();
    run_fade();
    if (FrameCounter == 0x70) W16(0x0513) = 0x0082;     /* FadeStep: darker every second frame; as a word, so $0514 is cleared */
    cpu.m = cpu.xf = 0;
    leave_to(COPYRIGHT_END);
}
NATIVE(0x80B681, copyright_frame, JMP, 0) { copyright_frame(); }
