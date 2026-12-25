/* The main CPU's side of the sound, $B58000-$B5848F: sending programs, songs, samples and commands to the sound CPU. docs/sound.md
 *
 * Every message is one 16-bit word in APUIO1/2 and a running number in APUIO0. The sound CPU gives the number back when it has taken the word, so the
 * wait before a message is for the answer to the one before. The routines spin in these waits: a sound CPU that does not answer stops the game. */
#include "game.h"
#include "sound.h"

enum { APUIO0 = 0x2140, APUIO1 = 0x2141, APUIO2 = 0x2142 };

enum {                                          /* commands to the running sound program: APUIO1 = command, APUIO2 = value */
    CMD_MONO    = 0xFA,                         /* 1: both sides get the mean of left and right */
    CMD_PART    = 0xFB,                         /* fade out, then play tune <value> of the loaded song */
    CMD_PITCH   = 0xFC,                         /* signed, times 8: added to the pitch of the effect on voice 5 */
    CMD_VOLUME  = 0xFD,                         /* the volume that voice 5 has now, times this percentage */
    CMD_START   = 0xFE,                         /* the tune begins to run */
    CMD_LOADER  = 0xFF,                         /* 0 = silence, and back to the loader */
};                                              /* below $80: an effect; the value is its voice */

enum {
    SOUND_PROGRAM       = 0xEE0088,             /* $67F words for $0560 */
    SOUND_PROGRAM_WORDS = 0x067F,
    SOUND_PROGRAM_AT    = 0x0560,               /* the first $100 bytes are data: 256 numbers, sample number in the game -> number in the sample table */
    SOUND_ENTRY         = 0x0672,
    SOUND_LOADER        = 0xEE0000,             /* $88 bytes for $04D8 */
    SAMPLE_POINTERS     = 0xEE0D86,             /* 24 bits for each sample of the game: loop offset, size in bytes, data */
    SONGS               = 0xEE1086,             /* 6 bytes for each song: 24 bits its data, 24 bits its list of samples */
    SONG_EFFECTS        = 0xEE117B,             /* 24 bits for each song: the effects that can be heard with it */
    COMMON_SAMPLES      = 0xEE11F9,             /* list of samples that stay loaded */
    COMMON_EFFECTS      = 0xF2E730,
    SAMPLE_TABLE_AT     = 0x3100,               /* in sound memory: the S-DSP's sample directory */
    SAMPLES_AT          = 0x3400,
    TABLE_BUFFER        = 0x2200,               /* in $7E */
    VOICE_BITS          = 0x80CD,               /* 1, 2, 4 ... 128, in this bank */
};

/* rd8, not regr8: it lets the console's clock go on. The sound CPU runs by that clock and would never answer otherwise. */
static u8 port(u16 r) { return rd8(r); }
static void wait_for_apu(void) { while (port(APUIO0) != ApuHandshake) ; }

/* $B581FB */
void send_to_apu(u8 command, u8 value)
{
    wait_for_apu();
    reg16(APUIO1, command | value << 8);
    reg8(APUIO0, ++ApuHandshake);
}
NATIVE(0xB581FB, send_to_apu, RTS, X) { send_to_apu(cpu.x, cpu.x >> 8); cpu.x = ApuHandshake; cpu.m = cpu.xf = 0; }

/* ---- blocks ---------------------------------------------------------------------------------------------- */

/* $B5840D: words from anywhere to the sound CPU's memory, for its loader. No words at all: the loader jumps to the address.
 * Leaves its pointer in $32-$34 (moved on by whole pages), $35 the target, $37 0 and $39 the number of words. */
void upload_to_apu(u32 from, u16 to, u16 words)
{
    W16(0x35) = to;
    W16(0x37) = 0;
    W16(0x39) = words;
    send_to_apu(to, to >> 8);
    send_to_apu(words, words >> 8);
    for (u32 i = 0; i < words; i++) {
        u16 word = mem16(from + 2 * i);
        send_to_apu(word, word >> 8);
    }
    from += words / 128 * 256;
    W16(0x32) = from;
    W8(0x34) = from >> 16;
}
static u32 upload_source(void) { return W16(0x32) | (u32)W8(0x34) << 16; }
static void set_upload_source(u32 from) { W16(0x32) = from; W16(0x34) = from >> 16; }

