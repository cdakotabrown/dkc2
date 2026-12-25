# Parts, owners, interfaces
Goal: the original as a PC program, and as readable C that explains it. The program is the original's code translated by tools/recomp.py on a runtime (pc/src). Routine after routine is replaced by readable C (c/)
that must do exactly the same; pc/src/native.c compares the two while the game is played.

## Rules
- CLAUDE.md, "Hard rules". Parity mode (`--parity`) is the translated code alone, exact to the clock: nothing anybody adds may have an effect there.
- **Our own work.** Other people's disassemblies, decompilations and ports of the Donkey Kong Country games exist. Do not search for them, open them, copy from them or take names, addresses or tables from them.
  No web search about the inside of this game. If something from there turns up by accident, do not use it, and say so in the report.
- Names are ours, from what the code does. What is only supposed is marked "probably".
- No bytes, text, pictures or tables of the game in a tracked file: C reads tables from the ROM at run time (`rom8/16/24`), by address. A handful of single constants in code is what code is.
- No names, addresses or paths of persons or of this computer.
- Nobody but the lead commits, runs git commands that write, `make disasm`, `make clean`, or edits CLAUDE.md, Makefile, docs/PORT.md, docs/DECISIONS.md, cfg/owners.txt, tools/ of others.
- Each file has one owner (cfg/owners.txt; docs/<area>.md, cfg/labels.d/<area>.txt, cfg/ram.d/<area>.txt, cfg/entries.d/<area>.txt belong to the area). Faults in others' files go into your report: file, line,
  address, fix, evidence. Traps that cost time: a paragraph for docs/TRAPS.md in your report.

## The machine
About 10 GB of memory shared with other work. At most 2 processes at once per agent (`-j2`, `--jobs 2`; 3 if the load is under 20 and `free -m` shows more than 4000 MB available). Commands of about a minute, each
with `timeout`. Longer work: independent pieces. Mesen only through tools/mesen.py. No windows on the user's screen: SDL_VIDEODRIVER=offscreen, SDL_AUDIODRIVER=dummy.
Scratch: build/scratch/<area>/. Own build: `make -s -j2 pc PCB=build/<area> AREA=<area>`: your files from the tree, all others as last published (build/good). The first build compiles the translated code
(1-2 minutes, use `timeout 600`, in the background); after that a build takes seconds.
When your files compile and pass: `make publish AREA=<area>`. Do that often: others see your functions only then, and only what is published counts.

## Readable C (c/)
c/game.h explains the frame, c/kernel.c is the model for style. In short:
- One C function per routine, with a real name, arguments and results; the original's address and what it does above it. Loops, conditions, structures: no transliterated gotos or register variables. No state in C
  variables: everything lives in W8/W16 memory. Quirks and bugs of the original are kept and explained.
- Below it `NATIVE(0xADDRESS, name, RTS|RTL|OBJ, results)`. `OBJ`: an object's routine that ends with `jml [$05A9]`. Results: registers and flags that a caller uses (look at the callers): A X Y C Z N V AL.
  Name all that are used and none that are not. DB, D, S and the widths are always compared: set cpu.db where the original leaves another one.
- Other areas' routines: use their published C function if there is one (c/<area>.h); otherwise `original(0xADDRESS, RTL)` with cpu.a/x/y/db/m/xf set as the original has them, wrapped in a static function with a real
  name. Never a second copy.
- Hardware writes in the original's order, with reg8/reg16. Routines that wait for a frame (`wai`, `jml $808C9E`), that never return, or that throw away their caller's return address cannot be C here: leave
  them, list them, port what they call.
- Scratch memory ($32-$4F and so on) must end up the same, too, since later code may read it. If that would spoil the C and nobody reads it, still write it, in one line at the end with a comment.
- Only the stack below the entry's stack pointer is not compared.
- `ASSUME(x)`: what the game always keeps to, with the reason beside it. Invented values that break it are no test; a real call that breaks it is a FAIL. Never to hide a difference.

