/* PNG pictures with a palette, and the zlib stream in them. After umihara-kawase/pc/assets_files.c (same author). */
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"
#include "assets_files.h"

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32;

/* ---- deflate ---- */

typedef struct { Bytes *out; u32 bits; int count; } BitWriter;
static void put_bits(BitWriter *w, u32 v, int n) {
    w->bits |= v << w->count;
    for (w->count += n; w->count >= 8; w->count -= 8, w->bits >>= 8) bytes_u8(w->out, w->bits);
}
static void put_code(BitWriter *w, u32 v, int n) {       /* Huffman codes go highest bit first */
    u32 r = 0;
    for (int i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i);
    put_bits(w, r, n);
}
static void put_symbol(BitWriter *w, int s) {            /* the fixed code */
    if (s < 144) put_code(w, 0x30 + s, 8);
    else if (s < 256) put_code(w, 0x190 + s - 144, 9);
    else if (s < 280) put_code(w, s - 256, 7);
    else put_code(w, 0xC0 + s - 280, 8);
}
static const u16 length_base[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
static const u8 length_bits[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
static const u16 distance_base[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
static const u8 distance_bits[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };

/* a zlib stream: one block with the fixed code, matches found through chains of equal three-byte beginnings */
void zlib_pack(Bytes *out, const u8 *p, size_t n) {
    enum { WINDOW = 32768, TRIES = 16 };
    s32 *head = malloc(65536 * sizeof *head), *before = malloc(WINDOW * sizeof *before);
    if (!head || !before) { free(head); free(before); out->bad = true; return; }
    memset(head, 0xFF, 65536 * sizeof *head);
    bytes_u8(out, 0x78); bytes_u8(out, 0x9C);
    BitWriter w = { .out = out };
    put_bits(&w, 1, 1); put_bits(&w, 1, 2);
#define HASH(i) ((p[i] | p[(i) + 1] << 8 | p[(i) + 2] << 16) * 2654435761u >> 16)
    for (size_t i = 0; i < n; ) {
        int best = 0, distance = 0;
        if (i + 3 <= n) {
            s32 at = head[HASH(i)];
            for (int t = 0; t < TRIES && best < 258 && at >= 0 && (s32)i - at < WINDOW; t++, at = before[at % WINDOW]) {
                int l = 0;
                while (l < 258 && i + l < n && p[at + l] == p[i + l]) l++;
                if (l > best) { best = l; distance = i - at; }
            }
        }
        size_t step = best >= 3 ? best : 1;
        if (best >= 3) {
            int a = 28, b = 29;
            while (length_base[a] > best) a--;
            while (distance_base[b] > distance) b--;
            put_symbol(&w, 257 + a); put_bits(&w, best - length_base[a], length_bits[a]);
            put_code(&w, b, 5); put_bits(&w, distance - distance_base[b], distance_bits[b]);
        } else put_symbol(&w, p[i]);
        for (; step--; i++)
            if (i + 3 <= n) { u32 h = HASH(i); before[i % WINDOW] = head[h]; head[h] = i; }
    }
#undef HASH
    put_symbol(&w, 256);
    if (w.count) put_bits(&w, 0, 8 - w.count);
    free(head); free(before);
    u32 a = 1, b = 0;
    for (size_t i = 0; i < n; i++) { a = (a + p[i]) % 65521; b = (b + a) % 65521; }
    for (int i = 3; i >= 0; i--) bytes_u8(out, (b << 16 | a) >> 8 * i);
}

typedef struct { const u8 *p, *end; u32 bits; int count; bool bad; } BitReader;
static u32 get_bits(BitReader *r, int n) {
    while (r->count < n) {
        if (r->p == r->end) { r->bad = true; return 0; }
        r->bits |= (u32)*r->p++ << r->count; r->count += 8;
    }
    u32 v = r->bits & ((1u << n) - 1);
    r->bits >>= n; r->count -= n;
    return v;
}
typedef struct { u16 count[16], symbol[288]; } Code;
static bool make_code(Code *c, const u8 *length, int n) {
    memset(c->count, 0, sizeof c->count);
    for (int i = 0; i < n; i++) c->count[length[i]]++;
    c->count[0] = 0;
    int left = 1;
    u16 at[16] = { 0 };
    for (int i = 1; i < 16; i++) { left = left * 2 - c->count[i]; if (left < 0) return false; }
    for (int i = 1; i < 15; i++) at[i + 1] = at[i] + c->count[i];
    for (int i = 0; i < n; i++) if (length[i]) c->symbol[at[length[i]]++] = i;
    return true;
}
static int get_symbol(BitReader *r, const Code *c) {
    int code = 0, first = 0, index = 0;
    for (int i = 1; i < 16; i++) {
        code |= get_bits(r, 1);
        int count = c->count[i];
        if (code - count < first) return c->symbol[index + code - first];
        index += count; first = (first + count) << 1; code <<= 1;
    }
    r->bad = true;
    return 0;
}
/* unpacks exactly `want` bytes; anything else is an error */
bool zlib_unpack(const u8 *p, size_t n, u8 *out, size_t want) {
    if (n < 6 || (p[0] & 15) != 8 || (p[0] << 8 | p[1]) % 31 || p[1] & 0x20) return false;
    BitReader r = { .p = p + 2, .end = p + n };
    size_t at = 0;
    for (bool last = false; !last; ) {
        last = get_bits(&r, 1);
        int kind = get_bits(&r, 2);
        if (r.bad || kind == 3) return false;
        if (kind == 0) {
            r.bits = r.count = 0;
            if (r.end - r.p < 4) return false;
            size_t size = r.p[0] | r.p[1] << 8;
            if ((size ^ 0xFFFF) != (size_t)(r.p[2] | r.p[3] << 8)) return false;
            r.p += 4;
            if (size > (size_t)(r.end - r.p) || size > want - at) return false;
            memcpy(out + at, r.p, size);
            at += size; r.p += size;
            continue;
        }
        u8 length[320] = { 0 };
        Code symbols, distances;
        if (kind == 1) {
            for (int i = 0; i < 288; i++) length[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            make_code(&symbols, length, 288);
            memset(length, 5, 30);
            make_code(&distances, length, 30);
        } else {
            static const u8 order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            int nl = get_bits(&r, 5) + 257, nd = get_bits(&r, 5) + 1, nc = get_bits(&r, 4) + 4;
            if (r.bad || nl > 286 || nd > 30) return false;
            for (int i = 0; i < nc; i++) length[order[i]] = get_bits(&r, 3);
            if (!make_code(&symbols, length, 19)) return false;
            memset(length, 0, sizeof length);
            for (int i = 0; i < nl + nd; ) {
                int s = get_symbol(&r, &symbols), times = 1, v = s;
                if (r.bad) return false;
                if (s == 16) { if (!i) return false; v = length[i - 1]; times = 3 + get_bits(&r, 2); }
                else if (s == 17) { v = 0; times = 3 + get_bits(&r, 3); }
                else if (s == 18) { v = 0; times = 11 + get_bits(&r, 7); }
                if (r.bad || i + times > nl + nd) return false;
                while (times--) length[i++] = v;
            }
            u8 second[30] = { 0 };
            memcpy(second, length + nl, nd);
            if (!make_code(&symbols, length, nl) || !make_code(&distances, second, nd)) return false;
        }
        for (;;) {
            int s = get_symbol(&r, &symbols);
            if (r.bad) return false;
            if (s == 256) break;
            if (s < 256) { if (at == want) return false; out[at++] = s; continue; }
            if ((s -= 257) >= 29) return false;
            size_t size = length_base[s] + get_bits(&r, length_bits[s]);
            int d = get_symbol(&r, &distances);
            if (r.bad || d >= 30) return false;
            size_t back = distance_base[d] + get_bits(&r, distance_bits[d]);
            if (r.bad || back > at || size > want - at) return false;
            for (; size--; at++) out[at] = out[at - back];
        }
    }
    return at == want;
}

/* ---- PNG ---- */
static const u8 png_magic[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
static u32 big32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void put_big32(Bytes *b, u32 v) { for (int i = 24; i >= 0; i -= 8) bytes_u8(b, v >> i); }
static void png_chunk(Bytes *b, const char *type, const u8 *data, size_t size) {
    put_big32(b, (u32)size);
    size_t from = b->size;
    bytes_add(b, type, 4);
    bytes_add(b, data, size);
    if (!b->bad) put_big32(b, crc32_of(b->data + from, size + 4));
}
bool picture_new(Picture *p, int width, int height) {
    *p = (Picture){ .width = width, .height = height, .index = calloc((size_t)width * height + 1, 1) };
    return p->index;
}
void picture_free(Picture *p) { free(p->index); free(p->own); *p = (Picture){ 0 }; }
bool png_write(const Picture *p, Bytes *out) {
    Bytes rows = { 0 }, packed = { 0 };
    u8 head[13] = { 0 }, clear[256];
    for (int i = 0; i < 4; i++) { head[i] = (u8)(p->width >> (24 - 8 * i)); head[4 + i] = (u8)(p->height >> (24 - 8 * i)); }
    head[8] = 8; head[9] = 3;                            /* 8 bits, numbers of colours */
    int clear_until = 0;
    for (int i = 0; i < p->colours; i++) if (!(clear[i] = p->clear[i] ? 0 : 255)) clear_until = i + 1;
    bytes_add(out, png_magic, 8);
    png_chunk(out, "IHDR", head, 13);
    png_chunk(out, "PLTE", p->palette[0], 3 * (size_t)p->colours);
    if (clear_until) png_chunk(out, "tRNS", clear, clear_until);
    for (int y = 0; y < p->height; y++) { bytes_u8(&rows, 0); bytes_add(&rows, p->index + (size_t)y * p->width, p->width); }
    if (!rows.bad) zlib_pack(&packed, rows.data, rows.size);
    bool ok = !rows.bad && !packed.bad;
    if (ok) {
        if (p->own_size) png_chunk(out, "snES", p->own, p->own_size);
        png_chunk(out, "IDAT", packed.data, packed.size);
        png_chunk(out, "IEND", NULL, 0);
    }
    bytes_free(&rows); bytes_free(&packed);
    return ok && !out->bad;
}
/* only what png_write makes */
bool png_read(const u8 *file, size_t size, Picture *p) {
    *p = (Picture){ 0 };
    if (size < 8 + 25 || memcmp(file, png_magic, 8)) return false;
    for (size_t at = 8; size - at >= 12; ) {
        u32 n = big32(file + at);
        const u8 *tag = file + at + 4, *body = tag + 4;
        if (n > size - at - 12) break;
        if (at == 8) {
            u32 w = n == 13 && !memcmp(tag, "IHDR", 4) ? big32(body) : 0, h = w ? big32(body + 4) : 0;
            if (!w || !h || w > 8192 || h > 8192 || body[8] != 8 || body[9] != 3 || body[10] || body[11] || body[12] || !picture_new(p, (int)w, (int)h)) break;
        } else if (!memcmp(tag, "PLTE", 4)) {
            if (n > sizeof p->palette || n % 3) break;
            p->colours = (int)(n / 3);
            memcpy(p->palette, body, n);
        } else if (!memcmp(tag, "snES", 4)) {
            if (p->own || !(p->own = malloc((size_t)n + 1))) break;
            memcpy(p->own, body, p->own_size = n);
        } else if (!memcmp(tag, "IDAT", 4)) {
            size_t row = (size_t)p->width + 1, all = row * p->height;
            u8 *raw = malloc(all);
            bool ok = raw && zlib_unpack(body, n, raw, all);
            for (int y = 0; ok && y < p->height; y++) { ok = !raw[y * row]; memcpy(p->index + (size_t)y * p->width, raw + y * row + 1, p->width); }
            free(raw);
            if (ok) return true;
            break;
        }
        at += (size_t)n + 12;
        if (at > size) break;
    }
    picture_free(p);
    return false;
}
