/* The captain with the gun: type $264 is he, type $268 his other half. Level $61: nine hits, in three rounds of three. Level $6B: one hit.
 * And the big ape that he keeps tied to a rope: type $294 (the scene in level $B9), $288, $280, $284. docs/bank6a.md */
#include "bank6a.h"

enum { CAPTAIN_HITS = 9, SCRIPT_FIRST_TIME = 0x9097, SCRIPT_AGAIN = 0x908D, SCRIPT_LAST_FIGHT = 0x9355,
       PHASES = 0xD0D1 /* by HitsLeft: how he shoots and pulls, and his script (word 6) */, PHASES_LAST_FIGHT = 0xD135, PHASE_SCRIPT = 6 };
enum { STEP_FLIES_UP = 0x9DC2, STEP_FALLS = 0x9E33, STEP_GONE = 0x9E75, STEP_TREMBLES = 0xAB94, PIECES_OF_CAPTAIN = 0x8AFB, PIECES_FALL = 0x8B2B };
enum { WORDS_HEARD = 4 };                       /* GameFlags2 */

/* $B68F37 */
void bring_forward(u16 object) { OBJ_ATTR(object) = (OBJ_ATTR(object) & ~ATTR_PRIORITY) | 0x3000; }
NATIVE(0xB68F37, bring_forward, RTS, X | Y) { ASSUME(is_object(cpu.y)); bring_forward(cpu.y); }

/* ---- the start ------------------------------------------------------------------------------------------------------------------------------------ */
/* $B68F50: the tied ape, of three objects */
void make_ape(void)
{
    spawn(0x0140);
    Ape = NewObject;
    spawn(0x011C);
    ApeUpper = NewObject;
    spawn(0x011E);
    ApeRope = NewObject;
}
NATIVE(0xB68F50, make_ape, RTS, 0) { make_ape(); }

/* what lies round him in the last fight: 5 pieces. The list: how many, then x, y, animation for each */
static void lay_wreckage(u16 self)
{
    enum { WRECKAGE = 0x906D };
    spawn(0x0160);
    put_at(NewObject, self);
    u16 at = WRECKAGE + 2;
    FightScratch = b6(WRECKAGE);
    do {
        spawn_shared(0x0162);
        u16 piece = NewObject;
        ASSUME(is_object(piece));
        OBJ_X(piece) = OBJ_X(self) + b6(at);
        OBJ_Y(piece) = OBJ_Y(self) + b6(at + 2);
        OBJ_42(piece) = b6(at + 4);
        start_new_animation(b6(at + 4));
        at += 6;
    } while (--FightScratch);
}

static void captain_starts(u16 self)
{
    clear_fight();
    ApeHits = 0;
    HurtPause = 0;
    OBJ_MESSAGE(self) = 0;
    TalkEvents = FightFlags = EndEvents = 0;
    spawn(0x00C2);
    Boss = self;
    BossPart = OBJ_42(self) = NewObject;
    STEP(self) = 0;
    if (LevelNumber == LEVEL_LAST_FIGHT) {
        bring_forward(active_kong());
        bring_forward(other_kong());
        bring_forward(self);
        bring_forward(BossPart);
        OBJ_X(self) = OBJ_X(BossPart) = 0x02C8;
        OBJ_Y(self) = OBJ_Y(BossPart) = 0x01C1;
        start_animation(0x0257);
        start_new_animation(0x0258);
        SCRIPT_AT(self) = SCRIPT_LAST_FIGHT;
        HitsLeft = 1;
        HitsToRest = 1;
        lay_wreckage(self);
    } else {
        if (GameFlags2 & WORDS_HEARD) SCRIPT_AT(self) = SCRIPT_AGAIN;
        else {
            GameFlags2 |= WORDS_HEARD;
            make_ape();
            SCRIPT_AT(self) = SCRIPT_FIRST_TIME;
        }
        HitsLeft = CAPTAIN_HITS;
        HitsToRest = 3;
    }
    ScriptAgain = 0;
    run_script(self);
}

/* ---- each frame ------------------------------------------------------------------------------------------------------------------------------------ */
/* $B68F76: the shots blink during the last 120 frames in which the gun draws in air: 4 frames each way */
static void blink_shots(void)
{
    if (PullTime && PullTime < 120 && !(PullTime & 4)) FightFlags &= ~FIGHT_SHOTS_SEEN; else FightFlags |= FIGHT_SHOTS_SEEN;
}
NATIVE(0xB68F76, blink_shots, RTS, 0) { blink_shots(); }

