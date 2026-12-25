# Scene: $80B6C0-$80F3BC
C: c/scene_upload.c (what is sent in vblank), c/scene_tiles.c (moving tiles, colours, HDMA tables of the upload), c/scene_effects.c (what the frame programs run), c/scene_water.c (water with its surface).
This part gives each kind of level its look: how fast the layers go, water, fire, weather, light. It also has the few rules that belong to a kind of level: water and floors that rise, wind, fireworks.

## Flow
A level's frame ($808819) is two jumps, both numbers set by the loader from the stage header:

1. `jsr ($B6C1,x)`, x = UploadProgram ($94) * 2: 34 **upload programs**. They run while the picture is off and end with the picture on (INIDISP from $0512).
2. `jmp ($D411,x)`, x = FrameProgram ($96) * 2: 32 **frame programs**, the frame's logic. A frame program does not return: it jumps to the end of the frame ($808CA2, EndOfFrame). In the C
   (c/scene_frames.c, since 2026-12-24) each is a function that ends with `leave_to(SPRITES_AND_END)` (docs/kernel.md, "Routines that leave").

The logic prepares what the *next* frame's upload sends. HDMA tables that are written by the logic exist twice where they are long, for even and odd frames (FrameCounter $2A).

Every upload program begins the same way ($80B731): `$059B` to $420B/$420C (channel 0 with the sprites, and the level's HDMA channels), then sprite pictures ($B5A919), a new column ($B5ADD8), a new row ($B5B00B) of the level,
one entry of the palette queue ($80F324). Exceptions are named below.

## Upload programs
"n x" = goes n times as fast as the camera. Layer 1-3 = BG1-3. Level numbers are decimal.

| no. | address | levels | what one sees | layers, and what is sent besides the common part |
|---|---|---|---|---|
| 0 | $80B705 | none | - | sprites, palette, pads. No layer |
| 1 | $80B746 | 0, 31, 133, 136 | dark forest | level on 2; 3 at 1/2, still in y |
| 2 | $80B779 | 21, 104, 129, 131 | ship's hold with water | ripples ($80B89C); all else in the water's tables |
| 3 | $80B7A6 | 2, 17-19, 38, 96, 174-180 | honey hive | level on 2; 3 at 1/2; 1 at 5/4 as honey running down in waves of 16 lines, 8 pixels deep; honey tiles |
| 4 | $80B95F | none | - | unfinished: scroll from what A holds |
| 5 | $80B720 | none | - | only DMA and picture on |
| 6 | $80B977 | 3, 5, 6, 29, 111, 112, 114, 115 | deck, sea, clouds | level on 1, the ship's back on 3 (own map, 5/4); 2 in tables |
| 7 | $80B9C6 | 7, 22, 28, 33, 116-118, 142 | lava cave | 3 at 1/4; 1 and 2 change their maps at the lake's edge; lava tiles, glowing colours, flickering light |
| 8 | $80BB77 | 11, 13, 26, 123, 124 | masts in the rain | 2 at 1/2 and 1/4 pixel per frame by itself; 3 at 5/4 + wind: rain tiles |
| 9 | $80BBD5 | 14, 15, 30, 190, 193, 195 | fair at night | 2 at 1/8; the rocket's palette every 8 frames; flash |
| 10 | $80BC3D | 27, 34, 168 | cabin | no new columns and rows: it fits into the map |
| 11 | $80BC6D | none | - | the same as 4 |
| 12 | $80BC85 | 36, 37, 39, 106, 169-173, 186 | mine with glints | 2 at 1/4; glints on 3 |
| 13 | $80BDAA | 9, 12, 32, 120, 121, 125 | masts above clouds | 2 + 1 pixel per frame, 3 + 4 pixels per frame and slowly up and down; the sea's tiles (not in 9) |
| 14 | $80BE9C | 25 | forest with beams of light | as 1; window, light on 1, 15 colours |
| 15 | $80BED2 | 24, 134, 135 | forest with mist and wind | as 1; mist on 1 |
| 16 | $80BF08 | 40, 41, 43, 44, 99, 137-141 | swamp | level on 2; 3 at 1/2; 1 in front at 2 |
| 17 | $80BF82 | 45-47, 157, 158, 160-167 | brambles | 2 at 1/2; 3 at 1/4 + 1/4 pixel per frame |
| 18 | $80BFDE | 1, 130, 132 | dark hold, a fish carries a lamp | as 2; window channel for the cone |
| 19 | $80C05A | 8, 119 | lava with columns of hot air | as 7, 3 = the columns |
| 20 | $80C074 | 107 | hall with the living sword | 2 at 1, 128 pixels aside; fire tiles every 8 frames; pulsing colours |
| 21 | $80C180 | 98, 109, 181-185 | castle, the floor rises | ripples, floor tables, acid tiles and colours |
| 22 | $80C26B | 16, 189, 191, 192, 194 | library, a large ghost | 3 at 1/2; the ghost is layer 2; pages' tiles |
| 23 | $80C466 | 10, 122, 126, 127 | masts in poisonous water | ripples that drift; the sea's tiles |
| 24 | $80C4A5 | 20, 105 | hold with hot red water | as 2; 32 colours and the back colour by ColdLevel |
| 25 | $80C584 | 97 | the last fight | 2 at 1, 128 pixels aside; 3 + 1 pixel per frame |
| 26 | $80C5DE | 4, 113 | deck, day becomes evening | as 6; 128 colours when changed |
| 27 | $80C65B | 108, 143, 144, 146, 147 | ice cave, water that freezes | ripples; 2 at 1/2; colours as in 24 |
| 28 | $80C750 | 128, 151-156 | jungle | 2 at 1/2, 3 at 1/4 |
| 29 | $80C7C6 | 145, 148-150 | ice cave without water | 2 at 1/2; 3 waves by 2 pixels |
| 30 | $80C821 | 110 | castle with acid | ripples, acid |
| 31 | $80C847 | 159 | brambles in the wind | as 17; 2 waves |
| 32 | $80C8AA | 35, 187 | mine with mist | as 12 without glints; mist on 3 |
| 33 | $80C8FF | 23, 42, 188 | shimmering forest | as 1; sets the two HDMA channels to this frame's tables |

## Frame programs
All but 0, 4, 5 and 11 are this list ("std"), with something added:

1. ReadPads $808988. Paused: $80D45D takes back FrameCounter's step and ends the frame; nothing below runs.
2. $BBB5C4 things near the camera appear
3. $B38007 objects, the Kongs too
4. $B5E50D camera
5. *fetch*: the next column and row of the map, by the kind of map
6. $80F35B sprites: sort, status, objects, late ones
7. HideUnusedSprites $8088BA, RunFade $808C3D, end

| no. | address | levels as upload program | fetch | added |
|---|---|---|---|---|
| 0 | $80D45A | none | - | only the end of the frame |
| 1 | $80D462 | 1 | $B5B9B0 | |
| 2 | $80D486 | 2, 24 | $B5B54A | before 1: $80E646 water. After 1: $80D4FA water moves. After 6: $BEC9C0. After 7a: $80D4B7 splash |
| 3 | $80D557 | 3 | $B5B317 if (MapFormat & 15) = 5, else $B5B54A | |
| 4 | $80D58C | none | - | pads, fade |
| 5 | $80D451 | none | - | pads, fade |
| 6 | $80D595 | 6 | $B5B9BB and $B5B9B0 | before 5: $80E52B the back's place. After 7a: $80E580 sea |
| 7 | $80D5C3 | 7 | $B5B9B0 | |
| 8 | $80D5E7 | 8, 13 | $B5B9A5 | after 1: every 8th frame 16 more bytes for the upload's sprites (UploadQueueLimit $2C, else $1C) |
| 9 | $80D61B | 9 | $B5B9B0 | after 1: $80E472 fireworks |
| 10 | $80D642 | 10 | none | after 7a: $80E580 sea |
| 11 | $80D665 | none | - | pads, fade |
| 12 | $80D66E | 12 | $B5B9A5 | $80D695 colours of the glints |
| 13 | $80D784 | 14 | $B5B9B0 | after 7a: $80F157 beams |
| 14 | $80D7AB | 15 | $B5B9B0 | before 3: $80D7E6 wind |
| 15 | $80D830 | 16 | $B5B9B0 | |
| 16 | $80D854 | 17 | $B5B77D if MapFormat = 6, else $B5B54A | |
| 17 | $80D886 | 18 | $B5B54A | before 1: $80E64E the hold behind. After 1: $80D4FA. Before 5: $80DF94 lantern. After 6: $BEC9C0 |
| 18 | $80D8B7 | 19 | $B5B9B0 | after 7a: $80DE01 columns of hot air |
| 19 | $80D8DE | 20 | $B5B317 | |
| 20 | $80D902 | 21 | $B5B317 | before 1: $80E64E. After 2: $80D941 floor. **Camera before objects.** With two Kongs the one that follows is kept above FloorY + $C0 |
| 21 | $80DA21 | 22 | $B5B9B0 | |
| 22 | $80DA45 | 23 | $B5B9A5 | before 1: $80E63D water without surface planes. Then as 2 |
| 23 | $80DA76 | 25 | $B5B317 | |
| 24 | $80DA9A | 26 | as 6 | as 6; at last $80DD67 evening |
| 25 | $80DACB | 27 | as 3 | as 22; the splash only while the water is not ice (ColdTime = 0) |
| 26 | $80DB12 | 28 | $B5B9B0 | |
| 27 | $80DB36 | 29 | as 3 | |
| 28 | $80DB6B | 30 | $B5B317 | before 1: $80E646. After 1: $80D4FA. After 6: $BEC9C0 |
| 29 | $80DB99 | 31 | as 16 | before 3: $80D7E6 wind |
| 30 | $80DBCE | 32 | $B5B9A5 | |
| 31 | $80DD3C | 33 | $B5B9B0 | $80DBF2 shimmer |

(7a = after HideUnusedSprites.) The water comes first of all, before the pads: $80EBB2 uses the stack pointer as a counter and must be over before the next NMI.

## Water
| address | name | meaning |
|---|---|---|
| $0D4E | WaterY | y of the surface, pixels in the level; negative: none |
| $0D4D | WaterYFraction | 1/256 pixel |
| $0D4A | WaterSpeed | 1/256 pixel per frame; $8000: go there at once |
| $0D50, $0D52 | WaterSpeedWanted, WaterYWanted | speed and y it goes to |
| $0915, $0917 | ColdTime, ColdLevel | cold water or ice, frames left; how far the colours are |

`move_water()` treats $0D26 as if it were an object ($0D4A is its field $24, $0D50 its field $2A) and lets the objects' routine $B8CFD4 change the speed. When the rest of the way and the speed have different signs it is there.
A Kong's y at or below WaterY sets bit 2 of $08C2; a change makes a splash and a sound.

ColdLevel follows ColdTime by 4 per frame. At $40 it jumps to $B4 and stays until ColdTime has come down to it; the way back is $B4 frames long.

### Layers
Below the line layer 1 (the level) ripples: x and y from a wave of 4 steps, 1 pixel. Layer 3 is the water's texture. Which layers are on, and how they mix, changes at the line (HDMA to $212C).

### The surface
The surface is a floor in perspective. Line 120 of the picture is the height of the eye. `d` = the water line's distance from it; the near edge is drawn at 5/4 d, the far edge at 1/4 d.

```
   far edge   120 + d/4    ---------        d > 0: seen from above
   line       120 + d      (WaterY itself)
   near edge  120 + 5d/4   -------------
```
- d/4 = 0: a stroke of 4 lines.
- d < 0: seen from below, the texture between near edge and line.
- d > 0: four strips, each shows another stretch of the texture. Each line has its own x: (5/4 camera + time/4), less 9/4 of the camera per 256 lines.
- 6 or 4 lines get 1 or 2 pixels more, places wander: small waves. None on ice.

### The hold behind the water ($80E64E)
Layer 2 has two maps: the back wall ($7900) and planes ($7100). The hold is 178 pixels wide and 208 high in units of half the camera's way, and repeats. From top to bottom the table holds: rest of the room above, beam (32 lines), ceiling in
perspective, back wall (96 lines), floor in perspective, beam (32), wall of the room below, its ceiling. The ceiling's and the floor's x for each line comes from a table of 96 bytes at $8012 (slant by the camera's x), its y from a step of 1/256 line.

## HDMA by kind of level
Set up by the loader ($BB9A93-$BBABE1, c/loader_effects.c); the programs here change the values in the tables. "p" = table of pointers.

| kind (frame program) | channel: register, table |
|---|---|
| water hold, acid (2, 28) | 1: BG1 x, y, $886C p. 2: back colour, $8864 p. 3: $212C, $80E2. 4: BG3 x, $884B p. 5: BG2 x, y, $8552 / $86B2. 6: $2108 map of BG2, $8812 / $8822. 7: BG3 y, $8832 |
| dark hold (17) | 1, 5, 6 as above. 2: window, $80F2 / $81F2 (edge tables in bank $80). 3: $2121/$2122, $8832 |
| castle (20) | 1, 5, 6 as above. 2: $2131, $8832. 3: $212C/D, $80E2. 4: BG3 x, $884B |
| masts in water, ice water (22, 25) | 2: BG1 x, y, $886C p. 3: BG2 x, y, $8012 p. 4: BG3 x, $884B p. 6: $212C, $80E2. 7: BG3 y, $8832 |
| honey (3) | 1: BG1 y, $80F2 p |
| deck, cabin (6, 10, 24) | 1: BG2 x, $8012 (three bands of clouds, then 136 lines of sea). 2: $2132, table in ROM |
| lava (7, 18) | 1: BG1 x, y, $8012. 2: BG2 x, y, $8022. 3: $2107/8, $8032. 4: $2131, $803C. 18 also 5: $212D, $8043. 6: BG3 x, p |
| beams (13) | 1: BG1 y, ROM p. 2: BG1 x, ROM p to $8012 / $81A2. 3: window, $8332 |
| mist (14), wind (29), mist mine (30) | 1: x or y of the mist's layer, $8012, 15 steps |
| swamp (15) | 1: BG1 y, $8012 |
| library (21) | 2: window's left edge, $8012 |
| ice without water (27) | 1: BG3 x, ROM p to $8012 |
| shimmer (31) | 1: BG1 y. 2: BG1 x; two sets of values |

## The other effects
| what | how |
|---|---|
| floor that rises ($80D941) | FloorY $0D54 with the water's speed words. Stops for 60 frames when one of two Kongs is lost or has no control. FloorFlags bit 0 (set by objects): stops for $98 frames, sinks 1 pixel per frame in the first 32. The camera's lower limit follows it |
| wind ($80D7E6) | Wind $19C0, sign = direction. Field $2C of the active Kong gets one of 5 speeds: on the ground stands, with it, against it; in the air with it, otherwise |
| fireworks ($80E472) | 2-6 rockets, one every 16 frames, then 3-5 seconds without. 16 places. Object made by script; its palette is $0929 |
| lantern ($80DF94) | cone = window with one slanting edge, 4 tables of x per line in ROM; place of the lamp for each picture of the fish; flickers by 2 pixels |
| hot air ($80DE01) | at most 4 columns shown, list in ROM at $B3D691. The layer's map is one screen wide, so a window hides the half that would be seen at the other side |
| evening ($80DD67) | a colour for each 2 pixels the camera goes to the right, 128 colours in turn, three parts with fractions at $8928. Never back |
| beams ($80F157, $80CFDC) | three beams of 5 colours, brightest when in the middle; slant of layer 1 line by line; the window gets wider downwards; another height on each screen |
| glints ($80BD08, $80D695) | one of 32 places every 32 frames, bright and dark in that time; the wall's 6 colours sometimes with it |

## Tables in ROM
Names in cfg/labels.d/scene.txt. Lists of tile addresses are words; the bank is in the C.
$B3F4D8: 256 words, -255 * sin (checked against the formula, no deviation).

## Bugs of the original
| address | what | effect |
|---|---|---|
| $80BE93 | in a pause $0512 is written to INIDISP as a word, so FadeStep goes to $2101 | none seen: FadeStep is 0 then |
| $80B8EC, $80B930 | the carry of `lsr` is lost in a `cmp #$7E` before it is added | with an odd number the ripples begin one line too high |
| $80DE6F | with four columns shown and a fifth near, the free slot is -1: writes over SteamList $0959 and the fourth column | not seen in the levels |
| $80E9C9 | without a floor in the picture a word is read where a byte is meant, the next field is in it | only the high byte of a scroll value: not seen |
| $80E676 | the slant uses $33 as fraction without setting it | less than a line |
| $80E985 | the ceiling's start adds $4218 (first pad's buttons) as high byte of a product | below the point: not seen |
| $80BD1E | subtracts words where bytes are meant | the borrow moves a glint by 1 pixel |
| $80BA44 | a fourth step is computed and not used | none |
| several | the DMA's address is also written to $43n8 | none |

`$B59F40` (area level) sets the brightness to 7 when all 128 sprites are used: a leftover of the development.

## The frame programs in C (c/scene_frames.c, third round, 2026-12-24)
33 routines, $80D451-$80DD3C: the 32 of the table at $80D411 and $80D45D, where every program goes when the pads say "paused" (FrameCounter is taken back one, then the frame ends). Each is the list of
"Frame programs" above as a C function, with its conditions (the kind of map decides which layer routine fetches: MapFormat $0AB4 low 4 bits = 5, or = 6; the castle keeps the second Kong
above the rising floor; the freezing cave has no splash while ColdTime runs; the masts seen from above set the limit at $80D5FA to $1C instead of $2C in every eighth frame). The parts are called as the
original's routines (`original_at`), which are C themselves wherever a NATIVE line stands for them, and with the original's return address on the stack: an object may end the frame from
inside (a Kong that leaves the level), and the comparison looks at the stack above S there. The pads are `read_pads()` of c/kernel_pads.c, which may leave the level.
Not C: nothing in $80D451-$80DD66 but the tables. $80C31D is the far entry of the ghost's tiles (`jsr $C320; rtl`), C in c/scene_tiles.c since the second round (15725 real calls in the credits: PASS).

## Never used
Upload programs 0, 4, 5, 11 and frame programs 0, 4, 5, 11: no level's header names them. The fourth screen of $80F244. 29 words after the library's 64 tile addresses ($80C40C-$80C445): no code reads them.

## Checked by
Programs of 2026-12-24, 01:43 and 01:58 (the same C; only the counting of level frames for playcheck differs). Results from before are not listed.

- `tools/results.py scene`: 0 of 89 routines. It knows no caller for the 34 upload programs: the only one is `jsr ($B6C1,x)` at $80881D, and what follows overwrites A, X and the flags at once.
- `tools/ccheck.py scene` (spread): 42 PASS, 37 FORCED, 2 WEAK, 0 FAIL, 8 NODATA of 89 routines.
- `tools/ccheck.py scene --levels ... --frames 2300 -v`, all 144 levels in 12 pieces, seed 1: no difference in 1738169 comparisons, 144 runs, 0 broken. Taken together: 77 PASS, 6 WEAK, 5 FORCED, 1 NODATA.
- WEAK: $80B79C, $80C57E, $80CADD, $80CAF5, $80DD28, $80DD32. They only compute a register, so they change no memory. NODATA: $80C17A, the same kind, never met in play (compared in invented calls only).
- FORCED: the four upload programs that no level uses, and $80F320, which only bank $B4 calls.
- Extra runs with a value set in memory, for code that play did not reach (program of 00:32): cold water ($0915 = $200), the fish seen from the front and turning (its picture = $1C1C, $1C18), clouds that turn ($06DF = 1): PASS;
  `set_lantern`, `upload_dark_hold` and `upload_masts_in_clouds` then have all instructions.
- Each file was spoiled once in one constant: `scene` showed FAIL in all four. The carry of `upload_next_palette` was spoiled, too: FAIL.
- `tools/playcheck.py --only scene --seeds 1-3`: 40 of 40 plays identical. All levels, seed 1, in 4 pieces: 37 of 37 in each, but with a copy of pc/src/main.c that counts one kind of frame more. With the published one level 194
  differs from logic frame 3610 on: when a level is left, a frame's logic takes several video frames, and the one that the runtime puts between the end of the logic and its `wai` was not counted, so the pads of the two plays were one step apart.

Assumptions (`ASSUME`) shut out invented states only; a real call against one is a failure, and there was none: object addresses are one of the 25 blocks from $0D84, picture numbers are below $8000 and multiples of 4, sources in UploadQueue are ROM
or $7E2000 and up. Otherwise the original reads old bytes of the stack, the only memory where C and original may differ.

Never run in a comparison: $80E8DD; $80E933-$80E952 and $80EA39-$80EA59 (negative steps of ceiling and floor; by the numbers they cannot happen: tried for all 208 heights of the room); $80D6A8, $80D769, $80C0A9 and the like (limits); $80C4F2 (a step of the cold colours).
Until the third round the frame programs stayed the original's code and were not compared; now see "Checked by, third round".

## Checked by, third round (frame programs, 2026-12-24)
- Checked how: `tools/ccheck.py scene --seeds 2` (attract and 13 levels, program of 22:10): 57 PASS, 58 FORCED, 2 WEAK, 0 FAIL, 6 NODATA of 123 routines; 14 runs, 0 broken; 500352 comparisons. Of the 33 frame
  programs: 15 PASS, 17 FORCED (their kinds of level are not among the 13; the four unused ones can only be FORCED), 1 NODATA ($80D45A: one `jmp`, changes nothing).
- `tools/playcheck.py --seeds 21`, all published C: 14 of 14 plays identical, 1519569 calls of C. `tools/results.py scene`: 0.
- Faults put in (copies, not the tree): see docs/kernel.md, "Checked by, third round": 4 in this file, all FAIL, one of them only in one of two programs.
- Not done: all 144 levels for PASS in place of FORCED.

## Open
- $80D0E1-$80D3EC: sorted lists of words like those of the hot air. Nothing found that reads them.
- $BEC9C0 after the sprites in the water programs: belongs to the area of $BE.
- Bits 13 and 14 of $08C2: no control, two Kongs (probably).
- Whether $0923 bit 15 (no fireworks) is the wheel's bonus.
