# Player: $B88000-$B8BFFF
C: c/player.c (what all share), c/player_event.c (requests), c/player_state.c (the 128 states); c/player.h (structures, names), c/player_ext.h (routines of other areas).
The two Kongs: what each does in a frame, and what happens to them: hits, losing a Kong, the team, animals, barrels, ropes, honey, water, the end of a level.
The button actions ($B8C01F on) and the movement ($B8CE78 on) belong to area player2.

Units: places in pixels, with a fraction of 1/256 pixel in the high byte of the word before. Speeds and gravity in 1/256 pixel per frame; negative = up or left. Times in frames.
Numbers here are hexadecimal, except where "pixels" or "frames" follows.

## The Kongs  (2 of $5E bytes at $0DE2 and $0E40)
They are the first two objects. $0593 = the active Kong, $0597 = the other one; the two change roles, not places. The general fields are in docs/objects.md; the Kongs' meaning:

| off | name | meaning |
|---|---|---|
| 00 | K_TYPE |  |
| 02 | K_LAYER | drawing order: LAYER_... |
| 04 | K_X_FRAC |  |
| 06 | K_X |  |
| 08 | K_Y_FRAC |  |
| 0A | K_Y |  |
| 0C | K_FLOOR_Y | height of the ground below |
| 0E | K_FLOOR_DIST | ... how far it is; $80xx = there is none |
| 10 | K_TILE | what the ground is made of: TILE_... |
| 12 | K_ATTR | as in OAM: 4000 = looks to the left, 3000 priority, 0E00 palette |
| 16 | K_ANIM_STEP |  |
| 1A | K_PICTURE | 0 = nothing is drawn |
| 1C | K_DRAW | C000 = hidden, 8001 = drawn with an offset (K_SHAKE) |
| 1E | K_TOUCH | what the last move ran into: TOUCH_... ; the high byte is the same of the move before |
| 20 | K_VX |  |
| 24 | K_VY |  |
| 26 | K_VX_GOAL | K_VX comes nearer to this one frame after the other |
| 2A | K_VY_GOAL |  |
| 2C | K_VX_SLOPE | added to the goal on a slope |
| 2E | K_STATE | STATE_... |
| 30 | K_HITTABLE | kinds of collision it takes part in: 1E normal, 9E or 80 = cannot be hurt, 0 none |
| 32 | K_HIT | set by others in this frame: 2 = hit something |
| 34 | K_HIT_SIDE | attributes of what hit it (its side is bit 4000), probably |
| 36 | K_ANIM | number of the animation |
| 3A | K_ANIM_SPEED | 0100 = normal |
| 3E | K_ANIM_CODE | routine the animation runs each frame |
| 40 | K_ANIM_FLAGS |  |
| 42 | K_VAR42 | $42-$50: what the state wants |
| 44 | K_VAR44 |  |
| 46 | K_VAR46 |  |
| 48 | K_VAR48 |  |
| 4A | K_VAR4A |  |
| 4C | K_VAR4C |  |
| 4E | K_VAR4E |  |
| 50 | K_SHAKE | drawing offset |
| 54 | K_CONSTANTS | its table of speeds, bank $FF: KC_... |

## Their state blocks  (2 of $26 bytes at $16B2 and $16D8)
$0595 = the active Kong's, $0599 = the other one's, $66 = the one that is worked on.

| off | name | meaning |
|---|---|---|
| 00 | S_ANIM | animation as asked for, the same number for both Kongs |
| 02 | S_PRESSED | pad: new in this frame |
| 04 | S_HELD |  |
| 06 | S_FLAGS | 4 = runs (Y held) |
| 08 | S_GRAVITY | added to K_VY each frame |
| 0A | S_FALL_MAX |  |
| 0E | S_ROLL_VX | speed of the roll; STATE_RELEASED: distance to the object K_VAR42 |
| 10 | S_ROLL_START | FrameCount when Y was pressed for the roll |
| 14 | S_BLINK | frames it still blinks |
| 16 | S_PROTECTED | frames it still cannot be hurt |
| 18 | S_Y_BEFORE | Y button as it was at the last change |
| 1A | S_Y_PRESSED | FrameCount of the last press of Y, |
| 1C | S_Y_PRESSED2 | ... and of the one before |
| 1E | S_Y_RELEASED |  |
| 20 | S_Y_RELEASED2 |  |
| 22 | S_B_PRESSED |  |
| 24 | S_ROLL_TIME | so many frames after S_ROLL_START a roll goes level, also over an edge |

