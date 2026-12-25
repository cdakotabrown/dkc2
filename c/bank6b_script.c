/* The engine that runs the scripts of the bosses: $B6C00A-$B6D078. docs/bank6b.md "Scripts"
 *
 * A script is a list of words in bank $B6: number of a command, then its arguments. The table at $B6B69F has two routines for each command: one that begins it, and
 * one for each frame until it sets STEP to 0. Most commands are over at once. The first routine gets the address of the arguments in Y and gives back that of the next command. */
#include "bank6b.h"
#include "kernel.h"

enum { COMMANDS = 0xB69F, COMMAND_COUNT = 0x4A };
enum { NUMBERS = 0xFE24 };                      /* by HitsLeft: the bird's numbers for this part of the fight */
enum { PULL_TIMES = 0xD0D1, PULL_TIMES_LAST = 0xD135, LEVEL_LAST_FIGHT = 0x6B, LEVEL_WASP = 0x60 };
enum { ANIM_TURN = 0x0203, ANIM_TURN_PART = 0x0206 };

#define ScriptWait       W16(0x0721)            /* frames */
#define RunTurn          W16(0x0723)            /* for turn_xspeed(): how fast he gets faster */
#define RunEnd           W16(0x0725)            /* x where he brakes */
#define ShotsLeft        W16(0x0727)            /* of this salvo */
#define ShotWait         W16(0x0729)
#define Dust             W16(0x072B)            /* object: goes along with him when he runs, 0 = none */
#define PullTime         W16(0x072D)            /* frames that the gun still draws in air */
#define DustWait         W16(0x072F)
#define SpecialShot      W16(0x0735)            /* object: the shot that turns into something to throw, 0 = none */
#define ShotList         W16(0x0737)
#define Wind             W16(0x0739)            /* object: the air that goes into the gun */

/* the numbers in the table for HitsLeft, bank $B6 */
static u16 number(int offset) { u16 at = b6(NUMBERS + (u16)(HitsLeft << 1)); ASSUME(at >= 0x8000); return b6(at + offset); }      /* there are four */

/* the routines that the scripts of the captain and the brute name in command 2E */
static bool is_shot_routine(u16 a) { return a == 0x8D37 || a == 0xAD02 || a == 0xACF3; }
/* X = $64 = the boss; Y = arguments in ROM */
static u16 commanded(void) { ASSUME(cpu.x == CurObject && cpu.y >= 0x8000); return this_object(); }

/* ---- running a script ------------------------------------------------------------------------------------------------------------------------------- */
/* can this be the routine of a step? For checks: only these addresses are ever in STEP */
bool is_script_step(u16 routine)
{
    for (unsigned n = 0; n < COMMAND_COUNT; n++) if (b6(COMMANDS + n * 4 + 2) == routine) return true;
    return false;
}
/* $B6BA97, command 42: the boss can be hit. While he cannot be touched the original drops two return addresses here and so leaves go_on_with_script(): the same
 * command comes again in the next frame. False: that is the case */
static bool command_open(u16 self, u16 y)
{
    OBJ_MESSAGE(self) = 0;
    OBJ_MESSAGE(other_object(BossPart)) = 0;
    u16 boss = cpu.x = other_object(Boss);
    bool goes_on = !(OBJ_STATE(boss) & BOSS_AWAY);
    if (goes_on) OBJ_STATE(boss) |= 0x0100;
    else SCRIPT_AT(boss) = y - 2;
    STEP(boss) = 0;
    return goes_on;
}

/* $B6D010: the next command. No NATIVE line: command 42 may leave its caller, too */
static bool next_command(void)
{
    enum { COMMAND_OPEN = 0x42 };
    u16 self = this_object();
    u16 at = SCRIPT_AT(self), n = b6(at);
    ASSUME(at >= 0x8000 && n < COMMAND_COUNT);  /* what stands in the scripts */
    /* TntBarrel, to which commands of area bank6a write. An invented one that lies on the stack ($01xx) would overwrite return addresses */
    ASSUME(W16(0x074F) + OBJECT_SIZE <= 0x0100 || W16(0x074F) >= 0x0200);
    u16 begins = b6(COMMANDS + n * 4);
    SCRIPT_AT(self) = begins;                   /* only for the jump */
    STEP(self) = b6(COMMANDS + n * 4 + 2);
    cpu.a = STEP(self); cpu.x = self; cpu.y = at + 2;
    if (n == COMMAND_OPEN) { if (!command_open(self, at + 2)) return false; }
    else original(0xB60000 | begins, RTS);
    cpu.x = CurObject;
    SCRIPT_AT(cpu.x) = cpu.y;
    return true;
}

/* $B6D008: commands until one takes time */
void go_on_with_script(void) { while (next_command() && !STEP(CurObject)) { } }
NATIVE(0xB6D008, go_on_with_script, RTS, X) { ASSUME(cpu.x == CurObject); go_on_with_script(); }

/* ---- small things ---------------------------------------------------------------------------------------------------------------------------------- */
/* lists that are read through the 24-bit pointer; it stays */
void list_from(u16 at) { ASSUME(at >= 0x8000); ListBank = 0xB6; ListAt = at; }
static u16 list_next(void) { u16 v = mem16(ListBank << 16 | ListAt); ListAt += 2; return v; }

/* $B6CF65: kong_contact(), but its OBJ_ATTR stays: it does not turn */
bool contact_keeps_side(u16 how)
{
    u16 self = this_object(), attributes = OBJ_ATTR(self);
    bool hit = kong_contact(how);
    OBJ_ATTR(CurObject) = attributes;
    return hit;
}
/* the zero flag is of X (a plx is the last to set it), not of the result: whoever asks for HIT_BEATEN with beq after it gets nothing */
NATIVE(0xB6CF65, contact_keeps_side, RTL, A | X | Y | C | Z) { u16 x = cpu.x, y = cpu.y; cpu.c = contact_keeps_side(cpu.a); cpu.x = x; cpu.y = y; cpu.z = x == 0; }

