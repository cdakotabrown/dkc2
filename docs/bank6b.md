# Bank $B6, second half: $B6C000-$B6FFFF
C: c/bank6b_script.c (the engine that runs the scripts of all bosses), c/bank6b_sword.c (the flying sword of level $21), c/bank6b_things.c (its shot, hooks, barrel, front half, pieces), c/bank6b_bird.c (the great bird
of level $09, its head, its eggs), c/bank6b.h. The first half of the bank ($B68000-$B6BFFF, the brute, the captain, the tied ape, commands 2F to 49): docs/bank6a.md. How an object works: docs/objects.md.
$B6FEB8 on is empty.

Units: places in pixels, speeds in 1/256 pixel per frame, times in frames. Numbers are hexadecimal, except where "pixels", "frames" or "hits" follows. "Hits left" is $0652: it picks the numbers and the script.

## Scripts
A boss with a script has OBJ_46 = address of the next command (bank $B6) and OBJ_44 = routine of the present step, which runs once per frame; 0 = go on. `go_on_with_script()` ($B6D008) runs commands until one leaves a step.
Table $B6B69F: two addresses for each number, what runs at once and the step. $B6B7C7 as the step means "no frame": the next command follows at once. A command gets A = address of the step, X = the boss, Y = its arguments, and returns Y behind them.
Except command 42 ($B6BA97, the boss can be hit): while he cannot be touched it drops two return addresses, so it leaves `go_on_with_script()` and comes again in the next frame. In C it is part of `next_command()`, which
therefore has no NATIVE line of its own.
A boss has two objects: the one with the script, and PART (OBJ_42, also $0656), the other half of the picture, at the same place. RIDER (OBJ_GROUND_BELOW) and EGG (OBJ_4C) go along.

| command | arguments (words) | does |
|---|---|---|
| 00 fly to | x, y, speed (0 = usual) | flies in a line, takes until it is there |
| 01 turn | animation, animation of PART | turns round, then these two |
| 02 go to | address left, address right | goes on there, by the side it works on. First word 0: where it begins again |
| 03 | | waits until it has turned |
| 04 priority | bits | both halves in front of or behind the ground |
| 05 animate | animation, animation of PART | 0 = as it is. Its own begins when the present one is over, PART's now |
| 06 take egg | animation | an egg (type 1B4) in the claws |
| 07 drop egg | 0 / 1 | x counts from the left / right edge of the picture; the rest of its way is in the numbers by hits left |
| 08, 0F hover | animation | 08 for word 0 of the table $B6FE24, 0F for word 14 |
| 1A hover | frames, animation | |
| 09 pause | | things stand still until an egg lies there (0A) |
| 0A | | the next egg that lies ends the pause |
| 0B shake | across, up and down | the picture shakes |
| 0C fly to corner | speed (0 = usual) | bottom corner of the picture on its side |
| 0D begin again at | address | for command 02 with 0 |
| 14 begin again at | address left, address right | the same by side |
| 0E | | eggs rain |
| 10, 11 | | does not turn in flight / turns again |
| 12 fly by | x, y, speed | from where it is |
| 13 | | works on the other side |
| 15 burst | x, y | from where it is |
| 16, 17 | | a rider appears / goes. 17 stands in no script |
| 18 | | eggs no longer break |
| 19 tremble | first, last address | list of steps in bank $BA, from now on |
| 1B | bits | priority of the egg in the claws |
| 1C | | can be hurt |
| 1D | two words | level $0D: the things that are thrown begin to come: numbers for $06F3-$06FD (`Ghost...` in cfg/ram.d/anim.txt) |
| 1E fly to height | x, y, speed | y counts from the height of 1F |
| 1F | height | |
| 20 hooks | address | number, then x, y of each: type 024 come down from above |
| 21 | y | waits until the active Kong is as high as this |
| 22 | | cannot be touched any more |
| 23 | | the object at $0707 gets message "break" |
| 24 | address in bank $7E | sets bit 5 of that word (what reads it: open) |
| 25 | | turns to the Kong |
| 26 fly by hits | x, y, address | speed from the list by hits left |
| 27 | 0 / other | the captain looks to the right / left |
| 28 wait | frames | |
| 29 run | speed, change | the captain runs to the other side, dust behind him |
| 2A salvo | | shots by hits left, lists in bank $BA |
| 2B | | the gun draws in air, and the Kong. A Kong at the gun is swallowed |
| 2C | | the special shot ($0735) flies away (probably) |
| 2D | address | goes there when there is no special shot |
| 2E shoot | script, x, y, routine, smoke x, smoke y | something comes out of the gun |

