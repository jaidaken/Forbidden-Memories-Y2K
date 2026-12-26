/* A console: typed lines are split into words and looked up in a table of commands. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define LINES 6
#define WORDS 5
static const MemoriesModHost *host;
static char lines[LINES][48], typed[40];
static int first, length, beep_ = -1, vars[26];
typedef struct { const char *name; int least; void (*run)(int argc, char **argv); const char *help; } Command;

static void print(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(lines[first], sizeof lines[first], format, arguments);
    va_end(arguments);
    first = (first + 1) % LINES;
}
static int number(const char *word)
{
    if (isalpha((unsigned char)word[0]) && !word[1]) return vars[tolower((unsigned char)word[0]) - 'a'];
    return (int)strtol(word, NULL, 0);
}
static void do_set(int argc, char **argv)
{
    int value = argc > 2 ? number(argv[2]) : 0;
    vars[tolower((unsigned char)argv[1][0]) - 'a'] = value;
    print("%c is %d", argv[1][0], value);
}
static void do_sum(int argc, char **argv)
{
    int i, sum = 0;
    for (i = 1; i < argc; i++) sum += number(argv[i]);
    print("%d words, %d", argc - 1, sum);
}
static void do_echo(int argc, char **argv)
{
    char text[48] = "";
    while (*++argv && --argc) {
        if (strlen(text) + strlen(*argv) + 2 > sizeof text) break;
        if (text[0]) strcat(text, " ");
        strcat(text, *argv);
    }
    print("%s", text);
}
static void do_beep(int argc, char **argv)
{
    int volume = argc > 1 ? number(argv[1]) : 100;
    if (beep_ < 0) {
        static s16 wave[256];
        int i;
        for (i = 0; i < 256; i++) wave[i] = (s16)(i & 32 ? 6000 : -6000);
        beep_ = host->sound_add(host, wave, 256, 1, 22050);
    }
    host->sound_play(host, beep_, volume & 255, 0);
}
static void do_help(int argc, char **argv);
static const Command commands[] = {
    {"set", 1, do_set, "set a 5"}, {"sum", 1, do_sum, "sum 1 2"}, {"echo", 0, do_echo, "echo words"}, {"beep", 0, do_beep, "beep 90"}, {"help", 0, do_help, "help"},
};
static void do_help(int argc, char **argv)
{
    size_t i;
    (void)argc, (void)argv;
    for (i = 0; i < sizeof commands / sizeof commands[0]; i++) print("%-6s%s", commands[i].name, commands[i].help);
}
static int split(char *line, char **argv, int most)
{
    int argc = 0;
    while (argc < most - 1) {
        while (isspace((unsigned char)*line)) line++;
        if (!*line) break;
        argv[argc++] = line;
        while (*line && !isspace((unsigned char)*line)) line++;
        if (*line) *line++ = '\0';
    }
    argv[argc] = NULL;
    return argc;
}
static void run(char *line)
{
    char *argv[WORDS + 1];
    int argc = split(line, argv, WORDS + 1), i;
    if (!argc) return;
    for (i = 0; i < (int)(sizeof commands / sizeof commands[0]); i++) {
        const Command *command = &commands[i];
        if (strcmp(argv[0], command->name)) continue;
        if (argc <= command->least) { print("usage: %s", command->help); return; }
        command->run(argc, argv);
        return;
    }
    print("%s?", argv[0]);
}
static void frame(void)
{
    int key;
    while ((key = host->text_key(host)) != 0) {
        if (key == 13) { run(typed); typed[length = 0] = 0; }
        else if (key == 8) { if (length) typed[--length] = 0; }
        else if (length < (int)sizeof typed - 1 && key >= ' ') { typed[length++] = (char)key; typed[length] = '\0'; }
    }
}
static void overlay(void)
{
    int i;
    for (i = 0; i < LINES; i++) host->draw_text(host, 8, 20 + i * 14, lines[(first + i) % LINES], 0xC0FFC0, 1);
    host->draw_text(host, 8, 20 + LINES * 14, typed, 0xFFFFFF, 1);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    host->text_capture(host, 1);
    print("ready, %d commands", (int)(sizeof commands / sizeof *commands));
    return 1;
}
