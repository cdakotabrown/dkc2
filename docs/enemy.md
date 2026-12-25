# Bank $BE: contacts, movement programs, counters, coins, the car and the race
C: c/enemy_contact.c, c/enemy_move.c, c/enemy_counters.c, c/enemy_prizes.c (coins, letters), c/enemy_car.c, c/enemy_race.c, c/enemy_things.c, c/enemy.c (the way in); c/enemy.h, c/enemy_car.h.
How an object works at all: docs/objects.md. "The Kong" is the active one, if nothing else is said.

Units: places in pixels, with 1/256 pixel in the high byte of the word before. Speeds in 1/256 pixel per frame, negative = up or left. Times in frames. Numbers are hexadecimal, except where "pixels", "frames" or "seconds" follows.

## The bank
| from | what |
|---|---|
| $BE8000-$BE934F | data: the lists of things of stages $96-$C3 ($FE7E74-$FE934F, docs/loader.md; the rest of $FE0000) |
| $FE9388 | nothing on the cartridge: a demonstration would be recorded here ($808739) |
| $BE958E-$BE96DF | data: the list of demonstrations and their recordings (docs/kernel.md) |
| $BE96E0-$BEB7FF | zeros |
| $BEB800 | the way in for 18 types |
| $BEB82A | jumps by the state of the object: table behind the call (begin_type() in C) |
| $BEB850-$BEBD8D | coins, letters |
| $BEBD8E-$BEC5BB | contacts |
| $BEC5BC-$BECB9F | flying to the counters, the counters, bubbles in the water |
| $BECBA0-$BEE07D | the car |
| $BEE07E-$BEE47E | ghost and timer |
| $BEE47F-$BEEA7E | driver, race, signs |
| $BEEA7F-$BEF038 | other things |
| $BEF039-$BEFB66 | movement programs |
| $BEFB67-$BEFFFF | zeros |

## Which types
$BEB800 gets A = 2 * number, from the word in the type table $B38348, and jumps through $BEB806.

| A | type | routine | what | seen in stages |
|---|---|---|---|---|
| 00 | 2EC | $BECBA0 | holds the car and throws it; state 2: a barrier | |
| 02 | 2FC | $BECDE2 | barrel that switches the barriers | |
| 04 | 2F4 | $BECE8D | sparks at the wheels | |
| 06 | 158 | $BECF73 | the car, also an opponent's | 0E 0F 10 BD C0 C1 C2 C3 |
| 08 | 2F0 | $BEE47F | driver of an opponent's car | 0F |
| 0A | 0BC | $BEE07E | ghost | 10 |
| 0C | 300 | $BEE2D9 | its timer | |
| 0E | 15C | $BEB850 | coin | |
| 10 | 174 | $BEBA99 | one of the four letters | many |
| 12 | 0DC | $BEE6EB | the race | 0F |
| 14 | 310 | $BEE8BD | lights at the start; signs | |
| 16 | 07C | $BEEA8D | flying thing that hums; there is only one in the game, and the music changes with it | 02 |
| 18 | 30C | $BEEB4E | a race against one that flies | 2F |
| 1A | 0D0 | $BEEC82 | swarm | 99 |
| 1C | 0D4 | $BEEE38 | marks in the map | 01 14 23 24 6C 6D 6E |
| 1E | 088 | $BEEF1F | makes a row of things | A8 |
| 20 | 084 | $BEEF81 | the hidden task | 03 1B |
| 22 | 31C | $BEEA7F | as 07C, more than one | 6D |

What the things look like was not checked with pictures; the names come from what the code does.

## Contacts
`contact(how, rules)`, $BEBE8E. Result: carry = something happened, A = 0 beaten, 1 the Kong is hurt (or: struck and does not mind), 2 the Kong bounces off, 3 the Kong is thrown.
Which boxes touch stands in ContactHits $09F5: bit 0 = the Kong's body, bit 1 = its second box (what it strikes with), bit 2 = ... of the animal (probably).

What the Kong does = bits 13-15 of its OBJ_ANIM_FLAGS (set by its animation) picks the rule; `how` (CONST_CONTACT of the kind) says what then happens:

| attack | what the Kong does | bits of `how` | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|---|
| 0 | nothing | 0-2 | beaten | beaten if strong, else bounces | bounces | nothing | 0: hurt |
| 1 | falls, jumps on something | 3-4 | as 0, only from above | | | | |
| 2 | rolls | 5-7 | beaten | beaten if strong, else bounces | bounces | only from the front | only from behind |
| 3 | ? | 8-9 | beaten | beaten if strong, else bounces | bounces | | |
| 4 | weapon, thrown thing | 10-11 | beaten | beaten if strong, else bounces | bounces | | |
| 5 | an animal strikes to the front | 12-13 | beaten | bounces off a strong one, else hurt | beaten if the animal looks at it | | |
| 6 | an animal jumps on something | 14-15 | beaten | beaten if strong, else bounces | bounces if strong, else hurt | | |
| 7 | always wins | | beaten | | | | |

`rules` picks one of four sets of eight rules ($BEBF23): 0 the usual; $10 attacks 1 and 2 throw the Kong; $20 (the eggs of the bird, docs/bank6b.md): with attack 4 and value 2 a strong Kong bounces, another one is hurt; $30 the swarm.
An invincible Kong uses rule 7 for attacks 3-7 and is as strong as possible for the others.

Other tests: `strike_first` $BEBD92 (something flying meets the first object with these bits in OBJ_COLLIDES and leaves it a message), `struck_by` $BEBE18, `touches_this_object` $BEBDC1, `touched_at_all` $BEBE6D.
Before the Kong is hurt, some animals are only told ($BEC4D6).

## Movement programs
OBJ_MOVEMENT: low byte program, high byte its step. run_movement $BEF039 takes both from the object, $BEF03D from A. Table $BEF051. constant() = the numbers of the kind (gravity, turning).
Range = OBJ_46, OBJ_4A: low byte to the right or down, high byte to the left or up, in pixels.

| no | what |
|---|---|
| 00, 1E, 1F | nothing |
| 01, 02, 03 | both speeds, across only, up and down only |
| 04 | flies and falls, through everything |
| 05, 06, 07 | to and fro: across, up and down, both; round the place where it began |
| 08 | up and down on its way; moves twice across |
| 09 | along a list of points, below |
| 0A, 0B | in a circle; as a pendulum between the angles in OBJ_4A |
| 0C, 0E, 18, 19 | waits: so many frames; until the Kong is near; until it crosses a line. The step is the number of the next program |
| 0D | cannot work, see bugs |
| 0F | flies, turns to the wanted speeds |
| 10, 11 | step 1: thrown up, or aside; comes to rest where it was |
| 12 | floats: up and down twice, as 05 across |
| 13, 14 | falls, or flies, for OBJ_CONTACT frames |
| 15, 16 | falls, jumps up once more |
| 17 | falls twice as fast as its speed says, and to and fro |
| 1A | on a circle, once; not usable by itself |
| 1B | as 07, four times as far up and down |
| 1C | goes along with the Kong and falls to it |
| 1D | the ends of the level are walls |
| 20, 21 | walks; moves, with ground, walls and water |
| 22, 23 | walks and turns back at walls; to and fro |
| 24 | beside another object, over the ground |
| 25-27 | falls with its own gravity; until it lies; the same with one bounce |
| 28 | walks and jumps over low walls |
| 29, 2A | flies and turns back where it runs into something; only up and down |

Lists of points (program 9), in the kind's bank: pairs x, y, or a command word:

| word | then | |
|---|---|---|
| FFFA | field, value | sets a field of the object. In no list of the game |
| FFFB | frames, step | swings: the speed of the shorter side changes by `step`, back after `frames` |
| FFFC | numbers | how fast it turns. In no list of the game |
| FFFD | address | goes on there |
| FFFE | speed | bit 15: points count from where it is |
| FFFF | | the end |

## Counters
All are drawn in each frame, before the objects ($BEC695). Every 16 frames the order of bananas, letters and coins changes, so that a different one is lost where too many sprites are side by side.

