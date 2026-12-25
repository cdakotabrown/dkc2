/* What the title, the logos and the menus have in common, $80AF83-$80B5F9: pads, tiles, random numbers, the zoom of the Rare logo, the title's picture.
 * docs/title.md */
#include "title.h"
#include "kernel.h"
#include "loader.h"

enum { BGMODE = 0x2105, BG1SC = 0x2107, BG12NBA = 0x210B, BG1HOFS = 0x210D, BG1VOFS, BG2HOFS, BG2VOFS, VMAIN = 0x2115, VMADD = 0x2116, VMDATA = 0x2118,
       M7A = 0x211B, M7B, M7C, M7D, TM = 0x212C, CGWSEL = 0x2130, JOYSER0 = 0x4016, JOYSER1 = 0x4017, HVBJOY = 0x4212, JOY1 = 0x4218, JOY2 = 0x421A };

/* ---- tiles -------------------------------------------------------------------------------------------------
 * A rectangle of tiles in ROM: a byte for its width, one for its height, then its words, row by row. */

/* $80AF83: into a tile map of 32 columns. ToVram is left on the row below. */
void draw_tiles(u16 vram, u32 rectangle)
{
    ASSUME(rectangle >> 16 == 0xED);                    /* where the menus' rectangles are: every caller loads Y with it */
    Tmp34 = rectangle;
    W16(0x36) = rectangle >> 16;
    W16(0x38) = mem8(rectangle);                        /* width */
    W16(0x3A) = mem8(rectangle + 1);                    /* rows left */
    ToVram = vram;
    u16 at = 2;
    do {
        reg16(VMADD, ToVram);
        u16 left = W16(0x38);
        do { reg16(VMDATA, mem16(rectangle + at)); at += 2; } while (--left);
        ToVram += 32;
    } while (--W16(0x3A));
}
NATIVE(0x80AF83, draw_tiles, RTS, 0) { draw_tiles(cpu.a, (cpu.y & 0xFF) << 16 | cpu.x); W16(0x36) = cpu.y; }

/* $80AFBA: the same for the map of mode 7: 128 columns, bytes, and these are only the low bytes of VRAM (VMAIN = 0; the high ones are pixels). At ToVram. */
static void draw_mode7_tiles(u32 rectangle)
{
    ASSUME(rectangle >> 16 == 0xF5);                    /* there is one: the Rare logo ($80916F) */
    Tmp34 = rectangle;
    W16(0x36) = rectangle >> 16;
    reg8(VMAIN, 0);
    W16(0x38) = mem16(rectangle);                       /* width in $38, height in $39 */
    W8(0x3A) = 0;
    u16 at = 2;
    do {
        reg16(VMADD, ToVram);
        u16 left = W8(0x38);
        do reg8(VMDATA, mem8(rectangle + at++)); while (--left);
        ToVram += 128;
    } while (--W16(0x39));
    reg8(VMAIN, 0x80);
}
NATIVE(0x80AFBA, draw_mode7_tiles, RTS, 0) { draw_mode7_tiles((cpu.x & 0xFF) << 16 | cpu.a); W16(0x36) = cpu.x; }

/* $80B109: $800 bytes of zeros. The zero that the DMA reads again and again is a byte of this very routine: the low byte of `lda #$0800`. */
void clear_tile_map(u16 vram)
{
    enum { A_ZERO = 0xB116 };
    reg16(VMADD, vram);
    reg16(0x4302, A_ZERO);
    reg16(0x4308, A_ZERO);
    reg16(0x4305, 0x0800);
    reg16(0x4300, 0x1809);
    reg8(0x4304, 0);
    reg8(0x420B, 1);
}
NATIVE(0x80B109, clear_tile_map, RTS, 0) { clear_tile_map(cpu.a); }

/* $80B560: the title. Pictures: layer 1 the title (4 bits), layer 2 is not on; 13 sprite tiles of the sparkles */
void set_up_title_picture(void)
{
    reg16(BGMODE, 0x0001);
    reg16(TM, 0x1001);
    reg16(BG12NBA, 0x0024);
    reg16(CGWSEL, 0x0102);
    reg16(BG1SC, 0x4C1C);
    for (u16 r = BG1HOFS; r <= BG2HOFS; r += 2) { reg8(r, 0); reg8(r, 0); }
    for (u16 r = BG1VOFS; r <= BG2VOFS; r += 2) { reg8(r, 0xFF); reg8(r, 0xFF); }     /* line -1: the first line of a picture is never shown */
    unpack(0x0997, 0xED, 0);
    reg16(VMADD, 0x4000);
    copy_to_vram(0, 0x7F, 0x6400);
    unpack(0x02A1, 0xED, 0);
    reg16(VMADD, 0x1C00);
    copy_to_vram(0, 0x7F, 0x0700);
    reg16(VMADD, 0);
    copy_to_vram(0x0C01, 0xC0, 0x01A0);
    load_palette_from(0x26AE, 0x40, 0);
}
NATIVE(0x80B560, set_up_title_picture, RTS, 0) { set_up_title_picture(); }

/* ---- pads ---------------------------------------------------------------------------------------------- */

static void forget_pad1(void) { PadHeld1 = PadPressed1 = 0; }
static void forget_pad2(void) { PadHeld2 = PadPressed2 = 0; }
static void read_out(u16 port) { for (int i = 0; i < 16; i++) regr8(port); }

