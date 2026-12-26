/* Readable C (c/) in place of the original's routines, and the check that both do the same.
 *
 * NATIVE=1      every routine that has a NATIVE line runs as C.
 * NATIVE=check  the original stays in charge. When it enters such a routine: the original is run first, instruction by instruction, to its return;
 *               the machine is put back; the C runs on the same state; then ALL of WRAM, SRAM, VRAM, CGRAM, OAM, the picture and DMA registers, S, D,
 *               DB, the widths, the named results, and every write to the hardware in its order must be equal. Only stack bytes below the routine's
 *               own stack pointer are left out: nothing can read them but the next push, and a routine of the original that the C calls while
 *               they are in use. For the object loop (STACK_SEEN_AT below) they are therefore compared at the moment it is entered: S and every
 *               byte above it. Other routines called with original() have a made-up return address there (0xFFFE) and are not compared in
 *               this way: see original_at(). The game goes on with the original's result.
 * NATIVE_FUZZ=n after a real call, n more with 1 to 4 of the values changed that the original READ from WRAM or got in A, X, Y. States on which the
 *               original itself fails (crash, no return within the limit) are counted as "impossible", not as passed.
 * Works without cycle timing only (--enhanced): C takes no time.
 *
 * Routines that leave (JMP, RTS_OR_JMP, RTL_OR_JMP in the NATIVE line): the C ends with leave_to(place). In the comparison the original runs to the
 * first LEAVING PLACE it reaches (or, for the mixed kinds, to its return), and the place is compared like S and everything else. Leaving places
 * are: LEAVE_AT below, each last instruction of a frame's logic (the generated logic_done_at: the instruction before a `wai`), and the entry of every
 * NATIVE line of the kind JMP. None of them ever comes back to the code that reached it. Of the stack only what lies above the S at the leaving
 * place is compared. The pads (JOY1L) are taken once, by the original, and the C and the invented runs get the same ones. */
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef _WIN32       /* the comparison (NATIVE=check) is for Linux: here only so much that the file compiles */
#define sigjmp_buf jmp_buf
#define sigsetjmp(b, s) setjmp(b)
#define siglongjmp longjmp
#define SIGALRM 14
#define alarm(n) ((void)0)
#endif
#include "cpu.h"
#include "snes.h"
#include "native.h"

int native_mode;
int bus_watch;
static uint8_t *is_native;                  /* by ROM offset: 1 = a NATIVE line, 2 = a leaving place, 4 = an entry of STACK_SEEN_AT; a quick look before the table */
enum { LEAVES = 8 };                        /* in Native.ret: the routine may end with leave_to(); the low bits are the bytes of its return address (0: none) */
/* Leaving places that are no entry of a JMP routine and no end of a frame's logic. Code that gets there never returns to who called it. */
static const struct { uint32_t at; uint8_t takes; } LEAVE_AT[] = {     /* takes: registers the place reads (1 = A, as in the NATIVE lines); they are compared */
    {0x8085E4, 0},  /* Restart: screen off, all memory cleared (which drops the stack), then the logos */
    {0x80862A, 0},  /* EndOfFrame: counts the frame, then sleeps (wai $808652); the next picture's NMI goes on at ($20) with a new stack */
    {0x808C80, 1},  /* phk, plb, then WaitForFrame */
    {0x808C82, 1},  /* WaitForFrame: A becomes ($20), then the sleep at $808C9B */
    {0x808C84, 0},  /* the same without setting ($20) */
    {0x808C9E, 1},  /* SetModeAndWait: A becomes ($24), sprites are sent, then EndOfFrame */
    {0x808CA2, 0},  /* the same without setting ($24): where the frame programs end */
    {0x808F04, 0},  /* a saved game goes on: the save buffer is read, then OpenMap */
    {0x8097CD, 0},  /* OpenPlayerChoice, a set-up: ends in WaitForMenuFrame */
    {0x809C90, 16}, /* the end of the choice of players' frame: `bne` after `cmp #$8201` (Z): the new game $808EEA, or the sleep at $809C96 */
    {0x80A49C, 1},  /* the end of the second ending's frame: A becomes ($20), then the sleep at $80A49E */
    {0x80A5F1, 0},  /* OpenFileMenu, a set-up: ends in WaitForFrame */
    {0x80AB76, 1},  /* the end of the file menu's frame: A becomes ($20), then the sleep at $80AB78 */
    {0x80B0EE, 1},  /* WaitForMenuFrame: A becomes ($20), then the sleep at $80B106 (title, copyright, file menu) */
    {0x80B6B5, 0},  /* the end of the copyright screen's frame: at brightness 0 on to the title ($8085EF), otherwise the sleep at $80B6BE */
    {0xB5D56D, 16}, /* the end of the frame of K. Rool's fall: `bne` on the brightness (Z): the talk after it, or the sleep at $B5D57D */
    {0xB4B31A, 0},  /* `stp`: a level reported a way between two places that no road joins (c/level_report.c, docs/TRAPS.md) */
    {0xB5CFF6, 1},  /* StartMapFrames: A is the frame of the next pictures; waits for the end of a vblank, turns the NMI on and sleeps */
    {0xB5CDFD, 1},  /* OpenMap: A is the map's number; clears the level's memory and ends in a map's set-up, which waits */
    {0xBBBFB9, 0},  /* out of a level into a bonus room that has a text first: ($20) = $8CC9, the talk screens' frame, and the sleep at $BBBFBE */
    {0xBBBDC4, 0},  /* out of a level to the map (select in the pause, the pause's code): ends in OpenMap $B5CDFD, which starts the stack anew */
};
/* Routines that stay the original's and whose code can read the stack ABOVE the stack pointer they are entered with: what the C has pushed before it
 * calls them. After the call those bytes lie below the C routine's own S and are not compared at its end (the original has the return addresses of
 * its inner calls there, the C has none), so they are compared at the moment of the entry: each time the original's run and the C's run get to such
 * an address, S and every byte from S+1 to the end of the stack page must be equal, and both must get there equally often. The address must not be
 * a NATIVE line's (the C would call its own function and never get to the original's entry). */
