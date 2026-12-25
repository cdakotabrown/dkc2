/* Types whose routine only loads a number and jumps to the entry of another bank or of $B3C000: $B38668-$B388CD, $B38906, $B3890A. docs/objects.md, "Types"
 * Each is two instructions, `lda #number * 2`, `jml entry`; the entry picks the routine from its own table. Seven entries, 88 types. Three more only jump. */
#include "objects.h"

enum { FIGHT = 0xB68025, FIGHT_2 = 0xB6D171, BOSS_THINGS = 0xBA9000, LAST_THINGS = 0xBAB078, BY_NUMBER = 0xB3D91D, ENEMY = 0xBEB800,
       STAND_IN = 0xBBBC59, KONG_1 = 0xB8967D, KONG_2 = 0xB89670, PASSER = 0x80FA11, PASSER_2 = 0x80FA40 };

/* the entry gets A = twice the number of the type in its table; it ends like every type's routine */
static void enter(u32 entry, u16 twice)
{
    cpu.a = twice;
    set_nz(twice);
    original(entry, OBJ);
}

/* ---- $B68025, docs/bank6a.md ---- */
NATIVE(0xB38668, type_brute, OBJ, 0) { enter(FIGHT, 0x00); }                            /* $078: the brute */
NATIVE(0xB3866F, type_brute_club, OBJ, 0) { enter(FIGHT, 0x02); }                       /* $27C: his other half, with the club */
NATIVE(0xB38676, type_captain_gun, OBJ, 0) { enter(FIGHT, 0x04); }                      /* $268: the captain's other half, with the gun */
NATIVE(0xB3867D, type_shot_at_ape, OBJ, 0) { enter(FIGHT, 0x06); }                      /* $28C: shot that hits the tied ape */
NATIVE(0xB38684, type_ball_for_captain, OBJ, 0) { enter(FIGHT, 0x08); }                 /* $270: ball: what beats the captain */
NATIVE(0xB3868B, type_captain_shot, OBJ, 0) { enter(FIGHT, 0x0A); }                     /* $2A0: everything else he shoots */
NATIVE(0xB38692, type_fight_picture, OBJ, 0) { enter(FIGHT, 0x0C); }                    /* $274: only a picture */
NATIVE(0xB38699, type_fight_picture_2, OBJ, 0) { enter(FIGHT, 0x0E); }                  /* $26C: only a picture */
NATIVE(0xB386A0, type_fight_picture_3, OBJ, 0) { enter(FIGHT, 0x10); }                  /* $29C: only a picture */
NATIVE(0xB386A7, type_fight_rope, OBJ, 0) { enter(FIGHT, 0x12); }                       /* $2A8: rope or wreckage (probably) */
NATIVE(0xB386AE, type_ape_pulled_up, OBJ, 0) { enter(FIGHT, 0x14); }                    /* $294: the ape in level B9 */
NATIVE(0xB386B5, type_tied_ape, OBJ, 0) { enter(FIGHT, 0x16); }                         /* $288: the tied ape */
NATIVE(0xB386BC, type_captain_struck, OBJ, 0) { enter(FIGHT, 0x18); }                   /* $290: the captain, struck away */
NATIVE(0xB386C3, type_ape_rope, OBJ, 0) { enter(FIGHT, 0x1A); }                         /* $280: the ape's rope */
NATIVE(0xB386CA, type_ape_upper, OBJ, 0) { enter(FIGHT, 0x1C); }                        /* $284: the ape's other half */
NATIVE(0xB386D1, type_fight_smoke, OBJ, 0) { enter(FIGHT, 0x1E); }                      /* $298: flies by itself: smoke */
NATIVE(0xB386D8, type_captain_two_parts, OBJ, 0) { enter(FIGHT, 0x20); }                /* $074: makes his other object when it is missing */
NATIVE(0xB386DF, type_captain_part, OBJ, 0) { enter(FIGHT, 0x22); }                     /* $278: only animated */
NATIVE(0xB386E6, type_captain, OBJ, 0) { enter(FIGHT, 0x24); }                          /* $264: the captain */
NATIVE(0xB386ED, type_fight_pieces, OBJ, 0) { enter(FIGHT, 0x26); }                     /* $04C: flies by itself: pieces */

