/* The pictures of the objects (docs/level.md, "Pictures"; docs/assets.md): in the ROM a head, the places of the sprites that a picture is put together from, and their tiles.
 * As files: sprites/pictures_N-M.json has heads and places, the .png beside it the pictures as one sees them in the game. The original's makers cut the sprites out of whole drawings:
 * where two of them lie over each other both have the same dots there. So each tile can be got back from the drawing. sheet_write makes sure of it, picture by picture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"
#include "assets_colours.h"

enum { LIST = 0x3C8000, NUMBERS = 3456, WITH_TILES = 0x2C5, IN_FILE = 64, SHEET = 512, GAP = 4, CELLS = 128 * 4 };
typedef struct { uint8_t x, y; uint16_t tile; } Cell;    /* 8 x 8 dots of a picture and the tile they come from, counted from the picture's first */
typedef struct {
    int number;
    uint32_t head, tiles_at;                             /* offsets in the ROM */
    int head_size, sprites, tiles, cells;                /* tiles: 0 for the first ones, which only say where something lies that is loaded by other ways */
    Cell cell[CELLS];
    int left, top, width, height;                        /* what the cells cover */
    int x, y;                                            /* its place in the sheet */
} Drawing;

static uint32_t address_of(const uint8_t *rom, int number) {
    const uint8_t *p = rom + LIST + 4 * number;
    return p[0] | p[1] << 8 | (uint32_t)p[2] << 16;
}
/* false: there is none, or it is the same as one with a smaller number */
static bool is_own(const uint8_t *rom, int number) {
    uint32_t a = address_of(rom, number);
    if (!a) return false;
    for (int i = 0; i < number; i++) if (address_of(rom, i) == a) return false;
    return true;
}
static bool look_up(const uint8_t *rom, int number, Drawing *d) {
    d->number = number;
    d->head = address_of(rom, number) & 0x3FFFFF;
    bool brings = 4 * number >= WITH_TILES;
    d->head_size = brings ? 8 : 5;
    if (d->head > 0x400000 - 0x10000) return false;
    const uint8_t *p = rom + d->head, *place = p + d->head_size;
    int second_at = p[6], second = p[7] & 15;
    d->sprites = p[0] + p[1] + p[3];
    d->tiles = brings ? p[5] + second : 0;
    d->tiles_at = d->head + d->head_size + 2 * d->sprites;
    d->cells = 0;
    d->left = d->top = 0x7FFF;
    int right = 0, bottom = 0;
    if (!brings) return true;
    if (d->sprites > 128) return false;
    for (int s = 0, next = 0; s < d->sprites; s++, place += 2) {
        bool large = s < p[0];
        int tile = next;
        if (large) { next += 2; if (next & 16) next += 16; }      /* of a large one's four tiles two lie a row further down */
        else tile = s < p[0] + p[1] ? p[2] + s - p[0] : p[4] + s - p[0] - p[1];
        for (int k = 0; k < (large ? 4 : 1); k++) {
            int t = tile + (k & 1) + (k & 2) * 8;                 /* place in VRAM; then which of the picture's tiles gets there */
            t = second && t >= second_at && t < second_at + second ? p[5] + t - second_at : t < p[5] ? t : -1;
            int x = place[0] + (k & 1) * 8, y = place[1] + (k & 2) * 4;
            if (t < 0) continue;
            if (x > 255 || y > 255) return false;
            d->cell[d->cells++] = (Cell){ (uint8_t)x, (uint8_t)y, (uint16_t)t };
            if (x < d->left) d->left = x;
            if (y < d->top) d->top = y;
            if (x + 8 > right) right = x + 8;
            if (y + 8 > bottom) bottom = y + 8;
        }
    }
    d->width = d->cells ? right - d->left : 0;
    d->height = d->cells ? bottom - d->top : 0;
    return true;
}
/* The drawings of a file, by its name, with their places in the sheet: from left to right, a new row when one is full. -> how many; 0: something is wrong. */
static int look_up_file(const char *name, const uint8_t *rom, Drawing d[IN_FILE], int *height) {
    int first, count = 0, x = GAP, y = GAP, row = 0;
    if (sscanf(name, "sprites/pictures_%4d-", &first) != 1 || first < 0 || first > NUMBERS - IN_FILE) return 0;
    for (int n = first; n < first + IN_FILE; n++) {
        if (!is_own(rom, n)) continue;
        Drawing *p = &d[count++];
        if (!look_up(rom, n, p)) return 0;
        if (!p->cells) { p->x = p->y = 0; continue; }
        if (x + p->width + GAP > SHEET) { x = GAP; y += row + GAP; row = 0; }
        p->x = x; p->y = y;
        x += p->width + GAP;
        if (p->height > row) row = p->height;
    }
    *height = y + row + GAP;
    return count;
}

