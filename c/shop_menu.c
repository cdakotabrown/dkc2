/* The menu of a talk screen, its prices, and what its lines do. docs/shop.md
 *
 * A menu is one text of 6 or more lines; every second one can be chosen. Lines that were paid for are written over: the price goes, another text comes.
 * What a line does is a short program: the frame $8D4E calls the routine TalkStep, and each step puts the next one there. */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"
#include "scene.h"
#include "sound.h"

static u16 b4(u16 at) { return rom16(0xB40000 | at); }
static bool on_world(void) { return MapNumber - 1u < 14; }
static bool on_line(void)  { return MenuLine - 1u < 8; }

/* $B49875: an entry of a list with a word for each world */
u16 of_world(u16 list) { W16(0x0666) = list; return b4(list + (MapNumber - 1) * 2); }
NATIVE(0xB49875, of_world, RTS, A | X) { ASSUME(on_world() && cpu.y >= 0x8000 && cpu.y < 0xF000 && cpu.db == 0xB4); cpu.a = of_world(cpu.y); }

/* $B49E3A */
u16 line_bit(void) { W16(0x0666) = 1 << (MenuLine - 1); return W16(0x0666); }
NATIVE(0xB49E3A, line_bit, RTS, X) { ASSUME(on_line()); line_bit(); }

/* $B4A1D4: of the kind that this talker takes */
u16 my_coins(void) { return (Talker == KLUBBA ? KremCoins : BananaCoins) & 0xFF; }
NATIVE(0xB4A1D4, my_coins, RTS, A | X) { cpu.a = my_coins(); }

/* ---- what the menu shows ----------------------------------------------------------------------------------------- */

/* $B49726: characters from this bank into a line, and empty to the end of the line */
static void write_words(u16 from, u16 to, u16 last)
{
    for (u32 i = 0; i <= last; i++) W8(to + i) = rom8(0xB40000 | (from + i));
    to += last + 1;
    u16 words = (0x40 - (to & 0x3F)) / 2;
    for (; words != 0; words--, to += 2) W16(to) = 0;
    W16(0x0650) = 0;
}
static bool in_buffer(u16 at) { return at >= TEXT_BUFFER && at < TEXT_BUFFER + 0x0800; }
NATIVE(0xB49726, write_words, RTS, 0) { ASSUME(in_buffer(cpu.y) && cpu.a < 0x40 && cpu.x >= 0x8000 && cpu.x < 0xFF00); write_words(cpu.x, cpu.y, cpu.a); cpu.db = 0x7E; }

/* $B496C8: other words behind the "-" of a menu's line (character $0D). The record: a byte with their length in bytes - 1 and their address; the French ones 5 bytes further */
static void replace_words(u16 record, u16 line)
{
    while (W16(line) != (TEXT_TILE | 0x0D)) { ASSUME(in_buffer(line)); line += 2; }
    if (OtherLanguage) record += 5;
    write_words(b4(record + 1), line + 4, rom8(0xB40000 | record));
}
static bool is_record(u16 x)            /* "paid", or a price of the table by world */
{
    for (u16 world = 0; world < 14; world += 2) if (x == b4(0x9665 + world)) return true;
    return x == 0x9647;
}
NATIVE(0xB496C8, replace_words, RTS, 0)
{
    ASSUME(in_buffer(cpu.y) && is_record(cpu.x));
    replace_words(cpu.x, cpu.y);
    cpu.db = 0xB4;
}
/* $B496BB: saving is free the first time in each world, and has a price after that */
static void show_saving_price(u16 world) { replace_words(b4(0x9665 + world), TEXT_BUFFER); }
NATIVE(0xB496BB, show_saving_price, RTS, 0) { ASSUME(cpu.x < 14 && !(cpu.x & 1)); show_saving_price(cpu.x); cpu.db = 0xB4; }

/* $B49620: every line whose bit in $0672 is set has been paid for; $0666 = lines + 1 */
static void mark_paid_lines(u16 bit, u16 line)
{
    ASSUME(W16(0x0666) != 0 && W16(0x0666) < 16);           /* a world without this shop has no menu: its "size" is 2048 lines */
    W16(0x0660) = bit;
    W16(0x0666)--;
    do {
        if (W16(0x0660) & W16(0x0672)) replace_words(0x9647, line);
        W16(0x0660) <<= 1;
        line += 0x80;
    } while (--W16(0x0666) != 0);
}
NATIVE(0xB49620, mark_paid_lines, RTS, 0) { ASSUME(W16(0x0666) - 2u < 8 && in_buffer(cpu.y)); cpu.db = 0xB4; mark_paid_lines(cpu.a, cpu.y); }

static u16 menu_size(u16 menu) { return rom16(0xBA0000 | menu); }
/* $B49579, $B495A8, $B495D3 */
static void mark_lines_of_cranky(void)
{
    W16(0x0666) = menu_size(of_world(text_list(0xC4F7, 0xC80D))) >> 1;
    W16(0x0672) = W16(HEARD_CRANKY + MapNumber - 1);
    mark_paid_lines(1, TEXT_BUFFER + 0x14);
}
NATIVE(0xB49579, mark_lines_of_cranky, RTS, 0) { ASSUME(on_world()); cpu.db = 0xB4; mark_lines_of_cranky(); }
static void mark_lines_of_funky(void)
{
    W16(0x0666) = menu_size(text_list(0xD5AA, 0xEF04)) >> 1;
    W16(0x0672) = W16(HEARD_FUNKY + MapNumber - 1);
    mark_paid_lines(1, TEXT_BUFFER + 0x14);
}
NATIVE(0xB495A8, mark_lines_of_funky, RTS, 0) { ASSUME(on_world()); cpu.db = 0xB4; mark_lines_of_funky(); }
static void mark_lines_of_college(void)
{
    u16 heard = W16(HEARD_COLLEGE + MapNumber - 1);
    if (heard & 1) show_saving_price((MapNumber - 1) * 2);
    W16(0x0666) = (menu_size(of_world(text_list(0xC513, 0xC829))) >> 1) - 1;
    W16(0x0672) = heard;
    mark_paid_lines(2, TEXT_BUFFER + 0x90);
}
NATIVE(0xB495D3, mark_lines_of_college, RTS, 0) { ASSUME(MapNumber - 1u < 7); cpu.db = 0xB4; mark_lines_of_college(); }

