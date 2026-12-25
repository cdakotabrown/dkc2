/* The wasp boss, $BA9000-$BA9B3C: the wasp (type $080), its sting (type $2B8, a second object), four shields that circle it (type $2C0), the pieces that fall from it
 * (type $2BC) and what it throws (type $068). docs/anim.md
 *
 * The wasp flies along a path (a list in bank $B6, run by the boss routines of area bank6). It has nine lives: six blows into the sting; then the sting falls off, the wasp becomes
 * smaller, hides behind shields and hunts the Kong. In OBJ_STATE of the wasp the bits stand for themselves: W_... */
#include "anim.h"
#include "anim_boss.h"

enum { W_HUNTS = 0x0001, W_TURNED = 0x0002 /* looks to the left */, W_HUNT_BEGINS = 0x0004, W_TURNS = 0x0080, W_HURT = 0x0200, W_SHAKES = 0x0400, W_WAS_HIT = 0x1000,
       W_ODD_FRAME = 0x2000, W_CHANGES = 0x4000 /* the sting falls off */, W_PIECES_GONE = 0x8000 };
enum { SMALL = 4 };                             /* fewer lives than this: the small one without a sting */
enum { COLORS = 0x6C04, COLORS_SHIELDED = 0x6BE6, BLINK = 0xBA9314 /* two addresses of colours */, BLINK_END = 0xBA9318, STING_COLORS = 0x9318, STING_COLORS_END = 0x9324,
       PIECES_1 = 0x98E6, PIECES_2 = 0x9918, PIECE_SIZE = 12, STING_BOX = 0x99A7, SHAKING = 0x96CA, SHAKING_END = 0x9736,
       BY_LIVES = 0xBAABA8, SHOT_SIZE = 14, SHOTS = 8 };
enum { SHIELD_RADIUS = 0x2800, SPAWN_SHIELD = 0xC0, SPAWN_STING = 0xA0, SPAWN_PIECE = 0x1EC8, SPAWN_SHOT = 0x1EAA, SPAWN_SHIELD_BURST = 0x16BA, SPAWN_TOUCHED = 0x103A };

#define SwayX          W16(0x06E5)              /* added to the speed it wants: changes its sign every 30 and 27 frames ($B6D7F0) */
#define SwayY          W16(0x06E7)
#define HuntTime       W16(0x06E9)              /* frames */
#define BlinkAt        W16(0x06EB)              /* the boss blinks after a hit: next colour, end of the list, its beginning, frames ($B6D835) */
#define BlinkTime      W16(0x06ED)
#define BlinkEnd       W16(0x0711)
#define BlinkBegin     W16(0x0713)
#define BlinkFrames    W16(0x0715)
#define HurtTime       W16(0x0709)
#define Unknown70B     W16(0x070B)              /* 2; one less with each hit; nobody has been seen to read it here */
#define VolleyTime     W16(0x070D)
#define VolleyEvery    W16(0x070F)
#define ShieldsWait    W16(0x0717)
#define StingWait      W16(0x071D)              /* until the sting is gone */
#define ShieldsUp      W16(0x071F)              /* how many there are in this frame */
#define StingColorTime W16(0x0755)
#define StingColor     W16(0x0757)              /* address; for a beaten wasp: frames until the level is over */
#define TouchPause     W16(0x0765)
#define ShakeAt        OBJ_XSPEED               /* while it shakes: the list, its end, frames */
#define ShakeEnd       OBJ_22

static u16 table(u16 at) { return rom16(0xBA0000 | at); }

/* ---- the path: also for the ghost bird ---- */
/* $BA9B16: one step of the list: a number and its data. The table at $B6B69F has two routines for each number, one that takes the data and one for each frame */
static void next_step(void)
{
    enum { STEPS = 0xB6B69F, STEP_COUNT = 74 };
    u16 self = this_object(), list = OBJ_46(self);
    u8 db = cpu.db;
    ASSUME(list >= 0xAE73 && list < 0xB68F);
    u16 number = rom16(0xB60000 | list);
    ASSUME(number < STEP_COUNT);
    OBJ_46(self) = rom16(STEPS + 4 * number);
    OBJ_44(self) = cpu.a = rom16(STEPS + 4 * number + 2);
    cpu.x = self;
    cpu.y = list + 2;
    call(0xB6B697);
    cpu.db = db;
    OBJ_46(CurObject) = cpu.y;
}
NATIVE(0xBA9B16, boss_next_step, RTS, X) { ASSUME(cpu.x == CurObject); next_step(); cpu.x = CurObject; }
/* $BA9B0E: until one that takes time */
void boss_next_steps(void) { do next_step(); while (!OBJ_44(CurObject)); }
NATIVE(0xBA9B0E, boss_next_steps, RTS, X) { ASSUME(cpu.x == CurObject); boss_next_steps(); cpu.x = CurObject; }

