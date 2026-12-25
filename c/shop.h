#ifndef SHOP_H
#define SHOP_H
#include "game.h"
#include "object.h"
/* Bank $B4: the maps (places, roads, walking, names) and the screens where somebody talks (Cranky, Funky, Swanky, Kong College, Klubba), with their
 * menus and what they cost. docs/shop.md explains the structures.
 * shop_map.c: the maps. shop_text.c: text, numbers, coins. shop_talk.c: a talk screen up to its menu and out again. shop_menu.c: the menu's lines and what they do. */

/* ---- progress that the maps and the talk screens keep: $08CA-$0901, saved with a game ---- */
#define BananaCoins      W16(0x08CA)        /* pays everybody but Klubba; the low byte counts */
#define KremCoins        W16(0x08CC)        /* pays Klubba */
#define HeroCoins        W16(0x08CE)        /* the large coins with DK, + 1 (probably: 1 is taken off before it is compared) */
#define CoinsToBeat      W16(0x08D0)        /* the next rank of the list at $B4BED1 */
enum {                                      /* bytes, + world - 1; a bit for each line of the menu that was paid for */
    HEARD_CRANKY = 0x08D2, HEARD_FUNKY = 0x08E7, HEARD_COLLEGE = 0x08E0, QUIZ_WON = 0x08F0,
};
#define LostWorldWon     W8(0x08F9)         /* levels won behind Klubba; at 5 the last boss is open */
#define KlubbaPaid       W16(0x08FA)        /* bit n = Klubba of world n lets one pass */
#define Met              W16(0x08FB)        /* bits 0-4: has talked to 0 Cranky ... 4 Klubba; $20 Cranky in the lost world; $40 the game was won */
enum { MET_IN_LOST_WORLD = 0x20, GAME_WON = 0x40 };
#define MapState         W16(0x08FC)
#define ReturnMap        W16(0x0900)        /* the map one goes back to from Klubba's */