/* $B68F9B: the Kong was in a block of ice and is free again: a flash */
static void watch_ice(void)
{
    u16 self = this_object(), kong = active_kong();
    if (OBJ_STATE(kong) == 0x005D) OBJ_STATE(self) |= BOSS_LANDED;
    else if (OBJ_STATE(self) & BOSS_LANDED) {
        OBJ_STATE(self) &= ~BOSS_LANDED;
        spawn_script(0x103A);
        OBJ_X(NewObject) = OBJ_X(kong);
        OBJ_Y(NewObject) = OBJ_Y(kong) - 16;
    }
}
NATIVE(0xB68F9B, watch_ice, RTS, 0) { watch_ice(); }

/* $B68FD8 */
static void watch_kong_barrel(void)
{
    if (BarrelWithKong && OBJ_TYPE(other_object(BarrelWithKong)) != TYPE_KONG_BARREL) BarrelWithKong = 0;
}
NATIVE(0xB68FD8, watch_kong_barrel, RTS, 0) { ASSUME(!BarrelWithKong || is_object(BarrelWithKong)); watch_kong_barrel(); }

/* $B68FE9: he appears and disappears: before the scenery, hidden, behind it ... four stages, each for some frames. OBJ_4C = frames left, OBJ_4E = stage */
static void change_places(void)
{
    enum { STAGES = 0x905D };                   /* priority (0 = hidden), frames */
    u16 self = this_object();
    if (!OBJ_4C(self) || --OBJ_4C(self)) return;
    u16 stage = OBJ_4E(self) = (OBJ_4E(self) + 1) & 3;
    u16 priority = b6(STAGES + 4 * stage), part = other_object(BossPart);
    OBJ_ATTR(self) = (OBJ_ATTR(self) & ~ATTR_PRIORITY) | priority;
    OBJ_ATTR(part) = (OBJ_ATTR(part) & ~ATTR_PRIORITY) | priority;
    OBJ_4C(self) = b6(STAGES + 2 + 4 * stage);
    OBJ_VISIBLE(self) = OBJ_VISIBLE(part) = priority ? 0 : HIDDEN;
    if (Dust) OBJ_VISIBLE(other_object(Dust)) = priority ? 0 : HIDDEN;
}
NATIVE(0xB68FE9, change_places, RTS, 0) { change_places(); }

/* he or his gun has touched the Kong: what it carries falls down */
static void takes_the_ball(u16 boss)
{
    HurtPause = 20;
    if (!CarriedThing) return;
    u16 thing = other_object(CarriedThing);
    drop(thing);
    OBJ_44(thing) = 11;
    OBJ_STATE(thing) |= SHOT_HARMLESS;
    kong_drops_it();
}

/* $B68D70: type $264, he himself */
static void captain(void)
{
    u16 self = this_object();
    if (!OBJ_42(self)) captain_starts(self);
    if (!(OBJ_STATE(self) & BOSS_CARRIES_ON) && FreezeFlags & 4) return;
    if (Boss != HoldingEnemy) look_to_kong();
    if (!HitsLeft) {
        if (LevelNumber == LEVEL_LAST_FIGHT) {
            /* these two end the frame, without the picture's next step */
            if (STEP(self) == STEP_GONE || (STEP(self) == STEP_FALLS && captain_sinks())) return;
            if (STEP(self) != STEP_FALLS) run_step(self);
            run_animation();
        }
    } else {
        OBJ_STATE(self) &= ~BOSS_HURT;
        OBJ_MESSAGE(self) = 0;
        if (BossPart) OBJ_MESSAGE(other_object(BossPart)) = 0;
        if (HurtPause) HurtPause--;
        else if (!(OBJ_STATE(self) & BOSS_AWAY)) {
            load_hit_box();
            if (contact_keeps_side(0)) takes_the_ball(self);
        }
        run_step(self);
        if (!STEP(self)) run_script(self);
        blink_shots();
        change_places();
        watch_kong_barrel();
        watch_ice();
    }
    run_animation();
    call(0xB3E3E3);                             /* the Kongs' colours: PaletteEffectWanted (area objects2) */
}
NATIVE(0xB68D70, captain_object, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xB6; captain(); cpu.db = db; }

/* $B69397: type $268, his half with the gun */
static void captain_part(void)
{
    u16 boss = other_object(Boss);
    if (HitsLeft && !HurtPause) {
        bool touched = false;
        if (OBJ_STATE(boss) & BOSS_CARRIES_ON) { load_hit_box(); touched = touches_player(0x10); }
        else if (!(OBJ_STATE(boss) & BOSS_AWAY)) { load_hit_box(); touched = contact_keeps_side(0); }
        if (touched) { takes_the_ball(boss); throw_kong_off(); }
    }
    run_animation();
}
NATIVE(0xB69397, captain_part_object, OBJ, 0)
{
    if (!(OBJ_STATE(other_object(Boss)) & BOSS_CARRIES_ON) && FreezeFlags & 4) return;
    u8 db = cpu.db; cpu.db = 0xB6; captain_part(); cpu.db = db;
}

