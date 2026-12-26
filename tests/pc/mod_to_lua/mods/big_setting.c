#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
static const MemoriesModHost *host;
/* a colour and a big number as settings: mod.json may give them any "max" */
static void overlay(void) { int color = host->setting(host, "big_color", 0xFF8040); s16 high = color >> 8; u8 red = color >> 16; char s[60]; u32 seed = 0; int v = host->setting(host, "big_seed", 1); if (v > 0) seed = (u32)v * 1103; snprintf(s, sizeof s, "%d %u %u", high, red, seed); host->draw_text(host, 1, 1, s, color, 1); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->overlay = overlay; return 1; }
