# Traps that cost time
## `wai` ends at once on the title, the program sleeps to the next NMI
Cause: $4200 = $B1 with $4207-$420A = 0 asserts the timer IRQ once per frame; nobody reads $4211, so it stays. A masked IRQ still ends `wai`. The title spins in `wai, bra`.
Do: model the IRQ line, not only the IRQ. Seen in: beam position 40 clocks off, 2026-12-23.
## The pads are 0 although the replay gives buttons
Cause: the game reads $4016 once after the automatic read; a pad answers 1 there, no pad 0 and the buttons are cleared. Do: $4016 = $41, $4017 = $5C (one pad in port 1).
## C and original differ after 800 frames, each routine alone is right
Cause: invented input that depends on *video* frames. C takes no console time, so a load ends a video frame sooner. Do: input by logic frames (HASH_EVERY).
## Mesen2 calls an exec callback on `wai` for every cycle of the sleep
Do: hook the instruction before it.
## A script fails with "unexpected EOF" while it runs
Cause: it was edited while running. bash reads as it goes.
## A check passes, or waits for ever, because a log was full
Cause: pc/src/native.c kept 4096 answers of the sound CPU and 200,000 hardware writes and dropped the rest without a word: the C then read zeros, and values of later writes were not compared.
Do: a full log is a failure of the check, never a shorter comparison. Seen in: $B380F0 update_loop_sounds, levels 150 and 170, 2026-12-24.
## The last row of a picture is one frame old
Cause: line 224 was finished only when the next line began, and the picture was read before that. Do: read pictures through video_picture() (pc/src/video.h).
## A poke from a Lua script lands in the middle of a frame's logic
Cause: Mesen2's endFrame callback follows the picture, not the game; when the game lags, its logic is still running. Do: write memory at $808611, where a frame begins, and count calls, not video frames.
## "0 FAIL", but most of the files were never compared
Cause: tools/ccheck.py took an area's name for one file name. Do: read the line `files:`; a check has to say what it covered. 2026-12-24.

## A play that checks nothing: the pads froze in the file menu
Symptom: `tools/playcheck.py` said "identical" for whole levels, but each play had only about 75 fingerprints. Cause: input was advanced once for each logic frame, and the menu's frames end at a `wai` that is reached by a
branch, which was not counted as a frame's end; so the menu never got a button. What to do: input and length count the waits, a play that does not get into its level is a FAIL, and `tools/recomp.py` counts the
branches to a `wai`, too. Look at the number of compared things, not only at "identical".

## A result that the C does not name
Symptom: every call of a routine passes in `ccheck.py`, and yet a level goes another way hundreds of frames later (level 7, seed 2: $BCFF1D leaves the last compared value in A, and $B3D4AE hands it on), or it hangs.
Cause: only registers named in the NATIVE line are compared. What to do: `tools/results.py` finds them from the disassembly; `playcheck.py` fills the unnamed ones with random values.

## C that waits for the sound CPU
Symptom: the program stands still in a loop on $2140-$2143. Cause: the clock does not run during `regr8`, so the sound CPU never answers. What to do: read the port with `rd8`.

## A run stops at the `stp` at $B4B31A
Symptom: `tools/cover.py` reports levels 6 and 191 with seed 2 as stopped. Cause: the test jumps into a level, and after leaving it the map looks for a way that the place it thinks it is at does not have; the original's
code has a `stp` for that. Mesen stops there, too (`tools/pclockstep.py --scenario level:6,level:191 --seeds 2`: 2 of 2 runs identical, "the original hangs after video frame 2111 / 1667, and so does the program").
Not a fault of the program.
With real random buttons (2026-12-24) also levels 30 and 190. Mesen and program stop in the same frame in level 190 seed 5 and level 191 seed 3 (`tools/pclockstep.py --seeds 3-8 --frames 2600`: 18 of 18 runs identical); for level 30 no
run in Mesen has reached it: probably the same.

## "PASS", but the branch with the fault never ran
Symptom: the lead planted faults in two branches of routines that were PASS, and no check noticed them. Cause: ccheck.py counts routines; a branch that no play reaches is only read, never compared.
What to do: `tools/ccov.py` lists the lines of the C that no comparison has run. Rare branches need other levels, `--replays`, a routine compared alone by its name, or things placed beside the Kong.

## Invented values never reached the battery memory
Symptom: a fault in the copying of saved games (`copy_file`) was not noticed. Cause: ccheck invented values only for work memory, and a fresh save is all zeros, so everything copied was equal. Now battery memory is
invented as well. A routine that only acts in rare states (`move_ship`) also needs a high `--samples` / `--fuzz`.

## A failure "more answers of the sound CPU than can be kept"
Cause: rehearsals with invented values moved the sound CPU ahead of the clock, the clock was set back afterwards, and the next real call then waited for a sound CPU that would not run. Now a rehearsal only looks at
the ports (`apu_port_peek`). 2026-12-24.

## A frame number that no longer means the same frame
Cause: `build/logic_done.json` is made anew with the disassembly; what counts as a logic frame can change by one or more. What to do: do not copy a frame number from an old note. Look the frame up again, and show that a
program with a fault put in does fail there.

## Coverage of the C is suddenly 0
Cause: `tools/ccov.py build` empties the counts. What to do: build once, then do all runs, then `show`. 2026-12-24.

## A routine "0 calls", though it surely runs
Cause: while an outer routine is being compared, routines inside it are not counted as calls. What to do: compare the inner one alone, or look at the coverage of its lines.

