/* Two screens of text, $BAB1B9-$BAC7BF: the one that says what to do in a bonus room, and the staff roll. docs/anim.md
 *
 * Their frames ($BAB31E, $BAB6F6) end the screen by jumping away and are in c/scene_textframes.c. Here is what sets the screens up and what the
 * frames call. */
#include "shop.h"

static u8  text8(u16 at)  { return rom8(0xBA0000 | at); }
static u16 text16(u16 at) { return rom16(0xBA0000 | at); }
enum { LETTERS = 0xB4C4B3 };                    /* for each character from "!" on: number of its tile */

static void load_tiles(u16 number)     { cpu.a = number; original(0xBB80B0, RTL); }
static void load_registers(u16 number) { cpu.a = number; original(0xBB80AC, RTL); }
static void load_palette(u16 number, u16 first, u16 groups)     { cpu.a = number; cpu.y = first; cpu.x = groups; original(0xBB807F, RTL); }
static void load_palette_from(u16 source, u16 first, u16 groups) { cpu.a = source; cpu.y = first; cpu.x = groups; original(0xBB8089, RTL); }
static void begin_brightness(u16 v)    { cpu.a = v; original(0x808C2E, RTL); }
static void screen_off(void)
{
    reg16(0x2102, 0);
    reg16(0x2100, 0x0080);
}

/* ---- $BAC7C0: no sprites -------------------------------------------------------------------------------------------------------------------------- */
/* the buffer of 128 sprites, all below the picture. Its loop is unrolled in the original; the talk screens and the maps call it, too */
static void clear_sprite_buffer(void)
{
    enum { SPRITES = 0x0200, SIZES = 0x0400, BELOW = 0xF000 };
    for (int i = 0; i < 32; i += 2) W16(SIZES + i) = 0;
    for (int i = 0; i < 512; i += 4) W16(SPRITES + i) = BELOW;
}
NATIVE(0xBAC7C4, clear_sprite_buffer, RTS, 0) { clear_sprite_buffer(); cpu.m = 0; }
NATIVE(0xBAC7C0, clear_sprite_buffer_far, RTL, 0) { clear_sprite_buffer(); cpu.m = 0; }

/* ---- "FIND THE TOKEN!" ------------------------------------------------------------------------------------------------------------------------------ */
/* A screen: byte tiles, byte registers (loader), word colours, word song, then the text in English and in French: byte length, a byte that is not used, the characters */
enum { SCREENS = 0xB3FE, SCREEN_TILES = 0, SCREEN_REGISTERS = 1, SCREEN_COLORS = 2, SCREEN_SONG = 4, SCREEN_TEXT = 6 };
enum { LETTER_TILES = 0x3E00, LETTER_SPRITES = 0x3A00 };       /* bank $7E: what goes to VRAM and to the sprites */
#define TextPointer     W16(0x00CB)            /* 24 bits */
#define LetterPlace     W16(0x065C)            /* sprite: y << 8 | x */
#define LetterCount     W8(0x065B)             /* sprites, two for each letter */
#define LetterTile      W16(0x0654)

/* $BAB48B: the letters as sprites, in the middle of the line `y`: 8 x 8 pixels, two for each letter */
static void make_letters(u16 text, u16 y)
{
    if (OtherLanguage) { W16(0x0650) = text8(text); text += W16(0x0650) + 2; }
    u8 length = text8(text);
    W16(0x0650) = length;
    LetterCount = length * 2;
    LetterPlace = y << 8 | (u8)(0xFF - (u8)(length * 8)) >> 1;
    TextPointer = text + 2;
    TextFrom = LETTER_SPRITES;                 /* here: where it writes to */
    W8(0x00D0) = 0x7E;
    ASSUME(length && length < 32);
    u16 to = LETTER_TILES;
    do {
        u8 c = text8(TextPointer);
        if (c < '!') { LetterCount -= 2; LetterPlace += 8; }
        else {
            u16 from = rom8(LETTERS + c - '!') * 64 + 0x0660;
            for (int i = 0; i < 64; i++) W8(0x7E0000 | to++) = rom8(0xFC0000 | from++);
            u16 sprite = TextFrom;
            for (int half = 0; half < 2; half++, sprite += 4) {
                W16(0x7E0000 | sprite) = LetterPlace + half * 0x0800;
                W16(0x7E0000 | (sprite + 2)) = 0x3C00 | LetterTile++;
            }
            TextFrom = sprite;
            LetterPlace += 8;
        }
        TextPointer++;
    } while (--W16(0x0650));
    W16(0x065A)++;
}
NATIVE(0xBAB48B, make_bonus_letters, RTS, 0) { ASSUME(W8(0x00CD) == 0xBA && cpu.x >= SCREENS && cpu.x < 0xB48B); make_letters(cpu.x, cpu.a); }