/* ---- the maps ---- */
#define MapNumber        W16(0x06B1)        /* 0 the island, 1-9 worlds (4 and 9 are one), 10-14 the lost world as seen from five Klubbas */
#define MapPlace         W16(0x06AB)        /* 0-$77 */
#define MapPlaceNext     W16(0x06AD)        /* where the Kongs walk by themselves, 0 = nowhere */
#define IslandPlace      W16(0x06A9)        /* ... the place on the island, kept while a world's map is shown */
#define RoadPoint        W16(0x06AF)        /* walking: address in $B4 of the point; 0 = standing */
#define RoadNumber       W16(0x0792)
#define WalkSpeed        W16(0x06B3)        /* pixels per frame */
#define KongMapX         W16(0x06B5)
#define KongMapY         W16(0x06B7)
#define WalkXStep        W16(0x06B9)        /* 1 or -1 */
#define WalkYStep        W16(0x06BB)
#define WalkError        W16(0x06BD)        /* as in drawing a line: when it gets negative, a step along the short side */
#define WalkErrorStep    W16(0x06BF)
#define WalkWidth        W16(0x06C1)
#define WalkHeight       W16(0x06C3)
#define RoadPointsLeft   W16(0x06C5)
#define MapLeft          W16(0x06C7)        /* where the middle of the picture may be */
#define MapRight         W16(0x06C9)
#define MapTop           W16(0x06CB)
#define MapBottom        W16(0x06CD)
#define NextMapX         W16(0x069B)        /* the camera of the next frame */
#define NextMapY         W16(0x069D)
#define ShowIsland       W8(0x064A)         /* a new game: the picture goes down from the top of the island first */
#define ShowIslandWait   W16(0x064C)
#define TextFlags        W16(0x06A1)
#define WayFlags         W16(0x06A3)        /* level.h has a MapFlags of its own */
#define TalkFlags        W16(0x06A5)
enum { /* TextFlags */
    TEXT_CHANGED    = 0x0001,               /* the text is fully in, or fully out */
    NEXT_POINT      = 0x0002,
    ROAD_BACKWARDS  = 0x0004,
    NAME_HALF_MADE  = 0x0040, NAME_AT_ONCE = 0x0080, NAME_WANTED = 0x0100,
    NAME_KEPT       = 0x022C,               /* what stays when a map begins */
    TEXT_SENT       = 0x0200,               /* the tiles are in VRAM */
    MENU_TO_SEND    = 0x0400,
    MENU_MOVES      = 0x0800,
    TEXT_STAYS      = 0x1000,               /* it is there and waits; then it goes out */
    SECOND_TALK     = 0x2000,
};
enum { /* WayFlags */
    LEAVE_FOR_LEVEL = 0x0001, LEAVE_FOR_TALK = 0x0002, LEAVE_FOR_MAP = 0x0020, NO_WALK = 0x0040, MENU_HAS_ARROW = 0x0400, QUIZ_RIGHT = 0x0800, FLYING = 0x1000, LEAVE_FOR_RANKS = 0x8000,
};
#define NewPlaceState    W16(0x06CF)        /* what happened in the level, for the place on the map */
#define TalkText         0x06CF             /* ... the talk screens have their HDMA table here */
#define NameFrom         W16(0x068B)        /* a name that is made in several frames */
#define NameLeft         W16(0x068D)
#define NameTo           W16(0x068F)
#define NameTile         W16(0x0691)
#define NamePlace        W16(0x0693)
#define NameTiles        W16(0x0695)
#define NameSizes        W16(0x0681)        /* low byte: 1 = for vblank; high byte: letters * 2 */
#define SizeBits         W16(0x0687)        /* bit in the word of OAM's high bits, moves down */
#define SizeWord         W16(0x0685)
#define SpritesLeft      W16(0x06A7)
enum { PLACES = 0x3200, PLACE_COUNT = 120, ROADS = 0x2A00, ROAD_COUNT = 108, PLACE_BITS = 0x5972, ROAD_BITS = 0x5992, WORLD_ROOMS = 0x07B2 };
/* 4 bytes each: state (0 hidden, 1 open, 2 done, 3 done completely), kind (PLACE_...), address in $B4 of the description */
enum { PLACE_CRANKY = 4, PLACE_FUNKY = 6, PLACE_SWANKY = 8, PLACE_COLLEGE = 0x0A, PLACE_KLUBBA = 0x0C, PLACE_LEVEL = 0x0E, PLACE_BOSS = 0x10 };
/* the description of a place, in ROM */
enum { PL_X = 0, PL_Y = 2, PL_PRIORITY = 4, PL_WAYS = 5 /* bits: from the pad's four directions; high nibble unused */, PL_BACKWARDS = 6, PL_NAME = 7, PL_LEVEL = 9, PL_NEIGHBOURS = 11 /* place, road; for each bit */ };

/* ---- a sprite after the other, from the end of the buffer ---- */
#define SpriteAt         W16(0x00C8)        /* a 24-bit pointer, $CA = $7E */
enum { LAST_SPRITE = 0x03FC };
#define TextFrom         W16(0x00CE)        /* a 24-bit pointer */
static inline void set_pointer_bank(u16 at, u8 bank) { W8(at + 2) = bank; }

