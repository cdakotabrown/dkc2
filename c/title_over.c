/* Two screens that are modes of the kernel's frame ($808608): "game over" ($80FA7C, $80FAC0) and the frame of the cast in the ending ($80F482;
 * its set-up is set_up_credits in c/title_credits.c). None returns (leave_to, c/game.h). docs/title.md. */
#include "title.h"
#include "kernel.h"
#include "loader.h"
#include "sound.h"

#define BrightnessFade  W16(0x0512)     /* Brightness and FadeStep as one word */
#define CastScroll      W16(0x17B8)     /* layer 2 across, behind the cast */
#define CastList        W16(0x007A)     /* 24 bits: the next entry of the cast's list: frames to wait, script of the thing to make, a number for $7E */
#define CastNumber      W16(0x007E)
#define CastLight       W16(0x0080)     /* goes up by $200 a frame while fewer than 16 frames are left, down otherwise; $2000 at each new entry */
#define CastWait        W16(0x0084)
#define LastTalkFrame   W16(0x067D)
enum { SINE = 0xB3F4D8 /* 256 words */ };
enum { GAME_OVER_FRAME = 0xFAC0, AFTER_GAME_OVER = 0xBBBEA0 /* c/level_leave.c */ };
enum { MDMAEN = 0x420B, INIDISP = 0x2100, OBSEL = 0x2101, BG1HOFS = 0x210D, BG1VOFS = 0x210E, BG2HOFS = 0x210F, BG2VOFS = 0x2110, COLDATA = 0x2132 };

static void clear_vram(void)      { original(0x8085B5, RTL); }      /* kernel_start.c */
static void reset_registers(void) { original(0x80858B, RTL); }
static void scroll(u16 reg, u16 v) { reg8(reg, v); reg8(reg, v >> 8); }
static u16 eighth(u16 v) { return (u16)((s16)v >> 3); }
/* the pads; may leave the level (c/kernel_pads.c), which no button does here. `at`: the original's jsr, for the stack */
static void pads(u32 at) { call_near(at); read_pads(); returned_near(); }

/* $80FA7C: the mode set when the last life is lost (c/level_leave.c) */
static void open_game_over(void)
{
    screen_off(); cpu.db = 0x80;
    clear_vram();
    reset_registers();
    load_tiles(0x1F);
    load_registers(0x1F);
    play_song(0x14);
    set_brightness(0x0100);
    load_palette_from(0x258E, 0x20, 0);
    FrameCounter = 0;
    SceneDma = 0x0001;
    cpu.m = cpu.xf = 0; cpu.a = GAME_OVER_FRAME; leave_to(SET_MODE_AND_WAIT);
}
NATIVE(0x80FA7C, open_game_over, JMP, 0) { open_game_over(); }

/* $80FAC0: its frame. For 512 frames the writing swings in on two sines while it comes down; from frame 256 to 511 layer 2 comes up and the
 * fixed colour fades; from frame 768 on the fixed colour goes up again for 31 steps of 4 frames. B, Y, Start or A after frame 240, or frame
 * 1152, fade the screen out; then c/level_leave.c decides what follows. */
static void game_over_frame(void)
{
    reg16(MDMAEN, SceneDma);
    u16 late = (u16)(FrameCounter - 0x0300) >> 2;
    if (late < 0x1F) reg8(COLDATA, late | 0xC0);
    u16 left = 0x0200 - FrameCounter;
    if (left < 0x0200) {
        Tmp32 = left + 0x10;
        u16 down = eighth(rom16(SINE + ((FrameCounter * 2 + 0x40) & 0xFF) * 2)) + Tmp32;
        scroll(BG1VOFS, down >> 1);                         /* the original sets the carry for a signed halving and then shifts without it (lsr) */
        scroll(BG1HOFS, eighth(rom16(SINE + (FrameCounter & 0xFF) * 2)));
    }
    u16 rise = FrameCounter - 0x0100;
    if (rise < 0x0100) {
        reg8(BG2VOFS, rise); reg8(BG2VOFS, 0);
        reg8(COLDATA, ((rise ^ 0xFF) >> 3) | 0xE0);
    }
    pads(0x80FB62);
    reg8(INIDISP, Brightness);
    if (FrameCounter >= 0xF0 && FadeStep == 0 && ((PadHeld & 0xD080) || FrameCounter == 0x0480)) set_brightness(0x820F);
    run_fade();
    cpu.m = cpu.xf = 0;
    if (BrightnessFade == 0) leave_to(AFTER_GAME_OVER);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80FAC0, game_over_frame, JMP, 0) { game_over_frame(); }

