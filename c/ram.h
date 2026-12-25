/* Names of the global memory. Evidence and units: docs/kernel.md. Fields of objects: c/object.h. An area adds its own names in c/<area>.h. */
#ifndef RAM_H
#define RAM_H
/* direct page */
#define FrameRoutine     W16(0x0020)   /* what the NMI jumps to: the frame's code, or LOGIC_RUNNING while a frame is still being worked on */
#define LogicRunning     0xF3E6        /* ... : only restores the brightness; a late frame is a repeated picture */
#define ModeRoutine      W16(0x0024)   /* bank $80: what a frame does in the present mode (title, map, level, ...) */
#define FrameCounter     W16(0x002A)
#define Random0          W16(0x002E)
#define Random1          W16(0x0030)
#define Tmp32            W16(0x0032)   /* $32-$4F: scratch of whoever runs */
#define Tmp34            W16(0x0034)
#define CurObject        W16(0x0064)   /* object being run: its address */
#define OamPos           W16(0x0070)   /* next free sprite in OamBuffer, as an address ($0200-$0400) */
#define UploadProgram    W16(0x0094)   /* index into the table at $80B6C1: what is sent to VRAM in vblank */
#define LevelProgram     W16(0x0096)   /* index into the table at $80D411: what a level's frame runs */
#define LevelNumber      W16(0x00D3)
#define PlayTimeLo       W16(0x00D5)   /* frames played, 32 bits: $D5 low, $D7 high */
#define PlayTimeHi       W16(0x00D7)
/* bank 0 */
#define OAM_BUFFER       0x0200        /* 128 sprites of 4 bytes, then 32 bytes of high bits at $0400 */
#define PadHeld1         W16(0x0502)   /* as in $4218: B Y Select Start Up Down Left Right A X L R */
#define PadHeld2         W16(0x0504)
#define PadPressed1      W16(0x0506)   /* new in this frame */
#define PadPressed2      W16(0x0508)
#define PadReleased1     W16(0x050A)
#define PadReleased2     W16(0x050C)
#define PadHeld          W16(0x050E)   /* of the one whose turn it is */
#define PadPressed       W16(0x0510)
#define Brightness       W8(0x0512)    /* for INIDISP: 0-15, bit 7 = picture off */
#define FadeStep         W8(0x0513)    /* 0 = no fade; n = one step brighter every n frames; $80 | n = darker */
#define FadeCount        W8(0x0514)
#define ActiveKong       W16(0x0593)   /* object of the one who is played ($0DE2 or $0E40) */
#define ActiveKongState  W16(0x0595)   /* ... and more about them ($16B2 or $16D8) */
#define OtherKong        W16(0x0597)
#define OtherKongState   W16(0x0599)
#define DemoMode         W16(0x05FB)   /* 0 = played, 1 = demonstration, 2 = recording (left over from development) */
#define TwoPlayerMode    W16(0x060D)   /* 0 = one player, 1 = the pad belongs to the active Kong (team), 2 = contest */
#define TwoPlayerTurn    W16(0x060F)   /* contest: whose turn */
#define ActiveKongNumber W16(0x08A2)   /* 1 or 2: ActiveKongIndex + 1 */
#define ActiveKongIndex  W16(0x08A4)   /* 0 = Diddy, 1 = Dixie (probably) */
#endif
