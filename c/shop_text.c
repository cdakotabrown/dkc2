/* Text, numbers and coins of the talk screens, and small things all of bank $B4 uses. docs/shop.md
 *
 * A text is 6 lines (the intro of a stage 24), each ends with 0. A character is $20 + its tile. It is written as a tile map into $7E3E00 and sent to the
 * layer BG3 in the next frame. The texts lie in bank $F7, the menus in bank $BA. */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "scene.h"

/* $B4C175: the bank's own random numbers, on the same memory as next_random(). The carry flag goes in at the bottom, and it is whatever the caller left there. */
u16 random_number(bool carry)
{
    u16 r0 = Random0, middle = W16(0x002F);
    u16 r = middle ^ (Random1 << 1 | carry);
    Random1 = r0;
    Random0 = r + 1;
    return r;
}
NATIVE(0xB4C175, random_number, RTL, A | X | Y | C) { bool out = Random1 >> 15; cpu.a = random_number(cpu.c); cpu.c = out; }

/* $B4BD7C: starts the console's division; the result is there 16 clocks later */
void divide(u16 number, u16 by) { reg16(WRDIV, number); reg16(WRDIVB, by); }
NATIVE(0xB4BD7C, divide, RTL, X | Y) { divide(cpu.a, cpu.y); }
static u16 quotient(void)  { return regr8(RDDIV) | regr8(RDDIV + 1) << 8; }
static u16 rest(void)      { return regr8(RDMPY) | regr8(RDMPY + 1) << 8; }

/* ---- text ----------------------------------------------------------------------------------------------- */

/* $B4AE08: `lines` lines as words $2000 + character - $20 into the buffer, the rest of each line empty.
 *
 * A line of more than 32 characters goes on in the next one, but then the original fills "the rest" 65000 times, until the next NMI cuts the frame off: the
 * frame routine is not finished, and what is cleared is as far as the console gets in a frame ($7E4EC0; nothing is lost there). One text of the game has such a line, of
 * 52 characters: the fourth of Cranky's 15 goodbyes. Here the text ends with that line and the frame goes on. Without the NMI the original would fill all of
 * $7E with it, the saved progress, too; that is why the ASSUME is a real failure in ccheck for this text (docs/shop.md, bugs). */
void draw_text(u32 text, u16 lines, u16 at)
{
    W16(0x00CF) = text >> 16 << 8;                      /* the bank in $D0 */
    W16(0x0681) = lines;
    W16(0x00C9) = 0x7E00;
    SpriteAt = TEXT_BUFFER;
    TextFrom = text;
    u16 end = at + lines * TEXT_LINE * 2;
    do {
        s16 room = TEXT_LINE;
        for (u8 c; (c = mem8((u32)W8(0x00D0) << 16 | TextFrom)) != 0; at += 2) {
            ASSUME(room != 0);
            W16(TEXT_BUFFER + at) = TEXT_TILE | (u8)(c - ' ');
            TextFrom++;
            room--;
        }
        TextFrom++;
        if (room < 0) {
            for (; at < end; at += 2) W16(TEXT_BUFFER + at) = 0xFF00;       /* a tile without a picture */
            return;
        }
        for (; room != 0; room--, at += 2) W16(TEXT_BUFFER + at) = 0;
        W16(0x0685) = 0;
    } while (--W16(0x0681) != 0);
}
NATIVE(0xB4AE08, draw_text, RTS, X)
{
    u32 text = (u32)W8(0x00D0) << 16 | cpu.x;
    ASSUME(W8(0x00D0) == 0xF7 || W8(0x00D0) == 0xBA || (W8(0x00D0) == 0xB4 && cpu.x >= 0x8000));     /* the three callers below */
    ASSUME(cpu.a - 1u < 32 && cpu.y <= 0x1000);         /* 6 to 24 lines, and the buffer's parts begin at 0, $800 and $C00 */
    draw_text(text, cpu.a, cpu.y);
    cpu.db = 0xB4;
    cpu.x = TextFrom;
}
/* $B4ADEB: from bank $F7, $B4ADF6: from bank $BA, $B4AE01: from this bank */
void draw_talk(u16 text, u16 at) { draw_text(0xF70000 | text, 6, at); }
NATIVE(0xB4ADEB, draw_talk, RTS, X)      { ASSUME(cpu.a - 1u < 32 && cpu.y <= 0x1000); draw_text(0xF70000 | cpu.x, cpu.a, cpu.y); cpu.db = 0xB4; cpu.x = TextFrom; }
NATIVE(0xB4ADF6, draw_menu_text, RTS, 0) { ASSUME(cpu.a - 1u < 32 && cpu.y <= 0x1000); draw_text(0xBA0000 | cpu.x, cpu.a, cpu.y); cpu.db = 0xB4; }
NATIVE(0xB4AE01, draw_own_text, RTS, 0)  { ASSUME(cpu.a - 1u < 32 && cpu.y <= 0x1000 && cpu.x >= 0x8000); draw_text(0xB40000 | cpu.x, cpu.a, cpu.y); cpu.db = 0xB4; }

