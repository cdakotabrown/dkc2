# Decisions
## 1. C and a PC port; no stage editor. Work goes on without questions, up to eight agents   2026-12-23, by the user
## 2. A translated program in which readable C replaces routine after routine                  2026-12-23, by the lead
Question: recompiler or hand-written C (kit/3-pc-program.md)?
Decided: both. tools/recomp.py translates everything that is decoded and is the parity mode, exact to the clock; readable C in c/ replaces routines one by one.
Because: the game is large (147 KB of code), the user wants C *and* a program that plays. The program is complete from the first day, and every C routine is compared with the original while the game is played
(pc/src/native.c), without recordings.
Would change it: C that has to wait for a frame in the middle.
## 3. The C runs without console timing                                                         2026-12-23, by the lead
Readable C takes no console time, so with it the game does not lag. Parity mode (`--parity`) runs the translated code alone and is what is compared with Mesen2.
## 4. LakeSnes (MIT) is the sound CPU and sound chip; the licence is in pc/3rd/lakesnes           2026-12-23, by the lead
## 5. The assets are taken out of the ROM once, as Umihara Kawase does it                       2026-12-24, by the user
At the first start the program writes what it needs as ordinary files into `assets/` and from then on reads only those: no ROM, and no copy of the ROM, is needed or kept. No mods and no editor were asked for.
Order (by the lead): first all data the program reads, in plain files where the format is not known yet; then PNG, WAV and JSON for each format as it is understood.
## 6. What Enhanced gets                                                                       2026-12-24, by the user
All of the list the lead offered: fast forward while a key is held, retry the level with one key, rumble (off at first), separate volume of music and effects, no sprite limit (a switch), less button delay, wide view.
Because: the user wants the comforts of a PC program ("do them all including the wide view"). Fast forward runs only while the player holds the key; nothing skips or speeds up the game by itself.
Each is a switch, and parity mode has none of them. The wide view and the button delay come last: both need the game's logic to stay as it is, and that has to be proven.
## 7. The timing of the sound chip rests partly on remembered knowledge (ACCEPTED by the user on 2026-12-25, for DKC2 and both sisters)      2026-12-24, asked by the lead
The order of the chip's 32 steps was written from memory, which very probably includes how LGPL emulators do it (pc/3rd/lakesnes/README.md). The lead's view: such timings are facts about the hardware, the code is new, and every step was measured
against Mesen2; so it is installed. Whether that is good enough for a published MIT program is the user's decision. Without it: the version before is in build/scratch/lead/before_sound, and the echo differs again.
The user, 2026-12-25: "Decision 7 is accepted for DKC2 and for both sisters." So the repaired chip stays in the published program.
## 8. The asset files hold every byte of the ROM, code included (for the user to confirm)       2026-12-25, by the lead
Question: decision 5 says no copy of the ROM is kept. The files left out the code "because the program has it as C". But the game reads its own code as data where an index passes the end of a table
($BCFA00 boxes by number, $B3D221, $B9EA58), and a scan finds no bound: 229 tables have code within reach of their index. A camera tour of level 16 then differed from the run with the ROM from logic frame 2060.
Decided: the files written at the first start hold all of it (`program/seen_running.bin`, `unexplored/empty.bin` besides the named kinds); together they give the ROM back byte for byte. They are made from the
player's own ROM on the player's computer and are in no package. `tools/check_assets.py catalogue` fails on any byte in no file, and the program refuses a table that does not cover the whole game.
Because: the original's behaviour is the reference. Would change it: the user wanting the folder to be less than the ROM; then reads outside it stay possible, and only plays find them.
A folder made by an earlier version lacks those bytes: the program asks for the ROM once more.
## 9. Frame pacing follows the display, on by default       2026-12-25, by the user after playing on Windows
Question: on the user's screen (probably 165 Hz) the game looked as if it dropped frames; the program showed 60.0988 pictures a second by the computer's clock, whatever the display does.
Decided: a setting "Frame pacing": `display` (the default) shows one frame of the game for each refresh, or each 2nd or 4th, when the display's rate is close to a whole multiple of the console's; the game then runs at the
display's pace (about 0.16 % slower on 60.0 Hz) with the sound stretched to match. `original` is the console's pace as before. Where the rate does not fit (144, 165 Hz) the program falls back to `original`; in fullscreen it
works with variable refresh and can switch the display to about 120 Hz. Never in `--parity`; the game's logic and memory stay identical frame by frame. Not wanted: blending frames.
Because: the user chose it ("match display on by default sure"). It changes the game's real-time speed slightly, which the user knows. Would change it: the user hearing or feeling the difference.
State: being built by the agent `pace`; not in the program yet.
## 10. Zoom out: more of the level at a smaller scale       2026-12-25, by the user after playing on Windows
Question: the wide and tall view fills the window at the largest scale; the user wants to see more of the level instead, with the Kongs smaller.
Decided: an Enhanced setting, off at first, never in `--parity`: the largest view the level allows, fitted into the window. How far the view can go beyond 71 pixels at the sides and 72 lines above and below
is measured first; where it cannot be shown honestly (things the game has not woken, layers without a map) it does not go further. The game's logic and memory stay identical frame by frame.
Because: the user picked it ("just zoom out from where the default zoom in the game is ... as a toggle"). State: being built (agent `tall`); docs/wide.md will have the rule.
State 2026-12-25 night (decision 10): built, with variants in `dkc2.ini` for the user to try ("build out everything and i'll try the variants later"): `zoom_follows = room | level`, `room_end = slide |
slide_both | middle` (docs/wide.md). The defaults are room and slide; which stay, and whether they get rows in the menu, is the user's to say after trying.
