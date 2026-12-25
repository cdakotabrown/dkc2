# Things: $B3C271-$B3FFFF
C: c/things.c (what they share, platforms, the line at the water), c/things_collect.c (bananas, balloons, barrels with a number), c/things_enemies.c, c/things_exits.c (currents, bonus room, ways out, barrel at the half, seal), c/things_cannon.c (barrels that shoot), c/things.h.
The second half of the types of objects. How an object works: docs/objects.md. $B3C000-$B3C270 is the end of type 1D0 (area objects). $B3F6D8 on is empty.

Units: places in pixels, speeds in 1/256 pixel per frame, times in frames, angles 100 = once round (the barrels: 10000). Numbers are hexadecimal, except where "pixels" or "frames" follows.

## Types
"seen" = looked at in a picture of the running game. Flag f = runs while things are frozen. Stages: hex, with the number of them.

| type | routine | f | stages: how many | spawn numbers | what it is |
|---|---|---|---|---|---|
| 0AC | $B3C271 |  | 0A:24 6C:15 14:13 15:10 |  | line, not visible: a Kong who crosses it sends the water to another height, once |
| 0B0 | $B3C342 |  | 99:32 2C:12 6D:11 23:8 |  | only stands there |
| 170 | $B3C345 |  | 01:14 6E:9 2D:8 6C:7 | 42 | bunch of bananas (seen) |
| 178 | $B3C403 | f | 0B:2 96:2 01:1 0C:1 | 40 | balloon with a face: lives (seen) |
| 028 | $B3C4BA |  |  | 24 | lives one frame, lends its colours to the counters (probably) |
| 1E0 | $B3C4CE |  | 16:4 17:4 18:4 23:4 |  | enemy that runs at a Kong and strikes (seen) |
| 25C | $B3C71D |  | 24:13 23:9 2E:7 62:7 |  | enemy in a coat that throws its hook (seen) |
| 260 | $B3C8DD |  |  | A | the hook (seen) |
| 208 | $B3CA1A |  | 6C:18 01:8 14:8 83:6 |  | blue fish with spikes; blows itself up and bursts (seen) |
| 058 | $B3CB38 |  |  | 86 | its spikes (seen) |
| 204 | $B3CCDC |  | 2C:8 16:5 2F:3 |  | enemy that whirls, catches the Kongs and throws them (seen) |
| 2E4 | $B3D008 |  | 28:10 19:4 2E:4 2F:1 |  | ghost in a cloak that takes things out and throws them (seen) |
| 2E8 | $B3D2F9 |  |  |  | the things: scripts in lists from $FFC9DB on |
| 128 | $B3D57B |  | 08:12 77:1 |  | balloon to ride on, lifted by columns of hot air (seen) |
| 2D4 | $B3D6DD |  | 07:23 29:23 75:4 2C:3 |  | head of a crocodile, to stand on (seen) |
| 180 | $B3D763 |  | 29:5 |  | barrel with its picture: the heads come up for a time (seen) |
| 2F8 | $B3D7F8 |  | 10:41 0F:1 BD:1 |  | barrel with + or - (seen); two other kinds for the car |
| 304 | $B3D939 |  | 14:8 8F:6 |  | seal; blows when it is jumped on (seen) |
| 0C4 | $B3D9CD | f |  | DA 120 | current of air upwards |
| 0C0 | $B3DAD6 | f |  | 7A D0 DC 136 | wind to the side |
| 138 | $B3DC21 | f | each bonus room 1 | CA CC | clock and task of a bonus room |
| 124 | $B3DF48 |  | 17:2 62:2 02:1 |  | wall that can be broken, with a way out behind |
| 094 | $B3DF48 | f | 10:4 11:4 02:3 |  | way out, not visible |
| 070 | $B3E3AF |  |  | 216 21A | not a type routine: see Bugs |
| 154 | $B3E4D9 |  | one in each level |  | barrel with stars: one begins here again (seen) |
| 13C | $B3E65C |  | 07:1 0A:1 0C:1 18:1 |  | metal cannon (seen); needs a cannon ball |
| 120 | $B3E682 |  |  | 44 46 128-132 | sign on a barrel (seen) |
| 140 | $B3E768 |  | 2D:154 25:50 80:48 |  | barrel that shoots the Kongs (seen) |

