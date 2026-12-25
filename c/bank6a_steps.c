/* Steps of the scripts of fights: commands $2F-$49 of the table $B6B69F (the lower ones: area bank6b). docs/bank6a.md, "Scripts".
 * A command has two routines: the first is called when the script gets there (X = the boss, Y = the address of its values, bank $B6) and returns where the script goes on; the second
 * is then called in each frame, until STEP is 0. */
#include "bank6a.h"

#define NEXT(o) (STEP(o) = 0)
#define COMMAND(name) do { ASSUME(cpu.x == this_object() && cpu.y >= 0x8000); cpu.y = name(cpu.x, cpu.y); } while (0)
static u16 boss_part(void) { return other_object(BossPart); }

/* a routine that can be in STEP */
bool is_step(u16 routine)
{
    static const u16 outside_the_table[] = { 0x8C82, 0x8BBB, 0x8C27, 0x8C6B, 0x9DC2, 0xAB94, 0xC20B, 0xAF3E /* the wasp, area anim */ };
    for (int i = 0; i < 8; i++) if (routine == outside_the_table[i]) return true;
    for (int i = 0; i < COMMAND_COUNT; i++) if (routine == rom16(0xB60000 + COMMANDS + 4 * i + 2)) return true;
    return false;
}

/* both halves can be touched again, by things with bit 5 */
static void can_be_touched(u16 self)
{
    OBJ_COLLIDES(self) = OBJ_COLLIDES(boss_part()) |= 0x20;
    OBJ_STATE(self) &= ~BOSS_AWAY;
}

/* ---- where he looks ------------------------------------------------------------------------------------------------------------------------------- */
NATIVE(0xB6BE7D, turn_boss_round, RTS, X) { ASSUME(is_object(cpu.x)); OBJ_ATTR(cpu.x) ^= ATTR_FLIP_X; }
static void turn_both_round(void) { OBJ_ATTR(other_object(Boss)) ^= ATTR_FLIP_X; OBJ_ATTR(boss_part()) ^= ATTR_FLIP_X; }
NATIVE(0xB6BE70, turn_both_round, RTS, X) { turn_both_round(); cpu.x = BossPart; }
/* $B6BBAA: true = he has turned */
bool turn_to_kong_now(void)
{
    u16 self = this_object();
    bool kong_left = OBJ_X(self) >= OBJ_X(active_kong());
    if (kong_left == looks_left(self)) return false;
    turn_both_round();
    return true;
}
NATIVE(0xB6BBAA, turn_to_kong_now, RTS, X) { ASSUME(cpu.x == this_object()); if (turn_to_kong_now()) cpu.x = BossPart; }
/* $3D: turns to the Kong. It forgets to keep X and Y: when he has turned it is his part whose STEP is cleared, and the script would go on at the address of the
 * Kong's object. No script has this command (docs/bank6a.md) */
NATIVE(0xB6BBA4, step_turn_to_kong, RTS, Y)
{
    ASSUME(cpu.x == this_object());
    NEXT(turn_to_kong_now() ? BossPart : cpu.x);
    cpu.y = active_kong();
}

/* the second routine of commands that are done at once */
NATIVE(0xB6B7C7, step_no_frame, RTS, 0) { }

/* ---- $33: priority of the picture; 0 = hidden ----------------------------------------------------------------------------------------------------------- */
static u16 step_priority(u16 self, u16 at)
{
    NEXT(self);
    u16 priority = b6(at), part = boss_part();
    if (priority) {
        FightScratch = priority;
        OBJ_ATTR(self) = (OBJ_ATTR(self) & ~ATTR_PRIORITY) | priority;
        OBJ_ATTR(part) = (OBJ_ATTR(part) & ~ATTR_PRIORITY) | priority;
    }
    OBJ_VISIBLE(self) = OBJ_VISIBLE(part) = priority ? 0 : HIDDEN;
    if (!priority && Dust) OBJ_VISIBLE(other_object(Dust)) = HIDDEN;
    return at + 2;
}
NATIVE(0xB6BE85, step_priority, RTS, Y) { COMMAND(step_priority); }

