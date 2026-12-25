# What was compared with what

Made by `tools/coverage.py` on 2026-12-25 11:27 from the results of `tools/check_all.py`. **Do not edit**: run the checks, then the tool. Addresses, names and numbers only.

| list | run | program | checks | failed | last line |
|---|---|---|---|---|---|
| short | 2026-12-25 11:16 to 2026-12-25 11:27, 8 at a time, patience 2 | build/test | 19 | 0 | ALL PASSED: 19 checks, 19 passed, 0 failed, 0 not judged because of the load, 637 s, load 8 |

- short list: the programs in build/test are built from: the tree as it is now

- **not read, history:** long list of 2026-12-25 05:12 (build/check_all_long): of another program (build/pc) than the last list (build/test)

A list that was run only in part says so above ("only"); a check that is not in the tables below was not run, and nothing is known about it from here.

## The checks

| list | check | result | compared | seconds | ended |
|---|---|---|---|---|---|
| short | assets: catalogue | PASS | 11679 entries of the catalogue; each byte of the ROM accounted for | 9 | 2026-12-25 11:16 |
| short | assets: player | PASS | 8 tests of the player's files; 0 failed | 348 | 2026-12-25 11:22 |
| short | assets: plays | PASS | 14613 logic frames from the files as from the ROM; 5 of 5 plays identical, 145 pictures | 22 | 2026-12-25 11:17 |
| short | ccheck: all C, 13 levels | PASS | 345386 comparisons; 400 PASS, 0 FORCED, 30 WEAK, 0 FAIL, 2088 NODATA of 2518 routines; 38111 of 72580 instructions run; lines of C counted in 90 files | 71 | 2026-12-25 11:17 |
| short | early: same | PASS | 2 plays with less button delay; next 5176, sending 779, buttons 16, sound 1, kept 28, WRONG 0, blanks 6002, inside 2286, changes 195, old 2, going 17, differ 0, new 2953, lag 38 | 12 | 2026-12-25 11:18 |
| short | lockstep: levels, random, attract | PASS | 9447 logic frames; 5 of 5 runs identical with Mesen2; 598 samples of the sound CPU's memory | 13 | 2026-12-25 11:18 |
| short | lockstep: scenarios | PASS | 8294 logic frames; 4 of 4 runs identical with Mesen2 | 4 | 2026-12-25 11:18 |
| short | lockstep: the stops | PASS | 1095 logic frames; 1 of 1 runs identical with Mesen2; 1 of 1 runs: the original stops and so does the program | 3 | 2026-12-25 11:16 |
| short | lockstep: the stops, 191 | PASS | 1867 logic frames; 1 of 1 runs identical with Mesen2; 1 of 1 runs: the original stops and so does the program | 4 | 2026-12-25 11:16 |
| short | plays: all C, 13 levels | PASS | 6100 fingerprints of all memory; 14 of 14 plays identical; 1254270 calls of C | 88 | 2026-12-25 11:17 |
| short | plays: all C, levels 6 and 191 | PASS | 1460 fingerprints of all memory; 2 of 3 plays identical; 1 more stop at $B4B31A on both sides; 229242 calls of C | 19 | 2026-12-25 11:18 |
| short | results named | PASS | 1935 routines with their callers; 0 with a result that callers read and the C does not name; 583 without a known caller | 0 | 2026-12-25 11:16 |
| short | rom rebuilt | PASS | 4194304 bytes; SHA-1 69d0f91bfd05837b44023e33a6699aa28fca19cb; 0 bytes differ; make: status 0; already built, newer than src/ | 0 | 2026-12-25 11:16 |
| short | unpack | PASS | 24 packed blocks; 0 differ | 6 | 2026-12-25 11:16 |
| short | video: title, 3 levels | PASS | 246 pictures, every pixel, against Mesen2; 0 different | 5 | 2026-12-25 11:18 |
| short | window: 11 of 52 tests | PASS | 11 tests of the window program; of 11 | 101 | 2026-12-25 11:18 |
| short | window: fast_forward | PASS | 1 tests of the window program; of 1: 2152 frames of logic as without; 1394 pictures equal with less button delay; 2.01 times, 0 gaps, at most 1763 of 1280 waiting; 4.01 times, 0 gaps, at [load 8.1, at most 13 other busy processes, 24 processors] | 74 | 2026-12-25 11:26 |
| short | window: pace | PASS | 1 tests of the window program; of 1: vsync off: 60.0989 a second, much too late 0 times; vsync on: 60.0985 a second, much too late 0 times [load 8.0, at most 8 other busy processes, 24 processors] | 40 | 2026-12-25 11:27 |
| short | window: sound | PASS | 1 tests of the window program; of 1: clock +0: 0 gaps, 1285 of 1280 waiting; clock +3000: 0 gaps, 1261 of 1280 waiting; clock -3000: 0 gaps, 1302 of 1280 waiting [load 7.0, at most 11 other busy processes, 24 processors] | 74 | 2026-12-25 11:25 |

What each kind compares, and what it cannot see: `kit/verification.md`; `tools/check_all.py --help`; the tools' own `--help`. In short:

| kind | compares | does not see |
|---|---|---|
| rom rebuilt | the ROM assembled from `src/` with the user's ROM, every byte | whether anything is understood |
| unpack | `tools/unpack.py` with what the original's unpacker leaves in memory in Mesen2 | blocks that the levels played do not unpack |
| lockstep | the program (translated code, parity mode) with Mesen2: all memory after logic frames, beam position, with `--apu` the sound CPU's memory | what the plays do not reach; what is heard |
| ccheck | each routine of readable C with the original's code, call by call, in real calls and with invented values | branches no call takes (`tools/ccov.py`); results no caller reads |
| plays | whole plays with the readable C in place against the original's code alone, fingerprints of all memory | the stack page; what the plays do not reach |
| results named | from the listing: registers and flags that callers read and a NATIVE line does not name | routines without a known caller; jumps through pointers |
| video | the program's pictures with Mesen2's, every pixel | frames in between; a display |
| early | less button delay: memory and sound equal to a play without, pictures the console's next ones | |
| assets | plays from the asset files equal to plays from the ROM, no read outside the files; the catalogue; the player's folder | |
| packages (long list) | `packaging/audit.py`: everything git would take, for ROM data, game files, private paths; `packaging/make_packages.py`: the packages built, looked into, played from without the ROM | real Windows, another Linux, macOS |
| window | the window program by scripts, without a display: menu, states, rewind, settings, pace, sound | a real display, a real controller, what is heard; Windows and macOS |

Every random play of ccheck, plays and lockstep is played once more with its buttons printed: fewer than 12 different pads, or fewer than 60 frames in its level, and the check fails.

## Readable C against the original, by bank

Instructions: all of the bank in the listing; of them in no routine with readable C (`tools/gaps.py`); of all, those that ran inside comparisons of a play without any difference.

| bank | instructions | not in C | never seen running at all | ran in passing comparisons | routines in C | PASS | FORCED | WEAK | NODATA | FAIL | no run found |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $80 | 10422 | 209 | 19 | 6701 | 223 | 96 | 0 | 5 | 122 | 0 | 0 |
| $B3 | 11537 | 92 | 0 | 4864 | 432 | 98 | 0 | 8 | 326 | 0 | 0 |
| $B4 | 6446 | 0 | 0 | 1672 | 163 | 4 | 0 | 1 | 158 | 0 | 0 |
| $B5 | 10270 | 0 | 0 | 8638 | 113 | 46 | 0 | 1 | 66 | 0 | 0 |
| $B6 | 10160 | 29 | 29 | 836 | 312 | 10 | 0 | 1 | 301 | 0 | 0 |
| $B8 | 9227 | 31 | 8 | 5498 | 509 | 76 | 0 | 8 | 425 | 0 | 0 |
| $B9 | 3618 | 0 | 0 | 1776 | 341 | 9 | 0 | 2 | 330 | 0 | 0 |
| $BA | 2649 | 2 | 0 | 354 | 57 | 4 | 0 | 0 | 53 | 0 | 0 |
| $BB | 6755 | 0 | 0 | 4732 | 190 | 18 | 0 | 1 | 171 | 0 | 0 |
| $BC | 562 | 0 | 0 | 537 | 19 | 7 | 0 | 1 | 11 | 0 | 0 |
| $BE | 7187 | 2 | 2 | 3161 | 159 | 32 | 0 | 2 | 125 | 0 | 0 |
| all | 78833 | 365 | 58 | 38769 | 2518 | 400 | 0 | 30 | 2088 | 0 | 0 |

`tools/gaps.py`: 78468 of 78833 instructions lie in a routine with readable C.
Instructions counted from: short list "ccheck: all C, 13 levels" (14 plays).

## By area

| area | routines in C | PASS | FORCED | WEAK | NODATA | FAIL | no run found | their own instructions | ran in passing comparisons |
|---|---|---|---|---|---|---|---|---|---|
| ? | 13 | 8 | 0 | 0 | 5 | 0 | 0 | 469 | 368 |
| anim | 395 | 13 | 0 | 2 | 380 | 0 | 0 | 5968 | 2403 |
| bank6a | 147 | 8 | 0 | 1 | 138 | 0 | 0 | 4227 | 557 |
| bank6b | 165 | 2 | 0 | 0 | 163 | 0 | 0 | 5828 | 439 |
| enemy | 159 | 32 | 0 | 2 | 125 | 0 | 0 | 6367 | 3921 |
| kernel | 36 | 13 | 0 | 1 | 22 | 0 | 0 | 407 | 330 |
| level | 80 | 35 | 0 | 0 | 45 | 0 | 0 | 4900 | 3684 |
| loader | 206 | 24 | 0 | 2 | 180 | 0 | 0 | 6096 | 4387 |
| map | 40 | 12 | 0 | 1 | 27 | 0 | 0 | 3232 | 2617 |
| objects | 289 | 74 | 0 | 7 | 208 | 0 | 0 | 3388 | 1721 |
| objects2 | 143 | 24 | 0 | 1 | 118 | 0 | 0 | 3176 | 1501 |
| player | 324 | 59 | 0 | 4 | 261 | 0 | 0 | 7353 | 4582 |
| player2 | 185 | 17 | 0 | 4 | 164 | 0 | 0 | 3699 | 2521 |
| scene | 125 | 56 | 0 | 2 | 67 | 0 | 0 | 7397 | 5015 |
| shop | 159 | 4 | 0 | 1 | 154 | 0 | 0 | 6090 | 1556 |
| title | 52 | 19 | 0 | 2 | 31 | 0 | 0 | 3983 | 2509 |
| all | 2518 | 400 | 0 | 30 | 2088 | 0 | 0 | 72580 | 38111 |

A routine's own instructions: what can be reached from its start without entering another routine (`tools/ccheck.py`); shared ends are counted with each routine that reaches them.

## The runs of tools/ccheck.py that were read

| run | list, check | command, as the run printed it | seeds | ended | program | the check | files with lines counted |
|---|---|---|---|---|---|---|---|
| R1 | short, ccheck: all C, 13 levels | `tools/ccheck.py all --seeds 1 --frames 2500 --fuzz 2 --force 0 --levels spread --exe build/test/cov/dkc2_headless -v` | 1 | 2026-12-25 11:17 | build/test | PASS: 345386 comparisons; 400 PASS, 0 FORCED, 30 WEAK, 0 FAIL, 2088 NODATA of 2518 routines; 38111 of 72580 instructions run; lines of C counted in 90 files | 90 |

## Lines of the readable C that no comparison ran

| file | lines counted | never run |
|---|---|---|
| anim.c | 297 | 133 |
| anim_ghost.c | 222 | 222 |
| anim_kong.c | 411 | 411 |
| anim_small.c | 149 | 129 |
| anim_text.c | 161 | 155 |
| anim_things.c | 371 | 349 |
| anim_wasp.c | 424 | 424 |
| bank6a_captain.c | 563 | 551 |
| bank6a_club.c | 271 | 184 |
| bank6a_shots.c | 460 | 460 |
| bank6a_steps.c | 353 | 332 |
| bank6b_bird.c | 455 | 455 |
| bank6b_script.c | 643 | 635 |
| bank6b_sword.c | 607 | 607 |
| bank6b_things.c | 329 | 329 |
| enemy.c | 6 | 0 |
| enemy_car.c | 575 | 514 |
| enemy_contact.c | 336 | 224 |
| enemy_counters.c | 271 | 57 |
| enemy_move.c | 576 | 353 |
| enemy_prizes.c | 209 | 195 |
| enemy_race.c | 564 | 564 |
| enemy_things.c | 416 | 416 |
| kernel.c | 76 | 15 |
| kernel_modes.c | 78 | 27 |
| kernel_pads.c | 79 | 7 |
| kernel_start.c | 107 | 65 |
| level_leave.c | 109 | 51 |
| level_map.c | 213 | 88 |
| level_mapframes.c | 137 | 105 |
| level_mapopen.c | 71 | 22 |
| level_report.c | 139 | 139 |
| level_sprites.c | 217 | 18 |
| level_talkleave.c | 39 | 39 |
| loader.c | 151 | 15 |
| loader_box.c | 208 | 115 |
| loader_effects.c | 267 | 126 |
| loader_place.c | 325 | 73 |
| loader_progress.c | 190 | 150 |
| loader_scene.c | 93 | 90 |
| loader_spawn.c | 291 | 109 |
| loader_stage.c | 456 | 218 |
| map_bananas.c | 306 | 107 |
| map_camera.c | 417 | 88 |
| map_screen.c | 295 | 135 |
| map_terrain.c | 229 | 85 |
| objects.c | 188 | 62 |
| objects_air.c | 280 | 280 |
| objects_animals.c | 298 | 201 |
| objects_carried.c | 486 | 292 |
| objects_enemies.c | 662 | 438 |
| objects_small.c | 387 | 303 |
| objects_types.c | 97 | 77 |
| objects_water.c | 348 | 272 |
| player.c | 393 | 129 |
| player_event.c | 971 | 832 |
| player_state.c | 1459 | 858 |
| pmove.c | 374 | 101 |
| pmove_action.c | 510 | 507 |
| pmove_trail.c | 126 | 19 |
| scene_effects.c | 351 | 170 |
| scene_frames.c | 394 | 195 |
| scene_textframes.c | 94 | 94 |
| scene_tiles.c | 284 | 124 |
| scene_upload.c | 440 | 234 |
| scene_water.c | 260 | 35 |
| shop_map.c | 342 | 280 |
| shop_mapframe.c | 275 | 120 |
| shop_menu.c | 612 | 612 |
| shop_story.c | 257 | 257 |
| shop_talk.c | 310 | 310 |
| shop_text.c | 166 | 161 |
| sound.c | 233 | 33 |
| things.c | 284 | 133 |
| things_cannon.c | 609 | 543 |
| things_collect.c | 135 | 87 |
| things_enemies.c | 649 | 566 |
| things_exits.c | 490 | 397 |
| things_types.c | 6 | 0 |
| title.c | 135 | 31 |
| title_cast.c | 27 | 27 |
| title_credits.c | 55 | 55 |
| title_ending.c | 48 | 48 |
| title_files.c | 168 | 39 |
| title_logos.c | 189 | 0 |
| title_menu.c | 132 | 132 |
| title_over.c | 95 | 95 |
| title_players.c | 145 | 34 |
| title_screen.c | 99 | 0 |
| title_second.c | 125 | 125 |
| all | 27150 | 18894 |

## Every routine with readable C

result: the best of the runs above, FAIL if any of them showed a difference; run: where that result is from; calls: how often the plays called it; real: calls compared; invented: comparisons with invented values that were possible states; "cannot": ccheck cannot compare it (it waits or does not return); lines never run: of the routine's own function, with their numbers in the file. A routine with 0 calls that still shows instructions or lines run was run inside the comparison of a routine that calls it: while an outer routine is compared, the inner ones are not counted as calls (docs/TRAPS.md).

