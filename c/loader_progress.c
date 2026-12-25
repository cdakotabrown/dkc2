/* What has been reached, the way between stages, and the battery memory. $BB80B4-$BB826A, $BBBED7-$BBC138, $BBC53A-$BBC8FE. docs/loader.md */
#include "loader.h"
#include "kernel.h"

/* ---- 256 bits by the number of a stage ----------------------------------------------------------------- */
typedef struct { u16 offset, mask; } Bit;

/* $BB8169 */
static Bit bit_of(u16 stage)
{
    W16(0x5E) = stage;
    W16(0x60) = 1 << (stage & 15);                      /* from the table at $BB817F */
    return (Bit){ (stage >> 4) * 2, W16(0x60) };
}
NATIVE(0xBB8169, bit_of, RTS, X | Y) { cpu.x = bit_of(cpu.a).offset; }

static u16 test(u16 set, u16 stage) { Bit b = bit_of(stage); return W16(set + b.offset) & b.mask; }
bool stage_bit(u16 set, u16 stage) { return test(set, stage) != 0; }
void set_stage_bit(u16 set, u16 stage) { Bit b = bit_of(stage); W16(set + b.offset) |= b.mask; }
static void bit_result(u16 bit) { cpu.a = bit; cpu.z = bit == 0; cpu.c = bit != 0; }

NATIVE(0xBB8114, this_bonus_is_done, RTL, A | C) { bit_result(test(BONUS_DONE, LevelNumber)); }
NATIVE(0xBB8116, bonus_is_done, RTL, A | C) { bit_result(test(BONUS_DONE, cpu.a)); }
NATIVE(0xBB8125, set_this_bonus_done, RTL, 0) { set_stage_bit(BONUS_DONE, LevelNumber); }
NATIVE(0xBB8135, this_coin_is_found, RTL, A | C) { bit_result(test(COIN_FOUND, MapLevel)); }
NATIVE(0xBB8138, coin_is_found, RTL, A | C | Z) { bit_result(test(COIN_FOUND, cpu.a)); }
NATIVE(0xBB8147, set_this_coin_found, RTL, Y) { set_stage_bit(COIN_FOUND, MapLevel); }
NATIVE(0xBB8158, set_this_level_cleared, RTL, 0) { set_stage_bit(LEVEL_CLEARED, MapLevel); }
NATIVE(0xBB825C, level_is_cleared, RTL, A | C | Y) { bit_result(test(LEVEL_CLEARED, cpu.a)); }

/* $BB80B4: how many bonus rooms the exits of a level lead to, and how many of them are still open */
u16 bonus_rooms(u16 level)
{
    if (level == 0x9A) level = 0x9B;                    /* the way in to $9B; the rooms are there */
    W16(0xB0) = W16(0xB2) = 0;
    read_stage(level, STAGE);
    if (StageKind != 0 && StageKind != 6) return 0;
    for (int i = 7; i >= 0; i--) {
        u16 exit = STAGE_W(ST_EXITS + i * 2);
        if (exit == 0) continue;
        read_stage(exit, OTHER_STAGE);
        if (W16(OTHER_STAGE + ST_KIND) != 1 || W8(OTHER_STAGE + ST_BONUS) == 0) continue;
        W16(0xB2)++;
        if (!stage_bit(BONUS_DONE, exit)) W16(0xB0)++;
    }
    return W16(0xB0) |= W16(0xB2) << 8 | W16(0xB2) >> 8;
}
NATIVE(0xBB80B4, bonus_rooms, RTL, A | Z) { cpu.a = bonus_rooms(cpu.a); cpu.z = cpu.a == 0; }

/* $BB824B */
static void add_if_cleared(u16 level, u16 percent) { if (stage_bit(LEVEL_CLEARED, level)) Completion += percent; }
NATIVE(0xBB824B, add_if_cleared, RTS, 0) { add_if_cleared(cpu.a, cpu.y); }