/* $31: begins to come and go (change_places()); $32: that ends */
NATIVE(0xB6BEC5, step_flicker, RTS, Y)
{
    ASSUME(cpu.x == this_object());
    OBJ_4E(cpu.x) = 0;
    OBJ_4C(cpu.x) = b6(0x905F);
    NEXT(cpu.x);
}
static void behind_kongs(u16 object) { OBJ_ATTR(object) = (OBJ_ATTR(object) & ~ATTR_PRIORITY) | 0x2000; }
NATIVE(0xB6BECF, boss_behind_kongs, RTS, X | Y) { ASSUME(is_object(cpu.x)); behind_kongs(cpu.x); }
NATIVE(0xB6BEDA, step_flicker_ends, RTS, Y)
{
    ASSUME(cpu.x == this_object());
    behind_kongs(cpu.x);
    OBJ_4C(cpu.x) = 0;
    NEXT(cpu.x);
    behind_kongs(boss_part());
}

/* $30: the Kongs' colours are normal again */
NATIVE(0xB6BEE8, step_normal_colors, RTS, Y) { ASSUME(is_object(cpu.x)); PaletteEffectWanted = 0; NEXT(cpu.x); }

/* $34: beside the Kong, so many pixels away; the side by chance, if there is room. He looks to it */
static u16 step_appear(u16 self, u16 at)
{
    cpu.y = 0x7FFF;
    call(0x808E4F);                             /* next_random_far() */
    u16 kong = active_kong(), distance = b6(at);
    u16 right = OBJ_X(kong) + distance, left = OBJ_X(kong) - distance, x;
    ASSUME(right < 0x0278 || left >= 0x012C);   /* otherwise the original tries for ever */
    if (cpu.a & 1) x = right < 0x0278 ? right : left; else x = left >= 0x012C ? left : right;
    OBJ_X(self) = OBJ_X(boss_part()) = x;
    if (OBJ_X(self) < OBJ_X(kong) ? looks_left(self) : !looks_left(self)) turn_both_round();
    NEXT(self);
    return at + 2;
}
NATIVE(0xB6BE0D, step_appear, RTS, Y) { ASSUME(Boss == CurObject); COMMAND(step_appear); }

/* $35: the gun draws in air for so many frames. What follows is also the end of the command $2B (area bank6b), whose second routine this one has, too */
static u16 step_pull(u16 self, u16 at)
{
    PullTime = b6(at);
    animate_both(0x026A, 0x026B);
    spawn(0xC8);
    u16 wind = Wind = NewObject;
    FightScratch = (OBJ_ATTR(wind) & ~ATTR_FLIP_X) | (OBJ_ATTR(this_object()) & ATTR_FLIP_X);
    OBJ_ATTR(wind) = FightScratch;
    put_at(wind, self);
    return at + 2;
}
NATIVE(0xB6BE00, step_pull, RTS, Y) { COMMAND(step_pull); }

/* $36: so many frames, but none if the Kong is not changed by a cloud. (Second routine: $B6C464 of area bank6b) */
static u16 step_wait_if_changed(u16 self, u16 at)
{
    if (!(PaletteEffectWanted & 3) && PaletteEffect != 0x0100) NEXT(self); else ScriptWait = b6(at);
    return at + 2;
}
NATIVE(0xB6BDE2, step_wait_if_changed, RTS, Y) { COMMAND(step_wait_if_changed); }

/* ---- $37: the colours change: from, to (pairs of palette numbers), frames for each --------------------------------------------------------------------------- */
static u16 step_colors(u16 self, u16 at)
{
    FlickerAt = b6(at);
    FlickerEnd = b6(at + 2);
    FlickerWait = FlickerEvery = b6(at + 4);
    return at + 6;
}
NATIVE(0xB6BD84, step_colors, RTS, Y) { COMMAND(step_colors); }
NATIVE(0xB6BDA4, step_colors_frame, RTS, 0)
{
    if (--FlickerWait) return;
    FlickerWait = FlickerEvery;
    u16 self = this_object();
    if (FlickerAt == FlickerEnd) { NEXT(self); return; }
    set_palette_number(self, b6(FlickerAt));
    set_palette_number(boss_part(), b6(FlickerAt + 2));
    FlickerAt += 4;
}

