/* Coins and the four letters: $BEB800-$BEBD8D. docs/enemy.md "Coins", "Letters" */
#include "enemy.h"

/* ---- $15C: a coin -------------------------------------------------------------------------------------------- */
#define AMOUNT(o)        OBJ_42(o)              /* what it is worth; then what is still to be counted */
#define NUMBER_PLACE(o)  OBJ_44(o)              /* of the number beside it: low byte x, high byte y */
#define NUMBER_Y(o)      W8((o) + 0x45)
#define NUMBER(o)        OBJ_46(o)              /* one digit in each byte, decimal */
#define NUMBER_STOP(o)   OBJ_48(o)              /* where the number stops */
#define GOAL(o)          ((OBJ_4A(o) & 0xFF) | (W16((o) + 0x4F) & 0xFF00))      /* of the coin: x, y; fly_to_counter() */
#define COUNTER(o)       OBJ_4C(o)              /* address of the counter: KremCoins or others */
#define SOUND(o)         OBJ_4E(o)
#define GONE_Y(o)        W8((o) + 0x51)         /* at this y it has left the picture */
#define STAY_TIME(o)     OBJ_PARAMETER(o)       /* frames */
enum { MAX_KREM_COINS = 76, MAX_OTHERS = 100 /* the counter ends one below */ };
enum { COIN_LIES = 0, COIN_FLIES = 1, COIN_LEAVES = 2, COIN_IN_BONUS = 3, COIN_BONUS_WAITS = 4, COIN_BONUS_FLIES = 5, COIN_BONUS_LEAVES = 6, COIN_BONUS_AGAIN = 7, COIN_HIDDEN_BEGINS = 8,
       COIN_STAYS = 9, COIN_OF_SECRET = 10, COIN_OF_SECRET_LIES = 11 };
enum { ANIM_BONUS_COIN = 0x1C3, ANIM_WON_COIN = 0x1C4, ANIM_WON_BONUS_COIN = 0x1C5 /* grey: this one was found before (probably) */ };
enum { SPAWN_APPEARS = 0xCE };

/* $BEB87C */
static void coin_collected(u16 self)
{
    u16 counter = COUNTER(self), limit = MAX_OTHERS;
    ASSUME(counter < 0x1FFF);                   /* $08CA, $08CC or $08CE in all scripts; the original reaches it through bank $BE */
    if (counter == 0x08CC) limit = MAX_KREM_COINS;
    else if (counter > 0x08CC) call(0xBB8147);                      /* set_this_coin_found() */
    Tmp32 = limit;
    u16 before = W16(counter);
    reg16(0x4204, before);
    u32 sum = (u32)before + AMOUNT(self);
    if ((u16)sum >= limit) { AMOUNT(self) = limit - 1 - before; sum = limit - 1; }
    W16(counter) = sum;
    reg8(0x4206, 10);
    fly_to_counter(GOAL(self));
    NUMBER(self) = regr8(0x4214) << 8;                              /* first the old number is shown; fly() counts up */
    NUMBER(self) |= regr8(0x4216);
    NUMBER_PLACE(self) = low_byte(NUMBER_STOP(self)) | 0xF000;
    OBJ_STATE(self)++;
    play_sound(SOUND(self));
}

/* $BEB8EF: it flies to the counter, its number comes in from above; then the number counts up */
static void coin_flies(u16 self)
{
    run_animation();
    if (!CoinShown) CoinShown = self;
    u16 place = NUMBER_PLACE(self) + 0x0200;
    if (!negative(place) && place >= NUMBER_STOP(self)) place = NUMBER_STOP(self);
    NUMBER_PLACE(self) = place;
    if (!fly_on()) return;
    CoinShown = self;
    if (NUMBER_PLACE(self) != NUMBER_STOP(self) || (FrameCounter & 7)) return;
    AMOUNT(self)--;
    if (negative(AMOUNT(self))) { OBJ_STATE(self)++; return; }
    if (AMOUNT(self)) play_sound(SOUND(self));
    if (NUMBER(self) == 0x0909) OBJ_STATE(self)++;
    else NUMBER(self) = decimal_add(NUMBER(self), 0x0091) & 0x0F0F;  /* +1, with the carry through the empty digit between */
}

