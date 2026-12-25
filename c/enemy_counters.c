/* The counters on the screen (bananas, lives, coins, letters, place and time of a race), the way of a collected thing to its counter, and the bubbles in water: $BEC5BC-$BECB9F.
 * docs/enemy.md "Counters" */
#include "enemy.h"

#define GOAL_X(o)        OBJ_XSPEED(o)          /* a thing on its way: where to, in 1/256 pixel of the screen */
#define GOAL_Y(o)        OBJ_YSPEED(o)
#define PlayerBusy       0x2000                 /* bit of GameFlags: a life is being lost */

/* ---- on the way to the counter -------------------------------------------------------------------------------- */
static u16 clamped_to_screen(u16 place, u16 camera)
{
    if (place < camera) return 0;
    u16 at = place - camera;
    return at < 0x100 ? at : 0xFF;
}
/* $BEC5BC: from now on its place is one on the screen. goal: low byte x, high byte y */
void fly_to_counter(u16 goal)
{
    u16 self = CurObject;
    GOAL_Y(self) = goal & 0xFF00;
    GOAL_X(self) = goal << 8;
    OBJ_VISIBLE(self) = 0x8000;
    OBJ_X(self) = clamped_to_screen(OBJ_X(self), CameraX);
    OBJ_Y(self) = clamped_to_screen(OBJ_Y(self), CameraY);
}
NATIVE(0xBEC5BC, fly_to_counter, RTL, A | X) { this_object(); fly_to_counter(cpu.a); cpu.x = CurObject; cpu.a = OBJ_Y(cpu.x); }

/* $BEC61B: an eighth of the way that is left, at least half a pixel */
static u16 part_of_way(u16 goal, u16 place)
{
    bool back = goal < place;
    u16 length = back ? place - goal : goal - place;
    if (length >= 0x100) { length >>= 3; if (length < 0x80) length = 0x80; }
    return back ? negate(length) : length;
}
/* $BEC5FA: true = it is there */
bool fly_on(void)
{
    u16 self = this_object();
    u16 x = part_of_way(GOAL_X(self), OBJ_X_FINE(self));
    OBJ_X_FINE(self) += x;
    u16 y = part_of_way(GOAL_Y(self), OBJ_Y_FINE(self));
    OBJ_Y_FINE(self) += y;
    return x == 0 && y == 0;
}
NATIVE(0xBEC5FA, fly_on, RTL, X | N) { cpu.n = fly_on(); cpu.x = CurObject; }

/* ---- lives and bananas -------------------------------------------------------------------------------------------- */
enum { SHOW_TIME = 120 /* frames */ };
/* $BEC63E: so many of the lives on their way have arrived */
void lives_arrive(u8 number) { LivesComing -= number; }
NATIVE(0xBEC63E, lives_arrive, RTL, 0) { lives_arrive(cpu.a); }

/* $BEC659: lives that count at once; $BEC64C: lives that still fly to the counter, which counts them only when they arrive */
static void add_lives(u16 number)
{
    Lives += number;
    if (LivesTime == 0) LivesPicture = 0;
    LivesTime = SHOW_TIME;
}
void add_flying_lives(u16 number) { LivesComing += number; add_lives(number); }
NATIVE(0xBEC659, add_lives, RTL, X)        { add_lives(cpu.a); }
NATIVE(0xBEC64C, add_flying_lives, RTL, X) { add_flying_lives(cpu.a); }

/* $BEC678; $BEC66F: only once until the Kongs are back */
static void take_life(void) { Lives--; LivesTime = SHOW_TIME; LivesToTake++; }
static void lose_life(void)
{
    bool lost_already = GameFlags & PlayerBusy;
    GameFlags |= PlayerBusy;
    if (!lost_already) take_life();
}
NATIVE(0xBEC678, take_life, RTL, 0) { take_life(); }
NATIVE(0xBEC66F, lose_life, RTL, 0) { lose_life(); }

/* $BEC689 */
static void show_bananas(void) { if (BananasTime <= SHOW_TIME) BananasTime = SHOW_TIME; }
NATIVE(0xBEC689, show_bananas, RTL, 0) { show_bananas(); }

/* ---- sprites -------------------------------------------------------------------------------------------------------------- */
/* directly into the OAM buffer; $32 = y in the high byte, $5E = attributes of the digits, $60 of the Kong's picture */
#define DigitY           Tmp32
#define DigitAttr        Scratch5E
#define PictureAttr      Scratch60
enum { TILE_DIGITS = 0x1CC /* upper halves; 10 further the lower ones */, FRONT = 0x3000 };

