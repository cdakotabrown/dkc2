# Kernel: $808000-$8090FF, $80F3BD-$80F3FF
C: c/kernel.c (random numbers, brightness, the active Kong, copies to VRAM), c/kernel_start.c (registers, clearing memory, a new game, the two Kongs of a level, missing pads).

## A frame
The game has no main loop outside the NMI. `$20` (FrameRoutine) holds what the NMI jumps to:

1. NMI $80F3C1: saves registers, switches the picture off for its uploads, `inc $2C`, `jmp ($0020)`.
2. Title, demos: $808608 sets the stack back to $01FF, sets `$20` to $F3E6, `inc $2A`, `jmp ($0024)`.
3. `$24` (ModeRoutine) is what the present mode does in a frame.
4. EndOfFrame $80862A counts the play time ($D5/$D7), puts `$20` back, allows the NMI, and waits (`wai` $808652). The NMI never returns there.

While a frame's logic is running, `$20` = $F3E6: an NMI then only restores the brightness from $0512 and returns. The picture stays, the logic goes on: that is the game's lag.
A mode is changed with `lda #routine; jml $808C9E`. Modes seen: $B3D7 title, $86F6 demonstration (goes on to $87E1), $87E1 loads a level, $8819 a level's frame, $87D9 the start of a game ($B5CDFD).

A level's frame ($808819) runs two programs: `$94` picks from the table at $80B6C1 what goes to VRAM (34 entries), `$96` picks from $80D411 what the level's logic is (32 entries).

## The NMI counter
$2C is counted up by every NMI, also by those that come while a load is running ($80F3DA). Nobody else reads it: with random values written to $2C/$2D after every logic frame, seven levels (3, 7, 27, 99, 110,
150, 190; 4000 waits each) and the demonstrations (9000) ran with all other memory the same (2026-12-24). So tools/playcheck.py leaves it out; tools/pclockstep.py compares it.

## Levels
`$D3` = level number (copy in $08C8), $08A6 = entrance (probably). 144 numbers can be loaded: 0-47, 96-99, 104-195 (found by trying 0-223; the others stop in `brk`).
Demonstrations: $05FB = 1, the recording's address in $0601, position $05FD; the list of demonstrations is at $FE958E, the recordings hold level, entrance and pads with run lengths.

## Pads
$0502/$0504 held, $0506/$0508 new, $050A/$050C released; $050E/$0510 belong to the one whose turn it is (TwoPlayerMode $060D). A port whose serial read does not give 1 after the 16 buttons has no pad: its buttons are cleared ($808BB0, which leaves 0 in $32 if the second port has one).
ReadPads $808988 waits for the console's own reading (HVBJOY) and may leave the level from there ($BBBDC4), so it never returns in that case.

## What is cleared
| routine | what |
|---|---|
| $808E6A | $D9-$FE, $0911-$19D9, $5A12-$9527, all of bank $7F: before a mode |
| $8088D2 | the 27 ranges of the list at $8088F1 (address, length; ends with a negative word): what belongs to one stay in a level |
| $808F6C | the player's course for a new game: level 3, 4 lives (50 with the code in $060B bit 1), no bananas |

## A slip in $808D8A
It places both Kongs and wants to set $20 in the active Kong's field $30, but uses X, which SetActiveKong does not set. X is what the caller left: after $8088D2 the end of the last cleared range, $0B04, so the bit goes to $0B34. The C does the same.

## Random numbers
$2E/$30, 32 bits, $808E53. Set to $AA55/$3765 at the title and before a demonstration, $1234/$1234 for a new game. $80B13E is a second generator on the same memory.

## Objects
$5E bytes each from $0DE2: the two Kongs ($0DE2, $0E40), then the level's things up to $16B1; then two blocks of player state ($16B2, $16D8). `$64` = the object being run.
Its routine comes from the table $B38348 (200 entries of 4 bytes: address in bank $B3, flags) and ends with `jml [$05A9]`. Fields: c/object.h, docs/objects.md.