/* $BB819F: the percentage. One for each level cleared, one for each level whose bonus rooms are all done, 13 more for seven special stages, and four bits of $08FB. */
void count_completion(void)
{
    Completion = 0;
    W16(0x72) = 1;
    do {
        if (W16(0x72) != 0x9B) {                        /* counted as $9A */
            u16 rooms = bonus_rooms(W16(0x72));
            if (rooms != 0 && (rooms & 0xFF) == 0) Completion++;
        }
        W16(0x72)++;
    } while (rom16(0xFD0000 + W16(0x72) * 2) != 0);

    for (int i = 0; i < 16; i++) Completion += __builtin_popcount(W16(LEVEL_CLEARED + i * 2));
    W16(0x26) = LEVEL_CLEARED + 32; W16(0x28) = 0x007E;

    static const struct { u8 level, percent; } more[] = { {0x09, 1}, {0x21, 1}, {0x0D, 1}, {0x60, 1}, {0x63, 1}, {0x61, 4}, {0x6B, 4} };
    for (int i = 0; i < 7; i++) add_if_cleared(more[i].level, more[i].percent);
    Completion += __builtin_popcount(W16(0x08FB) & 0xF);
    read_stage(LevelNumber, STAGE);                     /* bonus_rooms() has written over it */
}
NATIVE(0xBB819F, count_completion, RTL, 0) { count_completion(); }

/* ---- leaving a stage ------------------------------------------------------------------------------------- */
/* What the map has to show next: 12 entries "way from one place to another is open now" and how many. The map reads them (area map). */
#define NewWays          W16(0x06D7)
#define WAY_FROM(i)      W16(0x06D9 + (i) * 4)
#define WAY_TO(i)        W16(0x06DB + (i) * 4)
#define MapEvents        W16(0x06D1)                    /* bits: 4 = the other player's turn */

/* $BBC0E9, $BBC0DD */
static void put_new_way(u16 from, u16 to)
{
    int i = 0;
    while (WAY_FROM(i) != 0) if (++i == 12) { report_fault(0xB); return; }
    WAY_FROM(i) = from;
    WAY_TO(i) = to;
    W16(0x06DD + i * 4) = 0;                            /* the next one's `from`: ends the list */
    NewWays++;
}
NATIVE(0xBBC0E9, put_new_way, RTS, 0) { put_new_way(W16(0x5E), W16(0x60)); }
static void add_new_way(u16 from, u16 to)
{
    W16(0x5E) = from;
    if (to == from) return;
    W16(0x60) = to;
    put_new_way(from, to);
}
NATIVE(0xBBC0DD, add_new_way, RTS, 0) { add_new_way(cpu.y, cpu.a); }

/* $BBC07E: the pairs behind the stage's description, up to $FFFF */
static void open_ways(void)
{
    u16 at = STAGE_W(ST_NEXT);
    W16(0x28) = 0xFD;
    for (u16 from; (from = rom16(0xFD0000 | at)) != 0xFFFF; at += 4) add_new_way(from, rom16(0xFD0000 | (u16)(at + 2)));
    W16(0x26) = at;
}
NATIVE(0xBBC07E, open_ways, RTS, 0) { open_ways(); }

/* $BBC0A4. $06CF itself stays. */
static void forget_new_ways(void) { for (u16 i = 0x48; i != 0; i -= 2) W16(0x06CF + i) = 0; }
NATIVE(0xBBC0A4, forget_new_ways, RTS, 0) { forget_new_ways(); }

/* $BBC116: is there such an exit? */
static void check_exit(void)
{
    if ((s16)(ExitTaken - 8) >= 0) { report_fault(9); ExitTaken = 0; }
    if ((W16((u16)(STAGE + ST_EXITS + ExitTaken * 2)) & 0x1FF) == 0) { report_fault(0xA); ExitTaken = 0; }
}
NATIVE(0xBBC116, check_exit, RTS, 0) { ASSUME((ExitTaken & 0x7FFF) < 0x0D00); check_exit(); }       /* 0-7; beyond that limit the word looked up is no longer in the memory */

/* $BBBED7: who plays next. In a contest the turn goes over when a life was lost (bit $1000 of GameFlags is not set), in a team the Kongs change. */
static void choose_next_player(void)
{
    if (TwoPlayerMode == 2) {
        if (!(GameFlags & 0x1000)) MapEvents |= 4;
    } else if (TwoPlayerMode == 1) swap_active_kong();
}
NATIVE(0xBBBED7, choose_next_player, RTS, 0) { choose_next_player(); }

/* $BBC007: a number that was changed in a bonus room comes back ($19D8, bit 15 = to be taken over) */
static void take_over_bananas(void)
{
    if (!(W16(0x19D8) & 0x8000)) return;
    W16(0x19D8) &= 0x7FFF;
    W16(0x08BC) = W16(0x096B) = W16(0x19D8);
}
NATIVE(0xBBC007, take_over_bananas, RTS, 0) { take_over_bananas(); }

