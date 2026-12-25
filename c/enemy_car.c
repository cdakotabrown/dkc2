/* The car that the Kongs ride in (type $158): $BECF73-$BEE07D, and the sparks at its wheels (type $2F4): $BECE8D. The opponents in a race are the same type in state 4 (c/enemy_race.c).
 * docs/enemy.md "The car" */
#include "enemy_car.h"

static u16 kong_state(void) { ASSUME(ActiveKongState < 0x2000); return ActiveKongState; }
#define KONG_BUTTONS     W16(kong_state() + 4)           /* of the pad (probably): $0100 right, $0200 left, $4000 Y, $8000 B */
#define KONG_PRESSED     W16(kong_state() + 2)
#define KONG_JUMP_TIME   W16(kong_state() + 0x22)         /* frame in which B was pressed last */
#define TWO_KONGS        0x4000                             /* bit of GameFlags */

static u16 left_and_slope(u16 self) { return OBJ_GROUND(self) & 0x8007; }
/* index into the tables by slope: 2 * its kind, 1 more if it goes down to the left (probably) */
static u16 slope_index(u16 self) { u16 g = left_and_slope(self); return (u16)(g << 1) | g >> 15; }
static u16 signed8(u8 v) { return v & 0x80 ? v | 0xFF00 : v; }
/* the original's `sbc #$20` without `sec`: one frame more if the carry was clear. The jump is over then */
static void no_jump(bool carry) { KONG_JUMP_TIME = FrameCounter - 0x20 - !carry; }

/* ---- sparks ------------------------------------------------------------------------------------------------------- */
#define SPARK_CAR(o)     OBJ_42(o)
#define SPARK_WHEEL(o)   OBJ_44(o)              /* 0 or $13: row of the table: rear or front wheel (probably) */
#define SPARK_WAITS(o)   OBJ_46(o)

/* $BECEE5: at the wheel, as the car is tilted. In the air they stay where they are */
void place_spark(u16 spark)
{
    cpu.db = 0xBE;
    ASSUME(is_object(spark));
    u16 car = other_object(SPARK_CAR(spark));
    if (HEIGHT(spark)) return;
    u16 row = low_byte(TILT(car)) + SPARK_WHEEL(spark);
    ASSUME(row < 0x200);
    Tmp32 = signed8(rom8(0xBECF27 + row));
    Tmp34 = signed8(rom8(0xBECF4D + row));
    OBJ_X(spark) = OBJ_X(car) + Tmp32;
    OBJ_Y(spark) = OBJ_Y(car) + Tmp34;
}
NATIVE(0xBECEE5, place_spark, RTS, 0) { place_spark(cpu.x); }

/* $BEE010: only while there are not too many */
bool new_spark(void)
{
    if ((u16)(W16(0x19AC) - 1) & 0x8000 || !spawn(0x9A)) return false;
    W16(0x19AD)--;
    return true;
}
NATIVE(0xBEE010, new_spark, RTS, C) { cpu.c = !new_spark(); }

static void spark(void)
{
    u16 self = this_object();
    int state = begin_type();
    ASSUME(state < 2);
    if (state == 0) {
        u16 car = other_object(SPARK_CAR(self));
        if (SPARK_WAITS(self) && TILT(car) == TILT_WANTED(car) && !HEIGHT(car)) SPARK_WAITS(self) = 0;      /* a landing: until the car lies on the ground */
        if (!SPARK_WAITS(self) && new_spark()) {
            u16 other = NewObject;              /* one at the other wheel, too */
            OBJ_STATE(other) = ++OBJ_STATE(self);
            SPARK_CAR(other) = car;
            SPARK_2(car) = other;
            SPARK_WHEEL(other) = 0x13;
            place_spark(other);
        }
    }
    run_animation();
    if (OBJ_TYPE(self) && (SPARK_CAR(self) || !remove_if_away())) return;
    W16(0x19AD)++;                              /* gone */
}
NATIVE(0xBECE8D, spark, OBJ, 0) { spark(); }

static void take_spark(u16 self, u16 wheel)
{
    SPARK_CAR(NewObject) = self;
    if (wheel) SPARK_2(self) = NewObject; else SPARK_1(self) = NewObject;
    SPARK_WHEEL(NewObject) = wheel;
}
/* $BEDF8A: when it lands, and now and then on the ground: the faster the more often */
void make_sparks(void)
{
    if (FreezeFlags & FREEZE_THINGS) return;
    u16 self = this_object();
    if (!OBJ_XSPEED(self)) return;
    u16 contact = OBJ_CONTACT(self) & TOUCHED_NOW_OR_BEFORE;
    if (contact == 0x0001) {                    /* just landed */
        if (SPARK_1(self) || !new_spark()) return;
        take_spark(self, 0);
        SPARK_WAITS(NewObject) = 0x0A;
        place_spark(NewObject);
        return;
    }
    if (contact != TOUCHED_NOW_OR_BEFORE || (OBJ_GROUND(self) & 7) >= 4 || negative(OBJ_XSPEED(self))) return;
    call(0x808E4F);                             /* next_random_far() */
    u16 random = cpu.a >> 1;
    if (random >= OBJ_XSPEED(self)) return;
    u16 wheel = random & 1 ? 0x13 : 0;
    if ((wheel ? SPARK_2(self) : SPARK_1(self)) || !new_spark()) return;
    take_spark(self, wheel);
    OBJ_STATE(NewObject)++;
    place_spark(NewObject);
}
NATIVE(0xBEDF8A, make_sparks, RTS, 0) { make_sparks(); }

