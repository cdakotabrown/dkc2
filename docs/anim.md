# Animations and two bosses: $B98000-$BAFFFF
C: c/anim.c (script machine), c/anim_kong.c, c/anim_things.c (what the scripts call), c/anim_wasp.c, c/anim_ghost.c, c/anim_boss.h (two bosses), c/anim_small.c (small things of fights and scenes),
c/anim_text.c (bonus rooms' screen, staff roll). Bank $B9 runs the animation of every object, once per frame. An animation is a script in bank $F9 that also calls code: many things and all of the Kongs' movements
change their state from their pictures and not from their own routines. Bank $BA has nothing to do with that: two whole bosses, small things, two screens with text, the shops' menus.

Numbers are hexadecimal except where "frames", "pixels" or "lives" stands beside them. Speeds in 1/256 pixel per frame.

## The banks
| range | what |
|---|---|
| $B98000-$B9CFFF | not code; nobody of this area reads it (open) |
| $B9D000-$B9D4EE | the script machine |
| $B9D4EF-$B9E401 | what the Kongs' scripts call, and the gates among them; tables $D4C5, $DFF4, $E08C, $E0B7, $E10E |
| $B9E402-$B9F084 | what the other scripts call; $EBD7 4 addresses of scripts |
| $B9F085-$B9F0C4 | pictures for the barrels' animations |
| $BA8000-$BA8FFF | zeros |
| $BA9000-$BA9B3C | the wasp |
| $BA9B3D-$BAA221 | the ghost bird |
| $BAA222-$BAB077 | tables: of the bosses of $B6 (read there), $ABA8 volleys of the wasp |
| $BAB078-$BAB1B8, $BAC0D2-$BAC3A9 | eight small types |
| $BAB1B9-$BAB48A, $BAB48B-$BAC0D1 | screen before a bonus room; staff roll with its text from $B90B on |
| $BAC7C0, $BAC949 | sprite buffer; a clock that counts to five |
| $BAC869, $BAC8AB | table for $B6; feathers of the beaten bird |
| $BAC959-$BACFFF | zeros |
| $BAD000-$BAEF83 | the menus of the shops, English and French (docs/shop.md) |

## An animation
$F90000: $340 entries of 4 bytes: address of the script, value for OBJ_ANIM_FLAGS. The second Kong's animations lie $A3 behind the first one's: 0-$A2 and $A3-$145. Entry $30C is empty.
Fields of the object: OBJ_ANIMATION number, OBJ_ANIM_SPEED ($100 = as the script says, 0 = stands still), OBJ_ANIM_TIME (1/256 frames, what is left), OBJ_ANIM_SCRIPT (place), OBJ_ANIM_ROUTINE (called each frame).

A script is a list: a byte below $80 is the time in frames, and a word with the picture follows; from $80 on it is a command.
| byte | length | command |
|---|---|---|
| 80, 94 | 1 | from the beginning |
| 81 routine | 3 | calls it. If it has started another animation, this one ends here, also for the routine of each frame |
| 82 place | 3 | goes there |
| 83 routine | 3 | a gate: goes on when it says so, else the picture stays and it asks again in the next frame |
| 84 routine | 3 | from now on called at the end of each frame; 0 = none |
| 85 | 6 | time, picture, picture of the animal that is ridden |
| 86 | 10 | ... and where the animal is, x and y |
| 87 | 8 | time, picture, where the animal is |
| 88 | 5 | only where it is |
| 89 8A 8B 8C | 6 10 8 5 | the same four for the thing that is carried. No script has 8C |
| 8D | 8 | time, picture, picture and value (OBJ_44) for the partner in OBJ_42 |
| 8E effect | 3 | sound |
| 8F routine, place | 5 | goes there if the routine leaves the carry set |
| 90 routine, number | 5 | calls it, then that animation begins |
| 91 field, place | 4 | goes there and keeps the way back in that field of the object |
| 92 field | 2 | the way back |
| 93 effect | 3 | sound, unless the object is far away |

In all scripts together: 6282 pictures, 605 calls, 277 gates, 175 routines for each frame, 122 questions (8F); they name 347 routines.

**A frame** ($B9D100, animate): OBJ_ANIM_TIME - OBJ_ANIM_SPEED. Above 0: only the routine of each frame. Else the script goes on until a picture has time left; a picture's time is added to what is left, so a fast
animation leaves pictures out. Then the routine of each frame. begin_animation() ($B9D0C6) does the same from the first picture on, so an animation can be over, and its routine have run, before it returns.

**Called routines** get X = the object, data bank $B9, carry clear (81, 83, 8F, 90). The gates are not called but jumped to, and jump back to $B9D115 ("on") or $B9D12B ("not yet"): in C they are gate() in c/anim.c.
The routines of anim_kong.c that run each frame leave an A that matters: set_kong_box() ($BCFAF5) looks at the A from the animation (docs/loader.md). Their NATIVE lines have it as a result.

**Talking** ($B9E486, gates $E3D3 and $E40A): OBJ_48 is the picture of the mouth (9 = as the script says), OBJ_4A bits: 008, 080, 100 which of the three jumps behind the command is taken, 010 blinks, 040 ends, 200 not
the one who is played.

## The wasp (type 080), level 96 decimal
Seen in pictures of the running game. Objects: the wasp; its sting 2B8 (BossPart); four shields 2C0; pieces 2BC; shots 068. OBJ_STATE of the wasp is bits:
| bit | meaning |
|---|---|
| 0001, 0004 | hunts; the hunt begins |
| 0002, 0080 | looks to the left; turns |
| 0200, 1000 | is hurt; was hit |
| 0400 | shakes |
| 2000 | changes each frame: the shots take turns between Kongs and map |
| 4000, 8000 | the sting falls off; the pieces are gone |

1. Nine lives. It flies a path: a list in $B6 from $AE73 on, run by boss_next_steps() (number of a step, its data; two routines for each number at $B6B69F). OBJ_44 = 0: the next step.
2. A thing thrown into the sting costs a life; 180 frames it blinks and cannot be hit. Meanwhile its step is $B6AF3E (area bank6a, step_thrown_back()): it is pushed away from the Kong along the list $B6CE3B-$B6CEA6 (27 pairs dx, dy), not past x $1D0 and $2B6. When the blinking is over the script goes back one command; if $070B (set to 2, one less with each hit) has come to 0, the wasp gets the colours $6BE6 and hunts. Then a path again, or a hunt for WaspHuntTime frames. Eight shots at once every WaspVolleyEvery frames; ways by the lives ($BAABA8).
3. With the sixth hit, 3 lives left, the sting falls off (170 frames until the shields, StingWait until it is gone) and the wasp is small. It hunts for ever.
4. Shields: radius $28 pixels, a quarter of the circle apart, $180 of $10000 further each frame. One bears one blow, falls, and is back 360 frames after it has left the picture, but not if no other is there. While
   there is one, the wasp has other colours and no hit counts.
5. Last life: it falls like a leaf; 400 frames later the Kong has won.

## The ghost bird (type 22C, second half 230), level 13 decimal
Seen in pictures: up the masts, in the rain. Three lives; each hit sends it to the next path (from $B6AFE7, $B6B1ED, $B6B413 on).
| what | how |
|---|---|
| it throws | rounds: count and list ($BAA0EC-$BAA133: number of the thing, frames); six kinds of flight, 22 bytes each at $BAA142. The one after GhostThrowBarrel others comes to OBJ_STATE 5, bursts and leaves a barrel at one of three places |
| things on the way | type 1C4, by the height of the active Kong: y $AAB-$AE1 one at x $20A, once; $8B0-$AAA one from above every 100 frames; $378-$607 from above and from the left; elsewhere (the fights) none |
| the end | five steps of paler colours ($BAA0B8, 10 frames each), five flames, a feather in each frame ($BAC8AB, 12 bytes, 1 = end), 120 frames; then the level is won as soon as the Kong stands |

## Small things ($BAB078)
| type | what |
|---|---|
| 050 | flies until it is out of the picture |
| 054 | drip: hangs, falls to y $1C0, begins again |
| 098 | end of a fight: the picture shakes more and more, pieces fly up, faster and faster (each $12C of OBJ_4E one), then the level is over |
| 09C, 0A0 | makes a bubble every 8 frames in 30 x 30 pixels round object FloatingLight; the bubble goes with it |
| 184 | floats to and fro, up and down. In level $1B a touch shows layer 3 for 600 frames |
| 18C | goes through a list of animations ($BAC259; $63 = goes on at another address); in the last fight, at 3 lives, it takes both Kongs 3 pixels up or down each frame |
| 2AC | bounces on y $1C5; after OBJ_46 frames once more, and away |

## Two screens with text
**Before a bonus room** ($BAB1B9; frame $BAB31E): three screens at $BAB3FE, by the kind of the room: byte tiles, byte registers, word colours, word song, then English and French: byte length, a byte nobody reads, the letters.
The letters are sprites, 8 x 16 pixels, and swing up and down, every second one the other way. 300 frames.

**Staff roll** ($BAB633; frame $BAB6F6): lines from $BAB90B on: byte length (0 = empty line), byte colours (bit 3: the same line in French follows), letters, 0. $60 waits one line, $61 the scrolling ends, $62 another picture, $63 the end.

Both frames are C now (c/scene_textframes.c, area rest1); only the one instruction $BAB31B (`jmp ($067D)`, called by the frame routine $808CC9) is the original's.

**$BAB31E bonus_text_frame**: sprites to OAM, fade, brightness. Every $0656 pictures ($0660 counts) the $065A groups of four sprites from $0200 on wave: the first word of a group's first sprite
goes $0200 down or up (its high byte is y, so 2 pixels), the second sprite follows $0800 beside it, the third and fourth go the other way; WayFlags bit 13 says which way.
$065E counts the screen's pictures: at 0 it fades out ($810F); a button (PadPressed & $F0C0) does the same once the screen is bright; when it is dark: `$24` = $87E1 (the level is loaded) through $808C9E.

**$BAB6F6 staff_roll_frame**: TalkFlags bit 1: the picture ($FC0000, $660 bytes to VRAM $5800; $F57D13, $240 bytes to the line's place); bit 6: the line made in the picture before ($7E3E00, $80 bytes) goes to
VRAM at $0652. Every second picture one pixel of scrolling ($0664 to BG1VOFS); every 16 pixels the next line: $0652 goes on by $40 (from $7800 back to $7000) and the character at $0662 decides:
0 an empty line; $60 nothing; $61 the scrolling ends (bit 2); $62 the picture is due (bit 1); $63 fade out and `$067F` = $B8FD (never in the text); else the line is made ($BAB580), and of a pair
English/French (second byte bit 3) the other one is passed over. With the scrolling ended and the screen bright, a button (PadHeld & $D0C0) fades out with `$067F` = $B8F9; dark: `jmp ($067F)`:
$B8F9 is `jml $8085E4` (the game starts again), $B8FD the story nobody tells.

Checked how (2026-12-25): `tools/ccheck.py scene_textframes -v --levels 3 --seeds 13 --replays bonus,credits,ending,e2,room120,room133`: 2 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 2 routines; 7 runs, 0 broken;
8573 comparisons (bonus_text_frame 551 of 712 calls compared, 86 of 86 instructions; staff_roll_frame 1128 of 8329 compared, 157 of 182 instructions). `tools/ccov.py show`: 7 of 94 lines never run in a comparison
(the jump at the roll's end, character $63): read against the listing. `tools/playcheck.py --seeds 45`: 14 of 14 plays identical, 1245328 calls of C. `tools/pclockstep.py --scenario bonus,credits,random --seeds 3 --frames 2400`:
3 of 3 runs identical (credits: 31737 logic frames). Replays bonus, credits, ending, room120 with NATIVE_POISON by hand reach their last frame. Planted faults, in copies: the wave's direction: FAIL (50 differences);
the length of the passed-over line: FAIL (14 differences). `tools/results.py`: 0 of 2.

## Bugs of the original (kept)
| where | what | what one sees |
|---|---|---|
| $BA9845 | the shield calls $B6CF65 and tests the flags, but those are from a `plx` | a Kong's touch never breaks a shield, whatever the ability |
| $B9EE72 | reads the type of the object in OBJ_48 without asking whether there is one; the word can be left over (met in play: $6E18, that is battery memory) | nothing, unless that memory holds $011C: then the companion would be missing |
| $BA9C35 | `jsr $F266` in bank $BA: the routine is in $B6, here are zeros | the game would stop if one of the bird's things (1C4) got a message; never seen |
| $B9E73F | sets bit 1 of a word and then asks whether the word / 2 is 0 | never: the question for the water behind it is never asked; the limit to the left stores the speed itself, so there is none |
| $B9E0C4 | GameFlags is loaded and overwritten by the next `lda` | the test is always true |
| $BA938F, $BA93E0 | `clc; sbc` | the wasp flies 1/256 pixel per frame faster to the left and up than to the right and down |
| $BA93D0 | the second test can never fail | upwards the wasp has no dead zone, it trembles there |
| $B9E5D1, $B9E7A3 | `sbc` with the carry clear | one pixel too few |
| $B9E8CE | adds with a carry that is left from a division | one pixel, sometimes |
| $B9EC9C | compares x with its own fraction word (probably the wrong word) | which jump a talking animal takes |
| $BCFAF5 | (bank of loader) looks at A, which is what the animation left | why the Kongs' routines have A as a result here |

## Never used
Command $8C. Code: $B9D01D, $D50E, $D52E, $D564, $D5C9, $D646, $D68C, $D880, $DA81, $DCAD, $DD19, $E33E, $E541, $E547; $BA9A30 (behind a `brl`). No script names them and nothing calls them.
Animation $30C has no script. The wasp writes $065C and $065E; nobody has been seen to read them. ($070B is read by the step $B6AF3E, see the wasp.)

## Not C
| address | why |
|---|---|
| $BAB31B, $BAB31E | frame of the bonus rooms' screen (bonus_text_frame, c/scene_textframes.c): ends through $808C9E with `$24` = $87E1 |
| $BAB6F6 | frame of the staff roll (staff_roll_frame, c/scene_textframes.c): ends with `jmp ($067F)`, to $8085E4 or Cranky's screen |
| the gates ($D4EF-$D5D3, $E3D3 and others) | jumped to, and they jump back into the machine. They are C, in gate(), but have no entry of their own: compared through animate and begin_animation |

## Checked by
Commands and their last lines, 2026-12-24, on one build of the C as it is now (levels and replays with the measured program of tools/ccov.py):

| command | last line |
|---|---|
| `tools/ccheck.py anim -v --levels all --force 20 --timeout 400` | anim: 129 PASS, 220 FORCED, 7 WEAK, 0 FAIL, 39 NODATA of 395 routines; 145 runs, 0 broken; 6089272 comparisons; 5855 of 5968 instructions run |
| `tools/ccheck.py anim -v --replays all --force 0 --timeout 400` | anim: 115 PASS, 0 FORCED, 12 WEAK, 0 FAIL, 268 NODATA of 395 routines; 68 runs, 4 broken; 661148 comparisons; 4328 of 5968 instructions run |
| `tools/playcheck.py --only anim --seeds 1-3` | 40 of 40 plays identical, 16500 fingerprints, 283320 calls of C |
| `tools/ccov.py show build/anim anim` | ccov: 2 of 2029 lines never run in a comparison |
| `tools/results.py anim` | results: 2 of 395 routines ...: both are false alarms, see below |

The 2 broken replays are c_bye3 and c_left: over the time limit, probably because the set-up of the staff roll unpacks pictures by invented values (it alone was slow when looked at in another replay). ccheck counts each of them twice. Without invented values both ran through, without a difference.
One constant was spoiled in each of the seven files, and the check failed each time.

Real calls, in which the game itself called the routine, were compared for 182 of 395 routines in play and for 129 more with things placed by hand (below). The other 84 were only compared in forced calls with invented registers and fields:
c/anim.c 1: D000; c/anim_kong.c 22: D618 D625 D62F D639 D658 D853 D85D D88E D8AA DA80 DC36 DC40 DC92 DC94 DCF7 DD1A E1B4 E1CF E1E2 E20F E237 E252; c/anim_things.c 55: E3D9 E3DE E402 E415 E439 E5C5 E6B1 E6ED E6F4 E6FB E705 E720 E72F E73B E887 E950 E96E E9B0 E9BD E9D1 E9E1 EA07 EA1A EA29 EA38 ED78 ED8D EDA2 EDB9 EDCE EE40 EE99 EE9F EECB EEDB EEE2 EEE8 EEEB EEF8 EF2D EF37 EF3C EF5A EF77 EF8B EFAC EFC0 EFDE EFE3 F00B F010 F015 F01A F06A F06F; c/anim_wasp.c 4: 9480 960F 9751 9762; c/anim_ghost.c 1: 9E84; c/anim_text.c 1: B48B.
Many of these only answer with the carry; ccheck calls them NODATA in play, though each was compared about 10000 times in forced calls.

results.py: `animate` C (read at $BBBB72, a jump to routines that set the carry themselves); `begin_animation` Y (read at $B3D0B3 only with the carry clear, and that way ends with `sec`, $B3D1D5).

Things that no play brings were made by a private program that sits behind the logic frame (not in git): it starts chosen animations on a thing beside the active Kong or on the Kong, hits the two bosses at chosen times and
breaks one shield at a time. In all these runs no memory
and no register differed. Some runs did stop at a precondition of the C or at a `brk` of the original itself, because the made thing lacked what its animation needs: an animal to ride, a boss, a list of grips ($B9F001), a content
($B9EEA7), a partner in OBJ_42 (animation $1AF: the gate $EC67 clears bits in the partner's OBJ_ANIM_ROUTINE; with a Kong as partner that names no routine any more). Those calls are no evidence for either side.

### Lines that no comparison has run
Two of 2029:
- c/anim.c, command 8C (C_HOLD_PLACE): no script has it. Read against $B9D4C5's entry again.
- c/anim.c, the `return false` behind the ASSUME at the end of gate(): never reached, by its sense.

Only reached with things placed by hand or in forced calls, so not proof that the game gets there: the gates $E713, $E794, $E958, $EB39, the bird's end and its barrel, the shield that comes back, the stroke that goes on from walking.

## Open
- What $B98000-$B9CFFF and the tables of $BA that bank $B6 reads ($BAA222-$BAABA7, $BAABBC-$BAB077, $BAC3AA-$BAC868) hold in detail: area bank6 reads them.
- Which picture each of the 347 routines belongs to is known by the number of the animation only, not by looking at each. Names like anim_turn_165 say so.
- OBJ_48 in $B9EE72 (see Bugs): who leaves $6E18 there was not followed.
- $B9EC9C: whether the comparison is meant like that.
- Type 184 and the bubbles: that the thing gives light is a guess from what it does in level $1B (it switches layer 3 on).

## What calls what
Made from the scripts (all of them followed from the table and from the places that routines set). How: call 81, wait 83, frame 84, if 8F, start 90. Numbers: animations of the first Kong 0-A2, of the second A3-145; * = a script that a
routine jumps to. gate(): in c/anim.c. `$` before each address: $B9.

| address | routine | how, in which animations |
|---|---|---|
| D12B | gate() | wait A 2A 34 35 3E 3F 50 52 A0 AD CD ... (157) |
| D4EF | gate() | wait 45 E8 |
| D4FE | gate() | wait 2D6 |
| D521 | gate() | wait 26 C9 |
| D541 | gate() | wait 29 CC |
| D55A | gate() | wait A 29 5F 72 75 A9 AD CB CC 102 ... (13) |
| D56E | gate() | wait 6 3E 72 75 7A 118 |
| D589 | gate() | wait 5F 102 |
| D5A4 | gate() | wait 6 7 A 16 17 1B 22 23 25 28 3F 5F ... (36) |
| D5B1 | gate() | wait 1A BD |
| D5D3 | gate() | wait F2 F7 |
| D5F3 | kanim_not_last_fight | if 45 E8 |
| D600 | kanim_no_bonus_won | if 9A-9E 13E |
| D618 | kanim_world_flag_40 | if 2D6 |
| D625 | kanim_on_foot | if 86 8B |
| D62F | kanim_is_diddy | if 86 8B |
| D639 | kanim_active_wants_to_stand | if F2 F7 |
| D658 | kanim_holds_y_long | if 8A |
| D674 | kanim_touches_ground | if 9 73 A9 116 |
| D67F | kanim_lift_is_still | if A2 145 |
| D6A5 | kanim_in_the_air | if AC |
| D6B0 | kanim_falls | if 73 116 |
| D6BA | kanim_goes_on | if 5F 102 |
| D6D1 | kanim_block_0C_even | if AC |
| D6DF | kanim_faster_than_200 | if AC |
| D6F2 | kanim_faster_than_C0 | if AC |
| D705 | kanim_stand | call F 85 8F B2 128 |
| D853 | kanim_fall_if_active | call A2 145 |
| D85D | kanim_won_last_fight | call 45 E8 |
| D86B | kanim_take_new_4 | call 45 |
| D888 | kanim_set_42 | call 45 46 E8 E9 |
| D88E | kanim_clear_42 | call 45 46 E8 E9 |
| D891 | kanim_stop | call F 13 B2 B6 16D; frame 175 176 |
| D896 | kanim_put_away | call 13 B6 |
| D8AA | kanim_picked_up | call 14 B7 |
| D8BC | kanim_throw_partner | call 26 C9 |
| D965 | kanim_throw_thing | call 14 B7 |
| D9E6 | kanim_cheer_stands | call 9A-9E A1 A3 13E 144 146 |
| D9ED | kanim_cheer_walks | call 9A-9E A1 A3 13E 144 146 |
| D9FD | kanim_end_song_2 | call 9E |
| D9FF | kanim_end_song | call 9A-9D A1 A3 13E 144 146 |
| DA19 | kanim_start_running_off | call 29 CC |
| DA30 | kanim_run_speed | frame 4 |
| DA50 | kanim_leap_off | call 2A CD |
| DA5B | kanim_nothing | call 8 18 24 AB AC BB C7 |
| DA5C | kanim_lose_life_music | call A AD |
| DA61 | kanim_go_dark_to_map | call A AD |
| DA75 | kanim_freeze_all | call A |
| DA80 | kanim_nothing_2 | call A AD |
| DA94 | kanim_hit_puff | call A |
| DAA3 | kanim_ride_ends_too | call 4F 59 7F 84 85 89 F5 128 |
| DAAF | kanim_start_2C | call 2D D0 |
| DAB7 | kanim_climb_speed | frame 37 38 DA DB |
| DAE0 | kanim_leave_hanging | frame 2F D2 |
| DB11 | kanim_hang | call 32 33 D5 D6 |
| DB19 | kanim_climb_on | call 30 31 D3 D4 |
| DB45 | kanim_climb | frame 30 31 D3 D4 |
| DB64 | kanim_swim_again | call 44 E7 |
| DB6C | kanim_swim | frame 43 E6 |
| DB9B | kanim_ride_speed | frame 68 |
| DBB0 | kanim_hurry_near_ground | frame 73 116 |
| DBC5 | kanim_stop_at_once | call 8A; frame 64 |
| DBC8 | kanim_rattly_jumps | call 5F 102 |
| DBF4 | kanim_ride_hop | call 83 |
| DBF9 | kanim_ride_stands | call 65 86 8B |
| DC01 | kanim_look_where_it_goes | call 86 8B |
| DC10 | kanim_shot_begins | call 86 8B |
| DC17 | kanim_shoot_again | frame 86 8B |
| DC36 | kanim_shoot_2A | call 86 8B |
| DC40 | kanim_shoot_28 | call 86 8B |
| DC4A | kanim_shoot_2C | call 86 8B |
| DC68 | kanim_dust_when_fast | call 6B |
| DC7D | kanim_ride_speed_2 | frame 6B |
| DC92 | kanim_nothing_3 | call 7F 122 |
| DC93 | kanim_nothing_4 | call 7F 122 |
| DC94 | kanim_drop | call 45 E8 |
| DC98 | kanim_take_new_6 | call E8 |
| DCB5 | kanim_carrying_speed | frame A6 |
| DCCA | kanim_carrying_run_speed | frame A7 |
| DCE2 | kanim_normal_speed | call A9 |
| DCE8 | kanim_partner_starts_27 | call 26 C9 |
| DCF0 | kanim_carry_in_front | call B2 |
| DCF7 | kanim_carry_behind | call B6 |
| DCFE | kanim_team_speed | frame B4 |
| DD1A | kanim_carry_in_front_2 | call BA |
| DD21 | kanim_hurt_leap | call A 28 AD CB |
| DD2B | kanim_land_puff | call AD |
| DD3A | kanim_end_air_roll | frame AE |
| DD61 | kanim_rope_turn_speed | frame 33-35 D6-D8 |
| DD7C | kanim_rope_to_state_37 | call 34 D7 |
| DD8E | kanim_rope_to_state_35 | call 35 D8 |
| DD9C | kanim_leave_hanging_2 | frame 36 D9 |
| DDB7 | kanim_leave_hanging_across | frame 39 DC |
| DDC9 | kanim_hang_across | call 3A DD |
| DDE8 | kanim_go_across | frame 3A DD |
| DE17 | kanim_climb_on_2 | call 37 38 DA DB |
| DE43 | kanim_end_roll | call 9 |
| DE7C | kanim_end_roll_2 | call AC |
| DEAE | kanim_roll_speed | call 9 AC |
| DEBE | kanim_stop_at_once_2 | call A 28 AD CB |
| DEC1 | kanim_hurry_when_falling | frame 6 72 A9 |
| DECC | kanim_hurry_to_ground | frame 6 7 17 1B 23 72 77 78 82 A9 AA BA ... (14) |
| DEE7 | kanim_start_0D | call C AF |
| DEEF | kanim_land | call 6 7 16 17 1A 1B 22 23 25 72 73 75 77 78 7A ... (26) |
| DF51 | kanim_jump | call 5 15 21 6D 6E 70 A8 B8 C4 111 113 |
| DFD3 | kanim_go_on_or_fall | call 14 26 48 B7 C9 EB |
| DFE1 | kanim_landed | call 8 18 24 7C 7D 7F 81 82 84 AB BB ... (15) |
| DFE5 | kanim_go_on_as_it_moves | call 2 9 E 12 13 1E 63 64 66 8E 95-99 ... (21) |
| E013 | kanim_turn_round_active | call 32 D5 |
| E019 | kanim_turn_round | call 2 12 1E 44 63-67 A5 B5 C1 E7 ... (33); start 178 184 185 19C |
| E021 | kanim_turn_if_needed | frame 11 1F C2 |
| E06C | kanim_turn_if_needed_2 | frame 5F 60 102 |
| E07A | kanim_leave_running | call 4 A7 B4 |
| E0A8 | kanim_leave_standing | frame 1 10 1D 5E 61 A4 B3 C0 |
| E0E0 | kanim_stop_walking | call 3 4 11 1F 68 6B A6 A7 C2 |
| E101 | kanim_walk_to_run | frame 3 |
| E162 | kanim_partner_jumps_off | call 49 |
| E198 | kanim_fly_to_saved_place | call 49 |
| E1CF | kanim_step_and_fly | call EC |
| E1E2 | kanim_partner_jumps_up | call EC |
| E20F | kanim_protect_0C | call 8E |
| E219 | kanim_strike_box | frame 8E |
| E221 | kanim_fall_on | call 8E |
| E237 | kanim_dust | call 89 |
| E23F | kanim_gather_strength | frame 89 8A |
| E252 | kanim_charge_when_let_go | frame 89 8A |
| E2B6 | kanim_fish_swims | frame 62 |
| E2F5 | kanim_ride_stands_2 | call 67 |
| E2FD | kanim_fish_strikes | call 8F |
| E30A | kanim_shoot_again_2 | frame 8F |
| E331 | kanim_diddy_mount_picture | call 8E 8F |
| E357 | kanim_protect_11 | call 8F |
| E35F | kanim_dash | call 8F |
| E385 | kanim_rattly_gathers | frame 87 12A |
| E3D3 | gate() | wait F1 |
| E3D9 | anim_listen_2 | frame F1 |
| E3DE | anim_listen_or_play_2 | frame F1 |
| E3E5 | anim_listen_only_2 | frame F1 |
| E402 | anim_talk_when_46_2 | frame F1 |
| E40A | gate() | wait 4E |
| E410 | anim_listen | frame 4E |
| E415 | anim_listen_or_play | frame 4E |
| E41C | anim_listen_only | frame 4E |
| E439 | anim_talk_when_0E | frame 4E |
| E43E | gate() | wait 4E |
| E44F | anim_turns_to_other | if 4E F1 |
| E463 | gate() | wait 4E F1 |
| E469 | gate() | wait 4E F1 |
| E511 | anim_remove | call 154 15C 168 19E 1B1 1B5 1B6 1BB 1BC 1BF 1C0 1F8 1F9 ... (26) |
| E516 | anim_hum | frame 2FA |
| E51E | anim_strike | call 1BC |
| E535 | anim_next_state | call 16D 188 194 *; start 16D |
| E53E | anim_next_step | call 175 1AC 1AF; start 17B 17C |
| E544 | anim_next_state_2 | call 2BB-2BE 2D2 |
| E551 | gate() | wait 162 16E 171 174 17F 18F 192 199 19D ... (15) |
| E55D | gate() | wait 191 * |
| E575 | anim_nothing | start 161 164 165 167 16A 16B 170 173 175 176 187 18B 18C ... (61) |
| E594 | anim_steps | call 1B5 |
| E5AB | anim_noise_turn_170 | frame 16F |
| E5BF | anim_turn_165 | frame 163 |
| E5C5 | anim_splash | call 167 |
| E5DF | anim_noise_on_ground | call 163 165 |
| E5EE | anim_4E_is_0 | if 1F4-1F7 2E2 2EC 2F4 2FC |
| E5F4 | anim_brakes_or_turns | frame 1F5 |
| E601 | anim_brakes | frame 1F4 |
| E614 | anim_run_off | start 1F4 1F6 |
| E62E | anim_hop_380 | call 1F4 1F7 |
| E634 | anim_running_dust | call 1F5 |
| E679 | anim_quarter_speed | call 160 |
| E686 | anim_speed_1_5 | call 160 |
| E692 | anim_turn_161 | frame 160 |
| E698 | anim_turn_173 | frame 172 |
| E69E | gate() | wait 194 |
| E6AA | gate() | wait 193 194 |
| E6B1 | anim_faces_kong | if 1A2 |
| E6C0 | anim_turn_1A0 | frame 19F 1A2 |
| E6C6 | anim_things_stand_still | if 1A2 |
| E6D2 | anim_turn_1A4 | frame 1A3 |
| E6D8 | anim_jump_at_160 | frame 307 |
| E6E7 | anim_turn_178 | frame 177 |
| E6ED | anim_wants_to_turn | if 179 |
| E6F4 | anim_fish_stops | frame 179 |
| E713 | gate() | wait * |
| E720 | anim_sink_sideways | call * |
| E72F | anim_goes_forward | if 17B |
| E73B | anim_visible_bit0 | if 17B |
| E73F | anim_jump_at_kong | if 17C |
| E781 | anim_faces_kong_2 | if 17C |
| E794 | gate() | wait 17C |
| E7DE | anim_turn_1AA | frame 1A9 |
| E7E4 | anim_leap_forward | call 1AA |
| E7F2 | anim_turn_beside | call 1AA |
| E80C | anim_slow_down | frame 181 |
| E816 | anim_jump_at_step_0 | frame 190 |
| E825 | anim_start_hop | call 191 * |
| E860 | anim_hop_ends | if 191 * |
| E87E | anim_turn_early_198 | frame 196 |
| E887 | anim_turn_2DC | frame 2DB |
| E8E3 | anim_turn_early_19C | frame 19A |
| E8EC | anim_no_falling | frame 1A6 |
| E8F1 | anim_stop_y | call 1A6 |
| E8F4 | anim_y_speed_3 | call 1A6 |
| E8FD | anim_y_speed_4 | call 1A6 |
| E902 | anim_wants_down | if 1A6 |
| E909 | anim_wants_up | if 1A6 |
| E913 | anim_dive_or_drip | frame 1A6 |
| E937 | anim_back_off | call 17D |
| E950 | anim_hop_380_step | call 17E |
| E958 | gate() | wait 17D 17E |
| E96E | anim_count_balloon | call 2C0 |
| E972 | anim_turn_16A | frame 169 |
| E978 | anim_stroke | call 16C |
| E9B0 | anim_rounds_4B | if 16D |
| E9BD | anim_no_rounds_1D | if 16D |
| E9CB | anim_turn_1EF | frame 1EE |
| E9D1 | anim_throw_hook | call 1F1 |
| E9E1 | anim_jump_when_hook_is_back | frame 1F1 |
| E9EF | anim_rounds_10 | if 188 |
| E9FA | anim_rounds_11 | if 188 |
| EA07 | anim_spin_up | frame 18B |
| EA29 | anim_has_frame_routine | if 18B |
| EA2F | anim_clear_52 | call 18B |
| EA32 | anim_then_18C | call 18B |
| EA38 | anim_then_18D | call 18B |
| EA3E | anim_make_thrown_thing | call 18B |
| EA4E | anim_throw_it | call 18C 18D 18F |
| EA9E | anim_run_up | frame 18E |
| EABE | anim_turn_2D1 | frame 2D0 |
| EAD0 | anim_jump_when_odd | frame 2D4 |
| EADD | anim_jump_when_even | frame * |
| EAEA | anim_hop_goes_on | if 2D4 * |
| EAFC | anim_jump_with_44 | frame 2C6 |
| EB08 | anim_is_pressed_switch | if * |
| EB0F | anim_make_from_4E | if 2C6 |
| EB24 | anim_asks_stun | call 2CB |
| EB2C | gate() | wait 2CB |
| EB39 | gate() | wait 2CB |
| EB6C | anim_next_time | call 2CA |
| EB88 | gate() | wait 2CA |
| EB96 | gate() | wait 2C8 |
| EB9D | gate() | wait 2C9 |
| EBA4 | anim_close | frame 2C7-2CA |
| EC23 | gate() | wait 1AC 1AD |
| EC30 | anim_4E_is_not_0 | if 2DA |
| EC36 | anim_second_walks | frame 1AF |
| EC4A | anim_second_listens | frame 1AF |
| EC67 | gate() | wait 1AF |
| ECED | anim_tell_owner_when_0E | frame 1B1 |
| ECF5 | anim_tell_owner | call 1B1 |
| ED0A | anim_turn_2DE | frame 2DD |
| ED20 | anim_roll_with_speed | frame 1C6 |
| ED6F | anim_state_is_1 | if 2BB-2BE |
| ED78 | anim_fly_off | call 14C |
| ED8D | anim_animal_147 | call 14E |
| ED95 | anim_hop_300 | call 148 14D |
| EDA2 | anim_fly_off_slowly | call 14D |
| EDB9 | anim_fly_off_2 | call 14F |
| EDCE | anim_to_front | call 14C 14D 14F |
| EDD4 | anim_picture_changes | call 1BD 1BE |
| EDDB | anim_firework_ends | call 1BD 1BE |
| EDEC | anim_wait_then_2A8 | frame 2A7 |
| EDF9 | anim_state_2 | call 2A8 |
| EDFF | anim_wait_in_2A6 | call 2A8 |
| EE0B | anim_wait_then_2A9 | frame 2A6 |
| EE18 | anim_state_3 | call 2A9 |
| EE1E | anim_wait_in_2A7 | call 2A9 |
| EE2A | anim_turn_2CF | frame 2CE |
| EE40 | anim_turned_2CE | call 2CF |
| EE4B | anim_kong_voice | call 2E1 |
| EE5F | anim_make_companion | call 2E1 |
| EE99 | anim_state_2b | call 2B1 |
| EE9F | anim_make_48 | call 2B1 |
| EEA7 | anim_make_content | call 2B1 |
| EECB | anim_world_flag_80 | call 2D6 |
| EEDB | anim_no_world_flag_80 | call 2D6 |
| EEE2 | anim_state_3b | call 2D7 |
| EEE8 | anim_remove_2 | call 2D7 |
| EEEB | anim_make_1C | call 151 |
| EEF3 | anim_remove_3 | call 2D9 |
| EEF8 | anim_start_14B | call 150 |
| EF00 | anim_cool_water | call 1B8 |
| EF12 | anim_make_DE | call 1B8 |
| EF1A | anim_start_1B7 | call 1B8 |
| EF22 | anim_stop_x | frame 161 173 17D 1A0 1A2 1AA |
| EF25 | anim_asks_hit_by_boss | call 1E7 |
| EF2D | anim_to_B68CC2 | call 294 |
| EF32 | anim_to_B68CE1 | call 296 |
| EF37 | anim_to_B68CB7 | call 298 |
| EF3C | anim_to_B69D96 | call 25A |
| EF41 | anim_next_state_3 | call 229 |
| EF44 | anim_way_flag_4000 | call 257 |
| EF50 | anim_to_B69043 | call 257 |
| EF55 | anim_to_B6A838 | call 24B 24D |
| EF5A | anim_start_scene | call 25A 287 |
| EF77 | anim_to_B6A3F4 | call 27A 28A |
| EF7C | anim_to_B6A40F | call 278 285 |
| EF81 | anim_to_B6A41C | call 247 28A |
| EF86 | anim_to_B6A421 | call 287 |
| EF8B | anim_to_B6A7E8 | call 24A |
| EF90 | anim_to_B6AD8B | call 268 |
| EF95 | anim_to_B6AD93 | call 277 |
| EF9A | anim_one_lower | call 282 |
| EF9D | anim_to_B6ACD8 | call 27A 28A |
| EFA2 | anim_to_B6A3CE | call 277 |
| EFA7 | anim_to_B6A8E0 | call 270 283 |
| EFAC | anim_to_B6ABCB | call 270 283 |
| EFB1 | anim_to_B69493 | call 1D7 263 271 273 284 |
| EFB6 | anim_to_B69499 | call 1D7 263 273 274 |
| EFBB | anim_to_B6A892 | call 25A 270 283 |
| EFC0 | anim_to_B6AD0D | call 26D |
| EFC5 | anim_to_B6AA9B | call 260 |
| EFCA | anim_to_B6AAA4 | call 260 |
| EFCF | anim_to_B6AA8B | call 26D 294 |
| EFD4 | anim_to_B6AA93 | call 26D 294 |
| EFD9 | anim_to_B6AABE | call 257 270 283 |
| EFDE | anim_to_B6AAAA | call 270 283 |
| EFE3 | anim_to_B6AC99 | call 278 285 |
| EFE8 | anim_to_BA9751 | call 23E 23F |
| EFED | anim_to_BA943A | call 231 241 262 2A1 |
| EFF2 | anim_to_BA9450 | call 231 241 |
| EFF7 | anim_to_B6DD63 | call 20F |
| EFFC | anim_to_B6DBF6 | call 20F |
| F001 | anim_to_B6DBBA | call 212 215 |
| F006 | anim_to_B6DBD2 | frame 20F |
| F00B | anim_to_B6DB36 | start 212 |
| F010 | anim_to_B6DBE0 | call 212 |
| F015 | anim_to_B6DC2B | call 215 |
| F01A | anim_to_B6DC3F | call 215 |
| F01F | anim_to_B6CA9E | call 208 234 |
| F024 | anim_to_B6CF91 | call 200 203 |
| F029 | anim_to_B6CF96 | call 200 203 |
| F02E | anim_to_B6CF9B | call 200 203 |
| F033 | anim_to_B6CFA0 | call 200 203 |
| F038 | anim_to_B6CFA5 | call 200 203 |
| F03D | anim_to_B6CFAA | call 203 |
| F042 | anim_to_B6CFCA | frame 206 |
| F047 | anim_to_B6CFD1 | frame 206 |
| F04C | anim_to_B6CFD8 | frame 206 |
| F051 | anim_to_B6F753 | call 200-203 207 |
| F056 | anim_to_B6F71A | call 2E4 2FE 302 |
| F05B | anim_to_B6F725 | call 2E8 2E9 |
| F060 | anim_to_B6F72F | frame 2FE 302 |
| F065 | anim_to_B6F746 | call 2A3 |
| F06A | anim_to_B6F904 | call 20A |
| F06F | anim_fight_is_won | call 20C |
| F080 | anim_to_BAC256 | call 1C7-1D6 1D9-1E6 |

### What the animation routines leave in X (2026-12-24)
$B9D100, $B9D0F3 and $B9D0C6 end with X = the object being run **as $64 says at that moment** (every command reloads it with `ldx $64`). A routine called by a script may change $64: the wasp's $BA9450 (animation $231, commands at $F9:80DD) starts animation $232 for the second part and then sets $64 to the word at $0654, the fight's main object. In the credits the wasp walks past with that animation and there is no fight, so $64 and X become whatever $0654 holds, and the walker ($80FA25) reads its animation's number there. The C gave that X already (`cpu.x = CurObject`). One case was not exact and is now: behind the routine of each frame X is the value from before that routine (`phx` $B9D148, `plx` $B9D14F), also when the routine changes $64. `tools/ccheck.py "anim*" --replays credits,ending,boss,team --levels 96,3 --seeds 9`: 127 PASS, 214 FORCED, 8 WEAK, 0 FAIL, 46 NODATA of 395; 6 runs, 0 broken; 162921 comparisons.

**Limit of the numbers above:** plays in levels from before 2026-12-24 16:55 held one fixed set of buttons (docs/TRAPS.md); the comparisons were right, but the play was much less varied than "all levels" suggests. Repeated since
with real buttons: a few levels with `tools/ccheck.py` (0 FAIL) and all levels with `tools/playcheck.py` (143 of 145, the other two stop in the original too). Not repeated: `ccheck anim --levels all` and the count of lines.