### Bank $80

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $80858B | reset_registers_far | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $8085B5 | clear_vram_far | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $8085EF | begin_title_mode | kernel_modes.c | ? | PASS | R1 | 14 | 14 | 28 | 0 | 8 of 19 | 0 of 7 |
| $8086F6 | start_demo | kernel_modes.c | ? | PASS | R1 | 4 | 4 | 10 | 0 | 10 of 10 | 0 of 7 |
| $808712 | next_demo | kernel_modes.c | ? | NODATA | R1 | 0 | 0 | 0 | 0 | 55 of 70 | 3 of 21: 32-33 48 |
| $8087B9 | open_cast | kernel_modes.c | ? | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 29 | all 4 |
| $8087C9 | start_recording | kernel_modes.c | ? | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 5 |
| $8087D9 | open_saved_map | kernel_modes.c | ? | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $8087E1 | load_level | kernel_modes.c | ? | PASS | R1 | 19 | 19 | 0 | 0 | 35 of 41 | 0 of 10 |
| $808819 | level_frame | kernel_modes.c | ? | PASS | R1 | 15912 | 7559 | 2893 | 0 | 12 of 14 | 1 of 10: 126 |
| $808837 | set_active_kong_far | kernel.c | kernel | PASS | R1 | 13 | 13 | 26 | 0 | 2 of 2 | 0 of 1 |
| $80883B | set_active_kong | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | 1 of 11: 85 |
| $808889 | mark_active_kong | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 5: 70 |
| $80889C | swap_active_kong_far | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $8088A0 | swap_active_kong | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 32 | 1 of 2: 90 |
| $8088A8 | level_number | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 2 |
| $8088AB | hide_all_sprites | kernel.c | kernel | PASS | R1 | 267 | 215 | 430 | 0 | 4 of 4 | 0 of 2 |
| $8088B4 | hide_unused_sprites_far | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $8088BA | hide_unused_sprites | kernel.c | kernel | PASS | R1 | 7690 | 4456 | 1562 | 0 | 14 of 14 | 0 of 4 |
| $8088D2 | clear_level_state | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | all 5 |
| $80895F | copy_to_vram_far | kernel.c | kernel | PASS | R1 | 9 | 9 | 16 | 0 | 2 of 2 | 0 of 1 |
| $808963 | copy_to_vram | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 8: 104 |
| $80897C | read_pads_far | kernel_pads.c | ? | PASS | R1 | 2969 | 2138 | 1178 | 0 | 4 of 4 | 0 of 1 |
| $808988 | read_pads | kernel_pads.c | ? | PASS | R1 | 8482 | 5371 | 2912 | 0 | 138 of 154 | 2 of 35: 122-123 |
| $808B19 | watch_pause_code | kernel_pads.c | ? | PASS | R1 | 738 | 543 | 966 | 0 | 22 of 32 | 5 of 14: 74-78 |
| $808B6F | short_delay | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $808BB0 | drop_missing_pads | kernel_start.c | kernel | PASS | R1 | 2917 | 2202 | 2070 | 0 | 39 of 41 | 0 of 6 |
| $808C13 | report_fault_number | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 2 |
| $808C2E | set_brightness_far | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $808C32 | set_brightness | kernel.c | kernel | PASS | R1 | 3 | 3 | 6 | 0 | 3 of 3 | 0 of 6 |
| $808C39 | run_fade_far | kernel.c | kernel | PASS | R1 | 2969 | 2164 | 1212 | 0 | 2 of 2 | 0 of 1 |
| $808C3D | run_fade | kernel.c | kernel | PASS | R1 | 17769 | 8350 | 2914 | 0 | 27 of 27 | 0 of 11 |
| $808CA8 | prepare_oam_dma_far | kernel_start.c | kernel | PASS | R1 | 6292 | 3389 | 1212 | 0 | 2 of 2 | 0 of 1 |
| $808CAC | prepare_oam_dma | kernel_start.c | kernel | PASS | R1 | 21525 | 9087 | 2828 | 0 | 11 of 11 | 0 of 7 |
| $808D8A | place_kongs | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 40 | all 15 |
| $808DFB | kong_placed_hook | kernel.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 2 |
| $808E29 | make_first_kong | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $808E4F | next_random_far | kernel.c | kernel | PASS | R1 | 3 | 3 | 6 | 0 | 2 of 2 | 0 of 1 |
| $808E53 | next_random | kernel.c | kernel | PASS | R1 | 8 | 6 | 12 | 0 | 13 of 13 | 0 of 10 |
| $808E6A | clear_level_memory | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 31 of 31 | all 7 |
| $808F04 | continue_game | kernel_modes.c | ? | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 12 |
| $808F4A | new_game_states | kernel_start.c | kernel | PASS | R1 | 13 | 13 | 26 | 0 | 6 of 11 | 3 of 9: 130-132 |
| $808F68 | new_game_state_far | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $808F6C | new_game_state | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 41 | 1 of 17: 121 |
| $808FDC | start_random | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 12 | 1 of 2: 100 |
| $808FFB | game_begins_hook | kernel.c | kernel | WEAK | R1 | 13 | 13 | 26 | 0 | 1 of 1 | 0 of 2 |
| $809025 | read_demo_pads | kernel_pads.c | ? | PASS | R1 | 194 | 138 | 202 | 0 | 66 of 66 | 0 of 20 |
| $8090B1 | end_demo | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 2 |
| $8090CD | one_player | kernel_start.c | kernel | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $8090DA | open_logos | title_logos.c | title | PASS | R1 | 15 | 15 | 0 | 0 | 249 of 261 | 0 of 63 |
| $8093B8 | logos_frame | title_logos.c | title | PASS | R1 | 6337 | 4788 | 2937 | 0 | 490 of 509 | 0 of 65 |
| $8097CD | open_player_choice | title_players.c | title | PASS | R1 | 13 | 13 | 0 | 0 | 166 of 178 | 0 of 47 |
| $8099A7 | player_choice_again | title_players.c | title | PASS | R1 | 13 | 13 | 26 | 0 | 11 of 23 | 0 of 9 |
| $8099C3 | player_choice_frame | title_players.c | title | PASS | R1 | 1105 | 838 | 1693 | 0 | 169 of 305 | 19 of 65: 138-140 150-156 184-191 202 |
| $809DE2 | draw_song_name | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 65 | all 19 |
| $809F85 | open_second_ending | title_second.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 110 of 299 | all 63 |
| $80A2CF | second_ending_frame | title_second.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 185 | all 53 |
| $80A4A1 | find_free_block | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 5 |
| $80A4B7 | move_ship | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 41 | all 12 |
| $80A518 | move_hair | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $80A524 | unused_animate | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 6 |
| $80A545 | move_light | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 51 | all 14 |
| $80A5C3 | unused_fall | title_ending.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 8 |
| $80A5F1 | open_file_menu | title_files.c | title | PASS | R1 | 13 | 13 | 0 | 0 | 158 of 192 | 2 of 59: 37-38 |
| $80A82B | put_coin | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | all 5 |
| $80A86C | file_menu_frame | title_files.c | title | PASS | R1 | 1482 | 1149 | 2306 | 0 | 215 of 325 | 7 of 53: 174-175 178-179 203-204 225 |
| $80AB7B | erase_file | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 7 |
| $80ABA0 | copy_file | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 9 |
| $80AC3C | draw_language | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $80AC50 | draw_stereo | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $80AC63 | draw_files | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 24 | all 8 |
| $80ACA5 | look_at_file | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $80ACB6 | draw_file | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 87 of 110 | all 22 |
| $80AD94 | draw_progress | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 167 of 196 | all 32 |
| $80AF53 | draw_character | title_menu.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 22 | all 11 |
| $80AF83 | draw_tiles | title.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 28 | all 14 |
| $80AFBA | draw_mode7_tiles | title.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 34 | all 15 |
| $80AFFE | drop_what_is_no_pad | title.c | title | PASS | R1 | 1875 | 1154 | 1352 | 0 | 39 of 41 | 0 of 8 |
| $80B061 | read_menu_pads | title.c | title | PASS | R1 | 4705 | 2830 | 2881 | 0 | 46 of 46 | 0 of 15 |
| $80B0DB | join_pads | title.c | title | PASS | R1 | 20 | 20 | 40 | 0 | 7 of 7 | 0 of 5 |
| $80B109 | clear_tile_map | title.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 10: 64 |
| $80B13E | title_random | title.c | title | PASS | R1 | 2593 | 969 | 564 | 0 | 19 of 19 | 0 of 8 |
| $80B15E | set_zoom | title.c | title | PASS | R1 | 767 | 599 | 1224 | 0 | 20 of 20 | 0 of 5 |
| $80B18E | make_matrix | title.c | title | PASS | R1 | 168 | 133 | 268 | 0 | 32 of 32 | 0 of 8 |
| $80B1CF | times_sine | title.c | title | PASS | R1 | 70 | 61 | 122 | 0 | 14 of 14 | 0 of 7 |
| $80B1EC | times_cosine | title.c | title | PASS | R1 | 70 | 60 | 120 | 0 | 14 of 14 | 0 of 2 |
| $80B209 | cosine | title.c | title | WEAK | R1 | 10 | 10 | 20 | 0 | 8 of 8 | 0 of 1 |
| $80B20C | sine | title.c | title | WEAK | R1 | 9 | 9 | 18 | 0 | 6 of 6 | 0 of 1 |
| $80B3D7 | open_title | title_screen.c | title | PASS | R1 | 14 | 14 | 0 | 0 | 56 of 68 | 0 of 24 |
| $80B461 | title_frame | title_screen.c | title | PASS | R1 | 4029 | 1945 | 2190 | 0 | 97 of 101 | 0 of 35 |
| $80B560 | set_up_title_picture | title.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 51 of 51 | 1 of 19: 86 |
| $80B5FA | open_copyright | title_screen.c | title | PASS | R1 | 14 | 14 | 28 | 0 | 44 of 56 | 0 of 22 |
| $80B681 | copyright_frame | title_screen.c | title | PASS | R1 | 1988 | 1516 | 2854 | 0 | 20 of 25 | 0 of 13 |
| $80B705 | upload_unused_0 | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 8 |
| $80B720 | upload_unused_5 | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $80B731 | upload_common | scene_upload.c | scene | PASS | R1 | 1906 | 1417 | 1208 | 0 | 31 of 31 | 0 of 2 |
| $80B746 | upload_forest | scene_upload.c | scene | PASS | R1 | 1955 | 1171 | 605 | 0 | 19 of 19 | 0 of 2 |
| $80B779 | upload_hold | scene_upload.c | scene | PASS | R1 | 186 | 134 | 201 | 0 | 12 of 12 | 0 of 2 |
| $80B79C | next_line_of_hive | scene_tiles.c | scene | WEAK | R1 | 2760 | 833 | 202 | 0 | 8 of 8 | 0 of 1 |
| $80B7A6 | upload_honey | scene_upload.c | scene | PASS | R1 | 604 | 420 | 200 | 0 | 64 of 64 | 0 of 17 |
| $80B83D | set_drifting_wave | scene_tiles.c | scene | PASS | R1 | 35 | 27 | 56 | 0 | 84 of 88 | 0 of 2 |
| $80B86E | set_cave_wave | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 66 of 86 | all 2 |
| $80B89C | set_ripples | scene_tiles.c | scene | PASS | R1 | 473 | 342 | 330 | 0 | 78 of 82 | 0 of 17 |
| $80B95F | upload_unused_4 | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $80B977 | upload_deck | scene_upload.c | scene | PASS | R1 | 887 | 528 | 200 | 0 | 28 of 28 | 0 of 6 |
| $80B9C6 | upload_lava_cave | scene_upload.c | scene | PASS | R1 | 223 | 172 | 177 | 0 | 23 of 25 | 0 of 10 |
| $80B9FF | upload_lava_light | scene_tiles.c | scene | PASS | R1 | 51 | 41 | 82 | 0 | 36 of 36 | 0 of 7 |
| $80BA44 | upload_lava_glow | scene_tiles.c | scene | PASS | R1 | 51 | 42 | 84 | 0 | 35 of 35 | 0 of 9 |
| $80BAB1 | set_lava_tables | scene_tiles.c | scene | PASS | R1 | 51 | 39 | 84 | 0 | 74 of 74 | 0 of 21 |
| $80BB77 | upload_masts_in_rain | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 40 | all 12 |
| $80BBD5 | upload_fair | scene_upload.c | scene | PASS | R1 | 1091 | 694 | 406 | 0 | 45 of 45 | 0 of 12 |
| $80BC3D | upload_cabin | scene_upload.c | scene | PASS | R1 | 38 | 30 | 60 | 0 | 19 of 19 | 0 of 9 |
| $80BC6D | upload_unused_11 | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $80BC85 | upload_mine | scene_upload.c | scene | PASS | R1 | 120 | 95 | 189 | 0 | 27 of 27 | 0 of 10 |
| $80BD08 | upload_glints | scene_tiles.c | scene | PASS | R1 | 25 | 22 | 44 | 0 | 66 of 66 | 0 of 13 |
| $80BDAA | upload_masts_in_clouds | scene_upload.c | scene | PASS | R1 | 304 | 228 | 204 | 0 | 79 of 87 | 0 of 22 |
| $80BE9C | upload_forest_with_light | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 2 |
| $80BED2 | upload_forest_with_mist | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 20 | all 2 |
| $80BF08 | upload_swamp | scene_upload.c | scene | PASS | R1 | 910 | 521 | 201 | 0 | 50 of 50 | 0 of 14 |
| $80BF82 | upload_brambles | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 39 | all 11 |
| $80BFDE | upload_dark_hold | scene_upload.c | scene | PASS | R1 | 900 | 509 | 196 | 0 | 49 of 49 | 1 of 17: 140 |
| $80C05A | upload_lava_with_steam | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 8 |
| $80C074 | upload_sword_hall | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 115 | all 35 |
| $80C17A | color_part_at_least_0 | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $80C180 | upload_castle | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 7 |
| $80C1A9 | upload_acid_tiles_and_colors | scene_tiles.c | scene | PASS | R1 | 30 | 26 | 54 | 0 | 83 of 83 | 0 of 21 |
| $80C26B | upload_library | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 55 of 74 | all 23 |
| $80C31D | upload_ghost_tiles_far | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $80C321 | upload_ghost_tiles | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 43 | all 5 |
| $80C466 | upload_masts_in_water | scene_upload.c | scene | PASS | R1 | 142 | 107 | 203 | 0 | 22 of 22 | 0 of 10 |
| $80C4A5 | upload_hot_hold | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 71 of 92 | all 12 |
| $80C57E | color_part_at_least_0_b | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $80C584 | upload_last_room | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 10 |
| $80C5DE | upload_deck_at_sunset | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 15 |
| $80C65B | upload_freezing_cave | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 104 | all 15 |
| $80C750 | upload_jungle | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 49 | all 11 |
| $80C7C6 | upload_ice_cave | scene_upload.c | scene | PASS | R1 | 902 | 531 | 197 | 0 | 35 of 35 | 0 of 11 |
| $80C821 | upload_castle_with_acid | scene_upload.c | scene | PASS | R1 | 91 | 61 | 117 | 0 | 13 of 13 | 0 of 6 |
| $80C847 | upload_waving_brambles | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 39 | all 11 |
| $80C8AA | upload_mine_with_mist | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 32 | all 10 |
| $80C8FF | upload_shimmering_forest | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 10 |
| $80C973 | upload_wind_wave | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 78 | all 9 |
| $80CA1B | set_floor_tables | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 42 | all 11 |
| $80CA7E | set_ice_wave | scene_tiles.c | scene | PASS | R1 | 371 | 283 | 202 | 0 | 41 of 41 | 0 of 5 |
| $80CADD | next_in_ring_of_8 | scene_tiles.c | scene | WEAK | R1 | 616 | 439 | 202 | 0 | 6 of 6 | 0 of 1 |
| $80CAF5 | next_in_ring_of_8_b | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $80CAFD | upload_steam_columns | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 73 | all 14 |
| $80CBB1 | send_steam_column | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 20 |
| $80CC36 | upload_mist_tiles_and_wave | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 65 of 83 | all 10 |
| $80CCF8 | upload_honey_tiles | scene_tiles.c | scene | PASS | R1 | 184 | 139 | 202 | 0 | 43 of 43 | 0 of 7 |
| $80CDAE | upload_lava_tiles | scene_tiles.c | scene | PASS | R1 | 51 | 40 | 59 | 0 | 92 of 92 | 0 of 9 |
| $80CF21 | upload_water_tiles | scene_tiles.c | scene | PASS | R1 | 111 | 80 | 160 | 0 | 23 of 23 | 0 of 4 |
| $80CF58 | upload_rain | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 52 | all 8 |
| $80CFDC | upload_light_beams | scene_tiles.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 92 | all 25 |
| $80D451 | frame_unused_5 | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 24 | all 5 |
| $80D45A | frame_idle | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 22 | all 1 |
| $80D45D | frame_paused | scene_frames.c | scene | PASS | R1 | 3988 | 2710 | 1868 | 0 | 20 of 23 | 0 of 1 |
| $80D462 | frame_forest | scene_frames.c | scene | PASS | R1 | 3513 | 1727 | 701 | 0 | 31 of 34 | 0 of 11 |
| $80D486 | frame_hold_with_water | scene_frames.c | scene | PASS | R1 | 594 | 423 | 232 | 0 | 35 of 38 | 0 of 15 |
| $80D4B7 | splash_of_active_kong | scene_effects.c | scene | PASS | R1 | 218 | 172 | 292 | 0 | 24 of 24 | 0 of 9 |
| $80D4FA | move_water | scene_effects.c | scene | PASS | R1 | 761 | 591 | 704 | 0 | 37 of 37 | 0 of 13 |
| $80D557 | frame_honey | scene_frames.c | scene | PASS | R1 | 738 | 482 | 211 | 0 | 36 of 40 | 0 of 11 |
| $80D58C | frame_unused_4 | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 24 | all 5 |
| $80D595 | frame_deck | scene_frames.c | scene | PASS | R1 | 1569 | 685 | 240 | 0 | 34 of 37 | 0 of 14 |
| $80D5C3 | frame_lava | scene_frames.c | scene | PASS | R1 | 674 | 451 | 260 | 0 | 31 of 34 | 0 of 11 |
| $80D5E7 | frame_masts_above | scene_frames.c | scene | PASS | R1 | 794 | 487 | 228 | 0 | 38 of 41 | 0 of 12 |
| $80D61B | frame_fair | scene_frames.c | scene | PASS | R1 | 1863 | 914 | 467 | 0 | 32 of 35 | 0 of 12 |
| $80D642 | frame_cabin | scene_frames.c | scene | PASS | R1 | 132 | 102 | 221 | 0 | 30 of 34 | 0 of 11 |
| $80D665 | frame_unused_11 | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 24 | all 5 |
| $80D66E | frame_mine | scene_frames.c | scene | PASS | R1 | 438 | 323 | 472 | 0 | 32 of 35 | 0 of 12 |
| $80D695 | set_glint_colors | scene_effects.c | scene | PASS | R1 | 115 | 85 | 176 | 0 | 98 of 100 | 0 of 19 |
| $80D77A | fifth | scene_effects.c | scene | PASS | R1 | 66 | 55 | 110 | 0 | 8 of 8 | 0 of 2 |
| $80D784 | frame_beam_forest | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 35 | all 12 |
| $80D7AB | frame_mist_forest | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 35 | all 12 |
| $80D7E6 | push_by_wind | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 11 |
| $80D830 | frame_swamp | scene_frames.c | scene | PASS | R1 | 1569 | 674 | 226 | 0 | 31 of 34 | 0 of 11 |
| $80D854 | frame_brambles | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 39 | all 11 |
| $80D886 | frame_dark_hold | scene_frames.c | scene | PASS | R1 | 1569 | 676 | 244 | 0 | 35 of 38 | 0 of 15 |
| $80D8B7 | frame_hot_air | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 35 | all 12 |
| $80D8DE | frame_sword_hall | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 34 | all 11 |
| $80D902 | frame_castle | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 45 | all 16 |
| $80D941 | move_rising_floor | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 91 | all 32 |
| $80D9FB | move_floor | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 2 |
| $80DA21 | frame_library | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 34 | all 11 |
| $80DA45 | frame_masts_in_water | scene_frames.c | scene | PASS | R1 | 557 | 403 | 251 | 0 | 35 of 38 | 0 of 15 |
| $80DA76 | frame_last_room | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 34 | all 11 |
| $80DA9A | frame_sunset | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 38 | all 15 |
| $80DACB | frame_freezing_cave | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 46 | all 15 |
| $80DB12 | frame_jungle | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 34 | all 11 |
| $80DB36 | frame_ice_cave | scene_frames.c | scene | PASS | R1 | 1569 | 666 | 248 | 0 | 37 of 40 | 0 of 11 |
| $80DB6B | frame_acid | scene_frames.c | scene | PASS | R1 | 333 | 248 | 231 | 0 | 33 of 37 | 0 of 14 |
| $80DB99 | frame_windy_brambles | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 40 | all 12 |
| $80DBCE | frame_mist_mine | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 34 | all 11 |
| $80DBF2 | set_heat_wave | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 153 | all 16 |
| $80DD28 | next_in_ring_of_16 | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $80DD32 | next_in_ring_of_32 | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $80DD3C | frame_shimmer | scene_frames.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 35 | all 12 |
| $80DD63 | update_sunset_far | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $80DD67 | update_sunset | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 66 | all 17 |
| $80DE01 | place_steam_columns | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 143 | all 40 |
| $80DF94 | set_lantern | scene_effects.c | scene | PASS | R1 | 456 | 338 | 182 | 0 | 205 of 217 | 0 of 51 |
| $80E472 | start_fireworks | scene_effects.c | scene | PASS | R1 | 526 | 396 | 302 | 0 | 70 of 70 | 0 of 19 |
| $80E522 | far_layer_start | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 2 |
| $80E52B | far_layer_position | scene_effects.c | scene | PASS | R1 | 465 | 351 | 208 | 0 | 43 of 43 | 0 of 13 |
| $80E580 | set_sea_lines | scene_effects.c | scene | PASS | R1 | 494 | 375 | 246 | 0 | 84 of 84 | 0 of 24 |
| $80E63D | set_water_lines_only | scene_water.c | scene | PASS | R1 | 154 | 121 | 206 | 0 | 5 of 5 | 0 of 1 |
| $80E646 | set_water | scene_water.c | scene | PASS | R1 | 256 | 192 | 320 | 0 | 633 of 668 | 0 of 2 |
| $80E64E | set_water_surface | scene_water.c | scene | PASS | R1 | 957 | 568 | 302 | 0 | 629 of 664 | 1 of 116: 312 |
| $80EBB2 | write_plane | scene_water.c | scene | PASS | R1 | 754 | 491 | 236 | 0 | 150 of 150 | 0 of 14 |
| $80ECE5 | set_water_lines | scene_water.c | scene | PASS | R1 | 97 | 78 | 158 | 0 | 453 of 503 | 33 of 90: 71-87 105-120 |
| $80F157 | set_light_beams | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 120 | all 20 |
| $80F264 | set_beam_colors | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 51 | all 16 |
| $80F2C7 | set_beam_color | scene_effects.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | all 10 |
| $80F320 | upload_next_palette_far | scene_upload.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $80F324 | upload_next_palette | scene_upload.c | scene | PASS | R1 | 1735 | 1321 | 1188 | 0 | 25 of 25 | 0 of 11 |
| $80F35B | start_sprites | scene_effects.c | scene | PASS | R1 | 5554 | 3879 | 2013 | 0 | 31 of 31 | 0 of 15 |
| $80F3FB | set_up_credits | title_credits.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 22 |
| $80F482 | cast_frame | title_over.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 97 | all 38 |
| $80F946 | draw_cast_name | title_credits.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 91 | all 24 |
| $80FA11 | cast_walker | title_cast.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 9 |
| $80FA40 | cast_walker_from_list | title_cast.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 29 | all 17 |
| $80FA7C | open_game_over | title_over.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 46 | all 13 |
| $80FAC0 | game_over_frame | title_over.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 122 | all 22 |

