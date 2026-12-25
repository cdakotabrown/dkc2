# Level: $B58000-$B5BFFF
C: c/level_sprites.c, c/level_map.c, c/level.h; c/sound.c. The pictures of the objects, the map on the screen, and the tables that say which map a level has.

| range | what | document |
|---|---|---|
| $B58000-$B5848F | sound interface | docs/sound.md |
| $B58490-$B59BFF | zeros, never used ($1770 bytes) | |
| $B59C00-$B5A94F | sprites | here |
| $B5A950-$B5B9EC | map layers: new columns and rows | here |
| $B5B9ED-$B5BAEE | a level's first screen | here |
| $B5BAEF-$B5BCA7 | layout tables | here |
| $B5BCA8-$B5BD04 | set_layout | here |
| $B5BD05-$B5C2DA | parts of the maps (table) | here |

What is solid, the camera's zones and the camera itself begin at $B5C2DB: area map.

## Camera  (pixels; the map begins at $0100, $0100)
| address | name | meaning |
|---|---|---|
| $17BA | CameraX | left edge of the picture |
| $17C0, $17C2 | CameraY, CameraYLessOne | upper edge; the second goes to BGnVOFS |
| $17D6, $17D2 | CameraStepX, CameraStepY | here only the sign counts: at which edge new tiles appear |
| $17CA | ShownColumn | CameraX & $FFF8 for which the tiles are in VRAM |
| $17CE | ShownRow | CameraY & $F8 for which they are |
| $B8, $B6, $C6 | BackX, BackMapX, ShownBackColumn | the same for a back layer with a map |

## The map
A map is a field of words: block number, + $4000 mirrored, + $8000 upside down. A block is 4 x 4 tiles = 32 bytes = 32 x 32 pixels. `MapFormat` ($0AB4) & 15 says how the words lie:

| format | lies | layouts |
|---|---|---|
| 0, 8 | column after column, 16 blocks each: levels that go sideways | 0 3 6 9 15 16; 8: 5 19 |
| 4 | rows of 32 | 4 8 |
| 5 | rows of 16 | 7 11 12 13 17 20 |
| 6 | rows of 96 | 18, and all but one of the parts of 10 |
| 7 (and all others) | rows of 80 | 1 2 14, the first part of 10 |

In play the map lies unpacked at $7F0000, its blocks behind it, both in one bank ($9A).
The one back layer that has a map (`LevelFlags` & 1) is in ROM: map $F526A7, 40 x 16 blocks by columns, blocks $F52087, tile map at VRAM $7800.

Each frame: the logic fetches (`fetch_...`), vblank sends (`send_...`). Nothing is done until the camera has crossed a tile's edge.
1. Nine blocks along the new column or row are taken apart into 36 tiles at $195A.
2. The 32 or 33 of them that can be seen go into a buffer that is laid out like the tile map (64 x 32 tiles, a ring): row $17DA, column $185A, back column $189A, back row $18DA.
3. In vblank the buffer goes to VRAM by DMA.

`update_layer_sideways/16/32/80/96` fetch column and row for one format. The level's program (area scene) calls the one that fits.

### First screen ($B5B9F1)
With the picture dark, the camera is put 256 pixels to the left of its place and moved to it in 64 steps of 4 pixels, fetching and sending as in play. LevelFlags & 4: no map, nothing drawn.

## Layouts  (21; tables with one entry each)
`LayoutNumber` $0523. Several levels share a layout and use different parts of its map.

| table | entry | sets |
|---|---|---|
| $B5BAEF | 24 bits | map, packed; $98, $9A |
| $B5BB2E | 24 bits | blocks, packed; $17B4, $9B |
| $B5BB6D | word | VRAM of the tile map; $17B6 |
| $B5BB97 | 24 bits | terrain: 4 bytes for each block (a word for its left and its right half); $9C, bank with bit 7 in $9E |
| $B5BBD6 | word | blocks with terrain; $A0. Blocks from there on are never solid |
| $B5BC00 | word | routine that reads the terrain; $17B2 |
| $B5BC2A | word | tile set; $0A8E, only if that is 0 |
| $B5BC54 | word | $0B86: $0420, layout 13 $0020, layout 16 0. Read by area loader |
| $B5BC7E | word | parts; $0B84 |

