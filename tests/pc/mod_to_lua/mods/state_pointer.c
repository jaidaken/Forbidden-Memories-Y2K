#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* a pointer of the mod's into its registered state: static memory, so it is as good after a load */
typedef struct { int x, life; } Unit;
static struct { Unit units[4]; int turn; } state;
static Unit *chosen;
static void frame(void) { u16 pad = host->pad(host, 0); if (pad & 1) chosen = &state.units[state.turn & 3]; state.turn++; if (chosen) chosen->life += 2; }
static void overlay(void) { char s[60]; snprintf(s, sizeof s, "%d %d %d %d, %d", state.units[0].life, state.units[1].life, state.units[2].life, state.units[3].life, chosen ? chosen->life : -1); host->draw_text(host, 1, 2, s, 0xFFFFFF, 1); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; host->register_state(host, &state, sizeof state, 1); chosen = &state.units[0]; mod->api = 4; mod->frame = frame; mod->overlay = overlay; return 1; }
