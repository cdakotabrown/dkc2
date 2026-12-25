# Loader: $BB8000-$BBC8FE, $BCFA78-$BCFF70
C: c/loader.c (pictures, colours, unpacking), c/loader_spawn.c (objects come and go), c/loader_stage.c (a stage is loaded), c/loader_effects.c (its HDMA), c/loader_place.c (the level's things),
c/loader_progress.c (progress, battery memory), c/loader_scene.c (scenes), c/loader_box.c (collision boxes).
Bank $BB builds a stage from its description in bank $FD and keeps the books: which object has which tiles and colours, which thing of the level is there, what has been reached.
Bank $BC holds the table of pictures, the boxes of the pictures and the tests who touches whom. (It does not build sprites: that is $B59Cxx, docs/level.md.)

## Flow
| when | what |
|---|---|
| a stage begins ($8087E1) | screen_off $BB91D9, load_stage $BB9210 |
| each frame | place_near_camera $BBB5C4; nearly every object calls leave_if_far $BBBB99; Kongs in a scene call go_on_with_scene $BBC140 |
| an object is made | spawn $BB8432 and its variants, with a script from bank $FF |
| an object ends | remove_object $BB82B8 |
| an object looks for contact | set_box $BCFB58, then `jml [$09F9]` = touches_kongs $BCFCB5 or touches_both_kongs $BCFCA5 |
| a stage is left | $BBBE28-$BBC058: by the kind of the target, see "Stages" |

load_stage in order: percentage; clear the level's memory; checkpoint; read_stage; camera; dark palettes; tiles, colours, registers (ST_VIDEO); ST_BEFORE; sort_placements; hook; shape of the level;
blocks; hook; ST_AFTER (the Kongs come in); layers; HDMA (ST_EFFECT); music.

## Stages
206 numbers, 0-195 are stages; 196-205 are "no stage" (kind 5, two bytes; the two-player contest asks for them). $FD0000 + 2 * number -> address in $FD of the description. read_stage() decodes it to $0515 (the one played) or $0553 (one that is looked at).

In ROM: kind (word); kind 1: number of the bonus room (byte); address of the look (word); layout (byte); a list of 24-bit addresses up to a word 0 (always empty); how the Kongs come in (byte);
3 bytes, open; entrances of 5 bytes (byte, x, y) up to $FF; exits (words, stage in 9 bits) up to a word with bit 15; a word; the pairs of stages that the map opens, up to $FFFF.

| kind | stages | what | leaving to it |
|---|---|---|---|
| 0 | 39 | level | over the map |
| 1 | 85 | bonus room or other room that one comes back from | marks of the level are kept, ReturnLevel/ReturnEntrance |
| 2 | 3: $12, $22, $2A | the same, music goes on | as 1 |
| 3 | 8: $09 $0D $21 $60 $61 $63 $6B $B9 | boss | over the map |
| 4, 5 | 40: $38-$5F; 12: $30-$37 $64-$67 | only the kind is there: places on the map (probably) | over the map |
| 6 | 9: $06 $1E $90 $9A-$9C $9F $BE $BF | another part of a level | loaded at once |

| off (from $0515) | name | meaning |
|---|---|---|
| +00 | ST_KIND | see above |
| +02 | ST_VIDEO | 0-20, table $BB9592: which tiles, colours, extra pictures |
| +04 | ST_EFFECT | 0-26, table $BB95BC: HDMA |
| +06 | ST_SONG | low byte: song |
| +08 | ST_AFTER | routine in $BB: $AD34 (nearly all), $AD06, $AD19 (each one stage): Kongs, and a scene |
| +0A | ST_BEFORE | $ACE2, $ACEE, $ACFA: sets $88 to 6, 5, 5 |
| +0C | ST_ENTRY | how the Kongs come in (area player) |
| +0E | ST_CAMERA | argument of $B5BCA8 |
| +10 | ST_LAYOUT | part of the map, docs/level.md |
| +12, +14 | - | upload program ($94), frame program ($96); docs/scene.md |
| +16 | ST_FLAGS | $02 sprites one priority higher, $04 no map, $10 dark sprite palettes |
| +18 | ST_BONUS | byte; 0 = not counted |
| +1C | ST_LIST | address of the entrances |
| +1E, +20 | ST_START_X, _Y | pixels |
| +22, +24 | ST_REGISTERS, ST_TILES | set numbers |
| +26 | ST_ENTRANCE | always the number of the last entrance, see bugs |
| +28 | ST_EXITS | 8 words |
| +3B | - | byte of the entrance taken; $0550 bit 1: the Kongs look left |
| +3C | ST_NEXT | address in $FD of the pairs for the map |

The look (51 records of 19 + 2 bytes at $FD479E-$FD4BCD) holds +02 +04 +06, the layers' palette ($0A8E), +0A... in this order: video, effect, song, palette, before, after, registers (byte), tiles (byte),
+12, +14, camera (byte), flags.

## Sets
| table | entries | record |
|---|---|---|
| $FD819A tile sets | 62 sets, 263 blocks | 7 bytes: bank (0 = end), address, VRAM word address (bit 15 = packed), bytes for VRAM. `tools/unpack.py --sets` lists them |
| $FD79E2 register sets | 58 | word: register, bit 15 = two bytes follow, else one; 0 = end |
| $FD5FEE palettes | words | address in $FD |
| $FBE800 | words | script of a kind of thing, byte offset |
| $FF047E spawn scripts | 274 words | address in $FF, byte offset |
| $FE0000 lists of things | 196 words | address in $FE |
| $BC8000 pictures | 3456 of 4 bytes | address (24 bits), docs/level.md |
| $BCB600 | 3456 words | address in $BC of the picture's box |
| $BCD100-$BCF9FF | records of 8 bytes | boxes |
| $BCFA00 | 15 records | boxes by number |

A tile set's size may be larger than what was unpacked (set 2: 29120 bytes sent, 28416 unpacked): what was in $7F before goes to VRAM as well.

## Compression  ($BB8D91, X = address, Y = bank, A = where in $7F; returns X = length. $BB8D9E: X = bank, Y = address, to $7F0000)
There is one format. Head of $27 bytes, then a stream of nibbles, the high one of a byte first. Bytes and longer numbers may start in the middle of a byte.

| off | size | |
|---|---|---|
| +00 | 1 | not looked at |
| +01, +02 | 1 | byte for commands 4 and 5 |
| +03, +04 | 1 | byte for commands 7 and 8 |
| +05 | 2 | word for command 6 |
| +07 | 32 | 16 words for command F |
| +27 | | nibbles |

| nibbles | writes |
|---|---|
| 0 n | the next n bytes; n = 0: end |
| 1 bb | one byte |
| 2 bb bb | two bytes |
| 3 n bb | n + 3 times bb |
| 4 n, 5 n | n + 3 times the byte +01, +02 |
| 6 | the word +05 |
| 7, 8 | the byte +03, +04 |
| 9 n | 2 bytes from n + 2 back |
| A n dd | n + 3 bytes from (n + 3) + dd back |
| B n ddd | n + 3 bytes from $103 + ddd back |
| C n dddd | n + 3 bytes from dddd back |
| D | the last byte again |
| E | the last word again |
| F n | word n of the head |

Copies go byte by byte and may overlap what they write; command 9 reads and writes a whole word.
Scratch: $32-$57, and two tables of 256 bytes in $7E2000/$7E2100 (the nibbles of every byte) that are made anew in each call.

## Objects: tiles, colours, scripts
| address | what |
|---|---|
| $0B04 | 15 words: who has these 32 tiles of VRAM; 0 = free. 14 are given out one by one, from the top |
| $0B64 | 8 words: address of the colours in each sprite palette, 0 = free |
| $0B74 | 8 words: how many use it; negative = never shared |
| $0B24, $F1 | 16 entries of 4 bytes for vblank: address, bank, first colour; next to fill |
| $1732, $1730 | 3 entries of 8 bytes: size, VRAM, address, bank with bit 15; bytes used |
| $7F9650 | $0EA8 bytes: the sprite palettes darker, for stages with flag $10 |

What remove_object gives back depends on the type: below $6C tiles shared by the type (freed with the last one); $6C-$83 two slots; $84-$E3 nothing; from $E4 one slot.
Its carry means nothing but is handed on: $B3D3F9 (a barrel that bursts, c/things_enemies.c `barrel_flies`) ends with `jsl $BB82B8`, `rts`, and its callers ($B3D306, $B3D354) go by `bcs`. The carry is: unchanged if there is no object; set for types $84-$E3 (`cmp #$84`); clear where one slot is freed (the last `lsr` in $BB83B4); from the `cmp` of the two slots in $BB83C5 (set if the first is not below the second); that of release_palette $BB8C06 (set = the colours are still used) where another object of the type stays. The C gives these values and names C on $BB82B8, $BB82C3, $BB82D2, $BB83B4, $BB83C5 (2026-12-25: `tools/ccheck.py "loader*"`, 12 levels, seed 1: 71 PASS, 105 FORCED, 2 WEAK, 0 FAIL, 28 NODATA of 206, 437740 comparisons; `tools/playcheck.py --only loader --seeds 1-2`: 27 of 27 plays identical; three wrong carries put in: 3 of 3 noticed in levels 3, 20).

A **spawn script** (bank $FF) is a list of words. Below $8000: field of the object, value. Commands (high byte):

| | arguments | |
|---|---|---|
| 80 | | end |
| 81 | animation | starts it ($B9D09B) |
| 82 | address | fields from another place; faulty, not used by any script |
| 83 | script | as if it stood here |
| 84, 8C | colours | palette by address |
| 8D | number | palette by number |
| 85 | bits | flips and priority |
| 86 | x, y | place beside the maker, mirrored with it |
| 87 | field, value | negated if the maker looks left |
| 88 | x, y | place beside $0A3E, $0A40 |
| 89, 8E | type, palette, address, bank and tiles | tiles shared by the type; palette by address, by number |
| 8A | 13 words | 13 fields in a fixed order |
| 8B | bits | as 85, one priority higher in stages with flag $02 |

## The level's things
An entry of the list is 8 bytes: word 0, x, y, script. They are numbered from 1. Word 0: bits 0-3 kind (0 = end), 4-7 margins, 8-12 group.

| kind | entries | comes | goes |
|---|---|---|---|
| 1 | 3903 | near | when far from the picture and its place is far, too |
| 2 | 151 | near | at margin $50; a stand-in (type $F0) keeps the place until that is out of view |
| 7 | 44 | near; two slots | as 1 |
| 9 | 355 | near; no slot | as 1 |
| A, B, C | 67, 0, 0 | if bit 0, 1, 2 of $0923 | as 1 |
| D | 15, all in stage 33 | bit 0 of $0923; shared tiles | as 1 |
| E | 2, in stage 3 | near, and the start code at $00840D is the original's | as 1 |
| F | 0 | near | as 2, its own margins |

Memory: $7E7A12, a word for each entry: object | $8000 left its group for good | $4000, $2000 marks that survive (kept in $7E4C00 during a bonus room).
At the start the list is sorted into squares of 256 pixels ($0BA6: 192 words -> list of numbers in $7E5A12); place_near_camera looks at one square only, so an entry stands in all squares from which it
can be seen. A **group** (464 entries in 42 stages) comes as a whole, with a watcher (script $22) that removes it when all members are far.
Margins: 7 kinds of 8 words at $BBB93C: left, width, top, height for coming, and the same for going.
$05BB bit 6 is left from development: things are then only shown, as types $90, $F4, $F8.

## Screen effects
27 routines (c/loader_effects.c). They fill HDMA tables at $7E8012-$7E8FFF; names of the tables: c/loader_effects.c, docs/scene.md. Five (0, 2, 5, 7, 11) only set $78 (sprite tile data an upload may take).
Water (6, 14, 17-19, 25, 26) starts at the height that set_water_level() takes from $BBAC4A/$BBAC76: pairs of stage and row, then a height for each entrance; negative = a floor that rises ($0D54).

## Scenes
12 scenes at $BBC18D: pairs of wait (frames, after the step) and step. The steps are in c/loader_scene.c. Started by the stage ($AD06: 1; $AD19: 2 or 9; stages $09 $0D $21 $63 $6B: 5 6 7 8 10) and from other
banks. Scenes 0 and 1 are the same list.

## Boxes
A box is left, top, right, bottom in the level, borders included; right = 0 = none. In ROM: x, y, width, height from the object's place; the picture's flips turn it.

| address | whose |
|---|---|
| $09A3 / $09AB / $09B3 | active Kong: body, second, smallest around both |
| $09BB / $09C3 / $09CB | other Kong |
| $09D3 / $09DB / $09E3 | object being run |
| $09EB | animal that is ridden (one only) |
| $09F5 | result: 1 its body touches the Kong's second, 2 its second the Kong's body, 4 body and body; $400, $200 the same with the animal |
| $D9-$DF, $E1-$E7 | rectangle searched, box found |

An object is only tested if its bits ($EB) and OBJ_COLLIDES of the other have one in common.

## Battery memory
$B06000-$B067FF. The word $B06000 is only used by the memory test at the start and left 0. Three files of $2A8 bytes: $B06008, $B062B0, $B06558. A file is a copy of the buffer $7E56CA.

| off | size | |
|---|---|---|
| +000 | 2 | sum of the words +006 to +2A0 |
| +002 | 2 | exclusive or of the same words |
| +004 | 1 | $52, + 1 if it is player 2's turn. Bit 0 is not tested |
| +005 | 1 | mode: 0 one player, 1 team, 2 contest |
| +006 | $14E | player 1 |
| +154 | $14E | player 2, only written in a contest |
| +2A2 | 6 | nothing; not in the sums |

| off in a part | from | |
|---|---|---|
| +00 | $D5-$D8 | frames played |
| +04 | $0904 | percent |
| +05 | $08CC, $08CE, $08D0 | low bytes: three kinds of coins (probably) |
| +08 | $D3 | stage |
| +09, +0B | $08C2, $08C4 | flags; $08C2 with $0200 = this part is in use |
| +0D | $7E5972 | 32 bytes: two bits for each of 120 entries of $7E3200, packed by $B4B0CF (the map's, probably) |
| +2D | $7E5992 | 32 bytes: one bit for each of 108 entries of $7E2A00, the same |
| +4D, +6D, +8D | $7E59B2, $59D2, $59F2 | a bit for each stage: bonus room done, coin found, level cleared |
| +AD, +AF, +B1 | $06B1, $06AB, $06A9 | place on the map |
| +B3 | $08A4 | active Kong |
| +B4 | $08D2-$0901 | 48 bytes, open |
| +E4 | $060B | options; bit 1 is cleared when read |
| +E6 | | not used |

In a contest each player's state ($D1-$D8, $064A-$0906, $7E5972-$7E5A11) is kept at $7E5000 and $7E5365, and saving writes the file twice.
Percent: 1 for each level cleared, 1 for each level whose bonus rooms are all done, 13 more for seven stages, and four bits of $08FB.

## Bugs of the original
- read_stage counts ST_ENTRANCE on to the last entrance, whatever was taken.
- load_tiles copies one word too many for blocks that are not packed.
- set_kong_box ($BCFAF5) tests the box against whatever is in A: `bit $09A7` without a load.
- $BCFD40: with a second box of its own, an object is tested against the animal's left and right but the Kong's top and bottom.
- Command 82 of the scripts leaves X wrong for the fields behind it.
- $BBB45C loses the number of the margins: an entry is always sorted with the height $140.
- When no palette is free, the first one gets one more user than it has ($BB8A96). That a script called by command 83 failed is not noticed.
- A group's member that is not there yet has state 0: its "object" is then address 0, and low memory is read as its fields.
- find_object_in_region also looks at the block before the first object ($0D84).

Traps for changed copies: $BBBE01 compares the word $C0FFFC (reset vector) and spoils the exit taken ($059D); kind E above.

## Never used
Code that nothing calls: $BB8314, $BB8396, $BB864A, $BB8696, $BB888C, $BB8976, $BB8AC9, $BB8CD1, $BB937A, $BB947F, $BBB087, $BBB0B7, $BBB702, $BBBDB1, $BBC0A0, $BBC0B3, $BCFAC2, $BCFEB8, $BCFED0.
Unpacking straight to VRAM ($BB8E4D, if $32 is positive). Kinds B, C and F of things. Command 82.

## Tables of addresses that the disassembly does not tie to their jump
The code they lead to is decoded (through cfg/entries.d or as one table of 64 at $BBB9AC), and it is C, inside the routine that jumps; it has no entry of its own.

| jump | table | entries | what |
|---|---|---|---|
| $BB8E0F (`pei ($4E)`, `rts`) | $BB8001 | 16, 4 bytes apart, each a `jmp` | the unpacker's commands, by the high nibble of a byte |
| $BB8E1C, $BB8E29 (`pei ($4A)`, `rts`) | $BB8040 | 16, 4 bytes apart | the same when a command begins in the middle of a byte |
| $BBB684 `jsr ($B9AC,x)` | $BBB9AC | 16 | may a thing of this kind come |
| $BBBB72, $BBBB84, $BBBBA7, $BBBBDD, $BBBCE6 `jsr ($B9CC,x)` | $BBB9CC | 16 | is it out of view |
| $BBBC26, $BBBC6F, $BBBD13 `jsr ($B9EC,x)` | $BBB9EC | 16 | |
| $BBB665 `jmp ($BA0C,x)`, $BBB6F4 `jsr ($BA0C,x)` | $BBBA0C | 16 | make a thing of this kind |
| $BB935D `jsr ($95BC,x)` | $BB95BC | 27 | effect of a stage |
| $BBC18A `jmp ($0002,x)` | lists $BBC1A7-$BBC30A | 89 pairs (wait, step), 20 different steps | steps of scenes; 13 list addresses at $BBC18D |

All with 16-bit A, X and Y. `jsr (table,x)` and `jmp (table,x)` read the table in the bank of the code: these are in $BB.

## Leaving a level, in C since the third round (c/level_leave.c, 2026-12-24)
None of these returns; they end in a mode (`leave_to`, docs/kernel.md "Routines that leave"). $08C8 is the stage wanted next (LevelNumber gets it), $06CF/$06D1 tell the map what happened.

| address | name | what |
|---|---|---|
| $BBBDC4 | leave_by_pause | Select in the pause on a level that is done, or the pause's code: new ways forgotten, the kept bananas taken over, $06CF = 3, $06D1 = $0A, WayFlags bit 6, no walking on the map, no animal, back to MapLevel, the map |
| $BBBE01 | level_is_left | a Kong went through an exit (ExitTaken 0-7) or lost a life ($FFFF). First the trap for changed copies (below). The stage's description is read again. Life lost: $08C6 bit 15, back to MapLevel; with no lives left mode $FA7C (game over; called with `jsl`, which never comes back), otherwise $06D1 bit 1, the next player, the map. Exit: by the kind of the stage left ($0515 & 7): 1 a bonus room (bananas taken over, the animal chosen, then as 2), 2 a room: back to ReturnLevel/ReturnEntrance with $08C2 bit 7; 3 the last fight: `open_ways`, then what $06D9/$06DB name on the island's map (map 0); others: by the exit |
| ($BBBEF8) | leave_by_exit | the exit is checked, the stage behind it read into the second description ($0553). Its kind: 1 or 2: `exit_to_room` ($BBBF81): marks kept, the way back remembered, and a bonus room with a text ($056B) first shows it (`leave_to($BBBFB9)`: frame routine $8CC9, talk frame $B1B9, $0650 = who), otherwise mode $87E1 (load); 6: mode $87E1 at once (not seen behind any exit); 0, 3, 4, 5: `exit_to_map` ($BBBF30): things and half-way marks cleared, a new level opens its way (`add_new_way`, `open_ways`, $06CF = Kong + 2), next player, the map |
| $BBBEA0 | after_game_over | contest: the other player goes on if they have lives (their saved state read back), the map; otherwise `leave_to($8085E4)`: the game starts again |

The trap ($BBBE01): the word at $C0FFFC, the reset vector in the ROM's header, minus $1248 must be $71AF (the vector is $83F7). If not, ExitTaken becomes the word at $BBBE43 ($FFFF, the operand of a `cmp`), so every exit throws
the Kongs back to the map as if a life were lost. The pointer is put together from $CB - $0B and $2139 + $DEC3, so that no $C0FFFC stands in the code.
New leaving place: $BBBFB9. Assumptions (`ASSUME`, invented values only): the level's number is below 206 (the table of stages), ExitTaken is $FFFF or below $0D00 (as `check_exit`: beyond that the word looked up lies outside the memory).
A fault of my first version that the invented values found: the exit's word was read without the 16-bit wrap of the address (ExitTaken $FFFE reads $0539, not $010539).

Checked how: the same run as in docs/title.md, third round (`tools/ccheck.py title_screen,level_leave,kernel_modes,kernel_pads --levels spread --seeds 4 --replays ...`, 2026-12-24: 16 PASS, 2 FORCED, 1 WEAK, 0 FAIL of 19 routines, 264517 comparisons):
level_is_left 28 calls, 28 compared, 6248 with invented values (205 impossible), 0 differences; leave_by_pause and after_game_over without a difference. `tools/ccov.py show`: 5 of 109 lines never run, all of them kind 6 behind an exit
($BBBFC8), read against the listing instead. `tools/playcheck.py --seeds 34`, all C: 14 of 14 plays identical. Planted fault (a bonus room behind an exit treated like a level): FAIL, 84 differences.
`tools/results.py level_leave` prints "leave_by_pause: read: Z (after $80D462 and 27 more)": that is the Z of `read_pads` ($808988), which jumps here and does not come back in that case; the tool follows the jump as if it returned.

## Still in the original's code
Until the third round: $BBBDC4, $BBBE01, $BBBE28 with $BBBEF8, $BBBF30, $BBBF81, $BBBFC8, $BBBFDD, $BBC019, $BBC053, $BBC056, and $BBBEA0, which do not return (they end in `jml` to another mode). They are C now: see "Leaving a level".

## Checked by
2026-12-24:
- `tools/ccheck.py loader -v --levels all`: 145 runs, 206 routines, 1 FAIL ($BBC174, the side a Kong looks to when it is told to look at something more than 32767 pixels away: only with invented
  values). Repaired, and `ccheck.py loader_scene -v --levels all` repeated: 3 PASS, 0 FAIL, 145 runs, 20030 comparisons.
- After the forgotten results had been named (`tools/results.py loader`: 0 of 206), `tools/ccheck.py loader` on the short list of levels: 47 PASS, 140 FORCED, 1 WEAK, 0 FAIL, 18 NODATA of 206 routines; 14 runs,
  0 broken; 309702 comparisons. The run over all levels above is from before that.
- `tools/playcheck.py --only loader --seeds 1-3`: 36 of 40 plays identical, 14900 fingerprints. No fingerprint differs. The other 4 (levels 27 and 170, seeds 2 and 3) are reported as "never got into a level":
  the play is in the level for about 100 to 120 frames and then in level 0, and the tool asks for 200. The original's code alone (NATIVE=0) does the same. Why it leaves the level is open.
- That tool found what `results.py` could not see: $BBBD6B has to keep C. $BEBE6D calls the contact test with `phk`, `pea`, `jml [$09F9]`, gets C from it, calls $BBBD6B and hands C on (level 21, seeds 2 and 3).
- `tools/lua/unpack_probe.lua` in Mesen2 on 9 levels, then `tools/unpack.py --check`: 57 different blocks compared, 0 differ.
- `tools/lua/save_probe.lua` in Mesen2 (the original saves, by a stub in RAM): 9 saves (3 files, 3 modes), 18 tests of good and spoiled files, 2814 comparisons, 0 wrong. SPOIL=16 makes it fail.
- One constant spoiled in each of the eight files: `ccheck.py` reports FAIL in each.

Most routines of loading are FORCED or NODATA by themselves: they are called from inside $BB9210, which is compared as a whole in every level.
Not reached by any comparison: the animal against an object with a second box ($BCFD08-$BCFD53, so the fault named above is only read); coming back from a bonus room ($BB928F); a file that is good, in the C
($BBC560-$BBC576; in the original the probe has seen it); no free object ($BB82A9).
$BBB8BD (two slots) is only compared inside $BBB5C4.

## Open
- What the entries at $7E3200 and $7E2A00 are; the 48 bytes $08D2-$0901 (39 of them are cleared for a new game, $B48045).
- $19CA: $80BF08 adds it to the camera for the length of an HDMA table's first part; what the numbers at $7E8F28 are, from which it is made. $0AE8. The 3 bytes at +38 of a stage.
- Kinds 4 and 5 of stages. The names of the Kongs' states in scenes are guesses.