/* ---- the way over the ground ------------------------------------------------------------------------------------------ */
/* $BEDF72 */
static void move_down(u16 self)
{
    u32 y = (u32)OBJ_Y_FINE(self) + OBJ_YSPEED(self);
    OBJ_Y_FINE(self) = y;
    W8(self + 0x0B) += (negative(OBJ_YSPEED(self)) ? 0xFF : 0) + (y >> 16);
}
static u16 height_above(void) { return 0x6300 - cpu.a; }        /* what the map's answers mean: they count upwards from $6300 */

/* $BEDEA8: the step to the side, shorter on slopes, and the ground there. NO_CONTACT: there is none; else it lies on it or above it */
enum { NO_CONTACT, ABOVE, ON_GROUND };
static int move_aside(u16 self)
{
    u16 speed = OBJ_XSPEED(self), slope = OBJ_GROUND(self) & 7;
    u16 length = speed;
    Scratch60 = 0;
    if (negative(speed)) { length = negate(speed); if (length >= 0x10) Scratch60 = 0xFFFF; }
    Scratch5E = length >> 4;
    u32 x = OBJ_X_FINE(self);
    if (slope) {
        if (slope == 5 && negative(OBJ_YSPEED(self)) && !negative(OBJ_GROUND(self))) slope = 6;
        cpu.db = 0xBE;
        reg8(0x4202, rom8(0xBEDF6B + slope));   /* the slope's cosine, times 16 (probably) */
        reg8(0x4203, Scratch5E);
        u16 way = regr16(0x4216);
        x += Scratch60 ? (u32)(u16)~way + 1 : way;
    } else {
        x += speed;
        Scratch60 = negative(speed) ? 0xFFFF : 0;
    }
    OBJ_X_FINE(self) = x;
    W8(self + 0x07) += low_byte(Scratch60) + (x >> 16);
    u16 right = LevelRight + 0xFF;
    if (OBJ_X(self) <= 0x0100) { OBJ_X_FRACTION(self) = 0; OBJ_X(self) = 0x0100; }
    else if (OBJ_X(self) > right) { OBJ_X_FRACTION(self) = 0; OBJ_X(self) = right; }
    cpu.x = self;
    ask_ground(0xB5C3E1);                             /* ground_here() */
    if (negative(cpu.a)) {
        cpu.a = OBJ_Y(self) + 0x40;
        ask_ground(0xB5C3E3);                         /* ground_at_y(): deeper */
        if (negative(cpu.a)) return NO_CONTACT;
    }
    W16(0x0074) = height_above();
    GROUND_Y(self) = W16(0x0074);
    u16 above = GROUND_Y(self) - OBJ_Y(self);
    if (above == 0) return ON_GROUND;
    if (!negative(above)) {
        HEIGHT(self) = above;
        return above < 0x11 && (OBJ_CONTACT(self) & 0x0100) ? ON_GROUND : ABOVE;       /* small steps down do not lift it off */
    }
    if (HEIGHT(self) < 0x11) return ON_GROUND;
    HEIGHT(self) = above;
    return ABOVE;
}

/* $BEDE09: one frame. true = it lies on the ground */
bool roll_car(void)
{
    u16 self = this_object();
    OBJ_X(self) = NEXT_X(self);
    OBJ_Y(self) = NEXT_Y(self);
    u16 fall = NEXT_Y(self);
    W8(self + 0x1F) = W8(self + 0x1E);
    W8(self + 0x1E) >>= 4;
    int ground;
    bool lands;
    if (negative(OBJ_YSPEED(self))) {
        move_down(self);
        ground = move_aside(self);
        fall = OBJ_Y(self);
        lands = ground == ON_GROUND;
    } else {
        ground = move_aside(self);
        if (ground != ON_GROUND) move_down(self);
        fall = OBJ_Y(self);
        lands = ground == ON_GROUND || (ground == ABOVE && fall >= GROUND_Y(self) && !negative(HEIGHT(self)));
    }
    if (lands) {
        OBJ_Y(self) = W16(0x0074);
        HEIGHT(self) = 0;
        OBJ_CONTACT(self) |= 1;
        OBJ_YSPEED(self) = 0x0100;
        OBJ_GROUND(self) = W16(0x00AC);
        cpu.a = OBJ_X(self) + (negative(PUSH(self)) ? 0xFFF0 : 0x0010);
        cpu.x = self;
        ask_ground(0xB5C3D5);                         /* ground_at_x() */
        GROUND_AHEAD(self) = W16(0x00AC);
    } else {
        if (ground == NO_CONTACT) { GROUND_Y(self) = 0; HEIGHT(self) = NO_GROUND; OBJ_GROUND(self) = 0; }
        else { HEIGHT(self) = GROUND_Y(self) - fall; OBJ_GROUND(self) = W16(0x00AC); }
        GROUND_AHEAD(self) = 0;
    }
    u16 x = OBJ_X(self), y = OBJ_Y(self);
    OBJ_X(self) = NEXT_X(self); NEXT_X(self) = x;
    OBJ_Y(self) = NEXT_Y(self); NEXT_Y(self) = y;
    return lands;
}
#define CAN_ROLL ASSUME(knows_terrain())
NATIVE(0xBEDE09, roll_car, RTS, X | C) { CAN_ROLL; cpu.c = roll_car(); cpu.x = CurObject; }

