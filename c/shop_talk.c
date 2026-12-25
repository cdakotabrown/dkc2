/* The talk screens: how one is set up, the first texts, and out again. docs/shop.md
 *
 * Each frame is one routine that $80's frame loop calls ($20 says which one): it sends what the frame before has made, decides, and makes the next picture.
 * The story at the end and the list of ranks are c/shop_story.c, the way back to the map ($B49B63) c/level_talkleave.c. */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"
#include "scene.h"
#include "sound.h"

u16 talk_place(u16 talker) { ASSUME(talker <= KLUBBA && !(talker & 1)); return rom16(0xB4CD51 + talker); }
static u16 b4(u16 at) { return rom16(0xB40000 | at); }

u16 text_list(u16 english, u16 french) { return OtherLanguage ? french : english; }

/* ---- the picture -------------------------------------------------------------------------------------------- */

/* $B4B7CA, at Swanky's: every 8 frames the other lamps are lit: two times 3 colours, from two rows of 5 */
static void blink_lamps(void)
{
    if (FrameCounter & 7) return;
    W16(0x091D) = (u16)(W16(0x091D) + 1) < 3 ? W16(0x091D) + 1 : 0;
    u16 phase = W16(0x091D) * 2;
    reg8(CGADD, 0x46);
    for (int i = 0; i < 6; i++) reg8(CGDATA, rom8(0xB4B816 + phase + i));
    reg8(CGADD, 0x11);
    for (int i = 0; i < 6; i++) reg8(CGDATA, rom8(0xB4B820 + phase + i));
}
NATIVE(0xB4B7CA, blink_lamps, RTS, C) { if (!(FrameCounter & 7)) cpu.c = 0; blink_lamps(); }

/* $B4B82A: nothing moves in the picture */
NATIVE(0xB4B82A, still_picture, RTS, C) { }

/* $B4B82B, at Funky's: the sky goes by, and he and the Kongs go up and down with the balloon they hang on: the object at $0798, whose speeds turn round every
 * 30 and 50 frames. The Kongs and the layer BG1 follow it. */
static void float_in_the_air(void)
{
    reg8(BG2HOFS, FrameCounter);
    reg8(BG2HOFS, 0);
    u16 kept = CurObject, o = W16(0x0798);
    ASSUME(is_object(o));
    CurObject = o;
    u16 x = OBJ_X(o), y = OBJ_Y(o);
    if (--W16(0x0794) == 0) {
        W16(0x0794) = 30;
        OBJ_XTARGET(o) = -OBJ_XTARGET(o);
        if (OBJ_XTARGET(o) & 0x8000) OBJ_X(o) = 0xFF7F;
    }
    if (--W16(0x0796) == 0) {
        W16(0x0796) = 50;
        OBJ_YTARGET(o) = -OBJ_YTARGET(o);
        if (OBJ_YTARGET(o) & 0x8000) OBJ_Y(o) = 4;
    }
    cpu.x = o;
    cpu.a = 4;
    original(0xB8CFD4, RTL);                            /* towards the wanted speed, and one step (area objects) */
    original(0xB8CF7F, RTL);
    y -= OBJ_Y(o);
    OBJ_Y(OtherKong) += y;
    OBJ_Y(ActiveKong) += y;
    W16(0x0666) = x - OBJ_X(o);
    cpu.c = OBJ_X(o) + W16(0x079A) > 0xFFFF;            /* a sum that nobody uses any more */
    reg8(BG1VOFS, OBJ_Y(o));
    reg8(BG1VOFS, OBJ_Y(o) >> 8);
    CurObject = kept;
}
NATIVE(0xB4B82B, float_in_the_air, RTS, C) { active_kong(); other_kong(); float_in_the_air(); }

/* $B4996E */
static void move_picture(void)
{
    if (Talker == FUNKY) float_in_the_air();
    else if (Talker == SWANKY) blink_lamps();
}
NATIVE(0xB4996E, move_picture, RTS, C)
{
    ASSUME(Talker <= KLUBBA && !(Talker & 1));
    if (Talker == FUNKY) { active_kong(); other_kong(); }
    if (Talker == SWANKY && !(FrameCounter & 7)) cpu.c = 0;
    move_picture();
}

