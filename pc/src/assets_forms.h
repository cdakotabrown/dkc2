/* The forms that the asset files have on the disk (docs/assets.md). An asset is a row of bytes as it was in the ROM; its file is something that other
 * programs can open, and says enough to make exactly those bytes again. The ending of the name says which form it is.
 * What the program reads here it has written itself; still, every length is checked. */
#ifndef ASSETS_FORMS_H
#define ASSETS_FORMS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* a growing block of memory. If there is not enough memory it stays as it is and `bad` is set. */
typedef struct { uint8_t *data; size_t size, room; bool bad; } Bytes;
void bytes_add(Bytes *b, const void *data, size_t size);
void bytes_u8(Bytes *b, unsigned v);
void bytes_u16(Bytes *b, unsigned v);                 /* little-endian, as the next */
void bytes_u32(Bytes *b, uint32_t v);
void bytes_free(Bytes *b);

/* raw: the bytes of the file `name`, out of the ROM. false: they are not what the form is for (or no memory) */
bool form_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file);
/* The way back; false: the file is not what form_write makes. rom: the 4 MiB as far as they are known by now. A file for which form_is_late is true is read
 * after all others and may look there: pictures need the lists that say where their parts lie. */
bool form_read(const char *name, const uint8_t *rom, const uint8_t *file, size_t size, Bytes *raw);
bool form_is_late(const char *name);

/* ---- for the forms ---- */
bool name_ends(const char *name, const char *ending);
void bytes_text(Bytes *b, const char *format, ...);

/* assets_png.c: a picture with up to 256 colours */
typedef struct { int width, height, colours; uint8_t *index, palette[256][3]; bool clear[256]; uint8_t *own; size_t own_size; } Picture;    /* own: a chunk "snES", if there is one */
bool picture_new(Picture *p, int width, int height);
void picture_free(Picture *p);
bool png_write(const Picture *p, Bytes *file);
bool png_read(const uint8_t *file, size_t size, Picture *p);
void zlib_pack(Bytes *out, const uint8_t *p, size_t n);
bool zlib_unpack(const uint8_t *p, size_t n, uint8_t *out, size_t want);          /* exactly so many bytes */

/* assets_pictures.c: sprites/pictures_*.json and .png */
bool heads_write(const char *name, const uint8_t *rom, Bytes *file);
bool heads_read(const uint8_t *file, size_t size, Bytes *raw);
bool sheet_write(const char *name, const uint8_t *rom, Bytes *file);
bool sheet_read(const char *name, const uint8_t *rom, const uint8_t *file, size_t size, Bytes *raw);
/* a line of 16 colours for a picture: those of the ROM at $FD0000 + address, or grey steps for 0; the first is see-through */
void colour_line(Picture *p, int line, const uint8_t *rom, unsigned address);

/* assets_tiles.c: tiles/ and palettes/ */
bool tiles_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file);
bool tiles_read(const uint8_t *file, size_t size, Bytes *raw);
bool colours_write(const char *name, const uint8_t *raw, size_t size, Bytes *file);
bool colours_read(const char *name, const uint8_t *file, size_t size, Bytes *raw);

/* assets_text.c: *.txt */
bool text_write(const char *name, const uint8_t *raw, size_t size, Bytes *file);
bool text_read(const uint8_t *file, size_t size, Bytes *raw);

/* assets_scripts.c: scripts as text, a command in each line */
bool script_is(const char *name);
bool script_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file);     /* rom: the spawn scripts are found from a list that lies elsewhere */
bool script_read(const char *name, const uint8_t *file, size_t size, Bytes *raw);

/* assets_packed.c: data and the record of how it was packed */
bool block_unpack(const uint8_t *packed, size_t size, Bytes *data, Bytes *record);
bool block_pack(const uint8_t *data, size_t size, const uint8_t *record, size_t length, Bytes *packed);
#endif
