/* The 43 movement programs of objects: $BEF039-$BEFB66. docs/enemy.md "Movement programs"
 *
 * OBJ_MOVEMENT: low byte = number of the program, high byte = its step (or, for a program that ends by itself, the number of the next one).
 * Each is run once per frame. OBJ_XTARGET, OBJ_YTARGET are the speeds wanted, OBJ_42-OBJ_50 the program's own numbers, constant() those of the kind.
 *
 * The carry is a result of $BEF03D and $BEF039, though no flag was meant: three callers subtract with it (`sbc` without `sec` at $B3A9A6, and after $B3D028 and
 * $BED3A6). Each program leaves the carry of its last addition, comparison or shift; the building blocks here set cpu.c as the original's do, and
 * the list is at the table of the programs, at the end of this file. */
#include "enemy.h"

/* the programs' own fields */
#define HOME_X(o)        OBJ_42(o)
#define HOME_Y(o)        OBJ_44(o)
#define X_RANGE(o)       OBJ_46(o)              /* pixels: low byte to the right (or down) of HOME, high byte to the left (up) */
#define X_WANTED(o)      OBJ_48(o)              /* the speed, with the direction it has now */
#define Y_RANGE(o)       OBJ_4A(o)
#define Y_WANTED(o)      OBJ_4C(o)
enum { PROGRAM_WAIT_NEAR = 0x0C, PROGRAM_FALL_TO = 0x10, PROGRAM_RUN_TO = 0x11 };
enum { HIT_WALL = 2, LANDED_TWICE = 0x0101 };   /* bits of OBJ_CONTACT */
enum { GROUND_ZERO = 0x6300 };                  /* heights count upwards from here (c/map.h) */

/* every program is entered with Y = the object */
static u16 self_in_y(void) { ASSUME(cpu.y == CurObject); return this_object(); }

/* ---- building blocks --------------------------------------------------------------------------------------------- */

/* $BEF0AB, $BEF0C7: a place of 24 bits plus a speed */
static void add_speed(u16 fine, u16 speed)
{
    u32 sum = (u32)W16(fine) + speed;
    W16(fine) = sum;
    u16 high = W8(fine + 2) + (negative(speed) ? 0xFF : 0) + (sum >> 16);
    W8(fine + 2) = high;
    cpu.c = high >> 8;                          /* out of the third byte */
}
static void move_x(u16 self)    { add_speed(self + 0x05, OBJ_XSPEED(self)); }
static void move_y(u16 self)    { add_speed(self + 0x09, OBJ_YSPEED(self)); }
static void move_both(u16 self) { move_y(self); move_x(self); }
NATIVE(0xBEF0AB, move_x, RTS, Y | C)    { move_x(self_in_y()); }
NATIVE(0xBEF0C7, move_y, RTS, Y | C)    { move_y(self_in_y()); }
NATIVE(0xBEF0A8, move_both, RTS, Y | C) { move_both(self_in_y()); }

/* $BEFB45, $BEFB3B: nearer to the wanted speeds, as fast as this kind can */
/* The carry is the one $B8D014 and $B8CFD8 leave (approach_vx(), approach_vy() of area player2): of the step's addition to the speed, or of what came
 * before it when the difference was too small for a step */
static void turn_x_by(u16 curve) { turn_xspeed(curve); }
static void turn_y_by(u16 curve) { turn_yspeed(curve); }
static void turn_x(void) { turn_x_by(constant(CONST_TURN)); }
static void turn_y(void) { turn_y_by(constant(CONST_TURN)); }
NATIVE(0xBEFB45, turn_x, RTS, X | Y | C) { turn_x(); }
NATIVE(0xBEFB3B, turn_y, RTS, X | Y | C) { turn_y(); }

/* $BEFB4F: gravity */
void fall_by_constants(u16 self)
{
    u32 sum = (u32)constant(CONST_GRAVITY) + OBJ_YSPEED(self);
    u16 speed = sum;
    cpu.c = negative(speed) ? sum >> 16 : speed >= constant(CONST_FALL_MAX);     /* of the addition, or of the comparison with the fastest fall */
    if (!negative(speed) && speed >= constant(CONST_FALL_MAX)) speed = constant(CONST_FALL_MAX);
    OBJ_YSPEED(self) = speed;
}
NATIVE(0xBEFB4F, fall_by_constants, RTS, X | C) { fall_by_constants(this_object()); cpu.x = CurObject; }

/* a program is over: the next one is the number that stood in the high byte */
static void go_on_with_step(u16 self) { OBJ_MOVEMENT(self) = OBJ_MOVEMENT_STEP(self); }

/* the signed half, and a quarter as the original makes it: right for speeds below 64 pixels per frame */
static u16 quarter(u16 v) { u16 h = half(v); return (v << 1 & 0x8000) | h >> 1; }

/* ---- 0-4: plain ----------------------------------------------------------------------------------------------------- */
static void program_nothing(u16 self, u16 step) { }
NATIVE(0xBEF0A7, program_nothing, RTS, Y | C) { }         /* the carry goes through, as the dispatcher's `asl` left it */
static void program_both(u16 self, u16 step)    { move_both(self); }
static void program_x(u16 self, u16 step)       { move_x(self); }
static void program_y(u16 self, u16 step)       { move_y(self); }
/* 4, $BEF0E3: flies and falls, through everything */
static void program_fall(u16 self, u16 step)
{
    move_both(self);
    turn_x();
    fall_by_constants(self);
}
NATIVE(0xBEF0E3, program_fall, RTS, X | C) { program_fall(self_in_y(), 0); cpu.x = CurObject; }

/* ---- 5-8, 1B: to and fro round the place where it began ------------------------------------------------------------------ */
static void home_x(u16 self) { HOME_X(self) = OBJ_X(self); X_WANTED(self) = OBJ_XTARGET(self); }
static void home_y(u16 self) { HOME_Y(self) = OBJ_Y(self); Y_WANTED(self) = OBJ_YTARGET(self); }
static void start_x(u16 self)    { home_x(self); OBJ_MOVEMENT_STEP(self)++; }
static void start_y(u16 self)    { home_y(self); OBJ_MOVEMENT_STEP(self)++; }
static void start_both(u16 self) { home_x(self); home_y(self); OBJ_MOVEMENT_STEP(self)++; }
/* the step is counted with 16 bits: with a step of FF the original would count on into OBJ_CONSTANTS */
#define SMALL_STEP(self) ASSUME(OBJ_MOVEMENT_STEP(self) < 0xFF)
NATIVE(0xBEF101, start_x, RTS, Y)      { SMALL_STEP(cpu.y); start_x(self_in_y()); }
NATIVE(0xBEF158, start_y, RTS, X | Y)  { SMALL_STEP(cpu.y); start_y(self_in_y()); cpu.x = cpu.y; }
NATIVE(0xBEF1B2, start_both, RTS, Y)   { SMALL_STEP(cpu.y); start_both(self_in_y()); }
NATIVE(0xBEF673, start_both_far, RTS, Y) { SMALL_STEP(cpu.y); start_both(self_in_y()); }

