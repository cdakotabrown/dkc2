/* The frame programs ($80D451-$80DD66): what one frame of a level does, by the kind of the level (the table at $80D411, docs/scene.md). Each
 * is entered by a jump from the level's mode ($808819) and never returns: it ends the frame at $808CA2 (leave_to, c/game.h). The parts are other
 * routines' C; they are called as the original's routines here, so that each leaves the registers and the data bank as there. */
#include "scene.h"
#include "kernel.h"
#include "object.h"

#define MapFormat        W16(0x0AB4)
enum { SECOND_KONG = 0x4000 /* SceneFlags */ };

/* ---- the parts (do_: run as the original's routine, which is C wherever a NATIVE line stands for it) ----
 * `at` is the address of the program's jsr or jsl. The stack then holds what the original's holds, return address included: an object may end the
 * frame from inside (a Kong that leaves the level), and what lies above S there is compared. */
static void do_hide_unused_sprites(u32 at)      { original_at(at, 0x8088BA, RTS); }
static void do_run_fade(u32 at)                 { original_at(at, 0x808C3D, RTS); }
static void do_splash_of_active_kong(u32 at)    { original_at(at, 0x80D4B7, RTS); }
static void do_move_water(u32 at)               { original_at(at, 0x80D4FA, RTS); }
static void do_set_glint_colors(u32 at)         { original_at(at, 0x80D695, RTS); }
static void do_push_by_wind(u32 at)             { original_at(at, 0x80D7E6, RTS); }
static void do_move_rising_floor(u32 at)        { original_at(at, 0x80D941, RTS); }
static void do_set_heat_wave(u32 at)            { original_at(at, 0x80DBF2, RTS); }
static void do_update_sunset(u32 at)            { original_at(at, 0x80DD67, RTS); }
static void do_place_steam_columns(u32 at)      { original_at(at, 0x80DE01, RTS); }
static void do_set_lantern(u32 at)              { original_at(at, 0x80DF94, RTS); }
static void do_start_fireworks(u32 at)          { original_at(at, 0x80E472, RTS); }
static void do_far_layer_position(u32 at)       { original_at(at, 0x80E52B, RTS); }
static void do_set_sea_lines(u32 at)            { original_at(at, 0x80E580, RTS); }
static void do_set_water_lines_only(u32 at)     { original_at(at, 0x80E63D, RTS); }
static void do_set_water(u32 at)                { original_at(at, 0x80E646, RTS); }
static void do_set_water_surface(u32 at)        { original_at(at, 0x80E64E, RTS); }
static void do_set_light_beams(u32 at)          { original_at(at, 0x80F157, RTS); }
static void do_start_sprites(u32 at)            { original_at(at, 0x80F35B, RTS); }
static void do_update_layer_16(u32 at)          { original_at(at, 0xB5B317, RTL); }
static void do_update_layer_80(u32 at)          { original_at(at, 0xB5B54A, RTL); }
static void do_update_layer_96(u32 at)          { original_at(at, 0xB5B77D, RTL); }
static void do_update_layer_32(u32 at)          { original_at(at, 0xB5B9A5, RTL); }
static void do_update_layer_sideways(u32 at)    { original_at(at, 0xB5B9B0, RTL); }
static void do_update_back_layer(u32 at)        { original_at(at, 0xB5B9BB, RTL); }
static void do_update_camera(u32 at)            { original_at(at, 0xB5E50D, RTL); }
static void do_place_near_camera(u32 at)        { original_at(at, 0xBBB5C4, RTL); }
static void do_bubbles(u32 at)                  { original_at(at, 0xBEC9C0, RTL); }

/* The objects, the Kongs among them. One of them may end the frame by itself. */
static void objects(u32 at) { original_at(at, 0xB38007, RTL); }
/* the pads; true: the game is paused. May leave the level (kernel_pads.c) */
static bool paused(u32 at) { call_near(at); u16 p = read_pads(); returned_near(); cpu.a = p; cpu.z = !p; return p; }