/* $BBC059: the animal the Kongs come out with, if the stage names one (table at $BBC070: none, $0190, $0194, ... $01A0, none) */
static void choose_mount(void)
{
    u16 kind = STAGE_W(ST_ENTRY) & 7;
    if (kind == 0) return;
    AnimalType = rom16(0xBBC070 + (kind - 1) * 2);
    if (AnimalType == 0) Animal = 0;
}
NATIVE(0xBBC059, choose_mount, RTS, 0) { choose_mount(); }

/* ---- the battery memory ------------------------------------------------------------------------------------
 * Three files of $2A8 bytes. A file is a copy of the save buffer in $7E56CA:
 *   +0 sum, +2 exclusive or of the words from +6 to +$2A1
 *   +4 $52, + 1 if it is the second player's turn;  +5 TwoPlayerMode
 *   +6 the first player's part, +$154 the second player's (contest only), $14E bytes each: the offsets below; $E6-$14D are not used
 *   +$2A2 6 bytes that belong to nothing */
enum { SAVE_BUFFER = 0x56CA, SAVE_SIZE = 0x2A8, SAVE_PART = 0x14E, SAVE_CHECKED_END = 0x2A2 };
enum {
    SV_TIME = 0x00, SV_COMPLETION = 0x04, SV_COINS = 0x05, SV_LEVEL = 0x08, SV_FLAGS = 0x09, SV_FLAGS2 = 0x0B,
    SV_BITS = 0x0D,                                     /* the five sets of 256 bits from $7E5972 */
    SV_PLACE = 0xAD, SV_KONG = 0xB3, SV_BYTES = 0xB4 /* $08D2-$0901 */, SV_OPTIONS = 0xE4,
    IN_USE = 0x0200                                     /* in SV_FLAGS */
};
#define SaveFile         W16(0x0611)                    /* 0-2 */

/* the part that belongs to who plays now; its address also to $D9, the buffer's to $26 */
static u16 my_part(void)
{
    W16(0x26) = SAVE_BUFFER; W16(0x28) = 0x007E;
    u16 part = SAVE_BUFFER + 6 + (TwoPlayerMode == 2 && (TwoPlayerTurn & 1) ? SAVE_PART : 0);
    W16(0xD9) = part; W16(0xDB) = 0x007E;
    return part;
}

/* $BBC585: over the file or buffer that $26 points to; results in $5E (sum) and $60 (exclusive or) */
static void make_checksums(void)
{
    u32 file = W16(0x26) | (u32)W8(0x28) << 16;
    W16(0x5E) = W16(0x60) = 0;
    for (u16 i = 6; i != SAVE_CHECKED_END; i += 2) {
        u16 word = mem16(file + i);
        W16(0x5E) += word;
        W16(0x60) ^= word;
    }
}
static bool points_to_memory(void) { return (W8(0x28) == 0x7E && W16(0x26) == SAVE_BUFFER) || (W8(0x28) == 0xB0 && W16(0x26) >= 0x6000 && W16(0x26) < 0x6800); }     /* my_part() and save_file_is_good() */
NATIVE(0xBBC585, make_checksums, RTS, 0) { ASSUME(points_to_memory()); make_checksums(); }

/* $BBC53A */
bool save_file_is_good(u16 file)
{
    ASSUME(file < 3);                                   /* three addresses: $B06008, $B062B0, $B06558 */
    u32 at = rom24(0xBBC579 + file * 4);
    W16(0x26) = at; W16(0x28) = rom16(0xBBC57B + file * 4);
    u16 mark = mem16(at + 4) & 0xFFFE;                  /* $52 and a mode of 0-2 */
    if (mark != 0x0052 && mark != 0x0152 && mark != 0x0252) return false;
    make_checksums();
    return mem16(at) == W16(0x5E) && mem16(at + 2) == W16(0x60);
}
NATIVE(0xBBC53A, save_file_is_good, RTL, C) { cpu.c = save_file_is_good(cpu.a); }

/* $BBC5F4 */
void write_save_buffer(void)
{
    count_completion();
    W8(SAVE_BUFFER + 5) = TwoPlayerMode;
    W8(SAVE_BUFFER + 4) = (TwoPlayerTurn & 1) | 0x52;
    u16 p = my_part();
    W16(p + SV_TIME) = PlayTimeLo; W16(p + SV_TIME + 2) = PlayTimeHi;
    W8(p + SV_COMPLETION) = Completion;
    for (int i = 0; i < 3; i++) W8(p + SV_COINS + i) = W8(0x08CC + i * 2);
    W8(p + SV_LEVEL) = LevelNumber;
    W8(p + SV_KONG) = ActiveKongIndex;
    for (int i = 0; i < 0x30; i++) W8(p + SV_BYTES + i) = W8(0x08D2 + i);
    W16(p + SV_PLACE) = W16(0x06B1); W16(p + SV_PLACE + 2) = W16(0x06AB); W16(p + SV_PLACE + 4) = W16(0x06A9);
    W16(p + SV_OPTIONS) = W16(0x060B);
    GameFlags |= IN_USE;
    W16(p + SV_FLAGS) = GameFlags; W16(p + SV_FLAGS2) = GameFlags2;
    for (int i = 0; i < 0xA0; i++) W8(p + SV_BITS + i) = W8(0x5972 + i);
    make_checksums();
    W16(SAVE_BUFFER) = W16(0x5E); W16(SAVE_BUFFER + 2) = W16(0x60);
}
NATIVE(0xBBC5F4, write_save_buffer, RTL, 0) { write_save_buffer(); }

