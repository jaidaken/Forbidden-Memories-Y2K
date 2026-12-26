/* rules.cfg: a config language with sections, nesting, expressions and includes of defaults.
 *   speed = 3 * (2 + 1)
 *   [side "left"]
 *   color = #FF8000 ; note
 *   names = "one", 'two', three
 */
#include "types.h"
#include "pc/mods/modapi.h"
#include <ctype.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { T_END, T_NAME, T_NUMBER, T_STRING, T_PUNCT, T_ERROR } TokenKind;
typedef struct { TokenKind kind; long number; char text[24]; int line; } Token;
typedef struct { const char *p; int line; Token now; int errors; } Lexer;

typedef struct { char name[12]; u32 color; s16 offset; bool loud; u8 names_count; char names[4][8]; } Side;
typedef struct { int speed, size; unsigned flags; Side sides[2]; } Config;

typedef enum { K_INT, K_FLAGS, K_BOOL } KeyKind;
typedef struct { const char *name; KeyKind kind; int minimum, maximum; int *place; } Key;

static const MemoriesModHost *host;
static Config config, defaults = { .speed = 2, .size = 10, .sides = { { "left", 0xFF0000, -8, true }, { "right", 0x0000FF, 8 } } };
static const Key keys[] = {
    { "speed", K_INT, 1, 99, &config.speed },
    { "size", K_INT, -50, 50, &config.size },
};
static int loads, bad;
static u16 before;
static char last_error[64];

static void fail(Lexer *lexer, const char *what, const char *detail)
{
    if (lexer->errors++ == 0) snprintf(last_error, sizeof last_error, "%d: %s '%s'", lexer->now.line, what, detail ? detail : "");
}

static void next(Lexer *lexer)
{
    const char *p = lexer->p;
    Token *t = &lexer->now;
    size_t n = 0;
    t->text[0] = 0, t->number = 0;
again:
    while (isspace((unsigned char)*p)) if (*p++ == '\n') lexer->line++;
    if (*p == ';') { while (*p && *p != '\n') p++; goto again; }
    t->line = lexer->line;
    if (!*p) t->kind = T_END;
    else if (isalpha((unsigned char)*p) || *p == '_') {
        for (t->kind = T_NAME; isalnum((unsigned char)*p) || *p == '_'; p++) if (n < sizeof t->text - 1) t->text[n++] = *p;
        t->text[n] = 0;
    } else if (isdigit((unsigned char)*p) || *p == '#') {
        char *end;
        t->kind = T_NUMBER;
        if (*p == '#') t->number = (long)strtoul(p + 1, &end, 16);
        else t->number = strtol(p, &end, 0);
        p = end;
    } else if (*p == '"' || *p == '\'') {
        const char quote = *p++;
        t->kind = T_STRING;
        while (*p && *p != quote) {
            char c = *p++;
            if (c == '\\' && *p) switch (c = *p++) { case 'n': c = '\n'; break; case 't': c = '\t'; break; }
            if (n < sizeof t->text - 1) t->text[n++] = c;
        }
        t->text[n] = 0;
        if (*p) p++;
        else t->kind = T_ERROR;
    } else {
        t->kind = T_PUNCT;
        t->text[0] = *p++, t->text[1] = '\0';
    }
    lexer->p = p;
}

static bool is(const Lexer *lexer, char c) { return lexer->now.kind == T_PUNCT && lexer->now.text[0] == c; }
static bool accept(Lexer *lexer, char c) { return is(lexer, c) && (next(lexer), true); }

static long expression(Lexer *lexer);
static long factor(Lexer *lexer)
{
    long value = 0;
    if (accept(lexer, '-')) return -factor(lexer);
    if (accept(lexer, '(')) { value = expression(lexer); if (!accept(lexer, ')')) fail(lexer, "no )", NULL); return value; }
    if (lexer->now.kind == T_NUMBER) { value = lexer->now.number; next(lexer); }
    else { fail(lexer, "a number, not", lexer->now.text); next(lexer); }
    return value;
}
static long term(Lexer *lexer)
{
    long value = factor(lexer);
    for (;;) {
        if (accept(lexer, '*')) value *= factor(lexer);
        else if (accept(lexer, '/')) { const long by = factor(lexer); if (by) value /= by; else fail(lexer, "divided by", "0"); }
        else return value;
    }
}
static long expression(Lexer *lexer)
{
    long value = term(lexer);
    while (is(lexer, '+') || is(lexer, '-')) {
        const int sign = lexer->now.text[0] == '+' ? 1 : -1;
        next(lexer);
        value += sign * term(lexer);
    }
    return value;
}

