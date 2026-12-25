/* The talk screen without a menu: Cranky's words after the island has sunk and after the last level of the lost world, and the list of ranks.
 * The frame $8CD9 jumps to LastTalkFrame ($067D): a set-up first ($B48DFA, $B49126, $B4BEEF; each ends the frame by itself, leave_to), then the frame of
 * the texts ($B48E6C). That one shows TalksLeft texts of the list TalkTexts; when they are through and the picture is dark, AfterStory ($067F) follows.
 * On the list of ranks (TalkFlags & RANKS_SHOWN) four heads stand in the order of their large coins, and two of the texts depend on the rank that was
 * reached ($0670: 1 the best ... 4). docs/shop.md, "Texts without a menu". */
#include "shop.h"
#include "kernel.h"
#include "level.h"
#include "loader.h"
#include "scene.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)         /* Brightness and FadeStep as one word */
#define NextMode        W16(0x0024)
#define FallScene       W16(0x08FE)
#define KeptFlags       W16(0x0676)         /* GameFlags and the Kong who was played, while Cranky has both Kongs before him */
#define KeptKong        W16(0x0660)
#define ShakeWait       W16(0x0652)         /* after the last level the picture shakes: frames to the next jolt */
enum { STORY_SHAKES = 0x0800, SHAKE_DOWN = 0x0008, STORY_LEFT_OVER = 0x0040 };     /* TalkFlags */
enum { SECOND_KONG_THERE = 0x4000 };        /* GameFlags */
enum { STORY_AFTER_ISLAND = 0x8DFA, STORY_FRAME = 0x8E6C, STORY_UNUSED = 0x90D9, STORY_AFTER_LAST_LEVEL = 0x9126, OPEN_RANKS = 0xBEEF };    /* LastTalkFrame */
enum { RANKS_AFTER_ENDING = 0x9043, RANKS_AFTER_LAST_LEVEL = 0x9188, AFTER_UNUSED = 0x9122 };  /* AfterStory, with AFTER_ENDING, AFTER_LAST_LEVEL, AFTER_RANKS of shop.h */
enum { RANK_HEADS = 0xBED1 /* 4 of 8 bytes: x, y, picture, coins */, HEAD_PICTURE = 4, HEAD_COINS = 6 };
enum { MODE_SAVED_MAP = 0x87D9, FRAME_OF_MODE = 0x8608, OPEN_CAST = 0x8087B9, OPEN_SECOND_ENDING = 0x809F85 };

static u16 b4(u16 at) { return rom16(0xB40000 | at); }

/* $B49080 */
static void draw_story_text(void)
{
    u16 at = TalkTexts;
    if ((TalksLeft == 3 || (AfterStory != AFTER_ENDING && TalksLeft == 1)) && TalkFlags & RANK_COUNTS) {
        at += (RankReached - 1) * 2;
        if (AfterStory == AFTER_ENDING) TalkTexts = text_list(0x8456, 0xFCDE);
    }
    draw_talk(rom16(0xF70000 | at), 0);
}
NATIVE(0xB49080, draw_story_text, RTS, 0) { cpu.db = 0xB4; draw_story_text(); }

/* $B48FF4: a text is out */
static void next_story_text(void)
{
    TextFlags &= ~TEXT_SENT;
    if (--TalksLeft != 0) {
        TalkWait = 1;
        TextFlags &= ~(TEXT_STAYS | TEXT_CHANGED);
        TalkTexts += 2;
        draw_story_text();
    } else if (AfterStory == AFTER_RANKS && !(PadPressed & BUTTONS_OK)) {
        reg16(0x212C, 0x0011);                          /* the text goes, the heads stay until a button is pressed */
    } else if (IS_BRIGHT) {
        set_brightness(0x810F);
    }
}
NATIVE(0xB48FF4, next_story_text, RTS, 0) { cpu.db = 0xB4; next_story_text(); }

/* $B4BEB4 */
static void show_ranks(void)
{
    set_brightness(0x810F);
    WayFlags |= LEAVE_FOR_RANKS;
    LastTalkFrame = 0xBEEF;                             /* $B4BEEF: sets the list up */
    AfterStory = AFTER_RANKS;
}
NATIVE(0xB4BEB4, show_ranks, RTS, 0) { show_ranks(); }

/* $B4BE96: on the map, when a rank was passed */
static void show_new_rank(void)
{
    show_ranks();
    TalkFlags |= RANKS_SHOWN | RANK_COUNTS;
    TalksLeft = 2;
    RankTexts = text_list(0x845C, 0xFCE4);
}
NATIVE(0xB4BE96, show_new_rank, RTS, 0) { show_new_rank(); }