/* $B49704: a line of 32 characters and an empty one: a quiz that was won */
static void write_won_line(u16 line)
{
    u16 from = text_list(0x97F5, 0x9835);
    for (int i = 0; i < 64; i++) W8(line + i) = rom8(0xB40000 | (from + i));
    for (int i = 0; i < 32; i++) W16(line + 64 + i * 2) = TEXT_TILE;
}
NATIVE(0xB49704, write_won_line, RTS, 0) { ASSUME(in_buffer(cpu.y)); write_won_line(cpu.y); }
/* $B49541 */
static void mark_lines_of_swanky(void)
{
    W16(0x0666) = MapNumber - 1;
    u16 won = W16(QUIZ_WON + MapNumber - 1);
    for (int i = 0; i < 3; i++) if (won & 1 << i) write_won_line(TEXT_BUFFER + i * 0x80);
}
NATIVE(0xB49541, mark_lines_of_swanky, RTS, 0) { ASSUME(on_world()); mark_lines_of_swanky(); }

/* $B4974F: a menu is a word with the number of its lines, then the lines, in bank $BA */
void draw_menu(void)
{
    u16 menu;
    switch (Talker) {
    case CRANKY:  menu = of_world(text_list(0xC4F7, 0xC80D)); break;
    case COLLEGE: menu = of_world(text_list(0xC513, 0xC829)); break;
    case SWANKY:  menu = of_world(text_list(0xC521, 0xC837)); break;
    default:      menu = b4(text_list(0xC4ED, 0xC803) + Talker);
    }
    u16 lines = menu_size(menu);
    MenuLines = lines >> 1;
    MenuLastTop = MenuLines - 2;
    if (lines < 6) lines = 6;
    MenuTextSize = lines * 64;
    draw_text(0xBA0000 | (u16)(menu + 2), lines, 0);
    switch (Talker) {
    case CRANKY:  mark_lines_of_cranky(); break;
    case FUNKY:   mark_lines_of_funky(); break;
    case SWANKY:  mark_lines_of_swanky(); break;
    case COLLEGE: mark_lines_of_college(); break;
    }
}
/* the talker has a menu for the world, and its number of lines makes sense */
static bool menu_is_there(void)
{
    if (!on_world() || Talker > KLUBBA || Talker & 1) return false;
    u16 list = Talker == CRANKY ? text_list(0xC4F7, 0xC80D) : Talker == COLLEGE ? text_list(0xC513, 0xC829) : text_list(0xC521, 0xC837);
    u16 lines = Talker == FUNKY || Talker == KLUBBA ? 6 : menu_size(b4(list + (MapNumber - 1) * 2));
    return lines - 2u < 24 && (Talker != COLLEGE || (MapNumber <= 7 && lines >= 6));
}
NATIVE(0xB4974F, draw_menu, RTS, 0) { ASSUME(menu_is_there()); cpu.db = 0xB4; draw_menu(); }

/* $B49C4D: the arrow is the head of the Kong who leads */
void draw_arrow(void)
{
    put_sprite(ArrowPlace, 0x3C00 | ActiveKongIndex << 1);
    W16(0x041E) |= 0x8000;                              /* the last sprite is large */
}
NATIVE(0xB49C4D, draw_arrow, RTS, 0) { ASSUME(SpriteAt == LAST_SPRITE && W8(0x00CA) == 0x7E); draw_arrow(); }
/* $B49B47, $B49B55 (the answers of the quiz) */
void put_arrow_on_first_line(void) { SpriteAt = LAST_SPRITE; ArrowPlace = 0xA314; draw_arrow(); }
NATIVE(0xB49B47, put_arrow_on_first_line, RTS, 0) { put_arrow_on_first_line(); }
NATIVE(0xB49B55, put_arrow_on_first_answer, RTS, 0) { put_arrow_on_first_line(); }

/* ---- the frames of the menu ------------------------------------------------------------------------------------------ */

/* $B49886: the text comes, then the frame AfterText follows */
static void menu_comes_frame(void)
{
    begin_talk_frame();
    if (TextFlags & MENU_TO_SEND) {
        ASSUME(MenuTextSize - 1u < 26 * 64);            /* draw_menu() has just set it; more would run on into the stack, and 0 sends 65536 bytes, the stack among them */
        send_to_vram(UpperText, 0x7E0000 | TEXT_BUFFER, MenuTextSize);
        TextFlags &= ~MENU_TO_SEND;
        start_text_change(1);
    }
    text_is_changed();
    TextFlags &= ~TEXT_STAYS;
    FrameRoutine = AfterText;
    send_sprites();
    draw_talk_frame(false, 0xB49906);
}
/* the original keeps the data bank on the stack (`phb`), here and in the next */
NATIVE(0xB49886, menu_comes_frame, RTL, 0) { u8 db = cpu.db; push8(db); active_kong(); other_kong(); menu_comes_frame(); cpu.s += 1; cpu.db = db; }