The types from 304 on enter by $B3D91D: the second word of the type table picks one of 11 addresses behind it.

## Shared
| address | name | what |
|---|---|---|
| $B3C6C0, $B3C6AF | sees_kong(across, up_down), ..._on_ground | two bytes each: pixels behind / in front, below / above. Not seen, behind, in front. The second one asks for the ground under the Kong, so a jump does not help |
| $B3CB55 | run_script | commands for 208 and 2E4, see below |
| $B3D46C | put_off | the routine runs when all objects have moved ($B38342) |
| $B3D485 | move_from_home | platforms: the program moves the place in OBJ_22, OBJ_28; the picture is one frame behind |
| $B3D4AE | carry_kongs | finds everybody in the box who can stand; takes them along |
| $B3E3B3 | draw_kong | draws the Kong to the object; called by bank B6 |
| $B3F431, $B3F437 | multiply_and_divide, divide_long | 24 bits by 8 with the hardware's divider |
| $B3F4C0, $B3F4CA | minus_sine, minus_cosine | table $B3F4D8, 256 words, -255 to 255; 0 is up in the C of the barrels |

**On a platform** ($B3D4EB): somebody falls and was not deeper than 3 pixels below the upper edge in the frame before. Then the floor height, the way the platform goes (OBJ_PARAMETER) and the speed (that of the platform + 300) are written to them. For the active Kong the edges go to $0A26, $0A28.

## Script of a flying enemy
Address in OBJ_50, bank of the constants. A byte below 80 = field of the object, then a word for it. Others:

| byte | operands | what |
|---|---|---|
| FF | | stops |
| FE | address | goes on there |
| FD | number | animation |
| FC | frames | waits |
| FB | two words | waits until sees_kong() |
| FA, F9 | address / - | call and return, one deep (OBJ_4E) |
| F8 | | waits for the object's own code |
| F7 | | the object does not come back when it was left behind |
| F6 | x, y | waits until a Kong crosses one of the lines; 0 = no such line. No script of 208 or 2E4 has it |

The step of the state (OBJ_STATE, high byte) says what it waits for: 0 reads, 1 FC, 2 FB, 3 FF, 4 F8, 5 F6; bit 3 = F7.

## Enemies
| type | states |
|---|---|
| 1E0 | 0 walks, 1 has seen a Kong, 2 turns or gets ready, 3 strikes, 4 swords stuck (a second hit box, 0D), 5 rests, 6 goes on, 7 beaten. The animation changes 3-6 |
| 25C | 0 looks, 1 throws, 2-3 rests, 4 beaten; 5-9 the same without looking: throws every OBJ_4E frames when the picture has come up to it |
| 260 | 0 starts with speed, distance and brake of its thrower (OBJ_22, OBJ_28, OBJ_VISIBLE), 1 flies out and back, 2 its thrower is beaten: flies on |
| 208 | 0 swims by its script, 1 bursts: 8 spikes, 4 of them straight or 4 slanting, 2 beaten |
| 204 | 0 waits, 1 looks, 2 starts, 3 comes, 4 dizzy: can be jumped on, 5 holds the Kongs, 6 throws, 7 as 4 with its animation, 8 beaten |
| 2E4 | 0 flies by its script, 1 opens, 2 takes a thing, 3 holds it out, 4 lets go, 5 waits, 6 beaten |
| 2E8 | 0 rolls, 1 explodes, 2 breaks on the ground, 3 becomes a chest (1C0), 4 becomes a cannon ball (1B0) |