/* $80D45D: a paused frame is not counted. The programs go on here when the pads say "paused" */
enum { FRAME_PAUSED = 0x80D45D };
NATIVE(0x80D45D, frame_paused, JMP, 0) { FrameCounter--; leave_to(SPRITES_AND_END); }
/* $80D45A, program 0 */
NATIVE(0x80D45A, frame_idle, JMP, 0) { leave_to(SPRITES_AND_END); }

/* $80D451, program 5: no level uses it */
static void frame_unused_5(void)
{
    paused(0x80D451);                       /* paused or not: nothing but the fade runs */
    do_run_fade(0x80D454);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D451, frame_unused_5, JMP, 0) { frame_unused_5(); }

/* $80D462 */
static void frame_forest(void)
{
    if (paused(0x80D462)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D467);
    objects(0x80D46B);
    do_update_camera(0x80D46F);
    do_update_layer_sideways(0x80D473);
    do_start_sprites(0x80D477);
    do_hide_unused_sprites(0x80D47A);
    do_run_fade(0x80D47D);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D462, frame_forest, JMP, 0) { frame_forest(); }

/* $80D486 */
static void frame_hold_with_water(void)
{
    do_set_water(0x80D486);
    if (paused(0x80D489)) leave_to(FRAME_PAUSED);
    do_move_water(0x80D48E);
    do_place_near_camera(0x80D491);
    objects(0x80D495);
    do_update_camera(0x80D499);
    do_update_layer_80(0x80D49D);
    do_start_sprites(0x80D4A1);
    do_bubbles(0x80D4A4);
    do_hide_unused_sprites(0x80D4A8);
    do_splash_of_active_kong(0x80D4AB);
    do_run_fade(0x80D4AE);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D486, frame_hold_with_water, JMP, 0) { frame_hold_with_water(); }

/* $80D557 */
static void frame_honey(void)
{
    if (paused(0x80D557)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D55C);
    objects(0x80D560);
    do_update_camera(0x80D564);
    if ((MapFormat & 0x0F) == 5) do_update_layer_16(0x80D579); else do_update_layer_80(0x80D573);
    do_start_sprites(0x80D57D);
    do_hide_unused_sprites(0x80D580);
    do_run_fade(0x80D583);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D557, frame_honey, JMP, 0) { frame_honey(); }

/* $80D58C, program 4: no level uses it */
static void frame_unused_4(void)
{
    paused(0x80D58C);                       /* paused or not: nothing but the fade runs */
    do_run_fade(0x80D58F);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D58C, frame_unused_4, JMP, 0) { frame_unused_4(); }

/* $80D595 */
static void frame_deck(void)
{
    if (paused(0x80D595)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D59A);
    objects(0x80D59E);
    do_update_camera(0x80D5A2);
    do_far_layer_position(0x80D5A6);
    do_update_back_layer(0x80D5A9);
    do_update_layer_sideways(0x80D5AD);
    do_start_sprites(0x80D5B1);
    do_hide_unused_sprites(0x80D5B4);
    do_set_sea_lines(0x80D5B7);
    do_run_fade(0x80D5BA);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D595, frame_deck, JMP, 0) { frame_deck(); }

/* $80D5C3 */
static void frame_lava(void)
{
    if (paused(0x80D5C3)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D5C8);
    objects(0x80D5CC);
    do_update_camera(0x80D5D0);
    do_update_layer_sideways(0x80D5D4);
    do_start_sprites(0x80D5D8);
    do_hide_unused_sprites(0x80D5DB);
    do_run_fade(0x80D5DE);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D5C3, frame_lava, JMP, 0) { frame_lava(); }

/* $80D5E7 */
static void frame_masts_above(void)
{
    if (paused(0x80D5E7)) leave_to(FRAME_PAUSED);
    SpriteTileLimit = (FrameCounter + 1) & 7 ? 0x2C : 0x1C;      /* every eighth frame less, for the tiles of the background */
    do_place_near_camera(0x80D5FC);
    objects(0x80D600);
    do_update_camera(0x80D604);
    do_update_layer_32(0x80D608);
    do_start_sprites(0x80D60C);
    do_hide_unused_sprites(0x80D60F);
    do_run_fade(0x80D612);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D5E7, frame_masts_above, JMP, 0) { frame_masts_above(); }