/* ---- speed ----------------------------------------------------------------------------------------------------------------- */
/* $BEDCC3 */
void car_gravity(u16 constant_number)
{
    u16 self = this_object(), speed = OBJ_YSPEED(self) + constant(constant_number);
    if (!negative(speed) && speed >= constant(6)) speed = constant(6);
    OBJ_YSPEED(self) = speed;
}
NATIVE(0xBEDCC3, car_gravity, RTS, X) { ASSUME(cpu.x == CurObject && cpu.y < 0x20); car_gravity(cpu.y); }
enum { GRAVITY_HOLDING = 2 /* a constant's number */, GRAVITY = 4 };

/* PUSH fades when its time is over */
static void fade_push(u16 self)
{
    if (!(CAR_FLAGS(self) & CAR_PUSHED)) return;
    if (PUSH_TIME(self) >= 0x0100) { PUSH_TIME(self) -= 0x0100; EXTRA(self) = 0; return; }
    u16 step = Tmp32 = low_byte(PUSH_TIME(self)), push = PUSH(self);
    if (negative(push) ? (u32)push + step <= 0xFFFF : push >= step) { PUSH(self) = negative(push) ? push + step : push - step; return; }
    PUSH(self) = PUSH_TIME(self) = 0;
    CAR_FLAGS(self) &= ~CAR_PUSHED;
}
/* the original's compares are without signs after the signs were looked at */
static u16 kept_between(u16 self, u16 speed, bool *inside)
{
    u16 slowest = SLOWEST(self) + PUSH(self), fastest = FASTEST(self) + PUSH(self);
    *inside = false;
    if (!negative(speed)) {
        if (!negative(slowest) && slowest >= speed) return slowest;
        if (negative(fastest) || fastest < speed) return fastest;
    } else {
        if (!negative(slowest) || slowest >= speed) return slowest;
        if (negative(fastest) && fastest < speed) return fastest;
    }
    *inside = true;
    return speed;
}
/* $BEDCD8: OBJ_XSPEED goes to the speed wanted, by a 2^slowness-th of the difference in each frame; 0 = at once. Downhill it gets faster, uphill slower */
void car_speed(u16 slowness)
{
    cpu.db = 0xBE;
    W16(0x0036) = slowness;
    u16 self = this_object();
    fade_push(self);
    u16 lower = Tmp32 = (OBJ_Y(self) - LEVEL_Y(self)) * 3;
    if (PUSH(self) && negative(PUSH(self) ^ EXTRA(self))) PUSH(self) += EXTRA(self);    /* braking takes the push away first */
    else SPEED(self) += EXTRA(self);
    u16 speed = SPEED(self) + PUSH(self);
    speed = negative(speed) ? speed - lower : speed + lower;
    Tmp34 = speed;
    bool keep = true;
    if (speed < 0x0080 || speed >= 0xFF80) {                                            /* nearly stands: rolls down the slope */
        speed = Tmp34 = rom16(0xBEDDF1 + 2 * slope_index(self)) + SPEED_WANTED(self) + EXTRA(self);
        keep = CAR_FLAGS(self) & CAR_PUSHED;
    }
    bool take = true;
    if (keep) {
        bool inside;
        speed = kept_between(self, speed, &inside);
        if (inside) {
            take = negative(speed ^ SPEED_WANTED(self));                                /* it turns round: the height counts the other way */
            if (take) { Tmp32 = lower << 1; speed = negative(speed) ? speed + Tmp32 : speed - Tmp32; }
        }
        Tmp34 = speed;
    }
    if (take && !HEIGHT(self)) { SPEED(self) = speed - PUSH(self); LEVEL_Y(self) = OBJ_Y(self); }
    EXTRA(self) = 0;
    SPEED_WANTED(self) = speed;
    if (slowness) {
        u16 part = speed - OBJ_XSPEED(self);
        for (int i = 0; i < slowness; i++) part = half(part);
        if (part) speed = OBJ_XSPEED(self) + part;
    }
    OBJ_XSPEED(self) = speed;
}
NATIVE(0xBEDCD8, car_speed, RTS, X) { ASSUME(cpu.y < 16); car_speed(cpu.y); cpu.x = CurObject; }

