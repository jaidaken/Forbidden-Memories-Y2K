/* A combo meter: blows in a row are counted, the best is kept in save states, and sparks fly from the counter. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
#define SPARKS 12
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define FX(n) ((n) << 8)
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

typedef struct { s32 x, y, dx, dy; u8 life; u32 color; } Spark;
typedef struct { int hits, best, side; u32 total; } Combo;
static const MemoriesModHost *host;
static Combo combo;
static Spark sparks[SPARKS];
static unsigned next_spark, clock_;
static int shown;
static const struct { int from; const char *name; u32 color; } ranks[] = {{0, "", 0}, {2, "Nice", 0xC0C0C0}, {4, "Great", 0xFFD040}, {7, "Perfect", 0xFF4040}};

static int noise(void)
{
    static u32 seed = 0x1234567;
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return (int)(seed >> 8);
}
static Spark *new_spark(void) { return &sparks[next_spark++ % SPARKS]; }
static int rank_of(int hits)
{
    int i, found = 0;
    for (i = 0; i < (int)ARRAY_LEN(ranks); i++) if (hits >= ranks[i].from) found = i;
    return found;
}
static void burst(int x, int y, int count)
{
    while (count-- > 0) {
        Spark *s = new_spark();
        s->x = FX(x), s->y = FX(y);
        s->dx = noise() % 512 - 256;
        s->dy = -(noise() % 700);
        s->life = (u8)(20 + noise() % 30);
        s->color = ranks[rank_of(combo.hits)].color;
    }
}
static void damage(MemoriesModEvent *event)
{
    if (event->phase != MEMORIES_BEFORE) return;
    if (event->a == combo.side && event->b > 0) {
        combo.hits++;
        if (combo.hits > combo.best) combo.best = combo.hits;
    } else {
        combo.side = event->a;
        combo.hits = event->b > 0;
    }
    combo.total += event->b;
    if (host->setting(host, "bonus", 5) && combo.hits > 2) event->b += event->b * CLAMP(combo.hits, 0, 10) * host->setting(host, "bonus", 5) / 100;
    shown = 90;
    burst(60 + 200 * combo.side, 80, combo.hits > 4 ? 5 : combo.hits);
    host->log(host, "combo: side %d, %d hits, %u in all", combo.side, combo.hits, combo.total);
}
static void frame(void)
{
    unsigned i;
    clock_++;
    if (shown) shown--;
    for (i = 0; i < ARRAY_LEN(sparks); i++) {
        Spark *s = sparks + i;
        if (!s->life) continue;
        s->x += s->dx;
        s->y += s->dy;
        s->dy += 24;
        if (--s->life == 0 || s->y > FX(240)) memset(s, 0, sizeof *s);
    }
}
static void overlay(void)
{
    char text[48];
    int rank = rank_of(combo.hits), width, i;
    for (i = 0; i < SPARKS; i++) if (sparks[i].life) host->fill(host, sparks[i].x >> 8, sparks[i].y >> 8, 2, 2, sparks[i].color, sparks[i].life * 4);
    if (!shown || !rank) return;
    snprintf(text, sizeof text, "%s x%d (best %d)", ranks[rank].name, combo.hits, combo.best);
    width = host->text_width(host, text, 1);
    host->fill(host, 320 - width / 2 - 4, 20, width + 8, 20, 0, shown > 30 ? 160 : shown * 5);
    host->draw_text(host, 320 - width / 2, 30, text, ranks[rank].color, 1);
}
static void reset(void) { memset(sparks, 0, sizeof sparks); shown = 0; }
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->name = "Combo";
    mod->frame = frame, mod->overlay = overlay, mod->reset = reset;
    host->register_state(host, &combo, sizeof combo, 1);
    return host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, damage) != 0;
}