/* ---- hits -------------------------------------------------------------------------------------------------------------------------------------- */
/* $BA9016: something that has one of these abilities touches the object: it gets the message, and from which side. false = nothing there */
static bool message_to_toucher(u16 abilities, u16 message)
{
    cpu.a = abilities;
    cpu.y = message;                            /* $BCFE0A does not look at it */
    Scratch5E = message;
    if (!call_carry(0xBCFE0A)) return false;
    u16 self = this_object(), other = other_object(OtherObject);
    OBJ_MESSAGE(other) |= Scratch5E;
    OBJ_SENDER(other) = ((OBJ_ATTR(self) & 0x4000) | (OBJ_XSPEED(self) & 0x8000)) + self - 0x0D84;
    return true;
}
NATIVE(0xBA9016, boss_message_to_toucher, RTL, C) { cpu.c = message_to_toucher(cpu.a, cpu.y); }

/* $BA92F6 */
static void start_blinking(void)
{
    BlinkTime = BlinkFrames = 5;
    BlinkAt = BlinkBegin = (u16)BLINK;
    BlinkEnd = (u16)BLINK_END;
}
NATIVE(0xBA92F6, wasp_start_blinking, RTS, X) { start_blinking(); }
NATIVE(0xBA92F2, wasp_start_blinking_far, RTL, X) { start_blinking(); }

static void sting_follows(void)
{
    u16 sting = other_object(BossPart);
    if (sting) { OBJ_X(sting) = OBJ_X(Boss); OBJ_Y(sting) = OBJ_Y(Boss); }
}

/* $BA943A: the wasp has turned: both are mirrored */
static void turn_over(void)
{
    OBJ_ATTR(cpu.x) ^= ATTR_FLIP_X;
    OBJ_ATTR(other_object(BossPart)) ^= ATTR_FLIP_X;                        /* the second word of memory $12 when there is no sting any more: harmless */
    OBJ_STATE(boss()) &= ~W_TURNS;
}
NATIVE(0xBA943A, wasp_turn_over, RTL, X) { ASSUME(is_object(cpu.x)); turn_over(); cpu.x = Boss; }

static void sting_animation(u16 number)
{
    u16 self = CurObject;
    CurObject = other_object(BossPart);
    begin_animation(number);
    CurObject = self;
}

/* $BA9450: looks to the right again */
static void looks_right(void)
{
    u16 self = this_object();
    OBJ_STATE(self) &= ~W_TURNED;
    begin_animation(BossLives >= SMALL ? 0x0230 : 0x0240);
    if (!BossPart) return;
    sting_animation(0x0232);
    CurObject = Boss;
}
NATIVE(0xBA9450, wasp_looks_right, RTL, 0) { ASSUME(cpu.x == CurObject); looks_right(); }

/* $BA9484: starts to turn */
static void starts_to_turn(void)
{
    u16 self = this_object();
    OBJ_STATE(self) |= W_TURNS;
    W16(0x065C) = OBJ_ANIMATION(self);                                      /* nobody has been seen to read these two */
    W16(0x065E) = OBJ_ANIMATION(other_object(BossPart));
    OBJ_STATE(self) |= W_TURNED;
    begin_animation(BossLives >= SMALL ? 0x0231 : 0x0241);
    if (BossPart) sting_animation(0x0233);
}
NATIVE(0xBA9484, wasp_starts_to_turn, RTS, X | Y) { starts_to_turn(); cpu.x = CurObject; }
NATIVE(0xBA9480, wasp_starts_to_turn_far, RTL, X | Y) { starts_to_turn(); cpu.x = CurObject; }

