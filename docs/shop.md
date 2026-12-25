# Maps and talk screens: bank $B4 ($B48000-$B4FFFF)
C: c/shop_map.c (maps), c/shop_mapframe.c (a frame of a map, the codes), c/shop_text.c (text, numbers, coins), c/shop_talk.c (a talk screen up to its menu), c/shop_menu.c (the menu and what its lines do),
c/shop_story.c (texts without a menu, the list of ranks).
The bank holds two things: the maps with their places and roads, and the five screens where somebody talks, sells and asks. Texts are named here by what they are for, never quoted.

## Flow
| when | what |
|---|---|
| a new game | new_game $B48000: no coins, all places hidden but the first level of each of 8 maps |
| a map begins | $B480CD report_to_map (c/level_report.c): takes over what the level reported ($06CF-), counts the percentage, packs the progress, palettes, music. With the last level won it jumps to the end |
| each frame of a map | $B48368 map_frame (c/shop_mapframe.c; called by $B5D13B, $B5D334): sends signs and name, draws the signs, walks. A code ends it with a jump |
| a talk place is chosen | $B48ABB: fade out, WayFlags $0002; when it is dark `$20` = $8D02 |
| a level is chosen | $B48AEF: level number to $D3, WayFlags $0001 |
| a stage's end with a new way | $B4B208 open_new_ways (c/level_report.c): opens the place, the next one and the road between them, and walks there |

### A talk screen
`$20` holds the frame routine in bank $80; each one is a small loop round one routine here.
| `$20` | routine | what | next |
|---|---|---|---|
| $8D02 | open_talk $B48B15 | sets everything up, first text; ends the frame by itself ($808C84) | $8CF5; $8D4E after saving |
| $8CF5 | fade_in_frame $B491D7 | gets bright | $8D0E; $8D3D if Klubba was paid before |
| $8D0E | talk_frame $B4935E | the texts, one after the other; a button ends them, left or right leaves | $8D30, $8D7D |
| $8D30 | menu_comes_frame $B49886 | the menu's text is sent | AfterText ($065E) = $8D1F |
| $8D1F | menu_frame $B49978 | up, down, a button chooses | $8D70 |
| $8D70 | text_goes_frame $B4990F | the text goes | AfterText = $8D3D or $8D5F |
| $8D5F | too_dear_frame $B4AB6E | too few coins | $8D30 |
| $8D3D | do_line_frame $B49F1D | starts the chosen line | $8D4E |
| $8D4E | step_frame $B49ED7 | runs the step TalkStep ($079C) in each frame | what the step says |
| $8D7D | leave_talk_frame $B49B63 (c/level_talkleave.c) | fades out, back to the map (`$24` = $87D9, `$20` = $8608) | |

| Talker ($0689) | who | map kind | sells | paid with |
|---|---|---|---|---|
| 0 | Cranky | 4 | hints, one answer for each line; last line leaves | banana coins |
| 2 | Funky | 6 | the flight to another world; last line leaves | banana coins |
| 4 | Swanky | 8 | three quizzes of three questions; the prize flies up (lives, probably) | banana coins |
| 6 | Kong College | $0A | line 1 saves (free the first time in each world, for coins after that), then lessons | banana coins |
| 8 | Klubba | $0C | the way into the lost world; else he throws the Kongs out | Kremcoins |

Funky's kind and the first word on each talk place come from tables by Talker, the menus of Cranky, the College and Swanky from tables by world.
The first visit has a text of its own (bit in $08FB), after it one of a list by chance. Cranky says two things. In the lost world he first tells a story of 4 texts that cannot be cut short, once.

