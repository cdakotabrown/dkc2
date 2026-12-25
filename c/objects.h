/* The object system ($B38000-$B3BFFF) and the routines of other banks that every object uses. docs/objects.md */
#ifndef OBJECTS_H
#define OBJECTS_H
#include "game.h"
#include "kernel.h"
#include "object.h"

/* ---- memory of this area ---- */
#define GameFlags        W16(0x08C2)   /* $4000: the second Kong is there; $0040 pause (docs/kernel.md) */
#define CameraX          W16(0x17BA)
#define CameraY          W16(0x17C0)
#define WaterY           W16(0x0D4E)   /* y of the surface; negative = no water */
#define FloorY           W16(0x0D54)   /* y of the floor that moves (area scene); negative = none. Its tiles have OBJ_GROUND bit 8 */
#define CarriedThing     W16(0x0D7A)   /* object that the active Kong holds, 0 = none */
#define ANIMAL_HOLD_X    W16(0x0D76)   /* where an animal is carried, from the Kong */
#define ANIMAL_HOLD_Y    W16(0x0D78)
#define CARRY_X          W16(0x0D7C)   /* where the carried thing is, from the Kong */
#define CARRY_Y          W16(0x0D7E)
#define CARRY_LAYER      W16(0x0D80)
#define FreezeFlags      W16(0x0A36)   /* $80 nothing runs; $04 things stand, $08 the active Kong, $10 the other Kong */
#define FreezeTime       W16(0x0A38)   /* frames */
#define KongAction       W16(0x0A82)   /* what the active Kong is made to do next; the higher number wins */
#define KongActionValue  W16(0x0A86)   /* and its arguments */
#define KongActionValue2 W16(0x0A88)
#define EffectX          W16(0x0A3E)   /* where the next effect is made */
#define EffectY          W16(0x0A40)
#define LevelFlags       W16(0x052B)
#define StageKind        W16(0x0515)   /* 1 = bonus room (area loader) */
#define MapLevel         W16(0x08A8)   /* level entered from the map (area loader) */
#define Invincible       W16(0x19CE)   /* object of the running invincibility barrel, 0 = none */

/* ---- calls into other areas, still the original's code ---- */
static inline void call(u32 addr) { original(addr, RTL); }
static inline bool call_carry(u32 addr) { original(addr, RTL); return cpu.c; }

/* sprites and slots: bank $BB */
static inline void remove_object(void)           { call(0xBB82B8); }                                   /* the object being run: gives back its tiles and palette */
static inline void free_object(void)             { call(0xBB82D2); }                                   /* ... without giving back anything */
/* `script` is an offset into the table $FF047E of 274 words */
static inline bool spawn(u16 script)             { ASSUME(script < 548 && !(script & 1)); cpu.y = script; return !call_carry(0xBB842C); }     /* makes a thing from the list of scripts at $FF047E: NewObject; false = no room */
static inline bool spawn_script(u16 script)      { cpu.y = script; return !call_carry(0xBB8432); }     /* ... from the script at that address in bank $FF */
static inline bool spawn_shared(u16 script)      { ASSUME(script < 548 && !(script & 1)); cpu.y = script; return !call_carry(0xBB8412); }     /* ... that uses sprite tiles which are there already */
static inline bool spawn_hidden(u16 script)      { ASSUME(script < 548 && !(script & 1)); cpu.y = script; return !call_carry(0xBB83EF); }     /* ... that is not drawn itself */
static inline void run_spawn_script(u16 object, u16 script) { cpu.x = object; cpu.y = script; call(0xBB845D); }   /* on an object that exists already */
static inline bool give_back_palette(u16 attr)   { cpu.a = attr; return call_carry(0xBB8C02); }
static inline void set_palette(u16 object, u16 palette) { cpu.a = palette; cpu.x = object; call(0xBB8C40); }
/* off the screen: bank $BB */
static inline bool is_away(void)                 { return call_carry(0xBBBB69); }                      /* further from the screen than OBJ_RANGE allows */
static inline bool is_away_near(void)            { return call_carry(0xBBBB7B); }                      /* the same with the smallest range (probably) */
static inline bool remove_if_away(void)          { return call_carry(0xBBBB8D); }                      /* for good */
static inline bool leave_if_away(void)           { return call_carry(0xBBBB99); }                      /* to come back when the camera does */
static inline bool leave_now(void)               { return call_carry(0xBBBB44); }
static inline void forget_place(void)            { call(0xBBBD6B); }                                   /* beaten: does not come back */
/* animation: bank $B9 */
bool is_animation_routine(u16 routine);                                                                /* objects.c */
/* the scripts are at $F90D00-$F98FFF; behind them are other data, and from $D03A on code ($B9), and a script there would call anything. A script that starts again
 * looks itself up by its number, in the table $F90000 of $340 addresses */