/* $B6C44F */
NATIVE(0xB6C44F, put_there, RTS, X | Y) { ASSUME(is_object(cpu.x) && is_object(cpu.y)); put_at(cpu.y, cpu.x); }

/* $B6CB2E: begins to turn round; the picture is turned over by the animation (late_animations()) */
static void begin_to_turn(void)
{
    if (LevelNumber == LEVEL_WASP) return;
    u16 self = this_object(), part = other_object(PART(self));
    NextAnimation = OBJ_ANIMATION(self);
    NextPartAnimation = OBJ_ANIMATION(part);
    OBJ_STATE(self) |= BOSS_TURNS;
    start_animation(ANIM_TURN);
    animate_as(part, ANIM_TURN_PART);
}
NATIVE(0xB6CB2E, begin_to_turn, RTS, X | Y) { ASSUME(cpu.x == CurObject); u16 y = cpu.y; begin_to_turn(); cpu.x = CurObject; cpu.y = y; }

/* the engine of the captain: he turns at once (bank $BA) */
static void captain_turns(void) { cpu.x = CurObject; call(0xBA9480); }

/* ---- flying in a line ------------------------------------------------------------------------------------------------------------------------------ */
/* direction and distances from where it is to the goal */
void aim_line(u16 self)
{
    if (LINE_DX(self) == LINE_DY(self)) { LINE_ERROR(self) = 1; LINE_SHORT(self) = 0; }
    else if (LINE_DX(self) > LINE_DY(self)) { LINE_ERROR(self) = LINE_DX(self) >> 1; LINE_SHORT(self) = LINE_DY(self); }
    else { LINE_ERROR(self) = LINE_DY(self) >> 1; LINE_SHORT(self) = LINE_DX(self); }
}

static void line_across(u16 self)
{
    u16 way = GOAL_X(self) - OBJ_X(self);
    bool left = negative(way);
    LINE_DX(self) = left ? negate(way) : way;
    LINE_DIR_X(self) = left ? 0xFFFF : 1;
    /* it looks where it flies */
    if (!(OBJ_STATE(self) & (BOSS_NO_TURNING | BOSS_TURNS)) && looks_left(self) != left) begin_to_turn();
}

static void line_up_down(u16 self)
{
    u16 way = GOAL_Y(self) - OBJ_Y(self);
    bool up = negative(way);
    LINE_DY(self) = up ? negate(way) : way;
    LINE_DIR_Y(self) = up ? 0xFFFF : 1;
}

/* $B6CB9D: to GOAL_X, GOAL_Y; trembling is left out of the reckoning */
static void begin_line(u16 self, u16 speed)
{
    LINE_SPEED(self) = speed;
    u16 x = OBJ_X(self), y = OBJ_Y(self);
    bool trembles = OBJ_STATE(self) & BOSS_TREMBLES;
    if (trembles) { OBJ_X(self) = TrueX; OBJ_Y(self) = TrueY; }
    line_across(self);
    line_up_down(self);
    aim_line(self);
    if (OBJ_STATE(self) & BOSS_TREMBLES) {
        ASSUME(trembles);
        OBJ_X(self) = x;
        OBJ_Y(self) = y;
    }
}

/* the third argument: steps in a frame, 0 = as the table says */
static u16 speed_or_usual(u16 speed) { return speed ? speed : number(6); }

/* $B6CB77, command 00: to x, y with speed */
NATIVE(0xB6CB77, command_fly_to, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    OBJ_STATE(self) |= BOSS_FLIES;
    GOAL_X(self) = b6(at);
    GOAL_Y(self) = b6(at + 2);
    begin_line(self, speed_or_usual(b6(at + 4)));
    cpu.y = at + 6;
}
/* $B6CB65, command 12: x, y are counted from where it is. The carry of the first sum goes into the second: with x to the left it gets one pixel lower */
NATIVE(0xB6CB65, command_fly_by, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    u32 x = b6(at) + OBJ_X(self);
    GOAL_X(self) = x;
    GOAL_Y(self) = b6(at + 2) + OBJ_Y(self) + (x >> 16);
    begin_line(self, speed_or_usual(b6(at + 4)));
    cpu.y = at + 6;
}

/* $B6C59D: the first arguments of the three commands below */
static u16 goal_from(u16 self, u16 at)
{
    OBJ_STATE(self) |= BOSS_FLIES;
    GOAL_X(self) = b6(at);
    return b6(at + 2);
}
NATIVE(0xB6C59D, goal_from, RTS, A | X | Y) { ASSUME(cpu.y >= 0x8000); cpu.a = goal_from(this_object(), cpu.y); cpu.x = CurObject; }

#define LineHeight       W16(0x06FF)
/* $B6C5AF, command 1E: y is counted from the height that command 1F has set. $B6C591 */
NATIVE(0xB6C5AF, command_fly_to_height, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    GOAL_Y(self) = goal_from(self, at) + LineHeight;
    begin_line(self, speed_or_usual(b6(at + 4)));
    cpu.y = at + 6;
}
NATIVE(0xB6C591, command_set_height, RTS, Y) { u16 self = commanded(); LineHeight = b6(cpu.y); STEP(self) = 0; cpu.y += 2; }

/* $B6C474, command 26: the speed is in a list for HitsLeft */
NATIVE(0xB6C474, command_fly_by_hits, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    GOAL_Y(self) = goal_from(self, at);
    begin_line(self, b6((u16)((u16)(HitsLeft << 1) + b6(at + 4))));
    cpu.y = at + 6;
}

/* $B6C6EF, command 0C: into the corner at the bottom of the picture on its side, speed (0 = as the table says) */
NATIVE(0xB6C6EF, command_fly_to_corner, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    LINE_SPEED(self) = speed_or_usual(b6(at));
    GOAL_X(self) = CameraX + (OBJ_STATE(self) & BOSS_RIGHT ? 0xEA : 0x1A);
    GOAL_Y(self) = 0x0158;
    line_across(self);
    line_up_down(self);
    aim_line(self);
    cpu.y = at + 2;
}

