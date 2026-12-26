/* The forms of the asset files, see assets_forms.h: *.bin as it is, *.wav here, the others in assets_pictures.c, assets_tiles.c, assets_text.c. WAV after umihara-kawase/pc/assets_files.c and assets_sound.c (same author). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"

/* ---- memory ---- */
void bytes_add(Bytes *b, const void *data, size_t size) {
    if (b->bad || !size) return;
    if (b->size + size > b->room) {
        size_t room = (b->size + size) * 2 + 64;
        uint8_t *more = realloc(b->data, room);
        if (!more) { b->bad = true; return; }
        b->data = more; b->room = room;
    }
    if (data) memcpy(b->data + b->size, data, size); else memset(b->data + b->size, 0, size);
    b->size += size;
}
void bytes_u8(Bytes *b, unsigned v) { uint8_t c = (uint8_t)v; bytes_add(b, &c, 1); }
void bytes_u16(Bytes *b, unsigned v) { bytes_u8(b, v); bytes_u8(b, v >> 8); }
void bytes_u32(Bytes *b, uint32_t v) { bytes_u16(b, v); bytes_u16(b, v >> 16); }
void bytes_text(Bytes *b, const char *format, ...) {
    char s[512];
    va_list a;
    va_start(a, format);
    int n = vsnprintf(s, sizeof s, format, a);
    va_end(a);
    if (n < 0 || n >= (int)sizeof s) b->bad = true; else bytes_add(b, s, (size_t)n);
}
void bytes_free(Bytes *b) { free(b->data); *b = (Bytes){ 0 }; }

static unsigned get16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | (uint32_t)get16(p + 2) << 16; }

/* ---- samples: WAV ----
 * In the ROM: where the loop begins (bytes), size (bytes), then the sound chip's own form: 9 bytes for 16 samples, { shift << 4 | filter << 2 | loops << 1 | last },
 * then 4 bits each. The size is even, so there may be a byte too many behind the last block.
 * The WAV file holds the sound to listen to, and in a chunk of its own, "brr ", the bytes of the ROM: several of them can give the same sound. When a file is read, the
 * sound is made from them again and has to be the one in the file. */
enum { RATE = 32000 };                                /* the sound chip's; a note of the pitch "as it is" (docs/sound.md) sounds like the file */

static int brr_step(int nibble, int shift, int filter, int old, int older) {
    int v = shift <= 12 ? (nibble * (1 << shift)) >> 1 : nibble < 0 ? -2048 : 0;
    if (filter == 1) v += old + (-old >> 4);
    if (filter == 2) v += old * 2 + (-old * 3 >> 5) - older + (older >> 4);
    if (filter == 3) v += old * 2 + (-old * 13 >> 6) - older + (older * 3 >> 4);
    v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
    return (int16_t)(uint16_t)(v * 2) >> 1;
}
static void tag(Bytes *b, const char *name, uint32_t size) { bytes_add(b, name, 4); bytes_u32(b, size); }
static bool wave_write(const uint8_t *raw, size_t size, Bytes *out) {
    if (size < 4 + 9 || get16(raw + 2) != size - 4) return false;
    const uint8_t *brr = raw + 4;
    uint32_t blocks = 0, all = (uint32_t)(size - 4) / 9, loop = get16(raw);
    while (blocks < all && !(brr[9 * blocks++] & 1)) { }     /* up to the block that says it is the last */
    uint32_t count = blocks * 16, data = count * 2;
    bool loops = brr[9 * (blocks - 1)] & 2 && loop % 9 == 0 && loop / 9 < blocks;
    tag(out, "RIFF", (uint32_t)(4 + 24 + 8 + data + (loops ? 8 + 60 : 0) + 8 + size + (size & 1)));
    bytes_add(out, "WAVE", 4);
    tag(out, "fmt ", 16);
    bytes_u16(out, 1); bytes_u16(out, 1); bytes_u32(out, RATE); bytes_u32(out, RATE * 2); bytes_u16(out, 2); bytes_u16(out, 16);
    tag(out, "data", data);
    int old = 0, older = 0;
    for (uint32_t b = 0; b < blocks; b++)
        for (int i = 0; i < 16; i++) {
            int two = brr[9 * b + 1 + i / 2], nibble = i & 1 ? two & 15 : two >> 4, v = brr_step((nibble ^ 8) - 8, brr[9 * b] >> 4, brr[9 * b] >> 2 & 3, old, older);
            older = old; old = v;
            bytes_u16(out, (unsigned)(v * 2) & 0xFFFF);
        }
    if (loops) {
        const uint32_t s[15] = { 0, 0, 1000000000u / RATE, 60, 0, 0, 0, 1, 0,   0, 0, loop / 9 * 16, count - 1, 0, 0 };
        tag(out, "smpl", 60);
        for (int i = 0; i < 15; i++) bytes_u32(out, s[i]);
    }
    tag(out, "brr ", (uint32_t)size);
    bytes_add(out, raw, size);
    if (size & 1) bytes_u8(out, 0);
    return !out->bad;
}
static bool wave_read(const uint8_t *file, size_t size, Bytes *raw) {
    for (size_t at = 12; size >= 12 && size - at >= 8; ) {
        size_t n = get32(file + at + 4);
        if (n > size - at - 8) return false;
        if (!memcmp(file + at, "brr ", 4)) {
            Bytes again = { 0 };
            bool same = wave_write(file + at + 8, n, &again) && again.size == size && !memcmp(again.data, file, size);
            bytes_free(&again);
            if (same) bytes_add(raw, file + at + 8, n);
            return same && !raw->bad;
        }
        n += n & 1;
        if (n > size - at - 8) return false;
        at += 8 + n;
    }
    return false;
}

/* ---- by the name's ending ---- */
bool name_ends(const char *name, const char *ending) { size_t n = strlen(name), e = strlen(ending); return n >= e && !strcmp(name + n - e, ending); }
bool form_is_late(const char *name) { return !strncmp(name, "sprites/pictures_", 17) && name_ends(name, ".png"); }
bool form_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file) {
    if (name_ends(name, ".bin")) { bytes_add(file, raw, size); return !file->bad; }
    if (name_ends(name, ".wav")) return wave_write(raw, size, file);
    if (script_is(name)) return script_write(name, rom, raw, size, file);
    if (name_ends(name, ".txt")) return text_write(name, raw, size, file);
    if (!strncmp(name, "sprites/pictures_", 17)) return name_ends(name, ".json") ? heads_write(name, rom, file) : sheet_write(name, rom, file);
    if (!strncmp(name, "palettes/", 9)) return colours_write(name, raw, size, file);
    return name_ends(name, ".png") && tiles_write(name, rom, raw, size, file);
}
bool form_read(const char *name, const uint8_t *rom, const uint8_t *file, size_t size, Bytes *raw) {
    if (name_ends(name, ".bin")) { bytes_add(raw, file, size); return !raw->bad; }
    if (name_ends(name, ".wav")) return wave_read(file, size, raw);
    if (script_is(name)) return script_read(name, file, size, raw);
    if (name_ends(name, ".txt")) return text_read(file, size, raw);
    if (!strncmp(name, "sprites/pictures_", 17)) return name_ends(name, ".json") ? heads_read(file, size, raw) : sheet_read(name, rom, file, size, raw);
    if (!strncmp(name, "palettes/", 9)) return colours_read(name, file, size, raw);
    return name_ends(name, ".png") && tiles_read(file, size, raw);
}