/* ---- the cast ---- */
/* called with the original's return addresses on the stack: invented values can make an upload send the stack page itself */
static void send_sprite_tiles(void)   { original_at(0x80F488, 0xB5A919, RTL); }      /* level */
static void upload_next_palette(void) { original_at(0x80F48C, 0x80F324, RTS); }      /* scene */
static void upload_ghost_tiles(void)  { original_at(0x80F48F, 0x80C31D, RTL); }
static void sort_sprites(void)        { original_at(0x80F56B, 0xB5A8DA, RTL); }
static void draw_cast_name(void)      { original_at(0x80F56F, 0x80F946, RTS); }      /* title_credits.c */
static u16 cast_word(void) { return mem16((u32)W8(0x7C) << 16 | CastList); }

/* the two Kongs of the list (scripts $020E, $020C) are made the active Kong first, and bit 2 is set in the sixth word of their state */
static void make_cast_member(u16 script)
{
    if (script == 0x01CE || script == 0x01DA) { cpu.a = cpu.y = script; original_at(0x80F53B, 0xBB8443, RTL); return; }     /* spawn_large_by_index: they need two slots */
    cpu.a = script;
    if (script == 0x020E || script == 0x020C) {
        push16(script);
        bool dixie = script == 0x020C;
        cpu.a = dixie; cpu.z = !cpu.a; original_at(dixie ? 0x80F51E : 0x80F510, 0x808837, RTL);     /* set_active_kong_far */
        original_at(dixie ? 0x80F522 : 0x80F514, 0xB8808E, RTL);                                    /* select_active_kong_far (player) */
        cpu.a = W16(ActiveKongState + 6) |= 0x0004;
        cpu.s += 2;
    }
    cpu.y = script; original_at(0x80F533, 0xBB842C, RTL);                                    /* spawn_by_index */
}

/* $80F482, the frame of mode $87C5: uploads, the pads, then the list: when an entry's wait is over the next one makes its member of the cast.
 * A negative wait is the list's end: the screen fades out, and at brightness 1 the talk screens' frame takes over ($8CC9, talk frame $B633). */
static void cast_frame(void)
{
    reg16(MDMAEN, SceneDma);
    send_sprite_tiles();
    upload_next_palette();
    upload_ghost_tiles();
    reg8(OBSEL, 0);
    scroll(BG2HOFS, CastScroll);
    reg8(BG2VOFS, 0xC0); reg8(BG2VOFS, 0xC0);
    reg8(INIDISP, Brightness);
    cpu.m = 0;
    pads(0x80F4B2);
    if (CastNumber == 0x1D) CastScroll--;
    if (CastWait < 0x10) CastLight += 0x0200;
    else if (CastLight) CastLight -= 0x0200;
    if (--CastWait == 0) {
        CastLight = 0x2000;
        do {
            u16 wait = cast_word();
            if (wait & 0x8000) BrightnessFade = wait = 0x820F;
            CastWait = wait;
            CastList += 2;
            u16 script = cast_word();
            if (script) make_cast_member(script);
            CastList += 2;
            CastNumber = cast_word();
            CastList += 2;
        } while (CastWait == 0);
    }
    cpu.m = cpu.xf = 0;
    if (BrightnessFade == 0x8201) { LastTalkFrame = 0xB633; cpu.a = 0x8CC9; leave_to(WAIT_FOR_FRAME_DB); }
    original_at(0x80F567, 0xB38007, RTL);                   /* the objects */
    sort_sprites();
    draw_cast_name();
    hide_unused_sprites(); cpu.db = 0x80;
    run_fade();
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80F482, cast_frame, JMP, 0)
{
    /* the assumptions of send_sprite_tiles (c/level_sprites.c), which the comparison does not see when it is called from here: the queue ends
     * within its room and its pictures are in ROM. An invented entry in bank $00 sends hardware registers to VRAM, whose values depend on the time. */
    ASSUME(W16(0x1730) <= 0x80);
    for (u16 entry = 0; W16(0x1732 + entry + 6) & 0x8000; entry += 8) {
        ASSUME(entry < 0x100 - 8);
        ASSUME((W16(0x1732 + entry + 6) & 0xC0) == 0xC0);
    }
    cast_frame();
}