| counter | where | how it moves |
|---|---|---|
| bananas | BananasShown $096B follows Bananas $08BC | up in each frame, down every fourth; a hundred is a life |
| lives | LivesShown $08C0, LivesHeight $0979 | comes in from above; follows every 16 frames; a life lost is taken off when it has been there for 30 frames |
| letters | the object in $097B | OBJ_42-OBJ_49 = x, y of each, 0 = not found |
| coins | the coin in $097D | number beside it |
| timer | the object in $097F | two digits |
| place in the race | $0D5C, $0D5D | 1 to 10 |

A life that flies is in Lives at once but in LivesComing $0971 until it arrives.
Bubbles ($BEC9C0): 8 at $7E9600-$7E964F (tile, x, y, drift, speed). Every fourth frame one more, from below; gone at the surface. They stand still while the water is frozen.

## Coins (15C)
OBJ_42 = worth. Collected ones fly to the counter and count up there (KremCoins at most 75, others at most 99).

| state | |
|---|---|
| 0 | lies |
| 1, 2 | flies to the counter; leaves upwards, at once if another coin has taken its place |
| 3-7 | the coin at the end of a bonus room: comes when the task is done, waits, flies, leaves |
| 8, 9 | begins hidden; stays |
| A, B | the prize of the hidden task: comes when bit 0 of $0923 is set; taking it sets $08B8 to 4B, and the task is not looked at again |

## Letters (174)
| state | |
|---|---|
| 0 | lies; goes at once if it was found before |
| 1 | taken: turns and flies to its place on the screen |
| 2 | its picture is sent to VRAM a second time, in one piece; then the counters draw it with the others |
| 3, 4 | stands there; they leave upwards |
| 5 | all four are there: they blink, then fly off one after the other, 28 frames apart, each with its own note |
| 6 | a life |
Bits 0-3 of $0902 = found.

## The car (158)
Fields that are its own (the others as in docs/objects.md):

| off | name | meaning |
|---|---|---|
| 0C, 0E | GROUND_Y, HEIGHT | y of the ground under it; pixels above it, 8090 = there is none |
| 1C | LEVEL_Y | its y while it still had ground: falling from there makes it faster, climbing slower |
| 22, 28 | SLOWEST, FASTEST | its speed is kept between these two |
| 2A, 26 | SPEED, SPEED_WANTED | the speed it wants; the same with slopes and pushes in it |
| 2C, 4E | PUSH, PUSH_TIME | added for a time; high byte frames, low byte: then weaker by this in each frame |
| 36, 40, 3A | TILT, TILT_WANTED, TILT_TIME | 0-18, 9 = level |
| 38, 3C | BOARD_X, BOARD_Y | where it was when the first Kong got in or out |
| 3E | CAR_FLAGS | 8000 pushed, 4000 two Kongs, 2000 held, 1000 leaves, 0800 not before the start, 0400 jumps, 0200 thrown up, 0020 light |
| 42, 44 | DRIVER, PASSENGER | 0 = nobody; bit 15: beside the car. An opponent's driver is an object of type 2F0 |
| 46, 48 | SPARK_1, SPARK_2 | |
| 4A, 4C | NEXT_X, NEXT_Y | place in the next frame; OBJ_X, OBJ_Y are the place shown now |
| 50 | EXTRA | added to the speed in this frame |
| 5C | SCRIPT | next entry in the list of the track |


| state | |
|---|---|
| 0 | is set up; OBJ_46 = the state that follows |
| 1 | the Kongs can jump out of it and in again |
| 2 | the car itself jumps, and the pad makes it faster and slower |
| 3 | the car itself jumps; it starts when all Kongs that there are sit in it |
| 4 | an opponent: step 0 on the ground, 1 in the air, 2 thrown off |
| 5 | stands still |

