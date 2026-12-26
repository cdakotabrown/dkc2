# Donkey Kong Country 2: Diddy's Kong Quest: matching disassembly and PC port

## Goal
Understand **Donkey Kong Country 2: Diddy's Kong Quest** (USA, version 1.1, 1995, Rare / Nintendo): a disassembly that rebuilds the ROM byte for byte, documents and readable C that explain its systems, and a native
PC program that behaves like the original.
The user has not named favourite systems: all count the same. Goes as far as: readable C and a native PC program, with a small Enhanced style (see below).

## Decided by the user
- **Our own work, from scratch, under the MIT licence.** Everything about this game comes from the user's ROM, the emulator and our own analysis.
  Disassemblies, decompilations and ports of the Donkey Kong Country games by other people exist, some under GPL-3 or without any licence. **Do not search for them, open them,
  copy from them or take names, addresses or tables from them**, and write this rule into the brief of every agent. If something from there turns up by accident, do not use it, and tell the user.
- Allowed: general documentation of the SNES hardware, and the tools and earlier projects that `kit/tools.md` names. Code that goes into the program needs a licence that fits MIT; note it in `licences/`.
- **Scope: the C code and a PC port. No stage editor.** Do not build one, and do not offer it.
- **Enhanced only as far as it suits this game.** When the port plays like the original, look at this game and give the user a short list of recommended features, each with its reason;
  build only what the user picks. Do not take over the feature list of the earlier projects. Nothing that skips or speeds up the game by itself: in Umihara Kawase that cut the music, and the user had it removed.
