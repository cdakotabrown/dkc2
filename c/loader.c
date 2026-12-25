/* Pictures, colours and unpacking: $BB807F-$BB80B3, $BB886D-$BB8975, $BB8C7F-$BB91F6. docs/loader.md */
#include "loader.h"

/* $BB8089: groups * 4 colours from bank $FD to CGRAM */
void load_palette_from(u16 source, u16 groups, u8 first_color)
{
    reg16(0x4302, source);
    reg16(0x4305, groups * 8);
    reg16(0x4300, 0x2200);
    reg8(0x4304, 0xFD);
    reg8(0x2121, first_color);
    reg8(0x420B, 1);
}
NATIVE(0xBB8089, load_palette_from, RTL, X | Y | C | V) { load_palette_from(cpu.a, cpu.x, cpu.y); cpu.c = cpu.x >> 13 & 1; }     /* C: out of `groups * 8`; $BAB253 adds with it. X: left alone; $B4BFB6 reads it two calls later (place_kongs(), c/kernel_start.c) */

/* $BB807F: ... by number, from the table of addresses at $FD5FEE */
void load_palette(u16 palette, u16 groups, u8 first_color)
{
    Tmp32 = groups;
    load_palette_from(rom16(0xFD5FEE + (u16)(palette * 2)), groups, first_color);
}
NATIVE(0xBB807F, load_palette, RTL, 0) { load_palette(cpu.a, cpu.x, cpu.y); }

/* $BB8C7F: a set of values for the picture registers. In the list a word is the register; with bit 15 two bytes for it and the next one follow,
 * without it one byte; 0 ends the list. */
void load_registers(u16 set)
{
    ASSUME(set < 58);                                   /* so many lists there are; the original doubles the number in 8 bits */
    W8(0x0D70) = set;
    u32 at = 0xFD0000 + rom16(0xFD79E2 + set * 2);
    for (u16 word; (word = rom16(at + 0x79E2)) != 0; ) {
        u16 reg = word & 0x7FFF;
        at += 2;
        if (word & 0x8000) {
            W16(0x76) = reg;
            bus_write(reg++, rom8(at++ + 0x79E2));
        } else {
            W16(0x76) = (reg & 0xFF) | (u8)(reg >> 8 << 1) << 8;    /* bit 15 was tested by shifting the high byte */
        }
        bus_write(reg, rom8(at++ + 0x79E2));
    }
}
NATIVE(0xBB8C7F, load_registers, RTS, V) { load_registers(cpu.a); }
NATIVE(0xBB80AC, load_registers_far, RTL, V) { load_registers(cpu.a); }

/* $BB8CB5: a set of blocks for VRAM. Records of 7 bytes: bank (0 = end), address, VRAM address (bit 15: the block is packed), size.
 * All blocks go through $7F0000. */
void load_tiles(u16 set)
{
    const u32 table = 0xFD819A;
    ASSUME(set < 62);                                   /* so many lists there are */
    for (u32 r = table + rom16(table + (u16)(set * 2)); rom8(r) != 0; r += 7) {
        u8 bank = rom8(r);
        u16 source = rom16(r + 1), vram = rom16(r + 3), size = rom16(r + 5);
        if (vram & 0x8000) {
            unpack(source, bank, 0);
            reg8(0x2116, vram);
            reg8(0x2117, vram >> 8 & 0x7F);
            reg8(0x4304, 0x7F);
            reg16(0x4302, 0);
        } else {
            W8(0x28) = bank;
            reg8(0x4304, 0x7F);
            reg16(0x4302, 0);
            W16(0x26) = source;
            reg16(0x2116, vram);
            s16 i = (size + 1) & 0xFFFE;                /* from the end down; copies one word more than there is */
            do {
                W16(0x10000 + (u16)i) = mem16(((u32)bank << 16 | source) + (u16)i);
                i -= 2;
            } while (i >= 0);
        }
        reg8(0x4305, size);
        reg8(0x4306, size >> 8);
        reg8(0x4301, 0x18);
        reg8(0x4300, 1);
        reg8(0x420B, 1);
    }
}
NATIVE(0xBB8CB5, load_tiles, RTS, V) { load_tiles(cpu.a); cpu.v = 0; }           /* V: from the last step to the next record */
NATIVE(0xBB80B0, load_tiles_far, RTL, V) { load_tiles(cpu.a); cpu.v = 0; }