### Bank $B3

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B380EC | update_loop_sounds_far | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B380F0 | update_loop_sounds | objects.c | objects | PASS | R1 | 5554 | 3867 | 1644 | 0 | 34 of 34 | 0 of 7 |
| $B3814F | set_loop_sound_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B38158 | set_loop_sound | objects.c | objects | PASS | R1 | 7744 | 4345 | 2598 | 0 | 35 of 35 | 0 of 12 |
| $B3819B | only_shown | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 2 |
| $B381B1 | only_shown_2 | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B381CA | no_blinking_far | objects_small.c | objects | WEAK | R1 | 87 | 72 | 144 | 0 | 2 of 2 | 0 of 1 |
| $B381CE | no_blinking | objects_small.c | objects | WEAK | R1 | 15 | 14 | 28 | 0 | 1 of 1 | 0 of 1 |
| $B381EB | animates_5 | objects_small.c | objects | PASS | R1 | 131 | 110 | 135 | 0 | 2 of 2 | 0 of 1 |
| $B381F2 | group_watcher_test | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B38201 | group_watcher | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38208 | animates_6 | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3820F | invincibility | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 31 | all 13 |
| $B38268 | animates_for_a_time | objects_small.c | objects | PASS | R1 | 196 | 144 | 169 | 0 | 9 of 9 | 0 of 7 |
| $B38280 | record_trail | objects.c | objects | PASS | R1 | 5548 | 3865 | 2184 | 0 | 65 of 65 | 0 of 20 |
| $B38342 | run_deferred_calls | objects.c | objects | PASS | R1 | 5585 | 3901 | 1429 | 0 | 16 of 16 | 0 of 12 |
| $B38668 | type_brute | objects_types.c | objects | PASS | R1 | 720 | 475 | 199 | 0 | 2 of 2 | 0 of 1 |
| $B3866F | type_brute_club | objects_types.c | objects | PASS | R1 | 720 | 467 | 179 | 0 | 2 of 2 | 0 of 1 |
| $B38676 | type_captain_gun | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3867D | type_shot_at_ape | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38684 | type_ball_for_captain | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3868B | type_captain_shot | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38692 | type_fight_picture | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38699 | type_fight_picture_2 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386A0 | type_fight_picture_3 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386A7 | type_fight_rope | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386AE | type_ape_pulled_up | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386B5 | type_tied_ape | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386BC | type_captain_struck | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386C3 | type_ape_rope | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386CA | type_ape_upper | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386D1 | type_fight_smoke | objects_types.c | objects | PASS | R1 | 56 | 40 | 63 | 0 | 2 of 2 | 0 of 1 |
| $B386D8 | type_captain_two_parts | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386DF | type_captain_part | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386E6 | type_captain | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386ED | type_fight_pieces | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386F4 | type_sword | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B386FB | type_sword_shot | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38702 | type_fight_hook | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38709 | type_barrel_for_sword | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38710 | type_sword_glow | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38717 | type_sword_front | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3871E | type_barrel_comes_down | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38725 | type_sword_shooting | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3872C | type_sword_beaten | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38733 | type_sword_beaten_2 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3873A | type_sword_piece_1 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38741 | type_sword_piece_2 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38748 | type_sword_piece_3 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3874F | type_sword_piece_4 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38756 | type_sword_piece_5 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3875D | type_sword_piece_6 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B38764 | type_sword_piece_7 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3876B | type_sword_piece_8 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38772 | type_egg | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38779 | type_bird | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38780 | type_bird_head | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38787 | type_wasp | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3878E | type_wasp_shield | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38795 | type_wasp_piece | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3879C | type_wasp_sting | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B387A3 | type_wasp_shot | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387AA | type_ghost_bird | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387B1 | type_ghost_bird_thing | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387B8 | type_ghost_bird_body | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387BF | type_drip | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387C6 | type_bouncer | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387CD | type_fight_end | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387D4 | type_floater | objects_types.c | objects | PASS | R1 | 30 | 21 | 49 | 0 | 2 of 2 | 0 of 1 |
| $B387DB | type_animation_list | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387E2 | type_bubble_maker | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387E9 | type_bubble | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387F0 | type_flier | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387F7 | type_seal | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B387FE | type_rising_air | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38805 | type_side_wind | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3880C | type_bonus_clock | objects_types.c | objects | PASS | R1 | 952 | 574 | 233 | 0 | 2 of 2 | 0 of 1 |
| $B38813 | type_wall_exit | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3881A | type_exit | objects_types.c | objects | PASS | R1 | 501 | 394 | 263 | 0 | 2 of 2 | 0 of 1 |
| $B38821 | type_draw_kong | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38828 | type_half_barrel | objects_types.c | objects | PASS | R1 | 16 | 11 | 24 | 0 | 2 of 2 | 0 of 1 |
| $B3882F | type_metal_cannon | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38836 | type_cannon_sign | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3883D | type_barrel_cannon | objects_types.c | objects | PASS | R1 | 305 | 239 | 364 | 0 | 2 of 2 | 0 of 1 |
| $B38844 | type_car_holder | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3884B | type_switch_barrel | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38852 | type_spark | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38859 | type_car | objects_types.c | objects | PASS | R1 | 38 | 25 | 75 | 0 | 2 of 2 | 0 of 1 |
| $B38860 | type_driver | objects_types.c | objects | PASS | R1 | 19 | 15 | 28 | 0 | 2 of 2 | 0 of 1 |
| $B38867 | type_ghost | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3886E | type_ghost_timer | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B38875 | type_coin | objects_types.c | objects | PASS | R1 | 133 | 105 | 190 | 0 | 2 of 2 | 0 of 1 |
| $B3887C | type_letter | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38883 | type_race | objects_types.c | objects | PASS | R1 | 19 | 14 | 28 | 0 | 2 of 2 | 0 of 1 |
| $B3888A | type_race_lights | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38891 | type_hummer_once | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B38898 | type_racer | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3889F | type_swarm | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B388A6 | type_swarm_mark | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B388AD | type_row_maker | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B388B4 | type_row_watcher | objects_types.c | objects | PASS | R1 | 30 | 24 | 39 | 0 | 2 of 2 | 0 of 1 |
| $B388BB | type_hummer | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B388C2 | type_stand_in | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B388C6 | type_kong_2 | objects_types.c | objects | PASS | R1 | 5539 | 3853 | 2188 | 0 | 1 of 1 | 0 of 1 |
| $B388CA | type_kong_1 | objects_types.c | objects | PASS | R1 | 5498 | 3814 | 2929 | 0 | 1 of 1 | 0 of 1 |
| $B388CE | type_nothing | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B388D1 | priority_line | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $B388EA | sort_against | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 5 |
| $B38906 | type_passer | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B3890A | type_passer_2 | objects_types.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B3890E | moves_with_kong | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 8 |
| $B38925 | counted_shot | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 16 | all 8 |
| $B38959 | riser | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 25 |
| $B389D9 | riser_moves | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 19 | all 13 |
| $B38A0A | drift_by_own_pull | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 17 | all 7 |
| $B38A2C | only_while_carrying | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B38A38 | animal_walker | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 25 |
| $B38AC2 | turn_at_wall | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 6 |
| $B38B08 | animal_climber | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 10 |
| $B38B72 | turn_at_wall_2 | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 1 |
| $B38BB4 | vanish_if_told | objects_animals.c | objects | PASS | R1 | 38 | 31 | 48 | 0 | 23 of 23 | 0 of 11 |
| $B38BEA | fall_off_if_on_moving_floor | objects_animals.c | objects | PASS | R1 | 38 | 25 | 37 | 0 | 13 of 13 | 0 of 7 |
| $B38C06 | animal_flier | objects_animals.c | objects | PASS | R1 | 207 | 151 | 166 | 0 | 8 of 8 | 14 of 33: 191-204 |
| $B38CAB | take_other_kong_along | objects_animals.c | objects | PASS | R1 | 18 | 14 | 30 | 0 | 11 of 11 | 0 of 7 |
| $B38CC5 | stay_under_kong | objects_animals.c | objects | PASS | R1 | 18 | 16 | 20 | 0 | 23 of 23 | 0 of 7 |
| $B38CF8 | animal_fall | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B38D10 | kong_state_flags | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 3: 99 |
| $B38D1D | mount_if_touched | objects_animals.c | objects | PASS | R1 | 38 | 30 | 59 | 0 | 45 of 60 | 7 of 16: 75-77 79-80 82-83 |
| $B38DA6 | animal_swimmer | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 32 |
| $B38E81 | away_too_long | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 14 | all 7 |
| $B38E9A | stay_in_water | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 6 |
| $B38EAD | companion | objects_animals.c | objects | PASS | R1 | 456 | 351 | 150 | 0 | 5 of 5 | 7 of 22: 311-313 325-328 |
| $B38F16 | companion_animation_speed | objects_animals.c | objects | PASS | R1 | 105 | 80 | 132 | 0 | 22 of 22 | 0 of 8 |
| $B38F40 | companion_steer | objects_animals.c | objects | PASS | R1 | 105 | 84 | 104 | 0 | 16 of 16 | 0 of 8 |
| $B38F62 | companion_x | objects_animals.c | objects | PASS | R1 | 21 | 15 | 21 | 0 | 27 of 27 | 0 of 1 |
| $B38F91 | companion_y | objects_animals.c | objects | PASS | R1 | 21 | 12 | 17 | 0 | 27 of 27 | 0 of 1 |
| $B38FC0 | animal_icon | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 42 |
| $B390B4 | glide | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 6 |
| $B390D7 | sixteenth | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | all 6 |
| $B390E5 | sixteenth_up | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 1 |
| $B390FE | negate_step | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 1 |
| $B39118 | show_animal_icon | objects_animals.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 10 |
| $B39164 | follows_kong | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 10 |
| $B3919D | arc | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 19 | all 11 |
| $B391CE | bob | objects_small.c | objects | PASS | R1 | 333 | 260 | 190 | 0 | 17 of 17 | 0 of 8 |
| $B391F5 | moves_and_animates | objects_small.c | objects | PASS | R1 | 38 | 31 | 47 | 0 | 3 of 3 | 0 of 1 |
| $B39200 | strewer | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 65 | all 19 |
| $B392AA | gauge | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 7 |
| $B392DE | animates | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B392E5 | bouncing_shot | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 14 | all 20 |
| $B39368 | animates_2 | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3936F | animates_3 | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B39376 | kong_barrel | objects_carried.c | objects | PASS | R1 | 393 | 297 | 519 | 0 | 7 of 7 | 9 of 38: 181-183 195-200 |
| $B394A0 | kong_barrel_sign | objects_carried.c | objects | PASS | R1 | 231 | 186 | 276 | 0 | 18 of 18 | 0 of 8 |
| $B394CA | tnt_barrel | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 32 |
| $B39580 | crate | objects_carried.c | objects | PASS | R1 | 193 | 144 | 164 | 0 | 7 of 7 | 8 of 15: 266-273 |
| $B395F8 | hook_part | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 11 | all 5 |
| $B39615 | hook | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 38 |
| $B396CE | offer_hook | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 50 | all 10 |
| $B39739 | falling_piece | objects_carried.c | objects | PASS | R1 | 352 | 270 | 415 | 0 | 13 of 13 | 0 of 9 |
| $B3975C | break_barrel_far | objects.c | objects | PASS | R1 | 1 | 1 | 2 | 0 | 2 of 2 | 0 of 1 |
| $B39760 | break_barrel_pieces_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B39764 | break_barrel | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 159 |
| $B3976B | break_barrel_pieces | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 2: 157 |
| $B39779 | break_small_pieces | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 2: 156 |
| $B39788 | animal_crate | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 22 |
| $B3979B | break_if_hit | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 16 |
| $B39845 | remember_broken | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 4 |
| $B39857 | barrel_cannon | objects_carried.c | objects | PASS | R1 | 30 | 22 | 50 | 0 | 5 of 5 | 5 of 20: 568 575-578 |
| $B398A7 | camera_ahead_far | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B398AB | camera_ahead | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 22 | all 7 |
| $B398D7 | other_kong_enters | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 31 | all 16 |
| $B3992E | active_kong_enters | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 32 | all 14 |
| $B39982 | enter_barrel_cannon_far | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B39986 | enter_barrel_cannon | objects_carried.c | objects | PASS | R1 | 8 | 8 | 12 | 0 | 19 of 38 | 11 of 19: 539-540 542-550 |
| $B39A5F | thrower_waits | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B39A6F | invincibility_barrel | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 13 |
| $B39AC0 | only_stands_there | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 3 | all 1 |
| $B39AC3 | cannon_ball | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 35 |
| $B39BA5 | hit_with_ball | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B39BB4 | falling_content | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 27 |
| $B39BCB | content_moves | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 10 |
| $B39C39 | become_content | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 11 |
| $B39C9A | treasure_chest | objects_carried.c | objects | PASS | R1 | 84 | 60 | 129 | 0 | 7 of 7 | 2 of 17: 385-386 |
| $B39DB0 | allowed_content | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 4 |
| $B39DCC | barrel | objects_carried.c | objects | PASS | R1 | 189 | 150 | 183 | 0 | 1 of 1 | 12 of 22: 133-142 144-145 |
| $B39E8D | hold_against | objects_carried.c | objects | PASS | R1 | 54 | 46 | 92 | 0 | 5 of 5 | 0 of 1 |
| $B39E9C | hit_with_barrel | objects_carried.c | objects | PASS | R1 | 12 | 11 | 21 | 0 | 5 of 5 | 0 of 1 |
| $B39EAB | hit_with_tnt | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B39EBA | turn_by_constant_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B39EBE | turn_by_constant | objects.c | objects | PASS | R1 | 120 | 97 | 157 | 0 | 4 of 4 | 0 of 2 |
| $B39EC8 | fall_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B39ECC | fall | objects.c | objects | PASS | R1 | 120 | 100 | 131 | 0 | 12 of 12 | 0 of 6 |
| $B39EEE | turn_by_constant_2 | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 4 | all 1 |
| $B39EF8 | fall_2 | objects.c | objects | PASS | R1 | 9 | 7 | 11 | 0 | 12 of 12 | 0 of 1 |
| $B39F10 | was_picked_up | objects_carried.c | objects | PASS | R1 | 112 | 81 | 88 | 0 | 30 of 30 | 0 of 13 |
| $B39F56 | follow_orders | objects_carried.c | objects | PASS | R1 | 64 | 52 | 73 | 0 | 73 of 86 | 1 of 21: 82 |
| $B3A003 | hold_in_hands_far | objects_carried.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3A007 | hold_in_hands | objects_carried.c | objects | PASS | R1 | 64 | 54 | 73 | 0 | 22 of 22 | 0 of 7 |
| $B3A037 | animates_4 | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3A03E | animal_sign | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 60 | all 16 |
| $B3A0C8 | target_prize | objects_small.c | objects | PASS | R1 | 462 | 344 | 155 | 0 | 11 of 11 | 26 of 39: 343-348 356-375 |
| $B3A187 | next_prize | objects_small.c | objects | PASS | R1 | 118 | 93 | 106 | 0 | 25 of 25 | 0 of 10 |
| $B3A1B2 | target_still_part | objects_small.c | objects | PASS | R1 | 462 | 351 | 132 | 0 | 5 of 5 | 0 of 1 |
| $B3A1C1 | target_barrel | objects_small.c | objects | PASS | R1 | 462 | 352 | 135 | 0 | 8 of 8 | 1 of 15: 392 |
| $B3A227 | target_is_there | objects_small.c | objects | WEAK | R1 | 339 | 244 | 136 | 0 | 10 of 10 | 0 of 2 |
| $B3A238 | target | objects_small.c | objects | PASS | R1 | 462 | 358 | 164 | 0 | 7 of 7 | 12 of 33: 298-308 310 |
| $B3A31A | target_throw | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 4 |
| $B3A331 | does_nothing | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B3A334 | effect_place_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3A338 | effect_place | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | all 5 |
| $B3A364 | was_struck_near | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3A3A3 | on_moving_floor | objects.c | objects | WEAK | R1 | 193 | 157 | 327 | 0 | 9 of 9 | 0 of 2 |
| $B3A3B4 | send_colors | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 10 |
| $B3A3CD | last_kong_is_beaten | objects.c | objects | WEAK | R1 | 25 | 17 | 25 | 0 | 15 of 15 | 0 of 2 |
| $B3A3EB | forget_if_away | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 6: 248 |
| $B3A3FC | sound_if_near_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3A400 | sound_if_near | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | all 8 |
| $B3A411 | enemy_not_always_frozen | objects_enemies.c | objects | PASS | R1 | 219 | 158 | 286 | 0 | 9 of 9 | 0 of 3 |
| $B3A426 | humming_enemy_1 | objects_enemies.c | objects | PASS | R1 | 1255 | 947 | 748 | 0 | 41 of 41 | 0 of 1 |
| $B3A435 | humming_enemy_2 | objects_enemies.c | objects | PASS | R1 | 50 | 41 | 86 | 0 | 40 of 40 | 0 of 1 |
| $B3A45A | enemy | objects_enemies.c | objects | PASS | R1 | 838 | 618 | 797 | 0 | 1 of 1 | 0 of 23 |
| $B3A5B9 | beetle_in_hands | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 7 | all 5 |
| $B3A5BF | turn_like_kong | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 11 | all 5 |
| $B3A5DA | beetle_in_hands_2 | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B3A5E1 | beetle_in_hands_3 | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B3A5E8 | keep_direction | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 1 |
| $B3A5F5 | hold_if_carried | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 5 | all 2 |
| $B3A600 | push_kong_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3A604 | push_kong | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 2 |
| $B3A623 | start_defeat_far | objects.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3A627 | start_defeat | objects.c | objects | PASS | R1 | 1 | 1 | 1 | 0 | 17 of 17 | 0 of 12 |
| $B3A652 | fall_away | objects_enemies.c | objects | PASS | R1 | 33 | 26 | 44 | 0 | 24 of 24 | 0 of 13 |
| $B3A693 | splash | objects_enemies.c | objects | PASS | R1 | 40 | 32 | 46 | 0 | 30 of 30 | 0 of 12 |
| $B3A6DC | make_splash | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 40 | 1 of 12: 37 |
| $B3A739 | beetle | objects_enemies.c | objects | PASS | R1 | 63 | 42 | 66 | 0 | 1 of 1 | 20 of 30: 383-389 391-403 |
| $B3AA3E | beetle_gets_faster | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 13 | all 5 |
| $B3AA92 | barrel_enemy | objects_enemies.c | objects | PASS | R1 | 31 | 27 | 48 | 0 | 1 of 1 | 13 of 23: 503-512 514-516 |
| $B3ABE2 | put_beside | objects_enemies.c | objects | PASS | R1 | 11 | 10 | 15 | 0 | 17 of 17 | 0 of 8 |
| $B3AC08 | sign_extend | objects_enemies.c | objects | WEAK | R1 | 2 | 2 | 4 | 0 | 6 of 6 | 0 of 2 |
| $B3AC15 | walker | objects_enemies.c | objects | PASS | R1 | 21 | 12 | 18 | 0 | 1 of 1 | 32 of 57: 707-709 714-722 724-728 730-732 735-736 744-746 749-755 |
| $B3ADD9 | walker_leaves_if_far | objects_enemies.c | objects | PASS | R1 | 2 | 2 | 6 | 0 | 19 of 19 | 0 of 8 |
| $B3AE03 | walker_contact | objects_enemies.c | objects | PASS | R1 | 2 | 2 | 8 | 0 | 38 of 46 | 0 of 17 |
| $B3AE72 | kong_flies | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 2: 582 |
| $B3AE85 | walker_hits | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 101 | all 21 |
| $B3AF28 | walker_jumps_back | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 14 |
| $B3AF78 | walker_is_safe | objects_enemies.c | objects | WEAK | R1 | 9 | 6 | 11 | 0 | 10 of 11 | 0 of 3 |
| $B3AF8F | walker_thrown_off | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 7 |
| $B3AFC2 | knock_out | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 4 |
| $B3AFD7 | near_kong | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 26 | 1 of 6: 532 |
| $B3B007 | near_kong_x | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 15 | all 1 |
| $B3B021 | near_kong_y | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 15 | all 1 |
| $B3B03B | moved_by_program | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 6 |
| $B3B04D | runner | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 61 |
| $B3B179 | runner_blinks | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 5 |
| $B3B194 | runner_contact | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 48 of 108 | all 15 |
| $B3B28E | turn_to_kong | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 10 |
| $B3B2BC | decay | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 9 |
| $B3B2DF | multiply8 | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B3B2F0 | stalker | objects_water.c | objects | PASS | R1 | 98 | 73 | 146 | 0 | 5 of 5 | 9 of 24: 330-337 339 |
| $B3B524 | pike | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 17 |
| $B3B557 | follow_or_bite | objects_water.c | objects | PASS | R1 | 25 | 15 | 22 | 0 | 33 of 34 | 0 of 6 |
| $B3B579 | look_for_kong | objects_water.c | objects | PASS | R1 | 1 | 1 | 2 | 0 | 21 of 22 | 0 of 8 |
| $B3B753 | aim | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 38 of 114 | all 24 |
| $B3B815 | sign_extend_2 | objects_enemies.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B3B822 | turn_home | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 55 | all 19 |
| $B3B887 | stay_under_water | objects_water.c | objects | PASS | R1 | 9 | 7 | 11 | 0 | 33 of 33 | 0 of 14 |
| $B3B8CB | animate_in_water | objects.c | objects | PASS | R1 | 219 | 167 | 230 | 0 | 18 of 18 | 0 of 8 |
| $B3B8F0 | humming_fish | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 17 |
| $B3B94F | darter | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 29 |
| $B3B98B | bounce_off_surface | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 14 | all 6 |
| $B3BA6E | aim_at_kong | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 6 |
| $B3BAA1 | hopper | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 23 |
| $B3BB58 | hopper_turns | objects_water.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 7 |
| $B3BBAF | sound_maker | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 15 |
| $B3BC01 | play_if_new | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 4 |
| $B3BC12 | leads_camera | objects_small.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 21 |
| $B3BC6B | flyer | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 41 |
| $B3BDA7 | flyer_takes_off | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 8 |
| $B3BDC7 | flyer_touched | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 40 | all 10 |
| $B3BE28 | replace_if_away | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 10 |
| $B3BE52 | shooter | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 10 |
| $B3BE92 | shooter_beaten | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 6 |
| $B3BEE6 | shoot | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 53 | all 15 |
| $B3BF57 | thrown_thing | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 9 |
| $B3C051 | next_bounce | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 10 |
| $B3C16C | roll | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 44 | all 18 |
| $B3C1DD | thrown_contact | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 49 | all 26 |
| $B3C24C | thrown_breaks | objects_air.c | objects | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 15 | all 9 |
| $B3C271 | water_line | things.c | objects2 | PASS | R1 | 82 | 58 | 99 | 0 | 91 of 98 | 0 of 24 |
| $B3C342 | only_stands | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 3 | all 1 |
| $B3C345 | bananas | things_collect.c | objects2 | PASS | R1 | 161 | 124 | 182 | 0 | 1 of 1 | 13 of 33: 53-61 63 68-70 |
| $B3C403 | life_balloon | things_collect.c | objects2 | PASS | R1 | 30 | 22 | 41 | 0 | 1 of 1 | 26 of 42: 92-101 108-120 122-124 |
| $B3C4BA | lends_colors | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 5 |
| $B3C4CE | swordsman | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 37 |
| $B3C62A | sword_beaten | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 54 | all 19 |
| $B3C6AB | sees_kong_far | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3C6AF | sees_kong_on_ground | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 50 | all 2 |
| $B3C6C0 | sees_kong | things.c | objects2 | PASS | R1 | 7 | 6 | 10 | 0 | 47 of 49 | 0 of 2 |
| $B3C71D | hook_thrower | things_enemies.c | objects2 | PASS | R1 | 83 | 59 | 104 | 0 | 1 of 1 | 19 of 35: 202-206 212-215 217-226 |
| $B3C878 | hooker_beaten | things_enemies.c | objects2 | PASS | R1 | 24 | 22 | 44 | 0 | 42 of 42 | 3 of 9: 150-152 |
| $B3C8DD | thrown_hook | things_enemies.c | objects2 | PASS | R1 | 30 | 26 | 45 | 0 | 1 of 1 | 4 of 41: 292-294 302 |
| $B3C98C | hook_hits | things_enemies.c | objects2 | PASS | R1 | 4 | 4 | 6 | 0 | 28 of 28 | 0 of 11 |
| $B3C9CB | driven_off | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 34 | all 12 |
| $B3CA1A | spiky_fish | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 24 |
| $B3CA85 | make_spikes | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 55 | all 22 |
| $B3CB38 | spike | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 11 | all 9 |
| $B3CB55 | run_script | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 12 | all 17 |
| $B3CB8C | read_script | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 30 |
| $B3CCA8 | passed_line | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 29 | all 11 |
| $B3CCDC | catcher | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 63 |
| $B3CE79 | run_program_here | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B3CE80 | hold_kongs | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 58 | all 14 |
| $B3CF41 | catcher_touched | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 57 | all 7 |
| $B3CF60 | catcher_catches | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 6 |
| $B3CF7F | catcher_result | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 46 | all 21 |
| $B3CFE6 | may_catch | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 16 | all 6 |
| $B3D008 | ghost | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 45 |
| $B3D0F1 | take_in_hand | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 68 of 68 | all 26 |
| $B3D184 | ghost_beaten | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 9 |
| $B3D1D9 | hold_out | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 36 | all 11 |
| $B3D2EC | animate_and_keep_flags | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 6 |
| $B3D2F9 | ghost_barrel | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 34 |
| $B3D3F9 | barrel_flies | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 13 |
| $B3D44A | flying_touched | things_enemies.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 8 |
| $B3D46C | put_off | things.c | objects2 | PASS | R1 | 37 | 28 | 44 | 0 | 11 of 11 | 0 of 4 |
| $B3D485 | move_from_home | things.c | objects2 | PASS | R1 | 4 | 4 | 7 | 0 | 20 of 20 | 0 of 15 |
| $B3D4AE | carry_kongs | things.c | objects2 | PASS | R1 | 4 | 4 | 7 | 0 | 22 of 25 | 1 of 13: 169 |
| $B3D4EB | stands_on | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 57 of 65 | 7 of 27: 130-131 149 152-155 |
| $B3D57B | balloon | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 16 |
| $B3D5AD | balloon_moves | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 11 |
| $B3D5E0 | balloon_steers | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 74 | all 27 |
| $B3D6DD | head | things.c | objects2 | PASS | R1 | 157 | 120 | 143 | 0 | 1 of 1 | 3 of 19: 324-326 |
| $B3D72B | head_carries | things.c | objects2 | PASS | R1 | 31 | 27 | 51 | 0 | 10 of 10 | 0 of 8 |
| $B3D741 | head_time | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 16 | all 14 |
| $B3D763 | head_switch | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 29 |
| $B3D7F8 | numbers_barrel | things_collect.c | objects2 | PASS | R1 | 23 | 18 | 35 | 0 | 1 of 1 | 12 of 20: 190-193 195-200 202-203 |
| $B3D907 | break_shared_pieces | things_collect.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B3D916 | leaves | things.c | objects2 | PASS | R1 | 14 | 13 | 26 | 0 | 2 of 2 | 0 of 1 |
| $B3D91D | type_by_number | things_types.c | objects2 | PASS | R1 | 556 | 419 | 433 | 0 | 4 of 4 | 0 of 6 |
| $B3D939 | seal | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 24 |
| $B3D9CD | rising_air | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 23 |
| $B3DA6C | riser_shows | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 7 |
| $B3DA88 | riser_entry | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 38 | all 9 |
| $B3DAC1 | riser_takes | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 7 |
| $B3DAD6 | side_wind | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 16 |
| $B3DB15 | wind_entry | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 32 | all 9 |
| $B3DB48 | wind_takes | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B3DB57 | wind_program | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 9 |
| $B3DBA9 | wind_blows | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 36 | all 11 |
| $B3DBFA | approach_xtarget | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 21 | all 8 |
| $B3DC21 | bonus_clock | things_exits.c | objects2 | PASS | R1 | 98 | 65 | 71 | 0 | 5 of 5 | 31 of 62: 404-421 423-425 427-433 436-438 |
| $B3DD6D | clock_runs | things_exits.c | objects2 | PASS | R1 | 20 | 18 | 22 | 0 | 25 of 25 | 0 of 10 |
| $B3DDA8 | clock_digits | things_exits.c | objects2 | PASS | R1 | 20 | 18 | 22 | 0 | 45 of 45 | 0 of 15 |
| $B3DE0A | blink_clock | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 307 |
| $B3DE26 | show_clock | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | 1 of 2: 308 |
| $B3DEF4 | room_is_won | things_exits.c | objects2 | WEAK | R1 | 20 | 14 | 28 | 0 | 7 of 7 | 0 of 2 |
| $B3DF00 | look_at_task | things_exits.c | objects2 | PASS | R1 | 20 | 16 | 26 | 0 | 21 of 24 | 4 of 10: 356-359 |
| $B3DF3C | show_object | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 5 |
| $B3DF48 | way_out | things_exits.c | objects2 | PASS | R1 | 27 | 17 | 27 | 0 | 5 of 5 | 29 of 46: 612-617 626-636 639-649 651 |
| $B3E08C | kong_is_at_exit | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | 1 of 3: 477 |
| $B3E0C9 | goes_out | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 60 | 7 of 11: 495-496 498-499 502-503 505 |
| $B3E14B | not_leaving | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 465 |
| $B3E15A | exit_in_picture | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 466 |
| $B3E16D | at_exit_height_in_water | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 18 | all 1 |
| $B3E172 | at_exit_height | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | 1 of 2: 468 |
| $B3E191 | at_exit | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 2 |
| $B3E1A9 | kong_on_ground | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B3E1B8 | pushes_out | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 19 | all 5 |
| $B3E1E2 | leave_level | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 64 of 66 | all 13 |
| $B3E287 | lower_kongs_far | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3E28B | lower_kongs | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 11 | all 6 |
| $B3E2A7 | lower | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B3E2C4 | walks_out | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B3E2D0 | walk_out_animation | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 15 | all 5 |
| $B3E2F4 | leave_fight | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 75 | all 13 |
| $B3E3AF | draw_kong_far | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3E3B3 | draw_kong | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 8 |
| $B3E3E3 | change_kong_colors_far | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3E3E7 | change_kong_colors | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 62 | all 14 |
| $B3E489 | color_blinks | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 6 |
| $B3E4C1 | start_blinking | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 4 |
| $B3E4D9 | half_barrel | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 31 |
| $B3E58C | let_kongs_out | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 15 | all 7 |
| $B3E5AD | animal_goes_on | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 7 | all 2 |
| $B3E5BC | put_kongs_in | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 25 of 35 | all 15 |
| $B3E615 | hide_animal | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 13 | all 6 |
| $B3E634 | shake | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | all 5 |
| $B3E65C | blinking_cannon | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 20 | all 6 |
| $B3E682 | cannon_sign | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 12 |
| $B3E6C4 | sign_blinks | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 8 |
| $B3E6EF | sign_goes_along | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 9 |
| $B3E72C | sign_shows | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 6 |
| $B3E74B | sign_number | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 5 |
| $B3E768 | cannon | things_cannon.c | objects2 | PASS | R1 | 12 | 8 | 16 | 0 | 5 of 5 | 115 of 125: 669-670 673 676-681 687-707 709-740 742-748 750-778 780-796 |
| $B3EAB6 | set_kong_collides | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 4 |
| $B3EC87 | set_time | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 6 | all 5 |
| $B3EC94 | fire_cloud | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 39 | all 10 |
| $B3ECE7 | fire_is_pressed | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 34 | all 14 |
| $B3ED2C | set_way_back | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 5 |
| $B3ED3B | time_is_over | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 7 |
| $B3ED5C | mark_done | things_exits.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B3ED6E | turn_round | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 47 | all 17 |
| $B3EDD4 | steer | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 12 |
| $B3EE05 | move_kong_inside | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 12 |
| $B3EE30 | keep_in_picture | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 8 |
| $B3EE60 | turn_to_rest | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 2 |
| $B3EE67 | turn_to_aim | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 2 |
| $B3EEB9 | looks_for_kongs | things_cannon.c | objects2 | PASS | R1 | 4 | 4 | 7 | 0 | 21 of 26 | 14 of 23: 280-284 286-294 |
| $B3EF84 | takes_kong | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 55 | all 24 |
| $B3F01D | aim_camera | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 32 | all 11 |
| $B3F05F | hold_camera | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 2 |
| $B3F069 | takes_other_kong | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 31 | all 16 |
| $B3F0B8 | hide_kongs | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 10 |
| $B3F0F4 | camera_to_middle | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 13 | all 5 |
| $B3F111 | camera_to_aim | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 5 |
| $B3F14C | hold_kong | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 6 |
| $B3F15C | fire_speed | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 48 | all 12 |
| $B3F1C9 | part_of_speed | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 19 | all 6 |
| $B3F1EF | let_kongs_go_far | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B3F1F3 | let_kongs_go | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 7 |
| $B3F207 | send_kongs_off | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 34 |
| $B3F2A6 | show_angle | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 37 | all 9 |
| $B3F33E | goes_its_way | things_cannon.c | objects2 | PASS | R1 | 4 | 4 | 8 | 0 | 18 of 36 | 0 of 7 |
| $B3F396 | step_on_way | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 74 of 78 | 7 of 24: 88-89 96 102-103 105 107 |
| $B3F42D | divide_long_far | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3F431 | multiply_and_divide | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 57 of 57 | 1 of 8: 76 |
| $B3F437 | divide_long | things_cannon.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 55 of 55 | 1 of 12: 64 |
| $B3F4B8 | minus_sine_far | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3F4BC | minus_cosine_far | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B3F4C0 | minus_sine | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B3F4CA | minus_cosine | things.c | objects2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |

### Bank $B4

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B48000 | new_game | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 69 of 69 | all 24 |
| $B480B2 | clear_bits | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 6 |
| $B480CD | report_to_map | level_report.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 125 of 245 | all 69 |
| $B48360 | open_road_at | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 5 |
| $B48368 | map_frame | shop_mapframe.c | shop | PASS | R1 | 2969 | 2176 | 1138 | 0 | 536 of 789 | 2 of 46: 381-382 |
| $B489ED | enter_map | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 37 | all 10 |
| $B48B15 | open_talk | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 121 | all 41 |
| $B48C6B | put_kong_at_target | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 6 |
| $B48C76 | make_coin_sign | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 6 |
| $B48C9D | set_up_talk | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 71 | all 30 |
| $B48D69 | kongs_come_in | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 6 |
| $B48D8E | make_talk_objects | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 7 |
| $B48DB5 | put_kongs_at_entrance | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 11 |
| $B48DFA | cranky_after_island | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 37 | all 11 |
| $B48E6C | story_frame | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 140 | all 36 |
| $B48FF4 | next_story_text | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 29 | all 13 |
| $B49043 | ranks_after_ending | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 58 | all 8 |
| $B49080 | draw_story_text | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 38 | all 8 |
| $B490D9 | unused_story | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 5 |
| $B49122 | after_unused_story | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B49126 | cranky_after_last_level | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 32 | all 8 |
| $B49188 | ranks_after_last_level | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 58 | all 8 |
| $B491C5 | save_after_last_level | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 8 |
| $B491D7 | fade_in_frame | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 53 | all 14 |
| $B49266 | draw_next_talk | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 105 | all 21 |
| $B4935E | talk_frame | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 174 | all 28 |
| $B49541 | mark_lines_of_swanky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 6 |
| $B49579 | mark_lines_of_cranky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 6 |
| $B495A8 | mark_lines_of_funky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 6 |
| $B495D3 | mark_lines_of_college | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 8 |
| $B49620 | mark_paid_lines | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 9 |
| $B496BB | show_saving_price | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 41 | all 2 |
| $B496C8 | replace_words | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 34 | all 9 |
| $B49704 | write_won_line | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 6 |
| $B49726 | write_words | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 8 |
| $B4974F | draw_menu | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 73 | all 19 |
| $B49875 | of_world | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 2 |
| $B49886 | menu_comes_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 51 | all 13 |
| $B4990F | text_goes_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 13 |
| $B4996E | move_picture | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 9 |
| $B49978 | menu_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 288 | all 30 |
| $B49AFC | draw_random_lower_text | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 1 |
| $B49B47 | put_arrow_on_first_line | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 2 |
| $B49B55 | put_arrow_on_first_answer | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 1 |
| $B49B63 | leave_talk_frame | level_talkleave.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 29 |
| $B49BDC | clear_new_ways_far | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B49BE0 | draw_random_text | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 37 | all 2 |
| $B49C2A | put_kongs_on_place | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | all 6 |
| $B49C4D | draw_arrow | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 5 |
| $B49DEA | paid_to_cranky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B49DFE | paid_to_swanky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B49E12 | paid_to_klubba | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B49E14 | paid_to_funky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B49E26 | paid_to_college | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B49E3A | line_bit | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B49E48 | fade_menu | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 59 | all 25 |
| $B49ED7 | step_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 11 |
| $B49EF1 | send_sprites | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 2 |
| $B49F1D | do_line_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 15 |
| $B49F61 | start_way_to_lost_world | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 56 | all 19 |
| $B49FFD | klubba_bit | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A00D | way_step_1 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B4A02D | way_step_2 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B4A051 | button_leaves | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B4A06E | jump_onto_klubbas_way | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B4A088 | way_step_3 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B4A0A8 | answer_of_cranky | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 31 | all 1 |
| $B4A0B5 | answer_of_college | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 1 |
| $B4A0FD | text_leaves_screen | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 6 |
| $B4A11F | text_goes_on_screen | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B4A135 | answer_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 22 |
| $B4A1D4 | my_coins | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A1E6 | last_word | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 51 | all 10 |
| $B4A26F | start_saving | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B4A288 | go_to_file_menu | level_talkleave.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 8 |
| $B4A2A4 | back_from_saving_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B4A2BC | start_flight | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 10 |
| $B4A303 | walk_to_barrel | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A313 | flight_step_1 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B4A333 | flight_step_2 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B4A357 | jump_into_barrel | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B4A371 | flight_step_3 | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B4A391 | start_quiz | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 38 | all 12 |
| $B4A3EE | question_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 52 | all 21 |
| $B4A483 | answers_come_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 13 |
| $B4A5E7 | judge_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 50 | all 18 |
| $B4A673 | judged_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 107 | all 30 |
| $B4A79F | make_prize | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 11 |
| $B4A7D8 | button_ends_text | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B4A7E7 | send_lower_text | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 2 |
| $B4A815 | draw_talk_frame | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 10 |
| $B4A830 | walk_past_klubba | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A840 | goodbye_left_slowly | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 1 |
| $B4A87F | goodbye_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 92 | all 26 |
| $B4A97C | walk_out_left_slowly | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A98C | goodbye_right | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 1 |
| $B4A9CB | walk_out_right | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4A9DB | goodbye_left | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 1 |
| $B4AA1A | walk_out_left | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4AA2A | klubba_refuses | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 6 |
| $B4AA69 | walk_back_from_klubba | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4AA79 | refused_step | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 89 | all 1 |
| $B4AB6E | too_dear_frame | shop_menu.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 89 | all 25 |
| $B4AC65 | draw_letter | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 14 | all 5 |
| $B4ADDF | use_text_bank | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B4ADE5 | use_menu_bank | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B4ADEB | draw_talk | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B4ADF6 | draw_menu_text | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B4AE01 | draw_own_text | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 45 of 45 | all 1 |
| $B4AE08 | draw_text | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 39 | all 25 |
| $B4AE58 | beat_next_rank | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 5 |
| $B4AE85 | draw_talk_sprites | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 14 |
| $B4AEAF | clear_talk_state | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 5 |
| $B4AEC3 | clear_line_table | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $B4AED3 | clear_new_ways | shop_map.c | shop | WEAK | R1 | 793 | 574 | 1014 | 0 | 9 of 9 | 0 of 2 |
| $B4AEE3 | look_for_end_of_line | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 75 | all 16 |
| $B4AFAD | show_island_first | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $B4AFC3 | follow_kongs | shop_map.c | shop | PASS | R1 | 793 | 608 | 1074 | 0 | 31 of 40 | 3 of 9: 195-197 |
| $B4B025 | start_line_far | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B4B029 | start_line | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 52 of 66 | all 14 |
| $B4B0CF | pack_progress | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 80 of 86 | all 17 |
| $B4B18F | unpack_roads | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 57 of 58 | all 11 |
| $B4B208 | open_new_ways | level_report.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 30 of 178 | all 63 |
| $B4B3AB | do_not_walk | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B4B3B8 | open_place | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 5 |
| $B4B3CD | clear_map | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 40 | all 9 |
| $B4B42D | forget_road | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 5 |
| $B4B43D | code_open_all | shop_mapframe.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 32 | all 12 |
| $B4B48D | code_lives_and_coins | shop_mapframe.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 11 |
| $B4B4B3 | code_back_to_island | shop_mapframe.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 9 |
| $B4B4D3 | unpack_places | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 72 of 82 | all 12 |
| $B4B591 | draw_sprite_list | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 74 | all 20 |
| $B4B62D | high_bits_at | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 6 |
| $B4B64F | draw_place | shop_map.c | shop | PASS | R1 | 793 | 580 | 617 | 0 | 65 of 77 | 0 of 17 |
| $B4B6F9 | draw_arrows | shop_map.c | shop | PASS | R1 | 374 | 275 | 543 | 0 | 89 of 104 | 0 of 28 |
| $B4B7CA | blink_lamps | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 9 |
| $B4B82A | still_picture | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B4B82B | float_in_the_air | shop_talk.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 69 | all 28 |
| $B4B8C6 | make_name_of_place | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 9 |
| $B4B8E0 | make_name | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 179 of 228 | all 51 |
| $B4BB03 | count_rooms_of_worlds | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | all 9 |
| $B4BB40 | all_coins_of_world | shop_map.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 16 | all 5 |
| $B4BB62 | draw_price | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 118 | all 7 |
| $B4BC51 | draw_hero_coins | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 134 | all 13 |
| $B4BD57 | split_digits | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 8 |
| $B4BD7C | divide | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 2 |
| $B4BD8D | start_text_change | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B4BD95 | start_lower_text_change | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B4BDA5 | set_text_tables | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 13 |
| $B4BDD6 | copy_line_table | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $B4BDE7 | text_comes | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B4BE0B | text_goes | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B4BE2F | reset_scroll | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 7 |
| $B4BE60 | last_talk_frame | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 8 |
| $B4BE96 | show_new_rank | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 7 |
| $B4BEB4 | show_ranks | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 7 |
| $B4BEEF | open_ranks | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 192 | all 66 |
| $B4C0E9 | put_head | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B4C0F6 | next_head | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B4C0FD | place_of_number | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $B4C139 | save_after_ending | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 8 |
| $B4C14E | ranks_to_map | shop_story.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 8 |
| $B4C175 | random_number | shop_text.c | shop | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 7 |

### Bank $B5

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B58000 | init_sound_far | sound.c | level | PASS | R1 | 14 | 14 | 0 | 0 | 3 of 3 | 0 of 1 |
| $B58003 | queue_effect | sound.c | level | PASS | R1 | 2 | 2 | 1 | 0 | 22 of 22 | 0 of 12 |
| $B58006 | load_song | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 9: 254 |
| $B58009 | start_song | sound.c | level | PASS | R1 | 1 | 1 | 0 | 0 | 14 of 14 | 0 of 5 |
| $B5800C | play_song | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | 1 of 5: 288 |
| $B5800F | play_song_part | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 28 | 1 of 6: 305 |
| $B58012 | set_sound_volume | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B58015 | unused_sound_entry | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 2 |
| $B58018 | change_song_part | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | 1 of 5: 296 |
| $B5801B | set_sound_pitch | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B5801E | run_effect_queue | sound.c | level | PASS | R1 | 1687 | 1288 | 1375 | 0 | 25 of 25 | 0 of 18 |
| $B58021 | play_effect | sound.c | level | PASS | R1 | 50 | 46 | 67 | 0 | 18 of 18 | 1 of 9: 330 |
| $B58024 | play_on_voice_5 | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $B58088 | play_effect_if_free | sound.c | level | PASS | R1 | 3 | 3 | 7 | 0 | 29 of 29 | 0 of 8 |
| $B5816D | reset_effects | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 8: 265 |
| $B58191 | init_sound | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 8: 241 |
| $B581AC | start_sound_program | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 2: 90 |
| $B581B7 | start_sound_program_at_6e3 | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B581FB | send_to_apu | sound.c | level | PASS | R1 | 4 | 4 | 2 | 0 | 12 of 12 | 0 of 6 |
| $B58213 | upload_sound_loader | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 32 | 2 of 17: 100 117 |
| $B5825C | upload_song_data | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 2: 226 |
| $B58277 | upload_song_effects | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 230 |
| $B5828F | upload_sound_program | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 5: 125 |
| $B582A9 | upload_common_samples | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | 1 of 11: 201 |
| $B582D1 | upload_samples | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 143 of 143 | 1 of 33: 187 |
| $B583FB | upload_block | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 55 of 55 | 1 of 5: 86 |
| $B5840D | upload_to_apu | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 46 of 46 | 6 of 19: 71 73-77 |
| $B58469 | upload_song_samples | sound.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 20 | 1 of 10: 222 |
| $B59C00 | load_current_picture | level_sprites.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 38 | all 11 |
| $B59C52 | draw_late_sprites | level_sprites.c | level | PASS | R1 | 38 | 29 | 42 | 0 | 45 of 45 | 6 of 16: 241-246 |
| $B59CAE | draw_sprite_at | level_sprites.c | level | PASS | R1 | 18 | 13 | 22 | 0 | 21 of 21 | 0 of 6 |
| $B59CCB | draw_object | level_sprites.c | level | PASS | R1 | 17 | 15 | 21 | 0 | 327 of 327 | 0 of 21 |
| $B59D3E | queue_tiles | level_sprites.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 56 of 56 | 1 of 18: 154 |
| $B59F40 | draw_all_sprites | level_sprites.c | level | PASS | R1 | 4601 | 2807 | 1789 | 0 | 277 of 278 | 0 of 19 |
| $B5A8DA | sort_sprites | level_sprites.c | level | PASS | R1 | 6728 | 4266 | 1512 | 0 | 31 of 31 | 0 of 13 |
| $B5A919 | send_sprite_tiles | level_sprites.c | level | PASS | R1 | 4704 | 3441 | 2343 | 0 | 23 of 23 | 0 of 12 |
| $B5A950 | fetch_back_column | level_map.c | level | PASS | R1 | 115 | 83 | 165 | 0 | 134 of 134 | 0 of 11 |
| $B5AA88 | send_back_column | level_map.c | level | PASS | R1 | 359 | 273 | 202 | 0 | 42 of 42 | 0 of 6 |
| $B5AAE6 | fetch_back_row | level_map.c | level | PASS | R1 | 115 | 97 | 196 | 0 | 115 of 155 | 0 of 7 |
| $B5AC25 | send_back_row | level_map.c | level | PASS | R1 | 359 | 274 | 202 | 0 | 48 of 48 | 0 of 4 |
| $B5AC9C | fetch_column_sideways | level_map.c | level | PASS | R1 | 1162 | 887 | 1103 | 0 | 156 of 156 | 0 of 1 |
| $B5ADD8 | send_layer_column | level_map.c | level | PASS | R1 | 1727 | 1296 | 1544 | 0 | 44 of 44 | 0 of 5 |
| $B5AE41 | send_second_column | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 4 |
| $B5AEA7 | fetch_row_sideways | level_map.c | level | PASS | R1 | 1162 | 837 | 1073 | 0 | 176 of 176 | 0 of 1 |
| $B5B00B | send_layer_row | level_map.c | level | PASS | R1 | 1727 | 1326 | 1530 | 0 | 49 of 49 | 0 of 5 |
| $B5B085 | send_second_row | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 48 | all 4 |
| $B5B0FC | fetch_column_16 | level_map.c | level | PASS | R1 | 200 | 147 | 294 | 0 | 158 of 158 | 0 of 1 |
| $B5B20D | fetch_row_16 | level_map.c | level | PASS | R1 | 200 | 146 | 298 | 0 | 175 of 175 | 0 of 1 |
| $B5B317 | update_layer_16 | level_map.c | level | PASS | R1 | 821 | 621 | 546 | 0 | 3 of 3 | 0 of 1 |
| $B5B322 | fetch_column_80 | level_map.c | level | PASS | R1 | 132 | 99 | 199 | 0 | 163 of 163 | 0 of 1 |
| $B5B43A | fetch_row_80 | level_map.c | level | PASS | R1 | 132 | 100 | 175 | 0 | 179 of 179 | 0 of 1 |
| $B5B54A | update_layer_80 | level_map.c | level | PASS | R1 | 577 | 445 | 393 | 0 | 3 of 3 | 0 of 1 |
| $B5B555 | fetch_column_96 | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 163 | all 1 |
| $B5B66D | fetch_row_96 | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 46 of 179 | all 1 |
| $B5B77D | update_layer_96 | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B5B788 | fetch_column_32 | level_map.c | level | PASS | R1 | 124 | 88 | 179 | 0 | 159 of 159 | 0 of 1 |
| $B5B89A | fetch_row_32 | level_map.c | level | PASS | R1 | 124 | 85 | 157 | 0 | 176 of 176 | 0 of 1 |
| $B5B9A5 | update_layer_32 | level_map.c | level | PASS | R1 | 501 | 377 | 514 | 0 | 3 of 3 | 0 of 1 |
| $B5B9B0 | update_layer_sideways | level_map.c | level | PASS | R1 | 3626 | 2464 | 1554 | 0 | 3 of 3 | 0 of 1 |
| $B5B9BB | update_back_layer | level_map.c | level | PASS | R1 | 465 | 350 | 202 | 0 | 3 of 3 | 0 of 5 |
| $B5B9C4 | update_two_layers | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 11 |
| $B5B9ED | draw_first_screen_far | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B5B9F1 | draw_first_screen | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 62 of 62 | all 27 |
| $B5BA99 | fetch_new_columns | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 26 | all 7 |
| $B5BADE | send_new_columns | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 5 |
| $B5BCA8 | set_layout | level_map.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 41 | all 16 |
| $B5C2DB | ground_with_floor | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 80 | all 25 |
| $B5C384 | ground_last_fight | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 4 |
| $B5C397 | ground_cabin | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 4: 362 |
| $B5C39F | ground_with_ice | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 119 of 150 | all 13 |
| $B5C3D5 | ground_at_x | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | all 1 |
| $B5C3E1 | ground_here | map_terrain.c | map | PASS | R1 | 3 | 3 | 4 | 0 | 10 of 10 | 0 of 1 |
| $B5C3E3 | ground_at_y | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 1 |
| $B5C3E7 | ground_at | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B5C3F4 | ground_boss_way | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 127 of 139 | all 6 |
| $B5C414 | ground_32_wide | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 120 of 123 | 1 of 2: 355 |
| $B5C510 | ground_16_wide | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 115 of 122 | 1 of 2: 354 |
| $B5C60B | ground_80_wide | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 119 of 126 | 1 of 5: 356 |
| $B5C70C | ground_96_wide | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 126 | all 5 |
| $B5C80D | ground_in_columns_deep | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 147 of 151 | 1 of 7: 359 |
| $B5C82C | ground_in_columns | map_terrain.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 133 of 137 | 1 of 33: 358 |
| $B5CDDE | animate_kongs | map_screen.c | map | PASS | R1 | 2969 | 2126 | 692 | 0 | 7 of 7 | 0 of 5 |
| $B5CDEF | animate_kong | map_screen.c | map | PASS | R1 | 1686 | 1281 | 811 | 0 | 3 of 3 | 0 of 5 |
| $B5CDFD | open_map | level_mapopen.c | level | PASS | R1 | 6 | 6 | 0 | 0 | 11 of 11 | 3 of 18: 105-106 111 |
| $B5CEEB | forget_objects | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B5D13B | island_frame | level_mapframes.c | level | PASS | R1 | 6292 | 3323 | 1254 | 0 | 90 of 149 | 1 of 12: 92 |
| $B5D23F | start_walking | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 38 of 60 | all 14 |
| $B5D2CA | leave_for_map | level_mapframes.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 41 | all 17 |
| $B5D334 | world_frame | level_mapframes.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 49 of 216 | all 35 |
| $B5D44A | leave_for_other_player | level_mapframes.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 9 |
| $B5D47A | leave_for_level | level_mapframes.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 6 |
| $B5D48E | draw_map_sprites | map_screen.c | map | PASS | R1 | 2969 | 2127 | 806 | 0 | 11 of 11 | 0 of 10 |
| $B5D4A7 | fall_frame | level_mapframes.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 87 | all 26 |
| $B5D580 | set_up_island | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 215 of 351 | all 26 |
| $B5D96E | make_kongs | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 30 | all 9 |
| $B5D9BE | make_dixie_on_map | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B5D9CE | make_diddy_on_map | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B5DA1E | map_sine | map_screen.c | map | WEAK | R1 | 10224 | 4059 | 1212 | 0 | 14 of 14 | 0 of 1 |
| $B5DA3D | move_island | map_screen.c | map | PASS | R1 | 2969 | 2117 | 1203 | 0 | 302 of 304 | 0 of 19 |
| $B5DCBB | move_ship_and_rool | map_screen.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 135 of 290 | 7 of 13: 273-274 278-281 285 |
| $B5DF4F | colour_island | map_screen.c | map | PASS | R1 | 2969 | 2128 | 1224 | 0 | 106 of 106 | 0 of 30 |
| $B5E054 | send_glowing_colour | map_screen.c | map | PASS | R1 | 2523 | 1848 | 1212 | 0 | 27 of 27 | 0 of 9 |
| $B5E085 | glow | map_screen.c | map | PASS | R1 | 2025 | 1446 | 1212 | 0 | 14 of 14 | 0 of 7 |
| $B5E0E2 | set_up_camera | map_camera.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 251 of 256 | all 61 |
| $B5E43E | camera_normal | map_camera.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 45 of 45 | 1 of 14: 196 |
| $B5E50D | update_camera | map_camera.c | map | PASS | R1 | 5554 | 3809 | 3094 | 0 | 36 of 36 | 0 of 13 |
| $B5F0CD | shake_sideways | map_camera.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 2 |
| $B5F0ED | shake_up_down | map_camera.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 2 |
| $B5F0FD | update_bananas | map_bananas.c | map | PASS | R1 | 1675 | 1280 | 1325 | 0 | 4 of 4 | 0 of 6 |
| $B5F109 | place_bananas | map_bananas.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 211 of 213 | all 46 |
| $B5F3E9 | find_first_group | map_bananas.c | map | PASS | R1 | 395 | 309 | 453 | 0 | 89 of 89 | 0 of 22 |
| $B5F4C4 | draw_all_bananas | map_bananas.c | map | PASS | R1 | 395 | 298 | 415 | 0 | 64 of 64 | 0 of 20 |
| $B5F94C | banana_from_object | map_bananas.c | map | NODATA | R1 | 0 | 0 | 0 | 0 | 62 of 77 | all 7 |

