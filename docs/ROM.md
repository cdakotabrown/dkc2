# The cartridge

| | | source |
|---|---|---|
| title in the header | DIDDY'S KONG QUEST | tools/rominfo.py |
| game code, maker, version | ADNE, "01" (extended header), 1 (V1.1) | header |
| region, year | USA, NTSC; 1995 (from the project's brief) | header |
| size | 4,194,304 bytes; the user's file had a 512-byte copier header, removed | file |
| SHA-1 | `69d0f91bfd05837b44023e33a6699aa28fca19cb` | sha1sum |
| checksum | $9860, valid | rominfo.py |
| mapping, speed | HiROM, FastROM (map mode $31) | header, Mesen2 |
| chips | none | header, Mesen2 |
| SRAM, battery | 2 KiB at $20-$3F/$A0-$BF:6000-7FFF, battery | header, the reset code |
| vectors | reset $83F7, NMI $F3BD (to $80F3C1), IRQ $F3F9 (sei, rti) | header |
| wait for the next frame | 13 `wai`, main one $808652; each frame's logic runs inside the NMI and resets the stack | docs/kernel.md |
| code in RAM | none seen | tools/lua/ram_exec.lua, 9000 frames of play and demonstrations |
| BG modes | 1 (levels), 0, 3, 5 (hi-res, title), 7 (logo), 9 (mode 1 with BG3 in front) | tools/lua/modes.lua |
| HDMA, IRQ | channels 1-4, to $2105, $2131, $212D, $210E among others; the timer IRQ is never used as one, but it is left on ($4200 = $B1) on the title, where it ends every `wai` | modes.lua, docs/TRAPS.md |
| sound | loader $B58213; program from $EE0088 to sound RAM $0560, $67F bytes; driver family not analysed | disassembly |
| code | 62,977 instructions, 146,924 bytes decoded (2026-12-23), in banks $80 $B3 $B4 $B5 $B8 $B9 $BA $BB $BC $BE | make disasm |

## What fits the method
No chip, no code in RAM, one clear end of a frame's logic, input at one place. Disassembly, recompiler, runtime and lockstep of the earlier projects work here.

## What needed extra work
- Logic runs in the NMI handler and never returns from it: the runtime enters handlers with real return addresses.
- `wai` ended by a masked IRQ. The serial pad port ($4016/$4017) is read to recognise a pad.
- Hi-res (mode 5), mode 3 and mode 7 pictures: the runtime's renderer did not have them.
- Many tables of code addresses (object routines, 200 entries of 4 bytes at $B38348; player states in bank $B8).

## Results of the tool checks
`make`: `OK: build/game.sfc matches`. Two runs of the emulator with the same input: the same memory (`0561B0FE` at frame 1000, twice); other input: other memory.