/* ---- called by his animations ---------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB69493, boss_hides, RTL, 0) { ASSUME(is_object(cpu.x)); OBJ_VISIBLE(cpu.x) = HIDDEN; }
NATIVE(0xB69499, boss_shows, RTL, 0) { ASSUME(is_object(cpu.x)); OBJ_VISIBLE(cpu.x) = 0; }
NATIVE(0xB6A3CE, throws_nobody_2, RTL, 0) { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) &= ~BOSS_CARRIES_ON; }
NATIVE(0xB6AA93, throws_nobody, RTL, 0)  { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) &= ~BOSS_CARRIES_ON; }
NATIVE(0xB6AA8B, throws_kongs, RTL, 0)   { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) |= BOSS_CARRIES_ON; }
NATIVE(0xB6AD8B, boss_is_hurt, RTL, 0)        { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) |= BOSS_HURT; }
NATIVE(0xB6AD93, boss_is_not_hurt, RTL, 0)    { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) &= ~BOSS_HURT; }
/* the dust behind him when he runs: its height above his feet */
NATIVE(0xB6AA9B, dust_lower, RTL, 0) { ASSUME(is_object(Dust)); OBJ_42(Dust) = 2; }
NATIVE(0xB6AAA4, dust_back, RTL, 0)  { ASSUME(is_object(Dust)); OBJ_42(Dust) = 0; }

/* the next step of the script, and his picture for standing. $B69043 leaves DB on its own bank */
static void next_step(u16 own, u16 parts) { run_script(cpu.x); animate_both(own, parts); }
NATIVE(0xB69043, captain_goes_on_1, RTL, 0) { cpu.db = 0xB6; next_step(0x025E, 0x025F); }
NATIVE(0xB6AD0D, captain_goes_on_2, RTL, 0) { u8 db = cpu.db; cpu.db = 0xB6; next_step(0x025E, 0x025F); cpu.db = db; }
NATIVE(0xB6ACD8, captain_goes_on_3, RTL, 0) { u8 db = cpu.db; cpu.db = 0xB6; next_step(0x025E, 0x027C); cpu.db = db; }

/* $B6AA6B: smoke, without a picture yet */
void smoke_puff(void) { spawn(0x017C); }
NATIVE(0xB6AA6B, smoke_puff, RTS, X | Y) { smoke_puff(); cpu.x = Boss; cpu.y = NewObject; }
/* $B6AA78 */
void color_of_new(u16 palette)
{
    cpu.a = palette;
    call(0xBB8A65);                             /* use_palette_far() */
    set_bits(NewObject + 0x12, ATTR_PALETTE, cpu.a);
}
NATIVE(0xB6AA78, color_of_new, RTS, Y) { ASSUME(is_object(NewObject)); color_of_new(cpu.a); cpu.y = NewObject; }

/* $B6AB5F: at him + FightScratch forward, FightScratch2 down */
void make_spark(void)
{
    smoke_puff();
    u16 boss = other_object(Boss), spark = NewObject;
    OBJ_X(spark) = near_gun(boss, FightScratch);
    OBJ_Y(spark) = OBJ_Y(boss) + FightScratch2;
    color_of_new(0x6682);
    start_new_animation(0x01BF);
}
NATIVE(0xB6AB5F, make_spark, RTS, 0) { ASSUME(is_object(Boss)); make_spark(); }

/* $B6A892: the flash at the gun */
NATIVE(0xB6A892, gun_flash, RTL, 0)
{
    play_sound(0x0774);
    spawn(0x016E);
    u16 flash = NewObject, boss = other_object(Boss);
    ASSUME(is_object(flash));
    set_bits(flash + 0x12, ATTR_FLIP_X, OBJ_ATTR(boss));
    OBJ_X(flash) = OBJ_X(boss);
    OBJ_Y(flash) = OBJ_Y(boss) - 28;
    start_new_animation(0x0276);
}

/* $B6AA27, $B6AA49: smoke at the gun, to the right or to the left */
static void smoke_at_gun(bool left)
{
    smoke_puff();
    start_new_animation(0x0272);
    u16 boss = other_object(Boss);
    OBJ_X(NewObject) = left ? OBJ_X(boss) - 20 : OBJ_X(boss) + 20;
    OBJ_Y(NewObject) = OBJ_Y(boss) - 20;
}
NATIVE(0xB6AA27, smoke_at_gun_right, RTS, X | Y) { ASSUME(is_object(Boss)); smoke_at_gun(false); cpu.x = Boss; cpu.y = NewObject; }
NATIVE(0xB6AA49, smoke_at_gun_left, RTS, X | Y)  { ASSUME(is_object(Boss)); smoke_at_gun(true);  cpu.x = Boss; cpu.y = NewObject; }