/* $B6CF78 */
static bool arrived(u16 self)
{
    if (OBJ_X(self) != GOAL_X(self) || OBJ_Y(self) != GOAL_Y(self)) return false;
    STEP(self) = 0;
    FightScratch = 1;                           /* the last step of this frame */
    return true;
}
NATIVE(0xB6CF78, arrived, RTS, X | C) { ASSUME(is_object(cpu.x)); cpu.c = arrived(cpu.x); }

static void rider_beside(u16 self)
{
    u16 rider = other_object(RIDER(self));
    if (rider && !(OBJ_STATE(self) & BOSS_TURNS)) OBJ_X(rider) = OBJ_X(self) + (looks_left(self) ? -0x14 : 0x14);
}
static void step_x(u16 self) { OBJ_X(self) += LINE_DIR_X(self); }
static void step_y(u16 self) { OBJ_Y(self) += LINE_DIR_Y(self); }

/* the shorter way: is a step due? */
static bool short_step(u16 self, u16 longer)
{
    u16 error = LINE_ERROR(self) - LINE_SHORT(self);
    bool due = negative(error);
    LINE_ERROR(self) = due ? error + longer : error;
    return due;
}

/* $B6CC53: commands 00 0C 12 1E 26 in each frame */
static void flies(void)
{
    u16 self = this_object(), part = other_object(PART(self));
    if (OBJ_STATE(self) & BOSS_TREMBLES) { OBJ_X(self) = TrueX; OBJ_Y(self) = TrueY; }
    FightScratch = LINE_SPEED(self);
    if (!StepEvery) FightScratch++;
    if (LevelNumber == LEVEL_WASP && HitsLeft >= 3 && !(HitsLeft & 1)) {      /* half a pixel more */
        OBJ_STATE(self) ^= 0x0100;
        if (OBJ_STATE(self) & 0x0100) FightScratch++;
    }
    ASSUME(FightScratch < 0x100 && FightScratch);   /* pixels in a frame */
    if (LINE_DX(self) > LINE_DY(self)) {
        do {
            if (short_step(self, LINE_DX(self))) { step_y(self); OBJ_Y(other_object(BossPart)) = OBJ_Y(self); }
            if (arrived(self)) break;
            step_x(self);
            OBJ_X(other_object(BossPart)) = OBJ_X(self);
            rider_beside(self);
            arrived(self);
        } while (--FightScratch);
    } else if (LINE_DX(self) < LINE_DY(self)) {
        do {
            if (short_step(self, LINE_DY(self))) { step_x(self); OBJ_X(part) = OBJ_X(self); rider_beside(self); }
            if (arrived(self)) break;
            step_y(self);
            OBJ_Y(part) = OBJ_Y(self);
            arrived(self);
        } while (--FightScratch);
    } else {
        do {
            step_x(self);
            OBJ_X(part) = OBJ_X(self);
            rider_beside(self);
            if (arrived(self)) break;
            step_y(self);
            OBJ_Y(part) = OBJ_Y(self);
            arrived(self);
        } while (--FightScratch);
    }
    TrueX = OBJ_X(self);
    TrueY = OBJ_Y(self);
    if (OBJ_STATE(self) & BOSS_TREMBLES) {      /* the list of small ways: bank $BA, OBJ_GROUND of OBJ_MOVEMENT-OBJ_CONSTANTS */
        u16 at = OBJ_GROUND(self);
        OBJ_X(self) += ba(at);
        OBJ_Y(self) += ba(at + 2);
        put_at(part, self);
        if (!--TrembleWait) {
            TrembleWait = 4;
            at += 4;
            OBJ_GROUND(self) = at == OBJ_CONSTANTS(self) ? OBJ_MOVEMENT(self) : at;
        }
    }
    if (RIDER(self)) OBJ_Y(other_object(RIDER(self))) = OBJ_Y(self) - 0x4D;
    if (LevelNumber != LEVEL_WASP && EGG(self)) {
        OBJ_X(other_object(EGG(self))) = OBJ_X(self) + EggSide;
        OBJ_Y(EGG(self)) = OBJ_Y(self) + 0x1B;
    }
}
NATIVE(0xB6CC53, flies, RTS, 0) { flies(); }

/* $B6C603, command 19: trembles from now on: first and last address of the list in bank $BA */
NATIVE(0xB6C603, command_tremble, RTS, Y)
{
    u16 self = commanded(), at = cpu.y;
    OBJ_STATE(self) |= BOSS_TREMBLES;
    OBJ_GROUND(self) = OBJ_MOVEMENT(self) = b6(at);
    OBJ_CONSTANTS(self) = b6(at + 2);
    STEP(self) = 0;
    TrueX = OBJ_X(self);
    TrueY = OBJ_Y(self);
    TrembleWait = 4;
    cpu.y = at + 4;
}

/* ---- hovering --------------------------------------------------------------------------------------------------------------------------------------- */
enum { PATH_CIRCLE = 0xD079, PATH_SIDES = 0xD0B9, PATHS_END = 0xD0D1 };
static u16 begin_hovering(u16 self, u16 frames, u16 next)
{
    HOVER_TIME(self) = frames;
    PATH_AT(self) = PATH_FIRST(self) = PATH_CIRCLE;
    PATH_END(self) = PATH_SIDES;          /* where the next one begins */
    PATH_WAIT(self) = PATH_EVERY(self) = 4;
    return next;
}
/* $B6C9C4, command 08: until it can be hurt; the time is in the table. $B6C9E5, command 0F; $B6C9FF, command 1A: frames, animation */
NATIVE(0xB6C9C4, command_hover_open, RTS, Y)
{
    u16 self = commanded();
    OBJ_STATE(self) |= BOSS_HOVERS;
    LATE_ANIMATION(self) = b6(cpu.y);
    cpu.y = begin_hovering(self, number(0), cpu.y + 2);
}
NATIVE(0xB6C9E5, command_hover_usual, RTS, Y)
{
    u16 self = commanded();
    LATE_ANIMATION(self) = b6(cpu.y);
    cpu.y = begin_hovering(self, number(0x14), cpu.y + 2);
}
NATIVE(0xB6C9FF, command_hover, RTS, Y)
{
    u16 self = commanded();
    LATE_ANIMATION(self) = b6(cpu.y + 2);
    cpu.y = begin_hovering(self, b6(cpu.y), cpu.y + 4);
}