/* the heads: 4 entries of 8 bytes at $B4BED1: x, y, picture, coins */
static void put_head(u16 head, u16 object) { OBJ_X(object) = b4(head); OBJ_Y(object) = b4(head + 2); }
NATIVE(0xB4C0E9, put_head, RTS, X | Y) { ASSUME(is_object(cpu.y) && cpu.x >= 0x8000 && cpu.x < 0xFFF0); put_head(cpu.x, cpu.y); }
NATIVE(0xB4C0F6, next_head, RTS, X | Y) { cpu.x += 8; }
/* $B4C0FD: where its number is, as a sprite's y << 8 | x */
static u16 place_of_number(u16 object) { return (OBJ_Y(object) + 9) << 8 | (OBJ_X(object) & 0xFF); }
NATIVE(0xB4C0FD, place_of_number, RTS, A | X | Y) { ASSUME(is_object(cpu.y)); cpu.a = place_of_number(cpu.y); }

/* ---- the set-ups ---------------------------------------------------------------------------------------------- */

/* Cranky's screen with both Kongs and the first of `texts` texts */
static void open_story(u16 texts, u16 list, u16 after)
{
    Talker = CRANKY;
    set_up_talk();
    kongs_come_in(CRANKY);
    make_talk_objects(CRANKY);
    put_kongs_at_entrance();
    TalksLeft = texts;
    TalkTexts = list;
    draw_story_text();
    LastTalkFrame = STORY_FRAME;
    AfterStory = after;
    set_brightness(0x0100);
    TalkWait = 1;
}
static void show_both_kongs(void)
{
    GameFlags |= SECOND_KONG_THERE;
    set_active_kong(0);
}
static void end_frame(void) { cpu.m = cpu.xf = 0; leave_to(END_OF_TALK_FRAME); }

/* $B48DFA: after K. Rool has fallen and the island has sunk (c/level_mapframes.c, fall_frame): the game is won. Six texts, then the list of ranks */
static void cranky_after_island(void)
{
    screen_off();
    Met |= GAME_WON;
    TalkFlags &= ~STORY_LEFT_OVER;
    KeptKong = ActiveKongIndex;
    KeptFlags = GameFlags;
    show_both_kongs();
    open_story(6, text_list(0x00B6, 0xFCCA), RANKS_AFTER_ENDING);
    end_frame();
}
NATIVE(0xB48DFA, cranky_after_island, JMP, 0) { cranky_after_island(); }

/* $B490D9: four other texts, then the game starts anew. Only the staff roll names it, for a character its text does not have (docs/shop.md). Never seen running */
static void unused_story(void)
{
    open_story(4, text_list(0x00C2, 0xFCF0), AFTER_UNUSED);
    end_frame();
}
NATIVE(0xB490D9, unused_story, JMP, 0) { unused_story(); }
/* $B49122 */
NATIVE(0xB49122, after_unused_story, JMP, 0) { leave_to(RESTART); }

/* $B49126: after K. Rool was beaten in the lost world (open_new_ways, c/level_report.c): two texts while the picture shakes, then the list of ranks.
 * Oddity of the original: it does not keep GameFlags and the Kong as $B48DFA does, but $B49188 puts both back: from what the last talk screen left in
 * $0676 (the wait before its fade, 0 by then) and $0660 */
static void cranky_after_last_level(void)
{
    show_both_kongs();
    open_story(2, text_list(0x00CA, 0xFCF8), RANKS_AFTER_LAST_LEVEL);
    ShakeWait = 1;
    TalkFlags |= STORY_SHAKES;
    end_frame();
}
NATIVE(0xB49126, cranky_after_last_level, JMP, 0) { cranky_after_last_level(); }

/* $B4BEEF: the list of ranks. Three heads are objects; each stands on the next place of the table while it has more coins than the player, then comes the
 * player. If he is not the last, the heads behind him move down and the third one is not shown.
 * Bug of the original: the heads behind the player get their picture ($42) from their own field 4 and not from the table (`lda $0004,y` for `,x`). */