/* $38: cannot be touched; $39: can be */
NATIVE(0xB6BD73, step_away, RTS, Y)     { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) |= BOSS_AWAY;  NEXT(cpu.x); }
NATIVE(0xB6BD7D, step_not_away, RTS, Y) { ASSUME(is_object(cpu.x)); OBJ_STATE(cpu.x) &= ~BOSS_AWAY; NEXT(cpu.x); }

/* ---- the captain shoots --------------------------------------------------------------------------------------------------------------------------------------- */
/* $2F: three things that jump and can be used (type $2A0) */
NATIVE(0xB6BEEE, step_three_shots, RTS, Y)
{
    enum { THREE_SHOTS = 0xAA1C };              /* bank $BA */
    FightFlags &= ~FIGHT_SHOTS_GO;
    ShotsLeft = 3;
    ShotWait = 1;
    ShotList = THREE_SHOTS;
}
NATIVE(0xB6BF11, step_three_shots_frame, RTS, 0)
{
    if (--ShotWait) return;
    FightFlags &= ~FIGHT_SHOTS_GO;
    make_gun_smoke();
    start_new_animation(0x0242);
    OBJ_YTARGET(NewObject) = 0xFD80;
    animate_both(0x0264, 0x0265);
    spawn(0x0180);
    put_at_gun();
    u16 shot = NewObject, self = this_object();
    OBJ_STATE(shot) |= 0x0890;                  /* a cloud that jumps and makes dizzy */
    OBJ_XSPEED(shot)  = forward(self, ba(ShotList));
    OBJ_XTARGET(shot) = forward(self, ba(ShotList + 4));
    OBJ_42(shot) = ba(ShotList + 8);
    OBJ_44(shot) = ba(ShotList + 10);
    OBJ_YSPEED(shot)  = ba(ShotList + 2);
    OBJ_YTARGET(shot) = ba(ShotList + 6);
    ShotWait = ba(ShotList + 16);
    OBJ_46(shot) = ba(ShotList + 12);           /* the speeds with which it leaves the ground */
    OBJ_48(shot) = ba(ShotList + 14);
    ShotList += 18;
    cpu.db = 0xB6;
    if (!--ShotsLeft) NEXT(this_object());
}

/* ---- the scene before the fight: he hits the tied ape ----------------------------------------------------------------------------------------------------------- */
/* $45: the ape: state, x (0 = stays), y, side of his first and of his second object, animation of both (0 = stays) */
static void set_side(u16 object, u16 side) { OBJ_ATTR(object) = (OBJ_ATTR(object) & ~ATTR_FLIP_X) | side; }
NATIVE(0xB6B982, set_ape_side, RTS, X | Y) { ASSUME(is_object(cpu.x)); OBJ_ATTR(cpu.x) = (OBJ_ATTR(cpu.x) & ~ATTR_FLIP_X) | b6(cpu.y + 6); }
static u16 step_ape(u16 self, u16 at)
{
    u16 ape = other_object(Ape), upper = other_object(ApeUpper);
    NewObject = ape;
    OBJ_STATE(ape) = b6(at);
    if (b6(at + 2)) { OBJ_X(ape) = b6(at + 2); OBJ_Y(ape) = b6(at + 4); }
    set_side(ape, b6(at + 6));
    set_side(upper, b6(at + 6));
    if (b6(at + 8)) start_new_animation(b6(at + 8));
    NewObject = upper;
    if (b6(at + 10)) start_new_animation(b6(at + 10));
    NEXT(self);
    return at + 12;
}
NATIVE(0xB6B93D, step_ape, RTS, Y) { ASSUME(Ape && ApeUpper); COMMAND(step_ape); }