/* $B6CA27: these in each frame. Without a rider the original writes its place to $0006 and $000A */
static void hovers(void)
{
    u16 self = this_object(), part = other_object(PART(self));
    if (!--HOVER_TIME(self)) { OBJ_STATE(self) &= ~BOSS_HOVERS; STEP(self) = 0; return; }
    if (--PATH_WAIT(self)) return;
    PATH_WAIT(self) = PATH_EVERY(self);
    list_from(PATH_AT(self));
    OBJ_X(self) += list_next();
    OBJ_X(part) = OBJ_X(self);
    OBJ_Y(self) += mem16(ListBank << 16 | ListAt);
    OBJ_Y(part) = OBJ_Y(self);
    u16 rider = other_object(RIDER(self));
    OBJ_X(rider) = OBJ_X(self) + (looks_left(self) ? -0x14 : 0x14);
    OBJ_Y(rider) = OBJ_Y(self) - 0x4D;
    u16 next = PATH_AT(self) + 4;
    PATH_AT(self) = next == PATH_END(self) ? PATH_FIRST(self) : next;
}
NATIVE(0xB6CA27, hovers, RTS, 0) { hovers(); }

/* $B6CEBE: the bird is hit: thrown off to the side (way: list at $B6CE3B), and when the animation has said that it is over, it swings to and fro for a while */
void bounce_off(void)
{
    enum { LEFT_END = 0x0120, RIGHT_END = 0x0260 };
    u16 self = this_object(), part = other_object(PART(self));
    if (PATH_AT(self) != PATH_WAIT(self) && !--PATH_EVERY(self)) {      /* here: end of the list, and the wait */
        PATH_EVERY(self) = PATH_FIRST(self);
        list_from(PATH_AT(self));
        u16 x;
        if (negative(OBJ_28(self))) { x = OBJ_X(self) - mem16(ListBank << 16 | ListAt); if (x < LEFT_END) x = LEFT_END; }
        else                        { x = OBJ_X(self) + mem16(ListBank << 16 | ListAt); if (x >= RIGHT_END) x = RIGHT_END; }
        OBJ_X(self) = OBJ_X(part) = x;
        ListAt += 2;
        OBJ_Y(self) += mem16(ListBank << 16 | ListAt);
        OBJ_Y(part) = OBJ_Y(self);
        if (RIDER(self)) {
            OBJ_X(other_object(RIDER(self))) = OBJ_X(self) + (looks_left(self) ? -0x14 : 0x14);
            OBJ_Y(RIDER(self)) = OBJ_Y(self) - 0x4D;
        }
        PATH_AT(self) += 4;
    }
    if (OBJ_STATE(self) & BOSS_IS_HIT) return;
    CurObject = self = other_object(Boss);
    HOVER_TIME(self) = number(2);
    PATH_WAIT(self) = PATH_EVERY(self) = number(0x18);
    PATH_AT(self) = PATH_FIRST(self) = PATH_SIDES;
    PATH_END(self) = PATHS_END;
    STEP(self) = 0xCA27;
}
NATIVE(0xB6CEBE, bounce_off, RTS, 0) { bounce_off(); }
NATIVE(0xB6CEA7, bounce_off_far, RTL, 0) { bounce_off(); }
/* $B6CA9E: called by the animation: the blow is over */
NATIVE(0xB6CA9E, blow_is_over, RTL, X) { OBJ_STATE(other_object(Boss)) &= ~BOSS_IS_HIT; cpu.x = Boss; }

/* ---- where the script goes ------------------------------------------------------------------------------------------------------------------------- */
/* $B6C7B4, command 0D: here it begins again. $B6C7C4, command 14: one address for the left side, one for the right */
NATIVE(0xB6C7B4, command_begin_again_at, RTS, Y) { STEP(commanded()) = 0; ScriptAgain = b6(cpu.y); cpu.y += 2; }
NATIVE(0xB6C7C4, command_begin_again_by_side, RTS, Y)
{
    u16 self = commanded();
    ScriptAgain = b6(cpu.y + (OBJ_STATE(self) & BOSS_RIGHT ? 2 : 0));
    STEP(self) = 0;
    cpu.y += 4;
}
/* $B6C977, command 02: goes on elsewhere: address for the left side, for the right one; 0 = where it begins again */
NATIVE(0xB6C977, command_go_to, RTS, Y)
{
    u16 self = commanded(), at = b6(cpu.y);
    STEP(self) = 0;
    if (!at) cpu.y = ScriptAgain;
    else if (OBJ_STATE(self) & BOSS_RIGHT) cpu.y = b6(cpu.y + 2);
    else cpu.y = at;
}
/* $B6C071, command 2D: elsewhere when the special shot is not there */
NATIVE(0xB6C071, command_go_to_without_shot, RTS, Y)
{
    u16 self = commanded();
    cpu.y = SpecialShot ? cpu.y + 2 : b6(cpu.y);
    STEP(self) = 0;
}

