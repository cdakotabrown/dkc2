# Ground, camera, bananas, frames of the maps: $B5C2DB-$B5FFFF
C: c/map_terrain.c (how high the ground is), c/map_camera.c (camera of a level), c/map_bananas.c (bananas), c/map_screen.c (what lives on the island's map), c/map.h.
Four parts of the game that have only the bank in common. The places, roads and names of the maps are in docs/shop.md.

Numbers in tables are hexadecimal unless "pixels", "frames" or "of 32" stands beside them. Places are pixels of the level; the picture's part of a level begins at x, y = $100.

| range | what | called |
|---|---|---|
| $C2DB-$CDDD | ground | by everything that falls or walks: $B5C3D5, $C3E1, $C3E3, $C3E7 |
| $CDDE-$E0E1 | the maps' frames and what moves on the island | the frame routines in `$20` jump here; $B5CDFD opens a map |
| $E0E2-$F0FC | camera | $E0E2 at a level's start (level_map.c), $E50D in each frame |
| $F0FD-$FFFF | bananas | $F109 at the start, $F0FD in each frame |

## Ground
The answer is a height that counts upwards: $6300 - y. NO_GROUND ($FFC0) is negative. A place is asked for with x, y; the ground is looked for there and at most two blocks further down. If the place is in solid ground up to the block's edge, the block above decides.

A block of the map is 32 x 32 pixels. Its word: bits 0-13 number, bit 14 mirrored, bit 15 upside down (not looked at here). `BlockTerrain` has two words for each block, left and right half:

| bits | meaning |
|---|---|
| 0-7 | shape, 1-4F; 0 = nothing. Numbers from 50 on do not occur |
| 8 | deep (DEEP): the ground that hurts or lets fall through |
| 9 | sticky (STICKY): honey |
| A | rope's end; B rope to hang on; C rope upright |
| D | platform; E open below: one can jump through it from below |
| F | the half is mirrored |

The shape's number picks a routine from $B5CA58 (80 entries), column 0-15 -> height 0-31 in the block:

| shapes | what |
|---|---|
| 01-08 | flat, 31 down to 3 in steps of 4 |
| 09-10, 11-19, 1A-23, 24-2E, 2F-35, 36-3A | slopes 1 in 4, 1 in 2, 2 in 3, 1 in 1, 2 in 1, 4 in 1 |
| 3B, 3C, 49, 4A | half slope, half flat |
| 3D, 3E | full; half high |
| 3F-46 | rope or post at the left edge, 4 pixels wide, beside or above something |
| 47, 48 | sticky wall, sticky half |
| 4B-4F | solid above, open below: the only shapes that have a lower edge |

GroundKind ($AC) is what the caller gets besides the height: the bits above, with the shape's number replaced by its steepness (table $B5C9B5: 0 flat - 6). GroundKindFirst ($AE) is the same for the block at the place itself, with the number of the shape.

How the map lies in memory differs by layout. TerrainRoutine ($17B2) is set from $B5BC00:

| routine | map | layouts |
|---|---|---|
| $C510 | 16 blocks in a row | 7, 11, 12, 17 |
| $C414 | 32 | 4, 8 |
| $C60B | 80 | 1, 2 |
| $C70C | 96 | 10, 18 |
| $C82C | in columns | 0, 3, 6, 9, 15 |
| $C80D | in columns; Kongs fall through DEEP | 5, 19 |
| $C2DB | in columns, and a floor that rises (FloorY $0D54) | 20 |
| $C384 | the last fight | 13 |
| $C397 | a cabin: one height everywhere | 16 |
| $C39F | 80 in a row; while ColdTime runs the water's surface is ground | 14 |
| $C3F4 | 32 in a row; nothing above y = $0B50 until the boss object ($0654) is down there | level 13, set by $BB9352 |

(Layouts decimal.)

## Camera
All of it is $0A90-$0AFF, D is $0A00 there. The names are in cfg/ram.d/map.txt. One frame:

| step | routine | what |
|---|---|---|
| 1 | $E560 | place of the followed object ($0AE8, or else the active Kong), kept inside the level |
| 2 | $E5BA, $E5FA | wanted x: the Kong stands at PlaceLeft or PlaceRight of the picture, by the way it looks. +/- 15 pixels in 256 frames on a ship |
| 3 | $E660, $E749, $E7B9 | wanted y: by the ground below the Kong; in water, on the parrot and on demand by the Kong itself. In the air without ground in sight the picture stays until the Kong is near its edge |
| 4 | $E7C5 | zones: which the picture may show, and the wanted place inside them |
| 5 | $ED70 | the speed follows the wanted place, limited in its change; at most 8 pixels per frame; shaking; the level's edges |

A level's camera set has 8 bytes ($FD470E + n * 8): place left, place right, y, JumpRoom, shifts for easing (2 bytes), largest change of speed x, y (* 8). Byte $054D of the stage's header picks one, $054E another for the time with an animal.

### Zones
A level is divided into zones that do not overlap. The picture stays in the zone of the Kong and in the neighbours it can already see. Level list at $FD934D: a word with an offset for each level (the end is the next one's start), then 5 bytes for each zone. They are packed in three ways; $B5E389 has for each map format the level's size, a mask and a shift. Zones are sorted by their left edge. In memory, index = number * 2, zone 0 = the whole level:

| array | meaning |
|---|---|
| $7E8D28, 8E28, 8F28, 9028 | left, right, top, bottom |
| $7E9128 | kind: bits 0-1 number of neighbours below; $0C to the right (4 one, 8 two); $20 not entered; $40 sloping; $A0 not seen by the camera |
| $7E9129 | first neighbour to the right; a second one is the next in the list |
| $7E9228, 9328, 9428 | two neighbours each: to the left, above, below. Bytes, zone / 2 |

A sloping zone leads from one neighbour to another one that lies higher or lower: its edges move with the wanted place ($EA3C).

### The check of the program
$ED70 also adds up one word of the program in each frame, each a byte further on: from $8083C1 (the counter is 1 the first time that counts) to $8085DF. After $21F frames the sum + $2315 has to be $9BEA; if not, the word at $0AFD (the high byte of CameraMaxX) is counted down, so that the level ends 256 pixels too early. It is there to disturb changed copies. The PC program has the same bytes in its ROM, so the sum is right.

## Bananas
Bananas are not objects. A level has groups, each is a picture of up to 16 rows with a bit for each banana, 8 pixels apart.

ROM: list at $FDAC4B: word offsets by level, then 4 bytes for a group: bits 0-3 kind, then x and y as in the zones, then the number of its picture. Picture (table behind the word $FDAC49): number of columns, number of rows, then the bits, column after column.

| $7FA632 + n * 16 | meaning |
|---|---|
| +0, +2 | x, y; x = FFFF ends the list |
| +4, +6 | columns * 2, columns * 8 |
| +8 | bit of the kind. Shown if it is in ShownKinds ($0D30), which is always 1: groups of other kinds are never seen (see Never used) |
| +A | address of its bits in $7F, from $7FB232 on: a word for each column, bit 15 = upper row |
| +C, +E | links to the column of groups before and after: where to go on looking |

Each frame: FirstGroup ($0D2E) goes one step towards the picture's upper left corner. From there all groups that touch the picture are drawn straight into the sprite buffer behind the other sprites, 16 x 16 pixels, pictures by time and place. For each drawn group two boxes are compared (active Kong $09B3, animal $09EB, other Kong $09CB, the first two that exist): a banana that is touched loses its bit, sounds ($0608), counts in Bananas ($08BC) and flies.

Flying ones: up to 32, $7FD632-$7FD733: place and speed on the screen, 32 frames to the counter at 8, 8. There one is added to $096D, which the counter follows. If 32 are on their way, the next is counted at once. $7FD734 is the worth of a banana less 1, decimal: 0, in the second bonus room $9998, so that the counter goes down.

## Maps
$B5CDFD (A = MapNumber) loads a map: six bytes behind each `jsr $E0A1` name the tiles, the registers, the palette (a word), the upload and the frame program. Then $CF63 (island) or $CEF0 (worlds) make the Kongs and give the first frame routine to `$20`.

| frame | map |
|---|---|
| $D13B (`$20` = $8CE9) | the island |
| $D334 (`$20` = $8CF1) | worlds; every 8 frames another of 8 pictures of what moves. Lost world: with MapState bit 2 its picture changes in 4 steps of 8 frames, bit 3 stays |
| $D4A7 (`$20` = $8CED) | the island after the last fight: the camera follows K. Rool down; then Cranky's words and the credits |

WayFlags bits end a map: 0 a level, 1 a talk screen, 5 another map ($D2CA), $8000 the list of ranks. TalkFlags $10 gives the map to the other player ($D44A).

What lives on the island is written into the 24 blocks for objects by hand ($D580, $DA3D), only the Kongs are real objects. Seen on pictures: the galleon's smoke (blocks 0-3), three bats round the castle (5-7), three wasps over Krazy Kremland (8-10), pirate flag (11), torches (12-15). MapState bit 1: the Flying Krock (17) with its rope ladder (18); bit 0: K. Rool (16) climbs up. Bit 4: he falls, twice on the island ($08FE), then between three sharks (19-21) into the sea (22 splash).

Four HDMA channels run from tables at $7E8012: layers and mixing, the water's colours, layer 2 and layer 3 up and down.

## The maps' frames and opening in C (c/level_mapopen.c, c/level_mapframes.c)
None of these returns; each ends with `leave_to()` (docs/kernel.md) at a place of the original.

| routine | name | ends at |
|---|---|---|
| $CDFD | open_map: MapNumber = A, screen off, registers and level memory cleared; the screen's six bytes ($E0A1, which finds them through its own return address and returns to its caller's caller); then the island's or a world's start | $CFF6 with A = the frame routine for `$20` |
| $CEF0 | start_world_map: objects forgotten, Kongs made, the level's report ($B480CD), Kongs put on their place (not if WayFlags bit 5), walking started (not if bit 6); first brightness; WayFlags bits 5 and 6 cleared | $CFF6, A = $8CF1, or $8CD9 if WayFlags bit 15 |
| $CF63 | start_island: the same with the island's set-up ($D580); walking only if MapPlaceNext is not 0. With TalkFlags bit 6 (K. Rool's fall): bright at once, FrameCounter 0. **Oddity of the original:** this branch has no `sep #$20`, so each of its register writes has a second byte: a zero goes to OAMDATA ($2104) and to $420E | $CFF6, A = $8CE9 ($8CD9; $8CED for the fall) |
| $D13B | island_frame | $D238 (sprites' transfer, sleep); $D2CA with WayFlags bit 0 when dark; $D44A; $808C80 with `$24` = $87D9 when TalkFlags bit 13 and dark |
| $D334 | world_frame; while the Kongs walk by themselves (WayFlags bit 5) it goes on in the island's frame at $D1A4 | $D443; $D47A (a level); $D2CA; $D44A |
| $D4A7 | fall_frame: the camera's speed is 1/8 of (1/8 of the way to K. Rool - the speed) | $D56D with Z = dark (then the talk $8DFA through frame $8CD9, otherwise the sleep) |
| $D2CA | leave_for_map: from the island into the world at the place (MapNumber = place + 1, the Kongs at the world's first place from $B4C44C), or along the road | $CDFD |
| $D44A | leave_for_other_player: new ways forgotten, players swapped, TalkFlags bit 4 off and bit 14 on, WayFlags bit 6 | $808C80, `$24` = $87D9 |
| $D47A | leave_for_level: MapLevel = LevelNumber | $8087E1 |

New leaving places in pc/src/native.c: `{$B5CFF6, A}`, `{$B5D56D, Z}`.

Still the original's: $CFF6-$D00E (StartMapFrames: waits in a loop on RDNMI for the end of a vblank, NMI on, sleeps) and the sleep $D56D-$D57D.

Checked how (2026-12-25): `tools/ccheck.py level_mapopen,level_mapframes -v --levels 3 --seeds 11 --replays world,tour,load,ending,contest,w_0,w_1,w_2,w_3,w_4,w_5,w_6,w_7,w_9,w_10,kl_0,kl_4,f_fly,k_all,lives,team`:
6 PASS, 1 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 7 routines; 22 runs, 0 broken; 68729 comparisons (island_frame 1429 of 1869 calls compared, world_frame 9808 of 23975, leave_for_map 24, leave_for_level 14,
leave_for_other_player 2, open_map 63 of 68). **fall_frame was never called in a play**: no recorded play gets to K. Rool's fall; it is FORCED only (4362 runs with invented values at other moments, 1024 of them changed something,
0 differences), and the fall's branch of start_island and the lost world's changing picture in world_frame (MapState bit 2) were run by no comparison at all: those lines were read against the listing
(`tools/ccov.py show`: level_mapframes.c 10 of 137 lines never run, level_mapopen.c 8 lines of the fall's branch).
`tools/playcheck.py --seeds 41`: 14 of 14 plays identical, 1468432 calls of C; `--seeds 43` (with open_map): 14 of 14, 1437670 calls. Replays world, contest, w_10, tour, ending, load with NATIVE_POISON by hand reach their last frame.
`tools/pclockstep.py --scenario world,tour,level:3 --seeds 3 --frames 2400`: 3 of 3 runs identical.
Planted faults, in copies: the lost world's tiles' index, leave_for_other_player's bit, the island's rows, the screen's second byte, the walking test: FAIL at once; WayFlags bit 5 not cleared in the first frame: not noticed with replays world,contest,
FAIL with tour,kl_0,w_3. `tools/results.py`: open_map "read: Z (after $80D462 and 27 more)": a false alarm, the tool follows the jumps to a routine that never returns.

Assumptions written on the NATIVE lines, because the comparison also runs these frames at moments of other screens: DMA channel 0 as $808CAC leaves it each frame, the sprite tiles' queue as send_sprite_tiles has it, MapNumber below 15.

## Not C
| routine | why |
|---|---|
| $CFF6 | waits for the end of a vblank in a loop on RDNMI, then sleeps |

Behind the last set of parameters, at $B5CEDF, stands `sep #$20, lda #$0F, sta $2100, bra` to itself: a bright picture and a stop. Nothing leads there ($E0A1 returns to the caller's caller): probably what
a map number without a screen once ran into.
The disassembly shows the six parameter bytes behind eight of the eleven `jsr $E0A1` as instructions ($CE61, $CE70, $CE7F, $CE8E, $CEAC, $CEBB, $CECA, $CED9: about 30 that are none).

## Bugs of the original
| where | what |
|---|---|
| $B5C94D | tests the offset instead of the block's number (a `tyx` between load and branch): the map's first block is never solid. Block 0 has no terrain, so nothing is seen |
| $B5C9B5 | shapes 49, 4A get the steepness of 09, 0A: only 6 bits of the number are used |
| $C60B, $C70C | above the map's first row the carry of one sum gets into the next: one byte further on is read |
| $B5F380 | reads ActiveKong in bank $7F: a word of the map gets into $0D32. Nobody reads it |
| $B5F5E1 | when the sprite table is full, each further group writes one more sprite at $0400 and a byte at $0420, over the high bits |
| $DAB9-$DAD0 | the bats should be mirrored on one half of their way; the result is not stored |
| $E085 | the glow of the sign's lamps goes over 31 for the last 5 of 64 steps and runs into the next colour |
| $DDC4 | an endless loop if the ship has not arrived when K. Rool falls. It always has: $D8E9 |

## Never used
| what | |
|---|---|
| groups of bananas of the kinds 1-15 | in the ROM, never drawn, cannot be taken: ShownKinds is never anything but 1 |
| $DAE7-$DAEA | a third halving for an object number 14: the number is an address there |
| $0D32, $0D36, $0D38 | written, not read |
| block 4 of the island | has a place, never gets a picture |

## Checked by
| check | reaches |
|---|---|
| `tools/ccheck.py map -v --levels all`, seeds 1 and 2, each in four pieces of 36 runs | terrain, camera, bananas; the island's routines there only with invented calls |
| `tools/ccheck.py map --replays world,credits,w_0,f_fly,ending,tour,load,w_10,kl_2,kl_0,team,contest,bonus,boss` | c/map_screen.c in real calls |
| `tools/playcheck.py --only map` | whole plays with the C in place |
| `tools/ccov.py show` | lines that no comparison ran |

A fault planted in each of the four files was found by ccheck.

What the numbers do not say:
- The readers of the ground behind $17B2 are entered by `jmp ($17B2)`, which the program does not see as a call. So $C2DB, $C384, $C397, $C39F, $C3F4, $C414, $C60B, $C70C, $C80D, $C82C are mostly FORCED by themselves. They run, and are compared, inside $C3D5-$C3E7.
- MapSine ($DA1E) stays WEAK: it changes only a register.
- $B5F94C (a bunch gives bananas) is met by chance only; it was compared with bunches placed beside the Kong in the state in which they count (1238 calls, 0 differences).
- With seed 2 the runs of levels 6 and 191 stop at a `stp` at $B4B31A. The original's code alone (NATIVE=0) stops there, too: the run enters the level without its map, and leaving it finds no place to open.

Lines that no comparison ran (tools/ccov.py), read once more against the listing:
| line | when it would run |
|---|---|
| map_terrain.c, shape_height(): the last `return` | never: shape 0 is sorted out by the caller |
| map_terrain.c, ground(): the last `return` | never: behind an ASSUME, for a reader that does not exist |
| map_terrain.c, ground_height() | called by c/objects_small.c; one line, all of ground_below() ran |

Sloping zones, the full list of flying bananas and the ship that comes the first time ran only with invented or placed values.

## Open
- What block 16 shows on the island as long as K. Rool is not there (picture $0F50 at 16, 416).
- What the groups of bananas of other kinds were for: two or more sets for one level, probably (a harder or a second play).
- The names of the ways a camera may look ($054F, bit 1 "always at the object"): which stages use them was not counted.
- The checksum is the only one found here; whether other areas have more is not known.