/* has it gone past the end of its range? place, home, how far, and which way it goes */
static bool past_end(u16 place, u16 home, u16 range, u16 scale, bool back)
{
    return back ? (u16)(home - high_byte(range) * scale) >= place : (u16)(home + low_byte(range) * scale) < place;
}
/* $BEF10D, $BEF164; $BEF687 with a range of 4 pixels for each step */
static void patrol_x(u16 self)
{
    if (past_end(OBJ_X(self), HOME_X(self), X_RANGE(self), 1, negative(OBJ_XTARGET(self)))) OBJ_XTARGET(self) = X_WANTED(self) = negate(X_WANTED(self));
}
static void patrol_y_by(u16 self, u16 scale)
{
    if (past_end(OBJ_Y(self), HOME_Y(self), Y_RANGE(self), scale, negative(OBJ_YTARGET(self)))) OBJ_YTARGET(self) = Y_WANTED(self) = negate(Y_WANTED(self));
}
static void patrol_y(u16 self) { patrol_y_by(self, 1); }
NATIVE(0xBEF10D, patrol_x, RTS, Y) { patrol_x(self_in_y()); }
NATIVE(0xBEF164, patrol_y, RTS, Y) { patrol_y(self_in_y()); }
NATIVE(0xBEF687, patrol_far, RTS, Y) { u16 self = self_in_y(); patrol_x(self); patrol_y_by(self, 4); }

#define TWO_STEPS(self) ASSUME(OBJ_MOVEMENT_STEP(self) < 2)     /* two entries in the program's table */
/* 5, $BEF0EC */
static void program_patrol_x(u16 self, u16 step)
{
    TWO_STEPS(self);
    if (OBJ_MOVEMENT_STEP(self) == 0) start_x(self); else patrol_x(self);
    move_both(self);
    turn_x();
}
NATIVE(0xBEF0EC, program_patrol_x, RTS, X | Y | C) { program_patrol_x(self_in_y(), 0); }
/* 6, $BEF143 */
static void program_patrol_y(u16 self, u16 step)
{
    TWO_STEPS(self);
    if (OBJ_MOVEMENT_STEP(self) == 0) start_y(self); else patrol_y(self);
    move_both(self);
    turn_y();
}
NATIVE(0xBEF143, program_patrol_y, RTS, X | Y | C) { program_patrol_y(self_in_y(), 0); }
/* 7, $BEF19A */
static void program_patrol_both(u16 self, u16 step)
{
    TWO_STEPS(self);
    if (OBJ_MOVEMENT_STEP(self) == 0) start_both(self); else { patrol_x(self); patrol_y(self); }
    move_both(self);
    turn_x();
    turn_y();
}
NATIVE(0xBEF19A, program_patrol_both, RTS, X | Y | C) { program_patrol_both(self_in_y(), 0); }
/* 8, $BEF1CC: up and down on its way. It moves twice as far sideways as its speed says: program 6 moves it once more */
static void program_wave(u16 self, u16 step)
{
    turn_x();
    move_x(self);
    program_patrol_y(self, step);
}
NATIVE(0xBEF1CC, program_wave, RTS, X | Y | C) { program_wave(self_in_y(), 0); }
/* 1B, $BEF65B: as 7, four times as far up and down */
static void program_patrol_far(u16 self, u16 step)
{
    TWO_STEPS(self);
    if (OBJ_MOVEMENT_STEP(self) == 0) start_both(self); else { patrol_x(self); patrol_y_by(self, 4); }
    move_both(self);
    turn_x();
    turn_y();
}
NATIVE(0xBEF65B, program_patrol_far, RTS, X | Y | C) { program_patrol_far(self_in_y(), 0); }

/* ---- 9: along a line of points ------------------------------------------------------------------------------------------- */
/* a list in the kind's bank: pairs x, y; or a command: */
enum { PATH_SET_FIELD = 0xFFFA /* field, value */, PATH_SWING = 0xFFFB /* frames, step */, PATH_TURN = 0xFFFC /* how fast */, PATH_GO_TO = 0xFFFD /* address */,
       PATH_SPEED = 0xFFFE /* and bit 15: points count from where it is */, PATH_END = 0xFFFF };
#define PATH_AT(o)       OBJ_42(o)              /* address of the next entry */
#define PATH_SPEEDS(o)   OBJ_44(o)              /* 1/256 pixel per frame along the longer side; $8000: relative points */
#define GOAL_X(o)        OBJ_46(o)              /* one of the two is 0: only the longer side is watched */
#define GOAL_Y(o)        OBJ_48(o)
#define PATH_TURNS(o)    OBJ_4A(o)              /* numbers for turn_xspeed(): low byte for the shorter side, high byte for the longer one */
#define SWING_TIME(o)    OBJ_4C(o)              /* low byte frames there or back, high byte those that remain; 0 = none */
#define SWING_STEP(o)    OBJ_50(o)              /* added in each frame to the wanted speed of the shorter side */

/* $BEF361: speed * shorter / longer, with 8 significant bits of each */
static u16 share_of_speed(u16 self, u16 shorter, u16 longer)
{
    int shift = 0;
    for (; shorter >= 0x100; shorter >>= 1) shift++;
    reg8(0x4202, shorter);
    u16 speed = PATH_SPEEDS(self) & 0x7FFF;
    for (; speed >= 0x100; speed >>= 1) shift++;
    reg8(0x4203, speed);
    reg16(0x4204, regr16(0x4216));
    if (longer == 0) return 0;
    for (; longer >= 0x100; longer >>= 1) shift--;
    reg8(0x4206, longer);
    u16 share = regr16(0x4214);
    return shift >= 0 ? share << shift : share >> -shift;
}
NATIVE(0xBEF361, share_of_speed, RTS, A | X) { ASSUME(is_object(cpu.x)); cpu.a = share_of_speed(cpu.x, cpu.a, cpu.y); }

/* $BEF20F */
static void steer(u16 self)
{
    u16 turns = PATH_TURNS(self);
    if (GOAL_X(self)) turns = swapped(turns);
    turn_x_by(low_byte(turns));
    turn_y_by(high_byte(turns));
    u16 time = SWING_TIME(self);
    if (!time) return;
    SWING_TIME(self) = time - 0x0100;
    if (time < 0x0100) {                               /* there: and back again */
        W8(self + 0x4D) = low_byte(time);
        SWING_STEP(self) = negate(SWING_STEP(self));
    }
    u16 target = GOAL_X(self) ? self + 0x2A : self + 0x26;
    W16(target) += SWING_STEP(self);
}
static u16 with_sign_of(u16 sign, u16 v) { return negative(sign) ? negate(v) : v; }