/* ---- waiting --------------------------------------------------------------------------------------------------------------------------------------- */
/* $B6C45A, $B6C464, command 28: frames */
NATIVE(0xB6C45A, command_wait, RTS, Y) { commanded(); ScriptWait = b6(cpu.y); cpu.y += 2; }
NATIVE(0xB6C464, waits, RTS, 0)
{
    ASSUME(is_object(cpu.x));
    if (ScriptWait && !negative(ScriptWait) && --ScriptWait) return;
    STEP(cpu.x) = 0;
}
/* $B6C504, $B6C50E, command 21: until the active Kong is as high as this, or higher */
#define KongHeight       W16(0x0705)
NATIVE(0xB6C504, command_wait_for_kong, RTS, Y) { commanded(); KongHeight = b6(cpu.y); cpu.y += 2; }
NATIVE(0xB6C50E, waits_for_kong, RTS, 0) { if (KongHeight >= OBJ_Y(active_kong())) STEP(this_object()) = 0; }
/* $B6CAD7, command 03: until it has turned round */
NATIVE(0xB6CAD7, waits_for_turn, RTS, 0) { u16 self = this_object(); if (!(OBJ_STATE(self) & BOSS_TURNS)) STEP(self) = 0; }

/* ---- pictures --------------------------------------------------------------------------------------------------------------------------------------- */
/* $B6CAB7: animations for the boss (late) and its part (now), 0 = as it is */
static void animate_from(u16 self, u16 at)
{
    if (b6(at)) LATE_ANIMATION(self) = b6(at);
    u16 part = other_object(PART(self)), n = b6(at + 2);
    if (n) animate_as(part, n);
}
NATIVE(0xB6CAB7, animate_from, RTS, X | Y) { u16 self = commanded(), y = cpu.y; animate_from(self, y); cpu.x = self; cpu.y = y; }
/* $B6CAA9, command 05 */
NATIVE(0xB6CAA9, command_animate, RTS, Y) { u16 self = commanded(), y = cpu.y; animate_from(self, y); STEP(self) = 0; cpu.y = y + 4; }

/* $B6C994, command 01: turns round, and then these two animations */
NATIVE(0xB6C994, command_turn, RTS, Y)
{
    u16 self = commanded();
    NextAnimation = b6(cpu.y);
    NextPartAnimation = b6(cpu.y + 2);
    OBJ_STATE(self) |= BOSS_TURNS;
    LATE_ANIMATION(self) = ANIM_TURN;
    STEP(self) = 0;
    LATE_ANIMATION(other_object(PART(self))) = ANIM_TURN_PART;
    cpu.y += 4;
}

/* $B6CAE3, command 04: priority of both halves; $B6CB0D, command 1B: of the egg in the claws */
NATIVE(0xB6CAE3, command_priority, RTS, Y)
{
    u16 self = commanded();
    FightScratch = b6(cpu.y);
    set_priority(self, FightScratch);
    set_priority(other_object(PART(self)), FightScratch);
    STEP(self) = 0;
    cpu.y += 2;
}
NATIVE(0xB6CB0D, command_egg_priority, RTS, Y)
{
    u16 self = commanded();
    FightScratch = b6(cpu.y);
    if (EGG(self)) set_priority(other_object(EGG(self)), FightScratch);
    STEP(self) = 0;
    cpu.y += 2;
}

/* $B6C4AE, command 25: looks to the Kong. $B6C48A, command 27: the captain looks to the left (not 0) or right (0) */
NATIVE(0xB6C4AE, command_look_to_kong, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    if (looks_left(self) != (OBJ_X(self) >= OBJ_X(active_kong()))) begin_to_turn();
    STEP(CurObject) = 0;
    cpu.y = y;
}
NATIVE(0xB6C48A, command_captain_looks, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    bool left = b6(y);
    if (looks_left(self) != left) captain_turns();
    STEP(self) = 0;
    cpu.y = y + 2;
}

/* ---- state bits ------------------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB6C6BE, command_other_side, RTS, Y)   { u16 self = commanded(); OBJ_STATE(self) ^= BOSS_RIGHT;          STEP(self) = 0; }    /* 13 */
NATIVE(0xB6C6C8, command_no_turning, RTS, Y)   { u16 self = commanded(); OBJ_STATE(self) |= BOSS_NO_TURNING;     STEP(self) = 0; }    /* 10 */
NATIVE(0xB6C6D2, command_turning, RTS, Y)      { u16 self = commanded(); OBJ_STATE(self) &= ~BOSS_NO_TURNING;    STEP(self) = 0; }    /* 11 */
NATIVE(0xB6C51F, command_away, RTS, Y)         { u16 self = commanded(); OBJ_STATE(self) |= BOSS_AWAY;           STEP(self) = 0; }    /* 22 */
NATIVE(0xB6C643, command_can_be_hurt, RTS, Y)  { u16 self = commanded(); OBJ_STATE(self) &= ~BOSS_HARD; PAUSE(self) = 0; STEP(self) = 0; }    /* 1C */
NATIVE(0xB6C635, command_eggs_whole, RTS, Y)   { u16 self = commanded(); TalkEvents &= ~EGGS_BREAK;              STEP(self) = 0; }    /* 18 */
NATIVE(0xB6C7EF, command_egg_ends_pause, RTS, Y) { u16 self = commanded(); TalkEvents |= EGGS_STOP_PAUSE;        STEP(self) = 0; }    /* 0A */
/* $B6C6DC, command 0E: eggs come down by themselves, the first one in the next frame */
NATIVE(0xB6C6DC, command_eggs_fall, RTS, Y)    { u16 self = commanded(); OBJ_STATE(self) |= BOSS_LAYS; FightCount = 1; STEP(self) = 0; }
/* $B6C5BB, command 1D: the same bit; numbers for what is thrown in level $0D: two words from $BAA0E0 by HitsLeft, two arguments */
NATIVE(0xB6C5BB, command_second_bird_begins, RTS, Y)
{
    u16 self = commanded();
    OBJ_STATE(self) |= BOSS_LAYS;
    u16 row = (u16)((HitsLeft - 1) << 2);
    W16(0x06F3) = ba((u32)0xA0E0 + row);
    W16(0x06F7) = ba((u32)0xA0E2 + row);
    W16(0x06FB) = 0;
    W16(0x06F9) = b6(cpu.y);
    W16(0x06FD) = b6(cpu.y + 2);
    W16(0x06F5) = 0;
    FightCount = 0;
    STEP(self) = 0;
    cpu.y += 4;
}