/* besides, the types 204 and 2D4 have scripts among the code */
static inline bool is_animation_script(u16 at)   { return at < 0x9000 || (at >= 0xEA59 && at < 0xEABE) || (at >= 0xEBDF && at < 0xEC23); }
static inline void run_animation(void)           { ASSUME(is_animation_routine(OBJ_ANIM_ROUTINE(CurObject)) && is_animation_script(OBJ_ANIM_SCRIPT(CurObject)) && OBJ_ANIMATION(CurObject) < 0x340); call(0xB9D100); }
static inline void start_animation(u16 number)   { cpu.a = number; call(0xB9D0C6); }
static inline void start_barrel_animation(u16 first) { cpu.a = first; call(0xB9D03A); }               /* first + (type - $1A4) / 4 */
static inline void start_animal_animation(u16 first) { cpu.a = first; call(0xB9D07B); }               /* first + (type - $190) / 4 */
/* movement: banks $B8, $BE */
static inline void move_by_speed(void)           { call(0xB8CF7F); }                                   /* no contact with the map */
bool knows_terrain(void);                                                                              /* objects.c */
/* sets OBJ_CONTACT, OBJ_GROUND. The maps begin at x = $0100. Things do get left of that in play: a Kong at the left end puts a barrel down at $00F4. The
 * original then looks up words in front of the map; in some layouts these can lie on the stack ($80:01xx), where the C leaves other return addresses.
 * Compared with things kept at x = $E4-$FB in levels of seven layouts: no difference. */
static inline void move_on_map(void)             { ASSUME(knows_terrain()); call(0xB8D5E0); }
static inline u16  ground_height(u16 object)     { ASSUME(knows_terrain()); cpu.x = object; call(0xB8D47C); return cpu.a; }     /* y of the ground under it; $7F00 = none */
static inline void slide_on_slope(void)          { ASSUME(knows_terrain()); call(0xB8D246); }
static inline void turn_xspeed(u16 how)          { ASSUME(how < 43); cpu.a = how; call(0xB8D010); }                      /* towards OBJ_XTARGET + OBJ_XPUSH; how = number in the table $B8D059, which has 43 */
/* $B8B6A3: 0 = under water or no water in the level, 1 = at the surface or above (less than 8 pixels below it), 2 = deeper than 20 (probably) */
static inline u16  depth_in_water(void)          { call(0xB8B6A3); return cpu.a; }
static inline void turn_yspeed(u16 how)          { ASSUME(how < 43); cpu.a = how; call(0xB8CFD4); }                      /* towards OBJ_YTARGET */
/* Movement programs: table $BEF051, 43 of them. They read the kind's constants, too; constant 4 is a number for turn_xspeed() */
/* most of them look at the map */
/* only the programs from 20 on read the map: quiz and shop use 06 and 1C without one */
#define CAN_MOVE(n) ASSUME(((n) & 0xFF) < 43 && (((n) & 0xFF) < 0x20 || knows_terrain()) && (!Constants || mem16((u32)(ConstantsBank & 0xFF) << 16 | (u16)(Constants + 4)) < 43))
static inline void run_movement(void)            { CAN_MOVE(OBJ_MOVEMENT(CurObject)); call(0xBEF039); }                  /* the program in OBJ_MOVEMENT */
static inline void run_movement_program(u16 n)   { CAN_MOVE(n); cpu.a = n; call(0xBEF03D); }
/* contacts: banks $BC, $BE */
static inline void load_hit_box(void)            { ASSUME(OBJ_FRAME(CurObject) < 0x3600); call(0xBCFB58); }                                   /* of the picture shown now */
static inline void fixed_hit_box(u16 kind)       { cpu.a = kind; call(0xBCFB7A); }                     /* one of a list, instead of the picture's */
static inline bool touches_kong(u16 ability)     { cpu.a = ability; return call_carry(0xBCFCB5); }     /* OtherObject; what touched in $09F5 */
/* $09F9: who is tested in this frame; only $BCFA93 and $BCFAAB write it, these two addresses */
static inline bool has_contact_test(void)        { return W8(0x09FB) == 0xBC && (W16(0x09F9) == 0xFCB5 || W16(0x09F9) == 0xFCA5); }
static inline bool touches_player(u16 ability)   { ASSUME(has_contact_test()); cpu.a = ability; return call_carry(mem16(0x0009F9) | (u32)W8(0x09FB) << 16); }  /* by the test set for this frame: other animals can touch, too (probably) */
/* a flying weapon: tells the first thing it meets (OBJ_COLLIDES & abilities) OBJ_MESSAGE |= message */
static inline bool strike(u16 abilities, u16 message) { cpu.a = abilities; cpu.y = message; return call_carry(0xBEBD8E); }
/* has something struck this object? What then: the result of the last test, HIT_... */
static inline bool was_struck(u16 mask)          { cpu.a = mask; return call_carry(0xBEBE14); }
static inline bool kong_contact(u16 how)         { ASSUME(has_contact_test()); cpu.a = how; return call_carry(0xBEBE8B); }         /* how: 3 bits for each kind of attack */
enum { HIT_BEATEN = 0, HIT_HURT_KONG = 1 /* or: struck, and does not mind */, HIT_BOUNCED = 2, HIT_THROWN = 3 };
#define HitResult        cpu.a
/* while a Kong is invincible: whoever they touch is beaten. The argument ends in $5E */
static inline bool touched_by_invincible(void)   { ASSUME(has_contact_test()); cpu.a = Invincible; return call_carry(0xBEBE6D); }
/* the Kong: bank $B8 */
static inline bool ask_kong_action(u16 action)   { cpu.a = action; return !call_carry(0xB8D8BA); }     /* false: one with a higher number was there first */
/* sound: bank $B5 */
static inline void free_other_kong(void)         { active_kong(); other_kong(); call(0xB8A98A); }                                   /* the second Kong comes out, if there was none */
static inline void be_active_kong(void)          { active_kong(); call(0xB8808E); }                                 /* CurObject, PlayerState, Constants */
static inline void protect_kong(u16 object, u16 frames) { cpu.x = object; cpu.a = frames; call(0xB8D1FB); }
static inline void carried_thing_is_gone(u16 object) { cpu.x = object; call(0xB8D4AE); }               /* throw_carried() of area player */
static inline void play_sound(u16 channel_and_effect) { cpu.a = channel_and_effect; call(0xB58003); }