/* $BEF266: takes the next point, after the commands before it */
static void next_point(u16 self)
{
    cpu.db = 0xBE;
    Scratch5E = 0;
    Scratch60 = ConstantsBank;
    for (int read = 0;; read++) {
        ASSUME(read < 64);                      /* a list that goes in a circle without a point would hang */
        u32 bank = (u32)(ConstantsBank & 0xFF) << 16;
        u16 at = PATH_AT(self);
        ASSUME(bank >= 0xC00000 && at < 0xFFFA);         /* the lists are in the ROM */
        PATH_AT(self) += 4;
        u16 word = mem16(bank | at), arg = mem16(bank | (at + 2)), arg2 = mem16(bank | (at + 4));
        switch (word) {
        case PATH_SET_FIELD:
            ASSUME(arg < OBJECT_SIZE);
            W16(self + arg) = arg2;
            PATH_AT(self) += 2;
            break;
        case PATH_SWING:
            SWING_TIME(self) = arg;
            SWING_STEP(self) = arg2;
            PATH_AT(self) += 2;
            break;
        case PATH_TURN:  PATH_TURNS(self) = arg; break;
        case PATH_GO_TO: PATH_AT(self) = arg; break;
        case PATH_SPEED: PATH_SPEEDS(self) = arg; break;
        case PATH_END:
            OBJ_MOVEMENT(self) = 0;
            steer(self);
            return;
        default: {
            u16 dx = word, dy = arg;
            if (PATH_SPEEDS(self) & 0x8000) { GOAL_X(self) = OBJ_X(self) + dx; GOAL_Y(self) = OBJ_Y(self) + dy; }
            else { GOAL_X(self) = word; GOAL_Y(self) = arg; dx = word - OBJ_X(self); dy = arg - OBJ_Y(self); }
            Tmp32 = dx; Tmp34 = dy;
            u16 across = W16(0x36) = absolute(dx), up_down = W16(0x38) = absolute(dy), speed = PATH_SPEEDS(self) & 0x7FFF;
            if (across >= up_down) {
                GOAL_Y(self) = 0;
                OBJ_XTARGET(self) = with_sign_of(dx, speed);
                OBJ_YTARGET(self) = with_sign_of(dy, share_of_speed(self, up_down, across));
            } else {
                GOAL_X(self) = 0;
                OBJ_YTARGET(self) = with_sign_of(dy, speed);
                OBJ_XTARGET(self) = with_sign_of(dx, share_of_speed(self, across, up_down));
            }
            W8(self + 0x4D) = low_byte(SWING_TIME(self)) >> 1;     /* the first swing is half as long */
            steer(self);
            return;
        }
        }
    }
}
/* there, or past it? The goal as a line across the longer side */
static bool reached(u16 goal, u16 place, u16 speed) { return goal == place || (goal >= place) == negative(speed); }

/* $BEF1E0, $BEF1EE */
static void path_start(u16 self)
{
    OBJ_MOVEMENT_STEP(self)++;
    PATH_TURNS(self) = 0x1919;
    SWING_TIME(self) = 0;
    SWING_STEP(self) = 0;
    next_point(self);
}
static void path_run(u16 self)
{
    bool there = false;
    if (PATH_AT(self)) {
        if (GOAL_X(self)) there = reached(GOAL_X(self), OBJ_X(self), OBJ_XTARGET(self));
        else if (GOAL_Y(self)) there = reached(GOAL_Y(self), OBJ_Y(self), OBJ_YTARGET(self));
    }
    if (there) next_point(self); else steer(self);
}
NATIVE(0xBEF1E0, path_start, RTS, Y) { SMALL_STEP(cpu.y); path_start(self_in_y()); cpu.y = CurObject; }
NATIVE(0xBEF1EE, path_run, RTS, Y)   { path_run(self_in_y()); cpu.y = CurObject; }
/* 9, $BEF1D5 */
static void program_path(u16 self, u16 step)
{
    ASSUME(step < 2);
    if (step == 0) path_start(self); else path_run(self);
    move_both(self);
}

/* ---- A, B, 1A: in a circle --------------------------------------------------------------------------------------------------- */
#define ANGLE(o)         OBJ_46(o)              /* 1/65536 of a turn; here OBJ_XSPEED is added to it */
#define RADIUS(o)        OBJ_48(o)              /* high byte: pixels */

/* $BEF47B: -value * radius; value from the table of sines, -255 to 255 */
static u16 minus_times_radius(u16 value)
{
    reg16(0x4202, absolute(value) | Scratch5E);
    u16 length = regr8(0x4217);
    return negative(value) ? length : negate(length);
}
/* 1A, $BEF449: puts it where the angle says. The angle counts from the right against the clock (probably) */
static void put_on_circle(u16 self, u16 from)
{
    cpu.db = 0xBE;
    Scratch5E = RADIUS(from) & 0xFF00;
    Scratch60 = high_byte(ANGLE(from));
    cpu.a = Scratch60; original(0xB3F4B8, RTL);             /* minus_sine() of area objects2 */
    OBJ_X(self) = HOME_X(self) + minus_times_radius(cpu.a);
    cpu.a = Scratch60; original(0xB3F4BC, RTL);             /* minus_cosine() */
    u16 up = minus_times_radius(cpu.a);
    cpu.c = ((u32)(u16)~up + 1 + HOME_Y(self)) >> 16;       /* of the subtraction, made as an addition */
    OBJ_Y(self) = HOME_Y(self) - up;
}
NATIVE(0xBEF449, put_on_circle, RTS, X | C) { ASSUME(cpu.x == 0x1A * 2 || is_object(cpu.x)); put_on_circle(this_object(), cpu.x); cpu.x = CurObject; }
/* as a program by itself it is as broken as D: angle and radius come from $7A-$7D */
static void program_circle_place(u16 self, u16 step) { put_on_circle(self, 0x1A * 2); }

/* A, $BEF3C3: round and round */
static void program_circle(u16 self, u16 step)
{
    ASSUME(step < 2);
    if (step == 0) {
        HOME_X(self) = OBJ_X(self);
        HOME_Y(self) = OBJ_Y(self);
        OBJ_XSPEED(self) = OBJ_XTARGET(self);
        OBJ_MOVEMENT_STEP(self)++;
    }
    ANGLE(self) += OBJ_XSPEED(self);
    put_on_circle(self, self);
}
NATIVE(0xBEF3C3, program_circle, RTS, X | C) { u16 step = cpu.a; ASSUME(!(step & 1)); if (step == 0) SMALL_STEP(cpu.y); program_circle(self_in_y(), step >> 1); cpu.x = CurObject; }