/* every frame of a talk screen begins with this */
void begin_talk_frame(void)
{
    cpu.db = 0xB4;
    ASSUME(Talker <= KLUBBA && !(Talker & 1));
    send_sprite_tiles();
    upload_next_palette();
    move_picture();
}
/* ... and ends with this */
static void draw_coins_and_objects(u32 at)
{
    draw_price();
    run_objects(at);
}
/* at: the original's `jsl` of the object loop; most frames have this code in them, each its own copy */
void draw_talk_frame(bool sorted, u32 at)
{
    clear_sprites();
    SpriteAt = LAST_SPRITE;
    draw_coins_and_objects(at);
    u8 db = cpu.db;                                     /* the objects leave another data bank behind */
    ASSUME(!sorted || !(cpu.db & 0x40));                /* ... one with WRAM in it: the original sorts through it (an object of type $F8 would leave $F9, all ROM) */
    if (sorted) sort_sprites();
    cpu.db = db;
    draw_talk_sprites();
}
/* $B4A815: the end of the frame of a menu's line */
NATIVE(0xB4A815, draw_talk_frame, RTS, 0) { draw_talk_frame(true, 0xB4A824); }
/* called as the routine $B4A815, by the `jsr` at `at` */
void draw_talk_frame_from(u32 at) { call_near(at); draw_talk_frame(true, 0xB4A824); returned_near(); }

/* ---- the texts one after the other ------------------------------------------------------------------------------ */

/* A text is made in one frame, sent in the next, stays for some time or until a button is pressed, and is out in the next frame. */
enum TextStep next_text_step(void)
{
    if (--TalkWait != 0) return TEXT_WAITS;
    if (!(TextFlags & TEXT_SENT)) return TEXT_IS_NEW;
    if (!(TextFlags & TEXT_STAYS)) return TEXT_IS_IN;
    text_is_changed();
    TalkWait = 1;
    return TEXT_IS_OUT;
}
void text_is_sent(u16 frames)  { TextFlags = (TextFlags | TEXT_SENT) & ~TEXT_STAYS; TalkWait = frames; }
void let_text_stay(u16 frames) { TextFlags = (TextFlags | TEXT_STAYS) & ~TEXT_CHANGED; TalkWait = frames; }

void leave_talk(void)
{
    FrameRoutine = FRAME_LEAVE;
    if (IS_BRIGHT) set_brightness(0x810F);
}
void go_to_menu(void)
{
    FrameRoutine = FRAME_MENU_COMES;
    AfterText = FRAME_MENU;
    MenuStep = 0;
    TextFlags |= MENU_TO_SEND;
}

/* $B49BE0: one of the texts of the list TalkTexts */
void draw_random_text(u16 at, bool carry) { draw_talk(pick_text(TalkTexts, 0x0666, carry), at); }
NATIVE(0xB49BE0, draw_random_text, RTS, 0) { ASSUME(cpu.y <= 0x1000); cpu.db = 0xB4; draw_random_text(cpu.y, cpu.c); }

/* $B49266: the next thing the talker says. Who has not met the Kongs before says who he is; the first byte of that text is not a character: 2 = it goes on with another 6 lines
 * ($0660). In the lost world Cranky tells the story of it once, in as many texts as TalksLeft said at the beginning. */
static void draw_next_talk(bool carry)
{
    if (Talker == CRANKY && MapNumber >= 10 && !(Met & MET_IN_LOST_WORLD)) {
        u16 at = (4 - TalksLeft) * 2;
        draw_talk(rom16(0xF70000 | (u16)(text_list(0x00AE, 0xFCC2) + at)), 0);
        if (TalksLeft == 1) Met |= MET_IN_LOST_WORLD;
        return;
    }
    u16 bit = 1 << Talker / 2;
    W16(0x0654) = bit;
    if (!(Met & bit)) {
        W8(0x08FB) |= bit;
        u16 text = rom16((OtherLanguage ? 0xB4C849 : 0xB4C533) + Talker);
        draw_talk(text + 1, 0);
        MoreText = rom8(0xF70000 | text) >= 2 ? TextFrom : 0;
        return;
    }
    MoreText = 0;
    draw_talk(pick_text(TalkTexts, 0x0654, carry), 0);
}
NATIVE(0xB49266, draw_next_talk, RTS, 0)
{
    ASSUME(Talker <= KLUBBA && !(Talker & 1) && TalksLeft - 1u < 4);
    cpu.db = 0xB4;
    bool story = Talker == CRANKY && MapNumber >= 10 && !(Met & MET_IN_LOST_WORLD);
    draw_next_talk(story ? cpu.c : 0);
}