/* the buffer begins at $0200 in each frame, and the counters are the first in it */
static u16 next_sprite(void) { ASSUME(OamPos >= 0x0200 && OamPos < 0x0420); return OamPos; }

/* the two high bits of a sprite (4 sprites per byte from $0400 on): $BEC96A size, $BEC995 x bit 8 */
static void set_high_bit(u16 sprite, u8 bit) { W8(0x0400 + (sprite >> 4 & 0x1F)) |= bit << (sprite >> 1 & 6); }
static void make_large(u16 sprite)     { set_high_bit(sprite, 2); }
static void put_left_or_right(u16 sprite) { set_high_bit(sprite, 1); }
NATIVE(0xBEC96A, make_large, RTS, Y)        { make_large(cpu.y); }
NATIVE(0xBEC995, put_left_or_right, RTS, Y) { put_left_or_right(cpu.y); }

/* $BEC81F: a digit of two small sprites; gives the x of the next one */
static u16 draw_digit(u16 digit, u16 x)
{
    ASSUME(digit < 16);                         /* from decimal numbers and from the divider with 10 */
    u16 sprite = next_sprite(), tile = (digit + TILE_DIGITS) | DigitAttr;
    ASSUME(tile <= 0xFFF5);                     /* attributes are $3000 and a palette */
    W16(sprite + 2) = tile;
    W16(sprite + 6) = tile + 10;
    W16(sprite) = x | DigitY;
    W16(sprite + 4) = (x | DigitY) + 0x0800;
    OamPos = sprite + 8;
    return x + 8;
}
NATIVE(0xBEC81F, draw_digit, RTS, X) { cpu.x = draw_digit(cpu.a, cpu.x); }

/* a whole picture; x, y in 1/16 pixel */
static void draw_picture(u16 object, u16 x, u16 y)
{
    next_sprite();
    ASSUME(W16(0x1730) < 0x0200);               /* the queue of uploads: at the end of the list a wild index would reach the registers of the DMA */
    ASSUME(OBJ_FRAME(object) < 4 * 3456 && OBJ_FRAME(object) % 4 == 0);  /* one of the pictures in the table $BC8000 */
    cpu.y = object; cpu.x = x; cpu.a = y;
    call(0xB59CAE);
}

/* ---- one counter after the other --------------------------------------------------------------------------------------------- */
/* $BEC6D6: the place in the race, 1 to 10 */
static void draw_race_place(void)
{
    if (RacePlace == 0 || negative(RacePlace) || high_byte(RacePlace) == 0) return;
    u16 place = high_byte(RacePlace);
    DigitY = 0x3000;
    if (place < 10) draw_digit(place, 0x7D);
    else draw_digit(0, draw_digit(1, 0x78));
}
NATIVE(0xBEC6D6, draw_race_place, RTS, 0) { draw_race_place(); }

/* $BEC702: two objects, tens and ones; the first has the other's address in OBJ_4A */
static void draw_timer_digit(u16 digit) { draw_picture(digit, OBJ_X(digit), OBJ_Y(digit)); }
static void draw_timer(void)
{
    if (!TimerShown) return;
    ASSUME(is_object(TimerShown) && is_object(OBJ_4A(TimerShown)));
    draw_timer_digit(TimerShown);
    draw_timer_digit(OBJ_4A(TimerShown));
}
NATIVE(0xBEC702, draw_timer, RTS, 0) { draw_timer(); }

/* $BEC7B9: digits of the lives. They come in from above: LivesHeight in 1/16 pixel, $200 = all the way in */
static void draw_lives_number(void)
{
    if (negative(LivesShown)) return;
    reg16(0x4204, LivesShown < 99 ? LivesShown : 99);
    reg8(0x4206, 10);
    DigitY = ((LivesHeight << 4) + 0xF000) & 0xFF00;
    u16 tens = regr16(0x4214), x = 0xE4;
    if (tens) x = draw_digit(tens, 0xDF);
    draw_digit(regr16(0x4216), x);
}
NATIVE(0xBEC7B9, draw_lives_number, RTS, 0) { draw_lives_number(); }