/* B, $BEF3E6: a pendulum. OBJ_4A: the angles where it turns, high byte at the end it goes to with a speed above 0 ... */
static void program_pendulum(u16 self, u16 step)
{
    ASSUME(step < 2);
    if (step == 0) {
        HOME_X(self) = OBJ_X(self);
        HOME_Y(self) = OBJ_Y(self);
        OBJ_XSPEED(self) = OBJ_XTARGET(self);
        if (negative(OBJ_XTARGET(self))) OBJ_4A(self) = swapped(OBJ_4A(self));
        OBJ_MOVEMENT_STEP(self)++;
    }
    u16 end = Scratch5E = (negative(OBJ_XTARGET(self)) ? OBJ_4A(self) : swapped(OBJ_4A(self))) & 0xFF00;
    u16 angle = Scratch60 = ANGLE(self), speed = OBJ_XSPEED(self);
    ANGLE(self) = angle + speed;
    bool past = negative(speed) ? (u16)(end - angle) >= speed : (u32)(u16)(end - angle - 1) + speed > 0xFFFF;
    if (past) OBJ_XTARGET(self) = negate(OBJ_XTARGET(self));
    turn_x_by(0x0A);
    put_on_circle(self, self);
}
NATIVE(0xBEF3E6, program_pendulum, RTS, X | C) { u16 step = cpu.a; ASSUME(!(step & 1)); if (step == 0) SMALL_STEP(cpu.y); program_pendulum(self_in_y(), step >> 1); cpu.x = CurObject; }

/* ---- C, D, E, 18, 19: waiting for something. The step is the number of the program that follows ------------------------------------ */
/* C, $BEF4A5: for OBJ_X_FRACTION frames */
static void program_wait(u16 self, u16 step)
{
    if (negative(--OBJ_X_FRACTION(self))) OBJ_MOVEMENT(self) = step;
}
/* C: out of the `lsr` of the step when the wait is over, else as it came */
NATIVE(0xBEF4A5, program_wait, RTS, X | C) { u16 step = cpu.a; program_wait(self_in_y(), step >> 1); if (negative(OBJ_X_FRACTION(cpu.y))) cpu.c = step & 1; cpu.x = cpu.y; }

/* D, $BEF4AE, cannot work: it takes the object from register X, where the number of the program is (times 2: $1A), so it looks at $1E and $22 instead of the object's fields, and
 * its end writes the next program to $6C, the ridden animal. Nothing was seen that uses it. Meant is: until the active Kong has gone past a line on each side. OBJ_X_FRACTION, OBJ_Y_FRACTION: twice the distance of the line, and bit 0: the side; 0 = no line */
static bool line_not_passed(u16 line, u16 place, u16 kong)
{
    Scratch5E = Scratch5E >> 1 | line << 15;
    line = half(line) + place;
    cpu.c = line & 1;                           /* shifted out when the two sides are compared */
    return line != kong && (line >= kong) == (Scratch5E >> 15);
}
static void wait_line(u16 self)
{
    u16 kong = active_kong();
    if (OBJ_X_FRACTION(self) && line_not_passed(OBJ_X_FRACTION(self), OBJ_X(self), OBJ_X(kong))) return;
    if (OBJ_Y_FRACTION(self) && line_not_passed(OBJ_Y_FRACTION(self), OBJ_Y(self), OBJ_Y(kong))) return;
    go_on_with_step(self);
    cpu.c = 0;                                  /* `clc` */
}
static void program_wait_line(u16 self, u16 step) { wait_line(0x0D * 2); }
NATIVE(0xBEF4AE, wait_line, RTS, X | C) { ASSUME(cpu.x == 0x0D * 2 || is_object(cpu.x)); wait_line(cpu.x); }

/* E, $BEF4E8: until the active Kong is near: OBJ_X_FRACTION: high byte pixels across, low byte up and down */
static bool nearer_than(u16 place, u16 kong, u16 distance)
{
    return place >= kong ? place - kong < distance : kong - place <= distance;
}
static void program_wait_near(u16 self, u16 step)
{
    u16 kong = active_kong();
    Scratch5E = high_byte(OBJ_X_FRACTION(self));
    /* the carry: too far: is it right of (below) the Kong; near: is it above it */
    cpu.c = OBJ_X(self) >= OBJ_X(kong);
    if (!nearer_than(OBJ_X(self), OBJ_X(kong), Scratch5E)) return;
    Scratch5E = low_byte(OBJ_X_FRACTION(self));
    cpu.c = OBJ_Y(self) >= OBJ_Y(kong);
    if (!nearer_than(OBJ_Y(self), OBJ_Y(kong), Scratch5E)) return;
    cpu.c = !cpu.c;
    u16 next = OBJ_MOVEMENT_STEP(self);
    if (next) { OBJ_X_FRACTION(self) = next; next = PROGRAM_WAIT_NEAR; }        /* after a pause of as many frames as its number: then C puts in number 0 */
    OBJ_MOVEMENT(self) = next;
}
NATIVE(0xBEF4E8, program_wait_near, RTS, X | C) { program_wait_near(self_in_y(), 0); cpu.x = CurObject; }

/* 18, 19, $BEF60D, $BEF624: until the active Kong crosses a line. OBJ_X_FRACTION: the line's distance (mirrored with the object), bit 15 = on which side the Kong was. 0: a line at a height,
 * OBJ_Y_FRACTION */
static bool line_crossed(u16 self)
{
    u16 kong = active_kong(), line = OBJ_X_FRACTION(self);
    bool was = negative(line);
    line <<= 1;
    if (line) {
        cpu.c = (line + OBJ_X(self)) & 1;       /* shifted out with the comparison's result */
        bool is = (u16)(line + OBJ_X(self)) >= OBJ_X(kong);
        OBJ_X_FRACTION(self) = is << 15 | line >> 1;
        return is != was;
    }
    OBJ_X_FRACTION(self) = 0;
    line = OBJ_Y_FRACTION(self);
    was = negative(line);
    line <<= 1;
    cpu.c = (line + OBJ_Y(self)) & 1;
    OBJ_Y_FRACTION(self) = ((u16)(line + OBJ_Y(self)) >= OBJ_Y(kong)) << 15 | line >> 1;
    return was;                                 /* a bug: compared with OBJ_X_FRACTION, which is 0 here, so it is over when the Kong was on the one side, crossed or not */
}
NATIVE(0xBEF632, line_crossed, RTS, X | N | C) { ASSUME(cpu.x == CurObject); cpu.n = line_crossed(this_object()); }
static void program_line_start(u16 self, u16 step)
{
    if (looks_left(self)) OBJ_X_FRACTION(self) = negate(OBJ_X_FRACTION(self));
    OBJ_X_FRACTION(self) = half(OBJ_X_FRACTION(self));
    line_crossed(self);
    OBJ_MOVEMENT(self)++;
}
static void program_line(u16 self, u16 step) { if (line_crossed(self)) go_on_with_step(self); }
NATIVE(0xBEF60D, program_line_start, RTS, X | C) { program_line_start(self_in_y(), 0); cpu.x = CurObject; }
NATIVE(0xBEF624, program_line, RTS, X | C)   { program_line(self_in_y(), 0); cpu.x = CurObject; }

