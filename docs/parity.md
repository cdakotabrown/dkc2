# Parity: does the PC program do what the original does?
Tools: tools/pclockstep.py (compares), tools/lua/lockstep.lua (the original's side in Mesen2), tools/lua/steps.lua (plays a scenario), tools/lua/apu_log.lua (sound CPU), cfg/scenarios.json (the scenarios),
pc/src/main.c (the program's side). Pictures: tools/check_video.py, docs/video.md.

    python3 tools/pclockstep.py --scenario tour,load,level:27 --frames 2400 --jobs 2 [--exe build/<area>/dkc2_headless] [--apu 20]

## What is compared
Mesen runs the ROM. The pads that the game read ($4218-$421B) are written down and given to the program, read for read. A *logic frame* ends where the game has nothing left to do but to wait for the NMI: at the
instruction before a `wai`, or a branch to one (27 places, build/logic_done.json, made by tools/recomp.py). At each of them:

| what | how often |
|---|---|
| $7E0000-$7E1FFF, with the stack and what is left below it | every logic frame |
| $7E2000-$7FFFFF, VRAM, CGRAM, OAM, battery memory | every 30th logic frame |
| line, clock and video frame at which the logic was done ("beam") | every logic frame |
| sound CPU: RAM, registers of the sound chip | with --apu N, every N video frames |

Nothing of the first three rows is left out. For the last row see "Sound".

A scenario with STEPS must get to its last step; if it does not, it FAILs, and so does a `want` that is not true. What the steps write into WRAM is written by the program after the same logic frame.
If the original has no logic frame for the rest of the run (it loads, or it hangs), the program must have none either, otherwise FAIL. Mesen's log carries a mark that its last video frame was reached; without it, it was cut
off (time limit), is not kept, and the run FAILs.

## Results
2026-12-24, seed 1, console timing, all code translated from the original (rom mode). As printed:

    random         seed 1: OK   1806 logic frames identical (60 of all memory) | beam identical
    attract        seed 1: OK   2203 logic frames identical (73 of all memory) | beam identical
    start          seed 1: OK   870 logic frames identical (29 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game
    world          seed 1: OK   998 logic frames identical (33 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game; 998 world
    tour           seed 1: OK   5095 logic frames identical (169 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game; 1298 Monkey Museum; 2764 Kong Kollege; 3148 save; 3595 back on the map; 5095 end
    load           seed 1: OK   1620 logic frames identical (54 of all memory) | beam identical | reached: 1020 goes on at the college; 1620 end
    pause          seed 1: OK   1738 logic frames identical (57 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game; 998 world; 1151 paused; 1388 won; 1637 left with select
    bonus          seed 1: OK   2763 logic frames identical (92 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game; 998 world; 1107 bonus room; 2532 back
    boss           seed 1: OK   2593 logic frames identical (86 of all memory) | beam identical | reached: 1602 fought; 2593 end
    lives          seed 1: OK   3978 logic frames identical (132 of all memory) | beam identical | reached: 714 menu; 792 players; 870 new game; 998 world; 1390 a life lost; 3092 game over; 3977 menu
    team           seed 1: OK   2563 logic frames identical (85 of all memory) | beam identical | reached: 2563 end
    contest        seed 1: OK   3767 logic frames identical (125 of all memory) | beam identical | reached: 1414 a life lost; 1874 second player; 3199 the second loses one; 3619 first player again
    ending         seed 1: OK   6172 logic frames identical (205 of all memory) | beam identical | reached: 964 Cranky; 3487 second ending; 6172 menu
    credits        seed 1: OK   31737 logic frames identical (1057 of all memory) | beam identical | reached: 948 the island; 1379 Cranky; 7530 credits; 23255 texts; 31368 the end; 31737 menu
    14 of 14 runs identical
    goal:97        seed 1: OK   1492 logic frames identical (49 of all memory) | beam identical | reached: 902 in the level; 1492 end
    goal:107       seed 1: OK   1492 logic frames identical (49 of all memory) | beam identical | reached: 902 in the level; 1492 end

Shops, talk places and maps of all worlds (scenarios made by area shop, docs/shop.md; they start from `world` and put the Kongs on a place by writing its number; the steps they reached are left out here):

    c_buy          seed 1: OK   3094 logic frames identical (103 of all memory) | beam identical
    c_dear         seed 1: OK   1871 logic frames identical (62 of all memory) | beam identical
    c_bye3         seed 1: OK   1806 logic frames identical (60 of all memory) | beam identical
    c_french       seed 1: OK   1849 logic frames identical (61 of all memory) | beam identical
    c_lost         seed 1: OK   3751 logic frames identical (125 of all memory) | beam identical
    c_lostf        seed 1: OK   3522 logic frames identical (117 of all memory) | beam identical
    c_left         seed 1: OK   1899 logic frames identical (63 of all memory) | beam identical
    f_fly          seed 1: OK   1977 logic frames identical (65 of all memory) | beam identical
    f_dear         seed 1: OK   1582 logic frames identical (52 of all memory) | beam identical
    f_fly2         seed 1: OK   1229 logic frames identical (40 of all memory) | beam identical
    q_win          seed 1: OK   3552 logic frames identical (118 of all memory) | beam identical
    q_lose         seed 1: OK   2964 logic frames identical (98 of all memory) | beam identical
    q_french       seed 1: OK   2624 logic frames identical (87 of all memory) | beam identical
    k_all          seed 1: OK   2297 logic frames identical (76 of all memory) | beam identical
    k_dear         seed 1: OK   1855 logic frames identical (61 of all memory) | beam identical
    k_french       seed 1: OK   1796 logic frames identical (59 of all memory) | beam identical
    kl_0           seed 1: OK   2361 logic frames identical (78 of all memory) | beam identical
    kl_1           seed 1: OK   2361 logic frames identical (78 of all memory) | beam identical
    kl_2           seed 1: OK   1838 logic frames identical (61 of all memory) | beam identical
    kl_3           seed 1: OK   1951 logic frames identical (65 of all memory) | beam identical
    kl_4           seed 1: OK   1951 logic frames identical (65 of all memory) | beam identical
    kl_dear        seed 1: OK   1307 logic frames identical (43 of all memory) | beam identical
    w_1            seed 1: OK   2969 logic frames identical (98 of all memory) | beam identical
    w_2            seed 1: OK   2949 logic frames identical (98 of all memory) | beam identical
    w_3            seed 1: OK   2930 logic frames identical (97 of all memory) | beam identical
    w_4            seed 1: OK   2629 logic frames identical (87 of all memory) | beam identical
    w_9            seed 1: OK   2829 logic frames identical (94 of all memory) | beam identical
    w_5            seed 1: OK   2329 logic frames identical (77 of all memory) | beam identical
    w_6            seed 1: OK   2709 logic frames identical (90 of all memory) | beam identical
    w_7            seed 1: OK   2589 logic frames identical (86 of all memory) | beam identical
    w_10           seed 1: OK   2529 logic frames identical (84 of all memory) | beam identical
    w_0            seed 1: OK   3029 logic frames identical (100 of all memory) | beam identical
    m_code         seed 1: OK   1123 logic frames identical (37 of all memory) | beam identical
    m_rank         seed 1: OK   1864 logic frames identical (62 of all memory) | beam identical
    m_rank2        seed 1: OK   1184 logic frames identical (39 of all memory) | beam identical
    35 of 35 runs identical

### All levels
`level:<n>`: a new game sent to level n, random input leaning right, 2400 video frames, seed 1.

All 144: `144 of 144 runs identical`, every line with "beam identical". Level and number of identical logic frames:

      0: 1920    1: 1928    2: 1925    3: 1938    4: 1936    5: 1943    6: 1950    7: 1932    8: 1935    9: 1942   10: 1936   11: 1941
     12: 1936   13: 1941   14: 1953   15: 1952   16: 1932   17: 1925   18: 1987   19: 1934   20: 1925   21: 1926   22: 1930   23: 1928
     24: 1930   25: 1923   26: 2006   27: 2032   28: 1932   29: 2001   30: 1965   31: 1997   32: 2002   33: 1801   34: 2032   35: 1930
     36: 1931   37: 1932   38: 1987   39: 2001   40: 1921   41: 1921   42: 1995   43: 1991   44: 1919   45: 1917   46: 1917   47: 1918
     96: 1937   97: 1967   98: 1918   99: 1933  104: 1995  105: 1995  106: 2001  107: 1977  108: 1935  109: 1924  110: 1915  111: 1940
    112: 1939  113: 1932  114: 1939  115: 1939  116: 1932  117: 1932  118: 1932  119: 1932  120: 1847  121: 1847  122: 1850  123: 1851
    124: 1852  125: 1847  126: 1850  127: 1850  128: 1924  129: 1943  130: 1948  131: 1943  132: 1947  133: 1843  134: 1840  135: 1840
    136: 1842  137: 1837  138: 1837  139: 1837  140: 1837  141: 1837  142: 1996  143: 1934  144: 1937  145: 1948  146: 1948  147: 1946
    148: 1948  149: 1948  150: 1946  151: 1831  152: 1832  153: 1925  154: 1931  155: 1929  156: 1931  157: 1837  158: 1837  159: 1944
    160: 1852  161: 1852  162: 1852  163: 1852  164: 1852  165: 1852  166: 1852  167: 1852  168: 1877  169: 1846  170: 1846  171: 1846
    172: 1846  173: 1846  174: 1833  175: 1833  176: 1833  177: 1833  178: 1833  179: 1844  180: 1844  181: 1839  182: 1839  183: 1669
    184: 1670  185: 1901  186: 1846  187: 1846  188: 1841  189: 1939  190: 1965  191: 1941  192: 1774  193: 1774  194: 1941  195: 1774

Together 274242 logic frames. Level 184 is left at video frame 2234 and the next level is still being loaded at the end of the run (Mesen: a song on its way to the sound CPU, $B58435); no logic frame until 2400 on both sides.
With 3000 frames: 184 2264, 120 2443, 187 2441 logic frames identical, beam identical.

120-127, 133-141, 151, 152, 157, 158, 160-184 and 186-188 are rooms without a song of their own; they start tune 3 of the song that plays ($BB944F). Entered from a new game, without a song, the original
hangs with the next sound effect (it waits for the sound CPU at $B58202), at video frame 1440 with seed 1; the program hung at the same place. Therefore LEVEL loads level 3 first and, before its first frame, the room.

## Sound
`--apu 20`, 2400 video frames. Every sample identical in all four columns (RAM without the present echo buffer, registers, echo buffer, RAM that was never echo buffer):

- seed 1: level:3 119 of 119, level:20 120 of 120, random 119 of 119, attract 120 of 120; levels 1, 9, 27, 45, 60, 80, 97, 107, 130; scenarios boss, bonus, pause, lives, tour, team, load, contest;
- seed 2: level:3, level:20, level:60, random, attract; seed 3 (the lead's run, 2026-12-24): level:12 119, level:100 64, level:110 117, random 119; `--apu 4`: level:3 600 of 600, level:27 599 of 599.

How it got there (before, the echo buffer was equal in 11 to 30 of 120 samples):
- The sound chip does one of its 32 steps per cycle of the sound CPU and reads each register at the step the chip reads it (pc/3rd/lakesnes/README.md). Counter period 30720. A negative nibble of a sample with shift 13-15 gives -2048 (measured
  with sample headers put in by hand; an earlier version of this line said no compared play uses it: wrong. Counted on 2026-12-25 with an instrumented chip over all 556 replays: 22 such decodes on sounding voices in 12 replays, e.g. the boss scenario, where the other chip of the merge differed from Mesen2 in OUTX of voice 5).
- Mesen2 lets the sound CPU catch up at the start of line 225 and again when its CPU has finished the instruction (with an interrupt entry behind it) or the `wai` cycle in which the line began; the program does the same (timing.c, `apu_sync_due`).
  The game cannot tell; it decides how far the sound CPU is when its memory is looked at. This was the byte $01FE in attract.
- FLG: the chip starts with $E0; the register reads $00 until written, as in Mesen2. A console probably reads $E0.

Registers of the sound chip: compared without ENVX and OUTX of the voices, which change with every sample. RAM: without $F0-$FF, the ports and timers.
Noise is used by the game in levels 134, 146, 154, 189 and 195 (73305 samples in 9 of 556 replays; identical with Mesen2 in levels 146, 154, 189 with all 128 registers at every frame). Since 2026-12-25 the comparison looks right behind the catch-up at the start of line 225, at all 128 registers (ENVX and OUTX, too), every frame, and a difference or a missing sample is a FAIL (the merge with the sister projects: build/handoff/chip.md).
Not covered: pitch modulation and the GAIN modes other than direct (never used in 556 replays; identical in constructed cases), an IRQ at line 225, the other levels, what is heard. `STATE_TEST` does not compare sound memory; compare the `APU_LOG=1` lines of both passes.
Saved states of version 2 (before this change) are read and turned into version 3 (savestate.c); game memory after the load was the old program's in 7 of 7 tests, the echo needs a moment to settle.

## What was wrong and is mended
| symptom | cause |
|---|---|
| beam off in 11 logic frames of the logos and the title | HDMA that falls into a running DMA was done after it, not between two of its bytes (timing.c) |
| OAM shifted by some bytes after a level load, two players | $2100 written in line 225 while the screen is off puts the OAM address back (bus.c) |
| one byte of the stack in level 97 | open bus in $4210 and $4212 (bus.c) |
| a run of Mesen that the time limit had cut off could have passed as "hangs, too" | the log had no mark for its end; now it has, and a cut-off run FAILs (pclockstep.py) |
| STATE_TEST failed with random input | the random state is not part of a saved state; the test puts it back itself (main.c) |

Two mistakes of the tools, not of the program: Mesen2's `emu.read` of $421A gives the upper byte of the pad (InternalRegisters::Peek), and `emu.setInput` of the Mesen built here takes the port from its third
argument. Both only matter with a second pad.

## Not covered
- The end of a fight with a boss: levels are left by writing what their goal writes ($0512, $059D, $08C2), and the bosses' own code for being beaten has not run in any scenario. That a level's goal itself is
  reached by playing is not checked either.
- The endings start from level 107 and 97 in the same way; the fight before them is not won by playing.
- The levels between the places of the other worlds are not entered from their maps; the shops and maps there are entered by writing the place's number.
- Saving with two players, copying and erasing a saved game, mono. French only in Cranky's cabin, the quiz and Kong Kollege; other languages not at all.
- Seeds other than 1 with the present state of the program.
- Enhanced mode (without console timing) is not compared here.
- Pictures: only `--shots every:300` in start and level 120 (8 of 8 identical); the rest is in docs/video.md.