static const uint32_t STACK_SEEN_AT[] = {
    0xB38007,       /* ObjLoop: every object's routine runs under it (jmp (table,x), back by jml [$05A9]) with the loop's S. An object's code looks at
                     * what its caller left on the stack: seen at Klubba's (docs/shop.md, "The stack under the object loop"), and a routine that drops
                     * its caller (`pla`, `jml [$05A9]`) or ends the frame from inside uses the return addresses there. The C calls it with
                     * original_at(at, 0xB38007, RTL): `at` and what is pushed before it are the C's claim about the original's stack. */
};
typedef struct { uint32_t at; uint16_t s; uint16_t n; uint8_t above[256]; } Entered;
#define NENTERED 64
static Entered entered[2][NENTERED]; static int entered_n[2], entered_side = -1;       /* 0: the original's run, 1: the C's, -1: no comparison runs */
static void note_entered(uint32_t pc)
{
    if (entered_side < 0) return;
    if (entered_n[entered_side] >= NENTERED) cpu_fail("check: more entries of a routine whose stack is compared than can be kept", pc);    /* a failure, never a shorter comparison */
    Entered *e = &entered[entered_side][entered_n[entered_side]++];
    e->at = pc & 0x3FFFFF; e->s = cpu.s; e->n = 0xFF - (cpu.s & 0xFF);        /* to the end of the page S is in: the stack page in every real call */
    for (int i = 0; i < e->n; i++) e->above[i] = snes.wram[(cpu.s + 1 + i) & 0x1FFFF];
}
extern const uint32_t logic_done_at[]; extern const int logic_done_count;       /* generated (tools/recomp.py): the last instruction before each sleep */
static jmp_buf *leave_jmp;                  /* the innermost C in progress that may leave */
static uint32_t left_at;
static int c_left;                          /* the last run_c ended with a leave */
typedef struct { unsigned long calls, forced, checked, changed, fuzzed, impossible, fails; uint8_t off; } Stat;
static Stat *stat;
static unsigned long samples = 400, fuzz_n, force_n;
static uint32_t rng = 12345;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

/* ---- what the bus tells ---- */
#define NREADS 4096
static uint32_t reads[NREADS]; static int nreads;
static uint8_t read_seen[0x20800];                                      /* from 0x20000 on: the battery memory */
typedef struct { uint32_t a; uint8_t v; } Wr;
#define NWR 200000
static Wr *wr_log[2]; static int wr_n[2], wr_side;
void bus_note_read(uint32_t a) { if (!read_seen[a] && nreads < NREADS) { read_seen[a] = 1; reads[nreads++] = a; } }
void bus_note_write(uint32_t a, uint8_t v) { if (wr_n[wr_side] >= NWR) cpu_fail("check: more hardware writes than can be kept", g_pc); wr_log[wr_side][wr_n[wr_side]] = (Wr){a, v}; wr_n[wr_side]++; }

/* the answers of the sound CPU: the C gets the ones the original got (bus_watch 8) */
#define NPORTS 1000000
static uint8_t ports[NPORTS]; static int nports, port_at;
int bus_port_read(uint8_t *v, int have)
{
    if (have) {
        if (nports >= NPORTS) cpu_fail("check: more answers of the sound CPU than can be kept", g_pc);     /* a failure, never a shorter comparison */
        ports[nports++] = *v;
        return 0;
    }
    if (!(bus_watch & 8)) return 0;
    if (port_at >= nports) cpu_fail("check: the C reads the sound ports more often than the original", g_pc);
    *v = ports[port_at++];
    return 1;
}

/* The pads. A read of JOY1L takes the next line of a replay, so only one run may really read: the original's run on the game's own state. What it
 * got is kept in a queue; the C and the runs with invented values get the same. If the comparison could not be made, the game itself, which then
 * runs the routine once more, takes them from the queue, too. */
enum { JOY_PLAIN, JOY_LIVE, JOY_REPEAT };
static int joy_mode, joy_n, joy_game, joy_from, joy_at;
static uint16_t joy_q[64][2];
extern void (*joy_read_hook)(void);
static void joy_take(int i) { snes.joy[0] = joy_q[i][0]; snes.joy[1] = joy_q[i][1]; }
int bus_joy_read(void)
{
    if (joy_mode == JOY_LIVE) {
        if (joy_at < joy_n) joy_take(joy_at);
        else {
            if (joy_n >= 64) cpu_fail("check: more reads of the pads than can be kept", g_pc);
            joy_read_hook();
            joy_q[joy_n][0] = snes.joy[0]; joy_q[joy_n][1] = snes.joy[1]; joy_n++;
        }
        joy_at++;
        return 1;
    }
    if (joy_mode == JOY_REPEAT) { if (joy_at < joy_n) joy_take(joy_at++); return 1; }
    if (!bus_watch && joy_game < joy_n) { joy_take(joy_game++); return 1; }      /* the game itself, after a comparison that could not be made */
    return 0;
}

