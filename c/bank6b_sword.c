/* The flying sword of level $21, over the lava: $B6D1A1-$B6E8FB. docs/bank6b.md "The sword"
 *
 * Type $2A4 does all the thinking; BossPart (type $2C8) is a second picture at the same place that feels the Kongs, too, PART (type $2C4) a third one that is seen while it shoots. Six hits with barrels
 * (c/bank6b_things.c). After the first three it cannot be hurt until the Kongs have got to the other side, over hooks that come down for them. From then on it chases them. */
#include "bank6b.h"

enum { HITS = 6, CHASES_BELOW = 4, HITS_FALLS_APART = 3 };
enum { FIRE = 0x0769, SOUND_STRUCK = 0x066B, SOUND_BEATEN = 0x0768, SOUND_SPLASH = 0x051E, SCENE_BEATEN = 12, KONG_BEATEN = 0x05, KONG_FALLS = 0x3B };
/* routines of the steps */
enum { STEP_ENTERS = 0xD9DD, STEP_LOOKS_ROUND = 0xD9B0, STEP_STRIKES = 0xDA16, STEP_BRAKES = 0xDA5F, STEP_GOES_ON = 0xDA93, STEP_HURT = 0xE3EA, STEP_FALLS_APART = 0xE80D, STEP_COMES_BACK = 0xE46E };
enum { WAY_ROUND = 0xD897, WAY_ROUND_END = 0xD923, WAY_BACK = 0xE8FC, WAY_BACK_END = 0xE97C };
enum { GRIP_USUAL = 0xAB44, GRIP_SHOOTS = 0xAB48, GRIP_TURNED = 0x50 };        /* bank $BA; when it is turned the numbers $50 further on */
enum { ROCK_STEPS = 0xA6BC, ROCK_STEPS_END = 0xA6D0, FALL_STEPS = 0xAABE, FALL_STEPS_END = 0xAAE8 };
enum { FLICKER_HURT = 0xE08F, FLICKER_CALM = 0xE0A3, FLICKER_CALM_END = 0xE0B3 };
enum { BARREL_PLACES = 0xD451, BARREL_PLACES_2 = 0xD463, HOOKS = 0xE0B3, PIECES = 0xA222, PICTURE_BOXES = 0xA6D0, FIRST_PICTURE = 0x1F3C };
enum { MIDDLE_X = 0x050E, LEFT_END = 0x042D, RIGHT_END = 0x05F5 };
enum { CONTACT_HURTS = 0x0C7B, TOUCH_FRAMES = 20 };

/* the original sets the data bank to $BA for the tables there */
NATIVE(0xB6D923, bank_ba, RTS, A | X | Y) { cpu.db = 0xBA; }

static bool is_sword_step(u16 a)
{
    return a == STEP_ENTERS || a == STEP_LOOKS_ROUND || a == STEP_STRIKES || a == STEP_BRAKES || a == STEP_GOES_ON || a == STEP_HURT || a == STEP_FALLS_APART || a == STEP_COMES_BACK;
}

u16 sword_numbers(bool with_anger) { return b6(SWORD_NUMBERS + (u16)((HitsLeft + (with_anger && Anger ? 1 : 0)) << 1)); }

static void push_kong_off(void) { cpu.a = 0x1E; cpu.y = 0xFE00; call(0xB3A600); }

/* ---- colours --------------------------------------------------------------------------------------------------------------------------------------------- */
static void flicker_begins(u16 list, u16 end, u16 every)
{
    FlickerEvery = FlickerWait = every;
    FlickerAt = FlickerFirst = list;
    FlickerEnd = end;
}
/* $B6E068 */
static void calm_colours(void)
{
    if (FlickerFirst != FLICKER_CALM) flicker_begins(FLICKER_CALM, FLICKER_CALM_END, 6);
}
NATIVE(0xB6E068, calm_colours, RTS, X) { u16 x = cpu.x; calm_colours(); cpu.x = x; }

/* the next palette of the list: its address in bank $FD ($B6D835) or its number ($B6D869) */
static void flicker(bool by_number)
{
    if (--FlickerWait) return;
    FlickerWait = FlickerEvery;
    cpu.a = mem16((u32)cpu.db << 16 | FlickerAt);
    cpu.x = this_object();
    call(by_number ? 0xBB8C44 : 0xBB8C40);
    FlickerAt += 2;
    if (FlickerAt == FlickerEnd) FlickerAt = FlickerFirst;
}
NATIVE(0xB6D835, flicker, RTS, 0)     { flicker(false); }
NATIVE(0xB6D82B, flicker_far, RTL, 0) { flicker(false); }
NATIVE(0xB6D869, flicker_by_number, RTS, 0) { flicker(true); }
/* only while it is angry. Nobody calls these */
NATIVE(0xB6D82F, flicker_angry, RTS, 0)           { if (Anger) flicker(false); }
NATIVE(0xB6D827, flicker_angry_far, RTL, 0)       { if (Anger) flicker(false); }
NATIVE(0xB6D863, flicker_angry_by_number, RTS, 0) { if (Anger) flicker(true); }

