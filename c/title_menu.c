/* The menu of saved games, and the name of a song in the hidden test of songs, $809DE2 and $80A82B-$80AF82. docs/title.md */
#include "title.h"
#include "loader.h"
#include "sound.h"

enum { VMADD = 0x2116, VMDATA = 0x2118, M7A = 0x211B, M7B = 0x211C, MPY = 0x2134 };

/* tables */
enum { FILE_ADDRESSES = 0x80ABE8,                       /* 3 words, bank $B0 */
       SONG_NAMES = 0x809C99,                           /* 32 words, bank $80: texts that end with 0; 0 = none */
       NAME_LETTERS = 0xB4C4B3,                         /* NameLetters (area shop): a picture for each character from "!" on */
       TWO_DIGITS = 0xB3DE2C,                           /* for 0-99: a byte for the tens, one for the ones */
       /* bank $ED, rectangles of tiles (draw_tiles) and words with their addresses */
       CHARACTERS = 0xED783B, LINES_OF_FILES = 0xED7639, EMPTY_LINE = 0xED7717, PERCENT = 0xED7889, LANGUAGE_NAMES = 0xED7447, STEREO_NAMES = 0xED7893 };
enum { CHAR_COLON = 10, CHAR_BLANK = 12 };              /* 0-9 are the digits */

/* ---- the hidden test of songs ---------------------------------------------------------------------- */

/* $809DE2: song $84 in sprites, each letter two of them, one above the other. It moves with the menu until it is at y = $E0, below the picture. */
void draw_song_name(void)
{
    u16 song = W16(0x84), to = OAM_BUFFER;
    ASSUME(song < 32);                                  /* $809C44 keeps it at 0-31 */
    if (song) {
        W16(0x3A) = rom16(SONG_NAMES + song * 2);
        W16(0x3C) = 0x0080;
        u16 line = 0x100 - W16(0x17C0);                 /* CameraY; into the high byte, y. A line of $100 would come out as x = 1 */
        u32 place = (u16)(line << 8 | line >> 8) + 0x1080;
        ToVram = place >= 0xE000 ? 0xE000 : place;      /* here: the sprite's place, y << 8 | x */
        for (u8 letter; (letter = rom8(0x800000 | W16(0x3A))) != 0; W16(0x3A)++, ToVram += 8) {
            if (letter == ' ') continue;
            u16 tile = 0x3002 + rom8(NAME_LETTERS + (u16)(letter - '!')) * 2;
            W16(to) = ToVram;
            W16(to + 2) = tile;
            W16(to + 4) = ToVram + 0x0800;
            W16(to + 6) = Tmp34 = tile + 1;
            to += 8;
        }
    }
    for (u16 i = 0; i < 18; i += 2) W16(0x0400 + i) = 0;
}
NATIVE(0x809DE2, draw_song_name, RTS, 0) { draw_song_name(); }

/* ---- a saved game's line --------------------------------------------------------------------------------- */

/* $80AF53: one of the characters of the times and counts, two tiles high; the next one goes to its right */
static void draw_character(u16 character)
{
    Tmp34 = rom16(CHARACTERS + (character & 0xFF) * 2);
    W16(0x36) = 0x00ED;
    u32 tiles = 0xED0000 | Tmp34;
    reg16(VMADD, ToVram);
    reg16(VMDATA, rom16(tiles));
    reg16(VMADD, ToVram + 32);
    reg16(VMDATA, rom16(tiles + 2));
    ToVram++;
}
NATIVE(0x80AF53, draw_character, RTS, 0) { draw_character(cpu.a); }

static u8 tens(u16 number) { return rom8(TWO_DIGITS + (u16)(number * 2)); }
static u8 ones(u16 number) { return rom8(TWO_DIGITS + (u16)(number * 2 + 1)); }
static void draw_two_digits(u16 number)
{
    draw_character(tens(number));
    draw_character(ones(number));
}