Flying in a line (`flies()`, $B6CC53): one pixel along the longer side for each step, the shorter one by an error count, `speed` steps in a frame and one more in every fifth ($0769).

## Types (table $B6D177, entered at $B6D171)
| type | routine | what it is |
|---|---|---|
| 2A4 | $B6D1A1 | the sword: rear half, has the logic |
| 2C8 | $B6E7A5 | its front half ($0656), one more box |
| 2C4 | $B6E9DD | picture while it shoots (OBJ_42) |
| 2D0 | $B6E79E | glow under it on the lava ($0759) |
| 2CC | $B6DE34 | its shot |
| 024 | $B6E0F3 | hook to hang on. Also in level $0D |
| 17C | $B6E97C | barrel that comes down, bounces twice, becomes type 144 |
| 144 | $B6E49E | barrel to throw at it |
| 2B0, 2B4 | $B6E9E4, $B6EAA4 | the beaten sword, both halves |
| eight types | $B6EAB8 | pieces of a beaten sword; also in level $61 |
| 1B4 | $B6ECF3 | egg |
| 224 | $B6F571 | the bird, has the logic |
| 228 | $B6F7C3 | its head |

## The sword (level $21, 6 hits)
Once per frame ($B6D1A1): colours, the barrel ($B6D358), move and contacts ($B6D471), shoot ($B6DAAF), the hooks ($B6DF9F), animation. When a Kong is beaten or falls it stays where it is.

| hits left | what it does |
|---|---|
| 6, 5, 4 | flies above the Kongs, only across, and shoots; after three shots a longer rest. After a hit it is hard ("Anger" $FFFF) until the Kongs have gone over the hooks to the other side |
| 3 | falls into the lava, loses its front half, comes back alone |
| 3, 2, 1 | chases the Kongs in both directions. Near them and above them it strikes: fast across, brakes, waits. After a hit it cannot be hurt for $163 frames |
| 0 | flies off along a way, one piece comes off in each frame, the level is won |

- Steps (OBJ_MOVEMENT = routine, 0 = follows the Kong): $D9DD comes in, $D9B0 flies round once, $DA16 strikes, $DA5F brakes, $DA93 waits, $E3EA after a hit, $E80D falls into the lava, $E46E comes back.
- Hurt by: a thrown barrel (MSG_BREAK on the box test $0200) or a message.
- Barrel: 80 frames after the last one is gone (first one: 520 frames), on the side where the Kongs are to be, at one of the places in $B6D451 and $B6D463.
- Hooks: list by hits left, $B6E0B3. A hook has word OBJ_4E: where the picture goes while a Kong hangs there.
- Numbers, `$B6EC1A` + 2 * hits left = address of: 0 speed of a shot, 2 frames of the way after a hit, 4 frames of a strike, 6 speed, 8 long rest, A rest between shots, C and E way after a hit (first, end).
- "Grip" (OBJ_4C): list in bank $BA, how far the picture is from the place. Added while the animation runs, then taken off.

## The bird (level $09, 4 hits)
The script does everything; $B6F571 only tests contacts, lets eggs rain and runs the step. Scripts: $B6F932 (begins), $F94A/$FA2C (left, right), $FB0E/$FC76 (two hits left or less), $FDDE (after the rain), $FDEA and $FDFA (after a hit).
- It takes an egg, flies up, drops it. The egg lies there; a Kong throws it, or holds it against the bird: hit. Nothing else hurts it: a Kong who touches it gets `how` = 0 (docs/enemy.md "Contacts"), and no Kong bounces off with that.
- After a hit it is thrown off to the side ($B6CEBE, list $B6CE3B), swings, and then goes on by script. Two lost eggs of the rain in a row end the rain ($06D3).
- Beaten: falls, bounces once ($B6F904, `bird_falls()`).
- Numbers, `$B6FE24` + 2 * hits left = address of: 0 frames of command 08, 2 frames it swings after a hit, 4 x in the picture where the egg goes (command 07), 6 usual speed, 8 to 12 the egg: speed across, sixteenths, two losses, time, frames per pixel, 14 frames of command 0F, 16 frames between two eggs of the rain, 18 frames for each step of the swing,
  1A added to what a bounce takes off an egg.

