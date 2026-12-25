# Objects: $B38000-$B3BFFF
C: c/objects.c (frame, shared helpers), c/objects_types.c (the types that only jump on), c/objects_enemies.c, c/objects_water.c, c/objects_air.c, c/objects_carried.c (barrels, chests, what is in them), c/objects_animals.c, c/objects_small.c (hooks, signs, the target, effects); c/object.h (fields, for everybody), c/objects.h (helpers, routines of other banks).
Everything that moves is an object: a block of $5E bytes with a type; the type's routine runs once per frame. $B3C000 on belongs to area objects2 (docs/things.md); the enemies' shared helpers and prizes in bank $BE are in docs/enemy.md.

Units: places in pixels, with 1/256 pixel in the high byte of the word before. Speeds in 1/256 pixel per frame, negative = up or left. Times in frames. Numbers are hexadecimal, except where "pixels" or "frames" follows.

## A frame
ObjLoop $B38007, called once per logic frame:

| step | what |
|---|---|
| 1 | clears the counters of the humming sounds ($19AA-$19B3) and the attack boxes ($BCFA78) |
| 2 | for each of the 24 blocks from $0DE2 to $16B1 with a type: $64 = block, jump through the table $B38348. The two Kongs are the first two blocks |
| 3 | $B8805E: one request for the Kongs (docs/player.md) |
| 4 | run_deferred_calls $B38342: calls that objects have put off until all have moved, last one first |
| 5 | record_trail $B38280: where the active Kong is, for the other one who walks behind; 32 steps |
| 6 | update_loop_sounds $B380F0: starts and stops the humming sounds |

A type's routine is not called but jumped to, and ends with `jml [$05A9]`; $05A9 = $B38052 (normal) or $B380D5 (while something is frozen).

FreezeFlags $0A36, for FreezeTime $0A38 frames:

| bit | effect |
|---|---|
| 80 | no object runs |
| 04 | things stand still, except types with flag bit 0 in the type table |
| 08 | the active Kong stands still |
| 10 | the other Kong stands still |

## The block
c/object.h has the names. Proven = seen in the code of several types, or compared in play.

| off | name | meaning |
|---|---|---|
| 00 | OBJ_TYPE | 0 = free; type number = byte offset into the type table, always a multiple of 4 |
| 02 | OBJ_LAYER | drawing order, larger = nearer |
| 04, 06 | OBJ_X_FRACTION, OBJ_X | place in the level; the maps begin at x = 100 |
| 08, 0A | OBJ_Y_FRACTION, OBJ_Y | of the feet (probably) |
| 0C | OBJ_0C | own use of each type |
| 0E | OBJ_GROUND_BELOW | distance to the ground; own use of types that do not walk |
| 10 | OBJ_GROUND | kind of ground: bits 0-2 slope, bit 8 = pit or moving floor |
| 12 | OBJ_ATTR | as in OAM: 4000 = looks left, 3000 priority, 0E00 palette |
| 16, 1A | OBJ_FRAME_SHOWN, OBJ_FRAME | picture in VRAM, picture wanted |
| 1C | OBJ_VISIBLE | C000 = not drawn; 4000 is toggled to blink |
| 1E | OBJ_CONTACT | what the last move ran into; high byte = the frame before |
| 20, 24 | OBJ_XSPEED, OBJ_YSPEED | |
| 26, 2A | OBJ_XTARGET, OBJ_YTARGET | speeds that they go to |
| 2C | OBJ_XPUSH | added to the target: wind, slopes |
| 2E | OBJ_STATE | low byte state, high byte step in it; bit 7 = general state |
| 30 | OBJ_COLLIDES | what may touch it |
| 32, 34 | OBJ_MESSAGE, OBJ_SENDER | what happened to it, and who did it |
| 36-40 | OBJ_ANIMATION ... OBJ_ANIM_FLAGS | animation: number, time, speed (100 = normal), script, routine, flags |
| 42-50 | OBJ_42 ... | own use of each type and of the movement programs |
| 52 | OBJ_MOVEMENT | low byte movement program (table $BEF051, 43 of them), high byte its step |
| 54 | OBJ_CONSTANTS | bank FF: the numbers of this kind |
| 56 | OBJ_PLACE | 1 + index in the level's list, 0 = not from there. In a general state: the object that holds it |
| 58 | OBJ_RANGE | how far off the screen it is given up |
| 5A | OBJ_AWAY_TIME | high byte: frames until then |
| 5C | OBJ_PARAMETER | from the level's list |