static void coin_goes(u16 self) { if (CoinShown == self) CoinShown = 0; remove_object(); }
/* $BEB94D: after some time both leave upwards; at once if another coin has taken its place */
static void coin_leaves(u16 self)
{
    if (negative(--STAY_TIME(self))) {
        OBJ_Y(self) -= 2;
        NUMBER_Y(self) -= 2;
        if ((NUMBER_Y(self) & 0x80) && NUMBER_Y(self) <= 0xF0) {
            NUMBER_Y(self) = 0xF0;              /* above the picture */
            if (GONE_Y(self) == low_byte(OBJ_Y(self))) { coin_goes(self); return; }
        }
    }
    if (CoinShown != self) remove_object();
    else run_animation();
}

static void announce(void) { play_sound(0x0621); play_sound(0x0522); play_sound(0x0735); }
static void appear(u16 self) { spawn(SPAWN_APPEARS); OBJ_STATE(self)++; }
static void change_palette_number(u16 self, u16 number) { cpu.x = self; cpu.a = number; call(0xBB8C44); }

/* $BEB992: the coin at the end of a bonus room */
static void coin_in_bonus(u16 self)
{
    if (W8(0x052D) == 3) announce();
    if (call_carry(0xBB8114)) {                 /* this_bonus_is_done(): it was won before */
        start_animation(OBJ_ANIMATION(self) == ANIM_BONUS_COIN ? ANIM_WON_BONUS_COIN : ANIM_WON_COIN);
        change_palette_number(self, 3);
    }
    appear(self);
}
static void coin_bonus_waits(u16 self)
{
    run_animation();
    if (!picture_is_touched()) return;
    if (OtherObject == OtherKong || kong_can(0x0200)) return;       /* only the active one, and not while ... (probably: is away) */
    call(0xBB8125);                             /* set_this_bonus_done() */
    call(0xBB819F);                             /* count_completion() */
    GameFlags2 |= 2;
    if (OBJ_ANIMATION(self) == ANIM_WON_COIN || OBJ_ANIMATION(self) == ANIM_WON_BONUS_COIN) OBJ_STATE(self) = COIN_BONUS_AGAIN;
    else coin_collected(self);
}
/* $BEBA2C. A bug: X is not the object here but the address of the table entry ($B85F), so the original tests a word of its own code in place of STAY_TIME */
static void coin_bonus_leaves(u16 self)
{
    if (negative(rom16(0x80B85F + 0x5C))) GameFlags2 |= 2;
    coin_leaves(self);
}

/* $BEBA3C */
static void coin_hidden_begins(u16 self)
{
    if (!call_carry(0xBB8135)) { OBJ_STATE(self) = COIN_LIES; return; }     /* this_coin_is_found() */
    start_animation(ANIM_WON_BONUS_COIN);
    OBJ_STATE(self)++;
}
/* $BEBA7D: taking it begins the hidden task: secret_watcher() then gives the reward (probably) */
static void coin_of_secret(u16 self)
{
    run_animation();
    if (!picture_is_touched()) return;
    Secret = 0x4B;
    OBJ_STATE(self) = COIN_LIES;
    coin_collected(self);
}