/* ---- the place of the picture ------------------------------------------------------------------------------------------------------------------------------ */
/* the hilt is not where the animation has its middle: GRIP says how far. Added ($B6DB52) for as long as the animation runs, then taken off ($B6DB86) */
static void grip(u16 self, u16 list, bool add)
{
    if (OBJ_STATE(self) & SWORD_TURNS) list += GRIP_TURNED;
    ASSUME(list >= 0x8000);                     /* ROM */
    u16 x = ba(list), y = ba(list + 2);
    OBJ_X(self) += looks_left(self) == add ? negate(x) : x;
    OBJ_Y(self) += add ? y : negate(y);
}
static void add_grip(u16 self)      { grip(self, GRIP(self), true); }
static void take_off_grip(u16 self) { grip(self, GRIP(self), false); }
NATIVE(0xB6DB52, add_grip, RTS, X)      { ASSUME(is_object(cpu.x)); u16 x = cpu.x; grip(x, cpu.y, true); cpu.x = x; cpu.db = 0xB6; }
NATIVE(0xB6DB86, take_off_grip, RTS, X) { ASSUME(is_object(cpu.x)); u16 x = cpu.x; grip(x, cpu.y, false); cpu.x = x; cpu.db = 0xB6; }

static void change_grip(u16 self, u16 list) { take_off_grip(self); GRIP(self) = list; add_grip(self); }

/* $B6DBBA, called by its animations: the next pair of the list */
NATIVE(0xB6DBBA, next_grip, RTL, X) { ASSUME(is_object(cpu.x)); u16 self = cpu.x; if (GRIP(self)) change_grip(self, GRIP(self) + 4); cpu.x = self; }

/* $B6DC9B: it follows the Kong; with less than four hits left it chases them */
static void follow_kong(void) { OBJ_STATE(other_object(Boss)) |= HitsLeft < CHASES_BELOW ? SWORD_CHASES | SWORD_FOLLOWS : SWORD_FOLLOWS; }
NATIVE(0xB6DC9B, follow_kong, RTS, X) { u16 x = cpu.x; follow_kong(); cpu.x = x; }

/* $B6DB36, called by its animations: the shot is over */
NATIVE(0xB6DB36, shooting_ends, RTL, X)
{
    ASSUME(is_object(cpu.x));
    u16 self = cpu.x;
    OBJ_STATE(self) &= ~SWORD_SHOOTS;
    follow_kong();
    change_grip(self, GRIP_USUAL);
    cpu.x = self;
}

/* small things for its animations. X = the object */
NATIVE(0xB6DBD2, to_the_sword, RTL, X) { ASSUME(is_object(cpu.x)); put_at(cpu.x, other_object(Boss)); }
NATIVE(0xB6DBE0, part_appears, RTL, X)
{
    ASSUME(is_object(cpu.x) && is_object(PART(cpu.x)));
    u16 self = cpu.x;
    OBJ_VISIBLE(PART(self)) = 0;
    CurObject = PART(self);
    start_animation(0x020F);
    cpu.x = CurObject = self;
}
NATIVE(0xB6DBF6, hides, RTL, X) { ASSUME(is_object(cpu.x)); OBJ_VISIBLE(cpu.x) = HIDDEN; }
static void flip(u16 object) { OBJ_ATTR(object) ^= ATTR_FLIP_X; }
NATIVE(0xB6DC23, flip, RTS, X)     { ASSUME(is_object(cpu.x)); flip(cpu.x); }
NATIVE(0xB6DC1F, flip_far, RTL, X) { ASSUME(is_object(cpu.x)); flip(cpu.x); }
NATIVE(0xB6DC2B, all_flip, RTL, 0)
{
    ASSUME(is_object(cpu.x));
    u16 self = cpu.x, part = other_object(PART(self)), front = other_object(BossPart);
    flip(self);
    if (part) flip(part);
    if (front) flip(front);
}

/* $B6DBFC: begins to turn round */
static void begin_to_turn(u16 self)
{
    if (BossPart) { CurObject = other_object(BossPart); start_animation(0x0216); CurObject = self; }
    start_animation(0x0215);
    OBJ_STATE(CurObject) |= SWORD_TURNS;
}
NATIVE(0xB6DBFC, sword_turns, RTS, X) { ASSUME(is_object(cpu.x) && cpu.x == CurObject); begin_to_turn(cpu.x); cpu.x = CurObject; }

/* $B6DC3F, called by its animation: it has turned. The end is a trap for changed cartridges: the word at $808413 is an instruction of the start of the game
 * that such cartridges change; then all state bits are inverted. Here it is always right */
NATIVE(0xB6DC3F, has_turned, RTL, 0)
{
    enum { INSTRUCTION = 0x808413, EXPECTED = 0xAB82 };
    ASSUME(is_object(cpu.x));
    u16 self = cpu.x;
    if (GRIP(self)) take_off_grip(self);
    OBJ_STATE(self) &= ~SWORD_TURNS;
    if (GRIP(self)) { GRIP(self) = GRIP_USUAL; add_grip(self); }
    start_animation(Anger ? 0x021A : 0x0210);
    if (rom16(INSTRUCTION) != EXPECTED) OBJ_STATE(other_object(Boss)) ^= 0xFFFF;
}

/* ---- barrels and hooks for the Kongs ------------------------------------------------------------------------------------------------------------------------ */
/* $B6D3C1: the barrel is used up: the next one in $50 frames. The barrel calls this, too, with itself in $64: then the bit and the 0 go into the barrel */
void barrel_is_gone(void)
{
    u16 self = this_object();
    OBJ_STATE(self) |= SWORD_BARREL_DUE;
    ScriptAgain = OBJ_STATE(other_object(Boss)) & SWORD_HARD && Anger ? Anger + 20 : 80;
    THROWN(self) = 0;
}
NATIVE(0xB6D3C1, barrel_is_gone, RTS, X) { barrel_is_gone(); cpu.x = CurObject; }

