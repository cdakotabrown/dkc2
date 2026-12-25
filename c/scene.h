#ifndef SCENE_H
#define SCENE_H
#include "game.h"
/* What a level's frame sends to the picture ($80B6C1: 34 upload programs) and which effects its logic runs ($80D411: 32 frame programs). docs/scene.md
 * scene_upload.c: the upload programs. scene_tiles.c: moving tiles and colours. scene_effects.c: HDMA tables and rules of the frame programs.
 * scene_water.c: the water line with the surface in perspective. */

/* camera: as in level.h (same words, so that both headers can be used together) */
#define CameraX          W16(0x17BA)
#define CameraY          W16(0x17C0)
#define CameraYLessOne   W16(0x17C2)   /* CameraY - 1: what goes to BGnVOFS */
#define CameraXFraction  W16(0x17B8)   /* 1/65536 pixel */
#define BackX            W16(0x00B8)
#define BackMapX         W16(0x00B6)

#define DmaAndHdma       W16(0x059B)   /* for $420B/$420C: channel 0 (sprites) and the HDMA channels of the level */
#define SpriteTileLimit  W16(0x0078)   /* how much sprite tile data the next upload may take (UploadQueueLimit in level.h) */
#define SpriteTileNormal W16(0x0B00)   /* ... when no tiles of the background are due */
#define SceneFlags       W16(0x08C2)   /* GameFlags: bit 6 pause, bit 8 the picture stands still, too; bit 2 the active Kong is below the water line */
#define SceneStageKind   W16(0x0515)   /* StageKind in loader.h */
#define SceneLayout      W16(0x0523)   /* number of the level's layout; $0E = the caves whose water can freeze */
#define SceneStageFlags  W16(0x052B)
enum { STILL = 0x0140, UNDER_WATER = 0x0004, ICE_CAVES = 0x000E };

/* the water line: loader's set_water_level() starts it */
#define WaterSpeed       W16(0x0D4A)   /* 1/256 pixel per frame; $8000 = go there at once */
#define WaterY24         W16(0x0D4D)   /* fraction and low byte of WaterY */
#define WaterY           W16(0x0D4E)   /* pixels in the level */
#define WaterSpeedWanted W16(0x0D50)
#define WaterYWanted     W16(0x0D52)
#define FloorY           W16(0x0D54)   /* the floor that rises and pushes the Kongs up (levels with frame program 20) */
#define FloorFlags       W16(0x0D56)   /* bit 0 stop, bit 14 "a Kong was hurt" seen (probably) */
#define FloorScrollLimit W16(0x0AFE)   /* how far down the camera may go */
enum { WATER_MOVER = 0x0D26 };         /* as if it were an object: + $24 is WaterSpeed, + $2A WaterSpeedWanted */
#define ColdTime         W16(0x0915)   /* the seal has made the water cold (or ice): frames until it is as before */
#define ColdLevel        W16(0x0917)   /* how far the colours have gone: 0 = as always; follows ColdTime, $B4 is where the way back starts */

/* where the HDMA tables lie, bank $7E. What a table does depends on the level: docs/scene.md */
enum {
    HDMA_A = 0x8012, HDMA_B = 0x8022, HDMA_WAVE = 0x80D2, HDMA_LAYERS = 0x80E2, HDMA_LINES = 0x80F2,
    HDMA_SURFACE_0 = 0x8552, HDMA_SURFACE_1 = 0x86B2,           /* scroll values of the water's surface, line by line, for even and odd frames */
    HDMA_TILES_0 = 0x8812, HDMA_TILES_1 = 0x8822,               /* ... and which tile map the lines show */
    HDMA_BG3_Y = 0x8832, HDMA_BG3_X = 0x884B, HDMA_COLORS = 0x8864, HDMA_RIPPLE = 0x886C,
    PALETTE_BUFFER = 0x8C28,                                    /* colours that a frame program has computed for the next upload */
};
enum { SINE = 0xB3F4D8 };                                       /* 256 words: -255 * sin(2 pi i / 256) */

/* scroll registers take two writes */
static inline void scroll(u16 reg, u16 v)      { reg8(reg, (u8)v); reg8(reg, v >> 8); }
static inline void scroll_low(u16 reg, u16 v)  { reg8(reg, (u8)v); reg8(reg, 0); }     /* where 256 pixels repeat anyway */
enum { INIDISP = 0x2100, BG1HOFS = 0x210D, BG1VOFS, BG2HOFS, BG2VOFS, BG3HOFS, BG3VOFS, VMAIN = 0x2115, VMADD = 0x2116, CGADD = 0x2121, CGDATA = 0x2122,
       WH0 = 0x2126, TM = 0x212C, TS = 0x212D, COLDATA = 0x2132, WRMPYA = 0x4202, WRMPYB = 0x4203, WRDIV = 0x4204, WRDIVB = 0x4206, RDDIV = 0x4214, RDMPY = 0x4216,
       MDMAEN = 0x420B };
/* DMA channel n: register r of it */
#define DMA(n, r)  (0x4300 + 16 * (n) + (r))
enum { DMAP = 0, A1T = 2, A1B = 4, DAS = 5, A2A = 8, TO_VRAM = 0x1801, TO_CGRAM = 0x2200 };

static inline bool standing_still(void) { return SceneFlags & STILL; }
static inline bool water_is_ice(void) { return SceneLayout == ICE_CAVES && ColdTime != 0; }
static inline s16 asr(s16 v, int n) { return v >> n; }
static inline s16 sine(u16 angle2) { return (s16)rom16(SINE + (angle2 & 0x1FE)); }     /* angle * 2: 512 = once round */

/* a colour with each of its three parts made darker by `by`, but not below 0. The parts of `by` are given in place: red, green << 5, blue << 10 */
static inline u16 darker_part(u16 color, u16 mask, u16 by) { s16 v = (s16)((color & mask) - by); return v < 0 ? 0 : v; }

/* for ASSUME: the address of one of the 25 object blocks, $0D84 and the 24 from KONG1 on. With another address the original would read registers or old bytes of the stack. */
static inline bool is_object_block(u16 o) { return o >= 0x0D84 && o < 0x16B2 && (o - 0x0D84) % 0x5E == 0; }

/* scene_upload.c */
void upload_common(void);
void upload_next_palette(void);
/* scene_tiles.c */
void upload_honey_tiles(void);
void upload_lava_tiles(void);
void upload_water_tiles(void);
void upload_rain(void);
void upload_mist_tiles_and_wave(void);
void upload_wind_wave(void);
void upload_light_beams(void);
void upload_ghost_tiles(void);
void upload_acid_tiles_and_colors(void);
void upload_glints(void);
void upload_lava_glow(void);
void upload_lava_light(void);
void upload_steam_columns(void);
void set_lava_tables(void);
void set_floor_tables(void);
enum Surface { SURFACE_EVEN, SURFACE_ODD, NO_SURFACE };
void set_ripples(enum Surface surface);
void set_drifting_wave(void);
void set_cave_wave(void);
void set_ice_wave(void);
/* scene_effects.c */
void start_sprites(void);
void move_water(void);
void splash_of_active_kong(void);
void far_layer_position(void);
void update_sunset(void);
void set_heat_wave(void);
/* scene_water.c */
void set_water(void);
void set_water_surface(void);
#endif
