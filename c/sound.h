#ifndef SOUND_H
#define SOUND_H
#include "game.h"
/* what the main CPU remembers about the sound CPU. Names, evidence: docs/sound.md */
#define ApuHandshake     W8(0x0000)    /* number of the next message; the sound CPU answers a message by returning its number */
#define ApuNewSampleAt   W16(0x0002)   /* sound memory: where the next entries of the sample table go */
#define ApuSongSamples   W16(0x0004)   /* ... where a song's own entries start, behind the ones that always stay */
#define ApuNewDataAt     W16(0x0006)   /* sound memory: where the next sample goes */
#define ApuSongData      W16(0x0008)   /* ... where a song's own samples start */
#define ApuNewSampleNo   W16(0x000A)   /* number the next sample gets */
#define ApuSongSampleNo  W16(0x000C)
#define SampleList       W16(0x000E)   /* 24-bit address of a list of samples (words, ends with $FFFF) */
#define SampleListBank   W16(0x0010)
#define SongNumber       W16(0x001C)
#define MonoSound        W16(0x001E)   /* 1 after the start: mono; 0 stereo */
#define SENT_ON_VOICE(v) W8(0x0619 + (v))   /* effect sent last for each of the 8 voices */
#define ReservedVoices   W8(0x0621)    /* a bit for each voice that a PlayEffect holds: queued effects keep off it */
#define EFFECT_QUEUE(i)  W16(0x0622 + (i))  /* 8 words, i even: voice << 8 | effect; $8000 = play even on a reserved voice; 0 = free */
#define QueueRead        W16(0x0632)   /* 0-14 */
#define QueueWrite       W16(0x0634)   /* the slot filled last */
#define QueueSentFrame   W16(0x0636)   /* FrameCounter when something was sent last: at most one effect in a frame */

void send_to_apu(u8 command, u8 value);
void upload_to_apu(u32 from, u16 to, u16 words);
void play_effect(u16 voice_and_effect);
void queue_effect(u16 voice_and_effect);
void run_effect_queue(void);
void load_song(u16 song);
void start_song(void);
void play_song(u16 song);
void play_song_part(u16 song, u8 part);
void change_song_part(u8 part);
void set_sound_pitch(u8 pitch);
void set_sound_volume(u8 percent);
#endif