/* $B6D424: one of the places of a list: how many, then the places. A random number that is exactly the count takes the word behind them */
static u16 random_place(u16 count_at, bool carry)
{
    u16 random = FightScratch = random_number(carry);
    reg16(0x4204, random);
    if (b6(count_at) < random) { reg8(0x4206, b6(count_at)); random = regr16(0x4216); }
    return random << 1;
}
NATIVE(0xB6D424, random_place, RTS, X | Y) { ASSUME(cpu.db == 0xB6 && cpu.y == BARREL_PLACES); u16 x = cpu.x; cpu.y = random_place(cpu.y, cpu.c); cpu.x = x; }

/* $B6D3EB: a barrel falls down on the side where the Kongs are. Both sides take the count from the first list */
static void next_barrel(void)
{
    spawn(0xB0);
    u16 self = other_object(Boss), barrel = NewObject;
    bool side = OBJ_STATE(self) & SWORD_BARREL_SIDE;
    u16 place = random_place(BARREL_PLACES, cpu.c);
    u16 x = b6((side ? BARREL_PLACES_2 : BARREL_PLACES + 2) + place);
    OBJ_X(other_object(barrel)) = x;
    OBJ_YSPEED(barrel) = 0x0340;
    OBJ_Y(barrel) = 0x0120;
    THROWN(self) = barrel;
}
NATIVE(0xB6D3EB, next_barrel, RTS, 0) { next_barrel(); }

/* $B6D358 */
static void look_after_barrel(void)
{
    u16 self = this_object();
    if (!HitsLeft) return;
    u16 barrel = other_object(THROWN(self)), type = OBJ_TYPE(barrel);
    if (type == TYPE_BARREL || type == TYPE_BARREL_COMES) {
        /* lies there, but the Kongs have to go to the other side: away with it */
        if (OBJ_STATE(barrel)) return;
        if (OBJ_STATE(self) & SWORD_BARREL_SIDE ? OBJ_X(barrel) >= MIDDLE_X : OBJ_X(barrel) < MIDDLE_X) return;
        OBJ_STATE(barrel) = 5;
        barrel_is_gone();
    } else if (!(OBJ_STATE(self) & SWORD_BARREL_DUE)) barrel_is_gone();
    else if (!--ScriptAgain) {
        OBJ_STATE(self) &= ~SWORD_BARREL_DUE;
        next_barrel();
    }
}
NATIVE(0xB6D358, look_after_barrel, RTS, 0) { look_after_barrel(); }

/* $B6DF9F: hooks come down after a hit and go when the Kongs stand on the other side */
static void look_after_hooks(void)
{
    u16 self = this_object(), state = OBJ_STATE(self);
    if (!HitsLeft || !(state & SWORD_WANTS_HOOKS)) {
        if (HitsLeft) {
            if (state & SWORD_LAST_HOOKS) return;
            u16 kong = active_kong();
            if (state & SWORD_BARREL_SIDE ? OBJ_X(kong) < MIDDLE_X : OBJ_X(kong) >= MIDDLE_X) return;
            if (OBJ_STATE(kong)) return;        /* stands or walks */
        }
        OBJ_STATE(self) |= SWORD_HOOKS_GO;
        if (HitsLeft >= CHASES_BELOW) { Anger = 0; calm_colours(); }
        return;
    }
    if (state & SWORD_LAST_HOOKS) return;
    if (state & SWORD_HAS_HOOKS) { OBJ_STATE(self) |= SWORD_HOOKS_GO; return; }     /* the old ones first */
    OBJ_STATE(self) &= ~(SWORD_WANTS_HOOKS | SWORD_HOOKS_GO);
    if (HitsLeft == HITS_FALLS_APART) {         /* the hooks of the level's list */
        W16(0x0923) = 1;
        FightFlags |= FIGHT_LAST_HOOKS;
        OBJ_STATE(self) |= SWORD_LAST_HOOKS;
        return;
    }
    u16 at = b6(HOOKS + (u16)((HitsLeft - 1) << 1));
    if (!at) return;
    FightScratch = b6(at);
    ASSUME(FightScratch && FightScratch < 24);  /* ROM */
    do {
        spawn_bare(0x1DC8);
        u16 hook = other_object(NewObject);
        OBJ_X(hook) = b6(at + 2);
        OBJ_46(hook) = b6(at + 4);
        at += 4;
        OBJ_44(hook) = 0;
    } while (--FightScratch);
    OBJ_44(NewObject)++;                        /* the last one */
}
NATIVE(0xB6DF9F, look_after_hooks, RTS, 0) { look_after_hooks(); }