static void open_ranks(void)
{
    static const u16 HEAD[3] = {0x066A, 0x0668, 0x066C}, NUMBER[3] = {0x07A8, 0x07AA, 0x07AC};      /* the three objects; where each one's number is drawn */
    reg8(0x4200, 0);
    forget_objects();
    WayFlags &= ~LEAVE_FOR_RANKS;
    TalkFlags |= RANKS_SHOWN;
    load_palette_from(0x6682, 4, 0xF0);
    load_palette(0x00AA, 4, 0xE0);
    TalkTexts = RankTexts;
    if (AfterStory != AFTER_ENDING && AfterStory != AFTER_LAST_LEVEL) play_song(0x19);
    screen_off();
    clear_vram();
    clear_sprites();
    reset_kongs();
    cpu.db = 0xB4;
    reset_scroll();
    copy_line_table();
    reg16(0x4310, 0x1202);                              /* channel 1: BG3VOFS from the table of lines, as on every talk screen */
    reg16(0x4312, TalkText);
    reg8(0x4314, 0);
    reg8(0x4317, 0);
    u32 place = 0xB40000 | talk_place(CRANKY);
    UpperText = rom16(place + TP_UPPER);
    LowerText = rom16(place + TP_LOWER);
    reg16(0x2102, 0);
    reg16(0x2100, 0x0080);
    W16(0x00CC) = 0xB4B4;                               /* the bank of the pointer $CB, and a byte more */
    load_tiles(0x39);
    load_registers(0x38);
    load_palette_from(0x402E, 32, 0);
    set_brightness(0x0100);
    KeptKong = ActiveKongIndex;
    ActiveKongIndex = 0;
    cpu.x = 0x0020;                                     /* still the 32 of the palette; place_kongs (c/kernel_start.c) marks a word with it by a slip */
    put_kongs_in();
    OBJ_VISIBLE(OtherKong) = 0xC000;
    make_talk_objects(CRANKY);
    OBJ_ATTR(NewObject) &= ~0x4000;                     /* the last of them looks the other way */
    OBJ_X(NewObject) = 0x1C; OBJ_Y(NewObject) = 0xC3;
    spawn(spawn_script(0x0168)); W16(HEAD[1]) = NewObject;
    spawn(spawn_script(0x0166)); W16(HEAD[0]) = NewObject;
    spawn(spawn_script(0x016C)); W16(HEAD[2]) = NewObject;

    u16 coins = HeroCoins != 0 ? HeroCoins - 1 : 0, at = RANK_HEADS, rank = 1;
    for (; rank < 4 && coins < b4(at + HEAD_COINS); rank++, at += 8) {
        u16 head = W16(HEAD[rank - 1]);
        put_head(at, head);
        W16(head + 0x42) = b4(at + HEAD_PICTURE);
        W16(NUMBER[rank - 1]) = place_of_number(head);
    }
    put_head(at, ActiveKong);
    W16(0x07AE) = place_of_number(ActiveKong);
    RankReached = rank;
    if (rank == 4) W16(0x066E) = b4(at + HEAD_PICTURE);
    else {
        for (u16 behind = rank; behind < 3; behind++) {
            u16 head = W16(HEAD[behind - 1]);
            at += 8;
            put_head(at, head);
            W16(head + 0x42) = W16(head + 4);           /* the bug */
            W16(NUMBER[behind - 1]) = place_of_number(head);
        }
        OBJ_VISIBLE(W16(HEAD[2])) = 0xC000;
    }
    TextFlags &= ~TEXT_SENT;
    draw_story_text();
    TalkWait = 100;
    LastTalkFrame = STORY_FRAME;
    set_active_kong(KeptKong != 0);
    end_frame();
}
NATIVE(0xB4BEEF, open_ranks, JMP, 0) { active_kong(); other_kong(); open_ranks(); }

/* ---- what follows the texts ------------------------------------------------------------------------------------- */

static void put_back_kong(void)
{
    GameFlags = KeptFlags;
    ActiveKongIndex = KeptKong;
    FrameRoutine = FRAME_LAST_TALK;
    LastTalkFrame = OPEN_RANKS;
}
/* $B49043: after the ending: the list with four texts, then the game is saved and the cast comes */
static void ranks_after_ending(void)
{
    put_back_kong();
    AfterStory = AFTER_ENDING;
    TalkFlags |= RANK_COUNTS;
    TalksLeft = 4;
    RankTexts = text_list(0x844E, 0xFCD6);
}
/* $B49188: after the last level: the list with two texts, then the game is saved and the second ending comes */
static void ranks_after_last_level(void)
{
    put_back_kong();
    AfterStory = AFTER_LAST_LEVEL;
    TalkFlags |= RANKS_SHOWN | RANK_COUNTS;
    TalksLeft = 2;
    RankTexts = text_list(0x845C, 0xFCE4);
}
/* $B4C139 */
static void save_after_ending(void)
{
    screen_off();
    MapState &= ~0x0010;                                /* K. Rool has fallen */
    FallScene = 0;
    save_game();
    cpu.m = cpu.xf = 0;
    leave_to(OPEN_CAST);
}
NATIVE(0xB4C139, save_after_ending, JMP, 0) { save_after_ending(); }
/* $B491C5 */
static void save_after_last_level(void)
{
    beat_next_rank();
    FallScene = 0;
    screen_off();
    save_game();
    cpu.m = cpu.xf = 0;
    leave_to(OPEN_SECOND_ENDING);
}
NATIVE(0xB491C5, save_after_last_level, JMP, 0) { save_after_last_level(); }
/* $B4C14E: the list was asked for on the map, or a rank was passed: back to the map, and the Kongs stay where they are */
static void ranks_to_map(void)
{
    WayFlags |= NO_WALK;
    RoadPoint = MapPlaceNext = 0;
    if (MapNumber == 0) IslandPlace = MapPlace;
    clear_talk_state();
    NextMode = MODE_SAVED_MAP;
    cpu.m = cpu.xf = 0; cpu.a = FRAME_OF_MODE; leave_to(WAIT_FOR_FRAME_DB);
}
NATIVE(0xB4C14E, ranks_to_map, JMP, 0) { ranks_to_map(); }