/* A text is out: the next one, or the menu */
static void talk_goes_on(bool carry)
{
    cpu.db = 0xB4;
    TextFlags &= ~TEXT_SENT;
    send_sprites();
    if (MoreText != 0) {
        push8(0xB4);                                    /* `phk`, for the `plb` behind the loop */
        draw_talk_frame(false, 0xB49482);
        cpu.s += 1;
        cpu.db = 0xB4;
        W16(0x0699) = 0;
        draw_talk(MoreText, 0);
        TextFlags &= ~(TEXT_STAYS | TEXT_SENT | TEXT_CHANGED);
        MoreText = 0;
        TalkWait = 1;
        return;
    }
    if (--TalksLeft != 0) {
        TalkWait = 1;
        TextFlags &= ~(TEXT_STAYS | TEXT_CHANGED);
        TalkTexts = rom16((OtherLanguage ? 0xB4C853 : 0xB4C53D) + Talker);
        draw_next_talk(false);
    } else if (Talker == CRANKY && !(TextFlags & SECOND_TALK)) {        /* he always has something more to say */
        TextFlags |= SECOND_TALK;
        TalkWait = TalksLeft = 1;
        TextFlags &= ~(TEXT_STAYS | TEXT_CHANGED);
        TalkTexts = text_list(0x0056, 0xFC84);
        draw_random_text(0, carry);
    } else {
        MenuLine = 1;
        draw_menu();
        FrameRoutine = FRAME_MENU_COMES;
        AfterText = FRAME_MENU;
        TextFlags |= MENU_TO_SEND;
        put_arrow_on_first_line();
        TalkTexts = 0;
    }
    draw_talk_frame(true, 0xB49453);
}

/* $B4935E: the frame while somebody talks. Left or right leaves. */
static void talk_frame(void)
{
    send_sprite_tiles();
    bool carry = PaletteQueueRead == PaletteQueueEnd;     /* what a random number is made with: left over from the comparison in $80F324; the shift behind it leaves 0. At Cranky's, */
                                                        /* the only one who needs it, nothing in between touches the flag */
    upload_next_palette();
    move_picture();
    switch (next_text_step()) {
    case TEXT_IS_NEW:
        send_text(UpperText, TEXT_BUFFER);
        text_is_sent(1);
        start_text_change(1);
        break;
    case TEXT_IS_IN:
        let_text_stay(600);
        break;
    case TEXT_IS_OUT:
        talk_goes_on(carry);
        return;
    default:
        break;
    }
    if (PadPressed & BUTTONS_OK && (Talker != CRANKY || MapNumber < 10 || Met & MET_IN_LOST_WORLD)) TalkWait = TalksLeft = 1;
    if (PadPressed & 0x0300 && IS_BRIGHT) leave_talk();
    send_sprites();
    draw_talk_frame(true, 0xB49453);
}
NATIVE(0xB4935E, talk_frame, RTL, 0)
{
    ASSUME(Talker <= KLUBBA && !(Talker & 1) && TalksLeft - 1u < 7 && MapNumber - 1u < 15);
    active_kong(); other_kong();
    cpu.db = 0xB4;
    talk_frame();
}

/* $B491D7: the picture gets bright. Klubba lets one pass at once if he was paid. */
u16 klubba_bit(void) { W16(0x0666) = 1 << MapNumber; return W16(0x0666); }
NATIVE(0xB49FFD, klubba_bit, RTS, C) { ASSUME(MapNumber - 1u < 15); klubba_bit(); cpu.c = 0; }

