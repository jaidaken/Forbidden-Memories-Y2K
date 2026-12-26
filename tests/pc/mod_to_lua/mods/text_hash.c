#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
static const MemoriesModHost *host;
/* a hash of a text by its bytes, as everybody writes it */
static u32 hash(const char *text) { const u8 *p = (const u8 *)text; u32 h = 2166136261u; while (*p) h = (h ^ *p++) * 16777619u; return h; }
static int n;
static void frame(void) { char line[40]; n++; snprintf(line, sizeof line, "frame %d of the game, pad %04X", n, host->pad(host, 0)); if (hash(line) % 7 == 0) host->log(host, "%08X", hash(line)); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; return 1; }
