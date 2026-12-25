/* Files of the player: where they live, finding a ROM, the "open file" dialog. Reading and writing single files: assets_files.c.
 * After umihara-kawase/pc/ui_files.c (same author). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#include <commdlg.h>
#define getcwd _getcwd
#else
#include <dirent.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
#include "ui_api.h"

char program_folder[1024], player_folder[1024], user_folder[1024];

/* ---- the folders ---- */
char *player_path(const char *name) {
    static char paths[4][1200];
    static int n;
    char *p = paths[n = (n + 1) % 4];
    snprintf(p, sizeof paths[0], "%s%s", player_folder, name);
    return p;
}
static bool writable(const char *folder) {
    char path[1200];
    snprintf(path, sizeof path, "%sdkc2.test~", folder);
    FILE *f = file_open(path, "wb");
    if (!f) return false;
    bool ok = fputc('x', f) != EOF;
    ok = !fclose(f) && ok;
    file_remove(path);
    return ok;
}
/* did the program write here before? A battery memory or a ROM beside the program may be an emulator's, so there they do not count */
static bool has(const char *folder, const char *name) {
    char path[1200];
    snprintf(path, sizeof path, "%s%s", folder, name);
    return file_exists(path) || folder_is_there(path);
}
static bool used_beside_program(void) { return has(program_folder, "dkc2.ini") || has(program_folder, "assets/contents.txt"); }
static bool used_by_user(void) {
    return has(user_folder, "dkc2.ini") || has(user_folder, "dkc2.srm") || has(user_folder, "dkc2.srm.bak") || has(user_folder, "dkc2.sfc") || has(user_folder, "states") || has(user_folder, "assets");
}
bool files_choose_folder(const char *forced) {
    char *base = SDL_GetBasePath();
    if (base) snprintf(program_folder, sizeof program_folder, "%s", base);
    SDL_free(base);
    if (forced) {
        size_t n = strlen(forced);
        folder_create(forced);
        char here[512] = "";
        bool whole = *forced == '/' || *forced == '\\' || (n > 1 && forced[1] == ':');
        if (!whole && !getcwd(here, sizeof here - 1)) *here = 0;
        if (*here) strcat(here, "/");
        snprintf(player_folder, sizeof player_folder, "%s%s%s", here, forced, n && forced[n - 1] != '/' && forced[n - 1] != '\\' ? "/" : "");
        return writable(player_folder);
    }
    /* Beside the program, if one can write there; else the system's usual place. Versions until 2026-12-24 always took the usual place: whoever has files
     * there keeps them there, saves and all. Nothing is ever moved from one to the other. */
    char *own = SDL_GetPrefPath("", "dkc2");          /* makes it */
    snprintf(user_folder, sizeof user_folder, "%s", own ? own : "");
    SDL_free(own);
    bool beside = *program_folder && writable(program_folder);
    if (beside && (!*user_folder || used_beside_program() || !used_by_user())) {
        strcpy(player_folder, program_folder);
        if (*user_folder) folder_remove(user_folder);  /* goes only if it is empty: it was made just now */
        return true;
    }
    snprintf(player_folder, sizeof player_folder, "%s", *user_folder ? user_folder : program_folder);
    return writable(player_folder);
}
const char *files_assets_folder(void) {               /* beside the program is enough, for a copy that lies where one cannot write */
    static char path[1200];
    const char *const base[2] = { player_folder, program_folder };
    for (int i = 0; i < 2; i++) {
        snprintf(path, sizeof path, "%sassets", base[i]);
        if (folder_is_there(path)) return path;
    }
    return NULL;
}

/* ---- a ROM lying about ---- */
static bool maybe_rom(const char *folder, const char *name, bool (*each)(const char *path)) {
    const char *dot = strrchr(name, '.');
    char path[1400];
    int64_t size;
    if (!dot || (SDL_strcasecmp(dot, ".sfc") && SDL_strcasecmp(dot, ".smc"))) return false;
    snprintf(path, sizeof path, "%s%s", folder, name);
    return file_is_there(path, &size) && (size == 0x400000 || size == 0x400200) && each(path);
}
bool files_find_roms(const char *folder, bool (*each)(const char *path)) {
    bool taken = false;
#ifdef _WIN32
    char pattern[1200], name[MAX_PATH * 3];
    WIN32_FIND_DATAW e;
    snprintf(pattern, sizeof pattern, "%s*", folder);
    HANDLE d = FindFirstFileW(file_wide(pattern, 0), &e);
    if (d == INVALID_HANDLE_VALUE) return false;
    do if (WideCharToMultiByte(CP_UTF8, 0, e.cFileName, -1, name, sizeof name, NULL, NULL)) taken = maybe_rom(folder, name, each);
    while (!taken && FindNextFileW(d, &e));
    FindClose(d);
#else
    DIR *d = opendir(*folder ? folder : ".");
    for (struct dirent *e; d && !taken && (e = readdir(d)); ) taken = maybe_rom(folder, e->d_name, each);
    if (d) closedir(d);
#endif
    return taken;
}