/* ---- $B6D171, docs/bank6b.md ---- */
NATIVE(0xB386F4, type_sword, OBJ, 0) { enter(FIGHT_2, 0x00); }                          /* $2A4: the sword: rear half */
NATIVE(0xB386FB, type_sword_shot, OBJ, 0) { enter(FIGHT_2, 0x02); }                     /* $2CC: its shot */
NATIVE(0xB38702, type_fight_hook, OBJ, 0) { enter(FIGHT_2, 0x04); }                     /* $024: hook to hang on */
NATIVE(0xB38709, type_barrel_for_sword, OBJ, 0) { enter(FIGHT_2, 0x06); }               /* $144: barrel to throw at it */
NATIVE(0xB38710, type_sword_glow, OBJ, 0) { enter(FIGHT_2, 0x08); }                     /* $2D0: glow under it on the lava */
NATIVE(0xB38717, type_sword_front, OBJ, 0) { enter(FIGHT_2, 0x0A); }                    /* $2C8: its front half */
NATIVE(0xB3871E, type_barrel_comes_down, OBJ, 0) { enter(FIGHT_2, 0x0C); }              /* $17C: barrel that comes down and bounces */
NATIVE(0xB38725, type_sword_shooting, OBJ, 0) { enter(FIGHT_2, 0x0E); }                 /* $2C4: picture while it shoots */
NATIVE(0xB3872C, type_sword_beaten, OBJ, 0) { enter(FIGHT_2, 0x10); }                   /* $2B0: the beaten sword */
NATIVE(0xB38733, type_sword_beaten_2, OBJ, 0) { enter(FIGHT_2, 0x12); }                 /* $2B4: the beaten sword, other half */
NATIVE(0xB3873A, type_sword_piece_1, OBJ, 0) { enter(FIGHT_2, 0x14); }                  /* $02C: piece of a beaten sword */
NATIVE(0xB38741, type_sword_piece_2, OBJ, 0) { enter(FIGHT_2, 0x16); }                  /* $030: piece */
NATIVE(0xB38748, type_sword_piece_3, OBJ, 0) { enter(FIGHT_2, 0x18); }                  /* $034: piece */
NATIVE(0xB3874F, type_sword_piece_4, OBJ, 0) { enter(FIGHT_2, 0x1A); }                  /* $038: piece */
NATIVE(0xB38756, type_sword_piece_5, OBJ, 0) { enter(FIGHT_2, 0x1C); }                  /* $03C: piece */
NATIVE(0xB3875D, type_sword_piece_6, OBJ, 0) { enter(FIGHT_2, 0x1E); }                  /* $040: piece */
NATIVE(0xB38764, type_sword_piece_7, OBJ, 0) { enter(FIGHT_2, 0x20); }                  /* $044: piece */
NATIVE(0xB3876B, type_sword_piece_8, OBJ, 0) { enter(FIGHT_2, 0x22); }                  /* $048: piece */
NATIVE(0xB38772, type_egg, OBJ, 0) { enter(FIGHT_2, 0x24); }                            /* $1B4: egg */
NATIVE(0xB38779, type_bird, OBJ, 0) { enter(FIGHT_2, 0x26); }                           /* $224: the bird */
NATIVE(0xB38780, type_bird_head, OBJ, 0) { enter(FIGHT_2, 0x28); }                      /* $228: its head */

