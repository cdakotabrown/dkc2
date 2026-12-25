/* The original's memory as the readable C sees it. Rules: docs/PORT.md.
 * The C keeps no state of its own: everything lives in the console's memory (snes, pc/src/snes.h), so that the original's routines and the C
 * can take turns, and saved states, rewind and the comparison with the original keep working. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"
#include "snes.h"

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;

/* WRAM by its offset ($0000-$1FFFF); 16-bit values may lie at odd addresses */
typedef struct { u16 v; } __attribute__((packed, may_alias)) u16_any;
#define W8(a)  (snes.wram[(a) & 0x1FFFF])
#define W16(a) (((u16_any *)&snes.wram[(a) & 0x1FFFF])->v)
#define SRAM16(a) (((u16_any *)&snes.sram[(a) & 0x7FF])->v)

/* ROM (or anything else) by its CPU address */
static inline u8  rom8(u32 a)  { ROM_WATCH_WHO(ROM_BY_C); ROM_WATCH(a & 0x3FFFFF); ROM_WATCH_WHO(ROM_BY_DMA); return snes.rom[a & 0x3FFFFF]; }
static inline u16 rom16(u32 a) { return (u16)(rom8(a) | rom8(a + 1) << 8); }
static inline u32 rom24(u32 a) { return rom16(a) | (u32)rom8(a + 2) << 16; }
static inline u8  mem8(u32 a)  { return bus_read(a & 0xFFFFFF); }                /* a pointer that may go anywhere */
static inline u16 mem16(u32 a) { u8 lo = mem8(a); return (u16)(lo | mem8(a + 1) << 8); }

/* hardware registers: the order of the writes is compared */
static inline void reg8(u16 r, u8 v)   { bus_write(r, v); }
static inline void reg16(u16 r, u16 v) { bus_write(r, v & 0xFF); bus_write(r + 1, v >> 8); }
static inline u8   regr8(u16 r)        { return bus_read(r); }

/* ---- a routine of the original in C ---------------------------------------------------------------------
 *
 *   NATIVE(0x808C32, set_brightness, RTS, 0) { set_brightness(cpu.a); }
 *
 * at the start of a line, below the C function: address, name, how it returns (RTS, RTL or OBJ), and which registers carry a RESULT. The body moves the
 * registers into arguments and results back. tools/stage.py finds these lines by itself, and the program calls the body in place of the
 * original wherever the game enters that address. S, D, DB and the M/X widths are always compared, A/X/Y and flags only if named: name
 * everything a caller uses. */
enum { OBJ = 0 /* jml [$05A9]: the end of an object's routine */, RTS = 2, RTL = 3,
       JMP = 8 /* never returns: ends with leave_to() */, RTS_OR_JMP = 10, RTL_OR_JMP = 11 /* returns, or ends with leave_to() */ };
enum { A = 1, X = 2, Y = 4, C = 8, Z = 16, N = 32, V = 64, AL = 128 /* the low byte of A only */ };
#define NATIVE(addr, name, ret, results) void native_##name(void)

/* ---- routines that do not return (docs/kernel.md, "Routines that leave") ----------------------------------
 *
 *   NATIVE(0x80B3D7, open_title, JMP, 0) { open_title(); }        ... and in open_title():  cpu.a = TITLE_FRAME; leave_to(SET_MODE_AND_WAIT);
 *
 * A set-up or a frame's program does its work and then goes on at a fixed place of the original: the end of the frame, another set-up. leave_to() ends
 * the C there, however deep in C functions it is called, and the game goes on at `place` with the registers and the stack as the C left them. `place`
 * is a leaving place: one of the list in pc/src/native.c (each with its reason), the instruction before a `wai`, or the start of another JMP routine.
 * The comparison runs the original to the first leaving place it reaches; the C must reach the same one with the same S, memory and hardware writes.
 * A JMP routine has no results: the fourth field of its line names the registers it TAKES, and those are what is compared when another routine leaves
 * to it. For RTS_OR_JMP and RTL_OR_JMP the field names the results of a return, as ever.
 * original() of a routine that leaves instead of returning ends the C in the same way, at the place the original got to. */
__attribute__((noreturn)) void leave_to(u32 place);
/* A call that may leave, or leaves for sure: the original has the call's return address on the stack then, and what lies above S at the leaving place is
 * compared. `at` is the address of the original's jsr or jsl; after a call that came back, returned_near() or returned_far() take it off again. */
static inline void call_near(u32 at) { push16((u16)(at + 2)); }
static inline void call_far(u32 at)  { push8(at >> 16); push16((u16)(at + 3)); }
static inline void returned_near(void) { cpu.s += 2; }
static inline void returned_far(void)  { cpu.s += 3; }

/* call a routine that is still the original's (RTS: jsr, RTL: jsl, OBJ: a jump to one that ends with jml [$05A9]). Registers go in and out through cpu. It must return, and must not wait for a frame. */
void original(u32 addr, int ret);
/* the same for a call that may leave: `at` is the address of the original's jsr or jsl, whose return address is then on the stack as in the original */
void original_at(u32 at, u32 addr, int ret);

/* What the game always keeps to, with the reason in a comment beside it: "the sprite pointer is inside the buffer". In the check, invented values
 * that break it do not count; a real call that breaks it is reported as a failure. Never use it to hide a difference. */
void native_assume(const char *what, const char *file, int line);
#define ASSUME(cond) do { if (!(cond)) native_assume(#cond, __FILE__, __LINE__); } while (0)

/* flags for results */
static inline void set_nz(u16 v) { cpu.n = v >> 15; cpu.z = v == 0; }

/* ---- memory everybody uses (names: cfg/ram.d/, docs/kernel.md) ---------------------------------------- */
#include "ram.h"
#endif