/* ---- the machine, saved and put back ---- */
typedef struct { Snes s; Cpu c; uint64_t mclk, next_event; uint32_t pc; } Machine;
static Machine before, truth;
static void keep(Machine *m) { m->s = snes; m->c = cpu; m->mclk = mclk; m->next_event = next_event; m->pc = g_pc; }
static void put(const Machine *m) { snes = m->s; cpu = m->c; mclk = m->mclk; next_event = m->next_event; g_pc = m->pc; }

static sigjmp_buf out;
static volatile int guarded; static const char *why; static char why_buf[128];
extern int (*cpu_fail_hook)(const char *what, uint32_t pc);
static int on_cpu_fail(const char *what, uint32_t pc)
{
    if (!guarded) return 0;
    snprintf(why_buf, sizeof why_buf, "%s at $%06X", what, pc); why = why_buf;
    siglongjmp(out, 1);
}
static void on_signal(int sig)
{
    if (!guarded) { signal(sig, SIG_DFL); raise(sig); return; }
    why = sig == SIGALRM ? "no end within a second" : "memory fault"; siglongjmp(out, 1);
}

static const Native *find(uint32_t pc)
{
    int lo = 0, hi = native_count - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (native_table[m].addr == pc) return &native_table[m]; if (native_table[m].addr < pc) lo = m + 1; else hi = m - 1; }
    return NULL;
}
static uint32_t return_address(int ret)     /* of the routine just entered */
{
    if (ret == 0) return (snes.wram[0x5A9] | snes.wram[0x5AA] << 8 | (uint32_t)snes.wram[0x5AB] << 16);   /* objects: jml [$05A9] */
    uint16_t r = snes.wram[(cpu.s + 1) & 0x1FFF] | snes.wram[(cpu.s + 2) & 0x1FFF] << 8;
    uint8_t k = ret == 3 ? snes.wram[(cpu.s + 3) & 0x1FFF] : cpu.k;
    return (uint32_t)k << 16 | (uint16_t)(r + 1);
}
void leave_to(uint32_t place)               /* called by the C: the game goes on at a leaving place */
{
    if (!leave_jmp) cpu_fail("leave_to() in a routine whose NATIVE line does not say JMP", place);
    if (!is_native || !(is_native[place & 0x3FFFFF] & 2)) cpu_fail("leave_to(): not a leaving place", place);
    left_at = place;
    longjmp(*leave_jmp, 1);
}
/* which registers and flags are compared (and kept from NATIVE_POISON) after a routine: its results if it returned; if it left, what the leaving
 * place takes: for the entry of a JMP routine that is the fourth field of its NATIVE line, which names arguments there, as it has no results. */
static int named_at(const Native *n, int left, uint32_t place)
{
    if (!left) return n->results;
    for (unsigned i = 0; i < sizeof LEAVE_AT / sizeof *LEAVE_AT; i++) if (LEAVE_AT[i].at == place) return LEAVE_AT[i].takes;
    const Native *to = find(place);
    return to && to->ret == LEAVES ? to->results : 0;
}
static void run_c(const Native *n)
{
    if (!(n->ret & LEAVES)) {
        uint32_t back = return_address(n->ret);
        n->fn();
        cpu.s += n->ret; cpu.k = back >> 16; g_pc = back;
        return;
    }
    /* may leave: leave_to(), or a leaving place met by original(), comes back here from any depth. The C keeps no state of its own, so the C
     * functions in between can be dropped as the original drops its return addresses. */
    int stack = n->ret & 3, mode = native_mode, watch = bus_watch;
    uint32_t back = stack ? return_address(stack) : 0;
    jmp_buf here, *outer = leave_jmp;
    leave_jmp = &here;
    if (setjmp(here)) {
        leave_jmp = outer; native_mode = mode; bus_watch = watch;
        cpu.k = left_at >> 16; g_pc = left_at; c_left = 1;
        return;
    }
    c_left = 0;
    n->fn();
    leave_jmp = outer; c_left = 0;
    if (!stack) cpu_fail("the C returns, but its NATIVE line says JMP: it must end with leave_to()", n->addr);
    cpu.s += stack; cpu.k = back >> 16; g_pc = back;
}
/* the original, one instruction after the other, to its return; 0 = it did not come back */
uint8_t *native_cover;                      /* by ROM offset: instructions of the original that ran in a comparison (NATIVE_COVER=file) */
static int new_path;                        /* the last run reached some for the first time */
static int run_original(const Native *n, unsigned long limit)
{
    new_path = 0;
    int leaves = n->ret & LEAVES, returns = !leaves || (n->ret & 3);
    uint32_t back = returns ? return_address(n->ret & 3) : 0; uint16_t s = cpu.s + (n->ret & 3);
    g_pc = n->addr; cpu.k = n->addr >> 16;
    for (unsigned long i = 0; i < limit; i++) {
        if (g_pc & 0x8000 || (g_pc >> 16 & 0x7F) >= 0x40) {
            uint8_t *c = &native_cover[g_pc & 0x3FFFFF];
            if (!*c) *c = new_path = 1;
            if (is_native[g_pc & 0x3FFFFF] & 4) note_entered(g_pc);
        }
        interp_one();
        if (returns && cpu.s == s && g_pc == back) return 1;
        if (leaves) {
            if (is_native[g_pc & 0x3FFFFF] & 2) return 2;
            if (snes.rom[g_pc & 0x3FFFFF] == 0xCB) {        /* never sleep inside a comparison: a way to a wai that passes no leaving place */
                snprintf(why_buf, sizeof why_buf, "the original gets to the wai at $%06X past all leaving places", g_pc); why = why_buf;
                return 0;
            }
        }
    }
    why = leaves ? "no leaving place reached" : "no return";
    return 0;
}