/* ---- it is hit ----------------------------------------------------------------------------------------------------------------------------------------------- */
/* $B6E275. $64 is the half that was struck */
void sword_is_hit(void)
{
    u16 struck = this_object(), self = other_object(Boss);
    OBJ_STATE(self) &= ~SWORD_TURNS;
    if (BossPart) { CurObject = other_object(BossPart); start_animation(0x0211); }
    play_sound(SOUND_STRUCK);
    CurObject = struck;
    start_animation(0x0210);
    if (!--HitsLeft) {
        cpu.a = SCENE_BEATEN; call(0xBBC16B);
        CurObject = struck;
        cpu.db = 0xB6;
        OBJ_STATE(self) = (OBJ_STATE(self) & ~SWORD_LAST_HOOKS) | SWORD_HOOKS_GO;
        PiecesLeft = ba(PIECES);
        PieceAt = PIECES + 2;
    }
    if (HitsLeft != HITS_FALLS_APART) {
        Anger = HitsLeft >= CHASES_BELOW ? 0xFFFF : 0x0163;
        flicker_begins(FLICKER_HURT, FLICKER_CALM, 5);
    }
    u16 numbers = sword_numbers(false);
    OBJ_28(self) = b6(numbers + 6);
    if (GRIP(self)) change_grip(self, GRIP_SHOOTS);
    OBJ_STATE(self) &= ~SWORD_SHOOTS;
    OBJ_VISIBLE(other_object(PART(self))) = HIDDEN;
    FightCount = 0;
    REST(self) = 1;
    OBJ_MESSAGE(self) = 0;
    u16 state = OBJ_STATE(self) | SWORD_HARD;
    if (HitsLeft >= CHASES_BELOW) state |= SWORD_WANTS_HOOKS;
    OBJ_STATE(self) = (state ^ SWORD_BARREL_SIDE) & ~(SWORD_FOLLOWS | SWORD_CHASES);
    SWORD_STEP(self) = STEP_HURT;
    if (HitsLeft == HITS_FALLS_APART) {
        CurObject = PART(self);
        PART(self) = 0;
        remove_object();
        CurObject = self;
    }
    WayTime = b6(numbers + 2);
    WayAt = WayFirst = b6(numbers + 12);
    WayEnd = b6(numbers + 14);
    WayWait = WayEvery = 1;
}
NATIVE(0xB6E275, sword_is_hit, RTS, 0) { ASSUME(cpu.x == CurObject && cpu.db == 0xB6 && is_object(Boss)); sword_is_hit(); }

/* $B6D929: a piece of the beaten sword flies off, one in each frame. List: script, x, y, target and speed across, speed and target down, how fast they change (two numbers),
 * bits of the attributes, animation */
static void next_piece(void)
{
    if (!PiecesLeft) return;
    u16 at = PieceAt, self = this_object();
    cpu.db = 0xBA;
    if (!spawn_bare(ba(at)) || !NewObject) { PiecesLeft = 0; return; }
    u16 piece = other_object(NewObject);
    OBJ_VISIBLE(piece) = HIDDEN;
    OBJ_XTARGET(piece) = ba(at + 6);
    OBJ_XSPEED(piece) = ba(at + 8);
    OBJ_YSPEED(piece) = ba(at + 10);
    OBJ_YTARGET(piece) = ba(at + 12);
    OBJ_42(piece) = ba(at + 14);
    OBJ_44(piece) = ba(at + 16);
    OBJ_46(piece) = OBJ_48(piece) = 0;
    OBJ_ATTR(piece) = (OBJ_ATTR(piece) & 0x3FFF) | ba(at + 18);
    OBJ_X(piece) = OBJ_X(self) + ba(at + 2);
    OBJ_Y(piece) = OBJ_Y(self) + ba(at + 4);
    PieceAt = at + 22;
    PiecesLeft--;
    start_new_animation(ba(at + 20));
}
NATIVE(0xB6D929, next_piece, RTS, 0) { u8 db = cpu.db; next_piece(); cpu.db = db; }

/* ---- steps ------------------------------------------------------------------------------------------------------------------------------------------------- */
static void put_halves(u16 self)
{
    if (BossPart) put_at(other_object(BossPart), self);
    if (PART(self)) put_at(other_object(PART(self)), self);
}

/* $B6E41C: along a list of steps (x, y), round and round */
static void go_way(u16 self)
{
    ASSUME(WayAt >= 0x8000);                    /* ROM */
    if (--WayWait) return;
    WayWait = WayEvery;
    list_from(WayAt);
    OBJ_X(self) += mem16(ListBank << 16 | ListAt);
    ListAt += 2;
    OBJ_Y(self) += mem16(ListBank << 16 | ListAt);
    WayAt = (u16)(WayAt + 4) == WayEnd ? WayFirst : WayAt + 4;
    if (BossPart) put_at(other_object(BossPart), self);
}
NATIVE(0xB6E41C, go_way, RTS, X) { ASSUME(is_object(cpu.x)); u16 self = cpu.x; go_way(self); cpu.x = self; }

/* $B6DCB8: beaten: what is seen now are two others (types $2B0, $2B4) and the pieces */
static void sword_is_beaten(u16 self)
{
    if (GRIP(self)) add_grip(self);
    play_sound(SOUND_BEATEN);
    FightFlags |= FIGHT_WON;
    OBJ_STATE(self) |= SWORD_GONE;
    OBJ_VISIBLE(self) = HIDDEN;
    spawn(0x015C);
    u16 flying = other_object(NewObject);
    OBJ_VISIBLE(flying) = HIDDEN;
    OBJ_42(flying) = FALL_STEPS_END;
    flying_part_steps(flying, FALL_STEPS_END);
    OBJ_YSPEED(flying) = OBJ_XSPEED(flying) = 0;
    spawn(0x015A);
    BossPart = NewObject;
    OBJ_VISIBLE(NewObject) = HIDDEN;
}

/* $B6DD13: what comes after a step */
static void step_is_over(void)
{
    u16 self = this_object();
    SWORD_STEP(self) = 0;
    if (!HitsLeft) sword_is_beaten(self);
    else if (HitsLeft == HITS_FALLS_APART && BossPart) {
        OBJ_STATE(self) |= SWORD_HARD;
        SWORD_STEP(self) = STEP_FALLS_APART;
        u16 part = other_object(BossPart);
        OBJ_42(part) = 2;
        OBJ_44(part) = OBJ_46(part) = FALL_STEPS;
        OBJ_48(part) = FALL_STEPS_END;
    } else if (HitsLeft < HITS_FALLS_APART) start_animation(0x021A);
    else OBJ_STATE(self) &= ~SWORD_HARD;
}
NATIVE(0xB6DD13, step_is_over, RTS, X) { step_is_over(); cpu.x = CurObject; }

