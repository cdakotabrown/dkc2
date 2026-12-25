/* The kernel's part around the start of a game and of a level: registers, clearing memory, the two Kongs. docs/kernel.md
 * Not in C, because they leave for another mode or wait: $8083F7 reset, the frames ($808608-$808836), ReadPads ($808988) and ReadDemoPads ($809025). */
#include "game.h"
#include "kernel.h"

enum { NEW_GAME = 0xB48000, SWAP_PLAYERS = 0xBBC85B, SPAWN = 0xBB8432, BEGIN_KONG_ANIMATION = 0xB9D0B8 };
#define PlayTime         W16(0x00D5)            /* frames, 32 bits */
#define PlayTimeHigh     W16(0x00D7)
#define UploadQueueLimit W16(0x0078)
#define Mount            W16(0x006C)
#define MountType        W16(0x006E)
#define Codes            W16(0x060B)
#define MapLevel         W16(0x08A8)
#define Entrance         W16(0x08A6)
#define GameFlags        W16(0x08C2)            /* 4000 = the second Kong is there */
#define GameFlags2       W16(0x08C4)            /* 8000 = a demonstration runs */
#define CurState         W16(0x0066)            /* block of state of the Kong being made */
#define NewObject        W16(0x0068)
#define ReachedHalf      W16(0x08AA)
#define HalfLevel        W16(0x08AC)            /* LevelNumber, animal and entrance as they were at the barrel in the middle */
#define HalfAnimalType   W16(0x08AE)
#define Bananas          W16(0x08BC)
#define BananasLeft      W16(0x096B)
#define Lives            W16(0x08BE)
#define LivesShown       W16(0x08C0)
#define StepUp           W16(0x0BA4)

static void clear(u32 from, u32 to) { for (u32 a = from; a <= to; a++) W8(a) = 0; }

/* ---- the picture chip ----
 * The first two have no NATIVE line of their own: the start code pushes two addresses ($808590, $8085B8) and runs through both of them in a chain, so there they do not return to a caller. */
/* $8084F8: every register to 0, then those that want something else; the picture is off */
void reset_registers(void)
{
    enum { PPU = 0x2101, PPU_COUNT = 0x34, MATHS = 0x4202, MATHS_COUNT = 11, DMA = 0x4300, DMA_CHANNELS = 8, DMA_LAST = 10 };
    static const struct { u16 reg; u8 value; } start[] = {
        { 0x2100, 0x8F }, { 0x2115, 0x80 }, { 0x211A, 0x80 }, { 0x420D, 0x01 }, { 0x2131, 0 }, { 0x2133, 0 }, { 0x4200, 0 }, { 0x4201, 0xFF }, { 0x2132, 0xE0 }, { 0x2130, 0x30 }, { 0x2106, 0 },
        { 0x210D, 0 }, { 0x210D, 0 }, { 0x210F, 0 }, { 0x210F, 0 }, { 0x2111, 0 }, { 0x2111, 0 },                               /* layers: x = 0 */
        { 0x210E, 0xFF }, { 0x210E, 0xFF }, { 0x2110, 0xFF }, { 0x2110, 0xFF }, { 0x2112, 0xFF }, { 0x2112, 0xFF },             /* y = -1: a picture's first line is not shown */
    };
    for (u16 i = 0; i < PPU_COUNT; i++) { reg8(PPU + i, 0); reg8(PPU + i, 0); }     /* twice: some take two bytes */
    for (u16 i = 0; i < MATHS_COUNT; i++) reg8(MATHS + i, 0);
    for (unsigned i = 0; i < sizeof start / sizeof *start; i++) reg8(start[i].reg, start[i].value);
    for (int i = DMA_LAST; i >= 0; i--)
        for (u16 channel = 0; channel < DMA_CHANNELS; channel++) reg8(DMA + channel * 16 + i, 0);
}
NATIVE(0x80858B, reset_registers_far, RTL, 0) { reset_registers(); }

