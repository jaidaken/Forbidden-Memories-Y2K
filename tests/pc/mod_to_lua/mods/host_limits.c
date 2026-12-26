#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* numbers past what yfm takes: a C host holds to them */
static int n;
static void overlay(void) { n++; host->fill(host, -5, 10, n % 50 - 10, 8, 0x1FFFFFF + n, 100 + n % 300); host->draw_text(host, 5, 5, "", 0xFF00FF00, n % 3); host->draw_text(host, 5, 5, "x\ty", (uint32_t)-n, 1); host->fill(host, n / 7, 1, 2, 3, n * 77777, n % 5 * -1); }
static void frame(void) { host->log(host, "%s", host->pad(host, 1) ? "two" : "one"); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 4; mod->frame = frame; mod->overlay = overlay; return 1; }