/* the first two: it comes, then flies round once */
NATIVE(0xB6D9DD, step_enters, RTS, 0)
{
    ASSUME(cpu.x == CurObject);
    u16 self = this_object();
    if (--SWORD_WAIT(self)) return;
    SWORD_STEP(self) = STEP_LOOKS_ROUND;
    WayTime = 200;
    WayAt = WayFirst = WAY_ROUND;
    WayEnd = WAY_ROUND_END;
    WayWait = WayEvery = 1;
    play_sound(FIRE);
}
NATIVE(0xB6D9B0, step_looks_round, RTS, 0)
{
    OBJ_VISIBLE(other_object(Glow)) = 0;
    u16 self = this_object();
    if (!--WayTime) {
        follow_kong();
        step_is_over();
        SWORD_STEP(CurObject) = 0;
        return;
    }
    go_way(self);
    if (WayAt == WayFirst) WayTime = 1;
}

/* $B6DA16: strikes: fast across, brakes, waits, goes on */
static void step_strikes(void)
{
    u16 self = this_object();
    if (!--SWORD_WAIT(self)) {
        if (!(OBJ_STATE(self) & SWORD_TURNS)) {
            start_animation(0x0217);
            SWORD_WAIT(self) = 30;
            OBJ_XTARGET(self) = looks_left(self) ? 0x0440 : 0xFBC0;
            OBJ_YTARGET(self) = 0;
            SWORD_STEP(self) = STEP_BRAKES;
            return;
        }
        SWORD_WAIT(self)++;                     /* not before it has turned */
    }
    turn_xspeed(OBJ_22(self));
    turn_yspeed(OBJ_22(self));
    move_by_speed();
}
NATIVE(0xB6DA16, step_strikes, RTS, 0) { ASSUME(cpu.x == CurObject); step_strikes(); }
NATIVE(0xB6DA5F, step_brakes, RTS, 0)
{
    ASSUME(cpu.x == CurObject);
    u16 self = this_object();
    if (!--SWORD_WAIT(self)) {
        SWORD_WAIT(self) = 90;
        OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
        OBJ_22(self) = 7;
        SWORD_STEP(self) = STEP_GOES_ON;
        OBJ_STATE(self) |= SWORD_WANTS_HOOKS;
        return;
    }
    turn_xspeed(11);
    turn_yspeed(OBJ_22(self));
    move_by_speed();
}
NATIVE(0xB6DA93, step_goes_on, RTS, 0)
{
    ASSUME(cpu.x == CurObject);
    u16 self = this_object();
    if (!--SWORD_WAIT(self)) { follow_kong(); SWORD_STEP(self) = 0; }
    turn_xspeed(OBJ_22(self));
    turn_yspeed(OBJ_22(self));
    move_by_speed();
}

/* after a hit it flies off along a way; the beaten one loses pieces on it */
NATIVE(0xB6E3EA, step_hurt, RTS, 0)
{
    u16 self = this_object();
    if (!--WayTime) {
        OBJ_MESSAGE(self) = 0;
        start_animation(0x0210);
        follow_kong();
        step_is_over();
        return;
    }
    go_way(self);
    if (!HitsLeft && !(OBJ_STATE(self) & SWORD_HAS_HOOKS)) { u8 db = cpu.db; next_piece(); cpu.db = db; }
}

/* a step of one byte each for x and y ($B6E8C5) */
static void small_step(u16 object, u16 at)
{
    ASSUME(at >= 0x8000);                       /* ROM */
    OBJ_X(object) += (s8)mem8((u32)cpu.db << 16 | at);
    FightScratch = (s8)mem8((u32)cpu.db << 16 | (u16)(at + 1));
    OBJ_Y(object) += FightScratch;
}
NATIVE(0xB6E8C5, small_step, RTS, X | Y) { ASSUME(is_object(cpu.x)); small_step(cpu.x, cpu.y); }

/* with three hits left it falls into the lava and comes back without its second picture */
NATIVE(0xB6E80D, step_falls_apart, RTS, 0)
{
    loop_sound(FIRE, true);
    u16 part = other_object(BossPart), self = other_object(Boss);
    if (!OBJ_42(part)) {
        OBJ_42(part) = 2;
        u16 at = OBJ_44(part);
        cpu.db = 0xBA;
        small_step(part, at);
        small_step(self, at);
        cpu.db = 0xB6;
        OBJ_44(part) = (u16)(at + 2) == OBJ_48(part) ? OBJ_46(part) : at + 2;
    }
    OBJ_42(part)--;
    if (OBJ_Y(part) >= 0x0350 && Glow) {
        CurObject = other_object(Glow);
        remove_object();
        Glow = 0;
        CurObject = self;
    }
    if (OBJ_Y(part) < 0x0365) return;
    CurObject = part;
    remove_object();
    BossPart = 0;
    CurObject = self;
    SWORD_STEP(self) = STEP_COMES_BACK;
    OBJ_Y(self) = 0x0300;
    WayTime = 300;
    WayAt = WayFirst = WAY_BACK;
    WayEnd = WAY_BACK_END;
    WayWait = WayEvery = 1;
    GRIP(self) = 0;
    spawn(0x0152);
    spawn(0x0154);
    spawn(0x0156);
    play_sound(SOUND_SPLASH);
}
NATIVE(0xB6E46E, step_comes_back, RTS, 0)
{
    u16 self = this_object();
    if (!--WayTime) {
        follow_kong();
        step_is_over();
        SWORD_STEP(CurObject) = 0;
        OBJ_STATE(CurObject) &= ~SWORD_HARD;
        return;
    }
    go_way(self);
    if (WayAt == WayFirst) WayTime = 1;
}