static void coin(void)
{
    u16 self = this_object();
    switch (begin_type()) {
    case COIN_LIES:
        run_animation();
        if (picture_is_touched()) coin_collected(self); else leave_if_away();
        break;
    case COIN_FLIES: case COIN_BONUS_FLIES: coin_flies(self); break;
    case COIN_LEAVES:         coin_leaves(self); break;
    case COIN_IN_BONUS:       coin_in_bonus(self); break;
    case COIN_BONUS_WAITS:    coin_bonus_waits(self); break;
    case COIN_BONUS_LEAVES:   coin_bonus_leaves(self); break;
    case COIN_BONUS_AGAIN:    break;
    case COIN_HIDDEN_BEGINS:  coin_hidden_begins(self); break;
    case COIN_STAYS:          leave_if_away(); break;
    case COIN_OF_SECRET:      announce(); appear(self); break;
    case COIN_OF_SECRET_LIES: coin_of_secret(self); break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEB850, coin, OBJ, 0) { coin(); }

/* ---- $174: one of the four letters -------------------------------------------------------------------------------- */
#define LETTER_PLACE(o, i)  W16((o) + 0x42 + 2 * (i))       /* on the screen: low byte x, high byte y; 0 = not found. draw_letters() shows them */
#define OWN_OFFSET(o)    OBJ_4A(o)              /* of its LETTER_PLACE; the last flight uses this field, too */
#define OWN_BIT(o)       OBJ_4C(o)
#define LETTERS_STOP(o)  W8((o) + 0x50)
#define LETTERS_GONE(o)  W8((o) + 0x51)
#define NOT_ALL(o)       OBJ_MOVEMENT(o)        /* it has no movement program: 0 = all four are found */
enum { LETTER_LIES, LETTER_TURNS, LETTER_TO_VRAM, LETTER_STOPS, LETTER_LEAVES, LETTERS_BECOME_LIFE, LETTERS_GONE_IN };

/* $BEBD5C: asks for tiles in the next vblank; false = the queue is full */
static bool queue_upload(u16 vram, u16 size_and_bank, u16 source)
{
    Tmp32 = size_and_bank;                      /* high byte: size / $20 ... */
    u16 at = W16(0x1730);
    if (at >= W16(0x0078)) return false;
    ASSUME(at < 0x0200);
    W16(0x1734 + at) = vram;
    W16(0x1736 + at) = source;
    W16(0x1738 + at) = low_byte(size_and_bank) | 0x8000;
    W16(0x1732 + at) = (size_and_bank & 0xFF00) >> 3;
    W16(0x1730) = at + 8;
    W16(0x1740 + at) = 0;                       /* the end: the next one has no bank */
    return true;
}
NATIVE(0xBEBD5C, queue_upload, RTS, C) { cpu.c = !queue_upload(cpu.a, cpu.x, cpu.y); }

/* where the values of a letter's last flight are: four fields of the object for each, from a table */
static void find_flight(u16 letter)             /* $BEBD0F: place, x, y (1/256 pixel), goal */
{
    for (int i = 0; i < 4; i++) W16(0x0032 + 2 * i) = CurObject + rom8(0xBEBD4C + 4 * letter + i);
}
#define FLIGHT_PLACE     W16(Tmp32)
#define FLIGHT_X         W16(Tmp34)
#define FLIGHT_Y         W16(W16(0x0036))
#define FLIGHT_GOAL      W16(W16(0x0038))
static void start_flight(u16 letter, u16 goal)
{
    find_flight(letter);
    FLIGHT_X = FLIGHT_PLACE << 8;
    FLIGHT_Y = FLIGHT_PLACE & 0xFF00;
    FLIGHT_GOAL = goal;
}
/* $BEBD2A: a sixteenth of the way that is left, at least $5E */
static u16 part_of_flight(u16 goal, u16 place)
{
    bool back = goal < place;
    u16 length = back ? place - goal : goal - place;
    if (length >= 0x100) { length >>= 4; if (length < Scratch5E) length = Scratch5E; }
    return back ? negate(length) : length;
}
/* true = it arrives now */
static bool flight(u16 letter)
{
    find_flight(letter);
    if (!FLIGHT_PLACE) return false;
    Scratch5E = 0x0200;
    u16 x = part_of_flight(FLIGHT_GOAL << 8, FLIGHT_X);
    FLIGHT_X += x;
    FLIGHT_PLACE = high_byte(FLIGHT_X);
    Scratch5E = 0x0040;
    u16 y = part_of_flight(FLIGHT_GOAL & 0xFF00, FLIGHT_Y);
    FLIGHT_Y += y;
    FLIGHT_PLACE |= FLIGHT_Y & 0xFF00;
    return x == 0 && y == 0;
}
NATIVE(0xBEBCB2, flight, RTS, N)
{
    ASSUME(cpu.a < 4);
    this_object();
    if (cpu.c) { start_flight(cpu.a, cpu.y); cpu.n = 0; }
    else cpu.n = flight(cpu.a);
}

/* $BEBAAA: a letter that was found before is not there */
static void letter_lies(u16 self)
{
    ASSUME(OWN_OFFSET(self) < 0x50);
    if (OWN_BIT(self) & LettersFound) { remove_object(); return; }
    run_animation();
    if (!picture_is_touched()) { leave_if_away(); return; }
    OBJ_ATTR(self) |= ATTR_PRIORITY;
    fly_to_counter(low_byte(W16(self + OWN_OFFSET(self))) | (W16(self + 0x4F) & 0xFF00));
    OBJ_STATE(self)++;
    LettersFound |= OWN_BIT(self);
    NOT_ALL(self) = (LettersFound + 1) & 0x0F;
    if (!NOT_ALL(self)) add_flying_lives(1);
    play_sound(SOUND(self));
    for (int i = 0; i < 4; i++) if (!(LettersFound >> i & 1)) LETTER_PLACE(self, i) = 0;
}

/* $BEBB2A: its picture is sent to VRAM a second time, in one piece, and from now on the counters draw it with the others */
static bool letters_to_vram(u16 self)
{
    fly_on();
    u16 vram = (OBJ_ATTR(self) & 0x01FF) << 4;
    if (!queue_upload(vram, 0x08C0, 0x2401)) return false;
    if (!queue_upload(vram + 0x0100, 0x08C0, 0x2501)) { W16(0x1730) -= 8; return false; }
    LettersShown = self;
    OBJ_VISIBLE(self) = HIDDEN;
    OBJ_STATE(self)++;
    return true;
}

/* moves the letters found by 2 pixels up or down, until they are at y; $5E = how many still move */
static void move_letters(u16 self, u8 y, int step)
{
    Scratch5E = 0;
    for (int i = 0; i < 4; i++) {
        u16 place = self + 0x42 + 2 * i;
        if (W8(place) && W8(place + 1) != y) { W8(place + 1) += step; W8(0x005E)++; }
    }
}
/* $BEBB6E */
static void letters_stop(u16 self)
{
    Scratch60 = W16(self + 0x50);
    move_letters(self, LETTERS_STOP(self), 2);
    if (!fly_on()) Scratch5E++;
    ASSUME(OWN_OFFSET(self) < 0x50);
    W16(self + OWN_OFFSET(self)) = low_byte(OBJ_Y(self)) << 8 | low_byte(OBJ_X(self));
    if (Scratch5E) return;
    OBJ_STATE(self)++;
    if (NOT_ALL(self)) return;
    OBJ_STATE(self)++;                          /* all four: they fly to the counter of the lives */
    STAY_TIME(self) = 0;
    for (int i = 3; i >= 0; i--) start_flight(i, 0x20E8);
}
static void letters_go(u16 self) { if (LettersShown == self) LettersShown = 0; }
/* $BEBBCA */
static void letters_leave(u16 self)
{
    if (!negative(--STAY_TIME(self))) return;
    Scratch60 = W16(self + 0x51);
    move_letters(self, LETTERS_GONE(self), -2);
    if (Scratch5E) return;
    letters_go(self);
    remove_object();
}
/* $BEBC07: they blink, then start one after the other, 28 frames apart, each with its own note */
static void letters_become_life(u16 self)
{
    static const struct { u16 time, sound; } start[4] = { { 0x2F, 0x0727 }, { 0x4B, 0x0628 }, { 0x67, 0x0529 }, { 0x83, 0x042A } };
    LivesTime = 120;
    u16 time = ++STAY_TIME(self);
    if (time < start[0].time) { set_bits(self + 0x12, ATTR_FLIP_Y, time & 8 ? 0 : ATTR_FLIP_Y); return; }       /* draw_letters() shows none with that bit */
    int letter = 3;
    while (time < start[letter].time) letter--;
    if (time == start[letter].time) play_sound(start[letter].sound);
    for (; letter >= 0; letter--) {
        if (!flight(letter)) continue;
        if (letter == 3) OBJ_STATE(self)++;     /* the last one */
        FLIGHT_PLACE = 0;
        return;
    }
}

static void letter(void)
{
    u16 self = this_object();
    switch (begin_type()) {
    case LETTER_LIES:     letter_lies(self); break;
    case LETTER_TURNS:    run_animation(); fly_on(); break;                 /* the animation goes on to the next state (probably) */
    case LETTER_TO_VRAM:  if (!letters_to_vram(self)) break;
        /* fall through */
    case LETTER_STOPS:    letters_stop(self); break;
    case LETTER_LEAVES:   letters_leave(self); break;
    case LETTERS_BECOME_LIFE: letters_become_life(self); break;
    case LETTERS_GONE_IN: remove_object(); lives_arrive(1); letters_go(self); break;
    NOT_A_STATE;
    }
}
NATIVE(0xBEBA99, letter, OBJ, 0) { letter(); }