NATIVE(0xB5840D, upload_to_apu, RTS, A)
{
    u16 words = W16(0x37);
    upload_to_apu(upload_source(), W16(0x35), words);
    cpu.xf = 0;
    cpu.a = words * 2;
}

/* $B583FB: a block that brings its target and its size (in words) along */
static void upload_block(u32 block)
{
    ASSUME((block & 0xFFFF) < 0xFFFC);          /* the head of a block never lies across the end of a bank */
    set_upload_source(block + 4);
    upload_to_apu(block + 4, mem16(block), mem16(block + 2));
}
NATIVE(0xB583FB, upload_block, RTS, 0) { upload_block(upload_source()); cpu.xf = 0; }

/* $B581AC */
static void start_sound_program(void) { upload_to_apu(upload_source(), SOUND_ENTRY, 0); }
NATIVE(0xB581AC, start_sound_program, RTS, 0) { start_sound_program(); cpu.xf = 0; }

/* $B581B7: the same with another entry, $06E3. Nothing calls it, and what the sound program has there is not known. */
static void start_sound_program_at_6e3(void) { upload_to_apu(upload_source(), 0x06E3, 0); }
NATIVE(0xB581B7, start_sound_program_at_6e3, RTS, 0) { start_sound_program_at_6e3(); cpu.xf = 0; }

/* $B58213: the console's own start program in the sound CPU ($BBAA = ready) takes the first bytes: a better loader */
static void upload_sound_loader(void)
{
    enum { LOADER_AT = 0x04D8, LOADER_BYTES = 0x88 };
    for (;;) {                                  /* low byte first */
        u8 low = port(APUIO0);
        if ((low | port(APUIO1) << 8) == 0xBBAA) break;
    }
    reg16(APUIO2, LOADER_AT);
    reg16(APUIO0, 0x01CC);                      /* $CC = begin, 1 = data follow */
    while (port(APUIO0) != 0xCC) ;
    for (u8 i = 0; i < LOADER_BYTES; i++) {
        reg8(APUIO1, rom8(SOUND_LOADER + i));
        reg8(APUIO0, i);
        while (port(APUIO0) != i) ;
    }
    reg16(APUIO0, LOADER_BYTES + 1);            /* a number skipped and a 0: jump to it */
    while (port(APUIO0) != LOADER_BYTES + 1) ;
    W16(0x00) = 0;
    MonoSound = 1;
}
NATIVE(0xB58213, upload_sound_loader, RTS, 0) { upload_sound_loader(); cpu.m = cpu.xf = 0; }

/* $B5828F */
static void upload_sound_program(void)
{
    set_upload_source(SOUND_PROGRAM);
    upload_to_apu(SOUND_PROGRAM, SOUND_PROGRAM_AT, SOUND_PROGRAM_WORDS);
}
NATIVE(0xB5828F, upload_sound_program, RTS, 0) { upload_sound_program(); cpu.m = cpu.xf = 0; }

/* ---- samples --------------------------------------------------------------------------------------------- */

/* In the ROM: +0 loop point from the start, +2 size, both in bytes, then the S-DSP's own format */
static u32 sample_address(u16 sample)
{
    ASSUME(sample < 0x100);                     /* the table of numbers has 256 bytes */
    return rom24(SAMPLE_POINTERS + 3 * sample);
}

/* the running numbers of the samples of a list; returns where the list ends */
static u32 number_samples(u32 list)
{
    for (; mem16(list) != 0xFFFF; list += 2) {
        ASSUME(mem16(list) < 0x100);
        W8(TABLE_BUFFER + mem16(list)) = ApuNewSampleNo++;
    }
    return list;
}

