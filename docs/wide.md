# Wide view
Asked for by the user (docs/DECISIONS.md 6): more of the level at the left and right. **The game's logic stays as it is: with the wide view on, the whole machine is equal, frame by frame, to the same play without it.**
Setting `wide_view` (menu: Video), `4:3` or `16:9`, normally 4:3; `--parity` never has it. The picture is 342 pixels wide with pixels of the TV's shape (43 more on each side) and 398 with square pixels (71).
State on 2026-12-25: built and checked without a display; **not in the tree yet**: it is a patch for the lead (build/scratch/wide/wide_tree.patch, not in git). Never seen on a real display by anybody.

Files: `pc/src/video_wide.h` (what others call), `video_wide.c` (frames, where the view lies, the lines, the lantern's light, counters), `video_wide_map.c` (the level's map, layers that need help),
`video_wide_things.c` (sprites), `video_pixel.h` (small parts shared with `video_beam.c`), `main_wide.c` (tests in the headless program), `tools/check_wide.py`.
Camera, map and list addresses: docs/level.md, docs/map.md, docs/loader.md, docs/scene.md.

## How it works
- **Nothing is written to the console's memory and the game asks for nothing here.** The wide view reads work RAM, VRAM, CGRAM, OAM, the registers and the ROM (or the asset files) and draws.
- **Which memory belongs to a picture.** The game computes a frame while the picture of the one before is drawn. When a frame's logic is over (`wide_logic_done()`), the work RAM is copied; the picture that is drawn
  after the next vblank is made from that copy, never from work RAM as it is while the beam runs.
- **The middle is the console's picture.** `video_beam.c` draws its 256 pixels as before; after each line `wide_line()` adds the pixels from the view's left edge to -1 and from 256 to its right edge, with the registers
  as they were for that line (so per-line scrolling, colour maths, brightness and fades go on by themselves). The sprite limit of a line holds for the console's pixels only.
