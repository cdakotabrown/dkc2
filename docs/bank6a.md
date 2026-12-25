# Fights with the brute and the captain: $B68000-$B6BFFF
C: c/bank6a_club.c (the brute with the club; what both bosses use), c/bank6a_shots.c (balls and everything else the captain shoots), c/bank6a_captain.c (the captain, the tied ape, small types), c/bank6a_steps.c (steps of the
scripts, commands 2F-49), c/bank6a.h. The engine that runs the scripts, and commands 00-2E: docs/bank6b.md. How an object works: docs/objects.md.

Units: places in pixels, speeds in 1/256 pixel per frame, times in frames. Numbers are hexadecimal, except where "pixels", "frames" or "hits" follows, and in the tables by hits left.

## Where
| level | what | hits |
|---|---|---|
| 63 | the big grey brute with the club (seen) | 6 |
| 61 | the captain, a crocodile with a gun (seen); before it he hits the tied ape | 9, three rounds of 3 |
| 6B | the captain again (seen) | 1 |
| B9 | scene: the tied ape is pulled up on a rope (seen). Once in a game: $08FC bits 0, 1 | |

## Types (table $B6802B, entered at $B68025 with A = number * 2)
| type | A | routine | what it is |
|---|---|---|---|
| 078 | 0 | $B68053 | the brute: has the script |
| 27C | 2 | $B682DF | his other half, with the club |
| 264 | 24 | $B68D70 | the captain: has the script |
| 268 | 4 | $B69397 | his other half, with the gun |
| 28C | 6 | $B699EB | shot that hits the tied ape |
| 270 | 8 | $B69A5A | ball: what beats the captain |
| 2A0 | A | $B69EEA | everything else he shoots |
| 274 26C 29C | C E 10 | $B6A3D6 | only a picture |
| 2A8 | 12 | $B6A3DD | the same; goes when bit 4000 of $06A3 is set (rope or wreckage, probably) |
| 294 | 14 | $B6A43B | the ape in level B9; becomes 288 |
| 288 | 16 | $B6A485 | the tied ape |
| 290 | 18 | $B6A725 | the captain, struck away: end of the fight in level 61 |
| 280 284 | 1A 1C | $B6A82A | the ape's rope and his other half |
| 298 04C | 1E 26 | $B6A877 | flies by itself: smoke, pieces. OBJ_42, OBJ_44 = how the speeds go to their targets |
| 074 278 | 20 22 | $B6D02E, $B6D06E | area bank6b |

## Memory
The fights use the bytes of the talk screens, $0650-$0769; names in cfg/ram.d/bank6a.txt and, for bytes that both use, area shop's.

| address | here |
|---|---|
| $0650, $0658 | scratch |
| $0652 | hits left. Picks the script and the numbers |
| $0654, $0656 | the boss's two objects |
| $065A | where the script begins again |
| $06A3 | bits: 0010 the fight is over, 0080 shots can be seen, 0100 all shots burst, 4000 type 2A8 goes |
| $06A5 | bits: 0040 captain beaten in level 61, 0200 in level 6B |
| $070B | the captain: hits until he lies down |
| $08C4 bit 0004 | the scene before the fight in level 61 has been seen; it is left out when the fight begins again |

OBJ_STATE of a boss:

| bit | meaning |
|---|---|
| 0001 | whoever touches him is thrown off sideways; he goes on even while things are frozen. Set and cleared by his animations |
| 0100 | open: a barrel hurts the brute |
| 0200 | hurt; a Kong bounces off |
| 2000 | cannot be touched: the club is busy, the captain comes and goes |
| 4000 | brute: has landed (from his animation); captain: the Kong is in a block of ice |

OBJ_STATE of a shot (270, 2A0): 0004 lies on the ground, 0008 still rolls, 0010 harmless, 0020 knocked away: falls out of the picture, 0040 has bounced: can be picked up when it lies, 0080 flies, 0100 through walls.
Type 270 only: 0001 lies, 0002 turns into something to pick up when it stops. Type 2A0 only: 0001 straight, 0002 jumps up from the ground, 0200 circles, 0400 cloud that freezes, 0800 cloud that makes dizzy, 1000 cloud that circles, 4000 straight on.

