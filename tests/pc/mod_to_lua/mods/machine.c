/* A guided tutorial: a hierarchical state machine out of tables. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>

enum State { ST_IDLE, ST_INTRO, ST_WAIT_CROSS, ST_WAIT_DAMAGE, ST_PRAISE, ST_PAUSED, ST_DONE, ST_MAX, ST_SAME = 0xFF };
enum Signal { SIG_NONE, SIG_TICK, SIG_CROSS, SIG_START, SIG_SELECT, SIG_DAMAGE, SIG_TIMEOUT, SIG_MAX };

typedef struct Machine Machine;
typedef int (*Guard)(const Machine *machine, int argument);
typedef void (*Action)(Machine *machine, int argument);
typedef struct { u8 from, signal, to; Guard guard; Action action; } Row;
typedef struct { const char *name; Action enter, leave; u16 timeout; } Node;

struct Machine {
    u8 state, history;
    u8 depth;
    u16 timer;
    s16 score;
    u8 lesson;
    u32 visits[ST_MAX];
    u8 stack[4];
    const Row *last;
};

static const MemoriesModHost *host;
static Machine machine = { .state = ST_IDLE, .history = ST_IDLE, .lesson = 1 };
static u16 previous;
static int trace_on;

static int is_strong(const Machine *m, int amount) { return amount > 1000 + m->lesson * 100; }
static int is_weak(const Machine *m, int amount) { return !is_strong(m, amount); }
static int more_lessons(const Machine *m, int amount) { (void)amount; return m->lesson < 4; }
static void add_score(Machine *m, int amount) { m->score += amount * 7; }
static void take_score(Machine *m, int amount) { m->score -= 100; if (m->score < 0) m->score = 0; (void)amount; }
static void next_lesson(Machine *m, int argument) { (void)argument; m->lesson++; }
static void restart(Machine *m, int argument)
{
    const u32 idle = m->visits[ST_IDLE];
    memset(m, 0, sizeof *m);
    m->visits[ST_IDLE] = idle;
    m->lesson = 1;
    m->history = argument & 1;
}
static void push(Machine *m, int argument)
{
    (void)argument;
    if (m->depth < sizeof m->stack) m->stack[m->depth++] = m->history;
}
static void pop(Machine *m, int argument) { (void)argument; if (m->depth) m->history = m->stack[--m->depth]; }
static void announce(Machine *m, int argument) { host->log(host, "lesson %u, score %hd, %d", m->lesson, m->score, argument); }

static const Node nodes[ST_MAX] = {
    [ST_IDLE] = { "idle", NULL, NULL, 0 },
    [ST_INTRO] = { "intro", announce, NULL, 60 },
    [ST_WAIT_CROSS] = { "cross", NULL, NULL, 200 },
    [ST_WAIT_DAMAGE] = { "damage", announce, announce, 600 },
    [ST_PRAISE] = { "praise", NULL, next_lesson, 45 },
    [ST_PAUSED] = { "paused", push, pop, 0 },
    [ST_DONE] = { "done", announce, restart, 120 },
};
static const Row rows[] = {
    { ST_IDLE, SIG_START, ST_INTRO, NULL, NULL },
    { ST_IDLE, SIG_CROSS, ST_INTRO, NULL, add_score },
    { ST_INTRO, SIG_TIMEOUT, ST_WAIT_CROSS, NULL, NULL },
    { ST_WAIT_CROSS, SIG_CROSS, ST_WAIT_DAMAGE, NULL, add_score },
    { ST_WAIT_CROSS, SIG_TIMEOUT, ST_INTRO, NULL, take_score },
    { ST_WAIT_DAMAGE, SIG_DAMAGE, ST_PRAISE, is_strong, add_score },
    { ST_WAIT_DAMAGE, SIG_DAMAGE, ST_SAME, is_weak, take_score },
    { ST_WAIT_DAMAGE, SIG_TIMEOUT, ST_WAIT_CROSS, NULL, NULL },
    { ST_PRAISE, SIG_TIMEOUT, ST_INTRO, more_lessons, NULL },
    { ST_PRAISE, SIG_TIMEOUT, ST_DONE, NULL, NULL },
    { ST_DONE, SIG_TIMEOUT, ST_IDLE, NULL, NULL },
    { ST_DONE, SIG_CROSS, ST_IDLE, NULL, NULL },
};

static void enter(Machine *m, u8 to, int argument)
{
    const Node *node = &nodes[m->state];
    if (node->leave) node->leave(m, argument);
    m->history = m->state;
    m->state = to;
    m->visits[to]++;
    node = nodes + to;
    m->timer = node->timeout;
    if (node->enter) (*node->enter)(m, argument);
    if (trace_on) host->log(host, "-> %s", node->name);
}

static int dispatch(Machine *m, enum Signal signal, int argument)
{
    const Row *row, *end = rows + sizeof rows / sizeof rows[0];
    if (signal == SIG_SELECT) {
        if (m->state == ST_PAUSED) enter(m, m->history, 0);
        else enter(m, ST_PAUSED, 0);
        return 2;
    }
    for (row = rows; row != end; row++) {
        if (row->from != m->state || row->signal != signal) continue;
        if (row->guard && !row->guard(m, argument)) continue;
        m->last = row;
        if (row->action) row->action(m, argument);
        if (row->to != ST_SAME) enter(m, row->to, argument);
        return 1;
    }
    return 0;
}

static void on_damage(MemoriesModEvent *event)
{
    if (event->phase == MEMORIES_BEFORE) {
        switch (machine.state) {
        case ST_WAIT_DAMAGE:
            if (event->a) break;
            /* fallthrough */
        case ST_PRAISE:
            event->b += 50;
            break;
        case ST_PAUSED:
            event->handled = 1;
            event->result = -1;
            return;
        default:
            break;
        }
        return;
    }
    dispatch(&machine, SIG_DAMAGE, event->b);
}