/* a piece: the numbers of a record: turning rates, delay */
static u16 make_piece(u16 record, bool own_tiles)
{
    if (own_tiles) spawn_script(SPAWN_PIECE); else { cpu.y = SPAWN_PIECE; call(0xBB8418); }
    u16 made = other_object(NewObject);
    OBJ_4A(made) = table(record + 2);           /* where, from the wasp */
    OBJ_4C(made) = table(record + 4);
    OBJ_YSPEED(made) = table(record + 6);
    OBJ_YTARGET(made) = table(record + 8);
    OBJ_46(made) = table(record + 10);
    OBJ_42(made) = table(record + 12);
    return made;
}
#define IS_PIECE ASSUME(cpu.y == SPAWN_PIECE && cpu.x >= PIECES_1 && cpu.x < STING_BOX)
NATIVE(0xBA9769, wasp_make_first_piece, RTS, 0) { IS_PIECE; make_piece(cpu.x, true); }
NATIVE(0xBA9762, wasp_make_piece, RTS, 0) { IS_PIECE; make_piece(cpu.x, false); }

/* $BA9736: the others use the picture of the first one, FirstPiece */
#define FirstPiece  W16(0x0658)
static void make_more_pieces(u16 record)
{
    do {
        OBJ_48(make_piece(record, false)) = FirstPiece;
        record += PIECE_SIZE;
    } while (--Scratch650);
}
NATIVE(0xBA9736, wasp_make_more_pieces, RTS, 0) { ASSUME(cpu.x >= PIECES_1 && Scratch650 && cpu.x + PIECE_SIZE * Scratch650 < STING_BOX); make_more_pieces(cpu.x); }

static void make_pieces(u16 records, u16 animation, u16 palette)
{
    Scratch650 = table(records);
    FirstPiece = make_piece(records, true);
    begin_new_animation(animation);
    cpu.a = palette;
    call(0xBB8A61);
    set_bits(other_object(NewObject) + 0x12, ATTR_PALETTE, cpu.a);
    Scratch650--;
    make_more_pieces(records + PIECE_SIZE);
}

/* $BA9502: a blow into the sting. The object being run is the sting, probably */
static void sting_is_hit(void)
{
    u16 caller = CurObject;
    play_sound(0x067A);
    start_blinking();
    u16 self = CurObject = boss(), sting = other_object(BossPart);
    if (OBJ_STATE(self) & W_TURNS) { cpu.x = self; turn_over(); }
    HurtTime = 180;
    OBJ_STATE(self) = (OBJ_STATE(self) | W_WAS_HIT | W_HURT) & ~W_TURNED;
    if (--BossLives == SMALL - 1) {
        ShieldsWait = 170;
        make_pieces(PIECES_1, 0x023F, 0x00);
        make_pieces(PIECES_2, 0x023E, 0x14);
    }
    Unknown70B--;
    begin_animation(0x0234);
    CurObject = sting;
    OBJ_CONTACT(sting) = 0;
    begin_animation(0x0235);
    CurObject = self;
    boss_is_thrown_back(self, 0xAF3E);
    CurObject = caller;
}
NATIVE(0xBA9502, wasp_sting_is_hit, RTS, Y) { u16 y = cpu.y; sting_is_hit(); cpu.y = y; }

/* $BA960F: the small one is hit: it shakes, or that was the last blow */
static void small_one_is_hit(void)
{
    play_sound(0x067A);
    start_blinking();
    u16 self = CurObject = boss();
    TouchPause = 20;
    HurtTime = 180;
    OBJ_STATE(self) = (OBJ_STATE(self) | W_HURT) & ~W_TURNED;
    if (--BossLives) {
        OBJ_STATE(self) |= W_SHAKES;
        ShakeAt(self) = SHAKING;
        ShakeEnd(self) = SHAKING_END;
        OBJ_YSPEED(self) = OBJ_XTARGET(self) = 1;                           /* frames for each step */
        return;
    }
    OBJ_YSPEED(self) = 0;
    OBJ_YTARGET(self) = 0x0180;
    OBJ_XSPEED(self) = 0x02E0;
    OBJ_XTARGET(self) = 0x0300;
    StingColor = 400;                                                       /* here: frames until the level is over */
    NewObject = self;
    begin_new_animation(0x02A1);
    play_sound(0x047F);
    spawn(0x0196);
    spawn(0x0198);
    spawn(0x019A);
}
NATIVE(0xBA960F, wasp_small_one_is_hit, RTS, 0) { small_one_is_hit(); }

