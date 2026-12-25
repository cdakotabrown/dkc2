/* The brute with the club (level $63): type $078 is he, type $27C his other half, which carries the club. A TNT barrel hurts him, six of them beat him.
 * And helpers that the captain uses, too. docs/bank6a.md */
#include "bank6a.h"

enum { BRUTE_HITS = 6, SCRIPT_BRUTE = 0x84D4, BRUTE_SCRIPTS = 0x84C6 /* by HitsLeft */, FREEZE_FRAMES = 0x81FF /* by HitsLeft: how long the Kongs cannot move */ };
enum { PIECES_OF_BRUTE = 0x8B07, PIECES_FALL = 0x8B2B };
/* the steps outside his script */
enum { STEP_THROWN_BACK = 0x8C82, STEP_FLIES_UP = 0x8BBB, STEP_FALLS = 0x8C27, STEP_LIES = 0x8C6B };
/* steps of the script in which he is in the air */
enum { STEP_STOMPS = 0xBCCF, STEP_JUMPS = 0xBA3F, STEP_RISES = 0xBC3E, STEP_WAITS_FOR_BARREL = 0xBAD8 };

/* ---- for both bosses ---------------------------------------------------------------------------------------------------------------------------- */
/* $B6800D: a flash where the two boxes of the last contact overlap */
void contact_puff(void)
{
    if (call_carry(0xBCFED8)) return;           /* own_whole_box() */
    call(0xBCFEC0);                             /* found_whole_box() */
    call(0xB3A334);                             /* effect_place_far() */
    spawn(0x34);
}
/* Y is what the last call leaves there */
NATIVE(0xB6800D, contact_puff, RTS, X | Y) { contact_puff(); cpu.x = CurObject; }

/* $B68D65 */
void put_at(u16 object, u16 place_of)
{
    OBJ_X(object) = OBJ_X(place_of);
    OBJ_Y(object) = OBJ_Y(place_of);
}
NATIVE(0xB68D65, put_at, RTS, X | Y) { ASSUME(is_object(cpu.x) && is_object(cpu.y)); put_at(cpu.y, cpu.x); }

/* $B68D5D */
void part_follows(void)
{
    if (BossPart) put_at(other_object(BossPart), other_object(Boss));
}
NATIVE(0xB68D5D, part_follows, RTS, X | Y) { part_follows(); cpu.x = Boss; cpu.y = BossPart; }
NATIVE(0xB68D59, part_follows_far, RTL, 0) { part_follows(); }

/* $B6A701: the picture shows more of the side where the boss is */
void look_to_kong(void)
{
    CameraFlags = (CameraFlags & 0xBFFF) | 0x8000;
    CameraSpeedX2 = OBJ_X(active_kong()) >= OBJ_X(this_object()) ? 0xC800 : 0x3800;
}
NATIVE(0xB6A701, look_to_kong, RTS, X) { look_to_kong(); cpu.x = CurObject; }
NATIVE(0xB6A6FD, look_to_kong_far, RTL, 0) { look_to_kong(); }      /* nobody calls it */

/* $B68AAB: something flies off him every few frames: PiecesList */
void throw_pieces(void)
{
    enum { PIECE_XSPEED = 0, PIECE_XTARGET = 2, PIECE_YSPEED = 4, PIECE_YTARGET = 6, PIECE_WAIT = 8, PIECE_SPAWN = 10, PIECE_SIZE = 12 };
    if (--PiecesWait) return;
    spawn(b6(PiecesList + PIECE_SPAWN));
    u16 piece = NewObject;
    ASSUME(is_object(piece));
    if (LevelNumber == LEVEL_LAST_FIGHT) OBJ_ATTR(piece) = (OBJ_ATTR(piece) & ~ATTR_PRIORITY) | 0x2000;
    u16 at = PiecesList;
    OBJ_XSPEED(piece)  = b6(at + PIECE_XSPEED);
    OBJ_XTARGET(piece) = b6(at + PIECE_XTARGET);
    OBJ_YSPEED(piece)  = b6(at + PIECE_YSPEED);
    OBJ_YTARGET(piece) = b6(at + PIECE_YTARGET);
    PiecesWait = b6(at + PIECE_WAIT);
    PiecesList = at + PIECE_SIZE;
}
NATIVE(0xB68AAB, throw_pieces, RTS, 0) { throw_pieces(); }

/* a boss who may do so throws the Kong off sideways, to where he looks */
void throw_kong_off(void)
{
    if (!(OBJ_STATE(Boss) & BOSS_CARRIES_ON) || OBJ_COLLIDES(active_kong()) & 0x80 /* cannot be hurt */) return;
    contact_puff();
    if (!ask_kong_action(ASK_HIT_BY_BOSS)) return;
    bool left = looks_left(Boss);
    KongActionValue  = left ? 0xFA00 : 0x0600;
    KongActionValue2 = left ? 0xF900 : 0x0700;
}

