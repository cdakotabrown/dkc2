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

enum { FAULT_NONE, FAULT_MEMORY, FAULT_MIDDLE, FAULT_SIDES, FAULT_THINGS, FAULT_ROOMS, FAULT_FIXED, FAULT_LATE, FAULT_CONE, FAULT_HUD, FAULT_PERIOD, FAULT_GROWS, FAULT_WATER, FAULT_SOURCE /* 13: the lines above and below are drawn with the values of the line next to the right one */,
       FAULT_BACK /* 14: above and below, the layers that are not the level's map are drawn a row of tiles off */,
       FAULT_ABOVE /* 15: every line above the picture is drawn with the values of the line one below the right one (the lead's) */,
       FAULT_ROW /* 16: a line above or below is drawn as the line below it */,
       FAULT_FOLLOW /* 17: with wide_shift 2 the backdrops are not drawn back: they go with the view */,
       FAULT_TORN /* 18: a line whose layer shows another map than before keeps its own sum (the lava cave's torn rocks) */ };       /* 10: the lines beyond are drawn like the first and the last one, whatever repeats; 11: the view grows up and down in every
                                                                                    kind of level; 12: and into the water */

/* where the view lies: x of its left and right edge and y of its upper and lower edge in the console's picture, and the edges of the room (nothing is shown beyond them) */
extern int view_l, view_r, view_t, view_b, room_l, room_r, room_t, room_b;
enum { BEYOND_MOST = 2 * TALL_MOST, ALL_LINES = VIDEO_H_LINES + 2 * BEYOND_MOST };      /* at a room's upper or lower edge all the lines more are on one side */
#define ROW(y) ((y) + BEYOND_MOST)              /* arrays of ALL_LINES: by the line of the console's picture, -BEYOND_MOST to 223 + BEYOND_MOST */
/* what is shown of it, the view cut at the room: the counters keep their distance to these edges (docs/wide.md "Counters"). They follow by 3 pixels a frame */
extern int hud_l, hud_r, hud_t, hud_b;

/* for the tests (main_wide.c) */
void wide_layer_alone(int layer, int line, int inside, uint16_t *color);
extern void (*wide_line_hook)(int line);
int wide_redraw(int line, uint32_t *row);
int wide_can_grow(int *up, int *down);          /* what the level's effects allow in this frame: lines above and below; 0 = not in a level */
int wide_console_late(int line, int x);
int wide_in_level(void);
int wide_counter_at(int y, int x);
int wide_fixed_at(int y, int x);                /* for a test: 0, or 1 + the number of the sprite with a place on the screen that the console's picture shows at this pixel of it */
int wide_fixed_put_at(int y, int x);            /* and the same for a pixel of the view (x from its left edge): the one that was drawn there instead */
int wide_middle_differs(int *moved);
int wide_lines_left_behind(void);

/* ---- video_wide_map.c ---- */
int map_tile(int x, int y);                     /* the word for VRAM's map at pixel x, y of the level; -1 = the map has nothing there */
int back_tile(int x, int y);                    /* the same of the ship's back */
enum { HOLD = 2, HIVE = 3, MASTS_RAIN = 8, MINE = 12, MASTS_CLOUDS = 13, BRAMBLES = 17, HOLD_LAMP = 18, STEAM = 19, CASTLE = 21, MASTS_WATER = 23, HOLD_HOT = 24, ICE_WATER = 27, ICE_CAVE = 29, CASTLE_ACID = 30,
       BRAMBLES_WIND = 31, MINE_MIST = 32, JUNGLE = 28 };      /* upload programs, docs/scene.md */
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
extern int16_t line_piece[ALL_LINES][LINE_PIECES];              /* for each line (ROW), in front first */
extern int line_pieces[ALL_LINES];
typedef struct { int kind, entry; uint16_t type, pic, attr; int x, y; const uint16_t *rgb; } WideShown;
enum { SHOWN_STANDIN, SHOWN_GHOST };
extern WideShown wide_shown[];
extern int wide_shown_count;
int wide_is_stale(int slot);                  /* a new object that still has the last one's picture; slot counted from $0DE2 */
void things_frame(void);                        /* once for each logic frame shown: all pieces beside the picture that OAM does not have */
void things_restart(void);
extern uint8_t oam_fixed[128];
enum { OWNER_NONE, OWNER_BANANA = 255 };        /* else 1 + the object's slot */
extern uint8_t oam_real[128];                   /* an object's sprite, to be seen even at y $F0 (16 lines above the picture) where the game puts what is not used */
extern uint8_t oam_owner[128];                  /* whose sprite it is, if it has a place on the screen: nobody's (a counter), a flying banana's, an object's */
extern int16_t oam_dx[128], oam_dy[128];        /* where such a sprite stands in the view: so far from where the console draws it */
extern uint8_t fixed_lands[VIDEO_H_LINES];      /* lines of the console's picture on which one of them is drawn in the view */
void things_keep(void);
void things_put_back(void);
#endif