/* $BEDCA5: the usual */
void car_physics(void)
{
    u16 self = this_object();
    if (RACE_WAITS) OBJ_XSPEED(self) = 0;
    else {
        car_speed(2);
        if (W8(self + 0x1F) & 1) return;        /* was on the ground */
    }
    car_gravity(GRAVITY);
}
NATIVE(0xBEDCA5, car_physics, RTS, X) { car_physics(); cpu.x = CurObject; }

/* $BEDC64: in the air after a jump: higher while B is held */
static void car_physics_jump(void)
{
    u16 self = this_object();
    u16 gravity = GRAVITY;
    if (CAR_FLAGS(self) & CAR_HELD) car_speed(1);
    else {
        if (!negative(OBJ_YSPEED(self))) car_speed(5);
        if (CAR_FLAGS(self) & CAR_LIGHT) { if (!PUSH_TIME(self)) gravity = GRAVITY_HOLDING; }
        else if (negative(OBJ_YSPEED(self)) && (KONG_BUTTONS & 0x8000)) gravity = GRAVITY_HOLDING;
    }
    car_gravity(gravity);
}
NATIVE(0xBEDC64, car_physics_jump, RTS, 0) { car_physics_jump(); }

/* $BEDC2B: right and left make it faster and slower, with Y held twice as much */
static void steer_by_pad(void)
{
    if (RACE_WAITS) return;
    u16 buttons = KONG_BUTTONS, i = 0;
    if (buttons & 0x0300) {
        i = buttons & 0x4000 ? 6 : 2;
        if (buttons & 0x0200) i += 2;
    }
    EXTRA(this_object()) = rom16(0xBEDC5A + i);
}
NATIVE(0xBEDC2B, steer_by_pad, RTS, 0) { steer_by_pad(); }

/* ---- pictures ------------------------------------------------------------------------------------------------------------------ */
static void show_tilt(u16 self)                 /* $BED9E3 */
{
    ASSUME(TILT(self) < 0x4000);                /* 0-18 */
    OBJ_FRAME(self) = TILT(self) * 4 + 0x14A0;
}
static void tilt_one(u16 self)                  /* $BED9C2 */
{
    if (TILT(self) != TILT_WANTED(self)) {
        TILT(self) += TILT(self) < TILT_WANTED(self) ? 1 : -1;
        TILT_TIME(self) = HEIGHT(self) >= 0x30 ? 8 : 3;
    }
    show_tilt(self);
}
/* $BED956: the tilt of the ground, and slowly there; in the air the car comes back to level while it falls (probably) */
void tilt_car(void)
{
    cpu.db = 0xBE;
    u16 self = this_object();
    u16 tilt = rom8(0xBED9EF + slope_index(self));
    if (negative(TILT(self))) {
        TILT(self) = tilt;
        TILT_TIME(self) = HEIGHT(self) >= 0x30 ? 8 : 3;
    } else {
        Tmp32 = tilt;
        if (HEIGHT(self)) {
            TILT_TIME(self) = 0;
            bool turn = negative(OBJ_YSPEED(self));
            if (!turn && HEIGHT(self) < 0x20) { TILT_WANTED(self) = tilt; turn = (u16)(tilt - TILT(self)) < 0xFFFC; }
            if (turn) { tilt_one(self); tilt_one(self); }
        } else {
            TILT_WANTED(self) = tilt;
            u16 more = tilt - TILT(self);
            bool turn = more >= 3 && more < 0xFFFD;                             /* a large difference: at once */
            if (!turn) turn = negative(--TILT_TIME(self));
            if (turn && TILT(self) == LEVEL_TILT && (GROUND_AHEAD(self) & 7) < 2 && (OBJ_GROUND(self) & 7) < 2) turn = false;       /* small bumps are not shown */
            if (turn) tilt_one(self);
        }
    }
    show_tilt(self);
}
NATIVE(0xBED956, tilt_car, RTS, X) { tilt_car(); cpu.x = CurObject; }