/* $BA9697: to and fro, by a list of steps */
static void shake_wasp(void)
{
    u16 self = this_object();
    if (ShakeAt(self) == ShakeEnd(self)) {
        OBJ_STATE(self) &= ~W_SHAKES;
        OBJ_XSPEED(self) = OBJ_XTARGET(self) = OBJ_YSPEED(self) = OBJ_YTARGET(self) = 0;
        return;
    }
    if (--OBJ_YSPEED(self)) return;
    OBJ_YSPEED(self) = OBJ_XTARGET(self);
    OBJ_X(self) += mem16((u32)cpu.db << 16 | ShakeAt(self));
    ShakeAt(self) += 2;
    sting_follows();
}
NATIVE(0xBA9697, wasp_shake, RTS, 0) { ASSUME(cpu.db == 0xBA && ShakeAt(this_object()) >= SHAKING && ShakeAt(CurObject) <= SHAKING_END && is_boss(Boss)); shake_wasp(); }

/* ---- the wasp's own frame ---------------------------------------------------------------------------------------------------------------------- */
/* $BA9274: throws eight things at once, every now and then; which way they fly depends on the lives */
static void throw_volley(void)
{
    u16 self = this_object();
    OBJ_STATE(self) ^= W_ODD_FRAME;
    if (!VolleyTime || --VolleyTime) return;
    play_sound(0x077C);
    VolleyTime = VolleyEvery;
    Scratch650 = SHOTS;
    ASSUME(BossLives <= 9);
    u16 shot = table(rom16(BY_LIVES + 2 * BossLives) + 10);
    do {
        cpu.y = SPAWN_SHOT;
        call(0xBB8418);
        u16 made = other_object(NewObject);
        OBJ_XSPEED(made) = table(shot);
        OBJ_YSPEED(made) = table(shot + 2);
        OBJ_XTARGET(made) = table(shot + 4);
        OBJ_YTARGET(made) = table(shot + 6);
        OBJ_42(made) = table(shot + 8);
        OBJ_44(made) = table(shot + 10);
        begin_new_animation(table(shot + 12));
        shot += SHOT_SIZE;
    } while (--Scratch650);
}
NATIVE(0xBA9274, wasp_throw_volley, RTS, 0) { ASSUME(cpu.db == 0xBA); throw_volley(); }

/* towards the Kong, but not to and fro over it */
static u16 speed_to(u16 self, u16 way) { return way == 0 ? 0 : way == 1 ? OBJ_28(self) : ~OBJ_28(self); }      /* one too many to the left and up: the carry is clear before the sbc */

/* $BA9324: flies after the Kong until the time is over, or for ever when it is small */
static void hunt(void)
{
    u16 self = this_object();
    if (HuntTime && !--HuntTime) {
        OBJ_MESSAGE(other_object(BossPart)) = 0;
        TouchPause = 0;
        OBJ_STATE(self) &= ~(W_HURT | W_HUNTS);
        set_palette(self, COLORS);
        VolleyTime = 0;
        OBJ_44(self) = 0;
        OBJ_46(self) = 0xAE87;
        boss_next_steps();
        return;
    }
    u16 kong = active_kong(), x = OBJ_X(kong), y = OBJ_Y(kong);
    bool turned = OBJ_STATE(self) & W_TURNED;
    if (OBJ_X(self) >= x) {
        if (!turned && !looks_left(self)) starts_to_turn();
        OBJ_XTARGET(self) = speed_to(self, (u16)(OBJ_X(self) - 16) >= x ? 2 : 0);
    } else {
        if (!turned && looks_left(self)) starts_to_turn();
        OBJ_XTARGET(self) = speed_to(self, (u16)(OBJ_X(self) + 16) < x ? 1 : 0);
    }
    if ((u16)(OBJ_Y(self) - 10) >= y) OBJ_YTARGET(self) = speed_to(self, 2);
    else OBJ_YTARGET(self) = speed_to(self, (u16)(OBJ_Y(self) - 9) < y ? 1 : 0);
    call(0xB6D7F0);
    OBJ_XTARGET(self) += SwayX;
    OBJ_YTARGET(self) += SwayY;
    turn_xspeed(OBJ_22(self));
    turn_yspeed(OBJ_22(self));
    move_by_speed();
    u16 sting = other_object(BossPart);
    if (sting) { OBJ_X(sting) = OBJ_X(self); OBJ_Y(sting) = OBJ_Y(self); }
}
NATIVE(0xBA9324, wasp_hunt, RTS, 0) { hunt(); }