/* $B4990F: the text goes */
static void text_goes_frame(void)
{
    begin_talk_frame();
    if (!(TextFlags & TEXT_STAYS)) {
        start_text_change(0x3D);
        TextFlags |= TEXT_STAYS;
    }
    text_is_changed();
    TextFlags &= ~TEXT_STAYS;
    TalkWait = 1;
    FrameRoutine = AfterText;
    send_sprites();
    draw_talk_frame(false, 0xB49965);
}
NATIVE(0xB4990F, text_goes_frame, RTL, 0) { u8 db = cpu.db; push8(db); active_kong(); other_kong(); text_goes_frame(); cpu.s += 1; cpu.db = db; }

/* One line up or down takes 16 frames. The arrow moves in the last lines, else the text behind it: one entry of the table for BG3VOFS */
static void move_menu(void)
{
    TalkTexts = 0;
    bool up = WalkYStep & 0x8000;
    if ((u16)(MenuLine - up) >= MenuLastTop) W8(0x06B6) += WalkYStep;           /* y of ArrowPlace */
    else W16(TalkText + 7) += WalkYStep;
    if (--W16(0x0650) != 0) return;
    TextFlags &= ~MENU_MOVES;
    queue_effect(0x0633);
    MenuLine += WalkYStep;
}
static void start_move(u16 step)
{
    TextFlags |= MENU_MOVES;
    WalkYStep = step;
    W16(0x0650) = 16;
    move_menu();
}

/* $B49DEA, $B49E14, $B49DFE, $B49E26: was this line paid for already? $B49E12: Klubba takes the coins only once anyway */
static bool line_is_paid(u16 table) { u16 bit = line_bit(); return W16(table + MapNumber - 1) & bit; }
NATIVE(0xB49DEA, paid_to_cranky, RTS, C)  { ASSUME(on_line() && on_world()); cpu.c = line_is_paid(HEARD_CRANKY); }
NATIVE(0xB49E14, paid_to_funky, RTS, C)   { ASSUME(on_line() && on_world()); cpu.c = line_is_paid(HEARD_FUNKY); }
NATIVE(0xB49DFE, paid_to_swanky, RTS, C)  { ASSUME(on_line() && on_world()); cpu.c = line_is_paid(QUIZ_WON); }
NATIVE(0xB49E26, paid_to_college, RTS, C) { ASSUME(on_line() && on_world()); cpu.c = line_is_paid(HEARD_COLLEGE); }
NATIVE(0xB49E12, paid_to_klubba, RTS, C)  { cpu.c = 0; }

static void not_enough_coins(void)
{
    if (TalkTexts & 0xFF) { TalkTexts++; return; }      /* never: it is 0 as long as the menu is there */
    FrameRoutine = FRAME_TEXT_GOES;
    AfterText = FRAME_TOO_DEAR;
    TalkTexts = b4(text_list(0xC547, 0xC85D) + Talker);
    draw_talk(pick_text(TalkTexts, 0x0656, true), 0x0800);
    queue_effect(0x065F);
    TextFlags &= ~TEXT_SENT;
    TalkWait = 1;
    TalkTexts = 0;
}
/* $B49AFC */
NATIVE(0xB49AFC, draw_random_lower_text, RTS, 0) { cpu.db = 0xB4; draw_talk(pick_text(TalkTexts, 0x0656, cpu.c), 0x0800); }

static void pay(u16 coins_left)
{
    queue_effect(0x0634);
    if (Talker == KLUBBA) W8(0x08CC) = coins_left;
    else W8(0x08CA) = coins_left;
    MenuStep = MENU_FADES;
    W16(0x0699) = 0x14E0;
    W16(0x0650) = 1;
    u16 table = Talker == CRANKY ? HEARD_CRANKY : Talker == FUNKY ? HEARD_FUNKY : Talker == COLLEGE ? HEARD_COLLEGE : 0;
    if (table == 0) return;
    u16 at = table + MapNumber - 1;
    W8(at) |= line_bit();
    if (Talker == CRANKY && MapNumber >= 10)            /* one lost world, seen from five places */
        for (int i = 9; i < 14; i++) W8(HEARD_CRANKY + i) = W8(at);
}

static void choose_line(void)
{
    static const u16 paid_table[] = {HEARD_CRANKY, HEARD_FUNKY, QUIZ_WON, HEARD_COLLEGE};
    if (Talker != KLUBBA && line_is_paid(paid_table[Talker / 2])) {
        if (Talker == SWANKY) return;                   /* no second prize */
        u16 left = my_coins();
        if (Talker == COLLEGE && MenuLine == 1) {       /* saving costs something now: the price is at +3 of the record with its text */
            left -= b4(b4(0x9665 + (MapNumber - 1) * 2) + 3);
            if (left & 0x8000) { not_enough_coins(); return; }
        }
        pay(left);
        return;
    }
    u16 prices = Talker == CRANKY ? of_world(0xCB23) : Talker == COLLEGE ? of_world(0xCBE5) : Talker == SWANKY ? of_world(0xCBA3) : b4(0xCB19 + Talker);
    W16(0x0666) = prices;
    u16 left = my_coins() - b4(prices + (MenuLine - 1) * 2);
    if (left & 0x8000) not_enough_coins();
    else pay(left);
}