/* $46: a movement of his own: another one after he has hit the ape twice */
static u16 step_strike(u16 self, u16 at)
{
    if (ApeHits == 2) animate_both(0x024D, 0x024E); else animate_both(0x024B, 0x024C);
    NEXT(this_object());
    return at;
}
NATIVE(0xB6B903, step_strike, RTS, Y) { COMMAND(step_strike); }

/* $47: shoots at the ape (type $28C) */
static u16 step_shoot_ape(u16 self, u16 at)
{
    NEXT(self);
    start_animation(0x0250);
    play_sound(0x051A);
    animate_other(BossPart, 0x0251);
    spawn(0x0142);
    put_at_gun();
    OBJ_XSPEED(NewObject) = OBJ_XTARGET(NewObject) = 0xFA00;
    OBJ_YSPEED(NewObject) = OBJ_YTARGET(NewObject) = 0xFF00;
    make_gun_smoke();
    start_new_animation(0x026F);
    return at;
}
NATIVE(0xB6B8BD, step_shoot_ape, RTS, Y) { COMMAND(step_shoot_ape); }

/* $48: a salvo of his own list (bank $BA): how many, list; each entry begins with the address of the routine that shoots */
NATIVE(0xB6B84C, step_salvo, RTS, Y)
{
    ASSUME(cpu.y >= 0x8000);
    FightFlags &= ~FIGHT_SHOTS_GO;
    ShotsLeft = b6(cpu.y);
    ShotWait = 1;
    ShotList = b6(cpu.y + 2);
    cpu.y += 4;
}
NATIVE(0xB6B874, step_salvo_frame, RTS, 0)
{
    if (--ShotWait) return;
    make_gun_smoke();
    start_new_animation(0x026F);
    animate_both(0x0264, 0x0265);
    FightScratch = ba(ShotList);
    ShotList += 2;
    cpu.db = 0xBA;
    cpu.x = 0;
    ASSUME(FightScratch >= 0x949C && FightScratch < 0x99A9);        /* one of the salvo_... */
    original(0xB60000 | FightScratch, RTS);     /* sets DB back */
    if (!--ShotsLeft) NEXT(this_object());
}

/* $49: the gun bursts in his hands (level $6B): four pieces */
static u16 step_gun_breaks(u16 self, u16 at)
{
    enum { PIECES = 0xC869, PIECE_SIZE = 16 };      /* bank $BA: how many; then x speed, x target, turn, y speed, y target, turn, animation speed, side */
    NEXT(self);
    make_gun_smoke();
    start_new_animation(0x027F);
    play_sound(0x0774);
    animate_both(0x0266, 0x0267);
    FightScratch = ba(PIECES);
    u16 from = PIECES + 2;
    do {
        cpu.db = 0xBA;
        spawn(0x0164);
        put_at_gun();
        u16 piece = NewObject;
        OBJ_XSPEED(piece)  = ba(from);
        OBJ_XTARGET(piece) = ba(from + 2);
        OBJ_42(piece)      = ba(from + 4);
        OBJ_YSPEED(piece)  = ba(from + 6);
        OBJ_YTARGET(piece) = ba(from + 8);
        OBJ_44(piece)      = ba(from + 10);
        OBJ_ANIM_SPEED(piece) = ba(from + 12);
        set_side(piece, ba(from + 14));
        OBJ_46(piece) = 120;                    /* frames until it is gone (probably) */
        from += PIECE_SIZE;
    } while (--FightScratch);
    cpu.db = 0xB6;
    return at;
}
NATIVE(0xB6B7C8, step_gun_breaks, RTS, Y) { COMMAND(step_gun_breaks); }

