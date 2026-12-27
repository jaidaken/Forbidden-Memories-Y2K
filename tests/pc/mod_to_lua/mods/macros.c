/* Achievements, the way I like it: everything comes out of one list. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(v, lo, hi) MIN(MAX(v, lo), hi)
#define SWAP(T, a, b) do { T CAT(swap_, __LINE__) = (a); (a) = (b); (b) = CAT(swap_, __LINE__); } while (0)
#define FOREACH(T, it, array) for (T *it = (array); it < (array) + ARRAY_LEN(array); ++it)
#define UNUSED(x) ((void)(x))
#define FLAG(n) (1u << CAT(A_, n))
#define LOG(...) g_host->log(g_host, "[" STR(MOD_VERSION) "] " __VA_ARGS__)
#define IF_ALLOWED(x) if (!(x)) {} else
#define MOD_VERSION 3

/*      name     title                 goal   points */
#define ACHIEVEMENTS(X) \
    X(FIRST,     "First blood",        1,     5)  \
    X(TEN,       "Ten hits",           10,    10) \
    X(HEAVY,     "Heavy hitter",       2500,  25) \
    X(MARATHON,  "A long evening",     1500,  15) \
    X(FUSER,     "Fusion expert",      20,    30) \
    X(MASHER,    "Button masher",      300,   7)

#define X(name, title, goal, points) CAT(A_, name),
enum achievement { ACHIEVEMENTS(X) A_COUNT };
#undef X

typedef struct { const char *id, *title; int goal; u8 points; } Info;
static const Info g_infos[] = {
#define X(name, title, goal, points) [CAT(A_, name)] = { #name, title, goal, points },
    ACHIEVEMENTS(X)
#undef X
};

#define PADS(P) P(UP, 0x10) P(RIGHT, 0x20) P(DOWN, 0x40) P(LEFT, 0x80) P(CROSS, 0x4000) P(CIRCLE, 0x2000)
#define P(name, bit) static int CAT(pressed_, name)(u16 now, u16 then) { return (now & ~then & (bit)) != 0; }
PADS(P)
#undef P

static const MemoriesModHost *g_host;
static int g_progress[A_COUNT];
static u32 g_unlocked;
static int g_toast, g_toast_time;
static u16 g_then;
static int g_order[A_COUNT];
static int g_scroll;

#define PROGRESS(n) g_progress[CAT(A_, n)]
#define IS_UNLOCKED(i) ((g_unlocked >> (i)) & 1)

static void check(int i)
{
    IF_ALLOWED(!IS_UNLOCKED(i) && g_progress[i] >= g_infos[i].goal) {
        g_unlocked |= 1u << i;
        g_toast = i, g_toast_time = 90;
        LOG("%s: %s (+%d)", g_infos[i].id, g_infos[i].title, g_infos[i].points);
    }
}

#define COUNT(n) do { ++PROGRESS(n); check(CAT(A_, n)); } while (0)
#define RAISE(n, v) do { PROGRESS(n) = MAX(PROGRESS(n), (v)); check(CAT(A_, n)); } while (0)

static int score(void)
{
    int sum = 0;
    FOREACH(const Info, info, g_infos)
        if (IS_UNLOCKED(info - g_infos)) sum += info->points;
    return sum;
}

static void sort_order(void)
{
    for (size_t i = 0; i + 1 < ARRAY_LEN(g_order); i++)
        for (size_t j = ARRAY_LEN(g_order) - 1; j > i; j--) {
            const int a = g_order[j - 1], b = g_order[j];
            const int left = g_progress[a] * 100 / g_infos[a].goal, right = g_progress[b] * 100 / g_infos[b].goal;
            if (left < right) SWAP(int, g_order[j - 1], g_order[j]);
        }
}

static void on_damage(MemoriesModEvent *event)
{
    if (event->phase != MEMORIES_AFTER) return;
    COUNT(FIRST);
    COUNT(TEN);
    RAISE(HEAVY, event->b);
}
static void on_fusion(MemoriesModEvent *event)
{
    if (event->phase == MEMORIES_AFTER && event->result) COUNT(FUSER);
}

#define HANDLE(name, what) if (CAT(pressed_, name)(now, g_then)) { what; mashed++; }
static void frame(void)
{
    const u16 now = g_host->pad(g_host, 0);
    int mashed = 0;
    static int age;
    HANDLE(UP, g_scroll--)
    HANDLE(DOWN, g_scroll++)
    HANDLE(LEFT, g_scroll = 0)
    HANDLE(RIGHT, g_scroll += A_COUNT / 2)
    HANDLE(CROSS, sort_order())
    HANDLE(CIRCLE, if (g_unlocked) g_unlocked &= g_unlocked - 1)
    g_scroll = CLAMP(g_scroll, 0, (int)A_COUNT - 3);
    while (mashed-- > 0) COUNT(MASHER);
    if (g_toast_time) g_toast_time--;
    if (!(++age % 2)) COUNT(MARATHON);
    g_then = now;
    LOG("seen %d", MIN(age++, 5000) & 3);
}

static void overlay(void)
{
    char line[64];
    int row = 0;
#define LINE(...) (snprintf(line, sizeof line, __VA_ARGS__), g_host->draw_text(g_host, 8, 40 + 14 * row++, line, 0xFFFFFF, 1))
    LINE("%d of %d, %d points", __builtin_popcount(g_unlocked) & 0xF, A_COUNT, score());
    for (int k = g_scroll; k < g_scroll + 3; k++) {
        const int i = g_order[k];
        LINE("%c %-16.16s %5d/%-5d %3d%%", IS_UNLOCKED(i) ? '*' : '-', g_infos[i].title, g_progress[i], g_infos[i].goal,
             CLAMP(g_progress[i] * 100 / g_infos[i].goal, 0, 100));
    }
#undef LINE
    if (g_toast_time) {
        const int slide = MIN(g_toast_time, 16) * 4;
        g_host->fill(g_host, 640 - slide * 4, 0, 256, 24, 0x203060, MIN(255, slide * 4));
        g_host->draw_text(g_host, 648 - slide * 4, 12, g_infos[g_toast].title, 0xFFD700, 1);
    }
}

int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod)
{
    g_host = host;
    FOREACH(int, slot, g_order) *slot = slot - g_order;
    *mod = (MemoriesMod){ .api = MEMORIES_MOD_API, .frame = frame, .overlay = overlay };
    host->subscribe(host, MEMORIES_EVENT_DAMAGE, 5, on_damage);
    host->subscribe(host, MEMORIES_EVENT_FUSION, 5, on_fusion);
    LOG("%s with %zu achievements", __func__, ARRAY_LEN(g_infos));
    return 1;
}
