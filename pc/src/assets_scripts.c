/* Scripts as text (docs/assets.md, "Scripts"): the animations of the objects, the songs and the sound effects, the spawn scripts. A script is a row of commands of different lengths; in the file each command is a line
 * that begins with its name, and its numbers follow as in the other text files: two hexadecimal digits for each byte, the highest first. A number alone in a line is a byte
 * that is no command (or that nothing was seen to lead to). `1234:` in front only says where the line is, `#` begins a remark; neither is read.
 * So the way back is the same for every kind: a name gives the command's byte, a number its bytes, and a line must be as long as its command is. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets_forms.h"
#include "native.h"

/* numbers: 1, 2 = so many bytes; r = the address of a routine (2 bytes); p = a place in the same file (2 bytes), followed when the scripts are looked for */
typedef struct { int code; const char *name, *numbers; uint8_t then; const char *about; } Command;        /* code -1: the name stands for no byte */
enum { ON, END, GOES, MAY_GO };                       /* after it: the next command; nothing; the place it names; both */

/* ---- animations: bank $F9, docs/anim.md, c/anim.c ---- */
static const Command animation[] = {
    { -1,   "show", "12", ON, "time in frames, picture (4 * its number in sprites/)" },
    { 0x80, "again", "", END, "from the beginning; a 00 follows nearly always, which nothing reads" },
    { 0x81, "call", "r", ON, "a routine in bank $B9" },
    { 0x82, "go_to", "p", GOES, "place" },
    { 0x83, "wait_for", "r", ON, "routine: goes on when it says so, else the picture stays and it is asked again in the next frame" },
    { 0x84, "each_frame", "r", ON, "routine that is called at the end of each frame from now on, 0000 = none" },
    { 0x85, "rider", "122", ON, "time, picture, picture of the animal that is ridden" },
    { 0x86, "rider_at", "12222", ON, "time, picture, picture of the animal, where the animal is: x, y" },
    { 0x87, "ride_at", "1222", ON, "time, picture, where the animal is: x, y" },
    { 0x88, "ride_place", "22", ON, "where the animal is: x, y" },
    { 0x89, "holder", "122", ON, "as rider, for the thing that is carried" },
    { 0x8A, "holder_at", "12222", ON, "as rider_at" },
    { 0x8B, "hold_at", "1222", ON, "as ride_at" },
    { 0x8C, "hold_place", "22", ON, "as ride_place; in no script" },
    { 0x8D, "partner", "1222", ON, "time, picture, picture and a value for the partner" },
    { 0x8E, "sound", "2", ON, "effect" },
    { 0x8F, "if", "rp", MAY_GO, "routine, place: goes there if the routine says so" },
    { 0x90, "call_and_start", "r2", END, "routine, animation: calls it, then that animation begins" },
    { 0x91, "gosub", "1p", MAY_GO, "field of the object, place: goes there and keeps the way back in the field" },
    { 0x92, "return", "1", END, "field of the object: the way back" },
    { 0x93, "sound_if_near", "2", ON, "effect, unless the object is far away" },
    { 0x94, "again_94", "", END, "as again, the second byte that does it; in no script" },
    { 0 }
};

