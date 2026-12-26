# The asset files

At its first start the program takes everything it needs out of the player's ROM and writes it as files into the folder `assets`. From then on it starts from those alone:
no ROM is needed, and no copy of it is kept. The way of doing it is that of umihara-kawase (same author). There are no mods: a file must be exactly what was in the ROM.

Code: `pc/src/assets.c` (writing, reading, checking), `assets_forms.c` (what a file looks like on the disk: by its name's ending; WAV), `assets_png.c`, `assets_pictures.c` (the objects' pictures),
`assets_tiles.c` (tiles, colours), `assets_text.c` (lists, maps, texts, things, stages), `assets_scripts.c` (animations, songs, sound effects), `assets_packed.c` (packed blocks), `assets_files.c` (single files, folders, checksums), `sdl_main.c` (`get_the_game`: the order of events at the start),
`assets_watch.c` (only with `-DPC_ROMWATCH`: notes which bytes of the ROM are read). Tools: `tools/find_assets.py` (the catalogue), `tools/check_assets.py` (the tests).

## What the program does with them
The game reads its cartridge at the addresses it always had. `assets_load` puts the bytes of the files at their old places in the 4 MiB array. So translated and
readable C work as before. Since 2026-12-25 the files hold every byte of the ROM, so the array is the ROM, byte for byte ("Nothing is left out", below).

## The catalogue
`cfg/assets.txt` accounts for each byte of the ROM: address, size, kind, file. It holds no contents. `pc/src/assets_table.h` is the same for the program, with the first 8 bytes of each file's
SHA-1. Both are written by `tools/find_assets.py`; do not change them by hand. It puts together:
1. what the formats say (picture list, tile sets, layouts, songs, samples ...): each block followed from its pointer;
2. what plays read (`tools/find_assets.py watch`): 725 plays after the repair of the random buttons on 2026-12-24 (all levels and attract, seeds 1-3, and seeds 1-2 with the readable C), and 807 before it. Those
   held one set of buttons for a whole play and reach little, but what they read was read; the scripted scenarios of cfg/scenarios.json are among them;
3. the code map: an instruction that was seen running is `code` (`program/seen_running`; `code_as_data`, `program/read_as_data`, where a play read it as data); code that ran in the interpreter is `code_not_translated`;
4. all that is left: `unexplored`, kept as well, so that nothing is silently lost. That is needed: each further seed still finds some thousand bytes of it being read, and the code at $B6AF2F and $B389F0, which the
   disassembler does not know, was found only by a play that ran it. Runs of 64 and more zeros that nobody read are `blank` and lie in `unexplored/empty`.

## Nothing is left out
Until 2026-12-24 two things were not in the files: the code that was seen running (127266 bytes; the program has it as C) and the blank zeros (82283). That was a fault. **The game reads its own code as data** wherever an
index goes past the end of a table that code follows, and the program then read zeros where the console reads instructions. Found by the camera tours of the wide view (`tools/check_wide.py files`):
- $BCFA00, the boxes by number (docs/loader.md): 15 records of 8 bytes, then code. $BCFC62-$BCFC90 read records with higher numbers: 292 bytes of the code up to $BCFCC7 were seen read. In level 16 the memory differed from logic frame 2060 on.
- $B3D221: 40 bytes, then code. $B3D1FA and $B3D205 let the index go up to $30 (`cmp #$31`) and read two bytes at +2: 12 bytes of code, $B3D249-$B3D254. In level 46 the memory differed from frame 4803 on.
- $F9EA58, one byte of code (an `rts`), read at $B9D116 with the data bank $F9, in which the scripts lie below $D000 and this code above (levels 22, 44, 47).

No play can show all such places, and they cannot be counted from the code either: 707 instructions read the ROM with an index, 671 of them with an index of 16 bits; 229 tables have code within reach behind them, and
116917 of the 127671 bytes of code lie within reach of some 16-bit index (a scratch tool, `reach.py`; an indirect read through a pointer is not even in that number). So all code is kept, and the zeros, too: what the
program makes of the files is the ROM, and no read can fall beside them. `tools/check_assets.py catalogue` fails if a single byte is in no file.
The data itself was never the problem: of the bytes that are no instruction and not 0, none was outside the files, also not the 361680 that no watched play has read to this day (457077 before the camera tours and two more seeds were watched: 1154 plays now).
What still rests on plays is only the *names*: whether a stretch is called `read` or `unexplored`, `code` or `code_as_data`, and which blocks of the tile sets are known to be tiles.

The program contains none of this; the files are made from the player's ROM at the player's computer, as before (`packaging/rom_check.py`).

Making it anew: build with `PC_DEFS=-DPC_ROMWATCH PCB=build/watch`, `tools/find_assets.py watch --exe build/watch/dkc2_headless` (more plays add up in `build/romwatch.npz`; `--tours 71,43` are the camera tours of the wide view, which show the parts of a level that a play does not get to), `tools/find_assets.py colours --exe ...` in the same way (`build/colourwatch.npz`: the colours of the PNG files, and which blocks of the tile sets are tiles at all, so it decides the cut of the files, too), then
`tools/find_assets.py`. Both `.npz` files have to be in `build/`: with the two of 2026-12-24 and the same `build/disasm.json` the tool writes the three files again byte for byte (tried); without `colourwatch.npz` it makes another table (625 files instead of 697: no sheets of tiles, all pictures grey; tried). **After a release change the table only for a reason:** a folder that lacks something the new table wants is refused, and the player is asked for the ROM again. A folder that
holds more than is wanted goes on working.