/* ---- the brute is hit --------------------------------------------------------------------------------------------------------------------------- */
/* $B689F8 */
static void brute_is_hit(void)
{
    u16 boss = other_object(Boss);
    if (HitsLeft == 1) {                        /* the last time */
        play_sound(0x0559);
        HitsLeft = 0;
        OBJ_YSPEED(boss) = 0xF780;
        OBJ_YTARGET(boss) = 0xFC80;
        OBJ_XSPEED(boss) = OBJ_XTARGET(boss) = 0;
        STEP(boss) = STEP_FLIES_UP;
        PiecesWait = 1;
        PiecesList = PIECES_OF_BRUTE;
    } else {
        OBJ_XSPEED(boss) = OBJ_X(boss) < OBJ_X(active_kong()) ? 0xFBA0 : 0x0460;
        OBJ_STATE(boss) = (OBJ_STATE(boss) | BOSS_HURT) & ~BOSS_OPEN;
        HurtPause = 20;
        STEP(boss) = STEP_THROWN_BACK;
        OBJ_YSPEED(boss) = 0xFC00;
        OBJ_YTARGET(boss) = 0x0600;
        OBJ_XTARGET(boss) = 0;
        OBJ_MESSAGE(boss) = 0;
        OBJ_MESSAGE(other_object(BossPart)) = 0;
    }
    animate_other(boss, 0x0298);
    animate_other(BossPart, 0x0299);
}
NATIVE(0xB689F8, brute_is_hit, RTS, 0) { ASSUME(is_object(Boss) && is_object(BossPart)); brute_is_hit(); }

/* $B68C82, STEP_THROWN_BACK: until the animation says that he stands again; then the script for the hits that are left */
static void brute_thrown_back(void)
{
    turn_xspeed(6);
    turn_yspeed(4);
    move_on_map();
    u16 self = this_object();
    if (OBJ_STATE(self) & BOSS_LANDED) {
        OBJ_STATE(self) &= ~(BOSS_LANDED | BOSS_HURT);
        HitsLeft--;
        SCRIPT_AT(self) = b6(BRUTE_SCRIPTS + (u16)(HitsLeft << 1));
        run_script(self);
    }
    part_follows();
}
NATIVE(0xB68C82, brute_thrown_back, RTS, 0) { brute_thrown_back(); }
/* $B68CB7: called by his animation */
NATIVE(0xB68CB7, brute_has_landed, RTL, X) { cpu.x = Boss; OBJ_STATE(other_object(Boss)) |= BOSS_LANDED; }

/* $B68BBB, STEP_FLIES_UP: beaten, up and out of the picture */
static void brute_flies_up(void)
{
    turn_yspeed(4);
    move_by_speed();
    throw_pieces();
    u16 self = this_object(), part = other_object(BossPart);
    if (OBJ_Y(self) < 0x30) {
        PiecesWait = 33;
        PiecesList = PIECES_FALL;
        OBJ_Y(self) = 0x0120;
        STEP(self) = STEP_FALLS;
        animate_both(0x029C, 0x029D);
        play_sound(0x077A);
        OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0x0380;
        OBJ_ATTR(self) ^= ATTR_PRIORITY;        /* now behind the trees */
        OBJ_ATTR(part) ^= ATTR_PRIORITY;
    }
    part_follows();
}
NATIVE(0xB68BBB, brute_flies_up, RTS, 0) { brute_flies_up(); }

/* $B68C27, STEP_FALLS: far away */
static void brute_falls(void)
{
    move_by_speed();
    throw_pieces();
    u16 self = this_object();
    if (OBJ_Y(self) >= 0x0270) {
        STEP(self) = STEP_LIES;
        StepWait = 90;
        spawn(0x017A);
        play_sound(0x055B);
        play_sound(0x065C);
        u16 splash = NewObject;
        ASSUME(is_object(splash));
        OBJ_X(splash) = OBJ_X(self);
        OBJ_Y(splash) = 0x01F3;
    }
    part_follows();
}
NATIVE(0xB68C27, brute_falls, RTS, 0) { brute_falls(); }

/* $B68C6B, STEP_LIES */
static void brute_lies(void)
{
    if (!StepWait || --StepWait) return;
    call(0xBB8158);                             /* the level is won */
    ask_kong_action(ASK_WON);
}
NATIVE(0xB68C6B, brute_lies, RTS, 0) { brute_lies(); }

/* ---- called by his animations ------------------------------------------------------------------------------------------------------------------ */
/* $B68CC2: he has done what the script wanted */
NATIVE(0xB68CC2, brute_goes_on, RTL, 0)
{
    u8 db = cpu.db; cpu.db = 0xB6;
    animate_both(0x01FB, 0x028D);
    run_script(Boss);
    cpu.db = db;
}