static unsigned get16(const uint8_t *p) { return p[0] | p[1] << 8; }
static const Command *command_of(const Command *list, int code) {
    for (const Command *c = list; c->name; c++) if (c->code == code) return c;
    return NULL;
}
static size_t length_of(const Command *c) {
    size_t n = (c->code >= 0) + (c->code > 0xFF);     /* a command of the spawn scripts is a word */
    for (const char *k = c->numbers; *k; k++) n += *k == '1' || *k == 'n' ? 1 : 2;
    return n;
}
/* the name that the readable C gives the routine at that address, or NULL */
static const char *routine_name(uint32_t address) {
    for (int lo = 0, hi = native_count - 1; lo <= hi; ) {
        int mid = (lo + hi) / 2;
        if (native_table[mid].addr == address) return native_table[mid].name;
        if (native_table[mid].addr < address) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}
/* one line: where, name, numbers, and the name of a routine as a remark */
static void command_line(Bytes *out, const Command *c, const uint8_t *p, size_t at, unsigned place, uint32_t bank, const char *remark) {
    const char *known = NULL;
    size_t k = at + (c->code >= 0) + (c->code > 0xFF);
    bytes_text(out, "%04X: %s", place, c->name);
    for (const char *n = c->numbers; *n; n++) {
        if (*n == '1') bytes_text(out, " %02X", p[k++]);
        else {
            if (*n == 'r' && get16(p + k)) known = routine_name(bank | get16(p + k));
            bytes_text(out, " %04X", get16(p + k)); k += 2;
        }
    }
    if (known) bytes_text(out, "    # %s", known);
    else if (remark) bytes_text(out, "    # %s", remark);
    bytes_text(out, "\n");
}
static void legend(Bytes *out, const Command *list) {
    for (const Command *c = list; c->name; c++) bytes_text(out, "#   %-15s %s\n", c->name, c->about);
}

/* The scripts are found by following them: from the places that `begin` holds, command after command, to every place a command names. -> for each byte 1 where a
 * command begins that something leads to. What is of use only to one kind: a command of an animation is its byte if that is $80 or more, else a picture. */
static uint8_t *follow(const Command *list, const uint8_t *p, size_t size, const uint16_t *begin, size_t count) {
    uint8_t *mark = calloc(size + 1, 1);
    uint16_t *todo = malloc((count + size + 1) * sizeof *todo);
    size_t left = 0;
    if (!mark || !todo) { free(mark); free(todo); return NULL; }
    for (size_t i = 0; i < count; i++) if (begin[i] && begin[i] < size && !mark[begin[i]]) { mark[begin[i]] = 2; todo[left++] = begin[i]; }
    while (left) {
        size_t at = todo[--left];
        if (mark[at] == 1) continue;                  /* reached from the command before it in the meantime */
        for (;;) {
            const Command *c = command_of(list, p[at] < 0x80 ? -1 : p[at]);
            size_t n = c ? length_of(c) : 0;
            if (!c || at + n > size) { if (mark[at] == 2) mark[at] = 0; break; }      /* not a command: left as numbers */
            mark[at] = 1;
            size_t k = at + (c->code >= 0);
            for (const char *d = c->numbers; *d; k += *d == '1' ? 1 : 2, d++) {
                size_t to = *d == 'p' ? get16(p + k) : size;
                if (to < size && !mark[to]) { mark[to] = 2; todo[left++] = (uint16_t)to; }
            }
            if (c->then == END || c->then == GOES) break;
            at += n;
            if (at >= size || mark[at] == 1) break;
        }
    }
    free(todo);
    return mark;
}

static bool animations_write(const uint8_t *p, size_t size, Bytes *out) {
    size_t first = size;                              /* the list ends where the first script begins */
    for (size_t i = 0; i + 4 <= first; i += 4) if (get16(p + i) && get16(p + i) < first) first = get16(p + i);
    if (first % 4 || first >= size || size > 0x10000) return false;
    uint16_t *begin = malloc(first / 4 * sizeof *begin);
    if (!begin) return false;
    for (size_t i = 0; i < first / 4; i++) begin[i] = (uint16_t)get16(p + 4 * i);
    uint8_t *mark = follow(animation, p, size, begin, first / 4);
    free(begin);
    if (!mark) return false;
    bytes_text(out, "# The animations of the objects: bank $F9 from its beginning (docs/anim.md of the project). Numbers are hexadecimal, a word is written as one reads it.\n"
                    "# list: for each animation where its script begins (0000 = none) and a value for the object.\n"
                    "# scripts: a command in each line. A number alone is a byte that is no command. The commands:\n");
    legend(out, animation);
    bytes_text(out, "list:\n");
    for (size_t i = 0; i < first; i += 4) bytes_text(out, "%03X: %04X %04X\n", (unsigned)(i / 4), get16(p + i), get16(p + i + 2));
    bytes_text(out, "scripts:\n");
    bool pad = false;                                 /* behind `again`: a 00 there is not the time of a picture */
    for (size_t at = first; at < size; ) {
        size_t end = at;
        while (end < size && mark[end] != 1) end++;   /* up to there nothing in the list leads: commands of scripts that only the game's code names, or bytes between scripts */
        for (bool told = false; at < end; ) {
            const Command *c = command_of(animation, p[at] < 0x80 ? -1 : p[at]);
            if (c && at + length_of(c) <= end && !(pad && !p[at])) {
                command_line(out, c, p, at, (unsigned)at, 0xB90000, told ? NULL : "from here on: no script of the list leads here");
                at += length_of(c); pad = c->then == END; told = true;
            } else { bytes_text(out, "%04X: %02X\n", (unsigned)at, p[at]); at++; pad = false; }
        }
        if (at < size) {
            const Command *c = command_of(animation, p[at] < 0x80 ? -1 : p[at]);
            command_line(out, c, p, at, (unsigned)at, 0xB90000, NULL);
            at += length_of(c); pad = c->then == END;
        }
    }
    free(mark);
    return !out->bad;
}

/* ---- songs and sound effects: docs/sound.md ----
 * A block for the sound chip's memory: where it goes, how many words, the data. A song's data begins with a tune: the places of its 8 channels, its tempo and the tempo of the
 * effects; if the song has several tunes, their places follow. Effects begin with their number and their places. Everything else is commands, a note among them is its byte
 * and, unless a length was set for all notes, its length. Places are those in the sound chip's memory. */
static const Command sound[] = {
    { -1,   "block", "22", ON, "where in the sound chip's memory the data goes, and how many words it is" },
    { -1,   "tune", "2222222211", ON, "the places of the 8 channels (0000 = none), tempo, tempo of the effects" },
    { -1,   "tune_at", "2", ON, "place of a tune of this song; the first is the one at the beginning" },
    { -1,   "effects", "2", ON, "how many effects the block has" },
    { -1,   "effect_at", "2", ON, "place of an effect" },
    { 0x00, "end", "", END, "of the channel; an effect gives the voice back" },
    { 0x01, "sample", "1", ON, "its number among the song's samples" },
    { 0x02, "volume", "11", ON, "left, right" },
    { 0x03, "go_to", "p", GOES, "place" },
    { 0x04, "call_times", "1p", MAY_GO, "how often, place" },
    { 0x05, "return", "", END, "" },
    { 0x06, "length_for_all", "1", ON, "length: the notes that follow have no length of their own" },
    { 0x07, "length_each", "", ON, "each note has its own length again" },
    { 0x08, "slide_up", "11111", ON, "pitch slide with each note: delay, interval, steps, change, steps back" },
    { 0x09, "slide_down", "11111", ON, "the same downwards" },
    { 0x0A, "slide_off", "", ON, "" },
    { 0x0B, "tempo", "1", ON, "" },
    { 0x0C, "tempo_add", "1", ON, "" },
    { 0x0D, "vibrato", "111", ON, "half period, interval, change" },
    { 0x0E, "vibrato_off", "", ON, "" },
    { 0x0F, "vibrato_later", "1111", ON, "half period, interval, change, delay" },
    { 0x10, "envelope", "11", ON, "the chip's two bytes (ADSR)" },
    { 0x12, "fine_tune", "1", ON, "signed" },
    { 0x13, "transpose", "1", ON, "semitones, signed" },
    { 0x14, "transpose_add", "1", ON, "" },
    { 0x15, "echo", "111", ON, "feedback, left, right" },
    { 0x16, "echo_on", "", ON, "for this voice" },
    { 0x17, "echo_off", "", ON, "for this voice" },
    { 0x18, "echo_filter", "11111111", ON, "the chip's 8 values" },
    { 0x19, "noise_clock", "1", ON, "" },
    { 0x1A, "noise_on", "", ON, "for this voice" },
    { 0x1B, "noise_off", "", ON, "" },
    { 0x1C, "keep_1", "1", ON, "a note, played later by kept_1" },
    { 0x1D, "keep_2", "1", ON, "a note, played later by kept_2" },
    { 0x1E, "volume_pairs", "1111", ON, "two pairs of volumes: left, right, left, right" },
    { 0x1F, "echo_length", "1", ON, "delay; clears the echo's memory" },
    { 0x20, "volume_pair_1", "", ON, "takes the first pair" },
    { 0x21, "call", "p", MAY_GO, "place, once" },
    { 0x22, "voice", "1111111", ON, "all at once: sample, transposition, fine tune, left, right, envelope (2 bytes)" },
    { 0x23, "volume_both", "1", ON, "" },
    { 0x24, "volume_of_tune", "1", ON, "percent, for all channels of the tune" },
    { 0x26, "bend_up", "1111", ON, "slide up and back to the note: delay, interval, steps, change" },
    { 0x27, "bend_down", "1111", ON, "" },
    { 0x2B, "long_lengths", "", ON, "from here on a note's length is two bytes, the high one first" },
    { 0x2C, "short_lengths", "", ON, "one byte again" },
    { 0x30, "echo_off_30", "", ON, "as echo_off" },
    { 0x31, "volume_pair_2", "", ON, "takes the second pair" },
    { 0x32, "echo_off_32", "", ON, "as echo_off" },
    { 0x80, "rest", "n", ON, "length" },
    { 0xE0, "kept_1", "n", ON, "the note that keep_1 named; length" },
    { 0xE1, "kept_2", "n", ON, "the note that keep_2 named; length" },
    { 0 }
};
/* the notes $81-$DF: twelve to the octave. The names take the lowest for a C, which is probably not what is heard: that depends on the sample and the transposition */
enum { NOTE_FIRST = 0x81, NOTE_LAST = 0xDF, FIXED = 1, WIDE = 2 };
static const char *const note_names[12] = { "c-", "c#", "d-", "d#", "e-", "f-", "f#", "g-", "g#", "a-", "a#", "b-" };
static void note_name(char name[8], int code) { snprintf(name, 8, "%s%d", note_names[(code - NOTE_FIRST) % 12], (code - NOTE_FIRST) / 12); }
static bool is_note(int code) { return code >= 0x80 && code <= 0xE1; }
static size_t note_length(unsigned state) { return state & FIXED ? 1 : state & WIDE ? 3 : 2; }

typedef struct { const uint8_t *p; size_t size; unsigned base; uint8_t *mark, *after; } Tune;      /* mark: 1 + the state in which the command there is read; after: 1 + the state after the call of that place */
/* follows a channel from `at` on -> the state at its end */
static unsigned tune_follow(Tune *t, unsigned at, unsigned state, int depth) {
    for (;;) {
        size_t o = at - t->base;
        if (at < t->base || o >= t->size || t->mark[o]) return state;
        int c = t->p[o];
        const Command *k = is_note(c) ? NULL : command_of(sound, c);
        size_t n = is_note(c) ? note_length(state) : k ? length_of(k) : 0;
        if (!n || o + n > t->size) return state;
        t->mark[o] = (uint8_t)(1 + state);
        if (k && k->then == END) return state;
        if (k && k->then != ON) {                     /* the place is the last of its numbers */
            unsigned place = get16(t->p + o + n - 2);
            size_t to = place - t->base;
            if (k->then == GOES) { at = place; continue; }
            if (place >= t->base && to < t->size) {   /* a call: what it leaves, if that is known by now */
                if (t->after[to]) state = t->after[to] - 1u;
                else if (!t->mark[to] && depth < 16) { state = tune_follow(t, place, state, depth + 1); t->after[to] = (uint8_t)(1 + state); }
            }
        }
        if (c == 0x06) state |= FIXED;
        if (c == 0x07) state &= ~(unsigned)FIXED;
        if (c == 0x2B) state |= WIDE;
        if (c == 0x2C) state &= ~(unsigned)WIDE;
        at += (unsigned)n;
    }
}
static void sound_line(Bytes *out, const uint8_t *p, size_t o, unsigned base, size_t n, const char *remark) {
    int c = p[o];
    if (c >= NOTE_FIRST && c <= NOTE_LAST) {
        char name[8];
        note_name(name, c);
        bytes_text(out, "%04X: %s", base + (unsigned)o, name);
        for (size_t i = 1; i < n; i++) bytes_text(out, " %02X", p[o + i]);
        bytes_text(out, remark ? "    # %s\n" : "\n", remark);
    } else if (is_note(c)) {
        bytes_text(out, "%04X: %s", base + (unsigned)o, command_of(sound, c)->name);
        for (size_t i = 1; i < n; i++) bytes_text(out, " %02X", p[o + i]);
        bytes_text(out, remark ? "    # %s\n" : "\n", remark);
    } else command_line(out, command_of(sound, c), p, o, base + (unsigned)o, 0, remark);      /* the place in front is the one in the sound chip's memory */
}
static const Command *sound_word(const char *name) { for (const Command *c = sound; c->name; c++) if (!strcmp(c->name, name)) return c; return NULL; }
static void head_line(Bytes *out, const char *name, const uint8_t *p, size_t o, unsigned place) {
    const Command *c = sound_word(name);
    size_t k = o;
    if (place) bytes_text(out, "%04X: %s", place, name); else bytes_text(out, "%s", name);
    for (const char *n = c->numbers; *n; n++) { if (*n == '1') bytes_text(out, " %02X", p[k++]); else { bytes_text(out, " %04X", get16(p + k)); k += 2; } }
    bytes_text(out, "\n");
}
static bool sound_write(const uint8_t *raw, size_t size, bool effects, Bytes *out) {
    if (size < 4 || size > 0x10000) return false;
    const uint8_t *p = raw + 4;
    unsigned base = get16(raw);
    size_t n = size - 4, table = 0;
    Tune t = { p, n, base, calloc(n + 1, 1), calloc(n + 1, 1) };
    uint8_t *head = calloc(n + 1, 1);                 /* 1 a tune begins, 2 the place of a tune or an effect */
    bool ok = t.mark && t.after && head;
    bytes_text(out, effects ? "# Sound effects: a block for the sound chip (docs/sound.md of the project). Numbers are hexadecimal; the place in front of a line is the one in the chip's memory.\n"
                            : "# A song: a block for the sound chip (docs/sound.md of the project). Numbers are hexadecimal; the place in front of a line is the one in the chip's memory.\n");
    bytes_text(out, "# A line is a command or a note with its length; a number alone is a byte that is no command. From `c-0` to `b-7` (the last note is a#7) the notes go up by semitones;\n"
                    "# the name of the lowest as a C is only a name, probably not what is heard. A note has no length behind length_for_all, and two bytes behind long_lengths. The commands:\n");
    legend(out, sound);
    if (ok) head_line(out, "block", raw, 0, 0);
    if (ok && effects && n >= 2) {
        size_t count = get16(p);
        if (2 + 2 * count <= n) {
            table = 2 + 2 * count;
            for (size_t i = 0; i < count; i++) { head[2 + 2 * i] = 2; tune_follow(&t, get16(p + 2 + 2 * i), 0, 0); }
        }
    } else if (ok && n >= 18) {
        head[0] = 1;
        size_t low = n;                               /* the list of the tunes ends where the first of them, or a channel, begins */
        for (int i = 0; i < 8; i++) if (get16(p + 2 * i) > base && get16(p + 2 * i) - base < low) low = get16(p + 2 * i) - base;
        table = 18;
        if (n >= 20 && get16(p + 18) == base)
            while (table + 2 <= low && get16(p + table) >= base && get16(p + table) - base + 18 <= n) {
                size_t at = get16(p + table) - base;
                head[table] = 2; table += 2;
                if (at >= table && at < low) low = at;
                if (at) head[at] = 1;
            }
        for (size_t o = 0; o < n; o++) if (head[o] == 1) for (int i = 0; i < 8; i++) if (get16(p + o + 2 * i)) tune_follow(&t, get16(p + o + 2 * i), 0, 0);
    }
    unsigned state = 0;                               /* for what nothing leads to: as if it were read after the line before it */
    bool told = false;
    for (size_t o = 0; ok && o < n; ) {
        if (effects && !o && table) { head_line(out, "effects", p, 0, base); o = 2; continue; }
        if (head[o] == 2) { head_line(out, effects ? "effect_at" : "tune_at", p, o, base + (unsigned)o); o += 2; continue; }
        if (head[o] == 1 && o + 18 <= n) { head_line(out, "tune", p, o, base + (unsigned)o); o += 18; continue; }
        size_t end = o + 1;                           /* a command does not run into the next thing that is known */
        while (end < n && !t.mark[end] && !head[end]) end++;
        int c = p[o];
        if (t.mark[o]) { state = t.mark[o] - 1u; told = false; }
        size_t len = is_note(c) ? note_length(state) : command_of(sound, c) ? length_of(command_of(sound, c)) : 0;
        if (o < table || !len || o + len > end || (!t.mark[o] && !c)) { bytes_text(out, "%04X: %02X\n", base + (unsigned)o, c); o++; continue; }
        sound_line(out, p, o, base, len, t.mark[o] || told ? NULL : "from here on: nothing leads here");
        if (!t.mark[o]) told = true;
        if (c == 0x06) state |= FIXED;
        if (c == 0x07) state &= ~(unsigned)FIXED;
        if (c == 0x2B) state |= WIDE;
        if (c == 0x2C) state &= ~(unsigned)WIDE;
        o += len;
    }
    free(t.mark); free(t.after); free(head);
    return ok && !out->bad;
}

/* ---- spawn scripts: bank $FF from the list at $FF047E on (docs/loader.md, run_script in c/loader_spawn.c) ----
 * What a new object gets: a row of words. A word below $8000 is a field of the object, and its value follows; from $8000 on it is a command. The scripts are found from the list
 * of 274 at the beginning and from the list of the kinds of things ($FBE800, objects/script_numbers.txt), and from the scripts that others include. */
static const Command spawn[] = {
    { -1,     "set", "22", ON, "field of the object (docs/objects.md), value" },
    { 0x8000, "end", "", END, "" },
    { 0x8100, "animation", "2", ON, "its number in objects/animations.txt: starts it" },
    { 0x8300, "include", "p", MAY_GO, "another script, as if it stood here" },
    { 0x8400, "colours", "2", ON, "address of the 15 colours in bank FD (palettes/objects_*.png)" },
    { 0x8500, "flips", "2", ON, "bits: mirrored, priority" },
    { 0x8600, "beside", "22", ON, "x, y from the object that makes it, mirrored with it" },
    { 0x8700, "set_mirrored", "22", ON, "field, value: negated if the maker looks left" },
    { 0x8800, "where_touched", "", ON, "at the place where two things touched" },
    { 0x8900, "shared_tiles", "2222", ON, "type, colours (address), address of the tiles, bank and how many: tiles that all objects of the type share" },
    { 0x8A00, "fields", "2222222222222", ON, "13 fields in a fixed order: 46 42 4C 4E 52 28 22 2C 20 24 26 3A 36" },
    { 0x8B00, "flips_stage", "2", ON, "as flips, one priority higher in stages with flag 02" },
    { 0x8C00, "colours_8c", "2", ON, "as colours" },
    { 0x8D00, "colours_number", "2", ON, "number of the colours in the list at $FD5FEE" },
    { 0x8E00, "shared_tiles_number", "2222", ON, "as shared_tiles, colours by number" },
    { 0 }
};
enum { SPAWN_PLACE = 0x047E, SPAWN_LIST = 274, SPAWN_FIELDS = 0x80, KINDS_OF_THINGS = 0x3BE800 };
static const Command *spawn_at(const uint8_t *p, size_t at, size_t end) {
    if (at + 2 > end) return NULL;
    unsigned word = get16(p + at);
    const Command *c = word & 0x8000 ? command_of(spawn, (int)word) : word < SPAWN_FIELDS ? command_of(spawn, -1) : NULL;
    return c && c->name && at + length_of(c) <= end ? c : NULL;
}
/* -> where the script that begins at `at` ends, or 0 if it does not read as one up to its `end` */
static size_t spawn_end(const uint8_t *p, size_t at, size_t end) {
    for (int n = 0; n < 400; n++) {
        const Command *c = spawn_at(p, at, end);
        if (!c) return 0;
        at += length_of(c);
        if (c->then == END) return at;
    }
    return 0;
}
/* a row that nothing leads to counts as a script only if what it includes is a script that something leads to */
static size_t spawn_alone(const uint8_t *p, size_t at, size_t end, const uint8_t *mark) {
    size_t to = spawn_end(p, at, end);
    for (size_t k = at; k < to; k += length_of(spawn_at(p, k, end))) {
        unsigned place = get16(p + k + 2);
        if (spawn_at(p, k, end)->then == MAY_GO && (place < SPAWN_PLACE || place - SPAWN_PLACE >= end || !mark[place - SPAWN_PLACE])) return 0;
    }
    return get16(p + at) ? to : 0;
}
static void spawn_follow(const uint8_t *p, size_t size, uint8_t *mark, unsigned place, int depth) {
    size_t at = place - SPAWN_PLACE;
    if (place < SPAWN_PLACE || at >= size || !spawn_end(p, at, size)) return;
    while (!mark[at]) {
        const Command *c = spawn_at(p, at, size);
        mark[at] = 1;
        if (c->then == MAY_GO && depth < 8) spawn_follow(p, size, mark, get16(p + at + 2), depth + 1);
        if (c->then == END) return;
        at += length_of(c);
    }
}
static bool spawn_write(const uint8_t *rom, const uint8_t *p, size_t size, Bytes *out) {
    if (size < 2 * SPAWN_LIST || size > 0x10000 - SPAWN_PLACE) return false;
    uint8_t *mark = calloc(size + 1, 1);
    if (!mark) return false;
    for (size_t i = 0; i < SPAWN_LIST; i++) spawn_follow(p, size, mark, get16(p + 2 * i), 0);
    for (size_t k = 0; k < 0x1800 && get16(rom + KINDS_OF_THINGS + k); k += 2) spawn_follow(p, size, mark, get16(rom + KINDS_OF_THINGS + k), 0);
    bytes_text(out, "# Spawn scripts: what a new object gets (docs/loader.md of the project). Bank $FF from $FF047E on; numbers are hexadecimal, the place in front of a line is the one in the bank.\n");
    bytes_text(out, "# list: the 274 scripts that the game's code asks for by number; some of its entries are no scripts. The kinds of things have theirs in objects/script_numbers.txt.\n");
    bytes_text(out, "# scripts: a command in each line. A number alone is a word (or a last byte) that no script was found in: tables of other parts of the game lie between the scripts. The commands:\n");
    legend(out, spawn);
    bytes_text(out, "list:\n");
    for (size_t i = 0; i < SPAWN_LIST; i++) bytes_text(out, "%d: %04X\n", (int)i, get16(p + 2 * i));
    bytes_text(out, "scripts:\n");
    for (size_t at = 2 * SPAWN_LIST; at < size; ) {
        if (mark[at]) { const Command *c = spawn_at(p, at, size); command_line(out, c, p, at, SPAWN_PLACE + (unsigned)at, 0, NULL); at += length_of(c); continue; }
        size_t end = at, script;
        while (end < size && !mark[end]) end++;
        if ((script = spawn_alone(p, at, end, mark))) {         /* reads as a script, though nothing was found that leads to it */
            for (bool told = false; at < script; told = true) {
                const Command *c = spawn_at(p, at, end);
                command_line(out, c, p, at, SPAWN_PLACE + (unsigned)at, 0, told ? NULL : "from here on: nothing leads here, probably a script");
                at += length_of(c);
            }
        } else if (at + 2 <= end) { bytes_text(out, "%04X: %04X\n", SPAWN_PLACE + (unsigned)at, get16(p + at)); at += 2; }
        else { bytes_text(out, "%04X: %02X\n", SPAWN_PLACE + (unsigned)at, p[at]); at++; }
    }
    free(mark);
    return !out->bad;
}

/* ---- by the file's name ---- */
static const Command *kind_of(const char *name) {
    if (!strcmp(name, "objects/animations.txt")) return animation;
    if (!strcmp(name, "objects/spawn_scripts.txt")) return spawn;
    if ((!strncmp(name, "sound/song_", 11) || !strncmp(name, "sound/effects_", 14)) && name_ends(name, ".txt") && strncmp(name, "sound/song_list", 15) && strncmp(name, "sound/song_samples", 18)
        && strncmp(name, "sound/song_effects", 18)) return sound;
    return NULL;
}
bool script_is(const char *name) { return kind_of(name) != NULL; }
bool script_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file) {
    const Command *kind = kind_of(name);
    if (kind == animation) return animations_write(raw, size, file);
    if (kind == spawn) return spawn_write(rom, raw, size, file);
    if (kind == sound) return sound_write(raw, size, !strncmp(name, "sound/effects_", 14), file);
    return false;
}