### Bank $B6

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B68000 | only_leaves | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B68007 | message_from_itself | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B6800D | contact_puff | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 6 |
| $B68025 | fight_types | bank6a_captain.c | bank6a | PASS | R1 | 514 | 387 | 176 | 0 | 4 of 4 | 0 of 6 |
| $B68053 | brute_object | bank6a_club.c | bank6a | PASS | R1 | 56 | 44 | 69 | 0 | 101 of 120 | 0 of 1 |
| $B68186 | watch_barrel | bank6a_club.c | bank6a | WEAK | R1 | 2 | 2 | 3 | 0 | 9 of 9 | 0 of 5 |
| $B6819C | ground_shakes | bank6a_club.c | bank6a | PASS | R1 | 2 | 2 | 8 | 0 | 40 of 44 | 0 of 9 |
| $B6820D | strike_at_barrel | bank6a_club.c | bank6a | PASS | R1 | 2 | 2 | 4 | 0 | 16 of 49 | 6 of 14: 262-264 266-268 |
| $B6828C | set_club_box | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 33 | 1 of 11: 251 |
| $B682DF | club_object | bank6a_club.c | bank6a | PASS | R1 | 64 | 47 | 77 | 0 | 69 of 151 | 0 of 5 |
| $B689F8 | brute_is_hit | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 64 | all 24 |
| $B68AAB | throw_pieces | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 29 | all 13 |
| $B68BBB | brute_flies_up | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 38 | all 18 |
| $B68C27 | brute_falls | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 16 |
| $B68C6B | brute_lies | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 5 |
| $B68C82 | brute_thrown_back | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 13 |
| $B68CB7 | brute_has_landed | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B68CC2 | brute_goes_on | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 6 |
| $B68CE1 | club_is_back | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 34 | all 9 |
| $B68D37 | tnt_barrel_comes | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 8 |
| $B68D59 | part_follows_far | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B68D5D | part_follows | bank6a_club.c | bank6a | PASS | R1 | 2 | 2 | 1 | 0 | 8 of 8 | 0 of 4 |
| $B68D65 | put_at | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 5: 30 |
| $B68D70 | captain_object | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 175 | all 1 |
| $B68F37 | bring_forward | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B68F50 | make_ape | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 9 |
| $B68F76 | blink_shots | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 4 |
| $B68F9B | watch_ice | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 10 |
| $B68FD8 | watch_kong_barrel | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 4 |
| $B68FE9 | change_places | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 41 | all 11 |
| $B69043 | captain_goes_on_1 | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 1 |
| $B69397 | captain_part_object | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 75 | all 3 |
| $B69493 | boss_hides | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B69499 | boss_shows | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6949C | salvo_9 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 6 |
| $B694F3 | salvo_8 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 34 | all 9 |
| $B69557 | roll_on | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B69572 | salvo_7 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 48 | all 13 |
| $B695ED | salvo_6 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 8 |
| $B69687 | shoot_special | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 8 |
| $B696B5 | salvo_5 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 53 | all 11 |
| $B69747 | salvo_4 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 66 | all 1 |
| $B697FC | salvo_3 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 46 | all 1 |
| $B69877 | salvo_1 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 59 | all 1 |
| $B69917 | salvo_2 | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 53 | all 13 |
| $B699A8 | salvo_unused | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 47 | all 1 |
| $B699C5 | put_at_gun | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 6 |
| $B699EB | shot_at_ape | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 39 | all 22 |
| $B69A5A | ball_object | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 221 | all 1 |
| $B69C70 | fly_away | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 8 |
| $B69C87 | remove_outside | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 6 |
| $B69C9F | ball_jumps | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 9 |
| $B69CF2 | captain_is_hit | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 59 | all 28 |
| $B69D96 | captain_is_beaten | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 11 |
| $B69DC2 | captain_flies_up | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 41 | all 21 |
| $B69E7D | shot_bounces_off | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 1 |
| $B69EB0 | knock_both | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 11 |
| $B69EEA | shot_object | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 369 | all 1 |
| $B6A1C2 | shot_in_hands | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 74 | all 1 |
| $B6A3A1 | drop_shot | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6A3CE | throws_nobody_2 | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B6A3D6 | only_animated | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6A3DD | rope_or_wreckage | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6A3F4 | ape_animation_247 | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B6A40F | ape_comes | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6A41C | ape_goes | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6A421 | ape_falls | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6A43B | ape_scene | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 38 | all 17 |
| $B6A485 | ape_object | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B6A51B | ape_parts_follow | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 7 |
| $B6A5B0 | ape_before_captain | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 37 | all 15 |
| $B6A6FD | look_to_kong_far | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6A701 | look_to_kong | bank6a_club.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | 1 of 5: 46 |
| $B6A725 | captain_leaves | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 40 |
| $B6A7E8 | captain_is_struck_away | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 10 |
| $B6A82A | ape_part | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6A838 | ape_is_struck | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 21 | all 8 |
| $B6A877 | flies_by_itself | bank6a_captain.c | bank6a | PASS | R1 | 7 | 6 | 8 | 0 | 9 of 9 | 0 of 6 |
| $B6A892 | gun_flash | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 9 |
| $B6A8E0 | gun_bursts | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 120 | all 33 |
| $B6AA27 | smoke_at_gun_right | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6AA49 | smoke_at_gun_left | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6AA6B | smoke_puff | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B6AA78 | color_of_new | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 6 |
| $B6AA8B | throws_kongs | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B6AA93 | throws_nobody | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B6AA9B | dust_lower | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B6AAA4 | dust_back | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6AAAA | shock_begins | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 5 |
| $B6AABE | captain_trembles | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 53 | all 10 |
| $B6AB5F | make_spark | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 9 |
| $B6AB94 | tremble | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 10 |
| $B6ABCB | captain_recovers | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 79 | all 19 |
| $B6AC99 | captain_gets_up | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 4 |
| $B6ACD8 | captain_goes_on_3 | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B6ACF3 | ball_lies_ready | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6AD02 | kong_barrel_comes | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6AD0D | captain_goes_on_2 | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B6AD29 | puff_away | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 16 |
| $B6AD8B | boss_is_hurt | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B6AD93 | boss_is_not_hurt | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B6AD9B | kong_drops_it | bank6a_shots.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 5 |
| $B6ADC6 | set_run_speed | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 5 |
| $B6ADF1 | start_round | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 49 | all 23 |
| $B6AF3E | step_thrown_back | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 83 | all 27 |
| $B6B68F | run_step_far | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 6 | all 7 |
| $B6B697 | run_step2_far | bank6a_captain.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B6B7C7 | step_no_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B6B7C8 | step_gun_breaks | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 52 | all 26 |
| $B6B84C | step_salvo | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 7 |
| $B6B874 | step_salvo_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 11 |
| $B6B8BD | step_shoot_ape | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 13 |
| $B6B903 | step_strike | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 5 |
| $B6B93D | step_ape | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 31 | all 13 |
| $B6B982 | set_ape_side | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6B995 | step_jump | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 69 | all 22 |
| $B6BA3F | step_jump_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 6 |
| $B6BAB8 | step_closed | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6BABF | step_wait_for_barrel | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B6BAD8 | step_wait_for_barrel_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 4 |
| $B6BAF3 | step_hop | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 9 |
| $B6BB2B | step_hop_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 11 |
| $B6BB6C | step_no_barrel | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 17 | all 11 |
| $B6BB98 | step_shake | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 2 |
| $B6BBA4 | step_turn_to_kong | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 4 |
| $B6BBAA | turn_to_kong_now | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 14 | all 7 |
| $B6BBCB | step_roar | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $B6BBE2 | step_rise | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 36 | all 11 |
| $B6BC3E | step_rise_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 23 | all 9 |
| $B6BC7B | step_stomp | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 34 | all 11 |
| $B6BCCF | step_stomp_frame | bank6a_steps.c | bank6a | PASS | R1 | 1 | 1 | 4 | 0 | 40 of 56 | 12 of 20: 322-324 331-339 |
| $B6BD73 | step_away | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6BD7D | step_not_away | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6BD84 | step_colors | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 6 |
| $B6BDA4 | step_colors_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 8 |
| $B6BDE2 | step_wait_if_changed | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 4 |
| $B6BE00 | step_pull | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 10 |
| $B6BE0D | step_appear | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 11 |
| $B6BE70 | turn_both_round | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B6BE7D | turn_boss_round | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B6BE85 | step_priority | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | all 11 |
| $B6BEC5 | step_flicker | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 5 |
| $B6BECF | boss_behind_kongs | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6BEDA | step_flicker_ends | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 6 |
| $B6BEE8 | step_normal_colors | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6BEEE | step_three_shots | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 6 |
| $B6BF11 | step_three_shots_frame | bank6a_steps.c | bank6a | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 93 | all 23 |
| $B6C00A | command_shoot | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 17 |
| $B6C071 | command_go_to_without_shot | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $B6C082 | command_shot_goes | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 6 |
| $B6C0A0 | command_pull | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 10 |
| $B6C0FF | wind_stops | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 9 |
| $B6C122 | captain_pulls | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 90 | all 25 |
| $B6C20B | nothing | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B6C20C | command_salvo | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 7 |
| $B6C256 | salvo | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 8 |
| $B6C28F | gun_smoke | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 12 |
| $B6C2DA | command_run | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 54 | all 18 |
| $B6C36C | captain_runs | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 88 | all 22 |
| $B6C44F | put_there | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C45A | command_wait | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B6C464 | waits | bank6b_script.c | bank6b | PASS | R1 | 1 | 1 | 1 | 0 | 7 of 7 | 1 of 3: 444 |
| $B6C474 | command_fly_by_hits | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 56 of 97 | all 6 |
| $B6C48A | command_captain_looks | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 7 |
| $B6C4AE | command_look_to_kong | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 6 |
| $B6C4D3 | command_mark | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 6 |
| $B6C4F1 | command_break_it | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $B6C504 | command_wait_for_kong | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C50E | waits_for_kong | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6C51F | command_away | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6C52B | command_hooks | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 46 | all 20 |
| $B6C591 | command_set_height | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6C59D | goal_from | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 5 |
| $B6C5AF | command_fly_to_height | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 64 of 101 | all 6 |
| $B6C5BB | command_second_bird_begins | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 14 |
| $B6C603 | command_tremble | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 11 |
| $B6C635 | command_eggs_whole | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C643 | command_can_be_hurt | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6C64F | command_rider_goes | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C657 | command_rider | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 12 |
| $B6C68B | command_burst | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 9 |
| $B6C6BE | command_other_side | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C6C8 | command_no_turning | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C6D2 | command_turning | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6C6DC | command_eggs_fall | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B6C6EF | command_fly_to_corner | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 93 | all 10 |
| $B6C7B4 | command_begin_again_at | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B6C7C4 | command_begin_again_by_side | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 6 |
| $B6C7E0 | command_pause | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 7 |
| $B6C7EF | command_egg_ends_pause | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6C7FF | command_shake | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 9 |
| $B6C816 | command_take_egg | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 11 |
| $B6C848 | command_drop_egg | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 133 | all 33 |
| $B6C977 | command_go_to | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 7 |
| $B6C994 | command_turn | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 10 |
| $B6C9C4 | command_hover_open | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 6 |
| $B6C9E5 | command_hover_usual | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 5 |
| $B6C9FF | command_hover | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 5 |
| $B6CA27 | hovers | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 58 | all 16 |
| $B6CA9E | blow_is_over | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6CAA9 | command_animate | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B6CAB7 | animate_from | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 6 |
| $B6CAD7 | waits_for_turn | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6CAE3 | command_priority | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 8 |
| $B6CB0D | command_egg_priority | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 7 |
| $B6CB2E | begin_to_turn | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 9 |
| $B6CB65 | command_fly_by | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 59 of 105 | all 8 |
| $B6CB77 | command_fly_to | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 59 of 104 | all 8 |
| $B6CC53 | flies | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 45 of 214 | all 48 |
| $B6CEA7 | bounce_off_far | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6CEBE | bounce_off | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 85 | all 23 |
| $B6CF65 | contact_keeps_side | bank6b_script.c | bank6b | PASS | R1 | 6 | 6 | 14 | 0 | 12 of 12 | 0 of 6 |
| $B6CF78 | arrived | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 13 | all 6 |
| $B6CF91 | egg_side_3 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6CF96 | egg_side_1 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6CF9B | egg_side_minus_1 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6CFA0 | egg_side_0 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6CFA5 | egg_side_2 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B6CFAA | egg_side_minus_2 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B6CFCA | rider_side_10 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6CFD1 | rider_side_0 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6CFD8 | rider_side_minus_10 | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6CFDF | rider_side | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 6 |
| $B6D008 | go_on_with_script | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 2 |
| $B6D02E | two_parts | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 9 |
| $B6D06E | only_animates | bank6b_script.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6D171 | fight_types_2 | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 6 |
| $B6D1A1 | sword | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 163 | all 16 |
| $B6D358 | look_after_barrel | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 41 | all 14 |
| $B6D3C1 | barrel_is_gone | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 7 |
| $B6D3EB | next_barrel | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 12 |
| $B6D424 | random_place | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 6 |
| $B6D471 | sword_moves | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 397 | all 38 |
| $B6D7F0 | sway_far | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B6D7F4 | sway | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 18 | all 5 |
| $B6D827 | flicker_angry_far | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6D82B | flicker_far | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6D82F | flicker_angry | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $B6D835 | flicker | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 9 |
| $B6D863 | flicker_angry_by_number | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $B6D869 | flicker_by_number | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 1 |
| $B6D923 | bank_ba | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B6D929 | next_piece | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 60 | all 21 |
| $B6D9B0 | step_looks_round | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 10 |
| $B6D9DD | step_enters | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 9 |
| $B6DA16 | step_strikes | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 15 |
| $B6DA5F | step_brakes | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 12 |
| $B6DA93 | step_goes_on | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 7 |
| $B6DAAF | sword_shoots | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 57 | all 17 |
| $B6DB36 | shooting_ends | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 7 |
| $B6DB52 | add_grip | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | all 2 |
| $B6DB86 | take_off_grip | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | all 2 |
| $B6DBBA | next_grip | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 14 | all 1 |
| $B6DBD2 | to_the_sword | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B6DBE0 | part_appears | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 7 |
| $B6DBF6 | hides | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B6DBFC | sword_turns | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 1 |
| $B6DC1F | flip_far | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6DC23 | flip | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B6DC2B | all_flip | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B6DC3F | has_turned | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 46 | all 8 |
| $B6DC9B | follow_kong | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 2 |
| $B6DD13 | step_is_over | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 66 | all 15 |
| $B6DD63 | sword_shot | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 13 |
| $B6DE34 | shot | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 156 | all 33 |
| $B6DF9F | look_after_hooks | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 82 | all 31 |
| $B6E068 | calm_colours | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 4 |
| $B6E0F3 | sword_hook | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 60 | all 1 |
| $B6E275 | sword_is_hit | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 116 | all 40 |
| $B6E3EA | step_hurt | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 10 |
| $B6E41C | go_way | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 10 |
| $B6E46E | step_comes_back | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 10 |
| $B6E49E | barrel_to_throw | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 29 |
| $B6E504 | barrel_was_taken | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 8 |
| $B6E55D | this_flies_off | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 1 |
| $B6E55F | thrown_flies_off | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 9 |
| $B6E591 | barrel_has_message | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 54 | all 32 |
| $B6E69F | touch_with_boxes | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 59 | all 17 |
| $B6E736 | box_of_list_far | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B6E73A | set_next_box | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6E743 | box_of_list | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 37 | all 12 |
| $B6E79E | animated_a | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6E7A5 | front_half | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 39 | all 14 |
| $B6E80D | step_falls_apart | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 68 | all 33 |
| $B6E8C5 | small_step | bank6b_sword.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 6 |
| $B6E97C | barrel_comes | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 12 |
| $B6E9DD | animated_b | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6E9E4 | beaten_sword | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 60 | all 25 |
| $B6EA7F | flying_part_steps_far | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6EA83 | flying_part_steps | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 9 |
| $B6EAA4 | beaten_part | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B6EAB8 | piece | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 140 | all 34 |
| $B6EC0A | piece_turns_back | bank6b_things.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 7 |
| $B6ECF3 | egg | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 453 | all 32 |
| $B6F063 | egg_is_lost | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 4 |
| $B6F102 | egg_waits | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 144 | all 11 |
| $B6F266 | shell_flies | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 50 | all 15 |
| $B6F2CE | rain_is_over | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 14 |
| $B6F326 | eggs_rain | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 238 | all 45 |
| $B6F571 | bird | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 174 | all 30 |
| $B6F71A | egg_picture | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 5 | all 1 |
| $B6F725 | egg_has_picture | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B6F72F | egg_spins | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 4 |
| $B6F746 | egg_is_empty | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B6F753 | late_animations | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 13 |
| $B6F7C3 | bird_head | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 42 | all 16 |
| $B6F82D | bird_is_hit | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 75 | all 24 |
| $B6F8EE | bounces_off | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6F8F3 | rider_goes | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $B6F904 | begin_to_fall | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 11 |
| $B6FE9E | burst_far | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B6FEA2 | burst | bank6b_bird.c | bank6b | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 7 |