The numbers of a kind (bank FF, constant()):

| word | meaning |
|---|---|
| 0, 2 | gravity, largest falling speed |
| 4 | how fast speeds go to their target: index into $B8D059 |
| 6 | speed |
| 8 | what beats it and how it hurts: 3 bits for each kind of attack |
| A, C | animation and state when beaten |
| E, 10 | ... when it has hurt a Kong |
| 12, 14 | ... when a Kong has bounced off |

## Where objects come from
| way | |
|---|---|
| the level's list | bank FE: a word for each stage, then 8 bytes for each thing; the 4th word is an offset into $FBE800, there the address of a spawn script in bank FF |
| by number | spawn(n): table $FF047E, 274 words |
| by script | spawn_script(address) |

Scripts: docs/loader.md. An object that has left the screen is given back and made again when the camera returns (leave_if_away), or gone for good (remove_if_away, or forget_place when it was beaten).

## States
Most types begin with `jsr $B3A369` (state_table) and a table of addresses **behind** the jsr. It does not return: it takes the state from OBJ_STATE and jumps, with A = step * 2, X = address of the table, Y = object.

**General state** (bit 7, $B3D249): another object holds this one. Type 2E4 makes a thing and holds it ($B3D0F1 sets the bit and keeps speed and movement program in its own fields); the held one follows a movement program of its holder until something ends it. What can end it is in the low 7 bits of OBJ_ANIM_FLAGS: 0 = only the program itself, 1 = contact with a Kong, 2 = a message or contact with a Kong. Then it gets its own numbers back.

## Contacts
| result | |
|---|---|
| HIT_BEATEN 0 | the Kong or the weapon has beaten it |
| HIT_HURT_KONG 1 | the Kong is hurt, or it was struck and does not mind |
| HIT_BOUNCED 2 | the Kong is thrown back up |
| HIT_THROWN 3 | the Kong is thrown back |

Order in every enemy: was_struck (messages), touched by an invincible Kong, load_hit_box + kong_contact.

## Types
"Stages" = the stages that have most of them, in hex. "seen" = looked at in a picture of the running game. Flag f = runs while things are frozen.