## The brute (level 63)
Each frame ($B68053): is he hit; contact with a Kong (then 20 frames without); step of the script; the barrel; the ground that shakes; animation; the club; x stays in 120-260. The other half follows.

1. He goes up out of reach and comes down on the Kong (commands 3B, 3A), three times. When he lands, a Kong on the ground is shaken and cannot move (3E): by hits left 22, 21, 24, 26, 28, 32 frames ($B681FF). It asks for the action 0B.
   With 3 hits left and less he then jumps at the Kong (44), speed = distance / 60, 45, 30 frames for 3, 2, 1 hits left ($B6B98D).
2. He calls a TNT barrel (script $B689CA: hops, the ground shakes, a barrel falls from above).
3. He comes down in the middle and stands open (42) for 41's frames: the first number without a barrel, the second with one.
4. A barrel that hits him or his club half leaves message 8: $B689F8. He flies back, and the script for the hits left begins ($B684C6).

**The club** ($B6820D): a barrel of type 1B8 in the box before him, 84 * 57 pixels, that flies or is in the Kong's hands, is struck away (animation 296). While he is open he does that only to one that is held still and only while he waits (41).
**Beaten** ($B68A61): he flies up with pieces, falls behind the trees, splash at y 1F3, 90 frames later the level is won.
**A copy protection** ($B6819C): reads $80:8438. There stands `lda $B06000`, the start code's test of how large the battery memory is. If that has been changed, $0656 is cleared and the script's step is moved by 2: the fight breaks down. The PC program has the ROM as it is, so nothing happens.

## The captain (levels 61, 6B)
Each frame ($B68D70): contact (a Kong who carries something loses it), step of the script, shots blink in the last 120 frames of the pull, coming and going (commands 31, 32), the barrel with the Kong, ice, animation, the Kongs' colours.
Numbers by hits left: table $B6D0D1 (level 6B: $B6D135), each entry: frames of the pull, its strength, how much that changes at random, script.

**How he is hit**: he shoots a ball, or a barrel with spikes that becomes something to throw when a Kong jumps on it. Then the gun draws in air for F0 frames (2B, 35). A ball that touches the gun now ($072D not 0) goes in: $B69CF2. At any other time it bounces off.
He is burnt, trembles, and the animation calls $B6ABCB: one hit less. After three he lies down and gets up again (another script); after nine the ape strikes him through the roof ($B6A7E8, type 290).

| hits left | salvo (table $B6C244) | |
|---|---|---|
| 9 | $B6949C | ball, flies level |
| 8 | $B694F3 | ball to throw |
| 7 | $B69572 | two balls; by chance one of them is the one to throw |
| 6 | $B695ED | things with spikes, straight, at several heights |
| 5 | $B696B5 | they jump over the ground |
| 4 | $B69747 | they circle |
| 3 | $B697FC | clouds that freeze |
| 2 | $B69917 | (probably) things that fly on after the clouds of command 2F, which make dizzy |
| 1 | $B69877 | clouds that circle |

From 6 to 4 the last shot of a salvo is the one to throw ($B69687), if there is none yet. $B699A8 is a twin of salvo 3 with another spawn number: nothing calls it.
A list entry (bank $BA, read at $0737): x speed, y speed, x target, y target, then by salvo how they turn, wait, height.

**Shots meet** ($B69EB0): both bounce apart, the other one falls out of the picture. **In the hands** ($B6A1C2): messages 0 held, carry, throw, drop; any other lets it jump away.
**Clouds**: type 2A0 with bits 0400, 0800. Freezes: action 24, $0A86 = 13. Dizzy: $0919 = 2, $0925 = 100. In level 6B every cloud gives $0919 = 1.
**Beaten in level 6B**: up with pieces, small and far away he falls behind the island ($B69DC2, $B69E33); then script $FF281C, not drawn, goes on with the ending (probably: the island sinks).

## The tied ape
Three objects: $075F (type 288), $075B, $075D = rope. OBJ_STATE of type 288:

| state | |
|---|---|
| 0 | not there |
| 1 | swings: a list of dx, dy in bytes at $BA:A512, or $BA:A5EF after the third hit. 7E = goes on at an address, 7F = stops |
| 2 | is pulled up |
| 3 | hangs |
| 4, 5 | comes down before the captain, 80 pixels away; bounces |
| 6 | falls to y 145 |
| 7 | struggles for 170 frames, faster from 60 on; the rope tears |
| 8, 9 | drops to the ground, stands |