/* $B582D1: loads the samples of the list at SampleList behind what is there: first the sample table (it always sends all up to its end),
 * then for a song's list the table that gives each sample its number, then the samples themselves. */
static void upload_samples(void)
{
    const u32 list = SampleList | (u32)(SampleListBank & 0xFF) << 16;
    const bool common = SampleList == (COMMON_SAMPLES & 0xFFFF) && SampleListBank == COMMON_SAMPLES >> 16;
    const u16 table_at = ApuNewSampleAt, first_data_at = ApuNewDataAt;
    u16 last_sample = W16(0x3C);

    W16(0x3A) = 0;
    u32 buffer = TABLE_BUFFER;
    for (u32 p = list; mem16(p) != 0xFFFF; p += 2, buffer += 4) {
        last_sample = mem16(p);
        u32 head = sample_address(last_sample);
        W16(buffer) = ApuNewDataAt;
        W16(buffer + 2) = ApuNewDataAt + mem16(head);
        ApuNewSampleAt += 4;
        ApuNewDataAt += mem16(head + 2);
    }
    upload_to_apu(0x7E0000 + TABLE_BUFFER, table_at, (u16)(SAMPLES_AT - table_at + 1) / 2);

    ApuNewSampleNo = 0;                         /* the common samples have the numbers from 0 on, in every list again */
    u32 end = COMMON_SAMPLES;
    if (!common) {
        number_samples(COMMON_SAMPLES);
        end = number_samples(list);
        upload_to_apu(0x7E0000 + TABLE_BUFFER, SOUND_PROGRAM_AT, 0x80);
    }

    ApuNewDataAt = first_data_at;
    u32 p = list;
    for (; mem16(p) != 0xFFFF; p += 2) {
        u32 head = sample_address(mem16(p));
        u16 size = mem16(head + 2), to = ApuNewDataAt;
        ApuNewDataAt += size;
        upload_to_apu(head + 4, to, (u16)(size + 1) / 2);
    }
    SampleList = p;                             /* the list is used up */
    W16(0x3C) = last_sample; W16(0x3E) = end; W16(0x40) = common ? COMMON_SAMPLES >> 16 : SampleListBank;      /* scratch */
    W16(0x42) = table_at; W16(0x44) = first_data_at;
}
NATIVE(0xB582D1, upload_samples, RTS, 0) { upload_samples(); cpu.xf = 0; }

/* $B582A9: the samples that stay loaded (effects). Remembers where a song's own ones begin. */
static void upload_common_samples(void)
{
    SampleList = COMMON_SAMPLES & 0xFFFF;
    SampleListBank = COMMON_SAMPLES >> 16;
    ApuNewSampleAt = SAMPLE_TABLE_AT;
    ApuNewDataAt = SAMPLES_AT;
    upload_samples();
    ApuSongSamples = ApuNewSampleAt;
    ApuSongData = ApuNewDataAt;
    ApuSongSampleNo = ApuNewSampleNo;           /* always 0: upload_samples counts a song's list only */
}
NATIVE(0xB582A9, upload_common_samples, RTS, 0) { upload_common_samples(); cpu.xf = 0; }

/* ---- songs ----------------------------------------------------------------------------------------------- */

static u16 song_number(void)
{
    ASSUME(SongNumber < 41);                    /* the size of the table SONG_EFFECTS */
    return SongNumber;
}

/* $B58469: over the samples of the song before */
static void upload_song_samples(void)
{
    u32 list = SONGS + 6 * song_number() + 3;
    SampleList = rom16(list);
    SampleListBank = rom16(list + 2);           /* with a byte of the next entry above it */
    ApuNewSampleAt = ApuSongSamples;
    ApuNewDataAt = ApuSongData;
    ApuNewSampleNo = ApuSongSampleNo;
    upload_samples();
}
NATIVE(0xB58469, upload_song_samples, RTS, 0) { upload_song_samples(); cpu.xf = 0; }

