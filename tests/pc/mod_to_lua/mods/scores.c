/* A table of the best duels: sorted, kept in a file, with names cut out of paths. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MOST 8
typedef struct { char name[12]; int points; unsigned frames : 20, perfect : 1; } Score;
static const MemoriesModHost *host;
static Score table[MOST + 1];
static int count;
static unsigned frames;
static const char *const paths[] = {"cards/dragon/Baby Dragon.png", "cards/Kuriboh.png", "Sword Arm of Dragon", "a.b/c.d/e", "cards/fiend/dragon.tar.png"};

static int by_points(const void *a, const void *b)
{
    const Score *x = a, *y = b;
    if (x->points != y->points) return y->points - x->points;
    return strcmp(x->name, y->name);
}
static void base_name(char *out, size_t size, const char *path)
{
    const char *slash = strrchr(path, '/'), *dot;
    char *stop;
    slash = slash ? slash + 1 : path;
    strncpy(out, slash, size - 1);
    out[size - 1] = 0;
    dot = strrchr(slash, '.');
    if (dot && (size_t)(dot - slash) < size) out[dot - slash] = 0;
    if ((stop = strstr(out, "Dragon")) != NULL && stop != out) stop[-1] = '_';
}
static int insert(const char *path, int points, int perfect)
{
    Score *s = &table[count];
    int i;
    memset(s, 0, sizeof *s);
    base_name(s->name, sizeof s->name, path);
    s->points = points, s->perfect = perfect, s->frames = frames;
    for (i = 0; i < count; i++) {
        if (memcmp(table[i].name, s->name, sizeof s->name)) continue;
        if (table[i].points < points) { table[i] = *s; goto sorted; }
        return -1;
    }
    if (count < MOST) count++;
sorted:
    qsort(table, count, sizeof table[0], by_points);
    for (i = 0; i < count; i++) if (table[i].points == points) return i;
    return -1;
}
static int write_all(void)
{
    int i, result = -1;
    FILE *file = host->open_data(host, "notes.txt", "wb");
    if (file == NULL) goto out;
    for (i = 0; i < count; i++) {
        const Score *s = table + i;
        char line[64];
        int n = snprintf(line, sizeof line, "%s|%d|%u|%c\n", s->name, s->points, s->frames, s->perfect ? 'P' : '-');
        if (fwrite(line, 1, n, file) != (size_t)n) goto close;
    }
    result = count;
close:
    fclose(file);
out:
    return result;
}
static void read_all(void)
{
    FILE *file = host->open_data(host, "notes.txt", "rb");
    char line[64];
    if (!file) return;
    for (count = 0; count < MOST && fgets(line, sizeof line, file); count++) {
        char *field[4] = {line}, *p;
        int n = 1;
        for (p = line; *p; p++) if (*p == '|' && n < 4) *p = 0, field[n++] = p + 1;
        if (n < 4) break;
        strcpy(table[count].name, field[0]);
        table[count].points = atoi(field[1]);
        table[count].frames = (unsigned)strtoul(field[2], NULL, 10);
        table[count].perfect = field[3][0] == 'P';
    }
    fclose(file);
}
static void damage(MemoriesModEvent *event)
{
    int place;
    if (event->phase != MEMORIES_AFTER || event->b < 500) return;
    place = insert(paths[(event->b + event->a) % 5], event->b / 10 * 10, event->result == 0);
    if (place >= 0) host->log(host, "%s is number %d of %d", table[place].name, place + 1, count);
}
static void frame(void)
{
    if (++frames % 100 == 0) host->log(host, "wrote %d", write_all());
    if (frames % 300 == 0) { memset(table, 0, sizeof table); read_all(); host->log(host, "read %d, first %s", count, count ? table[0].name : "nobody"); }
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame;
    return host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, damage);
}