/* ---- F-17: thrown, falling, bouncing ------------------------------------------------------------------------------------------------ */
/* F, $BEF52D */
static void program_fly(u16 self, u16 step) { turn_x(); turn_y(); move_both(self); }
NATIVE(0xBEF52D, program_fly, RTS, Y | C) { program_fly(self_in_y(), 0); }

/* 10, $BEF536: step 1: thrown up; it comes to rest where it was. Step 0: at rest */
static void program_up_and_back(u16 self, u16 step)
{
    ASSUME(step < 3);
    if (step == 0) return;
    if (step == 1) {
        OBJ_MOVEMENT_STEP(self)++;
        OBJ_0C(self) = OBJ_Y(self);
        OBJ_Y_FRACTION(self) = 0;
    }
    move_y(self);
    fall_by_constants(self);
    if (step == 1) return;
    cpu.c = OBJ_0C(self) >= OBJ_Y(self);
    if (cpu.c) return;
    OBJ_Y(self) = OBJ_0C(self);
    OBJ_MOVEMENT(self) = PROGRAM_FALL_TO;
    OBJ_YSPEED(self) = 0;
}
NATIVE(0xBEF536, program_up_and_back, RTS, C) { u16 step = cpu.a; ASSUME(!(step & 1)); if (step == 2) SMALL_STEP(cpu.y); program_up_and_back(self_in_y(), step >> 1); }

/* 11, $BEF567: the same sideways: pushed away from where it looks to, it comes back */
static void program_aside_and_back(u16 self, u16 step)
{
    ASSUME(step < 3);
    if (step == 0) return;
    if (step == 1) {
        OBJ_MOVEMENT_STEP(self)++;
        OBJ_0C(self) = OBJ_X(self);
        OBJ_X_FRACTION(self) = 0;
    }
    turn_x();
    move_x(self);
    if (step == 1) return;
    u16 home = OBJ_0C(self);
    cpu.c = 1;                                  /* there: of the comparison; not yet: of the shift that compares the side with where it looks to */
    if (home != OBJ_X(self)) {
        Scratch5E = (home >= OBJ_X(self)) << 15 | Scratch5E >> 1;
        if (looks_left(self) != negative(Scratch5E)) return;
        cpu.c = 0;
    }
    OBJ_X(self) = home;
    OBJ_MOVEMENT(self) = PROGRAM_RUN_TO;
    OBJ_XSPEED(self) = 0;
}
NATIVE(0xBEF567, program_aside_and_back, RTS, C) { u16 step = cpu.a; ASSUME(!(step & 1)); if (step == 2) SMALL_STEP(cpu.y); program_aside_and_back(self_in_y(), step >> 1); }

/* 12, $BEF5A4. Up and down twice: once here, once in program 5 */
static void program_float(u16 self, u16 step) { turn_y(); move_y(self); program_patrol_x(self, step); }
NATIVE(0xBEF5A4, program_float, RTS, X | Y | C) { program_float(self_in_y(), 0); }

/* 14, $BEF5B1: flies for OBJ_CONTACT frames (nothing here looks at the map, so the word is free) */
static void program_fly_for(u16 self, u16 step)
{
    move_both(self);
    if (!negative(--OBJ_CONTACT(self))) return;
    OBJ_CONTACT(self) = 0;
    go_on_with_step(self);
}
NATIVE(0xBEF5B1, program_fly_for, RTS, X | C) { program_fly_for(self_in_y(), 0); cpu.x = CurObject; }
/* 13, $BEF5AD: and falls */
static void program_fall_for(u16 self, u16 step) { fall_by_constants(self); program_fly_for(self, step); }
NATIVE(0xBEF5AD, program_fall_for, RTS, X | C) { program_fall_for(self_in_y(), 0); cpu.x = CurObject; }

/* 15, $BEF5C3: the same, then it jumps up once more, slower: 16. OBJ_CONTACT keeps the height */
static void program_fall_and_hop(u16 self, u16 step)
{
    if (!negative(--OBJ_CONTACT(self))) { fall_by_constants(self); move_both(self); return; }
    OBJ_CONTACT(self) = OBJ_Y(self);
    cpu.c = OBJ_XSPEED(self) >> 1 & 1;          /* the second bit halved away */
    OBJ_XSPEED(self) = half(half(OBJ_XSPEED(self)));
    OBJ_YSPEED(self) = 0xFE80;
    OBJ_MOVEMENT(self)++;
}
NATIVE(0xBEF5C3, program_fall_and_hop, RTS, C) { program_fall_and_hop(self_in_y(), 0); }
/* 16, $BEF5E7: until it is below that height again */
static void program_hop(u16 self, u16 step)
{
    fall_by_constants(self);
    move_both(self);
    cpu.c = OBJ_CONTACT(self) >= OBJ_Y(self);
    if (OBJ_CONTACT(self) >= OBJ_Y(self) || negative(OBJ_YSPEED(self))) return;
    OBJ_CONTACT(self) = 0;
    go_on_with_step(self);
}
NATIVE(0xBEF5E7, program_hop, RTS, X | C) { program_hop(self_in_y(), 0); cpu.x = CurObject; }

/* 17, $BEF603: falls twice as fast as its speed says, and goes to and fro */
static void program_sink(u16 self, u16 step) { fall_by_constants(self); move_y(self); program_patrol_x(self, step); }
NATIVE(0xBEF603, program_sink, RTS, X | Y | C) { program_sink(self_in_y(), 0); }

/* ---- 1C: goes along with the active Kong, and falls to it -------------------------------------------------------------------------------- */
#define KONG_X_BEFORE(o) OBJ_48(o)              /* step 0: low byte = frames until it is there */
#define KONG_Y_BEFORE(o) OBJ_4A(o)
#define PULL(o)          OBJ_4C(o)              /* added to the speed downwards */
#define LOW_PRIORITY(o)  OBJ_4E(o)              /* $3000: the priority it gets when it comes down */
static u16 speed_to(u16 distance, u16 *sign, u8 frames)
{
    *sign = negative(distance) ? 0xFFFF : 0;
    reg16(0x4204, swapped(absolute(distance)));
    reg8(0x4206, frames);
    return regr16(0x4214);
}
static void program_with_kong(u16 self, u16 step)
{
    u16 kong = active_kong(), sign;
    if (step == 0) {
        u8 frames = KONG_X_BEFORE(self);
        u16 speed = speed_to(OBJ_Y(kong) - OBJ_Y(self), &sign, frames);
        Tmp32 = sign;
        OBJ_YSPEED(self) += sign ? negate(speed) : speed;
        speed = speed_to(OBJ_X(kong) - OBJ_X(self), &sign, frames);
        Tmp34 = sign;
        OBJ_XSPEED(self) = sign ? negate(speed) : speed;
        OBJ_MOVEMENT_STEP(self)++;
    } else {
        OBJ_X(self) += OBJ_X(kong) - KONG_X_BEFORE(self);
        OBJ_Y(self) += OBJ_Y(kong) - KONG_Y_BEFORE(self);
    }
    KONG_X_BEFORE(self) = OBJ_X(kong);
    KONG_Y_BEFORE(self) = OBJ_Y(kong);
    move_both(self);
    u16 speed = PULL(self) + OBJ_YSPEED(self);
    if (!negative(speed) && speed >= 0x0800) speed = 0x0800;
    OBJ_YSPEED(self) = speed;
    if (!negative(speed)) set_bits(self + 0x12, ATTR_PRIORITY, LOW_PRIORITY(self));
    cpu.c = negative(speed);                    /* `asl` of the speed */
}
NATIVE(0xBEF6C3, program_with_kong, RTS, X | C) { u16 step = cpu.a; if (step == 0) SMALL_STEP(cpu.y); program_with_kong(self_in_y(), step); cpu.x = CurObject; }