/* ---- contacts ---------------------------------------------------------------------------------------------------------------------------------------------- */
/* a barrel that comes down or lies there does not count as thrown */
static bool barrel_is_not_thrown(u16 self) { u16 barrel = other_object(THROWN(self)); return barrel && (!OBJ_STATE(barrel) || OBJ_STATE(barrel) == 6); }

/* $B6E743: a box of a list for the object: x, y, width, height, turned over when it looks to the other side. When y is above the place (the sum has a carry)
 * the box is one pixel higher than the list says. Result: the carry of the last sum */
static bool box_of_list(u16 object, u16 at)
{
#define BOX(n)          mem16((u32)cpu.db << 16 | (u16)(at + (n)))
#define BOX_SIDE(n)     W16(0x09D3 + 2 * (n))           /* left, top, right, bottom; eight words further on once more */
    ASSUME(at >= 0x8000);                       /* ROM */
    u16 left = OBJ_X(object) + BOX(2), right = left + BOX(6);
    if (looks_left(object)) {
        right = FightScratch = negate(BOX(2)) + OBJ_X(object);
        left = negate(BOX(6)) + right;
    }
    u32 top = OBJ_Y(object) + BOX(4), bottom = (u16)top + BOX(8) + (top >> 16);
    BOX_SIDE(0) = BOX_SIDE(8) = left;
    BOX_SIDE(2) = BOX_SIDE(10) = right;
    BOX_SIDE(1) = BOX_SIDE(9) = top;
    BOX_SIDE(3) = BOX_SIDE(11) = bottom;
    return bottom >> 16;
}
NATIVE(0xB6E743, box_of_list, RTS, X | Y | C)     { ASSUME(is_object(cpu.x)); cpu.c = box_of_list(cpu.x, cpu.y); }
NATIVE(0xB6E736, box_of_list_far, RTL, X)         { ASSUME(is_object(cpu.x)); cpu.c = box_of_list(cpu.x, cpu.y); }
NATIVE(0xB6E73A, set_next_box, RTS, Y)        { ASSUME(is_object(cpu.x)); cpu.y += 8 + box_of_list(cpu.x, cpu.y); }

/* $B6E69F: the picture has several boxes: one after the other against Kongs and thrown things. TouchFlags */
static void touch_with_boxes(void)
{
    TouchFlags = 0;
    if (!HitsLeft) return;
    load_hit_box();
    u16 self = other_object(Boss);
    W16(0x0032) = OBJ_ATTR(self);
    cpu.db = 0xBA;
    u16 at = ba(PICTURE_BOXES + ((u16)(OBJ_FRAME(self) - FIRST_PICTURE) >> 1));
    NextAnimation = ba(at);                     /* how many */
    ASSUME(NextAnimation && NextAnimation < 16);
    do {
        at += 8 + box_of_list(self, at);
        if (contact_keeps_side(OBJ_STATE(self) & SWORD_HARD ? CONTACT_HURTS : 0)) {
            TOUCH_PAUSE(self) = TOUCH_FRAMES;
            TouchFlags |= TOUCH_KONG;
        }
        if (!barrel_is_not_thrown(self) && !(TouchFlags & TOUCH_STRUCK) && strike(0x0200, MSG_BREAK)) TouchFlags |= TOUCH_STRUCK;
    } while (--NextAnimation);
    cpu.db = 0xB6;
}
/* X: the sword's object if there was anything to test, else as it came; the caller ($B6D52A) keeps it for what follows */
NATIVE(0xB6E69F, touch_with_boxes, RTS, X) { ASSUME(CurObject == Boss); bool tested = HitsLeft != 0; touch_with_boxes(); if (tested) cpu.x = W16(0x0654); cpu.db = 0xB6; }

/* ---- the sword, frame by frame -------------------------------------------------------------------------------------------------------------------------------- */
/* $B6D7F4 */
static void sway(void)
{
    if (!--SwayWaitX) { SwayWaitX = 30; SwayX = negate(SwayX); }
    if (!--SwayWaitY) { SwayWaitY = 27; SwayY = negate(SwayY); }
}
NATIVE(0xB6D7F4, sway, RTS, X)     { sway(); cpu.x = this_object(); }
NATIVE(0xB6D7F0, sway_far, RTL, X) { sway(); cpu.x = this_object(); }