/* $BEDA4E: the rider is where the car is, and gets what its animation needs */
static void seat(u16 self, u16 rider)
{
    ASSUME(is_object(rider));
    OBJ_X(rider) = OBJ_X(self);
    OBJ_Y(rider) = OBJ_Y(self);
    set_bits(rider + 0x12, ATTR_FLIP_X, OBJ_ATTR(self));
    OBJ_0C(rider) = GROUND_Y(self);
    OBJ_GROUND_BELOW(rider) = HEIGHT(self);
    OBJ_44(rider) = left_and_slope(self);
    OBJ_46(rider) = GROUND_AHEAD(self) & 0x8007;
    OBJ_48(rider) = TILT(self);
    OBJ_4A(rider) = CAR_FLAGS(self);
}
/* $BED9FD */
void seat_riders(void)
{
    u16 self = this_object();
    if (DRIVER(self) && !negative(DRIVER(self))) {
        u16 driver = DRIVER(self);
        seat(self, driver);
        if (driver == ActiveKong)               /* $0AF2: how far a level car has moved up or down (probably for the camera) */
            W16(0x0AF2) = OBJ_48(driver) == LEVEL_TILT ? half(((OBJ_Y_FINE(driver) - 0x0200) & 0x0F00) - 0x0B00) : 0;
    }
    if (PASSENGER(self) && !negative(PASSENGER(self))) {
        u16 passenger = PASSENGER(self);
        seat(self, passenger);
        u16 i = 2 * (TILT(self) + (OBJ_TYPE(passenger) == 0xE4 ? 0 : 0x26));
        ASSUME(i < 2 * 2 * 0x26);               /* two rows, one for each Kong */
        OBJ_X(passenger) += rom16(0xBEDAB8 + i);
        OBJ_Y(passenger) += rom16(0xBEDADE + i);
    }
    if (SPARK_1(self)) place_spark(SPARK_1(self));
    if (SPARK_2(self)) place_spark(SPARK_2(self));
}
NATIVE(0xBED9FD, seat_riders, RTS, 0) { seat_riders(); }

/* ---- getting in and out -------------------------------------------------------------------------------------------------------------- */
static bool ask_kong_in(u16 self, u16 kong)
{
    if (!ask_kong_action(ACTION_IN_CAR)) return false;
    KongActionValue = self;
    KongActionValue2 = kong;
    return true;
}
/* $BED7F9: who gets in now? */
enum { NOBODY, DRIVER_GETS_IN, PASSENGER_GETS_IN };
static int who_gets_in(void)
{
    if (FreezeFlags & FREEZE_THINGS) return NOBODY;
    u16 self = this_object();
    if (negative(DRIVER(self) - 1)) {           /* nobody drives */
        load_hit_box();
        if (!touches_player(0x10)) return NOBODY;
        u16 kong = OtherObject;
        if (negative(OBJ_YSPEED(kong)) || OBJ_Y(self) < OBJ_Y(kong)) return NOBODY;            /* only from above */
        if (kong != ActiveKong) {
            if (OBJ_STATE(kong) == 0x1F || OBJ_STATE(kong) == 0x21 || !ask_kong_in(self, kong)) return NOBODY;
            PASSENGER(self) = kong;
            return PASSENGER_GETS_IN;
        }
        if (!ask_kong_in(self, kong)) return NOBODY;
        DRIVER(self) = kong;
        KONG_JUMP_TIME = FrameCounter - 0x20;
        BOARD_X(self) = OBJ_X(self);
        BOARD_Y(self) = OBJ_Y(self);
        return DRIVER_GETS_IN;
    }
    if (!(GameFlags & TWO_KONGS) || !negative(PASSENGER(self) - 1)) return NOBODY;
    u16 other = OtherKong;
    if (!negative(PASSENGER(self))) {           /* while the driver got in the car has rolled on: the second one still jumps to the old place */
        OBJ_X(other) += OBJ_X(self) - BOARD_X(self);
        OBJ_Y(other) += OBJ_Y(self) - BOARD_Y(self);
    }
    if (!touches_this_object(other) || !ask_kong_in(self, other)) return NOBODY;
    PASSENGER(self) = other;
    return PASSENGER_GETS_IN;
}
#define CAN_BE_TOUCHED ASSUME(has_contact_test() && is_object(ActiveKong) && (KongCar == 0 || is_object(KongCar)) && (OtherKong == OBJECTS_FIRST || OtherKong == OBJECTS_FIRST + OBJECT_SIZE))

/* $BED92E: is there only one Kong, in a state with this flag (hurt, falls: docs/player.md)? */
bool last_kong_is_lost(void)
{
    if (GameFlags & TWO_KONGS) return false;
    ASSUME(OBJ_STATE(ActiveKong) < 0x100);
    return rom16(0xB896B7 + OBJ_STATE(ActiveKong) * 4) & 1;
}
/* $BED914: then the car has no driver any more */
static bool driver_is_lost(u16 self, bool *carry)
{
    *carry = true;
    if (!last_kong_is_lost()) return false;
    DRIVER(self) = 0;
    *carry = FrameCounter >= 0x21;
    no_jump(false);
    OBJ_COLLIDES(self) = 0;
    return true;
}
/* $BED8DA: has the number of Kongs changed? CAR_WITH_TWO follows it. NOBODY or who has to get in again */
static int kongs_changed(u16 self, bool carry)
{
    if (!((CAR_FLAGS(self) ^ GameFlags) & TWO_KONGS)) return NOBODY;
    CAR_FLAGS(self) ^= CAR_WITH_TWO;
    if (!(CAR_FLAGS(self) & CAR_WITH_TWO)) {
        DRIVER(self) = PASSENGER(self) = 0;
        no_jump(carry);
        return DRIVER_GETS_IN;
    }
    BOARD_X(self) = OBJ_X(self);
    BOARD_Y(self) = OBJ_Y(self);
    return PASSENGER_GETS_IN;
}
static int riders_changed(u16 self)
{
    bool carry;
    driver_is_lost(self, &carry);
    return kongs_changed(self, carry);
}