/* $B6A8E0: the shot goes off at the back of the gun, too: three clouds, and the ball that knocked him over comes out again */
static void gun_bursts(void)
{
    enum { BALL_SPEEDS = 0x9383 };              /* by HitsLeft */
    bool left = looks_left(other_object(Boss));
    u16 back = left ? 0x0180 : 0xFE80;
    smoke_at_gun(left);
    color_of_new(0x7166);
    u16 cloud = NewObject;
    OBJ_Y(cloud) -= 13;
    OBJ_XSPEED(cloud) = back;
    OBJ_YSPEED(cloud) = 0xFE40;
    OBJ_42(cloud) = OBJ_44(cloud) = 3;
    OBJ_ATTR(cloud) |= ATTR_FLIP_Y;

    smoke_at_gun(left);
    color_of_new(0x7166);
    cloud = NewObject;
    OBJ_XSPEED(cloud) = back;
    OBJ_YSPEED(cloud) = 0x0100;
    OBJ_42(cloud) = OBJ_44(cloud) = 3;

    smoke_at_gun(left);
    start_new_animation(0x01BF);
    color_of_new(0x6682);
    cloud = NewObject;
    OBJ_Y(cloud) -= 7;
    OBJ_XSPEED(cloud) = 0;
    OBJ_42(cloud) = 2;

    FightFlags &= ~FIGHT_SHOTS_GO;
    spawn_script(0x1F8A);
    put_at_gun();
    u16 ball = NewObject;
    OBJ_STATE(ball) |= SHOT_THROUGH_WALLS | SHOT_FLIES | SHOT_HARMLESS | SHOT_LIES;
    OBJ_XSPEED(ball) = OBJ_XTARGET(ball) = forward(this_object(), b6(BALL_SPEEDS + (u16)(HitsLeft << 1)));
    OBJ_46(ball) = 9999;
}
NATIVE(0xB6A8E0, gun_bursts, RTL, 0) { ASSUME(is_object(Boss)); u8 db = cpu.db; cpu.db = 0xB6; gun_bursts(); cpu.db = db; }

/* $B6AAAA: electricity: he changes his colours, and something of the same shape is shown over him */
NATIVE(0xB6AAAA, shock_begins, RTL, 0)
{
    ASSUME(is_object(cpu.x));
    set_palette_number(cpu.x, 0x6B);
    spawn(0x0158);
    Shaken = NewObject;
}

/* $B6AABE: he trembles, with four clouds */
static void spark(u16 forward_by, u16 down_by, u16 ytarget, u16 turn)
{
    FightScratch = forward_by;
    FightScratch2 = down_by;
    make_spark();
    OBJ_YTARGET(NewObject) = ytarget;
    OBJ_44(NewObject) = turn;
}
NATIVE(0xB6AABE, captain_trembles, RTL, 0)
{
    ASSUME(is_object(Boss) && is_object(cpu.x) && (!Shaken || is_object(Shaken)));
    STEP(cpu.x) = STEP_TREMBLES;
    ShakeWait = 3;
    spark(12, 0xFFF6, 0xFD80, 9);
    spark(0xFFF2, 0xFFF6, 0xFE00, 5);
    spark(12, 0xFFF6, 0xFF80, 5);
    OBJ_ATTR(NewObject) |= ATTR_FLIP_Y;
    spark(0xFFEE, 0xFFF9, 0xFFA0, 2);
    if (Shaken) animate_other(Shaken, 0x0274);
}

/* $B6AB94, STEP_TREMBLES: 4 pixels to and fro, every 3 frames */
static void tremble(void)
{
    if (!--ShakeWait) {
        ShakeWait = 3;
        u16 self = this_object();
        OBJ_STATE(self) ^= 4;
        OBJ_X(self) += OBJ_STATE(self) & 4 ? -4 : 4;
        OBJ_X(Shaken ? other_object(Shaken) : self) = OBJ_X(self);
    }
    part_follows();
}
NATIVE(0xB6AB94, tremble, RTS, 0) { tremble(); }

static void both_visible_and(u16 own, u16 parts)
{
    start_animation(own);
    OBJ_VISIBLE(other_object(BossPart)) = 0;
    animate_other(BossPart, parts);
}
/* $B6ABCB: the shock is over: one hit less. The third one in a row knocks him over */
static void captain_recovers(void)
{
    if (Shaken) {
        CurObject = Shaken;
        remove_object();
        Shaken = 0;
    }
    u16 boss = other_object(Boss);
    CurObject = boss;
    set_palette_number(boss, 0x69);
    HitsLeft--;
    SCRIPT_AT(boss) = ScriptAgain = b6(b6((LevelNumber == LEVEL_LAST_FIGHT ? PHASES_LAST_FIGHT : PHASES) + (u16)(HitsLeft << 1)) + PHASE_SCRIPT);
    if (--HitsToRest) {
        run_script(boss);
        both_visible_and(0x025E, 0x025F);
        return;
    }
    STEP(boss) = STEP_NOTHING;
    if (LevelNumber != LEVEL_LAST_FIGHT && HitsLeft == 6) both_visible_and(0x0278, 0x0279);
    else if (LevelNumber != LEVEL_LAST_FIGHT && HitsLeft == 3) both_visible_and(0x0285, 0x0286);
    else both_visible_and(0x0287, 0x0288);
}
NATIVE(0xB6ABCB, captain_recovers, RTL, 0) { ASSUME(is_object(Boss) && is_object(BossPart)); u8 db = cpu.db; cpu.db = 0xB6; captain_recovers(); cpu.db = db; }

