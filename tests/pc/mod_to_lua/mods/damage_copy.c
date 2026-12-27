#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* works on a copy of the event, and gives it back when it likes it */
static int n;
static void on_damage(MemoriesModEvent *event) { MemoriesModEvent mine = *event; if (event->phase != MEMORIES_BEFORE) return; mine.b = mine.b / 3 + 1; if (++n % 2) *event = mine; }
static void on_fusion(MemoriesModEvent *event) { MemoriesModEvent *const e = event; if (e->phase == MEMORIES_AFTER) host->log(host, "%d+%d=%d", e->a, e->b, e->result); }
static void frame(void) { }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage); host->subscribe(host, MEMORIES_EVENT_FUSION, 0, on_fusion); return 1; }