void original(uint32_t addr, int ret)       /* called by the C: a routine that has not been ported */
{
    int mode = native_mode, watch = bus_watch; uint16_t s = cpu.s; uint8_t k = cpu.k;
    if (mode == NATIVE_CHECK) native_mode = NATIVE_OFF;
    cpu.k = addr >> 16;
    if (ret == 3) push8(k);
    uint32_t back;
    if (ret == 0) back = return_address(0);     /* OBJ: no return address on the stack, it ends with jml [$05A9] */
    else { push16(0xFFFE); back = (uint32_t)(ret == 3 ? k : addr >> 16) << 16 | 0xFFFF; }
    g_pc = addr;
    unsigned long steps = 0;
    while (!(g_pc == back && cpu.s == s)) { game_step(); if (++steps > 20000000) cpu_fail("original() does not return", addr); }
    cpu.k = k; native_mode = mode; bus_watch = watch;
}

/* the same as a call from `at`, the address of a jsr or jsl of the original: its real return address goes on the stack. For calls that may leave. */
void original_at(uint32_t at, uint32_t addr, int ret)
{
    int mode = native_mode, watch = bus_watch; uint16_t s = cpu.s; uint8_t k = cpu.k;
    if (mode == NATIVE_CHECK) native_mode = NATIVE_OFF;
    uint32_t back = (at & 0xFF0000) | (uint16_t)(at + ret + 1);
    if (ret == 3) push8(at >> 16);
    push16(back - 1);
    cpu.k = addr >> 16; g_pc = addr;
    unsigned long steps = 0;
    while (!(g_pc == back && cpu.s == s)) { game_step(); if (++steps > 20000000) cpu_fail("original_at() does not return", addr); }
    cpu.k = k; native_mode = mode; bus_watch = watch;
}

static void complain(const Native *n, Stat *st, const char *what, int fuzz)
{
    st->fails++;
    if (st->fails > 3) return;
    printf("NFAIL %s $%06X%s: %s\n", n->name, n->addr, fuzz ? " (changed values)" : "", what);
    printf("      in: A=%04X X=%04X Y=%04X S=%04X D=%04X DB=%02X P m%d x%d c%d\n", before.c.a, before.c.x, before.c.y, before.c.s, before.c.d, before.c.db, before.c.m, before.c.xf, before.c.c);
}

/* ASSUME in the C (c/game.h): invented values that break it are no test case; a call of the game itself that breaks it is a failure */
static int assumed_wrong;
void native_assume(const char *what, const char *file, int line)
{
    if (!guarded) return;                   /* plain play: go on */
    snprintf(why_buf, sizeof why_buf, "ASSUME(%s) is wrong, %s:%d", what, strrchr(file, '/') ? strrchr(file, '/') + 1 : file, line); why = why_buf;
    assumed_wrong = 1;
    siglongjmp(out, 1);
}

static int diff_mem(char *msg, size_t n, const char *area, const uint8_t *orig, const uint8_t *mine, const uint8_t *was, int len, int skip_from, int skip_to)
{
    if (!memcmp(orig, mine, len)) return 0;
    int bad = 0; size_t at = strlen(msg);
    for (int i = 0; i < len; i++) {
        if (orig[i] == mine[i] || (i >= skip_from && i < skip_to)) continue;
        if (bad++ < 8 && at < n) at += snprintf(msg + at, n - at, " %s%04X:%02X/%02X(was %02X)", area, i, orig[i], mine[i], was[i]);
    }
    return bad;
}