static void frame(void)
{
    static const struct { u16 mask; u8 signal; } wired[] = { {0x4000, SIG_CROSS}, {0x0008, SIG_START}, {0x0001, SIG_SELECT} };
    const u16 pad = host->pad(host, 0);
    const u16 edges = pad & (pad ^ previous);
    unsigned i;
    int handled = 0;
    previous = pad;
    for (i = 0; i < sizeof wired / sizeof *wired; i++)
        if (edges & wired[i].mask) handled |= dispatch(&machine, wired[i].signal, i);
    if (machine.state != ST_PAUSED && machine.timer && !--machine.timer)
        handled |= dispatch(&machine, SIG_TIMEOUT, handled);
    if (handled == 3) host->log(host, "both");
}

static void overlay(void)
{
    char text[72];
    const Machine *m = &machine;
    const int from = m->last ? (int)(m->last - rows) : -1;
    int i, x = 10;
    snprintf(text, sizeof text, "%s (%s) %u.%02u row %d sc %d", nodes[m->state].name, nodes[m->history].name, m->timer / 60, m->timer % 60 * 100 / 60, from, m->score);
    host->draw_text(host, 10, 460, text, m->state == ST_PAUSED ? 0x808080 : 0xFFFFFF, 1);
    for (i = 0; i < ST_MAX; i++) {
        const int height = (int)(m->visits[i] > 40 ? 40 : m->visits[i]);
        host->fill(host, x, 440 - height, 8, height, i == m->state ? 0xFFFF00 : 0x4060A0, 200);
        x += 10;
    }
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    trace_on = host->setting(host, "trace", 1);
    mod->api = MEMORIES_MOD_API;
    mod->name = "Tutorial";
    mod->frame = frame;
    mod->overlay = overlay;
    return host->subscribe(host, MEMORIES_EVENT_DAMAGE, -3, on_damage) != 0;
}