/* $B3F42D (area objects2): 32 bits by 8 bits; dividend $32/$34, divisor $36, result $38/$3A */
static u32 divide(u32 number, u8 by)
{
    Tmp32 = number; Tmp34 = number >> 16; W16(0x36) = by;
    original(0xB3F42D, RTL);
    return W16(0x38) | (u32)W16(0x3A) << 16;
}

/* a player's part of a file (docs/loader.md): what this menu shows of it */
enum { PART_TIME = 0, PART_COMPLETION = 4, PART_KREMKOINS = 5, PART_HERO_COINS = 6 };
static u32 file_pointer(void) { return (FilePointerBank & 0xFF) << 16 | FilePointer; }
static u8 of_part(u16 field)  { return mem8(file_pointer() + field); }

/* $80AD94: "hh:mm  nn  nn  nnn%" for the player's part at FilePointer */
static void draw_progress(void)
{
    enum { SECOND = 60, MINUTE = 60 * SECOND, HOUR = 60 * MINUTE };
    u32 time = mem16(file_pointer()) | (u32)mem16(file_pointer() + 2) << 16;       /* frames */
    if (time > 100 * HOUR - MINUTE) time = 100 * HOUR - MINUTE;                    /* 99:59 */
    W16(0x3E) = time; W16(0x40) = time >> 16;
    u16 at = ToVram;
    u16 hours = divide(divide(divide(time, 60), 60), 60);
    ToVram = at;
    draw_two_digits(hours);
    draw_character(CHAR_COLON);
    at = ToVram;
    reg8(M7B, hours);                                   /* the picture chip multiplies: hours * (HOUR / 8) */
    reg8(M7A, (u8)(HOUR / 8));
    reg8(M7A, HOUR / 8 >> 8);
    u16 minutes = divide(divide(time - hours * HOUR, 60), 60);
    ToVram = at;
    draw_two_digits(minutes);
    ToVram += 3;
    draw_two_digits(of_part(PART_KREMKOINS));
    ToVram += 3;
    draw_two_digits(of_part(PART_HERO_COINS));
    ToVram += 1;
    u8 percent = of_part(PART_COMPLETION);
    if (percent >= 100) {
        draw_character(1);
        draw_two_digits(percent - 100);
    } else {
        draw_character(CHAR_BLANK);
        /* A zero in front should be blank, but both digits are looked at: that is only so for 0 %. From 1 to 9 it reads "07%". */
        bool zero = tens(percent) == 0 && ones(percent) == 0;
        draw_character(zero ? CHAR_BLANK : tens(percent));
        draw_character(ones(percent));
    }
    draw_tiles(ToVram, PERCENT);
}
NATIVE(0x80AD94, draw_progress, RTS, 0) { ASSUME(W8(0x56) == 0xB0 && FilePointer >= 0x6000 && FilePointer < 0x7F00); draw_progress(); }     /* the battery memory: draw_files(), $80A934 */

/* $80A82B: a coin of four sprites, 8 pixels apart; place y << 8 | x in $36, first tile in $34 */
static void put_coin(u16 sprite)
{
    u16 place = W16(0x36), tile = Tmp34, to = OAM_BUFFER + sprite;
    static const u16 corner[4] = { 0x0000, 0x0008, 0x0800, 0x0808 };
    for (int i = 0; i < 4; i++) { W16(to + i * 4) = place + corner[i]; W16(to + i * 4 + 2) = tile + i; }
}
NATIVE(0x80A82B, put_coin, RTS, X) { ASSUME(cpu.x < 0x60); put_coin(cpu.x); }     /* 3 files, 2 coins */