/* both versions from the state in `before`; 1 = equal, 0 = different, -1 = the original fails there. Leaves the original's result in the machine. */
extern int cmp_watch, cmp_n; extern uint16_t cmp_log[128][4];       /* build/pc/gen/interp.c */
static int compare(const Native *n, Stat *st, int fuzz)
{
    static char msg[2000];
    msg[0] = 0; why = NULL;
    wr_n[0] = wr_n[1] = 0;
    for (int i = 0; i < nreads; i++) read_seen[reads[i]] = 0;
    nreads = 0;
    native_mode = NATIVE_OFF;
    const int leaves = n->ret & LEAVES;
    /* (Until 2026-12-25 only for the routines that may leave. A routine that returns and reads $4218 - read_menu_pads $80B061, and set_water_surface
     * $80E64E, which adds a product as a word and so takes $4218 along - then read the pads in a compared call without taking the replay's next line,
     * where plain play takes one: from there on the checked play was no longer the recorded one.) */
    {
        if (!fuzz) { if (joy_game >= joy_n) joy_game = joy_n = 0; joy_from = joy_game; }
        joy_at = joy_from; joy_mode = fuzz ? JOY_REPEAT : JOY_LIVE;
    }
    put(&before); next_event = UINT64_MAX;
    wr_side = 0; bus_watch = fuzz ? 7 : 3; nports = 0; guarded = 1;
    cmp_n = 0; cmp_watch = 1;
    entered_n[0] = entered_n[1] = 0; entered_side = 0;
    volatile int came_back = 0;
    if (!sigsetjmp(out, 1)) came_back = run_original(n, fuzz ? 300000 : 20000000);
    cmp_watch = 0; entered_side = -1;
    const int joy_end = joy_at;
    joy_mode = JOY_PLAIN;
    if (!came_back) {
        guarded = 0; bus_watch = 0;
        if (!fuzz) complain(n, st, why, 0);
        put(&before); native_mode = NATIVE_CHECK;
        return -1;
    }
    guarded = 0; bus_watch = 0;
    keep(&truth);
    put(&before); next_event = UINT64_MAX;
    wr_side = 1; bus_watch = 2 | 4 | 8; port_at = 0; guarded = 1;
    int ok = 1;
    assumed_wrong = 0;
    joy_at = joy_from; joy_mode = JOY_REPEAT;
    native_mode = NATIVE_WATCH;         /* original() inside the C stops at leaving places (if the C may leave), and entries of STACK_SEEN_AT are noted */
    entered_side = 1;
    alarm(2);
    if (sigsetjmp(out, 1)) {
        entered_side = -1;
        leave_jmp = NULL; joy_mode = JOY_PLAIN; native_mode = NATIVE_OFF;
        if (assumed_wrong && fuzz) { alarm(0); guarded = 0; bus_watch = 0; native_mode = NATIVE_CHECK; return -1; }
        ok = 0; snprintf(msg, sizeof msg, "the C: %s", why); }
    else run_c(n);
    alarm(0); guarded = 0; bus_watch = 0; entered_side = -1;
    leave_jmp = NULL; joy_mode = JOY_PLAIN; native_mode = NATIVE_OFF;
    if (!fuzz) joy_game = joy_end;                  /* the game goes on with the original's result: it has read these pads */
    if (ok) {
        int bad = 0, low = before.c.s >= 0x100 && before.c.s < 0x2000 ? before.c.s + 1 : 0;       /* the stack below the entry's S */
        /* ... down to the bottom of the stack page. (Until 2026-12-25 it was "the 256 bytes below S": with S = $01F3 that left $00F4-$00FF out, where
         * variables of the game live. A stack outside the stack page, which no real call has, keeps the old rule.) */
        int stack_floor = low > 0x100 && low <= 0x200 ? 0x100 : low > 0x100 ? low - 0x100 : 0;
        if (leaves) {                           /* a routine that leaves may set S itself: what lies at or below the S it leaves with is free */
            low = truth.c.s >= 0x100 && truth.c.s < 0x200 ? truth.c.s + 1 : 0;
            stack_floor = low ? 0x100 : 0;
        }
        bad += diff_mem(msg, sizeof msg, "W", truth.s.wram, snes.wram, before.s.wram, 0x20000, stack_floor, low);
        bad += diff_mem(msg, sizeof msg, "S", truth.s.sram, snes.sram, before.s.sram, 0x800, 0, 0);
        bad += diff_mem(msg, sizeof msg, "V", truth.s.vram, snes.vram, before.s.vram, 0x10000, 0, 0);
        bad += diff_mem(msg, sizeof msg, "CG", truth.s.cgram, snes.cgram, before.s.cgram, 0x200, 0, 0);
        bad += diff_mem(msg, sizeof msg, "O", truth.s.oam, snes.oam, before.s.oam, 0x220, 0, 0);
        bad += diff_mem(msg, sizeof msg, "R21", truth.s.ppureg, snes.ppureg, before.s.ppureg, 0x40, 0, 0);
        bad += diff_mem(msg, sizeof msg, "DMA", truth.s.dmareg[0], snes.dmareg[0], before.s.dmareg[0], 0x80, 0, 0);
        size_t at = strlen(msg);
#define REG(cond, name, f) if ((cond) && truth.c.f != cpu.f) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " %s:%04X/%04X", name, truth.c.f, cpu.f) : 0; }
        REG(1, "S", s) REG(1, "D", d) REG(1, "DB", db) REG(1, "K", k) REG(1, "m", m) REG(1, "x", xf) REG(1, "i", i) REG(1, "dec", dec)
        if (leaves) {
            if (truth.pc != g_pc) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " goes on at:%06X/%06X", truth.pc, g_pc) : 0; }
            if (truth.s.nmi_flag != snes.nmi_flag) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " RDNMI read:%d/%d", !truth.s.nmi_flag, !snes.nmi_flag) : 0; }
        }
        const int named = named_at(n, came_back == 2, truth.pc);
        REG(named & 1, "A", a) REG(named & 2, "X", x) REG(named & 4, "Y", y)
        REG(named & 8, "c", c) REG(named & 16, "z", z) REG(named & 32, "n", n) REG(named & 64, "v", v)
        if ((named & 128) && (truth.c.a ^ cpu.a) & 0xFF) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " AL:%02X/%02X", truth.c.a & 0xFF, cpu.a & 0xFF) : 0; }
        int m = wr_n[0] < wr_n[1] ? wr_n[0] : wr_n[1];
        int w = 0; while (w < m && wr_log[0][w].a == wr_log[1][w].a && wr_log[0][w].v == wr_log[1][w].v) w++;
        if (w < m || wr_n[0] != wr_n[1]) {
            bad++;
            if (at < sizeof msg) at += snprintf(msg + at, sizeof msg - at, " hardware write %d of %d/%d:", w, wr_n[0], wr_n[1]);
            if (w < m && at < sizeof msg) snprintf(msg + at, sizeof msg - at, " %04X=%02X/%04X=%02X", wr_log[0][w].a, wr_log[0][w].v, wr_log[1][w].a, wr_log[1][w].v);
        }
        /* the stack as routines that stay the original's found it when they were entered (STACK_SEEN_AT) */
        if (entered_n[0] != entered_n[1]) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " entries of routines whose stack is compared:%d/%d", entered_n[0], entered_n[1]) : 0; }
        for (int i = 0; i < entered_n[0] && i < entered_n[1]; i++) {
            const Entered *o = &entered[0][i], *c = &entered[1][i];
            if (o->at != c->at) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " entry %d:$%06X/$%06X", i + 1, o->at | 0x800000, c->at | 0x800000) : 0; continue; }
            if (o->s != c->s) { bad++; at += at < sizeof msg ? snprintf(msg + at, sizeof msg - at, " S at entry %d of $%06X:%04X/%04X", i + 1, o->at | 0x800000, o->s, c->s) : 0; continue; }
            int shown = 0;
            for (int k = 0; k < o->n; k++) {
                if (o->above[k] == c->above[k]) continue;
                bad++;
                if (shown++ < 6 && at < sizeof msg) at += snprintf(msg + at, sizeof msg - at, " stack at entry %d of $%06X %04X:%02X/%02X", i + 1, o->at | 0x800000, o->s + 1 + k, o->above[k], c->above[k]);
            }
        }
        if (bad) { ok = 0; if (at < sizeof msg - 40) snprintf(msg + strlen(msg), sizeof msg - strlen(msg), " | %d differences (original/C)", bad); }
    }
    if (!ok) complain(n, st, msg, fuzz);
    else if (memcmp(truth.s.wram, before.s.wram, 0x100) || memcmp(truth.s.wram + 0x200, before.s.wram + 0x200, 0x1FE00) || wr_n[0]) st->changed++;
    truth.next_event = before.next_event;       /* the clock stays where the original got to: the sound CPU has followed it */
    put(&truth);
    native_mode = NATIVE_CHECK;
    return ok;
}