/* $BEDB50: a car below the picture is lost. Then B: the frame it is pressed in is written down */
static void watch_kong(u16 self, bool carry)
{
    if (RACE_WAITS) { no_jump(carry); return; }
    bool below = OBJ_Y(self) >= 0x0120 && (u16)(OBJ_Y(self) - 0x0120) >= CameraY;
    carry = below;
    if (below && !negative(DRIVER(self) - 1)) {
        carry = !ask_hurt(ACTION_CAR_LOST);
        if (!carry) OBJ_STATE(self) = CAR_STANDS_STILL;
    }
    if (CAR_FLAGS(self) & CAR_CANNOT_JUMP) no_jump(carry);
    else if (KONG_PRESSED & 0x8000) KONG_JUMP_TIME = FrameCounter;
}
static bool wants_to_jump(void) { return negative(FrameCounter - KONG_JUMP_TIME - 0x10); }     /* pressed B in the last 16 frames */

/* it is thrown up from the ground, with the constant 0 as speed. true = it has left it */
bool lift_off(u16 self)
{
    if (!(OBJ_CONTACT(self) & TOUCHED_NOW_OR_BEFORE)) return false;
    OBJ_CONTACT(self) &= ~NOT_IN_AIR;
    next_step(self);
    OBJ_YSPEED(self) = constant(0);
    return true;
}
/* $BEDB9C */
static void jump_with_kong(u16 self)
{
    if (!wants_to_jump() || !lift_off(self)) return;
    bool carry = TILT_WANTED(self) >= 0x0E;
    if (!carry) TILT_WANTED(self) = 0x0E;
    u16 driver = DRIVER(self);
    ASSUME(is_object(driver));
    OBJ_ANIM_FLAGS(driver) = 0x3000;
    OBJ_22(driver) = FrameCounter - 0x20 - !carry;          /* a bug: meant is no_jump(), but Y holds the driver here, not the Kong's state */
    play_sound(0x066A);
}
/* $BEDBE2: B: the Kongs jump out */
static void jump_out(u16 self)
{
    if (!wants_to_jump() || !ask_kong_action(ACTION_OUT_OF_CAR)) return;
    KongCar = 0;
    BOARD_X(self) = OBJ_X(self);
    BOARD_Y(self) = OBJ_Y(self);
    u16 driver = DRIVER(self);
    ASSUME(is_object(driver) && other_object(PASSENGER(self) & 0x7FFF) == (PASSENGER(self) & 0x7FFF));
    OBJ_Y(driver) -= 0x10;
    DRIVER(self) = driver | 0x8000;
    if (PASSENGER(self)) { OBJ_Y(PASSENGER(self)) -= 0x10; PASSENGER(self) = 0; }
    next_step(self);
}

/* ---- the track ------------------------------------------------------------------------------------------------------------------------------ */
/* $BEE024: places on the way that change something: x, y (0 = any), flags, sometimes a value */
static void read_track(void)
{
    u16 self = this_object();
    if (NEXT_X(self) < OBJ_X(self)) return;
    Tmp32 = SCRIPT(self);
    Tmp34 = ConstantsBank;
    u32 at = (u32)(ConstantsBank & 0xFF) << 16 | SCRIPT(self);
    ASSUME(SCRIPT(self) < 0xFFF0);
    u16 x = mem16(at), y = mem16(at + 2), flags = mem16(at + 4);
    if (x >= NEXT_X(self)) return;
    if (x >= OBJ_X(self) && (y == 0 || (u16)(y - GROUND_Y(self) + 8) < 0x10)) {
        if (flags & 0x1000) { SLOWEST(self) = mem16(at + 6); SCRIPT(self) += 2; }
        else {
            if (flags & 0x0020) PUSH_TIME(self) = HEIGHT(self);
            CAR_FLAGS(self) ^= flags;
        }
    }
    SCRIPT(self) += 6;
}
NATIVE(0xBEE024, read_track, RTS, 0) { read_track(); }

