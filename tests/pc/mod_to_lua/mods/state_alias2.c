#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

/* the registered variable by another name, kept in a static at the start */
typedef struct { int score, level; char name[12]; } Game;
static Game game; static Game *const g = &game; static int *score = &game.score;
static void frame(void) { if (host->pad(host, 0) & 0x4001) *score += 5; g->level = game.score / 50; snprintf(g->name, sizeof g->name, "L%d", g->level); }
static void overlay(void) { char s[60]; snprintf(s, sizeof s, "%d %d %s", game.score, g->level, game.name); host->draw_text(host, 1, 2, s, 0xFFFFFF, 1); }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; host->register_state(host, &game, sizeof game, 1); mod->api = 4; mod->frame = frame; mod->overlay = overlay; return 1; }