static const uint16_t EDGE[] = {0, 1, 2, 3, 4, 7, 8, 0x0F, 0x10, 0x20, 0x3F, 0x40, 0x7F, 0x80, 0xFF, 0x100, 0x101, 0x1FF, 0x200, 0x7FFF, 0x8000, 0x8001, 0xFF00, 0xFFF0, 0xFFFE, 0xFFFF};
static uint16_t odd_value(uint16_t was)
{
    switch (rnd() % 6) {
    case 0: return EDGE[rnd() % (sizeof EDGE / sizeof *EDGE)];
    case 1: return was + 1;
    case 2: return was - 1;
    case 3: return was ^ (1 << (rnd() & 15));
    case 4: return -was;
    default: return rnd();
    }
}

/* NATIVE_POISON=1 (tools/playcheck.py): registers and flags that the C does not name as results get random values. If a caller does use one of them, the
 * play goes another way than the original's: a result has been forgotten. */
static int poison;
static void spoil_unnamed(const Native *n)
{
    int r = n->ret & LEAVES ? named_at(n, c_left, g_pc) : n->results;
    if (!(r & 1)) cpu.a = r & 128 ? (cpu.a & 0xFF) | (rnd() & 0xFF00) : rnd();
    if (!(r & 2)) cpu.x = rnd() & (cpu.xf ? 0xFF : 0xFFFF);
    if (!(r & 4)) cpu.y = rnd() & (cpu.xf ? 0xFF : 0xFFFF);
    if (!(r & 8)) cpu.c = rnd() & 1;
    if (!(r & 16)) cpu.z = rnd() >> 3 & 1;
    if (!(r & 32)) cpu.n = rnd() >> 5 & 1;
    if (!(r & 64)) cpu.v = rnd() >> 7 & 1;
}

/* what a run of the original read, and what it compared: where invented values go, and which ones make a difference */
typedef struct { uint32_t at[NREADS]; int n; uint16_t cmp[128][4]; int ncmp; } Seen;
static void note_seen(Seen *s)
{
    s->n = nreads; memcpy(s->at, reads, nreads * sizeof *reads);
    s->ncmp = cmp_n; memcpy(s->cmp, cmp_log, sizeof cmp_log);
}
static uint8_t *cell(const Native *n, uint32_t a)   /* a byte of memory that may be invented */
{
    if (a >= 0x20000) return before.s.sram + (a & 0x7FF);
    if (a > (uint32_t)before.c.s && a < 0x200) return NULL;             /* not the way back */
    /* ... which for an object's routine is the pointer at $05A9. Only the object loop writes it ($B38042, $B3808A). An invented one can be an
     * address inside the routine (the shared tail $B38000): the original then counts as returned too early. Writes to it are still compared. */
    if (n->ret == 0 && a >= 0x5A8 && a < 0x5AC) return NULL;
    return before.s.wram + a;
}
/* Takes a number that the original compared, looks for where it came from (a register, or something read: the same number, one or two beside it, or half
 * of it), and puts there what makes the comparison come out the other way. 0 = its origin was not found. */
static int plant_compared(const Native *n, const Seen *s)
{
    if (!s->ncmp) return 0;
    const uint16_t *c = s->cmp[rnd() % s->ncmp];
    uint16_t r = c[0], v = c[1], want;
    if (c[2]) want = rnd() % 3 == 0 ? r | v : rnd() % 2 ? r & ~v : r ^ (v & (1 << (rnd() & 15)));
    else want = v + (rnd() % 3 ? 0 : rnd() % 2 ? 1 : -1);
    int all = s->n + 3, from = rnd() % all;
    for (int i = 0; i < all; i++) {
        int k = (from + i) % all;
        if (k < 3) {
            uint16_t *g = k == 0 ? &before.c.a : k == 1 ? &before.c.x : &before.c.y;
            if (*g == r) { *g = before.c.xf && k ? want & 0xFF : want; return 1; }
            continue;
        }
        uint8_t *p = cell(n, s->at[k - 3]);
        if (!p) continue;
        if (c[3]) { if (*p == (uint8_t)r) { *p = want; return 1; } continue; }
        uint16_t w = p[0] | p[1] << 8; int16_t d = w - r;
        if (d >= -2 && d <= 2) want += d;
        else if ((uint16_t)(w * 2) == r) want /= 2;
        else if (r < 0x100 && *p == r && want < 0x100) { *p = want; return 1; }
        else continue;
        p[0] = want; p[1] = want >> 8;
        return 1;
    }
    return 0;
}