| type | routine | f | stages: how many | spawn numbers | what it is |
|---|---|---|---|---|---|
| 000 | $B3819B |  |  |  | only shown: a mark left from development ($05BB); in the game it goes at once |
| 004 | $B3819B |  |  |  | only shown: a mark left from development ($05BB); in the game it goes at once |
| 008 | $B381EB |  |  | 11A 144 146 148 14A 14C 14E 150 | an animation that ends itself |
| 00C | $B392DE |  |  | 26 | animation only |
| 010 | $B392E5 |  |  | 28 2A 2C | small red-brown shot that falls out of the level after it has hit something (seen) |
| 014 | $B3B03B | f |  | 4E 50 52 54 6E 70 72 DE | moved by its program only |
| 018 | $B3919D |  |  | 2E | brown splinter that flies in an arc (seen) |
| 01C | $B3919D |  |  | 30 | splinter |
| 020 | $B3919D |  |  | 32 | splinter |
| 05C | $B395F8 |  |  | 84 | the hook's other part |
| 060 | $B39739 |  |  | 60 62 | pieces of a barrel, chest, crate |
| 064 | $B39739 |  |  | 64 66 68 6A | pieces of a barrel, chest, crate |
| 06C | $B3BE52 |  | 05:6 25:6 2C:5 17:4 18:3 2E:3 |  | shooter: throws what its list says |
| 08C | $B38201 |  |  | 22 | watches a group of things that come and go together |
| 090 | $B3819B |  |  |  | only shown: a mark left from development ($05BB); in the game it goes at once |
| 0A4 | $B3BBAF |  |  |  | makes a sound |
| 0A8 | $B3BC12 |  |  |  | dead: calls into the middle of an instruction |
| 0B4 | $B39200 |  |  | D2 D4 D6 D8 E4 | strews things along its way |
| 0B8 | $B39200 | f |  | E6 | strews things along its way |
| 0C8 | $B3A331 |  |  |  | does nothing; nothing makes it |
| 0CC | $B39BB4 |  |  |  | what falls out of a crate |
| 0D8 | $B388D1 |  | 04:4 05:3 03:2 06:1 |  | line: who is above it is drawn in front |
| 0E0 | $B3820F | f |  | 0 | invincibility: lets the Kong change colour and hums |
| 0F4 | $B381B1 |  |  |  | like 000, development |
| 0F8 | $B381F2 |  |  |  | like 08C, development |
| 0FC | $B38208 | f |  | 14 | an animation that ends itself |
| 100 | $B38268 | f |  | 16 94 | an animation, for a given time |
| 104 | $B3936F | f |  | 7C | animation only |
| 108 | $B38925 |  |  | 96 | shot: a white web; counted in $19A6 (seen) |
| 10C | $B38208 |  |  | 18 1A | an animation that ends itself |
| 110 | $B3890E |  |  | 1C 1E 20 | goes along with the active Kong |
| 114 | $B39164 |  |  |  | dead |
| 118 | $B38959 |  |  | 98 | rises, waits, then moves by a program and can be hit |
| 11C | $B394A0 |  |  | 6C | sign on the barrel with the second Kong |
| 12C | $B392AA | f |  | 2 | shows the word $0911 as a place on the screen |
| 130 | $B3A693 | f |  | C 4C | splash |
| 134 | $B38FC0 | f |  |  | the small picture of the animal |
| 148 | $B39788 |  | 15:2 2E:2 03:1 07:1 08:1 0B:1 |  | crate with the shape of an animal on it: broken from outside (seen) |
| 14C | $B39857 |  | 04:16 11:12 2C:12 02:11 0B:9 23:8 |  | barrel that shoots the Kongs (seen) |
| 150 | $B39A6F |  | 0A:2 14:2 97:2 04:1 2C:1 2E:1 |  | barrel with ! on it: makes invincible (seen) |
| 160 | $B3A238 | f | 02:1 03:1 04:1 05:1 06:1 07:1 |  | target at the end of a level: the red plate (seen) |
| 164 | $B3A1C1 | f |  | 80 | target: the barrel on it |
| 168 | $B3A1B2 | f |  | 7E | target: a prize (probably) |
| 16C | $B3A0C8 | f |  | 82 | target: shows the prizes in turn |
| 188 | $B39368 |  |  |  | animation only |
| 190 | $B38A38 |  | 1C:1 74:1 8B:1 9D:1 A4:1 A5:1 |  | spider to ride (seen) |
| 194 | $B38B08 |  | 73:1 7B:1 7F:1 |  | snake to ride; does not mind the moving floor (seen) |
| 198 | $B38C06 |  | 13:9 2D:1 A0:1 A1:1 A2:1 A3:1 |  | parrot to ride (seen) |
| 19C | $B38A38 | f | 70:1 76:1 B2:1 B7:1 |  | rhinoceros to ride (seen) |
| 1A0 | $B38DA6 |  | 83:1 92:1 |  | swordfish to ride (seen) |
| 1A4 | $B39DCC |  | 80:3 0C:2 11:2 14:1 19:1 28:1 | BA | barrel to carry (seen) |
| 1A8 | $B39376 |  | 2E:6 05:5 11:5 13:5 14:5 6C:5 |  | barrel with DK on it: the second Kong is in it (seen) |
| 1AC | $B3AA92 |  | 80:21 19:10 6D:7 96:6 07:5 08:4 |  | enemy in a barrel, looks out and pushes (seen) |
| 1B0 | $B39AC3 |  | 7E:5 8D:2 0A:1 0C:1 2C:1 2F:1 |  | cannon ball, red (seen) |
| 1B8 | $B394CA |  | 25:5 08:1 16:1 | AE 18A | barrel with TNT on it (seen) |
| 1BC | $B39580 |  | 03:3 0B:3 0C:2 29:2 0A:1 13:1 |  | small crate: bursts at the first thing it touches (seen) |
| 1C0 | $B39C9A |  | AC:7 04:6 2C:6 07:5 18:3 17:2 |  | treasure chest: something is in it (seen) |
| 1C8 | $B39AC0 |  |  |  | only stands there; nothing makes it |
| 1CC | $B38A2C | f |  | 4 6 | there as long as something is carried |
| 1D0 | $B3BF57 |  |  | 78 | the shot of type 06C: a barrel or a cannon ball, thrown up or sideways (seen) |
| 1D4 | $B3B03B |  |  | 8 74 76 CE E2 E8 | cloud of dust, moved by its program (seen) |
| 1D8 | $B3B04D | f | 04:9 8F:9 08:6 B2:6 19:4 0A:3 |  | big ape-like enemy: gets angry when it is jumped on, and runs (seen) |
| 1DC | $B3A739 |  | 0A:13 0C:8 2C:5 0B:3 11:3 13:3 |  | beetle: falls on its back, can be carried (seen) |
| 1E4 | $B3A45A |  | 03:15 0C:10 17:9 28:9 9A:8 04:6 |  | rat: walks by its program (seen) |
| 1E8 | $B3AC15 |  |  | 38 3A 3C 3E | enemy with a barrel round it, walks after the Kongs |
| 1EC | $B3A45A |  | 03:7 0A:7 24:7 04:5 76:5 70:4 |  | big lizard or crocodile, dark: walks by its program (seen) |
| 1F0 | $B3A411 | f | 96:15 62:13 18:11 07:10 19:8 99:8 |  | low broad enemy with a round back; runs on while things are frozen (seen) |
| 1F4 | $B3A45A |  |  |  | plain enemy: walks by its program |
| 1F8 | $B3B8F0 |  | 01:21 15:15 14:14 6C:5 83:4 8F:3 |  | long flat fish, moved by its program, hums (seen) |
| 1FC | $B3A45A |  | 62:20 11:17 16:10 8F:9 19:6 99:5 |  | porcupine: walks (seen) |
| 200 | $B3A45A |  | 0A:7 0C:7 6D:5 79:5 29:4 2F:4 |  | long thin climber (its colours were wrong in the test stage): moves by its program (seen) |
| 20C | $B3B524 |  | 01:13 14:7 6C:7 15:6 90:4 |  | puffer fish: swims to and fro, shoots at the Kong (seen) |
| 210 | $B3B2F0 | f | 0A:3 8F:3 |  | purple fish under the surface, follows the Kongs, cannot be beaten (seen) |
| 214 | $B3BC6B |  | 2C:23 17:16 6D:12 25:9 24:7 2F:7 | B4 B6 | vulture: waits, flies off, swoops (seen) |
| 218 | $B3A426 |  | 13:84 23:57 2E:55 6E:52 16:50 96:49 | 21E | wasp: flies by its program, hums (seen) |
| 21C | $B3BAA1 |  | 05:26 9B:14 04:12 17:9 6E:6 29:4 |  | hopper with a long tail (seen) |
| 220 | $B3A435 |  | 29:20 2C:19 0A:9 BB:9 16:8 2E:8 |  | dragonfly: flies by its program, hums (seen) |
| 234 | $B3B94F |  | 6C:20 01:10 90:6 15:4 8F:3 |  | starfish: spins and darts at the Kong again and again (seen) |
| 238 | $B381EB | f |  | 34 36 18E 194 | an animation that ends itself |
| 23C | $B391F5 |  |  | 48 4A B8 | cloud of dust (seen) |
| 240 | $B39739 |  |  |  | pieces, nothing makes them |
| 244 | $B39739 | f |  |  | pieces, nothing makes them |
| 248 | $B391F5 | f |  | 56 | $B391F5; 250 swings up and down |
| 24C | $B391F5 |  |  | 58 | $B391F5; 250 swings up and down |
| 250 | $B391CE |  |  | 5E | $B391F5; 250 swings up and down |
| 254 | $B39615 |  | 19:26 88:4 |  | "hook": red rope with a head that stands up by itself, to hang on (seen) |
| 258 | $B3A03E |  | 2E:3 07:2 15:2 62:2 6C:2 02:1 |  | wooden sign: no animals beyond this (seen) |
| 2D8 | $B39615 |  | 29:21 2C:5 |  | "hook": the same, thin and white (seen) |
| 2DC | $B39BB4 |  |  |  | what falls out of a crate; nothing makes it |
| 2E0 | $B38EAD |  | 01:4 82:1 |  | lamp fish, swims beside the active Kong and gives light (probably) (seen) |
| 308 | $B3A037 | f |  | 122 124 126 | animation only |