/* ---- unpacking ------------------------------------------------------------------------------------------ */

/* $BB91AF: the high nibble of every byte, and its low nibble as a high one. The original's way to shift by four. */
static void build_nibble_tables(void)
{
    for (int i = 0; i < 0x100; i++) {
        W8(0x2100 + i) = i << 4;
        W8(0x2000 + i) = i >> 4;
    }
}
NATIVE(0xBB91AF, build_nibble_tables, RTL, 0) { build_nibble_tables(); }

/* The packed data is a row of nibbles, the high one of a byte first. A byte or a longer number may begin in the middle of a byte. */
typedef struct {
    u32 source; u16 at;
    bool half;                                          /* the low nibble of `last` is still to be read */
    u8 last, previous;                                  /* bytes fetched */
} Nibbles;
static u8 nibble(Nibbles *n)
{
    n->half = !n->half;
    if (!n->half) return n->last & 15;
    n->previous = n->last;
    n->last = mem8(n->source + n->at++);
    return n->last >> 4;
}
static u8 byte(Nibbles *n) { u8 high = nibble(n); return high << 4 | nibble(n); }

/* Nobody reads the original's scratch bytes afterwards; they are kept equal because the comparison is of all memory. The original has two routines for each
 * command, one for a command in the high nibble of a byte and one for the low nibble (odd). */
static void keep_scratch(u8 command, bool odd, u8 count, u16 distance, const Nibbles *n)
{
    u16 bit = 1 << command;
    if (bit & (odd ? 0x1639 : 0x0006)) W8(0x42) = n->last;          /* odd: 0 3 4 5 9 A C, even: 1 2 */
    if (odd && command == 0xB) W8(0x42) = n->previous;
    if (odd ? bit & 0x8001 : command == 0xB) W8(0x46) = n->last;
    if (odd ? bit & 0x0408 : command == 2) W8(0x46) = n->previous;
    if (odd ? command == 3 || (command == 0 && count) : bit & 6) W8(0x3E) = n->previous << 4;
    if (command == 9 || command == 0xA) W8(0x3E) = distance;
    if (command == 0xB || command == 0xC) W16(0x40) = distance;
}