/* ---- other things ----------------------------------------------------------------------------------------------------------------------------------- */
/* $B6C7E0, command 09: things stand still until something ends it */
NATIVE(0xB6C7E0, command_pause, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    cpu.a = 1; cpu.y = 0;
    call(0xB8D1E4);                             /* freeze() */
    STEP(self) = 0;
    cpu.y = y;
}
/* $B6C7FF, command 0B: the picture shakes: across, up and down */
NATIVE(0xB6C7FF, command_shake, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    cpu.a = b6(y); set_nz(cpu.a);
    call(0xB5F0CD);
    cpu.a = b6(y + 2); set_nz(cpu.a);
    call(0xB5F0ED);
    STEP(self) = 0;
    cpu.y = y + 4;
}
/* $B6C68B, command 15: a burst at x, y from where the boss is */
NATIVE(0xB6C68B, command_burst, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    list_from(y);
    spawn_script(0x103A);
    OBJ_X(NewObject) = OBJ_X(self) + list_next();
    OBJ_Y(NewObject) = OBJ_Y(self) + mem16(ListBank << 16 | ListAt);
    STEP(self) = 0;
    cpu.y = y + 4;
}
/* $B6C657, command 16: the rider. $B6C64F, command 17: without it */
NATIVE(0xB6C657, command_rider, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    play_sound(0x0402);
    spawn(0x16);
    u16 rider = RIDER(self) = NewObject;
    OBJ_42(rider) = 0;
    OBJ_X(rider) = OBJ_X(self) + 0x14;
    OBJ_Y(rider) = OBJ_Y(self) - 0x4D;
    STEP(self) = 0;
    OBJ_LAYER(rider)++;
    cpu.y = y;
}
NATIVE(0xB6C64F, command_rider_goes, RTS, Y) { u16 self = commanded(), y = cpu.y; rider_goes(self); STEP(self) = 0; cpu.y = y; }

/* $B6C4F1, command 23: tells an object to break */
#define ToBreak          W16(0x0707)
NATIVE(0xB6C4F1, command_break_it, RTS, Y)
{
    u16 self = commanded();
    if (ToBreak) { OBJ_MESSAGE(other_object(ToBreak)) = MSG_BREAK; ToBreak = 0; }
    STEP(self) = 0;
}
/* $B6C4D3, command 24: sets bit 5 of a word in bank $7E. The argument is an address there */
NATIVE(0xB6C4D3, command_mark, RTS, Y)
{
    commanded();
    W16(b6(cpu.y)) |= 0x0020;
    STEP(other_object(Boss)) = 0;
    cpu.y += 2;
}

/* $B6C52B, command 20: hooks to hang on (type $024) come down from the upper edge: argument = address of number, then x and y (where it stops) of each */
NATIVE(0xB6C52B, command_hooks, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    if (HitsLeft) {
        u16 at = b6(y);
        FightScratch = b6(at);
        ASSUME(FightScratch > 0 && FightScratch < 24);     /* how many, in ROM */
        do {
            spawn_bare(0x1DC8);
            u16 hook = NewObject;
            OBJ_4E(hook) = 0;
            OBJ_X(hook) = b6(at + 2);
            OBJ_Y(hook) = CameraY - 0x40;
            OBJ_46(hook) = b6(at + 4);
            set_priority(hook, 0x3000);
            at += 4;
            OBJ_44(hook) = 0;
        } while (--FightScratch);
        OBJ_STATE(other_object(Boss)) &= ~BOSS_AWAY;
        play_sound(0x0566);
    }
    STEP(self) = 0;
    cpu.y = y + 2;
}

/* ---- the egg in the claws --------------------------------------------------------------------------------------------------------------------------- */
/* $B6C816, command 06 */
NATIVE(0xB6C816, command_take_egg, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    play_sound(0x0564);
    spawn(0xA2);
    u16 egg = EGG(self) = NewObject;
    OBJ_X(egg) = OBJ_X(self) + EggSide;
    OBJ_Y(egg) = OBJ_Y(self) + 0x1B;
    OBJ_0C(egg) = 0;
    STEP(self) = 0;
    cpu.y = y;
}

/* $B6C848, command 07: lets it go. Where it comes down is x of the picture, from the left (argument 0) or right edge; the table for HitsLeft has the
 * rest: speed across, how high it bounces, when it falls faster (docs/bank6b.md "The egg") */
static u16 divide(u16 a, u8 b) { reg16(0x4204, a); reg8(0x4206, b); return regr16(0x4214); }
NATIVE(0xB6C848, command_drop_egg, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    play_sound(0x0565);
    list_from(b6(NUMBERS + (u16)(HitsLeft << 1)) + 4);
    u16 egg = EGG(self), x = list_next();
    ASSUME(is_object(egg));
    if (b6(y)) { FightScratch = 0x0100 - x; x = CameraX + FightScratch; }
    else x += CameraX;
    ListAt += 2;
    u16 speed = mem16(ListBank << 16 | ListAt), way = x - OBJ_X(egg);
    bool left = negative(way);
    EGG_WAY(egg) = left ? negate(way) : way;
    EGG_DIR(egg) = left ? 0xFFFF : 1;
    EGG_XSPEED(egg) = left ? negate(speed) : speed;
    ListAt += 2;
    u8 part = divide(EGG_WAY(egg), (speed + 1) << 4);
    EGG_BRAKE(egg) = EGG_BRAKE_EVERY(egg) = part;
    EGG_ERROR(egg) = 16;
    EGG_XPART(egg) = list_next();
    EGG_LOSS(egg) = list_next();
    EGG_FIRST_LOSS(egg) = list_next();
    EGG_TIME(egg) = list_next();
    u16 every = EGG_FASTER(egg) = mem16(ListBank << 16 | ListAt);
    EGG_YSPEED(egg) = 1;
    EGG_COUNT(egg) = every - 2;
    FallError = every - 3;
    set_priority(egg, 0x3000);
    STEP(self) = 0;
    OBJ_0C(egg) = left ? 0x0302 : 0x02FE;
    EGG(self) = 0;
    OBJ_STATE(egg) |= 0x000B;
    OBJ_COLLIDES(egg) |= 0x0020;
    cpu.y = y + 2;
}