## The egg (type 1B4, $5E bytes)
| off | name | meaning, unit |
|---|---|---|
| 0C | | animation it rolls with |
| 0E, 0F | EGG_LOSS, EGG_FIRST_LOSS | bytes: pixels per frame that each bounce takes off, and the first one more |
| 10 | EGG_WAY | pixels across until it slows down |
| 20 | EGG_DIR | 1 or -1 |
| 22 | EGG_XSPEED | whole pixels per frame |
| 24, 26 | EGG_BRAKE | bytes: frames until it gets slower by a sixteenth pixel |
| 2A | EGG_XPART | byte: sixteenths |
| 2B | EGG_COUNT | byte: 0 to EGG_FASTER, then it falls one pixel faster |
| 2E | state | bits: EGG_... in c/bank6b_bird.c |
| 52 | EGG_YSPEED | whole pixels per frame, down |
| 54 | EGG_FASTER | frames until it falls one pixel faster |
| 4E | EGG_TIME | frames it lies until it hatches: empty, gone |

The offsets are those that c/bank6b.h names; the fields are used for other things by other types. Two eggs that meet break each other. $06A1 bit 15: all break.

## Tables in ROM
| address | entries | layout |
|---|---|---|
| $B6B69F | 4A commands | routine, step |
| $B6CE3B | | way of the bounce: x, y |
| $B6D079 | circle to $D0B8, to and fro to $D0D0 | hover: x, y in each step |
| $B6D0D1, $B6D135 | by hits left | command 2B: address of frames, strength, change. The second for level $6B |
| $B6D177 | 15 | types |
| $B6D451, $B6D463 | number, then x | places of the barrel |
| $B6D897-$D922, $B6E8FC-$E97B | x, y | the sword flies round; comes back |
| $B6E08F, $B6E0A3 | numbers of palettes | colours when hurt; usual |
| $B6E0B3 | by hits left - 1 | lists of hooks |
| $B6E3AA, $E3C2, $E3DA | x, y | ways after a hit |
| $B6EC1A, $B6FE24 | by hits left | numbers, see above |
| $BAAD2E | 18 | ways of the eggs that rain: x, speed, sixteenths, two losses, time, frames per pixel, first speed |
| $BAA222 | number, then 16 bytes each | pieces of the sword: script, x, y, target and speed across, speed and target down, two changes, attributes, animation |

## Bugs of the original
Kept.
- $B6CB65 (command 12): the carry of the sum for x goes into the sum for y: to the left it flies one pixel lower.
- $B6CA27, hover without a rider: writes the place of the rider to $0006 and $000A.
- $B6C082, command 2C without a special shot: makes the picture dark and stops the processor (`stp`). The scripts ask with 2D before.
- $B6F638, $B6EE2B (and $B69FB8 in the first half): `beq` for "beaten" stands after a `plx` and tests X, so "beaten" is lost and only "bounced off" counts. The bird therefore does not feel an invincible Kong or an attack of kind 7.
- $B6D424 and $B6F326: a random number equal to the count takes the word behind the list.
- $B6D3EB: the places of the right side use the count of the left side.
- $B6D3C1, called by the barrel: sets the bit and the 0 in the barrel instead of the sword.
- $B6F2CE, end of the rain: clears the step of the egg that is being run, not the bird's.
- $B6F326, eggs aimed at the Kong: 16 is divided by the low byte of the Kong's x.
- $B6E275 with OBJ_42 = 0 (after three hits left): writes $C000 to $001C.
- $B6E743: a box that begins above the place is one pixel off (carry of the sum).
- $B6F266: mirrored speeds are ~v instead of -v, 1/256 pixel off.
- $B6D358 gives a barrel that has to go state 5, also one that is still coming down (type 17C), which has three states: its jump table is left and the game stops. Cannot happen in play (probably): only the barrel hurts the sword, and the next one
  comes later.
- $B6C848 (command 07) writes its state bits to the egg even when it has been broken in the claws and something else has its place. Seen once in a placed play: the game then ran into a `brk`. In an ordinary play the bird is not hard in most frames in
  which it carries an egg (341 of 552 in one play), and whoever touches its head then breaks all eggs. Whether a Kong can get that high at that time: open.