/* $808591: all of VRAM = the word at $80858F (0) */
void clear_vram(void)
{
    enum { ZEROS = 0x858F, FIXED_WORDS = 0x1809 };
    reg16(0x2116, 0);
    reg16(0x4302, ZEROS); reg16(0x4308, ZEROS);
    reg16(0x4305, 0);                           /* 0 = 65536 bytes */
    reg16(0x4300, FIXED_WORDS);
    reg8(0x4304, 0x80);
    reg8(0x420B, 1);
}
/* No NATIVE line for the near entry $808591: the title's set-up ($80B3E3) calls it with the NMI switched on, and the 65536 bytes take longer than a
 * frame, so the next frame begins inside the copy and the call never comes back (tools/ccheck.py: "wai inside a checked routine at $80B107").
 * c/title_screen.c runs it as the original's for that. */
NATIVE(0x8085B5, clear_vram_far, RTL, X | V) { clear_vram(); }

/* $808CAC: channel 0 made ready to send the sprites' buffer; who calls it starts it */
void prepare_oam_dma(void)
{
    reg16(0x4302, OAM_BUFFER); reg16(0x4308, OAM_BUFFER);
    reg16(0x4305, 0x0220);
    reg16(0x4300, 0x0400);
    reg8(0x4304, 0);
}
NATIVE(0x808CAC, prepare_oam_dma, RTS, 0) { prepare_oam_dma(); }
NATIVE(0x808CA8, prepare_oam_dma_far, RTL, 0) { prepare_oam_dma(); }

/* ---- memory ---- */
/* $8088D2: what belongs to one stay in a level: list of places and sizes at $8088F1 */
u16 clear_level_state(void)
{
    enum { LIST = 0x8088F1 };
    u16 end = 0;
    for (u32 at = LIST, place; !((place = rom16(at)) & 0x8000); at += 4) { end = place + rom16(at + 2); clear(place, end - 1); }
    return end;
}
NATIVE(0x8088D2, clear_level_state, RTL, X) { cpu.x = clear_level_state(); }        /* X: see place_kongs() */

/* $808E6A: everything but the start of bank $7E (stack, sprites, save, the game's course) */
void clear_level_memory(void)
{
    clear(0x000D9, 0x000FE);
    clear(0x00911, 0x019D9);
    clear(0x05A12, 0x09527);
    clear(0x10000, 0x1FFFF);
}
NATIVE(0x808E6A, clear_level_memory, RTL, 0) { clear_level_memory(); }

/* ---- a new game ---- */
/* $808FDC: random numbers start the same in every game. (A test of two constants behind it always passes.) */
void start_random(void) { Random0 = Random1 = 0x1234; }
NATIVE(0x808FDC, start_random, RTS, 0) { start_random(); }

/* $808F6C, for the player whose turn it is */
void new_game_state(void)
{
    enum { FIRST_LEVEL = 3, CODE_LIVES = 0x0002 };
    LevelNumber = W16(0x05BD) = MapLevel = FIRST_LEVEL;
    StepUp = -4;
    W16(0x08C6) = GameFlags = 0;
    PlayTime = PlayTimeHigh = 0;
    Mount = MountType = 0;
    Entrance = 0;
    ReachedHalf = HalfLevel = HalfAnimalType = 0;
    Bananas = BananasLeft = 0;
    Lives = LivesShown = Codes & CODE_LIVES ? 50 : 4;
    W16(0x0512) = 0x0080;                       /* dark, no fade */
    UploadQueueLimit = 0x2C;
    set_active_kong(ActiveKongIndex);
    original(NEW_GAME, RTL);
    clear(0x59B2, 0x59B2 + 0x5F);
}
NATIVE(0x808F6C, new_game_state, RTS, 0) { new_game_state(); }
NATIVE(0x808F68, new_game_state_far, RTL, 0) { new_game_state(); }

