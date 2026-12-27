#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

s32 Color_HslToBgr555Pixel(s32 a, s32 b, s32 c); s32 DisplayObject_StepToward(s32 a, s32 b, s32 c); s32 SD_EnqueueCdFade(s32 a, s32 b, s32 c);
static s32 (*old_color)(s32, s32, s32), (*old_step)(s32, s32, s32); static int depth, seen; static s32 last;
static s32 color(s32 a, s32 b, s32 c) { s32 r; seen++; if (depth++ > 2) { depth--; return a + b; } r = old_color(a, b, c) + (c > 2 ? Color_HslToBgr555Pixel(a - 1, b, c - 1) : 0); depth--; last = r; return r; }
static s32 step(s32 a, s32 b, s32 c) { return b > 20 ? old_step(b, a, c) : old_color ? old_color(a, b, c) * 2 : 0; }
static void fade(s32 a, s32 b, s32 c) { seen += a + b + c; }
static void frame(void) { host->log(host, "%d %d %d %d", seen, last, depth, old_step(1, 2, 3)); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; if (!host->hook(host, (void *)Color_HslToBgr555Pixel, (void *)color, (void **)&old_color)) return 0; host->hook(host, (void *)DisplayObject_StepToward, (void *)step, (void **)&old_step); return 1 + !fade; }
