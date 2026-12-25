# Code by others in this project
| what | where | licence |
|---|---|---|
| LakeSnes: SPC700 and S-DSP emulation, changed here (pc/3rd/lakesnes/README.md) | pc/3rd/lakesnes | MIT, pc/3rd/lakesnes/LICENSE.txt |
| SDL2 2.32.10: window, sound, controllers. Not in this repository; linked into the programs (statically in the packages) | downloaded by packaging/linux/build_sdl2.sh, or the system's; for Windows SDL2's MinGW release in build/sdl2-mingw | zlib licence, the LICENSE.txt that comes with it |
| MinGW-w64 runtime and winpthreads, GCC's runtime library: only in dkc2.exe, linked in by the compiler | build/mingw-root (pc/window.mk) | ZPL-2.1, MIT, BSD and public domain parts: the file `copyright` of the package mingw-w64-common; libgcc: GPL-3 with the GCC Runtime Library Exception |
| Umihara Kawase project (same author): tools and parts of the front end | tools/, pc/src (each file names it) | umihara-kawase.txt |
| snes-libble (same author, unpublished): recompiler, runtime | tools/recomp.py, pc/src | the author's own |

Only used while working, not part of the program: cc65 (zlib licence), Mesen2 (GPL-3, built from source into tools/, never linked or copied).

The packages (packaging/make_packages.py) carry these texts in their folder `licences`: lakesnes.txt, SDL2.txt, and MinGW-w64.txt in the one for Windows.
They are taken from the very copies that were linked. The script refuses to make a package without them.
SDL2 itself contains small parts by others under BSD-like terms (hidapi, parts of its maths and its YUV conversion); its LICENSE.txt does not list them.