A frame: speed ($BEDCD8: to the wanted speed by a 2^n-th of the difference; faster downhill), ground ($BEDE09), tilt 0-18 with 9 = level ($BED956), riders ($BED9FD), places on the way that change something ($BEE024: x, y, flags), sparks, the end.
State 2: right and left change the speed, with Y held twice as much. B jumps, higher while it is held; it may have been pressed some frames before the car lands.
Holders (2EC) catch the car and throw it with a set speed. Barriers stand in two groups, SwitchState $0D58 says which is up; the barrel 2FC switches.

## The race (0DC, stage 0F)
| address | |
|---|---|
| $0D5C | number of the next opponent; bit 7: not begun, or over |
| $0D5D | 0 = the place is not shown |
| $0923 | 8000 a number is shown, 4000 over, 2 an opponent is there, 1 the next may come. In a bonus room the same word says that the task is done |

States of 0DC: 0 first opponent; 1 waits for the Kongs in a car, then lights; 2 until they are green; 3 runs until the camera is at x = 5C80; 4 over.
The next opponent is made when none is there, at the first of its places that comes in at the right edge ($FDD365: 9 records of 4 words: places, its list, slowest and fastest speed). Lists of the way: x, flags, value; flags 0800 extra speed, 0080 the driver throws something, 0040 new speed, 0020 go on elsewhere.
The lists are read with `lda [$32],y`: a list that reached the end of bank $FD would go on in $FE (`list_word()`). The game's own lists end long before; only a number of the next opponent above 10, which the game never has, leads there.
After 5 seconds the Kongs' car gets faster by itself, up to 2 pixels per frame. Once passed, an opponent goes 1 pixel per frame slower than the Kongs. Hit from above or much faster from behind it is thrown off the track and leaves a prize.

## Ghost and timer (0BC, 300)
The ghost's script gives the seconds; the ghost makes the timer. Ghost: 1 waits, 2 calm, 3 near (less than 6 seconds), 4 blinks (less than 3), 5 the time is over: it hunts the Kongs, 6 caught them, 7 goes. A holder that catches the car behind it makes it give up.
Timer: 1 runs, 2 stands, 3 over, 4 seconds are added, 5 taken off, 6 blinks.

## Swarm (0D0)
State 1 makes the members, state 2 is a member. Three blocks of tiles are kept in $19B4; free_swarm_tiles $BEEE09, called when the frame is over, gives them back when no member is left.

## The hidden task (084, stages 1B and 03)
The watcher checks, each time one of the two levels is entered, that the Kongs come in the right order and with the right counters. $08BB = parts done, $08BA = low half of the bananas at the last part.

| part | level | needs |
|---|---|---|
| 1 | 1B | leave it without having got or lost a life |
| 2 | 03 | exactly ten bananas more |
| 3 | 1B | the same bananas, and a life got or lost |
| 4 | 03 | ten bananas more |
| 5 | 1B or 03 | the same bananas: bit 0 of $0923, which lets a hidden coin come |

Anything else: from the beginning. Read from the code and compared with invented counters; not played.

## Bugs of the original (kept)
- $BEBE4D: if OtherObject is neither of the two Kongs, the `pla` is left out and the `rtl` goes astray. No call in the game was seen that does it.
- $BEBA2C, coin state 6: tests a word of its own code in place of the coin's time (X is the address of the table entry).
- $BEF4AE (program 0D) and $BEF449 as program 1A: take the object from X = 2 * the program's number. 0D ends by writing to $6C, the ridden animal.
- $BEF632 (program 19): compares with the wrong word, which is 0 there: it is over as soon as the Kong is on the one side.
- Programs 08, 12, 17 move twice in a frame.
- $BEBEAD, invincible Kong: if nothing came of the contact, its flags are written back to the enemy. The Kong stays strong until its animation says otherwise.
- $BEDB9C: writes the time of the jump into field 22 of the driver object, not into the Kong's state.
- $BED129: `bit $0923`, `bcs`: `bit` does not set the carry; the branch goes by an old one.
- The time of the jump is reckoned with `sbc #$20` without `sec`: one frame more or less.
- $BED74E: a new opponent gets its y as x speed; it is soon corrected.
- $BEF91C (program 24) with a Kong that sits in no car reads $06 and $4A of the direct page.
- $BEE2D9: if the ghost goes before the timer has its second digit, the timer clears the type of an object at address 0.