static int digit(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* The way back, the same for every kind. A word in small letters is a command's name, digits are a number; a line with a name must have exactly the command's bytes. */
bool script_read(const char *name, const uint8_t *file, size_t size, Bytes *raw) {
    const Command *kind = kind_of(name);
    if (!kind) return false;
    for (size_t at = 0; at < size; ) {
        size_t line_from = raw->size, want = 0;
        bool named = false, any_length = false;
        while (at < size && file[at] != '\n') {
            uint8_t c = file[at];
            size_t end = at;
            if (c == ' ') { at++; continue; }
            if (c == '#') { while (at < size && file[at] != '\n') at++; break; }
            while (end < size && file[end] != ' ' && file[end] != '\n') end++;
            if (file[end - 1] == ':') { at = end; continue; }                    /* where the line is, or a heading */
            if (c >= 'a' && c <= 'z') {
                const Command *found = NULL;
                int note = 0;
                for (const Command *k = kind; k->name && !found; k++) if (strlen(k->name) == end - at && !memcmp(k->name, file + at, end - at)) found = k;
                if (!found && kind == sound && end - at == 3 && file[at + 2] >= '0' && file[at + 2] <= '7')
                    for (int i = 0; i < 12; i++) if (!memcmp(note_names[i], file + at, 2)) note = NOTE_FIRST + 12 * (file[at + 2] - '0') + i;
                if ((!found && (note < NOTE_FIRST || note > NOTE_LAST)) || named || raw->size != line_from) return false;
                named = true; want = found ? length_of(found) : 0;
                any_length = !found || strchr(found->numbers, 'n');                /* a note: its length is none, one or two bytes */
                if (!found) bytes_u8(raw, (unsigned)note);
                else if (found->code > 0xFF) bytes_u16(raw, (unsigned)found->code);
                else if (found->code >= 0) bytes_u8(raw, (unsigned)found->code);
            } else {
                size_t digits = end - at;
                if (digits % 2 || digits > 6) return false;
                for (size_t i = 0; i < digits; i++) if (digit(file[at + i]) < 0) return false;
                for (size_t i = digits; i; i -= 2) bytes_u8(raw, (unsigned)(digit(file[at + i - 2]) << 4 | digit(file[at + i - 1])));
            }
            at = end;
        }
        if (named && (any_length ? raw->size - line_from < 1 || raw->size - line_from > 3 : raw->size - line_from != want)) return false;
        at++;
    }
    return !raw->bad;
}