/* $B68CE1: the club has struck the barrel away: he can be touched again */
static void club_is_back(void)
{
    u16 boss = other_object(Boss), part = other_object(BossPart);
    OBJ_COLLIDES(boss) = OBJ_COLLIDES(part) |= 0x20;
    OBJ_STATE(boss) &= ~BOSS_AWAY;
    u16 step = STEP(boss);
    if (step == STEP_RISES || step == STEP_JUMPS || step == STEP_STOMPS) animate_both(0x028E, 0x028F);
    else animate_both(0x01FB, 0x028D);
}
NATIVE(0xB68CE1, club_is_back, RTL, 0) { u8 db = cpu.db; cpu.db = 0xB6; club_is_back(); cpu.db = db; }

/* $B68D37: what the script does with the TNT barrel it has just made */
NATIVE(0xB68D37, tnt_barrel_comes, RTS, 0)
{
    u16 barrel = NewObject;
    ASSUME(is_object(barrel));
    TntBarrel = barrel;
    OBJ_4E(barrel) = 0x1D80;                    /* the script (bank $FF) of what it is after it has landed (probably) */
    OBJ_4A(barrel) = 0x3EAC;
    start_new_animation(0x02E5);
    set_palette_number(NewObject, 2);
}

/* ---- each frame -------------------------------------------------------------------------------------------------------------------------------- */
/* $B68186: the barrel has burst or has become something else */
static void watch_barrel(void)
{
    u16 barrel = TntBarrel;
    if (barrel && OBJ_TYPE(barrel) != TYPE_TNT && OBJ_TYPE(barrel) != TYPE_TNT_COMES) TntBarrel = 0;
}
NATIVE(0xB68186, watch_barrel, RTS, 0) { ASSUME(!TntBarrel || is_object(TntBarrel)); watch_barrel(); }

/* $B6819C: he has come down: for some frames a Kong who stands on the ground is shaken and cannot move.
 * On the way it reads two bytes of the start code, $808438: the lda $B06000 of the test whether the battery memory is as large as it should be. If that has been
 * cut out of the program, the script loses its place and he falls apart: a protection against copies. */
static void ground_shakes(void)
{
    if (!StunTime) return;
    if (rom16(0x808438) != 0x00AF) { BossPart = 0; STEP(Boss) -= 2; }
    StunTime--;
    u16 kong = active_kong();
    if (OBJ_STATE(kong) == 0x0063 /* does already */ || OBJ_COLLIDES(kong) & 0x80 || !(OBJ_CONTACT(kong) & 1)) return;
    StunTime = 0;
    if (ask_kong_action(ASK_FREEZE)) KongActionValue = b6(FREEZE_FRAMES + (u16)(HitsLeft << 1));
}
NATIVE(0xB6819C, ground_shakes, RTS, 0) { ground_shakes(); }

/* $B6828C: the room before him in which the club finds a barrel: 84 pixels wide, 57 high */
static void set_club_box(u16 self)
{
    u16 left;
    if (looks_left(self)) {
        FightScratch = OBJ_X(self) - 1;
        left = FightScratch - 84;
    } else left = OBJ_X(self) + 1;
    BoxLeft(0) = BoxLeft(2) = left;
    BoxRight(0) = BoxRight(2) = left + 84;
    BoxTop(0) = BoxTop(2) = OBJ_Y(self) - 61;
    BoxBottom(0) = BoxBottom(2) = OBJ_Y(self) - 61 + 57 + (OBJ_Y(self) >= 61);      /* a carry left from the subtraction */
}
NATIVE(0xB6828C, set_club_box, RTS, X) { ASSUME(cpu.x == this_object()); set_club_box(cpu.x); }

/* $B6820D: a barrel is within reach: he strikes */
static void strike_at_barrel(void)
{
    u16 self = this_object();
    if (OBJ_STATE(self) & BOSS_AWAY) return;
    bool open = OBJ_STATE(self) & BOSS_OPEN;
    if (open && STEP(self) != STEP_WAITS_FOR_BARREL) return;
    set_club_box(self);
    if (!touches_thing(0x0200)) return;
    u16 barrel = other_object(OtherObject);
    if (OBJ_TYPE(barrel) != TYPE_TNT) return;
    bool held = barrel == CarriedThing;
    /* while he is open he does nothing against one that flies: only against one in the hands */
    if (open ? OBJ_XSPEED(barrel) || !held : !OBJ_XSPEED(barrel) && !held) return;
    animate_both(0x0296, 0x0297);
    OBJ_STATE(this_object()) |= BOSS_AWAY;
}
NATIVE(0xB6820D, strike_at_barrel, RTS, 0) { strike_at_barrel(); }