/* ---- "open file", in a thread of its own so that the window stays alive ---- */
static SDL_atomic_t dialog_state;
static char dialog_path[1024];
static int SDLCALL dialog_run(void *unused) {
    int state = DIALOG_MISSING;
    (void)unused;
    *dialog_path = 0;
#ifdef _WIN32
    static wchar_t file[1024];
    OPENFILENAMEW o = { .lStructSize = sizeof o, .lpstrFile = file, .nMaxFile = 1024, .lpstrTitle = L"Your Donkey Kong Country 2 ROM",
                        .lpstrFilter = L"SNES ROM (*.sfc, *.smc)\0*.sfc;*.smc\0All files\0*.*\0", .Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY };
    *file = 0;
    state = DIALOG_CANCELLED;
    if (GetOpenFileNameW(&o) && WideCharToMultiByte(CP_UTF8, 0, file, -1, dialog_path, sizeof dialog_path, NULL, NULL)) state = DIALOG_CHOSEN;
#else
    static const char *const commands[] = {
#ifdef __APPLE__
        "osascript -e 'POSIX path of (choose file with prompt \"Your Donkey Kong Country 2 ROM\")' 2>/dev/null",
#endif
        "zenity --file-selection --title='Your Donkey Kong Country 2 ROM' --file-filter='SNES ROM | *.sfc *.smc *.SFC *.SMC' --file-filter='All files | *' 2>/dev/null",
        "kdialog --title 'Your Donkey Kong Country 2 ROM' --getopenfilename . 'SNES ROM (*.sfc *.smc *.SFC *.SMC)' 2>/dev/null",
    };
    for (size_t i = 0; i < sizeof commands / sizeof *commands && state == DIALOG_MISSING; i++) {
        FILE *p = popen(commands[i], "r");
        if (!p) continue;
        if (!fgets(dialog_path, sizeof dialog_path, p)) *dialog_path = 0;
        int status = pclose(p);
        dialog_path[strcspn(dialog_path, "\n")] = 0;
        if (*dialog_path) state = DIALOG_CHOSEN;
        else if (WIFEXITED(status) && WEXITSTATUS(status) == 1) state = DIALOG_CANCELLED;      /* 127: there is no such program */
    }
#endif
    SDL_AtomicSet(&dialog_state, state);
    return 0;
}
void dialog_start(void) {
    if (SDL_AtomicGet(&dialog_state) == DIALOG_OPEN) return;
    if (getenv("DKC2_NO_DIALOG")) { SDL_AtomicSet(&dialog_state, DIALOG_MISSING); return; }     /* tests: never a window on somebody's screen */
    SDL_AtomicSet(&dialog_state, DIALOG_OPEN);
    SDL_Thread *t = SDL_CreateThread(dialog_run, "open file", NULL);
    if (t) SDL_DetachThread(t); else SDL_AtomicSet(&dialog_state, DIALOG_MISSING);
}
int dialog_result(char *path, size_t n) {             /* an answer is given once */
    int state = SDL_AtomicGet(&dialog_state);
    if (state == DIALOG_CHOSEN) snprintf(path, n, "%s", dialog_path);
    if (state != DIALOG_OPEN) SDL_AtomicSet(&dialog_state, DIALOG_NONE);
    return state;
}

/* ---- PNG, not compressed ---- */
static uint8_t *big32(uint8_t *p, uint32_t v) { for (int i = 3; i >= 0; i--) *p++ = (uint8_t)(v >> (8 * i)); return p; }
static uint8_t *chunk(uint8_t *start, const char *name, uint8_t *end) {      /* start: room for size and name, already followed by the content */
    big32(start, (uint32_t)(end - start - 8));
    memcpy(start + 4, name, 4);
    return big32(end, crc32_of(start + 4, (size_t)(end - start - 4)));
}
bool picture_write(const char *path, const uint32_t *xrgb, int w, int h) {
    size_t row = 1 + (size_t)w * 3, body = row * (size_t)h, blocks = body / 65535 + 1;
    uint8_t *file = malloc(body + blocks * 5 + 200), *p = file;
    if (!file) return false;
    memcpy(p, "\x89PNG\r\n\x1a\n", 8); p += 8;
    uint8_t *begin = p;
    p = big32(big32(p + 8, (uint32_t)w), (uint32_t)h);
    memcpy(p, "\x08\x02\0\0\0", 5);
    p = chunk(begin, "IHDR", p + 5);
    begin = p; p += 8;
    *p++ = 0x78; *p++ = 0x01;
    uint32_t a = 1, b = 0;
    size_t left = body, room = 0;
    #define OUT(v) do { \
        if (!room) { room = left < 65535 ? left : 65535; *p++ = left == room; *p++ = (uint8_t)room; *p++ = (uint8_t)(room >> 8); *p++ = (uint8_t)~room; *p++ = (uint8_t)(~room >> 8); } \
        *p = (uint8_t)(v); a = (a + *p++) % 65521; b = (b + a) % 65521; room--; left--; } while (0)
    for (int y = 0; y < h; y++) {
        OUT(0);
        for (int x = 0; x < w; x++, xrgb++) { OUT(*xrgb >> 16); OUT(*xrgb >> 8); OUT(*xrgb); }
    }
    p = big32(p, b << 16 | a);
    p = chunk(begin, "IDAT", p);
    p = chunk(p, "IEND", p + 8);
    bool ok = player_write_soon(path, file, (size_t)(p - file));
    free(file);
    return ok;
}