/* ---- $BA9000, docs/anim.md ---- */
NATIVE(0xB38787, type_wasp, OBJ, 0) { enter(BOSS_THINGS, 0x00); }                       /* $080: the wasp */
NATIVE(0xB3878E, type_wasp_shield, OBJ, 0) { enter(BOSS_THINGS, 0x02); }                /* $2C0: one of its four shields */
NATIVE(0xB38795, type_wasp_piece, OBJ, 0) { enter(BOSS_THINGS, 0x04); }                 /* $2BC: pieces that fall from it */
NATIVE(0xB3879C, type_wasp_sting, OBJ, 0) { enter(BOSS_THINGS, 0x06); }                 /* $2B8: its sting */
NATIVE(0xB387A3, type_wasp_shot, OBJ, 0) { enter(BOSS_THINGS, 0x08); }                  /* $068: its shots */
NATIVE(0xB387AA, type_ghost_bird, OBJ, 0) { enter(BOSS_THINGS, 0x0A); }                 /* $22C: the ghost bird */
NATIVE(0xB387B1, type_ghost_bird_thing, OBJ, 0) { enter(BOSS_THINGS, 0x0C); }           /* $1C4: things on the way to it */
NATIVE(0xB387B8, type_ghost_bird_body, OBJ, 0) { enter(BOSS_THINGS, 0x0E); }            /* $230: its second half */

/* ---- $BAB078, docs/anim.md ---- */
NATIVE(0xB387BF, type_drip, OBJ, 0) { enter(LAST_THINGS, 0x00); }                       /* $054: drip */
NATIVE(0xB387C6, type_bouncer, OBJ, 0) { enter(LAST_THINGS, 0x02); }                    /* $2AC: bounces, then away */
NATIVE(0xB387CD, type_fight_end, OBJ, 0) { enter(LAST_THINGS, 0x04); }                  /* $098: end of a fight: the picture shakes */
NATIVE(0xB387D4, type_floater, OBJ, 0) { enter(LAST_THINGS, 0x06); }                    /* $184: floats to and fro */
NATIVE(0xB387DB, type_animation_list, OBJ, 0) { enter(LAST_THINGS, 0x08); }             /* $18C: goes through a list of animations */
NATIVE(0xB387E2, type_bubble_maker, OBJ, 0) { enter(LAST_THINGS, 0x0A); }               /* $09C: makes bubbles */
NATIVE(0xB387E9, type_bubble, OBJ, 0) { enter(LAST_THINGS, 0x0C); }                     /* $0A0: the bubble */
NATIVE(0xB387F0, type_flier, OBJ, 0) { enter(LAST_THINGS, 0x0E); }                      /* $050: flies until it is out of the picture */

/* ---- $B3D91D, docs/things.md ---- */
NATIVE(0xB387F7, type_seal, OBJ, 0) { enter(BY_NUMBER, 0x00); }                         /* $304: seal */
NATIVE(0xB387FE, type_rising_air, OBJ, 0) { enter(BY_NUMBER, 0x02); }                   /* $0C4: current of air upwards */
NATIVE(0xB38805, type_side_wind, OBJ, 0) { enter(BY_NUMBER, 0x04); }                    /* $0C0: wind to the side */
NATIVE(0xB3880C, type_bonus_clock, OBJ, 0) { enter(BY_NUMBER, 0x06); }                  /* $138: clock and task of a bonus room */
NATIVE(0xB38813, type_wall_exit, OBJ, 0) { enter(BY_NUMBER, 0x08); }                    /* $124: wall with a way out behind */
NATIVE(0xB3881A, type_exit, OBJ, 0) { enter(BY_NUMBER, 0x0A); }                         /* $094: way out, not visible */
NATIVE(0xB38821, type_draw_kong, OBJ, 0) { enter(BY_NUMBER, 0x0C); }                    /* $070: see docs/things.md, Bugs */
NATIVE(0xB38828, type_half_barrel, OBJ, 0) { enter(BY_NUMBER, 0x0E); }                  /* $154: barrel with stars */
NATIVE(0xB3882F, type_metal_cannon, OBJ, 0) { enter(BY_NUMBER, 0x10); }                 /* $13C: metal cannon */
NATIVE(0xB38836, type_cannon_sign, OBJ, 0) { enter(BY_NUMBER, 0x12); }                  /* $120: sign on a barrel */
NATIVE(0xB3883D, type_barrel_cannon, OBJ, 0) { enter(BY_NUMBER, 0x14); }                /* $140: barrel that shoots the Kongs */