static void make_shields(void)
{
    static const u8 delay[4] = {0, 0x0E, 0x1D, 0x2C};
    OBJ_4E(Boss) = SHIELD_RADIUS;
    OBJ_4C(Boss) = 0;
    for (int i = 0; i < 4; i++) {
        spawn(SPAWN_SHIELD);
        u16 made = other_object(NewObject);
        OBJ_4A(made) = i << 14;                 /* a quarter of the circle apart */
        OBJ_CONTACT(made) = delay[i] + 1;       /* here: frames until it appears */
    }
}
/* the sting falls off, and the wasp becomes small */
static void change(u16 self)
{
    OBJ_MESSAGE(self) = 0;
    if (ShieldsWait && !--ShieldsWait) { OBJ_STATE(self) &= ~W_CHANGES; make_shields(); }
    if (StingWait && !--StingWait) {
        CurObject = other_object(BossPart);
        ASSUME(CurObject);
        remove_object();
        CurObject = boss();
        BossPart = 0;
        begin_animation(0x0240);
        OBJ_Y(CurObject) -= 8;
    }
}

static void set_up(u16 self)
{
    call(0xB4AEAF);
    TouchPause = 0;
    OBJ_MESSAGE(self) = 0;
    TextFlags = WayFlags = TalkFlags = 0;
    W16(0x065A) = 0xAE87;
    BossLives = 9;
    Unknown70B = 2;
    spawn(SPAWN_STING);
    Boss = self;
    BossPart = OBJ_42(self) = NewObject;
    OBJ_44(self) = 0;
    StingColorTime = 10;
    StingColor = STING_COLORS;
    boss_next_steps();
}

/* it hunts, or follows its path; then the hits on the small one */
static void acts(u16 self)
{
    bool big = BossLives >= SMALL;
    if (big && OBJ_STATE(self) & W_HURT) goto path;
    if (OBJ_STATE(self) & W_SHAKES) { shake_wasp(); return; }
    if (OBJ_STATE(self) & W_HUNT_BEGINS) call(0xB6ADF1);
    else if (!(OBJ_STATE(self) & W_HUNTS)) goto path;
    if (BossLives < SMALL) call(0xB6ADC6);
    hunt();
    if (BossLives < SMALL && !HurtTime) {
        bool shielded = ShieldsUp, struck = OBJ_MESSAGE(self);
        if (shielded || struck) OBJ_MESSAGE(self) = 0;
        set_palette(self, shielded ? COLORS_SHIELDED : COLORS);
        if (!shielded && struck) small_one_is_hit();
    }
    throw_volley();
    return;
path:
    cpu.a = OBJ_44(self);
    cpu.x = self;
    call(0xB6B68F);
    if (!OBJ_44(CurObject)) boss_next_steps();
    throw_volley();
}

static void falls_down(u16 self)
{
    turn_xspeed(0x0F);
    turn_yspeed(1);
    move_by_speed();
    if (OBJ_XTARGET(self) == OBJ_XSPEED(self)) OBJ_XTARGET(self) = negate(OBJ_XTARGET(self));       /* sways like a leaf */
    if (!--StingColor) { call(0xBB8158); ask_kong_action(EVENT_WON); }
}

/* type $080 */
static void wasp(void)
{
    u16 self = this_object();
    if (!OBJ_42(self)) set_up(self);
    if (!BossLives) { falls_down(self); animate(); return; }
    ASSUME(is_boss(Boss) && Boss == self);
    HumsWasp16++;
    if (HurtTime) {
        if (--HurtTime) call(0xB6D82B);
        else {
            set_palette(self, COLORS);
            OBJ_STATE(self) &= ~W_HURT;
            OBJ_MESSAGE(self) = 0;
            if (BossPart) OBJ_MESSAGE(other_object(BossPart)) = 0;
        }
    }
    if (OBJ_STATE(self) & W_HURT && TouchPause) TouchPause--;
    else { load_hit_box(); boss_touches(0); }
    if (OBJ_STATE(self) & W_CHANGES) change(self); else acts(self);
    self = this_object();
    OBJ_4C(self) += 0x0180;                     /* the shields go round */
    if (!ShieldsUp) TalkFlags |= NO_SHIELDS;
    ShieldsUp = 0;                              /* they count themselves */
    animate();
}
NATIVE(0xBA9048, wasp, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xBA; wasp(); cpu.db = db; }