/* $BBC5CC: the buffer to the battery memory */
static void write_save_file(void)
{
    ASSUME(SaveFile < 3);
    u16 file = rom16(0xBBC5EE + SaveFile * 2);
    Tmp32 = file; Tmp34 = 0x00B0;
    for (int i = 0; i < SAVE_SIZE; i += 2) SRAM16(file + i) = W16(SAVE_BUFFER + i);
}
NATIVE(0xBBC5CC, write_save_file, RTS, 0) { write_save_file(); }

/* $BBC5AB: in a contest the other player's part is written first; the file is written twice then */
static void save_game(void)
{
    if (TwoPlayerMode == 2) {
        swap_players();
        write_save_buffer();
        write_save_file();
        swap_players();
    }
    write_save_buffer();
    write_save_file();
}
NATIVE(0xBBC5AB, save_game, RTL, 0) { save_game(); }

/* $BBC736: the present player's part of the buffer back into the game */
void read_save_buffer(void)
{
    original(0x808F68, RTL);                            /* a new game's state first (kernel) */
    u16 p = my_part();
    GameFlags = W16(p + SV_FLAGS);
    if (!(GameFlags & IN_USE)) return;
    GameFlags2 = W16(p + SV_FLAGS2);
    PlayTimeLo = W16(p + SV_TIME); PlayTimeHi = W16(p + SV_TIME + 2);
    W8(0x0904) = W8(p + SV_COMPLETION);
    for (int i = 0; i < 3; i++) W8(0x08CC + i * 2) = W8(p + SV_COINS + i);
    W8(0xD3) = W8(p + SV_LEVEL);
    W8(0x08A4) = W8(p + SV_KONG);
    for (int i = 0; i < 0x30; i++) W8(0x08D2 + i) = W8(p + SV_BYTES + i);
    W16(0x06B1) = W16(p + SV_PLACE); W16(0x06AB) = W16(p + SV_PLACE + 2); W16(0x06A9) = W16(p + SV_PLACE + 4);
    W16(0x060B) = W16(p + SV_OPTIONS) & 0xFFFD;
    for (int i = 0; i < 0xA0; i++) W8(0x5972 + i) = W8(p + SV_BITS + i);
    W16(0x06A3) |= 0x40;
    set_active_kong(ActiveKongIndex);
}
NATIVE(0xBBC736, read_save_buffer, RTL, 0) { read_save_buffer(); }

/* ---- a contest: each player has a game of their own. $7E5000 and $7E5365 keep three stretches of memory, $365 bytes. */
static const struct { u16 from, size; } player_memory[3] = { { 0x00D1, 8 }, { 0x064A, 0x2BD }, { 0x5972, 0xA0 } };
static u16 player_store(void)
{
    W16(0x28) = 0x007E;
    return W16(0x26) = TwoPlayerTurn ? 0x5365 : 0x5000;
}
static void keep_player(void)                           /* $BBC86F */
{
    u16 to = player_store();
    for (int m = 0; m < 3; m++) for (u16 i = 0; i < player_memory[m].size; i++) W8(to++) = W8(player_memory[m].from + i);
}
static void bring_back_player(void)                     /* $BBC8B7 */
{
    u16 from = player_store();
    for (int m = 0; m < 3; m++) for (u16 i = 0; i < player_memory[m].size; i++) W8(player_memory[m].from + i) = W8(from++);
}
void swap_players(void)
{
    keep_player();
    TwoPlayerTurn ^= 1;
    bring_back_player();
    AnimalType = Animal = 0;
}
NATIVE(0xBBC86F, keep_player, RTS, 0) { keep_player(); }
NATIVE(0xBBC8B7, bring_back_player, RTS, 0) { bring_back_player(); }
NATIVE(0xBBC85B, swap_players, RTL, 0) { swap_players(); }