### Bank $B8

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B8808E | select_active_kong_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B88092 | select_active_kong | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 15 |
| $B880A2 | select_other_kong_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B880A6 | select_this_kong | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 18 | all 2 |
| $B880AB | select_other_kong | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 20 |
| $B880BC | show_after_lift | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 9 | 3 of 5: 49-50 52 |
| $B880D2 | event_updraft | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 31 | all 14 |
| $B8811E | event_freeze | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 9 |
| $B8815F | event_freeze_air | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 32 | all 13 |
| $B881B4 | empty_hands | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 2 |
| $B881BB | partner_off_shoulders | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 18 | 1 of 2: 153 |
| $B881E9 | event_caught | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 24 | all 15 |
| $B88228 | event_released | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 12 |
| $B88269 | event_won | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 64 | all 26 |
| $B8830E | won_on_ground | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 7 |
| $B88340 | event_bonus_won | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 20 | all 11 |
| $B88379 | event_bonus_lost | player_event.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 24 of 36 | 7 of 23: 1220-1222 1225-1228 |
| $B883D5 | lose_life_music | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 5: 1211 |
| $B8842B | event_team_up | player_event.c | player | PASS | R1 | 1 | 1 | 0 | 0 | 42 of 43 | 0 of 9 |
| $B8848E | event_on_shoulders | player_event.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 26 of 34 | 4 of 14: 156-159 |
| $B884EC | event_put_down | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 18 | all 10 |
| $B8851B | no_team_now | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8852B | event_catch_thrown | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 30 | all 10 |
| $B8857E | event_roll_hit | player_event.c | player | PASS | R1 | 2 | 2 | 4 | 0 | 23 of 23 | 0 of 11 |
| $B885B8 | event_honey_wall | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 8 |
| $B885D5 | event_stun | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 8 |
| $B885F5 | event_stun_thrown | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 11 |
| $B88623 | event_honey_floor | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 8 |
| $B88646 | honey_floor_animation | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8865B | event_hook | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 27 | all 14 |
| $B8869E | event_rope_up | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 12 |
| $B886CD | rope_place | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 2 |
| $B886E0 | rope_camera | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B886F3 | event_rope_across | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 9 |
| $B8871B | event_stop | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 8 |
| $B8874D | event_nothing | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B88755 | event_pushed_up | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 68 | all 19 |
| $B887D2 | event_bounce | player_event.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 39 of 70 | 5 of 21: 480-484 |
| $B88864 | event_goal | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 67 | all 30 |
| $B88911 | event_take_thrown | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 37 | all 7 |
| $B88929 | event_stomp | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 44 | all 18 |
| $B8899C | event_hit_by_boss | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 54 | all 26 |
| $B88A27 | throw_off | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 12 |
| $B88A4C | event_thrown_lost | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 16 |
| $B88A92 | event_lose_21 | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 51 | all 33 |
| $B88B15 | event_no_animals | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 111 | all 50 |
| $B88C33 | silence_animal | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $B88C50 | state_ignores_hits | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 12 | 1 of 2: 43 |
| $B88C65 | remove_animal_extra | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 9 |
| $B88C9D | event_die | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 121 of 196 | all 2 |
| $B88CA3 | event_hit | player_event.c | player | PASS | R1 | 2 | 2 | 8 | 0 | 121 of 194 | 11 of 59: 1000-1001 1018-1026 |
| $B88DF7 | hurt_jump | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 6 |
| $B88EB8 | drop_carried_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B88EBC | drop_carried | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 38 | 1 of 10: 168 |
| $B88F14 | animal_cry | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 5 |
| $B88F39 | hit_while_riding | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 58 of 175 | 55 of 57: 892-909 911-919 921-936 938-948 950 |
| $B890BC | sink_deadly_ground | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 16 | all 8 |
| $B890E1 | lose_animal | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 45 | all 13 |
| $B89171 | voice_song | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $B89182 | voice_sound_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B89186 | voice_sound | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 8 | 1 of 2: 136 |
| $B89197 | event_swap_water | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 41 | all 20 |
| $B89201 | swap_speeds | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | all 5 |
| $B89220 | event_swap_land | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 102 | all 37 |
| $B89319 | event_enter_barrel | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 12 |
| $B8934A | event_barrel_fires | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 13 |
| $B89385 | event_call | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 9 |
| $B8938A | event_call_far | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B8939C | end_palette_effect | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B893AA | event_mount | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 43 of 44 | all 13 |
| $B893DB | mount_up_far | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B893DF | mount_up | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 25 of 25 | all 19 |
| $B8949A | start_squawks | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 17 | all 9 |
| $B894C2 | event_dismount | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 76 | all 26 |
| $B8957C | nothing_957c | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 2 |
| $B8958F | mount_takes_place | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 39 | all 16 |
| $B895E5 | swap_mount_palette | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | all 7 |
| $B89609 | swap_mount_place | player_event.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 43 | all 13 |
| $B89670 | run_kong2 | player_state.c | player | PASS | R1 | 1686 | 1254 | 1385 | 0 | 33 of 33 | 0 of 1 |
| $B8967D | run_kong1 | player_state.c | player | PASS | R1 | 1684 | 1270 | 1569 | 0 | 32 of 32 | 0 of 1 |
| $B898B5 | swim_with_gravity | player_state.c | player | PASS | R1 | 4 | 4 | 6 | 0 | 44 of 51 | 0 of 2 |
| $B898C2 | swim | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 46 | 4 of 21: 887-889 902 |
| $B89928 | drift | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 88 |
| $B89933 | move_unwatched | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 2: 84 |
| $B8994C | move | player_state.c | player | PASS | R1 | 6 | 6 | 11 | 0 | 12 of 12 | 0 of 2 |
| $B8994F | move_without_gravity | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 77 |
| $B89957 | move_on_ground | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 74 |
| $B89960 | end_of_move | player_state.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 5 of 5 | 0 of 2 |
| $B89963 | check_death_and_show | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 68 |
| $B89966 | show | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | 1 of 2: 65 |
| $B8996E | finish_active | player_state.c | player | PASS | R1 | 16 | 16 | 28 | 0 | 7 of 7 | 0 of 6 |
| $B89975 | finish_with_body | player_state.c | player | PASS | R1 | 87 | 72 | 143 | 0 | 4 of 4 | 0 of 5 |
| $B89979 | finish_kong | player_state.c | player | WEAK | R1 | 17 | 16 | 32 | 0 | 3 of 3 | 0 of 1 |
| $B8997E | finish_either | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 40 |
| $B89987 | curve_constant | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 46 of 51 | 1 of 12: 59 |
| $B899ED | state_walk | player_state.c | player | PASS | R1 | 26 | 24 | 42 | 0 | 13 of 13 | 0 of 8 |
| $B899FF | state_fall | player_state.c | player | PASS | R1 | 16 | 14 | 28 | 0 | 15 of 15 | 0 of 9 |
| $B89A17 | state_roll | player_state.c | player | PASS | R1 | 16 | 16 | 30 | 0 | 27 of 27 | 0 of 14 |
| $B89A4A | press_roll_down | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 12 | 1 of 5: 122 |
| $B89A62 | state_roll_again | player_state.c | player | PASS | R1 | 4 | 4 | 9 | 0 | 28 of 28 | 0 of 1 |
| $B89A64 | state_04 | player_state.c | player | PASS | R1 | 5 | 5 | 6 | 0 | 12 of 12 | 0 of 2 |
| $B89A73 | state_dying | player_state.c | player | PASS | R1 | 21 | 19 | 33 | 0 | 13 of 13 | 0 of 2 |
| $B89A83 | state_jump | player_state.c | player | PASS | R1 | 31 | 26 | 45 | 0 | 16 of 16 | 0 of 1 |
| $B89A86 | state_duck | player_state.c | player | PASS | R1 | 8 | 8 | 13 | 0 | 11 of 11 | 0 of 2 |
| $B89A92 | state_fly_free | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 2 |
| $B89AA2 | state_ride_walk | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 29 | all 14 |
| $B89AE0 | rambi_horn | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 14 | 3 of 5: 974-975 977 |
| $B89B02 | state_ride_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 20 | 1 of 9: 1015 |
| $B89B27 | state_ride_jump | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 23 | 1 of 2: 1043 |
| $B89B30 | ceiling_level_b2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 12 | 3 of 6: 1022-1023 1025 |
| $B89B49 | ceiling_for_animals | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 35 | 6 of 10: 1032-1033 1036-1038 1040 |
| $B89B9C | state_carry | player_state.c | player | PASS | R1 | 5 | 5 | 10 | 0 | 24 of 27 | 0 of 8 |
| $B89BB4 | after_carrying | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 18 | 1 of 7: 234 |
| $B89BD3 | state_carry_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 24 | all 1 |
| $B89BE4 | state_carry_jump | player_state.c | player | PASS | R1 | 6 | 6 | 10 | 0 | 22 of 25 | 0 of 1 |
| $B89BE7 | state_0f | player_state.c | player | PASS | R1 | 1 | 1 | 2 | 0 | 12 of 12 | 0 of 2 |
| $B89BF6 | state_squawks | player_state.c | player | PASS | R1 | 5 | 5 | 12 | 0 | 47 of 51 | 5 of 16: 1182-1186 |
| $B89C3C | fly_squawks | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 8: 1160 |
| $B89C4C | move_squawks | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 8: 1149 |
| $B89C61 | squawks_ceiling | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 2: 1116 |
| $B89C70 | squawks_keeps_off | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 42 | 4 of 16: 1134-1136 1138 |
| $B89CCD | hit_by_deadly_ground | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 14 | 6 of 8: 1088-1092 1094 |
| $B89CED | slow_wings | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 6: 1104 |
| $B89D07 | fast_wings | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 5 |
| $B89D1A | state_balloon_lift | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 29 | all 17 |
| $B89D54 | lift_top | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 5 |
| $B89D69 | state_barrel_shot | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 74 of 88 | 13 of 41: 1261-1263 1267-1271 1280-1283 1298 |
| $B89E38 | keep_partner_on_shoulders | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 5 | 1 of 2: 1238 |
| $B89E44 | barrel_curve | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 2 |
| $B89E57 | move_shot | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 2: 1234 |
| $B89E64 | state_absent | player_state.c | player | PASS | R1 | 365 | 278 | 562 | 0 | 6 of 6 | 0 of 2 |
| $B89E6B | state_slope_fall | player_state.c | player | PASS | R1 | 1 | 1 | 2 | 0 | 12 of 12 | 0 of 2 |
| $B89E7A | state_stomp_bounce | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 17 | all 11 |
| $B89E98 | state_bounce | player_state.c | player | PASS | R1 | 1 | 1 | 2 | 0 | 38 of 40 | 0 of 6 |
| $B89EB9 | state_team_walk | player_state.c | player | PASS | R1 | 5 | 5 | 8 | 0 | 14 of 14 | 0 of 2 |
| $B89ECE | state_on_shoulders | player_state.c | player | PASS | R1 | 10 | 10 | 14 | 0 | 6 of 6 | 0 of 2 |
| $B89ED8 | state_roll_hit | player_state.c | player | PASS | R1 | 2 | 2 | 2 | 0 | 28 of 28 | 0 of 1 |
| $B89EDB | state_team_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | all 1 |
| $B89EF3 | state_team_jump | player_state.c | player | PASS | R1 | 2 | 2 | 3 | 0 | 16 of 16 | 0 of 1 |
| $B89EF6 | state_team_bounce | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 22 | all 2 |
| $B89F09 | state_walk_in | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 43 |
| $B89F30 | walk_to_place | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 7 |
| $B89F4F | place_reached | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 6 |
| $B89FD4 | state_walk_in_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B89FEA | state_thrown | player_state.c | player | PASS | R1 | 3 | 3 | 7 | 0 | 37 of 37 | 0 of 19 |
| $B8A049 | thrown_stays_in_picture | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | 1 of 8: 283 |
| $B8A06B | thrown_below_picture | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 287 |
| $B8A07C | state_20 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 161 |
| $B8A085 | state_thrown_landed | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 32 | all 12 |
| $B8A0D5 | active_one_is_here | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 22 | all 4 |
| $B8A101 | thrown_comes_back | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 29 | all 10 |
| $B8A131 | climb_to_shoulders | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 19 | 1 of 6: 532 |
| $B8A14E | come_up_shoulders | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 7: 523 |
| $B8A164 | state_follow | player_state.c | player | PASS | R1 | 16 | 14 | 26 | 0 | 8 of 8 | 0 of 8 |
| $B8A174 | state_team_throw | player_state.c | player | PASS | R1 | 2 | 2 | 4 | 0 | 13 of 13 | 0 of 2 |
| $B8A186 | touch_ground_here | player.c | player | PASS | R1 | 1 | 1 | 2 | 0 | 14 of 14 | 0 of 9 |
| $B8A19E | state_hurt | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 2: 590 |
| $B8A1B0 | state_hurt_run | player_state.c | player | PASS | R1 | 11 | 11 | 17 | 0 | 35 of 35 | 0 of 13 |
| $B8A203 | count_when_stuck | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 6: 600 |
| $B8A21F | state_takeover_wait | player_state.c | player | PASS | R1 | 8 | 8 | 7 | 0 | 15 of 15 | 0 of 9 |
| $B8A23E | state_takeover | player_state.c | player | PASS | R1 | 1 | 1 | 2 | 0 | 81 of 86 | 0 of 36 |
| $B8A312 | state_run_away | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $B8A32D | state_catch_up | player_state.c | player | PASS | R1 | 3 | 3 | 6 | 0 | 17 of 17 | 0 of 8 |
| $B8A352 | state_follow_sidestep | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 38 of 42 | 1 of 16: 511 |
| $B8A3B3 | state_thrown_steer | player_state.c | player | PASS | R1 | 2 | 2 | 5 | 0 | 88 of 101 | 2 of 36: 394-395 |
| $B8A4B1 | near_the_active_one | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 22 | 1 of 4: 357 |
| $B8A4DC | state_thrower_waits | player_state.c | player | PASS | R1 | 4 | 3 | 5 | 0 | 14 of 14 | 0 of 2 |
| $B8A4F1 | state_2d | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 402 |
| $B8A4F4 | state_2e | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 45 of 45 | 1 of 20: 431 |
| $B8A55B | state_held_by | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 524 |
| $B8A56C | state_fly_to_other | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 2 |
| $B8A57C | start_flying_to_other | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 6 |
| $B8A592 | fly_to_other | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 43 of 43 | all 8 |
| $B8A5F0 | faster | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 2 |
| $B8A5FE | step_to_place | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 26 | all 10 |
| $B8A62D | state_stick_to_active | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 10 | all 2 |
| $B8A63F | state_32 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 22 | all 11 |
| $B8A66E | state_walk_out | player_state.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 20 of 21 | 0 of 8 |
| $B8A691 | start_leaving_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8A699 | start_leaving | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 6: 558 |
| $B8A6A9 | go_dark | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 5: 549 |
| $B8A6B7 | state_leaving | player_state.c | player | PASS | R1 | 2 | 2 | 3 | 0 | 9 of 9 | 0 of 2 |
| $B8A6BD | state_rope_up | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 43 | 3 of 13: 1535-1536 1541 |
| $B8A719 | rope_camera_side | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 11 | all 1 |
| $B8A733 | state_rope_turn | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 13 | all 2 |
| $B8A746 | state_rope_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 56 | all 18 |
| $B8A7C3 | jump_off_rope | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 8 |
| $B8A7E1 | drop_off_rope | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 7 |
| $B8A7F4 | step_back_16 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 10 | all 2 |
| $B8A807 | state_rope_across | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 42 | all 19 |
| $B8A860 | state_rope_drop | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 11 | all 2 |
| $B8A86C | state_got_off | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 11 |
| $B8A88C | state_shake_and_leave | player_state.c | player | PASS | R1 | 24 | 19 | 28 | 0 | 18 of 18 | 1 of 7: 1795 |
| $B8A8A8 | state_3c | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 20 | all 7 |
| $B8A8CC | state_swim | player_state.c | player | PASS | R1 | 30 | 26 | 49 | 0 | 12 of 12 | 0 of 2 |
| $B8A8DA | state_tag_arc | player_state.c | player | PASS | R1 | 4 | 4 | 6 | 0 | 74 of 74 | 0 of 26 |
| $B8A96F | divide_by_32 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B8A984 | set_state_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B8A98A | free_partner_far | player.c | player | PASS | R1 | 1 | 1 | 1 | 0 | 2 of 2 | 0 of 1 |
| $B8A98E | free_partner | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 46 | 4 of 19: 583-585 601 |
| $B8AA00 | start_tag_arc | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 27 | 1 of 13: 575 |
| $B8AA3E | state_3f | player_state.c | player | PASS | R1 | 1 | 1 | 0 | 0 | 13 of 13 | 0 of 2 |
| $B8AA50 | state_climb_shoulders | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | 1 of 8: 444 |
| $B8AA77 | state_honey_wall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 2 |
| $B8AA8C | honey_camera | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 6 |
| $B8AAA2 | state_honey_jump | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 25 | all 12 |
| $B8AAD5 | state_honey_floor | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 2: 1699 |
| $B8AAE5 | state_squawks_land | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 24 | all 11 |
| $B8AB11 | state_hook | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 51 | all 25 |
| $B8AB78 | state_to_target | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 51 | all 19 |
| $B8ABE6 | state_cheer | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 12 | all 2 |
| $B8ABF6 | state_48 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 12 | all 2 |
| $B8AC06 | state_swap_land_1 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 13 | all 2 |
| $B8AC19 | state_swap_land_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8AC28 | state_swap_jump_1 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 32 | all 14 |
| $B8AC69 | state_swap_done_1 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 40 | all 17 |
| $B8ACC1 | state_swap_jump_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 28 | all 14 |
| $B8AD02 | state_swap_done_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 11 | all 2 |
| $B8AD0F | state_ride_thrown | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 17 | all 8 |
| $B8AD2A | state_enguarde | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 47 | 3 of 12: 927-928 936 |
| $B8AD92 | state_enguarde_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 17 | all 5 |
| $B8ADAF | state_enguarde_dash | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 29 | all 12 |
| $B8ADE8 | enguarde_sword | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B8ADF0 | state_ride_act | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 19 | 1 of 7: 1004 |
| $B8AE11 | state_stopped | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 9 | all 2 |
| $B8AE18 | state_pushed_up | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 27 | all 11 |
| $B8AE51 | state_ride_act_air | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 13 | all 2 |
| $B8AE63 | state_shot_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | 1 of 11: 193 |
| $B8AE83 | state_hit_fall | player_state.c | player | PASS | R1 | 5 | 5 | 8 | 0 | 19 of 19 | 0 of 11 |
| $B8AEA4 | state_stunned | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 11 | all 2 |
| $B8AEB0 | state_caught | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 12 | all 2 |
| $B8AEC0 | state_70 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 28 | 2 of 7: 1906 1908 |
| $B8AEE9 | state_frozen_air | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 61 | all 27 |
| $B8AF63 | freeze_shake | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 4 |
| $B8AF85 | struggle | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 7 |
| $B8AFBC | state_cheer_come | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 19 | all 12 |
| $B8AFE2 | state_cheer_run | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 17 | all 10 |
| $B8B008 | state_ride_jump_60 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 33 | all 7 |
| $B8B022 | state_rattly_charge | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 12 | all 2 |
| $B8B031 | state_launch_62 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 18 | all 9 |
| $B8B051 | state_frozen | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 31 | all 13 |
| $B8B08F | state_won_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 21 | all 8 |
| $B8B0B1 | state_won_walk | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 30 | all 9 |
| $B8B0E6 | state_won_done | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 9 | all 2 |
| $B8B0EC | state_released | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 14 | all 9 |
| $B8B101 | state_released_bounce | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 38 of 42 | all 2 |
| $B8B107 | keep_beside_carrier | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 12 |
| $B8B137 | state_updraft | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 34 | all 16 |
| $B8B178 | state_lose_6a | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8B187 | state_lose_6b | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 9 | all 2 |
| $B8B199 | state_enguarde_beached | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 26 | all 5 |
| $B8B1CE | state_rope_drop_wait | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 16 | all 6 |
| $B8B1E5 | state_rope_jump | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 24 | 1 of 9: 1617 |
| $B8B211 | state_wait_start | player_state.c | player | PASS | R1 | 201 | 159 | 262 | 0 | 27 of 30 | 2 of 5: 707-708 |
| $B8B219 | blink_while_waiting | player_state.c | player | PASS | R1 | 42 | 33 | 45 | 0 | 24 of 24 | 0 of 11 |
| $B8B25B | state_71 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 5 | all 2 |
| $B8B262 | state_thrown_off | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 11 | all 9 |
| $B8B27B | state_73 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 2 |
| $B8B282 | state_74 | player_state.c | player | PASS | R1 | 3 | 3 | 5 | 0 | 14 of 14 | 0 of 2 |
| $B8B28D | state_75 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | 1 of 2: 1917 |
| $B8B2A1 | state_put_down | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 35 of 39 | all 16 |
| $B8B2FE | state_swap_water_1 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 10 | all 2 |
| $B8B307 | state_swap_water_2 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 6 | all 2 |
| $B8B310 | swap_in_water | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 40 | all 19 |
| $B8B378 | state_79 | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 12 | all 1 |
| $B8B388 | state_honey_floor_carry | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 12 | all 2 |
| $B8B398 | state_finale_fall | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 41 | all 18 |
| $B8B3EC | give_prize_far | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8B3F0 | give_prize | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 49 | all 11 |
| $B8B467 | state_7c | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 22 | all 12 |
| $B8B488 | state_caught_wait_start | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 31 of 42 | all 8 |
| $B8B4A4 | state_put_down_wait | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $B8B4AE | state_wait_start_caught | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 38 of 44 | 5 of 8: 727-730 732 |
| $B8B4CF | hook_size | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 7 |
| $B8B4F7 | past_hook | player_state.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 7 |
| $B8B516 | note_camera_ground | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 5: 434 |
| $B8B530 | hold_animation | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 2: 438 |
| $B8B53A | die_below_picture | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 52 of 57 | 7 of 18: 410 416-420 426 |
| $B8B5C3 | check_places | player.c | player | PASS | R1 | 4 | 4 | 8 | 0 | 48 of 64 | 0 of 9 |
| $B8B5DA | check_water | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 36 | 1 of 8: 306 |
| $B8B615 | hurt_by_water | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | 6 of 8: 288-292 294 |
| $B8B644 | new_hook | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 11 | 1 of 5: 317 |
| $B8B65A | on_honey_floor | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 4: 325 |
| $B8B671 | at_honey_wall | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 24 | 3 of 6: 332-333 335 |
| $B8B6A3 | water_zone_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8B6A7 | water_zone | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 8: 258 |
| $B8B6C7 | set_swim_gravity | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 5: 267 |
| $B8B6DC | start_swimming_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8B6E0 | start_swimming | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 22 | 4 of 8: 275-277 279 |
| $B8B714 | look_for_rope | player.c | player | PASS | R1 | 2 | 2 | 6 | 0 | 29 of 55 | 13 of 25: 380-382 384-386 390-396 |
| $B8B793 | hands_full | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 192 |
| $B8B7A0 | find_rope_end | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 11 |
| $B8B7C9 | approach_trail_x | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 24 | 1 of 7: 476 |
| $B8B7F0 | keep_carried_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8B7F4 | keep_carried | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 26 | 1 of 10: 187 |
| $B8B831 | go_absent_current | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B8B833 | go_absent | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 7: 512 |
| $B8B83F | go_absent_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8B843 | fly_to_saved_place | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 6: 501 |
| $B8B863 | homing_speed | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 41 | 3 of 10: 488 491-492 |
| $B8B8AB | roll_over_edge | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 22 | 1 of 7: 244 |
| $B8B8DA | walk_off_edge | player.c | player | PASS | R1 | 2 | 2 | 4 | 0 | 81 of 91 | 0 of 14 |
| $B8B95B | fall_off | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 35 of 35 | 1 of 2: 213 |
| $B8B960 | start_falling | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 33 | 2 of 8: 206 208 |
| $B8B9B4 | fall_off_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8B9B8 | start_falling_far | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8B9C7 | read_pad | player.c | player | PASS | R1 | 53 | 43 | 71 | 0 | 85 of 87 | 0 of 27 |
| $B8BAA8 | remember_run_button | player.c | player | PASS | R1 | 10 | 10 | 16 | 0 | 20 of 20 | 0 of 7 |
| $B8BACF | action_up | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BAD6 | action_down | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BADD | action_left | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BAE4 | action_right | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BAEB | action_a | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BAF2 | action_b | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BAF9 | action_x | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB00 | action_y | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB07 | action_l | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB0E | action_r | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB15 | action_start | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB1C | action_select | player.c | player | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8BB23 | action_no_left_right | player.c | player | WEAK | R1 | 10 | 10 | 14 | 0 | 4 of 4 | 0 of 1 |
| $B8BB2A | action_no_up_down | player.c | player | WEAK | R1 | 10 | 10 | 11 | 0 | 4 of 4 | 0 of 1 |
| $B8BB31 | action_no_b | player.c | player | WEAK | R1 | 10 | 9 | 13 | 0 | 4 of 4 | 0 of 1 |
| $B8BB38 | action_no_y | player.c | player | PASS | R1 | 10 | 10 | 12 | 0 | 4 of 4 | 0 of 1 |
| $B8C01F | no_action | pmove_action.c | player2 | WEAK | R1 | 1 | 1 | 2 | 0 | 1 of 1 | 0 of 1 |
| $B8C020 | no_action_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8C023 | fly_free_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B8C02F | free_speed | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 11 | all 2 |
| $B8C048 | no_action_up_riding | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8C049 | parrot_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B8C052 | lift_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B8C060 | climb_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 14 | all 2 |
| $B8C07F | climb_up_two | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 2 |
| $B8C09E | no_action_up_rope | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B8C09F | parrot_lands_slowly | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8C0B2 | climb_up_1c | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 15 | all 1 |
| $B8C0B5 | enguarde_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B8C0BD | updraft_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C0C7 | duck | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | all 8 |
| $B8C10E | rope_below | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 26 | all 8 |
| $B8C13E | stay_ducked | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 2 |
| $B8C144 | fly_free_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B8C14C | parrot_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 2 |
| $B8C153 | lift_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C15D | climb_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 2 |
| $B8C178 | climb_down_two | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 2 |
| $B8C193 | no_action_down_rope | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B8C194 | swim_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B8C19F | parrot_lands_fast | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 2 |
| $B8C1B2 | climb_down_1c | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B8C1B5 | enguarde_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 2 |
| $B8C1BD | updraft_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C1C7 | walk_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B8C1D6 | speed_of_snake | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 13 | all 5 |
| $B8C1F0 | walk_speed | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 26 | all 5 |
| $B8C220 | no_action_left_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8C221 | turn_roll_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 18 | all 1 |
| $B8C246 | fly_free_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B8C259 | steer_shot_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B8C268 | lift_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B8C281 | leave_rope_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 66 | all 1 |
| $B8C301 | action_rope_turn_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8C305 | rope_turn_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 2 |
| $B8C32A | hang_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B8C349 | swim_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 1 |
| $B8C368 | honey_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 1 |
| $B8C37E | enguarde_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B8C386 | updraft_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B8C394 | face_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C39E | brake_thrown_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $B8C3AA | brake_dash_left | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B8C3B6 | walk_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B8C3C1 | no_action_right_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8C3C2 | turn_roll_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 1 |
| $B8C3E7 | fly_free_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B8C3F6 | steer_shot_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B8C401 | lift_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 8 | all 1 |
| $B8C412 | leave_rope_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 66 | all 1 |
| $B8C491 | rope_turn_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 2 |
| $B8C4B6 | hang_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B8C4D1 | swim_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 1 |
| $B8C4EC | honey_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | all 1 |
| $B8C502 | enguarde_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B8C50A | updraft_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C514 | face_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B8C51E | brake_thrown_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B8C52B | brake_dash_right | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B8C537 | get_off | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 26 | all 5 |
| $B8C559 | ask_to_swap | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 1 |
| $B8C55F | jump | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 51 of 65 | all 8 |
| $B8C59B | begin_jump | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 37 | all 15 |
| $B8C5FA | remember_jump | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $B8C60A | flap | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 24 | all 9 |
| $B8C642 | flap_speed | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $B8C65A | leap_off_rope | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 44 | all 1 |
| $B8C6A4 | no_action_b_ropes | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B8C6A5 | jump_off_level_rope | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 36 | all 8 |
| $B8C705 | jump_out | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 41 | all 8 |
| $B8C76F | swim_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 32 | all 8 |
| $B8C7C0 | stroke_kind | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 2 |
| $B8C7D9 | jump_off_honey | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 26 | all 7 |
| $B8C81B | away_speed | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 2 |
| $B8C82C | away_held | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $B8C83D | team_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 35 | all 10 |
| $B8C87C | cannot_team_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 10 | 1 of 2: 429 |
| $B8C890 | ride_charge | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 65 of 92 | all 26 |
| $B8C90D | web | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 38 | all 14 |
| $B8C96A | aim_web | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 23 | all 2 |
| $B8C99A | count_webs | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 23 | all 10 |
| $B8C9C8 | pick_up_or_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 28 | all 10 |
| $B8CA07 | start_roll_animation | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 2: 640 |
| $B8CA16 | spin | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 40 | all 11 |
| $B8CA68 | roll_again | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | all 5 |
| $B8CA87 | ride_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 75 | all 6 |
| $B8CB05 | strike_riding | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 7 |
| $B8CB35 | parrot_shoots | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 7 |
| $B8CB64 | run_only | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8CB68 | team_throw | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | all 2 |
| $B8CB80 | run_on_rope | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $B8CB8C | pick_up | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 56 of 56 | all 21 |
| $B8CC14 | run_with_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 5 |
| $B8CC32 | begin_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 27 | all 12 |
| $B8CC70 | run_carrying | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8CC74 | enguarde_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 6 |
| $B8CC87 | ready_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 57 | all 1 |
| $B8CC93 | stab_swimming | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 6 |
| $B8CCBE | web_l | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 48 | all 1 |
| $B8CCC7 | web_r | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 42 of 48 | all 1 |
| $B8CCDD | ask_for_pause | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 5 |
| $B8CD07 | fly_free_end | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 11 | all 5 |
| $B8CD21 | ready_start | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 56 | all 1 |
| $B8CD6F | swap_on_land | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | all 2 |
| $B8CD97 | no_room_beside | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 40 | all 12 |
| $B8CDE8 | change_places_in_water | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 14 | all 1 |
| $B8CE09 | stop_walking | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B8CE0E | no_action_no_x_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8CE0F | fly_free_no_x | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 2 |
| $B8CE14 | lift_no_x | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B8CE19 | no_action_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8CE1C | end_duck | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 10 | all 2 |
| $B8CE34 | fly_free_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 2 |
| $B8CE39 | parrot_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B8CE42 | lift_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B8CE47 | climb_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B8CE4C | swim_no_down | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $B8CE57 | parrot_lands | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $B8CE68 | swim_no_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B8CE6D | end_high_jump | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 2 |
| $B8CE73 | no_action_no_b | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8CE78 | rising_gravity | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 15 | 1 of 2: 112 |
| $B8CE95 | falling_gravity_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8CE99 | falling_gravity | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 2: 116 |
| $B8CEB6 | normal_fall_max_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8CEBA | normal_fall_max | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 22 | 1 of 2: 124 |
| $B8CEE7 | fast_fall_max | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 2 |
| $B8CF14 | no_action_no_b_roll | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B8CF15 | walk_without_y | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 2 |
| $B8CF23 | let_go_of_thing | pmove_action.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 5 |
| $B8CF4B | turn_to_goal_speed | pmove.c | player2 | PASS | R1 | 2 | 2 | 3 | 0 | 10 of 10 | 0 of 5 |
| $B8CF5E | end_of_rise | pmove.c | player2 | WEAK | R1 | 2 | 2 | 4 | 0 | 5 of 5 | 0 of 2 |
| $B8CF68 | apply_gravity | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 6: 105 |
| $B8CF7F | move_free_far | pmove.c | player2 | PASS | R1 | 268 | 215 | 345 | 0 | 2 of 2 | 0 of 1 |
| $B8CF83 | move_free | pmove.c | player2 | PASS | R1 | 53 | 49 | 74 | 0 | 26 of 26 | 0 of 2 |
| $B8CFD4 | approach_vy_far | pmove.c | player2 | PASS | R1 | 124 | 94 | 138 | 0 | 2 of 2 | 0 of 1 |
| $B8CFD8 | approach_vy | pmove.c | player2 | PASS | R1 | 30 | 21 | 23 | 0 | 31 of 31 | 0 of 2 |
| $B8D010 | approach_vx_far | pmove.c | player2 | PASS | R1 | 129 | 110 | 159 | 0 | 2 of 2 | 0 of 1 |
| $B8D014 | approach_vx | pmove.c | player2 | PASS | R1 | 19 | 15 | 23 | 0 | 35 of 35 | 0 of 6 |
| $B8D199 | count_down_protection | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 6: 488 |
| $B8D1B5 | blink | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | 1 of 8: 500 |
| $B8D1E4 | pause_objects_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8D1E8 | pause_objects | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 504 |
| $B8D1F0 | end_pause_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8D1F4 | end_pause | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | 1 of 2: 509 |
| $B8D1FB | protect_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B8D1FF | protect | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 6: 520 |
| $B8D20F | protect_and_blink | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 6: 530 |
| $B8D225 | stay_in_picture | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | 1 of 7: 151 |
| $B8D246 | slope_speed_no_ice_far | pmove.c | player2 | PASS | R1 | 16 | 15 | 31 | 0 | 2 of 2 | 0 of 1 |
| $B8D24A | slope_speed | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 56 of 56 | 1 of 2: 423 |
| $B8D25A | slope_speed_no_ice | pmove.c | player2 | PASS | R1 | 1 | 1 | 2 | 0 | 50 of 50 | 0 of 2 |
| $B8D2C1 | speed_within | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 9 | 1 of 5: 394 |
| $B8D362 | on_upright_rope | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 7 | 1 of 2: 460 |
| $B8D36D | on_level_rope | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $B8D378 | ropes_here_and_ahead | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 48 | all 10 |
| $B8D3E2 | find_rope | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 43 of 73 | 9 of 15: 444-445 448 450-455 |
| $B8D47C | ground_y_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8D480 | ground_y | pmove.c | player2 | PASS | R1 | 16 | 13 | 21 | 0 | 11 of 11 | 0 of 2 |
| $B8D484 | y_of_height | pmove.c | player2 | WEAK | R1 | 3 | 3 | 6 | 0 | 10 of 10 | 0 of 2 |
| $B8D497 | ground_y_beside | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B8D4AE | throw_carried | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 108 of 112 | 16 of 29: 580-582 591-592 595-601 603-605 607 |
| $B8D5AF | throw_ground | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 5: 558 |
| $B8D5C2 | step_back | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 4 of 9: 203-205 207 |
| $B8D5E0 | move_and_collide_far | pmove.c | player2 | PASS | R1 | 167 | 131 | 204 | 0 | 4 of 4 | 0 of 1 |
| $B8D5E6 | move_and_collide | pmove.c | player2 | PASS | R1 | 36 | 28 | 45 | 0 | 246 of 246 | 0 of 15 |
| $B8D7FE | move_x_only | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 1 |
| $B8D817 | move_y_only | pmove.c | player2 | PASS | R1 | 8 | 8 | 9 | 0 | 14 of 14 | 0 of 1 |
| $B8D830 | move_x_with_platform | pmove.c | player2 | PASS | R1 | 8 | 8 | 14 | 0 | 55 of 69 | 4 of 14: 188-191 |
| $B8D8BA | request_far | pmove.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | 0 of 1 |
| $B8D8BE | request | pmove.c | player2 | PASS | R1 | 3 | 3 | 10 | 0 | 10 of 10 | 0 of 6 |
| $B8D8D1 | new_trail_far | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B8D8D5 | new_trail | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 71 of 71 | 1 of 2: 60 |
| $B8D8D7 | new_trail_to | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 70 of 70 | 1 of 23: 56 |
| $B8D96B | trail_step | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 22 | 1 of 9: 28 |
| $B8D99E | step_on_trail | pmove_trail.c | player2 | PASS | R1 | 2 | 2 | 4 | 0 | 85 of 85 | 0 of 19 |
| $B8DA65 | trail_look_back | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 5: 82 |
| $B8DA84 | trail_animation | pmove_trail.c | player2 | PASS | R1 | 2 | 2 | 4 | 0 | 5 of 5 | 4 of 14: 161-164 |
| $B8DA94 | trail_turn | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 20 | 1 of 5: 120 |
| $B8DB58 | follow_kind | pmove_trail.c | player2 | NODATA | R1 | 0 | 0 | 0 | 0 | 161 of 231 | 9 of 16: 135-142 146 |
| $B8DDB1 | trail_sidestep | pmove_trail.c | player2 | WEAK | R1 | 2 | 2 | 4 | 0 | 70 of 93 | 0 of 17 |