/* $BED2CA: the noise of the wheels: higher when it is faster, soft in the air */
static void wheel_noise(u16 self)
{
#define NoiseIs          W16(0x19B0)            /* 0 = none, $8000 on the ground, $8001 in the air */
#define NoiseFrame       W16(0x0636)
    if (RACE_WAITS) return;
    u16 now = HEIGHT(self) ? 0x8001 : 0x8000, before = NoiseIs;
    if (before == 0) {
        cpu.a = 0x0560; cpu.c = 1; cpu.y = now;
        call(0xB3814F);                         /* set_loop_sound_far(): carry and Z = it plays now */
        if (cpu.c && cpu.z) { NoiseIs = now; NoiseFrame = FrameCounter; }
        return;
    }
    NoiseIs = now;
    if (now != before) {
        cpu.a = now & 1 ? 50 : 200;
        call(0xB58012);                         /* set_sound_volume() */
        NoiseFrame = FrameCounter;
        return;
    }
    if (FrameCounter & 3) return;
    u16 speed = absolute(OBJ_XSPEED(self));
    if (speed > 0x0780) speed = 0x0780;
    if (speed < 0x02C0) speed = 0x02C0;
    cpu.a = (speed >> 3) - 0x80 - !(speed >> 2 & 1);
    call(0xB5801B);                             /* set_sound_pitch() */
    NoiseFrame = FrameCounter;
}
NATIVE(0xBED2CA, wheel_noise, RTS, 0) { wheel_noise(this_object()); }

/* ---- the states --------------------------------------------------------------------------------------------------------------------------------- */
#define SET_STEP(self, s) (W8((self) + 0x2F) = (s))

/* $BED7C7 */
void start_car(u16 car, u16 state)
{
    OBJ_STATE(car) = state;
    SPARK_1(car) = SPARK_2(car) = 0;
    OBJ_COLLIDES(car) = 0x1000;
    CAR_FLAGS(car) |= GameFlags & TWO_KONGS;
    TILT(car) = 0x8000;
    LEVEL_Y(car) = OBJ_Y(car);
    OBJ_XSPEED(car) = SPEED_WANTED(car) = EXTRA(car) = 0;
    OBJ_YSPEED(car) = 0x0100;
    NEXT_X(car) = OBJ_X(car);
    NEXT_Y(car) = OBJ_Y(car);
}
/* $BED794, $BED7A8: the end of a frame. The car somebody rides in, or has just jumped out of, stays */
void car_ends(void)
{
    u16 self = this_object();
    CAR_FLAGS(self) &= ~(CAR_HELD | CAR_IS_LATE);
    if (self != KongCar) leave_if_away();
}
static void empty_car_ends(u16 self)
{
    CAR_FLAGS(self) &= ~(CAR_HELD | CAR_IS_LATE);
    u16 driver = DRIVER(self);
    if (driver && (!negative(driver) || W16((driver & 0x7FFF) + 0x42) == self)) return;
    leave_if_away();
}

/* $BECFFD: the opponent's car with its driver */
static bool make_driver(u16 self, u16 number)
{
    u16 script = rom8(0xBED024 + number);
    ASSUME(!(script & 1));
    if (!spawn(script)) return false;
    u16 driver = NewObject;
    DRIVER(self) = driver;
    PASSENGER(self) = 0;
    OBJ_42(driver) = self;
    OBJ_4E(driver) = 0;
    start_car(self, SPARK_1(self));
    OBJ_COLLIDES(self) = 0;
    return true;
}
/* state 0: OBJ_46 = the state it gets */
static void car_begins(u16 self)
{
    switch (step_of(self)) {
    case 1:                                     /* only for one of the Kongs */
        if (W16(0x08A6) != DRIVER(self)) { remove_object(); return; }
        /* fall through */
    case 0:
        DRIVER(self) = PASSENGER(self) = 0;
        start_car(self, SPARK_1(self));
        car_ends();
        break;
    case 2:                                     /* opponents without a race */
        RacePlace = 0;
        if (make_driver(self, 0)) { W16(0x19BA)++; forget_place(); }
        break;
    case 3: {
        u16 number = OpponentsAhead - 1;
        if (make_driver(self, number)) OBJ_4E(NewObject) = OpponentsAhead - 1;
        break;
    }
    NOT_A_STEP;
    }
}

/* waits for the Kong */
static bool driver_got_in(u16 self) { return who_gets_in() == DRIVER_GETS_IN; }
static void start_ride(u16 self) { KongCar = self; next_step(self); }

/* the first part of each frame with somebody in it. true: the riders have changed, and it is in another step now */
static int begin_ride(u16 self)
{
    watch_kong(self, cpu.c);
    wheel_noise(self);
    return riders_changed(self);
}

/* $BED0D4: one Kong was lost beside the car: the other one is told where it is */
static void tell_kong(u16 self)
{
    if (GameFlags & 0x0100) return;
    OBJ_42(ActiveKong) = self;
    DRIVER(self) = ActiveKong | 0x8000;
    if (ask_kong_action(ACTION_OUT_OF_CAR)) OBJ_STEP(self)--;
}