/* ---- $BEB800, docs/enemy.md ---- */
NATIVE(0xB38844, type_car_holder, OBJ, 0) { enter(ENEMY, 0x00); }                       /* $2EC: holder or barrier of the car */
NATIVE(0xB3884B, type_switch_barrel, OBJ, 0) { enter(ENEMY, 0x02); }                    /* $2FC: barrel that switches the barriers */
NATIVE(0xB38852, type_spark, OBJ, 0) { enter(ENEMY, 0x04); }                            /* $2F4: spark */
NATIVE(0xB38859, type_car, OBJ, 0) { enter(ENEMY, 0x06); }                              /* $158: car */
NATIVE(0xB38860, type_driver, OBJ, 0) { enter(ENEMY, 0x08); }                           /* $2F0: driver */
NATIVE(0xB38867, type_ghost, OBJ, 0) { enter(ENEMY, 0x0A); }                            /* $0BC: ghost */
NATIVE(0xB3886E, type_ghost_timer, OBJ, 0) { enter(ENEMY, 0x0C); }                      /* $300: timer */
NATIVE(0xB38875, type_coin, OBJ, 0) { enter(ENEMY, 0x0E); }                             /* $15C: coin */
NATIVE(0xB3887C, type_letter, OBJ, 0) { enter(ENEMY, 0x10); }                           /* $174: letter */
NATIVE(0xB38883, type_race, OBJ, 0) { enter(ENEMY, 0x12); }                             /* $0DC: race */
NATIVE(0xB3888A, type_race_lights, OBJ, 0) { enter(ENEMY, 0x14); }                      /* $310: lights, sign */
NATIVE(0xB38891, type_hummer_once, OBJ, 0) { enter(ENEMY, 0x16); }                      /* $07C: hummer that attacks once */
NATIVE(0xB38898, type_racer, OBJ, 0) { enter(ENEMY, 0x18); }                            /* $30C: racer */
NATIVE(0xB3889F, type_swarm, OBJ, 0) { enter(ENEMY, 0x1A); }                            /* $0D0: swarm */
NATIVE(0xB388A6, type_swarm_mark, OBJ, 0) { enter(ENEMY, 0x1C); }                       /* $0D4: mark */
NATIVE(0xB388AD, type_row_maker, OBJ, 0) { enter(ENEMY, 0x1E); }                        /* $088: row maker */
NATIVE(0xB388B4, type_row_watcher, OBJ, 0) { enter(ENEMY, 0x20); }                      /* $084: watcher */
NATIVE(0xB388BB, type_hummer, OBJ, 0) { enter(ENEMY, 0x22); }                           /* $31C: hummer */

/* ---- only a jump ---- */
NATIVE(0xB388C2, type_stand_in, OBJ, 0) { original(STAND_IN, OBJ); }                   /* $0F0: keeps a place in the level's list, docs/loader.md */
NATIVE(0xB388C6, type_kong_2, OBJ, 0) { original(KONG_2, OBJ); }                       /* $0E8, docs/player.md */
NATIVE(0xB388CA, type_kong_1, OBJ, 0) { original(KONG_1, OBJ); }                       /* $0E4 */
NATIVE(0xB388CE, type_nothing, OBJ, 0) { }                                             /* $0EC: back to the loop at once */
NATIVE(0xB38906, type_passer, OBJ, 0) { original(PASSER, OBJ); }                       /* $314, $80FA11: goes a pixel to the right in each frame (area title) */
NATIVE(0xB3890A, type_passer_2, OBJ, 0) { original(PASSER_2, OBJ); }                   /* $318, $80FA40: the same with a list in OBJ_44 (probably; area title) */
