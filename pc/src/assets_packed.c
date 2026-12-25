/* The game's packed blocks (docs/loader.md, "Compression") for the asset files: they lie in the files unpacked, together with a record of how the original's packer had put them:
 * the same data can be packed in many ways, and the game wants the bytes of the ROM. What a command repeats or copies is checked against the data, so data and record belong together.
 * The record: the block's head of 39 bytes; for each command a byte { command << 4 | its number }, for the copies A, B, C two bytes more: how far back; 0x00 for the end; the unused
 * nibble behind it. The record holds no other data: what a command writes comes from the unpacked file. */
#include <string.h>
#include "assets_forms.h"

enum { HEAD = 0x27, LIMIT = 0x10000 };
typedef struct { const uint8_t *p; size_t at, end; bool bad; } Nibbles;
static unsigned take(Nibbles *s, int n) {
    unsigned v = 0;
    while (n--) {
        if (s->at >= s->end) { s->bad = true; return 0; }
        v = v << 4 | (s->p[s->at >> 1] >> (s->at & 1 ? 0 : 4) & 15);
        s->at++;
    }
    return v;
}
bool block_unpack(const uint8_t *packed, size_t size, Bytes *data, Bytes *record) {
    if (size <= HEAD) return false;
    Nibbles s = { packed, 2 * HEAD, 2 * size, false };
    bytes_add(record, packed, HEAD);
    for (;;) {
        unsigned c = take(&s, 1), n = 0, far = 0;
        if (s.bad || data->bad || record->bad || data->size > LIMIT) return false;
        switch (c) {
        case 0:
            n = take(&s, 1);
            for (unsigned i = 0; i < n; i++) bytes_u8(data, take(&s, 2));
            break;
        case 1: bytes_u8(data, take(&s, 2)); break;
        case 2: bytes_u8(data, take(&s, 2)); bytes_u8(data, take(&s, 2)); break;
        case 3: case 4: case 5: {
            n = take(&s, 1);
            unsigned v = c == 3 ? take(&s, 2) : packed[c - 3];
            for (unsigned i = 0; i < n + 3; i++) bytes_u8(data, v);
            break; }
        case 6: bytes_add(data, packed + 5, 2); break;
        case 7: case 8: bytes_u8(data, packed[c - 4]); break;
        case 15: n = take(&s, 1); bytes_add(data, packed + 7 + 2 * n, 2); break;
        default: {
            unsigned count = c == 13 ? 1 : 2;
            if (c == 9) { n = take(&s, 1); far = n + 2; }
            else if (c >= 13) far = count;
            else { n = take(&s, 1); count = n + 3; far = c == 10 ? count + take(&s, 2) : c == 11 ? 0x103 + take(&s, 3) : take(&s, 4); }
            if (!far || far > data->size) return false;
            for (unsigned i = 0; i < count && !data->bad; i++) bytes_u8(data, data->data[data->size - far]);
            }
        }
        bytes_u8(record, c << 4 | n);
        if (c >= 10 && c <= 12) bytes_u16(record, far);
        if (c == 0 && n == 0) break;
    }
    bytes_u8(record, s.at & 1 ? take(&s, 1) : 0);
    return !s.bad && s.at == s.end && !data->bad && !record->bad;
}

typedef struct { Bytes *out; bool half; } Writer;
static void put(Writer *w, unsigned v, int n) {
    while (n--) {
        unsigned nibble = v >> 4 * n & 15;
        if (w->half) { if (!w->out->bad) w->out->data[w->out->size - 1] |= (uint8_t)nibble; } else bytes_u8(w->out, nibble << 4);
        w->half = !w->half;
    }
}
bool block_pack(const uint8_t *data, size_t size, const uint8_t *record, size_t length, Bytes *packed) {
    if (length < HEAD + 2) return false;
    const uint8_t *head = record, *end = record + length;
    bytes_add(packed, head, HEAD);
    Writer w = { packed, false };
    size_t at = 0;
    for (record += HEAD; record < end; ) {
        unsigned c = *record >> 4, n = *record & 15, far = 0, count;
        record++;
        if (c >= 10 && c <= 12) { if (end - record < 2) return false; far = record[0] | record[1] << 8; record += 2; }
        static const uint8_t writes[16] = { 0, 1, 2, 0, 0, 0, 2, 1, 1, 2, 0, 0, 0, 1, 2, 2 };
        count = writes[c] ? writes[c] : c ? n + 3 : n;
        if (count > size - at) return false;
        const uint8_t *d = data + at;
        put(&w, c, 1);
        if (c == 0 || c == 3 || c == 4 || c == 5 || (c >= 9 && c <= 12) || c == 15) put(&w, n, 1); else if (n) return false;
        if (c <= 2) for (unsigned i = 0; i < count; i++) put(&w, d[i], 2);
        if (c == 3) put(&w, d[0], 2);
        if (c == 9 || c >= 13) far = c == 9 ? n + 2 : c == 15 ? 0 : count;
        if (c == 10) put(&w, far - count, 2);
        if (c == 11) put(&w, far - 0x103, 3);
        if (c == 12) put(&w, far, 4);
        if ((c == 10 && far - count > 0xFF) || (c == 11 && far - 0x103 > 0xFFF)) return false;
        bool same = true;
        if (far) { if (far > at) return false; for (unsigned i = 0; i < count; i++) same = same && d[i] == data[at + i - far]; }
        else if (c >= 9 && c <= 14) return false;
        if (c >= 3 && c <= 5) for (unsigned i = 0; i < count; i++) same = same && d[i] == (c == 3 ? d[0] : head[c - 3]);
        if (c == 6 || c == 15) same = !memcmp(d, c == 6 ? head + 5 : head + 7 + 2 * n, 2);
        if (c == 7 || c == 8) same = d[0] == head[c - 4];
        if (!same) return false;
        at += count;
        if (c == 0 && n == 0) break;
    }
    if (end - record != 1 || at != size || *record > 15 || (*record && !w.half)) return false;
    if (w.half) put(&w, *record, 1);
    return !packed->bad;
}