/* NATIVE_STATE=1: after a difference with invented values, what was invented, against the real moment: address:invented(real). Also for the forced calls
 * (since 2026-12-25; before, only for the calls with changed values after a real one). */
static void show_state(const Native *n, const Machine *tried, const Machine *real)
{
    if (!getenv("NATIVE_STATE")) return;
    printf("STATE %s:", n->name);
    for (unsigned i = 0; i < 0x20000; i++) if (tried->s.wram[i] != real->s.wram[i]) printf(" %05X:%02X(%02X)", i, tried->s.wram[i], real->s.wram[i]);
    for (unsigned i = 0; i < 0x800; i++) if (tried->s.sram[i] != real->s.sram[i]) printf(" S%03X:%02X(%02X)", i, tried->s.sram[i], real->s.sram[i]);
    printf(" A %04X(%04X) X %04X(%04X) Y %04X(%04X) DB %02X c%d z%d n%d\n", tried->c.a, real->c.a, tried->c.x, real->c.x, tried->c.y, real->c.y, tried->c.db, tried->c.c, tried->c.z, tried->c.n);
}

int native_call(uint32_t pc)
{
    const uint8_t what = is_native[pc & 0x3FFFFF];
    if (!what) return 0;
    if ((what & 4) && entered_side == 1) note_entered(pc);      /* the C's run of a comparison has called a routine that stays the original's */
    /* original(), called by a C that may leave, has got to a leaving place. The bank is the machine's: code that runs in a mirror ($00 for $80; only
     * a jump through an invented pointer does that) goes on in the mirror, as in the original. */
    if ((what & 2) && leave_jmp) { left_at = (uint32_t)cpu.k << 16 | (pc & 0xFFFF); longjmp(*leave_jmp, 1); }
    if (!(what & 1) || native_mode == NATIVE_WATCH) return 0;
    const Native *n = find(pc);
    if (!n) return 0;
    Stat *st = &stat[n - native_table];
    if (st->off) return 0;
    st->calls++;
    if (native_mode == NATIVE_ON) { run_c(n); if (poison) spoil_unnamed(n); return 1; }
    /* the first calls all, later ones now and then; a quarter is left alone, so that routines called from here are met in play themselves */
    if (st->checked >= 3 && rnd() % 4 == 0) return 0;
    if (st->checked >= samples && rnd() % (1 + st->calls / samples)) return 0;
    g_pc = pc; keep(&before);
    static Machine real; real = before;
    int r = compare(n, st, 0);
    if (r < 0) { st->off = 2; put(&real); return 0; }          /* the check cannot be used here (it waits, or never returns) */
    st->checked++;
    static Machine result; keep(&result);
    static Seen of_real, of_base; note_seen(&of_real); of_base = of_real;
    unsigned long rounds = st->checked <= samples / 4 + 1 ? fuzz_n : fuzz_n / 8;
    static Machine base; base = real;           /* invented values that led to code not seen before are the start for further ones */
    for (unsigned long k = 0; k < rounds; k++) {
        before = k & 1 ? base : real;
        const Seen *seen = k & 1 ? &of_base : &of_real;
        for (int c = 1 + rnd() % 4; c > 0; c--) {
            if (rnd() % 2 && plant_compared(n, seen)) continue;
            unsigned pick = rnd() % (seen->n + 3);
            if (pick < 3) {
                uint16_t *r16 = pick == 0 ? &before.c.a : pick == 1 ? &before.c.x : &before.c.y;
                *r16 = odd_value(*r16);
                if (before.c.xf) { before.c.x &= 0xFF; before.c.y &= 0xFF; }
            } else {
                uint8_t *p = cell(n, seen->at[pick - 3] & 0x3FFFE);
                if (!p) continue;
                uint16_t v = odd_value(p[0] | p[1] << 8);
                p[0] = v; p[1] = v >> 8;
            }
        }
        st->fuzzed++;
        static Machine tried; tried = before;
        unsigned long failed = st->fails;
        if (compare(n, st, 1) < 0) { st->impossible++; continue; }
        if (st->fails != failed) show_state(n, &tried, &real);
        if (new_path) { base = tried; note_seen(&of_base); if (rounds < fuzz_n * 20) rounds += fuzz_n; }
    }
    put(&result);
    return 1;
}

/* A routine play has hardly met: both versions run on the machine as it is at the end of a frame, with invented arguments. The game's own state is
 * put back afterwards. Counted as "forced": it says that C and original agree, not that the game ever gets there. */
