/* Lists, maps and texts as text files (docs/assets.md). All of them are read in the same way: a number has two hexadecimal digits for each byte, the highest first as one writes it
 * (the ROM has the lowest first); "..." is letters; a word with a colon counts the lines, # begins a remark: both are only for the reader. What a file is decides how the lines are cut. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"

/* rows: digits = the sizes of the numbers in a line; m = words, as many as fits the map of that layout; w = words, a new line after FFFF; s, r, t: below */
static const struct { const char *name, *rows, *about; } kinds[] = {
    { "sprites/picture_list.", "31", "picture: address, depth" },
    { "sprites/box_list.", "2", "picture: address of its box in bank BC" },
    { "sprites/boxes_by_number.", "2222", "box: x, y from the object's place, width, height" },
    { "sprites/boxes.", "222222", "box: x, y from the object's place, width, height; two words that nobody was seen to read" },
    { "sound/sample_list.", "3", "sample: address" },
    { "sound/song_list.", "33", "song: address, address of the list of its samples" },
    { "sound/song_effects.", "3", "song: address of the effects that come with it" },
    { "sound/song_samples.", "w", "for each song the numbers of its samples, FFFF = end" },
    { "tiles/set_list.", "s", "first 62 words: where the list of a set begins, from here on. Then the lists: bank, address, place in VRAM (words; + 8000 = packed), bytes; 00 = end" },
    { "tables/registers.", "r", "first 58 words: where a set begins, from here on. Then the sets: register, value; + 8000 = two values, for it and the next one; 0000 = end" },
    { "_map.", "m", "blocks of 32 x 32 dots by number, + 4000 mirrored, + 8000 upside down; line after line as they lie in memory (docs/level.md)" },
    { "_blocks.", "2222222222222222", "block: its 4 x 4 tiles, as in a map of the picture chip" },
    { "_terrain.", "22", "block: what is solid, left half, right half" },
    { "texts/", "t", "letters in quotes, other bytes as numbers" },
};
static int map_width(const char *name) {                 /* words in a line, by the format of the layout's map */
    static const uint8_t width[21] = { 16, 80, 80, 16, 32, 16, 16, 16, 32, 16, 96, 16, 16, 16, 80, 16, 16, 16, 96, 16, 16 };
    const char *at = strstr(name, "layout_");
    int n = at ? atoi(at + 7) : 0;
    return n >= 0 && n < 21 ? width[n] : 16;
}

typedef struct { const uint8_t *p; size_t at, end; Bytes *out; } Source;
static unsigned long value(const Source *s, int bytes) {
    unsigned long v = 0;
    for (int i = bytes; i--; ) v = v << 8 | s->p[s->at + i];
    return v;
}
/* -> the number, and it is written behind a space; false: not so many bytes are left */
static bool number(Source *s, int bytes, unsigned long *v) {
    if (s->end - s->at < (size_t)bytes) return false;
    unsigned long n = value(s, bytes);
    bytes_text(s->out, " %0*lX", 2 * bytes, n);
    s->at += bytes;
    if (v) *v = n;
    return true;
}
static bool is_letter(uint8_t c) { return c >= 0x20 && c < 0x7F && c != '"'; }
static void letters(Source *s) {
    bytes_text(s->out, "%04X:", (unsigned)s->at);
    for (int n = 0; s->at < s->end; n++) {
        size_t run = 0;
        while (s->at + run < s->end && is_letter(s->p[s->at + run])) run++;
        if (run >= 3) {
            bytes_text(s->out, " \""); bytes_add(s->out, s->p + s->at, run); bytes_text(s->out, "\"");
            s->at += run;
            if (s->at < s->end && !s->p[s->at]) { number(s, 1, NULL); return; }        /* a line of text ends with a 0 */
        } else if (n && s->at + 3 < s->end && is_letter(s->p[s->at + 1]) && is_letter(s->p[s->at + 2]) && is_letter(s->p[s->at + 3])) { number(s, 1, NULL); return; }
        else number(s, 1, NULL);
        if (n >= 24) return;
    }
}
static void rows(const char *kind, const char *name, Source *s) {
    int width = *kind == 'm' ? map_width(name) : 0, line = 0;
    unsigned long v = 1, first = *kind == 's' ? 62 : *kind == 'r' ? 58 : 0;
    while (s->at < s->end) {
        size_t begin = s->at;
        if (*kind == 't') { letters(s); bytes_text(s->out, "\n"); continue; }
        if ((unsigned long)line < first) { bytes_text(s->out, "%d:", line); number(s, 2, NULL); }
        else if (*kind == 's') { if (number(s, 1, &v) && v) for (int i = 0; i < 3; i++) number(s, 2, NULL); }
        else if (*kind == 'r') { if (number(s, 2, &v) && v) { number(s, 1, NULL); if (v & 0x8000) number(s, 1, NULL); } }
        else if (*kind == 'w') while (number(s, 2, &v) && v != 0xFFFF) { }
        else if (*kind == 'm') for (int i = 0; i < width; i++) number(s, 2, NULL);
        else {
            bytes_text(s->out, "%d:", line);
            for (const char *k = kind; *k; k++) number(s, *k - '0', NULL);
        }
        if (s->at == begin) number(s, 1, NULL);          /* what is left is less than a whole line */
        bytes_text(s->out, "\n");
        line++;
    }
}