/* state 1, $BED02E: the Kongs can jump out of it and in again */
static void car_can_be_left(u16 self)
{
    int who;
    switch (step_of(self)) {
    case 0:
        next_step(self);
        cpu.c = roll_car();
        /* fall through */
    case 1:
        watch_kong(self, cpu.c);
        tilt_car();
        if (driver_got_in(self)) { start_ride(self); seat_riders(); }
        car_ends();
        break;
    case 2:
        if ((who = begin_ride(self)) != NOBODY) { SET_STEP(self, who); car_ends(); break; }     /* step 1 or 2 */
        car_physics();
        roll_car();
        tilt_car();
        who_gets_in();
        read_track();
        seat_riders();
        jump_out(self);
        make_sparks();
        car_ends();
        break;
    case 3:                                     /* they have jumped out: it runs on without them */
        who = begin_ride(self);
        if (who == DRIVER_GETS_IN) { SET_STEP(self, 4); tell_kong(self); break; }
        if (who == PASSENGER_GETS_IN) { SET_STEP(self, 3); empty_car_ends(self); break; }
        car_physics();
        roll_car();
        tilt_car();
        who = who_gets_in();
        if (who == DRIVER_GETS_IN) { KongCar = self; OBJ_STEP(self)--; }
        if (who != PASSENGER_GETS_IN) { read_track(); seat_riders(); make_sparks(); }
        empty_car_ends(self);
        break;
    case 4:
        watch_kong(self, cpu.c);
        wheel_noise(self);
        tell_kong(self);
        break;
    NOT_A_STEP;
    }
}

/* states 2 and 3: it can jump. In state 2 the pad makes it faster and slower; in state 3 both Kongs have to get in before it starts */
static void car_jumping(u16 self, bool race)
{
    int who;
    switch (step_of(self)) {
    case 0:
        next_step(self);
        cpu.c = roll_car();
        /* fall through */
    case 1:
        watch_kong(self, cpu.c);
        tilt_car();
        who = who_gets_in();
        if (race ? who == DRIVER_GETS_IN : who != NOBODY && (!(GameFlags & TWO_KONGS) || (!negative(DRIVER(self) - 1) && !negative(PASSENGER(self) - 1)))) start_ride(self);
        seat_riders();
        car_ends();
        break;
    case 2:
        cpu.c = race && OBJ_X(self) >= 0x03F0;
        if (race && !cpu.c) CAR_FLAGS(self) |= CAR_IS_LATE;       /* before the start; the original also asks for a flag of $0923 with `bit` and `bcs`, which never holds */
        if ((who = begin_ride(self)) != NOBODY) { SET_STEP(self, who); car_ends(); break; }
        if (race) steer_by_pad();
        car_physics();
        roll_car();
        tilt_car();
        who_gets_in();
        read_track();
        seat_riders();
        jump_with_kong(self);
        make_sparks();
        car_ends();
        break;
    case 5:                                     /* the driver was lost in the air */
        if (!negative(OBJ_YSPEED(self)) || OBJ_YSPEED(self) >= 0xFC00) { cpu.c = negative(OBJ_YSPEED(self)); OBJ_YSPEED(self) = 0xFC00; }
        SET_STEP(self, 3);
        /* fall through */
    case 3:                                     /* in the air */
        if (begin_ride(self) != NOBODY) { SET_STEP(self, 4); car_ends(); break; }
        car_physics_jump();
        if (roll_car()) {
            OBJ_STEP(self)--;
            ASSUME(is_object(DRIVER(self)));
            OBJ_ANIM_FLAGS(DRIVER(self)) = 0;
            play_sound(0x0664);
        }
        tilt_car();
        read_track();
        seat_riders();
        make_sparks();
        car_ends();
        break;
    case 4:                                     /* somebody has to get in again */
        watch_kong(self, cpu.c);
        tilt_car();
        who = who_gets_in();
        if (who != NOBODY) SET_STEP(self, who == DRIVER_GETS_IN ? 5 : 3);
        seat_riders();
        car_ends();
        break;
    NOT_A_STEP;
    }
}

/* $BECF73. While things are frozen it only runs on after a push, or as long as it is left of the place where the Kong got in */
static void car(void)
{
    u16 self = this_object();
    if ((FreezeFlags & FREEZE_THINGS) && !((CAR_FLAGS(self) & CAR_PUSHED) && (PUSH_TIME(self) >= 0x0100 || OBJ_X(self) < BOARD_X(self)))) return;
    int state = begin_type();
    cpu.c = 0;                                  /* from the index of the step: no_jump() counts with it */
    switch (state) {
    case CAR_WAITS_FOR_START: car_begins(self); break;
    case CAR_CAN_BE_LEFT:     car_can_be_left(self); break;
    case CAR_OF_RACE:         car_jumping(self, true); break;
    case CAR_FOR_TWO:         car_jumping(self, false); break;
    case CAR_OF_OPPONENT:     opponent_drives(step_of(self)); break;
    case CAR_STANDS_STILL:    break;
    NOT_A_STATE;
    }
}
NATIVE(0xBECF73, car, OBJ, 0) { CAN_ROLL; CAN_BE_TOUCHED; car(); }
