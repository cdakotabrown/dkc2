#ifndef LEVEL_H
#define LEVEL_H
#include "game.h"
/* The level's picture: map layers and sprites. docs/level.md. Other names of the same memory: cfg/ram.d/level.txt */

/* camera, in pixels. The level's map begins at x = $100, y = $100: the left edge of the picture shows column (CameraX - $100) of the map */
#define CameraX          W16(0x17BA)
#define CameraY          W16(0x17C0)
#define CameraYLessOne   W16(0x17C2)   /* CameraY - 1: what goes to BGnVOFS */
#define CameraStepX      W16(0x17D6)   /* how the camera moved in this frame: only the sign counts here, it says at which edge new tiles appear */
#define CameraStepY      W16(0x17D2)
#define ShownColumn      W16(0x17CA)   /* CameraX & $FFF8 for which the layer's tiles are in VRAM */
#define ShownRow         W16(0x17CE)   /* CameraY & $F8 for which ... */
#define BackX            W16(0x00B8)   /* the same for the back layer, which moves by itself: x in pixels */
#define BackMapX         W16(0x00B6)   /* ... and where that is in its map */
#define ShownBackColumn  W16(0x00C6)

/* the map: words of block number | $4000 mirrored | $8000 upside down; a block is 4x4 tiles, 32 bytes, 32 x 32 pixels */
#define MapAddress       W16(0x0098)
#define MapBank          W8(0x009A)    /* of the blocks, too */
#define MapBankAfter     W8(0x009B)    /* the data bank a layer's routine leaves behind (always $80) */
#define BlockTiles       W16(0x17B4)
#define LayerVram        W16(0x17B6)   /* word address of the layer's tile map: 64 x 32 tiles */
#define TerrainRoutine   W16(0x17B2)   /* bank $B5: what is solid at a place (area map) */
#define BlockTerrain     W16(0x009C)   /* 24 bits: 4 bytes for each block, a word for its left and one for its right half */
#define BlockCount       W16(0x00A0)   /* blocks from this number on are never solid */
#define MapFormat        W16(0x0AB4)   /* low 4 bits: how the words of the map lie, see map_format() in level_map.c */
#define TileSet          W16(0x0A8E)   /* list of tiles to unpack; when not 0 the level has set its own */
#define MapParts         W16(0x0B84)   /* bank $B5: size of the packed map, then 10 bytes for each part of it that is a level */
#define MapFlags         W16(0x0B86)
#define LevelFlags       W16(0x052B)   /* 1: a back layer from a map, 4: no map */
#define LayoutNumber     W16(0x0523)   /* 0-20, index into the tables at $B5BAEF */

/* sprites */
#define SPRITE_LIST      0x16FE        /* 25 object addresses, what is in front first */
#define SPRITE_LIST_LAST 0x172E
#define UPLOAD_QUEUE     0x1732        /* tiles for sprites, sent in vblank: 8 bytes each: size, VRAM, source, bank | $FF00 (0 = end) */
#define UploadQueueUsed  W16(0x1730)   /* bytes */
#define UploadQueueLimit W16(0x0078)   /* from here on no new pictures in this frame */
#define LateSpritesUsed  W16(0x0638)   /* bytes in the list at $063A: objects that are drawn after all others */
#define SpriteX          W16(0x0072)   /* where the picture being drawn is */
#define SpriteY          W16(0x0074)
enum {
    PICTURES = 0xBC8000,               /* 4 bytes each: address, and the depth it is shown at. A picture's number is its place here, in bytes */
    FIRST_LOADED_LATER = 0x2C5,        /* pictures from here on bring their tiles along; the ones before have theirs in VRAM all the time */
};
/* object fields used here (object.h has the others) */
#define OBJ_DEPTH(o)     W16((o) + 0x02)    /* the picture's own depth is added */
#define OBJ_SHOWN_DEPTH(o)   W16((o) + 0x14)    /* the sum: SPRITE_LIST is sorted by it, large = in front */
#define OBJ_LOADED(o)    W16((o) + 0x16)    /* picture whose tiles are in VRAM */
#define OBJ_DRAWN(o)     W16((o) + 0x18)    /* picture drawn last */
#define OBJ_DRAW_MODE(o) W16((o) + 0x1C)    /* $8000: place is on the screen, not in the level, or: + $4000 not drawn here, + $2000 drawn late; $1000: a late one is in the level;
                                             * low 4 bits: $50/$51 are added to the place */

void fetch_layer_column(void);
void fetch_layer_row(void);
void send_layer_column(void);
void send_layer_row(void);
void fetch_back_column(void);
void send_back_column(void);
void fetch_back_row(void);
void send_back_row(void);
void set_layout(u16 number);
void sort_sprites(void);
u16 send_sprite_tiles(void);
void draw_all_sprites(void);
void draw_late_sprites(void);
void draw_sprite_at(u16 object, u16 x16, u16 y16);
#endif