### Steps of the lines (TalkStep, bank $B4)
| line | steps |
|---|---|
| answer, lesson | $A135 |
| save | $A288 (c/level_talkleave.c) goes to the file menu $80A5F1 with $0613 = 1; coming back begins with $A2A4 |
| flight | $A313 the Kongs walk to the barrel, $A333 jump, $A371 gone; the map is the island, WayFlags $1000: one flies |
| Klubba's way | $A00D, $A02D, $A088, the same |
| quiz | $A3EE question, $A483 three answers, $A4D9 choose (it drops its caller: in C a part of step_frame, no routine of its own), $A5E7 judge, $A673 next question, prize or menu |
| leave | $A87F; Klubba refused: $AA79 |

### Texts without a menu (c/shop_story.c)
The frame $8CD9 calls $B4BE60, a `jmp ($067D)` (LastTalkFrame): first a set-up, which ends the frame by itself, then in each frame $B48E6C story_frame. That one shows TalksLeft texts
of the list TalkTexts, each 600 frames; when the last one is out the picture gets dark, and dark, `jmp ($067F)` (AfterStory) follows.
| $067D, set-up | what | $067F, what follows |
|---|---|---|
| $8DFA | Cranky after the island has sunk: the game is won (Met bit 6), both Kongs, 6 texts | $9043: the list of ranks with 4 texts, then $C139 saves and opens the cast ($8087B9) |
| $9126 | Cranky after the last level of the lost world ($6B): 2 texts while the picture shakes (BG1 3 pixels down and back every 3 frames) | $9188: the list with 2 texts, then $91C5 saves and opens the second ending ($809F85) |
| $BEEF | the list of ranks: three heads and the player's, in the order of their large coins | |
| - | on the map, with L and R held after the game was won ($B4BE63, 1 text; a button ends it); or when a rank was passed ($B4BE96, 2 texts) | $C14E back to the map, the Kongs stay |
| $90D9 | four other texts. Only $BAB8FD names it: the staff roll would go on there if its text had the character $63, and it has none. Dead | $9122, which starts the game anew ($8085E4) |

$9043 and $9188 are entered by the jump from story_frame and end that frame: they put back GameFlags and the Kong that was played ($0676, $0660), and make $BEEF the next set-up.
The list: the three heads are objects ($066A, $0668, $066C). Each stands on the next of four places (table $B4BED1) while it has more coins than the player (HeroCoins - 1), then comes the player; its
rank is $0670 (1-4). If the player is not last, the heads behind him move down one place and the third one is not shown. The numbers beside them are sprites, drawn in each frame.

## Structures
**A map** (15, addresses at $B4C25E): left, right, top, bottom of the Kongs' area for the camera (pixels, words); number of places (+$0A, word); height of the name's line (+$0C, byte); from +$0E the places (words). +8: open.
Maps: 0 the island, 1-9 worlds (4 and 9 are two halves of one, joined by the places $44-$4E and $52-$4F), 10-14 the lost world, one map for each Klubba.

**A place** (120; $B4CF4B has kind and address, 3 bytes each)
| off | meaning |
|---|---|
| +0, +2 | x, y in the map, pixels |
| +4 | sprite priority, $30 |
| +5 | bits 0-3: ways to the right, left, down, up of the pad |
| +6 | the same bits: that road is stored the other way round |
| +7 | address of the name: length (word), letters; the French name behind it |
| +9 | level |
| +$0B | for each way that exists: neighbour, road (words) |

In WRAM at $7E3200, 4 bytes: state (0 hidden, 1 open, 2 done, 3 nothing left to find), kind, address. In state 2 the kind becomes 0, in state 3 it becomes 2: other signs.
Kinds: 4-$0C the talkers, $0E level, $10 boss. Saved with 2 bits each at $7E5972.

**A road** (108; addresses at $B4E6D8): number of lines (byte), +3 priority for the Kongs (word), from +5 the points x, y, one more than lines. In WRAM at $7E2A00, 4 bytes: open, address. Saved with 1 bit at $7E5992.

