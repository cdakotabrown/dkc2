/* The other types of bank $BE: the ghost that races the Kongs ($0BC) and its timer ($300), enemies that fly along a list and stop the music's part ($07C, $30C, $31C), swarms ($0D0), marks in
 * the map of tiles ($0D4), a row of things ($088), the hidden task ($084). docs/enemy.md */
#include "enemy.h"

static void run_script_and_move(void) { call(0xB3CB55); run_movement(); }       /* run_script() of area things: the kind's own list */
static void animate_and_move(void)    { run_animation(); run_movement(); }

/* ---- $0BC: the ghost ------------------------------------------------------------------------------------------------- */
#define TIMER(o)         OBJ_VISIBLE(o)         /* object of the timer, 0 = none; before that: how long it runs, in seconds (high byte: see make_timer()) */
#define FADE(o)          OBJ_PARAMETER(o)       /* 12-88 (probably how much the ghost shines) */
enum { GHOST_BEGINS, GHOST_WAITS, GHOST_CALM, GHOST_NEAR, GHOST_BLINKS, GHOST_ANGRY, GHOST_CAUGHT, GHOST_GOES };
/* the timer */
#define TENS(o)          OBJ_4A(o)              /* the object of the other digit */
#define SECONDS(o)       OBJ_46(o)              /* left; negative = over */
#define SECONDS_MORE(o)  OBJ_42(o)              /* still to be added, one by one */
#define SECONDS_LESS(o)  OBJ_44(o)              /* still to be taken off, as a negative number */
#define SECOND(o)        OBJ_48(o)              /* high byte: frames left of this second, low byte: frames of a second */
#define COUNT_PACE(o)    OBJ_4C(o)              /* the same for adding and taking off */
enum { TIMER_BEGINS, TIMER_RUNS, TIMER_STANDS, TIMER_OVER, TIMER_ADDS, TIMER_TAKES_OFF, TIMER_BLINKS };

/* $BEE24E: what time is it for the ghost? */
enum { GIVES_UP = -1, TIME_ENOUGH = 0, TIME_SHORT = 1, TIME_VERY_SHORT = 2, TIME_OVER = 3 };
static int ghost_time(u16 self)
{
    u16 message = OBJ_MESSAGE(self), timer = TIMER(self);
    OBJ_MESSAGE(self) = 0;
    if (negative(message)) { OBJ_STATE(self) = GHOST_GOES; TIMER(self) = 0; return GIVES_UP; }
    if (!timer || negative(SECONDS(timer))) return TIME_OVER;
    return SECONDS(timer) < 3 ? TIME_VERY_SHORT : SECONDS(timer) < 6 ? TIME_SHORT : TIME_ENOUGH;
}
/* $BEE284: the more time is left, the higher; one step per frame. true = there */
static bool ghost_fades(u16 self, u16 *fade_goal)
{
    u16 timer = TIMER(self);
    u8 seconds = W8(timer + 0x46), more;
    if (seconds >= 10) {
        reg8(0x4202, seconds + 10);
        reg8(0x4203, W8(timer + 0x48));
        more = W8(timer + 0x49);
    } else {
        reg8(0x4202, seconds);
        reg8(0x4203, W8(timer + 0x48) << 1);
        more = W8(timer + 0x49) << 1;
    }
    u16 goal = ((u16)(more + regr16(0x4216)) >> 4) + 12;
    if (goal > 0x58) goal = 0x58;
    *fade_goal = goal;
    if (goal == FADE(self)) return true;
    FADE(self) += goal > FADE(self) ? 1 : -1;
    return timer == 0;                          /* the caller looks at register Y: 0, or the timer */
}

