#ifndef LOADER_H
#define LOADER_H
#include "game.h"
#include "object.h"
/* Area loader: banks $BB and $BC. docs/loader.md explains the structures. */

/* ---- memory ---- */
#define OBJECT_LIST(i)   W16(0x16FE + 2 * (i))   /* 25 addresses of objects, $0D84 first (order of drawing, probably) */

/* what a sprite's tiles and colours come from */
#define SPRITE_SLOT(y)   W16(0x0B04 + (y))  /* y = 0-28, even: 32 tiles of VRAM each; the object that has them, 0 = free */
#define PALETTE_SOURCE(x) W16(0x0B64 + (x)) /* x = 0-14, even: the 8 sprite palettes; address of the colours in bank $FD, 0 = free */
#define PALETTE_USERS(x) W16(0x0B74 + (x))  /* ... objects using it; negative = reserved, not shared */
#define PALETTE_QUEUE(q) W16(0x0B24 + (q))  /* 16 entries of 4 bytes for vblank: address, bank, first colour */
#define PaletteQueueEnd  W16(0x00F1)        /* 0-15, next entry to fill */
#define TILE_QUEUE(q)    W16(0x1732 + (q))  /* 3 entries of 8 bytes: size, VRAM (tile * 16), address, bank | $8000 */
#define TileQueueEnd     W16(0x1730)        /* 0, 8, 16, 24: bytes used */

/* the stage's description, decoded from bank $FD by read_stage() */
enum { STAGE = 0x0515, OTHER_STAGE = 0x0553 };          /* the one being played; another one, looked at (its kind, its bonus number) */
enum {                                      /* offsets in it */
    ST_KIND      = 0x00,                    /* 0 level, 1 bonus room, 2 as 1, but the music goes on, 3 boss, 4 and 5 only a number, 6 other room of a level */
    ST_VIDEO     = 0x02,                    /* index into video_setups[]: tiles, palette, layers */
    ST_EFFECT    = 0x04,                    /* index into screen_effects[]: HDMA */
    ST_SONG      = 0x06,
    ST_AFTER     = 0x08,                    /* routine in $BB: puts the Kongs in and starts a scene */
    ST_BEFORE    = 0x0A,                    /* routine in $BB: sets the kind of scrolling, before the layout is unpacked */
    ST_ENTRY     = 0x0C,                    /* how the Kongs come in */
    ST_CAMERA    = 0x0E,
    ST_LAYOUT    = 0x10,                    /* index of the level's shape: 10 bytes each behind the header at $B50000 + LayoutHeader */
    ST_FLAGS     = 0x16,                    /* $02 sprites one priority higher, $04 no layout, $10 dark sprite palettes */
    ST_BONUS     = 0x18,                    /* byte: bonus room's number, 0 = is no bonus room to be counted */
    ST_LIST      = 0x1C,                    /* address of the list of entrances */
    ST_START_X   = 0x1E, ST_START_Y = 0x20, /* where the Kongs start */
    ST_REGISTERS = 0x22, ST_TILES = 0x24,   /* load_registers(), load_tiles() */
    ST_ENTRANCE  = 0x26,                    /* number of the last entrance (counted on past the one taken) */
    ST_EXITS     = 0x28,                    /* 8 words: stage (9 bits); 0 = none */
    ST_NEXT      = 0x3C,                    /* address in $FD of the way to the next levels on the map */
};
#define STAGE_W(o)       W16(STAGE + (o))
#define StageKind        W16(0x0515)
#define StageFlags       W16(0x052B)
#define BonusNumber      W16(0x052D)        /* the low byte is it; the high byte belongs to the next field's space */
#define StagePalette     W16(0x0A8E)        /* address in $FD of the 128 colours of the layers */
#define LayoutHeader     W16(0x0B84)

#define SceneDma         W16(0x059B)        /* a word for $420B/$420C: bit 0 = channel 0 sends the sprites, bits 8-15 = the level's HDMA channels */
#define ExitTaken        W16(0x059D)        /* index into ST_EXITS; $FFFF = back to the map */
#define ExitEntrance     W16(0x059F)        /* entrance wanted there */
#define ReturnLevel      W16(0x05A3)        /* the stage to come back to from a bonus room */
#define ReturnEntrance   W16(0x05A5)

