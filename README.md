# Donkey Kong Country 2: Diddy's Kong Quest: disassembly, readable C and a PC program

An unofficial study of **Donkey Kong Country 2: Diddy's Kong Quest** (Super NES, USA, version 1.1, 1995, Rare / Nintendo):

- a disassembly that rebuilds the ROM byte for byte,
- documents (`docs/`) and readable C (`c/`) that explain how the game works,
- a native PC program that runs the game's own logic, compared with the original in an emulator frame by frame.

**Nothing of the game is in this repository**: no ROM, no pictures, sound, levels or text, and not the disassembled code either. All of that is
made on your computer from **your own ROM**, and git is told to ignore it. Not made, approved or supported by Nintendo or Rare; the game belongs to its owners.

Work in progress. What is finished, and what each statement below rests on, is in the status table of [CLAUDE.md](CLAUDE.md) and in [docs/parity.md](docs/parity.md).

## What you need
- Your own ROM: the American version 1.1, 4,194,304 bytes without a copier header, SHA-1 `69d0f91bfd05837b44023e33a6699aa28fca19cb` ([docs/ROM.md](docs/ROM.md)).
  Put it at `baserom/game.sfc`.
- Linux, or Windows with WSL (used on Ubuntu under WSL only; macOS untested). `git`, `gcc`, `make`, `python3` with `venv`, `curl`; SDL2 (`libsdl2-dev`) for the window;
  `cmake`, and Wine for the test of the exe, for the packages.
- Without the ROM nothing can be built, the PC program included: its C is translated from the ROM's code by `tools/recomp.py` at build time.

## Building
| command | does |
|---|---|
| `tools/setup.sh` | builds the assembler (cc65) and the emulator (Mesen2) inside the project, makes `.venv` |
| `make` | disassembles the ROM into `src/` if that was not done yet, assembles, links, and compares the SHA-1 with your ROM: `OK: build/game.sfc matches` |
| `make pc` | the PC program without a window, `build/pc/dkc2_headless` (for tests) |
| `make window` | the PC program, `build/pc/dkc2` ([docs/frontend.md](docs/frontend.md)) |
| `make windows` | `build/win/dkc2.exe`, needs MinGW-w64 and SDL2's MinGW release unpacked in `build/` (`pc/window.mk`) |
| `packaging/linux/build_sdl2.sh`, then `packaging/make_packages.py` | packages for players in `build/dist/`, refused if anything of the ROM, a private path or a foreign file is in them |
| `packaging/audit.py` | looks through everything git would take for the same things |

Start it with `build/pc/dkc2`. At the first start the program asks for the ROM, writes what it needs into a folder `assets`, and from then on starts from
that folder alone ([docs/assets.md](docs/assets.md)).

## How it was checked
The numbers and the commands that gave them are in CLAUDE.md (status) and `docs/`; in short:
- `make` gives back the ROM byte for byte.
- The PC program in parity mode (`--parity`: the translated code with the console's timing) is compared with Mesen2 by `tools/pclockstep.py`: all memory
  after each frame of logic, and the sound CPU's memory. What that comparison leaves out is listed in [docs/parity.md](docs/parity.md).
- Each routine of the readable C is compared with the original's code while the game is played (`tools/ccheck.py`), and whole plays with the C in place
  are compared with plays without it (`tools/playcheck.py`). Routines that were only met in invented situations, or never, are listed per area in `docs/`.
- The window program is driven by scripts without a display (`tools/check_window.py`).
- The same game from gcc, clang, gcc with unsigned `char`, the sanitizers and MinGW: `packaging/compare_builds.py`.

"Identical" always means identical in what was compared.

## Not tested
By checks: a real display, a real controller, sound by ear, the file dialog; Windows itself (the checks ran the exe under Wine); Linux systems other than
the one it was built on; macOS. One person has played some levels on real Windows (2026-12-25); what was found there and repaired is in `docs/wide.md` and
`docs/DECISIONS.md` 9 and 10. The wide view and "zoomed out" rest on short runs only; the long ones are listed as owed in `docs/TODO.md`.

## Licence
MIT ([LICENSE](LICENSE)) for everything written here. Parts by others and their licences: [licences/README.md](licences/README.md)
(LakeSnes for the sound chip, MIT; SDL2, zlib licence; in the Windows program the MinGW-w64 runtime).

## How this was made
With Claude Code, by the method in `kit/` (the port kit that two earlier projects left behind) and the rules in `CLAUDE.md`.
`kit/` is not part of this repository; where a document names a file of it, that is the file meant.