/* $B5825C */
static void upload_song_data(void) { upload_block(rom24(SONGS + 6 * song_number())); }
NATIVE(0xB5825C, upload_song_data, RTS, 0) { upload_song_data(); cpu.xf = 0; }

/* $B58277: effects that belong to the kind of level */
static void upload_song_effects(void) { upload_block(rom24(SONG_EFFECTS + 3 * song_number())); }
NATIVE(0xB58277, upload_song_effects, RTS, 0) { upload_song_effects(); cpu.xf = 0; }

/* $B58191: everything that stays in the sound CPU's memory; it is left waiting, without a tune */
static void init_sound(void)
{
    upload_sound_loader();
    upload_sound_program();
    upload_common_samples();
    upload_block(COMMON_EFFECTS);
    start_sound_program();
}
NATIVE(0xB58191, init_sound, RTS, 0) { init_sound(); cpu.m = cpu.xf = 0; }
NATIVE(0xB58000, init_sound_far, RTL, 0) { init_sound(); cpu.m = cpu.xf = 0; }

/* $B580D5: silence, and the song into the sound CPU's memory. It is heard after start_song. */
void load_song(u16 song)
{
    SongNumber = song;
    send_to_apu(CMD_LOADER, 0);
    upload_song_samples();
    upload_song_data();
    upload_song_effects();
    start_sound_program();
}
NATIVE(0xB58006, load_song, RTL, 0) { load_song(cpu.a); cpu.xf = 0; }

/* $B5816D: nothing waits, no voice is reserved. The note of voice 0's last effect stays: the original clears $061A-$0631. */
static void reset_effects(void)
{
    for (int i = 0x061A; i < 0x0632; i++) W8(i) = 0;
    QueueWrite = 0;
    QueueSentFrame = 0;
    QueueRead = 2;                              /* the first effect goes into the slot behind QueueWrite */
    W16(0x19B0) = 0;                            /* the engine's noise ($BED2DC) is not running */
}
NATIVE(0xB5816D, reset_effects, RTS, 0) { reset_effects(); }

static void start_tune(void)
{
    ASSUME(MonoSound <= 1);                     /* written at $B58257 (1) and $80AADD (exclusive or 1), nowhere else */
    send_to_apu(CMD_START, 0);
    send_to_apu(CMD_MONO, MonoSound);
}

/* $B580EE */
void start_song(void)
{
    reset_effects();
    start_tune();
}
NATIVE(0xB58009, start_song, RTL, 0) { start_song(); cpu.xf = 0; }

/* $B58106 */
void play_song(u16 song)
{
    load_song(song);                            /* the original has the same calls here once more */
    start_song();
}
NATIVE(0xB5800C, play_song, RTL, 0) { play_song(cpu.a); cpu.xf = 0; }

/* $B581DB: another tune of the song that is loaded */
void change_song_part(u8 part)
{
    send_to_apu(CMD_PART, part);
    start_tune();
}
NATIVE(0xB58018, change_song_part, RTL, 0) { change_song_part(cpu.a); cpu.xf = 0; }

/* $B58132 */
void play_song_part(u16 song, u8 part)
{
    load_song(song);
    reset_effects();
    change_song_part(part);
}
NATIVE(0xB5800F, play_song_part, RTL, 0) { play_song_part(cpu.a & 0xFF, cpu.a >> 8); cpu.xf = 0; }

/* ---- effects --------------------------------------------------------------------------------------------- */

/* $B581C2, $B581CE: change the effect that sounds on voice 5 (engines, the wind) */
void set_sound_pitch(u8 pitch) { send_to_apu(CMD_PITCH, pitch); }
NATIVE(0xB5801B, set_sound_pitch, RTL, 0) { set_sound_pitch(cpu.a); cpu.xf = 0; }
void set_sound_volume(u8 percent) { send_to_apu(CMD_VOLUME, percent); }
NATIVE(0xB58012, set_sound_volume, RTL, 0) { set_sound_volume(cpu.a); cpu.xf = 0; }

