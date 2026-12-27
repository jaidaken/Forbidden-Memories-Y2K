/* Draws and counts cards: a shuffled deck, a hash table with chains, runs written short. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DECK 40
#define BUCKETS 11
typedef struct Entry { struct Entry *next; int card; unsigned seen; } Entry;
static const MemoriesModHost *host;
static Entry *buckets[BUCKETS];
static s16 deck[DECK];
static int left, hands;
static u64 state = 0x9E3779B97F4A7C15ull;
static u16 before;

static u32 next_random(void)
{
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    return (u32)(state * 0x2545F4914F6CDD1Dull >> 32);
}
static Entry **find(int card)
{
    Entry **at = &buckets[(unsigned)card * 2654435761u % BUCKETS];
    while (*at && (*at)->card != card) at = &(*at)->next;
    return at;
}
static unsigned see(int card)
{
    Entry **at = find(card);
    if (!*at) {
        *at = malloc(sizeof **at);
        if (!*at) return 0;
        **at = (Entry){NULL, card, 0};
    }
    return ++(*at)->seen;
}
static void forget(int card)
{
    Entry **at = find(card), *gone = *at;
    if (!gone) return;
    *at = gone->next;
    free(gone);
}
static void shuffle(void)
{
    int i;
    for (i = 0; i < DECK; i++) deck[i] = (s16)(i / 3 * 7 % 50 + 1);
    for (i = DECK - 1; i > 0; --i) {
        const int j = next_random() % (i + 1);
        const s16 t = deck[i];
        deck[i] = deck[j], deck[j] = t;
    }
    left = DECK;
}
static int ascending(const void *a, const void *b) { return *(const s16 *)a - *(const s16 *)b; }
/* 5 5 5 7 8 8 as "3x5 7 2x8" */
static int runs(const s16 *cards, int count, char *out, size_t size)
{
    size_t used = 0;
    int i = 0, n = 0;
    out[0] = 0;
    while (i < count) {
        int run = 1, wrote;
        while (i + run < count && cards[i + run] == cards[i]) run++;
        wrote = run > 1 ? snprintf(out + used, size - used, "%dx%d ", run, cards[i]) : snprintf(out + used, size - used, "%d ", cards[i]);
        if (wrote < 0 || used + wrote >= size) break;
        used += wrote;
        i += run;
        n++;
    }
    if (used) out[used - 1] = 0;
    return n;
}
static void draw_hand(void)
{
    s16 hand[5];
    char text[40];
    int i, distinct;
    unsigned most = 0;
    if (left < 5) shuffle();
    for (i = 0; i < 5; i++) {
        unsigned seen;
        hand[i] = deck[--left];
        seen = see(hand[i]);
        if (seen > most) most = seen;
        if (seen > 9) forget(hand[i]);
    }
    qsort(hand, 5, sizeof hand[0], ascending);
    distinct = runs(hand, 5, text, sizeof text);
    host->log(host, "hand %d: %s (%d kinds, most %u)", ++hands, text, distinct, most);
}
static void overlay(void)
{
    int i;
    for (i = 0; i < BUCKETS; i++) {
        const Entry *e;
        int x = 10;
        for (e = buckets[i]; e != NULL; e = e->next, x += 14) host->fill(host, x, 20 + i * 8, 12, 6, (u32)e->card * 0x050301u, 25 * e->seen + 5);
    }
}
static void frame(void)
{
    const u16 pad = host->pad(host, 0);
    if (pad & ~before & 0x4040) draw_hand();
    before = pad;
}
static void shutdown(void)
{
    int i;
    for (i = 0; i < BUCKETS; i++) while (buckets[i]) forget(buckets[i]->card);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame, mod->overlay = overlay, mod->shutdown = shutdown;
    shuffle();
    return 1;
}