Types whose routine is only a jump with a number in A (the 0 to 22 of that bank's table), or lies behind $B3C000. The jumps ($B38668-$B388CD: `lda #number * 2`, `jml entry`, 7 bytes each; $B388C2-$B388CE, $B38906, $B3890A: a `jml` alone) are in c/objects_types.c, one line for each type with its name:

| types | goes to |
|---|---|
| 078 27C 268 28C 270 2A0 274 26C 29C 2A8 294 288 290 280 284 298 074 278 264 04C | $B68025, bank B6 |
| 2A4 2CC 024 144 2D0 2C8 17C 2C4 2B0 2B4 02C 030 034 038 03C 040 044 048 1B4 224 228 | $B6D171, bank B6 |
| 080 2C0 2BC 2B8 068 22C 1C4 230 | $BA9000 |
| 054 2AC 098 184 18C 09C 0A0 050 | $BAB078 |
| 304 0C4 0C0 138 124 094 070 154 13C 120 140 | $B3D91D, area objects2 |
| 2EC 2FC 2F4 158 2F0 0BC 300 15C 174 0DC 310 07C 30C 0D0 0D4 088 084 31C | $BEB800 |
| 0E4 0E8 | $B8967D, $B89670: the two Kongs |
| 0F0 | $BBBC59: a stand-in without a picture that keeps a place in the level's list until it is out of view (area loader) |
| 0EC | $B388CE: `jml [$05A9]`, does nothing |
| 314 318 | $80FA11, $80FA40 |
| 0AC 0B0 170 178 028 1E0 25C 260 208 058 204 2E4 2E8 128 2D4 180 2F8 | $B3C000 on, area objects2 |

## What is in a treasure chest (type 1C0)
OBJ_42 is an index into 28 scripts at $FF1A8E (become_content $B39C39). The thing falls as type 0CC and then turns into:

| content | becomes type |
|---|---|
| 00 0B 14-19 | 170 |
| 01-04 | 174, four kinds |
| 05 | 1A8, the barrel with the second Kong |
| 06 | 1B8, TNT barrel |
| 07 | 150, invincibility barrel |
| 08-0A | 178 (floats in the air, stops at a height) |
| 0C-11 1A 1B | 15C |
| 12 | 1B0, cannon ball |
| 13 | another chest; OBJ_44 counts, and the last one has the content OBJ_46 |

## Bugs of the original (kept)
| where | what |
|---|---|
| $B39D42 | type 1C0: when there is no room for what is inside, the slot keeps type 1; in the next frame it jumps through $B38349 (probably a crash) |
| $B3B8xx, $B3BA04 | type 234 with step 1 goes on with the register that says who has touched it: its range of sight comes from that object, or from memory $000C |
| $B3BD95 | type 214 flying to the right: the test "past the left edge" is the wrong way round, so it goes as soon as it is not past it |
| $B3A79B and two more | the beetle: `lda #$1E` for the push is overwritten by the speed: the Kong is not pushed |
| $B3A8xx | the beetle beaten in the hands: its Y speed is an address |
| $B3A46F | armoured enemies: bit 7 of OBJ_COLLIDES is set at the address of the state table, in ROM: no effect |
| $B3AFD7 | above the Kong the limit for x is used for the height, too |
| $B3AAxx | the barrel enemy works out OBJ_COLLIDES and does not store it |
| $B3B194 | the runner beaten by the moving floor turns away from whatever Y points to |
| $B3A45A | an enemy without an animation for its end would loop for ever on the moving floor. No kind is like that (not checked for all) |
| $B3B753 | aim() counts in bytes: wrong beyond 255 pixels |
| $B39DB0 | a word is masked where a byte is meant |
| $B39A6F | "cannot be hurt" goes to the barrel instead of the Kong (probably not meant) |
| $B39615 | copies four numbers, two are used |
| $B3A238, $B3A6DC | without a free slot they write to $0042-$0047 |
| $B8D5E0 (area player2) | left of x = 100 the check of the ground looks up words in front of the map; seen to be on the stack ($80:01xx) in levels 10 and 92 (hex), a few times. Things do get there in play: a barrel put down by a Kong at the left end stands at F4 |
| $B3BBC6 | type 0A4, state 1: looks at the state where the step is meant; its start is never done. Nothing makes that type |

## Never used
| | types |
|---|---|
| no level, spawn number, script or code makes them | 0C8 114 1C8 1F4 244 |
| a script exists, but nothing seen names it | 004 030 040 0A4 0A8 240 2DC |
| named only by bank B4 (its code is not decoded there: $B48BE7, $B48B9E, $B4CD46) | 09C 188 |
| from other tables | 134 (table $FF0D00, by the animal that is ridden), 2E8 (lists at $FFC9DB, area objects2) |
| made by changing the type of an object | 0CC (content of a treasure chest) 0F0 290 |
| left from development, only with $05BB bit 6 (docs/loader.md) | 090 0F4 0F8 |

A script may also be named by a pointer in the RAM or in a table that was not looked at, so the second line is "not seen", not proven.

Dead code: $B381CF-$B381EA (blinks; the `rts` at $B381CE is in front of it, and two places in bank B8 call that), $B39164 (type 114, uses Y as it was left), $B39196, $B392A9 and $B3A0C7 (empty), $B39738, $B399A8 $B39A7D $B39823 (behind `jml [$09F9]`), $B39CD3 (probably), $B39EE4, $B3A35F, $B3A38E. Type 0A8 calls $B3F266, which is the middle of an instruction.

## Not C
| address | why |
|---|---|
| $B38007-$B380EB | the loop itself: it jumps to routines that jump back; it is the frame of all that is C here |
| $B3A369, with the general state $B3D249-$B3D2CD behind it | the dispatcher: it pulls its caller's return address and jumps on, so it cannot have an entry of its own. It is C all the same: state_table() and general_state() in c/objects.c, run inside every type that calls it |
| $B392A9, $B3A0C7 | only `rts`; nothing calls them |

Written on 2026-12-24 although nothing makes them, and compared only with invented values: $B39164 (type 114, follows_kong) and $B3BC12 (type 0A8, leads_camera; the path that calls the middle of an instruction is left out by an ASSUME). $B3A3B4 (send_colors: an entry for the queue of colours at $0B24; called four times from bank $BE, never seen running) is in c/objects.c.

The loop could be written with `original(type's routine, OBJ)` for each object. It was not, because the comparison takes the outermost routine: a C loop would turn the comparisons of all types' routines of a frame into one.

## Checked how
tools/ccheck.py. Many types stand in few levels, and random play seldom picks up a barrel. So there is a private test program that makes a thing beside the active Kong every 75 frames, with the game's own $BB8432 and the scripts of the levels, and can hold the Y button. Its real calls count as real calls of this table.

| | PASS | WEAK | FORCED | NODATA | FAIL |
|---|---|---|---|---|---|
| `ccheck.py objects` over all 144 levels | 76 | 6 | 94 | 18 | 0 |
| with the things made by the test program | 131 | 11 | 42 | 10 | 0 |

Best result of each of the 194 routines, 2026-12-24. FORCED = only compared with invented values, no real call. WEAK = compared, but nothing in memory changed. NODATA = no real call, and with invented values nothing in memory changed; the registers it names were compared. 

WEAK: no_blinking_far, no_blinking, kong_state_flags, thrower_waits, allowed_content, target_is_there, on_moving_floor, last_kong_is_beaten, sign_extend, kong_flies, walker_is_safe.

FORCED: update_loop_sounds_far, only_shown, only_shown_2, invincibility, moves_with_kong, counted_shot, riser_moves, turn_at_wall, away_too_long, animal_icon, glide, sixteenth, sixteenth_up, negate_step, show_animal_icon, arc, strewer, animates, bouncing_shot, animates_2, animates_3, camera_ahead_far, other_kong_enters, enter_barrel_cannon_far, only_stands_there, hit_with_ball, turn_by_constant_far, fall_far, turn_by_constant_2, fall_2, hold_in_hands_far, animates_4, keep_direction, push_kong, splash, beetle_gets_faster, walker_thrown_off, turn_to_kong, decay, sound_maker, play_if_new, thrown_breaks.

NODATA: group_watcher_test, turn_at_wall_2, target_throw, does_nothing, beetle_in_hands, turn_like_kong, beetle_in_hands_2, beetle_in_hands_3, hold_if_carried, sign_extend_2.

Two conditions are not compared, because the original then reads its own return addresses: a map pointer that is not one of the game's; `ActiveKong` not one of the two Kongs. ASSUME says so in the C, and no real call has met them. A third one (x < 100) was dropped on 2026-12-24: real calls do meet it, and they agree.

### What was added on 2026-12-24 (second round)
c/objects_types.c (92 routines), send_colors, follows_kong, leads_camera; the four entries of break_barrel() now name the carry as a result (`tools/results.py objects` had found it: $B3D42C hands it on).
`tools/ccheck.py objects_types,things_types`, 28 levels with bosses, cars, bonus rooms, seed 9, and levels 96, 3, 36: best of each: 46 PASS, 44 FORCED, 0 FAIL, 2 NODATA (type_draw_kong: its number is no type's routine; type_nothing: it changes nothing); one of the 28 runs broke on its time limit (level 108). FORCED are types that these plays did not meet.
send_colors, follows_kong and leads_camera: only invented calls (FORCED). Faults put in on purpose: a wrong number in a thunk, the queue's length, the height in follows_kong, the camera in leads_camera: all four noticed (the last three only by invented calls, which begin after about 1200 frames of a run).
All files of the areas together, levels 96, 3, 155, 36, 99, 33, seed 9: 0 FAIL, 967962 comparisons, no run broken; `tools/playcheck.py --only rest2 --levels 96,155,3,99,36 --seeds 9 --frames 5000`: 6 of 6 plays identical, 3400 fingerprints.

## Open
- 1E8, 134, 0E0, 130, 0B4, 118, 164-16C were never seen in a picture; what the table says about them comes from the code.
- $19AA-$19AF count who hums in this frame; nobody was seen who counts $19AF.
- A held thing (general state) that gets so far away that it is given up: read against the listing, not met in a comparison. A fault put in there is not noticed. The same for the patience of the beetle.
- Who makes 004 030 040 0A4 0A8 240 2DC, if anybody.
- Left of x = 100 the ground check can read the stack, and the C leaves other return addresses there than the original. No comparison has shown a difference.
