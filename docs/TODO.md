# What is left to do
Rewritten 2026-12-25 after the round of that night (rest1, rest4, wide, assets, checks, enemy, fixes: all accepted, merged, published). Numbers with their command: status table of CLAUDE.md,
build/handoff/lead.md. The list of 2026-12-24 is kept below, ticked off.

## Open now
- [ ] `make test-long` (149 checks, about 7-8 hours at 2 at a time) has never run whole.
- [ ] Lines of C that no comparison has run: docs/coverage.md (from the short list only: 18894 of 27150; the areas' own documents have the larger runs). Routines only ever FORCED or NODATA are listed in each docs/<area>.md.
- [ ] Never noticed by a planted fault and read against the listing instead: see "Checked how" in docs/shop.md, enemy.md, bank6a.md, title.md, map.md (fall_frame $B5D4A7 was never called in a play).
- [ ] A wrong return address under the object loop is not noticed (the stack below S is not compared).
- [ ] tools/stage.py should refuse a NATIVE address that is no label of build/disasm.json (today all 2518 are); fault scripts that rebuild one file do not regenerate native_table.c.
- [ ] Asset files: animations, scripts, songs, stages, things, screens stay binary; 776 pictures and 1297 tiles are grey (no colours seen).
- [ ] Enhanced: each feature is built and tested without a display; none was judged by a person.
- [ ] Real Windows, macOS, a real display, a controller, rumble, sound by ear: never tried.

## For the user to decide
- [x] LICENSE and commits: the name and no-reply address of the user's earlier public repository. First commit pushed 2026-12-25 on the user's word (public repository `dkc2`), after `make test` 19 of 19 and the audit. Each later push needs the user's word again.
- [ ] docs/DECISIONS.md 7: is the knowledge about the sound chip's timing good enough to publish?
- [ ] docs/DECISIONS.md 8: the asset files hold every byte of the ROM (needed so that the program behaves as the original): confirm, or the folder stays less than the ROM.
- [ ] May the test of the boss fights that was declined run after all?
- [ ] Publish kit/, too? (CLAUDE.md is published, the README needs its status table; kit/ is left out and excluded locally in .git/info/exclude, as in the earlier public project.)
- [ ] The random-buttons fault also stands in an earlier project's tools/lua/random_input.lua: repair it there?

# The list of 2026-12-24 (done unless said above)
## A. Still running at that moment (look first whether it finished)
- [x] **Enemies** (`enemy`): done 2026-12-24 22:40, published, renamed. Lead's check: fault in read_opponent_script caught (level 15, seed 12); `StageFrameProgram != 0x19` not caught in levels 24,36,13, read against $BEC9C0-$BEC9D3, equal. Numbers: docs/enemy.md.
- [x] From enemy's report: carry of $B8D246 (c/pmove.c:382; also $B8D25A, $B8D2C1) and of $BEF7AB, $BEF808, $BEF03D (c/enemy_move.c) is read by `beetle_thrown` ($B3A9A6 `sbc #8` without `sec`): name C. tools/results.py: `bit` counted as reading A (line 29); table of `jsr ($B9CC,x)` at $BBBB72/$BBBB84 unknown (build/scratch/enemy/results_tables.py knows it).
- [x] (done 2026-12-24 23:35, published, lead checked) **Routines that leave by a jump** (`rest1`): `NATIVE(..., JMP)` and `leave_to()` in pc/src/native.c, c/game.h. **Not published, half built in the tree**: c/game.h, c/kernel*, c/scene_frames.c, pc/src/native.*, pc/src/bus.c.
      Before publishing: the existing comparisons must give the same results as before, and planted faults must be noticed. Also the checker's wait for the sound CPU (level 13, seed 2, area player).
- [x] **Wide view** (`wide`): build/scratch/wide, docs/wide.md. Rebase on the tree, then check together with rewind, screenshots, less button delay, no sprite limit.

- [x] **Player** (`player`): checked by the lead and accepted. 2 of 4 planted faults noticed in levels 3 and 20; the places of the other two ($B8A085, $B8A4B1) read against the listing, equal.
- [x] (was a fault planted in the tree by the agent, not real) frame_swamp $80D830 in the unfinished c/scene_frames.c leaves at the wrong place (level 99, seed 77, logic frame 890); `rest1` knows.

## B. Next version for the player (closest to done)
- [x] (2026-12-24 21:20, quiet machine: `tools/check_window.py --program build/checks/dkc2 --jobs 1 sound pace`: both ok at the first try, so it was the load; first start is looked at by `assets`.) build/scratch/merge5 = the version that needs no ROM after the first start. Everything passed but `sound`, which is unsteady: 1 ok, 1 failed, where the version before had 3 ok under the same load.
      Probably the import (about 480 forced writes to disk), which this test does right before each try. To do: let the test import once and wait, compare again with merge4 (build/scratch/s7_cmp.txt); then
      look whether the sound stutters for a player at the first start only. If equal: put build/win/dkc2.exe on the desktop, keep the old one.

## C. Stopped
- [x] **Readable asset files** (`assets`, step 3): WAV, PNG, JSON, text instead of binary files. Written; patches build/scratch/as3_patches/1-4 against merge5; tree build/scratch/as3. Open: tests under Wine, my check, merging;
      build/colourwatch.npz goes along. Stays binary: animations, scripts, songs, stages, things, screens. Can be left out: the program works without it.
- [x] **One command for all checks** (`checks`): tools/check_all.py and tools/coverage.py are written, first full run in build/scratch/checks/try2.txt: 15 of 20 finished checks passed. The five:
      `sound` and `pace` (load), `results named` (17 results that callers read and the C does not name), `assets: player` (1 of 5), `ccheck` (state_on_shoulders $B89ECE, level 99, invented values; probably repaired since).
      Open: look at each of the five, plant faults (build/scratch/checks/fault.sh), Makefile patch (Makefile.patch), docs/coverage.md, `make test-long`.
- [x] **Rest of the C, banks $B3 $B6 $B9 $BB $BC** (`rest2`): done but for the modes in $BB (208 instructions, list in build/handoff/rest2.md); they need `leave_to()` (A). ObjLoop $B38007 stays the original's.

## D. After A and C
- [x] New entries and jump tables into cfg (build/scratch/rest2/tables.txt; $B4B62C, $B6AF3E, $B389F0 are in cfg/entries.d already; six bytes of data after each `jsr $B5E0A1`), then `make disasm`, `make`, tools/find_assets.py.
- [x] Repeat with bank6a_steps alone, level 96, seed 9, 5000 frames: a fault in step_thrown_back must be noticed (now only with its caller, because the disassembly does not know $B6AF3E).
- [x] The C that `leave_to()` makes possible: title, credits, frame programs ($80, 3660 instructions), map and shop ($B4, 2167), $B5 (1038).
- [x] Put build/scratch/rest2/gaps3.py (follows calls and tables; 8244 of 78776 not in C) in the place of tools/gaps.py.
- [x] Repeat with real buttons what docs/anim.md still counts from before 2026-12-24 16:55: `tools/ccheck.py "anim*" --levels all`, `tools/ccov.py`; look for the same in the other documents.
- [x] Everything once more: lockstep in all levels, all C at once, window tests, packages (packaging/make_packages.py, packaging/audit.py).
- [x] Status table of CLAUDE.md: rows 5, 11, 13, 14.

## E. For the user to decide (nothing waits for it today)
- [x] The name in LICENSE (proposal: build/scratch/release/LICENSE.proposed) and the git name and address for commits.
- [x] docs/DECISIONS.md 7: is the knowledge about the sound chip's timing good enough to publish?
- [x] May the test of the boss fights that was declined run after all?
- [x] Publish kit/ and CLAUDE.md, too? Lines that name the public repository of an earlier project stay?
- [x] The random-buttons fault also stands in an earlier project's tools/lua/random_input.lua: repair it there?
- [x] Try on the real thing: Windows, controller, rumble, sound by ear.