## "0 NFAIL", but nothing was compared
Cause: a run that breaks off, or that stops in the first compared routine, prints no difference either. What to do: read the number of comparisons in the last line; 0, or a run counted as broken, is no pass.
Seen with the kernel's start: $8084F2 pushes two addresses and runs through $8084F8, $808591 and $8085B9 in a chain, so the first two never return to a caller there. A NATIVE line on them swallowed the whole game.

## The random plays were not random
Symptom: every check passed, with every seed; the coverage did not grow with more seeds. Cause: tools/lua/random_input.lua and pc/src/main.c took `% 4` of a generator modulo 2^31, whose lowest two bits repeat every 4
draws. With RIGHT there are 12 draws per choice, so one fixed set of buttons was held for the whole play: with seed 1, 5, 9 it was X + Up, and the Kong stood at the start. 8 seeds: 1 set of buttons each; repaired: 263-295.
What to do: `state >> 16`; and look at what a test presses (count the different pads in a recording) before counting its passes. Repaired 2026-12-24 16:55: **results of random plays from before that count only for standing still.**
Recorded scenarios (tools/lua/steps.lua: bonus, boss, team, contest, ending) had a generator of their own that was right.

## The packaged Linux program hangs at its start
Cause: gcc 15 compiles as gnu23, where `strtol` in the source means `__isoc23_strtol`; a wrapper for old glibc versions (packaging/linux/old_glibc.c) then calls itself for ever. What to do: compile that
file with `-std=c11`; an `#error` guards it. 2026-12-24.

## A run that died is counted as "0 routines"
Cause: `tools/ccheck.py` prints a program that crashed as a run without routines, not as broken. What to do: a count of 0 routines is a failure of the run; read its output. 2026-12-24.

## A parity run differs once in the pad bytes ($0502/$050E) and never again
Cause: `tools/pclockstep.py` wrote the replay as `build/lockstep/<scenario>_<seed>.replay`, without the hash of the settings that the log's name has. Two runs of the same scenario and seed with other settings
overwrote each other's replay (seen with `random`, seed 3). What to do: repaired 2026-12-25 (each run plays its own copy and then puts it under the shared name); still, do not count a result that came while a
second run of the same scenario was recording.

## A routine that leaves by a jump (`NATIVE(..., JMP)`, `leave_to()`)
- A leaving place that reads a register must stand in `LEAVE_AT` (pc/src/native.c) with what it takes; a sleep's last instruction is a leaving place without registers. `leave_to($80AB76)` passed the comparison,
  but with poisoned registers (`NATIVE_POISON`) every level play hung, reported as "time limit".
- The comparison runs what a leaving routine calls as the original's code, so the callee's `ASSUME`s are not seen: repeat them on the caller's NATIVE line.
- Call with `original_at` and the real call site: an invented pointer can read or send the stack, where a made-up return address differs.
- A frame routine compared at moments of other screens fails in one OAM byte: it starts the sprites' DMA that the frame before prepared ($808CAC). State that channel as an `ASSUME`.
- "the C: stp executed at $B4B31A" came for a routine whose callee may leave, too, when it was reached through `original_at()`; called directly (`call_near(at); f(); returned_near();`) it passes. Why: open.

## `lda $C18B,x` with a 16-bit index does not wrap in its bank
Past $FFFF it reads on in the next bank; so does `lda [$32],y` past the end of a bank ($FD into $FE in the race). C that wraps inside the bank differs on invented values. 2026-12-25.

## Faults for a test planted in the tree
Symptom: `tools/playcheck.py` reported frame_swamp $80D830 leaving at the wrong place; it went into the list of open faults. Cause: an agent had planted a fault in the tree for its own test. What to do:
plant only in copies (build/scratch/lead/faults.sh does that).

## `make -n` changes a build folder
Cause: `make -n pc PCB=x AREA=y` still runs `$(shell tools/stage.py ...)`, which copies the newly published sources into `x/s`; the program in x is then older than its sources, and tools that read `x/s`
describe routines the program does not have. What to do: dry runs on a copy; rebuild before a run that counts. 2026-12-25.

## `tools/check_assets.py plays` without `--replays ""`
It plays all recorded scenarios besides the levels named, and prints nothing until the end: two runs of the lead ended at their time limit without a line. For a piece, give `--replays ""`. The test `upgrade`
needs `--old` to be a program from before the asset files (build/before_assets/dkc2). 2026-12-25.

## `tools/results.py`: known false alarms
A jump to a routine that never returns is followed as if it returned (leave_by_pause, open_map: "read: Z"); `bit` with memory counts as a read of A even if only N or V is used after it; it knows no paths
(a carry that is always set before the reader). The table of `jsr ($B9CC,x)` at $BBBB72, $BBBB84, $BBBBA7, $BBBBDD, $BBBCE6 ($BBB9CC, 16 words) must be in cfg/jump_tables.txt, or `animate` and four routines of the car are named falsely.

## "First start" finds a ROM although none was given
Cause: the window program takes a ROM lying beside it, and a link `rom.sfc` lay next to the test program; the first-start test failed and the next one hung. What to do: copy the program into an empty folder
before `tools/check_window.py`. Also: a queue that skips pieces by name must not use a name twice. 2026-12-25.

## The program from asset files differs from the one with the ROM only in rare plays
Symptom: a camera tour of level 16 differs from logic frame 2060; ordinary plays are equal. Cause: the game reads its own code as data where an index passes the end of a table that is followed by code; the
catalogue left out code. What to do: never leave ROM bytes out of the files by kind (docs/DECISIONS.md 8); `tools/check_assets.py catalogue` fails on any byte in no file. 2026-12-25.
