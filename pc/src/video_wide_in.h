/* Between the files of the wide view only: video_wide.c (frames, view, lines), video_wide_map.c (level map, layers that need help), video_wide_things.c (sprites). */
#ifndef VIDEO_WIDE_IN_H
#define VIDEO_WIDE_IN_H
#include "snes.h"
#include "video_wide.h"

/* the console's work RAM as the logic frame left it that is on the screen */
extern const uint8_t *wide_ram;
#define M8(a)    wide_ram[a]
#define M16(a)   ((uint16_t)(wide_ram[a] | wide_ram[(a) + 1] << 8))
static inline uint8_t rom_byte(uint32_t a) { a &= 0x3FFFFF; ROM_WATCH_WHO(ROM_BY_C); ROM_WATCH(a); ROM_WATCH_WHO(ROM_BY_DMA); return snes.rom[a]; }
#define ROM8(a)  rom_byte(a)
#define ROM16(a) ((uint16_t)(ROM8(a) | ROM8((a) + 1) << 8))

/* names as in c/ (camera.h, level.h, loader.h, object.h) */
#define wCameraX        ((int)M16(0x17BA))
#define wCameraY        ((int)M16(0x17C0))
#define wLevel          M8(0xD3)
#define wStageFlags     M16(0x052B)             /* 1 ship's back, 2 sprites one priority higher, 4 no map, 10 dark colours */
#define wUploadProgram  M16(0x94)
#define wLogicProgram   M16(0x96)
#define wFrameCounter   M16(0x2A)

enum { FAULT_NONE, FAULT_MEMORY, FAULT_MIDDLE, FAULT_SIDES, FAULT_THINGS, FAULT_ROOMS, FAULT_FIXED, FAULT_LATE, FAULT_CONE };

/* where the view lies: x of its left and right edge in the console's picture, and the edges of the room (nothing is shown beside them) */
extern int view_l, view_r, room_l, room_r;

/* for the tests (main_wide.c) */
void wide_layer_alone(int layer, int line, int inside, uint16_t *color);
extern void (*wide_line_hook)(int line);
int wide_redraw(int line, uint32_t *row);
int wide_console_late(int line, int x);
int wide_in_level(void);
int wide_counter_at(int y, int x);
int wide_middle_differs(int *moved);
int wide_lines_left_behind(void);

/* ---- video_wide_map.c ---- */
int map_tile(int x, int y);                     /* the word for VRAM's map at pixel x, y of the level; -1 = the map has nothing there */
int back_tile(int x, int y);                    /* the same of the ship's back */
enum { HOLD = 2, HOLD_LAMP = 18, STEAM = 19, CASTLE = 21, HOLD_HOT = 24, CASTLE_ACID = 30 };      /* upload programs, docs/scene.md */
enum { HELP_NONE, HELP_LEVEL, HELP_BACK, HELP_STEAM, HELP_ROOM };
int layer_help(int layer, unsigned map_base, uint8_t sc);       /* what a layer needs beside the picture */
int steam_tile(int x, int row);                 /* hot air: the map's word at x of the picture, without the waves; -1 = no column there */
int room_period(uint8_t sc, int row);           /* the room in perspective behind hold and castle repeats after so many pixels in this row of its map */

/* ---- video_wide_things.c ---- */
typedef struct {                                /* 8 x 8 pixels */
    int16_t x, y;
    uint8_t flip_x, flip_y, prio, pal;
    uint8_t live;                               /* tiles from VRAM word address `tile`, colours from CGRAM; else both from ROM and `rgb` */
    uint8_t live_colors;
    uint32_t tile;
    const uint16_t *rgb;
} Piece;
extern Piece pieces[];
enum { LINE_PIECES = 192 };
extern int16_t line_piece[VIDEO_H_LINES][LINE_PIECES];          /* for each line, in front first */
extern int line_pieces[VIDEO_H_LINES];
typedef struct { int kind, entry; uint16_t type, pic, attr; int x, y; const uint16_t *rgb; } WideShown;
enum { SHOWN_STANDIN, SHOWN_GHOST };
extern WideShown wide_shown[];
extern int wide_shown_count;
int wide_is_stale(int slot);                  /* a new object that still has the last one's picture; slot counted from $0DE2 */
void things_frame(void);                        /* once for each logic frame shown: all pieces beside the picture that OAM does not have */
void things_restart(void);
extern uint8_t oam_fixed[128];
void things_keep(void);
void things_put_back(void);
#endif