bool text_write(const char *name, const uint8_t *raw, size_t size, Bytes *out) {
    bool packed = strstr(name, "_map.") || strstr(name, "_blocks.");
    for (size_t i = 0; i < sizeof kinds / sizeof *kinds; i++) {
        if (!strstr(name, kinds[i].name)) continue;
        Bytes data = { 0 }, record = { 0 }, small = { 0 };
        bool ok = !packed || block_unpack(raw, size, &data, &record);
        Source s = { packed ? data.data : raw, 0, packed ? data.size : size, out };
        bytes_text(out, "# %s\n", kinds[i].about);
        if (ok) rows(kinds[i].rows, name, &s);
        if (ok && packed) {                              /* the record is zlib: its size, then the stream */
            zlib_pack(&small, record.data, record.size);
            bytes_text(out, "\npacked: # how the original's packer had put the data (pc/src/assets_packed.c)\n %08lX", (unsigned long)record.size);
            for (size_t k = 0; k < small.size; k++) bytes_text(out, "%s%02X", k % 64 ? "" : "\n ", small.data[k]);
            bytes_text(out, "\n");
        }
        ok = ok && !data.bad && !record.bad && !small.bad && !out->bad;
        bytes_free(&data); bytes_free(&record); bytes_free(&small);
        return ok;
    }
    return false;
}

static int digit(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
bool text_read(const uint8_t *file, size_t size, Bytes *raw) {
    Bytes data = { 0 }, small = { 0 }, *to = &data;
    size_t records = 0;
    bool ok = true, packed = false;
    for (size_t at = 0; ok && at < size; ) {
        size_t end = at;
        uint8_t c = file[at];
        if (c == ' ' || c == '\n') { at++; continue; }
        if (c == '#') { while (at < size && file[at] != '\n') at++; continue; }
        if (c == '"') {
            for (end = ++at; end < size && file[end] != '"'; end++) { }
            ok = end < size;
            bytes_add(to, file + at, end - at);
            at = end + 1;
            continue;
        }
        while (end < size && file[end] != ' ' && file[end] != '\n' && file[end] != ':') end++;
        if (end < size && file[end] == ':') {
            if (end - at == 6 && !memcmp(file + at, "packed", 6)) { packed = true; to = &small; }
            at = end + 1;
            continue;
        }
        size_t digits = end - at;
        ok = digits % 2 == 0;
        for (size_t i = 0; ok && i < digits; i++) ok = digit(file[at + i]) >= 0;
        if (ok && packed && !records) {
            ok = digits == 8;
            for (size_t i = 0; i < digits; i++) records = records << 4 | digit(file[at + i]);
        } else for (size_t i = 0; ok && i < digits; i += 2) {
            size_t k = at + (packed ? i : digits - 2 - i);           /* the stream is no number: from left to right */
            bytes_u8(to, (unsigned)(digit(file[k]) << 4 | digit(file[k + 1])));
        }
        at = end;
    }
    if (ok && packed) {
        uint8_t *record = records && records <= 0x40000 ? malloc(records) : NULL;
        ok = record && zlib_unpack(small.data, small.size, record, records) && block_pack(data.data, data.size, record, records, raw);
        free(record);
    } else bytes_add(raw, data.data, data.size);
    ok = ok && !data.bad && !small.bad && !raw->bad;
    bytes_free(&data); bytes_free(&small);
    return ok;
}