/* ---- the talk screens ---- */
#define Talker           W16(0x0689)
enum { CRANKY = 0, FUNKY = 2, SWANKY = 4, COLLEGE = 6, KLUBBA = 8 };
#define OtherLanguage    W16(0x0617)        /* 0 English, else French */
#define MenuLine         W16(0x0654)        /* 1 ... */
#define MenuLines        W16(0x0652)
#define MenuLastTop      W16(0x065A)        /* lines - 2: from there on the arrow moves and not the text */
#define MenuTextSize     W16(0x0658)
#define TalkTexts        W16(0x065C)        /* the list of texts, bank $F7 */
#define TalksLeft        W16(0x0658)
#define PaletteQueueRead W16(0x00EF)        /* as in scene_upload.c */
#define MoreText         W16(0x0660)        /* bank $F7: another 6 lines belong to this text; 0 = no */
#define LastTalkFrame    W16(0x067D)        /* the frame $8CD9 jumps there, bank $B4 */
#define AfterStory       W16(0x067F)        /* ... when the texts are through and the picture is dark */
enum { AFTER_ENDING = 0xC139, AFTER_LAST_LEVEL = 0x91C5, AFTER_RANKS = 0xC14E /* back to the map */ };
#define RankReached      W16(0x0670)
#define RankTexts        W16(0x0672)
enum { RANK_COUNTS = 0x0001, RANKS_SHOWN = 0x0020 };    /* TalkFlags */
/* the Kongs on a talk screen */
#define KONG_DOES(k)     OBJ_42(k)
#define KONG_TO(k)       OBJ_44(k)          /* x */
#define KONG_SPEED(k)    OBJ_46(k)
#define KONG_JUMP(k)     OBJ_48(k)
#define KONG_FALL(k)     OBJ_4A(k)
enum { KONG_STANDS = 0, KONG_WALKS = 1, KONG_JUMPS = 3, KONG_IS_GONE = 5 };
#define TalkWait         W16(0x064E)        /* frames */
#define TalkStep         W16(0x079C)        /* bank $B4: what the frame does in the state $8D4E */
#define MenuStep         W16(0x067A)        /* bank $B4: the same in the menu, 0 = the menu itself */
enum { MENU_FADES = 0x9E48 };
enum { STEP_ANSWER = 0xA135, STEP_QUESTION = 0xA3EE, STEP_ANSWERS_COME = 0xA483, STEP_JUDGED = 0xA673, STEP_GOODBYE = 0xA87F, STEP_REFUSED = 0xAA79 };
#define AfterText        W16(0x065E)        /* frame routine that follows when the text has changed */
#define UpperText        W16(0x0662)        /* VRAM */
#define LowerText        W16(0x0664)
#define ArrowPlace       W16(0x06B5)        /* sprite: y << 8 | x */
#define ArrowKept        W16(0x0670)
#define QuestionsLeft    W8(0x079E)
#define Question         W16(0x079F)        /* 4 words: text, time, choices, the right one */
enum { DIGITS = 0x07A5 };                   /* 3 bytes: ones, tens, hundreds of the coins (and of other numbers) */
enum { TEXT_BUFFER = 0x3E00, TEXT_LINE = 32, TEXT_TILE = 0x2000 };
#define IS_BRIGHT        (W16(0x0512) == 15)        /* the picture, and no fade is running ($0513) */
/* what the NMI runs next, in bank $80; each calls the routine beside it */
enum {
    FRAME_FADE_IN = 0x8CF5 /* $B491D7 */, FRAME_OPEN = 0x8D02 /* $B48B15 */, FRAME_TALK = 0x8D0E /* $B4935E */, FRAME_MENU = 0x8D1F /* $B49978 */,
    FRAME_MENU_COMES = 0x8D30 /* $B49886 */, FRAME_DO_LINE = 0x8D3D /* $B49F1D */, FRAME_STEP = 0x8D4E /* $B49ED7 */, FRAME_TOO_DEAR = 0x8D5F /* $B4AB6E */,
    FRAME_TEXT_GOES = 0x8D70 /* $B4990F */, FRAME_LEAVE = 0x8D7D /* $B49B63 */, FRAME_LAST_TALK = 0x8CD9 /* jmp ($067D) */,
};
enum { BUTTONS_OK = 0xD0C0 /* B, Y, Start, A, X */, MENU_UP = 0x0800, MENU_DOWN = 0x0400 };     /* not BUTTON_...: pmove.h has all twelve under that name */

/* what the text does in this frame */
enum TextStep { TEXT_WAITS, TEXT_IS_NEW /* made, not yet in VRAM */, TEXT_IS_IN, TEXT_IS_OUT };