/* called by the animations of the wings, so that the egg goes along with the claws: $B6CF91-$B6CFC9 */
void egg_side(u16 pixels) { EggSide = looks_left(other_object(Boss)) ? negate(pixels) : pixels; }
NATIVE(0xB6CF91, egg_side_3, RTL, X)       { egg_side(3); }
NATIVE(0xB6CF96, egg_side_1, RTL, X)       { egg_side(1); }
NATIVE(0xB6CF9B, egg_side_minus_1, RTL, X) { egg_side(-1); }
NATIVE(0xB6CFA0, egg_side_0, RTL, X)       { egg_side(0); }
NATIVE(0xB6CFA5, egg_side_2, RTL, X)       { egg_side(2); }
NATIVE(0xB6CFAA, egg_side_minus_2, RTL, X) { egg_side(-2); }

/* $B6CFDF: the same for the rider, $B6CFCA-$B6CFDE */
static void rider_side(u16 pixels)
{
    FightScratch = pixels;
    ASSUME(is_object(Boss));
    u16 rider = other_object(RIDER(Boss));
    if (rider) OBJ_X(rider) = OBJ_X(Boss) + (looks_left(Boss) ? negate(pixels) : pixels);
}
NATIVE(0xB6CFDF, rider_side, RTS, 0)       { rider_side(cpu.a); }
NATIVE(0xB6CFCA, rider_side_10, RTL, 0)       { rider_side(10); }
NATIVE(0xB6CFD1, rider_side_0, RTL, 0)        { rider_side(0); }
NATIVE(0xB6CFD8, rider_side_minus_10, RTL, 0) { rider_side(-10); }

/* ---- the captain ------------------------------------------------------------------------------------------------------------------------------------ */
/* $B6C28F: smoke in front of the gun */
static void gun_smoke(void)
{
    spawn(0x017C);
    u16 smoke = NewObject, self = this_object();
    bool left = looks_left(self);
    OBJ_XSPEED(smoke) = left ? 0xFF00 : 0x0100;
    OBJ_X(smoke) = OBJ_X(self) + (left ? -0x28 : 0x28);
    OBJ_Y(smoke) = OBJ_Y(self) - 0x1C;
    OBJ_YTARGET(smoke) = 0xFE80;
    OBJ_42(smoke) = 4;                          /* for turn_xspeed(), turn_yspeed() (probably) */
    OBJ_44(smoke) = 6;
}
NATIVE(0xB6C28F, gun_smoke, RTS, X | Y) { gun_smoke(); cpu.x = CurObject; cpu.y = NewObject; }

/* $B6C20C, $B6C256, command 2A: a salvo. Number of shots and the list of their speeds by HitsLeft, bank $BA; which kind of shot: table $B6C242 */
enum { SALVO_NUMBER = 0xAD14, SALVO_LISTS = 0xAD1E, SHOT_ROUTINES = 0xC242 };
NATIVE(0xB6C20C, command_salvo, RTS, Y)
{
    commanded();
    FightFlags &= ~0x0100;
    ShotsLeft = mem8(0xBA0000 + SALVO_NUMBER + HitsLeft);
    ShotWait = 1;
    ShotList = ba((u32)SALVO_LISTS + (u16)(HitsLeft << 1));
}
NATIVE(0xB6C256, salvo, RTS, 0)
{
    if (--ShotWait) return;
    ASSUME(HitsLeft < 10);                      /* entries of the table */
    gun_smoke();
    start_new_animation(0x027F);
    animate_both(0x0264, 0x0265);
    cpu.x = HitsLeft << 1;
    original(0xB60000 | b6(SHOT_ROUTINES + 2 * HitsLeft), RTS);
    if (!--ShotsLeft) STEP(this_object()) = 0;
}

/* $B6C2DA, $B6C36C, command 29: runs to the other side: speed, how fast he gets faster (turn_xspeed()) */
NATIVE(0xB6C2DA, command_run, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    bool left = looks_left(self);
    OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
    RunTurn = b6(y + 2);
    RunEnd = left ? 0x015A : 0x0240;
    OBJ_XSPEED(self) = left ? 0xFF7F : 0x0081;
    OBJ_XTARGET(self) = left ? negate(b6(y)) : b6(y);
    ScriptWait = 18;
    animate_both(0x0260, 0x0261);
    spawn(0xC6);
    u16 dust = Dust = NewObject;
    OBJ_42(dust) = 0;                           /* height above his feet */
    u16 attributes = (OBJ_ATTR(dust) & ~ATTR_FLIP_X) | (looks_left(self) ? 0 : ATTR_FLIP_X);
    OBJ_ATTR(dust) = FightScratch = attributes;
    DustWait = 10;
    cpu.y = y + 4;
}
static void run_is_over(u16 self)
{
    OBJ_XSPEED(self) = 0;
    OBJ_X_FRACTION(self) = 0;
    STEP(self) = 0;
    CurObject = other_object(Dust);
    remove_object();
    CurObject = other_object(Boss);
    Dust = 0;
    animate_other(other_object(Boss), 0x0262);
    animate_other(other_object(BossPart), 0x0263);
    loop_sound(0x076C, false);
}
static void captain_runs(void)
{
    u16 self = this_object();
    bool starts = false;
    if (ScriptWait) {
        if (--ScriptWait) starts = true;
        else OBJ_VISIBLE(other_object(Dust)) = OBJ_VISIBLE(other_object(Boss));
    }
    if (!starts) {
        turn_xspeed(RunTurn);
        move_by_speed();
        u16 speed = OBJ_XSPEED(self);
        if (negative(speed) ? speed >= 0xFF80 : speed < 0x0080) run_is_over(self);
        else if (negative(speed) ? OBJ_X(self) < RunEnd : OBJ_X(self) >= RunEnd) { OBJ_XTARGET(self) = 0; RunTurn = 10; }     /* brakes */
        else {
            loop_sound(0x076C, true);
            if (!--DustWait) {
                DustWait = 15;
                spawn_bare(looks_left(self) ? 0x2162 : 0x214A);
                OBJ_XSPEED(NewObject) = half(OBJ_XSPEED(self));
            }
        }
    }
    self = CurObject;
    put_at(other_object(BossPart), self);
    if (Dust) { OBJ_X(other_object(Dust)) = OBJ_X(self); OBJ_Y(Dust) = OBJ_Y(self) + OBJ_42(Dust); }
}
NATIVE(0xB6C36C, captain_runs, RTS, 0) { captain_runs(); }