204: while it whirls, a Kong who comes down on it is caught; one who touches it from the side is hurt. It throws with request 14, as if from a barrel. Its list (OBJ_4C): bytes frames without gravity, frames without steering; words speed across, how much that may vary, speed up. It takes nobody who flies out of a barrel upwards or is on the way into one.
2E4: the list in OBJ_GROUND, 12 bytes: +0 script, +2, +4 speeds, +6, +7 its place in the hand, +8 program, +9 what ends the general state (docs/objects.md), +A contact word. The thing's own numbers wait in fields of the ghost.

## Barrels that shoot (140, 13C)
| off | name | meaning |
|---|---|---|
| 04, 08 | HOME_X, HOME_Y | place without its way |
| 22, 28 | WAY_SLOWEST, WAY_FULL | speeds on its way |
| 26 | TURNS_INTO | animal 0-4 (190 + 4n), or stage and entrance |
| 2A | FLAGS | 8000 goes back, 4000 moves, 2000 the button was pressed, 1000 somebody is in it, 0800 lets Kongs in |
| 2C | SHOT | low byte speed, high byte time |
| 36 | CAMERA_AT | tile of 256 pixels to look at, 0 = the barrel |
| 38, 3A | WAIT, TURNING | frames; angle per frame |
| 3C | SIGN | object |
| 3E | ONLY_AFTER | state 0E: only there when the level was begun at this entrance |
| 42 | REST_AND_AIM | two bytes: angle at rest, angle to fire at |
| 44 | TIME_IN | goes down by 3 each frame, 0 = no limit |
| 46 | KIND | below |
| 48 | ANGLE | 0 = up, clockwise |
| 4A-4C, 4E, 52 | WAY, WAY_LENGTH, WAY_EASE | place on its way, length, slower so many pixels before the ends |
| 50 | PAUSE | frames it stops at each diagonal |
| 5C | MARK | entry in the level's list $7E9128 |

KIND, and the sign that was seen:

| bit | what | sign |
|---|---|---|
| 0001 | only for type E8 (the Kong with the yellow hair) | the face |
| 0002 | only for type E4 (the Kong with the red cap) | face; both bits: for nobody |
| 0004 | fires by itself | an arrow, when it never turns |
| 0008 | not visible until somebody is in it | |
| 0010 | the pad moves it | a cross and the time |
| 0020 | its way begins at once, not when a Kong is in it | |
| 0080, 0100 | goes to the side, up and down | |
| 0200, 0400 | mirrored | |
| 0800 | fires at once in the direction it has | |
| 1000 | the pad turns it | a bent arrow and the time |
| 2000 | leads to another stage | B |
| 4000 | another curve for the speed in flight (K_VAR4E of docs/player.md) | |
| 8000 | the Kongs become an animal | the animal |

| state | what | goes to |
|---|---|---|
| 0 | starts, makes its sign | 1 |
| 1 | waits. Message 8 (a cannon ball) opens a 13C | 2, by the routine that the Kongs' request 10 calls ($B3EF84) |
| 2 | somebody is in it | 3, 8, A or C by KIND |
| 3 | turns to its aim | 4 or 9 |
| 4 | fires in the next frame | 5 |
| 5, 6 | has fired; turns back | 1 |
| 7 | only the camera; nothing seen sets it | |
| 8 | goes round, or is turned | 4 |
| 9 | is moved by the pad | 4 |
| A, B | swings between its two angles, with a pause | 4 |
| C | shakes: 40 frames, then the Kongs are an animal and it breaks | 5 |
| D | the Kong inside has got lost | 1 |
| E | see ONLY_AFTER | 0 |

The shot goes to the nearest eighth of a turn (with 0004 a sixteenth); speed = low byte of SHOT * sine / 4. A second Kong who is thrown into it goes in alone (request 0F, $B3F069); the other flies after.

