/* The asset files: writing them from the ROM, reading them back, checking them. docs/assets.md. After umihara-kawase/pc/assets.c (same author).
 *
 * An asset is a row of bytes of the ROM; its file on the disk may have another form, a WAV for a sample (assets_forms.c), and gives exactly those bytes again.
 * assets/contents.txt says what the folder holds: each file with its size, its checksum and the places in the ROM its bytes come from. The program's own list
 * (assets_table.h, made by tools/find_assets.py) says what it needs. So a folder made by another version of the program goes on working as long as
 * everything needed is in it, and the ROM is not asked for again. A file must be exactly what was in the ROM: the original's code trusts its data. */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "assets_files.h"
#include "assets_forms.h"

typedef struct { uint32_t at, size; } AssetPiece;
typedef struct { const char *name; int first, count; uint32_t size; uint64_t check; } AssetFile;
#include "assets_table.h"

enum { FILES = sizeof asset_files / sizeof *asset_files, CONTENTS_LIMIT = 4 << 20, FILE_LIMIT = 16 << 20, NAME = 100 };
/* version 1: all files are plain, and the lines have no number of bytes in the ROM */
static const char contents_name[] = "contents.txt", first_line[] = "dkc2 assets 2", older_line[] = "dkc2 assets 1";

void (*assets_progress)(int done, int of);

typedef struct { uint8_t rom[ASSETS_ROM], held[ASSETS_ROM]; int files, known; } Image;       /* known: files that this program would write as well */
static uint8_t *held;
static bool as_we_write;
bool assets_older(void) { return !as_we_write; }
bool assets_held(uint32_t at) { return !held || held[at % ASSETS_ROM]; }

static bool fail(char *err, size_t n, const char *format, ...) {
    va_list a;
    va_start(a, format);
    vsnprintf(err, n, format, a);
    va_end(a);
    return false;
}
static void path_of(char path[1400], const char *folder, const char *name) { snprintf(path, 1400, "%.1200s/%s", folder, name); }
static const char *last_part(const char *path) {      /* "assets", for the messages */
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    return name;
}
bool assets_there(const char *folder) {
    char path[1400];
    path_of(path, folder, contents_name);
    if (file_exists(path)) return true;
    for (int i = 0; i < FILES; i++) { path_of(path, folder, asset_files[i].name); if (file_exists(path)) return true; }
    return false;
}

/* ---- writing ---- */

typedef struct { char *text; size_t size, room; } Text;
static bool add(Text *t, const char *format, ...) {
    if (t->room - t->size < 400) {
        char *more = realloc(t->text, t->room * 2 + 4096);
        if (!more) return false;
        t->text = more; t->room = t->room * 2 + 4096;
    }
    va_list a;
    va_start(a, format);
    t->size += (size_t)vsnprintf(t->text + t->size, t->room - t->size, format, a);
    va_end(a);
    return true;
}

