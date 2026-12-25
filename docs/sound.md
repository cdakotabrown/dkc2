# Sound: $B58000-$B5848F and the sound CPU's program
C: c/sound.c (main CPU's side, all of it). The sound program is documented here from its code; it is not ported. The bytes $B58490-$B59BFF are zeros.
Numbers are hexadecimal where they have a `$`.

## Talking to the sound CPU
A message is a word in $2141/$2142 and then a running number in $2140. The sound CPU gives the number back when it has taken the word. Before each message the game waits for the answer to the one before
(`ApuHandshake` $00). There is no time limit: a sound CPU that does not answer stops the game.
Start ($B58191): the console's own start program takes $88 bytes ($EE0000) to $04D8, a faster loader. That one takes blocks: a target, a number of words, the words; no words = jump there.

| what | ROM | sound memory |
|---|---|---|
| loader | $EE0000, $88 bytes | $04D8 |
| program | $EE0088, $67F words (not bytes) | $0560-$125D; begins at $0672. The first $100 bytes are the table "sample of the game → number in the directory" |
| song | $EE1086, 6 bytes each: 24 bits song, 24 bits list of samples | $1300 |
| common effects | $F2E730 | $2410: $60 effects |
| the level's effects | $EE117B, 24 bits for each song; 7 different blocks | $2E94: 2 to 32 effects, numbers from $60 on |
| sample directory | built in $7E2200 | $3100, 4 bytes each |
| common samples | list $EE11F9: 20 samples, 10914 bytes | $3400-$5EA1 |
| a song's samples | its list, ends with $FFFF: 7 to 66 samples | from $5EA2; at most to $F7E2 |

Songs, common effects and level effects are blocks: target, size in words, data. Samples: $EE0D86 has 24-bit pointers (0-218 are used); a sample is loop point (bytes from its start), size (bytes), then the S-DSP's own format.
Songs 0-39; 38 and 39 are empty (silence, probably).

## Entries
| address | C | does |
|---|---|---|
| $B58000 | init_sound | loader, program, common samples and effects |
| $B58003 | queue_effect | A = voice << 8 \| effect; + $8000: also on a reserved voice |
| $B58006 | load_song | silence, loads song A. Nothing is heard until $B58009 |
| $B58009 | start_song | forgets waiting effects, starts the tune |
| $B5800C | play_song | both |
| $B5800F | play_song_part | A = tune << 8 \| song |
| $B58012 | set_sound_volume | what voice 5 has now, times A percent |
| $B58015 | - | only `rtl` |
| $B58018 | change_song_part | another tune of the loaded song |
| $B5801B | set_sound_pitch | signed, times 8, added to the pitch of the effect on voice 5 |
| $B5801E | run_effect_queue | once in a frame, from $B3814A |
| $B58021 | play_effect | at once, and the voice is reserved until effect 0 is sent to it |

## Effects on the main CPU's side
The queue has 8 words at $0622, read place $0632, write place $0634. At most one effect leaves it in a frame ($0636 = frame of the last one).
The same effect twice in a row counts once while the first one is waiting. A full queue drops the new one. If the voice is reserved ($0621, a bit for each), voice 4 is taken; if that is reserved too, the effect is lost.

## Commands ($2141 = command, $2142 = value)
| command | does |
|---|---|
| $00-$7F | effect with this number on voice `value` |
| $F8, $F9 | set $E8, $E7, which nothing reads; the game never sends them |
| $FA | mono: 1 = both sides get the mean of left and right, 0 = stereo |
| $FB | lowers all volumes 6 times by 2 without a pause, then begins anew with tune `value` of the song (table at $1312) |
| $FC | pitch of the effect on voice 5 |
| $FD | volume of voice 5 |
| $FE | starts the clock: the tune runs |
| $FF | 0: silence, echo runs out, back to the loader. Other values: back at once |

`MonoSound` ($1E) is 1 after the start: **the game starts in mono**. The option ($80AAD8) turns it. It is sent only when a tune starts. Measured: with 1, all channels in sound memory have left = right.

## The sound program
16 channels: 0-7 the tune, 8-15 effects. Channel 8 + n sounds on the same S-DSP voice as channel n, so **music and effects share the 8 voices**. While an effect runs ($01E0 + n = 1) the tune's channel
goes on counting but writes nothing to the voice; its next note after the end of the effect is heard again.

Clock: timer 0 at 8000 / 100 = 80 ticks a second. In each tick tempo $1F is added to $1E and $22 to $21 (8 bits), and lengths count down only when the sum overflows: a tune takes 80 * tempo / 256 steps a second (tempo 90 to 206 = 28 to 64), effects 79.7 (255 in all songs).
Slides and vibrato go on in every tick.

| memory (+ channel) | is |
|---|---|
| $44/$54 | where it reads |
| $34/$24 | steps left, low/high |
| $64, $0140 | fine tune, transposition |
| $74/$84 | pitch now, high/low |
| $0110 | 1 = running |
| $0120/$0130 | fixed length, 0 = each note has its own |
| $0150 | bits: 1 pitch slide, 2 vibrato, 4 and 8 tremolo (no opcode sets these) |
| $01D0 | 1 = lengths are words |
| $0244 | sample |
| $0254/$0264 | volume left/right, signed |
| $0274/$0284 | envelope (ADSR) |
| $0294 | 1 = echo |
| $D4, $0334/$03B4/$0434 | calls: 8 places for each channel; return address, times left |

### Tune
18 bytes: 8 channel addresses, tempo, effects' tempo. The normal tune is at $1300. At $1312 the addresses of all tunes of the song follow; how many is not stored. 127 tunes in 38 songs; some songs have only one and no table.
Effects: a word with their number, then their addresses.

### Notes and opcodes
$80 = rest, $81-$DF = note: place (note - $80 + $24 + transposition) in the pitch table $1199 (12 to the octave, place 73 = the sample's own speed). $E0/$E1 = the note remembered by $1C/$1D.
Behind a note comes its length: one byte; two (high, low) after $2B; none after $06.

| op | operands | does |
|---|---|---|
| 00 | | end of the channel; an effect gives the voice back |
| 01 | sample | |
| 02 | left, right | volume |
| 03 | address | go on there |
| 04 | times, address | call, as often as that |
| 05 | | return |
| 06 | length | for all following notes |
| 07 | | each note has its own length again |
| 08, 09 | delay, interval, steps, change, steps back | pitch slide with each note, up / down; the first `steps back` steps go the other way |
| 0A | | slide off |
| 0B, 0C | value | tempo: set / add |
| 0D | half period, interval, change | vibrato |
| 0E | | vibrato off |
| 0F | half period, interval, change, delay | vibrato that starts later |
| 10 | 2 bytes | envelope |
| 12 | value | fine tune, signed |
| 13, 14 | value | transposition: set / add |
| 15 | feedback, left, right | echo |
| 16, 17 | | echo on / off for this voice |
| 18 | 8 bytes | echo filter |
| 19 | value | noise clock |
| 1A, 1B | | noise on / off for this voice |
| 1C, 1D | note | remember for $E0 / $E1 |
| 1E | 4 bytes | two pairs of volumes |
| 1F | delay | length of the echo; clears its buffer, which lies at the end of the memory |
| 20, 31 | | take the first / second pair of volumes |
| 21 | address | call once |
| 22 | sample, transposition, fine tune, left, right, 2 bytes envelope | all at once |
| 23 | value | both volumes |
| 24 | percent | volume of all tune channels |
| 26, 27 | delay, interval, steps, change | slide up / down and back to the note |
| 2B, 2C | | lengths are words / bytes |
| 30, 32 | | echo off, as 17 |

11, 25, 28-2A, 2D-2F have the address 0 in the table: they would crash. Checked: a script followed all channels of all tunes and all effects through this table, and every one ends or repeats without an unknown opcode. $0C is used 59 times, $0B once.

## Bonus rooms
$BB9405 (area loader) chooses a level's song. Levels with an entry in the table $BB94C4 get that song, bonus rooms among them (`$0515` = 1) with tune 3. All other bonus rooms keep the loaded song and only change to its tune 3 ($BB9452).
All songs that levels were seen to load themselves have a tune 3. Song 24, the one that is loaded before the first level, has only one tune: a test that jumps straight into such a room makes the sound CPU read garbage as a tune, it stops answering, and the game
waits for ever at $B58202. That is a state the game itself does not reach (as far as seen). The original code alone hangs so in 49 levels (list in docs/level.md). The test programs therefore start these rooms from level 3.

## Bugs and oddities of the original
- play_effect ($B580A9) reads the voice's bit at $80CD of the **caller's** data bank. Only bank $B5 has the table there. Other callers reserve wrong voices. run_effect_queue sets the bank itself and is right.
- reset_effects clears from $061A, not from $0619: the last effect of voice 0 stays noted.
- `ApuSongSampleNo` ($0C) is always 0. upload_samples numbers the common samples again for each song, which makes it unnecessary.
- $B58106 and $B58132 repeat the calls of load_song.
- `MonoSound` is ORed in with both its bytes: a value above 255 would change the command. The game only writes 0 and 1.
- set_sound_volume multiplies what is there: 50 twice gives a quarter.

## Never used
$B58015 (`rtl`); $B58024 (effect on voice 5 into the queue); $B581B7 (loader told to start at $06E3).
Nothing refers to them. In C since the second round (c/sound.c: unused_sound_entry, play_on_voice_5, start_sound_program_at_6e3). $B58024 sends the low byte of A as the effect and 5 | high byte as the voice,
at once and without noting it in the table of what sounds: compared with invented values (FORCED). $B581B7 cannot be compared that way, because an invented call would have to talk to the sound CPU;
it is one line, read against the listing.

## Timing in the PC program
The waits read the ports with `rd8`, which moves the console's clock. With `regr8` the sound CPU stands still and the wait never ends; ccheck cannot see that, playcheck does.

## Checked by
`tools/ccheck.py`, 2026-12-24: 0 differences. The routines that only others call (the uploads) are compared when they are named one by one: PASS. `tools/results.py level`: 0. `tools/playcheck.py --only level`: docs/level.md.
The sound program: read; the format checked with a script over all tunes and effects; mono measured. No other part of it was compared with anything.

## Open
Names of the songs and effects. What effects without a voice of their own were meant for (tremolo bits 4 and 8: code without an opcode).
