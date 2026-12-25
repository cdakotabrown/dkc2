/* The choice of players, with the two hidden lines behind it (the songs, the codes): set-up ($8097CD, $8099A7) and frame ($8099C3).
 * None returns (leave_to, c/game.h). docs/title.md, "Choice of players". */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define Line            TwoPlayerMode   /* 0 one player, 1 team, 2 contest; 3 the songs, 4 the codes */
#define MenuY           W16(0x17C0)     /* how far the lines are pushed up (the level's CameraY) */
#define MenuYPart       W16(0x17C2)     /* ... its 65536ths */
#define DownPresses     W16(0x0036)     /* "down" on the last line, five of them open the next hidden line */
#define DownTime        W16(0x0038)     /* frames since the last of them: 32, or another button, start the count anew */
#define CodeAt          0x003A          /* two words: how far each of the two codes is typed, times 2 */
#define Song            W16(0x0084)     /* the song chosen on the songs' line, 0 = none yet */
#define WINDOW(o)       W16(0x8012 + (o))   /* in bank $7E: the HDMA table of the colour window, 3 bytes a band */
enum { CODES = 0x809E75 /* two codes of 8 buttons, words */, MENU_PICTURES = 0xEC0000 };
enum { PLAYER_CHOICE_AGAIN = 0x8099A7, PLAYER_CHOICE_FRAME = 0x99C3, WAIT_FOR_MENU_FRAME = 0x80B0EE,
       FRAME_END = 0x809C90 /* `bne` after the comparison with $8201: the new game ($808EEA) or the sleep at $809C96 */ };
enum { UP = 0x0800, DOWN = 0x0400, LEFT = 0x0200, BUTTONS = 0xD0C0 };

static void near(u32 at, u16 to) { original_at(at, 0x800000 | to, RTS); }       /* the original's own return addresses on the stack */
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void effect(u32 at, u16 e) { cpu.a = e; far(at, 0xB58021); }
static void song_part(u32 at, u16 part) { reg8(0x4200, 0x01); cpu.m = 0; cpu.a = part; far(at, 0xB5800F); }
static void picture(u32 at, u16 from, u16 vram, u16 size)       /* unpacked to $7F0000, then to VRAM */
{
    cpu.x = from; cpu.y = MENU_PICTURES >> 16; cpu.a = 0; far(at, 0xBB8D91);
    reg16(0x2116, vram); cpu.x = 0x7F; cpu.a = 0; cpu.y = size; far(at + 0x13, 0x80895F);
}

