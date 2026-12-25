# Logos, title, menus, second ending: $8090DA-$80B6BF; the cast: $80F3FB-$80FB9E
C: c/title.c (pads, tiles, random numbers, zoom, the title's picture), c/title_menu.c (saved games, names of songs), c/title_ending.c (things of the second ending),
c/title_credits.c (the cast's set-up and names), c/title_cast.c (those who walk past).
Seven screens before and beside the play, and the cast at the end. The staff roll behind the cast is in bank $BA (docs/anim.md), the first ending at $B5D4A7 (docs/map.md).

## The screens
Each has a set-up that ends with `lda #frame; jmp $80B0EE`, and a frame routine that the NMI jumps to through `$20`. Neither ever returns: a frame sets the stack to $01FF, works, and spins in `wai, bra`.
So they are not C; what they call is.

| screen | set-up | frame | waits at | goes on to |
|---|---|---|---|---|
| logos of Rare and Nintendo | $8090DA | $8093B8 | $8097C7 | copyright; the title when cut short |
| copyright line | $80B5FA | $80B681 | $80B6BE | title ($8085EF), after about 140 frames |
| title | $80B3D7 | $80B461 | $80B54A | button: saved games; $960 frames without one: demonstration ($86F6) |
| saved games | $80A5F1 | $80A86C | $80AB78 | file with a game: $808F04 loads it; empty file: choice of players; when saving: $8090BB back to the Kong Kollege |
| choice of players | $8097CD | $8099C3 | $809C96 | $808EEA, a new game |
| second ending | $809F85 | $80A2CF | $80A49E | $8085E4, the logos again |

$80B0EE is the kernel's WaitForFrame with $4200 = $B1: the timer IRQ is on, too (docs/TRAPS.md, first entry).
Pads: $80B061, not the kernel's ReadPads: nothing is kept about buttons let go. In a game of two both pads work in the menus.
A fade out: Brightness and FadeStep are set as one word ($820F: from 15 down, a step every 2 frames), and the screen is over when the word is $8201. While Brightness is a negative word, input is ignored.

## Logos ($8093B8), by FrameCounter
| frame | what |
|---|---|
| 0-$71 | the lines of Rare's logo are drawn: a wave through the colours $20-$8F and $90-$FF (white, light blue, then green). The picture itself stands still |
| $78-$A0 | gold: RareColors ($80B377) times (frame - $78) / 8, at most 5, above 3 mirrored: too bright first, then back to 1. The picture chip multiplies |
| $98-$D7 | a second wave wipes the lines out, 4 colours a frame |
| $E0 | layer 1 becomes mode 7. The mode is changed inside the picture by HDMA (channels 2-4: $2105, $2131, $212D) |
| $E0-$10E | the logo gets smaller and goes to the lower right corner, the centre of the matrix. In each frame 3/4 of n is added to the scale; n goes from 0 to 31 and back to 17 |
| $110, $111, $112 | Nintendo's tiles go to VRAM, $1440, $1440 and $500 bytes. From $112 on mode 1 above, mode 7 below |
| $118-$14F | the small logo flashes once more |
| $118-$17F | Nintendo's logo: NintendoColors ($80B317) times a brightness that goes up to 3, back to 1, and so on |
| $121-$17B | a star: 9 frames long, its colours are StarColors ($80B12E) times a triangle; place by chance in one of four stretches of the logo |
| $1A0 | fade out |

A button (B, Y, Start, A, X) ends them, but only when LogosSeen ($090F) is set: $8085EF does that, so the logos must have been seen once. LogosSeen lies just below what ClearAllMemory clears.
The matrix has an angle ($84), and there is code for it with a table of sines. Nobody sets it: the logo does not turn, and the way through $80B1F7-$80B207 (cosine below 1) was never seen in play.

## Title
Picture $80B560. Four sparkles are objects of type 1 at KONG1 and behind it: pictures $0100-$011C, a new one every 4 frames, then another place by chance (x $50-$9E, y $90-$BE). They start at $00, $08, $10 and $18.
B, Y, Start and A leave it, also when held, X and Select do not. TitleLeft ($099B) says which way.

## Saved games
SaveFile ($0611) is the line under the cursor. Files 0-2; below them 3 copy, 5 erase; 6 stereo, 4 language. Where a direction leads is in 4 tables of 7 bytes, $80AC20 up, $80AC27 down, $80AC2E left, $80AC35 right.
What is not chosen is dark. That is a window, by HDMA to $2126/$2127 (table made in $7E8012, a word for each line): $FF00 all dark, $0000 bright, $8000 and $FF80 only the left or the right half dark, for the lines with two entries.

FileMenuFlags ($0613):
| bit | meaning |
|---|---|
| $001 | the menu is there to save. The file was written before the first picture ($80A60D copies SaveBuffer to file SaveFile), nothing can be chosen, a button leaves |
| $002 | erase is chosen: the next button on a file erases it |
| $008, $010 | copy is chosen; the source is known (CopySource $0615) |
| $004, $020, $040 | for the next vblank: draw the erased file; wipe the copy's line out; draw it in the frame after that |
| $080, $100 | for the next vblank: draw the language's name, stereo or mono |

| action | what it does |
|---|---|
| erase $80AB7B | adds 1 to the first word of the file, its sum. The game stays in the battery memory, only the check fails. Nobody is asked first |
| copy $80ABA0 | $2A8 bytes. Onto a file with a game nothing happens, without a sound. An empty source is copied, too |
| file with a game | $2AA bytes to SaveBuffer, then $808F04 |

The layout of a file: docs/loader.md. A line shows the Kongs by TwoPlayerMode (FileHeads $ED7639), hours and minutes (at most 99:59), the counters at +5 and +6 of the player's part (Kremkoins, large coins), and percent.
A contest has two lines, one for each player. The two coins are sprites; a new one of 8 pictures every 4 frames, $80 bytes each from $FB0000 and $FB0400, two frames apart.

### Rectangles of tiles
Width, height (bytes), then words row by row: draw_tiles $80AF83 in bank $ED. $80AFBA is the same for mode 7 with bytes.
Characters of the counts: addresses at $ED783B, 0-9 digits, 10 colon, 12 blank; each is two words, one above the other. Two digits for 0-99: $B3DE2C.

## Choice of players
TwoPlayerMode ($060D) is the line: 0 one player, 1 team, 2 contest. Behind them are two hidden ones:
| line | how one gets there | what |
|---|---|---|
| 3 | on 2, down five times, each within 32 frames of the last, no other button between | songs: right or a button next, left back, 1-31, then round. $84 = song. Song $0F is played from part 3 |
| 4 | on 3, the same | codes |

The picture is higher than the screen; CameraY goes to 0, $48, $90 by 1/8 of what is left in each frame. The line chosen is bright: HDMA to $2130/$2131. The names of the songs are sprites, letters by NameLetters ($B4C4B3).
On line 4 two codes of 8 buttons are looked for, CodeNoBarrels ($809E75) and CodeLives ($809E85), words as in $4218. Each has its own counter ($3A, $3C). A new button that is not the wanted one puts it to 0; several at once count if the wanted one is among them.
A code that is complete makes a sound and the picture dark for a frame.

| Codes ($060B) | effect | read at |
|---|---|---|
| bit 0 | the barrels with the other Kong take themselves away ($B39396, $B3944D); in levels of kind 0 GameFlags bit 14 is set at the start (probably: both Kongs are there) | $BB9287 |
| bit 1 | a new game begins with 50 lives instead of 4 in the counter | $808FA3 |

Both are cleared when the choice of players is opened. Bit 0 is saved with the game, bit 1 is taken out when it is loaded ($BBC7ED).

## Second ending
After the last level of the lost world ($B491C5). It is evening; the Kongs look at the island: it blows up, light comes out of it, it sinks, a ship sails away. Five things, run by the frame routine itself, not by the object system:

| object | what | pictures | by FrameCounter |
|---|---|---|---|
| $0D84 | light | $3524-$3534, 0 = off | from $C0; 1 pixel down in 16 frames, with the island. Off when y + (0-15 by chance) reaches $58: the deeper, the more often |
| $0DE2 | island | $351C | sinks from $C0 |
| $0E40 | its top | $3520 | gone at $C0 |
| $0E9E | Dixie's hair | $3538-$3554 | a new one every 4 frames |
| $0EFC | ship | $3558-$359C | from $120 to the right, 1 pixel in 16 frames, from $400 in 32; from $3E0 smaller every 16 frames and up 1 pixel in 64; at $500 all but the hair is gone |

Explosions: type 1, pictures $16E0-$1714, one every 16 frames from $B0 to $110, by chance near the island, 14 pictures of 4 frames. Layer 2 shakes at $40-$4F, $80-$9F and $B0-$10F. From $500 on any button ends it; there is no other end.
HDMA: 1 the water's ripple ($210F, table made in $7E8012, its first entry moves by 1 line in 4 frames); 2 a window that rounds the island's lower edge off ($809F6C); 3-7 the island's colours, dark in three steps from line 108 on ($809E95-$809F6B): what is
below the horizon is not seen.

## The cast ($80F3FB-$80FA7B)
After the first ending and the list of ranks ($B4C139 saves, then `jml $8087B9`): the enemies walk past from left to right, each with its name below it (probably: 52 names, 67 lines).
$8087B9 calls the set-up $80F3FB and makes $8087C5 the mode, which is `jml $80F482`, the frame.

The list at $80F57C has 6 bytes for a line: frames until the next line (negative: the picture fades out), index of the thing's script ($FF047E; 0 = nothing), number of its name (0 = none).
Scripts $1CE and $1DA take two sprite slots; $20C and $20E are the Kongs: the second or the first becomes the active one first and gets bit 2 in +6 of his state.

| memory | meaning |
|---|---|
| $7A-$7C CastScript | where the list is read |
| $7E CastName | the name on the screen; names are a table of addresses at $80F70C, characters with a 0 behind them |
| $80 NameHeight | y of the name in the high byte: it starts at $20 (32 lines lower), comes up by 2 lines a frame, and goes down again in the last 16 frames of a line |
| $84 CastWait | frames to the next line |
| $17B8 | x of layer 2, the floor: starts at $B0 and goes down by 1 in each frame while name $1D is shown |

The frame ($80F482, not C: it waits): uploads (sprite tiles, a palette, the ghost's tiles $80C31D), the name's height, the next line when CastWait is 0, the objects, the name as sprites ($80F946: 8 x 16 pixels a
character, two sprites; the middle of the name at x = $80; blanks take room and no sprite). When the fade is over (Brightness word $8201) the staff roll begins: `$067D` = $B633, `$20` = $8CC9.

Two types of objects: $80FA11 (through $B38906) walks a pixel a frame and runs its animation; with animation $196, $230 or $19A it counts itself in HumsWasp ($19AA). $80FA40 (through $B3890A) takes its animation
from a list in bank $BA that OBJ_44 points to.

$80FA7C / $80FAC0 (not C: they wait) are probably the game over screen (from $BBBE77): song $14, the picture swings in (sine table $B3F4D8), a button or frame $480 fades out to $BBBEA0.

## Tables in ROM
Names in cfg/labels.d/title.txt. $80B12E-$80B3D6: StarColors 16 bytes, SineBytes 256 signed bytes (128 * sine, rounded down, at most 127; checked against the formula), NintendoColors 48 pairs (red = green, blue), RareColors 32 * 3; each part 0-31.

## Bugs of the original
| address | what | effect |
|---|---|---|
| $80AF29 | a leading zero of the percentage should be blank, but the word with both digits is tested | 1-9 % read "0n", only 0 has the blank. Seen in the picture with 7 % |
| $80A4BE | PlayEffect does not keep X, the ship's address is lost | at frame $340 the word at (number of the last message to the sound CPU) + 6 is counted up instead of the ship's x. Seen: $CC. No effect: the ship is 1 pixel behind |
| $80A322 | `lda $1000` where `lda #$1000` is meant (probably) | after 65536 frames the clock of the second ending goes to a chance value; not tried |
| $80A4AE | the search for a free object ends at the first block instead of the last | none: at most 9 of 25 are in use |
| $80AC0B | copies $2AA bytes, a file has $2A8 | $7E5972/3 get the next file's first word; what is loaded then overwrites them |
| $80B116 | the zero that clears a tile map is read from the routine's own code (the low byte of `lda #$0800`) | none, as long as nobody changes the size |
| $809FA2 | fills $32-$D1 with $CC before the second ending | none; a leftover of the development (probably) |
| $80FA25 | the walker reads its animation's number through X as the animation routine ($B9D100) left it; behind some script commands that is not the object ($1654 seen, with invented values, when animation $231 went on to $230) | a wasp would not hum in that one frame. Not seen in the real cast |
| $80FA23 | `lda $2A` whose value is thrown away | none |

## Never used
| address | what |
|---|---|
| $80A524 | goes through pictures up to $1714, like the explosions: an earlier way to run them. C (unused_animate), compared with invented values only |
| $80A5C3 | a thing falls with its speed ($24), 64 times the unit of the place. C (unused_fall), compared with invented values only |
| $BAB8FD | the staff roll would go on to the unused story $B490D9 if its text had the character $63 (docs/shop.md). C (go_to_unused_story) |
| $80A62B | an earlier way to save: one player's part only ($14E bytes). A `bra` before it jumps over it |
| $80959C, $8095CA | limits that the numbers never reach |
| $80A4B3 | the end of the search above |

## Checked by
2026-12-24, program build/title.
- `tools/results.py title`: 0 of 29 routines.
- `tools/ccheck.py title --levels ... -v`, all 144 levels in 4 pieces, seed 1: each piece 14 PASS, 9 FORCED, 2 WEAK, 0 FAIL, 4 NODATA of 29 routines, 0 broken. ccheck plays the opening and levels; the menus' other lines and the second ending are not in it.
- So the same comparison ran while recorded scenarios were played (replay files of tools/pclockstep.py: `ending`, `team`, `tour`, `load`, and four new ones: hidden lines with both codes; copy, erase, language, stereo; a contest that goes on; an
  empty file with two pads). 0 differences. With the routines that are only met inside others run by themselves: 26 PASS, 3 WEAK of 29, together with `read_menu_pads` from ccheck; no NODATA is left. 913 of the 916 instructions of the 28 routines
  other than `read_menu_pads` ran with some seed; the three are $80B029, $80B02C (Open) and $80A4B3 (Never used).
- WEAK: $80B209, $80B20C only compute; $80A4A1 only looks for a place.
- Whole plays with the C in place, unnamed registers spoiled: `tools/playcheck.py --only title`, seed 1: 14 of 14, seeds 2-3: 27 of 27 plays identical. The eight scenarios: identical (WRAM from $2000, video memory and battery memory every 30 frames, the rest at 3 frames).
- The four new scenarios against Mesen2 (the translated code, console timing): 4 of 4 runs identical, beam identical.
- Nine scenarios together reach all but 39 of the 3313 instructions; without one: the ways for other devices than a pad, no pad in port 1, cosine below 1, and the lines under "Never used".
- One constant was spoiled in each file: FAIL in all three.
- `move_ship` was right in 778 compared calls and wrong in the one with the sound; only a run that compared nearly all calls showed it.
- Not compared: the set-ups and frame routines of the screens (about 2350 instructions), which stay the original's.

Assumptions (`ASSUME`) that shut out invented states: rectangles lie in bank $ED ($F5 for the logo), files are 0-2, the file's address is in the battery memory, a song is 0-31, objects are one of the 25 blocks.

## Second round, 2026-12-24 (what was not C yet)
New in C: $80F3FB, $80F946, $80FA11, $80FA40, $BAB8FD, $80A524, $80A5C3. Results (`tools/ccheck.py <the 23 new routines> --levels 20 --seeds 3 --replays credits,ending,c_buy,k_all`, 2026-12-24): set_up_credits, draw_cast_name, cast_walker,
cast_walker_from_list PASS (1, 15724, 16782, 1645 real calls); go_to_unused_story, unused_animate, unused_fall FORCED (nothing calls them). Never run: $80A53F. Six faults put into these files were all noticed.
Not C, and why (PORT.md: a routine that waits for a frame, never returns, or drops its caller's return address stays the original's):
| address | what | why |
|---|---|---|
| $8090DA, $8097CD, $8099A7, $809F85, $80A5F1, $80B3D7, $80B5FA | set-ups of the screens | end with `jmp $80B0EE`: wait for the frame, never return |
| $8093B8 (with $8095B3, $80964C, $8096FB), $8099C3 (with $809ADC), $80A2CF, $80A86C (with $80AB3B, $80AB58, $80ABEE), $80B461, $80B681 | their frames | entered by the NMI, set the stack to $01FF, spin in `wai` |
| $80B0EE | waits for a frame with the timer IRQ on | waits |
| $80A62B | never used: saves one player's part, then goes on into the file menu's set-up | never returns; nothing refers to it (a `bra` jumps over it) |
| $80F482 | the cast's frame | ends with `jml $808CA2` (wait) or `jml $808C80` |
| $80FA7C, $80FAC0 | game over (probably): set-up and frame | `jmp $808C9E`, `jmp $808CA2`, `jml $BBBEA0` |
| $BAB31B | `jmp ($067D)` | a jump, not a routine |
| $BAB31E | frame of the screen before a bonus room | may leave with `jml $808C9E` (mode $87E1) |
| $BAB6F6, $BAB8F9 | frame of the staff roll; its end | `jmp ($067F)`; `jml $8085E4` |
Nothing inside them is called as a routine and is not C: every `jsr`/`jsl` target in these ranges has a NATIVE line or is one of the above (build/scratch/rest1/pieces.py).

## Third round, 2026-12-24: screens in C (c/title_screen.c)
Since `leave_to()` exists (docs/kernel.md, "Routines that leave"), a set-up and a frame routine can be C. Done so far: the copyright line and the title.

| address | name | what |
|---|---|---|
| $80B5FA | open_copyright | screen off, VRAM cleared, registers reset, mode 1 with layer 1 alone (map $7C00, tiles $0000), the letters ($F80FA6, $2000 bytes) and the text ($F80D66, $240 bytes to $7D00), palette $27CE twice (colours 0 and $70), brightness word $0200 (fade in), FrameCounter 0; then `leave_to($80B0EE)` with A = $B681 |
| $80B681 | copyright_frame | S = $01FF, scroll (0, -1), brightness to INIDISP, FrameCounter + 1, pads, fade; at frame $70 the fade out begins (FadeStep word $0082); then `leave_to($80B6B5)`: at brightness 0 the title's mode ($8085EF, c/kernel_modes.c), otherwise the wait |
| $80B3D7 | open_title | screen off, TitleLeft and Codes 0, VRAM, registers, level state and object list cleared, song 2, FrameCounter 0, the picture ($80B560), random numbers $55AA/$FF00, the first 4 of the 24 object blocks made sparkles (type 1, outside the picture, pictures $100, $108, $110, $118), sprites sent once; `leave_to($80B0EE)` with A = $B461 |
| $80B461 | title_frame | S = $01FF, sprites sent, brightness, pads, FrameCounter + 1; every fourth frame each of the 24 sparkles goes one picture on ($100-$11C), and after the eighth to a random place (x = $50 + r + r/4 with r < 64, y = $90 + r + r/2 with r < 32); sprites sorted and drawn; at full brightness B, Y, Start or A (TitleLeft + 1), or frame $960, begin the fade out with effect $0634; when the brightness word is $8401: `leave_to($80A5F1)` (saved games) if TitleLeft, otherwise mode $86F6 (demonstration); else `leave_to($80B547)`: RunFade and the wait |

A slip of the original, kept: open_copyright calls $808591 (clear VRAM, ends with `rts`) with `jsl`. It comes back because caller and routine are in the same bank; the third byte of the return address ($80) stays on the stack
until the frame routine sets S anew. In the C: `push8(0x80)` before the call.
New leaving places (pc/src/native.c): $80B0EE (WaitForMenuFrame, takes A) and $80B6B5.

Checked how: `tools/ccheck.py title_screen,level_leave,kernel_modes,kernel_pads --levels spread --seeds 4 --replays attract,start,pause,lives,contest,bonus,tt_files,team,load,ending,credits,goal107,world,tour,room120,newgame`
(2026-12-24): 16 PASS, 2 FORCED, 1 WEAK, 0 FAIL, 0 NODATA of 19 routines; 30 runs, 0 broken; 264517 comparisons. The four of this file: open_title 33 calls compared, title_frame 4338 of 7851, open_copyright 30, copyright_frame 3236 of 4260,
0 differences. `tools/ccov.py show`: after a run without buttons (6000 frames, every call compared: title_frame 2154 of 2907) 0 of 99 lines never run. `tools/playcheck.py --seeds 34`, all C: 14 of 14 plays identical, 6100 fingerprints,
1524168 calls of C. Planted fault (fade step $81 for $82 in copyright_frame): FAIL, 200 differences. `tools/results.py`: no caller known for the four (they are modes), so nothing checked there.

### Game over and the cast's frame (c/title_over.c)

| address | name | what |
|---|---|---|
| $80FA7C | open_game_over | the mode that c/level_leave.c sets when the last life is lost: screen off, VRAM and registers cleared, tiles and registers of set $1F, song $14, brightness word $0100, palette $258E (32 colours from 0), FrameCounter 0, SceneDma 1; `leave_to($808C9E)` with A = $FAC0 |
| $80FAC0 | game_over_frame | frames 0-511: layer 1 comes down from $210 and swings on two sines (table $B3F4D8, an eighth of it; across by the frame, down by twice the frame + $40). The sum for "down" is halved with `lsr` after a `cmp #$8000` that was meant for a signed halving, so a negative sum would come out positive. Frames 256-511: layer 2 goes up by the frame's low byte, the fixed colour falls from $FF to $E0. From frame 768: the fixed colour ($C0 + (frame - 768) / 4) for 31 steps. From frame 240, B, Y, Start or A, or frame 1152, start the fade out (word $820F); at brightness 0: `leave_to($BBBEA0)` (after_game_over), otherwise `leave_to($808CA2)` |
| $80F482 | cast_frame | the frame of mode $87C5 (the cast, set up by set_up_credits): sprite tiles, the next palette and the ghost tiles are sent, layer 2 scrolls ($17B8; down $C0), pads. The list ($7A, 24 bits; entries: frames to wait, script, a number for $7E): the light $80 goes up by $200 a frame while fewer than 16 frames are left and down again afterwards ($2000 at each new entry); when the wait is over the next entry is read: a negative wait ends the list (fade out, word $820F); the script makes the thing ($01CE and $01DA with two slots; $020E and $020C are the Kongs: made the active Kong first, bit 2 of their state's sixth word set). Number $1D scrolls layer 2 left. At brightness word $8201: talk frame $B633 into $067D and `leave_to($808C80)` with A = $8CC9; otherwise objects, sprites, the name ($80F946), fade, `leave_to($808CA2)` |

Checked how: `tools/ccheck.py title_over --levels 3,20 --seeds 5 --replays lives,ending,credits,contest,e2,attract,tt_contest,q_lose` (2026-12-24): 3 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 3 routines; 10 runs, 0 broken;
8570 comparisons: cast_frame 1294 of 15725 calls compared, game_over_frame 487 of 745, open_game_over 1 of 1 (its invented runs are all "impossible"). `tools/playcheck.py --seeds 35`, all C: 14 of 14 plays identical, 6100 fingerprints,
1196622 calls of C. `tools/ccov.py show`: 7 of 95 lines never run: the two Kongs of the cast's list (the replay of the credits ends before them); and in game_over_frame the fixed colour from frame 768 on shares its line with
the test before it: no replay waits that long (97 of 122 instructions run). Both read against the listing. Planted faults: light $2200 for $2000 in cast_frame: FAIL (21 differences); fixed colour $C0 for $E0 in game_over_frame: FAIL
(503 differences); a third one in the part after frame 768 was NOT noticed, as expected from the above.
cast_frame names the assumptions of send_sprite_tiles (queue within its room, pictures in ROM) on its own NATIVE line: the comparison runs what a leaving routine calls as the original's code and does not see the callee's assumptions.
Without them one invented queue entry in bank $00 sent hardware registers to VRAM, and one byte differed (V213E).

### The screen of the saved games (c/title_files.c; what it does: "Saved games" above)

| address | name | what |
|---|---|---|
| $80A5F1 | open_file_menu | screen off, VRAM, registers, level memory and sprites cleared, song $18. With FileMenuFlags not 0 the save buffer ($2A8 bytes) is written into file SaveFile. Mode 1, layers 1 and 2 and sprites, layer 2 also on the sub screen, colour window 1 ($2125 = $30, $2130/31 = $22/$41, fixed colour $E8), the window's table at $7E8012 (HDMA channel 2 to $2126/$2127: 40 lines without, four bands of 40 lines, one line), pictures $ED5E3F ($6000 bytes to VRAM $5000), $EC83A0 ($8000 to $1000), map $EC7CF0 ($800 to $7C00), five rectangles of tiles (when saving another fifth one, and no language or stereo), the files, palette $3C6E (64 colours), the coins' first pictures, brightness word $0300; `leave_to($80B0EE)` with A = $A86C |
| $80A86C | file_menu_frame | S = $01FF, sprites and HDMA on; the coins' pictures (not in a frame that draws); what the flags ask to draw; INIDISP; ($20) = $F3E6 while the frame runs; fade; the window; the arrow (not when saving, not while fading out); blinking of copy and erase; a button at full brightness (`choose`, $80AA8C); pads; FrameCounter + 1. At brightness word $8201: without flags `leave_file_menu`, with flags $8090BB (screen off, $0689 = 6, `leave_to($808C80)` with A = $8D02: back to the Kong Kollege). Otherwise `leave_to($80AB76)` with A = $A86C: the sleep at $80AB78 |
| ($80ABEE) | leave_file_menu | a file with a game: $2AA bytes to the save buffer (two more than are written), `leave_to($808F04)`; an empty one: `leave_to($8097CD)`, the choice of players |
| $808F04 | continue_game (c/kernel_modes.c) | screen off, TwoPlayerTurn and TwoPlayerMode from the buffer's bytes 4 and 5, random numbers started, the buffer read (in a contest for both players), `leave_to($B5CDFD)` with the saved map |

New leaving places (pc/src/native.c): $808F04, $8097CD. The frame's own sleep ($80AB78) already was one.

Checked how: `tools/ccheck.py title_files,kernel_modes --levels 3 --seeds 6 --replays attract,start,load,tt_files,newgame,s_kollege,team,contest,tt_contest,lives` (2026-12-24): 6 PASS, 3 FORCED, 1 WEAK, 0 FAIL, 1 NODATA
of 11 routines; 11 runs, 0 broken; 30174 comparisons: open_file_menu 12 calls compared (all 1918 invented runs "impossible"), file_menu_frame 1170 of 1560 compared, 7390 with invented values, 0 differences, 319 of 325 instructions run.
continue_game: 2 calls, 2 compared (replays load, contest, tt_contest; the tool printed its line only in the run with the planted fault, and counts it among the PASS otherwise). `tools/ccov.py show`: 6 of 168 lines never run: the stereo
line of `choose`, read against the listing. `tools/playcheck.py --seeds 36`, all C: 14 of 14 plays identical, 6100 fingerprints, 1560800 calls of C. Planted faults, all FAIL: window word $FF81 for $FF80 (121 differences), $2A8 for $2AA
bytes read (12), leaving place $8097CE for $8097CD (2), A + 1 at the frame's end (2511), TwoPlayerMode & 1 for & 3 in continue_game (11).
A fault of my own that the plays found, not the comparison: `leave_to($80AB76)` needs A (it becomes ($20)), and that place, being a sleep's last instruction, was a leaving place without registers: A was neither compared nor kept from
NATIVE_POISON, and all 13 level plays of seed 36 ran into the time limit (seed 36 presses its way out of the level into this menu; probably by the pause). Now `{0x80AB76, 1}` in LEAVE_AT. The other screens were then replayed with poisoned
registers by hand (attract, tt_files, load, lives, credits, newgame, s_kollege, start, contest: all reach their last frame; the memory's sums other than the first, which holds the stack's page, are equal where the program prints them).

### The logos (c/title_logos.c; what the frames show: "Logos" above)

| address | name | what |
|---|---|---|
| $8090DA | open_logos | one player, registers reset, VRAM cleared, FrameCounter 0, random numbers $AA55/$3765, song $11 loaded. Mode 3, layer 2 on the main and layer 1 on the sub screen; Rare's logo as mode 7 tiles ($FA4C3E: $3400 bytes written to the high bytes of VRAM from 0) with its map ($F547BC through $80AFBA), centre (261, 215), scale $100; seven pictures to VRAM ($F52FC7, $F80D10, $F50004, $F56AC9, $F55D4A, $F8063E, $D9F7C9), three kept in $7F for frames $110-$112 ($F5325B at 0 and at $500, $EB2B84 over the first); the palette buffer $7E8928 (256 colours) and $32-$4F cleared; three HDMA tables of 16 bytes at $7E8012 (BGMODE 3, CGADSUB 2, TS 1; channels 2-4); StarTime + 1; `leave_to($80B0EE)` with A = $93B8 |
| $8093B8 | logos_frame | S = $01FF; the palette buffer goes to CGRAM whole (channel 1), HDMA channels 2-4 on; from frame $E0 SetZoom ($80B15E); the steps by FrameCounter as in the table above; the star's place to BG3HOFS/BG3VOFS; pads; FrameCounter + 1; song started in frame 1. The colours are reckoned with the hardware's multiplier: a 16-bit factor into M7A, a colour part into M7B, the product's middle byte ($2135) back, at most 31. For Nintendo's blue the original stores and reads 16 bits wide (M7C gets a 0, $2136 is read, too). At the end: a button (if LogosSeen, at full brightness) or frame $1A0 sets FadeStep $82; brightness word not 0: `leave_to($8097C7)` (RunFade and the sleep); 0: before frame $1A0 the title's mode ($8085EF), otherwise the copyright line ($80B5FA) |

Two limits in the frame can never be reached and were read against the listing: blue of the star above $7C00 ($80959C), Nintendo's brightness above $0CFF ($8095CA; the time is below $68, times 32 is at most $CE0).

Checked how: `tools/ccheck.py title_logos -v --levels 3 --seeds 7 --replays attract,start,x1,x,newgame,load,tt_files` (2026-12-24): 2 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 2 routines; 8 runs, 0 broken; 11472 comparisons:
open_logos 8 calls compared (all 1376 invented runs "impossible"), logos_frame 2699 of 3568 compared, 9027 with invented values, 0 differences. `tools/ccov.py show`: 0 of 189 lines never run. `tools/playcheck.py --seeds 38`, all C: 14 of 14
plays identical, 6100 fingerprints, 1240430 calls of C. Planted faults: $401 for $400 in Nintendo's brightness: FAIL (175 differences); a picture unpacked to $502 for $500: FAIL (2). Replays attract, start, x1, newgame with
NATIVE_POISON by hand: all reach their last frame, the memory's sums beside the stack's are equal where printed.

### The choice of players (c/title_players.c; what it does: "Choice of players" above)

| address | name | what |
|---|---|---|
| $8097CD | open_player_choice | screen off, VRAM, registers, level memory, sprites cleared, Codes 0, $32-$51 cleared. Mode 1; colour window 1 from 104 to 255 with its table at $7E8012 (HDMA channel 2 to $2130/$2131: 79 lines, bands of 64, 80, 80 lines); pictures $EC83A0 ($6000 bytes to VRAM $1000), $EC4D40 ($8000 to $4000), $FC0660 ($1E00 to $0020), map $EC7CF0, the lines' texts $EC4749, $EC4AAD, $EC4C1C; palettes $3C6E (64 colours) and set $AA (4 from $80); no song chosen; brightness word $0300; goes on at $8099A7 |
| $8099A7 | player_choice_again | "down" presses 0, sprites' transfer set up, `leave_to($80B0EE)` with A = $99C3. Also entered after each song chosen on the songs' line, because starting one can take longer than a frame |
| $8099C3 | player_choice_frame | S = $01FF; layer 1 down by MenuY - 1; fade; pads; all bands dark. Not while fading out: up and down move the line (0-2); "down" five times on line 2 or 3 (within 32 frames each, no other button between) opens line 3 (songs) and 4 (codes); leaving line 3 with a song chosen plays song part $18 and goes on at $8099A7. The lines slide by an eighth of the way that is left (MenuY to 0, $48 for line 3, $90 for line 4, with a part at $17C2); the window's table begins with the band that is on top. Line 4: two codes of 8 buttons ($809E75, $809E85; places $3A, $3C) set Codes bit 0 and 1 with effect $0505 and one dark frame. The chosen band is bright ($0120). A button on lines 0-2 at full brightness: fade out, effect $0634. Line 3: the song's name; left one song back (1-$1F, round), B, Y, Start, A, X or right one on; song $0F is played as $030F; then $8099A7. At the end `leave_to($809C90)` with Z = "brightness word is $8201": the original's `bne` there goes to the new game ($808EEA) or sleeps |

$3A and $3C are scratch of other routines, too; with a value of $10 or more there the original (and the C) compare the pad with words behind the codes' table.
New leaving place (pc/src/native.c): `{0x809C90, Z}`.

Checked how: `tools/ccheck.py title_players -v --levels 3 --seeds 8 --replays newgame,team,contest,tt_music,tt_newmode,tt_contest,start,m_code,attract` (2026-12-25): 3 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 3
routines; 10 runs, 0 broken; 7665 comparisons: open_player_choice 8 calls compared, player_choice_again 36 of 45, player_choice_frame 984 of 1466 compared, 5387 with invented values, 0 differences; 247 of 305 instructions run.
`tools/ccov.py show`: 11 of 145 lines never run: leaving the songs' line with a song chosen, and a code typed to its end; both read against the listing. `tools/playcheck.py --seeds 39`, all C: 13 of 14 plays identical; the 14th
(level 190) stops at `stp` $B4B31A without the C (known). Planted faults: the slide by a 16th: FAIL (211 differences); the leaving place without Z: tools/playcheck.py level 3 seed 38: first difference at logic frame 830.
Replays newgame, team, tt_music, tt_newmode, contest with NATIVE_POISON by hand: all reach their last frame.
A fault of my own, found by the comparison's real calls: an ASSUME that a code's place is below $10 was wrong (see $3A above); removed.

### The second ending (c/title_second.c; what it shows: "Second ending" above)

| address | name | what |
|---|---|---|
| $809F85 | open_second_ending | screen off, VRAM, registers, level memory and the list of objects cleared, FrameCounter 0, $32-$D1 filled with $CC and $32-$51 cleared again, song $24, random numbers $AA55/$FFFF. Mode 1 with layer 3 in front, windows, seven HDMA channels: 1 the waves (table made at $7E8012, to BG2HOFS), 2 the window's edges ($809F6C), 3-7 colours ($809E95, $809EC0, $809EEB, $809F16, $809F41). Pictures $F99400 ($8000 bytes to VRAM $2000), $F661C1 ($4000 to $6000), maps $F9C775 (twice: $7C20 and $7C00) and $F67D1B ($7800). Five things in the first five blocks of the objects (light, two rocks, hair, ship: state 4, place, picture). Palettes $420E and $416E (32 colours each, from 0 and $80) and the word at $FD6044 less 2 (4 colours from $D0). Brightness word $0300, `leave_to($80B0EE)` with A = $A2CF |
| $80A2CF | second_ending_frame | S = $01FF; sprites and HDMA channels 1-7; the water's first line ($62 + (frame / 4 & 7)); palette $418E (4 colours from $90); sprite tiles; layer 2 up and down (the quake); fade; pads; FrameCounter + 1 (at 0 it becomes the word at $1000); light, hair, ship moved. From frame $500 a button fades out; at brightness word $8201: `leave_to($8085E4)`, the game starts again. Effects at frames $40 and $80 ($056F, $0670), $B0 and $F0 ($0515, $0619), $B2 ($0771, $0472). Quakes in frames $40-$4F, $80-$9F, $B0-$10F: layer 2 at (n & 3) - 1. Every 16 frames from $B0 to $117 a puff near the first rock (a free block: state 1, picture $16DC, random place); every fourth frame each puff's picture goes on by 4 and the puff ends at $1718. Sprites sorted and drawn, `leave_to($80A49C)` with A = $A2CF |

New leaving place (pc/src/native.c): `{0x80A49C, A}`.

Checked how: `tools/ccheck.py title_second -v --levels 3 --seeds 9 --replays e2,ending,credits,attract` (2026-12-25): 2 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 2 routines; 5 runs, 0 broken; 3039 comparisons:
open_second_ending 1 call compared (its 1077 invented runs all "impossible"), second_ending_frame 792 of 2529 compared, 2802 with invented values, 0 differences. `tools/ccov.py show`: 0 of 125 lines never run.
`tools/playcheck.py --seeds 40`, all C: 14 of 14 plays identical, 6100 fingerprints, 1245772 calls of C. Planted faults: the quake one pixel lower: FAIL (20 differences, with invented values only: that run's replay
did not reach the screen); a colour table's address + 1: FAIL (1 difference) with replays ending,credits; with replay e2 alone it was not reached and not noticed. Replays e2 and ending with NATIVE_POISON by hand reach their
last frame.

## Open
- The first ending belongs to area map.
- The way with no pad in port 1 ($80B029): the runtime always has one there. Compared only from port 2, where the code is the same.
- Bit 14 of GameFlags: both Kongs (probably), as in docs/scene.md.