/* ---- shields: type $2C0 ------------------------------------------------------------------------------------------------------------------------ */
/* $BA9884: the movement program $0A takes middle, angle and radius from the object */
static void circle_the_wasp(u16 self)
{
    OBJ_42(self) = OBJ_X(boss());
    OBJ_44(self) = OBJ_Y(Boss);
    OBJ_46(self) = OBJ_4C(Boss) + OBJ_4A(self);
    OBJ_48(self) = OBJ_4E(Boss);
    run_movement();
}
NATIVE(0xBA9884, shield_circles, RTS, 0) { circle_the_wasp(this_object()); }

static void shield(void)
{
    u16 self = this_object();
    if (!BossLives) { remove_object(); return; }
    Constants = OBJ_CONSTANTS(self);
    switch (OBJ_STATE(self) & 0xFF) {
    case 0:
        OBJ_STATE(self)++;
        set_bits(self + 0x12, ATTR_PRIORITY, 0x2000);
        OBJ_LAYER(self) = 0xD4;
        OBJ_MOVEMENT(self) = 0x0A;
        OBJ_4C(self) = 1;                       /* blows that it bears */
        OBJ_VISIBLE(self) = HIDDEN;
        OBJ_X(self) = OBJ_X(boss());
        OBJ_Y(self) = OBJ_Y(Boss);
        circle_the_wasp(self);
        break;
    case 1:
        if (--OBJ_CONTACT(self)) break;
        play_sound(0x067B);
        OBJ_STATE(self)++;
        OBJ_VISIBLE(self) = 0;
        OBJ_MESSAGE(self) = 0;
        OBJ_COLLIDES(self) = 0x0120;
        circle_the_wasp(self);
        spawn_script(SPAWN_SHIELD_BURST);
        begin_new_animation(0x0242);
        OBJ_LAYER(other_object(NewObject))++;
        TalkFlags &= ~NO_SHIELDS;
        /* fall through */
    case 2: {
        ShieldsUp++;
        bool struck = was_struck(0x0118);
        /* A Kong's touch does nothing to it: the flags that the original looks at are not those of the touch any more, but of a plx ($B6CF75) */
        if (!struck) { load_hit_box(); boss_touches(0x5000); }
        else if (HitResult == HIT_BEATEN && !--OBJ_4C(self)) {
            start_defeat(0x0199);
            play_sound(0x050E);
            u16 speed = looks_left(other_object(OtherObject)) ? 0xFF00 : 0x0100;
            OBJ_XTARGET(self) = OBJ_XSPEED(self) = speed;
            OBJ_YSPEED(self) = 0xF800;
            OBJ_MOVEMENT(self) = MOVE_FALL;
            OBJ_STATE(self)++;
            break;
        }
        circle_the_wasp(self);
        animate();
        break;
    }
    case 3:                                     /* falls */
        run_movement();
        animate();
        if (!is_away()) break;
        OBJ_VISIBLE(self) = HIDDEN;
        OBJ_STATE(self)++;
        OBJ_4C(self) = 360;
        break;
    case 4:                                     /* a new one comes, unless there is no other left */
        if (TalkFlags & NO_SHIELDS) { remove_object(); break; }
        if (--OBJ_4C(self)) break;
        OBJ_STATE(self) = 0;
        OBJ_CONTACT(self)++;
        begin_animation(0x0240);
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBA9796, wasp_shield, OBJ, 0) { ASSUME(!BossLives || is_boss(Boss)); shield(); }

/* ---- pieces: type $2BC ------------------------------------------------------------------------------------------------------------------------- */
static void piece(void)
{
    u16 self = this_object(), leader = other_object(OBJ_48(self));
    if (OBJ_STATE(boss()) & W_PIECES_GONE) { free_object(); return; }
    bool appears = leader || OBJ_42(self);      /* one with a leader in each frame again: it stays with the wasp */
    if (leader ? OBJ_42(leader) : OBJ_42(self) && --OBJ_42(self)) return;
    if (appears) {
        OBJ_VISIBLE(self) = 0;
        OBJ_X(self) = OBJ_X(Boss) + OBJ_4A(self);
        OBJ_Y(self) = OBJ_Y(Boss) + OBJ_4C(self);
    }
    turn_xspeed(OBJ_44(self));
    turn_yspeed(OBJ_46(self));
    move_by_speed();
    if (!leader) { animate(); return; }
    OBJ_ATTR(self) = OBJ_ATTR(leader);          /* the same picture, and its tiles */
    OBJ_FRAME(self) = OBJ_FRAME(leader);
    OBJ_FRAME_SHOWN(self) = OBJ_FRAME_SHOWN(leader);
}
NATIVE(0xBA993E, wasp_piece, OBJ, 0) { piece(); }

/* ---- the sting: type $2B8 ---------------------------------------------------------------------------------------------------------------------- */
#define ToucherTop  W16(0x00DB)
#define OwnBoxTop   W16(0x00E3)
/* a thrown thing or the like that comes to the sting: a hit, and it flies off */
static void sting_is_touched(u16 self)
{
    load_hit_box();
    boss_touches(0);
    ASSUME(BossPart);
    cpu.x = other_object(BossPart);
    cpu.y = STING_BOX;
    call(0xB6E736);                             /* a box from four words, in place of the picture's */
    if (!message_to_toucher(0x0200, 0)) return;
    u16 toucher = other_object(OtherObject);
    if (toucher == BossPart || OBJ_STATE(toucher) == 1) return;
    call(0xB6FE9E);                             /* the effect of a blow, where the two meet */
    OBJ_MESSAGE(self) |= 8;
    toucher = other_object(OtherObject);
    OBJ_STATE(toucher) = 1;
    OBJ_YSPEED(toucher) = 0xFC00;
    if (!below(ToucherTop, OwnBoxTop)) OBJ_XSPEED(toucher) = negate(OBJ_XSPEED(toucher));
    OBJ_XTARGET(toucher) = 0;
}

static void sting(void)
{
    u16 self = this_object();
    if (BossLives && !(OBJ_STATE(boss()) & W_HURT)) {
        sting_is_touched(self);
        if (!(OBJ_STATE(Boss) & W_HUNTS) && !TouchPause && OBJ_MESSAGE(self)) { OBJ_MESSAGE(self) = 0; sting_is_hit(); }
    }
    if (!--StingColorTime) {                    /* it glows */
        StingColorTime = 10;
        ASSUME(StingColor >= STING_COLORS && StingColor < STING_COLORS_END && !(StingColor & 1));
        u16 color = table(StingColor);
        StingColor = StingColor + 2 == STING_COLORS_END ? STING_COLORS : StingColor + 2;
        set_palette_number(self, color);
    }
    animate();
}
NATIVE(0xBA99B1, wasp_sting, OBJ, 0) { ASSUME(cpu.db == 0xBA); sting(); }

/* ---- what it throws: type $068 ----------------------------------------------------------------------------------------------------------------- */
static void shot(void)
{
    u16 self = this_object();
    turn_xspeed(OBJ_42(self));
    turn_yspeed(OBJ_44(self));
    bool odd = OBJ_STATE(boss()) & W_ODD_FRAME;
    if (odd) { load_hit_box(); boss_touches(0); move_by_speed(); }          /* only every second frame looks at the Kongs, the other one at the map */
    else move_on_map();
    if (OBJ_CONTACT(self) & 7 || !(OBJ_XSPEED(self) | OBJ_YSPEED(self))) { remove_object(); return; }
    if (!OBJ_XSPEED(self)) OBJ_X(self) += odd ? -1 : 1;                     /* shakes across its way */
    if (!OBJ_YSPEED(self)) OBJ_Y(self) += odd ? -1 : 1;
}
NATIVE(0xBA9A9E, wasp_shot, OBJ, 0) { shot(); }

/* $BA9751: the script of the pieces' animation has ended: the pieces that use its picture go, too */
NATIVE(0xBA9751, wasp_pieces_gone, RTL, 0) { ASSUME(cpu.db < 0x40 || cpu.db >= 0x80); OBJ_STATE(boss()) |= W_PIECES_GONE; remove_object(); }

/* ---- $BA9000: the eight types of both bosses, A = number * 2 -------------------------------------------------------------------------------------- */
NATIVE(0xBA9000, boss_things, OBJ, 0)
{
    static void (*const run[])(void) = {wasp, shield, piece, sting, shot, ghost_bird, ghost_feather, ghost_bird_body};
    ASSUME(cpu.a < 16 && !(cpu.a & 1) && (!BossLives || is_boss(Boss)));
    int kind = cpu.a >> 1;
    cpu.db = 0xBA;
    run[kind]();
    if (kind == 0 || kind == 3 || kind == 5) cpu.db = 0xBA;                 /* these put the bank back, the others leave that of their last call */
}
