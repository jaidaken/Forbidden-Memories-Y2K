#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

static int n;
static void on_damage(MemoriesModEvent *event) { if (event->phase == MEMORIES_BEFORE) { n++; if (n % 4 == 0) event->b -= 1500; if (n % 9 == 0) event->b *= 40; } else host->log(host, "%d %d", event->b, event->result); }
static void frame(void) { }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage); return 1; }
