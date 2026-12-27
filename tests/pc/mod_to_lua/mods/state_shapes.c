/* What is registered as state, with pointers to its rows, its numbers and its structures kept where no save state is. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
typedef struct { s16 x, y; u8 kind; } Spot;
typedef struct { Spot spots[4]; int grid[3][5]; char name[12]; int turn; } State;
static const MemoriesModHost *host;
static State kept;
static Spot *chosen = &kept.spots[1];
static int *row = kept.grid[1], *cell = &kept.grid[2][3], *turn = &kept.turn;
static struct { Spot *spot; int hits; } cursors[2] = {{&kept.spots[0], 0}, {&kept.spots[3], 0}};
static State *const all = &kept;
static void frame(void)
{
    const u16 pad = host->pad(host, 0);
    ++*turn;
    if (pad & 0xF0) chosen = &kept.spots[(chosen - kept.spots + 1) % 4], chosen->x += 3, chosen->kind += 50;
    if (pad & 0xF000) row = kept.grid[kept.turn % 3], row[*turn % 5] -= pad >> 12, *cell += row[2];
    if (pad & 0x0F) cursors[kept.turn & 1].spot->y -= 7, cursors[kept.turn & 1].hits++;
    snprintf(all->name, sizeof all->name, "t%d", all->turn / 40);
}
static void overlay(void)
{
    char line[120];
    int i, sum = 0;
    for (i = 0; i < 15; i++) sum = sum * 3 + kept.grid[i / 5][i % 5];
    snprintf(line, sizeof line, "%s %d %d %d %d %d", kept.name, sum, chosen->x / 2, kept.spots[0].y / 2 + kept.spots[3].y, *cell, row[1]);
    host->draw_text(host, 30, 64, line, 0xFFFFFF, 1);
    for (i = 0; i < 4; i++) host->fill(host, kept.spots[i].x, 80 + kept.spots[i].y % 60, kept.spots[i].kind, 2, 0xFF, 255);
}
static void reset(void) { host->log(host, "back to %d, %s", kept.turn, kept.name); }
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    host->register_state(host, &kept, sizeof kept, 1);
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay, mod->reset = reset;
    return 1;
}