/* $B6AC99: he gets up again, if he is not beaten */
NATIVE(0xB6AC99, captain_gets_up, RTL, 0)
{
    if (!HitsLeft) return;
    HitsToRest = 3;
    if (HitsLeft == 6) animate_both(0x027A, 0x027B); else animate_both(0x028A, 0x028B);
}

/* what the script does with something it has just made */
NATIVE(0xB6ACF3, ball_lies_ready, RTS, 0) { OBJ_STATE(other_object(NewObject)) |= SHOT_STILL_ROLLS | SHOT_HARMLESS; SpecialShot = NewObject; }
NATIVE(0xB6AD02, kong_barrel_comes, RTS, 0) { if (!BarrelWithKong) BarrelWithKong = NewObject; }

/* ---- the end of the last fight ------------------------------------------------------------------------------------------------------------------------ */
NATIVE(0xB69D96, captain_is_beaten, RTL, 0)
{
    ASSUME(is_object(cpu.x));
    u16 self = cpu.x;
    HitsLeft = 0;
    OBJ_YSPEED(self) = 0xF780;
    OBJ_YTARGET(self) = 0xFC80;
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
    STEP(self) = STEP_FLIES_UP;
    PiecesWait = 1;
    PiecesList = PIECES_OF_CAPTAIN;
    play_sound(0x055A);
}

/* $B69DC2, STEP_FLIES_UP: out of the picture; then small and far away */
static void captain_flies_up(void)
{
    turn_yspeed(4);
    move_by_speed();
    throw_pieces();
    u16 self = this_object();
    if (OBJ_Y(self) < 0x60) {
        OBJ_X(self) = 0x0200;
        reg8(0x212D, 2);                        /* TSUB: another layer behind the transparent ones */
        PiecesWait = 40;
        PiecesList = PIECES_FALL;
        OBJ_Y(self) = 0x00C6;
        STEP(self) = STEP_FALLS;
        start_animation(0x025C);
        OBJ_VISIBLE(other_object(BossPart)) = HIDDEN;
        animate_other(BossPart, 0x025C);
        OBJ_YSPEED(self) = 0x0280;
        OBJ_ATTR(self) ^= 0x1000;
        play_sound(0x077A);
    }
    part_follows();
}
NATIVE(0xB69DC2, captain_flies_up, RTS, 0) { captain_flies_up(); }

/* $B69E33, STEP_FALLS: true = he has arrived and is gone; the original then drops its return address and ends the object's frame ($B69E75, which is also
 * STEP_GONE). So this is no routine of its own */
bool captain_sinks(void)
{
    move_by_speed();
    throw_pieces();
    u16 self = this_object();
    if (OBJ_Y(self) < 0x0180) { part_follows(); return false; }
    EndEvents |= 0x0200;
    cpu.y = 0x281C;
    call(0xBB83F5);                             /* spawn_script() of something that is not drawn: what goes on (the island sinks, probably) */
    OBJ_44(NewObject) = 0x02BC;
    CurObject = BossPart;
    remove_object();
    CurObject = self;
    STEP(self) = STEP_GONE;
    OBJ_VISIBLE(self) = HIDDEN;
    return true;
}

/* ---- the tied ape --------------------------------------------------------------------------------------------------------------------------------------- */
#define APE_WAY(o)  OBJ_42(o)                   /* bank $BA: where he swings to: dx, dy in bytes; $7E, address = goes on there; $7F = stops */
#define APE_HOME_X(o) OBJ_44(o)
#define APE_HOME_Y(o) OBJ_46(o)
/* OBJ_STATE of type $288 */
enum { APE_NOT_THERE = 0, APE_SWINGS = 1, APE_PULLED_UP = 2, APE_HANGS = 3, APE_COMES = 4, APE_COMES_DOWN = 5, APE_FALLS = 6, APE_STRUGGLES = 7, APE_FREE = 8, APE_STANDS = 9 };