/* $B58015, $B58024: two entries that nothing calls. The first is empty (its jump leads to an `rtl`). The second sends an effect to voice 5 without
 * noting it anywhere: what set_sound_pitch() and set_sound_volume() change later. */
static void unused_sound_entry(void) { }
NATIVE(0xB58015, unused_sound_entry, RTL, 0) { unused_sound_entry(); }
static void play_on_voice_5(u16 effect) { send_to_apu(effect, effect >> 8 | 5); }
NATIVE(0xB58024, play_on_voice_5, RTL, 0) { play_on_voice_5(cpu.a); cpu.m = cpu.xf = 0; }

/* $B580A9: at once. The voice is reserved until effect 0 is sent to it.
 * Bug of the original: the bits come from the bank of whoever calls, and banks other than $B5 have other bytes at $80CD. */
void play_effect(u16 voice_and_effect)
{
    u8 voice = voice_and_effect >> 8 & 15, effect = voice_and_effect;
    u8 bit = mem8((u32)cpu.db << 16 | (VOICE_BITS + voice));
    SENT_ON_VOICE(voice) = effect;
    if (effect) ReservedVoices |= bit;
    else ReservedVoices &= ~bit;
    send_to_apu(SENT_ON_VOICE(voice), voice);
}
NATIVE(0xB58021, play_effect, RTL, X) { play_effect(cpu.a); cpu.x = ApuHandshake; cpu.m = cpu.xf = 0; }

static bool voice_reserved(u8 voice) { return ReservedVoices & rom8(0xB50000 + VOICE_BITS + voice); }

/* $B58088: on a voice that is reserved it is played on voice 4 instead, or not at all */
static void play_effect_if_free(u16 voice_and_effect)
{
    u8 voice = voice_and_effect >> 8, effect = voice_and_effect;
    if (voice_reserved(voice)) {
        voice = 4;
        if (voice_reserved(voice)) return;
    }
    SENT_ON_VOICE(voice) = effect;
    send_to_apu(effect, voice);
}
NATIVE(0xB58088, play_effect_if_free, RTS, 0) { play_effect_if_free(cpu.a); cpu.m = cpu.xf = 0; }

/* $B58030: puts an effect into the queue. The same as the last one, or no room: nothing happens. */
void queue_effect(u16 voice_and_effect)
{
    ASSUME(QueueWrite <= 14);                   /* set only here and in reset_effects */
    if (EFFECT_QUEUE(QueueWrite) == voice_and_effect) return;
    u16 next = (QueueWrite + 2) & 14;
    if (EFFECT_QUEUE(next)) return;
    EFFECT_QUEUE(next) = voice_and_effect;
    QueueWrite = next;
}
NATIVE(0xB58003, queue_effect, RTL, A | Y | C)          /* Y is kept; A too, but when there is no room it is the effect that waits there */
{
    u16 effect = cpu.a, last = EFFECT_QUEUE(QueueWrite), next = EFFECT_QUEUE((QueueWrite + 2) & 14);
    queue_effect(effect);
    if (effect != last && next) cpu.a = next;
    cpu.c = effect >= last;
}

/* $B58053: sends one effect of the queue; not in a frame in which something was sent already */
void run_effect_queue(void)
{
    ASSUME(QueueRead <= 14);
    if (QueueSentFrame == FrameCounter) return;
    u16 effect = EFFECT_QUEUE(QueueRead);
    if (!effect) return;
    EFFECT_QUEUE(QueueRead) = 0;
    if (effect & 0x8000) {
        u8 caller = cpu.db;
        cpu.db = 0xB5;
        play_effect(effect & 0x7FFF);
        cpu.db = caller;
    } else play_effect_if_free(effect);
    QueueRead = (QueueRead + 2) & 14;
    QueueSentFrame = FrameCounter;
}
NATIVE(0xB5801E, run_effect_queue, RTL, A)
{
    run_effect_queue();
    cpu.a = QueueSentFrame == FrameCounter ? FrameCounter : 0;      /* 0: nothing waits */
    cpu.m = cpu.xf = 0;
}
