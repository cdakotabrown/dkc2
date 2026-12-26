# Wide view
Asked for by the user (docs/DECISIONS.md 6): more of the level at the left and right; and since 2026-12-25, in the user's words, "the game extends to fit the window": upward and downward, too, where a window
is taller than the console's picture. **The game's logic stays as it is: with the view on, the whole machine is equal, frame by frame, to the same play without it.**
Setting `wide_view` (menu: Video, "Wide view"), `4:3` or `window` ("Fill the window"), normally 4:3; `--parity` never has it. `16:9`, the value's name before, is read as `window`: on a 16:9 screen the picture is
the same as it was (342 pixels wide with pixels of the TV's shape, 398 with square ones).
State on 2026-12-25: in the tree, checked without a display. Never seen on a real display by anybody.

Files: `pc/src/video_wide.h` (what others call), `video_wide.c` (frames, where the view lies, the lines, the lantern's light, counters), `video_wide_map.c` (the level's map, layers that need help),
`video_wide_things.c` (sprites, counters' places), `video_pixel.h` (small parts shared with `video_beam.c`), `main_wide.c` (tests in the headless program), `tools/check_wide.py`.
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
- **The console's picture stands in the middle of the view, always (since 2026-12-25).** Before, the view "went on at the other side" at a room's edge, so that no black was shown: then the console's picture,
  and with it every backdrop, moved through the window while the level stood still in it. The user saw it on real Windows as a parallax backdrop snapping. Measured (`WIDE_MOVES=1`, level 3, +71, a tour):
  19 pictures in which the backdrops slid, 71 pixels in all, up to 6 a picture; 0 with the picture in the middle. A backdrop's place follows the camera; the view must not move it. The price: at a room's end
  the part of the view beyond the room is black (at most the view's extra width, e.g. at each level's start). `WIDE_SHIFT=1` in the headless program gives the old placement, for the test. What follows about
  the view sliding and standing off the middle describes that old placement; with the picture in the middle only the rule "nothing beyond a room is shown" is left of it.
- **Where the view stops.** The camera is kept in rooms (docs/map.md). The view shows the camera's room and rooms beside it that share 56 lines or more with the picture, and stops at their edges: the console's picture
  then does not stand in the middle of the view. When the room changes, the view slides by 3 pixels a frame. A room narrower than the view is centred, with black at both sides. Nothing beyond a room is ever shown.
- **Counters** (bananas, lives, timers, the letters) are sprites with a place on the screen. They are told apart by their place in the sprite table (the game fills it: counters, objects, bananas, late objects, bubbles) and
  by priority. They stand in the corners of what is shown: see "Counters" below.
- **Things.** The game wakes a thing when its centre is 16 to 96 pixels beside the 256 pixels (mostly 32) and draws it only within 48. Beside the picture the view draws: what is alive but not drawn by the game;
  bananas from the game's own list; **stand-ins**: the first picture of each thing of the level's list that the game will wake, read from its spawn script without running it, with rules for the types whose own routine
  changes the picture in its first frame (cannons and their signs, target parts, the circle, the car, children of other things); and what the game has let go of while it is still in view, which stays (or goes on
  with its last speed) until it is out of view. A thing that was beaten gets no stand-in until its place has left the view.
- **Notes of its own.** What the view remembers from frame to frame (what was beaten, what stays) is not part of the console and not in saved states. After a state is loaded or time is turned back,
  `wide_restart()` forgets it. "Less button delay" (pc/src/early.c) shows a picture of a frame that may not come: `wide_keep()` before and `wide_put_back()` after take the notes back with the machine,
  and `early_wide_picture()` gives the window the wide picture of that frame.
- A saved state's small picture and what `window_picture()` gives are the console's part, so states look the same and can be exchanged between both settings. A screenshot (F12) is the whole wide picture.

## The view's size
The same in every game with a picture of 256 x 224 (`view_wanted()` in `pc/src/sdl_main.c`; nothing of it knows this game):
1. **The console's picture is as large as it can be in the window.** scale = the smaller one of window height / 224 and window width / (256 x pixel shape), where the pixel shape is 7/6 for a TV's pixels
   (4:3 for 256 x 224) and 1 for square ones. With "Whole steps" the scale is rounded down to a whole number.
2. **What the window has more than that shows more of the level.** more at each side = (window width / (scale x pixel shape) - 256) / 2, more above and below = (window height / scale - 224) / 2, each rounded to
   the nearest whole number (down with "Whole steps", so that the picture still fits), at most 71 at each side and 72 above and below. One of the two is 0 unless the scale was rounded or a limit was reached.
3. The picture of (256 + 2 x sides) x (224 + 2 x above) pixels is drawn in the middle of the window, as large as fits; what is left is black.

| window | pixels | view | |
|---|---|---|---|
| 1920 x 1080 | TV | 342 x 224 | as before this change |
| 1920 x 1080 | square | 398 x 224 | as before |
| 2560 x 1080 | TV | 398 x 224 | the limit at the sides; black beside it |
| 1080 x 1920 (a screen turned upright) | TV | 256 x 368 | the limit above and below; black above and below it |
| 1200 x 1400 | TV | 256 x 348 | |
| 1280 x 960, 4:3 | TV | 256 x 224 | nothing more to show |
| 1920 x 1080, "Whole steps" | TV | 398 x 270 | scale 4: the border that whole steps leave shows the level, where the level goes on there |

**Why 71 and 72.** 71 at each side was there (16:9 with square pixels). 72 above and below is the same share of the picture (398 / 256 = 1.55, 368 / 224 = 1.64) and what the game allows: it wakes things 32 to 64
lines above the picture and 64 to 96 below it (248 for two kinds; table $BBB93C, docs/loader.md) and draws a thing whose place is up to 144 lines above or 160 below, so at 72 most of what is seen
there is alive and drawn from the game's own state; further out nearly everything would be a stand-in. At a room's upper or lower edge all 144 lines are on one side.
**Where there is nothing to show** the pixels are black and the console's picture keeps its size and stays where it is: on the title, the map, in shops, in rooms that are no larger than the console's picture
in that direction, and upward and downward in the kinds of levels named under "Above and below". A room smaller than the view stands in its middle. The scale never changes with the level.
**The window's own size.** A window that has exactly the shape of the console's picture (a whole multiple of it) and is not fullscreen is still made wider when the setting is switched on, to the 16:9 shape as
before (else nothing would be seen to change); "window size" in the menu makes such windows. Any other window keeps its size and the view follows it, also while it is dragged.
**Settings files.** `wide_view = 16:9` of a file written before is read as `window` and written back as `window`; a program from before reads `window` as an unknown value and uses its normal 4:3.

## Above and below
Lines above the console's first line and below its last are drawn when its last line is drawn (`draw_beyond()` in `video_wide.c`), over the whole width of the view, by the same code as the sides.
- **The level's layer** comes from the unpacked map, as at the sides: any line of the level can be drawn.
- **Sprites.** The game puts a thing into the sprite table when its place is at most 144 lines above or 160 below the picture, but of such a thing only the sprites whose upper edge lies 16 lines above the
  picture to its last line. The others, and every thing further out, are drawn from the object's state as at the sides (`video_wide_things.c`: IN_TABLE, BESIDE, BEYOND); bananas from the game's list, with
  the game's own row masks ($B5FAA2, $B5FAC4) telling which ones it has drawn itself. Stand-ins for things not yet woken are the same as at the sides. A sprite at y $F0 that no object owns is one the game
  has put away, and is not drawn. The console's limit of sprites on a line does not hold there.
- **What changes from line to line** (HDMA: scroll, colours, windows, which layers are on) has no value beyond the picture. At each of the two edges the view looks whether the lines repeat: a period of 1 to 128
  lines, proven over as many lines as the period (64 at least, since the mine's mist moves in steps of 16 lines that look like lines that do not change; 96 for a period of 128). If they do, a line beyond is drawn with the values of the line one or more periods away: where nothing changes that is the first or last line
  (period 1), the honey that runs down the hive's walls in waves repeats after 32 lines and goes on unbroken, the mist of the mine after 128. If they do not, the view does not grow at that edge (off after 2 such pictures, on again after 12
  that repeat; the view slides by 3 lines a picture). Colours are the ones of the first line above, of the last line below; brightness and fades are part of the values, so they go on by themselves.
  The game's table can end a line early: in the hive a step of the honey's wave that falls on line 224 is not taken, line 224 keeps line 223's value. Then the lines below go on from line 223
  (`last_apart()`).
- **Backdrops** are maps of 256 lines of which the console shows 224 and moves slowly. In the kinds of levels that go up and down the backdrop repeats downward (the console itself shows it wrapped), and so it
  does in the view. In all other kinds it does not: 32 lines further there are unused tiles or the picture's other end. **There the view does not grow up or down**, whatever the room's height.
- **Water** (masts in poisonous water, ice cave with water): the surface is a floor in perspective drawn by tables, and under it everything ripples line by line. The view grows only in air: not at all when the
  surface or the water reaches the picture's first line, and downward only to the line above the surface's far edge (the lines of `set_water_lines()`, c/scene_water.c, from WaterY $0D4E: line = WaterY -
  camera y, far edge = (line - 120) / 4 + 120, near edge = far edge + line - 120). The water's texture (layer 3) is not drawn beyond the picture.
- **Rooms.** As at the sides: the camera's room and rooms above and below it that share 64 columns or more with the picture; nothing beyond them is shown; a room less high than the view is centred.
- **Fades, pause, the card before a bonus room**: as at the sides (no level frame: only the console's picture).

| kind of level (upload program, docs/scene.md) | levels | up and down |
|---|---|---|
| 3 honey hive | 2, 17-19, 38, 96, 174-180 | grows; the honey's waves go on (period 32) |
| 8 masts in the rain | 11, 13, 26, 123, 124 | grows |
| 13 masts above clouds | 9, 12, 32, 120, 121, 125 | **does not grow**: the two cloud layers do not move up or down, the console shows 224 of their 256 rows and never the other 32 (227 in level 9). They hold clouds, too, and looked whole to the agent in level 12; showing them would be showing scenery the console never shows. One line in `grows()` if the user wants it |
| 12 mine with glints, 32 mine with mist | 36, 37, 39, 106, 169-173, 186; 35, 187 | grows; the mist's waves if they repeat at the edge |
| 17 brambles, 31 brambles in the wind | 45-47, 157, 158, 160-167; 159 | grows |
| 29 ice cave without water | 145, 148-150 | grows |
| 23 masts in poisonous water, 27 ice cave with water | 10, 122, 126, 127; 108, 143, 144, 146, 147 | grows in air, see "Water" |
| 2, 18, 24 holds; 21, 30 castles | 21, 104, 129, 131; 1, 130, 132; 20, 105; 98, 109, 181-185; 110 | **does not grow**: the room behind, the floor that rises and the water are made line by line in perspective |
| 1, 14, 15, 33 forests; 6, 26 deck; 7, 19 lava; 9 fair; 16 swamp; 22 library; 28 jungle; 20, 25 halls; 10 cabin | all others | **does not grow**: the backdrop does not repeat downward |

Levels that go far up and down and grow, to try: **2** (hive, rooms up to 1224 lines), **19** (hive, 1744), **17** (hive), **10** (masts over rising water, 1160), **11** (masts in rain, one room of 3360), **13**, **35** (mine with mist, 1632), **36** (3072), **37** (one room of 4664), **45** (brambles, 1080), **171**, **150** (ice, 4744), **143**, **147**. Levels that go up and down and do not
grow: 12 (masts above clouds, 1640), 98, 109, 181-184 (castle with the rising floor), 110 (castle with acid), 1, 21, 20 (holds). The numbers are the game's level numbers ($D3), as `LEVEL=` of the test program takes them.

## Counters
The user: "the HUD elements are still anchored to the 4:3 ratio shouldn't they be the corner of the view regardless". The rule knows nothing of this game but which sprites have a place on the screen:
- Sprites with a place on the screen are grouped into **pieces**: counter sprites that nobody owns and that touch (8 pixels or nearer) are one piece, all sprites of one object are one piece.
- A piece keeps its distance to the nearest edge: its centre at x 64 or less keeps the distance to the left edge of what is shown, at 192 or more to the right edge, between them in proportion (128 stays
  in the middle); in y the same with 56 and 168 of 224. "What is shown" is the view cut at the room's edges, so it holds whether or not the console's picture stands in the middle of the view; these edges
  follow by 3 pixels a picture when the room changes. Where only the console's picture is shown (title, map, rooms of its size) nothing moves.
- So the banana counter stands in the upper left corner of the view, the lives in the upper right one, the letters and the timer of a bonus room in the middle above, text and the place in a race in the
  middle. **Pause text, the bonus room's timer and text boxes** follow the same rule; what is in the middle stays in the middle.
- **What slides in** (the lives from above) slides as the game moves it, shifted as a whole: it comes in from above the view's upper edge. While it is above that edge it is not seen.
- **A thing that flies to a counter** (a banana bunch, a coin, a letter) gets its place on the screen at that moment: it starts where it is and takes 24 pictures to reach the shifted place, so it does not
  jump. **Single bananas** fly from a list of their own ($7FD632): each is shifted by the share of its way it has gone, so it leaves where it was taken and lands on the counter.
- The console's limit of 32 sprites on a line holds in the console's part as before; `video_beam.c` draws each line a counter is on or comes to a second time, without them where the console has them and with
  them where they belong; beside, above and below the console's picture `line_sprites()` draws them. A counter on its way through lines outside the room is drawn on black.

- **Known difference, kept:** where the console leaves out tiles of a counter because more than 34 sprite tiles meet on a line, the counter at its new place is drawn whole (level 117, seed 1: 10 pixels of one
  digit in 13 pictures; with "no sprite limit" there is no difference). The `hud` test counts these pixels as wrong and says so.

## What knows this game, and what a sister game can take as it is
| file | knows this game? | what a sister has to find in its own game |
|---|---|---|
| `pc/src/sdl_main.c`: `view_wanted()`, `window_draw_game()`, the copy in `frontend_vblank()`; `settings.c` (`wide_view`), `ui_extra.c` (screenshot), `ui_api.h` | no | nothing (a picture of 256 x 224) |
| `pc/src/video_wide.h`: `wide_set_view()`, `WidePicture` with `w`, `h`, `left`, `top` | no | nothing |
| `video_wide.c`: frames and the copy of work RAM, `place_one()`, `place_hud()`, `wide_line()`, `draw_beyond()`, `keep_values()`, `period_at()`, `find_periods()`, `beyond_source()`, the line code, the counters' second drawing | no | nothing |
| `video_wide.c`: `find_room()`, `place_view()`'s test for a level frame, `grows()`, `effects_limit()`'s water lines, `find_cone()`, `first_kept()` | **yes** | where the camera's rooms are (here $7E8D28 and on, $0ABA, $0ABC), how a level frame is told ($24 = $8819), which kinds of levels have backdrops that repeat downward, where the water's line is |
| `video_wide_map.c` | **yes** | the unpacked map and its formats, the layers that need help |
| `video_wide_things.c`: `place_fixed()`, `shift_of()`, `part_of_shift()`, `add_piece()`'s three cases | no (the rule) | nothing |
| `video_wide_things.c`: `mark_fixed_sprites()`, `mark_flying_bananas()`, `add_alive()`, `add_listed()`, `add_bananas()`, the spawn scripts | **yes** | the order in which the game fills the sprite table, its object fields, the range in which it draws (here 48 beside, 144 above, 160 below, a sprite's upper edge -16 to 223), the list of flying bananas, the row masks of banana groups |
| `video_beam.c` (`beside_and_behind()`) | no | nothing |
| `main_wide.c`, `tools/check_wide.py`: the checks | the method no; the camera's and Kongs' addresses, level numbers, the list of what a tour may find yes | those addresses |
| `tools/check_window.py`: `wide_view`, `tall_window` | level numbers 2 and 3 | a level that goes up and down and one whose backdrop does not repeat |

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

### Above and below, and the counters (2026-12-25)
With `--tall 72` the tests above look at the whole higher picture. "Finished" = the run came to its end on the code as it stands or on a state that differs from it only as said; "owed" = not run since the
last change (the user stopped long runs on 2026-12-25; the lead has the commands).

| test | what | result |
|---|---|---|
| hold (new) | is a line beyond an edge what the view draws there? The console's upper and lower 24 lines are taken away, the rest is looked at as the view looks at the whole picture, each line taken away is drawn with the values the view would give it and with its own, without sprites; all 256 pixels compared (`hold_out()`) | finished, short: tours cut at 4000 frames, one level of each kind that grows (2, 11, 36, 35, 45, 159, 150, 10, 143): 0 pixels differ in 971,695 lines; lines not drawn because of the water: 10144 (level 10), 24374 (143). Owed: all 57 growing levels, whole tours |
| hold, one function | the view's own lines above and below and the test's lines are drawn by the same function, `row_beyond()` (which values, the water, colours, the drawing); `draw_beyond()` and `hold_out()` only say which lines | finished, short (levels 2, 150, 10): the lead's fault in that function (every line above from one line further down, 15): 906788 pixels differ in level 2, 1548190 in 150; in 10 all lines are equal. A line drawn as the line below it (16): noticed in all three. Not run by `hold`, because only `draw_beyond()` has it: which lines the view visits, the black of the others, the room's edges, the pictures that `find_periods()` waits before it believes a change. Covered by: `memory` (nothing but counters outside the room: BEYOND), `hud` (the counters there), `sides` (the level's layers in the real lines), `tall_window` (lines lit or black). The sprites of the real lines above and below: no check compares their pixels; `tour` only counts what is born without a stand-in |
| hold, faults | the same with faults planted | finished: a layer that is not the level's map one row of tiles off above and below (14): noticed in all 9 levels. The lines drawn with the values of the line next to the right one (13), and like the edge's line where the lines repeat (10): noticed where lines differ (hive 2, mist 35, wind 159, ice cave 150); in 11, 36, 45, 10, 143 all lines of the picture have the same values, so these faults draw the same picture there. Into the water (12): noticed in 10 and 143. The lead's own fault (lines above from one line further down): noticed in level 2; in level 35 only when planted at the lower edge, too: the mist has nothing in the upper 24 lines |
| tour, rows | rows of backdrops drawn above and below that the console's picture never shows in a whole tour | finished before the last changes (63 levels): only in the masts above the clouds, which do not grow any more for that; the deck with the fault "grows everywhere" (11): 32 rows, noticed. Owed: the 57 levels again |
| sides | as at the sides, the copies' camera goes up and down | finished before the last changes: 63 levels, 16431748 pixels above and below compared, 1525 differ (level 17: 75, 37: 684 glints, 171: 766, where the console's picture moves by itself). It compares the level's own layers; of backdrops and effects it has no partner rows, that is what "hold" is for |
| memory, hud, seams | all 144 levels, +43 and +72 | finished before the last changes: memory 144 plays, 0 failed; hud 1 failed (level 117, the known difference under "Counters"); seams 3 failed: 123 and 195 as above, 186 one picture below (303 of 342 columns; the limit for joins above and below is now the same share of the view's width as 200 of 224 lines, written in the test). After the last changes: memory on 2, 35, 10, 12: 0 failed. Owed: seams over all levels |
| window | `tools/check_window.py tall_window`: a window of 512 x 736, levels 2 and 3 | finished: "256 lines shown in the hive, the console's picture from line 56", the deck black above and below, states, game and screenshot equal |
| owed altogether | | +0 and +71 with the tall view; keep, early, states, rewind, sprites, files, cost with `--tall`; the whole `faults` list in one run; the full window list; the Windows exe (not rebuilt since 13:37) and Wine |

**Ghosts** (things the game has let go beside the picture, kept as they were) are kept at the sides only. Above and below they would need the game's rule for letting go there (144 lines above, 160 below, by
the object's place, not the sprite's), and the test that proves them, the tour, is a long run; not done. What is seen instead: a thing that leaves upward or downward out of the game's range is gone from the
view when the game lets it go, up to 72 lines sooner than it would leave a console's picture of that height.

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

## Zoom out (DECISIONS 10; built 2026-12-25, short checks only, judged by no person)

`wide_view = zoom`, in the menu "Fill the window, zoomed out": the third value of the row "Wide view". Never in `--parity`.

**The rule** (`view_wanted()` in pc/src/sdl_main.c): in a level the scale gets smaller until the first border is reached: 640 pixels across (192 more at each side, `WIDE_MOST`) or, in the kinds of
levels that grow upward and downward, 368 lines (72 more, `TALL_MOST`). In the kinds that do not grow there (most: their backdrops have no rows beyond the picture) the first border is the picture's own
height, so nothing changes: a long flat level gets no band of nothing above and below. The water kinds count as not growing. A game pixel never gets smaller than 3 window pixels (`DKC2_ZOOM_PIXEL=n` in
the environment tries another least size), so a small window stays as it is and a large one shows more. The scale goes by the window and the kind of level only: it changes with the level, never in it.
Menus, the map and everything that is no level keep the largest scale. "Fill the window" itself still stops at 71 (`WIDE_FILL`).

What a window gets, square pixels (scale, pixels of the level):

| window | Fill the window | zoomed out, a level that grows (hive, mine, brambles, ice cave, masts in rain) | zoomed out, any other level |
|---|---|---|---|
| 1280 x 720 | 3.21, 398 x 224 | 3.00, 427 x 240 | as Fill the window |
| 1920 x 1080 | 4.82, 398 x 224 | 3.00, 640 x 360 | as Fill the window |
| 2560 x 1440 | 6.43, 398 x 224 | 4.00, 640 x 360 | as Fill the window |
| 3840 x 2160 | 9.64, 398 x 224 | 6.00, 640 x 360 | as Fill the window |
| 1080 x 1920 | 4.22, 256 x 368 | no change (the height is the first border) | as Fill the window |

**Why 192 at the sides is as honest as 71 was.** The game wakes most things 32 pixels beyond the console's edge (table $BBB93C: 32 for most kinds, 16, 96 and 248 for some), so already at 71 most of what
stands out there is a stand-in (2695 of 3182 in the tours). Further out there are more of them, for longer: an enemy stands still as its first picture until the camera is 32 pixels away. Measured on a
program that can show 192 (levels 3, 8, 20, short): `memory: 3 plays, 0 failed` at +71, +128 and +192; `sides` +71: 97 of 1414770 pixels differ, +128: 87 of 2832232, +192: 32 of 3876978; the tour's
things: 163 at +71, 168 at +192, the same few with another picture or colours. Levels 2 and 3 with the view above and below: `sides +192`: 0 of 4055349 differ; `hud: 4 plays, 0 failed`; hold 0 differ.

**Known and open.**
- Rooms smaller than the zoomed view leave black: the hive's first room is 256 lines high and ends at the right, so of 640 x 360 only 448 x 256 show something there. The rule does not look at the
  room, because a scale that follows the room would change while one plays; `wide_set_view()` also forgets what it knows at each change of size. A scale that follows the room slowly is the next step, if
  the user wants it.
- With the console's picture always in the middle (above), a room's end shows up to 192 pixels of black beside it.
- Not measured: the cost of 640 x 368 on a slow machine; all levels; the other features with it. Owed with the long runs.
- Window test `zoom_view` (tools/check_window.py): "1699 frames equal; hive 426 x 240, at the furthest 640 x 360; deck 398 x 224 as without", on Linux and on the Windows exe under Wine.

## The variants of 2026-12-25 night (built on the user's word "build out everything"; short checks only, judged by no person)

Two settings that exist only in `dkc2.ini` (no row in the menu until the user has chosen):

| key | values | first is the default | does |
|---|---|---|---|
| `room_end` | `slide`, `slide_both`, `middle` | slide | where the view lies at a room's end, below |
| `zoom_follows` | `room`, `level` | room | "zoomed out": what the scale goes by, below |

**`room_end = slide`: the view stops at a room's left and right end, and the backdrops are drawn for a wider camera.** The console's picture then does not stand in the middle of the view but `o` pixels
beside it. A console with a picture as wide as the view would have its camera `o` further on; a backdrop that follows the camera by a factor f would stand f * o further, while in the view it is taken
along by the whole o. So each backdrop (a layer drawn from the picture chip's own map) is drawn (1 - f) * o back, summed up picture by picture, and the console's own 256 pixels of such a line are drawn
by the view's code, too: they are no longer the console's picture. f is measured for each layer and line from how its scroll went with the camera so far (pc/src/video_wide.c, "backdrops for a wider
camera"). Not in hold and castle levels (their backdrop is the room in perspective, folded by a period): there the picture stays in the middle. Above and below the picture stays in the middle as well.
`slide_both` also stops at a room's upper and lower end, as before 2026-12-25; there the backdrops go with the view (not repaired: what changes from line to line belongs to the picture's lines).
`middle`: the console's picture in the middle, black beyond the room (the state of the afternoon).

**`zoom_follows = room`:** the first border is also the room's: the view is not wider than the room the camera is in and, where the level grows upward, not higher. When the camera comes into another
room the scale changes by 6 % of what is missing in each picture, and the view's size goes along without forgetting anything (`wide_resize()`). With "Whole steps" it changes at once. `level`: by the
kind of level only.

What the window test shows of the hive's first room (1280 x 720, least pixel 1; `zoom_view`): level + middle 640 x 360 with 192 black columns and 104 black lines; room + middle 456 x 256, 100
columns, 16 lines; level + slide 640 x 360, 0 columns, 104 lines; room + slide 456 x 256, 0 columns, 16 lines; room + slide_both 456 x 256, 0 and 0.

Measured (headless program built from the tree, short):

| what | how | result |
|---|---|---|
| the view's code draws the console's own lines exactly | `WIDE_WHOLE=1`: every line of the console's picture is drawn by the view's code; `tools/check_wide.py --set WIDE_WHOLE=2 memory`, random buttons, levels 3, 2, 8, 20, 45, 150, 35, 10, 130, 21, +71 and +192 | `memory: 10 plays, 0 failed` (the middle equal in every picture). Found and repaired on the way: stand-ins reached into the console's picture, its edge columns took their neighbours' window, the perspective room's tiles were joined a pixel off at x = 0 |
| the backdrops in the window | `WIDE_MOVES=1`, tour, +71: rows of a backdrop that moved in the window while the wider camera stood (STOOD) or by more than it (WINDOW) | level 45, bg2 (f 0.50): middle 0 and 0; as before 2026-12-25: 26 (most 12 pixels) and 11 (12); slide: 8 (most 3) and 1 (3). bg3 (f 0.30): 56 (3) and 4 (9); 95 (5) and 28 (9); 70 (3) and 1 (3). Level 3, bg2 (f 0.09): 99 (2) and 13 (6); 118 (6) and 26 (6); 114 (2) and 15 (6). Level 8, bg2: 0 and 0; 0 and 0; 1 (4) and 1 (4): one step of 4 pixels that the old way did not have |
| the fault "the backdrops are not drawn back" (`WIDE_FAULT=17`) | the same | the numbers of "as before" come back in levels 3 and 45: noticed |
| the size changing with every picture | `WIDE_WOBBLE=40`, +120: `memory sides hud tour`, levels 2, 3, 8 | `memory: 3 plays, 0 failed`; sides 797 of 2761055 differ, all where the console's picture moves by itself; `hud: 0 wrong`; tour 179 things, 1 born without |
| counters, with slide, slide_both and the size changing | `--set WIDE_WOBBLE=40,WIDE_SHIFT=2` (and 3), levels 2, 3, 8, 45 | 0 of about 490000 pixels wrong (the check then says FAIL for "the middle differs": that is what slide does) |
| less button delay, states | `--set WIDE_SHIFT=2 early keep states`, levels 3, 45, 2, 8 | keep 0 failed, states 0 failed; early: 45: 2 of 2480 pictures with other sides, 2 and 8: 0, **3: FAIL, 424 of 1986**: in a still picture 25 lines of the sea stand one pixel off (the measured f of those lines differs in a late decimal between the run with and the run without pictures ahead of time) |
| the default checks (headless: `middle`) after all this | `memory sides hud hold`, levels 2, 3, +71 and +192, above and below +72 | `memory: 2 plays, 0 failed`; sides +71: 123 of 1864171 differ (120 where the console's picture moves by itself), +192: 0 of 4055349; `hud: 4 plays, 0 failed`; hold 0 differ |

**Known.** A backdrop's first place in a level is the console's; what it is moved by is right only as far as f is, and f is a measurement: a layer that moves by itself and with the camera is told apart
by a line through the pairs, twelve pictures at least. After a loaded state the sum begins anew (the backdrop may stand elsewhere than before the load). In hold and castle the picture stays in the
middle. Above and below: `slide` leaves black at a room's upper and lower end; `slide_both` does not, and moves the backdrops there. All 144 levels, the long tours and a person's eyes are owed.

### After the user's play of the evening (2026-12-25; short checks only)

- **Torn backdrop in the lava cave** (the user's screenshot). The sum by which a backdrop is drawn back was kept for each screen line; where a layer shows another map from some line on (the lake's
  edge, which goes up and down with the camera), or a band's edge moves without the map changing (the deck's sky and sea), a line kept the sum of what it had shown before. Now a line whose layer
  shows another map takes over the sum of the nearest line with that map, and lines the console draws with the same map and the same scroll share one sum. Measured by a new count (`TORN` with
  `WIDE_MOVES=1`: adjacent lines of one piece of backdrop drawn back by amounts that differ): 0 in levels 7, 3, 45, 2, 8, 14, 128, 40, 9; with the repair switched off (`WIDE_FAULT=18`): 893 in level 7,
  916 in level 3, 847 in level 8. Tried and not kept: one sum for a whole layer (the deck's sea then went with the view as before), and factors above 1 for layers in front (the honey's waves then
  stepped by up to 13 pixels).
- **Shafts.** With `zoom_follows = room`, in a room narrower than the widest view that goes on upward or downward for at least 368 lines, the height leads the scale and the view is black beside the
  room. Before, the room's width was the first border and nothing was gained upward (the user: where the parrot carries the Kongs up). Not looked at by anyone yet.
- **Which other kinds could grow upward and downward: a survey.** `build/scratch/lead/allkinds/survey.sh`: one level of each kind that does not grow, made to grow (`WIDE_FAULT=11`), the console's
  upper and lower 24 lines held out. No pixel differs and every line drawn: fair (9), forest with mist (15), jungle (28), sword hall (20), masts above clouds (13); library (22) 809 of 19587072.
  Partly (many lines do not repeat): lava (7: 14 pixels differ, 33648 of 76511 lines not drawn), lava with columns (19), the water kinds. Nearly nothing repeats: deck (6, 26), swamp (16), forests 14
  and 33. Differ heavily: holds (2, 18, 24) and castles (21, 30): 150943 to 859679 pixels. Rooms one screen high in the level tried: dark forest (1), cabin (10).
  **The held-out lines are not enough:** in the fair the rows beyond the picture are tiles the console never shows (the pictures show coloured blocks). So each kind is looked at as pictures before it
  is switched on. Switched on: **jungle** (128, 151-156): `memory: 2 plays, 0 failed`, sides 0 of 1449678 differ, `hud` 0 wrong, hold 0 of 26984448 and 0 of 44974080 (levels 128, 151). Not yet:
  everything else; the holds (the swimming levels) need the room in perspective carried on by its own slope, which is not built.