static void sword_begins(u16 self)
{
    OBJ_STATE(self) |= SWORD_READY;
    OBJ_MESSAGE(self) = 0;
    clear_fight();
    spawn(0x0188);
    Glow = NewObject;
    OBJ_X(Glow) = OBJ_X(self);
    OBJ_Y(Glow) = 0x02C0;
    HitsLeft = HITS;
    OBJ_28(self) = b6(sword_numbers(false) + 6);
    OBJ_22(self) = 5;
    GRIP(self) = GRIP_USUAL;
    add_grip(self);
    THROWN(self) = 0;
    OBJ_STATE(self) |= SWORD_BARREL_DUE | 0x0020;
    ScriptAgain = 0x0208;
    SwayX = SwayY = 0x0100;
    SwayWaitX = 30;
    SwayWaitY = 27;
    Anger = 0;
    OBJ_XTARGET(self) = OBJ_YTARGET(self) = OBJ_XSPEED(self) = OBJ_YSPEED(self) = 0;
    FightCount = 0;
    REST(self) = 110;
    turn_xspeed(5);
    turn_yspeed(5);
    TalkEvents = FightFlags = EndEvents = 0;
    Boss = self;
    follow_kong();
    spawn_large(0xA8);
    PART(self) = NewObject;
    put_at(NewObject, self);
    OBJ_VISIBLE(NewObject) = HIDDEN;
    TOUCH_PAUSE(self) = 0;
    spawn(0xA6);
    u16 front = BossPart = NewObject;
    put_at(front, self);
    OBJ_42(front) = 3;
    OBJ_44(front) = OBJ_46(front) = ROCK_STEPS;
    OBJ_48(front) = ROCK_STEPS_END;
    OBJ_LAYER(other_object(PART(self)))++;
    OBJ_LAYER(front)--;
    SWORD_STEP(self) = STEP_ENTERS;
    SWORD_WAIT(self) = 100;
    calm_colours();
}

/* slows down on the spot */
static void stop_there(u16 self)
{
    OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
    OBJ_22(self) = 7;
    turn_xspeed(7);
    turn_yspeed(7);
    move_by_speed();
    put_halves(self);
}

/* near the Kong and above them: turns to them or strikes. True: this frame is done */
static bool may_strike(u16 self)
{
    u16 kong = active_kong();
    GOAL_X(self) = OBJ_X(kong);
    GOAL_Y(self) = OBJ_Y(kong);
    if (absolute(OBJ_X(self) - OBJ_X(kong)) >= 0x3C) return false;
    u16 up = OBJ_Y(self) - 0x32 - OBJ_Y(kong);
    if (!negative(up) || up < 0xFFAD) return false;
    if (OBJ_STATE(self) & SWORD_TURNS) { stop_there(self); return true; }
    if (looks_left(self) != (OBJ_X(self) < GOAL_X(self))) { begin_to_turn(self); stop_there(self); return true; }
    start_animation(0x0219);
    SWORD_STEP(self) = STEP_STRIKES;
    OBJ_YSPEED(self) = 0;
    OBJ_XSPEED(self) = looks_left(self) ? 0xFC80 : 0x0380;
    OBJ_XTARGET(self) = OBJ_YTARGET(self) = 0;
    SWORD_WAIT(self) = b6(sword_numbers(false) + 4);
    OBJ_22(self) = 7;
    step_strikes();
    return true;
}

/* to the Kong's x, and to their height when it chases */
static void fly_to_kong(u16 self)
{
    enum { FAST = 0x0380, FAR = 100 };
    u16 kong = active_kong(), speed = OBJ_28(self);
    bool right = OBJ_X(self) < OBJ_X(kong);     /* the Kong is there */
    if (!(OBJ_STATE(self) & (SWORD_SHOOTS | SWORD_TURNS)) && looks_left(self) != right) begin_to_turn(self);
    if (right) {
        u16 x = OBJ_X(self) + 0x20;
        OBJ_XTARGET(self) = x >= OBJ_X(kong) ? 0 : (u16)(x - OBJ_X(kong)) < 0x10000 - FAR ? FAST : speed;
    } else {
        u16 x = OBJ_X(self) - 0x20;
        OBJ_XTARGET(self) = x < OBJ_X(kong) ? 0 : x - OBJ_X(kong) >= FAR ? 0x10000 - FAST : (u16)~speed;
    }
    if (Glow) OBJ_X(other_object(Glow)) = OBJ_X(self);

    if (OBJ_STATE(self) & SWORD_CHASES) {
        if ((u16)(OBJ_Y(self) - 0x32) >= OBJ_Y(kong)) OBJ_YTARGET(self) = (u16)(OBJ_Y(self) + 0x0D) >= OBJ_Y(kong) ? ~speed : 0;
        else OBJ_YTARGET(self) = (u16)(OBJ_Y(self) + 0x20) >= OBJ_Y(kong) ? 0 : speed;
        sway();
        OBJ_XTARGET(self) += SwayX;
        OBJ_YTARGET(self) += SwayY;
        turn_xspeed(OBJ_22(self));
        turn_yspeed(OBJ_22(self));
    } else {
        turn_xspeed(OBJ_22(self));
        OBJ_YTARGET(self) = OBJ_YSPEED(self) = 0;
        u16 front = other_object(BossPart);     /* it counts and has the list, also while it is not there any more (0) */
        if (!--OBJ_42(front)) {
            OBJ_42(front) = 3;
            u16 at = OBJ_44(front);
            FightScratch = (s8)mem8(0xBA0000 + at);
            OBJ_Y(self) += FightScratch;
            cpu.db = 0xB6;
            OBJ_44(front) = (u16)(at + 1) == OBJ_48(front) ? OBJ_46(front) : at + 1;
        }
    }
    move_by_speed();
    if (!(OBJ_STATE(self) & SWORD_CHASES)) {    /* not further than the ground goes */
        bool left = OBJ_X(self) >= OBJ_X(active_kong());
        if (left ? OBJ_X(self) <= LEFT_END : OBJ_X(self) > RIGHT_END) {
            OBJ_X(self) = left ? LEFT_END : RIGHT_END;
            OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
        }
    }
    put_halves(self);
}