/* ---- the frame ------------------------------------------------------------------------------------------------ */

/* $B48F79: the frame's sprites: on the list the coins of the three ranks and the player's, each beside its head */
static void draw_story_frame(void)
{
    clear_sprites();
    SpriteAt = LAST_SPRITE;
    if (TalkFlags & RANKS_SHOWN) {
        split_digits(rom16(0xB4BED7)); draw_hero_coins(W16(0x07A8));
        split_digits(rom16(0xB4BEDF)); draw_hero_coins(W16(0x07AA));
        if (RankReached == 4) { split_digits(rom16(0xB4BEE7)); draw_hero_coins(W16(0x07AC)); }
        split_digits(HeroCoins); draw_hero_coins(W16(0x07AE));
    }
    run_objects(0xB48FDD);
    u8 db = cpu.db;                                     /* the objects leave another data bank behind, as in draw_talk_frame */
    ASSUME(!(cpu.db & 0x40));
    sort_sprites();
    cpu.db = db;
    draw_talk_sprites();
}
NATIVE(0xB49043, ranks_after_ending, RTL, 0) { ranks_after_ending(); draw_story_frame(); }
NATIVE(0xB49188, ranks_after_last_level, RTL, 0) { ranks_after_last_level(); draw_story_frame(); }

static bool is_after_story(u16 a)
{
    return a == RANKS_AFTER_ENDING || a == RANKS_AFTER_LAST_LEVEL || a == AFTER_ENDING || a == AFTER_LAST_LEVEL || a == AFTER_RANKS || a == AFTER_UNUSED;
}
/* $B48E6C: a text is sent, comes, stays 600 frames, goes, and the next one is made. On the list that was asked for a button ends the texts. Dark: on to AfterStory */
static void story_frame(void)
{
    cpu.db = 0xB4;
    send_sprite_tiles();
    upload_next_palette();
    bool text_is_out = false;
    if (--TalkWait == 0) {
        if (!(TextFlags & TEXT_SENT)) {
            send_text(UpperText, TEXT_BUFFER);
            text_is_sent(1);
            start_text_change(1);
        } else {
            text_is_changed();                          /* at once: the slow change is jumped over (docs/shop.md, Bugs) */
            TalkWait++;
            if (TextFlags & TEXT_STAYS) text_is_out = true;
            else let_text_stay(600);
        }
    }
    if (text_is_out) {
        send_sprites();
        next_story_text();
    } else {
        if ((TalkFlags & RANKS_SHOWN) && AfterStory == AFTER_RANKS && (PadPressed & BUTTONS_OK)) {
            TalksLeft = 1;
            next_story_text();
        }
        run_fade();
        send_sprites();
        if ((TalkFlags & STORY_SHAKES) && --ShakeWait == 0) {
            ShakeWait = 3;
            TalkFlags ^= SHAKE_DOWN;
            reg8(0x210E, TalkFlags & SHAKE_DOWN ? 3 : 0);
            reg8(0x210E, 0);
        }
        if (BrightnessFade == 0) {
            TalkFlags &= ~(STORY_SHAKES | RANKS_SHOWN);
            switch (AfterStory) {
            case RANKS_AFTER_ENDING:     ranks_after_ending(); break;
            case RANKS_AFTER_LAST_LEVEL: ranks_after_last_level(); break;
            default:                     leave_to(0xB40000 | AfterStory);
            }
        }
    }
    draw_story_frame();
}
NATIVE(0xB48E6C, story_frame, RTL_OR_JMP, 0) { ASSUME(is_after_story(AfterStory)); story_frame(); }

/* $B4BE60: `jmp ($067D)`, called by the frame $8CD9 */
static void last_talk_frame(void)
{
    if (LastTalkFrame == STORY_FRAME) story_frame();
    else leave_to(0xB40000 | LastTalkFrame);
}
NATIVE(0xB4BE60, last_talk_frame, RTL_OR_JMP, 0)
{
    ASSUME(LastTalkFrame == STORY_FRAME || LastTalkFrame == STORY_AFTER_ISLAND || LastTalkFrame == STORY_AFTER_LAST_LEVEL || LastTalkFrame == OPEN_RANKS || LastTalkFrame == STORY_UNUSED);
    if (LastTalkFrame == STORY_FRAME) ASSUME(is_after_story(AfterStory));
    last_talk_frame();
}