**A talk place** (5, addresses at $B4CD51, 28 bytes): enum TP_... in c/shop_talk.c.
**A quiz question** (4 words): text, frames it stays, text with the answers, the right one (1-3). **A menu** (bank $BA): number of lines (word), lines with a 0 at the end; every second one can be chosen.
**A list of texts** (bank $F7): count, addresses. **Rank** (4 at $B4BED1, 8 bytes): x, y, picture, coins.
**Kong on a talk screen**: +$42 what it does (0 stands, 1 walks, 3 jumps, 5 is gone), +$44 x it goes to, +$46 speed, 1/256 pixel per frame, +$48 speed up of the jump, +$4A where it ends (y, probably).

## Memory
Names: cfg/ram.d/shop.txt. What is saved:
| address | meaning |
|---|---|
| $08CA, $08CC, $08CE | banana coins, Kremcoins (low byte), large coins + 1 (probably) |
| $08D0 | large coins of the next rank |
| $08D2 + world - 1 | Cranky's lines that were paid; worlds 10-14 are kept equal |
| $08E0, $08E7, $08F0 + world - 1 | the College's, Funky's lines; quizzes won |
| $08F9 | levels won in the lost world: 5 opens the last boss there |
| $08FA | bit n: Klubba of world n was paid |
| $08FB | bits 0-4: has met talker 0-4; $20 Cranky's story of the lost world is told; $40 the game was won |
| $0900 | the map one came from into the lost world |

$06A1, $06A3, $06A5 are three words of flags: TextFlags, WayFlags, TalkFlags in c/shop.h. $0650-$067A is scratch memory and differs from screen to screen.

## Random numbers
random_number $B4C175 takes the carry flag as the caller left it. draw_random_text() and its relatives therefore get it as an argument; where it comes from is written at each call.
A text is taken by a division; if the random number is not larger than the number of texts it is used as it is.

## Bugs of the original (all kept)
| where | what |
|---|---|
| $B49318, $B49AFE, $B49BE3 | if the random number is equal to the number of texts, the word behind the list is taken as a text's address |
| $B4AE08 | a line of more than 32 characters makes the loop that empties the rest of a line run 65000 times, over all of bank $7E. On the console the next NMI cuts the frame off after about 2000 words ($7E3E00-$7E4EC0, nothing is kept there), and the game goes on with the next frame. One text has such a line: the fourth of Cranky's 15 goodbyes (list $F7008E). It looks right: the line goes on in the next one. **Where a frame has no time limit (Enhanced), the original's code gets further and writes over the saved progress at $7E5972-$7E5A11** (seen: place bits $00FF...); the C stops at the line's end |
| $B4B0CF | the last word of the roads' bits is turned through the carry flag: 4 bits in it are left over from the word before. They belong to no road |
| $B4AA2A | does not clear the flag "text is in VRAM" as the other goodbyes do; it is clear anyway |
| $B4C113, $B4C12B | the picture of two heads in the list of ranks is read with the wrong index register (from the object itself), when one is first or second |
| $B4CF21 | the list of codes on the map (L and Select held) has only the way back to the island. Two others are complete in the bank, but not in the list: $B4B43D opens all places and roads, $B4B48D gives lives and coins |
| $B4BDE9, $B4BE0D | the slow change of a text is jumped over; its tables are still made and HDMA channels 3 and 4 set up, never switched on |
| $B4A102, $B4A124 | ask for Funky and load the same value in both cases |
| $B4B029 | a road's line of equal width and height sets its own values for the drawing, which are not used |
| $B483CB | the lava's colours of map 9 are indexed with `tax` after an 8-bit `lda`: the upper half of A still holds FadeStep ($0513). While the picture gets brighter (FadeStep 1) the 16 colours are read 256 bytes behind their tables ($FD2260 for $FD2160). The mill's colours of map 4 clear A first |
| $B49188 | puts back GameFlags and the played Kong from $0676 and $0660, as $9043 does; but $B49126 before it has not kept them there (only $B48DFA does). They get what the last talk screen left there: probably 0 and 0 |
| $B4BFB6 | the Kongs are made with X still 32 from the palette loaded before; a slip in $808D8A then sets bit 5 of the word at $0050 (c/kernel_start.c, place_kongs) |
| $B4A0A8, $B4A0B5 | the list of answers has 0 for a world where the talker is not (Cranky: map 7). There the address of the text would be taken from the direct page, the word at (line - 1) * 2. Never seen in play: he is not on that map |
| $B4A5DE and the other object loops | an object's code can look at the stack below it (seen with a field of an object at Klubba's set by a test program: 13 sprites were drawn elsewhere when the stack was two bytes shorter). So the C keeps the stack as the original has it at each `jsl $B38007` |
| $B485D8 | a code that does not fit moves on to the next one of the list without setting the count of buttons anew. The list has one code, so nothing is seen |