/* ---- 1D, 20-23, 25-28: on the ground -------------------------------------------------------------------------------------------------- */
/* 1D, $BEF780: the ends of the level are walls */
static void stay_in_level(u16 self)
{
    u16 x = OBJ_X(self), left = 0x0108, right = LevelRight + 0xF8;
    cpu.c = 1;                                              /* inside: of the comparison */
    if (x == left || (x > left && x <= right)) return;      /* the left end first: some scenes have right < left */
    OBJ_X(self) = x < left ? left : right;
    bool turning = negative(OBJ_XTARGET(self) ^ OBJ_XSPEED(self));
    cpu.c = turning;                                        /* at an end: `asl` of that sign */
    OBJ_XSPEED(self) = 0;
    if (turning) return;
    OBJ_XTARGET(self) = 0;
    OBJ_CONTACT(self) |= HIT_WALL;
}
NATIVE(0xBEF780, stay_in_level, RTS, X | C) { stay_in_level(this_object()); cpu.x = CurObject; }
static void program_stay_in_level(u16 self, u16 step) { stay_in_level(self); }

/* 21, $BEF7BC: moves, stopped by the ground and by walls; in water at a quarter of the speed (and the last two bits of the speeds are lost) */
static void move_in_level(u16 self)
{
    u16 surface = WaterY;
    if (negative(surface) || (u16)(surface + 0x10) >= OBJ_Y(self)) { move_on_map(); return; }
    OBJ_XSPEED(self) = quarter(OBJ_XSPEED(self));
    OBJ_YSPEED(self) = quarter(OBJ_YSPEED(self));
    move_on_map();
    OBJ_XSPEED(self) <<= 2;
    cpu.c = OBJ_YSPEED(self) >> 14 & 1;         /* the last bit shifted out */
    OBJ_YSPEED(self) <<= 2;
}
NATIVE(0xBEF7BC, move_in_level, RTS, C) { move_in_level(this_object()); }
static void program_move(u16 self, u16 step) { move_in_level(self); }

/* 20, $BEF7AB */
static void walk(u16 self)
{
    move_in_level(self);
    stay_in_level(self);
    turn_x();
    fall_by_constants(self);
    slide_on_slope();
}
/* the carry of the walking programs ($20, $22, $23, $25) is what the slope's routine leaves (c/pmove.c, slope_speed_from) */
NATIVE(0xBEF7AB, walk, RTS, C) { walk(this_object()); }
static void program_walk(u16 self, u16 step) { walk(self); }

/* 22, $BEF7EF: turns back at walls */
static void program_walk_and_turn(u16 self, u16 step)
{
    u16 target = OBJ_XTARGET(self);
    walk(self);
    if (OBJ_CONTACT(self) & HIT_WALL) OBJ_XTARGET(self) = negate(target);
}
NATIVE(0xBEF7EF, program_walk_and_turn, RTS, X | C) { program_walk_and_turn(self_in_y(), 0); cpu.x = CurObject; }

/* 23, $BEF808: to and fro; a wall becomes the end of its range. Ground of kind 6 (the steepest) stops its turning until it is off it */
enum { STEEPEST = 6 };
static bool on_steepest(u16 self) { return (OBJ_GROUND(self) & 7) == STEEPEST; }
static void turn_back(u16 self, u16 speed) { OBJ_XTARGET(self) = X_WANTED(self) = negate(speed); }
static void walk_patrol(u16 self)
{
    if (on_steepest(self)) { OBJ_MOVEMENT_STEP(self)++; return; }
    if (OBJ_CONTACT(self) & HIT_WALL) {
        if (negative(X_WANTED(self))) {
            u16 home = high_byte(X_RANGE(self)) + OBJ_X(self);
            HOME_X(self) = home < 0x0100 ? 0x0100 : home;
        } else HOME_X(self) = OBJ_X(self) - low_byte(X_RANGE(self));
        turn_back(self, X_WANTED(self));
    } else if (past_end(OBJ_X(self), HOME_X(self), X_RANGE(self), 1, negative(OBJ_XTARGET(self)))) turn_back(self, OBJ_XTARGET(self));
}
static void walk_off_slope(u16 self)
{
    if (on_steepest(self)) return;
    X_WANTED(self) = negate(X_WANTED(self));
    OBJ_CONTACT(self) |= HIT_WALL;
    OBJ_MOVEMENT_STEP(self)--;
}
static void walk_start(u16 self) { start_x(self); HOME_Y(self) = OBJ_Y(self); }
NATIVE(0xBEF815, walk_start, RTS, 0)     { SMALL_STEP(cpu.y); walk_start(self_in_y()); }
NATIVE(0xBEF825, walk_patrol, RTS, 0)    { SMALL_STEP(cpu.y); walk_patrol(self_in_y()); }
NATIVE(0xBEF8D0, walk_off_slope, RTS, 0) { ASSUME(OBJ_MOVEMENT_STEP(cpu.y) > 0); walk_off_slope(self_in_y()); }
static void program_walk_patrol(u16 self, u16 step)
{
    ASSUME(step < 3);
    if (step == 0) walk_start(self); else if (step == 1) walk_patrol(self); else walk_off_slope(self);
    walk(self);
}
NATIVE(0xBEF808, program_walk_patrol, RTS, C) { ASSUME(cpu.a <= 4 && !(cpu.a & 1) && OBJ_MOVEMENT_STEP(cpu.y) == cpu.a >> 1); program_walk_patrol(self_in_y(), cpu.a >> 1); }

/* 25, $BEFA15: falls with its own gravity, OBJ_22 */
static void program_light(u16 self, u16 step)
{
    move_in_level(self);
    stay_in_level(self);
    u16 speed = OBJ_22(self) + OBJ_YSPEED(self);
    if (!negative(speed) && speed >= constant(CONST_FALL_MAX)) speed = constant(CONST_FALL_MAX);
    OBJ_YSPEED(self) = speed;
    turn_x();
    slide_on_slope();
}
NATIVE(0xBEFA15, program_light, RTS, C) { program_light(this_object(), 0); }

