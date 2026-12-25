/* The wide view (docs/wide.md): what lies left and right of the console's 256 pixels, drawn from the level's map, the list of its things and the console's memory as it is.
 * Nothing here writes to the console's memory, and nothing of the game asks for anything here: with the view on or off a play is the same, frame by frame.
 *
 *   wide_set(43);                                      pixels more on each side: 0 = off; 43 = 16:9 with pixels of the console's shape, 71 = 16:9 with square ones
 *   wide_logic_done();                                 in hook_logic_done(): what this logic frame leaves will be on the screen with the next picture
 *   const WidePicture *p = wide_picture();             in frontend_vblank(), instead of video_picture()
 *   wide_restart();                                    a saved state was loaded (or time was turned back): what was noted about the time before does not hold
 *
 * The view stops at the edges of the room the camera is in. The console's picture then does not stand in the middle, and the counters do not move with it. Where there is nothing
 * to show (title, map, shops, rooms of 256 pixels) the sides are black. */
#ifndef VIDEO_WIDE_H
#define VIDEO_WIDE_H
#include <stddef.h>
#include <stdint.h>
#include "video.h"

enum { WIDE_TV = 43, WIDE_SQUARE = 71, WIDE_MOST = 71, WIDE_ROW = 2 * (256 + 2 * WIDE_MOST) };

typedef struct {
    int w;                                      /* 256 + 2 * wide_extra, or twice as many if the console's picture is 512 wide */
    int left;                                   /* where the console's picture begins, in pixels of 256; wide_extra = in the middle */
    uint32_t px[VIDEO_H_LINES][WIDE_ROW];       /* 0xFFRRGGBB */
} WidePicture;

extern int wide_extra;                          /* to be changed by wide_set() between two pictures */
void wide_set(int extra);
void wide_logic_done(void);
void wide_restart(void);
const WidePicture *wide_picture(void);          /* valid until the next frame begins */
int wide_write_ppm(const char *path);

/* A picture of a time that will not have been (less button delay): what is noted here is kept aside before and put back after, as the machine is */
void wide_keep(void);
void wide_put_back(void);

/* for video_beam.c */
void wide_frame_begins(void);                   /* line 0: from now on the memory of the last logic frame that vblank has seen */
void wide_line(int line);                       /* line 1-224 of the console's picture is drawn; the registers are the ones it was drawn with */
int wide_is_fixed(int sprite);                  /* number in OAM: a counter or something else with a place on the screen, not in the level, and the view is not in the middle */
void wide_under_fixed(int line, const uint8_t *there, const uint32_t *without);      /* 256 pixels each: where such sprites are, and the picture without them */

/* for the tests (tools/check_wide.py, main.c) */
typedef struct {
    unsigned long shown, frames, wide, shifted, narrow, slides;     /* logic frames shown; those in levels; with sides; view not in the middle; room narrower than the view; view on its way */
    unsigned long oam_known, oam_unknown;                           /* frames whose sprites could be told apart, or not */
    unsigned long alive, standins, ghosts, bananas;         /* drawn beside the picture, counted in each frame */
    unsigned long cone_lines, cone_other;       /* lines with the lantern's light; of them where its edge is not the one in the console's registers */
} WideCounts;
extern WideCounts wide_counts;
extern int wide_fault;                          /* a fault planted by a test, 0 = none */
#endif