/* every second letter up, the others down: `by` lines; the lower half goes with the upper one */
static void move_letters_apart(u16 groups, u16 by)
{
    for (u16 sprite = 0x0200; groups; groups--, sprite += 16) {
        u32 y = W16(sprite) + by;
        W16(sprite) = y;
        W16(sprite + 4) = y + 0x0800 + (y >> 16);       /* the original adds the carry; sprites are never so low */
        W16(sprite + 8) -= by;
        W16(sprite + 12) = W16(sprite + 8) + 0x0800;
    }
}

/* $BAB1B9: number of the screen (kind of bonus room) in $0650 */
static void set_up_bonus_screen(void)
{
    reg16(0x4200, 0);
    screen_off();
    W16(0x00CC) = 0xBABA;
    ASSUME(W16(0x0650) < 3);
    u16 screen = W16(0x0650) = text16(SCREENS + 2 * W16(0x0650));
    original(0xBB91D9, RTL);
    clear_vram();
    clear_sprite_buffer();
    reg8(0x210F, 0); reg8(0x210F, 0);           /* scrolling: both layers one line up */
    reg8(0x2110, 0xFF); reg8(0x2110, 0xFF);
    reg8(0x210D, 0); reg8(0x210D, 0);
    reg8(0x210E, 0xFF); reg8(0x210E, 0xFF);
    cpu.a = text16(screen + SCREEN_SONG);
    original(0xB5800C, RTL);
    load_tiles(text8(screen + SCREEN_TILES));
    load_registers(text8(screen + SCREEN_REGISTERS));
    load_palette(0x00AA, 0xE0, 4);
    load_palette_from(0x3DAE, 0, 8);
    load_palette_from(text16(screen + SCREEN_COLORS), 0x20, 0x18);
    LetterTile = 0;
    W16(0x0658) = 0;
    make_letters(screen + SCREEN_TEXT, 0xB4);

    reg16(0x4305, LetterCount * 32);            /* the letters' tiles */
    reg16(0x2116, 0);
    reg8(0x4300, 0x01);
    reg8(0x4301, 0x18);
    reg16(0x4302, LETTER_TILES);
    reg8(0x4304, 0x7E);
    reg8(0x4307, 0);
    reg8(0x420B, 0x01);
    W8(0x065A) = 0;
    for (u16 i = 0; i < LetterCount * 4; i++) W8(0x0200 + i) = W8(0x7E0000 | (LETTER_SPRITES + i));
    LastTalkFrame = 0xB31E;
    begin_brightness(0x0100);
    u16 groups = (LetterCount >> 2) + 1;
    MenuLastTop = groups;                       /* the frame moves so many groups of four sprites */
    move_letters_apart(groups, 0x0100);
    W16(0x0650) = 0;
    AfterText = 300;                            /* frames; the frame turns the letters' way round every MenuLines + 2 = 11 */
    MoreText = 11;
    W16(0x0656) = 11;
    reg16(0x4200, 0x0081);
}
NATIVE(0xBAB1B9, set_up_bonus_screen, RTL, 0) { cpu.db = 0xBA; set_up_bonus_screen(); }

/* ---- the staff roll --------------------------------------------------------------------------------------------------------------------------------- */
/* The list at $BAB90B: lines. A line: byte length, byte colours of the tiles (bit 3: a French version of the line follows), the characters, 0. A length of 0 is an empty
 * line; $60 waits as long as one; $61 the scrolling ends; $62 the picture changes; $63 the end. */