### Bank $B9

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $B9D000 | begin_other_kong_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 9 |
| $B9D03A | begin_barrel_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 75 of 75 | all 5 |
| $B9D04B | begin_ridden_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 28 | all 10 |
| $B9D07B | begin_animal_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 75 of 75 | all 2 |
| $B9D08C | begin_ride_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 80 of 80 | all 2 |
| $B9D09B | begin_new_animation | anim.c | anim | PASS | R1 | 2 | 2 | 3 | 0 | 13 of 13 | 0 of 8 |
| $B9D0B0 | change_kong_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 75 of 75 | all 4 |
| $B9D0B8 | begin_kong_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 71 of 71 | all 6 |
| $B9D0C6 | begin_animation | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 65 of 65 | 2 of 14: 241 244 |
| $B9D0F3 | animate_keeping_state | anim.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 6: 226 |
| $B9D100 | animate | anim.c | anim | PASS | R1 | 1275 | 975 | 924 | 0 | 52 of 52 | 0 of 12 |
| $B9D5F3 | kanim_not_last_fight | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 7 | all 1 |
| $B9D600 | kanim_no_bonus_won | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9D618 | kanim_world_flag_40 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 1 |
| $B9D625 | kanim_on_foot | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9D62F | kanim_is_diddy | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9D639 | kanim_active_wants_to_stand | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 8 | all 1 |
| $B9D658 | kanim_holds_y_long | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 16 | all 1 |
| $B9D674 | kanim_touches_ground | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9D67F | kanim_lift_is_still | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9D6A5 | kanim_in_the_air | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9D6B0 | kanim_falls | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9D6BA | kanim_goes_on | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B9D6D1 | kanim_block_0C_even | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9D6DF | kanim_faster_than_200 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B9D6F2 | kanim_faster_than_C0 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 11 | all 1 |
| $B9D705 | kanim_stand | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 42 | all 1 |
| $B9D853 | kanim_fall_if_active | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9D85D | kanim_won_last_fight | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9D86B | kanim_take_new_4 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B9D888 | kanim_set_42 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9D88E | kanim_clear_42 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9D891 | kanim_stop | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9D896 | kanim_put_away | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9D8AA | kanim_picked_up | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 1 |
| $B9D8BC | kanim_throw_partner | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 61 of 65 | all 1 |
| $B9D965 | kanim_throw_thing | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 50 of 54 | all 1 |
| $B9D9E6 | kanim_cheer_stands | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9D9ED | kanim_cheer_walks | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9D9FD | kanim_end_song_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 12 | all 1 |
| $B9D9FF | kanim_end_song | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 10 | all 1 |
| $B9DA19 | kanim_start_running_off | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | all 1 |
| $B9DA30 | kanim_run_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | all 1 |
| $B9DA50 | kanim_leap_off | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9DA5B | kanim_nothing | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B9DA5C | kanim_lose_life_music | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9DA61 | kanim_go_dark_to_map | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9DA75 | kanim_freeze_all | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B9DA80 | kanim_nothing_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B9DA94 | kanim_hit_puff | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9DAA3 | kanim_ride_ends_too | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9DAAF | kanim_start_2C | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9DAB7 | kanim_climb_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | all 1 |
| $B9DAE0 | kanim_leave_hanging | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 21 | all 1 |
| $B9DB11 | kanim_hang | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9DB19 | kanim_climb_on | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 1 |
| $B9DB45 | kanim_climb | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 14 | all 1 |
| $B9DB64 | kanim_swim_again | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DB6C | kanim_swim | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 1 |
| $B9DB88 | kanim_slow_down | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 1 |
| $B9DB9B | kanim_ride_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 45 | all 1 |
| $B9DBB0 | kanim_hurry_near_ground | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9DBC5 | kanim_stop_at_once | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9DBC8 | kanim_rattly_jumps | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 1 |
| $B9DBF4 | kanim_ride_hop | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9DBF9 | kanim_ride_stands | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DC01 | kanim_look_where_it_goes | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 1 |
| $B9DC10 | kanim_shot_begins | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9DC17 | kanim_shoot_again | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B9DC36 | kanim_shoot_2A | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B9DC40 | kanim_shoot_28 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B9DC4A | kanim_shoot_2C | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B9DC68 | kanim_dust_when_fast | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B9DC7D | kanim_ride_speed_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 45 | all 1 |
| $B9DC92 | kanim_nothing_3 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B9DC93 | kanim_nothing_4 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 1 |
| $B9DC94 | kanim_drop | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 2 | all 1 |
| $B9DC98 | kanim_take_new_6 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B9DCB5 | kanim_carrying_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 1 |
| $B9DCCA | kanim_carrying_run_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B9DCE2 | kanim_normal_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DCE8 | kanim_partner_starts_27 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DCF0 | kanim_carry_in_front | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9DCF7 | kanim_carry_behind | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9DCFE | kanim_team_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 44 of 48 | all 1 |
| $B9DD1A | kanim_carry_in_front_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DD21 | kanim_hurt_leap | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9DD2B | kanim_land_puff | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 5 | all 1 |
| $B9DD3A | kanim_end_air_roll | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 16 | all 1 |
| $B9DD61 | kanim_rope_turn_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B9DD7C | kanim_rope_to_state_37 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9DD8E | kanim_rope_to_state_35 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B9DD9C | kanim_leave_hanging_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 11 | all 1 |
| $B9DDB7 | kanim_leave_hanging_across | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9DDC9 | kanim_hang_across | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B9DDE8 | kanim_go_across | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 19 | all 1 |
| $B9DE17 | kanim_climb_on_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 21 | all 1 |
| $B9DE43 | kanim_end_roll | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 25 of 25 | all 1 |
| $B9DE7C | kanim_end_roll_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 22 | all 1 |
| $B9DEAE | kanim_roll_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 1 |
| $B9DEBE | kanim_stop_at_once_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9DEC1 | kanim_hurry_when_falling | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B9DECC | kanim_hurry_to_ground | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 1 |
| $B9DEE7 | kanim_start_0D | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9DEEF | kanim_land | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 39 | all 1 |
| $B9DF51 | kanim_jump | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 38 | all 1 |
| $B9DFB2 | jump_speed_far | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9DFB6 | kanim_jump_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 1 |
| $B9DFCF | go_on_or_fall_far | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9DFD3 | kanim_go_on_or_fall | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 35 of 56 | all 1 |
| $B9DFE1 | kanim_landed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 30 of 51 | all 1 |
| $B9DFE5 | kanim_go_on_as_it_moves | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 50 | all 1 |
| $B9E013 | kanim_turn_round_active | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 7 | all 1 |
| $B9E019 | kanim_turn_round | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B9E021 | kanim_turn_if_needed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 35 | all 1 |
| $B9E06C | kanim_turn_if_needed_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 34 of 36 | all 1 |
| $B9E06F | kanim_turn_quickly | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9E07A | kanim_leave_running | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 1 |
| $B9E0A8 | kanim_leave_standing | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 12 | all 1 |
| $B9E0E0 | kanim_stop_walking | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 50 | all 1 |
| $B9E0F3 | rough_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $B9E101 | kanim_walk_to_run | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9E128 | movement_kind | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 29 | all 8 |
| $B9E162 | kanim_partner_jumps_off | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 22 | all 1 |
| $B9E198 | kanim_fly_to_saved_place | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $B9E1B4 | speed_for | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 5 |
| $B9E1CF | kanim_step_and_fly | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 1 |
| $B9E1E2 | kanim_partner_jumps_up | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 19 | all 1 |
| $B9E20F | kanim_protect_0C | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9E219 | kanim_strike_box | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E221 | kanim_fall_on | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 10 | all 5 |
| $B9E237 | kanim_dust | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E23F | kanim_gather_strength | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 50 | all 1 |
| $B9E252 | kanim_charge_when_let_go | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 1 |
| $B9E2B6 | kanim_fish_swims | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B9E2D0 | kanim_stroke_speed | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 18 | all 1 |
| $B9E2F5 | kanim_ride_stands_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E2FD | kanim_fish_strikes | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9E30A | kanim_shoot_again_2 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 6 |
| $B9E331 | kanim_diddy_mount_picture | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9E357 | kanim_protect_11 | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E35F | kanim_dash | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $B9E385 | kanim_rattly_gathers | anim_kong.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 74 | all 1 |
| $B9E3D9 | anim_listen_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 18 | all 1 |
| $B9E3DE | anim_listen_or_play_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 17 | all 1 |
| $B9E3E5 | anim_listen_only_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 14 | all 1 |
| $B9E402 | anim_talk_when_46_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 15 | all 1 |
| $B9E410 | anim_listen | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $B9E415 | anim_listen_or_play | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 1 |
| $B9E41C | anim_listen_only | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B9E439 | anim_talk_when_0E | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B9E44F | anim_turns_to_other | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 5 |
| $B9E511 | anim_remove | anim_things.c | anim | PASS | R1 | 1 | 1 | 2 | 0 | 2 of 2 | 0 of 1 |
| $B9E516 | anim_hum | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B9E51E | anim_strike | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9E535 | anim_next_state | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9E53E | anim_next_step | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9E544 | anim_next_state_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9E575 | anim_nothing | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | all 1 |
| $B9E594 | anim_steps | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 10 | all 1 |
| $B9E5AB | anim_noise_turn_170 | anim_things.c | anim | WEAK | R1 | 2 | 2 | 2 | 0 | 16 of 16 | 0 of 5 |
| $B9E5BF | anim_turn_165 | anim_things.c | anim | PASS | R1 | 4 | 4 | 6 | 0 | 11 of 11 | 0 of 1 |
| $B9E5C5 | anim_splash | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 7 |
| $B9E5DF | anim_noise_on_ground | anim_things.c | anim | PASS | R1 | 1 | 1 | 3 | 0 | 6 of 6 | 0 of 1 |
| $B9E5EE | anim_4E_is_0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9E5F4 | anim_brakes_or_turns | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 15 | all 1 |
| $B9E601 | anim_brakes | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 1 |
| $B9E614 | anim_run_off | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 6 |
| $B9E62E | anim_hop_380 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9E634 | anim_running_dust | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 30 | all 1 |
| $B9E679 | anim_quarter_speed | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 1 |
| $B9E686 | anim_speed_1_5 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9E692 | anim_turn_161 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B9E698 | anim_turn_173 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 11 | all 1 |
| $B9E6B1 | anim_faces_kong | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 1 |
| $B9E6C0 | anim_turn_1A0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B9E6C6 | anim_things_stand_still | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9E6D2 | anim_turn_1A4 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 11 | all 1 |
| $B9E6D8 | anim_jump_at_160 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 7 | all 1 |
| $B9E6E7 | anim_turn_178 | anim_things.c | anim | PASS | R1 | 1 | 1 | 2 | 0 | 11 of 11 | 0 of 1 |
| $B9E6ED | anim_wants_to_turn | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $B9E6F4 | anim_fish_stops | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9E6FB | anim_wait_for_swimming | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9E705 | anim_fish_swims_again | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9E720 | anim_sink_sideways | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9E72F | anim_goes_forward | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9E73B | anim_visible_bit0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E73F | anim_jump_at_kong | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 31 | all 7 |
| $B9E781 | anim_faces_kong_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9E7D9 | anim_stand_still | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E7DE | anim_turn_1AA | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 11 | all 1 |
| $B9E7E4 | anim_leap_forward | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9E7F2 | anim_turn_beside | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9E80C | anim_slow_down | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9E816 | anim_jump_at_step_0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9E825 | anim_start_hop | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 27 | all 1 |
| $B9E860 | anim_hop_ends | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 15 | all 6 |
| $B9E87E | anim_turn_early_198 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 49 of 49 | all 1 |
| $B9E887 | anim_turn_2DC | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9E8E3 | anim_turn_early_19C | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 47 of 49 | all 1 |
| $B9E8EC | anim_no_falling | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9E8F1 | anim_stop_y | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9E8F4 | anim_y_speed_3 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9E8FD | anim_y_speed_4 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9E902 | anim_wants_down | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B9E909 | anim_wants_up | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 5 |
| $B9E913 | anim_dive_or_drip | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 6 |
| $B9E937 | anim_back_off | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 6 |
| $B9E950 | anim_hop_380_step | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9E96E | anim_count_balloon | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9E972 | anim_turn_16A | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 11 | all 1 |
| $B9E978 | anim_stroke | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 30 | all 1 |
| $B9E9B0 | anim_rounds_4B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9E9BD | anim_no_rounds_1D | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9E9CB | anim_turn_1EF | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 1 |
| $B9E9D1 | anim_throw_hook | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9E9E1 | anim_jump_when_hook_is_back | anim_things.c | anim | WEAK | R1 | 1 | 1 | 1 | 0 | 7 of 7 | 0 of 1 |
| $B9E9EF | anim_rounds_10 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9E9FA | anim_rounds_11 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9EA07 | anim_spin_up | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $B9EA1A | anim_spin_down | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 5 |
| $B9EA29 | anim_has_frame_routine | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EA2F | anim_clear_52 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EA32 | anim_then_18C | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9EA38 | anim_then_18D | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EA3E | anim_make_thrown_thing | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $B9EA4E | anim_throw_it | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9EA9E | anim_run_up | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9EAAF | anim_run_down | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 8 | all 1 |
| $B9EABE | anim_turn_2D1 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 16 | all 5 |
| $B9EAD0 | anim_jump_when_odd | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9EADD | anim_jump_when_even | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $B9EAEA | anim_hop_goes_on | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $B9EAFC | anim_jump_with_44 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9EB08 | anim_is_pressed_switch | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9EB0F | anim_make_from_4E | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 7 |
| $B9EB24 | anim_asks_stun | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EB6C | anim_next_time | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 11 |
| $B9EBA4 | anim_close | anim_things.c | anim | PASS | R1 | 11 | 7 | 12 | 0 | 23 of 23 | 0 of 8 |
| $B9EC30 | anim_4E_is_not_0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EC36 | anim_second_walks | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 23 | all 6 |
| $B9EC4A | anim_second_listens | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | all 1 |
| $B9ECED | anim_tell_owner_when_0E | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $B9ECF5 | anim_tell_owner | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 1 |
| $B9ED0A | anim_turn_2DE | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 5 |
| $B9ED20 | anim_roll_with_speed | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 43 | all 1 |
| $B9ED6F | anim_state_is_1 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9ED78 | anim_fly_off | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9ED8D | anim_animal_147 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9ED95 | anim_hop_300 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9EDA2 | anim_fly_off_slowly | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 13 | all 1 |
| $B9EDB9 | anim_fly_off_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $B9EDCE | anim_to_front | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EDD4 | anim_picture_changes | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9EDDB | anim_firework_ends | anim_things.c | anim | PASS | R1 | 1 | 1 | 1 | 0 | 8 of 8 | 0 of 1 |
| $B9EDEC | anim_wait_then_2A8 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 6 | all 1 |
| $B9EDF9 | anim_state_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EDFF | anim_wait_in_2A6 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $B9EE0B | anim_wait_then_2A9 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $B9EE18 | anim_state_3 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EE1E | anim_wait_in_2A7 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 5 | all 1 |
| $B9EE2A | anim_turn_2CF | anim_things.c | anim | PASS | R1 | 22 | 18 | 24 | 0 | 9 of 9 | 0 of 1 |
| $B9EE40 | anim_turned_2CE | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 1 |
| $B9EE4B | anim_kong_voice | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 8 | all 1 |
| $B9EE5F | anim_make_companion | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 27 | all 9 |
| $B9EE99 | anim_state_2b | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EE9F | anim_make_48 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EEA7 | anim_make_content | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 16 | all 5 |
| $B9EECB | anim_world_flag_80 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9EEDB | anim_no_world_flag_80 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EEE2 | anim_state_3b | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EEE8 | anim_remove_2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 3 | all 1 |
| $B9EEEB | anim_make_1C | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EEF3 | anim_remove_3 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EEF8 | anim_start_14B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EF00 | anim_cool_water | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $B9EF12 | anim_make_DE | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $B9EF1A | anim_start_1B7 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 3 | all 1 |
| $B9EF22 | anim_stop_x | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EF25 | anim_asks_hit_by_boss | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 3 | all 1 |
| $B9EF2D | anim_to_B68CC2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EF32 | anim_to_B68CE1 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF37 | anim_to_B68CB7 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF3C | anim_to_B69D96 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF41 | anim_next_state_3 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF44 | anim_way_flag_4000 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9EF50 | anim_to_B69043 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF55 | anim_to_B6A838 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EF5A | anim_start_scene | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $B9EF77 | anim_to_B6A3F4 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF7C | anim_to_B6A40F | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF81 | anim_to_B6A41C | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF86 | anim_to_B6A421 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF8B | anim_to_B6A7E8 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF90 | anim_to_B6AD8B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF95 | anim_to_B6AD93 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF9A | anim_one_lower | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EF9D | anim_to_B6ACD8 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFA2 | anim_to_B6A3CE | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFA7 | anim_to_B6A8E0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFAC | anim_to_B6ABCB | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFB1 | anim_to_B69493 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFB6 | anim_to_B69499 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFBB | anim_to_B6A892 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFC0 | anim_to_B6AD0D | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFC5 | anim_to_B6AA9B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFCA | anim_to_B6AAA4 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFCF | anim_to_B6AA8B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EFD4 | anim_to_B6AA93 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9EFD9 | anim_to_B6AABE | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFDE | anim_to_B6AAAA | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFE3 | anim_to_B6AC99 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFE8 | anim_to_BA9751 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFED | anim_to_BA943A | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFF2 | anim_to_BA9450 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFF7 | anim_to_B6DD63 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9EFFC | anim_to_B6DBF6 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 2 | all 1 |
| $B9F001 | anim_to_B6DBBA | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9F006 | anim_to_B6DBD2 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9F00B | anim_to_B6DB36 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F010 | anim_to_B6DBE0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F015 | anim_to_B6DC2B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F01A | anim_to_B6DC3F | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F01F | anim_to_B6CA9E | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F024 | anim_to_B6CF91 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F029 | anim_to_B6CF96 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F02E | anim_to_B6CF9B | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F033 | anim_to_B6CFA0 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F038 | anim_to_B6CFA5 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F03D | anim_to_B6CFAA | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F042 | anim_to_B6CFCA | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F047 | anim_to_B6CFD1 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F04C | anim_to_B6CFD8 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F051 | anim_to_B6F753 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F056 | anim_to_B6F71A | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $B9F05B | anim_to_B6F725 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F060 | anim_to_B6F72F | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F065 | anim_to_B6F746 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F06A | anim_to_B6F904 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $B9F06F | anim_fight_is_won | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $B9F080 | anim_to_BAC256 | anim_things.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |

### Bank $BA

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $BA9000 | boss_things | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 6 |
| $BA9016 | boss_message_to_toucher | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 20 | all 1 |
| $BA9048 | wasp | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 86 of 207 | all 20 |
| $BA9274 | wasp_throw_volley | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 49 | all 1 |
| $BA92F2 | wasp_start_blinking_far | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BA92F6 | wasp_start_blinking | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 1 |
| $BA9324 | wasp_hunt | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 69 of 117 | all 1 |
| $BA943A | wasp_turn_over | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $BA9450 | wasp_looks_right | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $BA9480 | wasp_starts_to_turn_far | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BA9484 | wasp_starts_to_turn | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 30 | all 1 |
| $BA9502 | wasp_sting_is_hit | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 102 | all 1 |
| $BA960F | wasp_small_one_is_hit | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 48 | all 1 |
| $BA9697 | wasp_shake | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 1 |
| $BA9736 | wasp_make_more_pieces | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $BA9751 | wasp_pieces_gone | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $BA9762 | wasp_make_piece | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 1 |
| $BA9769 | wasp_make_first_piece | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 1 |
| $BA9796 | wasp_shield | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 1 |
| $BA9884 | shield_circles | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 1 |
| $BA993E | wasp_piece | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 44 | all 1 |
| $BA99B1 | wasp_sting | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 29 of 78 | all 1 |
| $BA9A9E | wasp_shot | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 44 | all 1 |
| $BA9B0E | boss_next_steps | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | all 2 |
| $BA9B16 | boss_next_step | anim_wasp.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | all 1 |
| $BA9B3D | ghost_bird | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 84 | all 17 |
| $BA9C0E | ghost_feather | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 10 |
| $BA9C64 | ghost_bird_is_hit | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 62 | all 1 |
| $BA9D02 | ghost_throws | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 145 | all 1 |
| $BA9E84 | ghost_put_at | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $BA9E91 | ghost_things_by_height | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 100 | all 1 |
| $BA9EEE | ghost_from_above | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 1 |
| $BA9F8C | ghost_make_feather | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $BAA1C6 | ghost_bird_body | anim_ghost.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 9 |
| $BAB078 | last_things | anim_small.c | anim | PASS | R1 | 9 | 8 | 11 | 0 | 4 of 4 | 0 of 4 |
| $BAB08E | last_quake | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 69 | all 1 |
| $BAB12C | last_flying_thing | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 4 | all 1 |
| $BAB13B | bubble_maker | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 31 | all 1 |
| $BAB18D | bubble | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 9 |
| $BAB1B9 | set_up_bonus_screen | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 137 | all 44 |
| $BAB31E | bonus_text_frame | scene_textframes.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 86 | all 23 |
| $BAB48B | make_bonus_letters | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 112 | all 1 |
| $BAB580 | make_roll_line | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 58 | all 1 |
| $BAB5F5 | begin_roll_line | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 1 |
| $BAB60F | clear_roll_line | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 1 |
| $BAB633 | set_up_staff_roll | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 63 | all 31 |
| $BAB6F6 | staff_roll_frame | scene_textframes.c | scene | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 182 | all 55 |
| $BAB8FD | go_to_unused_story | title_credits.c | title | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 5 |
| $BAC0D2 | last_drip | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 1 |
| $BAC133 | last_bouncer | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $BAC1C2 | last_bouncer_moves | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 1 |
| $BAC1D9 | last_lift | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 55 | all 1 |
| $BAC256 | last_lift_next | anim_small.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BAC303 | float_light | anim_small.c | anim | PASS | R1 | 1 | 1 | 2 | 0 | 34 of 34 | 0 of 1 |
| $BAC7C0 | clear_sprite_buffer_far | anim_text.c | anim | PASS | R1 | 793 | 616 | 1048 | 0 | 2 of 2 | 0 of 1 |
| $BAC7C4 | clear_sprite_buffer | anim_text.c | anim | PASS | R1 | 177 | 144 | 288 | 0 | 59 of 59 | 0 of 5 |
| $BAC949 | count_to_five | anim_text.c | anim | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |

### Bank $BB

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $BB807F | load_palette | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 22 | all 5 |
| $BB8089 | load_palette_from | loader.c | loader | PASS | R1 | 853 | 682 | 1112 | 0 | 17 of 17 | 0 of 9 |
| $BB80AC | load_registers_far | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BB80B0 | load_tiles_far | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BB80B4 | bonus_rooms | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 43 of 43 | 1 of 14: 48 |
| $BB8114 | this_bonus_is_done | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 9 | all 1 |
| $BB8116 | bonus_is_done | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 8 | all 1 |
| $BB8125 | set_this_bonus_done | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $BB8135 | this_coin_is_found | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 9 | all 1 |
| $BB8138 | coin_is_found | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 8 | all 1 |
| $BB8147 | set_this_coin_found | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $BB8158 | set_this_level_cleared | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 1 |
| $BB8169 | bit_of | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 5: 15 |
| $BB819F | count_completion | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 68 of 70 | 1 of 15: 75 |
| $BB824B | add_if_cleared | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 7 | 1 of 2: 52 |
| $BB825C | level_is_cleared | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 8 | all 1 |
| $BB826F | find_object_with_slot | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 5 of 9: 76 78-81 |
| $BB8282 | find_object_with_slots | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 5: 82 |
| $BB8297 | find_free_object | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 17 | 4 of 7: 15-17 19 |
| $BB82B8 | remove_object | loader_spawn.c | loader | PASS | R1 | 2 | 2 | 4 | 0 | 43 of 43 | 4 of 23: 127-130 |
| $BB82C3 | remove_object_with_slot | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $BB82D2 | clear_object | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 2 |
| $BB8318 | take_sprite_slot | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | 3 of 9: 30-31 33 |
| $BB8341 | take_sprite_slots_far | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BB8345 | take_sprite_slots | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 45 | 1 of 16: 58 |
| $BB83B4 | free_sprite_slot | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 99 |
| $BB83C5 | free_two_sprite_slots | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | all 7 |
| $BB83EF | spawn_unseen_by_index | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 43 of 44 | all 1 |
| $BB83F5 | spawn_unseen | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 40 of 41 | all 2 |
| $BB8412 | spawn_bare_by_index | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 40 | all 1 |
| $BB8418 | spawn_bare | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 37 | 1 of 2: 411 |
| $BB842C | spawn_by_index | loader_spawn.c | loader | PASS | R1 | 2 | 2 | 4 | 0 | 39 of 39 | 0 of 1 |
| $BB8432 | spawn | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 36 | all 2 |
| $BB8443 | spawn_large_by_index | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 39 of 40 | all 1 |
| $BB845D | run_more_script | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BB8462 | fill_in_by_index | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 30 of 30 | all 1 |
| $BB8474 | run_spawn_script | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | 1 of 2: 369 |
| $BB886D | make_inverted_palettes | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 6: 226 |
| $BB895A | copy_sprite_colors | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 4: 216 |
| $BB896A | set_grey_colors | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 217 |
| $BB8A61 | use_palette_number_far | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BB8A65 | use_palette_far | loader_spawn.c | loader | PASS | R1 | 433 | 341 | 682 | 0 | 2 of 2 | 0 of 1 |
| $BB8A69 | use_palette_number | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 104 of 104 | 1 of 2: 211 |
| $BB8A6F | use_palette | loader_spawn.c | loader | PASS | R1 | 92 | 77 | 154 | 0 | 101 of 101 | 4 of 14: 202-205 |
| $BB8AE4 | set_own_palette | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 8 |
| $BB8AF6 | queue_palette | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 59 of 59 | 4 of 13: 182 184 186-187 |
| $BB8B66 | colors_for_kong | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 63 | 4 of 12: 163-165 168 |
| $BB8BE9 | get_home_position | loader_spawn.c | loader | PASS | R1 | 2 | 2 | 3 | 0 | 17 of 17 | 0 of 6 |
| $BB8C02 | release_palette_far | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BB8C06 | release_palette | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 7: 234 |
| $BB8C19 | refresh_kong_palettes | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | all 2 |
| $BB8C2C | refresh_active_kong_palette | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 2 |
| $BB8C40 | change_palette_far | loader_spawn.c | loader | PASS | R1 | 1 | 1 | 2 | 0 | 2 of 2 | 0 of 1 |
| $BB8C44 | change_palette_number_far | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BB8C48 | change_palette_number | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 26 | all 2 |
| $BB8C50 | change_palette | loader_spawn.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | 1 of 8: 247 |
| $BB8C7F | load_registers | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 30 of 30 | 1 of 13: 43 |
| $BB8CB5 | load_tiles | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 85 of 85 | 1 of 27: 80 |
| $BB8D91 | unpack | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 56 of 56 | 1 of 52: 193 |
| $BB8D9E | unpack_to_buffer | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 58 of 58 | all 1 |
| $BB91AF | build_nibble_tables | loader.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 24 | 1 of 6: 93 |
| $BB91D9 | screen_off | loader.c | loader | PASS | R1 | 28 | 28 | 56 | 0 | 11 of 11 | 0 of 7 |
| $BB91F7 | reset_object_list_far | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BB91FB | reset_object_list | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 384 |
| $BB9210 | load_stage | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 119 of 132 | 1 of 52: 609 |
| $BB938B | go_to_checkpoint | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 22 | 1 of 10: 399 |
| $BB93C0 | find_smallest | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | 1 of 9: 413 |
| $BB93E7 | start_stage_music | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 50 of 60 | 2 of 14: 426 432 |
| $BB94B6 | load_layer_palette | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | 1 of 2: 100 |
| $BB95F2 | video_plain | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 2: 215 |
| $BB960B | video_7 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 7 |
| $BB9631 | video_3 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 2 |
| $BB9650 | video_2 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 2 |
| $BB966F | video_1 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 10 |
| $BB96BC | video_15 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 1 |
| $BB96D5 | video_16 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $BB96F8 | video_4 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $BB971B | video_5 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 203 |
| $BB973E | video_13 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 2 |
| $BB9761 | video_6 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 24 | all 2 |
| $BB9788 | video_0 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 17 | 1 of 2: 198 |
| $BB97B4 | video_12 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 2: 210 |
| $BB97DA | video_20 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 10 | 1 of 2: 218 |
| $BB97F9 | video_14 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 15 | all 9 |
| $BB9828 | video_10 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 25 of 30 | 1 of 16: 208 |
| $BB9874 | video_8 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 6 | all 2 |
| $BB9885 | video_19 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 9 |
| $BB98B4 | video_18 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 10: 216 |
| $BB98E2 | unpack_background_1 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $BB98E8 | hook_98E8 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 67 of 67 | all 8 |
| $BB9993 | video_11 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 6 | all 2 |
| $BB99A5 | unpack_background_1b | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 7 | all 1 |
| $BB99AB | hook_99AB | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 2 |
| $BB99DB | video_9 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 2: 207 |
| $BB99ED | unpack_background_4 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 1 |
| $BB99F3 | hook_99F3 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 22 of 22 | all 2 |
| $BB9A23 | draw_background | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 32 | all 16 |
| $BB9A93 | window_edge | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 7 |
| $BB9ACA | split_bg1_height | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 27 | 1 of 11: 68 |
| $BB9B18 | strips_bg1 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 37 | all 6 |
| $BB9B79 | surface_9 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 101 | all 11 |
| $BB9D1D | surface_10 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 73 of 73 | 1 of 2: 174 |
| $BB9E0F | strips_bg3 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 29 | all 8 |
| $BB9E59 | no_effect_7 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 2: 44 |
| $BB9E6A | no_effect | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 40 |
| $BB9E74 | no_effect_4 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $BB9E80 | water_14 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 128 | all 2 |
| $BBA00D | table_bg3 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 2: 98 |
| $BBA031 | waves_bg1_height | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 33 | 1 of 8: 110 |
| $BBA1FF | no_effect_24 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $BBA20B | strips_bg2 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 26 | all 2 |
| $BBA24F | waves_bg1_both | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 59 | all 13 |
| $BBA2E2 | window_and_rom_tables | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 42 | all 11 |
| $BBA416 | water_6 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 130 of 130 | 1 of 8: 270 |
| $BBA5A9 | no_effect_5 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 13 | 1 of 2: 43 |
| $BBA5C9 | colors | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | 1 of 2: 224 |
| $BBA5D0 | colors_with_fade | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 6 | all 2 |
| $BBA5DA | colors_4 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | all 1 |
| $BBA5E1 | prepare_stage_fade | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 55 | all 9 |
| $BBA605 | prepare_fade | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 39 | all 14 |
| $BBA662 | color_strips | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 37 | 1 of 10: 187 |
| $BBA726 | water_with_window | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 142 of 142 | 1 of 24: 298 |
| $BBA8DD | ordinary | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 3 | 1 of 2: 33 |
| $BBA8E3 | water_25 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 2: 344 |
| $BBA8F3 | water_26 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 70 | all 13 |
| $BBA9D2 | water_18 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 2 |
| $BBA9E0 | water_19 | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 8: 342 |
| $BBA9F7 | deep_water | loader_effects.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 155 of 155 | 1 of 18: 318 |
| $BBABE2 | set_water_level | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 43 | 8 of 18: 288-290 294-297 303 |
| $BBACE2 | set_scroll_limits_6 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $BBACEE | set_scroll_limits_5 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 1 |
| $BBACFA | set_scroll_limits_5b | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | all 1 |
| $BBAD06 | bring_in_kongs_scene_1 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 1 |
| $BBAD19 | bring_in_kongs_scene_2 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 1 |
| $BBAD34 | bring_in_kongs | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 33 | all 8 |
| $BBAD98 | start_stage_scene | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 27 | all 9 |
| $BBADDC | set_up_kongs | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 71 | all 26 |
| $BBAE92 | face_left_if_asked | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | all 5 |
| $BBAEB0 | go_to_start | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 2 |
| $BBAEBD | choose_kong_palette | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 31 | all 8 |
| $BBAF0C | read_this_stage | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 100 of 100 | all 1 |
| $BBAF0F | read_stage | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 99 of 99 | 4 of 53: 50-52 94 |
| $BBB0B9 | measure_level | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 37 of 37 | 1 of 9: 109 |
| $BBB0FB | unpack_stage_layout | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 88 of 88 | 1 of 2: 363 |
| $BBB104 | unpack_layout | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 85 of 85 | 1 of 29: 361 |
| $BBB1E3 | unpack_blocks | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 32 of 41 | 2 of 9: 375 378 |
| $BBB2D1 | multiply16_far | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 1 |
| $BBB2D5 | multiply16 | loader_stage.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 52 of 52 | 1 of 10: 319 |
| $BBB34D | sort_placements | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 72 of 76 | 1 of 21: 229 |
| $BBB5C4 | place_near_camera | loader_place.c | loader | PASS | R1 | 5557 | 3875 | 2251 | 0 | 54 of 54 | 0 of 14 |
| $BBB847 | make_bare_thing | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 51 of 56 | all 1 |
| $BBB8BD | make_large_thing | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 50 of 55 | all 1 |
| $BBB8CC | make_thing | loader_place.c | loader | PASS | R1 | 6 | 6 | 11 | 0 | 48 of 53 | 0 of 10 |
| $BBBB14 | in_view | loader_place.c | loader | WEAK | R1 | 1530 | 1138 | 1314 | 0 | 22 of 22 | 0 of 6 |
| $BBBB44 | leave_place | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 8 |
| $BBBB69 | is_far_far | loader_place.c | loader | PASS | R1 | 14 | 14 | 25 | 0 | 2 of 2 | 0 of 1 |
| $BBBB6D | is_far | loader_place.c | loader | PASS | R1 | 14 | 14 | 17 | 0 | 8 of 8 | 0 of 5 |
| $BBBB7B | is_far_with_place_far | loader_place.c | loader | PASS | R1 | 37 | 27 | 43 | 0 | 2 of 2 | 0 of 1 |
| $BBBB7F | is_far_with_place | loader_place.c | loader | PASS | R1 | 10 | 10 | 11 | 0 | 8 of 8 | 0 of 2 |
| $BBBB8D | remove_if_far | loader_place.c | loader | PASS | R1 | 82 | 68 | 101 | 0 | 6 of 6 | 0 of 5 |
| $BBBB99 | leave_if_far | loader_place.c | loader | PASS | R1 | 621 | 472 | 803 | 0 | 100 of 103 | 0 of 20 |
| $BBBC59 | run_stand_in | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 23 | all 9 |
| $BBBC8D | end_group | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 46 | all 1 |
| $BBBCA3 | watch_group | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 103 | all 5 |
| $BBBD6B | beaten | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 9 |
| $BBBD8E | keep_marks | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 2 |
| $BBBDA1 | bring_back_marks | loader_place.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 2: 497 |
| $BBBDC4 | leave_by_pause | level_leave.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 22 | all 12 |
| $BBBE01 | level_is_left | level_leave.c | level | PASS | R1 | 8 | 8 | 22 | 0 | 13 of 16 | 3 of 27: 145-146 168 |
| $BBBEA0 | after_game_over | level_leave.c | level | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 12 |
| $BBBED7 | choose_next_player | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 13 | all 6 |
| $BBC007 | take_over_bananas | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 7 | all 5 |
| $BBC059 | choose_mount | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 12 | all 6 |
| $BBC07E | open_ways | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 7 |
| $BBC0A4 | forget_new_ways | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $BBC0DD | add_new_way | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | all 6 |
| $BBC0E9 | put_new_way | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 19 | all 8 |
| $BBC116 | check_exit | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 16 | all 5 |
| $BBC140 | go_on_with_scene | loader_scene.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 19 | 1 of 4: 141 |
| $BBC16B | start_scene | loader_scene.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | all 2 |
| $BBC174 | run_scene_step | loader_scene.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | all 1 |
| $BBC53A | save_file_is_good | loader_progress.c | loader | PASS | R1 | 4 | 4 | 7 | 0 | 18 of 29 | 2 of 8: 200-201 |
| $BBC585 | make_checksums | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 9 |
| $BBC5AB | save_game | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 10 |
| $BBC5CC | write_save_file | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 17 | all 6 |
| $BBC5F4 | write_save_buffer | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 139 | all 20 |
| $BBC736 | read_save_buffer | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 126 | all 18 |
| $BBC85B | swap_players | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 7 |
| $BBC86F | keep_player | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 5 |
| $BBC8B7 | bring_back_player | loader_progress.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 33 | all 5 |

