/* Out of a level ($BBBDC4-$BBC056): by the pause, by an exit, by losing the last life. Decides what comes next: the map, another stage (a
 * room, a bonus room, the stage one came from), a talk before a bonus room, the end of the game. None of these routines returns: each ends in
 * a mode's set-up (leave_to, c/game.h). docs/loader.md, "Leaving a level". */
#include "game.h"
#include "kernel.h"
#include "loader.h"

#define Mount               W16(0x006C)
#define MountType           W16(0x006E)
#define StageAsked          W16(0x08C8)     /* the stage that is loaded next; LevelNumber gets it */
#define LeaveFlags          W16(0x08C6)     /* 8000: back from a room or to the map by losing, not by an exit (probably) */
#define CollectedThings     W16(0x0902)
#define ReachedHalf         W16(0x08AA)
#define HalfLevel           W16(0x08AC)
#define HalfAnimalType      W16(0x08AE)
#define HalfCollectedThings W16(0x08B2)
#define MapNumber           W16(0x06B1)
#define WayFlags            W16(0x06A3)
#define MapPlaceNext        W16(0x06AD)
#define RoadPoint           W16(0x06AF)
#define NewPlaceState       W16(0x06CF)     /* what happened in the level, for the place on the map */
#define MapArrival          W16(0x06D1)     /* how the Kongs come back to the map: bits 1, 2, 4 and the values 1 and $0A are set here (shop area reads it) */
#define NextKind            W16(0x06D9)     /* set by open_ways(): kind and stage of what follows the last fight */
#define NextStage           W16(0x06DB)
#define LastTalkFrame       W16(0x067D)
#define TalkWho             W16(0x0650)
enum { MODE_LOAD_LEVEL = 0x87E1, MODE_GAME_OVER = 0xFA7C };
enum { TALK_BEFORE_BONUS = 0xBBBFB9 /* ($20) = $8CC9, the talk screens' frame, and the sleep */ };

static void forget_new_ways(void)    { original(0xBBC0A4, RTS); }
static void take_over_bananas(void)  { original(0xBBC007, RTS); }
static void choose_next_player(void) { original(0xBBBED7, RTS); }
static void choose_mount(void)       { original(0xBBC059, RTS); }
static void check_exit(void)         { original(0xBBC116, RTS); }
static void open_ways(void)          { original(0xBBC07E, RTS); }
static void keep_marks(void)         { original(0xBBBD8E, RTS); }
static void add_new_way(u16 from, u16 to) { cpu.y = from; cpu.a = to; original(0xBBC0DD, RTS); }
static u16 swapped(u16 v) { return v << 8 | v >> 8; }

__attribute__((noreturn)) static void to_map(u16 map) { cpu.a = map; leave_to(OPEN_MAP); }
__attribute__((noreturn)) static void to_stage(void) { cpu.a = MODE_LOAD_LEVEL; leave_to(SET_MODE_AND_WAIT); }

/* $BBBDC4: Select in the pause on a level that is done, or the pause's code (c/kernel_pads.c): back to the level's place on the map */
static void leave_by_pause(void)
{
    push8(cpu.db); cpu.db = 0xBB;               /* never taken off again: the map starts the stack anew */
    forget_new_ways();
    take_over_bananas();
    NewPlaceState = 3; MapArrival = 0x0A;
    WayFlags |= 0x0040;
    MapPlaceNext = 0; RoadPoint = 0;
    MountType = 0; Mount = 0;
    StageAsked = LevelNumber = MapLevel;
    CollectedThings = 0; Entrance = 0;
    to_map(MapNumber);
}
NATIVE(0xBBBDC4, leave_by_pause, JMP, 0) { leave_by_pause(); }

/* $BBBF30: the exit leads to a level of the map (kinds 0, 3, 4, 5 of the stage behind it): the level is done. A new level opens its way. */
__attribute__((noreturn)) static void exit_to_map(void)
{
    CollectedThings = 0; Entrance = 0; MountType = 0; Mount = 0;
    ReachedHalf = 0; HalfLevel = 0; HalfAnimalType = 0; HalfCollectedThings = 0;
    if (MapLevel != StageAsked) {
        NewPlaceState = ActiveKongIndex + 2;
        add_new_way(MapLevel, StageAsked);
        open_ways();
    }
    LevelNumber = MapLevel = StageAsked;
    Entrance = 0;
    LeaveFlags &= ~0x8000;
    choose_next_player();
    to_map(MapNumber);
}

/* $BBBF81: the exit leads to a bonus room or a room (kinds 1, 2): the way back is kept. A bonus room with a text ($056B) shows it first. */
__attribute__((noreturn)) static void exit_to_room(void)
{
    keep_marks();
    ReturnLevel = LevelNumber; ReturnEntrance = ExitEntrance;
    LevelNumber = StageAsked; Entrance = 0;
    if (W16(OTHER_STAGE) == 1 && (W16(OTHER_STAGE + 0x18) & 0xFF)) {
        LastTalkFrame = 0xB1B9;
        TalkWho = (W16(OTHER_STAGE + 0x18) & 3) - 1;
        leave_to(TALK_BEFORE_BONUS);
    }
    to_stage();
}