static bool lies_on_ground(u16 self)            /* moves without turning; true = on the ground for the second frame */
{
    move_in_level(self);
    stay_in_level(self);
    fall_by_constants(self);
    slide_on_slope();
    return (OBJ_CONTACT(self) & LANDED_TWICE) == LANDED_TWICE;
}
/* 26, $BEFA37: thrown, until it lies */
static void program_drop(u16 self, u16 step) { bool lies = lies_on_ground(self); if (lies) go_on_with_step(self); cpu.c = lies; }      /* the carry: from `cmp #$0101` */
NATIVE(0xBEFA37, program_drop, RTS, X | C) { program_drop(this_object(), 0); cpu.x = CurObject; }
/* 27, $BEFA58: the same, but it bounces once, then 26 */
static void program_bounce(u16 self, u16 step)
{
    cpu.c = 0;                                  /* of `cmp #$0101` */
    if (!lies_on_ground(self)) { cpu.c = 0; return; }
    OBJ_YSPEED(self) = negate(OBJ_YSPEED(self));
    cpu.c = OBJ_XSPEED(self) >> 1 & 1;          /* the second bit halved away */
    OBJ_XSPEED(self) = half(half(OBJ_XSPEED(self)));
    OBJ_MOVEMENT(self)--;
}
NATIVE(0xBEFA58, program_bounce, RTS, X | C) { program_bounce(this_object(), 0); cpu.x = CurObject; }

/* 28, $BEFA88: at a wall it jumps up if the ground behind it is not higher than OBJ_42 pixels, else it turns back. OBJ_44: the speed of the jump */
static void program_walk_and_jump(u16 self, u16 step)
{
    u16 target = OBJ_XTARGET(self);
    walk(self);
    if (!(OBJ_CONTACT(self) & HIT_WALL)) return;
    Tmp34 = OBJ_Y(self) - OBJ_42(self);
    cpu.a = OBJ_X(self) + (negative(target) ? 0xFFF1 : 0x000F);
    cpu.x = self;
    ask_ground(0xB5C3E7);                             /* the ground at this x, from the height in $34 down (area map) */
    u16 height = cpu.a;
    if (negative(height)) {
        /* nothing there: turns back */
    } else {
        u16 ground = GROUND_ZERO - height;
        if (ground >= OBJ_Y(self) || (u32)(u16)(ground - OBJ_Y(self)) + OBJ_42(self) > 0xFFFF) {
            OBJ_XTARGET(self) = target;
            OBJ_XSPEED(self) = half(target);
            OBJ_YSPEED(self) = OBJ_44(self);
            cpu.c = target & 1;                 /* halved away */
            return;
        }
    }
    OBJ_XTARGET(self) = negate(target);
    OBJ_XSPEED(self) = 0;
    OBJ_X_FRACTION(self) = 0;
    cpu.a = 0x0561; call(0xB3A3FC);             /* sound_if_near(), which names its carry */
}
NATIVE(0xBEFA88, program_walk_and_jump, RTS, C) { program_walk_and_jump(self_in_y(), 0); }

/* 29, $BEFAE6: flies, and turns back where it runs into something */
static void program_fly_and_turn(u16 self, u16 step)
{
    u16 xtarget = W16(0x0DAA) = OBJ_XTARGET(self), ytarget = W16(0x0DAE) = OBJ_YTARGET(self);
    turn_x();
    turn_y();
    move_on_map();
    if (OBJ_XTARGET(self) == 0) { OBJ_XTARGET(self) = negate(xtarget); cpu.c = xtarget == 0; }      /* `sbc` from 0 */
    if (OBJ_YTARGET(self) != 0) cpu.c = (OBJ_CONTACT(self) & LANDED_TWICE) != 0;                    /* `cmp #1` */
    if (OBJ_YTARGET(self) == 0 || (OBJ_CONTACT(self) & LANDED_TWICE) == 1) {
        OBJ_YTARGET(self) = negate(ytarget);
        OBJ_YSPEED(self) = 0;
    }
}
NATIVE(0xBEFAE6, program_fly_and_turn, RTS, X | C) { program_fly_and_turn(self_in_y(), 0); cpu.x = CurObject; }

/* 2A, $BEFB22: only up and down */
static void program_up_down_on_map(u16 self, u16 step)
{
    u16 xtarget = OBJ_XTARGET(self), xspeed = OBJ_XSPEED(self);
    OBJ_XSPEED(self) = 0;
    turn_y();
    move_on_map();
    OBJ_XSPEED(self) = xspeed;
    OBJ_XTARGET(self) = xtarget;
}
NATIVE(0xBEFB22, program_up_down_on_map, RTS, X | C) { program_up_down_on_map(self_in_y(), 0); cpu.x = CurObject; }

/* ---- 24: beside somebody else, over the ground ------------------------------------------------------------------------------------------------- */
/* OBJ_LAYER is the object it goes with, OBJ_PARAMETER how far behind, OBJ_GROUND where that is, OBJ_0C the ground, OBJ_GROUND_BELOW how high above it wants to be */
#define PARTNER(o)       OBJ_LAYER(o)
#define BEHIND(o)        OBJ_PARAMETER(o)
#define PLACE_WANTED(o)  OBJ_GROUND(o)
/* 0 = the Kong sits in no car: then it is beside what stands at $06 (or $4A) of the direct page */
#define HAS_PARTNER(o)   ASSUME(PARTNER(o) == 0 || is_object(PARTNER(o)))
/* $BEF91C */
static u16 place_beside(u16 self)
{
    HAS_PARTNER(self);
    u16 partner = PARTNER(self);
    Tmp32 = PLACE_WANTED(self);
    /* whoever has run already in this frame has moved: then where it was before */
    return PLACE_WANTED(self) = (partner < self ? OBJ_4A(partner) : OBJ_X(partner)) - BEHIND(self);
}
NATIVE(0xBEF91C, place_beside, RTS, A | Y) { HAS_PARTNER(CurObject); cpu.a = place_beside(this_object()); cpu.y = CurObject; }

/* $BEF9F2: y of the ground near it, 0 = none */
static u16 ground_near(u16 self, u16 below, u16 beside)
{
    Tmp34 = below + OBJ_0C(self);
    cpu.a = beside + OBJ_X(self) + BEHIND(self);
    cpu.x = beside;
    ask_ground(0xB5C3E7);
    u16 height = cpu.a;
    return negative(height) ? 0 : GROUND_ZERO - height;
}
NATIVE(0xBEF9F2, ground_near, RTS, A | Z) { ASSUME(knows_terrain()); cpu.a = ground_near(this_object(), cpu.a, cpu.x); cpu.z = cpu.a == 0; }

