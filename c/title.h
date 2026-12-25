#ifndef TITLE_H
#define TITLE_H
#include "game.h"
/* Everything before and beside the play, $8090DA-$80B6BF: the logos, the title, the choice of a saved game, the choice of players with the two
 * hidden lines behind it, the second ending. docs/title.md
 * The screens themselves (set-up and frame) never return and stay the original's; this is what they call.
 * title.c: pads, tiles, random numbers, zoom. title_menu.c: saved games, names of songs. title_ending.c: the second ending. */

#define Codes            W16(0x060B)   /* codes typed in: bit 0 no barrels, both Kongs at each level's start; bit 1 50 lives */
#define FileMenuFlags    W16(0x0613)
enum {
    FM_SAVING       = 0x0001,           /* came from the Kong Kollege to save: a file is written, not loaded */
    FM_ERASE        = 0x0002,           /* the line "erase" is chosen, the next file is erased */
    FM_ERASED       = 0x0004,           /* ... for the next vblank: draw the file */
    FM_COPY         = 0x0008,           /* the line "copy" is chosen */
    FM_COPY_FROM    = 0x0010,           /* ... and the file to copy, CopySource */
    FM_COPIED       = 0x0020,           /* ... for the next vblank: wipe the file's line out */
    FM_DRAW         = 0x0040,           /* ... and for the one after it: draw it */
    FM_LANGUAGE     = 0x0080,           /* for the next vblank: draw the language's name */
    FM_STEREO       = 0x0100,           /* ... whether the sound is stereo */
};
#define CopySource       W16(0x0615)
#define TitleFile        W16(0x0611)   /* SaveFile, 0-2; in the file menu the line under the cursor: 3 copy, 4 language, 5 erase, 6 stereo */
#define TitleLanguage    W16(0x0617)   /* OtherLanguage: 0 English, 1 French */

/* scratch of these screens */
#define ToVram           W16(0x0032)   /* where the next character goes */
#define FileGood         W16(0x0050)   /* the file looked at last: 1 = holds a game */
#define FilePointer      W16(0x0054)   /* 24 bits: the file being drawn, then the player's part of it */
#define FilePointerBank  W16(0x0056)
#define NoSecondPad      W16(0x004C)   /* 1 = nothing in port 2, or not a pad */

/* title.c */
void clear_tile_map(u16 vram);
void draw_tiles(u16 vram, u32 rectangle);
u8   title_random(void);
void read_menu_pads(void);
void set_up_title_picture(void);
/* title_menu.c */
void draw_song_name(void);
void draw_file(u16 vram, u16 file);
#endif