/* $B49E48: paid: the menu gets dark, by other tiles for its letters: 16 sets of $400 bytes, one every two frames; the sprites are not sent in the last frame */
static void fade_menu(void)
{
    bool last = false;
    if (--W16(0x0650) == 0) {
        W16(0x0650) = 2;
        send_to_vram(0, 0xFC0000 | W16(0x0699), 0x0400);
        W16(0x0699) += 0x0400;
        last = W16(0x0699) == 0x54E0;
        if (last) {
            W16(0x0699) = 0;
            FrameRoutine = FRAME_TEXT_GOES;
            AfterText = FRAME_DO_LINE;
        }
    }
    if (!last) send_sprite_buffer();
    reg8(INIDISP, 15);
    clear_sprites();
    SpriteAt = LAST_SPRITE;
    draw_arrow();
}

/* entered by `jmp ($067A)` from the menu's frame, which it ends */
NATIVE(0xB49E48, fade_menu, RTL, 0)
{
    active_kong(); other_kong();
    cpu.db = 0xB4;
    fade_menu();
    draw_price();
    run_objects(0xB49AF4);
    draw_talk_sprites();
}

/* $B49978 */
static void menu_frame(void)
{
    begin_talk_frame();
    if (MenuStep != 0) {
        ASSUME(MenuStep == MENU_FADES);
        fade_menu();
    } else {
        if (!(WayFlags & MENU_HAS_ARROW)) {
            WayFlags |= MENU_HAS_ARROW;
            send_to_vram(0, 0xFC14E0, 0x0400);          /* the letters in their first brightness */
        }
        send_sprite_buffer();
        reg8(INIDISP, 15);
        bool chosen = false;
        if (TextFlags & MENU_MOVES) move_menu();
        else if (PadHeld & MENU_UP) { if (MenuLine != 1) start_move(-1); }
        else if (PadHeld & MENU_DOWN) { if (MenuLine != MenuLines) start_move(1); }
        else if (PadPressed & BUTTONS_OK) {
            ArrowKept = ArrowPlace;
            WayFlags &= ~MENU_HAS_ARROW;
            choose_line();
            chosen = true;
        }
        clear_sprites();
        SpriteAt = LAST_SPRITE;
        if (chosen || MenuStep == 0) draw_arrow();
    }
    draw_price();
    run_objects(0xB49AF4);
    draw_talk_sprites();
}
NATIVE(0xB49978, menu_frame, RTL, 0)
{
    active_kong(); other_kong();
    ASSUME(menu_is_there() && on_line() && MenuLine <= MenuLines);
    cpu.db = 0xB4;
    menu_frame();
}

/* $B4AB6E: the talker says that the coins are too few */
static void too_dear_frame(void)
{
    begin_talk_frame();
    switch (next_text_step()) {
    case TEXT_IS_NEW:
        send_lower_text();
        split_digits(my_coins());
        text_is_sent(1);
        start_text_change(1);
        break;
    case TEXT_IS_IN:
        let_text_stay(520);
        break;
    case TEXT_IS_OUT:
        TextFlags &= ~TEXT_SENT;
        text_goes_on_screen();
        go_to_menu();
        break;
    default:
        break;
    }
    if (FrameRoutine != FRAME_MENU_COMES && PadPressed & BUTTONS_OK) TalkWait = 1;
    text_leaves_screen();
    send_sprites();
    draw_talk_frame(false, 0xB4AC5D);
}
NATIVE(0xB4AB6E, too_dear_frame, RTL, 0) { active_kong(); other_kong(); ASSUME(FrameRoutine != FRAME_MENU_COMES); cpu.db = 0xB4; too_dear_frame(); }

/* $B49F1D: the chosen line begins. The routines: a list for each talker, at Cranky's and in the College one for each world */
static void do_line_frame(void)
{
    begin_talk_frame();
    send_sprites();
    u16 list = Talker == CRANKY ? of_world(0xCC57) : Talker == COLLEGE ? of_world(0xCCDF) : b4(0xCC4D + Talker);
    W16(0x0666) = list;
    cpu.x = list + (MenuLine - 1) * 2;
    cpu.c = 0;
    original(0xB40000 | b4(cpu.x), RTS);                /* one of those below */
    draw_talk_frame_from(0xB49F5D);
}
NATIVE(0xB49F1D, do_line_frame, RTL, 0)
{
    active_kong(); other_kong();
    ASSUME(menu_is_there() && MenuLine >= 1 && MenuLine <= (Talker == KLUBBA ? 2 : MenuLines));
    cpu.db = 0xB4;
    do_line_frame();
}

/* ---- the programs --------------------------------------------------------------------------------------------------- */

static void start_step(u16 step) { TalkStep = step; FrameRoutine = FRAME_STEP; }
/* $B4A7D8 */
static void button_ends_text(void) { if (PadPressed & BUTTONS_OK) TalkWait = 1; }
NATIVE(0xB4A7D8, button_ends_text, RTS, 0) { button_ends_text(); }
/* $B4A051 */
static void button_leaves(void) { if (PadPressed & 0xF0C0 && IS_BRIGHT) leave_talk(); }
NATIVE(0xB4A051, button_leaves, RTS, 0) { button_leaves(); }

/* the Kongs do something: how, to which x, speed in 1/256 pixels, and for a jump its height (speed up) and where it ends (y, probably) */
static void walk(u16 kong, u16 x, u16 speed) { KONG_DOES(kong) = KONG_WALKS; KONG_TO(kong) = x; KONG_SPEED(kong) = speed; }
static void jump(u16 kong, u16 x, u16 speed, u16 up, u16 end) { KONG_DOES(kong) = KONG_JUMPS; KONG_TO(kong) = x; KONG_SPEED(kong) = speed; KONG_JUMP(kong) = up; KONG_FALL(kong) = end; }
#define FOR_A_KONG(address, name, action) \
    static void name(u16 kong) { action; }