/* $B6D471 */
static void sword_moves(void)
{
    u16 self = this_object();
    bool struck = false;
    if (OBJ_STATE(self) & SWORD_HARD && TOUCH_PAUSE(self)) TOUCH_PAUSE(self)--;
    else if (OBJ_STATE(self) & SWORD_HARD && !Anger) {
        if (OBJ_STATE(self) & SWORD_TURNS) {
            load_hit_box();
            TouchFlags = 0;
            if (contact_keeps_side(CONTACT_HURTS)) TouchFlags |= TOUCH_KONG;
        } else touch_with_boxes();
        if (TouchFlags & TOUCH_KONG) { push_kong_off(); TOUCH_PAUSE(self) = TOUCH_FRAMES; }
    } else if (!(OBJ_STATE(self) & SWORD_HARD) && OBJ_MESSAGE(self)) struck = true;
    else {
        if (OBJ_STATE(self) & SWORD_TURNS) {
            TouchFlags = 0;
            if (!barrel_is_not_thrown(self)) { load_hit_box(); if (strike(0x0200, MSG_BREAK)) TouchFlags |= TOUCH_STRUCK; }
            load_hit_box();
            if (contact_keeps_side(0)) TouchFlags |= TOUCH_KONG;
        } else touch_with_boxes();
        struck = !Anger && TouchFlags & TOUCH_STRUCK;
    }
    if (struck) sword_is_hit();

    self = this_object();
    if (GRIP(self)) take_off_grip(self);
    if (SWORD_STEP(self)) {
        ASSUME(is_sword_step(SWORD_STEP(self)));
        cpu.x = self;
        original(0xB60000 | SWORD_STEP(self), RTS);
        return;
    }
    bool strikes = false;
    if (OBJ_STATE(self) & SWORD_CHASES) {
        bool over = Anger && !--Anger;
        if (over) {
            OBJ_STATE(self) &= ~SWORD_HARD;
            if (!(OBJ_STATE(self) & SWORD_TURNS)) start_animation(0x0210);
            calm_colours();
        }
        if (!Anger) strikes = may_strike(self);
        else OBJ_STATE(self) &= ~SWORD_HARD;
    } else OBJ_STATE(self) &= ~SWORD_HARD;
    if (!strikes && OBJ_STATE(self) & SWORD_FOLLOWS) fly_to_kong(self);
}
NATIVE(0xB6D471, sword_moves, RTS, 0) { ASSUME(cpu.db == 0xB6 && CurObject == Boss); sword_moves(); }

/* $B6DAAF: with four hits left and more it stops now and then and shoots; after three shots it rests longer */
static void sword_shoots(void)
{
    u16 self = this_object();
    if (!SWORD_STEP(self) && HitsLeft >= CHASES_BELOW) {
        if (REST(self)) REST(self)--;
        else if (OBJ_STATE(self) & SWORD_TURNS) REST(self) = 1;
        else {
            OBJ_STATE(self) |= SWORD_SHOOTS;
            GRIP(self) = GRIP_SHOOTS;
            CurObject = other_object(BossPart);
            start_animation(0x0213);
            CurObject = self;
            start_animation(0x0212);
            u16 numbers = sword_numbers(true);
            if (++FightCount >= 3 && !Anger) { REST(self) = b6(numbers + 8); FightCount = 0; }
            else REST(self) = b6(numbers + 10);
        }
    }
    if (GRIP(self)) { add_grip(self); cpu.db = 0xB6; }
}
NATIVE(0xB6DAAF, sword_shoots, RTS, 0) { ASSUME(cpu.db == 0xB6); sword_shoots(); }

/* the Kongs are beaten or fall: it stays where it is */
static void sword_stops(u16 self)
{
    if (!BossPart) {
        sway();
        OBJ_XTARGET(self) = SwayX;
        OBJ_YTARGET(self) = SwayY;
        turn_xspeed(OBJ_22(self));
        turn_yspeed(OBJ_22(self));
        move_by_speed();
    }
    OBJ_STATE(self) |= SWORD_KONG_GONE;
    if (!Anger) return;
    calm_colours();
    start_animation(0x0210);
    if (!BossPart) return;
    CurObject = other_object(BossPart);
    start_animation(0x0211);
    CurObject = other_object(Boss);
}

/* $B6D1A1: type $2A4 */
void sword(void)
{
    cpu.db = 0xB6;
    call(0xBAC949);                             /* counts StepEvery */
    u16 self = this_object();
    if (!(OBJ_STATE(self) & SWORD_READY)) sword_begins(self);
    if (OBJ_STATE(self) & SWORD_GONE) { remove_object(); return; }
    u16 kong = OBJ_STATE(active_kong());
    if (OBJ_STATE(self) & SWORD_KONG_GONE || kong == KONG_BEATEN || kong == KONG_FALLS) sword_stops(self);
    else {
        flicker(true);
        look_after_barrel();
        sword_moves();
        sword_shoots();
        look_after_hooks();
        OBJ_STATE(CurObject) &= ~SWORD_HAS_HOOKS;
    }
    run_animation();
}
NATIVE(0xB6D1A1, sword, OBJ, 0) { ASSUME(!Boss || !(OBJ_STATE(CurObject) & SWORD_READY) || Boss == CurObject); u8 db = cpu.db; sword(); cpu.db = db; }

/* $B6D171: the types of this half of the bank. A = index * 2 */
NATIVE(0xB6D171, fight_types_2, OBJ, 0)
{
    enum { ROUTINES = 0xD177 };
    u16 index = cpu.a;
    ASSUME(index <= 0x28 && !(index & 1));
    cpu.db = 0xB6;
    cpu.x = index;
    original(0xB60000 | b6(ROUTINES + index), OBJ);
}