/* $BEC7FB: the Kong's picture, with an object of its own in front of the list */
enum { LIVES_FRAME = 0x20A8 };
static void draw_lives_picture(u16 attr, u16 x, u16 y)
{
    ASSUME(LivesFrame == LIVES_FRAME);          /* the one caller sets it; a wild number sends anything to VRAM, even the stack */
    OBJ_ATTR(COUNTER_OBJECT) = attr | 0x01C0;
    OBJ_FRAME_SHOWN(COUNTER_OBJECT) = LivesPicture;
    OBJ_FRAME(COUNTER_OBJECT) = LivesFrame;
    OBJ_VISIBLE(COUNTER_OBJECT) = 0;
    draw_picture(COUNTER_OBJECT, x, y);
    LivesPicture = W16(COUNTER_OBJECT + 0x18);              /* the picture that was sent to VRAM */
}
NATIVE(0xBEC7FB, draw_lives_picture, RTS, 0) { draw_lives_picture(cpu.a, cpu.x, cpu.y); }

/* $BEC719. The number shown follows the real one every 16th frame. A life that was lost is taken off when the counter has been there for 30 frames */
static void draw_lives(void)
{
    if (LivesTime == 0) return;
    if (LivesTime == 1) {                       /* goes out */
        if (LivesHeight < 0x30) LivesHeight = LivesTime = 0;
        else LivesHeight -= 0x30;
    } else if (LivesHeight < 0x0200) LivesHeight += 0x30;
    else LivesTime--;
    LivesFrame = LIVES_FRAME;
    draw_lives_picture(PictureAttr, 0x1D40, LivesHeight + 0x1000);
    if (!(FrameCounter & 0x0F)) {
        u16 coming = Tmp32 = LivesComing, to_take = Tmp34 = LivesToTake;
        u16 arrived = to_take - coming + Lives;
        if (arrived > LivesShown) {
            LivesShown++;
            LivesTime = 60;
            play_sound(0x0538);
        } else if (to_take) {
            draw_lives_number();
            if (LivesTime >= 90) return;
            LivesToTake--;
            LivesShown--;
            play_sound(0x052B);
            LivesHeight = 0;
            LivesTime = 90;
            return;
        }
    }
    draw_lives_number();
}
NATIVE(0xBEC719, draw_lives, RTS, 0) { draw_lives(); }

/* decimal numbers of four digits */
static bool is_decimal(u16 v) { return (v & 0xF) < 10 && (v >> 4 & 0xF) < 10 && (v >> 8 & 0xF) < 10 && v >> 12 < 10; }
u16 decimal_add(u16 a, u16 b)
{
    ASSUME(is_decimal(a) && is_decimal(b));
    u16 sum = 0, carry = 0;
    for (int at = 0; at < 16; at += 4) {
        u16 digit = (a >> at & 0xF) + (b >> at & 0xF) + carry;
        carry = digit > 9;
        sum |= (carry ? digit - 10 : digit) << at;
    }
    return sum;
}
enum { MINUS_ONE = 0x9999, MINUS_HUNDRED = 0x9900 };        /* decimal */

/* $BEC84B. The number shown follows the real one: up in each frame, down every fourth. A hundred is a life */
static void draw_bananas(void)
{
    if (BananasToAdd != BananasShown) {
        bool more = BananasToAdd > BananasShown;
        if (!negative(BananasTime)) BananasTime = 60;
        if (!more) { if (!(FrameCounter & 3)) BananasShown = decimal_add(BananasShown, MINUS_ONE); }
        else if (BananasShown < 0x99) BananasShown = decimal_add(BananasShown, 1);
        else {
            Bananas = decimal_add(Bananas, MINUS_HUNDRED);
            BananasToAdd = decimal_add(BananasToAdd, MINUS_HUNDRED);
            BananasShown = 0;
            add_lives(1);
        }
    } else if (BananasTime == 0) return;
    BananasTime--;
    u16 sprite = next_sprite();
    W16(sprite) = 0x0808;
    W16(sprite + 2) = ((FrameCounter & 0x1C) / 2 + BananaTile) | FRONT;       /* a turning banana, 8 pictures */
    make_large(sprite);
    OamPos = sprite + 4;
    u16 x = 0x18;
    DigitY = 0x0800;
    if (BananasShown >> 8 & 0xF) x = draw_digit(BananasShown >> 8 & 0xF, x);
    if (BananasShown & 0x0FF0) x = draw_digit(BananasShown >> 4 & 0xF, x);
    draw_digit(BananasShown & 0xF, x);
}
NATIVE(0xBEC84B, draw_bananas, RTS, 0) { draw_bananas(); }

