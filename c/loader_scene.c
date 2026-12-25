/* Scenes: what the Kongs do by themselves at the start of a stage, when a boss is beaten and at the end. A list of steps with waits. $BBC140-$BBC539.
 * docs/loader.md */
#include "loader.h"

#define SceneNumber      W16(0x19D0)
#define SceneOffset      W16(0x19D2)        /* of the next step in the scene's list */
#define SceneWait        W16(0x19D4)        /* frames */
#define SecondKongThere  (GameFlags & 0x4000)
enum { ST_WAIT = 0x74, ST_WALK = 0x75, ST_FALL = 0x7C, ST_NEAR = 0x22 };        /* states of the Kongs that only scenes use; names are guesses */
enum { WALK = 0x200, RUN = 0x400 };         /* 1/256 pixel per frame */

/* ---- area player ---- */
static void animate(u16 animation) { cpu.a = animation; original(0xB9D0B0, RTL); }          /* if it is not running already */
static void drop_carried(void) { original(0xB88EB8, RTL); }
static void give_prize(void) { original(0xB8B3EC, RTL); }
static void start_leaving(void) { original(0xB8A691, RTL); }
/* CurObject and PlayerState are the Kong for what follows */
static u16 choose_kong(u16 kong, u16 state) 
{
    CurObject = kong; PlayerState = state; Constants = OBJ_CONSTANTS(kong);
    cpu.a = Constants; cpu.x = kong; cpu.y = state;     /* as $B8808E, $B880A2 leave them for area player's routines */
    return kong;
}

static void both_kongs(void (*order)(u16 kong))
{
    order(choose_kong(ActiveKong, ActiveKongState));
    if (SecondKongThere) order(choose_kong(OtherKong, OtherKongState)); else cpu.a = 0;
}
static void on_the_ground(u16 kong) { OBJ_0C(kong) = OBJ_Y(kong); OBJ_GROUND_BELOW(kong) = 0; }
static void go(u16 kong, u16 state, u16 speed) { on_the_ground(kong); OBJ_XTARGET(kong) = OBJ_XSPEED(kong) = speed; OBJ_STATE(kong) = state; }

static void look_at(u16 kong, u16 x)
{
    if ((s16)(x - OBJ_X(kong)) < 0) OBJ_ATTR(kong) |= ATTR_FLIP_X; else OBJ_ATTR(kong) &= ~ATTR_FLIP_X;
}
static void order_wait(u16 kong) { OBJ_XTARGET(kong) = 0; OBJ_STATE(kong) = ST_WAIT; animate(1); }
static void order_stop(u16 kong) { OBJ_STATE(kong) = cpu.a = ST_WALK; OBJ_XTARGET(kong) = 0; }
static void order_walk(u16 kong) { go(kong, ST_WALK, WALK); animate(3); }
static void order_run(u16 kong)
{
    go(kong, ST_WALK, RUN);
    W16(PlayerState + 6) |= 4;
    animate(4);
}
static void order_cheer(u16 kong)
{
    if (LevelNumber == 0x61) look_at(kong, OBJ_X(W16(0x0654)));             /* at the one who has been saved, probably */
    go(kong, ST_WAIT, 0);
    animate(0x9F);
}

/* The steps leave in cpu.a what the original leaves in A: the Kongs' states go on with set_kong_box(), which looks at it ($BCFAF5, a bug of the original).
 * true = the next one follows at once (without looking at its wait: that is set and only counted before the step after it) */
