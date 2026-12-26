/* Reads its own small configuration: sections, keys, lists; what is wrong is told with its line. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;
enum { NUMBER, FLAG, WORD, LIST };
static struct { int speed, size; int loud; char title[16]; int steps[6]; int step_count; } config = {.speed = 3, .title = "none"};
static const struct { const char *section, *key; int kind; void *to; } keys[] = {
    {"view", "speed", NUMBER, &config.speed}, {"view", "size", NUMBER, &config.size}, {"sound", "loud", FLAG, &config.loud},
    {"view", "title", WORD, config.title}, {"sound", "steps", LIST, config.steps}, {0},
};
static int errors, reads;
static const char *const files[] = {
    "[view]\nspeed = 5\n; a note\n size=0x20\ntitle = Dark Magician\n[sound]\nloud = yes\nsteps = 1, 2,3 , 40\n",
    "speed = 9\n[view\n[view]\nspeed\ntitle =\nsize = -7\n[sound]\nloud = no\nsteps = 9,8,7,6,5,4,3\nnothing = 1\n",
};
static void complain(int line, const char *format, ...)
{
    char text[80];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    host->log(host, "line %d: %s", line, text);
    errors++;
}
static char *trim(char *text)
{
    char *end;
    while (*text && isspace((unsigned char)*text)) text++;
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) *--end = 0;
    return text;
}
static int list(const char *from, int *to, int most)
{
    int n = 0;
    char *end;
    for (;;) {
        long value = strtol(from, &end, 10);
        if (end == from) break;
        if (n == most) return -1;
        to[n++] = (int)value;
        while (*end == ' ') end++;
        if (*end != ',') break;
        from = end + 1;
    }
    return n;
}
static int set(const char *section, const char *key, char *value, int line)
{
    int i, n;
    for (i = 0; keys[i].key; i++) {
        if (strcmp(keys[i].section, section) || strcmp(keys[i].key, key)) continue;
        if (!*value) { complain(line, "%s has no value", key); return 0; }
        switch (keys[i].kind) {
        case NUMBER: config.speed = !strcmp(key, "speed") ? (int)strtol(value, NULL, 0) : config.speed; if (!strcmp(key, "size")) config.size = (int)strtol(value, NULL, 0); break;
        case FLAG: config.loud = !strcmp(value, "yes") || !strcmp(value, "1"); break;
        case WORD: strncpy(config.title, value, sizeof config.title - 1), config.title[sizeof config.title - 1] = 0; break;
        case LIST:
            if ((n = list(value, config.steps, 6)) < 0) { complain(line, "%s: more than %d", key, 6); return 0; }
            config.step_count = n;
        }
        return 1;
    }
    complain(line, "no %s in [%s]", key, section);
    return 0;
}
static int parse(const char *text)
{
    char line[64], section[16] = "";
    int number = 0, good = 0;
    while (*text) {
        size_t n = 0;
        char *p, *equals;
        while (*text && *text != '\n') { if (n < sizeof line - 1) line[n++] = *text; text++; }
        if (*text) text++;
        line[n] = '\0';
        number++;
        p = trim(line);
        if (!*p || *p == ';') continue;
        if (*p == '[') {
            char *close = strchr(p, ']');
            if (!close) { complain(number, "no ]"); goto next; }
            *close = 0;
            snprintf(section, sizeof section, "%s", p + 1);
            goto next;
        }
        equals = strchr(p, '=');
        if (!equals) { complain(number, "\"%s\" is no key", p); goto next; }
        *equals++ = 0;
        good += set(section, trim(p), trim(equals), number);
next:   ;
    }
    return good;
}
static void frame(void)
{
    static int frames;
    int i, sum = 0;
    if (frames++ % 50) return;
    i = parse(files[reads++ % 2]);
    for (int k = 0; k < config.step_count; k++) sum += config.steps[k] * (k + 1);
    host->log(host, "%d good, %d errors: speed %d, size %d, %s, \"%s\", %d", i, errors, config.speed, config.size, config.loud ? "loud" : "quiet", config.title, sum);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame;
    return 1;
}