static u16 ground_around(u16 self, u16 beside)
{
    u16 y = ground_near(self, 0, beside);
    if (!y) y = ground_near(self, 0xFFC0, beside);
    if (!y) y = ground_near(self, 0x0040, beside);
    return y;
}
/* $BEF90B, $BEF937 */
static void beside_start(u16 self)
{
    start_y(self);
    OBJ_0C(self) = OBJ_Y(self);
    PARTNER(self) = W16(active_kong() + 0x42);              /* the car the Kong sits in */
    HAS_PARTNER(self);
    place_beside(self);
}
static void beside_run(u16 self)
{
    W16(0x0A92) = 0;
    u16 here = W16(0x0A92) = ground_around(self, 0);
    W16(0x0A94) = W16(0x00AC);                              /* what kind of ground; nobody was seen who reads it */
    W16(0x0A96) = 0;
    u16 ahead = W16(0x0A96) = ground_around(self, 0x40);
    u16 ground = here ? here : ahead ? ahead : OBJ_0C(self);
    OBJ_0C(self) = ground;
    HOME_Y(self) = ground - OBJ_GROUND_BELOW(self);
    u16 way = Tmp32 = HOME_Y(self) - OBJ_Y(self);
    if (!negative(way ^ OBJ_YTARGET(self))) {               /* too far off: the faster the further */
        u16 more = negative(way) ? way + high_byte(Y_RANGE(self)) : way - low_byte(Y_RANGE(self));
        if (negative(more) == negative(way)) OBJ_YTARGET(self) = (more << 5) + Y_WANTED(self);
    }
    patrol_y(self);
    u16 place = place_beside(self);
    OBJ_X(self) += place - Tmp32;               /* ... which is where it was before */
    OBJ_XSPEED(self) = negate(OBJ_X(self) - PLACE_WANTED(self)) << 3;
}
NATIVE(0xBEF90B, beside_start, RTS, 0) { SMALL_STEP(cpu.y); beside_start(self_in_y()); }
NATIVE(0xBEF937, beside_run, RTS, 0)   { ASSUME(knows_terrain()); HAS_PARTNER(CurObject); beside_run(self_in_y()); }
/* 24, $BEF8EE */
static void program_beside(u16 self, u16 step)
{
    TWO_STEPS(self);
    if (OBJ_MOVEMENT_STEP(self) == 0) beside_start(self); else beside_run(self);
    move_both(self);
    HOME_X(self) = OBJ_X(self);
    turn_y();
}
NATIVE(0xBEF8EE, program_beside, RTS, X | Y | C) { ASSUME(OBJ_MOVEMENT_STEP(cpu.y) == 0 || (knows_terrain() && (PARTNER(cpu.y) == 0 || is_object(PARTNER(cpu.y))))); program_beside(self_in_y(), 0); }

/* The carry each program leaves (the dispatcher enters it with 0):
 *  00, 1E, 1F          0: nothing touches it
 *  01, 02, 09, 0F, 13, 14   of the place across plus the speed across, out of the third byte
 *  03                  the same, up and down
 *  04                  of the fall: gravity added to the speed if that is below 0, else "speed >= the fastest fall"
 *  05, 12, 17          of the turn across (step_and_carry())
 *  06, 07, 08, 1B, 24  of the turn up and down
 *  0A, 0B, 1A          "home y >= the circle's part" without sign, from putting it on the circle
 *  0C                  0 (its `lsr` shifts out a 0, the step is doubled)
 *  0D                  0 when the Kong has passed; else the lowest bit of line + place
 *  0E                  too far across: is it right of the Kong; too far up or down: is it below; near: is it above
 *  10                  step 0: 0; step 1: of the fall; step 2: "the y it began at >= y"
 *  11                  step 0: 0; step 1: as 02; step 2: set while it is not back or exactly there, 0 when it has gone past
 *  15                  falling: as 01; at its end: bit 1 of the speed across
 *  16                  "the height kept >= y"
 *  18, 19              the lowest bit of line + place (across; up and down when the line across is 0)
 *  1C                  is the speed downwards below 0
 *  1D                  set inside the level; at an end: do speed and goal have different signs
 *  20, 22, 23, 25      of the slope's routine $B8D25A
 *  21                  of the move $B8D5E6 (move_and_collide() of area player2); in water: bit 14 of the speed downwards after it
 *  26                  does it lie on the ground for the second frame
 *  27                  not yet: 0; when it bounces: bit 1 of the speed across
 *  28                  no wall: as 20; jumping: the lowest bit of the goal speed; turning back: of the sound's routine $B3A3FC
 *  29                  goal up and down not 0: is one of the two bits "on the ground" set; else, if it has just turned across: was the old goal 0; else of the move
 *  2A                  of the move $B8D5E6 */
/* ---- the table, $BEF051 ------------------------------------------------------------------------------------------------------------------------- */
static void (*const programs[43])(u16 self, u16 step) = {
    program_nothing, program_both, program_x, program_y, program_fall, program_patrol_x, program_patrol_y, program_patrol_both,                 /* 00 */
    program_wave, program_path, program_circle, program_pendulum, program_wait, program_wait_line, program_wait_near, program_fly,                /* 08 */
    program_up_and_back, program_aside_and_back, program_float, program_fall_for, program_fly_for, program_fall_and_hop, program_hop, program_sink, /* 10 */
    program_line_start, program_line, program_circle_place, program_patrol_far, program_with_kong, program_stay_in_level, program_nothing, program_nothing, /* 18 */
    program_walk, program_move, program_walk_and_turn, program_walk_patrol, program_beside, program_light, program_drop, program_bounce,          /* 20 */
    program_walk_and_jump, program_fly_and_turn, program_up_down_on_map,                                                                         /* 28 */
};
/* $BEF03D: high byte step, low byte program */
void move_by_program(u16 program_and_step)
{
    u16 program = low_byte(program_and_step);
    ASSUME(program < 43);                       /* as many as the table has */
    cpu.c = 0;                                  /* the dispatcher's `asl` of the step: what a program that touches no carry leaves (0, $0C, $1E, $1F, steps 0 of $10 and $11) */
    programs[program](this_object(), high_byte(program_and_step));
}
/* a program goes to its next step by itself, whatever step it is called with: see SMALL_STEP */
/* only the programs from 20 on look at the map; quiz and shop use others, and have none */
#define MAY_MOVE(n) ASSUME(CONSTANTS_IN_ROM && low_byte(n) < 43 && (low_byte(n) < 0x20 || knows_terrain()) && (!Constants || constant(CONST_TURN) < 43))
NATIVE(0xBEF03D, move_by_program, RTL, X | C) { MAY_MOVE(cpu.a); SMALL_STEP(this_object()); move_by_program(cpu.a); cpu.x = CurObject; }
NATIVE(0xBEF039, run_movement, RTL, X | C) { MAY_MOVE(OBJ_MOVEMENT(CurObject)); move_by_program(OBJ_MOVEMENT(CurObject)); cpu.x = CurObject; }
