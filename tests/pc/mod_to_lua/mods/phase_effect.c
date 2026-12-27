#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

static int calls, handled, skipped;
static int turn(void) { return ++calls; }
static void on_damage(MemoriesModEvent *event) { if (turn() % 3 == 0 && event->phase == MEMORIES_AFTER) handled += event->b; }
static void on_fusion(MemoriesModEvent *event) { if (skipped++ < 4 || event->phase != MEMORIES_AFTER) return; host->log(host, "fused %d, %d", event->result, skipped); }
static void frame(void) { host->log(host, "%d %d %d", calls, handled, skipped); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage); host->subscribe(host, MEMORIES_EVENT_FUSION, 0, on_fusion); return 1; }
