/* The screen of the saved games: its set-up ($80A5F1), its frame ($80A86C) and the way out of it ($80ABEE). None returns (leave_to, c/game.h).
 * What they draw is c/title_menu.c. docs/title.md, "Saved games". */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define Stereo          W16(0x001E)     /* 0 stereo, 1 mono (probably; draw_stereo shows it) */
#define Window          0x8012          /* in bank $7E: the HDMA table for the window's right edge and the colour window: 7 lines of 3 bytes */
enum { FILE_ADDRESSES = 0x80ABE8 /* 3 words: where the files are in the battery memory */, FILE_LINES = 0x80A866 /* 3 words: where they are in VRAM */,
       SAVE_BUFFER = 0x56CA /* in bank $7E */, MENU_PICTURES = 0xED0000 };
enum { WAIT_FOR_MENU_FRAME = 0x80B0EE /* A: the frame's routine */, FILE_MENU_FRAME = 0xA86C, FILE_MENU_END = 0x80AB76 /* ($20) = A, then the sleep at $80AB78 */, OPEN_PLAYER_CHOICE = 0x8097CD, CONTINUE_GAME = 0x808F04,
       LAST_FRAME_OF_FADE = 0x8201 };
enum { BUTTONS = 0xD0C0 /* B, Y, Start, A, X */ };

static void near(u32 at, u16 to) { original_at(at, 0x800000 | to, RTS); }       /* the original's own return addresses on the stack */
static void far(u32 at, u32 to)  { original_at(at, to, RTL); }
static void effect(u32 at, u16 e) { cpu.a = e; far(at, 0xB58021); }             /* play_effect */
static void unpack_at(u32 at, u32 from) { cpu.x = (u16)from; cpu.y = from >> 16; cpu.a = 0; far(at, 0xBB8D91); }      /* to $7F0000 */
static void to_vram(u32 at, u16 bank, u16 from, u16 size) { cpu.x = bank; cpu.a = from; cpu.y = size; far(at, 0x80895F); }
static void tiles(u32 at, u16 vram, u16 rectangle) { cpu.x = rectangle; cpu.y = MENU_PICTURES >> 16; cpu.a = vram; near(at, 0xAF83); }      /* draw_tiles */
static u16 file_address(u16 file) { return rom16(FILE_ADDRESSES + file * 2); }
static u16 file_line(u16 file)    { return rom16(FILE_LINES + file * 2); }
#define WINDOW(o) W16(0x8012 + (o))