| folder | what | format |
|---|---|---|
| sprites/pictures_N-M.png, .json | pictures of the objects, 64 numbers in a file, put together as one sees them in the game; beside it which sprites each is made of | below |
| sprites/*.txt | the list of the pictures, their boxes | text |
| tiles/set_NN_K.png | the K-th block of tile set NN, if it is tiles and was seen in the game | below |
| tiles/set_NN.bin | the other blocks of that set: maps, pictures of 256 colours, never seen | plain pieces of the ROM |
| tiles/set_list.txt, tables/registers.txt | which blocks a set has and where they go; sets of values for the picture chip | text |
| palettes/layers_*.png, objects_*.png | colours, by their address | below |
| levels/layout_NN_map.txt, _blocks.txt, _terrain.txt | the layouts, unpacked | text |
| levels/stages.txt | which number is which stage, the camera's sets, the looks, each stage's description | text, below |
| levels/things.txt | the things of each stage: kind, place, which thing | text, below |
| levels/*.bin | the rest of what was read in the stages' bank, the recorded demonstrations | plain pieces |
| texts/*.txt | what is said, the places of the maps with their names, menus, bonus rooms, staff roll | text |
| sound/sample_NNN.wav | the 219 samples, by their number in the list at $EE0D86 | WAV, below |
| sound/*_list.txt, song_samples.txt, song_effects.txt, common_samples.txt | lists: samples, songs, the samples and effects of each song, the samples that every song has | text |
| sound/song_NN.txt, sound/effects_ADDRESS.txt | the 35 songs and the 8 blocks of sound effects, a command or a note in each line | text, below ("Scripts") |
| sound/program.bin | the sound chip's program | plain piece |
| objects/animations.txt | the list of the 832 animations and their scripts, a command in each line | text, below ("Scripts") |
| objects/script_numbers.txt | for each kind of thing the address of its spawn script | text |
| objects/spawn_scripts.txt | the spawn scripts: what a new object gets (animation, colours, fields) | text |
| objects/*.bin | the spawn scripts and what else lies in their bank; a packed block behind the animations | plain pieces |
| screens/tiles_XXXXXX.png | the tiles of a packed block that a screen's own code unpacks (title, menus, map, endings), if a play showed them; XXXXXX is the block's address | as tiles/, below |
| screens/words_XXXXXX.txt | the other such blocks, as the words they unpack to: maps of the screens | text, below |
| screens/pictures.bin | what else was read in bank $ED | plain pieces |
| levels/demonstrations.txt | the three demonstrations: level, entrance, buttons and for how long | text, below |
| tables/bank_XX.bin | all other tables that were read, by bank | plain pieces |
| program/ | the five files with the original's code, see below | plain pieces |
| unexplored/ | neither code that ran nor seen read, by bank or by what lies around it; `empty.bin`: the stretches of 64 and more zeros that nobody read | plain pieces |

What has no form of its own yet, or is not understood, is a plain binary file (`.bin`): 110 files with 598977 bytes of the ROM (14.3 %; 148 files and 22.0 % until the morning of 2026-12-25). The other 618 files
are WAV (219), PNG (220), JSON (54) and text (125) and hold 3597529 bytes of it (85.8 %; 2202 bytes lie in two files, each of which holds its thing whole).

## What stays binary, and why
| files | bytes | why |
|---|---|---|
| objects/scripts.bin | 942 | $FF0000-$FF047D, in front of the spawn scripts: a line of text with the day the game was assembled, and small tables read by several parts of the game; not followed one by one |
| objects/animations.bin | 1855 | bank $F9 behind the animations' scripts, beside its two packed blocks (screens/): 1101 bytes at $F98FB3 that only the search for an animation's routine read (`is_animation_routine`), and 754 bytes at $F9CD0C behind the last packed block, read by the unpacker's code but no block that unpacks by itself: not followed |
| objects/script_numbers.bin | 23 | read behind the table of the kinds of things; zeros, and 15 bytes at the bank's end |
| sound/program.bin | 3462 | SPC700 code of the sound chip; a program, not a list |
| levels/stages.bin | 1980 | what else plays read in $FD0000-$FD5FED that is no colours and no part of levels/stages.txt: colours that move on the maps (docs/shop.md) and others; not followed one by one |
| levels/demonstrations.bin | 6 | $FE9350, six zeros that a play read; the place where the makers' recording mode would write lies behind them (docs/kernel.md) |
| screens/pictures.bin | 1210 | what plays read in bank $ED beside the packed blocks (which are screens/tiles_* and screens/words_* now): small pieces, not followed |
| tiles/set_NN.bin (42) | 97834 | the blocks of a tile set that are not tiles (maps, pictures of 256 colours), and tiles that no play showed: without having seen one on the screen nothing says that a block is tiles, or of how many bits |
| palettes/palettes.bin | 400 | what was read at $FD5FEE-$FD79E1 outside the lists of colours that have files of their own |
| tables/bank_XX.bin (24) | 176405 | everything else that plays read, by bank: many small tables whose meaning is in the documents of their areas or unknown |
| program/ (5) | 186279 | code of the original, see below |
| unexplored/ (30), unexplored/empty.bin | 46774, 81807 | nobody knows what it is; zeros |

None of this stands in the way of the game: a plain file is read as it is. A form is added when its way there and back gives the same bytes for all files of the kind, and then the table changes (see "The catalogue").

## Forms
The ending of a file's name says its form. `form_write` makes the file from the bytes of the ROM, `form_read` those bytes from the file; the table's SHA-1 is that of the bytes, so whatever the form is,
nothing but the ROM's own bytes gets into the game. A file with a form of its own holds its thing whole, also a byte that it shares with a neighbour (one: the first of sample 0 is the last of song 15).

**Samples, `.wav`**: 16 bits, one channel, 32000 a second, the sound chip's own rate; so a note of the pitch "as it is" sounds like the file. The loop, if the sample has one, is in a `smpl` chunk,
where sample editors look for it. The chip's packed form (BRR, 9 bytes for 16 samples) cannot be got back from the sound alone, because different bytes can give the same sound. So the bytes of the ROM (loop point, size, BRR) stand in a chunk
`brr ` at the end, which players skip, as umihara-kawase does it. When a file is read the program makes the whole WAV again from that chunk, and it has to be the file, byte by byte.

**Pictures of objects, `.png` and `.json`.** A picture lies in the ROM as a head, the places of its sprites and their tiles (docs/level.md, "Pictures"). The PNG shows the drawings put together, 512 dots
wide, in the order of their numbers; the JSON has heads and places, and where in the sheet each drawing is. The sprites were once cut out of whole drawings: where two of them overlap, both have the same dots.
That holds for all 56046 tiles of the 3254 pictures, so every tile is cut out of the drawing again, and no copy of the bytes is needed; `sheet_write` refuses a drawing where it does not hold.
The first pictures (numbers up to 177) have no tiles of their own and stand only in the JSON.
Colours: a dot is `16 * line + value`, value 0 is see-through. Which 15 colours a picture has is not in it, so it was watched: `tools/find_assets.py colours` plays and notes each tile on the screen with its
colours; if these are in the ROM, their address goes into `pc/src/assets_colours.h`. A picture gets the colours that at least half of its tiles were seen with (2538 pictures in 2141 plays: all levels with seeds 1 to 9, the camera's tours of all levels at +43 and +71, the scenarios and all recorded plays). If all pictures of an animation that were seen have the same colours, the
animation's others get them, too (212; concluded, not seen). The other 504 of the 3254 are grey, `17 * value` (776 until 2026-12-25, with 685 plays). Of the tiles of the tile sets 610 are grey (1297 before).
Two other ways to conclude colours were tried on 2026-12-25 and are not used: the spawn scripts name colours and an animation, but for 216 of 953 pictures that were seen the play showed other colours
than the script names (the object's code changes them); animations joined by `call_and_start` share colours no more often than not (24 of 222 groups have several).
The game never looks at a PNG's colours, and the program does not either when it reads a sheet of pictures or tiles back: it takes the dots. So the colours of these two kinds are guarded only by the checksum in `contents.txt`
like every byte of every file, not by the table's SHA-1 (which is that of the ROM's bytes); a sheet in other colours with a list made to fit would be read, and would give the same game.

What is grey, and why: a picture that no play showed, and whose animation gives no answer, has no colours known to us. The ROM does not say which colours belong to a picture: the object's code chooses them while the game
runs. So grey says "never seen", it is not a fault of the file; the dots are right all the same (they are what is checked), and the game never reads the colours of a PNG. More plays (`tools/find_assets.py colours` with other seeds,
recorded plays of the later worlds) make the number smaller; after that `tools/find_assets.py` and a new build. A folder that a player already has goes on working as it is, with its pictures in the colours of the day it was written (the program reads only the dots); it is written again only if
the cut of the files changes, as when a block of a tile set is newly known to be tiles.

**Tiles, `.png`**: 16 in a row, in the order of the ROM, in the colours each was seen with (tiles of 2 bits: `16 * line + 4 * part + value`), else grey. A chunk `snES` has the bits per dot and the number of bytes.
A block is taken for tiles if a tenth of its tiles that are not empty was seen on the screen as such.

**Packed blocks.** They are unpacked in the files. The original's packer did not always take the shortest way (it is 5 % longer than the best for its format), and its rule was not found; so the file has a record,
too, of which command it took at which place (in the PNG in `snES`, in a text behind `packed:`; `assets_packed.c`). The record holds no contents but the 39 bytes of the block's head. From data and record come
the packed bytes of the ROM, and what a command repeats is checked against the data. The game unpacks them itself as ever, so nothing changes in time or memory.

**Scripts, `.txt`** (`assets_scripts.c`): animations, songs and sound effects are rows of commands of different lengths. In the file a command is a line: its name, then its numbers as in the
other texts. The names are ours, from what the commands do (docs/anim.md, docs/sound.md); the head of each file lists them with their numbers. A number alone in a line is a byte that is no
command. In front of a line stands its place (in the bank for the animations, in the sound chip's memory for songs and effects), so that one finds what `go_to 1234` names; the place is not read.
A routine that a script calls has its name behind it as a remark if the readable C has one (`call D853    # kanim_fall_if_active`); the gates of `wait_for` have none, they are cases in `gate()` of c/anim.c.
The way back is the same for all: a name gives the command's byte, a number its bytes, and a line must have exactly as many bytes as its command; a name that is no command is refused.
- **How the lines are found.** The program follows the scripts as the game does: from the list of the animations (or a tune's 8 channels, or the list of the effects) command after command, to every
  place a command names. What nothing leads to is written as commands, too, if it reads as such, with the remark "from here on: nothing leads here" (in the animations: scripts that only the game's code
  names, 12 of them by c/anim.c; in the songs: mostly pieces that no tune plays), else as single bytes. `tools/check_assets.py catalogue` reads the files with tables of its own, written from the
  documents, and looks whether every place that a list or a command names inside the file is the beginning of a line with a command: it is, in all 44 files.
- **objects/animations.txt** is bank $F9 from its beginning to the end of the last script ($F98FB2): `list:` with a line for each animation (where its script begins, a value for the object), then
  `scripts:`. A picture is `show time picture`; the picture is 4 times its number in sprites/. Behind `again` a `00` follows nearly always, which nothing reads; it is written as a byte.
  What lies behind the scripts in that bank ($F98FB3-$F9CFFF) is something else: two packed blocks of the second ending's screen (screens/tiles_F99400.png, screens/words_F9C775.txt) and 1855 bytes that stay `objects/animations.bin` (name by its place only).
- **sound/song_NN.txt, sound/effects_ADDRESS.txt** are blocks for the sound chip: `block` (where it goes, how many words), then for a song `tune` (the places of its 8 channels, two tempos) and
  `tune_at` for each further tune, for effects `effects` (how many) and `effect_at`. Notes are written `c-0` to `a#7`, twelve to the octave, with their length behind them; the names take the lowest
  note for a C, which is only a name: what is heard depends on the sample and the transposition (probably never a C). After `length_for_all` a note has no length, after `long_lengths` two bytes, the high one first:
  the program knows which by following the channel, and carries it over the calls. No place was found that is read in two ways.
  The block of the common effects says it is 5 bytes longer than it is; those are the first bytes of the next block, and they are in both files (written as what they would be as commands, with the remark).
  Songs 38 and 39 are only a `block` of no words. Song 2 begins at the last byte of song 1, song 16 and others share nothing; a shared byte is in both files.
- What is **not** understood or not named: the values of most commands are the sound program's and the game's own numbers (samples by their place in the song's list, effects, fields of an object, pictures);
  they are written as numbers. The files can be read and changed with an editor, but a changed file is refused as every changed file is (there are no mods): what the game gets has to be the ROM's bytes.

**Things and stages, `.txt`** (`assets_text.c`): numbers only, cut into lines as the game reads them, with remarks.
- **levels/things.txt**: the 196 words that say where a stage's list begins (bank $FE), then the lists, one behind the other ($FE0400-$FE934F): a thing in each line: a word with kind (last digit),
  margins and group; x; y; its kind of thing times 2 (a line of objects/script_numbers.txt). A word alone with kind 0 ends a list. Each list has its place in front.
- **levels/stages.txt**: the 206 words of $FD0000 (where a number's description begins); then $FD470E-$FD5FED: 18 sets for the camera (8 bytes), 52 looks (21 bytes; 51 are used), the 206
  descriptions as `read_stage` (c/loader_stage.c) reads them: kind; look and layout; how the Kongs come in; the entrances; the exits; the ways that open on the map. Remarks say what a line is.
  `catalogue` looks whether each list and each description begins where the game's own pointers say, and ends as such a thing ends.
- **levels/demonstrations.txt**: $FE958E, 332 bytes. Four words: where the recording of each turn begins in bank $FE (the fourth turn takes the first again). Then the recordings, each
  with its place in front: a word that says after how many of its bytes it is over, the level, the entrance; then a line for each stretch of the play: the buttons held and for how many frames
  (`read_demo_pads` in c/kernel_pads.c). Between two recordings lie a few entries that are never played; they are lines like the others.
- **screens/tiles_XXXXXX.png, screens/words_XXXXXX.txt**: the 19 packed blocks that the code of a screen names itself (docs/title.md) and no list of the ROM does. They were found by who read them:
  in the watched plays the unpacker ($BB8D91-$BB91AE) is the first reader of every byte of a block but its first, which nobody looks at; a block is taken if it unpacks to a whole number of
  words. (Finding blocks by the unpacker's use is how ../dkc3/tools/assets_map.py does it; the unpacker and the record of the packer's commands are ours, pc/src/assets_packed.c.)
  A block of which at least half the tiles were seen on the screen is a sheet of tiles like those of the tile sets (7 blocks, 65268 bytes of the ROM); the others (12 blocks, 12977 bytes) are
  text: the unpacked words, 32 in a line, and behind `packed:` the record of how the original's packer had put them, as in the layouts' maps. By their sizes most are maps of a screen
  (probably all: $700 bytes are 32 x 28 words); which screen a block belongs to is in docs/title.md by its address, not in the file. A block that no play unpacked is not found this way
  and lies in tables/bank_XX.bin or unexplored/ as before.
- **objects/script_numbers.txt**: $FBE800, a word for each kind of thing up to the first 0 behind the largest that a list names (2079 words).
- **objects/spawn_scripts.txt**: bank $FF from $FF047E to the end of the last script ($FFFF3A; 64188 bytes), the scripts that say what a new object gets (docs/loader.md, `run_script` in c/loader_spawn.c).
  `list:` the 274 scripts that the game's code asks for by number, one address in each line (13 of its entries are no scripts: the program does not judge them). `scripts:` a command in each line, in the
  way of the other scripts above: the place in the bank, the command's name, its numbers. A command is a word of the game ($8000 `end`, $8100 `animation` ...); `set` is a word below $80, the field of the
  object, and its value. The names of the commands are ours, after what `run_script` does with them. The scripts are found from the list, from objects/script_numbers.txt and from `include`.
  Between the scripts lie tables of other parts of the game (about 5900 bytes; which part of the game reads which was not followed): a word in each line, no name.
  A row that nothing leads to and that reads as a script from its first word to an `end` is written as one, with the remark "nothing leads here, probably a script" (91 rows): the reader does not care.
- What stays plain in those banks: `levels/stages.bin` is what else plays read in $FD0000-$FD5FED and is no colours (moving colours of the maps and others; not followed one by one);
  `objects/script_numbers.bin` are 23 bytes that were read behind the table.

**Colours, `.png`**: a field of 8 x 8 dots for each; colour i of the PNG's own list is the i-th word at the address in the name. 16 in a row for layers, 15 for objects.

**Text, `.txt`**: a number has two hexadecimal digits for each byte, highest first; `"..."` is letters; `0:` in front only counts, `#` begins a remark. The first line says what the columns are.

| kind | bytes | share of the ROM |
|---|---|---|
| pictures: tiles | 1793472 | 42.76 % |
| tiles, packed | 805080 | 19.19 % |
| tables and lists that were read | 330805 | 7.89 % |
| samples | 222999 | 5.32 % |
| maps, packed | 142946 | 3.41 % |
| code that was seen running | 126961 | 3.03 % |
| blocks of the maps, packed | 100910 | 2.41 % |
| songs | 91853 | 2.19 % |
| pictures: heads and places | 86074 | 2.05 % |
| zeros that nobody read | 81897 | 1.95 % |
| texts | 80847 | 1.93 % |
| tiles | 72320 | 1.72 % |
| only sent by DMA | 66377 | 1.58 % |
| **unexplored** | 59048 | 1.41 % |
| code never seen running | 58263 | 1.39 % |
| lists known by their format | 34906 | 0.83 % |
| colours | 20480 | 0.49 % |
| terrain | 9436 | 0.22 % |
| sound effects | 5136 | 0.12 % |
| the sound chip's program | 3462 | 0.08 % |
| code that is read as data | 869 | 0.02 % |
| code that only the interpreter runs | 163 | 0.00 % |
| all | 4194304 | 100 % |

A whole bank of scripts ($F90000-$F9CFFF) counts as read, because `is_animation_routine` in c/objects.c searches it; the plays alone did not reach all of it.

## Code that is still kept, and why
Five files hold code of the original:

| file | bytes | why | can go when |
|---|---|---|---|
| program/start_code | 490 | $8083F7-$8085E0. Four copy protections add this code up or look at words of it ($B5ED70, $B3C2xx, $B3DF66, $B6819C) and spoil the game if it is wrong | the readable C of all four has the result in it instead of the sum |
| program/not_translated | 163 | code at $B6AF2F-$B6AFE6, $B389F0-$B389FC and $B39823-$B3982B (a camera tour of level 20) that the disassembler does not know: the interpreter runs it (levels 96 and 155, seed 1) | both places are entry points in `cfg/` and so translated |
| program/read_as_data | 379 | operands and code that were seen read as data (a table index past the end, as at $BCFA78 and $B3D249, or `lda #` read again), two readers that never ran ($B6ADDF, $BBBE1D), and the five instructions that `is_animation_routine` looks for | their readers are readable C that does not read them |
| program/seen_running | 126961 | All other code that was seen running. The program has it as C and never runs these bytes, but the game may read any of them as data ("Nothing is left out") | never, unless every reader of the ROM is readable C that is known not to leave its table |
| program/not_seen_running | 58263 | Instructions that the disassembler only concluded. They are translated, too; but nobody has seen them run, so some may be data, or be cut wrongly, and then the interpreter needs the bytes, as it did at the two places above: with zeros in their place the game would stop with an error | piece by piece, as `make cover` sees more code running |

The sound chip's program is SPC700 code. It is needed: the program emulates that chip and the game sends it over at the start.

## contents.txt
Written last. `dkc2 assets 2`, then for each file its name, its size, its CRC-32 and the number of its bytes in the ROM, and in the lines below it the places in the ROM (`offset+bytes`, hexadecimal); the last line is `end` and the CRC-32 of all
before it. It makes a folder readable for a later version whose files are cut differently. `dkc2 assets 1` is
the list of the first step (all files plain, no number of bytes in the ROM). Such a folder is read, and written again in the forms of today; no ROM is needed for that.

## Order of events
- Import: everything is written into `assets.new`; when all files are there, each is flushed to the disk (together on Linux, by `syncfs`: 0.2 s instead of 3); `contents.txt` last; all of it read back, checked and compared with the ROM; then the folder is renamed.
  A damaged `assets` goes to `assets.old1` just before and is removed just after. What an interrupted import leaves is never used and goes away at the next start or import.
- Start: every file's presence, size and checksum; names and places of the list (nothing outside the folder or the ROM, no place twice); then the program's own table: all there, SHA-1 right. Only then the ROM
  array is touched. If anything is wrong, a sentence names the file, and the program takes a ROM lying beside it or asks for one.
- Other ROMs are refused as before (only USA 1.1; the copier's 512 bytes are allowed).
- Without a place to write, the game runs from the ROM this once and says so.

## Where the player's files are
`--folder`, if given. Else beside the program, if one can write there. Only else the system's usual folder. The rule and the move of files from versions until 2026-12-25, which kept using the
usual folder once it had files: docs/frontend.md, "The player's files". A finished `assets` folder beside the program is used even if nothing can be written there.

Those versions left a copy of the ROM, `dkc2.sfc`, in the usual folder. It is removed when `assets` has been read back and checked, and only if it is that file in that folder with the ROM's size and SHA-1. No
other ROM is ever touched, in particular none beside the program or in a folder given with `--folder`. If the files move to the program before that
(docs/frontend.md), the copy moves with them and stays: beside the program it is the player's.

## What a player with older files sees
- **Files of a version of 2026-12-24** (the plain ones, `dkc2 assets 1`, and the readable ones, `dkc2 assets 2`, both without `program/seen_running.bin`): the code that was seen running is not in that folder, and the program does not have its bytes either. So this cannot be
  done without the ROM. The start screen says "The folder assets was made by another version of this program and lacks a part of the game that this one needs (program/read_as_data.bin). Please give me your ROM once more,
  and I make the files again."; the game is not started from the old folder. With the ROM the folder is made anew. If the ROM lies beside the program, that happens by itself and nothing is asked
  (tests `older_files`, `earlier_table`). The zeros that the older folder lacks are no reason to ask: zeros are zeros. A folder that has all bytes in older forms would still be read and written anew without the ROM
  (`assets_older`), but no such version was ever given out. Neither of the two versions was published, so only somebody who built them has such a folder.
- **Files of the version published in the night to 2026-12-25** (animations, songs, things and stages still plain files): the folder has every byte, so nothing is asked. The game starts from it, and
  the folder is written anew in the forms of today, without the ROM: 698 files before, 708 after, 55 of them new or changed (test `published_table`; needs `--published`, a headless program with that table). That version was not given out either.
- **A version from before there were asset files** (it kept a copy of the ROM, `dkc2.sfc`, in the system's usual folder): the program finds that copy or a ROM beside itself, makes `assets` in the usual folder, where the
  settings and saves are, and then removes the copy there. Settings, battery memory and states stay and load (test `upgrade`).
- **A damaged or missing file**: nothing of the folder is used. The start screen says which file it is, as "The file assets/sound/song_01.bin is missing.", "... is damaged: it has 5 bytes instead of 9.",
  "... is damaged: its contents are not what this program wrote." or "... are not what was in the ROM.", and asks for the ROM once more; with it the folder is made anew.

## How long it takes
Median of five, measured with a small program that has only the asset files in it (2026-12-24; the first four lines on a very busy computer, load 87-111, the last at load 20):

| | import | start: reading and checking | files | bytes |
|---|---|---|---|---|
| all plain | 6.93 s | 0.06 s | 243 | 4031611 |
| + samples | 0.94 s | 0.06 s | 455 | 4847662 |
| + pictures, colours, tiles | 1.12 s | 0.15 s | 601 | 5555891 |
| + packed blocks | 2.09 s | 0.32 s | 690 | 8227077 |
| + texts and lists | 2.08 s | 0.25 s | 698 | 8372822 |
| the same, load 20 | 1.04 s | 0.19 s | 698 | 8372822 |

With the scripts, things and stages as text (2026-12-25, the same small program, five runs each in turn, load 9.7): import 0.711 s before and 0.727 s after (median; 0.66-0.73 and 0.66-0.81),
start 0.141 s and 0.146 s; the folder has 708 files with 9655535 bytes instead of 698 with 8597991 (the list `contents.txt` counted).

Processor time at the start: 0.05 s before, 0.19 s now. The first line waited for the disk after each file; `syncfs` made that unnecessary.
The Windows program under Wine (median of three): import 2.5, 3.8, 6.5, 7.4, 7.2 s; start 0.10, 0.25, 0.23, 0.35, 0.49 s. There each file is still flushed by itself. Not measured on a real Windows.

## What was checked
All on 2026-12-24 with programs built anew from these sources (Linux headless and window, the same with `-DPC_ROMWATCH`, `dkc2.exe` by `make windows`), on a computer under load 14 to 27.

| what | command | result |
|---|---|---|
| every form there and back | a test program over all files of the table, with the address and undefined-behaviour sanitizers: `form_write`, `form_read`, compare | 697 files, 0 differ, no complaint |
| the files read by Python alone | `tools/check_assets.py catalogue` | 10089 entries, every byte of the ROM in the catalogue once or code seen running; the files give 3984755 bytes back, all as in the ROM, the other 209549 are 0; each WAV, PNG, JSON and text decoded again in Python by the documents: equal |
| the same bytes as the plain files of the first step | the 242 plain files put at their places, against what the program makes of the readable ones | 0 of 4194304 bytes differ |
| damaged files, the forms alone | random changes, with sanitizers | 109800 files: about 90 % refused by the form, 7 % give the same bytes (a remark, a colour for the eye), 3 % give other bytes, which the checksums refuse; no crash |
| plays from the files as from the ROM | `tools/check_assets.py plays --seeds 7 --replays ""`, in 71 pieces | 145 of 145 plays identical (144 levels and the demonstrations; 4000 logic frames each, all memory after each one, a picture every 100): 582255 logic frames, 5821 pictures; no read outside the files. Seed 7 is none of those the catalogue was made with |
| the same with the readable C | `... --native --levels 3,20,44,97,120,160 --seeds 7` | 6 of 6 |
| the same, with all readable C that was published by 23:30 that day | these sources together with the published state of all other areas: `tools/check_assets.py plays --native --seeds 7 --replays ""`, in 12 pieces | 145 of 145 plays identical, 58211 fingerprints of all memory (one every 10 logic frames), 5821 pictures; no read outside the files. `catalogue` with that program: the same lines; `tools/pclockstep.py` as below: 3 of 3 |
| zeros that are in no file (until 2026-12-25; now they are in `unexplored/empty.bin` and in the files around them) | `... --levels 96,155 --seeds 5 --frames 5000` | 2 of 2 identical; each reads $B9FEC0 twice at $B9EE69, a stretch of zeros that the catalogue leaves out: the ROM has 0 there and the program has 0 there. The check counts such a read and names the play; a read of anything else outside the files ends the play as a failure |
| the player's side, Linux | `tools/check_assets.py player --old <a program from before the asset files> --twin, --plain <the version with plain files>` | 7 of 7: first start and second start without the ROM (the same play, 698 files); 98 kinds of damage, each named and repaired with the ROM; killed at 24 moments of the import; full disk, folder that cannot be written; upgrade; older files; which folder |
| the same with dkc2.exe under Wine, no display, a Wine folder of its own | `... --wine wine --prefix <folder>` | first start, upgrade, older files, 98 kinds of damage: ok; the other three cannot be done there |
| the window program's own tests of the start | `tools/check_window.py first_start first_start_quit rom_beside_program not_writable disk_full as_headless sound` | all passed |
| killed while it writes | `tools/check_window.py killed` | ok: the import has 6287 steps of writing; killed at 344 of them (every 19th step on a file, every step on the list and on the folder itself), the next start finds a whole folder or none |
| no ROM data, private path or game file in what git would take | `packaging/audit.py` on a copy of the tree with the patches applied | exit 0, 319 files, no finding of the kinds ROM, TABLE, GAME FILE, PRIVATE |
| parity mode | `tools/pclockstep.py --scenario level:3,level:20,random --seeds 3 --frames 2400` | 3 of 3 runs identical with Mesen2 |
| the sound at the first start | 1200 pictures in real time, a start with the import against a start from the files, in turn | Linux, 3 pairs: 0 gaps in all six, most waiting 1660-1717 samples with the import, 1741-1802 without. Wine, 2 pairs: 0 gaps in all four. The log has the import done before the first frame; the start with it lasts 1.2 to 1.8 s longer (3.5 s under Wine) |
| no ROM in the programs | `packaging/rom_check.py` on dkc2, dkc2_headless, dkc2.exe | "no ROM data found" |

**On 2026-12-25, after "Nothing is left out"** (programs built anew after the `make disasm` of that night; load about 15; one or two processes):

| what | command | result |
|---|---|---|
| the files, read by Python alone | `tools/check_assets.py catalogue` | status 0: 11679 entries, every byte of the ROM in the catalogue once; "the files give 4194304 bytes back: the ROM, byte for byte; none is in no file"; 697 files |
| camera tours from the files as from the ROM, every read outside the files a failure, zeros too | `tools/check_wide.py --extra 71 --replays "" files`, all 144 levels in 12 pieces | 144 tours, 0 failed (25 failed before) |
| plays from the files as from the ROM | `tools/check_assets.py plays --seeds 7 --replays ""` in 36 pieces | 145 of 145 plays identical, 582255 logic frames, 5821 pictures (level 6 stops at `stp` $B4B31A in both); no play read a zero outside the files any more |
| parity mode | `tools/pclockstep.py --scenario level:3,level:20,random --seeds 3 --frames 2400` | 3 of 3 runs identical |
| the player's side, Linux | `tools/check_assets.py player --old ... --twin <a program of the day before with the same front end> --plain ... --step3 <the program published on 2026-12-24>` | 8 of 8 (`older_files` now expects the ROM to be asked for; `earlier_table` is new) |
| the same with dkc2.exe under Wine | `... player first_start older_files earlier_table --wine wine --prefix <folder>` | 3 of 3 |
| no ROM in the programs | `packaging/rom_check.py <ROM> <program>` | dkc2 and dkc2.exe: "no ROM data found". dkc2_headless: one finding, 32 bytes at every 4th byte inside the machine code of a translated routine (`chunk_062`: the ends of jump instructions, ff and 00 in turn, like a striped stretch at ROM offset $332400). It is chance and not data of the game; it came with the new translation and has nothing to do with the files |
| a hole put in on purpose: 74 bytes of code behind the boxes ($BCFA78) left out of the table again | the three checks above on that table | all three notice: `catalogue` "74 bytes of the ROM are not in the catalogue"; the tour of level 16 "OUTSIDE 3CFAC0 read by the CPU at BCFC68, frame 3808" (level 3 passes); the program itself at the import: "This program's list of the files in assets.new does not cover the whole game." |

Not repeated on that day: the sanitizer and damage runs of the forms (the forms did not change), `tools/check_window.py`, the sound at the first start, `packaging/audit.py` on packages.

**On 2026-12-25, later: animations, songs, sound effects, things, stages and two lists as text** (programs built from these sources with the published state of all other areas: `make pc window PCB=build/assets4 AREA=assets3`,
the same with `-DPC_ROMWATCH`, and `dkc2.exe`; load 7 to 11, one or two processes). The colours of the PNG files were those of the published table (`DKC2_COLOURWATCH`), so that only the new forms differ.

| what | command | result |
|---|---|---|
| every form there and back, with the address and undefined-behaviour sanitizers | a test program over all files of the table | "0 bad, 9507015 bytes in 707 files", no complaint |
| damaged files, the new forms alone, with sanitizers | random changes to animations, songs, effects, the list of common samples | 102000 damaged files: 53903 refused by the form, 36208 give the same bytes (a remark, a place in front of a line), 11889 give other bytes, which the checksums refuse; no crash |
| the files, read by Python alone, with tables of its own written from docs/anim.md, docs/sound.md, docs/loader.md | `tools/check_assets.py catalogue` | status 0: "the files give 4194304 bytes back: the ROM, byte for byte; none is in no file"; 707 files; every place that a list or a command names inside a script file is a line with a command; every list of things and every description of a stage begins where the game's pointers say |
| plays from the files as from the ROM | `tools/check_assets.py plays --levels 3,20,44,97,13,120 --seeds 7 --replays ""` | "6 of 6 plays identical from the ROM and from the files, no read outside them; 24006 logic frames, 240 pictures" |
| the same, every sixth of all levels and the demonstrations | `... --levels all --seeds 7 --replays "" --part 1/6` | "25 of 25 plays identical from the ROM and from the files, no read outside them; 102135 logic frames, 1021 pictures" |
| parity mode | `tools/pclockstep.py --scenario level:3,level:20,random --seeds 3 --frames 2400` | "3 of 3 runs identical" |
| the player's side, Linux | `tools/check_assets.py player --old ... --twin ... --plain ... --step3 ... --published <a headless program with the table published before>` | 9 of 9 ok: first start (708 files), 105 kinds of damage (among them a number and a command's name changed in an animation, a song and the effects, with the list made to fit: refused with the file's name), killed at 24 moments, no room, upgrade, older files, earlier table, published table, which folder |
| the same with dkc2.exe under Wine, no display, a Wine folder of its own | `... player first_start published_table earlier_table older_files --wine wine --prefix <folder>` | 4 of 4 ok |
| no ROM in the programs | `packaging/rom_check.py <ROM> dkc2 dkc2_headless`, and `dkc2.exe` | "no ROM data found" for each |
| faults put into copies of the sources, each built into a small program with only the asset files, then `catalogue` | `build/scratch/assets4/faults.sh` (a scratch script) | 9 of 9 noticed: two commands of the animations with each other's byte, in writer and reader alike ("objects/animations.txt: the commands"); the same in the songs; the names of two notes swapped; the reader alone giving another byte (the program itself: "its contents are not what was in the ROM"); an entrance of a stage cut as 4 bytes; a thing cut as 3 words; `rider` one word too short; a note behind `length_for_all` read with a length ("call_times 20 141A names 141A, where no command begins"); a look cut wrongly |

**The spawn scripts as text** (the same day; the same commands): there and back "0 bad, 9742088 bytes in 708 files"; `catalogue` status 0 with 708 files; plays
"6 of 6 plays identical" (levels 3, 20, 44, 97, 13, 120) and "24 of 24 plays identical from the ROM and from the files, no read outside them; 96024 logic frames, 960 pictures" (`--part 2/6`);
lockstep "3 of 3 runs identical"; player 9 of 9 ok with 109 kinds of damage (a number and a command changed in the spawn scripts, a number in the things and in the stages, each with the list made to fit)
and the folder of the step before read and written anew ("708 files before, 709 now, 4 of them new or changed"); dkc2.exe under Wine: first_start and published_table ok; `rom_check.py`
on the three programs: "no ROM data found"; four more faults, all noticed: two commands with each other's word, `beside` a word too short, the reader alone giving another word, every word below
$8000 taken for a field. Import 0.674 s (0.670 before), start 0.139 s (0.137), 709 files with 9886532 bytes.

**More colours, the demonstrations and the screens' packed blocks** (the same day; programs with these asset sources and ui_files.c, everything else as published, built by a scratch script because
other areas' unfinished edits were in the tree). With the new colours alone: there and back "0 bad, 9745473 bytes in 709 files"; `catalogue` status 0; plays 6 of 6 and "24 of 24 plays identical"
(`--part 3/6`); player 9 of 9; lockstep "3 of 3 runs identical". Then with demonstrations.txt and screens/: there and back "0 bad, 9863149 bytes in 728 files"; `catalogue` status 0 with 728 files
(.bin 598977 bytes of the ROM, 14.28 %); plays of levels 3 and 20 and of the recorded plays attract_1, attract_2, credits_1, ending_1, e2_1, k_all_1, kl_0_1, contest_1 (title, menus, map, both endings):
"10 of 10 plays identical from the ROM and from the files, no read outside them; 65075 logic frames, 647 pictures"; "24 of 24 plays identical" (`--part 4/6`); player 9 of 9 with 111 kinds of damage,
the published folder read and written anew ("708 files before, 729 now, 130 of them new or changed"); lockstep "3 of 3 runs identical"; dkc2.exe under Wine: first_start and published_table ok;
`rom_check.py` on the three programs: "no ROM data found"; three more faults noticed (a recording's head cut as 2 words; the screens' words 16 in a line; the unpacker copying an even number of bytes only).
Import 0.854 s (0.775 before, the same five runs in turn, load 20), start 0.184 s (0.168); 729 files with 10008682 bytes (698 with 8597991 before the day's work).

Not repeated on that day: all 144 levels from the files (97 were played, and 8 recorded plays), the recorded plays from the files, `tools/check_window.py`, the sound at the first start, the camera tours from the files.
A changed readable file: the test `damaged` changes a number, a command's name and a note in the new texts and makes the list fit; each is refused at the start with the file's name, and with the ROM the folder is whole again.

Faults put in on purpose, all noticed:
- in a readable file, with `contents.txt` as it was and with it made to fit: a sample's sound, a sample's bytes for the chip, a colour (layers, objects), a dot of a tile (plain set, packed set), a dot of a picture, a place in a
  picture's list, a digit and a letter of a text, a digit of a layout and of a list: 24 of 24 refused at the start, with the file's name;
- in the program's forms, so that it reads its own wrong files without complaint: the sample's filter, red and blue of the colours swapped, tiles mirrored, numbers with the bytes the other way round, a picture's colours taken
  one place further: 5 of 5 found by `catalogue`;
- one byte wrong in what the program holds after reading the files (a sample, a colour, a picture, a tile, a map, the terrain of level 3): 6 of 6 found by `plays`;
- 40 bytes of the ROM, and 36 as 16-bit numbers, linked into dkc2_headless: both found by `packaging/rom_check.py`.

## Not tried
A real Windows and macOS; a real disk that fails; a folder on a network drive. The recorded plays (398 files in build/lockstep) were compared from the files in an earlier run that day, with a program from the same sources and seed 5 (539 of 541 plays; the two were the reads of zeros above,
which then still counted as failures); that run was not repeated with the programs built last.
Whether the WAV files sound right was not heard: their samples are those Python works out from the ROM by docs/sound.md.