## A carry that is handed on (half done, 2026-12-24)
$B3A978 (the thrown beetle, c/objects_enemies.c `beetle_thrown`) calls $BEF03D with program 22 and then reckons `sbc #8` at $B3A9A6 without `sec`: the height of the puff is 8 or 9 pixels above the beetle, by the
carry that the program leaves. That carry comes from the last call of the program's tail $BEF7AB, `jsl $B8D246` (c/pmove.c): from `cmp #1` on OBJ_CONTACT & $11 if the thing is not on the ground, else from the
limits of the speed ($B8D2C1). The C does not hand it on: `NATIVE(0xBEF03D ...)` names only X, and so does the line of $B8D246. No other caller of $BEF03D or $BEF039 reads the carry (below, `tools/results.py`).

Since 2026-12-24 the C hands it on as far as it is worked out. c/pmove.c: $B8D246, $B8D25A, $B8D24A and $B8D2C1 name C. The carry of the slope's routine is: not on the ground (OBJ_CONTACT & $11 is not 1): set if one of
the two bits is set (`cmp #1`); slope down to the right: that of $B8D2C1 (clear if speed and slowest speed share no bit, otherwise "the limited speed is not below the fastest", without sign); down to the left: clear (`clc`).
c/enemy_move.c: $BEF7AB (walk), $BEF7EF (program 22), $BEF808 (23), $BEFA15 (25) and $BEFA37 (26: set when it lies, from `cmp #$0101`) name C.
$BEF03D and $BEF039 still name only X: the other 37 programs end in the terrain's, the circle's and the speed routines (MoveBoth, TurnX/TurnY, FallByConstants, PutOnCircle, ...), whose carry is not worked out. So in the program the
beetle gets the right carry (the C sets it), but the comparison of $BEF03D does not look at it and NATIVE_POISON spoils it there: a play with a thrown beetle can differ under tools/playcheck.py.
Checked how: `tools/ccheck.py pmove,enemy_move -v --levels 3,24,44,8 --seeds 2`: 38 PASS, 61 FORCED, 3 WEAK, 0 FAIL, 9 NODATA of 111 routines; 79188 comparisons (slope_speed 1070 of 1467 calls compared, slope_speed_no_ice 297 of 397,
program_walk_and_turn 38 of 45, walk 6 of 7; program_walk_patrol NODATA, program_light and program_drop FORCED). `tools/playcheck.py --seeds 37`, all C: 14 of 14 plays identical. Planted faults: carry set for clear on a slope down to the
left: FAIL (slope_speed 1005 differences, and its two sisters); carry turned round in program_drop: FAIL (408). `tools/results.py pmove enemy_move`: 2 of 111, move_by_program and run_movement (A after $B39C6C, C after $B3D028 and 2 more), as before.

## Copy protection
$BEC508: if the word at $80FFFC is not $83F7, a beaten enemy gets OBJ_RANGE 0.

## Never used
- $BEE68D: `jsr LeavePrize`, `rtl`: nobody calls it.
- $BEF872: twice the same five calls, between two programs; nothing leads there.
- Commands FFFA and FFFC of the lists of points.

## Lines never run
`tools/ccov.py show build/enemy enemy -l`: "ccov: 6 of 2924 lines never run in a comparison" (2026-12-24 22:00, counted from 21:26 on: the runs with things placed below, with the repaired buttons).

| line | what would have to happen |
|---|---|
| c/enemy_car.c:421-423, who_gets_in(): the other Kong lands in a car without a driver ($BED834-$BED858) | it is thrown, or falls alone, into the empty car, in a state other than 1F and 21, while the active Kong does not touch it. Only then the contact test has the other Kong's box at all. Read once more against the listing |
| c/enemy_car.c:724, 787 and c/enemy_race.c:86, "a step that is not in the table" | nothing: they only say so |