/* $80A5F1. With FM_SAVING (from the Kong Kollege) the game in the save buffer is written into the chosen file first. */
static void open_file_menu(void)
{
    far(0x80A5F1, 0xBB91D9); cpu.db = 0x80;                 /* screen_off */
    near(0x80A5F7, 0x8591);                                 /* VRAM cleared */
    far(0x80A5FA, 0x80858B);                                /* registers reset */
    far(0x80A5FE, 0x808E6A);                                /* the level's memory cleared */
    far(0x80A602, 0x8088AB);                                /* sprites hidden */
    cpu.a = 0x18; far(0x80A609, 0xB5800C);                  /* song $18 */
    if (FileMenuFlags) {
        Tmp32 = file_address(TitleFile); Tmp34 = 0x00B0;
        for (s16 i = 0x2A6; i >= 0; i -= 2) SRAM16(Tmp32 + i) = W16(SAVE_BUFFER + i);
    }
    reg16(0x2105, 0x0001);                                  /* mode 1, 8 pixel tiles */
    reg16(0x212C, 0x0213);                                  /* main: layers 1, 2, sprites; sub: layer 2 */
    reg16(0x210B, 0x0015);                                  /* tiles of layer 1 at $5000, of layer 2 at $1000 */
    reg16(0x2126, 0x8020);                                  /* window 1 from 32 to 128 */
    reg8(0x2125, 0x30);                                     /* ... for the colour window */
    reg8(0x2132, 0xE8);
    reg16(0x2130, 0x4122);
    reg16(0x2107, 0x7C74);                                  /* maps: layer 1 at $7400, layer 2 at $7C00 */
    reg16(0x210D, 0); reg16(0x210D, 0);                     /* 16 bits wide each: BG1VOFS gets a 0, too */
    reg8(0x210E, 0xFF); reg8(0x210E, 0xFF);
    reg8(0x2110, 0xFF); reg8(0x2110, 0xFF);
    reg8(0x210F, 0); reg8(0x210F, 0);
    WINDOW(0) = 0x0028; WINDOW(1) = 0x0000;                 /* 40 lines nothing, then 4 times 40 lines and one line with the edges $02/$81 */
    for (u16 line = 3; line <= 12; line += 3) { WINDOW(line) = 0x0028; WINDOW(line + 1) = 0x8102; }
    WINDOW(15) = 0x0001; WINDOW(16) = 0x8102;
    WINDOW(18) = 0x0000;
    reg16(0x4320, 0x2601);                                  /* HDMA channel 2: two bytes a line to WH0, WH1 */
    reg16(0x4322, Window);
    reg8(0x4324, 0x7E);
    reg8(0x4327, 0);
    cpu.m = cpu.xf = 0;
    unpack_at(0x80A729, MENU_PICTURES | 0x5E3F);
    reg16(0x2116, 0x5000); to_vram(0x80A73C, 0x7F, 0x0000, 0x6000);
    tiles(0x80A749, 0x7428, 0x7507);
    tiles(0x80A755, 0x74C1, 0x7429);
    tiles(0x80A761, 0x7561, 0x7433);
    tiles(0x80A76D, 0x7601, 0x743D);
    if (FileMenuFlags) tiles(0x80A77E, 0x7428, 0x7607);
    else {
        tiles(0x80A78C, 0x76C3, 0x7569);
        near(0x80A78F, 0xAC3C);                             /* draw_language */
        near(0x80A792, 0xAC50);                             /* draw_stereo */
    }
    unpack_at(0x80A79E, 0xEC83A0);
    reg16(0x2116, 0x1000); to_vram(0x80A7B1, 0x7F, 0x0000, 0x8000);
    unpack_at(0x80A7BE, 0xEC7CF0);
    reg16(0x2116, 0x7C00); to_vram(0x80A7D1, 0x7F, 0x0000, 0x0800);
    near(0x80A7D5, 0xAC63);                                 /* draw_files */
    cpu.y = 0; cpu.x = 0x40; cpu.a = 0x3C6E; far(0x80A7E1, 0xBB8089);      /* load_palette_from */
    reg16(0x2116, 0);
    to_vram(0x80A7F1, 0xFB, 0x0180, 0x0080);                /* the first pictures of the two turning coins */
    to_vram(0x80A7FE, 0xFB, 0x0400, 0x0080);
    W16(0x0400) = W16(0x0402) = W16(0x0404) = 0;
    cpu.a = 0x0300; near(0x80A80E, 0x8C32);                 /* set_brightness: fade in */
    regr8(0x4211);
    reg8(0x2103, 0x80);
    reg8(0x420D, 0x01);
    cpu.m = cpu.xf = 0;
    near(0x80A822, 0x8CAC);                                 /* prepare_oam_dma */
    cpu.a = FILE_MENU_FRAME; leave_to(WAIT_FOR_MENU_FRAME);
}
NATIVE(0x80A5F1, open_file_menu, JMP, 0) { ASSUME(!FileMenuFlags || TitleFile < 3); open_file_menu(); }     /* the table of files has 3 */

/* one picture of a turning coin, 4 tiles, every fourth frame */
static void send_coin(u16 frame, u16 from, u16 vram)
{
    if (frame & 3) return;
    u16 picture = ((frame & 0x1C) << 5) + from;
    reg16(0x4312, picture); reg16(0x4318, picture);
    reg16(0x2116, vram);
    reg16(0x4315, 0x0080);
    reg16(0x4310, 0x1801);
    reg8(0x4314, 0xFB);
    reg8(0x420B, 0x02);
}