static Side *side_named(const char *name)
{
    Side *s;
    for (s = config.sides; s < config.sides + 2; s++) if (!strcmp(s->name, name)) return s;
    return NULL;
}

static void side_key(Lexer *lexer, Side *side, const char *key)
{
    if (!strcmp(key, "color")) side->color = expression(lexer);
    else if (!strcmp(key, "offset")) side->offset = expression(lexer);
    else if (!strcmp(key, "loud")) { side->loud = !strcmp(lexer->now.text, "yes") || lexer->now.number; next(lexer); }
    else if (!strcmp(key, "names")) {
        side->names_count = 0;
        do {
            if (side->names_count < 4) {
                char *to = side->names[side->names_count++];
                strncpy(to, lexer->now.text, sizeof side->names[0] - 1);
                to[sizeof side->names[0] - 1] = 0;
            }
            next(lexer);
        } while (accept(lexer, ','));
    } else { fail(lexer, "no key", key); next(lexer); }
}

static void parse(const char *text)
{
    Lexer lexer = { text, 1 };
    Side *side = NULL;
    config = defaults;
    last_error[0] = 0;
    next(&lexer);
    while (lexer.now.kind != T_END && lexer.errors < 8) {
        char key[24];
        size_t i;
        if (accept(&lexer, '[')) {
            next(&lexer);
            if (!(side = side_named(lexer.now.text))) fail(&lexer, "no side", lexer.now.text);
            next(&lexer);
            if (!accept(&lexer, ']')) fail(&lexer, "no ]", lexer.now.text);
            continue;
        }
        if (lexer.now.kind != T_NAME) { fail(&lexer, "a key, not", lexer.now.text); next(&lexer); continue; }
        strcpy(key, lexer.now.text);
        next(&lexer);
        if (!accept(&lexer, '=')) { fail(&lexer, "no = after", key); continue; }
        if (side) { side_key(&lexer, side, key); continue; }
        for (i = 0; i < sizeof keys / sizeof *keys && strcmp(keys[i].name, key); i++) {}
        if (i == sizeof keys / sizeof *keys) { fail(&lexer, "no key", key); next(&lexer); continue; }
        {
            const long value = expression(&lexer);
            const Key *k = keys + i;
            *k->place = value < k->minimum ? k->minimum : value > k->maximum ? k->maximum : (int)value;
        }
    }
    bad += lexer.errors;
    loads++;
}

static const char *const samples[] = {
    "speed = 3 * (2 + 1) ; nine\nsize = -4 - -7 * 2\n[side \"left\"]\ncolor = #FF8000\noffset = 40000\nnames = \"one\", 'two\\n', three, four, five\n",
    "size = 1000000 * 1000000\n[side right]\nloud = yes\ncolour = 1\nnames = a_very_long_name_that_is_cut_somewhere_here,b\noffset = 010 + 0x10\n",
    "speed 4\nspeed = (1\n[side top]\noffset = 7 / 0\n= 3\nsize = \"open",
    "",
    "speed = -7 / 2 + 5\n[side \"right\"] loud = 1 color = #123456789 offset = -(3 + 4) * 2",
};

static void frame(void)
{
    const u16 pad = host->pad(host, 0);
    if (pad & ~before & 0xF0) {
        parse(samples[(loads + (pad & 0x10 ? 1 : 0)) % (sizeof samples / sizeof samples[0])]);
        host->log(host, "%d loads, %d bad, last \"%s\"", loads, bad, last_error);
    }
    before = pad;
}

static void overlay(void)
{
    int i, k;
    char line[96];
    snprintf(line, sizeof line, "speed %d size %d", config.speed, config.size);
    host->draw_text(host, 10, 10, line, 0xFFFFFF, 1);
    for (i = 0; i < 2; i++) {
        const Side *s = &config.sides[i];
        int n = snprintf(line, sizeof line, "%-6s %+d %s %#x", s->name, s->offset, s->loud ? "loud" : "quiet", s->color);
        for (k = 0; k < s->names_count; k++) n += snprintf(line + n, sizeof line - n, "%c%s", k ? ',' : ' ', s->names[k]);
        host->draw_text(host, 10, 30 + 20 * i, line, s->color & 0xFFFFFF, 1);
    }
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    parse(samples[0]);
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    return 1;
}
