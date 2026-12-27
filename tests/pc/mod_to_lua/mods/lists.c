/* A scheduler of delayed effects: nodes from a static pool, on intrusive lists. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define POOL 24

struct task;
typedef void (*TaskFunction)(struct task *task);
struct link { struct link *prev, *next; struct task *owner; };
struct task {
    struct task *next;
    struct link group;
    TaskFunction run;
    int due;
    short repeat;
    unsigned char kind, priority;
    struct { int amount; const char *text; } u;
};

static const MemoriesModHost *host;
static struct task pool[POOL];
static struct task *free_list, *queue;
static struct link groups[3];
static int now, ran, failed, balance;
static unsigned short last_pad;

static void link_init(struct link *l) { l->prev = l->next = l; }
static void link_remove(struct link *l) { l->prev->next = l->next; l->next->prev = l->prev; link_init(l); }
static void link_append(struct link *list, struct link *l)
{
    l->prev = list->prev;
    l->next = list;
    list->prev->next = l;
    list->prev = l;
}

static struct task *task_new(TaskFunction run, int delay, int kind)
{
    struct task *task = free_list;
    if (!task) { failed++; return NULL; }
    free_list = task->next;
    memset(task, 0, sizeof *task);
    task->run = run;
    task->due = now + delay;
    task->kind = kind;
    link_init(&task->group);
    task->group.owner = task;
    link_append(&groups[kind % 3], &task->group);
    return task;
}

static void task_free(struct task *task)
{
    link_remove(&task->group);
    task->next = free_list;
    free_list = task;
}

static void schedule(struct task *task)
{
    struct task **at = &queue;
    while (*at && ((*at)->due < task->due || ((*at)->due == task->due && (*at)->priority >= task->priority))) at = &(*at)->next;
    task->next = *at;
    *at = task;
}

static int cancel_kind(int kind)
{
    struct task **at = &queue, *gone;
    int count = 0;
    while ((gone = *at) != NULL) {
        if (gone->kind == kind) { *at = gone->next; task_free(gone); count++; }
        else at = &gone->next;
    }
    return count;
}

static struct task *reversed(struct task *list)
{
    struct task *result = NULL;
    while (list) {
        struct task *next = list->next;
        list->next = result;
        result = list;
        list = next;
    }
    return result;
}

static void pay(struct task *task) { balance += task->u.amount; }
static void chain(struct task *task)
{
    struct task *child = task_new(pay, task->priority + 3, 1);
    if (!child) return;
    child->u.amount = -task->due % 100;
    child->priority = task->priority + 1;
    schedule(child);
}
static void say(struct task *task) { host->log(host, "%d: %s x%d", now, task->u.text, task->repeat); }

static void run_due(void)
{
    while (queue && queue->due <= now) {
        struct task *task = queue;
        queue = task->next;
        task->next = NULL;
        ran++;
        task->run(task);
        if (task->repeat > 0) { task->repeat--; task->due += 7 + task->priority; schedule(task); }
        else task_free(task);
    }
}

static void on_damage(MemoriesModEvent *event)
{
    struct task *task;
    if (event->phase != MEMORIES_AFTER || !(task = task_new(event->a ? chain : pay, event->b % 50 + 1, event->a ? 2 : 0))) return;
    task->priority = event->b >> 4;
    if (event->a) task->repeat = 2;
    else task->u.amount = event->b;
    schedule(task);
}

static void frame(void)
{
    static const char *const lines[] = { "one", "two", "three" };
    const unsigned short pad = host->pad(host, 0), down = pad & ~last_pad;
    int i;
    last_pad = pad;
    now++;
    run_due();
    for (i = 0; i < 3; i++) {
        struct task *task;
        if (!(down >> (4 + i) & 1)) continue;
        if ((task = task_new(say, 10 * (i + 1), i)) == NULL) break;
        task->u.text = lines[i];
        task->repeat = i * 2;
        task->priority = i;
        schedule(task);
    }
    if (down & 0x4000) host->log(host, "cancelled %d", cancel_kind(now % 3));
    if (down & 0x2000 && queue) { queue = reversed(queue); queue = reversed(queue); }
    if (down & 0x1000) {
        struct link *l, *next;
        int sum = 0;
        for (l = groups[1].next; l != &groups[1]; l = next) {
            struct task *task = l->owner;
            next = l->next;
            sum += task->due - now;
        }
        host->log(host, "group 1 waits %d", sum);
    }
}

static void overlay(void)
{
    char line[80];
    int n = 0, idle = 0, i;
    const struct task *task;
    for (task = free_list; task; task = task->next) idle++;
    for (task = queue; task; task = task->next, n++) host->fill(host, 10 + (task->due - now) * 4, 100 + n * 6, 4, 4, 0x4040FF << (task->kind * 4) & 0xFFFFFF, 255);
    snprintf(line, sizeof line, "%d queued %d idle %d ran %d lost, %+d first %d", n, idle, ran, failed, balance, queue ? (int)(queue - pool) : -1);
    host->draw_text(host, 10, 90, line, 0xFFFFFF, 1);
    for (i = 0; i < 3; i++) {
        const struct link *l;
        int count = 0;
        for (l = groups[i].next; l != &groups[i]; l = l->next) count++;
        host->fill(host, 10 + i * 20, 300 - count * 5, 16, count * 5, 0xFF8000, 128);
    }
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    int i;
    host = from;
    for (i = POOL - 1; i >= 0; i--) { pool[i].next = free_list; free_list = &pool[i]; link_init(&pool[i].group); }
    for (i = 0; i < 3; i++) link_init(&groups[i]);
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage);
    return 1;
}