FOR_A_KONG(0xB4A06E, jump_onto_klubbas_way, jump(kong, 0x00C8, 0x0180, 0xF600, 0x0058))
FOR_A_KONG(0xB4A303, walk_to_barrel, walk(kong, 0x0050, 0x0180))
FOR_A_KONG(0xB4A357, jump_into_barrel, jump(kong, 0x0028, 0x0110, 0xF500, 0x0068))
FOR_A_KONG(0xB4A830, walk_past_klubba, walk(kong, 0x0098, 0x0120))
FOR_A_KONG(0xB4A97C, walk_out_left_slowly, walk(kong, 0xFFD8, 0x0100))
FOR_A_KONG(0xB4A9CB, walk_out_right, walk(kong, 0x01C0, 0x0100))
FOR_A_KONG(0xB4AA1A, walk_out_left, walk(kong, 0xFF40, 0x0100))
FOR_A_KONG(0xB4AA69, walk_back_from_klubba, walk(kong, 0x0070, 0x0050))
NATIVE(0xB4A06E, jump_onto_klubbas_way, RTS, 0) { ASSUME(is_object(cpu.x)); jump_onto_klubbas_way(cpu.x); }
NATIVE(0xB4A303, walk_to_barrel, RTS, C)        { ASSUME(is_object(cpu.x)); walk_to_barrel(cpu.x); }
NATIVE(0xB4A357, jump_into_barrel, RTS, 0)      { ASSUME(is_object(cpu.x)); jump_into_barrel(cpu.x); }
NATIVE(0xB4A830, walk_past_klubba, RTS, 0)      { ASSUME(is_object(cpu.x)); walk_past_klubba(cpu.x); }
NATIVE(0xB4A97C, walk_out_left_slowly, RTS, C)  { ASSUME(is_object(cpu.x)); walk_out_left_slowly(cpu.x); }
NATIVE(0xB4A9CB, walk_out_right, RTS, C)        { ASSUME(is_object(cpu.x)); walk_out_right(cpu.x); }
NATIVE(0xB4AA1A, walk_out_left, RTS, C)         { ASSUME(is_object(cpu.x)); walk_out_left(cpu.x); }
NATIVE(0xB4AA69, walk_back_from_klubba, RTS, C) { ASSUME(is_object(cpu.x)); walk_back_from_klubba(cpu.x); }

/* -- an answer -- */

/* $B4A0A8, $B4A0B5: a list for each world of the addresses of texts, one for each line.
 * A world where this talker is not has 0 in the list (Cranky: map 7): the original then takes the text's address from the direct page, the word at (line - 1) * 2.
 * Never seen in play; that is why the second look-up reads memory and not the ROM (found with an invented call: map 7, line 4, the other language). */
static void start_answer(u16 lists)
{
    u16 texts = of_world(lists);
    W16(0x0666) = texts;
    draw_talk(mem16(0xB40000 | (u16)(texts + (MenuLine - 1) * 2)), 0x0800);
    start_step(STEP_ANSWER);
    TalkWait = 1;
    draw_menu();                                        /* the line has another text now */
}
NATIVE(0xB4A0A8, answer_of_cranky, RTS, 0)  { ASSUME(menu_is_there() && on_line()); cpu.db = 0xB4; start_answer(text_list(0xC795, 0xCAAB)); }
NATIVE(0xB4A0B5, answer_of_college, RTS, 0) { ASSUME(menu_is_there() && on_line()); cpu.db = 0xB4; start_answer(text_list(0xC741, 0xCA57)); }

/* $B4A135: it stays until a button is pressed, then the menu comes back */
static void answer_step(void)
{
    text_leaves_screen();
    switch (next_text_step()) {
    case TEXT_IS_NEW:
        send_lower_text();
        text_leaves_screen();
        split_digits(my_coins());
        text_is_sent(1);
        start_lower_text_change(1);
        break;
    case TEXT_IS_IN:
        let_text_stay(0xFFFF);
        break;
    case TEXT_IS_OUT:
        TextFlags &= ~TEXT_SENT;
        text_goes_on_screen();
        go_to_menu();
        return;
    default:
        break;
    }
    button_ends_text();
}
NATIVE(0xB4A135, answer_step, RTS, 0) { cpu.db = 0xB4; answer_step(); }

/* $B4A1E6: a last word that is said while the Kongs already go */
static void last_word(void)
{
    if (TalkWait == 0 || --TalkWait != 0) return;
    if (TextFlags & TEXT_SENT) {
        let_text_stay(300);
    } else {
        send_text(LowerText, TEXT_BUFFER + 0x0C00);
        text_leaves_screen();
        split_digits(my_coins());
        text_is_sent(1);
        start_lower_text_change(1);
    }
}
NATIVE(0xB4A1E6, last_word, RTS, 0) { last_word(); cpu.db = cpu.db; }

/* -- the College: saving -- */

/* $B4A26F: to the file menu, when it is dark ($B4A288); $0613 = 1: come back here afterwards */
static void start_saving(void)
{
    W16(0x0613) = 1;
    start_step(0xA288);
    set_brightness(0x810F);
}
NATIVE(0xB4A26F, start_saving, RTS, 0) { start_saving(); }
/* $B4A2A4: back from there: the menu, when it is bright */
static void back_from_saving_step(void)
{
    run_fade();
    if (!IS_BRIGHT) return;
    FrameRoutine = FRAME_MENU_COMES;
    AfterText = FRAME_MENU;
}
NATIVE(0xB4A2A4, back_from_saving_step, RTS, 0) { back_from_saving_step(); }