## Scripts
Commands of this area. Table $B6B69F, see docs/bank6b.md. "Arguments" are words.

| command | arguments | does |
|---|---|---|
| 2F | | three clouds that make dizzy (list $BA:AA1C) |
| 30 | | the Kongs' colours are normal again ($0919 = 0) |
| 31, 32 | | he begins to come and go (stages $B6905D: 60, 30, 30, 30 frames); ends. No script has them |
| 33 | priority bits | 0 = he cannot be seen |
| 34 | pixels | he appears beside the Kong, by chance left or right, if x stays in 12C-277 |
| 35 | frames | the gun draws in air |
| 36 | frames | waits, but only while a cloud's effect lasts |
| 37 | from, to, frames | changes his colours: pairs of palette numbers from the list, at $B6ADAA |
| 38, 39 | | cannot be touched, can be touched |
| 3A | x (0 the Kong's, 1 his own), frames, y speed, y target, turn | comes down |
| 3B | y, y speed, y target, turn | goes up |
| 3C | | roars (animation 294, probably) |
| 3D | | turns to the Kong. No script has it, and it would crash: see Bugs |
| 3E | frames | the ground shakes |
| 3F | | the barrel bursts |
| 40 | y speed, y target, turn | hops |
| 41 | frames without a barrel, with one | waits; the end of the barrel ends it |
| 42, 43 | | open, closed. 42 is tried again in each frame while the club is busy |
| 44 | largest x speed, y speed, y target, turn | jumps at the Kong |
| 45 | state, x, y, side, two animations | the tied ape |
| 46, 47 | | hits the ape, shoots at the ape |
| 48 | how many, list in bank $BA | salvo in which each entry names its routine (level 6B: 3A shots, $BA:C3AC) |
| 49 | | the gun bursts in four pieces (level 6B) |

"Turn" = number of how a speed goes to its target, table $B8D059.
Command 42 ($B6BA97) is not in C: while the club is busy it drops the return addresses of `run_script()` and of its caller's `jsr`, so the step ends there and the same command comes again. Whoever writes `run_script()` in C must do that there.

Scripts: brute $B684D4 (start), $B684C6 by hits left, $B689CA (calls the barrel); captain $B69097 (first time), $B6908D (again), $B69355 (level 6B), the others in $B6D0D1.

## Tables of addresses that the disassembly does not tie to their jump
| jump | table | entries | what |
|---|---|---|---|
| $B6A48F `jmp ($A495,x)` | $B6A497 | 9 | states 1-9 of the tied ape (X = state * 2, state 0 is left out before) |
| $B6C282 `jsr ($C242,x)` | $B6C244 | 9 | the captain's salvo by hits left, 1-9 |
| $B6B69A, $B6D026 `jsr ($0046,x)` | $B6B69F | $4A pairs | a command's first routine; the pair's second word is its step |
| $B68152, $B684BC, $B68F13, $B68F46, $B6F682, $B6B692 `jsr ($0044,x)` | $B6B6A1 | $4A, 4 bytes apart | the step; also the 8 addresses that code puts there (is_step() in c/bank6a_steps.c) |

All with 16-bit A, X and Y; the code they lead to is in cfg/entries.d and in C.

## Other entries
| address | who | |
|---|---|---|
| $B6ADC6, $B6ADF1 | $BA91FA, $BA91E6 (area anim) | numbers for a round of its boss, table $BA:ABA8 by hits left |
| $B6B68F, $B6B697 | area anim | runs a step or a command's first routine of this bank |
| $B6AF3E | area anim: `lda #$AF3E`, `sta $44,x` at $BA9605, then through $B6B68F | step of the wasp when it was hit: step_thrown_back() in c/bank6a_steps.c. It lies between the paths of that boss ($B6AE73-$B6B68E, data), so the disassembly did not have it: `B6AF3E m16 x16` is in cfg/entries.d/bank6a.txt now. Extent $B6AF2F-$B6AFE6, returns with `rts` at $B6AF8C |
| $B6A6FD, $B68D59, $B68000, $B68007 | nobody | |

## Bugs of the original
- $B69FB8: a Kong who beats the shot (HIT_BEATEN) should also turn it into something to throw; `beq` looks at the flags of the last instruction in $B6CF65, `plx`, not at the result.
- $B69F5D: the Kong is frozen and should lose what it carries; the speeds are written to the cloud, which is removed at once. The thing hangs where the hands were until something else moves it (probably).
- $B6A5B0: on the side where nothing is mirrored the rope's side is not set.
- $B6AD43 (three clouds of a shot that bursts): whether they are mirrored is taken from bit 8 of the return address. So always mirrored for type 2A0, never for 270.
- $B69687: the animation is chosen by a speed that is not set yet: always the same one.
- $B6BBA4 (command 3D): Y is not kept. The script would go on at the address of the Kong's object.
- $B6B9CB: the rest of the division is used as 1/256 although it counts 1/60, 1/45 or 1/30.

Dead code: $B6848A-$B684B5, $B6945D-$B6948A, $B699A8-$B699C4, $B68000-$B6800C, $B6A6FD-$B6A700.

## How it was checked
- Ordinary plays: `tools/ccheck.py bank6a` over all levels. With random input nobody beats these bosses, so most of what follows a hit is compared only with invented values there.
- Helped fights: a private test program (not in the tree) that keeps the lives at 9 and the Kong protected, sets the hits left, gives the brute message 8 while he is open, puts a ball into the gun while it draws in air, puts the
  barrel or the Kong beside the boss, and lets shots meet. C and original run on the same changed memory. Both fights with the captain and the one with the brute were played to their end like that, from each number of hits left. Two
  arrangements (a shot is put on another one every 50 frames) made the original itself crash, without any C: they count only up to there.
- After those runs small things in the C changed (results named, two names, the addresses of the two halves in `barrel_is_struck()`); they were not repeated. The ordinary checks were.
- One event in a play (the start of a fight, for example) is left uncompared in a quarter of the plays. A planted fault there was found with three seeds, not with one.

- $B6B995 (command 44) and $B6BE0D (command 34) were compared only in the helped fights: ordinary plays do not get that far, and invented values almost never fit their conditions.

**Lines that no comparison has run** (tools/ccov.py), in ordinary plays 144 of 1614. The helped fights had run all but these; each was read again against the listing:

| line of C | what has to happen |
|---|---|
| `captain_sinks()`: the end | the frame in which the captain, beaten in level 6B, arrives at y 180 |
| `ape_bounces()`: rest; `ape()`: the end of state 6, state 7 when StepWait is 0 | end of the fight in level 61: the ape comes to rest, then tears the rope |
| `club()`: the barrel in the Kong's hands bursts | a Kong with the TNT is touched by the club while it strikes |
| `step_no_barrel()`: a barrel is there | command 3F while an unused barrel lies there |

Not reachable: $B69B06, the ball is harmless and touches the captain; harmless balls do not get to that test.

Compared only with invented values: $B68F50, $B69557, $B6A3F4, $B6A43B, $B6A6FD, $B6AA27, $B6AA6B, $B6AD02, $B6ADC6, $B6ADF1, $B6B68F, $B6B982, $B6BBA4, $B6BE70, $B6BE7D, $B6BEC5, $B6BECF, $B6BEDA and the unused
$B68000, $B68007, $B68D59, $B699A8. Most of them are called only from inside routines that are C themselves, and are compared as part of those.

### Second round, 2026-12-24
step_thrown_back ($B6AF3E) is met in play in level 96 with seed 9 and 5000 frames (not with seeds 1-8, 10, 11); it is compared there through run_step_far ($B6B68F), which calls it: 0 differences. Faults put in: the list goes on by 2 instead of 4: noticed by real calls; the script goes back 6 instead of 8, and 13 frames for the sting: noticed by invented calls only. Lines no comparison has run: the two of "to the left" (the wasp was only pushed to the right); read against the listing.

## Open
- What $0761 is for (written by $B6A838, no reader seen), and what the pictures 247, 248 of the ape show.
- What script $FF281C does after the last fight.
- The name of bit 4000 of type 2A0 and of the salvo for 2 hits left: nobody looked at a picture.
- Whether the Kong's thing hangs in the air after $B69F5D.