- **Scenery.** The game sends a column of the level to VRAM only when it comes into the picture, so beside the picture VRAM is old. The level layer is taken from the unpacked map in work RAM and the blocks, the ship's back
  from its map in ROM. Backdrops whose map repeats go on by themselves. Three kinds need help: columns of hot air (their map is 256 wide; they are placed from the level's list), the room in perspective behind hold and castle
  (folded by the room's own period: planes 178 - 0.863 * line, wall 96 in the hold and 320 in the castle), and the lantern's light: a cone of which the console knows only the part inside its picture; its edges are made
  longer with their slope (read from the HDMA table).
- **Where the view stops.** The camera is kept in rooms (docs/map.md). The view shows the camera's room and rooms beside it that share 56 lines or more with the picture, and stops at their edges: the console's picture
  then does not stand in the middle of the view. When the room changes, the view slides by 3 pixels a frame. A room narrower than the view is centred, with black at both sides. Nothing beyond a room is ever shown.
- **Counters** (bananas, lives, timers, the letters) are sprites with a place on the screen. They are told apart by their place in the sprite table (the game fills it: counters, objects, bananas, late objects, bubbles) and
  by priority, and are drawn where they would stand if the console's picture were in the middle of the view. For that `video_beam.c` also keeps each such line without them.
- **Things.** The game wakes a thing when its centre is 16 to 96 pixels beside the 256 pixels (mostly 32) and draws it only within 48. Beside the picture the view draws: what is alive but not drawn by the game;
  bananas from the game's own list; **stand-ins**: the first picture of each thing of the level's list that the game will wake, read from its spawn script without running it, with rules for the types whose own routine
  changes the picture in its first frame (cannons and their signs, target parts, the circle, the car, children of other things); and what the game has let go of while it is still in view, which stays (or goes on
  with its last speed) until it is out of view. A thing that was beaten gets no stand-in until its place has left the view.
- **Notes of its own.** What the view remembers from frame to frame (what was beaten, what stays) is not part of the console and not in saved states. After a state is loaded or time is turned back,
  `wide_restart()` forgets it. "Less button delay" (pc/src/early.c) shows a picture of a frame that may not come: `wide_keep()` before and `wide_put_back()` after take the notes back with the machine,
  and `early_wide_picture()` gives the window the wide picture of that frame.
- A saved state's small picture and what `window_picture()` gives are the console's part, so states look the same and can be exchanged between both settings. A screenshot (F12) is the whole wide picture.

## What each level gets
The rule is not a list of levels; it is applied in every frame: sides are drawn when the level's frame program runs ($24 = $8819), the stage has a map (flag 4 of $052B clear), the camera is set and it is not the card
before a bonus room. Then the room decides. Everything else is 4:3 with black sides: title, menus, world maps, shops, quiz, endings, credits, loading (their maps are 256 wide and repeat).
From the tours of all 144 level numbers (`tools/check_wide.py tour`, 2026-12-24 and 25):

| what the level gets | at 342 (TV-shaped pixels) | at 398 (square pixels) |
|---|---|---|
| wide in every frame, never a border | 87: 0 3 4 5 7 8 9 10 11 13 14 15 16 22 23 24 25 33 37 40 41 44 96 97 99 107 111-121 123 127-132 134 135 136 138-141 143 144 145 147 148 151-155 159 162-166 169-175 178 181 185-195 | 75: the same without 9 13 99 139 144 147 148 163 172 173 186 190 |
| wide in every frame, border in some rooms (narrower than the view) | 10: 12 20 45 47 146 149 150 158 160 161 | 12: these and 144 148 |
| wide in some rooms, 4:3 or a border in others | 17: 1 2 17 19 21 35 36 46 98 108 109 110 156 157 167 183 184 | 15: the same without 183 184 |
| every room narrower than the view: more than 256, border on both sides | 4: 30 124 125 177 | 16: 9 13 30 99 124 125 139 147 163 172 173 177 183 184 186 190 |
| 4:3: every room is 256 wide (bonus rooms, shafts, small arenas) | 23: 6 18 26 28 29 31 32 38 39 42 43 104 105 106 122 126 133 137 142 176 179 180 182 | the same 23 |
| 4:3: no frame of a level with a map (the cabins; stage flag 4) | 3: 27 34 168 | the same 3 |

The numbers are level numbers ($D3) as `LEVEL=` takes them, 144 in all. "In every frame" means every frame of the tour, which goes to every thing of the level's list; a room that holds no thing is not visited.
Why 4:3: beside a room of 256 pixels lies the wall, a neighbour or an unrelated part of the shared map, never something the level shows; the cabins have no map to take the sides from.

What will look wrong although it is built as meant:
1. Enemies in the outer strip stand still until the game wakes them (7-9 frames of running at 342, 14-18 at 398); a few change their picture or place when they wake (counts below).
2. Shots, dust, smoke, sparks and what is thrown out of the ground or the water come up inside the view: no stand-in can know when.
3. The view slides when the room changes and has black sides in narrow rooms; in the mine, castle and hold that is often.
4. One sees more than the designers showed.

## What was measured
All with the program built from the patch's sources (headless; window program for rewind and the window tests), SDL without a display, 2026-12-24 and 25, after the restart of the computer. Logs: build/scratch/wide/fin2/ (not in git).

| check (`tools/check_wide.py <name>`) | what | result as printed |
|---|---|---|
| memory | each play without and with the view: the whole machine as a saved state has it (sound CPU too) after every logic frame; every picture of the console; the middle of the wide picture is that picture; nothing beside a room; counters taken along. 144 levels with random buttons (seed 1, 4000 pictures) and the 68 recorded scenarios, +43 and +71 | 7 pieces: "24 plays, 0 failed" six times, "68 plays, 0 failed": 212 plays, 0 failed. Per width 668511 logic frames, 808017 pictures, 256607 of them wide; view not in the middle in 89193 (+43) and 94321 (+71), counters moved in 55867 and 59438. Levels 6 and 191 end at the original's `stp`, compared up to there. The camera went less than 256 pixels in 64 of the 144 level plays |
| memory, other seeds | 20 levels, seed 2, 3000 pictures; lantern levels 1 130 132, seeds 2 and 3 | "20 plays, 0 failed"; "6 plays, 0 failed" |
| tour | a camera flies to every thing of each level. The console's own 256 pixels are drawn a second time by the wide view's code from the map; births and ends in the wide part are counted | 288 tours (144 levels x 2 widths), 0 FAIL. 53449103 lines drawn again per width, 0 differ; lantern's light: 0 lines other than the console's. Things: table below |
| sides | at every 201st frame of the tour two copies of the program move the camera until the console itself shows what the sides had; each layer compared | 288 runs, 0 FAIL. +43: 22311242 pixels compared, 1552 differ, of them 252 where the console's picture moves by itself, 8144 one step of brightness away; +71: 32959017 compared, 1444 differ, 414, 20766. Most in level 25 (1235 and 972: the beams of light, which depend on the camera). In 28 levels nothing was compared (the 26 that are 4:3, and 99 and 183) |
| seams | is the join seen from top to bottom in a picture: +71, 144 levels (seed 1, 3500 pictures) and 68 scenarios; +43, 22 levels, seed 2 | +71: 280 plays, 2 FAILED; 230823 pictures wide, 599 with a jump at the join. +43: "22 plays, 0 failed; 28249 pictures wide, 19 with a jump". The two were looked at as pictures: level 123 (267 pictures while the camera stands: a mast's edge lies exactly at the console's column 0) and level 195 (1 picture: the scaffold's poles stand 256 pixels apart, both joins meet one). Scenery; the sides test of both levels has 0 pixels that differ. The test was not changed |
| keep | `wide_keep()`, frames of nonsense, `wide_put_back()` after each picture: all pictures and memory as without; 12 levels x 2 widths | "keep: 24 plays, 0 failed" |
| early | with less button delay: memory and sound as without both; the wide picture shown ahead is the wide picture that comes a frame later; 24 levels x 2 widths | "early: 48 plays, 0 failed"; 120048 blanks, 116668 pictures compared, 2 with other sides (level 3: sea in a gap of 2 pixels, whose lines the logic moves while the picture is sent; docs/frontend.md) |
| sprites | with "no sprite limit": memory test, and the sides do not depend on the setting; levels 107, 21, 14 | "sprites: 0 failed, 140 pictures show more than with the limit" |
| states | state saved, 300 frames, loaded, played again with the view on; 12 levels, 2 places, 2 widths | "states: 48 loads, 0 failed" |
| rewind | window program, 16:9 and 4:3, rewind key held four times; levels 1 2 3 8 | 8 of 8 ok, 655 or 656 frames played again in each, 0 others than the first time or than with 4:3. (The first run failed all 8, 4:3 included: the test took two ends of logic in one video frame for a changed frame. The test was repaired, not the program) |
| files | the tours at +71 from the asset files alone, with a program that stops at the first read of a byte that is in no file | **"files: 144 tours, 25 failed"**. Looked at without stopping (25 levels, tour from the ROM against tour from the files): the wide view itself reads 24 bytes that no file holds, in 8 levels, all of them 0 in the ROM, and its pictures are equal. The other reads are the game's own on tour; in levels 16 and 46 they change the game's memory. A gap in the catalogue of the asset files, not of the wide view: see "Not tested" |
| off | the program with the view switched off against the program without the patch: memory after every logic frame and every picture; 8 levels, each also with less button delay, 4 scenarios | 20 of 20 "output same" |
| parity | `tools/pclockstep.py --scenario level:3,level:20,random --seeds 3 --frames 2400 --exe <program with the patch>` | "3 of 3 runs identical" (1797, 1830, 1806 logic frames, beam identical); the same with `WIDE=71` set |
| faults | each test with a fault planted in the program (`WIDE_FAULT`) | 10 of 10 lines ok: memory changed, a pixel of the middle, beyond the room, notes not put back, sides a frame late with less button delay, an effect that ends at the console's picture, tiles at the sides, no stand-ins, counters not moved: each noticed; without a fault nothing noticed. No fault was planted for rewind, states, files and sprites |
| cost | processor time from picture to picture in the tour, one core, a computer with a load of about 20 | levels 3 and 109, without / +43 / +71: mean 1327-1345 / 1668-1673 / 1877-1878 microseconds. With less button delay on: 1418-1648 / 1874-2002 / 1952-2137, 99 % below 2660, most 3531. 60 pictures a second need 16667 |
| window | `tools/check_window.py`, all tests, on the window program (offscreen): among them `wide_view` (16:9 has sides, the middle is the console's picture, saved states equal but for checksum and time of day, the game equal to 4:3, nothing with `--parity`, the menu's row, screenshots 342 wide), `rewind_same`, `less_delay`, `screenshot`, `all_sprites`, `all_together` | "check_window: all passed", 52 of 52 ok; wide_view: "1713 frames equal". (A first run was no result: a link to the ROM lay beside the program, so "first start" found one) |
| the tree of 2026-12-25 00:30 | the second patch on the tree with the asset files' third step and the published C, built anew: faults; files; memory (12 levels, 5 scenarios, both widths); early, sprites, keep, states, rewind; tour and sides of 12 levels; lockstep; 9 window tests | faults 10 of 10 ok; "memory: 17 plays, 0 failed"; "early: 4 plays, 0 failed"; "sprites: 0 failed, 70 pictures show more"; "keep: 3 plays, 0 failed"; "states: 6 loads, 0 failed"; "rewind: 0 failed"; tour and sides 48 of 48 ok (13969775 lines, 0 differ; sides +43 4612075 compared, 1326 differ; +71 8130225, 1071); "3 of 3 runs identical"; window "all passed" (9 of 9). files: "144 tours, 25 failed", the same 25 levels as before: see below |

Things in the tours (all 144 levels; +43 / +71):

| | +43 | +71 |
|---|---|---|
| things from the list that came to life in the wide part | 3158 | 3182 |
| born with a stand-in at their place | 2646 | 2695 |
| born without: thrown or made in play (shots, smoke, sparks, what jumps out of ground or water) | 96 | 111 |
| born without, partly in the console's picture already | 11 | 11 |
| born without, other reason ("BORN WITHOUT") | 24 | 28 |
| stand-in had another picture than the thing in its first frame | 73 | 75 |
| other colours | 35 | 35 |
| more than 9 pixels from the thing's place | 20 | 20 |
| mirrored the other way | 1 | 1 |
| let go of by the game in the wide part and kept in view | 2195 | 2311 |
| gone while in view ("GONE"), vanished | 29, 11 | 35, 11 |

Most often: other colours type 16C (22) and 120 (12); another picture types 06C, 1AC, 218 (11 to 13 each), 2FC (10), 2EC (8), 158 (7). These are what a player can see change at the edge.

### Left out of comparisons, with the reason
- Middle against the console's picture: pixels where a counter stands or stood while the view is not in the middle (it has another place there; that they are taken along is counted by "BEHIND"), and column 255
  (and 0 when the light goes left) in the levels with the lantern (upload program 18), which the console leaves dark at the edge of its own picture and which would be a line inside the wide picture.
- Plays that the original's own code ends with `stp` at $B4B31A (docs/TRAPS.md) are compared up to there and must stop there with the same registers.
- Sides: pixels that differ are counted, not excused; "moves by itself" are those where the console's own picture changed at that place while the camera stood (light shafts, honey). The beams of light in level 25 depend
  on where the camera is; there the sides may differ no more often than the two copies' own pictures do.
- With less button delay: pictures whose middle is not the coming frame's (tools/check_early.py says why for each) cannot have its sides either.

## Not tested
- A real display, a real controller, real Windows, macOS: never. Everything above ran with SDL's offscreen driver; pictures were looked at as files by the agents only.
- How it looks to a person in play. The pictures of the tours (every 150th logic frame, both widths, nearly all levels) were looked at by an agent on 2026-12-24 before the last three fixes; after them only the lantern levels.
- Two players and the race were looked at in single pictures, not measured by a test of their own (the scenarios `team` and `contest` are part of the memory test).
- 16:10 is not offered (the same things are missing at 26 pixels as at 43).
- Levels in which the random play's camera went less than 256 pixels test little in "memory"; the tours cover them.
- **Asset files: a gap in the catalogue, found by the tours.** With the published catalogue of 2026-12-25 00:30 the tours of 25 levels read bytes that no file holds. Played without stopping, from the ROM and from the files
  (`build/scratch/wide/fin3/fw.sh`): 23 of 25 give the same output, line by line (memory, pictures, wide pictures); **levels 16 and 46 do not**: the game's memory differs from logic frame 2060 and 4803 of the tour.
  What is read: 146 words from $FCFA78, by the game at $BCFC68-$BCFC90 (level 16: the boxes by number go on behind the 15 records that docs/loader.md names); $F3D249-$F3D254 at $B3D1FA and $B3D205 (level 46);
  one byte $F9EA58 at $B9D116 (levels 22, 44, 47; no difference seen); zeros at $F9FE40-$F9FFF9 at $B9EE69 (18 levels; 0 either way). The wide view's own reads outside the files are 24 bytes in 8 levels
  (18 35 47 97 109 149 153 195: the ends of lists), all 0 in the ROM, pictures equal. So the wide view works from the files as from the ROM, but the game on these tours does not, and that is not the wide view's to repair:
  the plays the catalogue was made from never went there. Until the catalogue has these bytes, `files` fails.
- Rewind, states, files and sprites have no planted fault of their own.
- The whole set of checks ran on the tree of 2026-12-24 19:00 with the patch; on the tree of 2026-12-25 00:30 only the shorter set in the last row of the table.