/* $80ACB6: the line of file 0-2, whose state is in FileGood and whose address is in FilePointer: Kongs, two coins, time and counts, or an empty line */
void draw_file(u16 vram, u16 file)
{
    enum { KREMKOIN = 0x3204, HERO_COIN = 0x3000, NO_COIN_1 = 0x3208, NO_COIN_2 = 0x3008 };
    ASSUME(file < 3);
    ToVram = vram;
    W16(0x3C) = file;
    bool good = FileGood != 0;
    Tmp34 = good ? KREMKOIN : NO_COIN_1;
    W16(0x36) = 0x3880 + file * 0x2800;                 /* x = 128, y = 56, 96, 136 */
    put_coin(file * 16);
    Tmp34 = good ? HERO_COIN : NO_COIN_2;
    W16(0x36) += 40;
    put_coin(file * 16 + 0x30);
    if (!good) { draw_tiles(ToVram, EMPTY_LINE); return; }

    u8 mode = mem8(file_pointer() + 5);                 /* TwoPlayerMode */
    draw_tiles(ToVram, 0xED0000 | rom16(LINES_OF_FILES + mode * 2));               /* the Kongs' heads; ToVram is now 5 rows down */
    ToVram -= 3 * 32 - 8;                               /* ... 2 rows down, 8 to the right */
    FilePointer += 6;
    if (mode != 2) { draw_progress(); return; }
    ToVram -= 32;                                       /* a contest: two lines, one for each player */
    draw_progress();
    ToVram -= 19;
    FilePointer += 0x14E;
    draw_progress();
}
NATIVE(0x80ACB6, draw_file, RTS, 0) { ASSUME(W8(0x56) == 0xB0 && FilePointer >= 0x6000 && FilePointer < 0x7F00); draw_file(cpu.a, cpu.x); }

/* $80ACA5 */
static void look_at_file(u16 file) { FileGood = save_file_is_good(file); }
NATIVE(0x80ACA5, look_at_file, RTS, 0) { look_at_file(cpu.a); }

/* $80AC63 */
static void draw_files(void)
{
    static const struct { u16 address, vram; } line[3] = { { 0x6008, 0x74A2 }, { 0x62B0, 0x7542 }, { 0x6558, 0x75E2 } };
    FilePointerBank = 0x00B0;
    for (int file = 0; file < 3; file++) {
        look_at_file(file);
        FilePointer = line[file].address;
        draw_file(line[file].vram, file);
    }
}
NATIVE(0x80AC63, draw_files, RTS, 0) { draw_files(); }

/* $80AC3C, $80AC50: the two words at the bottom */
static void draw_language(void) { draw_tiles(0x7731, 0xED0000 | rom16(LANGUAGE_NAMES + (u16)(TitleLanguage * 2))); }
NATIVE(0x80AC3C, draw_language, RTS, 0) { draw_language(); }
static void draw_stereo(void)   { draw_tiles(0x7723, 0xED0000 | rom16(STEREO_NAMES + (u16)(MonoSound * 2))); }
NATIVE(0x80AC50, draw_stereo, RTS, 0) { draw_stereo(); }

/* ---- erase and copy ------------------------------------------------------------------------------------ */

static u16 file_address(u16 file) { ASSUME(file < 3); return rom16(FILE_ADDRESSES + file * 2); }     /* the lines below the files are dealt with before ($80AA8C) */

/* $80AB7B: one is added to the file's sum, so that it is wrong. The game itself stays where it is. */
static void erase_file(void)
{
    Tmp32 = file_address(TitleFile); Tmp34 = 0x00B0;
    SRAM16(Tmp32)++;
    FileMenuFlags |= FM_ERASED;
    look_at_file(TitleFile);
}
NATIVE(0x80AB7B, erase_file, RTS, 0) { erase_file(); }

/* $80ABA0: CopySource into the file under the arrow, unless that holds a game */
static void copy_file(void)
{
    enum { FILE_SIZE = 0x2A8 };
    if (save_file_is_good(TitleFile)) return;
    play_effect(0x0634);
    Tmp32 = file_address(TitleFile); Tmp34 = 0x00B0;
    W16(0x36) = file_address(CopySource); W16(0x38) = 0x00B0;
    for (u16 i = 0; i < FILE_SIZE; i += 2) SRAM16(Tmp32 + i) = SRAM16(W16(0x36) + i);
    look_at_file(TitleFile);
    FileMenuFlags |= FM_COPIED;
}
NATIVE(0x80ABA0, copy_file, RTS, 0) { copy_file(); }
