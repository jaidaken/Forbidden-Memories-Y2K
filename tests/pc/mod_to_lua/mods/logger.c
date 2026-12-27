#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* a log file of its own, open for the whole game, closed at the end */
static FILE *out; static int n;
static void frame(void) { char s[40]; int k; n++; if (out && n % 50 == 0) { k = snprintf(s, sizeof s, "%d: %04X\n", n, host->pad(host, 0)); fwrite(s, 1, k, out); } }
static void shut(void) { if (out) { fwrite("end\n", 4, 1, out); fclose(out); } host->log(host, "closed at %d", n); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; out = host->open_data(host, "log.txt", "a"); mod->api = 4; mod->frame = frame; mod->shutdown = shut; return 1; }
