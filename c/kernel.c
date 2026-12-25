/* The kernel, $808000-$8090FF: random numbers, pads, brightness, sprites buffer, the change of the active Kong. docs/kernel.md */
#include "game.h"
#include "kernel.h"

/* $808E53: a 32-bit shift register. The result is the new first word. */
u16 next_random(void)
{
    u16 r0 = Random0, r1 = Random1;
    u16 shifted = r1 << 1 | r0 >> 15;
    u16 middle = r0 >> 8 | r1 << 8;             /* the original reads a word at $2F: across both */
    Tmp34 = r0;
    Tmp32 = shifted;
    Random0 = middle ^ shifted;
    Random1 = r0;
    return Random0;
}
NATIVE(0x808E53, next_random, RTS, A | X | Y | N | Z) { cpu.a = next_random(); set_nz(cpu.a); }
NATIVE(0x808E4F, next_random_far, RTL, A | X | Y | N | Z) { native_next_random(); }

/* $808C32: a fixed brightness (low byte) with an optional fade (high byte: FadeStep is cleared first, then the word is written over both) */
void set_brightness(u16 brightness_and_fade)
{
    Brightness = brightness_and_fade & 0xFF;
    FadeStep = brightness_and_fade >> 8;
    FadeCount = 0;                              /* the original's stz is 16 bits wide */
}
/* X: left alone, and read: at $B4BFA2-$B4BFB6 the 32 of a palette goes through here to place_kongs(), which marks a word with it by a slip */
NATIVE(0x808C32, set_brightness, RTS, A | X) { set_brightness(cpu.a); }
NATIVE(0x808C2E, set_brightness_far, RTL, A | X) { set_brightness(cpu.a); }

/* $808C3D: once per frame. Going up it stops at 15, going down at 0. */
void run_fade(void)
{
    u8 step = FadeStep;
    if (step == 0) return;
    if (++FadeCount != (step & 0x7F)) return;
    FadeCount = 0;
    if (step & 0x80) {
        Brightness--;
        if (Brightness == 0 || (Brightness & 0x80)) { FadeStep = 0; Brightness = 0; }
    } else {
        Brightness++;
        if (Brightness > 15) { Brightness = 15; FadeStep = 0; }
    }
}
NATIVE(0x808C3D, run_fade, RTS, 0) { run_fade(); }
NATIVE(0x808C39, run_fade_far, RTL, 0) { run_fade(); }

/* $8088BA: sprites from OamPos to the end of the buffer go below the picture (y = $F0) */
void hide_unused_sprites(void)
{
    ASSUME(OamPos >= OAM_BUFFER && OamPos <= 0x400 && OamPos % 4 == 0);     /* all who write sprites start at $0200 and add 4 */
    for (u16 p = OamPos; p != 0x400; p += 4) W16(p) = 0xF0FF;
}
NATIVE(0x8088BA, hide_unused_sprites, RTS, 0) { hide_unused_sprites(); cpu.db = 0x80; }

/* $8088B4 */
NATIVE(0x8088B4, hide_unused_sprites_far, RTL, 0) { hide_unused_sprites(); }

/* $8088AB */
void hide_all_sprites(void) { OamPos = OAM_BUFFER; hide_unused_sprites(); }
NATIVE(0x8088AB, hide_all_sprites, RTL, 0) { hide_all_sprites(); cpu.db = 0x80; }

/* $808889: only the Kong who is played can be touched (field $30: by what) */
void mark_active_kong(void)
{
    W16(ActiveKong + 0x30) = 0x1E;
    W16(OtherKong + 0x30) = 0;
}
NATIVE(0x808889, mark_active_kong, RTS, A | X) { ASSUME(ActiveKong < 0x1F00 && OtherKong < 0x1F00); mark_active_kong(); cpu.a = 0; }   /* both are Kongs' blocks; set_active_kong() is the only caller */

/* $80883B: 0 = the first Kong is played, anything else = the second */
void set_active_kong(u16 index)
{
    bool second = index != 0;
    ActiveKong      = second ? KONG2 : KONG1;
    ActiveKongState = second ? KONG2_STATE : KONG1_STATE;
    OtherKong       = second ? KONG1 : KONG2;
    OtherKongState  = second ? KONG1_STATE : KONG2_STATE;
    ActiveKongIndex = second;
    ActiveKongNumber = second + 1;
    mark_active_kong();
}
NATIVE(0x808837, set_active_kong_far, RTL, X) { set_active_kong(!cpu.z); }      /* the caller has just loaded A */
NATIVE(0x80883B, set_active_kong, RTS, X) { set_active_kong(!cpu.z); }

/* $80889C: the other one's turn */
void swap_active_kong(void) { set_active_kong(ActiveKongIndex ^ 1); }
NATIVE(0x80889C, swap_active_kong_far, RTL, 0) { swap_active_kong(); }
NATIVE(0x8088A0, swap_active_kong, RTS, 0) { swap_active_kong(); }

/* $80895F: size bytes from ROM or WRAM to VRAM at the address set before */
void copy_to_vram(u16 source, u8 bank, u16 size)
{
    ASSUME((bank & 0x40) || source >= 0x8000);  /* from ROM or a buffer in $7E/$7F, never from the registers or the stack of bank 0 */
    ASSUME((bank & 0x7E) == 0x7E || source + (size ? size : 0x10000) <= 0x10000);  /* ... and never round the end of a ROM bank */
    ASSUME(bank != 0x7E || (source >= 0x200 && size != 0 && source + size <= 0x10000));     /* ... and never over the stack */
    reg16(0x4302, source);
    reg16(0x4305, size);
    reg16(0x4300, 0x1801);
    reg8(0x4304, bank);
    reg8(0x420B, 1);
}
NATIVE(0x808963, copy_to_vram, RTS, 0) { copy_to_vram(cpu.a, cpu.x, cpu.y); cpu.x &= 0xFF; cpu.y &= 0xFF; }
NATIVE(0x80895F, copy_to_vram_far, RTL, 0) { copy_to_vram(cpu.a, cpu.x, cpu.y); }

/* $8088A8 */
u16 level_number(void) { return LevelNumber; }
NATIVE(0x8088A8, level_number, RTL, A | N | Z) { cpu.a = level_number(); set_nz(cpu.a); }

/* $808C13: called with a number in A where the game finds something wrong (5: a frame's uploads were not ready in time, $0F: a constant of the start is not what it was).
 * Nothing is left of it but the return: probably a stop for the developers. */
void report_fault_number(u16 number) { (void)number; }
NATIVE(0x808C13, report_fault_number, RTL, A | X | Y | C) { report_fault_number(cpu.a); }      /* all registers are as they were: the callers go on with them */

/* $808DFB, $808FFB: two more that are empty: after each Kong is put at his place ($808D8A), and before a game begins or is loaded ($808EEA, $808F04).
 * Probably hooks of the development, too. */
void kong_placed_hook(void) { }
NATIVE(0x808DFB, kong_placed_hook, RTS, 0) { kong_placed_hook(); }
void game_begins_hook(void) { }
NATIVE(0x808FFB, game_begins_hook, RTS, 0) { game_begins_hook(); }

/* $808B6F: reads a word six times and does nothing with it: a pause. $808B5F calls it 65536 times after the buttons of a code (table $808B7C) were held
 * one after the other, before it leaves the level; that way was never seen running. */
void short_delay(u16 at) { (void)W16(at); }
NATIVE(0x808B6F, short_delay, RTS, A | X) { short_delay(cpu.x); cpu.y = W16(cpu.x); }       /* A counts the calls, X is the place in the table */