- Sister projects: `../dkc1` (Donkey Kong Country) and `../dkc3` (Donkey Kong Country 3: Dixie Kong's Double Trouble!). They may be read, not changed. A tool or a finding that already works there is taken over instead of being made again, and is
  checked against this ROM before it counts here.
- **Sister projects: nothing is built twice.** The board is the file that `CLAUDE.local.md` names (not in git) (rules, the table "Who leads what", the entries); this project may append lines to that one file and change
  nothing else outside itself. Before starting a tool, a repair of the runtime or front end, a feature, a check or a document of method: read the board, append CLAIM before the start and HAVE when it is checked.
  A lead's version is the one all three take; a change here to a file a sister leads goes to that lead (`build/handoff/for_<project>.md`: file, line, reason, evidence), and no private variant is kept longer than
  until the lead has answered. A finding that holds for all three games (a trap of the console, the emulator, the tools) goes to the board the same hour, not only into `docs/TRAPS.md`. What comes from a sister counts
  here only after a check against this ROM. The rule against other people's work on these games stands; the sisters are ours. These rules go into the brief of every agent.

## If the user says "start"
1. If `docs/ROM.md` does not exist, do [kit/1-identify.md](kit/1-identify.md) from top to bottom, then **stop and tell the user** what the cartridge is, what fits and what does not.
2. Otherwise read the status table below and `docs/DECISIONS.md`, and go on with the first phase whose exit check does not pass. Run that check; do not trust the table.

"go on" means step 2; the open work in its order is in [docs/TODO.md](docs/TODO.md). If `build/handoff/` has notes that are newer than the last entry of the status table, a session was cut off: read them first.

## Which file to read when
Load only what the work at hand needs.

| when | read |
|---|---|
| first session, setting up tools, git | [kit/1-identify.md](kit/1-identify.md) |
| coverage log, disassembly, compression, names, documents, C per area | [kit/2-understand.md](kit/2-understand.md) |
| choosing recompiler or hand-written C; runtime, lockstep, sound | [kit/3-pc-program.md](kit/3-pc-program.md) |
| window, saved states, Enhanced, asset files, mods, packages, publishing | [kit/4-player.md](kit/4-player.md) |
| before starting any agent | [kit/swarm.md](kit/swarm.md), then copy from [kit/briefs.md](kit/briefs.md) |
| before writing a test, or saying that something is right | [kit/verification.md](kit/verification.md) |
| something behaves strangely | [kit/traps-snes.md](kit/traps-snes.md) (the console, the game's code), [kit/traps-tools.md](kit/traps-tools.md) (Mesen2, ca65, compilers, Windows, WSL) |
| looking for a script | [kit/tools.md](kit/tools.md) |
| making a new document, name file, table | [kit/templates.md](kit/templates.md) |

## Hard rules
1. **Never commit ROM bytes or anything extracted from them**: no ROM, graphics, sound, text, maps, memory dumps, recordings, screenshots, and not the generated disassembly either.
   All of that lives in ignored folders. Look at `git status` and at the staged files before each commit.
2. **Commit and push only when the user says so.** An earlier yes does not cover the next push.
3. **No personal details in anything that can be published**: no real name, no email address, no path of this computer. Use the name and address the user chose for it.
4. **Report what happened.** A failed, skipped, interrupted or never written check is reported as that, with its output. Numbers are given as the tool printed them.
5. **Never make a check pass by comparing less.** Each thing left out of a comparison has a written reason and evidence ([kit/verification.md](kit/verification.md)).
6. **Never edit generated files.** Names, entry points and tables go into `cfg/`, then regenerate.
7. **The original's behaviour is the reference, bugs included.** A bug is documented and kept. A way out of it may exist only outside parity mode.
8. **Do not touch other projects** on this computer. Read them only if the user has pointed there (the sister projects above count as that).
9. A guess is written down as a guess ("probably"). A thing nobody looked at is written down as open.
10. No big group of agents, and no workflow, without the user's own words asking for it.

## The game
HiROM, FastROM, 4 MiB, 2 KiB SRAM with battery, no chip, USA (NTSC), own sound driver (loader $B58213). Boot at $8083F7, NMI at $80F3BD (to $80F3C1), no main loop outside the NMI (docs/kernel.md),
a frame's logic is over at the instruction before one of 13 `wai` (main one $808652). DBR is usually $80 or the bank of the code, D is 0, the stack starts at $01FF each frame.

## Commands
A command goes into this table when it exists and works, not before.

| command | does | exists |
|---|---|---|
| `tools/setup.sh` | builds assembler and emulator inside the project | yes |
| `make` | assembles, links, compares the SHA-1 with the ROM | yes |
| `make disasm` | regenerates `src/` from the ROM, the code map and `cfg/` | yes |
| `make pc` | the PC program without a window (`PCB=` build folder, `AREA=` one area's files with the published rest) | yes |
| `make publish AREA=x` | the area's files become what the others build with | yes |
| `make cover` | plays all 144 levels in the PC program and adds the code they reach to the code map | yes |
| `tools/pclockstep.py` | program against Mesen2, all memory after each logic frame, beam position | yes |
| `tools/ccheck.py <area>` | readable C against the original's code, call by call, while the game is played | yes |
| `tools/playcheck.py` | whole plays with the C in place against plays without | yes |
| `tools/results.py <area>` | registers and flags that callers read and the C does not name as results | yes |
| `tools/samecode.py <folder>` | routines that stand in a sister game, too, with other addresses | yes |
| `tools/gaps.py [n]` | how much of the original's code lies in no routine with readable C (follows calls and tables; cfg/gaps.txt), by bank, and the n largest pieces | yes |
| `tools/ccov.py build/show` | lines of the readable C that no comparison has run | yes |
| `make test` | every check in a short form, one line for each result (tools/check_all.py; about 11 minutes on a quiet machine; last whole run 2026-12-25 20:45: FAILED: 19 checks, 18 passed, 1 failed (assets: player): two of its tests, one comparing the settings file byte by byte with an older program's, one without its comparison program; both tests repaired and that check run again by itself at 21:42: 9 tests, 0 failed) | yes |
| `make test-long` | the full amount: 149 checks, hours; never run whole yet | yes |
| `make windows AREA=lead` | build/win/dkc2.exe, needs MinGW-w64 and SDL2 in build/ (pc/window.mk) | yes |
| `packaging/make_packages.py` | the packages for players in build/dist, refused if something is in them that must not be | yes |
| `packaging/audit.py` | looks for ROM data, private paths and missing licences in everything git would take | yes |
| `make window` | the program with a window (docs/frontend.md) | yes |

## Status
Update it in the same step as the work. "Passes" needs a date and the command that was run.

| phase | state | evidence: command and its last line | date |
|---|---|---|---|
| 1 identified, tools | done | docs/ROM.md | 2026-12-23 |
| 2 coverage log | levels, menus, map, endings played; 24201 of 78833 instructions never seen running, only inferred | `make disasm`: 78833 instructions (186160 bytes; 24201 statically inferred), 155 jump tables | 2026-12-25 |
| 3 ROM rebuilt | passes | `make`: OK: build/game.sfc matches | 2026-12-25 |
| 4 compression, assets | format known, unpacker right; the asset files: phase 14 | `make test`, line unpack: 24 packed blocks; 0 differ | 2026-12-25 |
| 5 names and documents | every area has its document, names and "Checked how" (docs/<area>.md); what was only read against the listing or never reached is named there and in docs/TODO.md | docs/PORT.md | 2026-12-25 |
| 6 C, area by area | **2026-12-25 afternoon: the comparisons over recorded plays before today ran on plays that had left the recording at the first menu (docs/TODO.md); the level runs are not affected. Long runs are paused by the user and owed.** **78468 of 78833 instructions lie in routines with readable C**; the 365 others and why: docs/PORT.md. All C at once: 143 of 145 plays of all levels identical (6 and 191 stop at `stp` $B4B31A without the C, too, and so does Mesen2); 392 of 409 recorded replays identical before the last two repairs, 14 more stop on both sides, credits x2 identical since, c_bye3 is a long line of the original (docs/shop.md). No unnamed results. Not all lines of C were run by a comparison: docs/coverage.md, docs/TODO.md | `tools/gaps.py`: in C 78468 of 78833 instructions; `tools/playcheck.py --levels all --frames 2500 --seeds 71`: 143 of 145 plays identical, 36400 fingerprints, 8360843 calls of C; `tools/results.py all`: 0 of 2518 routines; `make test`, line ccheck: 345386 comparisons; 400 PASS, 0 FORCED, 30 WEAK, 0 FAIL, 2088 NODATA of 2518 routines (13 levels only; the areas' larger runs: their documents) | 2026-12-25 |
| 7 way to the PC program chosen | done: translated, readable C replaces it | docs/DECISIONS.md 2 | 2026-12-23 |
| 8 runtime, 9 lockstep, 10 sound | memory, beam and the sound CPU's memory identical with Mesen2 in all 144 levels; scenarios and pictures: `make test`. Not covered: docs/parity.md | `tools/pclockstep.py --scenario <all 144 levels> --seeds 11 --frames 3000 --apu 20`: 144 of 144 runs identical; `make test`: lockstep scenarios 4 of 4, video 246 pictures, 0 different | 2026-12-25 |
| 11 front end, 12 states and rewind | passes without a display; the Windows exe passes first_start, wide_view, states_play, all_together under Wine. Real display, controller, sound by ear, real Windows, macOS never tried | `tools/check_window.py --program build/test/dkc2 --old build/ref/dkc2`: 52 ok, check_window: all passed | 2026-12-25 |
| 13 Enhanced | all seven the user picked are built and in the tree (docs/DECISIONS.md 6): fast forward, retry, rumble, volumes, no sprite limit, less button delay, wide view (docs/wide.md). Since 2026-12-25, after the user played on real Windows: the view fills the window upward and downward too, counters in its corners, frame pacing by the display (decision 9), files beside the program, a timing log, and "zoomed out" (decision 10) with variants in dkc2.ini (`room_end`, `zoom_follows`). The user has played hive, lava and water levels with it; zoom works in the kinds that grow upward (hive, mine, brambles, ice cave, masts in rain, jungle) only. Short checks only: the long runs are paused by the user and owed (the board, docs/TODO.md) | window tests above (wide_view, less_delay, fast_forward, retry, rumble, volumes, all_sprites); wide view by its agent: memory identical in 212 plays at +43 and +71, 288 of 288 tours | 2026-12-25 |
| 14 asset files | done: the first start writes the files from the ROM, later starts need no ROM; WAV, PNG, JSON, text where the form is understood, the rest binary; the files hold every byte of the ROM (docs/DECISIONS.md 8, for the user to confirm) | `tools/check_assets.py catalogue`: the files give 4194304 bytes back: the ROM, byte for byte; `make test`: assets: plays 5 of 5 identical; `tools/check_all.py "assets: player"`: 8 tests, 0 failed; by the agent: 145 of 145 plays, 144 tours 0 failed | 2026-12-25 |
| 15 packages, 16 published | packages for Linux and Windows are made, hold no ROM data and play without the ROM after the import (Windows one under Wine only). Source published 2026-12-25 on the user's word (public repository `dkc2` of the user's GitHub account, without `kit/`; LICENSE: MIT). The packages themselves are not released | `tools/check_all.py --long --area parity packages`: 2 packages made, looked into and played from; no ROM data found; audit: 339 files, status 0, LICENCE 1 (before the LICENSE was written); second push of the day: audit 334 files, status 0, findings ORIGIN 10, REPO 25 (each looked at: our own earlier project, SDL2, cc65, Mesen2, LakeSnes, and the word "copyright") | 2026-12-25 |

## Where knowledge goes

| what | where |
|---|---|
| the cartridge | `docs/ROM.md` |
| how one part of the game works | `docs/<area>.md` |
| names of code and memory | `cfg/labels.d/<area>.txt`, `cfg/ram.d/<area>.txt` |
| who owns which files, interfaces | `docs/PORT.md` |
| what each routine was compared with | `docs/coverage.md` (made by a tool) |
| decisions and why | `docs/DECISIONS.md` |
| **what is left to do, in order** | `docs/TODO.md` |
| a trap that cost time | `docs/TRAPS.md`: symptom, cause, what to do |
| what an interrupted agent was doing | `build/handoff/<name>.md` (not in git) |

This file stays short: rules, commands, status, pointers. Details belong into `docs/`.
