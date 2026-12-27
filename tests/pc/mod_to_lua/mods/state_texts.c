/* State that is mostly text, a pointer to one of its rows, and a table of texts beside it. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
struct Player { char name[10]; s16 score; };
static struct { char title[24], rows[3][16]; struct Player players[2]; const char *mood; } state = {"none", {"a", "b"}, {{"one", 1}, {"two", 2}}, "calm"};
static const MemoriesModHost *host;
static struct Player *leader = &state.players[0];
static char *row = state.rows[1];
static void frame(void)
{
    static int turn;
    const u16 pad = host->pad(host, 0);
    if (!pad) return;
    turn++;
    snprintf(state.title, sizeof state.title, "turn %d", turn);
    snprintf(row, sizeof state.rows[0], "%04X", pad);
    if (pad & 0x100) row = state.rows[turn % 3];
    leader->score += pad & 7;
    if (state.players[0].score < state.players[1].score != (leader == &state.players[1])) leader = leader == state.players ? state.players + 1 : state.players;
    state.mood = pad & 1 ? "wild" : pad & 2 ? "calm" : state.mood;
    snprintf(leader->name, sizeof leader->name, "p%d", pad >> 12);
}
static void overlay(void)
{
    char line[140];
    snprintf(line, sizeof line, "%s|%s|%s|%s|%s %d|%s %d|%s|%s", state.title, state.rows[0], state.rows[1], state.rows[2], state.players[0].name, state.players[0].score,
             state.players[1].name, state.players[1].score, state.mood, leader->name);
    host->draw_text(host, 1, 1, line, 0xFFFFFF, 1);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    host->register_state(host, &state, sizeof state, 1);
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    return 1;
}