/* ---- heads: JSON ---- */
static void places(Bytes *b, const char *name, const uint8_t *place, int count) {
    bytes_text(b, "\"%s\": [", name);
    for (int i = 0; i < count; i++) bytes_text(b, "%s[%d,%d]", i ? ", " : "", place[2 * i] - 128, place[2 * i + 1] - 128);
    bytes_text(b, "]");
}
bool heads_write(const char *name, const uint8_t *rom, Bytes *out) {
    Drawing *d = malloc(IN_FILE * sizeof *d);
    int height, count = d ? look_up_file(name, rom, d, &height) : 0;
    bytes_text(out, "{\n  \"about\": \"places x, y of the sprites of 16 x 16 and 8 x 8 dots, from the object's own place; tiles: how many, the VRAM place of the second lot, how many of these; "
                    "sheet: x, y, width, height in the PNG; colours: address in the ROM\",\n  \"pictures\": [\n");
    for (int i = 0; i < count; i++) {
        const uint8_t *p = rom + d[i].head, *at = p + d[i].head_size;
        bytes_text(out, "    { \"number\": %d, ", d[i].number);
        places(out, "large", at, p[0]);
        bytes_text(out, ", \"small_tile\": %d, ", p[2]); places(out, "small", at + 2 * p[0], p[1]);
        bytes_text(out, ", \"small2_tile\": %d, ", p[4]); places(out, "small2", at + 2 * (p[0] + p[1]), p[3]);
        if (d[i].head_size == 8) {
            unsigned colours = picture_colours[d[i].number];
            bytes_text(out, ", \"tiles\": [%d, %d, %d], \"sheet\": [%d, %d, %d, %d]", p[5], p[6], p[7], d[i].x, d[i].y, d[i].width, d[i].height);
            if (colours) bytes_text(out, ", \"colours\": \"$FD%04X\"", colours);
        }
        bytes_text(out, " }%s\n", i < count - 1 ? "," : "");
    }
    bytes_text(out, "  ]\n}\n");
    free(d);
    return count && !out->bad;
}

/* The file is one that this program wrote (its checksum was right), so it is read straight through: the next name has to be the one that comes next. */
typedef struct { const char *p; bool bad; } Reader;
static bool next_is(Reader *r, const char *text) {
    size_t n = strlen(text);
    if (r->bad || strncmp(r->p, text, n)) return false;
    r->p += n;
    return true;
}
static void want(Reader *r, const char *text) { if (!next_is(r, text)) r->bad = true; }
static int number(Reader *r, int low, int high) {
    char *end;
    long v = r->bad ? 0 : strtol(r->p, &end, 10);
    if (r->bad || end == r->p || v < low || v > high) { r->bad = true; return low; }
    r->p = end;
    return (int)v;
}
static int read_places(Reader *r, const char *name, Bytes *to) {
    int count = 0;
    want(r, "\""); want(r, name); want(r, "\": [");
    while (!r->bad && !next_is(r, "]")) {
        if (count++) want(r, ", ");
        want(r, "["); bytes_u8(to, (unsigned)number(r, -128, 127) + 128);
        want(r, ","); bytes_u8(to, (unsigned)number(r, -128, 127) + 128);
        want(r, "]");
        if (count > 255) r->bad = true;
    }
    return count;
}
bool heads_read(const uint8_t *file, size_t size, Bytes *raw) {
    char *text = malloc(size + 1);
    if (!text) return false;
    memcpy(text, file, size); text[size] = 0;
    Reader r = { strstr(text, "\"pictures\": [\n"), false };
    if (r.p) want(&r, "\"pictures\": [\n"); else r.bad = true;
    while (!r.bad && !next_is(&r, "  ]\n}\n")) {
        uint8_t head[8];
        Bytes at = { 0 };
        want(&r, "    { \"number\": "); number(&r, 0, NUMBERS - 1);
        want(&r, ", "); head[0] = (uint8_t)read_places(&r, "large", &at);
        want(&r, ", \"small_tile\": "); head[2] = (uint8_t)number(&r, 0, 255);
        want(&r, ", "); head[1] = (uint8_t)read_places(&r, "small", &at);
        want(&r, ", \"small2_tile\": "); head[4] = (uint8_t)number(&r, 0, 255);
        want(&r, ", "); head[3] = (uint8_t)read_places(&r, "small2", &at);
        bool brings = next_is(&r, ", \"tiles\": [");
        if (brings) for (int i = 5; i < 8; i++) { if (i > 5) want(&r, ", "); head[i] = (uint8_t)number(&r, 0, 255); }
        bytes_add(raw, head, brings ? 8 : 5);
        bytes_add(raw, at.data, at.size);
        if (at.bad) r.bad = true;
        bytes_free(&at);
        const char *line = r.bad ? NULL : strchr(r.p, '\n');
        if (line) r.p = line + 1; else r.bad = true;
    }
    if (r.p && *r.p) r.bad = true;
    free(text);
    return !r.bad && !raw->bad;
}