/* $BBBEF8, kinds 0, 4, 5, 6 of the stage that is left: by an exit. What the stage behind the exit is decides. */
__attribute__((noreturn)) static void leave_by_exit(void)
{
    check_exit();
    StageAsked = W16((u16)(STAGE + ST_EXITS + ExitTaken * 2)) & 0x01FF;
    cpu.a = swapped(ExitEntrance) | StageAsked; cpu.x = OTHER_STAGE; original(0xBBAF0F, RTL);     /* read_stage */
    switch (W16(OTHER_STAGE) & 7) {
    case 1: case 2: exit_to_room();
    case 6:                                     /* $BBBFC8: straight into it. No stage of kind 6 was seen behind an exit */
        LevelNumber = StageAsked; Entrance = 0;
        LeaveFlags &= ~0x8000;
        to_stage();
    default: exit_to_map();
    }
}

/* $BBBFE3, kind 2 (a room): back to the stage it was entered from */
__attribute__((noreturn)) static void back_from_room(void)
{
    LeaveFlags |= 0x8000;
    StageAsked = ReturnLevel; Entrance = ReturnEntrance;
    LevelNumber = StageAsked;
    GameFlags |= 0x0080;
    to_stage();
}

/* $BBC019, kind 3 (the last fight): what open_ways() names comes next, on the island's map */
__attribute__((noreturn)) static void leave_last_fight(void)
{
    NewPlaceState = ActiveKongIndex + 2; MapArrival = 1;
    MountType = 0; Mount = 0;
    open_ways();
    StageKind = NextKind; StageAsked = NextStage;
    Entrance = 0;
    LeaveFlags &= ~0x8000;
    choose_next_player();
    to_map(0);
}

/* $BBBE01: a Kong has left the level, by an exit or by losing a life (ExitTaken = $FFFF).
 * Before anything else the original looks at the reset vector in the ROM's header ($C0FFFC): if it is not the game's own ($83F7), the Kongs are
 * thrown back to the map as if a life were lost, whatever the level. A guard against a changed start (a copier's or a cheat device's code). */
static void level_is_left(void)
{
    W16(0x28) = 0x00C0; W16(0x26) = 0x2139;     /* the pointer the original reads through: $C02139 + $DEC3 */
    if ((u16)(rom16(0xC0FFFC) - 0x1248) != 0x71AF) ExitTaken = rom16(0xBBBE43);         /* $FFFF: the operand of a cmp */
    call_near(0xBBBE24);
    push8(cpu.db); cpu.db = 0xBB;
    forget_new_ways();
    cpu.a = swapped(Entrance) | LevelNumber; original(0xBBAF0C, RTL);                   /* read_this_stage */
    NewPlaceState = 1;
    if (ExitTaken != 0xFFFF) {
        call_near(0xBBBE4F);
        switch (StageKind & 7) {
        case 1: take_over_bananas(); choose_mount(); back_from_room();                  /* $BBBFDD: a bonus room */
        case 2: back_from_room();
        case 3: leave_last_fight();
        default: leave_by_exit();
        }
    }
    /* a life was lost: back to the map, the level not done */
    LeaveFlags |= 0x8000;
    Entrance = 0; MountType = 0; Mount = 0; CollectedThings = 0;
    StageAsked = LevelNumber = MapLevel;
    MapArrival &= ~3;
    if (Lives & 0x8000) { call_far(0xBBBE7A); cpu.a = MODE_GAME_OVER; leave_to(SET_MODE_AND_WAIT); }   /* the original calls it (jsl) and never comes back */
    MapArrival |= 2;
    ExitTaken = 0;
    choose_next_player();
    to_map(MapNumber);
}
NATIVE(0xBBBE01, level_is_left, JMP, 0)
{
    /* the stage's own kind is read anew before it is used: the stages' kinds are 0-6, the table at $BBBE92 has 7 entries */
    ASSUME((LevelNumber & 0xFF) < 206);          /* the table of stages at $FD0000 has 206 entries (read_stage) */
    /* as check_exit ($BBC116): an exit is 0-7; far beyond that the word looked up is no longer in the memory */
    ASSUME(ExitTaken == 0xFFFF || (ExitTaken & 0x7FFF) < 0x0D00);
    level_is_left();
}

/* $BBBEA0: after "game over". In a contest the other player goes on if they have lives left; otherwise the game starts again. */
static void after_game_over(void)
{
    if (TwoPlayerMode == 2) {
        original(0xBBC85B, RTL);                /* swap_players */
        if (!(Lives & 0x8000)) {
            original(0xBBC85B, RTL);
            original(0xBBC736, RTL);            /* read_save_buffer */
            MapArrival |= 2; MapArrival &= ~5;
            ExitTaken = 0;
            choose_next_player();
            to_map(MapNumber);
        }
    }
    leave_to(RESTART);
}
NATIVE(0xBBBEA0, after_game_over, JMP, 0) { after_game_over(); }