/* $B6A51B: his other half, and the rope 72 pixels higher */
static void ape_parts_follow(void)
{
    u16 ape = other_object(Ape), rope = other_object(ApeRope);
    put_at(other_object(ApeUpper), ape);
    OBJ_X(rope) = OBJ_X(ape);
    OBJ_Y(rope) = OBJ_Y(ape) - 72;
}
NATIVE(0xB6A51B, ape_parts_follow, RTS, 0) { ASSUME(is_object(Ape) && is_object(ApeUpper) && is_object(ApeRope)); ape_parts_follow(); }

/* $B6A5B0: he hangs down before the captain, so many pixels away */
static void ape_before_captain(u16 distance)
{
    FightScratch = distance;
    u16 ape = other_object(Ape), boss = other_object(Boss);
    OBJ_YSPEED(ape) = 0x0400;
    OBJ_YTARGET(ape) = 0x0600;
    if (looks_left(boss)) {
        OBJ_X(ape) = OBJ_X(boss) - distance;
        OBJ_ATTR(ape) &= ~ATTR_FLIP_X;
        OBJ_ATTR(other_object(ApeUpper)) &= ~ATTR_FLIP_X;       /* the rope is forgotten here */
    } else {
        OBJ_X(ape) = OBJ_X(boss) + distance;
        OBJ_ATTR(ape) |= ATTR_FLIP_X;
        OBJ_ATTR(other_object(ApeRope)) |= ATTR_FLIP_X;
        OBJ_ATTR(other_object(ApeUpper)) |= ATTR_FLIP_X;
    }
}
NATIVE(0xB6A5B0, ape_before_captain, RTS, 0) { ASSUME(is_object(Ape) && is_object(ApeUpper) && is_object(ApeRope) && is_object(Boss)); ape_before_captain(cpu.a); }

static u16 signed_byte(u16 v) { return (u16)(s8)v; }

/* one frame of falling: true = he has come to rest (the bounce was less than a pixel per frame) */
static bool ape_bounces(u16 self, u16 lost)
{
    OBJ_YSPEED(self) = negate(OBJ_YSPEED(self)) + lost;
    if (OBJ_YSPEED(self) < 0xFF00) return false;
    OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
    return true;
}
static void remove_other(u16 object) { CurObject = object; remove_object(); }

/* $B6A485: type $288 */
static void ape(void)
{
    u16 self = this_object();
    if (OBJ_STATE(self) == APE_NOT_THERE) return;
    ASSUME(OBJ_STATE(self) <= APE_STANDS);
    ASSUME(is_object(Ape) && is_object(ApeUpper) && is_object(ApeRope));
    cpu.db = 0xB6;                              /* and it stays there; the loop of the objects does not mind */
    switch (OBJ_STATE(self)) {
    case APE_SWINGS:
        OBJ_X(self) = APE_HOME_X(self);
        OBJ_Y(self) = APE_HOME_Y(self);
        if (APE_WAY(self)) {
            enum { WAY_GOES_ON = 0x7E, WAY_ENDS = 0x7F };
            u16 way = APE_WAY(self);
            cpu.db = 0xBA;
            OBJ_X(self) += signed_byte(ba(way));
            FightScratch = signed_byte(ba(way + 1));
            OBJ_Y(self) += FightScratch;
            u16 next = ba(way + 2) & 0xFF;
            APE_WAY(self) = next == WAY_ENDS ? 0 : next == WAY_GOES_ON ? ba(way + 3) : way + 2;
        }
        break;
    case APE_PULLED_UP:
        OBJ_YSPEED(self) -= 0x20;
        move_by_speed();
        if (OBJ_Y(self) < 0x0100) {
            remove_object();
            remove_other(ApeUpper);
            remove_other(ApeRope);
            CurObject = self;
            return;
        }
        break;
    case APE_HANGS: break;
    case APE_COMES:
        ape_before_captain(80);
        OBJ_STATE(self)++;
        /* fall through */
    case APE_COMES_DOWN:
        turn_yspeed(3);
        move_by_speed();
        if (OBJ_Y(self) >= 0x0195 && ape_bounces(self, 0)) OBJ_STATE(self) = APE_HANGS;
        break;
    case APE_FALLS:                             /* he tears himself loose */
        turn_yspeed(3);
        move_by_speed();
        if (OBJ_Y(self) > 0x0145) {
            OBJ_Y(self) = 0x0145;
            if (ape_bounces(self, 0xA0)) {
                OBJ_STATE(self)++;
                start_animation(0x0243);
                animate_other(ApeUpper, 0x0244);
                OBJ_ANIM_SPEED(self) = OBJ_ANIM_SPEED(ApeUpper) = 0x0140;
                StepWait = 170;
            }
        }
        break;
    case APE_STRUGGLES:
        if (!--StepWait) {
            remove_other(ApeUpper);
            CurObject = self;
            FightScratch = FightScratch2 = 0;
            make_spark();
            put_at(NewObject, Ape);
            OBJ_Y(NewObject) -= 32;
            OBJ_STATE(self)++;
            OBJ_YSPEED(self) = 0;
            OBJ_YTARGET(self) = 0x0800;
            start_animation(0x0249);
            run_animation();
            return;
        }
        if (StepWait == 60) OBJ_ANIM_SPEED(self) = OBJ_ANIM_SPEED(ApeUpper) = 0x0280;      /* harder and harder */
        break;
    case APE_FREE:
        turn_yspeed(4);
        move_by_speed();
        if (OBJ_Y(self) >= 0x01BD) {
            OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
            OBJ_STATE(self)++;
            start_animation(0x024A);
        }
        run_animation();
        return;
    case APE_STANDS:
        run_animation();
        return;
    }
    ape_parts_follow();
    run_animation();
}
NATIVE(0xB6A485, ape_object, OBJ, 0) { ape(); }