static void ghost_becomes(u16 self, u8 state, u16 attr)
{
    W8(self + 0x2E) = state;
    if (attr) OBJ_ATTR(self) = attr;
    run_script_and_move();
}
/* $BEE0DD: the script of the ghost has put the seconds into TIMER */
static void make_timer(u16 self)
{
    if (!spawn(0xE0)) return;
    u16 timer = NewObject, wanted = TIMER(self);
    SECONDS(timer) = wanted;
    SECOND(timer) = wanted & 0xFF00;
    W16(timer + 0x47) = wanted & 0xFF00;
    SECONDS_LESS(timer) = 0;
    TIMER(self) = timer;
    OBJ_STATE(self)++;
}
/* $BEE1A6: the time is over: it hunts the Kongs */
static void ghost_hunts(u16 self)
{
    u16 box;
    ghost_fades(self, &box);
    cpu.a = box; call(0xBCFB69);                /* set_numbered_box(): the box goes by what it fades to */
    fixed_hit_box(0x0E);
    if (contact(0, 0) == MISSED) { run_script_and_move(); return; }
    if (GameFlags & 0x4000) {                   /* there was a second Kong: more time */
        u16 timer = TIMER(self);
        SECONDS(timer) = OBJ_ANIMATION(self) >= 5 ? OBJ_ANIMATION(self) : 5;
        OBJ_STATE(timer) = TIMER_BLINKS;
        play_sound(0x076D);
    } else {
        OBJ_MOVEMENT(self) = 7;
        OBJ_46(self) = 0x0404;
        OBJ_XTARGET(self) = 0x0040;
    }
    ghost_becomes(self, GHOST_CAUGHT, 0x1702);
}
static void hunting_ghost(void)
{
    u16 self = this_object();
    if ((FreezeFlags & FREEZE_THINGS) && low_byte(OBJ_STATE(self)) != GHOST_CAUGHT) return;
    int state = begin_type(), time;
    u16 unused;
    ASSUME(state == GHOST_WAITS || TIMER(self) == 0 || is_object(TIMER(self)));
    switch (state) {
    case GHOST_BEGINS:
        Ghost = self;
        OBJ_STATE(self)++;
        TIMER(self) = OBJ_MESSAGE(self) = OBJ_ANIMATION(self) = OBJ_MOVEMENT(self) = 0;
        if (OBJ_X_FRACTION(self)) { cpu.x = OBJ_X_FRACTION(self) + 0x2EEE; cpu.a = 0x20FD; call(0xB3A3B4); }    /* colours that go round */
        break;
    case GHOST_WAITS:                           /* its list says when it begins */
        if (TIMER(self)) make_timer(self); else run_script_and_move();
        break;
    case GHOST_CALM:
        time = ghost_time(self);
        if (time > TIME_ENOUGH) { ghost_becomes(self, GHOST_NEAR, 0x1502); break; }
        ghost_fades(self, &unused);
        run_script_and_move();
        break;
    case GHOST_NEAR:
        time = ghost_time(self);
        if (time == TIME_ENOUGH) { ghost_becomes(self, GHOST_CALM, 0x1502); break; }
        if (time > TIME_SHORT) { ghost_becomes(self, GHOST_BLINKS, 0); break; }
        if (time == TIME_SHORT) ghost_fades(self, &unused);
        run_script_and_move();
        break;
    case GHOST_BLINKS:
        time = ghost_time(self);
        if (time == TIME_ENOUGH || time == TIME_SHORT) { ghost_becomes(self, GHOST_NEAR, 0x1502); break; }
        if (time == TIME_OVER) { ghost_becomes(self, GHOST_ANGRY, 0x1702); break; }
        if (time == TIME_VERY_SHORT) {
            if (FrameCounter & 1) OBJ_ATTR(self) ^= 0x0200;     /* another palette */
            ghost_fades(self, &unused);
        }
        run_script_and_move();
        break;
    case GHOST_ANGRY: ghost_hunts(self); break;
    case GHOST_CAUGHT:
        if (ghost_fades(self, &unused)) {
            if (GameFlags & 0x2000) play_sound(0x076D);
            ghost_becomes(self, GHOST_CALM, 0x1502);
        } else { ghost_time(self); run_script_and_move(); }
        break;
    case GHOST_GOES:
        TIMER(self) = 0;
        ghost_fades(self, &unused);
        run_script_and_move();
        if (leave_if_away()) Ghost = 0;
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEE07E, hunting_ghost, OBJ, 0) { ASSUME(knows_terrain() && has_contact_test()); hunting_ghost(); }

/* ---- $300: its timer -------------------------------------------------------------------------------------------------------- */
/* $BEE41D: shown in one of `mask` + 1 frames and hidden again: it blinks */
static void timer_blinks(u16 self, u16 mask) { if (!(mask & FrameCounter)) TimerShown ^= self; }
static void show_digits(u16 self)               /* $BEE42E */
{
    ASSUME(is_object(TENS(self)));
    u16 seconds = negative(SECONDS(self)) ? 0 : SECONDS(self);
    ASSUME(seconds < 100);                      /* the table has as many */
    Tmp32 = rom16(0xB3DE2C + (u16)(seconds << 1));
    OBJ_FRAME(self) = low_byte(Tmp32) * 4 + 0x2D40;
    OBJ_FRAME(TENS(self)) = high_byte(Tmp32) * 4 + 0x2D40;
}
/* $BEE405: the last six seconds blink, the last three faster */
static void show_timer(u16 self)
{
    u16 seconds = SECONDS(self);
    if (negative(seconds) || seconds >= 6) TimerShown = self;
    else timer_blinks(self, seconds == 0 ? 0 : seconds < 3 ? 3 : 7);
    show_digits(self);
}
/* $BEE45B: something was found that gives or costs time */
static void change_time(u16 self)
{
    if (!SECONDS_MORE(self) && !SECONDS_LESS(self)) return;
    OBJ_STATE(self) = SECONDS_MORE(self) ? TIMER_ADDS : TIMER_TAKES_OFF;
    COUNT_PACE(self) = 0x0404;
    W8(self + 0x49) = W8(self + 0x48);
    TimerShown = self;
}
/* $BEE3E8 */
static void count_frame(u16 self)
{
    SECOND(self) -= 0x0100;
    if (!negative(SECOND(self))) return;
    SECOND(self) = low_byte(SECOND(self)) << 8 | low_byte(SECOND(self));
    if (!negative(SECONDS(self))) SECONDS(self)--;
}
/* true = the next one */
static bool pace(u16 self)
{
    if (--W8(self + 0x4D)) return false;
    W8(self + 0x4D) = W8(self + 0x4C);
    return true;
}
static void timer(void)
{
    u16 self = this_object();
    if ((FreezeFlags & FREEZE_THINGS) && low_byte(OBJ_STATE(self)) != TIMER_BLINKS) return;
    ASSUME(other_object(Ghost) == Ghost);
    if (!Ghost || !TIMER(Ghost)) {              /* gone with the ghost */
        ASSUME(TENS(self) == 0 || is_object(TENS(self)));       /* 0: there was no room for it yet */
        CurObject = TENS(self);
        remove_object();
        CurObject = self;
        remove_object();
        TimerShown = 0;
        return;
    }
    switch (OBJ_STATE(self)) {
    case TIMER_BEGINS: {
        if (!spawn(0xCC)) break;
        u16 tens = TENS(self) = NewObject;
        OBJ_X(tens) = OBJ_X(self) + 0x0100;     /* 16 pixels */
        OBJ_Y(tens) = OBJ_Y(self);
        OBJ_STATE(self)++;
        OBJ_VISIBLE(self) = HIDDEN;             /* draw_timer() shows them */
        TimerShown = self;
        SECONDS_MORE(self) = SECONDS_LESS(self) = 0;
        show_timer(self);
        break;
    }
    case TIMER_RUNS:
        change_time(self);
        count_frame(self);
        show_timer(self);
        if (negative(SECONDS(self))) OBJ_STATE(self) = TIMER_OVER;
        break;
    case TIMER_STANDS: case TIMER_OVER: break;
    case TIMER_ADDS:
        if (pace(self)) {
            SECONDS(self)++;
            if (--SECONDS_MORE(self) == 0) OBJ_STATE(self) = TIMER_RUNS;
        }
        show_timer(self);
        break;
    case TIMER_TAKES_OFF:
        if (pace(self)) {
            bool done;
            if (negative(--SECONDS(self))) { SECONDS(self) = SECONDS_LESS(self) = 0; done = true; }
            else done = ++SECONDS_LESS(self) == 0;
            if (done) OBJ_STATE(self) = TIMER_RUNS;
        }
        show_timer(self);
        break;
    case TIMER_BLINKS:                          /* until the ghost has left the Kongs */
        timer_blinks(self, 1);
        show_digits(self);
        if (low_byte(OBJ_STATE(Ghost)) != GHOST_CAUGHT) OBJ_STATE(self) = TIMER_RUNS;
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEE2D9, timer, OBJ, 0) { timer(); }

/* ---- $07C, $31C, $30C: they wait, and fly at the Kongs --------------------------------------------------------------------------- */
#define SEEN_ACROSS(o)   OBJ_PARAMETER(o)       /* see sees_kong() in c/things.h */
#define SEEN_UP_DOWN(o)  OBJ_50(o)
#define NEXT_LIST(o)     (o + 0x4E)
#define HumsWasp         W16(0x19AA)

/* $BEEC57: values for fields of the object, from a list in the kind's bank: offset, value ... a negative word. `list`: field with its address, which then points to the next one */
static void apply_list(u16 list)
{
    u16 at = Scratch5E = W16(list);
    Scratch60 = ConstantsBank;
    u32 bank = (u32)(ConstantsBank & 0xFF) << 16;
    ASSUME(bank >= 0xC00000 && at < 0xFF00);
    u16 self = this_object(), y = 0;
    for (; !negative(mem16(bank | (at + y))); y += 4) {
        ASSUME(mem16(bank | (at + y)) < OBJECT_SIZE && y < 0x80);
        W16(mem16(bank | (at + y)) + self) = mem16(bank | (at + y + 2));
    }
    W16(list) = at + y + 2;
}
NATIVE(0xBEEC57, apply_list, RTS, 0) { ASSUME(cpu.a < OBJECT_SIZE); apply_list(this_object() + cpu.a); }

static bool sees_the_kong(u16 self)
{
    cpu.a = SEEN_ACROSS(self); cpu.y = SEEN_UP_DOWN(self);
    return !call_carry(0xB3C6AB);
}
static void remember_colors(u16 self) { OBJ_22(self) = OBJ_ATTR(self); OBJ_28(self) = 0x0100; OBJ_STATE(self)++; }
/* $BEEB42: hurts whoever touches it */
static void hurts(void) { load_hit_box(); contact(0, 0); }

/* $BEEABF */
static bool wait_for_kong(u16 self)
{
    hurts();
    animate_and_move();
    if (!sees_the_kong(self)) return false;
    apply_list(NEXT_LIST(self));
    OBJ_STATE(self)++;
    return true;
}
/* $BEEB1C: until its movement is over */
static void fly_at_kong(u16 self)
{
    hurts();
    animate_and_move();
    if (OBJ_MOVEMENT(self)) return;
    OBJ_STATE(self)++;
    apply_list(NEXT_LIST(self));
}
static void change_song(u16 part) { cpu.a = part; call(0xB58018); }

/* one: only once in the game, and the music changes with it; else one of several */
static void humming_enemy(bool one)
{
    u16 self = this_object();
    HumsWasp++;
    switch (begin_type()) {
    case 0: remember_colors(self); break;
    case 1:
        if (wait_for_kong(self)) { if (one) change_song(5); }
        if (!one) leave_if_away();
        break;
    case 2:
        fly_at_kong(self);
        if (one) {                              /* over when the Kongs are where it leads to */
            u16 kong = active_kong();
            if (OBJ_X(kong) >= 0x0970 && OBJ_Y(kong) < 0x0918 && OBJ_Y(kong) >= 0x0840) remove_object();
        } else if ((u16)(OBJ_X(self) - CameraX + 0x10) >= 0x0120) leave_if_away();
        break;
    case 3: hurts(); animate_and_move(); leave_if_away(); break;
    NOT_A_STATE;
    }
}
#define CAN_FIGHT ASSUME(knows_terrain() && has_contact_test() && is_object(ActiveKong))
/* they fly along lists of points (program 9): the two numbers for turning are among the 43 there are. program 9 sets them itself, to $19 */
#define CAN_FLY   CAN_FIGHT; ASSUME(low_byte(OBJ_MOVEMENT(this_object())) != 9 || (low_byte(OBJ_4A(CurObject)) < 43 && high_byte(OBJ_4A(CurObject)) < 43))
NATIVE(0xBEEA8D, humming_enemy_once, OBJ, 0) { CAN_FLY; humming_enemy(true); }
NATIVE(0xBEEA7F, humming_enemy, OBJ, 0)      { CAN_FLY; humming_enemy(false); }

/* $30C: the one that a race is run against: the Kongs have to be at a place before it is */
#define SIGN(o)          OBJ_PARAMETER(o)       /* object that shows lights, places and so on (type $310) */
static void show_result(u16 self, u16 place) { if (spawn(0xFA)) { OBJ_STATE(self)++; RacePlace = place; } animate_and_move(); }
static void racer(void)
{
    u16 self = this_object();
    switch (begin_type()) {
    case 0:
        remember_colors(self);
        /* fall through */
    case 1:
        animate_and_move();
        if (sees_the_kong(self)) OBJ_STATE(self)++;
        break;
    case 2:                                     /* the lights at the start */
        animate_and_move();
        if (spawn(0xF8)) { SIGN(self) = NewObject; OBJ_STATE(self)++; }
        break;
    case 3:
        animate_and_move();
        ASSUME(is_object(SIGN(self)));
        if (OBJ_STATE(SIGN(self)) >= 0x0800) { OBJ_STATE(self)++; apply_list(NEXT_LIST(self)); }
        break;
    case 4: {
        u16 kong = active_kong();
        if (OBJ_X(kong) >= 0x0AD8 && OBJ_Y(kong) <= 0x01FF) OBJ_STATE(self) = 5;        /* the Kongs are the first */
        else {
            animate_and_move();
            if (OBJ_MOVEMENT(self)) break;
            OBJ_STATE(self) = 7;                /* it has flown its whole way: they have lost */
        }
        apply_list(NEXT_LIST(self));
        break;
    }
    case 5: show_result(self, 0x0101); break;
    case 6: animate_and_move(); leave_if_away(); break;
    case 7: show_result(self, 0x0202); break;
    case 8:
        if (last_kong_is_lost() || ask_kong_action(0x22)) OBJ_STATE(self) = 6;
        animate_and_move();
        leave_if_away();
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEEB4E, racer, OBJ, 0) { CAN_FLY; racer(); }

/* ---- $0D0: a swarm ----------------------------------------------------------------------------------------------------------------------- */
/* one object that makes them (state 1), and the members (state 2). All pictures come from three blocks of tiles, each sent to VRAM once */
#define SwarmCount       W16(0x19B2)            /* low byte: members in this frame; high byte: there were some already (probably) */
#define SWARM_TILES(i)   W16(0x19B4 + (i))      /* i = 0, 2, 4. First tile and palette, bit 15: the picture is there; 0 = not taken */
#define TO_MAKE(o)       OBJ_42(o)
#define WAIT(o)          OBJ_44(o)
#define PAUSE(o)         OBJ_46(o)
#define MEMBER(o)        OBJ_48(o)              /* script */
#define FRONT_OF_KONG(o) OBJ_4A(o)
#define MAKER(o)         OBJ_50(o)
enum { SWARM_NOISE = 0x0463, FREE_SWARM_TILES = 0xEE09 };

static void swarm_begins(u16 self)              /* its step is the state it gets */
{
    if (!(SWARM_TILES(0) | SWARM_TILES(2))) for (int i = 4; i >= 0; i -= 2) {
        cpu.x = self; cpu.a = 2; cpu.y = i + 2;
        if (call_carry(0xBB8341)) {             /* take_sprite_slots_far(): none are free */
            SWARM_TILES(4) = SWARM_TILES(2) = SWARM_TILES(0) = 0;
            return;
        }
        SWARM_TILES(i) = OBJ_ATTR(self) & 0x01E0;
    }
    OBJ_STATE(self) = OBJ_STATE(self) >> 8;
}
static void swarm_maker(u16 self)
{
    if (!(OBJ_STATE(self) >> 8)) { MAKER(self) = TO_MAKE(self); OBJ_STEP(self)++; }
    u16 way = OBJ_X(active_kong()) - OBJ_X(self) + FRONT_OF_KONG(self);
    if (negative(way ^ OBJ_XTARGET(self))) WAIT(self) = PAUSE(self);         /* the Kong is not there yet */
    if (!negative(WAIT(self) - 1)) WAIT(self)--;
    else if (TO_MAKE(self)) {
        cpu.y = MEMBER(self);
        if (!call_carry(0xBB83F5)) {            /* spawn_unseen() */
            u16 member = NewObject;
            TO_MAKE(self)--;
            WAIT(self) = PAUSE(self);
            MAKER(member) = self;
            OBJ_XSPEED(member) = OBJ_XSPEED(self);
            OBJ_XTARGET(member) = OBJ_XTARGET(self);
            OBJ_YSPEED(member) = OBJ_YSPEED(self);
            play_sound(0x0562);
        }
    }
    if (TO_MAKE(self) == WAIT(self)) leave_if_away();
}
/* $BEEDEE */
static void swarm_noise(void)
{
    SwarmCount++;
    if (negative(SwarmCount) || SwarmCount < 0x0100) return;
    SwarmCount |= 0x8000;
    cpu.a = SWARM_NOISE; cpu.c = 1; call(0xB3814F);         /* set_loop_sound_far() */
}
/* $BEED5A */
static void swarm_picture(u16 self)
{
    run_animation();
    u16 frame = OBJ_FRAME(self);
    if (!frame || frame == W16(self + 0x18)) return;
    u16 i = (u16)(frame - 0x2CAC) >> 1;
    ASSUME(i < 6 && !(i & 1));                  /* the three pictures */
    set_bits(self + 0x12, 0x01E0, SWARM_TILES(i));
    if (negative(SWARM_TILES(i))) { W16(self + 0x18) = OBJ_FRAME_SHOWN(self) = frame; return; }
    if (!call_carry(0xB59C00)) SWARM_TILES(i) |= 0x8000;    /* load_current_picture(); carry = no room in this frame */
}
/* $BEEE09: called when the frame is over (put_off() of area things): when there are no more, the tiles are given back */
static void free_swarm_tiles(void)
{
    if (low_byte(SwarmCount)) return;
    for (int i = 4; i >= 0; i -= 2) {
        u16 slot = (SWARM_TILES(i) & 0x01E0) >> 4;
        W16(0x0B04 + slot) = W16(0x0B06 + slot) = 0;
        SWARM_TILES(i) = 0;
    }
    cpu.a = SWARM_NOISE; cpu.c = 0; call(0xB3814F);
}
NATIVE(0xBEEE09, free_swarm_tiles, RTL, 0) { free_swarm_tiles(); }
/* $BEED98: is it over for this one? Only below the screen, and at the side it flies to */
static void swarm_member_ends(u16 self)
{
    if (OBJ_Y(self) < 0x0220) return;
    if (OBJ_Y(self) - 0x0220 < CameraY) {
        u16 x = OBJ_X(self) - CameraX;
        if (negative(OBJ_XTARGET(self))) { if (OBJ_X(self) >= CameraX) return; }
        else if (negative(x - 0x0100)) return;
    }
    if (!is_away()) return;
    u16 maker = other_object(MAKER(self));
    if (maker) { TO_MAKE(maker)++; OBJ_TYPE(self) = 0; }    /* another one will come */
    else if (!leave_if_away()) return;
    give_back_palette(OBJ_ATTR(self));
    SwarmCount--;
    if (!low_byte(SwarmCount)) { cpu.a = FREE_SWARM_TILES; call(0xB3D46C); }
}
static void swarm(void)
{
    u16 self = this_object(), state = low_byte(OBJ_STATE(self));
    switch (state) {
    case 0: swarm_begins(self); break;
    case 1: swarm_maker(self); break;
    case 2:
        Constants = OBJ_CONSTANTS(self);
        swarm_noise();
        run_movement();
        load_hit_box();
        contact(cpu.a, 0x30);                   /* the fourth set of rules asks nothing of the first argument */
        swarm_picture(self);
        swarm_member_ends(self);
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEEC82, swarm, OBJ, 0) { CAN_FIGHT; swarm(); }

/* ---- $0D4: where a Kong was, or something was taken, in the map of the level (probably: rooms that are shown or not) -------------------------- */
#define MARK(i)          W16(0x9128 + (i))     /* $7E9128: bit 7 = not here; low bits and high byte: which of those near are shown (probably) */
#define NUMBER_AT(i)     W8(0x8D28 + (i))      /* $7E8D28 */
/* $BEEF00 */
static bool forget_number(u16 self, u16 row)
{
    u16 at = row + Tmp32;
    if (NUMBER_AT(at) != W8(self + 0x44) && NUMBER_AT(++at) != W8(self + 0x44)) return false;
    NUMBER_AT(at) = 0;
    return true;
}
static void mark(void)
{
    u16 self = this_object();
    u16 i = OBJ_42(self) << 1;
    ASSUME(OBJ_42(self) < 0x0200);
    if (OBJ_STATE(self) == 0) {
        u16 kong = active_kong(), x = OBJ_X(kong), y = OBJ_Y(kong);
        bool here = (u16)(OBJ_X(self) - W8(self + 0x45)) < x && (u16)(OBJ_X(self) + W8(self + 0x44)) >= x && (u16)(OBJ_Y(self) - W8(self + 0x47)) < y && (u16)(OBJ_Y(self) + W8(self + 0x46)) >= y;
        if (here) MARK(i) &= ~0x80;
        else { MARK(i) |= 0x80; leave_if_away(); }
        return;
    }
    Tmp32 = i;
    if (!forget_number(self, 0x0500) && !forget_number(self, 0x0600)) {
        if (forget_number(self, 0x0700)) MARK(i)--;
        else {
            W8(0x9128 + i) -= 4;
            if (!(W8(0x9128 + i) & 0x0C)) W8(0x9129 + i) = 0;
            else if (W8(self + 0x44) == W8(0x9129 + i)) W8(0x9128 + i)++;
        }
    }
    OBJ_TYPE(self) = 0;
}
NATIVE(0xBEEE38, mark, OBJ, 0) { mark(); }

/* ---- $088: makes a row of things of which one, by chance, is another one ------------------------------------------------------------------------- */
/* OBJ_42: script, OBJ_44: how many, OBJ_46/OBJ_48: what is in them and in the one, OBJ_4A: which one. The constants are their places */
static void row_maker(void)
{
    u16 self = this_object();
    Constants = OBJ_CONSTANTS(self);
    if (OBJ_STATE(self) == 0) {
        call(0x808E4F);                         /* next_random_far() */
        reg16(0x4204, cpu.a);
        reg8(0x4206, OBJ_44(self));
        OBJ_STATE(self)++;
        OBJ_4A(self) = regr16(0x4216) + 1;
    }
    do {
        if (!spawn_script(OBJ_42(self))) return;            /* goes on in the next frame */
        u16 thing = NewObject;
        OBJ_X(thing) = constant(0);
        OBJ_Y(thing) = constant(2);
        OBJ_42(thing) = OBJ_44(self) == OBJ_4A(self) ? OBJ_48(self) : OBJ_46(self);
        OBJ_CONSTANTS(self) += 4;
        Constants = OBJ_CONSTANTS(self);
    } while (--OBJ_44(self));
    OBJ_TYPE(self) = 0;
}
NATIVE(0xBEEF1F, row_maker, OBJ, 0) { row_maker(); }

/* ---- $084: a hidden task over two levels ---------------------------------------------------------------------------------------------------------------- */
/* The Kongs have to go through levels $1B and $03 in turn: leave the first without a life and without another banana, the second with ten bananas more, the first with a life more, ...
 * Who has done all of it gets a coin that is not there otherwise (type $15C, state COIN_OF_SECRET; bit 0 of $0923 lets it come). Secret is not 0 after that. */
#define SecretBananas    W8(0x08BA)             /* low half of the counter when the last part was done */
#define SecretPart       W16(0x08BB)            /* parts done. Only the low byte is its own */
#define LivesWord        W16(0x0971)            /* LivesComing and LivesToTake */
enum { LEVEL_ONE = 0x1B, LEVEL_TWO = 0x03 };
static u16 decimal_minus(u16 a, u16 b) { return decimal_add(decimal_add(a, 0x9999 - b), 1); }
static void secret_failed(u16 self) { OBJ_TYPE(self) = 0; W16(0x08BA) = 0; }
static void secret_part_done(u16 self) { SecretBananas = Bananas; SecretPart++; OBJ_TYPE(self) = 0; }
static void secret_watcher(void)
{
    u16 self = this_object();
    if (Secret) { secret_failed(self); return; }
    if (OBJ_STATE(self) == 0) OBJ_STATE(self) = (SecretPart & 7) + 1;
    switch (OBJ_STATE(self)) {
    case 1:
        if (LevelNumber != LEVEL_ONE) { secret_failed(self); break; }
        SecretBananas = Bananas;
        OBJ_STATE(self)++;
        SecretPart++;
        SecretPart++;
        /* fall through */
    case 2: if (LivesWord) secret_failed(self); break;
    case 3: case 5: {
        if (LevelNumber != LEVEL_TWO) { secret_failed(self); break; }
        u16 less = decimal_minus(SecretBananas, Bananas);
        if (!less) break;
        if (low_byte(less) == 0x90) secret_part_done(self); else secret_failed(self);
        break;
    }
    case 4:
        if (LevelNumber != LEVEL_ONE || SecretBananas != Bananas) secret_failed(self);
        else if (LivesWord) secret_part_done(self);
        break;
    case 6:
        if (SecretBananas == Bananas) W16(0x0923) |= 1;
        secret_failed(self);
        break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEEF81, secret_watcher, OBJ, 0) { secret_watcher(); }