static void fade_in_frame(void)
{
    text_goes_on_screen();
    begin_talk_frame();
    if (!IS_BRIGHT) {
        if (W16(0x0676) != 0) W16(0x0676)--;
        else run_fade();
    } else if (Talker == KLUBBA && KlubbaPaid & klubba_bit()) {
        FrameRoutine = FRAME_DO_LINE;
        MenuLine = 1;
    } else {
        FrameRoutine = FRAME_TALK;
    }
    send_sprites();
    draw_talk_frame(false, 0xB4925E);
}
NATIVE(0xB491D7, fade_in_frame, RTL, 0) { ASSUME(MapNumber - 1u < 15); active_kong(); other_kong(); cpu.db = 0xB4; fade_in_frame(); }

/* ---- setting up ---------------------------------------------------------------------------------------------- */

/* $B48C9D: everything but the objects; the picture is dark */
void set_up_talk(void)
{
    cpu.db = 0xB4;
    W16(0x00C9) = 0x7E00;
    TextFlags &= ~(TEXT_SENT | SECOND_TALK);
    screen_off();
    clear_vram();
    clear_sprites();
    send_sprite_buffer();
    copy_line_table();
    reset_scroll();
    play_song(rom16(0xB4CD5B + Talker));
    u32 place = 0xB40000 | talk_place(Talker);
    UpperText = rom16(place + TP_UPPER);
    LowerText = rom16(place + TP_LOWER);
    load_tiles(rom8(place + TP_TILES));
    load_registers(rom8(place + TP_REGISTERS));
    load_palette_from(rom16(place + TP_PALETTE), 32, 0);
    load_palette(0x00AA, 4, 0xE0);                      /* the coin and the numbers */
    load_palette_from(0x6682, 4, 0xF0);
    reset_kongs();
    put_kongs_in();
    MenuStep = 0;
    AfterText = 0;
    reg16(DMA(1, DMAP), 0x1202);                        /* channel 1: BG3VOFS, two bytes for each entry of the table */
    reg16(DMA(1, A1T), TalkText);
    reg8(DMA(1, A1B), 0);
    reg8(DMA(1, 7), 0);
    TalkWait = 30;
}
NATIVE(0xB48C9D, set_up_talk, RTS, 0) { ASSUME(Talker <= KLUBBA && !(Talker & 1)); set_up_talk(); }

/* The Kongs on a talk screen: they are objects that go to a place and turn or jump there (area player) */
static void walk_to(u16 kong, u16 x, u16 speed) { KONG_DOES(kong) = KONG_WALKS; KONG_TO(kong) = x; KONG_SPEED(kong) = speed; }

/* $B48D69: they come in */
void kongs_come_in(u16 talker)
{
    u16 p = talk_place(talker);
    walk_to(ActiveKong, b4(p + TP_ACTIVE_TO), b4(p + TP_SPEED));
    walk_to(OtherKong, b4(p + TP_OTHER_TO), b4(p + TP_SPEED));
}
NATIVE(0xB48D69, kongs_come_in, RTS, 0) { active_kong(); other_kong(); kongs_come_in(cpu.x); }

/* $B48D8E: who and what else is there */
void make_talk_objects(u16 talker)
{
    for (u16 thing = b4(talk_place(talker) + TP_THINGS); b4(thing) != 0; thing += 3) {
        u16 script = spawn_script(b4(thing));
        if (b4(thing + 2) & 0xFF) spawn_large(script);
        else spawn(script);
    }
}
NATIVE(0xB48D8E, make_talk_objects, RTS, 0) { make_talk_objects(cpu.x); }

/* $B48DB5 */
void put_kongs_at_entrance(void)
{
    u16 p = talk_place(Talker);
    OBJ_X(ActiveKong) = b4(p + TP_ACTIVE_X);
    OBJ_Y(ActiveKong) = b4(p + TP_ACTIVE_Y);
    OBJ_X(OtherKong) = b4(p + TP_OTHER_X);
    OBJ_Y(OtherKong) = b4(p + TP_OTHER_Y);
    if (b4(p + TP_TURN) & 1) {
        OBJ_ATTR(ActiveKong) ^= ATTR_FLIP_X;
        OBJ_ATTR(OtherKong) ^= ATTR_FLIP_X;
    }
}
NATIVE(0xB48DB5, put_kongs_at_entrance, RTS, 0) { active_kong(); other_kong(); put_kongs_at_entrance(); }