/* $B6A43B: type $294, in level $B9: shows him being pulled up, once in a game */
static void ape_scene(void)
{
    enum { SEEN = 3, TYPE_APE = 0x0288 };
    if (MapState & SEEN) { remove_object(); return; }
    MapState |= SEEN;
    call(0xB4AFAD);                             /* show_island_first() */
    u16 self = this_object();
    OBJ_TYPE(self) = TYPE_APE;
    if (!OBJ_4E(self)) {
        OBJ_4E(self)++;
        Ape = self;
        spawn(0x011C);
        ApeUpper = NewObject;
        OBJ_ATTR(other_object(ApeUpper)) |= ATTR_FLIP_X;
        spawn(0x011E);
        ApeRope = NewObject;
        OBJ_ATTR(other_object(ApeRope)) |= ATTR_FLIP_X;
    }
    ape();
}
NATIVE(0xB6A43B, ape_scene, OBJ, 0) { ape_scene(); }

/* types $280, $284: as long as he is there */
NATIVE(0xB6A82A, ape_part, OBJ, 0) { if (OBJ_STATE(other_object(Ape))) run_animation(); }

/* called by animations: the ape by himself */
NATIVE(0xB6A3F4, ape_animation_247, RTL, 0) { animate_other(Ape, 0x0247); animate_other(ApeUpper, 0x0248); }      /* what these pictures show was not looked at */
NATIVE(0xB6A40F, ape_comes, RTL, 0)  { make_ape(); OBJ_STATE(Ape) = APE_COMES; }
NATIVE(0xB6A41C, ape_goes, RTL, 0)   { OBJ_STATE(other_object(Ape)) = APE_PULLED_UP; }
NATIVE(0xB6A421, ape_falls, RTL, 0)  { make_ape(); OBJ_STATE(Ape) = APE_FALLS; ape_before_captain(28); }
/* $B6A838: the captain strikes him; the third time he swings another way */
NATIVE(0xB6A838, ape_is_struck, RTL, 0)
{
    ApeHits++;
    OBJ_STATE(other_object(Ape)) = APE_SWINGS;
    APE_WAY(Ape) = ApeHits == 3 ? 0xA5EF : 0xA512;
    Ape0761 = 2;
    animate_other(Ape, 0x0245);
    animate_other(ApeUpper, 0x0246);
}

/* ---- the end of the fight in level $61: he is struck through the roof ----------------------------------------------------------------------------------- */
/* $B6A7E8 */
NATIVE(0xB6A7E8, captain_is_struck_away, RTL, 0)
{
    ASSUME(is_object(cpu.x));
    u16 boss = other_object(Boss);
    OBJ_TYPE(boss) = 0x0290;
    OBJ_YSPEED(boss) = 0xF500;
    OBJ_42(boss) = 0;
    OBJ_XSPEED(boss) = looks_left(cpu.x) ? 0xFE00 : 0x0200;
    animate_other(boss, 0x0254);
    animate_other(BossPart, 0x0255);
    spawn(0x0194);
}

/* $B6A725: type $290. OBJ_42: 0 = flies, 1 = the roof breaks, 2 = the level is over */
static void captain_leaves(void)
{
    enum { ROOF_PARTS = 0xA3B0 };               /* bank $BA */
    look_to_kong();
    u16 self = this_object(), boss = other_object(Boss);
    ASSUME(OBJ_42(self) < 3);
    cpu.db = 0xB6;
    switch (OBJ_42(self)) {
    case 0:
        move_by_speed();
        if (OBJ_Y(boss) < 0x0100) {
            play_sound(0x0615);
            play_sound(0x0719);
            remove_other(BossPart);
            BossPart = 0;
            CurObject = boss;
            OBJ_42(boss)++;
            PartHeadline = ba(ROOF_PARTS);
            PartsList = ROOF_PARTS + 2;
            StepWait = 9;
        }
        part_follows();
        run_animation();
        break;
    case 1:                                     /* two parts in each frame */
        for (int i = 0; i < 2; i++) {
            original(0xB6D929, RTS);
            ASSUME(is_object(NewObject));
            set_palette_number(NewObject, 0xAC);
        }
        if (--StepWait) break;
        FightFlags |= FIGHT_OVER;
        OBJ_42(this_object())++;
        StepWait = 150;
        cpu.a = 0x1000; cpu.n = 0; call(0xB5F0CD);      /* shake_sideways() */
        cpu.a = 0x0400; cpu.n = 0; call(0xB5F0ED);      /* shake_up_down() */
        break;
    case 2:
        if (--StepWait) break;
        EndEvents |= 0x0040;
        MapState |= 0x0012;
        call(0xBB8158);                         /* set_this_level_cleared() */
        call(0xB8A691);                         /* start_leaving() */
        break;
    }
}
NATIVE(0xB6A725, captain_leaves, OBJ, 0) { captain_leaves(); }