/* shop_text.c */
u16  random_number(bool carry);
void divide(u16 number, u16 by);
void draw_text(u32 text, u16 lines, u16 at);
void draw_talk(u16 text, u16 at);
u16  pick_text(u16 list, u16 scratch, bool carry);
void start_text_change(u8 from);
void start_lower_text_change(u8 from);
void text_goes_on_screen(void);
void text_leaves_screen(void);
void text_is_changed(void);
void copy_line_table(void);
void reset_scroll(void);
void put_sprite(u16 place, u16 look);
void split_digits(u16 number);
void draw_price(void);
void draw_hero_coins(u16 place);
void draw_talk_sprites(void);
void send_to_vram(u16 to, u32 from, u16 size);
void send_text(u16 to, u16 from);
void send_lower_text(void);
void send_sprite_buffer(void);
void send_sprites(void);
/* What a talk screen consists of: 28 bytes in bank $B4 for each talker */
enum {
    TP_TILES = 0x00, TP_REGISTERS = 0x01,       /* bytes: load_tiles(), load_registers() */
    TP_PALETTE = 0x02,                          /* 128 colours, bank $FD */
    TP_ACTIVE_X = 0x04, TP_ACTIVE_Y = 0x06, TP_OTHER_X = 0x08, TP_OTHER_Y = 0x0A,       /* where the Kongs come in */
    TP_TURN = 0x0C,                             /* bit 0: they look to the left */
    TP_FRAME = 0x0E,                            /* what moves in the picture: routine in $B4 */
    TP_UPPER = 0x10, TP_LOWER = 0x12,           /* the two texts in VRAM */
    TP_THINGS = 0x14,                           /* list of 3 bytes: script, 1 = large; ends with 0 */
    TP_ACTIVE_TO = 0x16, TP_OTHER_TO = 0x18, TP_SPEED = 0x1A,                           /* where they walk */
};
enum { END_OF_TALK_FRAME = 0x808C84 };       /* leave_to(): the sleep, ($20) as it is */
/* shop_talk.c */
u16  talk_place(u16 talker);
void set_up_talk(void);
void kongs_come_in(u16 talker);
void make_talk_objects(u16 talker);
void put_kongs_at_entrance(void);
void put_kong_at_target(u16 kong);
void make_coin_sign(void);
u16  text_list(u16 english, u16 french);
void begin_talk_frame(void);
void draw_talk_frame(bool sorted, u32 at);
void draw_talk_frame_from(u32 at);
enum TextStep next_text_step(void);
void text_is_sent(u16 frames);
void let_text_stay(u16 frames);
void leave_talk(void);
void go_to_menu(void);
void draw_random_text(u16 at, bool carry);
/* shop_menu.c */
u16  klubba_bit(void);
u16  of_world(u16 list);
u16  line_bit(void);
u16  my_coins(void);
void draw_menu(void);
void draw_arrow(void);
void put_arrow_on_first_line(void);
/* level_talkleave.c */
void go_to_file_menu(void);         /* a step of the menu; may leave */
/* shop_map.c */
void clear_new_ways(void);
void clear_talk_state(void);
void open_place(u16 place);
void beat_next_rank(void);

/* other areas, still the original's code */
static inline void clear_sprites(void)      { original(0xBAC7C0, RTL); }      /* the buffer in WRAM */
/* The object loop. `at` is the address of the original's `jsl`: its return address is on the stack as in the original, and so must be all that the original has
 * pushed before it (a kept data bank, the return address of a step): an object's code can look at the stack. Found with an invented field of an object at
 * Klubba's ($0E9E + $42 = $16B2), which drew 13 sprites elsewhere as long as the stack was two bytes short.
 * On these screens a Kong is in state $1D, $1E or, at Klubba's, $72. Others may leave their caller behind (`pla`), which run_objects cannot follow. In $1D and $1E the field $42 counts
 * from 0 to 5. Both seen in all scenarios of the talk screens, and tried there on every real call that is compared. */
static inline bool kong_stands_here(u16 kong) { u8 state = W8(kong + 0x2E); return state == 0x72 || ((state == 0x1D || state == 0x1E) && W16(kong + 0x42) < 6); }
static inline void run_objects(u32 at)
{
    ASSUME(kong_stands_here(0x0DE2) && kong_stands_here(0x0E40));
    ASSUME(W16(0x09FC) == 0);                           /* DeferredEnd: the list of calls put off is empty between two loops ($B38342 runs it until it is); one left over could leave the frame */
    /* a type is an offset into the table of 200 routines; set by spawn scripts and never counted */
    for (u16 o = OBJECTS_FIRST; o < OBJECTS_END; o += OBJECT_SIZE) ASSUME(OBJ_TYPE(o) < 800 && !(OBJ_TYPE(o) & 3));
    original_at(at, 0xB38007, RTL);
}
static inline void forget_objects(void)     { original(0xBB91F7, RTL); }      /* reset_object_list, c/loader_stage.c */
static inline void save_game(void)          { original(0xBBC5AB, RTL); }      /* c/loader_progress.c */
static inline void clear_vram(void)         { original(0x8085B5, RTL); }
static inline void put_kongs_in(void)       { original(0x808D8A, RTL); }
static inline void reset_kongs(void)        { original(0x8088D2, RTL); }      /* probably */
#endif