/* $B68053: type $078, he himself */
static void brute(void)
{
    u16 self = this_object();
    if (!OBJ_42(self)) {
        clear_fight();
        HurtPause = 0;
        OBJ_MESSAGE(self) = 0;
        TalkEvents = FightFlags = EndEvents = 0;
        ScriptAgain = SCRIPT_BRUTE;
        HitsLeft = BRUTE_HITS;
        call_spawn_large(0x015E);
        Boss = self;
        BossPart = OBJ_42(self) = NewObject;
        STEP(self) = 0;
        run_script(self);
    }
    if (!(OBJ_STATE(self) & BOSS_CARRIES_ON) && FreezeFlags & 4) return;
    look_to_kong();
    if (HitsLeft && OBJ_STATE(self) & BOSS_OPEN && OBJ_MESSAGE(self) & 8) brute_is_hit();
    if (!HitsLeft) {
        run_step(self);
        run_animation();
    } else {
        if (HurtPause) HurtPause--;
        else {
            load_hit_box();
            if (OBJ_STATE(this_object()) & BOSS_HURT) {
                if (contact_keeps_side(0x0C7B)) {
                    push_kong(0x1E, 0xFE00);
                    OBJ_STATE(other_object(Boss)) |= BOSS_HURT;
                    HurtPause = 20;
                }
            } else if (contact_keeps_side(0)) HurtPause = 20;
        }
        if (STEP(self)) { run_step(self); if (!STEP(self)) run_script(self); } else run_script(self);
        watch_barrel();
        ground_shakes();
        run_animation();
        strike_at_barrel();
    }
    if (OBJ_X(self) <= 0x0120) OBJ_X(self) = 0x0120;
    if (OBJ_X(self) > 0x0260) OBJ_X(self) = 0x0260;
    part_follows();
}
NATIVE(0xB68053, brute_object, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xB6; brute(); cpu.db = db; }

/* a barrel that the club has struck, or that he has hit in the Kong's hands */
static void barrel_is_struck(void)
{
    load_hit_box();
    if (strike(0x0200, 0)) {
        CurObject = OtherObject;
        remove_object();
        spawn(0x4A);
        spawn_shared(0x60);
        spawn_shared(0x62);
        CurObject = BossPart;
        u16 barrel = TntBarrel;
        TntBarrel = 0;
        if (barrel == CarriedThing) CarriedThing = 0;
    }
    OBJ_COLLIDES(other_object(BossPart)) &= ~0x20;
    OBJ_COLLIDES(other_object(Boss)) = OBJ_COLLIDES(BossPart);
}

/* $B682DF: type $27C, his half with the club: this one hurts */
static void club(void)
{
    u16 boss = other_object(Boss);
    run_animation();
    if (OBJ_STATE(boss) & BOSS_OPEN && OBJ_MESSAGE(this_object()) & 8) { brute_is_hit(); return; }
    if (OBJ_STATE(boss) & BOSS_AWAY) {
        barrel_is_struck();
        if (HurtPause) return;
        load_hit_box();
        if (contact_keeps_side(0x0C7B)) {       /* the Kong is pushed away, and what it carries bursts */
            u16 kong = active_kong();
            u16 speed = OBJ_X(boss) >= OBJ_X(kong) ? 0xFD00 : 0x0300;
            FightScratch = looks_left(kong) ? ~speed : speed;
            push_kong(0x1E, FightScratch);
            HurtPause = 20;
            if (CarriedThing && CarriedThing == TntBarrel) {
                CurObject = TntBarrel;
                break_barrel();
                remove_object();
                CurObject = BossPart;
                CarriedThing = 0;
                TntBarrel = 0;
            }
            return;
        }
    }
    if (HurtPause) return;
    if (OBJ_STATE(boss) & BOSS_CARRIES_ON) {
        load_hit_box();
        if (!touches_player(0x10)) return;
    } else {
        if (OBJ_STATE(boss) & BOSS_AWAY) return;
        load_hit_box();
        if (!contact_keeps_side(0)) return;
    }
    HurtPause = 20;
    throw_kong_off();
}
NATIVE(0xB682DF, club_object, OBJ, 0)
{
    if (!(OBJ_STATE(other_object(Boss)) & BOSS_CARRIES_ON) && FreezeFlags & 4) return;
    u8 db = cpu.db; cpu.db = 0xB6;
    if (HitsLeft) club();
    cpu.db = db;
}

/* ---- never used -------------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB68000, only_leaves, OBJ, 0) { leave_if_away(); }
/* $B68007: an object gets a message, from itself */
NATIVE(0xB68007, message_from_itself, RTL, 0) { ASSUME(is_object(cpu.x)); OBJ_MESSAGE(cpu.x) = cpu.a; OBJ_SENDER(cpu.x) = cpu.x; }