/* -- Funky's flight and Klubba's way: the Kongs walk to a barrel, jump, and are shot off -- */

static void both(void (*action)(u16), u16 first, u16 second) { action(first); action(second); }
static void say_last_word(u16 list, bool carry) { TalkTexts = list; draw_random_text(0x0C00, carry); }

static void when_they_stand_jump(void (*action)(u16), u16 next)
{
    if (KONG_DOES(OtherKong) != KONG_STANDS) return;
    both(action, OtherKong, ActiveKong);
    TalkStep = next;
}
static void when_they_are_gone_shoot(u16 next)
{
    if (KONG_DOES(OtherKong) != KONG_IS_GONE) return;
    TalkStep = next;
    spawn(spawn_script(0x018E));                        /* the puff of smoke (probably) */
    TalkWait = 60;
}
static void when_time_is_over_leave(void) { if (--TalkWait == 0 && IS_BRIGHT) leave_talk(); }

/* $B4A2BC: to any world one has been in: the map of the island comes next, and one flies over it */
static void start_flight(bool carry)
{
    both(walk_to_barrel, ActiveKong, OtherKong);
    start_step(0xA313);
    WayFlags |= FLYING;
    MapNumber = 0;
    TalkWait = 1;
    TextFlags &= ~TEXT_SENT;
    say_last_word(text_list(0x0168, 0xFD6E), carry);
}
NATIVE(0xB4A2BC, start_flight, RTS, 0) { active_kong(); other_kong(); cpu.db = 0xB4; start_flight(cpu.c); }
NATIVE(0xB4A313, flight_step_1, RTS, 0) { active_kong(); other_kong(); last_word(); text_leaves_screen(); button_leaves(); when_they_stand_jump(jump_into_barrel, 0xA333); }
NATIVE(0xB4A333, flight_step_2, RTS, 0) { active_kong(); other_kong(); text_leaves_screen(); button_leaves(); when_they_are_gone_shoot(0xA371); }
NATIVE(0xB4A371, flight_step_3, RTS, 0) { text_leaves_screen(); button_leaves(); when_time_is_over_leave(); }

/* $B49F61: Klubba was paid, now or before: the part of the lost world that lies behind him */
static void start_way_to_lost_world(void)
{
    both(walk_past_klubba, ActiveKong, OtherKong);
    start_step(0xA00D);
    KlubbaPaid |= klubba_bit();
    ReturnMap = MapNumber;
    static const struct { u16 from, map, to; } ways[] = {{0x12, 10, 0x5E}, {0x1F, 11, 0x62}, {0x47, 12, 0x66}, {0x2F, 13, 0x6A}, {0x38, 14, 0x6E}};
    int i = 0;
    while (i < 4 && ways[i].from != MapPlace) i++;
    MapNumber = ways[i].map;
    MapPlace = ways[i].to;
    TextFlags &= ~TEXT_SENT;
    TalkWait = 1;
}
NATIVE(0xB49F61, start_way_to_lost_world, RTS, 0)
{
    active_kong(); other_kong();
    ASSUME(MapNumber - 1u < 15);
    cpu.db = 0xB4;
    bool carry = MapPlace == 0x12 || MapPlace == 0x1F || MapPlace == 0x47 || MapPlace >= 0x2F;        /* left over from the search */
    start_way_to_lost_world();
    say_last_word(text_list(0x01D4, 0xFDC2), carry);
}
NATIVE(0xB4A00D, way_step_1, RTS, 0) { active_kong(); other_kong(); last_word(); text_leaves_screen(); button_leaves(); when_they_stand_jump(jump_onto_klubbas_way, 0xA02D); }
NATIVE(0xB4A02D, way_step_2, RTS, 0) { active_kong(); other_kong(); text_leaves_screen(); button_leaves(); when_they_are_gone_shoot(0xA088); }
NATIVE(0xB4A088, way_step_3, RTS, 0) { text_leaves_screen(); button_leaves(); when_time_is_over_leave(); }

/* -- goodbye -- */

static void start_goodbye(void (*action)(u16), u16 step, u16 texts, bool carry)
{
    both(action, ActiveKong, OtherKong);
    start_step(step);
    TalkWait = 1;
    if (step == STEP_GOODBYE) TextFlags &= ~TEXT_SENT;  /* forgotten for Klubba; it is clear anyway */
    TalkTexts = b4(texts + Talker);
    draw_random_text(0, carry);
}
#define TALKER_IS_VALID (Talker <= KLUBBA && !(Talker & 1))
NATIVE(0xB4A840, goodbye_left_slowly, RTS, 0) { active_kong(); other_kong(); ASSUME(TALKER_IS_VALID); cpu.db = 0xB4; start_goodbye(walk_out_left_slowly, STEP_GOODBYE, text_list(0xC551, 0xC867), cpu.c); }    /* never used */
NATIVE(0xB4A98C, goodbye_right, RTS, 0)       { active_kong(); other_kong(); ASSUME(TALKER_IS_VALID); cpu.db = 0xB4; start_goodbye(walk_out_right, STEP_GOODBYE, text_list(0xC551, 0xC867), cpu.c); }
NATIVE(0xB4A9DB, goodbye_left, RTS, 0)        { active_kong(); other_kong(); ASSUME(TALKER_IS_VALID); cpu.db = 0xB4; start_goodbye(walk_out_left, STEP_GOODBYE, text_list(0xC551, 0xC867), cpu.c); }
/* $B4AA2A: Klubba was not paid */
NATIVE(0xB4AA2A, klubba_refuses, RTS, 0)
{
    active_kong(); other_kong();
    ASSUME(TALKER_IS_VALID);
    cpu.db = 0xB4;
    start_goodbye(walk_back_from_klubba, STEP_REFUSED, text_list(0xC547, 0xC85D), cpu.c);
    WayFlags |= 0x0200;
}