## Ways out
Type 094, and 124 after its wall is broken. A Kong goes out when all of this holds: not busy, not leaving, the object in the picture, the feet within 5 pixels (deep in water 1B) of its floor, less than 16 (hex) across, on the ground for two frames, the pad to that side. In a car: when the car drives there. Then request 2B calls $B3E1E2, or $B3E2F4 for a fight that is won.
A wall (124) breaks by a message, or when the rhinoceros or the swordfish (19C, 1A0) runs into it with speed 4FF or more.

| off | what |
|---|---|
| 42, 44 | stage and entrance, FFFF = map |
| 46 | 0 to the left, 1 to the right |
| 48 | y of the feet, from its own |
| 4A | pixels they walk behind it |

## Bonus room (138)
OBJ_42 bits 0-1 = task: 0 only get there, 1 beat all (OBJ_44 of them), 2 collect bananas (OBJ_44, decimal). OBJ_46 seconds, OBJ_48 frames of a second and frames left. When the task is done, $0923 bit 0 is set and three sounds play; the prize sets GameFlags2 bit 1, and that ends the room (request 27). Time over: request 28. For task 2 the bananas are kept in $19D8.
States 0 makes the second digit, 1 runs, 2-5 nothing, 6-7 prepares, 8 over, 9 won, A-B lost.

## Air
0C4: list of 6 bytes: y down to which it holds, where (8000 + x: only on one side of x; 4000 which), blows or not. 0C0: list of 4 bytes: x, address of a program (how, frames ...; 2 = from the start). Both set MistSpeed $19BE; 0C0 also Wind $19C0, 0C4 request 0C and the largest speed upwards for state 69.

## Colours of the Kongs ($B3E3E7)
Bits 0 and 1 of $0919 are asked for by others (cold water and ice, docs/scene.md); when one differs from $091B it goes on or off: request 25 (stunned) and colours; at the end the two colours change 15 times, every 4th frame.

## Copy protection
| where | what it adds up | when it is wrong |
|---|---|---|
| up to $B3C313 (type 0AC) | 54 words from $80848B, one at each byte, must be 20CB | the water does not move |
| $B3DF66 (types 094, 124) | the words $8083F7-$8085DE, turned and combined | the way out leads to the map |

## Bugs of the original (kept)
| where | what |
|---|---|
| $B3C5E0 | 1E0, state 6 to 0: register Y is the Kong, not the enemy: the Kong's word 48 gets their target speed when it is 0 |
| $B3D312 | 2E8, state 1: after it has exploded and is gone it runs on into state 2 for this frame |
| $B3D3F9 | when it bursts, the result is the carry flag that $BB82B8 happens to leave |
| $B3D0AE | 2E4, state 5: goes on with register Y after a contact that hurt a Kong; Y is not the ghost any more: it reads and writes in low memory |
| $B3EDA9 | `and $2000` where `and #$2000` is meant: reads a register that does not exist. The console gives the last byte on the bus, 20: the value is 2020 |
| $B3EFBA | the Kong's speeds, message and contact word get the word OBJ_COLLIDES instead of 0. State 11 does not use them (probably) |
| $B3E2D0 | asks for animation A3, which the first Kong's number can never be (probably) |
| $B3CA85, $B3C71D | without a free slot they write to low memory |
| $B3E123 | a Kong who is caught (states 5B, 5C) when there is no car: "on the ground" is read from $001E instead of from the Kong |
| $B3D801 | the barrels with + and -: as long as the ghost of the stage is not there ($0D5A = 0) they read and write low memory for it. Seen with barrels put beside the start, not in play |
| $B3D46C | the list of routines put off has room for 8; more would run over $0A26. No level has so many platforms at a time (probably) |
| type 070 | its routine ends with `rtl`, a type's routine must jump: it would crash. A script exists, nobody seen makes one |
| type 170 | the bunch holds 0A, which is no decimal number. Added in decimal it is 10, because the processor only looks for "more than 9": right all the same |
| $B3D4EB | speed and distance share one test: somebody who rises slowly counts as standing on it |