/* ---- the brute ----------------------------------------------------------------------------------------------------------------------------------------------------- */
static bool on_floor(u16 object) { return OBJ_Y(object) >= 0x0225; }
/* he comes down: the ground shakes, and clouds go off to both sides */
static void lands(u16 self, bool with_clouds)
{
    NEXT(self);
    play_sound(0x056D);
    if (OBJ_STATE(self) & BOSS_AWAY) return;    /* the club is busy with a barrel: his picture stays */
    animate_both(0x0290, 0x0291);
    if (!with_clouds) return;
    cpu.y = 0x217A; call(0xBB8418);
    cpu.y = 0x21B4; call(0xBB8418);
}

/* $3A: comes down on the Kong. x (0 = where the Kong is, 1 = stays), frames until he falls, y speed, y target, how it gets there */
static u16 step_stomp(u16 self, u16 at)
{
    u16 x = b6(at);
    if (x != 1) OBJ_X(self) = x ? x : OBJ_X(active_kong());
    StepWait = b6(at + 2);
    OBJ_YSPEED(self) = b6(at + 4);
    OBJ_YTARGET(self) = b6(at + 6);
    StepTurn = b6(at + 8);
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
    if (!(OBJ_STATE(self) & BOSS_AWAY)) animate_both(0x028E, 0x028F);
    return at + 10;
}
NATIVE(0xB6BC7B, step_stomp, RTS, Y) { COMMAND(step_stomp); }
static void step_stomp_frame(void)
{
    if (StepWait) {
        if (--StepWait) return;
        turn_to_kong_now();
        play_sound(0x0565);
    }
    turn_yspeed(StepTurn);
    move_on_map();
    if (on_floor(this_object())) lands(this_object(), true);
    load_hit_box();
    if (!strike(0x0200, 0x0200)) return;
    u16 barrel = other_object(OtherObject);
    if (OBJ_TYPE(barrel) != TYPE_TNT || OBJ_XSPEED(barrel)) return;
    CurObject = barrel;                         /* he has come down on the TNT: it bursts */
    break_barrel();
    remove_object();
    CurObject = Boss;
    barrel = TntBarrel;
    TntBarrel = 0;
    if (barrel == CarriedThing) CarriedThing = 0;
}
NATIVE(0xB6BCCF, step_stomp_frame, RTS, 0) { step_stomp_frame(); part_follows(); }

/* $3B: up, to this height: y, y speed, y target, how it gets there */
static u16 step_rise(u16 self, u16 at)
{
    can_be_touched(self);
    StepHeight = b6(at);
    OBJ_YSPEED(self) = b6(at + 2);
    OBJ_YTARGET(self) = b6(at + 4);
    StepTurn = b6(at + 6);
    StepWait = 20;
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
    animate_both(0x0292, 0x0293);               /* the original asks for BOSS_AWAY first, which it has just cleared */
    return at + 8;
}
NATIVE(0xB6BBE2, step_rise, RTS, Y) { ASSUME(Boss == CurObject); COMMAND(step_rise); }
static void step_rise_frame(void)
{
    if (StepWait && --StepWait) return;
    turn_yspeed(StepTurn);
    move_by_speed();
    u16 self = this_object();
    /* above it, or so slow that he will hardly get there */
    if (OBJ_Y(self) < StepHeight || OBJ_YSPEED(self) < 0x0080) {
        NEXT(self);
        OBJ_Y(self) = StepHeight;
    }
}
NATIVE(0xB6BC3E, step_rise_frame, RTS, 0) { step_rise_frame(); part_follows(); }

/* $3C: an animation */
static u16 step_roar(u16 self, u16 at) { animate_both(0x0294, 0x0295); return at; }
NATIVE(0xB6BBCB, step_roar, RTS, Y) { COMMAND(step_roar); }

/* $3E: the ground shakes for so many frames: ground_shakes() */
static u16 step_shake(u16 self, u16 at) { StunTime = b6(at); NEXT(self); return at + 2; }
NATIVE(0xB6BB98, step_shake, RTS, Y) { COMMAND(step_shake); }