/* ---- drawings: PNG ---- */
void colour_line(Picture *p, int line, const uint8_t *rom, unsigned address) {
    for (int i = 0; i < 16; i++) {
        unsigned c = 0;
        if (address && i) c = rom[0x3D0000 + address + 2 * i - 2] | rom[0x3D0000 + address + 2 * i - 1] << 8;
        for (int k = 0; k < 3; k++) {
            unsigned v = c >> 5 * k & 31;
            p->palette[16 * line + i][k] = (uint8_t)(address ? v << 3 | v >> 2 : 17u * i);
        }
        p->clear[16 * line + i] = i == 0;
    }
    if (p->colours < 16 * line + 16) p->colours = 16 * line + 16;
}
static uint8_t dot(const uint8_t *tile, int x, int y) {
    const uint8_t *t = tile + 2 * y;
    int bit = 7 - x;
    return (uint8_t)((t[0] >> bit & 1) | (t[1] >> bit & 1) << 1 | (t[16] >> bit & 1) << 2 | (t[17] >> bit & 1) << 3);
}
/* the tiles of a drawing out of the sheet. false: a cell of the wrong place, or a tile that is not to be seen */
static bool cut_out(const Picture *sheet, const Drawing *d, uint8_t *tiles, uint8_t *found) {
    memset(tiles, 0, 32 * (size_t)d->tiles); memset(found, 0, d->tiles);
    for (int c = 0; c < d->cells; c++) {
        int t = d->cell[c].tile, left = d->x + d->cell[c].x - d->left, top = d->y + d->cell[c].y - d->top;
        if (t >= d->tiles || left + 8 > sheet->width || top + 8 > sheet->height) return false;
        if (found[t]) continue;
        found[t] = 1;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                int v = sheet->index[(top + y) * sheet->width + left + x];
                for (int plane = 0; plane < 4; plane++) tiles[32 * t + 2 * y + plane / 2 * 16 + plane % 2] |= (uint8_t)((v >> plane & 1) << (7 - x));
            }
    }
    return !memchr(found, 0, d->tiles);
}
bool sheet_write(const char *name, const uint8_t *rom, Bytes *out) {
    Drawing *d = malloc(IN_FILE * sizeof *d);
    uint8_t *again = malloc(512 * 33);
    int height = 0, count = d && again ? look_up_file(name, rom, d, &height) : 0, lines = 0;
    unsigned line_of[16];
    Picture sheet = { 0 };
    bool ok = count && picture_new(&sheet, SHEET, height);
    for (int i = 0; ok && i < count; i++) {
        if (!d[i].tiles) continue;
        int line = 0;
        while (line < lines && line_of[line] != picture_colours[d[i].number]) line++;
        if (line == lines && !(ok = lines < 16)) break;
        if (line == lines) colour_line(&sheet, lines, rom, line_of[lines] = picture_colours[d[i].number]), lines++;
        for (int c = d[i].cells; c--; ) {                /* the first sprite is in front */
            const uint8_t *tile = rom + d[i].tiles_at + 32 * d[i].cell[c].tile;
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    int v = dot(tile, x, y);
                    if (v) sheet.index[(d[i].y + d[i].cell[c].y - d[i].top + y) * SHEET + d[i].x + d[i].cell[c].x - d[i].left + x] = (uint8_t)(16 * line + v);
                }
        }
        ok = cut_out(&sheet, &d[i], again, again + 512 * 32) && !memcmp(again, rom + d[i].tiles_at, 32 * (size_t)d[i].tiles);
    }
    ok = ok && png_write(&sheet, out);
    picture_free(&sheet); free(d); free(again);
    return ok;
}
bool sheet_read(const char *name, const uint8_t *rom, const uint8_t *file, size_t size, Bytes *raw) {
    Drawing *d = malloc(IN_FILE * sizeof *d);
    uint8_t *tiles = malloc(512 * 33);
    int height = 0, count = d && tiles ? look_up_file(name, rom, d, &height) : 0;
    Picture sheet = { 0 };
    bool ok = count && png_read(file, size, &sheet) && sheet.height == height && sheet.width == SHEET;
    for (int i = 0; ok && i < count; i++) {
        if (!d[i].tiles) continue;
        ok = cut_out(&sheet, &d[i], tiles, tiles + 512 * 32);
        bytes_add(raw, tiles, 32 * (size_t)d[i].tiles);
    }
    picture_free(&sheet); free(d); free(tiles);
    return ok && !raw->bad;
}
