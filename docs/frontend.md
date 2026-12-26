# The window program (`dkc2`)
Code: pc/src/sdl_main.c (window, picture, sound, pace, battery memory, checkpoints), ui_menu.c (menu, start screen), ui_input.c (keys, controllers), ui_draw.c and ui_font.c
(drawing, own lettering), ui_states.c (state files), ui_files.c (files, ROM search, PNG), settings.c (dkc2.ini), savestate.c (the machine as bytes), rewind.c,
ui_extra.c (screenshots, the look of a TV, saving by itself, the window's place, screen saver), ui_play.c (retry, rumble, sound while the game runs faster).
Build: `make window PCB=build/frontend AREA=frontend`, linked by pc/window.mk against SDL2. Check: `tools/check_window.py`.

    dkc2 [ROM] [--fullscreen] [--folder PATH]

For developers: `--enhanced` (the other timing model, pc/src/profile.h), and with it `NATIVE=1` (readable C in place of translated code, native.h). Without them it runs the translated code with the original's timing.

## The player's files
1. In the folder given with `--folder` (or `DKC2_FOLDER`).
2. Else beside the program, whenever one can write there. Both packages are archives that the player unpacks into a folder of their own (Windows: the ZIP; Linux: `tar xf`, then `dkc2/dkc2`),
   so this is the case for both.
3. Only if the program's folder cannot be written (a copy installed read-only): the system's usual folder (SDL_GetPrefPath; on Linux `~/.local/share/dkc2/`, on Windows `%APPDATA%\dkc2\`).

**Files from before move to the program** (`move_to_program` in ui_files.c). Versions until 2026-12-25 went on using the usual folder once it held files. Now, in case 2, if the usual folder
holds files of the program (dkc2.ini, dkc2.srm, dkc2.srm.bak, dkc2.sfc, states, assets) and the program's folder holds none of its own (dkc2.ini, assets/contents.txt, states, dkc2.srm.bak),
everything in the usual folder moves over at the start, once: settings, battery memory, states, the assets folder, screenshots, the log, and whatever else lies there.
- Everything is copied to `dkc2-moving/files` beside the program, each file flushed to the disk and read again and compared with the one it was copied from. Then the file `dkc2-moving/complete`
  with the names is written (under another name first, then renamed). Then each thing gets its name beside the program by a rename; then the old ones are removed, the usual folder itself if it
  is empty, and `dkc2-moving` last. The player reads "Your files from earlier versions are beside the program now".
- A start that finds `dkc2-moving` without `complete` throws that copy away and begins again; one that finds it with `complete` goes on where the last stopped. So after a kill at any moment
  the old set is whole (until the last rename) or the new one is (from then on), and the next start finishes the move.
- If the copy fails (no room, a file that cannot be read), the copy is removed, the player reads "Your files from earlier versions could not be moved to the program. They are still in ...",
  and this once the game runs from the usual folder. The next start tries again.
- Nothing beside the program is ever replaced. **If both places hold files of the program, those beside the program count and the usual folder is left alone**, for good: the program says nothing
  about it. If only a single name is taken beside the program (a `dkc2.srm` of an emulator, a `gamecontrollerdb.txt`), that one thing stays behind in the usual folder and the rest moves.
  The player is told once, at that start: "... are beside the program now, but not dkc2.srm, the game's own saves: a file of that name was here already. The old one is still in ...".
  The line stands at the bottom of the picture for some seconds, as all the program's lines do (and in the log); a later line of the same start can take its place.
- Links and other things that are neither files nor folders are not followed: with one of them in the usual folder nothing moves, as when the copy fails.
- An old `dkc2.sfc` in the usual folder (the copy of the ROM that versions before the asset files kept there, docs/assets.md) moves along like the rest and then stays beside the
  program: there it is the player's file, and the program removes no ROM beside itself.

Checked on 2026-12-25 (`tools/check_window.py files_fresh files_moved files_both files_closed files_move_killed`, the program built from these sources with the published rest): a first
start leaves all 713 files beside the program and nothing in the usual folder; 716 files and 17 folders of an earlier version (assets, settings, battery memory, a state, files of the player's
own, an empty file, an empty folder) are beside the program afterwards, byte for byte, and the game goes on from the battery memory and the state with the memory it has in the old place;
files in both places: the usual folder is untouched; a closed program folder: the usual folder is used; a link: nothing moves; killed at 25 of the 752 steps (22 times the old set was whole,
3 times the new one) and no room at 6 steps: the next start ends with all beside the program. dkc2.exe under Wine: the first three. Three faults put into copies were noticed (state files
not copied; a byte of each copy changed and the comparison left out; the old ones removed while the names are given). Not tried: real Windows, a usual folder on another disk than the
program (the copy is made for that case; the tests have both on one), a virus scanner holding a file.

For the tests: `DKC2_MOVE_STOP=n` ends the program at the n-th step of the move, `DKC2_MOVE_FULL=n` has no room from the n-th step on; with `DKC2_LOG` the program prints the number of steps.

| file | what |
|---|---|
| assets/ | the game's pictures, sounds, levels and tables, made from the ROM at the first start, checked at each start (docs/assets.md) |
| dkc2.srm, .bak, .damaged | the battery memory (2048 bytes, as other emulators write it); how it was at the last start; one that was damaged |
| dkc2.ini | settings, plain text; comments, order and unknown lines stay |
| states/quick.state, slot-1 to slot-6.state, before-loading.state | saved states |
| states/when-you-quit.state, level-1 to level-3.state | what the program saves by itself |
| screenshots/dkc2-0001.png ... | F12 |
| gamecontrollerdb.txt | if the player puts one there or beside the program: SDL's list of controllers, read at the start |

Each is written under a new name (`.new`), flushed to the disk, then renamed. A program killed at any moment leaves the old file or the new one.

## The ROM
Needed only as long as there is no whole `assets` folder; no copy is kept. Path as argument, else any .sfc/.smc beside the program or in the player's folder, else the start screen (file dialog, or drop it
on the window). Wanted: USA 1.1, SHA-1 69d0f91bfd05837b44023e33a6699aa28fca19cb;
a copier's 512 bytes in front are taken off. Anything else is refused with a sentence that says what it seems to be.

## Time and sound
- The pace is the console's, 60.0988 pictures a second by the computer's clock, unless "Frame pacing" lets the display set it (below). With vsync and the console's clock a display
  that is too slow loses pictures; the game does not slow down.
- Waiting for a picture's time (sdl_wait.c): asleep until a little before it, awake for the rest. "A little" is 1.5 times the worst a sleep has overslept lately, 0.5 to 4 ms. On Windows the
  high-resolution timer is used if there is one (Windows 10 1803 and later); SDL 2.32's own SDL_Delay is Sleep in whole milliseconds.
- Without vsync a picture is handed over a fixed while after its frame began (`wait_to_show`: a little more than the work has taken lately, at most 8.3 ms), not as soon as it is drawn, so the
  pictures follow each other evenly. `steady_pictures = off` in dkc2.ini (no menu entry) hands them over at once, as before 2026-12-25.
- At the start a thread reads the whole program into memory once (`wait_warm_up`), so that no frame waits for the disk when code runs for the first time.
- Sound: 32040 Hz from the sound chip, resampled with a cubic curve. The amount waiting in the device is held steady by making up to 0.9 % more or less, because no sound card's clock is exactly ours.
- In the background the game stops (can be switched off).

## Frame pacing
Setting `frame_pacing` (menu: Video), `display` (the default, decided by the user: docs/DECISIONS.md) or `original`. Code: pc/src/sdl_pace.c. Never with `--parity`.

- `original`: 60.0988 pictures a second by the computer's clock, always. A display of 60.00 Hz then cannot show one picture in about 600 (every 10 seconds), one of 59.94 Hz one in 380.
- `display`: one frame of the game for each picture of the display, or for each 2, 3 or 4 of a display of about 120, 180 or 240 Hz. No picture is left out or shown twice. The game runs at the
  display's pace: 0.16 % slower than the console at 60.00 Hz, 0.26 % at 59.94 Hz. The sound is made at that pace (`pace_speed()` in the resampler, changing over about a second), and half a picture's
  worth more of it is kept waiting, because a picture that misses its turn waits a whole one of the display's.
- It applies only where it fits: the display's measured rate divided by 1 to 4 is within 1 % of 60.0988. Every mode called 60, 120 or 240 Hz is well inside, nothing else in use is near (72 Hz: 20 %;
  a third of 165 Hz: 8 %); 1 % is 0.6 seconds a minute and a sixth of a semitone. Otherwise (75, 144, 165 Hz; a rate nobody tells; a vsync that does not wait) the program goes on with the
  console's clock by itself, and the menu's line under the setting and the timing log say why.
- The rate is measured, not believed: SDL tells whole numbers (59.94 Hz is "59" or "60"). With vsync on and the clock still setting the pace, 120 hand-overs are timed (2 seconds); how long one of the
  display's pictures is follows from their sum. A hand-over that takes next to no time means that nobody waits for the display. While the display sets the pace, every hand-over is watched: one that
  comes through at once is made to last its time by the clock, and if more than 5 % do so, or more than 25 % miss their turn, the clock takes over again and the display is measured anew later
  (four tries). The window on another display, or another mode: measured anew.
- With `display` in use, vsync is on whatever the setting "Avoid tearing" says; when it does not fit, that setting counts.
- The game's logic and memory are the same frame by frame; only when a frame happens differs. Fast forward shows one frame in so many, each for a display's turn; rewinding, freezing, single frames,
  the menu, less button delay and the wide view do not know about it.

**Displays of 144 or 165 Hz** (no whole multiple). In a window nothing can make 60.1 pictures a second even on them: each is shown for 2 or 3 of the display's (165 Hz: 2-3-3). What the program does:
the console's clock, pictures handed over evenly. Two ways out, both for the player to try, none seen by us:
- *Variable refresh (G-Sync, FreeSync).* SDL 2 has no call that tells whether a display follows the program, and none to ask for it. What the program does is what such a display needs: with vsync off
  it hands over a picture every 16.64 ms, evenly. Whether the display then follows is decided by the driver's settings (for windows without a frame, as our fullscreen is, it must be allowed there).
- *`fullscreen_rate = game`* (menu: Video, "Display rate in fullscreen", off at first): in fullscreen the display is switched to its highest mode of the desktop's size that is about 1 to 4 times the
  game's rate and not above the desktop's (165 Hz: 120, else 60), and back when fullscreen ends (SDL does that). Then `display` pacing applies. Off at first because the screen goes dark while it
  switches, windows on a second screen may move, and it could not be tried here.

## Timing log
Setting `timing_log` (menu: Game), off at first. Code: pc/src/sdl_log.c, ui_log.h. It writes `dkc2-log.txt` into the player's folder, beside dkc2.ini; the log of the start before is kept as
`dkc2-log-before.txt`. No name of a person, a device or a folder is in it.

- At the start: when the program was built, SDL's version, processors, memory, how exact a sleep is, and what the program was told: displays with size and rate, window, renderer, vsync, sound
  device's rate and block, the settings that matter, and the sentence about the pacing in use. Written again whenever any of it changes.
- One line for each picture that was left out, whose wait ended more than 1 ms late, that followed the one before after more than 24.1 ms, or that cost more than 10 ms of work: time, picture, frame,
  where the game was, and how long each part took: `game` (uploads, logic, sound chip, the lines sent meanwhile), `after` (from the end of the logic to the end of the picture; with less button
  delay the copy and its picture), `rewind`, `save` (saving by itself, battery memory), `copy` (taking the picture), `sound`, `draw`, `show` (SDL_RenderPresent; with vsync the wait for the
  display), `sleep`, `spin`, `keys` (events), `log`. A line for each gap in the sound. At most 40 lines in 300 pictures; the rest is counted.
- Every 300 pictures a summary: shown, left out, late, pictures in which the game's own logic did not end (it lags or loads, as on the console), mean and longest time of each part, how many
  pictures cost more than an eighth, a quarter, half of a picture's time (a computer 8, 4, 2 times as slow would be late with them), the shortest and longest time from one picture to the next.
  Without vsync also, worked out and not seen: how a display of the told rate that takes the newest picture each time would have shown them.
- Cost: about a dozen readings of the clock for each picture; the file is written right before the program waits, and that time is the part `log`. Off: one test of a variable at each place.
- It cannot see what the system does with a picture after SDL_RenderPresent.
- The older `late` of DKC2_LOG's last line counted the pause in the background (one for every 140 ms the window was not in front); since 2026-12-25 it counts only pictures that came more than four
  pictures late. Its "ms were our work" was the wall clock on Windows (`clock()`); it is processor time now (`work_ms`).

Checked by `tools/check_window.py timing_log` (none while off; names the picture a test kept waiting for 70 ms and the late ones behind it; no folder's name; the log before is kept; the menu
begins one; a play with it is the same play: 1230 frames of logic, 1688 pictures, 1700 pieces of sound) and `frame_pacing` (pretended displays of 59.94, 60, 75, 120, 144, 165, 240 Hz, a vsync
that does not wait, `--parity`; the same game with the display's pace and the console's: 1280 frames of logic, 1738 pictures, 1750 pieces of sound; fast forward, freezing, single frames,
rewinding, the background and the menu with it; the mode asked for in fullscreen for five pretended lists of modes). A pretended display (`DKC2_DISPLAY_HZ`) keeps the program waiting as vsync
does; it is no display. Faults put in on purpose were found: no line for late pictures, a folder's path in the log, a limit of 30 % instead of 1 %, the background's pause taken for the display's doing.
**Seen by nobody:** any of this on a real display. Whether Windows keeps the program waiting for the display on the user's screens, what a 165 Hz display does with it, variable refresh, the
switch of the display's mode in fullscreen (only which mode would be asked for is tested), the high-resolution timer on real Windows (under Wine it is taken).

## Checkpoints
States, rewinding, the menu and reset happen only at the `wai` that ends a frame of logic (`checkpoint_hook`, timing.c). In the original's timing that lies in the middle of a picture,
so the first picture after a load is only half there and is not shown. A level loads for 100 to 250 pictures without a checkpoint: a key pressed then acts at its end.

## Saved states
File: 12 bytes "DKC2 state\r\n", version, CRC-32 of the rest, size, time, small picture 128 x 112 RGB, then the machine (savestate.c: a table of fields with fixed widths, little-endian, the sound CPU behind them).
Checked before anything is touched: magic, version, size, checksum, then the values the program would use as an index or a time. `state_unlisted()` looks for members of the console's memory that the table lacks.
- **Loading never changes the battery memory.** It belongs to the player, not to the moment; an old state cannot bring back an old save.
- Loading puts the present moment into "Before loading" first.

## Saving by itself
Switch "Save by itself" under Game, normally on. All of it is in Load state and never touches the battery memory.
- **At the start of each level**, the last three. Seen in the game's memory (docs/kernel.md): frame routine $20 = $8608 and mode $24 = $8819 (a level runs), $05FB = 0 (no demonstration), kind $0515 = 0 or 3 (level or boss, no bonus room),
  and the map or the title was there since the last one, so another part of the same level does not count. It waits until the picture is bright ($0512 = 15), at most 240 frames of logic. The same level again (`$D3`) replaces its first try.
  The new file is written first, then the older ones move on by renaming; a full disk costs none. These are not flushed to the disk, so that the game does not falter: after a power cut the newest may be damaged (then it is refused), the others not.
- **When the program is closed in the middle of a game** (level, map or somebody talking there): "When you quit". While something loads, the program first runs on unseen until there is a checkpoint outside of it, at most 900 pictures.
  `stopped = on` in dkc2.ini makes the next start ask "Go on" or "Start from the title". Closing the window at that question leaves it for the next start. "Go on" runs unseen and as fast as possible to the first checkpoint (about 170 pictures) and loads there.
- Not a game: logos, title and its menus, demonstrations, game over, endings.

## Freeze
P or Pause stops at the next checkpoint, N goes on by one frame of logic, P lets go. No sound while it stands and for single pictures. A state loaded meanwhile runs two frames, because its first picture is only half there. The menu, rewinding and saving work.

## Fast forward
While Tab or the right trigger is held, the game runs 2 to 10 times as fast (setting, normally 4). Every frame is calculated as always, only one of so many is shown and waited for. The sound chip runs on; of its sound the first 50 ms of each stretch are played, blended into
each other over 10 ms, so the pitch stays and what waits in the sound card stays the same. When the key is let go, the last piece is blended into the present sound. If the computer cannot do so many frames, the game runs as fast as it can.

## Retry
F2 or pressing the right stick: back to the first checkpoint of the level, a state in memory. It has everything of that moment (lives, bananas) except the battery memory. It belongs to one attempt: after the map, after the title and in a state from another attempt there is none
until the next level begins; a state made in the same attempt keeps it. Bonus rooms and other parts belong to the attempt they were reached in. Rewinding leads across a retry back to the frames before it (rewind.c, `jump`); the two frames behind the jump are left out,
because their pictures cannot be made whole.

## Rumble
Off at first. After each frame of logic the program looks at the memory (docs/player.md): state (+$2E) of the active Kong ($0593) and the other one ($0597): $05 a life is lost, $24 a Kong is lost, $59 thrown back; the ridden animal $6C goes in the same frame in which the Kong begins
to blink (+$14 of its block $0595): the hit took the animal; standing on the ground (+$1E bit 0) at least 176 pixels (+$0A) below the highest point since it last stood or rose (+$24). For two players as a team both controllers shake, in a contest the one whose turn it is.
The 176 is chosen, not taken from the game: of 42 landings in two plays 40 came from 0 to 149 pixels (36 of them from 60 to 99, an ordinary jump), one from about 460 and one from about 1120.

## Music and effects apart
The sound chip has 8 voices, and the tune and the effects share them. The game's sound program (docs/sound.md) has 16 channels, 0-7 the tune, 8-15 effects; channel 8 + n plays on the same voice as channel n and keeps $01E0 + n at 1 from before its first note ($1116) to after its last
($0B37). As long as it is 1, the tune's channel n goes away at $08F1, before the only place that keys a note on ($097B). So this flag at the moment of the write to KON says for certain whose note it is, and it stays that until the voice's next one.
Beside the chip's sums, dsp.c adds up the effects' share, with an echo of its own of the same length and filter; only the finished sample is put together anew: (whole - effects) x music + effects x effects' volume. The echo buffer in the sound memory and the registers stay what they are.
At 100 % and 100 % the chip's sample goes out untouched. After a state is loaded, the echo that still sounds counts as the tune's. Where the sound CPU has written into the echo buffer (another song), the effects' share is forgotten.
Measured: in 2600 pictures each of levels 3, 9, 12, 21 and 107 every note (8,517) was keyed on at $097B, and the flag agreed with the channel number (X register) each time. With all voices counted as effects (`DKC2_EFFECT_FLAGS=0768`, eight bytes of the sound program that are not 0; only for tests), effects at 0 % leave at most 2 of 17303: so exact is the second echo.

## No sprite limit
The console draws at most 32 sprites and 34 tiles of 8 pixels on a line. "No sprite limit" draws the rest, too, in the order the chip would (video_beam.c): sprites after the 32nd behind the others, tiles after the 34th in front. Nothing the game can read depends on it: $213E always
says "no overflow" in this program (bus.c), whether the switch is on or off.
Seen in 3000 pictures of each of the levels 0-143 (random buttons, seed 1): it shows only in 97, 107 (smoke of the captain's gun) and 117 (the number and the counter in front of many stars), 10 to 21 pictures each: figures cut on a few lines are whole. No place was found
where the game uses the limit to hide something. Bonus rooms and levels that such a play does not get far in were seen only at their beginning.

## Look
Sharp, Whole steps, Smooth, Scanlines, CRT. The last two darken each line's lowest row by 45 or 55 % and need a picture at least twice the console's height, otherwise they look like Sharp. CRT also has coloured stripes and a glow in bright parts.
The screenshot has the console's own pixels (256 or 512 x 224) without any of it; with the wide view all that is shown, 342 or 398 x 224.

## Wide view
Setting `wide_view` (menu: Video), `4:3` or `window` ("Fill the window"; `16:9` of older files is read as `window`), normally 4:3; `--parity` never has it. The view's size follows from the window: `view_wanted()` in `sdl_main.c` (the console's picture as large as fits; what the window has more, to the sides or above and below, shows more of the level: up to 71 pixels at each side and 72 lines above and below; 342 x 224 on a 16:9 screen with the TV's pixel shape, 398 x 224 with square ones, 256 x 368 on a screen turned upright). The rule, where the view does not grow, and what is checked: docs/wide.md. `frontend_vblank()` gets the picture from `early_wide_picture()` (`w`, `h`, and where the console's part is: `left`, `top`); F12 saves all of it (`window_whole_lines()`), the small pictures of states show the console's part.
The small picture of a saved state shows the console's part, so it looks the same with both settings and states can be exchanged.

## Window
Size, place, maximized and fullscreen are in dkc2.ini (`window_x`, `window_y`, `maximized`, `fullscreen`). At the start the window goes to the screen that shows most of it, wholly inside its usable part, the title bar, too; if none does, to the middle of the first screen.
A place is noted only when somebody moves the window, not where the system put it, because some systems report that shifted by the frame. Fullscreen or maximized on another screen: a place in the middle of that screen is noted.
The screen saver is off while the game runs and allowed in the menu, in the background and when frozen.

## Controllers
Select and Start held together for half a second (30 pad reads) open the menu, because the system or Steam often takes the Guide button. If a controller in use is unplugged or its battery dies, the menu opens; in use = it gave the last input, or was touched in the last 20 seconds.
Plugging in works at any time.

## Rewind
Hold R or the left trigger. The newest state is kept whole, each older one as its difference to the next, with every pad read between the two, up to 64 MiB. A step back loads the state two checkpoints before the wanted one and runs up to it with the recorded
buttons, so that the picture is whole. On arrival the machine is compared with the history (`rewind_wrong`, must stay 0). If a replay needs more pad reads than were recorded, it is given up and the player has the game back as it stands.
The battery memory is not rewound. Across a level's loading a step takes longer, because the loading is run again.

## Less button delay
Setting `less_delay` (menu: Game). Code: pc/src/early.c, early.h; it works only with the original's timing, and `--parity` switches it off whatever the setting says.

On the console a button shows in the second picture after it was read: read as the blank begins, worked out while one picture is sent, uploaded in the next blank, seen in the picture after that. All of that picture is decided
when the logic is over. So at line 224, at the next instruction, the program copies the machine, lets the copy go through the blank and one picture, and puts the machine back. `frontend_vblank()` gets the copy's picture
(`early_picture()`) where it would have got the present one, which is then not drawn at all.

- The copy is the same translated code with the same clock: late uploads, HDMA, fades, loading and lag come out as they will. In a frame that lags the copy shows what the console shows: the old picture.
- The copy never gets new buttons, is not heard, and does not run the front end's hooks. The sound CPU does not answer it.
- When its code asks for the buttons of the coming frame, the copy's CPU stops, and beam and HDMA finish the picture. If the picture is still switched off then, it goes on with the buttons as they are until the picture is on:
  Game Over asks first and switches the picture on afterwards.
- Saved states, rewinding, menu, reset: nothing of the copy is in a state. The first picture after loading is a whole one, so it is shown.

**Where the picture is not exactly the console's next one**

| what | why | how it looks |
|---|---|---|
| levels on deck (measured: 3, 4), the island map | the coming frame's logic writes the tables of the sea while the picture is sent; that has not happened yet | single lines of the sea one pixel aside |
| a scene ends | the logic switches the picture off in the middle of it; ours is still whole | one picture |
| loading, about 13 blanks from switching on into a level | one DMA lasts from line 224 into the blank: no place for a copy | the picture stays; the console had a new one in 1 of them |
| the players' menu | the console itself shows the cursor in the picture being sent | nothing to gain |

A button whose effect takes the game longer (title, map) is still one picture sooner than on the console.

Checked by `tools/check_early.py`: `same` (memory, sound and pictures of whole plays at every blank), `press` (in which picture a press shows), `cost`; and by `tools/check_window.py less_delay`.
Numbers of 2026-12-24, buttons that vary (about 105 changes a play):

- 30 levels, one for each upload program, two plays each: at 192060 blanks memory, sound CPU and sound equal, 0 differences. 183520 pictures are exactly the console's next one, 7357 lack what the coming logic changes while the picture is sent,
  213 lie at a change of the buttons, 906 stayed because no copy was possible. No block of 16 x 16 pixels is off by more than 8 of 255 in brightness. (Level 27 with odd seeds is left after 132 blanks: too short to count.)
- 66 recorded plays (map, shops, bosses, bonus rooms, file menu, endings; many hold their buttons still): 197851 blanks, memory and sound equal; 183033 pictures the next one, 13354 without the coming logic's changes, 1278 stayed. Music test: three pictures
  of the scrolling file menu look different, because the button moves the menu in the picture being sent.
- A press shows in the first picture instead of the second in levels 3, 8, 40 and 97; file menu 2 -> 1 and 5 -> 4; title 5 -> 4; island map and world map 3 -> 2; players' menu 4 -> 3, its cursor 1 -> 1.
- Cost: about 0.15 ms of processor time for each picture (1.42 -> 1.57 ms in level 3); a picture has 16.6 ms.

`early_go_on` (no setting, for tests) lets the copy work on into the coming frame as if the buttons stayed as they are. That gives the sea of the console, too (other pictures: 219 of 192060), but shows guesses when a button changes.

## Two players
Port 2 has a pad (`snes_pad2`) while a second controller is connected or player 2 has a key. It is not part of a state; it is set again at each pad read. "Swap the controllers" gives a single controller to player 2.

## What was tested
`tools/check_window.py` (51 tests, `--list`; `--old PROGRAM` compares with an older version, `--wine PREFIX` runs dkc2.exe; needs the program and dkc2_headless beside it) plays with scripts, without a display, on SDL's offscreen, dummy and software drivers. The pictures of all pages at 400 x 300, 896 x 672, 1920 x 1080
and in fullscreen are left in `build/frontend/check_window/shots` (not in git: they show the game).

- Start and files: eight kinds of wrong file, ROM as argument, dropped, beside the program, with a copier's header; a folder that cannot be written; settings by hand and damaged; each setting after a restart.
- Killing the program at every step of writing a state, the settings, the battery memory leaves a whole old or new file; of writing the asset files, a whole folder or none; the same with a full disk.
- States loaded in a new process: every checkpoint's memory, every picture and every piece of sound as in the uninterrupted run. Left out: the half picture right after loading (never shown) and the first piece of sound (part of it can be from before the load).
- Rewinding with buttons that depend only on the frame's number: each frame played again is the frame it was.
- Damaged, cut and foreign states are refused; made-up ones with a right checksum are refused or played, never a crash (also with the address and undefined-behaviour sanitizers in pc/src and LakeSnes, not in the translated code).
- The same work memory as dkc2_headless at three moments.
- Each comfort above, and a play with all of them switched on and used: memory, pictures and sound of each frame as in the older program without them. Killed at every step of saving a level's start. Twelve invented sets of screens.
- `pace` and `sound` measure real time. On a busy computer the sound has gaps when the program is not run for longer than the delay lasts, so each measurement may be tried four times and tells every try.

Faults put in on purpose were found: battery memory loaded with a state, a member missing in the state, sound CPU or palette not restored, pad reads cut off at 12, no checksum, writing without the second name. For the comforts and the five additions (fast forward, retry, rumble, volumes, no sprite limit) 34 more, at least one for each of their tests.

## Not tested
A real display (vsync, fullscreen on several screens, high-density screens), a real controller (SDL's virtual ones were used), sound by ear, the file dialog, "Open the folder", macOS, and Windows itself: dkc2.exe is made with MinGW and passes the tests of the comforts under Wine, without a display.
Whether the pictures are the original's is the business of docs/PORT.md, area video.