- $B6D475: `bne` to the next instruction, does nothing.
- $B6DC6E-$B6DC8D: a test for changed cartridges: the word at $808413 must be $AB82. It is.

## Never used
$B6D827, $B6D82F, $B6D863 (colours only while angry) and $B6EA7F have no caller. Command 17 stands in no script.

## Checked by
2026-12-24, 165 routines. `tools/ccheck.py`: 152 PASS over all runs together, 0 FAIL. The runs: all 144 levels; the seven fights (levels $09, $0D, $21, $60, $61, $63, $6B) three times for 9000 frames; `--replays boss`; and
runs with a private helper that puts fights into states that pads seldom reach: gives hits, puts Kongs, eggs, barrels and pieces beside each other, lets a script go on at another command. The four files were spoilt by one
constant each: the check failed each time. `tools/playcheck.py`: 22 of 22 plays of the seven fights and 14 of 14 of the usual ones identical.

Two branches that the runs above did not compare closely enough (faults planted there went unnoticed). Each now has a run that fails with the fault and has 0 differences without it, the invented calls being the same:

- Command 42 while the boss cannot be touched (OBJ_STATE bit $2000: the script waits at the command), fault `SCRIPT_AT(boss) = y`. With the ordinary program:
  `tools/ccheck.py go_on_with_script --levels 99 --frames 9000 --seeds 21 --fuzz 40 --jobs 1 --timeout 900 -v`. Right code: 658 comparisons, 0 differences; with the fault: 19 differences.
  Only values changed by the check get there, and rarely: seed 21 is the only one of 1-21 in level 99 that did (levels 97 and 107, seeds 1-3: none). No unchanged call that was compared had the bit set at this command.
- The thrown barrel comes to rest below speed $20, fault `< 0x21`. **Only with the private helper** (`build/scratch/bank6b/fight.c`, `FIGHT_ROLL=1`: a barrel that lies there rolls to the right, each time with another speed from $10 to $60):
  `FIGHT_ROLL=1 FIGHT_HEAL=2 tools/ccheck.py barrel_to_throw --exe build/scratch/bank6b/fight --levels 33 --frames 6000 --seeds 1 --fuzz 8 --jobs 1 --timeout 900 -v`.
  Right code: 2108 comparisons, 0 differences; with the fault: 48. The ordinary program did not find it (`--seeds 1` to `8`, one at a time, `--frames 5000 --fuzz 400 --force 200 --samples 2000`): there the routine was only met in forced calls.

`next_command()` leaves out invented calls in which TntBarrel ($074F) is an address whose $5E bytes touch $0100-$01FF: a command then writes over return addresses on the stack, and the two sides cannot agree.
Seen in level 99, seed 7: 1 difference without this exclusion, 0 with it. A real call with such a value would be a FAIL.

Not PASS:

| routine | state | why |
|---|---|---|
| $B6C20B, $B6D923 | WEAK | an empty step; only sets the data bank |
| $B6D827, $B6D82F, $B6D863, $B6EA7F | FORCED, the last one NODATA | no caller. $B6EA7F is $B6EA83, which is PASS, with another return |
| $B6D7F0, $B6D82B, $B6D835, $B6FE9E | FORCED | no call seen; the same code as $B6D7F4, $B6D869 (which gets palettes by number instead of address), $B6FEA2 |
| $B6C64F (command 17) | FORCED | stands in no script |
| $B6EC0A | FORCED | only called by the C of $B6EAB8, in level $61 |
| $B6F2CE | FORCED | the second lost egg of a rain; only met inside the egg's routine, which is PASS |

Lines that no comparison has run (`tools/ccov.py`), read once more against the listing:
c/bank6b_bird.c, 4 lines in `bird()`: a Kong bounces off the bird and hurts it. Cannot happen, see "The bird".

## Open
- What reads the word that command 24 marks: not looked at.
- Which side the word "side" of the sword (OBJ_STATE bit 6) means for the Kongs: probably where they are to go.
- The second fight with the bird (level $0D) and the wasp (level $60, type 080; $B6CC53 has half a pixel more for it) use the engine; what their scripts do is not written down here.
- $B6EAB8 in level $61: only met in invented calls (probably).