/* $80AA8C: a button on a line */
static void choose(void)
{
    u16 line = TitleFile;
    switch (line) {
    case 5:                                                 /* erase: on, or off again */
        effect(0x80AB3E, 0x0634);
        if (FileMenuFlags & FM_ERASE) FileMenuFlags &= ~(FM_ERASE | FM_ERASED); else FileMenuFlags = FM_ERASE;
        return;
    case 3:                                                 /* copy: on, or off again */
        effect(0x80AB10, 0x0634);
        if (FileMenuFlags & FM_COPY) FileMenuFlags &= ~(FM_COPY | FM_COPY_FROM | FM_COPIED | FM_DRAW); else FileMenuFlags = FM_COPY;
        return;
    case 4:
        effect(0x80AABB, 0x0634);
        TitleLanguage ^= 1;
        FileMenuFlags = FM_LANGUAGE;
        return;
    case 6:
        effect(0x80AAD4, 0x0634);
        Stereo ^= 1;
        FileMenuFlags = FM_STEREO;
        return;
    }
    if (FileMenuFlags & FM_COPY) {                          /* a file: the one to copy, then the one to copy to */
        if (FileMenuFlags & FM_COPY_FROM) { near(0x80AAB3, 0xABA0); return; }      /* copy_file */
        FileMenuFlags |= FM_COPY_FROM;
        effect(0x80AAF0, 0x0634);
        CopySource = TitleFile;
    } else if (FileMenuFlags & FM_ERASE) {
        effect(0x80AB04, 0x0634);
        near(0x80AB08, 0xAB7B);                             /* erase_file */
    } else {
        effect(0x80AB2F, 0x0634);
        BrightnessFade = 0x820F;                            /* this file: fade out */
    }
}

/* $80ABEE: the screen is dark. A file with a game goes into the save buffer and the game goes on on its map; an empty one asks for the players.
 * Two bytes more are read than open_file_menu writes ($2AA, $2A8). */
static void leave_file_menu(void)
{
    cpu.a = TitleFile; far(0x80ABF1, 0xBBC53A);             /* save_file_is_good: carry */
    cpu.m = cpu.xf = 0;
    if (!cpu.c) leave_to(OPEN_PLAYER_CHOICE);
    Tmp32 = file_address(TitleFile); Tmp34 = 0x00B0;
    for (s16 i = 0x2A8; i >= 0; i -= 2) W16(SAVE_BUFFER + i) = SRAM16(Tmp32 + i);
    cpu.db = 0x80;
    leave_to(CONTINUE_GAME);
}