## Checked how
2026-12-24, 159 routines in 8 files. **Every number here is from runs after 21:27 on 2026-12-24, on the published source, with the repaired random buttons** (docs/TRAPS.md, "The random plays were not random"); the
numbers of earlier runs are taken out. "Things placed": a private test program makes a thing beside the active Kong every so many frames, with the scripts of the levels, and sets some of its fields
(`build/scratch/enemy`: make_hook.c, one.sh, the scripts named below; not in git). The original stays in charge in all comparisons, so a run that breaks does so in the original's code.

| what, command | result as printed | date |
|---|---|---|
| all 144 levels, 8 calls with 18 levels each: `tools/ccheck.py "enemy*" --exe build/enemy/dkc2_headless --jobs 1 -v --timeout 900 --levels <18 levels> --samples 100` (final6a.sh) | 0 FAIL in each; together 144 runs, 2 broken, 3665047 comparisons. The pieces: 72 PASS 76 FORCED 7 WEAK 4 NODATA, 453324 comparisons; 54/95/4/6, 456486; 56/93/5/5, 441246; 54/96/4/5, 459854; 46/103/4/6, 459833; 57/93/6/3, 476398; 36/110/4/9, 467270; 65/85/4/5, 450636. Broken: levels 6 and 191, `stp executed at $B4B31A` (the original's own stop, docs/TRAPS.md) | 21:27-21:57 |
| all replays: the same with `--replays all` | "48 PASS, 100 FORCED, 3 WEAK, 0 FAIL, 8 NODATA of 159 routines; 68 runs, 0 broken; 1049846 comparisons; 6224 of 6367 instructions run" | 21:57-22:09 |
| things placed: cars.sh, race.sh, things.sh, more.sh, things2.sh, more3.sh, race4.sh, `all.sh 2` (final6b.sh): 59 calls of ccheck, the first two of all.sh without things | 0 FAIL in each; together 192 runs, 5 broken, 2636443 comparisons. Broken (the game ran into `brk` after a poke): level 193 seed 1 at $B36000, 195 seed 1 at $BEF6BF, 14 and 195 seed 3 at $BB64A6, 195 seed 2 at $BE42B9; what these runs compared before counts, the rest of them is not tested | 21:27-22:00 |
| `tools/playcheck.py --exe build/enemy/dkc2_headless --only enemy --seeds 1-3 --jobs 1` | "39 of 40 plays identical, 16100 fingerprints, 176926 calls of C"; the fortieth: "FAIL level 190 seed 3: NATIVE=0: exit 2 cpu_fail: stp executed at $B4B31A": the play without the C stops (docs/TRAPS.md), so there is nothing to compare | 22:09-22:13 |
| one wrong constant in each of the 8 files (fault8.sh, run8.sh) | noticed 8 of 8, see below | 22:10-22:15 |
| the lead's two planted faults (leadf.sh) | both noticed, see below | 21:58-22:09 |
| `tools/results.py enemy` | "results: 6 of 159 routines with a register or flag that callers read and the NATIVE line does not name": not clean. One of them is real and open, see below | 21:35 |

Best result of each routine:

| | PASS | WEAK | FORCED | NODATA | FAIL |
|---|---|---|---|---|---|
| levels and replays | 97 | 4 | 57 | 1 | 0 |
| all runs of the table together | 126 | 4 | 28 | 1 | 0 |

FORCED = only compared with invented values, no real call. WEAK = compared, but nothing in memory changed. NODATA = no real call, and nothing in memory changed; the registers it names were compared.

All runs together. WEAK: from_above, kong_can, program_nothing, signed_byte (they only return something, or do nothing).

FORCED: add_lives, animal_only_told, beside_start, line_crossed, patrol_far, program_bounce, program_drop, program_fall_and_hop, program_fall_for, program_float, program_fly_and_turn, program_fly_for, program_hop, program_line, program_line_start, program_patrol_far, program_pendulum, row_maker, rule_3, rule_always, rule_throws, rule_throws_from_above, show_bananas, start_both_far, start_x, start_y, wait_line, walk_off_slope. Some of them do run, inside a routine that is compared as a whole: such calls are not counted.

NODATA: kong_looks_here.

Fewest possible invented calls over all runs together: program_pendulum 296, walk_off_slope 920, kong_looks_here 1029, from_above 1479; every other routine above more than 3000.

### A fault that these runs found
`race` $BEE6EB failed in race4.sh with an invented number of the next opponent ($11): the list then lies at $FDE091 and the search for the car's place runs over the end of the bank. The original's `lda [$32],y`
goes on in $FE, the C wrapped inside $FD. Now `list_word(list, y)` in c/enemy_race.c reads as the original does, and `ASSUME(at < 0xFFF0)` and `ASSUME(places < 0xF000)`, which had hidden the same thing elsewhere, are gone.
The game itself never gets there.

### Wrong constants, one in each file
`build/scratch/enemy/fault8.sh` builds 8 programs, `run8.sh` runs them: `tools/ccheck.py <file> --exe <program> --jobs 1 --timeout 500 --levels <levels> -v --seeds 1`.

| file | constant | noticed in |
|---|---|---|
| enemy.c | `cpu.db = 0xBE` -> `0xBF` | level 3: run_enemy_type FAIL, 33 differences |
| enemy_counters.c | turning banana `& 0x1C` -> `& 0x18` | level 3: draw_counters FAIL 417 differences, draw_bananas FAIL 319 |
| enemy_car.c | picture of the tilt `0x14A0` -> `0x14A4` | level 14: tilt_car FAIL, 215 differences, all with invented values (0 real calls in this run) |
| enemy_move.c | speed on a list of points `& 0x7FFF` -> `& 0x7FFE` | levels 3, 20: path_start FAIL 1 difference, share_of_speed FAIL 4, with invented values |
| enemy_things.c | tiles of the swarm `& 0x01E0` -> `& 0x01C0` | level 153: swarm FAIL, 61 differences |
| enemy_prizes.c | note of the second letter `0x0628` -> `0x0629` | **not** in levels 3, 27 (0 FAIL, 1193 comparisons); with letters placed (the last line of things2.sh, levels 27, 1, seeds 4-5): letter FAIL, 14 differences |
| enemy_race.c | help after `300` frames -> `301` | **not** in level 15 (0 FAIL, 4186 comparisons); with the race's clock set to 299 (`MAKE=13E6 POKE="0DC:2E?2+4E=0;0DC:2E?3+42=12B;0DC:2E?3+42=12A;C:22=100"`, level 15, seeds 14-15): race FAIL, 20 differences; the right program 0 FAIL, 5681 comparisons |
| enemy_contact.c | fall speed in rule_jump `+ 0x0140` -> `+ 0x0141` | **not** in levels 3, 20 (0 FAIL, 19288 comparisons); with a thing placed on a Kong that falls at exactly that speed (`MAKE="7B7A 7922 776A 777C" POKE="07C:6=kx+!K:A=py28+40=2000\|3000+24=FEBF;..."`, levels 47, 17, seeds 14-15): rule_jump FAIL, 42 differences; the right program 0 FAIL, 25690 comparisons |

### The lead's two planted faults
`build/scratch/enemy/leadf.sh`; `faults2.sh race|above PROGRAM` are the runs with things placed (make_hook.c there explains `MAKE` and `POKE`):

```
B="G:D5E?0+!158:42?0+!K:6=px+A=py20+24=100+30=1E"
MAKE="FA01 F727 F937 F727" MAKE_EVERY=60 POKE_EVERY=4 POKE="$B;$B;2F0:4E=3+!G:D5C=1|2;158:2E?4+6=cxl+4A=cxl+A=cy+4C=cy;158:2E?4+6=cxr+4A=cxr+A=cy+4C=cy;C:20=500|600" \
  tools/ccheck.py enemy_car,enemy_race --exe PROGRAM --levels 15 --seeds 3 --samples 3000 --frames 3000 --fuzz 0 --jobs 1 --timeout 900
MAKE="8536" MAKE_EVERY=15 POKE_EVERY=2 POKE="218:0?218+!K:6=lx10-1A+A=ny5-9+40=4000|A000+1E=0+24=40" \
  tools/ccheck.py from_above --exe PROGRAM --levels 17 --seeds 1-3 --samples 5000 --frames 4000 --fuzz 4 --force 0 --jobs 1 --timeout 900
```

| line | fault put in | run | with the fault | right |
|---|---|---|---|---|
| race_tactics(), speed of an opponent that was passed ($BED419) | $0100 -> $0200 | `ccheck.py enemy --levels 15 --seeds 9-10 --fuzz 40 --force 40`, no things placed | `car` FAIL, 92 differences (of 12713 invented calls) | 0 FAIL, 286909 comparisons |
| | | things placed, first command above | `car` FAIL, 22 differences in real calls | 0 FAIL, 8675 comparisons |
| from_above(), middle of the thing against the Kong's lower edge ($BEC152) | `>=` -> `>` | `ccheck.py enemy --levels 20,3 --seeds 9 --fuzz 40 --force 40`, no things placed | **not noticed**: 0 FAIL, 292497 comparisons | 0 FAIL |
| | | things placed, second command above | `from_above` FAIL, 6 differences | 0 FAIL, 49 comparisons |

The third fault of the earlier round (from_above(), 12 pixels side by side, $BEC161, `<` -> `<=`) was not repeated after the repair of the buttons.
The first needs an opponent whose number is higher than that of the next one: placed beside the Kongs' car, with a number of its own. The second needs the Kong 16-26 pixels left of the thing and 6 above it, falling.
`from_above` has to be named alone: calls inside another checked routine are not counted.

### `tools/results.py enemy`: six lines, one of them real
| line | what it is |
|---|---|
| place_spark, make_sparks, tilt_car, seat_riders: "read: C (after $BED371 ...)" and the C of run_movement, move_by_program after $B3D028 | not read. The tool follows `jsl $BBBB7B` / `$BBBB69` to `jsr ($B9CC,x)` at $BBBB84 / $BBBB72, does not know that table (docs/loader.md has it: $BBB9CC, 16 words) and so takes the `bcc` behind it for a reader of the old carry. A copy of the tool that is told the table (`build/scratch/enemy/results_tables.py`) no longer prints these |
| run_movement, move_by_program: "A low, A high byte (after $B39C6C)" | not read. `bit $24,x` at $B39C70 takes only Z from A; `bmi` follows, then `inc $2E,x` or `jml [$05A9]` |
| move_by_program: "C (after $B3A978)", printed only by that copy; the tool itself names $B3D028 first | **read**: "A carry that is handed on" above. Open |

`build/scratch/enemy/whoreads.py ADDRESS FLAG` prints the instruction that reads it and the way there.

## Open
- **The carry of program 22 at $B3A9A6** ("A carry that is handed on"): the C leaves it to chance; with the C in place the puff of a thrown beetle that hits something can stand one pixel off. It needs the carry
  as a named result of $B8D246, $B8D25A, $B8D2C1 (c/pmove.c) and of $BEF7AB, $BEF808, $BEF03D here, and the last would then have to be right for all 43 programs. No run has shown the difference.
- Nobody has looked at the things in pictures. Their names come from the code.
- The hidden task was never played through; its steps were only met with values put in.
- Why `contest` hung with the replay file before 13:59 was not found out. With the present file it ends (it is one of the 68 runs of `--replays all`).
- The FORCED and NODATA routines above have no real call yet.
- The 5 runs with things placed that broke were not looked at one by one: which poke leads the original into `brk` is not known.
- In the run of 19:23-20:39 two assumptions failed in real calls after pokes: `ASSUME(OWN_OFFSET(self) < 0x50)` (enemy_prizes.c, letters_stop) and `ASSUME(digit < 16)` (enemy_counters.c, draw_digit, A = $81: a coin's
  number above 99). The predecessor then changed the pokes of things.sh, things2.sh, more3.sh, race4.sh at 20:29 ("possible transitions only"); which ones is not recorded, the old output is
  `build/scratch/enemy/camp_v_oldpokes.txt`. With the present pokes both hold. Whether the game can reach those states by itself was not shown: probably not (counters end at 99 and 75).