/* $B48C6B: coming back from saving: a Kong is where it wanted to go */
void put_kong_at_target(u16 kong)
{
    OBJ_X(kong) = KONG_TO(kong);
    KONG_DOES(kong) = KONG_STANDS;
    OBJ_XSPEED(kong) = OBJ_XTARGET(kong) = 0;
}
NATIVE(0xB48C6B, put_kong_at_target, RTS, 0) { ASSUME(is_object(cpu.x)); put_kong_at_target(cpu.x); }

/* $B48C76: the sign with the coin */
void make_coin_sign(void)
{
    spawn(rom16(0xB4CD47 + Talker));
    OBJ_X(NewObject) = 20;
    OBJ_Y(NewObject) = Talker == KLUBBA ? 45 : 35;
}
NATIVE(0xB48C76, make_coin_sign, RTS, 0) { ASSUME(Talker <= KLUBBA && !(Talker & 1)); make_coin_sign(); }

/* $B48B15, the frame $8D02 after a talk place was chosen on the map: the screen, the first text, the Kongs at the door, and who lives there. Coming back from
 * saving (the file menu, FileMenuFlags bit 0) there is no text: the Kongs stand where they stood, and the menu comes. Ends the frame (leave_to). */
static void funky_floats(void)                          /* what his picture hangs on (float_in_the_air) */
{
    spawn_unseen(0x12F4);
    u16 o = NewObject;
    W16(0x0798) = o;
    OBJ_XSPEED(o) = 0xFFE5; OBJ_YSPEED(o) = 0xFFE0;
    OBJ_VISIBLE(o) = 0xC000;
    W16(0x079A) = 0xFF7F;
    OBJ_X(o) = 0xFF7F; OBJ_Y(o) = 10;
    OBJ_XTARGET(o) = 0x0050; OBJ_YTARGET(o) = 0xFFE0;
    W16(0x0794) = 30; W16(0x0796) = 50;
}
static void open_talk(void)
{
    W16(0x0D2C) = 0x3E00;                               /* BananaTile */
    reg8(0x4200, 0);
    forget_objects();
    WayFlags &= ~FLYING;
    set_up_talk();
    W8(0x067C) = 0xB4;
    if (!(W16(0x0613) & 0x0001)) {                      /* FileMenuFlags */
        TalkTexts = rom16((OtherLanguage ? 0xB4C853 : 0xB4C53D) + Talker);
        TalksLeft = 4;
        draw_next_talk(false);
        TalksLeft = Talker != CRANKY ? 1 : MapNumber >= 10 ? 4 : 5;
        split_digits(my_coins());
        kongs_come_in(Talker);
        make_talk_objects(Talker);
        put_kongs_at_entrance();
        if (Talker == FUNKY) funky_floats();
        if (Talker == KLUBBA) spawn_unseen(0x286A);
        make_coin_sign();
        FrameRoutine = FRAME_FADE_IN;
        set_brightness(0x0100);
        W16(0x0676) = 5;                                /* frames before it gets brighter */
    } else {
        split_digits(my_coins());
        kongs_come_in(Talker);
        put_kongs_at_entrance();
        put_kong_at_target(ActiveKong);
        put_kong_at_target(OtherKong);
        make_talk_objects(Talker);
        make_coin_sign();
        MenuLine = 1;
        TextFlags |= MENU_TO_SEND;
        draw_menu();
        TextFlags |= MENU_TO_SEND;
        put_arrow_on_first_line();
        TalkTexts = 0;
        TalkStep = 0xA2A4;                              /* the step after saving */
        FrameRoutine = FRAME_STEP;
        set_brightness(0x0100);
    }
    cpu.m = cpu.xf = 0;
    leave_to(END_OF_TALK_FRAME);
}
NATIVE(0xB48B15, open_talk, JMP, 0) { ASSUME(Talker <= KLUBBA && !(Talker & 1) && MapNumber - 1u < 15); open_talk(); }