/* $B4AC65: the letter that is shown before the first level: 24 lines */
static void draw_letter(void)
{
    W8(0x00CA) = 0x7E;
    draw_text(OtherLanguage ? 0xB4AD3B : 0xB4AC84, 24, 0);
}
NATIVE(0xB4AC65, draw_letter, RTL, 0) { draw_letter(); cpu.db = 0xB4; }

/* One of a list of texts in bank $F7: their number, then their addresses. If the random number happens to be the number of texts, the word behind the list is
 * taken: the original divides only if the random number is larger. `scratch` keeps the random number. */
u16 pick_text(u16 list, u16 scratch, bool carry)
{
    u16 r = random_number(carry), texts = rom16(0xF70000 + list);
    W16(scratch) = r;
    reg16(WRDIV, r);
    if (texts < r) {
        reg8(WRDIVB, texts);
        r = rest();
    }
    return rom16(0xF70000 + (u16)(r * 2 + list) + 2);
}

/* ---- text goes in and out -------------------------------------------------------------------------------- */
/* There was more here once: a value that counts to $3D and back, one step per frame, in two HDMA tables (screen layers at $0787, colours at $06DC). The routines still
 * set the channels 3 and 4 up, but never switch them on, and the counting is jumped over ($B4BDE9, $B4BE0D). Texts change at once. */

/* $B4BDA5 */
static void set_text_tables(u8 from)
{
    W8(0x0787) = from;
    reg16(DMA(3, DMAP), 0x2C00);
    reg16(DMA(3, A1T), 0x0787);
    reg8(DMA(3, A1B), 0);
    reg8(DMA(3, 7), 0);
    W8(0x06DC) = from;
    reg16(DMA(4, DMAP), 0x2103);
    reg16(DMA(4, A1T), 0x06DC);
    reg8(DMA(4, A1B), 0);
    reg8(DMA(4, 7), 0);
}
NATIVE(0xB4BDA5, set_text_tables, RTS, 0) { set_text_tables(cpu.a); }

/* $B4A11F: channel 1 moves the lines of BG3 (table at $06CF): the text stands where it belongs */
void text_goes_on_screen(void) { reg8(0x420C, 2); }
NATIVE(0xB4A11F, text_goes_on_screen, RTS, X) { text_goes_on_screen(); }
/* $B4A0FD: without the table: the layer shows its other lines, those of the lower text */
void text_leaves_screen(void)
{
    reg8(0x420C, 0);                                    /* the original asks for Funky first, who once had another value */
    reg8(BG3VOFS, 0xFF);
    reg8(BG3VOFS, 0xFF);
}
NATIVE(0xB4A0FD, text_leaves_screen, RTS, X) { text_leaves_screen(); }

/* $B4BD8D, $B4BD95 */
void start_text_change(u8 from) { set_text_tables(from); text_goes_on_screen(); TextFlags &= ~TEXT_CHANGED; }
NATIVE(0xB4BD8D, start_text_change, RTS, 0) { start_text_change(cpu.a); }
void start_lower_text_change(u8 from) { set_text_tables(from); text_leaves_screen(); TextFlags &= ~TEXT_CHANGED; }
NATIVE(0xB4BD95, start_lower_text_change, RTS, 0) { start_lower_text_change(cpu.a); }

/* $B4BDE7, $B4BE0B */
void text_is_changed(void) { TextFlags |= TEXT_CHANGED; }
NATIVE(0xB4BDE7, text_comes, RTS, 0) { text_is_changed(); }
NATIVE(0xB4BE0B, text_goes, RTS, C) { text_is_changed(); }

/* $B4BDD6: the table for channel 1 */
void copy_line_table(void) { for (int i = 0; i <= 0xC0; i++) W8(TalkText + i) = rom8(0xB4CE60 + i); }
NATIVE(0xB4BDD6, copy_line_table, RTS, 0) { copy_line_table(); }

/* $B4BE2F */
void reset_scroll(void)
{
    static const u16 layers[] = {BG3HOFS, BG2HOFS, BG1HOFS};
    for (int i = 0; i < 3; i++) {
        reg8(layers[i], 0); reg8(layers[i], 0);
        reg8(layers[i] + 1, 0xFF); reg8(layers[i] + 1, 0xFF);      /* BGnVOFS = -1: the first line of a picture is never seen */
    }
    CameraX = CameraY = 0;
}
NATIVE(0xB4BE2F, reset_scroll, RTL, 0) { reset_scroll(); }

/* ---- numbers and coins ----------------------------------------------------------------------------------- */