/* $80D61B */
static void frame_fair(void)
{
    if (paused(0x80D61B)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D620);
    objects(0x80D624);
    do_update_camera(0x80D628);
    do_start_fireworks(0x80D62C);
    do_update_layer_sideways(0x80D62F);
    do_start_sprites(0x80D633);
    do_hide_unused_sprites(0x80D636);
    do_run_fade(0x80D639);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D61B, frame_fair, JMP, 0) { frame_fair(); }

/* $80D642 */
static void frame_cabin(void)
{
    if (paused(0x80D642)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D647);
    objects(0x80D64B);
    do_update_camera(0x80D64F);
    do_start_sprites(0x80D653);
    do_hide_unused_sprites(0x80D656);
    do_set_sea_lines(0x80D659);
    do_run_fade(0x80D65C);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D642, frame_cabin, JMP, 0) { frame_cabin(); }

/* $80D665, program 11: no level uses it */
static void frame_unused_11(void)
{
    paused(0x80D665);                       /* paused or not: nothing but the fade runs */
    do_run_fade(0x80D668);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D665, frame_unused_11, JMP, 0) { frame_unused_11(); }

/* $80D66E */
static void frame_mine(void)
{
    if (paused(0x80D66E)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D673);
    objects(0x80D677);
    do_update_camera(0x80D67B);
    do_set_glint_colors(0x80D67F);
    do_update_layer_32(0x80D682);
    do_start_sprites(0x80D686);
    do_hide_unused_sprites(0x80D689);
    do_run_fade(0x80D68C);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D66E, frame_mine, JMP, 0) { frame_mine(); }

/* $80D784 */
static void frame_beam_forest(void)
{
    if (paused(0x80D784)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D789);
    objects(0x80D78D);
    do_update_camera(0x80D791);
    do_update_layer_sideways(0x80D795);
    do_start_sprites(0x80D799);
    do_hide_unused_sprites(0x80D79C);
    do_set_light_beams(0x80D79F);
    do_run_fade(0x80D7A2);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D784, frame_beam_forest, JMP, 0) { frame_beam_forest(); }

/* $80D7AB */
static void frame_mist_forest(void)
{
    if (paused(0x80D7AB)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D7B0);
    do_push_by_wind(0x80D7B4);
    objects(0x80D7B7);
    do_update_camera(0x80D7BB);
    do_update_layer_sideways(0x80D7BF);
    do_start_sprites(0x80D7C3);
    do_hide_unused_sprites(0x80D7C6);
    do_run_fade(0x80D7C9);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D7AB, frame_mist_forest, JMP, 0) { frame_mist_forest(); }

/* $80D830 */
static void frame_swamp(void)
{
    if (paused(0x80D830)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D835);
    objects(0x80D839);
    do_update_camera(0x80D83D);
    do_update_layer_sideways(0x80D841);
    do_start_sprites(0x80D845);
    do_hide_unused_sprites(0x80D848);
    do_run_fade(0x80D84B);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D830, frame_swamp, JMP, 0) { frame_swamp(); }

/* $80D854 */
static void frame_brambles(void)
{
    if (paused(0x80D854)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D859);
    objects(0x80D85D);
    do_update_camera(0x80D861);
    if (MapFormat == 6) do_update_layer_96(0x80D86D); else do_update_layer_80(0x80D873);
    do_start_sprites(0x80D877);
    do_hide_unused_sprites(0x80D87A);
    do_run_fade(0x80D87D);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D854, frame_brambles, JMP, 0) { frame_brambles(); }

/* $80D886 */
static void frame_dark_hold(void)
{
    do_set_water_surface(0x80D886);
    if (paused(0x80D889)) leave_to(FRAME_PAUSED);
    do_move_water(0x80D88E);
    do_place_near_camera(0x80D891);
    objects(0x80D895);
    do_update_camera(0x80D899);
    do_set_lantern(0x80D89D);
    do_update_layer_80(0x80D8A0);
    do_start_sprites(0x80D8A4);
    do_bubbles(0x80D8A7);
    do_hide_unused_sprites(0x80D8AB);
    do_run_fade(0x80D8AE);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D886, frame_dark_hold, JMP, 0) { frame_dark_hold(); }