## Development leftovers
DemoMode 2 records a demonstration into $FE9388, which is ROM on the cartridge ($808739). $808C13 is an empty routine called where something is wrong (A = number of the fault).

## Checked by
`tools/ccheck.py kernel,kernel_start`, 2026-12-24: levels 20, 45, seeds 1-2: 20 PASS, 8 FORCED, 0 FAIL, 2 NODATA of 30; recordings attract, ending, contest: 21 PASS, 8 FORCED, 0 FAIL, 1 NODATA of 30 ($8090B1, 4 instructions, only with invented values).
Not in C, because they wait for a frame, never return, or drop their caller's return address: the start $8083F7, the frames and modes $808608-$808836, ReadPads $808988 with $808B19, waiting $808C82-$808CA4 and $808CC9-$808D7D, ClearAllMemory $808EAE, the demonstrations' pads $809025.

## Second round, 2026-12-24 (what was not C yet)
New in C (c/kernel.c): $808889 mark_active_kong (inside set_active_kong before), $8088A8 level_number, $808C13 report_fault_number, $808DFB and $808FFB (empty, probably hooks of the development),
$808B6F short_delay. $80C31D (the far entry of the ghost's tiles) is in c/scene_tiles.c.
Checked (`tools/ccheck.py`, the 23 new routines, level 20, seed 3, replays credits, ending, c_buy, k_all): mark_active_kong PASS; level_number, kong_placed_hook, game_begins_hook WEAK (they change no memory);
report_fault_number and short_delay NODATA there (no memory changed, no difference in 1000 invented calls each); short_delay had 1753 real calls compared in the play with the pause code. Three faults put in: all noticed.

Still the original's code, and why:
| address | what | why |
|---|---|---|
| $8083F7-$8084F7 | start: the processor, the checks of memory and region, the stack | never returns |
| $8084F8, $808591 | registers, VRAM | they are C (reset_registers, clear_vram) and compared through their far entries $80858B and $8085B5; a NATIVE line at their own address swallows the start, which runs through them in a chain of pushed addresses (docs/TRAPS.md) |
| $8085B9-$8085EE | clears both banks of memory, starts the sound, $8085E4 Restart: `jml` to the logos | never returns |
| $8085EF | the title after the logos | C since the third round (c/kernel_modes.c, begin_title_mode) |
| $808608, $80862A | TitleFrame, EndOfFrame | set the stack; `wai` |
| $8086F6, $8087B9, $8087D9, $8087E1, $808819 | modes: demonstration, cast, map, load a level, a level's frame | C since the third round (c/kernel_modes.c) |
| $8087C5 | the cast's frame | one `jml $80F482` to the title's area, not C yet |
| $808712 | picks the next demonstration | C since the third round (next_demo); after the third one it leaves: `jml $8085E4` |
| $8087C9 | like $8086F6 without DemoMode = 1 (probably how a demonstration was recorded, DemoMode 2) | C since the third round (start_recording), compared with invented calls only: no jump, call, table or constant refers to it |
| $80897C, $808988, $808B19 | ReadPads | C since the third round (c/kernel_pads.c, see below). Leaves the level from the pause: `jml $BBBDC4` at $808AE2 (Select on a level that is done) and at $808B6B (the code below) |
| $809025 | pads of a demonstration | C since the third round (c/kernel_pads.c). Leaves when a button ends the demonstration |
| $808C80-$808CA5 | the waits | wait |
| $808CC9-$808D87 | 14 frame routines of the maps and talk screens, each `ldx #$01FF, txs, inc $2A, jsl ..., wai` | set the stack; `wai` |
| $808EAE | ClearAllMemory | takes its return address off the stack, clears the stack, `jmp ($0032)` |
| $808EEA, $808F04 | a new game; a loaded game | `jml $808C9E` |
| $8090BB | back to the Kong College after saving | waits |
| $80F3BD, $80F3C1, $80F3E6 | the NMI | `rti`, or a jump into the frame |

### The code in the pause ($808B19)
While the game is paused, $19D6 walks through a table at $808B7C of pairs (the buttons held now, the buttons wanted next): Y + Right, A + Left, B + Up, X + Down ($4100, $0280, $8800, $0440).
Holding nothing, or still the last pair, changes nothing; exactly the wanted pair moves on; a button outside both pairs puts $19D6 back to 0. Behind the fourth pair the table has $1000 as its end:
the screen goes off, effect $0505 plays, $808B6F is called 65536 times (a pause; about a second, probably), the pause ends and the level is left through $BBBDC4, as with Select on a level that is done.
So this leaves any level. Tried in the PC program (the original's translated code, 2026-12-24, a replay made by hand from the scenario `pause`: build/scratch/rest1/exitcode.replay): $19D6 goes 4, 8, $0C, and
60 frames later the map's frame runs (`$20` = $8CF1). Not tried in Mesen: it needs a scenario (text for cfg/scenarios.json in the report of rest1). short_delay was compared in those 65536 calls (1753 of them, 0 differences).

## Routines that leave (third round, 2026-12-24)
Much of the game's code does not return: a mode's routine and a level's frame program end with a jump to the end of the frame, a set-up ends with a jump to the wait, the pads' routine
jumps out of the level. Such a routine can be C since `leave_to(place)` exists (c/game.h; pc/src/native.c):

- `NATIVE(0x..., name, JMP, takes)`: never returns; the C ends with `leave_to()`. `RTS_OR_JMP`, `RTL_OR_JMP`: returns or leaves.
- `leave_to(place)` ends the C at once, from any depth of C functions (they keep no state, so nothing is lost), and the game goes on at `place` with the registers and the stack as the C left them.
- `place` must be a **leaving place**: code that never comes back to who reached it. They are: the list `LEAVE_AT` in pc/src/native.c ($80862A EndOfFrame, $808C80/$808C82/$808C84 the waits,
  $808C9E/$808CA2 the end of a mode's frame, $80A5F1 the file menu, $BBBDC4 out of a level), the last instruction before each `wai` (13, from tools/recomp.py), and the entry of every `JMP` routine.
  Anything else stops the program with "leave_to(): not a leaving place".
- A call of the original's code from such a C (`original()`) that gets to a leaving place ends the C there, too: an object that leaves the level in the middle of the frame program.
- The comparison (tools/ccheck.py) runs the original to the first leaving place it reaches (or to its return) and then the C: the place, S, all memory, the stack above S, the hardware writes, the registers
  the place takes (the fourth field of a `JMP` line names what the routine takes, since it has no results) and whether RDNMI was read must be equal. A `wai` reached past all leaving places, or a C that
  returns although its line says `JMP`, is a failure.
- Where a call may leave, the original has that call's return address on the stack and the comparison sees it: `call_near(at)`/`call_far(at)` before a C function, `original_at(at, ...)` for the
  original's code, `at` = the address of the `jsr`/`jsl`.
- The pads (JOY1L) are a stream: a read takes the next step of the recording. In a comparison the original's run takes them, and the C and the runs with invented values get the same ones again.
- Parity mode is not touched: the translated code only asks `native_call()` at 13 more places (the instructions before a `wai`), which answers 0 there.

A leaving place that reads a register must say so in LEAVE_AT (`takes`). The last instruction before a sleep is a leaving place by itself, but without registers: if it is a `sta z:$20` (as $80AB76 in the file menu), A must be listed,
Leaving places added on 2026-12-25: `{$80A49C, A}` (second ending), `{$B5CFF6, A}` (StartMapFrames), `{$B5D56D, Z}` (the fall's frame), `{$B4B31A}` (the `stp` of open_new_ways).
A C that may leave and is called by another C that may leave is called directly (`call_near(at); f(); returned_near();`), not through `original_at()`: the comparison reported "the C: stp executed at $B4B31A" for report_to_map as long as it reached open_new_ways through `original_at()`.
or the comparison does not look at A and NATIVE_POISON spoils it (found by plays that hung, 2026-12-24). `continue_game` ($808F04, c/kernel_modes.c): docs/title.md, third round.

### The pads in C (c/kernel_pads.c)
| address | name | what |
|---|---|---|
| $808988 | read_pads (`RTS_OR_JMP`, A and Z: paused or not) | waits for the console's reading; takes both pads (held, pressed, released), or the demonstration's; the dead-pad time ($0B02 bit 5, $0927, $0925); whose turn it is; left and right swapped ($0B02 bit 4, table $808B90); the pause: begins by $08C4 bit 4, ends with Start; while paused the clock ($D5) is taken back one, Select on a level that is done leaves it (`leave_to($BBBDC4)`), and the code below is watched |
| $80897C | read_pads_far | the same for other banks (keeps DB) |
| $808B19 | watch_pause_code (`RTS_OR_JMP`) | the four pairs of buttons; after the fourth: screen off, effect $0505, 65536 short delays, `leave_to($BBBDC4)` |
| $809025 | read_demo_pads (`RTL_OR_JMP`) | the real pad only ends the demonstration (B, Y or Start: `leave_to($80A5F1)`, the file menu); at the list's end: mode $86F6, the next demonstration; otherwise the next pair (buttons, frames) from bank $FE |

Checked how: see "Checked by, third round" below.

### The modes in C (c/kernel_modes.c)
| address | name | what |
|---|---|---|
| $8085EF | begin_title_mode | LogosSeen ($090F) = $FFFF, screen off, the mode ($24) = $B3D7 (the title's set-up), then the wait with the frame routine $8608 |
| $8086F6 | start_demo | screen off, $08C4 bit 15, DemoMode = 1, next_demo, mode $87E1 |
| $808712 | next_demo (`RTS_OR_JMP`) | random numbers as at the start ($AA55, $3765), pads cleared, pause off; the list of the demonstration ($0605 & 3, three addresses at $FE958E) and from it the level, the entrance and the first step; after the third: `leave_to($8085E4)`, the game starts again. With DemoMode = 2 it would write level 12 and entrance 1 to $FE9388, which is ROM: a recorder that the cartridge cannot run |
| $8087B9 | open_cast | the credits' set-up ($80F3FB), mode $87C5 |
| $8087C9 | start_recording | see the table above |
| $8087D9 | open_saved_map | A = the map's number ($06B1), `leave_to($B5CDFD)` |
| $8087E1 | load_level | screen off, the stage is loaded ($BB9210), brightness $0200, and the stage's two programs ($0527, $0529) become the ones in use ($94, $96); mode $8819 |
| $808819 | level_frame | the upload program ($80B6C1 by $94), then, if the vertical blank is over already (HVBJOY bit 7 clear), fault 5 (`report_fault_number`, empty in the game as sold), then `leave_to` the frame program ($80D411 by $96) |

New leaving places for them (pc/src/native.c): $8085E4 (Restart) and $B5CDFD (OpenMap, takes A).

Checked how (2026-12-24): `tools/ccheck.py kernel_modes --seeds 3` (attract and 13 levels): 4 PASS (begin_title_mode, start_demo, load_level, level_frame: 19724 calls, 8864 compared), 2 FORCED (next_demo: its real calls lie inside
start_demo's 6; start_recording), 0 WEAK, 0 FAIL, 2 NODATA, 14 runs, 1 broken (level 190 seed 3 stops at the original's `stp` $B4B31A, docs/TRAPS.md), 43402 comparisons. The two NODATA with recordings
(`--levels 3,20 --replays attract,credits,ending,contest,start,load,pause,tt_files,lives`): open_cast PASS (1 call), open_saved_map WEAK (8 calls; it only sets A, which is compared at the leaving place), 0 FAIL, 22543 comparisons.
Never run: the report of fault 5 in level_frame (12 of 14 instructions): the uploads never took longer than the blank. `tools/playcheck.py --seeds 33`, all published C: 14 of 14 plays identical, 1289224 calls of C.
`tools/results.py rest1`: 0 of 237. Faults put into copies: load_level takes the wrong program (FAIL in real calls), level_frame moves S when the blank is still on (FAIL): 2 of 2.
A difference these checks found, not a fault of the C: with an invented entry in the upload queue (bank $00, size 0) the upload sends all of bank $00, hardware registers included, to VRAM, and one byte differed between the two
runs. The queue's sources are ROM or $7E2000 and up (the same `ASSUME` as in c/scene_upload.c, now in level_frame, too). Which register it was, was not found out.

### Checked by, third round (2026-12-24, program of 22:10, published 22:20)
- Checked how: `tools/ccheck.py kernel_pads,kernel,kernel_start --seeds 2` (attract and 13 levels): 26 PASS, 7 FORCED, 2 WEAK, 0 FAIL, 5 NODATA of 40 routines; 14 runs, 0 broken; 267107 comparisons.
  The four routines of the pads: read_pads, read_pads_far and watch_pause_code PASS; watch_pause_code with 22 of 32 instructions: the rest is the code's last step. With the hand-made replay of the code (build/scratch/rest1/exitcode.replay, the program run directly with NATIVE=check): read_pads 568 and watch_pause_code 19 of 28 calls compared, 0 differences; whether the last step was among the 19 was not looked at.
- The mechanism changes nothing for routines that return: the same command with the published program of before and with the new one gave the same line, comparison for comparison:
  `kernel,kernel_start --levels 20,45 --seeds 1-2`: 21 PASS, 9 FORCED, 2 WEAK, 0 FAIL, 4 NODATA of 36, 70778 comparisons (both); `level --seeds 2`: 39/14/0/0/13 of 66, 322294 (both);
  `player2 --levels 5,14,31,47 --seeds 5`: 66/86/15/0/18 of 185, 187633 (both); `objects,objects2 --levels 44,20,8,45,16 --seeds 6`: levels 44, 8 and 16 the same for all 2420 routines; levels 20 and 45 differ
  (before: 57 PASS, 327 FORCED, 6 WEAK, 0 FAIL, 42 NODATA; now 58/327/6/0/41), because there runs with invented values point a DMA at the sound ports (157062 and 303774 such writes counted), which the
  program of before let through to the sound CPU (pc/src/bus.c; this was the "wait for the sound CPU" of level 13, seed 2, area player: now 0 FAIL, 0 broken, 41746 comparisons). map and loader were not repeated.
- `tools/playcheck.py --seeds 21`, all published C with the new files: 14 of 14 plays identical, 6100 fingerprints, 1519569 calls of C (before: 14 of 14, 1145473 calls).
- Faults put into copies of the files (build/scratch/rest1/fault.sh; the tree stays clean), `tools/ccheck.py scene_frames,kernel_pads --levels 3,99 --seeds 1`: a wrong target of `leave_to` (FAIL: "goes on at:808CA2/80862A"),
  a target that is no leaving place (FAIL: "not a leaving place"), the released buttons in kernel_pads.c (34 FAIL), a wrong call site on the stack (FAIL in frame_deck: "W01FD:A1/A3"; the same fault in frame_swamp was not
  noticed in level 99: no object left the level inside a compared frame there), a part left out of frame_swamp (FAIL): 5 of 5 noticed.
- Parity: `tools/pclockstep.py --scenario level:3,level:99,random --seeds 3 --frames 2400`: 3 of 3 runs identical.
- `tools/results.py kernel scene rest1`: 0 of 229 routines.
- Two faults of the mechanism found by these checks and repaired: an invented pointer made the original read a frame program's own return address from the stack (now the parts are called with the original's
  return address, `original_at`); a jump through an invented pointer into bank $00 met a leaving place there, and the C side reported bank $80 (now the machine's bank is kept).

## Open
The error screens of the start (wrong memory, wrong region) have not been seen. $08C2/$08C4: bits of the game's state (0040 pause), only partly known.
