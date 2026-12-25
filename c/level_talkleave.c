/* Two ways out of the talk screens of bank $B4 (docs/shop.md): back to the map ($B49B63, a frame) and to the file menu to save ($B4A288, a step).
 * Both leave when the screen has got dark (leave_to, c/game.h). */
#include "shop.h"
#include "kernel.h"
#include "level.h"

#define BrightnessFade  W16(0x0512)
#define FileMenuFlags   W16(0x0613)     /* 1: the menu is there to save, and goes back to the talk */
#define NextMode        W16(0x0024)
enum { MODE_SAVED_MAP = 0x87D9, FRAME_OF_MODE = 0x8608 };

static void near(u32 at, u16 to) { original_at(at, 0xB40000 | to, RTS); }
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }

/* $B49B63: the frame while the talk screen fades out */
static void leave_talk_frame(void)
{
    cpu.db = 0xB4;
    far(0xB49B65, 0xB5A919);                                /* send_sprite_tiles */
    far(0xB49B69, 0x80F320);                                /* the next part of a palette */
    near(0xB49B6D, 0x996E);                                 /* the picture moves */
    if (BrightnessFade == 0) {                              /* dark: the map again, and the Kongs stay where they are */
        near(0xB49BBB, 0xAED3);                             /* clear_new_ways */
        WayFlags |= NO_WALK; RoadPoint = MapPlaceNext = 0;
        FileMenuFlags &= ~0x0001;
        NextMode = MODE_SAVED_MAP;
        cpu.a = FRAME_OF_MODE; leave_to(WAIT_FOR_FRAME_DB);
    }
    far(0xB49B75, 0x808C39);                                /* run_fade */
    reg16(0x4302, 0x0200); reg16(0x4308, 0x0200);           /* the sprites to OAM */
    reg16(0x4305, 0x0220);
    reg16(0x4300, 0x0400);
    reg8(0x4304, 0);
    reg8(0x420B, 0x01);
    reg8(0x2100, Brightness);
    cpu.m = 0;
    far(0xB49BA4, 0xBAC7C0);                                /* the sprite buffer cleared */
    SpriteAt = 0x03FC;
    cpu.x = 0x07A5; near(0xB49BB0, 0xBB62);                 /* the price */
    far(0xB49BB3, 0xB38007);                                /* the objects */
    near(0xB49BB7, 0xAE85);                                 /* the talk's sprites */
}
NATIVE(0xB49B63, leave_talk_frame, RTL_OR_JMP, 0)
{
    ASSUME(W16(0x1730) <= 0x80);                            /* as send_sprite_tiles (c/level_sprites.c): the queue ends within its room, its pictures are in ROM */
    for (u16 entry = 0; W16(0x1732 + entry + 6) & 0x8000; entry += 8) { ASSUME(entry < 0x100 - 8); ASSUME((W16(0x1732 + entry + 6) & 0xC0) == 0xC0); }
    leave_talk_frame();
}

/* $B4A288: a step of the menu: fades, and dark, the progress is written to the buffer and the file menu opens to save it */
void go_to_file_menu(void)
{
    far(0xB4A288, 0x808C39);
    if (BrightnessFade != 0) return;
    far(0xB4A292, 0xBB91D9);                                /* screen off */
    far(0xB4A296, 0xBBC5F4);                                /* write_save_buffer */
    FileMenuFlags = 0x0001;
    leave_to(OPEN_FILE_MENU);
}
NATIVE(0xB4A288, go_to_file_menu, RTS_OR_JMP, A | Z) { go_to_file_menu(); cpu.a = BrightnessFade; cpu.z = 0; }