/* $80A86C */
static void file_menu_frame(void)
{
    static const u32 LINE_ABOVE = 0x80AC20, LINE_BELOW = 0x80AC27, LINE_LEFT = 0x80AC2E, LINE_RIGHT = 0x80AC35;       /* 7 bytes each: where the arrow goes from each line */
    cpu.s = 0x01FF; cpu.m = cpu.xf = 0;
    reg16(0x2102, 0);
    reg16(0x420B, 0x0401);                                  /* the sprites; HDMA channel 2 */
    if (!(FileMenuFlags & (FM_ERASED | FM_COPIED | FM_DRAW | FM_LANGUAGE))) {
        send_coin(FrameCounter, 0x0000, 0x0000);
        send_coin(FrameCounter + 2, 0x0400, 0x0040);
    }
    if (FileMenuFlags & FM_LANGUAGE) { near(0x80A8FC, 0xAC3C); FileMenuFlags &= ~FM_LANGUAGE; }
    if (FileMenuFlags & FM_STEREO)   { near(0x80A90D, 0xAC50); FileMenuFlags &= ~FM_STEREO; }
    bool draw = false;
    if (FileMenuFlags & FM_ERASED) { FileMenuFlags &= ~(FM_ERASE | FM_ERASED); draw = true; }
    else if (FileMenuFlags & FM_DRAW) { FileMenuFlags &= ~(FM_COPY | FM_COPY_FROM | FM_COPIED | FM_DRAW); draw = true; }
    if (draw) {
        FilePointer = file_address(TitleFile); FilePointerBank = 0x00B0;
        cpu.a = file_line(TitleFile); cpu.x = TitleFile; near(0x80A94B, 0xACB6);       /* draw_file */
    }
    if (FileMenuFlags & FM_COPIED) {
        tiles(0x80A965, file_line(TitleFile), 0x7717);      /* an empty line */
        FileMenuFlags |= FM_DRAW;
    }
    reg8(0x2100, Brightness);
    W16(0x20) = 0xF3E6;                                     /* until this frame is through, an NMI only returns (docs/kernel.md) */
    cpu.m = 0; near(0x80A97D, 0x8C3D);                      /* run_fade */
    for (u16 line = 4; line <= 16; line += 3) WINDOW(line) = 0xFF00;           /* no window anywhere */
    if (!(BrightnessFade & 0x8000) && !(FileMenuFlags & FM_SAVING)) {           /* the cursor */
        u16 line = TitleFile, pad = W16(0x0511);            /* the pad's upper byte: right, left, down, up */
        u32 table = pad & 1 ? LINE_RIGHT : pad & 2 ? LINE_LEFT : pad & 4 ? LINE_BELOW : pad & 8 ? LINE_ABOVE : 0;
        if (table) {
            u16 to = rom16(table + line) & 0xFF;
            if (to != TitleFile) { TitleFile = to; effect(0x80A9DA, 0x0633); }
        }
    }
    /* the window shows the line under the arrow; while "copy" or "erase" is on, it blinks */
    if (!(FileMenuFlags & (FM_ERASE | FM_COPY)) || (FrameCounter & 4)) {
        u16 line = TitleFile;
        if      (line == 4) WINDOW(3 + 0x0D) = 0x8000;      /* language: left half of the fifth band */
        else if (line == 6) WINDOW(3 + 0x0D) = 0xFF80;      /* stereo: right half */
        else if (line == 5) WINDOW(3 + 0x0A) = 0x8000;      /* erase: left half of the fourth band */
        else if (line == 3) WINDOW(3 + 0x0A) = 0xFF80;      /* copy: right half */
        else { Tmp32 = line; WINDOW(3 + (u16)(line * 3 + 1)) = 0x0000; }       /* a file: its whole band */
    }
    if ((FileMenuFlags & FM_COPY) && (FrameCounter & 8)) {
        WINDOW(13) = 0xFF80;
        if (FileMenuFlags & FM_COPY_FROM) WINDOW(3 + (u16)(CopySource * 3 + 1)) = 0x0000;
    }
    if ((FileMenuFlags & FM_ERASE) && (FrameCounter & 8)) WINDOW(13) = 0x8000;
    if ((PadPressed & BUTTONS) && BrightnessFade == 0x000F) choose();
    cpu.m = cpu.xf = 0;
    near(0x80AB58, 0xB061);                                 /* read_menu_pads */
    FrameCounter++;
    if (BrightnessFade == LAST_FRAME_OF_FADE) {
        if (!FileMenuFlags) leave_file_menu();
        far(0x8090BB, 0xBB91D9);                            /* $8090BB, after saving: screen off, back into the Kong Kollege's talk */
        W16(0x0689) = 0x0006;
        cpu.a = 0x8D02; leave_to(WAIT_FOR_FRAME_DB);
    }
    near(0x80AB70, 0x8CAC);                                 /* prepare_oam_dma */
    cpu.a = FILE_MENU_FRAME; leave_to(FILE_MENU_END);
}
NATIVE(0x80A86C, file_menu_frame, JMP, 0)
{
    ASSUME(TitleFile < 7);                                  /* 3 files and 4 lines; the tables of the arrow's ways have 7 entries */
    ASSUME(!(FileMenuFlags & FM_COPY_FROM) || CopySource < 3);
    file_menu_frame();
}