/* $8097CD */
static void open_player_choice(void)
{
    far(0x8097CD, 0xBB91D9); cpu.db = 0x80;                 /* screen_off */
    near(0x8097D3, 0x8591);                                 /* VRAM cleared */
    far(0x8097D6, 0x80858B);                                /* registers reset */
    far(0x8097DA, 0x808E6A);                                /* the level's memory cleared */
    far(0x8097DE, 0x8088AB);                                /* sprites hidden */
    Codes = 0;
    for (s16 i = 0x1E; i >= 0; i -= 2) W16(0x32 + i) = 0;
    reg16(0x2105, 0x0001);
    reg16(0x212C, 0x0213);
    reg16(0x210B, 0x0014);
    reg16(0x2126, 0xFF68);                                  /* window 1 from 104 to 255 */
    reg8(0x2125, 0x30);
    reg8(0x2132, 0xE8);
    reg16(0x2130, 0x4100);
    reg16(0x2107, 0x7C76);
    reg16(0x210D, 0); reg16(0x210D, 0);                     /* 16 bits wide each: BG1VOFS gets a 0, too */
    reg8(0x210E, 0xFF); reg8(0x210E, 0xFF);
    reg8(0x2110, 0xFF); reg8(0x2110, 0xFF);
    reg8(0x210F, 0); reg8(0x210F, 0);
    WINDOW(0) = 0x004F; WINDOW(1) = 0x0122;                 /* 79 lines; then bands of 64, 80 and 80 lines and one line */
    WINDOW(3) = 0x0040; WINDOW(4) = 0x8102;
    WINDOW(6) = 0x0050; WINDOW(7) = 0x8102;
    WINDOW(9) = 0x0050; WINDOW(10) = 0x8102;
    WINDOW(12) = 0x0001; WINDOW(13) = 0x8102;
    WINDOW(15) = 0x0000;
    reg16(0x4320, 0x3001);                                  /* HDMA channel 2: two bytes a line to CGWSEL, CGADSUB */
    reg16(0x4322, 0x8012);
    reg8(0x4324, 0x7E);
    reg8(0x4327, 0);
    cpu.m = cpu.xf = 0;
    picture(0x8098AF, 0x83A0, 0x1000, 0x6000);
    picture(0x8098CF, 0x4D40, 0x4000, 0x8000);
    reg16(0x2116, 0x0020); cpu.x = 0xFC; cpu.a = 0x0660; cpu.y = 0x1E00; far(0x8098F5, 0x80895F);
    picture(0x809902, 0x7CF0, 0x7C00, 0x0800);
    cpu.a = 0x7400; near(0x80991C, 0xB109);                 /* clear_tile_map */
    cpu.a = 0x7800; near(0x809922, 0xB109);
    picture(0x80992E, 0x4749, 0x7420, 0x0680);
    picture(0x80994E, 0x4AAD, 0x7780, 0x0240);
    picture(0x80996E, 0x4C1C, 0x78C0, 0x01C0);
    cpu.y = 0; cpu.x = 0x40; cpu.a = 0x3C6E; far(0x80998E, 0xBB8089);      /* load_palette_from */
    cpu.y = 0x80; cpu.x = 0x04; cpu.a = 0x00AA; far(0x80999B, 0xBB807F);   /* load_palette */
    Song = 0;
    cpu.a = 0x0300; near(0x8099A4, 0x8C32);                 /* set_brightness: fade in */
    cpu.m = cpu.xf = 0;
    leave_to(PLAYER_CHOICE_AGAIN);
}
NATIVE(0x8097CD, open_player_choice, JMP, 0) { open_player_choice(); }

/* $8099A7: also after a song was chosen, which may take longer than a frame */
static void player_choice_again(void)
{
    DownPresses = 0;
    regr8(0x4211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 0x01);
    cpu.m = cpu.xf = 0;
    near(0x8099BA, 0x8CAC);                                 /* prepare_oam_dma */
    cpu.a = PLAYER_CHOICE_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x8099A7, player_choice_again, JMP, 0) { player_choice_again(); }

/* leaving the songs' line stops the song chosen there */
static void leave_songs_line(u32 at_song, u32 at_effect, s16 by)
{
    song_part(at_song, 0x0018);
    Song = 0;
    Line += by;
    effect(at_effect, 0x0633);
    leave_to(PLAYER_CHOICE_AGAIN);
}

/* one of the two codes on the last line: 8 buttons in a row; a wrong one starts it anew.
 * $3A and $3C are scratch of other routines, too: what is there on the songs' line is taken as a place in the code, beyond its 8 words */
static void type_code(u16 which, u32 at_effect)
{
    if (Line != 4 || (Codes & (1 << which))) return;
    u16 at = W16(CodeAt + which * 2);
    if (!PadPressed1) return;
    if (!(PadPressed1 & rom16(CODES + which * 0x10 + at))) { W16(CodeAt + which * 2) = 0; return; }
    if ((W16(CodeAt + which * 2) += 2) != 0x10) return;
    effect(at_effect, 0x0505);
    Codes |= 1 << which;
    reg8(0x2100, 0);                                        /* a dark frame */
    cpu.m = 0;
}