/* $80D8B7 */
static void frame_hot_air(void)
{
    if (paused(0x80D8B7)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D8BC);
    objects(0x80D8C0);
    do_update_camera(0x80D8C4);
    do_update_layer_sideways(0x80D8C8);
    do_start_sprites(0x80D8CC);
    do_hide_unused_sprites(0x80D8CF);
    do_place_steam_columns(0x80D8D2);
    do_run_fade(0x80D8D5);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D8B7, frame_hot_air, JMP, 0) { frame_hot_air(); }

/* $80D8DE */
static void frame_sword_hall(void)
{
    if (paused(0x80D8DE)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D8E3);
    objects(0x80D8E7);
    do_update_camera(0x80D8EB);
    do_update_layer_16(0x80D8EF);
    do_start_sprites(0x80D8F3);
    do_hide_unused_sprites(0x80D8F6);
    do_run_fade(0x80D8F9);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D8DE, frame_sword_hall, JMP, 0) { frame_sword_hall(); }

/* $80D902 */
static void frame_castle(void)
{
    do_set_water_surface(0x80D902);
    if (paused(0x80D905)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80D90A);
    do_move_rising_floor(0x80D90E);
    do_update_camera(0x80D911);
    objects(0x80D915);
    if (SceneFlags & SECOND_KONG) {                 /* the Kong that follows is never left below the floor */
        u16 lowest = FloorY + 0xC0;
        if (lowest < OBJ_Y(OtherKong)) OBJ_Y(OtherKong) = lowest;
    }
    do_update_layer_16(0x80D92E);
    do_start_sprites(0x80D932);
    do_hide_unused_sprites(0x80D935);
    do_run_fade(0x80D938);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80D902, frame_castle, JMP, 0) { frame_castle(); }

/* $80DA21 */
static void frame_library(void)
{
    if (paused(0x80DA21)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DA26);
    objects(0x80DA2A);
    do_update_camera(0x80DA2E);
    do_update_layer_sideways(0x80DA32);
    do_start_sprites(0x80DA36);
    do_hide_unused_sprites(0x80DA39);
    do_run_fade(0x80DA3C);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DA21, frame_library, JMP, 0) { frame_library(); }

/* $80DA45 */
static void frame_masts_in_water(void)
{
    do_set_water_lines_only(0x80DA45);
    if (paused(0x80DA48)) leave_to(FRAME_PAUSED);
    do_move_water(0x80DA4D);
    do_place_near_camera(0x80DA50);
    objects(0x80DA54);
    do_update_camera(0x80DA58);
    do_update_layer_32(0x80DA5C);
    do_start_sprites(0x80DA60);
    do_bubbles(0x80DA63);
    do_hide_unused_sprites(0x80DA67);
    do_splash_of_active_kong(0x80DA6A);
    do_run_fade(0x80DA6D);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DA45, frame_masts_in_water, JMP, 0) { frame_masts_in_water(); }

/* $80DA76 */
static void frame_last_room(void)
{
    if (paused(0x80DA76)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DA7B);
    objects(0x80DA7F);
    do_update_camera(0x80DA83);
    do_update_layer_16(0x80DA87);
    do_start_sprites(0x80DA8B);
    do_hide_unused_sprites(0x80DA8E);
    do_run_fade(0x80DA91);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DA76, frame_last_room, JMP, 0) { frame_last_room(); }

/* $80DA9A */
static void frame_sunset(void)
{
    if (paused(0x80DA9A)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DA9F);
    objects(0x80DAA3);
    do_update_camera(0x80DAA7);
    do_far_layer_position(0x80DAAB);
    do_update_back_layer(0x80DAAE);
    do_update_layer_sideways(0x80DAB2);
    do_start_sprites(0x80DAB6);
    do_hide_unused_sprites(0x80DAB9);
    do_set_sea_lines(0x80DABC);
    do_update_sunset(0x80DABF);
    do_run_fade(0x80DAC2);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DA9A, frame_sunset, JMP, 0) { frame_sunset(); }