### Bank $BC

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $BCFA78 | clear_kong_boxes | loader_box.c | loader | PASS | R1 | 5557 | 3808 | 2614 | 0 | 12 of 12 | 0 of 6 |
| $BCFA9A | set_kong_second_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 14 |
| $BCFAEA | set_kong_box | loader_box.c | loader | PASS | R1 | 15 | 14 | 21 | 0 | 30 of 30 | 2 of 11: 98-99 |
| $BCFB2C | set_other_kong_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | all 9 |
| $BCFB58 | set_box | loader_box.c | loader | PASS | R1 | 327 | 255 | 453 | 0 | 8 of 8 | 0 of 6 |
| $BCFB69 | set_numbered_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | all 6 |
| $BCFB7A | set_second_box | loader_box.c | loader | PASS | R1 | 8 | 6 | 10 | 0 | 8 of 8 | 0 of 2 |
| $BCFB8B | add_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 32 | all 6 |
| $BCFCA5 | touches_both_kongs | loader_box.c | loader | PASS | R1 | 5 | 4 | 7 | 0 | 68 of 69 | 0 of 7 |
| $BCFCB5 | touches_kongs | loader_box.c | loader | PASS | R1 | 53 | 40 | 81 | 0 | 68 of 69 | 0 of 7 |
| $BCFCC5 | touches_active_or_animal | loader_box.c | loader | PASS | R1 | 14 | 12 | 26 | 0 | 61 of 62 | 4 of 16: 190 192 194-195 |
| $BCFD61 | touches_kong | loader_box.c | loader | WEAK | R1 | 14 | 14 | 23 | 0 | 57 of 65 | 0 of 13 |
| $BCFE0A | touches_object | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 90 of 90 | all 41 |
| $BCFEC0 | found_whole_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 29 | all 2 |
| $BCFEC8 | found_first_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 28 of 29 | all 2 |
| $BCFED8 | own_whole_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 2 |
| $BCFEE0 | own_first_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 16 of 16 | all 2 |
| $BCFF1D | find_object_in_box | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 44 of 44 | all 6 |
| $BCFF38 | find_object_in_region | loader_box.c | loader | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 33 | all 10 |

### Bank $BE

| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |
|---|---|---|---|---|---|---|---|---|---|---|---|
| $BEB800 | run_enemy_type | enemy.c | enemy | PASS | R1 | 56 | 49 | 76 | 0 | 4 of 4 | 0 of 6 |
| $BEB850 | coin | enemy_prizes.c | enemy | PASS | R1 | 5 | 5 | 5 | 0 | 1 of 1 | 10 of 20: 134 136-144 |
| $BEBA99 | letter | enemy_prizes.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 13 |
| $BEBCB2 | flight | enemy_prizes.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 46 | all 17 |
| $BEBD5C | queue_upload | enemy_prizes.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 23 | all 12 |
| $BEBD8E | strike_first_far | enemy_contact.c | enemy | PASS | R1 | 16 | 16 | 30 | 0 | 2 of 2 | 0 of 1 |
| $BEBD92 | strike_first | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 21 of 21 | 0 of 17 |
| $BEBDC1 | touches_this_object | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 30 | all 22 |
| $BEBE06 | flash | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 5 | 1 of 2: 33 |
| $BEBE14 | struck_by_far | enemy_contact.c | enemy | PASS | R1 | 212 | 164 | 231 | 0 | 2 of 2 | 0 of 1 |
| $BEBE18 | struck_by | enemy_contact.c | enemy | PASS | R1 | 48 | 40 | 45 | 0 | 26 of 26 | 0 of 18 |
| $BEBE4D | kong_can | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 20 | 1 of 4: 140 |
| $BEBE6D | touched_at_all | enemy_contact.c | enemy | PASS | R1 | 50 | 38 | 69 | 0 | 5 of 5 | 6 of 12: 148-149 155-158 |
| $BEBE8B | contact_plain | enemy_contact.c | enemy | PASS | R1 | 211 | 173 | 282 | 0 | 7 of 7 | 0 of 1 |
| $BEBE8E | contact | enemy_contact.c | enemy | PASS | R1 | 38 | 36 | 54 | 0 | 6 of 6 | 0 of 7 |
| $BEBF63 | rule_swarm | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 84 of 218 | all 25 |
| $BEC014 | rule_throws_from_above | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 84 of 140 | all 2 |
| $BEC01E | rule_throws | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 84 of 136 | all 2 |
| $BEC02A | rule_plain | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 150 of 201 | all 8 |
| $BEC085 | rule_roll | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 156 of 245 | all 14 |
| $BEC141 | from_above | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 23 | all 7 |
| $BEC169 | rule_jump | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 191 of 260 | 1 of 4: 541 |
| $BEC1D6 | rule_3 | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 123 of 193 | all 7 |
| $BEC21D | rule_4_set3 | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 124 of 199 | all 2 |
| $BEC267 | rule_4 | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 124 of 199 | all 2 |
| $BEC2B1 | kong_looks_here | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 4 |
| $BEC2C0 | rule_animal_strike | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 154 of 347 | all 12 |
| $BEC359 | rule_animal_jump | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 154 of 286 | all 21 |
| $BEC410 | rule_always | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 45 of 81 | all 2 |
| $BEC452 | hurt_kong | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 84 of 124 | all 2 |
| $BEC4BA | ask_hurt | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 6 |
| $BEC4D6 | animal_only_told | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 15 | 3 of 6: 174-175 177 |
| $BEC5A4 | contact_effect | enemy_contact.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 8 of 8 | 1 of 5: 42 |
| $BEC5BC | fly_to_counter | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 24 of 28 | all 9 |
| $BEC5FA | fly_on | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 18 | all 8 |
| $BEC63E | lives_arrive | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 7 | all 2 |
| $BEC64C | add_flying_lives | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 16 | all 2 |
| $BEC659 | add_lives | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 6: 62 |
| $BEC66F | lose_life | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 11 | all 6 |
| $BEC678 | take_life | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 2 |
| $BEC689 | show_bananas | enemy_counters.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 2 |
| $BEC695 | draw_counters | enemy_counters.c | enemy | PASS | R1 | 1675 | 1242 | 1429 | 0 | 24 of 24 | 0 of 13 |
| $BEC6D6 | draw_race_place | enemy_counters.c | enemy | PASS | R1 | 433 | 335 | 703 | 0 | 40 of 40 | 0 of 7 |
| $BEC702 | draw_timer | enemy_counters.c | enemy | PASS | R1 | 433 | 329 | 423 | 0 | 9 of 9 | 0 of 5 |
| $BEC719 | draw_lives | enemy_counters.c | enemy | PASS | R1 | 433 | 326 | 664 | 0 | 113 of 113 | 6 of 27: 193-198 |
| $BEC7B9 | draw_lives_number | enemy_counters.c | enemy | PASS | R1 | 12 | 11 | 21 | 0 | 50 of 50 | 0 of 9 |
| $BEC7FB | draw_lives_picture | enemy_counters.c | enemy | PASS | R1 | 12 | 10 | 16 | 0 | 13 of 13 | 0 of 9 |
| $BEC81F | draw_digit | enemy_counters.c | enemy | PASS | R1 | 13 | 13 | 16 | 0 | 22 of 22 | 0 of 9 |
| $BEC84B | draw_bananas | enemy_counters.c | enemy | PASS | R1 | 433 | 343 | 674 | 0 | 95 of 95 | 0 of 23 |
| $BEC8F8 | draw_letters | enemy_counters.c | enemy | WEAK | R1 | 433 | 341 | 459 | 0 | 35 of 35 | 10 of 14: 254-263 |
| $BEC93A | draw_coins | enemy_counters.c | enemy | PASS | R1 | 433 | 338 | 439 | 0 | 45 of 45 | 0 of 8 |
| $BEC96A | make_large | enemy_counters.c | enemy | PASS | R1 | 8 | 8 | 16 | 0 | 16 of 16 | 0 of 2 |
| $BEC995 | put_left_or_right | enemy_counters.c | enemy | PASS | R1 | 41 | 34 | 68 | 0 | 16 of 16 | 0 of 2 |
| $BEC9C0 | bubbles | enemy_counters.c | enemy | PASS | R1 | 759 | 578 | 692 | 0 | 8 of 8 | 0 of 5 |
| $BEC9D4 | move_bubbles | enemy_counters.c | enemy | PASS | R1 | 181 | 137 | 276 | 0 | 10 of 10 | 0 of 6 |
| $BEC9E7 | move_bubble | enemy_counters.c | enemy | PASS | R1 | 352 | 264 | 373 | 0 | 81 of 81 | 0 of 8 |
| $BECAAA | signed_byte | enemy_counters.c | enemy | WEAK | R1 | 34 | 30 | 60 | 0 | 6 of 6 | 0 of 2 |
| $BECAB7 | new_bubble | enemy_counters.c | enemy | PASS | R1 | 44 | 38 | 78 | 0 | 52 of 52 | 0 of 19 |
| $BECB1F | set_bubble | enemy_counters.c | enemy | PASS | R1 | 3 | 3 | 6 | 0 | 12 of 12 | 0 of 6 |
| $BECB48 | draw_bubbles | enemy_counters.c | enemy | PASS | R1 | 181 | 141 | 286 | 0 | 46 of 46 | 0 of 14 |
| $BECBA0 | holder_or_barrier | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 9 |
| $BECDE2 | switch_barrel | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 28 |
| $BECE8D | spark | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 17 |
| $BECEE5 | place_spark | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 26 | all 10 |
| $BECF73 | car | enemy_car.c | enemy | PASS | R1 | 2 | 2 | 3 | 0 | 9 of 15 | 6 of 14: 799-800 802-805 |
| $BED2CA | wheel_noise | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 3 of 57 | all 22 |
| $BED425 | lose_place | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 18 | all 7 |
| $BED44C | rammed | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 195 | all 31 |
| $BED6A9 | read_opponent_script | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 41 of 86 | all 25 |
| $BED956 | tilt_car | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 66 of 72 | 7 of 22: 342-343 347-350 362 |
| $BED9FD | seat_riders | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 36 of 36 | 10 of 17: 383-386 389-391 393-394 399 |
| $BEDC2B | steer_by_pad | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 8 |
| $BEDC64 | car_physics_jump | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 39 | all 10 |
| $BEDCA5 | car_physics | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 19 of 24 | all 7 |
| $BEDCC3 | car_gravity | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 6 |
| $BEDCD8 | car_speed | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 64 of 150 | all 32 |
| $BEDE09 | roll_car | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 71 of 79 | all 34 |
| $BEDF8A | make_sparks | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 49 of 86 | all 21 |
| $BEE010 | new_spark | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $BEE024 | read_track | enemy_car.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 43 | all 14 |
| $BEE07E | hunting_ghost | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 10 | all 51 |
| $BEE2D9 | timer | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 27 | all 49 |
| $BEE47F | driver | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 42 |
| $BEE680 | animate_only | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | all 6 |
| $BEE691 | leave_prize | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 35 | all 16 |
| $BEE6EB | race | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 5 | all 33 |
| $BEE8BD | lights_or_sign | enemy_race.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 9 | all 5 |
| $BEEA7F | humming_enemy | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 20 |
| $BEEA8D | humming_enemy_once | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 1 |
| $BEEB4E | racer | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 1 | all 36 |
| $BEEC57 | apply_list | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 28 | all 10 |
| $BEEC82 | swarm | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 8 | all 17 |
| $BEEE09 | free_swarm_tiles | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 18 of 22 | all 8 |
| $BEEE38 | mark | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 33 of 84 | all 17 |
| $BEEF1F | row_maker | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 47 | all 19 |
| $BEEF81 | secret_watcher | enemy_things.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | all 28 |
| $BEF039 | run_movement | enemy_move.c | enemy | PASS | R1 | 258 | 212 | 357 | 0 | 14 of 14 | 0 of 1 |
| $BEF03D | move_by_program | enemy_move.c | enemy | PASS | R1 | 68 | 58 | 85 | 0 | 12 of 12 | 0 of 6 |
| $BEF0A7 | program_nothing | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 1 of 1 | 1 of 2: 72 |
| $BEF0A8 | move_both | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 2: 41 |
| $BEF0AB | move_x | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 2: 39 |
| $BEF0C7 | move_y | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 2: 40 |
| $BEF0E3 | program_fall | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 6: 83 |
| $BEF0EC | program_patrol_x | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 7: 126 |
| $BEF101 | start_x | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 2: 93 |
| $BEF10D | patrol_x | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | 1 of 4: 113 |
| $BEF143 | program_patrol_y | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 7: 135 |
| $BEF158 | start_y | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 7 of 7 | 1 of 2: 94 |
| $BEF164 | patrol_y | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | 1 of 2: 114 |
| $BEF19A | program_patrol_both | enemy_move.c | enemy | PASS | R1 | 2 | 2 | 4 | 0 | 12 of 12 | 0 of 8 |
| $BEF1B2 | start_both | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 11 | 1 of 2: 95 |
| $BEF1CC | program_wave | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 6: 153 |
| $BEF1E0 | path_start | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 94 of 139 | all 8 |
| $BEF1EE | path_run | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 105 of 150 | all 8 |
| $BEF361 | share_of_speed | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 54 of 54 | all 14 |
| $BEF3C3 | program_circle | enemy_move.c | enemy | PASS | R1 | 1 | 1 | 0 | 0 | 2 of 2 | 4 of 10: 331-334 |
| $BEF3E6 | program_pendulum | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | 6 of 16: 346-350 360 |
| $BEF449 | put_on_circle | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 23 of 23 | 1 of 12: 322 |
| $BEF4A5 | program_wait | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 4: 369 |
| $BEF4AE | wait_line | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 30 | 4 of 7: 384-386 389 |
| $BEF4E8 | program_wait_near | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 27 of 33 | 5 of 13: 406-409 411 |
| $BEF52D | program_fly | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 17 of 17 | 1 of 2: 449 |
| $BEF536 | program_up_and_back | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 2 | all 15 |
| $BEF567 | program_aside_and_back | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 2 of 2 | all 19 |
| $BEF5A4 | program_float | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 11 of 14 | all 2 |
| $BEF5AD | program_fall_for | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 11 | all 2 |
| $BEF5B1 | program_fly_for | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 5 of 9 | 3 of 6: 507-508 510 |
| $BEF5C3 | program_fall_and_hop | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 20 of 32 | 6 of 8: 519-523 525 |
| $BEF5E7 | program_hop | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 8 |
| $BEF603 | program_sink | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 15 of 15 | 1 of 2: 540 |
| $BEF60D | program_line_start | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 12 | all 7 |
| $BEF624 | program_line | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 7 | all 2 |
| $BEF632 | line_crossed | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 24 | all 17 |
| $BEF65B | program_patrol_far | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 12 | all 8 |
| $BEF673 | start_both_far | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 11 | all 1 |
| $BEF687 | patrol_far | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 27 | all 1 |
| $BEF6C3 | program_with_kong | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 59 of 87 | 3 of 23: 567-568 579 |
| $BEF780 | stay_in_level | enemy_move.c | enemy | PASS | R1 | 2 | 2 | 3 | 0 | 21 of 21 | 0 of 12 |
| $BEF7AB | walk | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 6 of 6 | 1 of 8: 624 |
| $BEF7BC | move_in_level | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 26 of 26 | 1 of 10: 611 |
| $BEF7EF | program_walk_and_turn | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 13 of 13 | 1 of 6: 634 |
| $BEF808 | program_walk_patrol | enemy_move.c | enemy | PASS | R1 | 5 | 5 | 8 | 0 | 9 of 9 | 0 of 5 |
| $BEF815 | walk_start | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 9 | 1 of 2: 659 |
| $BEF825 | walk_patrol | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 59 of 60 | 1 of 10: 660 |
| $BEF8D0 | walk_off_slope | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 14 | all 6 |
| $BEF8EE | program_beside | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 9 of 14 | all 8 |
| $BEF90B | beside_start | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 20 | all 8 |
| $BEF91C | place_beside | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 6 |
| $BEF937 | beside_run | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 81 | all 19 |
| $BEF9F2 | ground_near | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 10 of 17 | all 8 |
| $BEFA15 | program_light | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 15 | all 10 |
| $BEFA37 | program_drop | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 13 | all 2 |
| $BEFA58 | program_bounce | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 21 | all 8 |
| $BEFA88 | program_walk_and_jump | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 47 | all 22 |
| $BEFAE6 | program_fly_and_turn | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 0 of 25 | all 12 |
| $BEFB22 | program_up_down_on_map | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 14 of 14 | 1 of 9: 762 |
| $BEFB3B | turn_y | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 51 |
| $BEFB45 | turn_x | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 4 of 4 | 1 of 2: 50 |
| $BEFB4F | fall_by_constants | enemy_move.c | enemy | NODATA | R1 | 0 | 0 | 0 | 0 | 12 of 12 | 1 of 8: 62 |

## Code without readable C

From `tools/gaps.py`: stretches of instructions that lie in no routine with a NATIVE line. Reason: a sentence of a document that names an address in the stretch; none = no document says why (open).

| from | to | instructions | first label | reason |
|---|---|---|---|---|
| $8083F7 | $808457 | 42 | Reset | kernel.md:51: Not in C, because they wait for a frame, never return, or drop their caller's return address: the start $8083F7, the frames and modes $808608-$808836, ReadPads $808988 wi; kernel.md:62: / $8083F7-$8084F7 / start: the processor, the checks of memory and region, the stack / never returns / |
| $8084D4 | $8084F5 | 12 | loc_8084D4 | kernel.md:62: / $8083F7-$8084F7 / start: the processor, the checks of memory and region, the stack / never returns / |
| $808591 | $8085E0 | 32 | ClearVram | kernel.md:64: / $8085B9-$8085EE / clears both banks of memory, starts the sound, $8085E4 Restart: `jml` to the logos / never returns / |
| $808CC9 | $808D87 | 70 | func_808CC9 | kernel.md:51: Not in C, because they wait for a frame, never return, or drop their caller's return address: the start $8083F7, the frames and modes $808608-$808836, ReadPads $808988 wi |
| $80A62B | $80A650 | 18 | UnusedSaveOnePart | title.md:178: / $80A62B / never used: saves one player's part, then goes on into the file menu's set-up / never returns; |
| $80F3BD | $80F3F8 | 28 | NativeNMI |  |
| $B38007 | $B380E9 | 92 | ObjLoop |  |
| $B69E33 | $B69E7C | 29 | FightCaptainSinks |  |
| $B8805E | $B8808B | 22 | KongRunEventFar |  |

9 stretches of 8 instructions and more, 5 of them with a reason in a document. Smaller ones, counted only: $80: 2 stretches, 7 instructions, $B8: 3 stretches, 9 instructions, $BA: 2 stretches, 2 instructions, $BE: 1 stretches, 2 instructions.
