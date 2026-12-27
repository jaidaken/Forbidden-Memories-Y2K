#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

static int speed, times; static const char *const names[3] = {"left", "right", "both"};
static int number(const char *key, int fallback) { int v = host->setting(host, key, fallback); return v < 0 ? 0 : v; }
static void frame(void) { int i, sum = 0; times++; speed = host->setting(host, "speed", 4); for (i = 0; i < 3; i++) sum = sum * 10 + number(names[i], i + 1); if (times % 20 == 0) host->log(host, "%d %d %d %d", speed, sum, number("depth", 7), host->setting(host, "on", 1) && speed > 3); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; return 1; }