/* $B4A87F, $B4AA79: the screen is left when the Kongs are out, when the text is through, or with a button */
static void goodbye_step(u16 frames)
{
    if (KONG_DOES(OtherKong) == KONG_STANDS) {
        FrameRoutine = FRAME_LEAVE;
        if (IS_BRIGHT) { set_brightness(0x810F); return; }
    }
    switch (next_text_step()) {
    case TEXT_IS_NEW:
        send_text(UpperText, TEXT_BUFFER);
        W16(TalkText + 7) = 0x0041;                     /* the menu may have been moved */
        text_is_sent(1);
        start_text_change(1);
        break;
    case TEXT_IS_IN:
        let_text_stay(frames);
        break;
    case TEXT_IS_OUT:
        TextFlags &= ~TEXT_SENT;
        if (FrameRoutine == FRAME_LEAVE) return;
        FrameRoutine = FRAME_LEAVE;
        if (frames == 300 || IS_BRIGHT) set_brightness(0x810F);
        return;
    default:
        break;
    }
    if (PadPressed & BUTTONS_OK && IS_BRIGHT) {
        TalkWait = 1;
        leave_talk();
    }
}
NATIVE(0xB4A87F, goodbye_step, RTS, 0) { other_kong(); goodbye_step(0xFFFF); }
NATIVE(0xB4AA79, refused_step, RTS, 0) { other_kong(); goodbye_step(300); }

/* -- Swanky's quiz: three questions for each line; all three right: a prize -- */
/* A question is 4 words in bank $B4: the text, how many frames it stays, the text with the three answers, the number of the right one. */

static bool question_is_there(void) { return Question >= 0xC55B && Question < 0xCB19; }

/* $B4A391 */
static void start_quiz(void)
{
    start_step(STEP_QUESTION);
    TextFlags &= ~TEXT_SENT;
    u16 lines = b4(text_list(0xC55B, 0xC871) + (MapNumber - 1) * 2);
    W16(0x0666) = lines;
    Question = b4(lines + (MenuLine - 1) * 2);
    QuestionsLeft = 3;
    draw_talk(b4(Question), 0x0800);
    TalkWait = 1;
    split_digits(my_coins());
}
NATIVE(0xB4A391, start_quiz, RTS, 0) { ASSUME(Talker == SWANKY && menu_is_there() && MenuLine - 1u < 3); cpu.db = 0xB4; start_quiz(); }

/* $B4A3EE: the question */
static void question_step(void)
{
    text_leaves_screen();
    switch (next_text_step()) {
    case TEXT_IS_NEW:
        send_lower_text();
        text_is_sent(b4(Question + 2));
        start_lower_text_change(1);
        break;
    case TEXT_IS_IN:
        let_text_stay(1);
        break;
    case TEXT_IS_OUT:
        TextFlags &= ~TEXT_SENT;
        draw_talk(b4(Question + 4), 0x0800);
        TalkStep = STEP_ANSWERS_COME;
        TalkWait = 1;
        return;
    default:
        break;
    }
    button_ends_text();
}
NATIVE(0xB4A3EE, question_step, RTS, 0) { ASSUME(question_is_there()); cpu.db = 0xB4; question_step(); }

/* $B4A483: the three answers; then one is chosen ($B4A4D9, like the menu: $066C is the line) */
static void answers_come_step(void)
{
    text_leaves_screen();
    if (TextFlags & TEXT_SENT) {
        let_text_stay(TalkWait + 1);
        TalkStep = 0xA4D9;
        put_arrow_on_first_line();
    } else {
        send_lower_text();
        text_leaves_screen();
        text_is_sent(b4(Question + 2));
        start_lower_text_change(1);
    }
    button_ends_text();
}
NATIVE(0xB4A483, answers_come_step, RTS, 0) { ASSUME(question_is_there()); cpu.db = 0xB4; answers_come_step(); }

/* $B4A4D9: one of the three answers is chosen, as a line of the menu is: up and down move the arrow, 16 frames a line, a button judges. $066C is the
 * line, $066A how many there are. The step draws the frame by itself and then drops its caller (`pla, rtl`): the frame's own drawing does not follow.
 * So it is no routine by itself here, but a part of step_frame(). */
#define AnswerLine      W16(0x066C)
#define AnswerLines     W16(0x066A)
static void move_answer(void)
{
    W8(0x06B6) += WalkYStep;                            /* y of ArrowPlace */
    if (--W16(0x0668) != 0) return;
    queue_effect(0x0633);
    TextFlags &= ~MENU_MOVES;
    AnswerLine += WalkYStep;
}
static void start_answer_move(u16 step)
{
    TextFlags |= MENU_MOVES;
    WalkYStep = step;
    W16(0x0668) = 16;
    move_answer();
}
static void choose_answer_step(void)
{
    text_leaves_screen();
    if (!(WayFlags & MENU_HAS_ARROW)) {
        WayFlags |= MENU_HAS_ARROW;
        send_to_vram(0, 0xFC14E0, 0x0400);              /* the letters in their first brightness */
        AnswerLines = 3;
        AnswerLine = 1;
        W16(0x066E) = 1;
    }
    if (TextFlags & MENU_MOVES) move_answer();
    else if (PadHeld & MENU_UP) { if (AnswerLine != 1) start_answer_move(-1); }
    else if (PadHeld & MENU_DOWN) { if (AnswerLine != AnswerLines) start_answer_move(1); }
    else if (PadPressed & BUTTONS_OK) {
        WayFlags &= ~MENU_HAS_ARROW;
        TalkStep = 0xA5E7;                              /* judge_step */
    }
    clear_sprites();
    SpriteAt = LAST_SPRITE;
    draw_arrow();
    draw_price();
    run_objects(0xB4A5DE);
    draw_talk_sprites();
}

