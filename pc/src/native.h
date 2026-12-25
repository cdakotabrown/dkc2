/* Readable C in place of the original's routines (c/, docs/PORT.md), and the comparison of the two while the game runs (native.c). */
#ifndef NATIVE_H
#define NATIVE_H
#include <stdint.h>
typedef struct { uint32_t addr; const char *name, *file; void (*fn)(void); uint8_t ret; uint16_t results; uint8_t m8, x8; } Native;
extern const Native native_table[];         /* generated: build/pc/gen/native_table.c, sorted by address */
extern const int native_count;
enum { NATIVE_OFF, NATIVE_ON, NATIVE_CHECK, NATIVE_WATCH /* inside a comparison: the C runs, only leaving places are looked for */ };
void native_init(void);                     /* NATIVE=0|1|check, NATIVE_ONLY=file or name, NATIVE_SAMPLES, NATIVE_FUZZ, NATIVE_SEED (environment) */
void native_report(void);
void native_force(void);                    /* NATIVE_FORCE=n: at a frame's end; invented calls of routines met less than n times */
/* the bus tells the check what the original read and what either side wrote to the hardware */
extern int bus_watch;                       /* 1 = note reads of WRAM, 2 = note writes to registers, 4 = no write reaches the sound CPU, 8 = its answers are repeated */
void bus_note_read(uint32_t addr);
void bus_note_write(uint32_t addr, uint8_t v);
int bus_joy_read(void);                     /* a read of JOY1L: 1 = the comparison has dealt with it (the pads are in snes.joy), 0 = as without it */
int bus_port_read(uint8_t *v, int have);    /* have: note an answer of the sound CPU; else 1 = here is the one to repeat */
#endif
