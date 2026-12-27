/* Quests: a table of them with a function each that counts, a menu on the pad, and a file that keeps them. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PAD_UP 0x10
#define PAD_DOWN 0x40
#define PAD_SELECT 1
#define SAVE "notes.txt"
struct quest;
typedef int (*Count)(const struct quest *quest, const MemoriesModEvent *event);
struct quest { const char *key, *text; Count count; int goal, done; unsigned listens; };
static const MemoriesModHost *host;
static int any_damage(const struct quest *quest, const MemoriesModEvent *event) { (void)quest; return event->a == 0 ? event->b : 0; }
static int big_blow(const struct quest *quest, const MemoriesModEvent *event) { return event->b >= quest->goal * 1000; }
static int fused(const struct quest *quest, const MemoriesModEvent *event) { (void)quest; return event->result > 0; }
static int pairs(const struct quest *quest, const MemoriesModEvent *event) { return event->a == event->b || quest->done > 5; }
static struct quest quests[] = {
    {"damage", "Take %d of damage", any_damage, 20000, 0, MEMORIES_EVENT_DAMAGE},
    {"blow", "%d blows of thousands", big_blow, 5, 0, MEMORIES_EVENT_DAMAGE},
    {"fuse", "Fuse %d times", fused, 30, 0, MEMORIES_EVENT_FUSION},
    {"pairs", "Fuse %d pairs", pairs, 12, 0, MEMORIES_EVENT_FUSION},
    {NULL}
};
static int open_, cursor, changed;
static u16 before;

static struct quest *find(const char *key)
{
    struct quest *q;
    for (q = quests; q->key; q++) if (!strcmp(q->key, key)) return q;
    return NULL;
}
static void save(void)
{
    FILE *file = host->open_data(host, SAVE, "w");
    const struct quest *q;
    if (!file) return;
    fwrite("# quests\n", 1, 9, file);
    for (q = quests; q->key; q++) {
        char line[48];
        int n = snprintf(line, sizeof line, "%s = %d\n", q->key, q->done);
        fwrite(line, 1, n, file);
    }
    fclose(file);
    changed = 0;
}
static void load(void)
{
    char line[80];
    FILE *file = host->open_data(host, SAVE, "r");
    if (!file) return;
    while (fgets(line, sizeof line, file)) {
        char *equals = strchr(line, '='), *end;
        struct quest *q;
        long value;
        if (line[0] == '#' || !equals) continue;
        end = equals;
        while (end > line && end[-1] == ' ') end--;
        *end = '\0';
        value = strtol(equals + 1, NULL, 10);
        q = find(line);
        if (q) q->done = (int)value;
        else host->log(host, "no quest %s", line);
    }
    fclose(file);
}
static void told(MemoriesModEvent *event)
{
    struct quest *quest;
    if (event->phase != MEMORIES_AFTER) return;
    for (quest = quests; quest->key; quest++) {
        int more;
        if (quest->listens != event->type || quest->done >= quest->goal) continue;
        more = quest->count(quest, event);
        if (!more) continue;
        quest->done += more;
        changed = 1;
        if (quest->done >= quest->goal) host->log(host, "quest %s is done", quest->key);
    }
}
static void frame(void)
{
    u16 held = host->pad(host, 0), pressed = held & ~before;
    int count = (int)(sizeof quests / sizeof *quests) - 1;
    before = held;
    if (pressed & PAD_SELECT) open_ = !open_;
    if (changed && !open_) save();
    if (!open_) return;
    if (pressed & PAD_DOWN) cursor = (cursor + 1) % count;
    if (pressed & PAD_UP) cursor = (cursor + count - 1) % count;
    if (pressed & 0x8000 && quests[cursor].done >= quests[cursor].goal) quests[cursor].done = 0, load();
}
static void overlay(void)
{
    int i, y = 40;
    char text[64], line[96];
    if (!open_) return;
    for (i = 0; quests[i].key; i++, y += 16) {
        const struct quest *q = &quests[i];
        const int share = q->done >= q->goal ? 100 : q->done * 100 / q->goal;
        snprintf(text, sizeof text, i == 0 ? "Take %d of damage" : i == 1 ? "%d blows of thousands" : i == 2 ? "Fuse %d times" : "Fuse %d pairs", q->goal);
        snprintf(line, sizeof line, "%c%-24s %3d%%", i == cursor ? '>' : ' ', text, share);
        host->draw_text(host, 20, y, line, share == 100 ? 0x80FF80 : 0xFFFFFF, 1);
    }
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    load();
    host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, told);
    host->subscribe(host, MEMORIES_EVENT_FUSION, 0, told);
    return 1;
}
