#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* a menu whose lines point at the options, and the options are what a save state keeps */
static struct { int speed, size, sound; } options = {3, 10, 1};
static const struct { const char *name; int *value, least, most; } lines[] = { {"speed", &options.speed, 1, 9}, {"size", &options.size, 0, 50}, {"sound", &options.sound, 0, 1} };
static int at; static u16 before;
static void frame(void) { u16 pad = host->pad(host, 0), down = pad & ~before; before = pad; if (down & 0x50) at = (at + 1) % 3; if (down & 0xA0 && *lines[at].value < lines[at].most) ++*lines[at].value; if (down & 0xF000 && *lines[at].value > lines[at].least) --*lines[at].value; }
static void overlay(void) { char s[60]; int i; for (i = 0; i < 3; i++) { snprintf(s, sizeof s, "%c%s %d", i == at ? '>' : ' ', lines[i].name, *lines[i].value); host->draw_text(host, 1, 20 * i, s, 0xFFFFFF, 1); } host->fill(host, 0, 0, options.size, options.speed, 0, 255); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; host->register_state(host, &options, sizeof options, 1); mod->api = 4; mod->frame = frame; mod->overlay = overlay; return 1; }