/* the 16 values TalkStep is ever given */
static bool is_step(u16 a)
{
    static const u16 steps[] = {0xA00D, 0xA02D, 0xA088, STEP_ANSWER, 0xA288, 0xA2A4, 0xA313, 0xA333, 0xA371, STEP_QUESTION, STEP_ANSWERS_COME, 0xA4D9, 0xA5E7, STEP_JUDGED, STEP_GOODBYE, STEP_REFUSED};
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; i++) if (a == steps[i]) return true;
    return false;
}
/* $B49ED7, the frame $8D4E: what a line of the menu does, step by step: the routine in TalkStep */
static void step_frame(void)
{
    begin_talk_frame();
    send_sprites();
    if (TalkStep == 0xA4D9) { call_near(0xB49EEA); choose_answer_step(); returned_near(); return; }     /* it takes that return address off itself (`pla`) */
    if (TalkStep == 0xA288) { call_near(0xB49EEA); go_to_file_menu(); returned_near(); }       /* may leave (c/level_talkleave.c) */
    else { cpu.x = 0x079C; original_at(0xB49EEA, 0xB40000 | TalkStep, RTS); }                  /* one of the steps in this file */
    draw_talk_frame_from(0xB49EED);
}
NATIVE(0xB49ED7, step_frame, RTL_OR_JMP, 0)
{
    active_kong(); other_kong();
    ASSUME(is_step(TalkStep));
    step_frame();
}

/* $B4A5E7 */
static void judge_step(void)
{
    text_leaves_screen();
    text_is_changed();
    TextFlags &= ~TEXT_SENT;
    bool right = b4(Question + 6) == W16(0x066C);
    u16 sound = right ? 0x0634 : 0x065F;
    ASSUME(QueueWrite <= 14);
    bool carry = sound >= EFFECT_QUEUE(QueueWrite);     /* what the random number is made with: left over from queue_effect() */
    queue_effect(sound);
    if (right) {
        TalkTexts = QuestionsLeft == 1 ? text_list(0x0112, 0xFD2C) : text_list(0x0124, 0xFD38);
        WayFlags |= QUIZ_RIGHT;
    } else {
        TalkTexts = text_list(0x0100, 0xFD20);
        WayFlags &= ~QUIZ_RIGHT;
    }
    draw_random_text(0x0800, carry);
    TalkStep = STEP_JUDGED;
    TalkWait = 1;
}
NATIVE(0xB4A5E7, judge_step, RTS, 0) { ASSUME(question_is_there()); cpu.db = 0xB4; judge_step(); }

/* $B4A79F: the prize: 8, 9 or 10 (one, two, three lives, probably; its script is in the list at $FF18CE), thrown up */
static void make_prize(u16 prize)
{
    if (!spawn(rom16(0xFF18CE + prize * 2))) return;
    u16 o = NewObject;
    OBJ_42(o) = prize;
    OBJ_MOVEMENT(o) = 0x1C;
    OBJ_STATE(o) = 3;
    OBJ_YSPEED(o) = 0xF900;
    OBJ_48(o) = 0x2A;
    OBJ_4C(o) = 0x50;
    OBJ_4E(o) = 0x3000;
}
NATIVE(0xB4A79F, make_prize, RTS, 0) { ASSUME(cpu.a - 8u < 3); make_prize(cpu.a); }

static void back_to_menu_from_quiz(void)
{
    text_goes_on_screen();
    ArrowPlace = ArrowKept;
    go_to_menu();
}
/* $B4A673: right or wrong was said: the next question, the prize, or the menu */
static void judged_step(void)
{
    text_leaves_screen();
    if (--TalkWait == 0) {
        if (!(TextFlags & TEXT_SENT)) {
            send_lower_text();
            text_leaves_screen();
            text_is_sent(500);
            start_lower_text_change(1);
            if (WayFlags & QUIZ_RIGHT && QuestionsLeft == 1) {
                make_prize(MenuLine + 7);
                OBJ_X(NewObject) = b4(0xA793 + (MenuLine - 1) * 4);
                OBJ_Y(NewObject) = b4(0xA795 + (MenuLine - 1) * 4);
            }
        } else {
            let_text_stay(1);
            if (!(WayFlags & QUIZ_RIGHT)) { back_to_menu_from_quiz(); return; }
            if (--QuestionsLeft == 0) {
                W16(QUIZ_WON + MapNumber - 1) |= line_bit();
                back_to_menu_from_quiz();
                draw_menu();
                return;
            }
            Question += 8;
            draw_talk(b4(Question), 0x0800);
            TalkStep = STEP_QUESTION;
            TalkWait = 1;
            TextFlags &= ~TEXT_SENT;
            return;
        }
    }
    button_ends_text();
}
NATIVE(0xB4A673, judged_step, RTS, 0)
{
    ASSUME(question_is_there() && Talker == SWANKY && menu_is_there() && MenuLine - 1u < 3 && QuestionsLeft - 1u < 3 && is_object(NewObject));
    cpu.db = 0xB4;
    judged_step();
}