static bool write_files(const uint8_t *rom, const char *folder, char *err, size_t n) {
    char path[1400];
    Text t = { 0 };
    bool ok = add(&t, "%s\n"
        "# These files were made from your own ROM of Donkey Kong Country 2. The program needs all of them and nothing else: keep them, do not change them, do not pass them on.\n"
        "# Below: file, bytes, checksum; then the places in the ROM where the bytes were. What the files are: docs/assets.md of the project.\n", first_line);
    uint8_t *body = malloc(ASSETS_ROM);
    ok = ok && body;
    folder_create(folder);
    for (int i = 0; ok && i < FILES; i++) {
        const AssetFile *f = &asset_files[i];
        Bytes file = { 0 };
        uint32_t size = 0;
        for (int k = 0; k < f->count; k++) { const AssetPiece *p = &asset_pieces[f->first + k]; memcpy(body + size, rom + p->at, p->size); size += p->size; }
        char name[NAME];
        snprintf(name, sizeof name, "%s", f->name);
        for (char *slash = name; (slash = strchr(slash, '/')); *slash++ = '/') { *slash = 0; path_of(path, folder, name); folder_create(path); }
        path_of(path, folder, f->name);
        if (!form_write(f->name, rom, body, size, &file)) ok = fail(err, n, "%s cannot be made.", path);
        else if (!file_put(path, file.data, file.size)) ok = fail(err, n, "%s cannot be written. Is the disk full?", path);
        ok = ok && add(&t, "%s %u %08x %u\n", f->name, (unsigned)file.size, (unsigned)crc32_of(file.data, file.size), (unsigned)size);
        bytes_free(&file);
        for (int k = 0; ok && k < f->count; k++) ok = add(&t, k % 12 ? " %x+%x" : k ? "\n  %x+%x" : "  %x+%x", (unsigned)asset_pieces[f->first + k].at, (unsigned)asset_pieces[f->first + k].size);
        ok = ok && add(&t, "\n");
        if (ok && assets_progress) assets_progress(i + 1, 2 * FILES);
    }
    if (ok) folder_to_disk(folder);
    for (int i = 0; ok && i < FILES; i++) {           /* only now wait for the disk: it has been writing in the meantime, and this way it is many times faster */
        path_of(path, folder, asset_files[i].name);
        if (!file_to_disk(path)) ok = fail(err, n, "%s cannot be written. Is the disk full?", path);
        if (ok && assets_progress) assets_progress(FILES + i + 1, 2 * FILES);
    }
    ok = ok && add(&t, "end %08x\n", (unsigned)crc32_of(t.text, t.size));
    path_of(path, folder, contents_name);
    if (ok) ok = player_write(path, t.text, t.size) || fail(err, n, "%s cannot be written. Is the disk full?", path);
    else if (!*err) fail(err, n, "There is not enough memory.");
    free(body); free(t.text);
    return ok;
}

/* ---- reading ---- */