/* $BEC8F8: the four letters; the object that shows them has x, y of each in OBJ_42-OBJ_49, 0 = not found */
static void draw_letters(void)
{
    u16 object = other_object(LettersShown);
    if (!object || negative(OBJ_ATTR(object))) return;
    Tmp32 = OBJ_ATTR(object);
    for (int letter = 0; letter < 4; letter++, Tmp32 += 2) {
        u16 place = object + 0x42 + 2 * letter;
        if (!W16(place)) continue;
        u16 sprite = next_sprite();
        W8(sprite) = W8(place) - 8;
        W8(sprite + 1) = W8(place + 1) - 16;
        W16(sprite + 2) = Tmp32;
        make_large(sprite);
        OamPos = sprite + 4;
    }
}
NATIVE(0xBEC8F8, draw_letters, RTS, 0) { draw_letters(); }

/* $BEC93A: a number of coins beside the coin that was found: OBJ_44 place, OBJ_46 one digit in each byte */
static void draw_coins(void)
{
    u16 coin = other_object(CoinShown);
    if (!coin) return;
    u16 x = low_byte(OBJ_44(coin)), number = OBJ_46(coin);
    DigitY = OBJ_44(coin) & 0xFF00;
    if (number >= 0x0100) draw_digit(low_byte(number), draw_digit(high_byte(number), x));
    else draw_digit(number, x + 4);
}
NATIVE(0xBEC93A, draw_coins, RTS, 0) { draw_coins(); }

/* $BEC695: all of them. Every 16 frames the order of the last three changes, so that a different one is lost where there are too many sprites on a line */
static void draw_counters(void)
{
    cpu.a = 0x6484;
    call(0xBB8A65);                             /* use_palette_far(): X = its number * 2, A = the palette's bits */
    W16(0x0B74 + cpu.x)--;                      /* does not count as a user */
    PictureAttr = (cpu.a & ATTR_PALETTE) | FRONT;
    DigitAttr = (BananaTile & ATTR_PALETTE) | FRONT;
    draw_lives();
    draw_bananas();
    draw_race_place();
    if (FrameCounter & 0x10) { draw_coins(); draw_timer(); draw_letters(); }
    else { draw_timer(); draw_letters(); draw_coins(); }
}
NATIVE(0xBEC695, draw_counters, RTL, 0) { draw_counters(); }

/* ---- bubbles in water --------------------------------------------------------------------------------------------------------------- */
/* eight of them; $7F9600: five lists of 8 words. Places in 1/4 pixel */
#define BUBBLE_TILE(i)   W16(0x19600 + 2 * (i)) /* attributes and tile, 0 = none */
#define BUBBLE_X(i)      W16(0x19610 + 2 * (i))
#define BUBBLE_Y(i)      W16(0x19620 + 2 * (i))
#define BUBBLE_DRIFT(i)  W16(0x19630 + 2 * (i)) /* see drift() */
#define BUBBLE_SPEED(i)  W16(0x19640 + 2 * (i)) /* upwards */
enum { BUBBLES = 8 };

static u16 signed_byte(u16 v) { return v & 0x80 ? v | 0xFF00 : v & 0xFF; }     /* $BECAAA */
NATIVE(0xBECAAA, signed_byte, RTS, A | X | Y | Z) { cpu.a = signed_byte(cpu.a); cpu.z = cpu.a == 0; }

/* a bubble goes to the left and right in a pattern: BUBBLE_DRIFT low byte = frames left of this part, high byte = its place in the list $BECA9F (step, frames), 0 = none.
 * With bit 15 the low byte is a push to the side, which gets weaker (nothing was found that sets it: a new bubble begins with 0) */