## Dead code
$B48609-$B48610 (8 bytes), $B485FE-$B48608 (behind the call of a code: screen off and the saved map's mode, for a code that returns; none does), $B4BDE9, $B4BE0D, $B4B591 (draws a list of sprites), $B4A840 (another goodbye), $B490D9 with $B49122, $B4B43D, $B4B48D.

## A level's report, and two ways out of the talk screens (c/level_report.c, c/level_talkleave.c; area rest1)

**$B4B208 open_new_ways** (first part of $B480CD). The level left at $06CF: +0 the place's new state, +2 bits (1 back to the island, 2 do not walk, 4 the other player goes on, 8 nothing happened),
+8 the number of ways, then four bytes a way (two level numbers). State 0 or 1: nothing opens. Otherwise, if the place shows a level ($0E01) or a boss ($1001), its state byte is set; from state 2 on:
levels $C4-$C8 count LostWorldWon (**oddity of the original:** `inc` of a word at a byte's address; a carry would go into KlubbaPaid), and with bit 0 the island's place gets the state, too.
Level $6B (K. Rool): the five places of the last fight ($B4C48C) that show a boss get the state, the progress is packed, and it **leaves** through $808C80 with `$067D` = $9126, `$20` = $8CD9.
Each way: both levels' places (table $B4C18B) are opened; in the first place's record the directions (word at +5, a bit each, four bytes each from +$0B) are searched for the one that leads to the second place:
its road is opened, MapPlaceNext is the place, the bit $80 behind the found one sets TextFlags bit 2. More than one way: the Kongs do not walk.
**Bug of the original:** if none of four directions leads there, it runs into `stp` at $B4B31A (docs/TRAPS.md; levels 6, 30, 190, 191 with random buttons). The C leaves at that very instruction
(leaving place `{$B4B31A}` in pc/src/native.c), so the program stops as the original does.
The reads `lda $C18B,x`, `lda $0005,x` have a 16-bit index that nothing bounds: past $FFFF they go on in bank $B5; the C does the same.

**$B480CD report_to_map**: roads and places unpacked, open_new_ways, the percentage; with LostWorldWon = 5 and MapState bits 2, 3 clear the way to the last fight opens on all five maps of the lost world
(places $61, $65, $69, $6D, $71, roads at $2B64 + 12 n; `$07B0` = $1E); new ways cleared, progress packed; with enough hero coins the next rank is beaten, and after the ending (Met bit 6) the list of ranks is shown
instead of the map ($B4BE96; returns at once). Island: rooms of the worlds counted. Lost world: HDMA channel 2 (table at $7E8012: layers change at line $40). Song 8 with WayFlags bit 12, else $1C in the lost world or 1,
unless it (or $13) plays already. 64 bytes from $FC14A0 to VRAM $0200, palettes ($34 or the player's, $AB, the player's; on a world's map $AD, $AE, $A5, $A6), `$069F` = 10, roads and places unpacked again,
enter_map; in the lost world one sign for each level won there (at most 5, objects from the list $B4CE1F). Talk state cleared, TextFlags = (old & $022C) | $80, WayFlags &= $1060, the place's name.

**$B49B63 leave_talk_frame** (frame `$20` = $8D7D): sprite tiles, palette, the picture moves; when it is dark: new ways cleared, the Kongs do not walk, FileMenuFlags bit 0 off, `$24` = $87D9 through $808C80.
Otherwise fade, sprites to OAM, brightness, price, objects, the talk's sprites.

**$B4A288 go_to_file_menu** (a step of the menu): fade; when it is dark: screen off, save buffer written, FileMenuFlags = 1, to $80A5F1.

Checked how (2026-12-25): `tools/ccheck.py level_report -v --levels 3 --seeds 12 --replays world,tour,load,ending,contest,w_0,w_1,w_2,w_3,w_4,w_5,w_6,w_7,w_9,w_10,kl_0,kl_4,f_fly,k_all,lives,team,goal97,goal107,boss`:
2 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 2 routines; 25 runs, 0 broken; 8445 comparisons (report_to_map 70 of 75 calls compared, 6284 with invented values, 195 of 245 instructions; open_new_ways 5 calls, 5348 with
invented values, 174 of 178 instructions). **Not run by any comparison** and read against the listing: the opening of the last fight ($80FA-$8144), the ranks after the ending ($8163), the lost world's signs ($82F5-$832D),
and the `stp` itself. `tools/playcheck.py --seeds 44`: 13 of 14 plays identical, 1244519 calls of C; the other one, level 190, stops at `stp` $B4B31A without the C, too.
`tools/pclockstep.py --scenario world,tour,level:3 --seeds 3 --frames 2400`: 3 of 3 runs identical. Replays world, contest, w_10, tour, goal97, goal107 with NATIVE_POISON by hand reach their last frame.
Planted faults, in copies: the road's word, the wrong place in the search: FAIL; WayFlags bit 5 dropped: not noticed with replays world,tour, FAIL with kl_0,w_3,kl_4. `tools/results.py level_report`: 0 of 2.
`tools/ccheck.py level_talkleave -v --replays tour,s_cranky,s_funky,s_kollege,s_swanky,s_klubba,c_bye3,c_left,k_all`: 2 PASS, 0 FAIL of 2 routines; 9 runs, 0 broken; 6575 comparisons; 52 of 52 instructions
(leave_talk_frame 160 of 208 calls compared, go_to_file_menu 49 of 60). `tools/playcheck.py --seeds 46`: 13 of 14 plays identical, 1374412 calls of C (level 190 as above). Planted faults: 2 of 2 FAIL.
`tools/results.py level_talkleave`: 0 of 2. Parity: scenario tour (it saves and comes back to the map), seed 3: 5095 logic frames identical.

## A frame of a map (c/shop_mapframe.c)
**$B48368 map_frame**, in this order:
1. Colours that move: map 4, every eighth frame: 3 colours from $FD1C2A turn through CGRAM $5D-$5F (counter `$84`). Map 9: 2 + 2 + 4 colours from $FD2160 through $78-$7F, the first two groups every eighth frame, the last every fourth. Not while the picture gets darker.
2. With TextFlags bit 4 (every fourth frame, counter $0697): the next of 16 pictures of the signs, $400 bytes from $FC14E0 + n * $400 ($0699) to VRAM 0; on a world's map also $40 bytes from bank $FA ($443E + n * $80) to VRAM $0800, and the next $40 to $0900.
3. A name that was made ($0681 not 0): its tiles from $7E3E00 to VRAM $02B0, 32 bytes for each of its sprites ($0682).
4. BG1's scroll from CameraX, CameraY, which then take NextMapX, NextMapY; brightness.
5. If the Kongs are on their way to another map (WayFlags bit 5): only the fade, and the name if one is being made. Otherwise:
6. Sprites cleared; every 10 frames the arrows go on or off (TextFlags bit 5).
7. **The codes.** While Select and L are held and one other button is held alone, each button newly pressed is kept (from $06CF on, two bytes each; $065E counts them) and all are compared with each code of the list at $B4CF21
   (addresses, 0 ends it; a code is its routine's address and the buttons, 0 at the end). A complete code is run with `jsr ($065A)` and does not come back. A button that fits no code, the 21st button, or letting go of Select or L begins anew.
   The list has one code: right, left, up, down, twice: $B4B4B3, back to the island's first place. $B4B43D (all places and roads open: the bits at $7E5972 and $7E5992 are filled) and $B4B48D (50 lives, 99 banana coins)
   are complete routines that no list names. All three end with the mode of the saved map ($87D9) through $808C80.
8. The signs of the map's places (list in the map's record from +$0E, number at +$0A), each by its kind if the place is not hidden, and the arrows round the Kongs' place if they are on. Not while the map shows something by itself
   (ShowIsland, $07B0, MapState bits 0 and 2, TalkFlags bit 13).
9. The Kongs: the first one at the walk's place + 9, 9; the place goes into a ring of 11 ($0733-$075E), and the second Kong gets the place of 10 frames ago. Both are mirrored while the walk goes to the left.
10. Standing (RoadPoint 0, fully bright, no leave chosen): L and R after the game was won ask for the list of ranks ($B4BE63). A button (B, Y, Start, A, X) chooses the place ($B48A46): on the island the world (WayFlags bit 0);
    on the lost world's five ways out ($5E, $62, $66, $6A, $6E) the way back to the map one came from, at places $72-$76 (bit 5); a talker's place (kinds 4-$0C) the talk (bit 1, Talker = kind - 4); else the level (+9 of the place's record to `$D3`, bit 0).
    The picture gets dark each time. A direction of the pad for which the place has a way (+5 of its record, bits 0-3: right, left, down, up) whose road is open starts the walk: MapPlace is the neighbour at once, the Kongs' priority comes from +3 of the road,
    and a road that is stored the other way round (+6) is walked from its last point.
11. Walking: WalkSpeed pixels in a frame along the line, as a line is drawn; after each pixel look_for_end_of_line.
12. The camera follows; standing, the name's sprites are copied from $7E3A00 to the front of the sprite buffer. With WayFlags bit 1 the fade runs, and dark, `$20` = $8D02 (open_talk).
13. The name is made on (5 letters a frame). Counters: $0697 (signs), $0683 (contest: frames until it gets dark for the other player), $07B0 (frames until the last fight is shown as open: MapState bits 2 and 3).

Assumptions on the NATIVE line (the comparison also runs the frame at moments of other screens): MapNumber below 15, `$CD` = $B4, the Kongs are objects, $065E even and at most 40, the name has at least one sprite.
Without one the original sends 65536 bytes to VRAM and copies as many over the sprites.

Checked how (2026-12-25): `tools/ccheck.py shop_mapframe --replays m_code,m_rank,m_rank2,world,tour,w_4,w_9,w_10,w_0,kl_0,kl_4,contest,f_fly --fuzz 30`:
2 PASS, 2 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 4 routines; 13 runs, 0 broken; 76530 comparisons; 838 of 843 instructions run. map_frame: 13940 calls, 5929 compared; not run: $B485FE-$B48605 (behind the code's call),
$B48A92, $B48A95. code_back_to_island: 1 real call (m_code). **code_open_all and code_lives_and_coins were never seen running: no list names them; compared only with invented states (FORCED).**
`tools/results.py shop_mapframe`: 0 of 4. Faults planted in copies: 7 of 8 noticed (one only with other replays: tour, w_1-w_6). Not noticed: the `stz` of IslandPlace left out of code_back_to_island: the word is 0 wherever
it was compared, and invented values only reach memory the original reads. That line is read against the listing ($B4B4C0).

## Set-ups and frames that end by themselves (c/shop_talk.c, c/shop_story.c, c/shop_menu.c)
**$B48B15 open_talk**: objects forgotten, the screen (set_up_talk), then either the first text, the Kongs at the door and walking in, the talker's objects (Funky: the unseen object his picture hangs on; Klubba: script $286A), the coin's sign,
`$20` = $8CF5; or, coming back from saving (FileMenuFlags bit 0): the Kongs where they stood, the menu, TalkStep = $A2A4, `$20` = $8D4E. Ends at $808C84.
**$B49ED7 step_frame**: sprite tiles, palette, the picture's movement, sprites sent, the step, the frame drawn. The step $A4D9 (the quiz's answer is chosen) draws by itself and returns to the frame's caller; $A288 can leave for the file menu.
TalkStep has one of 16 values in the whole bank: $A00D, $A02D, $A088, $A135, $A288, $A2A4, $A313, $A333, $A371, $A3EE, $A483, $A4D9, $A5E7, $A673, $A87F, $AA79.
**$B49E48** (the menu fades after paying) is entered by `jmp ($067A)` from the menu's frame and ends it; it has a NATIVE line of its own now, with the frame's end.
The story's routines: "Texts without a menu" above.

**The stack under the object loop.** Each frame has its own copy of the frame's end (sprites cleared, the price, `jsl $B38007`, sorted or not, the talk's sprites): at $B48FDD, $B4925E, $B49453, $B49482,
$B49906, $B49965, $B49AF4, $B4A5DE, $B4AC5D, and the routine $B4A815 (`jsl` at $B4A824; called from $B49EED and $B49F5D). In C it is one function, draw_talk_frame(sorted, at), and run_objects(at):
`at` is the original's `jsl`, whose return address goes on the stack, with what the original has pushed before it: the data bank kept by $B49886 and $B4990F (`phb`), the `phk` at $B49481, the return address
of a step ($B49EEA) and of $B4A815's caller.

Checked how (2026-12-25): all of the shop's C and the map's frames together, 49 replays (the 43 of cfg/scenarios.json for these screens and six with values put in by a test program:
r_rank1, r_rank3: other numbers of large coins, so that the player's rank is 1 and 3; r_unused, r_unused_f: LastTalkFrame = $90D9; r_ending_f: the second ending with $0617 = 1; r_kl4p: the object's field of "Bugs"):
`tools/ccheck.py shop,level_talkleave,level_report,level_mapframes,level_mapopen -v --replays ...`: 105 PASS, 50 FORCED, 6 WEAK, 0 FAIL, 8 NODATA of 169 routines; 49 runs, 0 broken; 1421902 comparisons;
6927 of 7015 instructions run. Real calls compared: open_talk 40, step_frame 7191, fade_menu 350, story_frame 3165, last_talk_frame 4386, open_ranks 12 (192 of 192 instructions), cranky_after_island 1 (credits),
cranky_after_last_level 2, ranks_after_ending 1, ranks_after_last_level 1, save_after_ending 1, save_after_last_level 2, ranks_to_map 9. **unused_story and after_unused_story: 2 calls each, only in the replays where a
test program has put $90D9 into LastTalkFrame; never seen running in the game.** NODATA: set_up_talk and four more that play a song or unpack (an invented call does not return), use_text_bank, use_menu_bank, paid_to_klubba.
Faults planted in copies: shop_story 5 of 5 (one only with the replay credits), shop_talk 3 of 3, shop_menu (step_frame, fade_menu) 5 of 5.
The first two runs of this list found five faults under invented values, all repaired: the answer's list of map 7 ("Bugs"), a menu of 0 bytes (65536 are sent: ASSUME), a call put off left over from before the
object loop (ASSUME: $09FC is 0 between two loops), a name of 0 letters and a map above 14 in the frames of c/level_mapframes.c (ASSUME, as in map_frame), and the stack under the object loop (above).

## Still in the original's code
| routine | why |
|---|---|
| (none of its own: $B4B591 is C now, see below) | |
| $B485FE-$B48608 (3 instructions) | behind the call of a code, which never returns |

$B4B591 (`draw_sprite_list`, c/shop_map.c; 74 instructions): a list of small sprites with one look, drawn where they are in the map's picture. Nothing calls it and no list for it was found: **never seen running**.
Since `make disasm` of 2026-12-25 decodes its `rts` it can be compared, on invented states only: `tools/ccheck.py shop_map -v --replays tour,w_3,world,kl_0 --fuzz 30`: 20 PASS, 8 FORCED, 0 WEAK, 0 FAIL,
2 NODATA of 30 routines; 100320 comparisons; draw_sprite_list: 629 invented calls, 497 impossible (a list of 0 sprites, or more than the buffer has room for), 132 compared, 0 differences, 74 of 74 instructions.
Two faults planted in copies (the edge of 7 pixels, the look's place in the list): both noticed.

$B4A4D9 is C, but only as a part of step_frame: `tools/gaps.py` and gaps3 count its 98 instructions as missing, because they do not follow `jsr ($0000,x)` at $B49EEA.

## Checked by
2026-12-24, 136 routines:
- `tools/ccheck.py shop -v --levels all`, in four pieces of 36 runs: 0 FAIL in each. Levels meet only the maps: 21 routines are PASS there, the others FORCED or NODATA.
- The talk screens need scenarios (c_ Cranky, f_ Funky, q_ quiz, k_ College, kl_ Klubba, w_ maps, m_ codes and ranks). A copy of `ccheck.py` that plays replays instead of levels, 29 replays:
  96 PASS, 31 FORCED, 5 WEAK, 0 FAIL, 4 NODATA of 136 routines; 482053 comparisons; 4347 of 4404 instructions run.
- A routine called from a checked one is not counted by itself. Further passes with only the inner ones: with them 127 are PASS at least once, 5 WEAK (they only return something), 4 FORCED: $B49BDC, $B4B62D, and $B4A840 with $B4A97C (dead).
- The original's code in the program against Mesen2 in each of these scenarios: all memory and the beam position identical.
- Whole replays with the C in place and unnamed registers spoiled, against replays without: fingerprints of every logic frame equal in all but c_bye3, which meets the long line ("Bugs", $B4AE08). In ccheck the same text would be a FAIL (ASSUME in draw_text()).
- `tools/playcheck.py --only shop`: 14 of 14 plays identical, 6100 fingerprints, 1272 calls of C. `tools/results.py shop`: 0 of 136.
- One constant spoiled in each of the four files: FAIL in each.

What the ASSUMEs leave out is written at each of them. The one with weight: invented object types. An object of type $F8 leaves the data bank at $F9, and the original then sorts the sprites by bytes of the ROM; the objects of these screens leave $B8.

## Open
- 25 of the 4404 instructions were not run in any comparison: $B490B2-$B490C2 (draw_story_text), $B4B17C-$B4B18A (pack_progress), $B4AE6C, $B4AE6F (beat_next_rank), and one or two each in $B4935E,
  $B4A135, $B4A3EE, $B4A483, $B4A5E7, $B4A673, $B4AA79, $B4AB6E.
- What is marked "probably" above. Whether the credits follow $B4C139 has not been seen in a scenario.
- 2026-12-25, `make_name_of_place` $B4B8C6: failed with invented values when all areas were compared at once (`tools/ccheck.py make_name_of_place --levels 10,3 --seeds 1-2 --fuzz 400 --force 0`: 1 of 8000 invented calls, 14504 differences). An invented record of the place gave a name pointer below $8000, which `make_name` $B4B8E0 excludes for its X and this entry did not. Now it has the same `ASSUME`; the same command: 0 differences, 60 more calls counted as impossible. Real calls keep to it: `tools/ccheck.py shop --replays all --samples 100`: make_name_of_place 548 calls, 454 compared, 0 differences.
- The same run (68 replays, 1326255 comparisons, 100 PASS, 28 FORCED, 5 WEAK, 1 FAIL, 5 NODATA of 139) has a FAIL that is open: `answer_of_cranky` $B4A0A8 (c/shop_menu.c), 3 differences in 13280 invented calls (replay f_dear; the original writes text to $7E4600..., the C only a byte $E8 at $4600), its one real call equal. Not looked at.