$9B holds the blocks' bank until they are unpacked, then always $80; the layer routines leave the data bank set to it.
Layout 16 has no map of its own (addresses 0) but the terrain and parts of 0. 7 shares terrain, blocks and tiles with 2; 17 with 14; 18 with 10; 19 with 5; 20 with 11, with another terrain routine.

### Parts  ($B5BD05-)
For each layout: 2 words (width and height in pixels, nominal: probably rounded), then 10 bytes for each part:

| + | what |
|---|---|
| 0, 2 | x from, to (pixels in the map; add $0100 for the level) |
| 4, 6 | y from, to |
| 8 | map format |

`LayoutPart` $0525 counts the parts; they are read by $BBB104. Layout 10 changes its format from part to part.

### Which level has which layout
Seen by loading 142 of the 144 level numbers (two were not reached: 176, 177). The layout and the part stand in the level's list (area loader), not here.

| layout | for example levels | how many |
|---|---|---|
| 0 | 0 23 24 | 11 |
| 1 | 1 20 21 | 9 |
| 2 | 2 17 18 | 7 |
| 3 | 3 4 5 | 10 |
| 4 | 9 10 11 | 15 |
| 5 | 14 15 189 | 3 |
| 6 | 7 8 22 | 10 |
| 7 | 19 96 179 | 4 |
| 8 | 35 36 37 | 12 |
| 9 | 40 41 43 | 10 |
| 10 | 45 46 47 | 5 |
| 11 | 109 110 181 | 5 |
| 12 | 107 | 1 |
| 13 | 97 | 1 |
| 14 | 108 143 144 | 8 |
| 15 | 128 151 152 | 7 |
| 16 | 27 34 168 | 3 |
| 17 | 150 | 1 |
| 18 | 159 160 161 | 9 |
| 19 | 16 30 190 | 8 |
| 20 | 98 183 184 | 3 |

## Sprites
### A frame
| step | routine | does |
|---|---|---|
| logic | sort_sprites $B5A8DA | sorts `SpriteList` |
| logic | draw_all_sprites $B59F40 | objects → OAM buffer $0200, high bits $0400 |
| logic | draw_late_sprites $B59C52 | the ones put off, behind all others |
| vblank | send_sprite_tiles $B5A919 | sends the tiles of `UploadQueue` |

### SpriteList  (25 words at $16FE, in front first)
Always the same 25 objects: $0D84, with which the counters on the screen are drawn ($BEC7FB), and the 24 from $0DE2. Order: +$14 of the object = its depth (+$02) + the picture's depth; large = in front.
One pass forwards and one backwards in each frame, no full sort: a change of depth can take some frames.

### Object fields used here
| + | name | meaning |
|---|---|---|
| $02 | OBJ_DEPTH | |
| $14 | OBJ_SHOWN_DEPTH | |
| $16 | OBJ_LOADED | picture whose tiles are in VRAM |
| $18 | OBJ_DRAWN | picture drawn last |
| $1C | OBJ_DRAW_MODE | $8000: see below; $1000 a late one stands in the level |
| $50, $51 | | shift x, y in pixels, signed |

Modes with $8000: + $4000 = not drawn here; + $4000 + $2000 = goes to the late list ($063A, 8 places, count in bytes in $0638); low 4 bits 0 = the place is on the screen; other low bits = place in the level, shifted by $50/$51.

### Pictures  (table $BC8000, 4 bytes each)
24-bit address, then the depth. A picture's number is its place in the table in bytes, so it is a multiple of 4.

