#ifndef KERNEL_H
#define KERNEL_H
#include "game.h"
enum { KONG1 = 0x0DE2, KONG2 = 0x0E40, KONG1_STATE = 0x16B2, KONG2_STATE = 0x16D8 };
u16 next_random(void);
void set_brightness(u16 brightness_and_fade);
void run_fade(void);
void hide_unused_sprites(void);
void hide_all_sprites(void);
void mark_active_kong(void);
void set_active_kong(u16 index);
void swap_active_kong(void);
void copy_to_vram(u16 source, u8 bank, u16 size);
u16  level_number(void);
void kong_placed_hook(void);
void game_begins_hook(void);
void report_fault_number(u16 number);
void short_delay(u16 at);
void drop_missing_pads(void);
void prepare_oam_dma(void);

/* ---- where a frame's logic ends (leave_to(), c/game.h; docs/kernel.md) ---- */
enum {
    END_OF_FRAME      = 0x80862A,   /* counts the frame and sleeps */
    WAIT_FOR_FRAME    = 0x808C82,   /* A: the routine the next picture's NMI goes to ($20) */
    WAIT_FOR_FRAME_DB = 0x808C80,   /* the same, coming from another bank */
    SET_MODE_AND_WAIT = 0x808C9E,   /* A: the mode ($24); then SPRITES_AND_END */
    SPRITES_AND_END   = 0x808CA2,   /* sets up the sprites' transfer, then END_OF_FRAME */
    OPEN_FILE_MENU    = 0x80A5F1,
    LEAVE_LEVEL       = 0xBBBDC4,   /* back to the map */
    RESTART           = 0x8085E4,   /* clears all memory, then the logos */
    OPEN_MAP          = 0xB5CDFD,   /* A: the map's number */
};
/* c/kernel_pads.c */
u16  read_pads(void);               /* not 0: the game is paused. May leave */
void read_demo_pads(void);          /* may leave */
#endif