## Traps
| | |
|---|---|
| scripts of animations in code | the animations of 204 and 2D4 call pieces of script at $F9EA59-$F9EABD and $F9EBDF-$F9EC22, between routines of bank $B9. run_animation() of c/objects.h forbids that; run_animation_in_code() in c/things.h allows it |
| $2000 | see Bugs, $B3EDA9: a bus that gives 0 there is wrong; the barrel then never rolls on to the next eighth of a turn |
| 180, state 3 | is not a barrel: the picture that the barrel's animation makes; its OBJ_48 is not used and holds anything |

## Never used
| | |
|---|---|
| $B3CB78-$B3CB8B | a second copy of the table of run_script |
| $B3D9AD, $B3DB7C-$B3DBA8, $B3E2B4 | code or tables without a way there |
| $B3DE13-$B3DE25 | behind an `rts` |
| $B3F388 | moves a barrel up and down only; no caller |
| state 7 of 140 | nothing seen sets it |

## Not C
| address | why |
|---|---|
| what "Never used" lists | dead |

$B3D91D (four instructions that jump on to the routine of the type, types from 304 on) is type_by_number() in c/things_types.c since 2026-12-24. Number $0C (type 070) is left out by an ASSUME: its routine ends with `rtl`.

## Checked by
tools/ccheck.py, 142 routines, 2026-12-24. Many of these types stand in few levels, and random play seldom meets them. So a private test program puts a thing beside, below or above the active Kong every 75 frames, and for some
cases drives the pads: jumps on the enemy that whirls, throws the other Kong into a barrel, runs into a wall on the rhinoceros. The game's own code makes the things ($BB8432) from the scripts of the levels.

| run | what it printed |
|---|---|
| all 144 levels, in six parts | 0 FAIL in each; 19 to 47 PASS, 3.6 million comparisons |
| 12 levels, attract mode and all replays | 32 PASS, 93 FORCED, 10 WEAK, 0 FAIL, 7 NODATA |
| best result of each routine over all runs, with the things put in | 125 PASS, 13 WEAK, 4 FORCED, 0 NODATA, 0 FAIL |
| `tools/playcheck.py --only objects2 --levels all --frames 2000` | 145 of 145 plays identical, 29700 fingerprints, 122482 calls of C |
| the same with 13 kinds of things put in, 12 levels | 13 of 13 plays identical, 4500 fingerprints, 47519 calls of C |
| `tools/ccov.py show` | 1 of 2167 lines never run in a comparison |

FORCED (no real call that was compared by itself, only invented ones): sees_kong_far, lower, walk_out_animation, start_blinking.
WEAK (change no memory; their results were compared): minus_sine, minus_cosine and their far forms, may_catch, room_is_won, not_leaving, exit_in_picture, at_exit, kong_on_ground, pushes_out, animal_goes_on, hide_animal.
The line never run is NOT_A_STATE of the barrels: a state above 0E.

- One number was spoiled in each of the five files. The checks noticed all five, but the one of c/things_enemies.c, of c/things_exits.c and of c/things_cannon.c only when the test program made the case (a catch, a wall, a Kong in the barrel).
- The branch of $B3EDA9 (the barrel rolls on to the next eighth) was compared with a private copy of pc/src/bus.c that gives 20 at $2000-$20FF. With the bus as it is, nothing gets there.
- With barrels to other stages put into level 1 or 12 (decimal) the game stops with `stp` at $B4B31A, in the original's code as well: the entrance does not fit.
- Script command F6 was made to run by setting the script of a fish to places in bank $FF where such a byte is.
- Taking only the best single run of each routine, the comparisons ran 3164 of 3172 instructions of the original. Missing there: five of send_kongs_off (the way on an animal; other runs took it), and $B3E4B9, $B3E4BC, $B3E4C0 of color_blinks (a borrow that cannot come).

## Open
- 0B0, 0AC, 028, 094, 124, 0C4 and 0C0 have no picture of their own that was seen; what the table says comes from the code.
- Who makes 028, and what stage has a barrel for nobody (bits 0 and 1 both set).