## Flow
1. The loop over the objects ($B38007) clears the attack boxes ($B3802E) and runs the Kongs like any object: kind E4 -> $B8967D, kind E8 -> $B89670.
2. run_kong() sets $66 and the pointer to the Kong's constants ($8E) and jumps by K_STATE through the table $B896B5.
3. A state's routine usually: read_pad(set) -> the actions of all held buttons; gravity; K_VX one step nearer to its goal; move and collide; look for ropes, hooks, honey, water, death; animate; body box.
   read_pad() returns true when an action has changed the state; some states then leave out the rest.
4. After all objects, $B8805E carries out at most one request ("event").

### Requests
Everybody (objects, the Kongs' own code) files a number with $B8D8BE. The higher number wins; $0A82 = number, $0A84 = object, $0A86-$0A8D = four arguments, written by the one whose request was taken.
All that changes both Kongs at once is done this way: only here is it safe, because no object is being run.

| no. | name | who asks, what happens |
|---|---|---|
| 01 | SWAP_WATER | Select under water: the two swim through each other in 32 frames |
| 02 | SWAP_LAND | Select on land: they jump over each other; not if there is no level ground 28 pixels beside |
| 03 | CATCH_THROWN | the thrown Kong falls back near the thrower |
| 04 / 05 / 06 | TEAM_UP, ON_SHOULDERS, PUT_DOWN | A: the other one climbs up; it has arrived; A again |
| 07 / 08 | HONEY_FLOOR, HONEY_WALL | from check_places() |
| 09 | STOP | $B9EB24, a routine that an animation's script calls |
| 0A | HOOK | from check_places(): argument 0 = the hook |
| 0B / 24 | FREEZE, FREEZE_AIR | argument 0 = time; buttons make it shorter |
| 0C | UPDRAFT | lifted by air |
| 0D, 0F, 10, 2B | CALL | arguments 2 and 3 = address of a routine of the one who asks |
| 0E | PUSHED_UP | arguments 0, 1 = speed, or 0 and an object with speed and gravity |
| 11 / 12 | ROPE_ACROSS, ROPE_UP | from look_for_rope() |
| 13 / 14 | ENTER_BARREL, BARREL_FIRES | arguments of 14: frames without gravity, frames without steering, speed |
| 15 / 16 | CAUGHT, RELEASED | something holds a Kong |
| 17 / 18 | MOUNT, DISMOUNT | an animal; X |
| 19 | NO_ANIMALS | the sign: the animal becomes a thing |
| 1A | NOTHING | four `nop` |
| 1B / 1E | BOUNCE, STOMP | off a tyre or the like; off an enemy |
| 1C | ROLL_HIT | rolled into an enemy |
| 1D / 20 | TAKE_THROWN, THROWN_LOST | the thrown Kong comes back, or is lost |
| 1F / 25 | STUN, STUN_THROWN | |
| 21 | LOSE_21 | $BECDA1, the barrier of the car race: the car runs into it, the Kong in it is lost |
| 22 / 23 | DIE, HIT | see below |
| 26 | HIT_BY_BOSS | thrown back |
| 27 | WON | a fight is won |
| 28 / 29 | BONUS_WON, BONUS_LOST | 28 also when a Kong falls out of a bonus level; 29 = fell out of the picture |
| 2A | GOAL | jumps onto the target |
| 2C / 2D | LEAVE, LEAVE_2 | 2D: level ends, the picture is dark |

### A hit (event 23, $B88CA3)
Ignored in states with flag 0100. Then the first that fits:
1. In a bonus level ($0515 = 1): the level ends, nothing is lost.
2. Riding ($6C): the animal is lost, not the Kong. It runs off, the Kong jumps off it. The parrot is the exception: the rider falls and the other Kong flies on.
3. Turned into an animal ($6E without $6C): the second Kong is lost and the animal goes on; without one it is over.
4. Two Kongs ($08C2 bit 4000): the hit one falls (24) and runs off (25). Its place goes to $0D66/$0D6A. The other waits 36 frames (26), flies there (27), becomes the active one and jumps with 10 pixels per frame.
   With two players as a team the game then waits for Start (6F).
5. One Kong: falls out of the picture (05); die_below_picture() files 29, which costs a life.

Event 22 is the same with the second Kong taken away first. After a takeover the Kong cannot be hurt for 112 frames and blinks for 96 ($B8D20F).

### The team
Event 04: the active one stands still (13), the other climbs on a trail of 31 places that ends 28 pixels higher (40). Event 05: 17 and 18. Y throws (23, action $B8CB68); the thrown one flies in 2B, steered left and right with the active pad,
the thrower waits (2C). On the way down within 32 pixels of the thrower it is caught (03). On the ground the thrower goes to it along the trail (2E). Below the picture it comes back by itself (29).

## Speeds
Tables at $FF0040 (Kong 1) and $FF012A (Kong 2), $EA bytes each, read by kong_constant(). Kong 1 / Kong 2:

| off | what | value | pixels per frame |
|---|---|---|---|
| 00 | gravity | 0070 | 0.44 more each frame |
| 02 | largest fall | 0800 | 8 |
| 04 | gravity while B is held on the way up | 005A / 0048 | 0.35 / 0.28 |
| 08 | jump | F7C8 / F8C8 | 8.2 / 7.2 up |
| 0A, 0C, 0E | walk, faster, run (probably) | 0120, 0240, 0360 / 0100, 0200, 0300 | 1.1, 2.3, 3.4 / 1, 2, 3 |
| 1E, 20, 22 | roll: three speeds | 0120, 0360, 0480 | 1.1, 3.4, 4.5 |
| 24, 26 | hurt: gravity, jump | 003C, FA80 | 5.5 up |
| 2A | jump of a Kong that is lost | FA80 | 5.5 up |
| 2C | runs off | 0400 | 4 |
| 32 | frames a roll goes on over an edge | 13 / 4 frames | |
| 44, 46 | thrown Kong: gravity, sideways | 0040, 0200 | 2 |
| 4A | out of a barrel: gravity | 0050 | |
| 76, 78 | water: gravity, largest fall | 000C, 0140 | 1.25 |
| 70, 72, 74 | swimming strokes | FE00, FD40, FF00 | 2, 2.75, 1 up |
| 10-1A, 48, 4C, 50, 6E, 86, (kind + 30) / 2 | which curve K_VX follows its goal with ($B8D059): foot, ice, current, each animal | | |

By these numbers Kong 1 is the faster one with the higher first speed, and Kong 2 falls slower while B is held.
A roll that hits an enemy gets 1 pixel per frame more, up to 8. Off an enemy: 7 up (parrot 3).

## Animals
$6C = the animal's object, $6E = its kind. Both 0: none. $6E alone: the Kong has been turned into the animal.
The names are known from the game itself; which kind is which was concluded from what the code does.

| kind | animal | what the code here does with it |
|---|---|---|
| 190 | Squitter, spider | L and R work only for it |
| 194 | Rattly, snake | attack box C under it, a held jump (61, 62) |
| 198 | Squawks, parrot | flies (10); keeps 40 pixels off the ground (8 when turned into one) |
| 19C | Rambi, rhinoceros | attack box 8 in front all the time, a charge |
| 1A0 | Enguarde, swordfish | water (50-54), 6C out of water |

A Kong that gets on exchanges place and palette with the animal's object, so the camera, the pad and the collision keep working with the Kong's block.

## Tables in ROM
| address | what |
|---|---|
| $B88004 | 45 addresses: requests, number 1 first |
| $B896B5 | 128 x (address, flags): states |
| $B8BB3F | 16 tables of 39 addresses: button actions; index = the number given to read_pad() |
| $B89472, $B89486 | two words for each animal and Kong, to $0D72/$0D74 (where the rider sits, probably) |
| $B88E0B, $B88F2F | the animals' cries |
| $B8914E, $B89B81 | speed of an animal that runs off; highest place an animal may jump to |

### State flags
| bit | meaning |
|---|---|
| 0001 | hurt: no updraft, no freezing, cannot be tagged |
| 0002 | caught or released: a won fight goes on in state 70 |
| 0004 | busy: no updraft, no freezing |
| 0010 | second Kong follows: may change places |
| 0020 | no team, no animal |
| 0100 | ignores a hit |
| 0008, 0040, 0080, 0200 | read by other areas ($80D952 and $BA9C16: 0040, $B39A67: 0080) or not found |

### States
Second column from c/player.h, STATE_...; "set" = number for read_pad(). A number instead of a name: seen in the code, its use in the game is not known.

| no. | name | address | set | flags | meaning |
|---|---|---|---|---|---|
| 00 | WALK | 99ED | 00 |  | on the ground, also standing |
| 01 | FALL | 99FF | 01 |  |  |
| 02 | ROLL | 9A17 | 03 |  |  |
| 03 | ROLL_AGAIN | 9A62 | 03 |  | Y pressed twice: faster |
| 04 | 04 | 9A64 | 02 |  |  |
| 05 | DYING | 9A73 | 04 | 0001 |  |
| 06 | JUMP | 9A83 | 01 |  |  |
| 07 | DUCK | 9A86 | 05 |  |  |
| 08 | FLY_FREE | 9A92 | 06 | 0004 | left over from development: moves anywhere with the pad, Start ends it |
| 09 | RIDE_WALK | 9AA2 | 07, 07 |  | on an animal |
| 0A | RIDE_FALL | 9B02 | 08 |  |  |
| 0B | RIDE_JUMP | 9B27 |  |  |  |
| 0C | CARRY | 9B9C | 09 |  | holds a barrel or the like |
| 0D | CARRY_FALL | 9BD3 | 0A |  |  |
| 0E | CARRY_JUMP | 9BE4 | 0A |  |  |
| 0F | 0F | 9BE7 | 12 |  |  |
| 10 | SQUAWKS | 9BF6 | 1A, 0B |  | flies with the parrot |
| 11 | BALLOON_LIFT | 9D1A | 0E | 0048 | carried upwards out of the picture (probably the end of a bonus or level) |
| 12 | BARREL_SHOT | 9D69 | 0D | 0040 | flies out of a barrel |
| 13 | ABSENT | 9E64 |  | 0204 | not in the game: no second Kong |
| 14 | SLOPE_FALL | 9E6B | 01 |  | slides off the steepest slope |
| 15 | STOMP_BOUNCE | 9E7A | 0C |  |  |
| 16 | BOUNCE | 9E98 |  |  |  |
| 17 | TEAM_WALK | 9EB9 | 0F |  | with the other Kong on the shoulders |
| 18 | ON_SHOULDERS | 9ECE |  |  | the other one |
| 19 | ROLL_HIT | 9ED8 | 03 |  | rolls on after hitting an enemy |
| 1A | TEAM_FALL | 9EDB | 10 |  |  |
| 1B | TEAM_JUMP | 9EF3 | 10 |  |  |
| 1C | TEAM_BOUNCE | 9EF6 |  |  |  |
| 1D | WALK_IN | 9F09 |  |  | walks to a place and jumps by itself, six steps in K_VAR42 |
| 1E | WALK_IN_2 | 9FD4 |  |  |  |
| 1F | THROWN | 9FEA |  |  | the other Kong flies after a team throw |
| 20 | 20 | A07C |  | 0204 |  |
| 21 | THROWN_LANDED | A085 |  |  | waits where it landed until the active one comes |
| 22 | FOLLOW | A164 |  | 0010 | the second Kong walks where the first one was |
| 23 | TEAM_THROW | A174 | 11 | 0008 |  |
| 24 | HURT | A19E | 0C | 0201 | the active one falls after a hit, the other takes over |
| 25 | HURT_RUN | A1B0 |  | 0204 | ... and runs out of the picture |
| 26 | TAKEOVER_WAIT | A21F |  | 0204 | the other one waits $24 frames, |
| 27 | TAKEOVER | A23E |  | 0204 | ... then flies to where the hurt one was |
| 28 | RUN_AWAY | A312 |  | 0204 | leaves the picture; then ABSENT |
| 29 | CATCH_UP | A32D |  |  | second Kong: runs through its trail at double speed, then FOLLOW |
| 2A | FOLLOW_SIDESTEP | A352 |  | 0010 | second Kong: steps beside the standing first one |
| 2B | THROWN_STEER | A3B3 |  |  | the thrown Kong is steered by the pad |
| 2C | THROWER_WAITS | A4DC | 0C | 0288 |  |
| 2D | 2D | A4F1 |  |  |  |
| 2E | 2E | A4F4 |  | 0204 |  |
| 2F | HELD_BY | A55B |  |  | sits where the object K_VAR42 is |
| 30 | FLY_TO_OTHER | A56C |  | 006C |  |
| 31 | STICK_TO_ACTIVE | A62D |  | 0200 |  |
| 32 | 32 | A63F |  | 0200 |  |
| 33 | WALK_OUT | A66E |  | 0020 | end of the level: walks by itself to $05A1, then the picture goes dark |
| 34 | LEAVING | A6B7 |  | 0020 |  |
| 35 | ROPE_UP | A6BD | 13 |  | holds an upright rope |
| 36 | ROPE_TURN | A733 |  |  |  |
| 37 | ROPE_2 | A746 | 14 |  |  |
| 38 | ROPE_ACROSS | A807 | 15 |  | hangs on a level rope |
| 39 | ROPE_DROP | A860 |  |  |  |
| 3A | GOT_OFF | A86C |  |  |  |
| 3B | SHAKE_AND_LEAVE | A88C |  | 0004 |  |
| 3C | 3C | A8A8 | 16 | 0004 |  |
| 3D | SWIM | A8CC | 17 |  |  |
| 3E | TAG_ARC | A8DA |  |  | second Kong jumps out of a barrel to the first |
| 3F | 3F | AA3E | 0A |  |  |
| 40 | CLIMB_SHOULDERS | AA50 |  |  |  |
| 41 | HONEY_WALL | AA77 | 18 |  | sticks to a wall of honey |
| 42 | HONEY_JUMP | AAA2 | 01 |  |  |
| 43 | HONEY_FLOOR | AAD5 | 19 |  |  |
| 44 | SQUAWKS_LAND | AAE5 | 1A |  |  |
| 45 | HOOK | AB11 | 13 |  |  |
| 46 | TO_TARGET | AB78 |  | 0020 | goal: flies to the middle of the target |
| 47 | CHEER | ABE6 |  | 0024 |  |
| 48 | 48 | ABF6 | 1D |  |  | in a barrel (request 13); the second Kong is in 2F then |
| 49 | SWAP_LAND_1 | AC06 | 0C | 020C | the two change places |
| 4A | SWAP_LAND_2 | AC19 | 0C | 020C | the two change places |
| 4B | SWAP_JUMP_1 | AC28 | 0C | 020C |  |
| 4C | SWAP_DONE_1 | AC69 | 0C | 0208 |  |
| 4D | SWAP_JUMP_2 | ACC1 | 0C |  |  |
| 4E | SWAP_DONE_2 | AD02 | 0C |  |  |
| 4F | RIDE_THROWN | AD0F | 25 |  |  |
| 50 | ENGUARDE | AD2A | 0C, 1E |  | under water on the swordfish |
| 51 | ENGUARDE_2 | AD92 | 1E |  |  |
| 52 | ENGUARDE_DASH | ADAF | 26 |  |  |
| 53 | RIDE_ACT | ADF0 | 0C |  |  |
| 54 | ENGUARDE_ACT | AD2A | 0C, 1E |  |  |
| 55 | STOPPED | AE11 |  |  |  |
| 56 | PUSHED_UP | AE18 | 01 |  |  |
| 57 | RIDE_ACT_AIR | AE51 | 07 |  |  |
| 58 | SHOT_FALL | AE63 | 0C |  |  |
| 59 | HIT_FALL | AE83 | 20 |  | thrown off, dying or dismounting |
| 5A | STUNNED | AEA4 | 0C |  |  |
| 5B | CAUGHT | AEB0 | 20 | 0002 |  |
| 5C | CAUGHT_2 | AEB0 | 20 | 0002 |  |
| 5D | FROZEN_AIR | AEE9 | 1F |  |  |
| 5E | CHEER_COME | AFBC |  |  |  |
| 5F | CHEER_RUN | AFE2 |  |  |  |
| 60 | RIDE_JUMP_60 | B008 | 08 |  |  |
| 61 | RATTLY_CHARGE | B022 | 07 |  |  |
| 62 | LAUNCH_62 | B031 | 08 |  |  |
| 63 | FROZEN | B051 | 1F |  |  |
| 64 | WON_FALL | B08F |  | 0020 |  |
| 65 | WON_WALK | B0B1 |  | 0020 |  |
| 66 | WON_DONE | B0E6 |  | 0020 |  |
| 67 | RELEASED | B0EC | 01 | 0002 |  |
| 68 | RELEASED_BOUNCE | B101 |  |  |  |
| 69 | UPDRAFT | B137 | 21 | 0004 |  |
| 6A | LOSE_6A | B178 | 0C |  |  |
| 6B | LOSE_6B | B187 | 0C |  |  |
| 6C | ENGUARDE_BEACHED | B199 | 22 |  |  |
| 6D | ROPE_DROP_WAIT | B1CE |  |  |  |
| 6E | ROPE_JUMP | B1E5 | 01 |  |  |
| 6F | WAIT_START | B211 | 23 | 0204 | two players as a team: blinks until the new one presses Start |
| 70 | 70 | AEC0 |  |  |  |
| 71 | 71 | B25B |  |  |  |
| 72 | THROWN_OFF | B262 | 20 |  |  |
| 73 | 73 | B27B |  | 0100 |  |
| 74 | 74 | B282 |  | 0100 |  |
| 75 | 75 | B28D |  | 0100 |  |
| 76 | PUT_DOWN | B2A1 |  |  | second Kong jumps off the shoulders |
| 77 | SWAP_WATER_1 | B2FE |  | 020C |  |
| 78 | SWAP_WATER_2 | B307 |  | 020C |  |
| 79 | 79 | B378 | 19 | 0008 |  |
| 7A | HONEY_FLOOR_CARRY | B388 | 24 | 0008 |  |
| 7B | FINALE_FALL | B398 | 20 | 0008 |  |
| 7C | 7C | B467 |  | 0100 |  |
| 7D | CAUGHT_WAIT_START | B488 | 23 | 0206 |  |
| 7E | PUT_DOWN_WAIT | B4A4 |  | 0204 |  |
| 7F | WAIT_START_CAUGHT | B4AE | 23 | 0206 |  |

### Button tables
Order in the ROM: Up, Down, Left, Right, A, B, X, Y, L, R, Start, Select, "neither left nor right", "neither up nor down", "no B", "no Y" ($4E bytes each).
read_pad() runs the actions of all HELD buttons in the order left/right, up/down, B, Y, A, X, L, R, Select, Start. An action that wants a new press looks at $0983 itself. An action may clear buttons in $0981 for the ones after it (duck takes away everything but B).
The game takes a press of B up to 16 frames before landing, of Y up to 12 (actions $B8C55F, $B8C9C8).

| set | for | buttons that do something |
|---|---|---|
| 00 | on foot | all: B jumps, Y rolls or picks up, A team, Select changes places, Down ducks |
| 01 | in the air | B (height), X, Y |
| 02, 03 | state 04; roll | A, B, Y |
| 04, 0C, 1D, 20 | hurt, waiting, caught | none, or only Start (pause) |
| 05 | duck | Down, B, Y |
| 06 | free flight | directions; Start ends it |
| 07, 08 | on an animal: ground, air | A, B, X (gets off), Y; L, R for the spider |
| 09, 0A | with a barrel: ground, air | B, Y (throws when let go) |
| 0B, 1A | parrot; parrot that only lands | directions, B, X, Y |
| 0D, 0E | out of a barrel; lift | left, right |
| 0F, 10, 11 | team: ground, air, throwing | B, Y throws, A puts down |
| 13, 14, 15 | one upright rope, two, a level one | directions, B, Y |
| 16 | state 3C | left, right, B |
| 17 | swimming | directions, B, Y, Select |
| 18, 19, 24 | honey: wall, floor, floor with a barrel | B; 19 also Select |
| 1B, 1C | nobody found | none; Up, Down, B |
| 1E, 22, 26 | swordfish: water, land, dash | directions, A, X, Y |
| 1F | frozen | Start; the buttons that shorten it are read by struggle() |
| 21 | updraft | directions, X, Y |
| 23 | waits for the other player | Y, Start |
| 25 | thrown on an animal | left, right, B |

## Bugs of the original
- $B885A5 (rolled into an enemy): the frames without gravity are written to object + 24 (K_VY) instead of state + 24. $B8CA07 overwrites them at once; the roll gets no new time.
- $B88746 (request 09): `stz $3E` without `,x`: clears scratch memory instead of K_ANIM_CODE.
- $B88421 (request 2C): `jml` to a routine that ends with `rtl`, but reached with `jsr`. It would crash; nobody asks for it.
- $B8B310 (changing places in water): four words of the place are saved, but only the fraction of x and the pixel of y are put back.
- $B89D69 (out of a barrel): always takes Kong 1's constants, also for Kong 2.
- $B89DF7 (out of a barrel): takes X as the routine before left it. With the partner on the shoulders that is the active Kong, whoever flies: its ground ends the flight. The C does the same.
- $B89D0A: `sec` before `adc #$0018`: the parrot's wings get faster by 19, not 18.
- $B8B7F4: always places the second Kong, whatever is carried.
- $BCFAF5 (body box): asks with `bit $09A7` and whatever is in A whether a box has already been made in this frame. $09A7 is cleared before the objects run, so it only matters when Kong 2 becomes the active one in its own turn, after Kong 1 (changing places). Then the number left in A by Kong 2's state decides whether the box at $09A3 is replaced or a second one is made at $09AB. So every state here leaves the original's value in `cpu.a`.
- $B89319 (request 13, into a barrel) and $B88A92 (request 21): bring a Kong into state 2F or 67 without writing K_VAR42. Both states take what an earlier state left there for the address of an object and read (67 also clears) the memory there. The C does the same, with the same addresses.
- $B8AF85 (frozen in the air): the time only runs while buttons are pressed.
- $B8899C (hit by a boss): the upward speed that is asked for is overwritten by the normal one.

## Never used
- State 08, free flight with the pad through the level, Start ends it: left over from development. Nobody was found who sets it for a Kong.
- Requests 1A and 2C: no place asks for them with a constant (all calls of $B8D8BE and of $B8D8BA for other banks searched). Three places hand on a number they were given ($B3A604, $BEC4BA, $BEC4F2): not followed. Button sets 1B and 1C: nobody found.
- $B8957C: empty. $B8A984: sets a state that its caller overwrites at once. $B8874D: four `nop`.

## Checked by
All of it on 2026-12-24 after 19:04, with the repaired random buttons (docs/TRAPS.md; before that the Kong hardly walked in these plays).

| what | last line, as printed |
|---|---|
| `tools/ccheck.py player --levels all --force 8 -v` | player: 175 PASS, 124 FORCED, 14 WEAK, 3 FAIL, 8 NODATA of 324 routines; 145 runs, 2 broken; 4772750 comparisons; 7310 of 7353 instructions run |
| ... `--force 1 --fuzz 6 --replays` (65 recordings) | player: 97 PASS, 193 FORCED, 7 WEAK, 0 FAIL, 27 NODATA of 324 routines; 65 runs, 0 broken; 513325 comparisons; 7080 of 7353 instructions run |
| `tools/playcheck.py --only player --levels all --seeds 1-3` | 427 of 433 plays identical, 171300 fingerprints, 1449932 calls of C. The 6 (level 6 seeds 1, 2; 191 seeds 2, 3; 30 and 190 seed 3) end in the original alone: `stp` at $B4B31A |
| `tools/results.py player` | results: 0 of 324 routines with a register or flag that callers read and the NATIVE line does not name; not followed: 63 calls and 600 jumps through pointers |
| `tools/ccov.py show` | ccov: 0 of 2823 lines never run in a comparison |

Calls that the game itself makes were compared for 201 of the 324 routines in levels and recordings, for 287 together with 25 groups of situations made by hand (a Kong is put into a state, or a request is filed, in a running level; 0 FAIL).
Only with invented calls: won_on_ground, throw_off, drop_carried_far, animal_cry, sink_deadly_ground, lose_animal, swap_speeds, event_call_far, start_squawks, state_fly_free, fast_wings, climb_to_shoulders, come_up_shoulders, start_leaving_far, go_dark, jump_off_rope, state_rope_drop, free_partner, start_tag_arc, state_honey_jump, state_squawks_land, state_ride_thrown, state_shot_fall, state_cheer_come, state_ride_jump_60, state_launch_62, state_rope_drop_wait, state_71, state_73, state_79, give_prize_far, state_7c, set_swim_gravity, find_rope_end, keep_carried_far, go_absent, action_select.

**The three FAILs:** no call of the game itself differs; each was looked at with the invented state printed.
- action_down $B8BAD6 (level 140): the bank of the map ($9A) was invented as $80. The original then reads the map from the stack page. The actions run as the original's code here, so the limit in c/map_terrain.c does not catch it. An `ASSUME` about $9A
  was tried and taken out: the cabins (levels $05, $1B, $22, $A8: bank 0, ground routine $C397, which looks at nothing) and the shop scenes have other values, and real calls broke it.
- run_kong2 $B89670 (level 185): Kong 1 as the object of Kong 2's routine, in state 74, and an invented pointer $075F. step_wake_boss() (c/loader_scene.c) writes through it without asking whether it is an object.
- event_hit $B88CA3 (level 167): "more answers of the sound CPU than can be kept at $B58205". This is the original's own run in the checker, before the C is called. It waits for the sound CPU for ever. It is gone without invented calls
  before (NATIVE_FUZZ=0) and with another NATIVE_SEED; the real call is equal then. The same with level 13 seed 2. The checker stops comparing that routine for the rest of the run.

**Broken runs:** `stp` at $B4B31A (levels 6 and 191; situation ev5 in level 24) and `brk` at $5C5C96 (situation "rest", level 9 seed 2, requests that were filed by hand): the original alone (NATIVE=0) stops there, too.

**Limits on invented values** (`ASSUME`; a call of the game that broke one would be a FAIL, and none did):
- Animations and scenes are called as C (c/anim.c, c/loader_scene.c). Those functions know which places are part of a script, which routines a script may name (K_ANIM_CODE, $0E20 and $0E7E) and which steps a scene has. With any other address the original
  jumps to code that is none, and what that does depends on registers and on the stack.
- Pictures are below $9400 (c/player_ext.h; the largest in any script is $3510). From there on the look into the box table at $BCB600 leaves bank $BC and reads the mirror of the memory, the stack page included, where the original's return addresses lie, which
  the C does not have.

**Faults that only invented values showed** (2026-12-24): state 12 (out of a barrel) took the touch flags of the Kong whose turn it is; the original takes the active one's when the partner sits on the shoulders ($B89DF7). keep_beside_carrier read with data bank $B8; it is $B5
when at_honey_wall() has looked at the map. The first had been put down to invented animation addresses, together with FAILs that really came from there: each FAIL needs its own look (NATIVE_STATE=1).

**Shown that the check can fail:** in each file constants were spoiled and gave FAIL: fall_off 0100 -> 0101, water_zone -20 -> -19 (player.c); put_down FA00 -> FA01 (player_event.c); fast_wings 19 -> 18, press_roll_down 0100 -> 0101 (player_state.c).
Two of the first attempts (water boundary, slope 6) were not noticed with levels 3 and 10 alone; `--fuzz 60` or `--levels spread` finds them.

**Lines of the C that no comparison has run** (`tools/ccov.py`):
none ("ccov: 0 of 2823 lines never run in a comparison"). Four places only run in situations made by hand, because no play and no recording gets there: the end of an upright rope taken from below and the change to the rope beside (look_for_rope, state_rope_2;
placed on ropes of levels 181 and 47), the second Kong set free while the first one is turned into an animal (free_partner), the goal while WorldFlags bit 2 is clear, with the short jingle (event_goal).

## Open
- States 04, 0F, 20, 2D, 3C, 3F, 62, 70, 71, 73-75, 79, 7C: when the game uses them.
- $0D54 (compared with 0; the height of deadly ground, probably), $0D56, $0919, $08B6, $0915.
- State flags 0008 and 0200.
- $1C (compared with 03, 0D, 1F): probably the kind of scenery.
- Why the Kong hangs at pixel 3 or $1F of a rope: probably two kinds of rope tiles.

The lead's check (2026-12-24): four planted faults, levels 3 and 20, seed 77: two noticed; not noticed: the request in state_thrown_landed ($B8A085) and the distance in near_the_active_one ($B8A4B1). Both were read against the
listing and are equal to it. All published C, levels 99, 20, 3 and attract, seed 77: 4 of 4 plays identical.