/* $80DACB */
static void frame_freezing_cave(void)
{
    do_set_water_lines_only(0x80DACB);
    if (paused(0x80DACE)) leave_to(FRAME_PAUSED);
    do_move_water(0x80DAD3);
    do_place_near_camera(0x80DAD6);
    objects(0x80DADA);
    do_update_camera(0x80DADE);
    if ((MapFormat & 0x0F) == 5) do_update_layer_16(0x80DAF3); else do_update_layer_80(0x80DAED);
    do_start_sprites(0x80DAF7);
    do_bubbles(0x80DAFA);
    do_hide_unused_sprites(0x80DAFE);
    if (ColdTime == 0) do_splash_of_active_kong(0x80DB06);
    do_run_fade(0x80DB09);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DACB, frame_freezing_cave, JMP, 0) { frame_freezing_cave(); }

/* $80DB12 */
static void frame_jungle(void)
{
    if (paused(0x80DB12)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DB17);
    objects(0x80DB1B);
    do_update_camera(0x80DB1F);
    do_update_layer_sideways(0x80DB23);
    do_start_sprites(0x80DB27);
    do_hide_unused_sprites(0x80DB2A);
    do_run_fade(0x80DB2D);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DB12, frame_jungle, JMP, 0) { frame_jungle(); }

/* $80DB36 */
static void frame_ice_cave(void)
{
    if (paused(0x80DB36)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DB3B);
    objects(0x80DB3F);
    do_update_camera(0x80DB43);
    if ((MapFormat & 0x0F) == 5) do_update_layer_16(0x80DB58); else do_update_layer_80(0x80DB52);
    do_start_sprites(0x80DB5C);
    do_hide_unused_sprites(0x80DB5F);
    do_run_fade(0x80DB62);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DB36, frame_ice_cave, JMP, 0) { frame_ice_cave(); }

/* $80DB6B */
static void frame_acid(void)
{
    do_set_water(0x80DB6B);
    if (paused(0x80DB6E)) leave_to(FRAME_PAUSED);
    do_move_water(0x80DB73);
    do_place_near_camera(0x80DB76);
    objects(0x80DB7A);
    do_update_camera(0x80DB7E);
    do_update_layer_16(0x80DB82);
    do_start_sprites(0x80DB86);
    do_bubbles(0x80DB89);
    do_hide_unused_sprites(0x80DB8D);
    do_run_fade(0x80DB90);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DB6B, frame_acid, JMP, 0) { frame_acid(); }

/* $80DB99 */
static void frame_windy_brambles(void)
{
    if (paused(0x80DB99)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DB9E);
    do_push_by_wind(0x80DBA2);
    objects(0x80DBA5);
    do_update_camera(0x80DBA9);
    if (MapFormat == 6) do_update_layer_96(0x80DBB5); else do_update_layer_80(0x80DBBB);
    do_start_sprites(0x80DBBF);
    do_hide_unused_sprites(0x80DBC2);
    do_run_fade(0x80DBC5);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DB99, frame_windy_brambles, JMP, 0) { frame_windy_brambles(); }

/* $80DBCE */
static void frame_mist_mine(void)
{
    if (paused(0x80DBCE)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DBD3);
    objects(0x80DBD7);
    do_update_camera(0x80DBDB);
    do_update_layer_32(0x80DBDF);
    do_start_sprites(0x80DBE3);
    do_hide_unused_sprites(0x80DBE6);
    do_run_fade(0x80DBE9);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DBCE, frame_mist_mine, JMP, 0) { frame_mist_mine(); }

/* $80DD3C */
static void frame_shimmer(void)
{
    if (paused(0x80DD3C)) leave_to(FRAME_PAUSED);
    do_place_near_camera(0x80DD41);
    objects(0x80DD45);
    do_update_camera(0x80DD49);
    do_set_heat_wave(0x80DD4D);
    do_update_layer_sideways(0x80DD50);
    do_start_sprites(0x80DD54);
    do_hide_unused_sprites(0x80DD57);
    do_run_fade(0x80DD5A);
    leave_to(SPRITES_AND_END);
}
NATIVE(0x80DD3C, frame_shimmer, JMP, 0) { frame_shimmer(); }