void native_force(void)
{
    if (native_mode != NATIVE_CHECK || !force_n || snes.frame < 1200 || rnd() % 8) return;
    static Machine real;
    int kept = 0;
    for (int i = 0; i < native_count; i++) {
        const Native *n = &native_table[i]; Stat *st = &stat[i];
        if (st->off == 1 || st->checked >= force_n || st->forced >= force_n * 20) continue;
        if (!kept) { keep(&real); kept = 1; }
        for (int k = 0; k < 4; k++) {
            put(&real);
            uint16_t obj = 0x0DE2 + 0x5E * (rnd() % 24), other = 0x0DE2 + 0x5E * (rnd() % 24);
            cpu.d = 0; cpu.db = n->addr >> 16; cpu.k = n->addr >> 16; cpu.m = n->m8; cpu.xf = n->x8; cpu.dec = 0; cpu.i = 1;
            uint16_t v[3];
            for (int j = 0; j < 3; j++) v[j] = rnd() % 3 == 0 ? rnd() % 64 : rnd() % 3 == 0 ? rnd() : rnd() % 2 ? obj : other;
            cpu.a = v[0]; cpu.x = v[1]; cpu.y = v[2]; cpu.c = rnd() & 1; cpu.z = rnd() & 1; cpu.n = !cpu.z && (rnd() & 1); cpu.v = 0;
            if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
            if (rnd() % 4) { snes.wram[0x64] = obj; snes.wram[0x65] = obj >> 8; }
            cpu.s = 0x1F8;
            if ((n->ret & 3) == 3) { snes.wram[cpu.s--] = 0x80; }
            if (n->ret & 3) { snes.wram[cpu.s--] = 0xFF; snes.wram[cpu.s--] = 0xFE; }
            else if (!n->ret) { snes.wram[0x5A9] = 0x42; snes.wram[0x5AA] = 0x80; snes.wram[0x5AB] = 0xB3; }
            g_pc = n->addr;
            keep(&before);
            st->forced++; st->fuzzed++;
            static Machine from; from = before;
            unsigned long failed = st->fails;
            if (compare(n, st, 1) < 0) st->impossible++;
            if (st->fails != failed) show_state(n, &from, &real);
            static Seen seen; note_seen(&seen);
            for (int j = 0; j < 8; j++) {                       /* and from there with what it compares */
                before = from;
                if (!plant_compared(n, &seen)) continue;
                static Machine tried; tried = before;
                st->forced++; st->fuzzed++;
                failed = st->fails;
                if (compare(n, st, 1) < 0) st->impossible++;
                if (st->fails != failed) show_state(n, &tried, &real);
                if (new_path) { from = tried; note_seen(&seen); j = 0; }
            }
        }
    }
    if (kept) put(&real);
}

void native_report(void)
{
    if (!stat || native_mode == NATIVE_OFF) return;
    if (getenv("NATIVE_COVER")) {
        FILE *f = fopen(getenv("NATIVE_COVER"), "wb");
        if (f) { fwrite(native_cover, 1, 0x400000, f); fclose(f); }
    }
    for (int i = 0; i < native_count; i++)
        printf("NATIVE %s %s $%06X calls %lu checked %lu changed %lu fuzzed %lu impossible %lu fails %lu forced %lu%s\n", native_table[i].file, native_table[i].name, native_table[i].addr,
               stat[i].calls, stat[i].checked, stat[i].changed, stat[i].fuzzed, stat[i].impossible, stat[i].fails, stat[i].forced, stat[i].off == 2 && stat[i].calls ? " NOCHECK" : "");
}

/* NATIVE_ONLY: names of files or routines with commas between them; a * at the end stands for any rest of a file's name */
static int wanted(const char *list, const Native *n)
{
    for (const char *p = list; *p; p += strcspn(p, ","), p += *p == ',') {
        size_t len = strcspn(p, ",");
        const char *of[2] = {n->file, n->name};
        for (int i = 0; i < 2 && len; i++)
            if (p[len - 1] == '*' ? i == 0 && !strncmp(p, of[i], len - 1) : strlen(of[i]) == len && !strncmp(p, of[i], len)) return 1;
    }
    return 0;
}

void native_init(void)
{
    const char *m = getenv("NATIVE"), *only = getenv("NATIVE_ONLY");
    if (!m || !*m || !strcmp(m, "0")) return;
    stat = calloc(native_count + 1, sizeof *stat);
    is_native = calloc(0x400000, 1);
    for (int i = 0; i < native_count; i++) is_native[native_table[i].addr & 0x3FFFFF] = native_table[i].ret == LEAVES ? 3 : 1;
    for (unsigned i = 0; i < sizeof LEAVE_AT / sizeof *LEAVE_AT; i++) is_native[LEAVE_AT[i].at & 0x3FFFFF] |= 2;
    for (int i = 0; i < logic_done_count; i++) is_native[logic_done_at[i] & 0x3FFFFF] |= 2;
    for (unsigned i = 0; i < sizeof STACK_SEEN_AT / sizeof *STACK_SEEN_AT; i++) {
        if (find(STACK_SEEN_AT[i])) cpu_fail("STACK_SEEN_AT names a routine that has a NATIVE line", STACK_SEEN_AT[i]);
        is_native[STACK_SEEN_AT[i] & 0x3FFFFF] |= 4;
    }
    poison = getenv("NATIVE_POISON") != NULL;
    if (getenv("NATIVE_SAMPLES")) samples = strtoul(getenv("NATIVE_SAMPLES"), NULL, 10);
    if (getenv("NATIVE_FUZZ")) fuzz_n = strtoul(getenv("NATIVE_FUZZ"), NULL, 10);
    if (getenv("NATIVE_FORCE")) force_n = strtoul(getenv("NATIVE_FORCE"), NULL, 10);
    if (getenv("NATIVE_SEED")) rng = strtoul(getenv("NATIVE_SEED"), NULL, 10) * 2654435761u | 1;
    for (int i = 0; i < native_count; i++)
        if (only && !wanted(only, &native_table[i])) stat[i].off = 1;
    native_mode = !strcmp(m, "check") ? NATIVE_CHECK : NATIVE_ON;
    if (native_mode == NATIVE_CHECK) {
        wr_log[0] = malloc(NWR * sizeof(Wr)); wr_log[1] = malloc(NWR * sizeof(Wr));
        cpu_fail_hook = on_cpu_fail;
        signal(SIGSEGV, on_signal); signal(SIGALRM, on_signal); signal(SIGFPE, on_signal);
    }
    native_cover = calloc(0x400000, 1);
    atexit(native_report);
}