/* $80AFFE: a pad has 0 in the last four of its 16 bits, and answers 1 when it is read on after them. Whatever does neither is no pad: no buttons. */
static void drop_what_is_no_pad(void)
{
    NoSecondPad = 0;
    if (PadHeld1 & 7) { read_out(JOYSER0); forget_pad1(); }
    else if (!(regr8(JOYSER0) & 1)) forget_pad1();

    if (PadHeld2 & 7) { read_out(JOYSER1); forget_pad2(); NoSecondPad++; }
    else if (!(regr8(JOYSER1) & 1)) { forget_pad2(); NoSecondPad++; }
}
NATIVE(0x80AFFE, drop_what_is_no_pad, RTS, 0) { drop_what_is_no_pad(); }

/* $80B0DB: in a menu both players may press */
static void join_pads(void)
{
    PadHeld1 |= PadHeld2;
    PadPressed1 |= PadPressed2;
}
NATIVE(0x80B0DB, join_pads, RTS, 0) { join_pads(); }

/* $80B061: the kernel's ReadPads for these screens. It does not keep what was released. */
static u16 joy1(void) { u8 low = regr8(JOY1); return low | regr8(JOY1 + 1) << 8; }
static u16 joy2(void) { u8 low = regr8(JOY2); return low | regr8(JOY2 + 1) << 8; }
void read_menu_pads(void)
{
    while (rd8(HVBJOY) & 1) {}                          /* the automatic read is still going on. rd8: the clock has to go on, too */
    PadPressed1 = (joy1() ^ PadHeld1) & joy1();
    PadHeld1 = joy1();
    PadPressed2 = (joy2() ^ PadHeld2) & joy2();
    PadHeld2 = joy2();
    drop_what_is_no_pad();

    u16 pad = 0;                                        /* 0 or 2: whose pad is PadHeld */
    if (TwoPlayerMode == 2) { ASSUME(TwoPlayerTurn < 2); pad = TwoPlayerTurn * 2; }
    else if (TwoPlayerMode == 1) pad = ActiveKongNumber & 2;
    PadHeld = W16(0x0502 + pad);
    PadPressed = W16(0x0506 + pad);
    if (TwoPlayerMode == 1 || TwoPlayerMode == 2) join_pads();
}
NATIVE(0x80B061, read_menu_pads, RTS, 0) { read_menu_pads(); }

/* ---- random numbers ------------------------------------------------------------------------------------ */

/* $80B13E: another generator than the kernel's on the same four bytes. The result is one byte. */
u8 title_random(void)
{
    u8 a = W8(0x2E), b = W8(0x2F), c = W8(0x30), d = W8(0x31);
    W8(0x2E) = b ^ (u8)(c << 2 | b >> 7 << 1 | c >> 7);
    W8(0x2F) = c ^ d;
    W8(0x30) = a;
    W8(0x31) = b;
    return W8(0x2E);
}
NATIVE(0x80B13E, title_random, RTS, A | X) { cpu.a = (cpu.a & 0xFF00) | title_random(); }

/* ---- the zoom of the logo: mode 7 with a scale for each direction and an angle ---------------------------
 * $7A scale of y, $7C scale of x, 1/256: larger = smaller picture. $84 angle, 256 = once round; nobody sets it, so the logo does not turn.
 * $7E D, $80 C, $82 B, $86 A of the matrix. */
enum { SINES = 0x80B217 };                              /* 256 signed bytes: 128 * sine, but 127 where it would be 128 */

/* $80B20C, $80B209: false = it is 1, for which the table has no value */
static bool below_one(u8 angle, s8 *sine)
{
    if (angle == 0x40) return false;
    *sine = rom8(SINES + angle);
    return true;
}
static void sine_result(u8 angle)
{
    s8 sine = 0x40;                                     /* the angle itself is left there; the callers do not look at it */
    bool below = below_one(angle, &sine);
    if (below) cpu.x = angle;
    cpu.a = (cpu.a & 0xFF00) | (u8)sine;
    cpu.c = !below;
}
NATIVE(0x80B20C, sine, RTS, AL | X | Y | C) { sine_result(cpu.a); }
NATIVE(0x80B209, cosine, RTS, AL | X | Y | C) { sine_result(cpu.a + 0x40); }

/* $80B1CF, $80B1EC: multiplied by the picture chip */
static u16 times_sine(u16 scale, u8 angle)
{
    reg8(M7A, scale);
    reg8(M7A, scale >> 8);
    s8 sine;
    if (!below_one(angle, &sine)) return scale;
    reg8(M7B, sine);
    return (s16)scale * sine >> 7;
}
static u16 times_cosine(u16 scale, u8 angle) { return times_sine(scale, angle + 0x40); }
static void scale_result(u16 v) { cpu.y = v & 0xFF; cpu.x = v >> 8; }
NATIVE(0x80B1CF, times_sine, RTS, X | Y) { scale_result(times_sine(cpu.x << 8 | cpu.y, cpu.a)); }
NATIVE(0x80B1EC, times_cosine, RTS, X | Y) { scale_result(times_cosine(cpu.x << 8 | cpu.y, cpu.a)); }

/* $80B18E */
static void make_matrix(void)
{
    u8 angle = W8(0x84);
    W16(0x86) = times_cosine(W16(0x7C), angle);
    W16(0x82) = times_sine(W16(0x7C), angle);
    W16(0x80) = -times_sine(W16(0x7A), angle);
    W16(0x7E) = times_cosine(W16(0x7A), angle);
}
NATIVE(0x80B18E, make_matrix, RTS, 0) { make_matrix(); }

/* $80B15E */
static void set_zoom(void)
{
    make_matrix();
    static const u8 word[4] = { 0x86, 0x82, 0x80, 0x7E };
    for (int i = 0; i < 4; i++) { reg8(M7A + i, W8(word[i])); reg8(M7A + i, W8(word[i] + 1)); }
}
NATIVE(0x80B15E, set_zoom, RTL, 0) { set_zoom(); }
