/* Characters: whole texts, and arrays of them that are walked and changed. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const MemoriesModHost *host;
static struct { u32 seen; s16 last[3]; } state;
static const char *const NAMES[] = {"Kuriboh", "Dark Magician", "Blue-Eyes", "\xC3\x9C-2"};
typedef struct { char name[12]; int size; } Named;

static int letters(const char *text)
{
    int n = 0;
    for (; *text; text++) if (isalpha((unsigned char)*text)) n++;
    return n;
}
static void lower(char *text)
{
    while (*text) {
        *text = (char)tolower((unsigned char)*text);
        text++;
    }
}
static const char *kind(int n) { return n < 0 ? NULL : n & 1 ? "odd" : "even"; }

static s32 formats(s32 a, s32 b)
{
    char line[24];
    int whole = snprintf(line, sizeof line, "%d|%5u|%-4x|%c", a, (unsigned)b & 0xFFF, a, 'A' + (b & 15));
    host->log(host, "line %s %d%% %s", line, whole, kind(b & 7));
    host->log(host, "%08X %+d %.3s %lld", (unsigned)a, b, NAMES[a & 3], (long long)a * b);
    return whole + (int)strlen(line);
}
static s32 comparing(s32 a, s32 b)
{
    const char *x = NAMES[a & 3], *y = NAMES[b & 3], *k = kind(a);
    return (strcmp(x, y) == 0) + 2 * (strcmp(x, y) < 0) + 4 * !strncmp(x, "Blue", 4) + 8 * (k != NULL && !strcmp(k, "odd")) + 16 * (int)strlen(x) + (*x == 'K');
}
static s32 walks(s32 a, s32 b)
{
    char word[32], *dash;
    strcpy(word, NAMES[a & 3]);
    lower(word);
    dash = strchr(word, '-');
    if (dash != NULL) *dash = '_';
    host->log(host, "%s %d", word, letters(word));
    word[b & 3] = '\0';
    return letters(word) + letters(NAMES[b & 3]) * 100 + word[0] + (dash ? (int)(dash - word) : -1);
}
static s32 cutting(s32 a, s32 b)
{
    Named one = {"abc", 3}, two;
    strncpy(one.name, NAMES[a & 3], sizeof one.name - 1);
    one.name[sizeof one.name - 1] = '\0';
    two = one;
    two.name[b & 7] = 0;
    snprintf(one.name, sizeof one.name, "%s!", two.name);
    host->log(host, "%s %s %d", one.name, two.name, one.size);
    return one.name[0] ? (int)strlen(one.name) : -1;
}
static s32 reading(s32 a, s32 b)
{
    static const char *const TEXTS[] = {" 42 cards", "-7", "0x1F", "cards", "+12,3", "99999"};
    const char *text = TEXTS[(a & 0xFF) % 6];
    char *end;
    long n = strtol(text, &end, b & 1 ? 0 : 10);
    if (end == text) return -1;
    return (s32)n * 100 + *end + atoi(text);
}
static s32 game_text(s32 a, s32 b)
{
    const u8 *p = gTest_abText;
    int n = 0;
    while (*p && *p < 0xF0) n = n * 7 + *p++;
    gTest_abText[a & 15] = (u8)b;
    host->log(host, "%s", (const char *)gTest_abText);
    return n + (int)(p - gTest_abText);
}
static s32 states(s32 a, s32 b)
{
    int i;
    for (i = 2; i > 0; i--) state.last[i] = state.last[i - 1];
    state.last[0] = (s16)a;
    state.seen += (u32)b;
    return (s32)state.seen + state.last[2];
}
static void line_out(FILE *file, const char *text) { fwrite(text, 1, strlen(text), file); }
static s32 files(s32 a, s32 b)
{
    char line[16];
    int n = 0, i;
    FILE *file = host->open_data(host, "notes.txt", a & 1 ? "w" : "a");
    if (file == NULL) return -1;
    line_out(file, "first\n");
    for (i = 0; i < (b & 3); i++) {
        snprintf(line, sizeof line, "%d of %s\n", i, NAMES[i]);
        line_out(file, line);
    }
    fclose(file);
    if (host->open_data(host, "nothing.txt", "r") != NULL) return -2;
    file = host->open_data(host, "notes.txt", "r");
    while (fgets(line, sizeof line, file) != NULL) n = n * 3 + (int)strlen(line) + line[0];
    fseek(file, 2, SEEK_SET);
    if (fgets(line, 4, file)) host->log(host, "%s", line);
    n += (int)ftell(file) * 1000;
    fclose(file);
    return n;
}

s32 Pieces_Texts(s32 which, s32 a, s32 b)
{
    static s32 (*const pieces[])(s32, s32) = {formats, comparing, walks, cutting, reading, game_text, states, files};
    return which >= 0 && which < (s32)(sizeof pieces / sizeof pieces[0]) ? pieces[which](a, b) : -1;
}
int Pieces_TextsHost(const MemoriesModHost *from)
{
    host = from;
    return host->register_state(host, &state, sizeof state, 1);
}