/* $B6C0A0, $B6C122, command 2B: the gun draws in air and the Kong with it. By HitsLeft: frames, strength, how much that changes at random */
static u16 pull_numbers(void) { return b6((LevelNumber == LEVEL_LAST_FIGHT ? PULL_TIMES_LAST : PULL_TIMES) + (u16)(HitsLeft << 1)); }
NATIVE(0xB6C0A0, command_pull, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    PullTime = b6(pull_numbers());
    animate_both(0x026A, 0x026B);
    spawn(0xC8);
    u16 wind = Wind = NewObject;
    OBJ_ATTR(wind) = FightScratch = (OBJ_ATTR(wind) & ~ATTR_FLIP_X) | (OBJ_ATTR(self) & ATTR_FLIP_X);
    put_at(wind, self);
    cpu.y = y;
}
/* $B6C0FF */
static void wind_stops(void)
{
    CurObject = other_object(Wind);
    remove_object();
    loop_sound(0x0770, false);
    loop_sound(0x0476, false);
    CurObject = other_object(Boss);
    Wind = 0;
}
NATIVE(0xB6C0FF, wind_stops, RTS, X) { wind_stops(); cpu.x = CurObject; }

static void captain_pulls(void)
{
    u16 self = this_object();
    if (!--PullTime) {
        FightFlags |= 0x0100;
        STEP(self) = 0;
        animate_both(0x025E, 0x025F);
        wind_stops();
        return;
    }
    loop_sound(0x0770, true);
    loop_sound(0x0476, true);
    u16 kong = active_kong();
    if (looks_left(self) ? (u16)(OBJ_X(self) - 0x2A) < OBJ_X(kong) : (u16)(OBJ_X(self) + 0x2A) >= OBJ_X(kong)) {        /* the Kong is at the gun: in */
        FightFlags |= 0x0100;
        PullTime = 0;
        wind_stops();
        if (!(OBJ_COLLIDES(kong) & 0x80) && ask_kong_action(ASK_SWALLOWED))
            KongActionValue = ~OBJ_ATTR(other_object(Boss)) & ATTR_FLIP_X;
        animate_both(0x026D, 0x026E);
        STEP(this_object()) = 0xC20B;           /* stays */
        return;
    }
    u16 numbers = pull_numbers(), change = b6(numbers + 4);
    if (next_random() & 0x8000) change = negate(change);
    cpu.a = change + b6(numbers + 2);
    call(0xB3E3AF);                             /* draw_kong() */
}
NATIVE(0xB6C122, captain_pulls, RTS, 0) { captain_pulls(); }
NATIVE(0xB6C20B, nothing, RTS, 0) { }           /* the step after the Kong has been swallowed: what comes next, the Kong's states start */

/* $B6C00A, command 2E: something comes out of the gun: script, x, y, routine that gives it its speed, and where the smoke is from there. The barrel with the
 * second Kong only if there is none yet */
NATIVE(0xB6C00A, command_shoot, RTS, Y)
{
    enum { SCRIPT_KONG_BARREL = 0x2216 };
    u16 self = commanded(), y = cpu.y;
    u16 what = b6(y);
    if (what != SCRIPT_KONG_BARREL || !W16(0x073B)) {
        FightFlags &= ~0x0100;
        spawn(0x017C);
        OBJ_X(NewObject) = b6(y + 2) + b6(y + 8);
        OBJ_Y(NewObject) = b6(y + 4) + b6(y + 10);
        start_new_animation(0x026F);
        spawn_script(what);
        OBJ_X(NewObject) = b6(y + 2);
        OBJ_Y(NewObject) = cpu.a = b6(y + 4);
        cpu.x = cpu.y = y;
        ASSUME(is_shot_routine(b6(y + 6)));
        original(0xB60000 | b6(y + 6), RTS);
    }
    STEP(self) = 0;
    cpu.y = y + 12;
}
/* $B6C082, command 2C: the special shot flies away (probably). Without one the original makes the picture dark and stops the processor: `stp` */
NATIVE(0xB6C082, command_shot_goes, RTS, Y)
{
    u16 self = commanded(), y = cpu.y;
    STEP(self) = 0;
    ASSUME(SpecialShot);
    animate_other(SpecialShot, 0x0277);
    cpu.y = y;
}

/* ---- two types of the captain's fight --------------------------------------------------------------------------------------------------------------- */
/* $B6D02E: his other object is made when it is missing; FIGHT_... bit 9 starts both animations */
NATIVE(0xB6D02E, two_parts, OBJ, 0)
{
    u16 self = this_object();
    if (!PART(self)) { spawn(0x010C); PART(self) = NewObject; }
    if (FightFlags & 0x0200) {
        FightFlags &= ~0x0200;
        start_animation(0x01E7);
        animate_other(other_object(PART(self)), 0x01E8);
    }
    run_animation();
}
NATIVE(0xB6D06E, only_animates, OBJ, 0) { this_object(); run_animation(); }
