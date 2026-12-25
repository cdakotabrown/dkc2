/* The game's assets as files (docs/assets.md). The player gives the program their ROM once; assets_install writes what the program needs of it into a
 * folder, and from then on assets_load fills the 4 MiB that the game reads as its cartridge from that folder alone. What is not in the files, the
 * code that the program has as translated C, stays 0. After umihara-kawase/pc/assets.h (same author).
 * Folders are named without a slash at the end. err: a sentence for the player that names the file. */
#ifndef ASSETS_H
#define ASSETS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { ASSETS_ROM = 0x400000 };
bool assets_there(const char *folder);                /* a folder with asset files, whole or not */
bool assets_load(const char *folder, uint8_t *rom, char *err, size_t n);           /* everything is checked first; on failure rom is unchanged */
bool assets_older(void);                              /* the last assets_load read files that another version of the program made: assets_install with the same rom[] writes its own */
/* rom: the right one, already checked, or what assets_load made. The files appear all at once: they are written into <folder>.new, read back, compared with the ROM, then
 * take the place of what was there. */
bool assets_install(const uint8_t *rom, const char *folder, char *err, size_t n);
void assets_tidy(const char *folder);                 /* takes away what an interrupted assets_install left beside the folder: <folder>.new, .old1 ... */
extern void (*assets_progress)(int done, int of);     /* called after each file */

bool assets_held(uint32_t offset);                    /* the last assets_load filled this byte; everything counts as held before the first one */
#endif