/* $8099C3 */
static void player_choice_frame(void)
{
    cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    reg16(0x420B, 0x0401);                                  /* the sprites; HDMA channel 2 */
    reg8(0x210E, MenuY - 1); reg8(0x210E, (u16)(MenuY - 1) >> 8);
    reg8(0x2100, Brightness);
    cpu.m = 0;
    near(0x8099E9, 0x8C3D);                                 /* run_fade */
    FrameCounter++;
    near(0x8099EE, 0xB061);                                 /* read_menu_pads */
    near(0x8099F1, 0x8CAC);                                 /* prepare_oam_dma */
    for (u16 band = 1; band <= 13; band += 3) WINDOW(band) = 0x4102;           /* all lines dark */
    if (!(BrightnessFade & 0x8000)) {                       /* not while fading out */
        bool moved_down = false;
        if ((PadPressed1 & UP) && Line != 0) {
            if (Line == 3 && Song) leave_songs_line(0x809A36, 0x809A42, -1);
            effect(0x809A4C, 0x0633);
            Line--;
        }
        if ((PadPressed1 & DOWN) && Line < 2) {
            Line++;
            effect(0x809A69, 0x0633);
            moved_down = true;
        }
        if (!moved_down) {
            if (++DownTime == 0x20 || (PadPressed1 & ~DOWN)) DownPresses = DownTime = 0;
            if (Line >= 2 && (PadPressed1 & DOWN)) {
                DownPresses++; DownTime = 0;
                if (DownPresses == 5) {
                    DownPresses = 0;
                    if (Line != 4) {
                        if (Line == 3 && Song) leave_songs_line(0x809ABF, 0x809ACB, 1);
                        effect(0x809AD5, 0x0633);
                        Line++;
                    }
                }
            }
        }
    }
    /* the lines slide: an eighth of the way that is left, each frame */
    u16 goal = Line == 3 ? 0x48 : Line < 3 ? 0 : 0x90;
    s32 step = (s32)(s16)(goal - MenuY) * 0x2000;           /* three arithmetic shifts to the right through 32 bits */
    Tmp32 = (u16)step; Tmp34 = (u16)(step >> 16);
    u32 part = (u32)MenuYPart + Tmp32;
    MenuYPart = part;
    MenuY = MenuY + Tmp34 + (part >> 16);
    /* the window's table begins with the band that is at the top now */
    if (MenuY < 0x4F)      { W8(0x8012) = 0x4F - MenuY; W8(0x8015) = 0x40; W8(0x8018) = 0x50; reg16(0x4322, 0x8012); }
    else if (MenuY < 0x8F) { W8(0x8015) = 0x8F - MenuY; W8(0x8018) = 0x50; reg16(0x4322, 0x8015); }
    else                   { W8(0x8018) = 0xDF - MenuY; reg16(0x4322, 0x8018); }
    cpu.m = 0;
    type_code(0, 0x809BAD);
    type_code(1, 0x809BED);
    Tmp32 = Line;
    WINDOW((u16)(Line * 3 + 1)) = 0x0120;                   /* the chosen line is bright */
    if ((PadPressed1 & BUTTONS) && Line < 3 && BrightnessFade == 0x000F) {
        BrightnessFade = 0x820F;
        effect(0x809C34, 0x0634);
    }
    far(0x809C38, 0x8088AB);                                /* sprites hidden */
    if (Line == 3) {
        near(0x809C44, 0x9DE2);                             /* draw_song_name */
        bool chosen = true;
        if (PadPressed1 & LEFT) { if ((s16)--Song <= 0) Song = 0x1F; }
        else if (PadPressed1 & (BUTTONS | 0x0100)) { if (++Song >= 0x20) Song = 1; }
        else chosen = false;
        if (chosen) {
            song_part(0x809C83, Song == 0x0F ? 0x030F : Song);
            leave_to(PLAYER_CHOICE_AGAIN);
        }
    }
    cpu.m = cpu.xf = 0;
    cpu.z = BrightnessFade == 0x8201;                       /* the last frame of the fade: the new game */
    leave_to(FRAME_END);
}
NATIVE(0x8099C3, player_choice_frame, JMP, 0)
{
    ASSUME(Line < 5);                                       /* five lines */
    player_choice_frame();
}
