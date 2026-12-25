/* The credits, $80F3FB-$80FA7B: the Kongs' enemies walk past from left to right, each with its name below it. docs/title.md, "Credits"
 * The frame routine ($80F482) waits for the next frame and stays the original's; this is its set-up and what it calls. Those who walk: title_cast.c */
#include "title.h"
#include "kernel.h"
#include "object.h"
#include "loader.h"
#include "sound.h"
#include "level.h"

#define CastScript       W16(0x007A)    /* 24-bit pointer into the list of who walks past: frames to wait (negative: fade out after it), type, number of the name */
#define CastScriptBank   W16(0x007C)
#define CastName         W16(0x007E)    /* number of the name that is shown; 0 = none */
#define NameHeight       W16(0x0080)    /* the name's place: y in the high byte; it comes up from below and goes down again */
#define CastWait         W16(0x0084)    /* frames to the next line of the list */
#define SpriteHighBits   W16(0x0056)    /* where the sizes and ninth bits of the sprites go ($0400) */

enum {
    CAST = 0xF57C,                      /* in bank $80 */
    NAMES = 0x80F70C, NAME_COUNT = 53,  /* a word for each name: address of its characters in bank $80, 0 at the end */
    NAME_LETTERS = 0xB4C4B3,            /* for each character from "!" on: the number of its picture (area shop) */
    LETTER_TILE = 0x3E02,               /* attributes of the first letter's upper half; each letter has two tiles, one above the other */
    OAM = 0x0200, OAM_HIGH = 0x0400,
    SONG_CREDITS = 0x1E, REGISTERS_CREDITS = 0x0E, TILES_CREDITS = 0x3A, PALETTE_CREDITS = 0x13F0, PALETTE_LETTERS = 0xAA,
};

/* the kernel's start-up routines (kernel_start.c) are in no header: other areas have wrappers of the same names */
static void clear_vram(void)         { original(0x8085B5, RTL); }
static void reset_registers(void)    { original(0x80858B, RTL); }
static void clear_level_memory(void) { original(0x808E6A, RTL); }
static void reset_object_list(void)  { original(0xBB91F7, RTL); }          /* area loader */

/* $80F3FB: an empty picture with the floor they walk on, the song, the list from its start */
static void set_up_credits(void)
{
    screen_off();
    clear_vram();
    reset_registers();
    clear_level_memory();
    hide_all_sprites();
    reset_object_list();
    play_song(SONG_CREDITS);
    UploadQueueUsed = 0;
    load_registers(REGISTERS_CREDITS);
    load_tiles(TILES_CREDITS);
    load_palette_from(PALETTE_CREDITS, 0x20, 0);
    set_brightness(0x0100);                     /* dark, getting bright */
    CameraX = CameraY = 0x100;
    W16(0x17B8) = 0xB0;                         /* the floor's x: it moves to the left while somebody walks ($80F4BC) */
    CastWait = 1;
    CastScript = CAST; CastScriptBank = 0x80;
    W16(0x0654) = W16(0x0656) = W16(0x072B) = 0x1654;
    load_palette(PALETTE_LETTERS, 4, 0xF0);
    SceneDma = 1;
}
NATIVE(0x80F3FB, set_up_credits, RTL, 0) { set_up_credits(); cpu.db = 0x80; }

/* $80F946: the name as sprites, 8 pixels for a character, its middle at x = $80; then all objects behind it. Blanks take room and no sprite. */
static void draw_cast_name(void)
{
    u16 sprite = OAM;
    if (CastName) {
        ASSUME(CastName < NAME_COUNT);          /* the list asks for names 1-52 */
        u16 text = rom16(NAMES + 2 * CastName);
        ASSUME(text >= 0x8000);                 /* the names lie in the ROM */
        u16 length = 0;
        while (rom8(0x800000 | (u16)(text + length))) { length++; ASSUME(length <= 32); }      /* a name is not wider than the picture */
        W16(0x3A) = text; W16(0x3C) = 0x80;
        u16 place = ((4 * length) ^ 0xFF) + 0xC080 + NameHeight;       /* x in the low byte: $7F - 4 * length; y in the high byte */
        for (u8 c; (c = rom8(0x800000 | text)); text++, place += 8) {
            if (c == ' ') continue;
            u16 tile = LETTER_TILE + 2 * rom8(NAME_LETTERS + (u16)(c - '!'));         /* (u16): what the original reads for a character below "!"; no name has one */
            W16(sprite + 0) = place;          W16(sprite + 2) = tile;
            W16(sprite + 4) = place + 0x0800; W16(sprite + 6) = tile + 1;       /* the lower half */
            sprite += 8;
            Tmp34 = tile + 1;
        }
        Tmp32 = place; W16(0x3A) = text;        /* scratch */
    }
    OamPos = sprite;
    SpriteHighBits = OAM_HIGH;
    for (u16 i = 0; i < 0x20; i += 2) W16(OAM_HIGH + i) = 0;
    UploadQueueLimit = 0x54;
    draw_all_sprites();
    UploadQueueUsed = 0;
}
NATIVE(0x80F946, draw_cast_name, RTS, 0) { u8 db = cpu.db; cpu.db = 0x80; draw_cast_name(); cpu.db = db; }

/* $BAB8FD: where the roll of names ($BAB6F6) goes on when its text has the character "c": the screen fades out, and then comes the story that nobody
 * tells ($B490D9, docs/shop.md). The roll's text has no "c": never seen running. */
static void go_to_unused_story(void)
{
    W16(0x0020) = 0x8CD9;                       /* the frame routine that jumps through $067D */
    W16(0x067D) = 0x90D9;
}
NATIVE(0xBAB8FD, go_to_unused_story, RTL, 0) { go_to_unused_story(); }