/* $BB8D91. The block: a byte that is not looked at, then the four bytes and the word (offset 5) for commands 4-8, 16 words (offset 7) for command F, the nibbles from offset $27. */
u16 unpack(u16 source, u16 bank, u16 target)
{
    u32 block = (u32)(bank & 0xFF) << 16 | source;
    ASSUME((bank & 0xFF) >= 0xC0);                      /* always from ROM, in its full banks */
    Nibbles in = { block, 0x27, false, 0, 0 };
    u16 out = target;
    u32 length = 0;
#define OUT(a) W8(0x10000 + (u16)(a))
    W16(0x34) = source; W16(0x36) = bank; W16(0x38) = target; W16(0x3A) = 0x007F;
    W16(0x32) = 0xFFFF;                                 /* the original can send the result to VRAM ($58) instead: never asked for */
    W16(0x46) = 0x2100; W16(0x48) = W16(0x44) = 0x007E; W16(0x42) = 0x2000;
    W16(0x4E) = 0x8001; W16(0x4A) = 0x8040; W16(0x3C) = W16(0x3E) = 0;
    build_nibble_tables();
    W8(0x52) = mem8(block + 1); W8(0x53) = mem8(block + 2);
    W8(0x56) = mem8(block + 3); W8(0x57) = mem8(block + 4);
    W16(0x54) = mem16(block + 5);

    for (;;) {
        bool odd = in.half;
        u8 command = nibble(&in), count = 0;
        u16 distance = 0, word;
        if (odd) W8(0x4A) = command * 4 + 0x3F;         /* the low byte of the address the original jumps to */
        else W8(0x4E) = command * 4, W8(0x46) = in.last;
        length += (u16)(out - (u16)(target + length));
        ASSUME(target + length <= 0x10000);             /* the result fits into bank $7F */
        ASSUME(command != 0xD || out >= 1);
        ASSUME(command != 0xE || out >= 2);             /* there is something to repeat */
        switch (command) {
        case 0x0:                                       /* 0 n: n bytes as they are; n = 0: the end */
            count = nibble(&in);
            if (!count) { keep_scratch(0, odd, 0, 0, &in); return out - target; }
            for (int i = count; i > 0; i--) OUT(out++) = byte(&in);
            break;
        case 0x2: OUT(out++) = byte(&in);               /* 2: two bytes as they are; 1: one */ /* fall through */
        case 0x1: OUT(out++) = byte(&in); break;
        case 0x3: case 0x4: case 0x5: {                 /* n+3 times the same byte: the next one of the data, or one of two from the head */
            count = nibble(&in) + 3;
            u8 value = command == 3 ? byte(&in) : W8(command == 4 ? 0x52 : 0x53);
            for (int i = count; i > 0; i--) OUT(out++) = value;
            break;
        }
        case 0x7: OUT(out++) = W8(0x56); break;         /* 7, 8: a byte from the head */
        case 0x8: OUT(out++) = W8(0x57); break;
        case 0x6: case 0x9: case 0xE: case 0xF:         /* a word: from the head, from n+2 back, the last one again, from the table */
            if (command == 9) distance = nibble(&in) + 2;
            ASSUME(command != 9 || distance <= (u16)(out - target));    /* what is repeated is there */
            word = command == 6 ? W16(0x54) : command == 0xF ? mem16(block + 7 + nibble(&in) * 2)
                 : W16(0x10000 + (u16)(out - (command == 9 ? distance : 2)));
            W16(0x10000 + out) = word;
            out += 2;
            break;
        case 0xA: case 0xB: case 0xC: {                 /* n+3 bytes from before: a near, a middle and a far distance */
            count = nibble(&in) + 3;
            u16 from;
            if (command == 0xA) { distance = byte(&in); from = out - count - distance; }
            else if (command == 0xB) { distance = nibble(&in) << 8; distance |= byte(&in); distance += 0x103; from = out - distance; }
            else { distance = byte(&in) << 8; distance |= byte(&in); from = out - distance; }
            ASSUME(from >= target && from < out);
            for (int i = count; i > 0; i--) OUT(out++) = OUT(from++);
            break;
        }
        case 0xD: OUT(out) = OUT(out - 1); out++; break; /* the last byte again */
        }
        keep_scratch(command, odd, count, distance, &in);
    }
#undef OUT
}
NATIVE(0xBB8D91, unpack, RTL, X) { cpu.x = unpack(cpu.x, cpu.y, cpu.a); }
NATIVE(0xBB8D9E, unpack_to_buffer, RTL, X) { cpu.x = unpack(cpu.x, cpu.y, 0); }

/* $BB91D9: before memory and VRAM are filled: no HDMA, no interrupts, picture off */
void screen_off(void)
{
    reg8(0x420C, 0);
    reg8(0x4200, 1);
    reg8(0x2100, 0x8F);
    SceneDma = 0;
}
NATIVE(0xBB91D9, screen_off, RTL, 0) { screen_off(); }

/* ---- the second set of sprite colours in $7F9650 --------------------------------------------------------- */
enum { SPRITE_COLORS = 0x19650, SPRITE_COLORS_SIZE = 0xEA8 };

/* $BB895A: from `from` to the end as they are in ROM; $BB896A: two colours that are never taken from there */
static void copy_sprite_colors(u16 from)
{
    ASSUME(from < SPRITE_COLORS_SIZE && from % 2 == 0);
    for (u16 i = from; i != SPRITE_COLORS_SIZE; i += 2) W16(SPRITE_COLORS + i) = rom16(0xFD62DC + i);
}
static void set_grey_colors(void) { W16(0x19814) = W16(0x19904) = 0x6318; }
NATIVE(0xBB895A, copy_sprite_colors, RTS, X) { copy_sprite_colors(cpu.x); cpu.x = SPRITE_COLORS_SIZE; }
NATIVE(0xBB896A, set_grey_colors, RTS, 0) { set_grey_colors(); }

/* $BB886D: all sprite palettes with their bits turned round, for stages with bit 4 in StageFlags (the picture subtracts there, probably) */
void make_inverted_palettes(void)
{
    copy_sprite_colors(0);
    set_grey_colors();
    for (u16 i = 0; i != SPRITE_COLORS_SIZE; i += 2) W16(SPRITE_COLORS + i) ^= 0xFFFF;
}
NATIVE(0xBB886D, make_inverted_palettes, RTS, 0) { make_inverted_palettes(); }