Checks: `timeout 100 python3 tools/ccheck.py <area> --exe build/<area>/dkc2_headless --jobs 2 [-v] [--levels all] [--seeds 1-3]` (read its --help) compares each routine with the original while the game is played, with real and with
changed values. Wanted: PASS and all instructions run. FORCED is second best, WEAK needs a look, NODATA is not done. `tools/playcheck.py --only <area> --exe ...` plays whole levels with the C in place.
ccheck of an area covers all its files (cfg/owners.txt); its line `files:` names them with the number of routines: look that none is missing. Until 2026-12-24 00:20 it only took the file
named exactly like the area, so earlier results of areas with several files do not count.
Show once per file that the check can fail: spoil a constant and see it.
Reading: `python3 build/show.py BANK FROM TO` (BANK = number of src/bank<..>.s: 00 for $80, 33 for $B3, 34 $B4, 35 $B5, 36 $B6, 38 $B8, 39 $B9, 3A $BA, 3B $BB, 3C $BC, 3E $BE); a `?` = seen by nobody yet, only inferred.
`python3 build/lin.py ADDR N [m8 x8]` disassembles anything. tools/lua/watch.lua watches memory in Mesen, tools/shots.py makes pictures.
Code that a comparison reaches but that is not decoded, or a table of addresses the disassembler missed: cfg/entries.d/<area>.txt (`<address> m8|m16 x8|x16`), and say so in the report.

## Parts
| area | what | range or files |
|---|---|---|
| kernel (lead) | start, frame, pads, random numbers | $808000-$8090D9, $80F3BD-$80F3FF |
| title | title, demonstrations, other screens | $8090DA-$80B6BF |
| scene | uploads in vblank, a level's frame programs and effects | $80B6C0-$80F3BC |
| objects | object system, types and their routines, first half | $B38000-$B3BFFF |
| objects2 | second half | $B3C000-$B3FFFF |
| shop | bank $B4: screens where one saves, pays and asks (probably) | all code there |
| anim | banks $B9, $BA | all code there |
| level | sound interface, level set-up, camera, layers | $B58000-$B5BFFF |
| map | $B5C000-$B5FFFF | what is found there |
| bank6a, bank6b | $B68000-$B6BFFF, $B6C000-$B6FFFF | what is found there |
| player, player2 | the Kongs: states, movement | $B88000-$B8BFFF, $B8C000-$B8FFFF |
| loader | decompression, pictures, palettes, saving | $BB8000-$BBFFFF, $BC |
| enemy | bank $BE | all code there |
| video | the picture | pc/src/ppu.c |
| parity | program against Mesen2 | pc/src/main.c, tools/pclockstep.py, cfg/scenarios.json |
| frontend | window, sound out, pads, menu, saved states | pc/src/sdl_*.c and others (cfg/owners.txt), pc/window.mk (included by the Makefile) |

## Interfaces of the runtime
pc/src/snes.h: `frontend_vblank()` (a frame is complete: show it, wait, read pads), `frontend_joypad()` (set snes.joy[]), `video_picture()` (pc/src/video.h) (the picture), `apu_take_samples()`, `checkpoint_hook` (the safe moment for states and
rewind), `sw[]` in profile.h (parity or enhanced). A state is taken only at the checkpoint.
The picture: video defines size and layout in pc/src/video.h (hi-res lines are 512 wide); frontend and parity read it from there. The wide view (video_wide.h, docs/wide.md) has its own files, video_wide*.c; its tests in the headless program are main_wide.c.

## What stays the original's code (2026-12-25)
`tools/gaps.py`: in C 78468 of 78833 instructions; not in C 365. These cannot be C as it is written here (docs/DECISIONS.md 2, 3), or are never reached:

| piece | instructions | why |
|---|---|---|
| $B38007 object loop | 92 | calls every object through the stack; it is the frame of all object C |
| $8083F7, $8084D4, $8085B9, $808608, $808CC9, $80F3BD: start, frame routines, NMI | 176 | set the stack and wait for a frame (`wai`), or never return |
| $B69E33 `captain_sinks` | 29 | is C, but a step without an entry of its own; never seen running |
| $B8805E, $B8841C | 27 | carrying out a request leaves the level and waits for frames inside |
| $80A62B | 18 | unused save routine; never returns, nothing refers to it |
| $808591 near ClearVram | 11 | called with the NMI on; the copy lasts longer than a frame |
| stubs $B88262, $B8A695, $BEE68D, $8087C5, $BAB31B, $BAB8F9 | 12 | single jumps into the frames, or far entries never seen running |

A routine that leaves by a jump is `NATIVE(..., JMP)` with `leave_to()`; its leaving places stand in `LEAVE_AT` (pc/src/native.c). Traps: docs/TRAPS.md.
Builds of one area since the wide view: the area's files from the tree, the rest as published; areas can be joined with `+`.
