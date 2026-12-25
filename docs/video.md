# The picture
Program: pc/src/ppu.c (HDMA, when a line is drawn), pc/src/video_beam.c (drawing), pc/src/video.h (the picture's layout, for frontends), pc/src/video_stats.c (counts what is used).
Checks: tools/check_video.py (pictures against Mesen2), tools/video_stats.py (the tables below).

## How it is drawn
The chip works on a line of 341 dots like this: the 256 pixels come out at dots 22-277; the tiles they are made of are fetched at dots 0-263; at the same time the sprites of the *next* line are looked up in OAM (dots
0-255), and their tiles are fetched at dots 270-339. Each of these uses the registers as they are at that moment. `ppu_draw(line)` only notes that the beam has entered a line. Before any write to $2100-$213F
(`ppu_before_write`, called by bus.c; HDMA does it itself, byte by byte), and at the end of the line, everything up to the present dot is done. Since the game's HDMA writes at dots 282-319, when all pixels
are out, nearly every line is one piece.

Consequences worth knowing:
- HDMA at the end of line L is seen from line L+1 on. The sprites of L+1 were looked up before it, and their tiles are being fetched while it runs.
- The sprite lookup skips lines in forced blank: the first line after the picture is switched on has no sprites.
- 32 sprites and 34 tiles in a line. With too many tiles the *lowest* sprite numbers lose theirs, since they are fetched last. The lowest number is in front, whatever its priority; the priority only counts
  against the layers.
- $2103 bit 7 (title and other screens) makes the sprite the OAM address points at the first one.
- Where the sub screen is empty, colour maths takes the fixed colour and does not halve. "Always black" ($2130 bits 7-6 = 3) leaves halving on.
- Hi-res (mode 5): each pixel is a sub-screen pixel (left half) and a main-screen pixel (right half). In colour maths the left half is combined with the main pixel *before* it.
- $2105 is changed by HDMA inside the title picture, so a picture can have lines of both widths: it is then 512 wide as a whole, the other lines doubled.

Without console timing (enhanced) a line is drawn in one piece after its HDMA (`ppu_line`); the CPU never writes during a picture there.

## What the game uses
`tools/video_stats.py`, all 144 levels (2800 frames each, random input leaning right, seed 1) and 11,200 frames of title and demonstrations: 76,390,804 lines not blank. Every run passes the title, so
what the title uses is counted in all of them.

| register | what | values (levels and demonstrations that had them, of 145) |
|---|---|---|
| $2100 | brightness, forced blank | 00-0F, 80, 8F; every brightness in all 145 |
| $2101 | sprite sizes, tiles | 00 (145) |
| $2103 | first sprite | 00 (145), 80 (145) |
| $2105 | mode | 01 (145), 03 (145), 05 (145), 07 (145), 09 (117) |
| $2106 | mosaic | 00 (145) |
| $2107 | map of layer 1 | 1C (145), 39 (9), 58 (16), 61 (1), 67 (10), 69 (7), 6C (14), 70 (3), 71 (21), 74 (145), 76 (144), 78 (3), 79 (81), 7A (4), 7C (145) |
| $2108 | map of layer 2 | 4C (145), 5C (30), 60 (1), 67 (10), 69 (22), 6A (4), 70 (29), 71 (17), 72 (7), 74 (9), 78 (145), 79 (51), 7C (144) |
| $2109 | map of layer 3 | 00 (145), 1A (4), 58 (12), 59 (5), 5C (16), 64 (7), 68 (14), 6C (54), 70 (145), 74 (29), 79 (11) |
| $210A | map of layer 4 | 00 (145) |
| $210B | tiles of layers 1, 2 | 00 (145), 14 (144), 15 (144), 22 (25), 24 (145), 25 (14), 26 (10), 27 (16), 42 (9), 52 (28), 62 (46), 64 (145), 72 (8) |
| $210C | tiles of layers 3, 4 | 00 (145), 03 (145), 04 (5), 05 (50), 06 (78), 07 (18) |
| $211A | mode 7 borders | 80 (145) |
| $2123 | windows of layers 1, 2 | 00 (145), 30 (5) |
| $2124 | windows of layers 3, 4 | 00 (145), 03 (3) |
| $2125 | windows of sprites, colour | 00 (145), 20 (2), 30 (144) |
| $212A | window logic | 00 (145) |
| $212B | window logic | 00 (145) |
| $212C | main screen | 00 (16), 01 (145), 02 (145), 04 (26), 11 (10), 13 (145), 14 (3), 15 (16), 16 (10), 17 (71) |
| $212D | sub screen | 00 (145), 01 (145), 02 (144), 03 (3), 04 (145), 06 (4), 10 (145), 12 (1), 13 (30), 14 (8), 15 (5), 16 (17) |
| $212E | windows on the main screen | 00 (145), 02 (5), 04 (3), 16 (10) |
| $212F | windows on the sub screen | 00 (145), 01 (1), 02 (5) |
| $2130 | colour window, sub screen | 00 (61), 02 (145), 12 (2), 20 (144), 22 (144), 30 (145) |
| $2131 | colour maths | 00 (145), 01 (145), 02 (145), 20 (7), 21 (145), 22 (15), 23 (4), 24 (14), 26 (10), 31 (3), 41 (144), 42 (9), 43 (2), 44 (4), 60 (3), 63 (1), 64 (9), 86 (8), 87 (8), A4 (3) |
| $2133 | hi-res, interlace | 00 (145) |

Never seen: modes 2, 4 and 6 (so no offset-per-tile), mosaic, interlace, overscan, hi-res by $2133, the second mode 7 layer, direct colour, 16 x 16 tiles, brightness by HDMA, windows combined by $212A/B,
writes to VRAM, colours or OAM while a line is being drawn. They are drawn all the same (interlace and overscan are not), but no picture has tested them.

HDMA targets by level (all also have $2105, $2126/7, $212D, $2130, $2131, from the title and the screens before a level):

| also | levels |
|---|---|
| nothing else | 0, 9, 11, 12, 14, 15, 16, 26, 30, 31, 32, 36, 37, 39, 45, 46, 47, 97, 106, 107, 120, 121, 123, 124, 125, 128, 133, 136, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161, 162, 163, 164, 165, 166, 167, 169, 170, 171, 172, 173, 186, 189, 190, 191, 192, 193, 194, 195 |
| $210E | 2, 17, 18, 19, 38, 40, 41, 43, 44, 96, 99, 137, 138, 139, 140, 141, 174, 175, 176, 177, 178, 179, 180 |
| $210F $2132 | 3, 4, 5, 6, 27, 29, 34, 111, 112, 113, 114, 115, 168 |
| $210D $210E $210F $2110 $2111 $2112 $212C | 10, 108, 122, 126, 127, 143, 144, 146, 147 |
| $2107 $2108 $210D $210E $210F $2110 | 7, 22, 28, 116, 117, 118, 142 |
| $2108 $210D $210E $210F $2110 $2111 $2112 $2121 $2122 $212C | 20, 21, 104, 105, 110, 129, 131 |
| $2111 | 35, 145, 148, 149, 150, 187 |
| $2108 $210D $210E $210F $2110 $2111 $212C | 109, 181, 182, 183, 184 |
| $210D $210E | 23, 25, 42, 188 |
| $2108 $210D $210E $210F $2110 $2121 $2122 | 1, 130, 132 |
| $210D | 24, 134, 135 |
| $2107 $2108 $210D $210E $210F $2110 $2111 | 8, 119 |
| $2108 $210D $210E $210F $2110 $2111 $2121 $2122 $212C | 98, 185 |
| $210F $2110 $2111 $2121 $2122 $212C | 13 |
| $2107 $2108 $210D $210E $210F $2110 $2111 $2121 $2122 $212C $2132 | 33 |
| $210F | 159 |

## Compared with Mesen2
`tools/check_video.py`, parity mode, every pixel. The numbers are those the tool printed, added up by scene:

| scene | runs | equal | different | hi-res | not blank | after the program's end |
|---|---|---|---|---|---|---|
| `title`: title from power-on, every 3rd logic frame | 1 | 300 | 0 | 58 | 297 | 1 |
| `start`: menus to a new game, every 5th | 1 | 173 | 0 | 34 | 168 | 1 |
| `levels:0-195`: levels, every 40th (two of them also in a piece with every frame) | 144 | 5405 | 0 | 0 | 5255 | 5 |
| `world`: map | 1 | 24 | 0 | 5 | 23 | 0 |
| `pause`: pause, every 40th | 1 | 43 | 0 | 5 | 42 | 0 |
| `bonus`: bonus room, every 40th | 1 | 69 | 0 | 5 | 68 | 0 |
| `attract`: demonstrations, 14,000 video frames, every 60th | 1 | 210 | 0 | 9 | 209 | 0 |
| `random`: random input, 4 seeds, every 40th | 4 | 332 | 0 | 20 | 329 | 0 |
| `lives`: lives lost, game over, every 40th | 1 | 99 | 0 | 5 | 95 | 0 |
| `boss`: first boss, every 40th | 1 | 64 | 0 | 5 | 63 | 0 |
| `tour`: maps of the first world, places on them, every 40th | 1 | 127 | 0 | 5 | 126 | 0 |
| `ending`: second ending, every 40th | 1 | 154 | 0 | 5 | 153 | 0 |
| `credits`: first ending with the credits, every 120th | 1 | 264 | 0 | 1 | 263 | 0 |
| `team`: two players, team, every 60th | 1 | 42 | 0 | 3 | 41 | 0 |
| `contest`: two players, contest, every 60th | 1 | 62 | 0 | 3 | 61 | 0 |
| sum | 161 | 7368 | 0 | 163 | 7193 | 7 |

"After the program's end": pictures of the run's last logic frame that the program did not get to; they count neither as equal nor as different.

Level numbers are entered by a poke in a new game (tools/lua/random_input.lua). The rooms without a song of their own are entered through level 3; entered directly they hang in the original, too.

The logic frame numbers here belong to one list of waits (build/logic_done.json). When tools/recomp.py finds more of them, the same number is another moment: a scene that is there to show one certain picture has
to be looked up again.

Is the check awake? The same check with one rule spoiled:

| spoiled | noticed |
|---|---|
| a layer shifted by a pixel | title 5 of 24 pictures, levels 10 and 27 all |
| $2131 halves although the sub screen is empty | levels 8, 13, 119, all pictures |
| sprites of priority 3 in the wrong place | levels 9, 15, 16, 24, 30, 33, 41, 107 |
| no limit of 34 sprite tiles | level 107 from logic frame 1262 on: 28 of 48 |
| no drawing in pieces when the CPU writes | one picture, see below |
| 31 sprites in a line, not 32; or no limit | **not noticed** |
| hi-res maths with the pixel's own neighbour | **not noticed** |
| $2103's first sprite ignored | **not noticed** |

Where the last three were looked for: 31 sprites with Mesen2 in the title and levels 0-119; "no limit", hi-res and $2103 by comparing every picture of the spoiled program with the right one in 6000 video frames of title and
demonstrations, and 2400 in each of levels 120-195. So these rules are as the general documentation and Mesen2's behaviour have them, but no picture looked at proves them.

### Is drawing in pieces needed?
Yes, for one picture each time a game starts. The CPU writes $2100 inside a picture twice in every run, and nothing else that matters (the mode 7 matrix is written often, as a multiplier). Going from the menu
into the game, in video frame 957, $8F is written on line 7 at dot 101: the left part of that row is still the dim menu. The logic stands still there, so `--span` is needed to see it:
`--scenes level:97 --start 759 --every 759 --span 30 --frames 1000` gives 30 equal, 0 different; without the pieces 29 equal, 1 different (31 pixels in row 6). 
Levels 13, 33, 98, 99 and 185 also write $2100 inside a picture (up to line 75) when they are left or loaded again, but the screen is dark by then: of 2800 pictures each, only the one above changes without the pieces.

## Not tested, open
- What is listed above as never seen, and the rules nothing proves.
- Play deeper into the levels: random input stays near the start.
- The scenarios that start from battery memory of another one (`load`).
- The enhanced profile's pictures: there is nothing to compare them with. The same drawing code runs, one piece a line.
- $213E (sprite limits exceeded) always reads as "no".
- A state saved in the middle of a picture (parity only) has old lines at the top of the first picture after loading, unless savestate.c keeps `video_state`.
- Mesen2 is the reference, not a console.


## Speed
0.6 ms for a picture (gcc -O2, on a machine under load: 2800 frames take 3.5 s with pictures and 1.8 s without; levels 3, 13, 110, 195).