/* progress */
enum { BONUS_DONE = 0x59B2, COIN_FOUND = 0x59D2, LEVEL_CLEARED = 0x59F2 };  /* in $7E: 256 bits each, by the number of the stage */
#define MapLevel         W16(0x08A8)        /* the level entered from the map; LevelNumber may be a room of it */
#define Entrance         W16(0x08A6)
#define Completion       W16(0x0904)        /* percent */
#define GameFlags        W16(0x08C2)
#define GameFlags2       W16(0x08C4)
#define Lives            W16(0x08BE)

/* ---- pictures, colours, unpacking: loader.c ---- */
void load_palette(u16 palette, u16 groups, u8 first_color);
void load_palette_from(u16 source, u16 groups, u8 first_color);
void load_registers(u16 set);
void load_tiles(u16 set);
u16  unpack(u16 source, u16 bank, u16 target);          /* to $7F:target; returns the length */
void screen_off(void);
void make_inverted_palettes(void);

/* ---- objects: loader_spawn.c. bool: true = done, false = no room ---- */
bool find_free_object(void);
bool find_object_with_slot(void);
bool find_object_with_slots(u16 count);
void remove_object(void);
void clear_object(void);
bool take_sprite_slots(u16 object, u16 count);
bool spawn_unseen(u16 script);
bool spawn_bare(u16 script);
bool spawn(u16 script);
bool spawn_large(u16 script);
bool fill_in(u16 script);                                /* a script for NewObject, whose scripted fields are cleared first */
bool run_spawn_script(u16 object, u16 script);
u16  spawn_script(u16 index);                           /* address of a script from the table at $FF047E */
typedef struct { u16 slot; bool failed; } PaletteUse;
PaletteUse use_palette(u16 source);                     /* the slot is an offset 0-14; as OAM wants it: slot << 8 */
PaletteUse use_palette_number(u16 palette);
bool release_palette(u16 attributes);                   /* true = somebody still uses it */
void change_palette(u16 object, u16 source);
void change_palette_number(u16 object, u16 palette);
void refresh_kong_palettes(void);
void refresh_active_kong_palette(void);

/* ---- a level's things, brought in and thrown out by the camera: loader_place.c ---- */
bool share_tiles(u16 script, bool palette_by_number);
void sort_placements(void);
void place_near_camera(void);
bool in_view(u32 margins);
bool leave_place(void);
bool is_far(void);
bool is_far_with_place(void);
bool remove_if_far(void);
bool leave_if_far(void);
void bring_back_marks(void);

/* ---- stages: loader_stage.c, screen effects: loader_effects.c ---- */
bool read_stage(u16 stage_and_entrance, u16 to);        /* true for kinds 4 and 5, of which only the kind is there */
void load_stage(void);
void multiply16(u16 a, u16 b);
void unpack_layout(u16 layout, u16 target, u16 target_bank);
void run_screen_effect(u16 effect);
void set_water_level(void);

/* ---- scenes: loader_scene.c ---- */
void start_scene(u16 scene);
void go_on_with_scene(void);

/* ---- progress and saving: loader_progress.c ---- */
bool stage_bit(u16 set, u16 stage);
void set_stage_bit(u16 set, u16 stage);
u16  bonus_rooms(u16 level);                            /* all << 8 | those still to be found */
void count_completion(void);
bool save_file_is_good(u16 file);
void read_save_buffer(void);
void write_save_buffer(void);
void swap_players(void);

/* ---- collision boxes: loader_box.c ---- */
void clear_kong_boxes(void);
void set_kong_second_box(u16 number);
void set_kong_box(u16 a);
void set_other_kong_box(void);
u16  set_box(void);                                     /* the object being run: by its picture */
void set_numbered_box(u16 number);                      /* ... one of the 15 at $BCFA00 */
void set_second_box(u16 number);
void add_box(u16 number);
u16  touches_kongs(u16 mask);                           /* 0 = no; else bits 1, 2, 4, $200, $400, and OtherObject = who */
u16  touches_both_kongs(u16 mask);
bool touches_object(u16 mask, u16 *last, u16 *record);
bool find_object_in_box(u16 mask, u16 *last);
bool find_object_in_region(u16 *last);
bool found_whole_box(void);
bool found_first_box(void);
bool own_whole_box(void);
bool own_first_box(void);

/* ---- what an area calls that is not ported ---- */
static inline void report_fault(u16 number) { cpu.a = number; original(0x808C13, RTL); }    /* an rtl on the cartridge */
#endif