/* ---- plain types -------------------------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB6A3D6, only_animated, OBJ, 0) { run_animation(); }                                                /* $274, $26C, $29C */
NATIVE(0xB6A3DD, rope_or_wreckage, OBJ, 0) { if (FightFlags & FIGHT_ROPE_GONE) remove_object(); else run_animation(); }     /* $2A8 */
NATIVE(0xB6A877, flies_by_itself, OBJ, 0)                                                                   /* $298, $04C: smoke, pieces */
{
    turn_xspeed(OBJ_42(this_object()));
    turn_yspeed(OBJ_44(this_object()));
    move_by_speed();
    run_animation();
}

/* $B68025: the types of this bank. A = index * 2 */
NATIVE(0xB68025, fight_types, OBJ, 0)
{
    enum { ROUTINES = 0xB6802B };
    u16 index = cpu.a;
    ASSUME(index <= 0x26 && !(index & 1));
    cpu.db = 0xB6;
    cpu.x = index;
    original(0xB60000 | rom16(ROUTINES + index), OBJ);
}

/* ---- called by area anim for the boss of its own ($BA91FA, $BA91E6) ---------------------------------------------------------------------------------------------- */
enum { OTHER_BOSS_PHASES = 0xABA8 };            /* bank $BA, by HitsLeft */
NATIVE(0xB6ADC6, set_run_speed, RTL, 0)
{
    u16 self = this_object();
    OBJ_28(self) = W16(0x071F) ? 0x00B0 : ba(ba(OTHER_BOSS_PHASES + (u16)(HitsLeft << 1)) + 4);
    OBJ_22(self) = 5;
}
NATIVE(0xB6ADF1, start_round, RTL, 0)
{
    u8 db = cpu.db;
    u16 self = this_object(), phase;
    HitsToRest = 2;
    cpu.db = 0xBA;
    phase = ba(OTHER_BOSS_PHASES + (u16)(HitsLeft << 1));
    OBJ_28(self) = ba(phase + 4);
    OBJ_22(self) = 5;
    OBJ_STATE(self) &= ~4;
    W16(0x06E5) = W16(0x06E7) = 0x0100;
    W16(0x06E1) = 0x1E;
    W16(0x06E3) = 0x1B;
    if (HitsLeft >= 4) {
        W16(0x06E9) = ba(phase + 6);
        W16(0x070D) = 0x3C;
        W16(0x070F) = ba(phase + 8);
    }
    cpu.db = 0xB6;
    call(0xBA92F2);
    OBJ_XTARGET(self) = OBJ_YTARGET(self) = OBJ_XSPEED(self) = OBJ_YSPEED(self) = 0;
    turn_xspeed(5);
    turn_yspeed(5);
    cpu.db = db;
}
/* the first routine of a command */
static bool is_command(u16 routine)
{
    for (int i = 0; i < COMMAND_COUNT; i++) if (routine == rom16(0xB60000 + COMMANDS + 4 * i)) return true;
    return false;
}
/* $B6B68F, $B6B697: from other banks into a step of this one. $B697 is called while a command starts, when its routine is in OBJ_46 */
NATIVE(0xB6B68F, run_step_far, RTL, 0)
{
    u8 db = cpu.db;
    cpu.db = 0xB6;
    ASSUME(is_object(cpu.x) && is_step(STEP(cpu.x)));
    if (STEP(cpu.x) == 0xAF3E) native_step_thrown_back();           /* the disassembly does not know that one yet: it would not be found by its address */
    else original(0xB60000 | STEP(cpu.x), RTS);
    cpu.db = db;
}
NATIVE(0xB6B697, run_step2_far, RTL, Y) { u8 db = cpu.db; cpu.db = 0xB6; ASSUME(is_object(cpu.x) && is_command(OBJ_46(cpu.x))); original(0xB60000 | OBJ_46(cpu.x), RTS); cpu.db = db; }
