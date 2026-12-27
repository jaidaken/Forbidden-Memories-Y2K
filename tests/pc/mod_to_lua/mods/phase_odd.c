#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

static int seen[2], sum;
static void on_damage(MemoriesModEvent *event) { if (event->phase) { seen[1]++; sum += event->result; } else { seen[0]++; if (event->b > 2000) { event->b = 2000; event->a ^= 0; } } }
static void on_fusion(MemoriesModEvent *event) { switch (event->phase) { case MEMORIES_BEFORE: if (event->a == event->b) { event->handled = 1; event->result = event->a + 1; } break; case MEMORIES_AFTER: sum ^= event->result; } }
static void frame(void) { host->log(host, "%d %d %d", seen[0], seen[1], sum); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; host->subscribe(host, MEMORIES_EVENT_DAMAGE, 1, on_damage); host->subscribe(host, MEMORIES_EVENT_FUSION, -1, on_fusion); return 1; }
