/* Routines of other areas that the Kongs' code uses, by the original's address. To be replaced by the owners' functions when they are published. */
#ifndef PLAYER_EXT_H
#define PLAYER_EXT_H
#include "player.h"
#include "map.h"
#include "pmove.h"

#define PlaceLeft         W16(0x0AEA)      /* camera (area map): where on the picture the Kong stands when it looks left, 1/256 pixel */
#define PlaceRight        W16(0x0AEC)      /* ... right */
#define PushX             W16(0x0AEE)      /* half of what is added to that */
#define PlaceY            W16(0x0AF0)      /* ... from the upper edge */
#define PushY             W16(0x0AF2)

#define FreezeTime        W16(0x091F)      /* frozen: counts down, faster with buttons */
#define PaletteEffect     W16(0x091B)      /* bits 0300: which one the Kong has (1 frozen) */

/* $6E is only ever cleared, taken from an animal's type or counted up from the first one by its number */
static inline bool is_mount_type(u16 type) { return type == 0 || (type >= MOUNT_SQUITTER && type <= MOUNT_ENGUARDE && type % 4 == 0); }

static inline u16 active_state(void)
{
    ASSUME(ActiveKongState == KONG1_STATE || ActiveKongState == KONG2_STATE);
    return ActiveKongState;
}

/* What the original leaves in A and X counts where its callers read it (tools/results.py): X mostly as "still the Kong", A because the end of a Kong's turn
 * tests it by mistake ("bit $09A7", see finish_with_body()). Lines that only set cpu.a or cpu.x are there for that; after a call of an original both are right by themselves. */
static inline void call(u32 addr, int ret, u16 a, u16 x, u16 y) { cpu.a = a; cpu.x = x; cpu.y = y; original(addr, ret); }
static inline void call0(u32 addr, int ret) { cpu.x = CurObject; cpu.y = CurState; original(addr, ret); }       /* as the originals usually expect it */

/* ---- area player2 and map: their functions do not set cpu.a; where a state ends with one of them, these also leave the original's A (see call() above) ---- */
static inline void edges_of_picture(void)    { stay_in_picture(); cpu.db = 0xB8; }         /* the original's own end; the function leaves the B5 of move_and_collide() */
static inline void camera_normal_a(void)     { camera_normal(); cpu.a = W16(0x0ACA); }              /* StepLimitYSet, stored last */
static inline bool request_a(u16 event)      { bool filed = request(event); cpu.a = filed ? CurObject : event; return filed; }
static inline void count_down_a(void)        { bool counts = S_PROTECTED(this_state()) != 0; count_down_protection(); cpu.a = counts ? K_HITTABLE(CurObject) : 0; }
static inline void strike_riding_a(void)
{
    bool again = S_ANIM(this_state()) == 0x8E;
    strike_riding();
    cpu.a = again ? 1 : K_VX_GOAL(CurObject) != 0 ? K_ATTR(CurObject) : 0;
}
/* ---- $B5C3xx, area level: the ground at a place; TileHere and TileBelow say what it is. Leaves DB = $B5 ---- */
static inline u16  ground_ahead(u16 x, u16 object) { call(0xB5C3D5, RTL, x, object, CurState); return cpu.a; }
static inline u16  ground_at_y(u16 y, u16 object)  { call(0xB5C3E3, RTL, y, object, CurState); return cpu.a; }
static inline u16  ground_to_y(u16 ground)   { call(0xB8D484, RTS, ground, CurObject, CurState); return cpu.a; }
/* ---- sound ---- */
static inline void play_song_effect(u16 n)   { call(0xB58018, RTL, n, CurObject, CurState); }     /* jingle */
static inline void play_sound(u16 n)         { call(0xB58003, RTL, n, CurObject, CurState); }     /* high byte: channel */
static inline void play_effect(u16 n)        { call(0xB58021, RTL, n, CurObject, CurState); }
/* ---- $B9, area anim. The number is Kong 1's; Kong 2's lie $A3 further ---- */
/* c/anim.c, c/loader_scene.c: their own headers give names to the same memory as player.h does, so only the functions stand here. They know which places are
 * part of a script, which routines a script may name and which steps a scene has. */