#define RollLine        W16(0x0662)
enum { ROLL = 0xB90B, ROLL_LINE = 32, ROLL_EMPTY = 0x00FE };

/* $BAB5F5: to the beginning of a line in the buffer */
static void begin_line(u16 text)
{
    SpriteAt = TEXT_BUFFER;
    TalkTexts = 0;
    TextFrom = text;
    W8(0x00D0) = 0xBA;
    LetterTile = ROLL_LINE;                     /* here: how much of it is left */
}
NATIVE(0xBAB5F5, begin_roll_line, RTS, X | Y) { begin_line(cpu.x); cpu.y = 0; }

static void put_letter(u16 column, u16 tile)    /* the upper and the lower half */
{
    ASSUME(W8(0x00CA) == 0x7E);
    W16(0x7E0000 | (u16)(SpriteAt + column * 2)) = tile;
    W16(0x7E0000 | (u16)(SpriteAt + column * 2 + 64)) = tile + 1;
}
/* $BAB60F */
static void clear_line(u16 text)
{
    begin_line(text);
    u16 column = 0;
    do {
        put_letter(column, ROLL_EMPTY);
        W16(0x7E0000 | (u16)(SpriteAt + column++ * 2 + 64)) = ROLL_EMPTY;
    } while (--LetterTile);
}
NATIVE(0xBAB60F, clear_roll_line, RTS, X) { clear_line(cpu.x); }

/* $BAB580: a line in the middle of the buffer; TextFrom ends behind it */
static void make_line(u16 text)
{
    AfterText = 16;
    clear_line(text);
    begin_line(text);
    u16 length = W16(0x0650) = text8(TextFrom);
    ASSUME(length <= ROLL_LINE);
    u16 column = (ROLL_LINE - length) >> 1;
    u16 look = text8(TextFrom + 1) << 8;
    TextFrom += 2;
    for (u8 c; (c = text8(TextFrom)); TextFrom++, LetterTile--) {
        ASSUME(column < 64);
        if (c < '!') { look &= 0xFE00; put_letter(column++, look | 0xFE); continue; }
        W8(0x065C) = c - '!';
        put_letter(column++, look | (u8)(rom8(LETTERS + c - '!') << 1));
    }
    TextFrom++;
}
NATIVE(0xBAB580, make_roll_line, RTS, 0) { ASSUME(cpu.x >= ROLL && cpu.x < 0xC0D2); make_line(cpu.x); }

/* $BAB633 */
static void set_up_staff_roll(void)
{
    reg16(0x4200, 0);
    screen_off();
    TalkFlags = 0;
    W16(0x00CC) = 0xBABA;
    original(0xBB91D9, RTL);
    clear_vram();
    clear_sprite_buffer();
    reset_kongs();
    original(0xBB91F7, RTL);
    original(0xB4BE2F, RTL);
    reg16(0x2116, 0x7000);
    for (int i = 0; i < 0x0780; i++) reg16(0x2118, 0x3EFF);
    W16(0x0650) = 0;
    load_tiles(0x38);
    load_registers(0x37);
    RollLine = ROLL;
    AfterText = 8;                              /* steps to the next line; one step every MoreText frames */
    MoreText = 2;
    load_palette_from(0x3DAE, 0, 8);
    load_palette_from(0x412E, 0x30, 4);
    load_palette(0x00AA, 0x20, 4);
    load_palette_from(0x414E, 0x40, 4);
    W16(0x0652) = 0x73C0;                       /* VRAM: where the line goes */
    W16(0x0666) = 0xFF08;
    LowerText = 0;                              /* the scrolling */
    LastTalkFrame = 0xB6F6;
    begin_brightness(0x0100);
    reg16(0x4200, 0x0081);
}
NATIVE(0xBAB633, set_up_staff_roll, RTL, 0) { cpu.db = 0xBA; set_up_staff_roll(); }

/* ---- $BAC949: a clock of the boss routines in bank $B6: 0-4 ---- */
#define FiveClock       W16(0x0769)
NATIVE(0xBAC949, count_to_five, RTL, 0) { if (++FiveClock == 5) FiveClock = 0; }