/* A sprite of 4 bytes: place y << 8 | x, look: tile and attributes. From the end of the buffer to its start. */
void put_sprite(u16 place, u16 look)
{
    ASSUME(W8(0x00CA) == 0x7E);                         /* the pointer's bank, set when the screen begins */
    ASSUME(SpriteAt >= OAM_BUFFER && SpriteAt <= LAST_SPRITE);
    W16(SpriteAt) = place;
    W16(SpriteAt + 2) = look;
    SpriteAt -= 4;
}
static void put_digit(u16 place, u8 digit)              /* 8 x 16 pixels: two sprites */
{
    put_sprite(place, 0x3E00 | (u8)(digit + 0x20));
    put_sprite(place + 0x0800, 0x3E00 | (u8)(digit + 0x2A));
}

/* $B4BD57: a number below 1000 */
void split_digits(u16 number)
{
    divide(number, 10);
    W16(DIGITS) = rest();
    divide(quotient(), 10);
    W8(DIGITS + 1) = regr8(RDMPY);
    W8(DIGITS + 2) = regr8(RDDIV);
}
NATIVE(0xB4BD57, split_digits, RTS, 0) { ASSUME(cpu.x == DIGITS); split_digits(cpu.a); }

/* $B4BB62: how many coins one has, beside the sign with the coin */
void draw_price(void)
{
    u16 place = Talker == KLUBBA ? 0x1128 : 0x0F28;
    if (W8(DIGITS + 2) != 0) { put_digit(place, W8(DIGITS + 2)); place += 8; }
    if (W16(DIGITS + 1) != 0) { put_digit(place, W8(DIGITS + 1)); place += 8; }     /* tens and hundreds */
    put_digit(place, W8(DIGITS));
}
NATIVE(0xB4BB62, draw_price, RTS, 0) { ASSUME(cpu.x == DIGITS); draw_price(); }

/* $B4BC51: a large coin and a number of two digits, ending near `place` */
void draw_hero_coins(u16 place)
{
    place -= 12;
    if (W8(DIGITS + 1) != 0) place -= 8;
    put_sprite(place, 0x3C00);
    put_sprite(place + 0x0800, 0x3C01);
    place += 8;
    put_sprite(place, 0x3C02);
    put_sprite(place + 0x0800, 0x3C03);
    place += 8;
    if (W8(DIGITS + 1) != 0) { put_digit(place, W8(DIGITS + 1)); place += 8; }
    put_digit(place, W8(DIGITS));
}
NATIVE(0xB4BC51, draw_hero_coins, RTS, 0) { ASSUME(cpu.x == DIGITS); draw_hero_coins(cpu.y); }

/* $B4AE85: the objects' pictures. At Swanky's the lamps are drawn, too (area enemy). */
void draw_talk_sprites(void)
{
    u8 db = cpu.db;
    cpu.db = 0xB4;
    OamPos = OAM_BUFFER;
    W16(0x0056) = 0x0400;
    UploadQueueLimit = 0x003C;
    if (Talker == SWANKY) {
        W16(0x096F) = 0;
        original(0xBEC695, RTL);
    }
    draw_all_sprites();
    UploadQueueUsed = 0;
    cpu.db = db;
}
NATIVE(0xB4AE85, draw_talk_sprites, RTS, 0) { draw_talk_sprites(); }

/* ---- to the picture --------------------------------------------------------------------------------------- */

void send_to_vram(u16 to, u32 from, u16 size)
{
    reg16(VMADD, to);
    reg8(DMA(0, DMAP), 1);
    reg8(DMA(0, 1), 0x18);
    reg16(DMA(0, A1T), from);
    reg8(DMA(0, A1B), from >> 16);
    reg16(DMA(0, DAS), size);
    reg8(DMA(0, 7), 0);
    reg8(MDMAEN, 1);
}
/* 6 lines of 32 words: $180 bytes */
void send_text(u16 to, u16 from) { send_to_vram(to, 0x7E0000 | from, 0x0180); }
/* $B4A7E7 */
void send_lower_text(void) { send_text(LowerText, TEXT_BUFFER + 0x0800); }
NATIVE(0xB4A7E7, send_lower_text, RTS, 0) { send_lower_text(); }

/* all sprites */
void send_sprite_buffer(void)
{
    reg16(DMA(0, A1T), OAM_BUFFER);
    reg16(DMA(0, A2A), OAM_BUFFER);
    reg16(DMA(0, DAS), 0x0220);
    reg16(DMA(0, DMAP), 0x0400);
    reg8(DMA(0, A1B), 0);
    reg8(MDMAEN, 1);
}
/* $B49EF1: ... and the brightness */
void send_sprites(void) { send_sprite_buffer(); reg8(INIDISP, Brightness); }
NATIVE(0xB49EF1, send_sprites, RTS, C) { send_sprites(); }

/* $B4ADDF, $B4ADE5: the data bank becomes the one of the talk texts' lists ($F7) or of the menus ($BA), for a look into a list before the text is drawn.
 * The C that reads those lists takes the bank into the address, so only the original's code comes here. */
NATIVE(0xB4ADDF, use_text_bank, RTS, A | X | Y) { cpu.db = 0xF7; }            /* the registers are kept: the callers index with them */
NATIVE(0xB4ADE5, use_menu_bank, RTS, A | X | Y) { cpu.db = 0xBA; }