/* $808F4A: for both players if they play against each other */
static void new_game_states(void)
{
    enum { CONTEST = 2 };
    start_random();
    if (TwoPlayerMode == CONTEST) {
        original(SWAP_PLAYERS, RTL);
        new_game_state();
        original(SWAP_PLAYERS, RTL);
    }
    new_game_state();
}
NATIVE(0x808F4A, new_game_states, RTS, 0) { new_game_states(); }

/* $8090CD */
static void one_player(void) { TwoPlayerTurn = TwoPlayerMode = 0; ActiveKongNumber = 1; }
NATIVE(0x8090CD, one_player, RTS, 0) { one_player(); }

/* $8090B1 */
static void end_demo(void) { GameFlags2 &= ~0x8000; DemoMode = 0; }
NATIVE(0x8090B1, end_demo, RTS, 0) { end_demo(); }

/* ---- the Kongs at the start of a level ---- */
enum { SCRIPT_KONG1 = 0x1330, SCRIPT_KONG2 = 0x136E, KONG_CONSTANTS1 = 0xFF0040, KONG_CONSTANTS2 = 0xFF012A };
static void make_kong(u16 state, u16 script, u16 animation, u32 constants)
{
    CurState = state;
    cpu.y = script;
    original(SPAWN, RTL);
    CurObject = NewObject;
    cpu.a = animation;
    original(BEGIN_KONG_ANIMATION, RTL);
    W16(state + 8) = rom16(constants);
    W16(state + 10) = rom16(constants + 2);
}
/* $808E29 */
NATIVE(0x808E29, make_first_kong, RTS, 0) { make_kong(KONG1_STATE, SCRIPT_KONG1, 1, KONG_CONSTANTS1); }

/* $808D8A: both Kongs. x: a slip of the original. It means the active Kong and marks him with $20 in his field $30, but SetActiveKong leaves X alone, so it is what the caller has there: after
 * clear_level_state() the end of the last range, and the bit goes into $0B34, a field of nobody's */
static void place_kongs(u16 x)
{
    enum { SECOND_THERE = 0x4000, STATE_WAITS = 0x1D, STATE_FOLLOWS = 0x1E };
    GameFlags |= 0x8000;
    set_active_kong(ActiveKongIndex);
    W16(x + 0x30) |= 0x0020;
    make_kong(KONG1_STATE, SCRIPT_KONG1, 1, KONG_CONSTANTS1);
    make_kong(KONG2_STATE, SCRIPT_KONG2, 4, KONG_CONSTANTS2);
    W16(ActiveKong + 0x2E) = STATE_WAITS;
    W16(ActiveKong + 0x02) = 0xE4;
    kong_placed_hook();
    W16(OtherKong + 0x2E) = STATE_FOLLOWS;
    W16(OtherKong + 0x02) = 0xD8;
    kong_placed_hook();
    if (!(GameFlags & SECOND_THERE)) W16(OtherKong + 0x1C) = 0xC000;                /* not to be seen */
}
NATIVE(0x808D8A, place_kongs, RTL, 0) { ASSUME(cpu.x < 0x1F00); place_kongs(cpu.x); }

/* ---- pads ---- */
/* $808BB0: a port whose serial line does not say 1 behind the 16 buttons has no pad; one whose lowest three bits are not 0 has something else in it (then 16 bits are read off by hand).
 * Leaves in $32 whether there is a second pad (0 = yes) */
static bool is_no_pad(u16 port, u16 held)
{
    if (!(held & 7)) return !(regr8(port) & 1);
    for (int i = 0; i < 16; i++) regr8(port);
    return true;
}
void drop_missing_pads(void)
{
    enum { PORT1 = 0x4016, PORT2 = 0x4017 };
    Tmp32 = 0;
    if (is_no_pad(PORT1, PadHeld1)) PadHeld1 = PadPressed1 = 0;
    if (is_no_pad(PORT2, PadHeld2)) { PadHeld2 = PadPressed2 = 0; Tmp32++; }
}
NATIVE(0x808BB0, drop_missing_pads, RTS, 0) { drop_missing_pads(); }