static bool step_prize(void)     { choose_kong(ActiveKong, ActiveKongState); give_prize(); return false; }
static bool step_look(void)      { look_at(ActiveKong, OBJ_X(THINGS_FIRST)); return true; }
static bool step_leave(void)     { cpu.a = W16(0x08FC) |= 3; start_leaving(); original(0xB4AFAD, RTL); return false; }
static bool step_song_part(void) { cpu.a = 1; original(0xB58018, RTL); return false; }     /* change_song_part(), but A is needed */
#define ApeObject        W16(0x075F)        /* the last boss's first object (bank6a.h: Ape); these scenes run in his room only */
static bool step_wake_boss(void) { ASSUME(is_object(ApeObject)); OBJ_STATE(ApeObject) = cpu.a = 2; return false; }
static bool step_x180(void)      { OBJ_X(ActiveKong) = 0x180; return true; }
static bool step_x350(void)      { OBJ_X(ActiveKong) = 0x350; return true; }
static bool step_x100(void)      { OBJ_X(ActiveKong) = 0x100; return true; }
static bool step_near(void)      { if (SecondKongThere) OBJ_X(OtherKong) = OBJ_X(ActiveKong) - 0x1C; return true; }
static bool step_surprise(void)                                             /* the active Kong is startled, the other one waits */
{
    u16 kong = choose_kong(ActiveKong, ActiveKongState);
    go(kong, ST_WAIT, 0);
    animate(0x45);
    if (SecondKongThere) order_wait(choose_kong(OtherKong, OtherKongState)); else cpu.a = 0;
    return false;
}
static bool step_stop(void)      { both_kongs(order_stop); return false; }
static bool step_wait(void)      { both_kongs(order_wait); return false; }
static bool step_walk(void)      { both_kongs(order_walk); return false; }
static bool step_run(void)       { both_kongs(order_run); return false; }
static bool step_cheer(void)     { W16(0x0D7A) = 0; both_kongs(order_cheer); return false; }
static bool step_mark(void)      { W16(0x0AE8) = cpu.a = W16(0x0654); return false; }                 /* what $0AE8 does is open */
static bool step_unmark(void)    { W16(0x0AE8) = 0; return false; }
static bool step_finish(void)    { set_stage_bit(LEVEL_CLEARED, MapLevel); original(0xB88262, RTL); return true; }
static void follow(void)                                                    /* the other Kong is behind the active one again */
{
    OBJ_STATE(choose_kong(OtherKong, OtherKongState)) = ST_NEAR;
}
static bool step_fall(void)
{
    choose_kong(ActiveKong, ActiveKongState);
    drop_carried();
    u16 kong = CurObject;
    OBJ_STATE(kong) = ST_FALL;
    OBJ_XTARGET(kong) = OBJ_YSPEED(kong) = OBJ_VISIBLE(kong) = 0;
    cpu.a = 0;
    if (SecondKongThere) { follow(); cpu.a = ST_NEAR; }
    return false;
}
static bool step_play(void)                                                 /* the player has the Kongs again */
{
    OBJ_STATE(choose_kong(ActiveKong, ActiveKongState)) = 0;
    cpu.a = 0;
    if (SecondKongThere) {
        follow();
        cpu.a = 0x1F; cpu.x = 3; cpu.y = 0;
        original(0xB8D8D1, RTL);
    }
    return false;
}

/* $BBC174: a scene is a list of pairs: wait, address of the step */
static void run_step(void)
{
    static const struct { u16 address; bool (*step)(void); } steps[] = {
        { 0xC30B, step_finish }, { 0xC316, step_prize }, { 0xC321, step_look }, { 0xC33A, step_mark }, { 0xC344, step_unmark }, { 0xC34A, step_leave }, { 0xC35E, step_song_part }, { 0xC368, step_wake_boss },
        { 0xC373, step_x180 }, { 0xC37E, step_x350 }, { 0xC389, step_x100 }, { 0xC394, step_near }, { 0xC3AE, step_surprise }, { 0xC3E5, step_stop },
        { 0xC406, step_fall }, { 0xC42F, step_wait }, { 0xC457, step_walk }, { 0xC48A, step_run }, { 0xC4C6, step_cheer }, { 0xC513, step_play },
    };
    bool at_once = true;
    ASSUME(is_object(ActiveKong) && is_object(OtherKong));
    cpu.db = 0xBB;
    while (at_once) {
        ASSUME(SceneNumber < 13);
        u32 entry = 0xBB0000 + (u16)(rom16(0xBBC18D + SceneNumber * 2) + SceneOffset);
        u16 address = rom16(entry + 2);
        SceneWait = rom16(entry);
        unsigned i = 0;
        while (i < sizeof steps / sizeof *steps && steps[i].address != address) i++;
        ASSUME(i < sizeof steps / sizeof *steps);
        cpu.a = SceneWait;
        at_once = steps[i].step();
        SceneOffset += 4;
    }
}
void start_scene(u16 scene) { SceneNumber = scene; SceneOffset = SceneWait = 0; run_step(); }
/* $BBC140: called by the Kongs' state routines; the active one's call counts */
void go_on_with_scene(void)
{
    if (CurObject == OtherKong) return;
    if (SceneWait != 0) cpu.a = SceneWait--; else run_step();
}
NATIVE(0xBBC16B, start_scene, RTL, A) { ASSUME(cpu.a < 13); start_scene(cpu.a); }
NATIVE(0xBBC174, run_scene_step, RTL, A) { run_step(); }
NATIVE(0xBBC140, go_on_with_scene, RTL, A) { go_on_with_scene(); }
