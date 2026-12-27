/* A number and an array by themselves as state, with a pointer to each. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
static const MemoriesModHost *host;
static int scores[6];
static int *best = &scores[0];
static void add(int *to, int by) { *to += by; if (*to > *best) best = to; }
static void frame(void)
{
    static u16 before;
    const u16 pad = host->pad(host, 0), down = pad & ~before;
    int i;
    before = pad;
    for (i = 0; i < 6; i++) if (down >> i & 1) add(&scores[i], i + 1);
    if (down & 0x8000) *best -= 9;
}
static void overlay(void)
{
    char line[80];
    snprintf(line, sizeof line, "%d %d %d %d best %d", scores[0], scores[1], scores[2], scores[5], *best / 2);
    host->draw_text(host, 3, 4, line, 0xFFFFFF, 1);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    host->register_state(host, scores, sizeof scores, 1);
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    return 1;
}
