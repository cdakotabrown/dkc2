# Movement and button actions: $B8C000-$B8DE74
C: c/pmove.c (speeds, gravity, the move with the ground, ropes, requests), c/pmove_action.c (what each button does), c/pmove_trail.c (the second Kong's way behind the first).
Many routines of pmove.c serve every object, not only the Kongs. The states that call all this are in docs/player.md, the fields of a Kong, too.
$B8C000-$B8C01E is the end of a table of area player. $B8DE75-$B8FFFF holds zeros.

Units: speeds 1/256 pixel per frame, times in frames, y grows downwards. "K1 / K2" are the values of the first and the second Kong, read from their tables at $FF0040 and $FF012A.

## Structures
The Kong and its state block: docs/player.md. In addition:
| off | name | meaning |
|---|---|---|
| state block +12 | S_JUMP_START | FrameCounter when the last jump began |
| object +5C | OBJ_CARRY_X | pixels that the platform moved in this frame; added to x by the next move, then cleared |

### The trail  (32 places at $7FA532, $7FA572, $7FA5B2, $7FA5F2)
| address | name | meaning |
|---|---|---|
| $7FA532 | TRAIL_X | x of the first Kong |
| $7FA572 | TRAIL_Y | y |
| $7FA5B2 | TRAIL_ATTR | attributes; only the bit "looks to the left" is used |
| $7FA5F2 | TRAIL_ANIM | its animation |

TrailWrite ($099D) and TrailRead ($099F) are offsets 0-3E.
FollowFlags ($0933): 1 = go on in any case, 2 = the same and two places, 4 = turn round, 8 = has caught up and stops.

### What a move ran into (K_TOUCH)
| bits | meaning |
|---|---|
| 0-2 | ground, wall, ceiling |
| 4-7 | come in as bits 0-3 of the next frame. 4-6 are set by objects, 7 (TOUCH_PIT) by the move itself: a wall whose ground is "deep" |
| 8-15 | the same of the frame before |

## Flow
### One step with the ground: move_and_collide $B8D5E6
1. The high byte of K_TOUCH takes over the old low byte. The speed is added to x, and OBJ_CARRY_X.
2. The ground at the new x is looked up (MoveTest $E5 = 0).
   | feet are | what happens |
   |---|---|
   | above the ground | nothing |
   | up to 4 pixels in it, not on the steepest slope | they are lifted onto it |
   | deeper, on a rope or a platform that is open from below | passes through |
   | deeper, in a block seen from its open side | passes through (shapes $3D and $3E are walls from one side only) |
   | deeper, all else | wall: back to the old x, speed 0 |
3. The speed is added to y (MoveTest = 1 or 2). Falling, it lands when the ground is reached, or on a slope when it is less than 4 pixels away.
   On the ground K_VY is not 0 but the value of SpeedOnSlope, so that nobody loses the ground downhill.
4. K_FLOOR_Y, K_FLOOR_DIST and K_TILE are left for others. K_FLOOR_DIST = $8050: no ground.

Asking for the ground leaves the object that asked in X, but for one case: the floor of the level rises ($17B2 = $C2DB, WaterSpeed above 0) and CurObject is a Kong that is not on the parrot.
Then X is CurObject. throw_carried and no_room_beside ask again with that X. Only $62 (who asked last) and X differ by it; ground_height_at() in the C does the same.

### Speeds
approach_vx and approach_vy bring a speed nearer to its goal: each frame a part of the difference is added. The number of the curve says which part.
| curve | part of the difference |
|---|---|
| 0-3 | 1/256, 1/128, 1/64, 1/32 |
| 4-6 | 5/128, 6/128, 7/128 |
| 7-10 | 4/64 ... 7/64 |
| 11, 12 | 2/16, 3/16 |
| 13-16 | 4/16 ... 7/16 |
| 17-24 | 8/16 ... 15/16 |
| 25, 26 | all at once |
| 27 | the same as 7 |
| 28-42 | the same as 11-25 |

approach_vy also moves the water line of a level (area scene): CurObject is then $0D26, which is no object. WaterSpeed $0D4A and WaterSpeedWanted $0D50 lie where an object has K_VY and K_VY_GOAL.

| speed | K1 / K2 |
|---|---|
| gravity; while B is held in a jump | 0070 / 0070; 005A / 0048 |
| fastest fall | 0800 |
| jump | -0838 / -0738 |
| walk; run (Y held) | 0240 / 0200; 0360 / 0300 |
| roll from standing; roll; fast roll | 0120; 0360; 0480 |
| rope up / down; with Y | 01C0, 02C0 / 0140, 0240; 02C0, 03C0 / 0240, 0340 |
| swim across; with Y | 0180; 0280 |
| stroke; with Up; with Down | -0200; -02C0; -0100 |

### Buttons
read_pad() of area player calls one action for each button and each set of inputs (the set belongs to the state). The 16 tables begin at $B8BB3F.
| button | set: what it does |
|---|---|
| Left, Right | 00: walks. 03: rolls on in the other direction. 0D: steers a barrel shot. 13, 14: leaves a rope or goes over to the next. 15: along a level rope. 17: swims. 19, 24: honey. 25, 26: slows down a throw or a dash |
| Up, Down | 13, 14, 1C: climbs. 0B: parrot. 0E: lift. 17: swims down. 1E: Enguarde. 21: rising air. Down in 00: ducks; hops onto a rope below |
| B | 00: jumps. 01: remembers the press. 0B: flaps. 13, 15, 16, 19: leaves rope, level rope, barrel, honey. 17: a stroke, or out of the water |
| Y | 00: takes a thing or rolls. 01: Kong 2 spins. 03: fast roll. 07: strikes or shoots on an animal. 0B: the parrot shoots. 0F, 10: throws the partner |
| A | 00: the partner climbs on the shoulders or down. 07: the animal's charge; a web of the spider |
| X | gets off the animal |
| L, R | a web of the spider |
| Select | 00: the Kongs change places. 17: the same under water |
| Start | asks for a pause |
| nothing held | stops walking, full gravity, stands up again, lets the thing go |

### Limits in time and place
| what | value |
|---|---|
| B pressed before landing still counts | less than 16 frames, if still held |
| Y for a roll | 12 frames |
| fast roll | Y held 32 frames or more, let go, pressed again within 20 |
| Kong 2's spin | in STATE_JUMP, falling, 24 pixels or more above the ground, Y less than 16 frames ago. Fastest fall 0100 |
| pause between two shots; shots at once | more than 16 frames; 3 |
| pause between two webs; webs at once | 13 frames; the oldest goes when a third comes |
| second Kong stops behind the first | less than 28 pixels away |
| protection after a hit | 112 frames, 96 of them blinking |

### The second Kong
| routine | what |
|---|---|
| new_trail $B8D8D5 | a straight way from the second Kong to the first, in so many places |
| step_on_trail $B8D99E | takes a place and goes on. On the ground it waits while the end is nearer than 28 pixels |
| trail_animation $B8DA84 | the first Kong's animation decides which kind of animation the second one shows (follow_kind) |
| trail_sidestep $B8DDB1 | the first one stands: the second one walks to 28 pixels behind its back, or before it when the ground there does not fit |

### Requests
request $B8D8BE puts an event on file (EventNumber $0A82, EventObject $0A84). One with the same or a higher number that is there already wins. Events: docs/player.md.

## Tables in ROM
| address | entries | layout |
|---|---|---|
| $B8D059 SpeedSteps | 43 | address of a routine: A = difference, gives the part to add |
| $B8D2D2 SlopesSteep, $B8D302 Slopes, $B8D332 SlopesIce | 8 each | by steepness: push, slowest, fastest speed (3 words) |
| $B8D7EE SpeedOnSlope | 8 | by steepness: K_VY of what stands on the ground |
| $B8DB36 TrailAnimations | 17 | address of a routine, by the kind that follow_kind gives; 0-11 are used |

## Bugs of the original
All are kept in the C.
| where | what |
|---|---|
| $B8D5C2 step_back | loads the old fraction of x and then clears it (`stz` where `sta` was meant, probably). After a wall the fraction is 0 |
| $B8D2C1 speed_within | asks for bits that speed and limit have in common (`bit $32`) instead of asking whether the limit is 0 |
| $B8D4AE throw_carried | where there is no ground on the way back to the hands, a leftover of the height is added to y: 63 pixels lower |
| $B8C90D web | when all webs have been told to go already, it writes to $0044 instead of to a web. $0044 is scratch: no effect was seen |
| $B8D96B trail_step | distances over 255 pixels count as 255: the way ends before the first Kong |
| $B8DB58 follow_kind | asks for animation $83 twice |

## Never used
| address | what |
|---|---|
| $B8CE74 | a far entry to rising_gravity |
| $B8CFB2-$B8CFD3 | an old ground: flat, at y = $0252 |
| $B8D053-$B8D058 | an entry into the second half of SpeedSteps |
| $B8DE00 | `lda $5E`, jumped over |
| $B8D5A2 | `lda #0` in throw_carried: the loop before it ends only with values that jump past it |
| $B8DD5D | the jump after the second question for $83 |
| set 06 of the inputs | free flight, from development (DebugFlags $05BB bit 0). The C is there and compared |
| sets 1B, 1C | no state uses them, as far as was seen |

## Checked by
2026-12-24. The numbers are those that the tools printed; 185 routines.
| check | result |
|---|---|
| tools/ccheck.py, all 144 levels in four pieces, seed 1 | 0 FAIL, 0 broken in each |
| the same, usual levels with seeds 2-3; replays team, contest, tour, boss, bonus, lives, pause, attract | 0 FAIL, 0 broken |
| a private program that enters each routine in invented but possible situations (a Kong with a state, an animal, a place with a rope, a floor that rises ...), all 144 levels | 0 FAIL, 0 NODATA |
| tools/ccov.py show, after the private program | 0 lines never run |
| tools/playcheck.py --seeds 1-3 | 40 of 40 plays identical |
| one number changed at a time (before the last two repairs in pmove.c): 25 in pmove_trail.c, 50 in pmove.c, 70 in pmove_action.c | 131 of 145 noticed, 8 not noticed, 3 hung the program, 3 could not be built |

Of the 8 that were not noticed 6 change nothing that anybody can see (start values that are written over, table places that are never read, one more read of a finished division).
The other two were in the test of Kong 2's spin (animation $AE, 24 pixels). With situations made for it both are noticed.

What this does not reach:
- 98 routines were compared in the game's own play. The other 87 only in invented situations: free flight, most actions on ropes, honey, in water, on animals and in rising air, the webs, the change of places.
  Random play hardly gets there. That they agree with the original is checked; that the game calls them just so is read from the listing.
- $B8D5A2 and $B8DD5D never ran, and cannot (see "Never used").

## Open
- Bit 0 of the parrot's field $4A must be set before the Kong can get off it. Probably it means that there is something to stand on.
- What OBJ_CONTACT bits 4-7 mean for each kind of object that sets them: area objects.
- Field $48 of a shot (its speed up or down) belongs to area objects; the name is still OBJ_48 here.
