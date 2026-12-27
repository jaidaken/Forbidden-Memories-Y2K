/* Library notes: a reader of short texts, with search, word wrap and pages. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COLUMNS 34
#define ROWS 6
#define UP 0x10
#define DOWN 0x40
#define LEFT 0x80
#define RIGHT 0x20
#define OK 0x4000
#define BACK 0x2000

typedef struct {
    const char *title;
    const char *body;
    char tag;
} Entry;

static const Entry entries[] = {
    { "Blue-Eyes", "This legendary dragon is a powerful engine of destruction. Virtually invincible, very few have faced this awesome creature and lived to tell the tale.", 'D' },
    { "dark magician", "The ultimate wizard in terms of attack and defense.\nHe is on sale nowhere.", 'M' },
    { "Kuriboh", "A small fiend\twith a tab and a_really_long_word_that_does_not_fit_in_one_line_of_the_box at all.", 'F' },
    { "Exodia", "", 'E' },
    { "Mystical Elf", "A delicate elf   that lacks offense, but has a terrific defense backed by mystical power.\n\nTwo lines above.", 'M' },
    { "Time Wizard", "Heads: 100%. Tails: \"%d\" & 'so on'.", 'M' },
};
#define ENTRIES ((int)(sizeof entries / sizeof entries[0]))

static const MemoriesModHost *host;
static char lines[24][COLUMNS + 1];
static int line_count;
static int selected, top, reading;
static u16 old;
static char query[16];
static char status[COLUMNS * 2];
static char shouted[32];
static int typing;

static char *skip_spaces(char *p) { while (*p == ' ' || *p == '\t') ++p; return p; }

static void push_line(const char *from, int length)
{
    char *to;
    if (line_count >= (int)(sizeof lines / sizeof *lines)) return;
    to = lines[line_count++];
    memcpy(to, from, length);
    to[length] = '\0';
}

static void wrap(const char *text)
{
    char line[COLUMNS + 1] = "";
    int used = 0;
    const char *p = text;
    line_count = 0;
    while (*p) {
        const char *word;
        int length;
        if (*p == '\n') { push_line(line, used); used = 0; line[0] = 0; p++; continue; }
        if (isspace((unsigned char)*p)) { p++; continue; }
        word = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        length = (int)(p - word);
        while (length > COLUMNS) {
            if (used) { push_line(line, used); used = 0; }
            push_line(word, COLUMNS);
            word += COLUMNS;
            length -= COLUMNS;
        }
        if (used + (used > 0) + length > COLUMNS) { push_line(line, used); used = 0; }
        if (used) line[used++] = ' ';
        memcpy(line + used, word, length);
        used += length;
        line[used] = '\0';
    }
    if (used) push_line(line, used);
}

static int contains(const char *text, const char *what)
{
    const size_t n = strlen(what);
    for (; *text; text++) {
        size_t i;
        for (i = 0; i < n && text[i] && tolower((unsigned char)text[i]) == tolower((unsigned char)what[i]); i++)
            ;
        if (i == n) return 1;
    }
    return n == 0;
}

static int visible(int index) { return contains(entries[index].title, query) || contains(entries[index].body, query); }

static int move(int from, int by)
{
    int next = from;
    do {
        next = (next + by + ENTRIES) % ENTRIES;
        if (visible(next)) return next;
    } while (next != from);
    return from;
}

static void shout(const char *text)
{
    char *to = shouted;
    int upper = 1;
    while (*text && to < shouted + sizeof shouted - 1) {
        const char c = *text++;
        *to++ = upper ? (char)toupper(c) : c;
        upper = c == ' ' || c == '-';
    }
    *to = 0;
}

static void describe(void)
{
    int words = 0, inside = 0;
    const char *p;
    char number[12];
    for (p = entries[selected].body; *p; ++p) {
        if (!isspace(*p)) { if (!inside) words++; inside = 1; }
        else inside = 0;
    }
    strcpy(status, "\"");
    strncat(status, entries[selected].title, 9);
    strcat(status, "\", ");
    snprintf(number, sizeof number, "%d", words);
    strcat(status, number);
    strcat(status, words == 1 ? " word" : " words");
    if (strstr(entries[selected].body, "  ")) strcat(status, "!");
    if (strrchr(status, 'w')) *strrchr(status, 'w') = 'W';
}

static void type(void)
{
    int key;
    while ((key = host->text_key(host)) != 0) {
        size_t length = strlen(query);
        if (key == 8) { if (length) query[length - 1] = 0; }
        else if (key == 13) { typing = 0; host->text_capture(host, 0); }
        else if (length + 1 < sizeof query) { query[length] = (char)key; query[length + 1] = 0; }
        if (!visible(selected)) selected = move(selected, 1);
    }
}

static void frame(void)
{
    const u16 pad = host->pad(host, 0), down = pad & ~old;
    old = pad;
    if (typing) { type(); return; }
    if (down & RIGHT) { typing = 1; memset(query, 0, sizeof query); host->text_capture(host, 1); return; }
    if (reading) {
        if (down & UP && top > 0) top--;
        if (down & DOWN && top + ROWS < line_count) top++;
        if (down & (BACK | LEFT)) reading = 0;
        return;
    }
    if (down & UP) selected = move(selected, -1);
    if (down & DOWN) selected = move(selected, +1);
    if (down & OK) {
        reading = 1, top = 0;
        wrap(entries[selected].body);
        shout(entries[selected].title);
        describe();
    }
}

static void overlay(void)
{
    char text[96];
    int i, y = 60;
    if (reading) {
        host->draw_text(host, 40, 40, shouted, 0xFFE0A0, 2);
        for (i = top; i < line_count && i < top + ROWS; i++, y += 14) host->draw_text(host, 40, y, lines[i], 0xFFFFFF, 1);
        snprintf(text, sizeof text, "%d-%d/%d  %.*s", line_count ? top + 1 : 0, i, line_count, 20, status);
        host->draw_text(host, 600 - host->text_width(host, text, 1), 200, text, 0xA0A0A0, 1);
        return;
    }
    for (i = 0; i < ENTRIES; i++) {
        if (!visible(i)) continue;
        snprintf(text, sizeof text, "%s[%c] %-14s|%*d|", i == selected ? "> " : "  ", entries[i].tag, entries[i].title, 5, (int)strlen(entries[i].body));
        host->draw_text(host, 40, y, text, i == selected ? 0xFFFF00 : 0xFFFFFF, 1);
        y += 14;
    }
    if (typing || query[0]) {
        snprintf(text, sizeof text, "Find: %s%s", query, typing ? "_" : "");
        host->draw_text(host, 40, 220, text, 0x80FF80, 1);
    }
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = 28;
    mod->frame = frame;
    mod->overlay = overlay;
    (void)skip_spaces;
    return 1;
}
