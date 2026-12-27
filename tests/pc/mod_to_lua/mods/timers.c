/* A scheduler: tasks in a linked list, each with a function and what it works on, that make and end one another. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdlib.h>
#include <string.h>
typedef struct Task Task;
typedef enum { GO_ON, FINISHED } Verdict;
struct Task { Task *next; Verdict (*step)(Task *task); int wait, period, count; void *data; };
typedef struct { int x, y, color; } Blink;
static const MemoriesModHost *host;
static Task *tasks;
static int made, ended;

static Task *add(Verdict (*step)(Task *), int period, void *data)
{
    Task **at = &tasks, *task = calloc(1, sizeof *task);
    if (!task) return NULL;
    while (*at && (*at)->period <= period) at = &(*at)->next;
    task->next = *at;
    task->step = step;
    task->wait = task->period = period;
    task->data = data;
    *at = task;
    made++;
    return task;
}
static Verdict blink(Task *task)
{
    Blink *b = task->data;
    b->color ^= 0xFF00FF;
    b->x += task->count & 1 ? 3 : -1;
    if (++task->count < 9) return GO_ON;
    free(b);
    return FINISHED;
}
static Verdict count_down(Task *task)
{
    int left = 5 - task->count++;
    host->log(host, "%d...", left);
    return left ? GO_ON : FINISHED;
}
static Verdict spawn(Task *task)
{
    if (task->count++ % 3 != 2) {
        Blink *b = malloc(sizeof(Blink));
        if (!b) return FINISHED;
        b->x = 10 * task->count, b->y = 50 + made % 100, b->color = 0x203040 + task->count;
        add(blink, 4 + task->count % 5, b);
    } else add(count_down, 7, NULL);
    return GO_ON;
}
static void frame(void)
{
    Task **at = &tasks;
    while (*at) {
        Task *task = *at;
        if (--task->wait > 0) { at = &task->next; continue; }
        task->wait = task->period;
        if (task->step(task) == FINISHED) {
            for (at = &tasks; *at != task; at = &(*at)->next) {}
            *at = task->next;
            free(task);
            ended++;
        } else at = &task->next;
    }
}
static void overlay(void)
{
    const Task *task;
    int row = 0;
    for (task = tasks; task; task = task->next, row++) {
        host->fill(host, 300, 10 + row * 6, task->wait * 2, 4, 0x808080, 200);
        if (task->step == blink) {
            const Blink *b = task->data;
            host->fill(host, b->x, b->y, 8, 8, b->color, 255);
        }
    }
    host->fill(host, 0, 0, made - ended, 2, 0xFFFFFF, 255);
}
static void shutdown(void) { while (tasks) { Task *next = tasks->next; free(tasks); tasks = next; } }
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame, mod->overlay = overlay, mod->shutdown = shutdown;
    return add(spawn, 11, NULL) != NULL;
}