void animate(void);                             /* $B9D100 */
void animate_keeping_state(void);               /* $B9D0F3: the animation's routine may not change K_STATE */
void go_on_with_scene(void);                    /* $BBC140 */
static inline void set_rider_animation(u16 n) { call(0xB9D04B, RTL, n, CurObject, CurState); }
static inline void set_mount_animation(u16 n) { call(0xB9D07B, RTL, n, CurObject, CurState); }
static inline void set_other_animation(u16 n) { call(0xB9D000, RTL, n, CurObject, CurState); }
static inline void after_landing(void)       { call0(0xB9DFCF, RTL); }       /* the state that fits the ground, or the air */
/* ---- $BB, area loader ---- */
static inline bool create_object(u16 kind)   { call(0xBB842C, RTL, cpu.a, CurObject, kind); return !cpu.c; }          /* NewObject */
static inline bool create_object_from(u16 script) { call(0xBB8432, RTL, cpu.a, CurObject, script); return !cpu.c; }
static inline void remove_object(void)       { call0(0xBB82B8, RTL); }       /* CurObject */
static inline void other_kong_palette(void)  { call0(0xBB8C19, RTL); }
static inline void active_kong_palette(void) { call0(0xBB8C2C, RTL); }
static inline void set_palette(u16 n, u16 object) { call(0xBB8C44, RTL, n, object, CurState); }
static inline bool level_was_won(void)       { call0(0xBB8114, RTL); return cpu.c; }
static inline bool level_was_won_2(void)     { call0(0xBB8135, RTL); return cpu.c; }
static inline void mark_level_won(void)      { call0(0xBB8158, RTL); }
static inline bool out_of_picture(void)      { call0(0xBBBB69, RTL); return cpu.c; }
/* ---- $BC, collision ---- */
static inline void no_attack_boxes(void)     { call0(0xBCFA78, RTL); }
static inline void attack_box(u16 kind)      { call(0xBCFA9A, RTL, kind, CurObject, CurState); }
/* The box of a picture is looked up at $BCB600 + picture / 2: from $9400 on that is behind the end of bank $BC, in the mirror of the memory, the stack included.
 * The largest picture in any script is $3510. */
static inline void picture_has_box(u16 o)    { ASSUME(K_PICTURE(o) < 0x9400); }
static inline void body_box(void)            { picture_has_box(ActiveKong); if (MountType != 0 && Mount != 0) picture_has_box(Mount); call0(0xBCFAEA, RTL); }
static inline void other_body_box(void)      { picture_has_box(OtherKong); call0(0xBCFB2C, RTL); }
static inline void search_box(u16 kind)      { call(0xBCFB69, RTL, kind, CurObject, CurState); }
static inline bool search_object(u16 mask)   { call(0xBCFE0A, RTL, mask, CurObject, CurState); return cpu.c; }          /* OtherObject */
/* ---- others ---- */
static inline void lose_a_life(void)         { call0(0xBEC66F, RTL); }
static inline void hide_all_three(void)      { call0(0xB3E287, RTL); }       /* the two Kongs and the animal, if the level wants it (probably) */
static inline void mount_partner(void)       { call0(0xB39118, RTL); }
static inline void lift_kongs(void)          { call0(0xB3F0B8, RTL); }
static inline void fire_barrel(void)         { call0(0xB3F1EF, RTL); }
static inline u16  allowed_animal(u16 n)     { cpu.z = n == 0; cpu.n = n >> 15; call(0xB39DB0, RTL, n, CurObject, CurState); return cpu.a; }

/* ---- small things of the 65816 that the original's comparisons are made of ---- */
static inline u16  distance(u16 a, u16 b) { u16 d = a - b; return d & 0x8000 ? -d : d; }
static inline u16  half(u16 v)          { return (u16)((s16)v >> 1); }
static inline u16  towards_front(u16 k, u16 v) { return faces_left(k) ? -v : v; }

/* ---- shared by the files of this area ---- */
/* player.c */
bool state_ignores_hits(void);
void show_after_lift(void);
void voice_sound(u16 if_kong1, u16 if_kong2);
void voice_song(u16 if_kong1, u16 if_kong2);
void partner_off_shoulders(void);
void empty_hands(void);
bool hands_full(void);
void fall_off(u16 k);
void walk_off_edge(void);
void roll_over_edge(void);
void set_swim_gravity(void);
bool hurt_by_water(void);
void check_water(void);
void check_places(void);
bool on_honey_floor(void);
void look_for_rope(void);
void die_below_picture(void);
void note_camera_ground(void);
void hold_animation(void);
void remove_animal_extra(void);
void touch_ground_here(void);
void approach_trail_x(void);
void fly_to_saved_place(void);
void go_absent(u16 k);
void climb_to_shoulders(void);
void come_up_shoulders(void);
void start_flying_to_other(void);
void go_dark(void);
void free_partner(void);
/* player_event.c */
void won_on_ground(void);
#endif