| + | what |
|---|---|
| 0 | sprites of 16 x 16 |
| 1, 2 | sprites of 8 x 8; their first tile (from the object's own) |
| 3, 4 | the same, a second lot |
| 5 | tiles to load (pictures from $2C5 on only) |
| 6, 7 | second piece: place in VRAM in tiles, number of tiles (low 4 bits) |
| 5 or 8 | x, y (bytes, middle at $80) for each sprite; then the tiles |

### UploadQueue  (8 bytes each at $1732; $1730 = bytes used)
Size, VRAM word address, source, bank | $FF00 (0 = end). `UploadQueueLimit` $78: from this many bytes on no new picture begins; the object then shows the picture it still has. The level sets it: $04, $14, $1C, $2C, $54, $0B00 were found.

### Too many sprites
When all 128 are in use, draw_all_sprites stops and writes 7 to INIDISP: the rest of the picture is darker. Probably an aid for the makers. The drawing routines $B5A214, $B5A22F, $B5A3B3, $B5A3CE, $B5A567, $B5A582, $B5A718, $B5A733
(and $B59DAB, $B59DC5 for single objects) then throw away their caller's return address. They are one C function, draw_picture, and have no NATIVE line of their own.

## Bugs and oddities of the original
- Objects stand one pixel too far left (a borrow is not cleared), except those shifted to the left by $50.
- Picture $2C4 is treated in two ways: $B5A05D, $B5A09D, $B5A0BC, $B5A0D4 compare with $2C4, all others with $2C5.
- draw_object with a full sprite table loads the wrong tiles: the place of the tiles is taken before all sprites were read.
- sort_sprites goes on with the wrong one of two depths after an exchange.
- send_sprite_tiles returns 0 by chance; $80B969 writes it to BG1VOFS.

- Block words with bit $0800 are no blocks. Levels 13 and 18 read some while the first screen is drawn, probably from outside the map: that bit is left in the carry and the tiles come from an odd address.

## Never used
| address | what |
|---|---|
| $B5B9C4 | fetches a second layer in front from the same map, $4B00 bytes further on |
| $B5AE41 | its column to VRAM $7800, from $191A |
| $B5B085 | its row, from $189A/$18DA |

`SecondLayer` ($17C8), 0 or $C0, chooses its buffers and is always 0.
No jump, call, table or constant refers to the three. They are C all the same (c/level_map.c: update_two_layers, send_second_column, send_second_row) and were compared with invented values only (FORCED).
$B5B085 compares all of CameraY with ShownRow, which holds only the low byte: below y = $100 it would send its row in every frame.
$B5AA5F (the back layer's column into its buffer) is inside fetch_back_column(); the eight routines $B5A214-$B5A8D9 that write a picture's sprites, one for each mirroring and for pictures with and without
their own tiles, are draw_picture() in c/level_sprites.c.

## Checked by
`tools/ccheck.py level`, 2026-12-24: 0 differences in the 13 standard plays and in the 49 rooms named below. load_current_picture ($B59C00, called at $BEED87 only) was never met in play, only in made-up calls.
Never run: $A967 (fetch_back_column), $B336-$B33A (fetch_column_80), $9C0B, and in draw_all_sprites $9F5A-$9F68, the case "all 128 sprites in use"; that one passed with nearly full sprite tables made up (278 of 278 instructions).
`tools/playcheck.py --only level`, seeds 1-3: no play differs. `tools/results.py level`: 0.
A level's map format decides which routines run: 1 and 45 (80), 46 (96), 10 (32), 110 and 19 (16), 3 (sideways), 40 (late sprites).

A jump straight to a bonus room (49 levels: 120-127, 133-141, 151, 152, 157, 158, 160-184, 186-188) hangs on the sound CPU: see docs/sound.md, "Bonus rooms".

## Open
What $0B86 means bit by bit (area loader).