static bool good_name(const char *s) {                /* small letters, digits, - _ . and /, never .. or a / at the start */
    if (*s == '/' || strstr(s, "..")) return false;
    for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || strchr("-_./", *s))) return false;
    return true;
}
/* one file of the list; *at stands behind its line and moves over its places */
static bool read_file(Image *m, const char *folder, const char *name, unsigned long size, unsigned long check, unsigned long bytes_in_rom, char **at, char *err, size_t n) {
    const char *base = last_part(folder);
    char path[1400];
    int64_t is;
    path_of(path, folder, name);
    if (!file_is_there(path, &is)) return fail(err, n, "The file %s/%s is missing.", base, name);
    if ((uint64_t)is != size) return fail(err, n, "The file %s/%s is damaged: it has %lld bytes instead of %lu.", base, name, (long long)is, size);
    size_t got;
    uint8_t *data = (uint8_t *)player_read(path, FILE_LIMIT, &got);
    if (!data) return fail(err, n, "The file %s/%s cannot be read.", base, name);
    Bytes raw = { 0 };
    bool ok = got == size && crc32_of(data, got) == check && form_read(name, m->rom, data, got, &raw) && raw.size == bytes_in_rom;
    free(data);
    if (!ok) fail(err, n, "The file %s/%s is damaged: its contents are not what this program wrote.", base, name);
    size_t used = 0;
    while (ok && used < raw.size) {
        char *end;
        unsigned long from = strtoul(*at, &end, 16), bytes = *end == '+' ? strtoul(end + 1, &end, 16) : 0;
        ok = bytes && from < ASSETS_ROM && bytes <= ASSETS_ROM - from && bytes <= raw.size - used;
        for (unsigned long i = 0; ok && i < bytes; i++) ok = !m->held[from + i] || m->rom[from + i] == raw.data[used + i];      /* two files may share a byte */
        if (!ok) { fail(err, n, "The file %s/%s is damaged.", base, contents_name); break; }
        memcpy(m->rom + from, raw.data + used, bytes);
        memset(m->held + from, 1, bytes);
        used += bytes;
        *at = end;
    }
    bytes_free(&raw);
    return ok;
}
static bool read_contents(Image *m, const char *folder, char *text, size_t size, char *err, size_t n) {
    char *end = size > 13 ? text + size - 13 : text;                 /* "end 01234567\n" */
    unsigned check;
    if (size <= 13 || memcmp(end, "end ", 4) || sscanf(end + 4, "%8x", &check) != 1 || crc32_of(text, (size_t)(end - text)) != check)
        return fail(err, n, "The file %s/%s is damaged.", last_part(folder), contents_name);
    bool older = !strncmp(text, older_line, sizeof older_line - 1);
    m->files = m->known = 0;
    if ((!older && strncmp(text, first_line, sizeof first_line - 1)) || text[sizeof first_line - 1] != '\n')
        return fail(err, n, "The folder %s was made by a version of this program that I do not know.", last_part(folder));
    *end = 0;
    for (int late = 0; late < 2; late++)                              /* some files can only be read when the others are there */
    for (char *at = strchr(text, '\n'); at && (at += strspn(at, " \n")) && *at; ) {
        if (*at == '#') { at = strchr(at, '\n'); continue; }
        char name[NAME];
        unsigned long bytes, sum, raw;
        int used = 0;
        bool good = older ? sscanf(at, "%99s %lu %8lx%n", name, &bytes, &sum, &used) == 3 : sscanf(at, "%99s %lu %8lx %lu%n", name, &bytes, &sum, &raw, &used) == 4;
        if (older) raw = bytes;
        if (!good || !used || !good_name(name) || !bytes || bytes > FILE_LIMIT || !raw || raw > ASSETS_ROM)
            return fail(err, n, "The file %s/%s is damaged.", last_part(folder), contents_name);
        at += used;
        if (form_is_late(name) != late) {
            for (;;) {                                                /* over its places in the ROM */
                char *word = at + strspn(at, " \n"), *plus = word + strspn(word, "0123456789abcdef");
                if (*plus != '+') break;
                at = plus + strcspn(plus, " \n");
            }
            continue;
        }
        if (!read_file(m, folder, name, bytes, sum, raw, &at, err, n)) return false;
        m->files++;
        for (int i = 0; i < FILES; i++) if (!strcmp(name, asset_files[i].name) && raw == asset_files[i].size) { m->known++; break; }
    }
    return true;
}
/* is everything there that this program needs, and is it what was in the ROM? */
static bool check_image(Image *m, const char *folder, char *err, size_t n) {
    uint8_t *body = malloc(ASSETS_ROM);
    bool ok = body || fail(err, n, "There is not enough memory.");
    for (int i = 0; ok && i < FILES; i++) {
        const AssetFile *f = &asset_files[i];
        uint32_t size = 0;
        bool all = true;
        for (int k = 0; k < f->count; k++) {
            const AssetPiece *p = &asset_pieces[f->first + k];
            all = all && !memchr(m->held + p->at, 0, p->size);
            memcpy(body + size, m->rom + p->at, p->size); size += p->size;
        }
        if (sha1_begin(body, size) == f->check) {         /* right, also if an older version left out some zeros of it as empty */
            for (int k = 0; !all && k < f->count; k++) memset(m->held + asset_pieces[f->first + k].at, 1, asset_pieces[f->first + k].size);
        } else if (all) ok = fail(err, n, "The file %s/%s is damaged: its contents are not what was in the ROM.", last_part(folder), f->name);
        else ok = fail(err, n, "The folder %s was made by another version of this program and lacks a part of the game that this one needs (%s).", last_part(folder), f->name);
    }
    free(body);
    /* The files hold the whole ROM (tools/find_assets.py, "Nothing is left out" in docs/assets.md), so after this no byte is left that the game could read and no file has given.
     * If the table ever lost a stretch, the game would read zeros there in silence, and that only in the play that gets there: so say it here, at every start. */
    if (ok && memchr(m->held, 0, ASSETS_ROM)) ok = fail(err, n, "This program's list of the files in %s does not cover the whole game. That is a fault of the program, not of your files.", last_part(folder));
    return ok;
}