/* $3F: the barrel is taken away */
static u16 step_no_barrel(u16 self, u16 at)
{
    if (TntBarrel) {
        CurObject = other_object(TntBarrel);
        break_barrel();
        remove_object();
        CurObject = Boss;
        if (TntBarrel == CarriedThing) CarriedThing = 0;
    }
    TntBarrel = 0;
    NEXT(other_object(Boss));
    return at;
}
NATIVE(0xB6BB6C, step_no_barrel, RTS, Y) { ASSUME(is_object(Boss)); COMMAND(step_no_barrel); }

/* $40: a jump on the spot: y speed, y target, how it gets there */
static u16 step_hop(u16 self, u16 at)
{
    OBJ_YSPEED(self) = b6(at);
    OBJ_YTARGET(self) = b6(at + 2);
    StepTurn = b6(at + 4);
    OBJ_XSPEED(self) = OBJ_XTARGET(self) = 0;
    StepWait = 20;
    animate_both(0x0292, 0x0293);
    return at + 6;
}
NATIVE(0xB6BAF3, step_hop, RTS, Y) { COMMAND(step_hop); }
static void step_hop_frame(void)
{
    if (StepWait && --StepWait) return;
    turn_yspeed(StepTurn);
    move_on_map();
    u16 self = this_object();
    if (!on_floor(self)) return;
    NEXT(self);
    start_animation(0x0290);
    play_sound(0x056D);
    animate_other(BossPart, 0x0291);
}
NATIVE(0xB6BB2B, step_hop_frame, RTS, 0) { step_hop_frame(); part_follows(); }

/* $41: waits: frames without a barrel, frames with one; no longer when the barrel is gone */
static u16 step_wait_for_barrel(u16 self, u16 at) { ScriptWait = b6(TntBarrel ? at + 2 : at); return at + 4; }
NATIVE(0xB6BABF, step_wait_for_barrel, RTS, Y) { COMMAND(step_wait_for_barrel); }
NATIVE(0xB6BAD8, step_wait_for_barrel_frame, RTS, 0)
{
    ASSUME(cpu.x == this_object());
    if (ScriptWait && !negative(ScriptWait) && --ScriptWait && TntBarrel) return;
    ScriptWait = 0;
    NEXT(cpu.x);
}

/* $42 ($B6BA97): from now on a barrel hurts him. Not C: while the club is busy (BOSS_AWAY) it drops the return addresses of the script's loop, so that the same command
 * comes again in the next frame.   $43: no longer */
NATIVE(0xB6BAB8, step_closed, RTS, Y) { ASSUME(cpu.x == this_object()); OBJ_STATE(cpu.x) &= ~BOSS_OPEN; NEXT(cpu.x); }

/* $44: jumps at the Kong: largest x speed, y speed, y target, how it gets there. x speed = distance / frames of the jump, by HitsLeft */
static u16 step_jump(u16 self, u16 at)
{
    enum { JUMP_FRAMES = 0xB98D };
    can_be_touched(self);
    u16 kong = active_kong();
    u16 distance = OBJ_X(self) - OBJ_X(kong);
    if (negative(distance)) distance = negate(distance);
    cpu.a = distance;
    cpu.y = b6(JUMP_FRAMES + (u16)(HitsLeft << 1));
    call(0xB4BD7C);                             /* the console's divider */
    u16 speed = mem16(0xB64214) << 8;
    FightScratch = speed;
    speed = FightScratch |= mem16(0xB64216) & 0xFF;     /* the rest is taken for the fraction as it is */
    if (speed >= b6(at)) speed = b6(at);
    OBJ_YSPEED(self) = b6(at + 2);
    OBJ_YTARGET(self) = b6(at + 4);
    StepTurn = b6(at + 6);
    StepWait = 17;
    OBJ_XSPEED(self) = OBJ_X(self) < OBJ_X(kong) ? speed : negate(speed);
    OBJ_XTARGET(self) = 0;
    turn_to_kong_now();
    animate_both(0x029A, 0x029B);
    return at + 8;
}
NATIVE(0xB6B995, step_jump, RTS, Y) { ASSUME(Boss == CurObject); COMMAND(step_jump); }
static void step_jump_frame(void)
{
    if (StepWait && --StepWait) return;
    turn_yspeed(StepTurn);
    move_on_map();
    if (on_floor(this_object())) lands(this_object(), true);
}
NATIVE(0xB6BA3F, step_jump_frame, RTS, 0) { step_jump_frame(); part_follows(); }