static void drift(int i, u16 y)
{
    if (negative(BUBBLE_DRIFT(i))) {
        u16 push = signed_byte(BUBBLE_DRIFT(i));
        if (push) {
            BUBBLE_X(i) += push;
            BUBBLE_DRIFT(i) += negative(push) ? 1 : -1;
            return;
        }
        BUBBLE_DRIFT(i) = 0;
    }
    if (BUBBLE_DRIFT(i) == 0) {
        if (!(y & 7)) BUBBLE_DRIFT(i) = 0x0100;
        return;
    }
    u8 frames = BUBBLE_DRIFT(i) - 1, part = high_byte(BUBBLE_DRIFT(i));
    if (frames & 0x80) {
        part += 2;
        frames = rom8(0xBECAA0 + part);
        if (frames == 0) part = 0;
    }
    BUBBLE_DRIFT(i) = part << 8 | frames;
    BUBBLE_X(i) += signed_byte(rom8(0xBECA9F + part));
}
/* $BEC9E7: gone at the surface, 16 pixels above the picture, 32 beside it */
static void move_bubble(int i)
{
    if (!BUBBLE_TILE(i)) return;
    BUBBLE_Y(i) -= BUBBLE_SPEED(i);
    u16 y = (BUBBLE_Y(i) >> 2) - CameraY + 0x10, x = BUBBLE_X(i) >> 2;
    bool beside = x < CameraX ? CameraX - x > 0x20 : x - CameraX >= 0x0120;
    if (BUBBLE_Y(i) >> 2 < WaterY || y >= 0x0100 || beside) { BUBBLE_TILE(i) = 0; return; }
    drift(i, y);
}
NATIVE(0xBEC9E7, move_bubble, RTS, X) { ASSUME(cpu.x < 16 && !(cpu.x & 1)); move_bubble(cpu.x / 2); }

/* $BECB1F */
static void set_bubble(int i, u16 kind, u16 how)
{
    BUBBLE_TILE(i) = (kind + CounterColors) | FRONT;
    BUBBLE_SPEED(i) = kind + 6;
    BUBBLE_DRIFT(i) = how;
}
NATIVE(0xBECB1F, set_bubble, RTS, X) { ASSUME(cpu.x < 16 && !(cpu.x & 1)); set_bubble(cpu.x / 2, cpu.a, cpu.y); }

/* $BECB3A: the first free place from `i` on. If the first seven are taken the last one is, free or not */
static int free_bubble(int i)
{
    for (; i < BUBBLES - 1; i++) if (!BUBBLE_TILE(i)) return i;
    return i;
}
/* $BECAB7: every fourth frame one, from below; the lower the surface is in the picture, the fewer there can be */
static void new_bubble(void)
{
    if (FrameCounter & 3) return;
    int i = 0;
    if (WaterY >= CameraY) {
        u16 surface = WaterY - CameraY;
        if (surface >= 0x0100) return;
        i = surface >> 5;
    }
    bool last_was_taken = i == BUBBLES - 1 && BUBBLE_TILE(i);
    i = free_bubble(i);
    if (last_was_taken) return;
    call(0x808E4F);                             /* next_random_far() */
    u16 random = cpu.a;
    Tmp32 = random & 0x01FF;
    BUBBLE_X(i) = ((Tmp32 * 3 >> 2) - 0x20 + CameraX) << 2;
    BUBBLE_Y(i) = (0xF0 + CameraY) << 2;
    u16 kind = random >> 8 & 7;
    if (kind >= 6) kind = FrameCounter >> 2 & 3;
    set_bubble(i, kind, 0);
}
NATIVE(0xBECAB7, new_bubble, RTS, 0) { new_bubble(); }

/* $BEC9D4 */
static void move_bubbles(void)
{
    cpu.db = 0xBE;
    new_bubble();
    for (int i = 0; i < BUBBLES; i++) move_bubble(i);
}
NATIVE(0xBEC9D4, move_bubbles, RTS, 0) { move_bubbles(); }

/* $BECB48 */
static void draw_bubbles(void)
{
    enum { END_OF_SPRITES = 0x0400 };
    cpu.db = 0xBE;
    u16 sprite = OamPos;
    for (int i = 0; i < BUBBLES && sprite < END_OF_SPRITES; i++) {
        if (!BUBBLE_TILE(i)) continue;
        W16(sprite + 1) = (BUBBLE_Y(i) >> 2) - CameraY;
        W16(sprite + 2) = BUBBLE_TILE(i);
        u16 x = (BUBBLE_X(i) >> 2) - CameraX;
        W8(sprite) = x;
        if (high_byte(x)) put_left_or_right(sprite);
        sprite += 4;
    }
    OamPos = sprite;
}
NATIVE(0xBECB48, draw_bubbles, RTS, 0) { draw_bubbles(); }

/* $BEC9C0: they stand still while this level's water is frozen */
static void bubbles(void)
{
    if (!ColdTime || StageFrameProgram != 0x19) move_bubbles();
    draw_bubbles();
}
NATIVE(0xBEC9C0, bubbles, RTL, 0) { bubbles(); }