/* ---- small things ---- */
static inline u16 negate(u16 v)                  { return (u16)-v; }
static inline u16 absolute(u16 v)                { return v & 0x8000 ? negate(v) : v; }
static inline bool looks_left(u16 object)        { return OBJ_ATTR(object) & ATTR_FLIP_X; }
static inline u16 forward(u16 object, u16 speed) { return looks_left(object) ? negate(speed) : speed; }
static inline u16 half(u16 v)                    { return (u16)((s16)v >> 1); }
/* the original's cmp + bmi: the sign of the 16-bit difference. As a < b for numbers that are not further apart than $7FFF */
static inline bool below(u16 a, u16 b)           { return (u16)(a - b) & 0x8000; }
static inline bool negative(u16 v)               { return v & 0x8000; }
/* takes the bits of mask from value, the others stay */
static inline void set_bits(u16 address, u16 mask, u16 value) { W16(address) = (W16(address) & ~mask) | (value & mask); }

/* ---- c/objects.c ---- */
u16  set_loop_sound(u16 channel_and_effect, bool on, bool *settled);
void update_loop_sounds(void);
void run_deferred_calls(void);
void record_trail(void);
u16  kong_state_flags(void);                     /* what the active Kong can do in its state: table at $B896B7 */
bool last_kong_is_beaten(void);
bool on_moving_floor(void);
void effect_place(void);
void break_barrel(void);
void break_barrel_pieces(void);
void break_small_pieces(void);
void fall(u16 object);                           /* CONST_GRAVITY, CONST_FALL_MAX */
void turn_by_constant(void);                     /* CONST_TURN */
void push_kong(u16 action, u16 speed);
void start_defeat(u16 animation);
bool forget_if_away(void);
void sound_if_near(u16 channel_and_effect);
void animate_in_water(void);
int  state_table(int *step);

/* ---- c/objects_carried.c ---- */
void barrel(void);
void tnt_barrel(void);
bool strike_with_box(u16 abilities, u16 message);
void hold_in_hands(void);
bool was_picked_up(void);                       /* or destroyed: nothing more to do in this frame */
bool follow_orders(void);                       /* the same while it is held */
bool enter_barrel_cannon(void);
u16  allowed_content(u16 content);

/* ---- c/objects_animals.c ---- */
bool mount_if_touched(void);
void show_animal_icon(void);

/* ---- c/objects_enemies.c ---- */
void enemy(void);
void fall_away(void);
void make_splash(void);
bool near_kong(u16 dx, u16 dy);
bool near_kong_across(u16 dx);
bool near_kong_up(u16 dy);
void put_beside(u16 object, u16 owner);
u16  multiply8(u8 a, u8 b);
void turn_to_kong(u16 self, u16 turning_animation);
#endif