/* ---- a step that no command has: the wasp of area anim is thrown back -------------------------------------------------------------------------------------- */
/* $B6AF3E, between the paths of that boss ($B6AE73 on). $BA9605 puts it into STEP when the wasp is hit (docs/anim.md), with a list of words dx, dy in bank
 * $B6 ($CE3B-$CEA6): every PATH_EVERY frames the wasp and its sting go one entry on, to the side away from the Kong, and not past the ends of the room.
 * When the wasp's "was hit" is over, the script goes back by one command (8 bytes) and on. With 3 hits left the sting then falls off; and when $070B has
 * come down to 0, the wasp gets its other colours. */
#define PATH_AT(o)      W16((o) + 0x20)         /* the list, and where it ends */
#define PATH_END(o)     W16((o) + 0x22)
#define PATH_WAIT(o)    W16((o) + 0x24)         /* frames until the next entry, and from where that is counted */
#define PATH_EVERY(o)   W16((o) + 0x26)
#define PATH_SIDE(o)    W16((o) + 0x28)         /* negative = to the left */
#define ColorHitsLeft   W16(0x070B)             /* the wasp: hits until its colours change (HitsToRest of the captain) */
#define HurtFrames      W16(0x0709)
#define StingFrames     W16(0x071D)             /* until the sting is gone */
static void step_thrown_back(void)
{
    enum { ROOM_LEFT = 0x01D0, ROOM_RIGHT = 0x02B6, WAS_HIT = 0x1000, HURT = 0x0200, HUNTS_AGAIN = 0x0005, STING_FALLS = 0x4000, OTHER_COLORS = 0x6BE6 };
    u16 self = this_object();
    if (PATH_AT(self) != PATH_END(self) && --PATH_WAIT(self) == 0) {
        u16 at = PATH_AT(self), sting = OBJ_42(self), x;
        ASSUME(at >= 0x8000 && at < 0xFFFD && is_object(sting));
        PATH_WAIT(self) = PATH_EVERY(self);
        if (negative(PATH_SIDE(self))) {
            x = OBJ_X(self) - b6(at);
            if (x < ROOM_LEFT) x = ROOM_LEFT;
        } else {
            x = OBJ_X(self) + b6(at);
            if (x >= ROOM_RIGHT) x = ROOM_RIGHT;
        }
        OBJ_X(self) = OBJ_X(sting) = x;
        OBJ_Y(self) = OBJ_Y(sting) = OBJ_Y(self) + b6(at + 2);
        PATH_AT(self) = at + 4;
        W16(0x00CF) = 0xB6B6; W16(0x00CE) = at + 2;     /* scratch: the pointer into the list */
    }
    if (OBJ_STATE(self) & WAS_HIT) return;
    u16 boss = CurObject = other_object(Boss);  /* a number for this round is loaded from $BA:ABA8 here and not used */
    ASSUME(boss != 0);
    cpu.db = 0xB6;
    if (HitsLeft == 3) {
        OBJ_STATE(boss) |= STING_FALLS | HUNTS_AGAIN;
        StingFrames = 12;
    } else if (ColorHitsLeft == 0) {
        set_palette(boss, OTHER_COLORS);
        HurtFrames = 0;
        OBJ_STATE(boss) = (OBJ_STATE(boss) | HUNTS_AGAIN) & ~HURT;
    }
    OBJ_46(boss) -= 8;                          /* the script's place */
    STEP(boss) = 0;
}
NATIVE(0xB6AF3E, step_thrown_back, RTS, 0) { ASSUME(cpu.db == 0xB6); step_thrown_back(); }