static Image *read_folder(const char *folder, char *err, size_t n) {
    char path[1400];
    size_t size;
    path_of(path, folder, contents_name);
    if (!file_exists(path)) { fail(err, n, "The file %s/%s is missing.", last_part(folder), contents_name); return NULL; }
    char *text = player_read(path, CONTENTS_LIMIT, &size);
    if (!text) { fail(err, n, "The file %s/%s cannot be read.", last_part(folder), contents_name); return NULL; }
    Image *m = calloc(1, sizeof *m);
    if (!m) fail(err, n, "There is not enough memory.");
    bool ok = m && read_contents(m, folder, text, size, err, n) && check_image(m, folder, err, n);
    free(text);
    if (!ok) { free(m); return NULL; }
    return m;
}

bool assets_load(const char *folder, uint8_t *rom, char *err, size_t n) {
    Image *m = read_folder(folder, err, n);
    if (!m) return false;
    if (!held && !(held = malloc(ASSETS_ROM))) { free(m); return fail(err, n, "There is not enough memory."); }
    memcpy(rom, m->rom, ASSETS_ROM);
    memcpy(held, m->held, ASSETS_ROM);
    as_we_write = m->files == FILES && m->known == FILES;
    free(m);
    return true;
}

/* takes away what this program wrote there, and nothing else: whatever else lies in the folder stays, and then the folder does, too */
static void remove_folder(const char *folder) {
    char path[1400];
    size_t size;
    path_of(path, folder, contents_name);
    char *text = player_read(path, CONTENTS_LIMIT, &size);
    for (int i = 0; i < FILES; i++) {
        path_of(path, folder, asset_files[i].name); file_remove(path); folder_remove(path);       /* an empty folder of that name is no file, but in the way */
        strcat(path, ".new"); file_remove(path);
    }
    for (char *at = text; at && *at; at = strchr(at, '\n') ? strchr(at, '\n') + 1 : NULL) {       /* files of another version */
        char name[NAME];
        if (*at == '#' || *at == ' ' || sscanf(at, "%99s", name) != 1 || !good_name(name) || !strchr(name, '/')) continue;
        path_of(path, folder, name); file_remove(path);
    }
    free(text);
    path_of(path, folder, contents_name); file_remove(path);
    for (int i = 0; i < FILES; i++) {
        char name[NAME];
        snprintf(name, sizeof name, "%s", asset_files[i].name);
        for (char *slash; (slash = strrchr(name, '/')); ) { *slash = 0; path_of(path, folder, name); folder_remove(path); }
    }
    folder_remove(folder);
}

void assets_tidy(const char *folder) {
    char left[1300];
    for (int i = 0; i < 10; i++) {
        if (i) snprintf(left, sizeof left, "%.1200s.old%d", folder, i); else snprintf(left, sizeof left, "%.1200s.new", folder);
        if (folder_is_there(left)) remove_folder(left);
    }
}

bool assets_install(const uint8_t *rom, const char *folder, char *err, size_t n) {
    char fresh[1300], old[1300];
    *err = 0;
    assets_tidy(folder);
    snprintf(fresh, sizeof fresh, "%.1200s.new", folder);
    if (!write_files(rom, fresh, err, n)) { remove_folder(fresh); return false; }
    Image *m = read_folder(fresh, err, n);
    if (!m) { remove_folder(fresh); return false; }
    bool same = true;
    for (uint32_t i = 0; i < ASSETS_ROM; i++) if (m->held[i] && m->rom[i] != rom[i]) same = false;
    free(m);
    if (!same) { remove_folder(fresh); return fail(err, n, "What was written into %s is not what was read back. Is the disk all right?", fresh); }
    *old = 0;
    if (folder_is_there(folder)) {                    /* a damaged one: out of the way first, so that at no moment two halves are mixed */
        for (int i = 1; i < 10; i++) { snprintf(old, sizeof old, "%.1200s.old%d", folder, i); if (!folder_is_there(old)) break; }
        if (!folder_rename(folder, old)) { remove_folder(fresh); return fail(err, n, "The folder %s cannot be replaced. Is one of its files open in another program?", folder); }
    }
    if (!folder_rename(fresh, folder)) {
        if (*old) folder_rename(old, folder);
        remove_folder(fresh);
        return fail(err, n, "The folder %s cannot be made.", folder);
    }
    if (*old) remove_folder(old);
    return true;
}
