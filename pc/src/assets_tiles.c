/* Tiles and colours as PNG (docs/assets.md). A tile sheet: 16 tiles in a row, each with the colours it was seen with in the game (assets_colours.h), else in grey. In a chunk of its own, "snES":
 * bits per dot, how many bytes the tiles have, and for a block that is packed in the ROM how it was packed (assets_packed.c). */
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"
#include "assets_colours.h"

enum { ACROSS = 16, LINES = 16, NO_LINE = 255 };
static uint32_t get32(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

bool tiles_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *out) {
    const TileSheet *sheet = NULL;
    for (size_t i = 0; i < sizeof tile_sheets / sizeof *tile_sheets; i++) if (!strcmp(tile_sheets[i].name, name)) sheet = &tile_sheets[i];
    if (!sheet) return false;
    Bytes data = { 0 }, record = { 0 }, small = { 0 }, own = { 0 };
    bool ok = true;
    if (sheet->packed) {
        ok = block_unpack(raw, size, &data, &record);
        if (ok) zlib_pack(&small, record.data, record.size);
    } else bytes_add(&data, raw, size);
    const int bits = sheet->bits, step = 8 * bits, count = (int)((data.size + step - 1) / step);
    size_t length = data.size;
    bytes_u8(&own, bits); bytes_u32(&own, (uint32_t)length);
    if (sheet->packed) { bytes_u32(&own, (uint32_t)record.size); bytes_add(&own, small.data, small.size); }
    bytes_add(&data, NULL, count * (size_t)step - length);            /* the last tile, if it is not whole */
    Picture p = { 0 };
    ok = ok && count && !data.bad && !own.bad && !small.bad && picture_new(&p, 8 * ACROSS, (count + ACROSS - 1) / ACROSS * 8);
    unsigned line_of[LINES];
    int lines = 0, run = sheet->first, left = 0, line = 0, part = 0;
    for (int t = 0; ok && t < count; t++) {
        while (!left) {                                               /* the next tiles that share their colours */
            if (run >= sheet->first + sheet->runs) { ok = false; break; }
            const TileRun *r = &tile_runs[run++];
            left = r->count; part = r->part;
            for (line = 0; line < lines && line_of[line] != r->colours; line++) { }
            if (line < lines) continue;
            if (lines == LINES) { ok = false; break; }
            colour_line(&p, lines, rom, r->colours);
            for (int i = 0; bits == 2 && !r->colours && i < 16; i++) memset(p.palette[16 * lines + i], 85 * (i & 3), 3);
            line_of[lines++] = r->colours;
        }
        if (!ok) break;
        left--;
        const uint8_t *tile = data.data + t * step;
        uint8_t *to = p.index + (t / ACROSS * 8) * p.width + t % ACROSS * 8;
        for (int y = 0; y < 8; y++, to += p.width)
            for (int x = 0; x < 8; x++) {
                int v = 0;
                for (int b = 0; b < bits; b++) v |= (tile[b / 2 * 16 + 2 * y + b % 2] >> (7 - x) & 1) << b;
                to[x] = (uint8_t)(16 * line + (bits == 2 ? 4 * part : 0) + v);
            }
    }
    p.own = own.data; p.own_size = own.size;
    for (int i = 0; bits == 2 && i < p.colours; i += 4) p.clear[i] = true;
    ok = ok && png_write(&p, out);
    p.own = NULL;
    picture_free(&p);
    bytes_free(&data); bytes_free(&record); bytes_free(&small); bytes_free(&own);
    return ok;
}

bool tiles_read(const uint8_t *file, size_t size, Bytes *raw) {
    Picture p;
    if (!png_read(file, size, &p)) return false;
    bool ok = p.own && p.own_size >= 5 && p.width == 8 * ACROSS && (p.own[0] == 2 || p.own[0] == 4);
    const int bits = ok ? p.own[0] : 2, step = 8 * bits;
    const size_t length = ok ? get32(p.own + 1) : 0, count = (length + step - 1) / step;
    ok = ok && length && length <= 0x20000 && (int)((count + ACROSS - 1) / ACROSS * 8) == p.height;
    uint8_t *data = ok ? calloc(count, step) : NULL;
    ok = ok && data;
    for (size_t t = 0; ok && t < count; t++) {
        const uint8_t *from = p.index + (t / ACROSS * 8) * p.width + t % ACROSS * 8;
        uint8_t *tile = data + t * step;
        for (int y = 0; y < 8; y++, from += p.width)
            for (int x = 0; x < 8; x++)
                for (int b = 0; b < bits; b++) tile[b / 2 * 16 + 2 * y + b % 2] |= (uint8_t)((from[x] >> b & 1) << (7 - x));
    }
    for (size_t i = length; ok && i < count * step; i++) ok = !data[i];
    if (ok && p.own_size > 5) {
        const size_t records = p.own_size >= 9 ? get32(p.own + 5) : 0;
        uint8_t *record = records && records <= 0x40000 ? malloc(records) : NULL;
        ok = record && zlib_unpack(p.own + 9, p.own_size - 9, record, records) && block_pack(data, length, record, records, raw);
        free(record);
    } else if (ok) bytes_add(raw, data, length);
    free(data);
    picture_free(&p);
    return ok && !raw->bad;
}

/* ---- colours: a field of 8 x 8 dots for each; number i of the PNG's own list of colours is the i-th in the ROM. 15 in a row for objects, 16 for layers ---- */
static int in_a_row(const char *name) { return strstr(name, "/objects") ? 15 : 16; }
bool colours_write(const char *name, const uint8_t *raw, size_t size, Bytes *out) {
    Picture p;
    const int count = (int)(size / 2), across = in_a_row(name);
    if (size % 2 || !count || count > 256 || !picture_new(&p, 8 * across, (count + across - 1) / across * 8)) return false;
    bool ok = true;
    for (int i = 0; i < count; i++) {
        unsigned c = raw[2 * i] | raw[2 * i + 1] << 8;
        ok = ok && c < 0x8000;
        for (int k = 0; k < 3; k++) { unsigned v = c >> 5 * k & 31; p.palette[i][k] = (uint8_t)(v << 3 | v >> 2); }
        for (int y = 0; y < 8; y++) memset(p.index + (i / across * 8 + y) * p.width + i % across * 8, i, 8);
    }
    p.colours = count;
    ok = ok && png_write(&p, out);
    picture_free(&p);
    return ok;
}
bool colours_read(const char *name, const uint8_t *file, size_t size, Bytes *raw) {
    Picture p;
    if (!png_read(file, size, &p)) return false;
    const int across = in_a_row(name);
    bool ok = p.width == 8 * across && p.height == (p.colours + across - 1) / across * 8;
    for (int i = 0; ok && i < p.colours; i++) {
        unsigned c = 0;
        for (int k = 0; k < 3; k++) { unsigned v = p.palette[i][k] >> 3; ok = ok && p.palette[i][k] == (v << 3 | v >> 2); c |= v << 5 * k; }
        for (int d = 0; d < 64; d++) ok = ok && p.index[(i / across * 8 + d / 8) * p.width + i % across * 8 + d % 8] == i;     /* what one sees is what the game gets */
        bytes_u16(raw, c);
    }
    picture_free(&p);
    return ok && !raw->bad;
}
